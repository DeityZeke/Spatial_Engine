#include "ground_cover.hpp"
#include "terrain.hpp"
#include "riverlands.hpp"
#include <bit>

namespace clearing::flora {
using spatial::records::valid;
using R=spatial::Riverlands;
using namespace spatial::geology_detail;
namespace {
Word bits(double y){return std::bit_cast<Word>(float(y));}

// The top of the occupied cells, in metres relative to the root. A short
// clover or a fallen stick shouldn't keep a metre-high patch active.
struct Bank {
    std::vector<Word> data;
    std::array<double,count*variants> top;
};

// Empty 4³ blocks cost a single directory word. Keep the clipped cells
// of every occupied block together for the same traversal as tree detail.
void append(std::vector<Word> &out,const Model &model,unsigned index) {
    static_assert(width==32 && height==64 && variants==2);
    for(int i=0;i<int(blocks);++i) {
        int first=4*((i%8)+width*((i/8)%8+width*(i/64)));
        std::array<Word,32> packed{};
        Word occupied=0;
        for(int j=0;j<64;++j) {
            Word v=model[first+(j%4)+width*((j/4)%4+width*(j/16))];
            packed[j/2]|=v<<(16*(j%2));
            occupied|=v;
        }
        if(!occupied)continue;
        out[index*blocks+i]=unsigned(out.size());
        out.insert(out.end(),packed.begin(),packed.end());
    }
}


// Reproject the occupied cells of a sculpt into three fixed local planes.
// One nibble per texel, zero for a gap and 1..8 for the material pigment.
// Keep the foremost layer on the positive side of each axis. Both sides
// share this silhouette. The original clipped model remains intact.
void project(std::vector<Word> &data,const Model &m,unsigned model) {
    auto write=[&](unsigned pixel,Cell v){
        unsigned shift=4*(pixel%8);
        Word &w=data[count*variants*blocks+model*sheetWords+pixel/8];
        w=(w&~(15u<<shift))|((1u+(v>>13))<<shift);
    };
    for(unsigned y=0;y<height;++y)for(unsigned z=0;z<width;++z)for(unsigned x=0;x<width;++x)
        if(auto v=m[x+width*(z+width*y)]) {
            write(x+32*y,v);
            write(2048+z+32*y,v);
            write(4096+x+32*z,v);
        }
}

const Bank &bank() {
    static const auto packed=[] {
        Bank b;
        b.data.resize(count*variants*(blocks+sheetWords));
        for(unsigned i=0;i<count*variants;++i) {
            auto model=sculpt(Kind(i/variants),i%variants);
            auto last=std::find_if(model.rbegin(),model.rend(),[](Cell v){return v!=0;});
            valid(last!=model.rend());
            int y=int(last.base()-model.begin()-1)/(width*width);
            b.top[i]=(y+1-2)/64.;
            project(b.data,model,i);
            append(b.data,model,i);
        }
        valid(b.data.size()<=maxEnd-models);
        return b;
    }();
    return packed;
}

// One mesoclimate per two metres. Select individuals independently of page
// admission and visit order, including at negative world coordinates.
struct Site {
    R::Sample region;
    double growth,drift;
    unsigned seed;
    Kind choose(double x,double z,double bed,double slope,unsigned h) const {
        auto pick=double(h&65535u)/65536.;
        auto scatter=double(h>>16)/65536.;
        double stand=std::clamp(.66+.49*growth+.24*drift,.09,1.);
        double fit=(region.area==R::marsh?ramp(.85,.38,slope):ramp(.65,.21,slope))*ramp(223.,138.,bed);
        double above=bed-R::stage(z);
        bool waterside=region.bank()<10.;
        if(waterside && above<=0.) {
            // Only quiet shallow water carries pads. The upper band
            // remains rooted on the actual bed even below the stage.
            if(above< -1.43)return count;
            if(above< -.66)
                return (region.marshPool<0 || region.shore<0) && scatter<.34*stand && drift>-.18?lily:count;
            return scatter<.55+.4*stand?(pick<.54?cattail:reed):count;
        }
        double clump=noise(x,z,1.17,seed+7);
        if(region.area==R::marsh)stand=std::max(stand,.62);
        if(scatter>fit*std::clamp(stand+.39*clump+.17,.02,1.))return count;
        if(waterside && above<2.3)
            return above<.72 && pick<.39?cattail:pick<.67?reed:sedge;
        auto flowers=[&] {
            return drift>.15?lupine:daisy;
        };
        switch(region.area) {
        case R::marsh:
            return pick<.52?sedge:pick<.66?reed:pick<.91?tussock:flowers();
        case R::lake:case R::valley:
            return pick<.4?tussock:pick<.53?scrub:pick<.7?clover:shortgrass;
        case R::oldGrowth:case R::mixed:case R::foothills:case R::wetWood:{
            bool wet=region.area==R::wetWood;
            bool dark=region.area==R::oldGrowth || region.area==R::foothills;
            if(pick<.24+.46*clump+(dark?.04:wet?-.22:0.))
                return growth-.54*clump<-.45?count:litter;
            if(pick<.61+.25*growth-.31*clump)return fern;
            if(clump<-.25 && pick<.86)return scrub;
            return wet?sedge:pick<.82?clover:shortgrass;
        }
        case R::badlands:return pick<.1?scrub:count;
        case R::steppe:return pick<.05 && clump>.1?scrub:pick<.65?shortgrass:pick<.74?tussock:count;
        case R::alpine:case R::uplands:case R::karst:
            return pick<.24?scrub:pick<.53?tussock:pick<.81?shortgrass:count;
        case R::prairie:case R::meadow:
            if(pick<.018+.29*ramp(.16,.72,growth+.56*clump)*(region.area==R::prairie?.21:1.))return flowers();
            if(region.area==R::meadow && pick<.32)return clover;
            if(pick<.53+.43*drift+.23*clump)return tallgrass;
            return pick<.73?tussock:shortgrass;
        default:return count;
        }
    }
};

// Mirror the renderer's four metre station triangles or one metre triangular
// relief. Missing ring slots and the special shaped test sites aren't soil.
struct Ground {
    const Terrain &t;
    double elevation(double x,double z,double &slope) const {
        if(t.eastern({x,0,z})) {
            auto &e=*t.uplands;
            double y=e.top(x,z);
            slope=std::max(std::abs(e.top(x+.25,z)-y),std::abs(e.top(x,z+.25)-y))*4.;
            return y;
        }
        int i=int(std::floor(x-.5)),j=int(std::floor(z-.5));
        auto a=t.preparedElevation(i,j),b=t.preparedElevation(i+1,j);
        auto c=t.preparedElevation(i,j+1),d=t.preparedElevation(i+1,j+1);
        if(!a || !b || !c || !d)return 1000.;
        slope=std::max({std::abs(*a-*b),std::abs(*a-*c),std::abs(*d-*b),std::abs(*d-*c)});
        if(metreSite(t.world(),int(std::floor(x)),int(std::floor(z))))return 1000.;
        return planes(*a,*b,*c,*d,x-i-.5,z-j-.5).height;
    }
};

void plant(Word *dst,int x0,int z0,const Ground &ground,R plan) {
    const auto &top=bank().top;
    double lo=1000.,hi=-1000.;
    auto x=x0+1,z=z0+1;
    auto seed=plan.seed;
    Site site{plan.at(x,z),noise(x,z,7,seed+6),noise(x,z,23,seed+19),seed};
    bool excluded=std::abs(x+96)<68 && std::abs(z-640)<98;
    // Three irregular boundaries on Z and three X boundaries per strip.
    // The middle split never moves far enough for a root to cross a
    // metre ownership edge. A small residual jitter breaks up alignments.
    unsigned splits=dst[34]=hash(x0,z0,seed+127);
    auto edge=[&](int n,int strip) {
        int shift=n==0 || n==4?0:int((splits>>(6*strip+2*(n-1)))&3)*2-3;
        return n*.5+shift/16.;
    };
    for(int j=0;j<16;++j) {
        int i=2*x0+j%4,k=2*z0+j/4;
        auto centre=[&](int n,int strip){return (edge(n,strip)+edge(n+1,strip))*.5;};
        double u=x0+centre(j%4,1+j/4),v=z0+centre(j/4,0);
        auto &root=dst[2+j*2],&info=dst[3+j*2];
        root=info=0;
        if(excluded || std::abs(u)>=1999. || std::abs(v)>=1999.)continue;
        unsigned h=hash(i,k,seed+57);
        unsigned key=mix(h+158);
        // Keep each clump inside its support, but scatter the root
        // within it. The shader contracts its span by the same amount.
        int dx=int((key>>4)&15)-8,dz=int((key>>8)&15)-8;
        u+=dx/160.;v+=dz/160.;
        double slope=0.;
        auto y=ground.elevation(u,v,slope);
        if(y>=223.)continue;
        auto kind=site.choose(u,v,y,slope,h);
        if(kind==count)continue;
        unsigned variant=(key>>3)&1;
        if(kind==lily) {
            y=R::stage(v);
            variant=key%6==0;
        }
        double vigour=.78+.17*site.growth+.15*site.drift+double(key>>24)*.00185;
        double scale=kind==lily?1.:kind==cattail || kind==reed?1.55:kind==scrub?1.3:kind==tallgrass?.86:1.;
        unsigned stretch=unsigned(std::clamp(100*scale*vigour,48.,233.));
        unsigned warmth=unsigned(std::clamp(115.-89*site.drift+52*site.growth+double((key>>11)&63),0.,255.));
        root=bits(y);
        info=unsigned(kind*2+variant+1)|((key&7)<<5)|(stretch<<8)|(warmth<<16)|((key>>4)<<24);
        lo=std::min(lo,y-.04*stretch*.01);
        // Allow for rounding both root and bound to world-space floats.
        hi=std::max(hi,y+top[kind*variants+variant]*stretch*.01+.001);
    }
    dst[0]=bits(lo);dst[1]=bits(hi);
}
} // namespace

const std::vector<Word> &library() {
    return bank().data;
}

std::vector<unsigned> Cover::update(const Terrain &t,spatial::Vec eye,bool stationsChanged) {
    auto &land=t.world();
    valid(land.riverlands() && land.regionSeed());
    bool reset=seed!=land.regionSeed() || revision!=land.revision() || stationsChanged;
    seed=land.regionSeed();
    revision=land.revision();
    // Leave an eight-metre guard in the terrain cache for interpolation.
    constexpr int span=int(across);
    static_assert((span+2)*8==Terrain::span);
    int x0=int(std::floor(eye.x/8))-span/2,z0=int(std::floor(eye.z/8))-span/2;
    if(packet.empty())packet.resize(pages*pageWords);
    std::vector<unsigned> changed;
    for(int j=z0;j<z0+span;++j)for(int i=x0;i<x0+span;++i) {
        unsigned id=slot(i,j);
        if(!reset && origins[id].x==i && origins[id].z==j)continue;
        changed.push_back(id);
        auto dst=packet.data()+id*pageWords;
        float lo=1000,hi=-1000;
        for(int b=0;b<16;++b) {
            plant(dst+patchWords*b,8*i+2*(b%4),8*j+2*(b/4),{t},R{seed});
            lo=std::min(lo,std::bit_cast<float>(dst[patchWords*b]));
            hi=std::max(hi,std::bit_cast<float>(dst[patchWords*b+1]));
        }
        dst[pageWords-2]=bits(lo);dst[pageWords-1]=bits(hi);
        origins[id]={i,j};
    }
    if(!changed.empty() && land.count()) {
        // Avoid leaving floating vegetation above excavations. A deep
        // tunnel need not disturb intact cover at the same horizontal key.
        auto cuts=land.removedCells({{8.*x0,-384.,8.*z0},{8.*(x0+span),560.,8.*(z0+span)}});
        for(auto [x,y,z]:cuts) {
            unsigned id=slot(x>>3,z>>3);
            unsigned b=((x&7)>>1)+4*((z&7)>>1);
            auto p=packet.data()+id*pageWords+patchWords*b+2+4*(x&1)+16*(z&1);
            for(int j:{0,2,8,10})
                if(y+1.7>=std::bit_cast<float>(p[j]))p[j+1]=0;
        }
    }
    std::sort(changed.begin(),changed.end());
    return changed;
}
} // namespace clearing::flora
