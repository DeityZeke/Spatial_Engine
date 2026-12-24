#include "lighting.hpp"
#include <chrono>
#include <iostream>

using namespace spatial;
using Clock=std::chrono::steady_clock;
static double ms(Clock::time_point t) {
    return std::chrono::duration<double,std::milli>(Clock::now()-t).count();
}
static void run(unsigned count,bool clustered,unsigned stride) {
    auto t=Clock::now();
    std::vector<PointLight> sources;
    sources.reserve(count);
    unsigned side=std::max(1u,unsigned(std::ceil(std::sqrt(count))));
    float pitch=clustered?2.f/side:3.f;
    for(unsigned i=0;i<count;++i) {
        float strength=i%stride?0.f:clustered?1.f/count:1.f;
        sources.push_back({(float(i%side)-side/2)*pitch,1.6f,(float(i/side)-side/2)*pitch,7,
                           strength,.56f*strength,.22f*strength,i});
    }
    double generation=ms(t);
    t=Clock::now();
    LightField field(std::move(sources));
    double build=ms(t);
    size_t bytes=field.sources().size_bytes()+field.indices().size_bytes()+field.starts().size_bytes();
    auto blocker=[](Vec p,Vec q) {
        // Wall at z=.5 with a one-metre doorway centred on x=0.
        if((p.z-.5)*(q.z-.5)>=0) return false;
        double x=p.x+(q.x-p.x)*((.5-p.z)/(q.z-p.z));
        return std::abs(x)>.5;
    };
    constexpr int probes=64;
    std::array<DirectSample,probes> ref{},test{};
    auto measure=[&](auto &samples,bool exhaustive) {
        auto start=Clock::now();
        for(int i=0;i<probes;++i) {
            double extent=clustered?4.:std::min(12.,double(side));
            Vec p{(i%8-3.5)*extent/4.,0,(i/8-3.5)*extent/4.};
            samples[i]=field.sample(p,{0,1,0},blocker,exhaustive);
        }
        return ms(start);
    };
    std::array<double,5> full{},local{};
    double error=0;
    for(int k=0;k<5;++k) {
        if(k%2) local[k]=measure(test,false);
        full[k]=measure(ref,true);
        if(!(k%2)) local[k]=measure(test,false);
        for(int i=0;i<probes;++i) {
            for(int c=0;c<3;++c) error=std::max(error,std::abs(test[i].rgb[c]-ref[i].rgb[c]));
            if(test[i].shadows!=ref[i].shadows || test[i].contributing!=ref[i].contributing || error!=0)
                throw std::runtime_error("Light mismatch");
        }
    }
    std::sort(full.begin(),full.end());
    std::sort(local.begin(),local.end());
    size_t visits=0,shadows=0,hits=0;
    double red=0;
    for(auto &s:test) {
        visits+=s.candidates;
        shadows+=s.shadows;
        hits+=s.contributing;
        red+=s.rgb.x;
    }
    std::cout<<(clustered?"cluster":"field")<<','<<count<<','<<field.active()<<','<<bytes<<','
             <<generation<<','<<build<<','<<probes<<','<<visits<<','<<shadows<<','<<hits<<','
             <<red<<','<<error<<','<<full[2]<<','<<local[2]<<std::endl;
}
int main() {
    std::cout<<"layout,total,active,payload_B,generate_ms,index_ms,probes,candidates,shadow_tests,contributions,"
               "red_sum,max_channel_error,full_p50_ms,tiles_p50_ms\n";
    for(unsigned n:{0,1,5,50,500,5000,50000,100000,1000000}) {
        run(n,false,1);
        if(n>=50) run(n,false,10);
        if(n>=50 && n<=50000) run(n,true,1);
    }
}
