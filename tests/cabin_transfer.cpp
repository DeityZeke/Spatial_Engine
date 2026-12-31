#include "terrain.hpp"
#include "carpentry.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("cabin transfer "+std::to_string(at.line()));
}
void witness(const Frame &f,bool clear) {
    Vec start{-3.55,1.4,1.},d{1,0,0};
    auto hit=f.geometry.first(start,d,1.);
    check(hit.complete && !hit.closestKnown==clear);
    check(!f.air.obstacles->distance(start,d,1.)==clear);
    Walker walker{{-5.6,1.57,1},1.57079632679,0};
    for(int i=0;i<80;++i)walker.walk(f,1,0,World::step,true);
    check(walker.inside()==clear);
    check((f.air.count>0)==clear);
}
// Install the original fine door mesh across the vacant west socket.
// Use its continuous backing run for the standing-walker barrier.
Frame replaceWall(const Frame &vacant,const Carpentry &kit,bool open) {
    auto f=vacant;
    auto &module=kit.library.at("sliding-door");
    auto &back=module.stock.front();
    double width=back.hi[0]/128.,height=back.hi[1]/128.;
    constexpr double start=48./128;
    double end=start+width;
    auto jamb=[&](Box b,bool solid) {
        f.geometry.items.push_back({scenery,b,0x0494522a});
        if(solid)f.blockers.push_back(b);
    };
    jamb({{-3.,0.,Panel::start/128.},{-2.83,2.64,start}},true);
    jamb({{-3.,0.,end},{-2.83,2.64,Panel::end/128.}},true);
    jamb({{-3.,height,start},{-2.83,2.64,end}},false);
    auto z=start+(open?169./128:0.);
    auto position=[&](unsigned i) {
        auto p=kit.surfaces.vertices.at(kit.surfaces.indices.at(i)).point;
        return Vec{-2.93+p[2],p[1],z+width-p[0]};
    };
    auto range=module.fine;
    for(unsigned k=range.first;k<range.first+range.count;k+=3)
        f.geometry.items.push_back({door,Triangle{position(k),position(k+1),position(k+2)},0x0433675b});
    f.blockers.push_back({{-2.93,0,z},{-2.93+back.hi[2]/128.,height,z+width}});
    f.air=measure(f.geometry);
    return f;
}
void checkDoor(const Frame &f,bool open,Style style) {
    witness(f,open);
    double area=0;
    for(unsigned i=0;i<f.air.count;++i) {
        auto &g=f.air.gaps[i];
        check(g.normal.x==-1);
        area+=g.bands.lower.area+g.bands.upper.area;
    }
    auto aperture=f.geometry.opening({{-3.18,.25,.375},{-2.68,2.,214./128}},0);
    check(aperture && std::abs(aperture->area-(open?1.75*166./128:0.))<1.e-8);
    double floor=style==Style::grid?10./128:World::floorY;
    check(std::abs(area-(open?(279./128-floor)*166./128:0.))<1.e-8);
    if(open)std::cout<<" open m2 "<<area;
}
void sameStock(const World &w,const SolidOwner &prior) {
    auto &a=w.panel->solid(),&b=prior->solid();
    auto x=a.inventory(),y=b.inventory();
    check(x.volume==y.volume && x.mass==y.mass && x.energy==y.energy);
    auto p=a.body.field(),q=b.body.field();
    check(p.domain==q.domain && p.regions.size()==q.regions.size());
    for(size_t i=0;i<p.regions.size();++i)
        check(p.regions[i].support==q.regions[i].support &&
              p.regions[i].value.joules==q.regions[i].value.joules);
}
void run(const Carpentry &kit,const char *label,Style style,const save::Bytes &bytes) {
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    check(t.checkpoint(w)==bytes && t.basin());
    // Keep two local World owners. The normal village persistence format
    // requires each panel to remain in its initial lot.
    Village seed(style,2,Village::Start::idle,1,false,true);
    auto temp=build(style,seed.current,Layout::village);
    seed.movePanel(1,true,w,temp);
    World a=seed.house(0),b=seed.house(1);
    auto anchor=[&](double x) {
        auto y=t.basin()->regions[0].column(x,640)->height();
        check(Geology::solid(t.materialAt({x,y-.01,640})) && t.materialAt({x,y+.01,640})==Rock::air);
        return Vec{x,y,640};
    };
    auto one=anchor(-87),two=anchor(-67);
    auto frame=[&](const World &world){return build(style,world,Layout::village);};
    std::cout<<label<<" anchors "<<one.y<<" "<<two.y;
    auto hot=std::make_shared<MaterialAssembly>(*a.panel);
    auto initial=hot->solid().inventory().energy;
    hot->advance(Panel::first,{.01,2.e9,{{0,0,-.1},{2,3,.3}}});
    a.panel=hot;
    auto prior=a.panelReading();
    check(prior.degrees[0]>12 && prior.low+prior.high>0);
    witness(frame(a),false);witness(frame(b),true);
    auto spare=b.panel;
    auto carried=std::make_shared<MaterialAssembly>(*hot);
    carried->place(Panel::first,Panel::socket(true));
    a.panel=carried;
    sameStock(a,hot);
    check(a.panelReading().low==0 && a.panelReading().high==0);
    auto installed=std::make_shared<MaterialAssembly>(*carried);
    installed->place(Panel::first,Panel::socket(false));
    a.panel=spare;b.panel=installed;
    sameStock(b,hot);sameStock(a,spare);
    auto ar=a.panelReading(),br=b.panelReading();
    check(ar.low==0 && ar.high==0 && br.degrees[0]==prior.degrees[0] && br.degrees[1]==prior.degrees[1]);
    auto left=frame(a),right=frame(b);
    witness(left,true);witness(right,false);
    auto closed=replaceWall(left,kit,false);
    auto open=replaceWall(left,kit,true);
    checkDoor(closed,false,style);checkDoor(open,true,style);
    std::array<Shelter,2> rooms{{{a,open.air,one},{b,right.air,two}}};
    auto warm=b.panel->solid().inventory();
    tickShelters(rooms);
    check(a.panelToRoom==0 && b.panelToRoom>0);
    check(std::abs(b.panelToRoom-(br.low+br.high)*World::step)<1.e-7);
    auto cooled=b.panel->solid().inventory();
    check(cooled.mass==warm.mass && std::abs(warm.energy-cooled.energy-b.panelToRoom-b.panelToOutside)<1.e-5);
    check(t.checkpoint(w)==bytes);
    std::cout<<" mass kg "<<warm.mass<<" heat J "<<warm.energy-initial
             <<" inside C "<<br.degrees[0]<<" delivered J "<<b.panelToRoom<<"\n";
}
}
int main(int argc,char **argv) {
    std::cout<<std::unitbuf;
    check(argc==1 || argc==3);
    Carpentry kit;
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(w,6);
    run(kit,"generated",Style::grid,t.checkpoint(w));
    if(argc==3) {
        run(kit,"grid",Style::grid,save::read(argv[1]));
        run(kit,"mesh",Style::mesh,save::read(argv[2]));
    }
}
