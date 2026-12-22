#include "clearing.hpp"
#include "exchange.hpp"

namespace clearing {
void World::apply(Action a) {
    switch (a) {
    case Action::door:
        opened = !opened;
        break;
    case Action::window:
        vent = !vent;
        break;
    case Action::fire:
        burning = !burning;
        break;
    case Action::lamp:
        lit = !lit;
        break;
    case Action::flue:
        damper = !damper;
        break;
    case Action::rain:
        raining = !raining;
        break;
    case Action::wind:
        windy = !windy;
        break;
    case Action::daylight:
        day = !day;
        break;
    }
}
void World::tick() {
    seconds += step;
    // Accelerated, single-zone demonstration. Door and window face different wind pressures.
    constexpr double volume = 75, airCapacity = 1200 * volume;
    double outside = day ? 12 : 6;
    double inlet = .025 + (opened ? 1.8 : 0) + (vent ? 1.2 : 0);
    double stack = damper ? .65 * std::min(inlet, .22) *
                                std::sqrt(2 * 9.81 * 3 * std::max(0., degrees - outside) / 285)
                          : 0;
    double wind = windy ? 4 : 0.2;
    flow = stack + wind * (opened && vent ? .85 : .08 * inlet) + .015;
    double capture = burning ? std::min(.92, stack * 2) : 0;
    smoke = ventilate(smoke, burning ? .065 * (1 - capture) : 0, volume, flow, step);
    double energy = heatTransfer(degrees, outside, airCapacity, 1e12, 125 + flow * 1200, step);
    degrees += ((burning ? 21000 : 0) * step - energy) / airCapacity;
    auto result = rain(water, capacity, .125, raining ? .001 : 0, step);
    water = result.stored;
    spilled += result.overflow;
}
Vec Walker::forward() const {
    return {std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
}
void Walker::walk(const Frame &f, double ahead, double strafe, double dt) {
    double pace = dt * 3.2 / std::max(1., std::hypot(ahead, strafe));
    double dx = (ahead * std::sin(yaw) + strafe * std::cos(yaw)) * pace;
    double dz = (ahead * std::cos(yaw) - strafe * std::sin(yaw)) * pace;
    auto free = [&](double x, double z) {
        if (x < -12 || x > 5.1 || z < -11 || z > 12)
            return false;
        for (auto &b : f.blockers)
            if (x > b.lo.x - .22 && x < b.hi.x + .22 && z > b.lo.z - .22 && z < b.hi.z + .22)
                return false;
        return true;
    };
    if (free(eye.x + dx, eye.z))
        eye.x += dx;
    if (free(eye.x, eye.z + dz))
        eye.z += dz;
}
} // namespace clearing
