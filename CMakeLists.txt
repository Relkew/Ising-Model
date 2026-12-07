cmake_minimum_required(VERSION 3.28)
project(Project_7)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 3 COMPONENTS Graphics REQUIRED)

add_executable(Project_7 main.cpp
        IsingModel.cpp
        IsingModel.h
)

target_link_libraries(Project_7 PRIVATE SFML::Graphics)