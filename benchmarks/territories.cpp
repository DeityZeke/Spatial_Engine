#include "geology.hpp"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <queue>
#include <string_view>

namespace {
using namespace spatial;
using Clock=std::chrono::steady_clock;
constexpr unsigned seeds[]={3701,7793,9187};
Geology make(unsigned seed) {return Geology(4000,384,Geology::defaultSeed,seed);}
double elapsed(Clock::time_point t) {return std::chrono::duration<double,std::milli>(Clock::now()-t).count();}
void plan(const Geology &g) {
    constexpr int side=400,step=4000/side;
    struct Shape {
        int count{},largest{},components{},transition{},dx{},dz{},rows{},cols{};
        double warmth{},moisture{};
        const char *name{};
    };
    std::array<Shape,16> shapes{};
    std::vector<int> labels(side*side);
    for(int j=0;j<side;++j)for(int i=0;i<side;++i) {
        auto t=g.territory(-2000+step*i+step/2,-2000+step*j+step/2);
        auto &p=shapes[t.id];
        p.name=t.name;
        ++p.count;
        p.transition+=t.mixing>0;
        p.warmth+=t.warmth;
        p.moisture+=t.moisture;
        labels[i+j*side]=int(t.id);
    }
    // Orthogonal measurements include edge transects that may only clip
    // a small lobe. The centre measurement is a separate full crossing.
    for(int j=0;j<side;++j) {
        std::array<unsigned,16> x{},z{};
        for(int i=0;i<side;++i) {
            ++x[labels[i+j*side]];
            ++z[labels[j+i*side]];
        }
        for(int k=0;k<16;++k) {
            auto &p=shapes[k];
            p.rows+=x[k]>0;p.cols+=z[k]>0;
            if(j==k/4*100+50)p.dx=x[k]*step;
            if(j==k%4*100+50)p.dz=z[k]*step;
        }
    }
    for(int n=0;n<side*side;++n)if(labels[n]>=0) {
        auto id=labels[n];
        auto &p=shapes[id];
        int count=0;
        std::queue<int> q;
        q.push(n);labels[n]=-1;
        while(!q.empty()) {
            auto a=q.front();q.pop();
            ++count;
            for(auto b:{a-1,a+1,a-side,a+side})if(b>=0 && b<side*side &&
                 std::abs(b%side-a%side)<=1 && labels[b]==id) {
                labels[b]=-1;
                q.push(b);
            }
        }
        p.largest=std::max(p.largest,count);++p.components;
    }
    unsigned id=0;
    for(auto &p:shapes)
        std::cout<<g.regionSeed()<<','<<id++<<','<<p.name<<','<<p.count*step*step<<','<<p.largest*step*step<<','
                 <<p.components<<','<<std::sqrt(p.largest)*step<<','<<p.transition*step*step<<','
                 <<p.dx<<','<<p.dz<<','<<double(p.count*step)/p.rows<<','<<double(p.count*step)/p.cols
                 <<','<<p.warmth/p.count<<','<<p.moisture/p.count<<'\n';
}
void ground(const Geology &g) {
    auto prior=make(0),reference=make(seeds[0]);
    // Every fourth metre, measured at actual column centres.
    int count=0,changed=0,changedDefault=0,owners=0,cap=0,ore=0,gap=0,copper=0;
    double minY=1000.,maxY=-1000.,delta=0,mean=0;
    uint64_t check=0;
    auto begin=Clock::now();
    for(int z=-1998;z<2000;z+=4)for(int x=-1998;x< -500;x+=4) {
        auto site=g.territory(x+.5,z+.5);
        if(!site.influence)continue;
        ++count;
        auto a=prior.column(x,z),b=g.column(x,z),c=reference.column(x,z);
        changed+=a.top!=b.top;
        changedDefault+=c.top!=b.top;
        owners+=reference.territory(x+.5,z+.5).id!=site.id;
        cap+=g.sample(b,b.top-1)!=reference.sample(c,c.top-1);
        gap+=b.upperGap()!=c.upperGap();
        ore+=g.sample(b,-40)!=reference.sample(c,-40);
        copper+=g.sample(b,-40)==Rock::copper;
        mean+=b.elevation;
        minY=std::min(minY,b.elevation);maxY=std::max(maxY,b.elevation);
        delta+=std::abs(b.elevation-c.elevation);
        check=check*1099511628211ull+unsigned(b.top)+unsigned(g.sample(b,b.top-1))*65536ull;
    }
    std::cout<<g.regionSeed()<<','<<count<<','<<count*16<<','<<changed<<','<<changedDefault<<','<<owners
             <<','<<cap<<','<<gap<<','<<ore<<','<<copper<<','<<delta/count<<','<<minY<<','<<mean/count<<','<<maxY<<','
             <<check<<','<<elapsed(begin)<<'\n';
}
void passage(const Geology &g) {
    auto p=g.westView(6).eye+Vec{12,0,0};
    int x=int(std::floor(p.x)),z=int(std::floor(p.z));
    int dry=0,covered=0,daylight=0,empty=0,low=256,high=0;
    double largest=0;
    // Probe the upper gallery separately from the unroofed entrances.
    for(int j=32;j<192;++j) {
        int width=0;
        for(int i=-45;i<=45;++i) {
            auto c=g.column(x+i,z+j);
            if(g.sample(c,94)!=Rock::air)continue;
            ++dry;++width;
            int top=94,base=94;
            while(base>75 && g.sample(c,base-1)==Rock::air)--base;
            while(top<c.top && g.sample(c,top)==Rock::air)++top;
            if(top>=c.top)++daylight;
            else {
                ++covered;
                low=std::min(low,base);
                high=std::max(high,top);
                empty+=top-base;
            }
        }
        largest=std::max(largest,double(width));
    }
    std::cout<<g.regionSeed()<<','<<x<<','<<z<<','<<dry<<','<<covered<<','<<daylight<<','<<largest
             <<','<<low<<','<<high<<','<<empty<<'\n';
}
void cost(const Geology &g) {
    constexpr int side=128,depth=192;
    std::vector<Rock> output(side*side*depth);
    std::vector<float> elevations(side*side);
    for(int j=-1;j<7;++j) {
        unsigned digest=0;
        auto start=Clock::now();
        for(int z=-2000;z<2000;z+=8)for(int x=-2000;x<2000;x+=8) {
            auto c=g.column(x,z);
            digest=31*digest+unsigned(c.top)+unsigned(g.sample(c,c.top-1))*65536;
        }
        auto sample=elapsed(start);
        start=Clock::now();
        g.fill(-1564,14,1390,side,depth,side,output,elevations);
        auto page=elapsed(start);
        for(size_t i=0;i<output.size();i+=8881)digest=digest*31+unsigned(output[i]);
        if(j>=0)std::cout<<g.regionSeed()<<','<<j<<','<<g.storageBytes()<<','<<g.checkpoint().size()
             <<','<<sizeof(Geology::Column)<<','<<sample<<','<<page<<','<<digest<<'\n';
    }
}
}
int main(int argc,char **argv) {
    std::cout<<std::setprecision(9);
    std::string_view task=argc==1?"--plan":argv[1];
    if(task=="--plan")std::cout<<"seed,id,name,area_m2,largest_m2,components,width_m,transition_m2,centre_x_m,centre_z_m,mean_x_m,mean_z_m,warmth,moisture\n";
    else if(task=="--ground")std::cout<<"seed,count,area_m2,changed_top_v1,changed_top,changed_territory,changed_surface_material,changed_upper_gap,changed_material_y_neg40,copper_y_neg40,avg_dh_m,min_m,avg_m,max_m,digest,comparison_ms\n";
    else if(task=="--passage")std::cout<<"seed,north_x,north_z,open_m2,covered_m2,sky_m2,widest_m,min_floor_m,max_soffit_m,covered_air_m3\n";
    else if(task=="--cost")std::cout<<"seed,run,owner_B,save_B,column_B,survey_ms,page_ms,digest\n";
    else return 1;
    if(task=="--cost")cost(make(0));
    for(auto s:seeds) {
        if(task=="--plan")plan(make(s));
        else if(task=="--ground")ground(make(s));
        else if(task=="--cost")cost(make(s));
        else passage(make(s));
    }
}
