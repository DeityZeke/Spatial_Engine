#include "thermal_flow.hpp"
#include "air_field.hpp"
#include "air_panels.hpp"
#include "box_projection.hpp"
#include <string>
#include <chrono>
#include <cstring>

namespace spatial {
namespace {
using Values=std::vector<double>;
struct Measure {
    using Clock=std::chrono::steady_clock;
    ThermalFlow::Profile *profile;
    Clock::time_point start;
    explicit Measure(ThermalFlow::Profile *p):profile(p),start(p?Clock::now():Clock::time_point{}) {}
    void mark(double ThermalFlow::Profile::*field) {
        if(!profile) return;
        auto end=Clock::now();
        profile->*field+=std::chrono::duration<double,std::micro>(end-start).count();
        start=end;
    }
};
void require(bool ok) {
    if(!ok) throw std::invalid_argument("Invalid thermal flow input");
}
double inner(const Values &a,const Values &b) {
    return std::inner_product(a.begin(),a.end(),b.begin(),0.);
}
void add(Values &a,double scale,const Values &b) {
    for(size_t i=0;i<a.size();++i) a[i]+=scale*b[i];
}
struct Pattern {Values driver,response;};
}

// A tensor product of axis intervals keeps pressure faces conforming.
// Coordinates are offsets in transport tiles. Fine cuts propagate across
// the whole slab, a deliberate cost for avoiding hanging face stencils.
struct ThermalFlow::Partition {
    std::array<std::vector<int>,3> cuts;
    bool operator==(const Partition &) const=default;
    bool coarse() const {return !cuts[0].empty();}

    Partition(const ThermalFlow &flow,const AirPanels *panels,const Values *temperature) {
        if(flow.resolution==Resolution::fine) return;
        auto box=flow.bounds;
        auto size=(box.hi-box.lo)*2;
        std::array<std::vector<bool>,3> fine;
        for(int d=0;d<3;++d) fine[d].resize(int(size[d]));
        if(panels) for(auto t:panelTiles(*panels,flow.extent)) {
            if(!box.contains(t.low)) continue;
            for(auto p:{t.low,t.high}) {
                auto offset=(p-box.lo)*2;
                for(int d=0;d<3;++d) fine[d].at(int(offset[d]))=true;
            }
        }
        if(flow.resolution==Resolution::mixed || flow.resolution==Resolution::core) {
            require(temperature && temperature->size()==size_t(size.x*size.y*size.z)+1);
            double threshold=flow.resolution==Resolution::core?4:1;
            for(int i=0;i<int(temperature->size())-1;++i) {
                if(std::abs((*temperature)[i])<threshold) continue;
                int k=i;
                for(int d=0;d<3;++d) {
                    fine[d][k%int(size[d])]=true;
                    k/=int(size[d]);
                }
            }
        }
        // The core trial always resolves vertical buoyancy, including
        // cold recovery after the strong horizontal forcing disappears.
        if(flow.resolution==Resolution::core) std::fill(fine[1].begin(),fine[1].end(),true);
        int span=flow.resolution==Resolution::twoMetres?4:2;
        bool merged=false;
        for(int d=0;d<3;++d) {
            int origin=int(2*box.lo[d]);
            auto &axis=cuts[d];
            axis.push_back(0);
            for(int i=0;i<int(size[d]);) {
                int end=std::min(i+span-(origin+i)%span,int(size[d]));
                if(std::any_of(fine[d].begin()+i,fine[d].begin()+end,[](bool b){return b;})) {
                    while(i<end) axis.push_back(++i);
                } else {
                    merged|=end>i+1;
                    axis.push_back(end);
                    i=end;
                }
            }
        }
        if(!merged) cuts={};
    }
};

bool ThermalFlow::open(int d,bool high) const {
    if(boundary!=Boundary::open) return false;
    if(high) return bounds.hi[d]==exterior.hi[d];
    return bounds.lo[d]==exterior.lo[d] && !(d==1 && bounds.lo.y==0);
}

// Faces point in the positive axis direction. Node n stands for the
// environment. It supplies prescribed normal flow or zero potential.
struct ThermalFlow::Geometry {
    std::shared_ptr<const AirPanels> panels;
    std::array<int,3> size,stride;
    int n;
    std::vector<projection::Edge> edges;
    struct Vertical {size_t edge;double rootArea;};
    std::vector<Vertical> vertical;
    Partition partition;
    std::optional<projection::BoxProjection> direct;
    // The transfer view always uses half-metre tiles. Mixed operators
    // separately store face area in m² and pressure conductance.
    struct Tile {int parent;std::array<double,3> low,high;};
    std::vector<Tile> tiles;
    Values volumes,faceAreas,inverseAreas;
    static int index(Vec point,Box box) {
        Vec p=(point-box.lo)*2,span=(box.hi-box.lo)*2;
        return int(p.x)+int(span.x)*(int(p.y)+int(span.y)*int(p.z));
    }
    int width(int i,int d) const {
        if(!partition.coarse()) return 1;
        int j=i/stride[d]%size[d];
        auto &a=partition.cuts[d];
        return a[j+1]-a[j];
    }
    void mapTiles(Box box) {
        auto span=(box.hi-box.lo)*2;
        tiles.resize(int(span.x*span.y*span.z));
        volumes.resize(n);
        for(int i=0;i<n;++i) {
            std::array<int,3> start,w;
            int count=1;
            for(int d=0;d<3;++d) {
                start[d]=partition.cuts[d][i/stride[d]%size[d]];
                w[d]=width(i,d);
                count*=w[d];
            }
            volumes[i]=count; // number of equal-volume samples
            for(int z=0;z<w[2];++z) for(int y=0;y<w[1];++y) for(int x=0;x<w[0];++x) {
                auto &tile=tiles[start[0]+x+int(span.x)*(start[1]+y+int(span.y)*(start[2]+z))];
                tile.parent=i;
                std::array<int,3> offset{x,y,z};
                for(int d=0;d<3;++d) {
                    tile.low[d]=double(offset[d])/w[d];
                    tile.high[d]=double(offset[d]+1)/w[d];
                }
            }
        }
    }
    Geometry(const ThermalFlow &flow,std::shared_ptr<const AirPanels> p,Partition layout):
        panels(std::move(p)),n(1),partition(std::move(layout)) {
        auto box=flow.bounds;
        for(int d=0;d<3;++d) {
            stride[d]=n;
            size[d]=partition.coarse()?int(partition.cuts[d].size())-1:int((box.hi[d]-box.lo[d])*2);
            n*=size[d];
        }
        if(flow.solver==Solver::separable && n>8192 && !panels && flow.resolution==Resolution::fine) {
            std::array<bool,3> low{},high{};
            for(int d=0;d<3;++d) {
                low[d]=flow.open(d,false);
                high[d]=flow.open(d,true);
            }
            direct.emplace(size,low,high);
        }
        if(partition.coarse()) mapTiles(box);
        std::vector<std::array<double,3>> area(n,{.25,.25,.25});
        if(panels) for(auto &t:panelTiles(*panels,flow.extent)) {
            bool low=box.contains(t.low);
            require(low==box.contains(t.high));
            if(low) {
                int i=index(t.low,box);
                if(partition.coarse()) {
                    i=tiles[i].parent;
                    require(volumes[i]==1 && volumes[tiles[index(t.high,box)].parent]==1);
                }
                area[i][t.axis]=t.open;
            }
        }
        edges.reserve(4*n);
        if(partition.coarse()) {
            faceAreas.reserve(4*n);
            inverseAreas.reserve(4*n);
        }
        for(int i=0;i<n;++i) for(int d=0;d<3;++d) {
            int coordinate=i/stride[d]%size[d];
            double full=.25*width(i,(d+1)%3)*width(i,(d+2)%3);
            auto face=[&](int a,int b,bool free,double open) {
                if(d==1 && free && open>0) vertical.push_back({edges.size(),std::sqrt(open)});
                // Preserve the fine operator's one-cell reservoir convention.
                // The pressure distance is measured in half-metre units.
                double distance=width(i,d);
                if(a!=n && b!=n) distance=.5*(distance+width(b,d));
                edges.push_back({a,b,d,free?open/distance:0});
                if(partition.coarse()) {
                    faceAreas.push_back(open);
                    inverseAreas.push_back(1/full);
                }
            };
            if(!coordinate) face(n,i,flow.open(d,false),full);
            if(coordinate==size[d]-1) face(i,n,flow.open(d,true),full);
            else face(i,i+stride[d],true,area[i][d]*4*full);
        }
    }

    // The driver is measured in sqrt(area) * velocity. Least-squares
    // approximation in this space weights narrow apertures appropriately.
    Values driver(const Values &temperature) const {
        Values v;
        v.reserve(vertical.size());
        for(auto [k,root]:vertical) {
            auto e=edges[k];
            double t=.5*(temperature[e.a]+temperature[e.b]);
            v.push_back(root*1.6*t/(50+std::abs(t)));
        }
        return v;
    }
    Values project(double wind,const Values &driver,Work &w,Values &potential) const {
        Measure timer(w.profile);
        ++w.solves;
        Values q(edges.size()),r(n+1);
        if(!driver.empty()) for(size_t i=0;i<vertical.size();++i)
            q[vertical[i].edge]=vertical[i].rootArea*driver[i];
        potential.resize(n+1);
        for(size_t i=0;i<edges.size();++i) {
            auto e=edges[i];
            if(e.d==0) q[i]=wind*(partition.coarse()?faceAreas[i]:
                                 ((e.a==n || e.b==n)?.25:e.area));
            double rate=q[i]+e.area*(potential[e.a]-potential[e.b]);
            r[e.a]-=rate;
            r[e.b]+=rate;
        }
        double residual=0;
        if(direct && direct->correct(edges,r,potential,residual)) {
            ++w.direct;
            w.maxResidual=std::max(w.maxResidual,residual);
        } else {
            w.fallbacks+=direct.has_value();
            projection::solve<true>(edges,potential,r,w);
            w.maxResidual=std::max(w.maxResidual,std::sqrt(inner(r,r)));
        }
        for(size_t i=0;i<edges.size();++i) {
            auto e=edges[i];
            q[i]+=e.area*(potential[e.a]-potential[e.b]);
        }
        timer.mark(&Profile::solveUs);
        return q;
    }
};

struct ThermalFlow::State {
    std::shared_ptr<const Geometry> graph;
    std::shared_ptr<const Values> unitWind;
    std::vector<std::shared_ptr<const Pattern>> patterns;
    bool addedLast{};
    Values potential;
    std::vector<FlowParcelGrid::Faces> faces;

    Values thermal(Values v,double tolerance,Work &w) {
        Values combined(graph->edges.size());
        double norm=std::sqrt(inner(v,v));
        if(!norm) return combined;
        // Modified Gram-Schmidt with a second pass. Apply the same
        // coefficients to the projected responses. Fit the current forcing
        // anew every tick, never extrapolate the previous fit.
        Values restart;
        if(patterns.size()==4) restart=v;
        for(int pass=0;pass<2;++pass) for(auto &p:patterns) {
            double a=inner(p->driver,v);
            add(v,-a,p->driver);
            add(combined,a,p->response);
        }
        double remainder=std::sqrt(inner(v,v));
        if(remainder<=norm*std::max(1e-12,tolerance)) {
            w.relativeResidual=remainder/norm;
            w.reusedPattern=true;
            return combined;
        }
        // Dropping just the oldest vector leaves newer residuals
        // without the main direction they were fitted against.
        if(!restart.empty()) {
            w.resetBasis=true;
            patterns.clear();
            v.swap(restart);
            std::fill(combined.begin(),combined.end(),0.);
            remainder=norm;
        }
        for(auto &x:v) x/=remainder;
        Values scratch;
        auto response=graph->project(0,v,w,scratch);
        add(combined,remainder,response);
        w.addedPattern=true;
        patterns.push_back(std::make_shared<Pattern>(Pattern{std::move(v),std::move(response)}));
        return combined;
    }

    void solve(const ThermalFlow &flow,double wind,const Values &temperature,Work &w) {
        Measure timer(w.profile);
        double before=w.profile?w.profile->solveUs:0;
        auto &g=*graph;
        Values averaged;
        if(g.partition.coarse()) {
            averaged.resize(g.n+1);
            for(size_t i=0;i<g.tiles.size();++i) averaged[g.tiles[i].parent]+=temperature[i];
            for(int i=0;i<g.n;++i) averaged[i]/=g.volumes[i];
        }
        auto v=g.driver(g.partition.coarse()?averaged:temperature);
        Values q;
        if(flow.mode==Mode::split || flow.mode==Mode::basis) {
            Values scratch;
            if(flow.mode==Mode::basis) q=thermal(std::move(v),flow.tolerance,w);
            else q=g.project(0,v,w,scratch);
            if(wind) {
                if(!unitWind) {
                    scratch.clear();
                    unitWind=std::make_shared<Values>(g.project(1,{},w,scratch));
                    ++w.windSolves;
                }
                add(q,wind,*unitWind);
            }
        } else {
            q=g.project(wind,v,w,potential);
            if(flow.mode!=Mode::warm) Values{}.swap(potential);
        }
        w.patterns=patterns.size();
        timer.mark(&Profile::fitUs);
        if(w.profile) w.profile->fitUs-=w.profile->solveUs-before;
        faces.resize(g.n);
        Values balance(g.n+1);
        for(size_t k=0;k<q.size();++k) {
            auto e=g.edges[k];
            // The transfer grid uses equivalent velocity over the full
            // face, including the covered fraction of any partial panel.
            double u=q[k]*(g.partition.coarse()?g.inverseAreas[k]:4);
            if(e.a!=g.n) faces[e.a].high[e.d]=u;
            if(e.b!=g.n) faces[e.b].low[e.d]=u;
            balance[e.a]-=q[k];
            balance[e.b]+=q[k];
        }
        if(g.partition.coarse()) {
            // Reconstruct only the normal component. Every transport tile
            // sees 1/N of its parent's net outward flux. Match endpoints
            // exactly so adjacent pressure cells share the same face.
            auto parents=std::move(faces);
            faces.resize(g.tiles.size());
            for(size_t i=0;i<g.tiles.size();++i) {
                auto &t=g.tiles[i];
                auto &p=parents[t.parent];
                for(int d=0;d<3;++d) {
                    double delta=p.high[d]-p.low[d];
                    faces[i].low[d]=p.low[d]+delta*t.low[d];
                    faces[i].high[d]=t.high[d]==1?p.high[d]:p.low[d]+delta*t.high[d];
                }
            }
        }
        for(size_t i=0;i<balance.size();++i) {
            double b=balance[i];
            if(!(std::abs(b)<1e-9)) throw std::runtime_error(
                std::string(i==size_t(g.n)?"Exterior":"Cell")+" thermal flow imbalance at "+
                std::to_string(g.n)+" cells, residual x 1e9 = "+std::to_string(b*1e9));
            w.maxImbalance=std::max(w.maxImbalance,std::abs(b));
        }
        timer.mark(&Profile::facesUs);
    }
};

// Save only normalized forcing vectors. Reproject them on load rather
// than trusting serialized velocities, edge numbering or matrix caches.
void ThermalFlow::writeBasis(records::Writer &w,bool beforeProjection) const {
    require(current && mode==Mode::basis && resolution==Resolution::fine);
    // To reproduce the held velocities bit for bit, replay the last
    // projection from its forcing. A reset restarted from an empty basis.
    auto count=unsigned(current->patterns.size())-unsigned(beforeProjection && current->addedLast);
    w.put(count);
    for(unsigned i=0;i<count;++i) {
        auto &p=current->patterns[i];
        w.put(unsigned(p->driver.size()));
        for(double v:p->driver) w.real(v);
    }
}
void ThermalFlow::rebuildBasis(records::Reader &r,std::shared_ptr<const AirPanels> panels) {
    Work work;
    auto state=prepare(std::move(panels),work);
    auto &g=*state->graph;
    auto count=r.get();
    require(count<=4);
    for(unsigned i=0;i<count;++i) {
        auto n=r.get();
        require(n==g.vertical.size() && n<=r.rest.size()/8);
        Values v(n),scratch;
        for(auto &x:v) x=r.real();
        require(std::abs(inner(v,v)-1)<1e-8);
        for(auto &p:state->patterns) require(std::abs(inner(v,p->driver))<1e-8);
        auto q=g.project(0,v,work,scratch);
        state->patterns.push_back(std::make_shared<Pattern>(Pattern{std::move(v),std::move(q)}));
    }
    // As in Air Lab, the last face observations expire on reload.
    state->faces.resize(g.n);
    current=std::move(state);
}

ThermalFlow::ThermalFlow(int width,int height,Box support,Mode m,Boundary b,double tol,size_t regionTiles,Solver method):
    extent{double(width),double(height),double(width)},bounds(support),exterior(support),mode(m),solver(method),boundary(b),tolerance(tol) {
    require(method==Solver::conjugate || method==Solver::separable);
    require(width>=2 && width<=512 && height>=2 && height<=512);
    require(m==Mode::fresh || m==Mode::retained || m==Mode::warm || m==Mode::split || m==Mode::basis);
    require(b==Boundary::fixed || b==Boundary::open);
    require(tol>=0 && tol<=.1 && (tol==0 || mode==Mode::basis));
    double cells=1;
    for(int d=0;d<3;++d) {
        double lo=bounds.lo[d],hi=bounds.hi[d];
        require(lo>=0 && hi>lo && hi<=extent[d] && int(2*lo)==2*lo && int(2*hi)==2*hi);
        cells*=2*(hi-lo);
    }
    require(regionTiles>0 && regionTiles<=maxRegionTiles);
    if(cells>regionTiles) throw std::length_error("Thermal projection cell budget");
}

std::shared_ptr<ThermalFlow::State> ThermalFlow::prepare(
        std::shared_ptr<const AirPanels> panels,Work &w,const Values *degrees,
        std::shared_ptr<const Geometry> equivalent) const {
    Partition layout(*this,panels.get(),degrees);
    auto staged=std::make_shared<State>();
    if(mode!=Mode::fresh && current && current->graph->panels==panels &&
       current->graph->partition==layout) {
        staged->graph=current->graph;
        staged->unitWind=current->unitWind;
        staged->patterns=current->patterns;
        staged->potential=current->potential;
    } else if(equivalent) {
        staged->graph=std::move(equivalent);
        w.sharedBuild=true;
    } else {
        staged->graph=std::make_shared<Geometry>(*this,std::move(panels),std::move(layout));
        ++w.builds;
    }
    return staged;
}
// Only called on the shared atmosphere's unpublished regional candidates.
void ThermalFlow::project(Values &degrees,double wind,std::shared_ptr<const AirPanels> panels,
                          Work &w,Batch *batch,bool retain) {
    Measure timer(w.profile);
    auto span=bounds.hi-bounds.lo;
    unsigned mask=0;
    std::shared_ptr<const Geometry> graph;
    if(batch) {
        require(!panels && resolution==Resolution::fine && mode==Mode::basis);
        for(int d=0;d<3;++d) {
            if(open(d,false)) mask|=1u<<(2*d);
            if(open(d,true)) mask|=2u<<(2*d);
        }
        for(auto &e:batch->entries) {
            if(e.boundaries!=mask || e.span!=span) continue;
            // A different history permits sharing the graph alone. Never
            // borrow another basis simply because its forcing now agrees.
            if(e.previous==current.get() && e.degrees.size()==degrees.size() &&
               !std::memcmp(e.degrees.data(),degrees.data(),degrees.size()*sizeof(double))) {
                w.shared=true;
                w.sharedBuild=!current || bool(current->graph->panels);
                w.skippedSolves=e.solves;
                w.skippedRows=e.rows;
                current=e.result;
                timer.mark(&Profile::lookupUs);
                return;
            }
            if(!graph) graph=e.result->graph;
        }
        timer.mark(&Profile::lookupUs);
    }
    auto staged=prepare(std::move(panels),w,&degrees,std::move(graph));
    timer.mark(&Profile::prepareUs);
    auto &g=*staged->graph;
    require(degrees.size()==(g.tiles.empty()?size_t(g.n):g.tiles.size())+1 && degrees.back()==0);
    staged->solve(*this,wind,degrees,w);
    staged->addedLast=w.addedPattern;
    if(batch) {
        // Bounded linear search, with a normal local solve on overflow.
        Measure save(w.profile);
        if(batch->entries.size()<32)
            batch->entries.push_back({span,mask,current.get(),retain?degrees:std::move(degrees),staged,w.solves,w.rows});
        else w.uncached=true;
        save.mark(&Profile::lookupUs);
    }
    current=std::move(staged);
}

ThermalFlow::Work ThermalFlow::advance(FlowParcelGrid &grid,double seconds,double wind,
        std::shared_ptr<const AirPanels> panels,std::span<const FlowParcelGrid::Deposit> sources) {
    require(grid.bounds==bounds && std::abs(wind)<=1);
    Work w;
    auto staged=prepare(std::move(panels),w);
    auto &g=*staged->graph;
    Values temperature(g.n+1);
    int ratio=int(.5/grid.pitch);
    auto aggregate=[&](const auto &data) {
        std::fill(temperature.begin(),temperature.end(),0.);
        if(ratio==1) {
            for(int i=0;i<g.n;++i) temperature[i]=data[i].joules;
        } else for(int i=0;i<int(data.size());++i) {
            int x=i%grid.size[0],y=i/grid.stride[1]%grid.size[1],z=i/grid.stride[2];
            temperature[x/ratio+g.stride[1]*(y/ratio)+g.stride[2]*(z/ratio)]+=data[i].joules;
        }
        for(auto &t:temperature) {
            t/=.125*AirField::capacity;
            require(t>=-200 && t<=2000);
        }
    };
    aggregate(grid.data);
    staged->solve(*this,wind,temperature,w);
    w.transport=grid.transport(nullptr,staged->faces,seconds,sources);
    // Validate the candidate as the next step's input before either swap.
    aggregate(grid.next);
    grid.data.swap(grid.next);
    current=std::move(staged);
    return w;
}
double ThermalFlow::flux(Vec centre,int axis) const {
    require(current && axis>=0 && axis<3);
    for(int d=0;d<3;++d) {
        double p=centre[d];
        require(p>=bounds.lo[d] && p<=bounds.hi[d] &&
                p==.5*std::floor(2*p)+(d==axis?0:.25));
    }
    Vec half{axis==0?.25:0,axis==1?.25:0,axis==2?.25:0};
    if(centre[axis]==bounds.lo[axis])
        return .25*current->faces[Geometry::index(centre+half,bounds)].low[axis];
    return .25*current->faces[Geometry::index(centre-half,bounds)].high[axis];
}
std::span<const FlowParcelGrid::Faces> ThermalFlow::movement() const {
    return current->faces;
}
size_t ThermalFlow::unknowns() const {
    return current->graph->n;
}
const void *ThermalFlow::operatorId() const {
    return current?current->graph.get():nullptr;
}
} // namespace spatial
