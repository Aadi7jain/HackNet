
cmake_minimum_required(VERSION 3.16)

project(HackNet)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(HackNet
        main.cpp
        src/Player.cpp
        src/Device.cpp
        src/Network.cpp
        src/CommandParser.cpp
        src/Mission.cpp
)

target_include_directories(HackNet PRIVATE include)
