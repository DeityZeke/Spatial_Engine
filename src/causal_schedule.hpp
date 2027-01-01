#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <vector>

namespace spatial {

// Single-owner appointments, with time in nanoseconds relative to a host epoch.
// A callback receives its logical deadline. Physical deltas, model clocks,
// durable transactions and their save/restore semantics stay with the model.
// Producers signal the host, which detaches their batch and calls wake().
class CausalSchedule {
public:
    using Time=std::uint64_t;
    using Callback=std::function<void(Time)>;
    static constexpr Time never=std::numeric_limits<Time>::max();
    struct Job {
        std::size_t slot{};
        Time generation{};
        bool operator==(const Job &) const=default;
    };
    struct Stats {
        Time executed{},mandatory{},coalesced{},wakes{},cancelled{},obsolete{},budgetSkips{};
        Time late{},maxLatenessNs{},debt{},peakDepth{};
    };

    // Each run bounds all callbacks and each mandatory periodic stream.
    // The oldest unmet obligation remains eligible, even under overload.
    explicit CausalSchedule(unsigned catchup=4,unsigned maxJobs=64);
    CausalSchedule(const CausalSchedule &)=delete;
    CausalSchedule &operator=(const CausalSchedule &)=delete;

    // Register before the first run or after reset. First opportunity at
    // phaseNs + ceil(1e9 * denominator / numerator).
    // A replaceable stream can omit stale snapshots, never physical work.
    // Equal deadlines use registration order, with replaceable callbacks last.
    Job periodic(unsigned numerator,unsigned denominator,Callback,
                 bool replaceable=false,Time phaseNs=0);
    // One dirty appointment per registered event, initially dormant. Multiple
    // notifications merge at the earliest time. Store distinct payloads in
    // the owner's ledger. Callbacks may wake or cancel other events.
    Job event(Callback);
    bool wake(Job,Time dueNs);
    bool cancel(Job);
    // Manual advancement also uses run(). Pass a monotonic time, real or
    // scripted. An optional elapsed budget suppresses replaceable calls only.
    unsigned run(Time nowNs,Time optionalBudgetNs=never);
    Time nextDeadline() const;
    const Stats &stats() const {return totals;}
    std::size_t depth() const {return heap.size();}
    std::size_t storageBytes() const; // excludes type-erased callback captures
    // Replace the generation at a coherent owner boundary. Retires callbacks
    // and starts a fresh epoch. An exception faults dispatch until reset.
    void reset();
private:
    using Index=std::size_t;
    static constexpr Index absent=std::numeric_limits<Index>::max();
    struct Entry {
        Callback invoke;
        unsigned numerator{},denominator{};
        bool replaceable{};
        Time phase{},ordinal{},due{never},lastPump{};
        unsigned steps{};
        Index position{absent};
        Time deadline(Time occurrence) const;
        Time elapsed(Time now) const;
    };
    std::vector<Entry> entries;
    // Indexed min-heap of armed slots only. A new wake or cancellation
    // updates a slot in place, with no stale heap entries to collect.
    std::vector<Index> heap;
    std::vector<Index> periodicOwners;
    Stats totals;
    unsigned limit,maxCallbacks;
    Time generation{},now{},pump{},dispatchTime{};
    bool driving{},faulted{};
    Job add(Entry);
    bool earlier(Index,Index) const;
    void move(Index position,Index slot);
    void repair(Index position,Index slot);
    void disarm(Index);
    void arm(Index,Time);
    bool current(Job);
};
} // namespace spatial
