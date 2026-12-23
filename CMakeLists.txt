cmake_minimum_required(VERSION 3.27)
project(Lab2 LANGUAGES CXX)

add_library(lab2_core src/Histogram.cpp src/IntervalHistogram.cpp src/StudentData.cpp
    src/HttpAnalyzer.cpp benchmarks/Benchmark.cpp)
target_compile_features(lab2_core PUBLIC cxx_std_17)
target_include_directories(lab2_core PUBLIC include benchmarks)

option(LAB2_BUILD_GUI "Build the wxWidgets application" ON)
if(LAB2_BUILD_GUI)
    find_package(wxWidgets REQUIRED COMPONENTS core base)
    find_program(LAB2_GNUPLOT_EXECUTABLE NAMES gnuplot PATHS /opt/homebrew/bin /usr/local/bin)
    if(NOT LAB2_GNUPLOT_EXECUTABLE)
        set(LAB2_GNUPLOT_EXECUTABLE gnuplot)
    endif()
    add_executable(lab2 MACOSX_BUNDLE src/main.cpp src/ui/MainFrame.cpp src/ui/HttpDialog.cpp
        src/ui/BenchmarkExport.cpp)
    target_link_libraries(lab2 PRIVATE lab2_core wxWidgets::wxWidgets)
    target_compile_definitions(lab2 PRIVATE
        LAB2_BENCHMARK_DIR="${CMAKE_CURRENT_SOURCE_DIR}/benchmarks"
        LAB2_GNUPLOT_EXECUTABLE="${LAB2_GNUPLOT_EXECUTABLE}"
    )
endif()


include(CTest)
if(BUILD_TESTING)
    find_package(GTest 1.17 CONFIG QUIET)
    if(NOT TARGET GTest::gtest_main)
        include(FetchContent)
        set(BUILD_GMOCK OFF CACHE BOOL "Build GoogleMock")
        set(INSTALL_GTEST OFF CACHE BOOL "Install GoogleTest")
        if(MSVC)
            set(gtest_force_shared_crt ON CACHE BOOL "Use the shared MSVC runtime")
        endif()
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
            URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
            SYSTEM
        )
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(lab2_tests
        tests/DictionaryTests.cpp
        tests/HistogramTests.cpp
        tests/BenchmarkTests.cpp
        tests/StudentDataTests.cpp
        tests/HttpAnalyzerTests.cpp
    )
    target_link_libraries(lab2_tests PRIVATE lab2_core GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(lab2_tests DISCOVERY_MODE PRE_TEST NO_PRETTY_VALUES)
endif()
