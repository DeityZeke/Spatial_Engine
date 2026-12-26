#include "condensed_air.hpp"
#include "air_panels.hpp"
#include <chrono>
#include <optional>
#include <unordered_set>
#include <unordered_map>

namespace spatial {
namespace {
using A=AirField;
using records::valid;
using Splits=std::unordered_set<unsigned>;
constexpr size_t maxCells=262144;
constexpr double dt=A::dt,cp=A::capacity,o2=A::oxygen;
double volume(Vec d) {return d.x*d.y*d.z;}
int octant(Vec p,Vec mid) {
    return (p.x>=mid.x)+2*(p.y>=mid.y)+4*(p.z>=mid.z);
}
Vec offset(int oct,double h) {return {(oct&1)*h,((oct>>1)&1)*h,(oct>>2)*h};}
double actual(double v,double departure) {
    double mass=v+departure;
    valid(mass>0 && std::isfinite(mass));
    return mass;
}
Gas amounts(Gas v) {return v;}
Gas amounts(double v) {return {0,v,0,0};}
FieldReading read(Gas g,double v) {
    double mass=actual(v,g.air);
    return {A::ambient+g.joules/(cp*mass),o2+g.oxygen/mass,g.smoke/v,mass/v};
}
}

// Construction owns the physical slabs. Each affected half-metre tile
// also records two adjacent sample points and the unobstructed area.
struct AirPanels {
    int width,height;
    std::vector<AirTile> tiles;
    std::vector<Box> slabs;
};
std::span<const AirTile> panelTiles(const AirPanels &p,Vec dimensions) {
    records::valid(dimensions==Vec{double(p.width),double(p.height),double(p.width)});
    return p.tiles;
}
std::shared_ptr<const AirPanels> pressurePanels(const AirPanels &snapshot,Box box,
                                               const std::shared_ptr<const AirPanels> &previous) {
    std::vector<AirTile> local;
    for(auto &tile:snapshot.tiles) {
        bool inside=box.contains(tile.low);
        records::valid(inside==box.contains(tile.high));
        if(inside) local.push_back(tile);
    }
    if(local.empty()) return {};
    if(previous && previous->tiles==local) return previous;
    return std::make_shared<AirPanels>(snapshot.width,snapshot.height,std::move(local),std::vector<Box>{});
}
std::shared_ptr<const AirPanels> IndependentAir::panels(int w,int h,const Scene &scene) {
    auto require=[](bool ok) {if(!ok) throw std::invalid_argument("Unsupported air panel geometry");};
    require(w>=2 && h>=2 && w<=512 && h<=512 && scene.unavailable.empty());
    constexpr Vec axes[]={{1,0,0},{0,1,0},{0,0,1}};
    // Only coplanar panels contribute. A perpendicular jamb must not
    // narrow the adjacent opening. Resolve overlaps within each tile once.
    std::map<std::array<int,4>,Scene> cuts;
    std::vector<Box> slabs;
    size_t references=0;
    auto add=[&](Box b) {
        int d=-1;
        for(int i=0;i<3;++i) {
            double a=b.lo[i],z=b.hi[i];
            require(a>=0 && a<z && z<=(i==1?h:w) && a==std::floor(a/pitch)*pitch && z==std::floor(z/pitch)*pitch);
            if(z-a==1./16 && a+z==std::floor(a+z)) {require(d<0);d=i;}
        }
        require(d>=0);
        slabs.push_back(b);
        int u=(d+1)%3,v=(d+2)%3;
        for(int i=int(2*b.lo[u]);i<2*b.hi[u];++i) for(int j=int(2*b.lo[v]);j<2*b.hi[v];++j) {
            if(++references>maxCells) throw std::length_error("Air panel tile budget");
            auto &tile=cuts[{d,int(b.lo[d]+b.hi[d]),i,j}];
            if(tile.items.size()>=32) throw std::length_error("Overlapping air panels");
            tile.items.push_back({1,b,0});
        }
    };
    // Conventional meshes must be complete meshBox sets, one id per slab.
    // Never fill an arbitrary mesh's bounding box or treat a missing triangle as air.
    std::map<uint32_t,Scene> sets;
    for(auto &item:scene.items) {
        if(std::holds_alternative<Triangle>(item.shape)) {
            auto &set=sets[item.id];
            require(set.items.size()<12);
            set.items.push_back(item);
        } else add(item.bounds());
    }
    for(auto &[id,set]:sets) {
        require(set.items.size()==12);
        auto bounds=set.items.front().bounds();
        for(auto &item:set.items) {
            auto [p,q]=item.bounds();
            auto [a,b]=bounds;
            bounds={{std::min(a.x,p.x),std::min(a.y,p.y),std::min(a.z,p.z)},
                    {std::max(b.x,q.x),std::max(b.y,q.y),std::max(b.z,q.z)}};
        }
        Scene expected;
        meshBox(expected,bounds,id,0);
        require(std::is_permutation(set.items.begin(),set.items.end(),expected.items.begin(),
                [](const Item &a,const Item &b){return a.shape==b.shape;}));
        add(bounds);
    }
    if(cuts.empty()) return {};
    auto result=std::make_shared<AirPanels>();
    result->width=w;result->height=h;
    result->slabs=std::move(slabs);
    result->tiles.reserve(cuts.size());
    for(auto &[key,local]:cuts) {
        auto [d,k,i,j]=key;
        Vec n=axes[d],u=axes[(d+1)%3],v=axes[(d+2)%3];
        Vec p=(n*k+u*i+v*j)*.5,centre=p+(u+v)*.25;
        auto aperture=local.opening({p-n*.25,p+(u+v)*.5+n*.25},d);
        require(aperture && aperture->area>=0 && aperture->area<.25);
        result->tiles.push_back({centre-n*.25,centre+n*.25,d,aperture->area});
    }
    return result;
}

// The upper tree routes queries and orders the solve. Each 8 m subtree
// (or larger unsplit cell) owns its own immutable local topology. Interface
// indices are local to the two participants, never to the current field.
struct TransferMesh {
    static constexpr int cut=4;
    struct Node {int child[8]{};};
    struct Cell {Vec lo,span;double volume;unsigned path;int level;};
    struct Face {
        // 16³ patch endpoints. Float stores every quarter-m² face up
        // to 512² m² and every partially open tile in exact pitch² units.
        double k,mix;
        unsigned a:12,b:12;
        signed normal:8;
        float open;
        double area() const {return open;}
    };
    static_assert(3*cut<=12);
    using List=std::vector<Face>;
    struct Tree {
        std::vector<Node> nodes;
        int find(int index,int l,Vec lo,Vec p) const {
            while(index>=0) {
                double h=(1<<--l)*.5;
                int oct=octant(p,lo+Vec{h,h,h});
                lo=lo+offset(oct,h);
                index=nodes[index].child[oct];
            }
            return ~index;
        }
        // Recurse over just the common plane, in the original order.
        template<class F> void join(int a,int b,int d,const Tree &other,F &visit) const {
            if(a<0 && b<0) {visit(~a,~b,d);return;}
            for(int i=0;i<8;++i) if(!(i&(1<<d))) {
                int u=a<0?a:nodes[a].child[i|(1<<d)],v=b<0?b:other.nodes[b].child[i];
                if(u && v) join(u,v,d,other,visit);
            }
        }
        template<class Build,class Visit>
        int branch(Vec lo,int l,unsigned path,Vec extent,Build build,Visit visit) {
            valid(l>0);
            int id=int(nodes.size());
            nodes.emplace_back();
            for(int i=0;i<8;++i) {
                Vec p=lo+offset(i,(1<<l)*.25);
                if(p.x<extent.x && p.y<extent.y && p.z<extent.z)
                    nodes[id].child[i]=build(p,l-1,path*8+i);
            }
            for(int d=0;d<3;++d) for(int i=0;i<8;++i) if(!(i&(1<<d))) {
                int a=nodes[id].child[i],b=nodes[id].child[i|(1<<d)];
                if(a && b) join(a,b,d,*this,visit);
            }
            return id;
        }
    };
    struct Patch:Tree {
        unsigned path;
        int level,root;
        Vec lo;
        std::vector<Cell> cells;
        List inside,exterior;
        static Face face(int a,int b,double area,double distance,int d) {
            return {6*area/distance,.04*area*dt/distance,unsigned(a),unsigned(b),d+1,float(area)};
        }
        Face shared(int a,int b,int d,const Patch &other) const {
            auto &u=cells[a],&v=other.cells[b];
            int i=(d+1)%3,j=(d+2)%3;
            return face(a,b,std::min(u.span[i],v.span[i])*std::min(u.span[j],v.span[j]),
                        (u.span[d]+v.span[d])*.5,d);
        }
        int build(Vec p,int l,unsigned k,Vec extent,const Splits &split) {
            if(!split.contains(k)) {
                double edge=(1<<l)*.5;
                Vec d=extent-p;
                d={std::min(edge,d.x),std::min(edge,d.y),std::min(edge,d.z)};
                cells.push_back({p,d,volume(d),k,l});
                return -int(cells.size());
            }
            return branch(p,l,k,extent,
                [&](Vec q,int h,unsigned child){return build(q,h,child,extent,split);},
                [&](int a,int b,int d){inside.push_back(shared(a,b,d,*this));});
        }
        Patch(Vec p,int l,unsigned k,Vec extent,bool sealed,const Splits &split):path(k),level(l),lo(p) {
            root=build(p,l,k,extent,split);
            if(!sealed) for(int i=0;i<int(cells.size());++i) {
                auto &c=cells[i];
                for(int d=0;d<3;++d) {
                    double area=c.volume/c.span[d];
                    if(c.lo[d]==0 && d!=1) {
                        exterior.push_back(face(i,0,area,c.span[d]*.5,d));
                        exterior.back().normal*=-1;
                    }
                    if(c.lo[d]+c.span[d]==extent[d]) exterior.push_back(face(i,0,area,c.span[d]*.5,d));
                }
            }
        }
        size_t bytes() const {
            return sizeof(*this)+cells.capacity()*sizeof(Cell)+nodes.capacity()*sizeof(Node)
                  +(inside.capacity()+exterior.capacity())*sizeof(Face);
        }
    };
    struct Region {std::shared_ptr<const Patch> patch; int base;};
    struct Range {std::span<const Face> faces;int a,b,left,right;};
    struct Directory {
        std::vector<const Cell*> index;
        size_t size() const {return index.size();}
        const Cell &operator[](size_t i) const {return *index[i];}
    } cells;
    Tree top;
    Vec extent;
    int level,root;
    Splits splits;
    std::vector<Region> regions;
    std::unordered_map<unsigned,int> positions;
    std::unordered_map<uint64_t,std::shared_ptr<const List>> links;
    std::vector<Range> ranges;
    std::shared_ptr<const AirPanels> panels;
    std::vector<List> adjusted;
    // Leave shared patches and cross-patch links immutable. Keep face order
    // (including closed faces) for projections, diagnostics and restart.
    void restrictFaces() {
        std::unordered_map<int,double> openings;
        for(auto &t:panels->tiles) {
            int l=find(t.low),r=find(t.high);
            valid(!cells[l].level && !cells[r].level && l!=r);
            openings.emplace(3*l+t.axis,t.open);
        }
        size_t matched=0;
        for(auto &range:ranges) {
            if(size_t(range.b)==cells.size()) continue;
            List *copy=nullptr;
            for(size_t i=0;i<range.faces.size();++i) {
                auto &face=range.faces[i];
                auto it=openings.find(3*(range.a+face.a)+face.normal-1);
                if(it==openings.end()) continue;
                if(!copy) copy=&adjusted.emplace_back(range.faces.begin(),range.faces.end());
                auto &e=(*copy)[i];
                valid(e.area()==.25);
                e=Patch::face(e.a,e.b,it->second,.5,e.normal-1);
                ++matched;
            }
            if(copy) range.faces=*copy;
        }
        valid(matched==panels->tiles.size());
    }
    size_t faceCount{},branchCount{},reused{},keptFaces{};
    static int depth(int w,int h) {return int(std::bit_width(unsigned(2*std::max(w,h)-1)));}
    const Region *region(unsigned key) const {
        auto p=positions.find(key);
        return p==positions.end()?nullptr:&regions[p->second];
    }
    void bind(const List &faces,int a,int b,bool keep,int left,int right) {
        if(faces.empty()) return;
        ranges.push_back({faces,a,b,left,right});
        faceCount+=faces.size();
        if(keep) keptFaces+=faces.size();
    }
    void connect(int a,int b,int d,const TransferMesh *old,const TransferMesh *peer) {
        auto &u=regions[a],&v=regions[b];
        auto &p=*u.patch,&q=*v.patch;
        uint64_t key=uint64_t(p.path)<<32|q.path;
        auto &link=links[key];
        for(auto source:{old,peer}) if(source) {
            auto it=source->links.find(key);
            if(it!=source->links.end() && source->region(p.path)->patch==u.patch && source->region(q.path)->patch==v.patch) {
                link=it->second;
                break;
            }
        }
        bool keep=bool(link);
        if(!keep) {
            auto list=std::make_shared<List>();
            auto add=[&](int i,int j,int axis){list->push_back(p.shared(i,j,axis,q));};
            p.join(p.root,q.root,d,q,add);
            link=list;
        }
        bind(*link,u.base,v.base,keep,a,b);
    }
    int build(Vec p,int l,unsigned key,bool sealed,const TransferMesh *old,const Splits &dirty,const TransferMesh *peer) {
        if(l>cut && splits.contains(key))
            return top.branch(p,l,key,extent,
                [&](Vec q,int h,unsigned child){return build(q,h,child,sealed,old,dirty,peer);},
                [&](int a,int b,int d){connect(a,b,d,old,peer);});
        auto previous=old && !dirty.contains(key)?old->region(key):nullptr;
        // Both complete split trees have the same clipped domain. Every
        // candidate leaf must be reachable and stay a leaf in our tree.
        if(peer) if(auto other=peer->region(key);other && (!previous || other->patch!=previous->patch)) {
            auto &leaves=other->patch->cells;
            if(std::all_of(leaves.begin(),leaves.end(),[&](const Cell &c) {
                return !splits.contains(c.path) && (c.path==key || splits.contains(c.path/8));
            })) previous=other;
        }
        auto patch=previous?previous->patch:std::make_shared<const Patch>(p,l,key,extent,sealed,splits);
        int base=int(cells.size()),id=int(regions.size());
        if(cells.size()+patch->cells.size()>maxCells) throw std::length_error("AdaptiveTransport cell budget");
        regions.push_back({patch,base});
        positions.emplace(key,id);
        if(previous) ++reused;
        for(auto &cell:patch->cells) cells.index.push_back(&cell);
        branchCount+=patch->nodes.size();
        bind(patch->inside,base,base,previous!=nullptr,id,id);
        return ~id;
    }
    TransferMesh(int w,int h,bool sealed,const Splits &split,const TransferMesh *old=nullptr,const TransferMesh *peer=nullptr,
                 std::shared_ptr<const AirPanels> walls={})
        :extent{double(w),double(h),double(w)},level(depth(w,h)),splits(split),panels(std::move(walls)) {
        if(split.size()>maxCells) throw std::length_error("AdaptiveTransport branch budget");
        Splits dirty;
        if(old) {
            auto mark=[&](unsigned k) {
                int l=level-int((std::bit_width(k)-1)/3);
                if(l<=cut) dirty.insert(k>>(3*(std::min(level,cut)-l)));
            };
            for(auto k:old->splits) if(!split.contains(k)) mark(k);
            for(auto k:split) if(!old->splits.contains(k)) mark(k);
        }
        root=build({},level,1,sealed,old,dirty,peer);
        valid(branchCount+top.nodes.size()==split.size());
        for(auto &r:regions) {
            auto prior=old?old->region(r.patch->path):nullptr;
            int id=int(&r-regions.data());
            bind(r.patch->exterior,r.base,int(cells.size()),prior && prior->patch==r.patch,id,id);
        }
        if(panels) restrictFaces();
    }
    TransferMesh(const TransferMesh &)=delete;
    int locate(Vec p) const {return top.find(root,level,{},p);}
    int find(Vec p) const {
        auto &r=regions[locate(p)];
        auto &q=*r.patch;
        return r.base+q.find(q.root,q.level,q.lo,p);
    }
    template<class F> void visit(F f) const {
        size_t i=0;
        for(auto &r:ranges) for(auto &e:r.faces) f(e,e.a+r.a,e.b+r.b,i++);
    }
    size_t bytes() const {
        size_t n=sizeof(*this)+top.nodes.capacity()*sizeof(Node)+cells.index.capacity()*sizeof(Cell*)+
            regions.capacity()*sizeof(Region)+ranges.capacity()*sizeof(Range)+splits.size()*sizeof(unsigned)+
            positions.size()*sizeof(decltype(positions)::value_type)+links.size()*sizeof(decltype(links)::value_type)+
            (positions.bucket_count()+links.bucket_count()+splits.bucket_count())*sizeof(void*);
        n+=adjusted.capacity()*sizeof(List);
        for(auto &list:adjusted) n+=list.capacity()*sizeof(Face);
        for(auto &r:regions) n+=r.patch->bytes();
        for(auto &[k,v]:links) n+=sizeof(List)+v->capacity()*sizeof(Face);
        return n;
    }
};

namespace {
Vec faceCentre(const TransferMesh &mesh,int l,int r,int axis) {
    auto &a=mesh.cells[l],&b=mesh.cells[r];
    bool left=a.level<=b.level;
    auto &tile=left?a:b;
    Vec n{double(axis==0),double(axis==1),double(axis==2)};
    return tile.lo+tile.span*.5+n*(tile.span[axis]*(left?.5:-.5));
}
template<class F> void observeFaces(const IndependentAir::Flow &flow,F report) {
    auto &mesh=flow.mesh;
    if(!mesh) return;
    valid(flow.flux.size()==mesh->faceCount);
    mesh->visit([&](const TransferMesh::Face &e,int l,int r,size_t i) {
        if(size_t(r)==mesh->cells.size()) return;
        auto &a=mesh->cells[l],&b=mesh->cells[r];
        bool left=a.level<=b.level;
        auto &tile=left?a:b;
        int axis=e.normal-1;
        Vec n{double(axis==0),double(axis==1),double(axis==2)};
        Vec p=faceCentre(*mesh,l,r,axis);
        report(IndependentAir::Flow::Face{p,tile.span-n*tile.span[axis],axis,e.area(),flow.flux[i]/dt});
    });
}
}
std::vector<IndependentAir::Flow::Face> IndependentAir::Flow::faces() const {
    std::vector<Face> out;
    out.reserve(flux.size());
    observeFaces(*this,[&](Face f){out.push_back(f);});
    return out;
}
double IndependentAir::Flow::through(int axis,Box aperture) const {
    valid(axis>=0 && axis<3);
    double result=0;
    observeFaces(*this,[&](Face f) {
        if(f.axis==axis && aperture.contains(f.centre)) result+=f.rate;
    });
    return result;
}

// Solver offsets change on a regrid. Each immutable payload instead
// follows its patch, with indices relative to that patch's leaf order.
// No payload for ambient receivers. A full patch needs no address list.
template<class T> struct PatchValues {
    static_assert(3*TransferMesh::cut<=16);
    struct Page {
        std::vector<T> data;
        std::vector<uint16_t> indices;
        T get(unsigned offset) const {
            if(indices.empty()) return data[offset];
            auto i=std::lower_bound(indices.begin(),indices.end(),offset);
            return i==indices.end() || *i!=offset?T{}:data[i-indices.begin()];
        }
        bool same(std::span<const T> part,size_t count) const {
            if(indices.empty()) return std::equal(part.begin(),part.end(),data.begin());
            if(count!=indices.size()) return false;
            for(size_t i=0;i<count;++i) if(data[i]!=part[indices[i]]) return false;
            return true;
        }
    };
    std::shared_ptr<const TransferMesh> shape;
    std::vector<std::shared_ptr<const Page>> pages;
    size_t records{},kept{};
    static std::shared_ptr<const PatchValues> pack(const std::shared_ptr<const TransferMesh> &mesh,
                                                  std::span<const T> state,const PatchValues *old) {
        auto out=std::make_shared<PatchValues>();
        out->shape=mesh;
        out->pages.resize(mesh->regions.size());
        for(size_t j=0;j<mesh->regions.size();++j) {
            auto &r=mesh->regions[j];
            auto part=state.subspan(r.base,r.patch->cells.size());
            size_t count=0;
            for(auto &value:part) count+=value!=T{};
            if(!count) continue;
            out->records+=count;
            if(old) {
                auto prior=old->shape==mesh?&r:old->shape->region(r.patch->path);
                if(prior && prior->patch==r.patch) {
                    auto &page=old->pages[prior-old->shape->regions.data()];
                    if(page && page->same(part,count)) {
                        out->pages[j]=page;
                        ++out->kept;
                        continue;
                    }
                }
            }
            auto page=std::make_shared<Page>();
            if(count*(sizeof(T)+sizeof(uint16_t))>=part.size()*sizeof(T))
                page->data.assign(part.begin(),part.end());
            else {
                page->data.reserve(count);page->indices.reserve(count);
                for(size_t i=0;i<part.size();++i) if(part[i]!=T{}) {
                    page->indices.push_back(uint16_t(i));
                    page->data.push_back(part[i]);
                }
            }
            out->pages[j]=std::move(page);
        }
        return out->records?out:nullptr;
    }
    void unpack(std::span<T> zeroed) const {
        for(size_t j=0;j<pages.size();++j) if(auto &p=pages[j]) {
            auto dest=zeroed.begin()+shape->regions[j].base;
            if(p->indices.empty()) std::copy(p->data.begin(),p->data.end(),dest);
            else for(size_t i=0;i<p->indices.size();++i) dest[p->indices[i]]=p->data[i];
        }
    }
    T get(int region,int cell) const {
        auto &page=pages[region];
        return page?page->get(cell-shape->regions[region].base):T{};
    }
    template<class F> void visit(F write) const {
        for(size_t j=0;j<pages.size();++j) if(auto &p=pages[j]) {
            for(unsigned i=0;i<p->data.size();++i) if(p->data[i]!=T{})
                write(shape->regions[j].base+(p->indices.empty()?i:p->indices[i]),p->data[i]);
        }
    }
    template<class Stats> void describe(Stats &s) const {
        s.records=records;s.retained=kept;
        s.payloadBytes=sizeof(*this)+pages.capacity()*sizeof(pages[0]);
        for(auto &p:pages) if(p) {
            if(p->indices.empty()) ++s.dense;
            else ++s.sparse;
            s.payloadBytes+=sizeof(Page)+p->data.capacity()*sizeof(T)+p->indices.capacity()*sizeof(uint16_t);
        }
        s.bytes+=s.payloadBytes;
    }
};

struct AirMaterials::Layout {
    struct Receiver {Vec sample;double conductance;};
    std::vector<Receiver> receivers;
    struct Link {size_t receiver,region;double conductance;};
    struct Body {
        size_t slot;
        ThermalStencil stencil;
        std::vector<Link> links;
    };
    std::vector<Body> bodies;
};
AirMaterials::AirMaterials(std::shared_ptr<const AirPanels> panels,std::vector<Slot> owners,double coefficient)
    :geometry(std::move(panels)),stock(std::move(owners)) {
    auto require=[](bool ok) {if(!ok) throw std::invalid_argument("Invalid atmospheric material interface");};
    require(coefficient>0 && std::isfinite(coefficient));
    auto plan=std::make_shared<Layout>();
    std::unordered_set<DomainId> ids;
    std::vector<Box> occupied;
    std::map<std::array<double,3>,size_t> index;
    size_t count=0;
    for(size_t i=0;i<stock.size();++i) {
        auto &slot=stock[i];
        require(slot.owner && slot.owner->pieces().empty() && slot.owner->definitions().size()==1);
        auto &body=slot.owner->solid().body;
        require(ids.insert(body.field().domain).second);
        if(!slot.installed) continue;
        auto &pose=body.pose();
        // Only signed permutations have exact axis-aligned supports. Do
        // not use conservative, padded acceleration bounds for contact.
        for(Vec v:{pose.x,pose.y,pose.z}) require(std::abs(v.x)+std::abs(v.y)+std::abs(v.z)==1 &&
                                                std::max({std::abs(v.x),std::abs(v.y),std::abs(v.z)})==1);
        auto world=[&](Box local) {
            Vec a=pose.point(local.lo),b=pose.point(local.hi);
            return Box{{std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)},
                       {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)}};
        };
        auto &def=slot.owner->definitions().front();
        auto slab=world(def.support);

        int d=0;
        while(d<3 && (slab.hi[d]-slab.lo[d]!=1./16 || slab.lo[d]+slab.hi[d]!=std::floor(slab.lo[d]+slab.hi[d]))) ++d;
        require(d<3);
        if(slot.exposed) {
            auto b=*slot.exposed;
            require(intersection(slab,b)==b && volume(b)>0 && b.lo[d]==slab.lo[d] && b.hi[d]==slab.hi[d]);
            slab=b;
        }
        require(geometry && std::find(geometry->slabs.begin(),geometry->slabs.end(),slab)!=geometry->slabs.end());
        int u=(d+1)%3,v=(d+2)%3;
        for(auto &other:occupied) if(other.lo[d]==slab.lo[d] && other.hi[d]==slab.hi[d])
            require(volume(intersection(slab,other))==0);
        occupied.push_back(slab);
        auto &entry=plan->bodies.emplace_back(i,ThermalStencil(body),std::vector<Layout::Link>{});
        constexpr Vec axes[]={{1,0,0},{0,1,0},{0,0,1}};
        double plane=.5*(slab.lo[d]+slab.hi[d]);
        for(auto &face:entry.stencil.faces()) {
            auto &patch=face.patch;
            double sign=pose.direction(axes[patch.axis])[d]*(patch.positive?1:-1);
            if(!sign || !def.conductivity) continue; // only conducting broad faces
            auto bounds=intersection(slab,world(patch.bounds));
            if(bounds.lo[u]>=bounds.hi[u] || bounds.lo[v]>=bounds.hi[v]) continue;
            auto box=body.field().regions[face.region].support;
            double half=.5*(box.hi[patch.axis]-box.lo[patch.axis]);
            double resistance=1/coefficient+half/def.conductivity;
            for(int j=int(2*bounds.lo[u]);j<2*bounds.hi[u];++j)
                for(int k=int(2*bounds.lo[v]);k<2*bounds.hi[v];++k) {
                    auto length=[&](int a,int n) {
                        return std::min(bounds.hi[a],.5*(n+1))-std::max(bounds.lo[a],.5*n);
                    };
                    double area=length(u,j)*length(v,k);
                    require(area>0 && ++count<=maxCells*2);
                    Vec p=axes[d]*(plane+.25*sign)+axes[u]*(.5*j+.25)+axes[v]*(.5*k+.25);
                    auto [it,added]=index.emplace(std::array{p.x,p.y,p.z},plan->receivers.size());
                    if(added) plan->receivers.push_back({p,0});
                    double g=area/resistance;
                    plan->receivers[it->second].conductance+=g;
                    entry.links.push_back({it->second,face.region,g});
                }
        }
    }
    require(occupied.size()==(geometry?geometry->slabs.size():0));
    layout=std::move(plan);
}
bool AirMaterials::active() const {
    for(auto &s:stock) if(s.installed) {
        auto &b=s.owner->solid().body;
        for(auto &r:b.field().regions) if(b.degrees(r.value)!=A::ambient) return true;
    }
    return false;
}
double AirMaterials::stored() const {
    double energy=0;
    for(auto &s:stock) energy+=s.owner->budget().stored;
    return energy;
}
size_t AirMaterials::bytes() const {
    size_t n=stock.capacity()*sizeof(Slot);
    for(auto &s:stock) n+=s.owner->solid().body.storageBytes();
    if(layout) n+=layout->receivers.capacity()*sizeof(Layout::Receiver);
    if(layout) for(auto &b:layout->bodies) n+=sizeof(b)+b.links.capacity()*sizeof(Layout::Link);
    return n;
}
void AirMaterials::exchange(const TransferMesh &m,std::span<Gas> gas) {
    exchangeFilms([&](Vec p,double g) {
        int i=m.find(p);
        valid(m.cells[i].level==0 && dt*g<=cp*actual(m.cells[i].volume,gas[i].air));
        return std::pair{i,read(gas[i],m.cells[i].volume).degrees};
    },[&](Vec,int i,double q){gas[i].joules+=q;},dt);
}

void AirMaterials::exchangeFixed(const std::function<double(Vec)> &readJ,
                                 const std::function<void(Vec,double)> &addJ,double seconds,FilmWork *work) {
    exchangeFilms([&](Vec p,double g) {
        constexpr double capacity=.125*cp;
        if(!(seconds*g<=capacity)) throw ConductionLimit{};
        return std::pair{0,A::ambient+readJ(p)/capacity};
    },[&](Vec p,int,double q){if(q) addJ(p,q);},seconds,work);
}

template<class Sample,class Apply>
void AirMaterials::exchangeFilms(Sample sample,Apply apply,double seconds,FilmWork *work) {
    if(!layout || layout->bodies.empty()) return;
    using Clock=std::chrono::steady_clock;
    auto start=work?Clock::now():Clock::time_point{};
    auto mark=[&](double &us) {
        auto end=Clock::now();
        us+=std::chrono::duration<double,std::micro>(end-start).count();
        start=end;
    };
    // All films see the same post-transport snapshot. Reuse each signed
    // solid receipt, including when several solids meet one gas cell.
    struct Delta {int cell;double degrees,joules;};
    std::vector<Delta> changes;
    changes.reserve(layout->receivers.size());
    for(auto &r:layout->receivers) {
        auto [cell,degrees]=sample(r.sample,r.conductance);
        changes.push_back({cell,degrees,0});
    }
    std::vector<Film> films;
    for(auto &entry:layout->bodies) {
        auto &owner=stock[entry.slot].owner;
        auto &body=owner->solid().body;
        bool quiet=true;
        for(auto &r:body.field().regions) quiet&=body.degrees(r.value)==A::ambient && !r.active;
        films.clear();
        for(auto &link:entry.links) {
            double t=changes[link.receiver].degrees;
            quiet&=t==A::ambient;
            films.push_back({link.region,link.conductance,t});
        }
        if(quiet) continue;
        if(work) mark(work->prepareUs);
        auto next=std::make_shared<MaterialAssembly>(*owner);
        if(work) {mark(work->copyUs);++work->copies;}
        auto q=next->exchange(body.field().domain,entry.stencil,films,seconds);
        for(size_t j=0;j<q.size();++j) {
            changes[entry.links[j].receiver].joules+=q[j];
            if(q[j]>0) receipt.toAir+=q[j];
            else receipt.fromAir-=q[j];
        }
        owner=std::move(next);
        if(work) mark(work->exchangeUs);
    }
    if(work) mark(work->prepareUs);
    for(size_t i=0;i<changes.size();++i)
        apply(layout->receivers[i].sample,changes[i].cell,changes[i].joules);
    if(work) mark(work->depositUs);
}

// The owning IndependentAir retains exactly one solution for its current
// carrier mesh. No cached mass, smoke, heat or donor limits are applied.
struct AirPressureCache {
    struct Input {double air,rhs;};
    uint64_t tick;
    double wind;
    std::vector<Burner> sources;
    std::vector<Input> inputs;
    std::vector<double> pressure;
    bool matches(double speed,std::span<const Burner> fires) const {
        if(wind!=speed || sources.size()!=fires.size()) return false;
        for(size_t i=0;i<fires.size();++i) {
            auto &a=fires[i],&b=sources[i];
            auto &x=a.model,&y=b.model;
            if(a.position!=b.position || a.on!=b.on || (a.fuel>0)!=(b.fuel>0) ||
               x.cutoff!=y.cutoff || x.full!=y.full || x.watts!=y.watts ||
               x.oxygenRate!=y.oxygenRate || x.smokeRate!=y.smokeRate) return false;
        }
        return true;
    }
    size_t bytes() const {
        return sizeof(*this)+sources.capacity()*sizeof(Burner)+inputs.capacity()*sizeof(Input)+
               pressure.capacity()*sizeof(double);
    }
};

// Every trace is addressed through the corresponding immutable mesh patch.
// Retain the right hand side and pressures p[0] ... p[8]. An interface
// consumes the neighbour's value at the SAME sweep as the full solver.
struct RegionalPressure {
    struct Trace {
        size_t n;
        std::vector<double> values;
        explicit Trace(size_t count):n(count),values(10*n) {}
        double *at(int sweep) {return values.data()+n*sweep;}
        const double *at(int sweep) const {return values.data()+n*sweep;}
        const double *rhs() const {return at(9);}
    };
    struct Block {
        std::shared_ptr<const Trace> trace;
        bool inspect{},modified{};
    };
    double tolerance{},wind{};
    std::vector<Block> blocks;
    size_t bytes() const {
        size_t sum=sizeof(*this)+blocks.capacity()*sizeof(Block);
        for(auto &b:blocks) sum+=sizeof(Trace)+b.trace->values.capacity()*sizeof(double);
        return sum;
    }
    // Publication already checks each page for exact equality. A changed
    // page can affect its own rows and a vertical neighbour via buoyancy.
    void changed(const TransferMesh &m,const PatchValues<Gas> *before,const PatchValues<Gas> &after) {
        for(size_t j=0;j<blocks.size();++j) {
            auto &r=m.regions[j];
            auto old=!before?nullptr:before->shape.get()==&m?&r:before->shape->region(r.patch->path);
            blocks[j].inspect=blocks[j].modified=!old || old->patch!=r.patch ||
                before->pages[old-before->shape->regions.data()]!=after.pages[j];
        }
        for(auto &r:m.ranges) if(r.left!=r.right && r.faces.front().normal==2) {
            auto &a=blocks[r.left],&b=blocks[r.right];
            a.inspect|=b.modified;
            b.inspect|=a.modified;
        }
    }
};

// Geometry-only data. Preserve the original accumulation order and
// division so that these preparation experiments can replay exactly.
struct AirCoefficients {
    struct Driver {int left,right;size_t index;double area;};
    std::vector<double> diagonal;
    std::vector<Driver> vertical;
    explicit AirCoefficients(const TransferMesh &m):diagonal(m.cells.size()+1) {
        for(size_t i=0;i<m.cells.size();++i) diagonal[i]=m.cells[i].volume/dt;
        vertical.reserve(m.faceCount/3);
        m.visit([&](const TransferMesh::Face &e,int l,int r,size_t i) {
            diagonal[l]+=e.k;diagonal[r]+=e.k;
            if(e.normal==2) vertical.push_back({l,r,i,e.area()});
        });
    }
    size_t bytes() const {
        return sizeof(*this)+diagonal.capacity()*sizeof(double)+vertical.capacity()*sizeof(Driver);
    }
};

// Delivered after donor limiting, in the same order as mesh visit().
struct AirMotion {
    std::shared_ptr<const TransferMesh> layout;
    IndependentAir::Policy refinement;
    AirMaterials *materials{};
    const TransferMesh *previous{};
    std::shared_ptr<const AirPressureCache> solution;
    const RegionalPressure *prior{};
    std::shared_ptr<RegionalPressure> regional;
    std::shared_ptr<const AirCoefficients> coefficients;
    std::span<const Burner> sources;
    uint64_t tick{};
    IndependentAir::Profile *work{};
    std::shared_ptr<const TransferMesh> mesh;
    std::vector<double> mass,flux;
    std::vector<std::pair<Vec,double>> emissions;
};

namespace {
void request(Splits &splits,Vec p,int root,int level) {
    Vec lo{};
    unsigned path=1;
    for(int l=root;l>level;--l) {
        splits.insert(path);
        double h=(1<<l)*.25;
        int oct=octant(p,lo+Vec{h,h,h});
        lo=lo+offset(oct,h);
        path=path*8+oct;
    }
}
// Neither partition may span an impermeable interface. Pin just the
// incident cells. Removed plates lose this guard on the next adaptation.
void requestPanels(Splits &split,const AirPanels *panels) {
    if(!panels) return;
    int root=TransferMesh::depth(panels->width,panels->height);
    for(auto &t:panels->tiles) {
        request(split,t.low,root,0);
        request(split,t.high,root,0);
        if(split.size()>maxCells) throw std::length_error("Air panel branch budget");
    }
}
template<bool C>
void requestSource(Splits &split,int width,int height,Vec p) {
    int root=TransferMesh::depth(width,height);
    request(split,p,root,0);
    if constexpr(C) for(int x:{-4,-2,0,2}) for(int z:{-4,-2,0,2}) for(int y:{-4,-2,0,2,4}) {
        Vec q=p+Vec{double(x),double(y),double(z)};
        if(q.x>=0 && q.y>=0 && q.z>=0 && q.x<width && q.y<height && q.z<width)
            request(split,q,root,1);
    }
    for(Vec d:{Vec{1,0,0},Vec{0,1,0},Vec{0,0,1}}) for(int sign:{-1,1}) {
        auto q=p+d*sign;
        if(q.x>=0 && q.y>=0 && q.z>=0 && q.x<width && q.y<height && q.z<width)
            request(split,q,root,0);
    }
}
template<bool C>
void requestSources(Splits &split,int width,int height,std::span<const Burner> fires) {
    for(auto &f:fires) if(f.on && f.fuel) requestSource<C>(split,width,height,f.position);
}
template<class V>
std::vector<V> remap(const TransferMesh &from,const TransferMesh &to,std::span<const V> input) {
    std::vector<V> out(to.cells.size()+1);
    // The two partitions are nested at every overlap. Gather small
    // supports exactly once and distribute split inventories by volume.
    for(auto &r:from.regions) {
        auto next=to.region(r.patch->path);
        if(next && next->patch==r.patch) {
            std::copy_n(input.begin()+r.base,r.patch->cells.size(),out.begin()+next->base);
            continue;
        }
        int i=r.base;
        for(auto &c:r.patch->cells) {
            int j=to.find(c.lo);
            if(to.cells[j].level>=c.level) out[j]=out[j]+input[i];
            ++i;
        }
    }
    for(auto &r:to.regions) {
        auto old=from.region(r.patch->path);
        if(old && old->patch==r.patch) continue;
        int j=r.base;
        for(auto &c:r.patch->cells) {
            int i=from.find(c.lo);
            if(from.cells[i].level>c.level) {
                // Form the intensive value first so exactly uniform values
                // survive splits of clipped, non-power-of-two supports.
                double v=from.cells[i].volume;
                if constexpr(std::is_same_v<V,Gas>) {
                    auto g=input[i];
                    out[j]=Gas{g.air/v,g.joules/v,g.oxygen/v,g.smoke/v}*c.volume;
                } else out[j]=(input[i]/v)*c.volume;
            }
            ++j;
        }
    }
    return out;
}
// Compare differences across shared faces, including the open boundary.
// The score is in equivalent K for this trial. Hysteresis limits churn.
int desired(double delta) {
    constexpr double limits[]={1.2,.01,.001,.0002,.00002,.000002,.0000002};
    for(int i=0;i<7;++i) if(delta>limits[i]) return i;
    return 10;
}
template<class V,bool tracer=false>
Splits adaptation(const TransferMesh &m,std::span<const V> state,unsigned channels=15,
                  bool hysteresis=true,bool frontGuard=true,bool singleLevel=true,
                  const IndependentAir::Policy &policy={}) {
    size_t n=m.cells.size();
    std::vector<FieldReading> sample(n+1);
    std::vector<double> jump(n+1);
    for(size_t i=0;i<n;++i) {
        if constexpr(tracer) sample[i]={A::ambient,o2,state[i]/m.cells[i].volume,1};
        else sample[i]=read(amounts(state[i]),m.cells[i].volume);
    }
    sample[n]=read({},1);
    // Diagnostic ablations hold the partition and all other intensive
    // readings fixed. The live path always uses all channels.
    if(channels!=15) for(auto &a:sample) {
        if(!(channels&1)) a.degrees=A::ambient;
        if(!(channels&2)) a.oxygen=o2;
        if(!(channels&4)) a.smoke=0;
        if(!(channels&8)) a.density=1;
    }
    m.visit([&](const TransferMesh::Face &,int left,int right,size_t) {
        auto &a=sample[left],&b=sample[right];
        double d=std::abs(a.degrees-b.degrees);
        if constexpr(tracer || std::is_same_v<V,Gas>)
            d=std::max({d,1200*std::abs(a.oxygen-b.oxygen),2000*std::abs(a.smoke-b.smoke),
                        40*std::abs(a.density-b.density)});
        // Resolve gradients of stored heat even in diffuse, older plumes.
        // Use excess energy density, independent of soot and fuel chemistry.
        if constexpr(std::is_same_v<V,Gas>) {
            if(policy.energyWeight>0) {
                double delta=(a.degrees-A::ambient)*a.density-(b.degrees-A::ambient)*b.density;
                d=std::max(d,policy.energyWeight*std::abs(delta));
            }
        }
        jump[left]=std::max(jump[left],d);
        jump[right]=std::max(jump[right],d);
    });
    if constexpr(tracer || std::is_same_v<V,Gas>) {
        // Prepare the nearest metre blocks along a plume front. Uniform
        // regions can still merge even if the entire field is warm.
        std::vector<double> front(n);
        std::vector<int> block(n);
        for(size_t i=0;i<n;++i) {
            auto &c=m.cells[i];
            block[i]=int(i);
            if(c.level>1) continue;
            if(!c.level) block[i]-=int(c.path&7);
            auto &a=sample[i];
            double strength=std::max({std::abs(a.degrees-A::ambient)/1.5,
                                      a.smoke/.0006,std::abs(a.oxygen-o2)/.001});
            // Optional front tests use departures per volume. The tracer
            // never requests finer carrier support.
            if(policy.thermalGuard>0)
                strength=std::max(strength,std::abs(a.degrees-A::ambient)*a.density/policy.thermalGuard);
            if(policy.oxygenGuard>0)
                strength=std::max(strength,std::abs(a.oxygen-o2)*a.density/policy.oxygenGuard);
            auto &f=front[block[i]];
            if(jump[i]>1e-5) f=std::max(f,strength);
            bool fine=jump[i]>1e-5 && std::max(strength,std::abs(a.density-1)/.035)>(c.level || !hysteresis?1.:.18);
            if(fine) jump[i]=2;
            else jump[i]=std::min(jump[i],c.level?1.:.25);
        }
        if(frontGuard) m.visit([&](const TransferMesh::Face &,int left,int right,size_t) {
            if(size_t(right)==n) {
                // Only refine actual reservoir interfaces. No boundary
                // shell is allocated for empty space or insulated walls.
                if(policy.boundaryGuard>0) {
                    double threshold=policy.boundaryGuard*(m.cells[left].level || !hysteresis?1.:.18);
                    if(std::abs(sample[left].degrees-A::ambient)*sample[left].density>threshold)
                        jump[left]=2;
                }
                return;
            }
            if(block[left]==block[right]) return;
            if(front[block[left]]*.4>1) jump[right]=2;
            if(front[block[right]]*.4>1) jump[left]=2;
        });
    }
    Splits split;
    split.reserve(m.splits.size());
    for(size_t i=0;i<n;++i) {
        auto &c=m.cells[i];
        // Limit any information-losing merge to one level per pass.
        if(desired(jump[i])<c.level) split.insert(c.path);
        unsigned path=c.path/8;
        int release=desired(jump[i]*(hysteresis?4:1));
        if(release>c.level) {
            path/=8;
            if(!singleLevel) for(int l=c.level+1;l<release && path;++l) path/=8;
        }
        for(;path && split.insert(path).second;path/=8) {}
    }
    return split;
}
// Coarse faces can represent several half-metre transfers in series.
// A fine exterior face covers half a cell but has the same capped
// transfer as a full interior step. Include that missing half step once.
double mixing(const TransferMesh::Face &e,double mass,bool outside,IndependentAir::Mixing method) {
    double q=std::min(e.mix,.018*e.area()*mass);
    using Mode=IndependentAir::Mixing;
    if(method==Mode::advectionOnly) return 0;
    if(method==Mode::original || (!outside && method==Mode::boundary)) return q;
    constexpr double edge=.5,volume=edge*edge*edge;
    constexpr double freeMix=.04*dt/edge;
    double unit=freeMix*e.area();
    if(e.mix>=(outside?2:1)*unit) return q; // already fine
    double intervals=unit/e.mix+(outside?.5:0.);
    return std::min(q,.018*volume*e.area()/intervals);
}
template<class Meter>
void diffuse(const TransferMesh &m,std::vector<double> &energy,Meter &meter) {
    size_t n=m.cells.size();
    std::vector<double> specific(n+1);
    meter.scratch();
    for(size_t i=0;i<n;++i) specific[i]=energy[i]/m.cells[i].volume;
    m.visit([&](const TransferMesh::Face &e,int left,int right,size_t) {
        double mix=std::min(e.mix,.018*e.area()*std::min(m.cells[left].volume,size_t(right)==n?1.:m.cells[right].volume));
        double q=1.5*mix*(specific[left]-specific[right]);
        if(meter.heat && size_t(right)==n)
            (e.normal==2?meter.heat->top:meter.heat->other).add(0,0,q);
        else if(meter.heat && meter.heat->watching())
            meter.heat->observe(e.normal-1,faceCentre(m,left,right,e.normal-1),0,0,q);
        energy[left]-=q;
        energy[right]+=q;
    });
}
// Rebinding is keyed by local support, never by prior array offsets.
// A changed cross-patch link changes the equations at both endpoints.
void markInterfaces(const TransferMesh &m,const TransferMesh &old,std::vector<uint8_t> &dirty) {
    for(auto &r:m.ranges) if(r.left!=r.right) {
        uint64_t key=uint64_t(m.regions[r.left].patch->path)<<32|m.regions[r.right].patch->path;
        auto prev=old.links.find(key);
        if(prev!=old.links.end() && prev->second==m.links.at(key)) continue;
        // A neighbouring regrid behind a completely closed interface
        // cannot change this patch's equations. Aperture edits follow below.
        if(std::any_of(r.faces.begin(),r.faces.end(),[](auto &e){return e.k!=0;}))
            dirty[r.left]=dirty[r.right]=1;
    }
    if(m.panels==old.panels) return;
    // Only the tiles whose open area changed invalidate a pressure row.
    std::map<std::array<int,4>,double> difference;
    auto add=[&](const AirPanels *p,int sign) {
        if(p) for(auto &t:p->tiles)
            difference[{int(t.low.x*2),int(t.low.y*2),int(t.low.z*2),t.axis}]+=sign*(.25-t.open);
    };
    add(old.panels.get(),-1);
    add(m.panels.get(),1);
    for(auto &[k,delta]:difference) if(delta) {
        Vec low{.5*k[0]+.25,.5*k[1]+.25,.5*k[2]+.25};
        Vec axis{double(k[3]==0),double(k[3]==1),double(k[3]==2)};
        dirty[m.locate(low)]=dirty[m.locate(low+axis*.5)]=1;
    }
}
template<class Rows>
void regionalSolve(const TransferMesh &m,AirMotion &motion,const Rows &rows,std::vector<double> &pressure) {
    using Trace=RegionalPressure::Trace;
    const size_t count=m.regions.size(),n=m.cells.size();
    auto &out=*(motion.regional=std::make_shared<RegionalPressure>());
    auto old=motion.prior;
    auto previous=motion.previous;
    auto stats=motion.work;
    out.tolerance=*motion.refinement.regionalPressure;
    out.wind=motion.refinement.wind;
    out.blocks.resize(count);
    bool same=previous==&m;
    std::vector<uint8_t> dirty(count);
    if(old && !same) markInterfaces(m,*previous,dirty);
    struct Job {
        const Trace *prior{};
        Trace *write{};
        int first=9;
    };
    std::vector<Job> jobs(count);
    size_t active=0;
    if(stats) stats->patches=count;
    for(size_t j=0;j<count;++j) {
        auto &r=m.regions[j];
        size_t len=r.patch->cells.size();
        auto prior=!old?nullptr:same?&r:previous->region(r.patch->path);
        bool match=prior && prior->patch==r.patch;
        auto block=match?&old->blocks[prior-previous->regions.data()]:nullptr;
        auto trace=block?block->trace.get():nullptr;
        jobs[j].prior=trace;
        bool refresh=!match || dirty[j] || old->wind!=out.wind;
        if(stats && (!match || dirty[j])) ++stats->relinked;
        if(!refresh && (block->inspect || out.tolerance<old->tolerance)) {
            for(size_t i=0;i<len;++i) {
                if(stats) ++stats->inspected;
                auto cell=r.base+i;
                // Limit the absolute excess-air drift to one finest cell's
                // budget too. Coarse cells otherwise accumulate enough
                // artificial density variation to trigger extra refinement.
                double volume=m.cells[cell].volume;
                double budget=out.tolerance*std::min(volume,.125);
                if(std::abs(pressure[cell]-trace->at(0)[i])*volume>budget ||
                   std::abs(rows[cell].rhs-trace->rhs()[i])*dt>budget) {
                    refresh=true;
                    break;
                }
            }
        }
        if(!refresh) {
            out.blocks[j].trace=block->trace;
            continue;
        }
        auto fresh=std::make_shared<Trace>(len);
        for(size_t i=0;i<len;++i) {
            fresh->at(0)[i]=pressure[r.base+i];
            fresh->at(9)[i]=rows[r.base+i].rhs;
        }
        jobs[j].first=0;
        jobs[j].write=fresh.get();
        out.blocks[j].trace=std::move(fresh);
        ++active;
    }
    if(stats) stats->seeded=active;
    std::vector<double> sums(active?n+1:0);
    for(int sweep=0;active && sweep<8;++sweep) {
        // A woken neighbour's input for this sweep is unchanged. It can
        // wake another patch only on the following sweep.
        if(active<count) for(auto &r:m.ranges) if(r.left!=r.right) {
            bool left=jobs[r.left].first<=sweep;
            if(left==(jobs[r.right].first<=sweep)) continue;
            auto &source=jobs[left?r.left:r.right];
            auto target=left?r.right:r.left;
            if(source.first==sweep && sweep>0) continue;
            auto before=source.prior?source.prior->at(sweep):nullptr;
            auto now=source.write->at(sweep);
            for(auto &e:r.faces) {
                if(stats) ++stats->propagationFaces;
                int i=left?e.a:e.b;
                if(!e.k || (before && before[i]==now[i])) continue;
                auto fresh=std::make_shared<Trace>(*jobs[target].prior);
                jobs[target].first=sweep;
                jobs[target].write=fresh.get();
                out.blocks[target].trace=std::move(fresh);
                ++active;
                break;
            }
        }
        for(auto &r:m.ranges) {
            auto &a=jobs[r.left],&b=jobs[r.right];
            if(!a.write && !b.write) continue;
            if(stats) stats->pressureFaces+=r.faces.size();
            if(size_t(r.b)==n) continue; // ambient pressure is zero
            auto x=out.blocks[r.left].trace->at(sweep),y=out.blocks[r.right].trace->at(sweep);
            for(auto &e:r.faces) {
                if(a.write) sums[r.a+e.a]+=e.k*y[e.b];
                if(b.write) sums[r.b+e.b]+=e.k*x[e.a];
            }
        }
        for(size_t j=0;j<count;++j) if(auto w=jobs[j].write) {
            auto x=w->at(sweep),y=w->at(sweep+1);
            auto base=m.regions[j].base;
            if(stats) stats->pressureRows+=w->n;
            for(size_t i=0;i<w->n;++i) {
                auto k=base+i;
                y[i]=x[i]+.85*((w->rhs()[i]+sums[k])/rows[k].diagonal-x[i]);
                sums[k]=0;
            }
        }
    }
    if(stats) {
        stats->wakeups=active-stats->seeded;
        stats->retained=count-active;
    }
    for(size_t j=0;j<count;++j) {
        auto &t=*out.blocks[j].trace;
        std::copy_n(t.at(8),t.n,pressure.data()+m.regions[j].base);
    }
}
template<class Meter>
void transport(const TransferMesh &m,std::vector<Gas> &state,Meter &meter,AirMotion *motion) {
    using Clock=std::chrono::steady_clock;
    auto *work=motion?motion->work:nullptr;
    auto start=work?Clock::now():Clock::time_point{};
    auto elapsed=[&] {
        auto end=Clock::now();
        double ms=std::chrono::duration<double,std::milli>(end-start).count();
        start=end;
        return ms;
    };
    // State stores excess air, heat, oxygen above the ambient fraction
    // of actual air, and smoke. Avoid subtracting two large gas totals.
    struct Row {double rhs,diagonal,out,temp,mass;Gas specific;};
    size_t n=m.cells.size();
    if(motion) motion->mass.resize(n);
    std::vector<Row> rows(n+1);
    std::vector<double> pressure(n+1),rate(m.faceCount);
    meter.scratch();
    for(size_t i=0;i<=n;++i) {
        auto g=state[i];
        double volume=i<n?m.cells[i].volume:1.;
        double mass=actual(volume,g.air);
        if(motion && i<n) motion->mass[i]=mass;
        pressure[i]=g.air/volume;
        rows[i]={g.air/dt,volume/dt,0,g.joules/(cp*mass),mass,Gas{0,g.joules,g.oxygen,g.smoke}*(1/mass)};
    }
    if(work) work->prepareMs=elapsed();
    using Forcing=IndependentAir::Forcing;
    auto mode=motion?motion->refinement.forcing:Forcing::original;
    double wind=motion?motion->refinement.wind:0;
    auto drive=[&](int left,int right,size_t i,double q) {
        rate[i]=q;
        rows[left].rhs-=q;
        rows[right].rhs+=q;
    };
    auto buoyancy=[&](int left,int right,double area) {
        double t=.5*(rows[left].temp+rows[right].temp);
        return 1.6*t/(50+std::abs(t))*area;
    };
    if(mode==Forcing::prepared) {
        if(!motion->coefficients || motion->previous!=&m)
            motion->coefficients=std::make_shared<AirCoefficients>(m);
        auto &plan=*motion->coefficients;
        for(size_t i=0;i<n;++i) rows[i].diagonal=plan.diagonal[i];
        if(!wind) {
            for(auto &e:plan.vertical) drive(e.left,e.right,e.index,buoyancy(e.left,e.right,e.area));
        } else m.visit([&](const TransferMesh::Face &e,int l,int r,size_t i) {
            if(e.normal==2) drive(l,r,i,buoyancy(l,r,e.area()));
            else if(std::abs(e.normal)==1) drive(l,r,i,wind*e.normal*e.area());
        });
    } else if(mode==Forcing::vertical) {
        m.visit([&](const TransferMesh::Face &e,int l,int r,size_t i) {
            if(e.normal==2) drive(l,r,i,buoyancy(l,r,e.area()));
            else if(wind && std::abs(e.normal)==1) drive(l,r,i,wind*e.normal*e.area());
            rows[l].diagonal+=e.k;rows[r].diagonal+=e.k;
        });
    } else m.visit([&](const TransferMesh::Face &e,int l,int r,size_t i) {
        double q=buoyancy(l,r,e.normal==2?e.area():0);
        if(wind && std::abs(e.normal)==1) q=wind*e.normal*e.area();
        drive(l,r,i,q);
        rows[l].diagonal+=e.k;rows[r].diagonal+=e.k;
    });
    if(work) work->forcingMs=elapsed();
    // On identical support the weighted Jacobi update is a convex
    // combination of the previous iterate, neighbouring pressures and
    // rhs*dt/volume. Bounding both inputs against the original solve thus
    // bounds the pressure difference after all eight sweeps on this state.
    using Decision=IndependentAir::PressureStep;
    auto decision=[&] {
        if(!motion || !motion->refinement.reusePressure) return Decision::off;
        auto &p=motion->refinement;
        auto &old=motion->solution;
        if(!old) return Decision::cold;
        if(motion->previous!=&m) return Decision::topology;
        if(!old->matches(p.wind,motion->sources)) return Decision::forcing;
        if(motion->tick-old->tick>p.maxPressureAge) return Decision::expired;
        for(size_t i=0;i<n;++i) {
            double budget=p.reusePressure*m.cells[i].volume;
            if(std::abs(state[i].air-old->inputs[i].air)>budget ||
               std::abs(rows[i].rhs-old->inputs[i].rhs)*dt>budget) return Decision::drift;
        }
        return Decision::reused;
    }();
    // Only solve extra Jacobi iterations where the last correction merits
    // them. Every tick starts with a full sweep, even on an old cold patch.
    // Wake both endpoints of each disturbed interface on the next sweep.
    unsigned sweeps=motion?motion->refinement.sweeps:8;
    double tolerance=motion?motion->refinement.pressureTolerance:0;
    if(work) {
        work->pressureStep=decision;
        work->pressureBudget=sweeps*n;
        work->faceBudget=sweeps*m.faceCount;
    }
    if(motion && motion->refinement.regionalPressure) {
        if(work) work->pressureStep=Decision::regional;
        regionalSolve(m,*motion,rows,pressure);
    } else if(tolerance>0) {
        std::vector<double> next(n+1);
        const size_t count=m.regions.size();
        std::vector<uint8_t> active(count,1),changed(count),required(count);
        for(int sweep=0;sweep<8;++sweep) {
            size_t faces=0,updated=0;
            for(auto &r:m.ranges) {
                if(!active[r.left] && !active[r.right]) continue;
                faces+=r.faces.size();
                for(auto &e:r.faces) {
                    int l=r.a+e.a,h=r.b+e.b;
                    next[l]+=e.k*pressure[h];
                    next[h]+=e.k*pressure[l];
                }
            }
            bool unsettled=false;
            for(size_t j=0;j<count;++j) {
                changed[j]=0;
                if(!active[j]) continue;
                auto &region=m.regions[j];
                auto length=region.patch->cells.size();
                updated+=length;
                double correction=0;
                for(int i=region.base,end=i+int(length);i<end;++i) {
                    double old=pressure[i];
                    pressure[i]=old+.85*((rows[i].rhs+next[i])/rows[i].diagonal-old);
                    correction=std::max(correction,std::abs(pressure[i]-old));
                }
                if(correction>tolerance) changed[j]=unsettled=true;
            }
            if(work) {
                work->pressureRows+=updated;
                work->pressureFaces+=faces;
            }
            if(!unsettled || sweep==7) break;
            // One hop only. A wave can reactivate a previously quiet patch.
            required=changed;
            for(auto &r:m.ranges) if(r.left!=r.right && (changed[r.left] || changed[r.right]))
                required[r.left]=required[r.right]=1;
            if(work) for(size_t j=0;j<count;++j) work->wakeups+=required[j] && !active[j];
            active.swap(required);
            std::fill(next.begin(),next.end(),0.);
        }
    } else if(decision!=Decision::reused) {
        std::vector<double> next(n+1);
        if(work) {
            work->pressureRows=work->pressureBudget;
            work->pressureFaces=work->faceBudget;
        }
        for(unsigned sweep=0;sweep<sweeps;++sweep) {
            std::fill(next.begin(),next.end(),0.);
            m.visit([&](const TransferMesh::Face &e,int left,int right,size_t) {
                next[left]+=e.k*pressure[right];
                next[right]+=e.k*pressure[left];
            });
            for(size_t i=0;i<n;++i)
                next[i]=pressure[i]+.85*((rows[i].rhs+next[i])/rows[i].diagonal-pressure[i]);
            next[n]=0;
            pressure.swap(next);
        }
    }
    if(decision!=Decision::off && decision!=Decision::reused) {
        auto fresh=std::make_shared<AirPressureCache>();
        fresh->tick=motion->tick;
        fresh->wind=motion->refinement.wind;
        fresh->sources.assign(motion->sources.begin(),motion->sources.end());
        fresh->pressure=std::move(pressure);
        fresh->inputs.reserve(n);
        for(size_t i=0;i<n;++i) fresh->inputs.push_back({state[i].air,rows[i].rhs});
        motion->solution=std::move(fresh);
    }
    if(work) work->pressureMs=elapsed();
    // Rebuild face rates and donor limits even on a hit.
    const auto &solved=decision==Decision::off?pressure:motion->solution->pressure;
    m.visit([&](const TransferMesh::Face &e,int left,int right,size_t i) {
        double q=rate[i]+=e.k*(solved[left]-solved[right]);
        rows[q>0?left:right].out+=std::abs(q);
    });
    m.visit([&](const TransferMesh::Face &e,int left,int right,size_t i) {
        double q=rate[i]*dt;
        int donor=q>0?left:right;
        auto &r=rows[donor];
        double limit=1;
        if(size_t(donor)<n && r.out*dt>.55*r.mass) {
            limit=.55*r.mass/(r.out*dt);
            q*=limit;
        }
        if(motion) rate[i]=q;
        auto gradient=rows[left].specific+rows[right].specific*(-1);
        bool thermal=!motion || (size_t(right)==n?motion->refinement.mixExteriorHeat:motion->refinement.mixInteriorHeat);
        gradient.joules*=thermal?1.5:0.;
        double mix=mixing(e,std::min(rows[left].mass,rows[right].mass),size_t(right)==n,
                          motion?motion->refinement.mixing:IndependentAir::Mixing::original);
        if(meter.heat && size_t(right)==n) {
            auto &part=e.normal==2?meter.heat->top:meter.heat->other;
            double correction=e.k*(solved[left]-solved[right])*dt*limit;
            part.add(r.specific.joules*q,r.specific.joules*correction,gradient.joules*mix);
        } else if(meter.heat && meter.heat->watching()) {
            int d=e.normal-1;
            meter.heat->observe(d,faceCentre(m,left,right,d),q,r.specific.joules*q,gradient.joules*mix);
        }
        auto transfer=r.specific*q+gradient*mix;
        transfer.air=q;
        state[left]=state[left]+transfer*(-1);
        state[right]=state[right]+transfer;
    });
    if(motion) motion->flux=std::move(rate);
    if(work) work->transportMs=elapsed();
}
} // namespace

template<bool C> AdaptiveTransport<C>::AdaptiveTransport(int w,int h,bool insulated):width(w),height(h),sealed(insulated) {
    valid(w>=2 && h>=2 && w<=512 && h<=512);
}
template<bool C> void AdaptiveTransport<C>::validate(Vec p) const {
    valid(p.x>=0 && p.y>=0 && p.z>=0 && p.x<width && p.y<height && p.z<width);
}
template<bool C> void AdaptiveTransport<C>::publish(std::span<const Value> data) {
    stored={};
    for(unsigned i=0;i<data.size();++i) if(data[i]!=Value{}) {
        auto g=amounts(data[i]);
        auto a=read(g,mesh->cells[i].volume);
        valid(std::isfinite(a.degrees+a.density+a.smoke) && a.degrees>=-273.15 &&
              a.oxygen>=0 && a.oxygen<=1 && g.smoke>=0);
        stored=stored+g;
    }
    values=PatchValues<Value>::pack(mesh,data,values.get());
    if(!values) mesh.reset();
}
template<bool C> void AdaptiveTransport<C>::fill(double degrees,int metres) {
    valid(metres>0 && metres<=512 && std::has_single_bit(unsigned(metres)) && !ticks && !values);
    int root=TransferMesh::depth(width,height);
    Splits split;
    int level=int(std::countr_zero(unsigned(metres)))+1;
    for(int y=0;y<height;y+=metres) for(int z=0;z<width;z+=metres) for(int x=0;x<width;x+=metres) {
        request(split,{double(x),double(y),double(z)},root,level);
        if(split.size()>maxCells) throw std::length_error("AdaptiveTransport cell budget");
    }
    auto trial=*this;
    trial.mesh=std::make_shared<TransferMesh>(width,height,sealed,split);
    std::vector<Value> data;
    for(auto ptr:trial.mesh->cells.index) {
        auto &c=*ptr;
        double q=(degrees-A::ambient)*cp*c.volume;
        if constexpr(C) data.push_back({0,q,0,0});
        else data.push_back(q);
    }
    trial.publish(data);
    trial.generated=trial.stored;
    *this=std::move(trial);
}
template<bool C> FieldReading AdaptiveTransport<C>::at(Vec p) const {
    validate(p);
    if(!mesh) return read({},1);
    unsigned i=mesh->find(p);
    return read(amounts(values->get(mesh->locate(p),i)),mesh->cells[i].volume);
}
template<bool C> const void *AdaptiveTransport<C>::topologyAt(Vec p) const {
    validate(p);
    return mesh?mesh->regions[mesh->locate(p)].patch.get():nullptr;
}
template<bool C> const void *AdaptiveTransport<C>::interfaceBetween(Vec a,Vec b) const {
    validate(a);validate(b);
    if(!mesh) return nullptr;
    auto path=[&](Vec p){return mesh->regions[mesh->locate(p)].patch->path;};
    auto x=path(a),y=path(b);
    for(uint64_t key:{uint64_t(x)<<32|y,uint64_t(y)<<32|x}) {
        auto it=mesh->links.find(key);
        if(it!=mesh->links.end()) return it->second.get();
    }
    return nullptr;
}
template<bool C> struct AdaptiveTransport<C>::Meter {
    using Clock=std::chrono::steady_clock;
    Profile *out;
    BoundaryHeat *heat{};
    Clock::time_point start;
    explicit Meter(Profile *p):out(p) {
        if(out) {*out={};start=Clock::now();}
    }
    void mark(double Profile::*phase) {
        if(out) {
            auto now=Clock::now();
            out->*phase+=std::chrono::duration<double,std::milli>(now-start).count();
            start=now;
        }
    }
    void scratch() {mark(&Profile::scratch);}
};
template<bool C> void AdaptiveTransport<C>::advance(bool reuse,Meter &meter,AirMotion *motion) {
    lastBuild={};
    valid(fires.size()<=A::maxFires);
    bool regrid=ticks%10==0;
    bool lit=false;
    for(auto &f:fires) {
        validate(f.position);
        planBurn(f.model,o2,f.on,f.fuel,dt);
        if(f.on && f.fuel) {
            lit=true;
            regrid|=!mesh || mesh->cells[mesh->find(f.position)].level>0;
        }
    }
    auto panels=motion?motion->refinement.panels:nullptr;
    bool windy=motion && motion->refinement.wind!=0;
    auto materials=motion?motion->materials:nullptr;
    if(!mesh && !lit && !windy && !(materials && materials->active())) {++ticks;return;}
    bool rebind=!mesh || mesh->panels!=panels;
    std::vector<Value> data(mesh?mesh->cells.size()+1:0);
    if(values) values->unpack(data);
    meter.scratch();
    if(motion && motion->layout) {
        if(mesh!=motion->layout) {
            if(mesh) data=remap<Value>(*mesh,*motion->layout,data);
            else data.resize(motion->layout->cells.size()+1);
            mesh=motion->layout;
        }
    } else if(regrid || rebind) {
        Splits split;
        if(mesh && (!regrid || (ticks%10 && motion && motion->refinement.refineSourcesOnly))) split=mesh->splits;
        else if(mesh) split=adaptation<Value>(*mesh,data,15,true,true,true,
                                         motion?motion->refinement:IndependentAir::Policy{});
        if(regrid) requestSources<C>(split,width,height,fires);
        requestPanels(split,panels.get());
        bool changed=rebind || split!=mesh->splits;
        meter.mark(&Profile::adapt);
        if(changed) {
            auto replacement=std::make_shared<TransferMesh>(width,height,sealed,split,reuse?mesh.get():nullptr,nullptr,panels);
            lastBuild={replacement->regions.size(),replacement->reused,replacement->faceCount,replacement->keptFaces};
            meter.mark(&Profile::graph);
            if(mesh) data=remap<Value>(*mesh,*replacement,data);
            else data.resize(replacement->cells.size()+1);
            mesh=replacement;
            meter.mark(&Profile::remap);
        }
    }
    std::vector<std::pair<int,double>> sources;
    for(auto &f:fires) if(f.on && f.fuel) {
        int i=mesh->find(f.position);
        sources.emplace_back(i,read(amounts(data[i]),mesh->cells[i].volume).oxygen);
    }
    if(motion) motion->mesh=mesh;
    if constexpr(C) {
        transport(*mesh,data,meter,motion);
        if(materials) {
            auto start=motion->work?Meter::Clock::now():typename Meter::Clock::time_point{};
            materials->exchange(*mesh,data);
            if(motion->work) motion->work->materialMs=std::chrono::duration<double,std::milli>(
                Meter::Clock::now()-start).count();
            materialJ+=materials->last().net();
            valid(std::isfinite(materialJ));
        }
    } else diffuse(*mesh,data,meter);
    size_t j=0;
    for(auto &f:fires) if(f.on && f.fuel) {
        auto [i,oxygen]=sources[j++];
        double mass=mesh->cells[i].volume;
        auto g=amounts(data[i]);
        double available=(mass+g.air)*o2+g.oxygen;
        auto burn=planBurn(f.model,oxygen,true,f.fuel,dt,C?.95*available/dt:std::numeric_limits<double>::infinity());
        f.fuel=burn.remainingJ;
        double q=dt*burn.rate.watts;
        if constexpr(C) {
            Gas added{0,q,-dt*burn.rate.oxygenRate,dt*burn.rate.smokeRate};
            if(motion && added.smoke>0) {
                motion->emissions.emplace_back(f.position,added.smoke);
                added.smoke=0;
            }
            data[i]=data[i]+added;
            generated=generated+added;
        } else {data[i]+=q;generated.joules+=q;}
    }
    exported=exported+amounts(data.back());
    data.pop_back();
    meter.mark(&Profile::solve);
    auto start=motion && motion->work?Meter::Clock::now():typename Meter::Clock::time_point{};
    publish(data);
    if(motion && motion->work) motion->work->packMs=std::chrono::duration<double,std::milli>(
        Meter::Clock::now()-start).count();
    ++ticks;
}
template<bool C> void AdaptiveTransport<C>::step(bool reuse,Profile *profile,BoundaryHeat *heatOut) {
    Meter meter(profile);
    BoundaryHeat totals=heatOut?heatOut->fresh():BoundaryHeat{};
    if(heatOut) meter.heat=&totals;
    auto next=*this;
    next.advance(reuse,meter);
    *this=std::move(next);
    if(heatOut) *heatOut=totals;
    meter.mark(&Profile::publish);
}
template<bool C> auto AdaptiveTransport<C>::retention() const -> std::vector<Retention> {
    std::vector<Retention> result;
    if(!mesh) return result;
    std::vector<Value> data(mesh->cells.size());
    values->unpack(data);
    Splits sources;
    for(auto &f:fires) validate(f.position);
    requestSources<C>(sources,width,height,fires);
    auto all=adaptation<Value>(*mesh,data);
    result.reserve(data.size());
    for(auto c:mesh->cells.index) {
        unsigned parent=c->path/8;
        bool guard=sources.contains(parent);
        result.push_back({c->lo,c->span,c->path,c->level,guard || all.contains(parent),
                          guard,false,false,false,false,0,0});
    }
    // Test the parent split, including requests made by siblings and
    // descendants. Multiple causes can independently force the same split.
    auto mark=[&](const Splits &trial,auto record) {
        for(auto &r:result) if(r.blocked && !r.source) record(r,trial.contains(r.path/8));
    };
    // A deeper sibling can prevent a merge even with all gradients zero.
    mark(adaptation<Value>(*mesh,data,0),[](Retention &r,bool held){r.structural=held;});
    for(unsigned bit=1;bit<=(C?8u:1u);bit*=2) {
        mark(adaptation<Value>(*mesh,data,bit),[bit](Retention &r,bool held){if(held && !r.structural) r.sufficient|=bit;});
        mark(adaptation<Value>(*mesh,data,15^bit),[bit](Retention &r,bool held){if(!held) r.necessary|=bit;});
    }
    mark(adaptation<Value>(*mesh,data,15,false),[](Retention &r,bool held){r.hysteresis=!held;});
    if constexpr(C) mark(adaptation<Value>(*mesh,data,15,true,false),[](Retention &r,bool held){r.front=!held;});
    mark(adaptation<Value>(*mesh,data,15,true,true,false),[](Retention &r,bool held){r.oneLevel=!held;});
    return result;
}
template<bool C> auto AdaptiveTransport<C>::stats() const -> Stats {
    Stats s;
    s.bytes=sizeof(*this)+fires.capacity()*sizeof(Burner);
    if(values) values->describe(s);
    if(mesh) {
        s.bytes+=mesh->bytes();
        s.cells=mesh->cells.size();
        s.faces=mesh->faceCount;
        for(auto c:mesh->cells.index) ++s.levels[c->level];
    }
    return s;
}
// Checkpoint the partition as sorted split paths, then the nonempty
// payloads in canonical traversal order. Face caches are reconstructed.
template<bool C> save::Bytes AdaptiveTransport<C>::save() const {
    records::Writer w;
    auto gas=[&](Gas g){for(double v:{g.air,g.joules,g.oxygen,g.smoke}) w.real(v);};
    w.put(width);w.put(height);w.put(sealed);w.wide(ticks);
    gas(generated);gas(exported);
    if(materialJ) w.real(materialJ);
    valid(fires.size()<=A::maxFires);
    w.put(unsigned(fires.size()));
    for(auto &f:fires) {
        validate(f.position);
        planBurn(f.model,o2,f.on,f.fuel,dt);
        w.vec(f.position);
        auto &b=f.model;
        for(double q:{b.cutoff,b.full,b.watts,b.smokeRate,b.oxygenRate,f.fuel}) w.real(q);
        w.put(f.on);
    }
    auto splits=mesh?mesh->splits:Splits{};
    std::vector<unsigned> paths(splits.begin(),splits.end());
    std::sort(paths.begin(),paths.end());
    w.put(unsigned(paths.size()));
    for(auto path:paths) w.put(path);
    w.put(values?unsigned(values->records):0);
    if(values) values->visit([&](unsigned cell,Value value) {
        w.put(cell);
        if constexpr(C) gas(value);
        else w.real(value);
    });
    valid(w.data.size()+8<=A::sparseLimit);
    records::Writer file;
    file.put(materialJ?0x32414843:C?0x31414843:0x31544843);
    file.put(records::checksum(w.data));
    file.data.insert(file.data.end(),w.data.begin(),w.data.end());
    return file.data;
}
template<bool C> AdaptiveTransport<C> AdaptiveTransport<C>::load(records::View bytes) {
    records::Reader r{bytes};
    auto magic=r.get();
    bool coupledHeat=C && magic==0x32414843u;
    valid(bytes.size()<=A::sparseLimit && (coupledHeat || magic==(C?0x31414843u:0x31544843u)));
    unsigned hash=r.get();
    valid(hash==records::checksum(r.rest));
    auto flag=[&] {auto v=r.get();valid(v<=1);return bool(v);};
    auto gas=[&] {return Gas{r.real(),r.real(),r.real(),r.real()};};
    int w=int(r.get()),h=int(r.get());
    AdaptiveTransport a(w,h,flag());
    a.ticks=r.wide();
    a.generated=gas();a.exported=gas();
    if(coupledHeat) a.materialJ=r.real();
    unsigned count=r.get();
    valid(count<=A::maxFires);
    for(unsigned i=0;i<count;++i) {
        Burner f{r.vec(),{r.real(),r.real(),r.real(),r.real(),r.real()},r.real(),flag()};
        a.validate(f.position);
        planBurn(f.model,o2,f.on,f.fuel,dt);
        a.fires.push_back(f);
    }
    count=r.get();
    valid(count<=maxCells && count<=r.rest.size()/4);
    Splits paths;
    unsigned last=0;
    for(unsigned i=0;i<count;++i) {
        unsigned key=r.get();
        valid(key>last && (key==1 || paths.contains(key/8)));
        paths.insert(key);
        last=key;
    }
    count=r.get();
    valid(count<=maxCells && (count || paths.empty()));
    if(count) {
        a.mesh=std::make_shared<TransferMesh>(w,h,a.sealed,paths);
        std::vector<Value> data(a.mesh->cells.size());
        for(unsigned i=0;i<count;++i) {
            unsigned index=r.get();
            valid(index<data.size() && (!i || index>last));
            if constexpr(C) data[index]=gas();
            else data[index]=r.real();
            valid(data[index]!=Value{});
            last=index;
        }
        a.publish(data);
    }
    auto b=a.residual();
    valid(r.rest.empty() && std::abs(b.air)<1e-6 && std::abs(b.joules)<.01 &&
          std::abs(b.oxygen)<1e-6 && std::abs(b.smoke)<1e-6);
    return a;
}
namespace {
// A dyadic overlay is a merge of two ordered lists of leaves. The smaller
// leaf is the intersection, including at clipped outer boundaries.
struct FaceProjection {
    using Mesh=TransferMesh;
    struct Piece {int air,smoke;double fraction;}; // fraction of air cell volume
    struct Passage {int face,left,right;double fraction;};
    struct Side {int face,slot;double sign;};
    struct Interpolation {int low,left,right;double a,b;};
    std::vector<Piece> pieces;
    std::vector<Passage> passages;
    std::vector<Side> sides;
    std::vector<Interpolation> inside;
    size_t airFiner{},smokeFiner{},divided{};
    int slots{};
    using Mapping=IndependentAir::Mapping;
    Mapping mapping=Mapping::cached;
    // The original cache stores whole-field indices. A local block instead
    // owns offsets relative to a single gas range and its two tracer patches.
    struct Block {
        struct Offset {int face,left,right;unsigned weight;};
        std::vector<Offset> crossings;
        std::vector<double> weights;
        size_t divided{};
        void add(int face,int l,int r,double fraction) {
            auto it=std::find(weights.begin(),weights.end(),fraction);
            unsigned index=unsigned(it-weights.begin());
            if(it==weights.end()) weights.push_back(fraction);
            crossings.push_back({face,l,r,index});
            divided+=fraction!=1;
        }
    };
    struct Binding {
        const Mesh::Face *key;
        const Mesh::Patch *left,*right;
        int start,l,r;
        std::shared_ptr<const Block> block;
    };
    std::vector<Binding> blocks;
    size_t bytes() const {
        size_t n=sizeof(*this)+pieces.capacity()*sizeof(Piece)+passages.capacity()*sizeof(Passage)
              +sides.capacity()*sizeof(Side)+inside.capacity()*sizeof(Interpolation)+blocks.capacity()*sizeof(Binding);
        for(auto &b:blocks) n+=sizeof(Block)+b.block->crossings.capacity()*sizeof(Block::Offset)
                                            +b.block->weights.capacity()*sizeof(double);
        return n;
    }
    // Temporary overlap indices. Direct mode traverses face tiles on
    // demand, without keeping a list of crossings between ticks.
    struct Overlay {
        const Mesh &air,&smoke;
        int n,m,slots{};
        std::vector<int> target,parent,base;
        size_t airFiner{},smokeFiner{};
        Overlay(const Mesh &a,const Mesh &s):air(a),smoke(s),n(int(a.cells.size())),m(int(s.cells.size())),
            target(n+1,-1),parent(m+1,-1),base(n+1,-1) {}
        template<class F> void volumes(F emit) {
            target[n]=m;
            int i=0,j=0;
            // Clipped fields skip invalid children. Advance by the next
            // occupied path in traversal order, including gaps in the cube.
            auto next=[](const Mesh &mesh,int index) {
                if(size_t(index+1)==mesh.cells.size()) return UINT64_MAX;
                auto &c=mesh.cells[index+1];
                return uint64_t(c.path)<<(3*c.level);
            };
            while(i<n && j<m) {
                auto &a=air.cells[i],&s=smoke.cells[j];
                if(a.level<=s.level) {
                    target[i]=j;
                    airFiner+=a.level<s.level;
                    emit(Piece{i,j,1});
                } else {
                    if(base[i]<0) {base[i]=slots;slots+=6;}
                    parent[j]=i;
                    ++smokeFiner;
                    emit(Piece{i,j,s.volume/a.volume});
                }
                auto x=next(air,i),y=next(smoke,j);
                i+=x<=y;j+=x>=y;
            }
            valid(i==n && j==m);
        }
        template<class F> void interiors(F emit) const {
            if(smokeFiner) smoke.visit([&](const Mesh::Face &e,int l,int r,size_t) {
                int k=parent[l];
                if(k<0 || k!=parent[r]) return;
                // Linear reconstruction between area-averaged opposite sides.
                // The floor side receives no flux. Only interior planes use it.
                int d=int(e.normal)-1;
                auto &a=air.cells[k];
                double t=(smoke.cells[r].lo[d]-a.lo[d])/a.span[d];
                double fraction=e.area()*a.span[d]/a.volume;
                emit(Interpolation{base[k]+2*d,l,r,(1-t)*fraction,t*fraction});
            });
        }
        template<class F> void boundaries(F emit) const {
            if(!slots) return;
            air.visit([&](const Mesh::Face &e,int l,int r,size_t face) {
                if(base[l]<0 && base[r]<0) return;
                int d=int(std::abs(e.normal))-1;
                bool positive=e.normal>0;
                if(base[l]>=0) emit(Side{int(face),base[l]+2*d+positive,positive?1.:-1.});
                if(base[r]>=0) emit(Side{int(face),base[r]+2*d,1});
            });
        }
        static Vec axis(int d,double v) {
            return {d==0?v:0,d==1?v:0,d==2?v:0};
        }
        template<class F> void tiles(const Mesh::Range &range,F emit) const {
            int index=0;
            for(auto &e:range.faces) {
                int f=index++,l=range.a+e.a,r=range.b+e.b;
                int u=target[l],v=target[r];
                if(u>=0 && v>=0) {
                    if(u!=v) emit(f,u,v,1.);
                    continue;
                }
                int d=int(std::abs(e.normal))-1;
                bool positive=e.normal>0;
                // Tile just the shared plane. The finer air leaf gives the
                // footprint. Quarter-metre offsets select each adjacent leaf.
                auto &a=air.cells[l];
                auto &tile=r==n || a.level<=air.cells[r].level?a:air.cells[r];
                int x=(d+1)%3,y=(d+2)%3;
                Vec origin=tile.lo+axis(d,a.lo[d]+(positive?a.span[d]:0)-tile.lo[d]);
                double covered=0;
                auto project=[&](auto &&self,Vec p,int level)->void {
                    int left=u<0?smoke.find(p+axis(d,positive?-.25:.25)):u;
                    int right=v<0?smoke.find(p+axis(d,.25)):v;
                    if(smoke.cells[left].level<level || (right<m && smoke.cells[right].level<level)) {
                        double h=(1<<level)*.25;
                        for(int b=0;b<4;++b) {
                            auto q=p+axis(x,(b&1)*h)+axis(y,(b>>1)*h);
                            if(q[x]<smoke.extent[x] && q[y]<smoke.extent[y]) self(self,q,level-1);
                        }
                        return;
                    }
                    double edge=(1<<level)*.5;
                    double area=std::min(edge,smoke.extent[x]-p[x])*std::min(edge,smoke.extent[y]-p[y]);
                    covered+=area;
                    if(left!=right) emit(f,left,right,area/e.area());
                };
                project(project,origin,tile.level);
                valid(covered==e.area());
            }
        }
    };
    FaceProjection()=default;
    FaceProjection(const Mesh &air,const Mesh &smoke,Mapping mode,const FaceProjection *old,
                   IndependentAir::Profile &work):mapping(mode) {
        Overlay overlay(air,smoke);
        pieces.reserve(std::max(air.cells.size(),smoke.cells.size()));
        overlay.volumes([&](Piece p){pieces.push_back(p);});
        slots=overlay.slots;
        airFiner=overlay.airFiner;smokeFiner=overlay.smokeFiner;
        overlay.interiors([&](Interpolation p){inside.push_back(p);});
        overlay.boundaries([&](Side p){sides.push_back(p);});
        std::unordered_map<const Mesh::Face*,const Binding*> lookup;
        if(mapping==Mapping::local) {
            blocks.reserve(air.ranges.size());
            if(old) for(auto &b:old->blocks) if(b.key) lookup.emplace(b.key,&b);
        } else passages.reserve(air.faceCount);
        int start=0;
        for(auto &r:air.ranges) {
            if(mapping==Mapping::cached) {
                overlay.tiles(r,[&](int i,int u,int v,double w) {
                    passages.push_back({start+i,u,v,w});
                    divided+=w!=1;
                });
                ++work.builtRanges;
            } else {
                // A coarse gas region can cover multiple tracer patches.
                // Such a range needs a fresh traversal after any regrid.
                Binding b{r.faces.data(),nullptr,nullptr,start,0,0,nullptr};
                auto bind=[&](int cell,int &offset,const Mesh::Patch *&patch) {
                    if(size_t(cell)==air.cells.size()) {offset=int(smoke.cells.size());return;}
                    auto &a=air.cells[cell];
                    auto &region=smoke.regions[smoke.locate(a.lo)];
                    patch=region.patch.get();
                    offset=region.base;
                    if(patch->level<a.level) b.key=nullptr;
                };
                bind(r.a,b.l,b.left);bind(r.b,b.r,b.right);
                auto prior=lookup.find(b.key);
                if(prior!=lookup.end() && prior->second->left==b.left && prior->second->right==b.right) {
                    b.block=prior->second->block;
                    ++work.reusedRanges;
                } else {
                    auto block=std::make_shared<Block>();
                    block->crossings.reserve(r.faces.size());
                    overlay.tiles(r,[&](int i,int u,int v,double w){block->add(i,u-b.l,v-b.r,w);});
                    b.block=block;
                    ++work.builtRanges;
                }
                divided+=b.block->divided;
                blocks.push_back(std::move(b));
            }
            start+=int(r.faces.size());
        }
    }
    size_t apply(const AirMotion &motion,const Mesh &smoke,std::vector<double> &amount) const {
        int n=int(smoke.cells.size());
        struct Row {double mass,specific,remaining;};
        std::vector<Row> rows(n+1);
        std::optional<Overlay> direct;
        if(!motion.mesh) {
            for(int i=0;i<n;++i) rows[i].mass=smoke.cells[i].volume;
        } else if(pieces.empty()) {
            direct.emplace(*motion.mesh,smoke);
            direct->volumes([&](Piece p){rows[p.smoke].mass+=motion.mass[p.air]*p.fraction;});
        } else for(auto &p:pieces) rows[p.smoke].mass+=motion.mass[p.air]*p.fraction;
        for(int i=0;i<n;++i) {
            rows[i].specific=amount[i]/rows[i].mass;
            rows[i].remaining=amount[i];
        }
        rows[n].mass=1;
        size_t limited=0;
        // A reconstructed velocity can drain a small subcell too quickly.
        // Spend only its initial inventory. New arrivals wait one tick.
        auto send=[&](int from,int to,double value) {
            auto &remaining=rows[from].remaining;
            if(value>remaining) {value=remaining;++limited;}
            remaining-=value;
            amount[from]-=value;
            amount[to]+=value;
        };
        auto advect=[&](int l,int r,double q) {
            if(q>0) send(l,r,q*rows[l].specific);
            else send(r,l,-q*rows[r].specific);
        };
        if(direct) {
            int start=0;
            for(auto &r:motion.mesh->ranges) {
                direct->tiles(r,[&](int i,int l,int r,double w){advect(l,r,motion.flux[start+i]*w);});
                start+=int(r.faces.size());
            }
        } else if(mapping==Mapping::local) {
            for(auto &b:blocks) for(auto &p:b.block->crossings)
                advect(b.l+p.left,b.r+p.right,motion.flux[b.start+p.face]*b.block->weights[p.weight]);
        } else for(auto &p:passages) advect(p.left,p.right,motion.flux[p.face]*p.fraction);
        std::vector<double> side(direct?direct->slots:slots);
        auto add=[&](Side s){side[s.slot]+=motion.flux[s.face]*s.sign;};
        auto between=[&](Interpolation p){advect(p.left,p.right,side[p.low]*p.a+side[p.low+1]*p.b);};
        if(direct) {
            direct->boundaries(add);
            direct->interiors(between);
        } else {
            for(auto &p:sides) add(p);
            for(auto &p:inside) between(p);
        }
        smoke.visit([&](const Mesh::Face &e,int l,int r,size_t) {
            double mix=mixing(e,std::min(rows[l].mass,rows[r].mass),r==n,motion.refinement.mixing);
            double q=mix*(rows[l].specific-rows[r].specific);
            if(q>0) send(l,r,q);
            else send(r,l,-q);
        });
        return limited;
    }
};
} // namespace
struct IndependentAir::Tracer {
    std::shared_ptr<const PatchValues<double>> values;
    double total{};
    std::shared_ptr<const TransferMesh> mesh;
    std::shared_ptr<const FaceProjection> projection;
};
void IndependentAir::step(Policy policy,Profile *profile,Flow *sample,BoundaryHeat *heatOut,AirMaterials *materials) {
    using Clock=std::chrono::steady_clock;
    Profile timings;
    auto start=profile?Clock::now():Clock::time_point{};
    auto mark=[&](double &ms) {
        if(!profile) return;
        auto now=Clock::now();
        ms=std::chrono::duration<double,std::milli>(now-start).count();
        start=now;
    };
    auto carrier=gas;
    CondensedAir::Meter meter(nullptr);
    BoundaryHeat totals=heatOut?heatOut->fresh():BoundaryHeat{};
    if(heatOut) meter.heat=&totals;
    AirMotion motion;
    valid(policy.mapping==Mapping::cached || policy.mapping==Mapping::local || policy.mapping==Mapping::direct);
    valid(policy.smoke==Smoke::independent || policy.smoke==Smoke::aligned);
    valid(std::isfinite(policy.oxygenGuard) && policy.oxygenGuard>=0);
    valid(std::isfinite(policy.energyWeight) && policy.energyWeight>=0);
    valid(std::isfinite(policy.thermalGuard) && policy.thermalGuard>=0);
    valid(std::isfinite(policy.boundaryGuard) && policy.boundaryGuard>=0);
    valid(policy.mixing==Mixing::original || policy.mixing==Mixing::boundary || policy.mixing==Mixing::series ||
          policy.mixing==Mixing::advectionOnly);
    valid(std::isfinite(policy.pressureTolerance) && policy.pressureTolerance>=0);
    valid(std::isfinite(policy.reusePressure) && policy.reusePressure>=0);
    valid(policy.forcing==Forcing::original || policy.forcing==Forcing::vertical || policy.forcing==Forcing::prepared);
    if(policy.forcing==Forcing::prepared) {
        motion.previous=gas.mesh.get();
        motion.coefficients=coefficients;
    }
    if(policy.sweeps!=8)
        valid((policy.sweeps==1 || policy.sweeps==2 || policy.sweeps==4) &&
              !policy.regionalPressure && !policy.reusePressure && !policy.pressureTolerance);
    if(auto regionalLimit=policy.regionalPressure) {
        valid(*regionalLimit>=0 && *regionalLimit<=.001 && !policy.reusePressure &&
              !policy.pressureTolerance && !policy.layout);
        motion.previous=gas.mesh.get();
        motion.prior=regional.get();
    }
    if(policy.reusePressure) {
        valid(!policy.pressureTolerance && !policy.layout && policy.maxPressureAge>0 &&
              policy.maxPressureAge<=8 && policy.reusePressure<=.001);
        motion.solution=solution;
        motion.previous=gas.mesh.get();
        motion.sources=gas.fires;
        motion.tick=gas.ticks;
    }
    if(!(std::abs(policy.wind)<=1)) throw std::invalid_argument("Unsupported air speed");
    if(auto &p=policy.panels; p && (policy.layout || p->width!=gas.width || p->height!=gas.height))
        throw std::invalid_argument("Incompatible panel layout");
    motion.work=profile?&timings:nullptr;
    motion.refinement=policy;
    AirMaterials staged;
    if(materials) {
        valid(materials->geometry==policy.panels);
        staged=*materials;
        staged.receipt={};
        motion.materials=&staged;
    }
    if(auto layout=policy.layout) {
        valid(layout->ticks==gas.ticks+1 && layout->width==gas.width && layout->height==gas.height &&
              layout->sealed==gas.sealed && layout->mesh);
        motion.layout=layout->mesh;
    }
    carrier.advance(true,meter,&motion);
    auto commit=[&] {
        if(carrier.mesh && motion.regional)
            motion.regional->changed(*carrier.mesh,gas.values.get(),*carrier.values);
        gas=std::move(carrier);
        regional=gas.mesh?std::move(motion.regional):nullptr;
        coefficients=gas.mesh?std::move(motion.coefficients):nullptr;
        solution=gas.mesh?std::move(motion.solution):nullptr;
        if(materials) *materials=std::move(staged);
        if(heatOut) *heatOut=totals;
        if(sample) *sample={std::move(motion.mass),std::move(motion.flux),motion.mesh};
    };
    mark(timings.air);
    if(!tracer && motion.emissions.empty()) {
        commit();
        if(profile) *profile=timings;
        return;
    }
    auto next=std::make_shared<Tracer>();
    auto mesh=tracer?tracer->mesh:nullptr;
    std::vector<double> amount(mesh?mesh->cells.size()+1:0);
    if(tracer) tracer->values->unpack(amount);
    bool regrid=!mesh || gas.ticks%10==0;
    if(!regrid) for(auto &[p,q]:motion.emissions)
        if(mesh->cells[mesh->find(p)].level>0) regrid=true;
    if(policy.smoke==Smoke::aligned && motion.mesh) {
        if(mesh!=motion.mesh) {
            if(mesh) amount=remap<double>(*mesh,*motion.mesh,amount);
            else amount.resize(motion.mesh->cells.size()+1);
            mesh=motion.mesh;
        }
    } else if(regrid || mesh->panels!=policy.panels) {
        Splits split;
        if(mesh && (!regrid || (gas.ticks%10 && policy.refineSourcesOnly))) split=mesh->splits;
        else if(mesh) split=adaptation<double,true>(*mesh,amount);
        if(regrid) for(auto &[p,q]:motion.emissions) requestSource<true>(split,gas.width,gas.height,p);
        requestPanels(split,policy.panels.get());
        if(!mesh || split!=mesh->splits || mesh->panels!=policy.panels) {
            std::shared_ptr<const TransferMesh> replacement;
            if(policy.shareTopology && motion.mesh && motion.mesh->splits==split) replacement=motion.mesh;
            else replacement=std::make_shared<TransferMesh>(gas.width,gas.height,gas.sealed,split,mesh.get(),
                                                           policy.shareTopology?motion.mesh.get():nullptr,policy.panels);
            if(mesh) amount=remap<double>(*mesh,*replacement,amount);
            else amount.resize(replacement->cells.size()+1);
            mesh=replacement;
        }
    }
    next->mesh=mesh;
    mark(timings.adapt);
    if(motion.mesh && policy.mapping!=Mapping::direct) {
        // Both old snapshots keep the pointer keys alive until publication.
        auto old=tracer && gas.mesh?tracer->projection:nullptr;
        if(old && old->mapping==policy.mapping && tracer->mesh==mesh && motion.mesh==gas.mesh)
            next->projection=old;
        else next->projection=std::make_shared<FaceProjection>(*motion.mesh,*mesh,policy.mapping,old.get(),timings);
    }
    mark(timings.mapping);
    // Without a cache traverse on demand. Implicit air supplies unit density.
    const FaceProjection ambient;
    auto &projection=next->projection?*next->projection:ambient;
    timings.limited=projection.apply(motion,*mesh,amount);
    double generated=released;
    for(auto &[p,q]:motion.emissions) {amount[mesh->find(p)]+=q;generated+=q;}
    mark(timings.transfer);
    for(int i=0;i<int(mesh->cells.size());++i) if(amount[i]!=0) {
        valid(amount[i]>0);
        next->total+=amount[i];
    }
    next->values=PatchValues<double>::pack(mesh,amount,tracer?tracer->values.get():nullptr);
    double out=escaped+amount.back();
    valid(amount.back()>=0 && std::abs(next->total+out-generated)<1e-6);
    commit();
    tracer=next->values?std::move(next):nullptr;
    released=generated;
    escaped=out;
    mark(timings.publication);
    if(profile) *profile=timings;
}
FieldReading IndependentAir::at(Vec p) const {
    auto result=gas.at(p);
    if(tracer) {
        int i=tracer->mesh->find(p);
        result.smoke=tracer->values->get(tracer->mesh->locate(p),i)/tracer->mesh->cells[i].volume;
    }
    return result;
}
IndependentAir::Support IndependentAir::support(Vec p) const {
    gas.validate(p);
    auto edge=[&](const TransferMesh &m){return .5*(1<<m.cells[m.find(p)].level);};
    return {gas.mesh?edge(*gas.mesh):0,tracer?edge(*tracer->mesh):0};
}
Gas IndependentAir::inventory() const {
    auto g=gas.inventory();g.smoke=tracer?tracer->total:0;return g;
}
Gas IndependentAir::exports() const {
    auto g=gas.exports();g.smoke=escaped;return g;
}
Gas IndependentAir::production() const {
    auto g=gas.production();g.smoke=released;return g;
}
const void *IndependentAir::pressureAt(Vec p) const {
    gas.validate(p);
    return regional?regional->blocks[gas.mesh->locate(p)].trace.get():nullptr;
}
IndependentAir::Stats IndependentAir::stats() const {
    Stats s{};
    s.air=gas.stats();
    if(solution) s.pressureBytes=solution->bytes();
    if(regional) s.pressureBytes=regional->bytes();
    if(coefficients) s.coefficientBytes=coefficients->bytes();
    if(tracer) {
        auto &t=*tracer;
        s.smoke.cells=t.mesh->cells.size();
        s.smoke.faces=t.mesh->faceCount;
        s.smoke.bytes=sizeof(t)+t.mesh->bytes();
        t.values->describe(s.smoke);
        for(auto c:t.mesh->cells.index) ++s.smoke.levels[c->level];
        if(gas.mesh==t.mesh) {
            s.sharedPatches=t.mesh->regions.size();
            s.sharedBytes=t.mesh->bytes();
        } else if(gas.mesh) {
            for(auto &r:t.mesh->regions) {
                auto peer=gas.mesh->region(r.patch->path);
                if(peer && peer->patch==r.patch) {++s.sharedPatches;s.sharedBytes+=r.patch->bytes();}
            }
            for(auto &[k,v]:t.mesh->links) {
                auto it=gas.mesh->links.find(k);
                if(it!=gas.mesh->links.end() && it->second==v)
                    s.sharedBytes+=sizeof(*v)+v->capacity()*sizeof(TransferMesh::Face);
            }
        }
        if(t.projection) {
            auto &p=*t.projection;
            s.mapBytes=p.bytes();
            s.airFiner=p.airFiner;s.smokeFiner=p.smokeFiner;
            s.internal=p.inside.size();s.divided=p.divided;
        }
    }
    return s;
}
IndependentAir IndependentAir::separate(const CondensedAir &coupled) {
    IndependentAir out(coupled.width,coupled.height,coupled.sealed);
    out.gas=coupled;
    auto &a=out.gas;
    out.released=a.generated.smoke;
    out.escaped=a.exported.smoke;
    a.generated.smoke=a.exported.smoke=a.stored.smoke=0;
    if(a.mesh && coupled.stored.smoke>0) {
        auto t=std::make_shared<Tracer>();
        t->mesh=a.mesh;
        std::vector<Gas> carrier(a.mesh->cells.size());
        a.values->unpack(carrier);
        std::vector<double> soot(carrier.size());
        for(size_t i=0;i<carrier.size();++i) {
            soot[i]=carrier[i].smoke;
            t->total+=soot[i];
            carrier[i].smoke=0;
        }
        t->values=PatchValues<double>::pack(t->mesh,soot,nullptr);
        out.tracer=t;
        a.publish(carrier);
    }
    return out;
}
save::Bytes IndependentAir::save() const {
    auto carrier=gas.save();
    records::Writer w;
    w.put(unsigned(carrier.size()));
    w.data.insert(w.data.end(),carrier.begin(),carrier.end());
    w.real(released);w.real(escaped);
    if(tracer) {
        auto &split=tracer->mesh->splits;
        std::vector<unsigned> paths(split.begin(),split.end());
        std::sort(paths.begin(),paths.end());
        w.put(unsigned(paths.size()));
        for(auto k:paths) w.put(k);
        w.put(unsigned(tracer->values->records));
        tracer->values->visit([&](unsigned cell,double amount){w.put(cell);w.real(amount);});
    } else {w.put(0);w.put(0);}
    valid(w.data.size()+8<=A::sparseLimit);
    records::Writer file;
    file.put(0x314d5349); // ISM1
    file.put(records::checksum(w.data));
    file.data.insert(file.data.end(),w.data.begin(),w.data.end());
    return file.data;
}
IndependentAir IndependentAir::load(records::View bytes) {
    records::Reader r{bytes};
    valid(bytes.size()<=A::sparseLimit && r.get()==0x314d5349);
    auto hash=r.get();
    valid(records::checksum(r.rest)==hash);
    auto size=r.get();
    auto a=CondensedAir::load(r.take(size));
    valid(a.stored.smoke==0 && a.generated.smoke==0 && a.exported.smoke==0);
    IndependentAir out(a.width,a.height,a.sealed);
    out.released=r.real();out.escaped=r.real();
    valid(out.released>=0 && out.escaped>=0);
    auto count=r.get();
    valid(count<=maxCells && count<=r.rest.size()/4);
    Splits split;
    unsigned last=0;
    for(unsigned i=0;i<count;++i) {
        auto key=r.get();
        valid(key>last && (key==1 || split.contains(key/8)));
        split.insert(key);
        last=key;
    }
    count=r.get();
    valid(count<=maxCells && (count || split.empty()) && count<=r.rest.size()/12);
    if(count) {
        auto t=std::make_shared<Tracer>();
        t->mesh=std::make_shared<TransferMesh>(a.width,a.height,a.sealed,split);
        std::vector<double> data(t->mesh->cells.size());
        for(unsigned i=0;i<count;++i) {
            auto index=r.get();
            double amount=r.real();
            valid(amount>0 && index<t->mesh->cells.size() && (!i || index>last));
            data[index]=amount;
            t->total+=amount;
            last=index;
        }
        t->values=PatchValues<double>::pack(t->mesh,data,nullptr);
        out.tracer=t;
    }
    out.gas=std::move(a);
    valid(r.rest.empty() && std::abs(out.residual().smoke)<1e-6);
    return out;
}
template class AdaptiveTransport<true>;
template class AdaptiveTransport<false>;
} // namespace spatial
