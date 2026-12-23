#include "heat_lab.hpp"
#include <numbers>
#include <bit>

namespace clearing {
namespace {
constexpr DomainId block = 641;
constexpr Box solid{{-8, -8, -8}, {8, 8, 8}}, corner{{7, 7, -8}, {8, 8, -7}};
constexpr Box chip{{7.125, 7.125, -8}, {8, 8, -7.125}};
Rigid piecePose(Rigid parent, bool offset, bool spin) {
    Vec centre = (chip.lo + chip.hi) * .5;
    auto turn = Rigid::rotation({0, 1, 0}, spin ? std::numbers::pi / 6 : 0);
    turn.origin = centre - turn.direction(centre) + Vec{offset ? 4.5 : 2.75, 1.25, 1.25};
    return parent.compose(turn);
}
} // namespace
HeatLab::HeatLab(Style style)
    : material(style == Style::grid ? SolidGeometry::grid : SolidGeometry::mesh, block, {},
               {{solid, 1, 1000, 30, 20}}, 20) {}
save::Bytes HeatLab::saveState() const {
    save::Bytes app{1,   std::uint8_t(pulse), std::uint8_t(mode), paused, cooling, shifted, turned, offset,
                    spin};
    for (double value : {orbit.yaw, orbit.pitch, mergedSpread}) {
        auto bits = std::bit_cast<std::uint64_t>(value);
        for (int i = 0; i < 8; i++)
            app.push_back(std::uint8_t(bits >> (8 * i)));
    }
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
    check(app.size() == 33 && app[0] == 1 && app[1] <= 80 && app[2] <= 2 && !(app[1] && app[4]));
    for (int i = 3; i <= 8; i++)
        check(app[i] <= 1);
    check(saved.ticks < (1ull << 53) && m.geometry() == lab.material.geometry() &&
          m.solid().body.field().domain == block && m.definitions().size() == 1 &&
          m.solid().body.referenceC() == 20);
    auto &d = m.definitions()[0];
    check(d.support == solid && d.initial == 20 && d.density == 1 && d.specificHeat == 1000 &&
          d.conductivity == 30);
    lab.ticks = saved.ticks;
    lab.last = m.highWater();
    lab.pulse = app[1];
    lab.mode = app[2];
    lab.paused = app[3];
    lab.cooling = app[4];
    lab.shifted = app[5];
    lab.turned = app[6];
    lab.offset = app[7];
    lab.spin = app[8];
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
    if (auto p = m.piece()) {
        check(p->fragments.size() == 1 && p->fragments[0].support == chip);
        match(*p, piecePose(lab.body().pose(), lab.offset, lab.spin));
    } else
        check(!lab.offset && !lab.spin);
    lab.material = std::move(m);
    return lab;
}
void HeatLab::toggleCut() {
    if (material.piece())
        material.reattach();
    else {
        auto staged = material;
        staged.cut(chip, last + 1);
        staged.place(last + 1, piecePose(body().pose(), false, false));
        material = std::move(staged);
        ++last;
    }
    pulse = 0;
    cooling = offset = spin = false;
    mergedSpread = 0;
}
void HeatLab::move(bool shift, bool turn) {
    if (material.piece()) {
        material.place(last, piecePose(body().pose(), shift, turn));
        offset = shift;
        spin = turn;
        return;
    }
    auto pose = Rigid::rotation({0, 1, 0}, turn ? std::numbers::pi / 6 : 0, {shift ? 3. : 0., 0, 0});
    material.place(block, pose);
    shifted = shift;
    turned = turn;
}
void HeatLab::tick() {
    if (paused || ++ticks % 3)
        return;
    auto piece = material.piece();
    if (piece)
        material.advance(block, {.05});
    auto target = piece ? last : block;
    material.advance(target, {.05, pulse ? 30000. : 0., corner, .25, cooling ? 1. : 0., 20});
    if (pulse)
        --pulse;
    if (cooling && ticks % 30 == 0 && (piece ? piece->body : body()).field().regions.size() > 1)
        mergedSpread = material.compact(target, .02);
}
} // namespace clearing
