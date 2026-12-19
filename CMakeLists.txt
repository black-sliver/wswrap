# Why write a simple Makefile or bash script if you can write hundreds of lines of CMake?
cmake_minimum_required(VERSION 3.10)

# NOTE: you currently need to add dependencies listed in the README.md to your target yourself.
#       See test/ for a (somewhat incomplete) example.

# TODO: make NO_SSL and NO_COMPRESSION options in cmake?

project("wswrap" VERSION 1.3.0
        DESCRIPTION "Wrapper around zaphoyd/websocketpp and black-sliver/wsjs that allows easy websocket client use."
        HOMEPAGE_URL "https://github.com/black-sliver/wswrap")

include(GNUInstallDirs)

option(WSWRAP_BUILD_TESTING "build and run wswrap tests" OFF)

if(EMSCRIPTEN)
add_library(wswrap INTERFACE
        include/wswrap.hpp
        include/wswrap_wsjs.hpp
        subprojects/wsjs/wsjs.hpp)
else()
add_library(wswrap INTERFACE
        include/wswrap.hpp
        include/wswrap_websocketpp.hpp)
endif()

target_include_directories(
        wswrap
        INTERFACE 
        "\$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>")

if (WSWRAP_BUILD_TESTING)
    enable_testing()
    add_subdirectory(test)
endif()
