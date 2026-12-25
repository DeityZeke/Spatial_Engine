#include "thermal_flow.hpp"
#include "air_field.hpp"
#include "air_panels.hpp"
#include "flow_projection.hpp"

namespace spatial {
namespace {
using Values=std::vector<double>;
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

// Faces point in the positive axis direction. Node n stands for the
// environment. It supplies prescribed normal flow or zero potential.
struct ThermalFlow::Geometry {
    Box box;
    std::shared_ptr<const AirPanels> panels;
    std::array<int,3> size,stride;
    int n;
    std::vector<projection::Edge> edges;
    struct Vertical {size_t edge;double rootArea;};
    std::vector<Vertical> vertical;
    int index(Vec point) const {
        Vec p=(point-box.lo)*2;
        return int(p.x)+stride[1]*int(p.y)+stride[2]*int(p.z);
    }
    Geometry(const ThermalFlow &flow,std::shared_ptr<const AirPanels> p):
        box(flow.bounds),panels(std::move(p)),n(1) {
        for(int d=0;d<3;++d) {
            stride[d]=n;
            size[d]=int((box.hi[d]-box.lo[d])*2);
            n*=size[d];
        }
        std::vector<std::array<double,3>> area(n,{.25,.25,.25});
        if(panels) for(auto &t:panelTiles(*panels,flow.extent)) {
            bool low=box.contains(t.low);
            require(low==box.contains(t.high)); // don't silently erase a boundary slab
            if(low) area[index(t.low)][t.axis]=t.open;
        }
        edges.reserve(4*n);
        double outer=flow.boundary==Boundary::open?.25:0;
        for(int i=0;i<n;++i) for(int d=0;d<3;++d) {
            int coordinate=i/stride[d]%size[d];
            if(!coordinate) {
                // Internal workspace boundaries match the analytical wind.
                // Only exposed world faces can exchange with the reservoir.
                bool floor=(d==1 && box.lo.y==0) || box.lo[d]!=flow.exterior.lo[d];
                if(d==1 && !floor && outer) vertical.push_back({edges.size(),std::sqrt(outer)});
                edges.push_back({n,i,d,floor?0:outer});
            }
            bool end=coordinate==size[d]-1;
            double a=end?(box.hi[d]==flow.exterior.hi[d]?outer:0):area[i][d];
            if(d==1 && a>0) vertical.push_back({edges.size(),std::sqrt(a)});
            edges.push_back({i,end?n:i+stride[d],d,a});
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
        ++w.solves;
        Values q(edges.size()),r(n+1);
        if(!driver.empty()) for(size_t i=0;i<vertical.size();++i)
            q[vertical[i].edge]=vertical[i].rootArea*driver[i];
        potential.resize(n+1);
        for(size_t i=0;i<edges.size();++i) {
            auto e=edges[i];
            if(e.d==0) q[i]=wind*((e.a==n || e.b==n)?.25:e.area);
            double rate=q[i]+e.area*(potential[e.a]-potential[e.b]);
            r[e.a]-=rate;
            r[e.b]+=rate;
        }
        projection::solve<true>(edges,potential,r,w);
        for(size_t i=0;i<edges.size();++i) {
            auto e=edges[i];
            q[i]+=e.area*(potential[e.a]-potential[e.b]);
        }
        return q;
    }
};

struct ThermalFlow::State {
    std::shared_ptr<const Geometry> graph;
    std::shared_ptr<const Values> unitWind;
    std::vector<std::shared_ptr<const Pattern>> patterns;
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
            patterns.clear();
            v.swap(restart);
            std::fill(combined.begin(),combined.end(),0.);
            remainder=norm;
        }
        for(auto &x:v) x/=remainder;
        Values scratch;
        auto response=graph->project(0,v,w,scratch);
        add(combined,remainder,response);
        patterns.push_back(std::make_shared<Pattern>(Pattern{std::move(v),std::move(response)}));
        return combined;
    }

    void solve(const ThermalFlow &flow,double wind,const Values &temperature,Work &w) {
        auto &g=*graph;
        auto v=g.driver(temperature);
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
        faces.resize(g.n);
        Values balance(g.n+1);
        for(size_t k=0;k<q.size();++k) {
            auto e=g.edges[k];
            double u=4*q[k];
            if(e.a!=g.n) faces[e.a].high[e.d]=u;
            if(e.b!=g.n) faces[e.b].low[e.d]=u;
            balance[e.a]-=q[k];
            balance[e.b]+=q[k];
        }
        for(double b:balance) {
            if(!(std::abs(b)<1e-9)) throw std::runtime_error("Unbalanced thermal response");
            w.maxImbalance=std::max(w.maxImbalance,std::abs(b));
        }
    }
};

ThermalFlow::ThermalFlow(int width,int height,Box support,Mode m,Boundary b,double tol):
    extent{double(width),double(height),double(width)},bounds(support),exterior(support),mode(m),boundary(b),tolerance(tol) {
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
    if(cells>8192) throw std::length_error("Thermal projection cell budget");
}

std::shared_ptr<ThermalFlow::State> ThermalFlow::prepare(
        std::shared_ptr<const AirPanels> panels,Work &w) const {
    auto staged=std::make_shared<State>();
    if(mode!=Mode::fresh && current && current->graph->panels==panels) {
        staged->graph=current->graph;
        staged->unitWind=current->unitWind;
        staged->patterns=current->patterns;
        staged->potential=current->potential;
    } else {
        staged->graph=std::make_shared<Geometry>(*this,std::move(panels));
        ++w.builds;
    }
    return staged;
}
// Only called on the shared atmosphere's unpublished regional candidates.
void ThermalFlow::project(const Values &degrees,double wind,
                          std::shared_ptr<const AirPanels> panels,Work &w) {
    auto staged=prepare(std::move(panels),w);
    require(degrees.size()==size_t(staged->graph->n+1) && degrees.back()==0);
    staged->solve(*this,wind,degrees,w);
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
        return .25*current->faces[current->graph->index(centre+half)].low[axis];
    return .25*current->faces[current->graph->index(centre-half)].high[axis];
}
std::span<const FlowParcelGrid::Faces> ThermalFlow::movement() const {
    return current->faces;
}
const void *ThermalFlow::operatorId() const {
    return current?current->graph.get():nullptr;
}
} // namespace spatial
