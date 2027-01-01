#include "clearing.hpp"
#include <numbers>
#include <chrono>
namespace clearing {
namespace {
constexpr Box channel{{3.5, .001, 1.25}, {3.91, 2.3125, 3.625}};
constexpr Box porchBounds{{3, 0, 1.25}, {3.875, 2.5, 3.75}};
std::shared_ptr<const Domains> snapshot(const Ridge &r, Revision revision, const Rigid &pose,
                                        std::shared_ptr<const Obstacles> boards) {
    std::array records{Domain{Ridge::lower, 0, {}, r.view.air.obstacles},
                       Domain{Ridge::upper, 0, pose, r.receiver.obstacles},
                       Domain{Ridge::vestibule, Ridge::upper, {}, {}},
                       Domain{Ridge::panel, Ridge::upper, {}, std::move(boards)}};
    return std::make_shared<const Domains>(revision, records);
}
std::vector<Vent> measureScreen(const Scene &surround, const Scene &panel) {
    Scene local = surround;
    local.items.insert(local.items.end(), panel.items.begin(), panel.items.end());
    return screenVents(local);
}
} // namespace
void Ridge::reset(Style mode) {
    style = mode;
    shifted = turned = false;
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
    view = build(style, valley, Layout::valley);
    auto other = build(style, uphill, Layout::bare);
    receiver = std::move(other.air);
    terrace = std::move(other.geometry);
    links.clear();
    for (auto a : {receiver.side.lower, receiver.side.upper})
        if (a.area > 0)
            links.push_back({2, 1, a, a.centre});
    // Keep only fixed channel neighbours for all subsequent opening measurements.
    surround = {};
    for (auto &item : terrace.items)
        if (overlaps(item.bounds(), channel))
            surround.items.push_back(item);
    surround.unavailable = terrace.unavailable;
    if (layout == Layout::screen)
        missing = 0;
    else if (layout == Layout::bare)
        missing = -1;
    else if (missing <= 0)
        missing = 7;
    boards = makeScreen(style, missing, painted);
    screen = measureScreen(surround, boards);
    journal = Journal(journal.revision() + 1);
    frames = snapshot(*this, journal.revision(), Rigid{offset}, std::make_shared<const Obstacles>(boards));
}
std::vector<Vent> screenVents(const Scene &geometry) {
    std::vector<Vent> screen;
    auto paths = geometry.passages(channel, 0);
    if (!paths)
        throw std::runtime_error("incomplete outer screen");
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
    return screen;
}
void Ridge::cycle() {
    edit(missing == 0 ? 7 : missing < 0 ? 0 : -1, painted);
}
void Ridge::adjust(int delta) {
    edit(std::clamp(std::max(0, missing) + delta, 0, 11), painted);
}
void Ridge::edit(int count, bool paint, EditWork *work) {
    using Clock = std::chrono::steady_clock;
    auto last = Clock::now();
    EditWork times;
    auto mark = [&](double &value) {
        auto now = Clock::now();
        value = std::chrono::duration<double, std::milli>(now - last).count();
        last = now;
    };
    auto next = makeScreen(style, count, paint);
    auto change = comparePart(panel, frames->world(panel), boards, next);
    if (!change)
        return;
    mark(times.author);
    auto cursor = journal.revision();
    auto changes = journal.stage(cursor, change->channel == Channel::appearance ? 2 : 1, {*change});
    mark(times.journal);
    bool remeasure = changes.affects(
        cursor, panel, {Channel::geometry, Channel::availability, Channel::permeability}, channel);
    bool reindex = changes.affects(cursor, panel, {Channel::geometry, Channel::availability});
    mark(times.discovery);
    std::vector<Vent> vents;
    if (remeasure)
        vents = measureScreen(surround, next);
    mark(times.openings);
    auto placed = frames;
    if (reindex)
        placed = snapshot(*this, changes.revision(), frames->world(upper),
                          std::make_shared<const Obstacles>(next));
    mark(times.index);
    // Only nonthrowing publication follows. Frame revision may precede a paint-only change.
    frames = std::move(placed);
    journal = std::move(changes);
    boards = std::move(next);
    if (remeasure)
        screen = std::move(vents);
    missing = count;
    painted = paint;
    layout = count < 0 ? Layout::bare : count == 0 ? Layout::screen : Layout::gap;
    if (work)
        *work = times;
}
void Ridge::place(bool shift, bool turn) {
    if (shifted == shift && turned == turn)
        return;
    constexpr Vec pivot{-2, 0, 0};
    auto pose = Rigid::rotation({0, 1, 0}, turn ? std::numbers::pi / 6 : 0.);
    pose.origin = offset + pivot - pose.direction(pivot) + Vec{shift ? -3. : 0., 0, 0};
    auto index = frames->get(panel).geometry;
    std::vector<Change> moves;
    auto record = [&](DomainId id, Box local) {
        moves.push_back({id, Channel::pose, Support(local, frames->world(id)), Support(local, pose)});
    };
    record(upper, receiver.obstacles->bounds().value());
    record(vestibule, porchBounds);
    if (auto b = index->bounds())
        record(panel, *b);
    auto changes = journal.stage(journal.revision(), 3, std::move(moves));
    auto placed = snapshot(*this, changes.revision(), pose, index);
    frames = std::move(placed);
    journal = std::move(changes);
    shifted = shift;
    turned = turn;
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
    return {Region{valley.airState, valley.settings(view.air), {}, frames, lower},
            Region{uphill.airState, std::move(cabin), {}, frames, upper},
            Region{porch, std::move(outer), {}, frames, vestibule}};
}
void Ridge::reverse() {
    valley.apply(Action::reverse);
    uphill.apply(Action::reverse);
}
void Ridge::tick(AtmosphereWork *work) {
    auto before = uphill.airState.returned;
    auto sites = regions();
    advanceAtmospheres(sites, World::step, links, work);
    elapsed += World::step;
    receivedRate = (uphill.airState.returned - before) / World::step;
    if (firstArrival < 0 && receivedRate > 0)
        firstArrival = elapsed;
}
} // namespace clearing
