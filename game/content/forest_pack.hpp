#pragma once
#include "forest.hpp"
#include <bit>
#include <filesystem>

namespace clearing::forest {
// Build-local acceleration only. All instances still use Stand and the
// reference tree generator remains available even without a pack.
using Report=std::array<Specimen,types>;
struct PackHeader {
    Word magic=0x314c5341, version=1; // ASL1
    Word columns=width, rows=height, pitchMm16=1000, block=brick;
    Word species=types, crown=unsigned(Crown::selected), seed=123464;
    Word bark=barkStride, spray=sprayStride, base=libraryOffset;
    Word reportBytes=sizeof(Report), count{};
    bool operator==(const PackHeader &) const=default;
};
static_assert(std::endian::native==std::endian::little);
static_assert(sizeof(PackHeader)==14*sizeof(Word));
static_assert(std::is_trivially_copyable_v<Report> && sizeof(Specimen)==15*sizeof(Word));
void configurePack();
std::optional<Library> readPack(const std::filesystem::path &);
}
