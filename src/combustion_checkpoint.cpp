#include "combustion_air.hpp"
#include "air_panels.hpp"

namespace spatial {
namespace {
constexpr unsigned magic=0x01414353, maxRecords=262144;
using records::valid;
}

// The saved order is the gas reduction order and the oxygen arrival order.
// Omit derived slots, pending increments and future plans. Pressure inputs are optional.
save::Bytes CombustionAir::checkpoint(History history) const {
    valid(preset.has_value() && fires.size()<=maxRecords && field.records()<=maxRecords && current.cells.size()<=maxRecords);
    records::Writer w;
    bool timed=frequency!=20 || accepted!=elapsed*3000;
    w.put(timed?0x03414353:grid?0x02414353:magic);
    w.put(*preset==Profile::experimental);
    w.put(field.width);
    w.put(field.height);
    w.box(field.world);
    w.put(unsigned(field.policy.regionTiles));
    w.wide(elapsed);
    if(timed) {
        w.put(frequency);
        w.wide(accepted);
        w.put(bool(grid));
    }
    w.put(unsigned(fires.size()));
    for(auto &f:fires) {
        auto &p=f.charge.properties();
        for(double v:{p.joules,p.oxygenKg,p.sootKg,p.addedWaterKg,p.waterC,p.radiantShare,
                      p.materialShare,p.cutoff,p.full}) w.real(v);
        w.vec(f.burner.position);
        w.real(f.kgPerSecond);
        w.real(f.burner.fuel);
        w.put(f.burner.on);
        w.real(f.last.airJ);
        w.real(f.intensity);
    }
    w.put(unsigned(field.records()));
    for(size_t i=0;i<field.records();++i) {
        auto [k,v]=field.observedEntry(i);
        w.put(unsigned(k[0])|(unsigned(k[1])<<10)|(unsigned(k[2])<<20));
        w.real(v.smoke);
        w.real(v.joules);
    }
    if(grid) {
        w.real(grid->ppm);
        w.put(grid->grouping==Grouping::gradient);
        w.put(unsigned(grid->blocks.size()));
        for(auto b:grid->blocks) {
            w.put(b.key);
            w.put(b.mask);
            if(!b.mask) w.real(grid->values[b.offset]);
            else for(unsigned i=0;i<8;++i) if(b.mask&(1u<<i))
                w.real(observed({OxygenGrid::child(b.key,i),grid->values[OxygenGrid::rank(b,i)]}));
        }
    } else w.put(unsigned(current.cells.size()));
    for(size_t i=0;i<current.cells.size();++i) {
        auto cell=current.cells[order.empty()?i:order[i]];
        w.put(cell.key);
        w.real(observed(cell));
    }
    valid(history==History::physical || history==History::pressure);
    w.put(history==History::pressure);
    if(history==History::pressure) {
        w.real(field.wind);
        w.put(bool(field.geometry));
        if(field.geometry) {
            auto tiles=panelTiles(*field.geometry,{double(field.width),double(field.height),double(field.width)});
            valid(tiles.size()<=3*maxRecords);
            w.put(unsigned(tiles.size()));
            for(auto &t:tiles) {
                w.vec(t.low);
                w.put(t.axis);
                w.real(t.open);
            }
        }
        w.put(unsigned(field.regions.size()));
        for(auto &region:field.regions) {
            w.box(region.box);
            region.flow.writeBasis(w);
        }
    }
    w.put(records::checksum(w.data));
    return std::move(w.data);
}

CombustionAir CombustionAir::restore(records::View bytes,std::shared_ptr<const AirPanels> panels) {
    valid(bytes.size()>=4 && bytes.size()<=96*1024*1024);
    records::Reader r{bytes.first(bytes.size()-4)},tail{bytes.last(4)};
    valid(tail.get()==records::checksum(r.rest));
    unsigned version=r.get();
    bool timed=version==0x03414353;
    valid(version==magic || version==0x02414353 || timed);
    auto profile=r.get(),w=r.get(),h=r.get();
    valid(profile<2 && w<=512 && h<=512);
    auto bounds=r.box();
    CombustionAir result(w,h,bounds,profile?Profile::experimental:Profile::reference,false,r.get());
    auto ticks=r.wide();
    if(timed) {
        result.configureRate(r.get());
        result.accepted=r.wide();
        auto grouped=r.get();
        valid(grouped<=1 && ticks<=result.accepted &&
              ticks>=result.accepted/(unitsPerSecond/result.frequency)+(result.accepted%(unitsPerSecond/result.frequency)!=0));
        if(grouped) result.groupOxygen(0);
    } else {
        valid(ticks<=UINT64_MAX/3000);
        result.accepted=ticks*3000;
        if(version!=magic) result.groupOxygen(0);
    }
    result.elapsed=ticks;
    auto count=r.get();
    valid(count<=maxRecords);
    for(unsigned i=0;i<count;++i) {
        FuelCharge charge({r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real()});
        auto pos=r.vec();
        result.light(pos,0,r.real(),charge);
        auto &f=result.fires.back();
        f.burner.fuel=r.real();
        auto on=r.get();
        valid(on<2 && f.burner.fuel>=0);
        f.burner.on=on;
        f.last=charge.use(r.real());
        f.intensity=r.real();
        valid(f.intensity>=0 && f.intensity<=1);
    }
    auto address=[&](unsigned k) {
        SharedAir::Key key(int(k&1023),int((k>>10)&1023),int(k>>20));
        valid(bounds.contains({key[0]*.5,key[1]*.5,key[2]*.5}));
        return key;
    };
    count=r.get();
    valid(count<=maxRecords && count<=r.rest.size()/20);
    auto &gas=result.field.values;
    gas.reserve(count);
    for(unsigned i=0;i<count;++i) {
        auto k=address(r.get());
        SharedAir::Contents v{r.real(),r.real()};
        valid((gas.empty() || gas.back().first<k) && v.smoke>=0 && v!=SharedAir::Contents{});
        double delta=v.joules/(.125*AirField::capacity);
        valid(delta>=-200 && delta<=2000);
        gas.emplace_back(k,v);
    }
    if(result.grid) {
        auto &g=*result.grid;
        g.ppm=r.real();
        valid(g.ppm>=0 && g.ppm<=1e6);
        auto mode=r.get();
        valid(mode<=1);
        g.grouping=mode?Grouping::gradient:Grouping::nearAmbient;
        count=r.get();
        valid(count<=maxRecords && count*16<=r.rest.size());
        for(unsigned i=0;i<count;++i) {
            unsigned k=r.get(),mask=r.get();
            valid(k==OxygenGrid::parent(k) && mask<=255 && g.index.insert(k)==i);
            address(k);
            address(OxygenGrid::child(k,7));
            g.blocks.push_back({k,unsigned(g.values.size()),mask});
            int n=mask?std::popcount(mask):1;
            valid(g.values.size()+n<=maxRecords);
            for(int j=0;j<n;++j) {
                double v=r.real();
                valid(v>0 && v<=AirField::oxygen*(mask?.125:1.) && (mask || v*.125>0));
                g.values.push_back(v);
            }
        }
        count=0;
    } else count=r.get();
    valid(count<=maxRecords && count*12<=r.rest.size());
    for(unsigned i=0;i<count;++i) {
        auto k=r.get();
        address(k);
        result.current.add(k,r.real());
        valid(result.current.cells.size()==i+1);
    }
    auto history=r.get();
    valid(history<=1);
    if(history) {
        auto &field=result.field;
        field.wind=r.real();
        valid(std::abs(field.wind)<=1 && r.get()==unsigned(bool(panels)));
        if(panels) {
            auto tiles=panelTiles(*panels,{double(w),double(h),double(w)});
            valid(tiles.size()==r.get() && tiles.size()<=3*maxRecords);
            for(auto &t:tiles)
                valid(t.low==r.vec() && unsigned(t.axis)==r.get() && t.open==r.real());
        }
        field.geometry=panels;
        count=r.get();
        valid(count<=512);
        size_t total=0;
        for(unsigned i=0;i<count;++i) {
            auto box=r.box();
            for(int d=0;d<3;++d)
                valid(box.lo[d]>=bounds.lo[d] && box.hi[d]<=bounds.hi[d] && box.hi[d]>box.lo[d] &&
                      std::floor(box.lo[d])==box.lo[d] && std::floor(box.hi[d])==box.hi[d]);
            for(auto &old:field.regions) valid(!overlaps(box,old.box));
            auto span=(box.hi-box.lo)*2;
            total+=size_t(span.x*span.y*span.z);
            valid(total<=maxRecords && span.x*span.y*span.z<=field.policy.regionTiles);
            ThermalFlow flow(w,h,box,ThermalFlow::Mode::basis,ThermalFlow::Boundary::open,
                             field.policy.tolerance,field.policy.regionTiles,field.policy.solver);
            flow.exterior=bounds;
            auto local=panels && result.options.localShelter?pressurePanels(*panels,box,nullptr):nullptr;
            flow.rebuildBasis(r,result.options.localShelter?local:panels);
            // Force a fresh fit even on the first quiet step. No future
            // increments or pressure hold are authorized by the file.
            field.regions.push_back({box,std::move(flow),true,0});
            field.regions.back().panels=std::move(local);
        }
    }
    valid(r.rest.empty());
    return result;
}
} // namespace spatial
