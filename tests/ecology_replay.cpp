// S-25. Water-limited regrowth after clearing a surveyed stand.
#include "terrain.hpp"
#include "forest.hpp"
#include "../examples/grove_water.hpp"
#include <iostream>
#include <iomanip>
#include <source_location>
#include <utility>

namespace {
using namespace clearing;
using namespace examples::grove;
namespace wx=examples::weather;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("ecology replay "+std::to_string(at.line()));
}
void near(double a,double b,double eps=1.e-8) {
    if(std::abs(a-b)>eps)std::cerr<<"actual "<<a<<" expected "<<b<<'\n';
    check(std::abs(a-b)<eps);
}
void controls(){
    Canopy c;
    c.add(.09,Rock::soil);
    auto p=Plot::start(c,0,.25,20);
    p.cover=0;
    auto f=p.day({20,0,4,2});
    check(!p.tank && !p.soil && !f.dragPa && !f.gain);
    near(f.evaporated,.25);
    near(f.delivered,.25);
    auto full=Plot::start(c,30,1,20);
    auto a=full.day({20,wx::capacity(20),4,2});
    near(a.delivered+a.evaporated+a.transpired,0);
    near(full.tank,7);
    auto original=full;
    bool refused=false;
    try {full.day({20,0,4,-1});}catch(const std::invalid_argument &){refused=true;}
    check(refused && original==full);
}
struct History {
    Plot p;
    double evaporation{},transpiration{},growth{},dieback{},irrigation{};
    Response advance(Day d) {
        auto before=p;
        auto f=p.day(d);
        near(before.tank+before.soil,p.soil+p.tank+f.evaporated+f.transpired);
        near(before.tank-p.tank,f.delivered);
        near(.6*d.wind*d.wind,.6*f.wind*f.wind+f.dragPa);
        check(p.soil>=0 && p.soil<=p.capacity && p.tank>=0 && p.cover>=0 && p.cover<=1);
        growth+=f.gain;dieback+=f.loss;
        irrigation+=f.delivered;
        evaporation+=f.evaporated;transpiration+=f.transpired;
        return f;
    }
};
void trial(const char *label,const save::Bytes &bytes) {
    Walker w;
    auto t=Terrain::restore(bytes,w);
    check(t.uplands && t.uplands->crown && t.checkpoint(w)==bytes);
    auto &u=*t.uplands;
    u.admit(t.world());
    auto pass=u.crown->point(u.crown->pass);
    wx::WeatherRegion region(t.world(),pass,[&](double x,double z){return u.top(x,z);});
    double initial=0,exported=0;
    for(auto s:region.stores)initial+=s.vapour;
    for(int h=0;h<42;++h)for(auto f:region.hour(wx::front(h)))exported+=f.exported;
    forest::Stand stand(u.land(),t.world());
    std::array<Canopy,wx::side*wx::side> crowns{};
    for(auto &tree:stand.trees)if(tree.species<forest::reed) {
        auto [x,y,z]=tree.p;
        auto soil=t.materialAt({x,u.top(x,z)-.0001,z});
        check(Geology::solid(soil));
        crowns[region.plot(tree.p)].add(tree.scale,soil);
    }
    int k=int(std::max_element(crowns.begin(),crowns.end(),[](auto a,auto b){
        return a.projected<b.projected;
    })-crowns.begin());
    auto &station=region.sites[k];
    double c=wx::temperature(station,wx::front(41));
    double vapour=region.stores[k].vapour;
    // Collect actual post-thaw water from the 30 nearest higher plots.
    // All have equal area. No other plot may spend their water again.
    std::vector<std::pair<double,int>> donors;
    for(int i=0;i<wx::side*wx::side;++i) {
        auto p=region.sites[i].point;
        if(p.y>station.point.y)donors.emplace_back(length(p-station.point),i);
    }
    std::sort(donors.begin(),donors.end());
    check(donors.size()>=30);
    auto take=[&](int index){return std::exchange(region.stores[index].runoff,0.);};
    double local=take(k),reserve=0;
    for(int i=0;i<30;++i)reserve+=take(donors[i].second);
    double remainder=exported;
    for(auto s:region.stores)remainder+=s.total();
    near(initial,remainder+local+reserve);
    auto base=Plot::start(crowns[k],local,reserve,c);
    std::cout<<label<<" site "<<station.point.x<<' '<<station.point.y<<' '<<station.point.z
             <<" trees "<<crowns[k].trees<<" cover "<<base.cover<<" fertility "<<base.fertility
             <<" local mm "<<local<<" tank mm "<<reserve<<" C "<<c<<" vapour "<<vapour<<std::endl;
    enum Branch {intact,dry,watered,seedless,cold,count};
    constexpr const char *name[]{"intact","cleared","irrigated","seedless","cold"};
    std::array<History,count> run{};
    int recovered=0;
    for(int i=0;i<count;++i){
        run[i].p=base;
        if(i!=intact)run[i].p.cover=0;
        if(i==seedless)run[i].p.seeds=false;
        check(run[i].p.biome()==base.biome());
    }
    for(int day=1;day<=60;++day) {
        std::array<Response,count> flux{};
        for(int i=0;i<count;++i) {
            auto &h=run[i];
            auto &p=h.p;
            auto f=flux[i]=h.advance({i==cold?2.:c,vapour,4,i>=watered && day>10?2.:0.});
            near(initial,remainder+p.soil+p.tank+h.evaporation+h.transpiration);
            near(p.cover,(i==intact?base.cover:0)+h.growth-h.dieback);
            if(day==1 || day==10 || day==60)
                std::cout<<day<<' '<<name[i]<<" water tank ET transpired cover meanWet wind drag biome "
                         <<p.soil<<' '<<p.tank<<' '<<h.evaporation+h.transpiration<<' '<<h.transpiration
                         <<' '<<p.cover<<' '<<p.meanWet<<' '<<f.wind<<' '<<f.dragPa<<' '
                         <<examples::grove::names[int(p.biome())]<<std::endl;
        }
        if(day==1) {
            check(flux[intact].wind<flux[dry].wind && flux[intact].dragPa>flux[dry].dragPa);
            check(flux[intact].evaporated<flux[dry].evaporated && run[intact].p.soil>run[dry].p.soil);
        }
        if(!recovered && run[watered].p.biome()==Biome::woodland)recovered=day;
        if(day<=10)check(run[dry].p==run[watered].p);
        if(day==10)check(run[watered].p.biome()==Biome::dry);
        if(day==60)check(flux[watered].wind<flux[dry].wind && flux[watered].dragPa>flux[dry].dragPa);
    }
    auto &wet=run[watered];
    std::cout<<"first woodland day "<<recovered<<" irrigation m3 "<<wet.irrigation*wx::area/1000<<'\n';
    check(recovered>11);
    check(wet.irrigation>0 && wet.p.soil>run[dry].p.soil && wet.p.cover>run[dry].p.cover+.25);
    check(wet.transpiration>0 && run[seedless].transpiration==0 && !run[seedless].p.cover);
    check(wet.p.biome()==Biome::woodland && run[seedless].p.biome()==Biome::open);
    check(run[dry].p.biome()==Biome::dry && run[cold].p.biome()==Biome::cold && !run[cold].p.cover);
    check(t.checkpoint(w)==bytes);
}
}
int main(int argc,char **argv) try {
    check(argc==1 || argc==3);
    std::cout<<std::setprecision(9);
    controls();
    Terrain t;
    Walker w;
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(w,6);
    trial("generated",t.checkpoint(w));
    if(argc==3) {
        trial("grid",save::read(argv[1]));
        trial("mesh",save::read(argv[2]));
    }
}catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
