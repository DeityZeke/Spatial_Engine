#include "air_field.hpp"
#include <unordered_set>

namespace spatial {
namespace {
int code(int x,int y,int z) {return (y*128+z)*128+x;}
double volumeOf(double side){return side*side*side;}
}
int AirField::pageKey(Vec p) const {return code(int(p.x)/4,int(p.y)/4,int(p.z)/4);}
Box AirField::support(int key) const {
    Vec p{4.*(key%128),4.*(key/16384),4.*((key/128)%128)};
    return {p,{std::min(p.x+4,double(width)),std::min(p.y+4,double(height)),std::min(p.z+4,double(width))}};
}
int AirField::block(int x,int y,int z) const {
    if(!sparse()) return (y*width+z)*width+x;
    auto it=locations.find(code(x/4,y/4,z/4));
    if(it==locations.end()) return -1;
    int nx=std::min(4,width-(x&~3)),nz=std::min(4,width-(z&~3));
    auto &page=pages[it->second];
    if(page.coarse) return page.first+(((y%4)/2)*(nz/2)+(z%4)/2)*(nx/2)+(x%4)/2;
    return page.first+((y%4)*nz+z%4)*nx+x%4;
}
size_t AirField::coarseCells() const {
    size_t n=0;
    for(auto &p:pages) if(p.coarse) n+=p.count;
    return n;
}
std::vector<AirField::Request> AirField::schedule(std::span<const std::optional<Box>> extra) const {
    // Only represented pages and explicit events can request work. Absent
    // pages supply stationary ambient gas or uniform horizontal background.
    std::unordered_set<int> needed;
    int w=(width+3)/4,h=(height+3)/4;
    bool full=pages.size()==size_t(w*w*h) && std::all_of(pages.begin(),pages.end(),[](auto &p){return p.changed;});
    if(full && !multiscale()) return {};
    auto include=[&](int k,bool pressure) {
        if(full || needed.size()==size_t(w*w*h)) return;
        int x=k%128,y=k/16384,z=(k/128)%128;
        // A step has eight Jacobi sweeps, one conservative transfer, and
        // incident faces for the last diagonal. Distance between the nearest
        // unit blocks of pages n pages apart is 4*n-3 (n>0).
        int radius=pressure?3:1;
        auto gap=[](int n){return std::max(0,4*std::abs(n)-3);};
        for(int j=std::max(0,y-radius);j<=std::min(h-1,y+radius);++j)
          for(int l=std::max(0,z-radius);l<=std::min(w-1,z+radius);++l)
            for(int i=std::max(0,x-radius);i<=std::min(w-1,x+radius);++i)
                if(gap(i-x)+gap(j-y)+gap(l-z)<=(pressure?10:1)) needed.insert(code(i,j,l));
    };
    for(auto &page:pages) if(page.changed) include(page.key,page.pressure || page.coarse);
    for(auto &fire:fires) if(fire.on && fire.fuel>0) include(pageKey(fire.position),false);
    auto panel=[&](Box b) {
        include(pageKey(b.lo),true);
        include(pageKey(b.hi-Vec{.01,.01,.01}),true);
    };
    for(auto &s:sheets) if(s.shape) panel(*s.shape);
    for(auto &b:extra) if(b) panel(*b);
    bool same=full || (needed.size()==pages.size() && std::all_of(pages.begin(),pages.end(),
        [&](auto &p){return needed.contains(p.key);}));
    if(same && !multiscale()) return {};
    // Keep the control resolution at solids and in their presence until
    // coarse cut faces have a validated thermal transfer operator.
    bool allow=multiscale() && wind==0 &&
        std::none_of(sheets.begin(),sheets.end(),[](auto &s){return bool(s.shape);}) &&
        std::none_of(extra.begin(),extra.end(),[](auto &b){return bool(b);});
    auto coarse=[&](const Page &p) {
        if(!allow || !p.weak || !p.changed) return false;
        if(!p.coarse && (ticks%10 || (!full && !p.pressure))) return false;
        auto b=support(p.key);
        for(int d=0;d<3;++d) if(int(b.hi[d]-b.lo[d])%2) return false;
        for(auto &f:fires) if(f.on && f.fuel>0) {
            bool near=true;
            for(int d=0;d<3;++d) near&=f.position[d]>=b.lo[d]-1 && f.position[d]<b.hi[d]+1;
            if(near) return false;
        }
        return true;
    };
    if(same && std::none_of(pages.begin(),pages.end(),[&](auto &p){return p.coarse!=coarse(p);}))
        return {};
    if(!same && needed.empty()) return {{-1,false}};
    std::vector<Request> result;
    if(same) {
        result.reserve(pages.size());
        for(auto &p:pages) result.push_back({p.key,coarse(p)});
    } else {
        result.reserve(needed.size());
        for(int k:needed) {
            auto it=locations.find(k);
            result.push_back({k,it!=locations.end() && coarse(pages[it->second])});
        }
        std::sort(result.begin(),result.end(),[](auto a,auto b){return a.key<b.key;});
    }
    return result;
}
void AirField::activate(const std::vector<Request> &keys) {
    std::vector<Page> next;
    std::vector<Leaf> leaves;
    std::vector<Block> ranges;
    std::vector<int> oldIndex;
    bool remapped=false;
    if(keys.front().key>=0) {
        size_t count=0;
        for(auto [key,coarse]:keys) {
            auto b=support(key);
            auto extent=b.hi-b.lo;
            count+=size_t(extent.x*extent.y*extent.z);
        }
        if(count>524288) throw std::length_error("Sparse transport workspace exhausted");
        ranges.reserve(count);
        leaves.reserve(count+cells.size()-blocks.size());
        oldIndex.reserve(leaves.capacity());
        next.reserve(keys.size());
        for(auto [key,coarse]:keys) {
            auto b=support(key);
            Page p{key,int(ranges.size()),0};
            p.coarse=coarse;
            auto it=locations.find(key);
            if(it!=locations.end()) {
                auto &old=pages[it->second];
                p.changed=old.changed;
                p.pressure=old.pressure;
                p.heated=old.heated;
                p.weak=old.weak;
                if(coarse!=old.coarse) {
                    remapped=true;
                    if(coarse) coarsened+=old.count/8;
                    else expanded+=old.count;
                }
            }
            int stride=coarse?2:1;
            for(int y=int(b.lo.y);y<b.hi.y;y+=stride) for(int z=int(b.lo.z);z<b.hi.z;z+=stride)
              for(int x=int(b.lo.x);x<b.hi.x;x+=stride) {
                int k=block(x,y,z);
                ++p.count;
                ranges.push_back({int(leaves.size()),1});
                if(k<0) {
                    leaves.push_back({{x+.5,y+.5,z+.5},1,{1,0,oxygen,0},-1});
                    oldIndex.push_back(-1);
                    continue;
                }
                auto r=blocks[k];
                auto &first=cells[r.start];
                if(coarse && first.size!=2) {
                    Gas sum{};
                    for(int j=0;j<8;++j) {
                        auto part=blocks[block(x+(j&1),y+((j>>1)&1),z+(j>>2))];
                        if(part.count!=1) throw std::logic_error("Strong region selected for condensation");
                        auto &cell=cells[part.start];
                        Gas g=cell.gas;
                        g.smoke=read(cell).smoke;
                        sum=sum+g;
                    }
                    leaves.push_back({{x+1.,y+1.,z+1.},2,sum,-1});
                    oldIndex.push_back(-1);
                } else if(!coarse && first.size==2) {
                    Gas g=first.gas*.125;
                    g.smoke=read(first).smoke;
                    leaves.push_back({{x+.5,y+.5,z+.5},1,g,-1});
                    oldIndex.push_back(-1);
                } else {
                    ranges.back().count=r.count;
                    for(int j=0;j<r.count;++j) {
                        leaves.push_back(cells[r.start+j]);
                        oldIndex.push_back(r.start+j);
                    }
                }
            }
            next.push_back(p);
        }
    }
    if(remapped) for(size_t i=0;i<oldIndex.size();++i)
        if(oldIndex[i]>=0) leaves[i].gas.smoke=read(leaves[i]).smoke*volumeOf(leaves[i].size);
    pageChanges+=pages.size()+next.size();
    for(auto &p:next) if(locations.contains(p.key)) pageChanges-=2;
    pages.swap(next);
    cells.swap(leaves);
    blocks.swap(ranges);
    locations=decltype(locations){};
    for(int i=0;i<int(pages.size());++i) locations.emplace(pages[i].key,i);
    adjacency=decltype(adjacency){};
    auto old=std::move(links);
    if(remapped) {
        condense();
        restoreSummaries();
    }
    rebuild();
    // Retain previous normal speeds for the predictive refinement rule.
    size_t j=0;
    for(auto &e:links) {
        int a=oldIndex[e.a],b=e.b<0?-1:oldIndex[e.b];
        if(a<0 || (e.b>=0 && b<0)) continue;
        while(j<old.size() && (old[j].a<a || (old[j].a==a && old[j].axis<e.axis))) ++j;
        if(j<old.size() && old[j].a==a && old[j].axis==e.axis && old[j].b==b && old[j].area==e.area)
            e.rate=old[j++].rate;
    }
}
void AirField::restoreSummaries() {
    std::vector<Gas> state;
    state.reserve(cells.size());
    for(auto &c:cells) {
        state.push_back(c.gas);
        state.back().smoke=read(c).smoke*volumeOf(c.size);
    }
    for(auto &p:pages) p.regridded=true;
    publishHeat(state);
}
void AirField::publishHeat(std::span<const Gas> state) {
    std::vector<SummaryChange> deltas;
    std::vector<Page> next=pages;
    for(auto &page:next) {
        bool previous=page.heated,dirty=page.regridded;
        page.regridded=false;
        page.changed=page.pressure=page.heated=false;
        page.weak=multiscale();
        const double tolerance=page.coarse?4.:1.;
        Aggregate sums;
        auto end=blocks[page.first+page.count-1];
        for(int i=blocks[page.first].start;i<end.start+end.count;++i) {
            auto &c=cells[i];
            auto g=state[i];
            double v=volumeOf(c.size);
            page.pressure|=g.air!=v || ambient+g.joules/(capacity*g.air)!=ambient;
            page.changed|=g.air!=v || g.joules!=0 || g.oxygen!=v*oxygen || g.smoke!=0;
            // Bounds are local admission limits. Once merged, use hysteresis
            // to avoid repeated transitions at a single threshold.
            if(page.weak && (c.size<1 || std::abs(g.air-v)>v*2e-5*tolerance ||
                std::abs(g.joules)>capacity*g.air*.002*tolerance ||
                std::abs(g.oxygen-oxygen*g.air)>g.air*1e-6*tolerance ||
                g.smoke>v*1e-6*tolerance)) page.weak=false;
            dirty|=g.joules!=c.gas.joules || (g.joules!=0 && g.air!=c.gas.air);
            if(!g.joules) continue;
            double weight=capacity*g.air,t=g.joules/weight,r=c.size*.5;
            Vec h{r,r,r};
            sums.add({1,v,0,weight,g.joules,t,t,{c.centre-h,c.centre+h}});
        }
        page.heated=sums.records!=0;
        if(dirty && (previous || page.heated)) deltas.push_back({support(page.key),sums,true});
    }
    heat.publish(deltas);
    pages.swap(next);
}
SummaryResult AirField::thermal(Box q) const {
    if(!sparse() || q.lo.x<0 || q.lo.y<0 || q.lo.z<0 || q.hi.x>width || q.hi.y>height || q.hi.z>width)
        throw std::invalid_argument("No thermal coverage");
    return heat.query(q,[&](Box page,Box part){
        Aggregate result;
        auto &p=pages.at(locations.at(pageKey(page.lo)));
        for(int j=p.first;j<p.first+p.count;++j) {
            auto b=blocks[j];
            for(int i=b.start;i<b.start+b.count;++i) {
                auto &c=cells[i];
                if(c.gas.joules==0) continue;
                auto a=c.centre;
                double r=c.size*.5;
                Box overlap{{std::max(part.lo.x,a.x-r),std::max(part.lo.y,a.y-r),std::max(part.lo.z,a.z-r)},
                            {std::min(part.hi.x,a.x+r),std::min(part.hi.y,a.y+r),std::min(part.hi.z,a.z+r)}};
                auto size=overlap.hi-overlap.lo;
                if(size.x>0 && size.y>0 && size.z>0) {
                    double weight=capacity*c.gas.air;
                    result.add(Aggregate::uniform(overlap,c.gas.joules/weight,weight/volumeOf(c.size)));
                }
            }
        }
        return result;
    });
}
} // namespace spatial
