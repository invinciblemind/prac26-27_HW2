cmake_minimum_required(VERSION 3.20)

project(Functions VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(functions STATIC
    src/function.cpp
    src/factory.cpp
    src/basic_functions.cpp
    src/root.cpp
    src/plot.cpp
)
target_include_directories(functions PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_compile_features(functions PUBLIC cxx_std_17)

include(CTest)

if(BUILD_TESTING)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
        GIT_SHALLOW TRUE
    )
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(function_tests tests/function_test.cpp)
    target_link_libraries(function_tests PRIVATE functions GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(function_tests)

    add_executable(root_tests tests/root_test.cpp)
    target_link_libraries(root_tests PRIVATE functions GTest::gtest_main)
    gtest_discover_tests(root_tests)

    add_executable(plot_tests tests/plot_test.cpp)
    target_link_libraries(plot_tests PRIVATE functions GTest::gtest_main)
    gtest_discover_tests(plot_tests)
endif()
