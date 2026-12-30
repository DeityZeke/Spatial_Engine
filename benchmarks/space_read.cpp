#include "chamber.hpp"
#include "space_query.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <source_location>
#include <string>
#include <string_view>

namespace {
using namespace spatial;
using namespace formations;
using C=Chamber;
using Clock=std::chrono::steady_clock;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("space benchmark at "+std::to_string(at.line()));
}
void near(double a,double b,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<1.e-9,at);
}
template<class F> double medianUs(int batch,F run) {
    std::array<double,13> times;
    run();
    for(auto &t:times) {
        auto start=Clock::now();
        for(int i=0;i<batch;++i)run();
        t=std::chrono::duration<double,std::micro>(Clock::now()-start).count()/batch;
    }
    std::sort(times.begin(),times.end());
    return times[times.size()/2];
}

// A simple aperture estimate. Assume the entire opening is an extrusion
// along X through the tool bounds. Count free centres on its middle YZ face.
double midpoint(const BasinSite &site,int n) {
    int hits=0;
    double dx=.5/n;
    for(int i=0;i<n;++i)for(int j=0;j<n;++j) {
        Vec p=C::tool.lo+Vec{.25,(i+.5)*dx,(j+.5)*dx};
        auto r=site.sample(p);
        check(r!=Rock::unknown);
        hits+=r==Rock::air;
    }
    return hits*dx*dx;
}
auto survey(const BasinSite &site) {
    return std::array{site.space(C::room),site.space(C::wall),site.space(C::shaft)};
}
struct Case {
    const char *name;
    unsigned strokes;
    // Width in +Z grows with height in a wedge, constant for a box.
    double aperture(double depth) const {
        return strokes==2?.5*depth:strokes==1?.5*depth*depth:0.;
    }
};

// Exercise the survey as a client sees it. Each update starts with the
// actual retained parts from the previous call. Exclude the edit itself.
void updates(const Geology &g) {
    BasinSite sealed(g);
    check(C::prepare(sealed));
    std::cout<<"repeat,step,measured_regions,depth_m,area_m2,below_m2,update_us\n";
    for(int pass=0;pass<=13;++pass) {
        auto site=sealed;
        ChamberSurvey observer;
        auto read=[&](const char *name,unsigned strokes,double depth,size_t rebuilt,bool edit) {
            auto count=observer.measured;
            auto start=Clock::now();
            observer.update(site,C::sill+depth,edit?std::optional{C::tool}:std::nullopt);
            double dt=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
            const auto &value=observer.reading.value();
            Case state{name,strokes};
            check(observer.measured-count==rebuilt && value.path.connected==bool(strokes));
            near(value.area,state.aperture(.5));
            near(value.below,state.aperture(depth));
            near(value.capacity,4.*(1.+depth));
            if(pass)std::cout<<pass<<','<<name<<','<<rebuilt<<','<<depth<<','
                             <<value.area<<','<<value.below<<','<<dt<<'\n';
        };
        read("sealed",0,.125,3,false);
        check(site.carve(site.generation(),C::tool,SIZE_MAX,true));
        read("wedge",1,.125,1,true);
        read("raise_level",1,.25,0,false);
        check(site.carve(site.generation(),C::tool));
        read("box",2,.25,1,true);
        check(site.mend(site.generation()));
        read("undo_box",1,.25,1,true);
        check(site.mend(site.generation()));
        read("undo_wedge",0,.25,1,true);
    }
}

void run(const Geology &g,Case trial) {
    BasinSite site(g);
    check(C::prepare(site));
    auto sealed=site.chips();
    if(trial.strokes)check(site.carve(site.generation(),C::tool,SIZE_MAX,true));
    if(trial.strokes==2)check(site.carve(site.generation(),C::tool));
    const auto saved=site.checkpoint();
    auto parts=survey(site);
    SpaceGraph graph(parts);
    check(graph.known());
    size_t solids=0;
    for(auto &r:parts)solids+=r.solids.size();
    auto sand=unsigned(Rock::sand);
    double mass=site.chips()[sand].mass-sealed[sand].mass;
    near(mass,1650*.5*trial.aperture(.5));
    auto query=[&](const auto &s,const SpaceGraph &view) {
        auto path=view.path(C::inside,C::outside).value();
        check(path.connected==bool(trial.strokes));
        if(path.connected)near(path.spill,C::sill);
        else check(path.spill==std::numeric_limits<double>::infinity());
        near(s[0].capacity().value(),8.);
        near(s[0].capacity(C::sill).value(),4.);
        near(s[2].capacity().value(),.25*(C::shaft.hi.y-C::shaft.lo.y));
        near(s[1].occupied(unsigned(Rock::clay)).value(),.0625);
        near(s[1].occupied(sand).value(),2.-.0625-.5*trial.aperture(.5));
        for(double d:{0.,.125,.25,.375,.5}) {
            double y=C::sill+d;
            near(s[1].capacity(y).value(),.5*trial.aperture(d));
            near(view.aperture(0,1,y).value(),trial.aperture(d));
            near(view.aperture(1,2,y).value(),trial.aperture(d));
        }
    };
    query(parts,graph);
    double derive=medianUs(1,[&] {
        auto s=survey(site);
        for(auto &r:s)check(r.known());
    });
    double build=medianUs(1,[&] {
        SpaceGraph view(parts);
        check(view.known() && view.components==graph.components);
    });
    double read=medianUs(8,[&]{query(parts,graph);});
    double complete=medianUs(1,[&] {
        auto s=survey(site);
        SpaceGraph view(s);
        query(s,view);
    });
    auto path=graph.path(C::inside,C::outside).value();
    std::cout<<trial.name<<','<<site.generation()<<','<<site.scars().size()<<','<<saved.size()<<','
             <<graph.nodes.size()<<','<<solids<<','<<graph.links.size()<<','<<graph.walls.size()<<','
             <<graph.components<<','<<path.connected<<',';
    if(path.connected)std::cout<<path.spill;
    std::cout<<','<<parts[0].capacity().value()<<','<<parts[2].capacity().value()<<','
             <<parts[1].occupied(sand).value()<<','<<parts[1].capacity().value()<<','<<mass;
    for(double d:{0.,.125,.25,.375,.5})std::cout<<','<<graph.aperture(0,1,C::sill+d).value();
    std::cout<<','<<derive<<','<<build<<','<<read<<','<<complete;
    for(int n:{16,64}) {
        double expected=trial.aperture(.5);
        if(trial.strokes==1)expected+=.125/n; // diagonal belongs to the cut
        auto cost=medianUs(2,[&]{near(midpoint(site,n),expected);});
        std::cout<<','<<midpoint(site,n)<<','<<cost;
    }
    check(saved==site.checkpoint());
    std::cout<<std::endl;
}
}

int main(int argc,char **argv) {
    Geology g;
    if(argc==2 && std::string_view(argv[1])=="--survey") {
        updates(g);
        return 0;
    }
    std::array cases{Case{"sealed",0},Case{"wedge",1},Case{"box",2}};
    if(argc==2 && std::string_view(argv[1])=="--reverse")std::reverse(cases.begin(),cases.end());
    else check(argc==1);
    std::cout<<"case,revision,strokes,save_B,free_parts,solid_parts,links,walls,components,connected,spill_m,"
               "room_m3,shaft_m3,wall_sand_m3,channel_m3,channel_kg,area0_m2,area125_m2,area250_m2,area375_m2,"
               "area500_m2,derive_us,graph_us,queries_us,complete_us,mid16_m2,mid16_us,mid64_m2,mid64_us\n"
             <<std::setprecision(15);
    for(auto trial:cases)run(g,trial);
}
