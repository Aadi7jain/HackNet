/**
 * @file    Mission.cpp
 * @brief   Implementation of the Mission class.
 * @author  Parnika Settipalli
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 */

#include "Mission.h"

#include <sstream>

Mission::Mission(
    const std::string& title,
    const std::string& targetDeviceId,
    int reward
)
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

void Mission::reset(
    const std::string& targetDeviceId
) {
    targetDeviceId_ = targetDeviceId;
    completed_ = false;
}

std::string Mission::display() const {
    std::ostringstream output;

    output << "Mission: " << title_ << "\n";
    output << "Reward: " << reward_ << " points\n";

    output << "Status: "
           << (completed_
               ? "Completed"
               : "In Progress");

    return output.str();
}