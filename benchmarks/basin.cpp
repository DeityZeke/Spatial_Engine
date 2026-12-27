#include "basin.hpp"
#include <chrono>
#include <cstdio>
#include <numeric>

using namespace spatial;
namespace {
using Clock = std::chrono::steady_clock;
void check(bool ok) {
    if (!ok)
        throw std::runtime_error("settled basin control failed");
}

// Direct integration in ascending floor order, without a stored curve.
double scan(std::span<const Box> sorted, double m3) {
    double y = sorted.front().lo.y, area = 0;
    for (auto [lo,hi] : sorted) {
        double increment = (lo.y - y) * area;
        if (m3 < increment)
            return y + m3 / area;
        m3 -= increment;
        y = lo.y;
        area += (hi.x - lo.x) * (hi.z - lo.z);
    }
    return y + m3 / area;
}

struct Fixture {
    size_t n, residents;
    double rim;
    std::vector<Box> geometry;
    std::vector<SettledBasin> lakes;
    double levelError{}, pressureError{}, massError{}, energyError{};
    Fixture(size_t count, size_t owners, double height) : n(count), residents(owners), rim(height) {
        for (size_t i = 0; i < n; ++i)
            geometry.push_back({{i*128./n,i*8./n,0},{(i+1)*128./n,rim,128}});
        lakes.reserve(residents);
        for (size_t i = 0; i < residents; ++i) {
            lakes.emplace_back(geometry);
            auto &basin = lakes.back();
            double kg = basin.capacityKg();
            Liquid inlet{kg,kg * 20 * WaterPool::specificHeat};
            basin.pour(inlet);
            check(inlet.kg == 0);
        }
    }

    // A complete reversible cycle. Capture the displaced liquid, restore
    // the old bed and put the displaced batch back into its original owner.
    double edit(SettledBasin &lake) const {
        Liquid spill;
        double y = geometry.back().lo.y;
        lake.setFloor(n-1,y+.5,spill);
        double kg = spill.kg;
        lake.setFloor(n-1,y,spill);
        lake.pour(spill);
        check(spill.kg == 0);
        return kg;
    }

    void validate() {
        auto &lake = lakes.front();
        auto original = lake.inventory();
        Liquid buffer;
        for (int i = 0; i <= 256; ++i) {
            double kg = original.kg * i / 256;
            lake.drain(original.kg - kg,buffer);
            double h = scan(geometry,kg / 1000);
            levelError = std::max(levelError,std::abs(lake.level()-h));
            auto lo = geometry[i%n].lo;
            auto p = *lake.sample(lo);
            pressureError = std::max(pressureError,std::abs(p.gaugePa-9810*std::max(0.,h-lo.y)));
            lake.pour(buffer);
            check(buffer.kg == 0);
        }
        check(edit(lake) == 128.*128*500/n);
        check(levelError < 1e-9 && pressureError < 1e-6);
    }

    template<class Action>
    void run(const char *name, size_t repeat, Action action) {
        auto initial = lakes.front().inventory();
        std::array<double,101> timings;
        double checksum = 0;
        for (int block = -4; block < int(timings.size()); ++block) {
            auto start = Clock::now();
            for (size_t i = 0; i < repeat; ++i)
                checksum += action(i);
            auto elapsed = std::chrono::duration<double,std::nano>(Clock::now()-start).count();
            if (block >= 0)
                timings[block] = elapsed / repeat;
        }
        auto final = lakes.front().inventory();
        massError = std::abs(final.kg - initial.kg);
        energyError = std::abs(final.joules - initial.joules);
        check(massError < 1e-7 && energyError < 1e-4 && std::isfinite(checksum));
        std::sort(timings.begin(),timings.end());
        double mean = std::accumulate(timings.begin(),timings.end(),0.) / timings.size();
        std::printf("%s,%zu,%.0f,%zu,%zu,%.9g,%zu,%zu,%zu,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.17g\n",
                    name,n,rim,residents,lakes.front().bands(),initial.kg/1000,
                    lakes.front().storageBytes()*residents,timings.size(),repeat,mean,
                    timings[50],timings[95],timings[99],timings[100],
                    levelError,pressureError,massError,energyError,checksum);
    }

    void measure() {
        validate();
        auto &lake = lakes.front();
        if (residents == 1) {
            run("build",1,[&](size_t){ return SettledBasin(geometry).capacityKg(); });
            run("point",512,[&](size_t i){ return lake.sample(geometry[i%n].lo)->gaugePa; });
            // Both variants perform the same debit and credit per observation.
            for (bool direct : {true,false}) {
                run(direct ? "scan" : "curve",256,[&](size_t i) {
                    Liquid buffer;
                    lake.drain(lake.capacityKg() * ((i*113)%256) / 256,buffer);
                    double h = direct ? scan(geometry,lake.inventory().kg/1000) : lake.level();
                    lake.pour(buffer);
                    return h;
                });
            }
        }
        run("edit",n <= 8 ? 16 : 1,[&](size_t){ return edit(lake); });
    }
};
} // namespace

int main() {
    std::puts("operation,columns,rim_m,residents,bands,m3_per_owner,owner_bytes,blocks,ops_per_block,"
              "mean_ns,median_ns,p95_ns,p99_ns,max_ns,max_level_error_m,max_pressure_error_Pa,"
              "mass_drift_kg,heat_drift_J,checksum");
    for (size_t n : {1,8,64,512})
        Fixture(n,1,16).measure();
    Fixture(8,1,16384).measure();
    for (size_t resident : {100,10000})
        Fixture(8,resident,16).measure();
}
