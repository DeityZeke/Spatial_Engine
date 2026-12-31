// Regional forcing and phase inventories over the saved eastern surveys.
#include "terrain.hpp"
#include "../examples/regional_weather.hpp"
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using namespace examples::weather;
void check(bool ok,std::source_location at=std::source_location::current()){
    if(!ok)throw std::runtime_error("weather replay "+std::to_string(at.line()));
}
void near(double a,double b,double tolerance=1e-8,std::source_location where=std::source_location::current()){
    check(std::abs(a-b)<=tolerance,where);
}
void control(){
    // A one-hour pulse supplies half the heat needed for 1 mm of ice.
    double half=.5*334000/(12*3600.);
    Stores s{.film=.5};
    auto frozen=exchange(s,-half);
    near(s.ice,.5);near(frozen.boundaryJ(),-167000);
    s.snow=.5;
    auto partial=exchange(s,half);
    near(s.snow,0);near(s.ice,.5);near(partial.melt,.5);
    near(s.film+s.vapour,.5);
    Stores rain{.cloud=5};
    auto f=exchange(rain,0);
    near(f.rain,2);near(rain.cloud,3);near(rain.runoff,2-.12-.75);
    Stores limited{.cloud=.25};
    near(exchange(limited,-10).snowfall,.05);
    near(exchange(limited,-10).snowfall,0);
    near(limited.snow,.05);
}
void wind(WeatherRegion r){
    for(auto &s:r.stores)s={};
    r.stores[0].cloud=.125;
    for(int k=0;k<side;++k) {
        auto f=r.hour({15,1});
        for(int i=0;i<side*side;++i)near(r.stores[i].total(),i==k+1 && k+1<side?.125:0);
        near(f[side-1].exported,k==side-1?.125:0);
    }
    // No precipitable mass left, even under prescribed cooling.
    r.hour({-20,0});
    for(auto s:r.stores)check(s==Stores{});
    // A malformed last column must not publish earlier wet columns.
    r.stores[0].cloud=2;
    r.stores.back().vapour=-1;
    auto prior=r.stores;
    bool refused=false;
    try {r.hour({5,.6});}catch(const std::invalid_argument &){refused=true;}
    check(refused && prior==r.stores);
}
void trial(const char *label,const save::Bytes &bytes) {
    Walker w;
    auto t=Terrain::restore(bytes,w);
    check(t.uplands && t.uplands->crown && t.checkpoint(w)==bytes);
    auto &u=*t.uplands;
    u.admit(t.world());
    auto p=u.crown->point(u.crown->pass);
    WeatherRegion r(t.world(),p,[&](double x,double z){return u.top(x,z);});
    int k=r.plot(p);
    auto &pass=r.sites[k];
    check(pass.point.x==p.x && pass.point.z==p.z);
    near(pass.point.y,u.top(p.x,p.z));
    wind(r);
    auto warm=r;
    double original=0;
    for(auto s:r.stores)original+=s.vapour;
    double rain=0,snow=0,freeze=0,melt=0,evap=0,exported=0,runoff=0;
    double energy=original*spatial::WaterPool::latent;
    std::cout<<label<<" pass elevation warmth moisture "<<pass.point.y<<' '<<pass.warmth<<' '<<pass.moisture<<'\n';
    for(int h=0;h<42;++h) {
        auto forcing=front(h);
        auto f=r.hour(forcing);
        warm.hour({std::max(10.,forcing.referenceC),forcing.eastFraction});
        double vapour=0,cloud=0,powder=0,ice=0,film=0,stored=0;
        for(int i=0;i<side*side;++i) {
            auto s=r.stores[i];
            check(s.valid() && s.film<=.7500000001);
            near(warm.stores[i].snow+warm.stores[i].ice,0);
            auto a=f[i];
            rain+=a.rain;snow+=a.snowfall;freeze+=a.freeze;melt+=a.melt;
            runoff+=a.drain;evap+=a.evaporate;exported+=a.exported;
            energy+=a.boundaryJ();
            vapour+=s.vapour;cloud+=s.cloud;powder+=s.snow;
            ice+=s.ice;film+=s.film;stored+=s.runoff;
        }
        near(vapour+cloud+powder+ice+film+stored+exported,original);
        near(powder+ice,snow+freeze-melt);
        near(stored,runoff);
        near(film+stored,rain+melt-freeze-evap);
        near(energy,vapour*2257000-(powder+ice)*334000,.001);
        if(h==5 || h==17 || h==41){
            auto a=r.stores[k];
            std::cout<<"hour "<<h+1<<" pass C snow ice runoff "<<temperature(pass,forcing)<<' '
                     <<a.snow<<' '<<a.ice<<' '<<a.runoff<<" regional m3 vapour cloud snow ice film runoff exported "
                     <<vapour*area/1000<<' '<<cloud*area/1000<<' '<<powder*area/1000<<' '<<ice*area/1000<<' '
                     <<film*area/1000<<' '<<stored*area/1000<<' '<<exported*area/1000<<'\n';
            if(h==17)check(powder>0 && ice>0 && a.snow>0 && a.ice>0);
            if(h==41)check(!powder && !ice && evap>0);
        }
    }
    check(t.checkpoint(w)==bytes && exported>0);
    std::cout<<"m3 initial rain snow freeze melt evaporation "<<original*area/1000<<' '<<rain*area/1000
             <<' '<<snow*area/1000<<' '<<freeze*area/1000<<' '<<melt*area/1000<<' '<<evap*area/1000<<'\n';
}
}
int main(int argc,char **argv) try {
    check(argc==1 || argc==3);
    std::cout<<std::setprecision(10);
    control();
    Terrain t;
    Walker w;
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(w,6);
    trial("generated",t.checkpoint(w));
    if(argc==3){
        trial("grid",save::read(argv[1]));
        trial("mesh",save::read(argv[2]));
    }
}catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
