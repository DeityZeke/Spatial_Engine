#include "terrain.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
namespace roof=terrain_air_site;
constexpr double dt=World::step;
void check(bool ok,std::source_location l=std::source_location::current()){
    if(!ok)throw std::runtime_error("water_replay.cpp "+std::to_string(l.line()));
}
void near(double a,double b,double tol=1.e-10,std::source_location l=std::source_location::current()){
    check(std::abs(a-b)<=tol,l);
}
struct Site {
    Style style;
    Vec origin;
    Site(Style how,const Terrain &t):style(how){
        int y=-512;
        for(int x=-253;x<-239;++x)for(int z=1258;z<1275;++z)
            y=std::max(y,int(t.world().surface(x,z)));
        origin={-246,double(y),1267};
        for(auto local:{Vec{0,1.57,1.25},WaterKit::throat.lo,Vec{0,.86,3.79}})
            check(t.materialAt(origin+local)==Rock::air);
        std::cout<<"lot y "<<y<<"\n";
    }
    Openings openings(const World &w) const {return build(style,w,Layout::village).air;}
    void tick(World &w,const Openings &air) const {
        Shelter cabin{w,air,origin};
        tickShelters(std::span(&cabin,1));
    }
    World reload(const World &w) const {
        auto data=w.saveCabin(origin);
        auto moved=World::loadCabin(data,{0,1.57,-2},style,origin);
        check(moved.saveCabin(origin)==data);
        return moved;
    }
    void equal(const World &w,const World &other) const {
        check(w.saveCabin(origin)==other.saveCabin(origin));
    }
};
World fresh() {
    World w;
    w.stove.emplace(false,true);
    return w;
}
// The bucket's volume and spills are a distinct service. We move the
// collection footprint between two fully exposed or fully covered sites.
bool covered(const Terrain &t,Vec rim){
    int x=int(std::floor(rim.x)),y=int(std::floor(rim.y)),z=int(std::floor(rim.z));
    Scene scene;
    for(auto &f:t.world().fragments(x,y,z,1,11,1))
        scene.items.push_back({unsigned(scene.items.size()+1),f.support,0});
    Obstacles index(scene);
    check(t.materialAt(rim)==Rock::air);
    bool hit=index.distance(rim,{0,1,0},10).has_value();
    for(double dx:{-.25,.25})for(double dz:{-.125,.125}){
        bool blocked=false;
        for(int j=1;j<=10;++j)
            blocked|=Geology::solid(t.materialAt(rim+Vec{dx,double(j),dz}));
        check(blocked==hit);
    }
    return hit;
}
void rainTrial(const Site &s,const save::Bytes &source) {
    auto trial=[&](bool inside){
        Walker w{};
        auto t=Terrain::restore(source,w);
        t.visit(w,18);
        auto hit=t.target(w);
        check(hit && hit->cell==roof::cut);
        World cabin=fresh();
        cabin.apply(Action::rain);
        auto air=s.openings(cabin);
        Vec eye=inside?Vec{0,1.57,1.25}:Vec{1.5,1.57,-2};
        check(World::indoors(eye)==inside);
        auto collect=[&](Vec rim,bool blocked){
            air.bucketCovered=covered(t,rim);
            check(air.bucketCovered==blocked);
            auto old=cabin.water+cabin.spilled;
            for(int i=0;i<60;++i){
                check(std::isfinite(cabin.sample(eye).degrees));
                s.tick(cabin,air);
            }
            near(cabin.water+cabin.spilled-old,blocked?0.:.125*.001,1.e-13);
        };
        Vec open{-255.5,double(t.world().surface(-256,1262))+.68,1262.5};
        int floor=46;
        while(floor>36 && t.materialAt({-255.5,floor+.5,1269.5})==Rock::air)--floor;
        check(floor>36);
        Vec shelter{-255.5,floor+1.68,1269.5};
        collect(open,false);
        collect(shelter,true);
        t.excavate(w);
        check(t.materialAt(roof::aim)==Rock::air);
        auto cut=t.checkpoint(w);
        t=Terrain::restore(cut,w);
        check(t.checkpoint(w)==cut);
        collect(shelter,false);
        t.replace(w);
        check(Geology::solid(t.materialAt(roof::aim)));
        collect(shelter,true);
        std::cout<<"bucket L "<<cabin.water*1000<<" under roof rim "<<shelter.y<<"\n";
        return cabin;
    };
    auto outdoors=trial(false),indoors=trial(true);
    s.equal(outdoors,indoors);
}
// Sum the actual inventories. Exported liquid from the pan and cups
// already appears in room moisture, so it must not be counted twice.
struct Balance {
    double kg{},joules{};
    explicit Balance(const World &w){
        auto &k=w.vessels;
        auto &h=*w.stove;
        auto &m=w.moisture;
        auto unpoured=Hearth::doseKg*h.remaining();
        kg=m.vapourKg+m.filmKg+m.netOutKg+unpoured-k.rainIn.kg;
        joules=w.fuelJ()+w.airState.room.energy(w.shell)+w.airState.lost+m.vapourJ+m.surfaceJ+
               m.netOutJ+unpoured*WaterPool::specificHeat*Hearth::doseC-k.rainIn.joules;
        for(int i=0;i<4;++i)joules+=h.piece(i).inventory().energy;
        auto add=[&](const auto &b){kg+=b.kg;joules+=b.joules;};
        add(h.water());add(k.reservoir);add(k.cups[0]);add(k.cups[1]);
        add(k.travelling);add(k.missed);add(k.overflow);
    }
    void verify(const World &w) const {
        Balance now(w);
        near(kg,now.kg,1.e-9);
        near(joules,now.joules,1.e-4);
    }
};
void window(const Site &s,const World &wet,const Balance &ledger){
    check(wet.moisture.filmKg>.0001);
    std::cout<<"wet film g "<<wet.moisture.filmKg*1000<<" glass C "<<wet.glassC()<<"\n";
    auto open=wet,closed=wet;
    open.apply(Action::window);
    auto resumed=s.reload(open);
    auto shut=s.openings(closed),vent=s.openings(open),rebuilt=s.openings(resumed);
    check(open.windowSteps==4 && !open.opened);
    double exchange=open.draft(vent).exchange;
    double outside=World::dryWeatherRH*Moisture::saturation(wet.outside());
    double sweep=dt*exchange*(wet.moisture.vapourKg/75-outside);
    double dry=std::min(wet.moisture.filmKg,
                        dt*.012*World::glassArea*std::max(0.,Moisture::saturation(wet.glassC())-outside));
    for(int i=1;i<=60*50;++i){
        s.tick(open,vent);s.tick(closed,shut);s.tick(resumed,rebuilt);
        ledger.verify(open);ledger.verify(closed);
        if(i==1){
            s.equal(open,resumed);
            near(open.moisture.netOutKg-wet.moisture.netOutKg,sweep+dry);
            check(open.moisture.filmKg<closed.moisture.filmKg);
        }
    }
    s.equal(open,resumed);
    for(auto p:{&closed,&open})std::cout<<"film g "<<p->moisture.filmKg*1000<<" RH "<<p->humidity()
        <<" net kg "<<p->moisture.netOutKg<<" vap kg "<<p->moisture.vapourKg<<"\n";
    check(!open.moisture.filmKg && closed.moisture.filmKg>0);
    check(open.moisture.vapourKg<closed.moisture.vapourKg && open.moisture.netOutKg>closed.moisture.netOutKg);
    auto temperature=[](const World &w){
        auto &room=w.airState.room;
        double t=(room.low.volume*room.low.degrees+room.high.volume*room.high.degrees)/75;
        double pressure=w.moisture.vapourKg*461.5*(273.15+t)/75;
        near(w.humidity(),pressure/(611.2*std::exp(17.67*t/(t+243.5))));
        return t;
    };
    auto shutC=temperature(closed),openC=temperature(open);
    std::cout<<"air C "<<shutC<<" / "<<openC<<"\n";
    check(openC<shutC && open.humidity()>closed.humidity());
}
double received(const WaterPool &v){return v.kg+v.exportedKg;}
void shift(const Site &s,const World &wet,const Balance &ledger){
    auto shifted=wet,still=wet;
    auto &k=shifted.vessels;
    check(k.travelling.kg>0 && !k.overflow.kg && !k.missed.kg);
    check(!k.move(0,2));
    s.equal(shifted,still);
    check(k.move(0,1));
    auto other=s.reload(shifted);
    auto a=s.openings(shifted),b=s.openings(other),c=s.openings(still);
    for(int i=0;i<60;++i){
        // A moving batch drains from the old transit stock over two
        // seconds. Newly detached film cannot arrive in this same tick.
        auto old=k;
        auto fraction=old.travelling.kg<1.e-12?1.:1.-std::exp(-dt/2);
        auto portion=old.travelling.kg*fraction*.5;
        s.tick(shifted,a);s.tick(other,b);s.tick(still,c);
        // Recover the newly detached amount independently from the
        // excess film remaining after continuous six-second drainage.
        double arrival=std::max(0.,shifted.moisture.filmKg-.00035*World::glassArea)*std::expm1(dt/6);
        near(k.travelling.kg,old.travelling.kg-2*portion+arrival,1.e-13);
        near(k.travelling.joules,old.travelling.joules*(1-fraction)+arrival*4180*shifted.glassC(),1.e-10);
        near(k.missed.kg-old.missed.kg,portion,1.e-13);
        near(k.missed.joules-old.missed.joules,old.travelling.joules*fraction*.5,1.e-10);
        near(received(k.cups[0]),received(old.cups[0]),1.e-13);
        near(received(k.cups[1])-received(old.cups[1]),portion,1.e-13);
        check(!k.overflow.kg && !still.vessels.missed.kg);
        ledger.verify(shifted);ledger.verify(other);ledger.verify(still);
        if(!i)s.equal(shifted,other);
        if(i==29){
            check(k.travelling.kg>0 && k.missed.kg>0);
            other=s.reload(other);
            b=s.openings(other);
        }
    }
    s.equal(shifted,other);
    std::cout<<"in flight g "<<wet.vessels.travelling.kg*1000<<" missed g "<<k.missed.kg*1000<<"\n";
    check(k.missed.kg>0 && k.move(0,WaterKit::yard));
    shifted.apply(Action::rain);shifted.apply(Action::canopy);
    s.tick(shifted,s.openings(shifted));
    check(k.rainIn.kg==0);
    shifted.apply(Action::canopy);
    auto outside=s.openings(shifted);
    auto box=k.cavity(0);
    Vec span=box.hi-box.lo;
    for(int i=0;i<50*60;++i){
        s.tick(shifted,outside);
        ledger.verify(shifted);
    }
    near(k.rainIn.kg,50*span.x*span.z);
    near(k.cups[0].kg,1000*span.x*span.y*span.z);
    check(k.overflow.kg>.05);
    auto pour=k.cups[0];
    check(!shifted.stove->water().kg && shifted.stove->pourFrom(k.cups[0])==pour.kg);
    check(!k.cups[0].kg && shifted.stove->water().joules==pour.joules);
    ledger.verify(shifted);
    std::cout<<"rain kg "<<k.rainIn.kg<<" overflow kg "<<k.overflow.kg<<" poured kg "<<pour.kg<<"\n";
    s.reload(shifted);
}
void pan(const Site &s){
    auto w=fresh();
    while(w.refuel()){}
    auto &h=*w.stove;
    h.move(2,1);
    Balance ledger(w);
    check(h.pour());
    auto a=s.openings(w);
    w.apply(Action::fire);
    auto step=[&]{
        auto before=h.water();
        s.tick(w,a);
        auto &now=h.water();
        auto emitted=now.exportedKg-before.exportedKg;
        near(before.kg-now.kg,emitted);
        if(h.boilingRate()>0){
            near(emitted,h.boilingRate()*dt);
            near(now.exportedJ-before.exportedJ,emitted*(2257000+4180*100),1.e-7);
            if(now.kg)near(now.degrees(),100.);
        }
        ledger.verify(w);
    };
    int boil=0,dry=0;
    for(int i=1;i<=370*60;++i){
        step();
        if(!boil && h.boilingRate()>0)boil=i;
        if(!dry && !h.water().kg)dry=i;
        if(dry && i==dry+600)break;
    }
    std::cout<<"boil s "<<boil*dt<<" dry s "<<dry*dt<<" pan export J "<<h.water().exportedJ<<"\n";
    check(boil && dry>boil && !h.water().kg && !h.vapourRate());
    near(h.water().exportedKg,Hearth::doseKg);
    window(s,w,ledger);
    shift(s,w,ledger);
    auto hot=h.temperature(Hearth::plate);
    check(h.pour() && h.water().degrees()==Hearth::doseC);
    ledger.verify(w);
    int again=0;
    for(int i=1;i<=60*120;++i){
        step();
        if(h.boilingRate()>0){again=i;break;}
    }
    std::cout<<"second boil s "<<again*dt<<" liquid kg "<<h.water().kg<<" plate C "<<hot<<" -> "<<h.temperature(Hearth::plate)<<"\n";
    check(again && h.water().kg>0 && h.temperature(Hearth::plate)<hot);
    near(h.water().kg+h.water().exportedKg,2*Hearth::doseKg);
}
void tap(const Site &s) {
    auto free=fresh();
    auto &k=free.vessels;
    check(k.move(0,WaterKit::tap));
    k.valve=4;
    Balance ledger(free);
    auto blocked=free;
    auto &v=blocked.vessels;
    v.board=true;
    auto a=s.openings(free),b=s.openings(blocked);
    check(a.tap.area==4./65536 && a.tap.area==b.tap.area);
    check(a.streamStop<k.cavity(0).hi.y && b.streamStop>v.cavity(0).hi.y);
    auto invalid=b;
    invalid.tap.area=-1;
    auto prior=blocked.saveCabin(s.origin);
    try {s.tick(blocked,invalid);check(false);}
    catch(const std::invalid_argument &){}
    check(blocked.saveCabin(s.origin)==prior);
    auto size=WaterKit::tank.hi-WaterKit::tank.lo;
    double section=size.x*size.z;
    double foot=1000*section*(WaterKit::throat.lo.y-WaterKit::tank.lo.y);
    double start=std::sqrt((k.reservoir.kg-foot)/(1000*section));
    double slope=.62*a.tap.area*std::sqrt(2*9.81)/(2*section);
    int stop=0;
    for(int i=1;i<=60*80;++i){
        s.tick(free,a);s.tick(blocked,b);
        ledger.verify(free);ledger.verify(blocked);
        auto root=std::max(0.,start-i*dt*slope);
        near(k.reservoir.kg,foot+1000*section*root*root);
        check(k.reservoir.kg==v.reservoir.kg && k.dischargeRate==v.dischargeRate);
        near(k.reservoir.kg+received(k.cups[0])+k.overflow.kg,4.);
        near(v.reservoir.kg+v.missed.kg,4.);
        check(!k.missed.kg && !v.cups[0].kg && !v.overflow.kg);
        if(!k.dischargeRate && !stop)stop=i;
    }
    check(stop==int(std::ceil(start/slope/dt))+1 && k.reservoir.kg==foot && !k.drainable());
    std::cout<<"jet stop s "<<stop*dt<<" caught kg "<<received(k.cups[0])<<" overflow "<<k.overflow.kg
             <<" blocked miss "<<v.missed.kg<<" heel "<<foot<<"\n";
}
void trial(Style style,const save::Bytes &bytes) {
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    check(t.checkpoint(w)==bytes);
    Site s(style,t);
    rainTrial(s,bytes);pan(s);tap(s);
    check(t.checkpoint(w)==bytes);
}
}
int main(int argc,char **argv){
    std::cout<<std::unitbuf;
    check(argc==1 || argc==3);
    if(argc==3){
        trial(Style::grid,save::read(argv[1]));
        trial(Style::mesh,save::read(argv[2]));
    }else{
        Walker w{};Terrain t;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visitEast(w,6);
        for(auto style:{Style::grid,Style::mesh})trial(style,t.checkpoint(w));
    }
}
