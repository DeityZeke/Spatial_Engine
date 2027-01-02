#include "orchard.hpp"
#include <chrono>
#include <iostream>
#include <cmath>
using namespace clearing::forest;
using spatial::cross;
using spatial::length;
using spatial::dot;
Vec unit(Vec v){return v*(1./length(v));}
int main(){
    // The independent oracle samples interior disks orthogonal to each axis.
    std::vector<Trial> lines;
    Vec directions[]={{1,0,0},{0,1,0},{1,1,1},{.37,.72,-.54}};
    for(double diameter:{4.,2.,1.,.5,.25,.125})for(Vec d:directions)
    for(double shift:{0.,.23,.5,.79}){
        int n=int(lines.size());
        Vec a=Vec{14.+(n%6)*25,14.+(n/36)*25,14.+(n/6%6)*25}+Vec{shift,shift,shift};
        lines.push_back({a,a+unit(d)*9.,diameter*.5,diameter*.29});
    }
    auto t=std::chrono::steady_clock::now();
    auto cuts=trialField(lines);
    std::cout<<"96 sections, field ms "<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count()
             <<" cut bytes "<<cuts.size()*4<<"\ndiameter axis shift diskMissPct extraPct axisGaps octagonExtraPct\n";
    auto inside=[&](Vec p){
        int x=int(p.x),y=int(p.y),z=int(p.z);
        auto v=cuts.at(x+width*(z+width*y));
        if(!v || !(v>>26))return v!=0;
        auto get=[&](int k){return double(v>>k&63)-31.5;};
        Vec n=unit({get(0),get(6),get(12)});
        return dot(n,p-Vec{x+.5,y+.5,z+.5})<=(double(v>>26)-32.)/36.;
    };
    unsigned j=0,fail=0;
    for(auto &l:lines){
        Vec w=unit(l.b-l.a),u=unit(cross(w,{0,0,1})),v=cross(w,u);
        int holes=0,miss=0,disk=0,excess=0,oct=0;
        for(int i=1;i<=81;++i){
            double f=i/82.,r=std::lerp(l.start,l.tip,f);
            Vec c=l.a+(l.b-l.a)*f;
            holes+=!inside(c);
            for(int a=-32;a<=32;++a)for(int b=-32;b<=32;++b){
                double x=a/12.,y=b/12.;
                bool ref=x*x+y*y<=1.,hit=inside(c+(u*x+v*y)*r);
                disk+=ref;miss+=ref&&!hit;excess+=!ref&&hit;
                oct+=!ref && std::max(std::abs(x),std::abs(y))<=1. && std::abs(x)+std::abs(y)<=std::sqrt(2.);
            }
        }
        std::cout<<l.start*2<<" "<<(j/4)%4<<" "<<j%4<<" "<<100.*miss/disk<<" "<<100.*excess/disk<<" "<<holes<<" "<<100.*oct/disk<<"\n";
        if(l.start<=.25)fail+=holes;
        ++j;
    }
    return fail==0;
}
