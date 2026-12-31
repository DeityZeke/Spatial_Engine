// DRIVE-08..15. A surveyed village, rig controls and installed bearings.
#include "terrain.hpp"
#include "village.hpp"
#include "mill_lab.hpp"
#include "yaw_lab.hpp"
#include "lever.hpp"
#include "shaft_network.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <source_location>
namespace {
using namespace clearing;
using namespace spatial::mechanics;
using Clock=std::chrono::steady_clock;
constexpr double dt=1./60,pi=std::numbers::pi;
constexpr Vec up{0,1,0},axis{0,0,1};
void check(bool test,std::source_location p=std::source_location::current()) {
    if(!test)throw std::runtime_error("mill replay at "+std::to_string(p.line()));
}
void near(double a,double b,double eps=1e-7,std::source_location p=std::source_location::current()) {
    if(std::abs(a-b)>eps)std::cerr<<"actual "<<a<<" expected "<<b<<'\n';
    check(std::abs(a-b)<=eps,p);
}
struct VillageSite {
    Village village;
    Vec origin;
    VillageSite(Style style,const Terrain &t):village(style,Village::playable,Village::Start::idle) {
        auto &fork=*t.uplands->fork();
        origin={fork.centerX(fork.gate),fork.bottom(fork.gate),double(fork.z0+fork.pitch*fork.gate)};
        for(auto &lot:village.lots)lot.origin=lot.origin+origin;
        std::cout<<"Dry Fork "<<origin.x<<' '<<origin.y<<' '<<origin.z<<std::endl;
    }
};
double sails(VillageSite &site,Vec local,double resistance) {
    auto &v=site.village;
    auto &house=v.house(0);
    auto &lot=v.lots[0];
    auto flow=house.draft(lot.air);
    auto panels=WindTrial::boards(2,0);
    Vec wind=house.windVelocity();
    check(length(wind)>0);
    auto z=wind*(-1/length(wind));
    Rigid base{lot.origin+local,cross(up,z),up,z};
    auto sample=[&](Vec p) {
        auto w=house.windAt(p-lot.origin,flow,lot.air.obstacles.get());
        check(!w.indoors);
        return mechanics::Air{w.velocity,1.225};
    };
    double inertia=0;
    for(auto &p:panels)inertia+=p.axialInertia();
    Motion state;
    double torque=0,speed=0;
    for(int k=1;k<=240;++k){
        auto frame=base.compose(Rigid::rotation(axis,state.radians));
        auto load=surfaceLoad(panels,frame,{},frame.z*state.omega,sample);
        auto drive=dot(load.moment,frame.z);
        if(k==1) {
            torque=drive;
            speed=load.meanSpeed;
            // All boards have 30 degree pitch. For axial wind the
            // normal speed is u cos(30) and tangential share is 1/2.
            double reference=0;
            for(auto &p:panels) {
                double u=length(sample(frame.point(p.centre)).velocity);
                reference+=.5*1.225*1.25*.75*u*u*.5*length(p.centre)*length(p.span)*length(p.chord);
            }
            near(torque,reference);
        }
        state=evolve(state,inertia,{drive,0,resistance,0,.01},k*dt);
        near(state.residual(inertia),0);
    }
    std::cout<<"sails wind torque load speed work "<<speed<<' '<<torque<<' '<<resistance<<' '
             <<state.omega<<' '<<state.useful<<std::endl;
    return state.omega;
}
double yaw(unsigned kit) {
    YawLab lab(kit);
    auto &body=lab.body();
    double work=0,first=0;
    for(int k=0;k<960;++k){
        if(k==480) {
            first=lab.error();
            for(int i=0;i<6;++i)lab.key('Q');
        }
        auto before=body.accepted();
        auto q=lab.loads();
        lab.advance();
        auto s=body.accepted();
        work+=(q.carrier+q.childOnCarrier)*(s.carrier.radians-before.carrier.radians)
              +q.spin*(s.child.radians-before.child.radians);
        near(s.child.residual(body.childInertia()),0);
        near(s.carrier.residual(body.carrierInertia()),0);
        near(work,s.carrier.supplied+s.child.supplied-s.carrier.returned-s.child.returned);
    }
    std::cout<<"yaw kit initial final error spin net J "<<kit<<' '<<first<<' '<<lab.error()<<' '
             <<body.accepted().child.speed<<' '<<work<<std::endl;
    return std::abs(lab.error());
}
void runner(){
    MillLab lab;
    check(lab.setRetained(true));
    double work=0,travel=0;
    auto &body=lab.body();
    for(int phase=0;phase<3;++phase) {
        double previous=work,last=0;
        for(int i=0;i<(phase==1?10:phase==2?3:0);++i)lab.key('L');
        for(int k=0;k<360;++k) {
            if(phase==0 && k==180)for(int i=0;i<6;++i)lab.key('Q');
            if(phase==2 && k==60)for(int i=0;i<4;++i)lab.key('D');
            lab.advance();
            auto q=body.last().output;
            travel+=q.positiveRadians-q.negativeRadians;
            work+=lab.settings().load*(q.positiveRadians+q.negativeRadians);
            auto s=body.accepted();
            near(work,s.useful);near(travel,s.angle.z);
            near(s.residual(body.inertias()),0);
            auto wheel=*body.geometry().back().wheel;
            near(wheel.roll(s.angle.z)*wheel.radius,travel*wheel.orbit);
            if(k>=300)last+=q.work;
        }
        std::cout<<"mill load speed work final second "<<lab.settings().load<<' '
                 <<body.accepted().speed.z<<' '<<work-previous<<' '<<last<<std::endl;
        if(phase==1)near(last,0,1e-6);
        else check(work>previous && last>.01);
    }
}
void edit(){
    MillLab fixed(1);
    auto &lab=fixed.body();
    CylinderRig loaded(lab.geometry(),lab.support());
    check(loaded.setRetained(true) && loaded.preparePhase());
    RotaryDrive drive{{5,0,0},.075,2,40};
    drive.lockCarrier=true;
    for(int k=0;k<180;++k)loaded.advance(drive,dt);
    auto impact=loaded.last();
    auto state=loaded.accepted();
    std::cout<<"loaded pushes speed peg "<<impact.pushes<<' '<<length(state.speed)<<' '
             <<impact.parts[1]<<std::endl;
    check(impact.pushes && impact.reused && impact.parts[1]>=3 && std::abs(impact.reaction.z)>0);
    // A radius change needs a new part. Rebase physical angles into the
    // replacement geometry at a loaded standstill.
    near(length(state.speed),0,1e-5);
    loaded.stop();
    auto mounts=loaded.geometry();
    for(unsigned side=0;side<2;++side) {
        auto turn=Rigid::rotation(axis,side?state.angle.z:state.angle.x);
        for(auto &part:mounts[side].parts)part.centre=turn.direction(part.centre);
        for(auto &p:mounts[side].panels) {
            p.centre=turn.direction(p.centre);p.span=turn.direction(p.span);p.chord=turn.direction(p.chord);
        }
    }
    CylinderRig intact(mounts,lab.support());
    check(intact.setRetained(true) && intact.preparePhase());
    auto &peg=mounts.back().parts[impact.parts[1]];
    peg.radius-=.002;
    CylinderRig edited(mounts,lab.support()),detail=edited;
    check(!edited.setRetained(true) && !edited.sharePhase(intact) && !edited.phaseReady());
    bool rejected=false;
    try{(void)CylinderRig::restore(mounts,intact.checkpoint(),lab.support());}
    catch(const std::invalid_argument &){rejected=true;}
    check(rejected);
    check(loaded.retained() && loaded.phaseReady());
    drive.brake=0;
    size_t pushes=0;
    double angleError=0,workError=0;
    for(int k=0;k<180;++k){
        edited.advance(drive,dt);detail.advance(drive,dt);intact.advance(drive,dt);
        loaded.advance(drive,dt);
        angleError=std::max(angleError,length(loaded.accepted().angle-state.angle-intact.accepted().angle));
        workError=std::max(workError,std::abs(loaded.accepted().useful-state.useful-intact.accepted().useful));
        auto s=edited.accepted(),ref=detail.accepted();
        check(s.angle==ref.angle && s.speed==ref.speed && s.useful==ref.useful && !edited.last().reused);
        near(s.residual(edited.inertias()),0);
        pushes+=edited.last().pushes;
    }
    check(edited.checkpoint()==detail.checkpoint() && pushes && edited.accepted().useful>0 &&
          std::abs(edited.accepted().useful-intact.accepted().useful)>.01);
    check(angleError<.001 && workError<.001);
    std::cout<<"edit retained? engaged pushes phase work intact "<<edited.retained()<<' '<<pushes<<' '
             <<edited.accepted().angle.z<<' '<<edited.accepted().useful<<' '<<intact.accepted().useful
             <<" rebase max angle work "<<angleError<<' '<<workError<<std::endl;
}

void movingEdit() {
    MillLab fixed(1);
    auto mounts=fixed.body().geometry();
    // Shorten each output dowel at the root to reserve 6 mm of axial
    // travel in an ideal guide. The working tips keep their original reach.
    constexpr double travel=.006;
    for(size_t i=3;i<mounts.back().parts.size();++i) {
        auto &peg=mounts.back().parts[i];
        peg.length-=travel;
        peg.centre.z-=travel*.5;
    }
    auto support=fixed.body().support();
    CylinderRig cached(mounts,support),detail=cached;
    check(cached.setRetained(true) && cached.preparePhase());
    RotaryDrive drive{{5,0,0},.075,2};
    drive.lockCarrier=true;
    auto compare=[&] {
        auto a=cached.last(),b=detail.last();
        check(cached.checkpoint()==detail.checkpoint());
        check(a.output.work==b.output.work && a.driveWork==b.driveWork &&
              a.contactWork==b.contactWork && a.reaction==b.reaction &&
              a.output.positiveRadians==b.output.positiveRadians &&
              a.output.negativeRadians==b.output.negativeRadians);
        near(cached.accepted().residual(cached.inertias()),0,1e-8);
    };
    for(int i=0;i<240;++i) {
        cached.advance(drive,dt);detail.advance(drive,dt);
        compare();
        auto hit=cached.last();
        if(hit.pushes && hit.endPushes && hit.reused && hit.output.work>0 &&
           std::abs(cached.accepted().speed.z)>.3)break;
    }
    auto hit=cached.last();
    auto start=cached.accepted();
    size_t peg=hit.parts[1];
    check(hit.pushes && hit.endPushes && hit.reused && hit.output.work>0 &&
          std::abs(hit.reaction.z)>0 && peg>=3 && std::abs(start.speed.z)>.3);
    double home=mounts.back().parts[peg].centre.z;
    auto intact=cached;
    // The board blocks another millimetre. Preserve the live profile,
    // latest reaction and all rotary accounts on rejection.
    check(!cached.slideOutputPeg(peg,home+travel+.001));
    // The opposite endpoint is free, but reaching it would tunnel
    // through the board. A no-op must keep a live profile.
    check(!cached.slideOutputPeg(peg,0) && cached.slideOutputPeg(peg,home));
    check(cached.phaseReady() && cached.retained() && cached.last().reaction==hit.reaction);
    compare();
    auto unchanged=[&](RotaryState a) {
        auto b=cached.accepted();
        check(a.angle==b.angle && a.speed==b.speed && a.time==b.time &&
              a.useful==b.useful && a.supplied==b.supplied && a.returned==b.returned &&
              a.heat==b.heat && a.contactLoss==b.contactLoss && a.stepLoss==b.stepLoss);
        check(cached.inertias()==intact.inertias());
    };
    for(auto rig:{&cached,&detail})check(rig->slideOutputPeg(peg,home+travel));
    unchanged(start);
    compare();
    check(cached.requestedRetention() && !cached.retained() && !cached.phaseReady() &&
          !cached.sharePhase(intact) && intact.phaseReady() && !cached.last().pushes);
    auto edited=mounts;
    edited.back().parts[peg].centre.z=home+travel;
    auto copy=CylinderRig::restore(edited,cached.checkpoint(),support);
    bool stale=false;
    try{(void)CylinderRig::restore(mounts,cached.checkpoint(),support);}
    catch(const std::invalid_argument &){stale=true;}
    check(stale);
    size_t fallbacks=0,reused=0,blocked=0;
    double work=0,travelled=0,peak=0;
    for(int i=0;i<180;++i) {
        if(i==60) {
            auto before=cached.accepted();
            for(auto rig:{&cached,&detail,&copy})check(rig->slideOutputPeg(peg,home));
            unchanged(before);
            check(cached.retained() && !cached.phaseReady() && cached.sharePhase(intact));
            check(!detail.retained());
        }
        cached.advance(drive,dt,.003,false,i<60?Transmission::phase:Transmission::standard);
        for(auto rig:{&detail,&copy,&intact})rig->advance(drive,dt);
        compare();
        auto q=cached.last();
        check(copy.checkpoint()==cached.checkpoint());
        if(i<60) {
            check(q.fallbacks==q.steps && !q.reused && !q.boundSteps);
            fallbacks+=q.fallbacks;
            auto probe=cached;
            if(!probe.slideOutputPeg(peg,home)) {
                check(probe.checkpoint()==cached.checkpoint() && !probe.retained() &&
                      probe.last().reaction==q.reaction);
                ++blocked;
            }
        } else reused+=q.reused;
        work+=drive.load*(q.output.positiveRadians+q.output.negativeRadians);
        travelled+=q.output.positiveRadians-q.output.negativeRadians;
        near(start.useful+work,cached.accepted().useful);
        near(start.angle.z+travelled,cached.accepted().angle.z);
        peak=std::max(peak,std::abs(cached.accepted().useful-intact.accepted().useful));
    }
    std::cout<<"moving edit time peg speed work phase fallback reuse peak difference "
             <<start.time<<' '<<peg<<' '<<start.speed.z<<' '<<work<<' '<<travelled<<' '
             <<fallbacks<<' '<<reused<<' '<<peak<<" blocked returns "<<blocked<<std::endl;
    check(fallbacks && reused && blocked && peak>1e-5 && work>0);
}
void twins(){
    MillLab first,second;
    check(first.setRetained(true) && second.setRetained(true) && first.preparePhase() && second.sharePhase(first));
    auto independent=MillLab::restore(second.checkpoint());
    check(independent.setRetained(true) && independent.preparePhase());
    for(int k=0;k<180;++k) {
        for(auto p:{&first,&second,&independent})p->advance(.003,dt,false,Transmission::phaseRim);
        check(first.checkpoint()==second.checkpoint() && second.checkpoint()==independent.checkpoint());
    }
    auto bytes=first.checkpoint();
    first.key('G');
    auto detail=MillLab::restore(bytes);
    detail.key('G');
    check(first.apart() && !first.body().phaseReady() && second.body().phaseReady());
    size_t fallback=0,bound=0;
    for(int k=0;k<90;++k){
        first.advance(.003,dt,false,Transmission::phaseRim);
        detail.advance();
        second.advance(.003,dt,false,Transmission::phaseRim);
        independent.advance(.003,dt,false,Transmission::phaseRim);
        check(first.checkpoint()==detail.checkpoint() && second.checkpoint()==independent.checkpoint());
        fallback+=first.body().last().fallbacks;bound+=second.body().last().boundSteps;
    }
    std::cout<<"phase bytes fallback bound detached attached J "<<second.body().phaseBytes()<<' '
             <<fallback<<' '<<bound<<' '<<first.body().accepted().useful<<' '<<second.body().accepted().useful<<std::endl;
    check(fallback && bound && second.body().accepted().useful>first.body().accepted().useful);
}
void lever(Vec base) {
    Lever beam;
    LeverRig rig(beam,{8,12,60},{-beam.limit,0});
    auto support=std::make_shared<const Obstacles>(Scene{{{1,
        Box{{-beam.left,-beam.height/2,-beam.depth/2},{beam.right,beam.height/2,beam.depth/2}},0}},{}});
    auto frame=[&]{return Domain{37,0,Rigid::rotation(axis,rig.state().angle,base),support};};
    auto d=frame();
    auto domains=Domains::paged(1,{&d,1});
    auto height=[&]{return domains->world(37).point({beam.right,0,0}).y;};
    auto low=height();
    double loss[2]{},work=0,rise=0;
    for(unsigned leg=0;leg<2;++leg) {
        if(leg)near(rig.configure({8,12,0}),0);
        unsigned impacts=0;
        for(int k=0;k<300;++k) {
            auto before=rig.state();
            auto q=rig.advance();
            auto step=frame();
            domains=domains->updated(domains->revision(),{&step,1});
            auto dy=height()-low;
            double turn=rig.state().angle-before.angle;
            near(q.work,turn*rig.loads().torque);
            work+=q.work;loss[leg]+=q.stopLoss;impacts+=q.impacts;
            near(work,loss[0]+loss[1]+4*9.81*dy+rig.kinetic(),1e-6);
            if(rig.resting())break;
        }
        check(impacts==1 && rig.resting() && loss[leg]>0);
        if(!leg) {
            rise=height()-low;
            near(rise,2*beam.right*std::sin(beam.limit));
            rig=LeverRig::restore(rig.checkpoint());
        }else near(height(),low);
    }
    near(work,120*beam.limit);near(loss[1],4*9.81*rise);
    std::cout<<"lever rise work upper lower loss "<<rise<<' '<<work<<' '<<loss[0]<<' '<<loss[1]<<std::endl;
}

void shafts(Vec p) {
    ShaftNetwork n({{41,p.x,p.y,24,0},{42,p.x+.75,p.y,36,pi/36},{43,p.x-.75,p.y,36,pi/36}});
    std::array<Inputs,3> u{{{9},{0,0,1.5},{0,0,3}}};
    n.controls(u);
    constexpr double ratio=-2./3;
    auto momentum=[&](unsigned i){return n.read(i).inertia*n.read(i).speed;};
    auto balance=[&]{
        double delivered=0,ke=0;
        for(unsigned i=0;i<3;++i) {delivered+=n.delivered(i);ke+=n.read(i).kinetic();}
        near(delivered,n.ledger().useful);near(n.ledger().residual(ke),0);
    };
    n.advance(1.5);balance();
    check(n.contacts()==2 && n.components()==1);
    near(momentum(0)+ratio*(momentum(1)+momentum(2)),1.5*(9+ratio*4.5));
    near(n.delivered(1),std::abs(n.read(0).angle));
    near(n.delivered(2),2*n.delivered(1));
    auto old=n;
    n.slide(2,true);
    check(n.contacts()==1 && n.components()==2 && n.meshTorque(2)==0);
    for(unsigned i=0;i<3;++i)near(n.read(i).speed,old.read(i).speed);
    near(n.kinetic(),old.kinetic());
    n=ShaftNetwork::restore(n.checkpoint());
    double joined=momentum(0)+ratio*momentum(1),free=momentum(2);
    auto coast=n;
    u[2].load=0;coast.controls(u);
    n.advance(.1);coast.advance(.1);balance();
    near(n.read(0).speed,coast.read(0).speed);near(n.read(1).speed,coast.read(1).speed);
    near(momentum(0)+ratio*momentum(1)-joined,.1*(9+ratio*1.5));
    near(momentum(2)-free,.3);
    near(coast.read(2).speed,old.read(2).speed);
    auto before=n.checkpoint();
    bool rejected=false;
    try{n.slide(2,false);}catch(const std::invalid_argument &){rejected=true;}
    check(rejected && n.checkpoint()==before);
    std::cout<<"shafts joint speed prior drive speed split loaded coasting "<<old.read(0).speed<<' '
             <<n.read(0).speed<<' '<<n.read(2).speed<<' '<<coast.read(2).speed<<std::endl;
}

void population(VillageSite &site,bool stagger) {
    // A small off-axis marker on each input shaft supplies the bounds
    // used to discover machines. Actual contacts stay with CylinderRig.
    Scene marker;
    Box bounds{{.25,-.03125,.5},{.375,.03125,.5625}};
    if(site.village.provider==Style::grid)gridBox(marker,bounds,1,0);
    else meshBox(marker,bounds,1,0);
    auto shape=std::make_shared<const Obstacles>(marker);
    constexpr unsigned count=Village::playable;
    std::vector<MillLab> current(count);
    std::vector<Domain> poses;
    auto position=[&](unsigned i){return site.village.lots[i].origin+Vec{5,0,0};};
    auto pose=[&](unsigned i) {
        auto &mill=current[i];
        auto p=mill.frame().compose(Rigid::rotation(axis,mill.body().accepted().angle.x));
        p.origin=p.origin+position(i);
        return Domain{100+i,0,p,shape};
    };
    for(unsigned i=0;i<count;++i) {
        check(current[i].setRetained(true));
        if(i%2)current[i].key(' ');
        poses.push_back(pose(i));
    }
    auto direct=current;
    auto frames=Domains::paged(1,poses),old=frames;
    auto step=[&](MillLab &m,unsigned i,unsigned tick) {
        if(tick==120+(stagger?i%30:0)) {
            if(m.speed()){
                for(int k=0;k<6;++k)m.key('Q');
                m.key('L');
            }else m.key(' ');
        }
        m.advance();
    };
    auto us=[](Clock::time_point t){return std::chrono::duration<double,std::micro>(Clock::now()-t).count();};
    double discovery=0,publication=0,baseline=0,solves=0;
    unsigned long long updates=0;
    for(unsigned tick=0;tick<180;++tick) {
        std::array<unsigned,count> ids{};
        auto query=[&] {
            auto begin=Clock::now();
            for(unsigned i=0;i<count;++i) {
                auto p=position(i);
                auto found=frames->candidates({p-Vec{1,0,1},p+Vec{1,2,1}},32);
                check(found && !found->empty());
                ids[i]=unsigned(found->front().domain-100);
                for(auto &hit:*found)check(hit.domain==i+100);
            }
            discovery+=us(begin);
        };
        auto reference=[&] {
            auto begin=Clock::now();
            for(unsigned i=0;i<count;++i)step(direct[i],i,tick);
            baseline+=us(begin);
        };
        if(tick%2)reference();
        query();
        auto begin=Clock::now();
        for(auto i:ids)step(current[i],i,tick);
        solves+=us(begin);
        begin=Clock::now();
        poses.clear();
        for(auto i:ids) {
            auto d=pose(i);
            auto &prior=frames->world(d.id);
            if(prior.x!=d.local.x || prior.y!=d.local.y || prior.z!=d.local.z)poses.push_back(d);
        }
        if(!poses.empty())frames=frames->updated(frames->revision(),poses);
        updates+=poses.size();
        publication+=us(begin);
        if(tick%2==0)reference();
        if(tick%30==29)for(unsigned i=0;i<count;++i) {
            check(current[i].checkpoint()==direct[i].checkpoint());
            auto point=Vec{.3125,0,.53125};
            check(frames->world(100+i).point(point)==pose(i).local.point(point));
            if(tick==119 && i%2)check(current[i].body().accepted().speed==Vec{});
        }
    }
    check(old->revision()==1 && frames->revision()>1 && updates>0 &&
          old->world(100).x!=frames->world(100).x);
    std::cout<<"population stagger changes mean tick us baseline solves query publish "<<stagger<<' '
             <<updates<<' '<<baseline/180<<' '<<solves/180<<' '<<discovery/180<<' '<<publication/180<<std::endl;
}
void workshop(VillageSite &site) {
    lever(site.origin+Vec{5,1,0});
    shafts(site.origin+Vec{19,1,0});
    for(bool stagger:{false,true})population(site,stagger);
}
void trial(Style style,const save::Bytes &bytes) {
    Walker w;
    auto terrain=Terrain::restore(bytes,w);
    check(terrain.checkpoint(w)==bytes && terrain.uplands && terrain.uplands->fork());
    VillageSite site(style,terrain);
    auto free=sails(site,{-5,1.5,-1},.2),sheltered=sails(site,{3.9,1.5,2.5},.2);
    check(free>0 && !sheltered);
    check(yaw(2)<10 && yaw(5)>160);
    runner();edit();movingEdit();twins();workshop(site);
    check(terrain.checkpoint(w)==bytes);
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
        trial(Style::grid,t.checkpoint(w));
    } else {
        trial(Style::grid,save::read(argv[1]));
        trial(Style::mesh,save::read(argv[2]));
    }
}catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
