/**
 * @file    CommandParser.h
 * @brief   Splits raw player input into a command and an argument.
 * @author  Parnika Settipalli
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 */

#ifndef HACKNET_COMMAND_PARSER_H
#define HACKNET_COMMAND_PARSER_H

#include <string>

/**
 * @class CommandParser
 * @brief Turns text like "Connect server-02" into "connect" and "server-02".
 *
 * Only the first two words are used, so arguments cannot contain spaces.
 */
class CommandParser {
public:
    /**
     * @brief Gets the command word.
     * @param input Raw text typed by the player.
     * @return The first word in lowercase, or "" if the input is blank.
     */
    std::string parseCommand(const std::string& input) const;

    /**
     * @brief Gets the argument.
     * @param input Raw text typed by the player.
     * @return The second word exactly as typed, or "" if there is none.
     */
    std::string parseArgument(const std::string& input) const;
};

#endif
