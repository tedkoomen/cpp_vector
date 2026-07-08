cmake_minimum_required(VERSION 3.14)

project(custom_vector LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(vector_demo main.cpp)
target_include_directories(vector_demo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

enable_testing()

find_package(GTest QUIET)

if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

add_executable(vector_tests tests/vector_test.cpp)
target_include_directories(vector_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(vector_tests PRIVATE GTest::gtest_main)

add_executable(matching_engine_tests tests/matching_engine_test.cpp)
target_include_directories(matching_engine_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(matching_engine_tests PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(vector_tests)
gtest_discover_tests(matching_engine_tests)
