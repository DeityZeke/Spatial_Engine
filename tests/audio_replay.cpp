#include "terrain.hpp"
#include "woodland_sound.hpp"
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing;
void check(bool ok, std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("audio_replay.cpp "+std::to_string(at.line()));
}
struct Level {
    double l{},r{};
    double sum() const{return l+r;}
};
// Each probe starts the same noise generators and envelopes.
Level render(SoundScene scene) {
    WoodlandSound mixer;
    std::vector<StereoFrame> samples(WoodlandSound::sampleRate/2);
    mixer.fill(samples,scene);
    Level a;
    for(auto [l,r]:samples){a.l+=double(l)*l;a.r+=double(r)*r;}
    return {std::sqrt(a.l/samples.size()),std::sqrt(a.r/samples.size())};
}
struct Site {
    const Terrain &t;
    Style style;
    Vec base;
    Walker ear(Vec local,double yaw=0) const {
        auto p=base+local;
        check(t.materialAt(p)==Rock::air);
        return {p-base,yaw,0};
    }
    void tick(World &w,const Openings &a) const {
        Shelter lot{w,a,base};
        tickShelters(std::span(&lot,1));
    }
};
void fire(const Site &s) {
    World w;
    w.windy=false;
    w.stove.emplace(false,true);
    auto a=build(s.style,w).air;
    auto mute=w;
    auto toggle=[&]{for(auto p:{&w,&mute})p->apply(Action::fire);};
    auto tick=[&]{s.tick(w,a);s.tick(mute,a);};
    auto hear=[&](Walker e){
        auto air=w.windAt(e.eye,w.draft(a),a.obstacles.get());
        air.velocity={}; // isolate the hearth from ventilation noise
        return render(listen(e,air,w.firePower(a)));
    };
    auto left=s.ear({-1.5,1.57,3.4});
    toggle();tick();toggle();tick();
    check(!hear(left).sum());
    double before=w.fuelJ();
    toggle();
    for(int i=0;i<60;++i)tick();
    auto l=hear(left),r=hear(s.ear({1.5,1.57,3.4})),turn=hear(s.ear(left.eye,std::numbers::pi));
    auto middle=hear(s.ear({0.,1.57,1.25}));
    check(middle.l==middle.r && middle.sum()<l.sum());
    auto far=hear(s.ear({2,1.57,-7.4}));
    std::cout<<" fire RMS "<<l.l<<"/"<<l.r<<" far "<<far.sum()<<" J "<<before-w.fuelJ()<<"\n";
    check(std::abs(before-w.fuelJ()-World::fullWatts)<1e-6);
    check(l.r>l.l && r.l>r.r && turn.l>turn.r && l.r==r.l);
    check(far.sum()>0 && far.sum()<l.sum()/20);
    tick();
    check(w.fuelJ()<before && w.fuelJ()==mute.fuelJ() && w.saveCabin(s.base)==mute.saveCabin(s.base));
}
void wind(const Site &s) {
    World w;
    w.stove.emplace(false,true);
    w.apply(Action::door);w.apply(Action::window);
    auto a=build(s.style,w).air;
    for(int sign:{1,-1}){
        if(sign<0)w.apply(Action::reverse);
        auto before=w.saveCabin(s.base);
        auto hear=[&](Vec p){
            auto e=s.ear(p);
            auto air=w.windAt(e.eye,w.draft(a),a.obstacles.get());
            auto scene=listen(e,air,w.firePower(a));
            check(!scene.fire);
            auto rms=render(scene);
            std::cout<<" "<<scene.windSpeed<<"/"<<rms.sum();
            return std::pair{air,rms};
        };
        std::cout<<" wind speed/RMS";
        auto [path,l]=hear({2,1.57,-7.4});
        auto [door,m]=hear({0,1.57,.25});
        auto [corner,n]=hear({-2,1.57,3.5});
        std::cout<<"\n";
        check(!path.indoors && door.indoors && corner.indoors);
        check(path.velocity.x*sign>0 && door.velocity.x*sign>0);
        check(length(door.velocity)>length(corner.velocity));
        check(l.sum()>m.sum() && m.sum()>n.sum() && (l.l-l.r)*sign>0 && (m.l-m.r)*sign>0);
        check(w.saveCabin(s.base)==before);
    }
}
void pan(const Site &s){
    World w;
    w.stove.emplace(false,true);
    w.stove->move(2,1);
    auto e=s.ear({1.25,1.57,3.5});
    auto &h=*w.stove;
    auto hear=[&]{return listen(e,{{},true},0,&h);};
    while(w.refuel()){}
    w.apply(Action::fire);
    auto a=build(s.style,w).air;
    int warm=0;
    while(warm<60*300 && h.temperature(Hearth::plate)<160){
        s.tick(w,a);
        ++warm;
    }
    std::cout<<" warm s "<<warm/60.<<" C "<<h.temperature(Hearth::plate);
    check(h.temperature(Hearth::plate)>=160 && !render(hear()).sum());
    auto silent=w;
    check(h.pour() && silent.stove->pour());
    check(h.water().kg==Hearth::doseKg && h.water().degrees()==Hearth::doseC);
    auto splash=hear();
    check(splash.sizzle>.9 && !splash.bubbles && render(splash).sum()>0);
    int onset=0,rolling=0;
    bool quiet=false;
    for(int i=1;i<=60*300 && rolling<120;++i){
        s.tick(w,a);s.tick(silent,a);
        auto a=hear();
        if(!a.sizzle && !a.bubbles)quiet=true;
        if(a.bubbles){
            check(quiet && !a.sizzle && h.boilingRate()>0 && std::abs(h.water().degrees()-100)<1e-7);
            if(!onset)onset=i;
            ++rolling;
        }else rolling=0;
    }
    std::cout<<" boil onset s "<<onset/60.<<" rolling RMS "<<render(hear()).sum()<<"\n";
    check(std::abs(hear().bubbles-(1-std::exp(-1500*h.boilingRate())))<1e-6);
    check(rolling==120 && render(hear()).sum()>0 && h.encode()==silent.stove->encode() &&
          w.saveCabin(s.base)==silent.saveCabin(s.base));
}
void tap(const Site &s) {
    World w;
    w.stove.emplace(false,true);
    auto &k=w.vessels;
    check(k.move(0,WaterKit::tap));
    k.valve=4;
    auto e=s.ear({5.0,1.32,2.19},-1.08);
    for(int stage=0;stage<3;++stage){
        k.board=stage==1;
        if(stage==2)check(k.move(0,WaterKit::yard));
        auto a=build(s.style,w).air;
        double held=k.cups[0].kg+k.cups[0].exportedKg,lost=k.missed.kg,res=k.reservoir.kg;
        for(int i=0;i<12;++i)s.tick(w,a);
        double delivered=k.cups[0].kg+k.cups[0].exportedKg-held,missed=k.missed.kg-lost;
        auto b=listen(e,{},0,nullptr,&k,&a);
        auto point=a.tap.centre;
        auto c=k.cavity(0);
        Vec size=c.hi-c.lo;
        point.y=stage==0?c.lo.y+k.cups[0].kg/(1000*size.x*size.z):stage==1?.828125:WaterKit::shelf;
        double range=std::max(1.,length(point-e.eye));
        double gain=1.65*std::sqrt((a.tap.centre.y-point.y)/.375)/range;
        std::cout<<" impact y "<<point.y<<" gain "<<gain<<"/"<<b.impactGain<<" cup "<<delivered<<" missed "<<missed<<"\n";
        check(std::abs(gain-b.impactGain)<1e-6 && b.wetImpact==(stage==0));
        auto other=b;
        other.wetImpact=!b.wetImpact;
        auto impact=render(b),control=render(other);
        check(b.wetImpact ? impact.sum()>control.sum() : impact.sum()<control.sum());
        Vec right{std::cos(e.yaw),0,-std::sin(e.yaw)};
        check(std::abs(.7*dot(right,point-e.eye)/range-b.impactPan)<1.e-6);
        check(std::abs(b.stream*b.stream-10*k.dischargeRate)<1.e-6);
        check(b.stream>.9 && impact.sum()>0 && res-k.reservoir.kg>.018);
        check(stage==0 ? delivered>.018 && !missed : std::abs(delivered)<1e-12 && missed>.018);
        check(std::abs(res-k.reservoir.kg-delivered-missed)<1.e-12);
    }
}
void trial(Style style,const save::Bytes &bytes) {
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    check(t.checkpoint(w)==bytes && t.basin());
    auto centre=t.basin()->regions[0].column(-87,640);
    check(bool(centre));
    double y=centre->height();
    check(Geology::solid(t.materialAt({-87,y-.01,640})) && t.materialAt({-87,y+.01,640})==Rock::air);
    // Use a level temporary deck above the whole listener route and fixture.
    double top=y;
    for(int i=-3;i<=5;++i)for(int j=-8;j<=5;++j){
        auto column=t.basin()->regions[0].column(-87+i,640+j);
        check(bool(column));
        top=std::max(top,column->height());
    }
    Site s{t,style,{-87,top,640}};
    check(t.materialAt(s.base+Vec{0,.86,3.79})==Rock::air);
    check(t.materialAt(s.base+WaterKit::throat.lo)==Rock::air);
    std::cout<<"ground "<<y<<" deck "<<top<<"\n";
    fire(s);wind(s);pan(s);tap(s);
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
