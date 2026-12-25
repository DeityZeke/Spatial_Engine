#include "condensed_air.hpp"
#include <chrono>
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

// The upper tree routes queries and orders the solve. Each 8 m subtree
// (or larger unsplit cell) owns its own immutable local topology. Interface
// indices are local to the two participants, never to the current field.
struct TransferMesh {
    static constexpr int cut=4;
    struct Node {int child[8]{};};
    struct Cell {Vec lo,span;double volume;unsigned path;int level;};
    struct Face {int a,b;double k,mix,vertical,area;};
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
            return {a,b,6*area/distance,.04*area*dt/distance,d==1?area:0,area};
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
                    if(c.lo[d]==0 && d!=1) exterior.push_back(face(i,0,area,c.span[d]*.5,d));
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
    struct Range {std::span<const Face> faces;int a,b;};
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
    size_t faceCount{},branchCount{},reused{},keptFaces{};
    static int depth(int w,int h) {return int(std::bit_width(unsigned(2*std::max(w,h)-1)));}
    const Region *region(unsigned key) const {
        auto p=positions.find(key);
        return p==positions.end()?nullptr:&regions[p->second];
    }
    void bind(const List &faces,int a,int b,bool keep) {
        if(faces.empty()) return;
        ranges.push_back({faces,a,b});
        faceCount+=faces.size();
        if(keep) keptFaces+=faces.size();
    }
    void connect(int a,int b,int d,const TransferMesh *old) {
        auto &u=regions[a],&v=regions[b];
        auto &p=*u.patch,&q=*v.patch;
        uint64_t key=uint64_t(p.path)<<32|q.path;
        auto &link=links[key];
        if(old) {
            auto it=old->links.find(key);
            if(it!=old->links.end() && old->region(p.path)->patch==u.patch && old->region(q.path)->patch==v.patch)
                link=it->second;
        }
        bool keep=bool(link);
        if(!keep) {
            auto list=std::make_shared<List>();
            auto add=[&](int i,int j,int axis){list->push_back(p.shared(i,j,axis,q));};
            p.join(p.root,q.root,d,q,add);
            link=list;
        }
        bind(*link,u.base,v.base,keep);
    }
    int build(Vec p,int l,unsigned key,bool sealed,const TransferMesh *old,const Splits &dirty) {
        if(l>cut && splits.contains(key))
            return top.branch(p,l,key,extent,
                [&](Vec q,int h,unsigned child){return build(q,h,child,sealed,old,dirty);},
                [&](int a,int b,int d){connect(a,b,d,old);});
        auto previous=old && !dirty.contains(key)?old->region(key):nullptr;
        auto patch=previous?previous->patch:std::make_shared<const Patch>(p,l,key,extent,sealed,splits);
        int base=int(cells.size()),id=int(regions.size());
        if(cells.size()+patch->cells.size()>maxCells) throw std::length_error("AdaptiveTransport cell budget");
        regions.push_back({patch,base});
        positions.emplace(key,id);
        if(previous) ++reused;
        for(auto &cell:patch->cells) cells.index.push_back(&cell);
        branchCount+=patch->nodes.size();
        bind(patch->inside,base,base,previous!=nullptr);
        return ~id;
    }
    TransferMesh(int w,int h,bool sealed,const Splits &split,const TransferMesh *old=nullptr)
        :extent{double(w),double(h),double(w)},level(depth(w,h)),splits(split) {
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
        root=build({},level,1,sealed,old,dirty);
        valid(branchCount+top.nodes.size()==split.size());
        for(auto &r:regions) {
            auto prior=old?old->region(r.patch->path):nullptr;
            bind(r.patch->exterior,r.base,int(cells.size()),prior && prior->patch==r.patch);
        }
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
        for(auto &r:regions) n+=r.patch->bytes();
        for(auto &[k,v]:links) n+=sizeof(List)+v->capacity()*sizeof(Face);
        return n;
    }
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
template<bool C>
void requestSources(Splits &split,int width,int height,std::span<const Burner> fires) {
    int root=TransferMesh::depth(width,height);
    for(auto &f:fires) if(f.on && f.fuel) {
        auto p=f.position;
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
template<class V>
Splits adaptation(const TransferMesh &m,std::span<const V> state,unsigned channels=15,
                  bool hysteresis=true,bool frontGuard=true,bool singleLevel=true) {
    size_t n=m.cells.size();
    std::vector<FieldReading> sample(n+1);
    std::vector<double> jump(n+1);
    for(size_t i=0;i<n;++i) sample[i]=read(amounts(state[i]),m.cells[i].volume);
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
        if constexpr(std::is_same_v<V,Gas>)
            d=std::max({d,1200*std::abs(a.oxygen-b.oxygen),2000*std::abs(a.smoke-b.smoke),
                        40*std::abs(a.density-b.density)});
        jump[left]=std::max(jump[left],d);
        jump[right]=std::max(jump[right],d);
    });
    if constexpr(std::is_same_v<V,Gas>) {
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
            auto &f=front[block[i]];
            if(jump[i]>1e-5) f=std::max(f,strength);
            bool fine=jump[i]>1e-5 && std::max(strength,std::abs(a.density-1)/.035)>(c.level || !hysteresis?1.:.18);
            if(fine) jump[i]=2;
            else jump[i]=std::min(jump[i],c.level?1.:.25);
        }
        if(frontGuard) m.visit([&](const TransferMesh::Face &,int left,int right,size_t) {
            if(size_t(right)>=n || block[left]==block[right]) return;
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
template<class Meter>
void diffuse(const TransferMesh &m,std::vector<double> &energy,Meter &meter) {
    size_t n=m.cells.size();
    std::vector<double> specific(n+1);
    meter.scratch();
    for(size_t i=0;i<n;++i) specific[i]=energy[i]/m.cells[i].volume;
    m.visit([&](const TransferMesh::Face &e,int left,int right,size_t) {
        double mix=std::min(e.mix,.018*e.area*std::min(m.cells[left].volume,size_t(right)==n?1.:m.cells[right].volume));
        double q=1.5*mix*(specific[left]-specific[right]);
        energy[left]-=q;
        energy[right]+=q;
    });
}
template<class Meter>
void transport(const TransferMesh &m,std::vector<Gas> &state,Meter &meter) {
    // State stores excess air, heat, oxygen above the ambient fraction
    // of actual air, and smoke. Avoid subtracting two large gas totals.
    struct Row {double rhs,diagonal,out,temp,mass;Gas specific;};
    size_t n=m.cells.size();
    std::vector<Row> rows(n+1);
    std::vector<double> pressure(n+1),next(n+1),rate(m.faceCount);
    meter.scratch();
    for(size_t i=0;i<=n;++i) {
        auto g=state[i];
        double volume=i<n?m.cells[i].volume:1.;
        double mass=actual(volume,g.air);
        pressure[i]=g.air/volume;
        rows[i]={g.air/dt,volume/dt,0,g.joules/(cp*mass),mass,Gas{0,g.joules,g.oxygen,g.smoke}*(1/mass)};
    }
    m.visit([&](const TransferMesh::Face &e,int left,int right,size_t i) {
        auto &a=rows[left],&b=rows[right];
        double t=.5*(a.temp+b.temp);
        double q=1.6*t/(50+std::abs(t))*e.vertical;
        rate[i]=q;
        a.rhs-=q;b.rhs+=q;
        a.diagonal+=e.k;b.diagonal+=e.k;
    });
    for(int sweep=0;sweep<8;++sweep) {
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
    m.visit([&](const TransferMesh::Face &e,int left,int right,size_t i) {
        double q=rate[i]+=e.k*(pressure[left]-pressure[right]);
        rows[q>0?left:right].out+=std::abs(q);
    });
    m.visit([&](const TransferMesh::Face &e,int left,int right,size_t i) {
        double q=rate[i]*dt;
        int donor=q>0?left:right;
        auto &r=rows[donor];
        if(size_t(donor)<n && r.out*dt>.55*r.mass) q*=.55*r.mass/(r.out*dt);
        auto gradient=rows[left].specific+rows[right].specific*(-1);
        gradient.joules*=1.5;
        double mix=std::min(e.mix,.018*e.area*std::min(rows[left].mass,rows[right].mass));
        auto transfer=r.specific*q+gradient*mix;
        transfer.air=q;
        state[left]=state[left]+transfer*(-1);
        state[right]=state[right]+transfer;
    });
}
} // namespace

template<bool C> AdaptiveTransport<C>::AdaptiveTransport(int w,int h,bool insulated):width(w),height(h),sealed(insulated) {
    valid(w>=2 && h>=2 && w<=512 && h<=512);
}
template<bool C> void AdaptiveTransport<C>::validate(Vec p) const {
    valid(p.x>=0 && p.y>=0 && p.z>=0 && p.x<width && p.y<height && p.z<width);
}
template<bool C> void AdaptiveTransport<C>::publish(std::span<const Value> data) {
    entries.clear();
    stored={};
    for(unsigned i=0;i<data.size();++i) if(data[i]!=Value{}) {
        auto g=amounts(data[i]);
        auto a=read(g,mesh->cells[i].volume);
        valid(std::isfinite(a.degrees+a.density+a.smoke) && a.degrees>=-273.15 &&
              a.oxygen>=0 && a.oxygen<=1 && g.smoke>=0);
        entries.push_back({i,data[i]});
        stored=stored+g;
    }
    if(entries.empty()) {mesh.reset();std::vector<Entry>{}.swap(entries);}
    else if(entries.capacity()>2*entries.size()) entries.shrink_to_fit();
}
template<bool C> void AdaptiveTransport<C>::fill(double degrees,int metres) {
    valid(metres>0 && metres<=512 && std::has_single_bit(unsigned(metres)) && !ticks && entries.empty());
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
    auto it=std::lower_bound(entries.begin(),entries.end(),i,[](auto &e,unsigned k){return e.cell<k;});
    return read(it!=entries.end() && it->cell==i?amounts(it->value):Gas{},mesh->cells[i].volume);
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
template<bool C> void AdaptiveTransport<C>::advance(bool reuse,Meter &meter) {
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
    if(!mesh && !lit) {++ticks;return;}
    std::vector<Value> data(mesh?mesh->cells.size()+1:0);
    for(auto &e:entries) data[e.cell]=e.value;
    meter.scratch();
    if(regrid) {
        Splits split;
        if(mesh) split=adaptation<Value>(*mesh,data);
        requestSources<C>(split,width,height,fires);
        bool changed=!mesh || split!=mesh->splits;
        meter.mark(&Profile::adapt);
        if(changed) {
            auto replacement=std::make_shared<TransferMesh>(width,height,sealed,split,reuse?mesh.get():nullptr);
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
    if constexpr(C) transport(*mesh,data,meter);
    else diffuse(*mesh,data,meter);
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
            data[i]=data[i]+added;
            generated=generated+added;
        } else {data[i]+=q;generated.joules+=q;}
    }
    exported=exported+amounts(data.back());
    data.pop_back();
    meter.mark(&Profile::solve);
    publish(data);
    ++ticks;
}
template<bool C> void AdaptiveTransport<C>::step(bool reuse,Profile *profile) {
    Meter meter(profile);
    auto next=*this;
    next.advance(reuse,meter);
    *this=std::move(next);
    meter.mark(&Profile::publish);
}
template<bool C> auto AdaptiveTransport<C>::retention() const -> std::vector<Retention> {
    std::vector<Retention> result;
    if(!mesh) return result;
    std::vector<Value> data(mesh->cells.size());
    for(auto &e:entries) data[e.cell]=e.value;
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
    s.records=entries.size();
    s.bytes=sizeof(*this)+entries.capacity()*sizeof(Entry)+fires.capacity()*sizeof(Burner);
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
    w.put(unsigned(entries.size()));
    for(auto &e:entries) {
        w.put(e.cell);
        if constexpr(C) gas(e.value);
        else w.real(e.value);
    }
    valid(w.data.size()+8<=A::sparseLimit);
    records::Writer file;
    file.put(C?0x31414843:0x31544843);
    file.put(records::checksum(w.data));
    file.data.insert(file.data.end(),w.data.begin(),w.data.end());
    return file.data;
}
template<bool C> AdaptiveTransport<C> AdaptiveTransport<C>::load(records::View bytes) {
    records::Reader r{bytes};
    valid(bytes.size()<=A::sparseLimit && r.get()==(C?0x31414843u:0x31544843u));
    unsigned hash=r.get();
    valid(hash==records::checksum(r.rest));
    auto flag=[&] {auto v=r.get();valid(v<=1);return bool(v);};
    auto gas=[&] {return Gas{r.real(),r.real(),r.real(),r.real()};};
    int w=int(r.get()),h=int(r.get());
    AdaptiveTransport a(w,h,flag());
    a.ticks=r.wide();
    a.generated=gas();a.exported=gas();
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
template class AdaptiveTransport<true>;
template class AdaptiveTransport<false>;
} // namespace spatial
