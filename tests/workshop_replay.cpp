#include "terrain.hpp"
#include "village.hpp"
#include <iomanip>
#include <iostream>
#include <source_location>
namespace {
using namespace clearing;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("workshop replay "+std::to_string(at.line()));
}
void near(double a,double b,double eps=1.e-7,std::source_location at=std::source_location::current()) {
    if(std::abs(a-b)<eps)return;
    std::cerr<<" values "<<a<<" "<<b<<"\n";
    check(false,at);
}
void step(World &w,const Openings &air,Vec origin) {
    Shelter s{w,air,origin};
    tickShelters(std::span(&s,1));
}

// Reuse the four exact MaterialCheckpoint records from a BAY1 kit.
// The trial adds temporary poses outside the normal fence sockets.
void shelter(Style style,World &w,Vec origin) {
    auto kit=w.workshop.encode();
    records::Reader reader{kit};
    check(reader.get()==0x01594142);
    std::vector<MaterialAssembly> stock;
    std::array<Rigid,4> home;
    for(auto &pose:home) {
        auto size=reader.take(2);
        stock.push_back(MaterialCheckpoint::decode(reader.take(size[0]+256*size[1])).material);
        pose=stock.back().solid().body.pose();
    }
    check(reader.rest.empty());
    auto fixed=build(style,w).geometry;
    auto count=std::erase_if(fixed.items,[](auto &v){return v.id>=800 && v.id<804;});
    check(count>0);
    constexpr Vec bucket{2.17,.68,-1.48};
    constexpr double kg=600.*1.15625*.21875*.171875;
    auto observe=[&](int mounted,bool carried) {
        auto scene=fixed;
        double mass=0,heat=0;
        int roof=0,hand=0,wall=0;
        for(unsigned i=0;i<stock.size();++i) {
            auto &p=stock[i].solid();
            check(p.body.field().domain==Workshop::first+i);
            auto a=p.inventory();
            near(a.mass,kg);
            mass+=a.mass;heat+=a.energy;
            auto &pose=p.body.pose();
            if(pose.origin==home[i].origin)++wall;
            else if(pose.y.z==1.)++roof;
            else ++hand;
            auto s=p.fragments.at(0).support;
            auto lo=pose.point(s.lo),hi=pose.point(s.hi);
            Box b{{lo.x,std::min(lo.y,hi.y),lo.z},{hi.x,std::max(lo.y,hi.y),hi.z}};
            if(style==Style::grid)gridBox(scene,b,800+i,Workshop::wood[i]);
            else meshBox(scene,b,800+i,Workshop::wood[i]);
        }
        check(roof==mounted && hand==int(carried) && wall+hand+roof==4);
        near(mass,4*kg);near(heat,4*kg*1600*12);
        auto air=measure(scene);
        air.bucketCovered=air.obstacles->distance(bucket,{0,1,0},10).has_value();
        check(air.bucketCovered==(mounted>=3));
        check(bool(scene.first(bucket,{0,1,0},10).closestKnown)==air.bucketCovered);
        for(int i=0;i<4;++i) {
            auto hit=scene.first({2.,.68,-2.+(i+.5)*.21875},{0,1,0},2.5);
            check(bool(hit.closestKnown)==(i<mounted));
        }
        return air;
    };
    w.raining=true;
    auto rain=[&](int n) {
        auto air=observe(n,false);
        auto prior=w.water;
        for(int i=0;i<60;++i)step(w,air,origin);
        near(w.water-prior,n?0.:.000125,1.e-12);
    };
    rain(0);
    for(bool undo:{false,true}) {
        for(int i=0;i<4;++i) {
            int k=undo?3-i:i;
            auto &board=stock[k];
            board.place(800+k,Rigid{{1.,1.,-3.}});
            observe(k,true);
            Rigid roof{{1.625,2.5,-2.+k*.21875},{1,0,0},{0,0,1},{0,-1,0}};
            board.place(800+k,undo?home[k]:roof);
            observe(k+!undo,false);
        }
        rain(undo?0:4);
    }
    check(w.workshop.encode()==kit);
    // Return the moved owners, including their placement revisions.
    auto bytes=save::Bytes{'B','A','Y',1};
    for(auto &owner:stock) {
        auto part=MaterialCheckpoint{owner,0,{}}.encode();
        check(part.size()<=65535);
        bytes.push_back(uint8_t(part.size()));
        bytes.push_back(uint8_t(part.size()>>8));
        bytes.insert(bytes.end(),part.begin(),part.end());
    }
    w.workshop=Workshop::decode(bytes,{2,1.57,-7.4});
    check(bytes==w.workshop.encode());
    for(int i=0;i<4;++i)check(w.workshop.slot(i)==i);
    std::cout<<" boards kg "<<4*kg<<" rain m3 "<<w.water;
}

using Place=Timber::Place;
double woodKg(const Timber &wood) {
    double mass=(wood.remaining()+wood.onBlock())*1.5;
    for(int i=0;i<Timber::count;++i)mass+=wood.piece(i).kg();
    return mass;
}
void fuel(Style style,World &a,Vec one,Vec two) {
    World b;
    b.stove.emplace();
    b.starterJ=0;
    auto restart=[&](World &w,Vec origin) {
        auto bytes=w.saveCabin(origin);
        w=World::loadCabin(bytes,{2,1.57,-7.4},style,origin);
        check(bytes==w.saveCabin(origin));
    };
    check(a.wood.saw() && a.wood.split() && a.wood.take(2));
    check(!a.wood.take(3));
    restart(a,one);
    check(a.wood.find(Place::hand)==2);
    near(a.wood.piece(2).kg(),.375);
    // One Timber ledger owns a whole 4.5 kg stock, including the hand.
    // Exchange intact ledgers so no unused or spent entry is invented.
    std::swap(a.wood,b.wood);
    near(woodKg(a.wood)+woodKg(b.wood),9.);
    check(b.wood.find(Place::hand)==2 && b.wood.putBack());
    check(b.wood.number(Place::bench)==4 && b.wood.take(2) && b.wood.load());
    check(b.wood.find(Place::fire)==2 && !b.wood.load());
    near(b.fuelJ(),6300000.);
    b.stove->move(0,1);
    b.apply(Action::window);b.apply(Action::door);b.apply(Action::fire);
    auto air=build(style,b,Layout::village).air;
    double pad=0;
    std::optional<World> uninterrupted;
    auto continuousAir=air;
    auto audit=[&] {
        double ash=b.wood.ashKg(),gas=b.wood.exhaustKg();
        double burned=(6300000.-b.fuelJ())/16800000.;
        near(ash,.01*burned);near(gas,.99*burned);
        near(woodKg(a.wood)+woodKg(b.wood)+ash+gas,9.);
        near(b.airState.heated+pad+b.fuelJ(),6300000.,1.e-5);
    };
    for(int i=0;i<24000 && b.burning;++i) {
        step(b,air,two);
        if(uninterrupted)step(*uninterrupted,continuousAir,two);
        pad+=b.contact.supplied;
        if(i==1799) {
            check(b.fuelJ()>0 && b.fuelJ()<6300000.);
            audit();
            uninterrupted=b;
            restart(b,two);
            air=build(style,b,Layout::village).air;
            audit();
        }
    }
    audit();
    check(!b.burning && !b.fuelJ() && b.wood.find(Place::spent)==2);
    check(uninterrupted && b.saveCabin(two)==uninterrupted->saveCabin(two));
    restart(b,two);
    audit();
    std::cout<<" ash kg "<<b.wood.ashKg()<<" stove J "<<pad<<" air J "<<b.airState.heated;
}

// Independently integrate the two geometric sides of the panel. The
// mounted interior face is clipped by the floor. The detached wall has
// two outdoor faces, each with its original temperature distribution.
std::array<double,2> flux(const World &w,bool rack) {
    auto &part=w.panel->solid();
    auto view=part.body.field();
    std::array<double,2> watts{};
    double film=6.+3.*length(w.windVelocity());
    for(auto &[i,f]:Panel::skin().faces())if(f.axis==2) {
        auto &r=view.regions[i];
        auto k=w.panel->definitions()[part.fragments[r.value.material].source].conductivity;
        auto t=part.body.degrees(r.value);
        double width=f.bounds.hi.x-f.bounds.lo.x;
        auto calc=[&](double low,double high,double ambient,double h) {
            double height=std::max(0.,std::min(high,f.bounds.hi.y)-std::max(low,f.bounds.lo.y));
            return width*height*(t-ambient)/(1./h+(r.support.hi.z-r.support.lo.z)/(2*k));
        };
        if(!rack && f.positive) {
            watts[0]+=calc(World::floorY,w.boundary(),w.airState.room.low.degrees,5);
            watts[0]+=calc(w.boundary(),10,w.airState.room.high.degrees,5);
        } else watts[!f.positive]+=calc(-10,10,w.outside(),film);
    }
    auto reading=w.panelReading();
    near(reading.low+reading.high,rack?0.:watts[0]);
    near(reading.outside,watts[1]+(rack?watts[0]:0.));
    return watts;
}
void wall(Style style,Vec origin) {
    Village site(style,1,Village::Start::idle,1,false,true);
    auto &w=site.current;
    w.day=false;
    auto hot=std::make_shared<MaterialAssembly>(*w.panel);
    hot->advance(Panel::first,{.01,2.e9,{{0,0,-.1},{2,3,.3}}});
    w.panel=hot;
    auto frame=build(style,w,Layout::village);
    Walker eye{};
    for(bool rack:{false,true}) {
        if(rack) {
            auto h=w.panelReading();
            auto inventory=w.panel->solid().inventory();
            site.movePanel(0,true,eye,frame);
            auto now=w.panelReading();
            near(h.degrees[0],now.degrees[0]);near(h.degrees[1],now.degrees[1]);
            near(inventory.energy,w.panel->solid().inventory().energy);
        }
        auto q=flux(w,rack);
        auto room=w.panelToRoom,outside=w.panelToOutside;
        auto before=w.panel->solid().inventory();
        step(w,frame.air,origin);
        near(w.panelToRoom-room,(rack?0.:q[0])*World::step);
        near(w.panelToOutside-outside,(q[1]+(rack?q[0]:0.))*World::step);
        near(before.energy-w.panel->solid().inventory().energy,(q[0]+q[1])*World::step,1.e-5);
        std::cout<<" W "<<q[0]<<"/"<<q[1];
    }
    auto bytes=w.saveCabin(origin);
    auto loaded=World::loadCabin(bytes,eye.eye,style,origin);
    check(bytes==loaded.saveCabin(origin) && Panel::stored(loaded.panel->solid()));
    check(flux(loaded,true)==flux(w,true));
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
    World source;
    source.stove.emplace();
    std::cout<<label;
    shelter(style,source,one);
    fuel(style,source,one,two);
    wall(style,two);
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
