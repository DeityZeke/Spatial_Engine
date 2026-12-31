#include "terrain.hpp"
#include <bit>
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using D=Uplands::Delta;
using F=Uplands::Fork;
using Map=Uplands::Map;
constexpr unsigned offset=Uplands::words+Uplands::forkWords;
constexpr int sx=(D::bankX-Map::x0)/Map::pitch,sz=(D::center-Map::z0)/Map::pitch;

void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("delta replay at "+std::to_string(at.line()));
}
struct Display {
    std::vector<uint32_t> mirror=std::vector<uint32_t>(offset+Uplands::deltaWords);
    size_t project(Uplands &u) {
        size_t bytes=0;
        u.publish([&](unsigned pos,auto words){
            check(pos+words.size()<=mirror.size());
            std::copy(words.begin(),words.end(),mirror.begin()+pos);
            bytes+=words.size_bytes();
        });
        auto &d=*u.fork()->delta();
        auto number=[&](unsigned j){return std::bit_cast<float>(mirror[j]);};
        check(bool(mirror[offset]&1)==d.cut());
        check(u.overview(sx,sz)==d.sill());
        if(u.live())check(u.top(D::bankX,D::center)==d.sill());
        double total=0;
        for(unsigned i=0;i<D::count;++i) {
            auto k=offset+1+4*i;
            total+=d.kg(i);
            check(number(k)==float(d.level(i)));
            check(number(k+1)==float(d.speed(i)));
            if(d.kg(i))check(std::abs(d.capacity(i,number(k))*1000.-d.kg(i))<5.);
            if(i<D::rows) {
                if(!d.kg(i))check(!mirror[k+2] && !mirror[k+3]);
                else if(i && d.kg(i-1))check(mirror[k+2]==mirror[k-1]);
            }
        }
        check(bool(mirror[offset]&4)==bool(total));
        check(number(offset+4*D::bowl+3)==float(d.inlet()));
        check(number(offset+4*D::plain+3)==float(d.spill()));
        check(std::abs(total-u.fork()->state().side.kg)<1.e-6);
        return bytes;
    }
};
void geometry() {
    Terrain t;
    t.populate(true,true,4617);
    auto &u=*t.uplands;
    Display images;
    check(images.project(u)==images.mirror.size()*4);
    auto pristine=images.mirror;
    Walker w;
    for(unsigned i=0;i<u.forkTourLength();++i) {
        t.visitFork(w,i);
        check(t.atFork(w.eye) && t.materialAt(w.eye)==Rock::air);
        t.follow=true;
        for(unsigned k=0;k<80;++k)t.move(w,1,0,0,.1);
        check(t.materialAt(w.eye)==Rock::air);
    }
    t.visitFork(w,6);
    auto flight=t.checkpoint(w);
    t.toggleSection(w);
    auto cross=t.checkpoint(w);
    auto resumed=Terrain::restore(cross,w);
    check(cross==resumed.checkpoint(w) && resumed.section && resumed.atFork(w.eye));
    resumed.toggleSection(w);
    check(resumed.checkpoint(w)==flight);
    t.toggleSection(w);

    constexpr double x=D::bankX,z=D::center;
    double y=u.top(x,z);
    Vec soil{x,y-.25,z};
    check(t.materialAt(soil)==Rock::soil);
    auto before=u.checkpoint();
    for(auto p:{soil,Vec{888.,96.,988.},Vec{952.,96.,996.},Vec{1004.,96.,988.}})
        u.grade(p,false);
    check(before==u.checkpoint());
    u.deltaKey('B',w.eye,{});
    check(t.materialAt(soil)==Rock::air && u.top(x,z)==y-D::cutHeight);
    auto hit=u.first({x,y+2,z},{0,-1,0},5.);
    check(hit && std::abs(*hit-(2+D::cutHeight))<1.e-10);
    check(images.project(u)==8); // Only the station and the new bank bit.
    auto removed=u.fork()->delta()->earth();
    auto parcel=Geology::inventory(Rock::soil,8.);
    check(removed.mass==parcel.mass && removed.energy==parcel.energy);
    auto accepted=u.checkpoint();
    u.deltaKey('B',soil,{});
    u.deltaKey('B',w.eye,soil);
    check(u.checkpoint()==accepted && images.project(u)==0);
    u.retire();
    check(!u.live() && u.material(soil)==Rock::unknown);
    u.deltaKey('B',w.eye,{});
    check(accepted==u.checkpoint());
    u.admit(t.world());
    check(u.top(x,z)==y-D::cutHeight && images.project(u)==0);
    auto save=t.checkpoint(w);
    auto again=Terrain::restore(save,w);
    check(again.world().regionSeed()==4617);
    check(save==again.checkpoint(w));
    Display recovered;
    recovered.project(*again.uplands);
    check(recovered.mirror==images.mirror);
    u.deltaKey('B',w.eye,{});
    check(images.project(u)==8 && images.mirror==pristine);
    check(before==u.checkpoint());
    // An invalid older envelope must never reinterpret a connected route.
    save.resize(save.size()-4);
    save[3]='8';
    records::Writer altered;
    altered.data=std::move(save);
    records::seal(altered);
    try {Terrain::restore(altered.data,w);check(false);}catch(const std::invalid_argument &){}
}
void history(const char *source,const char *file=nullptr) {
    Terrain remote,control;
    Walker eye{},ref{};
    if(file)remote=Terrain::restore(save::read(file),eye);
    unsigned seed=file?remote.world().regionSeed():Geology::defaultSeed;
    control.populate(true,true,seed);
    control.visitFork(ref,0);
    if(file) {
        check(remote.paused && remote.atFork(eye.eye) && remote.uplands->connected());
        auto tick=remote.uplands->fork()->state().ticks;
        check(tick>=1800 && tick<36000);
        for(auto i=1800u;i<tick;++i)control.advance();
    }
    control.paused=true;
    auto &baseline=*control.uplands->fork();
    baseline.toggleBranch();
    baseline.toggleGate();
    check(baseline.release());
    for(int i=0;i<1800;++i)control.advance(true);
    if(!file)remote=Terrain::restore(control.checkpoint(ref),eye);
    Display projection;
    auto record=[&](const char *phase) {
        auto data=remote.checkpoint(eye);
        check(data==control.checkpoint(ref));
        auto &q=*remote.uplands->fork();
        auto &s=q.state();
        auto &d=*q.delta();
        double main=0.,branch=0.,heat=s.supply.joules+s.exit.joules;
        for(unsigned i=0;i<F::rows;++i) {
            main+=q.contents(i).kg;
            heat+=q.contents(i).joules;
        }
        for(unsigned i=0;i<D::rows;++i)branch+=d.kg(i);
        for(unsigned i=0;i<D::count;++i)heat+=d.contents(i).joules;
        double residual=main+branch+d.kg(D::bowl)+d.kg(D::plain)+s.supply.kg+s.exit.kg-F::supplyKg;
        check(std::abs(residual)<1.e-5 && std::abs(heat-F::initialJ)<1.);
        check(s.ticks==remote.uplands->water().state().ticks);
        std::cout<<source<<','<<phase<<','<<s.ticks<<','<<data.size()<<','<<s.supply.kg*.001<<','
                 <<main*.001<<','<<branch*.001<<','<<d.kg(D::bowl)*.001<<','<<d.kg(D::plain)*.001
                 <<','<<s.exit.kg*.001<<','<<s.diversion<<','<<d.inlet()<<','<<d.spill()<<','<<d.sill()
                 <<','<<d.soil()<<','<<residual<<','<<heat-F::initialJ<<'\n';
    };
    auto advance=[&](unsigned ticks) {
        auto &u=*remote.uplands;
        projection.project(u);
        remote.visitWest(eye,1);
        u.retire();
        check(!u.live());
        for(unsigned n=0;n<ticks;++n) {
            control.advance(true);
            remote.advance(true);
        }
        check(projection.project(u)<=4*(Uplands::forkWords+Uplands::deltaWords) && !u.live());
        auto saved=remote.checkpoint(eye);
        remote=Terrain::restore(saved,eye);
        remote.advance();
        check(saved==remote.checkpoint(eye)); // Paused after restoration.
        remote.visitFork(eye,0);
        Display rebuilt;
        rebuilt.project(*remote.uplands);
        check(rebuilt.mirror==projection.mirror);
    };
    auto key=[&](int k) {
        for(auto t:{&control,&remote})t->uplands->deltaKey(k,ref.eye,{});
    };
    record("release");
    check(baseline.state().side.kg>0 && baseline.stored()>0);
    advance(60*40);
    record("arrival");
    check(baseline.delta()->kg(D::bowl)>0);
    advance(60*55);
    record("pond");
    key('B');
    check(baseline.delta()->cut());
    advance(60*25);
    record("cut");
    check(baseline.delta()->kg(D::plain)>0);
    key('B');
    check(!baseline.delta()->cut());
    advance(60*10);
    record("repaired");
    for(auto t:{&control,&remote})t->uplands->fork()->recover();
    key('U');key('U');
    advance(120);
    record("backfill");
    check(baseline.delta()->kg(D::plain)>0);
    key('Y');
    advance(30);
    record("drain");
    check(baseline.state().supply.kg>0);
    for(auto t:{&control,&remote})t->uplands->fork()->recover();
    advance(30);
    record("reset");
    check(!baseline.stored() && !baseline.state().side.kg);
}
}
int main(int argc,char **argv) {
    check(argc==1 || argc==3);
    geometry();
    std::cout<<std::setprecision(14)<<"source,phase,tick,save_B,supply_m3,main_m3,branch_m3,bowl_m3,"
        "plain_m3,exit_m3,to_branch_m3_s,to_bowl_m3_s,spill_m3_s,sill_m,soil_m3,mass_error_kg,heat_error_J\n";
    history("restart");
    if(argc==3) {
        history("grid",argv[1]);
        history("mesh",argv[2]);
    }
}
