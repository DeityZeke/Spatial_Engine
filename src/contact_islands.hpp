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
};
struct Island {
    size_t start,end;
    unsigned count;
};
struct Solution {
    unsigned iterations{},hits{};
    double loss{};
};
using Bodies=std::span<Body3>;
using Rows=std::span<Row>;
std::vector<Island> partition(Bodies,std::vector<Row> &);
Solution resolve(Bodies,Rows,double restitution);
} // namespace spatial::mechanics::contacts
