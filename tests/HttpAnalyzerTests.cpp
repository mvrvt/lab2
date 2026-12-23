#include <gtest/gtest.h>

#include <cmath>
#include <locale>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>

#include "http/HttpAnalyzer.hpp"
#include "lab2_files/ListSequence.hpp"

namespace {

TEST(HttpLogTest, ParsesPathsStatusAndIntegerMilliseconds) {
    std::istringstream input("\xEF\xBB\xBF" "GET /catalog?page=2 200 34\r\n\r\n"
                             "POST /orders 503 314\nOPTIONS * 204 0");
    const auto requests = ReadHttpRequests(input);
    ASSERT_EQ(requests.GetLength(), 3U);
    EXPECT_EQ(requests[0].key, (RequestKey{"GET", "/catalog"}));
    EXPECT_EQ(requests[0].status_code, 200);
    EXPECT_EQ(requests[0].duration_ms, 34);
    EXPECT_EQ(requests[1].key, (RequestKey{"POST", "/orders"}));
    EXPECT_EQ(requests[1].status_code, 503);
    EXPECT_EQ(requests[1].duration_ms, 314);
    EXPECT_EQ(requests[2].key, (RequestKey{"OPTIONS", "*"}));
    EXPECT_EQ(requests[2].duration_ms, 0);
}

TEST(HttpLogTest, RejectsInvalidRowsAndReportsLineNumber) {
    for (const char* row : {"GET /a 200", "GET /a 99 10", "GET /a 600 10", "GET /a 200 -2",
                           "GET /a 200 1.5", "GET /a 200 2147483648", "GET /a 200 2 extra",
                           "GET catalog 200 10", "GET/ /a 200 10"}) {
        std::istringstream input(std::string("GET /ok 200 10\n") + row);
        try {
            ReadHttpRequests(input);
            ADD_FAILURE() << "Accepted row: " << row;
        } catch (const std::invalid_argument& error) {
            EXPECT_NE(std::string(error.what()).find("Строка 2"), std::string::npos);
        }
    }
}

class HttpAnalysisTest : public testing::TestWithParam<DictionaryBackend> {};

TEST_P(HttpAnalysisTest, GroupsByCompositeKeyAndCountsLatencyIntervals) {
    const HttpRequest data[] = {
        {{"GET", "/catalog"}, 200, 34}, {{"GET", "/catalog"}, 200, 81},
        {{"POST", "/catalog"}, 404, 100}, {{"POST", "/orders"}, 503, 314},
        {{"GET", "/catalog"}, 502, 500}, {{"POST", "/orders"}, 201, 0},
    };
    const MutableListSequence<HttpRequest> requests(data, 6);
    const HttpAnalysis analysis(requests, {500, 100}, GetParam());

    ASSERT_EQ(analysis.GetEndpoints().GetCount(), 3U);
    const auto& catalog = analysis.GetStats({"GET", "/catalog"});
    EXPECT_EQ(catalog.count, 3U);
    EXPECT_EQ(catalog.client_errors, 0U);
    EXPECT_EQ(catalog.server_errors, 1U);
    EXPECT_EQ(catalog.total_ms, 615U);
    EXPECT_DOUBLE_EQ(catalog.AverageMs(), 205.0);
    EXPECT_EQ(catalog.max_ms, 500);
    EXPECT_NEAR(catalog.ErrorPercent(), 100.0 / 3, 0.00001);
    EXPECT_EQ(analysis.GetStats({"POST", "/catalog"}).client_errors, 1U);
    EXPECT_EQ(analysis.GetStats({"POST", "/orders"}).count, 2U);
    EXPECT_EQ(analysis.GetTotal().count, 6U);
    EXPECT_EQ(analysis.GetTotal().total_ms, 1029U);
    EXPECT_EQ(analysis.GetTotal().server_errors, 2U);

    ASSERT_EQ(analysis.GetPartition().GetIntervalCount(), 5U);
    EXPECT_EQ(analysis.GetFrequency(0), 3U);
    EXPECT_EQ(analysis.GetFrequency(1), 1U);
    EXPECT_EQ(analysis.GetFrequency(2), 0U);
    EXPECT_EQ(analysis.GetFrequency(3), 1U);
    EXPECT_EQ(analysis.GetFrequency(4), 0U);
    EXPECT_EQ(analysis.GetOutsideCount(), 1U);
}

TEST_P(HttpAnalysisTest, SupportsEmptyInputAndPartialFinalInterval) {
    const MutableArraySequence<HttpRequest> empty;
    const HttpAnalysis analysis(empty, {230, 100}, GetParam());
    ASSERT_EQ(analysis.GetPartition().GetIntervalCount(), 3U);
    EXPECT_EQ(analysis.GetPartition().boundaries.GetLast(), 230);
    EXPECT_EQ(analysis.GetFrequency(2), 0U);
    EXPECT_EQ(analysis.GetOutsideCount(), 0U);
    EXPECT_EQ(analysis.GetTotal().AverageMs(), 0.0);
    EXPECT_EQ(analysis.GetTotal().ErrorPercent(), 0.0);
    EXPECT_THROW(HttpAnalysis(empty, {0, 100}, GetParam()), std::invalid_argument);
    EXPECT_THROW(HttpAnalysis(empty, {500, 0}, GetParam()), std::invalid_argument);
}

TEST_P(HttpAnalysisTest, DictionarySupportsCustomKeyAndValueOperations) {
    auto dictionary = MakeDictionary<RequestKey, RequestStats, RequestKeyHash>(GetParam());
    const RequestKey a{"GET", "/a"};
    const RequestKey b{"POST", "/a"};
    dictionary->Add(a, RequestStats{1});
    dictionary->Add(b, RequestStats{2});
    ASSERT_EQ(dictionary->GetCount(), 2U);
    EXPECT_EQ(dictionary->Get(a).count, 1U);
    auto* value = dictionary->TryGet(b);
    ASSERT_NE(value, nullptr);
    value->count = 9;
    EXPECT_EQ(dictionary->Get(b).count, 9U);
    EXPECT_THROW(dictionary->Add(b, RequestStats{}), std::invalid_argument);
    dictionary->Remove(a);
    EXPECT_FALSE(dictionary->ContainsKey(a));
    EXPECT_EQ(dictionary->Get(b).count, 9U);
}

INSTANTIATE_TEST_SUITE_P(BothDictionaries, HttpAnalysisTest,
    testing::Values(DictionaryBackend::kAvl, DictionaryBackend::kHash));

TEST(HttpBenchmarkTest, GeneratorAndBothDictionariesAgreeOnManyEndpoints) {
    std::mt19937 random{42};
    std::ostringstream text;
    GenerateHttpLog(text, 10000, random);
    std::istringstream input(text.str());
    const auto requests = ReadHttpRequests(input);
    ASSERT_EQ(requests.GetLength(), 10000U);
    const HttpAnalysis analysis(requests, {500, 100}, DictionaryBackend::kHash);
    EXPECT_GT(analysis.GetEndpoints().GetCount(), 100U);
    const auto result = CompareHttpDictionaries(requests, {500, 100});
    EXPECT_TRUE(std::isfinite(result.avl_us));
    EXPECT_TRUE(std::isfinite(result.hash_us));
    EXPECT_GE(result.avl_us, 0.0);
    EXPECT_GE(result.hash_us, 0.0);
}

struct CommaDecimal : std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
};

TEST(HttpBenchmarkTest, ExportsTimingRowWithDecimalPoints) {
    const HttpRequest record{{"GET", "/api/items/5"}, 200, 34};
    const MutableArraySequence<HttpRequest> requests(&record, 1);
    const HttpSettings settings{500, 100};
    const HttpAnalysis analysis(requests, settings, DictionaryBackend::kAvl);
    std::ostringstream output;
    output.imbue(std::locale(std::locale::classic(), new CommaDecimal));
    WriteHttpBenchmarkCsv(output, analysis, settings, {3587.75, 1270.041});
    const std::string expected =
        "requests,endpoints,upper_ms_exclusive,interval_width_ms,repetitions,avl_us,hash_us\n"
        "1,1,500,100," + std::to_string(kBenchmarkRuns) + ",3587.750,1270.041\n";
    EXPECT_EQ(output.str(), expected);
    output.setstate(std::ios::badbit);
    EXPECT_THROW(WriteHttpBenchmarkCsv(output, analysis, settings, {1.0, 2.0}), std::runtime_error);
}

} // namespace
