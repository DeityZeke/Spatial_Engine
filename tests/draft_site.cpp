#include "draft_site.hpp"
#include "condensed_air.hpp"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <source_location>
using namespace clearing;
static void check(bool ok,std::source_location here=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Draft site test failed at line "+std::to_string(here.line()));
}
static void rejected(DraftSite &s,const save::Bytes &bad) {
    auto before=s.checkpoint();
    try {s.restore(bad); check(false);} catch(const std::invalid_argument &) {}
    check(s.checkpoint()==before);
}
static void woodFire() {
    DraftSite s(true),copy(true),legacy;
    auto &w=*s.wood;
    auto fire=[&]() -> const Burner & {return s.air.fires.front();};
    auto near=[](double a,double b,std::source_location here=std::source_location::current()){check(std::abs(a-b)<1e-7,here);};
    double power=fire().model.watts;
    near(power,12600);
    for(unsigned i=0;i<3;++i) {
        auto left=w.remaining(fire(),i);
        near(left.waterKg,.5*w.moisture[i]);
        near(left.fuelKg+left.waterKg,.5);
        if(i) check(fire().model.watts<power);
        power=fire().model.watts;
        for(int tick=0;tick<100;++tick) s.step();
        s.swapBundle();
    }
    auto u=w.spent(fire());
    near(u.fuelKg+u.waterKg,15*4.5/3600);
    near(u.waterKg,5*4.5/3600*.6);
    near(u.releasedJ,u.airJ+u.radiantJ+u.materialJ+u.dryingJ);
    near(u.airJ,s.air.generated.joules);
    double stock=fire().fuel;
    s.cycleRate();
    near(fire().model.watts,2800);
    s.swapBundle();s.swapBundle();s.swapBundle();
    near(fire().fuel,stock);
    auto saved=s.checkpoint();
    rejected(legacy,saved);
    rejected(copy,legacy.checkpoint());
    // Header followed by held, axis and three cursor coordinates.
    // Change selected index, feed, active slot or parked stock, then
    // repair the checksum to exercise the cross-owner checks.
    for(int byte:{28,32,36,50}) {
        auto bad=saved;
        bad[byte]^=128;
        records::Writer hash;
        hash.put(records::checksum(records::View(bad).subspan(8)));
        std::copy(hash.data.begin(),hash.data.end(),bad.begin()+4);
        rejected(copy,bad);
    }
    copy.restore(saved);
    for(int i=0;i<40;++i) {s.step();copy.step();}
    check(copy.checkpoint()==s.checkpoint());
    DraftSite open(true),sealed(true);
    auto oxygen=[](const DraftSite &site) {
        return site.air.at(site.air.fires.front().position).oxygen;
    };
    sealed.arrange(3);
    for(int i=0;i<7200;++i) {open.step();sealed.step();}
    check(sealed.air.fires[0].fuel>open.air.fires[0].fuel);
    check(oxygen(sealed)<.18 && oxygen(open)>.18);
    for(int i=0;i<800;++i) {open.step();sealed.step();}
    near(open.wood->spent(open.air.fires.front()).fuelKg,.5);
    auto produced=open.air.generated;
    for(int i=0;i<2;++i) open.step();
    near(open.air.generated.joules,produced.joules);
    auto empty=[&]() -> const Burner & {return open.air.fires.front();};
    check(!empty().on && !empty().fuel);
    near(open.wood->spent(empty()).fuelKg,.5);
    copy.restore(open.checkpoint());
    open.swapBundle();
    check(!empty().on && empty().fuel>0);
    open.swapBundle();open.swapBundle();
    check(!empty().on && !empty().fuel);
    sealed.arrange(6);
    for(int i=0;i<400;++i) sealed.step();
    check(oxygen(sealed)>.18);
    sealed.wood->validate(sealed.air);
}
static void panelParity() {
    DraftSite site(true);
    IndependentAir grid(6,6),mesh(6,6);
    grid.burners()=mesh.burners()=site.air.fires;
    site.arrange(3);
    site.axis=2;
    site.cursor[1]=1;
    site.cursor[2]=2;
    auto gridPolicy=IndependentAir::series(),meshPolicy=gridPolicy;
    for(int step:{203,41,32,28}) {
        if(step==41 || step==32) check(site.toggle());
        if(step==28) site.arrange(6);
        auto before=site.checkpoint();
        gridPolicy.panels=IndependentAir::panels(6,6,site.panelGeometry(Style::grid));
        meshPolicy.panels=IndependentAir::panels(6,6,site.panelGeometry(Style::mesh));
        gridPolicy.wind=meshPolicy.wind=.5;
        for(int i=0;i<step;++i) {
            grid.step(gridPolicy);mesh.step(meshPolicy);
        }
        check(grid.save()==mesh.save() && site.checkpoint()==before);
        auto soot=grid.at({2.75,1.75,1.75}).smoke;
        if(step==203) check(soot==0 && grid.exports().smoke==0);
        if(step==41) check(soot>0);
    }
}
// Exercise the player path with two independent headless oracles. The
// observed branch alternates views, saves, and samples every tick.
static void paired(Style style) {
    DraftSite lab(true,style),control(true);
    // Wood Fire normally starts with a shaft. Copy the identical initial
    // sheet identities and parked stock before advancing the standalone run.
    control.air=lab.air;
    control.cursor[1]=1;
    IndependentAir solo(6,6);
    solo.burners()=control.air.fires;
    auto policy=IndependentAir::series();
    auto run=[&](int ticks) {
        policy.panels=IndependentAir::panels(6,6,control.panelGeometry(style));
        policy.wind=control.air.wind;
        for(int i=0;i<ticks;++i) {
            lab.step();control.step();solo.step(policy);
            lab.series=!lab.series;
            auto f=lab.faces();
            auto probe=lab.selected(f);
            double sum=probe.low+probe.high+probe.whole;
            double expected=lab.series?lab.trial->flow.through(lab.axis,lab.target()):
                                      control.air.flow(lab.axis,lab.target());
            check(std::abs(sum-expected)<1e-10);
            check(lab.at(lab.fire().position).degrees>12);
            if(i%31==0) (void)lab.checkpoint();
        }
        check(lab.air.save()==control.air.save());
        check(lab.trial->field.save()==solo.save());
    };
    run(1203);
    check(lab.trial->field.exports().smoke==0);
    check(lab.toggle() && control.toggle());
    check(!lab.trial->fresh && lab.faces().empty());
    run(400);
    for(bool series:{false,true}) {
        lab.series=series;
        auto cut=lab.selected(lab.faces());
        check(cut.tiles.size()==4 && cut.high<0 && cut.low>0);
    }
    auto snapshot=lab.checkpoint();
    DraftSite resumed(true,style==Style::grid?Style::mesh:Style::grid);
    resumed.restore(snapshot);
    check(resumed.held==lab.held && !resumed.trial->fresh && resumed.faces().empty());
    check(resumed.checkpoint()==snapshot);
    rejected(resumed,control.checkpoint());
    rejected(control,snapshot);
    auto invalid=snapshot;
    invalid.back()^=1;
    rejected(resumed,invalid);
    // Damage only the second fuel account, repair the file checksum.
    invalid=snapshot;
    invalid[60]^=128;
    records::Writer hash;
    hash.put(records::checksum(records::View(invalid).subspan(8)));
    std::copy(hash.data.begin(),hash.data.end(),invalid.begin()+4);
    rejected(resumed,invalid);
    for(auto *s:{&resumed,&lab}) {
        check(s->toggle());
        s->setWind(.6);
        s->cursor[2]=2;
        s->moveFire();
        s->swapBundle();
        s->cycleRate();
        check(s->toggleFire() && s->toggleFire());
        for(int i=0;i<42;++i) s->step();
        s->arrange(6);
        for(int i=0;i<39;++i) s->step();
        check(s->wood->selected==1 && s->trial->wood.selected==1);
    }
    check(resumed.checkpoint()==lab.checkpoint());
    auto saved=lab.checkpoint();
    // Force a failure after staging the trial. Neither branch may advance.
    lab.air.fires.front().model.watts=-1;
    try {lab.step();check(false);} catch(const std::invalid_argument &) {}
    lab.air.fires.front().model.watts=resumed.air.fires.front().model.watts;
    check(lab.checkpoint()==saved);
}
static void measure(Style style) {
    using Clock=std::chrono::steady_clock;
    DraftSite lab(true,style);
    auto ms=[](auto start){return std::chrono::duration<double,std::milli>(Clock::now()-start).count();};
    auto run=[&](const char *stage,int steps) {
        std::vector<double> costs;
        double total=0,queries=0;
        for(int i=0;i<steps;++i) {
            auto start=Clock::now();
            lab.step();
            double t=ms(start);
            costs.push_back(t);total+=t;
            start=Clock::now();
            lab.series=i%2==0;
            auto cut=lab.selected(lab.faces());
            check(cut.tiles.size()<=4);
            queries+=ms(start);
        }
        std::sort(costs.begin(),costs.end());
        auto saved=lab.checkpoint();
        for(bool series:{true,false}) {
            lab.series=series;
            auto f=lab.fire();
            auto r=lab.at(f.position);
            auto u=lab.rack().spent(f);
            auto cut=lab.selected(lab.faces());
            std::cout<<(style==Style::grid?"grid":"mesh")<<','<<stage<<','<<steps<<','
                <<(series?"series":"control")<<','<<lab.air.ticks<<','<<r.degrees<<','<<r.oxygen<<','
                <<u.fuelKg<<','<<u.sootKg*1000<<','<<cut.low<<','<<cut.high<<','<<cut.whole<<','
                <<lab.lift()<<','<<total/steps<<','<<costs[steps*95/100]<<','<<queries/steps<<','
                <<saved.size()<<'\n';
        }
        check(saved==lab.checkpoint());
    };
    run("sealed",4000);
    check(lab.toggle());
    run("breach",400);
    check(lab.toggle());
    run("reseal",200);
    lab.arrange(6);
    run("shaft",600);
    lab.arrange(5);lab.cursor[1]=0;
    lab.setWind(.6);
    run("wind",400);
    lab.setWind(-.6);
    run("reverse",400);
}
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--lab") {
        std::cout<<std::setprecision(12)
            <<"style,phase,ticks,view,end_tick,source_C,source_oxygen,burned_kg,produced_soot_g,"
              "lower_m3_s,upper_m3_s,whole_m3_s,lift_m3_s,pair_mean_ms,pair_p95_ms,face_query_ms,save_bytes\n";
        measure(Style::grid);
        measure(Style::mesh);
        return 0;
    }
    paired(Style::grid);
    paired(Style::mesh);
    panelParity();
    woodFire();
    DraftSite a,b;
    for(int stage:{0,1,2,3,4,5,6,7,6,0}) {
        auto before=a.air.inventory();
        auto builds=a.air.graphBuilds;
        a.arrange(stage); b.arrange(stage);
        check(a.air.graphBuilds==builds);
        // Loading reconstructs every face from geometry in canonical order.
        b.restore(b.checkpoint());
        check(!b.lastHeat);
        check(a.air.links.size()==b.air.links.size());
        for(size_t j=0;j<a.air.links.size();++j) {
            auto x=a.air.links[j],y=b.air.links[j];
            check(x.a==y.a && x.b==y.b && x.axis==y.axis && x.area==y.area &&
                  x.distance==y.distance && x.rate==y.rate);
        }
        check(a.air.inventory().joules==before.joules && a.air.inventory().smoke==before.smoke);
        check(!a.scene(Style::grid).items.empty() && !b.scene(Style::mesh).items.empty());
        for(int i=0;i<80;++i) {
            auto exported=a.air.exported.joules;
            a.step();
            check(a.lastHeat && std::abs(a.air.exported.joules-exported-a.lastHeat->total())<1e-8);
            b.air.at({.25,1.25,3.75});
            b.air.step(true);
        }
        check(a.air.save()==b.air.save());
    }
    a.arrange(3);
    auto id=a.occupant(a.target());
    auto heat=a.air.sheets[id].owner.budget().stored;
    check(heat>0 && a.toggle() && a.air.editedFaces==4);
    b.step();
    b.restore(a.checkpoint());
    check(!b.lastHeat);
    check(b.held==id && b.target()==a.target());
    a.cursor[0]=1;
    check(a.toggle() && a.occupant(a.target())==id && a.air.sheets[id].owner.budget().stored==heat);
    check(a.air.editedFaces>0 && a.air.editedFaces<=4);
    b.restore(a.checkpoint());
    a.air.step(); b.air.step();
    check(a.air.save()==b.air.save());
    auto data=b.checkpoint();
    data.back()^=1;
    try {b.restore(data); check(false);} catch(const std::invalid_argument &) {}
    check(a.air.save()==b.air.save());
}
