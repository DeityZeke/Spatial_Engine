#include "crown_water.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>

namespace {
using namespace formations;
using namespace spatial;
using records::valid;
using W=CrownWater;
using Clock=std::chrono::steady_clock;
double us(Clock::time_point start) {return std::chrono::duration<double,std::micro>(Clock::now()-start).count();}
void header() {
    std::cout<<"seed,trial,layout,seconds,source_x,source_y,source_z,pocket_x,pocket_y,pocket_z,"
                "pass_x,pass_y,pass_z,outlet_x,outlet_y,outlet_z,build_us,discovery_us,spill_m,"
                "edits_us,earth_m3,earth_kg,sweeps,tick_us,first_seam_s,first_pocket_s,first_outlet_s,"
                "reserve_m3,terrain_m3,gross_seams_m3,pocket_star_m3,pass_star_m3,outlet_star_m3,"
                "mass_error_kg,heat_error_J,wet,under_1ml,wet_pages,wet_regions,prepared,decoded,"
                "last_moves,last_participants,storage_B,scratch_B,save_B,save_us,load_us";
    for(int id=0;id<W::regions;++id)std::cout<<",owner_"<<id<<"_m3";
    std::cout<<'\n'<<std::setprecision(12);
}
struct Run {
    unsigned seed;
    const char *name;
    double build{},discover{},edit{},elapsed{},seam{},pocket{},outlet{},last{};
    W water;
    Run(const Landscape &land,unsigned seed,W::Layout mode,const char *trial,Clock::time_point start)
        :seed(seed),name(trial),water(land,seed,mode) {
        build=us(start);
    }
    void advance(int until) {
        water.feeding=water.reserve()>0.;
        auto start=Clock::now();
        auto prev=water.steps();
        for(int i=0;i<until*10-int(prev);++i) {
            for(int j=0;j<6;++j)water.advance();
            double now=water.steps()*.1;
            if(!seam && water.gross()>0.)seam=now;
            if(!pocket && water.around(water.receiver)>.001)pocket=now;
            if(!outlet && water.around(water.downstream)>.001)outlet=now;
        }
        elapsed=us(start);
        last=elapsed/(6.*(water.steps()-prev));
    }
    void earth(int action) {
        auto start=Clock::now();
        if(action>0)valid(water.barrier(true));
        else if(action<0)valid(water.cut(true));
        else if(water.placed())valid(water.barrier(false));
        else valid(water.cut(false));
        edit=us(start);
    }
    void record() {
        auto &x=water;
        auto start=Clock::now();
        auto spill=x.spill();
        discover=us(start);
        valid(spill.has_value());
        auto pos=[&](int v) {
            auto a=x.point(v);std::cout<<','<<a.x<<','<<a.y<<','<<a.z;
        };
        start=Clock::now();
        auto bytes=x.checkpoint();
        double save=us(start);
        W restored=x;
        start=Clock::now();
        restored.load(bytes);
        double load=us(start);
        valid(restored.checkpoint()==bytes);
        auto sum=x.inventory();
        int wet=0,decoded=0,small=0;
        double total=0;
        for(int id=0;id<W::regions;++id) {
            double held=x.owned(id);
            wet+=held>0;total+=held;decoded+=x.resident(id);
        }
        x.visitWet([&](int k,double){small+=x.volume(k)<1.e-6;});
        valid(std::abs(x.reserve()+total-W::supply)<1.e-7);
        std::cout<<seed<<','<<name<<','<<x.steps()*.1;
        pos(x.source);pos(x.receiver);pos(x.pass);pos(x.downstream);
        std::cout<<','<<build<<','<<discover<<','<<*spill<<','<<edit<<','<<x.stock().volume<<','<<x.stock().mass
                 <<','<<x.steps()<<','<<last<<','<<seam<<','<<pocket<<','<<outlet<<','<<x.reserve()<<','<<total
                 <<','<<x.gross()<<','<<x.around(x.receiver)<<','<<x.around(x.pass)<<','<<x.around(x.downstream)
                 <<','<<sum.kg-W::supply*1000.<<','<<sum.joules-W::supply*1000.*W::heat
                 <<','<<x.wetCount()<<','<<small<<','<<x.wetPages()<<','<<wet<<','<<x.preparations()<<','<<decoded
                 <<','<<x.last.moves<<','<<x.last.participants<<','<<x.storageBytes()<<','<<x.scratchBytes()
                 <<','<<bytes.size()<<','<<save<<','<<load;
        for(int id=0;id<W::regions;++id)std::cout<<','<<x.owned(id);
        std::cout<<std::endl;
        edit=0.;
    }
};
void compare(const Landscape &land,unsigned seed,int mode) {
    Run joined(land,seed,W::Layout::joined,mode==0?"natural,joined":mode>0?"fill,joined":"cut,joined",Clock::now());
    Run pages(land,seed,W::Layout::regions,mode==0?"natural,sheets":mode>0?"fill,sheets":"cut,sheets",Clock::now());
    auto pair=[&]{
        valid(joined.water.checkpoint()==pages.water.checkpoint());
        joined.record();pages.record();
    };
    if(mode){joined.earth(mode);pages.earth(mode);}
    pair();
    for(int end:{1,10,30,60,120,300,600,900}) {
        if(mode && end>60)break;
        if(mode && end==60){joined.earth(0);pages.earth(0);}
        if(end==10)for(int id=0;id<W::regions;++id)pages.water.retire(id);
        if(end==60)for(int id=W::regions-1;id>=0;--id)pages.water.admit(id);
        if((seed+end)%2){joined.advance(end);pages.advance(end);}
        else {pages.advance(end);joined.advance(end);}
        pair();
    }
}
}
int main() {
    header();
    for(unsigned seed:{3701u,7793u,9187u}) {
        Geology g(4000,384,3701,seed,true);
        Landscape land(g,true,true,Landscape::Recipe::wild);
        for(int mode:{0,1,-1})compare(land,seed,mode);
    }
}
