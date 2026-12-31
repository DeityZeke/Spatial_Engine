#include "hollow_beds.hpp"
#include <iostream>
#include <source_location>
#include <queue>
namespace {
using namespace formations::atlas;
using F=Facies;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("hollow_beds.cpp "+std::to_string(at.line()));
}
void valid(Sampler sample,unsigned seed) {
    for(int x=-128;x<=128;++x)for(int z=-128;z<=128;++z) {
        Column c;
        try {c=sample(x,z,seed);}catch(...) {std::cerr<<"invalid at "<<x<<' '<<z<<'\n';throw;}
        check(c.top()>0 && c.top()<=115);
        double last=0;
        for(auto b:c.beds){
            check(b.low>=last && b.high>b.low && c.at(b.low)==b.material);
            last=b.high;
        }
        check(!c.at(last));
        if(z==0)check(c.beds==sample(x,z,seed).beds);
    }
}
// Connected components in a sampled plane. Only shared edges allow passage.
template<class Open> bool reaches(int left,int right,int low,int high,int x,int y,Open open,auto goal) {
    int width=right-left+1;
    std::vector<bool> visited(width*(high-low+1));
    std::queue<std::pair<int,int>> queue;
    auto enter=[&](int a,int b) {
        if(a<left || a>right || b<low || b>high)return;
        int i=a-left+width*(b-low);
        if(visited[i])return;
        visited[i]=true;
        if(open(a,b))queue.emplace(a,b);
    };
    enter(x,y);
    while(!queue.empty()) {
        auto [a,b]=queue.front();queue.pop();
        if(goal(a,b))return true;
        enter(a+1,b);enter(a-1,b);enter(a,b+1);enter(a,b-1);
    }
    return false;
}
double volume(const Column &c,F facies) {
    double amount=0;
    for(auto b:c.beds)if(b.material==facies)amount+=b.high-b.low;
    return amount;
}
void support(unsigned seed) {
    int footprint=0,contact=0;
    double displaced=0,lost=0,stone=0;
    for(int x=-80;x<=120;++x)for(int z=-48;z<=48;++z) {
        auto c=pedestal(x,z,seed);
        if(c.top()>75) {
            ++footprint;
            auto cap=c.beds.at(c.beds.size()-2);
            check(cap.material==F::shale && c.beds.back().material==F::sandstone);
            if(c.at(std::nextafter(cap.low,0.)))++contact;
        }
        if(x<14)continue;
        auto fill=hollow::outcrop(x,z,seed,false,false);
        auto bare=hollow::outcrop(x,z,seed,true,true);
        check(volume(bare,F::soil)==0 && volume(c,F::granite)==volume(bare,F::granite));
        lost+=volume(fill,F::soil)-volume(c,F::soil);
        for(auto rock:bare.beds)if(rock.material==F::granite){
            stone+=rock.high-rock.low;
            for(auto soil:fill.beds)if(soil.material==F::soil)
                displaced+=std::max(0.,std::min(rock.high,soil.high)-std::max(rock.low,soil.low));
        }
    }
    check(contact>150 && contact*3<footprint && displaced>0 && displaced<stone);
    check(std::abs(displaced-lost)<1.e-6);
    auto bare=hollow::outcrop(42,1,seed,true,true);
    check(!bare.at(bare.beds.back().low-.01));
    std::cout<<" contact/head "<<contact<<'/'<<footprint<<" displaced "<<displaced;
}
void outlets(unsigned seed) {
    for(int x:{-32,53})for(int boundary:{-65,65}){
        auto air=[&](int i,int j){return !bridge(i,j,seed).at(38);};
        bool open=reaches(x-29,x+29,-65,65,x,0,air,[&](int,int j){return j==boundary;});
        check(open==(x<0 || boundary<0));
    }
    // The longer open route crosses west of the covered shortcut.
    check(bridge(-32,0,seed).at(72) && bridge(-71,0,seed).at(38));
    check(reaches(-118,-26,-84,84,-32,-84,
        [&](int x,int z){return bridge(x,z,seed).top()<28;},
        [](int x,int z){return x==-32 && z==84;}));
}
void canyon(unsigned seed) {
    int spill=0;
    for(int y=15;y<40 && !spill;++y)
        if(reaches(-25,25,-55,55,0,0,
           [&](int x,int z){return !gorge(x,z,seed).at(y);},
           [](int,int z){return std::abs(z)==55;}))spill=y;
    check(spill>=22 && spill<=28);
    auto bench=gorge(46,0,seed);
    check(bench.at(32) && !bench.at(55) && bench.at(85));
    auto sheet=gorge(-50,0,seed),thin=hollow::canyon(-50,0,seed,4);
    auto cut=hollow::canyon(-50,0,seed,0);
    check(sheet.top()==cut.top() && volume(sheet,F::calcite)>volume(thin,F::calcite));
    check(std::abs(volume(sheet,F::limestone)-volume(cut,F::limestone))<1.e-9);
    for(auto b:sheet.beds)if(b.material==F::calcite) {
        check(!cut.at(b.high-.01) && cut.at(b.high)==F::limestone);
        check(sheet.at(b.high-.01)==F::calcite);
    }
    std::cout<<" canyon_spill "<<spill<<" sheet "<<volume(sheet,F::calcite);
}
void conduit(unsigned seed) {
    // Follow only through the roofed band. An artificial cross-wall
    // supplies a negative control at identical entry and exit elevations.
    auto trace=[&](bool blocked){
        return reaches(-110,110,5,72,-110,70,[&](int x,int y){
            return !(blocked && !x) && !karst(x,0,seed).at(y);
        },[](int x,int y){return x==110 && y==22;});
    };
    check(trace(false) && !trace(true));
    check(karst(-110,0,seed).top()>karst(110,0,seed).top()+30);
    for(int centre:{-41,0,41}) {
        int spill=0;
        for(int y=10;y<=60 && !spill;++y)
            if(reaches(centre-12,centre+9,-24,24,centre-11,0,
               [&](int x,int z){return !karst(x,z,seed).at(y);},
               [&](int x,int){return x==centre+9;}))spill=y;
        check(spill>0);
        // Integrate sampled open vertical intervals at two levels, using
        // one square metre per station, with no fluid assigned to them.
        double capacity[2]{};
        for(int x=centre-30;x<=centre;++x)for(int z=-20;z<=20;++z){
            auto c=karst(x,z,seed);
            for(size_t j=1;j<c.beds.size();++j)
                for(int i:{0,1})capacity[i]+=std::max(0.,std::min(c.beds[j].low,spill-2.+i)-c.beds[j-1].high);
        }
        check(capacity[0]>0 && capacity[1]>capacity[0]);
        std::cout<<" lip "<<spill<<" capacity "<<capacity[0]<<'/'<<capacity[1];
    }
}
}
int main(){
    for(int i=0;i<=1536;++i)for(int j=0;j<=512;++j)
        try{karst(-128+i/6.,j*.25,3701);}
        catch(...){std::cerr<<"Karst i="<<i<<" j="<<j<<'\n';throw;}
    for(unsigned seed:{3701u,717u,9011u}){
        for(Sampler sample:{pedestal,bridge,gorge,karst})valid(sample,seed);
        std::cout<<seed;
        support(seed);
        outlets(seed);
        canyon(seed);
        conduit(seed);
        std::cout<<std::endl;
    }
}
