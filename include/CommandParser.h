
#ifndef HACKNET_COMMANDPARSER_H
#define HACKNET_COMMANDPARSER_H

#include <string>

class CommandParser {
public:
    // Extract the command from the user's input
    std::string parseCommand(const std::string& input) const;

    // Extract an optional argument, such as a device ID
    std::string parseArgument(const std::string& input) const;
};

#endif // HACKNET_COMMANDPARSER_H
