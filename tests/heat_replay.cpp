#include "terrain.hpp"
#include "village.hpp"
#include "heat_network.hpp"
#include <iomanip>
#include <iostream>
#include <numeric>
#include <source_location>

namespace {
using namespace clearing;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("heat replay "+std::to_string(at.line()));
}
void near(double a,double b,double eps=1.e-7,std::source_location at=std::source_location::current()) {
    if(std::abs(a-b)<eps)return;
    std::cerr<<" values "<<a<<" "<<b<<"\n";
    check(false,at);
}
constexpr double dt=World::step,width=.3125,depth=.0390625,sheet=.015625,face=width*width;
double contents(const Hearth &h) {
    double j=0;
    for(int i=0;i<4;i++) {
        double c=i==3?face*sheet*8960*385:face*depth*2300*790;
        j+=c*h.temperature(i);
        near(h.piece(i).inventory().energy,c*h.temperature(i));
    }
    return j;
}

// A separate boundary experiment on the same stove stone. Concentrate
// the measured pad dose at its corner with an imposed 12 C cooling bath.
void corner(const Hearth &h,Vec site,Style style,double dose) {
    auto &stone=h.piece(2);
    auto slab=stone.fragments.at(0).support;
    check(slab==Box{{},{width,depth,width}});
    Rigid pose{site+stone.body.pose().origin};
    auto type=style==Style::grid?SolidGeometry::grid:SolidGeometry::mesh;
    MaterialAssembly m(type,902,pose,{{slab,2300,790,4,12}},12);
    auto &b=m.solid().body;
    auto frames=b.snapshot();
    auto revision=b.journal().revision();
    auto unchanged=[&] {
        check(frames==b.snapshot() && !b.journal().affects(revision,902,{Channel::geometry}));
        revision=b.journal().revision();
    };
    auto audit=[&] {
        unchanged();
        double joules=0;
        for(int i=0;i<16;i++)for(int k=0;k<16;k++) {
            Vec p{(i+.5)*width/16,depth*.5,(k+.5)*width/16};
            auto v=b.worldSample(pose.point(p));
            check(v && !b.worldSample(pose.point(p+Vec{0,depth,0})));
            auto hit=m.solid().scene.first(p+Vec{0,depth,0},{0,-1,0},depth);
            check(hit.complete && hit.closestKnown);
            near(hit.closestKnown->metres,.5*depth);
            joules+=face*depth*2300*790*(b.degrees(v->value)-12)/256;
        }
        near(joules,b.budget().stored);
        near(b.budget().residual(),0);
    };
    audit();
    Box foot{{},{width/4,depth,width/4}};
    m.advance(902,{1,dose,foot,depth});
    auto n=b.field().regions.size();
    auto before=m;
    auto temp=[&](double x){return b.degrees(b.field().sample({x,depth*.5,x})->value);};
    near(temp(.01),12+16*dose/(face*depth*2300*790));
    near(temp(.3),12);
    check(n>1 && m.compact(902,.01)==0 && b.field().regions.size()==n);
    audit();
    for(int i=0;i<120;i++) {
        m.advance(902,{.1,0,{},0,1.,12.});
        unchanged();
    }
    audit();
    double rest=dose*std::pow(.9,120);
    near(b.budget().stored,rest);
    near(b.budget().exported,dose-rest);
    double delta=m.compact(902,.01);
    check(delta>0 && delta<=.01 && b.field().regions.size()==1);
    near(b.budget().stored,rest);
    near(before.budget().stored,dose);
    audit();
    std::cout<<" corner J "<<dose<<" regions "<<n<<" spread K "<<delta;
}

// The last store is the idle cabin's lower layer. Its independent
// LayeredAir control has no vents or wall losses during the pipe test.
void pipe(Vec a,Vec b,double dose) {
    World idle;
    auto &room=idle.airState.room;
    double capacity=1200*room.low.volume;
    unsigned end=unsigned(std::ceil(length(a-b)/4));
    std::vector<HeatContact> edges;
    for(unsigned i=0;i<end;++i)edges.push_back({i,i+1});
    HeatNetwork lazy(end+1,edges,capacity,.25*capacity,0,1);
    auto eager=lazy;
    std::vector<double> old(end+1);
    size_t skip=0,all=0;
    for(unsigned k=0;k<160;k++) {
        std::vector<HeatPulse> pulses;
        if(k==4)pulses.push_back({0,dose});
        if(k==5) {
            auto prior=lazy.scheduled();
            try {lazy.advance(std::array{HeatPulse{end,1}},false,0);check(false);}
            catch(const std::length_error &) {}
            check(lazy.scheduled()==prior && lazy.changed().size()==1 && lazy.changed()[0]==0);
        }
        auto l=lazy.advance(pulses),r=eager.advance(pulses,true);
        check(r.links==2*end && l.links<=r.links);
        if(k<4)check(!l.links && !l.evaluated);
        skip+=r.links-l.links;
        all+=r.links;
        auto next=old;
        for(unsigned i=1;i<=end;i++) {
            double sent=.25*(old[i-1]-old[i]);
            next[i]+=sent;
            next[i-1]-=sent;
            if(i==end) {
                AirForcing f{};
                f.lowWatts=sent;
                room.advance(f,{180000,0,0},6,1);
            }
        }
        if(k==4)next[0]+=dose;
        for(unsigned i=0;i<=end;i++) {
            check(lazy.joules()[i]==eager.joules()[i]);
            near(lazy.joules()[i],next[i]);
        }
        near(std::accumulate(next.begin(),next.end(),0.),k<4?0.:dose);
        near(room.low.degrees,12+lazy.excessK(end));
        check((next[end]>0)==(k>=4+end));
        old.swap(next);
    }
    check(skip>8*end && room.low.degrees>12);
    std::cout<<" pipe stores "<<end+1<<" skipped "<<skip<<"/"<<all<<" idle K "<<room.low.degrees-12;
}
// Probe the three states from a single frozen temperature distribution.
// Disable secondary radiation in copies to isolate each contact in the
// adjacent stone's energy change. The main trajectory keeps it enabled.
double probe(const World &w,int covers) {
    auto h=*w.stove;
    h.secondary=false;
    auto &room=w.airState.room;
    double y=w.boundary(),c=h.temperature(3);
    check(y>.46 && h.temperature(2)>c && c>h.temperature(1) && c>room.low.degrees);
    double area=4*width*sheet+(2-covers)*face;
    double film=14/(face+4*width*depth);
    double loss=film*area*(c-room.low.degrees);
    double g=face/(.5*depth/4+.5*sheet/390);
    double bottom=covers?g*(h.temperature(2)-c):0;
    double top=covers==2?g*(h.temperature(1)-c):0;
    auto q=h.plateReading(room,y,false,0);
    near(h.surface(3).exposed,area);
    near(q.airWatts,loss);
    near(q.contactWatts,bottom+top);
    near(q.throughput,std::abs(bottom)+std::abs(top));
    auto old=h;
    double high=0;
    auto transfer=h.step(0,dt,room,y,high);
    near(high,0);
    check(transfer.links==size_t(covers));
    near(transfer.conducted,q.throughput*dt);
    near((h.temperature(3)-c)*8960*385*face*sheet,(bottom+top-loss)*dt);
    for(int i:{1,2}) {
        double stoneLoses=face*depth*2300*790*(old.temperature(i)-h.temperature(i))/dt;
        double convection=old.exchange(i,room,y,false).airWatts;
        near(stoneLoses-convection,i==2?bottom:top);
    }
    std::cout<<" ["<<bottom<<","<<top<<" W area "<<area<<" cooling "<<loss<<" W]";
    return loss;
}
void run(const char *label,Style style,const save::Bytes &bytes) {
    Walker eye{};
    auto t=Terrain::restore(bytes,eye);
    check(t.checkpoint(eye)==bytes && t.basin() && t.world().regionSeed()==3701);
    auto anchor=[&](double x) {
        auto y=t.basin()->regions[0].column(x,640)->height();
        check(Geology::solid(t.materialAt({x,y-.01,640})) && t.materialAt({x,y+.01,640})==Rock::air);
        return Vec{x,y,640};
    };
    Vec one=anchor(-87),two=anchor(-67);
    World w;
    w.stove.emplace();
    w.apply(Action::window);
    w.apply(Action::door);
    auto air=build(style,w,Layout::village).air;
    auto roomJ=[&] {
        auto &r=w.airState.room;
        return (r.low.volume*r.low.degrees+r.high.volume*r.high.degrees)*1200+r.wall*180000;
    };
    double charge=w.fuelJ(),initial=contents(*w.stove),roomStart=roomJ(),pad=0;
    bool outward=false;
    auto tick=[&] {
        auto &h=*w.stove;
        double bath=h.plateReading(w.airState.room,w.boundary(),false,0).allToAir;
        double old=w.airState.exchanged;
        Shelter s{w,air,one};
        tickShelters(std::span(&s,1));
        auto &a=w.airState;
        near(w.contact.exported,bath*dt);
        near(a.exchanged-old,w.contact.exported);
        outward|=bath>0;
        pad+=w.contact.supplied;
        near(contents(*w.stove)-initial,pad-a.exchanged,1.e-5);
        near(charge-w.fuelJ(),pad+a.heated,1.e-5);
        near(roomJ()-roomStart,a.heated+a.exchanged-a.lost,1.e-5);
    };
    auto move=[&](int a,int b) {
        double old=contents(*w.stove);
        w.stove->move(a,b);
        near(old,contents(*w.stove));
        air=build(style,w,Layout::village).air;
    };
    std::cout<<label;
    move(2,1);
    w.apply(Action::fire);
    for(int i=0;i<240;i++)tick();
    move(1,3);
    move(0,1);
    double copperDose=pad;
    for(int i=0;i<900;i++)tick();
    w.apply(Action::fire);
    check(!w.burning && w.fuelJ()>0 && w.fuelJ()<charge);
    double fuel=w.fuelJ(),room=roomJ(),solids=contents(*w.stove),lost=w.airState.lost;
    double hotDose=pad-copperDose;
    move(3,1);
    move(0,1);
    check(w.stove->top(1)==1);
    auto saved=w.saveCabin(one);
    w=World::loadCabin(saved,{2,1.57,-7.4},style,one);
    check(w.saveCabin(one)==saved);
    double sandwiched=probe(w,2);
    move(1,2);
    double stacked=probe(w,1);
    move(1,3);
    double free=probe(w,0);
    check(free>stacked && stacked>sandwiched && sandwiched>0);
    near(free-stacked,stacked-sandwiched);
    for(int i=0;i<600;i++) {
        tick();
        check(w.fuelJ()==fuel && !w.contact.supplied);
    }
    double release=solids-contents(*w.stove),exports=w.airState.lost-lost;
    near(roomJ()-room+exports,release,1.e-5);
    check(release>0 && exports>0 && outward);
    std::cout<<" debit "<<charge-fuel<<" J off solid loss "<<release<<" room "<<roomJ()-room
             <<" exports "<<exports;
    auto reverse=w;
    auto &a=reverse.airState;
    a.room.low.degrees=a.room.high.degrees=35;
    auto old=contents(*reverse.stove),energy=a.room.energy(w.shell),loss=a.lost;
    Shelter s{reverse,air,one};
    tickShelters(std::span(&s,1));
    check(reverse.contact.exported<0 && !reverse.contact.supplied);
    near(contents(*reverse.stove)-old,-reverse.contact.exported);
    near(a.room.energy(w.shell)-energy+a.lost-loss,reverse.contact.exported);
    std::cout<<" reverse J "<<reverse.contact.exported;
    corner(*w.stove,one,style,hotDose);
    pipe(one,two,release);
    check(t.checkpoint(eye)==bytes);
    std::cout<<" passed\n";
}
}
int main(int argc,char **argv) {
    std::cout<<std::unitbuf<<std::setprecision(10);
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
