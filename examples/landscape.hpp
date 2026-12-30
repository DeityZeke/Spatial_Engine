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
    enum Province : std::uint8_t {crests,foothills,wash,lakes,plains,badlands};
    static constexpr const char *regionNames[]={"Crown Range","Foothills","Dry Fork",
                                               "High Tarns","Rolling Downs","Ochre Bluffs"};
    struct Station {
        std::int16_t elevation;
        spatial::Rock cover;
        Province province;
        bool operator==(const Station &) const = default;
    };

    explicit Landscape(const spatial::Geology &);
    Landscape(const spatial::Geology &,const class LandscapePlan &);
    const Station &station(int i,int j) const;
    double height(int i,int j) const {return station(i,j).elevation/16.;}
    spatial::Rock rock(int i,int j) const {return station(i,j).cover;}
    const char *regionName(double worldX,double worldZ) const;
    size_t storageBytes() const {return data.capacity()*sizeof(Station);}
private:
    std::vector<Station> data;
};

// A compact placement plan can regenerate one 128 m tile plus its
// shared edge in isolation. Placement addresses are stable per recipe.
class LandscapePlan {
public:
    enum Form {peak,spur,mesa,gully,fin,knoll,hollow,tor,forms};
    static constexpr const char *names[]={"peak","spur","mesa","gully","fin","knoll","hollow","tor"};
    struct Feature {
        unsigned address;
        Form form;
        double x,z,ca,sa,rx,rz,rise;
    };
    // Controls for fixed-extent population, weathering and omission tests.
    enum class Profile {rough,tempered};
    static constexpr Profile accepted=Profile::tempered;
    explicit LandscapePlan(unsigned seed,Profile profile=accepted,unsigned localPercent=100,
                           std::optional<unsigned> omit={});
    using Tile=std::array<Landscape::Station,(Landscape::tile+1)*(Landscape::tile+1)>;
    Tile generate(const spatial::Geology &,int tileX,int tileZ,bool cull=true) const;
    std::span<const Feature> features() const {return placements;}
    size_t storageBytes() const {return placements.capacity()*sizeof(Feature);}
private:
    unsigned key;
    bool raw;
    std::vector<Feature> placements;
};
} // namespace formations
