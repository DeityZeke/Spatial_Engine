#pragma once
#include "condensed.hpp"
#include "geology.hpp"
#include "property.hpp"
#include "summaries.hpp"
#include "terrain_scales.hpp"
#include <set>

namespace formations {
// A frozen GEO1 branch below the ridge. Inside the admitted support the
// two exact partitions own material and thermal observations respectively.
// Other queries stay with the host. No application save format changes.
class ThermalCore {
    template<class T> using Field=spatial::Condensed<T>;
    using Rock=spatial::Rock;
    using Grid=spatial::GridBox;
    using Cell=spatial::Cell;
    using Geology=spatial::Geology;
    using Bytes=spatial::save::Bytes;
    static constexpr Cell stride=8;
    static constexpr int x=-896,y=-192,z=16;
    static constexpr Grid extent{{x*1024,y*1024,z*1024},{(x+16)*1024,(y+16)*1024,(z+16)*1024}};
    static constexpr unsigned span=2048;
    // Each restored tile can introduce six planes. Keep canonical
    // replay below the field's maximum refinement depth of 128.
    static constexpr unsigned recordLimit=16;
    static_assert(stride*spatial::pitch==TerrainScales::microvoxel);
public:
    // Thermal observations are 2x2x2 fine cells in the low two metres
    // along each axis. Addresses are relative to the signed world block.
    using Key=std::array<unsigned,3>;
    static spatial::Box bounds(){return extent.bounds();}
    static Grid tile(Key key) {
        auto g=extent;
        for(int i=0;i<3;++i) {
            spatial::records::valid(key[i]<128);
            g.lo[i]+=2*stride*key[i];g.hi[i]=g.lo[i]+2*stride;
        }
        return g;
    }
private:
    static Rock certify(const Geology &geo) {
        auto pieces=geo.fragments(x,y,z,16,16,16);
        spatial::records::valid(pieces.size()==1 && pieces[0].support==bounds() &&
                               Geology::solid(Rock(pieces[0].source)));
        return Rock(pieces[0].source);
    }
    static Grid shaft(unsigned row,unsigned column) {
        spatial::records::valid(row<span && column<span);
        auto g=extent;
        g.lo[1]+=row*stride;g.hi[1]=g.lo[1]+stride;
        g.lo[2]+=column*stride;g.hi[2]=g.lo[2]+stride;
        return g;
    }
    Rock rock;
    unsigned identity;
    Field<Rock> solid;
    Field<double> rise{extent,stride};
    std::set<Key> keys; // directory only, no scalar inventory
    spatial::SparseSummaries index{1};
    std::optional<std::pair<unsigned,unsigned>> drill;
    void write(Key key,Field<double>::Value value) {
        auto g=tile(key);
        auto b=g.bounds();
        auto next=rise.painted(g,value);
        auto updated=keys;
        auto cache=index;
        spatial::Aggregate sum;
        if(value.state==spatial::Coverage::empty)updated.erase(key);
        else {
            updated.insert(key);
            sum=value.state==spatial::Coverage::unavailable?spatial::Aggregate::unavailable(b):
                spatial::Aggregate::uniform(b,*value.payload,Geology::inventory(rock,1.).capacity);
        }
        spatial::SummaryChange change{b,sum};
        cache.publish({&change,1});
        rise=std::move(next);keys.swap(updated);index=std::move(cache);
    }
    static auto address(spatial::Vec p) {
        return std::array<Cell,3>{spatial::index(p.x),spatial::index(p.y),spatial::index(p.z)};
    }
public:
    explicit ThermalCore(const Geology &geo):rock(certify(geo)),
        identity(spatial::records::checksum(geo.checkpoint())),
        solid(extent,stride,Field<Rock>::Value::solid(rock)) {}
    auto material() const {return solid.summary();}
    auto thermal() const {return rise.summary();}
    const auto &summaries() const {return index;}
    Rock sample(spatial::Vec p) const {return solid.at(address(p)).payload.value_or(Rock::air);}
    auto anomaly(spatial::Vec p) const {return rise.at(address(p));}
    std::optional<double> temperature(spatial::Vec p) const {
        auto reading=anomaly(p);
        if(sample(p)==Rock::air || reading.state==spatial::Coverage::unavailable)return {};
        auto q=Geology::inventory(rock,1.);
        return q.energy/q.capacity+reading.payload.value_or(0.);
    }
    std::optional<spatial::Inventory> retained() const {
        auto sum=index.all();
        if(sum.unknown)return {};
        constexpr double d=TerrainScales::microvoxel;
        auto q=Geology::inventory(rock,double(*solid.summary().occupied)*d*d*d);
        q.energy+=sum.total;
        return q;
    }
    spatial::Inventory stock() const {
        return Geology::inventory(rock,drill?16*TerrainScales::microvoxel*TerrainScales::microvoxel:0.);
    }
    bool bore(unsigned row,unsigned column,size_t budget=65536) {
        if(drill || row>=span || column>=span)return false;
        auto g=shaft(row,column);
        // The stock model carries unheated geological material only.
        if(!index.query(g.bounds()).value.empty())return false;
        solid=solid.painted(g,{},budget);
        drill.emplace(row,column);
        return true;
    }
    bool repair() {
        if(!drill)return false;
        solid=solid.painted(shaft(drill->first,drill->second),Field<Rock>::Value::solid(rock));
        drill.reset();
        return true;
    }
    // An absent tile uses the geological baseline. A missing reading
    // explicitly withholds evidence. A zero rise is an observed baseline.
    bool record(Key key,std::optional<double> increase) {
        if(keys.size()>=recordLimit || keys.contains(key) ||
           (increase && !(*increase>=0 && *increase<=100)))return false;
        auto b=tile(key).bounds();
        if(drill && spatial::volume(spatial::intersection(b,shaft(drill->first,drill->second).bounds())))return false;
        write(key,increase?Field<double>::Value::solid(*increase):
              Field<double>::Value{spatial::Coverage::unavailable,0.});
        return true;
    }
    // Export any known excess heat to the caller before clearing the
    // observation. Removing an unavailable marker exports no inventory.
    double retire(Key key) {
        spatial::records::valid(keys.contains(key));
        double joules=index.query(tile(key).bounds()).value.total;
        write(key,{});
        return joules;
    }
    Bytes checkpoint() const {
        spatial::records::Writer w;
        w.put(0x31435254); // TRC1 fixes the world support, pitch and tool
        w.put(identity);w.put(unsigned(rock));
        w.put(drill?drill->first:span);w.put(drill?drill->second:span);
        w.put(unsigned(keys.size()));
        for(auto key:keys) {
            for(auto k:key)w.put(k);
            auto v=rise.at(tile(key).lo);
            bool known=v.state==spatial::Coverage::uniform;
            w.put(known);if(known)w.real(*v.payload);
        }
        spatial::records::seal(w);
        return std::move(w.data);
    }
    static ThermalCore restore(spatial::records::View bytes,const Geology &geo) {
        using spatial::records::valid;
        auto r=spatial::records::openChecked(bytes);
        ThermalCore core(geo);
        valid(r.get()==0x31435254 && r.get()==core.identity && r.get()==unsigned(core.rock));
        auto row=r.get(),column=r.get();
        if(row!=span || column!=span)valid(core.bore(row,column));
        unsigned n=r.get();
        valid(n<=recordLimit);
        for(unsigned i=0;i<n;++i) {
            Key key{r.get(),r.get(),r.get()};
            unsigned known=r.get();
            valid(known<=1 && (core.keys.empty() || *core.keys.rbegin()<key));
            valid(core.record(key,known?std::optional{r.real()}:std::nullopt));
        }
        valid(r.rest.empty());
        return core;
    }
};
} // namespace formations
