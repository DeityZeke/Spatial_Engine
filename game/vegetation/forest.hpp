#pragma once
#include "landscape.hpp"
#include <filesystem>
#include <optional>

namespace clearing { class Harvest; }
namespace clearing::forest {
using spatial::Vec;
using Word=std::uint32_t;
enum Species {oak,ash,redwood,willow,pine,birch,fir,acacia,reed,heather,scree,types};
inline constexpr const char *names[]={"Oak","Ash","Redwood","Willow","Pine","Birch","Fir","Acacia","Sedge","Heather","Scree"};
constexpr int width=160,height=224,brick=8,tiles=128;
constexpr unsigned volume=width*width*height;
constexpr unsigned libraryOffset=2*1024*1024;
constexpr unsigned maxWords=12*1024*1024;
constexpr unsigned barkBase=types+16*4,barkStride=33,sprayBase=barkBase+1;
constexpr unsigned sprayStride=16384+64;
inline bool carved(Word v){return v && !(v&4095u);}
inline Word envelope(const std::vector<Word> &words,unsigned kind,Word v) {
    return kind<reed && carved(v)?words.at(words.at(barkBase)+((v>>12)-1)*barkStride):v;
}
struct Instance {
    Vec p;
    double scale,angle;
    Species species;
    unsigned variation;
};
struct Stand {
    std::vector<Instance> trees;
    bool regional{};
    std::array<int,types> focus{};
    std::array<Vec,types> viewpoint{};
    Stand(const formations::Landscape &,const spatial::Geology &);
    spatial::Geology::View inspect(Species kind,bool crown) const;
    // Every directory tile overlapping a tree refers to the same record.
    unsigned instanceWord(unsigned index) const {
        unsigned side=regional?250:tiles;
        return 1+4*side*side+8*index;
    }
    unsigned speciesWord(unsigned index) const {return instanceWord(index)+6;}
    std::vector<Word> publish() const;
};

// A derived moving layer over the same 16 m tile directory. The host
// reserves these offsets between the ground plants and Crown water.
constexpr unsigned maxLogs=8192,logStart=1360000,logStride=17;
constexpr unsigned logDirectory=logStart+1+logStride*maxLogs;
constexpr unsigned logTiles=250*250,logEnd=logDirectory+2*logTiles+36*maxLogs;
struct LogPacket {
    struct Upload {unsigned offset;std::span<const Word> words;};
    // Views remain valid until the next update. Clear when changing stands.
    std::vector<Upload> update(const Stand &,const Harvest &);
    void clear(){ready=false;}
private:
    bool ready=false;
    std::uint64_t revision{};
    Word count{};
    std::vector<Word> transforms,directory;
    std::vector<std::array<int,4>> extents;
};
struct Specimen {
    int limbs{},sprays{},wood{},leaves{},shaped{},blocks{};
    int halfWidth{},radius2{},top{};
    // Orthographic samples compared against continuous source projections.
    std::array<unsigned,3> overlap{},either{};
};
// A quarter refers to a share of terminal groups, not occupied volume.
enum class Crown { selected,quarter,half,threeQuarters,full,legacy };
struct Library {
    std::vector<Word> words;
    std::array<Specimen,types> report{};
    explicit Library(bool qualify=false,Crown crown=Crown::selected);
private:
    friend void configurePack();
    friend const Library &library();
    static inline std::optional<Library> (*loader)(){};
    friend std::optional<Library> readPack(const std::filesystem::path &);
    Library(std::vector<Word> data,const std::array<Specimen,types> &stats)
        :words(std::move(data)),report(stats) {}
};
const Library &library();
}
