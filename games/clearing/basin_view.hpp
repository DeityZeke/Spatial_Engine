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
    if(t.fullBasin) {
        size_t words=header+nx*nz*9;
        records::valid(words<=Terrain::districtWords && a.beds.size()<=24);
        image.resize(words);
        auto bits=[](double d){return std::bit_cast<uint32_t>(float(d));};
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
        auto bits=[](double d){return std::bit_cast<uint32_t>(float(d));};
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
