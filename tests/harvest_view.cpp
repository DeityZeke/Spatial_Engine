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
    unsigned strokes=0;
    double elapsed=0.;
    for(unsigned kind=0;kind<forest::reed;++kind) {
        check(grove->focus[kind]>=0);
        unsigned i=grove->focus[kind];
        auto &tree=grove->trees[i];
        t.visitScenic(w,HarvestTool::approach(t,tree),.65);
        auto aim=HarvestTool::pick(t,*grove,w);
        check(aim && aim->index==i && aim->side==0);
        axe.inspect(t,*grove,i);
        check(axe.lee>=.8 && axe.lee<4.);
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
            std::cout<<forest::names[kind]<<" "<<stage<<" "<<axe.lee<<" m/s\n";
        }
        check(axe.lee==4.);
        axe.pending.clear();
        axe.strike(t,w);
        check(axe.pending.empty() && t.timber.revision()==strokes);
        w.eye=w.eye-w.forward()*5.;
        auto far=HarvestTool::pick(t,*grove,w);
        check(!far || far->index!=i);
    }
    std::cout<<"Accepted "<<strokes<<" strokes, mean aim + cut + probe "
             <<elapsed/strokes<<" us, 4 device bytes each\n";
}
