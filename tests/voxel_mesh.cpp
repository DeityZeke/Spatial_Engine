#include "voxel_mesh.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <source_location>
#include <sstream>
namespace {
using namespace voxel;
void check(bool ok,std::source_location s=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Voxel check failed at line "+std::to_string(s.line()));
}
void reject(auto action) {
    try {action();}
    catch(const std::exception &) {return;}
    check(false);
}
Mesh parse(const char *text) {
    std::istringstream in(text);
    return parseObj(in);
}
const char *cube=R"(# Six surfaces with negative indices, materials and slash syntax
v -1 -1 -1
v  1 -1 -1
v  1  1 -1
v -1  1 -1
v -1 -1  1
v  1 -1  1
v  1  1  1
v -1  1  1
vt 0 0
vn 0 0 -1
f 1/1/1 2/1/1 3/1/1 4/1/1
f -4 -3 -2 -1
f 1 2 6 5
f 2 3 7 6
f 1 4 8 5
usemtl Brass
f 4 3 7 8
)";
void shapes() {
    auto mesh=parse(cube);
    check(mesh.size()==12);
    auto shell=raster(mesh,{8});
    // Each side includes precisely the outermost layer. Shared corners
    // and diagonals are owned only once.
    check(shell.cells==8*8*8-6*6*6 && shell.at({0,7,0})==11 && !shell.at({0,1,0}));
    auto solid=raster(mesh,{8,4,true});
    check(solid.cells==8*8*8 && solid.at({0,2,0})==4);
    check(solid.inspection().cells[0]==512);
    mesh.resize(10);
    auto openBox=raster(mesh,{8,4,true});
    check(!openBox.at({0,1,0}) && openBox.cells==shell.cells-36);
    auto outline=parse("v 0 0 0\nv 4 0 0\nv 4 1 0\nv 1 1 0\nv 1 4 0\nv 0 4 0\nf 1 2 3 4 5 6\n");
    auto flat=raster(outline,{17});
    check(flat.cells==17*5*2-25 && flat.at({-6,14,0}) && !flat.at({5,14,0}));
    auto turned=raster(outline,{17,5,false,true});
    check(turned.cells==flat.cells && turned.at({-6,0,-6})==5);
    auto diagonal=parse("v 0 0 0\nv 2 0 2\nv 2 2 2\nv 0 2 0\nf 1 2 3 4\n");
    auto sheet=raster(diagonal,{32});
    for(int z=-16;z<16;++z)for(int x=-16;x<16;++x)
        check(bool(sheet.at({x,5,z}))==(std::abs(x-z)<=1));
    std::swap(diagonal[0].triangle.a,diagonal[0].triangle.c);
    check(raster(diagonal,{32}).chunks==sheet.chunks);
}
void errors() {
    for(auto s:{"","v 0 0 0\nf 1 2 3","v inf 2 0","v 0 0 0\nf 1 1 1",
                "v 0 0 0\nv 1 0 0\nv 1 1 0\nf 1 2 3/1","v 0 0 0\nf -2 0 3",
                "v 1 0 0\nv 0 1 0\nv 0 0 1\nf 1 2 3//"})reject([&]{parse(s);});
    reject([]{raster(parse(cube),{193});});
    reject([]{raster(parse(cube),{8,0});});
    reject([]{raster({{{{0,1,0},{0,1,0},{0,1,0}},1}},{8});});
}
void formats() {
    Object asset;
    asset.put({-1,0,-16},8);asset.put({-17,5,3},9);
    check(asset.chunks.size()==2 && asset.at({-1,0,-16})==8);
    asset.put({-17,5,3},0);
    check(asset.chunks.size()==1 && asset.cells==1);
    reject([&]{asset.put({256,0,0},1);});
    reject([&]{asset.put({0,0,0},17);});
    for(int z=0;z<16;++z)for(int y=0;y<16;++y)for(int x=0;x<16;++x)
        asset.put({x,y,z},1+x%2);
    auto bytes=encode(asset);
    check(decodeAsset(bytes).chunks==asset.chunks);
    // Independently consume both compressed and raw chunks with the shared fixture reader.
    Reader r{bytes};
    auto h=r.header(1,2);
    check(h.find("microvoxel-studio-v2")!=View::npos);
    for(auto &[key,data]:asset.chunks){check(r.key()==key);check(r.block()==data);}
    check(r.pos==bytes.size());
    for(auto i:{0u,4u,20u,unsigned(bytes.size()-1)}) {
        auto bad=bytes;bad[i]^=255;
        reject([&]{decodeAsset(bad);});
    }
    auto truncated=bytes;
    truncated.pop_back();reject([&]{decodeAsset(truncated);});
    bytes.push_back(0);reject([&]{decodeAsset(bytes);});
    auto path=std::filesystem::temp_directory_path()/("voxel test "+std::to_string(std::random_device{}())+".mvx");
    save(asset,path,false);
    auto edited=open(path,{});
    edited.put({1,1,1},11);
    reject([&]{save(edited,path,false);});
    check(open(path,{}).chunks==asset.chunks);
    save(edited,path,true);
    check(open(path,{}).chunks==edited.chunks);
    std::filesystem::remove(path);
}
}
int main() try {
    shapes();errors();formats();
    std::cout<<"Mesh import, coverage, enclosed fill, negative space, MVX editing and publication passed\n";
} catch(const std::exception &e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
