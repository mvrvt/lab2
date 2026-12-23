#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>

#include "lab2_files/DynamicArray.hpp"
#include "types/StudentData.hpp"

TEST(StudentDataTest, ReadsNamedStudentsAndPreservesYearOnlyInput) {
    std::istringstream input(
        "\xEF\xBB\xBF" "2004    Иванов Иван Иванович    Б23-504\r\n\r\n"
        "2003\tРоманова\tМария\r\n2005 2016\r\n2004 Иванов Иван\r\n"
        "2006 Зайцева Алина - Б24-101");
    const auto students = ReadStudents(input);

    ASSERT_EQ(students.GetLength(), 6U);
    EXPECT_EQ(students[0], Student(1, "Иванов", "Иван", 2004, "Б23-504", "Иванович"));
    EXPECT_EQ(students[1], Student(2, "Романова", "Мария", 2003));
    EXPECT_EQ(students[2], Student(3, {}, {}, 2005));
    EXPECT_EQ(students[3], Student(4, {}, {}, 2016));
    EXPECT_EQ(students[4], Student(5, "Иванов", "Иван", 2004));
    EXPECT_EQ(students[5], Student(6, "Зайцева", "Алина", 2006, "Б24-101"));
}

TEST(StudentDataTest, ReportsTheLineWithAnInvalidYearOrIncompleteName) {
    for (const char* bad_row : {"1899 Иванов Иван", "2004 Иванов", "2004 Иванов Иван 123",
                               "2004 Иванов Иван Иванович Б23-504 лишнее"}) {
        std::istringstream input(std::string("2005 Романова Мария\n") + bad_row);
        try {
            ReadStudents(input);
            ADD_FAILURE() << "Accepted invalid row: " << bad_row;
        } catch (const std::invalid_argument& error) {
            EXPECT_NE(std::string(error.what()).find("Строка 2"), std::string::npos);
        }
    }
}

TEST(StudentDataTest, GeneratesAndRoundTripsCompleteStudentRecords) {
    std::mt19937 random{42};
    const auto generated = GenerateStudents(25, 2004, 2007, random);
    ASSERT_EQ(generated.GetLength(), 25U);

    std::ostringstream output;
    WriteStudents(output, generated);
    EXPECT_EQ(output.str().find("    "), 4U);
    EXPECT_EQ(output.str().find('\t'), std::string::npos);
    std::istringstream input(output.str());
    const auto parsed = ReadStudents(input);
    ASSERT_EQ(parsed.GetLength(), generated.GetLength());
    for (std::size_t i = 0; i < parsed.GetLength(); ++i) {
        EXPECT_EQ(parsed[i], generated[i]);
        EXPECT_EQ(parsed[i].id, static_cast<int>(i + 1));
        EXPECT_FALSE(parsed[i].last_name.empty());
        EXPECT_FALSE(parsed[i].first_name.empty());
        EXPECT_FALSE(parsed[i].patronymic.empty());
        EXPECT_FALSE(parsed[i].group.empty());
        EXPECT_GE(parsed[i].birth_year, 2004);
        EXPECT_LE(parsed[i].birth_year, 2007);
    }
}

TEST(StudentDataTest, GeneratesConsistentNames) {
    const std::string female_name_data[] = {
        "Алина", "Анна", "Варвара", "Виктория", "Дарья", "Екатерина", "Мария",
        "Полина", "София", "Юлия"
    };
    const DynamicArray<std::string> female_names(female_name_data, std::size(female_name_data));
    std::mt19937 random{42};
    const auto students = GenerateStudents(1000, 2004, 2007, random);
    for (const auto& student : students) {
        const bool female = std::find(female_names.begin(), female_names.end(),
                                      student.first_name) != female_names.end();
        const std::string surname_ending = "а";
        ASSERT_GE(student.last_name.size(), surname_ending.size());
        EXPECT_EQ(student.last_name.substr(student.last_name.size() - surname_ending.size()) ==
                      surname_ending, female);
        const std::string patronymic_ending = female ? "вна" : "вич";
        ASSERT_GE(student.patronymic.size(), patronymic_ending.size());
        EXPECT_EQ(student.patronymic.substr(student.patronymic.size() - patronymic_ending.size()),
                  patronymic_ending);
    }
}
