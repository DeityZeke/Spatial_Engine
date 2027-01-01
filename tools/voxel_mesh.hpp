#pragma once
#include "authored.hpp"
#include "spatial.hpp"
#include <istream>
#include <string>

namespace voxel {
using namespace clearing::mvx;
using Path=std::filesystem::path;
using spatial::Vec;
constexpr unsigned maxSide=192;
using clearing::authored::Object;
using clearing::authored::colors;
using clearing::authored::names;
struct Face {spatial::Triangle triangle; unsigned material{};};
using Mesh=std::vector<Face>;
struct Options {
    unsigned cells=96, material=6;
    bool fill=false, zUp=false;
    unsigned scale=128;
};
Mesh parseObj(std::istream &);
Object raster(const Mesh &,Options);
Bytes encode(const Object &);
Object decodeAsset(const Bytes &);
Object open(const Path &,Options);
void save(const Object &,const Path &,bool replace);
}
