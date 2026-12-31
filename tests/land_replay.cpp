#include "terrain.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using Crown=Uplands::Crown;
using Map=Uplands::Map;

void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("land_replay.cpp "+std::to_string(loc.line()));
}
constexpr unsigned seed=3701;
save::Bytes fixture() {
    Walker camera{};
    Terrain t;
    t.populate(true,true,seed,true,Map::Recipe::wild);
    auto &s=*t.uplands->crown;
    auto p=s.point(s.pass);
    t.visitScenic(camera,{p+Vec{-14,25,8},p,"Crown spill"});
    t.paused=s.feeding=true;
    for(int i=0;i<1800;++i)t.advance(true);
    t.uplands->earthwork(false,camera.eye,{});
    check(s.placed());
    for(int i=0;i<1800;++i)t.advance(true);
    return t.checkpoint(camera);
}

// Independent authority in this process. Regenerate from recipe and
// replay commands without reading any material or liquid from the clients.
struct Server {
    Geology rock{4000,384,Geology::defaultSeed,seed,true};
    Map map{rock,true,true,Map::Recipe::wild};
    Crown crown{map,seed,Crown::Layout::joined};
    TerrainWater ridge{rock,reach::site};
    Server() {
        crown.feeding=true;
        for(int i=0;i<1800;++i)crown.advance();
        check(crown.barrier(true));
        for(int i=0;i<1800;++i)crown.advance();
        check(ridge.transfer(0,19000.));
    }
    void cut() {
        // Issue one direct provider operation per cube in descending Z.
        for(int z=24;z>=17;--z) {
            int bottom=z==17?48:45;
            for(int y=rock.surface(-881,z)-1;y>=bottom;--y)
                check(ridge.edit(rock,rock.revision(),{-881,y,z},false));
        }
    }
    void build() {
        for(int y:{45,46})check(ridge.edit(rock,rock.revision(),{-881,y,21},true));
    }
    void run(Terrain &client,int ticks) {
        for(int i=0;i<ticks;++i) {
            crown.advance();ridge.advance();client.advance(true);
        }
        match(client);
    }
    void match(const Terrain &client) const {
        check(rock.checkpoint()==client.world().checkpoint());
        check(client.liquid() && ridge.checkpoint(rock)==client.liquid()->checkpoint(client.world()));
        check(crown.checkpoint()==client.uplands->crown->checkpoint());
    }
    double knot(int i,int j) const {
        int v=i-crown.i0+Crown::n*(j-crown.j0);
        return map.height(i,j)+(v==crown.pass?4.:0.);
    }
    int seams(Terrain &client) const {
        auto &u=*client.uplands;
        auto before=u.checkpoint();
        u.publish([](unsigned,auto){});
        auto &s=*u.crown;
        check(s.checkpoint()==crown.checkpoint() && s.placed() && s.stock().volume==0.);
        int tested=0;
        // Barycentric interpolation computed from the immutable source
        // plus the commanded 4 m rise, including the half-open seam itself.
        auto probe=[&](double a,double b) {
            double x=Map::x0+4*(crown.i0+a),z=Map::z0+4*(crown.j0+b);
            int i=crown.i0+int(a),j=crown.j0+int(b);
            double dx=a-int(a),dz=b-int(b);
            double top=dx>=dz?(1-dx)*knot(i,j)+(dx-dz)*knot(i+1,j)+dz*knot(i+1,j+1)
                             :(1-dz)*knot(i,j)+(dz-dx)*knot(i,j+1)+dx*knot(i+1,j+1);
            check(u.top(x,z)==top && u.overview(i,j)==knot(i,j));
            check(client.materialAt({x,top,z})==Rock::air);
            check(client.materialAt({x,top-1./1024,z})==map.rock(i,j));
            ++tested;
        };
        for(int edge=Crown::span;edge<Crown::width;edge+=Crown::span)
            for(int along=0;along<Crown::width;++along)for(double d:{-.0078125,0.,.0078125}) {
                probe(edge+d,along+.5);probe(along+.5,edge+d);
            }
        auto p=crown.point(crown.pass);
        check(client.materialAt(p)==Rock::air && Geology::solid(client.materialAt(p-Vec{0,3,0})));
        check(u.checkpoint()==before);
        return tested;
    }
    void stock(const Terrain &client,int count) const {
        auto &g=client.world();
        check(int(g.count())==count);
        Inventory expected{};
        Geology original(4000,384,Geology::defaultSeed,seed,true);
        for(int z=17;z<=24;++z)for(int y=45;y<original.surface(-881,z);++y) {
            auto piece=g.parcel(-881,y,z);
            auto prior=original.sample(-881,y,z);
            bool removed=y>=(z==17?48:45) && !(count==20 && z==21 && y<=46);
            check(bool(piece)==removed);
            check(g.sample(-881,y,z)==(removed?Rock::air:prior));
            if(!removed)continue;
            auto item=Geology::inventory(prior,1.);
            check(piece->solid().inventory().mass==item.mass);
            check(piece->highWater()==rock.parcel(-881,y,z)->highWater());
            expected.volume+=item.volume;expected.mass+=item.mass;
            expected.capacity+=item.capacity;expected.energy+=item.energy;
        }
        auto actual=g.inventory();
        check(expected.volume==count && expected.mass==actual.mass &&
              expected.capacity==actual.capacity && expected.energy==actual.energy);
        // Independently sum every unit-area free column and flying batch.
        auto &water=*client.liquid();
        auto balance=water.balance();
        double total=balance.supply+balance.collected;
        for(unsigned i=0;i<water.size();++i) {
            int x=reach::site.x+int(i%reach::site.width),z=reach::site.z+int(i/reach::site.width);
            auto bed=rock.surface(x,z);
            check(bed==water.floor(i) && water.level(i)>=bed);
            total+=1000.*(water.level(i)-bed);
        }
        for(auto f:water.flights())total+=1000.*f.m3;
        check(std::abs(total-water.capacityKg())<1.e-6 && std::abs(balance.jouleError)<.001);
    }
    int signedPages(Terrain &client,Vec camera) const {
        auto ground=client.world().checkpoint(),state=client.liquid()->checkpoint(client.world());
        client.prepare(camera);
        int checked=0;
        for(int x=-892;x<-876;++x)for(int z=12;z<29;++z)for(int y=44;y<=52;++y) {
            auto k=rock.sample(x,y,z);
            check(client.resident({x,y,z})==k);
            check(client.materialAt({x+.5,y+.5,z+.5})==k);
            ++checked;
        }
        check(ground==client.world().checkpoint() && state==client.liquid()->checkpoint(client.world()));
        return checked;
    }
};
struct Result {
    save::Bytes rock,water,crown;
    bool operator==(const Result &) const=default;
};
Result replay(const char *label,save::Bytes input) {
    Walker w{};
    auto t=Terrain::restore(input,w);
    check(t.paused && t.uplands && t.uplands->crown && t.uplands->atCrown(w.eye));
    check(t.checkpoint(w)==input);
    Server server;
    auto bank=server.crown.point(server.crown.pass);
    int seams=server.seams(t);
    auto surface=std::vector<std::uint32_t>(Uplands::crownWords);
    auto publish=[&] {
        auto &u=*t.uplands;
        auto [first,words]=u.publishCrown();
        check(first+words.size()<=surface.size());
        std::copy(words.begin(),words.end(),surface.begin()+first);
        check(surface[2]==unsigned(server.crown.wetCount()));
        for(int k=0;k<Crown::triangles;++k)
            check(std::bit_cast<float>(surface[k+4])==float(server.crown.stage(k)));
        check(u.crown->checkpoint()==server.crown.checkpoint());
    };
    publish();
    auto firstGross=server.crown.gross();
    auto position=w;
    t.toggleSection(w);check(t.section);
    t.toggleSection(w);check(!t.section && w.eye==position.eye);
    t.visit(w,14);
    t.uplands->retire();
    check(!t.uplands->live() && t.materialAt(bank)==Rock::unknown);
    t.pump(19000.);
    server.match(t);
    int queries=server.signedPages(t,w.eye);
    auto dam=reach::dam;
    check(Geology::solid(t.resident(dam)));
    t.earthworks(w,reach::Plan::channel);server.cut();server.match(t);
    check(t.resident(dam)==Rock::unknown);
    queries+=server.signedPages(t,w.eye);
    server.run(t,90);
    check(t.liquid()->balance().flight>0. && t.resident(dam)==Rock::air);
    server.stock(t,22);
    auto stock=t.world().inventory();
    auto channel=t.checkpoint(w);
    t=Terrain::restore(channel,w);
    check(t.checkpoint(w)==channel);
    server.match(t);server.stock(t,22);
    queries+=server.signedPages(t,w.eye);
    t.visitWest(w,7);
    t.prepare(w.eye);
    check(t.resident(dam)==Rock::unknown);
    server.run(t,150);
    t.visit(w,14);
    queries+=server.signedPages(t,w.eye);
    // A single obstructed recipient must leave both stone parcels and
    // the complete moving-water state untouched.
    t.lantern=Vec{-880.5,46.5,21.5};
    t.earthworks(w,reach::Plan::barrier);
    t.lantern.reset();server.match(t);
    auto open=server.ridge;
    t.earthworks(w,reach::Plan::barrier);server.build();server.match(t);
    check(t.resident(dam)==Rock::unknown);
    queries+=server.signedPages(t,w.eye);
    server.stock(t,20);
    check(t.world().surface(-881,21)==47 && t.world().inventory().mass<stock.mass);
    double placed=stock.mass-t.world().inventory().mass;
    auto built=t.checkpoint(w);
    t=Terrain::restore(built,w);check(built==t.checkpoint(w));
    server.match(t);server.stock(t,20);
    queries+=server.signedPages(t,w.eye);
    // Return east while the reach remains active. Force both a surface
    // refresh and a cold read of the edited signed pages on the way back.
    t.visitScenic(w,{position.eye,bank,"Crown spill"});
    t.prepare(w.eye);
    seams+=server.seams(t);
    surface.assign(Uplands::crownWords,0);
    publish();
    auto physical=t.uplands->checkpoint();
    t.visitWest(w,6);t.prepare(w.eye);t.uplands->retire();
    check(!t.uplands->live() && t.uplands->checkpoint()==physical);
    server.run(t,303);
    for(int i=0;i<303;++i)open.advance();
    check(open.balance().receiver>t.liquid()->balance().receiver);
    check(t.resident(dam)==Rock::unknown);
    t.visit(w,14);
    queries+=server.signedPages(t,w.eye);
    server.stock(t,20);server.match(t);
    t.visitScenic(w,{position.eye,bank,"Crown spill"});
    seams+=server.seams(t);
    publish();
    check(server.crown.gross()>firstGross);
    std::cout<<label<<" bytes "<<input.size()<<" seams "<<seams<<" signed "<<queries
             <<" placed_kg "<<placed<<" stock_kg "<<t.world().inventory().mass
             <<" receiver_kg "<<t.liquid()->balance().receiver<<" control_kg "<<open.balance().receiver
             <<" gross_m3 "<<firstGross<<" -> "<<server.crown.gross()<<'\n';
    return {t.world().checkpoint(),t.liquid()->checkpoint(t.world()),t.uplands->crown->checkpoint()};
}
}
int main(int argc,char **argv) {
    check(argc==1 || argc==3);
    auto expected=replay("generated",fixture());
    if(argc==3) {
        check(replay("grid",save::read(argv[1]))==expected);
        check(replay("mesh",save::read(argv[2]))==expected);
    }
}
