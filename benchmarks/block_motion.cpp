#include "block_motion.hpp"
#include <chrono>
#include <cstdio>
using namespace spatial;
using namespace spatial::mechanics;

namespace {
using Clock=std::chrono::steady_clock;
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
constexpr double h=1./64;
enum Mode { solve, poll, indexed };
void check(bool ok) {
    if(!ok) throw std::runtime_error("block population mismatch");
}
void trial(unsigned total,unsigned changes,unsigned repeat) {
    Block base{{0,.1,0},{.2,.2,.2},500};
    Block top=base;top.centre.y=.3;
    Block floor{{0,-.1,0},{1,.2,1},700,{},{},true};
    BlockRig start(std::array{base,top,floor});
    std::vector<save::Bytes> expected;
    for(auto mode:{solve,poll,indexed}) {
        auto t=Clock::now();
        std::vector<BlockRig> rigs(total,start);
        double setup=us(t);
        t=Clock::now();
        for(auto &r:rigs) {r.advance(h);check(r.resting());}
        double settle=us(t);
        std::array<double,64> times;
        unsigned long long solves=0,rows=0,pairs=0;
        // Same source events in each variant. The active list is known
        // directly from the edits. Verify each recipient is at rest again.
        for(unsigned tick=1;tick<=times.size();++tick) {
            t=Clock::now();
            unsigned first=(tick*7919u)%total;
            for(unsigned j=0;j<changes;++j) {
                auto &r=rigs[(first+j)%total];
                if(mode==indexed) r.restUntil(tick*h);
                auto b=r.bodies()[1];
                b.force.y=b.force.y?0:-10;
                r.replace(1,b);
            }
            auto step=[&](BlockRig &r) {
                if(mode==solve && r.resting()) r.replace(1,r.bodies()[1]);
                auto s=r.advance(h);
                check(r.resting());
                solves+=!s.retained;
                rows+=s.rows;pairs+=s.pairs;
            };
            if(mode==indexed) {
                for(unsigned j=0;j<changes;++j) step(rigs[(first+j)%total]);
            } else for(auto &r:rigs) step(r);
            times[tick-1]=us(t);
        }
        t=Clock::now();
        double load=0;
        for(auto &r:rigs) {
            if(mode==indexed) r.restUntil(65*h);
            load+=r.load(2).carried;
        }
        double read=us(t);
        t=Clock::now();
        size_t bytes=0;
        for(unsigned i=0;i<total;++i) {
            auto &r=rigs[i];
            check(std::abs(r.load(2).carried-(8*9.81-r.bodies()[1].force.y))<1e-9);
            auto data=r.checkpoint();
            bytes+=data.size();
            if(mode==solve) expected.push_back(std::move(data));
            else check(data==expected[i]);
        }
        double audit=us(t);
        check(solves==64*(mode==solve?total:changes));
        std::sort(times.begin(),times.end());
        double mean=0;for(double d:times) mean+=d/64;
        if(repeat) std::printf("%u,%u,%u,%s,%zu,%zu,%.3f,%.3f,%.4f,%.4f,%.4f,%.4f,%llu,%llu,%llu,%.3f,%.3f,%.6f\n",
            total,changes,repeat,mode==solve?"solve":mode==poll?"poll":"indexed",
            rigs.capacity()*sizeof(BlockRig),bytes,setup,settle,mean,(times[31]+times[32])/2,times[60],times[63],
            solves,pairs,rows,read,audit,load);
    }
}
}
int main() {
    std::puts("islands,edits_per_tick,repeat,mode,owner_bytes,save_bytes,setup_us,settle_us,mean_us,median_us,p95_us,max_us,solves,pairs,rows,read_us,audit_us,total_floor_N");
    trial(100,2,0);
    for(unsigned n:{100,1000,10000}) for(unsigned k:{1,10})
        for(unsigned rep=1;rep<=3;++rep) trial(n,k,rep);
}
