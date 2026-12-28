#include "observation.hpp"
#include "activation_fixture.hpp"
#include <source_location>
#include <string>

namespace {
using namespace spatial::examples::observation;
using Rows=std::map<Version,Record>;
using Requests=std::vector<std::optional<View>>;

void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("observation line "+std::to_string(loc.line()));
}
Rows received(const Publisher &p,size_t i) {
    Rows result;
    auto pages=p.pages(i);
    auto side=int(std::sqrt(pages.size()));
    auto centre=p.view(i).value().centre;
    for(int slot=0;slot<side*side;++slot) for(auto r:pages[slot]) {
        double x=16.*(centre.x+slot%side-side/2),z=16.*(centre.z+slot/side-side/2);
        check(x<=r.x && r.x<x+16 && z<=r.z && r.z<z+16);
        check(result.emplace(r.id,r).second);
    }
    return result;
}
// Independent exhaustive filter over world coordinates, with no cell index,
// version-vector logic or prepared bodies shared with the producer.
Rows expected(const Rows &world,View v,int radius) {
    Rows rows;
    for(auto [id,r]:world)
        if(r.x>=16.*(v.centre.x-radius) && r.x<16.*(v.centre.x+radius+1) &&
           r.z>=16.*(v.centre.z-radius) && r.z<16.*(v.centre.z+radius+1)) {
            if(!v.appearance) r.appearance=0;
            rows.emplace(id,r);
        }
    return rows;
}
void history(Mode mode) {
    Sources world;
    world.put({1,1,-.125,2,-16,7});
    Publisher p(world,mode,3,1);
    Stats stats;
    View full{{0,0}},bare{{0,0},false};
    Requests requests{full,full,bare};
    p.publish(requests,stats);
    check(stats.selections==(mode==Mode::direct || mode==Mode::dirty?3:2));
    check(stats.projected==(mode==Mode::direct?3:2));
    check(stats.plans==(mode==Mode::vector?2:3));
    check(!p.confirmed(0) && !p.deliver(0,42,stats));
    check(p.deliver(0,1,stats) && !p.deliver(0,1,stats));
    check(p.deliver(2,1,stats) && received(p,2).at(1).appearance==0);
    requests[0].reset();
    for(unsigned i=2;i<=9;++i) {
        world.put({1,i,0,2.,0,i});
        p.publish(requests,stats);
        check(p.pending(1)==1 && !p.confirmed(1) && !p.deliver(1,i,stats));
        check(p.deliver(2,i,stats) && received(p,2).at(1).revision==i);
    }
    check(stats.blocked==8 && p.deliver(1,1,stats));
    check(received(p,1)==received(p,0) && received(p,1).at(1).x==-.125);
    // The held body survived retirement, but the old knowledge vector can
    // expire. A fresh complete observation must also clear the old roster.
    world.remove(1);
    world.put({2,1,0,1.,0,6});
    requests[0]=full;
    p.publish(requests,stats);
    check(stats.recoveries==(mode==Mode::vector?2:0));
    for(size_t i=0;i<3;++i) {
        check(!p.deliver(i,1,stats) && p.deliver(i,10,stats));
        auto rows=received(p,i);
        check(rows.size()==1 && rows.at(2).appearance==(i==2?0:6));
    }
    // Repeated teleports cannot grow the retained region count indefinitely.
    for(int i=0;i<20;++i) {
        requests[2]=View{{-1000000,i}};
        p.publish(requests,stats);
        check(!p.pending(0) && !p.pending(1) && p.deliver(2,p.pending(2),stats));
        check(received(p,2).empty());
    }
    auto bytes=p.storage();
    check(bytes.history && !bytes.pending);
    if(mode==Mode::vector) check(bytes.selections==4);
    check(stats.quiet==40);
    world.remove(2);
    p.publish(requests,stats);
    check(p.deliver(0,p.pending(0),stats) && received(p,0).empty());
    check(!p.storage().prepared);
}

void trace(Mode mode,int radius) {
    Sources world;
    Publisher p(world,mode,12,radius);
    Stats stats;
    Rows oracle;
    Requests requests(12),queued(12);
    std::array<Rows,12> expectedDelivery;
    std::array<Version,12> receipt{};
    auto put=[&](Record r) {
        oracle[r.id]=r;
        world.put(r);
    };
    for(unsigned i=1;i<=128;++i)
        put({i,1,16.*(int(i%13)-6),double(i),16.*(int(i/13)-4),3+i%7});
    for(unsigned t=2;t<=130;++t) {
        // Cross both signed seams, include out-and-back moves, retire identities
        // and introduce new occupants at exactly the same coordinates.
        unsigned changed=t%11==0?96:3;
        for(unsigned j=0;j<changed;++j) {
            unsigned id=1+(t*47+j*31)%128;
            put({id,t,16.*(int((j+t)%9)-4)-.0625*(t%2),t*.5,16.*(int(id%7)-3),t%8+1});
        }
        if(t>2) {world.remove(1000+t-1); oracle.erase(1000+t-1);}
        put({1000+t,t,-.125,2,0,5});
        check(world.size()==oracle.size());
        for(size_t i=0;i<requests.size();++i) {
            int x=(t%37==0)?40000:int((i+t/7)%5)-2;
            requests[i]=View{{x,int(i%3)-1},(i+t/17)%4!=0};
            if((i+t)%(t<60?3:5)==0 && t<130) requests[i].reset();
            if(requests[i] && !receipt[i]) {
                queued[i]=requests[i];
                expectedDelivery[i]=expected(oracle,*requests[i],radius);
                receipt[i]=t-1;
            }
        }
        p.publish(requests,stats);
        for(size_t i=0;i<requests.size();++i) {
            check(p.pending(i)==receipt[i]);
            if(!receipt[i] || (i%4==1 && t%7 && t<130)) continue;
            check(p.deliver(i,receipt[i],stats) && p.confirmed(i)==receipt[i]);
            check(p.view(i)==queued[i] && received(p,i)==expectedDelivery[i]);
            receipt[i]=0;
        }
    }
    check(stats.blocked && stats.copied && stats.delivered);
}

void limits() {
    Sources world;
    for(unsigned i=1;i<=Sources::maxPerCell;++i) world.put({i,1,0,0,0,2});
    world.put({2000,1,-1,2,0,4});
    try {world.put({2000,2,0,0,0,4}); check(false);} catch(const std::length_error &) {}
    try {world.put({2000,1,2,0,16,4}); check(false);} catch(const std::invalid_argument &) {}
    Publisher p(world,Mode::vector,1,0);
    Stats stats;
    Requests request{View{{-1,0}}};
    p.publish(request,stats);
    check(p.deliver(0,p.pending(0),stats) && received(p,0).at(2000).revision==1);
    try {p.publish({},stats); check(false);} catch(const std::invalid_argument &) {}
    check(p.confirmed(0)==1 && !p.pending(0));
}

auto replay(size_t count,Mode mode) {
    using namespace spatial::examples::activity;
    Stand stand(16,4);
    MaterialActivity physical(stock(16));
    Sources publicState;
    Publisher publisher(publicState,mode,count);
    Requests requests(count);
    Stats stats;
    std::vector<spatial::save::Bytes> history;
    for(unsigned t=1;t<=45;++t) {
        if(t==5) stand.drop(1);
        physical.advance(1000,stand.fixed,stand.log);
        if(count) {
            for(unsigned id=1;id<=16;++id) {
                auto pos=physical.body(id).centre(id);
                if(t==1 || physical.time(id).evaluated==1000*t)
                    publicState.put({id,t,pos.x,pos.y,pos.z,17});
            }
            for(size_t i=0;i<count;++i)
                requests[i]=View{{int((i+t/4)%6)-1,0},i%3!=1};
            publisher.publish(requests,stats);
            for(size_t i=count;i-->0;)
                if(publisher.pending(i) && (i%8 || !(t%6)))
                    check(publisher.deliver(i,publisher.pending(i),stats));
        }
        history.push_back(physical.checkpoint());
    }
    check(physical.time(1).sleeping && physical.body(1).centre(1).y<.1);
    if(count) check(stats.delivered && stats.copied && stats.blocked);
    return history;
}
}
int main() {
    limits();
    auto reference=replay(0,Mode::direct);
    for(auto mode:{Mode::direct,Mode::dirty,Mode::regional,Mode::vector}) {
        history(mode);
        for(int radius:{0,2,4}) trace(mode,radius);
        check(replay(1,mode)==reference && replay(64,mode)==reference);
    }
}
