#include "terrain.hpp"
#include "lever_lab.hpp"
#include "basin_spill.hpp"
#include <iomanip>
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("hydro replay "+std::to_string(loc.line()));
}
void near(double a,double b,double eps=1.e-8,std::source_location loc=std::source_location::current()) {
    if(std::abs(a-b)<eps)return;
    std::cerr<<" saw "<<a<<" expected "<<b<<"\n";
    check(false,loc);
}
void reject(auto fn) {
    try {fn();}catch(const std::invalid_argument &){return;}
    check(false);
}
Liquid batch(double kg,double c=40) {return {kg,4180*kg*c};}
void equal(Liquid a,Liquid b) {
    near(a.kg,b.kg);
    near(a.joules,b.joules,1.e-5);
}
struct Site {
    Vec deck,pass;
};
Site survey(const Terrain &t) {
    auto &u=*t.uplands;
    auto &c=*u.crown;
    auto p=c.point(c.pass);
    p.y=u.top(p.x,p.z);
    check(Geology::solid(t.materialAt(p-Vec{0,.01,0})) && t.materialAt(p+Vec{0,.01,0})==Rock::air);
    Vec deck=p-Vec{18,0,5};
    // Extend the platform three metres to carry both 2 m square trays.
    for(int x=0;x<=12;x++)for(int z=-3;z<=10;z++)
        deck.y=std::max(deck.y,u.top(deck.x+x,deck.z+z));
    deck.y=std::ceil(16*deck.y)/16;
    for(int x=0;x<12;x++)for(int z=-3;z<10;z++) {
        auto a=deck+Vec{x+.5,.01,z+.5};
        auto d=u.first(a,{0,-1,0},100);
        check(d && t.materialAt(a)==Rock::air && Geology::solid(t.materialAt(a-Vec{0,*d+.01,0})));
        near(a.y-*d,u.top(a.x,a.z));
    }
    std::cout<<" deck "<<deck.y<<" pass "<<p.y;
    return {deck,p};
}
SettledBasin fill(Vec deck,Style style) {
    std::vector<Box> columns;
    constexpr int edge[]{0,2,4,8,10,12};
    for(int k=0;k<5;k++)columns.push_back({deck+Vec{double(edge[k]),double(k),0},
                                           deck+Vec{double(edge[k+1]),5,10}});
    SettledBasin b(columns);
    auto water=batch(100000);
    b.pour(water);
    equal(water,{});equal(b.inventory(),batch(100000));
    near(b.level()-deck.y,2.5);
    near(b.capacityKg(),360000.);
    // Project the accepted wet volume into the two scene providers.
    Scene wet;
    for(auto box:columns)if(box.lo.y<b.level()) {
        box.hi.y=b.level();
        if(style==Style::grid)gridBox(wet,box,1,0x1989cb);
        else meshBox(wet,box,1,0x1989cb);
    }
    // Orthographic material ID image of the open side. Put a dry
    // backplate behind the water so every pixel has a known first hit.
    auto front=wet;
    front.items.push_back({2,Box{deck+Vec{0,0,10},deck+Vec{12,5,10.125}},0xa48662});
    std::array<unsigned,96*40> pixels{};
    for(int j=0;j<40;j++)for(int i=0;i<96;i++) {
        auto eye=deck+Vec{(i+.5)/8.,(j+.5)/8.,-1};
        auto ray=front.first(eye,{0,0,1},12);
        check(ray.complete && ray.closestKnown);
        pixels[96*j+i]=ray.closestKnown->id;
    }
    for(int j=0;j<40;j++)for(int i=0;i<96;i++) {
        int span=j<8?16:j<16?32:j<20?64:0;
        check(pixels[96*j+i]==(i<span?1u:2u));
    }
    check(std::count(pixels.begin(),pixels.end(),1u)==640);
    double cubic=0;
    for(int x=0;x<12;x++)for(int z=0;z<10;z++) {
        int bed=x<2?0:x<4?1:x<8?2:x<10?3:4;
        Vec floor=deck+Vec{x+.5,0,z+.5};
        auto top=wet.first(floor+Vec{0,6,0},{0,-1,0},7);
        auto bottom=wet.first(floor-Vec{0,1,0},{0,1,0},7);
        check(top.complete && bottom.complete && bool(top.closestKnown)==(bed<3) &&
              bool(bottom.closestKnown)==(bed<3));
        if(bed<3) {
            near(top.closestKnown->metres,3.5);
            near(bottom.closestKnown->metres,bed+1.);
            cubic+=7-top.closestKnown->metres-bottom.closestKnown->metres;
        }
        for(int j=0;j<20;j++) {
            auto s=b.sample(floor+Vec{0,j*.25,0});
            check(s.has_value()==(j>=4*bed));
            if(!s)continue;
            double depth=std::max(0.,2.5-j*.25);
            near(s->depth,depth);near(s->gaugePa,9810*depth);
        }
    }
    near(cubic,100.);
    return b;
}
SpillField tray(bool lip) {
    std::vector<double> floors(64,.3);
    for(int i:{0,1,8,9})floors[i]=0;
    if(lip)floors[10]=.998;
    return SpillField(8,8,.25,1,floors,{9,1.5,.04,.01,{},false});
}
Liquid total(const SpillField &a) {
    Liquid out=a.tank().water;
    out.add(a.overflow());
    for(auto &p:a.falling())out.add(p.water);
    for(unsigned i=0;i<64;i++)out.add(a.tile(i).water);
    return out;
}
void jet(SettledBasin &donor,Vec base) {
    BasinSpill owner(tray(true));
    owner.feed(donor,12);
    auto &a=owner.activate();
    check(base.y+a.tank().releaseY<donor.level());
    auto control=a;
    double landing=0,heat=0;
    auto landed=[&] {
        auto out=a.overflow();
        for(unsigned i=0;i<64;i++)out.add(a.tile(i).water);
        return out;
    };
    int first[2]{};
    unsigned checks=0;
    for(int n=0;n<180;n++) {
        if(n==6) {
            check(a.falling().size()==6);
            a.aim(10);control.aim(10);
        }
        if(n==11) {
            auto saved=a.checkpoint();
            reject([&]{a.aim(64);});
            check(a.checkpoint()==saved && owner.settle().result==BasinSpill::Result::active);
            a=SpillField::restore(saved);
            check(a.falling().front().target==9 && a.falling().back().target==10);
        }
        // Flight uses pre-tick heads. Test every arrival independently
        // of both the frontier scheduler and its exhaustive control.
        Liquid due;
        for(auto &p:a.falling()) {
            double seconds=(p.age+1)/60.;
            auto &cell=a.tile(p.target);
            double particleY=base.y+1.5-4.905*seconds*seconds;
            double surfaceY=base.y+cell.floor+cell.water.kg/62.5;
            if(particleY<=surfaceY) {
                due.add(p.water);
                int i=p.target==10;
                if(!first[i])first[i]=n+1;
            }
        }
        auto prior=landed();
        auto q=a.advance(),r=control.advance(true);
        checks+=q.checked;
        check(r.checked==64 && a.checkpoint()==control.checkpoint());
        near(q.landedKg,due.kg);
        prior.add(due);
        equal(prior,landed());
        landing+=q.landedKg;heat+=due.joules;
        equal(total(a),batch(12));
        equal(a.overflow(),batch(a.overflow().kg));
    }
    check(first[1] && first[1]<first[0] && checks<180*64 && a.overflow().kg>0);
    check(a.tile(0).water.kg>0 && a.falling().empty());
    near(landing,12);near(heat,batch(12).joules,1.e-5);
    std::cout<<" jet ticks "<<first[1]<<"/"<<first[0]<<" overflow "<<a.overflow().kg<<" checks "<<checks;
}
void pond(SettledBasin &donor,Vec base) {
    using Status=BasinSpill::Result;
    BasinSpill a(tray(false));
    auto fullDonor=donor;
    BasinSpill reference(tray(false));
    auto step=[&] {
        a.advance();
        reference.activate().advance(true);
        check(a.checkpoint()==reference.checkpoint());
        for(unsigned i=0;i<64;i++) {
            auto x=a.tile(i),y=reference.tile(i);
            check(x.floor==y.floor && x.water.kg==y.water.kg && x.water.joules==y.water.joules);
            near(base.y+x.floor+x.water.kg/62.5,base.y+reference.activate().level(i));
        }
    };
    auto quiet=[&](double kg) {
        for(int i=0;i<240 && !a.resting();i++)step();
        check(a.resting());
        auto q=a.settle();
        check(q.result==Status::accepted && a.compact());
        equal(a.settled()->inventory(),batch(kg));
        step();
        std::cout<<" correction kg "<<q.absoluteKg;
        return q;
    };
    auto feed=[&] {
        a.feed(donor,4);
        reference.feed(fullDonor,4);
        auto bytes=a.checkpoint();
        auto stock=donor.inventory();
        reject([&]{a.feed(donor,4);});
        equal(stock,donor.inventory());
        check(bytes==a.checkpoint());
    };
    feed();
    check(quiet(4).absoluteKg>0);
    // A single deep square leaves an isolated wet trace on the
    // diagonal. A uniform projection would lose that boundary.
    auto corner=a;
    corner.activate().setFloor(0,-.1);
    for(int i=0;i<240 && !corner.resting();i++)corner.advance();
    auto detail=corner.checkpoint();
    auto result=corner.settle();
    check(result.result==Status::boundary && corner.checkpoint()==detail && !corner.compact());
    // Drain the shallow row into two adjoining lowered squares.
    // No water is deleted or handed to an implicit infinite sink.
    for(auto p:{&a,&reference})for(int i:{0,1})p->activate().setFloor(i,-.05);
    step();
    quiet(4);
    near(a.tile(0).water.kg+a.tile(1).water.kg,4);
    for(int i:{8,9})near(a.tile(i).water.kg,0);
    auto saved=a.checkpoint();
    a=BasinSpill(SpillField::restore(saved));
    check(a.checkpoint()==saved);
    step();
    check(a.settle().result==Status::accepted);
    feed();
    step();
    check(quiet(8).absoluteKg>0);
    for(int i:{0,1,8,9})check(a.tile(i).water.kg>0);
    for(auto p:{&a,&reference})p->activate().setFloor(2,0);
    step();
    check(a.tile(2).water.kg>0);
    equal(total(a.activate()),batch(8));
}
void line(SettledBasin &donor,Site site,const Terrain &t) {
    // Regulated ports at the sampled heights. Route the full bore
    // across a level gantry high enough to clear the accepted facets.
    Liquid warm{};
    donor.drain(12,warm);
    equal(warm,batch(12));
    Vec from=site.deck+Vec{1,0,5},to=site.pass+Vec{0,.25,0};
    from.y=donor.level();
    double gantry=from.y;
    auto &u=*t.uplands;
    for(int i=0;i<=17;i++)gantry=std::max(gantry,u.top(from.x+i,from.z)+.25);
    double length=17+(gantry-from.y)+(gantry-to.y),head=from.y-to.y;
    check(head>0 && from.z==to.z && from.x+17==to.x);
    constexpr double diameter=.016,opening=.00008;
    double cap=1000*length*std::numbers::pi*.008*.008;
    double perTick=1000*opening*std::sqrt(2*9.81*head)/60;
    check(cap<10 && cap>0);
    WaterLine hose({length,diameter,opening},{0,30,warm},{0,30,batch(8,12)},{batch(cap,12)});
    Liquid expected=warm;
    expected.add(batch(8+cap,12));
    auto audit=[&] {
        Liquid sum=hose.tank(0).water;
        sum.add(hose.tank(1).water);
        sum.add(hose.inventory());
        equal(sum,expected);
        near(hose.inventory().kg,cap);
    };
    audit();
    int turn=int(.4*cap/perTick),front=int(std::floor(cap/perTick))+1;
    check(turn>1 && turn<front);
    double displaced=0;
    int warmArrival=0;
    for(int stage=0;stage<3;stage++) {
        int sign=stage==1?-1:1;
        hose.control(1,head*sign);
        near(hose.rate(),60*perTick*sign);
        for(int k=0;k<(stage==2?front+3:turn);k++) {
            auto q=hose.advance();
            near(q.signedKg,sign*perTick);
            near(q.headLossJ,9.81*head*perTick);
            near(q.pressureWorkJ,q.headLossJ);
            double hot=sign<0?perTick:std::clamp(displaced+perTick-cap,0.,perTick);
            auto predicted=batch(hot);
            predicted.add(batch(perTick-hot,12));
            equal(q.delivered,predicted);
            displaced+=sign*perTick;
            if(stage==2 && q.delivered.joules>batch(perTick,12).joules+1.e-6 && !warmArrival)
                warmArrival=k+1;
            audit();
        }
        if(!stage) {
            check(hose.contents().size()==2);
            equal(hose.contents()[0],batch(turn*perTick));
            equal(hose.contents()[1],batch(cap-turn*perTick,12));
            auto saved=hose.checkpoint();
            hose=WaterLine::restore(saved);
            check(hose.checkpoint()==saved);
        }
        if(stage==1) {
            equal(hose.tank(0).water,warm);
            equal(hose.tank(1).water,batch(8,12));
            equal(hose.inventory(),batch(cap,12));
        }
    }
    check(front==warmArrival);
    hose.control(0,head);
    Liquid collector{};
    auto saved=hose.checkpoint();
    reject([&]{hose.rupture(collector,cap/2);});
    check(!collector.kg && saved==hose.checkpoint());
    hose.rupture(collector,cap+.001);
    equal(collector,batch(cap));
    check(hose.broken() && !hose.inventory().kg);
    reject([&]{hose.rupture(collector,2*cap);});
    std::cout<<" head m "<<head<<" bore kg "<<cap<<" turn tick "<<turn<<" front "<<front;
}

// Independently reconstruct the moving potential from absolute world
// elevations, subtracting a fixed datum at the hinge. The two equal dry
// carriages cancel. The 4 kg liquid reference stays constant even as the
// two water columns change height. The filled hose carries no moving load.
double energy(const LeverLab &lab,Vec base) {
    auto &w=*lab.line();
    auto &lever=lab.body();
    auto s=lever.state();
    double y=base.y+.93;
    double potential=0;
    double inertia=600*1.6*.08*.1*(1.6*1.6+.08*.08)/12;
    double mass=0;
    for(int i:{0,1}) {
        double kg=w.tank(i).water.kg;
        mass+=kg;
        auto pin=base+lab.pin(i);
        near(pin.y,y+(i?.8:-.8)*std::sin(s.angle));
        near(i?lever.loads().right:lever.loads().left,kg+4);
        double centre=pin.y-.284+.5*kg/25;
        potential+=9.81*(kg*(centre-(y-.284))+4*(pin.y-y));
        inertia+=(4+kg)*std::pow(.8*std::cos(s.angle),2);
    }
    near(mass,4);
    near(lab.potential(),potential);
    double kinetic=.5*inertia*s.omega*s.omega;
    near(lever.kinetic(),kinetic);
    Liquid water=w.tank(0).water;
    water.add(w.tank(1).water);water.add(w.inventory());
    double bore=1000*std::numbers::pi*.016*.016*(.8*(1+std::cos(.25))+2*(.93-.284-.2));
    equal(water,batch(4+bore,20));
    return potential+kinetic;
}
void beam(Style style,Vec base) {
    LeverLab lab(10),closed=lab;
    auto initial=energy(lab,base);
    double work=0,hydraulic=0;
    lab.key(' ');
    auto uninterrupted=lab;
    bool reversed=false;
    auto wet=[&] {
        auto scene=lab.scene(style,false);
        std::array<double,2> heights{-1,-1};
        for(auto &p:scene.items)if(p.color==0x1989cb) {
            auto b=p.bounds();
            int i=b.lo.x>0;
            heights[i]=std::max(heights[i],b.hi.y);
        }
        for(int i:{0,1}) {
            auto m=lab.line()->tank(i).water.kg;
            if(m>1.e-5)near(heights[i],lab.pin(i).y-.284+m/25);
            else check(heights[i]==-1);
        }
    };
    wet();
    for(int k=0;k<480;k++) {
        if(k==200 || k==340)for(auto p:{&lab,&uninterrupted})p->key(k==200?'D':'X');
        auto old=lab.body().state();
        double right=lab.line()->tank(1).water.kg;
        double left=lab.line()->tank(0).water.kg;
        double lift=-1.6*std::sin(old.angle);
        near(lab.line()->pressureHead(),lift);
        lab.advance();uninterrupted.advance();closed.advance();
        double shifted=lab.line()->tank(1).water.kg-right;
        // Integrate the linearly changing hydrostatic head at the old
        // pin elevations before rotating the beam with the new loads.
        hydraulic+=9.81*shifted*(lift+(left-right-shifted)/25.);
        near(hydraulic,lab.hydraulicLoss());
        if(k>=200 && k<340)work-=40*(lab.body().state().angle-old.angle);
        if(k>200 && lab.line()->tank(1).water.kg>right)reversed=true;
        near(work,lab.work());
        near(energy(lab,base)+lab.loss()+hydraulic,initial+work,1.e-7);
        if(k==43 || k==249) {
            auto bytes=lab.checkpoint();
            reject([&]{lab.advance(2);});
            check(lab.checkpoint()==bytes);
            lab=LeverLab::restore(bytes);
        }
        check(lab.checkpoint()==uninterrupted.checkpoint());
        if(k==199) {
            check(lab.resting() && lab.line()->tank(0).water.kg>3.999 && lab.body().state().angle==.25);
            wet();
        }
    }
    wet();
    check(closed.body().state().angle==.03 && closed.line()->tank(0).water.kg==2);
    check(reversed && lab.resting() && lab.body().state().angle==-.25 && lab.line()->tank(1).water.kg>3.999);
    check(work>0 && lab.loss()>0 && lab.hydraulicLoss()>0);
    std::cout<<" axle J "<<work<<" stops "<<lab.loss()<<" hydraulic "<<lab.hydraulicLoss()
             <<" delta E "<<energy(lab,base)-initial;
}
void run(const char *label,Style style,const save::Bytes &bytes) {
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    check(t.uplands && t.uplands->crown && t.world().regionSeed()==3701 && t.checkpoint(w)==bytes);
    std::cout<<label;
    auto site=survey(t);
    auto donor=fill(site.deck,style);
    jet(donor,site.deck+Vec{0,0,-3});
    pond(donor,site.deck+Vec{3,0,-3});
    equal(donor.inventory(),batch(99980));
    line(donor,site,t);
    equal(donor.inventory(),batch(99968));
    beam(style,site.deck+Vec{10,5,5});
    check(t.checkpoint(w)==bytes);
    std::cout<<" passed\n";
}
}
int main(int argc,char **argv) {
    std::cout<<std::unitbuf<<std::setprecision(10);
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
}
