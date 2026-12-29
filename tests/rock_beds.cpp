#include "strata.hpp"
#include <iostream>
#include <map>
#include <source_location>

namespace {
using namespace spatial;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("rock bed test at "+std::to_string(at.line()));
}
void near(double a,double b,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<1.e-10*(1.+std::abs(b)),at);
}
void rejected(auto fn) {
    try {fn();}catch(const std::invalid_argument &){return;}
    check(false);
}
// Independent solid oracle. Clip the closed shell to the half-space
// above the bed plane and accumulate signed tetrahedra. A closing cap
// in that plane contributes zero when the origin lies on the plane.
double above(std::span<const Strata::Face> shell,double level) {
    Vec origin{0,level,0};
    double sum=0;
    for(auto &f:shell) {
        auto [a,b,c]=f.triangle;
        std::array<Vec,4> polygon;
        unsigned count=0;
        Vec prev=c;
        for(auto p:{a,b,c}) {
            if((prev.y>level)!=(p.y>level))
                polygon[count++]=prev+(p-prev)*((level-prev.y)/(p.y-prev.y));
            if(p.y>level)polygon[count++]=p;
            prev=p;
        }
        for(unsigned i=2;i<count;++i)
            sum+=dot(polygon[0]-origin,cross(polygon[i-1]-origin,polygon[i]-origin))/6.;
    }
    return sum;
}
void verify(const Strata &s,const Strata::Ledger &initial) {
    auto shell=s.surface(true);
    using Key=std::array<double,3>;
    auto key=[](Vec p){return Key{p.x,p.y,p.z};};
    std::map<std::pair<Key,Key>,unsigned> edges;
    for(auto &f:shell) {
        auto [a,b,c]=f.triangle;
        check(length(cross(b-a,c-a))>0.);
        ++edges[{key(a),key(b)}];
        ++edges[{key(b),key(c)}];
        ++edges[{key(c),key(a)}];
    }
    for(auto &[edge,n]:edges)check(n==1 && edges.contains({edge.second,edge.first}));
    Strata::Ledger oracle{};
    double upper=0.;
    auto &beds=s.layout().beds;
    for(auto it=beds.rbegin();it!=beds.rend();++it) {
        auto lower=above(shell,it->base);
        oracle[unsigned(it->rock)].volume+=lower-upper;
        upper=lower;
    }
    auto kept=s.retained();
    for(unsigned i=1;i<kept.size();++i) {
        auto q=kept[i],r=s.stock()[i],old=initial[i];
        near(q.volume,oracle[i].volume);
        near(q.volume+r.volume,old.volume);
        near(q.mass+r.mass,old.mass);
        near(q.capacity+r.capacity,old.capacity);
        near(q.energy+r.energy,old.energy);
        check(q.volume>=0. && r.volume>=0.);
    }
}
Strata::Layout passage(unsigned region) {
    Strata::Layout site;
    site.owner=120+region;
    site.x={-3,-2,-1,0,1,2,3};
    site.z=region?std::vector<double>{2,3,4}:std::vector<double>{0,1,2};
    site.bottom=-2;
    site.openZ=3;
    site.beds={{-2,Rock::granite},{-.625,Rock::shale},{0,Rock::sand},
               {2.75,Rock::copper},{3.5,Rock::shale},{4.75,Rock::limestone},{5.5,Rock::sandstone}};
    for(double z:site.z)for(double x:site.x) {
        double floor=.25*x-.125*z;
        double gap=std::abs(x)<=1?3.:0.;
        double roof=std::abs(x)<=1?2.5:std::abs(x)==2?1.5:0.;
        site.nodes.push_back({floor,floor+gap,floor+gap+roof,Rock::soil,Rock::soil,1,2});
    }
    return site;
}
void route() {
    auto site=passage(0);
    Strata s(site),next(passage(1));
    auto initial=s.retained();
    verify(s,initial);
    verify(next,next.retained());
    auto unchanged=next.checkpoint();
    check(s.sample({0,1,2})==Rock::unknown && next.sample({0,1,2})==Rock::air);
    check(s.sample({0,3,1.99})==Rock::copper && next.sample({0,3,2})==Rock::copper);
    check(!s.first({0,1,1},{0,0,1},1.) && !next.first({0,1,2},{0,0,1},1.));
    check(s.sample({0,-.625,1})==Rock::shale && s.sample({0,-.625-pitch,1})==Rock::granite);
    // Same face, two depths and a hit on the bed boundary.
    for(double x:{.25,.5,.75}) {
        auto hit=s.first({x,.5,1},{0,-1,0},1.).value();
        check(hit.face.part==Strata::floor);
        check(hit.face.rock==(x<=.5?Rock::shale:Rock::sand));
        check(hit.face.rock==s.sample({x,.5-hit.metres-.00001,1}));
    }
    auto overhead=s.first({0,1,1},{0,1,0},6.).value();
    check(overhead.face.rock==Rock::copper && overhead.face.part==Strata::ceiling);
    auto through=s.first({0,1,1},{0,1,0},6.,[](Vec p){return p.y>4;}).value();
    check(through.face.rock==Rock::limestone && through.face.part==Strata::top);
    check(!s.first({0,1,1},{0,1,0},6.,[](Vec){return false;}));
    check(!s.dig(s.revision(),17,Strata::floor));
    check(!s.dig(s.revision(),10,Strata::ceiling,3));
    check(!s.dig(s.revision()+1,10,Strata::top));
    check(s.checkpoint()==Strata(site).checkpoint());
    for(auto part:{Strata::floor,Strata::ceiling,Strata::top}) {
        auto rev=s.revision();
        check(s.dig(rev,10,part,.875));
        check(s.journal().affects(rev,site.owner,{Channel::geometry}));
        check(!s.journal().affects(rev,next.layout().owner,{Channel::geometry}));
        verify(s,initial);
    }
    auto material=s.stock();
    near(Strata::total(material).volume,2.625);
    for(auto r:{Rock::granite,Rock::shale,Rock::copper,Rock::limestone})
        check(material[unsigned(r)].volume>0.);
    check(s.sample({0,-.75,1})==Rock::air && s.sample({0,3,1})==Rock::air);
    check(next.checkpoint()==unchanged);
    auto saved=s.checkpoint();
    auto copy=Strata::restore(site,saved);
    check(copy.checkpoint()==saved);
    verify(copy,initial);
    while(!copy.cuts().empty()) {
        check(copy.replace(copy.revision()));
        verify(copy,initial);
    }
    near(Strata::total(copy.stock()).volume,0.);
    auto invalid=site;
    invalid.beds[1].base-=pitch;
    rejected([&]{Strata::restore(invalid,saved);});
    invalid=site;invalid.owner++;
    rejected([&]{Strata::restore(invalid,saved);});
    invalid=site;invalid.openZ=1;
    rejected([&]{Strata s(invalid);});
    invalid=site;invalid.openZ=2;
    rejected([&]{Strata s(invalid);});
    invalid=site;invalid.owner=0;
    rejected([&]{Strata s(invalid);});
    invalid=site;invalid.beds.front().base+=pitch;
    rejected([&]{Strata s(invalid);});
    invalid=site;invalid.beds[1].base=invalid.beds.front().base;
    rejected([&]{Strata s(invalid);});
    invalid=site;invalid.beds[1].rock=Rock::air;
    rejected([&]{Strata s(invalid);});
    std::cout<<"two-region crossing, retained m3 "<<Strata::total(s.retained()).volume
             <<", stock m3 "<<Strata::total(material).volume<<'\n';
}
void historical() {
    Strata::Layout flat;
    flat.x=flat.z={-1,0,1};
    flat.bottom=-2;
    flat.nodes.resize(9,{0,0,0,Rock::limestone,Rock::granite,1,2});
    // Fixed version 1 GEO2 payload for a 0.625 m cut at the central knot.
    save::Bytes old{71,69,79,50,1,0,0,0,185,175,219,195,2,0,0,0,0,0,0,0,1,0,0,0,
                    4,0,0,0,0,0,0,0,0,0,0,0,0,0,228,191,21,154,43,206};
    auto s=Strata::restore(flat,old);
    check(s.checkpoint()==old);
    near(s.stock()[unsigned(Rock::limestone)].volume,.625);
    flat.openZ=1;
    rejected([&]{Strata::restore(flat,old);});
    flat.beds={{-2,Rock::coal},{-.5,Rock::shale},{0,Rock::granite}};
    Strata layers(flat);
    auto initial=layers.retained();
    check(layers.dig(1,4,Strata::floor,1.));
    // 1 m deep pyramid, split by a horizontal plane halfway down.
    near(layers.stock()[unsigned(Rock::coal)].volume,.125);
    near(layers.stock()[unsigned(Rock::shale)].volume,.875);
    verify(layers,initial);
}
}
int main() {
    historical();
    route();
}
