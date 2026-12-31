#pragma once
#include "dry_fork.hpp"
#include "channel_flux.hpp"

namespace formations::wash {
// Integrate the exact free space above each triangle. The minimum bed
// on a row is at its exit. Reject a disconnected wet pocket rather
// than applying a single stage to hydraulically isolated depressions.
inline spatial::CapacityCurve measure(const Landscape &land,int x,int z,int right,int end,double top,const Delta *edit=nullptr) {
    using namespace spatial;
    using records::valid;
    std::vector<SpaceRegion> parts;
    auto point=[&](int i,int j) {
        return Vec{double(Landscape::x0+i*Landscape::pitch),edit?edit->height(land,i,j):land.height(i,j),
                   double(Landscape::z0+j*Landscape::pitch)};
    };
    for(int j=(z-Landscape::z0)/Landscape::pitch;j<(end-Landscape::z0)/Landscape::pitch;++j)
    for(int i=(x-Landscape::x0)/Landscape::pitch;i<(right-Landscape::x0)/Landscape::pitch;++i) {
        auto a=point(i,j),b=point(i+1,j),c=point(i+1,j+1),d=point(i,j+1);
        auto low=std::min({a.y,b.y,c.y,d.y});
        if(low>=top)continue;
        SpaceRegion part{{{a.x,low-1.,a.z},{c.x,top,c.z}},{},SpaceStatus::known,{},{}};
        for(bool lower:{true,false}) {
            auto prism=ConvexSpace::box(part.region);
            valid(prism.clip(lower?Vec{-1,0,1}:Vec{1,0,-1},a));
            auto normal=cross((lower?b:d)-a,c-a);
            if(normal.y<0)normal=normal*(-1.);
            auto air=prism;
            if(air.clip(normal*(-1.),a))part.free.push_back(std::move(air));
            valid(prism.clip(normal,a));
            part.solids.push_back({std::move(prism),1});
        }
        parts.push_back(std::move(part));
    }
    auto v=CapacityCurve::make(parts);
    if(!v)throw std::invalid_argument("Dry Fork needs a connected cross section");
    return std::move(*v);
}

struct Pair {spatial::shallow::Flux main{},take{};};
inline Pair crossSection(std::span<const double> a,double low,double high,double vlo,double vhi,bool block,bool takePort) {
    using namespace spatial;
    constexpr int pitch=DryFork::pitch;
    Pair sum;
    auto &[main,take]=sum;
    for(unsigned i=0;i+1<a.size();++i) {
        double l=std::min(a[i],a[i+1]),h=std::max(a[i],a[i+1]);
        if(l>=std::max(low,high))continue;
        bool port=takePort && DryFork::x0+pitch*i==860;
        // Split an inclined segment at the two shorelines. Integrate
        // normal shallow-water flux at both Gauss points per wet span.
        auto sample=[&](double bed,double w) {
            double da=std::max(0.,low-bed),db=std::max(0.,high-bed);
            double ua=da?vlo:0.,ub=db?vhi:0.;
            auto f=shallow::interfaceFlux(da,db,ua,ub,0.,block || port?0.:1.);
            if(port) {
                auto split=shallow::interfaceFlux(da,0.,ua,0.,0.,1.);
                take.q+=w*split.q;
                take.left+=w*split.left;
                f.left=0.;
            }
            main.q+=w*f.q;
            main.left+=w*f.left;
            main.right+=w*f.right;
        };
        if(l==h)sample(l,pitch);
        else {
            double y=l;
            for(double top:{std::min(low,high),std::max(low,high)}) {
                double z=std::min(top,h);
                if(z<=y)continue;
                double m=.5*(y+z),r=.5*(z-y),w=r*pitch/(h-l);
                sample(m-.5773502691896258*r,w);sample(m+.5773502691896258*r,w);
                y=z;
            }
        }
    }
    return sum;
}
} // namespace formations::wash
