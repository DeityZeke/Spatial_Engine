#include "uplift_beds.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace formations::atlas;
using F=Facies;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("uplift beds "+std::to_string(at.line()));
}
void sweep(Sampler sample,unsigned seed) {
    double low=115,high=0;
    for(int z=-128;z<=128;z+=4)for(int x=-128;x<=128;x+=2) {
        auto c=sample(x,z,seed);
        double y=0;
        for(auto &b:c.beds) {
            check(b.low==y && b.high>b.low && c.at(b.low)==b.material);
            y=b.high;
        }
        check(y>0 && y<=115 && !c.at(y));
        high=std::max(high,y);low=std::min(low,y);
        if(!z)check(c.beds==sample(x,z,seed).beds);
    }
    check(high-low>25);
}
void outcrop(unsigned seed) {
    for(int sign:{-1,1})for(bool across:{false,true}) {
        unsigned stage=0;
        constexpr F sequence[]{F::granite,F::shale,F::sandstone,F::limestone};
        for(int k=0;k<=100;++k) {
            auto c=dome(across?k*sign:0,across?0:k*sign,seed);
            if(stage<4 && c.beds.back().material==sequence[stage])++stage;
        }
        check(stage==4);
    }
    check(dome(65,0,seed).beds[0].high>dome(0,65,seed).beds[0].high+10.);
}
void faults(unsigned seed) {
    int breaks=0;
    for(int z:{-20,0,20}) {
        auto prev=graben(-128,z,seed);
        for(int x=-127;x<=128;++x) {
            auto c=graben(x,z,seed);
            auto marker=[](const Column &q) {
                check(q.beds[2].material==F::shale && std::abs(q.beds[2].high-q.beds[2].low-3.)<1.e-10);
                return q.beds[2].low;
            };
            double offset=marker(c)-marker(prev),cliff=c.top()-prev.top();
            if(std::abs(offset)>10 || std::abs(cliff)>10) {
                check(std::abs(offset)>10 && std::abs(cliff)>10 && cliff*offset>0);
                ++breaks;
            }
            prev=c;
        }
    }
    check(breaks==12);
    auto floor=graben(0,0,seed);
    check(std::abs(floor.top()-56)<1.e-10 && floor.beds.back().material==F::silt);
    // Every path from the centre must cross this closed rectangle.
    double rim=115,other=115;
    for(int z=-77;z<=77;++z)for(int x=-57;x<=54;++x) {
        if(x!=-57 && x!=54 && std::abs(z)!=77)continue;
        double y=graben(x,z,seed).top();
        rim=std::min(rim,y);
        if(z!=-77 || std::abs(x-10)>18)other=std::min(other,y);
    }
    std::cout<<" rim "<<rim<<" divides "<<other;
    check(rim>floor.top()+7 && other>rim+6);
}
void strait(unsigned seed) {
    // Independent four-connected dry-land flood at two water levels.
    constexpr int n=129;
    std::vector<double> h(n*n);
    for(int j=0;j<n;++j)for(int i=0;i<n;++i)
        h[i+j*n]=island(2*i-128,2*j-128,seed).top();
    int a=35+64*n,b=95+68*n;
    auto linked=[&](double sea) {
        std::vector<bool> reached(n*n);
        std::vector<int> q{a};
        reached[a]=true;
        for(size_t i=0;i<q.size();++i) {
            for(int k:{q[i]-1,q[i]+1,q[i]-n,q[i]+n}) {
                if(k<0 || k>=n*n || std::abs(k%n-q[i]%n)>1 || reached[k] || h[k]<=sea)continue;
                reached[k]=true;q.push_back(k);
            }
        }
        return bool(reached[b]);
    };
    std::cout<<" peaks "<<h[a]<<"/"<<h[b]<<" saddle "<<h[64+64*n];
    check(h[a]>50 && h[b]>50 && linked(27.) && !linked(50.));
    auto vent=island(-58,-3,seed),toe=island(-127,-3,seed);
    std::cout<<" vent/toe "<<vent.beds.size()<<"/"<<toe.beds.size();
    check(vent.beds.size()>20 && toe.beds.size()>3 && toe.beds.size()*2<vent.beds.size());
    for(size_t i=1;i<vent.beds.size();++i)check(vent.beds[i].high-vent.beds[i].low<2.4);
}
void incision(unsigned seed) {
    auto flank=cone(40,-13,seed);
    check(flank.beds.size()>=8);
    for(size_t i=1;i<flank.beds.size();++i)
        check(flank.beds[i].material==(i%2?F::ash:F::lava));
    check(cone(-40,0,seed).beds.front().high>cone(40,0,seed).beds.front().high+20);
    check(cone(-82,0,seed).beds.back().material==F::basalt);
    auto outer=cone(-82,12,seed);
    check(outer.beds.back().material==F::ash && outer.top()>cone(-82,0,seed).top()+5);
    double low=115,high=0;
    for(int i=0;i<100;++i) {
        double a=i*.025;
        double y=cone(14.+36.*std::cos(a),36.*std::sin(a),seed).top();
        low=std::min(low,y);high=std::max(high,y);
    }
    check(high>low+9);
}
void deposits(unsigned seed) {
    double last=115;
    for(int x=-60;x<=100;x+=40) {
        double lip=springs(x,0,seed).top();
        check(lip<last-6 && lip>springs(x-20,0,seed).top()+3);
        // Any downstream route must cross the lip. Compare every metre
        // across it with the path through the axial notch.
        for(int z=-20;z<=20;++z)check(springs(x,z,seed).top()>=lip);
        for(int i=-20;i<=6;++i)check(springs(x+i,0,seed).top()<=lip);
        last=lip;
    }
    double integrated=0,voxels=0;
    for(int z=-40;z<=40;++z)for(int x=-124;x<=113;++x) {
        auto c=springs(x,z,seed);
        for(auto &b:c.beds)if(b.material==F::calcite)integrated+=b.high-b.low;
        for(double y=.125;y<115;y+=.25)if(c.at(y)==F::calcite)voxels+=.25;
    }
    std::cout<<" calcite m3 "<<integrated<<" sampled "<<voxels;
    check(integrated>100000 && std::abs(integrated-voxels)<25);
}
}
int main() {
    std::cout<<std::unitbuf;
    for(unsigned seed:{3701u,7793u,9187u}) {
        std::cout<<seed;
        for(Sampler s:{dome,graben,island,cone,springs})sweep(s,seed);
        outcrop(seed);faults(seed);strait(seed);incision(seed);deposits(seed);
        std::cout<<" passed\n";
    }
}
