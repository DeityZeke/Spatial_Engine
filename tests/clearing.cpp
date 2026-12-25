#include "clearing.hpp"
#include <chrono>
#include <bit>
#include <iostream>
#include "heat_lab.hpp"
#include "heat_array.hpp"
#include "woodland_sound.hpp"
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
        run.airState.room.low.smoke = 69. / 75;
        run.airState.room.high.smoke = 6. / 75;
        World halfStep = run;
        for (int k = 0; k < 1800; ++k)
            run.tick(air);
        remaining[i] = run.airState.room.smoke();
        CHECK(std::abs(run.airState.room.smoke() + run.airState.exhausted - 1) < 1e-10);
        for (int k = 0; k < 3600; ++k)
            halfStep.tick(air, World::step * .5);
        CHECK(std::abs(run.airState.room.smoke() - halfStep.airState.room.smoke()) < .001);
        if (i > 0) {
            CHECK(remaining[i] < remaining[i - 1]);
            CHECK(rates.side < 0 && rates.entrance > 0);
            run.apply(Action::reverse);
            CHECK(std::abs(run.draft(air).side + rates.side) < 1e-10);
        } else
            CHECK(rates.exchange == 0);
        std::cout << (style == Style::grid ? "grid" : "mesh") << " window " << 25 * i << "%  "
                  << air.side.area() << " m2  " << rates.exchange << " m3/s  smoke left "
                  << run.airState.room.smoke() << "\n";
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
void chimneyControls(Style style) {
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
    CHECK(w.airState.room.smoke() < blocked.airState.room.smoke() &&
          w.airState.room.mean() < blocked.airState.room.mean());
    CHECK(std::abs(w.airState.room.smoke() + w.airState.exhausted - w.airState.emitted) < 1e-10);
    // A warm room can exchange air through a single tall opening even at zero net flow.
    w.apply(Action::door);
    auto single = build(style, w).air;
    single.shaft.area = single.intake.area = 0;
    auto convection = w.draft(single);
    CHECK(std::abs(convection.entrance) < 1e-9 && convection.exchange > 0);
    CHECK(convection.bands[0] > 0 && convection.bands[1] < 0);
    // Restoring a clear flue should reduce accumulated smoke with the fire still burning.
    double before = blocked.airState.room.smoke();
    for (int i = 0; i < 1800; ++i)
        blocked.tick(frame.air);
    CHECK(blocked.airState.room.smoke() < before);
}
void layers(Style style) {
    World w;
    w.apply(Action::fire);
    w.apply(Action::daylight);
    w.apply(Action::rain);
    auto air = build(style, w).air;
    double initial = w.airState.room.energy(w.shell);
    auto budget = [&](const World &v) {
        CHECK(v.airState.room.low.smoke >= 0 && v.airState.room.high.smoke >= 0);
        CHECK(std::abs(v.airState.room.smoke() + v.airState.exhausted - v.airState.emitted) < 1e-9);
        CHECK(std::abs(v.airState.room.energy(v.shell) - initial - v.airState.heated + v.airState.lost) <
              .001);
        CHECK(v.airState.room.volume() == 75);
    };
    // Reported night/rain case. Full capture is possible only with sufficient draft.
    auto weak = w;
    auto partial = air;
    partial.intake.area *= .25;
    CHECK(weak.draft(partial).shaft < 0 && weak.draft(partial).shaft > -.24);
    for (int i = 0; i < 7200; ++i) {
        w.tick(air);
        weak.tick(partial);
        CHECK(w.airState.room.smoke() == 0);
        budget(w);
        budget(weak);
    }
    CHECK(w.airState.exhausted > 0 && weak.airState.room.smoke() > 0);
    std::cout << "Night 120 s: flue " << w.draft(air).shaft << " smoke " << w.airState.room.smoke()
              << " restricted intake " << weak.airState.room.smoke() << "\n";
    // A cold exterior takes heat from the lining after shutdown.
    auto warm = w.airState.room.energy(w.shell);
    w.apply(Action::fire);
    for (int i = 0; i < 3600; ++i)
        w.tick(air);
    CHECK(w.airState.room.energy(w.shell) < warm);
    budget(w);

    World smoky;
    smoky.apply(Action::fire);
    smoky.apply(Action::flue);
    auto shut = build(style, smoky).air;
    const Vec eye{0, 1.57, 2}, crouched{0, .85, 2}, outside{0, 1.57, -2};
    for (int i = 0; i < 1500; ++i) {
        smoky.tick(shut);
        if (i == 599)
            CHECK(smoky.boundary() > eye.y &&
                  smoky.airState.room.high.degrees > smoky.airState.room.low.degrees);
    }
    budget(smoky);
    CHECK(smoky.boundary() < eye.y && smoky.boundary() > crouched.y);
    CHECK(smoky.airState.room.high.density() > smoky.airState.room.low.density());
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
    std::cout << "Equal-area window " << highAir.side.area() << " m2 after 10 s: high "
              << high.airState.room.smoke() << " low " << smoky.airState.room.smoke() << "\n";
    CHECK(high.airState.room.smoke() < smoky.airState.room.smoke());
    budget(high);
    budget(smoky);
}
void oxygenAndFire(Style style) {
    World w;
    w.legacyOxygen = true;
    const double initial = w.airState.room.oxygen();
    auto budget = [&](const World &v) {
        CHECK(std::abs(initial + v.airState.oxygenIn - v.airState.oxygenOut - v.airState.oxygenUsed -
                       v.airState.room.oxygen()) < 1e-9);
        CHECK(std::abs(v.airState.oxygenUsed -
                       v.airState.heated * (World::acceleratedRate / World::fullWatts)) < 1e-9);
        CHECK(std::abs(v.airState.oxygenUsed - v.airState.emitted * (World::acceleratedRate / .065)) < 1e-9);
        CHECK(v.airState.room.low.oxygenFraction >= 0 && v.airState.room.high.oxygenFraction >= 0);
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
        CHECK(clear.airState.room.smoke() == 0 && clear.transmission(mouth) == 1);
        CHECK(player.cough == 0 && player.smoke.strain == 0 && player.smoke.dose == 0);
        budget(w);
        budget(clear);
        if (i == 599) {
            CHECK(w.firePower() == 1 && w.airState.oxygenIn == 0 && w.airState.oxygenOut == 0);
            CHECK(std::abs(w.airState.room.oxygen() - (initial - 10 * World::acceleratedRate)) < 1e-10);
        }
    }
    budget(half);
    CHECK(std::abs(w.airState.room.oxygen() - half.airState.room.oxygen()) < .001);
    CHECK(std::abs(w.firePower() - half.firePower()) < .001);
    CHECK(w.firePower() < clear.firePower() && clear.firePower() < .6);
    CHECK(player.shortage.strain > .5 && player.pace() < 1);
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
    auto used = clear.airState.oxygenUsed;
    for (int i = 0; i < 120; i++)
        clear.tick(both);
    budget(clear);
    CHECK(clear.firePower() == 0 && clear.airState.oxygenUsed == used);
    // No oxygen, no fire output. The sustained ignition source can resume
    // only when the incoming air reaches the hearth.
    World starved;
    starved.airState.room.low.oxygenFraction = starved.airState.room.high.oxygenFraction = 0;
    starved.apply(Action::fire);
    starved.tick(shut);
    CHECK(starved.airState.oxygenUsed == 0 && starved.airState.heated == 0 && starved.airState.emitted == 0);
    for (int i = 0; i < 3600; i++)
        starved.tick(both);
    CHECK(starved.airState.oxygenUsed > 0 && starved.firePower() > .9);
}
void exposureAndExhaust(Style style) {
    World w;
    w.apply(Action::flue);
    w.apply(Action::fire);
    auto sealed = build(style, w).air;
    for (int i = 0; i < 1500; ++i)
        w.tick(sealed);
    CHECK(w.airState.plumes.clouds.empty());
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
    CHECK(coughed && standing.smoke.dose > low.smoke.dose && standing.smoke.strain > low.smoke.strain);
    CHECK(standing.pace() < low.pace());
    double dose = standing.smoke.dose;
    for (int i = 0; i < 900; ++i)
        standing.tick(sample(Walker{}), w.oxygenAt(Walker{}.breathPoint()), w.step);
    CHECK(standing.smoke.strain == 0 && standing.cough == 0 && standing.smoke.dose == dose);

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
        CHECK(std::abs(room.airState.exhausted - room.airState.returned - room.airState.plumes.retained() -
                       room.airState.plumes.dispersed) < 1e-9);
        CHECK(std::abs(room.airState.emitted + room.airState.returned - room.airState.room.smoke() -
                       room.airState.exhausted) < 1e-9);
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
    // Same room, different exterior. Follow one existing puff through
    // removal to distinguish release from a change to the emitter.
    auto covered = w;
    covered.apply(Action::canopy);
    auto roof = build(style, covered).air;
    CHECK(covered.draft(roof).bands == w.draft(both).bands);
    for (int i = 0; i < 255; ++i) {
        covered.tick(roof);
        inventory(covered);
    }
    auto trapped = [](const Puff &p) {
        return p.source == windowHigh && p.underObstacle && p.centre.x > 3.6 && p.centre.x < 4.0 &&
               p.centre.y < 2.33;
    };
    auto &clouds = covered.airState.plumes.clouds;
    auto selected = std::find_if(clouds.begin(), clouds.end(), trapped);
    CHECK(selected != clouds.end());
    auto phase = selected->phase;
    auto released = covered;
    released.apply(Action::canopy);
    for (int i = 0; i < 36; ++i) {
        covered.tick(roof);
        released.tick(both);
        inventory(covered);
        inventory(released);
    }
    auto altitude = [phase](const World &world) {
        for (const auto &p : world.airState.plumes.clouds)
            if (p.phase == phase)
                return p.centre.y;
        throw std::runtime_error("tracked puff disappeared");
    };
    CHECK(altitude(covered) < 2.33 && altitude(released) > 2.4);
    released.apply(Action::reverse);
    for (int i = 0; i < 90; i++) {
        released.tick(both);
        inventory(released);
    }
    CHECK(released.airState.returned > .001);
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
            for (auto &p : plume.airState.plumes.clouds) {
                CHECK(p.source != in && p.source != Outlet::chimney);
                if (p.source != out)
                    continue;
                exited = true;
                pooled |= p.underObstacle;
                cleared |= p.clear && p.centre.y > (reversed ? 4.45 : 2.65);
                if (p.centre.y < 2.25)
                    maxDensity = std::max(maxDensity, plume.concentration(p.centre));
            }
        }
        CHECK(exited && pooled && cleared && maxDensity > 0);
        World turned = plume;
        CHECK(turned.airState.returned == 0);
        turned.apply(Action::reverse);
        for (int i = 0; i < 90; i++) {
            turned.tick(both);
            inventory(turned);
        }
        CHECK(turned.airState.returned > .001);
        std::cout << "Wind reversal returned " << turned.airState.returned << "\n";
        plume.apply(Action::door);
        plume.apply(Action::window);
        plume.tick(sealed);
        CHECK(!plume.airState.plumes.clouds.empty());
        for (int i = 0; i < 450; ++i)
            plume.tick(sealed);
        CHECK(plume.airState.plumes.clouds.empty());
        CHECK(plume.airState.returned == 0);
        inventory(plume);
    }
    World hearth;
    hearth.apply(Action::fire);
    auto flueOpen = build(style, hearth).air;
    for (int i = 0; i < 600; i++)
        hearth.tick(flueOpen);
    CHECK(!hearth.airState.plumes.clouds.empty() && hearth.airState.room.smoke() == 0);
    for (auto &p : hearth.airState.plumes.clouds)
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
    {
        auto first = source;
        first.apply(Action::rain);
        World invalid;
        invalid.airState.room.low.volume = 0;
        std::array bad{Shelter{first, open, {}}, Shelter{invalid, sealed, {}}};
        bool rejected = false;
        try {
            tickShelters(bad, World::step);
        } catch (const std::invalid_argument &) {
            rejected = true;
        }
        CHECK(rejected && first.water == 0 && first.airState.seconds == source.airState.seconds);
        CHECK(first.airState.room.smoke() == source.airState.room.smoke() && invalid.airState.seconds == 0);
    }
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
                CHECK(receiver.airState.room.smoke() == 0);
            player.tick(receiver.concentration({0, 1.5, 2}), receiver.oxygenAt({0, 1.5, 2}), World::step);
            double total = 0;
            for (auto &site : sites) {
                auto &w = site.world;
                total += w.airState.room.smoke() + w.airState.plumes.retained() + w.airState.plumes.dispersed;
                CHECK(std::abs(w.airState.emitted + w.airState.returned - w.airState.room.smoke() -
                               w.airState.exhausted) < 1e-9);
            }
            CHECK(std::abs(total - emitter.airState.emitted) < 1e-9);
        }
        CHECK(receiver.airState.emitted == 0);
        return player.smoke.dose;
    };
    Vec uphill{-4.8, 5.1, -5.4};
    double dose = trial(source, true, uphill);
    std::cout << "Downwind cabin exposure " << dose << "\n";
    CHECK(dose > 0);
    CHECK(trial(source, false, uphill) == 0);
    CHECK(trial(source, true, {6, 5.1, -5.4}) == 0);
}
void ridgeTrial(Style style) {
    Ridge trial;
    // Retain the original independent-pressure experiment as a control.
    auto fixed = [&] {
        std::array sites{Shelter{trial.valley, trial.view.air, {}},
                         Shelter{trial.uphill, trial.receiver, Ridge::offset}};
        tickShelters(sites);
        trial.elapsed += World::step;
        if (trial.firstArrival < 0 && trial.uphill.airState.returned > 0)
            trial.firstArrival = trial.elapsed;
    };
    double gapTime = 0, gapAmount = 0;
    std::vector<double> control;
    for (auto layout : {Layout::screen, Layout::gap, Layout::bare}) {
        using Clock = std::chrono::steady_clock;
        using Millis = std::chrono::duration<double, std::milli>;
        auto start = Clock::now();
        trial.layout = layout;
        trial.reset(style);
        // The historical control uses a single combined upper index.
        trial.receiver = build(style, trial.uphill, layout).air;
        auto rates = trial.uphill.draft(trial.receiver).bands;
        if (control.empty())
            control = rates;
        CHECK(rates == control);
        auto ready = Clock::now();
        for (int i = 0; i < 720; i++) {
            fixed();
            double total = 0;
            for (auto *state : {&trial.valley.airState, &trial.uphill.airState})
                total += state->room.smoke() + state->plumes.retained() + state->plumes.dispersed;
            CHECK(std::abs(total - trial.valley.airState.emitted) < 1e-9);
        }
        auto done = Clock::now();
        auto name = layout == Layout::screen ? "sealed" : layout == Layout::gap ? "gap" : "bare";
        std::cout << "Ridge " << (style == Style::grid ? "grid " : "mesh ") << name << " first "
                  << trial.firstArrival << " received " << trial.uphill.airState.returned << " setup ms "
                  << Millis(ready - start).count() << " 720 steps ms " << Millis(done - ready).count()
                  << std::endl;
        if (layout == Layout::screen) {
            CHECK(trial.firstArrival < 0 && trial.uphill.airState.returned == 0);
            auto mass = trial.valley.airState.plumes.retained();
            trial.layout = Layout::gap;
            trial.receiver = build(style, trial.uphill, trial.layout).air;
            CHECK(trial.valley.airState.plumes.retained() == mass);
            for (int i = 0; i < 120; i++)
                fixed();
            CHECK(trial.uphill.airState.returned > 0);
        } else if (layout == Layout::gap) {
            gapTime = trial.firstArrival;
            gapAmount = trial.uphill.airState.returned;
            CHECK(gapTime > 0 && gapAmount > 0);
        } else {
            CHECK(trial.firstArrival > 0 && trial.firstArrival < gapTime);
            CHECK(trial.uphill.airState.returned > gapAmount);
        }
    }
}
void connectedRidge(Style style) {
    using Clock = std::chrono::steady_clock;
    using Millis = std::chrono::duration<double, std::milli>;
    Ridge r;
    double previousArea = -1, previousFlow = -1, previousTemp = 29, previousOxygen = 0;
    auto audit = [&] {
        double total = 0;
        for (auto *state : {&r.valley.airState, &r.uphill.airState, &r.porch}) {
            total += state->room.smoke() + state->plumes.retained() + state->plumes.dispersed;
            CHECK(std::abs(state->emitted + state->returned - state->exhausted - state->room.smoke()) < 1e-9);
        }
        CHECK(std::abs(total - r.valley.airState.emitted) < 1e-9);
    };
    for (auto layout : {Layout::screen, Layout::gap, Layout::bare}) {
        auto start = Clock::now();
        r.layout = layout;
        r.reset(style);
        auto ready = Clock::now();
        auto flow = networkAirflow(r.regions(), r.links);
        CHECK(flow.links.size() == 2);
        double q = flow.links[0] + flow.links[1];
        double area = 0;
        for (auto &v : r.screen)
            area += v.opening.area;
        CHECK(area > previousArea && q > previousFlow);
        CHECK(std::abs(flow.rooms[2].low.in + flow.rooms[2].high.in - q) < 1e-9);
        CHECK(flow.rooms[1].bands[windowLow] == 0 && flow.rooms[1].bands[windowHigh] == 0);
        if (layout == Layout::screen)
            CHECK(area == 0 && q == 0 && flow.rooms[1].exchange == 0);
        else
            CHECK(flow.rooms[2].pressure > flow.rooms[1].pressure && q < r.uphill.draft(r.receiver).side);
        previousArea = area;
        previousFlow = q;
        std::cout << "Connected " << (style == Style::grid ? "grid " : "mesh ")
                  << (layout == Layout::screen ? "sealed"
                      : layout == Layout::gap  ? "gap"
                                               : "bare")
                  << " area " << area << " q " << q << " pressure " << flow.rooms[1].pressure << std::endl;
        bool porchFirst = false;
        AtmosphereWork work;
        auto begin = Clock::now();
        for (int i = 0; i < 720; i++) {
            r.tick(&work);
            audit();
            porchFirst |= r.porch.returned > 0 && r.uphill.airState.returned == 0;
        }
        auto done = Clock::now();
        std::cout << "Work ms setup " << work.setupMs << " airflow " << work.airflowMs << " rooms "
                  << work.roomsMs << " collect " << work.collectMs << " drift " << work.driftMs << " samples "
                  << work.samples << " clouds " << work.clouds << std::endl;
        if (layout == Layout::screen)
            CHECK(r.firstArrival < 0 && r.porch.returned == 0);
        else
            CHECK(porchFirst && r.firstArrival > 0 && r.uphill.airState.room.smoke() > 0);
        std::cout << "Connected first " << r.firstArrival << " received " << r.uphill.airState.returned
                  << " porch " << r.porch.room.smoke() << " setup ms " << Millis(ready - start).count()
                  << " 720 steps ms " << Millis(done - begin).count() << std::endl;
        r.reverse();
        flow = networkAirflow(r.regions(), r.links);
        CHECK(std::abs(flow.links[0] + flow.links[1] + q) < 1e-8);
        for (int i = 0; i < 300; i++) {
            r.tick();
            audit();
        }
        if (layout != Layout::screen)
            CHECK(r.porch.plumes.retained() > 0);
        if (layout == Layout::bare) {
            auto saved = r.frames;
            auto &pool = r.porch.plumes;
            auto inventory = r.uphill.airState.room.smoke();
            CHECK(!pool.clouds.empty());
            auto p = pool.clouds.front().centre + pool.storageOrigin();
            auto before = networkAirflow(r.regions(), r.links).links;
            r.place(true, true);
            CHECK(saved->get(Ridge::upper).geometry == r.frames->get(Ridge::upper).geometry);
            CHECK(length(saved->world(Ridge::upper).origin - Ridge::offset) == 0);
            CHECK(length(r.frames->world(Ridge::vestibule).origin - r.frames->world(Ridge::upper).origin) ==
                  0);
            CHECK(r.uphill.airState.room.smoke() == inventory &&
                  networkAirflow(r.regions(), r.links).links != before);
            CHECK(length(pool.clouds.front().centre + pool.storageOrigin() - p) == 0);
            for (int i = 0; i < 120; i++) {
                r.tick();
                audit();
            }
        }
        r.warm = true;
        r.reset(style);
        if (layout == Layout::screen) {
            auto warm = networkAirflow(r.regions(), r.links);
            CHECK(warm.links[0] > 0 && warm.links[1] < 0);
            CHECK(std::abs(warm.links[0] + warm.links[1]) < 1e-10);
        }
        for (int i = 0; i < 720; i++) {
            r.tick();
            audit();
        }
        auto &room = r.uphill.airState.room;
        CHECK(room.mean() < previousTemp && room.oxygen() / room.volume() > previousOxygen);
        previousTemp = room.mean();
        previousOxygen = room.oxygen() / room.volume();
        std::cout << "Connected warm " << r.uphill.airState.room.mean() << " oxygen "
                  << r.uphill.airState.room.oxygen() / 75 << std::endl;
        r.warm = false;
    }
    // Close around existing smoke, then reopen without discarding the pocket.
    double trapped = r.porch.room.smoke();
    CHECK(trapped > 0);
    r.edit(0, false);
    CHECK(r.porch.room.smoke() == trapped);
    auto held = r.porch.collected, crossings = r.porch.returned;
    for (int i = 0; i < 120; i++) {
        r.tick();
        audit();
    }
    CHECK(r.porch.collected == held && r.porch.returned > crossings);
    r.edit(7, false);
    for (int i = 0; i < 120; i++) {
        r.tick();
        audit();
    }
    CHECK(r.porch.collected > held);
}
void filterTrial(Style style) {
    using Clock = std::chrono::steady_clock;
    using Millis = std::chrono::duration<double, std::milli>;
    Ridge r;
    r.layout = Layout::bare;
    r.reset(style);
    double linear = 0, filtered = 0, total = 0;
    CollectionCounts counts{};
    for (int i = 0; i < 720; i++) {
        r.tick();
        if (i % 6 != 5)
            continue;
        auto sites = r.regions();
        auto rates = networkAirflow(sites, r.links);
        std::vector<Inlet> samples;
        for (size_t k = 0; k < sites.size(); ++k) {
            for (auto s : rates.rooms[k].incoming) {
                s.point = sites[k].pose().point(s.point);
                samples.push_back(s);
            }
        }
        auto compare = samples;
        auto &field = r.frames->obstacles();
        for (auto &site : sites) {
            auto &pool = site.state.plumes;
            auto a = pool.clouds, b = a;
            Vec origin = pool.storageOrigin();
            auto baseline = [&] {
                auto t = Clock::now();
                collect(std::span(a), samples, World::step, origin, field);
                linear += Millis(Clock::now() - t).count();
            };
            auto candidate = [&] {
                auto t = Clock::now();
                auto c = collectFiltered(std::span(b), compare, World::step, origin, field);
                filtered += Millis(Clock::now() - t).count();
                counts.pairs += c.pairs;
                counts.candidates += c.candidates;
                counts.visibility += c.visibility;
            };
            if (i % 12 == 5) {
                baseline();
                candidate();
            } else {
                candidate();
                baseline();
            }
            for (size_t j = 0; j < a.size(); ++j)
                CHECK(a[j].amount == b[j].amount);
        }
        for (size_t j = 0; j < samples.size(); ++j) {
            CHECK(samples[j].received == compare[j].received);
            total += samples[j].received;
        }
    }
    CHECK(total > 0 && counts.visibility > 0 && counts.candidates < counts.pairs);
    std::cout << "Smoke filter pairs " << counts.pairs << " candidates " << counts.candidates
              << " visibility " << counts.visibility << " baseline " << linear << " filtered " << filtered
              << " ms\n";
}
void localEdits(Style style) {
    using Clock = std::chrono::steady_clock;
    Ridge r;
    r.reset(style);
    r.place(true, true);
    auto original = r.frames;
    auto pose = original->world(Ridge::panel);
    auto low = original->get(Ridge::lower).geometry, high = original->get(Ridge::upper).geometry;
    auto sample = [&](auto &frames) {
        return frames->obstacles().first(pose.point({4, 1.98, 2.2}), pose.direction({-1, 0, 0}), .6);
    };
    CHECK(sample(original).closestKnown->domain == Ridge::panel);
    r.adjust(1);
    CHECK(!sample(r.frames).closestKnown && sample(original).closestKnown);
    auto delta = r.journal.records().back().changes.front();
    CHECK(delta.before && !delta.after && delta.before->local.hi.y - delta.before->local.lo.y == .1875);
    auto retained = r.frames;
    auto bands = r.screen.data();
    auto flow = networkAirflow(r.regions(), r.links);
    r.edit(1, true);
    CHECK(r.frames == retained && r.screen.data() == bands &&
          r.journal.records().back().changes.front().channel == Channel::appearance);
    CHECK(flow.links == networkAirflow(r.regions(), r.links).links);
    auto version = r.journal.revision();
    r.surround.unavailable.push_back({{3.6, .1, 2}, {3.8, 2, 2.2}});
    bool rejected = false;
    try {
        r.edit(2, true);
    } catch (const std::runtime_error &) {
        rejected = true;
    }
    CHECK(rejected && r.frames == retained && r.journal.revision() == version && r.missing == 1 &&
          r.screen.data() == bands);
    r.surround.unavailable.clear();
    r.adjust(-1);
    CHECK(sample(r.frames).closestKnown && !sample(retained).closestKnown);
    double full = 0, local = 0;
    EditWork total{};
    int edits = 0;
    // Preload tracer so the comparison exercises transport through edited geometry.
    r.place(false, false);
    r.edit(-1, true);
    for (int i = 0; i < 360; i++)
        r.tick();
    CHECK(r.uphill.airState.room.smoke() > 0);
    r.reverse();
    r.place(true, true);
    Ridge oracle = r;
    for (int pass = 0; pass < 3; pass++) {
        for (int count : {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, -1, 0}) {
            auto start = Clock::now();
            EditWork work;
            r.edit(count, true, &work);
            local += std::chrono::duration<double, std::milli>(Clock::now() - start).count();
            total.author += work.author;
            total.journal += work.journal;
            total.index += work.index;
            total.openings += work.openings;
            total.discovery += work.discovery;
            ++edits;
            CHECK(low == r.frames->get(Ridge::lower).geometry &&
                  high == r.frames->get(Ridge::upper).geometry);
            CHECK(pose.origin == r.frames->world(Ridge::panel).origin);
            start = Clock::now();
            // Independently rebuild both cabins, merging the boards into the upper scene.
            oracle.view = build(style, oracle.valley, Layout::valley);
            auto wood = makeScreen(style, count, true);
            auto rebuilt = build(style, oracle.uphill, Layout::bare, &wood);
            auto &scene = rebuilt.geometry;
            oracle.receiver = std::move(rebuilt.air);
            oracle.links.clear();
            for (auto a : {oracle.receiver.side.lower, oracle.receiver.side.upper})
                if (a.area > 0)
                    oracle.links.push_back({2, 1, a, a.centre});
            oracle.screen = screenVents(scene);
            std::array records{Domain{Ridge::lower, 0, {}, oracle.view.air.obstacles},
                               Domain{Ridge::upper, 0, pose, oracle.receiver.obstacles},
                               Domain{Ridge::vestibule, Ridge::upper, {}, {}}};
            oracle.frames = std::make_shared<const Domains>(r.frames->revision(), records);
            full += std::chrono::duration<double, std::milli>(Clock::now() - start).count();
            CHECK(r.screen.size() == oracle.screen.size());
            for (size_t i = 0; i < r.screen.size(); i++) {
                auto a = r.screen[i].opening, b = oracle.screen[i].opening;
                CHECK(a.centre == b.centre && a.area == b.area && a.bottom == b.bottom && a.top == b.top);
            }
            for (int h = 0; h < 24; h++) {
                auto ray = [&](auto &frames) {
                    return frames->obstacles().first(pose.point({4, .04 + h * .09, 2.2}),
                                                     pose.direction({-1, 0, 0}), 1.5);
                };
                auto a = ray(r.frames), b = ray(oracle.frames);
                CHECK(a.complete && b.complete && bool(a.closestKnown) == bool(b.closestKnown));
                if (a.closestKnown)
                    CHECK(a.closestKnown->metres == b.closestKnown->metres);
            }
            CHECK(networkAirflow(r.regions(), r.links).links ==
                  networkAirflow(oracle.regions(), oracle.links).links);
            for (int j = 0; j < 7; j++) {
                r.tick();
                oracle.tick();
            }
            CHECK(r.porch.collected == oracle.porch.collected &&
                  r.uphill.airState.room.smoke() == oracle.uphill.airState.room.smoke());
        }
    }
    CHECK(r.journal.records().size() == Journal::capacity);
    std::cout << "Local edits " << edits << " author " << total.author << " journal " << total.journal
              << " discovery " << total.discovery << " openings " << total.openings << " indices "
              << total.index << " total " << local << " full " << full << " ms\n";
}
void construction(Style style) {
    World w;
    auto &kit = w.workshop;
    Vec eye{2, 1.57, -5};
    auto old = kit;
    auto before = kit.encode();
    auto reject = [](auto f) {
        try {
            f();
        } catch (const std::exception &) {
            return;
        }
        throw std::runtime_error("accepted invalid construction");
    };
    reject([&] { kit.move(1, 0, eye); });
    reject([&] { kit.section({3.8, 1.57, -1.4}); });
    reject([&] { kit.move(1, 4, {-10, 1, -8}); });
    CHECK(kit.encode() == before && kit.aim(eye, {0, 0, 1}) == 1);
    double cross = 0;
    for (unsigned mask = 0; mask < 16; mask++) {
        kit = old;
        for (int i = 0; i < 4; i++)
            if (mask & (1u << i))
                kit.move(i, i + 4, eye);
        auto frame = build(style, w);
        double open = 0;
        for (unsigned i = 0; i < frame.air.count; ++i)
            open += frame.air.gaps[i].bands.area();
        CHECK(std::abs(open - std::popcount(mask) * 1.15625 * .21875) < 1e-9);
        auto q = w.draft(frame.air);
        if (mask == 15)
            cross = q.gapFlow;
        for (int i = 0; i < 4; i++) {
            auto b = Workshop::bounds(i);
            auto hit = frame.geometry.first({2, (b.lo.y + b.hi.y) * .5, -.25}, {0, 0, 1}, .5);
            CHECK(hit.complete && bool(hit.closestKnown) == !(mask & (1u << i)));
            CHECK(kit.board(i).body.field().domain == Workshop::first + i);
            CHECK(kit.board(i).inventory().mass == old.board(i).inventory().mass);
            CHECK(kit.board(i).inventory().energy == old.board(i).inventory().energy);
        }
        auto saved = kit.encode();
        CHECK(Workshop::decode(saved, eye).encode() == saved);
    }
    CHECK(std::abs(cross) > .001 && old.encode() == before);
    // Diagnostic counters and preview queries must not change continuation.
    auto measured = w;
    measured.burning = w.burning = true;
    measured.damper = w.damper = false;
    auto air = build(style, w).air;
    AtmosphereWork counters{};
    for (int t = 0; t < 180; t++) {
        measured.workshop.aim(eye, {0, 0, 1});
        measured.tick(air, World::step, &counters);
        w.tick(air);
    }
    CHECK(measured.airState.room.smoke() == w.airState.room.smoke() &&
          measured.airState.room.mean() == w.airState.room.mean() &&
          measured.workshop.encode() == kit.encode());
    Walker player{{3.7, 1.57, -2.2}, 0, 0};
    auto fence = build(style, w);
    for (int i = 0; i < 20; ++i)
        player.walk(fence, 1, 0, World::step);
    CHECK(player.eye.z < -1.5);
    auto bytes = kit.encode();
    reject([&] { Workshop::decode(bytes, {3.6, 1.57, -1.4}); });
    bytes.back() ^= 1;
    reject([&] { Workshop::decode(bytes, eye); });
    kit.move(3, 8, eye);
    kit.move(0, 3, eye);
    CHECK(kit.occupant(8) == 3 && kit.occupant(3) == 0);
    kit = Workshop::decode(kit.encode(), eye);
    kit.section(eye);
    kit.section(eye);
    auto sealed = build(style, w);
    CHECK(sealed.air.count == 0);
    for (int i = 0; i < 20; ++i)
        player.walk(sealed, 1, 0, World::step);
    CHECK(player.eye.z > -1.);
}
void hearthTest(Style style) {
    World w;
    w.stove.emplace();
    auto &h = *w.stove;
    h.secondary = false;
    h.radiant = false;
    w.burning = true;
    auto f = build(style, w);
    CHECK(h.receiver() == -1 && w.draft(f.air).fire.watts == World::fullWatts);
    auto original = f.air.obstacles;
    auto compare = [&] {
        auto complete = build(style, w);
        auto flat = measure(complete.geometry);
        CHECK(f.geometry.items == complete.geometry.items && f.blockers == complete.blockers);
        CHECK(f.air.count == flat.count && f.air.shaft.area == flat.shaft.area);
        CHECK(w.draft(f.air).gapFlow == w.draft(flat).gapFlow);
        for (double x : {-.5, 0., .5})
            CHECK(f.air.obstacles->distance({x, 1, 3.62}, {0, -1, 0}, 2) ==
                  flat.obstacles->distance({x, 1, 3.62}, {0, -1, 0}, 2));
        for (double y : {1.42, 1.64, 1.86, 2.08})
            CHECK(f.air.obstacles->distance({2, y, -1}, {0, 0, 1}, 2) ==
                  flat.obstacles->distance({2, y, -1}, {0, 0, 1}, 2));
    };
    h.move(0, 1);
    h.move(2, 1);
    refreshConstruction(f, style, w);
    CHECK(original->distance({0, 1, 3.62}, {0, -1, 0}, 2).value() == .75);
    compare();
    for (int i = 0; i < 4; ++i) {
        w.workshop.move(i, 8 + i, {0, 1, -2});
        refreshConstruction(f, style, w);
        compare();
    }
    w.workshop.section({0, 1, -2});
    refreshConstruction(f, style, w);
    compare();
    CHECK(h.receiver() == 2 && h.top(1) == 3);
    auto hit = f.geometry.first({0, 1, 3.62}, {0, -1, 0}, 2);
    CHECK(hit.closestKnown && hit.closestKnown->id == Hearth::first + 3);
    CHECK(w.draft(f.air).fire.watts == World::fullWatts - Hearth::power);
    auto energy = [&] {
        double total = 0;
        for (int i = 0; i < 4; ++i) {
            CHECK(h.piece(i).body.budget().balanced());
            total += h.piece(i).inventory().energy;
        }
        return total;
    };
    double expected = energy();
    for (int i = 0; i < 1800; ++i) {
        double input = World::fullWatts * w.firePower() - w.draft(f.air).fire.watts;
        w.tick(f.air);
        CHECK(std::abs(w.contact.supplied - input * World::step) < 1e-9);
        expected += w.contact.supplied - w.contact.exported;
    }
    CHECK(std::abs(expected - energy()) < 1e-6 && h.temperature(3) > 13 && h.temperature(2) > 35);
    auto hot = h;
    auto old = h.piece(3).inventory();
    h.move(1, 2);
    CHECK(h.piece(3).inventory().energy == old.energy && h.piece(3).inventory().mass == old.mass);
    CHECK(hot.top(1) == 3 && h.top(2) == 3 && h.piece(3).body.field().domain == Hearth::first + 3);
    auto saved = h.encode();
    auto restored = Hearth::decode(saved);
    restored.secondary = false;
    restored.radiant = false;
    LayeredAir bath{{69, 12, 0}, {6, 12, 0}, 12};
    double highJ;
    CHECK(restored.encode() == saved);
    for (int i = 0; i < 120; ++i) {
        // Stones A and B still touch and can be at different temperatures.
        CHECK(h.step(1, World::step, bath, 3, highJ).links == 1);
        CHECK(h.plateReading(bath, 3, false, 1).contactWatts == 0);
        restored.step(1, World::step, bath, 3, highJ);
    }
    CHECK(h.temperature(3) < hot.temperature(3) && h.encode() == restored.encode());
    h.move(2, 1);
    CHECK(h.step(0, World::step, bath, 3, highJ).links == 2 &&
          h.plateReading(bath, 3, false, 0).contactWatts > 0);
    auto invalid = [](auto fn) {
        try {
            fn();
        } catch (const std::exception &) {
            return;
        }
        throw std::runtime_error("bad hearth accepted");
    };
    invalid([&] { h.move(2, 1); });
    saved.pop_back();
    invalid([&] { Hearth::decode(saved); });
    auto stable = h.encode();
    invalid([&] { w.tick(f.air, -1); });
    CHECK(h.encode() == stable);
    // Fail the atmosphere transaction after both thermal proposals exist.
    std::array duplicate{Shelter{w, f.air, {}}, Shelter{w, f.air, {}}};
    double before = w.airState.heated;
    invalid([&] { tickShelters(duplicate); });
    CHECK(h.encode() == stable && w.airState.heated == before);
    w.airState.room.low.oxygenFraction = .1625;
    double power = World::fullWatts * w.firePower();
    CHECK(power > 0 && power < World::fullWatts);
    w.tick(f.air);
    CHECK(std::abs(w.airState.heated - before + w.contact.supplied - power * World::step) < 1e-8);
}
void cabinHeat(Style style) {
    World w;
    w.stove.emplace();
    w.stove->move(0, 1);
    w.stove->move(2, 1);
    w.apply(Action::fire);
    Vec eye{2, 1.57, -7.4};
    auto f = build(style, w);
    auto balance = [](const World &v) {
        auto &a = v.airState;
        double sum = a.room.energy(v.shell) + a.lost + v.fuelJ() + v.rack * v.chargeJ;
        for (int i = 0; i < 4; ++i)
            sum += v.stove->piece(i).inventory().energy;
        return sum;
    };
    // Exact quarter of a full step. No fuel, light or new smoke next tick.
    World shortFire = w;
    shortFire.starterJ = .25 * w.fullWatts * w.step;
    auto start = balance(shortFire);
    CHECK(shortFire.firePower() == .25);
    shortFire.tick(f.air);
    auto &a = shortFire.airState;
    CHECK(!shortFire.burning && shortFire.fuelJ() == 0 && shortFire.firePower() == 0);
    CHECK(std::abs(a.emitted - .25 * w.hearthModel.smokeRate * w.step) < 1e-12);
    CHECK(std::abs(a.oxygenUsed - .25 * w.fuelOxygenRate * w.step) < 1e-12);
    CHECK(std::abs(a.heated + shortFire.contact.supplied - 87.5) < 1e-9);
    double smoke = a.emitted;
    shortFire.tick(f.air);
    CHECK(a.emitted == smoke && std::abs(balance(shortFire) - start) < 1e-6);
    shortFire.apply(Action::fire);
    CHECK(!shortFire.burning);
    for (unsigned i = 1; i < w.charges; ++i)
        CHECK(shortFire.refuel());
    CHECK(!shortFire.refuel() && std::abs(balance(shortFire) - start) < 1e-6);
    // Stones and plate draw energy from a warm room with no fire.
    World warm = w;
    warm.burning = false;
    warm.airState.room.low.degrees = 32;
    start = balance(warm);
    warm.tick(f.air);
    // Two uncovered tops and four sets of side walls, no exposed undersides.
    double area = 2 * .3125 * .3125 + 4 * .3125 * (3 * .0390625 + .015625);
    CHECK(std::abs(warm.airState.exchanged + area * (14 / .146484375) * 20 * w.step) < 1e-9);
    CHECK(warm.stove->temperature(3) > 12 && std::abs(balance(warm) - start) < 1e-6);
    // The uppermost piece can straddle the two air layers.
    World layers = w;
    layers.burning = false;
    layers.stove->move(0, 1);
    layers.stove->move(0, 1);
    layers.airState.room = {{6, 12, 0}, {69, 42, 0}, 12};
    start = balance(layers);
    layers.tick(f.air);
    CHECK(layers.stove->temperature(2) == 12 && layers.stove->temperature(0) > 12);
    CHECK(std::abs(balance(layers) - start) < 1e-6);
    auto stable = w.saveCabin();
    std::array bad{Shelter{w, f.air, {}}, Shelter{w, f.air, {}}};
    try {
        tickShelters(bad);
        CHECK(false);
    } catch (const std::invalid_argument &) {
    }
    CHECK(stable == w.saveCabin());
    start = balance(w);
    w.airState.room.low.oxygenFraction = .15;
    w.tick(f.air);
    CHECK(w.fuelJ() > w.chargeJ - w.fullWatts * w.step && w.fuelJ() < w.chargeJ);
    w.apply(Action::window);
    w.apply(Action::door);
    w.workshop.move(2, 6, eye);
    w.refuel();
    f = build(style, w);
    for (int i = 0; i < 1100; ++i)
        w.tick(f.air);
    CHECK(w.firePower() == 1 && !w.airState.plumes.clouds.empty());
    auto saved = w.saveCabin();
    auto resumed = World::loadCabin(saved, eye, style);
    CHECK(w.plateRate > 0 && resumed.plateRate == w.plateRate &&
          resumed.contact.conducted == w.contact.conducted);
    CHECK(resumed.saveCabin() == saved);
    saved.back() ^= 1;
    try {
        World::loadCabin(saved, eye, style);
        CHECK(false);
    } catch (const std::invalid_argument &) {
    }
    AtmosphereWork counters;
    for (int i = 0; i < 400; ++i) {
        resumed.tick(f.air, w.step, &counters);
        w.tick(f.air);
    }
    CHECK(resumed.saveCabin() == w.saveCabin());
    CHECK(w.airState.ventilated > 0 && std::abs(balance(w) - start) < 1e-5);
    // An otherwise identical open window increases outward sensible heat.
    World closed = warm, open = warm;
    closed.airState.room.high.degrees = open.airState.room.high.degrees = 32;
    open.apply(Action::window);
    closed.tick(build(style, closed).air);
    open.tick(build(style, open).air);
    CHECK(open.airState.ventilated > closed.airState.ventilated);
    for (int i = 0; i < 8000 && w.burning; ++i)
        w.tick(f.air);
    CHECK(!w.burning && w.fuelJ() == 0 && w.stove->temperature(2) > 50);
    auto heat = w.airState.heated, prior = w.airState.exchanged;
    w.tick(f.air);
    CHECK(w.airState.heated == heat && w.airState.exchanged > prior && w.contact.exported > 0);
    CHECK(std::abs(balance(w) - start) < 1e-5);
    std::cout << "Exhaustion " << w.airState.seconds << " s, stone " << w.stove->temperature(2)
              << " C, copper " << w.stove->temperature(3) << " C, return " << w.contact.exported / w.step
              << " W, residual " << balance(w) - start << " J\n";
}
void sandwich() {
    Hearth bare;
    bare.secondary = false;
    bare.radiant = false;
    bare.move(0, 1);
    LayeredAir bath{{69, 12, 0}, {6, 12, 0}, 12};
    double high;
    for (int i = 0; i < 3600; ++i)
        bare.step(1, World::step, bath, 3, high, true);
    bare.move(2, 1);
    for (int i = 0; i < 600; ++i)
        bare.step(1, World::step, bath, 3, high, true);
    Hearth covered = bare;
    covered.move(0, 1);
    double start = bare.temperature(3);
    for (int i = 0; i < 600; ++i) {
        bare.step(1, World::step, bath, 3, high, true);
        covered.step(1, World::step, bath, 3, high, true);
        CHECK(covered.temperature(3) < bare.temperature(3));
    }
    std::cout << "Copper at " << start << " C, 10 seconds later exposed " << bare.temperature(3)
              << " C, covered " << covered.temperature(3) << " C\n";
}
void timberTest(Style style) {
    using P = Timber::Place;
    World w;
    w.stove.emplace();
    Vec eye{2, 1.57, -7.4};
    auto restart = [&]() {
        auto saved = w.saveCabin();
        w = World::loadCabin(saved, eye, style);
        CHECK(saved == w.saveCabin());
    };
    // A HOT2 slot ends the starter inventory immediately before the water counters.
    auto old = w.saveCabin();
    size_t pos = 8;
    for (int i = 0; i < 2; i++) {
        records::Reader r{records::View(old).subspan(pos)};
        pos += 4 + r.get();
    }
    pos += 12 * 4 + 8;
    old[3] = 6;
    old.erase(old.begin() + pos + 28, old.begin() + pos + 36);
    auto seal = [](save::Bytes &b) {
        auto sum = records::checksum(records::View(b).subspan(8));
        for (int i = 0; i < 4; i++)
            b[4 + i] = std::uint8_t(sum >> (8 * i));
    };
    seal(old);
    auto legacy = w;
    CHECK(World::loadCabin(old, eye, style).saveCabin() == legacy.saveCabin());
    old[3] = 5;
    old.erase(old.begin() + pos + 16, old.begin() + pos + 28);
    seal(old);
    legacy.stove->secondary = false;
    CHECK(World::loadCabin(old, eye, style).saveCabin() == legacy.saveCabin());
    old[3] = 4;
    old.erase(old.begin() + pos + 12, old.begin() + pos + 16);
    seal(old);
    legacy.stove->radiant = false;
    CHECK(World::loadCabin(old, eye, style).saveCabin() == legacy.saveCabin());
    old[3] = 3;
    old.erase(old.begin() + pos + 8, old.begin() + pos + 12);
    seal(old);
    w.stove->secondary = false;
    w.stove->radiant = false; // Retain the pad-only timber energy baseline.
    legacy.fixedCooling = true;
    CHECK(World::loadCabin(old, eye, style).saveCabin() == legacy.saveCabin());
    old[3] = 2;
    old.erase(old.begin() + pos, old.begin() + pos + 8);
    seal(old);
    CHECK(World::loadCabin(old, eye, style).saveCabin() == legacy.saveCabin());
    auto &wood = w.wood;
    auto view = build(style, w);
    auto compare = [&] {
        refreshConstruction(view, style, w);
        auto fresh = build(style, w);
        CHECK(view.geometry.items == fresh.geometry.items && view.blockers == fresh.blockers);
        auto flat = measure(fresh.geometry);
        for (Vec ray : {Vec{-2., 2, -3.3}, Vec{-1.42, 2, -3.36}, Vec{-1.64, 2, -3.34}, Vec{-.04, 1, 3.98}})
            CHECK(view.air.obstacles->distance(ray, {0, -1, 0}, 2) ==
                  flat.obstacles->distance(ray, {0, -1, 0}, 2));
    };
    auto balance = [&]() {
        double mass = (wood.remaining() + int(wood.onBlock())) * 1.5;
        double heat = mass * 1500 * 12, chemical = mass * 16800000;
        for (int i = 0; i < 12; i++) {
            auto p = wood.piece(i);
            mass += p.kg();
            heat += p.thermalJ();
            chemical += p.chemicalJ;
        }
        double products = wood.ashKg() + wood.exhaustKg();
        CHECK(std::abs(mass + products - 4.5) < 1e-11);
        CHECK(std::abs(heat + products * 1500 * 12 - 81000) < 1e-6);
        CHECK(std::abs(chemical + products * 16800000 - 75600000) < 1e-6);
    };
    balance();
    CHECK(!wood.split() && !wood.take(0) && !wood.load() && wood.saw());
    compare();
    restart();
    auto saved = w.saveCabin();
    try {
        wood.split({.domains = 3});
        CHECK(false);
    } catch (const std::invalid_argument &) {
    }
    CHECK(w.saveCabin() == saved && wood.onBlock());
    CHECK(wood.split() && wood.number(P::bench) == 4 && !wood.saw());
    compare();
    CHECK(wood.take(2) && !wood.take(1) && !wood.take(2));
    CHECK(wood.putBack() && wood.take(1));
    compare();
    restart();
    CHECK(wood.find(P::hand) == 1);
    auto bad = w.saveCabin();
    bad[pos + 8] = unsigned(P::hand);
    seal(bad);
    try {
        World::loadCabin(bad, eye, style);
        CHECK(false);
    } catch (const std::invalid_argument &) {
    }
    CHECK(wood.load() && !wood.load() && w.fuelJ() == w.chargeJ + 6300000);
    compare();
    balance();
    // Full burn with no starters. Compare the independent 375 g dry mass
    // prediction against energy received by the two layers and the solids.
    World only = w;
    only.starterJ = 0;
    only.stove->move(0, 1);
    only.apply(Action::window);
    only.apply(Action::door);
    only.apply(Action::fire);
    auto trial = build(style, only);
    double pad = 0;
    for (int i = 0; i < 24000 && only.burning; ++i) {
        only.tick(trial.air);
        pad += only.contact.supplied;
    }
    CHECK(!only.burning && !only.fuelJ() && only.wood.number(P::spent) == 1);
    CHECK(only.airState.seconds >= 300 - 1e-6 && std::abs(only.wood.ashKg() - .00375) < 1e-10);
    CHECK(std::abs(only.airState.heated + pad - 6300000) < 1e-5);
    std::cout << "Split log " << only.airState.seconds << " s, pad " << pad << " J, room "
              << only.airState.heated << " J, ash " << only.wood.ashKg() << " kg\n";
    auto f = build(style, w);
    w.apply(Action::fire);
    for (int i = 0; i < 60; i++)
        w.tick(f.air);
    CHECK(w.starterJ == w.chargeJ && std::abs(wood.loadedJ() - 6279000) < 1e-6);
    CHECK(std::abs(wood.consumedKg() - .00125) < 1e-12);
    balance();
    auto copy = w;
    restart();
    for (int i = 0; i < 120; i++) {
        w.tick(f.air);
        copy.tick(f.air);
    }
    CHECK(w.saveCabin() == copy.saveCabin());
    auto before = w.saveCabin();
    std::array duplicate{Shelter{w, f.air, {}}, Shelter{w, f.air, {}}};
    try {
        tickShelters(duplicate);
        CHECK(false);
    } catch (const std::invalid_argument &) {
    }
    CHECK(before == w.saveCabin());
    // Finish the current piece halfway through a tick and draw the balance from starters.
    wood.burnTo(175);
    w.tick(f.air);
    CHECK(wood.number(P::spent) == 1 && w.starterJ == w.chargeJ - 175);
    for (int i = 0; i < 3; i++) {
        if (i)
            CHECK(wood.saw() && wood.split());
        while (wood.number(P::bench))
            CHECK(wood.take(wood.find(P::bench)) && wood.load());
        balance();
    }
    CHECK(!wood.saw() && !wood.take(-1) && wood.remaining() == 0 && wood.loadedJ() == 69300000);
    w.starterJ = 0;
    w.burning = false;
    view = build(style, w);
    compare();
    restart();
    w.apply(Action::fire);
    wood.burnTo(87.5);
    double prior = w.airState.heated;
    w.tick(f.air);
    CHECK(!w.burning && !w.fuelJ() && std::abs(w.airState.heated - prior - 87.5) < 1e-6);
    CHECK(wood.number(P::spent) == 12 && std::abs(wood.ashKg() - .045) < 1e-12);
    compare();
    balance();
    restart();
    CHECK(!wood.saw());
}
void plateTrial(Style style) {
    // Actual geometry and a moving air interface, with an insulating ledge.
    Hearth stack;
    LayeredAir air{{69, 12, 0}, {6, 32, 0}, 12};
    stack.move(0, 1);
    stack.move(2, 1);
    const auto &s = stack.surface(3);
    CHECK(s.total == .21484375 && s.exposed == .1171875);
    auto q = stack.exchange(3, air, .296875, false);
    // Level bisects copper. Top plus half of four edges touch warm air.
    CHECK(std::abs(q.upperWatts + 20 * (.09765625 + .009765625) * 14 / .146484375) < 1e-10);
    auto held = stack;
    stack.move(0, 1);
    CHECK(stack.surface(3).exposed == .01953125 && held.surface(3).exposed == .1171875);
    CHECK(std::abs(stack.exchange(3, air, .296875, false).upperWatts + 20 * .009765625 * 14 / .146484375) <
          1e-10);
    stack.move(1, 0);
    CHECK(stack.surface(3).exposed == held.surface(3).exposed);
    auto tick = [&](World &w, int steps) {
        auto f = build(style, w);
        for (int i = 0; i < steps; i++)
            w.tick(f.air);
    };
    auto read = [](const World &w) {
        return w.stove->plateReading(w.airState.room, w.boundary(), w.fixedCooling, w.firePower());
    };
    auto checkRate = [&](World w) {
        auto before = read(w);
        tick(w, 1);
        CHECK(std::abs(w.plateRate - before.rate) < 1e-10);
        CHECK(std::abs(w.contact.exported / World::step - before.allToAir) < 1e-9);
        CHECK(std::abs(w.contact.conducted / World::step - before.throughput) < 1e-9);
    };
    // Nathan's initial sandwich in slot 3. Let the remaining stone reach 60 C.
    World original;
    original.stove.emplace();
    original.stove->secondary = false;
    original.stove->radiant = false;
    original.refuel();
    auto &h = *original.stove;
    h.move(2, 1);
    original.apply(Action::fire);
    tick(original, 60);
    h.move(0, 2);
    tick(original, 60);
    h.move(1, 2);
    tick(original, 60);
    h.move(0, 2);
    tick(original, 60);
    h.move(0, 1);
    auto frame = build(style, original);
    for (int i = 0; i < 6000 && h.temperature(0) < 60; i++)
        original.tick(frame.air);
    CHECK(h.temperature(0) >= 60 && original.burning);
    original.apply(Action::fire);
    tick(original, 60);
    h.move(2, 0);
    tick(original, 60);
    h.move(2, 1);
    tick(original, 300);
    auto open = read(original);
    checkRate(original);
    h.move(2, 1);
    auto closed = read(original);
    checkRate(original);
    CHECK(open.rate > closed.rate && closed.rate > 0);
    std::cout << "Cold cap rates " << open.rate << " -> " << closed.rate << " C/s, air " << open.airWatts
              << " -> " << closed.airWatts << " W\n";

    // A cooler cap on warm copper can save more air loss than it draws.
    World w;
    w.stove.emplace();
    w.stove->secondary = false;
    w.stove->radiant = false;
    w.refuel();
    w.apply(Action::window);
    w.apply(Action::door);
    w.apply(Action::fire);
    auto &plate = *w.stove;
    plate.move(0, 1);
    tick(w, 3600);
    plate.move(1, 2);
    plate.move(0, 1);
    tick(w, 480);
    w.apply(Action::fire);
    plate.move(1, 0);
    plate.move(2, 1);
    plate.move(2, 1);
    tick(w, 2400);
    CHECK(plate.temperature(1) < plate.temperature(3) && plate.temperature(3) < plate.temperature(2));
    auto uncovered = read(w);
    checkRate(w);
    auto baseline = w;
    baseline.fixedCooling = true;
    auto fixed = read(baseline);
    baseline.stove->move(0, 1);
    CHECK(read(baseline).rate < fixed.rate);
    checkRate(baseline);
    auto saved = baseline.saveCabin();
    auto restored = World::loadCabin(saved, {2, 1.57, -7.4}, style);
    CHECK(restored.fixedCooling && restored.saveCabin() == saved);
    auto bare = w;
    plate.move(0, 1);
    auto covered = read(w);
    checkRate(w);
    CHECK(covered.rate > uncovered.rate && covered.airWatts < uncovered.airWatts &&
          covered.contactWatts < uncovered.contactWatts && read(baseline).airWatts == fixed.airWatts);
    std::cout << "Warm cap " << plate.temperature(1) << " C on copper " << plate.temperature(3)
              << " C, rates " << uncovered.rate << " -> " << covered.rate << " C/s, saved "
              << uncovered.airWatts - covered.airWatts << " W, drawn "
              << uncovered.contactWatts - covered.contactWatts << " W, fixed " << fixed.rate << " -> "
              << read(baseline).rate << " C/s\n";
    tick(bare, 600);
    tick(w, 600);
    CHECK(plate.temperature(3) > bare.stove->temperature(3));
    std::cout << "After 10 s bare " << bare.stove->temperature(3) << " C, covered " << plate.temperature(3)
              << " C\n";
}
void radiantTrial(Style style) {
    World open;
    open.stove.emplace();
    open.stove->secondary = false; // Direct-only baseline.
    open.apply(Action::fire);
    auto &plate = *open.stove;
    double full = plate.radiantWatts(3);
    CHECK(full > 0 && plate.receiver() < 0);
    World covered = open, control = open;
    control.stove->radiant = false;
    auto &h = *covered.stove;
    h.move(0, 3);
    CHECK(h.top(3) == 2 && h.bounds(2).lo.y > h.bounds(3).hi.y);
    CHECK(h.surface(3).exposed == plate.surface(3).exposed && h.radiantWatts(3) == 0);
    CHECK(h.radiantWatts(2) > full && plate.radiantWatts(3) == full);
    // No contact on the receiver. Start all air and solids isothermal.
    for (auto *w : {&open, &covered, &control}) {
        auto &s = *w->stove;
        auto q = s.plateReading(w->airState.room, w->boundary(), false, w->firePower());
        CHECK(!q.contactWatts && !q.airWatts && q.radiantWatts == (w == &open ? full : 0));
        auto f = build(style, *w);
        w->tick(f.air);
        CHECK(std::abs(w->plateRate - q.rate) < 1e-10);
        CHECK(std::abs(w->contact.supplied - s.solidWatts() * w->step) < 1e-10);
        CHECK(std::abs(w->airState.heated + w->contact.supplied - w->fullWatts * w->step) < 1e-10);
        for (int i = 1; i < 600; ++i)
            w->tick(f.air);
    }
    CHECK(plate.temperature(3) > h.temperature(3) && h.temperature(2) > h.temperature(3));
    std::cout << "Radiant copper " << full << " W, shield " << h.radiantWatts(2) << " W, 10 s copper open "
              << plate.temperature(3) << " C, shaded " << h.temperature(3) << " C, off "
              << control.stove->temperature(3) << " C, shield " << h.temperature(2) << " C\n";
    auto saved = covered.saveCabin();
    auto copy = World::loadCabin(saved, {0, 1, -2}, style);
    CHECK(copy.saveCabin() == saved && copy.stove->radiantWatts(3) == 0 && copy.stove->radiant);
    auto f = build(style, covered);
    copy.tick(f.air);
    covered.tick(f.air);
    CHECK(covered.saveCabin() == copy.saveCabin());
    // Warm the same shield on the pad, then move it across the gap.
    h.move(3, 1);
    CHECK(h.radiantWatts(3) == full);
    f = build(style, covered);
    for (int i = 0; i < 1200; ++i)
        covered.tick(f.air);
    double energy = h.piece(2).inventory().energy;
    h.move(1, 3);
    CHECK(h.piece(2).inventory().energy == energy && !h.radiantWatts(3));
    covered.starterJ = .25 * covered.step * covered.fullWatts;
    f = build(style, covered);
    covered.tick(f.air);
    CHECK(!covered.burning &&
          std::abs(covered.contact.supplied - h.solidWatts() * covered.step * .25) < 1e-8);
    CHECK(h.exchange(2, covered.airState.room, covered.boundary(), false).airWatts > 0);
    double warm = h.temperature(2);
    covered.tick(f.air);
    CHECK(!covered.contact.supplied && h.temperature(2) < warm && covered.contact.exported > 0);
    // The same plate can be the shield. All stacks can use the raised support.
    h.move(3, 0);
    h.move(2, 3);
    CHECK(h.radiantWatts(3) > full);
    for (int i = 0; i < 3; ++i)
        h.move(0, 3);
    CHECK(Hearth::decode(h.encode()).encode() == h.encode());
}
void afterheat(Style style) {
    World hot;
    hot.stove.emplace();
    hot.refuel();
    hot.apply(Action::door);
    hot.apply(Action::window);
    auto &h = *hot.stove;
    h.move(0, 1);
    hot.apply(Action::fire);
    auto f = build(style, hot);
    for (int i = 0; i < 6600; ++i)
        hot.tick(f.air);
    CHECK(hot.burning && h.temperature(2) > 90 && length(h.emission(2)) == 0);
    hot.apply(Action::fire);
    h.move(1, 3);
    f = build(style, hot);
    auto read = [](const World &w) {
        return w.stove->plateReading(w.airState.room, w.boundary(), false, w.firePower());
    };
    auto warm = read(hot);
    auto off = hot;
    off.stove->secondary = false;
    auto cool = read(off);
    CHECK(!warm.contactWatts && !warm.radiantWatts && warm.secondaryWatts > 0);
    CHECK(warm.airWatts == cool.airWatts && !cool.secondaryWatts && warm.rate > 0 && cool.rate < 0);
    CHECK(std::abs((warm.rate - cool.rate) * h.piece(3).inventory().capacity - warm.secondaryWatts) < 1e-10);
    // Contact with a second stone cuts off the direct path from the hot one.
    World masked = hot;
    masked.stove->move(3, 1);
    masked.stove->move(0, 3);
    masked.stove->move(1, 3);
    CHECK(read(masked).secondaryWatts < warm.secondaryWatts * .1);
    auto saved = hot.saveCabin();
    std::array duplicate{Shelter{hot, f.air, {}}, Shelter{hot, f.air, {}}};
    try {
        tickShelters(duplicate);
        CHECK(false);
    } catch (const std::invalid_argument &) {
    }
    CHECK(hot.saveCabin() == saved);
    auto restored = World::loadCabin(saved, {0, 1, -2}, style);
    auto paused = World::loadCabin(off.saveCabin(), {0, 1, -2}, style);
    CHECK(!paused.stove->secondary && restored.stove->secondary &&
          read(restored).secondaryWatts == warm.secondaryWatts);
    auto energy = [](const World &w) {
        double joules = w.airState.room.energy(w.shell) + w.airState.lost;
        for (int i = 0; i < 4; ++i)
            joules += w.stove->piece(i).inventory().energy;
        return joules;
    };
    double initial = energy(hot);
    auto &cached = h.surface(3);
    for (int i = 0; i < 600; ++i) {
        hot.tick(f.air);
        restored.tick(f.air);
        off.tick(f.air);
        if (!i) {
            CHECK(std::abs(hot.plateRate - warm.rate) < 1e-10 && std::abs(off.plateRate - cool.rate) < 1e-10);
            CHECK(std::abs(hot.contact.radiated - hot.step * warm.pairThroughput) < 1e-10);
        }
        CHECK(!hot.contact.supplied && hot.contact.radiated > 0 && !off.contact.radiated);
    }
    CHECK(&cached == &h.surface(3) && h.temperature(3) > off.stove->temperature(3));
    CHECK(hot.saveCabin() == restored.saveCabin() && std::abs(energy(hot) - initial) < 1e-5);
    double old = read(hot).secondaryWatts;
    std::cout << "Afterheat W " << warm.secondaryWatts << " rates " << warm.rate << " / " << cool.rate
              << " 10 s C " << h.temperature(3) << " / " << off.stove->temperature(3) << " residual "
              << energy(hot) - initial << " J\n";
    h.move(3, 0);
    CHECK(read(hot).secondaryWatts < old * .1);
    h.move(0, 3);
    CHECK(read(hot).secondaryWatts == old);
}
void forgeTrial(Style style) {
    World w;
    w.stove.emplace(true);
    auto &h = *w.stove;
    auto total = [&] {
        double joules = w.airState.room.energy(w.shell) + w.airState.lost + w.fuelJ() + w.rack * w.chargeJ;
        for (int i = 0; i < 4; ++i)
            joules += h.piece(i).inventory().energy;
        return joules;
    };
    double initial = total(), mass = h.piece(3).inventory().mass;
    CHECK(!h.state(3).liquid && length(h.emission(2)) == 0);
    for (int i = 0; i < 3; ++i)
        CHECK(w.refuel());
    w.apply(Action::door);
    w.apply(Action::window);
    w.apply(Action::fire);
    auto f = build(style, w);
    for (int i = 0; i < 12600; ++i)
        w.tick(f.air);
    auto glow = h.emission(2);
    CHECK(w.burning && glow.x > 1 && !h.state(3).liquid);
    CHECK(glow.y > .1 && glow.y < .3 * glow.x && glow.z < .15 * glow.y);
    double hot = h.temperature(2);
    auto inventory = h.piece(2).inventory();
    w.apply(Action::fire);
    h.move(1, 3);
    CHECK(!w.burning && h.emission(2) == glow && h.piece(2).inventory().energy == inventory.energy);
    h.move(3, 1);
    h.move(2, 1);
    f = build(style, w);
    auto fuel = w.fuelJ();
    for (int i = 0; i < 1200; ++i)
        w.tick(f.air);
    auto partial = h.state(3);
    CHECK(partial.liquid > .2 && partial.liquid < .8 && partial.degrees == 56);
    CHECK(h.temperature(2) < hot && !w.contact.supplied && w.fuelJ() == fuel);
    auto saved = w.saveCabin();
    std::array duplicate{Shelter{w, f.air, {}}, Shelter{w, f.air, {}}};
    try {
        tickShelters(duplicate);
        CHECK(false);
    } catch (const std::invalid_argument &) {
    }
    CHECK(w.saveCabin() == saved);
    auto restored = World::loadCabin(saved, {0, 1, -2}, style);
    CHECK(restored.stove->forge() && restored.stove->state(3).liquid == partial.liquid &&
          restored.stove->emission(2) == h.emission(2) && restored.saveCabin() == saved);
    double start = h.piece(3).inventory().energy;
    w.tick(f.air);
    restored.tick(f.air);
    CHECK(h.temperature(3) == 56 && w.plateRate == 0 && h.state(3).liquid > partial.liquid);
    CHECK(std::abs(h.piece(3).inventory().energy - start -
                   mass * 180000 * (h.state(3).liquid - partial.liquid)) < 1e-8);
    int ticks = 1201;
    while (ticks < 3600 && h.state(3).liquid < 1) {
        w.tick(f.air);
        restored.tick(f.air);
        ++ticks;
    }
    CHECK(h.state(3).liquid == 1 && w.saveCabin() == restored.saveCabin());
    h.move(1, 2);
    f = build(style, w);
    int cooling = 0;
    bool freezing = false;
    for (; cooling < 36000 && h.state(3).liquid > 0; ++cooling) {
        w.tick(f.air);
        if (h.state(3).liquid > 0 && h.state(3).liquid < .5) {
            CHECK(h.temperature(3) == 56);
            freezing = true;
        }
    }
    CHECK(freezing && h.state(3).liquid == 0 && h.piece(3).inventory().mass == mass);
    CHECK(h.emission(2).x < glow.x && !w.burning && w.fuelJ() == fuel && std::abs(total() - initial) < 1e-4);
    std::cout << "Forge iron " << hot << " C wax " << mass << " kg 20s " << partial.liquid << " melt "
              << ticks * w.step << " s refreeze " << cooling * w.step << " s iron " << h.temperature(2)
              << " C residual " << total() - initial << " J\n";
}
void calibratedFire(Style style) {
    // Replay the player's closed-cabin arrangement with the tray on the rack.
    for (bool accelerated : {false, true}) {
        World w;
        w.stove.emplace(true);
        w.legacyOxygen = accelerated;
        w.stove->move(2, 3);
        w.stove->move(0, 2);
        w.stove->move(0, 2);
        auto air = build(style, w).air;
        for (int i = 0; i < 7; ++i)
            CHECK(w.refuel());
        w.apply(Action::fire);
        double oxygen = w.airState.room.oxygen(), fuel = w.fuelJ();
        for (int i = 0; i < 14400; ++i)
            w.tick(air);
        auto &a = w.airState;
        std::cout << "Calibration accelerated " << accelerated << " after 240s: O2 "
                  << a.room.low.oxygenFraction << " power " << w.firePower() << " draft "
                  << w.draft(air).intake << " oxygen used " << a.oxygenUsed << " iron "
                  << w.stove->temperature(2) << " wax " << w.stove->temperature(3) << std::endl;
        CHECK(std::abs(oxygen + a.oxygenIn - a.oxygenOut - a.oxygenUsed - a.room.oxygen()) < 1e-8);
        if (accelerated) {
            CHECK(w.firePower() < .5);
        } else {
            CHECK(w.firePower() == 1 && w.draft(air).intake > 0 && w.draft(air).shaft < 0);
            CHECK(std::abs(fuel - w.fuelJ() - 5040000) < 1e-5);
            CHECK(std::abs(a.oxygenUsed / 4 - .07357) < .0001);
        }
    }
}
double moistureEnergy(const World &w) {
    auto &m = w.moisture;
    return m.vapourJ + m.surfaceJ + m.netOutJ + w.vessels.accountedJ();
}
void rangeTrial(Style style) {
    World w;
    w.stove.emplace(false, true);
    w.apply(Action::fire);
    CHECK(w.refuel() && w.refuel());
    auto &h = *w.stove;
    auto balance = [&] {
        double total = w.airState.room.energy(w.shell) + w.airState.lost + w.fuelJ() + moistureEnergy(w);
        for (int i = 0; i < 4; ++i)
            total += h.piece(i).inventory().energy;
        return total;
    };
    double initial = balance(), fuel = w.fuelJ(), oxygen = w.airState.room.oxygen();
    Openings air;
    double last = -1;
    for (int step = 0; step <= 8; ++step) {
        w.shutter = step;
        air = build(style, w).air;
        auto draft = w.draft(air);
        std::cout << "Range " << step << " area " << air.fireboxArea << " flow " << -draft.shaft
                  << " power " << draft.fire.intensity << std::endl;
        CHECK(std::abs(air.fireboxArea - step / 1024.) < 1e-9);
        CHECK(-draft.shaft > last);
        last = -draft.shaft;
        if (step == 0) {
            w.tick(air);
            CHECK(w.fuelJ() == fuel && !w.airState.oxygenUsed);
        }
        if (step == 2) {
            CHECK(draft.fire.intensity > 0 && draft.fire.intensity < 1);
            auto blocked = air;
            blocked.intake.area = 0;
            CHECK(w.firePower(blocked) < 1e-7);
            blocked = air;
            blocked.shaft.area = 0;
            CHECK(w.firePower(blocked) == 0);
        }
    }
    CHECK(w.firePower(air) == 1);
    auto calm = w;
    calm.windy = false;
    CHECK(calm.draft(air).shaft > w.draft(air).shaft && calm.firePower(air) == 1);
    for (int i = 0; i < 7200; ++i)
        w.tick(air);
    CHECK(h.temperature(1) > h.temperature(3) && h.wallWatts(w.airState.room.wall) > 0);
    double hot = h.temperature(1), cold = h.temperature(3);
    w.apply(Action::fire);
    h.move(2, 1);
    CHECK(h.temperature(3) == cold);
    for (int i = 0; i < 600; ++i)
        w.tick(air);
    CHECK(h.temperature(3) > cold && h.temperature(1) < hot);
    double pan = h.temperature(3);
    h.move(1, 0);
    CHECK(h.temperature(3) == pan);
    w.shutter = 2;
    w.apply(Action::fire);
    air = build(style, w).air;
    auto bytes = w.saveCabin();
    auto restored = World::loadCabin(bytes, {0, 1.5, -2}, style);
    CHECK(restored.saveCabin() == bytes && restored.range() && restored.shutter == 2);
    auto other = build(style, restored).air;
    for (int i = 0; i < 600; ++i) {
        w.tick(air);
        restored.tick(other);
    }
    CHECK(restored.saveCabin() == w.saveCabin());
    auto &a = w.airState;
    std::cout << "Range plate " << hot << " pan " << cold << " to " << pan
              << " balance J " << balance() - initial << std::endl;
    CHECK(std::abs(balance() - initial) < 1e-4);
    CHECK(std::abs(oxygen + a.oxygenIn - a.oxygenOut - a.oxygenUsed - a.room.oxygen()) < 1e-8);
    CHECK(std::abs(a.oxygenUsed * w.oxygenDensity * w.joulesPerKgO2 - (fuel - w.fuelJ())) < 1e-4);
}
void hydraulicTrial(Style style) {
    World w;
    w.stove.emplace(false, true);
    auto &kit = w.vessels;
    CHECK(kit.move(0, WaterKit::tap));
    auto air = build(style,w).air;
    w.tick(air);
    CHECK(!kit.dischargeRate && !kit.cups[0].kg);
    for (unsigned gate = 1; gate <= 4; ++gate) {
        kit.valve = gate;
        air = build(style,w).air;
        CHECK(air.tap.area == gate / 65536. && air.streamStop < .64);
    }
    auto initial = w.moisture.vapourKg;
    auto energy = [&] {
        double total = w.airState.room.energy(w.shell) + w.airState.lost + moistureEnergy(w) + w.fuelJ();
        for (int i=0; i<4; ++i)
            total += w.stove->piece(i).inventory().energy;
        return total;
    };
    double initialJ = energy();
    auto check = [&] {
        CHECK(std::abs(kit.accountedKg()+w.moisture.vapourKg+w.moisture.filmKg+
                       w.moisture.netOutKg-initial) < 1e-9);
        CHECK(std::abs(energy()-initialJ) < 1e-4);
    };
    auto interrupted = w;
    auto invalid = air;
    invalid.tap.area = -1;
    auto before = interrupted.saveCabin();
    bool rejected = false;
    try {
        interrupted.tick(invalid);
    } catch (const std::invalid_argument &) { rejected = true; }
    CHECK(rejected && interrupted.saveCabin() == before);
    w.tick(air);
    double rate = kit.dischargeRate;
    CHECK(rate > .098 && rate < .100 && std::abs(kit.cups[0].degrees()-12) < 1e-10);
    Walker ear{{5.35,1.32,2.19}, -1.08, -.18};
    auto splash = listen(ear, {}, 0, nullptr, &kit, &air);
    CHECK(splash.wetImpact && splash.stream > .9);
    WoodlandSound mixer;
    std::vector<StereoFrame> sound(WoodlandSound::sampleRate);
    mixer.fill(sound,splash);
    CHECK(std::any_of(sound.begin(),sound.end(),[](StereoFrame f){return f != StereoFrame{};}));
    for (int i=0; i<720; ++i)
        w.tick(air);
    CHECK(kit.dischargeRate < rate && kit.overflow.kg > .1 && !kit.missed.kg);
    check();
    kit.board = true;
    air = build(style,w).air;
    CHECK(air.streamStop == .828125);
    auto impact = listen(ear, {}, 0, nullptr, &kit, &air);
    CHECK(!impact.wetImpact && impact.impactGain < splash.impactGain);
    auto saved = w.saveCabin();
    auto restored = World::loadCabin(saved,{0,1,-2},style);
    auto other = build(style,restored).air;
    for (int i=0; i<120; ++i) {
        (void)kit.level();
        w.tick(air);
        restored.tick(other);
    }
    CHECK(kit.missed.kg > .1 && restored.saveCabin() == w.saveCabin());
    check();
    kit.board = false;
    CHECK(kit.move(0,WaterKit::yard));
    air = build(style,w).air;
    auto missed = kit.missed.kg;
    for (int i=0; i<4200; ++i)
        w.tick(air);
    CHECK(!kit.dischargeRate && kit.reservoir.kg == .6103515625 && kit.missed.kg > missed + 1);
    CHECK(!listen(ear, {}, 0, nullptr, &kit, &air).stream);
    check();
    double received = kit.refill(0);
    CHECK(received > .9 && !kit.cups[0].kg);
    check();
    w.tick(air);
    CHECK(kit.dischargeRate > 0 && kit.dischargeRate < rate);
    std::cout << "Initial tap g/s " << rate*1000 << " refill kg " << received
              << " residual J " << energy()-initialJ << std::endl;
}
void boilingTrial(Style style) {
    World w;
    auto &h = w.stove.emplace(false, true);
    auto old = h.encode();
    {
        auto pan = h;
        for (unsigned i = 0; i < Hearth::doses; ++i)
            CHECK(pan.pour());
        WaterPool cold;
        cold.pour(.5, 6);
        auto before = cold.joules + pan.water().joules;
        CHECK(pan.pourFrom(cold) == Hearth::panCapacity - 1.);
        CHECK(cold.kg == 1.5 - Hearth::panCapacity && !pan.pourFrom(cold));
        CHECK(std::abs(before - cold.joules - pan.water().joules) < 1e-8);
        CHECK(Hearth::decode(pan.encode()).encode() == pan.encode());
    }
    old.resize(old.size() - 56);
    old[3] = 1;
    auto legacy = Hearth::decode(old);
    CHECK(legacy.idealContact && !legacy.water().kg && !h.idealContact);
    while (w.refuel()) {}
    h.move(2, 1);
    CHECK(h.pour());
    auto air = build(style, w).air;
    auto total = [&] {
        double sum = w.fuelJ() + w.airState.room.energy(w.shell) + w.airState.lost;
        for (int i = 0; i < 4; ++i)
            sum += h.piece(i).inventory().energy;
        return sum + h.water().joules + moistureEnergy(w) +
               h.remaining() * Hearth::doseKg * WaterPool::specificHeat * Hearth::doseC;
    };
    double initial = total();
    const double startingVapour = w.moisture.vapourKg;
    auto saturated = w;
    saturated.moisture = Moisture::initial(75, 20, 1, World::glassCapacity);
    saturated.tick(air);
    CHECK(!saturated.stove->water().exportedKg);
    auto windy = w;
    windy.apply(Action::door);
    windy.apply(Action::window);
    windy.tick(build(style, windy).air);
    w.tick(air);
    CHECK(windy.stove->water().exportedKg > h.water().exportedKg && h.water().exportedKg > 0);
    auto panSound = [&] { return listen(Walker{}, {{}, true}, 0, &h); };
    CHECK(!panSound().sizzle && !panSound().bubbles);
    w.apply(Action::fire);
    auto start = std::chrono::steady_clock::now();
    int boilStep = 0, dryStep = 0;
    double wetRate = 0, dryTemp = 0;
    for (int i = 1; i <= 60 * 370; ++i) {
        w.tick(air);
        CHECK(std::abs(h.water().kg + h.water().exportedKg - .25) < 1e-10);
        CHECK(std::abs(w.moisture.vapourKg + w.moisture.netOutKg + w.moisture.filmKg + h.water().kg -
                       startingVapour - .25 + w.vessels.accountedKg()) < 1e-9);
        if (!boilStep && h.boilingRate())
            boilStep = i;
        CHECK(!panSound().sizzle); // slow warm-up, rolling boil, then dry iron
        if (i == 210 * 60) {
            CHECK(h.boilingRate() > 0 && std::abs(h.water().degrees() - 100) < 1e-8);
            CHECK(panSound().bubbles > 0);
            auto bytes = w.saveCabin();
            auto resumed = World::loadCabin(bytes, {0, 1, -2}, style);
            CHECK(resumed.saveCabin() == bytes);
            auto other = w;
            auto resumedAir = build(style, resumed).air;
            other.apply(Action::fire);
            resumed.apply(Action::fire);
            auto wet = h.water().kg;
            for (int j = 0; j < 300; ++j) {
                other.tick(air);
                resumed.tick(resumedAir);
                (void)listen(Walker{}, resumed.windAt({}, resumed.draft(resumedAir), nullptr), 0,
                             &*resumed.stove);
            }
            CHECK(other.saveCabin() == resumed.saveCabin());
            CHECK(other.stove->water().kg < wet && other.stove->boilingRate() > 0);
            other.stove->move(1, 0);
            CHECK(other.stove->water().kg == resumed.stove->water().kg);
            CHECK(other.stove->pour() && other.stove->water().degrees() < 60);
            CHECK(other.stove->pour() && other.stove->pour() && !other.stove->pour());
        }
        if (i == 300 * 60)
            wetRate = w.plateRate;
        if (!h.water().kg && !dryStep) {
            dryStep = i;
            dryTemp = h.temperature(3);
        }
        if (dryStep && i == dryStep + 600)
            break;
    }
    double dryRate = (h.temperature(3) - dryTemp) / 10;
    double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::cout << "Water boil " << boilStep / 60. << " s dry " << dryStep / 60. << " s rates "
              << wetRate << " -> " << dryRate << " C/s export " << h.water().exportedJ
              << " J budget error " << total() - initial << " J trial " << elapsed << " s" << std::endl;
    CHECK(boilStep && dryStep > 300 * 60 && !h.vapourRate() && dryRate > wetRate * 3);
    CHECK(std::abs(total() - initial) < 1e-4);
    CHECK(w.moisture.vapourKg > startingVapour && w.humidity() < World::dryWeatherRH);
    CHECK(w.moisture.filmKg > .0001);
    auto wet = w.saveCabin();
    auto vented = World::loadCabin(wet, {0, 1, -2}, style);
    CHECK(vented.saveCabin() == wet);
    // HOT7 stored pan emissions but no room moisture. Older emissions stay outside.
    auto historical = wet;
    records::Reader cursor{records::View(historical).subspan(8)};
    for (int block = 0; block < 2; ++block)
        cursor.take(cursor.get());
    cursor.take(12 * 4 + 8);
    (void)Timber::read(cursor);
    cursor.take(3 * 4 + 8 + 2 * 4);
    auto startMoisture = historical.end() - cursor.rest.size();
    auto prior = historical;
    auto tankStart = prior.begin() + (startMoisture-historical.begin()) + 6*8 + 152;
    prior.erase(tankStart, tankStart+32);
    prior[3] = 9;
    auto priorHash = records::checksum(records::View(prior).subspan(8));
    for (int i=0; i<4; ++i)
        prior[4+i] = std::uint8_t(priorHash >> (8*i));
    CHECK(World::loadCabin(prior,{0,1,-2},style).saveCabin() == wet);
    historical.erase(startMoisture, startMoisture + 6 * 8 + 2 * 4 + 18 * 8 + 32);
    historical[3] = 7;
    auto checksum = records::checksum(records::View(historical).subspan(8));
    for (int i = 0; i < 4; ++i)
        historical[4 + i] = std::uint8_t(checksum >> (8 * i));
    auto migrated = World::loadCabin(historical, {0, 1, -2}, style);
    CHECK(migrated.moisture.vapourKg == startingVapour && !migrated.moisture.filmKg);
    CHECK(migrated.moisture.netOutKg == h.water().exportedKg &&
          migrated.moisture.netOutJ == h.water().exportedJ);
    auto interrupted = w;
    interrupted.moisture.filmKg = -1;
    auto panBefore = interrupted.stove->encode();
    bool rejected = false;
    try {
        interrupted.tick(air);
    } catch (const std::invalid_argument &) {
        rejected = true;
    }
    CHECK(rejected && interrupted.airState.seconds == w.airState.seconds &&
          interrupted.fuelJ() == w.fuelJ() && interrupted.stove->encode() == panBefore);
    auto shut = vented;
    const auto &m = w.moisture;
    CHECK(m.filmKg > 0 && m.vapourJ > 0);
    vented.apply(Action::door);
    vented.apply(Action::wider);
    vented.apply(Action::wider);
    auto openAir = build(style, vented).air;
    for (int i = 0; i < 60 * 50; ++i) {
        shut.tick(air);
        vented.tick(openAir);
    }
    auto report = [](const World &room) {
        std::cout << " vapour g " << 1000 * room.moisture.vapourKg << " RH " << room.humidity()
                  << " glass " << room.glassC() << " film g " << 1000 * room.moisture.filmKg;
    };
    std::cout << "Wet start";
    report(w);
    std::cout << " shut";
    report(shut);
    std::cout << " vented";
    report(vented);
    std::cout << std::endl;
    CHECK(shut.moisture.filmKg + shut.vessels.accountedKg() >
          w.moisture.filmKg + w.vessels.accountedKg() && !vented.moisture.filmKg);
    CHECK(w.vessels.cups[0].kg > 0 && w.vessels.cups[1].kg > 0 && w.vessels.travelling.kg > 0);
    CHECK(!w.vessels.missed.kg && !w.vessels.overflow.kg);
    {
        auto trial = w;
        auto &kit = trial.vessels;
        auto &stove = *trial.stove;
        auto budget = [&] {
            double sum = trial.fuelJ() + trial.airState.room.energy(trial.shell) + trial.airState.lost;
            for (int i = 0; i < 4; ++i)
                sum += stove.piece(i).inventory().energy;
            return sum + stove.water().joules + moistureEnergy(trial);
        };
        const double baseline = budget();
        auto checkBudget = [&] {
            CHECK(std::abs(budget() - baseline) < 1e-4);
            CHECK(std::abs(trial.moisture.vapourKg + trial.moisture.netOutKg + trial.moisture.filmKg +
                           kit.accountedKg() + stove.water().kg - startingVapour - .25) < 1e-9);
        };
        auto &a = kit.cups[0];
        const double collected = a.kg;
        CHECK(!kit.move(0, 2) && kit.move(0, 1) && a.kg == collected);
        auto middle = build(style, trial).air;
        for (int i = 0; i < 60; ++i)
            trial.tick(middle);
        CHECK(kit.missed.kg > 0 && a.exportedKg > 0 && a.kg < collected);
        CHECK(kit.move(0, WaterKit::yard));
        trial.apply(Action::rain);
        trial.apply(Action::canopy);
        trial.tick(build(style, trial).air);
        CHECK(!kit.rainIn.kg);
        trial.apply(Action::canopy);
        auto outside = build(style, trial).air;
        for (int i = 0; i < 60 * 50; ++i)
            trial.tick(outside);
        CHECK(kit.rainIn.kg > .97 && kit.overflow.kg > .05 && a.kg > .91);
        checkBudget();
        const auto fromCup = a;
        CHECK(stove.pourFrom(a) == fromCup.kg && !a.kg && stove.water().joules == fromCup.joules);
        CHECK(!stove.pourFrom(a));
        checkBudget();
        auto saved = trial.saveCabin();
        auto resumed = World::loadCabin(saved, {0, 1, -2}, style);
        CHECK(resumed.saveCabin() == saved);
        for (int i = 0; i < 120; ++i) {
            // Only the original is sampled. No observer participates in the restart.
            auto snapshot = trial.saveCabin();
            CHECK(!snapshot.empty());
            (void)trial.humidity();
            (void)UprightVessel{1, kit.cavity(0), a}.level();
            trial.tick(outside);
            resumed.tick(outside);
        }
        CHECK(trial.saveCabin() == resumed.saveCabin());
        checkBudget();
        std::cout << "Runoff g " << collected * 1000 << " rain " << kit.rainIn.kg * 1000
                  << " excess " << kit.overflow.kg * 1000 << " error J " << budget()-baseline << std::endl;
    }
    CHECK(vented.moisture.vapourKg < shut.moisture.vapourKg && vented.moisture.netOutKg > .1);
    CHECK(std::abs(vented.moisture.vapourKg + vented.moisture.netOutKg + vented.vessels.accountedKg() -
                   startingVapour - .25) < 1e-9);
    auto dry = w;
    double beforePour = h.temperature(3);
    CHECK(h.pour());
    double sizzle = panSound().sizzle;
    CHECK(sizzle > .9 && !panSound().bubbles);
    for (int i = 0; i < 60; ++i) {
        w.tick(air);
        dry.tick(air);
    }
    CHECK(h.temperature(3) < dry.stove->temperature(3) && h.temperature(3) < beforePour);
    CHECK(panSound().sizzle < sizzle);
    for (int i = 0; i < 600; ++i)
        w.tick(air);
    CHECK(!panSound().sizzle);
    CHECK(std::abs(total() - initial) < 1e-4);
}
void woodlandAudio(Style style) {
    World w;
    w.stove.emplace(false, true);
    auto view = build(style, w);
    auto flow = w.draft(view.air);
    auto sample = [&](Vec point) { return w.windAt(point, flow, view.air.obstacles.get()); };
    auto outside = sample({2, 1.57, -7.4});
    CHECK(!outside.indoors && length(outside.velocity) > 3);
    // An upwind wall shelters the same listener. Reversing wind puts the wall downwind.
    Scene wall;
    wall.items.push_back({1, Box{{-4, 0, -10}, {5, 4, -9}}, 0});
    Obstacles shelter(wall);
    auto sheltered = w.windAt({2, 1.57, -7.4}, flow, &shelter);
    CHECK(length(sheltered.velocity) < .6 * length(outside.velocity));
    w.reversed = true;
    CHECK(w.windAt({2, 1.57, -7.4}, flow, &shelter).velocity == w.windVelocity());
    w.reversed = false;
    w.windy = false;
    CHECK(sample({2, 1.57, -7.4}).velocity == Vec{});
    w.windy = true;
    Vec centre{1.4, 1.57, 1.25}, corner{-2, 1.57, 3.5};
    auto closed = sample(centre);
    w.apply(Action::door);
    w.apply(Action::window);
    view = build(style, w);
    flow = w.draft(view.air);
    auto before = w.saveCabin();
    auto crossDraft = sample(centre);
    auto away = sample(corner);
    CHECK(crossDraft.indoors && away.indoors && crossDraft.velocity.x > 0);
    CHECK(length(crossDraft.velocity) > 4 * length(away.velocity));
    CHECK(length(crossDraft.velocity) > 4 * length(closed.velocity));
    auto forward = listen(Walker{centre, 0}, crossDraft, 0);
    auto back = listen(Walker{centre, 3.14159265}, crossDraft, 0);
    CHECK(forward.windPan < 0 && back.windPan > 0 && forward.windSpeed == back.windSpeed);
    CHECK(before == w.saveCabin());
    std::cout << "Local wind m/s outside " << length(outside.velocity) << " lee "
              << length(sheltered.velocity) << " shut " << length(closed.velocity) << " draft "
              << length(crossDraft.velocity) << " corner " << length(away.velocity) << std::endl;
    w.reversed = true;
    flow = w.draft(view.air);
    CHECK(sample(centre).velocity.x < 0);
    // An inlet and outlet of 1 m² carrying 2 m³/s give 2 m/s at the inlet.
    Draft pair{};
    pair.bands = {2, -2};
    pair.vents = {{{1, {-2, 1, 2}, .5, 1.5}, {-1, 0, 0}}, {{1, {2, 1, 2}, .5, 1.5}, {1, 0, 0}}};
    CHECK(w.windAt({-2, 1, 2}, pair, nullptr).velocity == (Vec{2, 0, 0}));
    pair.bands = {0, 0};
    CHECK(w.windAt(centre, pair, nullptr).velocity == Vec{});
}
void soundMix() {
    struct Levels {
        double rms, brightness;
        int peak;
    };
    auto measure = [](SoundScene scene) {
        WoodlandSound sound, streaming;
        std::vector<StereoFrame> pcm(WoodlandSound::sampleRate), blocks(pcm.size());
        sound.fill(pcm, scene);
        for (size_t i = 0; i < blocks.size(); i += 600)
            streaming.fill(std::span(blocks).subspan(i, 600), scene);
        CHECK(blocks == pcm);
        double total = 0, difference = 0;
        int peak = 0;
        StereoFrame previous{};
        for (auto frame : pcm) {
            for (int j : {0, 1}) {
                int s = frame[j], d = s - previous[j];
                total += s * s;
                difference += d * d;
                peak = std::max(peak, std::abs(s));
            }
            previous = frame;
        }
        CHECK(peak < 11000);
        sound.fill(blocks, {});
        CHECK(std::all_of(blocks.begin() + blocks.size() / 2, blocks.end(),
                          [](StereoFrame s) { return s == StereoFrame{}; }));
        return Levels{std::sqrt(total / (2 * pcm.size())), total ? difference / total : 0, peak};
    };
    CHECK(measure({}).rms == 0);
    CHECK(!measure({.panGain = 1}).rms);
    auto splash = measure({.sizzle = 1, .panGain = 1});
    CHECK(splash.rms > 0 && splash.peak < 6 * splash.rms && splash.peak > 2 * splash.rms);
    CHECK(measure({.bubbles = 1, .panGain = 1}).rms > 0);
    WaterSound plain, poured;
    for (int i = 0; i < WoodlandSound::sampleRate; ++i) {
        plain.tick(0, 0);
        poured.tick(i < 12000 ? 1 : 0, 0);
    }
    for (int i = 0; i < WoodlandSound::sampleRate; ++i)
        CHECK(plain.tick(0, .85f) == poured.tick(0, .85f));
    auto outside = measure({.windSpeed = 4});
    auto inside = measure({.windSpeed = 4, .indoors = true});
    CHECK(outside.rms > 2 * inside.rms && inside.rms > 0);
    CHECK(outside.brightness > inside.brightness * 2 && outside.brightness < .16);
    auto flame = measure({1, 1});
    CHECK(flame.rms > measure({.25f, 1}).rms && flame.peak > 6 * flame.rms);
    // Wind synthesis and movement never perturb the fire's random sequence.
    WoodlandSound mixed, solo;
    std::vector<StereoFrame> a(WoodlandSound::sampleRate), b(a.size());
    mixed.fill(a, {1, 1, 0, 3, .5f});
    solo.fill(b, {1, 1});
    CHECK(a != b);
    mixed.fill(a, {1, 1});
    solo.fill(b, {1, 1});
    // Allow the smoothing filter to drain fully before a bit-for-bit comparison.
    CHECK(std::equal(a.begin() + 3 * a.size() / 4, a.end(), b.begin() + 3 * b.size() / 4));
}
int main() {
    soundMix();
    for (auto style : {Style::grid, Style::mesh}) {
        woodlandAudio(style);
        calibratedFire(style);
        rangeTrial(style);
        boilingTrial(style);
        hydraulicTrial(style);
    }
    for (auto style : {Style::grid, Style::mesh})
        forgeTrial(style);
    for (auto style : {Style::grid, Style::mesh})
        afterheat(style);
    for (auto style : {Style::grid, Style::mesh})
        radiantTrial(style);
    for (auto style : {Style::grid, Style::mesh})
        plateTrial(style);
    for (auto style : {Style::grid, Style::mesh})
        timberTest(style);
    sandwich();
    for (auto style : {Style::grid, Style::mesh})
        cabinHeat(style);
    for (auto style : {Style::grid, Style::mesh})
        hearthTest(style);
    for (auto style : {Style::grid, Style::mesh})
        construction(style);
    {
        HeatArray a(128, 0), b(128, 0);
        b.fullSweep = true;
        a.published(32768);
        for (int tick = 0; tick < 130; tick++) {
            if (tick == 7 || tick == 90) {
                a.pulse(23, 90);
                b.pulse(23, 90);
            }
            a.tick();
            b.tick();
            CHECK(a.samples == b.samples && a.last.evaluated <= 256 && b.last.evaluated == 8192);
            CHECK(std::abs(a.stored - b.stored) < 1e-8);
        }
        CHECK(a.patch.size() == 256 && a.sendAll());
        a.published(32768);
        CHECK(!a.sendAll());
        a.paused = true;
        a.tick();
        CHECK(a.patch.empty());
    }
    for (auto style : {Style::grid, Style::mesh}) {
        HeatLab lab(style);
        for (int i = 0; i < 101; i++)
            lab.tick();
        auto restored = HeatLab::restore(style, lab.saveState());
        for (auto p : {&lab, &restored}) {
            for (int i = 0; i < 139; i++)
                p->tick();
            p->move(true, true);
            p->toggleCut();
            p->move(true, true);
            p->cooling = true;
            for (int i = 0; i < 26; i++)
                p->tick();
        }
        CHECK(lab.saveState() == restored.saveState());
        auto multiple = lab;
        CHECK(multiple.divide() && multiple.divide() && multiple.divide() && !multiple.divide());
        multiple.chooseNext();
        multiple.move(true, true);
        multiple.cooling = true;
        auto resumed = HeatLab::restore(style, multiple.saveState());
        for (auto p : {&multiple, &resumed}) {
            for (int i = 0; i < 102; i++)
                p->tick();
            while (p->selected) {
                p->chooseNext();
                p->toggleCut();
            }
            CHECK(p->material.solid().fragments.size() == 1);
            for (int size : {4, 6, 5, 8, 7}) {
                p->sizeSteps = size;
                p->toggleCut();
                CHECK(p->divide());
                p->pulse = 10;
                for (int i = 0; i < 32; i++)
                    p->tick();
                while (p->selected)
                    p->toggleCut();
            }
        }
        CHECK(multiple.saveState() == resumed.saveState());
        restored = HeatLab::restore(style, lab.saveState());
        for (auto p : {&lab, &restored}) {
            for (int i = 0; i < 190; i++)
                p->tick();
            p->toggleCut();
            for (int i = 0; i < 20; i++)
                p->tick();
        }
        CHECK(lab.saveState() == restored.saveState());
    }
    auto grid = purge(Style::grid), mesh = purge(Style::mesh);
    for (int i = 0; i <= 4; ++i)
        CHECK(std::abs(grid[i] - mesh[i]) < .005);
    for (auto style : {Style::grid, Style::mesh}) {
        localEdits(style);
        filterTrial(style);
        connectedRidge(style);
        ridgeTrial(style);
        oxygenAndFire(style);
        exposureAndExhaust(style);
        neighbours(style);
        layers(style);
        chimneyControls(style);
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
        CHECK(w.airState.room.smoke() == observed.airState.room.smoke() &&
              w.airState.room.mean() == observed.airState.room.mean());
        CHECK(closed.airState.room.smoke() > 1 && w.airState.room.smoke() == 0 &&
              vented.airState.room.smoke() == 0);
        CHECK(closed.airState.room.mean() > vented.airState.room.mean() && vented.airState.room.mean() > 12);
        CHECK(w.water == World::capacity && std::abs(w.spilled - .0005) < 1e-10);
        auto flow = w.draft(open.air).exchange;
        auto cross = vented.draft(both).exchange;
        CHECK(closed.draft(sealed).exchange < flow && flow < cross);
        CHECK(calm.draft(both).exchange < cross && calm.airState.room.mean() > vented.airState.room.mean());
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
