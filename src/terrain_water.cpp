#include "terrain_water.hpp"

namespace spatial {
namespace {
using records::valid;
using Site=TerrainWater::Site;
constexpr double rho=SettledBasin::density;
constexpr double specific=12*WaterPool::specificHeat; // experimental supply at 12 C
constexpr unsigned resolved=0x3254414e; // NAT2, resolved beds, inside WTR1 only
std::vector<double> discover(const Geology &g,Site s) {
    int edge=g.extent()/2;
    valid(s.width>=3 && s.depth>=3 && s.width<=4096/s.depth &&
          s.x>=-edge && s.z>=-edge && s.x<=edge-int(s.width) && s.z<=edge-int(s.depth));
    std::vector<double> beds;
    int low=128;
    for(unsigned i=0;i<s.width*s.depth;i++) {
        int y=g.surface(s.x+int(i%s.width),s.z+int(i/s.width));
        valid(y> -g.depth() && y>=-128 && y<=128);
        beds.push_back(y);
        low=std::min(low,y);
    }
    // Every lateral face exposed to this surface layer must be closed
    // below its bed. Never bridge a side passage under a higher column.
    for(unsigned i=0;i<beds.size();++i) {
        auto c=g.column(s.x+int(i%s.width),s.z+int(i/s.width));
        for(int y=low-1;y<beds[i];++y) valid(Geology::solid(g.sample(c,y)));
        valid(g.sample(c,int(beds[i]))==Rock::air);
    }
    return beds;
}
}
TerrainWater::TerrainWater(const Geology &g,Site site)
    :patch(site),seen(g.revision()),source(),flow(site.width,site.depth,discover(g,site)) {
    Geology initial(g.extent(),g.depth(),g.seed());
    auto bowl=Terrace::inspect(initial,site.seedX,site.seedZ);
    valid(bowl.result==Terrace::Result::closed);
    source.resize(size());
    for(auto box:bowl.interior) {
        int x=int(box.lo.x)-site.x,z=int(box.lo.z)-site.z;
        valid(x>0 && z>0 && x+1<int(site.width) && z+1<int(site.depth));
        source[x+z*site.width]=1;
    }
    rim=bowl.floor+1;
    capacity=SettledBasin(std::move(bowl.interior)).capacityKg();
    supply={capacity,capacity*specific};
    flow.settled=true;
}
bool TerrainWater::border(unsigned i) const {
    return i<patch.width || i>=size()-patch.width || i%patch.width==0 || i%patch.width+1==patch.width;
}
TerrainWater::Balance TerrainWater::balance() const {
    Balance b{};
    b.supply=supply.kg;
    b.collected=collected.kg;
    b.flight=flow.transitM3()*rho;
    b.filled=flow.added.kg;
    b.withdrawn=flow.removed.kg-collected.kg;
    for(unsigned i=0;i<size();i++) {
        double kg=flow.pools[i].water.kg;
        if(source[i]) b.source+=kg;
        else if(floor(i)<rim-1) b.lower+=kg;
        else if((i && source[i-1]) || (i+1<size() && source[i+1]) ||
                (i>=patch.width && source[i-patch.width]) ||
                (i+patch.width<size() && source[i+patch.width])) b.outlet+=kg;
        else b.reach+=kg;
    }
    for(auto f:flows()) b.netOutM3s+=(int(source[f.from])-int(source[f.to]))*f.m3s;
    auto q=flow.inventory();
    b.kgError=q.kg+collected.kg+supply.kg-capacity;
    b.jouleError=q.joules+collected.joules+supply.joules-capacity*specific;
    return b;
}
void TerrainWater::validate() const {
    supply.validate();
    collected.validate();
    auto b=balance();
    valid(std::abs(b.kgError)<1.e-8*capacity && std::abs(b.jouleError)<1.e-8*capacity*specific &&
          b.withdrawn>=-1.e-7 && collected.kg<=capacity+1.e-7 &&
          std::abs(supply.joules-specific*supply.kg)<.001 &&
          std::abs(collected.joules-specific*collected.kg)<.001);
    for(unsigned i=0;i<size();++i) {
        auto q=flow.pools[i].water;
        valid((!border(i) || !q.kg) && std::abs(q.joules-specific*q.kg)<.001);
    }
    for(auto f:flights()) valid(std::abs(f.joules-specific*rho*f.m3)<.001);
}
bool TerrainWater::transfer(records::U64 expected,double kg) {
    if(serial!=expected || serial==UINT64_MAX || !std::isfinite(kg) || !kg)return false;
    auto next=*this;
    double room=0;
    auto limit=[&](unsigned i){
        return kg>0?std::max(0.,rho*(rim-flow.level(i))):flow.pools[i].water.kg;
    };
    for(unsigned i=0;i<size();++i) if(source[i])room+=limit(i);
    double amount=std::min(std::abs(kg),room);
    if(kg>0)amount=std::min(supply.kg,amount);
    if(amount<1.e-8)return false;
    double left=amount;
    for(unsigned i=0;i<size();++i) if(source[i] && left>0) {
        double share=std::min({left,limit(i),limit(i)*amount/room});
        if(!share)continue;
        if(kg>0)next.flow.pour(i,next.supply.take(share));
        else next.supply.add(next.flow.drain(i,share));
        left-=share;
    }
    ++next.serial;
    next.validate();
    *this=std::move(next);
    return true;
}
bool TerrainWater::recover(records::U64 expected) {
    if(serial!=expected || serial==UINT64_MAX || (!flow.inventory().kg && !collected.kg)) return false;
    auto next=*this;
    auto q=flow.inventory();
    next.supply.add(q);
    next.supply.add(collected);
    next.flow.removed.add(q);
    for(auto &p:next.flow.pools)p.water={};
    next.flow.packets.clear();
    next.flow.rates.clear();
    next.flow.settled=true;
    next.collected={};
    ++next.serial;
    next.validate();
    *this=std::move(next);
    return true;
}

bool TerrainWater::displace(unsigned i,double bed) {
    // One-cell return. Move displaced liquid only through open faces,
    // below the inserted block's top. A pending landing owns its space.
    for(auto &f:flights())if(f.to==i)return false;
    auto &q=flow.pools[i].water;
    if(!q.kg)return true;
    if(border(i))return false;
    for(unsigned j:{i-1,i+1,i-patch.width,i+patch.width}) {
        if(border(j))continue;
        double space=rho*(bed-flow.level(j));
        if(space>0)flow.pools[j].water.add(q.take(std::min(q.kg,space)));
        if(!q.kg)return true;
    }
    return false;
}
bool TerrainWater::edit(Geology &owner,Revision expected,Cell c,bool returning) {
    if(expected!=seen || expected!=owner.revision())return false;
    auto [x,y,z]=c;
    // Distant edits use GEO1's strong commit directly. The patch excludes
    // exterior flow through its metered collector cells.
    if(x<patch.x || x>=patch.x+int(patch.width) || z<patch.z || z>=patch.z+int(patch.depth)) {
        if(!(returning?owner.replace(x,y,z):owner.dig(x,y,z)))return false;
        seen=owner.revision();
        return true;
    }
    auto land=owner;
    if(!(returning?land.replace(x,y,z):land.dig(x,y,z)))return false;
    try {
        auto beds=discover(land,patch);
        unsigned i=(x-patch.x)+(z-patch.z)*patch.width;
        auto next=*this;
        if(beds[i]!=floor(i)) {
            if(std::abs(beds[i]-floor(i))!=1)return false;
            if(returning && !next.displace(i,beds[i]))return false;
            // Stable cell identities, fixed edge stencil. Only this floor
            // changed. Old accepted flights still belong to their targets.
            next.flow.pools[i].bed=beds[i];
            // A return can raise a neighbouring surface into a falling
            // batch. Settle that contact before publishing or saving.
            if(returning)next.flow.land();
            next.flow.rates.clear();
            next.flow.settled=false;
        }
        next.seen=land.revision();
        next.validate();
        static_assert(std::is_nothrow_move_assignable_v<Geology> &&
                      std::is_nothrow_move_assignable_v<TerrainWater>);
        owner=std::move(land);
        *this=std::move(next);
        return true;
    } catch(const std::invalid_argument &) {return false;}
}
void TerrainWater::advance() {
    flow.advance();
    if(flow.resting())return;
    for(unsigned i=0;i<size();i++)if(border(i) && flow.pools[i].water.kg)
        collected.add(flow.drain(i,flow.pools[i].water.kg));
}
size_t TerrainWater::storageBytes() const {
    return sizeof(*this)-sizeof(flow)+flow.storageBytes()+source.capacity();
}

save::Bytes TerrainWater::checkpoint(const Geology &g) const {
    validate();
    valid(seen==g.revision());
    records::Writer w;
    w.put(0x31525457); // WTR1
    w.put(records::checksum(g.checkpoint()));
    w.wide(seen);
    w.wide(serial);
    w.put(unsigned(patch.x));w.put(unsigned(patch.z));
    w.put(patch.width);w.put(patch.depth);
    w.put(unsigned(patch.seedX));w.put(unsigned(patch.seedZ));
    w.real(supply.kg);w.real(supply.joules);
    w.real(collected.kg);w.real(collected.joules);
    auto data=flow.encode(resolved);
    w.data.insert(w.data.end(),data.begin(),data.end());
    records::seal(w);
    return std::move(w.data);
}
TerrainWater TerrainWater::restore(records::View bytes,const Geology &g) {
    auto r=records::openChecked(bytes);
    valid(r.get()==0x31525457 && r.get()==records::checksum(g.checkpoint()) && r.wide()==g.revision());
    auto commands=r.wide();
    Site s{int(r.get()),int(r.get()),r.get(),r.get(),int(r.get()),int(r.get())};
    TerrainWater t(g,s);
    t.serial=commands;
    t.supply={r.real(),r.real()};
    t.collected={r.real(),r.real()};
    auto state=records::openChecked(r.rest);
    valid(state.get()==resolved && state.get()==s.width && state.get()==s.depth);
    t.flow=NaturalWater::readState(state,std::move(t.flow));
    t.validate();
    return t;
}
} // namespace spatial
