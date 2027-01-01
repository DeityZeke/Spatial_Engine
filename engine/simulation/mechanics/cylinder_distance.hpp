#pragma once
#include "spatial.hpp"
#include <limits>

namespace spatial::mechanics::detail {
// Finite flat-ended cylinders. Axes are unit vectors. A positive gap
// certifies separation on the returned plane. An empty result means
// separation beyond reach, not an unresolved intersection.
struct Solid {Vec c,axis; double radius,half;};
struct Plane {Vec point,normal; double gap; bool end;};
inline Vec support(const Solid &s,Vec n) {
    double axial=dot(n,s.axis);
    auto d=n-s.axis*axial;
    double len=std::sqrt(dot(d,d));
    return s.c+s.axis*(axial>0?s.half:axial<0?-s.half:0)+
           (len>1e-14?d*(s.radius/len):Vec{});
}
struct Witness {
    Vec delta,first;
    Witness operator+(Witness b) const {return {delta+b.delta,first+b.first};}
    Witness operator*(double k) const {return {delta*k,first*k};}
};

// Closest point in the convex hull of up to four support pairs. For
// separated solids a vertex, edge or triangle always suffices. Preserve
// barycentric weights on the first cylinder for the contact witness.
inline Witness reduce(std::array<Witness,4> &simplex,int &count) {
    double best=std::numeric_limits<double>::infinity();
    Witness result{};
    unsigned mask=0;
    auto offer=[&](Witness w,unsigned subset) {
        auto sq=dot(w.delta,w.delta);
        if(sq<best) {best=sq;result=w;mask=subset;}
    };
    for(int i=0;i<count;++i) {
        auto p=simplex[i].delta;
        offer(simplex[i],1u<<i);
        for(int j=i+1;j<count;++j) {
            auto u=simplex[j].delta-p;
            double a=dot(u,u),b=-dot(u,p);
            if(b>0 && b<a) offer(simplex[i]*(1-b/a)+simplex[j]*(b/a),(1u<<i)|(1u<<j));
            for(int k=j+1;k<count;++k) {
                auto v=simplex[k].delta-p;
                double c=dot(u,v),d=dot(v,v),e=-dot(v,p),det=a*d-c*c;
                if(det<=0) continue;
                double x=(b*d-e*c)/det,y=(e*a-b*c)/det;
                if(x>0 && y>0 && x+y<1)
                    offer(simplex[i]*(1-x-y)+simplex[j]*x+simplex[k]*y,(1u<<i)|(1u<<j)|(1u<<k));
            }
        }
    }
    int n=0;
    for(int i=0;i<count;++i) if(mask&(1u<<i)) simplex[n++]=simplex[i];
    count=n;
    return result;
}

// Also supports the whole translation of B with both phases frozen.
// A deep overlap or an unresolved search must fail closed.
inline std::optional<Plane> approach(Solid a,Solid b,double reach,Vec sweep={}) {
    Vec d=b.c-a.c;
    auto extent=[](Solid s,Vec n) {
        auto r=cross(s.axis,n);
        return s.half*std::abs(dot(s.axis,n))+s.radius*std::sqrt(dot(r,r));
    };
    auto rejects=[&](Vec n) {
        double x=dot(d,n),y=x+dot(sweep,n);
        double limit=extent(a,n)+extent(b,n)+reach;
        return std::min(x,y)>limit || std::max(x,y)<-limit;
    };
    if(rejects(a.axis) || rejects(b.axis)) return {};
    Vec w=cross(a.axis,b.axis);
    double sq=dot(w,w);
    if(sq>1e-16) {
        double separation=dot(w,d);
        double end=separation+dot(w,sweep);
        double bound=a.radius+b.radius+reach;
        if(separation*end>0 && std::min(separation*separation,end*end)>bound*bound*sq) return {};
        // Closest points of the two lines, valid only inside both spans.
        double x=dot(cross(d,b.axis),w)/sq,y=dot(cross(d,a.axis),w)/sq;
        if(std::abs(x)<=a.half && std::abs(y)<=b.half && separation!=0) {
            Vec n=w*((separation<0?-1:1)/std::sqrt(sq));
            double gap=dot(d,n)-a.radius-b.radius;
            if(dot(sweep,n)>=0) return Plane{a.c+a.axis*x+n*a.radius,n,gap,false};
        }
    }
    // A flat cap can touch the extreme point of the other solid.
    // Handle this exactly, including a zero starting gap.
    if(sweep==Vec{}) for(int i=0;i<2;++i) {
        auto cap=i?b:a,other=i?a:b;
        Vec n=cap.axis*(dot(other.c-cap.c,cap.axis)<0?-1.:1.);
        Vec tip=support(other,n*(-1));
        double gap=dot(tip-cap.c,n)-cap.half;
        Vec onCap=tip-n*gap,radial=onCap-cap.c-n*cap.half;
        if(dot(radial,radial)<=cap.radius*cap.radius && gap>=-1e-10)
            return Plane{i?tip:onCap,i?n*(-1):n,gap,true};
    }
    // GJK distance for caps and rims. The distance between witnesses is
    // an upper bound, the separating support plane supplies a lower bound.
    auto pair=[&](Vec n) {
        Vec p=support(a,n),q=support(b,n*(-1));
        if(dot(sweep,n)<0) q=q+sweep;
        return Witness{q-p,p};
    };
    std::array<Witness,4> simplex;
    int count=1;
    auto near=simplex[0]=pair({1,0,0});
    Plane best{{},{},-1e100,true};
    for(int pass=0;pass<64;++pass) {
        double upper=std::sqrt(dot(near.delta,near.delta));
        if(upper<1e-13) break;
        auto n=near.delta*(1/upper);
        auto p=pair(n);
        double lower=dot(p.delta,n);
        if(lower>reach) return {};
        if(lower>best.gap) best={near.first,n,lower,true};
        if(upper-best.gap<1e-10) return best;
        simplex[count++]=p;
        near=reduce(simplex,count);
    }
    if(best.gap>=0) return best;
    throw std::invalid_argument("overlap or indeterminate cylinder distance");
}
} // namespace spatial::mechanics::detail
