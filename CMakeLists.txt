cmake_minimum_required(VERSION 3.20)

project(dz1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic -Werror)
include_directories(include)

add_executable(program src/main.cpp)
target_include_directories(program PRIVATE examples/sequence)

add_executable(start_benchs EXCLUDE_FROM_ALL benchmarks/start_benchs.cpp benchmarks/benchmarks.cpp)
target_include_directories(start_benchs PRIVATE examples/sequence)
set_target_properties(start_benchs PROPERTIES INTERPROCEDURAL_OPTIMIZATION FALSE)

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

    add_executable(tests_runner
        tests/shared_ptr/access.cpp
        tests/shared_ptr/arrays.cpp
        tests/shared_ptr/assignment.cpp
        tests/shared_ptr/constructors.cpp
        tests/shared_ptr/ownership.cpp
        tests/unique_ptr/access.cpp
        tests/unique_ptr/arrays.cpp
        tests/unique_ptr/assignment.cpp
        tests/unique_ptr/constructors.cpp
        tests/unique_ptr/ownership.cpp
    )
    target_include_directories(tests_runner PRIVATE examples/sequence)
    target_link_libraries(tests_runner PRIVATE GTest::gtest_main)
    gtest_discover_tests(tests_runner)

    add_executable(allocation_tests tests/shared_ptr/allocation.cpp)
    target_link_libraries(allocation_tests PRIVATE GTest::gtest_main)
    gtest_discover_tests(allocation_tests)

    foreach(operation RAW MOVE REPLACE)
        add_test(NAME UniquePtrNonvirtualBase.${operation}
            COMMAND ${CMAKE_CXX_COMPILER} -std=c++17 -fsyntax-only
                -I${CMAKE_CURRENT_SOURCE_DIR}/include -DREJECT_${operation}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/unique_ptr/rejected_upcasts.cpp)
        set_tests_properties(UniquePtrNonvirtualBase.${operation} PROPERTIES WILL_FAIL TRUE)
    endforeach()
endif()
