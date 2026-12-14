#pragma once

#include <cstddef>
#include <iosfwd>
#include <random>
#include <string_view>

#include "lab2_files/ArraySequence.hpp"
#include "types/Person.hpp"

int ParseBirthYear(std::string_view token, int max_year = Person::kMaxBirthYear);

MutableArraySequence<Student> ReadStudents(std::istream& input);
MutableArraySequence<Student> GenerateStudents(std::size_t count, int first_year,
                                              int last_year, std::mt19937& random);
void WriteStudents(std::ostream& output, const Sequence<Student>& students);
