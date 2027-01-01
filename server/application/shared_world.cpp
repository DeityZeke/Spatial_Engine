#include "shared_world.hpp"
#include "harvest_view.hpp"
#include <algorithm>
#include <chrono>
#include <climits>
#include <cmath>
#include <map>

namespace clearing::shared {
namespace {
using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
bool validAim(double yaw,double pitch) {
    return std::abs(yaw)<=1.e6 && std::abs(pitch)<=1.571;
}
// The same observation sphere applies to free flight and explicit visits.
// Only the small, fixed catalogue is indexed. No terrain address is allocated.
int findStation(const Terrain &land,Vec eye,Vec &origin) {
    using Key=std::pair<int,int>;
    static const auto nearby=[] {
        std::map<Key,unsigned> index;
        for(unsigned i=0;i<stations.size();++i)
            index.emplace(Key{stations[i].x,stations[i].z},i);
        return index;
    }();
    auto first=nearby.lower_bound({int(std::floor(eye.x-12.5)),INT_MIN});
    for(auto it=first;it!=nearby.end() && it->first.first<=eye.x+11.5;++it) {
        auto &site=stations[it->second];
        double x=site.x+.5,z=site.z+.5;
        if(std::abs(z-eye.z)>12.)continue;
        Vec centre{x,land.supportHeight(x,z)+5.,z};
        if(length(eye-centre)<=12.) {
            origin=centre;
            return int(it->second);
        }
    }
    return -1;
}
unsigned phase(const Terrain &t,Id tree) {
    const auto &logs=t.timber.logs();
    auto found=logs.find(tree);
    return t.timber.cut(tree).stage | (t.timber.foliage.stage(tree)<<8) |
           (found!=logs.end() ? (1+found->second.pieces)<<16 : 0);
}
Id treeKey(Terrain &t,unsigned index) {
    return Harvest::id(t.world().regionSeed(),t.stand()->trees.at(index));
}
constexpr unsigned magic=0x31565253; // SRV1
constexpr auto budget=save::Budget::largeField;
}

const char *name(Action action) {
    constexpr const char *actions[]{"Plot","Oak","River","View","Dig","Restore","Axe","Leaves",
                                     "Fill","Recover","Save","Load","Pause","Step","Wind",
                                     "Suspend","Resume","Visit","Experiment","Workshop","Range",
                                     "West pier","East pier","Cistern","Gather","Timber","Parcel","Sawbench",
                                     "Ignite","Door","Damper","Sash","Dose","Valve","Cup","Decant",
                                     "Size comparison","Inspect size","Mill","Next mill","Gate","Brake","Mill load",
                                     "Clutch","Collect","Deliver","Advance mill","Objects","Cut object","Drop object",
                                     "Reclaim parcel","Deposit parcel","Preview mills","Preview objects"};
    static_assert(std::size(actions)==unsigned(Action::previewObjects)+1);
    return unsigned(action)<std::size(actions)?actions[unsigned(action)]:"Unknown";
}
const char *name(Verdict verdict) {
    constexpr const char *results[]{"OK","Old world or view","Already received","Invalid input",
        "Out of reach","Target changed","Host only","At limit","Failed"};
    return unsigned(verdict)<std::size(results)?results[unsigned(verdict)]:"Unknown";
}

void Channel::close(std::string message) {
    {
        std::lock_guard guard(mutex);
        if(closed)return;
        reason=std::move(message);closed=true;
    }
    if(inputReady)inputReady();
    if(frameReady)frameReady();
}
std::string Channel::error() const {
    std::lock_guard guard(mutex);
    return reason;
}
bool Channel::send(Command command) {
    {
        std::lock_guard guard(mutex);
        if(closed || pending.commands.size()>=backlog)return false;
        pending.commands.push_back(command);
    }
    if(inputReady)inputReady();
    return true;
}
void Channel::steer(Look value) {
    {
        std::lock_guard guard(mutex);
        if(closed || (pending.look && pending.look->serial>=value.serial))return;
        pending.look=value;
    }
    if(inputReady)inputReady();
}
void Channel::confirm(Proof stamp) {
    {
        std::lock_guard guard(mutex);
        if(closed)return;
        pending.confirmed=stamp;
    }
    if(inputReady)inputReady();
}
Inputs Channel::drain(unsigned count) {
    Inputs out;
    std::lock_guard guard(mutex);
    std::swap(out.look,pending.look);
    std::swap(out.confirmed,pending.confirmed);
    if(count>=pending.commands.size())out.commands.swap(pending.commands);
    else while(count--) {
        out.commands.push_back(pending.commands.front());
        pending.commands.pop_front();
    }
    return out;
}
void Channel::deliver(std::shared_ptr<const Frame> value,std::span<const Receipt> results) {
    {
        std::lock_guard guard(mutex);
        if(closed)return;
        if(latest.receipts.size()+results.size()>backlog) {
            reason="Client stopped reading results";closed=true;
        } else {
            if(latest.frame)++replaced;
            latest.frame=std::move(value);
            latest.receipts.insert(latest.receipts.end(),results.begin(),results.end());
        }
    }
    if(frameReady)frameReady();
}
Delivery Channel::take() {
    std::lock_guard guard(mutex);
    Delivery result;
    std::swap(latest,result);
    return result;
}
void populate(Terrain &t,unsigned seed) {
    t.populate(true,true,seed,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    t.stand();
}

Authority::Authority(Options config):options(std::move(config)) {
    if(!options.publicationHz || options.publicationHz>60)throw std::invalid_argument("publication frequency");
    // The shape library and timber profiles drive actual hits. Build them
    // before starting the clock, even when there is no GPU client.
    (void)Harvest::grip(forest::oak,.1,3);
    (void)AuthoredScene::installed();
    (void)MaterialScene::fingerprint();
    historicalEnvelope=!options.initialMills;
    if(options.resume)load();
    else {
        land=std::make_unique<Terrain>();
        populate(*land,options.seed);
        records::valid(WorldImage::supports(*land));
        workshop=std::make_unique<RiverWorkshop>(*land);
        if(options.initialMills && options.seed==3701) {
            if(workshop->available())materials=std::make_unique<MaterialScene>(MaterialScene::defaults());
            auto definitions=RiverMill::authored();
            RiverMill::validate(*land,definitions);
            for(auto &d:definitions)mills.push_back({RiverMill(d)});
        }
    }
}
void Authority::save() const {
    records::Writer w;
    unsigned version=materials?materialSaveVersion:objectSaveVersion;
    if(historicalEnvelope && !materials && mills.empty() && !workshop->replenished())
        version=workshop->changed()?workshopSaveVersion:labs->empty()?saveVersion:stationSaveVersion;
    w.put(magic);w.put(version);w.put(recipe);w.put(options.seed);
    w.wide(counters.physical);
    if(version>=objectSaveVersion)w.wide(AuthoredScene::installed().revision);
    if(materials) {
        auto bytes=materials->checkpoint();
        w.put(unsigned(bytes.size()));
        w.data.insert(w.data.end(),bytes.begin(),bytes.end());
    }
    if(version>=workshopSaveVersion)w.put(!labs->empty());
    if(!labs->empty())labs->write(w);
    if(version>=workshopSaveVersion) {
        auto site=workshop->changed()?workshop->checkpoint():save::Bytes{};
        w.put(unsigned(site.size()));
        w.data.insert(w.data.end(),site.begin(),site.end());
    }
    if(version>=millSaveVersion) {
        w.put(unsigned(mills.size()));
        for(auto &m:mills) {
            auto state=m.owner.checkpoint();
            w.put(m.revision);w.put(m.flask);w.put(unsigned(state.size()));
            w.data.insert(w.data.end(),state.begin(),state.end());
        }
    }
    // Ordinary survey checkpoints contain one observer. A server has none.
    auto bytes=land->checkpoint(Walker{{-205.5,62,-17},0,-1.2});
    w.data.insert(w.data.end(),bytes.begin(),bytes.end());
    records::seal(w,budget);
    if(options.file.has_parent_path())std::filesystem::create_directories(options.file.parent_path());
    save::publish(options.file,w.data,nullptr,budget);
}
void Authority::load() {
    auto start=Clock::now();
    auto bytes=save::read(options.file,budget);
    auto readUs=elapsed(start);
    auto stage=Clock::now();
    auto r=records::openChecked(bytes,budget);
    records::valid(r.get()==magic);
    auto version=r.get();
    records::valid(version>=saveVersion && version<=materialSaveVersion &&
                   r.get()==recipe && r.get()==options.seed);
    Id physical=r.wide();
    if(version>=objectSaveVersion)records::valid(r.wide()==AuthoredScene::installed().revision);
    std::unique_ptr<MaterialScene> items;
    if(version>=materialSaveVersion) {
        records::valid(options.seed==3701);
        items=std::make_unique<MaterialScene>(MaterialScene::restore(r.take(r.get())));
        auto snapshot=items->view(0);
        for(const auto &item:snapshot.items)records::valid(item.ticks<=physical);
    }
    auto restored=std::make_unique<Laboratory>();
    if(version==stationSaveVersion)restored->restore(r);
    if(version>=workshopSaveVersion) {
        auto present=r.get();
        records::valid(present<=1);
        if(present)restored->restore(r);
    }
    records::View plant;
    if(version>=workshopSaveVersion)plant=r.take(r.get());
    records::valid(version!=workshopSaveVersion || !plant.empty());
    std::vector<Mill> pending;
    std::vector<RiverMill::Definition> definitions;
    double delivered=0;
    if(version>=millSaveVersion) {
        auto count=r.get();
        records::valid(count<=RiverMill::capacity && (options.seed==3701 || (!count && version>=objectSaveVersion)));
        for(unsigned i=0;i<count;++i) {
            auto revision=r.get(),flask=r.get();
            auto mill=RiverMill::restore(r.take(r.get()));
            records::valid(flask<=1 && mill.view().ticks<=physical && mill.exportedLitres()>=.25*flask);
            delivered+=mill.exportedLitres()-.25*flask;
            definitions.push_back(mill.definition());
            pending.push_back({std::move(mill),revision,flask!=0});
        }
    }
    auto recordsUs=elapsed(stage);stage=Clock::now();
    Walker ignored;
    auto next=std::make_unique<Terrain>(Terrain::restore(r.rest,ignored));
    records::valid(next->world().regionSeed()==options.seed && WorldImage::supports(*next));
    records::valid(next->removed().size()<=8192 && next->timber.entries().size()<=4096 && next->timber.foliage.clouds().size()<=64000);
    auto terrainUs=elapsed(stage);stage=Clock::now();
    if(land)WorldImage::reuseStand(*land,*next);
    next->stand();
    auto standUs=elapsed(stage);stage=Clock::now();
    auto building=!plant.empty()?
        std::make_unique<RiverWorkshop>(RiverWorkshop::restore(*next,plant,physical)):
        std::make_unique<RiverWorkshop>(*next);
    records::valid((!items || building->available()) && delivered==.25*building->waterReceipts() &&
                   (version>=millSaveVersion || !building->replenished()));
    if(!definitions.empty())RiverMill::validate(*next,definitions);
    auto ownersUs=elapsed(stage);stage=Clock::now();
    auto prepared=WorldImage::capture(*next,options.regional);
    LocalFields local;
    WorldImage::Settled prefix;
    if(options.regional)WorldImage::refresh(local,*next,true,true,false,&prefix);
    detailDue=options.regional && next->liquid();
    records::valid(!items || building->available());
    materials=std::move(items);
    labs=std::move(restored);
    historicalEnvelope=version<=stationSaveVersion || (version==workshopSaveVersion && !options.initialMills);
    mills=std::move(pending);
    workshop=std::move(building);
    land=std::move(next);
    source=std::move(prepared);
    counters.physical=physical;
    ++generation;++revision;++counters.captures;
    fields=std::move(local);
    settled=std::move(prefix);
    structure=wet=leaves=false;
    for(auto &seat:seats) {
        travel(seat,Action::plot);
        seat.proof={};
    }
    counters.readUs=readUs;counters.recordsUs=recordsUs;counters.terrainUs=terrainUs;
    counters.standUs=standUs;counters.ownersUs=ownersUs;counters.prepareUs=elapsed(stage);
    counters.reloadNs+=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
}

void Authority::travel(Seat &s,Action place,int lab) {
    auto &t=*land;
    s.departure.reset();
    s.lab=lab;
    if(place==Action::mill || place==Action::millNext) {
        unsigned i=place==Action::mill?0:(closest(s.pose.eye)+1)%mills.size();
        s.pose=mills.at(i).owner.approach();
    } else if(place>=Action::workshop && place<=Action::cistern) {
        s.pose=workshop->approach(RiverWorkshop::Visit(unsigned(place)-unsigned(Action::workshop)));
    } else if(place==Action::visit) {
        const auto &station=stations.at(lab);
        double x=station.x+.5,z=station.z+.5;
        s.labOrigin={x,t.supportHeight(x,z)+5.,z};
        s.pose={s.labOrigin,0.,-.26};
    } else if(place==Action::oak || place==Action::vista) {
        auto stand=t.stand();
        auto &tree=stand->trees.at(stand->focus[forest::oak]);
        auto view=place==Action::oak?HarvestTool::approach(t,tree):
            HarvestTool::overview(tree,HarvestTool::frame(t,tree),t.timber.cut(treeKey(t,stand->focus[forest::oak])).side);
        t.visitScenic(s.pose,view,.65);
    } else if(place==Action::water) {
        t.visit(s.pose,7);
    } else {
        double x=-74.5,z=-196.5;
        // A bounded survey station can be reused. Session IDs cannot.
        double dx=(s.station%2?-1.:1.)*(1.25+.4*(s.station/2));
        Vec eye{x+dx,t.supportHeight(x+dx,z-3.)+2.3,z-3.};
        s.pose={eye,std::atan2(-dx,3.),std::atan2(t.supportHeight(x,z)-eye.y,std::hypot(dx,3.))};
    }
    s.intent={};s.expiry=0;++s.visit;
}
void Authority::retireClosed() {
    std::erase_if(seats,[&](const Seat &s){
        if(!s.link->closed.load())return false;
        workshop->leave(s.id);
        if(materials)materials->leave(s.id);
        for(auto &m:mills)if(m.carrier==s.id){m.carrier=0;++m.revision;}
        return true;
    });
    counters.population=unsigned(seats.size());
}
bool Authority::join(Link pipe,bool admin) {
    // A closed connection and its replacement can arrive between ticks.
    retireClosed();
    if(seats.size()>=capacity || pipe->closed) {pipe->close("World full");return false;}
    Seat s{};
    s.link=std::move(pipe);s.id=nextId++;s.admin=admin;
    std::array<bool,capacity> used{};
    for(auto &other:seats)used[other.station]=true;
    s.station=unsigned(std::find(used.begin(),used.end(),false)-used.begin());
    travel(s,Action::plot);
    seats.push_back(std::move(s));
    counters.population=unsigned(seats.size());
    return true;
}

unsigned Authority::closest(Vec eye) const {
    unsigned best=0;
    for(unsigned i=1;i<mills.size();++i)
        if(length(eye-mills[i].owner.definition().origin)<length(eye-mills[best].owner.definition().origin))best=i;
    return best;
}
bool Authority::blocked(Vec a,Vec b) const {
    return workshop->blocks(a,b) || (materials && materials->blocks(a,b)) ||
           std::ranges::any_of(mills,[&](auto &m){return m.owner.blocks(a,b);});
}
void Authority::preview(Seat &s,std::span<const RiverMill::Definition> defs,unsigned selected) {
    // Build the entire disposable scenario before retiring the previous one.
    auto start=Clock::now();
    auto config=options;
    config.resume=false;config.initialMills=false;
    Authority clean(config);
    RiverMill::validate(*clean.land,defs);
    for(auto &d:defs)clean.mills.push_back({RiverMill(d)});
    auto pose=clean.mills.at(selected).owner.approach();
    clean.source=WorldImage::capture(*clean.land,options.regional);
    if(clean.workshop->available())clean.materials=std::make_unique<MaterialScene>(MaterialScene::defaults());
    land.swap(clean.land);workshop.swap(clean.workshop);labs.swap(clean.labs);mills.swap(clean.mills);
    materials.swap(clean.materials);
    source=std::move(clean.source);fields={};settled={};
    structure=wet=leaves=detailDue=true;
    counters.physical=0;
    ++generation;++revision;
    s.departure.reset();s.lab=-1;s.pose=pose;s.intent={};s.expiry=0;s.proof={};++s.visit;
    counters.reloadNs+=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
}
Verdict Authority::hydraulics(Seat &s,const Command &c) {
    using enum Verdict;
    if(c.action==Action::previewMills) {
        if(!s.admin || !options.studio || seats.size()!=1)return denied;
        if(!c.draft || c.target>=c.draft->size() || c.draft->size()>RiverMill::capacity)return invalid;
        try {preview(s,*c.draft,unsigned(c.target));}
        catch(const std::invalid_argument &){return invalid;}
        catch(const std::exception &){return failed;}
        return accepted;
    }
    if(mills.empty())return unavailable;
    if(c.action==Action::mill || c.action==Action::millNext) {
        travel(s,c.action);
        return accepted;
    }
    if(c.action==Action::advanceMill) {
        if(!s.admin)return denied;
        if(!land->paused)return unavailable;
        for(int i=0;i<60;++i)simulate();
        return accepted;
    }
    Walker w{s.pose.eye,c.yaw,c.pitch};
    auto held=std::ranges::find(mills,s.id,&Mill::carrier);
    if(c.action==Action::deliver) {
        if(c.phase!=workshop->revision())return conflict;
        if(held==mills.end() || !workshop->deliverWater(w))return limited;
        held->flask=false;held->carrier=0;++held->revision;
        return accepted;
    }
    auto index=closest(w.eye);
    auto &m=mills[index];
    auto to=m.owner.definition().origin+RiverMill::rotor(m.owner.definition())-w.eye;
    if(s.lab>=0 || length(to)>9. || dot(to,w.forward())<.60*length(to))return unavailable;
    if(c.target!=m.owner.definition().id || c.phase!=m.revision)return conflict;
    try {
        using Op=RiverMill::Operation;
        if(c.action==Action::collect) {
            if(held!=mills.end() || m.carrier || (!m.flask && !m.owner.withdraw(.25)))return limited;
            m.flask=true;m.carrier=s.id;
        } else {
            Op op;
            switch(c.action) {
                case Action::gate:op=Op::gate;break;
                case Action::brake:op=Op::brake;break;
                case Action::loadMill:op=Op::load;break;
                case Action::clutch:op=Op::clutch;break;
                default:return invalid;
            }
            if(!m.owner.apply(op))return limited;
        }
        ++m.revision;
        return accepted;
    } catch(const std::exception &){return failed;}
}

Verdict Authority::editObject(Seat &s,const Command &c) {
    using enum Verdict;
    if(c.action==Action::previewObjects) {
        if(!s.admin || !options.studio || seats.size()!=1)return denied;
        if(!c.placements || c.target>=c.placements->size())return invalid;
        try {
            auto config=options;config.resume=false;
            Authority clean(config);
            if(!clean.workshop->available())return unavailable;
            auto trial=std::make_unique<MaterialScene>(*c.placements);
            auto pose=trial->approach(unsigned(c.target));
            auto prepared=WorldImage::capture(*clean.land,options.regional);
            land.swap(clean.land);workshop.swap(clean.workshop);labs.swap(clean.labs);
            mills.swap(clean.mills);materials.swap(trial);
            source=std::move(prepared);fields={};settled={};
            structure=wet=leaves=detailDue=true;
            counters.physical=0;
            ++generation;++revision;
            s.pose=pose;
        } catch(const std::invalid_argument &) {return invalid;}
          catch(const std::exception &) {return failed;}
    } else if(!materials)return unavailable;
    else if(c.action==Action::objects) {
        if(c.target>=materials->view(s.id).items.size())return invalid;
        s.pose=materials->approach(unsigned(c.target));
    } else {
        if(s.departure || s.lab>=0)return unavailable;
        if(c.phase!=materials->revision())return conflict;
        Walker w{s.pose.eye,c.yaw,c.pitch};
        if(c.action==Action::depositObject)return materials->deliver(s.id,w)?accepted:unavailable;
        if(c.action==Action::reclaimObject)return materials->collect(s.id,w)?accepted:unavailable;
        auto hit=MaterialScene::target(materials->view(s.id),w);
        if(!hit || hit->id!=c.target || hit->cell!=c.cell)return conflict;
        if(c.action==Action::cutObject)return materials->cut(s.id,w,hit->id)?accepted:unavailable;
        std::array<Vec,capacity> eyes;
        for(size_t i=0;i<seats.size();++i)eyes[i]=seats[i].pose.eye;
        return materials->release(w,hit->id,{eyes.data(),seats.size()})?accepted:unavailable;
    }
    s.lab=-1;s.departure.reset();s.intent={};s.expiry=0;s.proof={};++s.visit;
    return accepted;
}
Verdict Authority::execute(Seat &s,const Command &c) {
    using enum Verdict;
    if(c.sequence<=s.lastCommand)return duplicate;
    if(c.sequence!=s.lastCommand+1)return invalid;
    s.lastCommand=c.sequence;
    if(c.generation!=generation || c.visit!=s.visit)return stale;
    if(!validAim(c.yaw,c.pitch))return invalid;
    auto &t=*land;
    Walker w{s.pose.eye,c.yaw,c.pitch};
    if((c.action>=Action::objects && c.action<=Action::depositObject) || c.action==Action::previewObjects)
        return editObject(s,c);
    if(c.action==Action::comparison || c.action==Action::inspectSize) {
        if(c.action==Action::inspectSize) {
            auto &bay=AuthoredScene::installed();
            if(!s.departure || c.target>=10+bay.instances.size())return invalid;
            if(c.target<10)s.pose=SizeComparison::view(unsigned(c.target));
            else {
                s.pose=bay.view(unsigned(c.target-10));
                s.pose.eye=s.pose.eye+SizeComparison::origin;
            }
        } else if(!s.departure) {
            s.departure=Seat::Departure{w,s.lab};
            s.lab=-1;
            s.pose=SizeComparison::view(0);
        } else {
            auto back=s.departure->pose;
            // Another player may have filled the original space while away.
            if(t.materialAt(back.eye)!=Rock::air || blocked(back.eye,back.eye)) {
                travel(s,Action::plot);
                return accepted;
            }
            s.pose=back;
            s.lab=s.departure->lab;
            s.departure.reset();
        }
        ++s.visit;
        s.intent={};s.expiry=0;
        return accepted;
    }
    if(s.departure && c.action!=Action::visit &&
       !(c.action>=Action::save && c.action<=Action::resume))return unavailable;
    if(c.action>=Action::mill)return hydraulics(s,c);
    if(c.action>=Action::workshop && c.action<=Action::cistern) {
        if(!workshop->available())return unavailable;
        travel(s,c.action);
        return accepted;
    }
    if(c.action>=Action::gather && c.action<=Action::decant) {
        if(s.lab>=0 || !workshop->available())return unavailable;
        if(c.phase!=workshop->revision())return conflict;
        std::array<Vec,capacity> positions;
        for(size_t i=0;i<seats.size();++i)positions[i]=seats[i].pose.eye;
        auto eyes=std::span(positions).first(seats.size());
        using Op=RiverHearth::Operation;
        try {
            bool ok=false;
            switch(c.action) {
            case Action::gather: {
                auto before=t.timber.logRevision();
                ok=workshop->gather(t,s.id,c.target,w,unsigned(c.cell[0]));
                if(before!=t.timber.logRevision())structure=leaves=true;
                break;
            }
            case Action::stone:ok=workshop->stone(t,s.id,w,c.cell,c.target,eyes);break;
            case Action::timber:ok=workshop->timber(s.id,w,eyes);break;
            case Action::process:ok=workshop->process(s.id,w,eyes);break;
            case Action::ignite:ok=workshop->operate(Op::fire,w,eyes);break;
            case Action::door:ok=workshop->operate(Op::door,w,eyes);break;
            case Action::damper:ok=workshop->operate(Op::flue,w,eyes);break;
            case Action::sash:ok=workshop->operate(Op::window,w,eyes);break;
            case Action::dose:ok=workshop->operate(Op::pour,w,eyes);break;
            case Action::valve:ok=workshop->operate(Op::valve,w,eyes);break;
            case Action::cup:ok=workshop->operate(Op::cup,w,eyes);break;
            case Action::decant:ok=workshop->operate(Op::decant,w,eyes);break;
            default:return invalid;
            }
            return ok?accepted:limited;
        } catch(const std::exception &){return failed;}
    }
    switch(c.action) {
    case Action::plot:case Action::water:case Action::oak:case Action::vista:
        travel(s,c.action);
        return accepted;
    case Action::visit: {
        if(!options.laboratories)return denied;
        int index=stationIndex(c.target);
        if(index<0)return invalid;
        // Resolve the initial readout before committing the visit. A failed
        // fixture cannot strand every subscriber during publication.
        try {(void)labs->inspect(unsigned(index));}
        catch(const std::exception &){return failed;}
        travel(s,c.action,index);
        return accepted;
    }
    case Action::operate:
        if(!options.laboratories || !s.admin)return denied;
        if(s.lab<0 || c.target!=unsigned(stations[s.lab].id) || length(w.eye-s.labOrigin)>12.)return unavailable;
        if(!labs->operate(unsigned(s.lab),c.phase))return limited;
        if(!c.phase) {
            // The replacement has its own stock and no connection to ordinary
            // inventory. Even a command already queued at another seat must
            // re-target the replacement explicitly after reset.
            for(auto &other:seats)if(other.lab==s.lab) {
                ++other.visit;
                other.intent={};other.expiry=0;
            }
        }
        return accepted;
    case Action::cut: case Action::restore: {
        if(t.eastern(w.eye) || t.nearFormation(w.eye) || t.basinTour(w.eye))return unavailable;
        auto hit=t.target(w);
        if((hit && (hit->region>=0 || hit->shaped || hit->passage)) ||
            t.usingChisel(w,hit) || t.localStock(w,hit))return unavailable;
        auto n=t.removed().size();
        if(c.phase!=n || c.target!=t.world().revision())return conflict;
        if(c.action==Action::cut) {
            if(!hit || hit->metres>14.)return unavailable;
            if(n>=8192)return limited;
            if(c.cell!=hit->cell)return conflict;
            if(workshop->protects(c.cell) || blocked(w.eye,w.eye+w.forward()*hit->metres))return conflict;
            for(auto &m:mills) {
                auto box=RiverMill::bounds(m.owner.definition());
                if(c.cell[0]+1>=box.lo.x && c.cell[0]<=box.hi.x &&
                   c.cell[2]+1>=box.lo.z && c.cell[2]<=box.hi.z)return conflict;
            }
            t.excavate(w);
        } else {
            if(!n || c.cell!=t.removed().back() || workshop->reserved(c.cell))return conflict;
            auto [x,y,z]=c.cell;
            if(length(w.eye-Vec{x+.5,y+.5+t.skin(x+.5,z+.5).shift(),z+.5})>14.)return unavailable;
            for(auto &other:seats)if(t.occupies(other.pose.eye,c.cell))return conflict;
            t.replace(w);
        }
        if(t.removed().size()==n)return limited;
        break;
    }
    case Action::chop:case Action::shake: {
        auto hit=HarvestTool::pick(t,*t.stand(),w);
        if(!hit)return unavailable;
        auto key=treeKey(t,hit->index);
        if(c.target!=key || c.phase!=phase(t,key))return conflict;
        if(t.timber.entries().size()>=4096 || t.timber.foliage.clouds().size()>63872)return limited;
        if(c.action==Action::shake) {
            if(hit->onLog || !t.timber.shed(t,hit->index))return limited;
        } else if(!(hit->onLog?t.timber.gather(key):t.chop(hit->index,hit->side)))return limited;
        break;
    }
    case Action::pour:case Action::recover: {
        if(length(w.eye-Vec{-205,52,-15})>25.)return unavailable;
        auto before=t.liquid()?t.liquid()->command():0;
        t.pump(c.action==Action::pour?12000.:0.);
        if(before==(t.liquid()?t.liquid()->command():0))return limited;
        break;
    }
    case Action::save:case Action::load:
        if(!s.admin)return denied;
        if(options.file.empty())return unavailable;
        try {if(c.action==Action::save)save();else load();}
        catch(const std::exception &){return failed;}
        return accepted;
    case Action::pause:case Action::suspend:case Action::resume:
        if(!s.admin)return denied;
        t.paused=c.action==Action::pause?!t.paused:c.action==Action::suspend;
        break;
    case Action::turn:
        if(!s.admin)return denied;
        t.timber.foliage.turn();
        break;
    case Action::step:
        if(!s.admin)return denied;
        if(!t.paused)return unavailable;
        simulate();
        return accepted;
    default:return invalid;
    }
    if(c.action==Action::pour || c.action==Action::recover)wet=true;
    else {
        structure=true;
        // Water checkpoints bind the exact geological revision.
        wet|=c.action==Action::cut || c.action==Action::restore;
        leaves|=c.action==Action::shake || c.action==Action::chop;
    }
    return accepted;
}

void Authority::simulate() {
    auto &t=*land;
    auto logs=t.timber.logRevision(),fall=t.timber.foliage.revision();
    bool moving=t.liquid() && t.liquid()->active();
    t.advance(true);
    if(workshop->active())workshop->advance();
    if(materials && materials->active())materials->advance();
    for(auto &m:mills)if(m.owner.active())m.owner.advance();
    labs->advance();
    ++counters.physical;
    wet|=moving;
    structure|=logs!=t.timber.logRevision();
    leaves|=fall!=t.timber.foliage.revision();
}
void Authority::tick() {
    auto start=Clock::now();
    ++counters.ticks;
    retireClosed();
    Id count=0;
    for(auto &s:seats) {
        auto in=s.link->drain(4);
        auto ack=in.confirmed;
        if(ack.generation==generation && ack.serial>s.proof.serial && ack.serial<=serial &&
           ack.revision<=revision) {s.proof=ack;++counters.confirmed;}
        if(in.look) {
            const auto &l=*in.look;
            if(l.generation==generation && l.visit==s.visit && l.serial>s.lastLook && validAim(l.yaw,l.pitch)
               && l.ahead>=-1 && l.ahead<=1 && l.right>=-1 && l.right<=1 && l.up>=-1 && l.up<=1) {
                s.intent=l;s.lastLook=l.serial;s.expiry=counters.ticks+12;
                s.pose.yaw=l.yaw;s.pose.pitch=l.pitch;
            }
        }
        for(const auto &c:in.commands) {
            auto result=execute(s,c);
            s.receipts.push_back({generation,c.sequence,c.action,result});
            if(result==Verdict::accepted)++counters.accepted;else ++counters.rejected;
            ++count;
        }
        auto &i=s.intent;
        if(s.expiry>counters.ticks && (i.ahead || i.right || i.up)) {
            auto old=s.pose.eye;
            if(s.departure) {
                old=AuthoredScene::walkingPosition(old-SizeComparison::origin)+SizeComparison::origin;
                s.pose.eye=old;
                SizeComparison::walk(s.pose,i.ahead,i.right,(i.fast?5.:2.4)*World::step);
                if(AuthoredScene::installed().blocks(s.pose.eye-SizeComparison::origin)) {
                    // A close-up can be just inside one stride of the table.
                    // Let the walker stand up even if the stride is blocked.
                    s.pose.eye=old;
                    s.pose.eye.y=SizeComparison::standing;
                }
            }
            else land->move(s.pose,i.ahead,i.right,i.up,(i.fast?24.:5.)*World::step);
            if(blocked(old,s.pose.eye))s.pose.eye=old;
            if(options.laboratories && s.lab<0) {
                s.lab=findStation(*land,s.pose.eye,s.labOrigin);
                if(s.lab>=0)++s.visit;
            }
        }
        if(s.lab>=0 && length(s.pose.eye-s.labOrigin)>12.) {
            s.lab=-1;
            ++s.visit;
            s.intent={};s.expiry=0;
        }
    }
    counters.commands+=count;
    counters.peakCommands=std::max(counters.peakCommands,count);
    if(!land->paused)simulate();
    counters.stepUs+=elapsed(start);
    counters.maxUs=std::max(counters.maxUs,elapsed(start));
}
bool Authority::urgent() const {
    return std::any_of(seats.begin(),seats.end(),[](const auto &s){return !s.receipts.empty();});
}
void Authority::timing(const CausalSchedule::Stats &c) {
    counters.debt=c.debt;counters.peakDebt=std::max(counters.peakDebt,c.debt);
    counters.late=c.late;counters.coalesced=c.coalesced;
}
void Authority::publish() {
    if(seats.empty())return;
    const auto *water=land->liquid();
    bool nearby=options.regional && (wet || detailDue) && water &&
        std::ranges::any_of(seats,[&](const Seat &s){return LocalFields::observes(*water,s.pose.eye);});
    if(structure || wet || leaves || (detailDue && nearby)) {
        auto start=Clock::now();
        if(structure || !options.regional)source=WorldImage::capture(*land,options.regional,source.get());
        if(options.regional) {
            // Invalidate old detail as soon as it changes. Restore on demand
            // even if the solver settled or paused while observers were away.
            WorldImage::refresh(fields,*land,wet || nearby,leaves,nearby,&settled);
            if(nearby)++counters.waterCopies;
            if(wet && water && !nearby)++counters.waterDeferred;
            detailDue=water && !fields.water;
        }
        if(structure || wet || leaves)++revision;
        ++counters.captures;
        structure=wet=leaves=false;
        counters.captureUs+=elapsed(start);
    }
    ++serial;
    using Tile=std::pair<int,int>;
    auto tile=[](const Seat &s){return Tile{int(std::floor(s.pose.eye.x/32)),int(std::floor(s.pose.eye.z/32))};};
    std::map<Tile,std::shared_ptr<const std::vector<Player>>> plans;
    for(auto &s:seats) {
        Tile key=tile(s);
        auto &plan=plans[key];
        if(!options.sharedPlans || !plan) {
            std::vector<Player> list;
            for(auto &other:seats) {
                auto k=tile(other);
                if(std::abs(k.first-key.first)<=1 && std::abs(k.second-key.second)<=1)
                    list.push_back({other.id,other.visit,other.pose});
            }
            plan=std::make_shared<const std::vector<Player>>(std::move(list));
            ++counters.plans;
        }
        auto f=std::make_shared<Frame>();
        f->stamp={generation,serial,revision};
        f->tick=counters.ticks;f->physical=counters.physical;f->debt=counters.debt;
        f->self={s.id,s.visit,s.pose};f->admin=s.admin;f->population=counters.population;
        f->workshop=workshop->view(s.pose.eye,s.id);
        if(materials && f->workshop.visible)f->objects=materials->view(s.id);
        f->authoring=options.studio && s.admin;
        f->millCount=unsigned(mills.size());
        if(!mills.empty()) {
            f->millIndex=closest(s.pose.eye);
            auto &m=mills[f->millIndex];
            f->carryingWater=std::ranges::any_of(mills,[&](auto &v){return v.carrier==s.id;});
            auto nearby=[&](const Mill &site) {
                return length(s.pose.eye-site.owner.definition().origin)<=RiverMill::visibility;
            };
            f->millVisible=nearby(m);
            if(f->millVisible) {
                f->millRevision=m.revision;
                f->waterWaiting=m.flask && !m.carrier;
                f->mill=m.owner.view();
                for(auto &site:mills)
                    if(&site!=&m && nearby(site))f->otherMills.push_back(site.owner.view());
            }
        }
        if(s.lab>=0) {
            f->station=s.lab;
            f->sample=labs->inspect(unsigned(s.lab));
            f->readings=readingsFor(unsigned(s.lab),f->sample);
        }
        f->nearby=plan;f->image=source;
        f->regional=options.regional;
        if(options.regional)f->fields=fields.select(s.pose);
        s.link->deliver(std::move(f),s.receipts);
        s.receipts.clear();
        ++counters.projections;
    }
    ++counters.frames;
}

Host::Host(Options config):options(std::move(config)),thread([this]{run();}) {}
Host::~Host() {
    {std::lock_guard guard(mutex);stopping=true;}
    signal.notify_one();
    thread.join();
}
Link Host::open(bool admin,Notification frames) {
    auto pipe=std::make_shared<Channel>(Notification{},std::move(frames));
    std::lock_guard guard(mutex);
    if(stopping || admissions.size()>=capacity)pipe->close(fault.empty()?"Host unavailable":fault);
    else {
        admissions.emplace_back(pipe,admin);
        signal.notify_one();
    }
    return pipe;
}
Metrics Host::metrics() const {std::lock_guard guard(mutex);return last;}
std::string Host::error() const {std::lock_guard guard(mutex);return fault;}
void Host::run() {
    // Error reporting must not extend a departed peer's mailbox lifetime.
    std::vector<std::weak_ptr<Channel>> links;
    std::string failure;
    try {
        Authority world(options);
        CausalSchedule schedule;
        Id lastPublication=CausalSchedule::never;
        auto publish=[&](Id time) {
            if(time!=lastPublication || world.urgent())world.publish();
            lastPublication=time;
        };
        CausalSchedule::Job changed;
        schedule.periodic(60,1,[&](Id due){
            world.tick();
            if(world.urgent())schedule.wake(changed,due);
        });
        changed=schedule.event(publish);
        schedule.periodic(options.publicationHz,1,publish,true);
        auto zero=Clock::now();
        for(;;) {
            std::vector<std::pair<Link,bool>> newSeats;
            {
                std::unique_lock lock(mutex);
                last=world.metrics();
                signal.wait_until(lock,zero+std::chrono::nanoseconds(schedule.nextDeadline()),
                                  [&]{return stopping || !admissions.empty();});
                if(stopping)break;
                newSeats.swap(admissions);
            }
            auto now=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-zero).count();
            if(!newSeats.empty()) {
                std::erase_if(links,[](auto &l){
                    auto p=l.lock();
                    return !p || p->closed.load();
                });
                for(auto &[pipe,admin]:newSeats) {
                    links.push_back(pipe);
                    world.join(pipe,admin);
                }
                schedule.wake(changed,now);
            }
            // A committed replacement starts from its saved physical clock.
            // Do not feed time spent reconstructing the retired generation
            // into the newly loaded one. Ordinary stalls still owe all work.
            auto paused=world.metrics().reloadNs;
            schedule.run(now);
            zero+=std::chrono::nanoseconds(world.metrics().reloadNs-paused);
            world.timing(schedule.stats());
        }
    } catch(const std::exception &e) {failure=e.what();}
    std::lock_guard guard(mutex);
    fault=failure;stopping=true;
    if(failure.empty())failure="Host stopped";
    for(auto &link:links)if(auto pipe=link.lock())pipe->close(failure);
    for(auto &seat:admissions)seat.first->close(failure);
}

bool Client::apply(Terrain &t,Walker &w) {
    auto batch=link->take();
    auto &f=batch.frame;
    if(!f || (frame && f->stamp.serial<=frame->stamp.serial))return false;
    bool reset=!frame || f->stamp.generation!=frame->stamp.generation;
    bool changed=reset || f->image!=frame->image;
    if(f->regional)f->image->apply(t,f->fields,changed?nullptr:&frame->fields,reset?nullptr:frame->image.get());
    else if(changed)f->image->apply(t);
    if(reset)result.reset();
    if(reset || f->self.visit!=frame->self.visit)w=f->self.pose;
    else w.eye=f->self.pose.eye;
    for(auto &receipt:batch.receipts)if(receipt.generation==f->stamp.generation)result=receipt;
    frame=std::move(f);
    link->confirm(frame->stamp);
    return true;
}
void Client::move(const Walker &w,int ahead,int right,int up,bool fast) {
    if(frame)link->steer({frame->stamp.generation,frame->self.visit,++lookSequence,
                          w.yaw,w.pitch,ahead,right,up,fast});
}
bool Client::act(Action a,Terrain &t,const Walker &w) {
    if(!frame)return false;
    Command c{frame->stamp.generation,frame->self.visit,sequence+1,a,w.yaw,w.pitch};
    if(a==Action::cut || a==Action::restore) {
        c.target=t.world().revision();
        c.phase=unsigned(t.removed().size());
        if(a==Action::cut) {
            if(auto hit=t.target(w))c.cell=hit->cell;
        } else if(c.phase)c.cell=t.removed().back();
    } else if(a>=Action::cutObject && a<=Action::depositObject && frame->objects) {
        c.phase=frame->objects->revision;
        if(auto h=MaterialScene::target(*frame->objects,w)) {c.target=h->id;c.cell=h->cell;}
    } else if(a>=Action::gather && a<=Action::decant) {
        c.phase=frame->workshop.revision;
        if(a==Action::stone && !t.removed().empty()) {
            c.cell=t.removed().back();
            auto [x,y,z]=c.cell;
            if(auto p=t.world().parcel(x,y,z))c.target=p->highWater();
        } else if(a==Action::gather) {
            if(auto hit=HarvestTool::pick(t,*t.stand(),w)) {
                c.target=treeKey(t,hit->index);
                if(auto it=t.timber.logs().find(c.target);it!=t.timber.logs().end())c.cell[0]=int(it->second.pieces);
            }
        }
    } else if(a>=Action::gate && a<=Action::collect) {
        c.target=frame->mill.definition.id;
        c.phase=frame->millRevision;
    } else if(a==Action::deliver) {
        c.phase=frame->workshop.revision;
    } else if(a==Action::chop || a==Action::shake) {
        if(auto hit=HarvestTool::pick(t,*t.stand(),w)) {
            c.target=treeKey(t,hit->index);
            c.phase=phase(t,c.target);
        }
    }
    return submit(c);
}
bool Client::objects(unsigned index,const Walker &w) {
    if(!frame || index>=MaterialScene::capacity)return false;
    return submit({frame->stamp.generation,frame->self.visit,sequence+1,Action::objects,w.yaw,w.pitch,{},index});
}
bool Client::previewObjects(MaterialScene::Plan plan,unsigned selected,const Walker &w) {
    if(!frame || !frame->authoring || selected>=plan.size() || plan.size()>MaterialScene::capacity)return false;
    Command cmd{frame->stamp.generation,frame->self.visit,sequence+1,Action::previewObjects,w.yaw,w.pitch};
    cmd.target=selected;
    cmd.placements=std::make_shared<const MaterialScene::Plan>(std::move(plan));
    return submit(std::move(cmd));
}
bool Client::previewMills(std::vector<RiverMill::Definition> definitions,unsigned selected,const Walker &w) {
    if(!frame || !frame->authoring || selected>=definitions.size() || definitions.size()>RiverMill::capacity)return false;
    Command cmd{frame->stamp.generation,frame->self.visit,sequence+1,Action::previewMills,w.yaw,w.pitch};
    cmd.target=selected;
    cmd.draft=std::make_shared<const std::vector<RiverMill::Definition>>(std::move(definitions));
    return submit(std::move(cmd));
}
bool Client::visit(unsigned index,Terrain &,const Walker &w) {
    if(!frame || index>=stations.size())return false;
    return submit({frame->stamp.generation,frame->self.visit,sequence+1,Action::visit,
                   w.yaw,w.pitch,{},unsigned(stations[index].id)});
}
bool Client::inspectSize(unsigned choice,const Walker &w) {
    if(!frame || choice>=10+AuthoredScene::installed().instances.size() ||
       !SizeComparison::contains(frame->self.pose.eye))return false;
    return submit({frame->stamp.generation,frame->self.visit,sequence+1,Action::inspectSize,
                   w.yaw,w.pitch,{},choice});
}
bool Client::operate(int key,Terrain &,const Walker &w) {
    if(!frame || frame->station<0 || key<0 || key>127)return false;
    return submit({frame->stamp.generation,frame->self.visit,sequence+1,Action::operate,
                   w.yaw,w.pitch,{},unsigned(stations[frame->station].id),unsigned(key)});
}
bool Client::submit(Command c) {
    if(!link->send(c))return false;
    ++sequence;
    return true;
}
} // namespace clearing::shared
