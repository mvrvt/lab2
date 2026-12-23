#include "types/StudentData.hpp"

#include <algorithm>
#include <charconv>
#include <iterator>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <random>
#include <utility>

#include "lab2_files/DynamicArray.hpp"

namespace {

struct NamePool {
    DynamicArray<const char*> first_names;
    DynamicArray<const char*> last_names;
    DynamicArray<const char*> patronymics;

    template <std::size_t N>
    NamePool(const char* const (&first)[N], const char* const (&last)[N],
             const char* const (&patronymic)[N])
        : first_names(first, N), last_names(last, N), patronymics(patronymic, N) {}
};

const NamePool kNamePools[] = {
    {{"Александр", "Артём", "Даниил", "Дмитрий", "Иван",
      "Кирилл", "Максим", "Михаил", "Никита", "Павел"},
     {"Иванов", "Петров", "Сидоров", "Смирнов", "Кузнецов",
      "Волков", "Соколов", "Морозов", "Орлов", "Лебедев"},
     {"Александрович", "Андреевич", "Алексеевич", "Викторович", "Дмитриевич",
      "Иванович", "Михайлович", "Олегович", "Петрович", "Сергеевич"}},
    {{"Алина", "Анна", "Варвара", "Виктория", "Дарья",
      "Екатерина", "Мария", "Полина", "София", "Юлия"},
     {"Васильева", "Зайцева", "Макарова", "Новикова", "Павлова",
      "Романова", "Тихонова", "Фёдорова", "Широкова", "Яковлева"},
     {"Александровна", "Андреевна", "Алексеевна", "Викторовна", "Дмитриевна",
      "Ивановна", "Михайловна", "Олеговна", "Петровна", "Сергеевна"}},
};

constexpr const char* kGroups[] = {
    "Б21-202", "Б22-303", "Б23-504", "Б24-101", "Б25-527", "Б25-517", "Б25-507",
    "Б24-511", "Б24-544", "С23-712", "Б23-327", "Б26-501",
};

bool HasDigit(std::string_view token) {
    return std::any_of(token.begin(), token.end(),
                       [](char letter) { return letter >= '0' && letter <= '9'; });
}

void AppendStudent(MutableArraySequence<Student>& students, int year,
                   std::string last_name = {}, std::string first_name = {},
                   std::string patronymic = {}, std::string group = {}) {
    if (students.GetLength() == static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw std::length_error("Слишком много записей о студентах.");
    }
    const auto id = static_cast<int>(students.GetLength() + 1);
    students.Append(Student(id, std::move(last_name), std::move(first_name), year,
                            std::move(group), std::move(patronymic)));
}

} // namespace

int ParseBirthYear(std::string_view token, int max_year) {
    int year = 0;
    const char* end = token.data() + token.size();
    const auto parsed = std::from_chars(token.data(), end, year);
    if (parsed.ec != std::errc{} || parsed.ptr != end ||
        year < Person::kMinBirthYear || year > max_year) {
        throw std::invalid_argument("Укажи целые годы от " +
            std::to_string(Person::kMinBirthYear) + " до " + std::to_string(max_year) + ".");
    }
    return year;
}

MutableArraySequence<Student> ReadStudents(std::istream& input) {
    MutableArraySequence<Student> students;
    std::string line;
    for (std::size_t line_number = 1; std::getline(input, line); ++line_number) {
        if (line_number == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            line.erase(0, 3);
        }
        std::istringstream row(line);
        std::string year_token;
        if (!(row >> year_token)) {
            continue;
        }

        try {
            const int year = ParseBirthYear(year_token);
            std::string last_name;
            if (!(row >> last_name)) {
                AppendStudent(students, year);
            } else if (HasDigit(last_name)) {
                // Старый ввод допускает несколько годов в одной строке.
                AppendStudent(students, year);
                do {
                    AppendStudent(students, ParseBirthYear(last_name));
                } while (row >> last_name);
            } else {
                constexpr auto expected = "Ожидается строка «год фамилия имя отчество группа».";
                std::string first_name;
                if (!(row >> first_name) || HasDigit(first_name)) {
                    throw std::invalid_argument(expected);
                }
                std::string patronymic;
                std::string group;
                std::string extra;
                row >> patronymic >> group;
                if (HasDigit(patronymic) || row >> extra) {
                    throw std::invalid_argument(expected);
                }
                if (patronymic == "-") {
                    patronymic.clear();
                }
                AppendStudent(students, year, std::move(last_name), std::move(first_name),
                              std::move(patronymic), std::move(group));
            }
        } catch (const std::invalid_argument& error) {
            throw std::invalid_argument("Строка " + std::to_string(line_number) + ". " + error.what());
        }
    }
    if (!input.eof() || input.bad()) {
        throw std::runtime_error("Не удалось прочитать список студентов.");
    }
    return students;
}

MutableArraySequence<Student> GenerateStudents(std::size_t count, int first_year,
                                              int last_year, std::mt19937& random) {
    if (first_year < Person::kMinBirthYear || last_year > Person::kMaxBirthYear ||
        first_year > last_year) {
        throw std::invalid_argument("Проверь диапазон годов рождения.");
    }
    if (count > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw std::length_error("Слишком много записей о студентах.");
    }

    MutableArraySequence<Student> students;
    students.Reserve(count);
    std::uniform_int_distribution<int> year(first_year, last_year);
    std::uniform_int_distribution<std::size_t> pool_index(0, std::size(kNamePools) - 1);
    std::uniform_int_distribution<std::size_t> group_index(0, std::size(kGroups) - 1);
    for (std::size_t i = 0; i < count; ++i) {
        const auto& pool = kNamePools[pool_index(random)];
        std::uniform_int_distribution<std::size_t> name_index(0, pool.first_names.GetCount() - 1);
        const auto last_name = pool.last_names[name_index(random)];
        const auto first_name = pool.first_names[name_index(random)];
        const auto patronymic = pool.patronymics[name_index(random)];
        const int birth_year = year(random);
        AppendStudent(students, birth_year, last_name, first_name, patronymic,
                      kGroups[group_index(random)]);
    }
    return students;
}

void WriteStudents(std::ostream& output, const Sequence<Student>& students) {
    for (const Student& student : students) {
        output << student.birth_year;
        if (!student.last_name.empty() && !student.first_name.empty()) {
            output << "    " << student.last_name << ' ' << student.first_name;
            if (!student.patronymic.empty()) {
                output << ' ' << student.patronymic;
            }
            if (!student.group.empty()) {
                if (student.patronymic.empty()) {
                    output << " -";
                }
                output << "    " << student.group;
            }
        }
        output << '\n';
    }
    if (!output) {
        throw std::runtime_error("Не удалось записать список студентов.");
    }
}
