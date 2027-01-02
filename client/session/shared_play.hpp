#pragma once
#include "session_net.hpp"
#include "harvest_view.hpp"
#include "workshop_view.hpp"
#include "eye_playback.hpp"
#include "mill_studio.hpp"
#include "object_studio.hpp"
#include "room_studio.hpp"
#include <chrono>
#include <iostream>
#include <bit>
#include <charconv>

namespace clearing::shared {
inline std::uint16_t parsePort(std::string_view address) {
    if(address.starts_with("127.0.0.1:"))address.remove_prefix(10);
    else if(address.starts_with("localhost:"))address.remove_prefix(10);
    std::uint16_t port{};
    auto end=address.data()+address.size();
    auto [next,ec]=std::from_chars(address.data(),end,port);
    if(ec!=std::errc() || next!=end || !port)
        throw std::invalid_argument("--connect accepts a local port or 127.0.0.1:port");
    return port;
}

// Presentation adapter only. No save paths, authority pointers or mutable
// model references cross the command channel.
class SharedPlay {
    std::unique_ptr<Host> local;
    std::unique_ptr<Remote> remote;
    std::unique_ptr<Listener> listener;
    std::jthread service;
    bool busy{};
    unsigned intentTick{};
    unsigned nextObject{};
    std::array<int,4> lastInput{};
    EyePlayback playback;
    std::chrono::steady_clock::time_point lastDraw{};
    Vec lastEye{};
    std::map<unsigned,unsigned> published;
    WorkshopScene scene;
    MillScenes millScene;
    MillStudio studio;
    ObjectStudio objectStudio;
    unsigned detail{};
    bool creative{};
    std::filesystem::path roomPath;
    unsigned nextPlacement{};
    bool atMill() const {
        return client.frame && client.frame->millVisible &&
            length(client.frame->self.pose.eye-client.frame->mill.definition.origin)<18.;
    }
    bool atWorkshop() const {
        return client.frame && client.frame->workshop.visible &&
            length(client.frame->self.pose.eye-client.frame->workshop.origin)<24.;
    }
public:
    Client client;
    RoomStudio room;
    unsigned fieldStart() const {return scene.fieldStart();}
    Vec renderEye(const Terrain &terrain) {
        auto &f=*client.frame;
        auto now=std::chrono::steady_clock::now();
        double elapsed=std::chrono::duration<double>(now-lastDraw).count();
        lastDraw=now;
        auto eye=f.self.pose.eye;
        // Walking from a close-up puts you back in the aisle immediately.
        bool cut=comparing() && eye.y==SizeComparison::standing && lastEye.y!=eye.y;
        lastEye=eye;
        auto p=playback.sample(f.stamp.generation,f.self.visit,f.tick,eye,elapsed/World::step,cut);
        if(p==eye || comparing())return p;
        if(terrain.materialAt(p)!=Rock::air || scene.obstructed(f.workshop,p) ||
           (f.millVisible && millScene.obstructed(f.mill,p)) ||
           std::ranges::any_of(f.otherMills,[&](auto &v){return millScene.obstructed(v,p);})) {
            playback={};
            return eye;
        }
        return p;
    }
    bool comparing() const {
        return client.frame && SizeComparison::contains(client.frame->self.pose.eye);
    }
    static constexpr int linkX=795,linkY=77,linkWidth=215;
    bool click(auto &g,int x,int y) {
        if(!g.show || !client.frame)return false;
        if(room.active)return false;
        if(auto k=objectStudio.click(x,y)) {key(g,k);return true;}
        if(auto k=studio.click(x,y)) {key(g,k);return true;}
        if(editing())return false;
        int top=comparing()?14:linkY;
        if(x>=linkX && x<linkX+linkWidth && y>=top && y<top+28) {
            key(g,'0');
            return true;
        }
        if(comparing() && y>=528 && y<562 && x>=12 && x<1012 && (x-12)%100<96) {
            int id=(x-12)/100;
            key(g,id==9?VK_SPACE:'1'+id);
            return true;
        }
        return false;
    }
    auto objects(unsigned base) {return scene.objects(base,creative);}
    const preview::TerrainInstallation *installation(preview::Vulkan &renderer) {
        if(client.frame && client.frame->millVisible) {
            auto &f=*client.frame;
            if(!f.workshop.visible || length(f.self.pose.eye-f.mill.definition.origin)<
                length(f.self.pose.eye-f.workshop.origin))return millScene.project(f.mill,f.otherMills);
        }
        if(!client.frame || !client.frame->workshop.visible)return nullptr;
        auto wick=room.wick();
        float t=wick.y>0?float(.001*(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count()%600000)):0;
        bool rocks=room.active && room.stones.active;
        auto &draft=rocks?room.stones.scene:room.active?room.image:client.frame->objects;
        auto &plants=room.garden;
        unsigned floraMode=rocks?512:0;
        if(creative && room.active && !rocks && plants.visible()){
            if(plants.dirty){
                preview::Vulkan::Write write{fieldStart()-botany::capacity,plants.words()};
                auto t0=std::chrono::steady_clock::now();
                renderer.uploadWords({&write,1});
                auto &extra=plants.crowns();
                if(!extra.empty()){
                    preview::Vulkan::Write trees{fieldStart()-botany::capacity-botany::treeCapacity,extra};
                    renderer.uploadWords({&trees,1});
                }
                auto dt=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0);
                std::cout<<"Plant upload bytes "<<(extra.size()+plants.words().size())*4
                         <<" mapped write ms "<<dt.count()<<std::endl;
                plants.dirty=false;
            }
            floraMode=plants.crowns().empty()?32:plants.outline?224:96;
            if(plants.mature())floraMode|=256u;
        }
        scene.upload(renderer,draft,detail+floraMode+(room.active && room.ground?16u:0u),room.dusk(),wick,t,rocks?&room.stones.scales:nullptr);
        return scene.project(client.frame->workshop,draft);
    }
    bool editing() const {return studio.active() || objectStudio.active();}
    SharedPlay(std::uint16_t port,bool listen,Options options,Terrain &terrain)
        :local(port && !listen?nullptr:std::make_unique<Host>(options)),
         remote(port && !listen?std::make_unique<Remote>(port,terrain):nullptr),
         studio(options),objectStudio(options),
         creative(options.studio),roomPath(options.file.parent_path()),
         client(remote?remote->channel():local->open(true)) {
        if(listen) {
            listener=std::make_unique<Listener>(*local,port);
            service=std::jthread([this](std::stop_token end){
                try {
                    while(!end.stop_requested())listener->service();
                } catch(const std::exception &e) {client.channel()->close(e.what());}
            });
        }
    }
    ~SharedPlay() {
        if(service.joinable()) {service.request_stop();service.join();}
    }

    // The private host keeps running while a comparison has the display.
    // On return the new renderer needs a complete view, including tree tags.
    void forgetView() {
        published.clear();
        playback={};
        client.frame.reset();
    }
    void visit(unsigned index,auto &g) {
        room.leave();objectStudio.leave();
        studio.play();
        busy=!client.visit(index,*g.terrain,g.player);
    }
    void key(auto &g,int k) {
        if(k=='H'){g.show=!g.show;return;}
        if(k==VK_F12){g.capture=true;return;}
        if(k==VK_F2 && atWorkshop()){detail=(detail+1)%9;return;}
        if(room.active){room.key(k,*g.terrain);return;}
        if(k=='V' && objectStudio.active()){room.begin(roomPath);return;}
        if(studio.active() && k==VK_NEXT && client.frame && client.frame->authoring) {
            studio.play();objectStudio.open(client,g.player);return;
        }
        if(objectStudio.active() && k==VK_PRIOR) {
            objectStudio.leave();studio.handle(client,*g.terrain,g.player,VK_F6);return;
        }
        if(objectStudio.handle(client,g.player,k) ||
           (!objectStudio.selected() && studio.handle(client,*g.terrain,g.player,k))) {
            if(k==VK_F6)g.show=true;
            return;
        }
        if(k==VK_NEXT || k==VK_PRIOR) {
            unsigned count=client.frame && client.frame->objects?unsigned(client.frame->objects->items.size()):1;
            unsigned index=k==VK_PRIOR?0:nextPlacement%count;
            busy=!client.objects(index,g.player);
            if(!busy)nextPlacement=index+1;
            return;
        }
        if(k==VK_F1 || k==VK_F2 || k==VK_OEM_4 || k==VK_OEM_6) {
            busy=!client.act(k==VK_F1 || k==VK_OEM_4?Action::mill:Action::millNext,*g.terrain,g.player);
            return;
        }
        if(k=='0') {
            busy=!client.act(Action::comparison,*g.terrain,g.player);
            return;
        }
        if(comparing()) {
            if(k=='O') {
                unsigned count=unsigned(AuthoredScene::installed().instances.size());
                if(count) {
                    busy=!client.inspectSize(10+nextObject%count,g.player);
                    if(!busy)nextObject=(nextObject+1)%count;
                }
                return;
            }
            if(k==VK_SPACE || (k>='1' && k<='9')) {
                busy=!client.inspectSize(k==VK_SPACE?0:unsigned(k-'0'),g.player);
                return;
            }
            if(k!='P' && k!=VK_F5 && k!=VK_F9 && k!='N')return;
        }
        if(auto &f=client.frame;f && f->station>=0 && (k<'1' || k>'9') && k!='P' && k!='N' && k!=VK_F5 && k!=VK_F9) {
            auto &s=stations.at(f->station);
            if(f->admin && (k==VK_BACK || k==VK_SPACE || (k<=127 && s.keys.find(char(k))!=std::string_view::npos)))
                busy=!client.operate(k==VK_BACK?0:k,*g.terrain,g.player);
            return;
        }
        Action value;
        switch(k) {
        case VK_DELETE:value=Action::cutObject;break;
        case VK_END:value=Action::dropObject;break;
        case VK_INSERT:value=Action::reclaimObject;break;
        case VK_HOME:value=Action::depositObject;break;
        case '1':value=Action::plot;break;
        case '2':value=Action::oak;break;
        case '3':value=Action::water;break;
        case '4':value=Action::vista;break;
        case '5':value=Action::workshop;break;
        case '6':value=Action::bench;break;
        case '7':value=Action::leftPier;break;
        case '8':value=Action::rightPier;break;
        case '9':value=Action::cistern;break;
        case 'Z':value=Action::valve;break;
        case 'G':value=atWorkshop()?Action::deliver:Action::gather;break;
        case 'V':value=atMill()?Action::clutch:Action::timber;break;
        case 'Y':value=Action::stone;break;
        case 'J':value=Action::process;break;
        case 'I':value=Action::ignite;break;
        case 'O':value=Action::door;break;
        case 'K':value=Action::damper;break;
        case 'M':value=Action::sash;break;
        case 'U':value=Action::dose;break;
        case 'X':value=atMill()?Action::gate:Action::cut;break;
        case 'R':value=Action::restore;break;
        case 'C':value=atMill()?Action::brake:Action::chop;break;
        case 'L':value=atMill()?Action::loadMill:Action::shake;break;
        case 'F':value=atWorkshop()?Action::decant:Action::pour;break;
        case 'T':value=atMill()?Action::collect:atWorkshop()?Action::cup:Action::recover;break;
        case 'B':value=Action::turn;break;
        case 'P':value=Action::pause;break;
        case 'N':value=Action::step;break;
        case VK_F5:value=Action::save;break;
        case VK_F9:value=Action::load;break;
        case VK_F11:value=Action::advanceMill;break;
        default:return;
        }
        busy=!client.act(value,*g.terrain,g.player);
    }
    void tick(auto &g) {
        auto &t=*g.terrain;
        auto &w=g.player;
        auto old=client.frame;
        if(client.apply(t,w)) {
            studio.finish(client);
            objectStudio.finish(client);
            auto &f=*client.frame;
            bool reset=!old || f.stamp.generation!=old->stamp.generation;
            if(reset || old->self.visit!=f.self.visit)
                t.exact=length(w.eye-Vec{-205,52,-15})<30.;
            if(reset){g.logPacket.clear();g.litterView.clear();}
            if(reset || f.image!=old->image) {
                auto stand=t.stand();
                std::map<unsigned,unsigned> tags;
                auto tag=[&](Id id,unsigned i) {
                    auto species=stand->trees.at(i).species;
                    tags[i]=HarvestTool::tag(species,t.timber.cut(id))|(t.timber.foliage.stage(id)<<24);
                };
                for(auto &[id,cut]:t.timber.entries())tag(id,cut.index);
                for(auto &[id,source]:t.timber.foliage.sources())tag(id,source.index);
                for(auto &[index,v]:published)if(!tags.contains(index))
                    g.axe.pending[stand->speciesWord(index)]=stand->trees.at(index).species;
                for(auto &[index,v]:tags)if(!published.contains(index) || published.at(index)!=v)
                    g.axe.pending[stand->speciesWord(index)]=v;
                published.swap(tags);
            }
        }
        auto &keys=g.keys;
        if(room.active){room.move((keys['D']-keys['A'])*.018);return;}
        if(!editing()) {
            w.yaw+=(keys[VK_RIGHT]-keys[VK_LEFT])*.024;
            w.pitch=std::clamp(w.pitch+(keys[VK_UP]-keys[VK_DOWN])*.019,-1.48,1.48);
        }
        std::array<int,4> input{keys['W']-keys['S'],keys['D']-keys['A'],keys['E']-keys['Q'],keys[VK_SHIFT]};
        if((intentTick++&1)==0 || input!=lastInput)
            client.move(w,input[0],input[1],input[2],input[3]);
        lastInput=input;
    }
    unsigned surveyors(auto &out,const Terrain &land) const {
        if(!client.frame)return 0;
        unsigned used=0;
        // Up to fifteen other seats. The last slot is always available
        // for the surveyed station. Only committed samples drive the dials.
        if(client.frame->station>=0) {
            auto &site=stations.at(client.frame->station);
            auto &sample=client.frame->sample;
            auto &m=out[used++];
            double x=site.x+.5,z=site.z+.5;
            m.centre[0]=float(x);
            m.centre[1]=float(land.supportHeight(x,z)+4.);
            m.centre[2]=float(z+4.);
            m.phase=-1.f;
            m.speed=sample.failed?-1.f:sample.running?1.f:0.f;
            auto &v=sample.values;
            if(site.id==Trial::wheel || site.id==Trial::feedback || site.id==Trial::governor) {
                m.phase=-2.f;
                m.normal[0]=float(v[2]/1500.);
                m.normal[1]=float(std::fmod(v[0],6.283185307179586));
                m.normal[2]=float(v[3]/1500.);
            } else {
                // Signed channels on a symmetric, saturating dial.
                for(int i=0;i<3;++i)m.normal[i]=float(std::atan(v[i])*.6366197723675813);
            }
        }
        for(auto &other:*client.frame->nearby) {
            if(other.id==client.frame->self.id || used>=out.size())continue;
            auto &m=out[used++];
            for(int i=0;i<3;++i) {
                m.centre[i]=float(other.pose.eye[i]-(comparing()?SizeComparison::origin[i]:0.));
                m.normal[i]=float(other.pose.forward()[i]);
            }
            m.phase=float(other.id%2);
        }
        return used;
    }
    void hud(const Terrain &t,auto line) const {
        constexpr auto cream=RGB(250,247,229),mint=RGB(141,237,212),sand=RGB(255,204,130);
        auto &f=client.frame;
        if(client.channel()->closed) {
            line(14,14,sand,"Session ended    /    %.68s    /    Esc for menu",client.channel()->error().c_str());
            return;
        }
        if(!f) {line(14,14,mint,"%s","Riverlands    /    Joining the survey...");return;}
        if(atWorkshop()){
            constexpr const char *styles[]{"Authored","Uniform","Original","Shared 2D","Shared 3D","Hybrid","Coarse 16 mm","Filtered","Fine 2 mm"};
            line(14,534,mint,"F2 Object detail   /   %s",styles[detail]);
        }
        if(room.active)return room.hud(line);
        if(studio.active())return studio.hud(line);
        if(objectStudio.active())return objectStudio.hud(line);
        auto u=[](Id n){return static_cast<unsigned long long>(n);};
        line(14,14,mint,"%s    /    P%llu    /    %u online    /    %u nearby    /    %s",
             f->authoring?"Studio  F6 Edit":listener?"Hosting":local?"Embedded":"Local TCP",u(f->self.id),f->population,unsigned(f->nearby->size()-1),
             t.paused?"Paused":"Live");
        auto &site=f->workshop;
        line(14,44,cream,"Free earth %u m3    Timber %.3f m3    River %.1f L    Cart %s",
             unsigned(t.removed().size())-site.usedParcels,t.timber.stock()-site.usedTimber,f->fields.litres,
             site.carryingRock?"earth":site.carryingWood?"beam":site.busy?"in use":"empty");
        line(730,14,cream,"World %llu    Step %llu",u(f->stamp.generation),u(f->physical));
        if(f->debt)line(730,44,sand,"Behind %llu steps",u(f->debt));
        if(busy)line(14,74,sand,"%s","Command queue full");
        else if(client.result) {
            auto r=*client.result;
            line(14,74,r.result==Verdict::accepted?mint:sand,"%s   /   %s",name(r.action),name(r.result));
        }
        if(f->station>=0) {
            auto &s=stations.at(f->station);
            line(14,118,mint,"%s    /    %s",s.title,s.ids);
            for(unsigned i=0;i<f->readings.size();++i)
                line(14,166+30*i,cream,"%.75s",f->readings[i].c_str());
            if(f->admin) {
                line(14,424,sand,"%s",s.controls);
                line(14,454,cream,"%s","Space Run or pause trial    Backspace Reset trial    P Pause world    N Step    F5 Save    F9 Load");
            } else line(14,454,sand,"%s","Observing    /    Host controls the experiment");
            line(14,504,mint,"%s","1-4 Riverlands    5-9 Workshop    F10 World Laboratory    H Hide    Esc Menu");
            return;
        }
        if(atMill()) {
            auto &v=f->mill;
            auto on=[](bool b){return b?"on":"off";};
            line(14,105,mint,"Mill #%u   /   %u of %u     Source %.2f L    In transit %.2f L    Basin %.2f L",
                v.definition.id,f->millIndex+1,f->millCount,v.upstreamKg,v.transitKg,v.downstreamKg);
            line(14,135,cream,"Gate %.0f mm    Out %.2f L/s    In %.2f L/s    Rotor %.2f rpm    Work %.1f J",
                v.gateLift*1000,v.flowKg,v.arrivalKg,v.speed*30/std::numbers::pi,v.loadJ);
            line(14,424,sand,"X Gate %s    C Brake %s    V Clutch %s    L Load %s    9 Cistern    G Deliver",
                 v.gate?"open":"closed",on(v.brake),on(v.clutch),on(v.load));
            auto message=f->carryingWater?"Carrying 250 mL. Take it to the workshop cistern.":
                f->waterWaiting?"T Retrieve 250 mL from rack":v.gate?"Close the gate before collecting water.":
                v.transitKg>0?"Waiting for the race to clear.":"T Collect 250 mL from basin";
            line(14,454,cream,"%s",message);
            if(f->admin)line(14,484,cream,"%s","P Pause    N Single step    F11 Advance 60 paused steps    F5 Save    F9 Load");
            line(14,514,mint,"%s","F1 First mill    F2 Next mill    1 Dig site    5 Workshop    F10 Laboratory    H Hide    Esc Menu");
            return;
        }
        if(atWorkshop()) {
            auto &r=site.hearth;
            auto open=[](bool value){return value?"open":"closed";};
            Vec pos=f->self.pose.eye-site.origin;
            if(f->objects) {
                auto &v=*f->objects;
                if(auto hit=MaterialScene::target(v,f->self.pose);hit && pos.x>2.5 && pos.z<-.5) {
                    auto &p=*std::ranges::find_if(v.items,[&](auto &i){return i.pose.id==hit->id;});
                    auto &d=MaterialScene::library().definitions.at(hit->definition);
                    line(14,105,mint,"#%u    %s    %.4f kg    %u cuts    %s",p.pose.id,d.file.c_str(),p.kg,
                        unsigned(p.cuts.size()),p.supported?"On support":p.speed<0?"Falling":"Settled");
                    auto slot=inspection::materialIndex(hit->word);
                    auto kind=MaterialScene::binding(hit->definition,slot);
                    line(14,135,cream,"Target %s    Cell %d %d %d    %.3f m    %.0f kg/m3",
                        MaterialScene::acquire(hit->definition)->labels.at(slot).c_str(),hit->cell[0],hit->cell[1],hit->cell[2],hit->distance,
                        MaterialScene::density(kind));
                    if(v.source)line(14,165,cream,"Parcel from #%u    %s",v.source,
                        v.carrying?"In hand":v.waiting?"Waiting at source":"With another player");
                    line(14,440,sand,"%s","Delete  Cut and carry    End  Release support    PgUp First    PgDn Next");
                    line(14,470,cream,"Rack %.5f kg     Parcel %.5f kg     %s",v.storedKg,v.parcelKg,
                         v.carrying?"5 then Home to deposit":v.waiting?"Insert to reclaim at source":"Aim at a surface");
                    line(14,505,mint,"%s","P Pause    N Step    F5 Save    F9 Load    F10 Laboratory    H Hide");
                    return;
                }
                line(14,198,mint,"Salvage %.5f kg    %s",v.storedKg,
                     v.carrying?"5 then Home to deposit parcel":v.waiting?"Insert at source to reclaim":"PgUp / PgDn   Workshop objects");
            }
            if(pos.x>3 && pos.z>.1) {
                line(14,105,mint,"Tank %.3f kg    Flow %.3f kg/s    Missed %.3f kg",r.reservoirKg,r.flowKg,r.missedKg);
                line(14,135,cream,"Cup %.3f kg    Pan %.3f kg    Transferred %.3f kg",r.cupKg,r.panKg,r.transferKg);
                line(14,165,sand,"%s",f->carryingWater?"G Deliver 250 mL to cistern":"F1 Mill    T Collect 250 mL    9 Return    G Deliver");
                line(14,484,sand,"T %s    Z %s valve    6 Range then F Pour cup",
                     r.cup?"Return cup to shelf":"Move cup under tap",r.valve?"Close":"Open");
            } else if(pos.z>.1) {
                line(14,105,mint,"Fuel %.2f MJ    %.2f kW    Plate %.1f C    Room %.1f C",r.fuelJ*1e-6,r.watts*.001,r.plateC,r.roomC);
                line(14,135,cream,"O2 %.2f%%    Smoke %.4f    Flue out %.2f L/s",r.oxygen*100.,r.smoke,-r.shaftFlow*1000.);
                line(14,165,cream,"Pan %.3f kg    Cup %.3f kg    Doses %u",r.panKg,r.cupKg,r.doses);
                line(14,484,sand,"I %s    K Flue %s    O Door %s    M Sash %s    U Dose    F Pour cup",
                     r.burning?"Extinguish":"Ignite",open(r.flue),open(r.door),open(r.window));
            } else {
                line(14,105,cream,"Piers %d/2    Beam %s    Bench %d    Hand %d    Firebox %d",
                    int(site.blocks[0]!=Rock::air)+int(site.blocks[1]!=Rock::air),site.bridge?"placed":"absent",
                    std::popcount(r.benchMask),std::popcount(r.handMask),std::popcount(r.fireMask));
                line(14,135,cream,"Beams consumed %u    Spare %s    J %s",site.spentBeams,
                     site.queued?"ready":"empty",site.queued?"Use spare after burnout":"Queue a carried beam");
                const char *step=!r.received?(site.carryingWood?"J Deliver beam":"2 Oak then G Gather beam"):
                    r.handMask?"J Load firebox":r.benchMask?"J Take stick":r.billet?"J Split billet":
                    r.made<Timber::count?"J Saw billet":"Beam processed";
                line(14,484,sand,"V %s beam    %s    O Door %s    7 / 8 Piers then Y Place or lift earth",
                     site.bridge?"Lift":"Place",step,open(r.door));
            }
            line(14,514,mint,"%s","1-4 Riverlands    5 Workshop    6 Range    9 Cistern    H Hide    F10 Laboratory    Esc Menu");
            return;
        }
        const char *guide=site.carryingWood?"5 Workshop    J Deliver to sawbench    V Place beam across two piers":
            site.carryingRock?"7 / 8 Piers    Y Place earth    1 Dig site    Y Return to stock":
            "1 Dig site    X Dig    Y Take earth    R Restore      2 Oak    C Axe x4    L Leaves    2 then G Gather";
        line(14,424,sand,"%s",guide);
        if(f->millCount)line(14,394,mint,"F1 Mill    F2 Next mill    %s",f->carryingWater?"9 Cistern then G Deliver 250 mL":"T Collect water at a mill");
        if(f->admin)line(14,454,sand,"%s","Host    P Pause    N Step    B Wind    F5 Save    F9 Load");
        line(14,484,cream,"%s","3 River    F Fill    T Recover    4 Overlook    5 Workshop    6 Range    7 / 8 Piers    9 Cistern");
        line(14,514,mint,"%s","WASD Fly    E / Q Up or down    Shift Fast    Drag to look    F3 Stats    H Hide    F10 Laboratory    Esc Menu");
    }
};
} // namespace clearing::shared
