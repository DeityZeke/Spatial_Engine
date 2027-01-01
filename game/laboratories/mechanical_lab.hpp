#pragma once
#include "clearing.hpp"
#include "mechanics.hpp"

namespace clearing {
class MechanicalLab {
    mechanics::Assembly shaft;
    std::uint64_t ticks{};
    unsigned kit=1, bearing{};
    int drive=4;
    bool enabled=true;
    unsigned brake{},load{};
    mechanics::Inputs controls() const;
public:
    MechanicalLab();
    double time() const { return ticks/60.; }
    const mechanics::Assembly &body() const { return shaft; }
    mechanics::Motion read() const { return shaft.sample(time()); }
    void advance() { ++ticks; }
    // Returns false only for a refused moving refit.
    bool key(int);
    const char *wheel() const;
    const char *support() const;
    int driveSetting() const { return drive; }
    Scene scene(Style, double radians) const;
    save::Bytes checkpoint() const;
    static MechanicalLab restore(records::View);
};
} // namespace clearing
