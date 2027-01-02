#include "room_layout.hpp"
#include "bounds_query.hpp"
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <source_location>

#include "ordinary_allocations.inl"

namespace {
using namespace clearing;
using namespace clearing::shared;
using M=MaterialScene;
using Bay=AuthoredScene;
using Clock=std::chrono::steady_clock;
namespace fs=std::filesystem;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("material scene failed on line "+std::to_string(loc.line()));
}
void close(double a,double b,std::source_location loc=std::source_location::current()) {
    if(std::abs(a-b)>1e-10*(1+std::abs(b))) {
        std::cerr<<"actual "<<a<<" expected "<<b<<'\n';
        check(false,loc);
    }
}
void rejects(auto op,std::source_location loc=std::source_location::current()) {
    try {op();} catch(const std::exception &) {return;}
    check(false,loc);
}
M::Plan stoves() {return {{801,3,3.65,-3.75,1},{802,3,3.65,-1.80,3}};}
Walker yard() {
    auto d=Vec{.05,.42,7.44};
    return {M::origin+Vec{-.1,1.46,-7.94},std::atan2(d.x,d.z),std::atan2(d.y,std::hypot(d.x,d.z))};
}
save::Bytes wire(const M::View &v) {
    records::Writer out;
    M::writeView(out,v);
    return out.data;
}
void unchanged(const M &scene) {
    auto bytes=scene.checkpoint();
    for(auto player:{1,2}) {
        auto v=scene.view(player);
        auto data=wire(v);
        records::Reader r{data};
        auto next=M::readView(r);
        check(r.rest.empty());
        check(next==v);
    }
    check(scene.checkpoint()==bytes);
    auto rebuilt=M::restore(bytes);
    check(rebuilt.checkpoint()==bytes);
}
void admission() {
    auto plan=M::defaults();
    check(plan.size()>=2 && M::library().definitions.size()>=4);
    auto path=fs::temp_directory_path()/("material-check-"+std::to_string(std::random_device{}())+".plan");
    M::savePlan(path,plan);
    check(M::readPlan(path)==plan);
    auto invalid=plan;
    invalid[1]=invalid[0];
    rejects([&]{M::savePlan(path,invalid);});
    check(M::readPlan(path)==plan);
    auto orchard=RoomLayout::read(Bay::folder()/"pottery.plan");
    check(orchard.props.size()==16 && orchard.project().items.size()==16);
    check(orchard.props[14].def==RoomLayout::find("pinched.mvx"));
    auto room=RoomLayout::read(Bay::folder()/"porch.plan");
    room.write(path);
    check(RoomLayout::read(path).props==room.props && room.props.size()==11);
    auto original=room.project();
    check(room.props[1].id!=room.props[2].id && room.props[1].def==room.props[2].def);
    close(original.items[3].pose.bounds.lo.y,90./128);
    auto edit=room;
    ++edit.props[1].x;
    auto moved=edit.project();
    check(moved.items[1]!=original.items[1] && moved.items[2]==original.items[2]);
    edit.props[3].def=RoomLayout::find("parts/bowl.mvx");
    check(edit.project().items[3]!=original.items[3]);
    auto reject=[&](auto modify){
        auto draft=room;
        modify(draft.props);
        rejects([&]{draft.write(path);});
        check(RoomLayout::read(path).props==room.props);
    };
    reject([](auto &p){p[2].z=p[1].z;});
    reject([](auto &p){p[4].support=0;});
    reject([](auto &p){p[3].support=2;});
    reject([](auto &p){p[3].x=-20;});
    reject([](auto &p){p[2].id=1;});
    reject([](auto &p){p.erase(p.begin());});
    reject([](auto &p){p.back().x=150;});
    std::cout<<"Porch 11 instances, two seats, independent edit and replacement, 7 rejected drafts retained save\n";
    fs::remove(path);
    invalid[1].id++;
    rejects([&]{M::validate(invalid);}); // physical overlap despite fresh ID
    auto unknown=unsigned(M::library().definitions.size());
    for(auto bad:std::vector<M::Placement>{{0,0,3.5,-2,0},{1,unknown,3.5,-2,1},{1,0,3.5,-2,4},
            {1,0,2,-2,1},{1,3,3.5,-2,0},{1,1,3.5,NAN,0}})
        rejects([&]{M::validate({bad});});
    // Repeat the editor's translated, quarter-turned placements. The
    // authored centre and the derived native pivot differ on many cells.
    for(unsigned d=0;d<M::library().definitions.size();++d)for(unsigned turn=0;turn<4;++turn) {
        if(d==3 && turn%2==0)continue;
        auto size=M::library().definitions[d].local;
        if((size.hi-size.lo)[turn%2?2:0]>1.55) {
            rejects([&]{M::validate({{41,d,3.65,-2.7,turn}});});
            continue;
        }
        for(unsigned j=0;j<14;++j) {
            double x=3.35+j*.05;
            auto box=M::library().definitions[d].local;
            double width=(box.hi-box.lo)[turn%2?2:0];
            if(x-width*.5<2.90 || x+width*.5>4.45){
                rejects([&]{M::validate({{41,d,x,-2.95,turn}});});
                continue;
            }
            M shifted({{41,d,x,-2.95,turn}});
            unchanged(shifted);
            auto at=shifted.approach(0);
            auto hit=M::target(shifted.view(1),at);
            check(hit && hit->id==41 && hit->definition==d);
        }
    }
    check(RoomLayout::read(Bay::folder()/"home.plan").project().items.size()==8);
    M scene(plan);
    check(!scene.active() && scene.revision()==0);
    auto first=scene.checkpoint();
    for(unsigned i=0;i<3000;++i)scene.advance();
    check(first==scene.checkpoint());
    unchanged(scene);
    // Actual authority checks against the installed pad and structure.
    Terrain terrain;
    terrain.populate(true,true,3701,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    RiverWorkshop shop(terrain);
    check(shop.available() && shop.approach(RiverWorkshop::Visit::yard).eye==yard().eye);
    auto workshop=shop.view(yard().eye,1);
    auto parts=workshopParts(workshop);
    check(workshop.visible && !parts.empty());
    auto roomItems=RoomLayout::read(Bay::folder()/"home.plan").project();
    for(auto &item:roomItems.items)for(auto &part:parts)
        if(part.id!=8000 && part.color>>24!=6 && overlaps(item.pose.bounds,part.bounds)){
            std::cout<<"home overlap "<<item.pose.id<<" "<<part.bounds.lo.x<<" "<<part.bounds.lo.z<<"\n";
            check(false);
        }
    for(auto layout:{plan,stoves(),M::readPlan(Bay::folder()/"compare.plan"),M::readPlan(Bay::folder()/"forms.plan"),
                     M::readPlan(Bay::folder()/"finishes.plan"),M::readPlan(Bay::folder()/"shaping.plan"),
                     M::readPlan(Bay::folder()/"linen.plan"),M::readPlan(Bay::folder()/"quarry.plan"),M::readPlan(Bay::folder()/"furniture.plan"),M::readPlan(Bay::folder()/"patio.plan")}) {
        M pieces(layout);
        for(unsigned k=0;k<layout.size();++k) {
            auto view=pieces.view(1);
            auto &item=view.items[k];
            auto w=pieces.approach(k);
            auto hit=M::target(view,w);
            check(hit && hit->id==layout[k].id);
            auto probe=w.eye+w.forward()*(hit->distance+1e-6);
            check(!shop.blocks(w.eye,probe) && !pieces.blocks(w.eye,w.eye));
            check(pieces.blocks(w.eye,probe));
            auto b=M::support(item);
            b.hi.y=item.pose.bounds.hi.y;
            for(auto &part:parts)if(part.id!=8000 && part.color>>24!=6)
                check(!overlaps(b,part.bounds));
            std::cout<<"id "<<item.pose.id<<" kg "<<item.kg<<" material "<<(hit->word&4095)
                     <<" reach "<<hit->distance<<" m\n";
        }
        for(auto site:{RiverWorkshop::Visit::yard,RiverWorkshop::Visit::stove,RiverWorkshop::Visit::west,
                       RiverWorkshop::Visit::east,RiverWorkshop::Visit::cistern}) {
            auto pose=shop.approach(site);
            check(!pieces.blocks(pose.eye,pose.eye));
        }
    }
}
void cycle(const M::Plan &plan) {
    check(RoomLayout::read(Bay::folder()/"home.plan").project().items.size()==8);
    M scene(plan);
    auto before=scene.view(1),witness=scene.view(2);
    auto &piece=before.items.front();
    auto &other=before.items.at(1);
    auto &def=M::library().definitions[piece.pose.definition];
    auto object=M::acquire(piece.pose.definition);
    auto initial=scene.remaining(0);
    auto bytes=authored::serialize((*object));
    auto w=scene.approach(0);
    auto hit=M::target(before,w);
    check(hit && hit->id==piece.pose.id);
    auto test=w.eye+w.forward()*(hit->distance+1e-6);
    check(scene.blocks(w.eye,test));
    check(!scene.cut(0,w,piece.pose.id) && !scene.cut(1,w,other.pose.id));
    check(!scene.cut(1,yard(),piece.pose.id));
    check(scene.cut(1,w,piece.pose.id));
    check(!scene.blocks(w.eye,test));
    auto cut=scene.view(1);
    check(cut.carrying && !cut.waiting && !scene.view(2).carrying && cut.parcelKg>0);
    check(cut.items[0].cuts.size()==1 && cut.items[1]==other && witness==before);
    check(authored::serialize((*object))==bytes);
    close(cut.items.front().kg+cut.parcelKg,piece.kg);
    // Independent full recount from native cells outside the aligned cube.
    auto key=cut.items[0].cuts[0];
    std::vector<double> live((*object).palette.size()),removed(live.size());
    auto pitch=1./(*object).scale;
    (*object).each([&](auto k,unsigned word) {
        bool out=false;
        for(int i=0;i<3;++i)out|=k[i]<key[i] || k[i]>=key[i]+8;
        (out?live:removed)[word&4095]+=Bay::fraction(word)*pitch*pitch*pitch;
    });
    double mass=0,chip=0;
    for(unsigned i=1;i<live.size();++i)if(live[i]+removed[i]>0) {
        double density=M::density(M::binding(piece.pose.definition,i));
        mass+=live[i]*density;
        chip+=removed[i]*density;
    }
    close(mass,cut.items.front().kg);close(chip,cut.parcelKg);
    check(!scene.cut(2,w,piece.pose.id) && !scene.deliver(2,yard()) && !scene.deliver(1,w));
    unchanged(scene);
    auto carried=scene.checkpoint();
    auto restored=M::restore(carried);
    check(restored.view(1).waiting && !restored.view(1).carrying && !restored.deliver(1,yard()));
    scene.leave(2);check(scene.view(1).carrying);
    scene.leave(1);
    check(scene.view(2).waiting && !scene.collect(2,yard()));
    check(scene.collect(2,scene.approach(0)) && !scene.collect(1,w));
    check(scene.deliver(2,yard()) && !scene.deliver(2,yard()));
    close(scene.delivered().kg(),chip);
    check(!scene.view(2).source && !scene.outstanding().kg());
    unchanged(scene);
    auto at=scene.approach(0);
    auto &id=piece.pose.id;
    Vec occupied=piece.pose.origin+M::origin+(def.local.lo+def.local.hi)*.5;
    check(!scene.release(at,id,{&occupied,1}));
    check(scene.release(at,id,{}) && !scene.release(at,id,{}) && !scene.cut(1,at,id));
    check(scene.active());
    unsigned ticks=0;
    auto prior=scene.checkpoint();
    while(scene.active()) {
        check(ticks<24);
        scene.advance();++ticks;
        auto now=scene.view(1);
        auto &p=now.items.front();
        check(now.items[1]==other && p.cuts==cut.items.front().cuts);
        auto t=ticks*World::step;
        close(p.pose.bounds.lo.y,std::max(0.,M::height-.5*9.81*t*t));
        close(p.lossJ+.5*mass*p.speed*p.speed+mass*9.81*p.pose.bounds.lo.y,mass*9.81*M::height);
        auto cold=M::restore(prior);
        cold.advance();
        check(cold.checkpoint()==scene.checkpoint());
        prior=scene.checkpoint();
        unchanged(scene);
    }
    check(ticks==22);
    for(unsigned i=0;i<2000;++i)scene.advance();
    check(scene.checkpoint()==prior && scene.view(1).items[0].lossJ>0);
    // A new cut after landing must not recalculate the first impact's mass.
    auto loss=scene.view(1).items[0].lossJ;
    auto landed=scene.approach(0);
    check(scene.cut(1,landed,id) && scene.deliver(1,yard()));
    unchanged(scene);
    close(scene.view(1).items[0].lossJ,loss);
    for(unsigned i=0;i<initial.cubicMetres.size();++i)
        close(initial.cubicMetres[i],scene.remaining(0).cubicMetres[i]+scene.delivered().cubicMetres[i]);
    std::cout<<"cut "<<id<<" parcel "<<chip<<" kg remaining "<<mass<<" kg settled after "<<ticks
             <<" ticks loss "<<loss<<" J stored after two deliveries "<<scene.delivered().kg()<<" kg\n";
    // Correct outer checksum with false binding, claim, cut, pose, mass or deposit.
    for(auto offset:{4,16,20,35,52,67,75,84,88,103,111,119,120,126,int(carried.size()-5)}) {
        auto corrupt=carried;
        corrupt.at(offset)^=0x40;
        corrupt.resize(corrupt.size()-4);
        records::Writer replacement{corrupt};
        records::seal(replacement);
        rejects([&]{M::restore(replacement.data);});
    }
}
void repeated() {
    M scene(stoves());
    auto before=scene.checkpoint();
    auto aim=scene.approach(0);
    unsigned failures=0;
    for(unsigned fail=0;fail<32;++fail) {
        bool accepted=false;
        requests::start(fail);
        try {accepted=scene.cut(1,aim,801);}
        catch(const std::bad_alloc &) {++failures;}
        requests::stop();
        if(accepted)break;
        check(scene.checkpoint()==before);
    }
    check(failures && scene.deliver(1,yard()));
    auto initial=M(stoves()).view(1);
    double total=initial.items[0].kg+initial.items[1].kg;
    for(unsigned j=1;j<2*M::maxCuts;++j) {
        unsigned index=j%2;
        auto prior=scene.view(1);
        auto camera=scene.approach(index);
        check(scene.cut(1,camera,801+index));
        auto edited=scene.view(1);
        check(edited.items[1-index]==prior.items[1-index] && edited.source==801+index);
        check(scene.deliver(1,yard()));
        close(total,scene.remaining(0).kg()+scene.remaining(1).kg()+scene.delivered().kg());
        unchanged(scene);
    }
    auto full=scene.checkpoint();
    check(!scene.cut(1,scene.approach(0),801) && scene.checkpoint()==full);
    // Exercise both moving participants in one advance. A fall does not
    // allocate, clone either definition or rebuild its removal list.
    for(unsigned i:{0,1})check(scene.release(scene.approach(i),801+i,{}));
    requests::start();
    while(scene.active())scene.advance();
    requests::stop();
    check(!requests::count);
    unchanged(scene);
    std::cout<<"allocation failure positions "<<failures<<" pair retained cuts "<<2*M::maxCuts
             <<" paired fall allocation requests "<<requests::count<<"\n";
}

void profile() {
    std::cout<<"case,samples,p50_us,p95_us,p99_us,max_us,mean_requests,mean_requested_bytes\n";
    auto bench=[](const char *name,int n,auto setup,auto operation) {
        std::vector<double> times;
        times.reserve(n);
        size_t calls=0,bytes=0;
        for(int i=0;i<n;++i) {
            setup();
            requests::start();
            auto start=Clock::now();
            operation();
            auto end=Clock::now();
            requests::stop();
            times.push_back(std::chrono::duration<double,std::micro>(end-start).count());
            calls+=requests::count;bytes+=requests::bytes;
        }
        std::sort(times.begin(),times.end());
        std::cout<<name<<','<<n<<','<<times[n/2]<<','<<times[n*95/100]<<','<<times[n*99/100]<<','
                 <<times.back()<<','<<double(calls)/n<<','<<double(bytes)/n<<'\n';
    };
    auto both=stoves();
    M::Plan single{both[0]};
    M clean(both),edit=clean;
    auto w=clean.approach(0);
    auto pinned=M::acquire(3);
    auto &source=*pinned;
    auto noop=[]{};
    // Start both cut samples from pristine vector capacities. Reusing
    // the last edited owner's allocation would hide the first cut cost.
    auto setup=[&]{edit=M(both);};
    bench("place_one",1024,noop,[&]{M m(single);check(!m.active());});
    bench("place_pair",1024,noop,[&]{M m(both);check(!m.active());});
    bench("cut_shared_pair",1024,setup,[&]{check(edit.cut(1,w,801));});
    // Apply the same accepted edit and additionally detach a complete
    // writable geometry copy. Compare its cells with the sparse scene.
    auto accepted=edit.view(1);
    auto key=accepted.items[0].cuts[0];
    auto apply=[&](authored::Object &copy) {
        for(int x=0;x<8;++x)for(int y=0;y<8;++y)for(int z=0;z<8;++z)
            copy.put({key[0]+x,key[1]+y,key[2]+z},0);
    };
    bench("cut_pair_plus_full_copy",80,setup,[&]{
        check(edit.cut(1,w,801));
        auto copy=source;
        apply(copy);
        check(copy.cells<source.cells);
    });
    auto detached=source;
    apply(detached);
    for(int i=-50;i<=50;++i) {
        auto p=w;p.yaw+=.005*i;
        auto a=M::target(accepted,p);
        auto b=Bay::probe(accepted.items[0].pose,detached,{},p.eye-M::origin,p.forward(),4.5);
        if(!a || a->id!=801)check(!b);
        else check(b && a->cell==b->cell && a->word==b->word && a->distance==b->distance);
    }
    auto live=wire(accepted);
    auto saved=edit.checkpoint();
    bench("edited_pair_view_and_encode",1024,noop,[&]{check(wire(edit.view(1))==live);});
    bench("edited_pair_checked_decode",512,noop,[&] {
        records::Reader r{live};check(M::readView(r)==accepted && r.rest.empty());
    });
    bench("edited_pair_checkpoint",1024,noop,[&]{check(edit.checkpoint()==saved);});
    bench("edited_pair_restore",512,noop,[&]{check(M::restore(saved).revision()==1);});
    bench("resting_pair",8192,noop,[&]{edit.advance();});
    for(unsigned i:{0,1})check(edit.release(edit.approach(i),801+i,{}));
    auto released=edit;
    bench("pair_22_steps_to_contact",512,[&]{edit=released;},[&]{
        while(edit.active())edit.advance();
    });
    std::cerr<<"Raw cell bytes "<<source.chunks.size()*sizeof(mvx::Block)
             <<", checkpoint before/after "<<clean.checkpoint().size()<<"/"<<saved.size()
             <<", view before/after "<<wire(clean.view(1)).size()<<"/"<<live.size()<<"\n";
}
void catalogueCheck(unsigned expected){
    auto begin=Clock::now();
    auto &entries=M::library().definitions;
    check(entries.size()==expected && expected>64 && M::resident()==0);
    unsigned last=expected-1;
    size_t chunks=0;
    for(auto &d:entries)chunks+=d.chunks;
    std::cout<<"registered "<<entries.size()<<" source chunks "<<chunks<<" resident "<<M::resident()
             <<" validation ms "<<std::chrono::duration<double,std::milli>(Clock::now()-begin).count()<<"\n";
    {
        auto path=fs::temp_directory_path()/("extended-"+std::to_string(std::random_device{}())+".plan");
        M::Plan plan{{601,last,3.65,-3,0},{602,last,3.65,-2,1}};
        M::savePlan(path,plan);
        check(M::readPlan(path)==plan && M::resident()==0);
        fs::remove(path);
        M two(plan);
        auto view=two.view(1);
        check(view.items.size()==2 && view.items.back().pose.definition==last && M::resident()==1);
        unchanged(two);
        auto a=M::acquire(last),b=M::acquire(last);
        check(a==b && M::resident()==1);
        auto first=M::acquire(0);
        check(first!=a && M::resident()==2);
        std::cout<<entries.back().file<<" index "<<last<<" two owners one pinned model, second definition resident "<<M::resident()<<"\n";
        rejects([&]{M::acquire(expected);});
        auto bad=plan;
        bad.resize(7);
        rejects([&]{M::validate(bad);});
        check(M::resident()==2);
    }
    check(M::resident()==0);
    std::cout<<"after release resident "<<M::resident()<<"\n";
}
}
int main(int argc,char **argv) try {
    if(argc==3 && std::string_view(argv[1])=="--catalogue"){catalogueCheck(unsigned(std::stoul(argv[2])));return 0;}
    std::cout<<std::setprecision(12);
    if(argc==2 && std::string_view(argv[1])=="--profile"){profile();return 0;}
    admission();
    cycle(M::defaults());
    cycle(M::readPlan(Bay::folder()/"c3i.plan"));
    cycle(stoves());
    auto linens=M::readPlan(Bay::folder()/"linen.plan");
    M cotton(linens);
    check(cotton.cut(1,cotton.approach(0),linens.front().id));
    check(cotton.outstanding().cubicMetres[unsigned(M::Material::cloth)]>0 && cotton.checkpoint().at(3)=='3');
    unchanged(cotton);
    check(cotton.deliver(1,yard()));
    unchanged(cotton);
    auto quarry=M::readPlan(Bay::folder()/"quarry.plan");
    M pieces(quarry);
    check(pieces.checkpoint().at(3)=='1');
    for(unsigned i=0;i<quarry.size();++i){
        auto before=pieces.remaining(i);
        auto eye=pieces.approach(i);
        check(pieces.cut(1,eye,quarry[i].id));
        check(pieces.outstanding().kg()>0);
        for(unsigned j=0;j<before.cubicMetres.size();++j)
            close(before.cubicMetres[j],pieces.remaining(i).cubicMetres[j]+pieces.outstanding().cubicMetres[j]);
        unchanged(pieces);
        check(pieces.deliver(1,yard()));
        unchanged(pieces);
    }
    check(pieces.checkpoint().at(3)=='2');
    auto damaged=pieces.checkpoint();
    damaged.resize(damaged.size()-1);
    rejects([&]{M::restore(damaged);});
    check(pieces.delivered().cubicMetres[unsigned(M::Material::granite)]>0);
    check(pieces.delivered().cubicMetres[unsigned(M::Material::basalt)]>0);
    // Apply the same physical request to each finish at the very same pose.
    // All three must hit and debit exactly the same occupied material.
    auto variants=M::readPlan(Bay::folder()/"finishes.plan");
    check(variants.size()==3);
    std::optional<Bay::Hit> reference;
    double initial=0,parcel=0;
    for(auto &variant:variants) {
        auto d=variant.definition;
        M::Plan pair{{901,d,3.65,-3.8,1},{902,d,3.65,-2.,1}};
        M scene(pair);
        auto eye=scene.approach(0);
        auto before=scene.view(1);
        auto h=M::target(before,eye);
        check(h && scene.cut(1,eye,901));
        auto after=scene.view(1);
        if(!reference) {
            reference=h;initial=before.items[0].kg;parcel=after.parcelKg;
        }
        check(h->cell==reference->cell && h->word==reference->word &&
              h->distance==reference->distance && initial==before.items[0].kg &&
              parcel==after.parcelKg && before.items[1]==after.items[1]);
        unchanged(scene);
        std::cout<<"finish "<<variant.id<<" kg "<<initial<<" parcel "<<parcel<<" distance "<<h->distance<<"\n";
    }
    repeated();
    return 0;
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
