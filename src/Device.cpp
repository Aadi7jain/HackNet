/**
 * @file    Device.cpp
 * @brief   Implementation of the Device class.
 * @author  Aadi Jain
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 */

#include "Device.h"

Device::Device(
    const std::string& id,
    const std::string& type,
    bool vulnerable
)
    : id_(id),
      type_(type),
      vulnerable_(vulnerable) {
}

const std::string& Device::getId() const {
    return id_;
}

const std::string& Device::getType() const {
    return type_;
}

bool Device::isVulnerable() const {
    return vulnerable_;
}

void Device::secure() {
    vulnerable_ = false;
}

std::string Device::inspect() const {
    std::string result;

    result += "Device: " + id_ + "\n";
    result += "Type: " + type_ + "\n";

    if (vulnerable_) {
        result += "Security: VULNERABILITY DETECTED!";
    }
    else {
        result += "Security: Secure";
    }

    return result;
}