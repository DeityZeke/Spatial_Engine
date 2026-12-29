#include "../examples/terrain_receipts.hpp"
#include <source_location>
#include <string>

using namespace terrain_trial;
namespace {
void check(bool ok,std::source_location s=std::source_location::current()) {
    if(!ok) throw std::runtime_error("mutable stock line "+std::to_string(s.line()));
}
void reject(auto op,std::source_location s=std::source_location::current()) {
    try {op();} catch(const std::invalid_argument &) {return;}
    check(false,s);
}
double temperature(const MaterialAssembly &piece,Vec point) {
    auto &body=piece.solid().body;
    auto cell=body.worldSample(point);
    check(cell!=nullptr);
    return body.degrees(cell->value);
}
void near(double a,double b) {check(std::abs(a-b)<1e-8);}
constexpr Vec hotPoint{.25,.25,.25},neighbour{.75,.25,.25};
constexpr Point origin{-1,-256,0};
template<class D> void example() {
    using Owner=Stock<D>;
    Owner s;
    Geology g;
    for(int x=-3;x<3;x++) check(s.dig(x,-256,0) && g.dig(x,-256,0));
    check(s.checkpoint()==g.checkpoint());
    auto read=[&]{return s.parcel(-1,-256,0);};
    auto initial=read();
    auto id=initial->highWater();
    check(!s.heat(origin,id,s.revision(),1000)); // reading alone cannot promote it
    auto detached=s;
    check(s.individual(origin,true));
    auto old=s;
    auto oldPiece=read();
    auto control=*g.parcel(-1,-256,0);
    auto before=s.revision();
    auto cold=s.checkpoint();
    check(!s.heat(origin,id+1,before,2000) && !s.heat(origin,id,before,0));
    check(!s.heat(origin,id,before,hot::maxInput+1) && cold==s.checkpoint());
    constexpr unsigned input=2'000'000;
    check(s.heat(origin,id,before,input));
    auto first=read();
    check(hot::pulses(*first)==1 && first->highWater()==id && s.objects()==1);
    check(temperature(*initial,hotPoint)==12 && temperature(*oldPiece,hotPoint)==12);
    check(old.checkpoint()==cold && detached.checkpoint()==g.checkpoint());
    check(s.journal().affects(before,id,{Channel::temperature}));
    check(s.journal().affects(before,id,{Channel::representation}));
    check(!s.journal().affects(before,0,{Channel::geometry}));
    check(s.count()==6 && s.sample(-1,-256,0)==Rock::air);
    auto q=s.inventory(),pool=s.pooledInventory();
    constexpr double capacity=2710*790;
    check(q.volume==6 && q.mass==6*2710 && q.capacity==6*capacity && q.energy==6*capacity*12+input);
    check(pool.volume==5 && pool.mass==5*2710 && pool.capacity==5*capacity && pool.energy==5*capacity*12);
    near(first->solid().inventory().energy+pool.energy,q.energy);
    double rise=8*input/capacity;
    near(temperature(*first,hotPoint),12+rise);
    near(temperature(*first,neighbour),12);
    auto hit=first->solid().scene.first({.5,.5,-1},{0,0,1},5);
    check(hit.complete && hit.closestKnown && hit.closestKnown->metres==1);
    auto bytes=s.checkpoint();
    check(records::openChecked(bytes).get()==hot::tag);
    reject([&]{Geology::restore(bytes);});
    check(!s.heat(origin,id,before,input) && !s.replace(-1,-256,0));
    check(!s.individual(origin,false) && !s.individual(origin,true) && s.checkpoint()==bytes);
    auto restored=Owner::restore(bytes);
    check(restored.checkpoint()==bytes && restored.journal().records().empty());
    check(!restored.individual(origin,false) && !restored.replace(-1,-256,0));
    control.advance(id,{1,input,hot::corner,.5});
    for(unsigned i=1;i<=40;i++) {
        auto rev=s.revision();
        check(s.heat(origin,id,rev,1000) && restored.heat(origin,id,rev,1000));
        control.advance(id,{1,1000,hot::corner,.5});
        if(i==1) {
            // Three adjacent half-cubes receive k A / L times the previous
            // temperature difference. The opposite corners remain cold.
            double transmitted=3.1*.25/.5*rise;
            near(temperature(*read(),neighbour),12+8*transmitted/capacity);
            near(temperature(*read(),hotPoint),12+rise+8*(1000-3*transmitted)/capacity);
            near(temperature(*read(),{.75,.75,.75}),12);
        }
        check(s.checkpoint()==restored.checkpoint());
        auto encoded=[](const auto &m){return MaterialCheckpoint{m,0,{}}.encode();};
        check(encoded(*read())==encoded(control));
        check(read()->budget().balanced() && s.inventory().energy==q.energy+1000*i);
    }
    near(temperature(*first,hotPoint),12+rise); // retained handle never observes later pulses
    check(s.journal().records().size()==Journal::capacity);
    check(s.replace(0,-256,0) && s.dig(0,-256,0)); // unrelated cold return and recut
    check(s.individual({0,-256,0},true));
    check(!s.heat({0,-256,0},g.parcel(0,-256,0)->highWater(),s.revision(),100));
    check(s.individual({0,-256,0},false) && s.replace(0,-256,0));
    check(s.inventory().energy==5*capacity*12+input+40'000);
    auto reopened=Owner::restore(s.checkpoint());
    check(reopened.checkpoint()==s.checkpoint() && !reopened.individual(origin,false));
}
void malformed() {
    using Owner=Stock<Prefix>;
    Owner s;
    check(s.dig(-1,-256,0) && s.individual(origin,true));
    // A valid exhausted journal can fail after preparing a new assembly.
    // Even this late rejection must leave both readers and balances intact.
    records::Writer exhausted{s.checkpoint()};
    exhausted.data.resize(exhausted.data.size()-4);
    std::fill_n(exhausted.data.begin()+20,8,255);
    records::seal(exhausted);
    auto limit=Owner::restore(exhausted.data);
    auto retained=limit.parcel(-1,-256,0);
    reject([&]{limit.heat(origin,2,limit.revision(),100);});
    check(limit.checkpoint()==exhausted.data && retained==limit.parcel(-1,-256,0));
    check(limit.inventory().energy==s.inventory().energy);
    check(s.heat(origin,2,s.revision(),hot::maxInput));
    auto bytes=s.checkpoint();
    check(!s.heat(origin,2,s.revision(),1) && s.checkpoint()==bytes);
    auto malformed=[&](auto op) {
        records::Writer w{bytes};
        w.data.resize(w.data.size()-4);
        op(w.data);
        records::seal(w);
        reject([&]{Owner::restore(w.data);});
    };
    malformed([](auto &b){b.pop_back();});
    malformed([](auto &b){b.push_back(0);});
    malformed([](auto &b){b[40]^=2;}); // pulse count
    malformed([](auto &b){b[51]^=1;}); // total energy
    malformed([](auto &b){b[69]^=1;}); // clear independent state flag
    malformed([](auto &b){b[56]=254;}); // same granite, different source
    malformed([](auto &b){b[20]+=2;}); // valid generation parity, stale nested record
    malformed([](auto &b){b[72]=3;}); // wrong identity
    // Substitute another individually valid checkpoint matching the ID,
    // origin, input and generation but containing a different material.
    malformed([&](auto &b) {
        auto other=Geology{};
        check(other.dig(0,53,54));
        auto ore=hot::heated(*other.parcel(0,53,54),hot::maxInput);
        auto wrong=MaterialCheckpoint{*ore,s.revision(),hot::origin(origin,Geology::defaultSeed)}.encode();
        check(b.size()==84+wrong.size());
        std::copy(wrong.begin(),wrong.end(),b.begin()+84);
    });
    check(s.checkpoint()==bytes);
}
void capacity() {
    Stock<Prefix> s;
    for(int x=-128;x<128;x++)for(int z=-64;z<64;z++)check(s.dig(x,-256,z));
    for(int x=-32;x<32;x++) {
        Point p{x,-256,1};
        check(s.individual(p,true));
        check(s.heat(p,s.index().find(p)->id,s.revision(),hot::maxInput));
    }
    auto saved=s.checkpoint();
    auto direct=Stock<Direct>::restore(saved);
    check(direct.checkpoint()==saved && direct.objects()==64 && direct.count()==32768);
    check(direct.pooledInventory().volume==32768-64);
    check(!direct.individual({32,-256,1},true) && !direct.replace(0,-256,1));
    check(saved.size()<=save::maxBytes);
}
}
int main() {example<Direct>();example<Prefix>();malformed();capacity();}
