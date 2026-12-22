#pragma once
#include "spatial.hpp"

namespace clearing {
using namespace spatial;
enum class Style { grid, mesh };
enum Object : unsigned { scenery = 1, door = 2, window = 3, hearth = 4, lantern = 5, bucket = 6, flue = 7 };
enum class Action { door, window, fire, lamp, flue, rain, wind, daylight };
struct Frame {
    Scene geometry;
    std::vector<Box> blockers;
};
struct World {
    bool opened = false, vent = false, burning = false, lit = true, damper = true, raining = false,
         windy = true, day = true;
    double seconds = 0, degrees = 12, smoke = 0, flow = 0, water = 0, spilled = 0;
    void apply(Action);
    void tick();
    static constexpr double step = 1. / 60;
    static constexpr double capacity = .012;
};
struct Walker {
    Vec eye{2, 1.57, -7.4};
    double yaw = -.26, pitch = -.023;
    Vec forward() const;
    void walk(const Frame &, double ahead, double strafe, double dt);
    bool inside() const { return eye.z > 0 && eye.z < 5 && std::abs(eye.x) < 3; }
};
Frame build(Style, const World &);
int play(Style, int argc, char **argv);
} // namespace clearing
