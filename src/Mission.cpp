
#include "Mission.h"

#include <iostream>

Mission::Mission(const std::string& title,
                 const std::string& targetDeviceId,
                 int reward)
    : title_(title),
      targetDeviceId_(targetDeviceId),
      reward_(reward),
      completed_(false) {
}

const std::string& Mission::getTitle() const {
    return title_;
}

const std::string& Mission::getTargetDeviceId() const {
    return targetDeviceId_;
}

int Mission::getReward() const {
    return reward_;
}

bool Mission::isCompleted() const {
    return completed_;
}

void Mission::complete() {
    completed_ = true;
}

void Mission::display() const {
    std::cout << "\n----- Mission Information -----\n";
    std::cout << "Mission: " << title_ << "\n";
    std::cout << "Target Device: " << targetDeviceId_ << "\n";
    std::cout << "Reward: " << reward_ << " points\n";
    std::cout << "Status: "
              << (completed_ ? "Completed" : "In Progress")
              << "\n";
    std::cout << "-------------------------------\n";
}
