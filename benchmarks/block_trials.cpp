#include "block_lab.hpp"
#include <chrono>
#include <cstdio>

using namespace clearing;
using Clock=std::chrono::steady_clock;

int main() {
    std::puts("kit,hz,repeat,x1_m,y1_m,x2_m,y2_m,force_work_J,impact_loss_J,sliding_loss_J,numerical_J,sum_abs_residual_J,pairs,rows,iterations,active_ticks,active_us_per_call,mean_us_per_frame,peak_us_per_frame");
    for(unsigned kit=1;kit<=9;++kit) for(unsigned rate:{60,480}) for(int rep=0;rep<=3;++rep) {
        auto rig=BlockLab(kit).body();
        double work=0,impact=0,sliding=0,residual=0,absolute=0,elapsed=0,peak=0,active=0;
        unsigned pairs=0,rows=0,iterations=0,ticks=0;
        for(int frame=0;frame<240;++frame) {
            if(kit==5 && frame==60) {
                auto shelf=rig.bodies().back();
                shelf.centre.z=.85;
                rig.replace(unsigned(rig.bodies().size()-1),shelf);
            }
            auto begin=Clock::now();
            for(unsigned n=0;n<rate/60;++n) {
                auto start=Clock::now();
                auto s=rig.advance(1./rate);
                if(!s.retained) {
                    ++ticks;
                    active+=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
                }
                pairs+=s.pairs;rows+=s.rows;iterations+=s.iterations;
                work+=s.work;impact+=s.impactLoss;sliding+=s.slidingLoss;
                residual+=s.residual;absolute+=std::abs(s.residual);
            }
            auto cost=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
            peak=std::max(peak,cost);elapsed+=cost;
        }
        if(!rep) continue;
        auto a=rig.bodies()[0].centre,b=kit==2?Vec{}:rig.bodies()[1].centre;
        std::printf("%u,%u,%d,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%u,%u,%u,%u,%.4f,%.4f,%.4f\n",
                   kit,rate,rep,a.x,a.y,b.x,b.y,work,impact,sliding,residual,absolute,pairs,rows,
                   iterations,ticks,active/ticks,elapsed/240,peak);
    }
}
