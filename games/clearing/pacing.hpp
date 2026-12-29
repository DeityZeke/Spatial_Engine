#pragma once
#include <charconv>
#include <chrono>
#include <stdexcept>
#include <string_view>

namespace clearing {
// This wall-clock budget only determines when rendering may resume.
// Simulation credit remains a function of actual elapsed time.
struct FrameBudget {
    unsigned fps=60;
    bool legacy=false;
    static FrameBudget parse(std::string_view request) {
        if(request.empty())return {};
        if(request=="legacy")return {0,true};
        unsigned value{};
        auto end=request.data()+request.size();
        auto [p,ec]=std::from_chars(request.data(),end,value);
        if(ec!=std::errc{} || p!=end || value>1000)
            throw std::invalid_argument("SPATIAL_FPS expects 0 (off), 1 to 1000, or legacy");
        return {value};
    }
    using Time=std::chrono::steady_clock::time_point;
    Time deadline(Time frame,Time simulation) const {
        if(legacy)return simulation+std::chrono::milliseconds(16);
        if(!fps)return frame;
        return frame+std::chrono::ceil<Time::duration>(std::chrono::duration<double>(1./fps));
    }
};
} // namespace clearing
