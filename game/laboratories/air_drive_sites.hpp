#pragma once
#include "stations.hpp"

namespace clearing::shared {
// One live solver family per station. ReplayStation owns the clock and
// command history, including changes made between air intervals.
class AirDriveSite {
    struct State;
    std::unique_ptr<State> state;
public:
    explicit AirDriveSite(Trial);
    ~AirDriveSite();
    AirDriveSite(const AirDriveSite &);
    AirDriveSite &operator=(const AirDriveSite &);
    AirDriveSite(AirDriveSite &&) noexcept;
    AirDriveSite &operator=(AirDriveSite &&) noexcept;
    bool key(int);
    void advance(unsigned);
    std::array<double,8> sample() const;
};
std::array<std::string,2> airDriveLines(Trial,const std::array<double,8>&);
}
