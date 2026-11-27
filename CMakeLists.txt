cmake_minimum_required(VERSION 3.16)
project(three_diagonaly LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System)

add_executable(three_diagonaly
    interface.cpp
    GameLogic.cpp
)

target_link_libraries(three_diagonaly
    PRIVATE
        SFML::Graphics
        SFML::Window
        SFML::System
)
