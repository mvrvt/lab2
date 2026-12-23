#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <stdexcept>

#include "histogram/Histogram.hpp"
#include "lab2_files/ArraySequence.hpp"
#include "lab2_files/DynamicArray.hpp"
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
    const Histogram histogram(students, {2000, 2016, 5}, GetParam());

    const int boundary_data[] = {2000, 2005, 2010, 2015, 2017};
    const std::size_t count_data[] = {2, 2, 0, 1};
    const DynamicArray<int> boundaries(boundary_data, std::size(boundary_data));
    const DynamicArray<std::size_t> counts(count_data, std::size(count_data));
    const auto& partition = histogram.GetPartition();
    EXPECT_FALSE(partition.include_last_boundary);
    EXPECT_EQ(partition.GetLastIncludedYear(), 2016);
    EXPECT_TRUE(std::equal(partition.boundaries.begin(), partition.boundaries.end(),
                           boundaries.begin(), boundaries.end()));
    ASSERT_EQ(partition.GetIntervalCount(), counts.GetCount());
    for (std::size_t index = 0; index < counts.GetCount(); ++index) {
        SCOPED_TRACE(index);
        EXPECT_EQ(histogram.GetFrequency(index), counts[index]);
    }
    EXPECT_EQ(histogram.GetOutsideCount(), 2U);
}

TEST_P(HistogramTest, KeepsZeroCountsForEmptyInput) {
    const MutableArraySequence<Student> empty;
    const Histogram histogram(empty, {2000, 2016, 5}, GetParam());

    ASSERT_EQ(histogram.GetPartition().GetIntervalCount(), 4U);
    EXPECT_EQ(histogram.GetOutsideCount(), 0U);
    for (std::size_t index = 0; index < histogram.GetPartition().GetIntervalCount(); ++index) {
        EXPECT_EQ(histogram.GetFrequency(index), 0U);
    }
}

TEST_P(HistogramTest, IncludesBothEndpointsForSingleYear) {
    const Student student(1, {}, {}, 2000);
    const MutableArraySequence<Student> single(&student, 1);
    const Histogram histogram(single, {2000, 2000, 5}, GetParam());

    ASSERT_EQ(histogram.GetPartition().GetIntervalCount(), 1U);
    EXPECT_EQ(histogram.GetPartition().boundaries.GetFirst(), 2000);
    EXPECT_EQ(histogram.GetPartition().boundaries.GetLast(), 2001);
    EXPECT_EQ(histogram.GetFrequency(0), 1U);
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
        EXPECT_THROW(Histogram(empty, settings, GetParam()), std::invalid_argument);
    }
}

TEST_P(HistogramTest, CountsUnequalIntervalsAtBothKindsOfRightBoundary) {
    const Student data[] = {
        Student(1, {}, {}, 1999), Student(2, {}, {}, 2000),
        Student(3, {}, {}, 2002), Student(4, {}, {}, 2003),
        Student(5, {}, {}, 2009), Student(6, {}, {}, 2010),
        Student(7, {}, {}, 2016), Student(8, {}, {}, 2017),
    };
    const MutableArraySequence<Student> students(data, 8);
    const int boundaries[] = {2000, 2003, 2010, 2016};
    HistogramSettings settings{2000, 2016, 5,
                               YearPartition{DynamicArray<int>(boundaries, 4), true}};

    for (const bool include_last : {false, true}) {
        SCOPED_TRACE(include_last);
        settings.custom_partition->include_last_boundary = include_last;
        const Histogram histogram(students, settings, GetParam());

        ASSERT_EQ(histogram.GetPartition().GetIntervalCount(), 3U);
        EXPECT_EQ(histogram.GetPartition().GetLastIncludedYear(), include_last ? 2016 : 2015);
        EXPECT_EQ(histogram.GetFrequency(0), 2U);
        EXPECT_EQ(histogram.GetFrequency(1), 2U);
        EXPECT_EQ(histogram.GetFrequency(2), include_last ? 2U : 1U);
        EXPECT_EQ(histogram.GetOutsideCount(), include_last ? 2U : 3U);
    }
}

TEST_P(HistogramTest, ValidatesCustomBoundaries) {
    const MutableArraySequence<Student> empty;
    HistogramSettings settings{2000, 2016, 5, YearPartition{}};
    auto& partition = *settings.custom_partition;

    EXPECT_THROW(Histogram(empty, settings, GetParam()), std::invalid_argument);
    partition.boundaries.Append(2000);
    EXPECT_THROW(Histogram(empty, settings, GetParam()), std::invalid_argument);
    partition.boundaries.Append(2000);
    EXPECT_THROW(Histogram(empty, settings, GetParam()), std::invalid_argument);
    partition.boundaries[1] = 1999;
    EXPECT_THROW(Histogram(empty, settings, GetParam()), std::invalid_argument);

    partition.boundaries[1] = Person::kMaxBirthYear + 1;
    EXPECT_NO_THROW(Histogram(empty, settings, GetParam()));
    partition.include_last_boundary = true;
    EXPECT_THROW(Histogram(empty, settings, GetParam()), std::invalid_argument);
}

INSTANTIATE_TEST_SUITE_P(
    BothDictionaries,
    HistogramTest,
    testing::Values(HistogramBackend::kAvl, HistogramBackend::kHash),
    [](const testing::TestParamInfo<HistogramBackend>& info) {
        return info.param == HistogramBackend::kAvl ? "Avl" : "Hash";
    });

} // namespace
