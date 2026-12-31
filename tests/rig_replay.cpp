#include "terrain.hpp"
#include "block_motion.hpp"
#include "traction.hpp"
#include "rigid_body.hpp"
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing;
using namespace spatial::mechanics;
constexpr double pi=std::numbers::pi;
constexpr Vec gravity{0,-10,0};
void check(bool ok,std::source_location l=std::source_location::current()){
    if(!ok)throw std::runtime_error("rig_replay.cpp "+std::to_string(l.line()));
}
void near(double got,double want,double tol=1.e-8,std::source_location l=std::source_location::current()){
    if(!(std::abs(got-want)<=tol))std::cerr<<"got "<<got<<" expected "<<want<<"\n";
    check(std::abs(got-want)<=tol,l);
}
struct Cell {int x,y,z;Rock rock;};
Cell top(const Geology &world,int x,int z){
    auto column=world.column(x,z);
    int y=column.top;
    while(Geology::solid(world.sample(column,y)))++y;
    while(y>-world.depth() && !Geology::solid(world.sample(column,y-1)))--y;
    return {x,y,z,world.sample(column,y-1)};
}
struct Stations {
    std::optional<Cell> cliff,lane,slab;
    explicit Stations(const Geology &world){
        for(int z=1230;z<1450 && (!cliff || !lane || !slab);++z){
            auto a=top(world,-340,z);
            for(int x=-339;x<-160;++x){
                auto b=top(world,x,z);
                if(!cliff && a.y==b.y+1 && top(world,x+1,z).y==b.y)cliff=b;
                if(!lane && a.y==b.y && a.rock!=b.rock){
                    auto c=top(world,x+1,z);
                    if(c.y==b.y && c.rock==b.rock)lane=b;
                }
                if(!slab && a.y==b.y){
                    bool level=true;
                    for(int i=0;i<4 && level;++i)for(int j=0;j<3;++j)
                        if(top(world,x+i,z+j).y!=b.y){level=false;break;}
                    if(level)slab=b;
                }
                a=b;
            }
        }
        for(auto &s:{cliff,lane,slab})if(s)std::cout<<"("<<s->x<<","<<s->y<<","<<s->z<<") "<<Geology::name(s->rock)<<"\n";
        check(cliff && lane && slab);
    }
};
// Certify the support from the active survey owner and the actual
// provider geometry before specializing to a track or fixed plane.
Cell contact(const Terrain &t,Style style,int x,int z) {
    auto c=top(t.world(),x,z);
    Vec eye{x+.5,c.y+1.5,z+.5};
    auto pick=t.target(Walker{eye,0,-pi/2},Terrain::Picking::provider);
    check(pick && pick->cell==Terrain::Cell{x,c.y-1,z} && pick->kind==c.rock);
    Scene scene;
    for(auto &part:t.world().fragments(x,c.y-1,z,1,5,1))
        (style==Style::grid?gridBox:meshBox)(scene,part.support,unsigned(scene.items.size()+1),0);
    Obstacles index(scene);
    for(double dx:{-.45,.45})for(double dz:{-.45,.45})
        near(index.distance(eye+Vec{dx,0,dz},{0,-1,0},4).value(),1.5);
    return c;
}
void crate(const Terrain &t,Style style,Cell site){
    auto above=contact(t,style,site.x-1,site.z);
    auto below=contact(t,style,site.x,site.z);
    check(above.y==below.y+1 && below.y==contact(t,style,site.x+1,site.z).y);
    const double x=site.x,z=site.z+.5,y=above.y;
    auto run=[&](bool guided,int hz){
        Block crate{{x-.625,y+.125,z},{.25,.25,.25},512,{}, {66,0,0}};
        Block payload{{x-.625,y+.375,z},{.25,.25,.25},256};
        Block rim{{x-.5,y-.5,z},{1,1,1},1000,{},{},true};
        Block bed{{x+1,below.y-.5,z},{2,1,1},1000,{},{},true};
        if(guided){rim.centre.x=x+.5;rim.size.x=3;}
        BlockRig rig(std::array{crate,payload,rim,bed},Track{10,.25,.25});
        double dt=1./hz,reaction=0;
        bool unsupported=false;
        for(int i=0;i<3*hz;++i){
            if(i==3*hz/5){
                auto b=rig.bodies()[0];
                near(b.centre.x-crate.centre.x,.585,1.e-8);
                near(b.velocity.x,1.95,1.e-8);
                b.force={};
                rig.replace(0,b);
            }
            rig.advance(dt);
            auto normal=rig.load(2).carried+rig.load(3).carried;
            if(i==hz/4){
                near(normal,120);near(rig.load(0).carried,40);
            }
            if(normal==0)unsupported=true;
            reaction+=normal*dt;
            if(i==hz)rig=BlockRig::restore(rig.checkpoint());
        }
        std::cout<<"guided "<<guided<<" stop "<<rig.bodies()[0].centre.x-crate.centre.x<<" cargo "
                 <<rig.bodies()[1].centre.x-crate.centre.x<<" support Ns "<<reaction<<" rest "<<rig.resting()<<"\n";
        check(unsupported!=guided && rig.resting());
        near(reaction,360,1.e-5);
        near(rig.load(guided?2:3).carried,120);
        near(rig.bodies()[0].centre.x-rig.bodies()[1].centre.x,.1485,.001);
        near(rig.bodies()[0].centre.y,guided?y+.125:below.y+.125);
        auto old=rig.checkpoint();
        auto bad=rig.bodies()[1];
        bad.centre=rig.bodies()[0].centre;
        try {rig.replace(1,bad);check(false);}catch(const std::invalid_argument &){}
        check(rig.checkpoint()==old && rig.resting());
        rig.restUntil(12);
        check(rig.advance().retained);
        return rig.bodies()[0].centre.x-crate.centre.x;
    };
    auto guide=run(true,1000),free=run(false,1000),fine=run(false,2000);
    // Ground and moving payload oppose the shove by 30 and 10 N.
    // After 0.6 s the speeds are 1.95 and 1.50 m/s. The two
    // blocks recapture at 1.65 m/s after another 0.06 s.
    double capture=.585+.06*(1.95+1.65)/2;
    double expected=capture+1.65*1.65/5;
    near(guide,expected,.001);
    double edge=std::sqrt(5*(expected-.75));
    double flight=std::sqrt(2.*(above.y-below.y)/10);
    double landing=edge-.25*10*flight;
    double drop=.75+edge*flight+landing*landing/5;
    near(free,drop,.002);near(fine,drop,.001);
    check(free>guide && std::abs(free-fine)<.001);
}
void disc(const Terrain &t,Style style,Cell site) {
    auto left=contact(t,style,site.x-1,site.z),right=contact(t,style,site.x,site.z);
    auto far=contact(t,style,site.x+1,site.z);
    check(left.y==right.y && right.y==far.y && left.rock!=right.rock && right.rock==far.rock);
    // Prescribe a stronger grip on the approach. The coefficients are
    // experiment inputs, never a claim about calibrated terrain friction.
    Disc d{.radius=.125,.width=.08,.density=1600,.x=site.x-.375,.y=.125,.vx=1,.omega=-8};
    double m=pi*.125*.125*.08*1600;
    auto policy=[&](Rock r){return r==left.rock?Traction{10,.4,.28,6*m}:Traction{10,.12,.1,6*m};};
    DiscRig rig(d,policy(left.rock));
    rig.advance(.25);
    near(rig.body().x,site.x);near(rig.body().vx,2.);near(rig.body().slip(),0.);
    auto ref=DiscRig::restore(rig.checkpoint());
    Rock next=t.materialAt({rig.body().x,site.y-.25,site.z+.5});
    check(next==right.rock);
    rig.configure(policy(next));
    auto a=rig.advance(.2),b=ref.advance(.2);
    check(a.slidingLoss>0 && !b.slidingLoss);
    near(a.friction,-m);near(a.support,m*10);
    near(rig.body().slip(),.6);near(ref.body().slip(),0.);
    for(auto p:{&rig,&ref}){
        auto law=p->settings();law.force=0;p->configure(law);
    }
    // Release the axle force. Tread speed closes at 3 mu g.
    double start=rig.body().x;
    rig.advance(.199);
    near(rig.body().slip(),.003);
    auto copy=DiscRig::restore(rig.checkpoint());
    for(auto p:{&rig,&copy}){
        p->advance(.0015);
        check(!p->body().slip());
        auto tail=p->advance(.1995);
        check(!tail.slidingLoss && !tail.friction);
    }
    ref.advance(.4);
    check(copy.checkpoint()==rig.checkpoint());
    near(rig.body().vx,2.8);near(ref.body().vx,2.8);
    near(rig.body().x-start,.2*2.9+.2*2.8);
    near(rig.body().x-ref.body().x,.04);
    check(rig.body().x+d.radius<site.x+2);
    std::cout<<"disc "<<Geology::name(left.rock)<<" -> "<<Geology::name(right.rock)
             <<" coast m "<<rig.body().x-start<<" reference "<<ref.body().x-site.x-.48<<"\n";
}
void launch(Vec anchor){
    Vec start=anchor+Vec{.75,1.5,1.5};
    Body3 part{77,2,Solid::box,{.25,.25,.25},512,{start}};
    part.impulse({8,16,0},{.125,0,0});
    auto fly=[&](int n){
        auto p=part;
        for(int i=0;i<n;++i){
            if(i==n/2)p=Body3::restore(p.checkpoint());
            p.fly(.25/n,gravity);
        }
        double time=.25,m=8,inertia=m*(.25*.25+.25*.25)/12;
        double angle=2*time/inertia;
        near(p.time,time);
        near(length(p.pose.origin-start-Vec{time,2*time-5*time*time,0}),0.);
        near(length(p.velocity-Vec{1,2-10*time,0}),0.);
        near(length(p.spinMomentum-Vec{0,0,2}),0.);
        near(p.kinetic()+m*10*(p.pose.origin.y-start.y),.5*m*5+2/inertia);
        Vec x{std::cos(angle),std::sin(angle),0},y{-x.y,x.x,0};
        return std::max({length(p.pose.x-x),length(p.pose.y-y),length(p.pose.z-Vec{0,0,1})});
    };
    auto coarse=fly(600),fine=fly(1200);
    std::cout<<"launch axis errors "<<coarse<<" "<<fine<<"\n";
    check(fine<1.3e-5 && coarse>3.9*fine && coarse<4.1*fine);
}
Body3 sphere(unsigned id,Vec p,Vec v={}){
    constexpr double r=.125;
    return {id,1,Solid::ball,{r,0,0},2/(4*pi*r*r*r/3),{p},v};
}
void bounce(Vec anchor) {
    auto test=[&](Vec base){
        auto b=sphere(81,base+Vec{.5,.325,1.5},{3,0,0});
        ContactLaw law{.4,.15,.1};
        auto first=b.onPlane(.25,gravity,{0,1,0},base.y,law);
        check(first.hits==1);
        // Flight time .2 s, incoming vertical speed 2 m/s.
        near(first.normalImpulse,5.6);
        near(first.tangentImpulse.x,-.56);
        near(b.velocity.x,2.72);near(b.velocity.y,.3);
        near(b.pose.origin.y-base.y,.125+.8*.05-5*.05*.05);
        near(b.omega().z,-5.6);
        auto last=b.onPlane(.75,gravity,{0,1,0},base.y,law);
        check(last.supported && b.pose.origin.x-base.x<3.875);
        near(b.velocity.x,3*5./7);near(b.velocity.y,0.);
        near(b.omega().z,-b.velocity.x/.125);
        double loss=first.lossJ+last.lossJ+last.captureJ;
        near(loss,13-1.4*b.velocity.x*b.velocity.x,1.e-7);
        return std::array{b.pose.origin.x-base.x,b.omega().z,loss};
    };
    auto measured=test(anchor),plane=test({});
    for(int i=0;i<3;++i)near(measured[i],plane[i],1.e-7);
    std::cout<<"sphere x "<<measured[0]<<" omega "<<measured[1]<<" loss J "<<measured[2]<<"\n";
}
void strikeRow(Vec anchor,bool touching){
    constexpr double first=1./128,tail=3./256;
    std::vector<Body3> initial;
    for(int i=0;i<4;++i){
        double x=i?1.25+(i-1)*(touching?.25:.5):.5;
        initial.push_back(sphere(100+i,anchor+Vec{x,1,1.5},{i?0.:64.,0,0}));
    }
    auto invalid=initial;
    invalid.back().time=.5;
    auto old=invalid;
    try {sweepBalls(invalid,first,gravity,{1});check(false);}
    catch(const std::invalid_argument &){}
    for(int i=0;i<4;++i)check(old[i].checkpoint()==invalid[i].checkpoint());
    auto before=initial;
    check(!sweepBalls(before,first-1./65536,gravity,{1}).hits);
    // Coupled, equal-mass compression gives a common 16 m/s.
    // With restitution 1/2 the first body leaves at -8 m/s.
    // The separated row has only the initial two-body collision here.
    auto soft=initial;
    auto lossy=sweepBalls(soft,first,gravity,{.5});
    check(lossy.hits==(touching?3u:1u));
    near(lossy.lossJ,touching?2304.:1536.,1.e-6);
    for(int i=0;i<4;++i)near(soft[i].velocity.x,touching?(i?24.:-8.):(i==0?16.:i==1?48.:0.));
    auto row=initial;
    auto result=sweepBalls(row,first,gravity,{1},PairSearch::hierarchy);
    check(result.hits==(touching?3u:1u));
    near(row.front().pose.origin.x-anchor.x,1.);
    for(int i=0;i<4;++i){
        near(row[i].time,first);
        near(row[i].velocity.x,touching?(i?32.:-32.):(i==1?64.:0.));
    }
    double impulse=2*(initial[0].velocity.x-row[0].velocity.x);
    near(impulse,touching?192.:128.);
    for(auto &b:row)b=Body3::restore(b.checkpoint());
    auto follow=sweepBalls(row,tail,gravity,{1},PairSearch::adaptive);
    auto raw=initial;
    auto whole=sweepBalls(raw,first+tail,gravity,{1},PairSearch::exhaustive);
    check(whole.hits==3 && result.hits+follow.hits==3 && whole.islands==(touching?1u:3u));
    double momentum=0,energy=0;
    for(int i=0;i<4;++i){
        auto &b=row[i];
        near(b.time,first+tail);
        near(b.velocity.x,touching?(i?32.:-32.):(i==3?64.:0.));
        near(b.velocity.y,-10*b.time);
        near(b.pose.origin.y-anchor.y,1-5*b.time*b.time);
        near(length(raw[i].velocity-b.velocity),0.);
        near(length(raw[i].pose.origin-b.pose.origin),0.);
        double advanced=touching?(i?32.:-32.)*tail:(i?.25:0.);
        near(b.pose.origin.x-initial[i].pose.origin.x,(i?0.:.5)+advanced);
        momentum+=2*b.velocity.x;energy+=b.velocity.x*b.velocity.x;
    }
    near(energy,4096,1.e-6);near(momentum,128);
    near(whole.lossJ,0,1.e-6);
    std::cout<<"first impulse Ns "<<impulse<<" soft loss J "<<lossy.lossJ
             <<" islands "<<whole.islands<<" Kx J "<<energy<<"\n";
}
void trial(Style style,const save::Bytes &bytes) {
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    check(t.checkpoint(w)==bytes);
    Stations sites(t.world());
    // Persist each observer over its target, reopen and re-qualify the
    // support through the survey provider before running any rig.
    auto reopen=[&](Cell site){
        Walker here{{site.x+.5,site.y+1.5,site.z+.5},0,-1.48};
        auto data=t.checkpoint(here);
        Walker after{};
        auto restored=Terrain::restore(data,after);
        check(restored.checkpoint(after)==data && after.eye==here.eye);
        auto hit=restored.target(after,Terrain::Picking::provider);
        check(hit && hit->cell==Terrain::Cell{site.x,site.y-1,site.z} && hit->kind==site.rock);
        return restored;
    };
    crate(reopen(*sites.cliff),style,*sites.cliff);
    disc(reopen(*sites.lane),style,*sites.lane);
    auto slab=*sites.slab;
    auto field=reopen(slab);
    for(int i=0;i<4;++i)for(int j=0;j<3;++j)
        check(contact(field,style,slab.x+i,slab.z+j).y==slab.y);
    Vec base{double(slab.x),double(slab.y),double(slab.z)};
    launch(base);bounce(base);
    strikeRow(base,true);strikeRow(base,false);
    check(t.checkpoint(w)==bytes);
}
}
int main(int argc,char **argv){
    std::cout<<std::unitbuf;
    check(argc==1 || argc==3);
    if(argc==3){
        trial(Style::grid,save::read(argv[1]));
        trial(Style::mesh,save::read(argv[2]));
    }else{
        Walker w{};Terrain t;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visitEast(w,6);
        for(auto style:{Style::grid,Style::mesh})trial(style,t.checkpoint(w));
    }
}
