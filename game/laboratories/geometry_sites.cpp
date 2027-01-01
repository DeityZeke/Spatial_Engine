#include "geometry_sites.hpp"
#include "stove_asset.hpp"
#include "yard.hpp"
#include "carpentry.hpp"
#include "sculpt_arch.hpp"
#include "sculpt_oak.hpp"
#include <cstdio>
#include <variant>

namespace clearing::shared {
namespace geometry {
using namespace inspection;
using Values=std::array<double,8>;
using records::valid;

// Authored geometry and compressed source directories are shared and immutable.
// The server retains only the selected observations and local edit overlays.
const Library &iron() {
    static const Assets source=stoveData(mvx::Bytes(std::begin(stoveBytes),std::end(stoveBytes)));
    static const Library lib(source);
    return lib;
}
const Library &oak() {
    static const Assets source=woodcraft::oldOak();
    static const Library lib(source,true);
    return lib;
}
const Library &stone() {
    static const Assets source=masonry::arch();
    static const Library lib(source,true);
    return lib;
}

struct Surface {
    bool missing{},triangle{},reverse{};
    bool key(int k) {
        if(k=='V')missing=!missing;
        if(k=='X')triangle=!triangle;
        if(k=='R')reverse=!reverse;
        return true;
    }
    Values sample() const {
        spatial::Scene s;
        s.items.push_back({2,Box{{-1,-1,4},{1,1,5}},0});
        s.items.push_back({1,GridBox{{-1024,-1024,4096},{1024,1024,5120}},0});
        if(triangle)s.items.push_back({3,Triangle{{-1,-1,2},{0,1,2},{1,-1,2}},0});
        if(reverse)std::reverse(s.items.begin(),s.items.end());
        if(missing)s.unavailable.push_back({{-1,-1,3},{1,1,3.5}});
        auto hit=s.first({},{0,0,1},8);
        valid(hit.closestKnown.has_value());
        return {double(hit.closestKnown->id),hit.closestKnown->metres,double(hit.complete),
                double(missing),double(triangle),double(reverse)};
    }
};

// Recover the actual occupied word just inside the ray's first boundary.
// Use both directories to check that the packed representation resolves it.
struct Probe {
    unsigned material,shape;
    double range;
};
Probe cast(Vec eye) {
    auto &lib=iron();
    auto &w=lib.source.words;
    double limit=20;
    auto p=lib.pick({},eye,{0,0,-1},limit);
    if(!p)return {};
    p->z-=1.e-9;
    unsigned c[3];
    for(int i=0;i<3;++i)c[i]=unsigned(int(std::floor((*p)[i]*128))-int32_t(w[i]));
    auto slot=c[0]/16+w[4]*(c[1]/16+w[5]*(c[2]/16));
    auto index=c[0]%16+16*(c[1]%16+16*(c[2]%16));
    auto word=lib.packedCell(slot,index);
    valid(word && word==w.at(lib.base(slot)+index));
    return {materialIndex(word),(word>>12)&255,limit};
}
const std::vector<Vec> &targets() {
    // One reachable front ray per material and shape family. The ray
    // positions are selected from the pinned source, not a surrogate hull.
    static const auto list=[]{
        std::map<std::pair<unsigned,bool>,Vec> hits;
        auto &w=iron().source.words;
        for(unsigned y=0;y<w[5]*16;y+=2)for(unsigned x=0;x<w[4]*16;x+=2) {
            Vec eye{(int32_t(w[0])+int(x)+.5)/128.,(int32_t(w[1])+int(y)+.5)/128.,2};
            auto probe=cast(eye);
            if(probe.material)hits.try_emplace(std::pair{probe.material,bool(probe.shape)},eye);
        }
        std::vector<Vec> rays;
        for(auto &[_,v]:hits)rays.push_back(v);
        valid(!rays.empty());
        return rays;
    }();
    return list;
}
struct StoveProbe {
    unsigned index{};
    bool far{};
    bool key(int k) {
        auto n=unsigned(targets().size());
        if(k=='V')far=!far;
        else index=(index+(k=='J'?n-1:1))%n;
        return true;
    }
    Values sample() const {
        auto eye=targets().at(index);
        if(far)eye.z+=10;
        auto hit=cast(eye);
        auto &asset=iron().source;
        return {double(hit.material),double(hit.shape),hit.range,double(index+1),double(targets().size()),
                double(asset.cells[0]),double(asset.shaped[0]),double(far)};
    }
};

Vec front(const Library &lib,Vec eye) {
    double limit=4;
    return lib.pick({},eye,{0,0,-1},limit).value();
}
// Re-extract just the source blocks affected by a reversible edit, including
// adjacent faces whose exposure changes at a block boundary.
struct PatchStudy {
    bool arch{},cut{},alternate{};
    Values result{};
    explicit PatchStudy(bool masonry):arch(masonry) {measure();}
    void measure() {
        auto &lib=arch?stone():iron();
        Vec eye=arch?Vec{.76,.63,1}:Vec{0,.56,2};
        if(!arch)for(auto p:targets())if(cast(p).shape) {eye=p;break;}
        auto point=front(lib,eye);
        unsigned radius=arch && alternate?8:12;
        auto edit=lib.cut({},point,radius);
        auto slots=lib.affected(edit);
        auto path=!arch && alternate?Path::faces:Path::greedy;
        auto triangles=[&](const Damage &d) {
            Ranges ranges;
            auto mesh=stoveSurface(lib.source,path,lib.expand(d),slots,ranges);
            return double(mesh.indices.size()/3);
        };
        auto before=triangles({});
        double limit=4;
        auto after=lib.pick(edit,eye,{0,0,-1},limit);
        result={before,cut?triangles(edit):before,double(slots.size()),cut?lib.removedVolume(edit):0.,
                double(radius),double(cut),double(alternate),cut && after?point.z-after->z:0.};
    }
    bool key(int k) {
        if(k=='X')cut=!cut;
        else alternate=!alternate;
        measure();
        return true;
    }
    Values sample() const {return result;}
};

struct Copies {
    Pages pages;
    unsigned index{};
    Copies() {
        pages.start=unsigned(iron().packed.size());
        pages.limit=yardWords(false);
    }
    bool key(int k) {
        if(k=='J' || k=='K')index=(index+(k=='J'?99:1))%100;
        else {
            auto &lib=iron();
            Damage d;
            if(!pages.copies.contains(index))d=lib.cut({},front(lib,{0,.56,2}),12);
            pages.update(lib,Path::native,index,d);
            pages.writes.clear();
        }
        return true;
    }
    Values sample() const {
        auto depth=[&](unsigned id) {
            auto it=pages.copies.find(id);
            double limit=4;
            auto &lib=iron();
            if(it==pages.copies.end())lib.pick({},{0,.56,2},{0,0,-1},limit);
            else lib.pick(it->second.damage,{0,.56,2},{0,0,-1},limit);
            return limit;
        };
        return {double(index+1),double(pages.copies.size()),double(pages.live()),
                double(iron().packed.size()*4),depth(index),depth((index+1)%100),
                double(pages.copies.contains(index))};
    }
};

struct Cabin {
    World house;
    bool coarse{};
    bool key(int k) {
        if(k=='V')house.apply(clearing::Action::door);
        if(k=='X')house.canopy=!house.canopy;
        if(k=='B')coarse=!coarse;
        return true;
    }
    Values result{};
    void measure() {
        static const Carpentry kit;
        auto placed=kit.place(house,Village{});
        size_t triangles=0;
        for(auto &m:placed)triangles+=(coarse?m.lowCount:m.count)/3;
        auto frame=build(Style::grid,house);
        auto &bands=frame.air.entrance;
        double area=bands.lower.area+bands.upper.area;
        auto hit=frame.geometry.first({0,1.4,-1},{0,0,1},2);
        result={double(placed.size()),double(kit.library.size()),double(triangles),area,
                double(house.opened),double(coarse),double(house.canopy),double(hit.closestKnown.has_value())};
    }
    Values sample() const {return result;}
};

struct Exchange {
    std::array<World,2> sites;
    std::array<Openings,2> air;
    unsigned installed{};
    void rebuild() {
        for(unsigned i=0;i<2;++i)air[i]=build(Style::grid,sites[i],Layout::village).air;
    }
    Exchange() {
        Village seed(Style::grid,2,Village::Start::idle,1,false,true);
        Walker eye;
        auto view=build(Style::grid,seed.current,Layout::village);
        seed.movePanel(1,true,eye,view);
        sites={seed.house(0),seed.house(1)};
        rebuild();
        key('F');
    }
    bool key(int k) {
        auto &owner=sites[installed].panel;
        auto next=std::make_shared<MaterialAssembly>(*owner);
        if(k=='F') {
            if(sites[installed].panelReading().degrees[0]>90)return false;
            next->advance(Panel::first,{.01,2.e9,{{0,0,-.1},{2,3,.3}}});
            owner=std::move(next);
        } else {
            // Relocate the same hot assembly and send the other cabin's
            // racked panel back. Neither physical owner is recreated.
            next->place(Panel::first,Panel::socket(true));
            next->place(Panel::first,Panel::socket(false));
            auto &target=sites[1-installed].panel;
            owner=std::move(target);
            target=std::move(next);
            installed=1-installed;
            rebuild();
        }
        return true;
    }
    void advance() {
        std::array<Shelter,2> rooms{{{sites[0],air[0],{}},{sites[1],air[1],{20,0,0}}}};
        tickShelters(rooms);
    }
    Values sample() const {
        auto &w=sites[installed];
        auto m=w.panel->solid().inventory();
        auto p=w.panelReading();
        return {double(installed+1),m.mass,p.degrees[0],p.degrees[1],sites[0].panelToRoom,sites[1].panelToRoom,
                double(air[0].count),double(air[1].count)};
    }
};

struct Shavings {
    Store store=Store::memoryOnly();
    Damage cut;
    unsigned cuts{},patches{};
    Shavings() {
        static const Store blank=[] {
            auto s=Store::memoryOnly();
            s.trackTimber(oak());
            s.load(oak(),0);
            return s;
        }();
        store=blank;
    }
    bool key(int k) {
        auto &lib=oak();
        auto stock=store.timber(0);
        auto op=WoodEdit::carve;
        auto after=cut;
        if(k=='Y') {
            if(!stock.packet && stock.pooled.mass<.375)return false;
            op=WoodEdit::togglePacket;
        } else if(k=='R') {
            if(stock.packet || cut.empty())return false;
            op=WoodEdit::returnAll;
            after.clear();
        } else {
            if(cuts==2)return false;
            auto p=front(lib,{.005,.63,1});
            after=lib.scoop(cut,p+Vec{cuts?.04:0.,0,0},12,cuts!=0);
        }
        store.transfer(lib,0,stock.revision,op,cut,after,yardWords(true));
        valid(store.load(lib,0)==after);
        if(k=='X')++cuts;
        if(k=='R')cuts=0;
        cut=std::move(after);
        patches=unsigned(lib.affected(cut).size());
        return true;
    }
    Values sample() const {
        auto stock=store.timber(0);
        auto packet=stock.packet?stock.packet->solid().inventory():spatial::Inventory{};
        // The store already integrated the clipped cells when accepting
        // this revision. Reading a gauge must not repeat the clipping.
        return {stock.retained.mass,stock.pooled.mass,packet.mass,stock.pooled.volume+packet.volume,
                double(stock.revision),double(cuts),double(patches)};
    }
};

using Model=std::variant<Surface,StoveProbe,PatchStudy,Copies,Cabin,Exchange,Shavings>;
Model make(Trial id) {
    switch(id) {
    case Trial::closest:return Surface{};
    case Trial::stoveProbe:return StoveProbe{};
    case Trial::stoveFaces:return PatchStudy(false);
    case Trial::stoveCopies:return Copies{};
    case Trial::cabinBuild:{Cabin c;c.measure();return c;}
    case Trial::panelMove:return Exchange{};
    case Trial::archEdit:return PatchStudy(true);
    case Trial::oakStock:return Shavings{};
    default:throw std::invalid_argument("Unknown geometry site");
    }
}
} // namespace geometry

struct GeometrySite::State {
    geometry::Model model;
    std::string_view keys;
    explicit State(Trial id):model(geometry::make(id)) {
        for(auto &s:stations)if(s.id==id)keys=s.keys;
    }
};
GeometrySite::GeometrySite(Trial id):state(std::make_unique<State>(id)) {}
GeometrySite::~GeometrySite()=default;
GeometrySite::GeometrySite(const GeometrySite &s):state(std::make_unique<State>(*s.state)) {}
GeometrySite &GeometrySite::operator=(const GeometrySite &s) {
    if(this!=&s)state=std::make_unique<State>(*s.state);
    return *this;
}
GeometrySite::GeometrySite(GeometrySite &&) noexcept=default;
GeometrySite &GeometrySite::operator=(GeometrySite &&) noexcept=default;
bool GeometrySite::key(int k) {
    if(k<'A' || k>'Z' || state->keys.find(char(k))==std::string_view::npos)return false;
    return std::visit([&](auto &x) {
        if(!x.key(k))return false;
        if constexpr(std::is_same_v<std::decay_t<decltype(x)>,geometry::Cabin>)x.measure();
        return true;
    },state->model);
}
void GeometrySite::advance(unsigned) {
    // Passive inspection never fabricates motion. Only the heated pair
    // has outstanding physical work between edits.
    if(auto pair=std::get_if<geometry::Exchange>(&state->model))pair->advance();
}
geometry::Values GeometrySite::sample() const {
    return std::visit([](const auto &x){return x.sample();},state->model);
}

std::array<std::string,2> geometryLines(Trial t,const geometry::Values &v) {
    auto line=[](const char *fmt,auto...args) {
        char buf[76]{};
        std::snprintf(buf,sizeof(buf),fmt,args...);
        return std::string(buf);
    };
    auto &[a,b,c,d,e,f,g,h]=v;
    switch(t) {
    case Trial::closest:return {
        line("Nearest %s    %.2f m    %s",a==1?"grid":a==2?"box":"triangle",b,c?"Complete":"Incomplete"),
        line("Grid and box tied at 4 m    Sector %s    Order %s",d?"missing":"known",f?"reversed":"forward")};
    case Trial::stoveProbe:return {
        line("%s %.0f    Shape %.0f    Hit %.4f m",a<5?"Cast iron":a<8?"Raised iron":a<9?"Soot":a<12?"Brass":"Ember",a,b,c),
        line("Ray %.0f / %.0f    %.0f cells    %.0f shaped",d,e,f,g)};
    case Trial::archEdit:case Trial::stoveFaces:return {
        line("%s    %.0f patches    Triangles %.0f to %.0f",t==Trial::archEdit?"Pier":g?"Faces":"Greedy",c,a,b),
        line("Radius %.0f cells    Removed %.3f L    Recess %.2f cm",e,d*1000,h*100)};
    case Trial::stoveCopies:return {
        line("Instance %.0f / 100    %.0f private    Overlays %.0f B",a,b,c),
        line("Shared %.0f B    Depth %.4f m    Next %.4f m",d,e,f)};
    case Trial::cabinBuild:return {
        line("%.0f placements    %.0f modules    %.0f %s triangles",a,b,c,f?"coarse":"fine"),
        line("Door %s    Probe %s    Opening %.3f m2    Canopy %s",e?"open":"shut",h?"hit":"clear",d,g?"on":"off")};
    case Trial::panelMove:return {
        line("Cabin %.0f    %.3f kg    Faces %.3f / %.3f C",a,b,c,d),
        line("Heat to rooms %.2f / %.2f J    Gaps %.0f / %.0f",e,f,g,h)};
    case Trial::oakStock:return {
        line("Oak %.4f kg    Loose %.4f kg    Packet %.4f kg",a,b,c),
        line("%.0f cuts    %.4f L    %.0f patches    Revision %.0f",f,d*1000,g,e)};
    default:throw std::invalid_argument("Unknown geometry site");
    }
}
} // namespace clearing::shared
