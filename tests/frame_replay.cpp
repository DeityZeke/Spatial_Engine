#include "survey_pad.hpp"
#include "frame_replay.hpp"

namespace {
using namespace survey_pad;
using namespace frame_trial;
constexpr double pi=std::numbers::pi;

void collapse(const Pad &pad) {
    Vec pin=pad.origin+Vec{.75,1.25,1};
    Body3 deck{31,1,Solid::box,{2,.125,.5},500,{pin+Vec{1,0,0}}};
    constexpr double load=180,station=1.875;
    double weight=62.5*g;
    Tie healthy{.025,.005,5e6},damaged=healthy;
    check(!loadSpan(healthy,deck,pin,station,load,pad.origin.y));
    check(!healthy.broken);
    near(healthy.load*station,weight+2*load);
    damaged.thickness=.003;
    check(!loadSpan(damaged,deck,pin,station,0,pad.origin.y));
    check(!damaged.broken);
    auto prior=damaged.load;
    bool rejected=false;
    try{loadSpan(damaged,deck,pin,station,load,pin.y);}catch(const std::invalid_argument &){rejected=true;}
    check(rejected && !damaged.broken && damaged.load==prior);
    auto fall=loadSpan(damaged,deck,pin,station,load,pad.origin.y);
    check(fall.has_value());
    check(damaged.broken && !damaged.load);
    auto hit=*fall;
    pad.verify(hit.point);
    // Direct corner geometry, then integrate time by quadrature of the
    // energy equation with theta = u*u to regularize the release from rest.
    double theta=std::asin(1.25/std::hypot(2.,.0625))-std::atan(.0625/2);
    near(hit.angle,-theta);
    double inertia=62.5*(4./3+.125*.125/12);
    double moment=weight+2*load;
    double du=std::sqrt(theta)/10000,seconds=0;
    for(int i=0;i<10000;++i) {
        double u=(i+.5)*du;
        seconds+=du*2*u/std::sqrt(2*moment*std::sin(u*u)/inertia);
    }
    near(hit.seconds,seconds,1e-7);
    near(hit.loss,moment*std::sin(theta),1e-5);
    near(hit.impulse*(hit.point.x-pin.x),-inertia*hit.omega);
    damaged.apply(deck,station,0);
    check(damaged.broken && !damaged.load);
    std::cout<<"tie demand "<<healthy.load<<" N fall "<<hit.seconds<<" s loss "<<hit.loss<<" J\n";
}
void tipping(const Pad &pad) {
    Vec foot=pad.origin+Vec{1.5,0,1.5};
    Body3 post{32,1,Solid::box,{.375,1.25,.25},480};
    Vec com{-.1875,.625,0};
    double critical=std::atan(.375/1.25);
    for(int sign:{-1,1}) {
        double angle=-(critical+sign*.05);
        auto hit=release(post,foot,com,angle,pad.origin.y);
        pad.verify(hit.point);
        double end=sign<0?0:-pi/2;
        near(hit.angle,end);
        double startHeight=length(com)*std::cos(.05);
        double endHeight=sign<0?.625:.1875;
        near(hit.loss,post.mass()*g*(startHeight-endHeight),1e-5);
        check((hit.point.x-foot.x)*sign>0);
        std::cout<<"post lean "<<-angle<<" end "<<hit.angle<<" impact "<<hit.impulse<<" Ns\n";
    }
}
void tumble(const Pad &pad) {
    double floor=pad.origin.y;
    Vec centre=pad.origin+Vec{2,1.75,1.5};
    Body3 b{43,2,Solid::box,{.625,.5,.375},400,
            Rigid::rotation(z,.26,centre).compose(Rigid::rotation({1,0,0},.44)),
            {.25,-2.5,.125},{.5,.37,-.6}};
    auto initial=b;
    auto strike=drop(b,floor,.4,1./240);
    auto finer=Body3::restore(initial.checkpoint());
    auto ref=drop(finer,floor,.4,1./960);
    pad.verify(strike.point);
    near(strike.time,ref.time,1e-5);
    near(length(strike.point-ref.point),0,1e-5);
    near(strike.impulse,ref.impulse,.001);
    near(strike.point.y,floor,1e-8);
    auto arm=strike.point-b.pose.origin;
    near(b.velocityAt(arm).y,-.4*strike.speed);
    near(b.velocity.y-initial.velocity.y+g*strike.time,strike.impulse/b.mass());
    near(length(b.spinMomentum-initial.spinMomentum-cross(arm,up*strike.impulse)),0);
    near(strike.loss,-.5*.6*strike.speed*strike.impulse);
    near(b.kinetic()+strike.loss,initial.kinetic()+b.mass()*g*(centre.y-b.pose.origin.y),1e-6);
    check(strike.loss>0 && b.spinMomentum!=initial.spinMomentum);
    auto slow=initial;
    slow.velocity={};
    auto before=slow.checkpoint();
    bool invalid=false;
    try{drop(slow,floor,.4,1./240);}catch(const std::invalid_argument &){invalid=true;}
    check(invalid && slow.checkpoint()==before);
    std::cout<<"box strike "<<strike.time<<" s impulse "<<strike.impulse<<" Ns loss "<<strike.loss<<" J\n";
}
}
int main(int argc,char **argv) {
    run(argc,argv,[](const Pad &p){collapse(p);tipping(p);tumble(p);});
}
