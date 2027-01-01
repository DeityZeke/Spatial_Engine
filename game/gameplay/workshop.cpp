#include "workshop.hpp"

namespace clearing {
using namespace spatial;
namespace {
constexpr double rise = (Workshop::top - Workshop::bottom) / 4;
constexpr Box plank{{}, {Workshop::right - Workshop::left, rise, .171875}};
constexpr ThermalMaterial oak{plank, 600, 1600, .15, 12};
bool same(Rigid a, Rigid b) {
    return a.origin == b.origin && a.x == b.x && a.y == b.y && a.z == b.z;
}
void require(bool ok) {
    if (!ok)
        throw std::invalid_argument("Invalid timber layout");
}
bool inside(Box b, Vec eye) {
    return eye.x > b.lo.x - .22 && eye.x < b.hi.x + .22 && eye.z > b.lo.z - .22 && eye.z < b.hi.z + .22;
}
} // namespace

Rigid Workshop::pose(int s) {
    require(s >= 0 && s < slots);
    double y = (s < 4 ? bottom : .25) + (s % 4) * rise;
    if (s < 4)
        return Rigid{{left, y, 0}};
    if (s < 8)
        return Rigid{{3.125, y, -1.5}};
    return {{4.453125, y, -1.328125}, {0, 0, 1}, {0, 1, 0}, {-1, 0, 0}};
}
Box Workshop::bounds(int s) {
    auto p = pose(s);
    auto q = p.point(plank.hi);
    return {{std::min(p.origin.x, q.x), p.origin.y, p.origin.z}, {std::max(p.origin.x, q.x), q.y, q.z}};
}
const char *Workshop::site(int s) {
    return s < 4 ? "Cabin" : s < 8 ? "Fence" : "Side fence";
}
Workshop::Workshop() {
    static const auto recipe = [] {
        std::array<Board, count> initial;
        for (int i = 0; i < count; ++i)
            initial[i] = std::make_shared<const MaterialAssembly>(SolidGeometry::boxes, first + i, pose(i),
                                                                  std::vector<ThermalMaterial>{oak}, 0);
        return initial;
    }();
    boards = recipe;
}
int Workshop::slot(int i) const {
    const auto &current = board(i).body.pose();
    for (int s = 0; s < slots; ++s)
        if (same(pose(s), current))
            return s;
    throw std::invalid_argument("Unrecognized board pose");
}
int Workshop::occupant(int s) const {
    for (int i = 0; i < count; ++i)
        if (slot(i) == s)
            return i;
    return -1;
}
int Workshop::aim(Vec eye, Vec direction) const {
    static const Scene sockets = [] {
        Scene all;
        for (unsigned s = 0; s < slots; ++s)
            all.items.push_back({s, bounds(s), 0});
        return all;
    }();
    auto hit = sockets.first(eye, direction, 10);
    return hit.closestKnown ? int(hit.closestKnown->id) : -1;
}
const char *Workshop::blocked(int i, int s, Vec eye) const {
    if (i < 0 || i >= count || s < 0 || s >= slots)
        return "Choose a board and a slot";
    if (occupant(s) >= 0)
        return "Slot occupied";
    auto b = bounds(s);
    if (inside(b, eye))
        return "Step clear of the board";
    if (length((b.lo + b.hi) * .5 - eye) > 10)
        return "Move closer to the work site";
    return nullptr;
}
void Workshop::move(int i, int s, Vec eye) {
    if (auto reason = blocked(i, s, eye))
        throw std::invalid_argument(reason);
    auto next = std::make_shared<MaterialAssembly>(*boards[i]);
    next->place(first + i, pose(s));
    boards[i] = std::move(next);
}
void Workshop::section(Vec eye) {
    // Plan from the old poses. Components already at the target stay there.
    auto next = *this;
    int base = 0;
    for (int i = 0; i < count; ++i)
        if (slot(i) < 4) {
            base = 4;
            break;
        }
    for (int i = 0; i < count; ++i) {
        if (slot(i) / 4 == base / 4)
            continue;
        int s = base + slot(i) % 4;
        if (next.occupant(s) >= 0) {
            s = base;
            while (next.occupant(s) >= 0)
                ++s;
        }
        next.move(i, s, eye);
    }
    *this = std::move(next);
}

save::Bytes Workshop::encode() const {
    save::Bytes out{'B', 'A', 'Y', 1};
    for (const auto &b : boards) {
        auto part = MaterialCheckpoint{*b, 0, {}}.encode();
        require(part.size() <= 65535);
        out.push_back(std::uint8_t(part.size()));
        out.push_back(std::uint8_t(part.size() >> 8));
        out.insert(out.end(), part.begin(), part.end());
    }
    return out;
}
Workshop Workshop::decode(std::span<const std::uint8_t> bytes, Vec eye) {
    require(bytes.size() >= 4 && bytes[0] == 'B' && bytes[1] == 'A' && bytes[2] == 'Y' && bytes[3] == 1);
    bytes = bytes.subspan(4);
    Workshop next;
    std::array<bool, slots> used{};
    for (int i = 0; i < count; ++i) {
        require(bytes.size() >= 2);
        size_t n = bytes[0] + 256u * bytes[1];
        bytes = bytes.subspan(2);
        require(n <= bytes.size());
        auto part = MaterialCheckpoint::decode(bytes.first(n));
        bytes = bytes.subspan(n);
        auto &m = part.material;
        auto &p = m.solid();
        require(part.application.empty() && part.ticks == 0 && m.geometry() == SolidGeometry::boxes &&
                m.definitions().size() == 1 && m.pieces().empty() && p.fragments.size() == 1 &&
                p.fragments[0].support == plank && p.body.field().domain == first + i &&
                m.highWater() == first + i && p.body.referenceC() == 0);
        auto &d = m.definitions()[0];
        require(d.support == plank && d.density == oak.density && d.conductivity == oak.conductivity &&
                d.specificHeat == oak.specificHeat && d.initial == oak.initial);
        next.boards[i] = std::make_shared<const MaterialAssembly>(std::move(m));
        auto s = next.slot(i);
        require(!used[s] && !inside(bounds(s), eye));
        used[s] = true;
    }
    require(bytes.empty());
    return next;
}
} // namespace clearing
