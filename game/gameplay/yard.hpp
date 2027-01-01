#pragma once
#include "meshing.hpp"
#include "spatial.hpp"
#include "transfer.hpp"
#include <bit>
#include <optional>

namespace clearing::inspection {
// Additional space for the optional raster comparison and edit patches.
constexpr unsigned yardWords(bool fittedCells) {return (fittedCells?24u:4u)*1024*1024;}
// The fourth component of a yard pose transports a raw uint word address.
// Converting to a floating value loses odd offsets above 2^24 words.
constexpr float directoryWord(uint32_t offset) {return std::bit_cast<float>(offset);}
using Words=std::vector<uint32_t>;
struct Mask {
    std::array<uint32_t,128> bits{};
    // Additional half spaces intersect the original material in this cell.
    std::map<unsigned,std::vector<Slope>> clips;
    auto &operator[](size_t i) {return bits[i];}
    auto operator[](size_t i) const {return bits[i];}
    auto begin() {return bits.begin();}
    auto end() {return bits.end();}
    auto begin() const {return bits.begin();}
    auto end() const {return bits.end();}
    bool operator==(const Mask &) const=default;
};
using Damage=std::map<unsigned,Mask>; // block directory index -> removed cell bits
Damage difference(const Damage &before,const Damage &after);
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
    bool compact{};
    unsigned slots{},directory{},fingerprint{};
    std::set<unsigned> full;
    explicit Library(const Assets &,bool compact=false);
    // Decode the same shared block layout used by the direct shader.
    unsigned packedCell(unsigned slot,unsigned index) const;
    unsigned base(unsigned slot) const { return source.words[directory+slot]; }
    // Only the affected blocks need scratch words. Adjacent faces can
    // depend on an edit only if it reached their shared boundary.
    Blocks expand(const Damage &) const;
    std::set<unsigned> affected(const Damage &) const;
    Words overlay(const Damage &,unsigned offset) const;
    size_t overlaySize(const Damage &) const;
    // A round gouge, optionally swept along the vertical axis for a cove.
    Damage scoop(const Damage &,spatial::Vec point,int radius,bool cove=false) const;
    double removedVolume(const Damage &) const;
    Damage cut(const Damage &,spatial::Vec point,int radius) const;
    std::optional<spatial::Vec> pick(const Damage &,spatial::Vec origin,spatial::Vec dir,double &limit) const;
    Words encode(unsigned id,const Damage &) const;
    Damage decode(unsigned id,const Words &) const;
};
struct Stream {
    Words words;
    size_t exact{},floating{};
    Stream(const preview::Indexed &,unsigned offset,bool compact=false);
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
// An immutable local balance for one tree. The optional packet owns its
// share independently of the pooled shavings. Keep across page eviction.
struct TimberBalance {
    spatial::Revision revision{};
    spatial::Inventory retained{},pooled{};
    spatial::SolidOwner packet;
};
enum class WoodEdit { carve,returnAll,togglePacket };
struct Store {
    std::filesystem::path directory;
    explicit Store(std::filesystem::path path):directory(std::move(path)) {}
    // A server fixture owns its checkpoint through the shared command log.
    // Keep the same encoded receipts and checks without a second disk writer.
    static Store memoryOnly() {
        Store store(std::filesystem::path{});
        store.memory.emplace();
        return store;
    }
    size_t reads{},writes{};
    // Single-writer yard. Account for evicted directories as well so that
    // the entire saved population still fits a fresh Native session.
    std::array<size_t,100> footprint{};
    Damage load(const Library &,unsigned id);
    void save(const Library &,unsigned id,const Damage &,size_t capacityWords);
    // Single species, constant temperature. Enable once before loading.
    void trackTimber(const Library &);
    TimberBalance timber(unsigned id) const {return balances.at(id).stock;}
    void transfer(const Library &,unsigned id,spatial::Revision expected,WoodEdit,
                  const Damage &before,const Damage &after,size_t capacityWords);
private:
    struct Receipt {
        TimberBalance stock;
        unsigned geometry{}; // check caller's previous damage record
        bool loaded{};
    };
    std::vector<Receipt> balances;
    std::optional<std::map<unsigned,Words>> memory;
    double whole{};
    unsigned timberSource{};
    Receipt receipt(const Library &,unsigned,const Damage &,spatial::Revision,
                    spatial::DomainId packet,unsigned geometry) const;
    void replace(const Library &,unsigned,const Damage &,size_t capacityWords,const Words &);
};
} // namespace clearing::inspection
