#include "strata_space.hpp"

namespace spatial {
namespace {
struct Plane { Vec n,p; };
struct Cutter { Box bounds; std::vector<Plane> planes; };
constexpr size_t pieceLimit=8192;
bool volumeOverlap(Box a,Box b) {
    return volume(intersection(a,b))>0;
}

// Each cutter leaves a disjoint complement. Attribute every outside
// fragment to the first plane it fails, avoiding double-counted corners.
void subtract(std::vector<ConvexSpace> &rock,const Cutter &cut,std::vector<ConvexSpace> &air) {
    for(size_t i=rock.size();i--;) {
        if(!volumeOverlap(rock[i].bounds(),cut.bounds))continue;
        auto inside=rock[i];
        for(auto [n,p]:cut.planes)if(!inside.clip(n,p))break;
        if(inside.faces.empty())continue;
        air.push_back(std::move(inside));
        auto rest=std::move(rock[i]);
        if(i+1<rock.size())rock[i]=std::move(rock.back());
        rock.pop_back();
        for(auto [n,p]:cut.planes) {
            auto outside=rest;
            if(outside.clip(n*-1,p))rock.push_back(std::move(outside));
            if(!rest.clip(n,p))break;
        }
        if(rock.size()+air.size()>pieceLimit)throw SpaceStatus::limit;
    }
}

struct ChartPartition {
    const Strata::Layout &layout;
    SpaceRegion &result;
    std::vector<Cutter> cutters;
    size_t remaining=1'048'576;
    void budget(size_t work=1) {
        if(work>remaining || result.solids.size()+result.free.size()>pieceLimit)throw SpaceStatus::limit;
        remaining-=work;
    }
    void tools(const CutSupport &cuts,bool slope) {
        auto gather=[&](const auto &page) {
            for(Box b:page)if(volumeOverlap(b,result.region)) {
                if(cutters.size()>=pieceLimit)throw SpaceStatus::limit;
                auto &c=cutters.emplace_back(b,std::vector<Plane>{
                    {{-1,0,0},b.lo},{{1,0,0},b.hi},{{0,-1,0},b.lo},{{0,1,0},b.hi},
                    {{0,0,-1},b.lo},{{0,0,1},b.hi}});
                if(slope)cellPlanes(2,[&](Vec n,double){c.planes.push_back({{0,-n.y,-n.x},b.lo});});
            }
        };
        if(slope)cuts.visitRamps(result.region,gather);
        else cuts.visit(result.region,gather);
    }
    void passage(const RockPassage &p,bool open) {
        auto add=[&](double x0,double x1,bool web) {
            auto &section=web?p.cut:p.bore;
            Vec base=p.origin+Vec{0,web?p.sill:0,web?p.offset:0};
            double slope=web?p.grade:0,w=section.halfWidth,h=section.height,dy=std::abs(slope)*w;
            Box b{base+Vec{x0,-dy,-w},base+Vec{x1,h+dy,w}};
            if(!volumeOverlap(b,result.region))return;
            auto &c=cutters.emplace_back(b,std::vector<Plane>{
                {{-1,0,0},b.lo},{{1,0,0},b.hi},{{0,0,-1},b.lo},{{0,0,1},b.hi},
                {{0,-1,slope},base},{{0,1,-slope},base+Vec{0,h,0}}});
            for(auto [k,y]:section.limits) {
                if(k>0 || section.limits.size()>10)throw SpaceStatus::unsupported;
                if(k==0 && y==h)continue;
                for(int sign:{-1,1})c.planes.push_back({{0,1,-slope-sign*k},base+Vec{0,y,0}});
            }
        };
        add(-p.reach,-p.web,false);
        add(p.web,p.reach,false);
        if(open)add(-p.web,p.web,true);
    }
    void splitBeds(ConvexSpace solid,Rock fallback) {
        const auto &beds=layout.beds;
        Vec n{-layout.dipX,1,-layout.dipZ};
        // The first bed extends to the chart bottom even under a dip.
        for(size_t i=1;i<beds.size();++i) {
            budget();
            Vec base{0,beds[i].base,0};
            auto below=solid;
            if(below.clip(n,base))result.solids.push_back({std::move(below),unsigned(beds[i-1].rock)});
            if(!solid.clip(n*-1,base))return;
        }
        result.solids.push_back({std::move(solid),unsigned(beds.empty()?fallback:beds.back().rock)});
    }
    void occupied(ConvexSpace solid,Rock material) {
        std::vector<ConvexSpace> rock;
        rock.push_back(std::move(solid));
        for(auto &cut:cutters) {
            budget(rock.size());
            subtract(rock,cut,result.free);
            if(rock.empty())return;
        }
        for(auto &piece:rock)splitBeds(std::move(piece),material);
    }
    void prism(const Strata::Face &f) {
        budget();
        if(f.part==Strata::ceiling)return;
        bool roof=false,gap=false;
        for(auto id:f.knots) {
            auto &k=layout.nodes[id];
            roof|=k.soffit<k.crest;
            gap|=k.ground<k.soffit;
        }
        // One emitted footprint per stack. Where the roof touches ground
        // throughout, Strata only emits the top. Fold triangles already
        // contain their clipped coordinates and have no roof.
        if(f.part==Strata::top && gap)return;
        auto [a,b,c]=f.triangle;
        auto left=ConvexSpace::box(result.region);
        for(auto [u,v]:{std::pair{a,b},std::pair{b,c},std::pair{c,a}})
            if(!left.clip(cross(v-u,{0,1,0}),u))return;
        auto layer=[&](bool air,Rock material) {
            Vec n=cross(b-a,c-a);
            auto lower=left;
            if(lower.clip(n,a)) {
                if(air)result.free.push_back(std::move(lower));
                else occupied(std::move(lower),material);
            }
            return left.clip(n*-1,a);
        };
        auto heights=[&](double Strata::Knot::*member) {
            a.y=layout.nodes[f.knots[0]].*member;
            b.y=layout.nodes[f.knots[1]].*member;
            c.y=layout.nodes[f.knots[2]].*member;
        };
        // Material belongs to the cell's low XZ corner. On a reversed
        // diagonal that station may be absent from this triangle.
        auto nx=layout.x.size();
        auto column=std::min({f.knots[0]%nx,f.knots[1]%nx,f.knots[2]%nx});
        const auto &root=layout.nodes[f.knots[0]/nx*nx+column];
        if(roof)heights(&Strata::Knot::ground);
        if(!layer(false,root.base))return;
        if(roof) {
            heights(&Strata::Knot::soffit);
            if(gap && !layer(true,Rock::air))return;
            heights(&Strata::Knot::crest);
            if(!layer(false,root.cap))return;
        }
        result.free.push_back(std::move(left));
    }
};
} // namespace

SpaceRegion measureSpace(const Strata &s,Box box,Revision edits,const CutSupport *cuts,
                         const RockPassage *passage,bool open) {
    const auto &l=s.layout();
    SpaceRegion r{};
    r.region=box;
    r.stamp={l.owner,s.revision(),edits};
    auto d=box.hi-box.lo;
    double volume=d.x*d.y*d.z;
    if(!(d.x>0 && d.y>0 && d.z>0 && volume>0 && std::isfinite(volume))) {
        r.status=SpaceStatus::invalid;
        return r;
    }
    if(box.lo.x<l.x.front() || box.hi.x>l.x.back() || box.lo.z<l.z.front() ||
       box.hi.z>l.z.back() || box.lo.y<l.bottom)return r;
    ChartPartition partition{l,r,{}};
    try {
        if(cuts) {
            partition.tools(*cuts,false);
            partition.tools(*cuts,true);
        }
        if(passage)partition.passage(*passage,open);
        s.visitProjected(box.lo,box.hi,[&](auto &f){partition.prism(f);});
        partition.budget();
        r.status=SpaceStatus::known;
        if(!(std::abs(*r.capacity()+*r.occupied()-volume)<=1.e-8*volume))throw SpaceStatus::unsupported;
    } catch(SpaceStatus status) {
        r.status=status;
        r.solids={};
        r.free={};
    }
    return r;
}
} // namespace spatial
