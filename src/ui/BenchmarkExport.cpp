#include "BenchmarkExport.hpp"

#include <stdexcept>

#include <wx/file.h>
#include <wx/log.h>
#include <wx/utils.h>

std::filesystem::path ExportBenchmarkFiles(const std::string& csv,
                                           const std::string& stem,
                                           const std::string& plot_script) {
    const auto directory = std::filesystem::u8path(LAB2_BENCHMARK_DIR);
    auto csv_path = directory / (stem + ".csv");
    auto png_path = directory / (stem + ".png");
    for (std::size_t number = 2; std::filesystem::exists(csv_path) ||
                                 std::filesystem::exists(png_path); ++number) {
        const auto name = stem + "-" + std::to_string(number);
        csv_path = directory / (name + ".csv");
        png_path = directory / (name + ".png");
    }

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

    const auto script_path = directory / plot_script;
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
    if (exit_code != 0 || !std::filesystem::is_regular_file(png_path) ||
        std::filesystem::file_size(png_path) == 0) {
        std::error_code cleanup_error;
        std::filesystem::remove(png_path, cleanup_error);
        throw std::runtime_error("Gnuplot не создал график. CSV сохранён\n" + csv_name);
    }
    return png_path;
}
