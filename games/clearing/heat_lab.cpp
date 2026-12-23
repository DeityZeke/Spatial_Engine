#include "heat_lab.hpp"
#include <numbers>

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
