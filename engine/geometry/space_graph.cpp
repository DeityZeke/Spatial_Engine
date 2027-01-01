#include "space_query.hpp"
#include <numeric>

namespace spatial {
std::optional<double> SpaceRegion::capacity(double below) const {
    if(!known() || std::isnan(below))return {};
    double sum=0;
    for(const auto &part:free) {
        auto bounds=part.bounds();
        if(below<=bounds.lo.y)continue;
        if(below>=bounds.hi.y)sum+=part.volume();
        else {
            auto wet=part;
            if(wet.clip({0,1,0},{0,below,0}))sum+=wet.volume();
        }
    }
    return sum;
}

std::optional<double> SpaceRegion::occupied(std::optional<unsigned> material) const {
    if(!known())return {};
    double sum=0;
    for(const auto &solid:solids)
        if(!material || *material==solid.material)sum+=solid.poly.volume();
    return sum;
}

namespace {
struct Groups {
    std::vector<size_t> parent;
    explicit Groups(size_t n):parent(n) {std::iota(parent.begin(),parent.end(),size_t{});}
    size_t root(size_t i) {
        while(parent[i]!=i) {
            parent[i]=parent[parent[i]];
            i=parent[i];
        }
        return i;
    }
    void join(const SpaceLink &link) {parent[root(link.b)]=root(link.a);}
};

struct Part {
    const ConvexSpace *poly;
    size_t node;
    std::optional<unsigned> material; // empty for a free part
};
struct Stop {SpaceStatus status;}; // Also interrupts a dense bounds traversal.
constexpr size_t maxParts=65536;

double measure(Box box) {
    auto d=box.hi-box.lo;
    double v=d.x*d.y*d.z;
    if(!(d.x>0 && d.y>0 && d.z>0 && v>0 && std::isfinite(v)))throw Stop{SpaceStatus::invalid};
    return v;
}

int sharedAxes(Box a,Box b) {
    int positive=0;
    for(int i=0;i<3;++i)positive+=std::min(a.hi[i],b.hi[i])>std::max(a.lo[i],b.lo[i]);
    return positive;
}
} // namespace

SpaceGraph::SpaceGraph(std::span<const SpaceRegion> input):regions(input) {
    if(regions.empty())return;
    if(regions.size()>maxParts) {status=SpaceStatus::limit;return;}
    std::map<DomainId,SpaceStamp> stamps;
    std::map<DomainId,Revision> generations;
    std::vector<Box> supports,bounds;
    std::vector<Part> parts;
    size_t candidates=4'194'304,tests=67'108'864;
    try {
        for(const auto &region:regions) {
            if(!region.known())throw Stop{region.status};
            auto [owner,geometry,edits,group]=region.stamp;
            if(group && generations.emplace(group,edits).first->second!=edits)
                throw Stop{SpaceStatus::invalid};
            if(stamps.emplace(region.stamp.owner,region.stamp).first->second!=region.stamp)
                throw Stop{SpaceStatus::invalid};
            measure(region.region);
            supports.push_back(region.region);
        }
        candidatePairs(supports,PairSearch::hierarchy,[&](size_t a,size_t b){
            if(!candidates--)throw Stop{SpaceStatus::limit};
            if(sharedAxes(supports[a],supports[b])==3)throw Stop{SpaceStatus::invalid};
        });

        for(size_t i=0;i<regions.size();++i) {
            const auto &region=regions[i];
            double total=0;
            auto add=[&](const ConvexSpace &poly,std::optional<unsigned> material,size_t piece){
                if(parts.size()>=maxParts || poly.faces.size()>128)throw Stop{SpaceStatus::limit};
                for(const auto &face:poly.faces) {
                    if(face.vertices.size()>256)throw Stop{SpaceStatus::limit};
                    if(face.vertices.size()<3)throw Stop{SpaceStatus::invalid};
                }
                Box b=poly.bounds();
                measure(b);
                for(int d=0;d<3;++d)
                    if(b.lo[d]<region.region.lo[d] || b.hi[d]>region.region.hi[d])
                        throw Stop{SpaceStatus::invalid};
                double volume=poly.volume();
                if(!(volume>0 && std::isfinite(volume)))throw Stop{SpaceStatus::invalid};
                total+=volume;
                parts.push_back({&poly,nodes.size(),material});
                bounds.push_back(b);
                if(!material)nodes.push_back({i,piece,0});
            };
            for(size_t j=0;j<region.free.size();++j)add(region.free[j],{},j);
            for(const auto &solid:region.solids)add(solid.poly,solid.material,0);
            // The provider owns convexity and disjointness within a support.
            // Catch incomplete partitions before publishing any links.
            double expected=measure(region.region);
            if(std::abs(total-expected)>1.e-8*expected)throw Stop{SpaceStatus::invalid};
        }
        candidatePairs(bounds,PairSearch::hierarchy,[&](size_t a,size_t b){
            if(!candidates--)throw Stop{SpaceStatus::limit};
            if(parts[a].material && parts[b].material)return;
            if(sharedAxes(bounds[a],bounds[b])<2)return; // line or point
            if(parts[b].material)std::swap(a,b); // rock first for outward normals
            auto &p=parts[a],&q=parts[b];
            size_t comparisons=p.poly->faces.size()*q.poly->faces.size();
            if(comparisons>tests)throw Stop{SpaceStatus::limit};
            tests-=comparisons;
            for(const auto &f:p.poly->faces)for(const auto &g:q.poly->faces) {
                if(dot(f.normal,g.normal)>=0)continue;
                auto shared=f.overlap(g);
                if(shared.vertices.empty())continue;
                if(p.material)walls.push_back({q.node,*p.material,std::move(shared)});
                else {
                    auto [lo,hi]=std::minmax_element(shared.vertices.begin(),shared.vertices.end(),
                                                     [](Vec x,Vec y){return x.y<y.y;});
                    double sill=lo->y,top=hi->y;
                    links.push_back({p.node,q.node,std::move(shared),sill,top});
                }
            }
        });
    } catch(Stop stop) {
        nodes.clear();
        links.clear();
        walls.clear();
        status=stop.status;
        return;
    }

    std::sort(links.begin(),links.end(),[](auto &a,auto &b){return a.sill<b.sill;});
    Groups groups(nodes.size());
    for(auto &link:links)groups.join(link);
    std::vector<size_t> labels(nodes.size(),nodes.size());
    for(size_t i=0;i<nodes.size();++i) {
        auto &id=labels[groups.root(i)];
        if(id==nodes.size())id=components++;
        nodes[i].component=id;
    }
    status=SpaceStatus::known;
}

std::optional<double> SpaceGraph::aperture(size_t a,size_t b,double below) const {
    if(!known() || a>=regions.size() || b>=regions.size() || a==b || std::isnan(below))return {};
    double area=0;
    for(const auto &link:links) {
        size_t i=nodes[link.a].region,j=nodes[link.b].region;
        if(((a==i && b==j) || (a==j && b==i)) && below>link.sill)
            area+=below>=link.top?link.opening.area():link.opening.below(below);
    }
    return area;
}

std::optional<SpacePath> SpaceGraph::path(Vec from,Vec to) const {
    if(!known())return {};
    for(const auto &region:regions)for(const auto &solid:region.solids)
        if(solid.poly.contains(from) || solid.poly.contains(to))return {};
    // Intersection with a horizontal half-space keeps each part convex.
    // Sills are therefore sufficient. Replay the joins in ascending order
    // to find the lowest pass, even when a shorter route crosses a ridge.
    Groups groups(nodes.size());
    auto next=links.begin();
    double level=std::max(from.y,to.y);
    while(next!=links.end() && next->sill<=level)groups.join(*next++);
    auto seed=[&](Vec p)->std::optional<size_t>{
        std::optional<size_t> found;
        for(size_t i=0;i<nodes.size();++i) {
            auto &node=nodes[i];
            if(!regions[node.region].free[node.piece].contains(p))continue;
            if(found && groups.root(*found)!=groups.root(i))return {}; // ambiguous edge
            found=i;
        }
        return found;
    };
    auto a=seed(from),b=seed(to);
    if(!a || !b)return {};
    if(nodes[*a].component!=nodes[*b].component)
        return SpacePath{false,std::numeric_limits<double>::infinity()};
    while(groups.root(*a)!=groups.root(*b)) {
        level=next->sill;
        groups.join(*next++);
    }
    return SpacePath{true,level};
}
} // namespace spatial
