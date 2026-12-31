// WATER-13..16. Site profiles and fixtures stay distinct from survey inventory.
#include "terrain.hpp"
#include "drift_log.hpp"
#include "float_tank.hpp"
#include "reach.hpp"
#include <iostream>
#include <iomanip>
#include <source_location>

namespace {
using namespace clearing;
using namespace spatial::examples;
using Fork=formations::DryFork;
constexpr double dt=OpenChannel::dt,g=9.81;
void check(bool test,std::source_location p=std::source_location::current()) {
    if(!test)throw std::runtime_error("reach_replay.cpp "+std::to_string(p.line()));
}
void near(double a,double b,double eps=1e-7,std::source_location p=std::source_location::current()){
    if(std::abs(a-b)>eps)std::cerr<<"actual "<<a<<" expected "<<b<<'\n';
    check(std::abs(a-b)<=eps,p);
}
Liquid batch(double kg,double c){return {kg,kg*WaterPool::specificHeat*c};}
void same(Liquid a,Liquid b){near(a.kg,b.kg);near(a.joules,b.joules,.001);}

// Straightened Dry Fork. One slab per surveyed 4 m row, sampled at 1 m.
// The neighbouring level control uses the same frame and constant section.
struct Site {
    const Fork &fork;
    Rigid frame;
    explicit Site(const Fork &f):fork(f),
        frame{{f.centerX(0),f.bottom(0)-1.,Fork::z0},{0,0,1},{0,1,0},{-1,0,0}} {}
    OpenChannel bed(unsigned n=36,bool graded=false) const {
        Scene ground;
        for(unsigned j=0;j<n/Fork::pitch;++j){
            double y=graded?fork.bottom(j)-frame.origin.y:1;
            ground.items.push_back({1+j,alignedBox({{4.*j,y-1,-1},{4.*j+4,y,1}}),0});
        }
        Domain d{18,0,frame,std::make_shared<const Obstacles>(ground)};
        OpenChannel w(n,2,Domains(1,{&d,1}),frame);
        for(unsigned i=0;i<n;++i)
            near(w.floor(i)+frame.origin.y,graded?fork.bottom(i/Fork::pitch):fork.bottom(0));
        return w;
    }
    BasinChannel pool(double reachKg,double poolKg) const {
        auto w=bed();
        for(unsigned i=0;i<36;++i) w.pour(i,batch(reachKg,12));
        return {std::move(w),{{36,1,-2},{42,3.75,2}},batch(poolKg,30)};
    }
};

int pulse(const Site &site,bool graded,bool close) {
    auto w=site.bed(36,graded);
    for(unsigned i=0;i<36;++i) {
        double depth=(i<4?3.25:1.75)-w.floor(i);
        w.pour(i,batch(depth*2000,i<4?30:12));
    }
    w.gate(27,1);
    auto initial=w.inventory();
    std::optional<OpenChannel> copy;
    int arrival=0,warm=0,reverse=0;
    double adverse=0,forward=0,isolated=0;
    for(int k=1;k<=1200;++k){
        auto right=[&]{double kg=0;for(unsigned i=27;i<36;++i)kg+=w.storedKg(i);return kg;};
        if(k==121 && close){w.gate(27,0);isolated=right();}
        if(k==301)copy=OpenChannel::restore(w.checkpoint(),site.bed(36,graded));
        auto p=w.momentum(),rise=w.level(19)-w.level(18);
        auto impulse=w.advance();
        near(w.momentum()-p,impulse);
        same(w.inventory(),initial);
        if(copy){copy->advance();if(k%60==0)check(w.checkpoint()==copy->checkpoint());}
        if(close && k>120){check(w.discharge(26)==0);near(right(),isolated);}
        double q=w.discharge(18);
        if(!arrival && w.level(18)>1.76)arrival=k;
        if(!warm && w.temperature(18)>12.01)warm=k;
        if(rise>.0001 && q>adverse)adverse=q;
        forward=std::max(forward,q);
        if(forward>.05 && q<-.05 && !reverse)reverse=k;
    }
    std::cout<<"pulse graded "<<graded<<" gate "<<close<<" arrival warm reverse adverse "
             <<arrival*dt<<' '<<warm*dt<<' '<<reverse*dt<<' '<<adverse<<std::endl;
    check(arrival && warm>arrival && reverse>300 && adverse>.05);
    return reverse;
}

// Direct intersections with the two stock boxes, independent of the table
// of displacement bands used by the vertical guide.
Buoyancy load(Vec p,SolidGeometry type) {
    FloatTank lab;
    lab.key('B');
    auto defs=lab.rig.stock().definitions();
    MaterialAssembly stock(type,9,Rigid{p+Vec{0,2.4,0}},{defs.begin(),defs.end()},0);
    Box tank{p+FloatTank::tank.lo,p+FloatTank::tank.hi};
    Buoyancy wet(tank,stock,batch(72000,12)),dry(tank,stock);
    auto clip=[&](const Buoyancy &w,double y){
        double sum=0;
        for(auto &m:defs){
            auto b=m.support;
            double h=std::clamp(y-w.bottom()-b.lo.y,0.,b.hi.y-b.lo.y);
            sum+=(b.hi.x-b.lo.x)*(b.hi.z-b.lo.z)*h;
        }
        return sum;
    };
    auto spill=wet.spillM3();
    near(spill,clip(wet,tank.hi.y));
    wet.depress(.6);dry.depress(.6);
    check(wet.spillM3()>spill);
    near(wet.spillM3(),clip(wet,tank.hi.y));
    std::optional<Buoyancy> copy;
    for(int k=1;k<=1200;++k) {
        wet.advance();dry.advance();
        for(auto w:{&wet,&dry}){
            double v=clip(*w,w->level());
            near(w->displacedM3(),v);
            near(w->liftN(),v*1000*g);
            near(w->m3()+v,24*(w->level()-p.y));
        }
        auto water=wet.inventory();water.add(wet.spill());
        same(water,batch(72000,12));
        if(k==24) {
            check(wet.speed()>0 && wet.bottom()>p.y+1.8);
            copy=Buoyancy::restore(wet.checkpoint());
        } else if(copy)copy->advance();
        if(copy && k%60==0)check(wet.checkpoint()==copy->checkpoint());
    }
    near(wet.liftN(),wet.kg()*g,.001);
    check(dry.grounded() && dry.liftN()==0 && !dry.spillM3());
    std::cout<<"load kg initial spill final lift draft "<<wet.kg()<<' '<<spill<<' '
             <<wet.spillM3()<<' '<<wet.liftN()<<' '<<wet.draft()<<std::endl;
    return dry;
}

void lake(const Site &site) {
    auto w=site.pool(3000,6000);
    auto longBed=site.bed(48);
    for(unsigned i=0;i<48;++i)longBed.pour(i,i<36?batch(3000,12):batch(500,30));
    longBed.gate(36,1);
    auto total=w.inventory();
    same(longBed.inventory(),total);
    std::optional<BasinChannel> saved;
    std::optional<OpenChannel> resolved;
    int arrival[2]{},warm[2]{},reversal[2]{};
    double out[2]{},peak[2]{};
    for(int k=1;k<=2100;++k) {
        if(k==301 || k==541) {
            double opening=k==301?0:1;
            w.gate(opening);longBed.gate(36,opening);
            if(saved){saved->gate(opening);resolved->gate(36,opening);}
        }
        if(k==361) {
            check(w.opening()==0);
            auto before=w.pool().inventory();
            auto fill=batch(80000,30);
            w.pour(fill);
            total.add(fill);
            out[0]=w.overflow().kg;
            near(out[0],before.kg+fill.kg-66000);
            same(w.overflow(),batch(out[0],30));
            // Match the storage area, rim budget and total inflow. Export
            // only the externally added excess from the resolved tail.
            double tail=0;
            for(unsigned i=36;i<48;++i)tail+=longBed.storedKg(i);
            out[1]=tail+fill.kg-66000;
            for(unsigned i=36;i<48;++i)longBed.pour(i,batch((66000-tail)/12,30));
            saved=BasinChannel::restore(w.checkpoint(),site.pool(3000,6000));
            resolved=OpenChannel::restore(longBed.checkpoint(),site.bed(48));
        }
        double previous=w.pool().inventory().kg,prior=w.channel().momentum();
        auto impulse=w.advance();
        near(w.channel().momentum()-prior,impulse.impulse);
        near(w.pool().inventory().kg+w.overflow().kg-previous-out[0],w.discharge()*1000*dt);
        out[0]=w.overflow().kg;
        longBed.advance();
        if(saved) {
            saved->advance();resolved->advance();
            if(k%60==0) {
                check(w.checkpoint()==saved->checkpoint());
                check(longBed.checkpoint()==resolved->checkpoint());
            }
        }
        auto inventory=w.inventory();inventory.add(w.overflow());same(inventory,total);
        auto extended=longBed.inventory();extended.add(batch(out[1],30));same(extended,total);
        for(unsigned j=0;j<2;++j){
            auto &reach=j?longBed:w.channel();
            double q=j?longBed.discharge(35):w.discharge();
            if(!arrival[j] && std::abs(reach.depth(18)-1.5)>.01)arrival[j]=k;
            if(!warm[j] && reach.temperature(18)>12.25)warm[j]=k;
            if(!reversal[j] && peak[j]>.01 && q<-.01)reversal[j]=k;
            if(k>300 && k<=540)check(!q);
            peak[j]=std::max(peak[j],q);
        }
    }
    for(unsigned j=0;j<2;++j) {
        std::cout<<"lake extended "<<j<<" arrival reverse warm spill T18 "
                 <<arrival[j]*dt<<' '<<reversal[j]*dt<<' '<<warm[j]*dt<<' '<<out[j]<<' '
                 <<(j?longBed:w.channel()).temperature(18)<<std::endl;
        check(arrival[j] && reversal[j]>540 && warm[j]>reversal[j] && out[j]>0);
    }
    check(warm[0]>warm[1] && out[0]<out[1]);
}

// Operator transfer between fixtures. The outflow ledger is cumulative.
// Only the change since the last successful delivery enters the tank.
void spill(const Site &site,Buoyancy sink) {
    auto w=site.pool(6000,65500);
    auto start=w.inventory();
    Liquid delivered;
    auto route=[&] {
        auto r=w.overflow();
        if(r.kg==delivered.kg)return;
        check(r.kg>delivered.kg);
        sink.pour({r.kg-delivered.kg,r.joules-delivered.joules});
        delivered=r;
    };
    for(int k=1;k<=600;++k) {
        w.advance();route();route();sink.advance();
        same(sink.inventory(),delivered);
        auto inventory=w.inventory();
        inventory.add(sink.inventory());
        same(inventory,start);
        if(k==120) {
            check(delivered.kg>0);
            sink=Buoyancy::restore(sink.checkpoint());
            w=BasinChannel::restore(w.checkpoint(),site.pool(6000,65500));
            delivered=sink.inventory();
            route();
        }
    }
    check(!sink.spill().kg && delivered.kg>0);
    std::cout<<"terminal spill to tank kg "<<delivered.kg<<" degrees "
             <<delivered.joules/delivered.kg/WaterPool::specificHeat<<std::endl;
}

// Exact piecewise-constant water control. Clip the rotated horizontal
// footprint to each column, then integrate the linear drag field with
// polygon moments about the stock centre. No sample lattice is shared.
struct Audit {
    using Polygon=std::vector<Vec>;
    double maxVolume{},maxImpulse{},maxWork{},volume{},impulse{},work{},contact{},startEnergy{};
    static constexpr double kg=600*1.5*.375*.375,inertia=kg*(1.5*1.5+.375*.375)/12;
    static Polygon cut(const Polygon &p,double x,int sign) {
        Polygon out;
        if(p.empty())return out;
        Vec a=p.back();
        for(auto b:p) {
            bool inside=sign*(a.x-x)>=0,next=sign*(b.x-x)>=0;
            if(inside!=next)out.push_back(a+(b-a)*((x-a.x)/(b.x-a.x)));
            if(next)out.push_back(b);
            a=b;
        }
        return out;
    }
    void step(DriftLog &log) {
        auto &m=log.motion();
        auto &flow=log.water().channel();
        const auto pose=m.stock().solid().body.pose();
        auto v=m.velocity(log.id);
        double omega=m.yawRate(log.id);
        auto energy=[&] {
            auto u=m.velocity(log.id);
            double r=m.yawRate(log.id);
            return kg*(.5*(u.x*u.x+u.y*u.y)+g*m.centre(log.id).y)+.5*inertia*r*r;
        };
        if(!m.ticks())startEnergy=energy();
        Polygon footprint;
        for(auto corner:std::array<Vec,4>{{{-.75,0,-.1875},{.75,0,-.1875},
                                          {.75,0,.1875},{-.75,0,.1875}}})
            footprint.push_back(pose.direction(corner));
        double area=0,wet=0,force=0,moment=0;
        for(int i=int(pose.origin.x)-1;i<=int(pose.origin.x)+1;++i) {
            double left=i-pose.origin.x;
            auto poly=cut(cut(footprint,left,1),left+1,-1);
            if(poly.empty())continue;
            double a=0,z=0,j=0;
            auto r=poly.back();
            for(auto s:poly) {
                double cross=r.x*s.z-r.z*s.x;
                a+=cross/2;
                z+=cross*(r.z+s.z)/6;
                j+=cross*(dot(r,r)+dot(s,s)+dot(r,s))/12;
                r=s;
            }
            double h=std::clamp(flow.level(i)-pose.origin.y,0.,.375);
            double u=flow.velocity(i)-v.x;
            area+=a;
            wet+=a*h;
            force+=3000*h*(u*a-omega*z);
            moment+=3000*h*(u*z-omega*j);
        }
        near(area,1.5*.375);
        log.advance();
        near(kg*(m.velocity(log.id).x-v.x),dt*(log.dragN()+log.pushN()));
        near(startEnergy+log.workJ(),energy()+log.impactJ()+log.groundJ());
        double dy=m.stock().solid().body.pose().origin.y-pose.origin.y;
        volume+=dt*wet;
        impulse+=dt*force;
        contact+=dt*log.pushN();
        work+=dt*(force*(v.x+.5*dt*force/kg)+moment*(omega+.5*dt*moment/inertia))
              +1000*wet*(g-4*v.y)*dy;
        maxVolume=std::max(maxVolume,std::abs(log.liftN()/(1000*g)-wet));
        maxImpulse=std::max(maxImpulse,std::abs(kg*m.velocity(log.id).x-contact-impulse));
        maxWork=std::max(maxWork,std::abs(log.workJ()-work));
    }
    void report(const DriftLog &log) const {
        check(maxVolume<.005 && maxImpulse<.75 && maxWork<.75);
        std::cout<<"mean wet m3 "<<volume/15<<" drag impulse "<<impulse<<" reaction "<<contact
                 <<" work "<<work<<" reported "<<log.workJ()<<" max deviation V P W "
                 <<maxVolume<<' '<<maxImpulse<<' '<<maxWork<<std::endl;
    }
};

void timber(const Site &site) {
    DriftLog log,free;
    Audit caught,open;
    std::array<Audit,2> before;
    free.key('X');
    constexpr auto id=DriftLog::id;
    const auto &m=log.motion();
    near(m.mass(id).kg,Audit::kg);
    auto mirror=site.pool(1500,54000);
    auto start=mirror.inventory();
    double held=0;
    std::optional<DriftLog> copy;
    for(unsigned k=1;k<=DriftLog::duration;++k){
        auto pose=m.stock().solid().body.pose();
        auto &channel=mirror.channel();
        // Width projected onto the cross section in the site frame.
        double transverse=1.5*std::abs(pose.x.z)+.375*std::abs(pose.z.z);
        double depth=std::clamp(channel.level(27)-pose.origin.y,0.,.375);
        double blocked=log.boom() && log.gap()<=.025?
            transverse*depth/(2*channel.depth(27)):0;
        mirror.gate(27,1-blocked);
        mirror.advance();
        caught.step(log);open.step(free);
        near(log.blocked(),blocked);
        near(channel.discharge(26),log.water().channel().discharge(26));
        for(unsigned i=0;i<36;++i)near(channel.level(i),log.water().channel().level(i));
        same(log.water().inventory(),start);
        same(free.water().inventory(),start);
        if(k==480) {
            held=m.centre(id).x;
            near(log.gap(),0);
            // At broadside the whole footprint lies inside section 27.
            near(transverse,1.5);
            near(log.liftN(),1.5*.375*depth*1000*g);
            check(log.pushN()>0 && log.impactJ()>0 &&
                  std::abs(channel.discharge(26))<std::abs(free.water().channel().discharge(26)));
            std::cout<<"timber held free q "<<channel.discharge(26)<<' '
                     <<free.water().channel().discharge(26)<<" submerged "<<1.5*.375*depth
                     <<" push impulse "<<caught.contact<<std::endl;
            copy=DriftLog::restore(log.checkpoint());
            before={caught,open};
            log.key('X');copy->key('X');
        } else if(copy)copy->advance();
        if(copy && k%60==0){
            check(copy->motion().checkpoint()==m.checkpoint());
            check(copy->water().checkpoint()==log.water().checkpoint());
        }
    }
    check(!log.boom() && held>m.centre(id).x && m.centre(id).x>free.motion().centre(id).x);
    std::cout<<"timber release distance "<<held-m.centre(id).x<<" free final x "
             <<free.motion().centre(id).x<<" work loss "<<log.workJ()<<' '<<log.impactJ()<<std::endl;
    caught.report(log);open.report(free);
    for(unsigned i=0;i<2;++i) {
        auto &a=i?open:caught;
        auto &b=before[i];
        check(a.contact==b.contact && a.volume>b.volume);
        std::cout<<"last 7s free "<<i<<" mean wet drag impulse work "<<(a.volume-b.volume)/7<<' '
                 <<a.impulse-b.impulse<<' '<<a.work-b.work<<std::endl;
    }
}
void trial(const char *name,SolidGeometry type,const save::Bytes &bytes) {
    Walker w;
    auto t=Terrain::restore(bytes,w);
    check(t.checkpoint(w)==bytes && t.uplands && t.uplands->fork() && t.uplands->crown);
    auto &c=*t.uplands->crown;
    auto p=c.point(c.pass);
    Site site(*t.uplands->fork());
    std::cout<<name<<" site "<<site.frame.origin.x<<' '<<site.frame.origin.y+1<<' '
             <<site.frame.origin.z<<" drop "<<site.fork.bottom(0)-site.fork.bottom(8)
             <<" crown "<<p.x<<' '<<p.y<<' '<<p.z<<std::endl;
    for(bool grade:{false,true}) {
        int free=pulse(site,grade,false);
        check(pulse(site,grade,true)<free);
    }
    auto dry=load(p,type);
    lake(site);
    spill(site,std::move(dry));
    timber(site);
    check(t.checkpoint(w)==bytes);
}
}
int main(int argc,char **argv) try {
    std::cout<<std::setprecision(9);
    check(argc==1 || argc==3);
    if(argc==1) {
        Terrain t;
        Walker w;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visit(w,4);
        trial("fresh",SolidGeometry::grid,t.checkpoint(w));
    } else {
        trial("grid",SolidGeometry::grid,save::read(argv[1]));
        trial("mesh",SolidGeometry::mesh,save::read(argv[2]));
    }
}catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
