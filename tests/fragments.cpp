#include "checkpoint.hpp"
#include <chrono>
#include <iostream>
#include <random>
using namespace spatial;
namespace {
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x))                                                                                            \
            throw std::runtime_error(#x);                                                                    \
    } while (false)
using Clock = std::chrono::steady_clock;
bool near(double x, double y) {
    return std::abs(x - y) < 1e-7;
}
void fails(auto run) {
    try {
        run();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("expected rejection");
}
void tiling() {
    // Pinwheel with no pair sharing an entire face.
    std::vector<Fragment> f{{{{0, 0, 0}, {2, 1, 1}}, 0},
                            {{{2, 0, 0}, {3, 2, 1}}, 0},
                            {{{1, 2, 0}, {3, 3, 1}}, 0},
                            {{{0, 1, 0}, {1, 3, 1}}, 0},
                            {{{1, 1, 0}, {2, 2, 1}}, 0}};
    auto g = recoverSupport(f);
    Box cover{{0, 0, 0}, {3, 3, 1}};
    CHECK(g.size() == 1 && g[0].support == cover);
    f.back().source = 1;
    CHECK(recoverSupport(f).size() == 5);
    f.push_back(f.back());
    fails([&] { recoverSupport(f); });
}
// Dense 8^3 oracle with independently sampled provenance, owner and temperature.
// Restrict random boxes to full support. Cool by an analytically known fraction.
void oracle(SolidGeometry provider) {
    constexpr Box a{{0, 0, 0}, {.5, 1, 1}}, b{{.5, 0, 0}, {1, 1, 1}};
    MaterialCheckpoint run{
        MaterialAssembly(provider, 1, {}, {{a, 2, 10, 0, 80}, {b, 4, 20, 0, 30}}, 20), 0, {}};
    auto &m = run.material;
    m.refine(1, {{0, 0, 0}, {1, 1, 1}}, .25);
    auto retained = run;
    auto original = run.encode();
    std::array<DomainId, 512> owner;
    std::array<double, 512> temperature;
    owner.fill(1);
    for (int i = 0; i < 512; i++)
        temperature[i] = i % 8 < 4 ? 80 : 30;
    auto verify = [&] {
        auto before = run.encode();
        double energy = 0;
        for (int i = 0; i < 512; i++) {
            Vec p{(i % 8 + .5) / 8, (i / 8 % 8 + .5) / 8, (i / 64 + .5) / 8};
            auto &part = m.part(owner[i]);
            auto r = part.body.field().sample(p);
            CHECK(r && part.fragments[r->value.material].source == size_t(i % 8 >= 4));
            CHECK(part.body.worldSample(part.body.pose().point(p)) == r);
            CHECK(near(part.body.degrees(r->value), temperature[i]));
            int n = bool(m.solid().body.field().sample(p));
            for (auto &[id, c] : m.pieces())
                n += bool(c.body.field().sample(p));
            CHECK(n == 1);
            energy += (temperature[i] - 20) * (i % 8 < 4 ? 20 : 80) / 512;
        }
        auto totals = m.solid().inventory();
        for (auto &[id, p] : m.pieces()) {
            CHECK(p.body.snapshot() == m.solid().body.snapshot());
            auto v = p.inventory();
            totals.volume += v.volume;
            totals.mass += v.mass;
            totals.capacity += v.capacity;
        }
        CHECK(near(totals.volume, 1) && near(totals.mass, 3) && near(totals.capacity, 50));
        CHECK(near(energy, m.budget().stored) && near(m.budget().residual(), 0));
        CHECK(run.encode() == before && retained.encode() == original);
    };
    std::mt19937 rng(1977);
    auto split = [&](DomainId source, int x, int y, int z, int w, int h, int d) {
        auto id = m.highWater() + 1;
        m.cutFrom(source, {{x / 8., y / 8., z / 8.}, {(x + w) / 8., (y + h) / 8., (z + d) / 8.}}, id);
        for (int i = x; i < x + w; i++)
            for (int j = y; j < y + h; j++)
                for (int k = z; k < z + d; k++) {
                    auto q = i + 8 * j + 64 * k;
                    CHECK(owner[q] == source);
                    owner[q] = id;
                }
        m.place(id, Rigid::rotation({1, 2, 3}, .34, {double(id) * 3, 2, 0}));
        verify();
        m.advance(id, {.25, 0, {}, 0, 1, 20});
        for (int i = 0; i < 512; i++)
            if (owner[i] == id)
                temperature[i] += (20 - temperature[i]) * .25;
        run.ticks++;
        verify();
    };
    auto join = [&](DomainId id) {
        m.join(id);
        for (auto &v : owner)
            if (v == id)
                v = 1;
        verify();
    };
    split(1, 2, 2, 2, 4, 4, 4);
    split(2, 3, 3, 3, 2, 2, 2);
    join(2);
    // Cross two source materials and prior seams while #3 stays away.
    split(1, 1, 1, 1, 6, 2, 6);
    join(3);
    join(4);
    for (int round = 0; round < 6; round++) {
        int made = 0;
        for (int attempt = 0; attempt < 200 && made < 6; attempt++) {
            int w = 1 + rng() % 3, h = 1 + rng() % 3, d = 1 + rng() % 3;
            int x = rng() % (9 - w), y = rng() % (9 - h), z = rng() % (9 - d);
            bool free = true;
            for (int i = x; i < x + w; i++)
                for (int j = y; j < y + h; j++)
                    for (int k = z; k < z + d; k++)
                        free &= owner[i + 8 * j + 64 * k] == 1;
            if (free) {
                split(1, x, y, z, w, h, d);
                made++;
            }
        }
        CHECK(made == 6);
        std::vector<DomainId> order;
        for (auto &[id, p] : m.pieces())
            order.push_back(id);
        std::shuffle(order.begin(), order.end(), rng);
        auto control = run;
        run = MaterialCheckpoint::decode(run.encode());
        for (auto id : order) {
            join(id);
            control.material.join(id);
            CHECK(control.encode() == run.encode());
        }
        CHECK(m.solid().fragments.size() == 2 && m.solid().body.field().regions.size() <= 512);
    }
    CHECK(m.highWater() == 40);
    verify();
}
void rollback() {
    MaterialCheckpoint original{
        MaterialAssembly(SolidGeometry::grid, 1, {}, {{{{0, 0, 0}, {1, 1, 1}}, 1, 1, 0, 20}}, 20), 0, {}};
    auto &m = original.material;
    Box b{{0, 0, 0}, {.5, .5, .5}};
    for (auto limits : {EditBudget{1}, EditBudget{2, 1}, EditBudget{2, 8, 1}, EditBudget{2, 8, 8, 1}}) {
        auto before = original.encode();
        fails([&] { m.cutFrom(1, b, 2, nullptr, limits); });
        CHECK(before == original.encode());
    }
    m.cut(b, 2);
    m.place(2, Rigid{{2, 0, 0}});
    m.cutFrom(2, {{0, 0, 0}, {.25, .5, .5}}, 3);
    m.place(3, Rigid{{4, 0, 0}});
    auto before = original.encode();
    fails([&] { m.place(3, Rigid{{2.25, 0, 0}}); });
    fails([&] { m.cutFrom(1, b, 4); });
    fails([&] { m.join(3, nullptr, {2, 3, 1}); });
    CHECK(before == original.encode());
    m.join(2);
    m.join(3);
    CHECK(m.solid().fragments.size() == 1 && m.solid().body.field().regions.size() > 1);
    m.compact(1);
    CHECK(m.solid().body.field().regions.size() == 1);
}
// The return stride of 7 is coprime to each tested piece count (5, 17, 31).
void bench(double side, int holes) {
    Box b{{0, 0, 0}, {side, side, side}};
    MaterialCheckpoint state{MaterialAssembly(SolidGeometry::grid, 1, {}, {{b, 1, 1000, 0, 20}}, 20), 0, {}};
    auto &m = state.material;
    std::vector<double> times[4];
    auto timed = [&](int kind, auto operation) {
        auto start = Clock::now();
        operation();
        times[kind].push_back(std::chrono::duration<double, std::micro>(Clock::now() - start).count());
    };
    size_t peak = 0;
    size_t recovered = 0;
    TransferWork work;
    for (int round = 0; round < 12; round++) {
        auto first = m.highWater() + 1;
        for (int i = 0; i < holes; i++) {
            double x = .5 + (i % 4), z = .5 + (i / 4);
            Box hole{{x, .5, z}, {x + .25, 1, z + .25}};
            timed(0, [&] { m.cut(hole, first + i, &work); });
            peak = std::max(peak, work.stagingBytes);
            m.advance(first + i, {.1, 10, hole, 0});
        }
        if (round == 5) {
            auto bytes = state.encode();
            size_t boxes = 0, regions = 0, active = 0, history = 0;
            auto count = [&](const SolidPart &p) {
                boxes += p.fragments.size();
                regions += p.body.field().regions.size();
                active += p.body.field().active();
                history += p.body.journal().records().size();
            };
            count(m.solid());
            for (auto &[id, p] : m.pieces())
                count(p);
            std::cout << "side " << side << " cells " << alignedBox(b).count() << " domains "
                      << m.pieces().size() + 1 << " boxes " << boxes << " regions " << regions << " active "
                      << active << " history " << history << " bytes " << bytes.size();
            state = MaterialCheckpoint::decode(bytes);
        }
        timed(3, [&] { m.cutFrom(first, {{.5, .5, .5}, {.75, .75, .75}}, first + holes, &work); });
        peak = std::max(peak, work.stagingBytes);
        for (int i = 0; i <= holes; i++) {
            timed(1, [&] { m.join(first + ((7 * i) % (holes + 1)), &work); });
            peak = std::max(peak, work.stagingBytes);
        }
        CHECK(m.pieces().empty() && m.solid().fragments.size() == 1 &&
              near(m.budget().stored, holes * (round + 1)));
        timed(2, [&] { m.compact(1); });
        if (!round)
            recovered = m.solid().body.field().regions.size();
        CHECK(recovered > 1 && recovered == m.solid().body.field().regions.size());
    }
    std::cout << " recovered regions " << m.solid().body.field().regions.size() << " staging " << peak;
    for (auto &v : times) {
        std::sort(v.begin(), v.end());
        std::cout << " us " << v[v.size() / 2] << "/" << v[size_t(std::ceil(.95 * v.size())) - 1] << "/"
                  << v.back();
    }
    std::cout << std::endl;
}
} // namespace
int main() {
    tiling();
    rollback();
    oracle(SolidGeometry::grid);
    oracle(SolidGeometry::mesh);
    for (double side : {8, 16, 32})
        bench(side, 16);
    bench(16, 4);
    bench(16, 30);
}
