cmake_minimum_required(VERSION 3.20)
project(LimitOrderBookSim VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTS "Build the test suite" ON)

include(CTest)

# Enable sanitizers for debug builds when using GCC/Clang
if (CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    option(ENABLE_SANITIZERS "Enable address/undefined sanitizers" OFF)
    if (ENABLE_SANITIZERS AND CMAKE_BUILD_TYPE MATCHES "Debug")
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif ()
endif ()

add_library(lob STATIC
    src/event_stream.cpp
    src/execution_report.cpp
    src/limit_order_book.cpp
    src/metrics.cpp
    src/order.cpp
    src/simulation.cpp
)

target_include_directories(lob PUBLIC include)

target_compile_options(lob PRIVATE
    $<$<CXX_COMPILER_ID:Clang,AppleClang,GNU>:-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion>
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
)

add_executable(lob_sim src/main.cpp)
target_link_libraries(lob_sim PRIVATE lob)

if (BUILD_TESTS)
    enable_testing()
    add_executable(lob_tests tests/test_limit_order_book.cpp)
    target_link_libraries(lob_tests PRIVATE lob)
    add_test(NAME lob_unit_tests COMMAND lob_tests)
endif ()
