#include "valley.hpp"
#include <chrono>
#include <cstdio>
#include <string_view>

namespace {
using namespace spatial;
using spatial::examples::Valley;
using Clock=std::chrono::steady_clock;
double us(Clock::time_point begin) {
    return std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
}
void require(bool ok) {
    if(!ok) throw std::runtime_error("natural water benchmark validation");
}
void run(unsigned repeat) {
    auto start=Clock::now();
    Valley valley;
    double setup=us(start);
    auto &w=valley.water;
    for(auto [name,keys]:std::array<std::pair<const char *,std::string_view>,6>{{
        {"flow",""},{"dam","D"},{"release","D"},{"bypass","B"},{"ledge","L"},{"divert","LBAE"}
    }}) {
        start=Clock::now();
        for(char key:keys) valley.key(key);
        double intervention=us(start);
        std::array<double,1200> sample;
        double total=0,peakTransit=0,maxError=0,maxHeat=0;
        unsigned peakFlights=0,peakEdges=0;
        size_t peakBytes=0;
        for(auto &time:sample) {
            start=Clock::now();
            valley.advance();
            time=us(start);
            total+=time;
            peakBytes=std::max(peakBytes,w.storageBytes());
            peakFlights=std::max(peakFlights,unsigned(w.flights().size()));
            peakEdges=std::max(peakEdges,unsigned(w.flows().size()));
            peakTransit=std::max(peakTransit,w.transitM3());
            auto inv=w.inventory();
            double supplied=(w.addedM3()-w.removedM3())*1000;
            maxError=std::max(maxError,std::abs(inv.kg-supplied));
            maxHeat=std::max(maxHeat,std::abs(inv.joules-supplied*4180*12));
        }
        require(maxError<1e-5 && maxHeat<.01);
        start=Clock::now();
        auto bytes=valley.checkpoint();
        double encode=us(start);
        start=Clock::now();
        auto copy=Valley::restore(bytes);
        double decode=us(start);
        require(copy.checkpoint()==bytes);
        std::sort(sample.begin(),sample.end());
        if(repeat) std::printf("%s,%u,%.2f,%.6f,%.6f,%.6f,%u,%zu,%u,%u,%.9g,%.9g,%.9g,%zu,%zu,"
            "%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
            name,repeat,w.seconds(),w.m3(),w.level(valley.source),w.level(valley.lake),w.wet(),w.terraces(),
            peakEdges,peakFlights,peakTransit,maxError,maxHeat,peakBytes,bytes.size(),
            setup,intervention,total/sample.size(),sample[599],sample[1139],sample[1187],sample.back(),encode,decode);
    }
}
}
int main() {
    std::puts("trial,repeat,end_s,total_m3,upper_m,lower_m,wet,terraces,peak_edges,peak_packets,"
              "peak_transit_m3,error_kg,error_J,peak_B,save_B,setup_us,edit_us,mean_us,p50_us,p95_us,p99_us,max_us,encode_us,decode_us");
    for(unsigned repeat=0;repeat<=3;++repeat) run(repeat);
}
