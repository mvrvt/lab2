#include "MainFrame.hpp"

#include "Benchmark.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>

#include <wx/button.h>
#include <wx/choice.h>
#include <wx/dialog.h>
#include <wx/filedlg.h>
#include <wx/gauge.h>
#include <wx/msgdlg.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/utils.h>

namespace {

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

void SaveBenchmark(wxWindow* parent, const BenchmarkResult& result) {
    wxFileDialog file(parent, wxString::FromUTF8("Сохранить замеры"), wxEmptyString,
                      "benchmark.csv", "CSV (*.csv)|*.csv",
                      wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    if (file.ShowModal() != wxID_OK) {
        return;
    }

    const auto path = std::filesystem::u8path(file.GetPath().ToStdString(wxConvUTF8));
    std::ofstream output(path);
    WriteBenchmarkCsv(output, result);
    output.close();
    if (!output) {
        throw std::runtime_error("Не удалось сохранить CSV");
    }
}

void ShowBenchmark(wxWindow* parent, const BenchmarkResult& result) {
    wxDialog dialog(parent, wxID_ANY, wxString::FromUTF8("Сравнение AVL и хеш-таблицы"));
    auto* layout = new wxBoxSizer(wxVERTICAL);
    const auto summary = wxString::Format(
        wxString::FromUTF8("Студентов %llu   |   Интервалы %d–%d   |   Ширина %d"),
        static_cast<unsigned long long>(result.student_count),
        result.settings.first_year, result.settings.last_year, result.settings.width);
    layout->Add(new wxStaticText(&dialog, wxID_ANY, summary), 0, wxALL, 12);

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
    auto* save = new wxButton(&dialog, wxID_SAVE, wxString::FromUTF8("Сохранить CSV"));
    actions->Add(save, 0, wxRIGHT, 8);
    actions->Add(new wxButton(&dialog, wxID_CANCEL, wxString::FromUTF8("Закрыть")));
    layout->Add(actions, 0, wxLEFT | wxRIGHT | wxBOTTOM | wxALIGN_RIGHT, 12);

    save->Bind(wxEVT_BUTTON, [&dialog, &result](wxCommandEvent&) {
        try {
            SaveBenchmark(&dialog, result);
        } catch (const std::exception& error) {
            wxMessageBox(wxString::FromUTF8(error.what()), wxString::FromUTF8("Ошибка сохранения"),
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
        wxString::FromUTF8("Годы рождения, по одному на студента")), 0, wxBOTTOM, 6);
    years_ = new wxTextCtrl(panel, wxID_ANY, "2000\n2004\n2005\n2015\n2017",
                            wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE);
    inputs->Add(years_, 1, wxEXPAND | wxBOTTOM, 12);

    auto* fields = new wxFlexGridSizer(2, 6, 12);
    fields->AddGrowableCol(1);
    const int min_year = Person::kMinBirthYear;
    const int max_year = Person::kMaxBirthYear;
    first_year_ = AddNumberField(panel, *fields, wxString::FromUTF8("Начальный год"),
                                 min_year, max_year, 2000);
    last_year_ = AddNumberField(panel, *fields, wxString::FromUTF8("Конечный год"),
                                min_year, max_year, 2016);
    width_ = AddNumberField(panel, *fields, wxString::FromUTF8("Ширина интервала"),
                             1, max_year - min_year + 1, 5);
    generation_count_ = AddNumberField(panel, *fields, wxString::FromUTF8("Сколько сгенерировать"),
                                        1, 100000, 100);

    fields->Add(new wxStaticText(panel, wxID_ANY, wxString::FromUTF8("Словарь")),
                0, wxALIGN_CENTER_VERTICAL);
    const wxString choices[] = {"AVL", wxString::FromUTF8("Хеш-таблица")};
    backend_ = new wxChoice(panel, wxID_ANY, wxDefaultPosition, wxDefaultSize, 2, choices);
    backend_->SetSelection(0);
    fields->Add(backend_, 0, wxEXPAND);
    inputs->Add(fields, 0, wxEXPAND | wxBOTTOM, 12);

    auto* actions = new wxBoxSizer(wxHORIZONTAL);
    auto* generate = new wxButton(panel, wxID_ANY, wxString::FromUTF8("Сгенерировать"));
    auto* build = new wxButton(panel, wxID_ANY, wxString::FromUTF8("Построить"));
    actions->Add(generate, 0, wxRIGHT, 8);
    actions->Add(build, 0, wxRIGHT, 8);
    auto* compare = new wxButton(panel, wxID_ANY, wxString::FromUTF8("Сравнить"));
    actions->Add(compare);
    inputs->Add(actions, 0);

    output->Add(new wxStaticText(panel, wxID_ANY, wxString::FromUTF8("Гистограмма")),
                0, wxBOTTOM, 6);
    chart_ = new wxScrolledWindow(panel, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                  wxVSCROLL);
    chart_->SetScrollRate(0, 12);
    auto* rows = new wxFlexGridSizer(3, 8, 10);
    rows->AddGrowableCol(1);
    chart_->SetSizer(rows);
    output->Add(chart_, 1, wxEXPAND);

    layout->Add(inputs, 1, wxEXPAND | wxALL, 12);
    layout->Add(output, 1, wxEXPAND | wxALL, 12);
    panel->SetSizer(layout);

    auto* frame_sizer = new wxBoxSizer(wxVERTICAL);
    frame_sizer->Add(panel, 1, wxEXPAND);
    SetSizer(frame_sizer);
    CreateStatusBar();
    SetMinSize(wxSize(720, 460));
    Centre();

    generate->Bind(wxEVT_BUTTON, &MainFrame::OnGenerate, this);
    build->Bind(wxEVT_BUTTON, &MainFrame::OnBuild, this);
    compare->Bind(wxEVT_BUTTON, &MainFrame::OnCompare, this);
}

HistogramSettings MainFrame::ReadSettings() const {
    return {first_year_->GetValue(), last_year_->GetValue(), width_->GetValue()};
}

MutableArraySequence<Student> MainFrame::ReadStudents() const {
    MutableArraySequence<Student> students;
    std::istringstream input(years_->GetValue().ToStdString(wxConvUTF8));
    std::string token;

    while (input >> token) {
        int year = 0;
        const char* end = token.data() + token.size();
        const auto parsed = std::from_chars(token.data(), end, year);
        if (parsed.ec != std::errc{} || parsed.ptr != end ||
            year < Person::kMinBirthYear || year > Person::kMaxBirthYear) {
            throw std::invalid_argument(
                "Укажи целые годы от " + std::to_string(Person::kMinBirthYear) +
                " до " + std::to_string(Person::kMaxBirthYear) + ".");
        }

        Student student;
        student.birth_year = year;
        students.Append(student);
    }

    return students;
}

void MainFrame::OnGenerate(wxCommandEvent&) {
    const auto settings = ReadSettings();
    if (settings.first_year > settings.last_year) {
        wxMessageBox(wxString::FromUTF8("Начальный год должен быть не больше конечного."),
                     wxString::FromUTF8("Проверь границы"), wxOK | wxICON_ERROR, this);
        return;
    }

    std::mt19937 random{std::random_device{}()};
    std::uniform_int_distribution<int> year(settings.first_year, settings.last_year);
    std::ostringstream text;
    const int count = generation_count_->GetValue();
    for (int i = 0; i < count; ++i) {
        text << year(random) << '\n';
    }

    const std::string generated = text.str();
    years_->SetValue(wxString::FromUTF8(generated.c_str()));
    chart_->GetSizer()->Clear(true);
    chart_->FitInside();
    SetStatusText(wxString::FromUTF8("Новый список готов к подсчёту"));
}

void MainFrame::OnBuild(wxCommandEvent&) {
    try {
        const auto students = ReadStudents();
        const auto backend = backend_->GetSelection() == 0
            ? HistogramBackend::kAvl : HistogramBackend::kHash;
        ShowHistogram(BuildHistogram(students, ReadSettings(), backend));
    } catch (const std::exception& error) {
        wxMessageBox(wxString::FromUTF8(error.what()),
                     wxString::FromUTF8("Проверь входные данные"), wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::OnCompare(wxCommandEvent&) {
    try {
        const auto students = ReadStudents();
        const auto settings = ReadSettings();
        const auto result = [&] {
            const wxBusyCursor busy;
            return RunBenchmark(students, settings);
        }();
        ShowBenchmark(this, result);
    } catch (const std::exception& error) {
        wxMessageBox(wxString::FromUTF8(error.what()),
                     wxString::FromUTF8("Ошибка сравнения"), wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::ShowHistogram(const HistogramResult& result) {
    wxSizer* rows = chart_->GetSizer();
    rows->Clear(true);
    std::size_t highest = 1;
    std::size_t included = 0;

    for (const YearRange& range : result.ranges) {
        const auto count = result.counts->Get(range);
        highest = std::max(highest, count);
        included += count;
    }

    const int bar_scale = 1000;
    for (const YearRange& range : result.ranges) {
        const auto count = result.counts->Get(range);
        const auto label = wxString::Format("%d-%d", range.first_year, range.last_year);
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
        static_cast<unsigned long long>(result.outside_count)));
}
