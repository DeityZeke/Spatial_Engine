#include "reachable.hpp"
#include <numeric>

namespace spatial {
namespace {
const ConvexSpace &poly(std::span<const SpaceRegion> regions,SpaceGraph::Node node) {
    return regions[node.region].free[node.piece];
}

// Links arrive in ascending sill order. A link has positive area below
// a stage if and only if its sill is strictly lower than the stage.
struct Flood {
    std::vector<size_t> parents;
    size_t joins{};
    explicit Flood(size_t n):parents(n) {std::iota(parents.begin(),parents.end(),0);}
    size_t root(size_t i) {
        while(parents[i]!=i) {
            parents[i]=parents[parents[i]];
            i=parents[i];
        }
        return i;
    }
    void join(const SpaceLink &edge) {
        auto a=root(edge.a),b=root(edge.b);
        if(a!=b) {
            parents[a]=b;
            ++joins;
        }
    }
};

// Adapt the settled basin's all-levels check to convex partitions.
// Immediately above each new floor all positive-volume parts must
// already form one pool. Between floors, links can only join pools.
bool onePool(const SpaceGraph &graph,std::span<const SpaceRegion> regions) {
    std::vector<double> floors;
    floors.reserve(graph.nodes.size());
    for(auto node:graph.nodes)floors.push_back(poly(regions,node).bounds().lo.y);
    std::sort(floors.begin(),floors.end());
    Flood f(floors.size());
    auto it=graph.links.begin();
    for(size_t count=0;count<floors.size();) {
        double y=floors[count];
        while(count<floors.size() && floors[count]==y)++count;
        while(it!=graph.links.end() && it->sill<=y)f.join(*it++);
        if(count!=f.joins+1)return false;
    }
    return true;
}

// Between vertex heights each section edge moves affinely with
// elevation. Its oriented triangle area is a quadratic in Bernstein
// form. A moving origin on the section keeps thin tips well-conditioned.
struct Section {
    double first{},middle{},last{};
    void add(const ConvexSpace &part,double low,double high) {
        Vec origin0,origin1;
        bool started=false;
        for(auto &face:part.faces) {
            Vec p0,q0,p1,q1;
            bool up=false,down=false;
            auto a=face.vertices.back();
            for(auto b:face.vertices) {
                bool rising=a.y<=low && b.y>=high;
                bool falling=b.y<=low && a.y>=high;
                if(rising || falling) {
                    auto x=rising?a:b,y=rising?b:a;
                    auto at=[&](double h) {
                        if(h==x.y)return x;
                        if(h==y.y)return y;
                        return x+(y-x)*((h-x.y)/(y.y-x.y));
                    };
                    auto start=at(low),end=at(high);
                    if(!started) {
                        origin0=start;
                        origin1=end;
                        started=true;
                    }
                    if(rising) {
                        up=true;
                        q0=start-origin0;
                        q1=end-origin1;
                    } else {
                        down=true;
                        p0=start-origin0;
                        p1=end-origin1;
                    }
                }
                a=b;
            }
            if(up && down) {
                first+=.5*cross(p0,q0).y;
                middle+=.25*(cross(p0,q1).y+cross(p1,q0).y);
                last+=.5*cross(p1,q1).y;
            }
        }
    }
};
} // namespace

std::optional<double> reachableCapacity(std::span<const SpaceRegion> regions,Vec seed,double stage) {
    if(!(seed.y<stage))return {};
    SpaceGraph graph(regions);
    if(!graph.known())return {};
    for(auto &r:regions)for(auto &s:r.solids)if(s.poly.contains(seed))return {};
    Flood flood(graph.nodes.size());
    for(auto &link:graph.links) {
        if(link.sill>=stage)break;
        flood.join(link);
    }
    std::optional<size_t> component;
    for(size_t i=0;i<graph.nodes.size();++i)if(poly(regions,graph.nodes[i]).contains(seed)) {
        auto id=flood.root(i);
        if(component && *component!=id)return {};
        component=id;
    }
    if(!component)return {};
    double total=0;
    for(size_t i=0;i<graph.nodes.size();++i)if(flood.root(i)==*component) {
        const auto &part=poly(regions,graph.nodes[i]);
        if(part.bounds().hi.y<=stage)total+=part.volume();
        else {
            auto clipped=part;
            if(clipped.clip({0,1,0},{0,stage,0}))total+=clipped.volume();
        }
    }
    return total;
}

std::optional<CapacityCurve> CapacityCurve::make(std::span<const SpaceRegion> regions) {
    SpaceGraph graph(regions);
    if(!graph.known() || graph.components!=1 || !onePool(graph,regions))return {};
    std::vector<double> levels;
    for(auto node:graph.nodes)for(auto &face:poly(regions,node).faces)
        for(auto p:face.vertices) {
            if(!std::isfinite(p.y) || levels.size()==1'048'576)return {};
            levels.push_back(p.y);
        }
    std::sort(levels.begin(),levels.end());
    levels.erase(std::unique(levels.begin(),levels.end()),levels.end());
    if(levels.size()<2 || levels.size()>65536)return {};
    std::vector<Section> sections(levels.size()-1);
    size_t work=16'777'216;
    double expected=0.;
    for(auto node:graph.nodes) {
        const auto &part=poly(regions,node);
        expected+=part.volume();
        auto bounds=part.bounds();
        size_t first=std::lower_bound(levels.begin(),levels.end(),bounds.lo.y)-levels.begin();
        size_t edges=0;
        for(auto &face:part.faces)edges+=face.vertices.size();
        for(size_t i=first;levels[i]<bounds.hi.y;++i) {
            if(work<edges)return {};
            work-=edges;
            sections[i].add(part,levels[i],levels[i+1]);
        }
    }
    CapacityCurve result;
    double sum=0.;
    for(size_t i=0;i<sections.size();++i) {
        auto [p,q,r]=sections[i];
        // Coplanar seams can introduce consecutive representable
        // heights from different clips. Collapse equal vertical spans
        // before accumulating volume, so sub-ulp increments survive.
        double floor=levels[i];
        if(p==q && q==r)while(i+1<sections.size()) {
            auto &next=sections[i+1];
            if(next.first!=p || next.middle!=p || next.last!=p)break;
            ++i;
        }
        // On a convex part the two endpoint areas and mixed area
        // are nonnegative. Refuse nonmonotone or unresolved curves.
        if(!(p>=0 && q>=0 && r>=0))return {};
        double h=levels[i+1]-floor;
        double a=h*p,b=h*(q-p),c=h*((r-q)-(q-p))/3.;
        double full=sum+(a+(b+c));
        if(!(full>sum && std::isfinite(full)))return {};
        result.bands.push_back({floor,levels[i+1],sum,full,a,b,c});
        sum=full;
    }
    if(!(std::abs(expected-sum)<=1.e-9*expected))return {};
    return result;
}

double CapacityCurve::capacity(double y) const {
    if(std::isnan(y))throw std::invalid_argument("invalid elevation");
    if(y<=bottom() || bands.empty())return 0.;
    if(y>=top())return bands.back().full;
    auto &s=*std::upper_bound(bands.begin(),bands.end(),y,
        [](double y,const Band &b){return y<b.ceiling;});
    double t=(y-s.floor)/(s.ceiling-s.floor);
    return std::clamp(s.base+t*(s.a+t*(s.b+t*s.c)),s.base,s.full);
}

double CapacityCurve::area(double y) const {
    if(std::isnan(y))throw std::invalid_argument("invalid elevation");
    if(y<bottom() || y>=top())return 0.;
    auto &s=*std::upper_bound(bands.begin(),bands.end(),y,
        [](double y,const Band &b){return y<b.ceiling;});
    double h=s.ceiling-s.floor,t=(y-s.floor)/h;
    return std::max(0.,(s.a+t*(2*s.b+t*3*s.c))/h);
}

double CapacityCurve::level(double volume) const {
    if(std::isnan(volume))throw std::invalid_argument("invalid inventory");
    if(volume<=0 || bands.empty())return bottom();
    if(volume>=bands.back().full)return top();
    auto &s=*std::lower_bound(bands.begin(),bands.end(),volume,
        [](const Band &b,double v){return b.full<v;});
    if(volume==s.full)return s.ceiling;
    double v=volume-s.base,t;
    if(s.c==0.) {
        // Rationalized quadratic root also covers tips with zero area.
        t=s.b==0.?v/s.a:2*v/(s.a+std::sqrt(std::max(0.,s.a*s.a+4*s.b*v)));
    } else {
        double lo=0,hi=1;
        for(int i=0;i<56;++i) {
            double u=.5*(lo+hi);
            if(u*(s.a+u*(s.b+u*s.c))<v)lo=u;
            else hi=u;
        }
        t=.5*(lo+hi);
    }
    return std::lerp(s.floor,s.ceiling,std::clamp(t,0.,1.));
}
} // namespace spatial
