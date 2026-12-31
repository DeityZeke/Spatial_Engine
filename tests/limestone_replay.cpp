#include "terrain.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using examples::RockSite;
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok)throw std::runtime_error("limestone replay line "+std::to_string(line.line()));
}
void near(double a,double b) {
    check(std::abs(a-b)<1.e-10*(1.+std::abs(b)));
}
void witness(const RockSite &s,const RockSite &initial) {
    auto whole=initial.retained(),kept=s.retained(),cut=s.stock();
    near(kept.mass+cut.mass,whole.mass);
    near(kept.volume+cut.volume,whole.volume);
    near(kept.energy+cut.energy,whole.energy);
    near(cut.mass,s.cut()?650:0);
    near(s.water().kg+s.tail().kg,initial.water().kg+initial.tail().kg);
    near(s.water().joules+s.tail().joules,initial.water().joules+initial.tail().joules);
    // Cross the lip away from the central seam. Test the actual triangles
    // independently of occupancy and the hydraulic sill.
    Vec witness{.05,.85,.94};
    check(s.sample(witness)==(s.cut()?Rock::air:Rock::limestone));
    auto pick=s.scene().first({witness.x,1.5,witness.z},{0,-1,0},2.);
    check(pick.complete && pick.closestKnown && (pick.closestKnown->metres>.65)==s.cut());
    near(s.sill(),s.cut()?.5:1.);
    check(s.scene().first({.1,2.,6.},{0,1,0},6.).closestKnown.has_value());
}
void replay(const save::Bytes &input,bool high) {
    Walker w;
    auto t=Terrain::restore(input,w);
    check(t.checkpoint(w)==input);
    if(t.limestone) {
        check(t.limestonePaused && t.limestone->cut() && t.uplands->crown->wetCount());
        witness(*t.limestone,RockSite(false));
    }
    t.limestone.emplace(high);
    auto &s=*t.limestone;
    auto initial=s;
    t.limestonePaused=false;
    witness(s,initial);
    check(s.edit(s.revision(),true));
    for(int tick=0;tick<20;tick++)t.advance(true);
    check(high?s.discharge()<0:s.discharge()>0);
    witness(s,initial);
    auto saved=t.checkpoint(w);
    Walker eye;
    auto copy=Terrain::restore(saved,eye);
    check(copy.checkpoint(eye)==saved && !copy.limestonePaused);
    for(unsigned pos:{4u,12u,unsigned(saved.size()-12)}) {
        records::Writer changed{saved};
        changed.data.resize(saved.size()-4);
        changed.data[pos]^=0x40;
        records::seal(changed);
        try {copy=Terrain::restore(changed.data,eye);check(false);}
        catch(const std::invalid_argument &) {}
        check(copy.checkpoint(eye)==saved);
    }
    auto &r=*copy.limestone;
    for(int tick=0;tick<180;++tick) {
        if(tick==40 || tick==100) {
            check(s.edit(s.revision(),tick==100) && r.edit(r.revision(),tick==100));
            witness(r,initial);
        }
        t.advance(true);copy.advance(true);
        check(s.checkpoint()==r.checkpoint());
    }
    check(copy.checkpoint(eye)==t.checkpoint(w));
    auto frozen=s.checkpoint();
    t.limestonePaused=true;
    auto paused=t.checkpoint(w);
    copy=Terrain::restore(paused,eye);
    copy.advance(true);
    check(copy.limestonePaused && copy.limestone->checkpoint()==frozen);
    std::cout<<input.size()<<" bytes, high tail "<<high<<" resumed "<<saved.size()
             <<" bytes, tail kg "<<s.tail().kg<<'\n';
}
}
int main(int argc,char **argv) try {
    Terrain t;
    Walker w;
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(w,6);
    for(bool high:{false,true}) {
        replay(t.checkpoint(w),high);
        for(int i=1;i<argc;++i)replay(save::read(argv[i]),high);
    }
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
