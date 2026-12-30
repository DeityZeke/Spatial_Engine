#pragma once
#include "strata_cell.hpp"

namespace spatial {
// Exact union of aligned voids in one bounded frame. Only pages containing
// a void exist. Each page is a sorted disjoint cover with no pair that can
// be merged across a whole face. Keys are local X, Z, Y in ascending stride.
class CutSupport {
public:
    using Pages=std::map<unsigned,std::vector<Box>>;
    CutSupport(Box domain,Cell page);
    bool contains(Vec p) const;
    const Pages &pages() const {return cover;}
    size_t size() const {return count;}
    size_t bytes() const;
    template<class Visitor> void visit(Box region,Visitor visitPage) const {
        if(cover.empty())return;
        auto lo=indices(region.lo),hi=indices(region.hi);
        for(int i=0;i<3;++i) {
            lo[i]=std::max(0,lo[i]);
            hi[i]=std::min(dimensions[i]-1,hi[i]);
        }
        size_t count=1;
        for(int i=0;i<3;++i) {
            if(lo[i]>hi[i])return;
            count*=size_t(hi[i]-lo[i]+1);
        }
        // Bound work by occupied pages for a long or diagonal path.
        if(cover.size()<count) {
            for(auto &[k,boxes]:cover) {
                int x=k%dimensions[0],row=k/dimensions[0];
                int z=row%dimensions[2],y=row/dimensions[2];
                if(x>=lo[0] && x<=hi[0] && y>=lo[1] && y<=hi[1] && z>=lo[2] && z<=hi[2])visitPage(boxes);
            }
            return;
        }
        for(int y=lo[1];y<=hi[1];++y)for(int z=lo[2];z<=hi[2];++z)for(int x=lo[0];x<=hi[0];++x) {
            auto it=cover.find(key(x,y,z));
            if(it!=cover.end())visitPage(it->second);
        }
    }
private:
    friend class Excavation;
    GridBox frame;
    Cell stride;
    std::array<int,3> dimensions;
    Pages cover;
    size_t count{};
    std::array<int,3> indices(Vec p) const;
    unsigned key(int x,int y,int z) const {return x+dimensions[0]*(z+dimensions[2]*y);}
    GridBox page(int x,int y,int z) const;
    void publish(Pages &,size_t);
};

// One journal per protected Strata support. The caller keeps the substrate
// fixed under all accepted tools. A receipt only accounts for new material.
class Excavation {
    using Pages=CutSupport::Pages;
    struct Change {
        unsigned region; // high bit marks a box added by the stroke
        std::uint16_t lo[3],hi[3]; // engine pitch relative to the domain
    };
    struct Amount {double before,added; Rock rock;};
    struct Entry {size_t changes,amounts;};
    CutSupport active;
    std::vector<Box> strokes;
    std::vector<Change> changes;
    std::vector<Amount> amounts;
    std::vector<Entry> entries;
    Strata::Ledger totals{};
    Box decode(const Change &) const;
    std::optional<StrataCell> plan(const Strata &,Box,bool,Pages *) const;
public:
    Excavation(Box domain,Cell page):active(domain,page){}
    const CutSupport &support() const {return active;}
    const auto &history() const {return strokes;}
    const auto &stock() const {return totals;}
    size_t bytes() const;
    Strata::Ledger receipt(size_t stroke) const;
    bool restores(Vec p) const;
    std::optional<StrataCell> preview(const Strata &s,Box b,bool overlap=true) const {
        return plan(s,b,overlap,nullptr);
    }
    bool cut(const Strata &,Box,bool overlap,size_t maxSupport);
    bool undo();
};
} // namespace spatial
