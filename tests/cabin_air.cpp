#include "condensed_air.hpp"
#include "fuel.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <source_location>
using namespace spatial;
using Trial=IndependentAir;
using Clock=std::chrono::steady_clock;
static void check(bool ok,std::source_location here=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Cabin air failure at line "+std::to_string(here.line()));
}
static double ms(Clock::time_point start) {
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}
static Box plate(int x,int y,int z,int axis) {
    Vec p{double(x),double(y),double(z)},n{double(axis==0),double(axis==1),double(axis==2)};
    return {p-n*(1./32),p+Vec{1,1,1}-n*(31./32)};
}
using Walls=std::vector<std::optional<Box>>;
static Walls closed() {
    Walls walls;
    for(int i=2;i<4;++i) for(int j=0;j<2;++j) {
        for(int p:{2,4}) {
            walls.push_back(plate(p,j,i,0));
            walls.push_back(plate(i,j,p,2));
        }
        if(i!=3 || j!=1) walls.push_back(plate(i,2,2+j,1));
    }
    for(int y=2;y<4;++y) for(int p:{3,4}) {
        walls.push_back(plate(p,y,3,0));
        walls.push_back(plate(3,y,p,2));
    }
    walls.push_back(plate(3,4,3,1));
    return walls;
}
static void remove(Walls &walls,Box b,double fraction=1) {
    auto i=std::find(walls.begin(),walls.end(),b);
    check(i!=walls.end());
    if(fraction==1) i->reset();
    else (*i)->lo.z+=fraction;
}
static Scene scene(const Walls &walls,bool mesh=false) {
    Scene s;
    unsigned id=1;
    for(auto &b:walls) if(b) (mesh?meshBox:gridBox)(s,*b,id++,0);
    return s;
}
constexpr Vec source{3.25,.25,3.25},eye{2.75,1.75,3.25};
constexpr Box cap{{3,4,3},{4,4.01,4}},inlet{{2,0,3},{2.01,1,4}},
              window{{4,1,3},{4.01,2,4}},breach{{2,1,2},{3,2,2.01}};
static const FuelCharge wood;
static bool report;
struct Reading {double power,oxygen,smoke,lift,inflow,windowFlow,breachLow,breachHigh,escaped;};
template<class Field>
static Reading run(Field &a,const Walls &walls,const char *name,int steps,double wind=0) {
    constexpr bool control=std::is_same_v<Field,AirField>;
    auto policy=Trial::series();
    Trial::Flow flow;
    auto start=Clock::now();
    if constexpr(control) {a.layout(walls);a.wind=wind;}
    else {policy.panels=Trial::panels(6,6,scene(walls));policy.wind=wind;}
    double edit=ms(start);
    auto exports=[&]() {if constexpr(control) return a.exported;else return a.exports();};
    auto production=[&]() {if constexpr(control) return a.generated;else return a.production();};
    auto burner=[&]() {
        if constexpr(control) return a.fires.front();else return a.burners().front();
    }();
    double fuel=burner.fuel,watts=burner.model.watts;
    auto initial=production();
    double total=exports().joules,peak=0,ledger=0,power=0,map=0,transfer=0;
    size_t rows=0,built=0,reused=0;
    std::vector<double> times;
    for(int i=0;i<steps;++i) {
        BoundaryHeat q;
        Trial::Profile p;
        double before=production().joules;
        start=Clock::now();
        if constexpr(control) a.step(false,nullptr,&q);
        else a.step(policy,&p,i+1==steps?&flow:nullptr,&q);
        times.push_back(ms(start));
        rows+=p.pressureRows;built+=p.builtRanges;reused+=p.reusedRanges;
        map+=p.mapping;transfer+=p.transfer;
        total+=q.total();
        power=(production().joules-before)/(watts*AirField::dt);
        auto r=a.residual();
        peak=std::max(peak,std::abs(r.joules));
        ledger=std::max(ledger,std::abs(total-exports().joules));
        check(peak<1e-4 && ledger<1e-5 && std::abs(r.smoke)<1e-7 &&
              std::abs(r.air)<1e-7 && std::abs(r.oxygen)<1e-7);
    }
    auto use=wood.use(production().joules);
    double left;
    if constexpr(control) left=a.fires.front().fuel;else left=a.burners().front().fuel;
    check(std::abs(fuel-left-(production().joules-initial.joules))<1e-4 &&
          std::abs(use.fuelKg+wood.use(left).fuelKg-1)<1e-9 &&
          std::abs(use.oxygenKg+production().oxygen*FuelCharge::oxygenKgPerM3)<1e-9 &&
          std::abs(use.sootKg*1000-production().smoke)<1e-9);
    auto probe=[&](int d,Box b) {if constexpr(control) return a.flow(d,b);else return flow.through(d,b);};
    auto fire=a.at(source);
    auto low=breach,high=breach;
    low.hi.y=high.lo.y=1.5;
    Reading r{power,fire.oxygen,a.at(eye).smoke,probe(1,cap),probe(0,inlet),
              probe(0,window),probe(2,low),probe(2,high),exports().smoke};
    if(report) {
        double sum=0,first=times.front();
        for(double t:times) sum+=t;
        std::sort(times.begin(),times.end());
        double panels=0;
        size_t cells,smoke,faces;
        if constexpr(control) {
            for(auto &s:a.sheets) panels+=s.owner.budget().stored;
            cells=a.cells.size();smoke=a.smoke.size();faces=a.links.size();
        } else {
            auto stats=a.stats();
            cells=stats.air.cells;smoke=stats.smoke.cells;faces=stats.air.faces;
        }
        std::cout<<(control?"panel":"series")<<','<<name<<','<<steps<<','<<wind<<','<<fire.degrees<<','
            <<fire.oxygen<<','<<power<<','<<use.fuelKg<<','<<r.smoke<<','<<a.inventory().smoke<<','
            <<r.escaped<<','<<r.lift<<','<<r.inflow<<','<<r.windowFlow<<','<<r.breachLow<<','<<r.breachHigh<<','
            <<production().joules<<','<<panels<<','<<exports().joules<<','<<peak<<','<<ledger<<','<<edit<<','<<first<<','<<sum/steps<<','<<times[steps*95/100]<<','
            <<cells<<','<<smoke<<','<<faces<<','<<rows<<','<<built<<','<<reused<<','<<map/steps<<','<<transfer/steps<<std::endl;
    }
    return r;
}
template<class Field> static void cabin() {
    Field a(6,6);
    auto fire=wood.burner(source,1,.00125);
    if constexpr(std::is_same_v<Field,AirField>) a.fires.push_back(fire);
    else a.burners().push_back(fire);
    auto walls=closed();
    auto hot=run(a,walls,"sealed",7200);
    check(hot.lift==0 && hot.windowFlow==0 && hot.breachLow==0 && hot.breachHigh==0);
    check(hot.escaped==0 && hot.power<.9 && hot.smoke>0 && hot.inflow==0);
    auto unchanged=a;
    auto shut=run(unchanged,walls,"unchanged",1200);
    check(shut.escaped==0 && shut.power<hot.power);
    auto capOnly=walls;
    remove(capOnly,plate(3,4,3,1));
    auto single=a;
    auto limited=run(single,capOnly,"cap_only",1200);
    check(limited.inflow==0 && limited.escaped>0);
    auto vent=walls;
    remove(vent,plate(2,0,3,0));
    remove(vent,plate(3,4,3,1));
    auto shaft=a;
    auto draft=run(shaft,vent,"shaft",1200);
    check(draft.lift>0 && draft.lift>limited.lift && draft.inflow>0 && draft.escaped>0 && draft.smoke<shut.smoke &&
          draft.oxygen>shut.oxygen && draft.power>.99);
    auto hole=walls;
    remove(hole,plate(2,1,2,2));
    auto damaged=a;
    auto out=run(damaged,hole,"breach",400);
    check(out.escaped>0 && out.lift==0 && out.inflow==0 && out.smoke<hot.smoke && out.breachLow>0 && out.breachHigh<0);
    // Crossflow with the cap still on. Change no combustion parameters.
    auto cross=walls;
    remove(cross,plate(2,0,3,0));
    remove(cross,plate(2,1,3,0));
    remove(cross,plate(4,1,3,0));
    auto blown=a;
    auto forward=run(blown,cross,"door_window",400,.75);
    auto reverse=run(blown,cross,"reverse",400,-.75);
    check(forward.windowFlow>0 && reverse.windowFlow<0 && reverse.lift==0 && forward.lift==0);
    check(forward.inflow>0 && reverse.inflow<0);
    if constexpr(std::is_same_v<Field,Trial>) {
        double previous=0;
        for(double opening:{.125,.5}) {
            auto partial=walls;
            remove(partial,plate(2,0,3,0));
            remove(partial,plate(2,1,3,0));
            remove(partial,plate(4,1,3,0),opening);
            auto copy=a;
            auto leak=run(copy,partial,opening==.125?"eighth":"half",400,.75);
            check(leak.windowFlow>previous && leak.windowFlow<forward.windowFlow);
            previous=leak.windowFlow;
        }
    }
}
// Separate oracle for the cabin and shaft inventory. Include the plume
// in the shaft, exclude all gas already outside the breached wall.
static Gas inside(const Trial &a) {
    Gas result{};
    for(double y=.25;y<4;y+=.5) for(double x=2.25;x<4;x+=.5) for(double z=2.25;z<4;z+=.5) {
        if(y>=2 && (x<3 || z<3)) continue;
        auto t=a.at({x,y,z});
        result=result+Gas{t.density,(t.degrees-AirField::ambient)*AirField::capacity*t.density,
                          t.oxygen*t.density,t.smoke}*.125;
    }
    return result;
}
template<class F> static void invalid(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
static void edits() {
    auto walls=closed();
    auto p=Trial::localPressure();
    p.panels=Trial::panels(6,6,scene(walls));
    Trial a(6,6);
    a.step(p);
    check(!a.stats().air.cells && !a.stats().smoke.cells);
    a.burners().push_back(wood.burner(source,1,.00125));
    for(int i=0;i<303;++i) a.step(p);
    auto before=a.save();
    auto bad=p;
    bad.panels=Trial::panels(7,6,scene(walls));
    Trial::Flow f;
    f.flux={17};
    invalid([&]{a.step(bad,nullptr,&f);});
    bad=p;bad.wind=1.01;
    invalid([&]{a.step(bad);});
    check(a.save()==before && f.flux==std::vector<double>{17});
    auto broken=scene(walls,true);
    broken.items.pop_back();
    invalid([&]{Trial::panels(6,6,broken);});
    broken=scene(walls);
    broken.unavailable.push_back(*walls.front());
    invalid([&]{Trial::panels(6,6,broken);});
    invalid([&]{Trial::panels(6,6,scene({plate(6,0,3,0)}));});
    auto shifted=plate(2,0,3,0);
    shifted.lo.x+=pitch;shifted.hi.x+=pitch;
    invalid([&]{Trial::panels(6,6,scene({shifted}));});

    auto roof=walls;
    remove(roof,plate(2,2,3,1));
    auto open=p;
    open.panels=Trial::panels(6,6,scene(roof,true));
    Box hole{{2,2,3},{3,2.01,4}};
    a.step(open,nullptr,&f);
    check(f.through(1,hole)>0 && a.at({2.75,2.25,3.25}).smoke>0);
    for(int i=0;i<32;++i) a.step(open);
    a.burners().front().on=false;
    auto trapped=inside(a);
    p.wind=-.6;
    a.step(p,nullptr,&f);
    check(f.through(1,hole)==0);
    auto resumed=Trial::load(a.save());
    auto resumedPolicy=p;
    resumedPolicy.panels=Trial::panels(6,6,scene(walls,true));
    for(int i=0;i<200;++i) {a.step(p);resumed.step(resumedPolicy);}
    check(resumed.save()==a.save());
    auto delta=inside(a)+trapped*(-1);
    check(std::abs(delta.smoke)<1e-10 && std::abs(delta.air)<1e-10 &&
          std::abs(delta.oxygen)<1e-10 && std::abs(delta.joules)<1e-6);
}
static void patchSeam() {
    // No openings around the edges of this partition. Exercise a link
    // between patches rather than only the interior of a single patch.
    Scene divider;
    gridBox(divider,{{8-1./32,0,0},{8+1./32,3,12}},1,0);
    Trial a(12,3);
    auto p=Trial::series();
    p.panels=Trial::panels(12,3,divider);
    Vec left{7.75,.25,5.25},right{8.25,.25,5.25};
    a.burners().push_back(wood.burner(left,1,.00125));
    p.wind=.5;
    for(int i=0;i<43;++i) a.step(p);
    auto q=a.at(right);
    check(q.smoke==0 && q.oxygen==AirField::oxygen && q.degrees==AirField::ambient);
    check(a.support(right).air==.5 && a.support(right).smoke==.5);
    auto copy=a;
    p.panels.reset();
    a.step(p);
    check(a.at(right).smoke>0 && a.at(right).degrees>q.degrees);
    check(copy.at(right).smoke==0);
}
int main(int argc,char **argv) {
    report=argc==2 && std::string_view(argv[1])=="--report";
    if(report) std::cout<<std::setprecision(12)
        <<"solver,case,ticks,wind_m_s,source_C,source_oxygen,fire_fraction,fuel_used_kg,eye_soot_g_m3,"
          "stored_g,escaped_g,cap_m3_s,inlet_m3_s,window_m3_s,lower_breach_m3_s,upper_breach_m3_s,produced_J,panel_J,exported_J,max_residual_J,max_export_error_J,"
          "edit_ms,first_ms,mean_ms,p95_ms,air_cells,smoke_cells,air_faces,pressure_rows,built_ranges,reused_ranges,mean_mapping_ms,mean_transfer_ms\n";
    edits();patchSeam();
    cabin<Trial>();
    cabin<AirField>();
}
