#include "environment.hpp"
#include "exposure.hpp"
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
    Combustion source{.1, .2, 900, .01, .002};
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
int main() {
    sharedBoundary();
    chemistry();
    transfer();
    obstruction();
    std::cout << "Environmental reaction, transport, obstruction, replay and rollback passed\n";
}
