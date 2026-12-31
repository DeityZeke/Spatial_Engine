#include "terrain.hpp"
#include "waterwheel.hpp"
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
constexpr double g=9.81,dt=1./240,width=.05,travel=.14,area=1.5,low=.20;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("gate replay "+std::to_string(loc.line()));
}
void near(double a,double b,double eps=1.e-8,std::source_location loc=std::source_location::current()) {
    if(std::abs(a-b)<eps)return;
    std::cerr<<" values "<<a<<" "<<b<<"\n";
    check(false,loc);
}
void reject(auto fn) {
    try {fn();}catch(const std::invalid_argument &){return;}
    check(false);
}
struct Heads {double high,part;};
Heads survey(const Terrain &t) {
    auto &u=*t.uplands;
    auto &c=*u.crown;
    auto p=c.point(c.pass);
    auto sample=[&](double x,double z) {
        double y=u.top(x,z);
        check(t.materialAt({x,y+.01,z})==Rock::air && Geology::solid(t.materialAt({x,y-.01,z})));
        auto d=u.first({x,y+8,z},{0,-1,0},10);
        check(d.has_value());near(*d,8);
        return Vec{x,y,z};
    };
    p=sample(p.x,p.z);
    auto high=p;
    for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++) {
        auto q=sample(p.x+4*i,p.z+4*j);
        if(q.y>high.y)high=q;
    }
    auto mid=sample(std::lerp(p.x,high.x,.75),std::lerp(p.z,high.z,.75));
    check(p.y<mid.y && mid.y<high.y && high.y-p.y<9.8);
    std::cout<<" pass "<<p.x<<","<<p.y<<","<<p.z<<" high "<<high.x<<","<<high.y<<","<<high.z
             <<" heads "<<high.y-p.y<<"/"<<mid.y-p.y;
    return {high.y-p.y,mid.y-p.y};
}
SluiceSetup stores(double head) {
    SluiceSetup s;
    s.width=width;s.travel=travel;s.area=area;s.height=10;
    s.grip=.005;s.slide=.004;
    double a=(low+head)*1500,b=low*1500;
    s.left={a,a*4180*25};s.right={b,b*4180*12};
    return s;
}
// Integrate difference pressure as a rectangle below the lower
// surface and a triangle between the surfaces. The opening is submerged.
double reaction(const Sluice &s) {
    double dh=(s.water(0).kg-s.water(1).kg)/1500;
    double cover=std::min(s.water(0).kg,s.water(1).kg)/1500-s.lift();
    check(cover>0);
    return g*1000*width*dh*(cover+.5*std::abs(dh));
}
void audit(const Sluice &s,double head) {
    auto p=stores(head);
    near(s.water(0).kg+s.water(1).kg,p.left.kg+p.right.kg);
    near(s.water(0).joules+s.water(1).joules,p.left.joules+p.right.joules,1.e-4);
    near(s.normal(),reaction(s));
    double dh=(s.water(0).kg-s.water(1).kg)/1500;
    near(s.rate(),1000*.62*width*s.lift()*std::copysign(std::sqrt(2*g*std::abs(dh)),dh));
    near(s.ledger().headLossJ,375*g*(head*head-dh*dh),1.e-6);
    near(s.residual(),0,1.e-6);
}
struct Lift {double force,drag,through,impulse;};
Lift raise(double head) {
    Sluice gate(stores(head),{10});
    double force=10*g+.005*reaction(gate);
    gate.configure({10,force-.1});
    check(gate.advance(dt).retained && gate.lift()==0);
    auto moves=gate;
    moves.configure({10,force+.1});
    check(!moves.advance(dt).retained && moves.speed()>0);
    gate.configure({10,300});
    for(int k=0;k<100;k++) {
        gate.advance(dt);
        audit(gate,head);
    }
    check(gate.lift()==travel && !gate.speed());
    near(gate.ledger().externalJ,300*travel);
    double drag=gate.ledger().frictionJ,through=gate.ledger().grossKg;
    auto clear=gate;
    clear.configure({10});
    gate.configure({10,0,.03});
    double impulse=0;
    for(int k=0;k<144;k++) {
        auto q=gate.advance(dt);
        clear.advance(dt);
        if(q.impacts)impulse=q.stopImpulse;
        audit(gate,head);audit(clear,head);
    }
    check(clear.lift()==0 && clear.rate()==0 && gate.lift()==.03 && gate.rate()>0 && impulse>0);
    near(gate.advance(dt).stopImpulse,10*g*dt);
    check(gate.ledger().grossKg>clear.ledger().grossKg);
    std::cout<<"\n lift N "<<force<<" drag J "<<drag<<" raised kg "<<through<<" impact Ns "<<impulse
             <<" blocked leak kg/s "<<gate.rate();
    return {force,drag,through,impulse};
}
double gears(double head,unsigned ratio) {
    Winch train{18,18*ratio,.1,.012,.048};
    WinchGate a(Sluice(stores(head),{10}),train);
    double arm=.1/ratio;
    double threshold=(10*g+.005*reaction(a.body()))*arm;
    near(a.liftThreshold(),threshold);
    constexpr double torque=20;
    double J=.012+.048/(ratio*ratio)+30*arm*arm;
    double alpha=(torque-(10*g+.004*reaction(a.body()))*arm)/J;
    a.setDrive(torque);
    a.advance(dt);
    near(a.speed(),alpha*dt);
    near(a.angle(),alpha*dt*dt*.5);
    for(int i=1;i<24;i++)a.advance(dt);
    check(a.speed()>0);
    near(a.ledger().suppliedJ,torque*a.angle());
    auto braked=WinchGate::restore(a.checkpoint());
    a.setDrive(0);braked.setDrive(0,50);
    bool reverse=false;
    for(int i=0;i<240;i++) {
        for(auto w:{&a,&braked}) {
            w->advance(dt);
            audit(w->body(),head);
            near(w->angle(),w->body().lift()/arm);
            near(w->kinetic(),.5*(.012+.048/(ratio*ratio))*w->speed()*w->speed());
            near(w->residual(),0);
        }
        reverse|=a.speed()<0;
    }
    check(reverse && a.body().resting() && a.body().rate()==0);
    check(!braked.speed() && braked.body().rate()>0 && braked.ledger().brakeJ>0);
    std::cout<<"\n ratio "<<ratio<<" threshold Nm "<<threshold<<" held m "<<braked.body().lift()
             <<" flowing kg/s "<<braked.body().rate();
    return threshold;
}

Sluice open(double h) {return Sluice(stores(h),{20},travel);}
void wheelAudit(const Waterwheel &w,double head) {
    audit(w.gate(),head);
    near(w.residual(),0,1.e-6);
    check(w.flowLoss()>=-1.e-7);
    auto a=w.tank(0),b=w.tank(1),p=w.transit().water;
    near(a.kg+b.kg+p.kg,(head+2*low)*1500);
    near(a.joules+b.joules+p.joules,4180*1500*((head+low)*25+low*12),1.e-4);
    if(!w.linked() && !w.governed()) {
        // The common loss counter also contains the separate gate train.
        auto &gear=w.train().ledger();
        double spinLoss=w.mechanicalLoss()-gear.impactJ-gear.brakeJ;
        near(w.shaftWork(),.8*w.speed()*w.speed()+w.delivery()+spinLoss,1.e-6);
    }
}
void reverse(double head) {
    Waterwheel forward(open(head));
    forward.resist(9,0);
    auto mirror=forward,stall=forward;
    mirror.swap();stall.resist(200,0);
    double start=0,work=0;
    for(int k=1;k<=600;k++) {
        if(k==181){forward.swap();mirror.swap();}
        auto angle=forward.angle(),speed=forward.speed();
        auto a=forward.advance(dt),b=mirror.advance(dt),fixed=stall.advance(dt);
        if(k==1) {
            start=a.torque;
            check(start>9 && forward.speed()>0);
        }
        if(k==181)check(a.shaftJ<0 && forward.returned()>0);
        check(a.kg==-b.kg && a.shaftJ==b.shaftJ && forward.speed()==-mirror.speed());
        double arc=forward.angle()-angle;
        check(a.intervals==1);
        near(a.shaftJ,a.torque*arc);
        double distance=std::abs(arc);
        if(speed>0 && forward.speed()<0) {
            // Integrate I*w/(opposing torque + viscous drag) from
            // zero to the old speed for the arc up to the reversal.
            double torque=9+.12-a.torque;
            double up=1.6/.08*(speed-torque/.08*std::log1p(.08*speed/torque));
            distance=2*up-arc;
        }
        work+=9*distance;
        near(forward.delivery(),work,1.e-7);
        // Fully drowned rectangular aperture. The square root of
        // differential head falls linearly in time at fixed opening.
        double root=std::sqrt(head)-.62*width*travel*std::sqrt(2*g)*k*dt/area;
        double kg=.5*1500*(head-root*root);
        near(forward.gate().ledger().grossKg,kg);
        near(a.headJ,fixed.headJ);
        near(fixed.torque,.68*.38*fixed.kg/dt*std::sqrt(2*fixed.headJ/fixed.kg));
        check(!stall.speed() && !stall.delivery() && a.shaftJ<=.34*a.headJ+1.e-8);
        for(auto w:{&forward,&mirror,&stall})wheelAudit(*w,head);
    }
    check(forward.speed()<0 && forward.delivery()>0);
    std::cout<<"\n start Nm "<<start<<" useful J "<<forward.delivery()<<" hydraulic J "
             <<forward.gate().ledger().headLossJ<<" returned J "<<forward.returned();
}
void linkage(double head) {
    Waterwheel coupled(open(head),{},true,Winch{20,20}),loose(open(head),{},false,Winch{20,20});
    bool moving=false;
    double peak=0;
    int stop=0;
    for(int k=0;k<480;k++) {
        coupled.advance(dt);loose.advance(dt);
        for(auto w:{&coupled,&loose})wheelAudit(*w,head);
        near(coupled.angle(),-10*coupled.gate().lift());
        near(coupled.kinetic(),.5*(1.6+.012+.048)*std::pow(coupled.speed(),2));
        moving|=coupled.gate().lift()<travel && coupled.gate().rate()>0;
        if(!stop && !coupled.gate().lift())stop=k+1;
        peak=std::max(peak,coupled.kinetic());
    }
    check(moving && peak>0 && stop && !coupled.gate().lift() && loose.gate().lift()==travel);
    check(coupled.gate().ledger().grossKg<loose.gate().ledger().grossKg && loose.kinetic()>coupled.kinetic());
    std::cout<<"\n linked vs free kg "<<coupled.gate().ledger().grossKg<<"/"<<loose.gate().ledger().grossKg
             <<" kinetic J "<<coupled.kinetic()<<"/"<<loose.kinetic()<<" linked peak "<<peak<<" stop "<<stop;
}
void clutch(double head) {
    Waterwheel rig(open(head),{},true,Winch{20,20});
    rig.resist(0,2);
    auto roundTrip=[](const Waterwheel &w) {
        auto bytes=w.checkpoint();
        auto copy=Waterwheel::restore(bytes);
        check(copy.checkpoint()==bytes);
        return copy;
    };
    auto refused=[](Waterwheel &w) {
        auto bytes=w.checkpoint();
        reject([&]{w.link(true);});
        check(w.checkpoint()==bytes);
    };
    // Two 20 kg masses, each travelling 0.1 m per input radian.
    // Equal weights cancel gravitational work throughout this stroke.
    constexpr double arm=.1,rotor=1.6,gear=.012+.048,train=gear+40*arm*arm;
    double jet=0,useful=0,output=0;
    auto auditDrive=[&] {
        auto &s=rig.gate();
        audit(s,head);
        double v=s.speed(),om=rig.speed();
        double spin=.5*(rotor*om*om+gear*(v/arm)*(v/arm));
        near(spin,rig.rotationalEnergy());
        near(jet,rig.shaftWork());
        near(output,rig.delivery());
        near(jet,spin+20*v*v+s.ledger().frictionJ+s.ledger().stopJ+useful+rig.mechanicalLoss(),1.e-6);
        near(s.ledger().headLossJ,jet+rig.flowLoss(),1.e-6);
        check(rig.flowLoss()>=0 && rig.residual()<1.e-6);
    };
    auto step=[&] {
        auto angle=rig.angle(),rack=rig.train().ledger().rackJ;
        auto q=rig.advance(dt);
        check(q.intervals==1 || (!q.intervals && rig.resting()));
        double arc=rig.angle()-angle;
        near(q.shaftJ,q.torque*arc);
        jet+=q.torque*arc;
        double work=rig.resistance()*std::abs(arc);
        useful+=work;
        double delivered=rig.linked()?rig.train().ledger().rackJ-rack:work;
        output+=delivered;
        near(q.loadJ,delivered);
        auditDrive();
    };
    for(int k=0;k<6;k++)step();
    auto held=roundTrip(rig); // always linked
    double speed=rig.speed(),angle=rig.angle(),energy=rig.rotationalEnergy(),lift=rig.gate().lift();
    check(speed>0 && rig.gate().rate()>0 && rig.train().inputTorque()<0 && rig.delivery()>0);
    rig.link(false);
    check(!rig.linked() && rig.speed()==speed && rig.angle()==angle && rig.gate().lift()==lift);
    check(!rig.train().inputTorque() && !rig.train().brakeTorque() && !rig.clutchHeat());
    near(rig.train().speed(),-speed);
    near(rig.rotationalEnergy(),energy);
    near(rig.kinetic(),.5*rotor*speed*speed);
    auditDrive();
    rig.resist(9,2);
    auto replay=roundTrip(rig);
    for(int k=0;k<180;k++) {
        step();
        held.advance(dt);
        replay.advance(dt);
        check(replay.checkpoint()==rig.checkpoint());
    }
    check(!held.gate().rate() && !held.speed() && !held.gate().lift());
    check(rig.gate().rate()>0 && rig.speed()>speed && rig.gate().lift()<lift && useful>0);
    refused(rig); // remove external shaft load before locking
    rig.resist(0,2);
    rig.configure({20,1});refused(rig);rig.configure({20});
    auto loose=rig; // remain detached after the decision point
    double old=rig.gate().speed(),rot=rig.speed(),prior=rig.mechanicalLoss();
    double gap=rig.gate().lift();
    check(!old);
    double momentum=rotor*rot-train*old/arm;
    double locked=momentum/(rotor+train);
    double lost=.5*(rotor*rot*rot+train*(old/arm)*(old/arm)-(rotor+train)*locked*locked);
    rig.link(true);
    check(rig.linked() && rig.train().brakeTorque()==2 && lost>0);
    near(rig.angle(),loose.angle());
    near(rig.speed(),locked);
    near(rig.gate().speed(),-arm*locked);
    near(rig.clutchHeat(),lost);
    near(rig.mechanicalLoss()-prior,lost);
    near(rig.supplied(),loose.supplied());near(rig.returned(),loose.returned());
    output+=20*((arm*locked)*(arm*locked)-old*old);
    auditDrive();
    replay=roundTrip(rig);
    // Reject a claimed heat larger than the train's impact account even
    // when the WWH4 envelope has a valid checksum.
    auto bad=rig.checkpoint();
    records::Writer heat,checksum;
    heat.real(rig.train().ledger().impactJ+1);
    std::copy(heat.data.begin(),heat.data.end(),bad.begin()+8+14*8);
    checksum.put(records::checksum(records::View(bad).first(bad.size()-4)));
    std::copy(checksum.data.begin(),checksum.data.end(),bad.end()-4);
    reject([&]{Waterwheel::restore(bad);});
    int shut=0;
    for(int k=1;k<=240;k++) {
        step();
        replay.advance(dt);
        loose.advance(dt);
        held.advance(dt);
        check(replay.checkpoint()==rig.checkpoint());
        if(!shut && !rig.gate().lift())shut=k;
    }
    check(shut && !rig.gate().rate() && !rig.rotationalEnergy() && loose.gate().rate()>0 &&
          loose.gate().lift()==gap);
    check(held.gate().seconds()==rig.gate().seconds() && loose.gate().seconds()==rig.gate().seconds());
    check(held.gate().ledger().grossKg<rig.gate().ledger().grossKg &&
          rig.gate().ledger().grossKg<loose.gate().ledger().grossKg);
    std::cout<<"\n release rad/s "<<speed<<" rotor J "<<.5*rotor*speed*speed
             <<" relock lift "<<gap<<" rad/s "<<rot<<" to "<<locked
             <<" heat J "<<lost<<" useful J "<<useful<<" shut in ticks "<<shut
             <<" kg "<<held.gate().ledger().grossKg<<"/"<<rig.gate().ledger().grossKg<<"/"<<loose.gate().ledger().grossKg
             <<" retained J "<<loose.rotationalEnergy();
    // No implicit stop impulse on engagement. Nor may a live governor
    // acquire a second mechanical link.
    Waterwheel stop(Sluice(stores(head),{20,0,.05},.05));
    stop.advance(dt);
    check(stop.speed()>0);
    refused(stop);
    Waterwheel governed(open(head),{},false,{},{},{8});
    refused(governed);
    // A short race is already delivering at release. No queued packet
    // moves during either clutch action or checkpoint restoration.
    Waterwheel race(open(head),{},true,Winch{20,20},{4});
    for(int k=0;k<10;k++)race.advance(dt);
    check(race.speed()>0 && race.transit().water.kg>0);
    auto copy=roundTrip(race);
    for(bool link:{false,true,false,true}) {
        auto mass=race.transit().water.kg;
        auto before=race.speed(),trainSpeed=-race.train().speed(),angleBefore=race.angle();
        check(trainSpeed>0);
        race.link(link);copy.link(link);
        check(mass==race.transit().water.kg);
        near(race.angle(),angleBefore);
        near(race.speed(),link?(rotor*before+train*trainSpeed)/(train+rotor):before);
        copy=roundTrip(copy);
        for(int k=0;k<3;k++) {
            race.advance(dt);copy.advance(dt);
            check(race.checkpoint()==copy.checkpoint());
        }
    }
}
void channel(double head) {
    constexpr unsigned lag=120;
    Waterwheel line(open(head),{},false,{},{lag}),direct(open(head));
    for(auto w:{&line,&direct})w->resist(9,0);
    auto uninterrupted=line;
    struct Arrival {double kg,joules,speed,shaft;};
    std::array<Arrival,600> due{};
    unsigned lastIn=0,lastOut=0,closed=0;
    double sent=0,received=0,tail=0;
    for(unsigned k=1;k<=460;k++) {
        if(k==181)for(auto w:{&direct,&line,&uninterrupted})w->configure({20,-300});
        auto d=direct.advance(dt),q=line.advance(dt);
        uninterrupted.advance(dt);
        check(d.kg==q.kg);
        if(q.kg)lastIn=k;
        if(q.arrivedKg)lastOut=k;
        // The immediate wheel sees the same departure history. Its
        // response should recur exactly one transit time later.
        due[k+lag]={d.kg,d.headJ,direct.speed(),d.shaftJ};
        auto expected=due[k];
        near(q.arrivedKg,expected.kg);near(q.headJ,expected.joules);
        near(line.speed(),expected.speed);near(q.shaftJ,expected.shaft);
        if(k<=lag)check(!q.arrivedKg && !q.shaftJ && !line.speed());
        sent+=q.kg;received+=q.arrivedKg;
        near(line.tank(0).kg,1500*(head+low)-sent);
        near(line.tank(1).kg,1500*low+received);
        near(line.transit().water.kg,sent-received);
        near(line.transit().water.joules,25*4180*(sent-received),1.e-5);
        for(unsigned i=0;i<lag;i++) {
            auto &slot=line.packet(i);
            near(slot.water.kg,due[k+1+i].kg);
            near(slot.headJ,due[k+1+i].joules);
        }
        if(!line.gate().lift() && !q.kg) {
            if(!closed)closed=k;
            tail+=q.shaftJ;
        }
        if(k==265) {
            check(closed && line.transit().water.kg>0);
            auto saved=line.checkpoint();
            reject([&]{line.swap();});
            reject([&]{line.advance(.001);});
            check(saved==line.checkpoint());
            line=Waterwheel::restore(saved);
        }
        if(k>=265)check(line.checkpoint()==uninterrupted.checkpoint());
        wheelAudit(line,head);
    }
    near(sent,received);
    check(!line.transit().water.kg && !line.channelBytes() && tail>0 && lastOut==lastIn+lag);
    std::cout<<"\n shut tick "<<closed<<" final arrival "<<lastOut<<" kg "<<received<<" tail J "<<tail;
}

double governorEnergy(const Waterwheel &w) {
    auto &s=w.gate();
    double y=s.lift(),x=travel-y;
    double columns=(std::pow(w.tank(0).kg,2)+std::pow(w.tank(1).kg,2))*g/3000;
    double carriage=g*(20*y+22*x)+.5*(42+6+8)*s.speed()*s.speed();
    double rotor=.5*(1.6+8*std::pow(.105+x,2))*w.speed()*w.speed();
    near(w.kinetic(),rotor);
    near(w.springEnergy(),.5*1200*x*x);
    return columns+carriage+rotor+600*x*x;
}
void governor(double head) {
    Waterwheel free(Sluice(stores(head),{22},travel),{},false,Winch{20,20},{},Flyweights{8,1,.105,1200});
    double initial=governorEnergy(free);
    free.resist(9,0);
    for(int i=0;i<24;i++)free.advance(dt);
    double loaded=free.speed();
    check(loaded>0 && free.delivery()>0 && free.gate().lift()==travel);
    free.resist(0,0);
    auto pinned=free;
    pinned.obstruct(true);
    auto live=free,blocked=pinned;
    double peak=0,uncontrolled=0,rate=0,travelled=0,brake=0;
    for(int k=0;k<600;k++) {
        if(k==120)for(auto w:{&free,&pinned}) {
            auto saved=w->checkpoint();
            *w=Waterwheel::restore(saved);
            check(saved==w->checkpoint());
        }
        if(k==480) {
            pinned.obstruct(false);
            blocked.obstruct(false);
        }
        double prior=pinned.speed();
        for(auto w:{&free,&pinned,&live,&blocked})w->advance(dt);
        if(k>=120) {
            check(live.checkpoint()==free.checkpoint());
            check(blocked.checkpoint()==pinned.checkpoint());
        }
        for(auto w:{&free,&pinned}) {
            auto &s=w->gate().ledger();
            wheelAudit(*w,head);
            near(governorEnergy(*w)+w->flowLoss()+s.frictionJ+s.stopJ+w->delivery()+w->mechanicalLoss(),
                 initial,1.e-6);
        }
        if(k<480) {
            check(pinned.obstructed() && pinned.gate().lift()==travel && !pinned.governorWork());
            double force=8*.105*prior*prior;
            near(-10*pinned.train().inputTorque(),force,1.e-6);
            if(k>=120)brake=std::max(brake,force);
            peak=std::max(peak,free.speed());
            uncontrolled=std::max(uncontrolled,pinned.speed());
            rate=std::max(rate,-free.gate().speed());
            travelled=std::max(travelled,travel-free.gate().lift());
        }
    }
    std::cout<<"\n loaded "<<loaded<<" peaks "<<peak<<"/"<<uncontrolled<<" closure m/s "<<rate
             <<" stroke "<<travelled<<" pinned radial N "<<brake<<" released lift "<<pinned.gate().lift();
    check(uncontrolled>peak && peak>loaded && travelled>0 && rate>0 && brake>0);
    check(!pinned.obstructed() && pinned.gate().lift()<travel && pinned.speed()<uncontrolled);
}
void run(const char *label,const save::Bytes &bytes) {
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    check(t.uplands && t.uplands->crown && t.world().regionSeed()==3701 && t.checkpoint(w)==bytes);
    std::cout<<label;
    auto h=survey(t);
    auto high=raise(h.high),part=raise(h.part);
    check(high.force>part.force && high.drag>part.drag && high.through>part.through &&
          high.impulse<part.impulse);
    double direct=gears(h.high,1),reduced=gears(h.high,3);
    near(direct,3*reduced);
    reverse(h.high);
    linkage(h.high);
    clutch(h.high);
    channel(h.high);
    governor(h.high);
    check(t.checkpoint(w)==bytes);
    std::cout<<" passed\n";
}
}
int main(int argc,char **argv) {
    std::cout<<std::unitbuf<<std::setprecision(9);
    check(argc==1 || argc==3);
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(w,6);
    run("generated",t.checkpoint(w));
    if(argc==3) {
        run("grid",save::read(argv[1]));
        run("mesh",save::read(argv[2]));
    }
}
