cmake_minimum_required(VERSION 4.0)
project(Laba4)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_library(tasks STATIC
        common/stopwatch.h
        first/first.h
        first/first.cpp
        first/primitives.h
        first/primitives.cpp
        first/race.h
        first/race.cpp
        second/second.h
        second/second.cpp
        second/domino.h
        second/domino.cpp
        third/third.h
        third/third.cpp
        third/banker.h
        third/banker.cpp)
target_link_libraries(tasks PUBLIC Threads::Threads)

add_executable(laba4 main.cpp)
target_link_libraries(laba4 tasks)
set_target_properties(laba4 PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})

include(FetchContent)
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(benchmark
        URL https://github.com/google/benchmark/archive/refs/tags/v1.9.4.zip)
FetchContent_MakeAvailable(benchmark)

add_executable(bench bench/bench.cpp)
target_link_libraries(bench tasks benchmark::benchmark_main)
