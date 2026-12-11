#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>

#include "Benchmark.hpp"
#include "lab2_files/ArraySequence.hpp"

namespace {

const BenchmarkResult kExampleResult{{2000, 2016, 5}, 5, {{
    {InputOrder::kAscending, 1.25, 0.625},
    {InputOrder::kDescending, 2.5, 0.75},
    {InputOrder::kShuffled, 3.5, 1.0},
}}};

TEST(BenchmarkTest, ComparesThreeOrdersAndPreservesInput) {
    const Student data[] = {
        Student(1, {}, {}, 2005), Student(2, {}, {}, 2017),
        Student(3, {}, {}, 2000), Student(4, {}, {}, 2004),
        Student(5, {}, {}, 2015),
    };
    const MutableArraySequence<Student> students(data, 5);
    const auto result = RunBenchmark(students, {2000, 2016, 5});

    EXPECT_EQ(result.student_count, 5U);
    EXPECT_EQ(result.rows[0].order, InputOrder::kAscending);
    EXPECT_EQ(result.rows[1].order, InputOrder::kDescending);
    EXPECT_EQ(result.rows[2].order, InputOrder::kShuffled);
    for (const auto& row : result.rows) {
        EXPECT_TRUE(std::isfinite(row.avl_us));
        EXPECT_TRUE(std::isfinite(row.hash_us));
        EXPECT_GE(row.avl_us, 0.0);
        EXPECT_GE(row.hash_us, 0.0);
    }
    for (std::size_t index = 0; index < 5; ++index) {
        EXPECT_EQ(students[index], data[index]) << "student " << index;
    }
}

struct CommaDecimal : std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
};

TEST(BenchmarkTest, ExportsThreeCsvRowsWithDecimalPoints) {
    std::ostringstream output;
    output.imbue(std::locale(std::locale::classic(), new CommaDecimal));
    WriteBenchmarkCsv(output, kExampleResult);

    const std::string settings = ",5,2000,2016,5," + std::to_string(kBenchmarkRuns);
    const std::string expected =
        "order,students,first_year,last_year,interval_width,repetitions,avl_us,hash_us\n" +
        std::string("ascending") + settings + ",1.250,0.625\n" +
        "descending" + settings + ",2.500,0.750\n" +
        "shuffled" + settings + ",3.500,1.000\n";
    EXPECT_EQ(output.str(), expected);
}

TEST(BenchmarkTest, ReportsCsvWriteFailure) {
    std::ostringstream output;
    output.setstate(std::ios::badbit);
    EXPECT_THROW(WriteBenchmarkCsv(output, kExampleResult), std::runtime_error);
}

} // namespace
