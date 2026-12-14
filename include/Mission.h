/**
 * @file    Mission.h
 * @brief   A named objective with a point reward.
 * @author  Parnika Settipalli
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 */

#ifndef HACKNET_MISSION_H
#define HACKNET_MISSION_H

#include <string>

/**
 * @class Mission
 * @brief Tracks one mission's title, target device, reward and completion.
 *
 * The game has two Mission objects: "Operation Network Breach" and
 * "Operation Ghost Trace". The Game class decides when each is complete.
 */
class Mission {
public:
    /**
     * @brief Creates a mission.
     * @param title           Name shown to the player.
     * @param targetDeviceId  Device the mission is about.
     * @param reward          Total points available for the mission.
     */
    Mission(const std::string& title,
            const std::string& targetDeviceId,
            int reward);

    /** @return Mission name. */
    const std::string& getTitle() const;

    /** @return ID of the device this mission targets. */
    const std::string& getTargetDeviceId() const;

    /** @return Total points the mission is worth. */
    int getReward() const;

    /** @return True once the mission has been finished. */
    bool isCompleted() const;

    /** @brief Marks the mission as finished. */
    void complete();

    /**
     * @brief Starts the mission over with a new target.
     * @param targetDeviceId The device to target this round.
     */
    void reset(const std::string& targetDeviceId);

    /** @return A short summary: title, reward and status. */
    std::string display() const;

private:
    std::string title_;            ///< Mission name.
    std::string targetDeviceId_;   ///< Device the mission is about.
    int reward_;                   ///< Points available.
    bool completed_;               ///< Completion flag.
};

#endif
