#include "spatial.hpp"
#include "surfaces.hpp"
#include "exchange.hpp"
#include "layers.hpp"
#include "parcels.hpp"
#include <iostream>
#include <limits>
using namespace spatial;
#define CHECK(expr)                                                                                          \
    do {                                                                                                     \
        if (!(expr))                                                                                         \
            throw std::runtime_error(#expr);                                                                 \
    } while (0)
template <class Error, class Fn> void rejects(Fn fn) {
    try {
        fn();
    } catch (const Error &) {
        return;
    }
    throw std::runtime_error("expected rejection");
}
void directionalExposure() {
    SurfacePatch bottom{{{0, 0, 0}, {1, 0, 1}}, 1, true};
    SurfacePatch top{{{0, 1, 0}, {1, 1, 1}}, 1, false};
    Scene gap;
    auto ab = exchangeArea(bottom, top, gap, 4).value();
    CHECK(ab > 0 && std::abs(ab - exchangeArea(top, bottom, gap, 4).value()) < 1e-12);
    gap.unavailable.push_back({{0, .2, 0}, {1, .3, 1}});
    CHECK(!exchangeArea(bottom, top, gap, 4));
    top.positive = true;
    CHECK(exchangeArea(bottom, top, gap, 4) == 0);
    rejects<std::invalid_argument>([&] { exchangeArea(top, bottom, gap, 0); });
    SurfacePatch square{{{-1, -1, 0}, {1, 1, 0}}, 2, true};
    Scene empty;
    auto view = [&](double distance, const Scene &objects, unsigned n = 32) {
        return visibleSolidAngle({0, 0, distance}, square, objects, n).value();
    };
    // Integral for a centred square of half-width one.
    for (double z : {1., 2., 8.}) {
        double exact = 4 * std::atan(1 / (z * std::sqrt(z * z + 2)));
        CHECK(std::abs(view(z, empty, 64) / exact - 1) < .0001);
    }
    double full = view(2, empty);
    CHECK(view(4, empty) < full && view(-2, empty) == 0);
    square.positive = false;
    CHECK(view(2, empty) == 0 && view(-2, empty) == full);
    square.positive = true;
    Scene masked;
    Box half{{-1, -1, 1}, {0, 1, 1.25}};
    masked.items.push_back({1, half, 0});
    CHECK(std::abs(2 * view(2, masked) - full) < 1e-12);
    masked.items.push_back({2, GridBox{{0, -1024, 1024}, {1024, 1024, 1280}}, 0});
    CHECK(view(2, masked) == 0);
    std::reverse(masked.items.begin(), masked.items.end());
    CHECK(view(2, masked) == 0);
    masked.items.clear();
    masked.unavailable.push_back(half);
    CHECK(!visibleSolidAngle({0, 0, 2}, square, masked, 8));
    rejects<std::invalid_argument>([&] { view(2, empty, 0); });
}
void exposedFaces() {
    Box cube{{0, 0, 0}, {1, 1, 1}};
    auto bare = surfaceExposure(cube, {});
    CHECK(bare.total == 6 && bare.exposed == 6 && bare.patches.size() == 6);
    CHECK(bare.above(-1) == 6 && bare.above(0) == 5 && bare.above(.5) == 3 && bare.above(1) == 1 &&
          bare.above(2) == 0);
    std::array shell{Box{{-1, 0, 0}, {0, 1, 1}}, Box{{1, 0, 0}, {2, 1, 1}},  Box{{0, -1, 0}, {1, 0, 1}},
                     Box{{0, 1, 0}, {1, 2, 1}},  Box{{0, 0, -1}, {1, 1, 0}}, Box{{0, 0, 1}, {1, 1, 2}}};
    auto hidden = surfaceExposure(cube, shell);
    CHECK(hidden.exposed == 0 && hidden.patches.empty());
    for (auto b : shell) {
        auto p = faceContact(cube, b), q = faceContact(b, cube);
        CHECK(p && q && p->axis == q->axis && p->positive != q->positive && p->bounds == q->bounds &&
              p->area() == 1);
    }
    // Overlapping masks, duplicate masks, clipping across edges and partial
    // side coverage. Count free squares on an independent 8 by 8 grid.
    std::array masks{Box{{1, .125, -1}, {2, .75, .625}}, Box{{1, .25, .25}, {2, 1, 1.25}},
                     Box{{1, .125, -1}, {2, .75, .625}}, Box{{1, 0, .75}, {2, .125, 1}},
                     Box{{-2, 0, 1 + pitch}, {2, 1, 2}}, Box{{1, 1, 0}, {2, 2, 1}},
                     Box{{1, 1, 1}, {2, 2, 2}}};
    int free = 0, upper = 0;
    for (int y = 0; y < 8; ++y)
        for (int z = 0; z < 8; ++z) {
            Vec site{1, (y + .5) / 8, (z + .5) / 8};
            if (std::none_of(masks.begin(), masks.end(), [&](auto &b) { return b.contains(site); })) {
                ++free;
                upper += y >= 4;
            }
        }
    for (size_t i = 0; i < masks.size(); i++) {
        auto s = surfaceExposure(cube, masks);
        CHECK(s.exposed == 5 + free / 64. && s.above(.5) == 2.5 + upper / 64.);
        std::rotate(masks.begin(), masks.begin() + 1, masks.end());
    }
    std::array bad{Box{{.99, 0, 0}, {2, 1, 1}}};
    rejects<std::invalid_argument>([&] { surfaceExposure(cube, bad); });
    rejects<std::invalid_argument>([&] { surfaceExposure({}, shell); });
    rejects<std::invalid_argument>([&] { bare.above(std::numeric_limits<double>::quiet_NaN()); });
}
void compact() {
    GridBox full{{0, 0, 0}, {10240, 10240, 10240}}, hole{{5120, 5120, 5120}, {5121, 5121, 5121}};
    auto slices = full.subtract(hole);
    std::uint64_t remaining = 0;
    for (auto s : slices)
        remaining += s.count();
    CHECK(slices.size() == 6 && remaining == 1073741823999ull);
    CHECK(full.count() == 1073741824000ull);
    CHECK(full.subtract(full).empty());
    rejects<std::overflow_error>([] { GridBox{{0, 0, 0}, {limit, limit, limit}}.count(); });
    // Independent explicit oracle for overlapping, interior and disjoint cuts.
    GridBox small{{-2, -2, -2}, {3, 3, 3}};
    for (int x = -4; x <= 4; x++)
        for (int y = -4; y <= 4; y++)
            for (int z = -4; z <= 4; z++) {
                auto slabs = small.subtract({{x, y, z}, {x + 2, y + 2, z + 2}});
                for (int i = -2; i <= 2; i++)
                    for (int j = -2; j <= 2; j++)
                        for (int k = -2; k <= 2; k++) {
                            int seen = 0;
                            Vec p = Vec{i + .5, j + .5, k + .5} * pitch;
                            for (auto slab : slabs)
                                seen += slab.bounds().contains(p);
                            CHECK(seen ==
                                  !(i >= x && i < x + 2 && j >= y && j < y + 2 && k >= z && k < z + 2));
                        }
            }
}
void opening(int kind, Vec shift) {
    auto frame = [&](bool open, bool narrow) {
        Scene s;
        auto add = [&](Vec a, Vec b, unsigned id) {
            auto emit = (kind == 1 || (kind == 2 && id == 2)) ? meshBox : gridBox;
            emit(s, {a + shift, b + shift}, id, 0);
        };
        add({-1, 0, 2}, {-.25, 2, 2.0625}, 1);
        add({.25 - (narrow ? pitch : 0), 0, 2}, {1, 2, 2.0625}, 1);
        add({-.25, 0, 2}, {.25, .75, 2.0625}, 1);
        add({-.25, 1.25, 2}, {.25, 2, 2.0625}, 1);
        double dx = open ? 1 : 0;
        add({dx - .25, .75, 1.875}, {dx + .25, 1.25, 1.9375}, 2);
        add({-1, 0, 4}, {1, 2, 4.0625}, 3);
        return s;
    };
    auto read = [&](const Scene &s, double x, unsigned id, double z, bool complete = true) {
        auto r = s.first(Vec{x, 1, 0} + shift, {0, 0, 2}, 5);
        CHECK(r.complete == complete && r.closestKnown && r.closestKnown->id == id &&
              r.closestKnown->metres == z);
    };
    auto closed = frame(false, false), current = frame(true, false);
    Box probe{Vec{-.5, .5, 1.8} + shift, Vec{.5, 1.5, 2.2} + shift};
    CHECK(closed.opening(probe, 2)->area == 0);
    CHECK(current.opening(probe, 2)->area == .25);
    CHECK(closed.passages(probe, 2)->empty());
    CHECK(current.passages(probe, 2)->size() == 1);
    auto divided = current;
    gridBox(divided, {Vec{-.0625, .5, 2} + shift, Vec{.0625, 1.5, 2.0625} + shift}, 4, 0);
    CHECK(divided.passages(probe, 2)->size() == 2);
    CHECK(divided.opening(probe, 2)->area == .1875);
    CHECK(frame(true, true).opening(probe, 2)->area == .25 - .5 * pitch);
    auto unknown = current;
    unknown.unavailable.push_back(probe);
    CHECK(!unknown.opening(probe, 2));
    CHECK(!unknown.passages(probe, 2));
    read(closed, 0, 2, 1.875);
    read(current, 0, 3, 4);
    read(closed, -.5, 1, 2);
    read(current, -.5, 1, 2);
    read(current, .25 - pitch / 2, 3, 4);
    current.unavailable.push_back({Vec{-1, 0, 2.5} + shift, Vec{1, 2, 3} + shift});
    read(current, 0, 3, 4, false);
    read(current, -.5, 1, 2);
    current = frame(true, true);
    read(current, .25 - pitch / 2, 1, 2);
    current = frame(false, false);
    read(current, 0, 2, 1.875);
    read(closed, 0, 2, 1.875);
}
void panelEdges() {
    // A rectangular vent panel used to leak across the decimal diagonal.
    for (int axis = 0; axis < 3; ++axis) {
        auto orient = [=](Vec p) { return Vec{p[(axis+1)%3],p[(axis+2)%3],p[axis]}; };
        int normal = (4 - axis) % 3;
        Box channel{orient({-1,-1,-1}), orient({-.1,-.3,1})};
        Scene mesh;
        meshBox(mesh, {orient({-1,-1,0}), orient({-.1,-.3,.1})}, 7, 0);
        auto front = mesh.first(orient({-.55,-.65,-1}),orient({0,0,1}),2);
        CHECK(front.closestKnown && front.closestKnown->metres == 1);
        // Keep only the front face, regardless of meshBox's emission order.
        std::erase_if(mesh.items, [&](const Item &item) {
            auto box = item.bounds();
            return box.lo[normal] != 0 || box.hi[normal] != 0;
        });
        CHECK(mesh.items.size() == 2);
        for (int winding : {0,1}) {
            if (winding) for (auto &item : mesh.items) {
                auto &t = std::get<Triangle>(item.shape);
                std::swap(t.b,t.c);
            }
            Obstacles indexed(mesh);
            CHECK(mesh.opening(channel,normal)->area == 0);
            for (double z : {-1.,1.}) {
                Vec d = orient({0,0,-z});
                for (double x : {std::nextafter(-.55,-1.),-.55,std::nextafter(-.55,0.)}) {
                    Vec origin = orient({x,-.65,z});
                    auto hit = mesh.first(origin,d,1);
                    CHECK(hit.closestKnown && hit.closestKnown->metres == 1);
                    CHECK(indexed.distance(origin,d,1) == 1);
                    CHECK(!mesh.first(origin,d,std::nextafter(1.,0.)).closestKnown);
                }
                auto outside = orient({std::nextafter(-.1,0.),-.65,z});
                CHECK(!mesh.first(outside,d,2).closestKnown && !indexed.distance(outside,d,2));
                auto start = orient({-.8,-.775,z}), slope = orient({.25,.125,-z});
                auto hit = mesh.first(start,slope,2);
                CHECK(hit.closestKnown && std::abs(hit.closestKnown->metres-length(slope)) < 1.e-12);
                CHECK(std::abs(indexed.distance(start,slope,2).value()-length(slope)) < 1.e-12);
            }
        }
        Scene gap;
        constexpr double width = 0x1p-40;
        meshBox(gap,{orient({-1,-1,0}),orient({-.5,-.3,.1})},1,0);
        meshBox(gap,{orient({-.5+width,-1,0}),orient({-.1,-.3,.1})},2,0);
        CHECK(gap.opening(channel,normal)->area == width*.7);
    }
}
void layerControls() {
    LayeredAir air{{69, 12, 0}, {6, 12, 0}, 12};
    const ThermalShell insulated{180000, 250, 0};
    AirForcing f{};
    f.outside = 12;
    auto initial = air.energy(insulated);
    for (int i = 0; i < 100; ++i)
        air.advance(f, insulated, 6, .1);
    CHECK(air.energy(insulated) == initial);
    f.highWatts = 50000;
    f.smokePerSecond = 10;
    air.advance(f, insulated, 6, .1);
    CHECK(air.high.degrees > air.low.degrees && air.high.smoke == 1);
    f.highWatts = f.smokePerSecond = 0;
    f.mixing = .2;
    f.rise = 2;
    for (int i = 0; i < 500; ++i)
        air.advance(f, insulated, 6, .1);
    CHECK(air.low.volume == 6 && air.wall > 12 && air.low.smoke > 0);
    f.rise = 0;
    f.sink = 2;
    for (int i = 0; i < 500; ++i)
        air.advance(f, insulated, 6, .1);
    CHECK(air.high.volume == 6 && air.volume() == 75);
    CHECK(std::abs(air.smoke() - 1) < 1e-12);
    CHECK(std::abs(air.energy(insulated) - initial - 5000) < 1e-6);
    auto before = air.energy(insulated);
    rejects<std::invalid_argument>([&] { air.advance(f, insulated, 6, 5); });
    f.low.in = 1;
    rejects<std::invalid_argument>([&] { air.advance(f, insulated, 6, .1); });
    CHECK(air.energy(insulated) == before);
    // Retain a separate closed-form reference for the single-zone model.
    CHECK(std::abs(ventilate(1, 0, 75, 3, 30) - std::exp(-1.2)) < 1e-12);
}
void oxygenControls() {
    LayeredAir air{{10, 12, 0, .2}, {5, 12, 0, .1}, 12};
    const ThermalShell shell{1000, 0, 0};
    AirForcing f{};
    f.outside = 12;
    f.outsideOxygen = .25;
    f.low.in = 2;
    f.high.out = 2;
    f.rise = 1;
    f.lowOxygenUse = .1;
    f.highOxygenUse = .05;
    // One second. Low receives 0.5 from outside, sends 0.2 to high and
    // reacts 0.1. High exhausts 0.2 and reacts 0.05.
    auto loss = air.advance(f, shell, 2, 1);
    CHECK(air.low.volume == 11 && air.high.volume == 4);
    CHECK(std::abs(air.low.oxygen() - 2.2) < 1e-12 && std::abs(air.high.oxygen() - .45) < 1e-12);
    CHECK(loss.oxygenIn == .5 && loss.oxygenOut == .2 && std::abs(loss.oxygenUsed - .15) < 1e-12);
    // Reject overdraft and invalid fractions before publishing either layer.
    double inventory = air.oxygen();
    f.highOxygenUse = 1;
    rejects<std::invalid_argument>([&] { air.advance(f, shell, 2, 1); });
    f.highOxygenUse = 0;
    f.outsideOxygen = 1.01;
    rejects<std::invalid_argument>([&] { air.advance(f, shell, 2, 1); });
    CHECK(air.oxygen() == inventory && air.low.volume == 11);
    f = {};
    f.outside = 12;
    f.mixing = .4;
    for (double rise : {1., 0.}) {
        f.rise = rise;
        f.sink = 1 - rise;
        for (int i = 0; i < 200; i++) {
            air.advance(f, shell, 2, .1);
            CHECK(std::abs(air.oxygen() - inventory) < 1e-12);
        }
    }
    CHECK(air.high.volume == 2);
}
void parcelControls() {
    Parcel p{{}, 2, .5};
    CHECK(p.density({.5, 0, 0}) == 0 && p.density({0, 0, 1}) == 0);
    double integral = 0;
    for (int i = 0; i < 10000; i++) {
        double dr = p.radius / 10000, r = (i + .5) * dr;
        integral += 4 * std::numbers::pi * r * r * dr * p.density({0, r, 0});
    }
    CHECK(std::abs(integral - p.amount) < 1e-10);
    Vec offset{5, 3, -2};
    std::array requests{Inlet{offset, 1, 0}, Inlet{offset, 3, 1}, Inlet{{}, 1, 2}};
    auto pool = std::span(&p, 1);
    rejects<std::invalid_argument>([&] { collect(pool, requests, -1, offset); });
    CHECK(p.amount == 2);
    auto filtered = p;
    auto receipts = requests;
    collectFiltered(std::span(&filtered, 1), receipts, 1, offset);
    collect(pool, requests, 1, offset);
    CHECK(filtered.amount == p.amount);
    for (size_t i = 0; i < requests.size(); ++i)
        CHECK(receipts[i].received == requests[i].received);
    CHECK(p.amount == 0 && requests[2].received == 0);
    CHECK(std::abs(requests[0].received - .5) < 1e-12 && std::abs(requests[1].received - 1.5) < 1e-12);
    // Both routes must reject a potential recipient behind unknown space.
    Scene gap;
    gap.unavailable.push_back({{.1, -1, -1}, {.2, 1, 1}});
    ObstacleField obstacles;
    obstacles.add(std::make_shared<Obstacles>(gap));
    Parcel cloud{{}, 1, 1};
    std::array<Inlet, 7> probes{};
    probes.back() = {{.3, 0, 0}, 1, 0};
    auto clouds = std::span(&cloud, 1);
    rejects<std::runtime_error>([&] { collect(clouds, probes, 1, {}, obstacles); });
    rejects<std::runtime_error>([&] { collectFiltered(clouds, probes, 1, {}, obstacles); });
    CHECK(cloud.amount == 1 && probes.back().received == 0);
}
int main() {
    directionalExposure();
    exposedFaces();
    oxygenControls();
    parcelControls();
    panelEdges();
    layerControls();
    CHECK(index(-pitch) == -1 && index(-.00001) == -1 && index(0) == 0 && index(pitch) == 1);
    CHECK(index(-limit * pitch) == -limit);
    rejects<std::out_of_range>([] { index(limit * pitch); });
    rejects<std::out_of_range>([] { index(std::numeric_limits<double>::quiet_NaN()); });
    rejects<std::invalid_argument>([] { Scene{}.first({}, {}, 1); });
    Scene ties;
    gridBox(ties, {{0, 0, 0}, {1, 1, 1}}, 9, 0);
    gridBox(ties, {{0, 0, 0}, {1, 1, 1}}, 4, 0);
    CHECK(ties.first({0, .5, -1}, {0, 0, 1}, 1).closestKnown.value().id == 4);
    CHECK(!ties.first({1, .5, -1}, {0, 0, 1}, 1).closestKnown);
    CHECK(ties.first({.5, .5, .5}, {-1, 0, 0}, 2).closestKnown.value().metres == .5);
    Scene missing;
    missing.unavailable.push_back({{0, 0, 0}, {1, 1, 1}});
    auto partial = missing.first({.5, .5, -1}, {0, 0, 1}, 5);
    CHECK(!partial.complete && !partial.closestKnown);
    rejects<std::invalid_argument>([&] { gridBox(ties, {{0, 0, 0}, {.01, 1, 1}}, 1, 0); });
    compact();
    // Equal port areas at opposite unit heads give zero internal pressure.
    auto rates = balanceAir(std::array{AirPort{1, 1}, AirPort{1, -1}, AirPort{0, 50}});
    CHECK(std::abs(rates[0] - .62 * std::sqrt(2.)) < 1e-12 && rates[1] == -rates[0] && rates[2] == 0);
    CHECK(balanceAir(std::array{AirPort{2, 1}, AirPort{.5, 1}})[0] == 0);
    rejects<std::invalid_argument>([] { balanceAir(std::array{AirPort{-1, 5}}); });
    for (int kind = 0; kind < 3; kind++) {
        opening(kind, {});
        opening(kind, {-32, -12, -48});
    }
    CHECK(std::abs(heatTransfer(80, 20, 100, 100, 10, 1) - 3000 * (1 - std::exp(-.2))) < 1e-9);
    CHECK(std::abs(rain(0, .05, 1, .01 / 3600, 7200).stored - .02) < 1e-12);
    std::cout << "Grid, dense oracle, compact cut, three opening variants and numerical controls passed\n";
}
