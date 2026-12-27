#pragma once
#include "tooth_contact.hpp"
#include "clearing.hpp"

namespace clearing {
class GearLab {
    mechanics::GearPair gears;
    std::optional<mechanics::ToothContact> contact;
    uint64_t ticks{};
    int torque=6;
public:
    explicit GearLab(unsigned kit=1,bool physical=false);
    double time() const {return ticks/60.;}
    void advance();
    const mechanics::ToothContact *solver() const {return contact?&*contact:nullptr;}
    const mechanics::GearPair &body() const {return gears;}
    mechanics::PairState read() const {return contact?contact->accepted().motion:gears.sample(time());}
    int driveSetting() const {return torque;}
    const char *key(int k);
    Scene scene(Style,const mechanics::PairState &,bool overlay=true) const;
    save::Bytes checkpoint() const;
    static GearLab restore(records::View);
};
} // namespace clearing
