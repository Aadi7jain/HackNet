/**
 * @file    main.cpp
 * @brief   Terminal version of HackNet. Reads commands from the keyboard.
 * @author  Aadi Jain
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 */

#include "Game.h"

#include <iostream>
#include <string>

#ifndef HACKNET_SAVE_FILE
#define HACKNET_SAVE_FILE "hacknet_scores.txt"
#endif

int main() {
    Game game(HACKNET_SAVE_FILE);

    std::cout << "================================\n";
    std::cout << "            HACKNET             \n";
    std::cout << " Network Investigation Simulator\n";
    std::cout << "================================\n";

    std::string input;

    // Ask for a name so scores can be saved. Blank skips it.
    while (!game.isNamed()) {
        std::cout << "\nEnter your investigator name (or press Enter to skip): ";

        if (!std::getline(std::cin, input) || input.empty()) {
            std::cout << "Playing without saving. Type login <name> any time.\n";
            break;
        }

        if (!SaveManager::isValidName(input)) {
            std::cout << "Use 2-16 letters, numbers, _ or -. No spaces.\n";
            continue;
        }

        std::cout << game.execute("login " + input) << "\n";
    }

    std::cout << "\nType help for available commands.\n";

    while (true) {
        std::cout << "\n> ";

        if (!std::getline(std::cin, input)) {
            break;
        }

        if (input == "exit") {
            break;
        }

        std::cout << game.execute(input) << "\n";
    }

    std::cout << "Investigation ended.\n";

    return 0;
}
