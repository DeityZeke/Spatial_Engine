#include "authored_scene.hpp"
#include "bounds_query.hpp"
#include "records.hpp"
#include "size_comparison.hpp"
#include "space_query.hpp"
#include <bit>
#include <iomanip>
#include <sstream>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace clearing::shared {
namespace {
using Bay=AuthoredScene;
namespace fs=std::filesystem;
void expect(bool test,const char *why) {
    if(!test)throw std::invalid_argument(why);
}
Vec minimum(Vec a,Vec b){return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
Vec maximum(Vec a,Vec b){return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
Vec centre(mvx::Key k){return {k[0]+.5,k[1]+.5,k[2]+.5};}
bool intersects(Box a,Box b) {
    return a.lo.x<b.hi.x && a.hi.x>b.lo.x && a.lo.y<b.hi.y &&
           a.hi.y>b.lo.y && a.lo.z<b.hi.z && a.hi.z>b.lo.z;
}

// All readers use the same rotated native cuts. Measure a convex template
// once per orientation, independently of instance count or placed scale.
struct ShapeInfo {
    ConvexSpace body;
    Box bounds;
    double volume;
    Vec interior;
};
const ShapeInfo &shape(unsigned word) {
    static const auto templates=[] {
        std::array<ShapeInfo,authored::shapeNames.size()*24> result{};
        std::map<mvx::Key,mvx::Block> sample;
        sample[{}][0]=1;
        auto image=inspection::sculpt(sample,{0,1},1);
        auto &w=image.words;
        for(unsigned i=0;i<result.size();++i) {
            auto &s=result[i];
            s.body=ConvexSpace::box({{-.5,-.5,-.5},{.5,.5,.5}});
            auto p=inspection::planes(w,1u|((i/24)<<12)|((i%24)<<20));
            auto get=[&] {return double(std::bit_cast<float>(w.at(p++)));};
            for(unsigned remaining=w.at(p++);remaining;--remaining) {
                Vec n{get(),get(),get()};
                expect(s.body.clip(n,n*(get()/dot(n,n))),"empty shape template");
            }
            s.bounds=s.body.bounds();
            s.volume=s.body.volume();
            for(auto &face:s.body.faces)s.interior=s.interior+face.centre();
            s.interior=s.interior*(1./s.body.faces.size());
        }
        return result;
    }();
    return templates.at(((word>>12)&255)*24+(word>>20));
}
void measure(Bay::Definition &d) {
    auto &obj=d.object;
    d.cubicMetres.resize(obj.palette.size());
    Vec lo{512,512,512},hi{-512,-512,-512};
    obj.each([&](mvx::Key k,unsigned word) {
        auto &s=shape(word);
        d.cubicMetres.at(inspection::materialIndex(word))+=s.volume;
        lo=minimum(lo,centre(k)+s.bounds.lo);
        hi=maximum(hi,centre(k)+s.bounds.hi);
    });
    auto pitch=1./obj.scale;
    for(auto &volume:d.cubicMetres)volume*=pitch*pitch*pitch;
    d.local={lo*pitch,hi*pitch};
    Vec mid=(lo+hi)*.5;
    double best=std::numeric_limits<double>::infinity();
    obj.each([&](mvx::Key k,unsigned word) {
        Vec point=centre(k)+shape(word).interior;
        double distance=dot(point-mid,point-mid);
        if(distance<best){best=distance;d.focus=point*pitch;}
    });
}

Bay::Instance place(const Bay::Placement &p,unsigned slot,const Bay::Definition &d) {
    Bay::Instance item{p.id,slot,p.yaw,{},{}};
    auto frame=item.frame();
    auto a=frame.point(d.local.lo),b=frame.point(d.local.hi);
    Vec size=maximum(a,b)-minimum(a,b);
    auto &top=Bay::counter;
    bool raised=p.x>=top.lo.x && p.x<=top.hi.x && p.z>=top.lo.z && p.z<=top.hi.z;
    Vec bottom{p.x,raised?top.hi.y:SizeComparison::floor,p.z};
    Vec half{size.x*.5,0,size.z*.5};
    item.bounds={bottom-half,bottom-half+size};
    item.origin=item.bounds.lo-minimum(a,b);
    auto [lo,hi]=item.bounds;
    expect(lo.x>=3.1 && hi.x<=7.5 && lo.z>=-5.5 && hi.z<=5.5 && hi.y<=2,
           "object outside the display bay");
    if(raised)expect(lo.x>=top.lo.x && hi.x<=top.hi.x && lo.z>=top.lo.z && hi.z<=top.hi.z,
                     "object overhangs worktop");
    else expect(!overlaps(item.bounds,{top.lo-Vec{0,.9,0},top.hi}),"object crosses worktop");
    return item;
}

// Positive-volume test for the player's axis-aligned body. A quarter
// turn preserves axis alignment. Empty portions of a cell stay passable.
bool touches(const authored::Object &obj,Box body) {
    for(auto &[chunk,block]:obj.chunks) {
        Vec at{chunk[0]*16.,chunk[1]*16.,chunk[2]*16.};
        if(!intersects(body,{at,at+Vec{16,16,16}}))continue;
        auto low=[&](int a){return std::max(0,int(std::floor(body.lo[a]-at[a])));};
        auto high=[&](int a){return std::min(16,int(std::ceil(body.hi[a]-at[a])));};
        for(int z=low(2);z<high(2);++z)
        for(int y=low(1);y<high(1);++y)
        for(int x=low(0);x<high(0);++x) {
            unsigned word=block[x+16*y+256*z];
            if(!word)continue;
            if(!(word&0xff000))return true;
            auto c=at+Vec{x+.5,y+.5,z+.5};
            Box q{body.lo-c,body.hi-c};
            auto &s=shape(word);
            if(!intersects(q,s.bounds))continue;
            auto part=s.body;
            for(Vec axis:{Vec{1,0,0},Vec{0,1,0},Vec{0,0,1}})
                if(!part.clip(axis,q.hi) || !part.clip(axis*(-1),q.lo))break;
            if(!part.faces.empty())return true;
        }
    }
    return false;
}

struct Interval {
    double start,end;
    bool halfspace(double gap,double speed) {
        if(speed==0)return gap>=0;
        if(speed<0)start=std::max(start,gap/speed);
        else end=std::min(end,gap/speed);
        return end>=start;
    }
    bool clip(Box box,Vec p,Vec v) {
        for(int a=0;a<3;++a)
            if(!halfspace(p[a]-box.lo[a],-v[a]) || !halfspace(box.hi[a]-p[a],v[a]))return false;
        return true;
    }
};

std::optional<Bay::Hit> trace(const Bay::Instance &item,const authored::Object &obj,
                             Vec eye,Vec direction,Interval segment,std::span<const mvx::Key> removed={}) {
    auto frame=item.frame();
    Vec p=frame.localPoint(eye)*obj.scale,v=frame.localDirection(direction)*obj.scale;
    auto entry=p+v*segment.start;
    mvx::Key cell;
    for(int a=0;a<3;++a)cell[a]=int(std::floor(entry[a]));
    // Advance only to the next cell boundary. Simultaneous crossings
    // advance all tied axes. An exactly coplanar ray uses the upper cell.
    while(segment.start<=segment.end) {
        std::array<double,3> next;
        for(int a=0;a<3;++a)
            next[a]=v[a]==0?std::numeric_limits<double>::infinity():(cell[a]+(v[a]>0)-p[a])/v[a];
        double exit=std::min({next[0],next[1],next[2]});
        unsigned word=obj.at(cell);
        if(word && !removed.empty()) {
            mvx::Key key{cell[0]&~7,cell[1]&~7,cell[2]&~7};
            if(std::ranges::find(removed,key)!=removed.end())word=0;
        }
        if(word) {
            Interval hit{segment.start,std::min(exit,segment.end)};
            if(hit.end>=hit.start) {
                Vec relative=p-centre(cell);
                bool solid=true;
                if(word&0xff000)for(auto &face:shape(word).body.faces) {
                    if(!hit.halfspace(dot(face.normal,face.vertices.front()-relative),dot(face.normal,v))) {
                        solid=false;
                        break;
                    }
                }
                if(solid)return Bay::Hit{item.id,item.definition,word,cell,hit.start};
            }
        }
        if(exit>segment.end)break;
        for(int a=0;a<3;++a)if(next[a]==exit)cell[a]+=v[a]>0?1:-1;
        segment.start=std::max(segment.start,exit);
    }
    return {};
}

fs::path installedPath() {
    fs::path relative="game/content/objects/scene.txt";
    if(fs::exists(relative))return relative;
    fs::path exe;
#ifdef _WIN32
    wchar_t buffer[32768];
    DWORD n=GetModuleFileNameW(nullptr,buffer,std::size(buffer));
    if(n && n<std::size(buffer))exe=fs::path(buffer).parent_path();
#elif defined(__linux__)
    std::error_code ec;
    exe=fs::read_symlink("/proc/self/exe",ec).parent_path();
#endif
    if(!exe.empty()) {
        if(fs::exists(exe/relative))return exe/relative;
        if(fs::exists(exe/"objects"))return exe/"objects/scene.txt";
    }
    return fs::path(__FILE__).parent_path().parent_path()/"content/objects/scene.txt";
}
} // namespace

fs::path AuthoredScene::folder() {return installedPath().parent_path();}
Bay::Definition AuthoredScene::decodeDefinition(std::string name,const mvx::Bytes &bytes) {
    Definition d{std::move(name),authored::decode(bytes),{},{},{}};
    measure(d);
    return d;
}
double AuthoredScene::fraction(unsigned word) {return shape(word).volume;}
Box AuthoredScene::cellBounds(unsigned word) {return shape(word).bounds;}
Vec AuthoredScene::cellInterior(unsigned word) {return shape(word).interior;}
std::optional<Bay::Hit> AuthoredScene::probe(const Instance &item,const authored::Object &obj,
                                            std::span<const mvx::Key> removed,Vec eye,Vec unit,double reach) {
    Interval span{0,reach};
    if(!span.clip(item.bounds,eye,unit))return {};
    return trace(item,obj,eye,unit,span,removed);
}

Rigid AuthoredScene::Instance::frame() const {
    constexpr Vec z[]={{0,0,1},{1,0,0},{0,0,-1},{-1,0,0}};
    return {origin,z[(yaw+1)%4],{0,1,0},z[yaw]};
}
std::vector<Bay::Placement> AuthoredScene::read(const Path &path) {
    auto bytes=save::read(path);
    expect(bytes.size()<=4096,"display plan too large");
    std::istringstream in(std::string(bytes.begin(),bytes.end()));
    in.imbue(std::locale::classic());
    std::string tag;
    unsigned count;
    expect(in>>tag>>count && tag=="OBJECTS1" && count && count<=capacity,"invalid OBJECTS1 header");
    std::vector<Placement> items(count);
    for(auto &p:items)
        expect(bool(in>>p.id>>p.file>>p.x>>p.z>>p.yaw),"invalid object placement");
    in>>std::ws;
    expect(in.eof(),"trailing placement data");
    return items;
}

AuthoredScene AuthoredScene::admit(const Path &folder,std::span<const Placement> items) {
    expect(!items.empty() && items.size()<=capacity,"expected 1 to 12 objects");
    AuthoredScene scene;
    // Hash parsed values so line endings and decimal formatting are immaterial.
    std::uint64_t stamp=14695981039346656037ull;
    auto append=[&](const auto &bytes) {
        for(auto b:bytes)stamp=(stamp^std::uint8_t(b))*1099511628211ull;
    };
    unsigned chunks=0;
    for(auto &p:items) {
        expect(p.id>0 && p.id<=999999 && p.yaw<4 && std::isfinite(p.x) && std::isfinite(p.z),
               "invalid placement identity, position or orientation");
        expect(p.file.size()>4 && p.file.size()<=80 && p.file.ends_with(".mvx") &&
               p.file.find('.')==p.file.size()-4 &&
               p.file.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.")==std::string::npos,
               "expected a local MVX filename");
        records::Writer placement;
        placement.put(p.id);placement.put(p.yaw);placement.real(p.x);placement.real(p.z);
        placement.put(unsigned(p.file.size()));
        append(placement.data);append(p.file);
        unsigned slot=0;
        while(slot<scene.definitions.size() && scene.definitions[slot].file!=p.file)++slot;
        if(slot==scene.definitions.size()) {
            auto path=folder/p.file;
            expect(fs::is_regular_file(path) && !fs::is_symlink(path),"expected regular MVX file");
            auto data=save::read(path,save::Budget::largeField);
            records::Writer size;
            size.put(unsigned(data.size()));append(size.data);append(data);
            auto &d=scene.definitions.emplace_back(Definition{p.file,authored::decode(data),{},{},{}});
            chunks+=unsigned(d.object.chunks.size());
            expect(chunks<=4096,"more than 4096 distinct display chunks");
            measure(d);
        }
        auto item=place(p,slot,scene.definitions[slot]);
        for(auto &other:scene.instances) {
            expect(other.id!=p.id,"duplicate object identity");
            expect(!overlaps(item.bounds,other.bounds),"overlapping display bounds");
        }
        scene.instances.push_back(item);
    }
    scene.revision=stamp;
    for(auto &item:scene.instances)scene.views.push_back(scene.approach(item));
    return scene;
}

AuthoredScene AuthoredScene::savePlan(const Path &path,std::span<const Placement> items) {
    expect(path.extension()==".txt","use a .txt placement plan");
    auto scene=admit(path.parent_path(),items);
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<"OBJECTS1 "<<items.size()<<'\n'<<std::setprecision(17);
    for(auto &p:items)out<<p.id<<' '<<p.file<<' '<<p.x<<' '<<p.z<<' '<<p.yaw<<'\n';
    auto text=out.str();
    save::publish(path,{reinterpret_cast<const uint8_t *>(text.data()),text.size()});
    return scene;
}
const AuthoredScene &AuthoredScene::installed() {
    static const auto scene=load(installedPath());
    return scene;
}

Walker AuthoredScene::view(unsigned index) const {return views.at(index);}

Vec AuthoredScene::walkingPosition(Vec eye) {
    // Object close-ups can be above the top. The first movement puts the
    // player on the front apron before applying an ordinary collision step.
    if(eye.y!=SizeComparison::standing && eye.x>=counter.lo.x-.25 && eye.x<=counter.hi.x+.25 &&
       eye.z>=counter.lo.z-.25 && eye.z<=counter.hi.z+.25)eye.z=counter.lo.z-.35;
    return eye;
}

Walker AuthoredScene::approach(const Instance &item) const {
    auto [lo,hi]=item.bounds;
    Vec mid=(lo+hi)*.5,extent=hi-lo;
    for(Vec look:{Vec{0,0,1},Vec{0,0,-1},Vec{-1,0,0},Vec{1,0,0}}) {
        double width=look.z?extent.x:extent.z;
        double distance=std::max(width,extent.y);
        auto offset=std::max(.32,distance*1.15)+.5*(look.z?extent.z:extent.x);
        Vec eye=mid-look*offset;
        eye.y=std::clamp(hi.y+.35*distance,.08,1.94);
        if(lo.y>=0) {
            distance=std::max({extent.x,extent.y,extent.z,.025});
            eye=mid-look*(1.60*distance)+Vec{look.z,0,-look.x}*(.30*distance);
            eye.y=std::min(hi.y+.45*distance,1.94);
            if(eye.y==SizeComparison::standing)eye.y+=.001;
        }
        auto pad=walkingPosition(eye);
        if(eye.x<3.1 || eye.x>7.64 || std::abs(eye.z)>7.64 ||
           blocks({pad.x,SizeComparison::standing,pad.z}))continue;
        for(auto focus:{mid,item.frame().point(definitions[item.definition].focus)}) {
            auto d=focus-eye;
            Walker w{eye,std::atan2(d.x,d.z),std::atan2(d.y,std::hypot(d.x,d.z))};
            // Check the same rounded platform position the authority publishes.
            auto local=(w.eye+SizeComparison::origin)-SizeComparison::origin;
            auto hit=target(local,w.forward());
            if(hit && hit->id==item.id)return w;
        }
    }
    throw std::invalid_argument("no clear inspection viewpoint for object "+std::to_string(item.id));
}

std::optional<Bay::Hit> AuthoredScene::target(Vec eye,Vec direction,double reach) const {
    double size=length(direction);
    expect(length(eye)<=64 && std::isfinite(size) && size>=1e-12 &&
           std::isfinite(reach) && reach>=0,"invalid display ray");
    direction=direction*(1./size);
    std::optional<Hit> nearest;
    auto cover=[&](Box b) {
        Interval span{0,reach};
        if(span.clip(b,eye,direction))reach=span.start;
    };
    cover(counter);
    cover(SizeComparison::counter);
    for(auto &sample:SizeComparison::blocks)cover(sample.box());
    for(auto &item:instances) {
        auto h=probe(item,definitions[item.definition].object,{},eye,direction,reach);
        if(h && (!nearest || h->distance<nearest->distance ||
           (h->distance==nearest->distance && h->id<nearest->id))) {
            nearest=h;
            reach=h->distance;
        }
    }
    return nearest;
}

bool AuthoredScene::blocks(Vec eye) const {
    expect(std::isfinite(length(eye)),"invalid display walker");
    Box player{eye-Vec{.25,1.65,.25},eye+Vec{.25,.1,.25}};
    if(intersects(player,{{counter.lo.x,SizeComparison::floor,counter.lo.z},counter.hi}))return true;
    for(auto &item:instances) {
        if(!intersects(player,item.bounds))continue;
        auto f=item.frame();
        auto &obj=definitions[item.definition].object;
        auto a=f.localPoint(player.lo)*obj.scale,b=f.localPoint(player.hi)*obj.scale;
        if(touches(obj,{minimum(a,b),maximum(a,b)}))return true;
    }
    return false;
}
} // namespace clearing::shared
