/**
 * @file    Network.h
 * @brief   The collection of devices that make up the virtual network.
 * @author  Aadi Jain
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 */

#ifndef HACKNET_NETWORK_H
#define HACKNET_NETWORK_H

#include "Device.h"

#include <cstddef>
#include <string>
#include <vector>

/**
 * @class Network
 * @brief Owns every Device in the simulation (composition).
 *
 * Devices are stored by value in a vector, so the Network controls
 * their lifetime. Lookups are by device ID.
 */
class Network {
public:
    /**
     * @brief Adds a copy of a device to the network.
     * @param device The device to add.
     */
    void addDevice(const Device& device);

    /**
     * @brief Finds a device so it can be changed (e.g. secured).
     * @param id Exact device ID, e.g. "SERVER-01".
     * @return Pointer to the device, or nullptr if no device has that ID.
     * @warning The pointer becomes invalid after addDevice() or clear().
     */
    Device* findDevice(const std::string& id);

    /** @brief Read-only version of findDevice(). */
    const Device* findDevice(const std::string& id) const;

    /** @return Number of devices on the network. */
    std::size_t getDeviceCount() const;

    /** @return All devices, in the order they were added. */
    const std::vector<Device>& getDevices() const;

    /**
     * @brief Lists every device's ID and type (the "scan" command).
     * @return Multi-line report for the player.
     */
    std::string scan() const;

    /** @brief Removes every device. Used when a new game starts. */
    void clear();

private:
    std::vector<Device> devices_;   ///< Every device on the network.
};

#endif
