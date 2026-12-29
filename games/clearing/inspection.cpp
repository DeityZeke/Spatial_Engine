#include "inspection.hpp"
#include "mvx_fixture.hpp"
#include "spatial.hpp"
#include <bit>
#include <charconv>
#include <fstream>
#include <map>
#include <numbers>

namespace clearing::inspection {
namespace {
using namespace mvx;
using spatial::Vec;
using Chunks = std::map<Key,Block>;
using Words = std::vector<uint32_t>;
using Basis = std::array<Vec,3>;

Bytes file(const std::filesystem::path &path, size_t n) {
    std::ifstream f(path,std::ios::binary | std::ios::ate);
    Bytes data(n);
    if (!f || f.tellg()!=std::streamoff(n) || !f.seekg(0).read(reinterpret_cast<char *>(data.data()),n))
        throw std::runtime_error("Missing or changed inspection fixture: "+path.string());
    return data;
}
Bytes wall(const std::filesystem::path &root) {
    auto data=file(root/"docs/research/Microvoxel_Field_Lab_v0.13.html",53065151);
    return decode(between({reinterpret_cast<const char *>(data.data()),data.size()},"const wallSource=\"","\""));
}
// Orientation IDs in cube-rotations-bfs-xyz-v1 are shortest paths of
// positive quarter turns, visiting X, Y and Z in that order.
std::vector<Basis> rotations() {
    std::vector<Basis> bases{{Vec{1,0,0},Vec{0,1,0},Vec{0,0,1}}};
    for (size_t i=0; i<bases.size(); ++i)
        for (int axis=0; axis<3; ++axis) {
            auto next=bases[i];
            for (auto &v : next)
                v=axis==0 ? Vec{v.x,-v.z,v.y} : axis==1 ? Vec{v.z,v.y,-v.x} : Vec{-v.y,v.x,v.z};
            if (std::find(bases.begin(),bases.end(),next)==bases.end())
                bases.push_back(next);
        }
    require(bases.size()==24);
    return bases;
}
// The six cube bounds are handled by the traversal. Extra half spaces use
// cell-centred coordinates, so turning a template only rotates its normals.
void templates(Words &out) {
    auto bases=rotations();
    constexpr double pi=std::numbers::pi;
    out.resize(24+15*24);
    for (int shape=0; shape<15; ++shape)
        for (int r=0; r<24; ++r) {
            out[24+shape*24+r]=uint32_t(out.size());
            size_t start=out.size();
            out.push_back(0);
            auto plane=[&](Vec n,double h) {
                auto &[x,y,z]=bases[r];
                auto normal=x*n.x+y*n.y+z*n.z;
                for (double c : {normal.x,normal.y,normal.z,h})
                    out.push_back(std::bit_cast<uint32_t>(float(c/spatial::length(n))));
                ++out[start];
            };
            switch (shape) {
            case 0: break;
            case 1: plane({0,1,0},0); break;
            case 2: plane({-1,1,0},0); break;
            case 3: plane({-1,1,0},0); plane({0,1,-1},0); break;
            case 4: plane({1,1,0},.5); break;
            case 5:
                for (int i=0; i<5; ++i) {
                    double a=(i+.5)*pi/10;
                    plane({std::cos(a),std::sin(a),0},.5);
                }
                break;
            case 6:
                for (int i=0; i<4; ++i)
                    for (int j=0; j<4; ++j) {
                        double a=(i+.5)*pi/8,b=(j+.5)*pi/8;
                        plane({std::cos(a)*std::cos(b),std::sin(a),std::cos(a)*std::sin(b)},.5);
                    }
                break;
            case 7: plane({-.5,1,0},-.25); break;
            case 8: plane({1,1,1},.5); break;
            default:
                constexpr int eighths[]={1,2,3,5,6,7};
                plane({0,1,0},eighths[shape-9]/8.-.5);
            }
        }
}

void append(Assets &a, unsigned id, const Chunks &chunks, const Words &palette, unsigned scale) {
    Key lo=chunks.begin()->first, hi=lo;
    for (auto &[k,block] : chunks)
        for (int i=0; i<3; ++i) {
            lo[i]=std::min(lo[i],k[i]);
            hi[i]=std::max(hi[i],k[i]);
        }
    auto &w=a.words;
    auto dims=hi;
    size_t slots=1;
    for (int i=0; i<3; ++i) {
        dims[i]+=1-lo[i];
        require(dims[i]<=32);
        slots*=dims[i];
        w[8*id+i]=uint32_t(lo[i]*16);
        w[8*id+4+i]=dims[i];
    }
    w[8*id+3]=scale;
    w[8*id+7]=uint32_t(w.size());
    w.insert(w.end(),palette.begin(),palette.end());
    auto directory=w[8*id+7]+256;
    w.resize(directory+slots);
    for (auto &[k,block] : chunks) {
        unsigned index=k[0]-lo[0]+dims[0]*(k[1]-lo[1]+dims[1]*(k[2]-lo[2]));
        w[directory+index]=uint32_t(w.size());
        ++a.chunks[id];
        for (auto v : block) {
            if (!v) continue;
            unsigned shape=(v>>12)&255;
            require((v&4095) && (v&4095)<palette.size());
            if(v&fitted)require(!id && w[8] && ((v&~fitted)>>12)<w[9]);
            else require(shape<(id==1 ? 9u : 15u) && (v>>20)<24);
            ++a.cells[id];
            a.shaped[id]+=shape!=0 || (v&fitted);
        }
        w.insert(w.end(),block.begin(),block.end());
    }
}

void native(Assets &a, unsigned id, const Bytes &data) {
    Reader in{data};
    unsigned count=id ? 1256 : 497;
    auto h=in.header(1,count);
    require(h.find("\"mode\":\"full\"")!=View::npos &&
            h.find("\"orientationLibrary\":\"cube-rotations-bfs-xyz-v1\"")!=View::npos &&
            h.find(id ? "\"microvoxel-studio-v1\"" : "\"microvoxel-studio-v2\"")!=View::npos);
    auto list=between(h,"\"palette\":[","]");
    Words palette;
    constexpr View tag="\"color\":\"#";
    while (list.find(tag)!=View::npos) {
        list.remove_prefix(list.find(tag)+tag.size());
        require(list.size()>=7 && list[6]=='"');
        uint32_t rgb{};
        auto parsed=std::from_chars(list.data(),list.data()+6,rgb,16);
        require(parsed.ec==std::errc{} && parsed.ptr==list.data()+6);
        palette.push_back(rgb);
        list.remove_prefix(7);
    }
    require(palette.size()==(id ? 23 : 17));
    Chunks blocks;
    for (unsigned i=0; i<count; ++i) {
        auto k=in.key();
        for (int c:k) require(c>=-16 && c<16);
        require(blocks.emplace(k,in.block()).second);
    }
    require(in.pos==data.size());
    append(a,id,blocks,palette,128);
    require(a.cells[id]==(id ? 3623059 : 843241) && a.shaped[id]==(id ? 0 : 9332));
}
} // namespace

Assets sculpt(const std::map<mvx::Key,mvx::Block> &chunks,const std::vector<uint32_t> &palette,unsigned scale,
              const std::vector<Slope> &slopes,const Shoulders &extra) {
    mvx::require(!chunks.empty() && !palette.empty() && palette.size()<=256 && scale>0);
    for(auto &[key,block]:chunks)
        for(int x:key) mvx::require(x>=-1000000 && x<=1000000);
    auto colors=palette;
    colors.resize(256);
    for(auto &[key,block]:chunks)
        for(auto value:block) mvx::require((value&4095)<palette.size());
    Assets result;
    templates(result.words);
    mvx::require(extra.empty() || extra.rbegin()->first<slopes.size());
    if(!slopes.empty()) {
        mvx::require(slopes.size()<=fitted>>12);
        auto &w=result.words;
        w[8]=unsigned(w.size());
        w[9]=unsigned(slopes.size());
        auto plane=[&](Slope s) {
            mvx::require(validSlope(s));
            for(float v:s)w.push_back(std::bit_cast<uint32_t>(v));
        };
        for(auto s:slopes) {w.push_back(1);plane(s);}
        w[10]=unsigned(extra.size());
        // A zero count redirects to a convex intersection. Most cells
        // retain the original single-plane layout and fingerprint.
        for(auto &[i,bounds]:extra) {
            mvx::require(!bounds.empty() && bounds.size()<=4);
            unsigned at=w[8]+5*i;
            w[at]=0;
            w[at+1]=unsigned(w.size());
            w.push_back(unsigned(bounds.size()+1));
            plane(slopes[i]);
            for(auto s:bounds)plane(s);
        }
    }
    append(result,0,chunks,colors,scale);
    return result;
}

unsigned oriented(unsigned shape,int x,int y) {
    static const auto bases=rotations();
    auto axis=[](int a) {
        if(!a || a>3 || a< -3)throw std::invalid_argument("Invalid MVX axis");
        constexpr Vec unit[]={{1,0,0},{0,1,0},{0,0,1}};
        return unit[std::abs(a)-1]*(a>0?1.:-1.);
    };
    auto u=axis(x),v=axis(y);
    if(shape<15)for(unsigned i=0;i<bases.size();++i)
        if(bases[i][0]==u && bases[i][1]==v)return (shape<<12)|(i<<20);
    throw std::invalid_argument("Invalid oriented MVX shape");
}

unsigned wedge(int normalX,int normalY,int normalZ) {
    static const auto bases=rotations();
    for(unsigned i=0;i<bases.size();++i) {
        auto n=bases[i][1]-bases[i][0];
        if(n.x==normalX && n.y==normalY && n.z==normalZ) return (2u<<12)|(i<<20);
    }
    throw std::invalid_argument("Invalid wedge normal");
}

Assets stove(const std::filesystem::path &root) {
    Assets a;
    templates(a.words);
    a.words.reserve(2060000);
    native(a,0,file(root/"examples/Cast_iron_stove.mvx",1079179));
    return a;
}
Assets load(const std::filesystem::path &root) {
    auto a=stove(root);
    a.words.reserve(7300000);
    native(a,1,wall(root));
    Chunks samples;
    for (unsigned shape=0; shape<15; ++shape)
        for (unsigned r=0; r<24; ++r) {
            unsigned x=r*2,y=28-shape*2;
            auto &b=samples[{int(x/16),int(y/16),0}];
            b[x%16+16*(y%16)]=(shape%5+1)|(shape<<12)|(r<<20);
        }
    append(a,2,samples,{0,0xd5b884,0x8fcbbb,0xc8754c,0xe5d9ba,0x6fa2b5},10);
    return a;
}
} // namespace clearing::inspection
