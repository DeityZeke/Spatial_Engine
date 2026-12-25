#include "air_field.hpp"


namespace spatial {
namespace {
void check(bool ok) { if(!ok) throw std::invalid_argument("Invalid air field"); }
constexpr Vec axes[]={{1,0,0},{0,1,0},{0,0,1}};
constexpr Box slab{{0,0,-1./32},{1,1,1./32}};
constexpr ThermalMaterial timber{slab,600,1600,.15,AirField::ambient};
MaterialAssembly make(size_t i) {
    MaterialAssembly m(SolidGeometry::boxes,100+i,{}, {timber},AirField::ambient);
    m.layers(2,1./128);
    return m;
}
const ThermalStencil &stencil() {
    static const ThermalStencil s(make(0).solid().body);
    return s;
}
// Geometry support is deliberately narrow. Reject partial faces rather
// than classifying them by a point sample and allowing a leak.
Rigid placement(Box b,int w,int h) {
    for(int axis=0;axis<3;++axis) {
        Vec p=b.lo+axes[axis]*(1./32);
        if(b.hi!=p+Vec{1,1,1}-axes[axis]*(31./32)) continue;
        for(int j=0;j<3;++j)
            check(std::floor(p[j])==p[j] && p[j]>=(axis==j) && p[j]<(j==1?h:w));
        return {p,axes[(axis+1)%3],axes[(axis+2)%3],axes[axis]};
    }
    throw std::invalid_argument("Unsupported barrier");
}
bool cold(const AirField::Sheet &sheet) {
    auto field=sheet.owner.solid().body.field();
    return std::all_of(field.regions.begin(),field.regions.end(),[](auto &r){
        return !r.active && r.value.joules==0;
    });
}
double volume(double h) {return h*h*h;}
bool physical(Gas g) {
    return g.air>0 && g.oxygen>=0 && g.oxygen<=g.air && g.smoke>=0 &&
           std::isfinite(g.air+std::abs(g.joules)+g.smoke) &&
           g.joules>=-285.15*AirField::capacity*g.air;
}
}
AirField::AirField(int w,int h,Resolution mode):width(w),height(h),resolution(mode) {
    if(sparse()) {
        check(w>=2 && h>=2 && w<=512 && h<=512);
        return;
    }
    check(w>=2 && h>=2 && w<=maxWidth && h<=maxHeight && w*w*h<=maxBlocks &&
          mode>=Resolution::adaptive && mode<=Resolution::reactive);
    for(int y=0;y<h;++y) for(int z=0;z<w;++z) for(int x=0;x<w;++x) {
        int i=int(cells.size());
        blocks.push_back({i,1});
        cells.push_back({{x+.5,y+.5,z+.5},1,{1,0,oxygen,0},i});
    }
    condense();
    if(mode==Resolution::fine) adapt(plan(work),*this);
    else rebuild();
}
int AirField::index(Vec p) const {
    check(p.x>=0 && p.y>=0 && p.z>=0 && p.x<width && p.y<height && p.z<width);
    int k=block(int(p.x),int(p.y),int(p.z));
    if(k<0) return -1;
    auto b=blocks[k];
    return b.start+(b.count==1 ? 0 : (int(2*p.x)&1)+2*(int(2*p.y)&1)+4*(int(2*p.z)&1));
}
FieldReading AirField::read(const Leaf &c) const {
    auto g=c.gas;
    auto s=c.tracer<0?Tracer{0,1}:smoke[c.tracer];
    return {ambient+g.joules/(capacity*g.air),g.oxygen/g.air,s.amount/s.volume,g.air/volume(c.size)};
}
FieldReading AirField::at(Vec p) const {
    int i=index(p);
    return i<0?FieldReading{ambient,oxygen,0,1}:read(cells[i]);
}
void AirField::layout(std::span<const std::optional<Box>> shapes) {
    check(shapes.size()<=96 && shapes.size()>=sheets.size());
    if(sparse()) {
        for(auto &b:shapes) if(b) placement(*b,width,height);
        auto keys=schedule(shapes);
        if(!keys.empty()) {
            auto staged=*this;
            staged.activate(keys);
            staged.patch(shapes);
            *this=std::move(staged);
            return;
        }
    }
    patch(shapes);
}
void AirField::patch(std::span<const std::optional<Box>> shapes) {
    auto next=sheets;
    using Key=std::pair<int,int>; // negative-side leaf and normal axis
    std::map<Key,int> dirty;
    auto cover=[&](Rigid pose,int owner) {
        int d=pose.z.x?0:pose.z.y?1:2;
        for(double x:{.25,.75}) for(double y:{.25,.75}) {
            int i=index(pose.point({x,y,-.25}));
            dirty[{i,d}]=owner;
        }
    };
    // Remove all old faces before adding replacements so swaps are legal.
    for(size_t i=0;i<sheets.size();++i)
        if(sheets[i].shape && shapes[i]!=sheets[i].shape)
            cover(sheets[i].owner.solid().body.pose(),-1);
    for(size_t i=0;i<shapes.size();++i) {
        if(i>=next.size()) next.push_back({make(i),{},{}});
        auto &sheet=next[i];
        if(shapes[i]==sheet.shape) continue;
        sheet.contacts.clear();
        if(shapes[i]) {
            for(size_t j=0;j<shapes.size();++j) if(i!=j) check(shapes[i]!=shapes[j]);
            auto pose=placement(*shapes[i],width,height);
            sheet.owner.place(100+i,pose);
            cover(pose,int(i));
        }
        sheet.shape=shapes[i];
    }
    // Keep canonical order for transport and restart. Only regenerate the
    // positive faces of affected leaves. The packed array still costs a copy.
    std::vector<Flux> patched;
    if(!dirty.empty()) {
        patched.reserve(links.size()+4*dirty.size());
        auto cursor=links.begin();
        for(auto [key,owner]:dirty) {
            auto first=std::lower_bound(cursor,links.end(),key,[](const Flux &f,Key k) {
                return Key{f.a,f.axis}<k || (Key{f.a,f.axis}==k && f.area<0);
            });
            patched.insert(patched.end(),cursor,first);
            cursor=first;
            while(cursor!=links.end() && cursor->a==key.first && cursor->axis==key.second) ++cursor;
            emit(key.first,key.second,owner<0?nullptr:&next[owner],patched);
        }
        patched.insert(patched.end(),cursor,links.end());
        links.swap(patched);
    }
    sheets.swap(next);
    editedFaces=dirty.size();
}
void AirField::emit(int i,int d,Sheet *wall,std::vector<Flux> &out) const {
    auto &c=cells[i];
    Vec plane=c.centre+axes[d]*(c.size*.5);
    auto pair=[&](int j,double area) {
        if(!wall) out.push_back({i,j,d,area,.5*(c.size+cells[j].size),0});
        else {
            wall->contacts.push_back({i,false,area});
            wall->contacts.push_back({j,true,area});
        }
    };
    int j=index(plane);
    if(c.size<=cells[j].size) pair(j,c.size*c.size);
    else for(double a:{-.25,.25}) for(double b:{-.25,.25})
        pair(index(plane+axes[(d+1)%3]*a+axes[(d+2)%3]*b),.25);
}
void AirField::rebuild() {
    ++graphBuilds;
    links.clear();
    std::vector<int> walls(3*blocks.size(),-1);
    for(size_t i=0;i<sheets.size();++i) {
        auto &s=sheets[i];
        s.contacts.clear();
        if(!s.shape) continue;
        auto pose=s.owner.solid().body.pose();
        int axis=pose.z.x?0:pose.z.y?1:2;
        auto p=pose.origin-axes[axis];
        int id=block(int(p.x),int(p.y),int(p.z));
        check(id>=0 && walls[3*id+axis]==-1);
        walls[3*id+axis]=int(i);
    }
    // Only resolution changes invalidate subfaces. The integer-block
    // neighbourhood survives splits and merges.
    if(adjacency.empty() && !blocks.empty()) {
        adjacency.resize(blocks.size());
        for(size_t k=0;k<blocks.size();++k) {
            auto p=cells[blocks[k].start].centre;
            for(int d=0;d<3;++d) for(int sign:{-1,1}) {
                auto q=p+axes[d]*sign;
                int n=q[d]<0 || q[d]>=(d==1?height:width)?-1:block(int(q.x),int(q.y),int(q.z));
                if(sign>0) adjacency[k].positive[d]=n;
                else adjacency[k].negative[d]=n;
            }
        }
    }
    size_t faces=cells.size()*3;
    for(size_t k=0;k<blocks.size();++k) for(int d=0;d<3;++d) {
        int n=adjacency[k].positive[d];
        if(blocks[k].count==1 && n>=0 && blocks[n].count==8) faces+=3;
        if(adjacency[k].negative[d]<0) faces+=blocks[k].count==1?1:4;
    }
    links.reserve(faces);
    for(size_t k=0;k<blocks.size();++k) {
        auto b=blocks[k];
        for(int j=0;j<b.count;++j) for(int d=0;d<3;++d) {
            int i=b.start+j,bit=1<<d;
            double side=cells[i].size;
            if(!(j&bit) && adjacency[k].negative[d]<0 && (d!=1 || cells[i].centre.y>side*.5))
                links.push_back({i,-1,d,-side*side,side*.5,0});
            if(b.count==8 && !(j&bit)) {
                links.push_back({i,i+bit,d,.25,.5,0});
                continue;
            }
            int other=adjacency[k].positive[d],wall=walls[3*k+d];
            if(other<0) {
                links.push_back({i,-1,d,side*side,side*.5,0});
            } else if(wall>=0) {
                emit(i,d,&sheets[wall],links);
            } else {
                auto n=blocks[other];
                if(n.count==1) links.push_back({i,n.start,d,side*side,.5*(side+1),0});
                else if(b.count==8) links.push_back({i,n.start+(j^bit),d,.25,.5,0});
                else for(int u:{0,1}) for(int v:{0,1})
                    links.push_back({i,n.start+(u<<((d+1)%3))+(v<<((d+2)%3)),d,.25,.75,0});
            }
        }
    }
}
void AirField::condense() {
    // Each block has one smoke record or one per flow leaf. Unequal
    // concentrations may merge within tolerance. Keep every tracer unit.
    smoke.clear();
    // Empty 1 m blocks share one exact tracer record in each 4 m tile.
    // This is an index into passive state, never a transport connection.
    int stride=(width+3)/4;
    constexpr int maxStride=(maxWidth+3)/4;
    std::array<int,maxStride*maxStride*((maxHeight+3)/4)> empty;
    if(!sparse()) std::fill_n(empty.begin(),stride*stride*((height+3)/4),-1);
    for(auto b:blocks) {
        double sum=0,lo=1e100,hi=0;
        for(int i=b.start;i<b.start+b.count;++i) {
            double q=cells[i].gas.smoke;
            sum+=q; lo=std::min(lo,q); hi=std::max(hi,q);
        }
        bool merge=b.count==1 || (resolution!=Resolution::fine && (hi-lo)*b.count<1e-6);
        int first=int(smoke.size());
        if(hi==0 && sparse()) {
            first=-1; // no tracer key or sentinel volume in the atmosphere
        } else if(hi==0 && resolution==Resolution::adaptive) {
            auto p=cells[b.start].centre;
            auto &slot=empty[(int(p.y)/4*stride+int(p.z)/4)*stride+int(p.x)/4];
            if(slot<0) {
                slot=first;
                smoke.push_back({0,0});
            }
            first=slot;
            smoke[slot].volume+=1;
        } else if(merge) smoke.push_back({lo==hi?lo*b.count:sum,1});
        for(int i=b.start;i<b.start+b.count;++i) {
            auto &c=cells[i];
            c.tracer=merge?first:int(smoke.size());
            if(!merge) smoke.push_back({c.gas.smoke,volume(c.size)});
            c.gas.smoke=0;
        }
    }
}
std::vector<unsigned char> AirField::plan(Work &stats) const {
    std::vector<unsigned char> wanted(blocks.size(),resolution==Resolution::fine);
    auto mark=[&](Vec p) {wanted[block(int(p.x),int(p.y),int(p.z))]=1;};
    std::vector<double> front(blocks.size());
    for(auto &f:fires) if(f.on && f.fuel) {
        auto p=cells[index(f.position)].centre;
        mark(p);
        if(react(f.model,at(f.position).oxygen,true,1).watts)
            front[block(int(p.x),int(p.y),int(p.z))]=4;
    }
    std::vector<int> parent(cells.size());
    for(size_t i=0;i<blocks.size();++i) {
        auto b=blocks[i];
        std::fill_n(parent.begin()+b.start,b.count,int(i));
    }
    for(auto &c:cells) {
        auto a=read(c);
        // Refine at a strong perturbation. Require a substantially quieter
        // state before recovering an aggregate.
        auto &level=front[parent[&c-cells.data()]];
        level=std::max({level,a.smoke/.0006,std::abs(a.degrees-ambient)/1.5,std::abs(a.oxygen-oxygen)/.001});
        double k=c.size==1?1:.18;
        if(std::abs(a.degrees-ambient)>k*1.5 || a.smoke>k*.0006 ||
           std::abs(a.oxygen-oxygen)>k*.001 || std::abs(a.density-1)>k*.035)
            wanted[parent[&c-cells.data()]]=1;
    }
    for(auto &s:sheets) for(auto a:s.contacts) mark(cells[a.cell].centre);
    if(resolution==Resolution::adaptive || sparse()) {
        // Prepare one layer of reachable neighbours. Snapshot seeds so
        // face order cannot propagate refinement across the whole patch.
        // The previous normal speed biases the halo downstream. Keep
        // lateral coverage for mixing even in zero wind.
        auto prepare=[&](int i,int j,double speed) {
            if(!wanted[j] && front[i]*(.4+2*std::max(0.,speed))>1) {
                wanted[j]=1;
                ++stats.prepared;
            }
        };
        for(auto &e:links) if(e.b>=0) {
            int i=parent[e.a],j=parent[e.b];
            if(i==j) continue;
            double speed=e.rate/e.area;
            prepare(i,j,speed);
            prepare(j,i,-speed);
        }
    }
    bool changed=false;
    for(size_t i=0;i<blocks.size();++i) changed|=(blocks[i].count==8)!=bool(wanted[i]);
    if(!changed) return {};
    return wanted;
}
void AirField::adapt(const std::vector<unsigned char> &wanted,const AirField &source) {
    std::vector<Leaf> next;
    next.reserve(blocks.size()+7*std::count(wanted.begin(),wanted.end(),1));
    for(size_t i=0;i<blocks.size();++i) {
        auto b=blocks[i];
        int n=wanted[i]?8:1;
        blocks[i]={int(next.size()),n};
        Gas total{};
        for(int j=b.start;j<b.start+b.count;++j) {
            auto c=source.cells[j];
            c.gas.smoke=source.read(c).smoke*volume(c.size);
            if(b.count==n) next.push_back(c);
            total=total+c.gas;
        }
        if(b.count==n) continue;
        if(n==1) {
            ++merges;
            next.push_back({source.cells[b.start].centre+Vec{.25,.25,.25},1,total});
        } else {
            ++refinements;
            for(int j=0;j<8;++j) {
                Vec dp{j&1?.25:-.25,j&2?.25:-.25,j&4?.25:-.25};
                next.push_back({source.cells[b.start].centre+dp,.5,total*.125});
            }
        }
    }
    cells=std::move(next);
    smoke.reserve(std::min(source.smoke.size(),cells.size()));
    condense();
    rebuild();
}
void AirField::step(bool exhaustive) {
    check(std::abs(wind)<=1 && fires.size()<=maxFires);
    for(auto &f:fires) {
        index(f.position);
        planBurn(f.model,oxygen,f.on,f.fuel,dt);
    }
    if(sparse()) {
        auto keys=schedule();
        if(!keys.empty()) {
            auto trial=*this;
            trial.activate(keys);
            trial.advance(exhaustive,true);
            *this=std::move(trial);
            return;
        }
    }
    advance(exhaustive,false);
}
void AirField::advance(bool exhaustive,bool staged) {
    // A new or moved source can start between maintenance ticks.
    bool coldStart=(resolution==Resolution::adaptive || sparse()) && std::any_of(fires.begin(),fires.end(),[&](auto &f){
        return f.on && f.fuel>0 && cells[index(f.position)].size==1;
    });
    Work stats{};
    stats.prepared=work.prepared;
    if(coldStart || (ticks%10==0 && (resolution==Resolution::adaptive || resolution==Resolution::reactive || sparse()))) {
        stats.prepared=0;
        auto wanted=plan(stats);
        if(!wanted.empty()) {
            if(staged) {
                adapt(wanted,*this);
                transport(exhaustive,stats);
                return;
            }
            // Stage only the state that survives a regrid. Read old cells
            // directly, keeping the published graph intact until success.
            AirField trial(width,height,Resolution::sparse);
            trial.resolution=resolution;
            trial.blocks=blocks;
            trial.adjacency=adjacency;
            trial.sheets=sheets;
            trial.fires=fires;
            trial.pages=pages;
            trial.locations=locations;
            trial.heat=heat;
            trial.wind=wind;
            trial.ticks=ticks;
            trial.generated=generated;
            trial.exported=exported;
            trial.pageChanges=pageChanges;
            trial.graphBuilds=graphBuilds;
            trial.editedFaces=editedFaces;
            trial.peakScratch=peakScratch;
            trial.refinements=refinements;
            trial.merges=merges;
            trial.adapt(wanted,*this);
            trial.transport(exhaustive,stats);
            *this=std::move(trial);
            return;
        }
    }
    transport(exhaustive,stats);
}
void AirField::transport(bool exhaustive,Work stats) {
    solve(exhaustive,stats);
    stats.largeTracers=std::count_if(smoke.begin(),smoke.end(),[](auto r){return r.volume>1;});
    work=stats;
}
void AirField::solve(bool exhaustive,Work &stats) {
    struct State {
        Gas old{};
        double temp{},diagonal{},rhs{};
    };
    std::vector<State> s(cells.size()+1);
    int sky=int(cells.size());
    struct Pressure {double density{},acc{};};
    std::vector<Pressure> pressure(s.size());
    std::vector<Gas> next(s.size());
    pressure[sky].density=1;
    s[sky].temp=ambient;
    s[sky].old={1,0,oxygen,0};
    // A calm stationary cell can change only through contact, the source,
    // or a face. Bound the domain of dependence of this explicit step.
    constexpr int sweeps=8;
    int lo[3]{width,height,width},hi[3]{-1,-1,-1};
    auto wake=[&](Vec p) {
        for(int d=0;d<3;++d) {
            lo[d]=std::min(lo[d],int(p[d]));
            hi[d]=std::max(hi[d],int(p[d]));
        }
    };
    bool all=exhaustive || wind!=0;
    for(auto &f:fires) if(f.on && f.fuel>0) wake(f.position);
    for(auto &sheet:sheets) if(sheet.shape && !cold(sheet))
        for(auto patch:sheet.contacts) wake(cells[patch.cell].centre);
    for(int i=0;i<sky;++i) {
        auto &c=cells[i];
        auto a=read(c);
        auto &u=s[i];
        u.old=next[i]=c.gas;
        u.old.smoke=next[i].smoke=a.smoke*volume(c.size);
        u.temp=a.degrees;
        pressure[i].density=a.density;
        u.diagonal=volume(c.size)/dt;
        u.rhs=u.old.air/dt;
        if(!all && (a.density!=1 || u.old.joules || a.oxygen!=oxygen || a.smoke))
            wake(c.centre);
    }
    if(!all && hi[0]<0) {
        // All inventories are exactly at the reservoir state. Continue
        // checking sources, poses and forcing every step, even in sleep.
        stats.sleeping=cells.size();
        stats.skippedFaces=links.size();
        for(auto &sheet:sheets) stats.idleSheets+=bool(sheet.shape);
        for(auto &link:links) link.rate=0;
        if(sparse()) publishHeat(next);
        ++ticks;
        return;
    }
    // Eight Jacobi sweeps can propagate a pressure disturbance by eight
    // edges. The subsequent conservative flux has one more hop. Each hop
    // crosses at most one integer block boundary. Include faces incident
    // to the fringe to preserve the diagonal of the last affected cell.
    int farthest=0;
    for(int d=0;d<3;++d) farthest+=std::max(lo[d],(d==1?height:width)-1-hi[d]);
    std::vector<unsigned char> awake;
    if(!all && farthest>sweeps+1) {
        awake.resize(s.size());
        for(int i=0;i<sky;++i) {
            int hops=0;
            for(int d=0;d<3;++d) {
                int v=int(cells[i].centre[d]);
                hops+=std::max({lo[d]-v,v-hi[d],0});
            }
            awake[i]=hops<=sweeps+1;
            stats.sleeping+=!awake[i];
        }
    }
    // Linear drag and a soft pressure law. Predict end density with
    // damped Jacobi sweeps, then move actual inventory once per face.
    constexpr double diffusivity=6;
    std::vector<double> rates;
    rates.reserve(links.size());
    struct Edge {int a,b;double k;};
    std::vector<Edge> edges;
    edges.reserve(links.size());
    std::vector<int> active;
    if(stats.sleeping) active.reserve(links.size());
    for(size_t i=0;i<links.size();++i) {
        auto &e=links[i];
        int b=e.b<0?sky:e.b;
        if(stats.sleeping) {
            if(!awake[e.a] && !awake[b]) continue;
            active.push_back(int(i));
        }
        double t=.5*(s[e.a].temp+s[b].temp)-ambient;
        double drive=e.axis==1 ? 1.6*t/(50+std::abs(t)) : e.axis==0?wind:0;
        double q=drive*e.area;
        rates.push_back(q);
        double k=diffusivity*std::abs(e.area)/e.distance;
        edges.push_back({e.a,b,k});
        s[e.a].diagonal+=k; s[b].diagonal+=k;
        if(!sparse() || e.axis!=0) {s[e.a].rhs-=q; s[b].rhs+=q;}
    }
    // Constant background wind has exactly zero divergence in a complete
    // control volume. Subtract it analytically to avoid rounding a uniform
    // exterior into a pressure disturbance. Replace the missing flux at
    // blocked X faces explicitly, including the matching gas inventory.
    if(sparse() && wind!=0) for(auto &sheet:sheets)
        if(sheet.shape && sheet.owner.solid().body.pose().z.x)
            for(auto contact:sheet.contacts) {
                double q=wind*contact.area*(contact.positive?-1:1);
                s[contact.cell].rhs+=q;
                next[contact.cell]=next[contact.cell]+s[sky].old*(q*dt);
            }
    stats.skippedFaces=links.size()-rates.size();
    auto face=[&](size_t i)->Flux & {return links[stats.sleeping?active[i]:i];};
    for(int it=0;it<sweeps;++it) {
        for(auto [a,b,k]:edges) {
            pressure[a].acc+=k*pressure[b].density;
            pressure[b].acc+=k*pressure[a].density;
        }
        for(int i=0;i<sky;++i) {
            auto &u=s[i];
            if(stats.sleeping && !awake[i]) continue;
            auto &p=pressure[i];
            p.density+=.85*((u.rhs+p.acc)/u.diagonal-p.density);
            p.acc=0;
        }
    }
    std::vector<double> outgoing(s.size());
    for(size_t i=0;i<rates.size();++i) {
        auto &e=face(i);
        int b=e.b<0?sky:e.b;
        double k=diffusivity*std::abs(e.area)/e.distance;
        rates[i]+=k*(pressure[e.a].density-pressure[b].density);
        outgoing[rates[i]>0?e.a:b]+=std::abs(rates[i]);
    }
    for(size_t i=0;i<rates.size();++i) {
        auto &e=face(i);
        int b=e.b<0?sky:e.b;
        int donor=rates[i]>0?e.a:b;
        auto gas=s[donor].old;
        if(donor!=sky && outgoing[donor]*dt>.55*gas.air)
            rates[i]*=.55*gas.air/(outgoing[donor]*dt);
        Gas exchange=gas*(rates[i]*dt/gas.air);
        if(sparse() && e.axis==0 && wind!=0)
            exchange=exchange+s[sky].old*(-wind*e.area*dt);
        // Symmetric mixing and extra conduction. Limit simultaneous
        // withdrawals even from a cell surrounded by smaller neighbours.
        auto aGas=s[e.a].old,bGas=s[b].old;
        double mix=std::min(.04*std::abs(e.area)*dt/e.distance,
                            .018*std::min(aGas.air,bGas.air)*std::abs(e.area));
        auto gradient=aGas*(1/aGas.air)+bGas*(-1/bGas.air);
        exchange=exchange+gradient*mix;
        exchange.joules+=gradient.joules*mix*.5;
        next[e.a]=next[e.a]+exchange*(-1);
        next[b]=next[b]+exchange;
    }
    std::vector<std::pair<Sheet *,MaterialAssembly>> staged;
    staged.reserve(sheets.size());
    for(auto &sheet:sheets) if(sheet.shape) {
        if(!exhaustive && cold(sheet) &&
           std::all_of(sheet.contacts.begin(),sheet.contacts.end(),[&](auto patch){
               return s[patch.cell].temp==ambient;
           })) {
            ++stats.idleSheets;
            continue;
        }
        auto &m=staged.emplace_back(&sheet,sheet.owner).second;
        std::vector<Film> films;
        for(auto face:sheet.contacts)
            films.push_back({face.positive?2u:0u,face.area/(1./8+1./(256*timber.conductivity)),s[face.cell].temp});
        auto q=m.exchange(m.highWater(),stencil(),films,dt);
        for(size_t i=0;i<q.size();++i) next[sheet.contacts[i].cell].joules+=q[i];
    }
    Gas supplied=generated;
    auto sources=fires;
    for(auto &f:sources) {
        int cell=index(f.position);
        if(cell<0) {
            // Extinguished or spent sources can live in the implicit exterior.
            check(!f.on || !f.fuel);
            continue;
        }
        auto &u=s[cell];
        auto fire=planBurn(f.model,u.old.oxygen/u.old.air,f.on,f.fuel,dt,.95*next[cell].oxygen/dt);
        f.fuel=fire.remainingJ;
        Gas products{0,dt*fire.rate.watts,-dt*fire.rate.oxygenRate,dt*fire.rate.smokeRate};
        next[cell]=next[cell]+products;
        supplied=supplied+products;
    }
    for(int i=0;i<sky;++i) check(physical(next[i]));
    // Allocate before publishing any changes. A nonempty block can require
    // every child, while empty blocks need at most one record per tile.
    if(smoke.capacity()<cells.size()) {
        size_t bound=cells.size();
        if(resolution==Resolution::adaptive) {
            size_t stride=(width+3)/4;
            bound=stride*stride*((height+3)/4);
            for(auto block:blocks) for(int j=0;j<block.count;++j) {
                if(next[block.start+j].smoke>0) {
                    bound+=block.count;
                    break;
                }
            }
        }
        smoke.reserve(std::min(bound,cells.size()));
    }
    peakScratch=std::max(peakScratch,s.size()*(sizeof(State)+sizeof(Gas)+sizeof(Pressure)+sizeof(double))+
        rates.capacity()*sizeof(double)+active.capacity()*sizeof(int)+edges.capacity()*sizeof(Edge)+awake.capacity());
    if(sparse()) publishHeat(next);
    for(auto &[sheet,owner]:staged) sheet->owner=std::move(owner);
    for(int i=0;i<sky;++i) cells[i].gas=next[i];
    if(stats.sleeping) for(auto &e:links) e.rate=0;
    for(size_t i=0;i<rates.size();++i) face(i).rate=rates[i];
    condense();
    fires=std::move(sources);
    generated=supplied;
    exported=exported+next[sky];
    ++ticks;
}
Gas AirField::inventory() const {
    Gas sum{};
    // Sum anomalies first so auditing a small plume does not accumulate
    // roundoff from thousands of identical ambient oxygen contributions.
    for(auto &c:cells) {
        auto g=c.gas;
        if(sparse()) {
            double v=volume(c.size);
            g.air-=v;
            g.oxygen-=v*oxygen;
        }
        sum=sum+g;
    }
    for(auto &s:smoke) sum.smoke+=s.amount;
    for(auto &s:sheets) sum.joules+=s.owner.budget().stored;
    if(sparse()) {
        double background=double(width)*height*width;
        sum.air+=background;
        sum.oxygen+=background*oxygen;
    }
    return sum;
}
Gas AirField::residual() const {
    double v=double(width)*height*width;
    auto accounted=inventory()+exported+generated*(-1);
    return accounted+Gas{-v,0,-v*oxygen,0};
}
double AirField::flow(int axis,Box aperture) const {
    check(axis>=0 && axis<3);
    double q=0;
    // Unrepresented interior faces carry the analytical background wind.
    // Count aligned coarse samples once if either adjacent page is absent.
    if(sparse() && wind && axis==0) {
        auto bound=[](double p,int low,int high){return int(std::ceil(std::clamp(p,double(low),double(high))));};
        for(int x=bound(aperture.lo.x,1,width);x<bound(aperture.hi.x,1,width);++x)
          for(int z=bound(aperture.lo.z-.5,0,width);z<bound(aperture.hi.z-.5,0,width);++z)
            for(int y=bound(aperture.lo.y-.5,0,height);y<bound(aperture.hi.y-.5,0,height);++y)
                if(block(x-1,y,z)<0 || block(x,y,z)<0) q+=wind;
    }
    for(auto &e:links) if(e.axis==axis && e.b>=0) {
        auto &a=cells[e.a],&b=cells[e.b];
        auto p=a.size<=b.size?a.centre+axes[axis]*(a.size*.5):b.centre-axes[axis]*(b.size*.5);
        if(aperture.contains(p)) q+=e.rate;
    }
    return q;
}
size_t AirField::bytes() const {
    size_t n=sizeof(*this)+cells.capacity()*sizeof(Leaf)+blocks.capacity()*sizeof(Block)+
        links.capacity()*sizeof(Flux)+smoke.capacity()*sizeof(Tracer)+sheets.capacity()*sizeof(Sheet)
        +fires.capacity()*sizeof(Burner);
    n+=pages.capacity()*sizeof(Page)+adjacency.capacity()*sizeof(Neighbours)+heat.bytes()+
       locations.size()*sizeof(std::pair<int,int>)+locations.bucket_count()*sizeof(void*);
    for(auto &s:sheets) n+=s.contacts.capacity()*sizeof(Contact)+s.owner.solid().body.storageBytes();
    return n;
}
save::Bytes AirField::save() const {
    check(!sparse());
    records::Writer w;
    auto gas=[&](Gas g){for(double v:{g.air,g.joules,g.oxygen,g.smoke}) w.real(v);};
    w.put(width);w.put(height);w.put(unsigned(resolution));w.wide(ticks);w.real(wind);
    gas(exported); gas(generated);
    check(fires.size()<=maxFires);
    w.put(unsigned(fires.size()));
    for(auto &f:fires) {
        w.vec(f.position);
        auto m=f.model;
        for(double v:{m.cutoff,m.full,m.watts,m.smokeRate,m.oxygenRate,f.fuel}) w.real(v);
        w.put(f.on);
    }
    w.put(unsigned(sheets.size()));
    for(auto &s:sheets) {
        w.put(bool(s.shape));
        if(s.shape) w.box(*s.shape);
        auto data=MaterialCheckpoint{s.owner,0,{}}.encode();
        w.put(unsigned(data.size()));
        w.data.insert(w.data.end(),data.begin(),data.end());
    }
    for(auto b:blocks) {
        w.put(b.count);
        for(int i=b.start;i<b.start+b.count;++i) {
            auto g=cells[i].gas;
            g.smoke=read(cells[i]).smoke*volume(cells[i].size);
            gas(g);
        }
    }
    for(auto &e:links) w.real(e.rate);
    check(w.data.size()+8<=save::maxBytes);
    records::Writer file;
    file.put(0x01524941);
    file.put(records::checksum(w.data));
    file.data.insert(file.data.end(),w.data.begin(),w.data.end());
    return file.data;
}
AirField AirField::load(records::View data) {
    records::Reader r{data};
    check(data.size()<=save::maxBytes && r.get()==0x01524941);
    auto hash=r.get();
    check(hash==records::checksum(r.rest));
    auto gas=[&] {return Gas{r.real(),r.real(),r.real(),r.real()};};
    int w=int(r.get()),h=int(r.get());
    auto mode=Resolution(r.get());
    check(mode!=Resolution::sparse);
    AirField a(w,h,mode);
    a.ticks=r.wide();a.wind=r.real();check(std::abs(a.wind)<=1);
    a.exported=gas(); a.generated=gas();
    unsigned count=r.get();
    check(count<=maxFires);
    for(unsigned i=0;i<count;++i) {
        Burner f{r.vec(),{r.real(),r.real(),r.real(),r.real(),r.real()},r.real(),bool(r.get())};
        a.index(f.position);
        planBurn(f.model,oxygen,f.on,f.fuel,dt);
        a.fires.push_back(f);
    }
    count=r.get();
    check(count<=96);
    for(unsigned i=0;i<count;++i) {
        std::optional<Box> box;
        if(r.get()) box=r.box();
        auto m=MaterialCheckpoint::decode(r.take(r.get())).material;
        auto defs=m.definitions();
        check(m.highWater()==100+i && m.pieces().empty() && defs.size()==1 &&
            defs[0].support==slab && defs[0].conductivity==timber.conductivity &&
            defs[0].initial==ambient && defs[0].density==timber.density &&
            defs[0].specificHeat==timber.specificHeat && defs[0].phase==timber.phase &&
            m.solid().body.referenceC()==ambient && stencil().matches(m.solid().body));
        if(box) {
            auto p=placement(*box,w,h),q=m.solid().body.pose();
            check(p.origin==q.origin && p.x==q.x && p.y==q.y && p.z==q.z);
        }
        a.sheets.push_back({std::move(m),box,{}});
    }
    a.cells.clear();
    int i=0;
    for(int y=0;y<h;++y) for(int z=0;z<w;++z) for(int x=0;x<w;++x) {
        int n=int(r.get());
        check((n==1 && mode!=Resolution::fine)||(n==8 && mode!=Resolution::coarse));
        a.blocks[i++]={int(a.cells.size()),n};
        for(int j=0;j<n;++j) {
            Vec p{x+.5,y+.5,z+.5};
            if(n==8) p=p+Vec{j&1?.25:-.25,j&2?.25:-.25,j&4?.25:-.25};
            auto g=gas();check(physical(g));
            a.cells.push_back({p,n==8?.5:1.,g});
        }
    }
    a.condense();
    a.rebuild();
    for(auto &e:a.links) e.rate=r.real();
    auto b=a.residual();
    check(r.rest.empty() && std::abs(b.air)<1e-6 && std::abs(b.oxygen)<1e-6 &&
        std::abs(b.smoke)<1e-6 && std::abs(b.joules)<.01);
    return a;
}
} // namespace spatial
