#include "frozen_beds.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace formations::atlas;
using enum Facies;

void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok)throw std::runtime_error("frozen_beds.cpp "+std::to_string(p.line()));
}
std::optional<Layer> find(const Column &c,Facies material) {
    for(auto b:c.beds)if(b.material==material)return b;
    return {};
}
double thickness(const Column &c,Facies material) {
    double h=0.;
    for(auto b:c.beds)if(b.material==material)h+=b.high-b.low;
    return h;
}
void survey(Sampler sample,unsigned seed) {
    unsigned gaps=0;
    for(int z=-128;z<=128;++z)for(int x=-128;x<=128;++x) {
        auto c=sample(x,z,seed);
        check(c.top()>0 && c.top()<=115 && !c.at(-.01) && !c.at(c.top()));
        check(c.beds.front().low==0.);
        double prior=0;
        for(auto b:c.beds) {
            check(b.low>=prior && b.high>b.low && b.high<=115);
            check(c.at(b.low)==b.material && c.at((b.low+b.high)*.5)==b.material);
            if(prior<b.low) {
                ++gaps;
                check(sample==glacier && b.material==ice && !c.at((prior+b.low)*.5));
                check(c.at(prior-.0001)==gravel);
            }
            prior=b.high;
        }
        if((x%31)==0 && (z%7)==0)check(sample(x,z,seed).beds==c.beds);
    }
    check(sample==glacier?gaps>100:!gaps);
}
void debris(unsigned seed) {
    // IC-09. Count separate boulders in section and follow an ideal
    // vertical core through the transported block and its local support.
    bool block=false;
    int groups=0;
    for(int i=0;i<256;++i) {
        auto c=talus(64+i*.25,0,seed);
        bool here=bool(find(c,granite));
        groups+=here && !block;
        block=here;
    }
    check(groups==3);
    auto summit=talus(98,0,seed);
    auto stone=find(summit,granite).value();
    check(stone.high==summit.top() && stone.high-stone.low>19);
    check(summit.at(stone.low-.1)==silt && summit.at(stone.low-4)==limestone);
    check(!find(talus(86,0,seed),granite));
    // IC-10. Check dry apron, ice-buried tongue and dry steep front.
    auto apron=talus(-68,0,seed),centre=talus(0,0,seed),toe=talus(40,0,seed);
    check(thickness(apron,gravel)>10 && apron.top()>centre.top());
    auto core=find(centre,ice).value();
    check(core.high-core.low>10 && centre.at(core.high+.2)==gravel && centre.at(core.low-.2)==gravel);
    check(!find(talus(0,65,seed),ice) && !find(toe,ice));
    double drop=toe.top()-talus(54,0,seed).top();
    check(drop>18 && thickness(toe,gravel)>20);
    std::cout<<" boulders="<<groups<<" snout_drop="<<drop;
}
int polygon(unsigned seed) {
    // IC-11. Flood the unfissured ground around one cell centre using
    // four-neighbour material reads. No polygon vertices are supplied.
    std::array<bool,65*65> seen{};
    std::vector<int> visit{32*65+32};
    seen[visit[0]]=true;
    for(size_t i=0;i<visit.size();++i) {
        int k=visit[i];
        check(k%65>0 && k%65<64 && k/65>0 && k/65<64);
        for(int j:{k-1,k+1,k-65,k+65})if(!seen[j]) {
            seen[j]=true;
            if(!find(permafrost(-120+j%65,j/65-32,seed),ice))visit.push_back(j);
        }
    }
    check(visit.size()>100 && visit.size()<450);
    int shallow=0,deep=0;
    for(int k=-424;k<-368;++k) {
        auto c=permafrost(k*.25,0,seed);
        shallow+=c.at(c.top()-3)==ice;
        deep+=c.at(c.top()-14)==ice;
    }
    check(deep>0 && shallow>deep);
    check(permafrost(-99,0,seed).top()<permafrost(-95,0,seed).top());
    return int(visit.size());
}
double ground(unsigned seed) {
    // IC-12. The cap and core are independently measured from material
    // changes. The same radial extent must tolerate different cap depths.
    auto crest=permafrost(0,0,seed);
    auto core=find(crest,ice).value();
    double cap=crest.top()-core.high;
    check(cap>=3. && cap<=7. && crest.at(crest.top()-.5)==soil);
    check(crest.at(core.high+.25)==silt && core.high-core.low>35.);
    check(crest.top()-permafrost(33,0,seed).top()>28.);
    check(find(permafrost(30,0,seed),ice) && !find(permafrost(31,0,seed),ice));
    // IC-13. A scalloped, lowered surface interrupts a buried ice bed.
    auto low=permafrost(85,0,seed),rim=permafrost(49,0,seed);
    check(rim.at(25)==ice && !find(low,ice) && low.beds.back().material==peat);
    check(rim.top()-low.top()>17. && permafrost(127,0,seed).top()>low.top()+17.);
    check(permafrost(63,-6,seed).top()<36 && permafrost(106,8,seed).top()<38);
    for(double h=0;h<low.top();h+=.25)check(low.at(h).has_value());
    std::cout<<" cap="<<cap<<" thaw_floor="<<low.top();
    return cap;
}
void valley(unsigned seed) {
    // IC-14. A persistent ice body conceals rock. The detached seasonal
    // drift has a different substrate even where both surfaces are snow.
    auto shelf=glacier(-100,0,seed),drift=glacier(105,0,seed);
    auto cover=find(shelf,ice).value();
    check(cover.high-cover.low>40 && shelf.at(cover.high)==snow && shelf.at(cover.low-.1)==gravel);
    check(shelf.at(shelf.top()-.1)==snow && drift.at(drift.top()-.1)==snow);
    check(!find(drift,ice) && drift.at(find(drift,snow).value().low-.1)==gravel);
    check(!find(glacier(82,0,seed),snow));
    // IC-15. Resolve tapered slots by rays through horizontal levels.
    for(double x:{-70.,-39.,-8.,19.}) {
        auto cut=glacier(x,0,seed);
        auto bed=find(cut,ice).value();
        double lip=std::min(glacier(x-6,0,seed).top(),glacier(x+6,0,seed).top());
        check(lip-cut.top()>8. && cut.at(cut.top()-1.)==ice && bed.high-bed.low>8.);
        int narrow=0,wide=0;
        for(int i=-48;i<=48;++i) {
            auto c=glacier(x+i*.125,0,seed);
            narrow+=!c.at(cut.top()+1.);
            wide+=!c.at(lip-1.);
        }
        check(narrow>0 && wide>narrow);
    }
    check(glacier(55,0,seed).top()>glacier(68,0,seed).top()+35.);
    check(find(glacier(-50,80,seed),limestone).value().high>cover.low+20.);
    // IC-16. The central basal route opens through the terminal cliff.
    // Three other directions hit material. The floor and roof differ.
    auto cave=glacier(30,0,seed);
    auto floor=find(cave,gravel).value().high,roof=find(cave,ice).value().low;
    check(floor<29. && roof>29. && roof-floor>16.);
    check(cave.at(floor-.1)==gravel && cave.at(roof+.1)==ice);
    for(double x=25.;x<=80.;x+=.25)check(!glacier(x,0,seed).at(29.));
    check(glacier(0,0,seed).at(29.)==ice);
    for(double z:{-14.,14.})check(glacier(30,z,seed).at(29.)==ice);
    std::cout<<" snow_top="<<shelf.top()<<" buried_bed="<<cover.low
             <<" cave_floor="<<floor<<" cave_roof="<<roof;
}
}
int main() {
    // Submetre section and oblique atlas sampling, including both limits.
    for(auto sample:{talus,permafrost,glacier})for(int j=0;j<=512;++j)for(int i=0;i<=1536;++i) {
        double top=sample(-128.+i/6.,j*.25,3701).top();
        check(top>0 && top<=115);
    }
    std::array<double,3> caps{};
    unsigned i=0;
    for(unsigned seed:{3701u,7793u,9187u}) {
        std::cout<<"seed="<<seed;
        for(auto s:{talus,permafrost,glacier})survey(s,seed);
        debris(seed);
        std::cout<<" polygon="<<polygon(seed);
        caps[i++]=ground(seed);
        valley(seed);
        std::cout<<'\n';
    }
    auto [a,b]=std::minmax_element(caps.begin(),caps.end());
    check(*b-*a>.1);
}
