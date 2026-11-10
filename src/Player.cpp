
#include "../include/Player.h"

// Constructor: initialize the player's name and score.
Player::Player(const std::string& name)
    : name_(name), score_(0) {
}

// Return the player's name.
std::string Player::getName() const {
    return name_;
}

// Return the player's current score.
int Player::getScore() const {
    return score_;
}

// Increase the player's score.
void Player::addScore(int points) {
    if (points > 0) {
        score_ += points;
    }
}
