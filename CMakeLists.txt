cmake_minimum_required(VERSION 3.20)

project(dz1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic -Werror)
include_directories(include)

add_executable(program src/main.cpp)
target_include_directories(program PRIVATE examples/sequence)

add_executable(pointer_benchmarks benchmarks/benchmark.cpp benchmarks/consumer.cpp)
add_executable(pointer_memory_benchmarks benchmarks/memory_benchmark.cpp)
set_target_properties(pointer_benchmarks pointer_memory_benchmarks PROPERTIES
    INTERPROCEDURAL_OPTIMIZATION FALSE)

add_library(benchmark_results STATIC benchmarks/results.cpp)
add_executable(pointer_benchmark_report benchmarks/report.cpp)
target_link_libraries(pointer_benchmark_report PRIVATE benchmark_results)
add_executable(pointer_benchmark_check benchmarks/check_benchmarks.cpp)
target_link_libraries(pointer_benchmark_check PRIVATE benchmark_results)

option(BUILD_TESTING "Build unit tests" ON)
if(BUILD_TESTING)
    include(FetchContent)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()
    include(GoogleTest)

    add_executable(tests_runner tests/smrt_ptr_tests.cpp tests/pointer_extension_tests.cpp)
    target_include_directories(tests_runner PRIVATE examples/sequence)
    target_link_libraries(tests_runner PRIVATE GTest::gtest_main)
    gtest_discover_tests(tests_runner)

    add_executable(allocation_tests tests/allocation_tests.cpp)
    target_link_libraries(allocation_tests PRIVATE GTest::gtest_main)
    gtest_discover_tests(allocation_tests)
endif()
