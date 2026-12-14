/**
 * @file    CommandParser.cpp
 * @brief   Implementation of the CommandParser class.
 * @author  Parnika Settipalli
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 */

#include "CommandParser.h"

#include <sstream>
#include <algorithm>
#include <cctype>

std::string CommandParser::parseCommand(
    const std::string& input
) const {
    std::istringstream stream(input);

    std::string command;

    stream >> command;

    std::transform(
        command.begin(),
        command.end(),
        command.begin(),
        [](unsigned char character) {
            return static_cast<char>(
                std::tolower(character)
            );
        }
    );

    return command;
}

std::string CommandParser::parseArgument(
    const std::string& input
) const {
    std::istringstream stream(input);

    std::string command;
    std::string argument;

    stream >> command;
    stream >> argument;

    return argument;
}