#include "implicit_flow.hpp"
#include "condensed_air.hpp"
#include <source_location>
#include <iostream>

using namespace spatial;
namespace {
void check(bool ok,std::source_location here=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Implicit flow check at line "+std::to_string(here.line()));
}
template<class F> void rejects(F action) {
    try {action();} catch(const std::invalid_argument &) {return;}
    check(false);
}
constexpr double thin=1./32;
constexpr Vec ex{1,0,0},ey{0,1,0},ez{0,0,1};
using Air=IndependentAir;
void wall(Scene &s,double x) {
    gridBox(s,{{x-thin,0,6},{x+thin,3,10}},1,0);
}
auto duct(double opening,bool block=false) {
    Scene s;
    auto add=[&](Box b){gridBox(s,b,unsigned(s.items.size()+1),0);};
    for(double z:{6.,8.}) add({{8,0,z-thin},{32,2,z+thin}});
    add({{8,2-thin,6},{32,2+thin,8}});
    if(opening<2) add({{8-thin,opening,6},{8+thin,2,8}});
    if(block) add({{24-thin,0,6},{24+thin,2,8}});
    return Air::panels(512,6,s);
}
double section(const ImplicitFlow &f,double x) {
    double rate=0;
    for(double y=.25;y<2;y+=.5) for(double z=6.25;z<8;z+=.5)
        rate+=.25*f.velocity({x,y,z}).x;
    return rate;
}
void background() {
    for(int w:{512,10000}) {
        ImplicitFlow f(w,6);
        for(double u:{0.,.75,-.75,0.}) {
            auto work=f.update(u);
            check(!work.rows && !work.built && !f.cells());
            for(double x:{0.,w*.5,double(w)}) check(f.velocity({x,0,x})==ex*u);
            check(!f.regions());
        }
        rejects([&]{f.velocity({-1,0,0});});
        rejects([&]{f.update(NAN);});
    }
}
void obstruction() {
    Scene s;
    wall(s,8);
    auto panels=Air::panels(512,6,s);
    ImplicitFlow f(512,6);
    check(!f.update(0,panels).built);
    check(f.update(.75,panels).built==1);
    auto original=f;
    Vec point{8.25,.75,8.25};
    check(f.velocity(point).x<.375 && f.velocity({8,1,7}).x==0);
    check(f.velocity({8,1,10.25}).x>.75 && f.velocity({8,3.25,7}).x>.75);
    check(f.velocity({60,1,7})==ex*.75);
    // Independent control-volume audit, including the cut back to background.
    for(double h:{.5,.25,.125}) {
        double net=0;
        for(double x=5+h/2;x<11;x+=h) for(double y=h/2;y<6;y+=h)
            for(double z=3+h/2;z<13;z+=h) {
                Vec p{x,y,z};
                double divergence=0;
                for(auto d:{ex,ey,ez}) {
                    Vec offset=d*(.5*h);
                    divergence+=dot(f.velocity(p+offset)-f.velocity(p-offset),d);
                }
                net=std::max(net,std::abs(divergence));
            }
        check(net<1e-9);
    }
    check(!f.update(.75,panels).rows);
    check(!f.update(-.5,panels).rows && f.regionAt(point)==original.regionAt(point));
    check(length(f.velocity(point)+original.velocity(point)*(2./3))<1e-10);
    check(!f.update(.75,panels).rows);
    Scene parts;
    for(int i=0;i<8;++i)
        meshBox(parts,{{8-thin,0,6+.5*i},{8+thin,3,6.5+.5*i}},i+1,0);
    check(f.update(.75,Air::panels(512,6,parts)).reused==1);
    check(f.regionAt(point)==original.regionAt(point));
    wall(s,392);
    auto pair=Air::panels(512,6,s);
    auto work=f.update(.75,pair);
    check(work.built==1 && work.reused==1 && f.regions()==2);
    auto saved=f;
    Vec far=point+ex*384;
    ImplicitFlow::Thermal forcing[]={{point,60}};
    work=f.update(.75,pair,forcing);
    check(work.built==1 && work.reused==1 && f.regionAt(far)==saved.regionAt(far));
    check(f.velocity(far)==saved.velocity(far) && f.velocity(point)!=saved.velocity(point));
    auto held=f;
    rejects([&]{f.update(-.75,Air::panels(32,6,parts));});
    forcing[0].degrees=NAN;
    rejects([&]{f.update(.75,pair,forcing);});
    check(f.regionAt(point)==held.regionAt(point) && f.velocity(point)==held.velocity(point));
    f.update(-.75,panels);
    check(length(f.velocity(point)+original.velocity(point))<1e-10);
    check(f.update(.75).retired==1 && f.cells()==0);
}
void openings() {
    ImplicitFlow f(512,6);
    // One open end, then through-flow, then insert a plug 16 m downstream.
    f.update(.75,duct(0));
    check(std::abs(section(f,29))<1e-9);
    f.update(.75,duct(.25));
    double partial=section(f,29);
    check(partial>0 && partial<3 && std::abs(section(f,8)-partial)<1e-9);
    f.update(.75,duct(2));
    check(section(f,29)==3 && !f.cells());
    f.update(.75,duct(2,true));
    check(std::abs(section(f,9))<1e-9 && std::abs(section(f,30))<1e-9);
    f.update(.75,duct(0,true));
    check(length(f.velocity({15,1,7}))<1e-9);
    FlowParcelGrid g({{8,0,6},{24,2,8}},.25);
    g.set({8.1,.1,6.1},{1,80});
    for(int i=0;i<25;++i) check(g.advance(f,.05).exported==FlowParcelGrid::Contents{});
    check(std::abs(g.inventory().smoke-1)<1e-12);
}
void inventories() {
    ImplicitFlow f(512,6);
    f.update(.75);
    for(double pitch:{.5,.25,.125}) {
        FlowParcelGrid g({{0,0,0},{4,1,1}},pitch);
        g.set({0,0,0},{1,-10});
        auto a=g.advance(f,.05);
        double fraction=.75*.05/pitch;
        check(a.transfers==1 && std::abs(g.at({pitch,0,0}).smoke-fraction)<1e-14);
        check(std::abs(g.at({pitch,0,0}).joules+10*fraction)<1e-14);
        auto before=g.at({0,0,0});
        rejects([&]{g.advance(f,1);});
        check(g.at({0,0,0})==before);
        double soot=0,joules=0;
        for(int i=0;i<250;++i) {
            auto r=g.advance(f,.05);
            soot+=r.exported.smoke;
            joules+=r.exported.joules;
        }
        check(soot>.99 && std::abs(soot+g.inventory().smoke-1)<1e-12);
        check(std::abs(joules+g.inventory().joules+10)<1e-11 && !f.cells());
    }
    Scene s;wall(s,8);
    auto panels=Air::panels(512,6,s);
    f.update(.75,panels);
    FlowParcelGrid g({{7,0,7},{9,2,9}},.125);
    g.set({7.95,1,8},{1,10});
    auto frozen=f;
    double exported=0;
    for(int i=0;i<30;++i) exported+=g.advance(f,.02).exported.smoke;
    check(g.at({8,1,8}).smoke==0 && std::abs(g.inventory().smoke+exported-1)<1e-12);
    check(f.regionAt({8,1,8})==frozen.regionAt({8,1,8}));
    auto before=g.inventory();
    check(before.smoke>0);
    f.update(0);
    check(!g.advance(f,.05).transfers && g.inventory()==before && !f.cells());
}
void storedHeat() {
    // One-way handoff of the actual air state after a material exchange.
    // The projection sees no burner, material identity or prescribed draft.
    Box panel{{0,0,-thin},{1,1,thin}};
    Rigid pose{{8,0,8}};
    Scene s;
    gridBox(s,{pose.point(panel.lo),pose.point(panel.hi)},1,0);
    auto p=Air::series();
    p.panels=Air::panels(16,6,s);
    auto owner=std::make_shared<MaterialAssembly>(SolidGeometry::boxes,1,pose,
        std::vector{ThermalMaterial{panel,600,1600,.15,72}},AirField::ambient);
    AirMaterials material(p.panels,{{owner,true}});
    Air air(16,6);
    air.step(p,nullptr,nullptr,nullptr,&material);
    check(material.last().toAir>0 && air.production().joules==0);
    auto saved=air.save();
    std::vector<ImplicitFlow::Thermal> force;
    for(double x:{8.25,8.75}) for(double y:{.25,.75}) for(double z:{7.75,8.25}) {
        Vec centre{x,y,z};
        force.push_back({centre,air.at(centre).degrees-AirField::ambient});
    }
    ImplicitFlow f(16,6);
    f.update(0,p.panels,force);
    check(f.velocity({8.25,.5,8.25}).y>0 && air.save()==saved);
    check(!f.update(0,p.panels,force).rows);
}
void limits() {
    ImplicitFlow f(512,6);
    Scene s;
    wall(s,8);
    f.update(.75,Air::panels(512,6,s));
    auto old=f;
    gridBox(s,{{4,1-thin,4},{508,1+thin,70}},2,0);
    auto huge=Air::panels(512,6,s);
    try {f.update(.5,huge);check(false);} catch(const std::length_error &) {}
    Vec p{8,1,7};
    check(f.regionAt(p)==old.regionAt(p) && f.velocity({40,1,40})==ex*.75);
    ImplicitFlow::Thermal close[]={{Vec{.25,.25,.25},10}};
    rejects([&]{f.update(.5,{},close);});
    check(f.regionAt(p)==old.regionAt(p));
}
void buoyancy() {
    ImplicitFlow f(512,6);
    Vec p{8.25,1.25,8.25};
    ImplicitFlow::Thermal t[]={{p,60}};
    f.update(0,{},t);
    auto up=f.velocity(p);
    check(up.y>0 && f.update(0,{},t).rows==0);
    t[0].degrees=-60;
    check(f.update(0,{},t).rows>0 && length(up+f.velocity(p))<1e-10);
    check(f.update(0).retired==1 && f.velocity(p)==Vec{});
}
}
int main() try {
    background();obstruction();openings();inventories();buoyancy();storedHeat();limits();
} catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
