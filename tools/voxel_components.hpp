#pragma once
#include "voxel_mesh.hpp"
#include "cell_shapes.hpp"

// A reusable baked part is a snapshot of an admitted full MVX definition.
// Its source cell coordinates are rebased to the lower occupied cell.
// Placement does not grant stock or retain references in the destination.
namespace voxel {
struct Placement {
    Key lower{};
    unsigned orientation{};
    bool mirrorX{};
    unsigned copies=1;
    Key step{};
    unsigned tint{}; // 0 keeps original material slots
};
struct ComponentEdit {
    Key p;
    unsigned before,after,priorFinish{},nextFinish{};
    bool operator==(const ComponentEdit &) const=default;
};

class Component {
    using Axes=std::array<int,3>;
    struct Cell {Key p; unsigned word;};
    std::vector<Cell> cells;
    std::map<Key,unsigned> finishes;
    unsigned pitch{};
    Key lo{256,256,256},hi{-256,-256,-256};
    std::vector<unsigned> colors;
    std::vector<std::string> labels;

    static void check(bool valid,const char *message) {
        if(!valid)throw std::invalid_argument(message);
    }
    static const Axes &axes(unsigned orientation) {
        static const auto rotations=[]{
            std::array<Axes,24> table{};
            for(int x=-3;x<=3;++x)for(int y=-3;y<=3;++y) {
                int u=std::abs(x),v=std::abs(y);
                if(!u || !v || u==v)continue;
                int z=(6-u-v)*(u%3+1==v?1:-1)*(x*y>0?1:-1);
                table.at(clearing::inspection::oriented(0,x,y)>>20)={x,y,z};
            }
            return table;
        }();
        return rotations.at(orientation);
    }
    static int map(const Axes &a,int axis) {return axis>0?a[axis-1]:-a[-axis-1];}

    // A reflected basis cannot be encoded by an MVX rotation. Find a
    // second reflection that preserves all the canonical clipping planes,
    // then compose the two. An asymmetric future template can opt out.
    static const Axes &symmetry(unsigned shape) {
        static const auto table=[] {
            std::array<Axes,clearing::authored::shapeNames.size()> result{};
            using Plane=std::pair<Vec,double>;
            for(unsigned id=0;id<result.size();++id) {
                std::vector<Plane> cuts;
                spatial::cellPlanes(id,[&](Vec normal,double h){cuts.emplace_back(normal,h);});
                for(unsigned r=0;r<24;++r) {
                    auto b=axes(r);b[2]*=-1;
                    auto equal=[&](const Plane &a,const Plane &other) {
                        std::array<double,3> reflected{};
                        for(int i=0;i<3;++i)reflected[std::abs(b[i])-1]=(b[i]<0?-1:1)*a.first[i];
                        return a.second==other.second &&
                            length(Vec{reflected[0],reflected[1],reflected[2]}-other.first)<1.e-12;
                    };
                    if(std::ranges::all_of(cuts,[&](auto &p){
                        return std::ranges::any_of(cuts,[&](auto &q){return equal(p,q);});
                    })) {result[id]=b;break;}
                }
            }
            return result;
        }();
        const auto &s=table.at(shape);
        check(s[0]!=0,"This part contains a shape without a supported mirror.");
        return s;
    }
    static unsigned reorient(unsigned word,const Axes &basis,bool mirror) {
        auto id=(word>>12)&255;
        auto a=axes(word>>20);
        if(mirror) {
            auto &s=symmetry(id);
            a={map(a,s[0]),map(a,s[1]),map(a,s[2])};
        }
        return clearing::inspection::oriented(id,map(basis,a[0]),map(basis,a[1]));
    }
public:
    static constexpr unsigned maxEdits=131072;
    explicit Component(const Object &part):finishes(part.finish),pitch(part.scale),colors(part.palette),labels(part.labels) {
        part.validateFinish();
        check(part.cells>0 && part.cells<=maxEdits,"Choose a part with 1 to 131072 occupied cells.");
        check(colors.size()==labels.size() && colors.size()<=25 && (pitch==128 || pitch==256),
              "Invalid part palette or pitch.");
        for(auto &[k,b]:part.chunks)for(auto v:k)check(v>=-16 && v<16,"Part outside the editable region.");
        cells.reserve(part.cells);
        part.each([&](Key p,unsigned w) {
            auto slot=w&4095;
            check(slot && slot<colors.size() && ((w>>12)&255)<clearing::authored::shapeNames.size() &&
                  (w>>20)<24 && cells.size()<part.cells,"Invalid part cell.");
            for(int i=0;i<3;++i){lo[i]=std::min(lo[i],p[i]);hi[i]=std::max(hi[i],p[i]);}
            cells.push_back({p,w});
        });
        check(cells.size()==part.cells,"Invalid part count.");
    }
    unsigned scale() const {return pitch;}
    unsigned count() const {return unsigned(cells.size());}
    size_t cellBytes() const {return cells.capacity()*sizeof(Cell);}
    Key extent(const Placement &placement) const {
        check(placement.orientation<24,"Unsupported part rotation.");
        auto &basis=axes(placement.orientation);
        check(placement.copies && placement.copies<=64,"Repeat 1 to 64 times.");
        check(count()*placement.copies<=maxEdits,"Reduce repeat count to fit 131072 occupied cells.");
        check(placement.copies==1 || placement.step!=Key{},"Repeats need a nonzero XYZ step.");
        Key size;
        for(int i=0;i<3;++i)size[std::abs(basis[i])-1]=hi[i]-lo[i]+1;
        for(int i=0;i<3;++i) {
            check(placement.step[i]>=0 && placement.step[i]<=511,"Step XYZ must be 0 to 511.");
            size[i]+=placement.step[i]*int(placement.copies-1);
            check(size[i]<=512,"Repeated part exceeds editable region.");
        }
        return size;
    }
    // Validate the complete group against the same immutable destination.
    // The editor consumes these records directly in its undo transaction.
    template<class Changes=std::vector<ComponentEdit>>
    Changes place(const Object &target,const Placement &p) const {
        check(target.scale==pitch,"Part pitch differs. Select a matching pitch on an empty model.");
        check(p.tint<target.palette.size(),"Unknown tint material.");
        auto size=extent(p);
        for(int i=0;i<3;++i)check(p.lower[i]>=-256 && p.lower[i]<=256-size[i],"Part outside cell range -256 to 255.");
        auto basis=axes(p.orientation);
        if(p.mirrorX)basis[0]*=-1;
        std::array<unsigned,clearing::authored::shapeNames.size()*24> rotations{};
        std::array<bool,25> matched{};
        Changes edits;
        edits.reserve(count()*p.copies);
        for(auto &[key,word]:cells) {
            auto slot=word&4095;
            if(!p.tint && !matched[slot]) {
                check(slot<target.palette.size() && slot<target.labels.size() &&
                      target.palette[slot]==colors[slot] && target.labels[slot]==labels[slot],
                      "Part palette differs. Choose Tint to use one current material.");
                matched[slot]=true;
            }
            auto &rotation=rotations[((word>>12)&255)*24+(word>>20)];
            if(!rotation)rotation=reorient(word,basis,p.mirrorX)|1u;
            unsigned add=(rotation&~1u)|(p.tint?p.tint:slot);
            Key dest=p.lower;
            for(int i=0;i<3;++i)dest[std::abs(basis[i])-1]+=basis[i]<0?hi[i]-key[i]:key[i]-lo[i];
            for(unsigned copy=0;copy<p.copies;++copy) {
                check(!target.at(dest),"Part overlaps the model. Move the lower corner.");
                unsigned finish=0;
                if(auto it=finishes.find(key);it!=finishes.end()) {
                    auto f=clearing::authored::Finish::read(it->second);
                    // Reflect/rotate the cylinder centre relative to this
                    // cell centre, then translate with the baked placement.
                    Key centre{};
                    for(int k=1;k<=2;++k) {
                        int i=(f.axis+k)%3,dir=basis[i],j=std::abs(dir)-1;
                        centre[j]=2*dest[j]+1+(dir>0?1:-1)*((k==1?f.u:f.v)-2*key[i]-1);
                    }
                    f.axis=std::abs(basis[f.axis])-1;
                    f.u=centre[(f.axis+1)%3];f.v=centre[(f.axis+2)%3];
                    if(f.face<6) {
                        int dir=basis[f.face/2]*(f.face%2?1:-1);
                        f.face=2*(std::abs(dir)-1)+(dir>0);
                    }
                    finish=f.pack();
                }
                edits.push_back({dest,0,add,0,finish});
                for(int i=0;i<3;++i)dest[i]+=p.step[i];
            }
        }
        // If one axis advances by at least the transformed part width,
        // all copies are disjoint. Otherwise compare actual occupied cells
        // so interlocking parts may still use overlapping bounds.
        bool separated=p.copies==1;
        for(int i=0;i<3;++i)separated|=int(p.copies)*p.step[i]>=size[i];
        if(!separated) {
            std::ranges::sort(edits,[](auto &a,auto &b){return a.p<b.p;});
            auto overlap=std::adjacent_find(edits.begin(),edits.end(),[](auto &a,auto &b){return a.p==b.p;});
            check(overlap==edits.end(),"Repeated parts overlap. Increase the XYZ step.");
        }
        return edits;
    }
};
} // namespace voxel
