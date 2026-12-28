#include "float_tank.hpp"

namespace spatial::examples {
namespace {
Liquid fresh(double m3) {
    double kg=m3*Buoyancy::rho;
    return {kg,kg*WaterPool::specificHeat*12};
}
std::vector<ThermalMaterial> recipe(unsigned ballast) {
    std::vector<ThermalMaterial> blocks{{FloatTank::raft,600,1700,.13,12}};
    for(unsigned i=0;i<ballast;++i) {
        Box b=FloatTank::plate;
        b.lo.y+=FloatTank::raft.hi.y+i*.125;
        b.hi.y+=FloatTank::raft.hi.y+i*.125;
        blocks.push_back({b,7850,450,80,12});
    }
    return blocks;
}
MaterialAssembly build(DomainId id,double bottom,unsigned ballast) {
    return {SolidGeometry::grid,id,Rigid{{0,bottom,0}},recipe(ballast),0};
}
}

FloatTank::FloatTank():rig(tank,build(1,1.1203125,0),fresh(36)) {}
const char *FloatTank::key(int key) {
    if(key=='B' || key=='X') {
        auto count=ballast();
        if(key=='B' && count>=maxBallast) return "All plates fitted";
        if(key=='X' && count==0) return "No ballast";
        rig.replace(build(rig.stock().highWater()+1,rig.bottom(),key=='B'?count+1:count-1));
        return key=='B'?"Added iron plate":"Removed iron plate";
    }
    if(key=='A') {
        double before=rig.spillM3();
        rig.pour(fresh(4));
        return rig.spillM3()>before?"Filled to rim / overflow":"Added 4 m3";
    }
    if(key=='R') {
        if(!rig.inventory().kg) return "Tank empty";
        rig.drain(std::min(4000.,rig.inventory().kg));
        return rig.inventory().kg?"Drained 4 m3":"Drained tank";
    }
    if(key=='D') {
        if(rig.grounded()) return "At bed";
        rig.depress(.5);
        return "Pressed and released";
    }
    return "";
}
save::Bytes FloatTank::checkpoint() const {
    records::Writer w;
    w.put(0x31544c46); // FLT1
    auto bytes=rig.checkpoint();
    w.data.insert(w.data.end(),bytes.begin(),bytes.end());
    records::seal(w);
    return std::move(w.data);
}
FloatTank FloatTank::restore(records::View bytes) {
    auto r=records::openChecked(bytes);
    records::valid(r.get()==0x31544c46);
    FloatTank result(Buoyancy::restore(r.rest));
    auto &rig=result.rig;
    const auto &stock=rig.stock();
    const auto &part=stock.solid();
    auto field=part.body.field();
    auto pos=part.body.pose().origin;
    records::valid(rig.tank()==tank && stock.geometry()==SolidGeometry::grid &&
                   pos.x==0 && pos.z==0 && result.ballast()<=maxBallast &&
                   stock.highWater()==field.domain && field.revision==1 &&
                   part.body.referenceC()==0);
    auto want=recipe(result.ballast());
    // The lab only swaps intact stock and translates the resulting
    // owner. General fragment edits need a different presentation.
    records::valid(part.fragments.size()==want.size() && field.regions.size()==want.size());
    for(size_t i=0;i<want.size();++i) {
        auto &d=stock.definitions()[i];
        auto &f=part.fragments[i];
        auto &region=field.regions[i];
        records::valid(d.support==want[i].support && d.density==want[i].density &&
                       d.conductivity==want[i].conductivity && d.specificHeat==want[i].specificHeat &&
                       d.initial==want[i].initial && d.phase==PhaseChange{} &&
                       f.source==i && f.support==d.support && region.support==d.support &&
                       region.value.material==i && part.body.degrees(region.value)==d.initial);
    }
    return result;
}
} // namespace spatial::examples
