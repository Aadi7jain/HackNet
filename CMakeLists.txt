
cmake_minimum_required(VERSION 3.20)

project(HackNet)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(HackNet
        main.cpp
        src/Player.cpp
        src/Device.cpp
        src/Network.cpp
        src/CommandParser.cpp
)

target_include_directories(HackNet PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
