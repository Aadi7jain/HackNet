
#include <iostream>
#include <string>

#include "Player.h"
#include "Device.h"
#include "Network.h"
#include "CommandParser.h"

int main() {
    // Display welcome screen
    std::cout << "====================================\n";
    std::cout << "              HACKNET               \n";
    std::cout << " Cybersecurity Investigation System \n";
    std::cout << "====================================\n\n";

    // Get investigator name
    std::string name;
    std::cout << "Enter investigator name: ";
    std::getline(std::cin, name);

    // Create the player
    Player player(name);

    std::cout << "\nWelcome, " << player.getName() << "!\n";
    std::cout << "System initialized successfully.\n";
    std::cout << "Current Score: " << player.getScore() << "\n";

    // Create and initialize the virtual network
    Network network;

    network.addDevice(Device("PC-01", "Computer", false));
    network.addDevice(Device("SERVER-01", "Server", true));
    network.addDevice(Device("ROUTER-01", "Router", false));

    // Create command parser
    CommandParser parser;

    std::cout << "\nVirtual network initialized successfully.\n";
    std::cout << "Type 'help' to view available commands.\n";

    bool running = true;

    // Main command loop
    while (running) {
        std::string input;

        std::cout << "\nHACKNET > ";
        if (!std::getline(std::cin, input)) {
            break;
        }

        std::string command = parser.parseCommand(input);
        std::string argument = parser.parseArgument(input);

        if (command == "help") {
            std::cout << "\nAvailable Commands:\n";
            std::cout << "help                - Show available commands\n";
            std::cout << "scan                - Scan virtual network\n";
            std::cout << "inspect <device-id> - Inspect a device\n";
            std::cout << "status              - View investigator status\n";
            std::cout << "exit                - Exit HACKNET\n";
        }
        else if (command == "scan") {
            network.scan();
        }
        else if (command == "inspect") {
            if (argument.empty()) {
                std::cout << "Usage: inspect <device-id>\n";
            }
            else {
                const Device* device = network.findDevice(argument);

                if (device != nullptr) {
                    device->inspect();
                }
                else {
                    std::cout << "Device not found: " << argument << "\n";
                }
            }
        }
        else if (command == "status") {
            std::cout << "\n----- Investigator Status -----\n";
            std::cout << "Name: " << player.getName() << "\n";
            std::cout << "Score: " << player.getScore() << "\n";
            std::cout << "Network Devices: " << network.getDeviceCount() << "\n";
            std::cout << "-------------------------------\n";
        }
        else if (command == "exit") {
            std::cout << "\nShutting down HACKNET...\n";
            running = false;
        }
        else if (command.empty()) {
            // Ignore empty input
        }
        else {
            std::cout << "Unknown command. Type 'help' for assistance.\n";
        }
    }

    std::cout << "Session ended.\n";

    return 0;
}
