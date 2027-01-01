#pragma once
#include <algorithm>
#include <array>
#include <future>
#include <thread>

namespace clearing {
// Blocking preparation of large, disjoint batches. The caller participates
// and publishes only after all lanes have joined. Never run per frame.
template<class F> void coldJobs(bool parallel,const F &run) {
    const unsigned lanes=parallel?std::clamp(std::thread::hardware_concurrency()/2,1u,4u):1u;
    std::array<std::future<void>,3> workers;
    for(unsigned i=1;i<lanes;++i)
        workers[i-1]=std::async(std::launch::async|std::launch::deferred,[&,i]{run(i,lanes);});
    run(0,lanes);
    for(unsigned i=1;i<lanes;++i)workers[i-1].get();
}
}
