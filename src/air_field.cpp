#include "air_field.hpp"
#include <chrono>

namespace spatial {
namespace {
using Clock=std::chrono::steady_clock;
constexpr double diffusivity=6;
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}
void check(bool ok) { if(!ok) throw std::invalid_argument("Invalid air field"); }
constexpr Vec axes[]={{1,0,0},{0,1,0},{0,0,1}};
constexpr Box slab{{0,0,-1./32},{1,1,1./32}};
AirField::Sheet makeSheet(std::span<const AirField::Sheet> stock,AirField::SheetMaterial material) {
    auto [density,cp,k]=material;
    check(density>0 && cp>0 && k>0 && std::isfinite(density*cp+k));
    MaterialAssembly m(SolidGeometry::boxes,100+stock.size(),{}, {{slab,density,cp,k,AirField::ambient}},AirField::ambient);
    m.layers(2,1./128);
    // Only the layer geometry and conductivity enter this immutable stencil.
    std::shared_ptr<const ThermalStencil> stencil;
    for(auto &s:stock) if(s.material().conductivity==k) {stencil=s.stencil;break;}
    if(!stencil) stencil=std::make_shared<ThermalStencil>(m.solid().body);
    return {std::move(m),{},{},std::move(stencil)};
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
Vec shift(Vec normal,int travel) {
    return axes[normal.y?2:1]*(double(travel)/AirField::Sheet::steps);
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
Gas Gas::join(const std::array<Gas,8> &parts) {
    // A uniform eight-way split must round-trip exactly. Sequentially
    // adding eight identical oxygen amounts can create a spurious anomaly
    // that prevents a formerly ambient page from retiring.
    if(std::all_of(parts.begin()+1,parts.end(),[&](Gas g){return g==parts[0];}))
        return parts[0]*8;
    Gas sum{};
    for(auto g:parts) sum=sum+g;
    return sum;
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
void AirField::issueSheets(std::span<const SheetMaterial> materials) {
    check(!ticks && sheets.empty() && materials.size()<=96);
    std::vector<Sheet> next;
    next.reserve(materials.size());
    for(auto m:materials) next.push_back(makeSheet(next,m));
    sheets.swap(next);
}
std::optional<Box> AirField::Sheet::exposed() const {
    if(!shape || !travel) return shape;
    auto delta=shift(owner.solid().body.pose().z,travel);
    Box b=intersection(*shape,{shape->lo+delta,shape->hi+delta});
    if(!volume(b)) return {};
    return b;
}
double AirField::Sheet::opening() const {
    auto b=exposed();
    return b?1-16*volume(*b):1;
}
void AirField::layout(std::span<const std::optional<Box>> shapes,std::span<const int> travel) {
    check(shapes.size()<=96 && shapes.size()>=sheets.size());
    check(travel.empty() || (!sparse() && travel.size()==shapes.size()));
    for(size_t i=0;i<travel.size();++i)
        check(travel[i]>=-Sheet::steps && travel[i]<=Sheet::steps && (shapes[i] || !travel[i]));
    if(sparse()) {
        for(auto &b:shapes) if(b) placement(*b,width,height);
        auto keys=schedule(shapes);
        if(!keys.empty()) {
            auto staged=stage();
            staged.activate(keys,*this,true);
            staged.patch(shapes);
            *this=std::move(staged);
            return;
        }
    }
    patch(shapes,travel);
}
void AirField::patch(std::span<const std::optional<Box>> shapes,std::span<const int> travel) {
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
            cover(placement(*sheets[i].shape,width,height),-1);
    for(size_t i=0;i<shapes.size();++i) {
        if(i>=next.size()) next.push_back(makeSheet(next,timber));
        auto &sheet=next[i];
        int offset=travel.empty()?(shapes[i]==sheet.shape?sheet.travel:0):travel[i];
        if(shapes[i]==sheet.shape && offset==sheet.travel) continue;
        sheet.travel=offset;
        sheet.contacts.clear();
        if(shapes[i]) {
            for(size_t j=0;j<shapes.size();++j) if(i!=j) check(shapes[i]!=shapes[j]);
            auto pose=placement(*shapes[i],width,height);
            cover(pose,int(i));
            pose.origin=pose.origin+shift(pose.z,offset);
            sheet.owner.place(100+i,pose);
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
        rows.clear(); terms.clear();
    }
    sheets.swap(next);
    editedFaces=dirty.size();
}
void AirField::emit(int i,int d,Sheet *wall,std::vector<Flux> &out) const {
    auto &c=cells[i];
    Vec plane=c.centre+axes[d]*(c.size*.5);
    auto pair=[&](int j,double area) {
        if(wall) {
            double covered=area;
            if(wall->travel) {
                auto b=wall->exposed();
                int u=d==1?2:1;
                auto &tile=c.size<=cells[j].size?c:cells[j];
                double centre=tile.centre[u],half=tile.size*.5;
                covered=b?tile.size*std::max(0.,std::min(centre+half,b->hi[u])-std::max(centre-half,b->lo[u])):0;
            }
            if(covered>0) {
                wall->contacts.push_back({i,false,covered});
                wall->contacts.push_back({j,true,covered});
                area-=covered;
            }
        }
        if(area>0) out.push_back({i,j,d,area,.5*(c.size+cells[j].size),0});
    };
    int j=index(plane);
    if(c.size<=cells[j].size) pair(j,c.size*c.size);
    else for(double a:{-.25,.25}) for(double b:{-.25,.25})
        pair(index(plane+axes[(d+1)%3]*a+axes[(d+2)%3]*b),.25);
}
AirField::Neighbours AirField::neighbours(int k) const {
    Neighbours result{};
    auto &cell=cells[blocks[k].start];
    for(int d=0;d<3;++d) for(int sign:{-1,1}) {
        auto q=cell.centre+axes[d]*(sign*(cell.size==2?1.25:1.));
        int n=q[d]<0 || q[d]>=(d==1?height:width)?-1:block(int(q.x),int(q.y),int(q.z));
        if(sign>0) result.positive[d]=n;
        else result.negative[d]=n;
    }
    return result;
}
void AirField::rebuild() {
    ++graphBuilds;
    rows.clear(); terms.clear();
    links.clear();
    std::vector<int> walls(3*blocks.size(),-1);
    for(size_t i=0;i<sheets.size();++i) {
        auto &s=sheets[i];
        s.contacts.clear();
        if(!s.shape) continue;
        auto pose=placement(*s.shape,width,height);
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
        for(int k=0;k<int(blocks.size());++k) adjacency[k]=neighbours(k);
    }
    size_t faces=cells.size()*3;
    for(size_t k=0;k<blocks.size();++k) for(int d=0;d<3;++d) {
        int n=adjacency[k].positive[d];
        if(blocks[k].count==1 && n>=0 && blocks[n].count==8) faces+=3;
        if(adjacency[k].negative[d]<0) faces+=blocks[k].count==1?1:4;
    }
    links.reserve(faces);
    if(sparse()) for(auto &p:pages) {
        p.faceBegin=int(links.size());
        emitRange(p.first,p.first+p.count,walls);
        p.faceEnd=int(links.size());
        p.topology=graphBuilds;
    }
    else emitRange(0,int(blocks.size()),walls);
    maintenance.rebuiltPages+=pages.size();
    maintenance.rebuiltFaces+=links.size();
}
void AirField::emitRange(int first,int end,std::span<const int> walls) {
    auto start=maintenance.profile?Clock::now():Clock::time_point{};
    for(int k=first;k<end;++k) {
        auto around=adjacency.empty()?neighbours(k):adjacency[k];
        auto b=blocks[k];
        for(int j=0;j<b.count;++j) for(int d=0;d<3;++d) {
            int i=b.start+j,bit=1<<d;
            double side=cells[i].size;
            if(!(j&bit) && around.negative[d]<0 && (d!=1 || cells[i].centre.y>side*.5))
                links.push_back({i,-1,d,-side*side,side*.5,0});
            if(b.count==8 && !(j&bit)) {
                links.push_back({i,i+bit,d,.25,.5,0});
                continue;
            }
            int other=around.positive[d],wall=walls.empty()?-1:walls[3*k+d];
            if(other<0) {
                links.push_back({i,-1,d,side*side,side*.5,0});
            } else if(wall>=0) {
                emit(i,d,&sheets[wall],links);
            } else {
                auto n=blocks[other];
                double target=cells[n.start].size;
                if(side==2 && target!=2) {
                    // A two-metre face can see four independently refined
                    // metre blocks. Resolve each quadrant before transfer.
                    auto plane=cells[i].centre+axes[d];
                    Vec u=axes[(d+1)%3],v=axes[(d+2)%3];
                    for(double a:{-.5,.5}) for(double b:{-.5,.5}) {
                        auto q=plane+u*a+v*b;
                        int j=index(q);
                        check(j>=0);
                        if(cells[j].size==1) links.push_back({i,j,d,1,1.5,0});
                        else for(double m:{-.25,.25}) for(double l:{-.25,.25})
                            links.push_back({i,index(q+u*m+v*l),d,.25,1.25,0});
                    }
                }
                else if(n.count==1) links.push_back({i,n.start,d,side*side,.5*(side+target),0});
                else if(b.count==8) links.push_back({i,n.start+(j^bit),d,.25,.5,0});
                else for(int u:{0,1}) for(int v:{0,1})
                    links.push_back({i,n.start+(u<<((d+1)%3))+(v<<((d+2)%3)),d,.25,.75,0});
            }
        }
    }
    if(maintenance.profile) maintenance.faceMs+=elapsed(start);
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
        } else if(merge) smoke.push_back({lo==hi?lo*b.count:sum,b.count==1?volume(cells[b.start].size):1});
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
    if(multiscale()) for(auto &p:pages) if(p.coarse)
        std::fill_n(wanted.begin()+p.first,p.count,0);
    bool changed=false;
    for(size_t i=0;i<blocks.size();++i) changed|=(blocks[i].count==8)!=bool(wanted[i]);
    if(!changed) return {};
    return wanted;
}
void AirField::adapt(const std::vector<unsigned char> &wanted,const AirField &source) {
    std::vector<Leaf> next;
    for(auto &page:pages) for(int i=page.first;i<page.first+page.count;++i)
        page.regridded|=bool(wanted[i])!=(blocks[i].count==8);
    next.reserve(blocks.size()+7*std::count(wanted.begin(),wanted.end(),1));
    for(size_t i=0;i<blocks.size();++i) {
        auto b=blocks[i];
        int n=wanted[i]?8:1;
        blocks[i]={int(next.size()),n};
        auto leaf=[&](int j) {
            auto c=source.cells[j];
            c.gas.smoke=source.read(c).smoke*volume(c.size);
            return c;
        };
        if(b.count==n) {
            for(int j=b.start;j<b.start+b.count;++j) next.push_back(leaf(j));
        } else if(n==1) {
            ++merges;
            std::array<Gas,8> parts;
            for(int j=0;j<8;++j) parts[j]=leaf(b.start+j).gas;
            next.push_back({source.cells[b.start].centre+Vec{.25,.25,.25},1,Gas::join(parts)});
        } else {
            ++refinements;
            Gas total=leaf(b.start).gas;
            for(int j=0;j<8;++j) {
                Vec dp{j&1?.25:-.25,j&2?.25:-.25,j&4?.25:-.25};
                next.push_back({source.cells[b.start].centre+dp,.5,total*.125});
            }
        }
    }
    cells=std::move(next);
    smoke.reserve(std::min(source.smoke.size(),cells.size()));
    condense();
    if(multiscale() && incremental && sheets.empty()) reconnect(source,false);
    else {
        rebuild();
        if(!source.rows.empty()) buildRows();
    }
}
void AirField::step(bool exhaustive,Timings *cost,BoundaryHeat *heatOut) {
    auto timer=cost?Clock::now():Clock::time_point{};
    check(std::abs(wind)<=1 && fires.size()<=maxFires);
    for(auto &f:fires) {
        index(f.position);
        planBurn(f.model,oxygen,f.on,f.fuel,dt);
    }
    if(sparse()) {
        auto keys=schedule();
        if(cost) {cost->schedule+=elapsed(timer);timer=Clock::now();}
        if(!keys.empty()) {
            auto trial=stage();
            trial.activate(keys,*this,false);
            if(cost) cost->residency+=elapsed(timer);
            trial.advance(exhaustive,cost,heatOut);
            *this=std::move(trial);
            return;
        }
    }
    advance(exhaustive,cost,heatOut);
}
AirField AirField::stage() const {
    AirField trial(width,height,Resolution::sparse);
    trial.resolution=resolution;
    trial.sheets=sheets;
    trial.fires=fires;
    trial.heat=heat;
    trial.wind=wind;
    trial.ticks=ticks;
    trial.generated=generated;
    trial.exported=exported;
    trial.pageChanges=pageChanges;
    trial.coarsened=coarsened;
    trial.expanded=expanded;
    trial.graphBuilds=graphBuilds;
    trial.editedFaces=editedFaces;
    trial.peakScratch=peakScratch;
    trial.refinements=refinements;
    trial.merges=merges;
    trial.incremental=incremental;
    trial.maintenance=maintenance;
    return trial;
}
void AirField::advance(bool exhaustive,Timings *cost,BoundaryHeat *heatOut) {
    auto timer=cost?Clock::now():Clock::time_point{};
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
            auto trial=stage();
            trial.blocks=blocks;
            trial.pages=pages;
            trial.locations=locations;
            if(!multiscale() || !incremental || !sheets.empty()) trial.adjacency=adjacency;
            trial.adapt(wanted,*this);
            if(cost) cost->refine+=elapsed(timer);
            trial.transport(exhaustive,stats,cost,heatOut);
            *this=std::move(trial);
            return;
        }
    }
    if(cost) cost->refine+=elapsed(timer);
    transport(exhaustive,stats,cost,heatOut);
}
void AirField::transport(bool exhaustive,Work stats,Timings *cost,BoundaryHeat *heatOut) {
    BoundaryHeat totals=heatOut?heatOut->fresh():BoundaryHeat{};
    solve(exhaustive,stats,cost,heatOut?&totals:nullptr);
    if(heatOut) *heatOut=totals;
    stats.largeTracers=std::count_if(smoke.begin(),smoke.end(),[](auto r){return r.volume>1;});
    work=stats;
}
void AirField::buildRows(const AirField *previous,std::span<const int> remap,
                         std::span<const int> retained,std::span<const int> owners) {
    std::vector<Row> next(cells.size());
    int sky=int(next.size());
    auto visit=[&](auto use) {
        auto start=maintenance.profile?Clock::now():Clock::time_point{};
        auto apply=[&](const Flux &e) {
            double k=diffusivity*std::abs(e.area)/e.distance;
            if(!previous || retained[e.a]<0) use(next[e.a],e.b<0?sky:e.b,k);
            if(e.b>=0 && (!previous || retained[e.b]<0)) use(next[e.b],e.a,k);
        };
        if(!previous) for(auto &e:links) apply(e);
        else for(int owner:owners)
            for(int f=pages[owner].faceBegin;f<pages[owner].faceEnd;++f) apply(links[f]);
        if(maintenance.profile) maintenance.contributionMs+=elapsed(start);
    };
    visit([](Row &r,int j,double k) {
        if(!r.count) r.k=k;
        if(r.count<6) r.neighbours[r.count]=j;
        if(r.k!=k) r.k=0;
        ++r.count;
    });
    int n=0;
    size_t kept=0;
    for(int i=0;i<sky;++i) {
        auto &r=next[i];
        if(previous && retained[i]>=0) {
            ++kept;
            r=previous->rows[retained[i]];
            if(r.k) for(int &j:r.neighbours) j=remap[j];
            else {
                r.offset=n;
                n+=r.count;
            }
        } else if(!r.k || r.count!=6) {
            r.k=0;
            r.offset=n;
            n+=r.count;
            r.count=0;
        }
    }
    std::vector<Term> extra(n);
    if(previous) for(int i=0;i<sky;++i) if(retained[i]>=0 && !next[i].k) {
        auto &r=previous->rows[retained[i]];
        for(int t=0;t<r.count;++t) {
            auto term=previous->terms[r.offset+t];
            extra[next[i].offset+t]={remap[term.neighbour],term.k};
        }
    }
    visit([&](Row &r,int j,double k) {
        if(!r.k) extra[r.offset+r.count++]={j,k};
    });
    rows.swap(next);
    terms.swap(extra);
    maintenance.builtRows+=rows.size()-kept;
    maintenance.keptRows+=kept;
}
void AirField::solve(bool exhaustive,Work &stats,Timings *cost,BoundaryHeat *heatOut) {
    auto timer=cost?Clock::now():Clock::time_point{};
    struct State {
        Gas old{};
        double temp{},diagonal{},rhs{};
    };
    std::vector<State> s(cells.size()+1);
    int sky=int(cells.size());
    std::vector<double> density(s.size()),acc(s.size());
    std::vector<Gas> next(s.size());
    density[sky]=1;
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
    bool all=exhaustive || wind!=0 || (multiscale() && coarseCells());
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
        density[i]=a.density;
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
    std::vector<double> rates;
    rates.reserve(links.size());
    struct Edge {int a,b;double k;};
    std::vector<Edge> edges;
    bool gather=multiscale() && !stats.sleeping && !exhaustive;
    if(!gather) edges.reserve(links.size());
    else if(rows.empty()) buildRows();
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
        if(!gather) edges.push_back({e.a,b,k});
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
    if(gather) {
        // Double buffering keeps all reads at the previous Jacobi iterate.
        acc[sky]=1;
        for(int it=0;it<sweeps;++it) {
            for(int i=0;i<sky;++i) {
                auto &r=rows[i];
                double sum=0;
                if(r.k) for(int j:r.neighbours) sum+=r.k*density[j];
                else for(int j=r.offset;j<r.offset+r.count;++j) sum+=terms[j].k*density[terms[j].neighbour];
                acc[i]=density[i]+.85*((s[i].rhs+sum)/s[i].diagonal-density[i]);
            }
            density.swap(acc);
        }
    } else for(int it=0;it<sweeps;++it) {
        for(auto [a,b,k]:edges) {
            acc[a]+=k*density[b];
            acc[b]+=k*density[a];
        }
        for(int i=0;i<sky;++i) {
            auto &u=s[i];
            if(stats.sleeping && !awake[i]) continue;
            density[i]+=.85*((u.rhs+acc[i])/u.diagonal-density[i]);
            acc[i]=0;
        }
    }
    if(cost) {cost->pressure+=elapsed(timer);timer=Clock::now();}
    std::vector<double> outgoing(s.size());
    for(size_t i=0;i<rates.size();++i) {
        auto &e=face(i);
        int b=e.b<0?sky:e.b;
        double k=diffusivity*std::abs(e.area)/e.distance;
        rates[i]+=k*(density[e.a]-density[b]);
        outgoing[rates[i]>0?e.a:b]+=std::abs(rates[i]);
    }
    for(size_t i=0;i<rates.size();++i) {
        auto &e=face(i);
        int b=e.b<0?sky:e.b;
        int donor=rates[i]>0?e.a:b;
        auto gas=s[donor].old;
        double limit=1;
        if(donor!=sky && outgoing[donor]*dt>.55*gas.air) {
            limit=.55*gas.air/(outgoing[donor]*dt);
            rates[i]*=limit;
        }
        Gas exchange=gas*(rates[i]*dt/gas.air);
        if(sparse() && e.axis==0 && wind!=0)
            exchange=exchange+s[sky].old*(-wind*e.area*dt);
        // Symmetric mixing and extra conduction. Limit simultaneous
        // withdrawals even from a cell surrounded by smaller neighbours.
        auto aGas=s[e.a].old,bGas=s[b].old;
        double mix=std::min(.04*std::abs(e.area)*dt/e.distance,
                            .018*std::min(aGas.air,bGas.air)*std::abs(e.area));
        auto gradient=aGas*(1/aGas.air)+bGas*(-1/bGas.air);
        if(heatOut && b==sky) {
            auto &faceHeat=e.axis==1 && e.area>0?heatOut->top:heatOut->other;
            double pressure=diffusivity*std::abs(e.area)/e.distance*(density[e.a]-density[b]);
            faceHeat.add(exchange.joules,gas.joules*(pressure*limit*dt/gas.air),gradient.joules*mix*1.5);
        } else if(heatOut && heatOut->watching()) {
            auto &left=cells[e.a],&right=cells[b];
            Vec n{double(e.axis==0),double(e.axis==1),double(e.axis==2)};
            Vec p=left.size<=right.size?left.centre+n*(left.size*.5):right.centre-n*(right.size*.5);
            heatOut->observe(e.axis,p,rates[i]*dt,exchange.joules,gradient.joules*mix*1.5);
        }
        exchange=exchange+gradient*mix;
        exchange.joules+=gradient.joules*mix*.5;
        next[e.a]=next[e.a]+exchange*(-1);
        next[b]=next[b]+exchange;
    }
    std::vector<std::pair<Sheet *,MaterialAssembly>> staged;
    staged.reserve(sheets.size());
    for(auto &sheet:sheets) if(!sheet.contacts.empty()) {
        if(!exhaustive && cold(sheet) &&
           std::all_of(sheet.contacts.begin(),sheet.contacts.end(),[&](auto patch){
               return s[patch.cell].temp==ambient;
           })) {
            ++stats.idleSheets;
            continue;
        }
        auto &m=staged.emplace_back(&sheet,sheet.owner).second;
        std::vector<Film> films;
        double resistance=1./8+1./(256*sheet.material().conductivity);
        for(auto face:sheet.contacts)
            films.push_back({face.positive?2u:0u,face.area/resistance,s[face.cell].temp});
        auto q=m.exchange(m.highWater(),*sheet.stencil,films,dt);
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
    peakScratch=std::max(peakScratch,s.size()*(sizeof(State)+sizeof(Gas)+3*sizeof(double))+
        rates.capacity()*sizeof(double)+active.capacity()*sizeof(int)+edges.capacity()*sizeof(Edge)+awake.capacity());
    if(cost) {cost->exchange+=elapsed(timer);timer=Clock::now();}
    if(sparse()) publishHeat(next);
    if(cost) cost->summary+=elapsed(timer);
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
    n+=rows.capacity()*sizeof(Row)+terms.capacity()*sizeof(Term);
    n+=pages.capacity()*sizeof(Page)+adjacency.capacity()*sizeof(Neighbours)+heat.bytes()+
       locations.size()*sizeof(std::pair<int,int>)+locations.bucket_count()*sizeof(void*);
    for(auto &s:sheets) n+=s.contacts.capacity()*sizeof(Contact)+s.owner.solid().body.storageBytes();
    return n;
}
void AirField::checkpointHeader(records::Writer &w) const {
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
        w.put(!s.shape?0u:!s.travel?1u:unsigned(2+Sheet::steps+s.travel));
        if(s.shape) w.box(*s.shape);
        auto data=MaterialCheckpoint{s.owner,0,{}}.encode();
        w.put(unsigned(data.size()));
        w.data.insert(w.data.end(),data.begin(),data.end());
    }
}
save::Bytes AirField::save() const {
    records::Writer w;
    checkpointHeader(w);
    if(sparse()) {
        w.put(unsigned(pages.size()));
        for(auto &p:pages) w.put(unsigned(p.key)*2+p.coarse);
    }
    for(auto b:blocks) {
        w.put(b.count);
        for(int i=b.start;i<b.start+b.count;++i) {
            auto g=cells[i].gas;
            g.smoke=read(cells[i]).smoke*volume(cells[i].size);
            for(double v:{g.air,g.joules,g.oxygen,g.smoke}) w.real(v);
        }
    }
    for(auto &e:links) w.real(e.rate);
    return checkpointFile(w);
}
save::Bytes AirField::checkpointFile(const records::Writer &w) const {
    check(w.data.size()+8<=(sparse()?sparseLimit:save::maxBytes));
    records::Writer file;
    bool moving=std::any_of(sheets.begin(),sheets.end(),[](auto &s){return s.travel!=0;});
    file.put(sparse()?0x02524941:moving?0x03524941:0x01524941);
    file.put(records::checksum(w.data));
    file.data.insert(file.data.end(),w.data.begin(),w.data.end());
    return file.data;
}
AirField AirField::load(records::View data,std::span<const SheetMaterial> allowed) {
    records::Reader r{data};
    auto tag=r.get();
    bool paged=tag==0x02524941;
    check(paged?data.size()<=sparseLimit:(tag==0x01524941 || tag==0x03524941) && data.size()<=save::maxBytes);
    auto hash=r.get();
    check(hash==records::checksum(r.rest));
    auto gas=[&] {return Gas{r.real(),r.real(),r.real(),r.real()};};
    int w=int(r.get()),h=int(r.get());
    auto mode=Resolution(r.get());
    check(paged==(mode==Resolution::sparse || mode==Resolution::multiscale));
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
        unsigned code=r.get();
        check(code<=1 || (tag==0x03524941 && code<=2+2*Sheet::steps && code!=2+Sheet::steps));
        if(code) box=r.box();
        auto m=MaterialCheckpoint::decode(r.take(r.get())).material;
        auto defs=m.definitions();
        check(m.highWater()==100+i && m.solid().body.field().domain==100+i && m.pieces().empty() && defs.size()==1 &&
            defs[0].support==slab && defs[0].initial==ambient && defs[0].phase==PhaseChange{} &&
            m.solid().body.referenceC()==ambient);
        SheetMaterial spec{defs[0].density,defs[0].specificHeat,defs[0].conductivity};
        check(allowed.empty()?spec==timber:std::find(allowed.begin(),allowed.end(),spec)!=allowed.end());
        auto sheet=makeSheet(a.sheets,spec);
        check(sheet.stencil->matches(m.solid().body));
        if(box) {
            auto p=placement(*box,w,h),q=m.solid().body.pose();
            if(code>1) sheet.travel=int(code)-2-Sheet::steps;
            p.origin=p.origin+shift(p.z,sheet.travel);
            check(p.origin==q.origin && p.x==q.x && p.y==q.y && p.z==q.z);
        }
        sheet.owner=std::move(m);
        sheet.shape=box;
        a.sheets.push_back(std::move(sheet));
    }
    a.cells.clear();
    a.blocks.clear();
    auto readBlock=[&](int x,int y,int z,int side) {
        int n=int(r.get());
        check((n==1 && mode!=Resolution::fine)||(n==8 && mode!=Resolution::coarse && side==1));
        a.blocks.push_back({int(a.cells.size()),n});
        for(int j=0;j<n;++j) {
            Vec p{x+.5*side,y+.5*side,z+.5*side};
            if(n==8) p=p+Vec{j&1?.25:-.25,j&2?.25:-.25,j&4?.25:-.25};
            auto g=gas();check(physical(g));
            a.cells.push_back({p,n==8?.5:double(side),g});
        }
    };
    if(paged) {
        unsigned size=r.get();
        check(size<=unsigned(((w+3)/4)*((w+3)/4)*((h+3)/4)) && size<=r.rest.size()/4);
        bool solid=std::any_of(a.sheets.begin(),a.sheets.end(),[](auto &s){return bool(s.shape);});
        int volume=0;
        for(unsigned j=0;j<size;++j) {
            auto packed=r.get();
            int key=int(packed/2);
            bool coarse=packed&1;
            check(key<128*128*128 && (!j || key>a.pages.back().key));
            check(!coarse || (a.multiscale() && !solid));
            auto b=a.support(key);
            int side=coarse?2:1;
            auto d=b.hi-b.lo;
            for(int k=0;k<3;++k) check(d[k]>0 && int(d[k])%side==0);
            volume+=int(d.x*d.y*d.z);
            check(volume<=524288);
            a.locations.emplace(key,j);
            auto &p=a.pages.emplace_back(Page{key,0,0});
            p.coarse=coarse;
        }
        for(auto &p:a.pages) {
            auto b=a.support(p.key);
            p.first=int(a.blocks.size());
            int s=p.coarse?2:1;
            for(int y=int(b.lo.y);y<b.hi.y;y+=s) for(int z=int(b.lo.z);z<b.hi.z;z+=s)
                for(int x=int(b.lo.x);x<b.hi.x;x+=s) readBlock(x,y,z,s);
            p.count=int(a.blocks.size())-p.first;
        }
        for(auto &sheet:a.sheets) if(sheet.shape)
            for(double z:{-.25,.25}) check(a.index(sheet.owner.solid().body.pose().point({.25,.25,z}))>=0);
    } else for(int y=0;y<h;++y) for(int z=0;z<w;++z) for(int x=0;x<w;++x) readBlock(x,y,z,1);
    a.condense();
    a.rebuild();
    if(paged) a.restoreSummaries();
    for(auto &e:a.links) e.rate=r.real();
    auto b=a.residual();
    check(r.rest.empty() && std::abs(b.air)<1e-6 && std::abs(b.oxygen)<1e-6 &&
        std::abs(b.smoke)<1e-6 && std::abs(b.joules)<.01);
    return a;
}
} // namespace spatial
