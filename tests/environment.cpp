#include "environment.hpp"
#include "exposure.hpp"
#include "inlets.hpp"
#include "pressure.hpp"
#include <iostream>
using namespace spatial;
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x))                                                                                            \
            throw std::runtime_error(#x);                                                                    \
    } while (0)
template <class Error = std::invalid_argument, class F> void rejects(F attempt) {
    try {
        attempt();
    } catch (const Error &) {
        return;
    }
    throw std::runtime_error("expected rejection");
}
constexpr double step = 1. / 60;
Atmosphere chamber() {
    return {.room = {{8, 18, 0, .21}, {4, 18, 0, .21}, 18}, .plumes = {}};
}
Environment laboratory() {
    // Independent 12 m³ fixture. Two opposing wall ports in the lower layer.
    return {{0, 4, .1},
            {10000, 0, 0},
            1,
            18,
            .21,
            {2, 0, 0},
            {.5, 0, 0},
            {0, 0, 60, 60, .03, 0, 0},
            {.1, 4, .3, .1, .04, .02, .5},
            {{.1, .2, 900, .01, .002}, false, 1, false, .5, std::nullopt, 0, 0},
            {{{.5, {-1, 1, 0}, .5, 1.5}, {-1, 0, 0}}, {{.5, {1, 1, 0}, .5, 1.5}, {1, 0, 0}}},
            {}};
}
void chemistry() {
    {
        auto room = chamber();
        Region test{room, laboratory()};
        test.inputs.wallExchangeWatts = 2000;
        advanceAtmospheres(std::span(&test, 1), 1.);
        CHECK(room.room.wall == 18.2 && room.exchanged == 2000);
        test.inputs.wallExchangeWatts = -1e9;
        rejects([&] { advanceAtmospheres(std::span(&test, 1), 1.); });
        CHECK(room.room.wall == 18.2 && room.exchanged == 2000 && room.seconds == 1);
    }
    Combustion source{.1, .2, 900, .01, .002};
    // Half oxygen response, but only 90 J left for a one-second step.
    auto final = planBurn(source, .15, true, 90, 1);
    CHECK(final.remainingJ == 0 && std::abs(final.supply - .2) < 1e-12);
    CHECK(std::abs(final.rate.watts - 90) < 1e-12 && std::abs(final.rate.smokeRate - .001) < 1e-12 &&
          std::abs(final.rate.oxygenRate - .0002) < 1e-12);
    CHECK(planBurn(source, .1, true, 90, 1).remainingJ == 90);
    CHECK(planBurn(source, .21, false, 90, 1).remainingJ == 90);
    CHECK(planBurn(source, .21, true, 0, 1).rate.intensity == 0);
    auto limited = planBurn(source, .21, true, 900, 1, .0005);
    CHECK(limited.rate.intensity == .25 && limited.remainingJ == 675);
    CHECK(planBurn(source, .21, true, 90, 1, .0005).remainingJ == 0);
    CHECK(planBurn(source, .21, true, 900, 1, 0).remainingJ == 900);
    rejects([&] { planBurn(source, .21, true, 900, 1, -1); });
    rejects([&] { planBurn(source, .21, true, -1, 1); });
    rejects([&] { planBurn(source, .21, true, 10, 0); });
    CHECK(react(source, .21, true, 1).watts == 900);
    CHECK(react(source, .21, false, 1).watts == 0);
    CHECK(react(source, .21, true, 0).watts == 0);
    CHECK(react(source, .21, true, .25).watts == 225);
    CHECK(std::abs(react(source, .15, true, 1).intensity - .5) < 1e-12);
    CHECK(react(source, 0, true, 1).oxygenRate == 0);
    rejects([&] { react(source, 1.1, true, 1); });
    auto a = chamber();
    Region region{a, laboratory()};
    auto &e = region.inputs;
    e.source.ignited = true;
    e.source.upper = true;
    e.vents.clear();
    a.room.high.oxygenFraction = .15;
    auto heat = a.room.energy(e.shell), oxygen = a.room.oxygen();
    advanceAtmospheres(std::span(&region, 1), 1.);
    CHECK(std::abs(a.room.energy(e.shell) - heat - 450) < 1e-8);
    CHECK(std::abs(a.room.smoke() - .005) < 1e-12 && std::abs(oxygen - a.room.oxygen() - .001) < 1e-12);
    auto top = sampleAir(a.room, e.profile, 3);
    CHECK(top.oxygen < .16 && top.degrees > 18 && top.smoke > 0);
    CHECK(std::abs(top.transmission(5, 2) - std::exp(-10 * top.smoke)) < 1e-12);
    Exposure probe;
    probe.advance(top.smoke, .5, .2, 0, 1);
    CHECK(probe.strain == .1 && probe.dose == top.smoke);
    a.room.high.oxygenFraction = a.room.low.oxygenFraction = 0;
    double prev = a.heated;
    advanceAtmospheres(std::span(&region, 1), step);
    CHECK(a.heated == prev);
    e = laboratory();
    e.source.ignited = true;
    for (int i = 0; i < 3600; i++) {
        advanceAtmospheres(std::span(&region, 1), step);
        if ((i + 1) % 900 == 0)
            std::cout << "Replenishment at " << (i + 1) / 60 << " s: " << a.room.low.oxygenFraction
                      << " oxygen, " << airflow(a.room, e).fire.watts << " W\n";
    }
    CHECK(a.room.low.oxygenFraction > .19 && a.heated > prev);
}
void transfer() {
    auto a = chamber(), b = chamber();
    a.room.low.smoke = 1;
    auto original = a, other = b;
    std::array regions{Region{a, laboratory()}, Region{b, laboratory(), {2.3, 0, 0}}};
    std::array replay{Region{original, laboratory()}, Region{other, laboratory(), {2.3, 0, 0}}};
    for (int i = 0; i < 240; i++) {
        auto observed = airflow(a.room, regions.front().inputs);
        CHECK(observed.bands[1] < 0 && observed.bands[0] > 0);
        CHECK(sampleAir(a.room, regions.front().inputs.profile, 1).smoke >= 0);
        advanceAtmospheres(regions, step);
        advanceAtmospheres(replay, step);
        CHECK(a.room.smoke() == original.room.smoke() && b.returned == other.returned);
        CHECK(a.plumes.retained() == original.plumes.retained());
        double sum = 0;
        for (auto &r : regions) {
            auto &s = r.state;
            sum += s.room.smoke() + s.plumes.retained() + s.plumes.dispersed;
        }
        CHECK(std::abs(sum - 1) < 1e-10);
    }
    CHECK(b.room.smoke() > 0 && b.returned > 0);
    // Fail once during the second room solve and once after first-pool
    // withdrawals, drift, pending emissions and dispersion have run.
    auto unchanged = [&] {
        CHECK(a.seconds == original.seconds && b.seconds == other.seconds);
        CHECK(a.room.smoke() == original.room.smoke() && b.room.smoke() == other.room.smoke());
        CHECK(a.plumes.retained() == original.plumes.retained() && b.returned == other.returned);
        CHECK(a.plumes.dispersed == original.plumes.dispersed);
        CHECK(a.plumes.clouds.front().age == original.plumes.clouds.front().age);
    };
    auto &later = regions.back().inputs;
    later.minVolume = 10;
    rejects([&] { advanceAtmospheres(regions, step); });
    unchanged();
    later = laboratory();
    later.aerosol.lifetime = -1;
    rejects([&] { advanceAtmospheres(regions, step); });
    unchanged();
    later = laboratory();
    Scene missing;
    missing.unavailable.push_back({{-10, -10, -10}, {10, 10, 10}});
    later.obstacles = std::make_shared<Obstacles>(missing);
    CHECK(!b.plumes.clouds.empty());
    rejects<std::runtime_error>([&] { advanceAtmospheres(regions, step); });
    unchanged();
    later = laboratory();
    std::array duplicate{regions[0], regions[0]};
    rejects([&] { advanceAtmospheres(duplicate, step); });
    unchanged();
    for (int i = 0; i < 12; i++) {
        advanceAtmospheres(regions, step);
        advanceAtmospheres(replay, step);
    }
    unchanged();
}
void obstruction() {
    auto e = laboratory();
    Scene mixed;
    gridBox(mixed, {{-1, 1, -1}, {.125, 2, .875}}, 1, 0);
    meshBox(mixed, {{-.5, 2.5, -.5}, {1., 2.75, .5}}, 2, 0);
    mixed.items.push_back({3, Box{{-.125, 1.75, -.5}, {.5, 2., .75}}, 0});
    Obstacles tree(mixed);
    for (int x = -20; x <= 20; x++)
        for (int z = -20; z <= 20; z++) {
            Vec origin{x / 16., 0, z / 16.};
            for (Vec dir : {Vec{0, 1, 0}, Vec{.125, 1, -.25}}) {
                auto expected = mixed.first(origin, dir, 4).closestKnown;
                auto found = tree.distance(origin, dir, 4);
                CHECK(bool(expected) == bool(found));
                if (found)
                    CHECK(*found == expected->metres);
            }
        }
    for (int provider = 0; provider < 3; provider++) {
        Scene s;
        Box roof{{-1, 1.5, -1}, {1, 1.5625, 1}};
        if (provider == 0)
            s.items.push_back({12, roof, 0});
        else if (provider == 1)
            gridBox(s, roof, 12, 0);
        else
            meshBox(s, roof, 12, 0);
        auto index = std::make_shared<Obstacles>(s);
        const auto &surfaces = *index;
        ObstacleField field;
        field.add(index);
        auto d = surfaces.distance({0, 1, 0}, {0, 1, 0}, 1);
        CHECK(d && *d == .5);
        CHECK(!surfaces.distance({1.1, 1, 0}, {0, 1, 0}, 2));
        Plumes held;
        held.clouds.push_back({{{0, 1, 0}, 1, .3}, 0, 0, {1, 0, 0}});
        auto free = held;
        bool pooled = false, escaped = false;
        for (int i = 0; i < 225; i++) {
            held.tick({}, e.drift, e.aerosol, field, step);
            free.tick({}, e.drift, e.aerosol, {}, step);
            const auto &p = held.clouds.front();
            if (p.centre.x < 1)
                CHECK(p.centre.y < 1.5);
            pooled |= p.underObstacle;
            escaped |= p.centre.x > 1 && p.centre.y > 1.6 && p.clear;
            CHECK(held.retained() == free.retained());
            if (i == 90) {
                auto removed = held;
                for (int j = 0; j < 60; j++)
                    removed.tick({}, e.drift, e.aerosol, {}, step);
                CHECK(removed.clouds.front().centre.y > 1.5 && free.clouds.front().centre.y > 1.5);
            }
        }
        CHECK(pooled && escaped);
        s.unavailable.push_back({{-.5, 1.2, -.5}, {.5, 1.3, .5}});
        rejects<std::runtime_error>([&] { Obstacles(s).distance({0, 1, 0}, {0, 1, 0}, 1); });
    }
}
void sharedBoundary() {
    // Only the receiver provides the solid. The emitter's cloud is large
    // enough to reach every intake sample through it without occlusion.
    for (int provider = 0; provider < 3; ++provider) {
        Scene screen;
        auto board = [&](double lo, double hi) {
            Box b{{-1.25, lo, -3}, {-1.1875, hi, 3}};
            if (provider == 0)
                screen.items.push_back({1, b, 0});
            else if (provider == 1)
                gridBox(screen, b, 1, 0);
            else
                meshBox(screen, b, 1, 0);
        };
        board(-1, .5);
        board(1.5, 4);
        auto gap = std::make_shared<Obstacles>(screen);
        board(.5, 1.5);
        auto sealed = std::make_shared<Obstacles>(screen);
        Vec origin{-7, 4, -8}, other = origin + Vec{2.375, 0, 0};
        auto a = chamber(), b = chamber();
        a.plumes.clouds.push_back({{{1., 1, 0}, 1, .95}, 0, 0, {1, 0, 0}});
        std::array sites{Region{a, laboratory(), origin}, Region{b, laboratory(), other}};
        auto &env = sites[0].inputs;
        env.aerosol.radius = .95;
        env.aerosol.lift = 0;
        env.aerosol.growth = 0;
        env.drift = {1, 0, 0};
        auto &barrier = sites[1].inputs.obstacles;
        barrier = sealed;
        for (int i = 0; i < 18; i++) {
            advanceAtmospheres(sites, step);
            CHECK(a.plumes.clouds.front().centre.x < 1.125);
            CHECK(b.returned == 0 && b.room.smoke() == 0);
        }
        Vec farSide{1.375, 1, 0};
        CHECK(a.plumes.clouds.front().density(farSide) > 0 && a.plumes.density(farSide) == 0);
        CHECK(a.plumes.density({1., 1, 0}) > 0);
        auto snapshot = a;
        CHECK(outdoorDensity(sites, origin + farSide) == 0);
        barrier = gap;
        CHECK(outdoorDensity(sites, origin + farSide) > 0);
        CHECK(b.returned == 0 && a.plumes.retained() == snapshot.plumes.retained());
        for (int i = 0; i < 24; i++)
            advanceAtmospheres(sites, step);
        CHECK(b.returned > 0 && a.plumes.clouds.front().centre.x > 1.1875);
        CHECK(a.plumes.density(farSide) > 0 && snapshot.plumes.density(farSide) == 0);
        double sum = 0;
        for (auto &r : sites)
            sum += r.state.room.smoke() + r.state.plumes.retained() + r.state.plumes.dispersed;
        CHECK(std::abs(sum - 1) < 1e-10);

        // Missing evidence behind the nearest known blocker is irrelevant,
        // regardless of placement order. Missing coverage in front must fail.
        Scene unknown;
        unknown.unavailable.push_back({{1.26, -1, -1}, {1.3, 3, 1}});
        auto unavailable = std::make_shared<Obstacles>(unknown);
        for (bool reverse : {false, true}) {
            ObstacleField field;
            if (reverse)
                field.add(unavailable, origin);
            field.add(sealed, other);
            if (!reverse)
                field.add(unavailable, origin);
            CHECK(!field.clear({1, 1, 0}, farSide, origin));
            rejects<std::runtime_error>([&] { field.clear(farSide, {1, 1, 0}, origin); });
        }
        // A rejected inlet probe cannot leave even a partial withdrawal.
        auto c = chamber(), d = chamber();
        c.plumes.clouds.push_back({{{1., 1, 0}, 1, .95}, 0, 0, {1, 0, 0}});
        std::array bad{Region{c, laboratory(), origin}, Region{d, laboratory(), other}};
        bad[0].inputs.obstacles = unavailable;
        rejects<std::runtime_error>([&] { advanceAtmospheres(bad, step); });
        CHECK(c.plumes.retained() == 1 && c.seconds == 0 && d.seconds == 0 && d.returned == 0);
    }
}
void connected() {
    // Three equal resistances in series between two fixed heads.
    std::array path{PressureEdge{0, 1, .5, 3}, PressureEdge{1, 2, .5, 0}, PressureEdge{2, 0, .5, 3}};
    auto series = balanceNetwork(2, path);
    for (auto q : series.rate)
        CHECK(std::abs(q - .62) < 1e-10);
    CHECK(std::abs(series.pressure[1] - 1) < 1e-10 && std::abs(series.pressure[2] + 1) < 1e-10);
    path[1].area = 0;
    for (auto q : balanceNetwork(2, path).rate)
        CHECK(q == 0);
    path[1].area = -1;
    rejects([&] { balanceNetwork(2, path); });
    // A closed three-node loop and a disconnected dead end. Reversing
    // edge enumeration must not change the solution.
    std::array loop{PressureEdge{1, 2, .5, 6}, PressureEdge{2, 3, .5, 0}, PressureEdge{3, 1, .5, 0},
                    PressureEdge{4, 5, .5, 3}};
    auto closed = balanceNetwork(5, loop);
    std::reverse(loop.begin(), loop.end());
    auto permuted = balanceNetwork(5, loop);
    for (size_t i = 0; i < loop.size(); i++) {
        CHECK(std::abs(closed.rate[i] - (i == 3 ? 0. : .62)) < 1e-10);
        CHECK(std::abs(closed.rate[i] - permuted.rate[3 - i]) < 1e-10);
    }
    // Warm, smoky, oxygen-poor air at the source with a clean neighbour.
    auto a = chamber(), b = chamber();
    a.room.low = {8, 28, .8, .12};
    b.room.low = {8, 18, 0, .21};
    std::array sites{Region{a, laboratory()}, Region{b, laboratory(), {2, .25, 0}}};
    sites[0].inputs.vents.pop_back();
    sites[1].inputs.vents.erase(sites[1].inputs.vents.begin());
    std::array links{AirLink{0, 1, {.5, {1, 1, 0}, .5, 1.5}}};
    auto rates = networkAirflow(sites, links);
    double q = rates.links.front();
    CHECK(q > 0 && std::abs(q - rates.rooms[0].bands[0]) < 1e-10);
    CHECK(std::abs(q + rates.rooms[1].bands[0]) < 1e-10);
    CHECK(std::abs(rates.rooms[1].lowFeed.smoke - q * .1) < 1e-12);
    auto &shell = sites[0].inputs.shell;
    auto energy = a.room.energy(shell) + b.room.energy(shell), oxygen = a.room.oxygen() + b.room.oxygen();
    advanceAtmospheres(sites, step, links);
    CHECK(std::abs(b.room.smoke() - step * q * .1) < 1e-12 && a.plumes.retained() == 0);
    CHECK(b.room.low.degrees > 18 && b.room.low.oxygenFraction < .21);
    CHECK(std::abs(a.room.smoke() + b.room.smoke() - .8) < 1e-12);
    CHECK(std::abs(a.room.energy(shell) + b.room.energy(shell) - energy) < 1e-8);
    CHECK(std::abs(a.room.oxygen() + b.room.oxygen() - oxygen) < 1e-12);
    for (auto &r : sites)
        r.inputs.wind = {-2, 0, 0};
    CHECK(networkAirflow(sites, links).links.front() < 0);
    advanceAtmospheres(sites, step, links);
    CHECK(a.returned > 0);
    auto saved = a, other = b;
    sites[1].inputs.aerosol.batch = 0;
    rejects([&] { advanceAtmospheres(sites, step, links); });
    CHECK(a.room.smoke() == saved.room.smoke() && a.returned == saved.returned && a.seconds == saved.seconds);
    CHECK(b.room.oxygen() == other.room.oxygen() && b.seconds == other.seconds);
    links[0].to = 0;
    rejects([&] { networkAirflow(sites, links); });
    // Two sealed chambers with opposing exchange above and below the neutral plane.
    a = chamber();
    b = chamber();
    a.room.low = {8, 36, .8, .12};
    a.room.high = {4, 36, .4, .12};
    for (auto &r : sites) {
        r.inputs = laboratory();
        r.inputs.vents.clear();
    }
    std::array slots{AirLink{0, 1, {.4, {1, .75, 0}, .5, 1.}}, AirLink{0, 1, {.4, {1, 2., 0}, 1.5, 2.5}}};
    CHECK(networkAirflow(sites, std::span(slots).first(1)).links[0] == 0);
    auto f = networkAirflow(sites, slots);
    CHECK(f.links[0] < 0 && f.links[1] > 0 && std::abs(f.links[0] + f.links[1]) < 1e-11);
    CHECK(std::abs(f.rooms[1].lowFeed.volume / f.links[1] - .75) < 1e-12);
    energy = a.room.energy(shell) + b.room.energy(shell);
    oxygen = a.room.oxygen() + b.room.oxygen();
    for (int i = 0; i < 600; i++)
        advanceAtmospheres(sites, step, slots);
    CHECK(b.room.smoke() > 0 && a.returned > 0 && b.room.mean() > 18);
    CHECK(a.plumes.retained() == 0 && b.plumes.retained() == 0);
    CHECK(std::abs(a.room.energy(shell) + b.room.energy(shell) - energy) < 1e-6);
    CHECK(std::abs(a.room.oxygen() + b.room.oxygen() - oxygen) < 1e-10);
    CHECK(std::abs(a.room.smoke() + b.room.smoke() - 1.2) < 1e-10);
    CHECK(a.collected == 0 && b.collected == 0);
}
void rotatedBarrier() {
    // A detached, independently placed wall lies between a parcel and a sample.
    Scene wall;
    gridBox(wall, {{-.0625, 0, -2}, {.0625, 2, 2}}, 1, 0);
    auto air = chamber();
    air.plumes.clouds.push_back({{{0, 1, -.25}, 1, 1}, 0, 0, {1, 0, 0}});
    std::array records{
        Domain{4, 0, {}, {}},
        Domain{9, 0, {{}, {0, 0, -1}, {0, 1, 0}, {1, 0, 0}}, std::make_shared<Obstacles>(wall)}};
    std::array site{Region{air, laboratory(), {}, std::make_shared<const Domains>(1, records), 4}};
    site[0].inputs.aerosol.radius = 1;
    Vec probe{0, 1, .25};
    CHECK(outdoorDensity(site, probe) == 0);
    advanceAtmospheres(site, step);
    records[1].local.origin.z = 3;
    site[0].snapshot = std::make_shared<const Domains>(2, records);
    CHECK(air.plumes.density(probe) == 0 && outdoorDensity(site, probe) > 0);
}
void movingEmitter() {
    auto a = chamber(), b = chamber();
    a.room.low.smoke = .8;
    auto empty = std::make_shared<Obstacles>(Scene{});
    std::array records{Domain{11, 0, {{-2, 0, -3}}, empty}, Domain{21, 0, {{.0, 0, -3}}, {}}};
    auto first = std::make_shared<const Domains>(1, records);
    std::array sites{Region{a, laboratory(), {}, first, 11}, Region{b, laboratory(), {}, first, 21}};
    sites[0].inputs.obstacles = empty;
    auto &pool = a.plumes;
    for (int i = 0; i < 7; i++)
        advanceAtmospheres(sites, step);
    CHECK(pool.clouds.size() == 1 && pool.retained() > pool.clouds[0].amount);
    Vec original = pool.clouds[0].centre + pool.storageOrigin();
    CHECK(outdoorDensity(sites, original) > 0);
    auto smoke = a.room.smoke(), oxygen = a.room.oxygen();
    // The source moves after a full batch plus one pending step.
    records[0].local = {{9, 0, 6}, {0, 0, -1}, {0, 1, 0}, {1, 0, 0}};
    auto next = std::make_shared<const Domains>(2, records);
    sites[0].snapshot = next;
    AtmosphereWork work{};
    rejects([&] { advanceAtmospheres(sites, step, {}, &work); });
    CHECK(a.room.smoke() == smoke && a.room.oxygen() == oxygen && work.samples == 0);
    sites[1].snapshot = next;
    CHECK(outdoorDensity(sites, original) > 0 && outdoorDensity(sites, {9, 1, 5}) == 0);
    CHECK(networkAirflow(sites, {}).rooms[0].bands[1] == 0);
    sites[0].inputs.wind = {0, 0, -2};
    CHECK(networkAirflow(sites, {}).rooms[0].bands[1] < 0);
    advanceAtmospheres(sites, step, {}, &work);
    CHECK(pool.clouds.size() == 2 && work.clouds == 1 && work.samples > 0);
    for (auto &p : pool.clouds)
        CHECK(length(p.centre + pool.storageOrigin() - original) < .5);
    for (int i = 0; i < 5; i++)
        advanceAtmospheres(sites, step);
    auto &fresh = pool.clouds.back();
    CHECK(fresh.normal.z == -1 && length(fresh.centre + pool.storageOrigin() - Vec{9, 1.28, 5}) < .16);
    CHECK(outdoorDensity(sites, original) > 0 && outdoorDensity(sites, {9, 1.28, 5}) > 0);
    double total = 0;
    for (auto &r : sites)
        total += r.state.room.smoke() + r.state.plumes.retained() + r.state.plumes.dispersed;
    CHECK(std::abs(total - .8) < 1e-10);
    // Explicit links must align. A disconnected peer may not silently follow.
    std::array port{AirLink{0, 1, {.5, {1, 1, 0}, .5, 1.5}, Vec{-1, 1, 0}}};
    rejects([&] { advanceAtmospheres(sites, step, port); });
    for (auto &s : sites)
        s.snapshot = first;
    CHECK(networkAirflow(sites, port).links.size() == 1);
    auto before = a.seconds;
    records[0].local = Rigid::rotation({1, 0, 0}, .1);
    auto tilted = std::make_shared<const Domains>(3, records);
    for (auto &s : sites)
        s.snapshot = tilted;
    rejects([&] { advanceAtmospheres(sites, step); });
    CHECK(a.seconds == before && b.seconds == before);
    for (auto &s : sites)
        s.snapshot = first;
    sites[0].inputs.obstacles.reset();
    rejects([&] { advanceAtmospheres(sites, step); });
    CHECK(a.seconds == before && b.seconds == before);
}
void sharedInlets() {
    Scene wall;
    gridBox(wall, {{-.0625, 0, -2}, {.0625, 2, 2}}, 1, 0);
    ObstacleField field;
    field.add(std::make_shared<Obstacles>(wall));
    // Competition crosses group boundaries in deliberately non-spatial order.
    // The first parcel is demand limited. The right side is behind a barrier.
    std::vector<Inlet> expected;
    for (unsigned i = 0; i < 113; ++i) {
        double x = ((i * 47) % 113) * .02 - 1.;
        expected.push_back({{x, 1, .01 * (i % 3)}, i % 7 ? 20. * (i + 1) : 0., i});
    }
    expected.push_back({{200, 2, 0}, 1, 113});
    expected.push_back({{200.125, 2, 0}, 1, 114});
    auto actual = expected;
    InletIndex index(actual, step);
    auto compare = [&](Vec offset, std::vector<Parcel> pool) {
        auto control = pool;
        collect(std::span(control), expected, step, offset, field);
        auto counts = index.collect(std::span(pool), offset, field);
        CHECK(counts.candidates <= counts.pairs);
        for (size_t i = 0; i < pool.size(); ++i)
            CHECK(control[i].amount == pool[i].amount);
        for (size_t i = 0; i < expected.size(); ++i)
            CHECK(actual[i].received == expected[i].received);
    };
    compare({}, {{{-.25, 1, 0}, 1, 1.5}});
    double received = 0;
    for (auto &s : actual) {
        if (s.point.x > .1 || !s.flow)
            CHECK(s.received == 0);
        received += s.received;
    }
    CHECK(std::abs(received - 1) < 1e-12);
    compare({200, 2, 0}, {{{}, .1, .125}, {{.25, 0, 0}, .3, .5}});
    compare({-5, 1, 2}, {{{5, 0, -2}, 1, 3}, {{-9, 5, 7}, .5, .01}});
    compare({1e16, 0, 0}, {{{-1e16, 1, 0}, .1, .75}});
    std::vector<Parcel> empty;
    InletIndex none({}, step);
    CHECK(!none.collect(std::span(empty), {}, field).pairs);
    rejects([&] { InletIndex invalid({}, 0); });
    expected.back().flow = -1;
    rejects([&] { InletIndex invalid(expected, step); });
    std::vector<Parcel> invalid{{{}, 1, 0}};
    rejects([&] { index.collect(std::span(invalid), {}, field); });
}
int main() {
    sharedInlets();
    rotatedBarrier();
    movingEmitter();
    connected();
    sharedBoundary();
    chemistry();
    transfer();
    obstruction();
    std::cout << "Pressure networks, reaction, transport, obstruction, replay and rollback passed\n";
}
