#pragma once
#include "spatial.hpp"
#include <array>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace clearing::appearance {
// Version 1. The family can be inferred from a standard paint slot or
// explicitly chosen independently of the physical binding.
constexpr unsigned families=6;
constexpr unsigned planeBytes=16384,volumeBytes=32768;
constexpr unsigned stride=planeBytes+volumeBytes;
using Fields=std::array<uint32_t,families*stride/4>;
constexpr unsigned defaults=3|(24<<8)|(1<<16);
inline unsigned family(unsigned slot) {
    return slot==17||slot==18?0:slot==6?1:slot==19||slot==20?2:slot>=21?4:3;
}
inline bool valid(unsigned v) {
    return !v || ((v&15)>=3 && (v&15)<=8 && ((v>>4)&15)<=families &&
            ((v>>8)&255)<=80 && ((v>>16)&3)<=2 && (v>>18)<=2);
}
inline unsigned pack(unsigned mode,unsigned family,unsigned strength,unsigned scale,unsigned axis) {
    if(mode<3 || mode>8 || family>families || strength>80 || scale>2 || axis>2)
        throw std::invalid_argument("Select a field, strength 0-80%, repeat length and axis.");
    return mode|(family<<4)|(strength<<8)|(scale<<16)|(axis<<18);
}
// Generate one tile of each kind once. Use integer hash inputs and
// periodic harmonics. Centre each tile around the neutral code.
inline const Fields &fields() {
    static const Fields bank=[] {
        Fields result{};
        for(unsigned f=0;f<families;++f)for(unsigned d:{128u,32u}) {
            unsigned start=f*stride+(d==32?planeBytes:0),count=d==32?volumeBytes:planeBytes;
            auto put=[&](unsigned k,int v){result[(start+k)/4]|=unsigned(v)<<(8*(k%4));};
            std::array<int,volumeBytes> tile{};
            int sum=0;
            for(unsigned i=0;i<count;++i) {
                double k=6.283185307179586/d;
                double x=k*(i%d),y=k*(i/d%d),z=k*(i/d/d);
                unsigned h=i*747796405u+f*2891336453u;
                h=((h>>((h>>28)+4))^h)*277803737u;
                double grit=int((h>>24)&255)-127.5;
                double swirl=std::sin(2*x+y+std::sin(z))+std::cos(y-3*z+x);
                double broad=std::sin(x+2*y+z+swirl)+.55*std::cos(4*x+5*y+3*z);
                double a=f==0?52*std::sin(8*y+2*z+1.4*swirl)+36*std::sin(3*y+z+.5*std::sin(x))+.13*grit:
                         f==1?53*broad+24*std::sin(7*x-8*y+5*z+swirl)+.29*grit:
                         f==2?27*broad+.16*grit:
                         f==3?21*std::sin(12*y+z)+.15*grit:
                         f==4?36*broad+17*std::sin(5*x+3*z)+.12*grit:
                         56*std::cos(8*x+4*z)*std::cos(8*y+4*z)+22*std::sin(4*y-4*x)+.19*grit;
                int v=std::clamp(int(std::round(a)),-127,127);
                tile[i]=v;sum+=v;
            }
            int bias=int(std::round(double(sum)/count));
            for(unsigned i=0;i<count;++i){
                put(i,std::clamp(128+tile[i]-bias,1,255));
            }
        }
        return result;
    }();
    return bank;
}
// Sample in metres, then quantize at a physical resolution independent
// of cell size. The volume has no projection or chart boundaries.
inline double gain(unsigned config,unsigned slot,spatial::Vec p,double footprint=0) {
    unsigned mode=config&15,chosen=(config>>4)&15;
    if(mode<3)return 1;
    unsigned f=chosen?chosen-1:family(slot),axis=config>>18;
    bool volume=mode==4 || (mode>=5 && f==1);
    int n=volume?32:128;
    double period=.128*(1<<((config>>16)&3));
    double spacing=mode==6?.016:mode==8?.002:mode==7?period/n:.004;
    if(axis==1)std::swap(p.x,p.y);
    if(axis==2)std::swap(p.x,p.z);
    if(!volume)p.y+=p.z*.75;
    auto coord=[&](double x){
        if(mode!=7)x=(std::floor(x/spacing)+.5)*spacing;
        return x*n/period-(mode==7?.5:0.);
    };
    double x=coord(p.x),y=coord(p.y),z=volume?coord(p.z):0;
    int i=int(std::floor(x)),j=int(std::floor(y)),k=int(std::floor(z));
    auto &bank=fields();
    auto value=[&](int a,int b,int c){
        unsigned id=f*stride+(volume?planeBytes:0)+(a&(n-1))+n*((b&(n-1))+n*(c&(n-1)));
        return double(int((bank[id/4]>>(8*(id%4)))&255)-128)/128.;
    };
    auto layer=[&](int l){
        return std::lerp(std::lerp(value(i,j,l),value(i+1,j,l),x-i),
                         std::lerp(value(i,j+1,l),value(i+1,j+1,l),x-i),y-j);
    };
    double a=mode==7?std::lerp(layer(k),layer(k+1),z-k):value(i,j,k);
    if(mode==5)a=.8*a+.2*std::sin((p.x+p.y*3+p.z)*8.);
    double fade=std::clamp(2.-footprint/std::max(period/n,spacing),0.,1.);
    return std::sqrt(1.+a*fade*((config>>8)&255)*.01);
}
}
