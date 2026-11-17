
#include <iostream>
#include <string>

#include "Player.h"
#include "Device.h"
#include "Network.h"
#include "CommandParser.h"
#include "Mission.h"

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

    Player player(name);

    std::cout << "\nWelcome, " << player.getName() << "!\n";
    std::cout << "System initialized successfully.\n";
    std::cout << "Current Score: " << player.getScore() << "\n";

    // Initialize virtual network
    Network network;

    network.addDevice(Device("PC-01", "Computer", false));
    network.addDevice(Device("SERVER-01", "Server", true));
    network.addDevice(Device("ROUTER-01", "Router", false));

    CommandParser parser;

    // Create the first investigation mission
    Mission mission(
        "Investigate the Vulnerable Server",
        "SERVER-01",
        100
    );

    // Track current connection
    const Device* connectedDevice = nullptr;

    std::cout << "\nVirtual network initialized successfully.\n";
    std::cout << "Type 'help' to view available commands.\n";

    bool running = true;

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
            std::cout << "connect <device-id> - Connect to a device\n";
            std::cout << "inspect [device-id] - Inspect a device or current connection\n";
            std::cout << "mission             - View current mission\n";
            std::cout << "investigate         - Investigate connected device\n";
            std::cout << "status              - View investigator status\n";
            std::cout << "exit                - Exit HACKNET\n";
        }
        else if (command == "scan") {
            network.scan();
        }
        else if (command == "connect") {
            if (argument.empty()) {
                std::cout << "Usage: connect <device-id>\n";
            }
            else {
                const Device* device = network.findDevice(argument);

                if (device != nullptr) {
                    connectedDevice = device;
                    std::cout << "Connected to "
                              << device->getId() << ".\n";
                }
                else {
                    std::cout << "Device not found: "
                              << argument << "\n";
                }
            }
        }
        else if (command == "inspect") {
            const Device* device = nullptr;

            if (argument.empty()) {
                device = connectedDevice;

                if (device == nullptr) {
                    std::cout << "No device connected. "
                              << "Use connect <device-id> first.\n";
                }
            }
            else {
                device = network.findDevice(argument);

                if (device == nullptr) {
                    std::cout << "Device not found: "
                              << argument << "\n";
                }
            }

            if (device != nullptr) {
                device->inspect();
            }
        }
        else if (command == "mission") {
            mission.display();
        }
        else if (command == "investigate") {
            if (connectedDevice == nullptr) {
                std::cout << "No device connected. "
                          << "Connect to a device first.\n";
            }
            else if (mission.isCompleted()) {
                std::cout << "Mission already completed.\n";
            }
            else if (connectedDevice->getId() !=
                     mission.getTargetDeviceId()) {
                std::cout << "This is not the mission target.\n";
                std::cout << "Current device: "
                          << connectedDevice->getId() << "\n";
            }
            else {
                std::cout << "\nInvestigating "
                          << connectedDevice->getId() << "...\n";

                // Confirm that the target has a vulnerability
                if (connectedDevice->isVulnerable()) {
                    mission.complete();
                    player.addScore(mission.getReward());

                    std::cout << "Vulnerability confirmed!\n";
                    std::cout << "Mission completed: "
                              << mission.getTitle() << "\n";
                    std::cout << "Reward earned: "
                              << mission.getReward()
                              << " points\n";
                }
                else {
                    std::cout << "No vulnerability detected.\n";
                }
            }
        }
        else if (command == "status") {
            std::cout << "\n----- Investigator Status -----\n";
            std::cout << "Name: " << player.getName() << "\n";
            std::cout << "Score: " << player.getScore() << "\n";
            std::cout << "Network Devices: "
                      << network.getDeviceCount() << "\n";

            if (connectedDevice != nullptr) {
                std::cout << "Connected Device: "
                          << connectedDevice->getId() << "\n";
            }
            else {
                std::cout << "Connected Device: None\n";
            }

            std::cout << "Mission Status: "
                      << (mission.isCompleted()
                          ? "Completed" : "In Progress")
                      << "\n";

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
