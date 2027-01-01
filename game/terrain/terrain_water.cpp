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
    valid(!site.reach || (site.receiver && site.receiver->splitZ>site.z &&
          site.receiver->splitZ<site.z+int(site.depth)));
    source.resize(size());
    auto measure=[&](int sx,int sz,Port port){
        auto bowl=Terrace::inspect(initial,sx,sz);
        valid(bowl.result==Terrace::Result::closed);
        if(port==Port::source)rim=bowl.floor+1;
        if(port==Port::receiver)receiverRim=bowl.floor+1;
        valid(site.reach || rim==bowl.floor+1);
        for(auto box:bowl.interior) {
            int x=int(box.lo.x)-site.x,z=int(box.lo.z)-site.z;
            valid(x>0 && z>0 && x+1<int(site.width) && z+1<int(site.depth));
            unsigned i=x+z*site.width;
            valid(!source[i] && region(i)==unsigned(port!=Port::source));
            source[i]=static_cast<unsigned char>(port);
        }
        capacity+=SettledBasin(std::move(bowl.interior)).capacityKg();
    };
    measure(site.seedX,site.seedZ,Port::source);
    if(site.receiver) {
        measure(site.receiver->x,site.receiver->z,Port::receiver);
        if(site.reach) {
            measure(site.reach->x,site.reach->z,Port::overflow);
            valid(receiverRim<rim);
            if(dynamic())publishCurrent(std::vector<Current>(size()));
        } else for(unsigned i=0;i<size();++i)if(border(i))valid(floor(i)>=rim);
    }
    supply={capacity,capacity*specific};
    flow.settled=true;
}
bool TerrainWater::border(unsigned i) const {
    return i<patch.width || i>=size()-patch.width || i%patch.width==0 || i%patch.width+1==patch.width;
}
TerrainWater::Balance TerrainWater::balance() const {
    valid(ready());
    Balance b{};
    b.supply=supply.kg;
    b.collected=collected.kg;
    b.flight=flow.transitM3()*rho;
    b.filled=flow.added.kg;
    b.withdrawn=flow.removed.kg-collected.kg;
    for(unsigned i=0;i<size();i++) {
        double kg=flow.pools[i].water.kg;
        if(inlet(i)) b.source+=kg;
        else if(inlet(i,Port::receiver)) b.receiver+=kg;
        else if(inlet(i,Port::overflow)) b.overflow+=kg;
        else if(patch.reach) b.reach+=kg;
        else if(floor(i)<rim-1) b.lower+=kg;
        else if((i && source[i-1]) || (i+1<size() && source[i+1]) ||
                (i>=patch.width && source[i-patch.width]) ||
                (i+patch.width<size() && source[i+patch.width])) b.outlet+=kg;
        else b.reach+=kg;
    }
    for(auto f:flows()) {
        b.netOutM3s+=(int(inlet(f.from))-int(inlet(f.to)))*f.m3s;
        if(patch.reach) {
            for(auto port:{Port::receiver,Port::overflow}) {
                auto &q=port==Port::receiver?b.intoReceiverM3s:b.intoOverflowM3s;
                q+=(int(inlet(f.to,port))-int(inlet(f.from,port)))*f.m3s;
            }
        } else b.intoReceiverM3s+=(int(region(f.to))-int(region(f.from)))*f.m3s;
    }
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
    valid(!patch.receiver || patch.reach || !collected.kg);
    for(unsigned i=0;i<size();++i) {
        auto q=flow.pools[i].water;
        valid((!border(i) || (patch.receiver && !patch.reach?floor(i)>=rim:!q.kg)) &&
              std::abs(q.joules-specific*q.kg)<.001);
        if(dynamic()) {
            auto p=momentum(i);
            valid(std::abs(p.x)<=128*q.kg && std::abs(p.z)<=128*q.kg);
        }
    }
    for(auto f:flights()) valid(std::abs(f.joules-specific*rho*f.m3)<.001);
}
bool TerrainWater::transfer(records::U64 expected,double kg,Port port) {
    if(!ready() || serial!=expected || serial==UINT64_MAX || !std::isfinite(kg) || !kg ||
       (port!=Port::source && port!=Port::receiver))return false;
    auto next=*this;
    double room=0;
    double top=port==Port::source?rim:receiverRim;
    auto limit=[&](unsigned i){
        return kg>0?std::max(0.,rho*(top-flow.level(i))):flow.pools[i].water.kg;
    };
    for(unsigned i=0;i<size();++i) if(inlet(i,port))room+=limit(i);
    double amount=std::min(std::abs(kg),room);
    if(kg>0)amount=std::min(supply.kg,amount);
    if(amount<1.e-8)return false;
    double left=amount;
    for(unsigned i=0;i<size();++i) if(inlet(i,port) && left>0) {
        double share=std::min({left,limit(i),limit(i)*amount/room});
        if(!share)continue;
        if(kg>0)next.flow.pour(i,next.supply.take(share));
        else {
            next.scaleMomentum(i,1-share/flow.pools[i].water.kg);
            next.supply.add(next.flow.drain(i,share));
        }
        left-=share;
    }
    ++next.serial;
    next.validate();
    *this=std::move(next);
    return true;
}
bool TerrainWater::recover(records::U64 expected) {
    if(!ready() || serial!=expected || serial==UINT64_MAX || (!flow.inventory().kg && !collected.kg)) return false;
    auto next=*this;
    auto q=flow.inventory();
    next.supply.add(q);
    next.supply.add(collected);
    next.flow.removed.add(q);
    for(auto &p:next.flow.pools)p.water={};
    if(dynamic())next.publishCurrent(std::vector<Current>(size()));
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
    if(patch.reach) {
        // A submerged block displaces at most its own volume. Make a
        // wave in the open neighbours even if they are already above
        // the block's top. Keep the overlying layer and its velocity.
        unsigned count=0;
        for(unsigned j:{i-1,i+1,i-patch.width,i+patch.width})
            if(!border(j) && floor(j)<bed)++count;
        if(!count)return false;
        double kg=std::min(q.kg,rho);
        scaleMomentum(i,1-kg/q.kg);
        auto displaced=q.take(kg);
        for(unsigned j:{i-1,i+1,i-patch.width,i+patch.width})
            if(!border(j) && floor(j)<bed)
                flow.pools[j].water.add(displaced.take(displaced.kg/count--));
        return true;
    }
    for(unsigned j:{i-1,i+1,i-patch.width,i+patch.width}) {
        if(border(j))continue;
        double space=rho*(bed-flow.level(j));
        if(space>0)flow.pools[j].water.add(q.take(std::min(q.kg,space)));
        if(!q.kg) {scaleMomentum(i,0);return true;}
    }
    return false;
}
bool TerrainWater::editBatch(Geology &owner,Revision expected,std::span<const Cell> cells,bool returning) {
    if(cells.empty() || !ready() || seen!=expected || owner.revision()!=seen)return false;
    auto land=owner;
    auto next=*this;
    for(auto c:cells)if(!next.edit(land,land.revision(),c,returning))return false;
    owner=std::move(land);
    *this=std::move(next);
    return true;
}
bool TerrainWater::edit(Geology &owner,Revision expected,Cell c,bool returning) {
    if(!ready() || expected!=seen || expected!=owner.revision())return false;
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
        unsigned i=(x-patch.x)+(z-patch.z)*patch.width;
        // GEO1 edits affect one column. A newly lower minimum extends
        // the required lateral certificate across *every* column.
        int low=128,bed=land.surface(x,z);
        for(auto &p:flow.pools)low=std::min(low,int(p.bed));
        if(bed<low)discover(land,patch);
        else {
            if(bed>128 || land.sample(x,bed,z)!=Rock::air)return false;
            auto col=land.column(x,z);
            for(int h=low-1;h<bed;++h)if(!Geology::solid(land.sample(col,h)))return false;
        }
        auto next=*this;
        if(bed!=floor(i)) {
            if(std::abs(bed-floor(i))!=1)return false;
            if(returning && !next.displace(i,bed))return false;
            // Stable cell identities, fixed edge stencil. Only this floor
            // changed. Old accepted flights still belong to their targets.
            next.flow.pools[i].bed=bed;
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
    valid(ready());
    if(dynamic())advanceCurrent();
    else flow.advance();
    if((patch.receiver && !patch.reach) || flow.resting())return;
    for(unsigned i=0;i<size();i++)if(border(i) && flow.pools[i].water.kg) {
        scaleMomentum(i,0);
        collected.add(flow.drain(i,flow.pools[i].water.kg));
    }
}
size_t TerrainWater::storageBytes() const {
    return sizeof(*this)-sizeof(flow)+flow.storageBytes()+source.capacity()+currentBytes();
}

save::Bytes TerrainWater::unload(unsigned part) {
    valid(patch.receiver && !patch.reach && part<2 && !absent[part]);
    // Keep certified beds and the edge stencil. Move liquid, pending
    // arrivals and measured flows out together, each by destination.
    records::Writer w;
    w.put(0x314b414c); // LAK1, transient record paired with a live owner
    w.put(part);w.wide(seen);w.wide(serial);w.wide(flow.tick);
    for(unsigned i=0;i<size();++i)if(region(i)==part) {
        auto q=flow.pools[i].water;
        w.real(q.kg);w.real(q.joules);
    }
    auto belongs=[&](auto &f){return region(f.to)==part;};
    w.put(unsigned(std::count_if(flow.packets.begin(),flow.packets.end(),belongs)));
    for(auto &f:flow.packets)if(belongs(f)) {
        w.put(f.from);w.put(f.to);w.put(f.age);
        w.real(f.release);w.real(f.drop);w.real(f.m3);w.real(f.joules);
    }
    w.put(unsigned(std::count_if(flow.rates.begin(),flow.rates.end(),belongs)));
    for(auto &f:flow.rates)if(belongs(f)) {
        w.put(f.from);w.put(f.to);w.real(f.m3s);
    }
    records::seal(w);
    // No mutation before allocation and encoding succeed.
    absent[part]=records::Reader{records::View(w.data).last(4)}.get();
    for(unsigned i=0;i<size();++i)if(region(i)==part)flow.pools[i].water={};
    std::erase_if(flow.packets,belongs);
    std::erase_if(flow.rates,belongs);
    if(absent[1-part]) {
        std::vector<Flight>().swap(flow.packets);
        std::vector<WaterFlow>().swap(flow.rates);
    }
    return std::move(w.data);
}

bool TerrainWater::reload(records::View bytes) {
    try {
        auto r=records::openChecked(bytes);
        auto sum=records::checksum(r.rest);
        valid(r.get()==0x314b414c);
        auto part=r.get();
        valid(part<2 && absent[part]==sum && r.wide()==seen && r.wide()==serial && r.wide()==flow.tick);
        auto next=*this;
        for(unsigned i=0;i<size();++i)if(region(i)==part) {
            auto &q=next.flow.pools[i].water;
            q={r.real(),r.real()};
            q.validate();
        }
        for(unsigned n=r.get();n;--n) {
            Flight f{r.get(),r.get(),r.get(),r.real(),r.real(),r.real(),r.real()};
            valid(f.from<size() && f.to<size() && region(f.to)==part);
            next.flow.packets.push_back(f);
        }
        for(unsigned n=r.get();n;--n) {
            WaterFlow f{r.get(),r.get(),r.real()};
            valid(f.from<size() && f.to<size() && region(f.to)==part);
            next.flow.rates.push_back(f);
        }
        valid(r.rest.empty());
        next.absent[part].reset();
        if(next.ready()) {
            // Same order as the row-major stencil, including old batches
            // whose source now lies on the other side of the split.
            auto edge=[](auto &a,auto &b){return std::minmax(a.from,a.to)<std::minmax(b.from,b.to);};
            std::sort(next.flow.rates.begin(),next.flow.rates.end(),edge);
            std::sort(next.flow.packets.begin(),next.flow.packets.end(),[&](auto &a,auto &b){
                return a.age==b.age?edge(a,b):a.age>b.age;
            });
            next.validate();
        }
        *this=std::move(next);
        return true;
    } catch(const std::invalid_argument &){return false;}
}

save::Bytes TerrainWater::checkpoint(const Geology &g) const {
    validate();
    valid(seen==g.revision());
    records::Writer w;
    w.put(patch.reach?0x33525457:patch.receiver?0x32525457:0x31525457);
    w.put(records::checksum(g.checkpoint()));
    w.wide(seen);
    w.wide(serial);
    w.put(unsigned(patch.x));w.put(unsigned(patch.z));
    w.put(patch.width);w.put(patch.depth);
    w.put(unsigned(patch.seedX));w.put(unsigned(patch.seedZ));
    if(patch.receiver) {
        w.put(unsigned(patch.receiver->x));w.put(unsigned(patch.receiver->z));
        w.put(unsigned(patch.receiver->splitZ));
    }
    if(patch.reach) {
        w.put(unsigned(patch.reach->x));w.put(unsigned(patch.reach->z));w.put(dynamic());
        // Storage policy is disposable. Persist a canonical ordered field.
        if(dynamic())for(unsigned i=0;i<size();++i) {
            auto v=momentum(i);
            w.real(v.x);w.real(v.z);
        }
    }
    w.real(supply.kg);w.real(supply.joules);
    w.real(collected.kg);w.real(collected.joules);
    auto data=flow.encode(resolved);
    w.data.insert(w.data.end(),data.begin(),data.end());
    records::seal(w);
    return std::move(w.data);
}
TerrainWater TerrainWater::restore(records::View bytes,const Geology &g) {
    auto r=records::openChecked(bytes);
    auto tag=r.get();
    valid((tag==0x31525457 || tag==0x32525457 || tag==0x33525457) &&
          r.get()==records::checksum(g.checkpoint()) && r.wide()==g.revision());
    auto commands=r.wide();
    Site s{int(r.get()),int(r.get()),r.get(),r.get(),int(r.get()),int(r.get())};
    if(tag!=0x31525457)s.receiver=Receiver{int(r.get()),int(r.get()),int(r.get())};
    if(tag==0x33525457) {
        int x=int(r.get()),z=int(r.get());
        auto on=r.get();
        valid(on<=1);
        s.reach=Reach{x,z,on==1};
    }
    TerrainWater t(g,s);
    if(t.dynamic()) {
        std::vector<Current> values(t.size());
        for(auto &p:values)p={r.real(),r.real()};
        t.publishCurrent(values);
    }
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
