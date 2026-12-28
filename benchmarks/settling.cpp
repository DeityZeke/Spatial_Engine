#include "rigid_body.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>
#include <string_view>

using namespace spatial;
using namespace spatial::mechanics;
namespace {
using Clock=std::chrono::steady_clock;
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void check(bool ok) {if(!ok) throw std::runtime_error("support benchmark audit");}
constexpr Vec g{0,-9.81,0};
constexpr double dt=1./60;
double energy(std::span<const Body3> bodies) {
    double sum=0;
    for(auto &b:bodies) sum+=b.kinetic()-b.mass()*dot(g,b.pose.origin);
    return sum;
}
void run(unsigned n,unsigned repeat) {
    double w=n;
    std::array<BallPlane,5> planes{{{{0,1,0},0},{{1,0,0},0},{{-1,0,0},-w},{{0,0,1},0},{{0,0,-1},-w}}};
    std::vector<Body3> pile;
    for(unsigned k=0;k<n;++k) for(unsigned x=0;x<n;++x) for(unsigned z=0;z<n;++z)
        pile.push_back({pile.size()+1,1,Solid::ball,{.5,0,0},6/std::numbers::pi,
                        {{x+.5,.625+k*1.08,z+.5}}});
    BallRest rest;
    auto phase=[&](std::string_view name,bool cache) {
        double before=energy(pile),loss=0,defect=0,total=0;
        Vec balance{};
        for(auto &b:pile) balance=balance-b.velocity*b.mass();
        unsigned long long visits=0,iterations=0,contacts=0;
        unsigned largest=0,reused=0;
        std::array<double,60> times;
        for(double &tick:times) {
            auto start=Clock::now();
            SupportStep q;
            try {q=settleBalls(pile,dt,g,planes,cache?&rest:nullptr);}
            catch(...) {
                std::fprintf(stderr,"%s width %u tick %td\n",name.data(),n,&tick-times.data());
                throw;
            }
            tick=us(start);
            total+=tick;
            reused+=q.reused;
            iterations+=q.iterations;
            visits+=q.candidates;
            contacts+=q.contacts;
            largest=std::max(largest,q.largestIsland);
            loss+=q.lossJ;
            defect+=q.integrationJ;
            balance=balance-q.wallImpulse-g*(dt*pile.size());
        }
        double first=times.front();
        std::sort(times.begin(),times.end());
        double error=std::abs(before-energy(pile)-loss-defect),height=0;
        for(auto &b:pile) {
            balance=balance+b.velocity*b.mass();
            auto p=b.pose.origin;
            unsigned index=unsigned(b.id-1),column=index%(n*n);
            // Independent final target for every body, including the
            // column above the one removed base sphere.
            double y=.5+index/(n*n)-(name=="remove" && column==(n/2)*n+n/2);
            height=std::max(height,std::abs(p.y-y));
            check(std::abs(p.x-(column/n+.5))<1e-8 && std::abs(p.z-(column%n+.5))<1e-8);
            check(b.velocity==Vec{});
        }
        check(height<1e-8 && length(balance)<1e-6 && error<1e-5);
        check(name=="rest"?reused==60:name=="eager"?!reused:reused>0 && reused<60);
        if(repeat)
            std::printf("%s,%u,%zu,%u,%.9g,%.9g,%.9g,%.9g,%.9g,%u,%u,%llu,%llu,%llu,%.9g,%.9g,%.9g,%.9g,%.9g\n",
                name.data(),n,pile.size(),repeat,total/60,first,times[29],times[56],times.back(),reused,
                largest,visits,iterations,contacts,loss,defect,error,length(balance),height);
    };
    phase("drop",true);
    auto settled=pile;
    phase("eager",false);
    auto eager=pile;
    pile=settled;
    phase("rest",true);
    for(size_t i=0;i<eager.size();++i) check(eager[i].checkpoint()==pile[i].checkpoint());
    pile.erase(pile.begin()+(n/2)*n+n/2);
    phase("remove",true);
}
}
int main() {
    std::puts("trial,width,count,repeat,mean_us,first_us,p50_us,p95_us,max_us,reused_ticks,largest,candidates,iterations,loaded_rows,endpoint_J,implicit_J,error_J,momentum_error_Ns,height_error_m");
    for(unsigned r=0;r<=3;++r) for(unsigned n:{3u,5u,10u}) run(n,r);
}
