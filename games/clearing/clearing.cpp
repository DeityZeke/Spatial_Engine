#include "clearing.hpp"
#include "exchange.hpp"

namespace clearing {
void World::apply(Action a) {
    switch (a) {
    case Action::door:
        opened = !opened;
        break;
    case Action::window:
        sash = Sash::sliding;
        windowSteps = windowSteps ? 0 : 4;
        break;
    case Action::narrower:
        sash = Sash::sliding;
        windowSteps = std::max(0, windowSteps - 1);
        break;
    case Action::wider:
        sash = Sash::sliding;
        windowSteps = std::min(4, windowSteps + 1);
        break;
    case Action::ventHeight:
        windowSteps = 2;
        sash = sash == Sash::topOpen ? Sash::bottomOpen : Sash::topOpen;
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
namespace {
bool interior(Vec p) {
    return std::abs(p.x) < 2.83 && p.z > .17 && p.z < 4.83 && p.y > .075 && p.y < 4.14 - .5 * std::abs(p.x);
}
} // namespace
double World::degreesAt(Vec eye) const {
    if (!interior(eye))
        return outside();
    double fraction = std::clamp(.5 + (eye.y - boundary()) / (2 * blend), 0., 1.);
    return std::lerp(room.low.degrees, room.high.degrees, fraction);
}
double World::transmission(Vec eye) const {
    if (!interior(eye))
        return 1;
    double fraction = std::clamp(.5 + (eye.y - boundary()) / (2 * blend), 0., 1.);
    return std::exp(-extinction * std::lerp(room.low.density(), room.high.density(), fraction));
}
Draft World::draft(const Openings &air) const {
    const double speed = windy ? (reversed ? -3. : 3.) : 0;
    const double level = boundary();
    auto lift = [&](double degrees) { return 9.81 * (degrees - outside()) / (273.15 + degrees); };
    // Integrate the hydrostatic head up to each opening through both layers.
    auto head = [&](double y) {
        return lift(room.low.degrees) * std::min(y, level) +
               lift(room.high.degrees) * std::max(0., y - level);
    };
    auto wall = [&](Aperture opening, double inward) {
        return AirPort{opening.area, .5 * inward * std::abs(inward) - head(opening.centre.y)};
    };
    constexpr double throat = 1.3;
    double stackHead = head(air.shaft.centre.y) + (burning ? 9.81 * (air.shaft.centre.y - throat) * .16 : 0);
    auto q = balanceAir(std::array{wall(air.entrance.lower, speed), wall(air.entrance.upper, speed),
                                   wall(air.side.lower, -speed), wall(air.side.upper, -speed),
                                   AirPort{air.shaft.area, -stackHead}, wall(air.intake, speed)});
    Draft d{q[0] + q[1], q[2] + q[3], q[4], q[5], 0, {q[0], q[1], q[2], q[3]}, {}, {}};
    // The pressure solve retains the signs of both bands. Split a band cut
    // by the interface in proportion to its clear vertical span.
    auto route = [&](const Aperture &a, double rate) {
        double below = a.top > a.bottom ? std::clamp((level - a.bottom) / (a.top - a.bottom), 0., 1.)
                                        : double(a.centre.y < level);
        d.low.add(rate * below);
        d.high.add(rate * (1 - below));
    };
    route(air.entrance.lower, q[0]);
    route(air.entrance.upper, q[1]);
    route(air.side.lower, q[2]);
    route(air.side.upper, q[3]);
    route(air.intake, q[5]);
    // The pressure boundary is on the roof, but room air enters at the hearth.
    auto mouth = air.shaft;
    mouth.bottom = .25;
    mouth.top = throat;
    route(mouth, q[4]);
    d.exchange = d.low.in + d.high.in;
    return d;
}
void World::tick(const Openings &air, double dt) {
    const Draft rates = draft(air);
    constexpr double plumeFlow = .24;
    const double capture = std::clamp(-rates.shaft / plumeFlow, 0., 1.);
    const double source = burning ? .065 : 0;
    // Accelerated clearing model. Heat drives circulation even when all of
    // the newly generated tracer leaves directly through the flue.
    const double power = burning ? 21000 : 0;
    const double rise = burning ? .32 + 1.30 * (1 - capture) : 0;
    const double sink = (room.high.volume - minVolume) / (burning ? 85. : 30.);
    const double mixing =
        .045 + .16 * rates.exchange + .12 * std::sqrt(std::max(0., room.low.degrees - room.high.degrees));
    auto loss = room.advance({rates.low, rates.high, outside(), rise, sink, mixing, power * .30, power * .70,
                              source * (1 - capture)},
                             shell, minVolume, dt);
    seconds += dt;
    emitted += source * dt;
    exhausted += source * capture * dt + loss.smoke;
    heated += power * dt;
    lost += loss.joules;
    auto result = rain(water, capacity, .125, raining ? .001 : 0, dt);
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
