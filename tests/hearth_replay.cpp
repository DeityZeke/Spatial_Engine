// HEAT-06 through HEAT-09 at restored survey stations.
#include "hearth.hpp"
#include "terrain.hpp"
#include <iostream>
#include <iomanip>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing;
constexpr double pi=std::numbers::pi,dt=1./60;
constexpr int pan=Hearth::plate;
constexpr DomainId plate=Hearth::first+pan;
void check(bool ok,std::source_location at=std::source_location::current()){
    if(!ok)throw std::runtime_error("hearth_replay.cpp "+std::to_string(at.line()));
}
void near(double a,double b,double tol=1.e-7){check(std::abs(a-b)<tol);}
Vec station(const Terrain &t,unsigned view) {
    auto target=t.world().westView(view).aim;
    int x=int(std::floor(target.x)),z=int(std::floor(target.z));
    int y=t.world().surface(x,z),top=y;
    Vec p{x+.5,double(y),z+.5};
    auto hit=t.target(Walker{p+Vec{0,2,0},0,-pi/2},Terrain::Picking::provider);
    check(hit && hit->cell==Terrain::Cell{x,y-1,z});
    for(int i=-2;i<=2;++i)for(int j=-2;j<=2;++j)top=std::max(top,t.world().surface(x+i,z+j));
    return {p.x,top+1.25,p.z};
}
// Extract the actual fourth material owner in a validated FRG1 or RNG2.
MaterialCheckpoint plateRecord(const Hearth &h) {
    auto data=h.encode();
    check(Hearth::decode(data).encode()==data);
    records::Reader in{data};
    in.take(4);
    for(int i=0;;++i){
        auto n=in.take(2);
        auto b=in.take(n[0]+256u*n[1]);
        if(i==pan){
            auto record=MaterialCheckpoint::decode(b);
            check(record.material.highWater()==plate);
            return record;
        }
    }
}
LayeredAir room(){return {{30,12,0},{30,12,0},12};}
void incident(Vec site) {
    // A half-size shield halfway to the point source subtends the
    // receiver's exact cone. First block just its left half, then both.
    SurfacePatch target{{site+Vec{-.25,0,-.25},site+Vec{.25,0,.25}},1,true};
    SurfacePatch shield{{site+Vec{-.125,.25,-.125},site+Vec{0,.25,.125}},1,true};
    Vec fire=site+Vec{0,.5,0};
    auto power=[&](SurfacePatch p,const Scene &scene){
        return visibleSolidAngle(fire,p,scene,128).value()*Hearth::radiantBudget/(2*pi);
    };
    double open=power(target,{}),caught=power(shield,{});
    double exact=4*std::atan(.25*.25/(.5*std::sqrt(.375)))*Hearth::radiantBudget/(2*pi);
    near(open,exact,.03);
    Scene scene;
    // The far face is no wider in angle than the front face.
    Box mask{shield.bounds.lo-Vec{0,.01,0},shield.bounds.hi};
    scene.items.push_back({1,mask,0});
    double passed=power(target,scene);
    near(caught+passed,open,.03);
    near(passed,open*.5);
    scene.items.push_back({2,Box{mask.lo+Vec{.125,0,0},mask.hi+Vec{.125,0,0}},0});
    check(!power(target,scene));
    Scene unavailable;
    unavailable.unavailable.push_back(mask);
    check(!visibleSolidAngle(fire,target,unavailable,8));

    Hearth clear,covered;
    covered.move(0,Hearth::shelf);
    check(!faceContact(covered.bounds(2),covered.bounds(pan)) &&
          covered.bounds(2).lo.y>covered.bounds(pan).hi.y);
    check(clear.radiantWatts(pan)>0 && !covered.radiantWatts(pan) && covered.radiantWatts(2)>0);
    double upper;
    for(auto h:{&clear,&covered}) {
        auto energy=h->piece(pan).inventory().energy;
        h->step(1,dt,room(),.3,upper);
        near(h->piece(pan).inventory().energy-energy,h->radiantWatts(pan)*dt);
    }
    std::cout<<"incident W "<<open<<" blocked "<<caught<<" passed "<<passed
             <<" copper "<<clear.radiantWatts(pan)<<" stone "<<covered.radiantWatts(2)<<'\n';
}
void secondary(Vec site) {
    auto plateMaterial=plateRecord(Hearth(false,true)).material.definitions()[0];
    double side=plateMaterial.support.hi.x;
    check(side==plateMaterial.support.hi.z);
    auto make=[&](double a,double b) {
        std::array<SolidOwner,2> pair;
        for(int i=0;i<2;++i){
            auto material=plateMaterial;
            material.initial=i?b:a;
            Rigid pose{site+Vec{0,i*(side+material.support.hi.y),0}};
            pair[i]=std::make_shared<const MaterialAssembly>(SolidGeometry::boxes,plate+i,pose,
                std::vector<ThermalMaterial>{material},0);
        }
        return pair;
    };
    std::array<double,2> eps{.82,.82},off{};
    auto hot=make(260,12);
    RadiantExchange open(hot,eps,{},16);
    Box shutter{site+Vec{0,.15,0},site+Vec{side,.16,side}};
    RadiantExchange closed(hot,eps,{&shutter,1},8);
    check(open.links().size()==1 && closed.links().empty());
    // Exact parallel-square view factor when separation equals side.
    double k=std::sqrt(2.);
    double factor=2/pi*(std::log(2/std::sqrt(3.))+2*k*std::atan(1/k)-pi/2);
    double expected=side*side*eps[0]*eps[1]*factor*5.670374419e-8*
        (std::pow(533.15,4)-std::pow(285.15,4));
    auto run=[&](auto owners,const RadiantExchange &exchange){
        auto energy=[&](int i){return owners[i]->solid().inventory().energy;};
        double a=energy(0),b=energy(1);
        auto report=advanceContacts(owners,off,1,0,0,{},{},&exchange);
        check(!report.conducted && !report.links && !report.supplied && !report.exported);
        near(energy(0)+energy(1),a+b);
        near(std::abs(energy(1)-b),report.radiated);
        return energy(1)-b;
    };
    double q=run(hot,open);
    check(q>0 && std::abs(q/expected-1)<.002);
    near(run(hot,closed),0);
    near(run(make(12,260),open),-q);
    near(run(make(12,12),open),0);
    std::cout<<"secondary J "<<q<<" analytical "<<expected<<'\n';
}
void melt(const save::Bytes &bytes,Vec west,Vec east) {
    auto meltCharge=[&]{
        Hearth forge(true);
        forge.move(2,1);
        double upper;
        for(int tick=0;tick<12000 && forge.state(pan).liquid<.4;++tick)
            forge.step(.5,dt,room(),.26,upper);
        auto state=forge.state(pan);
        check(state.degrees==56 && state.liquid>=.4 && state.liquid<.5);
        forge.move(1,Hearth::shelf);
        check(forge.state(pan).liquid==state.liquid);
        return plateRecord(forge);
    };
    auto carried=meltCharge();
    carried.application=bytes;
    auto &m=carried.material;
    double kg=m.solid().inventory().mass;
    auto state=[&](const MaterialAssembly &charge){
        auto &b=charge.solid().body;
        auto s=b.state(b.field().regions.front().value);
        near(charge.solid().inventory().energy,kg*(2100*s.degrees+180000*s.liquid));
        return s;
    };
    auto before=state(m);
    m.place(plate,Rigid{west});
    auto midpoint=(west+east)*.5+Vec{0,250,0};
    m.place(plate,Rigid{midpoint});
    auto saved=carried.encode();
    auto resumed=MaterialCheckpoint::decode(saved);
    check(resumed.encode()==saved && state(resumed.material).liquid==before.liquid);
    Walker home;
    auto terrain=Terrain::restore(resumed.application,home);
    check(station(terrain,2)==east && terrain.checkpoint(home)==bytes);
    check(resumed.material.solid().body.pose().origin==midpoint && terrain.materialAt(midpoint)==Rock::air);
    for(auto p:{&m,&resumed.material})p->place(plate,Rigid{east});
    check(state(resumed.material).liquid==before.liquid);
    // A prescribed 12 C receiver takes measured cooling energy at 7 W/K.
    double sink=0;
    for(int i=0;i<500 && state(m).degrees>=55;++i){
        double q=7*(state(m).degrees-12)*.25;
        for(auto p:{&m,&resumed.material})
            p->advance(plate,{.25,0,{},0,7./(kg*2100),12});
        sink+=q;
        near(m.solid().inventory().energy+sink,kg*(2100*56+180000*before.liquid));
        auto current=state(resumed.material);
        if(current.liquid>0)check(current.degrees==56 && current.liquid<before.liquid);
    }
    check(!state(m).liquid && state(m).degrees<55 && carried.encode()==resumed.encode());
    std::cout<<"wax kg "<<kg<<" fraction "<<before.liquid<<" end C "<<state(m).degrees<<" sink J "<<sink<<'\n';
}
void range(const Terrain &terrain,Vec stationOrigin) {
    Hearth h(false,true);
    // Keep the range local for heat exchange. Translate its supports to
    // the surveyed weighing platform to verify contact at each location.
    auto bounds=[&](int i) {
        auto b=h.bounds(i);
        auto offset=stationOrigin-Vec{0,0,3.5};
        b.lo=b.lo+offset;b.hi=b.hi+offset;
        check(terrain.materialAt(b.lo)==Rock::air && terrain.materialAt(b.hi)==Rock::air);
        return b;
    };
    auto air=room();
    ThermalShell shell{300000,0,0};
    auto sensible=[&]{
        double q=0;
        for(int i=0;i<4;++i)q+=7400*490*volume(h.bounds(i))*h.temperature(i);
        return q;
    };
    double start=sensible(),roomStart=air.energy(shell),input=0,airJ=0,wallJ=0;
    constexpr double boundary=.266;
    auto advance=[&](double fire,int ticks) {
        for(int tick=0;tick<ticks;++tick){
            double upper=0;
            double wall=h.wallWatts(air.wall);
            auto reading=h.plateReading(air,boundary,false,fire);
            double supplied=h.solidWatts()*fire*dt;
            auto report=h.step(fire,dt,air,boundary,upper);
            near(report.supplied,supplied);
            near(report.exported,(reading.allToAir+wall)*dt);
            AirForcing exchange{};
            exchange.lowWatts=reading.allToAir-upper/dt;
            exchange.highWatts=upper/dt;
            exchange.wallWatts=wall;
            auto loss=air.advance(exchange,shell,1,dt);
            check(!loss.joules);
            input+=supplied;
            airJ+=reading.allToAir*dt;
            wallJ+=wall*dt;
            near((sensible()-start)+airJ+wallJ,input,1.e-5);
            near(air.energy(shell)-roomStart,airJ+wallJ,1.e-5);
        }
    };
    h.move(2,1);
    advance(1,1800);
    auto stored=h.piece(pan).inventory();
    auto hot=h.temperature(pan);
    auto contact=[&](){
        auto pad=h.column(pan);
        auto touch=faceContact(bounds(pad),bounds(pan));
        check(touch && touch->axis==1 && touch->positive && touch->area()==.3125*.3125);
        for(int i=0;i<3;++i)if(i!=pad)check(!faceContact(bounds(i),bounds(pan)));
        auto q=h.plateReading(air,boundary,false,0).contactWatts;
        double g=touch->area()/((.015625+.0078125)/(2*46.)+.00062);
        near(q,g*(h.temperature(pad)-h.temperature(pan)));
        return q;
    };
    double into=contact();
    check(into>0 && hot>h.temperature(0));
    h.move(1,0);
    check(h.piece(pan).body.field().domain==plate && h.temperature(pan)==hot);
    near(h.piece(pan).inventory().energy,stored.energy);
    auto archive=h.encode();
    h=Hearth::decode(archive);
    check(h.encode()==archive && h.column(pan)==0 && h.temperature(pan)==hot);
    double out=contact();
    check(out<0);
    auto cool=h.temperature(0);
    advance(0,900);
    check(h.temperature(pan)<hot && h.temperature(0)>cool && airJ>0 && wallJ>0);
    std::cout<<"pan C "<<hot<<" -> "<<h.temperature(pan)<<" contact W "<<into<<" -> "<<out
             <<" input J "<<input<<" retained "<<sensible()-start<<" air "<<airJ<<" wall "<<wallJ<<'\n';
}
void run(const char *name,const save::Bytes &bytes) {
    Walker w;
    auto t=Terrain::restore(bytes,w);
    auto west=station(t,0),east=station(t,2);
    check(length(east-west)>1000 && t.checkpoint(w)==bytes);
    std::cout<<name<<'\n';
    incident(west);
    secondary(east);
    melt(bytes,west,east);
    range(t,east);
    check(t.checkpoint(w)==bytes);
}
}
int main(int argc,char **argv) try {
    check(argc==1 || argc==3);
    std::cout<<std::setprecision(10);
    if(argc==1){
        Terrain t;
        Walker w;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visit(w,4);
        run("fresh",t.checkpoint(w));
    } else {
        run("grid",save::read(argv[1]));
        run("mesh",save::read(argv[2]));
    }
}catch(const std::exception &e){
    std::cerr<<e.what()<<'\n';
    return 1;
}
