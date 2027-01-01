#pragma once
#include "stations.hpp"

namespace clearing::shared {
class LivingSite {
    struct State;
    std::unique_ptr<State> state;
public:
    explicit LivingSite(Trial);
    ~LivingSite();
    LivingSite(const LivingSite &);
    LivingSite &operator=(const LivingSite &);
    LivingSite(LivingSite &&) noexcept;
    LivingSite &operator=(LivingSite &&) noexcept;
    bool key(int);
    void advance(unsigned);
    std::array<double,8> sample() const;
};
std::array<std::string,2> livingLines(Trial,const std::array<double,8>&);
}
