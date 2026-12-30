#pragma once
#include "terrain.hpp"
#include "strata_view.hpp"

namespace clearing {
// One contiguous projection. Both sides calculate the same shared
// normal fan. The logical inventories and revisions remain separate.
template<class Write> void packBasin(Terrain &t,Write write) {
    auto &b=*t.basin();
    auto &a=b.regions[0].layout(),&c=b.regions[1].layout();
    unsigned nx=unsigned(a.x.size()),nz=unsigned(a.z.size()+c.z.size()-1);
    auto &image=t.basinWords;
    constexpr unsigned header=128;
    unsigned startCuts=header+nx*nz*9;
    auto bits=[](double d){return std::bit_cast<uint32_t>(float(d));};
    if(t.fullBasin || t.dirtyChips) {
        // Project current disjoint support only. Undo and persistence own
        // the stroke history. Keep this wire layout in sync with chisel.glsl.
        const auto &blocks=b.support();
        const auto &ramps=b.voids().ramps();
        unsigned count=unsigned(b.supportCount());
        auto directory=startCuts+4*count;
        // Upper bound. A page with both forms only needs one directory entry.
        size_t size=directory+(count>32?4+blocks.size()+ramps.size():0);
        records::valid(size<=Terrain::districtWords);
        image.resize(size);
        std::fill_n(image.begin()+112,8,0u);
        if(count) {
            image[112]=count;image[113]=startCuts;
            constexpr auto patch=formations::Outcrop::bounds;
            if(count>32) {
                for(int axis=0;axis<3;++axis)image[directory++]=bits(patch.lo[axis]);
                ++directory;
            }
            auto cursor=startCuts;
            std::array lo{patch.hi.x,patch.hi.y,patch.hi.z},hi{patch.lo.x,patch.lo.y,patch.lo.z};
            auto pack=[&](const auto &boxes,bool slope) {
                for(auto box:boxes) {
                    unsigned extent=unsigned(slope)<<21;
                    for(int i=0;i<3;++i) {
                        image[cursor++]=bits(box.lo[i]);
                        extent|=unsigned((box.hi[i]-box.lo[i])/formations::Outcrop::fine)<<(7*i);
                        lo[i]=std::min(lo[i],box.lo[i]);
                        hi[i]=std::max(hi[i],box.hi[i]);
                    }
                    image[cursor++]=extent;
                }
            };
            // Merge the two sorted key streams without an auxiliary index.
            auto flat=blocks.begin(),ramp=ramps.begin();
            auto firstPage=directory;
            while(flat!=blocks.end() || ramp!=ramps.end()) {
                unsigned key=std::min(flat==blocks.end()?UINT32_MAX:flat->first,
                                      ramp==ramps.end()?UINT32_MAX:ramp->first);
                if(count>32)image[directory++]=(key<<16)|((cursor-startCuts)/4);
                if(flat!=blocks.end() && flat->first==key)pack((flat++)->second,false);
                if(ramp!=ramps.end() && ramp->first==key)pack((ramp++)->second,true);
            }
            if(count>32)image[firstPage-1]=directory-firstPage;
            records::valid(cursor==startCuts+4*count && directory<=size);
            image.resize(directory);
            for(int i=0;i<3;++i){image[114+i]=bits(lo[i]);image[117+i]=bits(hi[i]);}
        }
        if(!t.fullBasin) {
            write(112,std::span(image).subspan(112,8));
            if(count)write(startCuts,std::span(image).subspan(startCuts));
        }
    }
    if(t.fullBasin) {
        records::valid(a.beds.size()<=24);
        image[0]=nx;image[1]=nz;image[2]=unsigned(a.beds.size());
        unsigned cursor=4;
        for(auto bed:a.beds) {
            image[cursor++]=bits(bed.base);
            image[cursor++]=unsigned(bed.rock);
        }
        image[104]=bits(b.passage.origin.x);image[105]=bits(b.passage.origin.y);image[106]=bits(b.passage.origin.z);
        image[107]=bits(b.passage.reach);image[108]=bits(b.passage.web);
    }
    if(t.fullBasin || t.dirtyProfile) {
        auto plan=t.tool();
        auto profile=plan.section();
        std::fill_n(image.begin()+80,24,0u);
        for(bool cut:{false,true}) {
            auto &s=cut?profile:b.passage.bore;
            unsigned cursor=cut?80:56;
            records::valid(s.limits.size()<=10);
            image[cursor++]=bits(s.halfWidth);
            image[cursor++]=unsigned(s.limits.size());
            for(auto [k,h]:s.limits) {image[cursor++]=bits(k);image[cursor++]=bits(h);}
        }
        image[109]=bits(plan.offset());image[110]=bits(plan.sill());image[111]=bits(plan.grade());
        if(!t.fullBasin)write(80,std::span(image).subspan(80,32));
    }
    unsigned seam=header+9*unsigned(a.nodes.size()-nx);
    for(unsigned i=0;i<2;++i)if(t.fullBasin || t.dirtyBasin[i]) {
        auto &s=b.regions[i];
        unsigned start=i?seam:header;
        auto part=std::span(image).subspan(start,9*s.layout().nodes.size());
        packChartRegion(s,t.fullBasin?std::nullopt:t.dirtyBasin[i],part,[&](unsigned first,auto range){
            if(!t.fullBasin)write(start+first,range);
        },&b.regions[1-i]);
    }
    if(t.fullBasin)write(0,std::span(image));
}
} // namespace clearing
