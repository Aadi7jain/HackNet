
#ifndef HACKNET_MISSION_H
#define HACKNET_MISSION_H

#include <string>

class Mission {
private:
    std::string title_;
    std::string targetDeviceId_;
    int reward_;
    bool completed_;

public:
    Mission(const std::string& title,
            const std::string& targetDeviceId,
            int reward);

    const std::string& getTitle() const;
    const std::string& getTargetDeviceId() const;
    int getReward() const;
    bool isCompleted() const;

    void complete();
    void display() const;
};

#endif
