#pragma once
#include "strata.hpp"
#include <bit>

namespace clearing {
// Disposable chart for the survey shader. Only positions and strata codes
// determine intersections. Normals respect authored group breaks.
template<class Write>
inline void packChartRegion(const spatial::Strata &s,std::optional<unsigned> edit,
                            std::span<uint32_t> words,Write write,const spatial::Strata *neighbour=nullptr) {
    using namespace spatial;
    const auto &layout=s.layout();
    unsigned nx=unsigned(layout.x.size()),nz=unsigned(layout.z.size());
    records::valid(words.size()==9*layout.nodes.size());
    unsigned x0=0,z0=0,width=nx,depth=nz;
    if(edit) {
        auto x=*edit%nx,z=*edit/nx;
        records::valid(x>0 && x+1<nx && z<nz);
        x0=x-1;z0=z?z-1:0;width=3;depth=std::min(z+2,nz)-z0;
    }
    std::vector<std::array<Vec,3>> normals(width*depth);
    auto accumulate=[&](const Strata::Face &f,int shift) {
        if(!f.group)return;
        auto [a,b,c]=f.triangle;
        auto n=cross(b-a,c-a);
        for(auto knot:f.knots) {
            auto i=unsigned(int(knot)+shift);
            if(i>=layout.nodes.size())continue;
            unsigned x=i%nx-x0,z=i/nx-z0;
            if(x>=width || z>=depth)continue;
            auto &k=layout.nodes[i];
            bool base=f.part==Strata::floor;
            if((base?k.baseGroup:k.capGroup)!=f.group || (layout.beds.empty() && (base?k.base:k.cap)!=f.rock))
                continue;
            unsigned channel=f.part;
            // The original three stations also support the clipped
            // plane beyond its visible edge. Keep separate fans so
            // smoothing never averages across the crease.
            if(f.plane) {
                auto delta=layout.delta(i);
                if(delta && ((delta>0)!=layout.lowerEnvelope)!=(f.plane==1))channel=1;
            }
            auto &sum=normals[x+z*width][channel];
            sum=sum+n;
        }
    };
    // Share the complete incident fan at an open edge. Always accumulate
    // the negative-Z chart first for identical results on either side.
    auto join=[&](bool previous) {
        auto &other=neighbour->layout();
        int shift=previous?-int(other.nodes.size()-nx):int(layout.nodes.size()-nx);
        double seam=previous?layout.z.front():layout.z.back();
        neighbour->visitProjected({layout.x[x0],0,seam},{layout.x[x0+width-1],0,seam},
                                  [&](auto &f){accumulate(f,shift);});
    };
    if(neighbour && !z0 && (layout.openZ&1))join(true);
    for(auto &f:edit?s.patch(*edit):s.surface())accumulate(f,0);
    if(neighbour && z0+depth==nz && (layout.openZ&2))join(false);
    auto bits=[](double x){return std::bit_cast<uint32_t>(float(x));};
    auto snorm=[](double d){return uint32_t(std::lround(d*511.))&1023u;};
    for(unsigned local=0;local<width*depth;++local) {
        unsigned i=(z0+local/width)*nx+x0+local%width;
        auto &k=layout.nodes[i];
        auto w=words.data()+9*i;
        w[0]=bits(layout.stationX(i));
        w[1]=bits(layout.z[i/layout.x.size()]);
        w[2]=bits(k.ground);w[3]=bits(k.soffit);w[4]=bits(k.crest);
        w[5]=unsigned(k.base)|(unsigned(k.cap)<<4)|(k.baseGroup?256u:0u)|(k.capGroup?512u:0u);
        // A roofless composition reuses the two overburden heights.
        // Keep the selected height in word 2 for single-plane triangles.
        if(layout.localFolds && i%nx+1<nx && i/nx+1<nz && layout.foldCell(i)) {
            w[5]|=16384u;
            if(layout.lowerEnvelope)w[5]|=8192u;
        }
        if(double d=layout.delta(i);d || (!layout.localFolds && !layout.folds.empty())) {
            w[3]=bits(k.ground+(layout.lowerEnvelope?std::max(0.,d):std::min(0.,d)));
            w[4]=bits(k.ground-(layout.lowerEnvelope?std::min(0.,d):std::max(0.,d)));
            if(layout.lowerEnvelope)w[5]|=8192u;
        }
        // A row flag selects the sloping-edge search. The root of each
        // affected cell carries its traversal and diagonal flags.
        if(!layout.warp.positions.empty() && i/nx+1<nz &&
           (layout.warp.row(i/nx) || layout.warp.row(i/nx+1))) {
            if(i%nx==0)w[5]|=1024u;
            if(i%nx+1<nx && (layout.warped(i) || layout.warped(i+1) ||
                             layout.warped(i+nx) || layout.warped(i+nx+1)))w[5]|=2048u;
            if(layout.reversed(i))w[5]|=4096u;
        }
        for(unsigned j=0;j<3;++j) {
            auto n=normals[local][j];
            w[6+j]=0;
            if(double mag=length(n)) {
                n=n*(1./mag);
                w[6+j]=snorm(n.x)|(snorm(n.y)<<10)|(snorm(n.z)<<20);
            }
        }
    }
    if(!edit)write(0,words);
    else for(unsigned z=z0;z<z0+depth;++z) {
        auto offset=9*(z*nx+x0);
        write(offset,words.subspan(offset,9*width));
    }
}
inline std::vector<uint32_t> packChart(const spatial::Strata &s) {
    std::vector<uint32_t> words(s.layout().nodes.size()*9);
    packChartRegion(s,{},words,[](unsigned,auto){});
    return words;
}
} // namespace clearing
