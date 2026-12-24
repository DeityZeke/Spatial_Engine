#include "transfer.hpp"
#include <chrono>
#include <iostream>

using namespace spatial;
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x))                                                                                            \
            throw std::runtime_error(#x);                                                                    \
    } while (false)
namespace {
void reject(auto run) {
    try {
        run();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("expected rejection");
}
bool near(double a, double b) {
    return std::abs(a - b) < 1e-7;
}
constexpr Box unit{{0, 0, 0}, {1, 1, 1}}, cut{{.625, .375, .125}, {1.375, 1, 1}};
void dense(SolidGeometry geometry) {
    auto pose = Rigid::rotation({1, 2, 3}, .5, {4, -8, 20});
    MaterialAssembly s(geometry, 10, pose, {{unit, 2, 30, 0, 50}, {{{1, 0, 0}, {2, 1, 1}}, 4, 10, 0, 10}},
                       20);
    // A half-metre hot spot spans both materials. Insulate to make the
    // per-site temperature and bath exchange independently calculable.
    s.advance(10, {.1, 1000, {{.5, .5, .5}, {1.5, 1, 1}}, .25});
    auto held = s;
    auto revision = held.solid().body.journal().revision();
    TransferWork work;
    s.cut(cut, 11, &work);
    CHECK(work.splitRegions > 0 && s.solid().body.snapshot() == s.piece()->body.snapshot());
    CHECK(s.solid().body.journal().affects(revision, 11, {Channel::geometry}));
    CHECK(s.solid().body.journal().affects(revision, 10, {Channel::temperature}));
    double removed[2]{}, energy[2]{};
    auto verify = [&](bool cooled, bool joined) {
        for (int z = 0; z < 8; z++)
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 16; x++) {
                    Vec p{(x + .5) / 8, (y + .5) / 8, (z + .5) / 8};
                    bool chip = x >= 5 && x < 11 && y >= 3 && z >= 1;
                    int material = x >= 8;
                    double cv = material ? 40 : 60;
                    double t = material ? 10 : 50;
                    if (x >= 4 && x < 12 && y >= 4 && z >= 4)
                        t += 400 / cv;
                    if (chip && !cooled) {
                        removed[material] += 1. / 512;
                        energy[material] += cv * (t - 20) / 512;
                    }
                    if (chip && cooled)
                        t += (20 - t) * .25;
                    auto &part = chip && !joined ? *s.piece() : s.solid();
                    auto &body = part.body;
                    auto r = body.field().sample(p);
                    CHECK(r && part.fragments[r->value.material].source == size_t(material));
                    CHECK(near(body.degrees(r->value), t));
                    CHECK(body.worldSample(body.pose().point(p)) == r);
                    if (!joined)
                        CHECK(!(chip ? s.solid() : *s.piece()).body.field().sample(p));
                }
    };
    verify(false, false);
    for (size_t i = 0; i < 2; i++) {
        auto a = s.piece()->inventory(i), b = s.solid().inventory(i);
        CHECK(near(a.volume, removed[i]) && near(a.mass, removed[i] * (i ? 4 : 2)));
        CHECK(near(a.capacity, removed[i] * (i ? 40 : 60)) && near(a.energy, energy[i]));
        CHECK(near(a.volume + b.volume, 1) && near(a.mass + b.mass, i ? 4 : 2));
        CHECK(near(a.capacity + b.capacity, i ? 40 : 60));
    }
    auto start = energy[0] + energy[1];
    CHECK(near(s.piece()->body.budget().transferred, start) && near(s.budget().stored, 1500));
    CHECK(s.budget().supplied == 100 && s.piece()->body.budget().supplied == 0);
    auto snapshot = s.solid().body.snapshot();
    reject([&] { s.cut(cut, 12); });
    reject([&] { s.place(11, pose.compose(Rigid{{-.25, 0, 0}})); });
    CHECK(snapshot == s.solid().body.snapshot());
    auto ptr = s.piece()->body.field().regions.data();
    s.place(11, Rigid::rotation({0, 1, 0}, .3, {-30, 0, 0}));
    CHECK(ptr == s.piece()->body.field().regions.data());
    CHECK(!s.piece()->body.worldSample(pose.point({1, .75, .75})));
    CHECK(s.solid().body.snapshot() == s.piece()->body.snapshot());
    auto &moved = s.piece()->body;
    auto ray = moved.snapshot()->obstacles().first(moved.pose().point({.8, 2, .75}), {0, -1, 0}, 3);
    CHECK(ray.closestKnown && ray.closestKnown->domain == 11);
    s.advance(11, {.25, 0, {}, 0, 1, 20});
    verify(true, false);
    auto cold = s;
    CHECK(near(s.budget().exported, start * .25) && near(s.budget().residual(), 0));
    s.reattach();
    verify(true, true);
    CHECK(!s.piece() && near(s.budget().stored, 1500 - start * .25) && near(s.budget().residual(), 0));
    CHECK(s.budget().transferred == 0 && near(s.budget().exported, start * .25));
    CHECK(held.solid().body.snapshot()->revision() == 1 &&
          held.solid().body.journal().revision() == revision);
    CHECK(near(held.budget().stored, 1500) && near(cold.piece()->inventory().energy, start * .75));
    reject([&] { s.solid().body.snapshot()->get(11); });
    reject([&] { s.cut(cut, 11); });
}
void rollback() {
    MaterialAssembly s(SolidGeometry::grid, 1, {}, {{unit, 1, 1, 0, 30}}, 20);
    reject([&] { s.cut(unit, 2); });
    reject([&] { s.cut(cut, 2); });
    reject([&] { s.cut({{0, 0, 0}, {.1, .5, .5}}, 2); });
    reject([&] { s.reattach(); });
    std::array overlap{unit, unit};
    reject([&] { partition(overlap, unit); });
    CHECK(!s.piece() && s.solid().body.journal().revision() == 1);
    // Each half can refine independently. Together they exceed the destination budget.
    s.cut({{0, 0, 0}, {.5, 1, 1}}, 2);
    for (auto id : {1, 2})
        s.advance(id, {.1, 1, unit, .125});
    // Two further local refinements raise the joined count above 1024.
    s.advance(1, {.1, 1, {{.5, 0, 0}, {.75, .5, .5}}, .0625});
    s.advance(2, {.1, 1, {{0, 0, 0}, {.25, .5, .5}}, .0625});
    auto saved = s;
    reject([&] { s.reattach(); });
    CHECK(s.piece() && s.piece()->body.field().regions.data() == saved.piece()->body.field().regions.data());
    CHECK(s.solid().body.snapshot() == saved.solid().body.snapshot() &&
          s.solid().body.journal().revision() == saved.solid().body.journal().revision());
    CHECK(s.budget().stored == saved.budget().stored);
}
void cycles(double side) {
    Box b{{8 - side, 8 - side, -8}, {8, 8, side - 8}}, corner{{7, 7, -8}, {8, 8, -7}},
        chip{{7.125, 7.125, -8}, {8, 8, -7.125}};
    MaterialAssembly s(SolidGeometry::grid, 1, {}, {{b, 1, 1000, 30, 20}}, 20);
    for (int step = 0; step < 80; step++)
        s.advance(1, {.05, 30000, corner, .25});
    auto n = s.solid().body.field().regions.size();
    using Clock = std::chrono::steady_clock;
    double detach = 0, join = 0;
    size_t after = 0;
    TransferWork take, put;
    for (int i = 0; i < 100; i++) {
        auto t = Clock::now();
        s.cut(chip, i + 2, &take);
        detach += std::chrono::duration<double, std::micro>(Clock::now() - t).count();
        CHECK(s.solid().scene.items.size() == 3 && s.piece()->scene.items.size() == 1);
        CHECK(near(s.budget().stored, 120000));
        if (!i)
            std::cout << "side " << side << " regions " << n << " -> "
                      << s.solid().body.field().regions.size() << " + "
                      << s.piece()->body.field().regions.size() << " splits " << take.splitRegions
                      << " staging " << take.stagingBytes;
        t = Clock::now();
        s.reattach(&put);
        join += std::chrono::duration<double, std::micro>(Clock::now() - t).count();
        CHECK(near(s.budget().stored, 120000) && s.solid().scene.items.size() == 1);
        if (i)
            CHECK(s.solid().body.field().regions.size() == after);
        after = s.solid().body.field().regions.size();
    }
    std::cout << " -> " << after << " staging " << put.stagingBytes << " mean us " << detach / 100 << " / "
              << join / 100 << "\n";
    s.cut(chip, 102);
    s.place(102, Rigid{{20, 0, 0}});
    auto e = s.piece()->inventory().energy;
    for (int i = 0; i < 20; i++) {
        s.advance(1, {.05});
        s.advance(102, {.05});
    }
    CHECK(near(e, s.piece()->inventory().energy));
    for (int i = 0; i < 100; i++)
        s.advance(102, {.05, 0, {}, 0, 1, 20});
    CHECK(s.piece()->inventory().energy < e * .01);
    s.reattach();
    CHECK(near(s.budget().residual(), 0));
    s.advance(1, {.05});
    // Cool the assembled solid almost to the reference. Large ledger
    // terms cancel here. Check another transfer after compact recovery.
    for (int i = 0; i < 240; i++)
        s.advance(1, {.05, 0, {}, 0, 1, 20});
    s.compact(1, .02);
    CHECK(s.solid().body.field().regions.size() == 1);
    s.cut(chip, 103);
    s.advance(103, {.05, 30000, corner, .25});
    s.reattach();
    CHECK(near(s.budget().supplied, 121500) && near(s.budget().residual(), 0));
    s.advance(1, {.05, 30000, corner, .25});
    CHECK(near(s.budget().supplied, 123000));
}
void radiation() {
    auto cube = [](unsigned id, double x, double temp, double y = 0., double height = 1.) {
        return std::make_shared<const MaterialAssembly>(
            id == 1 ? SolidGeometry::grid : SolidGeometry::mesh, id, Rigid{{x, y, 0}},
            std::vector<ThermalMaterial>{{{{}, {1, height, 1}}, 2, 50, 0, temp}}, 0);
    };
    std::array<SolidOwner, 2> owners{cube(1, 0, 90), cube(2, 2, 10)};
    std::array<double, 2> noPower{}, eps{.9, .65};
    RadiantExchange paths(owners, eps);
    double k = paths.links().front().area;
    double dense = RadiantExchange(owners, eps, {}, 16).links().front().area;
    // Two equal parallel unit squares one side apart, analytical view factor.
    double exact =
        (2 / std::acos(-1.)) *
        (std::log(2 / std::sqrt(3.)) + 2 * std::sqrt(2.) * std::atan(1 / std::sqrt(2.)) - 2 * std::atan(1.)) *
        eps[0] * eps[1];
    std::cout << "Effective area 4/16/exact " << k << " / " << dense << " / " << exact << "\n";
    CHECK(paths.links().size() == 1 && std::abs(k / exact - 1) < .025 && std::abs(dense / exact - 1) < .002);
    CHECK(RadiantExchange(owners, std::array{.9, 0.}).links().empty());
    reject([&] { RadiantExchange invalid(owners, std::array{1.01, .7}); });
    auto advance = [&](auto &pair, double dt) {
        return advanceContacts(pair, noPower, dt, 0, 0, {}, {}, &paths);
    };
    for (auto [a, b] : {std::pair{90., 10.}, std::pair{10., 90.}, std::pair{30., 30.}}) {
        std::array pair{cube(1, 0, a), cube(2, 2, b)};
        double expected = .25 * k * 5.670374419e-8 * (std::pow(a + 273.15, 4) - std::pow(b + 273.15, 4));
        auto r = advance(pair, .25);
        CHECK(!r.links && !r.supplied && !r.exported && !r.conducted && near(r.radiated, std::abs(expected)));
        CHECK(near(pair[0]->solid().inventory().energy, 100 * a - expected));
        CHECK(near(pair[1]->solid().inventory().energy, 100 * b + expected));
    }
    auto initial = owners;
    reject([&] { advance(owners, 1000); });
    CHECK(owners == initial);
    owners[1] = cube(2, 3, 10);
    auto moved = owners;
    reject([&] { advance(owners, .25); });
    CHECK(owners == moved && RadiantExchange(owners, eps).links().front().area < k);
    // A thin screen covers half of the mid-plane, then all of it.
    std::array mask{Box{{1.5, 0, 0}, {1.5 + pitch, .5, 1}}};
    double half = RadiantExchange(initial, eps, mask, 8).links().front().area;
    CHECK(std::abs(half / dense - .5) < .06);
    mask[0].hi.y = 1;
    CHECK(RadiantExchange(initial, eps, mask).links().empty());
    std::array three{initial[0], cube(2, 3, 10), cube(3, 1.5, 20)};
    RadiantExchange blocked(three, std::array{.9, .65, .8});
    CHECK(blocked.links().size() == 2);
    for (auto &link : blocked.links())
        CHECK(link.a == 2 || link.b == 2);
    // One sample per face overestimates both close targets. Combined
    // exchange cannot exceed the emitting face times emissivity.
    three = {initial[0], cube(2, 1.25, 10, 0, .5), cube(3, 1.25, 10, .5, .5)};
    RadiantExchange split(three, std::array{.8, 1., 1.}, {}, 1);
    CHECK(split.links().size() == 2);
    CHECK(near(split.links()[0].area, .4) && near(split.links()[1].area, .4));
}
void contacts() {
    auto body = [](unsigned id, Rigid pose, double temp, double k) {
        return std::make_shared<const MaterialAssembly>(
            id == 1 ? SolidGeometry::grid : SolidGeometry::mesh, id, pose,
            std::vector<ThermalMaterial>{{unit, 2, 50, k, temp}}, 0);
    };
    std::array<SolidOwner, 2> pair{body(1, {}, 60, 1), body(2, {{1, .5, 0}}, 30, 2)};
    auto initial = pair;
    std::array<double, 2> power{10, 0};
    auto variable = initial;
    std::array<double, 2> coupling{0, 2}, ambient{20, 40};
    auto local = advanceContacts(variable, power, .25, 0, 0, ambient, coupling);
    CHECK(near(local.exported, -5) && near(local.conducted, 5) &&
          near(variable[0]->budget().stored, 5997.5) && near(variable[1]->budget().stored, 3010));
    auto prior = variable;
    for (double k : {-1., 500.}) {
        coupling[1] = k;
        reject([&] { advanceContacts(variable, power, .25, 0, 0, ambient, coupling); });
        CHECK(variable == prior);
    }
    reject([&] { advanceContacts(variable, power, .25, 0, 0, ambient, std::span(coupling).first(1)); });
    CHECK(variable == prior);
    auto work = advanceContacts(pair, power, .25, 1, 20);
    // Half a square metre divided by (0.5/1 + 0.5/2) gives 2/3 W/K.
    CHECK(work.links == 1 && near(work.conducted, 5) && near(work.supplied, 2.5) &&
          near(work.exported, 12.5));
    CHECK(near(pair[0]->budget().stored, 6000 - 5 + 2.5 - 10));
    CHECK(near(pair[1]->budget().stored, 3000 + 5 - 2.5));
    CHECK(initial[0]->budget().stored == 6000 &&
          pair[0]->solid().body.snapshot() == initial[0]->solid().body.snapshot());
    auto reverse = initial;
    std::swap(reverse[0], reverse[1]);
    std::swap(power[0], power[1]);
    advanceContacts(reverse, power, .25, 1, 20);
    CHECK(reverse[0]->budget().stored == pair[1]->budget().stored);
    for (auto origin : {Vec{1, 1, 0}, Vec{1, 1, 1}, Vec{1.0009765625, 0, 0}}) {
        pair[1] = body(2, {origin}, 10, 2);
        CHECK(advanceContacts(pair, power, 1).links == 0);
    }
    auto unchanged = [&](double dt) {
        auto old = pair;
        reject([&] { advanceContacts(pair, power, dt); });
        CHECK(pair == old);
    };
    pair = initial;
    unchanged(200);
    pair[1] = body(2, {{.5, 0, 0}}, 10, 2);
    unchanged(1);
    pair[1] = body(1, {{1, 0, 0}}, 10, 2);
    unchanged(1);
    pair[1] = body(2, Rigid::rotation({0, 1, 0}, .1, {2, 0, 0}), 10, 2);
    unchanged(1);
}
} // namespace
int main() {
    radiation();
    contacts();
    for (auto g : {SolidGeometry::grid, SolidGeometry::mesh, SolidGeometry::boxes})
        dense(g);
    rollback();
    for (double side : {8, 16, 32})
        cycles(side);
}
