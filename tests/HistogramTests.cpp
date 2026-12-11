#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <stdexcept>

#include "histogram/Histogram.hpp"
#include "lab2_files/ArraySequence.hpp"
#include "lab2_files/ListSequence.hpp"

namespace {

class HistogramTest : public testing::TestWithParam<HistogramBackend> {};

TEST_P(HistogramTest, CountsIntervalsAndOutOfRangeYears) {
    const Student data[] = {
        Student(1, {}, {}, 2005), Student(2, {}, {}, 2017),
        Student(3, {}, {}, 2000), Student(4, {}, {}, 2004),
        Student(5, {}, {}, 2016), Student(6, {}, {}, 1999),
        Student(7, {}, {}, 2005),
    };
    const MutableListSequence<Student> students(data, 7);
    const auto result = BuildHistogram(students, {2000, 2016, 5}, GetParam());

    const std::array<YearRange, 4> ranges{{{2000, 2004}, {2005, 2009},
                                          {2010, 2014}, {2015, 2016}}};
    const std::array<std::size_t, 4> counts{2, 2, 0, 1};
    ASSERT_EQ(result.ranges.GetCount(), ranges.size());
    ASSERT_NE(result.counts, nullptr);
    EXPECT_EQ(result.counts->GetCount(), ranges.size());
    for (std::size_t index = 0; index < ranges.size(); ++index) {
        SCOPED_TRACE(index);
        EXPECT_EQ(result.ranges[index].first_year, ranges[index].first_year);
        EXPECT_EQ(result.ranges[index].last_year, ranges[index].last_year);
        EXPECT_EQ(result.counts->Get(ranges[index]), counts[index]);
    }
    EXPECT_EQ(result.outside_count, 2U);
}

TEST_P(HistogramTest, KeepsZeroCountsForEmptyInput) {
    const MutableArraySequence<Student> empty;
    const auto result = BuildHistogram(empty, {2000, 2016, 5}, GetParam());

    ASSERT_EQ(result.ranges.GetCount(), 4U);
    ASSERT_NE(result.counts, nullptr);
    EXPECT_EQ(result.outside_count, 0U);
    for (const auto& range : result.ranges) {
        EXPECT_EQ(result.counts->Get(range), 0U);
    }
}

TEST_P(HistogramTest, IncludesBothEndpointsForSingleYear) {
    const Student student(1, {}, {}, 2000);
    const MutableArraySequence<Student> single(&student, 1);
    const auto result = BuildHistogram(single, {2000, 2000, 5}, GetParam());

    ASSERT_EQ(result.ranges.GetCount(), 1U);
    ASSERT_NE(result.counts, nullptr);
    EXPECT_EQ(result.counts->Get({2000, 2000}), 1U);
}

TEST_P(HistogramTest, RejectsInvalidSettings) {
    const MutableArraySequence<Student> empty;
    const HistogramSettings invalid[] = {
        {2016, 2000, 5}, {2000, 2016, 0}, {2000, 2016, -1},
        {Person::kMinBirthYear - 1, 2016, 5},
        {2000, Person::kMaxBirthYear + 1, 5},
    };

    for (const auto& settings : invalid) {
        SCOPED_TRACE(testing::Message() << settings.first_year << '-' << settings.last_year
                                       << ", width " << settings.width);
        EXPECT_THROW(BuildHistogram(empty, settings, GetParam()), std::invalid_argument);
    }
}

INSTANTIATE_TEST_SUITE_P(
    BothDictionaries,
    HistogramTest,
    testing::Values(HistogramBackend::kAvl, HistogramBackend::kHash),
    [](const testing::TestParamInfo<HistogramBackend>& info) {
        return info.param == HistogramBackend::kAvl ? "Avl" : "Hash";
    });

} // namespace
