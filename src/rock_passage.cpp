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
double RockPassage::floorAt(Vec p) const {
    if(std::abs(p.x-origin.x)>=web)return origin.y;
    return origin.y+sill+grade*(p.z-origin.z-offset);
}
double RockPassage::clearance(Vec p,bool open) const {
    auto v=p-origin;
    if(std::abs(v.x)>reach)return 0;
    if(std::abs(v.x)<web)return open?cut.roof(v.z-offset):0;
    return bore.roof(v.z);
}
bool RockPassage::inside(Vec p,bool open) const {
    double floor=floorAt(p);
    return p.y>=floor && p.y<floor+clearance(p,open);
}
double RockPassage::spillHeight() const {
    return origin.y+sill-std::abs(grade)*cut.halfWidth;
}
std::optional<double> RockPassage::first(Vec eye,Vec d,double limit,bool open,
                                         const std::function<bool(Vec)> &solid) const {
    records::valid(length(d)>0 && std::isfinite(length(d)+limit+length(eye)) && limit>=0);
    d=d*(1./length(d));
    Vec o=eye-origin;
    double dz=std::abs(grade)*cut.halfWidth;
    if(std::abs(o.z)>limit+std::max(bore.halfWidth,std::abs(offset)+cut.halfWidth) ||
       std::abs(o.x)>limit+reach || o.y<std::min(0.,sill-dz)-limit ||
       o.y>limit+std::max(bore.height,sill+dz+cut.height))return {};
    std::optional<double> best;
    auto span=[&](const Section &s,double left,double right,Vec start,Vec rate) {
        double lo=-1e30,hi=1e30;
        auto plane=[&](double distance,double speed) {
            if(std::abs(speed)<1.e-12) {if(distance<0)lo=1.e30;}
            else if(speed>0)hi=std::min(hi,distance/speed);
            else lo=std::max(lo,distance/speed);
        };
        plane(start.x-left,-rate.x);plane(right-start.x,rate.x);plane(start.y,-rate.y);
        for(double side:{1.,-1.}) {
            plane(s.halfWidth-start.z*side,rate.z*side);
            for(auto [k,h]:s.limits)plane(h+k*side*start.z-start.y,rate.y-k*side*rate.z);
        }
        if(hi<=lo)return;
        for(double t:{lo,hi})if(t>=0 && t<=limit && (!best || t<*best)) {
            Vec p=eye+d*t;
            auto rock=[&](Vec q){return !inside(q,open) && solid(q);};
            if(rock(p+d*.000001)!=rock(p-d*.000001))best=t;
        }
    };
    span(bore,-reach,-web,o,d);span(bore,web,reach,o,d);
    if(open) {
        // Transform the complete ray to the cut's unsheared coordinates.
        // Keep the transformed rate unnormalised so t stays in metres.
        double w=o.z-offset;
        span(cut,-web,web,{o.x,o.y-sill-grade*w,w},{d.x,d.y-grade*d.z,d.z});
    }
    return best;
}
namespace {
// Clip a graph triangle by affine inequalities. A fan integral of
// linear height over XZ is area times the average corner value.
// A convex clip adds at most one vertex. Start at three, then allow
// four strip planes, up to nine competing roof planes and three height
// cuts. Coalesce exact endpoints when an edge passes through a vertex.
struct Polygon {
    std::array<Vec,19> points;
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
// Integrate both YZ halves in their own section frame. The shear that
// tilts the sill preserves area, with level measured above its centre.
double sectionArea(const RockPassage::Section &s,double grade,double level) {
    records::valid(!s.limits.empty() && s.limits.size()<=10);
    double total=0;
    for(double sign:{-1.,1.}) {
        Polygon p;
        p.append({0,0,0});p.append({0,s.height,0});
        p.append({0,s.height,s.halfWidth});p.append({0,0,s.halfWidth});
        for(auto [k,h]:s.limits)p=clip(p,[&](Vec v){return h+k*v.z-v.y;});
        p=clip(p,[&](Vec v){return level-sign*grade*v.z-v.y;});
        for(size_t i=2;i<p.size();++i)total+=.5*cross(p[i-1]-p[0],p[i]-p[0]).x;
    }
    return total;
}
}
double RockPassage::cutArea() const {
    return sectionArea(cut,0.,cut.height);
}
double RockPassage::cutVolumeBelow(double absoluteY) const {
    records::valid(std::isfinite(absoluteY));
    if(absoluteY<=spillHeight())return 0.;
    return 2.*web*sectionArea(cut,grade,absoluteY-origin.y-sill);
}
Strata::Ledger RockPassage::removed(const Strata &chart,bool apertureOnly) const {
    auto &layout=chart.layout();
    auto &beds=layout.beds;
    double rise=apertureOnly?grade:0.,base=apertureOnly?sill:0.;
    auto centre=origin;
    if(apertureOnly)centre.z+=offset;
    Strata::Ledger result{};
    auto &section=apertureOnly?cut:bore;
    double low=base-std::abs(rise)*section.halfWidth,high=base+std::abs(rise)*section.halfWidth;
    records::valid(!beds.empty() && origin.y+low>=chart.layout().bottom);
    records::valid(!section.limits.empty() && section.limits.size()<=10);
    Vec extent{apertureOnly?web:reach,0,section.halfWidth};
    double datum=centre.x*layout.dipX+centre.z*layout.dipZ;
    double spread=extent.x*std::abs(layout.dipX)+extent.z*std::abs(layout.dipZ);
    chart.visitProjected(centre-extent,centre+extent,[&](const Strata::Face &f) {
        auto [a,b,c]=f.triangle;
        a=a-centre;b=b-centre;c=c-centre;
        if(std::min({a.z,b.z,c.z})>=section.halfWidth || std::max({a.z,b.z,c.z})<=-section.halfWidth ||
           std::min({a.x,b.x,c.x})>=extent.x || std::max({a.x,b.x,c.x})<=-extent.x ||
           std::max({a.y,b.y,c.y})<=low)return;
        for(double sign:{-1.,1.}) {
            Polygon tri;
            for(auto v:{a,b,c})tri.append({v.x,v.y,v.z*sign});
            auto p=clip(tri,[](Vec v){return v.z;});
            p=clip(p,[&](Vec v){return section.halfWidth-v.z;});
            auto floor=[&](Vec v){return base+sign*rise*v.z;};
            p=clip(p,[&](Vec v){return v.y-floor(v);});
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
                    // At each XZ point integrate the overlap of [bed,face]
                    // with [floor,top]. Discard faces below the floor and
                    // beds above the top first. Subtract the two excesses
                    // from the positive face-to-bed height. A reversed
                    // ceiling contributes the same integral negatively.
                    auto top=[&](Vec v){return floor(v)+roof(v);};
                    auto above=[&](double y,bool baseline=false) {
                        if(!baseline && y-spread>=high+section.height)return 0.;
                        // Local Z was reflected for one shoulder. Reflect
                        // the dip as well, keeping the physical bed fixed.
                        bool below=baseline || y+spread<=low;
                        auto bed=[&](Vec v) {
                            return below?low:y+v.x*layout.dipX+v.z*sign*layout.dipZ;
                        };
                        auto q=clip(segment,[&](Vec v){return top(v)-bed(v);});
                        double amount=integral(q,[&](Vec v){return v.y-bed(v);})-
                                      integral(q,[&](Vec v){return v.y-top(v);});
                        if(y-spread<high)amount-=integral(q,[&](Vec v){return floor(v)-bed(v);});
                        return amount;
                    };
                    double lower=above(low,true);
                    for(size_t j=0;j<beds.size();++j) {
                        auto upper=j+1==beds.size()?0.:above(beds[j+1].base+datum-origin.y);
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
