
#ifndef HACKNET_DEVICE_H
#define HACKNET_DEVICE_H

#include <string>

class Device {
private:
    std::string id_;
    std::string type_;
    bool vulnerable_;

public:
    Device(const std::string& id,
           const std::string& type,
           bool vulnerable);

    std::string getId() const;
    std::string getType() const;
    bool isVulnerable() const;

    void inspect() const;
};

#endif // HACKNET_DEVICE_H
