#include "terrain_air.hpp"
#include "flow_projection.hpp"

namespace spatial {
namespace {
using records::valid;
using Triple=std::array<int,3>;
constexpr unsigned tag=0x31415254; // TRA1
constexpr Vec direction[]={{1,0,0},{0,1,0},{0,0,1}};
bool legal(Vec v) {return v.y==0 && length(v)<=16;}
void checkSite(const Geology &g,Box box) {
    int cells=1;
    for(int d=0;d<3;d++) {
        double lo=box.lo[d],hi=box.hi[d];
        // The outer faces need the adjacent column to certify sky access.
        int limit=d==1?512:g.extent()/2-1;
        valid(lo>=(d==1?-g.depth():-limit) && hi<=limit &&
              hi>lo && hi-lo<=48 && std::floor(lo)==lo && std::floor(hi)==hi);
        cells*=int(hi-lo);
    }
    valid(cells<=32768);
}
}

// Linear incompressible response at unit width. Store two scalar potentials
// per available cell. The pressure graph and iteration work die after the edit.
// Faces derive from adjacent potentials, so both readers see one signed rate.
struct TerrainAir::Response {
    struct Node {
        double x{},z{};
        unsigned open{}; // which boundary faces connect to the exterior
    };
    Triple size,stride;
    std::vector<int> ids;
    std::vector<Node> cells;
    Work stats{};
    static unsigned bit(int d,int s) {return 1u<<(2*d+int(s>0));}
    bool edge(int i,int d,int s) const {
        return i/stride[d]%size[d]==(s<0?0:size[d]-1);
    }
    int index(Vec p) const {
        return int(p.x)+int(p.y)*stride[1]+int(p.z)*stride[2];
    }
    Vec centre(int i) const {
        return {i%size[0]+.5,i/stride[1]%size[1]+.5,i/stride[2]+.5};
    }
    // Exterior velocity potential is -U.r at one cell spacing. The zero
    // is at the patch centre. Only differences enter a flux.
    Vec exterior(int i,int d,int s) const {
        return Vec{size[0]*.5,size[1]*.5,size[2]*.5}-(centre(i)+direction[d]*s);
    }
    double face(int i,int d,int s,Vec drive) const {
        int id=ids[i];
        if(id<0)return 0;
        auto &a=cells[id];
        if(edge(i,d,s)) {
            if(!(a.open&bit(d,s)))return 0;
            Vec b=exterior(i,d,s);
            return s*((a.x-b.x)*drive.x+(a.z-b.z)*drive.z);
        }
        int j=ids[i+stride[d]*s];
        if(j<0)return 0;
        auto &b=cells[j];
        return s*((a.x-b.x)*drive.x+(a.z-b.z)*drive.z);
    }
    Response(const Geology &g,Box bounds) {
        Vec range=bounds.hi-bounds.lo;
        size={int(range.x),int(range.y),int(range.z)};
        stride={1,size[0],size[0]*size[1]};
        int n=stride[2]*size[2];
        ids.assign(n,-1);
        std::vector<Rock> rocks(n);
        auto lo=bounds.lo;
        g.fill(int(lo.x),int(lo.y),int(lo.z),size[0],size[1],size[2],rocks);
        for(int i=0;i<n;++i) {
            valid(rocks[i]!=Rock::unknown);
            if(rocks[i]==Rock::air)ids[i]=int(stats.cells++);
        }
        cells.resize(stats.cells);
        int reservoir=int(cells.size());
        std::vector<projection::Edge> links;
        links.reserve(3*stats.cells);
        // Unmodelled continuation of a cave does not become an inlet.
        // An exterior neighbour must have an open vertical ray to the sky.
        for(int i=0;i<n;++i)if(ids[i]>=0) {
            int a=ids[i];
            for(int d=0;d<3;++d)for(int s:{-1,1}) {
                if(!edge(i,d,s)) {
                    if(s<0)continue;
                    int b=ids[i+stride[d]];
                    if(b>=0)links.push_back({a,b,d,1});
                } else {
                    if(d==1 && s<0)continue;
                    Vec p=lo+centre(i)+direction[d]*s;
                    if(p.y<g.surface(int(std::floor(p.x)),int(std::floor(p.z))))continue;
                    cells[a].open|=bit(d,s);
                    links.push_back({a,reservoir,d,1});
                }
            }
        }
        stats.faces=links.size();
        // Same projection kernel as ImplicitFlow. A sealed component has
        // zero right hand side in both directions and stays exactly still.
        for(int axis:{0,2}) {
            std::vector<double> phi(stats.cells+1),r(stats.cells+1);
            for(int i=0;i<n;++i)if(ids[i]>=0 && cells[ids[i]].open) {
                for(int d=0;d<3;++d)for(int s:{-1,1})
                    if(cells[ids[i]].open&bit(d,s))r[ids[i]]+=exterior(i,d,s)[axis];
            }
            projection::solve<true>(links,phi,r,stats);
            for(int j=0;j<reservoir;++j)(axis==0?cells[j].x:cells[j].z)=phi[j];
            for(int i=0;i<n;++i)if(ids[i]>=0) {
                double net=0;
                for(int d=0;d<3;++d)
                    net+=face(i,d,1,direction[axis])-face(i,d,-1,direction[axis]);
                valid(std::abs(net)<1e-9);
                stats.imbalance=std::max(stats.imbalance,std::abs(net));
            }
        }
    }
};

TerrainAir::TerrainAir(const Geology &g,Box b)
    :box(b),seen(g.revision()),extent(g.extent()),depth(g.depth()),seed(g.seed()),
     signature(records::checksum(g.checkpoint())) {
    checkSite(g,b);
    response=std::make_shared<Response>(g,b);
}
void TerrainAir::setWind(Vec v) {
    valid(legal(v));
    target=v;
}
void TerrainAir::advance() {
    valid(ticks!=UINT64_MAX);
    // First-order boundary relaxation with a 0.8 s time constant.
    static const double weight=-std::expm1(-1./48);
    current=current+(target-current)*weight;
    if(std::abs(current.x-target.x)+std::abs(current.z-target.z)<1e-12)current=target;
    ++ticks;
}
bool TerrainAir::sync(const Geology &g) {
    if(seed!=g.seed() || extent!=g.extent() || depth!=g.depth() || g.revision()<seen)return false;
    auto next=records::checksum(g.checkpoint());
    if(g.revision()==seen && next!=signature)return false;
    // Include the sky columns above the perimeter. An exhausted journal
    // conservatively rebuilds the coupled pressure component.
    Box support{box.lo-Vec{1,0,1},{box.hi.x+1,513,box.hi.z+1}};
    if(!response || g.journal().affects(seen,Geology::terrain,{Channel::geometry},support)) {
        try {response=std::make_shared<Response>(g,box);}
        catch(const std::invalid_argument &) {return false;}
        catch(const std::runtime_error &) {return false;}
    }
    seen=g.revision();
    signature=next;
    return true;
}
std::optional<Vec> TerrainAir::velocity(Vec p) const {
    if(!response || !box.contains(p))return {};
    // Floor in the owner's frame first. Translating a point one ulp
    // below zero into a positive offset can round it onto the far edge.
    Vec base{std::floor(p.x),std::floor(p.y),std::floor(p.z)};
    int i=response->index(base-box.lo);
    if(response->ids[i]<0)return {};
    auto component=[&](int d) {
        double f=p[d]-base[d];
        return std::lerp(response->face(i,d,-1,current),response->face(i,d,1,current),f);
    };
    return Vec{component(0),component(1),component(2)};
}
double TerrainAir::flux(int d,Vec corner) const {
    valid(response && d>=0 && d<3);
    for(int a=0;a<3;++a)
        valid(corner[a]>=box.lo[a] && corner[a]<box.hi[a]+(a==d) && corner[a]==std::floor(corner[a]));
    Vec local=corner-box.lo;
    bool high=corner[d]==box.hi[d];
    if(high)local=local-direction[d];
    return response->face(response->index(local),d,high?1:-1,current);
}
TerrainAir::Work TerrainAir::work() const {return response?response->stats:Work{};}
size_t TerrainAir::storageBytes() const {
    return sizeof(*this)+(response?sizeof(Response)+response->ids.capacity()*sizeof(int)+
                         response->cells.capacity()*sizeof(Response::Node):0);
}
save::Bytes TerrainAir::checkpoint(const Geology &g) const {
    valid(seen==g.revision() && signature==records::checksum(g.checkpoint()));
    records::Writer w;
    w.put(tag);w.put(signature);w.wide(seen);w.box(box);
    w.wide(ticks);w.vec(target);w.vec(current);
    records::seal(w);
    return std::move(w.data);
}
TerrainAir TerrainAir::restore(records::View bytes,const Geology &g) {
    auto r=records::openChecked(bytes);
    valid(r.get()==tag && r.get()==records::checksum(g.checkpoint()) && r.wide()==g.revision());
    auto bounds=r.box();
    auto ticks=r.wide();
    auto target=r.vec(),current=r.vec();
    valid(r.rest.empty() && legal(target) && legal(current) && (ticks || current==Vec{}));
    TerrainAir revived(g,bounds);
    revived.ticks=ticks;
    revived.target=target;
    revived.current=current;
    return revived;
}
} // namespace spatial
