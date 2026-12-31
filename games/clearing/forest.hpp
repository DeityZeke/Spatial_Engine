#pragma once
#include "landscape.hpp"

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
};
const Library &library();
}
