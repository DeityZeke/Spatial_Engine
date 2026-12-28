#include "rigid_body.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>
#include <exception>
#include <source_location>
#include <string>
#include <string_view>

namespace {
using namespace spatial;
using namespace spatial::mechanics;
using Clock=std::chrono::steady_clock;
constexpr double dt=1./60,first=.5075,duration=2;
constexpr Vec xAxis{1,0,0};

void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("M3b impact benchmark audit at line "+std::to_string(at.line()));
}
double us(Clock::time_point t) {
    return std::chrono::duration<double,std::micro>(Clock::now()-t).count();
}

// All spheres have unit mass and diameter. Predict each final centre and
// velocity independently in the frame falling with the population.
struct Fixture {
    const char *trial;
    unsigned count,hits,islands,largest;
    double bounce;
    Vec gravity{};
    struct Target {Vec centre,velocity;};
    std::vector<Body3> bodies;
    std::vector<Target> targets;

    Fixture(const char *name,unsigned n,unsigned edges,unsigned groups,unsigned size,double e)
        :trial(name),count(n),hits(edges),islands(groups),largest(size),bounce(e) {
        bodies.reserve(count);
        targets.reserve(count);
    }
    void add(Vec atImpact,Vec incoming,Vec outgoing,double time=first) {
        bodies.push_back({bodies.size()+1,1,Solid::ball,{.5,0,0},6/std::numbers::pi,
                          {atImpact-incoming*time},incoming});
        targets.push_back({atImpact+outgoing*(duration-time),outgoing});
    }
};

Fixture pairs() {
    Fixture f{"pairs_z",1000,500,500,2,.75};
    f.gravity={0,-9.81,0};
    for(unsigned i=0;i<500;++i) for(double side:{-1.,1.})
        f.add({side*.5,0,20.*i},xAxis*(-side*2),xAxis*(side*1.5));
    return f;
}
Fixture opposed(double e) {
    Fixture f{e==1?"opposed":"damped",3,2,1,3,e};
    f.add({}, {}, {});
    for(double side:{-1.,1.})
        f.add(xAxis*side,xAxis*(-2*side),xAxis*(2*side*e));
    return f;
}
Fixture forkStrike() {
    // A diagonal strike at a ball with three orthogonal resting neighbours.
    // The centre and each arm must leave with equal speed along that arm.
    Fixture f{"fork",5,4,1,5,1};
    Vec n=Vec{1,1,1}*(1/std::sqrt(3.));
    f.add(n*(-1),n*3,n*(-1));
    f.add({}, {}, n*2);
    for(Vec axis:{xAxis,Vec{0,1,0},Vec{0,0,1}}) f.add(axis,{},axis*(2*n.x));
    return f;
}
Fixture lines(unsigned n,unsigned rows,bool spaced) {
    Fixture f{spaced?"spaced":rows>1?"rows":"touch",n*rows,(n-1)*rows,
              spaced?(n-1)*rows:rows,spaced?2u:n,1};
    constexpr double speed=8,gap=.125;
    for(unsigned row=0;row<rows;++row) {
        // Keep row-centre extent fixed between population sizes.
        Vec start{0,0,rows==1?0.:512.*row/(rows-1)};
        Vec v=xAxis*speed;
        if(!spaced) {
            // Newton restitution at the first face, zero relative velocity
            // at the others and total momentum v determine every speed.
            Vec out=v*(2./n);
            f.add(start-xAxis,v,out-v);
            for(unsigned i=1;i<n;++i) f.add(start+xAxis*(i-1),{},out);
        } else {
            // Each intermediate ball travels exactly one gap, then stops.
            f.add(start-xAxis,v,{});
            for(unsigned i=1;i<n;++i) {
                auto p=start+xAxis*((i-1)*(1+gap));
                f.add(p,{},v,first+(i-1)*gap/speed);
                if(i+1<n) f.targets.back()={p+xAxis*gap,{}};
            }
        }
    }
    return f;
}
Fixture lattice(unsigned n) {
    // Uniform contraction joins previously separated spheres in all three
    // directions. Reflection about the centre gives the exact outgoing field.
    Fixture f{"lattice",n*n*n,3*n*n*(n-1),1,n*n*n,.75};
    double mid=.5*(n-1);
    for(unsigned i=0;i<n;++i) for(unsigned j=0;j<n;++j) for(unsigned k=0;k<n;++k) {
        Vec p{i-mid,j-mid,k-mid};
        f.add(p,p*(-1),p*f.bounce);
    }
    return f;
}

struct Inventory {
    Vec linear{},angular{};
    double energy{};
    void add(const Body3 &b,Vec g={},double t=0) {
        auto v=b.velocity-g*t,centre=b.pose.origin-g*(.5*t*t);
        linear=linear+v*b.mass();
        angular=angular+cross(centre,v*b.mass())+b.spinMomentum;
        energy+=b.kinetic()-.5*b.mass()*(dot(b.velocity,b.velocity)-dot(v,v));
    }
};
using Snapshot=std::vector<save::Bytes>;
const char *searchName(PairSearch mode) {
    switch(mode) {
    case PairSearch::adaptive: return "adaptive";
    case PairSearch::fixedX: return "fixed";
    case PairSearch::hierarchy: return "hierarchy";
    case PairSearch::exhaustive: return "exhaustive";
    }
    throw std::invalid_argument("unknown pair search");
}
Snapshot run(auto make,unsigned repeat,SweepAxis axis=SweepAxis::adaptive) {
    auto start=Clock::now();
    auto f=make();
    double setup=us(start);
    struct Diagnostic {
        const Fixture &fixture;
        ~Diagnostic() {
            if(std::uncaught_exceptions())
                std::fprintf(stderr,"Impact benchmark failed in %s, %u spheres\n",fixture.trial,fixture.count);
        }
    } diagnostic{f};
    check(f.count==f.bodies.size());
    Inventory before,after;
    for(auto &b:f.bodies) before.add(b);
    std::array<double,120> ticks{};
    double total=0,impact=0,peak=0,loss=0;
    unsigned active=0,passes=0,hits=0,islands=0,largest=0,contacts=0;
    unsigned long long candidates=0,swept=0,iterations=0;
    for(auto &tick:ticks) {
        start=Clock::now();
        auto q=sweepBalls(f.bodies,dt,f.gravity,{f.bounce},axis);
        tick=us(start);
        total+=tick;
        if(q.hits) {
            ++active;
            impact+=tick;
            peak=std::max(peak,tick);
        }
        loss+=q.lossJ;
        passes+=q.passes;
        hits+=q.hits;
        islands+=q.islands;
        contacts+=q.contacts;
        largest=std::max(largest,q.largestIsland);
        candidates+=q.axisCandidates;
        swept+=q.sweptPairs;
        iterations+=q.iterations;
    }
    check(hits==f.hits && islands==f.islands && largest==f.largest && active>0);
    double posError=0,speedError=0;
    for(unsigned i=0;i<f.count;++i) {
        auto &b=f.bodies[i];
        check(b.id==i+1 && std::abs(b.time-duration)<1e-12);
        after.add(b,f.gravity,duration);
        auto p=b.pose.origin-f.gravity*(.5*duration*duration);
        posError=std::max(posError,length(p-f.targets[i].centre));
        speedError=std::max(speedError,length(b.velocity-f.gravity*duration-f.targets[i].velocity));
    }
    auto linear=length(after.linear-before.linear),angular=length(after.angular-before.angular);
    double residual=std::abs(before.energy-after.energy-loss);
    check(posError<1e-7 && speedError<1e-7 && linear<1e-7 && angular<1e-6);
    check(loss>=0 && residual<1e-8*f.count);
    std::sort(ticks.begin(),ticks.end());
    start=Clock::now();
    Snapshot records;
    records.reserve(f.count);
    for(auto &b:f.bodies) records.push_back(b.checkpoint());
    double saveTime=us(start);
    start=Clock::now();
    for(unsigned i=0;i<f.count;++i) f.bodies[i]=Body3::restore(records[i]);
    double restoreTime=us(start);
    for(unsigned i=0;i<f.count;++i) check(f.bodies[i].checkpoint()==records[i]);
    if(repeat) std::printf(
        "%s,%s,%u,%u,%.5g,%zu,%zu,%u,%u,%u,%u,%u,%llu,%llu,%llu,%u,"
        "%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,"
        "%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        f.trial,searchName(axis),f.count,repeat,f.bounce,
        f.bodies.capacity()*sizeof(Body3),f.count*records.front().size(),hits,contacts,islands,
        largest,passes,candidates,swept,iterations,active,setup,total/ticks.size(),ticks[59],
        ticks[113],ticks[118],ticks.back(),impact/active,peak,saveTime,restoreTime,
        before.energy,loss,residual,linear,angular,posError,speedError);
    return records;
}
void compare(auto make,unsigned repeat) {
    auto fixed=run(make,repeat,SweepAxis::fixedX);
    check(fixed==run(make,repeat,SweepAxis::adaptive));
}
}

int main(int argc,char **argv) try {
    if(argc>2 || (argc==2 && std::string_view(argv[1])!="--discovery")) return 2;
    std::puts("trial,axis,count,repeat,bounce,body_B,record_B,hits,contacts,islands,largest_island,"
              "passes,axis_candidates,swept_pairs,iterations,impact_ticks,setup_us,mean_us,p50_us,"
              "p95_us,p99_us,max_us,impact_mean_us,impact_max_us,serialize_us,restore_us,initial_J,"
              "loss_J,error_J,linear_error_kg_m_s,angular_error_kg_m2_s,position_error_m,speed_error_m_s");
    for(unsigned r=0;r<=3;++r) {
        if(argc==2) {
            auto discover=[&](auto make) {
                auto reference=run(make,r,PairSearch::exhaustive);
                for(auto method:{PairSearch::fixedX,PairSearch::adaptive,PairSearch::hierarchy})
                    check(run(make,r,method)==reference);
            };
            discover(pairs);
            discover([]{return lines(10,100,false);});
            discover([]{return lattice(10);});
            continue;
        }
        compare(pairs,r);
        for(double e:{1.,.25}) run([=]{return opposed(e);},r);
        run(forkStrike,r);
        for(unsigned n:{16,64}) for(bool spaced:{false,true})
            run([=]{return lines(n,1,spaced);},r);
        run([]{return lines(2000,1,false);},r);
        for(unsigned rows:{100,200}) compare([=]{return lines(10,rows,false);},r);
        for(unsigned n:{3,5,10,13}) run([=]{return lattice(n);},r);
    }
} catch(const std::exception &e) {
    std::fprintf(stderr,"%s\n",e.what());
    return 1;
}
