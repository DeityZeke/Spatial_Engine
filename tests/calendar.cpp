#include "calendar.hpp"
#include "pendulum.hpp"
#include <cstdio>
#include <source_location>
#include <string>
#include <string_view>

using namespace spatial;
using namespace spatial::mechanics;
namespace {
using Clock=WorldCalendar;
using Profile=Clock::Profile;
constexpr auto second=Clock::unitsPerSecond;
constexpr double pi=std::numbers::pi;

void check(bool condition,std::source_location line=std::source_location::current()) {
    if(!condition) throw std::runtime_error("clock control line "+std::to_string(line.line()));
}
void reject(auto fn) {
    try {fn();} catch(const std::invalid_argument &) {return;}
    check(false);
}
void mapping() {
    for(auto p:{Profile::normal,Profile::fast}) {
        auto day=(p==Profile::normal?8640:3600)*second;
        for(auto ms:{16,20,30,50,17}) {
            Clock c(p);
            auto cadence=ms*second/1000;
            while(c.physical()<day-1) c.advance(std::min(cadence,day-1-c.physical()));
            check(!c.day() && c.timeOfDay()==Clock::unitsPerDay-unsigned(p));
            c.advance(1);
            check(c.day()==1 && !c.timeOfDay() && c.physical()==day);
        }
    }
    Clock c;
    c.advance(6*second);
    check(c.calendar()==60*second);
    c.advance(13); // switch off cadence
    auto previous=c.calendar();
    c.select(Profile::fast);
    check(c.calendar()==previous);
    c.pause(true);
    auto paused=c.checkpoint();
    check(!c.advance(100*second) && paused==c.checkpoint());
    auto copy=Clock::restore(paused);
    check(copy.paused() && !copy.advance(90));
    for(auto *clock:{&c,&copy}) {
        clock->pause(false);
        clock->advance(5*second/2);
        check(clock->calendar()==previous+60*second && clock->physical()==17*second/2+13);
    }
    check(c.checkpoint()==copy.checkpoint());
    auto old=c.calendar();
    c.select(Profile::normal);
    c.advance(1);
    check(c.calendar()==old+10);
    copy=c;
    reject([&]{c.select(Profile(12));});
    check(c.checkpoint()==copy.checkpoint());
    paused.back()^=1;
    reject([&]{Clock::restore(paused);});
    // A repaired checksum cannot make an impossible clock pair reachable.
    paused=c.checkpoint();
    paused[20]^=1;
    records::Writer w;
    w.put(records::checksum(records::View(paused).first(28)));
    std::copy(w.data.begin(),w.data.end(),paused.begin()+28);
    reject([&]{Clock::restore(paused);});
    Clock far;
    far.advance(std::numeric_limits<Clock::Units>::max()/10);
    auto last=far.checkpoint();
    try {far.advance(1);check(false);} catch(const std::overflow_error &) {}
    check(far.checkpoint()==last);
}

// Host publication intervals batch a fixed sequence of mechanical appointments.
// The two clocks feed only accepted physical elapsed time to the appointments.
save::Bytes simulate(Profile p,unsigned ms,bool sample) {
    Clock c(p);
    Pendulum body({.8,2,.6,9.81,.02},.3);
    constexpr auto interval=second/240;
    Clock::Units due=interval;
    while(c.physical()<60*second) {
        c.advance(std::min(ms*second/1000,60*second-c.physical()));
        while(due<=c.physical()) {
            body.advance(1./240);
            if(due==7*second) body.impulse(.1);
            if(due==26*second) body.impulse(-.04);
            due+=interval;
        }
        if(sample) {
            auto before=body.checkpoint(),timestamp=c.checkpoint();
            for(int i=0;i<5;++i) {
                check(body.energy()>0 && c.calendar()==unsigned(p)*c.physical());
                check(std::abs(body.residual())<1e-7);
            }
            check(before==body.checkpoint() && timestamp==c.checkpoint());
        }
    }
    check(std::abs(body.seconds()-60)<1e-9);
    return body.checkpoint();
}
void mechanicalTime() {
    auto state=simulate(Profile::normal,16,false);
    for(auto ms:{16,20,30,50,17}) {
        check(simulate(Profile::normal,ms,false)==state);
        check(simulate(Profile::fast,ms,true)==state);
    }
    Pendulum a({1,2,3,9.81,.03},0);
    check(!a.energy());
    a.impulse(3);
    check(a.omega()==1 && a.externalWork()==1.5); // I = 2 + 3/3
    a.impulse(-1.5);
    check(a.omega()==.5 && a.externalWork()==.375);
    a.advance(.135);
    auto b=Pendulum::restore(a.checkpoint());
    for(int i=0;i<50;++i) {
        auto energy=a.energy();
        a.advance(.2);
        b.advance(.2);
        check(a.energy()<energy && a.bearingHeat()>0 && std::abs(a.residual())<1e-8);
        check(a.checkpoint()==b.checkpoint());
    }
    auto saved=a.checkpoint();
    reject([&]{a.advance(-1);});
    reject([&]{a.impulse(1e9);});
    reject([]{Pendulum invalid({0},.5);});
    check(a.checkpoint()==saved);
    saved.back()^=1;
    reject([&]{Pendulum::restore(saved);});
    // Linearized viscous small-angle solution checks loss separately
    // from the numerical balance of the nonlinear equation.
    Pendulum damped({1,1,0,9.81,.2},1e-5);
    double wd=std::sqrt(9.81-.1*.1);
    for(int i=1;i<=20;++i) {
        damped.advance(.5);
        double t=i*.5;
        double ref=1e-5*std::exp(-.1*t)*(std::cos(wd*t)+(.1/wd)*std::sin(wd*t));
        check(std::abs(damped.radians()-ref)<1e-12);
    }
}

// Quarter-period from energy conservation. Substitute sin(angle/2) =
// sin(amplitude/2) sin(x) to remove the turning point singularity.
double periodReference(Suspension p,double amplitude) {
    constexpr int count=2048;
    double total=0;
    for(int i=0;i<count;++i) {
        double v=std::sin(amplitude/2)*std::sin(.5*pi*(i+.5)/count);
        total+=1/std::sqrt(1-v*v);
    }
    double effective=p.length*(p.bobKg+p.rodKg/3)/(p.bobKg+p.rodKg/2);
    return 2*pi*std::sqrt(effective/p.gravity)*total/count;
}
double run(Suspension p,double angle,int hz,int seconds,bool print) {
    Pendulum bob(p,angle);
    double maxError=0,first=0,last=0;
    int crossings=0;
    for(int i=0;i<hz*seconds;++i) {
        auto start=bob.radians();
        bob.advance(1./hz);
        maxError=std::max(maxError,std::abs(bob.residual()));
        if(start>0 && bob.radians()<=0) {
            last=(i+start/(start-bob.radians()))/hz;
            if(!crossings) first=last;
            ++crossings;
        }
    }
    check(crossings>1);
    double period=(last-first)/(crossings-1);
    double ref=periodReference(p,angle);
    if(print) std::printf("%.6g,%.6g,%.6g,%.6g,%d,%d,%d,%.12g,%.12g,%.12g,%.12g\n",
        p.length,p.bobKg,p.rodKg,angle*180/pi,hz,seconds,crossings-1,period,ref,
        (last-first)-(crossings-1)*ref,maxError);
    check(std::abs(period-ref)<3e-8 && maxError<1e-5);
    return period;
}
} // namespace
int main(int argc,char **argv) {
    bool print=argc==2 && std::string_view(argv[1])=="--measure";
    if(argc!=1 && !print) return 2;
    mapping();
    mechanicalTime();
    if(print) std::puts("length_m,bob_kg,rod_kg,degrees,hz,seconds,periods,period_s,reference_s,elapsed_error_s,max_error_J");
    for(int hz:{240,1200}) {
        double small=run({},.001,hz,60,print);
        check(std::abs(small-2*pi/std::sqrt(9.81))<2e-7);
        double large=run({},pi/3,hz,60,print);
        check(large>1.06*small);
        check(std::abs(run({1,4},pi/3,hz,60,print)-large)<1e-10);
        check(run({1,1,1},pi/3,hz,60,print)<large);
        check(std::abs(run({.25},pi/3,hz,60,print)*2-large)<1e-8);
    }
    if(print) for(int seconds:{3600,8640}) run({},pi/18,240,seconds,true);
}
