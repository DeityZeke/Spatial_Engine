#include "clearing.hpp"
#include "exchange.hpp"

namespace clearing {
void World::apply(Action a) {
    switch (a) {
    case Action::canopy:
        canopy = !canopy;
        break;
    case Action::boards:
        workshop.section({});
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
        burning = !burning && (!stove || fuelJ() > 0);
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
bool World::indoors(Vec p) {
    return std::abs(p.x) < 2.83 && p.z > .17 && p.z < 4.83 && p.y > floorY && p.y < 4.14 - .5 * std::abs(p.x);
}
bool World::refuel() {
    if (!stove || !rack)
        return false;
    --rack;
    starterJ += chargeJ;
    return true;
}
double World::firePower() const {
    if (range())
        throw std::logic_error("range needs current openings");
    if (stove)
        return planBurn(combustion(), airState.room.low.oxygenFraction, burning, fuelJ(), step).rate.intensity;
    return react(combustion(), airState.room.low.oxygenFraction, burning, 1.).intensity;
}
AirSample World::sample(Vec p) const {
    if (indoors(p))
        return sampleAir(airState.room, profile, p.y);
    return {outside(), ambientOxygen, airState.plumes.density(p)};
}
double World::oxygenAt(Vec p) const {
    return sample(p).oxygen;
}
double World::degreesAt(Vec p) const {
    return sample(p).degrees;
}
double World::concentration(Vec p) const {
    return sample(p).smoke;
}
double World::transmission(Vec p) const {
    return sample(p).transmission(extinction);
}
Environment World::settings(const Openings &air, double seconds, Burn *prepared) const {
    if (air.count > maxGaps)
        throw std::invalid_argument("invalid gap count");
    Vec wind = windVelocity();
    Environment env{profile,
                    residualShell(),
                    minVolume,
                    outside(),
                    ambientOxygen,
                    wind,
                    wind * .28,
                    {.32, 1.30, 30., 85., .045, .16, .12},
                    {.1, 7., .37, .23, .12, .07, 1.02},
                    {combustion(), burning, 1., false, .30, Outlet::chimney, .24, .16},
                    {},
                    air.obstacles};
    auto shaft = air.shaft;
    shaft.bottom = .25;
    shaft.top = 1.3;
    env.vents = {{air.entrance.lower, {0, 0, -1}, .09},
                 {air.entrance.upper, {0, 0, -1}, .09},
                 {air.side.lower, {1, 0, 0}, .09},
                 {air.side.upper, {1, 0, 0}, .09},
                 {shaft, {0, 1, 0}, .12},
                 {air.intake, {-1, 0, 0}, .09}};
    for (unsigned i = 0; i < air.count; i++) {
        const auto &[gap, n] = air.gaps[i];
        env.vents.push_back({gap.lower, n, .09});
        env.vents.push_back({gap.upper, n, .09});
    }
    if (stove) {
        double oxygenLimit = std::numeric_limits<double>::infinity();
        if (range()) {
            // Series losses at two orifices carrying the same air. The room's
            // separate make-up inlet, wind and wall openings stay in the network.
            auto &area = env.vents[Outlet::chimney].opening.area;
            if (!(air.fireboxArea >= 0 && std::isfinite(air.fireboxArea)))
                throw std::invalid_argument("invalid firebox inlet");
            area = area && air.fireboxArea ? area * air.fireboxArea / std::hypot(area, air.fireboxArea) : 0;
            // Proxy for flue temperature. A lit pilot starts the cold draft.
            // It is fixed during this step so limiting the burn cannot change the flow we used.
            double rise = std::max(burning ? 25. : 0., .45 * (stove->temperature(1) - outside()));
            env.source.stackLift = 0;
            env.source.thermalLift = rise / (273.15 + outside() + rise);
            constexpr double excessAir = 1.8;
            env.source.captureFlow = excessAir * env.source.model.oxygenRate / ambientOxygen;
            double flow = -airflow(airState.room, env).bands[Outlet::chimney];
            oxygenLimit = std::max(0., flow) * airState.room.low.oxygenFraction / excessAir;
        }
        auto burn = planBurn(env.source.model, airState.room.low.oxygenFraction, burning, fuelJ(),
                             seconds, oxygenLimit);
        env.source.supply = burn.supply;
        if (prepared)
            *prepared = burn;
        env.source.model.watts -= stove->solidWatts();
    }
    return env;
}
Draft World::draft(const Openings &air) const {
    auto env = settings(air);
    auto flow = airflow(airState.room, env);
    auto &q = flow.bands;
    double gaps = 0;
    for (size_t i = firstExtra; i < q.size(); i++)
        gaps += q[i];
    double door = q[0] + q[1], window = q[2] + q[3], shaft = q[4], intake = q[5];
    return {std::move(flow), door, window, shaft, intake, gaps, std::move(env.vents)};
}
static Vec indoorVelocity(Vec point, std::span<const double> bands, std::span<const Vent> vents);
Vec exposedWind(Vec wind,Vec point,const Obstacles *shelter) {
    double speed = length(wind);
    if (!speed || !shelter)
        return wind;
    // Sample a narrow fan upwind. An obstruction's lee fades with distance.
    Vec upwind = wind * (-1 / speed), across = cross(upwind, {0, 1, 0});
    double exposure = 0;
    constexpr double reach = 8;
    for (int i = -2; i <= 2; ++i) {
        auto hit = shelter->distance(point, upwind + across * (.12 * i), reach);
        exposure += hit ? .2 + .8 * *hit / reach : 1.;
    }
    return wind*(exposure/5);
}
WindSample World::windAt(Vec point, const Draft &flow, const Obstacles *shelter) const {
    if (!indoors(point))
        return {exposedWind(windVelocity(),point,shelter),false};
    return {indoorVelocity(point, flow.bands, flow.vents), true};
}
static Vec indoorVelocity(Vec point, std::span<const double> bands, std::span<const Vent> vents) {
    // Read-only approximation for the one-room preview. Distribute each inlet
    // among the outlets by their share of exhaust. Each path has a faster core
    // and a soft edge. Opposing contributions combine as vectors.
    if (vents.size() != bands.size())
        throw std::invalid_argument("draft geometry mismatch");
    Vec velocity{};
    double exhaust = 0;
    for (double q : bands)
        exhaust += std::max(0., -q);
    auto centre = [](const Aperture &a) {
        // The exterior chimney cap connects to the room at the hearth.
        return Vec{a.centre.x, .5 * (a.bottom + a.top), a.centre.z};
    };
    for (size_t i = 0; i < bands.size(); ++i) {
        if (bands[i] <= 0)
            continue;
        auto &a = vents[i].opening;
        Vec start = centre(a);
        for (size_t j = 0; j < bands.size(); ++j) {
            if (bands[j] >= 0)
                continue;
            auto &b = vents[j].opening;
            Vec path = centre(b) - start;
            double span = length(path);
            if (span < 1e-6)
                continue;
            Vec direction = path * (1 / span);
            double t = std::clamp(dot(point - start, direction) / span, 0., 1.);
            Vec offset = point - (start + path * t);
            double area = std::lerp(a.area, b.area, t) + .15 * span * t * (1 - t);
            double volumeRate = bands[i] * (-bands[j] / exhaust);
            // Fall off gradually away from the core to represent entrained room air.
            double weight = 1. / (1. + dot(offset, offset) / (.04 + .28 * area));
            velocity = velocity + direction * (weight * volumeRate / area);
        }
    }
    return velocity;
}
void World::tick(const Openings &air, double dt, AtmosphereWork *work) {
    Shelter site{*this, air, {}};
    tickShelters(std::span(&site, 1), dt, work);
}
void tickShelters(std::span<const Shelter> sites, double dt, AtmosphereWork *work, OutdoorSearch search) {
    std::vector<Region> regions;
    std::vector<Capture> buckets;
    struct Prepared {
        Hearth stove;
        ContactStep contact;
        double fuelJ;
        Moisture moisture;
        WaterKit vessels;
        SolidOwner panel{};
        double roomJ{},outsideJ{};
    };
    std::vector<Prepared> pending;
    for (auto &[w, air, offset] : sites) {
        Burn burn{};
        auto env = w.settings(air, dt, &burn);
        if (w.stove) {
            auto &next = pending.emplace_back(Prepared{*w.stove, {}, burn.remainingJ, w.moisture, w.vessels});
            const auto &room = w.airState.room;
            double highJ;
            double speed = 0, exchange = 0;
            if (w.range()) {
                auto flow = airflow(room, env);
                exchange = flow.exchange;
                if (w.stove->water().kg)
                    speed = length(indoorVelocity(w.stove->waterSurface(), flow.bands, env.vents));
            }
            next.contact = next.stove.step(burn.rate.intensity, dt, room, w.boundary(), highJ,
                                           w.fixedCooling, speed, w.moisture.vapourKg / room.volume());
            env.highExchangeWatts = highJ / dt;
            env.wallExchangeWatts = w.stove->wallWatts(w.airState.room.wall);
            env.lowExchangeWatts = (next.contact.exported - highJ) / dt - env.wallExchangeWatts;
            if (w.range()) {
                const auto &before = w.stove->water(), &after = next.stove.water();
                Moisture::Boundary boundary{room.volume(), room.mean(), w.outside(),
                                            w.raining ? .98 : World::dryWeatherRH, exchange,
                                            World::glassCapacity, World::glassArea, 1 - .25 * w.windowSteps};
                double watts = next.moisture.advance(boundary, dt, after.exportedKg - before.exportedKg,
                                                      after.exportedJ - before.exportedJ) / dt;
                watts += next.vessels.advance(next.moisture, boundary, air, w.raining, dt) / dt;
                env.lowExchangeWatts += watts * room.low.volume / room.volume();
                env.highExchangeWatts += watts * room.high.volume / room.volume();
            }
            if(w.panel) next.panel=w.advancePanel(dt,env,next.roomJ,next.outsideJ);
        } else if(w.panel) throw std::logic_error("Panel needs a village shelter");
        regions.push_back({w.airState, std::move(env), offset});
        buckets.push_back(rain(w.water, w.capacity, .125, w.raining && !air.bucketCovered ? .001 : 0, dt));
    }
    advanceAtmospheres(regions, dt, {}, work, search);
    size_t index = 0;
    for (size_t i = 0; i < sites.size(); i++) {
        auto &world = sites[i].world;
        if (world.stove) {
            auto &next = pending[index++];
            world.plateRate =
                (next.stove.temperature(Hearth::plate) - world.stove->temperature(Hearth::plate)) / dt;
            world.stove = std::move(next.stove);
            world.moisture = next.moisture;
            world.vessels = next.vessels;
            world.contact = next.contact;
            if(next.panel) {
                world.panel=std::move(next.panel);
                world.panelToRoom=next.roomJ;
                world.panelToOutside=next.outsideJ;
            }
            if (next.fuelJ < world.fuelJ()) {
                world.starterJ = std::min(world.starterJ, next.fuelJ);
                world.wood.burnTo(next.fuelJ - world.starterJ);
            }
            if (next.fuelJ == 0)
                world.burning = false;
        }
        sites[i].world.water = buckets[i].stored;
        sites[i].world.spilled += buckets[i].overflow;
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
    auto id = hit.closestKnown ? hit.closestKnown->id : 0;
    return id >= Hearth::first && id < Hearth::first + 4 ? unsigned(hearth) : id;
}
void Walker::walk(const Frame &f, double ahead, double strafe, double dt, bool village) {
    double pace = dt * 3.2 / std::max(1., std::hypot(ahead, strafe));
    double dx = (ahead * std::sin(yaw) + strafe * std::cos(yaw)) * pace;
    double dz = (ahead * std::cos(yaw) - strafe * std::sin(yaw)) * pace;
    auto free = [&](double x, double z) {
        if (!village && (x < -12 || x > 5.1 || z < -11 || z > 12))
            return false;
        for (auto &b : f.blockers)
            if (x > b.lo.x - .22 && x < b.hi.x + .22 && z > b.lo.z - .22 && z < b.hi.z + .22)
                return false;
        // Old village saves may start inside the newly furnished footprint.
        // Let the walker leave, then reject further entry.
        if (f.rangeFurniture)
            for (auto b : WaterKit::supports) {
                auto inside = [&](double u, double v) {
                    return u > b.lo.x - .22 && u < b.hi.x + .22 && v > b.lo.z - .22 && v < b.hi.z + .22;
                };
                if (inside(x, z) && !inside(eye.x, eye.z))
                    return false;
            }
        return true;
    };
    if (free(eye.x + dx, eye.z))
        eye.x += dx;
    if (free(eye.x, eye.z + dz))
        eye.z += dz;
}
void Breathing::tick(double concentration, double oxygen, double dt) {
    // Fictional gameplay scale. Track lifetime exposure separately from
    // reversible breathing difficulty. Clearer air can reduce strain.
    const double severity = std::clamp(concentration / .035, 0., 1.);
    smoke.advance(concentration, severity, .15, .08, dt);
    // Track oxygen independently. Smoke alone drives the cough reflex.
    double deficit = std::clamp((lowOxygen - oxygen) / .035, 0., 1.);
    shortage.advance(std::max(0., lowOxygen - oxygen), deficit, .12, deficit > 0 ? 0. : .10, dt);
    cooldown = std::max(0., cooldown - dt);
    cough = std::max(0., cough - dt);
    if (smoke.strain >= .32 && severity > .35 && cooldown == 0) {
        cough = .55;
        cooldown = 3.1 - 1.7 * smoke.strain;
    }
}
} // namespace clearing
