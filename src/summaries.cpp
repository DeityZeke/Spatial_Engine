#include "summaries.hpp"

namespace spatial {
namespace {
void valid(bool ok){if(!ok) throw std::invalid_argument("Invalid spatial summary");}
double measure(Box b) {
    Vec v=b.hi-b.lo;
    return v.x*v.y*v.z;
}
bool proper(Box b) {
    for(int d=0;d<3;++d) if(!(b.lo[d]<b.hi[d] && b.lo[d]>=-1e12 && b.hi[d]<=1e12)) return false;
    return true;
}
Box clip(Box a,Box b) {
    return {{std::max(a.lo.x,b.lo.x),std::max(a.lo.y,b.lo.y),std::max(a.lo.z,b.lo.z)},
            {std::min(a.hi.x,b.hi.x),std::min(a.hi.y,b.hi.y),std::min(a.hi.z,b.hi.z)}};
}
Box enclosing(Box a,Box b) {
    return {{std::min(a.lo.x,b.lo.x),std::min(a.lo.y,b.lo.y),std::min(a.lo.z,b.lo.z)},
            {std::max(a.hi.x,b.hi.x),std::max(a.hi.y,b.hi.y),std::max(a.hi.z,b.hi.z)}};
}
using Key=std::array<int64_t,3>;
std::optional<Key> address(Box b,unsigned edge) {
    if(!edge) return {};
    Key k;
    for(int d=0;d<3;++d) {
        k[d]=int64_t(std::floor(b.lo[d]/edge));
        if(b.hi[d]>(k[d]+1)*double(edge)) return {};
    }
    return k;
}
}
Aggregate Aggregate::uniform(Box b,double v,double density) {
    valid(proper(b) && density>0 && std::isfinite(v) && std::isfinite(density));
    double m=measure(b),w=density*m;
    valid(w>0 && std::isfinite(w) && std::isfinite(w*v));
    return {1,m,0,w,v*w,v,v,b};
}
Aggregate Aggregate::unavailable(Box b) {
    valid(proper(b));
    return {0,0,measure(b),0,0,0,0,b};
}
void Aggregate::add(const Aggregate &b) {
    if(b.empty()) return;
    bounds=empty()?b.bounds:enclosing(bounds,b.bounds);
    if(b.records) {
        low=records?std::min(low,b.low):b.low;
        high=records?std::max(high,b.high):b.high;
    }
    records+=b.records; covered+=b.covered; unknown+=b.unknown;
    weight+=b.weight; total+=b.total;
}
struct SparseSummaries::Node {
    using Ptr=std::shared_ptr<const Node>;
    Aggregate sum;
    std::vector<SummaryChange> entries;
    std::map<Key,Ptr> children;
    size_t count=1,storage{},changed=1;
    // Each record lives at the lowest enclosing lattice level. A support
    // straddling a cut stays at this node and is never indexed twice.
    bool intersects(Box b) const {
        // Group bounds can be smaller than their ownership support.
        for(auto &e:entries) if(proper(clip(e.support,b))) return true;
        for(auto &[key,p]:children) if(p->intersects(b)) return true;
        return false;
    }
    static Ptr edit(const Ptr &old,std::span<const SummaryChange> changes,unsigned edge,unsigned base) {
        Node next;
        std::map<Key,std::vector<SummaryChange>> batches;
        if(old) {
            next.children=old->children;
            for(auto &e:old->entries) {
                // Reopen a previously compressed single-record path.
                if(auto k=address(e.support,edge)) batches[*k].push_back(e);
                else next.entries.push_back(e);
            }
        }
        for(auto &c:changes) {
            if(auto k=address(c.support,edge)) {batches[*k].push_back(c);continue;}
            auto it=std::find_if(next.entries.begin(),next.entries.end(),[&](auto &e){return e.support==c.support;});
            if(it!=next.entries.end()) {
                if(c.value.empty()) next.entries.erase(it);
                else *it=c;
            } else if(!c.value.empty()) next.entries.push_back(c);
        }
        for(auto &[k,b]:batches) {
            auto &p=next.children[k];
            p=edit(p,b,edge>base?edge/4:0,base);
            if(!p) next.children.erase(k);
            else next.changed+=p->changed;
        }
        if(next.entries.empty() && next.children.empty()) return {};
        if(next.entries.empty() && next.children.size()==1) {
            auto &only=next.children.begin()->second;
            if(only->entries.size()==1 && only->children.empty()) return only;
        }
        for(size_t i=0;i<next.entries.size();++i) {
            auto b=next.entries[i].support;
            for(size_t j=0;j<i;++j) valid(!proper(clip(b,next.entries[j].support)));
            for(auto &[key,p]:next.children) valid(!p->intersects(b));
        }
        next.storage=sizeof(Node)+sizeof(SummaryChange)*next.entries.capacity();
        for(auto &e:next.entries) next.sum.add(e.value);
        for(auto &[key,p]:next.children) {
            next.sum.add(p->sum);
            next.storage+=p->storage+sizeof(key)+sizeof(p);
            next.count+=p->count;
        }
        valid(std::isfinite(next.sum.total) && std::isfinite(next.sum.weight));
        return std::make_shared<Node>(std::move(next));
    }
    void visit(Box q,const Clip &detail,SummaryResult &r) const {
        auto hit=clip(q,sum.bounds);
        if(!proper(hit)) return;
        ++r.visited;
        if(hit==sum.bounds) {r.value.add(sum);++r.cached;return;}
        for(auto &e:entries) {
            Box part=clip(q,e.support);
            if(!proper(part)) continue;
            if(part==e.support) {r.value.add(e.value);++r.cached;continue;}
            ++r.clipped;
            if(e.detailed) r.value.add(detail?detail(e.support,part):Aggregate::unavailable(part));
            else if(e.value.unknown) r.value.add(Aggregate::unavailable(part));
            else r.value.add(Aggregate::uniform(part,e.value.low,e.value.weight/e.value.covered));
        }
        for(auto &[key,p]:children) p->visit(q,detail,r);
    }
};
SparseSummaries::SparseSummaries(unsigned m):pitchMetres(m) {
    valid(m && m<=1024 && !(m&(m-1)));
}
void SparseSummaries::publish(std::span<const SummaryChange> changes) {
    std::map<std::array<double,6>,bool> seen;
    for(auto &c:changes) {
        auto [l,h]=c.support;
        valid(proper(c.support) && seen.emplace(std::array{l.x,l.y,l.z,h.x,h.y,h.z},true).second);
        auto &v=c.value;
        if(v.empty()) continue;
        valid(proper(v.bounds) && clip(c.support,v.bounds)==v.bounds &&
              v.unknown>=0 && v.covered>=0 && v.covered+v.unknown<=measure(c.support) &&
              (!v.records || (v.covered>0 && v.weight>0 && std::isfinite(v.low) && std::isfinite(v.high) && v.low<=v.high)));
        if(!c.detailed) valid(v.bounds==c.support && (v.unknown? v==Aggregate::unavailable(c.support):
            v.records==1 && v.low==v.high && v.covered==measure(c.support) && v.total==v.weight*v.low));
    }
    if(!changes.empty()) root=Node::edit(root,changes,16*pitchMetres,pitchMetres);
    lastChanged=changes.empty() || !root?0:root->changed;
    ++version;
}
SummaryResult SparseSummaries::query(Box box,const Clip &detail) const {
    valid(proper(box));
    SummaryResult r{{},version};
    if(root) root->visit(box,detail,r);
    return r;
}
Aggregate SparseSummaries::all() const {return root?root->sum:Aggregate{};}
size_t SparseSummaries::nodes() const {return root?root->count:0;}
size_t SparseSummaries::bytes() const {return root?root->storage:0;}
size_t SparseSummaries::updated() const {return lastChanged;}
std::optional<SummaryChange> SparseSummaries::find(Vec p) const {
    for(int d=0;d<3;++d) valid(p[d]>=-1e12 && p[d]<1e12);
    unsigned edge=16*pitchMetres;
    auto node=root.get();
    while(node) {
        for(auto &e:node->entries) if(e.support.contains(p)) return e;
        if(!edge) break;
        Key k;
        for(int d=0;d<3;++d) k[d]=int64_t(std::floor(p[d]/edge));
        auto i=node->children.find(k);
        if(i==node->children.end()) break;
        node=i->second.get();
        edge=edge==pitchMetres?0:edge/4;
    }
    return {};
}
std::optional<SparseScalar::Region> SparseScalar::at(Vec p) const {
    auto e=index.find(p);
    if(!e) return {};
    auto &v=e->value;
    if(v.unknown) return Region{e->support,{}};
    return Region{e->support,Value{v.low,v.weight/v.covered}};
}
void SparseScalar::edit(std::span<const Box> remove,std::span<const Region> put) {
    std::vector<SummaryChange> changes;
    changes.reserve(remove.size()+put.size());
    for(auto box:remove) changes.push_back({box,{}});
    for(auto &[box,v]:put)
        changes.push_back({box,v?Aggregate::uniform(box,v->scalar,v->weightPerMetre3):Aggregate::unavailable(box)});
    index.publish(changes);
}
} // namespace spatial
