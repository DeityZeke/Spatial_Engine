#pragma once
#include "stations.hpp"

namespace clearing::shared {
// Held geological measurements are updated only on an accepted operation.
// The surrounding ReplayStation stores the input history and accepted clock.
class LandSite {
    struct State;
    std::unique_ptr<State> state;
public:
    explicit LandSite(Trial);
    ~LandSite();
    LandSite(const LandSite &);
    LandSite &operator=(const LandSite &);
    LandSite(LandSite &&) noexcept;
    LandSite &operator=(LandSite &&) noexcept;
    bool key(int);
    void advance(unsigned) {}
    std::array<double,8> sample() const;
};
std::array<std::string,2> landLines(Trial,const std::array<double,8>&);
}
