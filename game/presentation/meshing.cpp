#include "meshing.hpp"
#include "cell_shapes.hpp"
#include "mvx_fixture.hpp"
#include "spatial.hpp"
#include <algorithm>
#include <bit>
#include <chrono>
#include <cstring>
#include <fstream>
#include <set>
#include <unordered_map>

namespace clearing::inspection {
namespace {
using namespace mvx;
using spatial::Vec;
using Words=std::vector<uint32_t>;
constexpr Vec axes[]={{1,0,0},{0,1,0},{0,0,1}};
constexpr int stride[]={1,16,256};
bool shape(unsigned value) { return (value&(fitted|carved|0xff000))!=0; }
struct Plane { Vec n; double h; };
using Polygon=std::vector<Vec>;

// Clip in cell-centred coordinates. The original cell and its neighbour
// have the same tangential limits on their shared face.
Polygon clip(const Polygon &p, Plane plane) {
    Polygon result;
    if (p.empty()) return result;
    Vec a=p.back();
    double da=dot(a,plane.n)-plane.h;
    for (auto b:p) {
        double db=dot(b,plane.n)-plane.h;
        if ((da>0)!=(db>0)) result.push_back(a+(b-a)*(da/(da-db)));
        if (db<=0) result.push_back(b);
        da=db;
        a=b;
    }
    return result;
}
struct Template {
    std::vector<Plane> planes;
    std::vector<Polygon> faces;
    void generate(const Words &w,unsigned address,bool slope) {
        for (auto axis:axes)
            for (int sign:{-1,1}) planes.push_back({axis*sign,.5});
        unsigned i=address, count=w[i++];
        slope=slope && count==1;
        auto next=[&]{return double(std::bit_cast<float>(w[i++]));};
        for (unsigned k=0;k<count;++k) {
            Plane p{{next(),next(),next()},next()};
            // A tangent can coincide with an existing fitted facet.
            // Emit that face once, including for volume integration.
            if(k && std::any_of(planes.begin()+6,planes.end(),[&](Plane q){
                return q.n==p.n && q.h==p.h;
            }))continue;
            planes.push_back(p);
        }
        if(slope) {
            // Fitted slopes are unique to a boundary cell. Clip the six
            // known square sides directly instead of re-solving each box.
            faces.reserve(7);
            for(int f=0;f<6;++f) {
                auto n=planes[f].n,c=n*.5,u=axes[(f/2+1)%3]*.5,v=cross(n,u);
                faces.push_back(clip({c-u-v,c+u-v,c+u+v,c-u+v},planes[6]));
            }
        }
        for (auto &face:planes) {
            if(slope && &face!=&planes.back())continue;
            auto n=face.n;
            auto center=n*(face.h/dot(n,n));
            auto u=cross(n,std::abs(n.x)<.75 ? axes[0] : axes[1])*3;
            auto v=cross(n,u);
            Polygon p{center-u-v,center+u-v,center+u+v,center-u+v};
            for (auto &bound:planes)
                if (&face!=&bound) p=clip(p,bound);
            faces.push_back(std::move(p));
        }
    }
};
struct Builder {
    const Words &w;
    Surfaces &out;
    const Blocks *overrides{};
    const uint32_t *cells(unsigned address) const {
        if(overrides) {
            auto i=overrides->find(address);
            if(i!=overrides->end()) return i->second.data();
        }
        return address ? w.data()+address : nullptr;
    }
    bool merge;
    std::array<Template,spatial::cellShapeCount*24> shapes{};
    std::unordered_map<unsigned,Template> local;
    Vec origin;
    double pitch{};
    int dims[3]{};
    unsigned palette{};
    Builder(const Assets &a,Surfaces &s,Path path):w(a.words),out(s),merge(path!=Path::faces){}
    void select(unsigned id) {
        auto i=id*8;
        origin={double(int32_t(w[i])),double(int32_t(w[i+1])),double(int32_t(w[i+2]))};
        pitch=1./w[i+3];
        for (int a=0;a<3;++a) dims[a]=int(w[i+4+a]);
        palette=w[i+7];
    }
    unsigned block(Key k) const {
        for(int a=0;a<3;++a)
            if(k[a]<0 || k[a]>=dims[a]) return 0;
        return w[palette+256+k[0]+dims[0]*(k[1]+dims[1]*k[2])];
    }
    const Template &model(uint32_t value) {
        unsigned code=((value>>12)&255)*24+(value>>20);
        auto &t=value&(fitted|carved) ? local[value] : shapes.at(code);
        if (t.planes.empty()) {
            if(isCarved(value))t.generate(overrides->planes,(value&~carved)>>5,true);
            else t.generate(w,inspection::planes(w,value),value&fitted);
        }
        return t;
    }
    void polygon(std::span<const Vec> p,Vec at,Vec n,uint32_t value) {
        if (p.size()<3) return;
        auto &m=out.mesh;
        auto first=uint32_t(m.vertices.size());
        for (unsigned i=2;i<p.size();++i) {
            Vec area=cross(p[i-1]-p[0],p[i]-p[0]);
            // Nearly coincident cuts on rounded templates can form slivers
            // below float vertex precision. Reject before triangulation.
            if (dot(area,area)<1e-12) continue;
            m.indices.insert(m.indices.end(),{first,first+i-1,first+i});
        }
        if (m.indices.empty() || m.indices.back()<first) return;
        unsigned color=w[palette+materialIndex(value)]|(shape(value)?1u<<24:0);
        for (auto x:p) {
            Vec v=(at+x)*pitch;
            m.vertices.push_back({{float(v.x),float(v.y),float(v.z)},
                                  {float(n.x),float(n.y),float(n.z)},color});
        }
    }
    void partial(Vec center,uint32_t value,int face,uint32_t other) {
        auto &source=model(value);
        auto n=source.planes[face].n;
        auto p=source.faces[face];
        if (other==0) return polygon(p,center,n,value);
        // Subtract the convex neighbour. Emit each rejected piece exactly
        // once, retaining only the still covered portion for the next cut.
        auto &opposite=model(other);
        for (size_t j=6;j<opposite.planes.size() && !p.empty();++j) {
            auto plane=opposite.planes[j];
            plane.h+=dot(n,plane.n);
            auto exposed=clip(p,{plane.n*(-1),-plane.h});
            polygon(exposed,center,n,value);
            p=clip(p,plane);
        }
        ++out.clipped;
    }
    void chunk(Key key) {
        local.clear();
        auto base=cells(block(key));
        if (!base) return;
        Vec start=origin+Vec{key[0]*16.,key[1]*16.,key[2]*16.};
        const uint32_t *side[6]{};
        for(int f=0;f<6;++f) {
            auto k=key;
            k[f/2]+=(f%2)*2-1;
            side[f]=cells(block(k));
        }
        auto neighbour=[&](int i,int f){
            int step=stride[f/2], pos=(i/step)%16;
            int s=(f%2)*2-1;
            if (pos!=(s>0 ? 15 : 0)) return base[i+step*s];
            return side[f] ? side[f][i-15*step*s] : 0u;
        };
        auto center=[&](int i){return start+Vec{(i%16)+.5,(i/16%16)+.5,(i/256)+.5};};
        // For each axis, 16 slices of 16 bit rows. Only complete cubes
        // can fully occlude a neighbour without a geometric test.
        uint16_t rows[3][16][16]{};
        for(int i=0;i<4096;++i) {
            unsigned value=base[i];
            if (!value) continue;
            if (!shape(value)) {
                int x=i%16,y=i/16%16,z=i/256;
                rows[0][x][z]|=1u<<y;
                rows[1][y][x]|=1u<<z;
                rows[2][z][y]|=1u<<x;
                continue;
            }
            auto &t=model(value);
            for(int f=0;f<6;++f) {
                auto other=neighbour(i,f);
                if (!other || shape(other)) partial(center(i),value,f,other);
            }
            for(size_t j=6;j<t.faces.size();++j)
                polygon(t.faces[j],center(i),t.planes[j].n,value);
        }
        for(int f=0;f<6;++f) {
            int a=f/2, u=(a+1)%3, v=(a+2)%3, sign=(f%2)*2-1;
            auto index=[&](int layer,int x,int y){return layer*stride[a]+x*stride[u]+y*stride[v];};
            for(int layer=0;layer<16;++layer) {
                unsigned exposed[16]{};
                int next=layer+sign;
                for(int y=0;y<16;++y) {
                    unsigned bits=rows[a][layer][y];
                    if (next>=0 && next<16) bits&=~rows[a][next][y];
                    for(unsigned todo=bits;todo;todo&=todo-1) {
                        int x=std::countr_zero(todo), i=index(layer,x,y);
                        auto other=neighbour(i,f);
                        if (!other) continue;
                        if (shape(other)) partial(center(i),base[i],f,other);
                        bits&=~(1u<<x);
                    }
                    exposed[y]=bits;
                }
                for(int y=0;y<16;++y) while(exposed[y]) {
                    int x=std::countr_zero(exposed[y]);
                    unsigned value=base[index(layer,x,y)];
                    auto like=[&](int col,int row) {
                        return (exposed[row]&(1u<<col)) && base[index(layer,col,row)]==value;
                    };
                    int width=1,height=1;
                    if (merge) {
                        while(x+width<16 && like(x+width,y)) ++width;
                        while(y+height<16) {
                            int j=0;
                            while(j<width && like(x+j,y+height)) ++j;
                            if (j<width) break;
                            ++height;
                        }
                    }
                    unsigned mask=((1u<<width)-1)<<x;
                    for(int j=y;j<y+height;++j) exposed[j]&=~mask;
                    Vec du=axes[u]*width, dv=axes[v]*height;
                    if(sign<0) std::swap(du,dv);
                    std::array<Vec,4> p{Vec{},du,du+dv,dv};
                    polygon(p,start+axes[a]*(layer+(sign>0))+axes[u]*x+axes[v]*y,axes[a]*sign,value);
                    ++out.rectangles;
                    out.units+=width*height;
                }
            }
        }
    }
    void all() {
        for (int z=0;z<dims[2];++z)
            for (int y=0;y<dims[1];++y)
                for (int x=0;x<dims[0];++x) chunk({x,y,z});
    }
};

void cachedWall(preview::Indexed &m,const std::filesystem::path &root) {
    std::ifstream file(root/"docs/research/Microvoxel_Field_Lab_v0.13.html",std::ios::binary);
    std::string html(53065151,'\0');
    require(bool(file.read(html.data(),html.size())));
    auto cache=between(html,"const faceCache12=",";");
    size_t batches=0,vertices=m.vertices.size(),indices=m.indices.size();
    while (cache.find("\"b\":[")!=View::npos) {
        cache.remove_prefix(cache.find("\"b\":[")+5);
        std::array<Bytes,4> data;
        for (auto &channel:data) {
            auto payload=between(cache,"\"","\"");
            channel=decode(payload);
            cache.remove_prefix(payload.data()+payload.size()+1-cache.data());
        }
        auto &[pos,normals,colors,idx]=data;
        size_t n=pos.size()/12;
        require(n && pos.size()==12*n && normals.size()==6*n && colors.size()==3*n && idx.size()%6==0);
        auto first=uint32_t(m.vertices.size());
        Reader point{pos}, normal{normals}, rgb{colors}, faces{idx};
        for (size_t i=0;i<n;++i) {
            preview::Vertex vert{};
            for (auto &a:vert.point) {
                a=std::bit_cast<float>(point.read());
                require(std::isfinite(a) && std::abs(a)<=2);
            }
            for (auto &a:vert.normal) a=int16_t(normal.read(2))/32767.f;
            for (int c=0;c<3;++c) vert.color=(vert.color<<8)|rgb.read(1);
            m.vertices.push_back(vert);
        }
        while (faces.pos<idx.size()) {
            auto j=faces.read(2);
            require(j<n);
            m.indices.push_back(first+j);
        }
        ++batches;
    }
    require(batches==888 && m.vertices.size()-vertices==342456 && m.indices.size()-indices==550584);
}
} // namespace

double cellVolume(const std::vector<uint32_t> &planes,unsigned start) {
    if(!planes[start])return 1;
    Template t;
    t.generate(planes,start,true);
    double v=0;
    for(auto &p:t.faces)
        for(size_t j=2;j<p.size();++j)v+=dot(p[0],cross(p[j-1],p[j]));
    return std::clamp(v/6,0.,1.);
}

Surfaces sculptSurface(const Assets &a) {
    Surfaces result;
    Builder b(a,result,Path::greedy);
    b.select(0);
    b.all();
    return result;
}
Surfaces buildSurfaces(const Assets &assets, Path path, const std::filesystem::path &root) {
    Surfaces result;
    Builder build(assets,result,path);
    for (unsigned i=0;i<3;++i) {
        auto &range=result.ranges[i];
        range.first=uint32_t(result.mesh.indices.size());
        build.select(i);
        if (i==1 && path==Path::archive) cachedWall(result.mesh,root);
        else build.all();
        range.count=uint32_t(result.mesh.indices.size()-range.first);
    }
    return result;
}
preview::Indexed stoveSurface(const Assets &source,Path path,const Blocks &changes,
                              const std::set<unsigned> &slots,Ranges &ranges) {
    Surfaces result;
    Builder b(source,result,path);
    if(!changes.empty()) b.overrides=&changes;
    b.select(0);
    int x=b.dims[0], y=b.dims[1];
    for(int i:slots) {
        auto first=uint32_t(result.mesh.indices.size());
        b.chunk({i%x,i/x%y,i/x/y});
        ranges[i]={first,uint32_t(result.mesh.indices.size())-first};
    }
    return std::move(result.mesh);
}
EditResult cutTest(const Assets &source,Path path,int centre) {
    // Start from a private working image outside the timer. Cut through
    // the stove front across a chosen X seam and Y=64, including the block halos.
    Assets a=source;
    Surfaces part;
    Builder b(a,part,path);
    b.select(0);
    std::set<Key> dirty;
    using Clock=std::chrono::steady_clock;
    auto start=Clock::now();
    unsigned removed=0;
    for(int z=24;z<54;++z)
        for(int y=60;y<68;++y)
            for(int x=centre-4;x<centre+4;++x) {
                Key p{x-int(b.origin.x),y-int(b.origin.y),z-int(b.origin.z)};
                Key k{p[0]/16,p[1]/16,p[2]/16};
                auto base=b.block(k);
                if (!base) continue;
                unsigned &v=a.words[base+p[0]%16+16*(p[1]%16)+256*(p[2]%16)];
                if(!v) continue;
                v=0;
                ++removed;
                dirty.insert(k);
                for(int i=0;i<3;++i) if(p[i]%16==0 || p[i]%16==15) {
                    auto adjacent=k;
                    adjacent[i]+=p[i]%16 ? 1 : -1;
                    if(b.block(adjacent)) dirty.insert(adjacent);
                }
            }
    for(auto k:dirty) b.chunk(k);
    double elapsed=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    require(removed && dirty.size()>=4 && !part.mesh.indices.empty());
    // Verify every untouched block byte-for-byte against a full rebuild.
    Surfaces old,fresh;
    Builder before(source,old,path), after(a,fresh,path);
    before.select(0);
    after.select(0);
    size_t vertex=0,index=0;
    for(int x=0;x<b.dims[0];++x) for(int y=0;y<b.dims[1];++y) for(int z=0;z<b.dims[2];++z) {
        Key key{x,y,z};
        fresh.mesh.vertices.clear();
        fresh.mesh.indices.clear();
        after.chunk(key);
        auto &m=fresh.mesh;
        if (dirty.contains(key)) {
            require(vertex+m.vertices.size()<=part.mesh.vertices.size() && index+m.indices.size()<=part.mesh.indices.size());
            if (!m.vertices.empty())
                require(!std::memcmp(m.vertices.data(),part.mesh.vertices.data()+vertex,m.vertices.size()*sizeof(preview::Vertex)));
            for(auto i:m.indices) require(part.mesh.indices[index++]==i+vertex);
            vertex+=m.vertices.size();
        } else {
            old.mesh.vertices.clear();
            old.mesh.indices.clear();
            before.chunk(key);
            require(m.indices==old.mesh.indices && m.vertices.size()==old.mesh.vertices.size());
            if(!m.vertices.empty()) require(!std::memcmp(m.vertices.data(),old.mesh.vertices.data(),m.vertices.size()*sizeof(preview::Vertex)));
        }
    }
    require(vertex==part.mesh.vertices.size() && index==part.mesh.indices.size());
    return {unsigned(dirty.size()),removed,part.mesh.bytes(),index,elapsed};
}
} // namespace clearing::inspection
