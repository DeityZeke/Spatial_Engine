#include "clearing.hpp"
#include "exchange.hpp"

namespace clearing {
void World::apply(Action a) {
    switch (a) {
    case Action::door:
        opened = !opened;
        break;
    case Action::window:
        windowSteps = windowSteps ? 0 : 4;
        break;
    case Action::narrower:
        windowSteps = std::max(0, windowSteps - 1);
        break;
    case Action::wider:
        windowSteps = std::min(4, windowSteps + 1);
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
    case Action::reverse:
        reversed = !reversed;
        break;
    case Action::daylight:
        day = !day;
        break;
    }
}
Draft World::draft(const Openings &air) const {
    const double outside = day ? 12 : 6;
    // Signed inward normal speed of the prevailing wind on the front and left walls.
    const double speed = windy ? (reversed ? -3. : 3.) : 0;
    const double lift = 9.81 * (degrees - outside) / (273.15 + degrees);
    auto wall = [&](Aperture opening, double inward) {
        return AirPort{opening.area, .5 * inward * std::abs(inward) - lift * opening.centre.y};
    };
    // A fire heats the gas column above the hearth. Room pressure can still reverse the draft.
    const double stackHead =
        lift * air.shaft.centre.y + (burning ? 9.81 * (air.shaft.centre.y - 1.3) * .16 : 0);
    // A tall opening can admit cool air below and exhaust warm air above.
    // Count gross replacement before combining signed flows for the HUD.
    auto q = balanceAir(std::array{wall(air.entrance.lower, speed), wall(air.entrance.upper, speed),
                                   wall(air.side.lower, -speed), wall(air.side.upper, -speed),
                                   AirPort{air.shaft.area, -stackHead}, wall(air.intake, speed)});
    double exchange = 0;
    for (double flux : q)
        exchange += std::max(0., flux);
    return {q[0] + q[1], q[2] + q[3], q[4], q[5], exchange};
}
void World::tick(const Openings &air) {
    seconds += step;
    constexpr double volume = 75, airCapacity = 1200 * volume;
    double outside = day ? 12 : 6;
    const Draft rates = draft(air);
    const double flow = rates.exchange;
    // Direct capture depends on actual outward flow at the source, including starvation.
    double source = burning ? .065 : 0;
    constexpr double plumeFlow = .24; // demonstration entrainment rate in m³/s
    double capture = std::clamp(-rates.shaft / plumeFlow, 0., .99);
    double previous = smoke;
    smoke = ventilate(smoke, source * (1 - capture), volume, flow, step);
    emitted += source * step;
    exhausted += previous + source * step - smoke;
    double energy = heatTransfer(degrees, outside, airCapacity, 1e12, 125 + flow * 1200, step);
    degrees += ((burning ? 21000 : 0) * step - energy) / airCapacity;
    auto result = rain(water, capacity, .125, raining ? .001 : 0, step);
    water = result.stored;
    spilled += result.overflow;
}
Vec Walker::forward() const {
    return {std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
}
unsigned Walker::target(const Frame &frame) const {
    constexpr double reach = 3.8;
    auto direction = forward();
    auto hit = frame.geometry.first(eye, direction, reach);
    if (!hit.complete)
        return 0;
    // Interaction volumes include the empty opening and trim. Keep the nearest
    // physical hit if something lies between the player and the opening.
    static const Scene controls{{{door, Box{{-.78, 0, -.16}, {.78, 2.4, .25}}, 0},
                                 {window, Box{{2.72, .81, 1.46}, {3.12, 2.28, 3.44}}, 0}},
                                {}};
    auto proxy = controls.first(eye, direction, hit.closestKnown ? hit.closestKnown->metres : reach);
    if (proxy.closestKnown)
        return proxy.closestKnown->id;
    return hit.closestKnown ? hit.closestKnown->id : 0;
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
