/**
 * @file    Device.h
 * @brief   A single machine on the simulated network.
 * @author  Aadi Jain
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 */

#ifndef HACKNET_DEVICE_H
#define HACKNET_DEVICE_H

#include <string>

/**
 * @class Device
 * @brief One computer, server or router in the virtual network.
 *
 * A device has a fixed ID and type, and a security flag that the
 * player can change by completing Mission 1.
 */
class Device {
public:
    /**
     * @brief Creates a device.
     * @param id          Unique name shown to the player, e.g. "SERVER-02".
     * @param type        Kind of device: "Computer", "Server" or "Router".
     * @param vulnerable  True if the device has a security weakness.
     */
    Device(const std::string& id,
           const std::string& type,
           bool vulnerable);

    /** @return The device's unique ID. */
    const std::string& getId() const;

    /** @return The device type ("Computer", "Server" or "Router"). */
    const std::string& getType() const;

    /** @return True while the device still has a weakness. */
    bool isVulnerable() const;

    /** @brief Fixes the weakness. Called when Mission 1 is solved. */
    void secure();

    /**
     * @brief Builds the text the player sees when inspecting this device.
     * @return ID, type and security status, one per line.
     */
    std::string inspect() const;

private:
    std::string id_;     ///< Unique device name.
    std::string type_;   ///< Device category.
    bool vulnerable_;    ///< Security state.
};

#endif
