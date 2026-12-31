#pragma once
#include "geology.hpp"

namespace formations {
// A seed and a generation version own this initial surface. The game
// applies edits separately. Each triangle pair uses its lower i,j cover
// for the top four metres and the same granitic substrate below.
class Landscape {
public:
    static constexpr int x0=320,z0=384,pitch=4,n=385,count=n*n,edge=(n-1)*pitch;
    static constexpr int tile=32,across=(n-1)/tile;
    static constexpr unsigned version=1;
    static constexpr double lakeY=96.;
    enum Province : std::uint8_t {crests,foothills,wash,lakes,plains,badlands,foreland,marsh,dunes,
                                  meadows,icefield,caldera,rift,playa,pavement};
    // The original plan and its population audit cover exactly nine
    // districts. Appended names are specific to the wild recipe.
    static constexpr const char *regionNames[]={"Crown Range","Foothills","Dry Fork",
                                               "High Tarns","Rolling Downs","Ochre Bluffs",
                                               "Kettle Vale","Reed Hollow","Amber Sands"};
    static constexpr const char *wildNames[]={"Willow Reach","Lost Ice Pass","Cinder Crown",
                                             "The Labyrinth","Sunken Flats","Chalk Downs"};
    static constexpr size_t regionCount=std::size(regionNames)+std::size(wildNames);
    struct Station {
        std::int16_t elevation;
        spatial::Rock cover;
        Province province;
        bool operator==(const Station &) const = default;
    };

    // WQ2 and WQ3 share the hydraulic bed and its version. The outer
    // survey envelope selects whether the surrounding terrain expands.
    enum class Recipe:unsigned {authored,uplift,incised,rugged,wild};
    explicit Landscape(const spatial::Geology &,bool regional=true,bool connected=false,Recipe=Recipe::authored);
    Landscape(const spatial::Geology &,const class LandscapePlan &);
    const Station &station(int i,int j) const;
    // In-memory base cache. The upper byte is available for overlays.
    // The 49x49 tarn window has one province, leaving four extra bits
    // for two local triangle labels. No overlay participates in admission.
    static constexpr int wetFirst=168,wetLast=216;
    static constexpr bool wetStation(int i,int j) {
        return i>=wetFirst && j>=wetFirst && i<=wetLast && j<=wetLast;
    }
    std::uint32_t cacheWord(int i,int j) const;
    static Landscape readmit(std::span<const std::uint32_t>);
    double height(int i,int j) const {return station(i,j).elevation/16.;}
    spatial::Rock rock(int i,int j) const {return station(i,j).cover;}
    const char *regionName(double worldX,double worldZ) const;
    static constexpr unsigned landmarks=10;
    spatial::Geology::View landmark(unsigned index) const;
    size_t storageBytes() const {return data.capacity()*sizeof(Station);}
private:
    Landscape()=default;
    std::vector<Station> data;
    void shape(unsigned seed,Recipe);
    friend struct LandformBlueprint;
};

// Coarse climate classification. Supply sampled elevations independently
// of the presentation or terrain provider.
struct Biomes {
    static constexpr int side=32;
    std::array<double,side*side> elevation{};
    static constexpr const char *names[]={"High country","Boreal","Woodland","Steppe","Grassland"};
    unsigned at(unsigned seed,double x,double z) const;
};

// A compact placement plan can regenerate one 128 m tile plus its
// shared edge in isolation. Placement addresses are stable per recipe.
class LandscapePlan {
public:
    enum Form {peak,spur,mesa,gully,fin,knoll,hollow,tor,drumlin,kettle,hummock,dune,forms};
    static constexpr const char *names[]={"peak","spur","mesa","gully","fin","knoll","hollow","tor",
                                         "drumlin","kettle","hummock","dune"};
    struct Feature {
        unsigned address;
        Form form;
        double x,z,ca,sa,rx,rz,rise;
    };
    // Controls for fixed-extent population, weathering and omission tests.
    enum class Profile {rough,tempered,regional,connected};
    static constexpr Profile accepted=Profile::regional;
    explicit LandscapePlan(unsigned seed,Profile profile=accepted,unsigned localPercent=100,
                           std::optional<unsigned> omit={});
    using Tile=std::array<Landscape::Station,(Landscape::tile+1)*(Landscape::tile+1)>;
    Tile generate(const spatial::Geology &,int tileX,int tileZ,bool cull=true) const;
    std::span<const Feature> features() const {return placements;}
    size_t storageBytes() const {return placements.capacity()*sizeof(Feature);}
private:
    unsigned key;
    bool raw,regional,connected;
    std::vector<Feature> placements;
};
} // namespace formations
