cmake_minimum_required(VERSION 3.20)

if(POLICY CMP0167)
    cmake_policy(SET CMP0167 NEW)
endif()

project(lr3_cpp VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(LR3_BUILD_TESTS "Build unit tests" ON)
option(LR3_BUILD_BENCHMARKS "Build Google Benchmark benchmarks" ON)
option(LR3_ENABLE_COVERAGE "Instrument code for gcov/gcovr" OFF)
option(LR3_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

function(lr3_apply_coverage target)
    if(LR3_ENABLE_COVERAGE)
        target_compile_options(${target} PRIVATE --coverage -O0 -g)
        target_link_options(${target} PRIVATE --coverage)
    endif()
endfunction()

set(LR3_INCLUDE_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/task1/cpp/common
    ${CMAKE_CURRENT_SOURCE_DIR}/task1/cpp/task1_array
    ${CMAKE_CURRENT_SOURCE_DIR}/task1/cpp/task2_slist
    ${CMAKE_CURRENT_SOURCE_DIR}/task1/cpp/task3_dlist
    ${CMAKE_CURRENT_SOURCE_DIR}/task1/cpp/task4_queue
    ${CMAKE_CURRENT_SOURCE_DIR}/task1/cpp/task5_stack
    ${CMAKE_CURRENT_SOURCE_DIR}/task1/cpp/task6_hashtable
    ${CMAKE_CURRENT_SOURCE_DIR}/task1/cpp/task7_tree
    ${CMAKE_CURRENT_SOURCE_DIR}/task3/cpp
)

add_library(lr3 STATIC
    task1/cpp/task6_hashtable/hashtable.cpp
    task3/cpp/serialization.cpp
    task3/cpp/database.cpp
)

target_include_directories(lr3 PUBLIC ${LR3_INCLUDE_DIRS})
target_compile_options(lr3 PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
if(LR3_WARNINGS_AS_ERRORS)
    target_compile_options(lr3 PRIVATE -Werror)
endif()
lr3_apply_coverage(lr3)

add_executable(dbms task3/cpp/demo/main.cpp)
target_link_libraries(dbms PRIVATE lr3)
lr3_apply_coverage(dbms)

if(LR3_BUILD_TESTS)
    enable_testing()

    find_package(Boost 1.70 REQUIRED COMPONENTS unit_test_framework)
    find_package(GTest CONFIG REQUIRED)
    find_package(Catch2 3 CONFIG REQUIRED)

    add_executable(lr3_tests_boost task2/cpp/tests/boost_tests.cpp task2/cpp/tests/scenarios.cpp)
    target_link_libraries(lr3_tests_boost PRIVATE lr3 Boost::unit_test_framework)
    lr3_apply_coverage(lr3_tests_boost)
    add_test(NAME boost_tests COMMAND lr3_tests_boost)

    add_executable(lr3_tests_gtest task2/cpp/tests/gtest_tests.cpp task2/cpp/tests/scenarios.cpp)
    target_link_libraries(lr3_tests_gtest PRIVATE lr3 GTest::gtest_main)
    lr3_apply_coverage(lr3_tests_gtest)
    add_test(NAME gtest_tests COMMAND lr3_tests_gtest)

    add_executable(lr3_tests_catch2 task2/cpp/tests/catch2_tests.cpp task2/cpp/tests/scenarios.cpp)
    target_link_libraries(lr3_tests_catch2 PRIVATE lr3 Catch2::Catch2WithMain)
    lr3_apply_coverage(lr3_tests_catch2)
    add_test(NAME catch2_tests COMMAND lr3_tests_catch2)
endif()

if(LR3_BUILD_BENCHMARKS)
    find_package(benchmark CONFIG REQUIRED)
    add_executable(lr3_benchmarks task2/cpp/benchmarks/benchmarks.cpp)
    target_link_libraries(lr3_benchmarks PRIVATE lr3 benchmark::benchmark)
    if(LR3_ENABLE_COVERAGE)
        target_link_options(lr3_benchmarks PRIVATE --coverage)
    endif()
endif()
