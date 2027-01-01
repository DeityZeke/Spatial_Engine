#pragma once
#include "stations.hpp"

namespace clearing::shared {
class GeometrySite {
    struct State;
    std::unique_ptr<State> state;
public:
    explicit GeometrySite(Trial);
    ~GeometrySite();
    GeometrySite(const GeometrySite &);
    GeometrySite &operator=(const GeometrySite &);
    GeometrySite(GeometrySite &&) noexcept;
    GeometrySite &operator=(GeometrySite &&) noexcept;
    bool key(int);
    void advance(unsigned);
    std::array<double,8> sample() const;
};
std::array<std::string,2> geometryLines(Trial,const std::array<double,8>&);
}
