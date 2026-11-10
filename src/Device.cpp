
#include "Device.h"
#include <iostream>

// Constructor: initialize a virtual device
Device::Device(const std::string& id,
               const std::string& type,
               bool vulnerable)
    : id_(id), type_(type), vulnerable_(vulnerable) {
}

// Return device ID
std::string Device::getId() const {
    return id_;
}

// Return device type
std::string Device::getType() const {
    return type_;
}

// Return whether the device has a security issue
bool Device::isVulnerable() const {
    return vulnerable_;
}

// Display device information
void Device::inspect() const {
    std::cout << "\n----- Device Information -----\n";
    std::cout << "Device ID: " << id_ << "\n";
    std::cout << "Device Type: " << type_ << "\n";

    if (vulnerable_) {
        std::cout << "Security Status: Vulnerability detected\n";
    } else {
        std::cout << "Security Status: Secure\n";
    }

    std::cout << "------------------------------\n";
}
