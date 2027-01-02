#include "voxel_mesh.hpp"
#include "voxel_components.hpp"
#include "voxel_profiles.hpp"
#include "authored_scene.hpp"
#include <bit>
#include <chrono>
#include <iostream>
#include <numbers>
#include <random>
#include <source_location>
#include <set>
#include "ordinary_allocations.inl"

namespace {
using namespace voxel;
#define VOXEL_PREVIEW_HEADLESS
#include "voxel_preview.inl"

void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Preview check failed at "+std::to_string(loc.line()));
}
double volume(unsigned word) {
    // Signed tetrahedra use actual preview vertices, independent of the
    // analytical fractions below and of the renderer's depth test.
    double sum=0;
    for(auto &face:hull(word)) {
        auto &v=face.vertices;
        for(auto vertex:v) {
            for(int i=0;i<3;++i)check(std::abs(vertex[i])<.500001);
        }
        for(size_t j=2;j<v.size();++j)sum+=dot(v[0],cross(v[j-1],v[j]))/6;
    }
    return sum;
}
void templates() {
    // A corner ramp selects one of three symmetric minima. The round
    // edge uses five tangent planes. Two sectors between the first and
    // last tangents and the cube faces span 9 degrees, the other four 18.
    const double fractions[]={
        1,.5,.5,1./3,.875,.75+.5*std::tan(std::numbers::pi/40)+std::tan(std::numbers::pi/20),0,.25,5./6,
        1./8,2./8,3./8,5./8,6./8,7./8};
    static_assert(art::shapeNames.size()==spatial::cellShapeCount);
    for(unsigned shape=0;shape<art::shapeNames.size();++shape) {
        auto base=volume((shape<<12)|1);
        if(shape==6)check(base>.8 && base<1);
        else if(shape<art::legacyShapes)check(std::abs(base-fractions[shape])<1.e-6);
        else check(base>0 && base<1 && std::abs(base-clearing::shared::AuthoredScene::fraction(1|(shape<<12)))<1.e-6);
        for(unsigned turn=0;turn<24;++turn)
            check(std::abs(volume((shape<<12)|(turn<<20)|1)-base)<1.e-6);
    }
}
void picks() {
    Object fixture;
    fixture.put({0,0,0},(2<<12)|17);
    auto draw=[&]() {
        Canvas canvas;
        canvas.start(100,100,0,0,100,{.5,.5,.5},0);
        auto sides=boundary(fixture);
        for(unsigned i=0;i<sides.size();++i)canvas.render(sides[i],i+1);
        return canvas;
    };
    // Wedge seen along -Z has a diagonal aperture. Sample both halves
    // off the diagonal, then turn it 180 degrees around the viewing axis.
    auto first=draw();
    check(!first.id[2525] && first.id[7575]);
    unsigned r=art::turn(art::turn(0,2),2);
    fixture.put({0,0,0},(2<<12)|(r<<20)|17);
    auto second=draw();
    check(second.id[2525] && !second.id[7575]);
    fixture.put({0,0,0},(9<<12)|17);
    auto thin=draw();
    check(!thin.id[8050] && thin.id[9550]);
}
void crossings() {
    Object sample;
    // Mixed words and holes straddling all six chunk boundaries.
    std::mt19937 random{20270101};
    for(int z=-3;z<=18;++z)for(int y=-3;y<=18;++y)for(int x=-3;x<=18;++x) {
        unsigned v=random();
        if(v%11==0)continue;
        unsigned shape=v%5?0:(v>>8)%art::shapeNames.size();
        sample.put({x,y,z},((v%24)<<20)|(shape<<12)|(1+v%24));
    }
    auto skin=boundary(sample);
    size_t i=0;
    sample.each([&](Key k,unsigned word) {
        auto rgb=art::shade(sample.palette[word&4095],k);
        for(auto &face:hull(word)) {
            if(face.side<6) {
                auto q=k;
                q[face.side/2]+=face.side%2?1:-1;
                unsigned n=sample.at(q);
                if(n) {
                    auto &body=hull(n);
                    bool hidden=true;
                    for(auto p:face.vertices)for(auto &plane:body)
                        if(dot(p-face.normal-plane.vertices[0],plane.normal)>1.e-7)hidden=false;
                    if(hidden)continue;
                }
            }
            check(i<skin.size() && skin[i].cell==k && skin[i].face==&face && skin[i].colour==rgb);
            ++i;
        }
    });
    check(i==skin.size());
}
#include "voxel_profiles.inl"
#include "voxel_shaping.inl"
#include "shaping.inl"
#include "voxel_organic.inl"
#include "organic.inl"
#include "voxel_stone.inl"
#include "stones.inl"
#include "voxel_textile.inl"
#include "house.inl"
#include "joinery.inl"
#include "vessels.inl"
void assemblyControls(const Path &folder) {
    bool connected=true;
    for(std::string name:{"mug","stool","flower","arch","rod","taper","knob","sections","leg","leaf","stem","petal","handle"}) {
        auto file=folder/(name+"-mod.mvx");
        if(!std::filesystem::exists(file))file=folder/"parts"/(name+".mvx");
        auto obj=open(file,{});
        auto image=obj.inspection();
        auto faces=boundary(obj);
        std::cout<<name<<" scale "<<obj.scale<<" cells "<<obj.cells<<" shaped "<<image.shaped[0]
                 <<" volume_cells "<<actualVolume(obj)<<" preview_faces "<<faces.size()
                 <<" bytes "<<std::filesystem::file_size(file)<<" chunk_bytes "<<obj.chunks.size()*sizeof(Block);
        auto n=linked(obj);
        std::cout<<" components "<<n<<'\n';
        connected&=n==(name=="sections"?3:1);
        check(decodeAsset(encode(obj)).chunks==obj.chunks);
        if(name=="mug") {
            for(int i=4;i<25;++i)check(!obj.at({0,i,0}));
            check(obj.at({0,2,0}) && !obj.at({17,13,0}));
        }
        if(name=="arch") {
            for(int y=0;y<41;++y)check(!obj.at({0,y,0}));
            check(obj.at({0,45,0}));
        }
    }
    check(connected);
}
void profile(const Path &obj) {
    auto source=Path(__FILE__).parent_path().parent_path()/"examples/Cast_iron_stove.mvx";
    auto tmp=std::filesystem::temp_directory_path()/("preview-"+std::to_string(std::random_device{}())+".mvx");
    auto model=open(source,{});
    auto skin=boundary(model);
    auto key=skin.front().cell;
    auto original=model.at(key);
    auto paint=(original&~4095u)|(1+(original&4095u)%16);
    auto turned=(art::turn(original>>20,2)<<20)|(2<<12)|(original&4095u);
    std::vector<Key> brush;
    model.each([&](Key k,unsigned){if(brush.size()<256)brush.push_back(k);});
    std::vector<unsigned> words;
    for(auto k:brush)words.push_back(model.at(k));
    auto edit=[&](auto operation) {
        auto candidate=model;
        operation(candidate);
        auto preview=boundary(candidate);
        model=std::move(candidate);
        skin=std::move(preview);
    };
    auto stamp=[&](bool undo) {
        edit([&](Object &m){
            for(size_t i=0;i<brush.size();++i) {
                auto w=words[i];
                m.put(brush[i],undo?w:(w&~4095u)|(1+(w&4095u)%16));
            }
        });
    };
    auto single=[&](unsigned word){edit([&](Object &m){m.put(key,word);});};
    Canvas canvas;
    std::cout<<"sample,open_us,boundary_us,display_buffer_us,paint_us,shape_us,revert_us,brush256_us,undo256_us,redo256_us,save_us,reopen_us,import_obj_us,skin_faces,skin_capacity_bytes,block_bytes\n";
    for(unsigned j=0;j<100;++j) {
        std::cout<<j;
        auto timed=[](auto fn){
            auto start=std::chrono::steady_clock::now();
            fn();
            auto elapsed=std::chrono::steady_clock::now()-start;
            std::cout<<','<<std::chrono::duration<double,std::micro>(elapsed).count();
        };
        timed([&]{model=open(source,{});});
        timed([&]{skin=boundary(model);});
        timed([&]{
            canvas.start(1080,640,.54,.32,2,{0,120,0},0);
            for(unsigned i=0;i<skin.size();++i)canvas.render(skin[i],i+1);
        });
        check(std::ranges::any_of(canvas.id,[](auto i){return i!=0;}));
        timed([&]{single(paint);});
        timed([&]{single(turned);});
        timed([&]{single(original);});
        timed([&]{stamp(false);});
        timed([&]{stamp(true);});
        timed([&]{stamp(false);});
        stamp(true);
        timed([&]{save(model,tmp,j!=0);});
        timed([&]{model=open(tmp,{});});
        Object imported;
        timed([&]{imported=open(obj,{96,6,true});});
        check(model.cells==843241 && model.at(key)==original && imported.cells==38444);
        std::cout<<','<<skin.size()<<','<<skin.capacity()*sizeof(Skin)<<','<<model.chunks.size()*sizeof(Block)<<'\n';
    }
    std::filesystem::remove(tmp);
}
}
int main(int argc,char **argv) try {
    templates();
    picks();
    crossings();
    if(argc==3 && View(argv[1])=="--profile")profile(argv[2]);
    else if(argc==3 && View(argv[1])=="--assemblies")assemblyControls(argv[2]);
    else if(argc==3 && View(argv[1])=="--finish-profile")finishProfile(argv[2]);
    else if(argc==3 && (View(argv[1])=="--organic" || View(argv[1])=="--organic-profile"))organicControls(argv[2],View(argv[1])=="--organic-profile");
    else if(argc==3 && View(argv[1])=="--house")houseChecks(argv[2]);
    else if(argc==3 && View(argv[1])=="--stones")rockChecks(argv[2]);
    else if(argc==3 && View(argv[1])=="--vessels")vessels(argv[2]);
    else if(argc==3 && View(argv[1])=="--joinery")joinery(argv[2]);
    else if(argc==3 && View(argv[1])=="--shaping")shapingControls(argv[2]);
    else if(argc==2 && View(argv[1])=="--edits")localChanges(true);
    else {
        localChanges(false);
        fittedControls();
        std::cout<<"Preview volume and rotation checks on "<<24*art::shapeNames.size()<<" template variants, wedge and slab picking and signed chunk crossings passed\n";
    }
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
