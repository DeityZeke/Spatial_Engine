#include "terrain.hpp"
#include "combustion_air.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using Gas=CombustionAir;
using Panels=std::shared_ptr<const AirPanels>;
constexpr Box world{{},{6,4,6}};
constexpr Vec source{2.75,.75,3.25},face{3,.75,3.25},other{3.25,.75,3.25};
constexpr double rate=4.5/3600,slot=1./16,dt=.05;
constexpr AirMixing law{.02,.04,.001,1e-6};
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("cadence replay "+std::to_string(loc.line()));
}
void near(double a,double b,double eps=1.e-8,std::source_location loc=std::source_location::current()) {
    if(std::abs(a-b)<eps)return;
    std::cerr<<" values "<<a<<" "<<b<<"\n";
    check(false,loc);
}
void cells(auto visit) {
    for(double x=.25;x<6;x+=.5)for(double y=.25;y<4;y+=.5)for(double z=.25;z<6;z+=.5)
        visit(Vec{x,y,z});
}
// A test screen at the pass. Fit its top to the adjacent shoulder on the
// half-metre solver lattice, retaining at least one row above the screen.
double survey(const Terrain &t) {
    auto &u=*t.uplands;
    auto &c=*u.crown;
    auto p=c.point(c.pass);
    auto height=[&](double x,double z) {
        double y=u.top(x,z);
        check(t.materialAt({x,y+.01,z})==Rock::air && Geology::solid(t.materialAt({x,y-.01,z})));
        auto hit=u.first({x,y+8,z},{0,-1,0},10);
        check(hit.has_value());
        near(*hit,8);
        return y;
    };
    double low=height(p.x,p.z),high=height(p.x-4,p.z+4);
    double h=std::min(3.5,.5*std::round(2*(high-low)));
    check(h>=2);
    std::cout<<" floor "<<low<<" shoulder "<<high<<" screen "<<h;
    return h;
}
struct Screen {
    Scene scene;
    Panels panels;
    Screen(Style style,double height,double gap) {
        auto slab=[&](double y,double top,double z,double end) {
            Box b{{3-1./32,y,z},{3+1./32,top,end}};
            unsigned id=unsigned(scene.items.size()+1);
            if(style==Style::grid)gridBox(scene,b,id,0);
            else meshBox(scene,b,id,0);
        };
        slab(0,.5,1,5);
        slab(1,height,1,5);
        slab(.5,1,1,3);
        slab(.5,1,3+gap,5);
        auto area=scene.opening({source-Vec{0,.25,.25},other+Vec{0,.25,.25}},0);
        check(area.has_value());
        near(area->area,gap*.5);
        panels=IndependentAir::panels(6,4,scene);
    }
};
struct Ledger {
    double joules{},grams{},deficit{},fuel{};
    void accept(const Gas::Work &w) {
        joules+=w.used.airJ-w.air.exported.joules;
        grams+=1000*w.used.sootKg-w.air.exported.smoke;
        deficit+=w.used.oxygenKg/FuelCharge::oxygenKgPerM3-w.exportedDeficit;
        fuel+=w.used.fuelKg;
        near(w.used.airJ,10.08e6*w.used.fuelKg);
    }
    void verify(const Gas &a) const {
        auto v=a.air().inventory();
        near(v.joules,joules,1e-6);
        near(v.smoke,grams,1e-10);
        near(a.deficit(),deficit,1e-11);
    }
};
// The no-mixing branch supplies the carried inventory. Independently
// integrate all six faces of every half-metre cell, including empty ones.
void receipts(const SharedAir &carried,const SharedAir &mixed,const SharedAir::Work &work,
              double height,double gap,std::span<const SharedAir::Deposit> deposits) {
    SharedAir::Contents gross;
    cells([&](Vec p) {
        auto old=carried.at(p),expected=old;
        for(int axis=0;axis<3;++axis)for(double sign:{-1.,1.}) {
            constexpr Vec step[]={{.5,0,0},{0,.5,0},{0,0,.5}};
            Vec q=p+step[axis]*sign;
            if(!world.contains(q))continue;
            double fraction=1;
            if(!axis && p.x+q.x==6 && p.y<height && p.z>1 && p.z<5)
                fraction=(p.y==.75 && p.z==3.25)?gap/.5:0;
            auto neighbour=carried.at(q);
            auto change=[&](double difference,double diffusivity,double band) {
                double amount=std::max(0.,std::abs(difference)-band*.125);
                return std::copysign(amount*diffusivity*dt/.25*fraction,difference);
            };
            double j=change(neighbour.joules-old.joules,law.heat,law.minK*AirField::capacity);
            double g=change(neighbour.smoke-old.smoke,law.soot,law.minGramsPerM3);
            expected.joules+=j;
            expected.smoke+=g;
            if(sign>0) {
                gross.joules+=std::abs(j);
                gross.smoke+=std::abs(g);
            }
        }
        for(auto d:deposits)if(p==d.point) {
            expected.joules+=d.amount.joules;
            expected.smoke+=d.amount.smoke;
        }
        near(mixed.at(p).joules,expected.joules,1e-10);
        near(mixed.at(p).smoke,expected.smoke,1e-12);
    });
    near(gross.joules,work.mixed.joules,1e-10);
    near(gross.smoke,work.mixed.smoke,1e-12);
}
void pulse(Panels screen,double height,double gap) {
    SharedAir indexed(6,4,world,{},{.pitch=.5,.threshold=1,.persistent=true});
    auto lookup=indexed,events=indexed;
    auto slow=law,due=law;
    slow.indexed=false;
    due.schedule=AirMixing::Schedule::events;
    double j=0,g=0,positive=0,negative=0;
    size_t crossing=0;
    for(int i=0;i<28;++i) {
        double wind=i<2?0:i<14?.35:-.35;
        SharedAir::Deposit seed[]={{i?other:source,{.01,i?-60.:0.}}};
        auto d=std::span(seed).first(i==0 || i==14?1:0);
        auto carried=indexed;
        auto control=carried.advance(dt,wind,screen);
        auto a=indexed.advance(dt,wind,screen,d,law);
        check(a.exported==control.exported);
        receipts(carried,indexed,a,height,gap,d);
        auto b=lookup.advance(dt,wind,screen,d,slow);
        auto c=events.advance(dt,wind,screen,d,due);
        check(a.indexedMix && !b.indexedMix);
        crossing+=c.ownerCrossings;
        for(auto w:{&b,&c}) {
            check(a.exported==w->exported && a.mixTiles==w->mixTiles);
            near(a.mixed.joules,w->mixed.joules);
            near(a.mixed.smoke,w->mixed.smoke);
        }
        cells([&](Vec p) {check(indexed.at(p)==lookup.at(p) && indexed.at(p)==events.at(p));});
        j+=(i==14?-60.:0.)-a.exported.joules;
        g+=(d.empty()?0:.01)-a.exported.smoke;
        near(indexed.inventory().joules,j);
        near(indexed.inventory().smoke,g,1e-11);
        if(i==1) {
            // Independent first transfer from a single donor at rest.
            double fraction=gap/.5;
            double transfer=(.01-.125*law.minGramsPerM3)*dt*law.soot/.25;
            near(indexed.at(other).smoke,transfer*fraction,1e-11);
            near(a.mixed.smoke,transfer*(5+fraction),1e-11);
            near(a.mixed.joules,0);
        }
        if(i==15)check(a.mixed.joules>0 && a.mixed.smoke>0);
        if(i==12)positive=indexed.flux(face,0);
        if(i==24)negative=indexed.flux(face,0);
    }
    if(gap)check(positive>0 && negative<0 && crossing);
    else {near(positive,0);near(negative,0);}
    std::cout<<"\n gap "<<gap<<" flux "<<positive<<"/"<<negative<<" crossings "<<crossing;
}
void oxygen(Panels panels) {
    Gas grouped(6,4,world),fixed=grouped;
    grouped.groupOxygen(0);
    // Give the eight children identical, analytically known missing oxygen.
    for(auto a:{&grouped,&fixed})
        for(double x:{2.25,2.75})for(double y:{.25,.75})for(double z:{3.25,3.75})
            a->light({x,y,z},1e-8,rate);
    Ledger ga,gb;
    double least=1;
    for(int i=0;i<40;++i) {
        if(i==1)for(auto a:{&grouped,&fixed})for(unsigned id=0;id<8;++id)a->relocate(id,{1.75,.75,3.25});
        if(i==2)for(auto a:{&grouped,&fixed}) {
            a->setCharge(0,FuelCharge{},1.e6,rate);
            a->enable(0,true);
            a->relocate(0,source);
        }
        if(i==20)for(auto a:{&grouped,&fixed})a->relocate(0,other);
        auto step=[&](Gas &a) {return i<2?a.advance(0):a.advance(.2,panels,nullptr,law);};
        auto x=step(grouped),y=step(fixed);
        if(i==1)check(x.oxygenMerges==1 && grouped.oxygenStorage().coarse==1 && fixed.oxygenRecords()==8);
        if(i==2)check(x.oxygenSplits==1);
        ga.accept(x);gb.accept(y);
        ga.verify(grouped);gb.verify(fixed);
        near(x.used.fuelKg,y.used.fuelKg,1e-12);
        near(grouped.deficit(),fixed.deficit(),1e-12);
        cells([&](Vec p) {
            double fraction=grouped.oxygen(p);
            least=std::min(least,fraction);
            near(fraction,fixed.oxygen(p),1e-12);
        });
    }
    check(least<.209 && ga.fuel>1e-3);
    std::cout<<"\n minimum oxygen "<<least<<" deficit "<<ga.deficit<<" fuel "<<ga.fuel;
}
void breach(const Screen &shut,const Screen &open) {
    Gas a(6,4,world);
    a.configureMovement(200);
    a.light(source,.5,rate);
    for(int i=0;i<12;++i)a.advance(.35,shut.panels,nullptr,law);
    near(a.air().flux(face,0),0);
    auto opened=a.advance(.35,open.panels,nullptr,law);
    check(opened.air.movementTopology && a.air().flux(face,0)>0);
    auto bytes=a.checkpoint(Gas::History::pressure);
    bool invalid=false;
    try {(void)Gas::restore(bytes,shut.panels);} catch(const std::invalid_argument &){invalid=true;}
    check(invalid);
    auto b=Gas::restore(bytes,open.panels);
    // Distinct actual sight lines. Sample gas only as far as the visible surface.
    auto watch=[&](const Gas &gas,Walker w) {
        auto ray=open.scene.first(w.eye,w.forward(),3);
        check(ray.complete);
        double g=0;
        for(double d=0;d<(ray.closestKnown?ray.closestKnown->metres:3.);d+=.125)
            g+=gas.air().at(w.eye+w.forward()*d).smoke;
        return g;
    };
    constexpr double angle=1.5707963267948966;
    auto left=watch(a,{{1.25,.75,3.03125},angle,0});
    auto right=watch(b,{{4.25,.75,3.25},-angle,0});
    check(left>0 && left!=right);
    check(bytes==a.checkpoint(Gas::History::pressure) && bytes==b.checkpoint(Gas::History::pressure));
    for(int i=0;i<6;++i) {
        a.advance(.35,open.panels,nullptr,law);
        b.advance(.35,open.panels,nullptr,law);
        double q=a.air().flux(face,0);
        check(q>0 && q==b.air().flux(face,0));
        check(a.checkpoint(Gas::History::pressure)==b.checkpoint(Gas::History::pressure));
        if(!i)std::cout<<"\n resumed "<<q;
    }
}
struct Arrival {double seconds{},fuel{};};
Arrival ignition(Panels panels,unsigned rateHz) {
    Gas a(6,4,world);
    a.configureRate(rateHz);
    a.light(source,.5,rate);
    a.enable(0,false);
    constexpr uint64_t second=Gas::unitsPerSecond,ignite=37*second/1000;
    auto off=a.advanceTo(ignite,.35,panels,nullptr,law);
    check(!off.first.used.fuelKg && !off.second && a.timeUnits()==ignite);
    a.enable(0,true);
    Ledger ledger;
    double arrival=0;
    while(a.timeUnits()<2*second) {
        auto step=a.advanceTo(a.nextAppointment(),.35,panels,nullptr,law);
        ledger.accept(step.first);
        if(step.second)ledger.accept(*step.second);
        ledger.verify(a);
        if(!arrival && a.air().at(other).smoke>=1e-5)
            arrival=double(a.timeUnits())/second;
    }
    check(a.timeUnits()==2*second && arrival>.037 && arrival<2);
    near(ledger.fuel,rate*(2-.037),1e-11);
    near(.5-a.sources()[0].burner.fuel/10.08e6,ledger.fuel,1e-11);
    std::cout<<"\n "<<rateHz<<" Hz arrival "<<arrival<<" fuel "<<ledger.fuel;
    return {arrival,ledger.fuel};
}
void plume(Panels panels) {
    Gas hybrid(6,4,world),indexed=hybrid;
    auto mode=law;
    mode.schedule=AirMixing::Schedule::hybrid;
    // Start beyond the screen's projected support. A small exhausted
    // charge leaves a live gradient without calling for hot movement.
    for(auto a:{&hybrid,&indexed})a->light({.75,1.25,3.25},5e-7,rate);
    Ledger ledger;
    size_t awake=0,dense=0;
    for(int i=0;i<24;++i) {
        if(i==8)for(auto a:{&hybrid,&indexed})
            for(double x=.25;x<6;x+=1)for(double y=.25;y<4;y+=1)for(double z=.25;z<6;z+=1)
                a->light({x,y,z},1.e-5,rate);
        auto a=hybrid.advance(0,panels,nullptr,mode);
        auto b=indexed.advance(0,panels,nullptr,law);
        ledger.accept(a);ledger.verify(hybrid);ledger.verify(indexed);
        check(a.used.fuelKg==b.used.fuelKg && a.air.mixTiles==b.air.mixTiles);
        check(a.air.exported==b.air.exported && hybrid.checkpoint()==indexed.checkpoint());
        if(i<8)awake+=a.air.ownerCrossings;
        if(!i)check(!hybrid.air().at({1.25,1.25,3.25}).smoke);
        if(i==1)check(a.air.ownerCrossings && a.air.nextOwners &&
                      hybrid.air().at({1.25,1.25,3.25}).smoke>0);
        if(i>8 && !a.air.ownerChecks && a.air.mixTiles && a.air.indexedMix)++dense;
    }
    std::cout<<"\n sparse crossings "<<awake<<" dense "<<dense<<" records "<<hybrid.air().records();
    check(awake && dense && hybrid.air().records()>1000);
}
void draft(Panels panels) {
    Gas fresh(6,4,world),held=fresh,guarded=fresh;
    held.configureMovement(200);
    guarded.configureMovement(200,.2);
    for(auto a:{&fresh,&held,&guarded})a->light(source,.5,rate);
    double micros[3]{},peak=0,slotPeak=0,guardPeak=0;
    size_t holds=0,windRefresh=0,drift=0;
    bool reversed=false;
    Ledger totals[3];
    for(int i=0;i<40;++i) {
        auto step=[&](Gas &a,int k) {
            auto start=std::chrono::steady_clock::now();
            auto w=a.advance(reversed?-.35:.35,panels,nullptr,law);
            micros[k]+=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
            totals[k].accept(w);totals[k].verify(a);
            return w.air;
        };
        auto a=step(fresh,0),b=step(held,1),c=step(guarded,2);
        drift+=c.movementDrift;
        check(b.movementOldestMs<=200 && c.movementOldestMs<=200);
        check(a.projections && !a.movementHolds);
        if(reversed && !windRefresh) {
            check(b.movementWind && b.projections && !b.movementHolds && held.air().flux(face,0)<0);
            windRefresh=b.movementWind;
        }
        if(b.movementHolds && !reversed && i>=4) {
            check(held.air().flux(face,0)>0);
            reversed=true;
        }
        holds+=b.movementHolds;
        for(double y=.25;y<4;y+=.5)for(double z=.25;z<6;z+=.5) {
            Vec q{3,y,z};
            double error=std::abs(fresh.air().flux(q,0)-held.air().flux(q,0));
            peak=std::max(peak,error);
            guardPeak=std::max(guardPeak,std::abs(fresh.air().flux(q,0)-guarded.air().flux(q,0)));
            if(y==face.y && z==face.z)slotPeak=std::max(slotPeak,error);
        }
    }
    check(holds && windRefresh && drift && peak>0 && std::isfinite(peak));
    check(guardPeak<1.e-10 && peak<.001);
    std::cout<<"\n holds "<<holds<<" peak plane/slot "<<peak<<"/"<<slotPeak
             <<" drift "<<drift<<" guarded peak "<<guardPeak
             <<" us/step eager/held/guarded "<<micros[0]/40<<"/"<<micros[1]/40<<"/"<<micros[2]/40;
}
void run(const char *label,Style style,const save::Bytes &bytes) {
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    check(t.uplands && t.uplands->crown && t.world().regionSeed()==3701 && t.checkpoint(w)==bytes);
    std::cout<<label;
    double h=survey(t);
    Screen shut(style,h,0),open(style,h,slot);
    pulse(shut.panels,h,0);
    pulse(open.panels,h,slot);
    oxygen(open.panels);
    breach(shut,open);
    auto ref=ignition(open.panels,20);
    for(unsigned hz:{12,10}) {
        auto slower=ignition(open.panels,hz);
        near(slower.fuel,ref.fuel,1e-11);
        near(slower.seconds,ref.seconds,.25);
    }
    plume(open.panels);
    draft(open.panels);
    check(t.checkpoint(w)==bytes);
    std::cout<<" passed\n";
}
}
int main(int argc,char **argv) try {
    std::cout<<std::unitbuf<<std::setprecision(9);
    check(argc==1 || argc==3);
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(w,6);
    run("generated",Style::grid,t.checkpoint(w));
    if(argc==3) {
        run("grid",Style::grid,save::read(argv[1]));
        run("mesh",Style::mesh,save::read(argv[2]));
    }
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
