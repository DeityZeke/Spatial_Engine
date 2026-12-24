#include "village_view.hpp"
#include <iostream>

using namespace clearing;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(#expr); } while (false)

namespace {
void oxygen(Style style) {
    World w;
    w.stove.emplace(false, true);
    w.opened = true;
    w.windowSteps = 4;
    while (w.refuel()) {}
    w.apply(Action::fire);
    auto air = build(style, w).air;
    for (int i = 0; i < 7200; ++i)
        w.tick(air);
    auto draft = w.draft(air);
    CHECK(draft.fire.intensity == 1 && draft.exchange > 4);
    double low = w.airState.room.low.oxygenFraction;
    CHECK(std::abs(low - (World::ambientOxygen - World::fuelOxygenRate / draft.exchange)) < .00001);
    w.apply(Action::fire);
    for (int i = 0; i < 7200; ++i)
        w.tick(air);
    CHECK(w.airState.room.low.oxygenFraction <= World::ambientOxygen);
    CHECK(w.airState.room.low.oxygenFraction > World::ambientOxygen - .000001);
}
void village(Style style) {
    Village v(style, 20, Village::Start::mixed, 1, true);
    Walker player;
    auto checkpoint = v.encode(player);
    CHECK(v.focus == 2 && v.fires() == 4);
    auto view = build(style, v.current, Layout::village);
    VillageView display;
    auto pages = display.pages(v, view);
    CHECK(!pages[v.focus].scene && pages[0].scene);
    size_t reserved = pages.size();
    for (auto &page : pages) {
        reserved += page.capacity;
        CHECK(!page.scene || page.scene->items.size() <= page.capacity);
    }
    CHECK(reserved <= 32768);
    CHECK(v.current.stove->water().kg == .25 && v.house(3).stove->water().kg == 0);
    v.apply(Action::rain);
    CHECK(v.house(0).vessels.move(0, WaterKit::yard));
    CHECK(v.house(0).vessels.move(1, WaterKit::tap));
    v.house(0).vessels.valve = 3;
    v.rebuild(0, true);
    auto updated = display.pages(v, view);
    CHECK(updated[0].scene != pages[0].scene && updated[1].scene == pages[1].scene);
    auto reference = v;
    // A parcel owned by another lot competes for the same set of air samples.
    auto port = v.current.draft(v.lots[2].air).incoming.at(0);
    auto here = port.point + (v.lots[2].origin - v.lots[1].origin);
    for (auto *trial : {&v, &reference})
        trial->house(1).airState.plumes.clouds.push_back({{here, .02, .37}, 0, 0, {0, 1, 0}});
    AtmosphereWork work;
    for (int i = 0; i < 120; ++i) {
        reference.tick(nullptr, OutdoorSearch::exhaustive);
        v.tick(&work);
    }
    CHECK(work.pairs > work.candidates && work.candidates > 0);
    CHECK(v.encode(player) == reference.encode(player));
    CHECK(v.current.airState.collected > 0);
    double smoke = 0, generated = .02;
    for (unsigned i = 0; i < v.lots.size(); ++i) {
        auto &a = v.house(i).airState;
        smoke += a.room.smoke() + a.plumes.retained() + a.plumes.dispersed;
        generated += a.emitted;
    }
    CHECK(std::abs(smoke - generated) < 1e-9);
    CHECK(v.house(0).water > 0 && v.house(0).fuelJ() == World::chargeJ);
    CHECK(v.house(0).vessels.cups[0].kg > 0 && !v.current.vessels.rainIn.kg);
    CHECK(v.house(0).vessels.cups[1].kg > .14 && !v.current.vessels.dischargeRate);
    CHECK(v.house(17).fuelJ() < World::charges * World::chargeJ);
    CHECK(v.house(17).airState.seconds == v.current.airState.seconds);
    player.eye = {7.02, 1.57, -6};
    auto global = player.eye + v.lots[2].origin;
    CHECK(v.cross(player, view) && v.focus == 3 && !v.current.burning);
    auto moved = display.pages(v, build(style, v.current, Layout::village));
    CHECK(moved[2].scene && !moved[3].scene);
    CHECK(moved[0].scene == updated[0].scene);
    CHECK(moved[0].translation + v.lots[3].origin == pages[0].translation + v.lots[2].origin);
    CHECK(length(player.eye + v.lots[3].origin - global) < 1e-12);
    v.apply(Action::window);
    v.rebuild(v.focus, true);
    v.current.stove->pour();
    CHECK(v.house(2).windowSteps == 0 && v.current.windowSteps == 4);
    CHECK(v.house(2).stove->water().kg != v.current.stove->water().kg);
    auto data = v.encode(player);
    Walker restored;
    auto resumed = Village::decode(data, style, restored);
    CHECK(restored.eye == player.eye && resumed.encode(restored) == data);
    for (int i = 0; i < 35; ++i) {
        v.tick();
        resumed.tick();
    }
    CHECK(v.encode(player) == resumed.encode(restored));
    data.back() ^= 1;
    bool rejected = false;
    try {
        resumed = Village::decode(data, style, restored);
    } catch (const std::invalid_argument &) { rejected = true; }
    CHECK(rejected && v.encode(player) == resumed.encode(restored));
    CHECK(Village::decode(checkpoint, style, restored).encode(restored) == checkpoint);
}
}
int main() try {
    for (auto style : {Style::grid, Style::mesh}) {
        oxygen(style);
        village(style);
    }
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
