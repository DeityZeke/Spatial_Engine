#include "session_net.hpp"
#include <charconv>
#include <csignal>
#include <iostream>

namespace {
volatile std::sig_atomic_t stopped=0;
void stop(int) { stopped=1; }
unsigned number(std::string_view s) {
    unsigned value{};
    auto [end,ec]=std::from_chars(s.data(),s.data()+s.size(),value);
    if(ec!=std::errc() || end!=s.data()+s.size())throw std::invalid_argument("expected unsigned number");
    return value;
}
}

int clearing::shared::runServer(int argc,char **argv) try {
    Options config;
    config.file="shared-riverlands.srv";
    unsigned seconds=0,port=defaultPort,ticks=0;
    bool admin=false;
    for(int i=1;i<argc;++i) {
        std::string_view arg=argv[i];
        auto value=[&](){
            if(++i==argc)throw std::invalid_argument("missing option value");
            return argv[i];
        };
        if(arg=="--resume")config.resume=true;
        else if(arg=="--no-labs")config.laboratories=false;
        else if(arg=="--allow-admin")admin=true;
        else if(arg=="--port")port=number(value());
        else if(arg=="--save")config.file=value();
        else if(arg=="--seconds")seconds=number(value());
        else if(arg=="--ticks")ticks=number(value());
        else if(arg=="--publish-hz")config.publicationHz=number(value());
        else if(arg=="--help") {
            std::cout<<"spatial_server [--port 37641] [--save FILE] [--resume] [--allow-admin] "
                       "[--seconds N] [--publish-hz 20] [--no-labs]\n"
                       "--ticks N runs an offline manual clock instead of listening.\n"
                       "Trusted loopback only. --allow-admin grants the first connection save, time and lab controls.\n"
                       "--no-labs denies station visits and controls. Existing active trials still advance.\n";
            return 0;
        } else throw std::invalid_argument("unknown server option");
    }
    if(port>65535)throw std::invalid_argument("invalid port");
    if(ticks) {
        Authority world(config);
        for(unsigned n=0;n<ticks;++n)world.tick();
        auto m=world.metrics();
        std::cout<<"manual steps "<<ticks<<" physical "<<m.physical<<" us/step "<<m.stepUs/ticks<<std::endl;
        return 0;
    }
    std::signal(SIGINT,stop);
    std::signal(SIGTERM,stop);
    Host world(config);
    Listener service(world,std::uint16_t(port),admin);
    using Clock=std::chrono::steady_clock;
    auto start=Clock::now(),report=start;
    std::cout<<"Riverlands seed "<<config.seed<<" listening 127.0.0.1:"<<service.port()
             <<"  Trusted local processes only. Ctrl+C to stop."<<std::endl;
    while(!stopped) {
        service.service();
        if(auto failure=world.error();!failure.empty())throw std::runtime_error(failure);
        auto now=Clock::now();
        if(now>=report) {
            auto m=world.metrics();
            auto wire=service.stats();
            std::cout<<"tick "<<m.ticks<<" physical "<<m.physical<<" peers "<<m.population
                     <<" commands "<<m.accepted<<"/"<<m.commands<<" debt "<<m.debt<<" peak "<<m.peakDebt
                     <<" reload_ms "<<m.reloadNs/1.e6<<" page_encodes "<<service.encodes()<<" reused "<<service.baselines()<<" rx "<<wire.bytesIn
                     <<" water_copies "<<m.waterCopies<<" water_deferred "<<m.waterDeferred
                     <<" tx "<<wire.bytesOut<<" pending "<<wire.queuedBytes<<" invalid "<<service.rejected()<<std::endl;
            report=now+std::chrono::seconds(1);
        }
        if(seconds && now-start>=std::chrono::seconds(seconds))break;
    }
    return 0;
} catch(const std::exception &e) {
    std::cerr<<"Server stopped. "<<e.what()<<'\n';
    return 1;
}
