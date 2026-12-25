#include "shared_air.hpp"
#include "air_field.hpp"
#include "changes.hpp"
#include "air_panels.hpp"

namespace spatial {
namespace {
using Contents=SharedAir::Contents;
constexpr Vec axis[]={{1,0,0},{0,1,0},{0,0,1}};
constexpr size_t budget=262144;
void require(bool ok) {
    if(!ok) throw std::invalid_argument("Invalid shared air input");
}
Vec low(const std::array<int,3> &key) {return {key[0]*.5,key[1]*.5,key[2]*.5};}
double volume(double h) {return h*h*h;}
// Monotonized central slope. Face-integrate over the slice crossing in
// this step. Also bound signed excess energy to the magnitude available.
double swept(double up,double here,double down,double fraction) {
    double a=here-up,b=down-here;
    double half=0;
    if((a>0 && b>0) || (a<0 && b<0))
        half=std::copysign(std::min({std::abs(a),std::abs(b),std::abs(.25*a+.25*b),std::abs(here)}),a);
    double amount=fraction*(here+(1-fraction)*half);
    return std::clamp(amount,std::min(0.,here),std::max(0.,here));
}
void add(Contents &target,Contents a) {
    target.smoke+=a.smoke;
    target.joules+=a.joules;
    require(std::isfinite(target.smoke) && std::isfinite(target.joules));
}
Vec minimum(Vec a,Vec b) {return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
Vec maximum(Vec a,Vec b) {return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
bool aligned(Box b,Box domain,double h) {
    for(int d=0;d<3;++d) {
        double l=b.lo[d],r=b.hi[d];
        if(!(l>=domain.lo[d] && r<=domain.hi[d] && r>l &&
             std::floor(l/h)*h==l && std::floor(r/h)*h==r)) return false;
    }
    return true;
}
}
SharedAir::SharedAir(int w,int h,Box b,std::vector<Box> fine,Policy p):
    width(w),height(h),world(b),detail(std::move(fine)),policy(p) {
    require(w>=2 && h>=2 && w<=512 && h<=512 && (p.pitch==.5 || p.pitch==1 || p.pitch==2));
    require(p.halo>=p.pitch && p.halo<=8 && std::floor(p.halo/p.pitch)*p.pitch==p.halo);
    require(p.threshold>=0 && p.threshold<=1 && p.tolerance>=0 && p.tolerance<=.1);
    require(aligned(b,{{},{double(w),double(h),double(w)}},p.pitch));
    for(auto box:detail) require(aligned(box,b,p.pitch));
}
double SharedAir::pitch(Vec point) const {
    require(world.contains(point));
    for(auto b:detail) if(b.contains(point)) return .5;
    return policy.pitch;
}
SharedAir::Key SharedAir::address(Vec point) const {
    double h=pitch(point);
    return {int(point.x/h)*int(h*2),int(point.y/h)*int(h*2),int(point.z/h)*int(h*2)};
}
SharedAir::Contents SharedAir::at(Vec point) const {
    auto key=address(point);
    auto it=std::lower_bound(values.begin(),values.end(),key,[](auto &e,Key k){return e.first<k;});
    return it==values.end() || it->first!=key?Contents{}:it->second;
}
SharedAir::Contents SharedAir::inventory() const {
    Contents total;
    for(auto &[key,v]:values) add(total,v);
    return total;
}
SharedAir::Contents SharedAir::inventory(Box b) const {
    bool covered=aligned(b,world,policy.pitch);
    for(auto fine:detail) if(aligned(b,fine,.5)) covered=true;
    require(covered);
    Contents total;
    for(auto &[key,v]:values) if(b.contains(low(key))) add(total,v);
    return total;
}
const void *SharedAir::operatorAt(Vec point) const {
    require(world.contains(point));
    for(auto &r:regions) if(r.box.contains(point)) return r.flow.operatorId();
    return nullptr;
}
double SharedAir::flux(Vec c,int d) const {
    require(d>=0 && d<3);
    for(int k=0;k<3;++k) require(c[k]>=world.lo[k] && c[k]<=world.hi[k] &&
        c[k]==.5*std::floor(2*c[k])+(d==k?0:.25));
    for(auto &r:regions)
        if(r.box.contains(c-axis[d]*.25) || r.box.contains(c+axis[d]*.25))
            return r.flow.flux(c,d);
    return d==0?wind*.25:0;
}

std::vector<Box> SharedAir::supports(const AirPanels *panels) const {
    std::vector<Box> boxes;
    // Use common metre blocks across the 0.5 m and 1 m inventory
    // experiments. Never split a coarse donor between two operators.
    double h=std::max(1.,policy.pitch),pad=policy.halo;
    auto include=[&](Vec p) {
        if(policy.extended) return;
        Vec l{std::floor(p.x/h)*h,std::floor(p.y/h)*h,std::floor(p.z/h)*h};
        Vec m{pad,pad,pad};
        Box b{maximum(world.lo,l-m),minimum(world.hi,l+m+Vec{h,h,h})};
        // Join to closure before solving. No cut can divide a connected
        // slab or let two pressure operators prescribe the same correction.
        for(size_t j=0;j<boxes.size();) {
            auto a=boxes[j];
            if(!overlaps(a,b)) {++j;continue;}
            b={minimum(a.lo,b.lo),maximum(a.hi,b.hi)};
            if(a==b) return;
            boxes.erase(boxes.begin()+j);
            j=0;
        }
        if(boxes.size()>=512) throw std::length_error("Shared air region budget");
        boxes.push_back(b);
    };
    if(panels) for(auto &t:panelTiles(*panels,{double(width),double(height),double(width)})) {
        bool inside=world.contains(t.low);
        require(inside==world.contains(t.high));
        if(!inside) continue;
        // A coarse mixed inventory spanning a slab would leak around it.
        require(pitch(t.low)==.5 && pitch(t.high)==.5);
        include(t.low);
        include(t.high);
    }
    if(policy.extended) return {world};
    for(auto &[key,v]:values) if(v.joules!=0) {
        Vec pos=low(key);
        if(std::abs(v.joules)>policy.threshold*AirField::capacity*volume(pitch(pos))) include(pos);
    }
    return boxes;
}

// Flat scratch index. Keys are half-metre coordinates, independent of
// offsets and allocation lifetimes. Sort once before publication to keep
// accumulation order identical across rehashes, snapshots and restarts.
SharedAir::Contents &SharedAir::receive(Key key) {
    auto slot=[&](Key k) {
        size_t i=(unsigned(k[0])*73856093u ^ unsigned(k[1])*19349663u ^
                  unsigned(k[2])*83492791u) & (lookup.size()-1);
        while(lookup[i]>=0 && scratch[lookup[i]].first!=k) i=(i+1)&(lookup.size()-1);
        return i;
    };
    if(2*scratch.size()>=lookup.size()) {
        lookup.assign(std::max<size_t>(16,lookup.size()*2),-1);
        for(size_t i=0;i<scratch.size();++i) lookup[slot(scratch[i].first)]=int(i);
    }
    int &i=lookup[slot(key)];
    if(i<0) {
        if(scratch.size()>=budget) throw std::length_error("Shared air inventory budget");
        i=int(scratch.size());
        scratch.emplace_back(key,Contents{});
    }
    return scratch[i].second;
}

SharedAir::Work SharedAir::advance(double seconds,double speed,std::shared_ptr<const AirPanels> panels,
                                  std::span<const Deposit> deposits) {
    require(seconds>0 && std::isfinite(seconds) && std::abs(speed)<=1);
    Work work;
    std::vector<Region> staged;
    auto boxes=supports(panels.get());
    staged.reserve(boxes.size());
    for(auto b:boxes) {
        auto previous=std::find_if(regions.begin(),regions.end(),[&](auto &r){return r.box==b;});
        auto mode=policy.fresh?ThermalFlow::Mode::fresh:ThermalFlow::Mode::basis;
        ThermalFlow flow=previous!=regions.end()?previous->flow:
            ThermalFlow(width,height,b,mode,ThermalFlow::Boundary::open,policy.fresh?0:policy.tolerance);
        flow.exterior=world;
        auto span=(b.hi-b.lo)*2;
        int nx=int(span.x),ny=int(span.y),n=nx*ny*int(span.z);
        work.cells+=n;
        if(work.cells>budget) throw std::length_error("Shared air movement budget");
        bool thermal=false;
        std::vector<double> degrees(n+1);
        for(auto &[key,v]:values) {
            Vec lo=low(key);
            if(!v.joules || !b.contains(lo)) continue;
            double h=pitch(lo);
            thermal=true;
            double t=v.joules/(AirField::capacity*volume(h));
            auto pos=(lo-b.lo)*2;
            int first=int(pos.x)+nx*(int(pos.y)+ny*int(pos.z));
            int count=int(h*2);
            for(int z=0;z<count;++z) for(int y=0;y<count;++y) for(int x=0;x<count;++x)
                degrees[first+x+nx*(y+ny*z)]=t;
        }
        ThermalFlow::Work w;
        if(policy.fresh || previous==regions.end() || thermal || previous->thermal ||
           speed!=wind || panels!=geometry) flow.project(degrees,speed,panels,w);
        work.operators+=w.builds;
        work.solves+=w.solves;
        work.hits+=w.reusedPattern;
        work.rows+=w.rows;
        work.imbalance=std::max(work.imbalance,w.maxImbalance);
        staged.push_back({b,std::move(flow),thermal});
    }
    work.regions=staged.size();
    scratch.clear();
    if(lookup.size()>std::max<size_t>(32,8*values.size())) std::vector<int>{}.swap(lookup);
    std::fill(lookup.begin(),lookup.end(),-1);
    auto put=[&](Key k,Contents v) {
        if(v==Contents{}) return;
        add(receive(k),v);
    };
    for(auto &[key,v]:values) {
        Vec lo=low(key);
        double h=pitch(lo),spent=0;
        auto send=[&](Vec dest,double fraction) {
            if(fraction<=0) return;
            spent+=fraction;
            require(spent<=1);
            Contents moved{fraction*v.smoke,fraction*v.joules};
            ++work.transfers;
            if(!world.contains(dest)) {add(work.exported,moved);return;}
            double receiver=pitch(dest);
            if(receiver<h) add(work.toFine,moved);
            if(receiver>h) add(work.toCoarse,moved);
            put(address(dest),moved);
        };
        auto active=std::find_if(staged.begin(),staged.end(),[&](auto &r){return r.box.contains(lo);});
        if(active==staged.end()) {
            // Analytical X wind through the whole face. Only split a
            // coarse donor when its downstream neighbour is detailed.
            Vec dest=lo+Vec{speed<0?-.25:h+.25,.25,.25};
            double share=std::abs(speed)*seconds/h;
            if(policy.limited && share>0 && share<1) {
                Vec centre=lo+Vec{.25,.25,.25};
                Vec offset{speed>0?h:-h,0,0};
                auto regular=[&](Vec p) {
                    return world.contains(p) && pitch(p)==h &&
                        std::none_of(staged.begin(),staged.end(),[&](auto &r){return r.box.contains(p);});
                };
                if(regular(centre-offset) && regular(centre+offset)) {
                    auto up=at(centre-offset),down=at(centre+offset);
                    Contents moved{swept(up.smoke,v.smoke,down.smoke,share),
                                   swept(up.joules,v.joules,down.joules,share)};
                    put(address(dest),moved);
                    put(key,{v.smoke-moved.smoke,v.joules-moved.joules});
                    ++work.transfers;
                    continue;
                }
            }
            if(h>.5 && world.contains(dest) && pitch(dest)<h) {
                for(double y=0;y<h;y+=.5) for(double z=0;z<h;z+=.5)
                    send(dest+Vec{0,y,z},share*.25/(h*h));
            } else send(dest,share);
        } else {
            // Evaluate the boundary of the inventory cell. Internal
            // movement tiles cancel. Counterflows stay separate.
            auto span=(active->box.hi-active->box.lo)*2;
            auto pos=(lo-active->box.lo)*2;
            int nx=int(span.x),n=int(h*2);
            std::array<int,3> stride{1,nx,nx*int(span.y)};
            int first=int(pos.x)+stride[1]*int(pos.y)+stride[2]*int(pos.z);
            auto faces=active->flow.movement();
            for(int d=0;d<3;++d) for(int sign:{-1,1}) {
                int u=(d+1)%3,w=(d+2)%3;
                int start=first+(sign>0?(n-1)*stride[d]:0);
                Vec base=lo+axis[d]*(sign>0?h+.25:-.25);
                for(int a=0;a<n;++a) for(int b=0;b<n;++b) {
                    auto &tile=faces[start+a*stride[u]+b*stride[w]];
                    double rate=sign>0?tile.high[d]:-tile.low[d];
                    if(rate>0) send(base+axis[u]*(.5*a+.25)+axis[w]*(.5*b+.25),
                                    rate*.25*seconds/volume(h));
                }
            }
        }
        put(key,{(1-spent)*v.smoke,(1-spent)*v.joules});
    }
    for(auto &s:deposits) {
        require(s.amount.smoke>=0);
        put(address(s.point),s.amount);
    }
    std::erase_if(scratch,[](auto &e){return e.second==Contents{};});
    for(auto &[k,c]:scratch) if(c.joules) {
        double t=c.joules/(AirField::capacity*volume(pitch(low(k))));
        require(t>=-200 && t<=2000);
    }
    std::sort(scratch.begin(),scratch.end(),[](auto &a,auto &b){return a.first<b.first;});
    regions.swap(staged);
    values.swap(scratch);
    scratch.clear();
    if(scratch.capacity()>std::max<size_t>(32,4*values.size())) std::vector<Entry>{}.swap(scratch);
    geometry=std::move(panels);
    wind=speed;
    return work;
}
} // namespace spatial
