#pragma once
#include <algorithm>
#include <bit>
#include <cstdint>
#include <memory>
#include <span>
#include <stdexcept>
#include <utility>

namespace spatial {
// Single-writer value. Copy for an immutable reader snapshot. Like geometry
// publication, changed paths are staged and untouched branches shared. Split
// only at differing key bits, so an isolated key needs just one node.
template<class T> class PageStore {
  public:
    using Key=std::uint32_t;
    using Value=std::shared_ptr<const T>;
    struct Edit { Key key; Value value; }; // empty value retires this key
  private:
    struct Node;
    using Ptr=std::shared_ptr<const Node>;
    struct Node {
        Key first,last;
        size_t count;
        Ptr low,high;
        Value value;
        Node(Key k,Value v):first(k),last(k),count(1),value(std::move(v)) {}
        Node(Ptr a,Ptr b):first(a->first),last(b->last),count(a->count+b->count),
                          low(std::move(a)),high(std::move(b)) {}
    };
    Ptr root;
    static Ptr change(const Ptr &old,std::span<const Edit> edits) {
        if(edits.empty()) return old;
        Key lo=edits.front().key,hi=edits.back().key;
        if(old) {lo=std::min(lo,old->first);hi=std::max(hi,old->last);}
        if(lo==hi) {
            auto &v=edits.front().value;
            if(old && v==old->value) return old;
            return v?std::make_shared<Node>(lo,v):Ptr{};
        }
        Key bit=std::bit_floor(lo^hi);
        auto mid=std::partition_point(edits.begin(),edits.end(),[&](auto &e){return !(e.key&bit);});
        auto n=size_t(mid-edits.begin());
        Ptr a,b;
        if(old) {
            if((old->first^old->last)&bit) {a=old->low;b=old->high;}
            else if(old->first&bit) b=old;
            else a=old;
        }
        a=change(a,edits.first(n));
        b=change(b,edits.subspan(n));
        if(!a || !b) return a?a:b;
        if(old && old->low==a && old->high==b) return old;
        return std::make_shared<Node>(std::move(a),std::move(b));
    }
  public:
    size_t size() const {return root?root->count:0;}
    size_t indexBytes() const {return root?(2*size()-1)*sizeof(Node):0;}
    Value find(Key k) const {
        auto p=root.get();
        while(p && !p->value) p=(k<p->high->first?p->low:p->high).get();
        return p && p->first==k?p->value:Value{};
    }
    void publish(std::span<const Edit> edits) {
        for(size_t i=1;i<edits.size();++i) if(edits[i-1].key>=edits[i].key)
            throw std::invalid_argument("Page keys must be strictly increasing");
        root=change(root,edits);
    }
    template<class F> void each(F visit) const {
        auto walk=[&](auto &self,const Node &n)->void {
            if(n.value) visit(n.first,*n.value);
            else {self(self,*n.low);self(self,*n.high);}
        };
        auto snapshot=root;
        if(snapshot) walk(walk,*snapshot);
    }
};
} // namespace spatial
