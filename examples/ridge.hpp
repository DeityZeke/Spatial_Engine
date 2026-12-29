#pragma once
#include "cell_shapes.hpp"
#include "strata.hpp"

namespace formations {
enum class RidgeMode {coarse,refined,aligned,compound};

namespace ridge_detail {
// One section across the fin and one profile along its backbone. The
// flanks flare out into a skirt. Only the sculpted cap uses shape 5.
struct Profile {
    struct Station { double u,h; };
    std::vector<Station> section;
    std::array<double,33> spine{};
    explicit Profile(unsigned variant) {
        double radius=std::array{.625,.8125,1.125}[variant];
        // Scale the upper quadrant of a native cell to a unit cap.
        // Walk down the roof envelope, retaining all plane crossings.
        std::vector<Station> side{{0.,1.}};
        std::vector<spatial::Vec> planes;
        spatial::cellPlanes(5,[&](spatial::Vec n,double h){planes.push_back(n*(.5/h));});
        spatial::Vec prev{0,1,0};
        auto cap=[&](double x,double y){side.push_back({radius*x,.56+.44*y});};
        for(auto i=planes.rbegin();i!=planes.rend();++i) {
            double d=i->x*prev.y-prev.x*i->y;
            cap((prev.y-i->y)/d,(i->x-prev.x)/d);
            prev=*i;
        }
        cap(1.,(1.-prev.x)/prev.y);
        side.push_back({radius+.4,.24});
        side.push_back({radius+1.3,.10});
        side.push_back({4.,0.});
        for(size_t i=side.size()-1;i>0;--i)section.push_back({-side[i].u,side[i].h});
        section.insert(section.end(),side.begin(),side.end());
        // The first seed has a straight 18 m datum for ripple tests.
        // The other two have a narrow notch and a broad saddle.
        for(int v=-16;v<=16;++v) {
            int a=std::abs(v);
            double end=std::min(1.,(16-a)/7.);
            double h=6.;
            if(variant==1)h=6.5-.048*(v+7)-3.75*std::max(0.,1.-std::abs(v-2)/2.);
            if(variant==2)h=6.25-.035*(a-7)*(a-7)+.041*v;
            spine[v+16]=end*h;
        }
    }
    // Piecewise planar loft. Rising fractions s and t follow the
    // section and the backbone. The overlap of both ramps is min(s,t),
    // placing the join on the low-low to high-high station diagonal.
    double height(double u,double v) const {
        if(!(std::abs(u)<4. && std::abs(v)<16.))return 0.;
        auto b=std::upper_bound(section.begin(),section.end(),u,
                                [](double x,Station p){return x<p.u;});
        auto a=b-1;
        int j=int(std::floor(v));
        double s=(u-a->u)/(b->u-a->u),t=v-j;
        double h=spine[j+16],dh=spine[j+17]-h;
        return std::max(0.,a->h*(h+t*dh)+(b->h-a->h)*(s*h+std::min(s,t)*dh));
    }
};
inline const Profile &profile(unsigned seed) {
    static const Profile variants[]{Profile(0),Profile(1),Profile(2)};
    return variants[seed%3];
}
// Nonuniform stations only within the projected support's bounding
// rectangle. The tensor chart still pays for the two crossing strips.
inline std::vector<double> axis(bool refine,double centre,double extent) {
    std::vector<double> result;
    for(int i=-24;i<=24;++i) {
        result.push_back(i);
        if(refine && i+1>centre-extent && i<centre+extent)
            for(int j=1;j<4;++j)result.push_back(i+.25*j);
    }
    return result;
}
}

inline double ridgeHeight(double u,double v,unsigned seed) {
    return ridge_detail::profile(seed).height(u,v);
}

// The aligned frame is local to the feature. An instance transform
// places it in the scene. The controls sample that same placed shape
// from the unrotated frame. Each chart has a 48 m square flat apron.
inline spatial::Strata::Layout ridge(RidgeMode mode,double radians,double offset,unsigned seed) {
    using namespace spatial;
    records::valid(std::isfinite(radians) && std::abs(offset)<=4. &&
                   (mode==RidgeMode::coarse || mode==RidgeMode::refined || mode==RidgeMode::aligned));
    Strata::Layout l;
    l.bottom=-8;
    const auto &p=ridge_detail::profile(seed);
    double c=std::cos(radians),s=std::sin(radians);
    // Avoid refining an extra metre for the cosine residue at 90°.
    if(std::abs(c)<1.e-15)c=0.;
    if(std::abs(s)<1.e-15)s=0.;
    if(mode==RidgeMode::aligned) {
        for(int i=-24;i<-4;++i)l.x.push_back(i);
        for(auto a:p.section)l.x.push_back(a.u);
        for(int i=5;i<=24;++i)l.x.push_back(i);
        l.z=ridge_detail::axis(false,0,0);
        c=1.;s=offset=0.;
    } else {
        bool fine=mode==RidgeMode::refined;
        l.x=ridge_detail::axis(fine,offset*c,4.*std::abs(c)+16.*std::abs(s));
        l.z=ridge_detail::axis(fine,-offset*s,4.*std::abs(s)+16.*std::abs(c));
    }
    l.nodes.reserve(l.x.size()*l.z.size());
    for(double z:l.z)for(double x:l.x) {
        double y=p.height(c*x-s*z-offset,s*x+c*z);
        l.nodes.push_back({y,y,y,Rock::sandstone,Rock::sandstone,1,1});
    }
    return l;
}
} // namespace formations
