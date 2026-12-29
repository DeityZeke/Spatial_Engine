#pragma once
// I1h / R-C2 with an optional, experimental branch for heated stock.
#include "geology.hpp"
#include "mutable_stock.hpp"
#include <set>

namespace terrain_trial {
using namespace spatial;
using Point=std::array<int,3>;
using records::valid;

// A single sorted array or one array per occupied signed 16^3 prefix.
// Keep full identity width, including in the small offset case.
template<class K> struct Entries {
    struct Entry { K key; Rock rock; DomainId id; };
    std::vector<Entry> cells;
    auto lower(K k) const {
        return std::lower_bound(cells.begin(),cells.end(),k,[](auto &e,K v){return e.key<v;});
    }
    const Entry *find(K k) const {
        auto i=lower(k);
        return i==cells.end() || i->key!=k?nullptr:&*i;
    }
    void add(K k,Rock r,DomainId id) {
        auto i=lower(k);
        valid(i==cells.end() || i->key!=k);
        cells.insert(i,{k,r,id});
    }
    void remove(K k) {cells.erase(lower(k));} // only after finding the receipt
    size_t bytes() const {return cells.capacity()*sizeof(Entry);}
    size_t directory() const {return 0;}
    size_t buffers() const {return cells.capacity()!=0;}
    void visit(auto op) const {for(auto &e:cells) op(e.key,e.rock,e.id);}
};
using Direct=Entries<Point>;
struct Prefix {
    struct Page {Point base; Entries<std::uint16_t> data;};
    std::vector<Page> pages;
    static Point base(Point p) {
        for(auto &x:p) x=(x>>4)*16; // C++20 signed arithmetic shift rounds down
        return p;
    }
    static std::uint16_t key(Point p) {
        return std::uint16_t((p[0]&15)|((p[1]&15)<<4)|((p[2]&15)<<8));
    }
    auto lower(Point b) const {
        return std::lower_bound(pages.begin(),pages.end(),b,[](auto &e,Point v){return e.base<v;});
    }
    auto find(Point p) const {
        auto i=lower(base(p));
        return i==pages.end() || i->base!=base(p)?nullptr:i->data.find(key(p));
    }
    void add(Point p,Rock r,DomainId id) {
        auto b=base(p);
        auto i=lower(b);
        if(i!=pages.end() && i->base==b) {
            pages[size_t(i-pages.begin())].data.add(key(p),r,id);
        } else {
            Page page{b,{}};
            page.data.add(key(p),r,id);
            pages.insert(i,std::move(page));
        }
    }
    void remove(Point p) {
        auto i=lower(base(p));
        auto &d=pages[size_t(i-pages.begin())].data;
        d.remove(key(p));
        if(d.cells.empty()) pages.erase(i);
    }
    size_t directory() const {return pages.capacity()*sizeof(Page);}
    size_t buffers() const {return pages.size()+(pages.capacity()!=0);}
    size_t bytes() const {
        auto n=directory();
        for(auto &page:pages) n+=page.data.bytes();
        return n;
    }
    void visit(auto op) const {
        for(auto &[b,d]:pages) d.visit([&](int k,Rock r,DomainId id) {
            op(Point{b[0]+(k&15),b[1]+((k>>4)&15),b[2]+(k>>8)},r,id);
        });
    }
};

template<class Directory> class Stock {
    // A frozen unit's definition is a function of version and rock.
    // Obtain it once from the engine without mirroring its material table.
    struct Unit {ThermalMaterial material{}; Inventory q{};};
    Geology base;
    std::array<Unit,unsigned(Rock::unknown)> kinds{};
    Directory cuts;
    Inventory total{};
    Inventory pooled{};
    std::vector<SolidOwner> separate;
    std::uint64_t transfers{};
    Journal history;
    static void accumulate(Inventory &stock,Inventory u,double sign) {
        stock.volume+=sign*u.volume;
        stock.mass+=sign*u.mass;
        stock.capacity+=sign*u.capacity;
        stock.energy+=sign*u.energy;
    }
    void add(Point p,Rock r,DomainId id) {
        auto &u=kinds[unsigned(r)];
        if(!u.q.volume) {
            auto probe=base;
            valid(probe.dig(p[0],p[1],p[2]));
            u={probe.parcel(p[0],p[1],p[2])->definitions().front(),probe.inventory()};
        }
        cuts.add(p,r,id);
        accumulate(total,u.q,1);
        accumulate(pooled,u.q,1);
    }
    Journal stage(Point p,bool remove) const {
        auto [x,y,z]=p;
        Support support{alignedBox({{double(x),double(y),double(z)},{x+1.,y+1.,z+1.}}).bounds(),{}};
        Change c{Geology::terrain,Channel::geometry,{},{}};
        (remove?c.before:c.after)=support;
        return history.stage(revision(),Geology::terrain,{c});
    }
    auto piece(DomainId id) const {
        return std::find_if(separate.begin(),separate.end(),[&](auto &v){return v->highWater()==id;});
    }
    SolidOwner materialize(Rock r,DomainId id) const {
        return std::make_shared<const MaterialAssembly>(SolidGeometry::grid,id,Rigid{},
            std::vector<ThermalMaterial>{kinds[unsigned(r)].material},0);
    }
public:
    static constexpr size_t limit=32768;
    static constexpr size_t objectLimit=64;
    explicit Stock(int width=4000,int depth=384,unsigned seed=Geology::defaultSeed):base(width,depth,seed) {}
    const Directory &index() const {return cuts;}
    size_t count() const {return size_t(total.volume);}
    Inventory inventory() const {return total;}
    Inventory pooledInventory() const {return pooled;}
    size_t objects() const {return separate.size();}
    Revision revision() const {return history.revision();}
    const Journal &journal() const {return history;}
    Rock sample(int x,int y,int z) const {
        return cuts.find({x,y,z})?Rock::air:base.sample(x,y,z);
    }
    bool dig(int x,int y,int z) {
        auto r=sample(x,y,z);
        if(!Geology::solid(r) || count()==limit) return false;
        auto next=stage({x,y,z},true);
        add({x,y,z},r,next.revision());
        history=std::move(next);
        return true;
    }
    bool replace(int x,int y,int z) {
        Point p{x,y,z};
        auto hit=cuts.find(p);
        if(!hit || piece(hit->id)!=separate.end()) return false;
        auto next=stage(p,false);
        auto q=kinds[unsigned(hit->rock)].q;
        cuts.remove(p);
        accumulate(total,q,-1);
        accumulate(pooled,q,-1);
        history=std::move(next);
        return true;
    }
    // Move one receipt between the pooled inventory and a distinct
    // assembly. Its original support remains absent in both. A heated
    // owner no longer meets the original aggregation contract.
    // Publish a change to the receipt, never a terrain geometry event.
    bool individual(Point p,bool split) {
        auto hit=cuts.find(p);
        if(!hit) return false;
        auto i=piece(hit->id);
        if((i==separate.end())!=split || (split && separate.size()==objectLimit)) return false;
        if(!split && hot::pulses(**i)) return false;
        auto [x,y,z]=p;
        Support receipt{alignedBox({{double(x),double(y),double(z)},{x+1.,y+1.,z+1.}}).bounds(),{}};
        auto next=history.stage(revision(),Geology::terrain,
            {{Geology::terrain,Channel::representation,receipt,receipt}});
        if(split) separate.push_back(materialize(hit->rock,hit->id));
        else separate.erase(i);
        accumulate(pooled,kinds[unsigned(hit->rock)].q,split?-1:1);
        ++transfers;
        history=std::move(next);
        return true;
    }
    // Owner transitions never use the read-only parcel() reconstruction.
    // The directory keeps only the source hole, rock and current identity.
    // The assembly in separate holds the sole independent physical state.
    bool heat(Point p,DomainId id,Revision expected,unsigned joules) {
        auto hit=cuts.find(p);
        if(expected!=revision() || !hit || hit->id!=id) return false;
        auto i=piece(id);
        if(i==separate.end()) return false;
        auto replacement=hot::heated(**i,joules);
        if(!replacement) return false;
        // The first pulse refines the thermal partition. Forward both
        // the field and representation evidence from that same operation.
        const auto &change=replacement->solid().body.journal().records().back();
        auto next=history.stage(expected,id,change.changes);
        separate[size_t(i-separate.cbegin())]=std::move(replacement);
        total.energy+=joules; // integral input, distinct from the pooled balance
        history=std::move(next);
        return true;
    }
    // Read handle, never a second mutable stock owner.
    SolidOwner parcel(int x,int y,int z) const {
        auto hit=cuts.find({x,y,z});
        if(!hit) return {};
        auto i=piece(hit->id);
        return i==separate.end()?materialize(hit->rock,hit->id):*i;
    }
    size_t storageBytes() const {
        size_t bytes=sizeof(*this)+cuts.bytes()+separate.capacity()*sizeof(SolidOwner);
        for(auto &v:separate) {
            auto &part=v->solid();
            bytes+=sizeof(*v)+v->definitions().size_bytes()+part.scene.items.capacity()*sizeof(Item)+
                part.fragments.capacity()*sizeof(Fragment)+part.body.storageBytes()-sizeof(ThermalBody)+
                part.body.snapshot()->get(v->highWater()).geometry->storageBytes();
        }
        for(auto &c:history.records()) bytes+=sizeof(c)+c.changes.capacity()*sizeof(Change);
        return bytes;
    }
    save::Bytes checkpoint() const {
        // Use the unmodified GEO1 wire contract within its published bound.
        // RCT1 is experiment-only, never sent to the production loader.
        records::Writer w;
        bool extended=count()>Geology::editLimit || transfers;
        Revision pulses=0;
        for(auto &m:separate) pulses+=hot::pulses(*m);
        w.put(pulses?hot::tag:extended?0x31544352:0x314f4547);
        w.put(Geology::version);w.put(base.seed());w.put(base.extent());w.put(base.depth());
        w.wide(revision());w.put(unsigned(count()));
        if(extended) w.wide(transfers);
        if(pulses) {w.wide(pulses);w.real(total.energy);}
        auto emit=[&](Point p,Rock r,DomainId id) {
            for(int x:p) w.put(unsigned(x));
            auto i=piece(id);
            bool individual=i!=separate.end();
            bool changed=individual && hot::pulses(**i);
            w.put(unsigned(r)|(individual?256u:0u)|(changed?512u:0u));w.wide(id);
            if(changed) {
                auto data=MaterialCheckpoint{**i,revision(),hot::origin(p,base.seed())}.encode();
                w.put(unsigned(data.size()));
                w.data.insert(w.data.end(),data.begin(),data.end());
            }
        };
        if constexpr(std::is_same_v<Directory,Direct>) cuts.visit(emit);
        else {
            Direct sorted;
            sorted.cells.reserve(count());
            cuts.visit([&](Point p,Rock r,DomainId id){sorted.cells.push_back({p,r,id});});
            std::sort(sorted.cells.begin(),sorted.cells.end(),[](auto &a,auto &b){return a.key<b.key;});
            sorted.visit(emit);
        }
        records::seal(w);
        return std::move(w.data);
    }
    static Stock restore(records::View bytes) {
        auto reader=records::openChecked(bytes);
        auto tag=reader.get();
        valid(reader.get()==Geology::version);
        auto seed=reader.get(),w=reader.get(),d=reader.get();
        Stock s(int(w),int(d),seed);
        auto rev=reader.wide();
        auto n=reader.get();
        bool heated=tag==hot::tag;
        if(tag==0x31544352u || heated) s.transfers=reader.wide();
        auto remaining=heated?reader.wide():0;
        double energy=heated?reader.real():0;
        valid(heated?(remaining>0 && s.transfers>0):
              tag==(n<=Geology::editLimit && !s.transfers?0x314f4547u:0x31544352u));
        valid(n<=limit && rev>n && s.transfers<=rev-1-n && remaining<=rev-1-n-s.transfers &&
              (rev-1-n-s.transfers-remaining)%2==0 && reader.rest.size()>=size_t(n)*24);
        std::set<DomainId> used;
        for(unsigned i=0;i<n;++i) {
            Point p{int(reader.get()),int(reader.get()),int(reader.get())};
            auto r=reader.get();
            auto id=reader.wide();
            auto k=s.base.sample(p[0],p[1],p[2]);
            auto flags=r&~255u;
            bool changed=flags==768u;
            valid(flags==0 || flags==256u || (changed && heated));
            valid(Geology::solid(k) && (r&255u)==unsigned(k) && id>Geology::terrain && id<=rev &&
                  used.insert(id).second);
            s.add(p,k,id);
            if(r&256u) {
                valid(s.objects()<objectLimit && id<rev);
                if(changed) {
                    auto bytes=reader.take(reader.get());
                    auto m=hot::restore(bytes,rev,id,s.kinds[unsigned(k)].material,p,seed);
                    auto pulses=hot::pulses(*m);
                    valid(pulses<=remaining && pulses<rev-id);
                    remaining-=pulses;
                    s.total.energy+=m->budget().supplied;
                    s.separate.push_back(std::move(m));
                } else s.separate.push_back(s.materialize(k,id));
                accumulate(s.pooled,s.kinds[unsigned(k)].q,-1);
            }
        }
        valid(!remaining && reader.rest.empty() && (!heated || energy==s.total.energy));
        valid(s.objects()<=s.transfers && (s.transfers-s.objects())%2==0);
        s.history=Journal(rev);
        return s;
    }
};
} // namespace terrain_trial
