// One real-time owner and its only embedded reader. No rendering or sockets.
// Replay without a session after stopping the measured process workload.
#include "shared_world.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#else
#include <ctime>
#endif

namespace {
using namespace clearing;
using namespace clearing::shared;
using clearing::shared::Action;
using Clock=std::chrono::steady_clock;
using namespace std::chrono_literals;

void check(bool ok,const char *why) {
    if(!ok)throw std::runtime_error(why);
}

void process() {
#ifdef _WIN32
    auto self=GetCurrentProcess();
    FILETIME created,exited,kernel,user;
    ULONG64 cycles{};
    PROCESS_MEMORY_COUNTERS_EX memory{};
    check(GetProcessTimes(self,&created,&exited,&kernel,&user) && QueryProcessCycleTime(self,&cycles) &&
          K32GetProcessMemoryInfo(self,reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&memory),sizeof memory),
          "process counters unavailable");
    auto time=[](FILETIME t){return (Id(t.dwHighDateTime)<<32)|t.dwLowDateTime;};
    std::cout<<(time(kernel)+time(user))/1.e4<<','<<cycles<<','<<memory.WorkingSetSize<<','<<memory.PrivateUsage;
#else
    std::cout<<std::clock()*1000./CLOCKS_PER_SEC<<",,,";
#endif
}

struct Reader {
    Client client;
    Terrain &land;
    Walker pose{};
    Id sequence{};

    bool apply() {
        if(client.channel()->closed)throw std::runtime_error(client.channel()->error());
        return client.apply(land,pose);
    }
    void wait() {
        auto until=Clock::now()+30s;
        while(!apply()) {
            check(Clock::now()<until,"application timeout");
            std::this_thread::sleep_for(1ms);
        }
    }
    void send(Action a) {
        check(client.act(a,land,pose),"input refused");
        ++sequence;
    }
    void verify(Action a) const {
        auto &r=client.result;
        check(r && r->sequence==sequence && r->action==a && r->result==Verdict::accepted,
              "missing, rejected or misordered outcome");
    }
    void issue(Action a) {
        send(a);
        auto until=Clock::now()+30s;
        do {
            wait();
            check(Clock::now()<until,"outcome timeout");
        } while(!client.result || client.result->sequence<sequence);
        verify(a);
    }
};

// Real time is deliberately absent from these comparisons. A resting water
// observation may have an old local clock. Check its physical contents.
struct Sample {
    Id step;
    TerrainWater water;
    Harvest::Log log;
    explicit Sample(const Reader &r):step(r.client.frame->physical),
        water(*r.land.liquid()),log(r.land.timber.logs().begin()->second) {}

    void verify(const Terrain &control) const {
        auto &w=*control.liquid();
        check(w.site()==water.site() && w.command()==water.command() &&
              w.balance().collected==water.balance().collected &&
              w.balance().flight==water.balance().flight,"water ledger mismatch");
        for(unsigned i=0;i<w.size();++i)
            check(w.level(i)==water.level(i) && w.momentum(i)==water.momentum(i),"river cell mismatch");
        auto &body=control.timber.logs().begin()->second;
        check(log.index==body.index && log.settled==body.settled && log.pose.origin==body.pose.origin &&
              log.pose.x==body.pose.x && log.pose.y==body.pose.y && log.pose.z==body.pose.z,
              "log mismatch");
    }
};

void replay(const Options &options,Id initial,Id final,const Sample &before,const Sample &after) {
    Terrain control;
    populate(control,options.seed);
    for(Id i=0;i<initial;++i)control.advance(true);
    Walker aim{};
    control.visit(aim,7);
    control.pump(12000.);
    control.excavate(aim);
    const auto oak=control.stand()->focus[forest::oak];
    check(control.liquid() && control.removed().size()==1 && control.timber.shed(control,oak),
          "could not prepare direct control");
    for(int i=0;i<4;++i)check(control.chop(oak,0),"direct cut failed");
    check(control.timber.logs().size()==1,"missing control log");
    for(Id step=initial+1;step<=final;++step) {
        control.advance(true);
        if(step==before.step)before.verify(control);
        if(step==after.step)after.verify(control);
    }
    control.paused=true;
    auto bytes=save::read(options.file,save::Budget::largeField);
    auto saved=records::openChecked(bytes,save::Budget::largeField);
    check(saved.get()==0x31565253 && saved.get()==saveVersion && saved.get()==recipe &&
          saved.get()==options.seed && saved.wide()==final,"owner save header mismatch");
    auto expected=control.checkpoint(Walker{{-205.5,62,-17},0,-1.2});
    check(std::ranges::equal(saved.rest,expected),"authority differs from direct replay");
    std::cerr<<"Replay matched at "<<before.step<<" and "<<after.step
             <<". Owner step "<<final<<" matched "<<expected.size()
             <<" Terrain bytes, checksum "<<records::checksum(expected)<<".\n";
}

// Independent variable is elapsed time on a separately sampled monotonic
// clock. Hold applies only to the consumer. The owner always runs normally.
void run(Options options,bool quick) {
    Terrain land;
    populate(land,options.seed);
    Id initial{},final{};
    std::optional<Sample> before,after;
    {
        Host host(options);
        Reader reader{Client(host.open(true)),land};
        auto &client=reader.client;
        reader.wait();
        reader.issue(Action::pause);
        initial=client.frame->physical;
        for(auto a:{Action::water,Action::pour,Action::cut,Action::oak,Action::shake,
                    Action::chop,Action::chop,Action::chop,Action::chop,Action::water})
            reader.issue(a);
        check(land.paused && land.liquid() && land.removed().size()==1 &&
              land.timber.logs().size()==1 && !land.timber.logs().begin()->second.settled,
              "fixture incomplete");
        reader.issue(Action::pause);
        check(!land.paused,"resume failed");
        std::cout<<"phase,elapsed_ms,cpu_ms,cycles,working_bytes,private_bytes,ticks,physical,"
                   "frames,applied,replaced,confirmed,captures,debt,peak_debt,coalesced,"
                   "drift_ms,shown_step,samples,age_p50_steps,age_p95_steps,age_max_steps,"
                   "water_active,log_settled,step_us,capture_us\n"
                 <<std::fixed<<std::setprecision(3);
        const auto start=Clock::now();
        const auto first=host.metrics();
        const auto hold=start+1s,resume=hold+(quick?2s:30s),finish=start+(quick?5s:120s);
        auto report=start;
        auto previous=first;
        auto previousTime=start;
        Id replaced{},applied{};
        // Keep deadlines signed. A late wake can make the remaining sleep negative.
        std::int64_t slot{};
        std::vector<long long> ages,playing;
        ages.reserve(65);
        playing.reserve(7201);
        double minDrift{},maxDrift{};
        for(;;) {
            auto now=Clock::now();
            bool held=now>=hold && now<resume;
            if(held && !before) {
                before.emplace(reader);
                replaced=client.channel()->replaced;
                // A receipt must outlive the replaceable observation carrying it.
                reader.send(Action::water);
            }
            bool recovery=now>=resume && !after;
            if(!held) {
                auto begin=Clock::now();
                bool fresh=reader.apply();
                auto end=Clock::now();
                applied+=fresh;
                check(land.liquid() && land.timber.logs().size()==1 &&
                      client.frame->fields.litres==12000.,"missing water or timber");
                if(recovery) {
                    check(before && fresh && client.channel()->replaced>replaced &&
                          client.frame->stamp.serial>=previous.frames,"stalled reader did not catch up");
                    reader.verify(Action::water);
                    after.emplace(reader);
                    std::cerr<<"Recovery applied in "<<std::chrono::duration<double,std::micro>(end-begin).count()
                             <<" us. Replaced "<<client.channel()->replaced-replaced
                             <<" observations. Last held sample "<<previous.physical
                             <<" aged "<<previous.physical-before->step<<" steps.\n";
                }
                reader.pose.yaw=.2*std::sin(std::chrono::duration<double>(now-start).count());
                client.move(reader.pose,0,0,0,false);
            } else check(client.frame->physical==before->step,"held reader moved");

            auto m=host.metrics();
            auto sampled=Clock::now();
            check(m.population==1 && !m.rejected && m.ticks>=previous.ticks &&
                  m.physical-first.physical==m.ticks-first.ticks,"lost physical step");
            check(sampled-previousTime<2s || m.ticks>previous.ticks,"owner stopped");
            auto elapsed=std::chrono::duration<double,std::milli>(sampled-start).count();
            auto drift=(m.ticks-first.ticks)*1000./60-elapsed;
            minDrift=std::min(minDrift,drift);
            maxDrift=std::max(maxDrift,drift);
            ages.push_back(std::int64_t(m.physical)-std::int64_t(client.frame->physical));
            if(!held)playing.push_back(ages.back());
            if(sampled>=report || recovery || sampled>=finish) {
                std::sort(ages.begin(),ages.end());
                auto quantile=[&](unsigned p){return ages[(ages.size()*p-1)/100];};
                std::cout<<(held?"held":recovery?"resume":"play")<<','<<elapsed<<',';
                process();
                std::cout<<','<<m.ticks<<','<<m.physical<<','<<m.frames<<','<<applied
                         <<','<<client.channel()->replaced<<','<<m.confirmed<<','<<m.captures
                         <<','<<m.debt<<','<<m.peakDebt<<','<<m.coalesced<<','<<drift
                         <<','<<client.frame->physical<<','<<ages.size()<<','<<quantile(50)<<','
                         <<quantile(95)<<','<<ages.back()<<','<<land.liquid()->active()<<','
                         <<land.timber.logs().begin()->second.settled<<','<<m.stepUs<<','<<m.captureUs
                         <<std::endl;
                ages.clear();
                while(report<=sampled)report+=1s;
            }
            if(m.ticks!=previous.ticks)previousTime=sampled;
            previous=m;
            if(sampled>=finish)break;
            do {++slot;}while(start+slot*1'000'000'000ns/60<=sampled);
            std::this_thread::sleep_until(start+slot*1'000'000'000ns/60);
        }
        std::sort(playing.begin(),playing.end());
        auto rank=[&](unsigned p){return playing[(playing.size()*p-1)/100];};
        std::cerr<<"Unheld samples "<<playing.size()<<", age steps min/p50/p95/p99/max "
                 <<playing.front()<<'/'<<rank(50)<<'/'<<rank(95)<<'/'<<rank(99)<<'/'<<playing.back()
                 <<". All samples relative clock offset ms "<<minDrift<<" to "<<maxDrift<<".\n";
        reader.issue(Action::pause);
        final=client.frame->physical;
        check(land.paused && before && after && initial<before->step && before->step<after->step &&
              after->step<final && final>=previous.physical,"incomplete physical interval");
        reader.issue(Action::save);
    }
    replay(options,initial,final,*before,*after);
}
}

int main(int argc,char **argv) try {
    check(argc==1 || (argc==2 && std::string_view(argv[1])=="--quick"),"usage: session_soak_bench [--quick]");
    Options options;
    options.initialMills=false; // the matched control requires SRV1 v1
    options.file=std::filesystem::temp_directory_path()/
        ("p1k-soak-"+std::to_string(Clock::now().time_since_epoch().count())+".srv");
    run(options,argc==2);
    std::filesystem::remove(options.file);
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
