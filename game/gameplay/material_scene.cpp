#include "material_scene.hpp"
#include "bounds_query.hpp"
#include "rigid_body.hpp"
#include <iomanip>
#include <mutex>
#include <sstream>

namespace clearing::shared {
namespace {
using M=MaterialScene;
using A=AuthoredScene;
using records::valid;
using Stock=M::Stock;
using Material=M::Material;
constexpr std::array<std::string_view,unsigned(Material::count)> names{"timber","iron","brass","ceramic","plant",
    "granite","basalt","limestone","sandstone","slate","obsidian","marble","quartz","shale","iron_ore","clay","sand","cloth"};
constexpr std::array<double,names.size()> densities{Timber::density,7200,8500,2350,600,
    2700,2950,2450,2250,2750,2400,2680,2650,2480,4100,1850,1580,260}; // game recipes, kg/m3
constexpr unsigned legacyKinds=5,extended=0x3254414d; // MAT2
constexpr unsigned magic=0x3154414d; // MAT1
constexpr unsigned textile=0x3354414d,mineralKinds=17; // MAT3
constexpr double gravity=9.81;
void expect(bool ok,std::string_view why) {
    if(!ok)throw std::invalid_argument(std::string(why));
}
bool close(double a,double b) {
    return std::abs(a-b)<=1.e-11*(1+std::abs(a)+std::abs(b));
}
void add(Stock &to,const Stock &from) {
    for(unsigned i=0;i<names.size();++i)to.cubicMetres[i]+=from.cubicMetres[i];
}
struct Recipe {
    std::vector<Material> bindings;
    std::optional<Vec> focus;
    Stock initial;
    unsigned feet{};
};
mvx::Bytes readAsset(const std::string &file){
    auto dir=A::folder();
    if(file.starts_with("parts/"))expect(file.size()>10 && !std::filesystem::is_symlink(dir/"parts"),"Invalid parts folder");
    auto path=dir/file;
    expect(std::filesystem::is_regular_file(path) && !std::filesystem::is_symlink(path),"Missing "+file);
    return save::read(path,save::Budget::largeField);
}
struct Library {
    M::Catalogue scene;
    mutable std::mutex lock;
    mutable std::map<unsigned,std::weak_ptr<const authored::Object>> loaded;
    std::vector<M::Id> beforeAsset;
    std::vector<Recipe> recipes;
    std::vector<M::Id> revisions;
    Library() {
        auto dir=A::folder();
        auto path=dir/"materials.txt";
        constexpr auto manifestBytes=4u*1024*1024;
        expect(std::filesystem::file_size(path)<=manifestBytes,"Oversized material manifest");
        auto bytes=save::read(path,save::Budget::largeField);
        expect(bytes.size()<=manifestBytes,"Oversized material manifest");
        std::istringstream in(std::string(bytes.begin(),bytes.end()));
        in.imbue(std::locale::classic());
        std::string label;
        unsigned count;
        // Registered definitions have a separate budget from placed objects.
        // Leave room for authored additions without replacing saved indices.
        constexpr unsigned maxDefinitions=65535;
        expect(in>>label>>count && label=="MATERIALS1" && count && count<=maxDefinitions,"Invalid material manifest");
        // Fingerprint the parsed physical contract and native source bytes.
        // Never bind a material from an RGB value or palette label.
        std::uint64_t hash=14695981039346656037ull;
        auto append=[&](const auto &data){for(auto b:data)hash=(hash^uint8_t(b))*1099511628211ull;};
        for(unsigned i=0;i<count;++i) {
            unsigned n;
            std::string file;
            expect(in>>file>>n && n && n<=24 && file.size()>4 && file.size()<=80 && file.ends_with(".mvx") &&
                   file.find('.')==file.size()-4 &&
                   file.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.",file.starts_with("parts/")?6:0)==std::string::npos,
                   "Invalid material definition");
            expect(scene.byFile.emplace(file,i).second,"Duplicate MVX definition");
            // Stream validation, including the previous ordered pin. Drop
            // the temporary object before inspecting the next file.
            auto asset=readAsset(file);
            auto d=A::decodeDefinition(file,asset);
            auto chunks=unsigned(d.object.chunks.size());
            expect(chunks<=M::workingChunks,"Definition exceeds workshop geometry budget");
            scene.definitions.push_back({file,d.local,d.focus,d.object.cells,d.object.scale,chunks});
            auto &recipe=recipes.emplace_back();
            recipe.bindings.resize(d.object.palette.size(),Material::count);
            for(unsigned j=0;j<n;++j) {
                unsigned id;
                expect(in>>id>>label && id && id<recipe.bindings.size() && recipe.bindings[id]==Material::count,
                       "Invalid or duplicate material slot for "+file);
                auto kind=std::ranges::find(names,label);
                expect(kind!=names.end(),"Unknown physical material "+label);
                recipe.bindings[id]=Material(kind-names.begin());
            }
            records::Writer spec;
            spec.put(unsigned(file.size()));spec.put(unsigned(asset.size()));
            for(unsigned slot=1;slot<recipe.bindings.size();++slot) {
                auto m=recipe.bindings[slot];
                // Prefix pins reserve code 5 for an unused slot forever.
                spec.put(m==Material::count?legacyKinds:unsigned(m)+(unsigned(m)>=legacyKinds));
                if(m==Material::count) {
                    expect(!d.cubicMetres[slot],"Unbound slot "+std::to_string(slot)+" in "+file);
                } else {
                    spec.real(M::density(m));
                    recipe.initial.cubicMetres[unsigned(m)]+=d.cubicMetres[slot];
                }
            }
            append(spec.data);append(file);beforeAsset.push_back(hash);append(asset);
            revisions.push_back(hash);
            d.object.each([&](mvx::Key k,unsigned word) {
                if(k[1]<=d.local.lo.y*d.object.scale &&
                   close(k[1]+.5+A::cellBounds(word).lo.y,d.local.lo.y*d.object.scale))++recipe.feet;
            });
            valid(recipe.feet && recipe.initial.kg()>0);
        }
        // Optional framing in fractions of the placed bounds, measured
        // from the approach side. This never contributes physical state.
        in>>std::ws;
        if(!in.eof()) {
            unsigned views;
            expect(in>>label>>views && label=="FOCUS1" && views<=count,"Invalid focus table");
            for(unsigned i=0;i<views;++i) {
                Vec f;
                expect(in>>label>>f.x>>f.y>>f.z && f.x>=0 && f.x<=1 && f.y>=0 && f.y<=1 &&
                       f.z>=0 && f.z<=1,"Invalid framing point");
                auto it=scene.byFile.find(label);
                expect(it!=scene.byFile.end() && !recipes[it->second].focus,"Duplicate or unknown framing entry");
                recipes[it->second].focus=f;
            }
            in>>std::ws;
        }
        expect(in.eof(),"Unexpected material data");
        scene.revision=hash;
    }
};
const Library &catalog() {static const Library c;return c;}
Vec minimum(Vec a,Vec b) {return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
Vec maximum(Vec a,Vec b) {return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
// Only the pivot is serialized. Rebuild transverse bounds directly from
// it so an off-centre cut object never drifts by a round-off step.
void horizontal(A::Instance &item,Vec pivot) {
    item.origin.x=pivot.x;item.origin.z=pivot.z;
    auto local=M::library().definitions[item.definition].local;
    auto a=item.frame().point(local.lo),b=item.frame().point(local.hi);
    item.bounds.lo.x=std::min(a.x,b.x);item.bounds.hi.x=std::max(a.x,b.x);
    item.bounds.lo.z=std::min(a.z,b.z);item.bounds.hi.z=std::max(a.z,b.z);
}
A::Instance instance(const M::Placement &p) {
    auto &defs=M::library().definitions;
    expect(p.id && p.id<=999999 && p.definition<defs.size() && p.yaw<4 &&
           std::isfinite(p.x) && std::isfinite(p.z),"Invalid workshop placement");
    A::Instance item{p.id,p.definition,p.yaw,{},{}};
    auto frame=item.frame();
    auto local=defs[p.definition].local;
    Vec a=frame.point(local.lo),b=frame.point(local.hi);
    auto size=maximum(a,b)-minimum(a,b);
    auto lo=Vec{p.x-size.x*.5,M::height,p.z-size.z*.5},hi=lo+size;
    expect(lo.x>=2.90 && hi.x<=4.45 && lo.z>=-4.70 && hi.z<=-.85 && hi.y<=2.75,
           "Outside workshop pad (try turning a wide piece)");
    item.origin=lo-minimum(a,b);
    item.bounds={lo,hi};
    horizontal(item,item.origin);
    return item;
}
mvx::Key region(mvx::Key k) {return {k[0]&~7,k[1]&~7,k[2]&~7};}
bool intersects(Box b,Vec p,Vec unit,double &reach) {
    double start=0,end=reach;
    for(int k=0;k<3;++k) {
        if(!unit[k]) {
            if(p[k]<b.lo[k] || p[k]>b.hi[k])return false;
        } else {
            double a=(b.lo[k]-p[k])/unit[k],z=(b.hi[k]-p[k])/unit[k];
            start=std::max(start,std::min(a,z));end=std::min(end,std::max(a,z));
            if(end<start)return false;
        }
    }
    reach=start;
    return true;
}
Box column(const M::Item &item) {
    auto b=item.pose.bounds;
    b.lo.y=0;
    return b;
}
bool airborne(const M::Item &item) {return !item.supported && item.pose.bounds.lo.y>0;}
constexpr unsigned maxFallSteps=22; // ceil(60 sqrt(2 × 0.65 / 9.81))
}

const M::Catalogue &MaterialScene::library() {return catalog().scene;}
M::Geometry MaterialScene::acquire(unsigned index) {
    auto &c=catalog();
    std::lock_guard guard(c.lock);
    auto &file=c.scene.definitions.at(index).file;
    if(auto it=c.loaded.find(index);it!=c.loaded.end())
        if(auto held=it->second.lock())return held;
    std::erase_if(c.loaded,[](auto &entry){return entry.second.expired();});
    auto asset=readAsset(file);
    auto hash=c.beforeAsset[index];
    for(auto b:asset)hash=(hash^uint8_t(b))*1099511628211ull;
    expect(hash==c.revisions[index],"Definition changed after admission "+file);
    auto object=std::make_shared<const authored::Object>(authored::decode(asset));
    c.loaded[index]=object;
    return object;
}
unsigned MaterialScene::resident(){
    auto &c=catalog();
    std::lock_guard guard(c.lock);
    return unsigned(std::ranges::count_if(c.loaded,[](auto &p){return !p.second.expired();}));
}
void MaterialScene::checkWorkingSet(const View &view){
    unsigned chunks=0;
    for(auto it=view.items.begin();it!=view.items.end();++it){
        unsigned id=it->pose.definition;
        if(std::none_of(view.items.begin(),it,[&](auto &p){return p.pose.definition==id;}))
            chunks+=library().definitions.at(id).chunks;
        expect(chunks<=workingChunks,"Selection exceeds 4096 distinct geometry chunks");
    }
}
M::Id MaterialScene::fingerprint() {return library().revision;}
Material MaterialScene::binding(unsigned d,unsigned palette) {return catalog().recipes.at(d).bindings.at(palette);}
double MaterialScene::density(Material m) {return densities.at(unsigned(m));}
double MaterialScene::Stock::kg() const {
    double total=0;
    for(unsigned i=0;i<densities.size();++i)total+=cubicMetres[i]*densities[i];
    return total;
}
M::Plan MaterialScene::defaults() {return readPlan(A::folder()/"workshop.plan");}
M::Plan MaterialScene::readPlan(const Path &path) {
    auto bytes=save::read(path);
    expect(bytes.size()<=4096,"Oversized workshop plan");
    std::istringstream in(std::string(bytes.begin(),bytes.end()));
    in.imbue(std::locale::classic());
    unsigned count;
    std::string name;
    expect(in>>name>>count && name=="WORKSHOP1" && count<=capacity,"Invalid workshop header");
    Plan sites(count);
    auto &defs=library().byFile;
    for(auto &p:sites) {
        expect(bool(in>>p.id>>name>>p.x>>p.z>>p.yaw),"Malformed workshop placement");
        auto it=defs.find(name);
        expect(it!=defs.end(),"Unknown workshop definition "+name);
        p.definition=it->second;
    }
    in>>std::ws;
    expect(in.eof(),"Unexpected workshop data");
    validate(sites);
    return sites;
}
void MaterialScene::savePlan(const Path &path,const Plan &sites) {
    validate(sites);
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<"WORKSHOP1 "<<sites.size()<<'\n'<<std::setprecision(17);
    for(auto &p:sites)out<<p.id<<' '<<library().definitions[p.definition].file<<' '<<p.x<<' '<<p.z<<' '<<p.yaw<<'\n';
    auto text=out.str();
    save::publish(path,{reinterpret_cast<const uint8_t *>(text.data()),text.size()});
}
void MaterialScene::validate(const Plan &sites) {
    expect(!sites.empty() && sites.size()<=capacity,"Use 1 to 6 workshop pieces");
    View selected;
    for(unsigned i=0;i<sites.size();++i) {
        auto &item=selected.items.emplace_back();
        item.pose=instance(sites[i]);
        auto b=item.pose.bounds;
        for(unsigned j=0;j<i;++j) {
            expect(sites[j].id!=sites[i].id,"Duplicate workshop identity");
            auto a=instance(sites[j]).bounds;
            // Keep a separate access lane along +X even after a drop.
            expect(a.hi.z+.02<=b.lo.z || a.lo.z>=b.hi.z+.02,"Overlap in workshop access lane");
        }
    }
    checkWorkingSet(selected);
}
MaterialScene::MaterialScene(const Plan &sites) {
    validate(sites);
    owners.reserve(sites.size());
    for(auto &p:sites) {
        auto &r=catalog().recipes.at(p.definition);
        auto &owner=owners.emplace_back();
        owner.cells=acquire(p.definition);
        owner.item.pose=instance(p);
        owner.item.kg=r.initial.kg();
        owner.remaining=r.initial;
        owner.feet=r.feet;
    }
}
Box MaterialScene::support(const Item &item) {
    auto b=column(item);
    b.hi.y=height;
    return b;
}
bool MaterialScene::blocks(Vec from,Vec to) const {
    auto eye=from-origin,delta=to-from;
    double reach=1;
    if(!intersects({{2.9,0,-4.7},{4.45,2.75,-.85}},eye,delta,reach))return false;
    reach=length(delta);
    Vec unit=reach?delta*(1./reach):Vec{0,0,1};
    for(auto &o:owners) {
        auto &item=o.item;
        if((item.supported && intersects(support(item),eye,unit,reach)) ||
           (airborne(item) && intersects(column(item),eye,unit,reach)))return true;
        if(A::probe(item.pose,*o.cells,item.cuts,eye,unit,reach))return true;
    }
    return false;
}
std::optional<A::Hit> MaterialScene::target(const View &v,const Walker &w) {
    auto eye=w.eye-origin,d=w.forward();
    if(!(eye.x>=2.8 && eye.x<=8. && eye.y>0 && eye.y<=5 && eye.z>=-5.5 && eye.z<=-.5 &&
         std::isfinite(length(d))))return {};
    double reach=4.5;
    for(auto &item:v.items)if(item.supported)intersects(support(item),eye,d,reach);
    std::optional<A::Hit> hit;
    for(auto &item:v.items) {
        auto object=acquire(item.pose.definition);
        if(auto h=A::probe(item.pose,*object,item.cuts,eye,d,reach)) {
            if(!hit || h->distance<reach || (h->distance==reach && h->id<hit->id)) {
                hit=h;reach=h->distance;
            }
        }
    }
    return hit;
}

Walker MaterialScene::approach(unsigned index) const {
    auto v=view(0);
    auto &item=v.items.at(index);
    auto &p=item.pose;
    auto &d=library().definitions[p.definition];
    auto b=p.bounds;
    auto extent=b.hi-b.lo;
    double size=std::max({extent.y,extent.z,.05});
    auto mid=(b.lo+b.hi)*.5;
    // An oblique sightline avoids coplanar rays down the central cell
    // seam of symmetric pieces. Keep it inside the piece's access lane.
    // Inspect a thin cross section from above. Leave extra framing space
    // when a target is well above the middle, e.g. over an arch opening.
    auto f=catalog().recipes[p.definition].focus.value_or(Vec{.5,.5,.5});
    bool flat=extent.y<size*.25;
    double distance=flat?.68:f.y>.8?1.72:1.35;
    Vec eye{b.hi.x+size*distance,b.hi.y+size*(flat?1.3:.35),mid.z+extent.z*.22};
    auto aim=[&](Vec focus){
        auto ray=focus-eye;
        return Walker{eye+origin,std::atan2(ray.x,ray.z),std::atan2(ray.y,std::hypot(ray.x,ray.z))};
    };
    auto w=aim(b.lo+Vec{f.x*extent.x,f.y*extent.y,f.z*extent.z});
    if(auto h=target(v,w);h && h->id==p.id)return w;
    w=aim(p.frame().point(d.focus));
    if(auto h=target(v,w);h && h->id==p.id)return w;
    // A deep hole can uncover the old aim point. Keep a fresh approach
    // useful even on a narrow, partly cut piece.
    auto &object=*owners.at(index).cells;
    for(auto &[chunk,block]:object.chunks)for(int i=0;i<4096;++i)if(block[i]) {
        mvx::Key k{chunk[0]*16+i%16,chunk[1]*16+i/16%16,chunk[2]*16+i/256};
        if(std::ranges::find(item.cuts,region(k))!=item.cuts.end())continue;
        auto point=Vec{k[0]+.5,k[1]+.5,k[2]+.5}+A::cellInterior(block[i]);
        return aim(p.frame().point(point*(1./object.scale)));
    }
    throw std::logic_error("empty workshop piece");
}

bool MaterialScene::debit(Owner &o,mvx::Key key,Stock &stock) {
    auto &item=o.item;
    if(item.cuts.size()>=maxCuts || region(key)!=key || airborne(item) ||
       std::ranges::find(item.cuts,key)!=item.cuts.end())return false;
    for(int c:key)if(c<-256 || c>248)return false;
    auto &d=library().definitions[item.pose.definition];
    auto &map=catalog().recipes[item.pose.definition].bindings;
    auto &obj=*o.cells;
    auto remaining=o.remaining;
    unsigned feet=o.feet;
    double pitch=1./obj.scale;
    double scale=pitch*pitch*pitch;
    Stock removed;
    for(int z=key[2];z<key[2]+8;++z)
    for(int y=key[1];y<key[1]+8;++y)
    for(int x=key[0];x<key[0]+8;++x)if(auto word=obj.at({x,y,z})) {
        auto slot=unsigned(map[inspection::materialIndex(word)]);
        removed.cubicMetres[slot]+=A::fraction(word)*scale;
        if(y<=d.local.lo.y*obj.scale && close(y+.5+A::cellBounds(word).lo.y,d.local.lo.y*obj.scale))--feet;
    }
    // A manufactured piece stays one rigid unit on the vertical guide.
    // Preserve at least one true contact at its admitted bottom elevation.
    if(!feet || !(removed.kg()>0))return false;
    for(unsigned i=0;i<names.size();++i) {
        auto &left=remaining.cubicMetres[i];
        left-=removed.cubicMetres[i];
        if(left< -1.e-14)return false;
        if(left<0)left=0;
    }
    if(!(remaining.kg()>0))return false;
    item.cuts.push_back(key); // last potentially throwing operation
    o.feet=feet;
    item.kg=remaining.kg();
    o.remaining=remaining;
    stock=removed;
    return true;
}

bool MaterialScene::cut(Id player,const Walker &w,unsigned id) {
    if(!player || source || serial>=UINT32_MAX-512)return false;
    auto h=target(view(player),w);
    if(!h || h->id!=id)return false;
    for(auto &o:owners)if(o.item.pose.id==id) {
        if(!debit(o,region(h->cell),parcel))return false;
        source=id;
        carrier=player;
        ++serial;
        return true;
    }
    return false;
}
void MaterialScene::leave(Id player) {
    if(player && player==carrier){carrier=0;++serial;}
}
bool MaterialScene::collect(Id player,const Walker &w) {
    if(!player || !source || carrier || serial>=UINT32_MAX-512)return false;
    auto h=target(view(player),w);
    if(!h || h->id!=source)return false;
    carrier=player;
    ++serial;
    return true;
}
bool MaterialScene::deliver(Id player,const Walker &w) {
    if(!player || player!=carrier)return false;
    // The labelled salvage rack at the yard receives the exact parcel.
    // It is not an uncut tree beam and never credits the saw's beam slots.
    auto local=w.eye-origin;
    auto delta=Vec{-1.85,.9,-3.25}-local;
    if(!(local.z< -3.25 && length(delta)<=5.5 && dot(w.forward(),delta)>=.87*length(delta)))return false;
    add(stored,parcel);
    source=0;carrier=0;parcel={};++serial;
    return true;
}
bool MaterialScene::release(const Walker &w,unsigned id,std::span<const Vec> eyes) {
    if(serial>=UINT32_MAX-512)return false;
    auto h=target(view(0),w);
    if(!h || h->id!=id)return false;
    for(auto &o:owners)if(o.item.pose.id==id) {
        auto &item=o.item;
        if(!item.supported)return false;
        auto b=column(item);
        if(b.contains(w.eye-origin))return false;
        for(auto p:eyes)if(b.contains(p-origin))return false;
        item.supported=false;
        item.releaseAt=unsigned(item.cuts.size());
        ++serial;
        return true;
    }
    return false;
}
bool MaterialScene::active() const {
    for(auto &o:owners)if(airborne(o.item))return true;
    return false;
}
void MaterialScene::fall(Item &i) {
    // The guide removes all rotational and horizontal degrees of freedom.
    // A mass-equivalent upright box reaches the same horizontal plane at
    // the actual lowest point. It never supplies ray or material quantities.
    auto &b=i.pose.bounds;
    mechanics::Body3 proxy;
    proxy.id=i.pose.id;
    proxy.material=1;
    proxy.shape=mechanics::Solid::box;
    proxy.size=b.hi-b.lo;
    proxy.density=i.kg/(proxy.size.x*proxy.size.y*proxy.size.z);
    proxy.pose.origin=(b.lo+b.hi)*.5;
    proxy.velocity.y=i.speed;
    auto result=proxy.onPlane(World::step,{0,-gravity,0},{0,1,0},0,{});
    double previous=b.lo.y;
    b.lo.y=result.hits?0:proxy.pose.origin.y-proxy.size.y*.5;
    b.hi.y=b.lo.y+proxy.size.y;
    i.pose.origin.y+=b.lo.y-previous;
    i.speed=proxy.velocity.y;
    i.lossJ+=result.lossJ+result.captureJ;
    ++i.ticks;
}
void MaterialScene::advance() {
    if(!active())return;
    // Stage the entire moving set before changing any accepted pose.
    std::array<Item,capacity> staged;
    for(unsigned i=0;i<owners.size();++i)if(airborne(owners[i].item)) {
        auto &prior=owners[i].item;
        auto &next=staged[i];
        next.pose=prior.pose;next.speed=prior.speed;next.kg=prior.kg;
        next.ticks=prior.ticks;next.lossJ=prior.lossJ;
        fall(next);
    }
    for(unsigned i=0;i<owners.size();++i)if(airborne(owners[i].item)) {
        auto &to=owners[i].item;
        auto &next=staged[i];
        to.pose=next.pose;to.speed=next.speed;to.ticks=next.ticks;to.lossJ=next.lossJ;
    }
    ++serial;
}
M::View MaterialScene::view(Id player) const {
    View v;
    v.revision=serial;
    v.items.reserve(owners.size());
    for(auto &o:owners)v.items.push_back(o.item);
    v.carrying=player && player==carrier;
    v.waiting=source && !carrier;
    v.source=source;
    v.parcelKg=parcel.kg();
    v.storedKg=stored.kg();
    return v;
}
void MaterialScene::writeView(records::Writer &w,const View &v) {
    w.put(v.revision);w.put(v.source);w.put(v.carrying);w.put(v.waiting);
    w.real(v.parcelKg);w.real(v.storedKg);
    w.put(unsigned(v.items.size()));
    for(auto &item:v.items) {
        auto &p=item.pose;
        w.put(p.id);w.put(p.definition);w.put(p.yaw);
        w.vec(p.origin);
        w.put(item.supported);w.put(item.ticks);w.put(item.releaseAt);
        w.real(item.kg);w.real(item.speed);w.real(item.lossJ);
        w.put(unsigned(item.cuts.size()));
        for(auto key:item.cuts) {
            // 64 possible aligned cells on each axis.
            unsigned packed=0;
            for(int c:key)packed=packed*64+unsigned((c+256)/8);
            w.put(packed);
        }
    }
}
namespace {
M::View decodeView(records::Reader &r) {
    M::View v;
    auto flag=[&]{unsigned x=r.get();valid(x<=1);return x!=0;};
    v.revision=r.get();v.source=r.get();v.carrying=flag();v.waiting=flag();
    v.parcelKg=r.real();v.storedKg=r.real();
    auto count=r.get();
    valid(count && count<=M::capacity);
    v.items.resize(count);
    for(auto &item:v.items) {
        auto &p=item.pose;
        p.id=r.get();p.definition=r.get();p.yaw=r.get();
        valid(p.yaw<4 && p.definition<M::library().definitions.size());
        p.origin=r.vec();
        item.supported=flag();item.ticks=r.get();item.releaseAt=r.get();
        item.kg=r.real();item.speed=r.real();item.lossJ=r.real();
        auto n=r.get();
        valid(n<=M::maxCuts && item.ticks<=maxFallSteps && item.releaseAt<=n);
        item.cuts.resize(n);
        for(auto &key:item.cuts) {
            auto word=r.get();
            valid(word<(1u<<18));
            for(int i=2;i>=0;--i){key[i]=int(word&63)*8-256;word>>=6;}
        }
    }
    return v;
}
}

M MaterialScene::reconstruct(const View &v) {
    valid(v.revision<=UINT32_MAX-256 && !(v.carrying && v.waiting) &&
          (!(v.carrying || v.waiting) || v.source));
    Plan sites;
    for(auto &i:v.items) {
        auto &p=i.pose;
        auto b=library().definitions.at(p.definition).local;
        auto at=p.frame().point((b.lo+b.hi)*.5);
        sites.push_back({p.id,p.definition,at.x,at.z,p.yaw});
    }
    M next(sites);
    next.serial=v.revision;
    unsigned events=0,mostTicks=0;
    for(size_t i=0;i<v.items.size();++i) {
        auto &item=v.items[i];
        auto &o=next.owners[i];
        auto &current=o.item;
        auto remove=[&](unsigned index) {
            Stock portion;
            valid(debit(o,item.cuts[index],portion));
            if(item.pose.id==v.source && index+1==item.cuts.size()) {
                next.source=v.source;
                next.parcel=portion;
                ++events;
            } else {
                add(next.stored,portion);
                events+=2;
            }
        };
        for(unsigned j=0;j<item.releaseAt;++j)remove(j);
        if(!item.supported) {
            current.supported=false;
            current.releaseAt=item.releaseAt;
            ++events;
            mostTicks=std::max(mostTicks,item.ticks);
            for(unsigned k=0;k<item.ticks;++k) {
                valid(airborne(current));
                fall(current);
            }
        } else valid(!item.ticks && !item.releaseAt);
        for(unsigned j=item.releaseAt;j<item.cuts.size();++j)remove(j);
        valid(length(current.pose.origin-item.pose.origin)<1.e-11 && close(current.speed,item.speed) &&
              close(current.kg,item.kg) && close(current.lossJ,item.lossJ));
        horizontal(current.pose,item.pose.origin);
    }
    valid(v.revision>=events+mostTicks && next.source==v.source &&
          close(next.parcel.kg(),v.parcelKg) && close(next.stored.kg(),v.storedKg));
    return next;
}
M::View MaterialScene::readView(records::Reader &r) {
    auto v=decodeView(r);
    auto checked=reconstruct(v).view(0);
    checked.carrying=v.carrying;checked.waiting=v.waiting;
    return checked;
}
save::Bytes MaterialScene::checkpoint() const {
    records::Writer w;
    unsigned kinds=legacyKinds;
    for(auto *receipt:{&parcel,&stored})for(unsigned i=legacyKinds;i<names.size();++i)
        if(receipt->cubicMetres[i]!=0)kinds=std::max(kinds,i<mineralKinds?mineralKinds:unsigned(names.size()));
    w.put(kinds==legacyKinds?magic:kinds==mineralKinds?extended:textile);w.wide(fingerprint());
    auto v=view(0);
    v.waiting=source!=0;
    writeView(w,v);
    for(auto *receipt:{&parcel,&stored})for(unsigned i=0;i<kinds;++i)
        w.real(receipt->cubicMetres[i]);
    records::seal(w);
    return std::move(w.data);
}
M MaterialScene::restore(records::View bytes) {
    auto r=records::openChecked(bytes);
    auto format=r.get();
    valid(format==magic || format==extended || format==textile);
    unsigned kinds=format==magic?legacyKinds:format==extended?mineralKinds:unsigned(names.size());
    auto revision=r.wide();
    // An append-only catalogue preserves every previous definition index.
    // A historical save must reference only definitions covered by its pin.
    auto &pins=catalog().revisions;
    auto match=std::ranges::find(pins,revision);
    valid(match!=pins.end());
    auto v=decodeView(r);
    for(auto &item:v.items)valid(item.pose.definition<=unsigned(match-pins.begin()));
    valid(!v.carrying && v.waiting==bool(v.source));
    auto next=reconstruct(v);
    // Deposits may arrive interleaved across pieces. Reconstructing by
    // source can change the final bits of the sum. Validate against every
    // removed region, then retain the accepted order's rounded quantities.
    for(auto *receipt:{&next.parcel,&next.stored})for(unsigned i=0;i<names.size();++i) {
        auto &amount=receipt->cubicMetres[i];
        auto saved=i>=kinds?0.:r.real();
        valid(saved>=0 && std::abs(amount-saved)<=1e-13*amount);
        amount=saved;
    }
    valid(r.rest.empty());
    return next;
}
} // namespace clearing::shared
