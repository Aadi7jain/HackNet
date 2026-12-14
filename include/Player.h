/**
 * @file    Player.h
 * @brief   The investigator: their name and current score.
 * @author  Parnika Settipalli
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 */

#ifndef HACKNET_PLAYER_H
#define HACKNET_PLAYER_H

#include <string>

/**
 * @class Player
 * @brief Holds the investigator's name and the score for the current game.
 *
 * Long-term scores are not stored here; SaveManager writes them to disk.
 */
class Player {
public:
    /**
     * @brief Creates a player.
     * @param name Display name. Defaults to "Investigator" (not logged in).
     */
    explicit Player(const std::string& name = "Investigator");

    /** @return The player's name. */
    const std::string& getName() const;

    /** @return Points earned in the current game. */
    int getScore() const;

    /**
     * @brief Changes the player's name (the "login" command).
     * @param name New name. Validation is done by SaveManager::isValidName().
     */
    void setName(const std::string& name);

    /**
     * @brief Adds points to the score.
     * @param points Points to add. Zero or negative values are ignored.
     */
    void addScore(int points);

    /** @brief Sets the score back to zero. The name is kept. */
    void resetScore();

private:
    std::string name_;   ///< Investigator name.
    int score_;          ///< Points earned this game.
};

#endif
