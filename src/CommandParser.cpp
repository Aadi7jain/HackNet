
#include "CommandParser.h"

#include <sstream>
#include <algorithm>
#include <cctype>

// Extract the command from user input
std::string CommandParser::parseCommand(const std::string& input) const {
    std::istringstream stream(input);
    std::string command;

    stream >> command;

    // Convert the command to lowercase
    std::transform(command.begin(), command.end(), command.begin(),
                   [](unsigned char c) {
                       return static_cast<char>(std::tolower(c));
                   });

    return command;
}

// Extract an optional argument from user input
std::string CommandParser::parseArgument(const std::string& input) const {
    std::istringstream stream(input);

    std::string command;
    std::string argument;

    stream >> command;
    stream >> argument;

    return argument;
}
