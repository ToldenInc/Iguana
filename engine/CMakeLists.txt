cmake_minimum_required(VERSION 3.24)
project(IguanaEngine VERSION 0.2.0 LANGUAGES CXX)

option(IGUANA_BUILD_TESTS "Build Iguana engine tests" ON)

add_library(iguana_core
    src/core/node.cpp
    src/html/parser.cpp
)
add_library(Iguana::Core ALIAS iguana_core)

target_compile_features(iguana_core PUBLIC cxx_std_20)
target_include_directories(iguana_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
set_target_properties(iguana_core PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    target_compile_options(iguana_core PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(iguana_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(IGUANA_BUILD_TESTS)
    enable_testing()
    add_executable(iguana_core_tests
        tests/core/node_tests.cpp
        tests/html/parser_tests.cpp
    )
    target_link_libraries(iguana_core_tests PRIVATE Iguana::Core)
    add_test(NAME iguana_core_tests COMMAND iguana_core_tests)
endif()
