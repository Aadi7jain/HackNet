
#include "Network.h"
#include <iostream>

// Add a virtual device to the network
void Network::addDevice(const Device& device) {
    devices_.push_back(device);
}

// Display all devices in the network
void Network::scan() const {
    std::cout << "\nScanning virtual network...\n";

    if (devices_.empty()) {
        std::cout << "No devices found.\n";
        return;
    }

    std::cout << devices_.size() << " device(s) discovered:\n\n";

    for (const Device& device : devices_) {
        std::cout << "Device ID: " << device.getId()
                  << " | Type: " << device.getType()
                  << "\n";
    }
}

// Search for a device using its ID
const Device* Network::findDevice(const std::string& id) const {
    for (const Device& device : devices_) {
        if (device.getId() == id) {
            return &device;
        }
    }

    return nullptr;
}

// Return the number of devices
int Network::getDeviceCount() const {
    return static_cast<int>(devices_.size());
}
