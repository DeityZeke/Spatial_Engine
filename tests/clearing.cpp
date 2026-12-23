#include "clearing.hpp"
#include <iostream>
using namespace clearing;
#define CHECK(expr)                                                                                          \
    do {                                                                                                     \
        if (!(expr))                                                                                         \
            throw std::runtime_error(#expr);                                                                 \
    } while (0)
// Keep initial temperature, tracer and exterior fixed. Compare the same 30 s
// purge with a sliding sash, then obstruct the actual scene without a game action.
std::array<double, 5> purge(Style style) {
    World w;
    w.apply(Action::door);
    w.apply(Action::flue);
    std::array<double, 5> remaining{};
    double lastArea = -1;
    for (int i = 0; i <= 4; ++i) {
        auto frame = build(style, w);
        auto &air = frame.air;
        auto rates = w.draft(air);
        CHECK(air.side.area() > lastArea);
        lastArea = air.side.area();
        CHECK(std::abs(rates.entrance + rates.side + rates.intake + rates.shaft) < 1e-8);
        CHECK(rates.shaft == 0);
        World run = w;
        run.room.low.smoke = 69. / 75;
        run.room.high.smoke = 6. / 75;
        World halfStep = run;
        for (int k = 0; k < 1800; ++k)
            run.tick(air);
        remaining[i] = run.room.smoke();
        CHECK(std::abs(run.room.smoke() + run.exhausted - 1) < 1e-10);
        for (int k = 0; k < 3600; ++k)
            halfStep.tick(air, World::step * .5);
        CHECK(std::abs(run.room.smoke() - halfStep.room.smoke()) < .001);
        if (i > 0) {
            CHECK(remaining[i] < remaining[i - 1]);
            CHECK(rates.side < 0 && rates.entrance > 0);
            run.apply(Action::reverse);
            CHECK(std::abs(run.draft(air).side + rates.side) < 1e-10);
        } else
            CHECK(rates.exchange == 0);
        std::cout << (style == Style::grid ? "grid" : "mesh") << " window " << 25 * i << "%  "
                  << air.side.area() << " m2  " << rates.exchange << " m3/s  smoke left " << run.room.smoke()
                  << "\n";
        if (i == 4) {
            auto cover = style == Style::grid ? meshBox : gridBox;
            cover(frame.geometry, {{2.75, .875, 1.5}, {2.8125, 2.25, 3.375}}, scenery, 0);
            auto blocked = measure(frame.geometry);
            CHECK(blocked.side.area() == 0 && w.draft(blocked).exchange == 0);
        }
        w.apply(Action::wider);
    }
    CHECK(w.windowSteps == 4);
    return remaining;
}
void chimney(Style style) {
    World w;
    w.apply(Action::wind);
    auto frame = build(style, w);
    CHECK(w.draft(frame.air).exchange == 0);
    w.apply(Action::fire);
    auto hot = w.draft(frame.air);
    CHECK(hot.shaft < 0 && hot.intake > 0 && std::abs(hot.shaft + hot.intake) < 1e-10);
    auto raised = frame.air;
    raised.shaft.centre.y += 2;
    CHECK(w.draft(raised).shaft < hot.shaft);
    auto starved = frame.air;
    starved.intake.area = 0;
    CHECK(w.draft(starved).exchange == 0);
    // A plug above the roof must stop exhaust even with the damper open.
    frame.geometry.items.push_back({scenery, Box{{-.3, 6, 4.1}, {.3, 6.1, 4.7}}, 0});
    CHECK(measure(frame.geometry).shaft.area == 0);
    auto blocked = w;
    for (int i = 0; i < 1500; ++i) {
        w.tick(frame.air);
        blocked.tick(starved);
    }
    CHECK(w.room.smoke() < blocked.room.smoke() && w.room.mean() < blocked.room.mean());
    CHECK(std::abs(w.room.smoke() + w.exhausted - w.emitted) < 1e-10);
    // A warm room can exchange air through a single tall opening even at zero net flow.
    w.apply(Action::door);
    auto single = build(style, w).air;
    single.shaft.area = single.intake.area = 0;
    auto convection = w.draft(single);
    CHECK(std::abs(convection.entrance) < 1e-9 && convection.exchange > 0);
    CHECK(convection.bands[0] > 0 && convection.bands[1] < 0);
    // Restoring a clear flue should reduce accumulated smoke with the fire still burning.
    double before = blocked.room.smoke();
    for (int i = 0; i < 1800; ++i)
        blocked.tick(frame.air);
    CHECK(blocked.room.smoke() < before);
}
void layers(Style style) {
    World w;
    w.apply(Action::fire);
    w.apply(Action::daylight);
    w.apply(Action::rain);
    auto air = build(style, w).air;
    double initial = w.room.energy(w.shell);
    auto budget = [&](const World &v) {
        CHECK(v.room.low.smoke >= 0 && v.room.high.smoke >= 0);
        CHECK(std::abs(v.room.smoke() + v.exhausted - v.emitted) < 1e-9);
        CHECK(std::abs(v.room.energy(v.shell) - initial - v.heated + v.lost) < .001);
        CHECK(v.room.volume() == 75);
    };
    // Reported night/rain case. Full capture is possible only with sufficient draft.
    auto weak = w;
    auto partial = air;
    partial.intake.area *= .25;
    CHECK(weak.draft(partial).shaft < 0 && weak.draft(partial).shaft > -.24);
    for (int i = 0; i < 7200; ++i) {
        w.tick(air);
        weak.tick(partial);
        CHECK(w.room.smoke() == 0);
        budget(w);
        budget(weak);
    }
    CHECK(w.exhausted > 0 && weak.room.smoke() > 0);
    std::cout << "Night 120 s: flue " << w.draft(air).shaft << " smoke " << w.room.smoke()
              << " restricted intake " << weak.room.smoke() << "\n";
    // A cold exterior takes heat from the lining after shutdown.
    auto warm = w.room.energy(w.shell);
    w.apply(Action::fire);
    for (int i = 0; i < 3600; ++i)
        w.tick(air);
    CHECK(w.room.energy(w.shell) < warm);
    budget(w);

    World smoky;
    smoky.apply(Action::fire);
    smoky.apply(Action::flue);
    auto shut = build(style, smoky).air;
    const Vec eye{0, 1.57, 2}, crouched{0, .85, 2}, outside{0, 1.57, -2};
    for (int i = 0; i < 1500; ++i) {
        smoky.tick(shut);
        if (i == 599)
            CHECK(smoky.boundary() > eye.y && smoky.room.high.degrees > smoky.room.low.degrees);
    }
    budget(smoky);
    CHECK(smoky.boundary() < eye.y && smoky.boundary() > crouched.y);
    CHECK(smoky.room.high.density() > smoky.room.low.density());
    CHECK(smoky.transmission(eye) < smoky.transmission(crouched));
    CHECK(smoky.degreesAt(eye) > smoky.degreesAt(crouched));
    CHECK(smoky.transmission(outside) == 1 && smoky.degreesAt(outside) == smoky.outside());
    smoky.apply(Action::fire);
    smoky.apply(Action::door);
    smoky.apply(Action::ventHeight);
    World high = smoky;
    auto highAir = build(style, high).air;
    smoky.apply(Action::ventHeight);
    auto lowAir = build(style, smoky).air;
    CHECK(std::abs(highAir.side.area() - lowAir.side.area()) < 1e-9);
    CHECK(highAir.side.upper.area > lowAir.side.upper.area);
    for (int i = 0; i < 600; ++i) {
        high.tick(highAir);
        smoky.tick(lowAir);
    }
    std::cout << "Equal-area window " << highAir.side.area() << " m2 after 10 s: high " << high.room.smoke()
              << " low " << smoky.room.smoke() << "\n";
    CHECK(high.room.smoke() < smoky.room.smoke());
    budget(high);
    budget(smoky);
}
void oxygenAndFire(Style style) {
    World w;
    const double initial = w.room.oxygen();
    auto budget = [&](const World &v) {
        CHECK(std::abs(initial + v.oxygenIn - v.oxygenOut - v.oxygenUsed - v.room.oxygen()) < 1e-9);
        CHECK(std::abs(v.oxygenUsed - v.heated * (World::fuelOxygenRate / World::fullWatts)) < 1e-9);
        CHECK(std::abs(v.oxygenUsed - v.emitted * (World::fuelOxygenRate / .065)) < 1e-9);
        CHECK(v.room.low.oxygenFraction >= 0 && v.room.high.oxygenFraction >= 0);
    };
    auto mouth = Walker{{0, 1.57, 2}}.breathPoint();
    w.apply(Action::fire);
    auto flue = build(style, w).air;
    w.apply(Action::flue);
    auto shut = build(style, w).air;
    World clear = w, half = w;
    clear.apply(Action::flue);
    Breathing player;
    for (int i = 0; i < 7200; i++) {
        w.tick(shut);
        clear.tick(flue);
        half.tick(shut, w.step / 2);
        half.tick(shut, w.step / 2);
        player.tick(clear.concentration(mouth), clear.oxygenAt(mouth), clear.step);
        CHECK(clear.room.smoke() == 0 && clear.transmission(mouth) == 1);
        CHECK(player.cough == 0 && player.strain == 0 && player.exposure == 0);
        budget(w);
        budget(clear);
        if (i == 599) {
            CHECK(w.firePower() == 1 && w.oxygenIn == 0 && w.oxygenOut == 0);
            CHECK(std::abs(w.room.oxygen() - (initial - 10 * World::fuelOxygenRate)) < 1e-10);
        }
    }
    budget(half);
    CHECK(std::abs(w.room.oxygen() - half.room.oxygen()) < .001);
    CHECK(std::abs(w.firePower() - half.firePower()) < .001);
    CHECK(w.firePower() < clear.firePower() && clear.firePower() < .6);
    CHECK(player.oxygenStrain > .5 && player.pace() < 1);
    CHECK(clear.oxygenAt({0, 1.5, -1}) == World::ambientOxygen);
    CHECK(clear.oxygenAt(mouth) < Breathing::lowOxygen);
    CHECK(clear.oxygenAt({0, 2.8, 2}) > clear.oxygenAt(mouth));
    std::cout << "120 s blocked / clear flue power " << w.firePower() << " / " << clear.firePower()
              << ", clear mouth O2 " << 100 * clear.oxygenAt(mouth) << "%";
    clear.apply(Action::door);
    clear.apply(Action::window);
    auto both = build(style, clear).air;
    for (int i = 0; i < 1500; i++) {
        clear.tick(both);
        budget(clear);
        player.tick(clear.concentration(mouth), clear.oxygenAt(mouth), clear.step);
    }
    CHECK(clear.firePower() == 1 && clear.oxygenAt(mouth) > .19 && player.effort() == 0);
    std::cout << ", after cross draft " << 100 * clear.oxygenAt(mouth) << "%\n";
    clear.apply(Action::fire);
    auto used = clear.oxygenUsed;
    for (int i = 0; i < 120; i++)
        clear.tick(both);
    budget(clear);
    CHECK(clear.firePower() == 0 && clear.oxygenUsed == used);
    // No oxygen, no fire output. The sustained ignition source can resume
    // only when the incoming air reaches the hearth.
    World starved;
    starved.room.low.oxygenFraction = starved.room.high.oxygenFraction = 0;
    starved.apply(Action::fire);
    starved.tick(shut);
    CHECK(starved.oxygenUsed == 0 && starved.heated == 0 && starved.emitted == 0);
    for (int i = 0; i < 3600; i++)
        starved.tick(both);
    CHECK(starved.oxygenUsed > 0 && starved.firePower() > .9);
}
void exposureAndExhaust(Style style) {
    World w;
    w.apply(Action::flue);
    w.apply(Action::fire);
    auto sealed = build(style, w).air;
    for (int i = 0; i < 1500; ++i)
        w.tick(sealed);
    CHECK(w.plumes.clouds.empty());
    Walker player{{0, 1.57, 2}};
    auto sample = [&](const Walker &walker) { return w.concentration(walker.breathPoint()); };
    Breathing standing, low;
    bool coughed = false;
    Walker crouched = player;
    crouched.eye.y = .85;
    for (int i = 0; i < 360; ++i) {
        w.tick(sealed);
        standing.tick(sample(player), w.oxygenAt(player.breathPoint()), w.step);
        low.tick(sample(crouched), w.oxygenAt(crouched.breathPoint()), w.step);
        coughed |= standing.cough > 0;
    }
    CHECK(coughed && standing.exposure > low.exposure && standing.strain > low.strain);
    CHECK(standing.pace() < low.pace());
    double dose = standing.exposure;
    for (int i = 0; i < 900; ++i)
        standing.tick(sample(Walker{}), w.oxygenAt(Walker{}.breathPoint()), w.step);
    CHECK(standing.strain == 0 && standing.cough == 0 && standing.exposure == dose);

    // A single warm doorway can vent smoke even at zero net volume flow.
    w.apply(Action::door);
    auto doorway = build(style, w).air;
    doorway.intake.area = 0;
    auto single = w.draft(doorway);
    CHECK(std::abs(single.entrance) < 1e-8 && single.bands[0] > 0 && single.bands[1] < 0);
    CHECK(single.release[0].rate == 0 && single.release[1].rate > 0);
    w.apply(Action::window);
    auto both = build(style, w).air;
    auto inventory = [](const World &room) {
        CHECK(std::abs(room.exhausted - room.returned - room.plumes.retained() - room.plumes.dispersed) <
              1e-9);
        CHECK(std::abs(room.emitted + room.returned - room.room.smoke() - room.exhausted) < 1e-9);
    };
    auto calm = w;
    calm.apply(Action::wind);
    auto convect = calm.draft(both);
    CHECK(convect.release[1].rate > 0 && convect.release[3].rate > 0);
    CHECK(convect.release[0].inflowSpeed > 0 && convect.release[2].inflowSpeed > 0);
    for (int i = 0; i < 300; i++) {
        calm.tick(both);
        inventory(calm);
    }
    auto edited = w;
    edited.apply(Action::boards);
    edited.apply(Action::reverse);
    auto frame = build(style, edited);
    CHECK(frame.air.count == 1 && both.count == 0);
    CHECK(std::abs(frame.air.gaps[0].bands.area() - 1.15 * .88) < .015);
    auto gap = edited.draft(frame.air);
    CHECK(gap.gapFlow < 0 && gap.release[firstExtra + 1].rate > 0);
    CHECK(std::abs(gap.gapFlow + gap.side + gap.intake + gap.entrance) < 1e-8);
    // A foreign panel divides the new opening without any game action.
    auto cover = style == Style::grid ? meshBox : gridBox;
    cover(frame.geometry, {{2, 1.25, -.125}, {2.125, 2.25, .25}}, scenery, 0);
    CHECK(measure(frame.geometry).count == 2);
    cover(frame.geometry, {{1.5, 1.25, -.125}, {2.75, 2.25, .25}}, scenery, 0);
    CHECK(measure(frame.geometry).count == 0);
    for (bool reversed : {false, true}) {
        World plume = w;
        if (reversed)
            plume.apply(Action::reverse);
        auto d = plume.draft(both);
        auto &source = d.release[reversed ? 1 : 3];
        CHECK(source.origin.y > 1.9 && source.origin.y < 2.19);
        CHECK(reversed ? source.origin.z >= 0 && source.origin.z < .17
                       : source.origin.x > 2.83 && source.origin.x < 3);
        CHECK(d.release[reversed ? 3 : 1].inflowSpeed > 0 && source.inflowSpeed == 0);
        CHECK((d.side > 0) == reversed && (d.entrance < 0) == reversed);
        const Outlet out = reversed ? Outlet::doorHigh : Outlet::windowHigh;
        const Outlet in = reversed ? Outlet::windowHigh : Outlet::doorHigh;
        bool exited = false, pooled = false, cleared = false;
        double maxDensity = 0;
        for (int i = 0; i < 360; ++i) {
            plume.tick(both);
            inventory(plume);
            for (auto &p : plume.plumes.clouds) {
                CHECK(p.source != in && p.source != Outlet::chimney);
                if (p.source != out)
                    continue;
                exited = true;
                pooled |= p.underEave;
                cleared |= p.clear && p.centre.y > (reversed ? 4.45 : 2.65);
                if (p.centre.y < 2.25)
                    maxDensity = std::max(maxDensity, plume.concentration(p.centre));
            }
        }
        CHECK(exited && pooled && cleared && maxDensity > 0);
        World turned = plume;
        CHECK(turned.returned == 0);
        turned.apply(Action::reverse);
        for (int i = 0; i < 90; i++) {
            turned.tick(both);
            inventory(turned);
        }
        CHECK(turned.returned > .001);
        std::cout << "Wind reversal returned " << turned.returned << "\n";
        plume.apply(Action::door);
        plume.apply(Action::window);
        plume.tick(sealed);
        CHECK(!plume.plumes.clouds.empty());
        for (int i = 0; i < 450; ++i)
            plume.tick(sealed);
        CHECK(plume.plumes.clouds.empty());
        CHECK(plume.returned == 0);
        inventory(plume);
    }
    World hearth;
    hearth.apply(Action::fire);
    auto flueOpen = build(style, hearth).air;
    for (int i = 0; i < 600; i++)
        hearth.tick(flueOpen);
    CHECK(!hearth.plumes.clouds.empty() && hearth.room.smoke() == 0);
    for (auto &p : hearth.plumes.clouds)
        CHECK(p.source == Outlet::chimney);
    inventory(hearth);
}
void neighbours(Style style) {
    // A second cabin on higher ground downwind of the gable. Both
    // facades share a wind direction but solve their own room pressure.
    World source;
    source.apply(Action::reverse);
    source.apply(Action::flue);
    source.apply(Action::fire);
    auto sealed = build(style, source).air;
    for (int i = 0; i < 1800; i++)
        source.tick(sealed);
    source.apply(Action::door);
    source.apply(Action::window);
    auto open = build(style, source).air;
    auto trial = [&](World emitter, bool windowOpen, Vec position) {
        World receiver;
        receiver.apply(Action::reverse);
        receiver.apply(Action::flue);
        receiver.apply(Action::door);
        if (windowOpen)
            receiver.apply(Action::window);
        auto second = build(style, receiver).air;
        std::array sites{Shelter{emitter, open, {}}, Shelter{receiver, second, position}};
        Breathing player;
        for (int i = 0; i < 720; i++) {
            tickShelters(sites);
            if (i == 60)
                CHECK(receiver.room.smoke() == 0);
            player.tick(receiver.concentration({0, 1.5, 2}), receiver.oxygenAt({0, 1.5, 2}), World::step);
            double total = 0;
            for (auto &site : sites) {
                auto &w = site.world;
                total += w.room.smoke() + w.plumes.retained() + w.plumes.dispersed;
                CHECK(std::abs(w.emitted + w.returned - w.room.smoke() - w.exhausted) < 1e-9);
            }
            CHECK(std::abs(total - emitter.emitted) < 1e-9);
        }
        CHECK(receiver.emitted == 0);
        return player.exposure;
    };
    Vec uphill{-4.8, 5.1, -5.4};
    double dose = trial(source, true, uphill);
    std::cout << "Downwind cabin exposure " << dose << "\n";
    CHECK(dose > 0);
    CHECK(trial(source, false, uphill) == 0);
    CHECK(trial(source, true, {6, 5.1, -5.4}) == 0);
}
int main() {
    auto grid = purge(Style::grid), mesh = purge(Style::mesh);
    for (int i = 0; i <= 4; ++i)
        CHECK(std::abs(grid[i] - mesh[i]) < .005);
    for (auto style : {Style::grid, Style::mesh}) {
        oxygenAndFire(style);
        exposureAndExhaust(style);
        neighbours(style);
        layers(style);
        chimney(style);
        World w;
        auto initial = build(style, w);
        const double tolerance = style == Style::mesh ? 1e-9 : .02;
        CHECK(initial.air.entrance.area() == 0 && initial.air.side.area() == 0);
        CHECK(std::abs(initial.air.shaft.area - .5 * .49) < tolerance);
        CHECK(std::abs(initial.air.intake.area - .46 * .22) < tolerance);
        Walker player{{0, 1.57, -1}, 0, 0};
        auto aimed = [&](const Frame &f) {
            auto hit = f.geometry.first(player.eye, player.forward(), 10);
            CHECK(hit.complete && hit.closestKnown);
            return hit.closestKnown->id;
        };
        CHECK(aimed(initial) == door);
        for (int i = 0; i < 60; i++)
            player.walk(initial, 1, 0, World::step);
        CHECK(player.eye.z < 0);
        w.apply(Action::door);
        auto open = build(style, w);
        CHECK(std::abs(open.air.entrance.area() - 1.18 * (2.18 - .075)) < tolerance);
        CHECK(aimed(open) == flue);
        CHECK(aimed(initial) == door);
        for (int i = 0; i < 60; i++)
            player.walk(open, 1, 0, World::step);
        CHECK(player.inside());
        player.yaw = 3.14159;
        CHECK(player.target(open) == door);
        Walker jamb{{.7, 1.57, 2}, 3.14159, 0};
        CHECK(jamb.target(open) == door);
        Walker distant{{0, 1.57, -5}, 0, 0};
        CHECK(distant.target(open) == 0);
        auto obscured = open;
        obscured.geometry.items.push_back({scenery, Box{{-.5, 0, .6}, {.5, 2, .8}}, 0});
        CHECK(player.target(obscured) == scenery);
        player.yaw = 0;
        w.apply(Action::fire);
        w.apply(Action::rain);
        World observed = w, closed = w, vented = w, calm = w;
        closed.apply(Action::door);
        closed.apply(Action::flue);
        vented.apply(Action::window);
        calm.apply(Action::window);
        calm.apply(Action::wind);
        auto sealed = build(style, closed).air;
        auto both = build(style, vented).air;
        CHECK(sealed.shaft.area == 0 && sealed.entrance.area() == 0 && sealed.side.area() == 0);
        CHECK(std::abs(both.side.area() - (3.28 - 1.61) * (2.18 - .91)) < tolerance);
        for (int i = 0; i < 6000; i++) {
            if (i % 600 == 0) {
                auto view = build(style, observed);
                CHECK(aimed(view) == flue);
            }
            w.tick(open.air);
            observed.tick(open.air);
            closed.tick(sealed);
            vented.tick(both);
            calm.tick(both);
        }
        CHECK(w.room.smoke() == observed.room.smoke() && w.room.mean() == observed.room.mean());
        CHECK(closed.room.smoke() > 1 && w.room.smoke() == 0 && vented.room.smoke() == 0);
        CHECK(closed.room.mean() > vented.room.mean() && vented.room.mean() > 12);
        CHECK(w.water == World::capacity && std::abs(w.spilled - .0005) < 1e-10);
        auto flow = w.draft(open.air).exchange;
        auto cross = vented.draft(both).exchange;
        CHECK(closed.draft(sealed).exchange < flow && flow < cross);
        CHECK(calm.draft(both).exchange < cross && calm.room.mean() > vented.room.mean());
        // The same provider-independent input log must keep both hosts in step.
        CHECK(flow == observed.draft(open.air).exchange && w.water == observed.water &&
              w.spilled == observed.spilled);
        for (auto &item : open.geometry.items) {
            if ((item.color >> 24) != 2)
                continue;
            auto foliage = std::get<Box>(item.shape);
            CHECK(foliage.lo.y > 1.9);
            CHECK(foliage.hi.x <= -3 || foliage.lo.x >= 3 || foliage.hi.z <= 0 || foliage.lo.z >= 5);
        }
    }
    std::cout << "Both hosts passed opening, movement, ventilation, heat and rain comparisons\n";
}
