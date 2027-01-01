#include "causal_schedule.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <stdexcept>
#include <utility>

namespace spatial {
namespace {
constexpr std::uint64_t second=1'000'000'000;
// An old handle must fail even if a host constructs a new owner at the
// same address instead of resetting its scheduler. Never wrap into reuse.
std::uint64_t freshGeneration() {
    static std::atomic<std::uint64_t> next{1};
    auto id=next.load(std::memory_order_relaxed);
    while(id!=CausalSchedule::never) {
        if(next.compare_exchange_weak(id,id+1,std::memory_order_relaxed))return id;
    }
    throw std::overflow_error("generation exhausted");
}
}
CausalSchedule::CausalSchedule(unsigned catchup,unsigned maxJobs)
    :limit(catchup),maxCallbacks(maxJobs),generation(freshGeneration()) {
    if(!limit || !maxCallbacks)throw std::invalid_argument("zero scheduling budget");
}

// Compute ceil(k * second * denominator / numerator). Splitting k into
// quotient and remainder keeps the intermediate products in uint64_t,
// including years of 60 Hz. The sentinel lies outside the usable epoch.
CausalSchedule::Time CausalSchedule::Entry::deadline(Time k) const {
    Time period=second*denominator;
    Time whole=period/numerator,rem=period%numerator;
    if(k>(never-phase)/whole)return never;
    Time base=phase+k*whole;
    Time extra=(k/numerator)*rem+((k%numerator)*rem+numerator-1)/numerator;
    return extra>=never-base?never:base+extra;
}
CausalSchedule::Time CausalSchedule::Entry::elapsed(Time t) const {
    if(t<=phase)return 0;
    t-=phase;
    return ((t/second)*numerator+((t%second)*numerator)/second)/denominator;
}

CausalSchedule::Job CausalSchedule::add(Entry e) {
    if(pump || driving || faulted)throw std::logic_error("register appointments before advancement");
    if(!e.invoke)throw std::invalid_argument("missing appointment callback");
    auto slot=entries.size();
    // Ensure no growth during wake, cancellation or dispatch.
    if(heap.capacity()==slot)heap.reserve(std::max<Index>(4,slot*2));
    entries.push_back(std::move(e));
    return {slot,generation};
}
CausalSchedule::Job CausalSchedule::periodic(unsigned numerator,unsigned denominator,
                                           Callback fn,bool replaceable,Time phase) {
    if(!numerator || !denominator || numerator>second || denominator>second)
        throw std::invalid_argument("frequency outside rational time bounds");
    Entry e{std::move(fn),numerator,denominator,replaceable,phase,1};
    auto first=e.deadline(1);
    if(first==never)throw std::overflow_error("first deadline beyond epoch");
    Job job=add(std::move(e));
    if(!replaceable) {
        try {periodicOwners.push_back(job.slot);}
        catch(...) {entries.pop_back();throw;}
    }
    arm(job.slot,first);
    return job;
}
CausalSchedule::Job CausalSchedule::event(Callback fn) {
    return add({std::move(fn)});
}

bool CausalSchedule::earlier(Index a,Index b) const {
    auto &x=entries[a],&y=entries[b];
    if(x.due!=y.due)return x.due<y.due;
    if(x.replaceable!=y.replaceable)return !x.replaceable;
    return a<b;
}
void CausalSchedule::move(Index pos,Index slot) {
    heap[pos]=slot;
    entries[slot].position=pos;
}
void CausalSchedule::repair(Index pos,Index slot) {
    while(pos && earlier(slot,heap[(pos-1)/2])) {
        move(pos,heap[(pos-1)/2]);
        pos=(pos-1)/2;
    }
    while(pos<heap.size()/2) {
        Index child=2*pos+1;
        if(child+1<heap.size() && earlier(heap[child+1],heap[child]))++child;
        if(!earlier(heap[child],slot))break;
        move(pos,heap[child]);
        pos=child;
    }
    move(pos,slot);
}
void CausalSchedule::arm(Index slot,Time due) {
    auto &e=entries[slot];
    e.due=due;
    if(e.position==absent) {
        e.position=heap.size();
        heap.push_back(slot);
        totals.peakDepth=std::max<Time>(totals.peakDepth,heap.size());
    }
    repair(e.position,slot);
}
void CausalSchedule::disarm(Index slot) {
    auto &e=entries[slot];
    Index pos=e.position,last=heap.back();
    heap.pop_back();
    if(pos<heap.size())repair(pos,last);
    e.position=absent;
    e.due=never;
}
bool CausalSchedule::current(Job job) {
    if(job.generation!=generation){++totals.obsolete;return false;}
    if(job.slot>=entries.size() || entries[job.slot].numerator)
        throw std::invalid_argument("expected event handle");
    if(faulted)throw std::logic_error("faulted schedule");
    return true;
}
bool CausalSchedule::wake(Job job,Time due) {
    if(!current(job))return false;
    if(due==never)throw std::invalid_argument("invalid event time");
    auto &e=entries[job.slot];
    // A wake cannot order before the currently executing callback. A
    // re-dirtied handler retains one future invocation. An immediate cycle
    // cannot repeatedly preempt another due owner within the same pump.
    due=std::max(due,driving?dispatchTime:now);
    if(driving && e.lastPump==pump && due<=now) {
        if(now==never-1)throw std::overflow_error("event beyond epoch");
        due=now+1;
    }
    ++totals.wakes;
    if(e.position!=absent)++totals.coalesced;
    if(due<e.due)arm(job.slot,due);
    return true;
}
bool CausalSchedule::cancel(Job job) {
    if(!current(job) || entries[job.slot].position==absent)return false;
    disarm(job.slot);
    ++totals.cancelled;
    return true;
}

CausalSchedule::Time CausalSchedule::nextDeadline() const {
    return faulted || heap.empty()?never:entries[heap.front()].due;
}
unsigned CausalSchedule::run(Time t,Time optionalBudget) {
    if(driving || faulted)throw std::logic_error("recursive or faulted advancement");
    if(t<now || t==never)throw std::invalid_argument("invalid host time");
    if(pump==never)throw std::overflow_error("schedule exhausted");
    using Clock=std::chrono::steady_clock;
    auto start=optionalBudget==never?Clock::time_point{}:Clock::now();
    now=t;
    ++pump;
    driving=true;
    unsigned work=0,executed=0;
    try {
        while(nextDeadline()<=now && work<maxCallbacks) {
            Index slot=heap.front();
            auto &e=entries[slot];
            if(e.lastPump!=pump)e.steps=0;
            if(e.steps>=limit)break;
            if(e.replaceable) {
                // Requeue at the latest eligible deadline, so no result is
                // published before the corresponding mandatory advance.
                auto latest=e.elapsed(now);
                if(latest>e.ordinal) {
                    totals.coalesced+=latest-e.ordinal;
                    e.ordinal=latest;
                    arm(slot,e.deadline(latest));
                    continue;
                }
            }
            auto due=e.due;
            if(e.numerator)arm(slot,e.deadline(++e.ordinal));
            else disarm(slot);
            ++work;
            ++e.steps;
            e.lastPump=pump;
            if(e.replaceable && optionalBudget!=never &&
               Time(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count())>=optionalBudget) {
                ++totals.budgetSkips;
                continue;
            }
            dispatchTime=due;
            e.invoke(due);
            ++executed;
            ++totals.executed;
            if(!e.replaceable)++totals.mandatory;
            if(now>due)++totals.late;
            totals.maxLatenessNs=std::max(totals.maxLatenessNs,now-due);
        }
    } catch(...) {
        faulted=true;
        driving=false;
        throw;
    }
    driving=false;
    totals.debt=0;
    if(nextDeadline()<=now)for(auto slot:periodicOwners) {
        auto &e=entries[slot];
        if(e.due>now)continue;
        auto due=e.elapsed(now)-e.ordinal+1;
        totals.debt+=std::min(due,never-totals.debt);
    }
    return executed;
}
std::size_t CausalSchedule::storageBytes() const {
    return entries.capacity()*sizeof(Entry)+(heap.capacity()+periodicOwners.capacity())*sizeof(Index);
}
void CausalSchedule::reset() {
    if(driving)throw std::logic_error("cannot retire running generation");
    generation=freshGeneration();
    entries.clear();
    periodicOwners.clear();
    heap.clear();
    totals={};
    now=pump=dispatchTime=0;
    faulted=false;
}
} // namespace spatial
