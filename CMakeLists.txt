cmake_minimum_required(VERSION 3.16)

project(TodayOne VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt5 REQUIRED COMPONENTS Widgets)

add_executable(TodayOne WIN32
    src/main.cpp
    src/Task.h
    src/TodayOneWindow.h
    src/TodayOneWindow.cpp
)

target_link_libraries(TodayOne PRIVATE Qt5::Widgets)

if(MSVC)
    target_compile_options(TodayOne PRIVATE /utf-8)
endif()
