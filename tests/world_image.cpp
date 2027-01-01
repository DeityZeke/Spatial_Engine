#include "world_image.hpp"
#include <chrono>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using namespace spatial;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("World image check at line "+std::to_string(at.line()));
}
template<class F> void rejected(F f) {
    try {f();}catch(const std::invalid_argument &) {return;}
    check(false);
}
template<class F> double averageUs(F f) {
    using Clock=std::chrono::steady_clock;
    constexpr int n=20;
    auto start=Clock::now();
    for(int i=0;i<n;++i)f();
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count()/n;
}
void test() {
    constexpr unsigned seed=3701;
    Terrain server,client;
    check(!WorldImage::supports(server));
    for(auto *t:{&server,&client}) {
        t->populate(true,true,seed,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
        check(WorldImage::supports(*t));
        check(bool(t->stand()));
    }
    const WorldBasis decoder(client);
    auto placements=client.stand();
    check(decoder.stand==placements);
    auto &trees=placements->trees;
    unsigned i=0;
    while(trees.at(i).species!=forest::oak)++i;
    auto id=Harvest::id(seed,trees.at(i));
    Walker w{{-450.5,server.supportHeight(-450.5,34.5)+3.,34.5},0.,-1.47};
    auto hit=server.target(w);
    check(hit && !hit->shaped && hit->region<0);
    client.prepare(w.eye);
    check(client.resident(hit->cell)==hit->kind);
    auto initial=WorldImage::capture(server);
    server.uplands->hollow->suspend(0,true);
    check(!WorldImage::supports(server));
    server.uplands->hollow->suspend(0,false);
    server.excavate(w);
    check(server.world().count()==1);
    server.pump(12000);
    check(server.liquid() && server.liquid()->site()==Terrain::river);
    check(server.timber.shed(server,i));
    for(unsigned j=0;j<Harvest::stump;++j)check(server.chop(i,0));
    for(unsigned j=0;j<9;++j)server.advance();
    check(server.timber.foliage.flying()>0 && server.timber.logs().at(id).angle>0);
    auto image=WorldImage::capture(server);
    auto bytes=image->encode();
    auto external=WorldImage::decode(bytes,decoder);
    check(external->encode()==bytes && !client.world().count() && !client.liquid());
    // The structural projection is never a substitute for a complete save.
    auto headers=WorldImage::capture(server,true)->encode();
    rejected([&]{WorldImage::decode(headers,decoder);});
    rejected([&]{WorldImage::decode(bytes,decoder,true);});
    auto root=WorldImage::decode(headers,decoder,true);
    auto retained=WorldImage::decode(headers,decoder,true,root.get());
    check(retained->sharesTerrain(*root) && retained->encode()==headers);
    auto changed=WorldImage::decode(initial->encode(),decoder,true,root.get());
    check(!changed->sharesTerrain(*root));
    LocalFields all;
    WorldImage::refresh(all,server,true,true);
    check(!all.pages.empty() && all.water && all.litres==12000.);
    auto original=all.pages;
    WorldImage::refresh(all,server,false,true);
    check(original==all.pages);
    check(LocalFields::tile({-.01,0,-64.01})==LocalFields::Tile{-1,-2});
    check(LocalFields::visible({0,0},{-.01,5,64.}) && !LocalFields::visible({0,0},{-65.,5,64.}));
    auto liquid=root->encodeWater(*all.water);
    rejected([&]{initial->decodeWater(liquid);});
    check(root->decodeWater(liquid)->seconds()==all.water->seconds());
    auto [tile,page]=*all.pages.begin();
    auto groups=WorldImage::encodeClouds(page);
    auto replay=root->decodeClouds(groups,tile);
    check(*replay==*page);
    rejected([&]{initial->decodeClouds(groups,tile);});
    rejected([&]{root->decodeClouds(groups,{tile.first+1,tile.second});});
    groups.pop_back();
    rejected([&]{root->decodeClouds(groups,tile);});
    auto duplicate=all;
    duplicate.pages[{99,99}]=replay;
    rejected([&]{root->checkClouds(duplicate);});
    auto angle=server.timber.logs().at(id).angle;
    auto time=server.liquid()->seconds();
    auto clouds=server.timber.foliage.clouds();
    auto first=clouds.front().p;
    server.advance();
    server.pump(0);
    server.replace(w);
    check(!server.liquid() && !server.world().count());
    check(image->encode()==bytes);
    client.follow=true;
    client.landmark=17;
    for(auto &snapshot:{image,external}) {
        snapshot->apply(client);
        check(client.stand()==placements && client.follow && client.landmark==17);
        check(client.world().inventory().volume==1 && client.removed().front()==hit->cell);
        check(client.resident(hit->cell)==Rock::unknown && client.prepare(w.eye).size()==1);
        check(client.resident(hit->cell)==Rock::air);
        check(client.liquid() && client.liquid()->seconds()==time);
        check(client.timber.logs().at(id).angle==angle && client.timber.entries().size()==1);
        check(length(client.timber.foliage.clouds().front().p-first)<1.e-12);
        check(WorldImage::capture(client)->encode()==bytes);
        snapshot->apply(client);
        check(client.prepare(w.eye).empty());
        client.waterDirty=false;
        initial->apply(client);
        check(client.waterDirty && !client.liquid() && client.timber.logs().empty());
        check(client.timber.foliage.clouds().empty() && !client.world().count());
        check(client.prepare(w.eye).size()==1 && client.resident(hit->cell)==hit->kind);
    }
    auto before=WorldImage::capture(client)->encode();
    auto bad=bytes;
    bad.back()^=1;
    rejected([&]{WorldImage::decode(bad,decoder);});
    auto corrupt=[&](size_t offset) {
        records::Writer w{bytes};
        w.data.resize(bytes.size()-4);
        w.data.at(offset)^=1;
        records::seal(w);
        rejected([&]{WorldImage::decode(w.data,decoder);});
    };
    corrupt(4); // valid checksum with different seed
    corrupt(9); // reserved pause bits
    records::Reader structure{bytes};
    structure.take(28);
    structure.take(structure.get());
    check(structure.get()==1);
    corrupt(bytes.size()-structure.rest.size()); // cut no longer matches the parcel
    structure.take(12);
    auto water=structure.take(structure.get());
    check(!water.empty());
    corrupt(size_t(water.data()-bytes.data())+24); // changed site origin
    rejected([&]{WorldImage::decode(records::View(bytes).first(bytes.size()-1),decoder);});
    rejected([&]{WorldImage::decode(save::Bytes(WorldImage::limit+1),decoder);});
    check(WorldImage::capture(client)->encode()==before);
    client.lantern=w.eye;
    check(!WorldImage::supports(client));
    rejected([&]{WorldImage::capture(client);});
    client.lantern.reset();
    image->apply(client);
    auto full=client.checkpoint(w);
    std::cout<<"one cut, river, one moving log, airborne leaves. bytes="<<bytes.size()
             <<" full_save_bytes="<<full.size()
             <<" capture_us="<<averageUs([&]{image=WorldImage::capture(client);})
             <<" encode_us="<<averageUs([&]{bytes=image->encode();})
             <<" decode_us="<<averageUs([&]{external=WorldImage::decode(bytes,decoder);})
             <<" apply_us="<<averageUs([&]{external->apply(client);})
             <<" full_save_us="<<averageUs([&]{full=client.checkpoint(w);})<<"\n";
    server.paused=true;
    server.timber.foliage.turn();
    auto paused=WorldImage::capture(server);
    auto last=WorldImage::decode(paused->encode(),decoder);
    last->apply(client);
    check(client.paused && !client.liquid() && !client.world().count());
    check(client.timber.foliage.wind().x==server.timber.foliage.wind().x);
    server.paused=false;
    for(unsigned j=0;j<1200 && server.timber.foliage.flying();++j)server.advance();
    check(server.timber.foliage.grounded());
    auto resting=WorldImage::capture(server)->encode();
    WorldImage::decode(resting,decoder)->apply(client);
    check(WorldImage::capture(client)->encode()==resting);
    // A checksum alone cannot certify the orientation of grounded litter.
    records::Writer invalid{resting};
    invalid.data.resize(resting.size()-4);
    std::fill(invalid.data.end()-24,invalid.data.end(),0);
    records::seal(invalid);
    rejected([&]{WorldImage::decode(invalid.data,decoder);});
    // Grounded debris stays in source order. Compare each coalesced update
    // with independent full regrouping, including both newly occupied and
    // vacated pages. The old reader must retain its original data.
    WorldImage::Settled cursor;
    LocalFields cached,fresh;
    auto compare=[&] {
        WorldImage::refresh(cached,server,false,true,false,&cursor);
        WorldImage::refresh(fresh,server,false,true);
        check(cached.pages.size()==fresh.pages.size() && cached.clock==fresh.clock);
        for(auto &[key,value]:fresh.pages)check(*value==*cached.pages.at(key));
    };
    compare();
    auto prefix=cursor.size();
    check(prefix>0 && prefix==server.timber.foliage.clouds().size());
    auto parked=cached.pages;
    auto sample=*parked.begin()->second;
    // Choose a remote tree by placement. Its second release can share
    // pages with its own first wave once that one has reached the ground.
    auto j=i+1;
    while(trees.at(j).species!=forest::oak || parked.contains(LocalFields::tile(trees[j].p)))++j;
    check(server.timber.shed(server,j));
    compare();
    check(cursor.size()==prefix);
    check(cached.pages.at(parked.begin()->first)==parked.begin()->second);
    for(unsigned k=0;k<2400 && server.timber.foliage.flying();++k)server.advance();
    compare();
    check(cursor.size()>prefix);
    check(server.timber.shed(server,j));
    compare();
    for(unsigned k=1;k<=120;++k){
        server.advance();
        if(k%11==0)compare();
    }
    check(sample==*parked.begin()->second);
    server.excavate(w);
    server.advance();
    compare();
    check(!cursor.size() || !server.timber.foliage.flying());
    server.replace(w);
    server.advance();
    compare();
    for(unsigned view:{11u,14u}) {
        server.visit(w,view);
        server.pump(12000);
        check(server.liquid() && server.liquid()->site()==(view==11?Terrain::lakes:reach::site));
        server.advance();
        auto active=WorldImage::capture(server)->encode();
        WorldImage::decode(active,decoder)->apply(client);
        check(WorldImage::capture(client)->encode()==active);
        server.pump(0);
        check(!server.liquid());
    }
    check(server.uplands->pump(0,100));
    check(!WorldImage::supports(server));
}
}
int main() {
    try {test();}
    catch(const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
}
