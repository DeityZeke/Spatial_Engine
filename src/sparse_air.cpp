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
std::vector<AirField::Request> AirField::schedule(std::span<const std::optional<Box>> extra,bool local) const {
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
    for(auto &page:pages) if(page.changed) include(page.key,!local && (page.pressure || page.coarse));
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
void AirField::activate(const std::vector<Request> &keys,const AirField &source,bool forLayout) {
    // Stage from immutable input. The old graph and pressure rows are
    // available for rebasing until the complete step commits.
    bool local=multiscale() && incremental && sheets.empty();
    std::vector<int> oldIndex;
    size_t count=0,packed=0;
    for(auto [key,coarse]:keys) if(key>=0) {
        auto b=support(key);
        auto extent=b.hi-b.lo;
        size_t n=size_t(extent.x*extent.y*extent.z);
        count+=n;
        packed+=coarse?n/8:n;
    }
    if(count>524288) throw std::length_error("Sparse transport workspace exhausted");
    blocks.reserve(packed);
    cells.reserve(packed+source.cells.size()-source.blocks.size());
    if(!local) oldIndex.reserve(cells.capacity());
    pages.reserve(keys.size());
    locations.reserve(keys.size());
    size_t retained=0;
    for(auto [key,coarse]:keys) if(key>=0) {
        locations.emplace(key,int(pages.size()));
        auto &p=pages.emplace_back(Page{key,int(blocks.size()),0});
        p.coarse=coarse;
        auto it=source.locations.find(key);
        if(it!=source.locations.end()) {
            ++retained;
            auto &old=source.pages[it->second];
            p.changed=old.changed;
            p.pressure=old.pressure;
            p.heated=old.heated;
            p.weak=old.weak;
            if(coarse==old.coarse) {
                p.count=old.count;
                int begin=source.blocks[old.first].start;
                auto last=source.blocks[old.first+old.count-1];
                int end=last.start+last.count;
                int shift=int(cells.size())-begin;
                cells.insert(cells.end(),source.cells.begin()+begin,source.cells.begin()+end);
                for(int j=old.first;j<old.first+old.count;++j) {
                    auto b=source.blocks[j];
                    blocks.push_back({b.start+shift,b.count});
                }
                for(int i=begin;i<end;++i) {
                    auto &c=cells[i+shift];
                    if(c.tracer>=0) c.gas.smoke=source.read(c).smoke*volumeOf(c.size);
                    if(!local) oldIndex.push_back(i);
                }
                continue;
            }
            if(coarse) coarsened+=old.count/8;
            else expanded+=old.count;
        }
        p.regridded=true;
        auto b=support(key);
        int stride=coarse?2:1;
        for(int y=int(b.lo.y);y<b.hi.y;y+=stride) for(int z=int(b.lo.z);z<b.hi.z;z+=stride)
          for(int x=int(b.lo.x);x<b.hi.x;x+=stride) {
            ++p.count;
            blocks.push_back({int(cells.size()),1});
            if(!local) oldIndex.push_back(-1);
            if(it==source.locations.end()) {
                cells.push_back({{x+.5,y+.5,z+.5},1,{1,0,oxygen,0},-1});
            } else if(coarse) {
                std::array<Gas,8> parts;
                for(int j=0;j<8;++j) {
                    auto part=source.blocks[source.block(x+(j&1),y+((j>>1)&1),z+(j>>2))];
                    if(part.count!=1) throw std::logic_error("Strong region selected for condensation");
                    auto &cell=source.cells[part.start];
                    Gas g=cell.gas;
                    g.smoke=source.read(cell).smoke;
                    parts[j]=g;
                }
                cells.push_back({{x+1.,y+1.,z+1.},2,Gas::join(parts),-1});
            } else {
                auto &first=source.cells[source.blocks[source.block(x,y,z)].start];
                Gas g=first.gas*.125;
                g.smoke=source.read(first).smoke;
                cells.push_back({{x+.5,y+.5,z+.5},1,g,-1});
            }
        }
    }
    pageChanges+=pages.size()+source.pages.size()-2*retained;
    condense();
    // An ordinary step publishes the final summaries after transfer.
    // Layout edits can commit without advancing time.
    if(local) {
        reconnect(source,true);
        if(forLayout) restoreSummaries(false);
        return;
    }
    rebuild();
    if(!source.rows.empty()) buildRows();
    if(forLayout) restoreSummaries(false);
    auto &old=source.links;
    size_t j=0;
    for(auto &e:links) {
        int a=oldIndex[e.a],b=e.b<0?-1:oldIndex[e.b];
        if(a<0 || (e.b>=0 && b<0)) continue;
        while(j<old.size() && (old[j].a<a || (old[j].a==a && old[j].axis<e.axis))) ++j;
        if(j<old.size() && old[j].a==a && old[j].axis==e.axis && old[j].b==b && old[j].area==e.area)
            e.rate=old[j++].rate;
    }
}
void AirField::reconnect(const AirField &source,bool keepRates) {
    // Page-local geometry depends on the page itself and the six pages
    // sharing faces. A removed page invalidates its surviving neighbours too.
    ++graphBuilds;
    std::vector<unsigned char> dirty(pages.size()),scan(pages.size());
    auto adjacent=[&](int key,bool negativeOnly,auto visit) {
        for(int stride:{1,128,16384}) {
            int coordinate=key/stride%128;
            auto find=[&](int k) {
                auto i=locations.find(k);
                if(i!=locations.end()) visit(i->second);
            };
            if(coordinate>0) find(key-stride);
            if(!negativeOnly && coordinate<127) find(key+stride);
        }
    };
    auto mark=[&](int i){dirty[i]=1;};
    for(int i=0;i<int(pages.size());++i) if(pages[i].regridded) {
        mark(i);
        adjacent(pages[i].key,false,mark);
    }
    for(auto &old:source.pages)
        if(!locations.contains(old.key)) adjacent(old.key,false,mark);

    // Indices are temporary offsets. Map each unchanged page's contiguous
    // leaf range once, including unchanged neighbours in the dirty ring.
    std::vector<int> remap(source.cells.size()+1,-1),prior(pages.size(),-1);
    remap.back()=int(cells.size()); // reservoir
    bool cached=!source.rows.empty();
    std::vector<int> retained;
    if(cached) retained.assign(cells.size(),-1);
    size_t reserve=0;
    for(int i=0;i<int(pages.size());++i) {
        auto &p=pages[i];
        int first=blocks[p.first].start;
        auto last=blocks[p.first+p.count-1];
        int n=last.start+last.count-first;
        if(!p.regridded) {
            prior[i]=source.locations.at(p.key);
            auto &old=source.pages[prior[i]];
            int start=source.blocks[old.first].start;
            for(int j=0;j<n;++j) remap[start+j]=first+j;
            if(!dirty[i]) {
                reserve+=old.faceEnd-old.faceBegin;
                if(cached) for(int j=0;j<n;++j) retained[first+j]=start+j;
                continue;
            }
        }
        reserve+=4*n+16;
        if(cached) {
            // Incoming boundary faces are owned by lower-coordinate pages.
            scan[i]=1;
            adjacent(p.key,true,[&](int j){scan[j]=1;});
        }
    }
    links.reserve(reserve);
    std::vector<int> owners;
    for(int i=0;i<int(pages.size());++i) {
        auto &p=pages[i];
        if(scan[i]) owners.push_back(i);
        p.faceBegin=int(links.size());
        if(!dirty[i]) {
            auto &old=source.pages[prior[i]];
            p.topology=old.topology;
            for(int j=old.faceBegin;j<old.faceEnd;++j) {
                auto e=source.links[j];
                e.a=remap[e.a];
                if(e.b>=0) e.b=remap[e.b];
                if(!keepRates) e.rate=0;
                links.push_back(e);
            }
            ++maintenance.keptPages;
            maintenance.keptFaces+=old.faceEnd-old.faceBegin;
        } else {
            p.topology=graphBuilds;
            emitRange(p.first,p.first+p.count,{});
            ++maintenance.rebuiltPages;
            maintenance.rebuiltFaces+=links.size()-p.faceBegin;
            // Preserve predictive speeds only on surviving interfaces.
            if(keepRates && prior[i]>=0) {
                auto &old=source.pages[prior[i]];
                int j=old.faceBegin;
                for(int k=p.faceBegin;k<int(links.size());++k) {
                    auto &e=links[k];
                    while(j<old.faceEnd) {
                        auto &f=source.links[j];
                        int a=remap[f.a];
                        if(a<e.a || (a==e.a && f.axis<e.axis)) {++j;continue;}
                        if(a==e.a && f.axis==e.axis && f.area==e.area &&
                           (f.b<0?e.b<0:e.b>=0 && remap[f.b]==e.b)) {
                            e.rate=f.rate;
                            ++j;
                        }
                        break;
                    }
                }
            }
        }
        p.faceEnd=int(links.size());
    }
    if(cached) buildRows(&source,remap,retained,owners);
}
void AirField::restoreSummaries(bool all) {
    if(all) for(auto &p:pages) p.regridded=true;
    // Empty input requests a refresh from committed leaf and tracer data.
    publishHeat({});
}
void AirField::observe(Page &page,Aggregate &sums,Vec centre,double side,Gas g) {
    double v=volumeOf(side);
    page.pressure|=g.air!=v || ambient+g.joules/(capacity*g.air)!=ambient;
    page.changed|=g.air!=v || g.joules!=0 || g.oxygen!=v*oxygen || g.smoke!=0;
    // Admission limits with hysteresis for a previously merged volume.
    const double tolerance=page.coarse?4.:1.;
    if(page.weak && (side<1 || std::abs(g.air-v)>v*2e-5*tolerance ||
        std::abs(g.joules)>capacity*g.air*.002*tolerance ||
        std::abs(g.oxygen-oxygen*g.air)>g.air*1e-6*tolerance ||
        g.smoke>v*1e-6*tolerance)) page.weak=false;
    if(!g.joules) return;
    double weight=capacity*g.air,t=g.joules/weight,r=side*.5;
    Vec h{r,r,r};
    sums.add({1,v,0,weight,g.joules,t,t,{centre-h,centre+h}});
}
void AirField::publishHeat(std::span<const Gas> state) {
    std::vector<SummaryChange> deltas;
    std::vector<Page> next=pages;
    for(auto &page:next) {
        if(state.empty() && !page.regridded) continue;
        bool previous=page.heated,dirty=page.regridded;
        page.regridded=false;
        page.changed=page.pressure=page.heated=false;
        page.weak=multiscale();
        Aggregate sums;
        auto end=blocks[page.first+page.count-1];
        for(int i=blocks[page.first].start;i<end.start+end.count;++i) {
            auto &c=cells[i];
            double v=volumeOf(c.size);
            auto g=state.empty()?c.gas:state[i];
            if(state.empty()) g.smoke=read(c).smoke*v;
            dirty|=g.joules!=c.gas.joules || (g.joules!=0 && g.air!=c.gas.air);
            observe(page,sums,c.centre,c.size,g);
        }
        page.heated=sums.records!=0;
        if(dirty && (previous || page.heated)) deltas.push_back({support(page.key),sums,true});
    }
    heat.publish(deltas);
    pages.swap(next);
}
void AirField::clipHeat(Aggregate &result,Box part,Vec a,double side,const Gas &gas) {
    if(!gas.joules) return;
    double r=side*.5;
    Box overlap{{std::max(part.lo.x,a.x-r),std::max(part.lo.y,a.y-r),std::max(part.lo.z,a.z-r)},
                {std::min(part.hi.x,a.x+r),std::min(part.hi.y,a.y+r),std::min(part.hi.z,a.z+r)}};
    auto size=overlap.hi-overlap.lo;
    if(size.x>0 && size.y>0 && size.z>0) {
        double weight=capacity*gas.air;
        result.add(Aggregate::uniform(overlap,gas.joules/weight,weight/volumeOf(side)));
    }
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
                clipHeat(result,part,c.centre,c.size,c.gas);
            }
        }
        return result;
    });
}
} // namespace spatial
