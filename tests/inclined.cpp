#include "rock_passage.hpp"
#include <iostream>
#include <limits>
#include <numbers>
#include <source_location>

namespace {
using namespace spatial;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("inclined bed check at "+std::to_string(at.line()));
}
void near(double a,double b,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<1.e-10*(1.+std::abs(b)),at);
}
void reject(auto attempt) {
    try {attempt();} catch(const std::invalid_argument &){return;}
    check(false);
}

// Reference for a complete owner, including edits. Slice its closed
// boundary in 3D. The closing cap has zero signed volume about a point
// on the clipping plane, so it need not be triangulated.
double above(std::span<const Strata::Face> shell,Vec normal,double level) {
    Vec origin{0,level,0};
    double sum=0.;
    for(auto &face:shell) {
        auto [a,b,c]=face.triangle;
        std::array<Vec,4> polygon;
        unsigned count=0;
        Vec prev=c;
        double before=dot(normal,c)-level;
        for(auto p:{a,b,c}) {
            double after=dot(normal,p)-level;
            if((before>0)!=(after>0))polygon[count++]=prev+(p-prev)*(before/(before-after));
            if(after>0)polygon[count++]=p;
            prev=p;
            before=after;
        }
        for(unsigned i=2;i<count;++i)
            sum+=dot(polygon[0]-origin,cross(polygon[i-1]-origin,polygon[i]-origin))/6.;
    }
    return sum;
}
double worstRetained{},worstCut{};
void verify(const Strata &s,const Strata::Ledger &initial) {
    auto shell=s.surface(true);
    auto &l=s.layout();
    auto kept=s.retained();
    Strata::Ledger oracle{};
    double lower=above(shell,{0,1,0},l.bottom);
    for(unsigned j=0;j<l.beds.size();++j) {
        double upper=j+1<l.beds.size()?above(shell,{-l.dipX,1,-l.dipZ},l.beds[j+1].base):0.;
        oracle[unsigned(l.beds[j].rock)].volume+=lower-upper;
        lower=upper;
    }
    for(unsigned i=1;i<kept.size();++i) {
        auto a=kept[i],b=s.stock()[i],c=initial[i];
        worstRetained=std::max(worstRetained,std::abs(a.volume-oracle[i].volume));
        near(a.volume,oracle[i].volume);
        check(a.volume>=0 && b.volume>=0);
        near(a.volume+b.volume,c.volume);
        near(a.mass+b.mass,c.mass);
        near(a.capacity+b.capacity,c.capacity);
        near(a.energy+b.energy,c.energy);
    }
}

void ramp() {
    // One oblique plane bisects a 32 cubic metre slab. It enters
    // through the bottom at X=-2 and leaves through the top at X=2.
    Strata::Layout l;
    l.x={-4,0,4};l.z={-1,0,1};l.bottom=-2;l.dipX=.5;
    l.nodes.resize(9,{0,0,0,Rock::soil,Rock::soil});
    l.beds={{-2,Rock::granite},{-1,Rock::shale}};
    Strata s(l);
    auto kept=s.retained();
    near(kept[unsigned(Rock::granite)].volume,16.);
    near(kept[unsigned(Rock::shale)].volume,16.);
    check(s.sample({-2,-2,0})==Rock::shale && s.sample({-2+pitch,-2,0})==Rock::granite);
    check(s.sample({3,-2,0})==Rock::granite && s.sample({3,-2-pitch,0})==Rock::unknown);
    check(s.sample({.5,-.75,0})==Rock::shale && s.sample({.5,-.75-pitch,0})==Rock::granite);
    // All three hits lie on one triangle. Its centroid label alone
    // cannot describe both sides of the outcrop.
    for(double x:{1.5,2.,2.5}) {
        auto q=s.first({x,1,.125},{0,-1,0},2.).value();
        check(q.face.rock==(x<2?Rock::shale:Rock::granite));
        near(q.metres,1.);
    }
    check(s.dig(s.revision(),4,Strata::floor,1.5));
    verify(s,kept);
    for(auto r:{Rock::granite,Rock::shale})check(s.stock()[unsigned(r)].volume>0.);

    // A whole slope coincident with the interface exposes the lower bed.
    l.bottom=l.beds.front().base=-5;l.dipZ=.125;
    for(unsigned i=0;i<9;++i) {
        auto &k=l.nodes[i];
        k.ground=k.soffit=k.crest=-1+l.x[i%3]*.5+l.z[i/3]*.125;
    }
    Strata slope(l);
    for(auto face:slope.surface())check(face.rock==Rock::granite);
    check(slope.first({.61,2,.48},{0,-1,0},5.).value().face.rock==Rock::granite);
    near(slope.retained()[unsigned(Rock::shale)].volume,0.);
    l.dipX=1.e6;
    reject([&]{Strata invalid(l);});
    l.dipX=.5;l.beds.clear();
    reject([&]{Strata invalid(l);});
}

// Independent convex volume oracle for a gallery intersecting a hollow
// host. Enumerate feasible triples of boundary planes and sum pyramids
// from an interior point to each ordered face. The fixtures avoid
// repeated bounding planes.
struct Plane {Vec n; double d;}; // dot(n,p) <= d
double convex(std::span<const Plane> walls) {
    std::vector<Vec> vertices;
    for(size_t i=0;i<walls.size();++i)for(size_t j=0;j<i;++j)for(size_t k=0;k<j;++k) {
        auto [a,h]=walls[i];auto [b,q]=walls[j];auto [c,w]=walls[k];
        auto det=dot(a,cross(b,c));
        if(std::abs(det)<1.e-12)continue;
        Vec v=(cross(b,c)*h+cross(c,a)*q+cross(a,b)*w)*(1./det);
        if(std::any_of(walls.begin(),walls.end(),[&](Plane p){return dot(p.n,v)>p.d+1.e-10;}))continue;
        if(std::none_of(vertices.begin(),vertices.end(),[&](Vec p){return length(p-v)<1.e-10;}))
            vertices.push_back(v);
    }
    if(vertices.size()<4)return 0.;
    auto mean=[](const auto &points){
        Vec c{};
        for(auto v:points)c=c+v;
        return c*(1./points.size());
    };
    Vec inside=mean(vertices);
    double volume=0.;
    for(auto [n,d]:walls) {
        std::vector<Vec> face;
        for(auto v:vertices)if(std::abs(dot(n,v)-d)<1.e-10)face.push_back(v);
        if(face.size()<3)continue;
        Vec centre=mean(face),u=face.front()-centre,v=cross(n,u);
        auto angle=[&](Vec p){return std::atan2(dot(p-centre,v),dot(p-centre,u));};
        std::sort(face.begin(),face.end(),[&](Vec a,Vec b){return angle(a)<angle(b);});
        Vec prev=face.back();
        for(auto p:face) {
            volume+=std::abs(dot(centre-inside,cross(prev-centre,p-centre)))/6.;
            prev=p;
        }
    }
    return volume;
}

constexpr Vec centre{4,0,-2};
Strata::Layout chart(bool second,double dx,double dz) {
    Strata::Layout l;
    l.owner=710+second;l.openZ=3;l.bottom=-4;
    l.dipX=dx;l.dipZ=dz;
    for(double x:{-6.,-4.,-2.,0.,1.,3.,4.,6.})l.x.push_back(centre.x+x);
    for(double z:{-4.,-2.5,-1.,0.,1.,2.5,4.})if(second?z>=0:z<=0)l.z.push_back(centre.z+z);
    double shift=dot(centre,{dx,0,dz});
    l.beds={{-4,Rock::granite},{-1.25-shift,Rock::clay},{.875-shift,Rock::shale},
            {1.75-shift,Rock::coal},{2.125-shift,Rock::copper},{3.25-shift,Rock::shale},
            {4.125-shift,Rock::limestone},{4.75-shift,Rock::sand}};
    for(auto z:l.z)for(auto x:l.x) {
        auto u=x-centre.x,v=z-centre.z;
        double f=.875+u/8-v/16,c=2.125+u/16+v/8,t=4.125-u/8+v/8;
        if(std::abs(u)>4)c=t=f;
        l.nodes.push_back({f,c,t,Rock::soil,Rock::soil,1,2});
    }
    return l;
}

void passage(const Strata &s,bool second,double grade,bool web) {
    using Section=RockPassage::Section;
    RockPassage p{centre,3,1,Section::shoulder(2.25,4.5,1.25,5),
                  Section::shoulder(1.5,3.5,.75,2),.5,.75,grade};
    auto cut=p.removed(s,web);
    // Coordinates below are relative to the passage centre. The slit
    // runs through both owners and every part of the gallery footprint.
    auto &l=s.layout();
    Strata::Ledger oracle{};
    for(int side:web?std::vector{0}:std::vector{-1,1}) {
        std::vector<Plane> walls{{{1,0,0},2.*side+1},{{-1,0,0},1-2.*side},
                                 {{0,0,second?-1.:1.},0}};
        if(web) {
            double h=.75-.5*grade;
            walls.push_back({{0,-1,grade},-h});
            walls.push_back({{0,1,-grade},3.5+h});
            for(double sign:{-1.,1.}) {
                walls.push_back({{0,0,sign},1.5+.5*sign});
                walls.push_back({{0,1,sign-grade},4.25+h+.5*sign});
            }
        } else {
            walls.push_back({{0,-1,0},0});
            walls.push_back({{0,1,0},4.5});
            for(double sign:{-1.,1.}) {
                walls.push_back({{0,0,sign},2.25});
                for(int i=0;i<5;++i) {
                    double a=std::numbers::pi*(i+.5)/10;
                    walls.push_back({{0,std::sin(a),sign*std::cos(a)},1.25+3.25*std::sin(a)+std::cos(a)});
                }
            }
        }
        Vec normal{-l.dipX,1,-l.dipZ};
        for(size_t j=0;j<l.beds.size();++j) {
            auto slab=walls;
            if(j)slab.push_back({normal*(-1.),dot(normal,centre)-l.beds[j].base});
            if(j+1<l.beds.size())slab.push_back({normal,l.beds[j+1].base-dot(normal,centre)});
            slab.push_back({{-.125,1,.0625},.875});
            double bottom=convex(slab);
            slab.back()={{.0625,-1,.125},-2.125};
            slab.push_back({{.125,1,-.125},4.125});
            oracle[unsigned(l.beds[j].rock)].volume+=bottom+convex(slab);
        }
    }
    for(unsigned i=1;i<cut.size();++i) {
        worstCut=std::max(worstCut,std::abs(cut[i].volume-oracle[i].volume));
        near(cut[i].volume,oracle[i].volume);
        near(cut[i].mass,Geology::inventory(Rock(i),oracle[i].volume).mass);
    }
}

void route(double dx,double dz) {
    auto layout=chart(false,dx,dz);
    Strata a(layout),b(chart(true,dx,dz));
    auto initial=a.retained();
    verify(a,initial);verify(b,b.retained());
    for(bool second:{false,true}) {
        const auto &s=second?b:a;
        passage(s,second,0,false);
        for(double slope:{-.25,.25})passage(s,second,slope,true);
    }
    // At the seam the inclined bed planes coincide exactly with each
    // exposed boundary. A pick reports the inward solid.
    check(a.sample(centre)==Rock::unknown && b.sample(centre)==Rock::clay);
    auto down=b.first(centre+Vec{0,1,0},{0,-1,0},2.).value();
    auto up=b.first(centre+Vec{0,1,0},{0,1,0},2.).value();
    auto top=b.first(centre+Vec{0,5,0},{0,-1,0},2.).value();
    check(down.face.rock==Rock::clay && up.face.rock==Rock::copper && top.face.rock==Rock::shale);
    check(b.sample(centre+Vec{0,.875,0})==Rock::air);
    check(b.sample(centre+Vec{0,2.125,0})==Rock::copper);
    check(b.sample(centre+Vec{0,4.125,0})==Rock::air);
    check(b.rockAt(centre+Vec{0,.875,0},Rock::soil)==Rock::shale);
    if(dx || dz)check(b.rockAt(.875,Rock::soil)==Rock::unknown);
    const auto before=a.checkpoint(),neighbour=b.checkpoint();
    const Strata reader=Strata::restore(layout,before);
    auto probe=centre+Vec{0,.625,-1};
    for(auto part:{Strata::floor,Strata::top,Strata::ceiling}) {
        auto rev=a.revision();
        check(a.dig(rev,19,part,.75));
        check(!a.dig(rev,19,part,.75));
        check(a.journal().affects(rev,layout.owner,{Channel::geometry}));
        check(!a.journal().affects(rev,b.layout().owner,{Channel::geometry}));
        check(reader.checkpoint()==before && b.checkpoint()==neighbour);
        check(Geology::solid(reader.sample(probe)) && a.sample(probe)==Rock::air);
        verify(a,initial);
    }
    auto saved=a.checkpoint();
    auto copy=Strata::restore(layout,saved);
    check(copy.checkpoint()==saved);
    verify(copy,initial);
    while(!copy.cuts().empty()) {
        check(copy.replace(copy.revision()));
        verify(copy,initial);
    }
    near(Strata::total(copy.stock()).volume,0.);
    for(auto member:{&Strata::Layout::dipX,&Strata::Layout::dipZ}) {
        auto altered=layout;
        altered.*member+=pitch;
        reject([&]{Strata::restore(altered,saved);});
        altered.*member=std::numeric_limits<double>::quiet_NaN();
        reject([&]{Strata invalid(altered);});
    }
}
} // namespace
int main() {
    ramp();
    route(0,0);
    route(.5,-.25);
    route(-.25,.5);
    route(.125,.125);
    route(-.375,-.25);
    std::cout<<"maximum per-material volume error m3, retained "<<worstRetained
             <<", passage "<<worstCut<<'\n';
}
