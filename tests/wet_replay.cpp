#include "basin_view.hpp"
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using namespace formations;
using W=ChamberWater;

void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("wet replay at "+std::to_string(at.line()));
}
using History=std::vector<save::Bytes>;
void coexistence() {
    // The existing surface reach, its moving water and the unrelated
    // wind experiment must survive the outer survey envelope unchanged.
    Terrain t;
    Walker w,other;
    t.visit(w,14);
    t.pump(19000);
    t.earthworks(w,reach::Plan::channel);
    t.visit(w,18);
    t.excavate(w);
    t.visitChamber(w);
    check(t.liquid() && t.windField() && t.survey);
    auto legacy=t.checkpoint(w);
    auto control=Terrain::restore(legacy,other);
    check(!control.flood() && control.checkpoint(other)==legacy);
    t.charge(5000);
    t.excavate(w);
    for(int i=0;i<120;++i) {
        if(i==60) {
            t.paused=true;
            auto saved=t.checkpoint(w);
            t=Terrain::restore(saved,w);
            t.advance();
            check(t.paused && t.checkpoint(w)==saved);
            t.paused=false;
        }
        t.advance();
        control.advance();
    }
    check(t.flood()->state().ticks==120 && t.flood()->state().forward>0);
    check(t.liquid()->checkpoint(t.world())==control.liquid()->checkpoint(control.world()));
    check(t.windField()->checkpoint(t.world())==control.windField()->checkpoint(control.world()));
}

History replay(std::string_view mode,bool leave,const char *client=nullptr) {
    Terrain t;
    Walker w;
    t.visitChamber(w);
    check(t.chiselSize()==.5);
    for(double expected:{.25,.125,.0625,.25}) {
        t.ordinaryTool();
        check(t.chiselSize()==expected);
    }
    t.visitChamber(w);
    double initial=Strata::total(t.basin()->chips()).mass;
    History history;
    auto record=[&](const char *label,int halves,bool low) {
        auto &wet=*t.flood();
        check(wet.current(*t.basin()));
        auto &s=wet.state();
        check(std::abs(s.pools[0].kg+s.pools[1].kg+s.reserve.kg-W::supplyKg)<1.e-7);
        check(std::abs(s.pools[0].joules+s.pools[1].joules+s.reserve.joules-W::energy)<.01);
        double rock=Strata::total(t.basin()->chips()).mass-initial;
        check(std::abs(rock-103.125*(halves+2*low))<1.e-8);
        // Analytic volumes of the two prisms plus their share of the
        // triangle or rectangle. No dependency on graph or curve code.
        for(int i:{0,1}) {
            double d=wet.level(i)-Chamber::room.lo.y,h=std::clamp(d-1.,0.,.5);
            double area=(halves==1?h*h:halves==2?h:0.)*.5;
            if(low)area+=.5*std::clamp(d-.25,0.,.5);
            check(std::abs(s.pools[i].kg-1000*((i?.25:4.)*d+.25*area))<1.e-7);
        }
        history.push_back(t.checkpoint(w));
        std::cout<<mode<<','<<label<<','<<s.ticks<<','<<history.back().size()<<','<<s.pools[0].kg
                 <<','<<s.pools[1].kg<<','<<s.reserve.kg<<','<<s.forward<<','<<s.reverse
                 <<','<<s.displaced<<','<<rock<<'\n';
    };
    t.paused=true;
    t.charge(5000);
    t.excavate(w);
    check(t.flood()!=nullptr);
    t.advance();
    check(t.flood()->state().ticks==0);
    t.advance(true);
    record("one_step",1,false);
    auto saved=history.back();
    if(client) {
        auto capture=save::read(client);
        check(capture==saved);
        saved=std::move(capture);
    }
    if(leave) {
        auto damaged=saved;
        damaged.back()^=1;
        bool rejected=false;
        try { Terrain::restore(damaged,w); }
        catch(const std::invalid_argument &) { rejected=true; }
        check(rejected && t.checkpoint(w)==saved);
        t=Terrain::restore(saved,w);
        check(t.paused && t.section && t.chamberView(w.eye) && t.checkpoint(w)==saved);
        t.toggleSection(w);
        check(!t.section && t.materialAt(w.eye)==Rock::air);
        t.visitChamber(w);
    }
    t.paused=false;
    auto advance=[&](int n) {
        if(leave) {
            packBasin(t,[](unsigned,auto){});
            t.fullBasin=t.dirtyChips=false;
            t.visit(w,0);
            t.retireDistantBasin(w.eye);
            check(!t.basin() && t.materialAt(Chamber::inside)==Rock::unknown && t.flood());
        }
        for(int i=0;i<n;++i)t.advance();
        if(leave) {
            auto archive=t.checkpoint(w);
            t=Terrain::restore(archive,w);
            check(t.checkpoint(w)==archive);
        }
        t.visitChamber(w);
    };
    advance(299);
    record("wedge",1,false);
    t.wedgeChisel=false;
    t.excavate(w);
    advance(120);
    record("rectangle",2,false);
    t.lowerOutlet();
    advance(240);
    record("lower",2,true);
    t.replace(w);
    advance(120);
    record("return_lower",2,false);
    check(t.flood()->state().reverse>0);
    t.replace(w);
    advance(180);
    record("return_box",1,false);
    t.replace(w);
    advance(120);
    record("sealed",0,false);
    check(t.flood()->state().pools[1].kg>0);
    t.charge(0);
    check(!t.flood());
    auto dry=t.checkpoint(w);
    t=Terrain::restore(dry,w);
    check(!t.flood() && t.checkpoint(w)==dry);
    return history;
}
}
int main(int argc,char **argv) {
    check(argc==1 || argc==3);
    coexistence();
    std::cout<<std::setprecision(14)
             <<"source,phase,ticks,bytes,room_kg,shaft_kg,tank_kg,forward_kg,reverse_kg,displaced_kg,sand_kg\n";
    auto ref=replay("resident",false);
    check(ref==replay("restart",true));
    if(argc==3) {
        check(ref==replay("microvoxel",true,argv[1]));
        check(ref==replay("traditional",true,argv[2]));
    }
}
