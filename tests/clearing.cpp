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
        run.smoke = 1;
        for (int k = 0; k < 1800; ++k)
            run.tick(air);
        remaining[i] = run.smoke;
        CHECK(std::abs(run.smoke + run.exhausted - 1) < 1e-10);
        CHECK(std::abs(run.smoke - std::exp(-rates.exchange * 30 / 75)) < 1e-10);
        if (i > 0) {
            CHECK(remaining[i] < remaining[i - 1]);
            CHECK(rates.side < 0 && rates.entrance > 0);
            run.apply(Action::reverse);
            CHECK(std::abs(run.draft(air).side + rates.side) < 1e-10);
        } else
            CHECK(rates.exchange == 0);
        std::cout << (style == Style::grid ? "grid" : "mesh") << " window " << 25 * i << "%  "
                  << air.side.area() << " m2  " << rates.exchange << " m3/s  smoke left " << run.smoke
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
    CHECK(w.smoke < blocked.smoke && w.degrees < blocked.degrees);
    CHECK(std::abs(w.smoke + w.exhausted - w.emitted) < 1e-10);
    // A warm room can exchange air through a single tall opening even at zero net flow.
    w.apply(Action::door);
    auto single = build(style, w).air;
    single.shaft.area = single.intake.area = 0;
    auto convection = w.draft(single);
    CHECK(std::abs(convection.entrance) < 1e-9 && convection.exchange > 0);
    // Restoring a clear flue should reduce accumulated smoke with the fire still burning.
    double before = blocked.smoke;
    for (int i = 0; i < 1800; ++i)
        blocked.tick(frame.air);
    CHECK(blocked.smoke < before);
}
int main() {
    auto grid = purge(Style::grid), mesh = purge(Style::mesh);
    for (int i = 0; i <= 4; ++i)
        CHECK(std::abs(grid[i] - mesh[i]) < .005);
    for (auto style : {Style::grid, Style::mesh}) {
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
        CHECK(w.smoke == observed.smoke && w.degrees == observed.degrees);
        CHECK(closed.smoke > w.smoke && w.smoke > vented.smoke);
        CHECK(closed.degrees > vented.degrees && vented.degrees > 12);
        CHECK(w.water == World::capacity && std::abs(w.spilled - .0005) < 1e-10);
        auto flow = w.draft(open.air).exchange;
        auto cross = vented.draft(both).exchange;
        CHECK(closed.draft(sealed).exchange < flow && flow < cross);
        CHECK(calm.draft(both).exchange < cross && calm.smoke > vented.smoke);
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
