cmake_minimum_required(VERSION 3.22)
project(snake2_0)


set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System)


add_executable(snake2_0 main.cpp
)


target_link_libraries(snake2_0 PRIVATE SFML::Graphics SFML::Window SFML::System)
