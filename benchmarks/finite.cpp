#include "runout.hpp"
#include <chrono>
#include <cstdio>
#include <numeric>

using namespace spatial;
using namespace spatial::mechanics;
using Track=spatial::examples::Runout;
namespace {
using Clock=std::chrono::steady_clock;
struct Timing {
    std::vector<double> us;
    void add(Clock::time_point begin) {
        double t=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
        us.push_back(t);
    }
    double mean() const {return std::accumulate(us.begin(),us.end(),0.)/us.size();}
    double percentile(unsigned p) {
        std::sort(us.begin(),us.end());
        return us[(us.size()*p+99)/100-1];
    }
};
enum Landing {face,edge,tray};
struct HitTime {double time; Landing kind;};
// Independent continuous trajectory for this fixture's first flight.
// At 20 cm or higher, v²/r exceeds the inward gravity component at launch.
// All paths pass over the lower plate, with no approach to the left end.
// Bracket first touch against its upper segment and the floor in 0.1 ms
// intervals, then bisect. Only used outside the timed stepping loop.
HitTime ballistic(unsigned cm) {
    const double a=9.81*std::sin(Track::angle);
    double release=std::sqrt(2*cm*.01/a);
    auto launch=Track::launch(),receiver=Track::landing();
    auto position=[&](double t) {
        return launch.point({a*release*t,Track::radius,0})+Track::gravity*(.5*t*t);
    };
    auto gap=[&](double t) {
        auto p=position(t),d=receiver.localPoint(p);
        return std::min(p.y-Track::floor,std::hypot(std::max(0.,d.x),d.y))-Track::radius;
    };
    for(int i=1;i<=10000;++i) {
        double hi=i*.0001,lo=hi-.0001;
        if(gap(hi)>0) continue;
        for(unsigned k=0;k<44;++k) {
            double t=(lo+hi)*.5;
            if(gap(t)>0) lo=t;
            else hi=t;
        }
        auto p=position(hi);
        return {release+hi,p.y<Track::floor+Track::radius+1e-8?tray:receiver.localPoint(p).x>0?edge:face};
    }
    throw std::runtime_error("no landing");
}
void measure(unsigned hz,unsigned repeat) {
    Timing setup,ticks,active,idle;
    double dt=1./hz,worst=0,common=0,residual=0,arrival=0,penetration=0;
    size_t bytes=0,extra=0,passes=0;
    unsigned counts[3]{},different=0;
    for(unsigned cm=20;cm<=105;++cm) {
        auto ref=ballistic(cm);
        auto start=Clock::now();
        auto supports=Track::stand();
        Journal journal;
        LocalSupport group(Track::balls(cm));
        setup.add(start);
        auto energy=[](const auto &bs) {
            double e=0;
            for(auto &b:bs) e+=b.kinetic()+b.mass()*9.81*b.pose.origin.y;
            return e;
        };
        double initial=energy(group.bodies()),loss=0;
        bool landed=false;
        for(unsigned i=1;i<=3*hz;++i) {
            start=Clock::now();
            auto q=group.step(dt,Track::gravity,supports,journal);
            ticks.add(start);
            (q.active?active:idle).us.push_back(ticks.us.back());
            if(q.passes>1) ++extra;
            passes=std::max(passes,q.passes);
            loss+=q.integrationJ+q.lossJ;
            DomainId plate=group.supportId(1);
            if(!landed && plate && plate!=Track::ramp) {
                Landing k=plate==Track::receiver?(group.onEdge(1)?edge:face):tray;
                ++counts[k];
                auto error=std::abs(i*dt-ref.time);
                if(ref.kind!=k) {
                    ++different;
                    if(repeat==1) std::fprintf(stderr,"%u Hz, %u cm: %u -> %u, %.3f ms\n",
                        hz,cm,unsigned(ref.kind),unsigned(k),1000*error);
                }
                else common=std::max(common,error);
                worst=std::max(worst,error);
                arrival+=error;
                landed=true;
            }
            auto bodies=group.bodies();
            residual=std::max(residual,std::abs(initial-energy(bodies)-loss));
            // Check all three centres against every placed solid, including dormant ones.
            for(auto &b:bodies) for(unsigned id=100;id<=104;++id) {
                auto local=supports->world(id).localPoint(b.pose.origin);
                auto box=*supports->get(id).geometry->bounds();
                auto outside=[&](int j){return std::max({0.,box.lo[j]-local[j],local[j]-box.hi[j]});};
                penetration=std::max(penetration,b.size.x-std::hypot(outside(0),outside(1),outside(2)));
            }
        }
        bytes=std::max(bytes,group.bytes());
        if(!landed || residual>1e-7 || penetration>1e-8) throw std::runtime_error("ramp control failed");
    }
    if(hz==960 && (different || worst>.002)) throw std::runtime_error("grazing regression");
    if(!repeat) return;
    std::printf("%u,%u,%zu,%zu,%zu,%zu,%zu,%u,%u,%u,%u,%.6f,%.6f,%.6f,%.9g,%.9g,"
        "%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",hz,repeat,ticks.us.size(),active.us.size(),
        extra,passes,bytes,counts[face],counts[edge],counts[tray],different,
        arrival*1000/86,worst*1000,common*1000,penetration,residual,
        setup.mean(),active.mean(),idle.mean(),ticks.mean(),ticks.percentile(95),ticks.percentile(100));
}
}
int main() {
    std::puts("hz,repeat,steps,active,repeat_steps,max_passes,bytes,face,edge,tray,different,"
              "mae_ms,max_ms,matched_max_ms,penetration_m,energy_error_J,"
              "setup_us,active_us,idle_us,mean_us,p95_us,max_us");
    for(unsigned r=0;r<=3;++r) for(unsigned hz:{120u,240u,480u,960u}) measure(hz,r);
}
