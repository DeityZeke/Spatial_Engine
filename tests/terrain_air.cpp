#include "../examples/terrain_air_site.hpp"
#include <chrono>
#include <iostream>
#include <source_location>

namespace {
using namespace spatial;
using namespace terrain_air_site;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("terrain air check at "+std::to_string(loc.line()));
}
void reject(auto action) {
    try {action();} catch(const std::invalid_argument &) {return;}
    check(false);
}
void advance(TerrainAir &air,int n=2100) {
    while(n--)air.advance();
}
void analytic() {
    Geology g;
    TerrainAir above(g,{{-6,400,-5},{0,407,1}});
    Vec v{3,0,-4};
    above.setWind(v);
    advance(above,48);
    check(length(above.driving()-v*(1-std::exp(-1.)))<1e-12);
    advance(above);
    for(double x:{-6.,-4.85,-2.,std::nextafter(0.,-1.)})
        check(length(above.velocity({x,403.25,-1.7}).value()-v)<1e-10);
    check(!above.velocity({0,403.25,-1.7}));
    reject([&]{above.setWind({0,1,0});});
    reject([&]{above.setWind({17,0,0});});
    reject([&]{above.flux(0,{-5.5,401,0});});
    reject([&]{TerrainAir unsupported(g,{{1998,0,0},{2000,2,1}});});
    reject([&]{TerrainAir unavailable(g,{{-5,-385,-5},{0,-380,1}});});
    reject([&]{TerrainAir excessive(g,{{-5,0,-5},{40,45,40}});});

    // GEO1 sealed gallery in solid rock. Dig both shafts outside its
    // boundary. One external pressure alone cannot sustain net flow.
    Box duct{{1,39,1},{8,42,4}};
    for(int x=1;x<8;++x)check(g.dig(x,40,2));
    TerrainAir air(g,duct);
    air.setWind({4,0,0});
    advance(air);
    check(air.work().cells==7 && air.flux(0,{4,40,2})==0);
    for(int x:{0,8}) {
        while(g.surface(x,2)>40)check(g.dig(x,g.surface(x,2)-1,2));
        check(air.sync(g));
        for(int j=1;j<=8;++j)
            check(std::abs(air.flux(0,{double(j),40,2})-(x==8?4.:0.))<1e-10);
    }
    check(g.replace(4,40,2) && air.sync(g));
    check(!air.velocity({4.5,40.5,2.5}) && std::abs(air.flux(0,{2,40,2}))<1e-10);
    // Reconnect the duct and let the relevant journal entry expire.
    check(g.dig(4,40,2));
    for(size_t i=0;i<Journal::capacity;++i)check(g.dig(400+int(i),0,100));
    check(air.sync(g) && std::abs(air.flux(0,{2,40,2})-4)<1e-10);
}

void budget(const TerrainAir &air,const Geology &g) {
    constexpr Vec axes[]={{1,0,0},{0,1,0},{0,0,1}};
    double incoming=0,outgoing=0,worst=0;
    size_t airCells=0;
    for(double z=bounds.lo.z;z<bounds.hi.z;++z)
        for(double x=bounds.lo.x;x<bounds.hi.x;++x) {
            auto col=g.column(int(x),int(z));
            for(double y=bounds.lo.y;y<bounds.hi.y;++y) {
                Vec p{x,y,z};
                bool free=g.sample(col,int(y))==Rock::air;
                check(free==bool(air.velocity(p+Vec{.5,.5,.5})));
                airCells+=free;
                double residual=0;
                for(int d=0;d<3;++d) {
                    double lo=air.flux(d,p),hi=air.flux(d,p+axes[d]);
                    if(!free)check(!lo && !hi);
                    residual+=hi-lo;
                    auto count=[&](double q) {
                        if(q>0)outgoing+=q;
                        else incoming-=q;
                    };
                    if(p[d]==bounds.lo[d])count(-lo);
                    if(p[d]+1==bounds.hi[d])count(hi);
                }
                worst=std::max(worst,std::abs(residual));
            }
        }
    auto work=air.work();
    check(airCells==work.cells && incoming>0 && std::abs(incoming-outgoing)<1e-8 && worst<1e-9);
    std::cout<<"cells "<<airCells<<" faces "<<work.faces<<" iterations "<<work.iterations
             <<" unit residual "<<work.imbalance<<" bytes "<<air.storageBytes()
             <<" in "<<incoming<<" out "<<outgoing<<" residual "<<worst<<'\n';
}
void cave() {
    Geology g;
    TerrainAir air(g,bounds);
    check(!air.velocity(aim));
    air.setWind(wind);
    advance(air);
    auto speed=[&](Vec p){return length(air.velocity(p).value());};
    double exposed=speed(outside),sheltered=speed(inside);
    check(exposed>3 && sheltered<exposed*.25 && air.flux(1,vent)==0);
    budget(air,g);
    auto closed=air;
    auto before=g;
    check(g.dig(cut[0],cut[1],cut[2]));
    reject([&]{air.checkpoint(g);});
    check(air.sync(g) && air.work().cells==closed.work().cells+1);
    double q=air.flux(1,vent);
    check(q<-1 && std::abs(q-air.flux(1,vent-Vec{0,1,0}))<1e-9);
    check(air.velocity(aim)->y<0 && speed(inside)>sheltered);
    budget(air,g);
    std::cout<<"exposed "<<exposed<<" sheltered "<<sheltered<<" cut exposed "<<speed(outside)<<" opened "<<speed(inside)
             <<" vent "<<q<<" bytes "<<air.storageBytes()<<" checkpoint "<<air.checkpoint(g).size()<<'\n';
    air.setWind(wind*(-1));
    advance(air,20);
    check(air.flux(1,vent)<0 && air.flux(1,vent)>q);
    auto bytes=air.checkpoint(g);
    reject([&]{TerrainAir::restore(bytes,before);});
    auto broken=bytes;
    broken[17]^=1;
    reject([&]{TerrainAir::restore(broken,g);});
    auto resumed=TerrainAir::restore(bytes,g);
    check(resumed.checkpoint(g)==bytes && resumed.velocity(inside)==air.velocity(inside));
    auto released=air;
    released.release();
    check(!released.resident() && !released.velocity(inside) && released.checkpoint(g)==bytes);
    reject([&]{released.flux(1,vent);});
    std::cout<<"released "<<released.storageBytes()<<'\n';
    for(int j=0;j<2100;++j) {
        air.advance();
        resumed.advance();
        released.advance();
        // This observation schedule has no counterpart in the other histories.
        check(air.velocity(j%2?inside:outside).has_value());
    }
    check(released.checkpoint(g)==air.checkpoint(g) && released.sync(g));
    check(resumed.checkpoint(g)==air.checkpoint(g) && released.flux(1,vent)==-q);
    check(air.flux(1,vent)==-q);
    air.setWind({});
    advance(air);
    check(!air.flux(1,vent));
    air.setWind(wind*.5);
    advance(air);
    check(air.flux(1,vent)==.5*q);
    // Stale revisions, a conflicting same-revision branch and another
    // world never acquire the live projection.
    auto alternate=before;
    check(alternate.dig(900,0,100));
    auto live=air.checkpoint(g);
    check(!air.sync(before) && !air.sync(alternate) && !air.sync(Geology(4000,384,11)));
    check(air.checkpoint(g)==live && air.flux(1,vent)==.5*q);
    check(g.dig(900,0,100) && air.sync(g));
    check(air.flux(1,vent)==.5*q);
    check(g.dig(-255,47,1269) && air.sync(g));
    auto fresh=TerrainAir(g,bounds);
    fresh.setWind(wind*.5);
    advance(fresh);
    check(air.velocity(inside)==fresh.velocity(inside));
    double wide=air.flux(1,vent)+air.flux(1,vent+Vec{1,0,0});
    std::cout<<"2 m/s single vent "<<q*.5<<" enlarged "<<wide<<'\n';
    check(wide<q*.5);
    check(g.replace(-255,47,1269) && g.replace(cut[0],cut[1],cut[2]) && air.sync(g));
    check(!air.flux(1,vent) && air.velocity(inside).value()==closed.velocity(inside).value()*.5);
    air.setWind({4,0,0});
    advance(air);
    double crest=speed({-255.5,49.5,1271.5}),floor=speed({-254.5,39.5,1271.5});
    std::cout<<"cross crest "<<crest<<" floor "<<floor
             <<" windward "<<speed({-258.5,50.5,1271.5})<<" lee "<<speed({-248.5,49.5,1271.5})
             <<" valley "<<speed({-253.5,39.5,1276.5})<<'\n';
    check(crest>4 && floor<1);
}

using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void measure(int side) {
    Geology g(side);
    auto begin=Clock::now();
    TerrainAir air(g,bounds);
    double cold=elapsed(begin);
    air.setWind(wind);
    begin=Clock::now();
    for(int i=0;i<36000;++i) {
        if(i%240==0)air.setWind(wind*((i/240)%2?1.:-1.));
        air.advance();
    }
    double cost=elapsed(begin)/600;
    begin=Clock::now();
    double sum=0;
    for(int i=0;i<65536;++i)sum+=air.velocity(i%2?inside:outside).value().z;
    double reads=elapsed(begin);
    check(std::isfinite(sum) && sum>0);
    check(g.dig(300,0,100));
    begin=Clock::now();
    check(air.sync(g));
    double far=elapsed(begin);
    check(g.dig(cut[0],cut[1],cut[2]));
    begin=Clock::now();
    check(air.sync(g));
    double edit=elapsed(begin);
    begin=Clock::now();
    auto saved=air.checkpoint(g);
    double save=elapsed(begin);
    begin=Clock::now();
    auto other=TerrainAir::restore(saved,g);
    double reload=elapsed(begin);
    check(other.checkpoint(g)==saved && other.flux(1,vent)==air.flux(1,vent));
    std::cout<<"us side "<<side<<" cold "<<cold<<" far "<<far<<" edit "<<edit<<" second "<<cost
             <<" 65536 reads "<<reads<<" save "<<save<<" restore "<<reload<<'\n';
}
}
int main() {
    analytic();
    cave();
    for(int side:{4000,64000})measure(side);
}
