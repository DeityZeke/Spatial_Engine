#include "hearth.hpp"
#include <numbers>
#include <chrono>
namespace clearing {
using namespace spatial;
namespace {
void require(bool valid) {
    if (!valid)
        throw std::invalid_argument("Invalid hearth stack");
}
constexpr double base = .25, half = .15625, rail = .4375;
} // namespace
Rigid Hearth::pose(int s, double y) {
    if (s == shelf)
        return {{.1875, y, 3.59375}};
    require(s >= 0 && s < shelf);
    return {{(s - 1) * .5 - half, y, 3.5}};
}
ThermalMaterial Hearth::recipe(int i) {
    if (i == plate)
        return {{{}, {2 * half, .015625, 2 * half}}, 8960, 385, 390, 12};
    return {{{}, {2 * half, .0390625, 2 * half}}, 2300, 790, 4, 12};
}
Hearth::Hearth() {
    double y = base;
    for (int i = 0; i < 4; ++i) {
        auto d = recipe(i);
        pieces[i] = std::make_shared<const MaterialAssembly>(SolidGeometry::boxes, first + i,
                                                             i == plate ? pose(2, base) : pose(0, y),
                                                             std::vector<ThermalMaterial>{d}, 0);
        y += d.support.hi.y;
    }
    refreshSurfaces();
}
Box Hearth::bounds(int i) const {
    auto &p = piece(i);
    auto o = p.body.pose().origin;
    return {o, o + p.fragments.front().support.hi};
}
double Hearth::temperature(int i) const {
    auto &b = piece(i).body;
    return b.degrees(b.field().regions.front().value);
}
int Hearth::column(int i) const {
    auto &p = piece(i).body.pose();
    for (int s = 0; s <= shelf; ++s) {
        auto expected = pose(s, p.origin.y);
        if (p.origin == expected.origin && p.x == expected.x && p.y == expected.y && p.z == expected.z)
            return s;
    }
    throw std::invalid_argument("Off hearth");
}
int Hearth::top(int s) const {
    require(s >= 0 && s <= shelf);
    int top = -1;
    for (int i = 0; i < 4; ++i)
        if (column(i) == s && (top < 0 || bounds(i).hi.y > bounds(top).hi.y))
            top = i;
    return top;
}
double Hearth::height(int s) const {
    int i = top(s);
    return i < 0 ? (s == shelf ? rail : base) : bounds(i).hi.y;
}
int Hearth::receiver() const {
    auto pad = pose(1, base).origin;
    for (int i = 0; i < 4; ++i)
        if (bounds(i).lo == pad)
            return i;
    return -1;
}
void Hearth::move(int from, int to, double *preparationMs) {
    int i = top(from);
    require(i >= 0 && from != to);
    auto moved = std::make_shared<MaterialAssembly>(*pieces[i]);
    moved->place(first + i, pose(to, height(to)));
    auto next = *this;
    next.pieces[i] = std::move(moved);
    next.refreshSurfaces(preparationMs);
    *this = std::move(next);
}
void Hearth::refreshSurfaces(double *preparationMs) {
    auto start = std::chrono::steady_clock::now();
    constexpr std::array emissivity{.9, .9, .9, .65};
    constexpr std::array masks{Box{{-.9375, .07, 3.4375}, {.9375, base, 4.86}}};
    auto next = std::make_shared<Surfaces>(RadiantExchange(pieces, emissivity, masks));
    for (int i = 0; i < 4; i++) {
        auto &faces = next->exchange.surface(i);
        // Compact flame at the mouth, uniform over the forward hemisphere.
        // All four supports are in front of it. Thin rack rails are ideal supports.
        constexpr Vec flame{0, .75, 3.96};
        Scene blockers;
        for (unsigned j = 0; j < pieces.size(); ++j)
            if (j != unsigned(i))
                blockers.items.push_back({j, bounds(j), 0});
        double angle = 0;
        for (auto &patch : faces.patches)
            angle += visibleSolidAngle(flame, patch, blockers, 8).value();
        next->absorbed[i] = radiantBudget * emissivity[i] * angle / (2 * std::numbers::pi);
    }
    double total = 0;
    for (double watts : next->absorbed)
        total += watts;
    require(total <= radiantBudget);
    skin = std::move(next);
    if (preparationMs)
        *preparationMs =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}
double Hearth::solidWatts() const {
    double total = receiver() >= 0 ? power : 0;
    for (int i = 0; i < 4; ++i)
        total += radiantWatts(i);
    return total;
}
Hearth::Exchange Hearth::exchange(int i, const LayeredAir &air, double boundary, bool fixed) const {
    // Preserve the 14 W/K reference for a single stone resting on the ledge.
    constexpr double side = 2 * half;
    constexpr double film = 14 / (side * side + 4 * side * .0390625);
    const auto &s = surface(i);
    double coupling = fixed ? 14 : film * s.exposed;
    double fraction = 0;
    if (fixed) {
        auto b = bounds(i);
        fraction = std::clamp((b.hi.y - boundary) / (b.hi.y - b.lo.y), 0., 1.);
    } else if (s.exposed > 0)
        fraction = s.above(boundary) / s.exposed;
    double ambient = std::lerp(air.low.degrees, air.high.degrees, fraction);
    double t = temperature(i);
    return {coupling, ambient, coupling * fraction * (t - air.high.degrees), coupling * (t - ambient)};
}
Hearth::Reading Hearth::copper(const LayeredAir &air, double boundary, bool fixed, double intensity) const {
    Reading result;
    result.fraction = surface(plate).exposed / surface(plate).total;
    for (int i = 0; i < 4; i++) {
        auto bath = exchange(i, air, boundary, fixed);
        result.allToAir += bath.airWatts;
        if (i == plate)
            result.airWatts = bath.airWatts;
        for (int j = 0; j < i; j++) {
            auto g = faceConductance(bounds(i), bounds(j), recipe(i).conductivity, recipe(j).conductivity);
            double received = g * (temperature(j) - temperature(i));
            result.throughput += std::abs(received);
            if (i == plate)
                result.contactWatts += received;
        }
    }
    double pad = receiver() == plate ? intensity * power : 0;
    if (secondary)
        for (const auto &link : skin->exchange.links()) {
            double a = temperature(int(link.a)), b = temperature(int(link.b));
            double sent = link.conductance(a, b) * (a - b);
            result.pairThroughput += std::abs(sent);
            if (link.a == plate)
                result.secondaryWatts -= sent;
            if (link.b == plate)
                result.secondaryWatts += sent;
        }
    result.radiantWatts = radiantWatts(plate) * intensity;
    result.rate =
        (pad + result.radiantWatts + result.secondaryWatts + result.contactWatts - result.airWatts) /
        piece(plate).inventory().capacity;
    return result;
}
ContactStep Hearth::step(double intensity, double dt, const LayeredAir &air, double boundary, double &highJ,
                         bool fixed) {
    std::array<double, 4> ambient, coupling;
    double upper = 0;
    for (int j = 0; j < 4; j++) {
        auto q = exchange(j, air, boundary, fixed);
        ambient[j] = q.ambient;
        coupling[j] = q.coupling;
        upper += q.upperWatts * dt;
    }
    std::array<double, 4> watts{};
    for (int j = 0; j < 4; ++j)
        watts[j] = radiantWatts(j) * intensity;
    int i = receiver();
    if (i >= 0)
        watts[i] += power * intensity;
    auto result =
        advanceContacts(pieces, watts, dt, 0, 0, ambient, coupling, secondary ? &skin->exchange : nullptr);
    highJ = upper;
    return result;
}
save::Bytes Hearth::encode() const {
    save::Bytes out{'H', 'O', 'T', 1};
    for (auto &p : pieces) {
        auto data = MaterialCheckpoint{*p, 0, {}}.encode();
        require(data.size() <= 65535);
        out.push_back(std::uint8_t(data.size()));
        out.push_back(std::uint8_t(data.size() >> 8));
        out.insert(out.end(), data.begin(), data.end());
    }
    return out;
}
Hearth Hearth::decode(std::span<const std::uint8_t> data) {
    require(data.size() >= 4 && data[0] == 'H' && data[1] == 'O' && data[2] == 'T' && data[3] == 1);
    data = data.subspan(4);
    Hearth next;
    for (int i = 0; i < 4; ++i) {
        require(data.size() >= 2);
        size_t n = data[0] + 256u * data[1];
        data = data.subspan(2);
        require(n <= data.size());
        auto state = MaterialCheckpoint::decode(data.first(n));
        data = data.subspan(n);
        auto &m = state.material;
        auto &p = m.solid();
        auto expected = recipe(i);
        require(state.ticks == 0 && state.application.empty() && m.highWater() == first + i &&
                p.body.field().domain == first + i && p.body.referenceC() == 0 &&
                p.body.field().regions.size() == 1 && m.geometry() == SolidGeometry::boxes &&
                m.pieces().empty() && m.definitions().size() == 1 && p.fragments.size() == 1 &&
                p.fragments.front().support == expected.support);
        auto d = m.definitions().front();
        require(d.support == expected.support && d.initial == expected.initial &&
                d.density == expected.density && d.specificHeat == expected.specificHeat &&
                d.conductivity == expected.conductivity);
        next.pieces[i] = std::make_shared<const MaterialAssembly>(std::move(m));
    }
    require(data.empty());
    std::array<int, 4> order{0, 1, 2, 3};
    std::sort(order.begin(), order.end(),
              [&](int i, int j) { return next.bounds(i).lo.y < next.bounds(j).lo.y; });
    std::array<double, 4> levels{base, base, base, rail};
    for (int i : order) {
        auto &level = levels[next.column(i)];
        auto b = next.bounds(i);
        require(b.lo.y == level);
        level = b.hi.y;
    }
    next.refreshSurfaces();
    return next;
}
} // namespace clearing
