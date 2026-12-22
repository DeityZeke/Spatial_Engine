#include "clearing.hpp"
#include <iostream>
using namespace clearing;
#define CHECK(expr)                                                                                        \
    do {                                                                                                   \
        if (!(expr))                                                                                       \
            throw std::runtime_error(#expr);                                                               \
    } while (0)
int main() {
    for (auto style : {Style::grid, Style::mesh}) {
        World w;
        auto initial = build(style, w);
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
        CHECK(aimed(open) == flue);
        CHECK(aimed(initial) == door);
        for (int i = 0; i < 60; i++)
            player.walk(open, 1, 0, World::step);
        CHECK(player.inside());
        w.apply(Action::fire);
        w.apply(Action::rain);
        World observed = w, closed = w, vented = w, calm = w;
        closed.apply(Action::door);
        closed.apply(Action::flue);
        vented.apply(Action::window);
        calm.apply(Action::window);
        calm.apply(Action::wind);
        for (int i = 0; i < 6000; i++) {
            if (i % 600 == 0) {
                auto view = build(style, observed);
                CHECK(aimed(view) == flue);
            }
            w.tick();
            observed.tick();
            closed.tick();
            vented.tick();
            calm.tick();
        }
        CHECK(w.smoke == observed.smoke && w.degrees == observed.degrees);
        CHECK(closed.smoke > w.smoke && w.smoke > vented.smoke);
        CHECK(closed.degrees > vented.degrees && vented.degrees > 12);
        CHECK(w.water == World::capacity && std::abs(w.spilled - .0005) < 1e-10);
        CHECK(closed.flow < w.flow && w.flow < vented.flow);
        CHECK(calm.flow < vented.flow && calm.smoke > vented.smoke);
        // The same provider-independent input log must keep both hosts in step.
        CHECK(w.flow == observed.flow && w.water == observed.water && w.spilled == observed.spilled);
        for (auto &item : open.geometry.items) {
            if ((item.color >> 24) != 2)
                continue;
            auto foliage = std::get<Box>(item.shape);
            CHECK(foliage.hi.x <= -3 || foliage.lo.x >= 3 || foliage.hi.z <= 0 || foliage.lo.z >= 5);
        }
    }
    std::cout << "Both hosts passed opening, movement, ventilation, heat and rain comparisons\n";
}
