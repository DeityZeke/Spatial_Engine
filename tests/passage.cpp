#include "cell_shapes.hpp"
#include "rock_passage.hpp"
#include "basin_site.hpp"
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace spatial;
using Section=RockPassage::Section;
const RockPassage crossing{{-96,0,672},18,1,
                           Section::shoulder(3,6,1.5,5),Section::shoulder(1.5,4,1,2)};
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("passage test at "+std::to_string(at.line()));
}
void near(double a,double b,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<1.e-9*(1.+std::abs(b)),at);
}
void rejected(auto f) {
    try {f();}catch(const std::invalid_argument &){return;}
    check(false);
}
void geometry() {
    constexpr double pi=std::numbers::pi;
    // Compare with the original quarter-round MVX template and its
    // five tangents. Each tangent must support both mirrored shoulders.
    unsigned count=0;
    cellPlanes(5,[&](Vec n,double h){
        double a=(.5+count++)*pi/10;
        near(n.x,std::cos(a));near(n.y,std::sin(a));near(n.z,0.);
        near(h,.5);
        double z=1.5+1.5*std::cos(a),y=4.5+1.5*std::sin(a);
        for(double side:{1.,-1.}) {
            near(crossing.bore.roof(side*z),y);
            near(crossing.bore.roof(side*(z+.001)),y-.001/std::tan(a));
        }
    });
    check(count==5);
    cellPlanes(2,[&](Vec n,double h){
        check(n==Vec{-1,1,0} && h==0.);
        ++count;
    });
    check(count==6);
    for(int i=-30;i<=30;++i) {
        double z=i/20.;
        near(crossing.cut.roof(z),std::min(4.,4.5-std::abs(z)));
    }
    rejected([]{Section::shoulder(2,3,3,2);});
    rejected([]{Section::shoulder(2,3,1,6);});
    auto o=crossing.origin;
    check(!crossing.spans(o+Vec{18.1,0,0}));
    check(!crossing.spans(o+Vec{0,0,3.01}));
    near(crossing.clearance(o,false),0.);
    near(crossing.clearance(o,true),4.);
    near(crossing.clearance(o+Vec{0,0,1.25},true),3.25);
    near(crossing.clearance(o+Vec{0,0,1.51},true),0.);
    near(crossing.clearance(o+Vec{-2,0,0},false),6.);
    check(crossing.inside(o,true) && !crossing.inside(o,false));
    check(!crossing.inside(o+Vec{0,4,0},true));
    check(!crossing.inside(o-Vec{0,pitch,0},true));
}
Strata wall(unsigned region) {
    Strata::Layout s;
    s.x={-120,-111,-98,-96,-91,-72};
    s.z=region?std::vector<double>{672,672.75,674,678}:std::vector<double>{666,670,671.25,672};
    s.owner=region+200;
    s.bottom=-2;
    s.nodes.resize(s.x.size()*s.z.size(),{8,8,8,Rock::soil,Rock::soil});
    s.beds={{-2,Rock::coal},{0,Rock::granite},{2,Rock::shale},
            {3,Rock::copper},{4,Rock::limestone},{6,Rock::sand}};
    return Strata(std::move(s));
}
void volumes() {
    // A circumscribed quarter circle has two half steps between its
    // outer tangencies and the axes, and four full steps. Each pair
    // of tangent triangles contributes r² tan(step / 2).
    constexpr double pi=std::numbers::pi;
    double quarter=2*std::tan(pi/40)+4*std::tan(pi/20);
    double boreArea=6.*6.-2*1.5*1.5*(1.-quarter);
    double openVolume=0;
    for(unsigned i:{0,1}) {
        auto s=wall(i);
        auto baseline=s.checkpoint();
        auto bore=crossing.removed(s,false),cut=crossing.removed(s,true);
        // Each half owns 34 m of bore and 2 m of aperture. The
        // chamfer removes a 1 x 1 triangular corner on this half.
        near(Strata::total(bore).volume,17.*boreArea);
        near(Strata::total(cut).volume,11.);
        near(bore[unsigned(Rock::granite)].volume,204.);
        near(bore[unsigned(Rock::shale)].volume,102.);
        near(bore[unsigned(Rock::copper)].volume,102.);
        near(bore[unsigned(Rock::limestone)].volume,17.*(boreArea-24.));
        near(cut[unsigned(Rock::granite)].volume,6.);
        near(cut[unsigned(Rock::shale)].volume,3.);
        near(cut[unsigned(Rock::copper)].volume,2.);
        near(Strata::total(cut).mass,6*2710.+3*2500.+2*3300.);
        near(Strata::total(cut).energy,12*Strata::total(cut).capacity);
        check(s.checkpoint()==baseline);
        openVolume+=Strata::total(cut).volume;
    }
    near(openVolume,22.);
    std::cout<<"plug m3 "<<openVolume<<" bore m3 "<<boreArea*34.<<'\n';
}
void slopingAperture() {
    // A pre-existing one metre gap follows the sloping floor. The
    // crest rises through the shoulder cut at the opposite end.
    Strata::Layout site;
    site.bottom=-2;
    site.x={-102,-98,-95.75,-94,-90};
    site.z={669,670,671.75,674,675};
    site.beds={{-2,Rock::granite},{2,Rock::shale},{3,Rock::copper}};
    for(double z:site.z)for(double x:site.x) {
        double d=x-crossing.origin.x;
        double f=.5+.125*d;
        bool rim=std::abs(d)>2 || std::abs(z-crossing.origin.z)>2;
        site.nodes.push_back({f,rim?f:f+1.,rim?f:3.+.5*d,Rock::soil,Rock::soil});
    }
    Strata slope(std::move(site));
    auto stock=crossing.removed(slope,true);
    // The gap consumes 6 m³ below 2 m. At 2–3 m the sloping crest
    // omits a wedge of 3/4 m³. Above 3 m it supplies that much, less
    // two triangular shoulders totalling integral(0..1, (.5*x)^2).
    near(stock[unsigned(Rock::granite)].volume,6.);
    near(stock[unsigned(Rock::shale)].volume,5.25);
    near(stock[unsigned(Rock::copper)].volume,2./3.);
    near(Strata::total(stock).volume,12.-1./12.);
}
void visibility() {
    auto left=wall(0),right=wall(1);
    const Vec origin=crossing.origin;
    auto solid=[&](Vec p){
        return Geology::solid((p.z<origin.z?left:right).sample(p));
    };
    auto ray=[&](Vec a,Vec d,bool open,double limit=32.){
        return crossing.first(origin+a,d,limit,open,solid);
    };
    for(double dir:{1.,-1.}) {
        Vec from{-6*dir,1,0},along{dir,0,0};
        near(ray(from,along,false).value(),5.);
        check(!ray(from,along,false,4.99));
        // No internal face survives the opened join at +/-1 m.
        check(!ray(from,along,true,23.9));
        near(ray(from,along,true).value(),24.);
        near(ray({-6*dir,4.25,0},along,true).value(),5.);
        near(ray(from,{dir,0,.4},true).value(),5*std::hypot(1.,.4));
        near(ray(from,{dir,0,.2},true).value(),15*std::hypot(1.,.2));
        near(ray({0,1,0},{0,0,dir},true).value(),1.5);
        check(!ray({0,1,0},{0,0,dir},false));
    }
    near(ray({0,1,1.25},{0,2,0},true).value(),2.25);
    near(ray({0,1,1.25},{0,-1,0},true).value(),1.);
    near(ray({3,1,0},{0,1,0},true).value(),5.);
    // A passage leaving the host rock in open air has no end wall.
    auto shortWall=[&](Vec p){return solid(p) && std::abs(p.x-origin.x)<15;};
    check(!crossing.first(origin+Vec{-6,1,0},{1,0,0},32,true,shortWall));
    rejected([&]{ray({},{},false);});
}
void district() {
    using formations::BasinSite;
    Geology g;
    BasinSite site(g);
    std::array initial{site.retained(0),site.retained(1)};
    auto &p=site.passage;
    auto o=p.origin;
    // The adjoining causeway has a different recipe and spacing. Pin
    // every station on its exit edge and both sides of the basin seam.
    auto gate=formations::causeway(g);
    auto &a=site.regions[0].layout(),&b=site.regions[1].layout();
    check(gate.z.back()==a.z.front() && a.z.back()==b.z.front());
    for(size_t i=0;i<gate.x.size();++i) {
        auto c=site.regions[0].column(gate.x[i],gate.z.back());
        check(c && c->height()==gate.nodes[gate.nodes.size()-gate.x.size()+i].ground);
    }
    for(size_t i=0;i<a.x.size();++i) {
        auto &left=a.nodes[a.nodes.size()-a.x.size()+i],&right=b.nodes[i];
        check(left.ground==right.ground && left.soffit==right.soffit && left.crest==right.crest);
    }
    double minimum=1.e9;
    for(int i=-4000;i<=4000;++i) {
        auto c=site.regions[i<0?0:1].column(o.x,o.z+i*.01);
        check(c.has_value());
        if(c->roof())minimum=std::min(minimum,c->soffit-c->ground);
        check(site.sample({o.x,c->ground+2.4,o.z+i*.01})==Rock::air);
    }
    near(minimum,6.6015625);
    auto knot=[&](unsigned region,double z) {
        auto &l=site.regions[region].layout();
        auto ix=std::find(l.x.begin(),l.x.end(),o.x),iz=std::find(l.z.begin(),l.z.end(),z);
        check(ix!=l.x.end() && iz!=l.z.end());
        return unsigned(ix-l.x.begin()+(iz-l.z.begin())*l.x.size());
    };
    for(unsigned side:{0,1}) {
        double sign=side?1:-1;
        auto &s=site.regions[side];
        auto a=s.column(o.x,o.z+sign*pitch).value();
        check(a.ground+4<a.soffit && a.soffit<o.y && a.crest>o.y+6);
        check(site.sample({o.x,a.ground+2,o.z+sign*pitch})==Rock::air);
        auto web=o+Vec{0,1.75,sign*pitch};
        check(site.sample(web)==Rock::shale);
        check(site.sample(web+Vec{4,0,0})==Rock::air);
        check(site.sample(web+Vec{4,-2,0})==Rock::sandstone);
        check(site.sample(web+Vec{4,4.5,0})==Rock::sandstone);
        auto untouched=site.regions[1-side].checkpoint();
        auto oldBore=Strata::total(p.removed(s,false));
        near(Strata::total(initial[side]).volume+oldBore.volume,Strata::total(s.retained()).volume);
        auto target=knot(side,o.z+sign*6);
        check(!site.protectedKnot(side,target));
        check(s.dig(s.revision(),target,Strata::floor));
        check(site.regions[1-side].checkpoint()==untouched);
        auto newBore=Strata::total(p.removed(s,false));
        near(newBore.volume,oldBore.volume);near(newBore.mass,oldBore.mass);
        near(Strata::total(p.removed(s,true)).volume,11.);
    }
    Vec west=o+Vec{-4,2,0},middle=o+Vec{0,2,0};
    auto block=site.checkpoint();
    formations::BasinRead old(site);
    old.admit(g,1);
    check(site.toggle(west,{}));
    check(old.sample(middle)==Rock::sandstone);
    for(unsigned first:{0,1}) {
        formations::BasinRead view(site);
        auto p=[&](unsigned i){return o+Vec{0,2,i?.5:-.5};};
        auto pit=[&](unsigned i) {
            auto q=o+Vec{0,0,i?6.:-6.};
            q.y=site.regions[i].column(q.x,q.z)->ground+.15;
            return q;
        };
        check(view.decodedBytes()==0 && view.sample(middle)==Rock::unknown);
        view.admit(g,first);
        check(view.sample(p(first))==Rock::air && view.sample(p(1-first))==Rock::unknown);
        check(view.sample(middle)==(first?Rock::air:Rock::unknown));
        auto bytes=view.decodedBytes();
        view.admit(g,1-first);
        check(view.decodedBytes()>bytes && view.sample(middle)==Rock::air);
        view.retire(first);
        check(view.sample(p(first))==Rock::unknown && view.sample(p(1-first))==Rock::air);
        view.admit(g,first);
        for(unsigned i:{0,1}) {
            check(view.sample(pit(i))==Rock::air);
            check(view.sample(pit(i)-Vec{0,.25,0})==Rock::clay);
        }
        rejected([&]{view.admit(Geology(4000,384,667),first);});
        check(view.sample(pit(first))==Rock::air);
    }
    for(int i=-48;i<=48;++i)check(site.sample(middle+Vec{i*.25,0,0})==Rock::air);
    auto receipt=site.stock();
    for(unsigned side:{0,1}) {
        auto after=site.retained(side);
        auto &local=site.regions[side].stock();
        for(unsigned j=1;j<receipt.size();++j) {
            auto &before=initial[side][j];
            near(before.volume,after[j].volume+local[j].volume+.5*receipt[j].volume);
            near(before.mass,after[j].mass+local[j].mass+.5*receipt[j].mass);
            near(before.energy,after[j].energy+local[j].energy+.5*receipt[j].energy);
        }
    }
    near(receipt[unsigned(Rock::limestone)].volume,3.75);
    near(receipt[unsigned(Rock::shale)].volume,1.5);
    near(receipt[unsigned(Rock::sandstone)].volume,16.75);
    near(Strata::total(receipt).mass,52360.);
    auto open=site.checkpoint();
    check(!site.toggle(middle,{}) && !site.toggle(west,middle));
    check(site.checkpoint()==open);
    for(bool reverse:{false,true}) {
        auto replay=BasinSite::restore(g,open,reverse);
        check(replay.checkpoint()==open && replay.sample(middle)==Rock::air);
        near(replay.receipt().mass,52360.);
        check(replay.toggle(west,{}) && replay.sample(middle)==Rock::sandstone);
        check(!replay.open() && Strata::total(replay.stock()).volume==0.);
        near(replay.receipt().mass,0.);
        check(replay.toggle(west,{}));
        near(replay.receipt().mass,52360.);
        auto closed=BasinSite::restore(g,block,reverse);
        for(unsigned side:{0,1})check(replay.regions[side].checkpoint()==closed.regions[side].checkpoint());
    }
    // Forge an otherwise valid chart edit in the protected passage.
    auto protectedId=knot(0,o.z-1);
    check(site.protectedKnot(0,protectedId));
    check(site.regions[0].dig(site.regions[0].revision(),protectedId,Strata::floor));
    rejected([&]{BasinSite::restore(g,site.checkpoint());});
}
}
int main() {
    geometry();
    volumes();
    slopingAperture();
    visibility();
    district();
}
