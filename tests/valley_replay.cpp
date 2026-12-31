// Matched controls for a fixed survey route over two local lows.
// The bed selects the source positions. It does not block the air grid.
#include "terrain.hpp"
#include "regional_air.hpp"
#include "condensed_air.hpp"
#include "fuel.hpp"
#include <chrono>
#include <iostream>
#include <source_location>
namespace {
using namespace clearing;
using namespace spatial;
using Clock=std::chrono::steady_clock;
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok)throw std::runtime_error("valley replay at line "+std::to_string(line.line()));
}
struct Route {
    Vec a,b;
    bool operator==(const Route &) const=default;
};
Route route(const save::Bytes &data) {
    Walker w;
    auto t=Terrain::restore(data,w);
    auto &u=*t.uplands;
    u.admit(t.world());
    const auto &l=u.land();
    using M=formations::Landscape;
    // Search on the accepted four-metre vertices for lows separated by
    // a higher ridge and 16-24 m horizontally.
    for(int j=301;j<350;++j)for(int i=158;i<221;++i)for(int k:{4,5,6}) {
        double left=l.height(i,j),right=l.height(i+k,j);
        if(std::abs(left-right)>1.5)continue;
        auto low=[&](int x){return l.height(x,j)<std::min(l.height(x-1,j),l.height(x+1,j));};
        if(!low(i)||!low(i+k)||l.height(i+k/2,j)<std::max(left,right)+.5)continue;
        double floor=std::floor(std::min(left,right));
        for(int x:{i,i+k}) {
            Vec pos{double(M::x0+x*M::pitch),l.height(x,j),double(M::z0+j*M::pitch)};
            check(Geology::solid(t.materialAt(pos-Vec{0,.001,0})) && t.materialAt(pos+Vec{0,.001,0})==Rock::air);
        }
        check(t.checkpoint(w)==data);
        std::cout<<"local lows at "<<M::x0+i*4<<' '<<M::x0+(i+k)*4<<" z "<<M::z0+j*4
                 <<" heights "<<left<<' '<<right<<'\n';
        return {{4.25,left-floor+.25,16.25},{4.25+k*4,right-floor+.25,16.25}};
    }
    throw std::runtime_error("no supported terrain route");
}
Burner fire(Vec p){return FuelCharge{}.burner(p,1.,.00125);}
void interfaces(Route s) {
    AirField a(32,6,AirField::Resolution::multiscale);
    a.fires={fire(s.a)};
    auto b=a;
    b.incremental=false;
    size_t checked=0,kept=0;
    for(int tick=0;tick<80;++tick) {
        if(tick==30||tick==60)a.fires[0].position=b.fires[0].position=tick==30?s.b:s.a;
        if(tick==43) a=AirField::load(a.save());
        auto before=a.maintenance.keptFaces;
        a.step();b.step();
        check(a.links.size()==b.links.size());
        for(size_t i=0;i<a.links.size();++i) {
            auto &m=a.links[i],&n=b.links[i];
            check(m.a==n.a && m.b==n.b && m.area==n.area && m.distance==n.distance &&
                  m.axis==n.axis && m.rate==n.rate);
        }
        kept+=a.maintenance.keptFaces-before;
        checked+=a.links.size();
        if(tick%10==9)check(a.save()==b.save());
    }
    std::cout<<"faces "<<checked<<" retained "<<kept<<'\n';
    check(checked && kept);
}
void pressure(Route s) {
    RegionalAir a(32,6);
    a.fires={fire(s.a)};
    auto b=a;
    int first=-1,expected=-1;
    double error=0,temperature=0,oxygen=0;
    unsigned held=0;
    size_t rows=0,full=0;
    // A second location starts cold, then ignites while the first burns.
    for(int tick=0;tick<95;++tick) {
        if(tick==30) {
            a.fires.push_back(fire(s.b));
            b.fires.push_back(fire(s.b));
        }
        auto old=a;
        a.step(RegionalAir::Policy::local);
        b.step(RegionalAir::Policy::full);
        if(tick>=30 && old.identity(s.a).shape && old.identity(s.a).shape==a.identity(s.a).shape)++held;
        rows+=a.work.pressureRows;
        full+=a.work.residentRows;
        if(tick<30)continue;
        Vec probe=s.b+Vec{1.,1.,0.};
        auto x=a.at(probe),y=b.at(probe);
        double local=x.density,ref=y.density;
        temperature=std::max(temperature,std::abs(x.degrees-y.degrees));
        oxygen=std::max(oxygen,std::abs(x.oxygen-y.oxygen));
        if(first<0 && std::abs(local-1.)>1e-7)first=tick;
        if(expected<0 && std::abs(ref-1.)>1e-7)expected=tick;
        error=std::max(error,std::abs(local-ref));
    }
    std::cout<<"pressure probe "<<first<<'/'<<expected<<" delta "<<error<<" retained "
             <<held<<" rows "<<rows<<'/'<<full<<" bytes "<<a.bytes()<<'\n';
    std::cout<<"temp delta "<<temperature<<" oxygen delta "<<oxygen<<'\n';
    // Compare arrival, then use the RegionalAir probe limits for oxygen
    // and temperature. Report density separately, in units of ambient.
    check(held && first>=30 && expected>=30 && std::abs(first-expected)<=1);
    check(oxygen<1.e-5 && temperature<.1 && error<1.e-4);
}
void cooling(Route s) {
    using I=IndependentAir;
    auto scheduled=I::localPressure(),control=scheduled;
    control.pressureTolerance=0;
    I a(32,6);
    // Bracket X=8 and X=12 m along a calm-air transect.
    a.burners()={fire(s.a)};
    auto b=a;
    size_t rows=0,possible=0,missed=0;
    double peak=0,worst=0,temp=0;
    for(int tick=0;tick<2700;++tick) {
        if(tick==300) {a.burners().clear();b.burners().clear();}
        I::Profile work;
        a.step(scheduled,&work);b.step(control);
        rows+=work.pressureRows;
        possible+=work.pressureBudget;
        for(double d:{3.5,4.5,7.5,8.5}) {
            Vec probe=s.a+Vec{d,2,0};
            auto x=a.at(probe),y=b.at(probe);
            peak=std::max(peak,y.smoke);
            worst=std::max(worst,std::abs(x.smoke-y.smoke));
            temp=std::max(temp,std::abs(x.degrees-y.degrees));
            if(y.smoke>1e-6 && x.smoke<=1e-6)++missed;
        }
        if(tick==299 || tick==1499 || tick==2699) {
            auto stats=a.stats();
            std::cout<<"t "<<(tick+1)*.05<<" air "<<stats.air.records<<'/'<<stats.air.cells
                     <<" soot "<<stats.smoke.records<<'/'<<stats.smoke.cells
                     <<" bytes "<<stats.air.payloadBytes+stats.smoke.payloadBytes
                     <<" heat "<<a.inventory().joules<<'/'<<b.inventory().joules<<'\n';
            check(std::abs(a.residual().joules)<1.e-4 && std::abs(b.residual().joules)<1.e-4);
        }
    }
    std::cout<<"pressure rows "<<rows<<'/'<<possible<<" reference peak "<<peak
             <<" max smoke diff "<<worst<<" max K "<<temp<<" missed "<<missed<<'\n';
    check(rows<possible && peak>1.e-6 && temp<.1 && worst<peak*.05 && !missed);
}
void travel(Route s) {
    CondensedAir local(32,6);
    local.fires={fire(s.a)};
    auto rebuilt=local;
    size_t retained=0,changes=0;
    double late[2]{};
    for(int tick=0;tick<800;++tick) {
        if(tick%40==0) {
            auto dest=(tick/40)%2?s.b:s.a;
            local.fires[0].position=rebuilt.fires[0].position=dest;
        }
        if(tick==403)local=CondensedAir::load(local.save());
        auto start=Clock::now();
        local.step();
        auto split=Clock::now();
        rebuilt.step(false);
        if(tick>=600) {
            late[0]+=std::chrono::duration<double,std::micro>(split-start).count();
            late[1]+=std::chrono::duration<double,std::micro>(Clock::now()-split).count();
        }
        retained+=local.maintenance().retained;
        changes+=local.maintenance().patches;
        if(tick%20==19)check(local.save()==rebuilt.save());
    }
    auto stats=local.stats();
    std::cout<<"route patches "<<retained<<'/'<<changes<<" records "<<stats.records<<" bytes "<<stats.bytes
             <<" late us "<<late[0]/200<<'/'<<late[1]/200<<'\n';
    check(retained>0 && changes>0);
}
}
int main(int argc,char **argv) try {
    std::cout<<std::unitbuf;
    Terrain t;
    Walker w;
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(w,6);
    auto sites=route(t.checkpoint(w));
    // Once the physical inputs agree one solver comparison suffices.
    for(int i=1;i<argc;i++)check(route(save::read(argv[i]))==sites);
    interfaces(sites);
    pressure(sites);
    travel(sites);
    cooling(sites);
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
