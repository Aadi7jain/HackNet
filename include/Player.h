
#ifndef HACKNET_PLAYER_H
#define HACKNET_PLAYER_H

#include <string>

class Player {
private:
    std::string name_;
    int score_;

public:
    explicit Player(const std::string& name);

    std::string getName() const;
    int getScore() const;

    void addScore(int points);
};

#endif // HACKNET_PLAYER_H
