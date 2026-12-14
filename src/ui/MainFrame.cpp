#include "MainFrame.hpp"

#include "Benchmark.hpp"
#include "types/StudentData.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/dialog.h>
#include <wx/dnd.h>
#include <wx/file.h>
#include <wx/gauge.h>
#include <wx/log.h>
#include <wx/msgdlg.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/utils.h>

namespace {

enum PartitionMode { kFixedWidth, kCustomBounds };

wxSpinCtrl* AddNumberField(wxWindow* parent, wxSizer& sizer, const wxString& label,
                           int min, int max, int value) {
    auto* field = new wxSpinCtrl(parent, wxID_ANY, wxEmptyString,
                                 wxDefaultPosition, wxDefaultSize,
                                 wxSP_ARROW_KEYS, min, max, value);
    sizer.Add(new wxStaticText(parent, wxID_ANY, label), 0, wxALIGN_CENTER_VERTICAL);
    sizer.Add(field, 0, wxEXPAND);
    return field;
}

wxString OrderLabel(InputOrder order) {
    switch (order) {
    case InputOrder::kAscending: return wxString::FromUTF8("По возрастанию");
    case InputOrder::kDescending: return wxString::FromUTF8("По убыванию");
    case InputOrder::kShuffled: return wxString::FromUTF8("Перемешанные");
    }
    return wxEmptyString;
}

class StudentFileDropTarget final : public wxFileDropTarget {
public:
    explicit StudentFileDropTarget(wxTextCtrl& field) : field_(field) {}

    bool OnDropFiles(wxCoord, wxCoord, const wxArrayString& files) override {
        if (files.GetCount() != 1) {
            return false;
        }
        field_.ChangeValue(files[0]);
        return true;
    }

private:
    wxTextCtrl& field_;
};

std::filesystem::path ExportBenchmark(const BenchmarkResult& result) {
    const auto directory = std::filesystem::u8path(LAB2_BENCHMARK_DIR);
    auto csv_path = directory / "benchmark.csv";
    auto png_path = directory / "benchmark.png";
    for (std::size_t number = 2; std::filesystem::exists(csv_path) ||
                                 std::filesystem::exists(png_path); ++number) {
        const auto name = "benchmark-" + std::to_string(number);
        csv_path = directory / (name + ".csv");
        png_path = directory / (name + ".png");
    }

    std::ostringstream output;
    WriteBenchmarkCsv(output, result);
    const auto csv = output.str();
    const auto csv_name = csv_path.u8string();

    const wxLogNull suppress_wx_errors;
    wxFile file;
    if (!file.Create(wxString::FromUTF8(csv_name), false)) {
        throw std::runtime_error("Не удалось создать CSV\n" + csv_name);
    }
    const auto bytes_written = file.Write(csv.data(), csv.size());
    if (!file.Close() || bytes_written != csv.size()) {
        std::error_code cleanup_error;
        std::filesystem::remove(csv_path, cleanup_error);
        throw std::runtime_error("Не удалось записать CSV\n" + csv_name);
    }

    const auto script_path = directory / "plot-benchmark.gp";
    if (!std::filesystem::is_regular_file(script_path)) {
        throw std::runtime_error("CSV сохранён. Не найден скрипт\n" + script_path.u8string());
    }

    const auto executable_arg = wxString::FromUTF8(LAB2_GNUPLOT_EXECUTABLE).ToStdWstring();
    const auto script_arg = wxString::FromUTF8(script_path.u8string()).ToStdWstring();
    const auto csv_arg = wxString::FromUTF8(csv_name).ToStdWstring();
    const auto png_arg = wxString::FromUTF8(png_path.u8string()).ToStdWstring();
    const wchar_t* const command[] = {
        executable_arg.c_str(), L"-c", script_arg.c_str(), csv_arg.c_str(), png_arg.c_str(), nullptr
    };
    const auto exit_code = wxExecute(command, wxEXEC_BLOCK);
    if (exit_code == -1) {
        throw std::runtime_error("Не удалось запустить Gnuplot. CSV сохранён\n" + csv_name);
    }
    if (exit_code != 0 || !std::filesystem::is_regular_file(png_path)) {
        std::error_code cleanup_error;
        std::filesystem::remove(png_path, cleanup_error);
        throw std::runtime_error("Gnuplot не создал график. CSV сохранён\n" + csv_name);
    }

    return png_path;
}

void ShowBenchmark(wxWindow* parent, const BenchmarkResult& result, const wxString& source) {
    wxDialog dialog(parent, wxID_ANY, wxString::FromUTF8("Сравнение AVL и хеш-таблицы"));
    auto* layout = new wxBoxSizer(wxVERTICAL);
    const auto student_count = static_cast<unsigned long long>(result.student_count);
    const auto& custom = result.settings.custom_partition;
    const auto summary = custom
        ? wxString::Format(wxString::FromUTF8("Студентов %llu   |   Свои интервалы (%llu)"),
                           student_count, static_cast<unsigned long long>(custom->GetIntervalCount()))
        : wxString::Format(wxString::FromUTF8("Студентов %llu   |   Интервалы %d–%d   |   Ширина %d"),
                           student_count, result.settings.first_year, result.settings.last_year,
                           result.settings.width);
    layout->Add(new wxStaticText(&dialog, wxID_ANY, summary), 0, wxALL, 12);
    if (!source.empty()) {
        layout->Add(new wxStaticText(&dialog, wxID_ANY, wxString::FromUTF8("Файл ") + source),
                    0, wxLEFT | wxRIGHT | wxBOTTOM, 12);
    }

    auto* table = new wxFlexGridSizer(3, 8, 20);
    table->Add(new wxStaticText(&dialog, wxID_ANY, wxString::FromUTF8("Порядок")));
    table->Add(new wxStaticText(&dialog, wxID_ANY, wxString::FromUTF8("AVL, мкс")));
    table->Add(new wxStaticText(&dialog, wxID_ANY, wxString::FromUTF8("Хеш-таблица, мкс")));
    for (const auto& row : result.rows) {
        table->Add(new wxStaticText(&dialog, wxID_ANY, OrderLabel(row.order)));
        table->Add(new wxStaticText(&dialog, wxID_ANY, wxString::Format("%.3f", row.avl_us)),
                   0, wxALIGN_RIGHT);
        table->Add(new wxStaticText(&dialog, wxID_ANY, wxString::Format("%.3f", row.hash_us)),
                   0, wxALIGN_RIGHT);
    }
    layout->Add(table, 0, wxLEFT | wxRIGHT | wxBOTTOM, 12);

    const auto status = wxString::Format(
        wxString::FromUTF8("Медиана %llu замеров. Счётчики совпали."),
        static_cast<unsigned long long>(kBenchmarkRuns));
    layout->Add(new wxStaticText(&dialog, wxID_ANY, status), 0, wxLEFT | wxRIGHT | wxBOTTOM, 12);

    auto* actions = new wxBoxSizer(wxHORIZONTAL);
    auto* save = new wxButton(&dialog, wxID_ANY, wxString::FromUTF8("Сохранить CSV и график"));
    actions->Add(save, 0, wxRIGHT, 8);
    actions->Add(new wxButton(&dialog, wxID_CANCEL, wxString::FromUTF8("Закрыть")));
    layout->Add(actions, 0, wxLEFT | wxRIGHT | wxBOTTOM | wxALIGN_RIGHT, 12);

    save->Bind(wxEVT_BUTTON, [&dialog, &result](wxCommandEvent&) {
        try {
            const auto png_path = ExportBenchmark(result).u8string();
            if (!wxLaunchDefaultApplication(wxString::FromUTF8(png_path))) {
                throw std::runtime_error("График сохранён. Не удалось открыть PNG\n" + png_path);
            }
        } catch (const std::exception& error) {
            wxMessageBox(wxString::FromUTF8(error.what()), wxString::FromUTF8("Ошибка экспорта"),
                         wxOK | wxICON_ERROR, &dialog);
        }
    });

    dialog.SetSizerAndFit(layout);
    dialog.CentreOnParent();
    dialog.ShowModal();
}

} // namespace

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, wxString::FromUTF8("Распределение по году рождения"),
              wxDefaultPosition, wxSize(920, 580)) {
    auto* panel = new wxPanel(this);
    auto* layout = new wxBoxSizer(wxHORIZONTAL);
    auto* inputs = new wxBoxSizer(wxVERTICAL);
    auto* output = new wxBoxSizer(wxVERTICAL);

    inputs->Add(new wxStaticText(panel, wxID_ANY,
        wxString::FromUTF8("Студенты · год рождения, ФИО и группа")), 0, wxBOTTOM, 6);
    const auto example = wxString::FromUTF8(
        "2000    Иванов Иван Петрович    Б23-504\n"
        "2004    Петрова Анна Ивановна    Б24-101\n"
        "2005    Кузнецов Кирилл Сергеевич    Б22-303\n"
        "2015    Орлова Мария Олеговна    Б25-527\n"
        "2017    Волков Максим Дмитриевич    Б21-202");
    student_input_ = new wxTextCtrl(panel, wxID_ANY, example,
                                    wxDefaultPosition, wxDefaultSize,
                                    wxTE_MULTILINE | wxTE_WORDWRAP);
    inputs->Add(student_input_, 1, wxEXPAND | wxBOTTOM, 12);

    const auto add_settings_grid = [inputs] {
        auto* grid = new wxFlexGridSizer(2, 6, 12);
        grid->AddGrowableCol(1);
        inputs->Add(grid, 0, wxEXPAND | wxBOTTOM, 6);
        return grid;
    };

    auto* mode_fields = add_settings_grid();
    mode_fields->Add(new wxStaticText(panel, wxID_ANY, wxString::FromUTF8("Разбиение")),
                     0, wxALIGN_CENTER_VERTICAL);
    const wxString modes[] = {
        wxString::FromUTF8("Фиксированная ширина"),
        wxString::FromUTF8("Свои границы"),
    };
    partition_mode_ = new wxChoice(panel, wxID_ANY, wxDefaultPosition, wxDefaultSize, 2, modes);
    partition_mode_->SetSelection(kFixedWidth);
    mode_fields->Add(partition_mode_, 0, wxEXPAND);

    auto* fixed_fields = add_settings_grid();
    const int min_year = Person::kMinBirthYear;
    const int max_year = Person::kMaxBirthYear;
    first_year_ = AddNumberField(panel, *fixed_fields, wxString::FromUTF8("Начальный год"),
                                 min_year, max_year, 2000);
    last_year_ = AddNumberField(panel, *fixed_fields, wxString::FromUTF8("Конечный год"),
                                min_year, max_year, 2016);
    width_ = AddNumberField(panel, *fixed_fields, wxString::FromUTF8("Ширина интервала"),
                             1, max_year - min_year + 1, 5);

    auto* custom_fields = add_settings_grid();
    custom_fields->Add(
        new wxStaticText(panel, wxID_ANY, wxString::FromUTF8("Границы через запятую")),
        0, wxALIGN_CENTER_VERTICAL);
    custom_bounds_ = new wxTextCtrl(panel, wxID_ANY, "2000, 2003, 2010, 2016");
    custom_fields->Add(custom_bounds_, 0, wxEXPAND);

    include_last_boundary_ = new wxCheckBox(
        panel, wxID_ANY, wxString::FromUTF8("Включить последнюю границу"));
    include_last_boundary_->SetValue(true);
    custom_fields->AddSpacer(0);
    custom_fields->Add(include_last_boundary_, 0, wxALIGN_CENTER_VERTICAL);
    inputs->Hide(custom_fields);

    auto* fields = add_settings_grid();
    generation_count_ = AddNumberField(panel, *fields, wxString::FromUTF8("Сколько сгенерировать"),
                                        1, 100000, 100);

    fields->Add(new wxStaticText(panel, wxID_ANY, wxString::FromUTF8("Словарь")),
                0, wxALIGN_CENTER_VERTICAL);
    const wxString choices[] = {"AVL", wxString::FromUTF8("Хеш-таблица")};
    backend_ = new wxChoice(panel, wxID_ANY, wxDefaultPosition, wxDefaultSize, 2, choices);
    backend_->SetSelection(0);
    fields->Add(backend_, 0, wxEXPAND);
    inputs->AddSpacer(6);

    auto* actions = new wxBoxSizer(wxHORIZONTAL);
    auto* generate = new wxButton(panel, wxID_ANY, wxString::FromUTF8("Сгенерировать"));
    auto* build = new wxButton(panel, wxID_ANY, wxString::FromUTF8("Построить"));
    actions->Add(generate, 0, wxRIGHT, 8);
    actions->Add(build, 0, wxRIGHT, 8);
    auto* compare = new wxButton(panel, wxID_ANY, wxString::FromUTF8("Сравнить"));
    actions->Add(compare);
    inputs->Add(actions, 0);
    auto* file_actions = new wxBoxSizer(wxHORIZONTAL);
    benchmark_file_ = new wxTextCtrl(panel, wxID_ANY, "data/students-100000.txt",
                                     wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
    benchmark_file_->SetHint(wxString::FromUTF8("Путь к файлу со студентами"));
    benchmark_file_->SetToolTip(wxString::FromUTF8("Перетащи файл или вставь его полный путь"));
    benchmark_file_->SetDropTarget(new StudentFileDropTarget(*benchmark_file_));
    file_actions->Add(benchmark_file_, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
    auto* compare_file = new wxButton(panel, wxID_ANY, wxString::FromUTF8("Сравнить файл"));
    file_actions->Add(compare_file, 0, wxALIGN_CENTER_VERTICAL);
    inputs->Add(file_actions, 0, wxEXPAND | wxTOP, 8);

    output->Add(new wxStaticText(panel, wxID_ANY, wxString::FromUTF8("Гистограмма")),
                0, wxBOTTOM, 6);
    chart_ = new wxScrolledWindow(panel, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                  wxVSCROLL);
    chart_->SetScrollRate(0, 12);
    auto* rows = new wxFlexGridSizer(3, 8, 10);
    rows->AddGrowableCol(1);
    chart_->SetSizer(rows);
    output->Add(chart_, 1, wxEXPAND);

    layout->Add(inputs, 3, wxEXPAND | wxALL, 12);
    layout->Add(output, 2, wxEXPAND | wxALL, 12);
    panel->SetSizer(layout);

    auto* frame_sizer = new wxBoxSizer(wxVERTICAL);
    frame_sizer->Add(panel, 1, wxEXPAND);
    SetSizer(frame_sizer);
    CreateStatusBar();
    SetMinSize(wxSize(720, 460));
    Centre();

    partition_mode_->Bind(wxEVT_CHOICE, [this, inputs, panel, fixed_fields, custom_fields](wxCommandEvent&) {
        const bool custom = partition_mode_->GetSelection() == kCustomBounds;
        inputs->Show(fixed_fields, !custom);
        inputs->Show(custom_fields, custom);
        panel->Layout();
    });

    generate->Bind(wxEVT_BUTTON, &MainFrame::OnGenerate, this);
    build->Bind(wxEVT_BUTTON, &MainFrame::OnBuild, this);
    compare->Bind(wxEVT_BUTTON, &MainFrame::OnCompare, this);
    compare_file->Bind(wxEVT_BUTTON, &MainFrame::OnCompareFile, this);
    benchmark_file_->Bind(wxEVT_TEXT_ENTER, &MainFrame::OnCompareFile, this);
}

HistogramSettings MainFrame::ReadSettings() const {
    HistogramSettings settings{first_year_->GetValue(), last_year_->GetValue(), width_->GetValue()};
    if (partition_mode_->GetSelection() == kCustomBounds) {
        auto& custom = settings.custom_partition.emplace();
        custom.include_last_boundary = include_last_boundary_->GetValue();
        const int max_year = Person::kMaxBirthYear + (custom.include_last_boundary ? 0 : 1);

        auto text = custom_bounds_->GetValue().ToStdString(wxConvUTF8);
        std::replace(text.begin(), text.end(), ',', ' ');
        std::istringstream input(text);
        std::string token;
        while (input >> token) {
            custom.boundaries.Append(ParseBirthYear(token, max_year));
        }
    }
    return settings;
}

MutableArraySequence<Student> MainFrame::ReadStudentInput() const {
    std::istringstream input(student_input_->GetValue().ToStdString(wxConvUTF8));
    return ReadStudents(input);
}

void MainFrame::OnGenerate(wxCommandEvent&) {
    try {
        const auto partition = BuildYearPartition(ReadSettings());
        std::mt19937 random{std::random_device{}()};
        const auto students = GenerateStudents(generation_count_->GetValue(),
                                               partition.boundaries.GetFirst(),
                                               partition.GetLastIncludedYear(), random);
        std::ostringstream text;
        WriteStudents(text, students);
        student_input_->ChangeValue(wxString::FromUTF8(text.str()));
        chart_->GetSizer()->Clear(true);
        chart_->FitInside();
        SetStatusText(wxString::FromUTF8("Новый список готов к подсчёту"));
    } catch (const std::exception& error) {
        wxMessageBox(wxString::FromUTF8(error.what()),
                     wxString::FromUTF8("Проверь границы"), wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::OnBuild(wxCommandEvent&) {
    try {
        const auto students = ReadStudentInput();
        const auto backend = backend_->GetSelection() == 0
            ? HistogramBackend::kAvl : HistogramBackend::kHash;
        ShowHistogram(Histogram(students, ReadSettings(), backend));
    } catch (const std::exception& error) {
        wxMessageBox(wxString::FromUTF8(error.what()),
                     wxString::FromUTF8("Проверь входные данные"), wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::OnCompare(wxCommandEvent&) {
    try {
        CompareStudents(ReadStudentInput());
    } catch (const std::exception& error) {
        wxMessageBox(wxString::FromUTF8(error.what()),
                     wxString::FromUTF8("Ошибка сравнения"), wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::OnCompareFile(wxCommandEvent&) {
    try {
        const auto selected = benchmark_file_->GetValue();
        if (selected.empty()) {
            throw std::invalid_argument("Перетащи файл в поле или вставь его полный путь.");
        }
        const auto requested = std::filesystem::u8path(selected.ToStdString(wxConvUTF8));
        const auto path = std::filesystem::u8path(LAB2_BENCHMARK_DIR) / requested;
        const auto students = [&] {
            const wxBusyCursor busy;
            std::ifstream input(path, std::ios::binary);
            if (!input) {
                throw std::runtime_error("Не удалось открыть файл\n" + path.u8string());
            }
            return ReadStudents(input);
        }();
        if (students.GetLength() == 0) {
            throw std::invalid_argument("В файле нет записей о студентах.");
        }
        SetStatusText(wxString::Format(wxString::FromUTF8("Файл прочитан · студентов %llu"),
            static_cast<unsigned long long>(students.GetLength())));
        CompareStudents(students, wxString::FromUTF8(path.filename().u8string()));
    } catch (const std::exception& error) {
        const auto message = wxString::FromUTF8(error.what());
        SetStatusText(message.BeforeFirst('\n'));
        wxMessageBox(message, wxString::FromUTF8("Ошибка сравнения файла"),
                     wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::CompareStudents(const Sequence<Student>& students, const wxString& source) {
    const auto settings = ReadSettings();
    const auto result = [&] {
        const wxBusyCursor busy;
        return RunBenchmark(students, settings);
    }();
    ShowBenchmark(this, result, source);
}

void MainFrame::ShowHistogram(const Histogram& histogram) {
    wxSizer* rows = chart_->GetSizer();
    rows->Clear(true);
    std::size_t highest = 1;
    std::size_t included = 0;

    const auto& partition = histogram.GetPartition();
    const auto interval_count = partition.GetIntervalCount();
    for (std::size_t index = 0; index < interval_count; ++index) {
        const auto count = histogram.GetFrequency(index);
        highest = std::max(highest, count);
        included += count;
    }

    const int bar_scale = 1000;
    for (std::size_t index = 0; index < interval_count; ++index) {
        const auto count = histogram.GetFrequency(index);
        const bool closed = partition.include_last_boundary && index + 1 == interval_count;
        const auto label = wxString::Format("[%d, %d", partition.boundaries[index],
                                           partition.boundaries[index + 1]) + (closed ? "]" : ")");
        rows->Add(new wxStaticText(chart_, wxID_ANY, label), 0, wxALIGN_CENTER_VERTICAL);

        auto* bar = new wxGauge(chart_, wxID_ANY, bar_scale);
        const double fraction = static_cast<double>(count) / static_cast<double>(highest);
        bar->SetValue(static_cast<int>(std::ceil(fraction * bar_scale)));
        rows->Add(bar, 0, wxEXPAND);

        const auto count_text = wxString::Format("%llu", static_cast<unsigned long long>(count));
        rows->Add(new wxStaticText(chart_, wxID_ANY, count_text), 0, wxALIGN_CENTER_VERTICAL);
    }

    chart_->FitInside();
    chart_->Scroll(0, 0);
    chart_->Layout();
    SetStatusText(wxString::Format(wxString::FromUTF8("В интервалах %llu   |   Вне диапазона %llu"),
        static_cast<unsigned long long>(included),
        static_cast<unsigned long long>(histogram.GetOutsideCount())));
}
