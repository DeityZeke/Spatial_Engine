#include "landscape.hpp"
#include <iostream>
#include <random>
#include <set>
#include <source_location>

namespace {
using namespace spatial;
using L=formations::Landscape;
using P=formations::LandscapePlan;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Regional landscape at "+std::to_string(at.line()));
}
template<class F>void reject(F f) {
    try { f(); }catch(const std::invalid_argument &){return;}
    check(false);
}
void schedule(const Geology &g,const L &sheet) {
    // Reconstruct every tile in an unrelated order. Includes both copies
    // of every shared edge and all four participants at internal corners.
    std::vector<int> ids;
    for(int i=0;i<L::across*L::across;++i)ids.push_back(i);
    std::shuffle(ids.begin(),ids.end(),std::mt19937(1043));
    P plan(g.seed());
    std::set<unsigned> addresses;
    std::array<unsigned,P::forms> counts{};
    for(auto &f:plan.features()) {
        check(addresses.insert(f.address).second);
        ++counts[f.form];
    }
    for(auto v:counts)check(v>0);
    for(int id:ids) {
        int a=id%L::across,b=id/L::across;
        auto tile=plan.generate(g,a,b);
        // Independent full population scan challenges the tile shortlist.
        if(g.seed()==Geology::defaultSeed)check(tile==plan.generate(g,a,b,false));
        for(int j=0;j<=L::tile;++j)for(int i=0;i<=L::tile;++i)
            check(tile[j*(L::tile+1)+i]==sheet.station(a*L::tile+i,b*L::tile+j));
    }
    reject([&]{plan.generate(g,L::across,0);});
    reject([&]{plan.generate(Geology(4000,384,g.seed()+1),0,0);});
    reject([&]{sheet.rock(-1,1);});
    reject([&]{sheet.height(L::n,0);});
    check(*sheet.regionName(319.,801.)==0);
}

void physical(const Geology &g,const L &s) {
    double cover=0,low=1e10,high=-1e10;
    std::array<int,6> areas{};
    for(int j=0;j<L::n;++j)for(int i=0;i<L::n;++i) {
        int x=L::x0+L::pitch*i,z=L::z0+L::pitch*j;
        double y=s.height(i,j);
        check(y>-384. && y<560. && std::round(y*16)==y*16);
        high=std::max(high,y);
        low=std::min(low,y);
        if(!i || !j || i==L::n-1 || j==L::n-1)
            check(std::abs(y-g.relief(x,z))<=1./32.);
        if(i==L::n-1 || j==L::n-1)continue;
        ++areas.at(s.station(i,j).province);
        auto m=s.rock(i,j);
        check(Geology::solid(m));
        // For the six vertices of the two corresponding triangles
        // the second layer begins exactly four metres lower. Their
        // signed volume difference must equal projected area × depth.
        double other=s.height(i+1,j+1);
        for(auto h:{s.height(i+1,j),s.height(i,j+1)}) {
            double v=((y+h+other)-((y-4)+(h-4)+(other-4)))*L::pitch*L::pitch/6.;
            cover+=Geology::inventory(m,v).volume;
        }
        if(x>=960 && x<1216 && z>=1024 && z<1280)check(m==Rock::soil);
    }
    check(cover==4.*L::edge*L::edge);
    for(auto area:areas)check(area>600);
    check(high-low>200.);
    std::cout<<"Exterior range "<<low<<" to "<<high<<" m, cover "<<cover<<" m3\n";
}
void valleys(const L &s) {
    // Independent grade control. Track the expected low gravel bed
    // through two or more adjacent stations in each row. Those
    // rows must share a vertical edge in projection across each step.
    int last=-1;
    double previous=1e10;
    int drops=0;
    double first=0.;
    for(int j=37;j<L::n-37;++j) {
        int z=L::z0+j*L::pitch;
        double expected=std::round(16.*(92.-.026*(z-1152.)))/16.;
        int a=-1,b=-1;
        for(int i=0;i<L::n;++i) {
            if(s.station(i,j).province!=L::wash)continue;
            if(s.height(i,j)!=expected)continue;
            if(a<0)a=i;else check(i==b+1);
            b=i;
            check(s.rock(i,j)==Rock::gravel);
        }
        check(a>=0 && b>a && expected<previous);
        if(last>=0)check(std::abs(a-last)<=1);
        if(!drops)first=expected;
        previous=expected;last=a;
        ++drops;
    }
    check(drops==311 && first-previous>32.);
    int crests=0,troughs=0;
    double prior=0.;
    bool above=false;
    // Across the mountain belt check several independent high reaches
    // and intervening low passes. Use 32 m samples along the trend.
    for(int j=48;j<350;j+=8) {
        double summit=0.;
        for(int i=20;i<119;++i)
            if(s.station(i,j).province==L::crests)summit=std::max(summit,s.height(i,j));
        if(summit>prior && !above)++troughs;
        if(summit<prior && above)++crests;
        above=summit>prior;
        prior=summit;
    }
    check(30.<prior && crests>4 && troughs>4);
}

void controls(const Geology &g,const L &s) {
    P full(g.seed());
    for(auto percent:{0u,25u,50u}) {
        P sparse(g.seed(),P::accepted,percent);
        check(sparse.features().size()<full.features().size());
        for(auto &p:sparse.features()) {
            auto where=std::find_if(full.features().begin(),full.features().end(),
                                  [&](auto &q){return p.address==q.address;});
            check(where!=full.features().end());
            check(where->form==p.form && where->x==p.x && where->z==p.z && where->rise==p.rise);
        }
    }
    reject([&]{P bad(g.seed(),P::accepted,101);});
    // Pressure trials inside the protected survey are independent of
    // the roughness experiment outside. Compare every boundary station.
    L control(g,P(g.seed(),P::Profile::rough));
    for(int j=168;j<=216;++j)for(int i=168;i<=216;++i)
        check(s.station(i,j)==control.station(i,j));
}
} // namespace

int main() {
    Geology g;
    L s(g);
    schedule(g,s);
    physical(g,s);
    valleys(s);
    controls(g,s);
    auto other=Geology(4000,384,9201);
    L alt(other);
    schedule(other,alt);
    physical(other,alt);
    valleys(alt);
    int different=0;
    for(int j=0;j<L::n;++j)for(int i=0;i<L::n;++i)
        different+=(s.station(i,j)!=alt.station(i,j));
    check(different>L::count/2);
}
