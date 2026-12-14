/**
 * @file    Network.cpp
 * @brief   Implementation of the Network class.
 * @author  Aadi Jain
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 */

#include "Network.h"

#include <sstream>

void Network::addDevice(const Device& device) {
    devices_.push_back(device);
}

Device* Network::findDevice(
    const std::string& id
) {
    for (auto& device : devices_) {
        if (device.getId() == id) {
            return &device;
        }
    }

    return nullptr;
}

const Device* Network::findDevice(
    const std::string& id
) const {
    for (const auto& device : devices_) {
        if (device.getId() == id) {
            return &device;
        }
    }

    return nullptr;
}

std::size_t Network::getDeviceCount() const {
    return devices_.size();
}

const std::vector<Device>& Network::getDevices() const {
    return devices_;
}

std::string Network::scan() const {
    std::ostringstream output;

    output << "Scanning virtual network...\n";
    output << devices_.size()
           << " devices discovered.\n\n";

    for (const auto& device : devices_) {
        output << device.getId()
               << " - "
               << device.getType()
               << "\n";
    }

    output << "\nInspect devices to discover "
           << "their security status.";

    return output.str();
}

void Network::clear() {
    devices_.clear();
}