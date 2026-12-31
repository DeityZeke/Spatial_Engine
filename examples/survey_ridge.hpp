#pragma once
#include "basin_site.hpp"
#include "shape_inspector.hpp"
#include <type_traits>

namespace formations {
// Experimental branch of the accepted north chart. Keep the live world
// outside the crop, and bind the local record to the actual input planes.
// No modification to the survey generator or its on-disk format.
class SurveyRidge {
    using Chart=spatial::Strata;
    using Pair=std::array<Chart,2>;
    static_assert(std::is_nothrow_move_assignable_v<Pair>);
    using Vec=spatial::Vec;
    static constexpr unsigned tag=0x31475253; // SRG1
public:
    static constexpr double west=-86,east=-81,north=641,south=649;
    static constexpr double split=645,pivot=-82.5,spacing=.25;
    static constexpr unsigned nx=21,nz=17;
    static constexpr ShapeSpec profile{9,0,2,1,4};
    enum class Beds : unsigned { original,inclined };
private:
    // The source is on half-metre stations with the low-low diagonal.
    // Each additional knot is the midpoint of one existing edge. Average
    // both planes separately before choosing the higher floor.
    static Chart::Layout crop(const BasinSite &site,Beds beds,unsigned side) {
        using spatial::records::valid;
        auto &src=site.regions[0].layout();
        valid(site.joined() && src.localFolds && !src.lowerEnvelope && !src.dipX && !src.dipZ);
        Chart::Layout l;
        l.owner=0x53520001+side;
        l.bottom=src.bottom;
        l.beds=src.beds;
        l.openZ=side?1:2;
        l.joinedFloor=true;
        if(beds==Beds::inclined) {
            l.dipX=.125;l.dipZ=.0625;
            for(auto &bed:l.beds)bed.base-=l.dipX*pivot+l.dipZ*split;
        }
        for(unsigned i=0;i<nx;++i)l.x.push_back(west+spacing*i);
        for(unsigned j=0;j<nz;++j)l.z.push_back((side?split:north)+spacing*j);
        auto locate=[](auto &axis,double q) {
            auto first=std::lower_bound(axis.begin(),axis.end(),q);
            spatial::records::valid(first!=axis.end() && *first==q);
            return unsigned(first-axis.begin());
        };
        unsigned x0=locate(src.x,west),z0=locate(src.z,l.z.front());
        auto planes=[&](unsigned i,unsigned j) {
            unsigned x=x0+i/2,z=z0+j/2;
            valid(src.x.at(x)==l.x.at(i) && src.z.at(z)==l.z.at(j));
            unsigned k=x+unsigned(src.x.size())*z;
            auto &n=src.nodes.at(k);
            valid(!src.warped(k) && n.ground==n.crest);
            double d=src.delta(k);
            return std::pair{n.ground+std::min(0.,d),n.ground-std::max(0.,d)};
        };
        for(unsigned j=0;j<nz;++j)for(unsigned i=0;i<nx;++i) {
            auto [a,b]=planes(i-i%2,j-j%2);
            auto [c,d]=planes(i+i%2,j+j%2);
            double left=(a+c)/2.,right=(b+d)/2.,y=std::max(left,right);
            if(left!=right)l.folds.push_back({j*nx+i,left-right});
            auto k=(z0+j/2)*src.x.size()+x0+i/2;
            auto node=src.nodes.at(k);
            node.ground=node.soffit=node.crest=y;
            l.nodes.push_back(node);
        }
        return l;
    }

    Beds beds;
    uint64_t publication;
    spatial::Revision revision;
    Pair owners;
    SurveyRidge(const BasinSite &site,Beds b,Pair pair)
        :beds(b),publication(site.publicationId()),revision(site.regions[0].revision()),
         owners(std::move(pair)) {}
    bool current(const BasinSite &site) const {
        return publication==site.publicationId() && revision==site.regions[0].revision();
    }
    static bool lower(Pair &staged,double x,double z,double depth) {
        if(!(x>west && x<east && z>north && z<south))return false;
        auto i=(x-west)/spacing;
        if(i!=std::floor(i))return false;
        for(unsigned side:{0,1}) {
            if(side?z<split:z>split)continue;
            auto j=(z-(side?split:north))/spacing;
            if(j!=std::floor(j))return false;
            auto &s=staged[side];
            if(!s.dig(s.revision(),unsigned(i)+nx*unsigned(j),Chart::floor,depth))return false;
        }
        return true;
    }
    // Identical net heights could conceal different histories. Require
    // the same ordered operations on every duplicated boundary knot.
    static void checkEdge(const Pair &pair) {
        auto a=pair[0].cuts(),b=pair[1].cuts();
        constexpr unsigned first=nx*(nz-1);
        for(;;) {
            while(!a.empty() && a.front().knot<first)a=a.subspan(1);
            while(!b.empty() && b.front().knot>=nx)b=b.subspan(1);
            if(a.empty() || b.empty())break;
            auto p=a.front(),q=b.front();
            spatial::records::valid(p.knot-first==q.knot && p.value==q.value && p.previous==q.previous);
            a=a.subspan(1);b=b.subspan(1);
        }
        spatial::records::valid(a.empty() && b.empty());
    }
public:
    explicit SurveyRidge(const BasinSite &site,Beds b)
        :SurveyRidge(site,b,{Chart(crop(site,b,0)),Chart(crop(site,b,1))}) {}
    auto &region(unsigned side) const {return owners.at(side);}
    // The world supplies the rest of the column. A missing or changed
    // host must never expose stale geometry as current.
    spatial::Rock materialAt(const auto &terrain,Vec p) const {
        if(!(p.x>=west && p.x<east && p.z>=north && p.z<south &&
             p.y>=owners[0].layout().bottom && p.y<=560))return terrain.materialAt(p);
        auto s=terrain.basin();
        if(!s || !current(*s))return spatial::Rock::unknown;
        return owners[p.z>=split].sample(p);
    }
    bool dig(const BasinSite &site,double x,double z,double depth) {
        if(!current(site))return false;
        auto next=owners;
        if(!lower(next,x,z,depth))return false;
        owners=std::move(next);
        return true;
    }
    // Negative imprint of one Geography tile, with a one-interval fringe
    // returning to surveyed ground. Both owners commit the whole stroke.
    bool imprint(const BasinSite &site) {
        if(!current(site))return false;
        auto next=owners;
        for(unsigned j=0;j<=profile.bands;++j)for(unsigned i=0;i<=profile.bands;++i) {
            double depth=shape_detail::height(profile,1,i,j);
            if(depth && !lower(next,pivot-.5+i*spacing,split-.5+j*spacing,depth))return false;
        }
        owners=std::move(next);
        return true;
    }
    spatial::save::Bytes checkpoint() const {
        spatial::records::Writer w;
        w.put(tag);w.put(unsigned(beds));
        for(auto &s:owners) {
            auto bytes=s.checkpoint();
            w.put(unsigned(bytes.size()));
            w.data.insert(w.data.end(),bytes.begin(),bytes.end());
        }
        spatial::records::seal(w);
        return std::move(w.data);
    }
    static SurveyRidge restore(const BasinSite &site,spatial::records::View bytes) {
        using namespace spatial::records;
        auto r=openChecked(bytes);
        valid(r.get()==tag);
        auto mode=r.get();
        valid(mode<=unsigned(Beds::inclined));
        auto b=Beds(mode);
        auto part=[&](unsigned side){return Chart::restore(crop(site,b,side),r.take(r.get()));};
        Pair pair{part(0),part(1)};
        valid(r.rest.empty());
        checkEdge(pair);
        return SurveyRidge(site,b,std::move(pair));
    }
};
} // namespace formations
