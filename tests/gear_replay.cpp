#include "terrain.hpp"
#include "gear_train.hpp"
#include "cylinder_contact.hpp"
#include <iomanip>
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing;
using namespace spatial::mechanics;
constexpr double pi=std::numbers::pi,dt=1./60,spacing=.5625;
constexpr PairInputs load{{6},{0,0,2}};
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("gear replay "+std::to_string(loc.line()));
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
std::shared_ptr<const Obstacles> fixture(Style style,std::initializer_list<Box> parts) {
    Scene s;
    for(auto b:parts) {
        if(style==Style::grid)gridBox(s,b,1,0x848688);
        else meshBox(s,b,1,0x848688);
    }
    return std::make_shared<const Obstacles>(s);
}
Domains bench(const Terrain &t,Style style) {
    auto &u=*t.uplands;
    auto &c=*u.crown;
    auto p=c.point(c.pass);
    p.y=u.top(p.x,p.z);
    double highest=p.y;
    for(int i=-4;i<=4;i++)for(int j=-2;j<=2;j++)
        highest=std::max(highest,u.top(p.x+i*.25,p.z+j*.25));
    double deck=std::ceil(highest*16)/16;
    auto plate=fixture(style,{{{-1,-.0625,-.5},{1,0,.5}}});
    auto stands=fixture(style,{{{-.0625,-.75,-.4375},{.0625,.0625,-.34375}},
                               {{-.0625,-.75,.34375},{.0625,.0625,.4375}}});
    std::vector<Domain> mounts{{9,0,{{p.x,deck+.0625,p.z}},plate}};
    for(unsigned i=1;i<=3;i++)mounts.push_back({i,9,{{(i-2.)*spacing,.75,0}},stands});
    Domains site(1,mounts);
    for(unsigned i=1;i<=3;i++) {
        auto &pose=site.world(i);
        for(double z:{-.39,.39}) {
            auto eye=pose.point({0,.25,z});
            auto q=site.obstacles().first(eye,{0,-1,0},3);
            check(q.complete && q.closestKnown && q.closestKnown->domain==i);
            near(q.closestKnown->metres,.1875);
            auto d=u.first(eye,{0,-1,0},10);
            check(d && *d>=1);
            near(eye.y-*d,u.top(eye.x,eye.z));
            check(Geology::solid(t.materialAt(eye-Vec{0,*d+.01,0})));
        }
    }
    std::cout<<" pass "<<p.y<<" shaft elevation "<<site.world(1).origin.y;
    return site;
}
Gear profile(const Domains &site,unsigned i) {
    Mount m{i,site.world(i),1,1,1,.025,7870,{{{2,-.39,.07},{3,.39,.07}}}};
    return {m,4,1,i==2?27u:18u,.025,0,.04,7870};
}
void flywheel(const Mount &m) {
    Assembly wheel(m,{{4,1,0,.08,.28,7870}});
    double inertia=pi*7870*.5*(.92*std::pow(.025,4)+.08*std::pow(.28,4));
    near(wheel.properties().inertia,inertia);
    wheel.set(0,{12,0,0,.3});
    double v=11.7/inertia*2,arc=v;
    wheel.set(2,{0,0,0,.3});
    near(wheel.accepted().omega,v);
    near(wheel.accepted().supplied,12*arc);
    auto prior=wheel.checkpoint();
    reject([&]{wheel.refit(2.5,{});});
    check(prior==wheel.checkpoint());
    auto copy=Assembly::restore(prior);
    for(auto p:{&wheel,&copy})p->set(3,{0,18,0,.3});
    double coast=v-.3/inertia;
    arc+=.5*(v+coast);
    near(wheel.accepted().omega,coast);
    near(wheel.accepted().radians,arc);
    double stop=3+coast*inertia/18.3,runout=.5*coast*(stop-3);
    auto end=wheel.sample(stop+.1);
    check(!end.omega && copy.sample(stop+.1)==end);
    near(end.radians,arc+runout);
    near(end.brakeHeat,18*runout);
    near(end.bearingHeat,.3*end.radians);
    near(end.supplied,end.brakeHeat+end.bearingHeat);
    std::cout<<"\n shaft input J "<<end.supplied<<" coast rad/s "<<coast<<" brake J "<<end.brakeHeat;
}
void ideal(GearPair p) {
    double a=p.shapeA().rotor.inertia,b=p.shapeB().rotor.inertia;
    double k=18./27,I=a+k*k*b;
    check(p.connect(0,false));
    // Rotate A one pitch in half a second. B has a 2 N m load and
    // remains at rest. A half-time attempt is deliberately out of phase.
    double speed=8*pi/18;
    p.set(0,{{a*speed*2},{0,0,2}});
    auto old=p.checkpoint();
    check(!p.connect(.25,true) && old==p.checkpoint());
    check(p.connect(.5,true));
    auto state=p.accepted();
    double w=a*speed/I;
    near(state.a.omega,w);near(state.speedB,-k*w);
    near(state.engagementHeat,.5*(a*speed*speed-I*w*w));
    check(state.engagementHeat>0);
    p.set(.5,load);
    p.set(1.5,{{-12},{0,0,2}});
    near(p.accepted().a.omega,w+(6-2*k)/I);
    auto replay=GearPair::restore(p.checkpoint());
    for(int i=0;i<=120;i++) {
        auto t=1.5+i*dt;
        auto q=p.sample(t);
        check(q==replay.sample(t));
        near(q.speedB,-k*q.a.omega);
        near(q.angleB,pi-pi/27-k*(q.a.radians-2*pi/18));
        near(p.phaseError(q),0);
        auto r=p.read(q);
        near(r.residual,0);near(r.torqueA*q.a.omega+r.powerB,0);
    }
    check(p.sample(3.5).speedB>0 && p.sample(3.5).a.returned>0);
    std::cout<<" capture J "<<state.engagementHeat;
}
void balance(const ToothContact &s) {
    near(s.accepted().residual(s.shapeA().rotor.inertia,s.shapeB().rotor.inertia),0,1.e-7);
}
void interrupt(const Domains &site,Style style,const GearPair &pair) {
    ToothContact intact(pair),cut(pair,{0,1u<<17}),full=cut;
    check(cut.shapeA().rotor.inertia<intact.shapeA().rotor.inertia);
    bool first=false,gap=false,recovered=false;
    unsigned absent=0;
    auto tick=[&](PairInputs u) {
        cut.advance(u,dt);full.advance(u,dt,false);
        check(cut.checkpoint()==full.checkpoint());
        balance(cut);
        if(cut.last().impulses)check(cut.last().toothA!=17);
    };
    for(int i=0;i<80;i++) {
        intact.advance(load,dt);
        tick(load);
        if(first && intact.last().toothA==17 && intact.last().normalImpulse>0 && !cut.last().impulses) {
            gap=true;++absent;
        }
        if(cut.last().impulses) {
            first=true;
            recovered|=gap;
        }
    }
    check(gap && recovered);
    // The shaft carries a separate 250 mm brake drum behind the gear.
    // Contact with an inserted shoe supplies passive torque capacity.
    Domain shoe{8,2,{},fixture(style,{{{-.0625,.25,-.25},{.0625,.3125,-.1875}}})};
    auto blocked=site.updated(site.revision(),{&shoe,1});
    auto clear=blocked->updated(blocked->revision(),{},std::array<DomainId,1>{8});
    auto effort=[&](const Domains &s) {
        auto p=site.world(2);
        auto q=s.obstacles().first(p.point({0,0,-.21875}),p.y,.33);
        check(q.complete);
        auto u=load;
        if(q.closestKnown) {
            check(q.closestKnown->domain==8);
            near(q.closestKnown->metres,.25);
            u.b.brake=.5*400*q.closestKnown->metres;
        }
        return u;
    };
    check(effort(site)==load && effort(*clear)==load && effort(*blocked).b.brake==50);
    for(int k=0;k<90;k++)tick(effort(*blocked));
    auto jam=cut.accepted().motion;
    near(jam.a.omega,0);near(jam.speedB,0);
    check(jam.a.brakeHeat>0 && cut.last().normalImpulse>0);
    for(int k=0;k<45;k++)tick(effort(*clear));
    check(cut.accepted().motion.speedB<0 && cut.accepted().motion.a.useful>jam.a.useful);
    std::cout<<"\n absent ticks "<<absent<<" brake J "<<jam.a.brakeHeat;
}
double flankDistance(const GearShape &g,int tooth,Vec p,double theta) {
    // Measure the witness against every segment of the rotated tooth,
    // independently of the contact solver's separating face.
    check(tooth>=0 && 16u*(unsigned(tooth)+1)<=g.outline.size());
    auto local=Rigid::rotation({0,0,1},theta).localPoint(p);
    double d=1;
    auto start=g.outline.begin()+16*tooth;
    for(int i=0;i<16;++i) {
        Vec v=start[i],e=start[(i+1)%16]-v;
        auto t=std::clamp(dot(local-v,e)/dot(e,e),0.,1.);
        d=std::min(d,length(local-v-e*t));
    }
    return d;
}
void obstruction(TrainRig r) {
    // A single spur on the third mount is an axially removable stop.
    // Its brake remains applied even in the withdrawn control.
    constexpr unsigned stop=13,removed=17;
    constexpr TrainInputs u{6,0,100};
    check(r.gears[2].teeth==18);
    r.cut[2]=(1u<<18)-1;
    GearTrain blank(r);
    r.cut[2]&=~(1u<<stop);
    GearTrain cut(r);
    for(auto rig:{&blank,&cut}) {
        check(rig->insert(false));
        for(int i=0;i<6;++i)rig->advance(u,dt);
    }
    auto spinning=cut.checkpoint();
    check(!cut.removeDriverTooth(removed) && cut.checkpoint()==spinning);
    auto warm=cut.accepted();
    cut.stop();
    blank.stop();
    check(blank.removeDriverTooth(removed));
    near(cut.accepted().brakeHeat-warm.brakeHeat,warm.kinetic(cut.inertias()));
    auto intact=cut;
    auto rest=cut.accepted();
    check(cut.removeDriverTooth(removed));
    check(cut.accepted().angle==rest.angle && cut.accepted().time==rest.time);
    auto &a=r.gears[0];
    auto mass=intact.profile(0).rotor.kg-cut.profile(0).rotor.kg;
    auto inertia=intact.inertias().x-cut.inertias().x;
    check(mass>0 && inertia>mass*a.root()*a.root() && inertia<mass*a.tip()*a.tip());
    for(int k=0;k<16;++k)near(length(cut.profile(0).outline[16*removed+k]),a.root());
    auto edited=cut.checkpoint();
    check(!cut.removeDriverTooth(removed) && !cut.removeDriverTooth(a.teeth) && edited==cut.checkpoint());
    reject([&]{GearTrain::restore(r,edited);});
    auto replay=GearTrain::restore(cut.recipe(),edited);
    auto advance=[&]{
        auto before=cut.accepted();
        cut.advance(u,dt);replay.advance(u,dt,true);
        check(cut.checkpoint()==replay.checkpoint());
        auto after=cut.accepted();
        near(after.residual(cut.inertias()),0);
        near(after.supplied-before.supplied-after.returned+before.returned,u.drive*(after.angle.x-before.angle.x));
        near(after.brakeHeat-before.brakeHeat,u.brake*std::abs(after.angle.z-before.angle.z));
        near(cut.inertias().y*(after.speed.y-before.speed.y),cut.last().middleA+cut.last().middleC);
        check(cut.last().mesh[0].toothA!=int(removed));
    };
    unsigned skipped=0;
    bool resumed=false;
    for(int i=0;i<60;++i) {
        intact.advance(u,dt);
        blank.advance(u,dt);
        auto prior=cut.accepted().speed.y;
        advance();
        auto hit=intact.last().mesh[0];
        if(hit.toothA==int(removed) && hit.normalImpulse>0 && !cut.last().mesh[0].impulses) {
            ++skipped;
            near(cut.last().middleA,0);
            near(cut.accepted().speed.y,prior);
        }
        if(skipped && cut.last().middleA<0)resumed=true;
    }
    std::cout<<"\n edit lost kg "<<mass<<" inertia "<<inertia<<" missed "<<skipped<<" resumed "<<resumed;
    check(skipped && resumed);
    auto run=cut.accepted();
    auto moving=cut.checkpoint();
    check(!cut.insert(true) && moving==cut.checkpoint());
    cut.stop();replay.stop();blank.stop();
    check(blank.insert(true));
    auto open=cut;
    auto stopped=cut.accepted();
    near(stopped.brakeHeat-run.brakeHeat,run.kinetic(cut.inertias()));
    check(cut.insert(true) && replay.insert(true));
    auto seat=cut.accepted();
    near(seat.angle.x,stopped.angle.x);near(seat.angle.y,stopped.angle.y);
    check(std::abs(seat.angle.z-stopped.angle.z)<=pi/r.gears[2].teeth);
    near(seat.supplied,stopped.supplied);near(seat.brakeHeat,stopped.brakeHeat);
    for(int k=0;k<60;++k) {
        open.advance(u,dt);
        blank.advance(u,dt);
        check(!blank.last().middleC && !blank.last().mesh[1].impulses);
        advance();
    }
    auto jam=cut.accepted();
    auto q=cut.last();
    std::cout<<" tooth "<<q.mesh[1].toothB<<" reaction "<<q.mesh[1].impulseB/dt
             <<" index "<<seat.angle.z-stopped.angle.z<<" brake J "<<jam.brakeHeat-seat.brakeHeat
             <<" input J "<<jam.supplied-seat.supplied<<" normal J "<<jam.normalLoss-seat.normalLoss
             <<" step J "<<jam.stepLoss-seat.stepLoss<<" withdrawn,blank rad/s "<<open.accepted().speed.y
             <<" "<<blank.accepted().speed.y;
    check(jam.speed==Vec{} && open.accepted().speed.y<0 && !open.last().middleC);
    check(blank.accepted().speed.y<0 && blank.accepted().angle.z==stopped.angle.z);
    check(q.coupled && q.mesh[1].toothB==int(stop) && q.mesh[1].normalImpulse>0);
    check(q.mesh[1].impulseB>0 && q.mesh[1].impulseB<=u.brake*dt);
    near(q.middleA+q.middleC,0);
    near(jam.brakeHeat-seat.brakeHeat,u.brake*std::abs(jam.angle.z-seat.angle.z));
    near(u.drive*(jam.angle.x-seat.angle.x),jam.brakeHeat-seat.brakeHeat+
         jam.normalLoss-seat.normalLoss+jam.stepLoss-seat.stepLoss);
    auto &hit=q.mesh[1];
    auto local=hit.point-Vec{spacing,0,0};
    auto d1=flankDistance(cut.profile(1),hit.toothA,hit.point,jam.angle.y);
    auto d2=flankDistance(cut.profile(2),hit.toothB,local,jam.angle.z);
    std::cout<<" distances "<<d1<<" "<<d2;
    check(d1<1.e-6 && d2<1.e-6);
    near(cross(local,hit.normal).z*hit.normalImpulse,hit.impulseB);
    auto blocked=cut;
    check(cut.insert(false) && replay.insert(false));
    for(int k=0;k<30;++k) {
        advance();blocked.advance(u,dt);
        check(!cut.last().middleC && !cut.last().mesh[1].tested);
        check(blocked.accepted().speed==Vec{});
    }
    near(blocked.accepted().supplied,jam.supplied);
    near(blocked.accepted().brakeHeat,jam.brakeHeat);
    check(cut.accepted().speed.y<0 && cut.accepted().supplied>jam.supplied);
    std::cout<<" released rad/s "<<cut.accepted().speed.y;
}
void retain(const GearPair &pair) {
    ToothContact fast(pair),full(pair);
    fast.setAdaptive(true);
    int held=0;
    for(int i=0;i<200;i++) {
        fast.advance(load,dt);full.advance(load,dt);
        held+=fast.last().retained;
        balance(fast);balance(full);
    }
    check(held>20 && fast.last().retained && !fast.last().tested);
    auto a=fast.accepted().motion,b=full.accepted().motion;
    near(a.a.useful,b.a.useful,.04*b.a.useful);
    near(a.a.supplied,b.a.supplied,.04*b.a.supplied);
    near(a.angleB,b.angleB,.04*std::abs(b.angleB));
    auto saved=fast.checkpoint();
    for(bool inserted:{true,false}) {
        auto trial=ToothContact::restore(pair,saved);
        auto untouched=trial,baseline=trial;
        untouched.advance(load,dt);
        check(untouched.last().retained);
        baseline.setAdaptive(false);
        auto changed=load;
        if(inserted)changed.b.load=4;
        else check(trial.insert(false) && baseline.insert(false));
        auto before=trial.accepted().motion;
        trial.advance(changed,dt);baseline.advance(changed,dt);
        auto p=trial.accepted().motion;
        check(!trial.last().retained && p==baseline.accepted().motion);
        if(inserted)check(trial.last().tested && trial.last().impulses);
        else check(!trial.last().impulses && !trial.last().workB);
        near(p.a.useful-before.a.useful,changed.b.load*std::abs(p.angleB-before.angleB));
        balance(trial);
    }
    std::cout<<" held "<<held<<" useful J "<<a.a.useful<<"/"<<b.a.useful;
}
void lock(const TrainRig &r) {
    GearTrain train(r);
    auto reversed=train;
    auto j=train.inertias();
    int both=0;
    double reflected=0;
    for(int i=0;i<240;i++) {
        auto old=train.accepted();
        TrainInputs u=i<60?TrainInputs{6,2,0}:TrainInputs{6,0,20};
        train.advance(u,dt);reversed.advance(u,dt,true);
        auto m=train.accepted();
        auto q=train.last();
        check(train.checkpoint()==reversed.checkpoint());
        near(j.y*(m.speed.y-old.speed.y),q.middleA+q.middleC);
        near(m.residual(j),0,1.e-7);
        if(i==59)check(m.speed.z>0 && m.useful>0);
        if(i>=210) {
            check(m.speed==Vec{} && q.middleA*q.middleC<0);
            auto &hit=q.mesh[0];
            check(!hit.simultaneous && hit.normalImpulse>0);
            double fromMesh=j.x*(m.speed.x-old.speed.x)/dt-u.drive;
            near(-cross(hit.point,hit.normal).z*hit.normalImpulse/dt,fromMesh);
            near(m.supplied,old.supplied);
            reflected+=q.mesh[1].impulseB;
            both+=q.coupled;
        }
    }
    auto held=train.accepted();
    check(held.brakeHeat>0 && both>0 && reflected>0);
    auto detached=GearTrain::restore(r,train.checkpoint());
    check(detached.insert(false));
    for(int k=0;k<20;k++) {
        detached.advance({6,0,20},dt);
        train.advance({6,0,0},dt);
    }
    check(detached.accepted().speed.x>0 && !detached.accepted().speed.z && !detached.last().middleC);
    check(train.accepted().speed.z>0);
    std::cout<<" train brake J "<<held.brakeHeat<<" output torque Nm "<<reflected/(30*dt);
}
void pegs(Vec base) {
    // Four 1 kg pegs per spindle. One opposing pair has equal moment
    // arms when the two axial bands overlap.
    constexpr double r=1./32,arm=.125,h=.001,gapX=1.e-6;
    constexpr double density=1/(pi*r*r*.125);
    Spindle a{},b{};
    a.origin=base;
    for(Vec p:{Vec{0,arm,0},Vec{arm,0,0},Vec{0,-arm,0},Vec{-arm,0,0}})
        a.parts.push_back({p,r,.125,density});
    b=a;
    b.origin=base+Vec{2*r+gapX,2*arm,.1875};
    CylinderRig rig({a,b});
    auto gap=rig;
    check(rig.reposition(std::array{base,b.origin-Vec{0,0,.125}}));
    auto saved=rig.checkpoint();
    check(!rig.reposition(std::array{base,b.origin-Vec{.125,0,.125}}));
    check(saved==rig.checkpoint());
    auto nudge=[](CylinderRig &s) {s.advance({{-1,0,0}},h);};
    nudge(gap);nudge(rig);
    auto q=rig.last();
    double I=4*(arm*arm+.5*r*r);
    check(q.pushes==1 && !q.endPushes && !gap.last().pushes);
    double impulse=.5*(h-I*gapX/(arm*h));
    near(q.reaction.x,impulse);near(q.reaction.z,impulse);
    near(rig.accepted().speed.z,impulse/I,1.e-7);
    near(gap.accepted().speed.x,-h/I);near(gap.accepted().speed.z,0);
    // Unload the touching pair before withdrawing the spindle. Both
    // branches receive exactly the same release pulse and next drive.
    rig.stop();
    rig.advance({{1,0,-.25}},h);
    check(!rig.last().pushes);
    auto held=rig;
    check(rig.reposition(std::array{base,b.origin}));
    double coast=rig.accepted().speed.z;
    bool pushing=false;
    for(int i=0;i<6;i++) {
        nudge(rig);nudge(held);
        near(rig.accepted().speed.z,coast);
        near(rig.accepted().residual(rig.inertias()),0);
        check(!rig.last().pushes && !rig.last().reaction.z);
        pushing|=held.last().reaction.z>0;
    }
    check(pushing);
    std::cout<<"\n parallel Nm "<<q.reaction.z/h<<" separated "<<rig.last().reaction.z/h;
}
void tips(Vec base) {
    constexpr double h=.0001,r=.025;
    constexpr double density=1/(pi*r*r*.1);
    // Bearing axes are +Z and -Y. Drive the second peg into
    // the first pin's flat end. From the same clear pose visit the rim.
    Spindle a{base,{{{0,.1,0},r,.1,density}}};
    auto centre=base+Vec{0,.1,0};
    Spindle b{centre+Vec{-.1,0,.14},{{{.1,0,0},r,.1,density}}};
    b.orientation={{},{1,0,0},{0,0,1},{0,-1,0}};
    CylinderRig home({a,b});
    Vec rim=Vec{1,.75,.75}*(1/std::sqrt(2.125));
    for(int k=0;k<3;k++) {
        auto probe=home;
        // At a 15 mm transverse offset, a 25 mm radius has 20 mm
        // remaining chord half-width. Both rims meet at this point.
        Vec normal=k==1?rim:Vec{0,0,1};
        Vec delta=k==1?Vec{.04,.065,.065}:Vec{0,0,.075};
        Vec target=centre+delta+normal*(k==2?.001:.000001)-Vec{.1,0,0};
        if(k==1)check(probe.reposition(std::array{base,target+normal*.05}));
        check(probe.reposition(std::array{base,target}));
        auto before=probe.accepted();
        probe.advance({{0,0,-1}},h);
        auto q=probe.last();
        auto p=probe.accepted();
        auto J=probe.inertias();
        near(p.residual(J),0);
        near(J.x*(p.speed.x-before.speed.x),q.reaction.x);
        near(J.z*(p.speed.z-before.speed.z),q.reaction.z-h);
        if(k==2) {
            check(!q.pushes && !q.touches && q.reaction==Vec{});
            near(p.speed.z,-h/J.z);
            continue;
        }
        check(q.pushes==1 && q.endPushes==1);
        near(length(q.normal-normal),0,.002);
        Vec point=centre+(k?Vec{.02,.015,.05}:Vec{0,0,.05});
        near(length(q.point-point),0,5.e-6);
        // Inelastic normal projection between equal moment inertias.
        double nz=normal.z,nx=normal.x;
        near(q.reaction.z/h,nz*nz/(nz*nz+nx*nx),.002);
        near(q.reaction.x/h,nz*nx/(nz*nz+nx*nx),.002);
        std::cout<<" tip Nm "<<q.reaction.z/h;
    }
}
void run(const char *label,Style style,const save::Bytes &bytes) {
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    check(t.uplands && t.uplands->crown && t.world().regionSeed()==3701 && t.checkpoint(w)==bytes);
    std::cout<<label;
    auto site=bench(t,style);
    auto a=profile(site,1),b=profile(site,2),c=profile(site,3);
    GearPair pair(a,b,.09);
    flywheel(a.mount);
    ideal(pair);
    interrupt(site,style,pair);
    obstruction({{a,b,c},{},.09});
    retain(pair);
    lock({{a,b,c},{},.09});
    pegs(a.mount.frame.origin);
    tips(a.mount.frame.origin);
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
    run("generated",Style::grid,t.checkpoint(w));
    if(argc==3) {
        run("grid",Style::grid,save::read(argv[1]));
        run("mesh",Style::mesh,save::read(argv[2]));
    }
}
