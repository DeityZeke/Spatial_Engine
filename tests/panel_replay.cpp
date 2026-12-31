#include "draft_site.hpp"
#include "air_panels.hpp"
#include "terrain.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
void check(bool ok,std::source_location l=std::source_location::current()) {
    if(!ok)throw std::runtime_error("panel_replay.cpp "+std::to_string(l.line()));
}
// Ground and the undisturbed exterior air own the siting and inflow.
// AirLab consumes only the measured horizontal component of this wind.
struct Deck {
    Vec base;
    double positive{},negative{};
    explicit Deck(const Terrain &t) {
        int y=-512;
        for(int i=-259;i<-253;++i)for(int k=1266;k<1272;++k)
            y=std::max(y,int(t.world().surface(i,k)));
        base={-259,double(y),1266};
        bool support=false;
        for(int i=0;i<6;++i)for(int k=0;k<6;++k){
            Vec column=base+Vec{i+.5,0,k+.5};
            support|=Geology::solid(t.materialAt(column-Vec{0,.5,0}));
            for(int j=0;j<6;++j)check(t.materialAt(column+Vec{0,j+.5,0})==Rock::air);
        }
        check(support);
        TerrainAir flow(t.world(),{base-Vec{7,8,7},base+Vec{13,10,13}});
        for(int sign:{1,-1}){
            flow.setWind({.5*sign,0,0});
            for(int i=0;i<1500;++i)flow.advance();
            auto p=base+Vec{sign>0?.5:5.5,.5,3.5};
            auto v=flow.velocity(p);
            check(v && v->x*sign>.05 && std::abs(v->x)<=1);
            (sign>0?positive:negative)=v->x;
            auto resumed=TerrainAir::restore(flow.checkpoint(t.world()),t.world());
            check(resumed.velocity(p)==v);
        }
        std::cout<<"deck y "<<y<<" local wind "<<positive<<"/"<<negative<<"\n";
    }
};
struct Ledger {
    double used{},o2{},gas{},panels{},out{},exportO2{},sootOut{};
};
// Dry bundle only. Reconstruct energy, soot and oxygen directly from
// remaining fuel and material fields, independently of the LabAir audit.
Ledger audit(const DraftSite &s) {
    auto &lab=*s.extra;
    auto &gas=lab.gas;
    auto inv=gas.air().inventory();
    check(lab.wood.selected==0 && s.air.ticks==gas.ticks());
    double delivered=.5*16.8e6*.6-lab.fire().fuel;
    auto out=lab.exports;
    Ledger l{delivered/(16.8e6*.6),gas.deficit()*FuelCharge::oxygenKgPerM3,inv.joules,0,
             out.joules,-out.oxygen*FuelCharge::oxygenKgPerM3,out.smoke};
    for(auto &slot:lab.solids.slots()){
        double e=0;
        for(auto &r:slot.owner->solid().body.field().regions)e+=r.value.joules;
        check(std::abs(e+slot.owner->budget().exported)<1.e-7);
        l.panels+=e;
    }
    check(std::abs(l.panels+l.gas+l.out-delivered)<1.e-4);
    check(std::abs(l.o2+l.exportO2-l.used*1.244)<1.e-9);
    check(std::abs(inv.smoke+l.sootOut-l.used*2.10)<1.e-9);
    return l;
}
void run(DraftSite &s,int n){
    for(int i=0;i<n;++i){s.step();audit(s);}
}
using Profile=std::array<double,3>;
Profile skins(const MaterialAssembly &m){
    auto layers=m.solid().body.field().regions;
    check(layers.size()==3);
    Profile a{};
    for(int i=0;i<3;++i)a[i]=layers[i].value.joules/layers[i].value.capacity;
    return a;
}
// Add a separate slim timber beam to the live experimental state.
// Its parked stock travels with the existing panel inventory. This
// branch has one extra owner and never writes a 36-slot lab archive.
void beam(const DraftSite &s,const Deck &deck) {
    constexpr Box shape{{1,1,-1./32},{3,1.25,1./32}};
    constexpr DomainId beamId=1001;
    auto air=s.extra->gas;
    air.enable(0,false);
    auto member=std::make_shared<MaterialAssembly>(SolidGeometry::boxes,beamId,Rigid{{0,0,1}},
        std::vector<ThermalMaterial>{{shape,600,1600,.15,12}},12);
    member->layers(2,1./128);
    constexpr double input=40.*.5*600*1600/128;
    member->advance(beamId,{AirField::dt,input/AirField::dt,{{1,1,3./128},{3,1.25,4./128}}});
    auto stock=s.extra->solids;
    auto layout=s.trial->policy.panels;
    double before=air.air().inventory().joules+stock.stored()+input,out=0;
    auto install=[&](SolidOwner owner,bool live) {
        auto slots=stock.slots();
        std::vector<AirMaterials::Slot> next(slots.begin(),slots.begin()+DraftSite::stock);
        next.push_back({owner,live});
        auto scene=s.panelGeometry(s.trial->style);
        if(live){
            auto offset=owner->solid().body.pose().origin;
            (s.trial->style==Style::grid?gridBox:meshBox)(scene,{shape.lo+offset,shape.hi+offset},beamId,0);
        }
        layout=IndependentAir::panels(6,6,scene);
        stock=AirMaterials(layout,std::move(next));
    };
    auto exchange=[&](double wind) {
        auto step=air.advance(wind,layout,&stock);
        check(!step.used.fuelKg);
        out+=step.air.exported.joules;
        check(std::abs(air.air().inventory().joules+stock.stored()+out-before)<1.e-5);
    };
    install(member,true);
    for(int i=0;i<10;++i)exchange(deck.positive);
    auto hot=stock.slots().back().owner;
    auto layers=skins(*hot);
    check(layers[2]>35 && layers[0]<.1 && hot->budget().stored<input);
    double old=air.air().flux({2,1.25,1.25},0);
    auto stale=layout;
    install(hot,false);
    auto prior=air.checkpoint(CombustionAir::History::pressure);
    try {air.advance(deck.negative,stale,&stock);check(false);}
    catch(const std::invalid_argument &){}
    check(air.checkpoint(CombustionAir::History::pressure)==prior && stock.slots().back().owner==hot);
    for(int i=0;i<20;++i)exchange(deck.negative);
    check(stock.slots().back().owner==hot && skins(*hot)==layers);
    auto data=MaterialCheckpoint{*hot,air.ticks(),{}}.encode();
    auto saved=MaterialCheckpoint::decode(data);
    check(saved.ticks==air.ticks());
    auto moved=std::make_shared<MaterialAssembly>(std::move(saved.material));
    moved->place(beamId,{{0,0,5}});
    check(skins(*moved)==layers && moved->budget().stored==hot->budget().stored);
    install(moved,true);
    for(int i=0;i<10;++i)exchange(deck.negative);
    double now=air.air().flux({2,1.25,5.25},0);
    double transfer=hot->budget().stored-stock.slots().back().owner->budget().stored;
    std::cout<<"beam front K "<<layers[2]<<" in new flow J "<<transfer<<" local X m3/s "<<old<<" -> "<<now<<"\n";
    check(transfer>0 && old>0 && now<0);
}
void park(DraftSite s,double reverse){
    int id=s.occupant(s.target());
    check(id>=0 && s.material(id)==0);
    std::array<Profile,3> initial;
    auto name=s.panel(id).highWater();
    for(int i=0;i<3;++i){
        s.view=AirView(i);
        initial[i]=skins(s.panel(id));
        auto a=initial[i];
        std::cout<<" skin dK "<<a[0]<<" "<<a[1]<<" "<<a[2]<<"\n";
        check(std::abs(a[0]-a[2])>1.e-6 && s.panel(id).budget().stored>0);
    }
    check(s.toggle() && s.held==id && s.occupant(s.target())==-1);
    auto checkpoint=s.checkpoint();
    s.restore(checkpoint);
    check(s.checkpoint()==checkpoint);
    s.setWind(reverse);
    run(s,12);
    for(int i=0;i<3;++i){
        s.view=AirView(i);
        check(skins(s.panel(id))==initial[i]);
    }
    auto held=s.panel(id).budget().stored;
    --s.cursor[0];
    check(s.toggle() && s.occupant(s.target())==id && s.held==-1);
    for(int i=0;i<3;++i){
        s.view=AirView(i);
        check(skins(s.panel(id))==initial[i] && s.panel(id).highWater()==name);
    }
    run(s,12);
    std::cout<<"reinstalled panel J "<<held<<" -> "<<s.panel(id).budget().stored<<"\n";
    check(s.panel(id).budget().stored!=held && s.air.wind==reverse);
}
void restart(DraftSite s,double wind) {
    s.view=AirView::experimental;
    check(s.slide(0));
    run(s,18);
    auto sealed=audit(s);
    check(s.fire().on && sealed.o2>0 && sealed.panels>0 && s.selected(s.faces()).tiles.empty());
    check(s.toggleFire() && !s.fire().on);
    run(s,8);
    check(audit(s).used==sealed.used);
    s.arrange(8); // uncap the shaft as well as opening the low shutter
    check(s.slide(64));
    s.setWind(wind);
    run(s,80);
    auto open=audit(s);
    check(open.used==sealed.used && open.o2<sealed.o2);
    auto copy=s;
    auto snapshot=s.checkpoint();
    s.restore(snapshot);
    check(s.checkpoint()==snapshot);
    for(auto p:{&s,&copy}){
        check(p->toggleFire());
        run(*p,24);
    }
    check(s.checkpoint()==copy.checkpoint());
    auto again=audit(s);
    std::cout<<" oxygen deficit kg "<<sealed.o2<<" -> "<<open.o2<<" -> "<<again.o2
             <<" used kg "<<again.used<<" J gas/panels/exports "<<again.gas<<" "<<again.panels
             <<" "<<again.out<<" O2 exported kg "<<again.exportO2<<" soot exported g "<<again.sootOut<<"\n";
    check(s.fire().on && again.used>open.used && again.out>0 && again.exportO2>0 && again.sootOut>0);
}
// Read all four actual oriented faces at the shutter, including the
// covered row. Compare the two directions before any cancellation.
struct Flow {double in{},out{},low{},high{};};
Flow scan(const DraftSite &s,int travel){
    check(s.target()==DraftSite::plane(2,0,3,0) && s.experimental());
    auto selected=s.selected(s.faces());
    double area=0,in=0,out=0;
    for(auto &f:selected.tiles){
        area+=f.area;
        if(f.rate>0)in+=f.rate;
        else out-=f.rate;
        auto exposed=s.air.sheets.at(s.occupant(s.target())).exposed();
        check(exposed && !exposed->contains(f.centre));
    }
    Flow q;
    for(double y:{.25,.75})for(double z:{3.25,3.75}){
        double r=s.extra->gas.air().flux({2,y,z},0);
        if(r>0)q.in+=r;
        else q.out-=r;
        (y<.5?q.low:q.high)+=r;
        if(std::abs(travel)<=32 && ((y<.5)==(travel<0)))check(!r);
    }
    check(area==std::abs(travel)/64. && q.in==in && q.out==out);
    check(std::abs(q.low-selected.low)+std::abs(q.high-selected.high)<1.e-10);
    return q;
}
Flow slit(DraftSite s,int travel,bool warm=true){
    s.view=AirView::experimental;
    check(s.toggleFire() && !s.fire().on);
    s.setWind(0);
    check(s.slide(travel) && s.faces().empty());
    auto used=audit(s).used;
    Flow q;
    for(int i=0;i<20;++i){
        s.step();
        check(audit(s).used==used);
        q=scan(s,travel);
        if(warm){
            check(std::min(q.in,q.out)>1.e-7 && std::abs(q.in-q.out)<1.e-8);
            if(std::abs(travel)>32)check(q.low>0 && q.high<0);
        }else check(!q.in && !q.out);
    }
    std::cout<<"shutter "<<travel<<" 1 s +/- "<<q.in<<" "<<q.out<<" low/high "<<q.low<<" "<<q.high<<"\n";
    return q;
}
double capacity(const DraftSite &s) {
    double total=0;
    for(auto &slot:s.extra->solids.slots())if(slot.installed)
        for(auto &r:slot.owner->solid().body.field().regions)total+=r.value.capacity;
    return total;
}
void sameGeometry(const DraftSite &a,const DraftSite &b) {
    for(int i=0;i<DraftSite::stock;++i)check(a.air.sheets[i].exposed()==b.air.sheets[i].exposed());
    auto tiles=[](auto &s){return panelTiles(*s.trial->policy.panels,{6,6,6});};
    check(std::ranges::equal(tiles(a),tiles(b)));
}
void charge(DraftSite &s,const Deck &deck){
    s.setWind(deck.positive);
    check(s.slide(64));
    run(s,36);
    check(s.slide(0));
    run(s,140);
}
// Separate the residual heat in the stock from the much hotter gas.
// This control starts ambient, at rest, with no fuel or pressure history.
double residual(DraftSite s){
    check(s.slide(1));
    auto stock=s.extra->solids;
    double prior=stock.stored(),out=0;
    CombustionAir air(6,6,LabAir::bounds);
    for(int i=0;i<40;++i){
        auto step=air.advance(0,s.trial->policy.panels,&stock);
        out+=step.air.exported.joules;
        check(std::abs(prior-stock.stored()-out-air.air().inventory().joules)<1.e-6);
    }
    auto q=air.air().flux({2,.25,3.25},0),r=air.air().flux({2,.25,3.75},0);
    std::cout<<"ambient receiver J "<<air.air().inventory().joules<<" slit "<<q<<"/"<<r<<"\n";
    check(prior>stock.stored() && q*r<0 && std::abs(q+r)<.001*std::abs(q));
    return std::abs(q);
}
void contrast(Style style,const Deck &deck) {
    DraftSite a(true,style,LabModels::all),b(true,style,LabModels::all);
    a.arrange(9);b.arrange(9);
    check(a.setMaterial(-1,2) && b.setMaterial(-1,4));
    sameGeometry(a,b);
    slit(a,1,false);
    charge(a,deck);charge(b,deck);
    sameGeometry(a,b);
    auto ca=capacity(a),cb=capacity(b);
    check(ca>40*cb && audit(a).used==audit(b).used);
    std::cout<<"copper/insulation J/K "<<ca<<"/"<<cb<<" J "<<audit(a).panels<<"/"<<audit(b).panels<<"\n";
    auto x=slit(a,1),y=slit(b,1);
    check(std::abs(x.in-y.in)>1.e-8);
    auto caFlow=residual(a),cbFlow=residual(b);
    check(caFlow>1.e-11 && cbFlow>10*caFlow);
}
void trial(Style style,const save::Bytes &b) {
    Walker w{};
    auto t=Terrain::restore(b,w);
    check(t.checkpoint(w)==b);
    Deck deck(t);
    DraftSite s(true,style,LabModels::all);
    s.arrange(9); // capped shaft
    int id=s.occupant(s.target());
    check(id>=0 && s.setMaterial((id+1)%DraftSite::stock,2));
    check(s.air.sheets[(id+1)%DraftSite::stock].shape.has_value() && s.material(id)==0);
    auto initial=s.checkpoint();
    check(!s.slide(65) && s.checkpoint()==initial);
    charge(s,deck);
    beam(s,deck);
    park(s,deck.negative);
    restart(s,deck.negative);
    for(int travel:{1,-1,40})slit(s,travel);
    contrast(style,deck);
    check(t.checkpoint(w)==b);
}
}
int main(int argc,char **argv){
    std::cout<<std::unitbuf;
    check(argc==1 || argc==3);
    if(argc==3){
        trial(Style::grid,save::read(argv[1]));
        trial(Style::mesh,save::read(argv[2]));
    }else{
        Walker w{};Terrain t;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visitEast(w,6);
        for(auto style:{Style::grid,Style::mesh})trial(style,t.checkpoint(w));
    }
}
