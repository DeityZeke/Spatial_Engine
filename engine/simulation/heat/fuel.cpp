#include "fuel.hpp"
#include "water.hpp"

namespace spatial {
namespace {
void require(bool ok) {
    if(!ok) throw std::invalid_argument("invalid fuel charge");
}
}
FuelCharge::FuelCharge(FuelProperties p):fuel(p) {
    require(p.joules>0 && p.oxygenKg>0 && p.sootKg>=0 && p.sootKg<=1 &&
            p.addedWaterKg>=0 && p.waterC>=0 && p.waterC<=WaterPool::boilingC &&
            p.radiantShare>=0 && p.materialShare>=0 && p.radiantShare+p.materialShare<1 &&
            p.cutoff>=0 && p.cutoff<p.full && p.full<=1 &&
            std::isfinite(p.joules+p.oxygenKg+p.addedWaterKg));
    drying=p.addedWaterKg*(WaterPool::specificHeat*(WaterPool::boilingC-p.waterC)+WaterPool::latent);
    air=(p.joules-drying)*(1-p.radiantShare-p.materialShare);
    require(air>0 && std::isfinite(1/air));
}
Burner FuelCharge::burner(Vec position,double kg,double rate) const {
    require(kg>=0 && rate>0 && std::isfinite(kg+rate) &&
            std::isfinite(position.x) && std::isfinite(position.y) && std::isfinite(position.z));
    Combustion c{fuel.cutoff,fuel.full,rate*air,rate*(1000*fuel.sootKg),rate*fuel.oxygenKg/oxygenKgPerM3};
    double stock=kg*air;
    require(c.watts>0 && c.oxygenRate>0 && (stock>0 || kg==0) &&
            std::isfinite(stock+c.watts+c.smokeRate+c.oxygenRate));
    return {position,c,stock,true};
}
FuelUse FuelCharge::use(double delivered) const {
    require(delivered>=0 && std::isfinite(delivered));
    double kg=delivered/air,net=kg*(fuel.joules-drying);
    FuelUse used{kg,kg*fuel.addedWaterKg,kg*fuel.oxygenKg,kg*fuel.sootKg,
                 kg*fuel.joules,kg*drying,delivered,net*fuel.radiantShare,net*fuel.materialShare};
    require(std::isfinite(kg+used.waterKg+used.oxygenKg+used.releasedJ));
    return used;
}
double FuelCharge::transmission(double concentration,double metres,double extinction) {
    return AirSample{0,0,concentration}.transmission(extinction,metres);
}
} // namespace spatial
