#pragma once

#include <filesystem>
#include <string>

std::filesystem::path ExportBenchmarkFiles(const std::string& csv,
                                           const std::string& stem,
                                           const std::string& plot_script);
