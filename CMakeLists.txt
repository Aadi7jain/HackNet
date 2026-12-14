# HackNet build configuration
# Authors: Aadi Jain, Parnika Settipalli
# CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
#
# Targets:
#   HackNet     terminal version
#   HackNetWeb  web dashboard on http://localhost:8080

cmake_minimum_required(VERSION 3.16)

project(HackNet LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

set(HACKNET_SOURCES
        src/Device.cpp
        src/Network.cpp
        src/Player.cpp
        src/Mission.cpp
        src/CommandParser.cpp
        src/Game.cpp
        src/SaveManager.cpp
)

add_executable(HackNet
        main.cpp
        ${HACKNET_SOURCES}
)

target_include_directories(HackNet PRIVATE include)

# Both versions share one save file, kept in the project's data/ folder.
set(HACKNET_SAVE_FILE "${CMAKE_CURRENT_SOURCE_DIR}/data/hacknet_scores.txt")

target_compile_definitions(HackNet PRIVATE
        HACKNET_SAVE_FILE="${HACKNET_SAVE_FILE}"
)

add_executable(HackNetWeb
        web_main.cpp
        ${HACKNET_SOURCES}
)

target_include_directories(HackNetWeb PRIVATE
        include
        external
)

target_compile_definitions(HackNetWeb PRIVATE
        HACKNET_WEB_DIR="${CMAKE_CURRENT_SOURCE_DIR}/web"
        HACKNET_SAVE_FILE="${HACKNET_SAVE_FILE}"
)

target_link_libraries(HackNetWeb PRIVATE Threads::Threads)

if(WIN32)
    target_compile_definitions(HackNetWeb PRIVATE
            _WIN32_WINNT=0x0A00
            WINVER=0x0A00
    )

    target_link_libraries(HackNetWeb PRIVATE ws2_32)
endif()
# ---------------------------------------------------------------
# Tests: run the HackNetTests target in CLion
# ---------------------------------------------------------------
add_executable(HackNetTests
        tests/test_main.cpp
        ${HACKNET_SOURCES}
)

target_include_directories(HackNetTests PRIVATE include)

enable_testing()
add_test(NAME HackNetTests COMMAND HackNetTests)