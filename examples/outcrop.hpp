#pragma once
#include "shape_profiles.hpp"
#include "excavation.hpp"
#include "terrain_scales.hpp"

namespace formations {
// A bounded tool for the survey. The rock stays in its original chart.
// Only exceptions persist. A clipped cell exists for one transaction.
struct Outcrop {
    static constexpr spatial::Box bounds{{-110,-10.0625,628},{-102,-.0625,636}};
    static constexpr unsigned capacity=128,historyLimit=100000,playLimit=4096,boxLimit=1024;
    static constexpr double fine=TerrainScales::microvoxel; // historical stroke unit

    static void build(spatial::Strata::Layout &l) {
        // Four overlapping rises, with common corner heights and bends
        // across every tile edge. Keep the original survey rim untouched.
        constexpr const char *pattern[]{"00000","02420","03410","02120","00000"};
        constexpr double rise[]{1.10,1.45,1.8,1.65},bend[]{.86,-.38,.78,.56};
        for(size_t j=0;j<l.z.size();++j)for(size_t i=0;i<l.x.size();++i) {
            double u=(l.x[i]-bounds.lo.x)*.5,v=(l.z[j]-bounds.lo.z)*.5;
            if(u<=0 || u>=4 || v<=0 || v>=4)continue;
            unsigned x=unsigned(u),z=unsigned(v);
            double y=0;
            for(unsigned k=0;k<4;++k) {
                unsigned mask=0;
                for(unsigned c=0;c<4;++c)
                    if(unsigned(pattern[z+(c>>1)][x+(c&1)]-'0')>k)mask|=1u<<c;
                y+=rise[k]*profiles::Profile(mask,false,2,bend[k]).height(u-x,v-z);
            }
            auto &p=l.nodes[j*l.x.size()+i];
            spatial::records::valid(p.ground==p.crest);
            p.ground=p.soffit=p.crest=std::round((p.ground+y)*1024.)/1024.;
            p.baseGroup=6;
        }
    }
    static bool locked(const spatial::Strata::Layout &l,unsigned i) {
        double x=l.stationX(i),z=l.z[i/l.x.size()];
        return x>=bounds.lo.x && x<=bounds.hi.x && z>=bounds.lo.z && z<=bounds.hi.z;
    }
    static spatial::Box cell(spatial::Vec p,double side) {
        auto local=p-bounds.lo;
        auto snap=[&](double v){return side*std::floor(v/side);};
        auto lo=bounds.lo+spatial::Vec{snap(local.x),snap(local.y),snap(local.z)};
        return {lo,lo+spatial::Vec{side,side,side}};
    }
    static bool valid(spatial::Box b,bool movable=false) {
        double side=b.hi.x-b.lo.x;
        if(!(side>=fine && side<=TerrainScales::half))return false;
        int exponent;
        if(std::frexp(side,&exponent)!=.5)return false;
        return bounds.contains(b.lo) && b.hi.y<=bounds.hi.y && b.hi.x<=bounds.hi.x &&
               b.hi.z<=bounds.hi.z && b.hi.y-b.lo.y==side && b.hi.z-b.lo.z==side &&
               b.lo==cell(b.lo,movable?fine:side).lo;
    }
    static bool overlap(spatial::Box a,spatial::Box b) {
        for(int i=0;i<3;++i)if(a.lo[i]>=b.hi[i] || b.lo[i]>=a.hi[i])return false;
        return true;
    }
    // 10 bits each for local X and Z, 11 for Y. A V7 ramp sets
    // the high bit of the width. Earlier recipes reject this flag.
    static void write(spatial::records::Writer &w,spatial::Box b,bool wedge=false) {
        auto p=(b.lo-bounds.lo)*(1./fine);
        w.put(unsigned(p.x)|(unsigned(p.z)<<10)|(unsigned(p.y)<<20));
        w.put(unsigned((b.hi.x-b.lo.x)/fine)|(unsigned(wedge)<<31));
    }
    static spatial::Box read(spatial::records::Reader &r,bool &wedge) {
        unsigned k=r.get();
        spatial::Vec lo=bounds.lo+spatial::Vec{double(k&1023),double(k>>20),double((k>>10)&1023)}*fine;
        unsigned width=r.get();
        wedge=(width>>31)!=0;
        double s=(width&0x7fffffffu)*fine;
        return {lo,lo+spatial::Vec{s,s,s}};
    }
    // Keep the tool centre on the fine grid, including for a larger tool.
    static spatial::Box centered(spatial::Vec p,double side) {
        if(side==fine)return cell(p,side);
        auto c=cell(p,fine).lo;
        spatial::Vec r{side*.5,side*.5,side*.5};
        return {c-r,c+r};
    }
    // A ray from empty space can enter solid at the original surface
    // or by leaving a cut. Ignore internal faces shared by two cuts.
    template<class Solid> static std::optional<double> first(const spatial::CutSupport &cuts,
            spatial::Vec eye,spatial::Vec dir,double reach,Solid solid) {
        std::optional<double> best;
        if(!cuts.size())return best;
        dir=dir*(1./length(dir));
        auto interval=[&](spatial::Box b,bool ramp=false) {
            double t0=0.,t1=1.e30;
            for(int i=0;i<3;++i) {
                if(dir[i]==0.) {
                    if(eye[i]<b.lo[i] || eye[i]>=b.hi[i])return -1.;
                } else {
                    double a=(b.lo[i]-eye[i])/dir[i],c=(b.hi[i]-eye[i])/dir[i];
                    t0=std::max(t0,std::min(a,c));t1=std::min(t1,std::max(a,c));
                }
            }
            if(ramp) {
                double v=dir.y-dir.z;
                double from=(eye.y-b.lo.y)-(eye.z-b.lo.z);
                if(v==0 && from<0)return -1.;
                if(v>0)t0=std::max(t0,-from/v);
                if(v<0)t1=std::min(t1,-from/v);
            }
            return t1>t0 && t0<=reach?t1:-1.;
        };
        if(interval(bounds)<0)return best;
        auto to=eye+dir*reach;
        spatial::Box path{{std::min(eye.x,to.x),std::min(eye.y,to.y),std::min(eye.z,to.z)},
                          {std::max(eye.x,to.x),std::max(eye.y,to.y),std::max(eye.z,to.z)}};
        auto test=[&](const auto &page,bool ramp) {
            for(auto b:page) {
                double t=interval(b,ramp);
                if(t>=0 && t<=reach && (!best || t<*best) && solid(eye+dir*(t+1.e-7)))best=t;
            }
        };
        cuts.visit(path,[&](const auto &page){test(page,false);});
        cuts.visitRamps(path,[&](const auto &page){test(page,true);});
        return best;
    }
};
} // namespace formations
