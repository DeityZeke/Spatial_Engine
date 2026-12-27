#include "basin.hpp"
#include <limits>
#include <source_location>
#include <string>

using namespace spatial;
namespace {
void check(bool ok, std::source_location loc = std::source_location::current()) {
    if (!ok)
        throw std::runtime_error("settled basin check failed at " + std::to_string(loc.line()));
}
void near(double a, double b, std::source_location loc = std::source_location::current()) {
    check(std::abs(a - b) <= 1e-11 * std::max(1.,std::abs(b)),loc);
}
void reject(auto action) {
    try { action(); } catch (const std::invalid_argument &) { return; }
    check(false);
}
Liquid batch(double kg, double c = 20) {
    return {kg,kg * c * WaterPool::specificHeat};
}

// Independent one-metre lattice oracle for the integer fixtures. Count
// occupied unit cells by layer, with a partial final fill in that layer.
void compare(const std::vector<Box> &columns) {
    std::array<int,5> count{};
    for (int y = 0; y < 5; ++y)
        for (int x = 0; x < 12; ++x)
            for (int z = 0; z < 10; ++z)
                for (auto b : columns)
                    if (b.contains({x+.5,y+.5,z+.5}))
                        ++count[y];
    SettledBasin basin(columns);
    double volume = 0;
    for (int y = 0; y < 5; ++y) {
        for (int fraction = 0; fraction < 8; ++fraction) {
            double h = y + fraction / 8.;
            double m3 = volume + count[y] * (fraction / 8.);
            auto add = batch(1000 * m3 - basin.inventory().kg);
            basin.pour(add);
            near(add.kg,0);
            near(basin.volumeBelow(h),m3);
            near(basin.level(),h);
            for (int j = 0; j < 5; ++j)
                for (int x = 0; x < 12; ++x)
                    for (int z = 0; z < 10; ++z) {
                        Vec p{x+.5,j+.5,z+.5};
                        auto observed = basin.sample(p);
                        bool inside = false;
                        for (auto b : columns)
                            inside |= b.contains(p);
                        check(inside == observed.has_value());
                        if (inside) {
                            double depth = std::max(0.,h - j - .5);
                            near(observed->depth,depth);
                            near(observed->gaugePa,9810 * depth);
                        }
                    }
        }
        volume += count[y];
    }
    near(basin.capacityKg(),1000 * volume);
    Liquid receiver;
    basin.drain(basin.inventory().kg,receiver);
    near(basin.level(),0);
    near(basin.inventory().joules,0);
}
} // namespace

int main() {
    // S-07. Free areas 20, 40, 80, 100, 120 m². Input order is arbitrary.
    std::vector<Box> tank{{{4,2,0},{8,5,10}},{{0,0,0},{2,5,10}},{{8,3,0},{10,5,10}},
                          {{2,1,0},{4,5,10}},{{10,4,0},{12,5,10}}};
    compare(tank);
    compare({{{0,0,0},{3,5,1}},{{0,0,1},{1,5,4}}}); // L
    compare({{{0,0,0},{1,5,1}}});
    SettledBasin reservoir(tank);
    auto water = batch(100000);
    reservoir.pour(water);
    auto stored = reservoir.inventory();
    near(reservoir.capacityKg(),360000);
    near(reservoir.level(),2.5);
    near(reservoir.sample({2,1.5,4})->gaugePa,9810);
    near(reservoir.sample({4,2.5,4})->depth,0);
    check(!reservoir.sample({4,1.5,4}) && !reservoir.sample({0,5,0}));
    near(reservoir.volumeBelow(-1),0);
    near(reservoir.volumeBelow(8),360);

    // F-18. Rebuild the curve from the same geometry and inventory.
    Liquid overflow;
    reservoir.setFloor(0,2,overflow);
    near(reservoir.inventory().kg,stored.kg);
    near(reservoir.inventory().joules,stored.joules);
    near(overflow.kg,0);
    near(reservoir.level(),2.5);

    // S-08. A ridge separates two pools. The only open crest is at Y=1.
    // Route only the batch above crest into the downstream owner.
    SettledBasin left({{{0,0,0},{1,1,1}}}), right({{{2,-1,0},{3,1,1}}},4);
    for (double kg : {900.,100.,250.}) {
        auto rain = batch(kg);
        left.pour(rain);
        if (kg != 250) {
            near(right.level(),-1);
            near(rain.kg,0);
        } else {
            near(rain.kg,250);
        }
        right.pour(rain);
        near(rain.kg,0);
    }
    near(left.level(),1);
    near(right.level(),-.75);
    near(right.sample({2,-1,0})->gaugePa,1000);
    near(left.inventory().joules + right.inventory().joules,batch(1250).joules);

    // Warm inlet, cold inlet, rising bed, excavation, withdrawal.
    SettledBasin terrace({{{0,0,0},{1,2,1}},{{1,1,0},{2,2,1}}});
    auto hot = batch(1500,60), cold = batch(1500,0);
    terrace.pour(hot);
    terrace.pour(cold);
    near(terrace.level(),2);
    Liquid spill = batch(10,5);
    terrace.setFloor(1,1.5,spill);
    near(spill.kg,510);
    near(spill.joules,batch(10,5).joules + batch(500,30).joules);
    near(terrace.level(),2);
    terrace.setFloor(1,0,spill);
    near(terrace.level(),1.25);
    check(terrace.bands() == 1);
    terrace.drain(300,spill);
    near(terrace.level(),1.1);
    near(spill.kg + terrace.inventory().kg,3010);
    near(spill.joules + terrace.inventory().joules,batch(10,5).joules + batch(1500,60).joules);

    // Invalid topology, overlapping siblings, interrupted transfer or
    // invalid receiver cannot publish any portion of the operation.
    auto invalid = std::numeric_limits<double>::quiet_NaN();
    reject([]{ SettledBasin({}); });
    reject([&]{ SettledBasin(tank,0); });
    reject([]{ SettledBasin({{{0,0,0},{1,1,1}},{{1,0,1},{2,1,2}}}); });
    reject([]{ SettledBasin({{{0,0,0},{1,1,2}},{{1,0,0},{2,1,2}},{{1,0,1},{3,1,2}}}); });
    reject([]{ SettledBasin({{{0,0,0},{1,3,1}},{{1,1,0},{2,3,1}},{{2,0,0},{3,3,1}}}); });
    reject([]{ SettledBasin({{{0,0,0},{1,1,1}},{{1,0,0},{2,2,1}}}); });
    reject([&]{ reservoir.setFloor(3,3,overflow); }); // creates a second pool
    reject([&]{ reservoir.setFloor(0,5,overflow); });
    reject([&]{ reservoir.setFloor(9,0,overflow); });
    reject([&]{ reservoir.drain(stored.kg + 1,overflow); });
    reject([&]{ reservoir.drain(-1,overflow); });
    Liquid bad{1,invalid};
    reject([&]{ reservoir.pour(bad); });
    reject([&]{ reservoir.setFloor(1,1,bad); });
    reject([&]{ reservoir.drain(10,bad); });
    reject([&]{ reservoir.sample({invalid,0,0}); });
    near(overflow.kg,0);
    near(reservoir.inventory().kg,stored.kg);
    near(reservoir.inventory().joules,stored.joules);
    near(reservoir.level(),2.5);
    near(reservoir.capacityKg(),360000);

    // An unresolved transfer must leave both inventories alone.
    auto trace = batch(1e-18);
    reject([&]{ reservoir.pour(trace); });
    reject([&]{ reservoir.drain(1e-18,overflow); });
    check(trace.kg == 1e-18 && overflow.kg == 0 && reservoir.inventory().kg == stored.kg);
    auto drops = batch(360000.1);
    reservoir.pour(drops);
    check(reservoir.level() == 5 && reservoir.inventory().kg == reservoir.capacityKg());
    near(drops.kg + reservoir.inventory().kg,360000.1 + stored.kg);

    // Repeated mixed-temperature fills, slight floor changes and withdrawals.
    SettledBasin pond({{{0,-.2,0},{1,.5,1}},{{1,.1,0},{2,.5,1}}});
    Liquid total, collected;
    for (int i = 0; i < 1000; ++i) {
        auto incoming = batch(2.7,i % 80);
        total.add(incoming);
        pond.pour(incoming);
        collected.add(incoming);
        pond.setFloor(1,i%2 ? .12 : .08,collected);
        pond.drain(.8,collected);
        near(pond.inventory().kg + collected.kg,total.kg);
        near(pond.inventory().joules + collected.joules,total.joules);
        near(pond.volumeBelow(pond.level()) * 1000,pond.inventory().kg);
    }
}
