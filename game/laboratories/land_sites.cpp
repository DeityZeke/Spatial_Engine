#include "land_sites.hpp"
#include "terrain.hpp"
#include "survey_ridge.hpp"
#include "space_query.hpp"
#include <algorithm>
#include <cstdio>
#include <variant>

namespace clearing::shared {
namespace {
using namespace spatial;
using records::valid;
using Values=std::array<double,8>;
using Basin=formations::BasinSite;
using Landscape=formations::Landscape;

// Read the actual rock cells in the historical cave window. Only an air
// face connects two cells. A path outside this window is never assumed.
struct Cave {
    Geology ground{};
    unsigned mark{},extent=1;
    bool key(int k) {
        if(k=='K')mark=(mark+1)%4;
        if(k=='V') {
            static constexpr int widths[]{1000,4000,16000,64000};
            extent=(extent+1)%4;
            Geology next(widths[extent]);
            if(ground.count())valid(next.dig(0,53,int(next.ore().z)));
            ground=std::move(next);
        }
        if(k=='X'){
            int z=int(ground.ore().z);
            return ground.count()?ground.replace(0,53,z):ground.dig(0,53,z);
        }
        return true;
    }
    Values sample() const {
        constexpr int w=96,h=96,d=128,row=w*h;
        auto at=[](int x,int y,int z){return x+32+w*(y-16+h*(z+16));};
        std::vector<Rock> cells(w*h*d);
        ground.fill(-32,16,-16,w,h,d,cells);
        const int goals[]{at(0,53,31),at(23,34,79),at(-6,90,38),at(42,53,36)};
        std::vector<int> next{at(0,68,-13)};
        cells[next.front()]=Rock::unknown;
        auto add=[&](int k) {
            if(cells[k]!=Rock::air)return;
            cells[k]=Rock::unknown;
            next.push_back(k);
        };
        unsigned distance=0;
        size_t consumed=0;
        bool found=false;
        while(consumed<next.size() && !found) {
            size_t end=next.size();
            for(;consumed<end;++consumed) {
                int i=next[consumed],x=i%w,y=i/w%h,z=i/row;
                if(i==goals[mark]){found=true;break;}
                if(x)add(i-1);
                if(x+1<w)add(i+1);
                if(y)add(i-w);
                if(y+1<h)add(i+w);
                if(z)add(i-row);
                if(z+1<d)add(i+row);
            }
            if(!found)++distance;
        }
        return {double(ground.extent()),double(mark),double(found),found?double(distance):0.,
                double(ground.sample(0,53,int(ground.ore().z))),ground.inventory().mass,
                double(ground.sample(-ground.extent()/2,0,0)),double(ground.sample(ground.extent()/2,0,0))};
    }
};

struct Picking {
    Terrain terrain{false,false};
    Walker eye;
    Terrain::Cell copper;
    unsigned pages{};
    Picking() {
        terrain.visit(eye,4);
        copper=terrain.target(eye,Terrain::Picking::provider).value().cell;
    }
    bool key(int k) {
        pages=0;
        if(k=='V')pages=unsigned(terrain.prepare(eye.eye).size());
        if(k=='T')terrain.toggleSection(eye);
        if(k=='C')terrain=Terrain::restore(terrain.checkpoint(eye),eye);
        if(k=='X') {
            auto before=terrain.world().revision();
            if(terrain.world().count())terrain.replace(eye);
            else terrain.excavate(eye);
            return before!=terrain.world().revision();
        }
        return true;
    }
    Values sample() const {
        if(terrain.section) {
            // The closed unit-column section and the centre ray read exactly
            // the same live edits. Do not invent an eye hit in section mode.
            auto &owner=terrain.world();
            auto col=owner.column(copper[0],copper[2]);
            unsigned layers=0,empty=0;
            Rock previous=Rock::unknown;
            for(int y=-owner.depth();y<col.top;++y){
                auto current=owner.sample(col,y);
                layers+=current!=previous;
                empty+=current==Rock::air;
                previous=current;
            }
            return {double(owner.sample(col,copper[1])),double(layers),double(terrain.resident(copper)),
                    double(pages),double(owner.revision()),double(owner.count()),1.,double(empty)};
        }
        auto direct=terrain.target(eye,Terrain::Picking::provider),reuse=terrain.target(eye);
        valid(bool(direct)==bool(reuse));
        if(direct)valid(direct->cell==reuse->cell && direct->kind==reuse->kind &&
                        direct->metres==reuse->metres);
        return {double(direct?direct->kind:Rock::unknown),direct?direct->metres:0.,
                double(terrain.resident(copper)),double(pages),double(terrain.world().revision()),
                double(terrain.world().count()),double(terrain.section),double(bool(direct))};
    }
};

struct Tunnel {
    Basin site{Geology{}};
    bool high{};
    bool key(int k) {
        if(k=='V'){
            if(site.open())return false;
            high=!high;
            return true;
        }
        if(site.open())return site.toggle({0,0,0},{});
        return site.excavate(site.generation(),{10,14,high?2:3,4,false});
    }
    Values sample() const {
        std::array parts{site.space({{-97,0,671},{-95,5,672}}),
                         site.space({{-97,0,672},{-95,5,674}})};
        SpaceGraph graph(parts);
        auto stock=site.receipt();
        return {stock.volume,stock.mass,graph.aperture(0,1).value(),
                site.open()?site.passage.spillHeight():0.,double(high),double(site.open()),
                parts[0].capacity().value(),parts[1].capacity().value()};
    }
};

struct Cuts {
    Basin site{Geology{}};
    bool key(int k) {
        bool ramp=k=='V';
        if(!site.scars().empty() && site.wedgeAt(site.scars().size()-1)==ramp)
            return site.mend(site.generation());
        Vec lo=ramp?Vec{-106.125,-9.75,631.875}:Vec{-106,-9.75,632};
        return site.carve(site.generation(),{lo,lo+Vec{.5,.5,.5}},SIZE_MAX,ramp);
    }
    Values sample() const {
        auto all=Strata::total(site.chips());
        return {all.volume,all.mass,double(site.scars().size()),Strata::total(site.lastReceipt()).volume,
                site.chips()[unsigned(Rock::sand)].volume,site.chips()[unsigned(Rock::clay)].volume,
                double(site.supportCount()),double(!site.scars().empty()&&site.wedgeAt(site.scars().size()-1))};
    }
};

struct Tiles {
    formations::ShapeSpec design{9,0,0,1,4};
    Strata rock{formations::shape_detail::build(design,3)};
    bool key(int k) {
        if(k=='X') {
            if(!rock.cuts().empty())return rock.replace(rock.revision());
            auto hit=rock.first({.07,4,.12},{0,-1,0},8).value();
            return rock.dig(rock.revision(),hit.knot,hit.face.part,.0625);
        }
        if(!rock.cuts().empty())return false;
        if(k=='K')design.curve=(design.curve+1)%3;
        if(k=='V')design.diagonal^=1;
        if(k=='J')design.mask=(design.mask+1)%16;
        rock=Strata(formations::shape_detail::build(design,3));
        return true;
    }
    Values sample() const {
        auto probe=rock.first({.07,4,.12},{0,-1,0},8).value();
        auto stored=Strata::total(rock.stock());
        return {double(design.mask),double(design.diagonal),design.bend(),4.-probe.metres,
                stored.volume,stored.mass,double(probe.knot),double(rock.surface().size())};
    }
};

struct Folds {
    using Ridge=formations::SurveyRidge;
    Basin site{Geology{}};
    Ridge ridge{site,Ridge::Beds::inclined};
    unsigned reloads{};
    bool key(int k) {
        if(k=='X')return ridge.imprint(site);
        if(k=='V')return ridge.dig(site,Ridge::pivot,Ridge::split,.625);
        ridge=Ridge::restore(site,ridge.checkpoint());
        ++reloads;
        return true;
    }
    Values sample() const {
        auto a=Strata::total(ridge.region(0).stock()),b=Strata::total(ridge.region(1).stock());
        auto &l=ridge.region(0).layout();
        return {a.volume,b.volume,a.mass,b.mass,l.dipX,l.dipZ,double(reloads),
                ridge.region(1).column(Ridge::pivot,Ridge::split)->ground};
    }
};

struct Landmarks {
    Terrain land;
    Walker eye;
    unsigned pose{},reloads{};
    static constexpr unsigned views[]{45,43,22};
    Landmarks(){land.visit(eye,views[pose]);}
    const Strata &chart() const {return pose==2?*land.formation():land.basin()->regions[0];}
    bool key(int k) {
        if(k=='K') {
            pose=(pose+1)%3;
            land.visit(eye,views[pose]);
        }
        if(k=='C') {
            land=Terrain::restore(land.checkpoint(eye),eye);
            ++reloads;
        }
        if(k=='X') {
            auto before=chart().revision();
            land.excavate(eye);
            return chart().revision()!=before;
        }
        return true;
    }
    Values sample() const {
        auto hit=land.target(eye,Terrain::Picking::provider);
        auto &s=chart();
        auto stock=Strata::total(s.stock());
        return {double(views[pose]),double(s.cuts().size()),stock.volume,stock.mass,
                hit?hit->metres:0.,double(reloads),double(s.revision()),double(hit && hit->shaped)};
    }
};

Geology regional(unsigned seed){return Geology(4000,384,3701,seed,true);}
struct Climate {
    unsigned pose{},seed=3701;
    bool raised{};
    bool key(int k) {
        if(k=='K')pose=(pose+1)%(Geology::westViews+16);
        if(k=='V')seed=seed==3701?7793:3701;
        if(k=='J')raised=!raised;
        return true;
    }
    Values sample() const {
        auto g=regional(seed);
        // Compare the original sixteen-zone generation and the later
        // altitude-sensitive habitat at the same horizontal position.
        Vec p{};
        if(pose<Geology::westViews)p=g.westView(pose).eye;
        else {
            auto slot=pose-Geology::westViews;
            p={-1500.+1000*(slot%4),0,-1500.+1000*(slot/4)};
        }
        auto t=Geology(4000,384,3701,seed,false).territory(p.x,p.z);
        auto y=g.relief(p.x,p.z)+(raised?100.:0.);
        auto b=g.habitat(p.x,p.z,y);
        return {double(seed),double(pose),double(t.id),t.mixing,y,b.warmth,b.moisture,double(b.id)};
    }
};

struct Regions {
    using Plan=formations::LandscapePlan;
    unsigned tile{},density=100,checks{};
    bool key(int k) {
        if(k=='K')tile=(tile+1)%(Landscape::across*Landscape::across);
        if(k=='V')density=density?0:100;
        if(k=='C')++checks;
        return true;
    }
    Values sample() const {
        Geology g;
        Plan plan(g.seed(),Plan::accepted,density);
        unsigned x=tile%Landscape::across,z=tile/Landscape::across;
        auto a=plan.generate(g,x,z,true);
        valid(a==plan.generate(g,x,z,false));
        auto [lo,hi]=std::minmax_element(a.begin(),a.end(),[](auto p,auto q){
            return p.elevation<q.elevation;
        });
        return {double(x),double(z),double(plan.features().size()),double(density),
                lo->elevation/16.,hi->elevation/16.,double(a.size()),double(checks)};
    }
};

struct Peaks {
    unsigned profile{},index{};
    // Only immutable summary values survive a recipe comparison.
    std::array<std::optional<Values>,8> measured;
    bool key(int k) {
        if(k=='V')index^=1;
        else profile=(profile+1)%4;
        return true;
    }
    Values sample() {
        auto &old=measured[4*index+profile];
        if(old)return *old;
        unsigned seed=index?7793:3701;
        Landscape map(regional(seed),true,true,Landscape::Recipe(profile+1));
        double lo=1e9,hi=-1e9;
        int x=0,z=0,low=0;
        for(int j=0;j<Landscape::n;++j)for(int i=0;i<Landscape::n;++i) {
            double y=map.height(i,j);
            if(y>hi){hi=y;x=i;z=j;}
            lo=std::min(lo,y);
            low+=y<92;
        }
        return *(old=Values{double(seed),double(profile),lo,hi,double(Landscape::x0+x*4),
                           double(Landscape::z0+z*4),double(low),double(Landscape::count)});
    }
};

using Model=std::variant<Cave,Picking,Tunnel,Cuts,Tiles,Folds,Landmarks,Climate,Regions,Peaks>;
Model create(Trial id) {
    switch(id) {
        case Trial::caveSurvey:return Cave{};
        case Trial::signedProbe:return Picking{};
        case Trial::bore:return Tunnel{};
        case Trial::outcrop:return Cuts{};
        case Trial::shapedRidge:return Tiles{};
        case Trial::foldedRidge:return Folds{};
        case Trial::fittedTower:return Landmarks{};
        case Trial::habitat:return Climate{};
        case Trial::regionalTile:return Regions{};
        case Trial::massif:return Peaks{};
        default:throw std::invalid_argument("Invalid land station");
    }
}
} // namespace

struct LandSite::State {
    Model model;
    Values reading;
    explicit State(Trial id):model(create(id)){measure();}
    void measure(){reading=std::visit([](auto &x){return x.sample();},model);}
};
LandSite::LandSite(Trial id):state(std::make_unique<State>(id)){}
LandSite::~LandSite()=default;
LandSite::LandSite(const LandSite &s):state(std::make_unique<State>(*s.state)){}
LandSite &LandSite::operator=(const LandSite &s){
    if(this!=&s)state=std::make_unique<State>(*s.state);
    return *this;
}
LandSite::LandSite(LandSite &&) noexcept=default;
LandSite &LandSite::operator=(LandSite &&) noexcept=default;
bool LandSite::key(int k) {
    if(!std::visit([&](auto &x){return x.key(k);},state->model))return false;
    state->measure();
    return true;
}
Values LandSite::sample() const{return state->reading;}

std::array<std::string,2> landLines(Trial id,const Values &v) {
    auto material=[](double x){
        valid(x>=0 && x<=unsigned(Rock::unknown));
        return Geology::name(Rock(unsigned(x)));
    };
    auto line=[](const char *format,auto... args) {
        char text[112];
        std::snprintf(text,sizeof(text),format,args...);
        return std::string(text);
    };
    switch(id) {
        case Trial::caveSurvey:{
            constexpr const char *goals[]{"Main chamber","Lower cave","Upper cave","East pocket"};
            valid(v[1]>=0 && v[1]<4);
            return {line("%.0f m world    %s    %s    %.0f steps",v[0],goals[int(v[1])],v[2]?"Connected":"Isolated",v[3]),
                    line("Ore %s    stock %.1f kg    edges %s / %s",v[4]?"present":"removed",v[5],material(v[6]),material(v[7]))};
        }
        case Trial::signedProbe:return {
            v[6]?line("Column %.0f layers    %.0f air cells    sample %s",v[1],v[7],material(v[0])):
                 line("Paired hit %.0f    %s    range %.3f m    cached %s",v[7],material(v[0]),v[1],material(v[2])),
            line("Pages %.0f    revision %.0f    cuts %.0f    section %.0f",v[3],v[4],v[5],v[6])};
        case Trial::bore:return {
            line("Removed %.4f m^3    mass %.2f kg    aperture %.3f m^2",v[0],v[1],v[2]),
            line("Lip %.4f m    high %.0f    open %.0f    voids %.4f / %.4f m^3",v[3],v[4],v[5],v[6],v[7])};
        case Trial::outcrop:return {
            line("Removed %.6f m^3    %.3f kg    cuts %.0f    last %.6f m^3",v[0],v[1],v[2],v[3]),
            line("Sand %.6f    clay %.6f m^3    boxes %.0f    wedge %.0f",v[4],v[5],v[6],v[7])};
        case Trial::shapedRidge:return {
            line("Mask %.0f    diagonal %.0f    bend %.0f    height %.4f m",v[0],v[1],v[2],v[3]),
            line("Cut %.6f m^3    %.4f kg    knot %.0f    faces %.0f",v[4],v[5],v[6],v[7])};
        case Trial::foldedRidge:return {
            line("North %.5f m^3    %.2f kg    south %.5f m^3    %.2f kg",v[0],v[2],v[1],v[3]),
            line("Dip %.4f / %.4f    reloads %.0f    seam %.4f m",v[4],v[5],v[6],v[7])};
        case Trial::fittedTower:return {
            line("View %.0f    cuts %.0f    %.4f m^3    %.2f kg",v[0],v[1],v[2],v[3]),
            line("Range %.3f m    reloads %.0f    revision %.0f    shaped %.0f",v[4],v[5],v[6],v[7])};
        case Trial::habitat:return {
            line("Seed %.0f    view %.0f    territory %.0f    mixing %.3f",v[0],v[1],v[2],v[3]),
            line("Height %.1f m    warmth %.3f    moisture %.3f    habitat %.0f",v[4],v[5],v[6],v[7])};
        case Trial::regionalTile:return {
            line("Tile %.0f / %.0f    features %.0f    density %.0f %%",v[0],v[1],v[2],v[3]),
            line("Range %.2f to %.2f m    paired knots %.0f    repeats %.0f",v[4],v[5],v[6],v[7])};
        case Trial::massif:{
            constexpr const char *names[]{"Uplift","Incised","Rugged","Wild"};
            valid(v[1]>=0 && v[1]<4);
            return {line("Seed %.0f    %s    range %.2f to %.2f m",v[0],names[int(v[1])],v[2],v[3]),
                    line("Peak XZ %.0f / %.0f m    below 92 m %.0f / %.0f",v[4],v[5],v[6],v[7])};
        }
        default:throw std::invalid_argument("Invalid land readout");
    }
}
} // namespace clearing::shared
