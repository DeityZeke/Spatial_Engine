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
    std::array<int,std::size(L::regionNames)> areas{};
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

void retirement(const L &s) {
    std::vector<std::uint32_t> words(L::count);
    for(int j=0;j<L::n;++j)for(int i=0;i<L::n;++i) {
        // Throw away all live edit data, even if every edited height
        // would differ. Within the tarn window overwrite both labels.
        unsigned k=j*L::n+i;
        unsigned overlay=(k%65)<<24;
        if(L::wetStation(i,j))overlay|=(k%16)<<20;
        check((s.cacheWord(i,j)&overlay)==0);
        words[k]=s.cacheWord(i,j)|overlay;
    }
    auto copy=L::readmit(words);
    for(int j=0;j<L::n;++j)for(int i=0;i<L::n;++i)
        check(copy.station(i,j)==s.station(i,j));
    reject([&]{L::readmit(std::span(words).subspan(1));});
    auto head=words[0];
    words[0]=head|(15u<<20);
    reject([&]{L::readmit(words);});
    words[0]=head&~(15u<<16);
    reject([&]{L::readmit(words);});
}

void unchanged(const Geology &g,const L &s) {
    L old(g,false);
    retirement(old);
    P prior(g.seed(),P::Profile::tempered);
    unsigned long long digest=0;
    for(int n=0;n<L::across*L::across;++n) {
        int id=(n*37+67)%(L::across*L::across);
        auto tile=prior.generate(g,id%L::across,id/L::across);
        unsigned long long part=0;
        for(auto v:tile)part=33*part+std::uint16_t(v.elevation)+65536u*unsigned(v.cover)+1048576u*unsigned(v.province);
        digest=digest*31+part;
    }
    // Archived WQ2 all/144 measurement for seed 3701.
    if(g.seed()==Geology::defaultSeed)check(digest==2233566659212518948ULL);
    for(int j=0;j<L::n;++j)for(int i=0;i<L::n;++i) {
        int x=L::x0+4*i,z=L::z0+4*j;
        auto before=old.station(i,j);
        if((x>=816 && x<=908 && z>=924 && z<=1060) ||
           L::wetStation(i,j) || before.province==L::lakes || before.province==L::wash ||
           before.province==L::crests || before.province==L::foothills)
            check(before==s.station(i,j));
    }
}

// A threshold on a triangular surface has the same connectivity as
// its vertices on that side of the threshold. A component touching
// the measurement boundary could continue elsewhere. Omit it.
unsigned enclosed(const L &s,int x0,int x1,int z0,int z1,double stage,bool above) {
    using Point=std::pair<int,int>;
    std::set<Point> open;
    for(int z=z0;z<=z1;z+=4)for(int x=x0;x<=x1;x+=4) {
        double h=s.height((x-L::x0)/4,(z-L::z0)/4);
        if(above?h>stage:h<stage)open.emplace(x,z);
    }
    unsigned components=0;
    while(!open.empty()) {
        std::vector<Point> pending{*open.begin()};
        open.erase(open.begin());
        bool edge=false;
        for(size_t k=0;k<pending.size();++k) {
            auto [x,z]=pending[k];
            edge|=x==x0 || x==x1 || z==z0 || z==z1;
            for(auto [dx,dz]:{Point{-4,-4},{-4,0},{0,-4},{0,4},{4,0},{4,4}})
                if(open.erase({x+dx,z+dz}))pending.emplace_back(x+dx,z+dz);
        }
        components+=!edge && pending.size()>=3;
    }
    return components;
}
void profiles(const L &s) {
    auto high=enclosed(s,1020,1348,1336,1600,89.,true);
    auto pockets=enclosed(s,1020,1272,792,888,114.,false);
    auto bowl=enclosed(s,1000,1360,1324,1616,89.,false);
    std::cout<<"Interior rises "<<high<<"   kettle floors "<<pockets<<"   bowls "<<bowl<<'\n';
    check(high>=8 && pockets>=2 && bowl==1);
    // Along a fixed probe line compare crest and flank relief over
    // 12 m on each side, irrespective of placement order or spacing.
    auto height=[&](int x,int z){return s.height((x-L::x0)/4,(z-L::z0)/4);};
    // Independent projected bounds. Even if every partially crossed
    // triangle at 88 m were full, the wholly lower faces at 88.25 m
    // alone must cover at least four times as much ground.
    int touched=0,full=0;
    for(int z=1324;z<1616;z+=4)for(int x=1000;x<1360;x+=4) {
        auto low=height(x,z),high=height(x+4,z+4);
        for(double mid:{height(x+4,z),height(x,z+4)}) {
            if(std::min({low,high,mid})<88.)touched+=8;
            if(std::max({low,high,mid})<88.25)full+=8;
        }
    }
    check(touched>0 && full>4*touched);
    int crests=0,asymmetric=0;
    for(int x=1460;x<1696;x+=4) {
        double h=height(x,1640);
        if(h<height(x-4,1640) || h<=height(x+4,1640))continue;
        double up=h-height(x-12,1640),down=h-height(x+12,1640);
        if(std::min(up,down)<1.)continue;
        ++crests;
        asymmetric+=down>up;
        check(s.rock((x-L::x0)/4,(1640-L::z0)/4)==Rock::sand);
    }
    std::cout<<"Crests "<<crests<<"   steep lee "<<asymmetric<<'\n';
    check(crests>=5 && asymmetric>=5);
}
} // namespace

int main() {
    Geology g;
    L s(g);
    schedule(g,s);
    physical(g,s);
    valleys(s);
    controls(g,s);
    retirement(s);
    unchanged(g,s);
    profiles(s);
    auto other=Geology(4000,384,9201);
    L alt(other);
    schedule(other,alt);
    physical(other,alt);
    valleys(alt);
    retirement(alt);
    unchanged(other,alt);
    int different=0;
    for(int j=0;j<L::n;++j)for(int i=0;i<L::n;++i)
        different+=(s.station(i,j)!=alt.station(i,j));
    check(different>L::count/2);
}
