#include "heat_lab.hpp"
#include <numbers>
#include <bit>

namespace clearing {
namespace {
constexpr DomainId block = 641;
constexpr Box solid{{-8, -8, -8}, {8, 8, 8}}, corner{{7, 7, -8}, {8, 8, -7}};
constexpr Box chip{{7.125, 7.125, -8}, {8, 8, -7.125}};
Rigid piecePose(Rigid parent, HeatLab::Slot slot) {
    Vec centre = (chip.lo + chip.hi) * .5;
    auto turn = Rigid::rotation({0, 1, 0}, slot.spin ? std::numbers::pi / 6 : 0);
    auto column = (slot.index % 2) * 1.95;
    turn.origin = centre - turn.direction(centre) +
                  Vec{(slot.offset ? 4.5 : 2.75) + column, 1.25 + 2.25 * (slot.index / 2), 1.25 + column};
    return parent.compose(turn);
}
} // namespace
HeatLab::HeatLab(Style style)
    : material(style == Style::grid ? SolidGeometry::grid : SolidGeometry::mesh, block, {},
               {{solid, 1, 1000, 30, 20}}, 20) {}
save::Bytes HeatLab::saveState() const {
    save::Bytes app{2,
                    std::uint8_t(pulse),
                    std::uint8_t(mode),
                    paused,
                    cooling,
                    shifted,
                    turned,
                    std::uint8_t(sizeSteps),
                    std::uint8_t(selected ? slot().index : 4)};
    for (double value : {orbit.yaw, orbit.pitch, mergedSpread}) {
        auto bits = std::bit_cast<std::uint64_t>(value);
        for (int i = 0; i < 8; i++)
            app.push_back(std::uint8_t(bits >> (8 * i)));
    }
    for (auto &[id, s] : slots)
        app.push_back(std::uint8_t(s.index + 4 * s.offset + 8 * s.spin));
    return MaterialCheckpoint{material, ticks, std::move(app)}.encode();
}
HeatLab HeatLab::restore(Style style, std::span<const std::uint8_t> bytes) {
    auto saved = MaterialCheckpoint::decode(bytes);
    HeatLab lab(style);
    auto &app = saved.application;
    auto &m = saved.material;
    auto check = [](bool ok) {
        if (!ok)
            throw std::invalid_argument("incompatible heat lab");
    };
    check(app.size() >= 33 && m.pieces().size() <= 4);
    bool old = app[0] == 1;
    check(old ? (app.size() == 33 && m.pieces().size() <= 1 && app[7] <= 1 && app[8] <= 1)
              : (app[0] == 2 && app.size() == 33 + m.pieces().size() && app[7] >= 4 && app[7] <= 8 &&
                 app[8] <= 4));
    check(app[1] <= 80 && app[2] <= 2 && !(app[1] && app[4]));
    for (int i = 3; i <= 6; i++)
        check(app[i] <= 1);
    check(saved.ticks < (1ull << 53) && m.geometry() == lab.material.geometry() &&
          m.solid().body.field().domain == block && m.definitions().size() == 1 &&
          m.solid().body.referenceC() == 20);
    auto &d = m.definitions()[0];
    check(d.support == solid && d.initial == 20 && d.density == 1 && d.specificHeat == 1000 &&
          d.conductivity == 30);
    lab.ticks = saved.ticks;
    lab.pulse = app[1];
    lab.mode = app[2];
    lab.paused = app[3];
    lab.cooling = app[4];
    lab.shifted = app[5];
    lab.turned = app[6];
    lab.sizeSteps = old ? 7 : app[7];
    int pos = 9;
    for (double *value : {&lab.orbit.yaw, &lab.orbit.pitch, &lab.mergedSpread}) {
        std::uint64_t bits = 0;
        for (int i = 0; i < 8; i++)
            bits |= std::uint64_t(app[pos++]) << (8 * i);
        *value = std::bit_cast<double>(bits);
        check(std::isfinite(*value));
    }
    check(std::abs(lab.orbit.pitch) <= 1.48 && std::abs(lab.orbit.yaw) < 1e8 && lab.mergedSpread >= 0 &&
          lab.mergedSpread <= .02);
    auto match = [&](const SolidPart &part, Rigid expected) {
        auto &pose = part.body.pose();
        check(pose.origin == expected.origin && pose.x == expected.x && pose.y == expected.y &&
              pose.z == expected.z);
        for (auto &r : part.body.field().regions) {
            auto side = r.support.hi - r.support.lo;
            check(std::min({side.x, side.y, side.z}) >= .125);
        }
    };
    lab.move(lab.shifted, lab.turned);
    match(m.solid(), lab.body().pose());
    std::array<bool, 4> used{};
    for (auto &[id, p] : m.pieces()) {
        auto code = old ? 4 * app[7] + 8 * app[8] : app[pos++];
        Slot slot{code % 4, bool(code & 4), bool(code & 8)};
        check(code < 16 && !used[slot.index] && p.fragments.size() == 1);
        used[slot.index] = true;
        auto box = p.fragments.front().support;
        check(intersection(box, corner) == box);
        for (int i = 0; i < 3; i++)
            check(box.lo[i] * 8 == std::floor(box.lo[i] * 8) && box.hi[i] * 8 == std::floor(box.hi[i] * 8));
        lab.slots.emplace(id, slot);
        if (old || slot.index == app[8])
            lab.selected = id;
        match(p, piecePose(lab.body().pose(), slot));
    }
    check(bool(lab.selected) == !m.pieces().empty());
    lab.material = std::move(m);
    return lab;
}
void HeatLab::insert(DomainId source, Box cut) {
    auto staged = material;
    if (source == block && body().field().regions.size() == 1)
        staged.refine(block, {{6.75, 6.75, -8}, {8, 8, -6.75}}, .25);
    auto id = staged.highWater() + 1;
    staged.cutFrom(source, cut, id);
    Slot added{0, false, false};
    for (auto &[key, s] : slots)
        if (s.index >= added.index)
            added.index = s.index + 1;
    if (added.index >= 4) {
        for (int i = 0; i < 4; i++)
            if (std::none_of(slots.begin(), slots.end(), [&](auto &p) { return p.second.index == i; })) {
                added.index = i;
                break;
            }
    }
    staged.place(id, piecePose(body().pose(), added));
    slots.emplace(id, added);
    material = std::move(staged);
    selected = id;
    pulse = 0;
    cooling = false;
    mergedSpread = 0;
}
void HeatLab::toggleCut() {
    if (selected) {
        material.join(selected);
        slots.erase(selected);
        chooseNext();
    } else {
        double edge = sizeSteps * .125;
        insert(block, {{8 - edge, 8 - edge, -8}, {8, 8, -8 + edge}});
    }
}
void HeatLab::chooseNext() {
    auto i = slots.upper_bound(selected);
    if (i == slots.end())
        i = slots.begin();
    selected = i == slots.end() ? 0 : i->first;
    pulse = 0;
    cooling = false;
    mergedSpread = 0;
}
bool HeatLab::divide() {
    if (!selected || slots.size() >= 4)
        return false;
    auto cut = piece()->fragments.front().support;
    auto d = cut.hi - cut.lo;
    int axis = d.x >= d.z && d.x >= d.y ? 0 : d.z >= d.y ? 2 : 1;
    if (d[axis] < .5)
        return false;
    auto mid = cut.lo[axis] + std::floor(d[axis] * 4) * .125;
    if (axis == 0)
        cut.lo.x = mid;
    if (axis == 1)
        cut.lo.y = mid;
    if (axis == 2)
        cut.lo.z = mid;
    insert(selected, cut);
    return true;
}
void HeatLab::move(bool shift, bool turn) {
    if (selected) {
        auto next = slot();
        next.offset = shift;
        next.spin = turn;
        material.place(selected, piecePose(body().pose(), next));
        slots.at(selected) = next;
        return;
    }
    auto pose = Rigid::rotation({0, 1, 0}, turn ? std::numbers::pi / 6 : 0, {shift ? 3. : 0., 0, 0});
    material.place(block, pose);
    shifted = shift;
    turned = turn;
}
bool HeatLab::consumeIdleTick() noexcept {
    if (paused)
        return true;
    if ((ticks + 1) % 3 == 0)
        return false;
    ++ticks;
    return true;
}
void HeatLab::tick() {
    if (consumeIdleTick())
        return;
    ++ticks;
    auto target = selected ? selected : block;
    if (selected)
        material.advance(block, {.05});
    for (auto &[id, s] : slots)
        if (id != selected)
            material.advance(id, {.05});
    // Preserve split planes. Only request fresh refinement on a uniform whole.
    double spacing = !selected && body().field().regions.size() == 1 ? .25 : 0;
    material.advance(target, {.05, pulse ? 30000. : 0., corner, spacing, cooling ? 1. : 0., 20});
    if (pulse)
        --pulse;
    if (cooling && ticks % 30 == 0 && material.part(target).body.field().regions.size() > 1)
        mergedSpread = material.compact(target, .02);
}
} // namespace clearing
