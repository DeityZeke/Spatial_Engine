#pragma once
#include <algorithm>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

namespace spatial::projection {
struct Edge {int a,b,d;double area;};

inline double residualLimitSquared(size_t n) {return n>8192?1e-26:1e-22;}

// Solve the correction from the supplied residual. For a prescribed
// exterior potential, the last entry is the reservoir and stays at zero.
template<bool exterior,class Work>
void solve(std::span<const Edge> edges,std::vector<double> &potential,
           std::vector<double> &r,Work &work) {
    size_t n=r.size()-size_t(exterior);
    if constexpr(exterior) r.back()=0;
    std::vector<double> direction=r,product(r.size());
    auto dotProduct=[](const auto &a,const auto &b) {
        return std::inner_product(a.begin(),a.end(),b.begin(),0.);
    };
    double norm=dotProduct(r,r);
    // Use a strict residual so that a stationary, sealed tracer cannot
    // acquire appreciable spurious transport from the projection.
    // The exterior node is excluded from the solve. In large connected
    // volumes its balance accumulates errors from many cells, which the
    // thermal basis can amplify when scaling a unit response back up.
    const double toleranceSquared=exterior?residualLimitSquared(n):1e-22;
    for(int step=0;norm>toleranceSquared;++step) {
        if(step>=1024) throw std::runtime_error("Flow projection did not converge");
        std::fill(product.begin(),product.end(),0.);
        for(auto e:edges) {
            double q=e.area*(direction[e.a]-direction[e.b]);
            product[e.a]+=q;
            product[e.b]-=q;
        }
        if constexpr(exterior) product.back()=0;
        double denom=dotProduct(direction,product);
        if(!(denom>0)) throw std::runtime_error("Invalid flow projection");
        double scale=norm/denom;
        for(size_t i=0;i<n;++i) {
            potential[i]+=scale*direction[i];
            r[i]-=scale*product[i];
        }
        double next=dotProduct(r,r);
        for(size_t i=0;i<n;++i) direction[i]=r[i]+next/norm*direction[i];
        norm=next;
        work.rows+=n;
        ++work.iterations;
    }
}
} // namespace spatial::projection
