#pragma once
#include "pendulum.hpp"

namespace clearing::content {
// Illustrative game material variants, SI. Densities follow the existing
// block and shaft trials. The mechanics kernel owns motion and dissipation.
enum class Stock {wood,iron};
constexpr double density(Stock stock) {
    switch(stock) {
    case Stock::wood:return 600;
    case Stock::iron:return 7870;
    }
    throw std::invalid_argument("unknown suspension stock");
}
struct SuspensionKit {
    Stock arm,bob;
    double length,armArea,bobVolume,drag,release;
};
inline constexpr SuspensionKit shortWood{Stock::wood,Stock::wood,.7,.0004,.001,.04,.6};
inline constexpr SuspensionKit longIron{Stock::wood,Stock::iron,1.4,.0005,.00025,.06,.6};

inline spatial::mechanics::Suspension assemble(const SuspensionKit &k) {
    if(!(k.armArea>0 && k.armArea<=.01 && k.bobVolume>0 && k.bobVolume<=.05 &&
         k.length>=.1 && k.length<=10 && k.drag>=0 && std::abs(k.release)<=std::numbers::pi))
        throw std::invalid_argument("invalid suspension dimensions");
    auto rodKg=density(k.arm)*k.armArea*k.length;
    auto bobKg=density(k.bob)*k.bobVolume;
    return {k.length,bobKg,rodKg,9.81,k.drag};
}
inline spatial::mechanics::Pendulum hang(const SuspensionKit &k) {
    return spatial::mechanics::Pendulum(assemble(k),k.release);
}
}
