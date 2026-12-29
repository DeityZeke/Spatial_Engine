#include "terrain.hpp"
#include <bit>
#include <set>

namespace clearing {
namespace {
int base(double x) {return int(std::floor(x/Terrain::tile))*Terrain::tile;}
unsigned slot(int x,int z) {
    return (unsigned(x)&127)/8+16*((unsigned(z)&127)/8);
}
unsigned ring(int y) {
    return unsigned((y%Terrain::height+Terrain::height)%Terrain::height);
}
unsigned address(int x,int y,int z) {
    auto h=ring(y);
    return h/Terrain::slab*Terrain::slabWords+((unsigned(x)&7)+8*(unsigned(z)&7))*(Terrain::slab/8)+h%Terrain::slab/8;
}
}
Terrain::Terrain():pages(slots) {
    cuts.reserve(Geology::editLimit);
}
std::vector<uint32_t> Terrain::atlas(const Geology &g) {
    records::valid(g.extent()==side && g.seed()==Geology::defaultSeed && g.count()==0);
    std::vector<uint32_t> result(mapWords);
    for(int z=0;z<mapSize;++z) for(int x=0;x<mapSize;++x) {
        auto c=g.column(std::min(x*mapPitch-side/2,side/2-1),std::min(z*mapPitch-side/2,side/2-1));
        auto [a,b]=c.upperGap();
        unsigned k=2*(x+z*mapSize);
        result[k]=std::bit_cast<uint32_t>(float(c.elevation));
        result[k+1]=unsigned(g.sample(c,c.top-1)) | ((unsigned(a)&4095u)<<4) | ((unsigned(b)&4095u)<<16);
    }
    return result;
}
std::vector<unsigned> Terrain::prepare(Vec eye) {
    std::vector<unsigned> changed;
    // Overlap leaves at least 64 m usable above and below the camera.
    // A deadband avoids re-publishing when reversing at the same seam.
    if(!reuseVertical) low=int(std::floor((eye.y+32)/64))*64-height/2;
    else if(std::abs(eye.y-(low+height/2))>=slab)
        low=int(std::floor((eye.y+slab*.5)/slab))*slab-height/2;
    int x0=base(eye.x)-span/2,z0=base(eye.z)-span/2;
    for(int z=z0;z<z0+span;z+=tile) for(int x=x0;x<x0+span;x+=tile) {
        unsigned id=slot(x,z);
        auto &p=pages[id];
        bool admit=!p.ready || p.x!=x || p.z!=z;
        if(!admit && !p.dirty && p.low==low) continue;
        p.changed=p.dirty;
        if(admit) p.changed|=1u<<bands;
        auto needed=[&](int y) {
            return admit || (!reuseVertical && p.low!=low) || y<p.low || y>=p.low+height ||
                   (p.dirty&(1u<<(ring(y)/slab)));
        };
        std::array<Rock,tile*tile*height> material;
        for(int y=low;y<low+height;) {
            if(!needed(y)) {y+=slab;continue;}
            int first=y;
            do {
                p.changed|=1u<<(ring(y)/slab);
                y+=slab;
            } while(y<low+height && needed(y));
            int h=y-first;
            std::array<float,tile*tile> elevations;
            ground.fill(x,first,z,tile,h,tile,std::span(material).first(tile*tile*h),
                        admit?std::span<float>(elevations):std::span<float>{});
            if(admit) for(unsigned a=0;a<elevations.size();a++)
                p.words[bands*slabWords+a]=std::bit_cast<uint32_t>(elevations[a]);
            for(int k=0;k<tile;k++) for(int i=0;i<tile;i++) for(int j=0;j<h;j+=8) {
                uint32_t bits=0;
                for(int b=0;b<8;++b) bits|=unsigned(material[i+tile*(j+b+h*k)])<<(4*b);
                p.words[address(i,first+j,k)]=bits;
            }
        }
        p.x=x;p.z=z;p.low=low;p.ready=true;p.dirty=0;
        changed.push_back(id);
    }
    return changed;
}
Rock Terrain::resident(Cell c) const {
    auto [x,y,z]=c;
    auto &p=pages[slot(x,z)];
    if(!p.ready || p.x!=base(x) || p.z!=base(z) || y<p.low || y>=p.low+height) return Rock::unknown;
    if(p.dirty&(1u<<(ring(y)/slab))) return Rock::unknown;
    return Rock((p.words[address(x,y,z)]>>(4*(ring(y)&7)))&15);
}
bool Terrain::free(Vec p) const {
    return std::abs(p.x)<side/2-.25 && std::abs(p.z)<side/2-.25 &&
           p.y>=-ground.depth() && p.y<=560 &&
           ground.sample(int(std::floor(p.x)),int(std::floor(p.y)),int(std::floor(p.z)))==Rock::air;
}
void Terrain::visit(Walker &w,unsigned mark) {
    if(inspectRim(w) || atLakes(w) || atReach(w) || atWind(w)) exact=false;
    if(mark==7 || mark==0 || mark==10)selectReach=selectLakes=false;
    follow=false;section=false;
    switch(mark) {
    case 2:w={ground.entrance(),0,-.29};break;
    case 3:w={ground.chamber(),.56,-.16};break;
    case 4:w={ground.oreView(),0,0};break;
    case 5:w={ground.chamber(),0,0};section=true;break;
    case 6:w={{-210,415,-1060},-.09,-.41};break;
    case 7:w={{-205.5,62,-17},0,-std::atan2(9.,2.5)};exact=true;diagnostic=0;break;
    case 8:w={{-74.5,ground.surface(-75,-197)+2.4,-196.5},-.143,-.154};break;
    case 9:w={{-109.5,ground.surface(-110,610)+2.4,610.5},-.45,-.30};break;
    case 0:w={{-198.9,54.35,-18.9},-1.015,-.39};exact=true;diagnostic=0;break;
    case 10:w={{-201.5,57,-16.5},0,-std::atan2(6.,2.)};exact=true;diagnostic=0;break;
    case 17:case 18:case 19: {
        namespace site=terrain_air_site;
        if(!air)wind(site::wind);
        Vec position=mark==17?site::outside:mark==18?site::eye:Vec{-255.5,43.5,1269.05};
        auto dir=site::aim-position;
        // From underneath, look through the underside of the opening.
        if(mark==19)dir.y-=.5;
        w={position,std::atan2(dir.x,dir.z),std::atan2(dir.y,std::hypot(dir.x,dir.z))};
        exact=true;
        diagnostic=0;
        break;
    }
    case 14:case 15:case 16: {
        Vec centre=mark==14?Vec{-882.2,46.8,20.5}:mark==15?Vec{-881.5,46,25.5}:Vec{-880.5,47,18.1};
        Vec offset=mark==14?Vec{1.9,15.5,.24}:mark==15?Vec{-2.7,7.5,4.6}:Vec{.03,5.9,2.3};
        if(mark==16 && ground.surface(-881,21)<=47) {
            centre.y=46.7;
            offset={.09,.91,3.73};
        }
        w={centre+offset,std::atan2(-offset.x,-offset.z),-std::atan2(offset.y,std::hypot(offset.x,offset.z))};
        selectReach=true;selectLakes=false;exact=true;diagnostic=0;
        break;
    }
    case 11:case 12:case 13: {
        // The narrow crest, its alternate cut, and the receiving bed.
        double x=mark==12?292.5:291.5,z=mark==11?266.5:267.5;
        w={{x+4.4,59.6,z+3.3},std::atan2(-4.,-3.),-std::atan2(mark==13?9.6:8.6,5.5)};
        selectReach=false;selectLakes=true;exact=true;diagnostic=0;
        break;
    }
    default:w={ground.overlook(),-.143,-.154};break;
    }
}
bool Terrain::inspectRim(const Walker &w) const {
    return exact && !section && length(w.eye-Vec{-208,52,-16})<19;
}
bool Terrain::waterView(const Walker &w) const {
    return water && (water->site()==reach::site ? atReach(w) : water->site()==lakes ? atLakes(w) :
                     !section && length(w.eye-Vec{-205,52,-15})<30);
}
bool Terrain::atLakes(const Walker &w) const {
    return !section && length(w.eye-Vec{291,50,267})<30;
}
bool Terrain::atReach(const Walker &w) const {
    return !section && length(w.eye-Vec{-881,47,21})<30;
}
bool Terrain::atWind(const Walker &w) const {
    return air && !section && length(w.eye-terrain_air_site::aim)<22;
}
void Terrain::wind(Vec target) {
    if(!air)air.emplace(ground,terrain_air_site::bounds);
    air->setWind(target);
}
bool Terrain::transfer(std::span<const Cell> cells,bool returning) {
    if(returning && lantern)for(auto c:cells) {
        if(std::floor(lantern->x)==c[0] && std::floor(lantern->y)==c[1] &&
           std::floor(lantern->z)==c[2])return false;
    }
    auto edit=[&](Geology &g,std::optional<TerrainWater> &liquid) {
        if(liquid) {
            if(cells.size()==1)return liquid->edit(g,g.revision(),cells.front(),returning);
            return liquid->editBatch(g,g.revision(),cells,returning);
        }
        if(cells.size()!=1)return false;
        auto [x,y,z]=cells.front();
        return returning?g.replace(x,y,z):g.dig(x,y,z);
    };
    if(!air)return edit(ground,water);
    // The air snapshot shares immutable projection data across unrelated
    // edits. Accept the changed bed and projection together, or neither.
    auto land=ground;
    auto wet=water;
    auto draft=*air;
    if(!edit(land,wet) || !draft.sync(land))return false;
    ground=std::move(land);
    water=std::move(wet);
    air=std::move(draft);
    return true;
}
const char *Terrain::earthworks(const Walker &w,reach::Plan plan) {
    if(!atReach(w) || !water || water->site()!=reach::site)return "Z Visit ridge    F Fill upper pool first";
    auto [x,y,z]=reach::dam;
    int bed=ground.surface(x,z);
    bool returning=plan==reach::Plan::barrier && bed==y;
    if(plan!=reach::Plan::channel && ground.surface(-881,17)>48)return "Space   Open the reach first";
    if(plan==reach::Plan::barrier && !returning && bed!=y+2)return "Space   Finish the main cut first";
    auto work=reach::work(ground,plan,returning);
    if(work.empty())return "Cut already open";
    auto staged=cuts;
    staged.reserve(Geology::editLimit);
    for(auto c:work) {
        if(returning) {
            if(std::floor(w.eye.x)==c[0] && std::floor(w.eye.y)==c[1] && std::floor(w.eye.z)==c[2])
                return "Move outside the dam";
            if(!std::erase(staged,c))return "Original parcel unavailable";
        } else staged.push_back(c);
    }
    if(!transfer(work,returning))return "Work rejected   Check water, light and stock";
    cuts.swap(staged);
    for(auto c:work)invalidate(c);
    waterDirty=true;
    return returning?"Raised dam with original stone":plan==reach::Plan::bypass?
           "Opened a parallel cut":"Opened channel   Rock moved to stock";
}
const char *Terrain::pump(double kg,bool south) {
    if(!kg) {
        if(water && (water->recover(water->command()) || water->balance().supply>=water->capacityKg()-1.e-7)) {
            water.reset();
            waterDirty=true;
            return "All water recovered to supply";
        }
        return "Supply is full";
    }
    auto selected=selectReach?reach::site:selectLakes?lakes:river;
    if(water && water->site()!=selected)
        return "Other site active   T Recover before switching";
    if(south && !selected.receiver)return "J Twin pools or Z Ridge first";
    auto port=south?TerrainWater::Port::receiver:TerrainWater::Port::source;
    if(!water) {
        if(kg<0)return "Basin empty";
        TerrainWater trial(ground,selected);
        if(!trial.transfer(0,kg,port))return "No room at inlet";
        water=std::move(trial);
    } else if(!water->transfer(water->command(),kg,port))
        return kg>0?"Full or supply empty   T Recover all":"No water at inlet";
    waterDirty=true;
    return kg>0?"Filled from reserve":"Returned to reserve";
}
void Terrain::advance(bool single) {
    if(paused && !single)return;
    if(air)air->advance();
    if(!water)return;
    waterDirty|=water->active();
    water->advance();
}
void Terrain::toggleSection(Walker &w) {
    follow=false;
    section=!section;
    if(section) {
        w.pitch=w.yaw=0;
    } else if(!free(w.eye)) {
        w.eye.y=ground.surface(int(std::floor(w.eye.x)),int(std::floor(w.eye.z)))+2.4;
    }
}
void Terrain::move(Walker &w,double ahead,double sideward,double up,double speed) const {
    if(section) w.yaw=w.pitch=0;
    Vec delta{std::sin(w.yaw)*ahead+std::cos(w.yaw)*sideward,up,
              std::cos(w.yaw)*ahead-std::sin(w.yaw)*sideward};
    if(!follow && !section) delta=delta+(w.forward()-Vec{std::sin(w.yaw),0,std::cos(w.yaw)})*ahead;
    if(length(delta)>1.) delta=delta*(1/length(delta));
    int steps=std::max(1,int(std::ceil(speed/.23)));
    for(int i=0;i<steps;++i) {
        auto p=w.eye+delta*(speed/steps);
        if(follow) {
            // Sample the four cell centres around the eye. This is a
            // camera path only. Picks, collision and water still use GEO1.
            if(std::abs(p.x)>=side/2-.25 || std::abs(p.z)>=side/2-.25)break;
            auto surface=[&](int x,int z){
                return double(ground.surface(std::clamp(x,-side/2,side/2-1),
                                             std::clamp(z,-side/2,side/2-1)));
            };
            int x=int(std::floor(p.x-.5)),z=int(std::floor(p.z-.5));
            double u=p.x-.5-x,v=p.z-.5-z;
            auto row=[&](int k){return std::lerp(surface(x,k),surface(x+1,k),u);};
            double floor=surface(int(std::floor(p.x)),int(std::floor(p.z)));
            double target=std::max(floor+.65,std::lerp(row(z),row(z+1),v)+2.4);
            // All substeps together use one fixed tick. Approach distant
            // surfaces faster when engaging follow from a high viewpoint.
            double error=target-w.eye.y;
            double limit=std::clamp(.023*std::abs(error),.095,1.)/steps;
            p.y+=std::clamp(error*(1.-std::pow(.77,1./steps)),-limit,limit);
            // Climb in clear space before crossing a steep face.
            if(p.y<floor+.35) {p.x=w.eye.x;p.z=w.eye.z;}
        }
        if(section) {
            p.x=std::clamp(p.x,-1999.,1999.);p.z=std::clamp(p.z,-1999.,1999.);
            p.y=std::clamp(p.y,1.-ground.depth(),395.);
            w.eye=p;
        } else if(free(p)) w.eye=p;
    }
}
// Pick the first occupied unit cell along the crosshair ray. Half-open ties
// enter all crossing axes together. Unknown coverage ends the query.
std::optional<Terrain::Target> Terrain::target(const Walker &w) const {
    Cell cell{};
    Vec d=w.forward();
    std::array<double,3> next{};
    for(int a=0;a<3;++a) {
        cell[a]=int(std::floor(w.eye[a]));
        next[a]=std::abs(d[a])<1.e-12?1.e9:(cell[a]+(d[a]>0)-w.eye[a])/d[a];
    }
    double t=0;
    while(t<=14.) {
        Rock r=ground.sample(cell[0],cell[1],cell[2]);
        if(r==Rock::unknown) break;
        if(Geology::solid(r)) return Target{cell,r,t};
        if(section) break;
        t=std::min({next[0],next[1],next[2]});
        for(int a=0;a<3;++a) if(next[a]==t) {
            cell[a]+=d[a]>0?1:-1;
            next[a]+=1/std::abs(d[a]);
        }
    }
    return {};
}
void Terrain::invalidate(Cell c) {
    auto &p=pages[slot(c[0],c[2])];
    if(p.ready && p.x==base(c[0]) && p.z==base(c[2]) && c[1]>=p.low && c[1]<p.low+height)
        p.dirty|=1u<<(ring(c[1])/slab);
}
const char *Terrain::excavate(const Walker &w) {
    if(section) return "Return to a 3D view to dig";
    auto hit=target(w);
    if(!hit) return "Aim at rock within 14 m";
    if(!transfer({&hit->cell,1},false))return "Cut rejected   Check bed or stock";
    waterDirty=true;
    cuts.push_back(hit->cell);
    invalidate(hit->cell);
    return "Moved one cubic metre to stock";
}
const char *Terrain::replace(const Walker &w) {
    if(cuts.empty()) return "Stock is empty";
    auto c=cuts.back();
    auto [x,y,z]=c;
    if(!section && std::floor(w.eye.x)==x && std::floor(w.eye.y)==y && std::floor(w.eye.z)==z)
        return "Move outside the cut before replacing";
    if(!transfer({&c,1},true))return "Return blocked   Check water and light placement";
    waterDirty=true;
    cuts.pop_back();
    invalidate(c);
    return "Returned last piece to its original position";
}
save::Bytes Terrain::checkpoint(const Walker &w) const {
    records::Writer out;
    out.put(0x31565253); // SRV1
    out.vec(w.eye);out.real(w.yaw);out.real(w.pitch);
    out.put(section);out.put(unsigned(cuts.size()));
    for(auto c:cuts) for(int axis:c) out.put(std::bit_cast<uint32_t>(axis));
    auto bytes=ground.checkpoint();
    out.data.insert(out.data.end(),bytes.begin(),bytes.end());
    records::seal(out);
    bool extended=air || lantern;
    if(!water && !extended)return std::move(out.data);
    records::Writer joint;
    joint.put(extended?0x33565253:0x32565253); // SRV3 adds sized participants to SRV2
    joint.put(unsigned(paused)+2*unsigned(ledger));
    joint.put(unsigned(out.data.size()));
    joint.data.insert(joint.data.end(),out.data.begin(),out.data.end());
    if(extended) {
        joint.put(lantern.has_value());
        if(lantern)joint.vec(*lantern);
        auto atmosphere=air?air->checkpoint(ground):save::Bytes{};
        joint.put(unsigned(atmosphere.size()));
        joint.data.insert(joint.data.end(),atmosphere.begin(),atmosphere.end());
    }
    auto wet=water?water->checkpoint(ground):save::Bytes{};
    joint.data.insert(joint.data.end(),wet.begin(),wet.end());
    records::seal(joint);
    return std::move(joint.data);
}
Terrain Terrain::restore(records::View bytes,Walker &camera) {
    auto r=records::openChecked(bytes);
    auto tag=r.get();
    records::View liquid,atmosphere;
    std::optional<Vec> lamp;
    unsigned flags=0;
    if(tag==0x32565253 || tag==0x33565253) {
        flags=r.get();
        records::valid(flags<=3);
        auto dry=r.take(r.get());
        if(tag==0x33565253) {
            auto lit=r.get();
            records::valid(lit<=1);
            if(lit)lamp=r.vec();
            atmosphere=r.take(r.get());
            records::valid(lit || !atmosphere.empty());
        }
        liquid=r.rest;
        records::valid(tag==0x33565253 || !liquid.empty());
        r=records::openChecked(dry);
        tag=r.get();
    }
    records::valid(tag==0x31565253);
    Walker w{r.vec(),r.real(),r.real()};
    unsigned section=r.get(),n=r.get();
    records::valid(section<=1 && n<=Geology::editLimit && std::abs(w.pitch)<=1.48 && std::abs(w.yaw)<1e8);
    Terrain result;
    result.section=section!=0;
    std::set<Cell> unique;
    for(unsigned i=0;i<n;++i) {
        Cell c;
        for(auto &v:c) v=std::bit_cast<int>(r.get());
        records::valid(unique.insert(c).second);
        result.cuts.push_back(c);
    }
    auto &g=result.ground;
    g=Geology::restore(r.rest);
    records::valid(g.seed()==Geology::defaultSeed && g.extent()==side && g.depth()==384 && g.count()==n);
    records::valid(std::abs(w.eye.x)<side/2 && std::abs(w.eye.z)<side/2 && w.eye.y>=-384 &&
                   w.eye.y<=560 && (section || result.free(w.eye)));
    for(auto [x,y,z]:result.cuts)
        records::valid(g.parcel(x,y,z)!=nullptr);
    if(!liquid.empty()) {
        result.water=TerrainWater::restore(liquid,g);
        records::valid(result.water->site()==river || result.water->site()==lakes || result.water->site()==reach::site);
    }
    if(!atmosphere.empty()) {
        result.air=TerrainAir::restore(atmosphere,g);
        records::valid(result.air->bounds()==terrain_air_site::bounds);
    }
    if(lamp)records::valid(result.free(*lamp));
    result.lantern=lamp;
    result.paused=flags&1;
    result.ledger=flags&2;
    result.selectLakes=result.water?result.water->site()==lakes:result.atLakes(w);
    result.selectReach=result.water?result.water->site()==reach::site:result.atReach(w);
    // Open a resumed dry-basin inspection with its physical route visible.
    result.exact=result.atLakes(w) || result.atReach(w) || result.atWind(w) || (!result.section && length(w.eye-Vec{-208,52,-16})<19);
    camera=w;
    return result;
}
}
