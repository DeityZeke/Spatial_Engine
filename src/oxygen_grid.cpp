#include "combustion_air.hpp"
#include "air_panels.hpp"
#include <algorithm>

namespace spatial {
namespace {
constexpr unsigned oxygenLimit=262144;
constexpr double capacity=AirField::oxygen*.125;
constexpr unsigned stride[]={1,1024,1048576};
unsigned address(Vec p) {
    return unsigned(p.x*2)|(unsigned(p.y*2)<<10)|(unsigned(p.z*2)<<20);
}
Vec origin(unsigned k) {return {.5*(k&1023),.5*((k>>10)&1023),.5*(k>>20)};}
void check(bool ok) {
    if(!ok) throw std::invalid_argument("Invalid grouped oxygen");
}
template<class T> size_t bytes(const std::vector<T> &a) {return a.capacity()*sizeof(T);}
}

void CombustionAir::groupOxygen(double ppm,Grouping mode) {
    check(mode==Grouping::nearAmbient || mode==Grouping::gradient);
    check(preset==Profile::experimental && !elapsed && !grid && ppm>=0 && ppm<=1e6);
    grid.emplace().ppm=ppm;
    grid->grouping=mode;
}

CombustionAir::OxygenStorage CombustionAir::oxygenStorage() const {
    OxygenStorage s;
    if(grid) {
        auto &g=*grid;
        for(auto b:g.blocks) s.coarse+=!b.mask;
        s.fine=g.values.size()-s.coarse;
        s.valuesBytes=bytes(g.values);
        s.directoryBytes=bytes(g.index.slots)+bytes(g.blocks)+bytes(g.links)+bytes(g.bounds)+bytes(g.pins.slots);
        s.workspaceBytes=bytes(g.sums)+bytes(g.proposal)+bytes(g.packed)+bytes(g.arrivals.slots)+
                         bytes(g.fresh)+bytes(g.replacement.slots);
    } else {
        auto &m=routes.movement;
        s.fine=current.cells.size();
        s.valuesBytes=bytes(current.cells);
        s.directoryBytes=bytes(current.index.slots)+bytes(order)+bytes(routes.adjacent)+bytes(routes.runs)+
            bytes(m.supports)+bytes(m.donors)+bytes(m.active)+bytes(m.inputs)+bytes(m.skipped);
        for(auto &v:m.inputs) s.directoryBytes+=bytes(v);
        s.workspaceBytes=bytes(next.cells)+bytes(next.index.slots)+bytes(routes.amounts)+
                         bytes(routes.arrivals)+bytes(routes.merged)+bytes(routes.cuts);
    }
    return s;
}

unsigned CombustionAir::OxygenGrid::parent(unsigned k) {return k&~(1u|1024u|1048576u);}
unsigned CombustionAir::OxygenGrid::child(unsigned k,unsigned i) {
    return k|(i&1)|((i&2)<<9)|((i&4)<<18);
}
unsigned CombustionAir::OxygenGrid::lane(unsigned k) {return (k&1)|((k>>9)&2)|((k>>18)&4);}
unsigned CombustionAir::OxygenGrid::rank(Block b,unsigned i) {
    return b.offset+std::popcount(b.mask&((1u<<i)-1));
}
double CombustionAir::OxygenGrid::get(unsigned k) const {
    auto j=index.find(parent(k));
    if(j==blocks.size()) return 0;
    auto b=blocks[j];
    if(!b.mask) return values[b.offset]*.125;
    return b.mask&(1u<<lane(k))?values[rank(b,lane(k))]:0;
}
void CombustionAir::OxygenGrid::settle(unsigned k,double increment,unsigned age) {
    auto b=blocks.at(index.find(parent(k)));
    check(b.mask&(1u<<lane(k)));
    auto &v=values[rank(b,lane(k))];
    v=SharedAir::evaluate(v,increment,age);
}
double CombustionAir::OxygenGrid::staged(unsigned k) const {
    unsigned i=index.find(parent(k));
    if(i==blocks.size()) {
        unsigned j=arrivals.find(parent(k));
        if(j==arrivals.count) return 0;
        i+=j;
    }
    return sums[i][lane(k)];
}
unsigned CombustionAir::OxygenGrid::receiver(unsigned k) {
    auto p=parent(k);
    unsigned i=index.find(p);
    if(i<blocks.size()) return i;
    auto j=arrivals.insert(p);
    if(j==fresh.size()) {
        if(sums.size()>=oxygenLimit) throw std::length_error("Oxygen parent budget");
        fresh.push_back(p);
        sums.emplace_back();
    }
    return i+j;
}

void CombustionAir::OxygenGrid::transport(std::span<const SharedAir::Region> regions,Box world,
                                         double wind,double seconds,Work &work) {
    // A movement box consists of whole metre parents. Reuse all six
    // neighbour ordinals across changes to the child mask or resolution.
    if(!std::equal(bounds.begin(),bounds.end(),regions.begin(),regions.end(),
                   [](Box b,const auto &r){return b==r.box;})) {
        links.clear();
        bounds.clear();
        for(auto &r:regions) bounds.push_back(r.box);
    }
    if(links.size()!=blocks.size()) {
        links.clear();
        links.reserve(blocks.size());
        for(auto b:blocks) {
            Vec p=origin(b.key);
            Link link{-1,0,{}};
            for(size_t j=0;j<bounds.size();++j) if(bounds[j].contains(p)) {
                auto q=(p-bounds[j].lo)*2,span=(bounds[j].hi-bounds[j].lo)*2;
                link.region=int(j);
                link.tile=int(q.x)+int(span.x)*(int(q.y)+int(span.y)*int(q.z));
                break;
            }
            for(int f=0;f<6;++f) {
                constexpr Vec axes[]={{1,0,0},{0,1,0},{0,0,1}};
                auto q=p+axes[f/2]*(f%2?1:-1);
                int slot=-2;
                if(world.contains(q)) {
                    auto id=index.find(address(q));
                    slot=id==index.count?-1:int(id);
                }
                link.neighbour[f]=slot;
            }
            links.push_back(link);
        }
        work.adjacentRows=blocks.size();
        ++work.oxygenBindings;
    }
    sums.assign(blocks.size(),{});
    fresh.clear();
    arrivals.reset();
    for(unsigned j=0;j<blocks.size();++j) {
        auto b=blocks[j];
        auto &link=links[j];
        auto r=link.region<0?nullptr:&regions[link.region];
        // Keep the exact base under a deferred window. Its pending
        // increment is owned by the window until SharedAir settles it.
        if((!r && !wind) || (r && r->pending)) {
            ++work.oxygenSkipped;
            continue;
        }
        int nx=0,nxy=0;
        if(r) {
            auto size=(r->box.hi-r->box.lo)*2;
            nx=int(size.x);
            nxy=nx*int(size.y);
        }
        unsigned offset=b.offset;
        for(unsigned mask=b.mask?b.mask:255;mask;mask&=mask-1) {
            unsigned i=std::countr_zero(mask);
            double v=b.mask?values[offset++]:values[offset]*.125;
            ++work.oxygenDonors;
            int tile=link.tile+int(i&1)+nx*int((i>>1)&1)+nxy*int(i>>2);
            if(r && r->planned()) {
                sums[j][i]+=v+r->window->find(tile)->oxygen;
                continue;
            }
            double spent=0;
            auto send=[&](unsigned f,double speed) {
                if(speed<=0) return;
                double fraction=speed*seconds/.5;
                spent+=fraction;
                double q=v*fraction;
                if(!q) return;
                unsigned bit=1u<<(f/2);
                if(bool(i&bit)!=bool(f&1)) sums[j][i^bit]+=q;
                else {
                    int dest=link.neighbour[f];
                    if(dest==-2) {work.exportedDeficit+=q;return;}
                    unsigned slot=dest>=0?unsigned(dest):receiver(b.key+stride[f/2]*(f%2?2u:-2u));
                    sums[slot][i^bit]+=q;
                }
            };
            if(!r) send(wind>0,std::abs(wind));
            else {
                auto &face=r->faces()[tile];
                for(unsigned d=0;d<3;++d) {
                    send(2*d,-face.low[d]);
                    send(2*d+1,face.high[d]);
                }
            }
            if(!(spent<=1)) throw AdvectionLimit{};
            sums[j][i]+=v*(1-spent);
        }
    }
    // A previously quiet block may receive a new arrival or a relocated
    // burner. Preserve its base before computing available oxygen.
    if(work.oxygenSkipped) for(unsigned j=0;j<blocks.size();++j) {
        int r=links[j].region;
        if(r<0?!wind:bool(regions[r].pending)) {
            auto b=blocks[j];
            unsigned offset=b.offset;
            for(unsigned mask=b.mask?b.mask:255;mask;mask&=mask-1)
                sums[j][std::countr_zero(mask)]+=b.mask?values[offset++]:values[offset]*.125;
        }
    }
    work.oxygenStaged=sums.size()*8;
}

void CombustionAir::OxygenGrid::prepare(std::span<const Fire> fires,std::span<const SharedAir::Region> regions,
                                       std::shared_ptr<const AirPanels> panels,Vec span,Work &work) {
    if(panels!=geometry) {
        SharedAir::ParentIndex touched;
        if(panels) for(auto &t:panelTiles(*panels,span)) for(auto p:{t.low,t.high})
            if(Box{{},span}.contains(p)) touched.insert(parent(address(p)));
        pins=std::move(touched);
        geometry=std::move(panels);
    }
    packed.clear();
    proposal.clear();
    double band=ppm*1e-6*.125;
    for(unsigned j=0;j<sums.size();++j) {
        bool known=j<blocks.size();
        unsigned k=known?blocks[j].key:fresh[j-blocks.size()];
        auto &row=sums[j];
        unsigned mask=0;
        double lo=capacity,hi=0,total=0;
        for(unsigned i=0;i<8;++i) {
            double v=row[i];
            check(v>=0 && v<=capacity);
            if(v) mask|=1u<<i;
            lo=std::min(lo,v);
            hi=std::max(hi,v);
            total+=v;
        }
        bool coarse=known && !blocks[j].mask;
        if(!mask) {work.oxygenRetired+=known;continue;}
        // Include all eight children. Keep an incomplete front fine so
        // reconstruction cannot seed a deficit beyond transport's reach.
        int r=known?links[j].region:-1;
        double mean=lo==hi?lo:total*.125;
        double worst=std::max(hi-mean,mean-lo);
        // A low contrast alone can hide slow accumulation across a
        // moving front. Optionally bound the absolute deficit as well.
        bool eligible=lo==hi || (band>0 && (grouping==Grouping::gradient || hi<=band));
        bool merge=eligible && mask==255 && mean>0 && mean<=capacity &&
            worst<=band*(coarse?1:.75) && !(r>=0 && regions[r].planned()) &&
            pins.find(k)==pins.count && std::none_of(fires.begin(),fires.end(),[&](auto &f) {
                return parent(address(f.burner.position))==k;
            });
        proposal.push_back({k,unsigned(packed.size()),merge?0:mask});
        if(merge) {
            work.oxygenMerges+=!coarse;
            packed.push_back(mean*8);
            if(worst) {
                work.oxygenWorstPpm=std::max(work.oxygenWorstPpm,worst*8e6);
                for(double x:row) work.oxygenShift+=.5*std::abs(x-mean);
            }
        } else {
            work.oxygenSplits+=coarse;
            for(double v:row) if(v) packed.push_back(v);
        }
        if(packed.size()>oxygenLimit) throw std::length_error("Oxygen record budget");
    }
    work.oxygenCreated=fresh.size();
    changed=work.oxygenCreated || work.oxygenRetired;
    if(changed) {
        replacement.reset();
        replacement.reserve(proposal.size());
        for(auto b:proposal) replacement.appendReserved(b.key);
        ++work.oxygenLayouts;
    }
    work.oxygenPublished=packed.size();
}
void CombustionAir::OxygenGrid::publish() noexcept {
    blocks.swap(proposal);
    values.swap(packed);
    if(changed) {
        std::swap(index,replacement);
        links.clear();
    }
}
} // namespace spatial
