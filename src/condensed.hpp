#pragma once
#include "spatial.hpp"

namespace spatial {
// Persistent, exact, piecewise-constant information over a half-open grid.
// Each channel owns its partition. Values must include all distinctions
// required for merging (e.g. material provenance). No extensive totals here.
enum class Coverage { empty, uniform, mixedSolid, partial, procedural, unavailable, unresolved };
template<class T> class Condensed {
  public:
    struct Value {
        Coverage state=Coverage::empty;
        std::optional<T> payload;
        // Rule or missing-page identity and version belong in the payload.
        bool operator==(const Value &) const=default;
        static Value solid(T v) { return {Coverage::uniform,std::move(v)}; }
    };
    struct Summary {
        Coverage state;
        std::optional<uint64_t> occupied;
        size_t leaves;
    };
  private:
    struct Node;
    using Ref=std::shared_ptr<const Node>;
    struct Node {
        Summary summary;
        Value value;
        int axis=-1;
        Cell plane{};
        Ref lower,upper;
    };
    GridBox extent;
    Cell stride;
    Ref root;
    uint64_t count(GridBox b) const {
        b.bounds();
        for(int a=0;a<3;++a) {
            if(b.lo[a]%stride || b.hi[a]%stride) throw std::invalid_argument("Misaligned field support");
            b.lo[a]/=stride;
            b.hi[a]/=stride;
        }
        return b.count();
    }
    Ref leaf(GridBox b,const Value &v) const {
        std::optional<uint64_t> n;
        if(v.state==Coverage::uniform) n=count(b);
        else if(v.state==Coverage::empty) n=0;
        else if(v.state!=Coverage::procedural && v.state!=Coverage::unavailable)
            throw std::invalid_argument("Summary is not a value");
        if((v.state==Coverage::empty)==v.payload.has_value())
            throw std::invalid_argument("Missing or extraneous field value");
        return std::make_shared<Node>(Node{{v.state,n,1},v,-1,0,{},{}});
    }
    Ref replace(const Ref &at,GridBox b,const GridBox &cut,const Value &v,unsigned depth,size_t &budget) const {
        int axis=at->axis;
        Cell plane=at->plane;
        if(axis<0 && at->value==v) return at;
        bool covered=true;
        for(int a=0;a<3;++a) {
            if(b.hi[a]<=cut.lo[a] || cut.hi[a]<=b.lo[a]) return at;
            covered &= cut.lo[a]<=b.lo[a] && cut.hi[a]>=b.hi[a];
        }
        if(!budget) throw std::length_error("Refinement budget");
        --budget;
        if(covered) return leaf(b,v);
        if(depth>=128) throw std::length_error("Refinement depth");
        // Split only along an axis crossed by a cut face. Prefer the most
        // balanced cut plane, without forcing a split through other axes.
        if(axis<0) {
            Cell best=0;
            for(int a=0;a<3;++a) for(Cell x:{cut.lo[a],cut.hi[a]}) {
                Cell score=std::min(x-b.lo[a],b.hi[a]-x);
                if(score>best) { axis=a; plane=x; best=score; }
            }
        }
        auto l=b,r=b;
        l.hi[axis]=r.lo[axis]=plane;
        auto left=replace(at->lower?at->lower:leaf(l,at->value),l,cut,v,depth+1,budget);
        auto right=replace(at->upper?at->upper:leaf(r,at->value),r,cut,v,depth+1,budget);
        if(left==at->lower && right==at->upper) return at;
        if(left->axis<0 && right->axis<0 && left->value==right->value) return leaf(b,left->value);
        auto &a=left->summary;
        auto &c=right->summary;
        Summary s{Coverage::unresolved,{},a.leaves+c.leaves};
        if(a.occupied && c.occupied) {
            s.occupied=*a.occupied+*c.occupied;
            s.state=*s.occupied==count(b)?Coverage::mixedSolid:Coverage::partial;
        }
        return std::make_shared<Node>(Node{s,{},axis,plane,left,right});
    }
  public:
    Condensed(GridBox b,Cell units,Value initial={}):extent(b),stride(units) {
        if(stride<=0 || stride>limit || (stride&(stride-1))) throw std::invalid_argument("Binary field pitch");
        count(b);
        root=leaf(b,initial);
    }
    Summary summary() const { return root->summary; }
    GridBox support() const { return extent; }
    Value at(std::array<Cell,3> p) const {
        for(int a=0;a<3;++a)
            if(p[a]<extent.lo[a] || p[a]>=extent.hi[a]) throw std::out_of_range("Outside field");
        auto n=root.get();
        while(n->axis>=0) n=(p[n->axis]<n->plane?n->lower:n->upper).get();
        return n->value;
    }
    Condensed painted(GridBox cut,Value value,size_t budget=65536) const {
        count(cut);
        for(int a=0;a<3;++a)
            if(cut.lo[a]<extent.lo[a] || cut.hi[a]>extent.hi[a]) throw std::out_of_range("Outside field");
        Condensed next=*this;
        next.root=replace(root,extent,cut,value,0,budget);
        return next;
    }
    // Clients can stop at any sufficient summary. The optional pointer
    // exposes an exact value only at a leaf.
    template<class Visitor> void visit(Visitor f) const {
        auto walk=[&](auto &self,const Node &n,GridBox b)->void {
            if(!f(b,n.summary,n.axis<0?&n.value:nullptr) || n.axis<0) return;
            auto l=b,r=b;
            l.hi[n.axis]=r.lo[n.axis]=n.plane;
            self(self,*n.lower,l);
            self(self,*n.upper,r);
        };
        walk(walk,*root,extent);
    }
};
} // namespace spatial
