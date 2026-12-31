#include "terrain.hpp"
#include "calendar.hpp"
#include "pendulum.hpp"
#include <iostream>
#include <iomanip>
#include <source_location>
#include <tuple>

namespace {
using namespace clearing;
using namespace spatial::mechanics;
using Clock=WorldCalendar;
using Units=Clock::Units;
using Profile=Clock::Profile;
using Bytes=save::Bytes;
constexpr Units second=60000,epoch=8639*second,end=8*second;
constexpr Units pauseAt=38237;
constexpr Suspension arm{1.,2.,1.,9.81,0.};
constexpr double angle=.25;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("time_replay.cpp "+std::to_string(loc.line()));
}

// Calendar and physical appointments share a transaction. A staged copy
// is affordable for this short headless experiment with distant maps retired.
struct Session {
    Walker w{};
    Terrain t;
    Clock clock;
    Pendulum bob{arm,angle};
    explicit Session(const Bytes &base):t(Terrain::restore(base,w)) {
        check(t.paused && t.checkpoint(w)==base);
        // Set the experiment's calendar origin before admitting the
        // survey. Its own hydraulic history remains on the source clock.
        clock.advance(epoch);
        clock.pause(true);
    }
    void start() {
        check(t.uplands && t.uplands->crown && !t.gallery);
        auto &s=*t.uplands->crown;
        check(s.feeding && s.placed() && s.steps()==600 && s.reserve()==2160.);
        check(t.visitGallery(w) && t.gallery->clock()==0);
        t.uplands->retire();
        t.retireDistantBasin(w.eye);
        pause(false);
    }
    void pause(bool p) {clock.pause(p);t.paused=p;}
    Units elapsed() const {return clock.physical()-epoch;}
    void accept(Units duration,std::vector<double> &crossings,bool fail=false) {
        auto probe=clock;
        if(!probe.advance(duration))return;
        auto next=*this;
        auto events=crossings;
        auto after=probe.physical()-epoch;
        next.clock=probe;
        for(Units i=elapsed()/250+1;i<=after/250;++i) {
            double old=next.bob.radians();
            next.bob.advance(1./240.);
            double now=next.bob.radians();
            if(old>0 && now<=0) {
                events.push_back((double(i-1)+old/(old-now))/240.);
                if(!next.t.gallery->used())check(next.t.gallery->release());
            }
            if(i==7*240)next.bob.impulse(.1);
            if(i%4==0)next.t.advance();
        }
        if(fail)throw std::runtime_error("injected pre-publication failure");
        static_assert(std::is_nothrow_move_assignable_v<Session>);
        *this=std::move(next);crossings.swap(events);
    }
    Bytes save() const {
        records::Writer out;
        for(auto &part:{clock.checkpoint(),bob.checkpoint(),t.checkpoint(w)})
            out.data.insert(out.data.end(),part.begin(),part.end());
        records::seal(out);
        return std::move(out.data);
    }
    static Session restore(const Bytes &b) {
        auto r=records::openChecked(b);
        auto c=Clock::restore(r.take(32));
        auto p=Pendulum::restore(r.take(96));
        records::valid(c.paused() && c.physical()>=epoch && c.physical()<=epoch+end);
        Session s(Bytes(r.rest.begin(),r.rest.end()));
        s.clock=c;s.bob=p;
        records::valid(s.t.gallery && s.t.uplands && s.t.uplands->crown);
        records::valid(s.t.gallery->clock()==s.elapsed()/1000 &&
            s.t.uplands->crown->steps()==600+s.elapsed()/6000 &&
            std::abs(p.seconds()-double(s.elapsed()/250)/240.)<1.e-10);
        s.t.uplands->retire();
        s.t.retireDistantBasin(s.w.eye);
        return s;
    }
};

// Nonlinear period from the arithmetic-geometric mean at the release
// angle. One third of the rod mass contributes to inertia, half to torque.
double period() {
    double a=1.,b=std::cos(angle/2);
    for(int i=0;i<6;++i) {
        auto next=std::sqrt(a*b);
        a=(a+b)*.5;b=next;
    }
    return 2.*std::numbers::pi*std::sqrt((2.+1./3.)/(2.5*9.81))/a;
}
enum class Policy { normal,fast,switching };
struct Result {
    Bytes physical,pendulum;
    std::vector<double> events;
    bool operator==(const Result &) const=default;
};
Result simulate(const Bytes &input,Policy policy,std::span<const Units> cadence,bool restart) {
    Session s(input);s.start();
    Result out;
    auto prior=s.t.uplands->fork()->state().ticks;
    if(policy==Policy::fast)s.clock.select(Profile::fast);
    size_t frame=0;
    auto to=[&](Units goal) {
        while(s.elapsed()<goal) {
            auto dt=std::min(goal-s.elapsed(),cadence[frame++%cadence.size()]);
            s.accept(dt,out.events);
            auto now=s.elapsed();
            Units fast=policy==Policy::normal?0:policy==Policy::fast?now:
                std::clamp<Units>(now,24000,second)-24000;
            Units expected=(epoch+now)*10+14*fast;
            check(s.clock.calendar()==expected && s.clock.day()==expected/5184000000ULL &&
                  s.clock.timeOfDay()==expected%5184000000ULL);
            check(s.t.uplands->fork()->state().ticks==prior+now/1000);
            check(s.t.gallery->clock()==now/1000 && s.t.uplands->crown->steps()==600+now/6000);
            check(std::abs(s.bob.seconds()-double(now/250)/240.)<1.e-10);
        }
    };
    if(policy==Policy::switching) {
        to(24000);
        check(s.clock.timeOfDay()==Clock::unitsPerDay-6*second);
        s.clock.select(Profile::fast);
    }
    if(restart) {
        to(pauseAt);s.pause(true);
        auto paused=s.save();
        check(s.t.gallery->used() && !out.events.empty());
        s.accept(73*second,out.events);
        s.t.advance();
        check(s.save()==paused);
        auto reject=[](const Bytes &bytes) {
            try {(void)Session::restore(bytes);}
            catch(const std::invalid_argument &){return;}
            check(false);
        };
        auto damaged=paused;
        damaged.back()^=1;
        reject(damaged);
        // A valid calendar and a valid outer checksum cannot qualify
        // physical instruments from an earlier appointment.
        auto later=s.clock;
        later.pause(false);later.advance(2000);later.pause(true);
        auto replacement=later.checkpoint();
        records::Writer stale{paused};
        stale.data.resize(stale.data.size()-4);
        std::copy(replacement.begin(),replacement.end(),stale.data.begin());
        records::seal(stale);
        reject(stale.data);
        s=Session::restore(paused);
        s.accept(11*second,out.events);
        check(s.save()==paused);
        s.pause(false);
        auto before=s.save();
        try {s.accept(UINT64_MAX,out.events);check(false);}
        catch(const std::overflow_error &){}
        check(before==s.save());
        bool refused=false;
        try {s.accept(17000,out.events,true);}
        catch(const std::runtime_error &){refused=true;}
        check(refused && before==s.save());
        to(38499); // crosses the next mechanical tick before the next terrain tick
        check(s.t.gallery->clock()==38);
    }
    if(policy==Policy::switching) {
        to(38999);check(s.clock.day()==0 && s.clock.timeOfDay()==Clock::unitsPerDay-24);
        to(39000);check(s.clock.day()==1 && !s.clock.timeOfDay());
        to(second);s.clock.select(Profile::normal);
    }
    to(end);
    check(s.t.uplands->crown->reserve()==2128. && s.t.gallery->clock()==480);
    auto &g=*s.t.gallery;
    check(g.inventory().smoke>0 && std::abs(g.inventory().smoke+g.exported().smoke-Terrain::Gallery::tracer)<1.e-7);
    check(std::abs(s.bob.residual())<1.e-7 && s.bob.externalWork()!=0.);
    check(out.events.size()>=4);
    for(int i=0;i<4;++i)check(std::abs(out.events[i]-(.25+i)*period())<3.e-8);
    out.physical=s.t.checkpoint(s.w);
    out.pendulum=s.bob.checkpoint();
    return out;
}
auto trial(const char *name,const Bytes &input) {
    // Direct uninterrupted authority. Schedule the pulse by an analytic
    // crossing time rounded up to the first accepting Terrain tick.
    Walker w{};
    auto t=Terrain::restore(input,w);
    auto prior=t.uplands->fork()->state().ticks;
    check(t.visitGallery(w));
    t.paused=false;
    int pulse=int(std::ceil(period()*60/4));
    for(int i=1;i<=480;++i) {
        if(i==pulse)check(t.gallery->release());
        t.advance();
    }
    constexpr Units normal[]{960},fast[]{3000},jitter[]{101,1020,4229,600,1250};
    auto a=simulate(input,Policy::normal,normal,false);
    check(a.physical==t.checkpoint(w));
    check(a==simulate(input,Policy::fast,fast,false));
    check(a==simulate(input,Policy::normal,jitter,true));
    check(a==simulate(input,Policy::fast,normal,true));
    check(a==simulate(input,Policy::switching,fast,false));
    check(a==simulate(input,Policy::switching,jitter,true));
    std::cout<<std::setprecision(12)<<name<<" bytes="<<input.size()<<" period="<<(a.events[3]-a.events[0])/3.
             <<" reference="<<period()<<" trigger_tick="<<pulse<<" gallery_g="<<t.gallery->inventory().smoke
             <<" prior_fork_ticks="<<prior<<" reserve_m3="<<t.uplands->crown->reserve()<<'\n';
    // The generated baseline and captured surveys have different
    // pre-existing Dry Fork histories. Preserve each one above.
    return std::tuple{t.uplands->crown->checkpoint(),t.gallery->checkpoint(t.world()),a.pendulum,a.events};
}
}
int main(int argc,char **argv) {
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    auto &s=*t.uplands->crown;
    auto p=s.point(s.pass);
    t.visitScenic(w,{p+Vec{-14,25,8},p,"Crown spill"});
    t.paused=s.feeding=true;
    for(int i=0;i<1800;++i)t.advance(true);
    t.uplands->earthwork(false,w.eye,{});
    for(int i=0;i<1800;++i)t.advance(true);
    auto expected=trial("generated",t.checkpoint(w));
    for(int i=1;i<argc;++i)check(expected==trial(argv[i],save::read(argv[i])));
}
