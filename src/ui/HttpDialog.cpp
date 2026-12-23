#include "HttpDialog.hpp"
#include "BenchmarkExport.hpp"
#include "HistogramView.hpp"

#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <stdexcept>

#include <wx/button.h>
#include <wx/choice.h>
#include <wx/filedlg.h>
#include <wx/font.h>
#include <wx/listctrl.h>
#include <wx/msgdlg.h>
#include <wx/notebook.h>
#include <wx/panel.h>
#include <wx/spinctrl.h>
#include <wx/textctrl.h>
#include <wx/utils.h>

namespace {

wxSpinCtrl* NumberField(wxWindow* parent, wxSizer& fields, const wxString& title,
                        int min, int max, int value) {
    fields.Add(new wxStaticText(parent, wxID_ANY, title), 0, wxALIGN_CENTER_VERTICAL);
    auto* field = new wxSpinCtrl(parent, wxID_ANY, wxEmptyString, wxDefaultPosition,
                                 wxDefaultSize, wxSP_ARROW_KEYS, min, max, value);
    fields.Add(field, 0, wxEXPAND);
    return field;
}

wxString CountText(std::size_t count) {
    return wxString::Format("%llu", static_cast<unsigned long long>(count));
}

} // namespace

HttpDialog::HttpDialog(wxWindow* parent)
    : wxDialog(parent, wxID_ANY, wxString::FromUTF8("Анализ HTTP-запросов"),
               wxDefaultPosition, wxSize(1200, 700),
               wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER | wxMAXIMIZE_BOX) {
    auto* layout = new wxBoxSizer(wxHORIZONTAL);
    auto* input = new wxBoxSizer(wxVERTICAL);
    auto* output = new wxBoxSizer(wxVERTICAL);

    input->Add(new wxStaticText(this, wxID_ANY, wxString::FromUTF8("Журнал запросов")), 0, wxBOTTOM, 5);
    input->Add(new wxStaticText(this, wxID_ANY,
        wxString::FromUTF8("Формат строки: метод /путь HTTP-код время (мс)")), 0, wxBOTTOM, 8);
    log_ = new wxTextCtrl(this, wxID_ANY,
        "GET /catalog 200 34\nGET /catalog 200 81\nPOST /orders 503 314\n"
        "GET /catalog?page=2 200 100\nGET /profile 401 45\nPOST /orders 201 250\n"
        "GET /profile 200 55\nGET /catalog 504 650\n",
        wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_DONTWRAP);
    log_->SetFont(wxFontInfo(11).Family(wxFONTFAMILY_TELETYPE));
    input->Add(log_, 1, wxEXPAND | wxBOTTOM, 12);

    auto* file_actions = new wxBoxSizer(wxHORIZONTAL);
    auto* open = new wxButton(this, wxID_ANY, wxString::FromUTF8("Открыть журнал…"));
    auto* generate = new wxButton(this, wxID_ANY, wxString::FromUTF8("Сгенерировать"));
    file_actions->Add(open, 1, wxRIGHT, 8);
    file_actions->Add(generate, 1);
    input->Add(file_actions, 0, wxEXPAND | wxBOTTOM, 10);

    auto* fields = new wxFlexGridSizer(2, 8, 10);
    fields->AddGrowableCol(1);
    generation_count_ = NumberField(this, *fields, wxString::FromUTF8("Запросов для генерации"),
                                    1, 100000, 10000);
    upper_ms_ = NumberField(this, *fields, wxString::FromUTF8("Верхняя граница, мс (исключая)"),
                            1, 600000, 500);
    width_ms_ = NumberField(this, *fields, wxString::FromUTF8("Ширина интервала, мс"),
                            1, 600000, 100);
    fields->Add(new wxStaticText(this, wxID_ANY, wxString::FromUTF8("Словарь")),
                0, wxALIGN_CENTER_VERTICAL);
    const wxString choices[] = {"AVL", wxString::FromUTF8("Хеш-таблица")};
    backend_ = new wxChoice(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, 2, choices);
    backend_->SetSelection(0);
    fields->Add(backend_, 0, wxEXPAND);
    input->Add(fields, 0, wxEXPAND | wxBOTTOM, 12);

    auto* actions = new wxBoxSizer(wxHORIZONTAL);
    auto* analyze = new wxButton(this, wxID_ANY, wxString::FromUTF8("Анализировать"));
    auto* compare = new wxButton(this, wxID_ANY, wxString::FromUTF8("Сравнить AVL и хеш"));
    actions->Add(analyze, 1, wxRIGHT, 8);
    actions->Add(compare, 1);
    input->Add(actions, 0, wxEXPAND);

    summary_ = new wxStaticText(this, wxID_ANY, wxEmptyString);
    output->Add(summary_, 0, wxEXPAND | wxBOTTOM, 8);

    auto* notebook = new wxNotebook(this, wxID_ANY);
    auto* histogram_page = new wxPanel(notebook);
    auto* histogram_layout = new wxBoxSizer(wxVERTICAL);
    histogram_layout->Add(new wxStaticText(histogram_page, wxID_ANY,
        wxString::FromUTF8("Распределение времени ответа всех запросов, мс")), 0, wxALL, 8);
    chart_ = new wxScrolledWindow(histogram_page, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxVSCROLL);
    chart_->SetScrollRate(0, 12);
    auto* rows = new wxFlexGridSizer(3, 10, 10);
    rows->AddGrowableCol(1);
    chart_->SetSizer(rows);
    histogram_layout->Add(chart_, 1, wxEXPAND | wxALL, 8);
    interval_summary_ = new wxStaticText(histogram_page, wxID_ANY, wxEmptyString);
    histogram_layout->Add(interval_summary_, 0, wxEXPAND | wxALL, 8);
    histogram_page->SetSizer(histogram_layout);
    notebook->AddPage(histogram_page, wxString::FromUTF8("Гистограмма"));

    table_ = new wxListCtrl(notebook, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT);
    table_->AppendColumn(wxString::FromUTF8("Метод"), wxLIST_FORMAT_LEFT, 70);
    table_->AppendColumn(wxString::FromUTF8("Путь"), wxLIST_FORMAT_LEFT, 180);
    table_->AppendColumn(wxString::FromUTF8("Запросы"), wxLIST_FORMAT_RIGHT, 75);
    table_->AppendColumn("4xx", wxLIST_FORMAT_RIGHT, 48);
    table_->AppendColumn("5xx", wxLIST_FORMAT_RIGHT, 48);
    table_->AppendColumn(wxString::FromUTF8("Ошибки %"), wxLIST_FORMAT_RIGHT, 85);
    table_->AppendColumn(wxString::FromUTF8("Сред. мс"), wxLIST_FORMAT_RIGHT, 85);
    table_->AppendColumn(wxString::FromUTF8("Макс. мс"), wxLIST_FORMAT_RIGHT, 85);
    notebook->AddPage(table_, wxString::FromUTF8("По адресам"));
    output->Add(notebook, 1, wxEXPAND);

    benchmark_ = new wxStaticText(this, wxID_ANY, wxEmptyString);
    output->Add(benchmark_, 0, wxEXPAND | wxTOP, 8);
    layout->Add(input, 2, wxEXPAND | wxALL, 14);
    layout->Add(output, 3, wxEXPAND | wxALL, 14);
    SetSizer(layout);
    SetMinSize(wxSize(1000, 540));
    CentreOnParent();

    open->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { OpenFile(); });
    generate->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Generate(); });
    analyze->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Analyze(false); });
    compare->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Analyze(true); });
    log_->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { MarkDirty(); });
    upper_ms_->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { MarkDirty(); });
    width_ms_->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { MarkDirty(); });
    backend_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { MarkDirty(); });
    Analyze(false);
}

void HttpDialog::MarkDirty() {
    summary_->SetLabel(wxString::FromUTF8("Данные или настройки изменены. Нажми «Анализировать»."));
    benchmark_->SetLabel(wxEmptyString);
    Layout();
}

void HttpDialog::OpenFile() {
    wxFileDialog dialog(this, wxString::FromUTF8("Открыть журнал HTTP-запросов"), wxEmptyString,
                        wxEmptyString, "Log files (*.log;*.txt)|*.log;*.txt|All files (*.*)|*.*",
                        wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (dialog.ShowModal() != wxID_OK) {
        return;
    }
    try {
        std::ifstream input(std::filesystem::u8path(dialog.GetPath().ToStdString(wxConvUTF8)),
                            std::ios::binary);
        if (!input) {
            throw std::runtime_error("Не удалось открыть журнал.");
        }
        std::ostringstream buffer;
        buffer << input.rdbuf();
        if (input.bad() || buffer.bad()) {
            throw std::runtime_error("Не удалось прочитать журнал.");
        }
        const auto bytes = buffer.str();
        const auto text = wxString::FromUTF8(bytes);
        if (!bytes.empty() && text.empty()) {
            throw std::runtime_error("Ожидается текстовый журнал в UTF-8.");
        }
        log_->ChangeValue(text);
        MarkDirty();
    } catch (const std::exception& error) {
        wxMessageBox(wxString::FromUTF8(error.what()), wxString::FromUTF8("Ошибка чтения"),
                     wxOK | wxICON_ERROR, this);
    }
}

void HttpDialog::Generate() {
    try {
        std::mt19937 random{std::random_device{}()};
        std::ostringstream text;
        GenerateHttpLog(text, generation_count_->GetValue(), random);
        log_->ChangeValue(wxString::FromUTF8(text.str()));
        MarkDirty();
    } catch (const std::exception& error) {
        wxMessageBox(wxString::FromUTF8(error.what()), wxString::FromUTF8("Ошибка генерации"),
                     wxOK | wxICON_ERROR, this);
    }
}

void HttpDialog::Analyze(bool compare) {
    benchmark_->SetLabel(wxEmptyString);
    try {
        const HttpSettings settings{upper_ms_->GetValue(), width_ms_->GetValue()};
        if ((settings.upper_ms - 1) / settings.width_ms + 1 > 200) {
            throw std::invalid_argument("Для отображения графика увеличь ширину: не более 200 интервалов.");
        }
        const wxBusyCursor busy;
        std::istringstream input(log_->GetValue().ToStdString(wxConvUTF8));
        const auto requests = ReadHttpRequests(input);
        const auto backend = backend_->GetSelection() == 0 ? DictionaryBackend::kAvl : DictionaryBackend::kHash;
        const HttpAnalysis analysis(requests, settings, backend);
        ShowAnalysis(analysis);
        if (compare) {
            const auto timings = CompareHttpDictionaries(requests, settings);
            benchmark_->SetLabel(wxString::Format(wxString::FromUTF8(
                "AVL %.3f мкс   |   Хеш %.3f мкс\nМедиана %llu замеров, результаты совпали."),
                timings.avl_us, timings.hash_us, static_cast<unsigned long long>(kBenchmarkRuns)));
            try {
                std::ostringstream csv;
                WriteHttpBenchmarkCsv(csv, analysis, settings, timings);
                const auto png = ExportBenchmarkFiles(csv.str(), "http-benchmark", "plot-http-benchmark.gp");
                benchmark_->SetLabel(benchmark_->GetLabel() + wxString::FromUTF8(
                    "\nCSV и PNG сохранены в benchmarks/") + wxString::FromUTF8(png.stem().u8string()) + ".*");
                if (!wxLaunchDefaultApplication(wxString::FromUTF8(png.u8string()))) {
                    throw std::runtime_error("График сохранён. Не удалось открыть PNG\n" + png.u8string());
                }
            } catch (const std::exception& error) {
                wxMessageBox(wxString::FromUTF8(error.what()), wxString::FromUTF8("Ошибка экспорта"),
                             wxOK | wxICON_ERROR, this);
            }
        }
        Layout();
    } catch (const std::exception& error) {
        summary_->SetLabel(wxString::FromUTF8("Анализ не выполнен. Проверь входные данные."));
        Layout();
        wxMessageBox(wxString::FromUTF8(error.what()), wxString::FromUTF8("Ошибка анализа"),
                     wxOK | wxICON_ERROR, this);
    }
}

void HttpDialog::ShowAnalysis(const HttpAnalysis& analysis) {
    const auto included = DrawHistogram(*chart_, analysis);
    const auto& total = analysis.GetTotal();
    summary_->SetLabel(wxString::Format(wxString::FromUTF8(
        "Запросов %s   |   Адресов %s   |   Ошибок %.1f%%\nСреднее время %.1f мс   |   Макс. %d мс"),
        CountText(total.count), CountText(analysis.GetEndpoints().GetCount()),
        total.ErrorPercent(), total.AverageMs(), total.max_ms));
    interval_summary_->SetLabel(wxString::Format(wxString::FromUTF8("В интервалах %s   |   Вне диапазона %s"),
        CountText(included), CountText(analysis.GetOutsideCount())));

    auto endpoints = analysis.GetEndpoints();
    if (endpoints.GetCount() > 1) {
        std::sort(endpoints.begin(), endpoints.end());
    }
    table_->Freeze();
    table_->DeleteAllItems();
    long row = 0;
    for (const auto& key : endpoints) {
        const auto& stats = analysis.GetStats(key);
        table_->InsertItem(row, wxString::FromUTF8(key.method));
        table_->SetItem(row, 1, wxString::FromUTF8(key.path));
        table_->SetItem(row, 2, CountText(stats.count));
        table_->SetItem(row, 3, CountText(stats.client_errors));
        table_->SetItem(row, 4, CountText(stats.server_errors));
        table_->SetItem(row, 5, wxString::Format("%.1f", stats.ErrorPercent()));
        table_->SetItem(row, 6, wxString::Format("%.1f", stats.AverageMs()));
        table_->SetItem(row, 7, wxString::Format("%d", stats.max_ms));
        ++row;
    }
    table_->Thaw();
}
