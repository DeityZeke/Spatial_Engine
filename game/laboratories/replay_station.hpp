#pragma once
#include "stations.hpp"

namespace clearing::shared {
// Maximum 60 Hz ticks in a bounded recipe. Native checkpoints have no recipe cap.
unsigned replayTickLimit(Trial);

// A bounded input history is the persistent recipe for these isolated trials.
// Samples are derived from the running mechanisms, never from a response table.
class ReplayStation {
    struct State;
    std::unique_ptr<State> data;
public:
    explicit ReplayStation(Trial);
    ReplayStation(const ReplayStation &);
    ReplayStation &operator=(const ReplayStation &);
    ReplayStation(ReplayStation &&) noexcept;
    ReplayStation &operator=(ReplayStation &&) noexcept;
    ~ReplayStation();
    bool key(int);
    void advance();
    bool complete() const;
    unsigned steps() const;
    std::array<double,8> sample() const;
    spatial::save::Bytes checkpoint() const;
    static ReplayStation restore(Trial,spatial::records::View);
};
std::array<std::string,2> replayLines(Trial,const std::array<double,8>&);
}
