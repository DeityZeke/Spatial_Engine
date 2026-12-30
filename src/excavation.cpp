#include "excavation.hpp"
#include <limits>

namespace spatial {
namespace {
constexpr unsigned inserted=1u<<31;
GridBox grid(Box b) {
    return {{index(b.lo.x),index(b.lo.y),index(b.lo.z)},{index(b.hi.x),index(b.hi.y),index(b.hi.z)}};
}
bool intersects(const GridBox &a,const GridBox &b) {
    for(int i=0;i<3;++i)if(a.lo[i]>=b.hi[i] || a.hi[i]<=b.lo[i])return false;
    return true;
}
bool lessBox(Box a,Box b) {
    for(int i=0;i<3;++i)if(a.lo[i]!=b.lo[i])return a.lo[i]<b.lo[i];
    for(int i=0;i<3;++i)if(a.hi[i]!=b.hi[i])return a.hi[i]<b.hi[i];
    return false;
}
// The list is already disjoint and pairwise condensed. Only a newly
// inserted or enlarged box can create another whole-face match.
void join(std::vector<Box> &boxes,Box b,int axes=3) {
    for(size_t i=0;i<boxes.size();) {
        Box a=boxes[i];
        bool merged=false;
        for(int k=0;k<axes;++k) {
            if(a.hi[k]!=b.lo[k] && b.hi[k]!=a.lo[k])continue;
            int u=(k+1)%3,v=(k+2)%3;
            if(a.lo[u]!=b.lo[u] || a.hi[u]!=b.hi[u] || a.lo[v]!=b.lo[v] || a.hi[v]!=b.hi[v])continue;
            b={a.lo[k]<b.lo[k]?a.lo:b.lo,a.hi[k]>b.hi[k]?a.hi:b.hi};
            boxes[i]=boxes.back();
            boxes.pop_back();
            merged=true;
            break;
        }
        i=merged?0:i+1;
    }
    boxes.push_back(b);
}
// A ramp clipped to an axis-aligned slab has at most one diagonal
// region. Peel off the full strips above and in front of it. The
// remaining triangle has equal Y and Z spans on the original grid.
void splitRamp(GridBox b,Cell intercept,std::vector<Box> &boxes,std::vector<Box> &ramps) {
    auto a=std::max(b.lo[2],b.lo[1]-intercept);
    auto z=std::min(b.hi[2],b.hi[1]-intercept);
    if(a>=z) {
        if(b.lo[1]>=b.hi[2]+intercept)join(boxes,b.bounds());
        return;
    }
    if(b.lo[2]<a) {
        auto front=b;
        front.hi[2]=a;
        join(boxes,front.bounds());
        b.lo[2]=a;
    }
    if(b.hi[1]>z+intercept) {
        auto above=b;
        above.lo[1]=z+intercept;
        join(boxes,above.bounds());
        b.hi[1]=above.lo[1];
    }
    b.lo[1]=a+intercept;
    b.hi[2]=z;
    // Joining in X preserves the cross section. Y or Z joins would
    // change the plane, even for two identical neighbouring extents.
    join(ramps,b.bounds(),1);
}

using Pieces=std::vector<Box>;
std::span<const Box> lookup(const CutSupport::Pages &pages,unsigned k) {
    auto it=pages.find(k);
    if(it==pages.end())return {};
    return it->second;
}
void append(StrataCell &dest,const StrataCell &src) {
    for(unsigned i=1;i<dest.ledger.size();++i)dest.ledger[i].volume+=src.ledger[i].volume;
    dest.pieces.insert(dest.pieces.end(),src.pieces.begin(),src.pieces.end());
}

// Every supported tool removes the interval above a constant value of
// y-z inside its bounds. A full box has no lower limit. On each overlap
// the lower of the two thresholds therefore owns the entire union.
// Charge only the strip between thresholds. This keeps even the bounding
// boxes disjoint and the ordinary path independent of inclined clipping.
bool mixedPage(const Strata &s,GridBox part,std::optional<Cell> plane,bool overlap,
               std::span<const Box> old,std::span<const Box> ramps,
               StrataCell &result,Pieces *flat,Pieces *tilted) {
    constexpr double inf=std::numeric_limits<double>::infinity();
    auto measure=[&](GridBox q,double upper) {
        auto cell=StrataCell::deriveBand(s,q.bounds(),plane?*plane*pitch:-inf,upper);
        if(!cell)return false;
        append(result,*cell);
        return true;
    };
    auto trim=[](std::vector<GridBox> &pieces,GridBox prior) {
        std::vector<GridBox> next;
        for(auto d:pieces) {
            if(!intersects(d,prior))next.push_back(d);
            else for(auto slab:d.subtract(prior))next.push_back(slab);
        }
        pieces.swap(next);
    };
    std::vector<GridBox> unseen{part},wins{part};
    for(bool wasRamp:{false,true})for(auto box:wasRamp?ramps:old) {
        auto q=grid(box);
        if(!intersects(part,q)) {
            if(flat)join(wasRamp?*tilted:*flat,box,wasRamp?1:3);
            continue;
        }
        if(!overlap)return false;
        trim(unseen,q);
        auto prior=q.lo[1]-q.lo[2];
        if(plane && (!wasRamp || prior<=*plane)) {
            if(flat) {
                join(wasRamp?*tilted:*flat,box,wasRamp?1:3);
                trim(wins,q);
            }
            continue;
        }
        GridBox common=part;
        for(int i=0;i<3;++i) {
            common.lo[i]=std::max(common.lo[i],q.lo[i]);
            common.hi[i]=std::min(common.hi[i],q.hi[i]);
        }
        if(wasRamp && !measure(common,prior*pitch))return false;
        if(flat)for(auto slab:q.subtract(part)) {
            if(wasRamp)splitRamp(slab,prior,*flat,*tilted);
            else join(*flat,slab.bounds());
        }
    }
    for(auto q:unseen)if(!measure(q,inf))return false;
    if(flat)for(auto q:wins) {
        if(plane)splitRamp(q,*plane,*flat,*tilted);
        else join(*flat,q.bounds());
    }
    return true;
}
template<class V> void room(V &v,size_t n) {
    if(v.size()+n>v.capacity())v.reserve(std::max(v.size()+n,2*v.capacity()));
}
template<class V> size_t storage(const V &v) {return v.capacity()*sizeof(typename V::value_type);}
}

CutSupport::CutSupport(Box domain,Cell page):frame(grid(domain)),stride(page) {
    records::valid(stride>0 && frame.bounds()==domain);
    uint64_t pages=1;
    for(int i=0;i<3;++i) {
        Cell n=frame.hi[i]-frame.lo[i];
        records::valid(n<=UINT16_MAX && n%stride==0);
        dimensions[i]=int(n/stride);
        pages*=dimensions[i];
    }
    records::valid(pages<inserted);
}
std::array<int,3> CutSupport::indices(Vec p) const {
    std::array<int,3> a;
    for(int i=0;i<3;++i) {
        // Resolve half-open ownership before subtracting the frame.
        // A point one ULP below a page face can round up in local space.
        double x=(std::floor(p[i]/pitch)-frame.lo[i])/stride;
        a[i]=!(x>=0)?-1:x>=dimensions[i]?dimensions[i]:int(x);
    }
    return a;
}
GridBox CutSupport::page(int x,int y,int z) const {
    auto lo=frame.lo;
    lo[0]+=stride*x;lo[1]+=stride*y;lo[2]+=stride*z;
    return {lo,{lo[0]+stride,lo[1]+stride,lo[2]+stride}};
}
bool CutSupport::contains(Vec p) const {
    if(!count || !frame.bounds().contains(p))return false;
    auto [x,y,z]=indices(p);
    auto it=cover.find(key(x,y,z));
    if(it!=cover.end())for(auto b:it->second)if(b.contains(p))return true;
    if(!slopes.empty())for(auto b:lookup(slopes,key(x,y,z)))if(CutRamp::contains(b,p))return true;
    return false;
}
size_t CutSupport::bytes() const {
    size_t total=(cover.size()+slopes.size())*sizeof(Pages::value_type);
    for(auto &[key,boxes]:slopes)total+=storage(boxes);
    for(auto &[key,boxes]:cover)total+=storage(boxes);
    return total;
}
void CutSupport::publish(Pages &cover,Pages &pending) {
    // Replacement vectors and new map nodes are allocated before commit.
    while(!pending.empty()) {
        auto node=pending.extract(pending.begin());
        cover.erase(node.key());
        if(!node.mapped().empty())cover.insert(std::move(node));
    }
}

std::optional<StrataCell> Excavation::plan(const Strata &s,Box b,bool overlap,bool wedge,Pending *pending) const {
    auto domain=active.frame.bounds();
    for(int i=0;i<3;++i)if(!(domain.lo[i]<=b.lo[i] && b.lo[i]<b.hi[i] && b.hi[i]<=domain.hi[i]))return {};
    auto tool=grid(b);
    for(int i=0;i<3;++i)if(tool.lo[i]>=tool.hi[i])return {};
    if(tool.bounds()!=b)return {};
    std::optional<Cell> plane;
    if(wedge) {
        if(tool.hi[1]-tool.lo[1]!=tool.hi[2]-tool.lo[2])return {};
        plane=tool.lo[1]-tool.lo[2];
    }
    auto lo=active.indices(b.lo),hi=active.indices(b.hi);
    StrataCell result;
    for(int y=lo[1];y<=hi[1];++y)for(int z=lo[2];z<=hi[2];++z)for(int x=lo[0];x<=hi[0];++x) {
        auto part=active.page(x,y,z);
        if(!intersects(part,tool))continue;
        for(int i=0;i<3;++i) {
            part.lo[i]=std::max(part.lo[i],tool.lo[i]);
            part.hi[i]=std::min(part.hi[i],tool.hi[i]);
        }
        unsigned k=active.key(x,y,z);
        auto old=lookup(active.cover,k);
        auto ramps=lookup(active.slopes,k);
        if(plane || !ramps.empty()) {
            if(plane && part.hi[1]<=*plane+part.lo[2])continue;
            size_t before=result.pieces.size();
            Pieces flat,tilted;
            if(!mixedPage(s,part,plane,overlap,old,ramps,result,
                          pending?&flat:nullptr,pending?&tilted:nullptr))return {};
            if(pending && result.pieces.size()>before) {
                std::sort(flat.begin(),flat.end(),lessBox);
                std::sort(tilted.begin(),tilted.end(),lessBox);
                pending->boxes.emplace(k,std::move(flat));
                pending->ramps.emplace(k,std::move(tilted));
            }
            continue;
        }
        // Subtract prior voids before integrating. This also rejects repeat
        // strokes exactly, without subtracting close floating point totals.
        std::vector<GridBox> delta{part},next;
        std::vector<Box> kept,fragments;
        for(auto box:old) {
            auto prior=grid(box);
            if(!intersects(prior,part)) {
                if(pending)kept.push_back(box);
                continue;
            }
            if(!overlap)return {};
            next.clear();
            for(auto d:delta) {
                if(!intersects(d,prior))next.push_back(d);
                else for(auto slab:d.subtract(prior))next.push_back(slab);
            }
            delta.swap(next);
            if(delta.empty())break;
            if(pending)for(auto slab:prior.subtract(part))fragments.push_back(slab.bounds());
        }
        if(delta.empty())continue;
        for(auto d:delta) {
            auto cell=StrataCell::derive(s,d.bounds());
            if(!cell)return {};
            append(result,*cell);
        }
        if(pending) {
            // Keep the tool intact across swallowed fragments, even when
            // it spans several previously excavated islands.
            join(kept,part.bounds());
            for(auto f:fragments)join(kept,f);
            std::sort(kept.begin(),kept.end(),lessBox);
            pending->boxes.emplace(k,std::move(kept));
        }
    }
    if(result.pieces.empty())return {};
    for(unsigned i=1;i<result.ledger.size();++i) {
        auto &q=result.ledger[i];
        if(q.volume>0)q=Geology::inventory(Rock(i),q.volume);
    }
    if(Strata::total(result.ledger).volume<=0)return {};
    return result;
}

bool Excavation::cut(const Strata &s,Box b,bool overlap,size_t maxSupport,bool wedge) {
    Pending pending;
    auto cell=plan(s,b,overlap,wedge,&pending);
    if(!cell)return false;
    size_t n=active.count;
    std::vector<Change> edits;
    for(bool ramp:{false,true}) {
        auto record=[&](unsigned k,Box box) {
            Change c{k,{},{}};
            auto g=grid(box);
            for(int i=0;i<3;++i) {
                c.lo[i]=uint16_t(g.lo[i]-active.frame.lo[i]);
                c.hi[i]=uint16_t(g.hi[i]-active.frame.lo[i]);
            }
            if(ramp)std::swap(c.lo[0],c.hi[0]);
            edits.push_back(c);
        };
        for(auto &[key,now]:ramp?pending.ramps:pending.boxes) {
            auto old=lookup(ramp?active.slopes:active.cover,key);
            n=n-old.size()+now.size();
            size_t a=0,c=0;
            while(a<old.size() || c<now.size()) {
                if(a==old.size() || (c<now.size() && lessBox(now[c],old[a])))record(key|inserted,now[c++]);
                else if(c==now.size() || lessBox(old[a],now[c]))record(key,old[a++]);
                else {++a;++c;}
            }
        }
    }
    if(n>maxSupport)return false;
    room(changes,edits.size());room(entries,1);room(strokes,1);room(amounts,cell->ledger.size());
    entries.push_back({changes.size(),(amounts.size()<<1)|size_t(wedge)});
    changes.insert(changes.end(),edits.begin(),edits.end());
    strokes.push_back(b);
    for(unsigned i=1;i<totals.size();++i)if(double v=cell->ledger[i].volume;v>0) {
        amounts.push_back({totals[i].volume,v,Rock(i)});
        totals[i]=Geology::inventory(Rock(i),totals[i].volume+v);
    }
    CutSupport::publish(active.cover,pending.boxes);
    CutSupport::publish(active.slopes,pending.ramps);
    active.count=n;
    return true;
}

Box Excavation::decode(const Change &change) const {
    auto g=active.frame;
    for(int i=0;i<3;++i) {
        g.hi[i]=g.lo[i]+change.hi[i];
        g.lo[i]+=change.lo[i];
    }
    if(change.inclined())std::swap(g.hi[0],g.lo[0]);
    return g.bounds();
}
bool Excavation::restores(Vec p) const {
    if(entries.empty() || !strokes.back().contains(p))return false;
    bool added=false;
    for(auto c:std::span(changes).subspan(entries.back().changes)) {
        auto piece=decode(c);
        if(!(c.inclined()?CutRamp::contains(piece,p):piece.contains(p)))continue;
        if(!(c.region&inserted))return false;
        added=true;
    }
    return added;
}
bool Excavation::undo() {
    if(entries.empty())return false;
    auto entry=entries.back();
    Pending pending;
    auto n=active.count;
    for(auto c:std::span(changes).subspan(entry.changes)) {
        unsigned k=c.region&~inserted;
        auto &dest=c.inclined()?pending.ramps:pending.boxes;
        auto [it,first]=dest.try_emplace(k);
        auto &boxes=it->second;
        if(first) {
            auto old=lookup(c.inclined()?active.slopes:active.cover,k);
            if(!old.empty())boxes.assign(old.begin(),old.end());
        }
        auto b=decode(c);
        if(c.region&inserted) {
            auto i=std::find(boxes.begin(),boxes.end(),b);
            records::valid(i!=boxes.end());
            *i=boxes.back();boxes.pop_back();--n;
        } else {boxes.push_back(b);++n;}
    }
    for(auto *set:{&pending.boxes,&pending.ramps})
        for(auto &[key,boxes]:*set)std::sort(boxes.begin(),boxes.end(),lessBox);
    for(auto a:std::span(amounts).subspan(entry.start()))
        totals[unsigned(a.rock)]=a.before?Geology::inventory(a.rock,a.before):Inventory{};
    changes.resize(entry.changes);amounts.resize(entry.start());
    entries.pop_back();strokes.pop_back();
    CutSupport::publish(active.cover,pending.boxes);
    CutSupport::publish(active.slopes,pending.ramps);
    active.count=n;
    return true;
}
Strata::Ledger Excavation::receipt(size_t stroke) const {
    auto start=entries.at(stroke).start();
    auto end=stroke+1<entries.size()?entries[stroke+1].start():amounts.size();
    Strata::Ledger result{};
    for(size_t i=start;i<end;++i) {
        auto a=amounts[i];
        result[unsigned(a.rock)]=Geology::inventory(a.rock,a.added);
    }
    return result;
}
size_t Excavation::bytes() const {
    return active.bytes()+storage(strokes)+storage(entries)+storage(changes)+storage(amounts);
}
} // namespace spatial
