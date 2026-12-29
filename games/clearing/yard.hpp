#pragma once
#include "meshing.hpp"
#include "spatial.hpp"
#include <bit>
#include <optional>

namespace clearing::inspection {
// Additional space for the optional raster comparison and edit patches.
constexpr unsigned yardWords(bool fittedCells) {return (fittedCells?24u:4u)*1024*1024;}
// The fourth component of a yard pose transports a raw uint word address.
// Converting to a floating value loses odd offsets above 2^24 words.
constexpr float directoryWord(uint32_t offset) {return std::bit_cast<float>(offset);}
using Words=std::vector<uint32_t>;
using Mask=std::array<uint32_t,128>;
using Damage=std::map<unsigned,Mask>; // block directory index -> removed cell bits
struct Segment {
    unsigned first{}, count{};
    unsigned end() const { return first+count; }
};
struct Patch {
    Segment storage;
    preview::IndexRange draw;
};
struct Copy {
    Damage damage;
    Segment volume;
    std::map<unsigned,Patch> patches;
};
struct Library {
    const Assets &source;
    Words packed;
    unsigned slots{},directory{},fingerprint{};
    std::set<unsigned> full;
    explicit Library(const Assets &);
    unsigned base(unsigned slot) const { return source.words[directory+slot]; }
    // Only the affected blocks need scratch words. Adjacent faces can
    // depend on an edit only if it reached their shared boundary.
    Blocks expand(const Damage &) const;
    std::set<unsigned> affected(const Damage &) const;
    Words overlay(const Damage &,unsigned offset) const;
    Damage cut(const Damage &,spatial::Vec point,int radius) const;
    std::optional<spatial::Vec> pick(const Damage &,spatial::Vec origin,spatial::Vec dir,double &limit) const;
    Words encode(unsigned id,const Damage &) const;
    Damage decode(unsigned id,const Words &) const;
};
struct Stream {
    Words words;
    size_t exact{},floating{};
    Stream(const preview::Indexed &,unsigned offset);
};
struct Pages {
    unsigned start{},limit{};
    Segment common;
    Ranges shared;
    std::map<unsigned,Copy> copies;
    std::map<unsigned,unsigned> allocated;
    std::map<unsigned,Words> writes;
    size_t live() const;
    Segment reserve(unsigned n);
    void release(Segment);
    void evict(unsigned id);
    void mesh(const Library &,Path);
    void update(const Library &,Path,unsigned id,const Damage &);
    void draw(unsigned id,unsigned placement,std::vector<preview::IndexRange> &) const;
};
struct Store {
    std::filesystem::path directory;
    size_t reads{},writes{};
    // Single-writer yard. Account for evicted directories as well so that
    // the entire saved population still fits a fresh Native session.
    std::array<size_t,100> footprint{};
    Damage load(const Library &,unsigned id);
    void save(const Library &,unsigned id,const Damage &,size_t capacityWords);
};
} // namespace clearing::inspection
