#include "heat_lab.hpp"
#include <numbers>

namespace clearing {
namespace {
constexpr DomainId block = 641;
constexpr Box solid{{-8, -8, -8}, {8, 8, 8}}, corner{{7, 7, -8}, {8, 8, -7}};
auto placement(Revision revision, Rigid pose, std::shared_ptr<const Obstacles> geometry) {
    std::array domains{Domain{block, 0, pose, geometry}};
    return std::make_shared<const Domains>(revision, domains);
}
ThermalBody specimen(Scene &scene, Style style) {
    (style == Style::grid ? gridBox : meshBox)(scene, solid, scenery, 0xffffff);
    auto frame = placement(1, {}, std::make_shared<const Obstacles>(scene));
    return {block, frame, {{solid, 1, 1000, 30, 20}}, 20};
}
} // namespace
HeatLab::HeatLab(Style style) : body(specimen(scene, style)) {}
void HeatLab::move(bool shift, bool turn) {
    auto pose = Rigid::rotation({0, 1, 0}, turn ? std::numbers::pi / 6 : 0, {shift ? 3. : 0., 0, 0});
    auto &snapshot = *body.snapshot();
    body.place(placement(snapshot.revision() + 1, pose, snapshot.get(block).geometry));
    shifted = shift;
    turned = turn;
}
void HeatLab::tick() {
    if (paused || ++ticks % 3)
        return;
    body.advance({.05, pulse ? 30000. : 0., corner, .25, cooling ? 1. : 0., 20});
    if (pulse)
        --pulse;
    if (cooling && ticks % 30 == 0 && body.field().regions.size() > 1)
        mergedSpread = body.compact(.02);
}
} // namespace clearing
