#include "rock_passage.hpp"
#include "cell_shapes.hpp"

namespace spatial {
RockPassage::Section RockPassage::Section::shoulder(double width,double height,double r,unsigned shape) {
    records::valid((shape==2 || shape==5) && r>0 && width>=r && height>=r &&
                   std::isfinite(width+height+r));
    Section s{width,height,{{0,height}}};
    // Shape 5 has its quarter round centred on the cell origin. Shape 2
    // runs from one cell corner to the other, mirrored around the bore.
    cellPlanes(shape,[&](Vec n,double h) {
        double a=std::abs(n.x)/n.y,scale=shape==5?2*r:r;
        double shift=scale*.5;
        s.limits.push_back({-a,height-shift+a*(width-shift)+scale*h/n.y});
    });
    return s;
}
double RockPassage::Section::roof(double z) const {
    if(std::abs(z)>halfWidth)return 0;
    double h=height;
    for(auto l:limits)h=std::min(h,l.intercept+l.slope*std::abs(z));
    return h;
}
bool RockPassage::spans(Vec p) const {
    auto v=p-origin;
    return std::abs(v.x)<=reach && std::abs(v.z)<=bore.halfWidth;
}
double RockPassage::clearance(Vec p,bool open) const {
    auto v=p-origin;
    if(std::abs(v.x)>reach)return 0;
    if(std::abs(v.x)<web)return open?cut.roof(v.z):0;
    return bore.roof(v.z);
}
bool RockPassage::inside(Vec p,bool open) const {
    return p.y>=origin.y && p.y<origin.y+clearance(p,open);
}
std::optional<double> RockPassage::first(Vec eye,Vec d,double limit,bool open,
                                         const std::function<bool(Vec)> &solid) const {
    records::valid(length(d)>0 && std::isfinite(length(d)+limit+length(eye)) && limit>=0);
    d=d*(1./length(d));
    Vec o=eye-origin;
    if(std::abs(o.z)>limit+bore.halfWidth || std::abs(o.x)>limit+reach ||
       o.y< -limit || o.y>limit+bore.height)return {};
    std::optional<double> best;
    auto span=[&](const Section &s,double left,double right) {
        double lo=-1e30,hi=1e30;
        auto plane=[&](double offset,double rate) {
            if(std::abs(rate)<1.e-12) {if(offset<0)lo=1.e30;}
            else if(rate>0)hi=std::min(hi,offset/rate);
            else lo=std::max(lo,offset/rate);
        };
        plane(o.x-left,-d.x);plane(right-o.x,d.x);plane(o.y,-d.y);
        for(double side:{1.,-1.}) {
            plane(s.halfWidth-o.z*side,d.z*side);
            for(auto [k,h]:s.limits)plane(h+k*side*o.z-o.y,d.y-k*side*d.z);
        }
        if(hi<=lo)return;
        for(double t:{lo,hi})if(t>=0 && t<=limit && (!best || t<*best)) {
            Vec p=eye+d*t;
            auto rock=[&](Vec q){return !inside(q,open) && solid(q);};
            if(rock(p+d*.000001)!=rock(p-d*.000001))best=t;
        }
    };
    span(bore,-reach,-web);span(bore,web,reach);
    if(open)span(cut,-web,web);
    return best;
}
namespace {
// Clip a graph triangle by affine inequalities. A fan integral of
// linear height over XZ is area times the average corner value.
// A convex clip adds at most one vertex. Start at three, then allow
// four strip planes, up to nine competing roof planes and two height
// cuts. Coalesce exact endpoints when an edge passes through a vertex.
struct Polygon {
    std::array<Vec,18> points;
    size_t n{};
    void append(Vec p) {
        if(n && points[n-1]==p)return;
        records::valid(n<points.size());
        points[n++]=p;
    }
    auto begin() const {return points.begin();}
    auto end() const {return begin()+n;}
    Vec operator[](size_t i) const {return points[i];}
    size_t size() const {return n;}
};
template<class F> Polygon clip(const Polygon &p,F signedDistance) {
    Polygon out;
    if(!p.size())return out;
    Vec a=p[p.size()-1];
    double u=signedDistance(a);
    for(Vec b:p) {
        double v=signedDistance(b);
        if((v<0 && u>0) || (v>0 && u<0))out.append(a+(b-a)*(u/(u-v)));
        if(v>=0)out.append(b);
        a=b;u=v;
    }
    return out;
}
template<class F> double integral(const Polygon &input,F f) {
    auto p=clip(input,f);
    double sum=0;
    for(size_t i=2;i<p.size();++i)
        sum+=cross(p[i-1]-p[0],p[i]-p[0]).y*(f(p[0])+f(p[i-1])+f(p[i]))/6.;
    return sum;
}
}
Strata::Ledger RockPassage::removed(const Strata &chart,bool apertureOnly) const {
    auto &beds=chart.layout().beds;
    records::valid(!beds.empty() && origin.y>=chart.layout().bottom);
    Strata::Ledger result{};
    auto &section=apertureOnly?cut:bore;
    records::valid(!section.limits.empty() && section.limits.size()<=10);
    Vec extent{apertureOnly?web:reach,0,section.halfWidth};
    chart.visitProjected(origin-extent,origin+extent,[&](const Strata::Face &f) {
        auto [a,b,c]=f.triangle;
        a=a-origin;b=b-origin;c=c-origin;
        if(std::min({a.z,b.z,c.z})>=section.halfWidth || std::max({a.z,b.z,c.z})<=-section.halfWidth ||
           std::min({a.x,b.x,c.x})>=reach || std::max({a.x,b.x,c.x})<=-reach || std::max({a.y,b.y,c.y})<=0)return;
        for(double sign:{-1.,1.}) {
            Polygon tri;
            for(auto v:{a,b,c})tri.append({v.x,v.y,v.z*sign});
            auto p=clip(tri,[](Vec v){return v.z;});
            p=clip(p,[&](Vec v){return section.halfWidth-v.z;});
            if(p.size()<3)continue;
            auto strip=[&](double left,double right){
                auto part=clip(p,[&](Vec v){return v.x-left;});
                part=clip(part,[&](Vec v){return right-v.x;});
                if(part.size()<3)return;
                for(auto [k,h]:section.limits) {
                    auto roof=[&](Vec v){return h+k*v.z;};
                    auto segment=part;
                    for(auto l:section.limits)if(k!=l.slope)
                        segment=clip(segment,[&](Vec v){return l.intercept+l.slope*v.z-roof(v);});
                    if(segment.size()<3)continue;
                    // Signed volume between this boundary and y, clipped
                    // at the crown. Ceilings contribute with negative area.
                    auto above=[&](double y) {
                        if(y>=section.height)return 0.;
                        y=std::max(0.,y);
                        auto q=clip(segment,[&](Vec v){return roof(v)-y;});
                        return integral(q,[&](Vec v){return v.y-y;})-
                               integral(q,[&](Vec v){return v.y-roof(v);});
                    };
                    double lower=above(0);
                    for(size_t j=0;j<beds.size();++j) {
                        auto upper=j+1==beds.size()?0.:above(beds[j+1].base-origin.y);
                        result[unsigned(beds[j].rock)].volume+=sign*(lower-upper);
                        lower=upper;
                    }
                }
            };
            if(apertureOnly)strip(-web,web);
            else {strip(-reach,-web);strip(web,reach);}
        }
    });
    for(unsigned j=1;j<result.size();++j)
        result[j]=Geology::inventory(Rock(j),std::max(0.,result[j].volume));
    return result;
}
} // namespace spatial
