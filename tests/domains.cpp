#include "spatial.hpp"
#include <chrono>
#include <iostream>
#include <limits>
#include <numbers>
#include <random>

using namespace spatial;
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x))                                                                                            \
            throw std::runtime_error(#x);                                                                    \
    } while (0)
namespace {
void rejects(auto action) {
    try {
        action();
    } catch (const std::invalid_argument &) {
        return;
    }
    throw std::runtime_error("expected invalid domain");
}
void frames() {
    Scene scene;
    GridBox chunk{{-8192, -8192, -8192}, {8192, 8192, 8192}};
    scene.items.push_back({41, chunk, 0});
    auto index = std::make_shared<const Obstacles>(scene);
    Vec common{-0x1p34, 0x1p33, 0x1p32};
    constexpr DomainId vessel = 0x100000014ULL;
    std::vector<Domain> records{{77, vessel, Rigid::rotation({1, 0, 0}, .37, {-12, 5, -2}), index},
                                {vessel, 0, Rigid::rotation({0, 1, 0}, std::numbers::pi / 2, common), {}}};
    auto current = std::make_shared<const Domains>(1, records);
    auto old = current;
    auto pose = current->world(77);
    Vec p{.125, -.25, .5};
    CHECK(length(pose.localPoint(pose.point(p)) - p) < 5e-6);
    CHECK(length(pose.localDirection(pose.direction(p)) - p) < 1e-14);
    CHECK(length(pose.normal({1, 0, 0}) - Vec{0, 0, -1}) < 1e-14);
    CHECK(length(pose.displacement(p) - pose.direction(p)) == 0);
    CHECK(length(pose.origin - common - Vec{-2, 5, 12}) < 1e-6);
    CHECK(length(current->relative(77, vessel).point(p) - records[0].local.point(p)) < 1e-12);
    auto hit = [&](const Domains &s) { return s.obstacles().first({-2, 5, 30}, {0, 0, -2}, 32, common); };
    CHECK(hit(*current).closestKnown->metres == 10);
    auto b = pose.bounds(chunk.bounds());
    for (double x : {-8., 8.})
        for (double y : {-8., 8.})
            for (double z : {-8., 8.})
                CHECK(b.contains(pose.point({x, y, z})));
    records[1].local.origin.x += 100;
    std::reverse(records.begin(), records.end());
    for (unsigned i = 0; i < 100; i++)
        records.push_back({100 + i, 0, {}, {}});
    current = std::make_shared<const Domains>(2, records);
    CHECK(!hit(*current).closestKnown && hit(*old).closestKnown->domain == 77);
    CHECK(old->revision() == 1 && current->revision() == 2 && current->get(77).geometry == index);
    CHECK(std::get<GridBox>(scene.items.front().shape).count() == (1ULL << 42));
    auto bad = [&](Domain change) {
        auto altered = records;
        altered[0] = change;
        rejects([&] { current = std::make_shared<const Domains>(3, altered); });
        CHECK(current->revision() == 2);
    };
    bad({0, 0, {}, {}});
    bad({77, 0, {}, {}});
    bad({vessel, 77, {}, {}});
    bad({vessel, 555, {}, {}});
    bad({vessel, 0, {{}, {2, 0, 0}}, {}});
    bad({vessel, 0, {{}, {-1, 0, 0}}, {}});
    bad({vessel, 0, {{std::numeric_limits<double>::infinity(), 0, 0}}, {}});
    rejects([] { Rigid::rotation({}, 1); });
    rejects([] { Rigid::rotation({1, 0, 0}, NAN); });
}
void evidence() {
    Scene plate, gap;
    plate.items = {{12, Box{{2, -1, -1}, {3, 1, 1}}, 0}, {3, Box{{2, -1, -1}, {3, 1, 1}}, 0}};
    gap.unavailable.push_back({{-1, -1, -1}, {1, 1, 1}});
    Rigid pose{{-4, 2, 3}, {0, 0, -1}, {0, 1, 0}, {1, 0, 0}};
    auto index = std::make_shared<Obstacles>(plate);
    for (double t : {1., 3., 5.}) {
        std::array records{Domain{55, 0, pose, index}, Domain{17, 0, pose, index},
                           Domain{7, 55, {{t, 0, 0}}, std::make_shared<Obstacles>(gap)}};
        for (int i = 0; i < 2; i++) {
            auto snapshot = Domains(1, records);
            auto &field = snapshot.obstacles();
            auto r = field.first(pose.origin, {0, 0, -4}, 10);
            CHECK(r.closestKnown && r.closestKnown->domain == 17 && r.closestKnown->id == 3);
            CHECK(r.closestKnown->metres == 2 && r.complete == (t > 3));
            if (t > 3)
                CHECK(!field.clear(pose.origin, pose.point({10, 0, 0})));
            else {
                bool failed = false;
                try {
                    field.distance(pose.origin, {0, 0, -1}, 10);
                } catch (const std::runtime_error &) {
                    failed = true;
                }
                CHECK(failed);
            }
            std::reverse(records.begin(), records.end());
        }
    }
}
// Independent baked reference. Expand local boxes to world triangles,
// using explicit yaw arithmetic instead of the frame conversion API.
Scene bake(const Scene &source, double angle, Vec offset, double tilt = 0) {
    Scene result;
    for (auto &item : source.items) {
        if (auto *box = std::get_if<Box>(&item.shape))
            meshBox(result, *box, item.id, 0);
        else if (auto *grid = std::get_if<GridBox>(&item.shape))
            meshBox(result, grid->bounds(), item.id, 0);
        else
            result.items.push_back(item);
    }
    auto turn = [&](Vec p) {
        p = {p.x, p.y * std::cos(tilt) - p.z * std::sin(tilt), p.y * std::sin(tilt) + p.z * std::cos(tilt)};
        return offset + Vec{std::cos(angle) * p.x + std::sin(angle) * p.z, p.y,
                            std::cos(angle) * p.z - std::sin(angle) * p.x};
    };
    for (auto &item : result.items) {
        auto &triangle = std::get<Triangle>(item.shape);
        triangle = {turn(triangle.a), turn(triangle.b), turn(triangle.c)};
    }
    return result;
}
using Clock = std::chrono::steady_clock;
double ms(Clock::time_point a) {
    return std::chrono::duration<double, std::milli>(Clock::now() - a).count();
}
void comparison() {
    Scene local;
    for (unsigned i = 0; i < 30; ++i) {
        double x = (int(i % 6) - 3) * 1.5, z = (i / 6) * 1.5;
        Box b{{x, -1, z}, {x + .75, 1, z + .75}};
        if (i % 3 == 0)
            local.items.push_back({i, b, 0});
        else if (i % 3 == 1)
            gridBox(local, b, i, 0);
        else
            local.items.push_back({i, Triangle{b.lo, {x + .75, -1, z}, {x + .4, 1, z + .4}}, 0});
    }
    auto start = Clock::now();
    auto geometry = std::make_shared<Obstacles>(local);
    double build = ms(start);
    std::array records{Domain{57, 0, {}, geometry},
                       Domain{92, 0, Rigid::rotation({0, 1, 0}, -.5, {4, 0, -3}), geometry}};
    auto other = bake(local, -.5, {4, 0, -3});
    for (auto &item : other.items)
        item.id += 100;
    std::mt19937 gen(391);
    std::uniform_real_distribution<double> dist(-9, 9);
    double transform = 0, update = 0, rebuild = 0, query = 0, linear = 0;
    int hits[3]{};
    for (int i = 0; i < 40; i++) {
        Vec offset{-3., .1, -2.};
        double t = .12 * i;
        start = Clock::now();
        records[0].local = Rigid::rotation({0, 1, 0}, t, offset).compose(Rigid::rotation({1, 0, 0}, .25 * t));
        transform += ms(start);
        start = Clock::now();
        Domains snapshot(i + 1, records);
        update += ms(start);
        start = Clock::now();
        auto oracle = bake(local, t, offset, .25 * t);
        oracle.items.insert(oracle.items.end(), other.items.begin(), other.items.end());
        rebuild += ms(start);
        std::array<Vec, 100> origins;
        std::array<Result, 100> results;
        for (auto &o : origins)
            o = {dist(gen), 4, dist(gen)};
        Vec d{.13, -2, .21};
        start = Clock::now();
        for (size_t j = 0; j < origins.size(); j++)
            results[j] = snapshot.obstacles().first(origins[j], d, 10);
        query += ms(start);
        start = Clock::now();
        for (size_t j = 0; j < origins.size(); j++) {
            auto ref = oracle.first(origins[j], d, 10);
            auto h = results[j].closestKnown;
            CHECK(results[j].complete && bool(h) == bool(ref.closestKnown));
            if (!h)
                continue;
            CHECK(h->domain == (ref.closestKnown->id >= 100 ? 92 : 57) &&
                  h->id == ref.closestKnown->id % 100);
            CHECK(std::abs(h->metres - ref.closestKnown->metres) < 1e-10);
            hits[h->id % 3]++;
        }
        linear += ms(start);
    }
    CHECK(hits[0] && hits[1] && hits[2]);
    std::cout << "Domain ms: local build " << build << ", 40 rotations " << transform << ", 40 snapshots "
              << update << ", bake " << rebuild << ", 4000 queries " << query << ", linear/checks " << linear
              << "\n";
    for (Cell side : {1, 16384}) {
        Scene scene;
        scene.items.push_back({1, GridBox{{0, 0, 0}, {side, side, side}}, 0});
        std::array one{Domain{1, 0, {}, std::make_shared<Obstacles>(scene)}};
        start = Clock::now();
        for (int i = 0; i < 10000; i++) {
            one[0].local.origin.x = i;
            Domains snapshot(i + 1, one);
            CHECK(snapshot.get(1).geometry == one[0].geometry);
        }
        std::cout << "Side " << side << " 10000 placements ms " << ms(start) << "\n";
    }
}
} // namespace
int main() {
    frames();
    evidence();
    comparison();
}
