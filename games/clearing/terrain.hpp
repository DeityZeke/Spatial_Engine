#pragma once
#include "clearing.hpp"
#include "geology.hpp"
#include "terrain_water.hpp"
#include "../../examples/river_reach.hpp"
#include <optional>

namespace clearing {
// Default survey site. The atlas and cache are disposable observations.
// Neither the coarse relief nor the camera assigns occupancy or ownership.
class Terrain {
public:
    static constexpr int side=4000, mapPitch=4, mapSize=side/mapPitch+1;
    static constexpr unsigned mapWords=2*mapSize*mapSize;
    static constexpr int tile=8, span=128, height=192, across=span/tile;
    static constexpr int slab=32, bands=height/slab;
    static constexpr unsigned slabWords=tile*tile*slab/8, slots=across*across;
    static constexpr unsigned pageWords=slabWords*bands+tile*tile;
    static constexpr TerrainWater::Site river{-216,-23,22,16,-211,-16};
    static constexpr TerrainWater::Site lakes{280,258,22,16,292,266,TerrainWater::Receiver{291,267,267}};
    static constexpr unsigned waterWords=river.width*river.depth*8;
    static_assert(reach::site.width*reach::site.depth*8<=waterWords);
    static constexpr unsigned maskStart=mapWords+pageWords*slots, tailWords=pageWords*slots+16+waterWords;
    using Cell=std::array<int,3>;
    struct Target {Cell cell;Rock kind;double metres;};
    struct Page {
        int x{},z{},low{};
        bool ready{};
        unsigned dirty{},changed{};
        std::array<uint32_t,pageWords> words{};
        template<class F> void ranges(F write) const {
            // Merge adjacent dirty slabs, including the height strip on admission.
            for(unsigned i=0;i<=bands;) {
                if(!(changed&(1u<<i))) {++i;continue;}
                auto first=i*slabWords;
                do ++i; while(changed&(1u<<i));
                write(first,std::span(words).subspan(first,std::min(i*slabWords,pageWords)-first));
            }
        }
    };
    // The full-height control uses the same packing and surface data.
    bool reuseVertical=true;
    int diagnostic{};
    Terrain();
    const Geology &world() const {return ground;}
    static std::vector<uint32_t> atlas(const Geology &);
    std::vector<unsigned> prepare(Vec);
    int floorY() const {return low;}
    const Page &page(unsigned i) const {return pages.at(i);}
    Rock resident(Cell) const;
    void visit(Walker &,unsigned landmark);
    void toggleSection(Walker &);
    size_t storageBytes() const {
        return ground.storageBytes()+pages.capacity()*sizeof(Page)+cuts.capacity()*sizeof(Cell)+
               (water?water->storageBytes():0);
    }
    void move(Walker &,double forward,double right,double up,double speed) const;
    std::optional<Target> target(const Walker &) const;
    const char *excavate(const Walker &);
    const char *replace(const Walker &);
    bool section{},exact{},torch=true,follow{};
    // Small, disposable survey of the same cells used for picks.
    std::optional<Terrace> terrace;
    bool inspectRim(const Walker &) const;
    bool atLakes(const Walker &) const;
    bool atReach(const Walker &) const;
    const char *earthworks(const Walker &,reach::Plan);
    bool waterView(const Walker &) const;
    bool paused{},ledger{},waterDirty{true};
    const TerrainWater *liquid() const {return water?&*water:nullptr;}
    const char *pump(double kg,bool south=false);
    void advance(bool single=false);
    save::Bytes checkpoint(const Walker &) const;
    static Terrain restore(records::View,Walker &);
private:
    bool selectLakes{},selectReach{};
    Geology ground;
    std::optional<TerrainWater> water;
    std::vector<Page> pages;
    std::vector<Cell> cuts;
    int low{};
    void invalidate(Cell);
    bool free(Vec) const;
};
}
