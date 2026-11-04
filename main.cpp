
#include <iostream>
#include <string>

int main() {
    std::string playerName;

    std::cout << "====================================\n";
    std::cout << "              HACKNET               \n";
    std::cout << " Cybersecurity Investigation System \n";
    std::cout << "====================================\n\n";

    std::cout << "Enter investigator name: ";
    std::getline(std::cin, playerName);

    std::cout << "\nWelcome, " << playerName << "!\n";
    std::cout << "System initialized successfully.\n";
    std::cout << "Your investigation begins soon.\n";

    return 0;
}
