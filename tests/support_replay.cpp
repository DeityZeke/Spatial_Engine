#include "terrain.hpp"
#include "local_support.hpp"
#include "moving_material.hpp"
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing;
using namespace spatial::mechanics;
using Fixed=std::shared_ptr<const Domains>;
constexpr Vec g{0,-10,0},up{0,1,0};
void check(bool ok,std::source_location l=std::source_location::current()){
    if(!ok)throw std::runtime_error("support_replay.cpp "+std::to_string(l.line()));
}
void near(double got,double want,double tol=1.e-8,std::source_location l=std::source_location::current()){
    if(!(std::abs(got-want)<=tol))std::cerr<<"got "<<got<<" expected "<<want<<"\n";
    check(std::abs(got-want)<=tol,l);
}
void reject(auto f){
    try { f(); }catch(const std::invalid_argument &){return;}
    check(false);
}
Body3 ball(DomainId id,Vec p,double r,Vec velocity={}){
    return {id,1,Solid::ball,{r,0,0},.75/(std::numbers::pi*r*r*r),{p},velocity};
}
void compare(const Body3 &a,const Body3 &b){
    check(a.id==b.id);
    near(a.time,b.time);
    near(length(a.pose.origin-b.pose.origin),0.);
    near(length(a.velocity-b.velocity),0.);
    near(length(a.spinMomentum-b.spinMomentum),0.);
}
Domain fixed(Style style,DomainId id,Box bounds,Rigid pose){
    Shape shape=style==Style::grid?Shape{alignedBox(bounds)}:Shape{bounds};
    return {id,0,pose,std::make_shared<const Obstacles>(Scene{{{1,shape,0}},{}})};
}
struct Ground {
    Style style;
    Vec base;
    Domain floor;
    static constexpr Box footprint{{0,-1,0},{4,0,3}};
    // A geometry-only union. Verify every column in the entire prism.
    Ground(Style provider,const Terrain &t):style(provider){
        int y=t.world().surface(-310,1230);
        base={-310,double(y),1230};
        for(int i=0;i<4;++i)for(int k=0;k<3;++k){
            Vec p=base+Vec{i+.5,0,k+.5};
            for(int j=0;j<4;++j)check(t.materialAt(p+up*(j+.5))==Rock::air);
            check(Geology::solid(t.materialAt(p-up*.5)));
            auto hit=t.target(Walker{p+up*2,0,-1.48},Terrain::Picking::provider);
            check(hit && hit->cell==Terrain::Cell{i-310,y-1,k+1230});
        }
        double volume=0;
        for(auto f:t.world().fragments(-310,y-1,1230,4,5,3))volume+=spatial::volume(f.support);
        near(volume,12.);
        floor=fixed(style,901,footprint,{base});
        std::cout<<"base y "<<base.y<<"\n";
    }
};
void rails(const Ground &land){
    constexpr double dt=1./120;
    constexpr Box beam{{-.5,0,-1},{.5,.25,1}};
    std::array parts{land.floor,fixed(land.style,902,beam,{land.base+Vec{1,0,1.5}}),
                    fixed(land.style,903,beam,{land.base+Vec{3,0,1.5}})};
    auto scene=Domains::paged(1,parts);
    struct Stack {BallRest cache;std::vector<Body3> live,ref;Box region;};
    std::array<Stack,2> stacks;
    for(int i:{0,1}){
        Vec root=parts[i+1].local.origin;
        auto &p=stacks[i];
        p.region={root-Vec{.45,.2,.8},root+Vec{.45,2,.8}};
        for(int j=0;j<4;++j)p.live.push_back(ball(10*i+j+1,root+up*(.375+.25*j),.125));
        p.ref=p.live;
    }
    double peak=0;
    for(int tick=0;tick<90;++tick){
        if(tick==3 || tick==38){
            std::array<DomainId,1> removed{tick==3?902u:903u};
            scene=scene->updated(scene->revision(),{},removed);
        }
        for(int i:{0,1}){
            auto &s=stacks[i];
            int pull=i?38:3;
            auto q=settleRegion(s.live,dt,g,*scene,s.region,&s.cache);
            BallPlane plane{up,land.base.y+(tick<pull?.25:0)};
            auto eager=settleBalls(s.ref,dt,g,{&plane,1});
            near(length(q.wallImpulse-eager.wallImpulse),0.);
            near(q.lossJ,eager.lossJ);near(q.integrationJ,eager.integrationJ);
            for(int j=0;j<4;++j)compare(s.live[j],s.ref[j]);
            if(tick==2 || tick==89){
                check(q.reused && !eager.reused);
                near(q.wallImpulse.y/dt,40.);
            }
            if(tick==pull)check(!q.reused && s.live[0].velocity.y<0 && !q.wallImpulse.y);
            if(tick==3 && i==1)check(q.reused);
            peak=std::max(peak,q.wallImpulse.y/dt);
        }
    }
    for(auto &p:stacks)near(p.live.front().pose.origin.y,land.base.y+.125);
    std::cout<<"stack peak tick N "<<peak<<"\n";
}
void population(const Ground &land){
    constexpr int count=2048;
    constexpr double r=1./64,h=1./32,dt=1./240;
    constexpr Box pier{{-1.5*r,0,-1.5*r},{1.5*r,h,1.5*r}};
    std::vector<Domain> parts{land.floor};
    std::vector<Body3> balls;
    for(int i=0;i<count;++i){
        Vec p=land.base+Vec{(i%64+.5)/16,0,(i/64+.5)*3./32};
        parts.push_back(fixed(land.style,10000+i,pier,{p}));
        for(int j=0;j<2;++j)balls.push_back(ball(20000+2*i+j,p+up*(h+r*(2*j+1)),r));
    }
    auto scene=Domains::paged(1,parts);
    Journal log;
    LocalSupport pile(balls);
    auto step=[&]{return pile.step(dt,g,scene,log);};
    auto full=step();
    check(full.active==2*count && !step().active);
    near(full.wallImpulse.y,2*count*10*dt);
    auto pull=[&](int first,int last){
        std::vector<DomainId> removed;
        std::vector<Change> edits;
        for(int i=first;i<last;++i){
            auto &d=parts[i+1];
            removed.push_back(d.id);
            edits.push_back({d.id,Channel::geometry,Support{pier,d.local},{}});
        }
        auto previous=scene->revision();
        scene=scene->updated(previous,{},removed);
        log=log.stage(previous,1,std::move(edits));
    };
    auto validate=[&]{
        LocalSupport eager(pile.bodies());
        auto q=step(),all=eager.step(dt,g,scene,log);
        check(all.active==2*count && q.contacts==all.contacts);
        near(length(q.wallImpulse-all.wallImpulse),0.,1.e-7);
        near(q.lossJ,all.lossJ);near(q.integrationJ,all.integrationJ);
        auto a=pile.bodies(),b=eager.bodies();
        for(size_t i=0;i<a.size();++i){
            compare(a[i],b[i]);
            near(length(pile.reactionImpulse(a[i].id)-eager.reactionImpulse(a[i].id)),0.);
            check(pile.supportId(a[i].id)==eager.supportId(a[i].id));
        }
        return q;
    };
    auto intact=scene;
    auto asleep=pile;
    auto collapse=[&]{
        for(int i=2;i<=29;++i){
            // Bracket first landing and sample the retained state.
            if(i==18 || i==19 || i==20)validate();
            else step();
        }
    };
    pull(0,1);
    auto one=validate();
    std::cout<<"one seed/active/moved "<<one.seeds<<"/"<<one.active<<"/"<<one.moved<<"\n";
    check(one.seeds==1 && one.active==2 && one.moved==2);
    near(one.wallImpulse.y,(count-1)*2*10*dt);
    collapse();
    check(!validate().active && pile.supportId(20000)==901);
    pull(1,count);
    auto mass=validate();
    std::cout<<"remaining seed/active/moved "<<mass.seeds<<"/"<<mass.active<<"/"<<mass.moved<<"\n";
    check(mass.active==2*(count-1) && mass.moved==mass.active);
    collapse();
    auto last=validate();
    near(last.wallImpulse.y,full.wallImpulse.y,1.e-7);
    check(!last.active);
    // A second branch starts at the original qualified rest snapshot.
    scene=intact;
    log=Journal{};
    pile=std::move(asleep);
    pull(0,count);
    auto burst=validate();
    check(burst.seeds==count && burst.active==2*count && burst.moved==burst.active);
    collapse();
    auto final=validate();
    check(!final.active);
    near(final.wallImpulse.y,full.wallImpulse.y,1.e-7);
    std::cout<<"one edit seed/active/moved "<<burst.seeds<<"/"<<burst.active<<"/"<<burst.moved<<"\n";
}
void witnesses(const Ground &land){
    // A rotated half-metre pedestal at the certified level station.
    auto frame=Rigid::rotation(up,.38,land.base+Vec{2,.5,1.5});
    auto test=fixed(land.style,905,{{-1,-.5,-1},{0,0,0}},frame);
    auto scene=Domains::paged(1,std::array{land.floor,test});
    constexpr double r=.25,dt=.01;
    for(int transition:{0,1})for(double shift:{-.01,.01}){
        auto x=transition?.1:shift,z=transition?shift:-.5;
        Vec start=frame.point({x,.3,z});
        auto initial=ball(21,start,r,{0,-10,0});
        auto launch=[&](double time){
            LocalSupport body({initial});
            auto result=body.step(time,{},scene,Journal{});
            return std::pair{body,result};
        };
        // Vertical free flight. The first contact height follows from
        // the sphere radius and the fixed horizontal miss distances.
        double dx=std::max(x,0.),dz=std::max(z,0.);
        double rise=std::sqrt(r*r-dx*dx-dz*dz);
        double exact=(.3-rise)/10;
        check(!launch(exact-1.e-7).second.contacts && launch(exact+1.e-7).second.contacts==1);
        auto [body,q]=launch(dt);
        unsigned feature=1+transition+(shift>0);
        check(q.faces==size_t(feature==1) && q.edgesHit==size_t(feature==2) && q.corners==size_t(feature==3));
        check(body.supportId(21)==905);
        Vec normal=frame.direction({dx/r,rise/r,dz/r});
        Vec impulse=body.reactionImpulse(21);
        near(length(impulse-normal*dot(normal,impulse)),0.);
        // The bounded solver projects a whole drift to the entry tangent.
        // Recover the contact fraction from the measured velocity change.
        double onset=dt*(1-dot(impulse,normal)/(-dot(initial.velocity,normal)));
        near(onset,exact,1.e-11);
        auto next=body.bodies().front();
        near(length(next.velocity-initial.velocity-impulse),0.);
        near(initial.kinetic()-next.kinetic(),q.lossJ+q.integrationJ);
        std::cout<<"feature "<<feature<<" t ms "<<1000*onset<<"\n";
    }
}
void redirect(const Ground &land) {
    // The unconstrained drift goes straight down. The slope first
    // redirects half of it horizontally, into the second stop.
    auto frame=Rigid::rotation({0,0,1},-std::numbers::pi/4,land.base+Vec{1.5,1.25,1.5});
    auto ramp=fixed(land.style,906,{{-1,-.125,-1},{1,0,1}},frame);
    Vec centre=frame.point({0,.25,0});
    constexpr double gap=1./32;
    auto stop=fixed(land.style,907,{{.25+gap,-.0625,-.5},{.375,.0625,.5}},{centre});
    auto source=ball(91,centre,.25,{0,-10,0});
    auto solve=[&](bool second){
        std::vector<Domain> parts{land.floor,ramp};
        if(second)parts.push_back(stop);
        auto scene=Domains::paged(1,parts);
        LocalSupport body({source});
        auto q=body.step(.01,{},scene,Journal{});
        check(q.faces==(second?2u:1u));
        auto delta=body.bodies().front().pose.origin-centre;
        double travel=second?gap:.05;
        near(length(delta-Vec{travel,-travel,0}),0.);
        if(second)check(q.passes>=2);
    };
    solve(false);solve(true);
}
void release(const save::Bytes &bytes,Style style){
    namespace roof=terrain_air_site;
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    t.visit(w,18);
    auto hit=t.target(w);
    check(hit && hit->cell==roof::cut);
    auto parts=t.world().fragments(-256,47,1269,1,2,1);
    check(parts.size()==1 && spatial::volume(parts.front().support)==1.);
    auto tile=fixed(style,Geology::terrain,parts.front().support,{});
    auto scene=Domains::paged(t.world().revision(),{&tile,1});
    constexpr double dt=1./240,r=.125;
    for(int sign:{1,-1}){
        auto start=ball(30,roof::aim+Vec{-.25*sign,.5+r,0},r,{1.4*sign,0,0});
        LocalSupport rolling({start},{0,.4,.2});
        auto advancing=[&](const auto &history,const auto &supports){
            auto previous=rolling.bodies().front();
            auto q=rolling.step(dt,g,supports,history);
            auto b=rolling.bodies().front();
            near(length(b.velocity-previous.velocity-g*dt-q.wallImpulse),0.);
            double work=dot(g,b.pose.origin-previous.pose.origin);
            near(previous.kinetic()+work-b.kinetic(),q.lossJ+q.integrationJ);
            check(std::abs(b.pose.origin.x-roof::aim.x)<.5-r && b.pose.origin.z==roof::aim.z);
            return std::pair{q,b};
        };
        double dissipated=0;
        for(int i=1;i<=60;++i){
            auto [q,b]=advancing(t.world().journal(),scene);
            double slip=b.velocity.x+r*b.omega().z;
            near(slip,sign*std::max(0.,1.4-7*i*dt));
            near(b.omega().z,-sign*std::min(.2,i*dt)*5/r);
            check(rolling.supportId(30)==Geology::terrain);
            if(i<48)check(q.sliding && q.frictionJ>0);
            if(i>48)check(q.sticking && !q.sliding);
            dissipated+=q.lossJ+q.integrationJ;
        }
        near(dissipated,.28);
        auto launch=rolling.bodies().front();
        auto local=t;
        local.excavate(w);
        auto &geology=local.world();
        check(geology.revision()==scene->revision()+1 && local.materialAt(roof::aim)==Rock::air);
        check(geology.fragments(-256,47,1269,1,2,1).empty());
        auto cleared=scene->updated(scene->revision(),{},std::array{Geology::terrain});
        reject([&]{advancing(t.world().journal(),cleared);});
        check(rolling.bodies().front().checkpoint()==launch.checkpoint());
        for(int i=1;i<=24;++i){
            auto [q,b]=advancing(geology.journal(),cleared);
            check(!q.contacts && !q.frictionJ && !rolling.supportId(30));
            near(b.velocity.x,sign);near(b.velocity.y,-10*i*dt);
            near(b.omega().z,-8*sign);
            near(length(b.spinMomentum-launch.spinMomentum),0.);
            double angle=-8*sign*i*dt;
            Vec axis=launch.pose.x*std::cos(angle)+launch.pose.y*std::sin(angle);
            near(length(axis-b.pose.x),0.);
        }
        std::cout<<"released spin rad/s "<<rolling.bodies().front().omega().z<<" skid loss J "<<dissipated<<"\n";
    }
}
void beam(const Ground &land){
    constexpr Box timber{{-.5,0,-.125},{0,.25,.125}};
    constexpr Box stone{{0,0,-.125},{.25,.25,.125}};
    constexpr Box shelf{{0,.875,0},{4,1,3}};
    auto provider=land.style==Style::grid?SolidGeometry::grid:SolidGeometry::mesh;
    MaterialAssembly stock(provider,61,{land.base+Vec{1.5,1,1.5}},
        {{timber,640,1600,.15,25},{stone,2560,800,2.5,35}},10);
    MovingMaterial m(std::move(stock),{},0);
    auto plate=fixed(land.style,906,shelf,{land.base});
    auto scene=Domains::paged(1,std::array{land.floor,plate});
    Journal log;
    constexpr double dt=1./60,rate=.8;
    auto go=[&](MovingMaterial &body,std::span<const AppliedLoad> load={}){
        return body.step(body.revision(),dt,g,scene,log,load);
    };
    near(m.mass(61).kg,60.);
    double inertia=20*((.5*.5+.25*.25)/12+.25*.25)+40*((.25*.25+.25*.25)/12+.125*.125);
    near(m.mass(61).diagonal.y,inertia);
    near(go(m).normalImpulse,10.);
    check(go(m).reused==1);
    auto initial=m.stock().solid().body.snapshot();
    auto start=m.centre(61);
    auto ray=[&](const auto &frames,DomainId id,Vec p){
        auto hit=frames->obstacles().first(p+up,up*(-1),2);
        check(hit.complete && hit.closestKnown && hit.closestKnown->domain==id);
        near(hit.closestKnown->metres,1.);
    };
    Vec top{.125,.25,0};
    auto original=initial->world(61).point(top);
    ray(initial,61,original);
    scene=scene->updated(1,{},std::array<DomainId,1>{906});
    log=log.stage(1,1,{{906,Channel::geometry,Support{shelf,plate.local},{}}});
    AppliedLoad push{61,{},{48,12,0},inertia*rate};
    check(!go(m,{&push,1}).contacts);
    for(int i=1;i<12;++i)check(!go(m).contacts);
    auto centre=m.centre(61),v=m.velocity(61);
    near(length(centre-start-Vec{.16,-.16,0}),0.);
    near(length(v-Vec{.8,-1.8,0}),0.);
    auto prior=m.checkpoint();
    auto revision=m.revision();
    auto before=m.stock().solid().body.snapshot();
    Vec seam=before->world(61).point(top);
    ray(before,61,seam);
    reject([&]{m.cut(initial->revision(),61,stone,62);});
    reject([&]{m.cut(revision,61,stone,62,{.stagingBytes=1});});
    check(m.checkpoint()==prior);
    auto kinetic=m.kinetic();
    m.cut(revision,61,stone,62);
    auto split=m.stock().solid().body.snapshot();
    ray(before,61,seam);ray(split,62,seam);
    auto saved=m.checkpoint();
    reject([&]{m.cut(revision,61,timber,63);});
    check(m.checkpoint()==saved);
    auto resumed=MovingMaterial::restore(saved);
    auto inventory=[](const MovingMaterial &body){
        auto &s=body.stock();
        auto a=s.part(61).inventory(),b=s.part(62).inventory();
        near(a.mass,20.);near(b.mass,40.);near(a.volume+b.volume,.75*.25*.25);
        near(a.energy,480000.);near(b.energy,800000.);
        near(s.budget().stored,1280000.);
        check(s.budget().balanced());
    };
    auto momentum=[&](DomainId id){
        return up*m.angular(id)+cross(m.centre(id)-centre,m.momentum(id));
    };
    near(length(momentum(61)+momentum(62)-up*(inertia*rate)),0.);
    near(length(m.momentum(61)+m.momentum(62)-v*60),0.);
    near(m.kinetic(),kinetic);
    inventory(m);inventory(resumed);
    std::array<Vec,2> velocity;
    for(auto id:{61u,62u}){
        auto arm=before->world(61).direction({id==61?-.25:.125,0,0});
        velocity[id-61]=v+cross(up*rate,arm);
        near(length(m.velocity(id)-velocity[id-61]),0.);
        near(m.yawRate(id),rate);
    }
    double loss=0;
    unsigned hits=0;
    for(int i=1;i<=24;++i){
        auto q=go(m);go(resumed);
        check(m.checkpoint()==resumed.checkpoint());
        loss+=q.lossJ;hits+=unsigned(q.impacts);
        if(i==6){
            auto now=m.stock().solid().body.snapshot();
            ray(initial,61,original);ray(split,62,seam);ray(now,62,now->world(62).point(top));
            for(auto id:{61u,62u})near(length(m.velocity(id)-velocity[id-61]-g*(i*dt)),0.);
        }
    }
    inventory(m);
    for(auto id:{61u,62u}){
        near(m.centre(id).y,land.base.y+.125);
        near(m.velocity(id).y,0.);
        near(m.yawRate(id),rate);
    }
    check(hits==2);
    near(loss,60*(.5*1.8*1.8+10*.84));
    std::cout<<"beam split kinetic J "<<kinetic<<" landing loss J "<<loss<<"\n";
}
void trial(Style style,const save::Bytes &bytes){
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    check(t.checkpoint(w)==bytes);
    Walker eye{{-308.5,69.5,1231.5},0,-1.48};
    auto station=t.checkpoint(eye);
    auto restored=Terrain::restore(station,eye);
    check(restored.checkpoint(eye)==station);
    Ground land(style,restored);
    rails(land);
    population(land);
    witnesses(land);
    redirect(land);
    release(bytes,style);
    beam(land);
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
