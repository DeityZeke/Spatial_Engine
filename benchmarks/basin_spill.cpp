#include "basin_spill.hpp"
#include <chrono>
#include <cstdio>

using namespace spatial;
namespace {
using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void check(bool ok) {
    if (!ok) throw std::runtime_error("basin spill comparison failed");
}
struct History {
    save::Bytes resting,finished;
};
double audit(const BasinSpill &owner,const SettledBasin &donor,unsigned n) {
    Liquid total=donor.inventory();
    for (unsigned i=0; i<n*n; ++i) total.add(owner.tile(i).water);
    check(std::abs(total.joules-8*20*WaterPool::specificHeat)<1e-6 && std::abs(total.kg-8)<1e-10);
    return std::abs(total.kg-8);
}
History run(unsigned n,bool flat,bool condense,unsigned trial) {
    auto start=Clock::now();
    SettledBasin donor({{{0,2,0},{.25,3,.25}}});
    Liquid batch{8,8*20*WaterPool::specificHeat};
    donor.pour(batch);
    auto make=[&]{
        std::vector<double> bed(n*n,flat ? 0. : .3);
        bed[0]=bed[1]=bed[n]=bed[n+1]=0.;
        return SpillField(n,n,.25,1,bed,{n+1,1.5,.04,.01,{},false});
    };
    BasinSpill owner(make());
    owner.feed(donor,4);
    double setup=elapsed(start);
    auto settleFlow=[&]{
        unsigned i=0;
        while (!owner.resting() && i<2000) {
            owner.advance();
            ++i;
        }
        check(owner.resting());
        return i;
    };
    start=Clock::now();
    unsigned first=settleFlow();
    double flow1=elapsed(start);
    auto detail=owner.storageBytes();
    BasinSpill::Report report{BasinSpill::Result::unchanged};
    start=Clock::now();
    if (condense) report=owner.settle();
    double qualify=condense ? elapsed(start) : 0;
    check(owner.compact()==(condense && !flat));
    if (flat && condense) check(report.result==BasinSpill::Result::head);
    auto resident=owner.storageBytes();

    start=Clock::now();
    for (int i=0; i<1200; ++i) owner.advance();
    double idle=elapsed(start);
    start=Clock::now();
    auto image=owner.checkpoint();
    double encode=elapsed(start);
    auto error=audit(owner,donor,n);

    start=Clock::now();
    owner.feed(donor,4);
    owner.activate().setFloor(2,flat ? .0001 : 0.);
    double wake=elapsed(start);
    start=Clock::now();
    unsigned second=settleFlow();
    double flow2=elapsed(start);
    auto end=owner.checkpoint();
    error=std::max(error,audit(owner,donor,n));
    check(!donor.inventory().kg && owner.tile(2).water.kg>0);
    if (trial) {
        auto mode=!condense?"always_W2":flat?"rejected":"retained";
        std::printf("%s,%u,%s,%u,%u,%u,%u,%.10g,%.10g,%zu,%zu,%zu,%.10g,"
                    "%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
                    flat?"flat":"pond",n,mode,trial,first,second,report.runs,
                    report.maxDepthError,report.absoluteKg,detail,resident,image.size(),error,
                    setup,flow1,qualify,idle,encode,wake,flow2,setup+flow1+qualify+idle+encode+wake+flow2);
    }
    return {std::move(image),std::move(end)};
}
} // namespace
int main() {
    std::puts("case,side,method,trial,first_ticks,second_ticks,runs,projection_max_depth_m,"
              "projection_abs_kg,W2_bytes,rest_bytes,save_bytes,max_kg_error,setup_us,first_flow_us,"
              "settle_us,idle_1200_us,save_us,wake_us,second_flow_us,total_us");
    for (unsigned n : {8u,16u,64u,256u}) {
        bool flat=n==8;
        for (unsigned i=0; i<=5; ++i) {
            auto a=run(n,flat,i%2,i);
            auto b=run(n,flat,!(i%2),i);
            check(a.resting==b.resting && a.finished==b.finished);
        }
    }
}
