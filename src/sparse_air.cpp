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
    return pages[it->second].first+((y%4)*nz+z%4)*nx+x%4;
}
std::vector<int> AirField::schedule(std::span<const std::optional<Box>> extra) const {
    // Only represented pages and explicit events can request work. Absent
    // pages supply stationary ambient gas or uniform horizontal background.
    std::unordered_set<int> needed;
    int w=(width+3)/4,h=(height+3)/4;
    if(pages.size()==size_t(w*w*h) && std::all_of(pages.begin(),pages.end(),[](auto &p){return p.changed;}))
        return {};
    auto include=[&](int k,bool pressure) {
        if(needed.size()==size_t(w*w*h)) return;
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
    for(auto &page:pages) if(page.changed) include(page.key,page.pressure);
    for(auto &fire:fires) if(fire.on && fire.fuel>0) include(pageKey(fire.position),false);
    auto panel=[&](Box b) {
        include(pageKey(b.lo),true);
        include(pageKey(b.hi-Vec{.01,.01,.01}),true);
    };
    for(auto &s:sheets) if(s.shape) panel(*s.shape);
    for(auto &b:extra) if(b) panel(*b);
    if(needed.size()==pages.size() && std::all_of(pages.begin(),pages.end(),
        [&](auto &p){return needed.contains(p.key);})) return {};
    if(needed.empty()) return {-1}; // retire last pages
    std::vector<int> result(needed.begin(),needed.end());
    std::sort(result.begin(),result.end());
    return result;
}
void AirField::activate(const std::vector<int> &keys) {
    // Build only the union of required pages. Unmodified block identities
    // are their lattice coordinates, never their transient solver offsets.
    std::vector<Page> next;
    std::vector<Leaf> leaves;
    std::vector<Block> ranges;
    std::vector<int> oldIndex;
    if(keys.front()>=0) {
        size_t count=0;
        for(int key:keys) {
            auto b=support(key);
            auto extent=b.hi-b.lo;
            count+=size_t(extent.x*extent.y*extent.z);
        }
        if(count>524288) throw std::length_error("Sparse transport workspace exhausted");
        ranges.reserve(count);
        leaves.reserve(count+cells.size()-blocks.size());
        oldIndex.reserve(leaves.capacity());
        next.reserve(keys.size());
        for(int key:keys) {
            auto b=support(key);
            Page p{key,int(ranges.size()),0};
            auto it=locations.find(key);
            if(it!=locations.end()) {
                auto &old=pages[it->second];
                p.changed=old.changed;
                p.pressure=old.pressure;
                p.heated=old.heated;
            }
            for(int y=int(b.lo.y);y<b.hi.y;++y) for(int z=int(b.lo.z);z<b.hi.z;++z)
              for(int x=int(b.lo.x);x<b.hi.x;++x) {
                int k=block(x,y,z);
                ++p.count;
                if(k<0) {
                    ranges.push_back({int(leaves.size()),1});
                    leaves.push_back({{x+.5,y+.5,z+.5},1,{1,0,oxygen,0},-1});
                    oldIndex.push_back(-1);
                } else {
                    auto r=blocks[k];
                    ranges.push_back({int(leaves.size()),r.count});
                    for(int j=0;j<r.count;++j) {
                        leaves.push_back(cells[r.start+j]);
                        oldIndex.push_back(r.start+j);
                    }
                }
            }
            next.push_back(p);
        }
    }
    pageChanges+=pages.size()+next.size();
    for(auto &p:next) if(locations.contains(p.key)) pageChanges-=2;
    pages.swap(next);
    cells.swap(leaves);
    blocks.swap(ranges);
    locations=decltype(locations){};
    for(int i=0;i<int(pages.size());++i) locations.emplace(pages[i].key,i);
    adjacency=decltype(adjacency){};
    auto old=std::move(links);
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
void AirField::publishHeat(std::span<const Gas> state) {
    std::vector<SummaryChange> deltas;
    std::vector<Page> next=pages;
    for(auto &page:next) {
        bool previous=page.heated;
        page.changed=page.pressure=page.heated=false;
        Aggregate sums;
        auto end=blocks[page.first+page.count-1];
        for(int i=blocks[page.first].start;i<end.start+end.count;++i) {
            auto &c=cells[i];
            auto g=state[i];
            double v=volumeOf(c.size);
            page.pressure|=g.air!=v || ambient+g.joules/(capacity*g.air)!=ambient;
            page.changed|=g.air!=v || g.joules!=0 || g.oxygen!=v*oxygen || g.smoke!=0;
            if(!g.joules) continue;
            double weight=capacity*g.air,t=g.joules/weight,r=c.size*.5;
            Vec h{r,r,r};
            sums.add({1,v,0,weight,g.joules,t,t,{c.centre-h,c.centre+h}});
        }
        page.heated=sums.records!=0;
        if(previous || page.heated) deltas.push_back({support(page.key),sums,true});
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
