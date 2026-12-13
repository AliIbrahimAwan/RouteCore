# Top-level build: sets C++17, then builds src/ (core lib + GUI) and tests/.
cmake_minimum_required(VERSION 3.16)
project(RouterSimulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # lets the IDE find Qt headers

option(BUILD_GUI   "Build the Qt GUI"   ON)
option(BUILD_TESTS "Build unit tests"   ON)

add_subdirectory(src)

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
