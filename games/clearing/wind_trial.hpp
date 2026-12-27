#pragma once
#include "clearing.hpp"
#include "cylinder_contact.hpp"

namespace clearing {
struct WindTrial {
    int speed=14,heading=0; // signed m/s and yaw in 15-degree increments
    unsigned screen=0;
    bool enabled=true;
    static std::vector<mechanics::Panel> boards(unsigned kit,double z);
    static std::vector<mechanics::Panel> vane(double arm,double scale);
    static void fit(std::vector<mechanics::Spindle> &,unsigned kit);
    Vec ambient() const;
    Box barrier() const;
    mechanics::PressureLoad sample(const mechanics::CylinderRig &) const;
    void write(records::Writer &) const;
    static WindTrial read(records::Reader &);
};
}
