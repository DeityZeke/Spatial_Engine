#include "harvest_view.hpp"
#include <chrono>
#include <iostream>
#include <source_location>
using namespace clearing;

namespace {
void check(bool ok,std::source_location where=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Harvest view check line "+std::to_string(where.line()));
}
}
int main() {
    using Clock=std::chrono::steady_clock;
    Terrain t;
    t.populate(true,true,3701,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    auto grove=t.stand();
    auto packet=grove->publish();
    Walker w;
    HarvestTool axe;
    unsigned strokes=0,bucks=0,ticks=0;
    double elapsed=0.,logTime=0.,probeTime=0.;
    for(unsigned kind=0;kind<forest::reed;++kind) {
        check(grove->focus[kind]>=0);
        unsigned i=grove->focus[kind];
        auto &tree=grove->trees[i];
        auto key=Harvest::id(t.world().regionSeed(),tree);
        std::cout<<forest::names[kind]<<std::endl;
        auto approach=[&](bool log) {
            t.visitScenic(w,HarvestTool::approach(t,tree),.65);
            auto aim=HarvestTool::pick(t,*grove,w);
            check(aim && aim->index==i && aim->side==0 && aim->onLog==log);
            axe.inspect(t,*grove,i);
            check(axe.nearby(w.eye,tree));
        };
        approach(false);
        check(!axe.log && axe.lee>=.8 && axe.lee<4.);
        auto offset=grove->speciesWord(i);
        check(packet.at(offset)==kind && packet.at(offset+1)==tree.variation);
        for(unsigned stage=1;stage<=4;++stage) {
            double before=axe.stock;
            auto start=Clock::now();
            axe.strike(t,w);
            elapsed+=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
            check(axe.selected==i && axe.cut.stage==stage && axe.stock>before);
            check(axe.pending.size()==1 && t.timber.revision()==++strokes);
            unsigned tag=axe.pending.at(offset);
            check((tag&255u)==kind && ((tag>>8)&7u)==stage && ((tag>>11)&3u)==0);
            check((tag>>13)==axe.cut.edge);
            std::cout<<"  "<<stage<<" "<<axe.lee<<" m/s\n";
        }
        check(axe.log && !axe.settled && axe.pieces==3 && axe.remaining>0.);
        double total=axe.stock+axe.remaining;
        axe.pending.clear();
        auto noCredit=[&] {
            double before=t.timber.stock();
            auto motion=t.timber.logRevision();
            axe.strike(t,w);
            check(axe.pending.empty() && t.timber.revision()==strokes);
            check(t.timber.stock()==before && t.timber.logRevision()==motion);
        };
        noCredit();
        auto original=w;
        Walker wide;
        t.visitScenic(wide,HarvestTool::approach(t,tree),.65);
        auto resume=[&](Walker camera) {
            HarvestTool other;
            other.resume(t,*grove,camera);
            check(other.selected==i && other.pieces==axe.pieces && other.settled==axe.settled);
            check(other.nearby(camera.eye,tree) && other.pending.empty());
        };
        resume(wide);
        w.eye=w.eye-w.forward()*5.;
        auto far=HarvestTool::pick(t,*grove,w);
        check(!far || far->index!=i);
        // Point at the detached trunk itself while airborne. A stump miss
        // alone would not establish the protection against mid-air credit.
        auto &flying=t.timber.logs().at(key);
        auto frame=flying.pose;
        auto p=(flying.grip.lo+flying.grip.hi)*.5;
        auto target=p;
        double best=1e9;
        for(unsigned y=flying.low;y<flying.high;++y)
        for(int x=64;x<96;++x)for(int z=64;z<96;++z) {
            Vec q=Vec{x-79.5,y-11.5,z-79.5}*tree.scale;
            double d=dot(q-p,q-p);
            if(d<best && Harvest::wood(tree.species,x,y,z)){target=q;best=d;}
        }
        p=target;
        t.visitScenic(w,{frame.point(p+Vec{2.,0.,0.}),frame.point(p),"airborne"},.1);
        auto aim=HarvestTool::pick(t,*grove,w);
        check(aim && aim->index==i && aim->onLog);
        noCredit();
        for(unsigned pieces=3;pieces;--pieces) {
            int wait=0;
            while(!axe.settled && ++wait<=1200) {
                t.timber.tick(t);
                auto start=Clock::now();
                axe.refresh(t,*grove);
                probeTime+=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
                ++ticks;
                check(axe.lee>=.8 && axe.lee<=4.0000001);
            }
            check(axe.settled && axe.pieces==pieces);
            if(pieces==3) {
                w=original;
                noCredit();
                resume(wide);
                std::cout<<"  landed "<<axe.lee<<" m/s in "<<wait<<" ticks"<<std::endl;
            }
            approach(true);
            resume(w);
            double before=axe.stock;
            auto start=Clock::now();
            axe.strike(t,w);
            logTime+=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
            ++bucks;
            check(axe.stock>before && axe.pieces==pieces-1 && !axe.settled);
            check(std::abs(axe.stock+axe.remaining-total)<1.e-9);
            check(axe.pending.empty() && t.timber.revision()==strokes);
        }
        check(!axe.log && !t.timber.logs().contains(key));
        check(axe.nearby(wide.eye,tree));
        resume(wide);
        w=original;
        noCredit();
    }
    std::cout<<"Accepted "<<strokes<<" standing strokes, mean aim + cut + probe "
             <<elapsed/strokes<<" us, 4 stem bytes each\n"
             <<bucks<<" settled cuts, mean aim + harvest + probe "<<logTime/bucks<<" us\n"
             <<ticks<<" motion updates, mean probe "<<probeTime/ticks<<" us\n";
}
