#include "voxel_mesh.hpp"
#include <cctype>
#include <charconv>
#include <cstdio>
#include <fstream>
#include <random>
#include <sstream>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace voxel {
namespace {
constexpr int edge=256;
constexpr unsigned maxFaces=2000000, maxBytes=192u<<20;
using spatial::dot;
using spatial::cross;
void check(bool ok,const char *msg) {if(!ok)throw std::runtime_error(msg);}
unsigned material(std::string name) {
    std::transform(name.begin(),name.end(),name.begin(),[](unsigned char c){return char(std::tolower(c));});
    if(name.find("brass")!=std::string::npos || name.find("gold")!=std::string::npos)return 11;
    if(name.find("ember")!=std::string::npos)return 15;
    if(name.find("soot")!=std::string::npos)return 8;
    if(name.find("iron")!=std::string::npos)return 4;
    return 0;
}
int index(std::string_view s,int count) {
    int n=0;
    auto r=std::from_chars(s.data(),s.data()+s.size(),n);
    check(r.ec==std::errc{} && r.ptr==s.data()+s.size() && n && n>=-count && n<=count,
          "Missing or invalid OBJ index");
    return n<0?count+n:n-1;
}
int faceIndex(std::string_view s,int vertices,int uv,int normals) {
    auto slash=s.find('/');
    auto v=index(s.substr(0,slash),vertices);
    if(slash==s.npos)return v;
    s.remove_prefix(slash+1);
    slash=s.find('/');
    if(slash!=0)index(s.substr(0,slash),uv);
    if(slash!=s.npos)index(s.substr(slash+1),normals);
    return v;
}
void triangulate(std::vector<Vec> &points,unsigned m,Mesh &mesh) {
    if(points.size()>3 && points.front()==points.back())points.pop_back();
    check(points.size()>=3 && mesh.size()+points.size()-2<=maxFaces,"Invalid face or too many triangles");
    Vec normal{};
    for(std::size_t j=2;j<points.size();++j)
        normal=normal+cross(points[j-1]-points[0],points[j]-points[0]);
    check(dot(normal,normal)>0,"Degenerate OBJ polygon");
    // A convex ear must not cover another projected corner. Works for either winding.
    auto side=[&](Vec a,Vec b,Vec c){return dot(cross(b-a,c-a),normal);};
    while(points.size()>3) {
        auto size=points.size();
        for(unsigned j=0;j<size;++j) {
            auto i=(j+size-1)%size,k=(j+1)%size;
            Vec a=points[i],b=points[j],c=points[k];
            if(side(a,b,c)<=0)continue;
            bool ear=true;
            for(unsigned u=0;u<size;++u)if(u!=i && u!=j && u!=k) {
                auto p=points[u];
                if(side(a,b,p)>=0 && side(b,c,p)>=0 && side(c,a,p)>=0){ear=false;break;}
            }
            if(!ear)continue;
            mesh.push_back({{a,b,c},m});
            points.erase(points.begin()+j);
            break;
        }
        check(points.size()<size,"Cannot triangulate polygon. Export triangles first");
    }
    check(side(points[0],points[1],points[2])>0,"Degenerate or crossing polygon");
    mesh.push_back({{points[0],points[1],points[2]},m});
}
Key chunk(Key p) {
    for(auto &v:p)v=(v+edge)/16-edge/16;
    return p;
}
unsigned offset(Key p) {return (p[0]&15)+16*(p[1]&15)+256*(p[2]&15);}
bool allowed(Key p) {
    return std::ranges::all_of(p,[](int n){return n>=-edge && n<edge;});
}
std::string header(std::size_t count) {
    std::string s=R"({"version":1,"name":"Voxel object","voxelSize":0.0078125,"palette":[)";
    for(unsigned i=0;i<colors.size();++i) {
        char text[96];
        std::snprintf(text,sizeof(text),"%s{\"name\":\"%s\",\"color\":\"#%06x\"}",i?",":"",names[i],colors[i]);
        s+=text;
    }
    s+=R"(],"pivot":{"position":[0,0,0],"orientationEulerXYZDegrees":[0,0,0]},"chunkSize":16,"chunkCount":)";
    s+=std::to_string(count);
    return s+R"(,"shapeLibrary":"microvoxel-studio-v2","orientationLibrary":"cube-rotations-bfs-xyz-v1","mode":"full"})";
}
}
Mesh parseObj(std::istream &in) {
    std::string line,word;
    std::vector<Vec> vertices,poly;
    Mesh result;
    unsigned m=0,lineNo=0;
    int uv=0,normals=0;
    std::size_t bytes=0;
    try {
        while(std::getline(in,line)) {
            ++lineNo;
            bytes+=line.size()+1;
            check(bytes<=maxBytes && line.size()<65536 && line.find('\0')==line.npos,"Invalid or oversized OBJ");
            if(auto c=line.find('#');c!=line.npos)line.resize(c);
            std::istringstream row(line);
            if(!(row>>word))continue;
            if(word=="v") {
                Vec p;
                check(vertices.size()<maxFaces*2 && row>>p.x>>p.y>>p.z &&
                      (row.eof() || std::isspace(row.peek())) &&
                      std::max({std::abs(p.x),std::abs(p.y),std::abs(p.z)})<=1.e12,
                      "Invalid vertex or too many vertices");
                vertices.push_back(p);
            } else if(word=="f") {
                poly.clear();
                while(row>>word) {
                    check(poly.size()<256,"Polygon too large. Export triangles first");
                    poly.push_back(vertices[faceIndex(word,int(vertices.size()),uv,normals)]);
                }
                triangulate(poly,m,result);
            } else if(word=="usemtl") {
                std::getline(row,word);
                m=material(word);
            } else if(word=="vt")++uv;
            else if(word=="vn")++normals;
        }
        check(!in.bad() && !result.empty(),"OBJ must contain readable faces");
    } catch(const std::runtime_error &e) {
        throw std::runtime_error("OBJ line "+std::to_string(lineNo)+" - "+e.what());
    }
    return result;
}

unsigned Object::at(Key p) const {
    if(!allowed(p))return 0;
    auto it=chunks.find(chunk(p));
    return it==chunks.end()?0:it->second[offset(p)];
}
void Object::put(Key p,unsigned m) {
    check(allowed(p) && m<colors.size(),"Edit exceeds the object bounds or palette");
    auto k=chunk(p);
    auto it=chunks.find(k);
    if(it==chunks.end()) {
        if(!m)return;
        check(cells<10000000,"Cell budget exhausted");
        check(chunks.size()<8192,"Chunk budget exhausted");
        it=chunks.try_emplace(k).first;
    }
    auto &v=it->second[offset(p)];
    if(!v && m){check(cells<10000000,"Cell budget exhausted");++cells;}
    if(v && !m)--cells;
    v=m;
    if(!m && std::ranges::none_of(it->second,[](auto x){return x!=0;}))chunks.erase(it);
}
clearing::inspection::Assets Object::inspection() const {
    return clearing::inspection::sculpt(chunks,{colors.begin(),colors.end()},128);
}

Object raster(const Mesh &mesh,Options cfg) {
    check(!mesh.empty() && mesh.size()<=maxFaces && cfg.cells>=4 && cfg.cells<=maxSide &&
          cfg.material && cfg.material<colors.size(),"Use 4 to 192 cells and palette 1 to 16");
    auto rotate=[&](Vec p){return cfg.zUp?Vec{p.x,p.z,-p.y}:p;};
    double low[3]={1e12,1e12,1e12},high[3]={-1e12,-1e12,-1e12};
    for(auto &[t,m]:mesh) {
        check(m<colors.size(),"Unknown material");
        for(Vec p:{rotate(t.a),rotate(t.b),rotate(t.c)})for(int j=0;j<3;++j) {
            check(std::abs(p[j])<=1e12,"Invalid mesh coordinate");
            low[j]=std::min(low[j],p[j]);
            high[j]=std::max(high[j],p[j]);
        }
    }
    double extent=std::max({high[0]-low[0],high[1]-low[1],high[2]-low[2]});
    check(extent>1e-12,"Empty mesh bounds");
    double scale=(cfg.cells-1)/extent;
    Key dim;
    for(int i=0;i<3;++i)dim[i]=std::clamp(1+int(std::ceil((high[i]-low[i])*scale)),1,int(cfg.cells));
    auto local=[&](Vec p){return (rotate(p)-Vec{low[0],low[1],low[2]})*scale+Vec{.5,.5,.5};};
    auto linear=[&](Key p){return p[0]+dim[0]*(p[1]+dim[1]*p[2]);};
    std::vector<unsigned char> field(dim[0]*dim[1]*dim[2]);
    std::size_t work=0;
    for(auto &[t,m]:mesh) {
        Vec a=local(t.a),b=local(t.b),c=local(t.c),n=cross(b-a,c-a);
        int d=0;
        for(int i=1;i<3;++i)if(std::abs(n[i])>std::abs(n[d]))d=i;
        if(n[d]==0)continue;
        int u=(d+1)%3,v=(d+2)%3;
        Key lo,hi;
        for(int j=0;j<3;++j) {
            lo[j]=std::max(0,int(std::ceil(std::min({a[j],b[j],c[j]})-1-1e-9)));
            hi[j]=std::min(dim[j]-1,int(std::floor(std::max({a[j],b[j],c[j]})+1e-9)));
        }
        work+=(hi[u]-lo[u]+1)*(hi[v]-lo[v]+1);
        check(work<=32000000,"Excessive triangle coverage. Reduce resolution or simplify the mesh");
        // The three coordinate separating axes are the bounds above. Test
        // the face normal and the nine edge cross products against a unit box.
        struct Projection {Vec axis;double min,max;};
        std::array<Projection,10> axes;
        int slot=0;
        auto axis=[&](Vec q) {
            double r=(.5+1e-9)*(std::abs(q.x)+std::abs(q.y)+std::abs(q.z));
            double x=dot(a,q),y=dot(b,q),z=dot(c,q);
            axes[slot++]={q,std::min({x,y,z})-r,std::max({x,y,z})+r};
        };
        axis(n);
        for(Vec e:{b-a,c-b,a-c})for(Vec q:{Vec{1,0,0},Vec{0,1,0},Vec{0,0,1}})axis(cross(e,q));
        Key p;
        for(p[u]=lo[u];p[u]<=hi[u];++p[u])for(p[v]=lo[v];p[v]<=hi[v];++p[v]) {
            // The dominant normal bounds depth variation to one cell on either side.
            double middle=a[d]-((p[u]+.5-a[u])*n[u]+(p[v]+.5-a[v])*n[v])/n[d];
            int k=int(std::floor(middle));
            for(p[d]=std::max(lo[d],k-2);p[d]<=std::min(hi[d],k+2);++p[d]) {
                Vec center{p[0]+.5,p[1]+.5,p[2]+.5};
                bool hit=true;
                for(auto &[q,l,h]:axes) {
                    double value=dot(q,center);
                    if(value<l || value>h){hit=false;break;}
                }
                if(hit)field[linear(p)]=static_cast<unsigned char>(m?m:cfg.material);
            }
        }
    }
    if(cfg.fill) {
        std::vector<int> exterior;
        auto visit=[&](int i){if(!field[i]){field[i]=255;exterior.push_back(i);}};
        for(int axis=0;axis<3;++axis) {
            int u=(axis+1)%3,v=(axis+2)%3;
            Key p;
            for(p[u]=0;p[u]<dim[u];++p[u])for(p[v]=0;p[v]<dim[v];++p[v])
                for(int end:{0,dim[axis]-1}){p[axis]=end;visit(linear(p));}
        }
        for(std::size_t i=0;i<exterior.size();++i) {
            int j=exterior[i],stride=1;
            for(int width:dim) {
                int k=j/stride%width;
                if(k>0)visit(j-stride);
                if(k+1<width)visit(j+stride);
                stride*=width;
            }
        }
    }
    Object out;
    Key p;
    for(p[2]=0;p[2]<dim[2];++p[2])for(p[1]=0;p[1]<dim[1];++p[1])for(p[0]=0;p[0]<dim[0];++p[0]) {
        unsigned value=field[linear(p)];
        if(value!=255 && (value || cfg.fill))
            out.put({p[0]-dim[0]/2,p[1],p[2]-dim[2]/2},value?value:cfg.material);
    }
    check(out.cells>0,"No rasterizable surface");
    return out;
}
Bytes encode(const Object &obj) {
    check(obj.cells>0 && obj.cells<=10000000 && obj.chunks.size()<=8192,"Empty or oversized object");
    auto h=header(obj.chunks.size());
    Bytes out={'M','V','X','1'};
    auto put=[&](unsigned x,int n=4){for(int i=0;i<n;++i)out.push_back(uint8_t(x>>(8*i)));};
    put(unsigned(h.size()));
    out.insert(out.end(),h.begin(),h.end());
    for(auto &[key,b]:obj.chunks) {
        for(int n:key)put(unsigned(n));
        // A full chunk may encode more compactly as raw values.
        unsigned runs=1;
        for(unsigned i=1;i<b.size();++i)runs+=b[i]!=b[i-1];
        if(runs*6>=b.size()*4) {
            put(0,1);put(4096);
            for(auto v:b)put(v);
        } else {
            put(1,1);put(runs);
            for(unsigned i=0,j;i<b.size();i=j) {
                j=i+1;
                while(j<b.size() && b[j]==b[i])++j;
                put(j-i,2);put(b[i]);
            }
        }
    }
    return out;
}
Object decodeAsset(const Bytes &bytes) {
    Reader r{bytes};
    require(r.read()==0x3158564d);
    auto n=r.read();
    require(n<8192 && n<=bytes.size()-8);
    View h(reinterpret_cast<const char *>(bytes.data()+8),n);
    auto count=between(h,"\"chunkCount\":",",");
    unsigned chunks=0;
    auto result=std::from_chars(count.data(),count.data()+count.size(),chunks);
    check(result.ec==std::errc{} && chunks && chunks<=8192 && h==header(chunks),
          "Open an MVX saved by Make Voxel Object. Other palettes or shaped cells are unsupported");
    r.pos+=n;
    Object obj;
    while(chunks--) {
        auto k=r.key();
        for(int v:k)require(v>=-16 && v<16);
        auto block=r.block();
        unsigned used=0;
        for(auto v:block){require(v<colors.size());used+=v!=0;}
        obj.cells+=used;
        require(used && obj.cells<=10000000 && obj.chunks.emplace(k,std::move(block)).second);
    }
    require(r.pos==bytes.size());
    return obj;
}
namespace fs=std::filesystem;
Object open(const Path &file,Options cfg) {
    auto size=fs::file_size(file);
    check(size<=maxBytes,"Source exceeds 192 MiB");
    std::ifstream in(file,std::ios::binary);
    check(bool(in),"Cannot open input file");
    auto ext=file.extension().string();
    std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return char(std::tolower(c));});
    if(ext==".mvx") {
        Bytes b(size,0);
        check(bool(in.read(reinterpret_cast<char *>(b.data()),b.size())),"Cannot read MVX");
        return decodeAsset(b);
    }
    check(ext==".obj","Convert this mesh with the Blender bridge first");
    return raster(parseObj(in),cfg);
}
void save(const Object &obj,const Path &file,bool replace) {
    auto ext=file.extension().string();
    std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return char(std::tolower(c));});
    check(ext==".mvx","Output must use the .mvx extension");
    auto bytes=encode(obj);
    check(decodeAsset(bytes).cells==obj.cells,"Cannot validate the output");
    auto dir=file.parent_path()/("mvx-tmp-"+std::to_string(std::random_device{}()));
    check(fs::create_directory(dir),"Unable to create output staging folder");
    auto temp=dir/"new.mvx";
    try {
        std::ofstream f(temp,std::ios::binary);
        f.write(reinterpret_cast<const char *>(bytes.data()),bytes.size());
        f.close();
        check(bool(f),"Failed to write the output");
#ifdef _WIN32
        check(MoveFileExW(temp.c_str(),file.c_str(),replace?MOVEFILE_REPLACE_EXISTING:0)!=0,
              "Cannot publish the MVX. Check the destination or choose a new name");
#else
        if(replace)fs::rename(temp,file);
        else {fs::create_hard_link(temp,file);fs::remove(temp);}
#endif
    } catch(...) {
        std::error_code ec;
        fs::remove(temp,ec);fs::remove(dir,ec);
        throw;
    }
    std::error_code ec;
    fs::remove(dir,ec);
}
}
