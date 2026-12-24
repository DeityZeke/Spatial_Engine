#include "village.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <string_view>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif

using namespace clearing;
namespace {
using Clock = std::chrono::steady_clock;
double ms(Clock::time_point t) {
    return std::chrono::duration<double, std::milli>(Clock::now() - t).count();
}
size_t memory() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX info{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&info),
                             sizeof(info)))
        return info.PrivateUsage;
#endif
    return 0;
}
// Synthetic prior smoke front at other houses' inlets. No requirement that
// cold chimneys reach their neighbours in the short timing window.
void seed(Village &v) {
    for (unsigned i = 0; i < v.lots.size(); ++i) {
        unsigned j = (i + 1) % v.lots.size();
        auto &w = v.house(j);
        auto flow = w.draft(v.lots[j].air);
        auto &a = v.house(i).airState;
        for (unsigned k = 0; k < 16; ++k) {
            auto p = flow.incoming.at(k % flow.incoming.size()).point;
            p = p + (v.lots[j].origin - v.lots[i].origin);
            a.plumes.clouds.push_back({{p, .0001, .37}, 0, k * 2.4, {0, 1, 0}});
        }
    }
}
void run(Style style, unsigned count, std::string_view scenario) {
    unsigned steps = count <= 20 ? 60 : count <= 100 ? 24 : count <= 250 ? 10 : 3;
    bool fixed = scenario == "twenty";
    bool tap = scenario == "tap" || scenario == "shut";
    bool vessels = scenario == "stands" || scenario == "rain" || tap;
    if (vessels)
        steps = 30;
    if (fixed)
        steps = 120;
    auto start = Clock::now();
    auto mode = scenario == "idle" || fixed || vessels ? Village::Start::idle :
                scenario == "mixed" ? Village::Start::mixed : Village::Start::cooking;
    Village initial(style, count, mode, scenario == "wide" ? 10 : 1);
    if (vessels) {
        for (unsigned i = 0; i < count; ++i) {
            auto &kit = initial.house(i).vessels;
            kit.move(0, tap ? WaterKit::tap : WaterKit::yard);
            kit.valve = scenario == "tap" ? 4 : 0;
        }
        initial.rebuild(0);
        for (unsigned i = 1; i < count; ++i)
            initial.lots[i].air = initial.lots[0].air;
        if (scenario == "rain")
            initial.apply(Action::rain);
    }
    if (fixed) {
        Village hot(style, 20, Village::Start::cooking);
        for (unsigned i = 0; i < 20; ++i) {
            initial.house(i) = hot.house(i);
            initial.lots[i].air = hot.lots[i].air;
        }
    }
    double setup = ms(start);
    for (int i = 0; i < (scenario == "steady" || fixed ? 480 : 1); ++i)
        initial.tick();
    if (scenario == "front")
        seed(initial);
    std::vector<save::Bytes> reference;
    for (auto search : {OutdoorSearch::exhaustive, OutdoorSearch::indexed, OutdoorSearch::shared}) {
        auto v = initial;
        auto edits = scenario == "one" ? 1u : scenario == "all" ? count : 0u;
        start = Clock::now();
        for (unsigned i = 0; i < edits; ++i) {
            v.house(i).apply(Action::window);
            v.rebuild(i);
        }
        double edit = ms(start);
        AtmosphereWork work;
        std::vector<double> times;
        for (unsigned step = 0; step < steps; ++step) {
            start = Clock::now();
            v.tick(&work, search);
            times.push_back(ms(start));
        }
        size_t bytes = memory();
        double received = 0;
        for (unsigned i = 0; i < count; ++i) {
            auto state = v.house(i).saveCabin(v.lots[i].origin);
            if (vessels) {
                auto &kit = v.house(i).vessels;
                if ((kit.cups[0].kg > 0) != (scenario == "rain" || scenario == "tap") ||
                    (kit.dischargeRate > 0) != (scenario == "tap") || kit.cups[1].kg)
                    throw std::runtime_error("unexpected vessel transfer");
            }
            received += v.house(i).airState.collected;
            if (search == OutdoorSearch::exhaustive)
                reference.push_back(std::move(state));
            else if (reference[i] != state)
                throw std::runtime_error("village search divergence");
        }
        if (scenario == "front" && !(received > 0))
            throw std::runtime_error("no inlet transfer");
        std::sort(times.begin(), times.end());
        auto at = [&](unsigned percentile) { return times[(percentile * steps - 1) / 100]; };
        double total = 0;
        for (double t : times)
            total += t;
        double other = total - work.setupMs - work.airflowMs - work.roomsMs - work.collectMs - work.driftMs;
        std::cout << (style == Style::grid ? "grid" : "mesh") << ',' << scenario << ',' << count << ','
                  << v.fires() << ',' << (search == OutdoorSearch::exhaustive ? "scan" :
                                          search == OutdoorSearch::indexed ? "index" : "shared") << ','
                  << steps << ',' << setup << ',' << edit << ',' << total / steps << ',' << at(50) << ','
                  << at(95) << ',' << at(99) << ',' << times.back() << ',' << other / steps << ','
                  << work.setupMs / steps << ',' << work.airflowMs / steps << ',' << work.roomsMs / steps
                  << ',' << work.collectMs / steps << ',' << work.driftMs / steps << ',' << work.samples
                  << ',' << work.clouds << ',' << work.pairs << ',' << work.candidates << ',' << received
                  << ',' << bytes << std::endl;
    }
}
}
int main(int argc, char **argv) {
    unsigned limit = argc > 1 ? unsigned(std::stoul(argv[1])) : 250;
    std::cout << "style,scenario,houses,fires,search,steps,setup_ms,edit_ms,mean_ms,p50_ms,p95_ms,p99_ms,"
                 "max_ms,host_ms,air_setup_ms,flow_ms,room_ms,collect_ms,drift_ms,samples,clouds,pairs,"
                 "candidates,collected,process_private_B\n";
    for (auto style : {Style::grid, Style::mesh})
        for (unsigned n : {1, 5, 10, 15, 20, 50, 100, 250, 1000})
            if (n <= limit) {
                if (argc > 2 && std::string_view(argv[2]) == "vessels") {
                    if (n == 20 || n == 1000)
                        for (auto scene : {"stands", "rain", "shut", "tap"})
                            run(style, n, scene);
                    continue;
                }
                for (auto scene : {"idle", "mixed", "cooking", "wide", "front", "one", "all"})
                    run(style, n, scene);
                if (n == 20)
                    run(style, n, "steady");
                if (n == 20 || n == 1000)
                    run(style, n, "twenty");
            }
}
