#include "river_workshop.hpp"
#include "harvest_view.hpp"
#include <bit>

namespace clearing::shared {
namespace {
using records::valid;
constexpr Box pad{{-4.,-.875,-4.75},{4.5,0.,5.75}};
constexpr Box beam{{1.05,1.,-3.8125},{1.8,1.125,-3.6875}};
constexpr Box spare{{-3.25,0.,-4.125},{-2.5,.125,-4.}};
constexpr Vec bench{-1.85,.9,-3.25}, latch{0,1,-.15}, range{0,.95,3.55};
constexpr Vec centre(unsigned side){return {.8+1.25*side,.5,-3.75};}
constexpr Box block(unsigned side){
    return {centre(side)-Vec{.5,.5,.5},centre(side)+Vec{.5,.5,.5}};
}
bool footprint(Terrain::Cell c) {
    double x=c[0]+.5-RiverWorkshop::origin.x,z=c[2]+.5-RiverWorkshop::origin.z;
    return x>=pad.lo.x-.5 && x<=pad.hi.x+.5 && z>=pad.lo.z-.5 && z<=pad.hi.z+.5;
}
bool occupied(Box b,std::span<const Vec> eyes) {
    for(auto eye:eyes)if(b.contains(eye-RiverWorkshop::origin))return true;
    return false;
}
bool obstructed(const RiverHearth &next,std::span<const Vec> eyes) {
    for(auto &p:next.parts())if(p.color>>24!=6 && occupied(p.bounds,eyes))return true;
    return false;
}
bool facing(const Walker &w,Vec target,double reach,double alignment) {
    auto delta=target+RiverWorkshop::origin-w.eye;
    double dist=length(delta);
    return dist<=reach && dot(w.forward(),delta)>=alignment*dist;
}
bool yard(const Walker &w){return w.eye.z<RiverWorkshop::origin.z-.3;}
std::optional<unsigned> socket(const Walker &w) {
    if(!yard(w))return {};
    for(unsigned i=0;i<2;i++)if(facing(w,centre(i),5.,.99))return i;
    return {};
}
constexpr unsigned colours[]={0,0x825136,0xdac497,0x968678,0xa76850,0x585961,0xbab099,
                             0xd29961,0x888690,0x383539,0x98735a};
bool hits(Box box,Vec from,Vec to) {
    // Keep horizontal travel on the floor possible. Include shared vertical
    // edges so a flight centred on the seam between two planks cannot enter.
    double low=0,high=1;
    auto d=to-from;
    for(unsigned k=0;k<3;++k) {
        if(std::abs(d[k])<1e-12) {
            if(from[k]<box.lo[k] || from[k]>box.hi[k] || (k==1 && from[k]==box.hi[k]))return false;
        } else {
            double a=(box.lo[k]-from[k])/d[k],b=(box.hi[k]-from[k])/d[k];
            low=std::max(low,std::min(a,b));high=std::min(high,std::max(a,b));
            if(low>=high)return false;
        }
    }
    return true;
}
}

std::vector<RiverHearth::Part> workshopParts(const WorkshopView &v) {
    if(!v.visible)return {};
    auto result=RiverHearth::geometry(v.hearth);
    result.push_back({pad,0x776e60,8000});
    for(unsigned i=0;i<2;++i)if(Geology::solid(v.blocks[i]))
        result.push_back({block(i),colours[unsigned(v.blocks[i])],8001});
    if(v.bridge)result.push_back({beam,0x04c68951,8002});
    if(v.queued)result.push_back({spare,0x04ac6f36,8003});
    return result;
}

RiverWorkshop::RiverWorkshop(const Terrain &land) {
    // Never cover a pre-existing excavation. The site is surveyed only on
    // the original Riverlands seed. Legacy worlds retain their edits.
    enabled=land.world().regionSeed()==3701 && land.world().riverlands() &&
            std::ranges::none_of(land.removed(),footprint);
    if(enabled)stove.emplace();
}
bool RiverWorkshop::protects(Cell c) const {return enabled && footprint(c);}
bool RiverWorkshop::reserved(Cell c) const {
    for(auto &p:pier)if(p.key && p.cell==c)return true;
    return cart.rock.key && cart.rock.cell==c;
}
bool RiverWorkshop::blocks(Vec from,Vec to) const {
    if(!enabled)return false;
    from=from-origin;to=to-origin;
    if(!hits({{-5,-2,-5},{5,8,6}},from,to))return false;
    if(hits(pad,from,to) || (rail && hits(beam,from,to)) || (waiting && hits(spare,from,to)))return true;
    for(unsigned i=0;i<2;i++)if(pier[i].key && hits(block(i),from,to))return true;
    for(auto &p:stove->parts())if(p.color>>24!=6 && hits(p.bounds,from,to))return true;
    return false;
}
Walker RiverWorkshop::approach(Visit visit) const {
    Vec position{-.1,1.46,-7.94},aim{-.05,1.88,-.5};
    if(visit==Visit::cistern){position={5.76,1.32,2.25};aim={4,1,2.95};}
    if(visit==Visit::stove){position={.15,1.57,1.25};aim=range;}
    if(visit==Visit::west || visit==Visit::east) {
        aim=centre(visit==Visit::east);
        position=aim+Vec{0,1.35,-2.8};
    }
    auto d=aim-position;
    return {position+origin,std::atan2(d.x,d.z),std::atan2(d.y,std::hypot(d.x,d.z))};
}
WorkshopView RiverWorkshop::view(Vec eye,Id player) const {
    WorkshopView v;
    if(!enabled)return v;
    v.revision=serial;
    v.busy=cart.carrier && cart.carrier!=player;
    v.carryingWood=cart.carrier==player && cart.timber;
    v.carryingRock=cart.carrier==player && cart.rock.key;
    v.spentBeams=stove->retired();v.queued=waiting!=0;
    v.usedTimber=beamVolume*(v.spentBeams+v.queued+(rail!=0)+(fuel!=0)+(cart.timber!=0));
    v.usedParcels=(pier[0].key!=0)+(pier[1].key!=0)+(cart.rock.key!=0);
    if(dot(eye-origin,eye-origin)>interest*interest)return v;
    v.visible=true;v.origin=origin;v.beam=fuel!=0;v.bridge=rail!=0;
    for(unsigned i=0;i<2;++i)v.blocks[i]=pier[i].kind;
    if(!reading)reading=stove->read();
    v.hearth=*reading;
    return v;
}
void RiverWorkshop::leave(Id player) {
    // The shared handcart is a temporary checkout. Return its reservation
    // to the original receipt on disconnect. No committed owner is undone.
    if(player && cart.carrier==player) {cart={};++serial;}
}
bool RiverWorkshop::covers(const Terrain &land,Id key,unsigned count) {
    return key && land.timber.milledVolume(key)>=beamVolume*count;
}
unsigned RiverWorkshop::claimed(Id tree) const {
    auto it=spent.find(tree);
    return (it==spent.end()?0:it->second)+(tree==fuel)+(tree==waiting)+(tree==rail);
}
bool RiverWorkshop::gather(Terrain &land,Id player,Id tree,const Walker &w,unsigned expectedPieces) {
    if(!enabled || !player || serial>=UINT32_MAX-1)return false;
    if(cart.carrier) {
        if(cart.carrier!=player || !cart.timber)return false;
        leave(player);
        return true;
    }
    if(!tree || (rail && waiting))return false;
    auto hit=HarvestTool::pick(land,*land.stand(),w);
    if(!hit || Harvest::id(land.world().regionSeed(),land.stand()->trees.at(hit->index))!=tree)return false;
    auto it=land.timber.logs().find(tree);
    if((it==land.timber.logs().end()?0:it->second.pieces)!=expectedPieces)return false;
    unsigned demand=1+claimed(tree);
    if(!covers(land,tree,demand)) {
        if(!hit->onLog || it==land.timber.logs().end() || !it->second.settled ||
           land.timber.milledVolume(tree,true)<beamVolume*demand ||
           land.timber.foliage.clouds().size()>63872 || !land.timber.gather(tree))return false;
    }
    // All checks precede the harvest commit. Non-throwing reservation only.
    cart={player,tree,{}};
    ++serial;
    return true;
}
bool RiverWorkshop::stone(const Terrain &land,Id player,const Walker &w,Cell offered,Id material,
                           std::span<const Vec> eyes) {
    if(!enabled || !player || serial>=UINT32_MAX-1 ||
       (cart.carrier && (cart.carrier!=player || !cart.rock.key)))return false;
    if(auto side=socket(w)) {
        auto &p=pier[*side];
        if(cart.rock.key) {
            if(p.key || occupied(block(*side),eyes))return false;
            p=cart.rock;
            cart={};
        } else {
            if(!p.key || rail)return false;
            cart={player,0,p};
            p={};
        }
    } else {
        if(!cart.rock.key && (land.removed().empty() || land.removed().back()!=offered || reserved(offered)))
            return false;
        auto c=cart.rock.key?cart.rock.cell:offered;
        auto [x,y,z]=c;
        Vec source{x+.5,y+.5+land.skin(x+.5,z+.5).shift(),z+.5};
        if(length(w.eye-source)>14. || blocks(w.eye,source))return false;
        if(cart.rock.key)cart={};
        else {
            auto owner=land.world().parcel(x,y,z);
            if(!owner || owner->highWater()!=material)return false;
            cart={player,0,{c,material,land.world().parcelKind(x,y,z)}};
        }
    }
    ++serial;
    return true;
}
bool RiverWorkshop::timber(Id player,const Walker &w,std::span<const Vec> eyes) {
    if(!enabled || !player || serial>=UINT32_MAX-1 || !yard(w) ||
       !facing(w,(beam.hi+beam.lo)*.5,5.5,.82))return false;
    if(rail) {
        if(cart.carrier)return false;
        cart={player,rail,{}};
        rail=0;
    } else {
        if(!pier[0].key || !pier[1].key || cart.carrier!=player || !cart.timber || occupied(beam,eyes))return false;
        rail=cart.timber;
        cart={};
    }
    ++serial;
    return true;
}
bool RiverWorkshop::process(Id player,const Walker &w,std::span<const Vec> eyes) {
    if(!enabled || !player || serial>=UINT32_MAX-1 || !yard(w) || !facing(w,bench,5.5,.81))return false;
    bool offering=cart.carrier==player && cart.timber;
    if(fuel && !stove->spent() && offering) {
        if(waiting || occupied(spare,eyes))return false;
        waiting=cart.timber;
        cart={};
        ++serial;
        return true;
    }
    auto next=*stove;
    if(!fuel || stove->spent()) {
        if((!waiting && !offering) || !next.deposit() || obstructed(next,eyes))return false;
        if(fuel)++spent[fuel];
        if(waiting){fuel=waiting;waiting=0;}
        else {fuel=cart.timber;cart={};}
    } else {
        using enum RiverHearth::Operation;
        auto s=stove->read();
        auto op=s.handMask?load:s.benchMask?take:s.billet?split:saw;
        if(!next.apply(op) || obstructed(next,eyes))return false;
    }
    *stove=std::move(next);
    reading.reset();
    ++serial;
    return true;
}
bool RiverWorkshop::deliverWater(const Walker &w) {
    if(!enabled || serial>=UINT32_MAX-1 || w.eye.x-origin.x<=3.5 ||
       !facing(w,{4.,1.,2.95},3.,.8) || !stove->refill())return false;
    reading.reset();
    ++serial;
    return true;
}
bool RiverWorkshop::operate(RiverHearth::Operation op,const Walker &w,std::span<const Vec> eyes) {
    if(!enabled || serial>=UINT32_MAX-1)return false;
    using enum RiverHearth::Operation;
    auto local=w.eye-origin;
    bool inside=local.z>.1 && local.z<4.95 && std::abs(local.x)<3 && local.y>=.075 && local.y<=2.5;
    if(op==door) {
        if(!inside && !(yard(w) && facing(w,latch,8.2,.85)))return false;
        if(occupied({{-2.,0.,-.28},{.7,2.2,.08}},eyes))return false;
    } else if(op==valve || op==cup) {
        if(local.x<=3.5 || !facing(w,{4.,1.,2.95},3.,.8))return false;
    } else if(!inside || !facing(w,range,4.,.65) || (op!=fire && op!=window && op!=flue && op!=pour && op!=decant))
        return false;
    auto next=*stove;
    if(!next.apply(op) || obstructed(next,eyes))return false;
    *stove=std::move(next);
    reading.reset();
    ++serial;
    return true;
}
void RiverWorkshop::advance() {
    if(active()) {
        stove->advance();
        reading.reset();
    }
}

save::Bytes RiverWorkshop::checkpoint() const {
    records::Writer w;
    w.put(replenished()?0x324b5257:0x314b5257); // WRK2 retains all accepted beam sources.
    w.put(serial);w.wide(rail);w.wide(fuel);
    if(replenished()) {
        w.wide(waiting);w.put(unsigned(spent.size()));
        for(auto [key,count]:spent){w.wide(key);w.put(count);}
    }
    for(auto &p:pier) {
        w.wide(p.key);
        if(p.key) {
            for(int n:p.cell)w.put(std::bit_cast<unsigned>(n));
            w.put(unsigned(p.kind));
        }
    }
    auto bytes=stove->checkpoint();
    w.data.insert(w.data.end(),bytes.begin(),bytes.end());
    records::seal(w);
    return w.data;
}
RiverWorkshop RiverWorkshop::restore(const Terrain &land,records::View bytes,Id elapsed) {
    auto r=records::openChecked(bytes);
    auto tag=r.get();
    valid(tag==0x314b5257 || tag==0x324b5257);
    RiverWorkshop next(land);
    next.serial=r.get();
    valid(next.enabled && next.serial);
    auto a=next.rail=r.wide(),b=next.fuel=r.wide();
    Id total=0;
    if(tag==0x324b5257) {
        next.waiting=r.wide();
        valid(!next.waiting || b);
        auto n=r.get();valid(n<=land.timber.entries().size());
        for(unsigned i=0;i<n;++i) {
            auto key=r.wide();auto count=r.get();
            valid(key && count && next.spent.emplace(key,count).second);
            total+=count;
        }
        valid(total<=next.serial && total<UINT32_MAX-4);
    }
    for(auto key:{a,b,next.waiting})if(key)valid(covers(land,key,next.claimed(key)));
    for(auto [key,count]:next.spent)valid(covers(land,key,next.claimed(key)));
    for(auto &p:next.pier) {
        p.key=r.wide();
        if(!p.key){valid(!a);continue;}
        for(auto &n:p.cell)n=std::bit_cast<int>(r.get());
        auto [x,y,z]=p.cell;
        auto owner=land.world().parcel(x,y,z);
        p.kind=land.world().parcelKind(x,y,z);
        valid(owner && owner->highWater()==p.key && Geology::solid(p.kind) && unsigned(p.kind)==r.get());
    }
    valid(!next.pier[0].key || !next.pier[1].key || next.pier[0].cell!=next.pier[1].cell);
    next.stove=RiverHearth::restore(r.rest);
    valid(next.stove->retired()==total && next.replenished()==(tag==0x324b5257));
    valid(next.stove->received()==bool(b) && next.stove->read().ticks<=elapsed);
    return next;
}
} // namespace clearing::shared
