#include "survey_origin.hpp"
#include "survey_observer.hpp"
#include "village.hpp"
#include "mechanics.hpp"
#include "wind_trial.hpp"
#include <iostream>
#include <source_location>
namespace {
using namespace clearing;
using namespace clearing::survey;
using namespace spatial::mechanics;
void check(bool value,std::source_location p=std::source_location::current()){
    if(!value)throw std::runtime_error("combined line "+std::to_string(p.line()));
}
struct Outcome {
    save::Bytes site,village;
    Motion shaft;
    std::vector<Rows> surfaces;
    bool operator==(const Outcome &) const=default;
};
Outcome run(const save::Bytes &bytes,Style style,bool share,bool readers,bool sharedAir=true) {
    Walker eye;
    auto t=Terrain::restore(bytes,eye);
    check(t.visitGallery(eye) && t.gallery->release());
    t.limestone.emplace(false);
    t.limestonePaused=false;
    check(t.limestone->edit(t.limestone->revision(),true));
    t.visit(eye,14);
    t.pump(19000);
    t.earthworks(eye,reach::Plan::channel);
    t.visit(eye,18);
    Village lots(style,Village::playable,Village::Start::mixed);
    check(lots.lots.size()==20);
    auto &s=*t.uplands->crown;
    auto boards=WindTrial::boards(2,0);
    Vec axis{0,0,-1};
    Rigid hub{terrain_air_site::outside,{-1,0,0},{0,1,0},axis};
    double inertia=0;
    for(auto &b:boards)inertia+=b.axialInertia();
    WetSurface shelf;
    obs::Stats stats;
    obs::Publisher views(shelf.sources(),share?obs::Mode::vector:obs::Mode::direct,16);
    std::array<std::optional<obs::View>,16> asks;
    asks.fill(centre(s.point(s.pass)));
    Outcome result;
    auto &rotor=result.shaft;
    double totalMs=0;
    std::array<double,180> time{};
    unsigned fires=lots.fires();
    for(int i=1;i<=180;++i) {
        auto start=obs::Clock::now();
        if(i==60) {
            t.gallery->seal(Terrain::Gallery::north,true);
            t.excavate(eye);
            check(t.materialAt(terrain_air_site::aim)==Rock::air);
            lots.apply(Action::rain);
        }
        if(i==120) {
            t.wind({0,0,-4});
            t.gallery->seal(Terrain::Gallery::north,false);
            lots.apply(Action::reverse);
        }
        t.advance(true);
        lots.tick(nullptr,sharedAir?OutdoorSearch::shared:OutdoorSearch::exhaustive);
        auto frame=hub.compose(Rigid::rotation({0,0,1},rotor.radians));
        auto sample=[&](Vec p){return mechanics::Air{t.windField()->velocity(p).value(),1.225};};
        auto moment=surfaceLoad(boards,frame,{},axis*rotor.omega,sample).moment;
        rotor=evolve(rotor,inertia,{dot(moment,axis),0,.01,0,.01},i/60.);
        if(readers && i%6==0) {
            shelf.update(s);
            views.publish(asks,stats);
            for(size_t n=0;n<asks.size();n++)if(auto v=views.pending(n))check(views.deliver(n,v,stats));
        }
        time[i-1]=obs::elapsed(start)*.001;
        totalMs+=time[i-1];
        if(readers && i%6==0) {
            auto cut=confirmed(views,0);
            for(size_t n=1;n<asks.size();n++)check(confirmed(views,n)==cut);
            result.surfaces.push_back(std::move(cut));
        }
    }
    check(fires>0 && rotor.useful>0 && std::abs(rotor.residual(inertia))<1e-8);
    check(t.liquid()->balance().receiver>0 && s.wetCount() && t.limestone->cut());
    result.site=t.checkpoint(eye);
    // A cold gallery rediscovers all occupied support and checks the
    // topology receipt. Compare its next transport interval too.
    auto state=t.gallery->checkpoint(t.world());
    auto full=Terrain::Gallery::restore(state,t.world());
    check(full.checkpoint(t.world())==state);
    for(int i=0;i<60;++i){full.advance();t.gallery->advance();}
    check(full.checkpoint(t.world())==t.gallery->checkpoint(t.world()));
    result.village=lots.encode(Walker{});
    auto peakTick=1+(std::max_element(time.begin(),time.end())-time.begin());
    std::sort(time.begin(),time.end());
    std::cout<<"air "<<sharedAir<<" p95_ms "<<time[170]<<" peak_ms "<<time.back()<<" peak_tick "<<peakTick<<" ";
    std::cout<<"style "<<int(style)<<" shared "<<share<<" readers "<<readers
             <<" fires "<<fires<<" J "<<rotor.useful<<" plans "<<stats.plans<<" projected "<<stats.projected
             <<" ms/tick "<<totalMs/180<<"\n";
    return result;
}
}
#ifdef ASLW_DIAGNOSTICS
#include <filesystem>
namespace clearing::ui {
std::string checkCombined() {
    auto start=survey_test::origin(nullptr);
    std::string out="Unshared and shared histories agree.";
    for(auto style:{Style::grid,Style::mesh}) {
        auto baseline=run(start,style,false,true,false);
        auto shared=run(start,style,true,true);
        check(baseline==shared);
        out+=style==Style::grid?"\nGrid    ":"\nMesh    ";
        out+=std::to_string(shared.site.size())+" site bytes    "+
             std::to_string(shared.surfaces.size())+" surfaces";
    }
    return out;
}
}
#else
int main(int argc,char **argv){
    for(int i=1;i<std::max(2,argc);++i){
        auto start=survey_test::origin(argc==1?nullptr:argv[i]);
        auto provider=i==1?Style::grid:Style::mesh;
        auto exhaustive=run(start,provider,false,true,false);
        auto shared=run(start,provider,true,true);
        check(exhaustive==shared);
        check(shared==run(start,provider,false,true));
        shared.surfaces.clear();
        check(shared==run(start,provider,true,false));
    }
}
#endif
