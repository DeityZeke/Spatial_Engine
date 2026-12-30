#include "excavation.hpp"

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
void join(std::vector<Box> &boxes,Box b) {
    for(size_t i=0;i<boxes.size();) {
        Box a=boxes[i];
        bool merged=false;
        for(int k=0;k<3;++k) {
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
    if(cover.empty() || !frame.bounds().contains(p))return false;
    auto [x,y,z]=indices(p);
    auto it=cover.find(key(x,y,z));
    if(it!=cover.end())for(auto b:it->second)if(b.contains(p))return true;
    return false;
}
size_t CutSupport::bytes() const {
    size_t total=cover.size()*sizeof(Pages::value_type);
    for(auto &[key,boxes]:cover)total+=storage(boxes);
    return total;
}
void CutSupport::publish(Pages &pending,size_t n) {
    // Replacement vectors and new map nodes are allocated before commit.
    while(!pending.empty()) {
        auto node=pending.extract(pending.begin());
        cover.erase(node.key());
        if(!node.mapped().empty())cover.insert(std::move(node));
    }
    count=n;
}

std::optional<StrataCell> Excavation::plan(const Strata &s,Box b,bool overlap,Pages *pending) const {
    auto domain=active.frame.bounds();
    for(int i=0;i<3;++i)if(!(domain.lo[i]<=b.lo[i] && b.lo[i]<b.hi[i] && b.hi[i]<=domain.hi[i]))return {};
    auto tool=grid(b);
    for(int i=0;i<3;++i)if(tool.lo[i]>=tool.hi[i])return {};
    if(tool.bounds()!=b)return {};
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
        auto it=active.cover.find(k);
        std::span<const Box> old;
        if(it!=active.cover.end())old=it->second;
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
            for(unsigned i=1;i<result.ledger.size();++i)result.ledger[i].volume+=cell->ledger[i].volume;
            result.pieces.insert(result.pieces.end(),cell->pieces.begin(),cell->pieces.end());
        }
        if(pending) {
            // Keep the tool intact across swallowed fragments, even when
            // it spans several previously excavated islands.
            join(kept,part.bounds());
            for(auto f:fragments)join(kept,f);
            std::sort(kept.begin(),kept.end(),lessBox);
            pending->emplace(k,std::move(kept));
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

bool Excavation::cut(const Strata &s,Box b,bool overlap,size_t maxSupport) {
    Pages pending;
    auto cell=plan(s,b,overlap,&pending);
    if(!cell)return false;
    size_t n=active.count;
    std::vector<Change> edits;
    auto record=[&](unsigned k,Box box) {
        Change c{k,{},{}};
        auto g=grid(box);
        for(int i=0;i<3;++i) {
            c.lo[i]=uint16_t(g.lo[i]-active.frame.lo[i]);
            c.hi[i]=uint16_t(g.hi[i]-active.frame.lo[i]);
        }
        edits.push_back(c);
    };
    for(auto &[key,now]:pending) {
        auto it=active.cover.find(key);
        std::span<const Box> old;
        if(it!=active.cover.end())old=it->second;
        n=n-old.size()+now.size();
        size_t a=0,c=0;
        while(a<old.size() || c<now.size()) {
            if(a==old.size() || (c<now.size() && lessBox(now[c],old[a])))record(key|inserted,now[c++]);
            else if(c==now.size() || lessBox(old[a],now[c]))record(key,old[a++]);
            else {++a;++c;}
        }
    }
    if(n>maxSupport)return false;
    room(changes,edits.size());room(entries,1);room(strokes,1);room(amounts,cell->ledger.size());
    entries.push_back({changes.size(),amounts.size()});
    changes.insert(changes.end(),edits.begin(),edits.end());
    strokes.push_back(b);
    for(unsigned i=1;i<totals.size();++i)if(double v=cell->ledger[i].volume;v>0) {
        amounts.push_back({totals[i].volume,v,Rock(i)});
        totals[i]=Geology::inventory(Rock(i),totals[i].volume+v);
    }
    active.publish(pending,n);
    return true;
}

Box Excavation::decode(const Change &change) const {
    auto g=active.frame;
    for(int i=0;i<3;++i) {
        g.hi[i]=g.lo[i]+change.hi[i];
        g.lo[i]+=change.lo[i];
    }
    return g.bounds();
}
bool Excavation::restores(Vec p) const {
    if(entries.empty() || !strokes.back().contains(p))return false;
    bool added=false;
    for(auto c:std::span(changes).subspan(entries.back().changes))if(decode(c).contains(p)) {
        if(!(c.region&inserted))return false;
        added=true;
    }
    return added;
}
bool Excavation::undo() {
    if(entries.empty())return false;
    auto entry=entries.back();
    Pages pending;
    auto n=active.count;
    for(auto c:std::span(changes).subspan(entry.changes)) {
        unsigned k=c.region&~inserted;
        auto [it,first]=pending.try_emplace(k);
        auto &boxes=it->second;
        if(first)boxes=active.cover.at(k);
        auto b=decode(c);
        if(c.region&inserted) {
            auto i=std::find(boxes.begin(),boxes.end(),b);
            records::valid(i!=boxes.end());
            *i=boxes.back();boxes.pop_back();--n;
        } else {boxes.push_back(b);++n;}
    }
    for(auto &[key,boxes]:pending)std::sort(boxes.begin(),boxes.end(),lessBox);
    for(auto a:std::span(amounts).subspan(entry.amounts))
        totals[unsigned(a.rock)]=a.before?Geology::inventory(a.rock,a.before):Inventory{};
    changes.resize(entry.changes);amounts.resize(entry.amounts);
    entries.pop_back();strokes.pop_back();
    active.publish(pending,n);
    return true;
}
Strata::Ledger Excavation::receipt(size_t stroke) const {
    auto start=entries.at(stroke).amounts;
    auto end=stroke+1<entries.size()?entries[stroke+1].amounts:amounts.size();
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
