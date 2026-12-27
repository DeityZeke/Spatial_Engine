#pragma once
#include "gears.hpp"
#include "clearing.hpp"

namespace clearing {
class GearLab {
    mechanics::GearPair gears;
    uint64_t ticks{};
    int torque=6;
public:
    explicit GearLab(unsigned kit=1);
    double time() const {return ticks/60.;}
    void advance() {++ticks;}
    const mechanics::GearPair &body() const {return gears;}
    mechanics::PairState read() const {return gears.sample(time());}
    int driveSetting() const {return torque;}
    const char *key(int k);
    Scene scene(Style,const mechanics::PairState &) const;
    save::Bytes checkpoint() const;
    static GearLab restore(records::View);
};
} // namespace clearing
