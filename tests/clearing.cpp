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
int main() {
    auto grid = purge(Style::grid), mesh = purge(Style::mesh);
    for (int i = 0; i <= 4; ++i)
        CHECK(std::abs(grid[i] - mesh[i]) < .005);
    for (auto style : {Style::grid, Style::mesh}) {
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
            CHECK(foliage.hi.x <= -3 || foliage.lo.x >= 3 || foliage.hi.z <= 0 || foliage.lo.z >= 5);
        }
    }
    std::cout << "Both hosts passed opening, movement, ventilation, heat and rain comparisons\n";
}
