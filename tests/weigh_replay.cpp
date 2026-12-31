// MAT-08. A detached offcut and its parent share a material frame.
// Only the accepted assemblies own stock. All mass calculations are observations.
#include "compound_mass.hpp"
#include "terrain.hpp"
#include "workshop.hpp"
#include "hearth.hpp"
#include <iomanip>
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing;
using spatial::mechanics::compoundMass;
using spatial::mechanics::CompoundMass;
constexpr DomainId load=4110,offcut=4111;
constexpr Box tool{{.9375,.125,.0625},{1.03125,.2265625,.15625}};
using Recipe=std::array<ThermalMaterial,2>;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("weigh_replay.cpp "+std::to_string(at.line()));
}
template<class F> void reject(F f) {
    try {f();}catch(const std::invalid_argument &){return;}
    check(false);
}
double largest{};
void close(double actual,double expected) {
    double error=std::abs(actual-expected);
    check(error<1.e-10);
    largest=std::max(largest,error);
}
void close(Vec a,Vec b) {for(int i=0;i<3;++i)close(a[i],b[i]);}

// BAY1 and FRG1 both wrap four length-prefixed material checkpoints.
// Recover the authored density, dimensions and initial thermal state.
ThermalMaterial block(const save::Bytes &bytes,unsigned slot,DomainId id) {
    records::Reader r{bytes};
    r.take(4);
    for(unsigned i=0;;++i) {
        auto n=r.take(2);
        auto part=r.take(n[0]+256u*n[1]);
        if(i!=slot)continue;
        auto m=MaterialCheckpoint::decode(part);
        check(m.material.highWater()==id && m.material.definitions().size()==1);
        return m.material.definitions().front();
    }
}
Recipe recipe() {
    auto bay=Workshop{}.encode();
    auto forge=Hearth(true).encode();
    check(Workshop::decode(bay,{}).encode()==bay && Hearth::decode(forge).encode()==forge);
    auto oak=block(bay,0,Workshop::first);
    auto iron=block(forge,2,Hearth::first+2);
    check(oak.density==600 && iron.density==7800);
    // Mount the iron on the upper face, flush with the back of the plank.
    Vec seat{.8125,oak.support.hi.y,0};
    iron.support={iron.support.lo+seat,iron.support.hi+seat};
    return {oak,iron};
}
struct Station {
    Vec origin;
    double yaw,tilt;
    Rigid frame() const {
        return Rigid::rotation({0,1,0},yaw,origin).compose(Rigid::rotation({1,0,0},tilt));
    }
    Vec rotate(Vec v) const {
        double c=std::cos(tilt),s=std::sin(tilt);
        auto y=c*v.y-s*v.z,z=s*v.y+c*v.z;
        return {v.x*std::cos(yaw)+z*std::sin(yaw),y,z*std::cos(yaw)-v.x*std::sin(yaw)};
    }
};
Station weighSite(const Terrain &terrain,bool delivery) {
    const auto &g=terrain.world();
    auto target=g.westView(delivery?2:0).aim;
    int x=int(std::floor(target.x)),z=int(std::floor(target.z));
    int y=g.surface(x,z),top=y;
    Vec ground{x+.5,double(y),z+.5};
    check(Geology::solid(terrain.materialAt(ground-Vec{0,spatial::pitch,0})));
    auto pick=terrain.target(Walker{ground+Vec{0,2,0},0,-std::numbers::pi/2},Terrain::Picking::provider);
    check(pick && pick->cell==Terrain::Cell{x,y-1,z});
    for(int i=-2;i<=2;++i)for(int j=-2;j<=2;++j)top=std::max(top,g.surface(x+i,z+j));
    return {{x+.5,top+1.25,z+.5},delivery?-.73:.41,delivery?.26:-.18};
}

enum class Portion {whole,retained,removed};
// Integrate the original recipe directly. No fragment, engine partition,
// recovered support or measured centre enters the quadrature.
template<class Sample> void integrate(const Recipe &original,Portion which,Sample sample) {
    for(unsigned source=0;source<original.size();++source) {
        auto m=original[source];
        auto box=[&](Box b,double sign) {
            auto size=b.hi-b.lo;
            if(size.x<=0 || size.y<=0 || size.z<=0)return;
            double dv=sign*size.x*size.y*size.z/216;
            constexpr double weight[]{1,4,1};
            for(int i=0;i<3;++i)for(int j=0;j<3;++j)for(int k=0;k<3;++k) {
                auto p=b.lo+Vec{size.x*i,size.y*j,size.z*k}*.5;
                double v=dv*weight[i]*weight[j]*weight[k];
                sample(p,v,v*m.density,source);
            }
        };
        if(which!=Portion::removed)box(m.support,1);
        if(which==Portion::whole)continue;
        auto lo=m.support.lo,hi=m.support.hi;
        Box taken{{std::max(lo.x,tool.lo.x),std::max(lo.y,tool.lo.y),std::max(lo.z,tool.lo.z)},
                  {std::min(hi.x,tool.hi.x),std::min(hi.y,tool.hi.y),std::min(hi.z,tool.hi.z)}};
        box(taken,which==Portion::retained?-1:1);
    }
}
CompoundMass weigh(const MaterialAssembly &stock,const Recipe &original,Portion portion,const Station &where) {
    auto id=portion==Portion::removed?offcut:load;
    const auto &part=stock.part(id);
    auto p=compoundMass(stock,id);
    check(p.id==id && p.revision==part.body.snapshot()->revision());
    Vec first{};
    double kg=0,volume=0;
    std::array<double,2> masses{};
    integrate(original,portion,[&](Vec x,double dv,double dm,unsigned i){
        first=first+x*dm;kg+=dm;volume+=dv;masses[i]+=dm;
    });
    check(masses[0]>0 && masses[1]>0);
    for(unsigned source=0;source<2;++source)close(part.inventory(source).mass,masses[source]);
    auto inventory=part.inventory();
    close(inventory.volume,volume);
    close(inventory.mass,kg);
    close(p.kg,kg);
    Vec centre=first*(1/kg);
    close(p.centre,centre);
    auto &frame=part.body.pose();
    close(frame.point(p.centre),where.origin+where.rotate(centre));
    // Three separate angular velocity probes give all tensor columns,
    // with a second integration in the tilted station's world axes.
    for(Vec axis:{Vec{1,0,0},Vec{0,1,0},Vec{0,0,1}}) {
        Vec local{},world{};
        integrate(original,portion,[&](Vec x,double,double dm,unsigned){
            auto r=x-centre,q=where.rotate(r);
            local=local+cross(r,cross(axis,r))*dm;
            world=world+cross(q,cross(axis,q))*dm;
        });
        close(p.momentum(axis),local);
        close(frame.direction(p.momentum(frame.localDirection(axis))),world);
    }
    // The removed layers share a rectangular footprint. Their local
    // products of inertia vanish even though the world axes are tilted.
    if(portion==Portion::removed)close(Vec{p.xy,p.xz,p.yz},{});
    else check(p.xy!=0 && p.xz!=0 && p.yz!=0);
    return p;
}
void report(const char *name,CompoundMass p) {
    auto vector=[](Vec v){std::cout<<' '<<v.x<<' '<<v.y<<' '<<v.z;};
    std::cout<<name<<" kg "<<p.kg<<" centre";
    vector(p.centre);
    std::cout<<" diagonal";
    vector(p.diagonal);
    std::cout<<" xy/xz/yz";
    vector({p.xy,p.xz,p.yz});
    std::cout<<'\n';
}
void run(const char *label,const save::Bytes &bytes,SolidGeometry kind) {
    largest=0;
    Walker home;
    auto terrain=Terrain::restore(bytes,home);
    check(terrain.checkpoint(home)==bytes);
    auto west=weighSite(terrain,false),east=weighSite(terrain,true);
    check(length(east.origin-west.origin)>1000);
    auto original=recipe();
    MaterialCheckpoint trial{MaterialAssembly(kind,load,west.frame(),
        {original[0],original[1]},0),0,bytes};
    auto &stock=trial.material;
    auto whole=weigh(stock,original,Portion::whole,west);
    auto intact=trial.encode();
    auto reader=stock;
    EditBudget tight;
    tight.fragments=1;
    // A neighbouring tool straddles empty air above the bare timber.
    reject([&]{stock.cut({tool.lo,{1.1875,.25,.21875}},offcut);});
    check(trial.encode()==intact);
    reject([&]{stock.cutFrom(load,tool,offcut,nullptr,tight);});
    check(trial.encode()==intact);
    stock.cut(tool,offcut);
    auto parent=weigh(stock,original,Portion::retained,west);
    auto receipt=weigh(stock,original,Portion::removed,west);
    check(parent.revision==receipt.revision && parent.revision>whole.revision);
    close(parent.kg+receipt.kg,whole.kg);
    close(parent.centre*parent.kg+receipt.centre*receipt.kg,whole.centre*whole.kg);
    auto split=trial.encode();
    auto bad=west.frame();
    bad.origin=bad.point({-.5,-.0625,0});
    reject([&]{stock.place(offcut,bad);});
    check(trial.encode()==split);
    stock.place(offcut,east.frame());
    weigh(stock,original,Portion::removed,east);
    weigh(reader,original,Portion::whole,west);
    auto packed=trial.encode(),broken=packed;
    broken.back()^=1;
    reject([&]{MaterialCheckpoint::decode(broken);});
    auto loaded=MaterialCheckpoint::decode(packed);
    check(loaded.encode()==packed && loaded.application==bytes && loaded.material.geometry()==kind);
    auto site=Terrain::restore(loaded.application,home);
    check(site.checkpoint(home)==bytes);
    auto &again=loaded.material;
    auto a=weigh(again,original,Portion::retained,weighSite(site,false));
    auto b=weigh(again,original,Portion::removed,weighSite(site,true));
    check(a.revision==b.revision && b.revision>receipt.revision);
    auto oak=again.part(offcut).inventory(0).mass,iron=again.part(offcut).inventory(1).mass;
    again.place(offcut,west.frame());
    again.reattach();
    check(again.pieces().empty() && again.highWater()==offcut);
    auto joined=MaterialCheckpoint::decode(loaded.encode());
    auto restored=weigh(joined.material,original,Portion::whole,west);
    check(restored.revision>b.revision);
    close(restored.kg,whole.kg);
    std::cout<<label<<" sites "<<west.origin.x<<' '<<west.origin.y<<' '<<west.origin.z<<" -> "
             <<east.origin.x<<' '<<east.origin.y<<' '<<east.origin.z<<" bytes "<<intact.size()<<' '
             <<packed.size()<<" offcut_oak_iron "<<oak<<' '<<iron<<" max_error "<<largest<<'\n';
    report("whole",whole);report("retained",a);report("offcut",b);
}
}
int main(int argc,char **argv) try {
    check(argc==1 || argc==3);
    std::cout<<std::setprecision(12);
    if(argc==1){
        Terrain t;
        Walker w;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visit(w,4);
        for(auto kind:{SolidGeometry::grid,SolidGeometry::mesh,SolidGeometry::boxes})
            run("fresh",t.checkpoint(w),kind);
    } else {
        run("grid",save::read(argv[1]),SolidGeometry::grid);
        run("mesh",save::read(argv[2]),SolidGeometry::mesh);
    }
} catch(const std::exception &e){
    std::cerr<<e.what()<<'\n';
    return 1;
}
