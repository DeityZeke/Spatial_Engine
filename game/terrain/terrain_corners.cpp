#include "terrain.hpp"
#include <bit>

namespace clearing {
std::vector<unsigned> Terrain::projectCorners(std::span<const unsigned> changed) {
    std::array<bool,slots> dirty{};
    if(changed.empty())return {};
    if(stencil.empty()) {
        stencil.resize(slots*stencilPage);
    }
    for(unsigned id:changed) {
        unsigned left=id%across? id-1:id+across-1;
        dirty[id]=dirty[left]=dirty[(id+slots-across)%slots]=dirty[(left+slots-across)%slots]=true;
    }
    static_assert(tile==8 && slab==32 && span==128 && height==192);
    // Eight vertical samples per word. Extend the solid immediately
    // below the original relief so its rounded surface stays smooth.
    constexpr int column=height/8;
    std::array<uint32_t,9*9*column> field;
    std::array<unsigned,64> firstAir;
    std::vector<unsigned> out;
    for(unsigned id=0;id<slots;++id)if(dirty[id]) {
        out.push_back(id);
        std::array<float,81> stationY;
        for(unsigned j=0;j<=8;++j)for(unsigned i=0;i<=8;++i) {
            auto src=(((id%16+i/8)&15)+16*((id/16+j/8)&15));
            auto &p=page(src);
            auto bits=field.data()+(j*9+i)*column;
            auto k=(i&7)+8*(j&7);
            stationY[j*9+i]=std::bit_cast<float>(p.words[1536+k]);
            int top=int(std::floor(stationY[j*9+i]+.5f))-1;
            int x=p.x+int(i&7),z=p.z+int(j&7);
            // Exclude the space replaced by the regional charts just as
            // cachedMaterial does at the centre of each metre cell.
            bool basin=hasBasin() && x>=-160 && x< -32 && z>=608 && z<736;
            bool gorge=formation() && x>=-128 && x< -64 && z>=544 && z<608;
            int ceiling=basin?-18:gorge?-12:10000;
            uint32_t extension=0;
            unsigned daylight=0;
            for(int b=0;b<column;++b) {
                int y=low+8*b,r=((y+768)%height)/8;
                auto w=p.words[(r/4)*256+k*4+(r&3)];
                // Codes 0 (air) and 11 (unavailable) clear the bit.
                uint32_t same=w^0xbbbbbbbbU;
                auto occupied=[](uint32_t a){return (a|(a>>1)|(a>>2)|(a>>3))&0x11111111u;};
                uint32_t m=occupied(w)&occupied(same);
                if(m)daylight=8*b+(std::bit_width(m)-1)/4+1;
                if(y>top)m=extension;
                else if(top<y+8) {
                    unsigned shift=4*(top-y);
                    extension=((m>>shift)&1u)*0x11111111u;
                    uint32_t keep=(1u<<shift)-1;
                    m=(m&keep)|(extension&~keep);
                }
                if(top>=ceiling && y+8>ceiling)
                    m &= (1u<<(4*std::max(0,ceiling-y)))-1;
                bits[r]=m;
            }
            if(i<8 && j<8)firstAir[k]=top>=low+height?255u:daylight;
        }
        // Overlap two four-level groups by one level so a single load
        // supplies both horizontal planes, including at the Y ring seam.
        auto dest=stencil.data()+id*stencilPage;
        // Four 4 m squares. Bound both the plane and any rounded lab top.
        // The stencil already includes the required positive-side neighbours.
        std::array<unsigned,4> roof{};
        if(ground.riverlands())for(unsigned q=0;q<4;++q) {
            float high=-1024.f;
            for(unsigned j=0;j<=4;++j)for(unsigned i=0;i<=4;++i)
                high=std::max(high,stationY[4*(q&1)+36*(q>>1)+9*j+i]);
            roof[q]=unsigned(std::clamp(int(std::ceil(2*high))+1025,0,4095));
        }
        for(unsigned k=0;k<64;++k) {
            auto a=field.data()+(k+k/8)*column;
            auto planes=[&](int b) {
                return a[b]|(a[b+column]<<1)|(a[b+9*column]<<2)|(a[b+10*column]<<3);
            };
            uint32_t v=planes(0);
            for(int b=0;b<column;++b) {
                auto next=planes((b+1)%column);
                dest[128*b+k]=v;
                dest[128*b+k+64]=(v>>16)|(next<<16);
                v=next;
            }
            // A lookup consumes at most 20 low bits. Keep the vertical
            // sky threshold here so cuts and page replacement update both.
            dest[k]=(dest[k]&0xffffffu)|(firstAir[k]<<24);
            if(ground.riverlands()) {
                auto &p=page(id);
                bool fixed=metreSite(ground,p.x+int(k%8),p.z+int(k/8));
                dest[k]=(dest[k]&~(1u<<20))|(unsigned(fixed)<<20);
                if(k<4)dest[k+64]=(dest[k+64]&0xfffffu)|(roof[k]<<20);
            }
        }
    }
    return out;
}
} // namespace clearing
