#include "hearth.hpp"
namespace clearing {
using namespace spatial;
namespace {
void require(bool valid) {
    if (!valid)
        throw std::invalid_argument("Invalid hearth stack");
}
constexpr double base = .25, half = .15625;
} // namespace
Rigid Hearth::pose(int s, double y) {
    require(s >= 0 && s < 3);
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
    for (int s = 0; s < 3; ++s) {
        auto expected = pose(s, p.origin.y);
        if (p.origin == expected.origin && p.x == expected.x && p.y == expected.y && p.z == expected.z)
            return s;
    }
    throw std::invalid_argument("Off hearth");
}
int Hearth::top(int s) const {
    require(s >= 0 && s < 3);
    int top = -1;
    for (int i = 0; i < 4; ++i)
        if (column(i) == s && (top < 0 || bounds(i).hi.y > bounds(top).hi.y))
            top = i;
    return top;
}
double Hearth::height(int s) const {
    int i = top(s);
    return i < 0 ? base : bounds(i).hi.y;
}
int Hearth::receiver() const {
    auto pad = pose(1, base).origin;
    for (int i = 0; i < 4; ++i)
        if (bounds(i).lo == pad)
            return i;
    return -1;
}
void Hearth::move(int from, int to) {
    int i = top(from);
    require(i >= 0 && from != to);
    auto moved = std::make_shared<MaterialAssembly>(*pieces[i]);
    moved->place(first + i, pose(to, height(to)));
    pieces[i] = std::move(moved);
}
ContactStep Hearth::step(double intensity, double dt, const LayeredAir &air, double boundary, double &highJ) {
    constexpr double coupling = 14; // W/K per piece
    std::array<double, 4> ambient;
    double upper = 0;
    for (int j = 0; j < 4; ++j) {
        auto b = bounds(j);
        double fraction = std::clamp((b.hi.y - boundary) / (b.hi.y - b.lo.y), 0., 1.);
        ambient[j] = std::lerp(air.low.degrees, air.high.degrees, fraction);
        upper += fraction * coupling * (temperature(j) - air.high.degrees) * dt;
    }
    std::array<double, 4> watts{};
    int i = receiver();
    if (i >= 0)
        watts[i] = power * intensity;
    auto result = advanceContacts(pieces, watts, dt, coupling, 0, ambient);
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
    std::array<double, 3> levels{base, base, base};
    for (int i : order) {
        auto &level = levels[next.column(i)];
        auto b = next.bounds(i);
        require(b.lo.y == level);
        level = b.hi.y;
    }
    return next;
}
} // namespace clearing
