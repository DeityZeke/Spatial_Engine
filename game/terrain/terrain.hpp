#pragma once
#include "clearing.hpp"
#include "geology.hpp"
#include "strata.hpp"
#include "../../examples/chamber_water.hpp"
#include "terrain_water.hpp"
#include "../../examples/rock_site.hpp"
#include "uplands.hpp"
#include "terrain_air.hpp"
#include "land_skin.hpp"
#include "gallery_air.hpp"
#include "harvest.hpp"
#include "../../examples/terrain_air_site.hpp"
#include "../../examples/river_reach.hpp"
#include <optional>
#include <memory>
#include <future>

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
    static constexpr unsigned maskStart=mapWords+pageWords*slots;
    static constexpr unsigned rockStart=maskStart+16+waterWords, wetRockStart=rockStart+11000;
    static constexpr unsigned strataStart=wetRockStart+260,strataWords=9*12000;
    static constexpr unsigned districtStart=strataStart+strataWords,districtWords=128+9*160*200;
    static constexpr unsigned uplandStart=districtStart+districtWords;
    static constexpr unsigned stencilStart=uplandStart+Uplands::words+Uplands::forkWords+Uplands::deltaWords+Uplands::hollowWords;
    static constexpr unsigned stencilPage=tile*tile*height/4;
    static constexpr unsigned tailWords=stencilStart-mapWords+slots*stencilPage;
    using Cell=std::array<int,3>;
    struct Target {Cell cell;Rock kind;double metres;std::optional<Strata::Pick> shaped{};
        int region=-1;bool passage=false;};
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
    explicit Terrain(bool withStrata=true,bool withBasin=true,
                     formations::BasinSite::Recipe recipe=formations::BasinSite::Recipe::wedge);
    const formations::BasinSite *basin() const {return district?&*district:nullptr;}
    bool hasBasin() const {return district || !archive.empty();}
    bool wallOpen() const {return district?district->open():archivedWall;}
    // The GPU keeps the last published geometry at long range. A local
    // physical query requires admission of the exact saved generation.
    void retireDistantBasin(Vec eye);
    enum class Adjust { narrower,wider,lower,higher,sill,crown };
    const char *adjust(Adjust);
    bool atWall(Vec p) const;
    bool atHollow(Vec p) const {return district && !section && length(p-Vec{-96,-12,709})<10;}
    std::optional<Strata::Pocket> hollowMeasure() const;
    std::optional<formations::BasinCut> aimedCut(const Walker &,const std::optional<Target> &) const;
    formations::BasinCut tool() const {return district && district->open()?district->opening():draft;}
    bool dirtyProfile{};
    bool dirtyChips{};
    unsigned chiselLevel{};
    bool centeredChisel{},sideSlice{},wedgeChisel{};
    bool carve(Box b,bool wedge);
    bool chamberView(Vec p) const {return survey && landmark==53 && nearOutcrop(p);}
    const char *visitChamber(Walker &);
    const formations::ChamberWater *flood() const {return chamberLiquid?&*chamberLiquid:nullptr;}
    const char *charge(double kg,unsigned side=0);
    const char *lowerOutlet();
    void ordinaryTool();
    void centreChamber(Walker &,bool side);
    std::optional<formations::ChamberSurvey> survey;
    int depthSteps=20;
    double stage() const {return formations::Chamber::room.lo.y+depthSteps/16.;}
    double chiselSize() const {return .5/(1u<<chiselLevel);}
    bool nearOutcrop(Vec p) const {
        return district && district->outcrop() && p.x>=-116 && p.x<=-99 && p.z>=619 && p.z<=639;
    }
    std::optional<Box> aimedCell(const Walker &,const std::optional<Target> &) const;
    bool usingChisel(const Walker &w,const std::optional<Target> &hit) const {
        return aimedCell(w,hit).has_value() || (nearOutcrop(w.eye) &&
            (!hit || section || (landmark>=49 && landmark<=53)));
    }
    unsigned lightingStudy{};
    bool basinTour(Vec p) const {return district && (formations::BasinSite::side(p)>=0 ||
        (landmark>=30 && length(p-Vec{-96,0,672})<320));}
    int localRegion(const Walker &w,const std::optional<Target> &hit) const;
    std::vector<uint32_t> basinWords;
    std::array<std::optional<unsigned>,2> dirtyBasin;
    bool fullBasin=true;
    // GEO1 remains the source for the unmodified part of the world.
    const Geology &world() const {return ground;}
    std::span<const Cell> removed() const {return cuts;}
    bool occupies(Vec p,Cell c) const {return parcelAddress(p)==c;}
    void populate(bool regional=false,bool connected=false,unsigned seed=Geology::defaultSeed,bool organic=false,
                  Uplands::Recipe recipe=Uplands::Recipe::authored,
                  Geology::Layout layout=Geology::Layout::classic);
    using Gallery=formations::GalleryAir;
    std::optional<Gallery> gallery;
    bool visitGallery(Walker &);
    bool atGallery(Vec p) const {return gallery && !section && gallery->bounds().contains(p);}
    void visitWest(Walker &,unsigned pose);
    std::optional<Uplands> uplands;
    // Lazily admit the same seeded placements for the game and headless edits.
    std::shared_ptr<const forest::Stand> stand();
    Harvest timber;
    bool chop(unsigned index,unsigned side);
    // Optional local site. Old surveys acquire it on first F6 visit.
    std::optional<examples::RockSite> limestone;
    bool limestonePaused{};
    bool eastern(Vec p) const {return uplands && Uplands::contains(p);}
    bool tarns(Vec p) const {return eastern(p) && Uplands::catchment(p);}
    bool atFork(Vec p) const {
        return uplands && uplands->fork() &&
            ((p.x>=750 && p.x<945 && p.z>=840 && p.z<1130) ||
             (uplands->connected() && Uplands::atDelta(p)));
    }
    static constexpr unsigned forkMark=54+Uplands::regionalPoses;
    void visitFork(Walker &,unsigned pose);
    void visitScenic(Walker &,Geology::View,double clearance=1.75);
    void visitEast(Walker &,unsigned pose);
    const Strata *formation() const {return layers?&*layers:nullptr;}
    Rock materialAt(Vec) const;
    LandSkin skin(double x,double z) const;
    double supportHeight(double x,double z) const;
    bool nearFormation(Vec p) const {return std::max(std::abs(p.x+96),std::abs(p.z-576))<48;}
    bool flatFacets{};
    unsigned landmark{};
    bool strataDirty=true;
    std::optional<unsigned> editedKnot;
    void chartChanged(unsigned knot) {
        // Two changes before a draw use the safe full admission path.
        if(strataDirty)editedKnot.reset();else editedKnot=knot;
        strataDirty=true;
    }
    std::vector<uint32_t> publishedChart;
    static std::vector<uint32_t> atlas(const Geology &);
    std::vector<unsigned> prepare(Vec);
    // Owned by the display, outside the world and its copies. The single
    // job samples an immutable recipe, never a live Terrain or GPU slot.
    struct Stream {
        struct Arrivals { unsigned queued{},used{},missed{},discarded{},pending{}; } arrivals;
        static constexpr unsigned limit=across*2-1;
    private:
        friend class Terrain;
        struct Recipe {
            int extent,depth;
            unsigned seed,region;
            bool organic;
            Geology::Layout layout;
            bool operator==(const Recipe &) const=default;
        };
        struct Strip {
            Recipe recipe;
            int x,z,low,dx,dz;
            bool regional;
            bool operator==(const Strip &) const=default;
        };
        std::optional<Vec> last;
        std::optional<Strip> wanted;
        std::future<std::vector<Page>> job;
        std::vector<Page> ready;
    };
    std::vector<unsigned> prepareMoving(Vec,Stream &);
    int floorY() const {return low;}
    const Page &page(unsigned i) const {return pages.at(i);}
    // Generated elevation at a resident column centre, as published for relief.
    std::optional<float> preparedElevation(int x,int z) const;
    // Disposable occupancy at the eight corners of each interpolation
    // cell. The negative neighbours also depend on a changed page.
    std::vector<uint32_t> stencil;
    std::vector<unsigned> projectCorners(std::span<const unsigned> changed);
    Rock resident(Cell) const;
    void visit(Walker &,unsigned landmark);
    void toggleSection(Walker &);
    size_t storageBytes() const {
        return (district?district->regions[0].storageBytes()+district->regions[1].storageBytes()+
                district->cutBytes()+basinWords.capacity()*4:0)+archive.capacity()+
               ground.storageBytes()+publishedChart.capacity()*4+pages.capacity()*sizeof(Page)+cuts.capacity()*sizeof(Cell)+stencil.capacity()*4+
               (water?water->storageBytes():0)+(air?air->storageBytes():0)+(layers?layers->storageBytes():0)+
               (chamberLiquid?chamberLiquid->storageBytes():0)+(limestone?sizeof(*limestone):0)+(uplands?uplands->storageBytes():0);
    }
    void move(Walker &,double forward,double right,double up,double speed) const;
    Vec renderEye(Vec previous,Vec now,double fraction) const {
        Vec eye=previous+(now-previous)*std::clamp(fraction,0.,1.);
        return follow && free(eye)?eye:now;
    }
    enum class Picking { provider, reuse };
    std::optional<Target> target(const Walker &,Picking=Picking::reuse) const;
    bool localStock(const Walker &,const std::optional<Target> &) const;
    bool touring(Vec p) const {return landmark>=20 && landmark<30 && length(p-Vec{-96,0,576})<245;}
    const char *excavate(const Walker &);
    const char *replace(const Walker &);
    bool section{},exact{},follow{};
    std::optional<Walker> beforeSlice;
    unsigned torch{};
    std::optional<Vec> lantern;
    bool streams=true;
    bool atWind(const Walker &) const;
    const TerrainAir *windField() const {return air?&*air:nullptr;}
    void wind(Vec target);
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
    friend struct WorldImage;
    std::shared_ptr<const forest::Stand> population;
    save::Bytes landscapeRecord(const Walker &) const;

    Rock preparedCell(Cell) const;
    std::optional<Target> skinRay(Vec eye,Vec d,double length,Picking) const;
    Cell parcelAddress(Vec p) const;
    bool selectLakes{},selectReach{};
    Geology ground;
    static void packPage(Page &,const Geology &,int x,int z,int low,bool admit,bool reuse);
    std::vector<unsigned> prepareWindow(Vec,Stream *);
    std::optional<Strata> layers;
    std::optional<formations::BasinSite> district;
    formations::BasinCut draft;
    save::Bytes archive;
    bool archivedWall{};
    mutable std::optional<Strata::Pocket> pocket;
    mutable Revision pocketRevision{};
    void admitBasin();
    std::optional<Strata::Column> profile(Vec p) const;
    std::optional<Target> shapedRay(Vec eye,Vec direction,double reach) const;
    void basinChanged(unsigned region,unsigned knot);
    save::Bytes surveyRecord(const Walker &) const;
    save::Bytes districtRecord(const Walker &) const;
    bool followFormation(Vec previous,Vec &p,int steps) const;
    std::optional<TerrainWater> water;
    std::optional<formations::ChamberWater> chamberLiquid;
    std::optional<TerrainAir> air;
    bool transfer(std::span<const Cell>,bool returning);
    std::vector<Page> pages;
    std::vector<Cell> cuts;
    int low{};
    void invalidate(Cell);
    bool free(Vec) const;
};
}
