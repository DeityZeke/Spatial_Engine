// FIRE-06 through FIRE-08. Outdoor pressure and smoke at survey sites.
#include "terrain.hpp"
#include "village.hpp"
#include "inlets.hpp"
#include <iostream>
#include <iomanip>
#include <source_location>

namespace {
using namespace clearing;
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok)throw std::runtime_error("plume_replay.cpp "+std::to_string(line.line()));
}
void near(double a,double b){check(std::abs(a-b)<1.e-9);}
Vec platform(const Terrain &t,unsigned stop,int w,int d) {
    auto target=t.world().westView(stop).aim;
    int x=int(std::floor(target.x)),z=int(std::floor(target.z));
    int y=t.world().surface(x,z);
    check(Geology::solid(t.materialAt({x+.5,y-.5,z+.5})));
    for(int i=-10;i<=w;++i)for(int j=-10;j<=d;++j)y=std::max(y,t.world().surface(x+i,z+j));
    return {x+.5,y+.25,z+.5};
}
double smoke(const Atmosphere &a){return a.room.smoke()+a.plumes.retained()+a.plumes.dispersed;}
void screen(Style style,Vec origin,Vec remote) {
    Ridge base;
    base.layout=Layout::bare;
    base.reset(style);
    auto &plumes=base.valley.airState.plumes;
    check(plumes.retained()==0 && !plumes.dispersed);
    plumes={}; // Rebase the empty outdoor pool after sealed warmup.
    auto boards=std::make_shared<const Obstacles>(makeScreen(style,0,false));
    auto shift=[&](Ridge &r,double z) {
        // Place outside the sampling plane. The porch openings do not
        // change as the free-standing obstruction slides past them.
        Domain panel{Ridge::panel,Ridge::upper,Rigid{{.48,0,z}},boards};
        r.frames=r.frames->updated(r.frames->revision(),{&panel,1});
    };
    auto low=base.frames->get(Ridge::lower),high=base.frames->get(Ridge::upper);
    low.local.origin=origin;
    high.local.origin=origin+Ridge::offset;
    base.frames=base.frames->updated(base.frames->revision(),std::array{low,high});
    shift(base,6);
    auto advance=[](Ridge &r) {
        r.tick();
        near(smoke(r.valley.airState)+smoke(r.uphill.airState)+smoke(r.porch),r.valley.airState.emitted);
    };
    for(int i=0;i<420;++i)advance(base);
    double prior=base.porch.collected,before=base.uphill.airState.returned;
    check(prior>0 && before>0);
    auto open=base,blocked=base;
    shift(blocked,0);
    auto watched=blocked;
    check(networkAirflow(blocked.regions(),blocked.links).links==
          networkAirflow(open.regions(),open.links).links);
    for(int i=0;i<240;++i){
        advance(open);advance(blocked);
        auto regions=watched.regions();
        check(outdoorDensity(regions,remote)==0);
        advance(watched);
        check(watched.porch.collected==blocked.porch.collected &&
              watched.uphill.airState.returned==blocked.uphill.airState.returned &&
              watched.uphill.airState.room.smoke()==blocked.uphill.airState.room.smoke());
    }
    auto snapshot=[](Ridge &r){
        records::Writer w;
        for(auto &site:r.regions()){
            auto &a=site.state;
            for(double x:{a.room.smoke(),a.collected,a.returned,a.exhausted})w.real(x);
            a.plumes.writeStationary(w,site.pose().origin);
        }
        return w.data;
    };
    check(snapshot(watched)==snapshot(blocked));
    double clear=open.porch.collected-prior,covered=blocked.porch.collected-prior;
    std::cout<<"screen prior "<<prior<<" open "<<clear<<" covered "<<covered<<" cabin "
             <<open.uphill.airState.returned-before<<' '<<blocked.uphill.airState.returned-before<<std::endl;
    check(covered<clear && blocked.uphill.airState.returned<open.uphill.airState.returned);
    shift(blocked,6);
    double sealed=blocked.porch.collected;
    for(int i=0;i<240;++i)advance(blocked);
    check(blocked.porch.collected>sealed);
    std::cout<<"reopened "<<blocked.porch.collected-sealed<<std::endl;
}

void circuit(Style style,Vec origin,bool loop){
    World cabin;
    cabin.apply(Action::door);
    auto measured=build(style,cabin,Layout::bare).air;
    auto env=cabin.settings(measured);
    env.source={};env.vents.clear();env.wind={2,0,0};
    env.profile={0,30,.1};env.minVolume=15;env.outside=12;
    env.circulation={0,0,60,60,0,0,0};env.shell={30000,0,0};
    std::array<Atmosphere,4> rooms{};
    std::vector<Region> regions;
    for(unsigned i=0;i<(loop?4u:2u);++i){
        rooms[i].room={{60,12,0},{15,12,0},12};
        regions.push_back({rooms[i],env,origin+Vec{8.*i,0,0}});
    }
    rooms[0].room.low.smoke=.6;
    // All openings route the lower layer. Equal areas and fixed volumes
    // admit an independent scalar circulation solution.
    double area=std::min(.5,measured.entrance.lower.area);
    check(area>0);
    auto aperture=[&](double y){return Aperture{area,{0,y,0},y-.125,y+.125};};
    std::vector<AirLink> links{{0,1,aperture(1.5)}};
    if(loop) {
        rooms[0].room.low.degrees=32;
        links.push_back({1,2,aperture(1)});
        links.push_back({2,0,aperture(.5)});
        links.push_back({2,3,aperture(1)});
    } else {
        regions[0].inputs.vents.push_back({aperture(1),{-1,0,0}});
        regions[1].inputs.vents.push_back({aperture(1),{1,0,0}});
    }
    constexpr double dt=1./60;
    std::array<double,4> tracer{.6},temp{loop?32.:12.,12,12,12};
    for(int step=0;step<(loop?120:5);++step) {
        auto rates=networkAirflow(regions,links);
        auto lift=[&](int i){return 9.81*(temp[i]-12)/(273.15+temp[i]);};
        double head=loop?lift(0)-.5*(lift(1)+lift(2)):4.;
        double q=.62*area*std::sqrt(2*head/3);
        if(!step)std::cout<<(loop?"loop":"series")<<" m3/s "<<q;
        for(size_t i=0;i<links.size();++i)near(rates.links[i],i==3?0:q);
        for(auto &room:rates.rooms)near(room.low.in,room.low.out);
        if(!loop) {
            near(rates.rooms[0].pressure,2./3);
            near(rates.rooms[1].pressure,-2./3);
        }
        auto old=tracer,previous=temp;
        for(int i=0;i<(loop?3:2);++i) {
            int upstream=(i+2)%3;
            tracer[i]+=dt*q*(old[upstream]-old[i])/60;
            temp[i]+=dt*q*(previous[upstream]-previous[i])/60;
        }
        advanceAtmospheres(regions,dt,links);
        for(size_t i=0;i<regions.size();++i) {
            near(rooms[i].room.smoke(),tracer[i]);
            near(rooms[i].room.low.degrees,temp[i]);
        }
    }
    check(tracer[1]>0 && (!loop || (tracer[2]>0 && !rooms[3].returned)));
    std::cout<<" downstream "<<tracer[1]<<" return leg "<<tracer[2]<<std::endl;
}

// Reconstruct per-source receipts before each simultaneous outdoor step.
// Attribute to the last emitting building, not to a fuel molecule's ancestry.
using Matrix=std::array<std::array<double,Village::playable>,Village::playable>;
Matrix receipts(const Village &v,OutdoorSearch method) {
    std::vector<Inlet> ports;
    ObstacleField field;
    for(unsigned i=0;i<v.lots.size();++i){
        auto &lot=v.lots[i];
        field.add(lot.air.obstacles,lot.origin);
        for(auto s:v.house(i).draft(lot.air).incoming) {
            s.point=s.point+lot.origin;
            s.destination=i;
            ports.push_back(s);
        }
    }
    if(method!=OutdoorSearch::exhaustive)field.indexPlacements();
    std::optional<InletIndex> index;
    if(method==OutdoorSearch::shared)index.emplace(ports,World::step);
    Matrix result{};
    for(unsigned i=0;i<v.lots.size();++i) {
        auto parcels=v.house(i).airState.plumes.clouds;
        if(parcels.empty())continue;
        for(auto &s:ports)s.received=0;
        auto origin=v.lots[i].origin;
        if(index)index->collect(std::span(parcels),origin,field);
        else if(method==OutdoorSearch::indexed)collectFiltered(std::span(parcels),ports,World::step,origin,field);
        else collect(std::span(parcels),ports,World::step,origin,field);
        for(auto s:ports)result[i][s.destination]+=s.received;
    }
    return result;
}
void settlement(Style style,Vec origin){
    Village scan(style,Village::playable,Village::Start::mixed);
    for(auto &lot:scan.lots)lot.origin=lot.origin+origin;
    check(scan.fires()==4);
    auto indexed=scan,shared=scan;
    AtmosphereWork a,b,c;
    Matrix tally{};
    for(int tick=0;tick<180;++tick){
        if(tick==120)for(auto v:{&scan,&indexed,&shared}) {
            // Controlled gust. Move two existing exhaust parcels to the
            // same downwind inlet without changing either amount or owner.
            auto intake=v->house(2).draft(v->lots[2].air).incoming.at(0);
            for(unsigned i:{7u,17u}){
                auto &clouds=v->house(i).airState.plumes.clouds;
                check(!clouds.empty());
                auto &cloud=i==7?clouds.front():clouds.back();
                cloud.centre=intake.point+(v->lots[2].origin-v->lots[i].origin);
            }
        }
        auto matrix=receipts(scan,OutdoorSearch::exhaustive);
        check(matrix==receipts(indexed,OutdoorSearch::indexed));
        check(matrix==receipts(shared,OutdoorSearch::shared));
        scan.tick(&a,OutdoorSearch::exhaustive);
        indexed.tick(&b,OutdoorSearch::indexed);
        shared.tick(&c,OutdoorSearch::shared);
        double balance=0;
        for(unsigned i=0;i<scan.lots.size();++i)
            for(unsigned j=0;j<scan.lots.size();++j)tally[i][j]+=matrix[i][j];
        for(unsigned i=0;i<scan.lots.size();++i) {
            auto &state=scan.house(i).airState;
            double from=0,to=0;
            for(unsigned j=0;j<scan.lots.size();++j){from+=tally[i][j];to+=tally[j][i];}
            near(state.collected,to);
            near(state.exhausted,from+state.plumes.retained()+state.plumes.dispersed);
            near(state.emitted+to,state.room.smoke()+state.exhausted);
            balance+=smoke(state)-state.emitted;
            for(auto v:{&indexed,&shared}){
                auto &other=v->house(i).airState;
                near(other.collected,to);
                near(other.exhausted,from+other.plumes.retained()+other.plumes.dispersed);
                if(tick%30==29)check(v->house(i).saveCabin(v->lots[i].origin)==
                                    scan.house(i).saveCabin(scan.lots[i].origin));
            }
        }
        near(balance,0);
    }
    check(tally[7][2]>0 && tally[17][2]>0 && a.pairs==b.pairs && b.pairs==c.pairs &&
          a.candidates>b.candidates && a.candidates>c.candidates);
    std::cout<<"search "<<a.candidates<<' '<<b.candidates<<' '<<c.candidates
             <<" to 2 from 7/17 "<<tally[7][2]<<' '<<tally[17][2]<<std::endl;
}
void run(const char *label,Style style,const save::Bytes &bytes) {
    Walker w;
    auto t=Terrain::restore(bytes,w);
    check(t.checkpoint(w)==bytes);
    auto a=platform(t,0,12,10),b=platform(t,2,64,56);
    check(length(a-b)>1000);
    std::cout<<label<<std::endl;
    t.visitWest(w,2);
    screen(style,a,w.eye);
    circuit(style,b,false);
    circuit(style,b,true);
    settlement(style,b);
}
}
int main(int argc,char **argv) try {
    check(argc==1 || argc==3);
    std::cout<<std::setprecision(10);
    if(argc==1){
        Terrain t;
        Walker w;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visit(w,4);
        run("fresh",Style::grid,t.checkpoint(w));
    } else {
        run("grid",Style::grid,save::read(argv[1]));
        run("mesh",Style::mesh,save::read(argv[2]));
    }
} catch(const std::exception &e){
    std::cerr<<e.what()<<'\n';
    return 1;
}
