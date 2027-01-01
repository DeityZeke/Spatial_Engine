#pragma once
#include "rigid_body.hpp"

namespace spatial::mechanics::contacts {
// Temporary indices live only as long as the staged body span. The fixed
// world supplies reaction impulses but cannot connect unrelated groups.
constexpr size_t wall=std::numeric_limits<size_t>::max();
struct Row {
    size_t a,b;
    Vec normal;
    double incoming,minimum;
    double impulse{},inverseA{},inverseB{},released{};
    DomainId group{};
    Vec tangent{}; // accumulated world impulse on a
};
struct Island {
    size_t start,end;
    unsigned count;
};
struct Solution {
    unsigned iterations{},hits{};
    double loss{};
    unsigned sliding{};
    double maxSlip{};
};
using Bodies=std::span<Body3>;
using Rows=std::span<Row>;
std::vector<Island> partition(Bodies,std::vector<Row> &);
Solution resolve(Bodies,Rows,double restitution);
// Non-bouncing contact. Loss here is endpoint tangential work only.
Solution resolveGrip(Bodies,Rows,std::span<const Body3> initial,ContactLaw);
// Use the same reference solve with individually qualified fixed faces.
// Each BallPlane uses world axes centred on that sphere's starting pose.
// Keeping the offset relative avoids subtracting distant world projections.
// The final impulse rows are scratch used to derive local rest evidence.
SupportStep settleLocal(Bodies,double,Vec,std::span<const std::vector<BallPlane>>,std::vector<Row> &,ContactLaw);
} // namespace spatial::mechanics::contacts
