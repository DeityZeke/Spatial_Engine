#include "terrain.hpp"
#include "checkpoint.hpp"
#include <cstdlib>
#include <new>
#include <iostream>
#include <source_location>

// Same single-threaded requested-payload convention as population.cpp.
namespace payload {
struct alignas(std::max_align_t) Header {size_t n;};
size_t live{},calls{};
}
void *operator new(size_t n) {
    using namespace payload;
    if(n>SIZE_MAX-sizeof(Header))throw std::bad_alloc();
    auto h=static_cast<Header *>(std::malloc(sizeof(Header)+n));
    if(!h)throw std::bad_alloc();
    h->n=n;live+=n;++calls;
    return h+1;
}
void operator delete(void *p) noexcept {
    if(p) {
        auto h=static_cast<payload::Header *>(p)-1;
        payload::live-=h->n;
        std::free(h);
    }
}
void operator delete(void *p,size_t) noexcept {::operator delete(p);}

namespace {
using namespace clearing;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("hot seam "+std::to_string(at.line()));
}
void near(double a,double b) {check(std::abs(a-b)<1.e-6);}
void rejects(auto operation) {
    try {operation();}catch(const std::invalid_argument &){return;}
    check(false);
}
constexpr Box cube{{0,0,0},{1,1,1}},hot{{0,0,0},{.5,1,1}},
              beam{{0,0,0},{1,.25,.25}},slab{{0,.5,0},{1,1,1}},tip{{0,0,0},{.25,.25,.25}};
constexpr double pulse=11550000;
using Owners=std::array<DomainId,4096>;
void relabel(Owners &owner,DomainId from,DomainId to,Box box) {
    for(int k=0;k<4096;++k) {
        int x=k%16,y=k/16%16,z=k/256;
        if(owner[k]==from && x>=16*box.lo.x && x<16*box.hi.x &&
           y>=16*box.lo.y && y<16*box.hi.y && z>=16*box.lo.z && z<16*box.hi.z)owner[k]=to;
    }
}
// Sixteenth-metre dense cells retain provenance independently of the
// sparse partition, owner transforms and transfer journal.
void audit(const MaterialAssembly &m,const Owners &ids,bool heated=true) {
    std::array<Inventory,5> totals{};
    for(int k=0;k<4096;++k) {
        Vec p{(k%16+.5)/16.,(k/16%16+.5)/16.,(k/256+.5)/16.};
        auto id=ids[k];
        auto &part=m.part(id);
        auto sample=part.body.field().sample(p);
        check(sample && part.fragments.at(sample->value.material).source==0);
        check(sample==part.body.worldSample(part.body.pose().point(p)));
        double delta=heated && k%16<8?10.:0.;
        near(part.body.degrees(sample->value),12.+delta);
        int found=bool(m.solid().body.field().sample(p));
        for(auto &[unused,piece]:m.pieces())found+=bool(piece.body.field().sample(p));
        check(found==1);
        auto &a=totals.at(id-41);
        a.volume+=1./4096;
        a.mass+=3300./4096;
        a.capacity+=2310000./4096;
        a.energy+=2310000.*delta/4096;
    }
    for(unsigned i=0;i<totals.size();++i) {
        auto a=totals[i];
        if(!a.volume){check(!m.pieces().contains(i+41));continue;}
        auto &p=m.part(i+41);
        auto v=p.inventory();
        near(v.volume,a.volume);near(v.mass,a.mass);near(v.capacity,a.capacity);near(v.energy,a.energy);
        check(p.body.snapshot()==m.solid().body.snapshot());
        check(p.body.field().domain==i+41);
    }
    near(m.budget().stored,heated?pulse:0.);
    near(m.budget().residual(),0.);
}

void workshop(MaterialCheckpoint &live,Owners &ids,Rigid site) {
    auto &m=live.material;
    m.cutFrom(41,beam,42);
    relabel(ids,41,42,beam);
    audit(m,ids);
    m.cutFrom(41,slab,43);
    relabel(ids,41,43,slab);
    audit(m,ids);
    auto oldIds=ids;
    auto snap=[&]{return m.solid().body.snapshot();};
    auto revision=snap()->revision();
    std::weak_ptr<const Domains> previous=snap();
    auto prior=live.encode();
    auto n=payload::calls,start=payload::live;
    std::optional<MaterialCheckpoint> held=live;
    auto copies=payload::calls-n;
    auto copyBytes=payload::live-start;
    auto &yesterday=held->material;
    for(auto i:{41,42,43})
        check(yesterday.part(i).body.field().regions.data()==m.part(i).body.field().regions.data());
    auto reject=[&](auto edit) {
        auto current=live.encode();
        auto tree=snap();
        auto addresses=[&]{
            std::array<const void *,8> p{};
            for(unsigned i=0;i<4;++i)if(!i || m.pieces().contains(i+41)) {
                auto &owner=m.part(i+41);
                p[2*i]=owner.body.field().regions.data();
                p[2*i+1]=owner.scene.items.data();
            }
            return p;
        };
        auto before=addresses();
        auto bytes=payload::live;
        rejects(edit);
        check(bytes==payload::live && tree==snap() && before==addresses());
        check(current==live.encode() && prior==held->encode());
        audit(m,ids);audit(yesterday,oldIds);
    };
    std::array<std::pair<DomainId,Rigid>,1> location{{{42,Rigid{site.origin+Vec{0,.5,0}}}}};
    reject([&]{m.placeBatch(revision,location);}); // overlaps the slab
    reject([&]{m.cutFrom(42,tip,44,nullptr,{.domains=3});});
    reject([&]{m.cutFrom(42,tip,44,nullptr,{.stagingBytes=1});});
    reject([&]{m.cutFrom(41,tip,44);}); // already belongs to the beam
    auto shape=m.part(43).scene.items.data();
    auto heat=m.part(43).body.field().regions.data();
    TransferWork work;
    n=payload::calls;
    m.cutFrom(42,tip,44,&work);
    auto editCalls=payload::calls-n;
    relabel(ids,42,44,tip);
    check(snap()->revision()==revision+1 && yesterday.solid().body.snapshot()->revision()==revision);
    check(m.part(43).scene.items.data()==shape && m.part(43).body.field().regions.data()==heat);
    check(yesterday.part(42).body.field().regions.data()!=m.part(42).body.field().regions.data());
    check(snap()->get(43).geometry==previous.lock()->get(43).geometry);
    check(!previous.expired() && work.stagingBytes>0);
    // The placement would be legal on the current publication.
    location[0].second.origin=site.origin+Vec{2,0,0};
    reject([&]{m.placeBatch(revision,location);});
    reject([&]{m.cutFrom(43,{{0,.5,0},{.25,.75,.25}},44);});
    // cutFrom validates identity, support and budget. A workshop also
    // needs a publication guard for an otherwise still valid proposal.
    auto proposal=[](MaterialAssembly &assembly,Revision expected) {
        records::valid(assembly.solid().body.snapshot()->revision()==expected);
        assembly.cutFrom(43,{{0,.5,0},{.25,.75,.25}},45);
    };
    reject([&]{proposal(m,revision);});
    {
        auto control=m;
        proposal(control,revision+1);
        check(control.pieces().contains(45));
    }
    m.placeBatch(revision+1,location);
    audit(m,ids);audit(yesterday,oldIds);
    check(held->encode()==prior);
    auto bytes=payload::live;
    held.reset();
    check(previous.expired() && payload::live<bytes);
    auto reclaimed=bytes-payload::live;
    std::cout<<" revisions "<<revision<<"->"<<revision+1<<" copy/edit allocations "<<copies<<"/"<<editCalls
             <<" copied bytes "<<copyBytes<<" stage bytes "<<work.stagingBytes<<" released "<<reclaimed;
}
void replay(const char *label,SolidGeometry geometry,const save::Bytes &input) {
    Walker w{};
    auto t=Terrain::restore(input,w);
    check(t.checkpoint(w)==input && t.world().regionSeed()==3701);
    auto east=t.uplands->checkpoint();
    t.visit(w,4);
    auto q=t.target(w).value();
    check(q.kind==Rock::copper);
    auto [x,y,z]=q.cell;
    std::cout<<label<<" seam "<<x<<","<<y<<","<<z;
    Rigid pose{{double(x),double(y),double(z)}};
    auto original=t.world().inventory();
    auto centre=pose.point({.5,.5,.5});
    check(t.materialAt(centre)==Rock::copper);
    // Specialise this occupied support with a local thermal field while
    // the surrounding geology stays at its 12 C reference.
    auto ore=Geology::inventory(q.kind,1.);
    MaterialCheckpoint live{MaterialAssembly(geometry,41,pose,
        {{cube,ore.mass,ore.capacity/ore.mass,0,12}},12),0,{}};
    Owners ids;ids.fill(41);
    live.material.advance(41,{1.,pulse,hot,.25});
    audit(live.material,ids);
    for(int k=0;k<4096;++k) {
        auto p=pose.point({(k%16+.5)/16.,(k/16%16+.5)/16.,(k/256+.5)/16.});
        check(t.materialAt(p)==Rock::copper && live.material.solid().body.worldSample(p));
    }
    t.excavate(w);
    check(t.materialAt(centre)==Rock::air);
    auto now=t.world().inventory();
    auto mass=now.mass-original.mass,capacity=now.capacity-original.capacity;
    near(mass,3300.);near(capacity,2310000.);
    near(now.energy-original.energy,12*capacity);
    // The terrain receipt stays frozen while this experiment resolves its
    // single parcel. Its ambient energy is the thermal reference.
    live.application=t.checkpoint(w);
    near(now.energy-original.energy+live.material.budget().stored,ore.energy+pulse);
    workshop(live,ids,pose);
    auto &m=live.material;
    m.place(43,Rigid{pose.origin+Vec{4,0,0}});
    m.place(44,Rigid{pose.origin+Vec{6,0,0}});
    auto saved=live.encode();
    // Leave the original publication alive as the uninterrupted control.
    auto continuous=std::move(live);
    live=MaterialCheckpoint::decode(saved);
    check(saved==live.encode() && live.application==t.checkpoint(w));
    t=Terrain::restore(live.application,w);
    audit(m,ids);
    for(DomainId id:{43,42,44}) {
        m.place(id,pose);
        m.join(id);
        continuous.material.place(id,pose);
        continuous.material.join(id);
        check(continuous.encode()==live.encode());
        relabel(ids,id,41,cube);
        audit(m,ids);
        check(m.highWater()==44 && !m.pieces().contains(id));
        auto before=live.encode();
        rejects([&]{m.cutFrom(41,tip,id);});
        check(live.encode()==before);
    }
    check(m.solid().fragments.size()==1 && m.solid().fragments.front().support==cube);
    // No ambient GEO1 stock entry may silently discard the excess heat.
    m.advance(41,{1.,0,{},0,1.,12.});
    continuous.material.advance(41,{1.,0,{},0,1.,12.});
    check(continuous.encode()==live.encode());
    audit(m,ids,false);
    near(m.budget().exported,pulse);
    t.replace(w);
    check(t.materialAt(centre)==Rock::copper && east==t.uplands->checkpoint());
    near(t.world().inventory().mass,original.mass);
    near(t.world().inventory().energy,original.energy);
    std::cout<<" paired bytes "<<saved.size()<<" passed\n";
}
}
int main(int argc,char **argv) {
    check(argc==1 || argc==3);
    std::cout<<std::unitbuf;
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(w,6);
    replay("control",SolidGeometry::boxes,t.checkpoint(w));
    if(argc==3) {
        replay("grid",SolidGeometry::grid,save::read(argv[1]));
        replay("mesh",SolidGeometry::mesh,save::read(argv[2]));
    } else {
        replay("grid",SolidGeometry::grid,t.checkpoint(w));
        replay("mesh",SolidGeometry::mesh,t.checkpoint(w));
    }
}
