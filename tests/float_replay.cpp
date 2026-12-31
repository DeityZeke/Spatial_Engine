#include "terrain.hpp"
#include "river_beam.hpp"
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using Beam=spatial::examples::RiverBeam;
constexpr unsigned n=Beam::n;
constexpr double g=9.81,dt=1./60,dx=.5,rho=1000,kg=1.5*.375*.375*600;
void check(bool ok,std::source_location l=std::source_location::current()) {
    if(!ok)throw std::runtime_error("float_replay.cpp "+std::to_string(l.line()));
}
void near(double a,double b,double tol=1e-9,std::source_location l=std::source_location::current()) {
    if(std::abs(a-b)>tol)std::cerr<<a<<" expected "<<b<<" tol "<<tol<<'\n';
    check(std::abs(a-b)<=tol,l);
}
void reject(auto fn){
    try{fn();}catch(const std::invalid_argument &){return;}
    check(false);
}
struct Site {
    const Uplands::Fork &bed;
    Rigid frame;
    explicit Site(const Uplands::Fork &f):bed(f),
        frame{{f.centerX(0),f.bottom(0)-1,Uplands::Fork::z0},{0,0,1},{0,1,0},{-1,0,0}} {}
    OpenChannel water(bool pulse,bool equilibrium=false) const {
        Scene sections;
        for(unsigned j=0;j<9;j++) {
            double y=bed.bottom(j)-frame.origin.y;
            sections.items.push_back({j+1,alignedBox({{4.*j,y-1,-1},{4.*j+4,y,1}}),0});
        }
        Domain d{12,0,frame,std::make_shared<const Obstacles>(sections)};
        OpenChannel river(n,2,Domains(1,{&d,1}),frame,dx);
        for(unsigned i=0;i<n;i++) {
            near(river.floor(i)+frame.origin.y,bed.bottom(i/8));
            double m=1000*(1.75-river.floor(i));
            if(equilibrium) {
                double extent=std::max(0.,std::min((i+1)*dx,13.75)-std::max(i*dx,12.25));
                m-=rho*.225*.375*extent;
            }
            if(pulse && i<12)m+=650;
            river.pour(i,{m,m*4180*(pulse && i<12?24:12.)});
        }
        return river;
    }
};
// Integrate vertical strips of the rotated rectangle, independently
// of the engine's 3D convex clips. Split at corners and water crossings.
struct Moments {double volume{},mx{},my{};};
Moments strips(Beam::State m,unsigned i,double y) {
    if(std::abs((i+.5)*dx-m.x)>1.1)return {};
    double c=std::cos(m.angle),s=std::sin(m.angle),a=i*dx,b=a+dx;
    std::array<Vec,4> p{};
    for(int k=0;k<4;k++) {
        double x=(k==1 || k==2)?.75:-.75,h=k<2?-.1875:.1875;
        p[k]={m.x+x*c-h*s,m.y+x*s+h*c,0};
    }
    std::vector<double> cuts{a,b};
    for(int k=0;k<4;k++) {
        auto q=p[k],r=p[(k+1)%4];
        cuts.push_back(std::clamp(q.x,a,b));
        if((q.y<y)!=(r.y<y))
            cuts.push_back(std::clamp(q.x+(y-q.y)*(r.x-q.x)/(r.y-q.y),a,b));
    }
    std::sort(cuts.begin(),cuts.end());
    Moments out;
    for(unsigned j=1;j<cuts.size();j++) {
        double h=.5*(cuts[j]-cuts[j-1]);
        if(h<1e-13)continue;
        for(double sign:{-1.,1.}) {
            double x=cuts[j-1]+h*(1+sign/std::sqrt(3.)),low=1e6,high=-1e6;
            for(int k=0;k<4;k++) {
                auto q=p[k],r=p[(k+1)%4];
                if((q.x<x)==(r.x<x))continue;
                double v=q.y+(x-q.x)*(r.y-q.y)/(r.x-q.x);
                low=std::min(low,v);high=std::max(high,v);
            }
            high=std::min(y,high);
            double v=.375*h*std::max(0.,high-low);
            out.volume+=v;out.mx+=v*x;out.my+=v*.5*(low+high);
        }
    }
    return out;
}
struct Audit {
    double volume{},momentum{},reaction{},pressureMoment{},flowForce{},torque{};
};
Audit audit(const Beam &b,Liquid initial) {
    Audit r;
    auto m=b.motion();
    r.momentum=kg*m.vx;
    auto depth=[&](unsigned i){return b.section(i).level-b.cell(i).bed;};
    double mass=0,heat=0,capacity=0;
    for(unsigned i=0;i<n;i++) {
        auto &c=b.cell(i);
        auto &s=b.section(i);
        auto part=strips(m,i,s.level);
        near(part.volume,s.volume,1e-11);
        near(part.volume*s.centre.x,part.mx);
        near(part.volume*s.centre.y,part.my);
        near(c.water.kg/rho+part.volume,depth(i),1e-10);
        capacity+=depth(i);
        r.volume+=part.volume;
        mass+=c.water.kg;heat+=c.water.joules;
        r.momentum+=c.momentum;
        if(part.volume>1e-12) {
            double x=part.mx/part.volume-m.x,y=part.my/part.volume-m.y;
            double slope=b.section(i+1).level-b.section(i-1).level;
            double force=rho*part.volume*(3*(c.velocity()-m.vx+y*m.omega)-g*slope);
            r.flowForce+=force;
            r.pressureMoment+=rho*g*part.volume*x;
            r.torque+=rho*part.volume*x*(g-4*(m.vy+m.omega*x))-y*force;
        }
        // Resolve horizontal hydrostatic force on each vertical
        // riser, retaining the exposed pressure on the deeper side.
        if(i) {
            double step=c.bed-b.cell(i-1).bed;
            double side=step>0?depth(i-1):depth(i);
            double wet=std::min(side,std::abs(step));
            r.reaction-=g*step/std::max(1e-15,std::abs(step))*wet*(side-.5*wet);
        }
    }
    for(unsigned i:{0u,n-1}) {
        double sign=i?-1:1,h=depth(i),u=b.cell(i).velocity();
        r.reaction+=sign*.5*g*h*h+h*u*(sign*u-std::abs(u)-std::sqrt(g*h));
    }
    r.reaction*=dt*rho*2;
    near(mass,initial.kg,1e-6);near(heat,initial.joules,.001);
    near(capacity-r.volume,initial.kg/rho,1e-9);
    return r;
}
void still(const Site &site,const MaterialAssembly &stock) {
    auto control=site.water(false,true);
    Beam settled(control,stock,{13,1.75+.1875-.225,0});
    for(int k=0;k<60;k++) {
        auto step=settled.advance();
        near(step.lift,kg*g,1.e-6);
        near(step.torque,0,1.e-6);
        near(settled.motion().y,1.75+.1875-.225);
        near(settled.motion().angle,0);
    }
    for(unsigned i=0;i<n;i++)near(settled.section(i).level,1.75);
    auto calm=site.water(false);
    Beam up(calm,stock,{13,1.71,.1}),down(calm,stock,{13,1.71,-.1});
    auto q=up.advance(),r=down.advance();
    check(q.torque<0 && r.torque>0);
    near(q.torque,-r.torque,1e-7);
    near(q.lift,r.lift);
    near(up.motion().vx,-down.motion().vx);
    reject([&]{Beam outside(calm,stock,{.5,1.71,0});});
    reject([&]{Beam grounded(calm,stock,{13,.7,0});});
    // An accepted, fast outgoing pose cannot publish a partial fluid
    // step when the next pose leaves the admitted reach.
    Beam edge(calm,stock,{1.28,1.71,0,-4});
    auto bytes=edge.checkpoint();
    reject([&]{edge.advance();});
    check(edge.checkpoint()==bytes);
}
void firstContact(const Site &s,const MaterialAssembly &stock) {
    auto bare=s.water(true);
    Beam flight(bare,stock,{13,4,0});
    // With no immersed volume the hydraulic calculation should
    // reproduce the existing channel independently of the free fall.
    for(int k=1;k<=24;k++) {
        auto step=flight.advance();
        near(step.lift,0);near(flight.motion().vy,-g*k*dt);
        bare.advance();
        for(unsigned i=0;i<n;i++) {
            near(bare.level(i),flight.section(i).level);
            near(bare.velocity(i),flight.cell(i).velocity());
        }
    }
    // Start exactly level and floating. No angular kick is prescribed.
    auto pulse=s.water(true,true);
    Beam free(pulse,stock,{13,1.75+.1875-.225,0});
    auto initial=pulse.inventory();
    double peak=0;
    for(int k=1;k<=300;k++) {
        free.advance();
        audit(free,initial);
        if(k<=10)near(free.motion().angle,0);
        peak=std::max(peak,std::abs(free.motion().angle));
    }
    std::cout<<" level release peak rad "<<peak<<'\n';
    check(peak>.005 && free.motion().x>14);
}
void pulse(const Site &s,MaterialAssembly &stock) {
    auto water=s.water(true),empty=water;
    auto initial=water.inventory();
    Beam b(water,stock,{13,1.71,.10});
    near(b.kg(),kg);
    auto prior=audit(b,initial);
    std::optional<Beam> replay;
    double maxPitch=0,minPitch=0,maxTravel=0,maxRise=0,maxSignal=0,reverse=0,top=0,low=1e3;
    double initialRise=b.section(25).level-empty.level(25);
    check(initialRise>.02 && prior.pressureMoment<0);
    int front=0;
    for(int tick=1;tick<=840;tick++) {
        auto before=b.motion();
        auto receipt=b.advance();
        empty.advance();
        auto now=b.motion();
        auto after=audit(b,initial);
        near(receipt.supportImpulse,prior.reaction,1e-8);
        near(after.momentum-prior.momentum,prior.reaction,1e-7);
        near(receipt.lift,prior.volume*rho*g,1e-7);
        near((now.vx-before.vx)*kg,dt*prior.flowForce,1e-8);
        near((now.omega-before.omega)*kg*(1.5*1.5+.375*.375)/12,dt*prior.torque,1e-8);
        prior=after;
        if(tick==180) {
            auto data=b.checkpoint();
            replay=Beam::restore(data,Beam(water,stock,{13,1.71,.1}));
            check(data==replay->checkpoint());
            reject([&]{Beam::restore(data,Beam(s.water(false),stock,{13,1.71,.1}));});
            data[23]^=1;
            reject([&]{Beam::restore(data,b);});
        } else if(replay) {
            replay->advance();
            if(tick%60==0)check(b.checkpoint()==replay->checkpoint());
        }
        if(tick%60==0) {
            auto world=s.frame.compose(b.pose());
            stock.place(50,world);
            auto p=stock.solid().body.pose();
            near(p.origin.z,now.x+s.frame.origin.z);
            near(p.x.y,std::sin(now.angle));
            near(stock.solid().inventory().mass,kg);
        }
        double signal=std::abs(empty.level(40)-b.section(40).level);
        if(!front && signal>.0001)front=tick;
        maxSignal=std::max(maxSignal,signal);
        if(tick>90)maxPitch=std::max(maxPitch,now.angle);
        minPitch=std::min(minPitch,now.angle);
        maxTravel=std::max(maxTravel,now.x-13);
        if(maxTravel>1)reverse=std::min(reverse,now.vx);
        maxRise=std::max(maxRise,now.y-1.71);
        top=std::max(top,prior.volume);low=std::min(low,prior.volume);
    }
    std::cout<<" water kg "<<initial.kg<<" initial rise "<<initialRise<<" pitch min/max "<<minPitch
             <<" / "<<maxPitch<<" travel "<<maxTravel<<" end x "<<b.motion().x<<" back "<<reverse
             <<" rise "<<maxRise<<" displaced "<<low<<".."<<top<<" front "<<front
             <<" max signal "<<maxSignal<<'\n';
    check(maxPitch>.005 && minPitch<-.005 && maxTravel>1 && reverse<-.05 && maxRise>.1);
    check(low>0 && top-low>.01 && front && maxSignal>.001);
}
void run(const char *name,const save::Bytes &bytes,SolidGeometry type) {
    Walker w;
    auto t=Terrain::restore(bytes,w);
    check(t.uplands && t.uplands->fork() && t.checkpoint(w)==bytes);
    Site s(*t.uplands->fork());
    std::cout<<name<<" site "<<s.frame.origin.x<<','<<s.bed.bottom(0)<<','<<s.frame.origin.z
             <<" fall "<<s.bed.bottom(0)-s.bed.bottom(8)<<'\n';
    MaterialAssembly timber(type,50,s.frame,{{Beam::stock,600,1700,.13,12}},0);
    still(s,timber);
    firstContact(s,timber);
    pulse(s,timber);
    check(t.checkpoint(w)==bytes);
}
}
int main(int argc,char **argv) try {
    check(argc==1 || argc==3);
    std::cout<<std::setprecision(10);
    Terrain t;
    Walker w;
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(w,6);
    run("generated",t.checkpoint(w),SolidGeometry::grid);
    if(argc==3){
        run("grid",save::read(argv[1]),SolidGeometry::grid);
        run("mesh",save::read(argv[2]),SolidGeometry::mesh);
    }
}catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
