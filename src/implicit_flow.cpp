#include "implicit_flow.hpp"
#include "air_panels.hpp"
#include <numeric>
#include <tuple>

namespace spatial {
namespace {
constexpr Vec axis[]={{1,0,0},{0,1,0},{0,0,1}};
constexpr int budget=262144;
void require(bool ok) {
    if(!ok) throw std::invalid_argument("Unsupported implicit flow input");
}
double volume(Box b) {
    Vec s=b.hi-b.lo;
    return s.x*s.y*s.z;
}
bool overlaps(Box a,Box b) {
    for(int d=0;d<3;++d) if(a.hi[d]<=b.lo[d] || b.hi[d]<=a.lo[d]) return false;
    return true;
}
Box joined(Box a,Box b) {
    auto lo=[](Vec x,Vec y){return Vec{std::min(x.x,y.x),std::min(x.y,y.y),std::min(x.z,y.z)};};
    return {lo(a.lo,b.lo),lo(a.hi*(-1),b.hi*(-1))*(-1)};
}
struct Input {
    Box box;
    struct Cut {Vec low;int axis;double open;bool operator==(const Cut &) const = default;};
    std::vector<Cut> cuts;
    std::vector<ImplicitFlow::Thermal> heat;
    bool operator==(const Input &) const = default;
};

// Join overlapping supports to closure. A connected wall or duct gets a
// single projection even when the opening and the probe are far apart.
std::vector<Input> partition(std::span<const AirTile> tiles,std::span<const ImplicitFlow::Thermal> heat,
                             Vec extent,double pad) {
    std::vector<Input> parts;
    auto include=[&](Vec low,Vec high) {
        Vec margin{pad+.25,pad+.25,pad+.25};
        Box b{low-margin,high+margin};
        b.lo.y=std::max(b.lo.y,0.);
        b.hi.y=std::min(b.hi.y,extent.y);
        require(b.lo.x>=0 && b.lo.z>=0 && b.hi.x<=extent.x && b.hi.z<=extent.z);
        for(size_t j=0;j<parts.size();) {
            if(!overlaps(b,parts[j].box)) {++j;continue;}
            b=joined(b,parts[j].box);
            parts.erase(parts.begin()+j);
            j=0;
        }
        if(parts.size()>=512) throw std::length_error("Flow region budget");
        parts.push_back({b,{},{}});
    };
    // Consecutive tiles touch along the second in-plane axis. Their padded
    // union is exactly one box, so locate and join the strip only once.
    struct Strip {size_t begin,end;};
    std::vector<Strip> strips;
    for(size_t i=0;i<tiles.size();) {
        auto &t=tiles[i];
        Vec step=axis[(t.axis+2)%3]*.5;
        size_t end=i+1;
        while(end<tiles.size() && tiles[end].axis==t.axis &&
              tiles[end].low==tiles[end-1].low+step) ++end;
        include(t.low,tiles[end-1].high);
        strips.push_back({i,end});
        i=end;
    }
    for(auto &t:heat) include(t.centre,t.centre);
    double cells=0;
    for(auto &p:parts) {
        cells+=volume(p.box)*8;
        if(cells>budget) throw std::length_error("Flow cell budget");
        for(auto [i,end]:strips) if(p.box.contains(tiles[i].low)) {
            for(;i<end;++i) {
                auto &t=tiles[i];
                p.cuts.push_back({t.low,t.axis,t.open});
            }
        }
        for(auto &t:heat) if(p.box.contains(t.centre)) p.heat.push_back(t);
    }
    return parts;
}
using Triple=std::array<double,3>;
struct Edge {int a,b,d;double area;};

// Neumann projection. The exterior supplies the unmodified wind through
// the box boundary. Only differences in potential matter. Each connected
// component has zero net forcing, including sealed components.
void project(std::span<const Edge> edges,std::vector<Triple> &delta,ImplicitFlow::Work &work) {
    size_t n=delta.size();
    std::vector<double> potential(n),r(n),direction(n),product(n);
    for(auto e:edges) {
        double q=delta[e.a][e.d];
        r[e.a]-=q;
        r[e.b]+=q;
    }
    direction=r;
    auto dotProduct=[](const auto &a,const auto &b) {
        return std::inner_product(a.begin(),a.end(),b.begin(),0.);
    };
    double norm=dotProduct(r,r);
    work.unknowns+=n;
    work.interfaces+=edges.size();
    // Use a strict residual so that a stationary, sealed tracer cannot
    // acquire appreciable spurious transport from the projection.
    for(int step=0;norm>1e-22;++step) {
        if(step>=1024) throw std::runtime_error("Flow projection did not converge");
        std::fill(product.begin(),product.end(),0.);
        for(auto e:edges) {
            double q=e.area*(direction[e.a]-direction[e.b]);
            product[e.a]+=q;
            product[e.b]-=q;
        }
        double denom=dotProduct(direction,product);
        if(!(denom>0)) throw std::runtime_error("Invalid flow projection");
        double scale=norm/denom;
        for(size_t i=0;i<n;++i) {
            potential[i]+=scale*direction[i];
            r[i]-=scale*product[i];
        }
        double next=dotProduct(r,r);
        for(size_t i=0;i<n;++i) direction[i]=r[i]+next/norm*direction[i];
        norm=next;
        work.rows+=n;
        ++work.iterations;
    }
    std::fill(r.begin(),r.end(),0.);
    for(auto e:edges) {
        double &q=delta[e.a][e.d];
        q+=e.area*(potential[e.a]-potential[e.b]);
        r[e.a]-=q;
        r[e.b]+=q;
        q*=4; // convert m³/s to mean normal m/s over the entire tile
    }
    for(double imbalance:r) {
        if(!(std::abs(imbalance)<1e-9)) throw std::runtime_error("Unbalanced flow");
        work.maxImbalance=std::max(work.maxImbalance,std::abs(imbalance));
    }
}
}

struct ImplicitFlow::Region {
    Input input;
    std::array<int,3> stride;
    std::vector<Triple> delta; // positive faces only
    int index(Vec local) const {
        return int(local.x)+stride[1]*int(local.y)+stride[2]*int(local.z);
    }
    Region(Input in,double wind,Work &work):input(std::move(in)) {
        // In a wind-only patch the entire projection is linear in
        // background speed. Keep the response to a unit wind.
        if(input.heat.empty()) wind=1;
        Box b=input.box;
        Vec size=(b.hi-b.lo)*2;
        stride={1,int(size.x),int(size.x*size.y)};
        int n=int(volume(b)*8);
        delta.resize(n);
        std::vector<Triple> area(n,{.25,.25,.25});
        for(auto cut:input.cuts) area[index((cut.low-b.lo)*2)][cut.axis]=cut.open;
        std::vector<double> degrees(n);
        for(auto t:input.heat) degrees[index((t.centre-b.lo)*2)]=t.degrees;
        std::vector<Edge> edges;
        edges.reserve(3*n);
        for(int i=0;i<n;++i) for(int d=0;d<3;++d) {
            if(i/stride[d]%int(size[d])==int(size[d])-1) continue;
            int j=i+stride[d];
            double a=area[i][d];
            edges.push_back({i,j,d,a});
            if(d==0) delta[i][d]=wind*(a-.25);
            if(d==1) {
                double t=.5*(degrees[i]+degrees[j]);
                delta[i][d]=a*1.6*t/(50+std::abs(t));
            }
        }
        project(edges,delta,work);
    }
    // Interpolate each normal component along its own axis. The resulting
    // divergence is constant in the parent and inherited by every subdivision.
    struct Cell {
        Triple lo,hi;
        Vec offset;
        double at(int d,double shift=0) const {
            double f=offset[d]+shift;
            return (1-f)*lo[d]+f*hi[d];
        }
    };
    Cell cell(Vec point) const {
        Vec p=(point-input.box.lo)*2;
        int i=index(p);
        Cell c{{},delta[i],{p.x-int(p.x),p.y-int(p.y),p.z-int(p.z)}};
        for(int d=0;d<3;++d) if(p[d]>=1) c.lo[d]=delta[i-stride[d]][d];
        return c;
    }
};

ImplicitFlow::ImplicitFlow(int width,int height,int haloCells):
    dimensions{double(width),double(height),double(width)},halo(haloCells) {
    require(width>=2 && width<=100000 && height>=2 && height<=512 && halo>=1 && halo<=16);
}
ImplicitFlow::Work ImplicitFlow::update(double speed,std::shared_ptr<const AirPanels> panels,
                                       std::span<const Thermal> forcing) {
    require(std::abs(speed)<=1 && forcing.size()<=budget);
    auto tiles=panels?panelTiles(*panels,dimensions):std::span<const AirTile>{};
    Work work;
    bool scaleOnly=wind && speed && heat.empty() && forcing.empty();
    if(geometry==panels && (wind==speed || scaleOnly) &&
       std::equal(forcing.begin(),forcing.end(),heat.begin(),heat.end())) {
        wind=speed;
        work.reused=parts.size();
        return work;
    }
    std::vector<Thermal> nextHeat(forcing.begin(),forcing.end());
    for(auto t:nextHeat) {
        require(t.degrees>=-200 && t.degrees<=2000 && t.degrees!=0);
        for(int d=0;d<3;++d) {
            double x=t.centre[d];
            require(x>=0 && x<dimensions[d] && x==.25+.5*std::floor(2*x));
        }
    }
    std::sort(nextHeat.begin(),nextHeat.end(),[](auto a,auto b){
        auto p=a.centre,q=b.centre;
        return std::tie(p.x,p.y,p.z)<std::tie(q.x,q.y,q.z);
    });
    for(size_t i=1;i<nextHeat.size();++i) require(nextHeat[i-1].centre!=nextHeat[i].centre);
    std::vector<std::shared_ptr<const Region>> staged;
    if(speed || !nextHeat.empty()) {
        auto inputs=partition(tiles,nextHeat,dimensions,.5*halo);
        for(auto &in:inputs) {
            if(in.heat.empty() && (!speed || std::none_of(in.cuts.begin(),in.cuts.end(),
                [](auto c){return c.axis==0;}))) continue;
            auto it=std::find_if(parts.begin(),parts.end(),[&](auto &p){return (wind==speed || in.heat.empty()) && p->input==in;});
            if(it!=parts.end()) {
                staged.push_back(*it);
                ++work.reused;
            } else {
                staged.push_back(std::make_shared<Region>(std::move(in),speed,work));
                ++work.built;
            }
        }
    }
    work.retired=parts.size()-work.reused;
    parts.swap(staged);
    heat.swap(nextHeat);
    wind=speed;
    geometry=std::move(panels);
    return work;
}
size_t ImplicitFlow::cells() const {
    size_t n=0;
    for(auto &p:parts) n+=p->delta.size();
    return n;
}
const void *ImplicitFlow::regionAt(Vec point) const {return find(point);}
const ImplicitFlow::Region *ImplicitFlow::find(Vec point) const {
    for(int d=0;d<3;++d) require(point[d]>=0 && point[d]<=dimensions[d]);
    for(auto &p:parts) if(p->input.box.contains(point)) return p.get();
    return nullptr;
}
Vec ImplicitFlow::velocity(Vec point) const {
    auto p=find(point);
    Vec background{wind,0,0};
    if(!p) return background;
    auto c=p->cell(point);
    return background+Vec{c.at(0),c.at(1),c.at(2)}*(p->input.heat.empty()?wind:1.);
}

FlowParcelGrid::FlowParcelGrid(Box support,double spacing):bounds(support),pitch(spacing) {
    require(pitch==.5 || pitch==.25 || pitch==.125);
    int n=1;
    for(int d=0;d<3;++d) {
        double lo=bounds.lo[d],hi=bounds.hi[d];
        require(lo>=0 && hi>lo && hi<=100000 && std::floor(lo/pitch)*pitch==lo &&
                std::floor(hi/pitch)*pitch==hi);
        size[d]=int((hi-lo)/pitch);
        stride[d]=n;
        if(size[d]>budget/n) throw std::length_error("Passive inventory budget");
        n*=size[d];
    }
    data.resize(n);
    next.resize(n);
}
int FlowParcelGrid::index(Vec point) const {
    require(bounds.contains(point));
    Vec p=(point-bounds.lo)*(1/pitch);
    return int(p.x)+stride[1]*int(p.y)+stride[2]*int(p.z);
}
void FlowParcelGrid::set(Vec point,Contents a) {
    require(a.smoke>=0 && std::isfinite(a.smoke) && std::isfinite(a.joules));
    data[index(point)]=a;
}
FlowParcelGrid::Contents FlowParcelGrid::at(Vec point) const {return data[index(point)];}
FlowParcelGrid::Contents FlowParcelGrid::inventory() const {
    Contents sum;
    for(auto c:data) {sum.smoke+=c.smoke;sum.joules+=c.joules;}
    return sum;
}
FlowParcelGrid::Receipt FlowParcelGrid::advance(const ImplicitFlow &flow,double seconds) {
    for(int d=0;d<3;++d) require(bounds.hi[d]<=flow.extent()[d]);
    require(seconds>0 && std::isfinite(seconds));
    Receipt receipt;
    std::fill(next.begin(),next.end(),Contents{});
    auto give=[&](Contents &c,int i,double share) {
        c.smoke+=data[i].smoke*share;
        c.joules+=data[i].joules*share;
        require(std::isfinite(c.smoke) && std::isfinite(c.joules));
    };
    // Only donors with inventory need work. Evaluate outgoing faces against
    // the frozen velocity field, spending the same air fraction on both channels.
    double cell=pitch*pitch*pitch;
    for(int i=0;i<int(data.size());++i) {
        if(data[i]==Contents{}) continue;
        double outgoing=0;
        std::array<int,3> pos{i%size[0],i/stride[1]%size[1],i/stride[2]};
        Vec centre=bounds.lo+Vec{pos[0]+.5,pos[1]+.5,pos[2]+.5}*pitch;
        auto transfer=[&](int d,int sign,double speed) {
            if(speed<=0) return;
            double share=speed*seconds/pitch;
            outgoing+=share;
            require(outgoing<=1);
            int k=pos[d]+sign;
            give(k<0 || k>=size[d]?receipt.exported:next[i+sign*stride[d]],i,share);
            receipt.moved+=share*cell;
            ++receipt.transfers;
        };
        // Binary-aligned parcel faces stay inside the donor's parent or
        // coincide with its boundary. One lookup supplies all six traces.
        if(auto region=flow.find(centre)) {
            auto c=region->cell(centre);
            double scale=region->input.heat.empty()?flow.wind:1.;
            for(int d=0;d<3;++d) for(int sign:{-1,1}) {
                double u=(d==0?flow.wind:0)+scale*c.at(d,sign*pitch);
                transfer(d,sign,sign*u);
            }
        } else transfer(0,flow.wind<0?-1:1,std::abs(flow.wind));
        give(next[i],i,1-outgoing);
    }
    data.swap(next);
    return receipt;
}
} // namespace spatial
