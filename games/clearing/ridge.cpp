#include "clearing.hpp"
namespace clearing {
void Ridge::reset(Style style) {
    valley = World{};
    valley.apply(Action::reverse);
    valley.apply(Action::flue);
    valley.apply(Action::fire);
    auto sealed = build(style, valley, Layout::valley).air;
    for (int i = 0; i < 1800; i++)
        valley.tick(sealed);
    valley.apply(Action::door);
    valley.apply(Action::window);
    uphill = World{};
    uphill.apply(Action::reverse);
    uphill.apply(Action::flue);
    uphill.apply(Action::door);
    uphill.apply(Action::window);
    uphill.apply(Action::lamp);
    elapsed = receivedRate = 0;
    firstArrival = -1;
    rebuild(style);
}
void Ridge::rebuild(Style style) {
    view = build(style, valley, Layout::valley);
    auto other = build(style, uphill, layout);
    receiver = std::move(other.air);
    // Render a translated copy. The solver uses the two local indices.
    for (auto item : other.geometry.items) {
        if (auto *b = std::get_if<Box>(&item.shape)) {
            b->lo = b->lo + offset;
            b->hi = b->hi + offset;
        } else if (auto *t = std::get_if<Triangle>(&item.shape)) {
            t->a = t->a + offset;
            t->b = t->b + offset;
            t->c = t->c + offset;
        } else {
            auto &grid = std::get<GridBox>(item.shape);
            for (int i = 0; i < 3; i++) {
                grid.lo[i] += index(offset[i]);
                grid.hi[i] += index(offset[i]);
            }
        }
        item.id = scenery;
        view.geometry.items.push_back(item);
    }
}
void Ridge::tick() {
    auto before = uphill.airState.returned;
    std::array sites{Shelter{valley, view.air, {}}, Shelter{uphill, receiver, offset}};
    tickShelters(sites, World::step);
    elapsed += World::step;
    receivedRate = (uphill.airState.returned - before) / World::step;
    if (firstArrival < 0 && receivedRate > 0)
        firstArrival = elapsed;
}
} // namespace clearing
