#include "lakes.hpp"
#include "strata_space.hpp"
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace spatial;
using namespace formations;
constexpr int endI=Lakes::i0+Lakes::cells,endJ=Lakes::j0+Lakes::cells;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("natural water at "+std::to_string(at.line()));
}
void near(double a,double b,double bound=1.e-7,std::source_location at=std::source_location::current()) {
    if(std::abs(a-b)>bound)std::cerr<<a<<" vs "<<b<<'\n';
    check(std::abs(a-b)<=bound,at);
}

// Derived independently from the wetted triangle at the lowest point
// or the dry triangle at the highest. Each projected half-cell is 8 m².
double volume(std::array<double,3> h,double y) {
    std::sort(h.begin(),h.end());
    auto [l,m,r]=h;
    if(y<=l)return 0;
    if(y<m)return (8./3)*(y-l)*(y-l)*(y-l)/((m-l)*(r-l));
    double full=8*(y-(l+m+r)/3);
    if(y>=r)return full;
    return full+(8./3)*(r-y)*(r-y)*(r-y)/((r-l)*(r-m));
}
void analytic(const Landscape &land,const Lakes &lake) {
    std::array<std::vector<std::array<double,3>>,3> wet;
    for(int j=Lakes::j0;j<endJ;++j)for(int i=Lakes::i0;i<endI;++i)for(bool lower:{false,true}) {
        std::array h{lake.height(land,i,j),lake.height(land,i+1,j+1),lake.height(land,i+lower,j+!lower)};
        int side=lake.owner(i,j,lower);
        if(*std::min_element(h.begin(),h.end())<99)check(side>=0 && side<3);
        if(side>=0) {
            check(lake.water(i,j,lower)==lake.level(side));
            wet[side].push_back(h);
        }
    }
    double error=0.;
    for(int side=0;side<3;++side) {
        auto exact=[&](double y) {
            double sum=0.;
            for(auto h:wet[side])sum+=volume(h,y);
            return sum;
        };
        for(int k=0;k<=1024;++k) {
            double y=std::lerp(90.,99.,k/1024.);
            error=std::max(error,std::abs(exact(y)-lake.capacity(side,y)));
        }
        near(exact(lake.level(side)),lake.state().pools[side].kg*.001);
    }
    check(error<1.e-7);
    std::cout<<"cuts "<<lake.state().cuts<<" triangles "<<wet[0].size()<<'/'<<wet[1].size()<<'/'<<wet[2].size()
             <<" error_m3 "<<error<<'\n';
}

// Rebuild an independent Strata chart. Compare the opaque owner partition
// with the complete pass graph across four bounded support queries.
void geometry(const Landscape &land,const Lakes &lake,bool diversion=false) {
    Strata::Layout l;
    l.bottom=80;
    for(int i=Lakes::i0;i<=endI;++i)l.x.push_back(320+4*i);
    for(int j=Lakes::j0;j<=endJ;++j)l.z.push_back(384+4*j);
    for(int j=Lakes::j0;j<=endJ;++j)for(int i=Lakes::i0;i<=endI;++i) {
        double h=lake.height(land,i,j);
        if(diversion && i==192 && j==190)h=102; // block only the lowest station
        l.nodes.push_back({h,h,h,Rock::soil,Rock::soil,1,1});
    }
    Strata s(std::move(l));
    auto rim=s.pocket(1060,1132).value();
    check(rim.spill>99);
    std::vector<SpaceRegion> parts;
    for(double x:{992.,1088.})for(double z:{1056.,1152.}) {
        parts.push_back(measureSpace(s,{{x,88,z},{x+96,99,z+96}}));
        check(parts.back().known());
    }
    SpaceGraph graph(parts);
    check(graph.known() && graph.components==2);
    Vec west{1060,91.25,1132},east{1120,90.25,1140},pond{1100,94.5,1204};
    auto route=graph.path(west,east).value();
    check(route.connected && !graph.path(west,pond).value().connected);
    std::cout<<"pass "<<route.spill<<" rim "<<rim.spill<<" diverted "<<diversion<<'\n';
    if(diversion) {
        near(route.spill,96.1875);
        return;
    }
    near(route.spill,lake.sill());
    near(*reachableCapacity(parts,west,route.spill),lake.capacity(0,route.spill));
    near(*reachableCapacity(parts,west,route.spill+.01),
         lake.capacity(0,route.spill+.01)+lake.capacity(1,route.spill+.01));
    near(*reachableCapacity(parts,pond,99),lake.limitKg(2)*.001);
    // Withdraw a supplier. Such a measurement cannot authorize a transfer.
    parts[0].status=SpaceStatus::unavailable;
    check(!reachableCapacity(parts,west,98));
}

void balance(const Lakes &lake) {
    auto &s=lake.state();
    Liquid all=s.reserve;
    for(int i=0;i<3;++i) {
        check(s.pools[i].kg<=lake.limitKg(i));
        all.add(s.pools[i]);
    }
    near(all.kg,Lakes::supplyKg,1.e-5);
    near(all.joules,Lakes::initialJ,1.);
}
void history(const Landscape &land) {
    Lakes lake(land);
    check(lake.saddle()==Vec{1088,96,1144} && lake.asleep());
    const double isolated=lake.state().pools[2].kg;
    double prior=0.;
    for(unsigned i=0;i<=4;++i) {
        if(i)check(lake.cut(land));
        auto stock=lake.stock();
        near(stock.volume,i*96.);
        auto soil=Geology::inventory(Rock::soil,i*96.);
        near(stock.mass,soil.mass);
        near(stock.energy,soil.energy,.01);
        near(lake.sill(),96-.5*i);
        analytic(land,lake);
        geometry(land,lake);
        if(!i)geometry(land,lake,true);
        if(i)check(lake.discharge()>prior);
        prior=lake.discharge();
        for(int k=0;k<60;++k)lake.advance();
        balance(lake);
        check(lake.state().pools[2].kg==isolated);
    }
    auto bytes=lake.checkpoint();
    check(!lake.cut(land) && lake.checkpoint()==bytes);
    auto copy=Lakes::restore(land,bytes);
    for(int i=0;i<3600;++i){lake.advance();copy.advance();}
    check(lake.checkpoint()==copy.checkpoint());
    for(int i=4;i>0;--i) {
        auto before=lake;
        check(lake.restoreCut(land));
        double displacement=0.;
        for(int j=0;j<2;++j) {
            check(lake.state().pools[j].kg==before.state().pools[j].kg);
            displacement+=before.state().pools[j].kg-1000*lake.capacity(j,before.level(j));
        }
        near(displacement,lake.state().displaced);
        balance(lake);
    }
    check(!lake.restoreCut(land) && lake.soilKg()==0);
    auto reject=[&](save::Bytes invalid) {
        try {Lakes::restore(land,invalid);check(false);}
        catch(const std::invalid_argument &) {}
    };
    reject({});
    bytes[4]^=1;
    reject(bytes);
    // Reseal a record with an incompatible geometry stamp.
    records::Writer wrong{bytes};
    wrong.data.resize(bytes.size()-4);
    records::seal(wrong);
    reject(wrong.data);
}
void fill(const Landscape &land) {
    Lakes lake(land);
    check(lake.pump(0,-Lakes::supplyKg) && lake.pump(1,-Lakes::supplyKg));
    for(int i=0;i<360;++i)lake.advance();
    check(!lake.state().pools[0].kg && !lake.state().pools[1].kg);
    near(lake.water(184,187,true),-1000.);
    auto depth=[&](unsigned p,double y) {return lake.pump(p,lake.capacity(p,y)*1000-lake.state().pools[p].kg);};
    check(depth(0,96) && lake.asleep());
    check(depth(0,97) && lake.discharge()>0);
    double rate=lake.discharge();
    check(depth(1,96.75) && lake.discharge()>0 && lake.discharge()<rate);
    check(depth(1,97) && lake.asleep());
    check(depth(1,98) && lake.discharge()<0);
    for(int i=0;i<3600;++i)lake.advance();
    check(lake.state().reverse>0.);
    check(lake.cut(land) && lake.pump(0,Lakes::supplyKg));
    auto old=lake.checkpoint();
    check(!lake.restoreCut(land) && lake.checkpoint()==old);
    check(lake.pump(0,-200000) && lake.restoreCut(land));
    check(lake.pump(0,Lakes::supplyKg) && lake.pump(1,Lakes::supplyKg) && lake.asleep());
    balance(lake);
}
}
int main() {
    std::cout<<std::setprecision(12);
    Landscape land(Geology{});
    history(land);
    fill(land);
}
