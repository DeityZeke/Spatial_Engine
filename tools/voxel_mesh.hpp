#pragma once
#include "inspection.hpp"
#include "spatial.hpp"
#include <istream>
#include <string>

namespace voxel {
using namespace clearing::mvx;
using Path=std::filesystem::path;
using spatial::Vec;
constexpr unsigned maxSide=192;
constexpr std::array<unsigned,17> colors{
    0,0x2c2e31,0x313337,0x36383c,0x3c3f43,0x414449,0x474a4f,0x4d5055,0x18191b,
    0x7d6229,0x94752f,0xa98838,0x3a0d06,0x7a1907,0xb52d08,0xe2550d,0xff8a1e};
constexpr std::array<const char *,17> names{
    "Empty","Cast iron 0","Cast iron 1","Cast iron 2","Cast iron 3","Iron raised 0",
    "Iron raised 1","Iron raised 2","Iron soot","Brass 0","Brass 1","Brass 2",
    "Ember 0","Ember 1","Ember 2","Ember 3","Ember 4"};
struct Face {spatial::Triangle triangle; unsigned material{};};
using Mesh=std::vector<Face>;
struct Options {
    unsigned cells=96, material=6;
    bool fill=false, zUp=false;
};
struct Object {
    std::map<Key,Block> chunks;
    unsigned cells{};
    unsigned at(Key p) const;
    void put(Key p,unsigned material);
    clearing::inspection::Assets inspection() const;
    template<class F> void each(F fn) const {
        for(auto &[k,b]:chunks)
            for(int i=0;i<4096;++i)if(b[i])
                fn(Key{k[0]*16+i%16,k[1]*16+i/16%16,k[2]*16+i/256},b[i]);
    }
};
Mesh parseObj(std::istream &);
Object raster(const Mesh &,Options);
Bytes encode(const Object &);
Object decodeAsset(const Bytes &);
Object open(const Path &,Options);
void save(const Object &,const Path &,bool replace);
}
