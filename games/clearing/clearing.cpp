#include "clearing.hpp"
#include "exchange.hpp"

namespace clearing {
void World::apply(Action a) {
    switch (a) {
    case Action::boards:
        missingBoards = !missingBoards;
        break;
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
double World::firePower() const {
    // The fire draws from the base of the hearth, below the lowest interface.
    // F supplies a standing ignition source. Air determines the intensity.
    return burning ? std::clamp((room.low.oxygenFraction - .145) / .035, 0., 1.) : 0.;
}
double World::oxygenAt(Vec p) const {
    if (!interior(p))
        return ambientOxygen;
    double fraction = std::clamp(.5 + (p.y - boundary()) / (2 * blend), 0., 1.);
    return std::lerp(room.low.oxygenFraction, room.high.oxygenFraction, fraction);
}
double World::degreesAt(Vec eye) const {
    if (!interior(eye))
        return outside();
    double fraction = std::clamp(.5 + (eye.y - boundary()) / (2 * blend), 0., 1.);
    return std::lerp(room.low.degrees, room.high.degrees, fraction);
}
double World::concentration(Vec eye) const {
    if (!interior(eye))
        return plumes.density(eye);
    double fraction = std::clamp(.5 + (eye.y - boundary()) / (2 * blend), 0., 1.);
    return std::lerp(room.low.density(), room.high.density(), fraction);
}
double World::transmission(Vec eye) const {
    return std::exp(-extinction * concentration(eye));
}
Draft World::draft(const Openings &air) const {
    if (air.count > maxGaps)
        throw std::invalid_argument("invalid gap count");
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
    double stackHead = head(air.shaft.centre.y) + firePower() * 9.81 * (air.shaft.centre.y - throat) * .16;
    std::array<AirPort, portCount> ports{wall(air.entrance.lower, speed),     wall(air.entrance.upper, speed),
                                         wall(air.side.lower, -speed),        wall(air.side.upper, -speed),
                                         AirPort{air.shaft.area, -stackHead}, wall(air.intake, speed)};
    for (unsigned i = 0; i < air.count; ++i) {
        auto &[gap, n] = air.gaps[i];
        double inward = -speed * (n.x + n.z);
        ports[firstExtra + 2 * i] = wall(gap.lower, inward);
        ports[firstExtra + 2 * i + 1] = wall(gap.upper, inward);
    }
    auto q = balanceAir(ports);
    Draft d{q[0] + q[1], q[2] + q[3], q[4], q[5], 0, {q[0], q[1], q[2], q[3]}, {}, {}, {}, {}};
    // The pressure solve retains the signs of both bands. Split a band cut
    // by the interface in proportion to its clear vertical span.
    auto route = [&](Outlet outlet, const Aperture &a, Vec normal) {
        unsigned index = static_cast<unsigned>(outlet);
        double rate = q[index];
        double below = a.top > a.bottom ? std::clamp((level - a.bottom) / (a.top - a.bottom), 0., 1.)
                                        : double(a.centre.y < level);
        d.low.add(rate * below);
        d.high.add(rate * (1 - below));
        // Use precisely the donor concentrations that will leave the layer
        // in this step. Opposed bands must never cancel tracer export.
        double low = std::max(0., -rate) * below * room.low.density();
        double high = std::max(0., -rate) * (1 - below) * room.high.density();
        double split = std::clamp(level, a.bottom, a.top);
        double height = a.top - a.bottom;
        bool shaft = outlet == Outlet::chimney;
        double width = shaft ? std::sqrt(a.area) : height > 0 ? a.area / height : 0;
        Vec origin = a.centre;
        if (shaft)
            origin.y += .12;
        else if (low + high > 0) {
            // Hot exhaust curls upward as it crosses the reveal. Keep the
            // source inside the donor span even for a partially opened sash.
            origin.y =
                (low * std::lerp(a.bottom, split, .78) + high * std::lerp(split, a.top, .78)) / (low + high);
        }
        d.release[index] = {origin, low + high, normal, width, rate > 0 ? rate / a.area : 0., height};
        if (rate <= 0)
            return;
        // Sample each receiving layer separately on the exterior face.
        Vec across = normal.x ? Vec{0, 0, 1} : Vec{1, 0, 0};
        auto sample = [&](double flow, double bottom, double top, bool upper) {
            if (flow <= 0)
                return;
            for (double u : {-.333333333333, 0., .333333333333})
                for (double v : {.25, .75}) {
                    Vec point = origin + across * (width * u);
                    if (shaft)
                        point.z += (v - .5) * width;
                    else {
                        point = point + normal * .09;
                        point.y = std::lerp(bottom, top, v);
                    }
                    d.incoming.push_back({point, flow / 6, upper});
                }
        };
        sample(rate * below, a.bottom, split, false);
        sample(rate * (1 - below), split, a.top, true);
    };
    route(Outlet::doorLow, air.entrance.lower, {0, 0, -1});
    route(Outlet::doorHigh, air.entrance.upper, {0, 0, -1});
    route(Outlet::windowLow, air.side.lower, {1, 0, 0});
    route(Outlet::windowHigh, air.side.upper, {1, 0, 0});
    route(Outlet::intake, air.intake, {-1, 0, 0});
    for (unsigned i = 0; i < air.count; ++i) {
        auto &[gap, n] = air.gaps[i];
        unsigned id = firstExtra + 2 * i;
        route(static_cast<Outlet>(id), gap.lower, n);
        route(static_cast<Outlet>(id + 1), gap.upper, n);
        d.gapFlow += q[id] + q[id + 1];
    }
    // The pressure boundary is on the roof, but room air enters at the hearth.
    auto mouth = air.shaft;
    mouth.bottom = .25;
    mouth.top = throat;
    route(Outlet::chimney, mouth, {0, 1, 0});
    d.exchange = d.low.in + d.high.in;
    return d;
}
void World::tick(const Openings &air, double dt) {
    Shelter cabin{*this, air, {}};
    tickShelters(std::span(&cabin, 1), dt);
}
void World::advanceRoom(Draft &rates, double dt) {
    const double intensity = firePower();
    const double plumeFlow = .24 * intensity;
    const double capture = plumeFlow > 0 ? std::clamp(-rates.shaft / plumeFlow, 0., 1.) : 0.;
    const double source = .065 * intensity;
    // Accelerated clearing model. Heat drives circulation even when all of
    // the newly generated tracer leaves directly through the flue.
    const double power = fullWatts * intensity;
    const double rise = intensity * (.32 + 1.30 * (1 - capture));
    const double sink = (room.high.volume - minVolume) / std::lerp(30., 85., intensity);
    const double mixing =
        .045 + .16 * rates.exchange + .12 * std::sqrt(std::max(0., room.low.degrees - room.high.degrees));
    auto loss = room.advance({rates.low, rates.high, outside(), rise, sink, mixing, power * .30, power * .70,
                              source * (1 - capture), ambientOxygen, fuelOxygenRate * intensity},
                             shell, minVolume, dt);
    seconds += dt;
    emitted += source * dt;
    exhausted += source * capture * dt + loss.smoke;
    rates.release[static_cast<unsigned>(Outlet::chimney)].rate += source * capture;
    heated += power * dt;
    lost += loss.joules;
    oxygenIn += loss.oxygenIn;
    oxygenOut += loss.oxygenOut;
    oxygenUsed += loss.oxygenUsed;
    auto result = rain(water, capacity, .125, raining ? .001 : 0, dt);
    water = result.stored;
    spilled += result.overflow;
}
void tickShelters(std::span<const Shelter> sites, double dt) {
    std::vector<Exhaust> releases;
    std::vector<Inlet> samples;
    releases.reserve(sites.size());
    for (unsigned i = 0; i < sites.size(); ++i) {
        auto &[w, air, offset] = sites[i];
        auto rates = w.draft(air);
        w.advanceRoom(rates, dt);
        releases.push_back(rates.release);
        for (auto &sample : rates.incoming) {
            sample.point = sample.point + offset;
            sample.destination += 2 * i;
        }
        if (!i)
            samples = std::move(rates.incoming);
        else
            samples.insert(samples.end(), rates.incoming.begin(), rates.incoming.end());
    }
    // Sample all rooms against the previous outdoor state. An exhaust parcel
    // emitted this step cannot be inhaled or re-exported in that same step.
    for (auto &site : sites)
        collect(std::span(site.world.plumes.clouds), samples, dt, site.translation);
    for (auto &s : samples) {
        auto &w = sites[s.destination / 2].world;
        (s.destination % 2 ? w.room.high : w.room.low).smoke += s.received;
        w.returned += s.received;
    }
    for (unsigned i = 0; i < sites.size(); ++i) {
        auto &w = sites[i].world;
        w.plumes.tick(releases[i], w.windy ? (w.reversed ? -1. : 1.) : 0., dt);
    }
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
