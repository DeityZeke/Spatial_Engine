#include "draft_site.hpp"
#include "air_panels.hpp"
#include <chrono>
namespace clearing {
namespace {
constexpr unsigned draftMagic=0x01544644,woodMagic=0x01464457,legacyLab=0x0142414c,labMagic=0x0242414c,threeMagic=0x0342414c;
constexpr unsigned scheduledMagic=0x0442414c;
Scene installed(const AirField &field,Style style) {
    Scene panels;
    unsigned slot=0;
    for(auto &sheet:field.sheets) {
        ++slot;
        if(auto b=sheet.exposed()) (style==Style::grid?gridBox:meshBox)(panels,*b,slot,0);
    }
    return panels;
}
bool sameModel(Combustion a,Combustion b) {
    return a.cutoff==b.cutoff && a.full==b.full && a.watts==b.watts &&
           a.smokeRate==b.smokeRate && a.oxygenRate==b.oxygenRate;
}
}
const FuelCharge &WoodRack::charge(unsigned i) {
    static const auto charges=[] {
        std::array<FuelCharge,3> result;
        for(unsigned j=0;j<result.size();++j)
            result[j]=FuelCharge({.addedWaterKg=moisture[j]/(1-moisture[j])});
        return result;
    }();
    return charges.at(i);
}
Burner WoodRack::full(unsigned i) const {
    // Feed and initial stock both include the additional water.
    double dry=1-moisture.at(i);
    return charge(i).burner({},.5*dry,rates.at(feed)*dry/3600);
}
WoodRack::WoodRack() {
    for(unsigned i=1;i<parked.size();++i) parked[i]=full(i).fuel;
}
FuelUse WoodRack::remaining(const Burner &fire,unsigned i) const {
    return charge(i).use(selected==i?fire.fuel:parked.at(i));
}
FuelUse WoodRack::spent(const Burner &fire) const {
    FuelUse total{};
    for(unsigned i=0;i<parked.size();++i) {
        auto u=charge(i).use(full(i).fuel-(i==selected?fire.fuel:parked[i]));
        total.fuelKg+=u.fuelKg;total.waterKg+=u.waterKg;
        total.oxygenKg+=u.oxygenKg;total.sootKg+=u.sootKg;
        total.releasedJ+=u.releasedJ;total.dryingJ+=u.dryingJ;total.airJ+=u.airJ;
        total.radiantJ+=u.radiantJ;total.materialJ+=u.materialJ;
    }
    return total;
}
void WoodRack::validate(const AirField &air) const {
    using records::valid;
    valid(air.fires.size()==1);
    validate(air.fires.front(),air.generated);
}
void WoodRack::validate(const Burner &f,Gas produced) const {
    using records::valid;
    valid(selected<parked.size() && feed<rates.size());
    valid(parked[selected]==0 && sameModel(f.model,full(selected).model));
    valid(f.fuel>=0 && f.fuel<=full(selected).fuel);
    for(unsigned i=0;i<parked.size();++i) valid(parked[i]>=0 && parked[i]<=full(i).fuel);
    auto u=spent(f);
    valid(std::abs(u.airJ-produced.joules)<.001 &&
          std::abs(u.sootKg*1000-produced.smoke)<1e-7 &&
          std::abs(u.oxygenKg+produced.oxygen*FuelCharge::oxygenKgPerM3)<1e-7);
}
void Comparison::audit() const {
    // These particular owners start at ambient and receive only air heat.
    records::valid(solids.slots().size()==DraftSite::stock);
    double exported=0;
    for(auto &s:solids.slots()) {
        auto b=s.owner->budget();
        records::valid(b.balanced() && !b.initial && !b.supplied && !b.transferred);
        exported+=b.exported;
    }
    records::valid(std::abs(exported-field.materialImport())<.0001 &&
                   std::abs(solids.stored()+field.materialImport())<.0001);
}
AirMaterials bindPanels(const AirField &air,const AirMaterials &solids,std::shared_ptr<const AirPanels> snapshot,
                        std::span<const SolidOwner> restored) {
    std::vector<AirMaterials::Slot> slots;
    auto old=solids.slots();
    records::valid(restored.empty() || restored.size()==air.sheets.size());
    for(size_t i=0;i<air.sheets.size();++i) {
        auto &sheet=air.sheets[i];
        auto &reference=sheet.owner;
        auto &pose=reference.solid().body.pose();
        auto &spec=reference.definitions().front();
        auto id=reference.highWater();
        SolidOwner owner;
        if(!restored.empty()) {
            owner=restored[i];
            auto defs=owner->definitions();
            auto &body=owner->solid().body;
            records::valid(owner->highWater()==id && body.field().domain==id && owner->pieces().empty() && defs.size()==1 &&
                defs[0].support==spec.support && defs[0].density==spec.density &&
                defs[0].specificHeat==spec.specificHeat && defs[0].conductivity==spec.conductivity &&
                defs[0].initial==spec.initial && defs[0].phase==spec.phase && body.referenceC()==AirField::ambient &&
                ThermalStencil(reference.solid().body).matches(body));
        } else if(old.empty()) {
            // Fresh laboratory or a LAB1 save with historically insulated series walls.
            auto fresh=std::make_shared<MaterialAssembly>(SolidGeometry::boxes,id,pose,
                                                         std::vector<ThermalMaterial>{spec},AirField::ambient);
            fresh->layers(2,1./128);
            owner=std::move(fresh);
        } else owner=old[i].owner;
        auto &p=owner->solid().body.pose();
        if(p.origin!=pose.origin || p.x!=pose.x || p.y!=pose.y || p.z!=pose.z) {
            records::valid(restored.empty());
            auto moved=std::make_shared<MaterialAssembly>(*owner);
            moved->place(id,pose);
            owner=std::move(moved);
        }
        auto b=sheet.exposed();
        slots.push_back({std::move(owner),bool(b),sheet.travel?b:std::nullopt});
    }
    return AirMaterials(snapshot,std::move(slots));
}
void Comparison::bind(const AirField &air,std::span<const SolidOwner> restored,AirMaterials *other) {
    auto snapshot=IndependentAir::panels(6,6,installed(air,style));
    auto bound=bindPanels(air,solids,snapshot,restored);
    if(other) *other=bindPanels(air,*other,snapshot);
    policy.panels=std::move(snapshot);
    solids=std::move(bound);
}
void DraftSite::cycleView() {
    if(!trial) return;
    if(view==AirView::series) view=AirView::control;
    else if(view==AirView::control && extra) view=AirView::experimental;
    else view=AirView::series;
}
size_t DraftSite::material(int slot) const {
    auto spec=air.sheets.at(slot).material();
    auto it=std::find(materials.begin(),materials.end(),spec);
    records::valid(it!=materials.end());
    return size_t(it-materials.begin());
}
const MaterialAssembly &DraftSite::panel(int slot) const {
    return experimental()?*extra->solids.slots()[slot].owner:
           adaptive()?*trial->solids.slots()[slot].owner:air.sheets.at(slot).owner;
}
double DraftSite::panelEnergy() const {
    double sum=0;
    for(int i=0;i<int(air.sheets.size());++i) sum+=panel(i).budget().stored;
    return sum;
}
void DraftSite::restart() {
    records::valid(trial.has_value());
    *this=DraftSite(true,trial->style,extra?LabModels::all:LabModels::pair,this,stock,0);
}
bool DraftSite::cycleSetup() {
    if(!extra || air.ticks) return false;
    auto setup=LabAir::Setup((unsigned(extra->setup)+1)%3);
    *this=DraftSite(true,trial->style,LabModels::all,this,stock,0,setup);
    return true;
}
bool DraftSite::setMaterial(int slot,size_t type) {
    if(!trial || air.ticks || slot< -1 || slot>=stock || type>=materials.size()) return false;
    *this=DraftSite(true,trial->style,extra?LabModels::all:LabModels::pair,this,slot,type);
    return true;
}
DraftSite::DraftSite(bool useWood,std::optional<Style> compare,LabModels models)
    :DraftSite(useWood,compare,models,nullptr,stock,0) {}
DraftSite::DraftSite(bool useWood,std::optional<Style> compare,LabModels models,
                     const DraftSite *design,int slot,size_t type,std::optional<LabAir::Setup> setup) {
    if(compare) {
        trial.emplace(*compare);
        if(models==LabModels::all)
            extra.emplace(setup.value_or(design && design->extra?design->extra->setup:LabAir::Setup::original));
        useWood=true;
        cursor[1]=1;
    }
    if(useWood) wood.emplace();
    Burner fire=wood?wood->full(0):Burner{{},World::hearthModel,18e6,true};
    fire.position={3.25,.25,3.25};
    air.fires.push_back(fire);
    if(trial) trial->field.burners().push_back(fire);
    if(design) {
        std::array<AirField::SheetMaterial,stock> specs;
        std::array<int,stock> offsets;
        std::vector<std::optional<Box>> shapes;
        for(int i=0;i<stock;++i) {
            auto &s=design->air.sheets.at(i);
            specs[i]=(slot==-1 || slot==i)?materials.at(type):s.material();
            shapes.push_back(s.shape);
            offsets[i]=s.travel;
        }
        air.issueSheets(specs);
        for(int i=0;i<stock;++i) if(!shapes[i]) {
            auto &m=air.sheets[i].owner;
            m.place(m.highWater(),design->air.sheets[i].owner.solid().body.pose());
        }
        layout(shapes,offsets);
        view=design->view;
        held=design->held;
        editing=design->editing;
        axis=design->axis;
        std::copy_n(design->cursor,3,cursor);
        auto &f=design->air.fires.front();
        air.fires.front().position=trial->field.burners().front().position=f.position;
        if(extra) extra->gas.relocate(0,f.position);
        setWind(design->air.wind);
        while(wood->selected!=design->wood->selected) swapBundle();
        while(wood->feed!=design->wood->feed) cycleRate();
        if(!f.on && !design->trial->field.burners().front().on &&
           (!design->extra || !design->extra->fire().on)) toggleFire();
        return;
    }
    arrange(trial?3:wood?6:0);
    editing=bool(trial);
}
void WoodRack::swap(Burner &fire) {
    parked[selected]=fire.fuel;
    selected=(selected+1)%parked.size();
    fire.model=full(selected).model;
    fire.fuel=parked[selected];
    parked[selected]=0;
    if(!fire.fuel) fire.on=false;
}
void DraftSite::swapBundle() {
    if(!wood) return;
    if(extra) extra->changeWood(true);
    wood->swap(air.fires.front());
    if(trial) trial->wood.swap(trial->field.burners().front());
}
void DraftSite::cycleRate() {
    if(!wood) return;
    if(extra) extra->changeWood(false);
    wood->feed=(wood->feed+1)%wood->rates.size();
    air.fires.front().model=wood->full(wood->selected).model;
    if(trial) {
        trial->wood.feed=wood->feed;
        trial->field.burners().front().model=air.fires.front().model;
    }
}
bool DraftSite::toggleFire() {
    auto &f=air.fires.front();
    auto *other=trial?&trial->field.burners().front():nullptr;
    if(wood && !f.fuel && (!other || !other->fuel) && (!extra || !extra->fire().fuel)) return false;
    bool on=!(f.on || (other && other->on) || (extra && extra->fire().on));
    if(extra) extra->gas.enable(0,on && extra->fire().fuel>0);
    f.on=on && f.fuel>0;
    if(other) other->on=on && other->fuel>0;
    return true;
}
void DraftSite::moveFire() {
    Vec p{cursor[0]+.25,.25,cursor[2]+.25};
    if(extra) extra->gas.relocate(0,p);
    air.fires.front().position=p;
    if(trial) trial->field.burners().front().position=p;
}
void DraftSite::step(std::array<double,3> *modelMs) {
    BoundaryHeat q;
    if(trial) {
        // Stage the playable pair before the final transactional solver.
        // Publication after its advance must not allocate or throw.
        static_assert(std::is_nothrow_move_assignable_v<IndependentAir::Flow> &&
                      std::is_nothrow_move_assignable_v<AirField> &&
                      std::is_nothrow_move_assignable_v<IndependentAir> &&
                      std::is_nothrow_move_assignable_v<AirMaterials>);
        using Clock=std::chrono::steady_clock;
        auto start=modelMs?Clock::now():Clock::time_point{};
        auto mark=[&](size_t i) {
            if(!modelMs) return;
            auto end=Clock::now();
            (*modelMs)[i]+=std::chrono::duration<double,std::milli>(end-start).count();
            start=end;
        };
        auto next=trial->field;
        auto policy=trial->policy;
        policy.wind=air.wind;
        IndependentAir::Flow flow;
        auto solids=trial->solids;
        next.step(policy,nullptr,&flow,nullptr,&solids);
        mark(0);
        auto control=air;
        control.step(false,nullptr,&q);
        double change=0;
        for(size_t i=0;i<air.sheets.size();++i)
            change+=control.sheets[i].owner.budget().exported-air.sheets[i].owner.budget().exported;
        mark(1);
        if(extra) {
            extra->advance(air,*trial);
            mark(2);
        }
        trial->controlToAir=change;
        trial->solids=std::move(solids);
        if(!next.burners().front().fuel) next.burners().front().on=false;
        air=std::move(control);
        trial->field=std::move(next);
        trial->flow=std::move(flow);
        trial->fresh=true;
    } else air.step(false,nullptr,&q);
    if(wood && !air.fires.front().fuel) air.fires.front().on=false;
    lastHeat=q;
}
Box DraftSite::plane(int x,int y,int z,int d) {
    Vec p{double(x),double(y),double(z)},n{double(d==0),double(d==1),double(d==2)};
    return {p-n*(1./32),p+Vec{1,1,1}-n*(31./32)};
}
int DraftSite::occupant(Box b) const {
    for(int i=0;i<int(air.sheets.size());++i) if(air.sheets[i].shape==b) return i;
    return -1;
}
int DraftSite::travel() const {
    int i=occupant(target());
    return i<0?0:air.sheets[i].travel;
}
double DraftSite::opening() const {
    int i=occupant(target());
    return i<0?1:air.sheets[i].opening();
}
bool DraftSite::slide(int travel) {
    int id=occupant(target());
    if(!trial || id<0 || travel< -AirField::Sheet::steps || travel>AirField::Sheet::steps) return false;
    if(air.sheets[id].travel==travel) return true;
    std::array<int,stock> offsets;
    std::vector<std::optional<Box>> next;
    for(int i=0;i<stock;++i) {
        offsets[i]=i==id?travel:air.sheets[i].travel;
        next.push_back(air.sheets[i].shape);
    }
    layout(next,offsets);
    return true;
}
void DraftSite::layout(const std::vector<std::optional<Box>> &next,std::span<const int> travel) {
    if(!trial) {air.layout(next);return;}
    auto staged=air;
    staged.layout(next,travel);
    trial->bind(staged,{},extra?&extra->solids:nullptr);
    air=std::move(staged);
    invalidateFlow();
}
void DraftSite::setWind(double wind) {
    air.wind=wind;
    if(trial) invalidateFlow();
}
void DraftSite::invalidateFlow() {
    trial->fresh=false;
    trial->flow={};
    lastHeat.reset();
}
// Construction shortcuts only. Match in-place owners before reusing stock.
void DraftSite::arrange(int stage) {
    bool shutter=trial && (stage==8 || stage==9);
    if(shutter) stage-=2;
    std::vector<Box> plan;
    for(int i=2;i<4;++i) for(int j=0;j<2;++j) {
        bool gap=i==3 && j==0;
        if(stage && (shutter || !(gap && stage>=4))) plan.push_back(plane(2,j,i,0));
        if(stage>=2) {
            if(!(gap && stage==5)) plan.push_back(plane(4,j,i,0));
            plan.push_back(plane(i,j,2,2));
            plan.push_back(plane(i,j,4,2));
        }
        if(stage>=3 && !(stage>=6 && i==3 && j==1)) plan.push_back(plane(i,2,j+2,1));
    }
    if(stage>=6) for(int y=2;y<4;++y) for(int p:{3,4}) {
        plan.push_back(plane(p,y,3,0));
        plan.push_back(plane(3,y,p,2));
    }
    if(stage==7) plan.push_back(plane(3,4,3,1));
    std::vector<std::optional<Box>> next(stock);
    std::vector<Box> add;
    for(auto b:plan) {
        int i=occupant(b);
        if(i>=0) next[i]=b;
        else add.push_back(b);
    }
    for(auto b:add) *std::find(next.begin(),next.end(),std::nullopt)=b;
    layout(next,std::array<int,stock>{});
    held=-1;
    editing=shutter;
    if(shutter) {
        axis=0;
        cursor[0]=2;cursor[1]=0;cursor[2]=3;
    }
}
bool DraftSite::toggle() {
    std::vector<std::optional<Box>> next;
    for(auto &s:air.sheets) next.push_back(s.shape);
    int i=occupant(target());
    if(i!=-1) {
        next[i].reset();
        layout(next);
        held=i;
    } else {
        if(held==-1) {
            auto it=std::find(next.begin(),next.end(),std::nullopt);
            if(it==next.end()) return false;
            i=int(it-next.begin());
        } else i=held;
        next[i]=target();
        layout(next);
        held=-1;
    }
    editing=true;
    return true;
}
save::Bytes DraftSite::checkpoint() const {
    records::Writer payload;
    payload.put(held+1);
    payload.put(axis);
    for(int i:cursor) payload.put(i);
    if(wood) {
        wood->validate(air);
        payload.put(wood->selected);payload.put(wood->feed);
        for(double stock:wood->parked) payload.real(stock);
    }
    auto state=air.save();
    if(trial) {
        auto &b=trial->field;
        records::valid(b.ticks()==air.ticks && b.burners().size()==1 && b.matches(6,6,false));
        records::valid(trial->wood.selected==wood->selected && trial->wood.feed==wood->feed &&
                       b.burners().front().position==air.fires.front().position);
        trial->wood.validate(b.burners().front(),b.production());
        for(double parked:trial->wood.parked) payload.real(parked);
        payload.put(unsigned(state.size()));
    }
    payload.data.insert(payload.data.end(),state.begin(),state.end());
    if(trial) {
        trial->audit();
        for(auto &s:trial->solids.slots()) {
            auto bytes=MaterialCheckpoint{*s.owner,air.ticks,{}}.encode();
            payload.put(unsigned(bytes.size()));
            payload.data.insert(payload.data.end(),bytes.begin(),bytes.end());
        }
        auto other=trial->field.save();
        payload.data.insert(payload.data.end(),other.begin(),other.end());
    }
    records::Writer file;
    file.put(trial?labMagic:wood?woodMagic:draftMagic);
    file.put(records::checksum(payload.data));
    file.data.insert(file.data.end(),payload.data.begin(),payload.data.end());
    if(!extra) return file.data;
    extra->audit(air,*wood);
    records::Writer all,envelope;
    all.put(unsigned(file.data.size()));
    all.data.insert(all.data.end(),file.data.begin(),file.data.end());
    bool configured=extra->setup!=LabAir::Setup::original;
    if(configured) all.put(unsigned(extra->setup));
    extra->write(all);
    envelope.put(configured?scheduledMagic:threeMagic);
    envelope.put(records::checksum(all.data));
    envelope.data.insert(envelope.data.end(),all.data.begin(),all.data.end());
    return std::move(envelope.data);
}
void DraftSite::restore(records::View data) {
    records::Reader r{data};
    auto version=r.get();
    if(version==threeMagic || version==scheduledMagic) {
        records::valid(trial.has_value());
        auto sum=r.get();
        records::valid(records::checksum(r.rest)==sum);
        auto pair=r.take(r.get());
        records::valid(records::Reader{pair}.get()==labMagic);
        DraftSite next(true,trial->style);
        next.restore(pair);
        auto setup=version==scheduledMagic?r.get():0;
        records::valid(version==threeMagic || setup==1 || setup==2);
        next.extra.emplace(LabAir::Setup(setup));
        next.extra->load(r,next.air,*next.trial);
        records::valid(r.rest.empty());
        next.view=view;
        next.editing=editing;
        *this=std::move(next);
        return;
    }
    records::valid(version==(trial?labMagic:wood?woodMagic:draftMagic) || (trial && version==legacyLab));
    auto hash=r.get();
    records::valid(records::checksum(r.rest)==hash);
    auto piece=r.get(),normal=r.get();
    records::valid(piece<=stock && normal<3);
    int pos[3];
    for(unsigned d=0;d<3;++d) {
        pos[d]=int(r.get());
        records::valid(pos[d]>=int(normal==d) && pos[d]<6);
    }
    auto rack=wood;
    if(rack) {
        rack->selected=r.get();rack->feed=r.get();
        for(double &stock:rack->parked) stock=r.real();
    }
    std::optional<Comparison> paired;
    if(trial) {
        paired.emplace(trial->style);
        paired->wood=*rack;
        for(double &parked:paired->wood.parked) parked=r.real();
    }
    auto next=trial && version==labMagic?AirField::load(r.take(r.get()),materials):
              AirField::load(trial?r.take(r.get()):r.rest);
    records::valid(next.width==6 && next.height==6 && next.sheets.size()==stock && next.fires.size()==1);
    if(rack) rack->validate(next);
    else records::valid(sameModel(next.fires[0].model,World::hearthModel));
    auto p=next.fires[0].position;
    records::valid((!piece || !next.sheets[piece-1].shape) && p.y==.25 &&
                   p.x==int(p.x)+.25 && p.z==int(p.z)+.25);
    if(paired) {
        std::vector<SolidOwner> restored;
        if(version==labMagic) for(int i=0;i<stock;++i) {
            auto part=MaterialCheckpoint::decode(r.take(r.get()));
            records::valid(part.ticks==next.ticks && part.application.empty());
            restored.push_back(std::make_shared<MaterialAssembly>(std::move(part.material)));
        }
        auto &b=paired->field;
        b=IndependentAir::load(r.rest);
        records::valid(b.matches(6,6,false) && b.ticks()==next.ticks && b.burners().size()==1);
        auto &f=b.burners().front();
        records::valid(f.position==p && (!f.on || f.fuel) && (!next.fires.front().on || next.fires.front().fuel));
        paired->wood.validate(f,b.production());
        paired->bind(next,restored);
        paired->audit();
    }
    extra.reset();
    if(view==AirView::experimental) view=AirView::series;
    trial=std::move(paired);
    air=std::move(next);
    wood=rack;
    lastHeat.reset();
    held=int(piece)-1;
    axis=int(normal);
    std::copy_n(pos,3,cursor);
}
double DraftSite::lift() const {
    Box cut{{3,3,3},{4,3.01,4}};
    if(trial && !trial->fresh) return 0;
    if(experimental()) return extra->lift();
    return adaptive()?trial->flow.through(1,cut):air.flow(1,cut);
}
std::vector<DraftSite::Face> DraftSite::faces() const {
    if(trial && !trial->fresh) return {};
    std::vector<Face> result;
    if(adaptive()) result=trial->flow.faces();
    else if(experimental()) {
        // Open area per half-metre interface, including partial tiles.
        std::array<double,3*1728> area;
        area.fill(.25);
        auto index=[](Vec p,int axis){return axis*1728+int(2*p.x)+12*(int(2*p.y)+12*int(2*p.z));};
        if(auto &panels=trial->policy.panels)
            for(auto &t:panelTiles(*panels,{6,6,6})) area[index(t.low,t.axis)]=t.open;
        result.reserve(3*11*144);
        for(int d=0;d<3;++d) {
            Vec n{double(d==0),double(d==1),double(d==2)};
            for(double z=.25;z<6;z+=.5) for(double y=.25;y<6;y+=.5) for(double x=.25;x<6;x+=.5) {
                Vec low{x,y,z};
                double open=area[index(low,d)];
                if(low[d]>=5.5 || !open) continue;
                Vec centre=low+n*.25;
                result.push_back({centre,(Vec{1,1,1}-n)*.5,d,open,extra->gas.air().flux(centre,d)});
            }
        }
    } else {
        result.reserve(air.links.size());
        for(auto &link:air.links) if(link.b>=0) {
            auto &a=air.cells[link.a],&b=air.cells[link.b];
            double size=std::min(a.size,b.size);
            Vec n{double(link.axis==0),double(link.axis==1),double(link.axis==2)};
            Vec p=a.size<=b.size?a.centre+n*(size*.5):b.centre-n*(size*.5);
            result.push_back({p,(Vec{1,1,1}-n)*size,link.axis,link.area,link.rate});
        }
    }
    // Both the chart and 3D arrows should lie within the open strip.
    for(auto &f:result) {
        int band=f.axis==1?2:1;
        double width=f.span[band];
        if(!f.area || f.area>=width*width) continue;
        for(auto &s:air.sheets) if(s.travel && s.owner.solid().body.pose().z[f.axis] && s.shape->contains(f.centre)) {
            auto unit=band==1?Vec{0,1,0}:Vec{0,0,1};
            double inset=(width-f.area/width)*.5;
            f.centre=f.centre+unit*(s.travel<0?inset:-inset);
            f.span=f.span-unit*(2*inset);
            break;
        }
    }
    return result;
}
DraftSite::ApertureFlow DraftSite::selected(std::span<const Face> faces) const {
    ApertureFlow result;
    Box cut=target();
    int band=axis==1?2:1;
    for(auto &f:faces) if(f.axis==axis && f.area>0 && cut.contains(f.centre)) {
        if(f.span.x>1 || f.span.y>1 || f.span.z>1) continue;
        result.tiles.push_back(f);
        // A single coarse face carries no evidence for separate bands.
        if(std::max({f.span.x,f.span.y,f.span.z})>.5) result.whole+=f.rate;
        else if(f.centre[band]<cut.lo[band]+.5) result.low+=f.rate;
        else result.high+=f.rate;
    }
    return result;
}
// Physical sheets only. Planks, trim, survey lines and the held panel
// are presentation or inventory and cannot create atmospheric boundaries.
Scene DraftSite::panelGeometry(Style style) const {
    return installed(air,style);
}
Scene DraftSite::scene(Style style) const {
    Scene s;
    unsigned id=1;
    auto add=[&](Box b,unsigned colour) {
        if(style==Style::grid) {
            auto snap=[](Vec v) {return Vec{std::round(v.x*128),std::round(v.y*128),std::round(v.z*128)}*(1./128);};
            Box snapped{snap(b.lo),snap(b.hi)};
            if(volume(snapped)>0) gridBox(s,snapped,id++,colour);
        }
        else meshBox(s,b,id++,colour);
    };
    auto box=[&](Vec p,Vec half,unsigned colour){add({p-half,p+half},colour);};
    box({3,-.5,3},{40,.375,40},0x01415c41);
    // Slate foundation, inset survey lines and brass corner marks.
    for(int x=0;x<6;++x) for(int z=0;z<6;++z)
        box({x+.5,-.075,z+.5},{.495,.075,.495},(x+z)%2?0x08636d74:0x08546169);
    for(int x:{1,5}) for(int z:{1,5})
        box({double(x),.01,double(z)},{.075,.01,.075},0x13dc9c3e);
    for(int i=0;i<52;++i) {
        double r=10.+(i*31%9),angle=i*2.399;
        double x=3+r*std::sin(angle),z=3+r*std::cos(angle),h=3+(i*7%9)*.45;
        box({x,h*.34-.12,z},{.16,h*.34,.16},0x03492e20);
        for(int j=0;j<6;++j) {
            double l=(6-j)*.16*h/5;
            box({x,h*(.34+.12*j),z},{l,h*.095,l},j%2?0x02214e46:0x02275b48);
        }
    }
    for(int slot=0;slot<int(air.sheets.size());++slot) {
        auto &sheet=air.sheets[slot];
        auto slab=sheet.exposed();
        if(!slab) continue;
        auto &p=sheet.owner.solid().body.pose();
        auto kind=material(slot);
        auto local=[&](double u,double v,double w,double h,double thick,unsigned col) {
            // Keep courses horizontal on both wall orientations.
            if(kind && p.x.y) {
                std::swap(u,v);
                std::swap(w,h);
            }
            Box visible=intersection({p.point({u,v,-thick}),p.point({u+w,v+h,thick})},
                                     {slab->lo-p.z*.1,slab->hi+p.z*.1});
            if(volume(visible)>0) add(visible,col);
        };
        if(kind==1) {
            // Staggered ashlar over recessed mortar.
            add(*slab,0x083e4447);
            for(int row=0;row<4;++row) for(int col=-int(row%2);col<2;++col) {
                double left=.5*col+.25*(row%2);
                double start=std::max(0.,left),end=std::min(1.,left+.5);
                constexpr unsigned stone[]{0x08878c89,0x089b9c94,0x08778083,0x08a9a598};
                local(start+.008,.25*row+.009,end-start-.016,.232,.04,stone[(row*3+col+1)%4]);
            }
            continue;
        }
        if(kind==2 || kind==3) {
            bool copper=kind==2;
            add(*slab,copper?0x13713c29:0x083a424c);
            for(int j=0;j<3;++j) {
                double x=j/3.;
                local(x+.014,.014,.305,.972,.037,copper?0x13db7946:0x08778696);
                local(x+.003,.005,.018,.99,.048,copper?0x13934923:0x0846535d);
                for(double y:{.055,.91})
                    local(x+.15,y,.029,.029,.045,copper?0x13ffbc77:0x08c8d4d6);
            }
            continue;
        }
        if(kind==4) {
            add(*slab,0x08927b48);
            for(int i=0;i<3;++i) for(int j=0;j<3;++j)
                local(i/3.+.013,j/3.+.013,.307,.307,.048,(i+j)%2?0x08ebc468:0x08f1cf87);
            continue;
        }
        add(*slab,0x044a291b);
        for(int j=0;j<6;++j) local(.01,j/6.+.006,.98,.154,.038,j%2?0x04ad653b:0x04bf7848);
        for(double v:{.05,.89}) {
            local(.01,v,.98,.06,.054,0x0839464c);
            for(double u:{.055,.91}) local(u,v+.013,.033,.033,.062,0x13eeaa48);
        }
    }
    if(editing) {
        auto b=target();
        Vec centre=(b.lo+b.hi)*.5;
        Vec a{double(axis==2),double(axis==0),double(axis==1)};
        Vec c{double(axis==1),double(axis==2),double(axis==0)};
        Vec d{double(axis==0),double(axis==1),double(axis==2)};
        for(double sign:{-.5,.5}) {
            box(centre+a*sign,c*.51+d*.064+a*.011,0x07ffbb36);
            box(centre+c*sign,a*.51+d*.064+c*.011,0x07ffbb36);
        }
    }
    auto f=fire().position;
    box({f.x,.065,f.z},{.235,.065,.235},0x08292d31);
    if(!wood || fire().fuel>0) for(double k:{-.12,.12}) {
        box({f.x+k,.16,f.z},{.058,.048,.19},0x03553521);
        box({f.x,.245,f.z+k},{.18,.045,.046},0x04321c16);
    }
    return s;
}
} // namespace clearing
