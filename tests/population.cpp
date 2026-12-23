#include "heat_network.hpp"
#include "checkpoint.hpp"
#include "support_validation.hpp"
#include <chrono>
#include <iostream>
#include <numeric>
#include <random>
#include <cstdlib>
#include <new>

// Count ordinary C++ allocations only in this single-threaded test executable.
// Record requested payload separately from container capacity and allocator overhead.
namespace memory {
struct alignas(std::max_align_t) Header {
    size_t n;
};
size_t live{}, peak{}, calls{};
size_t failAt = SIZE_MAX;
void reset() {
    peak = live;
    calls = 0;
}
} // namespace memory
void *operator new(size_t bytes) {
    using namespace memory;
    if (calls == failAt) {
        failAt = SIZE_MAX;
        throw std::bad_alloc();
    }
    if (bytes > SIZE_MAX - sizeof(Header))
        throw std::bad_alloc();
    auto p = static_cast<Header *>(std::malloc(bytes + sizeof(Header)));
    if (!p)
        throw std::bad_alloc();
    p->n = bytes;
    live += bytes;
    peak = std::max(peak, live);
    calls++;
    return p + 1;
}
void operator delete(void *p) noexcept {
    if (p) {
        auto h = static_cast<memory::Header *>(p) - 1;
        memory::live -= h->n;
        std::free(h);
    }
}
void operator delete(void *p, size_t) noexcept {
    ::operator delete(p);
}
using namespace spatial;
namespace {
using Clock = std::chrono::steady_clock;
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x))                                                                                            \
            throw std::runtime_error(#x);                                                                    \
    } while (false)
void rejects(auto fn) {
    try {
        fn();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("missing rejection");
}
// Try every ordinary allocation in sequence. The first successful attempt
// must also reproduce the independently completed operation.
void allocationFailures() {
    Box all{{0, 0, 0}, {1, 1, 1}};
    MaterialCheckpoint original{
        MaterialAssembly(SolidGeometry::mesh, 1, {}, {{all, 2, 10, 0, 45}}, 20), 0, {}};
    auto &m = original.material;
    m.refine(1, all, .25);
    m.cut({{0, 0, 0}, {.5, 1, 1}}, 2);
    m.place(2, Rigid{{3, 0, 0}});
    m.cut({{.5, 0, 0}, {.75, 1, 1}}, 3);
    m.place(3, Rigid{{6, 0, 0}});
    auto bytes = original.encode();
    auto probe = [&](const char *name, auto operation) {
        auto control = original;
        operation(control);
        auto expected = control.encode();
        auto live = original;
        auto frames = live.material.solid().body.snapshot();
        auto &untouched = live.material.part(3);
        auto shape = untouched.scene.items.data();
        auto regions = untouched.body.field().regions.data();
        auto journal = untouched.body.journal().records().data();
        for (size_t i = 0; i < 2000; i++) {
            size_t prior = memory::live;
            memory::reset();
            memory::failAt = i;
            try {
                operation(live);
            } catch (const std::bad_alloc &) {
                memory::failAt = SIZE_MAX;
                CHECK(memory::live == prior && live.encode() == bytes);
                for (auto id : {1, 2, 3})
                    CHECK(live.material.part(id).body.snapshot() == frames);
                CHECK(untouched.scene.items.data() == shape &&
                      untouched.body.field().regions.data() == regions &&
                      untouched.body.journal().records().data() == journal);
                continue;
            }
            memory::failAt = SIZE_MAX;
            CHECK(i > 0 && live.encode() == expected && original.encode() == bytes);
            if (std::string(name) != "decode") {
                const auto &now = live.material.part(3);
                CHECK(now.scene.items.data() == shape && now.body.field().regions.data() == regions &&
                      now.body.journal().records().data() == journal);
            }
            std::cout << "failed allocations " << name << " " << i << std::endl;
            return;
        }
        throw std::runtime_error("no successful allocation run");
    };
    probe("split", [](auto &s) { s.material.cutFrom(2, {{.125, .125, .125}, {.375, .875, .875}}, 4); });
    probe("move", [](auto &s) { s.material.place(2, Rigid{{9, 0, 0}}); });
    probe("join", [](auto &s) { s.material.join(2); });
    probe("refine", [](auto &s) { s.material.refine(2, {{0, 0, 0}, {.25, .25, .25}}, .125); });
    probe("decode", [&](auto &s) { s = MaterialCheckpoint::decode(bytes); });
    std::vector<ThermalMaterial> blocks;
    for (unsigned i = 0; i < 128; i++)
        blocks.push_back({{{double(i), 0, 0}, {double(i + 1), 1, 1}}, 1, 100, 0, 20});
    original = {MaterialAssembly(SolidGeometry::grid, 1, {}, blocks, 20), 0, {}};
    m.cut({{0, 0, 0}, {1, 1, 1}}, 2);
    m.cut({{1, 0, 0}, {2, 1, 1}}, 3);
    bytes = original.encode();
    probe("paged-cut", [](auto &s) { s.material.cut({{31.25, .25, 0}, {32.75, .75, 1}}, 4); });
}
void sweepReference() {
    std::mt19937 rng(2459);
    for (int run = 0; run < 500; run++) {
        std::vector<Box> boxes;
        auto n = 1 + rng() % 140;
        for (unsigned i = 0; i < n; i++) {
            Vec p{double(rng() % 64), double(rng() % 64), double(rng() % 64)};
            boxes.push_back({p, p + Vec{1. + rng() % 6, 1. + rng() % 5, 1. + rng() % 4}});
        }
        if (run % 3 == 0 && n > 1)
            boxes.back() = boxes.front();
        bool clean = true;
        for (size_t i = 0; i < n; i++)
            for (size_t j = 0; j < i; j++)
                clean &= volume(intersection(boxes[i], boxes[j])) == 0;
        CHECK(detail::disjoint(boxes, std::identity{}) == clean);
    }
}
void numerical() {
    std::mt19937 rng(1977);
    std::vector<HeatContact> links;
    constexpr int n = 257;
    for (unsigned i = 1; i < n; i++) {
        if (i % 17)
            links.push_back({i - 1, i});
        if (i >= 17)
            links.push_back({i - 17, i});
    }
    HeatNetwork sparse(n, links, 2, 1, .5, .25);
    auto dense = sparse;
    std::vector<double> oracle(n), delta(n);
    for (int tick = 0; tick < 160; tick++) {
        std::vector<HeatPulse> pulses;
        if (tick % 11 == 0)
            pulses = {{unsigned(rng() % n), 8}, {0, 2}, {0, 1}};
        double before = std::accumulate(oracle.begin(), oracle.end(), 0.);
        for (int i = 0; i < n; i++)
            delta[i] = -oracle[i] / 16;
        for (auto [i, j] : links) {
            double q = (oracle[i] - oracle[j]) / 8;
            delta[i] -= q;
            delta[j] += q;
        }
        for (auto [i, q] : pulses)
            delta[i] += q;
        auto held = sparse;
        auto work = sparse.advance(pulses);
        dense.advance(pulses, true);
        std::vector<int> seen(n);
        for (auto i : sparse.changed())
            CHECK(!seen.at(i)++);
        for (int i = 0; i < n; i++) {
            CHECK(std::abs(held.joules()[i] - oracle[i]) < 1e-10);
            oracle[i] += delta[i];
            CHECK(std::abs(sparse.joules()[i] - oracle[i]) < 1e-10);
            CHECK(sparse.joules()[i] == dense.joules()[i]);
            CHECK(seen[i] == (held.joules()[i] != sparse.joules()[i]));
        }
        double after = std::accumulate(oracle.begin(), oracle.end(), 0.);
        CHECK(std::abs(after - before - work.supplied + work.exported) < 1e-9);
    }
    HeatNetwork line(3, {}, 1, 0, .5, 1);
    HeatPulse a[]{{0, 2}}, b[]{{0, 1}}, bad[]{{2, 1}, {3, 1}};
    line.advance(a);
    rejects([&] { line.advance(bad); });
    rejects([&] { line.advance(std::span(bad, 1), false, 1); });
    CHECK(line.changed().size() == 1 && line.scheduled() == 1 && line.joules()[0] == 2);
    CHECK(line.advance(b).changed == 0 && line.scheduled() == 1);
    CHECK(line.advance().evaluated == 1 && line.excessK(0) == 1 && line.excessK(2) == 0);
    rejects([&] { HeatNetwork unstable(n, links, 1, 1, 0, 1); });
    rejects([&] { HeatNetwork missing(2, links, 1, 0, 0, 1); });
    HeatNetwork extreme(3, {}, .25, 0, 0, 1);
    HeatPulse huge[]{{2, 1e308}};
    rejects([&] { extreme.advance(huge); });
    CHECK(extreme.scheduled() == 0 && extreme.advance().evaluated == 0 && extreme.excessK(2) == 0);
}
void compare(Result a, Result b) {
    CHECK(a.complete == b.complete && bool(a.closestKnown) == bool(b.closestKnown));
    if (auto x = a.closestKnown) {
        auto y = *b.closestKnown;
        CHECK(x->id == y.id && x->domain == y.domain && x->metres == y.metres);
    }
}
std::shared_ptr<const Obstacles> asset(bool mesh = false) {
    Scene s;
    Box b{{-.25, -.25, -.25}, {.25, .25, .25}};
    if (mesh)
        meshBox(s, b, 1, 0);
    else
        gridBox(s, b, 1, 0);
    return std::make_shared<const Obstacles>(s);
}
void spatialChecks() {
    auto a = asset(), b = asset(true);
    ObstacleField linear;
    for (int i = 0; i < 256; i++)
        linear.place(i % 2 ? a : b, Rigid::rotation({1, 2, 3}, .01 * i, {double(i % 16), double(i / 16), 0}),
                     i + 2);
    linear.place(a, {}, 1);
    Scene gap;
    gap.unavailable.push_back({{2, 2, -2}, {6, 6, -1}});
    auto missing = std::make_shared<Obstacles>(gap);
    CHECK(!missing->candidates({{2, 2, -1}, {2, 2, -1}}));
    linear.place(missing, {}, 301);
    auto indexed = linear;
    indexed.indexPlacements();
    std::mt19937 rng(112);
    for (int i = 0; i < 3000; i++) {
        Vec p{(rng() % 1600) / 100., (rng() % 1600) / 100., -3}, d{.04, -.07, 1};
        compare(indexed.first(p, d, 10), linear.first(p, d, 10));
    }
    CHECK(indexed.first({0, 0, -1}, {0, 0, 1}, 5).closestKnown->domain == 1);
    CHECK(!indexed.first({4, 4, -3}, {0, 0, 1}, 10).complete);
    indexed.prepareMotion();
    auto retained = indexed;
    indexed.relocate(301, Rigid{{100, 0, 0}});
    CHECK(indexed.first({4, 4, -3}, {0, 0, 1}, 10).complete &&
          !retained.first({4, 4, -3}, {0, 0, 1}, 10).complete);
    rejects([&] { indexed.relocate(301, Rigid{{}, {0, 0, 0}}); });
    CHECK(!indexed.first({104, 4, -3}, {0, 0, 1}, 10).complete);
    indexed.place(a, Rigid{{100, 10, 10}}, 302);
    rejects([&] { indexed.relocate(301, {}); });
    CHECK(indexed.first({100, 10, 0}, {0, 0, 1}, 16).closestKnown->domain == 302);
}
void publicationChecks() {
    Scene s;
    Box unit{{0, 0, 0}, {1, 1, 1}}, gap{{0, 0, -1}, {1, 1, -.5}};
    gridBox(s, unit, 9, 0);
    meshBox(s, unit, 3, 0);
    s.items.push_back({3, Box{{2, 0, 0}, {3, 1, 1}}, 0});
    std::span<const Item> items(s.items);
    GeometryPage pages[]{{0, items.first(1)}, {2, items.subspan(1, 12)}, {6, items.last(1)}};
    auto initial = Obstacles::publish(7, pages);
    CHECK(initial->bounds() == Obstacles(s).bounds() && initial->complete());
    CHECK(Obstacles::publish(7, {}, initial) == initial);
    rejects([&] { Obstacles::publish(6, {}, initial); });
    rejects([&] { Obstacles::publish(7, {}, asset()); });
    rejects([&] { Obstacles::publish(6, pages); });
    GeometryPage duplicate[]{pages[1], pages[1]};
    rejects([&] { Obstacles::publish(7, duplicate); });
    GeometryPage edit[]{{2, {}, std::span(&gap, 1)}, {6, {}}};
    PageWork work;
    auto next = Obstacles::publish(7, edit, initial, &work);
    CHECK(work.rebuilt == 2 && work.reused == 1 && !next->complete());
    CHECK(next->bounds()->hi == unit.hi && next->bounds()->lo == gap.lo && !next->candidates(gap));
    CHECK(initial->candidates(unit) == 13 && next->candidates(unit) == 1);
    Vec start{.5, .5, -2}, dir{0, 0, 1};
    rejects([&] { next->distance(start, dir, 4); });
    CHECK(next->distance({.5, .5, 2}, {0, 0, -1}, 4) == 1);
    CHECK(!next->distance({2.5, .5, -2}, dir, 4));
    GeometryPage clear[]{{0, {}}, {2, {}}};
    auto empty = Obstacles::publish(7, clear, next);
    CHECK(!empty->bounds() && empty->complete() && !empty->distance(start, dir, 4));
    Domain input[]{{UINT64_MAX, 0, {}, initial}, {1, 0, {}, initial}, {17, 0, {}, {}}, {33, 0, {}, empty}};
    auto prior = Domains::paged(9, input);
    auto hit = prior->obstacles().first(start, dir, 5);
    CHECK(hit.complete && hit.closestKnown->domain == 1 && hit.closestKnown->id == 3);
    Domain change[]{{1, 0, Rigid{{4, 0, 0}}, next}, {65, 0, {}, next}};
    DomainId remove[]{UINT64_MAX};
    DomainWork cost;
    Domain dense[]{{2, 0, {}, initial}, {1, 0, {}, next}};
    auto two = Domains::paged(1, dense);
    std::swap(dense[0].geometry, dense[1].geometry);
    auto both = two->updated(1, dense, {}, &cost);
    CHECK(cost.full && both->get(2).geometry == next && two->get(2).geometry == initial);
    dense[0].id = 3;
    auto three = two->updated(1, dense, {}, &cost);
    CHECK(!cost.full && three->get(2).geometry == initial && three->get(3).geometry == next);
    DomainId erase[]{2, 3, 1};
    CHECK(!three->updated(2, {}, erase)->obstacles().first(start, dir, 5).closestKnown);
    auto batch = prior->updated(9, change, remove, &cost);
    CHECK(cost.reused == 2 && !cost.full && batch->revision() == 10);
    CHECK(batch->world(1).origin.x == 4 && prior->world(1).origin.x == 0);
    rejects([&] { batch->get(UINT64_MAX); });
    auto after = batch->obstacles().first(start, dir, 4);
    CHECK(!after.complete && after.closestKnown->domain == 65 && after.closestKnown->id == 9);
    compare(hit, prior->obstacles().first(start, dir, 5));
    rejects([&] { batch->updated(9, change); });
    rejects([&] { batch->updated(10, {}, remove); });
    DomainId clash[]{65};
    rejects([&] { batch->updated(10, change, clash); });
    auto invalid = change[1];
    invalid.local.x = {};
    rejects([&] { batch->updated(10, std::span(&invalid, 1)); });
    Domain hierarchy[]{{17, 1, Rigid{{1, 0, 0}}, initial}, {33, 17, Rigid{{1, 0, 0}}, initial}};
    auto children = batch->updated(10, hierarchy, {}, &cost);
    CHECK(cost.full && children->world(33).origin.x == 6);
    Domain root{1, 0, Rigid{{7, 0, 0}}, {}};
    auto moved = children->updated(11, std::span(&root, 1));
    CHECK(moved->world(33).origin.x == 9 && children->world(33).origin.x == 6);
    root.parent = 33;
    rejects([&] { children->updated(11, std::span(&root, 1)); });
    DomainId missing[]{1};
    rejects([&] { children->updated(11, {}, missing); });
    // Mutation of the live pointer occurs only after both indexes succeed.
    auto live = prior;
    for (size_t i = 0;; ++i) {
        CHECK(i < 256);
        auto bytes = memory::live;
        memory::reset();
        memory::failAt = i;
        try {
            Domain replace = change[0];
            replace.geometry = Obstacles::publish(7, edit, initial);
            live = live->updated(9, std::span(&replace, 1), remove);
        } catch (const std::bad_alloc &) {
            memory::failAt = SIZE_MAX;
            CHECK(memory::live == bytes && live == prior);
            compare(hit, live->obstacles().first(start, dir, 5));
            continue;
        }
        memory::failAt = SIZE_MAX;
        CHECK(i > 0 && live->revision() == 10);
        std::cout << "failed allocations publication " << i << std::endl;
        break;
    }
    // Resolve changing sparse prefixes, negative queries, gaps and rotations
    // independently through the complete map and placement BVH.
    std::mt19937_64 rng(412);
    auto current = Domains::paged(1, {});
    std::map<DomainId, Domain> known;
    std::array assets{initial, next, empty, asset(true)};
    for (unsigned t = 0; t < 300; t++) {
        std::vector<Domain> changes;
        std::vector<DomainId> gone;
        for (unsigned j = 0; j < 7; j++) {
            DomainId k = (t * 11 + j * 37) % 193 + 1;
            if (k % 3 == 0)
                k <<= 56;
            if (known.contains(k) && rng() % 3 == 0) {
                gone.push_back(k);
                known.erase(k);
            } else {
                Domain d{k, 0,
                         Rigid::rotation({1, 2, 1}, .03 * t, {double(rng() % 12), double(rng() % 8), 0}),
                         assets[rng() % assets.size()]};
                changes.push_back(d);
                known[k] = d;
            }
        }
        current = current->updated(t + 1, changes, gone);
        std::vector<Domain> all;
        for (auto &[id, d] : known) {
            CHECK(current->world(id).origin == d.local.origin && current->get(id).geometry == d.geometry);
            all.push_back(d);
        }
        Domains oracle(t + 2, all);
        for (unsigned j = 0; j < 10; j++) {
            Vec p{double(rng() % 16) + .25, double(rng() % 10) + .25, -4};
            compare(oracle.obstacles().first(p, dir, 10), current->obstacles().first(p, dir, 10));
        }
    }
    for (auto kind : {SolidGeometry::grid, SolidGeometry::mesh, SolidGeometry::boxes}) {
        std::vector<ThermalMaterial> blocks;
        for (unsigned i = 0; i < 128; i++)
            blocks.push_back({{{double(i), 0, 0}, {double(i + 1), 1, 1}}, 1, 100, 0, 20});
        MaterialCheckpoint state{MaterialAssembly(kind, 1, {}, blocks, 20), 0, {}};
        auto &m = state.material;
        auto original = m.solid().body.snapshot();
        TransferWork w;
        m.cut({{31.25, .25, 0}, {32.75, .75, 1}}, 2, &w);
        CHECK(w.retainedIndex.rebuilt == 2 && w.retainedIndex.reused == 2 && w.retainedIndex.branches == 2);
        m.place(2, Rigid{{0, 5, 0}});
        Vec hole{31.5, .5, -2};
        CHECK(!m.solid().body.snapshot()->obstacles().first(hole, dir, 5).closestKnown);
        CHECK(original->obstacles().first(hole, dir, 5).closestKnown->id == 32);
        auto encoded = state.encode();
        auto decoded = MaterialCheckpoint::decode(encoded);
        CHECK(decoded.encode() == encoded);
        auto restored = decoded.material.solid().body.snapshot();
        ObstacleField local;
        local.add(restored->get(1).geometry);
        for (int j = 0; j < 1024; j++) {
            Vec p{j / 8. + .0625, .5, -2};
            compare(restored->obstacles().first(p, dir, 5),
                    m.solid().body.snapshot()->obstacles().first(p, dir, 5));
            compare(m.solid().scene.first(p, dir, 5), local.first(p, dir, 5));
        }
        m.join(2, &w);
        CHECK(w.retainedIndex.rebuilt == 2 && w.retainedIndex.reused == 2);
        compare(original->obstacles().first(hole, dir, 5),
                m.solid().body.snapshot()->obstacles().first(hole, dir, 5));
    }
}
struct Timing {
    std::vector<double> us;
    Timing() { us.reserve(256); }
    void measure(auto fn) {
        auto start = Clock::now();
        fn();
        us.push_back(std::chrono::duration<double, std::micro>(Clock::now() - start).count());
    }
    void print(const char *name) {
        std::sort(us.begin(), us.end());
        size_t n = us.size();
        std::cout << " " << name << "_us " << us[n / 2] << "/" << us[(95 * n - 1) / 100] << "/"
                  << us[(99 * n - 1) / 100] << "/" << us.back() << " ops_s "
                  << 1e6 * n / std::accumulate(us.begin(), us.end(), 0.);
    }
};
void geometry(unsigned n) {
    Scene s;
    s.items.reserve(n);
    auto pos = [](unsigned i) {
        unsigned j = i * 370003ull % 1000000;
        return Vec{double(j % 1000), 0, double(j / 1000)};
    };
    for (unsigned i = 0; i < n; i++) {
        auto p = pos(i);
        gridBox(s, {p, p + Vec{.5, .5, .5}}, i + 1, 0);
    }
    Timing build, point, ray, region;
    std::shared_ptr<Obstacles> tree;
    size_t base = memory::live;
    memory::reset();
    build.measure([&] { tree = std::make_shared<Obstacles>(s); });
    auto peak = memory::peak - base, allocations = memory::calls;
    size_t hits = 0;
    for (unsigned i = 0; i < 200; i++) {
        auto p = pos(i * 7919 % n) + Vec{.25, .25, .25};
        point.measure([&] { CHECK(tree->candidates({p, p}) == 1); });
        ray.measure([&] { CHECK(tree->distance(p + Vec{0, 1, 0}, {0, -1, 0}, 2) == .75); });
        region.measure([&] { hits += tree->candidates({p - Vec{5, 1, 5}, p + Vec{5, 1, 5}}).value(); });
    }
    std::cout << "geometry " << n << " index_B " << tree->storageBytes() << " build_peak_B " << peak
              << " alloc " << allocations << " candidates " << hits;
    build.print("build");
    point.print("point");
    ray.print("ray");
    region.print("region");
    std::cout << std::endl;
}
void motion(unsigned n, unsigned moving, bool shared) {
    auto one = asset();
    std::vector<Domain> d;
    ObstacleField linear;
    for (unsigned i = 0; i < n; i++) {
        unsigned site = i * 7919 % 10000;
        Rigid pose{{double(site % 100) * 2, 0, double(site / 100) * 2}};
        d.push_back({i + 1, 0, pose, shared ? one : asset()});
        linear.place(d.back().geometry, pose, i + 1);
    }
    Timing rebuild, slow, fast, prepare, refit;
    auto dynamic = linear;
    prepare.measure([&] { dynamic.prepareMotion(); });
    auto orig = std::make_shared<Domains>(1, d);
    auto current = orig;
    size_t peak = 0, allocations = 0;
    for (unsigned i = 0; i < 120; i++) {
        auto point = orig->world(1 + (i * 7919) % n).origin;
        Vec p{point.x, 3, point.z};
        Result a, b;
        slow.measure([&] { a = linear.first(p, {0, -1, 0}, 5); });
        fast.measure([&] { b = orig->obstacles().first(p, {0, -1, 0}, 5); });
        compare(a, b);
        memory::reset();
        refit.measure([&] {
            for (unsigned j = 0; j < moving; j++)
                dynamic.relocate(j + 1,
                                 Rigid::rotation({0, 1, 0}, .01 * i, d[j].local.origin + Vec{0, .001, 0}));
        });
        CHECK(memory::calls == 0);
        auto base = memory::live;
        memory::reset();
        rebuild.measure([&] {
            for (unsigned j = 0; j < moving; j++)
                d[j].local = Rigid::rotation({0, 1, 0}, .01 * i, d[j].local.origin + Vec{0, .001, 0});
            current = std::make_shared<Domains>(2 + i, d);
        });
        peak = std::max(peak, memory::peak - base);
        allocations = std::max(allocations, memory::calls);
        for (Vec origin : {p, Vec{0, 3, 0}})
            compare(current->obstacles().first(origin, {0, -1, 0}, 5), dynamic.first(origin, {0, -1, 0}, 5));
    }
    CHECK(orig->world(1).origin.y == 0 && current->world(1).origin.y > .1);
    std::cout << "motion " << n << " moved " << moving << " unique " << (shared ? 1 : n) << " asset_B "
              << one->storageBytes() * (shared ? 1 : n) << " placements_B "
              << orig->obstacles().storageBytes() << " new_peak_B " << peak << " alloc " << allocations;
    slow.print("linear");
    fast.print("indexed");
    rebuild.print("publish");
    std::cout << " movable_B " << dynamic.storageBytes();
    prepare.print("prepare");
    refit.print("refit");
    std::cout << std::endl;
}

void simulation(unsigned n, unsigned degree) {
    std::vector<HeatContact> edges;
    // Independent groups of ten allow identical active counts across degrees.
    for (unsigned i = 0; i < n; i += 10)
        for (unsigned j = 0; j < 10; j++)
            for (unsigned k = 1; k <= degree / 2; k++)
                edges.push_back({i + j, i + (j + k) % 10});
    Timing init;
    std::optional<HeatNetwork> net;
    init.measure([&] { net.emplace(n, edges, 1, .125, .125, .25); });
    std::cout << "heat " << n << " degree " << degree << " bytes " << net->storageBytes();
    init.print("build");
    std::cout << std::endl;
    for (unsigned fraction : {0, 1, 10, 100, 1000}) {
        unsigned count = n * fraction / 1000;
        if (count % 10 || (!count && fraction))
            continue;
        auto active = *net;
        std::vector<HeatPulse> seed;
        for (unsigned i = 0; i < count; i++)
            seed.push_back({i, 1. + i % 7});
        active.advance(seed);
        CHECK(active.scheduled() == count);
        auto reference = active;
        Timing a, b;
        NetworkStep w;
        memory::reset();
        for (int i = 0; i < 101; i++) {
            a.measure([&] { w = active.advance(); });
            b.measure([&] { reference.advance({}, true); });
        }
        CHECK(memory::calls == 0 && w.evaluated == count);
        CHECK(std::equal(active.joules().begin(), active.joules().end(), reference.joules().begin()));
        std::cout << " evaluated " << w.evaluated << " directed " << w.links << " changed_B "
                  << w.changed * sizeof(double);
        a.print("select");
        b.print("full");
        std::cout << std::endl;
    }
}
void mixed(unsigned records) {
    std::vector<ThermalMaterial> materials;
    for (unsigned i = 0; i < records; i++) {
        double x = double(i) / records;
        materials.push_back({{{x, 0, 0}, {x + 1. / records, 1, 1}}, 1, 1000, .001, 20});
    }
    MaterialCheckpoint state{MaterialAssembly(SolidGeometry::grid, 1, {}, materials, 20), 0, {}};
    auto &m = state.material;
    Timing cut, move, step, save, load, join, cycle;
    size_t peak = 0, alloc = 0, stored = 0, retained = 0;
    auto baseline = memory::live;
    for (unsigned i = 0; i < 120; i++) {
        auto id = i + 2;
        Box piece{{0, 0, 0}, {.5, 1, 1}};
        auto start = memory::live;
        memory::reset();
        cycle.measure([&] {
            auto held = state;
            cut.measure([&] { m.cut(piece, id); });
            move.measure([&] { m.place(id, Rigid::rotation({1, 1, 1}, .04 * i, {3, 1, 0})); });
            step.measure([&] { m.advance(id, {.01, 1, piece, 0, .05, 20}); });
            state.ticks++;
            save::Bytes bytes;
            save.measure([&] { bytes = state.encode(); });
            stored = bytes.size();
            load.measure([&] { state = MaterialCheckpoint::decode(bytes); });
            join.measure([&] { m.join(id); });
            CHECK(m.solid().fragments.size() == records && m.budget().balanced());
            CHECK(held.material.highWater() == id - 1 && held.material.pieces().empty());
        });
        peak = std::max(peak, memory::peak - start);
        alloc = std::max(alloc, memory::calls);
        if (i == 39)
            retained = memory::live;
    }
    CHECK(retained == memory::live);
    std::cout << "mixed " << records << " saved_B " << stored << " peak_B " << peak << " alloc " << alloc
              << " retained_growth_B " << memory::live - baseline;
    cut.print("cut");
    move.print("move");
    step.print("thermal");
    save.print("encode");
    load.print("restore");
    join.print("return");
    cycle.print("cycle");
    std::cout << std::endl;
}
// Controlled phase timing is separate from the original end-to-end mixed workload.
void profile(unsigned n) {
    std::vector<ThermalMaterial> blocks;
    for (unsigned i = 0; i < n; i++)
        blocks.push_back({{{double(i) / n, 0, 0}, {double(i + 1) / n, 1, 1}}, 1, 1000, .001, 20});
    MaterialCheckpoint state{MaterialAssembly(SolidGeometry::grid, 1, {}, blocks, 20), 0, {}};
    TransferWork cut{}, join{};
    RestoreWork restore{};
    auto add = [](TransferWork &total, TransferWork w) {
        total.discoveryUs += w.discoveryUs;
        total.partitionUs += w.partitionUs;
        total.recoveryUs += w.recoveryUs;
        total.buildUs += w.buildUs;
        total.clipUs += w.clipUs;
        total.journalUs += w.journalUs;
        total.stageUs += w.stageUs;
        total.inventoryUs += w.inventoryUs;
        total.placementUs += w.placementUs;
        total.commitUs += w.commitUs;
    };
    constexpr unsigned rounds = 120;
    for (unsigned i = 0; i < rounds; i++) {
        auto id = i + 2;
        TransferWork w;
        RestoreWork r;
        auto &m = state.material;
        Box b{{0, 0, 0}, {.5, 1, 1}};
        m.cut(b, id, &w);
        add(cut, w);
        m.place(id, Rigid::rotation({1, 1, 1}, .04 * i, {3, 1, 0}));
        m.advance(id, {.01, 1, b, 0, .05, 20});
        state.ticks++;
        state = MaterialCheckpoint::decode(state.encode(), &r);
        restore.checksumUs += r.checksumUs;
        restore.definitionsUs += r.definitionsUs;
        restore.fragmentsUs += r.fragmentsUs;
        restore.regionsUs += r.regionsUs;
        restore.placementsUs += r.placementsUs;
        restore.rebuildMs += r.rebuildMs;
        m.join(id, &w);
        add(join, w);
    }
    auto print = [&](const char *name, TransferWork w) {
        std::cout << "profile " << n << " " << name;
        for (double us : {w.discoveryUs, w.partitionUs, w.recoveryUs, w.buildUs, w.clipUs, w.journalUs,
                          w.stageUs, w.inventoryUs, w.placementUs, w.commitUs})
            std::cout << " " << us / rounds;
        std::cout << std::endl;
    };
    print("cut", cut);
    print("join", join);
    std::cout << "profile " << n << " decode";
    for (double us : {restore.checksumUs, restore.definitionsUs, restore.fragmentsUs, restore.regionsUs,
                      restore.placementsUs, restore.rebuildMs * 1000})
        std::cout << " " << us / rounds;
    std::cout << std::endl;
}

void repeated(unsigned n, unsigned away, unsigned holes, unsigned fine, unsigned keep, double width) {
    Timing cut, join, hold, retire;
    std::vector<MaterialCheckpoint> history;
    history.reserve(keep);
    std::vector<ThermalMaterial> blocks;
    for (unsigned i = 0; i < n; i++)
        blocks.push_back({{{double(i) / n, 0, 0}, {double(i + 1) / n, 1, 1}}, 1, 1000, 0, 23});
    const auto base = memory::live;
    MaterialCheckpoint state{MaterialAssembly(SolidGeometry::grid, 1, {}, blocks, 20), 0, {}};
    auto &m = state.material;
    if (fine)
        m.refine(1, {{0, 0, 0}, {1, 1, 1}}, 1. / fine);
    for (unsigned i = 0; i < away; i++) {
        double x = 1. - double(i + 1) / n;
        m.cut({{x, 0, 0}, {x + 1. / n, 1, 1}}, m.highWater() + 1);
        m.place(m.highWater(), Rigid{{3. * (i + 1), 0, 0}});
    }
    for (unsigned i = 0; i < holes; i++) {
        Vec p{.375 + (i % 4) * .125, .125 + (i / 4) * .125, .375};
        m.cut({p, p + Vec{.0625, .0625, .0625}}, m.highWater() + 1);
    }
    Box b{{0, 0, 0}, {width, 1, 1}};
    size_t peak = 0, alloc = 0, resident = 0, steady = 0, readerBytes = 0;
    std::uint64_t fingerprint = 0;
    for (unsigned i = 0; i < 120; i++) {
        if (keep) {
            if (history.size() == keep)
                retire.measure([&] { history.erase(history.begin()); });
            auto prior = memory::live;
            hold.measure([&] { history.push_back(state); });
            readerBytes = std::max(readerBytes, memory::live - prior);
        }
        auto id = m.highWater() + 1;
        auto start = memory::live;
        memory::reset();
        cut.measure([&] { m.cut(b, id); });
        peak = std::max(peak, memory::peak - start);
        alloc = std::max(alloc, memory::calls);
        m.advance(id, {.05, 1, b, 0, .1, 20});
        if (i % 20 == 0)
            for (auto byte : state.encode())
                fingerprint = fingerprint * 131 + byte;
        start = memory::live;
        memory::reset();
        join.measure([&] { m.join(id); });
        peak = std::max(peak, memory::peak - start);
        alloc = std::max(alloc, memory::calls);
        CHECK(m.budget().balanced() && m.pieces().size() == away + holes);
        if (keep)
            CHECK(history.back().material.highWater() == id - 1);
        if (i == 79)
            steady = memory::live - base;
        resident = memory::live - base;
    }
    CHECK(m.solid().body.journal().records().size() == Journal::capacity && steady == resident);
    for (auto byte : state.encode())
        fingerprint = fingerprint * 131 + byte;
    std::cout << "repeat sources " << n << " away " << away << " holes " << holes << " fine " << fine
              << " keep " << keep << " width " << width << " root_boxes " << m.solid().fragments.size()
              << " regions " << m.solid().body.field().regions.size() << " resident_B " << resident
              << " snapshot_B " << readerBytes << " extra_peak_B " << peak << " alloc " << alloc << " digest "
              << fingerprint;
    cut.print("cut");
    join.print("join");
    if (keep) {
        hold.print("retain");
        retire.print("retire");
    }
    std::cout << std::endl;
}
// Capture exactly the query snapshot a reader needs. Release overwritten
// snapshots separately so last-owner retirement does not disappear in averages.
void historyTrial(const char *mode, unsigned n, unsigned count, unsigned keep, bool scattered, auto build,
                  auto update, auto query) {
    using Ptr = decltype(build());
    Timing publish, read, release;
    std::vector<Ptr> readers(keep);
    auto base = memory::live;
    auto live = build();
    auto initial = memory::live - base;
    size_t peak = 0, calls = 0, held = 0;
    for (unsigned t = 0; t < 128; t++) {
        if (keep) {
            auto &reader = readers[t % keep];
            if (reader) {
                if (t > keep)
                    query(*reader, t - keep - 1);
                release.measure([&] { reader.reset(); });
            }
            reader = live;
        }
        auto start = memory::live;
        memory::reset();
        publish.measure([&] { live = update(live, t); });
        peak = std::max(peak, memory::peak - start);
        calls = std::max(calls, memory::calls);
        read.measure([&] { query(*live, t); });
        held = std::max(held, memory::live - base);
    }
    readers.clear();
    size_t final = memory::live - base;
    CHECK(initial == final);
    live.reset();
    CHECK(memory::live == base);
    std::cout << mode << " n " << n << " changed " << count << " keep " << keep << " shuffled " << scattered
              << " initial_B " << initial << " retained_peak_B " << held << " drained_B " << final
              << " extra_peak_B " << peak << " alloc " << calls;
    publish.print("publish");
    read.print("four_rays");
    if (keep)
        release.print("retire");
    std::cout << std::endl;
}
void publicationBench(unsigned n, unsigned changed, unsigned keep, bool shuffled) {
    auto x = [&](unsigned i) { return double(shuffled ? (i * 7919) % n : i); };
    auto y = [](unsigned t) { return 1. + double(t) / 256; };
    auto local = asset();
    auto rays = [&](auto hit, unsigned t) {
        for (unsigned i : {0u, changed - 1, n / 2, n - 1}) {
            auto h = hit(Vec{x(i), 4, 0});
            CHECK(h == 3.75 - (i < changed ? y(t) : 0.));
        }
    };
    for (bool paged : {false, true}) {
        Scene data;
        for (unsigned i = 0; i < n; i++) {
            Vec p{x(i), 0, 0};
            data.items.push_back({i + 1, Box{p - Vec{.25, .25, .25}, p + Vec{.25, .25, .25}}, 0});
        }
        std::vector<GeometryPage> pages;
        for (unsigned i = 0; i < n; i += 16)
            pages.push_back({i / 16, std::span(data.items).subspan(i, 16)});
        auto build = [&] {
            return paged ? Obstacles::publish(pages.size(), pages) : std::make_shared<const Obstacles>(data);
        };
        auto update = [&](const auto &ptr, unsigned t) {
            for (unsigned i = 0; i < changed; i++) {
                auto &b = std::get<Box>(data.items[i].shape);
                b.lo.y = y(t) - .25;
                b.hi.y = y(t) + .25;
            }
            return paged ? Obstacles::publish(pages.size(), std::span(pages).first((changed + 15) / 16), ptr)
                         : build();
        };
        historyTrial(paged ? "geometry-pages" : "geometry-full", n, changed, keep, shuffled, build, update,
                     [&](auto &o, unsigned t) {
                         rays([&](Vec p) { return o.distance(p, {0, -1, 0}, 6).value(); }, t);
                     });
    }
    for (int mode : {0, 1, 2}) {
        std::vector<Domain> records;
        for (unsigned i = 0; i < n; i++)
            records.push_back({i + 1, 0, Rigid{{x(i), 0, 0}}, local});
        auto build = [&] {
            return mode ? Domains::paged(1, records) : std::make_shared<const Domains>(1, records);
        };
        auto update = [&](const auto &ptr, unsigned t) {
            for (unsigned i = 0; i < changed; i++)
                records[i].local.origin.y = y(t);
            if (mode == 2)
                return ptr->updated(ptr->revision(), std::span(records).first(changed));
            return mode == 1 ? Domains::paged(t + 2, records)
                             : std::make_shared<const Domains>(t + 2, records);
        };
        historyTrial(mode == 0   ? "domains-full"
                     : mode == 1 ? "domains-repage"
                                 : "domains-update",
                     n, changed, keep, shuffled, build, update, [&](auto &d, unsigned t) {
                         rays([&](Vec p) { return d.obstacles().distance(p, {0, -1, 0}, 6).value(); }, t);
                     });
    }
    ObstacleField exclusive;
    for (unsigned i = 0; i < n; i++)
        exclusive.place(local, Rigid{{x(i), 0, 0}}, i + 1);
    exclusive.prepareMotion();
    Timing refit, read;
    for (unsigned t = 0; t < 128; t++) {
        refit.measure([&] {
            for (unsigned i = 0; i < changed; i++)
                exclusive.relocate(i + 1, Rigid{{x(i), y(t), 0}});
        });
        read.measure([&] { rays([&](Vec p) { return exclusive.distance(p, {0, -1, 0}, 6).value(); }, t); });
    }
    std::cout << "exclusive n " << n << " changed " << changed << " keep 0 shuffled " << shuffled;
    refit.print("refit");
    read.print("four_rays");
    std::cout << std::endl;
}
void transactions() {
    for (unsigned n : {8, 32, 128, 512}) {
        mixed(n);
        profile(n);
    }
    for (unsigned away : {0, 8, 24})
        repeated(64, away, 0, 0, 0, 1. / 64);
    for (unsigned fine : {0, 4, 8})
        repeated(1, 0, 0, fine, 0, .125);
    for (unsigned holes : {8, 24})
        repeated(1, 0, holes, 0, 0, .125);
    for (unsigned keep : {1, 8})
        repeated(64, 24, 0, 0, keep, 1. / 64);
    for (double w : {1. / 512, .125, .5})
        repeated(512, 0, 0, 0, 0, w);
}
} // namespace
int main(int argc, char **argv) {
    if (argc == 2 && std::string(argv[1]) == "--publication") {
        for (unsigned n : {64, 512, 4096})
            publicationBench(n, 1, 0, false);
        for (unsigned keep : {8, 32})
            publicationBench(4096, 1, keep, false);
        for (unsigned count : {64, 2048, 4096})
            publicationBench(4096, count, 8, false);
        publicationBench(4096, 1, 8, true);
        return 0;
    }
    if (argc == 2 && std::string(argv[1]) == "--transactions") {
        transactions();
        return 0;
    }
    numerical();
    sweepReference();
    allocationFailures();
    spatialChecks();
    publicationChecks();
    motion(100, 1, true);
    mixed(8);
    simulation(1000, 2);
    if (argc == 2 && std::string(argv[1]) == "--bench") {
        for (auto n : {100, 1000, 10000, 100000, 1000000})
            geometry(n);
        for (auto n : {100, 1000, 10000}) {
            motion(n, 1, true);
            motion(n, n, true);
        }
        motion(1000, 1, false);
        for (auto n : {100, 1000, 10000, 100000, 1000000})
            simulation(n, 2);
        for (auto degree : {0, 4, 8})
            simulation(10000, degree);
        for (auto n : {32, 128, 512})
            mixed(n);
    }
}
