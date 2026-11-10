
#ifndef HACKNET_NETWORK_H
#define HACKNET_NETWORK_H

#include <vector>
#include <string>
#include "Device.h"

class Network {
private:
    std::vector<Device> devices_;

public:
    // Add a device to the network
    void addDevice(const Device& device);

    // Display all available devices
    void scan() const;

    // Find a device by its ID
    const Device* findDevice(const std::string& id) const;

    // Return the number of devices
    int getDeviceCount() const;
};

#endif // HACKNET_NETWORK_H
