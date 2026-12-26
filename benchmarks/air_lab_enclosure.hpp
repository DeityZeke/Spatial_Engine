#pragma once
#include "draft_site.hpp"

namespace enclosure {
using namespace clearing;
using records::valid;
inline Box moveBox(Box b,Vec shift) {return {b.lo+shift,b.hi+shift};}

// The same 26 panels and charge as Air Lab preset 6. Translate the
// apparatus by whole metres to preserve the original half-metre phase.
struct Fixture {
    AirField stock;
    Vec offset;
    Burner fire;
    Scene scene;
    BoundaryHeat step;
    double seed;
    Fixture(int w,bool warm):offset{w*.5-3,0,w*.5-3},seed(warm?1e6:0) {
        DraftSite site(true,Style::grid,LabModels::all);
        site.arrange(6);
        fire=site.fire();
        fire.position=fire.position+offset;
        fire.on=!warm;
        stock=std::move(site.air);
        unsigned id=0,count=0;
        for(auto &s:stock.sheets) {
            ++id;
            if(!s.shape) continue;
            ++count;
            s.shape=moveBox(*s.shape,offset);
            gridBox(scene,*s.shape,id,0);
            auto pose=s.owner.solid().body.pose();
            pose.origin=pose.origin+offset;
            auto def=s.owner.definitions().front();
            def.initial+=seed/26/(def.density*def.specificHeat/16);
            MaterialAssembly m(SolidGeometry::boxes,s.owner.highWater(),pose,{def},AirField::ambient);
            m.layers(2,1./128);
            s.owner=std::move(m);
        }
        valid(count==26);
        step.cuts[0]={0,moveBox({{2,0,3},{2.01,1,4}},offset)};
        step.cuts[1]={1,moveBox({{3,3,3},{4,3.01,4}},offset)};
        step.cuts[2]={1,moveBox({{3,4,3},{4,4.01,4}},offset)};
    }
};


} // namespace enclosure
