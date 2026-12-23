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
    if (warm) {
        // Controlled initial gradient, without an extra source of tracer.
        auto &room = uphill.airState.room;
        room.low.degrees = room.high.degrees = room.wall = 28.;
        room.low.oxygenFraction = room.high.oxygenFraction = .16;
    }
    porch = {};
    constexpr double area = .625 * 2.375;
    porch.room = {{area * 1.55, 12, 0}, {area * (2.3125 - 1.55), 12, 0}, 12};
    elapsed = receivedRate = 0;
    firstArrival = -1;
    rebuild(style);
}
void Ridge::rebuild(Style style) {
    view = build(style, valley, Layout::valley);
    auto other = build(style, uphill, layout);
    receiver = std::move(other.air);
    // Only the panel normal to the window is the exterior boundary in this
    // trial. Keep the same control volume when the timber is removed.
    auto paths = other.geometry.passages({{3.5, .001, 1.25}, {3.91, 2.3125, 3.625}}, 0);
    if (!paths)
        throw std::runtime_error("incomplete outer screen");
    screen.clear();
    for (auto &path : *paths) {
        double width = path.hi.z - path.lo.z;
        if (width < 1e-8 || path.hi.y - path.lo.y < 1e-8)
            continue;
        double mid = (path.lo.y + path.hi.y) * .5;
        auto band = [&](double lo, double hi) {
            Vec p{3.705, (lo + hi) * .5, (path.lo.z + path.hi.z) * .5};
            screen.push_back({{width * (hi - lo), p, lo, hi}, {1, 0, 0}, .14});
        };
        band(path.lo.y, mid);
        band(mid, path.hi.y);
    }
    links.clear();
    for (auto a : {receiver.side.lower, receiver.side.upper})
        if (a.area > 0)
            links.push_back({2, 1, a});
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
std::array<Region, 3> Ridge::regions() {
    auto cabin = uphill.settings(receiver);
    // The two window bands now face the porch. They cannot independently
    // ingest exterior air or publish a second copy of the same exhaust.
    cabin.vents[windowLow].opening = {};
    cabin.vents[windowHigh].opening = {};
    auto outer = cabin;
    outer.profile = {0, .625 * 2.375, .12};
    outer.shell = {30000, 30, 30};
    outer.minVolume = .35;
    outer.source = {};
    outer.vents = screen;
    outer.obstacles.reset(); // already supplied by the uphill cabin
    return {Region{valley.airState, valley.settings(view.air)},
            Region{uphill.airState, std::move(cabin), offset}, Region{porch, std::move(outer), offset}};
}
void Ridge::reverse() {
    valley.apply(Action::reverse);
    uphill.apply(Action::reverse);
}
void Ridge::tick() {
    auto before = uphill.airState.returned;
    auto sites = regions();
    advanceAtmospheres(sites, World::step, links);
    elapsed += World::step;
    receivedRate = (uphill.airState.returned - before) / World::step;
    if (firstArrival < 0 && receivedRate > 0)
        firstArrival = elapsed;
}
} // namespace clearing
