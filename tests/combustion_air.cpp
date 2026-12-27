#include "combustion_air.hpp"
#include "combustion_fixture.hpp"
#include <iostream>
#include <source_location>

using namespace hearth_fixture;
namespace {
using R=SharedAir::Resolution;
constexpr double density=FuelCharge::oxygenKgPerM3;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Combustion air failure at line "+std::to_string(loc.line()));
}
void near(double a,double b,double eps=1e-11,std::source_location loc=std::source_location::current()) {
    check(std::abs(a-b)<eps,loc);
}
template<class F> void reject(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
// A joined pressure box may exceed the default per-region bound while
// still fitting the world. A rejected proposal must preserve the burn.
void regionBudget() {
    using E=CombustionAir::Execution;
    constexpr Box domain{{},{36,6,36}};
    reject([&]{CombustionAir bad(36,6,domain,R::fine,false,E::predicted,8,0);});
    reject([&]{CombustionAir bad(36,6,domain,R::fine,false,E::predicted,8,262145);});
    CombustionAir stock(36,6,domain);
    CombustionAir expanded(36,6,domain,R::fine,false,E::predicted,8,262144);
    CombustionAir control(36,6,domain,R::fine,false,E::indexed,8,14400);
    for(auto *a:{&stock,&expanded,&control}) {
        for(int z=4;z<=31;z+=3) for(int x=4;x<=31;x+=3)
            a->light({x+.25,.25,z+.25},1,rate);
        a->advance(0);
    }
    auto before=stock.air().inventory();
    auto deficit=stock.deficit(),left=stock.sources().front().burner.fuel;
    bool refused=false;
    try {stock.advance(0);} catch(const std::length_error &) {refused=true;}
    check(refused && stock.air().inventory()==before && stock.deficit()==deficit);
    for(auto &s:stock.sources()) check(s.burner.fuel==left);
    auto w=expanded.advance(0);
    control.advance(0);
    check(w.air.regions==1 && w.air.cells==14400 && w.air.gasDonors==100);
    check(expanded.air().inventory()==control.air().inventory() && expanded.deficit()==control.deficit());
}

// Translation must preserve local face indexing without turning a shared
// numerical snapshot into a shared volume, source, or transaction.
void equivalentPressure(TransportOptions options={}) {
    using E=CombustionAir::Execution;
    constexpr Box domain{{},{24,4,24}};
    constexpr Vec a{4.25,.25,4.25},b{16.25,.25,16.25},edge{1.25,.25,16.25};
    auto make=[&](E mode,R res=R::fine) {
        return CombustionAir(24,4,domain,res,false,mode,8,8192,ThermalFlow::Solver::separable,
                             CombustionAir::Coverage::dense,mode==E::equivalent?options:TransportOptions{});
    };
    auto candidate=make(E::equivalent),control=make(E::predicted);
    for(auto *p:{&candidate,&control}) {
        p->light(a,.5,rate);
        p->light(b,1,rate);
        // Same tile dimensions and thermal forcing, but an open -X face.
        p->light(edge,1,rate);
    }
    Scene barrier;
    gridBox(barrier,{{4.46875,0,4},{4.53125,1,5}},1,0);
    auto panel=IndependentAir::panels(24,4,barrier);
    for(int i=0;i<100;++i) {
        if(i==34) for(auto *p:{&candidate,&control}) p->enable(1,false);
        if(i==38) for(auto *p:{&candidate,&control}) p->enable(1,true);
        double speed=i>=20 && i<24?.2:0;
        auto walls=i>=55 && i<62?panel:nullptr;
        auto x=candidate.advance(speed,walls),y=control.advance(speed,walls);
        auto &w=x.air;
        check(w.regions==y.air.regions && w.cells==y.air.cells);
        check(w.solves+w.skippedSolves==y.air.solves && w.rows+w.skippedRows==y.air.rows);
        check(w.operators+w.sharedBuilds==y.air.operators);
        check(w.exported==y.air.exported && x.exportedDeficit==y.exportedDeficit);
        auto &f=candidate.air();
        check(f.inventory()==control.air().inventory() && candidate.deficit()==control.deficit());
        if(i==1) {
            check(w.regions==3 && w.sharedProjections==1 && w.sharedBuilds==1 && w.skippedSolves);
            if(options.commonFractions) {
                check(w.fractionRows==1 && w.fractionReplays==1);
                check(x.sharedDonors==2);
            }
            check(f.operatorAt(a)==f.operatorAt(b) && f.operatorAt(a)!=f.operatorAt(edge));
            check(!f.sameRegion(a,b) && f.sameRegion(b,b+Vec{0,.5,0}));
        }
        if(walls || i==35) check(!w.sharedProjections && !w.fractionReplays);
        for(auto p:{a,b,edge}) {
            for(int z=-2;z<=2;++z) for(int j=0;j<4;++j) for(int k=-2;k<=2;++k) {
                Vec q=p+Vec{.5*k,.5*j,.5*z};
                check(f.at(q)==control.air().at(q) && candidate.oxygen(q)==control.oxygen(q));
                for(int d=0;d<3;++d) for(double shift:{-.25,.25}) {
                    Vec c=q+Vec{d==0?shift:0,d==1?shift:0,d==2?shift:0};
                    check(f.flux(c,d)==control.air().flux(c,d));
                }
            }
        }
        for(int k=0;k<3;++k)
            check(candidate.sources()[k].burner.fuel==control.sources()[k].burner.fuel);
    }

    for(auto resolution:{R::fine,R::core}) {
        // Leave at least one metre beyond every halo, including the last row.
        CombustionAir many(26,4,{{},{26,4,26}},resolution,false,E::equivalent);
        for(int i=0;i<36;++i)
            many.light({2.25+4*(i%6),.25,2.25+4*(i/6)},1,rate*(.5+i*.01));
        many.advance(0);
        auto w=many.advance(0).air;
        check(!w.sharedProjections && w.solves==36);
        if(resolution==R::fine) check(w.uncached==4 && w.operators==1 && w.sharedBuilds==35);
        else check(!w.uncached && w.operators==36);
    }

    auto pair=make(E::equivalent);
    for(auto p:{a,b}) pair.light(p,1,rate);
    pair.advance(0);
    pair.advance(0);
    auto held=pair;
    auto snapshot=pair.air().inventory();
    auto flow=pair.air().flux(b+Vec{0,.25,0},1);
    FuelProperties hot;
    hot.joules=1e10;
    auto id=pair.light(a,1,.1,FuelCharge(hot));
    reject([&]{pair.advance(0);});
    check(pair.air().inventory()==snapshot && pair.deficit()==held.deficit());
    check(pair.air().flux(b+Vec{0,.25,0},1)==flow);
    pair.enable(id,false);
    check(pair.advance(0).air.sharedProjections==1);
    check(held.air().inventory()==snapshot && held.air().flux(b+Vec{0,.25,0},1)==flow);
    held.advance(0);
    check(held.air().inventory()==pair.air().inventory() && held.deficit()==pair.deficit());
}

void background() {
    CombustionAir a(512,4,{{0,0,0},{512,4,512}});
    Vec end{511.75,3.75,511.75};
    check(!a.advance(-.75).air.cells && !a.oxygenRecords());
    near(a.oxygen(end),.209);
    reject([&]{a.oxygen({512,2,4});});
    reject([&]{a.light({512,2,4},1,1);});
    reject([&]{a.light(source,1,-1);});
    reject([&]{a.advance(2);});
    auto i=a.light(end,rate*dt*.5,rate);
    auto first=a.advance(0);
    near(first.used.airJ,315);
    near(first.used.fuelKg,rate*dt*.5);
    near(a.sources()[i].intensity,.5);
    near(a.sources()[i].burner.fuel,0);
    near(a.oxygen(end),.209-rate*dt*.5*1.244/(density*.125));
    check(a.oxygenRecords()==1 && first.air.cells==0);
    auto next=a.advance(1);
    check(!next.used.airJ && !next.used.sootKg && !next.used.oxygenKg);
    near(a.deficit()+next.exportedDeficit,rate*dt*.5*1.244/density);
    check(next.exportedDeficit>0);
}
void independent() {
    // This fuel leaves a pressure-inactive temperature departure and no soot.
    FuelProperties p;
    p.radiantShare=.999999;
    p.materialShare=p.sootKg=0;
    CombustionAir a(6,4,world);
    a.light(source,dt*rate,rate,FuelCharge(p));
    auto panel=room(0,true);
    a.advance(0,panel);
    check(a.air().operatorAt(source) && a.oxygenRecords()==1);
    auto w=a.advance(.75);
    check(!w.air.cells && !a.air().operatorAt(source) && a.oxygenRecords()==2);
    double initial=rate*dt*1.244/density;
    near(a.oxygen(source),.209-initial*(1-.075)/.125);
    near(a.oxygen(source+Vec{.5,0,0}),.209-initial*.075/.125);
    near(a.deficit(),initial);
    check(a.air().inventory().smoke==0);
    double exported=0;
    for(int i=0;i<500;++i) exported+=a.advance(-.75).exportedDeficit;
    near(exported,initial);
    near(a.deficit(),0);
}
void relocation() {
    Box band{{0,0,16},{32,4,32}};
    Vec dest{3.25,.25,24.25};
    CombustionAir a(32,4,{{},{32,4,32}});
    size_t i=a.light(source,.1,rate);
    auto first=a.advance(0);
    auto gas=a.air().inventory();
    auto missing=a.deficit();
    double stock=a.sources()[i].burner.fuel;
    reject([&]{a.relocate(i,{32,0,0});});
    bool badIndex=false;
    try {a.relocate(1,dest);} catch(const std::out_of_range &) {badIndex=true;}
    check(badIndex && a.sources()[i].burner.position==source);
    a.enable(i,false);
    a.relocate(i,dest);
    check(a.sources()[i].burner.fuel==stock && !a.sources()[i].burner.on);
    check(a.sources()[i].last.airJ==first.used.airJ);
    check(a.air().at(source)==gas && a.air().at(dest)==SharedAir::Contents{});
    near(a.oxygen(dest),.209);
    auto c=a.census(band);
    check(c.heat==1 && c.soot==1 && c.hot==1 && c.outsideGas==1 && c.outsideOxygen==1);
    check(c.unprojectedGas==1 && c.unprojectedOxygen==1 && !c.outsideRegions);
    near(c.peakK,gas.joules/150);
    near(c.outsideJ,gas.joules);
    near(c.outsideG,gas.smoke);
    near(c.outsideDeficit,missing);
    check(!a.advance(0).used.fuelKg);
    c=a.census(band);
    check(c.outsideRegions==1 && !c.unprojectedGas && !c.unprojectedOxygen);
    a.enable(i,true);
    auto next=a.advance(0);
    near(a.air().at(dest).joules,next.used.airJ);
    near(a.deficit(),missing*2);
    near(a.census(band).outsideJ,gas.joules);
    check(a.advance(0).air.regions==2);
    a.relocate(i,source);
    check(a.sources()[i].burner.fuel<stock && a.air().at(dest).joules>0);
}
void groupedOxygen() {
    using Gas=CombustionAir;
    Gas empty(6,4,world);
    reject([&]{empty.groupOxygen(-1);});
    reject([&]{empty.groupOxygen(NAN);});
    reject([&]{Gas(6,4,world,Gas::Profile::reference).groupOxygen(1);});
    for(double band:{0.,1.}) {
        Gas a(6,4,world);
        a.groupOxygen(band);
        // Eight equal exhausted charges give an analytically uniform parent.
        // Move the burners away before allowing a merge.
        for(double x:{1.25,1.75}) for(double y:{1.25,1.75}) for(double z:{1.25,1.75})
            a.light({x,y,z},1e-8,rate);
        a.advance(0);
        auto total=a.deficit();
        check(a.oxygenRecords()==8 && total>0);
        for(unsigned i=0;i<8;++i) a.relocate(i,source);
        auto w=a.advance(0);
        check(w.oxygenMerges==1 && !w.oxygenShift && a.oxygenStorage().coarse==1);
        near(a.deficit(),total);
        near(a.oxygen({1.75,1.25,1.75}),.209-total);
        near(a.oxygen({2,.25,1.75}),.209);
        check(a.advance(0).idle);
        auto saved=a.checkpoint();
        auto reader=a;
        auto b=Gas::restore(saved);
        check(b.checkpoint()==saved);
        reject([&]{b.groupOxygen(1);});
        double sum=0;
        b.census(world,[&](Vec,Gas::Channel ch,double v){if(ch==Gas::Channel::oxygenDeficit) sum+=v;});
        near(sum,total);
        for(auto *g:{&a,&b}) {
            g->relocate(0,{1.75,1.25,1.25});
            g->setCharge(0,FuelCharge{},1,rate);
            g->enable(0,true);
            auto step=g->advance(0);
            check(step.oxygenSplits==1 && g->oxygenRecords()==8);
            near(g->deficit(),total+step.used.oxygenKg/density);
            near(g->oxygen({1.25,1.25,1.25}),.209-total);
        }
        check(a.checkpoint()==b.checkpoint() && reader.checkpoint()==saved);
        // A partially covered parent cannot seed its implicit children.
        auto c=Gas::restore(saved);
        c.advance(.25);
        near(c.oxygen({2.75,1.25,1.25}),.209);
        near(c.deficit(),total);
    }
    // Prescribe a small contrast with a controllable absolute deficit.
    // Low heating keeps the observation independent of pressure.
    for(auto mode:{Gas::Grouping::gradient,Gas::Grouping::nearAmbient})
        for(double base:{.2,4.}) {
            Gas trial(6,4,world);
            trial.groupOxygen(1,mode);
            FuelCharge fuel(FuelProperties{.joules=1000});
            for(double x:{1.25,1.75}) for(double y:{1.25,1.75}) for(double z:{1.25,1.75}) {
                double ppm=base+(x>1.5?.4:0.);
                trial.light({x,y,z},ppm*1e-6*.125*density/1.244,rate,fuel);
            }
            trial.advance(0);
            for(unsigned i=0;i<8;++i) trial.relocate(i,source);
            auto w=trial.advance(0);
            bool merged=base<1 || mode==Gas::Grouping::gradient;
            check(w.oxygenMerges==size_t(merged));
            near(w.oxygenWorstPpm,merged?.2:0);
            near(w.oxygenShift,merged?1e-7:0);
            near(trial.deficit(),(base+.2)*1e-6);
            near(trial.oxygen({1.25,1.25,1.25}),.209-(base+(merged?.2:0))*1e-6);
            auto bytes=trial.checkpoint();
            check(Gas::restore(bytes).checkpoint()==bytes);
        }

    // Hold a far, motionless history without allocating the intervening
    // air. Ignite a different position and account for both inventories.
    Gas far(512,512,{{},{512,512,512}});
    far.groupOxygen(1);
    far.light(source,1e-9,rate);
    far.advance(0);
    double prior=far.deficit();
    far.advance(0);
    check(far.advance(0).idle);
    far.light({450.25,.25,450.25},.5,rate);
    auto event=far.advance(0);
    near(far.deficit(),prior+event.used.oxygenKg/density);
    check(far.oxygenRecords()==2 && far.oxygenStorage().bytes()<4096);
    near(far.oxygen({220.25,.25,220.25}),.209);

    // Check local oxygen throughout movement, a changed opening and a
    // deferred pressure interval. Exact grouping changes reduction order.
    Gas a(6,4,world),b(6,4,world);
    a.groupOxygen(0);
    for(auto *g:{&a,&b}) g->light(source,.5,rate);
    bool deferred=false;
    double spent=0,out=0;
    for(int t=0;t<6000;++t) {
        if(t==400) for(auto *g:{&a,&b}) g->enable(0,false);
        auto w=a.advance(0);
        b.advance(0);
        spent+=w.used.oxygenKg/density;
        out+=w.exportedDeficit;
        near(spent,a.deficit()+out);
        near(a.deficit(),b.deficit());
        near(a.oxygen(source),b.oxygen(source));
        if(!w.air.deferredTiles || w.air.oldest<2) continue;
        deferred=true;
        auto bytes=a.checkpoint(Gas::History::pressure);
        auto reader=a;
        auto copy=Gas::restore(bytes);
        near(copy.deficit(),a.deficit());
        check(copy.checkpoint(Gas::History::pressure)==bytes);
        auto panels=room(.125,false);
        for(int j=0;j<30;++j) {
            double wind=j<15?.25:-.25;
            for(auto *g:{&a,&b,&copy}) g->advance(wind,panels);
            near(a.deficit(),b.deficit());
            near(a.deficit(),copy.deficit());
        }
        check(reader.checkpoint(Gas::History::pressure)==bytes);
        break;
    }
    check(deferred);
    auto id=a.light(source,1,.1,FuelCharge(FuelProperties{.joules=1e10}));
    auto before=a.checkpoint();
    reject([&]{a.advance(.5);});
    check(a.checkpoint()==before);
    a.enable(id,false);
    a.advance(.5);
}

void indexedMixing() {
    // The reference rebuilds the hash and stages the entire field. Mix
    // across a changed panel set and through both arrival and expiry.
    CombustionAir a(6,4,world),b(6,4,world);
    for(auto *gas:{&a,&b}) gas->light(source,.5,rate);
    auto walls=room(0,true);
    bool inserted=false,mixed=false;
    for(int i=0;i<240;++i) {
        if(i==65) walls=room(.125,false,true);
        if(i==105) walls.reset();
        if(i==135) {
            for(auto *gas:{&a,&b}) gas->enable(0,false);
            a=CombustionAir::restore(a.checkpoint(CombustionAir::History::pressure));
        }
        if(i==190) for(auto *gas:{&a,&b}) {
            gas->relocate(0,{1.25,.25,2.25});
            gas->enable(0,true);
        }
        AirMixing law{i<25?0.:.03375,i>=155 && i<185?0.:.0225,.001,1e-6};
        double wind=i>=100 && i<180?-.25:0;
        auto before=a.air().records();
        auto x=a.advance(wind,walls,nullptr,law).air;
        law.indexed=false;
        auto y=b.advance(wind,walls,nullptr,law).air;
        check(x.indexedMix && !y.indexedMix);
        check(x.mixed==y.mixed && x.exported==y.exported && x.mixTiles==y.mixTiles &&
              x.mixArrivals==y.mixArrivals && x.mixActive==y.mixActive);
        check(x.advectedKeys==y.advectedKeys && x.mixedKeys==y.mixedKeys && x.sourceKeys==y.sourceKeys);
        check(a.air().records()<=before+x.advectedKeys+x.mixedKeys+x.sourceKeys);
        inserted|=x.advectedKeys>0;
        mixed|=x.mixedKeys>0;
        if(i%20==0 || i==239) check(a.checkpoint()==b.checkpoint());
    }
    check(inserted && mixed);
    auto saved=a.checkpoint();
    double sums[3]{};
    a.census(world,[&](Vec p,CombustionAir::Channel c,double v){
        check(world.contains(p));
        sums[int(c)]+=v;
    });
    check(a.checkpoint()==saved);
    near(sums[0],a.air().inventory().joules,1e-8);
    near(sums[1],a.air().inventory().smoke);
    near(sums[2],a.deficit());

    // Quiet outside pressure coverage. An unchanged law skips the fixed
    // point, a smaller band wakes the old values on the very next step.
    CombustionAir tail(6,4,world);
    tail.light(source,1e-7,rate);
    AirMixing wide{.02,.01,1,1};
    tail.advance(0,{},nullptr,wide);
    auto quiet=tail.advance(0,{},nullptr,wide);
    check(!quiet.idle && !quiet.air.gasStaged && !quiet.air.gasPublished);
    check(tail.advance(0,{},nullptr,wide).idle);
    auto wake=tail.advance(0,{},nullptr,{.02,.01});
    check(!wake.idle && wake.air.mixedKeys && wake.air.mixed.joules>0);
}

void scheduledMixing() {
    using Gas=CombustionAir;
    using S=AirMixing::Schedule;
    for(auto mode:{S::events,S::hybrid}) for(unsigned width:{1,2}) {
        Gas a(6,4,world,Gas::Profile::experimental),b=a;
        for(auto *g:{&a,&b}) {
            g->groupOxygen(0);
            g->light(source,1e-7,rate);
        }
        std::shared_ptr<const AirPanels> walls;
        bool owned=false,dense=false;
        for(int i=0;i<150;++i) {
            if(i==15) walls=room(0,true);
            if(i==55) walls=room(.125,false,true);
            if(i==85) walls.reset();
            if(i==20) for(auto *g:{&a,&b}) g->light(source,.5,rate);
            if(i==100) a=Gas::restore(a.checkpoint(Gas::History::pressure));
            if(i==115) for(auto *g:{&a,&b}) g->relocate(1,{1.25,.25,2.25});
            AirMixing law{.03375,.0225,.001,1e-6,true,mode,width};
            double wind=i>=80 && i<105?-.25:0;
            if(i==120) {
                FuelProperties hot;
                hot.joules=1e10;
                for(auto *g:{&a,&b}) g->light(source,1,.1,FuelCharge(hot));
                auto before=a.checkpoint(Gas::History::pressure);
                reject([&]{a.advance(wind,walls,nullptr,law);});
                check(a.checkpoint(Gas::History::pressure)==before);
                for(auto *g:{&a,&b}) g->enable(2,false);
            }
            auto x=a.advance(wind,walls,nullptr,law).air;
            law.schedule=S::indexed;
            auto y=b.advance(wind,walls,nullptr,law).air;
            owned|=x.ownerChecks!=0;
            dense|=x.mixTiles && !x.ownerChecks;
            check(x.mixed==y.mixed && x.exported==y.exported && x.mixTiles==y.mixTiles);
            if(i%15==0 || i==149) check(a.checkpoint()==b.checkpoint());
        }
        check(owned && dense==(mode==S::hybrid));
    }
}
void mixingRestart() {
    constexpr AirMixing law{.02,.01,.001,1e-6};
    CombustionAir a(6,4,world);
    a.light(source,1e-7,rate);
    auto w=a.advance(0);
    a.advance(0);
    check(a.advance(0).idle);
    double deficit=a.deficit();
    auto first=a.advance(0,{},nullptr,law);
    check(!first.idle && !first.air.regions && first.air.mixTiles && a.air().records()>1);
    near(a.air().inventory().joules,w.used.airJ);
    near(a.deficit(),deficit);
    a.light(source,.5,rate);
    for(int i=0;i<25;++i) a.advance(0,{},nullptr,law);
    auto saved=a.checkpoint(CombustionAir::History::pressure);
    auto b=CombustionAir::restore(saved);
    reject([&]{a.advance(0,{},nullptr,{.9,0});});
    check(a.checkpoint(CombustionAir::History::pressure)==saved);
    for(int i=0;i<32;++i) {
        auto x=a.advance(.25,{},nullptr,law),y=b.advance(.25,{},nullptr,law);
        check(x.air.mixed==y.air.mixed && x.air.exported==y.air.exported);
    }
    check(a.checkpoint()==b.checkpoint());
}

// Weak departures survive many quiet publications, then move on the
// first windy tick. The activation threshold is not a disposal budget.
void quietHistory() {
    CombustionAir a(6,4,world);
    a.light(source,1e-7,rate);
    auto first=a.advance(0);
    auto gas=a.air().at(source);
    auto deficit=a.deficit();
    check(gas.joules==first.used.airJ && gas.smoke>0 && deficit>0 && !a.census(world).hot);
    for(int i=0;i<1200;++i) {
        auto w=a.advance(0);
        check(!w.air.regions && !w.used.fuelKg && a.deficit()==deficit && a.air().at(source)==gas);
        check(w.idle==(i>0));
        check(!a.sources()[0].last.fuelKg && !a.sources()[0].intensity);
        if(i) check(!w.air.direct && !w.air.gathered && !w.air.ordered && !w.oxygenBindings);
    }
    auto c=a.census(world);
    check(c.unprojectedOxygen==1 && c.unprojectedGas==1 && c.unprojectedJ==gas.joules);
    auto held=a;
    reject([&]{a.advance(2);});
    check(a.advance(0).idle);
    auto w=a.advance(1);
    check(!w.idle && !w.air.regions && w.air.gasDonors==1 && w.oxygenDonors==1);
    Vec east=source+Vec{.5,0,0};
    near(a.air().at(east).joules,.1*gas.joules);
    near(a.air().at(east).smoke,.1*gas.smoke);
    near(a.oxygen(east),.209-.1*deficit/.125);
    check(held.air().at(source)==gas && held.air().at(east)==SharedAir::Contents{});
    near(held.oxygen(east),.209);
    auto fresh=held;
    auto id=fresh.light(east,.1,rate);
    fresh.enable(id,false);
    check(fresh.advance(0).idle);
    fresh.enable(id,true);
    check(fresh.advance(0).used.airJ>0);
    check(fresh.advance(0).air.regions==1);
    check(held.advance(0).idle);
}

// Use the original scan as an exact differential oracle, including the
// order of floating point additions when multiple donors share a target.
void routes(R mode,CombustionAir::Execution execution) {
    using E=CombustionAir::Execution;
    Box extent{{},{16,4,8}};
    CombustionAir local(16,4,extent,mode,false,execution),scan(16,4,extent,mode,false,E::scan);
    Vec far{12.25,.25,3.25};
    for(auto *a:{&local,&scan}) {
        a->light(source,1,rate);
        a->light(far,1,rate);
        a->light({8.25,.25,3.25},1e-7,rate);
    }
    bool reused=false,joined=false,reduced=false,background=false;
    size_t replayed=0;
    for(int t=0;t<260;++t) {
        if(t==115) for(auto *a:{&local,&scan}) a->relocate(1,{6.25,.25,3.25});
        if(t==175) for(auto *a:{&local,&scan}) a->relocate(0,far);
        double wind=t<90 || t>=220?0:t<155?.5:-.75;
        auto before=local.air().records();
        auto x=local.advance(wind),y=scan.advance(wind);
        check(x.air.transfers==y.air.transfers);
        check(x.sharedDonors<=x.oxygenDonors && x.sharedFaces<=x.air.weights);
        if(execution==E::shared || execution==E::indexed || execution==E::incremental) check(x.air.preparedDonors==x.air.gathered);
        else check(!x.air.preparedBytes);
        replayed+=x.sharedFaces;
        check(x.air.gathered<=before && y.air.gathered==before*y.air.regions);
        check(x.air.regions==y.air.regions && x.air.exported==y.air.exported);
        check(x.used.fuelKg==y.used.fuelKg && x.exportedDeficit==y.exportedDeficit);
        check(local.air().inventory()==scan.air().inventory() && local.deficit()==scan.deficit());
        check(local.oxygenRecords()==scan.oxygenRecords() && local.air().records()==scan.air().records());
        reused|=t>1 && !x.air.routeBuilds && !x.oxygenBindings && !x.oxygenLayouts;
        reduced|=x.air.regions>=2 && x.air.gathered<y.air.gathered;
        joined|=t>115 && x.air.regions==1;
        background|=!wind && x.air.gasDonors<before && x.oxygenDonors<before;
        if(t%31==0 || t==259) {
            for(double u=.25;u<16;u+=.5) for(double v=.25;v<4;v+=.5) for(double z=.25;z<8;z+=.5) {
                Vec p{u,v,z};
                check(local.air().at(p)==scan.air().at(p) && local.oxygen(p)==scan.oxygen(p));
            }
        }
    }
    check(reused);
    check(reduced && background);
    check(joined);
    check((replayed>0)==(execution==E::shared));
}
// Grow around a live source with weak deposits on either side of it
// in key and arrival order. Recover the original order across wind changes.
void selective(CombustionAir::Execution mode) {
    using E=CombustionAir::Execution;
    Box box{{},{32,4,32}};
    CombustionAir a(32,4,box,R::fine,false,mode),scan(32,4,box,R::fine,false,E::scan);
    Vec left{.25,.25,.25},fire{16.25,.25,16.25},right{30.25,.25,30.25};
    for(auto *s:{&a,&scan}) {
        s->light(left,1e-7,rate);
        s->light(fire,1,rate);
        s->light(right,1e-7,rate);
    }
    auto step=[&](double wind) {
        auto x=a.advance(wind),y=scan.advance(wind);
        check(a.air().inventory()==scan.air().inventory() && a.deficit()==scan.deficit());
        check(a.air().records()==scan.air().records() && a.oxygenRecords()==scan.oxygenRecords());
        check(x.exportedDeficit==y.exportedDeficit && x.air.exported==y.air.exported);
        for(Vec p:{left,fire,right}) check(a.air().at(p)==scan.air().at(p) && a.oxygen(p)==scan.oxygen(p));
        return x;
    };
    step(0);
    auto frozen=a.air().at(right);
    size_t skipped=0,retries=0,appended=0,splices=0;
    for(int i=0;i<360;++i) {
        auto w=step(0);
        retries+=w.oxygenRetries;
        appended+=w.appended;
        splices+=w.orderCopies;
        if(w.air.gasPublished<a.air().records() && w.oxygenPublished<a.oxygenRecords()) {
            ++skipped;
            check(w.air.gasPublished==w.air.gasStaged && w.air.gasStaged==w.air.gasDonors);
            check(w.oxygenPublished==w.oxygenStaged && w.oxygenStaged==w.oxygenDonors);
        }
    }
    check(skipped && a.air().at(right)==frozen);
    if(mode==E::incremental) check(!retries && appended && splices);
    else check(retries>0);
    check(a.air().profile().peakSmoke==scan.air().profile().peakSmoke);
    check(a.air().inventory({{30,0,30},{31,1,31}})==frozen);
    // Fail after staging selected donors. A copied reader and the next
    // successful step must see the original committed values and order.
    FuelProperties hot;
    hot.joules=1e10;
    auto id=a.light(fire,1,.1,FuelCharge(hot));
    auto held=a;
    reject([&]{a.advance(0);});
    check(a.air().inventory()==held.air().inventory() && a.deficit()==held.deficit());
    check(a.sources()[id].burner.fuel==held.sources()[id].burner.fuel);
    a.enable(id,false);
    step(0);
    // Relighting on an existing quiet address must add to its old value.
    for(auto *s:{&a,&scan}) s->relocate(1,right);
    auto w=step(0);
    check(a.air().at(right).joules==frozen.joules+w.used.airJ);
    check(w.air.gasPublished==a.air().records() && w.oxygenPublished==a.oxygenRecords());
    check(step(0).air.regions==2);
    for(double wind:{.75,0.,-.5,0.}) for(int i=0;i<8;++i) step(wind);
    check(held.air().at(right)==frozen);
}
void movementDeadlines() {
    using Gas=CombustionAir;
    Gas reference(6,4,world,Gas::Profile::reference);
    reject([&]{reference.configureMovement(200);});
    // The clipped support occupies the whole domain once the source is hot.
    // Wind reversal establishes an unambiguous new 200 ms validity interval.
    constexpr Vec p{.75,.75,.75};
    Gas a(2,2,{{},{2,2,2}});
    reject([&]{a.configureMovement(501);});
    reject([&]{a.configureMovement(200,-1);});
    a.configureMovement(200);
    a.groupOxygen(0);
    a.light(p,1,rate);
    for(int i=0;i<4;++i) a.advance(-.5);
    reject([&]{a.configureMovement(400);});
    auto start=a.timeUnits();
    auto refresh=a.advanceTo(start+27*60,.5).first.air;
    check(refresh.movementWind==1 && refresh.projections==1);
    auto retained=a;
    auto saved=retained.checkpoint(Gas::History::pressure);
    auto unread=a;
    // Reconstruct the donor balance independently at the probe for each
    // held step. Wind is fixed, but donors and elapsed time change.
    constexpr Vec axes[]={{1,0,0},{0,1,0},{0,0,1}};
    auto missing=[&](Vec q) {return (AirField::oxygen-a.oxygen(q))*.125;};
    for(int ms:{50,100,150,200}) {
        uint64_t end=start+ms*60;
        double seconds=double(end-a.timeUnits())/Gas::unitsPerSecond;
        auto gas=a.air().at(p);
        double oxygen=missing(p);
        for(int d=0;d<3;++d) for(double side:{-1.,1.}) {
            Vec face=p+axes[d]*(side*.25);
            double outward=side*retained.air().flux(face,d);
            Vec donor=outward>0?p:p+axes[d]*(side*.5);
            double fraction=outward*seconds/.125;
            gas.joules-=fraction*a.air().at(donor).joules;
            gas.smoke-=fraction*a.air().at(donor).smoke;
            oxygen-=fraction*missing(donor);
        }
        auto w=a.advanceTo(end,.5).first;
        unread.advanceTo(end,.5);
        check(w.air.movementHolds==1 && !w.air.projections && !w.air.planned);
        near(a.air().at(p).joules,gas.joules+w.used.airJ,1e-8);
        near(a.air().at(p).smoke,gas.smoke+1000*w.used.sootKg);
        near(missing(p),oxygen+w.used.oxygenKg/density);
    }
    check(a.checkpoint(Gas::History::pressure)==unread.checkpoint(Gas::History::pressure));
    check(retained.checkpoint(Gas::History::pressure)==saved);
    auto due=a.advance(.5).air;
    check(due.movementExpired==1 && due.projections==1 && !due.movementHolds);
    for(bool on:{false,true}) {
        a.enable(0,on);
        auto change=a.advance(.5);
        check(change.air.movementSources==1 && !change.air.movementHolds);
        check((change.used.airJ>0)==on);
    }
}

void movementGeometry() {
    using Gas=CombustionAir;
    constexpr AirMixing law{.03375,.0225,.001,1e-6,true,AirMixing::Schedule::hybrid,2};
    Gas a(6,4,world);
    a.configureMovement(400);
    a.groupOxygen(0);
    auto vent=room(1,false),capped=room(1,true);
    a.light(source,1,rate);
    for(int i=0;i<60;++i) {
        auto w=a.advance(0,vent,nullptr,law);
        if(w.air.movementHolds && a.air().flux(flue,1)>0) break;
        check(i!=59);
    }
    // Cap the chimney between nominal transport appointments. No flow
    // from a previous publication can pass through the new barrier.
    auto end=a.nextAppointment();
    a.advanceTo(end-17*60,0,vent,nullptr,law);
    check(a.air().flux(flue,1)>0);
    auto sealed=a.advanceTo(end,0,capped,nullptr,law).first.air;
    check(sealed.movementTopology && !sealed.movementHolds);
    near(a.air().flux(flue,1),0);
    auto open=a.advance(0,vent,nullptr,law).air;
    check(open.movementTopology && a.air().flux(flue,1)>0);
    // Fail after staging a different wind. A retry must retain the last
    // committed clock, source budgets, movement and gas inventories.
    FuelProperties hot;
    hot.joules=1e10;
    auto id=a.light(source,1,.1,FuelCharge(hot));
    auto control=a;
    auto before=a.checkpoint(Gas::History::pressure);
    reject([&]{a.advance(-.5,vent,nullptr,law);});
    check(a.checkpoint(Gas::History::pressure)==before);
    for(auto *g:{&a,&control}) {
        g->enable(id,false);
        g->advance(0,vent,nullptr,law);
    }
    check(a.checkpoint(Gas::History::pressure)==control.checkpoint(Gas::History::pressure));
}

void movementRegions() {
    // Changes to the west slab leave the east pressure support intact.
    // Bridging the supports and removing the bridge changes both.
    constexpr Vec west{3.75,.25,2.25},east{15.75,.25,2.25};
    auto walls=[](bool edit,bool bridge) {
        Scene scene;
        auto slab=[&](double x,double height) {
            gridBox(scene,{{x-1./32,0,2},{x+1./32,height,3}},unsigned(scene.items.size()+1),0);
        };
        slab(4,edit?.5:1.);
        slab(16,1);
        if(bridge) for(int x=6;x<16;x+=2) slab(x,1);
        return IndependentAir::panels(20,4,scene);
    };
    CombustionAir a(20,4,{{},{20,4,6}});
    a.configureMovement(500);
    for(auto p:{west,east}) a.light(p,1,rate);
    auto split=walls(false,false),edit=walls(true,false),join=walls(true,true);
    double heat=0,soot=0,oxygen=0;
    auto step=[&](auto panels) {
        auto w=a.advance(0,panels);
        heat+=w.used.airJ-w.air.exported.joules;
        soot+=1000*w.used.sootKg-w.air.exported.smoke;
        oxygen+=w.used.oxygenKg/density-w.exportedDeficit;
        near(a.air().inventory().joules,heat,1e-7);
        near(a.air().inventory().smoke,soot);
        near(a.deficit(),oxygen);
        return w.air;
    };
    for(int i=0;i<4;++i) step(split);
    auto local=step(edit);
    check(local.regions==2 && local.movementTopology==1 && local.movementHolds==1);
    auto together=step(join);
    check(together.regions==1 && !together.movementHolds && a.air().sameRegion(west,east));
    auto apart=step(edit);
    check(apart.regions==2 && !apart.movementHolds && !a.air().sameRegion(west,east));
}

void movementAndPlans() {
    // A dense, weak residual qualifies for certified deferred transport.
    // Its own bounded appointment takes precedence until a wind change.
    CombustionAir a(2,2,{{},{2,2,2}}),baseline=a;
    a.configureMovement(400,1);
    for(auto *g:{&a,&baseline}) {
        g->groupOxygen(0);
        for(double x=.25;x<2;x+=.5) for(double y=.25;y<2;y+=.5) for(double z=.25;z<2;z+=.5)
            g->light({x,y,z},1e-6,rate);
        g->advance(0);
    }
    for(double wind:{0.,0.,.5}) {
        auto w=a.advance(wind).air;
        baseline.advance(wind);
        check(!w.movementHolds);
        if(wind) check(w.settledTiles==64 && w.movementRefreshes==1);
        else check(w.deferredTiles==64 && !w.movementRefreshes);
        check(a.air().inventory()==baseline.air().inventory() && a.deficit()==baseline.deficit());
    }
}

void cadence() {
    using E=CombustionAir::Execution;
    reject([]{CombustionAir a(6,4,world,R::fine,false,E::movement,0);});
    reject([]{CombustionAir a(6,4,world,R::fine,false,E::interval,33);});
    // A weak pulse with no soot has no three-channel plan. It can
    // still reuse movement without materializing the missing property.
    CombustionAir sparse(6,4,world,R::fine,false,E::interval);
    FuelProperties clean;
    clean.sootKg=0;
    sparse.light(source,5e-6,rate,FuelCharge(clean));
    sparse.advance(0);
    auto firstPulse=sparse.advance(0);
    check(firstPulse.air.refusals==1 && !firstPulse.air.planned);
    check(sparse.advance(0).air.holds==1 && !sparse.air().inventory().smoke);
    for(auto method:{E::movement,E::interval,E::distributedMovement,E::distributedInterval,E::deferred,E::predicted}) {
        bool interval=method==E::interval || method==E::distributedInterval || method==E::deferred || method==E::predicted;
        CombustionAir a(6,4,world,R::fine,false,method),control(6,4,world,CombustionAir::Profile::reference),
                      single(6,4,world,R::fine,false,method,1);
        for(auto *p:{&a,&control,&single}) p->light(source,.5,rate);
        double heat=0,soot=0,deficit=0;
        bool ready=false;
        for(int i=0;i<10000;++i) {
            if(i==400) for(auto *p:{&a,&control,&single}) p->enable(0,false);
            auto w=a.advance(0);
            control.advance(0);
            auto base=single.advance(0);
            check(!base.air.holds && !base.air.planned);
            check(single.air().inventory()==control.air().inventory() && single.deficit()==control.deficit());
            heat+=w.used.airJ-w.air.exported.joules;
            soot+=1000*w.used.sootKg-w.air.exported.smoke;
            deficit+=w.used.oxygenKg/density-w.exportedDeficit;
            auto gas=a.air().inventory();
            near(gas.joules,heat,1e-6);
            near(gas.smoke,soot);
            near(a.deficit(),deficit);
            if(i<400) check(!w.air.holds && !w.air.renewals);
            if(w.air.oldest==2 && (!interval || w.air.planned)) {
                check(w.air.holds==1 && !w.air.solves && w.air.planBytes);
                check((w.air.planTiles==w.air.cells)==interval);
                ready=true;
                break;
            }
        }
        check(ready);
        auto held=a;
        auto first=a.air().at(source);
        auto second=a.advance(0);
        auto gain=a.air().at(source).joules-first.joules;
        check(second.air.oldest==3 && gain!=0);
        for(size_t i=4;i<=8;++i) {
            auto before=a.air().at(source);
            auto w=a.advance(0);
            check(w.air.oldest==i && w.air.holds==1);
            if(interval) {
                near(a.air().at(source).joules-before.joules,gain);
                check(w.air.exported==second.air.exported && w.exportedDeficit==second.exportedDeficit);
            }
        }
        check(a.advance(0).air.renewals==1);
        // Continue cooling from the same initial state as the control.
        // Compare a fixed probe and physical ledgers across many renewals.
        for(int i=0;i<7;++i) control.advance(0);
        for(int i=0;i<600;++i) {
            a.advance(0);
            control.advance(0);
            near(a.air().at(source).joules,control.air().at(source).joules,.01*150);
            near(a.oxygen(source),control.oxygen(source),1e-5);
            near(a.air().inventory().joules,control.air().inventory().joules,10);
        }
        for(int trigger=0;trigger<3;++trigger) {
            auto branch=held;
            if(trigger==0) branch.enable(0,true);
            auto w=branch.advance(trigger==1?.75:0,trigger==2?room(0,true):nullptr);
            check(!w.air.holds && !w.air.renewals && !w.air.planned && (w.air.solves || w.air.hits));
            check((w.used.airJ>0)==(trigger==0));
        }
        // Reject a new remote deposit after the scheduled region was staged.
        FuelProperties hot;
        hot.joules=1e10;
        auto id=held.light({.25,3.75,.25},1,.1,FuelCharge(hot));
        auto copy=held;
        reject([&]{held.advance(0);});
        for(auto *p:{&copy,&held}) {
            p->enable(id,false);
            check(p->advance(0).air.oldest==3);
        }
        check(held.air().inventory()==copy.air().inventory() && held.deficit()==copy.deficit());
    }
}

// Eight equal residuals. Relocating the same sources in reverse order
// changes insertion and donor order without changing spatial identity.
void distribution() {
    using E=CombustionAir::Execution;
    constexpr Box extent{{},{64,4,8}};
    auto site=[](int i){return Vec{3.25+8*i,.25,3.25};};
    for(auto mode:{E::distributedMovement,E::distributedInterval,E::equivalent}) {
        CombustionAir a(64,4,extent,R::fine,false,mode),reverse(64,4,extent,R::fine,true,mode);
        for(int i=0;i<8;++i) {
            a.light(site(i),5e-6,rate);
            reverse.light(site(7-i),5e-6,rate);
        }
        for(auto *p:{&a,&reverse}) {
            p->advance(0);
            auto first=p->advance(0);
            check(first.air.renewals==8 && first.air.expired==0 && !first.air.invalidated);
        }
        auto reader=a;
        auto snapshot=reader.air().inventory();
        for(int t=0;t<24;++t) {
            auto w=a.advance(0).air;
            auto other=reverse.advance(0).air;
            check(w.renewals==1 && w.expired==1 && w.holds==7 && !w.invalidated);
            check(w.renewTiles==w.largestRenewal && w.oldest<=8 && w.expired==other.expired);
            for(int i=0;i<8;++i) {
                Vec p=site(i);
                check(a.air().at(p)==reverse.air().at(p) && a.oxygen(p)==reverse.oxygen(p));
                check(reader.air().at(p).joules>0);
            }
        }
        check(reader.air().inventory()==snapshot);
        auto due=reader;
        FuelProperties bad;
        bad.joules=1e10;
        auto id=due.light({.25,3.75,.25},1,.1,FuelCharge(bad));
        reject([&]{due.advance(0);});
        due.enable(id,false);
        auto ref=reader.advance(0);
        auto retried=due.advance(0);
        check(ref.air.expired==1 && retried.air.expired==1);
        check(reader.air().inventory()==due.air().inventory() && reader.deficit()==due.deficit());

        auto gust=a;
        auto w=gust.advance(.5).air;
        check(w.invalidated==8 && !w.holds && !w.renewals && !w.planned);
        // Light one site. The other seven remain independently scheduled.
        auto fire=a.light(site(0),1,rate);
        auto restart=a.advance(0);
        check(restart.used.airJ>0 && restart.air.invalidated==1);
        check(restart.air.holds+restart.air.expired==7 && restart.air.oldest<=8);
        a.enable(fire,false);
        for(int t=0;t<20;++t) check(a.advance(0).air.oldest<=8);

        // Two independent supports become one after a bridge deposit.
        CombustionAir joined(16,4,{{},{16,4,8}},R::fine,false,mode);
        for(double x:{3.25,7.25}) joined.light({x,.25,3.25},5e-6,rate);
        joined.advance(0);
        check(joined.advance(0).air.renewals==2);
        joined.light({5.25,.25,3.25},5e-6,rate);
        check(joined.advance(0).air.holds==2);
        auto merged=joined.advance(0).air;
        check(merged.regions==1 && merged.invalidated==2 && !merged.holds && merged.oldest==1);
        for(int cycle=0;cycle<3;++cycle) {
            joined.light({5.25,.25,3.25},1e-6,rate);
            auto burn=joined.advance(0);
            check(burn.used.airJ>0 && burn.air.invalidated==1 && !burn.air.holds);
            check(joined.advance(0).air.renewals==1);
            check(joined.advance(0).air.holds==1);
        }
    }
}

void partialCoverage() {
    using C=CombustionAir::Coverage;
    using E=CombustionAir::Execution;
    auto make=[](C c,unsigned period,E mode=E::equivalent) {
        return CombustionAir(6,4,world,R::fine,false,mode,period,8192,ThermalFlow::Solver::separable,c);
    };
    reject([&]{make(C::sparse,8,E::indexed);});
    // A single donor cannot fill the dense plan. Exercise both its eager
    // fallback and the sparse plan, including held ceiling exports.
    for(auto coverage:{C::dense,C::sparse}) {
        auto air=make(coverage,8);
        air.light({3.25,3.75,3.25},5e-6,rate);
        auto pulse=air.advance(0);
        double released=0;
        for(int i=0;i<4;++i) {
            auto w=air.advance(0).air;
            check(bool(w.planned)==(coverage==C::sparse) && w.topJ>0 && (!i || w.holds));
            near(w.topJ,w.exported.joules);
            released+=w.topJ;
            near(air.air().inventory().joules+released,pulse.used.airJ,1e-8);
        }
    }
    // Wake an already deferred sparse window. Previous slices must be
    // settled before the first exchange and the combined ledger preserved.
    {
        auto a=make(C::sparse,8),b=make(C::sparseEager,8);
        for(auto *p:{&a,&b}) {
            p->light(source,5e-6,rate);
            for(int i=0;i<4;++i) p->advance(0);
        }
        for(auto *p:{&a,&b}) {
            auto w=p->advance(0,{},nullptr,{.02,.01});
            check(!w.air.planned && w.air.mixTiles && bool(w.air.settledTiles)==(p==&a));
            near(p->air().inventory().joules,5e-6*16.8e6*.6,1e-8);
        }
        check(a.air().inventory()==b.air().inventory() && a.deficit()==b.deficit());
    }
    auto compare=[](const CombustionAir &a,const CombustionAir &b) {
        check(a.air().inventory()==b.air().inventory() && a.deficit()==b.deficit());
        check(a.air().records()==b.air().records() && a.oxygenRecords()==b.oxygenRecords());
        check(a.air().inventory()==a.air().inventory(world));
        for(double z=.25;z<6;z+=.5) for(double y=.25;y<4;y+=.5) for(double x=.25;x<6;x+=.5) {
            Vec p{x,y,z};
            check(a.air().at(p)==b.air().at(p) && a.oxygen(p)==b.oxygen(p));
        }
    };
    // A removed hot plate leaves a thermal patch with no oxygen debit.
    // Mix in one real burn to exercise different receiver sets as well.
    for(bool mix:{false,true}) {
        Box plate{{2,0,2-1./32},{2.5,.5,2+1./32}};
        Scene scene;
        gridBox(scene,plate,1,0);
        auto panels=IndependentAir::panels(6,4,scene);
        auto solid=std::make_shared<MaterialAssembly>(SolidGeometry::boxes,1,Rigid{},
            std::vector<ThermalMaterial>{{plate,600,1600,.15,252}},12);
        auto a=make(C::sparse,8),b=make(C::sparseEager,8);
        for(auto *p:{&a,&b}) {
            AirMaterials material(panels,{{solid,true}});
            if(mix) p->light(source,5e-6,rate);
            p->advance(0,panels,&material);
        }
        auto start=a.air().inventory();
        bool held=false;
        for(int i=0;i<14;++i) {
            auto w=a.advance(0);
            b.advance(0);
            held|=w.air.deferredTiles && w.air.sparseRows;
            if(!mix) check(!a.oxygenRecords() && !a.deficit() && !w.air.newOxygen);
            if(!i) check(a.air().records()>a.oxygenRecords());
            compare(a,b);
            near(a.air().inventory().joules,start.joules);
        }
        check(held);
    }
    for(unsigned period:{8u,32u}) for(bool clean:{false,true}) {
        auto a=make(C::sparse,period),b=make(C::sparseEager,period);
        FuelProperties fuel;
        if(clean) fuel.sootKg=0;
        for(auto *p:{&a,&b}) p->light(source,5e-6,rate,FuelCharge(fuel));
        double out=0,soot=0,oxygen=0;
        for(unsigned tick=0;tick<=period+2;++tick) {
            auto w=a.advance(0),u=b.advance(0);
            auto &s=w.air;
            check(s.exported==u.air.exported && w.exportedDeficit==u.exportedDeficit);
            out+=s.exported.joules;
            soot+=s.exported.smoke;
            oxygen+=w.exportedDeficit;
            auto v=a.air().inventory();
            near(v.joules+out,5e-6*16.8e6*.6);
            near(v.smoke+soot,clean?0:5e-6*2.1);
            near(a.deficit()+oxygen,5e-6*1.244/density);
            if(clean) check(v.smoke==0);
            if(tick==1) {
                check(s.sparseWindows==1 && s.sparseRows<s.cells && s.newGas && s.newOxygen);
                check(a.air().records()==1+s.newGas && a.oxygenRecords()==1+s.newOxygen);
            }
            if(tick>=2 && tick<=period) {
                check(s.guardSkips==s.cells || tick==2);
                check(s.deferredTiles==s.sparseRows && s.deferredTiles && !u.air.deferredTiles);
                check(!w.oxygenPublished && !s.gasPublished);
            }
            if(tick==period+1) check(s.settledTiles && s.renewals);
            compare(a,b);
            if(tick!=4) continue;
            auto frozen=a;
            for(int event=0;event<4;++event) {
                auto x=a,y=b;
                if(!event) for(auto *p:{&x,&y}) p->light({4.25,.25,3.25},.1,rate);
                if(event==3) {
                    FuelProperties bad;
                    bad.joules=1e10;
                    auto id=x.light(source,1,.1,FuelCharge(bad));
                    reject([&]{x.advance(0);});
                    x.enable(id,false);
                    compare(x,frozen);
                }
                auto scene=event==2?room(0,true):nullptr;
                double wind=event==1?-.75:0;
                for(int j=0;j<5;++j) {
                    auto l=x.advance(wind,scene),r=y.advance(wind,scene);
                    if(!j && event<3) check(l.air.settledTiles && !l.air.holds);
                    check(l.air.exported==r.air.exported && l.exportedDeficit==r.exportedDeficit);
                    compare(x,y);
                }
                compare(frozen,b);
            }
        }
    }
}

// Cross the hot-parent threshold while cooling. Only one candidate has
// passive readers. A copy retained at age three must keep that logical time.
void evolution(unsigned period) {
    using E=CombustionAir::Execution;
    CombustionAir ref(6,4,world,R::fine,false,E::distributedIncremental,period);
    CombustionAir watched(6,4,world,R::fine,false,E::predicted,period),unread=watched;
    for(auto *p:{&ref,&watched,&unread}) p->light(source,.5,rate);
    auto compare=[](const CombustionAir &a,const CombustionAir &b) {
        check(a.air().inventory()==b.air().inventory() && a.deficit()==b.deficit());
        check(a.air().inventory(world)==b.air().inventory());
        check(a.air().profile().positiveJ==b.air().profile().positiveJ);
        check(a.census(world).hot==b.census(world).hot);
        check(a.oxygenRecords()==b.oxygenRecords() && a.air().records()==b.air().records());
        check(a.sources()[0].burner.fuel==b.sources()[0].burner.fuel);
        for(double x=.25;x<6;x+=.5) for(double y=.25;y<4;y+=.5) for(double z=.25;z<6;z+=.5) {
            Vec p{x,y,z};
            check(a.air().at(p)==b.air().at(p) && a.oxygen(p)==b.oxygen(p));
        }
    };
    bool tested=false,threshold=false;
    size_t lastHot=0;
    for(int tick=0;tick<10000;++tick) {
        if(tick==400) for(auto *p:{&ref,&watched,&unread}) p->enable(0,false);
        auto w=watched.advance(0),u=unread.advance(0),r=ref.advance(0);
        for(auto *s:{&w,&u}) {
            check(s->air.exported==r.air.exported && s->exportedDeficit==r.exportedDeficit);
            check(s->air.regions==r.air.regions && s->air.renewals==r.air.renewals);
            check(s->air.holds==r.air.holds && s->air.oldest==r.air.oldest);
        }
        check(w.air.guardSkips==u.air.guardSkips && w.air.settledTiles==u.air.settledTiles);
        auto hot=watched.census(world).hot;
        if(w.air.guardSkips) {
            check(!w.air.gathered && !w.air.gasPublished && !w.oxygenPublished);
            check(!w.air.gasDonors && !w.oxygenDonors && !w.air.settledTiles);
            threshold|=hot!=lastHot;
        }
        lastHot=hot;
        check(watched.air().inventory()==ref.air().inventory() && watched.deficit()==ref.deficit());
        check(watched.air().at(source)==ref.air().at(source) && watched.oxygen(source)==ref.oxygen(source));
        if(!tested && w.air.guardSkips && w.air.oldest==3) {
            auto reader=watched;
            compare(reader,ref);
            for(int event=0;event<4;++event) {
                auto a=reader,b=ref;
                if(event==0) for(auto *p:{&a,&b}) p->enable(0,true);
                double speed=event==1?.75:0;
                auto panels=event==2?room(0,true):nullptr;
                if(event==3) {
                    // Reject after settling through age three. Retry the
                    // original interval with no extra debit or skipped age.
                    FuelProperties bad;
                    bad.joules=1e10;
                    auto id=a.light(source,1,.1,FuelCharge(bad));
                    reject([&]{a.advance(0);});
                    compare(a,reader);
                    a.enable(id,false);
                }
                for(unsigned j=0;j<=period;++j) {
                    auto x=a.advance(speed,panels),y=b.advance(speed,panels);
                    if(!j && event<3) check(x.air.settledTiles && !x.air.holds);
                    check(x.air.exported==y.air.exported && x.exportedDeficit==y.exportedDeficit);
                    check(x.air.oldest==y.air.oldest && x.used.fuelKg==y.used.fuelKg);
                    compare(a,b);
                }
                compare(reader,ref);
            }
            tested=true;
        }
        if(tested && threshold && w.air.settledTiles) break;
    }
    check(tested && threshold);
    compare(unread,ref);
    compare(watched,ref);
}

void deferredJoin(CombustionAir::Execution method,bool grouped=false) {
    using E=CombustionAir::Execution;
    constexpr Box domain{{},{20,4,8}};
    auto a=grouped?CombustionAir(20,4,domain):CombustionAir(20,4,domain,R::fine,false,method);
    auto b=grouped?a:CombustionAir(20,4,domain,R::fine,false,E::distributedIncremental);
    if(grouped) a.groupOxygen(0);
    for(auto *p:{&a,&b}) for(double x:{3.25,15.25}) p->light({x,.25,3.25},.5,rate);
    auto step=[&] {
        auto w=a.advance(0),other=b.advance(0);
        check(a.air().inventory()==b.air().inventory());
        check(w.air.regions==other.air.regions && w.air.exported==other.air.exported);
        if(grouped) {
            near(a.deficit(),b.deficit());
            near(w.exportedDeficit,other.exportedDeficit);
        } else {
            check(a.deficit()==b.deficit() && w.exportedDeficit==other.exportedDeficit);
        }
        return w.air;
    };
    for(int t=0;t<10000;++t) {
        if(t==400) for(auto *p:{&a,&b}) for(int j:{0,1}) p->enable(j,false);
        auto w=step();
        if(w.regions!=2 || !w.guardSkips || w.guardSkips!=w.cells) continue;
        // Create new keys outside both pending regions, then join the
        // supports. Their old slot numbers may have changed by the join.
        for(double x=3.25;x<=15.25;x+=1) {
            Vec point{x,.25,3.25};
            if(!a.air().operatorAt(point)) for(auto *p:{&a,&b}) p->light(point,5e-6,rate);
        }
        auto bridge=step();
        check(bridge.deferredTiles && bridge.mergedGas);
        auto joined=step();
        check(joined.regions==1 && joined.settledTiles==bridge.deferredTiles);
        for(int i=0;i<30;++i) step();
        return;
    }
    check(false);
}

// Exercise both the full-coverage and sparse plan reductions after
// insertion, a support join, branch invalidation and an aborted proposal.
void retainedMembership() {
    using E=CombustionAir::Execution;
    using C=CombustionAir::Coverage;
    constexpr Box bounds{{},{24,4,24}};
    auto make=[](TransportOptions options,C coverage,E mode=E::equivalent) {
        return CombustionAir(24,4,{{},{24,4,24}},R::fine,false,mode,8,8192,
                             ThermalFlow::Solver::separable,coverage,options);
    };
    reject([&]{make({true},C::dense,E::indexed);});
    for(auto coverage:{C::dense,C::sparse}) {
        auto a=make({true,true},coverage),b=make({},coverage);
        for(auto *p:{&a,&b}) for(double x:{3.25,7.25,17.25}) p->light({x,.25,3.25},5e-6,rate);
        size_t inserts=0,retained=0,replay=0,saved=0,plans=0;
        for(int i=0;i<110;++i) {
            if(i==27) for(auto *p:{&a,&b}) p->light({5.25,.25,3.25},5e-6,rate);
            if(i==38) {
                auto held=a;
                FuelProperties bad;
                bad.joules=1e10;
                auto id=a.light({3.25,.25,3.25},1,.1,FuelCharge(bad));
                reject([&]{a.advance(0);});
                a.enable(id,false);
                check(a.air().inventory()==held.air().inventory() && a.deficit()==held.deficit());
            }
            if(i==63) for(auto *p:{&a,&b}) p->light({7.25,.25,3.25},1,rate);
            double wind=i>=75 && i<85?-.5:0;
            auto u=a.advance(wind),v=b.advance(wind);
            auto &s=u.air;
            inserts+=s.insertedInputs;
            retained+=s.retainedInputs;
            replay+=s.fractionReplays;
            plans+=s.planned;
            if(!s.routeTiles) saved+=v.air.routeTiles;
            check(s.exported==v.air.exported && s.holds==v.air.holds && s.regions==v.air.regions);
            check(u.exportedDeficit==v.exportedDeficit && u.used.fuelKg==v.used.fuelKg);
            check(a.air().inventory()==b.air().inventory() && a.deficit()==b.deficit());
            check(a.air().records()==b.air().records() && a.oxygenRecords()==b.oxygenRecords());
            for(double x=.25;x<bounds.hi.x;x+=.5) for(double y=.25;y<4;y+=.5)
                for(double z=1.25;z<6;z+=.5) {
                    Vec p{x,y,z};
                    check(a.air().at(p)==b.air().at(p) && a.oxygen(p)==b.oxygen(p));
                }
        }
        check(inserts && retained && saved && plans);
        if(coverage==C::dense) check(replay>0);
    }
    auto sync=make({true,true,true},C::dense);
    for(double x:{3.25,12.25}) sync.light({x,.25,3.25},5e-6,rate);
    sync.advance(0);
    for(int i=0;i<17;++i) {
        auto w=sync.advance(0);
        check(w.air.renewals==(i%8?0u:2u));
    }
}

void incrementalRouting() {
    using E=CombustionAir::Execution;
    // A new receiver in the middle of an ordered population must not
    // invalidate distant adjacency, even with a failed deposit and retry.
    Box bounds{{},{32,4,32}};
    for(bool timed:{false,true}) {
        CombustionAir a(32,4,bounds,R::fine,false,timed?E::distributedIncremental:E::incremental);
        CombustionAir b(32,4,bounds,R::fine,false,timed?E::distributedInterval:E::indexed);
        Vec far{25.25,.25,25.25},other{7.25,.25,3.25},bridge{5.25,.25,3.25};
        auto same=[&] {
            check(a.air().inventory()==b.air().inventory() && a.deficit()==b.deficit());
            check(a.air().records()==b.air().records() && a.oxygenRecords()==b.oxygenRecords());
            for(Vec p:{source,far,other,bridge}) {
                check(a.oxygen(p)==b.oxygen(p) && a.air().at(p)==b.air().at(p));
            }
        };
        auto step=[&](double wind=0) {
            auto x=a.advance(wind),y=b.advance(wind);
            check(x.air.exported==y.air.exported && x.exportedDeficit==y.exportedDeficit);
            check(x.used.fuelKg==y.used.fuelKg && x.air.holds==y.air.holds);
            check(x.air.expired==y.air.expired && x.air.regions==y.air.regions);
            same();
            return x;
        };
        for(auto *p:{&a,&b}) {
            p->light(far,5e-6,rate);
            p->light(source,5e-6,rate);
            p->light(other,5e-6,rate);
        }
        // Fill the far support first. A support still gaining new gas
        // tiles must be rediscovered even when its bounds stay fixed.
        for(int t=0;t<24;++t) step();
        for(auto *p:{&a,&b}) p->light(bridge,5e-6,rate);
        auto before=a.oxygenRecords();
        auto x=step();
        check(x.appended==a.oxygenRecords()-before && x.appended>0);
        auto y=step();
        check(y.air.regions==2 && y.retainedBoxes==1 && y.adjacentRows==x.appended);
        check(y.routeTiles<y.air.cells && y.air.retainedBoxes==1 && !y.oxygenRetries);
        for(int t=0;t<16;++t) step();
        auto copy=a;
        FuelProperties hot;
        hot.joules=1e10;
        auto bad=a.light({12.25,.25,12.25},1,.1,FuelCharge(hot));
        reject([&]{a.advance(0);});
        same();
        a.enable(bad,false);
        auto retry=step();
        check(copy.advance(0).air.exported==retry.air.exported);
        check(copy.deficit()==a.deficit() && copy.air().inventory()==a.air().inventory());
        for(auto *p:{&a,&b}) p->light(other,.1,rate);
        for(int t=0;t<48;++t) step();
        for(double wind:{.75,-.5,0.}) for(int t=0;t<12;++t) step(wind);
    }
}

void competition() {
    for(bool reverse:{false,true}) {
        CombustionAir a(6,4,world);
        // One demand is stock-limited to 10 g, the other requests 30 g.
        auto one=[&]{a.light(source,.01,1);};
        auto three=[&]{a.light(source,1,.6);};
        if(reverse) {three();one();} else {one();three();}
        auto w=a.advance(0);
        check(w.sharedLimits==1);
        double kg=.95*.209*.125*density/1.244;
        near(w.used.fuelKg,kg);
        near(a.sources()[reverse?1:0].last.fuelKg,.25*kg);
        near(a.sources()[reverse?0:1].last.fuelKg,.75*kg);
        near(a.oxygen(source),.209*.05);
        near(w.used.sootKg,.0021*kg);
        near(w.used.airJ,kg*16.8e6*.6,1e-8);
        near(a.advance(0).used.fuelKg,0); // starting concentration controls demand
    }
}
void rollback() {
    CombustionAir a(6,4,world);
    FuelProperties wet;
    wet.addedWaterKg=.25;
    a.light(source,.1,rate,FuelCharge(wet));
    auto v=a.advance(0,room(0,true)).used;
    near(v.waterKg,v.fuelKg*.25);
    near(v.releasedJ,v.airJ+v.materialJ+v.radiantJ+v.dryingJ,1e-9);
    // Force failure after staging both burns and oxygen transport.
    FuelProperties hot;
    hot.joules=1e10;
    auto id=a.light(source,1,.1,FuelCharge(hot));
    auto held=a;
    auto panel=room(1,false);
    reject([&]{a.advance(.5,panel);});
    check(a.air().operatorAt(source)==held.air().operatorAt(source));
    check(a.air().inventory()==held.air().inventory());
    check(a.deficit()==held.deficit());
    for(size_t i=0;i<2;++i) {
        check(a.sources()[i].burner.fuel==held.sources()[i].burner.fuel);
        check(a.sources()[i].last.airJ==held.sources()[i].last.airJ);
    }
    a.enable(id,false);
    held.enable(id,false);
    a.advance(.5,panel);
    held.advance(.5,panel);
    check(a.air().inventory()==held.air().inventory() && a.deficit()==held.deficit());
    CombustionAir huge(6,4,world);
    huge.light(source,1e30,rate);
    reject([&]{huge.advance(0);});
    check(!huge.oxygenRecords() && !huge.air().records());
}
void feedback(R mode) {
    auto sealed=room(0,true),vent=room(1,false),mesh=room(1,false,true);
    CombustionAir a(6,4,world,mode);
    a.light(source,.5,rate);
    double kg=0;
    for(int i=0;i<1800;++i) {
        auto w=a.advance(.5,sealed);
        kg+=w.used.fuelKg;
        check(!w.air.exported.smoke && !w.air.exported.joules && !w.exportedDeficit);
    }
    near(a.deficit(),kg*1.244/density);
    near(a.air().inventory().joules,kg*16.8e6*.6,1e-6);
    near(a.air().inventory().smoke,kg*2.1);
    near(a.oxygen({1.75,.25,3.25}),.209);
    check(a.sources()[0].intensity<.5);
    auto half=a,full=a,other=a;
    half.advance(0,room(.5,false));
    full.advance(0,vent);
    other.advance(0,mesh);
    double q=full.air().flux(flue,1);
    check(q>half.air().flux(flue,1) && half.air().flux(flue,1)>0);
    near(q,full.air().flux(inlet,0));
    near(q,other.air().flux(flue,1));
    near(full.oxygen(source),other.oxygen(source));
    // Passive scalars with the same source ratio must follow the same
    // projected faces, including when the operator changes under them.
    for(int i=0;i<180;++i) {
        full.advance(.5,vent);
        for(auto p:{source,Vec{3.25,2.25,3.25},Vec{3.25,2.75,3.25}}) {
            auto s=full.air().at(p);
            near(s.smoke*1.244/(2.1*density),(.209-full.oxygen(p))*.125);
        }
    }
    near(full.sources()[0].intensity,1);
    full.advance(.5,room(1,true));
    near(full.air().flux(flue,1),0);
    near(full.air().flux(inlet,0),0,1e-9);
}
}
int main() {
    regionBudget();
    equivalentPressure();
    equivalentPressure({true,true});
    retainedMembership();
    background();
    independent();
    relocation();
    groupedOxygen();indexedMixing();scheduledMixing();mixingRestart();quietHistory();
    using E=CombustionAir::Execution;
    for(auto e:{E::local,E::selective,E::soa,E::indexed,E::shared,E::incremental}) {
        routes(R::fine,e);
        routes(R::mixed,e);
        if(e!=E::local) selective(e);
    }
    movementDeadlines();
    movementGeometry();
    movementRegions();
    movementAndPlans();
    cadence();
    distribution();
    partialCoverage();
    evolution(8);
    evolution(32);
    deferredJoin(E::predicted);
    deferredJoin(E::equivalent);
    deferredJoin(E::equivalent,true);
    incrementalRouting();
    competition();
    rollback();
    for(auto r:{R::fine,R::mixed,R::core}) feedback(r);
}
