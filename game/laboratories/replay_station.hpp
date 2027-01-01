#pragma once
#include "stations.hpp"

namespace clearing::shared {
// Maximum 60 Hz ticks in a bounded recipe. Native checkpoints have no recipe cap.
unsigned replayTickLimit(Trial);

// A bounded input history is the persistent recipe for these isolated trials.
// Samples are derived from the running mechanisms, never from a response table.
class ReplayStation {
    struct State;
    mutable std::unique_ptr<State> data;
    void materialize() const;
public:
    explicit ReplayStation(Trial);
    ReplayStation(const ReplayStation &);
    ReplayStation &operator=(const ReplayStation &);
    ReplayStation(ReplayStation &&) noexcept;
    ReplayStation &operator=(ReplayStation &&) noexcept;
    ~ReplayStation();
    bool key(int);
    void advance();
    // The station's single writer commits readings and recipe together.
    // Zero requests a tick, otherwise the key must name a recipe control.
    bool transition(int key,Measurement &) noexcept;
    bool complete() const;
    unsigned steps() const;
    std::array<double,8> sample() const;
    spatial::save::Bytes checkpoint() const;
    static ReplayStation restore(Trial,spatial::records::View);
};
std::array<std::string,2> replayLines(Trial,const std::array<double,8>&);
}
