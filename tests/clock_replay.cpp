#include "survey_pad.hpp"
#include "clock_replay.hpp"
#include "calendar.hpp"

namespace {
using namespace survey_pad;
using namespace clock_trial;
using Calendar=WorldCalendar;
constexpr auto s=Calendar::unitsPerSecond;
constexpr Vec axis{0,0,1};
constexpr unsigned duration=600;
Vec footing(const Pad &pad,bool tall) {
    return pad.origin+(tall?Vec{2.75,0,1.5}:Vec{.75,0,1.5});
}
void dial(const Pad &pad,const Design &d,const Escapement &clock,bool tall) {
    Vec foot=footing(pad,tall);
    double width=tall?.6875:.25,height=tall?3.875:2;
    double radius=tall?.5:.125;
    for(double x:{-width,width})for(double z:{-.25,.25})pad.verify(foot+Vec{x,0,z});
    Vec pivot=clock.mount().origin;
    near(pivot.y-foot.y,height-radius-.25);
    check(pivot.y-d.length>foot.y+.1 && pivot.y-d.travel>foot.y+.125);
    std::vector<Domain> domains;
    auto part=[&](unsigned id,Box box,Rigid frame) {
        Scene scene;
        (pad.style==Style::grid?gridBox:meshBox)(scene,box,id,0);
        domains.push_back({id,0,frame,std::make_shared<const Obstacles>(scene)});
    };
    part(1,{{-width,0,-.25},{width,height,-.1875}},{foot});
    for(int side:{-1,1})
        part(3+side,{{-.03125,0,-.1875},{.03125,height,.25}},{foot+Vec{side*(width-.03125),0,0}});
    part(5,{{-.015625,-.125,-.03125},{.015625,0,.03125}},
           {clock.weightPosition()});
    part(6,{{-.03125,-.03125,-.03125},{.03125,.03125,.03125}},{clock.bobPosition()});
    Vec hub=pivot+Vec{0,0,.28125};
    part(7,{{-radius,-radius,-.015625},{radius,radius,0}},{hub});
    for(unsigned i=0;i<2;++i) {
        double angle=i?clock.hours():clock.minutes();
        part(8+i,{{-.0078125,0,0},{.0078125,radius*(i?.625:.875),.0078125}},
             Rigid::rotation(axis,-angle,hub+Vec{0,0,.015625*(i+1)}));
    }
    auto view=Domains::paged(1,domains);
    for(unsigned i=0;i<2;++i) {
        double a=clock.beats()*d.pitch()*.5/(i?720:60);
        Vec p=hub+Vec{std::sin(a),std::cos(a),0}*(radius*(i?.5:.75));
        auto hit=view->obstacles().first(p+axis*.25,axis*(-1),1);
        check(hit.complete && hit.closestKnown && hit.closestKnown->domain==8+i);
    }
}
void inspect(const Escapement &clock,Design d) {
    double nearest=1e9;
    Vec pin=Rigid::rotation(axis,-d.pin(clock.beats()%2)).direction({0,d.radius,0});
    for(unsigned i=0;i<d.teeth;++i) {
        Vec tip=Rigid::rotation(axis,-clock.phase()-i*d.pitch()).direction({0,d.radius,0});
        nearest=std::min(nearest,length(pin-tip));
    }
    near(nearest,0,1e-9);
    near(clock.drop(),clock.beats()*pi*d.drum/d.teeth);
    near(clock.balance(),0,1e-7);
    near(clock.swing().residual(),0,1e-6);
}
void trial(const Pad &pad,bool tall) {
    Design d=tall?Design::tower():Design::caseClock();
    Rigid mount{footing(pad,tall)+Vec{0,tall?3.125:1.625,0}};
    Escapement clock(d,mount),faster(d,mount),fine(d,mount);
    Calendar a(Calendar::Profile::normal),b(Calendar::Profile::fast);
    constexpr auto units=s/120;
    double first=0,last=0;
    for(unsigned i=0;i<duration*120;++i) {
        if(i==90) {
            auto phase=clock.phase();
            auto prior=clock.swing().checkpoint();
            a.pause(true);
            if(auto span=a.advance(s))clock.advance(double(span)/s);
            check(prior==clock.swing().checkpoint() && phase==clock.phase());
            a.pause(false);
        }
        auto n=clock.beats();
        clock.advance(double(a.advance(units))/s);
        faster.advance(double(b.advance(units))/s);
        fine.advance(.5/120);fine.advance(.5/120);
        near(clock.balance(),0,1e-7);
        if(n!=clock.beats()) {
            check(clock.beats()==n+1 && !clock.moving());
            inspect(clock,d);
            if(!n)first=clock.swing().seconds();
            last=clock.swing().seconds();
        }
    }
    // Clocks consume accepted physical intervals. Changing the calendar
    // multiplier cannot change a lock, an impulse or the displayed hand.
    check(a.physical()==duration*s && a.calendar()==10*duration*s && b.calendar()==24*duration*s);
    check(clock.swing().checkpoint()==faster.swing().checkpoint() && clock.phase()==faster.phase());
    check(clock.beats()==fine.beats() && !clock.exhausted() && !clock.moving());
    near(fine.swing().radians(),clock.swing().radians(),1e-6);
    double beat=(last-first)/(clock.beats()-1);
    double expected=pi*std::sqrt(d.length/g)*(1+.08*.08/16);
    near(beat,expected,.005);
    // First centre crossing followed by constant acceleration to the
    // opposite lock. Capture is observed at the next 120 Hz appointment.
    double wheelI=d.diskKg*d.radius*d.radius*.5+d.weight*d.drum*d.drum;
    double firstEstimate=expected*.5+std::sqrt((2*pi/d.teeth)*wheelI/(d.weight*g*d.drum));
    near(first,firstEstimate,.012);
    near(clock.minutes(),2*pi*duration/3600,.01);
    near(clock.hours(),2*pi*duration/43200,.001);
    double supplied=d.weight*g*(mount.origin.y-clock.weightPosition().y);
    near(supplied,clock.swing().externalWork()+clock.lockLoss()+clock.contactLoss(),1e-7);
    check(clock.contactLoss()>0 && clock.lockLoss()>0 && clock.swing().externalWork()>0);
    dial(pad,d,clock,tall);
    std::cout<<(tall?"tower":"case")<<" beats "<<clock.beats()<<" interval "<<beat<<" first "<<first
             <<" drop "<<clock.drop()<<" J supply / swing / collision / lock "<<supplied<<" "
             <<clock.swing().externalWork()<<" "<<clock.contactLoss()<<" "<<clock.lockLoss()<<'\n';
}
void controls() {
    auto d=Design::caseClock();
    d.travel=3.5*d.pitch()*.5*d.drum;
    bool tilted=false;
    try{(void)Escapement(d,Rigid::rotation(axis,.1));}catch(const std::invalid_argument &){tilted=true;}
    check(tilted);
    Escapement shortFall(d,{}),rest(d,{},0);
    for(int i=0;i<1200;++i) {
        shortFall.advance(1./120);
        rest.advance(1./120);
    }
    check(shortFall.exhausted() && shortFall.beats()==3 && !shortFall.moving());
    double h=shortFall.drop(),energy=shortFall.swing().energy();
    for(int i=0;i<1200;++i)shortFall.advance(1./120);
    check(h==shortFall.drop() && energy>shortFall.swing().energy());
    check(!rest.beats() && !rest.drop() && !rest.swing().energy());
    d.crutch=4;
    Escapement blocked(d,{});
    for(int i=0;i<120;++i) {
        auto before=blocked.swing().checkpoint();
        double drop=blocked.drop();
        try{blocked.advance(1./120);}catch(const std::invalid_argument &) {
            check(blocked.moving() && !blocked.beats() && drop==blocked.drop() &&
                  before==blocked.swing().checkpoint());
            return;
        }
    }
    check(false);
}
}
int main(int argc,char **argv) {
    run(argc,argv,[](const Pad &p){controls();trial(p,false);trial(p,true);});
}
