#include "basin_view.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using namespace formations;
using C=Chamber;

void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("world chamber at "+std::to_string(at.line()));
}
void inspect(Terrain &t,int halves) {
    const auto &site=*t.basin();
    // Direct point reads at three depths through the wall, away from
    // the diagonal. Each pair straddles the expected plane.
    int count=0;
    for(double x:{.015625,.25,.484375})for(int i=0;i<16;++i)for(int j=0;j<16;++j)
        for(double u:{.25,.75}) {
            auto p=C::tool.lo+Vec{x,(i+u)/32.,(j+.5)/32.};
            bool air=halves==2 || (halves==1 && i+u>j+.5);
            check(t.materialAt(p)==(air?Rock::air:Rock::sand));
            count+=air;
        }
    check(count==halves*768);
    for(int step=0;step<=32;++step) {
        double depth=step/16.,h=std::clamp(depth-1.,0.,.5);
        t.survey->update(site,C::room.lo.y+depth);
        auto r=t.survey->reading.value();
        check(r.path.connected==(halves!=0));
        if(halves)check(r.path.spill==C::sill);
        check(r.capacity==depth*4 && r.room==8. && r.area==halves*.125 && r.channel==halves*.0625);
        check(r.below==(halves==2?.5*h:halves==1?.5*h*h:0.));
    }
}

void replay(std::string_view name,bool interrupt,const char *client=nullptr) {
    Terrain t;
    Walker w;
    t.visitChamber(w);
    auto mass=Strata::total(t.basin()->chips()).mass;
    // The optional file comes from an actual game after the second cut.
    // Its camera can differ. Require the complete district bytes to agree.
    for(int phase=0;phase<5;++phase) {
        int halves=std::min(phase,4-phase);
        if(phase==1 || phase==2) {
            t.wedgeChisel=phase==1;
            t.excavate(w);
        } else if(phase>2)t.replace(w);
        if(phase==2 && client) {
            auto district=t.basin()->checkpoint();
            t=Terrain::restore(save::read(client),w);
            check(t.basin()->checkpoint()==district);
            t.visitChamber(w);
        }
        auto world=t.checkpoint(w);
        inspect(t,halves);
        check(t.checkpoint(w)==world);
        if(interrupt) {
            // Publish the current packet, then leave the district. The
            // surviving GPU copy cannot answer an authoritative query.
            packBasin(t,[](unsigned,auto){});
            t.fullBasin=t.dirtyChips=false;
            t.visit(w,0);
            auto remote=t.checkpoint(w);
            t.retireDistantBasin(w.eye);
            check(!t.basin() && !t.survey && t.materialAt(C::inside)==Rock::unknown);
            check(t.checkpoint(w)==remote);
            t=Terrain::restore(remote,w);
            t.visitChamber(w);
            check(t.checkpoint(w)==world);
            inspect(t,halves);
        }
        auto recovered=Strata::total(t.basin()->chips()).mass-mass;
        check(std::abs(recovered-103.125*halves)<1.e-8);
        auto r=t.survey->reading.value();
        std::cout<<name<<','<<phase<<','<<world.size()<<','<<r.path.connected<<','<<r.area
                 <<','<<r.channel*1000<<','<<recovered<<'\n';
    }
}
}
int main(int argc,char **argv) {
    check(argc==1 || argc==3);
    std::cout<<"source,phase,world_bytes,connected,area_m2,wall_litres,recovered_kg\n";
    replay("resident",false);
    replay("restart",true);
    if(argc==3) {
        replay("microvoxel",true,argv[1]);
        replay("traditional",true,argv[2]);
    }
}
