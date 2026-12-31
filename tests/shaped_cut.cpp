#include "basin_view.hpp"
#include "sculpt.hpp"
#include <iostream>
#include <iomanip>
#include <source_location>

namespace {
using namespace clearing;
using C=formations::Chamber;
using W=formations::ChamberWater;
using Packet=std::vector<uint32_t>;
constexpr Box face{{-106,-4.5625,629},{-105.5,-4.0625,629.5}};
constexpr Box neighbour{{-105.5,-5.5,629},{-105.,-3.5,629.5}};
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("shaped_cut.cpp "+std::to_string(loc.line()));
}
void near(double a,double b,double tolerance=1.e-9,std::source_location loc=std::source_location::current()) {
    check(std::abs(a-b)<tolerance,loc);
}

// Survey material is authoritative. Reconstruct the physical interfaces
// and integrate oriented facets independently of excavation receipts.
struct Surface {
    std::vector<Vec> vertices;
    std::vector<unsigned> labels;
    std::array<double,unsigned(Rock::unknown)> volume{};
    double area{};
    bool operator==(const Surface &) const=default;
    double hit(Vec origin) const {
        Scene scene;
        for(size_t i=0;i<vertices.size();i+=3)
            scene.items.push_back({unsigned(i/3+1),Triangle{vertices[i],vertices[i+1],vertices[i+2]},0});
        auto first=scene.first(origin,{0,0,1},14.);
        check(first.complete && first.closestKnown.has_value());
        return first.closestKnown->metres;
    }
};
Surface read(const Terrain &t,Box b) {
    auto r=t.basin()->space(b);
    check(r.known() && r.stamp.edits==t.basin()->generation());
    Surface out;
    for(auto &s:r.solids) {
        sculpt::Metrics m;
        for(auto &f:s.poly.faces) {
            auto &v=f.vertices;
            for(size_t i=2;i<v.size();++i)
                m.add({v[0]-b.lo,v[i-1]-b.lo,v[i]-b.lo});
        }
        check(m.volume>0 && length(m.closure)<1.e-10);
        out.volume.at(s.material)+=m.volume;
    }
    SpaceGraph graph({&r,1});
    check(graph.known());
    for(auto &wall:graph.walls) {
        auto &v=wall.face.vertices;
        for(size_t i=2;i<v.size();++i) {
            auto n=cross(v[i-1]-v[0],v[i]-v[0]);
            if(length(n)<1.e-12)continue;
            check(dot(n,wall.face.normal)>0.);
            out.vertices.insert(out.vertices.end(),{v[0],v[i-1],v[i]});
            out.labels.push_back(wall.material);
            out.area+=length(n)*.5;
        }
    }
    return out;
}
double receipt(const Terrain &t,size_t i,const Surface &prior,const Surface &next) {
    auto got=t.basin()->strokeReceipt(i);
    double kg=0;
    for(unsigned k=1;k<got.size();++k) {
        double v=prior.volume[k]-next.volume[k];
        near(got[k].volume,v);
        auto ref=Geology::inventory(Rock(k),std::max(0.,v));
        near(got[k].mass,ref.mass,1.e-7);near(got[k].energy,ref.energy,.001);
        kg+=ref.mass;
    }
    return kg;
}
Packet project(Terrain &t,size_t *bytes=nullptr) {
    size_t count=0;
    packBasin(t,[&](unsigned,auto words){count+=words.size_bytes();});
    t.fullBasin=t.dirtyChips=t.dirtyProfile=false;
    if(bytes)*bytes=count;
    return t.basinWords;
}

// Decode the published survey cut words independently of the provider's
// support queries. Probe both sides of each local YZ diagonal.
void comparePacket(const Terrain &t,const Packet &words,Box box) {
    check(words.size()>=120 && words[113]+4*words[112]<=words.size());
    for(int i=0;i<16;++i)for(int j=0;j<16;++j)for(int k=0;k<16;++k)for(double f:{.25,.75}) {
        Vec p=box.lo+Vec{(i+.5)/32.,(j+f)/32.,(k+1.-f)/32.};
        Rock observed=t.basin()->regions[0].sample(p);
        for(unsigned index=0;index<words[112];++index) {
            auto at=words[113]+4*index;
            auto extent=words[at+3];
            Vec q=p-Vec{std::bit_cast<float>(words[at]),std::bit_cast<float>(words[at+1]),
                        std::bit_cast<float>(words[at+2])};
            bool hit=true;
            for(int axis=0;axis<3;++axis)
                hit&=q[axis]>=0. && q[axis]<double((extent>>(7*axis))&127)/128.;
            if(hit && (!(extent&(1u<<21)) || q.y>=q.z))observed=Rock::air;
        }
        check(t.materialAt(p)==observed);
    }
}
void restore(Terrain &t,Walker &w) {
    auto file=t.checkpoint(w);
    t=Terrain::restore(file,w);
    check(t.checkpoint(w)==file && t.basin());
}
void impact(const Terrain &t,Walker eye,const Surface &s,double metres) {
    check(!t.section);
    near(s.hit(eye.eye),metres);
    auto hit=t.target(eye);
    check(hit.has_value());near(hit->metres,metres);
    auto start=eye.eye;
    t.move(eye,1,0,0,metres-pitch);
    near(eye.eye.z-start.z,metres-pitch);
    auto prior=eye.eye;
    t.move(eye,1,0,0,2*pitch);
    check(eye.eye==prior && t.materialAt(prior)==Rock::air &&
          Geology::solid(t.materialAt(prior+Vec{0,0,2*pitch})));
}
void ramp(const Terrain &source,Walker eye) {
    auto s=read(source,C::tool);
    near(s.area,.25*std::sqrt(2.));
    auto view=source;
    view.toggleSection(eye);
    check(!view.section && C::room.contains(eye.eye));
    view.move(eye,1,0,0,1.8);
    check(C::tool.contains(eye.eye));
    eye.yaw=eye.pitch=0.;
    impact(view,eye,s,C::tool.lo.z+(eye.eye.y-C::sill)-eye.eye.z);
    for(double h:{.125,.25,.375}) {
        eye.eye={-106.25,C::sill+h,630.5625};
        impact(view,eye,s,h-.0625);
    }
}

// Until the shaft reaches the sill, each strip drains freely. Integrate
// width(h)*sqrt(2g*(head-h)) analytically. Advance the independent
// one-state mass balance at 600 Hz with midpoint integration.
double rate(double donor,bool slope) {
    double excess=donor*.001-4.;
    double h=slope?2*excess/(4.+std::sqrt(16.+.5*excess)):excess/4.125;
    check(h>0 && h<.5);
    return .43*std::sqrt(2.*9.81)*std::pow(h,1.5)*(slope?4.*h/15.:1./3.);
}
double reference(bool slope) {
    double kg=5000.;
    for(int i=0;i<1200;++i) {
        double half=kg-500.*rate(kg,slope)/600.;
        kg-=1000.*rate(half,slope)/600.;
    }
    return 5000.-kg;
}
double channel(const save::Bytes &sealed,bool slope,const Surface &landmark,double priorKg) {
    Walker w{};
    auto t=Terrain::restore(sealed,w);
    check(t.survey && t.flood() && t.section && t.basin());
    auto before=read(t,C::tool);
    auto base=project(t);
    comparePacket(t,base,C::tool);
    size_t i=t.basin()->scars().size();
    double stock=Strata::total(t.basin()->chips()).mass;
    t.wedgeChisel=slope;
    t.excavate(w);
    check(t.basin()->scars().size()==i+1 && t.basin()->scars().back()==C::tool);
    auto after=read(t,C::tool);
    double kg=receipt(t,i,before,after);
    near(kg,slope?103.125:206.25);
    auto packet=project(t);
    check(packet!=base && t.flood()->current(*t.basin()));
    auto audit=[&] {
        comparePacket(t,packet,C::tool);comparePacket(t,packet,face);
        near(Strata::total(t.basin()->strokeReceipt(0)).mass,priorKg);
        auto &wet=*t.flood();
        auto &s=wet.state();
        check(t.survey && t.survey->reading && t.survey->reading->path.connected);
        near(t.survey->reading->area,slope?.125:.25);
        near(t.survey->reading->below,slope?.03125:.125);
        near(s.pools[0].kg+s.pools[1].kg,5000.);
        near(s.reserve.kg,4000.);
        near(s.reserve.joules+s.pools[0].joules+s.pools[1].joules,W::energy,.001);
        near(Strata::total(t.basin()->chips()).mass-stock,kg);
        near(receipt(t,i,before,after),kg);
        check(wet.level(1)<C::sill && s.pools[1].kg<250.);
        near(wet.discharge(),rate(s.pools[0].kg,slope));
        check(read(t,face)==landmark && read(t,C::tool)==after);
        if(slope)ramp(t,w);
    };
    audit();
    for(int k=0;k<37;++k)t.advance(true);
    auto direct=t;
    auto camera=w;
    restore(t,w);
    check(project(t)==packet);audit();
    for(int k=37;k<120;++k){t.advance(true);direct.advance(true);}
    check(t.checkpoint(w)==direct.checkpoint(camera));
    audit();
    double spill=t.flood()->state().pools[1].kg;
    near(spill,reference(slope),.001);
    std::cout<<(slope?" ramp_kg=":" box_kg=")<<spill<<" ref="<<reference(slope);
    t.replace(w);
    check(t.basin()->scars().size()==i && !t.survey->reading->path.connected);
    check(project(t)==base && read(t,C::tool)==before);
    near(Strata::total(t.basin()->chips()).mass,stock);
    for(int k=0;k<60;++k)t.advance(true);
    near(t.flood()->state().pools[1].kg,spill);
    return spill;
}
void replay(const char *name,const save::Bytes &input) {
    Walker w{};
    auto t=Terrain::restore(input,w);
    check(t.checkpoint(w)==input && t.paused);
    t.visit(w,49);
    auto surface=read(t,face),nearby=read(t,neighbour);
    check(surface.area>0 && nearby.area>0);
    auto pristine=project(t);
    comparePacket(t,pristine,face);
    t.wedgeChisel=true;
    check(t.aimedCell(w,t.target(w))==face);
    t.excavate(w);
    check(t.basin()->scars().size()==1 && t.basin()->wedgeAt(0));
    auto landmark=read(t,face);
    double kg=receipt(t,0,surface,landmark);
    check(kg>0 && surface!=landmark && nearby==read(t,neighbour));
    auto contact=629+(w.eye.y+4.5625)-w.eye.z;
    impact(t,w,landmark,contact);
    size_t bytes=0;
    auto image=project(t,&bytes);
    comparePacket(t,image,face);
    check(image!=pristine && image[112]==1 && bytes==48);
    restore(t,w);
    check(project(t)==image && read(t,face)==landmark && read(t,neighbour)==nearby);
    comparePacket(t,image,face);
    near(receipt(t,0,surface,landmark),kg);
    impact(t,w,landmark,contact);
    auto undo=t;
    auto other=w;
    undo.replace(other);
    check(project(undo)==pristine && read(undo,face)==surface);
    near(Strata::total(undo.basin()->chips()).mass,0.);
    t.visitChamber(w);
    t.charge(5000.);
    check(t.flood() && t.survey && !t.survey->reading->path.connected);
    auto sealed=t.checkpoint(w);
    for(int i=0;i<120;++i)t.advance(true);
    check(!t.flood()->state().pools[1].kg);
    std::cout<<std::setprecision(10)<<name<<" landmark_kg="<<kg<<" area_m2="<<surface.area<<"->"<<landmark.area;
    auto first=channel(sealed,true,landmark,kg);
    auto second=channel(sealed,false,landmark,kg);
    check(first>0. && second>first);
    std::cout<<'\n';
}
}
int main(int argc,char **argv) {
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visit(w,49);t.paused=true;
    replay("generated",t.checkpoint(w));
    for(int i=1;i<argc;++i)replay(argv[i],save::read(argv[i]));
}
