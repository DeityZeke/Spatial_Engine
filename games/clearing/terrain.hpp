#pragma once
#include "clearing.hpp"
#include "geology.hpp"
#include <optional>

namespace clearing {
// Default survey site. The atlas and cache are disposable observations.
// Neither the coarse relief nor the camera assigns occupancy or ownership.
class Terrain {
public:
    static constexpr int side=4000, mapPitch=4, mapSize=side/mapPitch+1;
    static constexpr unsigned mapWords=mapSize*mapSize;
    static constexpr int tile=8, span=128, height=192, across=span/tile;
    static constexpr unsigned pageWords=tile*tile*height/8, slots=across*across;
    using Cell=std::array<int,3>;
    struct Target {Cell cell;Rock kind;double metres;};
    struct Page {
        int x{},z{},low{};
        bool ready{};
        std::array<uint32_t,pageWords> words{};
    };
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
        return ground.storageBytes()+pages.capacity()*sizeof(Page)+cuts.capacity()*sizeof(Cell);
    }
    void move(Walker &,double forward,double right,double up,double speed) const;
    std::optional<Target> target(const Walker &) const;
    const char *excavate(const Walker &);
    const char *replace(const Walker &);
    bool section{},exact{},torch=true,follow{};
    save::Bytes checkpoint(const Walker &) const;
    static Terrain restore(records::View,Walker &);
private:
    Geology ground;
    std::vector<Page> pages;
    std::vector<Cell> cuts;
    int low{};
    void invalidate(Cell);
    bool free(Vec) const;
};
}
