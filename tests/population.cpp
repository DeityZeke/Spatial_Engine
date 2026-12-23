#include "heat_network.hpp"
#include "checkpoint.hpp"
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
void reset() {
    peak = live;
    calls = 0;
}
} // namespace memory
void *operator new(size_t bytes) {
    using namespace memory;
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
} // namespace
int main(int argc, char **argv) {
    numerical();
    spatialChecks();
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
