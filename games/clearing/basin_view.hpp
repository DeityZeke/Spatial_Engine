#pragma once
#include "terrain.hpp"
#include "strata_view.hpp"

namespace clearing {
// One contiguous projection for both charts. The +Z side supplies the
// shared row for both full and incremental publication, regardless of
// edit order. The logical inventories and revisions remain separate.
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
        for(bool cut:{false,true}) {
            auto &s=cut?b.passage.cut:b.passage.bore;
            cursor=cut?80:56;
            records::valid(s.limits.size()<=10);
            image[cursor++]=bits(s.halfWidth);
            image[cursor++]=unsigned(s.limits.size());
            for(auto [k,h]:s.limits) {image[cursor++]=bits(k);image[cursor++]=bits(h);}
        }
        image[104]=bits(b.passage.origin.x);image[105]=bits(b.passage.origin.y);image[106]=bits(b.passage.origin.z);
        image[107]=bits(b.passage.reach);image[108]=bits(b.passage.web);
    }
    unsigned seam=header+9*unsigned(a.nodes.size()-nx);
    for(unsigned i=0;i<2;++i)if(t.fullBasin || t.dirtyBasin[i]) {
        auto &s=b.regions[i];
        unsigned start=i?seam:header;
        auto part=std::span(image).subspan(start,9*s.layout().nodes.size());
        // A patch just before the seam must leave its neighbour's
        // normals untouched. Save the three affected records temporarily.
        std::array<uint32_t,27> shared{};
        std::optional<unsigned> offset;
        if(!t.fullBasin && !i && t.dirtyBasin[i].value()/nx+2==a.z.size()) {
            offset=seam+9*(t.dirtyBasin[i].value()%nx-1);
            std::copy_n(image.begin()+*offset,27,shared.begin());
        }
        packChartRegion(s,t.fullBasin?std::nullopt:t.dirtyBasin[i],part,[&](unsigned first,auto range){
            if(!t.fullBasin && (i || start+first<seam))write(start+first,range);
        });
        if(offset)std::copy_n(shared.begin(),27,image.begin()+*offset);
    }
    if(t.fullBasin)write(0,std::span(image));
}
} // namespace clearing
