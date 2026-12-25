#include "condensed_air.hpp"
#include <unordered_set>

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

// Dyadic paths start at one. A depth of ten fits all three coordinates
// at half-metre resolution. Clip the last slabs to the physical boundary.
struct TransferMesh {
    struct Node {int child[8]{};};
    struct Cell {Vec lo,span;double volume;unsigned path;int level;};
    struct Face {int a,b;double k,mix,vertical,area;};
    Vec extent;
    int level,root;
    std::vector<Node> branches;
    std::vector<Cell> cells;
    std::vector<Face> faces;
    static int depth(int w,int h) {return int(std::bit_width(unsigned(2*std::max(w,h)-1)));}
    int branch(Vec lo,int l,unsigned path,const Splits &split) {
        double edge=(1<<l)*.5;
        if(!split.contains(path)) {
            if(cells.size()>=maxCells) throw std::length_error("AdaptiveTransport cell budget");
            Vec d=extent-lo;
            d={std::min(edge,d.x),std::min(edge,d.y),std::min(edge,d.z)};
            cells.push_back({lo,d,volume(d),path,l});
            return -int(cells.size());
        }
        valid(l>0);
        if(branches.size()>=maxCells) throw std::length_error("AdaptiveTransport branch budget");
        int id=int(branches.size());
        branches.emplace_back();
        for(int i=0;i<8;++i) {
            Vec p=lo+offset(i,edge*.5);
            if(p.x<extent.x && p.y<extent.y && p.z<extent.z)
                branches[id].child[i]=branch(p,l-1,path*8+i,split);
        }
        for(int d=0;d<3;++d) for(int i=0;i<8;++i) if(!(i&(1<<d))) {
            int a=branches[id].child[i],b=branches[id].child[i|(1<<d)];
            if(a && b) join(a,b,d);
        }
        return id;
    }
    void face(int a,int b,double area,double distance,int d) {
        faces.push_back({a,b,6*area/distance,.04*area*dt/distance,d==1?area:0,area});
    }
    // Subdivide the common plane only where a participant has children.
    void join(int a,int b,int d) {
        if(a<0 && b<0) {
            auto &u=cells[~a],&v=cells[~b];
            int i=(d+1)%3,j=(d+2)%3;
            face(~a,~b,std::min(u.span[i],v.span[i])*std::min(u.span[j],v.span[j]),
                 (u.span[d]+v.span[d])*.5,d);
            return;
        }
        for(int i=0;i<8;++i) if(!(i&(1<<d))) {
            int u=a<0?a:branches[a].child[i|(1<<d)],v=b<0?b:branches[b].child[i];
            if(u && v) join(u,v,d);
        }
    }
    TransferMesh(int w,int h,bool sealed,const Splits &split):extent{double(w),double(h),double(w)},level(depth(w,h)) {
        cells.reserve(4*split.size()+1);
        branches.reserve(split.size());
        faces.reserve(14*split.size()+6);
        root=branch({},level,1,split);
        valid(branches.size()==split.size());
        if(!sealed) for(int i=0;i<int(cells.size());++i) {
            auto &c=cells[i];
            for(int d=0;d<3;++d) {
                double area=c.volume/c.span[d];
                if(c.lo[d]==0 && d!=1) face(i,-1,area,c.span[d]*.5,d);
                if(c.lo[d]+c.span[d]==extent[d]) face(i,-1,area,c.span[d]*.5,d);
            }
        }
        for(auto &e:faces) if(e.b<0) e.b=int(cells.size());
    }
    int find(Vec p) const {
        Vec lo{};
        int i=root,l=level;
        while(i>=0) {
            double h=(1<<--l)*.5;
            int oct=octant(p,lo+Vec{h,h,h});
            lo=lo+offset(oct,h);
            i=branches[i].child[oct];
        }
        return ~i;
    }
    Splits paths() const {
        Splits split;
        for(auto &c:cells) for(unsigned k=c.path/8;k && split.insert(k).second;k/=8) {}
        return split;
    }
    size_t bytes() const {
        return sizeof(*this)+cells.capacity()*sizeof(Cell)+faces.capacity()*sizeof(Face)+branches.capacity()*sizeof(Node);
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
template<class V>
std::vector<V> remap(const TransferMesh &from,const TransferMesh &to,std::span<const V> input) {
    std::vector<V> out(to.cells.size()+1);
    // The two partitions are nested at every overlap. Gather small
    // supports exactly once and distribute split inventories by volume.
    for(size_t i=0;i<from.cells.size();++i) {
        auto &c=from.cells[i];
        int j=to.find(c.lo);
        if(to.cells[j].level>=c.level) out[j]=out[j]+input[i];
    }
    for(size_t j=0;j<to.cells.size();++j) {
        auto &c=to.cells[j];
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
Splits adaptation(const TransferMesh &m,std::span<const V> state) {
    size_t n=m.cells.size();
    std::vector<FieldReading> sample(n+1);
    std::vector<double> jump(n+1);
    for(size_t i=0;i<n;++i) sample[i]=read(amounts(state[i]),m.cells[i].volume);
    sample[n]=read({},1);
    for(auto &e:m.faces) {
        auto &a=sample[e.a],&b=sample[e.b];
        double d=std::abs(a.degrees-b.degrees);
        if constexpr(std::is_same_v<V,Gas>)
            d=std::max({d,1200*std::abs(a.oxygen-b.oxygen),2000*std::abs(a.smoke-b.smoke),
                        40*std::abs(a.density-b.density)});
        jump[e.a]=std::max(jump[e.a],d);
        jump[e.b]=std::max(jump[e.b],d);
    }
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
            bool fine=jump[i]>1e-5 && std::max(strength,std::abs(a.density-1)/.035)>(c.level?1.:.18);
            if(fine) jump[i]=2;
            else jump[i]=std::min(jump[i],c.level?1.:.25);
        }
        for(auto &e:m.faces) if(size_t(e.b)<n && block[e.a]!=block[e.b]) {
            if(front[block[e.a]]*.4>1) jump[e.b]=2;
            if(front[block[e.b]]*.4>1) jump[e.a]=2;
        }
    }
    Splits split;
    split.reserve(m.branches.size());
    for(size_t i=0;i<n;++i) {
        auto &c=m.cells[i];
        // Limit any information-losing merge to one level per pass.
        if(desired(jump[i])<c.level) split.insert(c.path);
        unsigned path=c.path/8;
        if(desired(jump[i]*4)>c.level) path/=8;
        for(;path && split.insert(path).second;path/=8) {}
    }
    return split;
}
void diffuse(const TransferMesh &m,std::vector<double> &energy) {
    size_t n=m.cells.size();
    std::vector<double> specific(n+1);
    for(size_t i=0;i<n;++i) specific[i]=energy[i]/m.cells[i].volume;
    for(auto &e:m.faces) {
        double mix=std::min(e.mix,.018*e.area*std::min(m.cells[e.a].volume,size_t(e.b)==n?1.:m.cells[e.b].volume));
        double q=1.5*mix*(specific[e.a]-specific[e.b]);
        energy[e.a]-=q;
        energy[e.b]+=q;
    }
}
void transport(const TransferMesh &m,std::vector<Gas> &state) {
    // State stores excess air, heat, oxygen above the ambient fraction
    // of actual air, and smoke. Avoid subtracting two large gas totals.
    struct Row {double rhs,diagonal,out,temp,mass;Gas specific;};
    size_t n=m.cells.size();
    std::vector<Row> rows(n+1);
    std::vector<double> pressure(n+1),next(n+1),rate(m.faces.size());
    for(size_t i=0;i<=n;++i) {
        auto g=state[i];
        double volume=i<n?m.cells[i].volume:1.;
        double mass=actual(volume,g.air);
        pressure[i]=g.air/volume;
        rows[i]={g.air/dt,volume/dt,0,g.joules/(cp*mass),mass,Gas{0,g.joules,g.oxygen,g.smoke}*(1/mass)};
    }
    for(size_t i=0;i<m.faces.size();++i) {
        auto &e=m.faces[i];
        auto &a=rows[e.a],&b=rows[e.b];
        double t=.5*(a.temp+b.temp);
        double q=1.6*t/(50+std::abs(t))*e.vertical;
        rate[i]=q;
        a.rhs-=q;b.rhs+=q;
        a.diagonal+=e.k;b.diagonal+=e.k;
    }
    for(int sweep=0;sweep<8;++sweep) {
        std::fill(next.begin(),next.end(),0.);
        for(auto &e:m.faces) {
            next[e.a]+=e.k*pressure[e.b];
            next[e.b]+=e.k*pressure[e.a];
        }
        for(size_t i=0;i<n;++i)
            next[i]=pressure[i]+.85*((rows[i].rhs+next[i])/rows[i].diagonal-pressure[i]);
        next[n]=0;
        pressure.swap(next);
    }
    for(size_t i=0;i<m.faces.size();++i) {
        auto &e=m.faces[i];
        double q=rate[i]+=e.k*(pressure[e.a]-pressure[e.b]);
        rows[q>0?e.a:e.b].out+=std::abs(q);
    }
    for(size_t i=0;i<m.faces.size();++i) {
        auto &e=m.faces[i];
        double q=rate[i]*dt;
        int donor=q>0?e.a:e.b;
        auto &r=rows[donor];
        if(size_t(donor)<n && r.out*dt>.55*r.mass) q*=.55*r.mass/(r.out*dt);
        auto gradient=rows[e.a].specific+rows[e.b].specific*(-1);
        gradient.joules*=1.5;
        double mix=std::min(e.mix,.018*e.area*std::min(rows[e.a].mass,rows[e.b].mass));
        auto transfer=r.specific*q+gradient*mix;
        transfer.air=q;
        state[e.a]=state[e.a]+transfer*(-1);
        state[e.b]=state[e.b]+transfer;
    }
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
    for(auto &c:trial.mesh->cells) {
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
template<bool C> void AdaptiveTransport<C>::advance() {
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
    if(regrid) {
        Splits split;
        if(mesh) split=adaptation<Value>(*mesh,data);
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
        if(!mesh || split!=mesh->paths()) {
            auto replacement=std::make_shared<TransferMesh>(width,height,sealed,split);
            if(mesh) data=remap<Value>(*mesh,*replacement,data);
            else data.resize(replacement->cells.size()+1);
            mesh=replacement;
        }
    }
    std::vector<std::pair<int,double>> sources;
    for(auto &f:fires) if(f.on && f.fuel) {
        int i=mesh->find(f.position);
        sources.emplace_back(i,read(amounts(data[i]),mesh->cells[i].volume).oxygen);
    }
    if constexpr(C) transport(*mesh,data);
    else diffuse(*mesh,data);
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
    publish(data);
    ++ticks;
}
template<bool C> void AdaptiveTransport<C>::step() {
    auto next=*this;
    next.advance();
    *this=std::move(next);
}
template<bool C> auto AdaptiveTransport<C>::stats() const -> Stats {
    Stats s;
    s.records=entries.size();
    s.bytes=sizeof(*this)+entries.capacity()*sizeof(Entry)+fires.capacity()*sizeof(Burner);
    if(mesh) {
        s.bytes+=mesh->bytes();
        s.cells=mesh->cells.size();
        s.faces=mesh->faces.size();
        for(auto &c:mesh->cells) ++s.levels[c.level];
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
    auto splits=mesh?mesh->paths():Splits{};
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
