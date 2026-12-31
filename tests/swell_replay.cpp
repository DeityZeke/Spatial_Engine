#include "terrain.hpp"
#include "swell.hpp"
#include <iomanip>
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing;
using spatial::examples::Swell;
constexpr double g=9.81,rho=1000;
void check(bool ok,std::source_location l=std::source_location::current()) {
    if(!ok)throw std::runtime_error("swell_replay.cpp "+std::to_string(l.line()));
}
void near(double a,double b,double tol=1e-9,std::source_location l=std::source_location::current()) {
    if(std::abs(a-b)>tol)std::cerr<<a<<" expected "<<b<<" tol "<<tol<<'\n';
    check(std::abs(a-b)<=tol,l);
}
void reject(auto fn) {
    try {fn();}catch(const std::invalid_argument &){return;}
    check(false);
}
// Closed flat strip, stress proportional to sin(pi*x/L). Summing
// the layer equations eliminates vertical exchange. The continuous
// depth-integrated solution has just one forced harmonic.
double mode(int n) {
    constexpr double L=48,H=2,k=std::numbers::pi/L,wind=10,tau=1.2*.0015*wind*wind;
    double omega=std::sqrt(g*H)*k,dx=L/n,dt=std::numbers::pi/(omega*n*8);
    Swell w(std::vector<double>(n,H),dx,.01,0);
    std::vector<double> drive(n-1);
    for(int j=1;j<n;j++)drive[j-1]=wind*std::sqrt(std::sin(k*dx*j));
    double worst=0;
    for(int i=1;i<=16*n;i++) {
        if(i==8*n+1)std::fill(drive.begin(),drive.end(),0.);
        w.advance(drive,dt);
        double phase=omega*i*dt;
        double factor=i<=8*n?std::cos(phase)-1:2*std::cos(phase);
        double speed=i<=8*n?std::sin(phase):2*std::sin(phase);
        for(int j=0;j<n;j++) {
            double y=w.rise(j)*rho*g*H*k/tau,q=w.discharge(j)*rho*omega/tau;
            worst=std::max({worst,std::abs(y-factor*std::cos(k*dx*(j+.5))),
                           std::abs(q-speed*std::sin(k*dx*j))});
        }
    }
    check(w.rise(0)>0);
    return worst;
}
struct Transect {
    int x{},z{};
    double surface{};
    std::vector<double> h;
    explicit Transect(const Terrain &t) {
        auto &u=*t.uplands;
        auto &l=u.water();
        using Map=Uplands::Map;
        using Water=Uplands::Water;
        surface=l.level(0);
        int west=Map::x0+Water::i0*4,north=Map::z0+Water::j0*4;
        for(int j=north;j<north+4*Water::cells;j++) {
            std::vector<double> run;
            for(int i=west;i<west+4*Water::cells;i++) {
                auto a=i-Map::x0,b=j-Map::z0;
                double d=surface-u.top(i+.5,j+.5);
                if(d<1 || l.owner(a/4,b/4,a%4>=b%4)!=0){run.clear();continue;}
                run.push_back(d);
                if(run.size()>h.size()){x=i+1-int(run.size());z=j;h=run;}
            }
        }
        check(h.size()>=24);
        double kg=0;
        for(unsigned i=0;i<h.size();i++) {
            Vec p{x+i+.5,surface,z+.5};
            auto hit=u.first(p,{0,-1,0},20);
            check(hit.has_value() && t.materialAt(p)==Rock::air);
            near(*hit,h[i]);
            kg+=rho*h[i];
        }
        check(kg<l.state().pools[0].kg);
        auto [lo,hi]=std::minmax_element(h.begin(),h.end());
        check(*hi-*lo>.5);
        std::cout<<" start "<<x+.5<<','<<surface<<','<<z+.5<<" length "<<h.size()
                 <<" depths "<<*lo<<".."<<*hi<<" kg "<<kg<<'\n';
    }
};
// Unit-width mass, momentum and perturbation energy from the observed
// face velocities and cell levels. Count the wall half cells at rest.
void audit(const Swell &s,const std::vector<double> &h) {
    double e=0,p=0,volume=0,up=0;
    for(unsigned i=0;i<h.size();i++) {
        double y=s.rise(i);
        volume+=y;
        up+=s.upward(i);
        e+=.5*rho*g*y*y;
        if(i) {
            double deep=(h[i]+h[i-1])*.5-.25;
            auto [a,b]=s.velocity(i);
            p+=rho*(.25*a+deep*b);
            e+=.5*rho*(.25*a*a+deep*b*b);
        }
    }
    auto r=s.ledger();
    near(volume,0,1e-11);near(up,0,1e-11);
    near(p,r.impulse,2e-7);
    near(e+r.mix+r.bottom,r.work,1e-7);
}
void circulation(const Transect &a) {
    unsigned n=unsigned(a.h.size());
    // Stronger bed resistance lets the slowest closed-basin mode
    // settle before comparing with the steady two-layer solution.
    Swell s(a.h,1,.012,.12);
    std::vector<double> w(n-1,12.);
    for(int k=0;k<18000;k++) {
        s.advance(w,.05);
        if(k%30==0)audit(s,a.h);
    }
    double slope=0,worst=0;
    for(unsigned i=1;i<n;i++) {
        double d=.5*(a.h[i]+a.h[i-1])-.25;
        // At rest in the mean q=0. Bottom friction, interfacial
        // stress and the same head slope balance in both layers.
        double ratio=.25/d;
        double shear=.012*(1+ratio);
        double u=(1.2*.0015*144/rho)/(shear+ratio*(shear+.12*ratio));
        double v=-ratio*u;
        double dy=(shear*u-.12*v)/(g*d);
        auto f=s.velocity(i);
        worst=std::max({worst,std::abs(f.upper-u),std::abs(f.deep-v)});
        check(f.upper>0 && f.deep<0);
        slope+=dy;
    }
    auto mid=s.velocity(n/2);
    std::cout<<" steady upper/deep m/s "<<mid.upper<<' '<<mid.deep<<" setup mm "
             <<slope*1000<<" max velocity error "<<worst<<" ends "<<s.upward(0)<<' '<<s.upward(n-1)<<'\n';
    check(worst<1e-6 && s.upward(0)>0 && s.upward(n-1)<0);
    near(s.rise(n-1)-s.rise(0),slope,1.e-6);
    audit(s,a.h);
}
void gust(const Terrain &t,const Transect &a) {
    unsigned n=unsigned(a.h.size());
    Swell wave(a.h),opposite(a.h),calm(a.h);
    auto air=t.windField()?*t.windField():TerrainAir(t.world(),terrain_air_site::bounds);
    air.setWind({0,0,0});
    for(int k=0;k<1800;k++)air.advance();
    air.setWind({12,0,0});
    std::vector<double> w(n-1),zero(n-1);
    double crest=0,trough=0;
    int cross=0;
    std::optional<Swell> copy;
    for(int k=1;k<=3600;k++) {
        if(k==241)air.setWind({0,0,0});
        air.advance();
        std::fill(w.begin(),w.end(),air.driving().x);
        wave.advance(w);calm.advance(zero);
        if(copy){copy->advance(w);if(k%60==0)check(copy->checkpoint()==wave.checkpoint());}
        for(auto &x:w)x=-x;
        opposite.advance(w);
        audit(wave,a.h);
        for(unsigned i=0;i<n;i++) {
            near(wave.rise(i),-opposite.rise(i),1e-14);
            near(wave.discharge(i),-opposite.discharge(i),1e-14);
            check(calm.rise(i)==0 && calm.discharge(i)==0);
        }
        if(k==360) {
            auto bytes=wave.checkpoint();
            copy=Swell::restore(bytes,Swell(a.h));
            check(bytes==copy->checkpoint());
            auto changed=a.h;
            changed.front()+=.125;
            reject([&]{Swell::restore(bytes,Swell(changed));});
            w.back()=17;
            reject([&]{wave.advance(w);});
            check(wave.checkpoint()==bytes);
        }
        crest=std::max(crest,wave.rise(n-1));
        trough=std::min(trough,wave.rise(n-1));
        if(k>240 && !cross && wave.rise(n-1)<0)cross=k;
    }
    auto r=wave.ledger();
    std::cout<<" gust mm "<<crest*1000<<' '<<trough*1000<<" first reversal s "<<cross/60.
             <<" work, mixing, bed J "<<r.work<<' '<<r.mix<<' '<<r.bottom<<'\n';
    check(cross>240 && crest>.00005 && trough<-.00005 && r.work>r.mix+r.bottom && r.bottom>0 && r.mix>0);
}
void run(const char *name,const save::Bytes &data) {
    Walker w;
    auto t=Terrain::restore(data,w);
    check(t.uplands && t.checkpoint(w)==data);
    t.uplands->admit(t.world());
    std::cout<<name;
    Transect a(t);
    gust(t,a);
    circulation(a);
    check(t.checkpoint(w)==data);
}
}
int main(int argc,char **argv) try {
    check(argc==1 || argc==3);
    std::cout<<std::setprecision(10);
    auto coarse=mode(24),fine=mode(48),finer=mode(96);
    std::cout<<"flat mode relative scales "<<coarse<<" / "<<fine<<" / "<<finer<<'\n';
    check(finer<.001 && fine>3.9*finer && coarse>3.9*fine);
    Terrain t;
    Walker w;
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(w,6);
    run("generated",t.checkpoint(w));
    if(argc==3){run("grid",save::read(argv[1]));run("mesh",save::read(argv[2]));}
}catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
