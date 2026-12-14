/**
 * @file    Player.cpp
 * @brief   Implementation of the Player class.
 * @author  Parnika Settipalli
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 */

#include "Player.h"

Player::Player(const std::string& name)
    : name_(name), score_(0) {
}

const std::string& Player::getName() const {
    return name_;
}

void Player::setName(const std::string& name) {
    name_ = name;
}

int Player::getScore() const {
    return score_;
}

void Player::addScore(int points) {
    if (points > 0) {
        score_ += points;
    }
}

void Player::resetScore() {
    score_ = 0;
}