#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include "clearing.hpp"
#include "heat_lab.hpp"
#include "draft_site.hpp"
#include "mechanical_lab.hpp"
#include "gear_lab.hpp"
#include "train_lab.hpp"
#include "peg_lab.hpp"
#include "yaw_lab.hpp"
#include "mill_lab.hpp"
#include "block_lab.hpp"
#include "spill_lab.hpp"
#include "natural_lab.hpp"
#include "terrain.hpp"
#include "sun_bounds.hpp"
#include "canopy.hpp"
#include "forest.hpp"
#include "harvest_view.hpp"
#include "shared_play.hpp"
#include "front_end.hpp"
#include "station_view.hpp"
#include "ground_cover.hpp"
#include "litter_view.hpp"
#include "riverlands.hpp"
#include "geography.hpp"
#include "strata_view.hpp"
#include "basin_view.hpp"
#include "water_view.hpp"
#include "rock_site.hpp"
#include "pipe_lab.hpp"
#include "lever_lab.hpp"
#include "sluice_lab.hpp"
#include "wheel_lab.hpp"
#include "traction_lab.hpp"
#include "impact_lab.hpp"
#include <numbers>
#include "heat_array.hpp"
#include "inspection.hpp"
#include "yard.hpp"
#include "../../examples/sculpt_arch.hpp"
#include "../../examples/sculpt_oak.hpp"
#include <utility>
#include "preview.hpp"
#include "profiler.hpp"
#include "pacing.hpp"
#include "village_view.hpp"
#include "village_lights.hpp"
#include "carpentry.hpp"
#include "windows_audio.hpp"
#include "station_sound.hpp"
#include <chrono>
#include <charconv>
#include <bit>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <thread>

namespace clearing {
using preview::Vulkan;
constexpr int width = Vulkan::width, height = Vulkan::height;
constexpr int layoutWidth = 1024, layoutHeight = 576;
static_assert(width * layoutHeight == height * layoutWidth && width % 8 == 0 && height % 8 == 0);
namespace {
struct Yard;
struct Inspection {
    std::unique_ptr<Yard> yard;
    using Path=inspection::Path;
    Path path=Path::native,requested=Path::native;
    inspection::Assets source;
    std::filesystem::path root;
    std::array<preview::IndexRange,3> ranges{};
    std::vector<preview::IndexRange> draws;
    double loadMs{},buildMs{},uploadMs{};
    size_t meshBytes{},triangles{};
    int view=1, pairs=1, mode=0;
    float sun=1.01f;
    bool shadow=true, changed=true;
    size_t bytes{};
    std::vector<float> poses;
    size_t treeBytes{};
    // Preorder bounds over contiguous groups of neighbouring placements.
    // Preserve draw order for equal-depth hits. Negative first means branch.
    void bounds(std::vector<float> &packed,size_t begin,size_t end) const {
        auto node=packed.size();
        packed.insert(packed.end(),{1e6f,1e6f,1e6f,-1,-1e6f,-1e6f,-1e6f,0});
        for(size_t i=begin;i<end;++i) {
            size_t id=yard ? 0 : size_t(poses[i*4+3])*8;
            auto &w=source.words;
            for(unsigned j=0;j<3;++j) {
                float lo=poses[i*4+j]+float(int32_t(w[id+j]))/float(w[id+3]);
                float hi=lo+float(w[id+4+j]*16)/float(w[id+3]);
                packed[node+j]=std::min(packed[node+j],lo-.0001f);
                packed[node+4+j]=std::max(packed[node+4+j],hi+.0001f);
            }
        }
        if(end-begin<=2) packed[node+3]=float(begin);
        else {
            size_t mid=begin+2*((end-begin+1)/4);
            bounds(packed,begin,mid);
            bounds(packed,mid,end);
        }
        packed[node+7]=float(packed.size()/4);
    }
    void focus(Walker &player, int preset) {
        changed=true;
        view=preset;
        // The walker's positive Z faces into the screen. Asset Z faces out.
        switch (view) {
        case 1: player=Walker{{1.50,1.62,-2.55},-.58,-.28}; break;
        case 2: player=Walker{{-3.80,1.58,-2.04},.52,-.235}; break;
        case 3: player=Walker{{0,1.65,-4.04},0,0}; break;
        case 4: player=Walker{{2.35,3.12,-4.55},-.56,-.38}; break;
        case 5: player=Walker{{.89,1.28,-.87},-.60,-.44}; break;
        case 6: player=Walker{{-1.30,1.55,2.64},2.68,-.25}; break;
        case 7: player=Walker{{-2.52,2.35,-.54},.67,-.27}; break;
        }
    }
    void repeat(Walker &player) {
        pairs=pairs==1 ? 4 : pairs==4 ? 12 : 1;
        focus(player,4);
        if (pairs>1)
            player=Walker{{pairs==4 ? 3.7 : 6.8,pairs==4 ? 4.8 : 7.5,pairs==4 ? -6.1 : -8.4},-.53,-.48};
    }
    void publish(Vulkan &renderer, Profiler &profile) {
        if (requested!=path) {
            auto start=Profiler::Clock::now();
            inspection::Surfaces s;
            if (inspection::rasterized(requested))
                s=inspection::buildSurfaces(source,requested,root);
            buildMs=Profiler::elapsed(start);
            start=Profiler::Clock::now();
            renderer.uploadMesh(s.mesh);
            uploadMs=Profiler::elapsed(start);
            ranges=s.ranges;
            meshBytes=s.mesh.bytes();
            triangles=s.mesh.indices.size()/3;
            profile.pending.upload+=meshBytes;
            path=requested;
            changed=true;
        }
        if (!changed) return;
        poses.clear();
        if (view==3 || view==7)
            poses={-2.35f,.2f,0,2};
        else {
            int columns=pairs==12 ? 4 : pairs==4 ? 2 : 1;
            for (int i=0;i<pairs;++i) {
                float x=float(i%columns-columns/2)*4.6f, z=float(i/columns)*-3.5f;
                poses.insert(poses.end(),{x,0,z,0,x-2.25f,0,z-.65f,1});
            }
        }
        treeBytes=0;
        if(path==Path::tree) {
            auto packed=poses;
            bounds(packed,0,poses.size()/4);
            treeBytes=(packed.size()-poses.size())*4;
            profile.pending.placement+=renderer.uploadSamples(packed,{},true);
        } else profile.pending.placement+=renderer.uploadSamples(poses,{},true);
        draws.clear();
        if(inspection::rasterized(path))
            for(size_t i=3;i<poses.size();i+=4) draws.push_back(ranges.at(size_t(poses[i])));
        changed=false;
    }
};
#include "yard_view.inl"
// Repeatable positions from the underground survey. The sight lines
// bracket the entrance and tunnel since the original headings are unknown.
void caveView(Terrain &t,Walker &w,unsigned pose) {
    t.visit(w,1);
    t.exact=false;
    t.diagnostic=0;
    t.torch=2;
    w={pose<4?Vec{22.5,-8.1,761.7}:Vec{-284.9,3.6,444.3},1.57079632679*(pose%4),-.10};
}
struct Game {
    unsigned cavePose{};
    unsigned westPose{},atlasSeed{};
    bool atlasOrganic{};
    Geology::Layout atlasLayout{};
    bool worldMap{};
    unsigned mapLayer{};
    explicit Game(Style provider) : style(provider) {
        world.stove.emplace();
        resetContacts();
    }
    void resetContacts() {
        world.contact = {};
        world.plateRate = 0;
        world.contact.links = world.range() ? 6 : 4; // adjacent fixed plates share two side faces
        for (int s = 0; s <= Hearth::shelf; ++s)
            if (world.stove->top(s) >= 0)
                --world.contact.links;
    }
    Style style;
    Profiler profile;
    std::optional<Inspection> inspection;
    std::unique_ptr<DraftSite> site;
    std::optional<MechanicalLab> machine;
    std::optional<GearLab> gearLab;
    std::optional<PegLab> peg;
    std::optional<YawLab> yawLab;
    std::optional<MillLab> mill;
    std::optional<BlockLab> blocks;
    std::optional<LeverLab> lever;
    std::optional<SluiceLab> sluice;
    std::optional<WheelLab> wheel;
    std::optional<PipeLab> pipeLab;
    std::optional<SpillLab> spill;
    std::optional<NaturalLab> valley;
    std::unique_ptr<Terrain> terrain;
    Terrain::Stream terrainStream;
    bool predictTerrain{};
    bool retainSun{};
    bool canopyBins{};
    std::unique_ptr<shared::SharedPlay> session;
    std::shared_ptr<const forest::Stand> grove;
    HarvestTool axe;
    std::optional<Vec> logCloseup;
    forest::LogPacket logPacket;
    LitterView litterView;
    flora::Cover cover;
    int plantStudy{}; // observer controls for --terrain-study only
    bool treeLibraryUploaded{};
    unsigned biomePose{},wildPose{1};
    bool inspectCrown{};
    std::unique_ptr<Geography> geography;
#include "geography_keys.inl"
    // The player camera stays local to this window.
    Walker rockCamera{{.15,2.45,-3.8},-.02,-.12};
    bool rockView{},stoneDirty=true;
    unsigned stoneNodes{};
    std::optional<Vec> priorEye;
    double renderFraction=1;
    static std::filesystem::path terrainDir() {
        auto dir=_wgetenv(L"SPATIAL_SAVE_DIR"),local=_wgetenv(L"LOCALAPPDATA");
        if(!dir && !local)throw std::runtime_error("no save directory");
        auto path=dir?std::filesystem::path(dir):std::filesystem::path(local)/"SpatialEngine"/"Saves";
        return path/"Terrain";
    }
    void rockKey(int k) {
        auto &specimen=terrain->limestone;
        auto &rockPaused=terrain->limestonePaused;
        auto &site=*specimen;
        if(k=='1')rockCamera={{.15,2.45,-3.8},-.02,-.12};
        if(k=='2')rockCamera={{.75,2.95,3.70},-2.88,-.71};
        if(k=='3')rockCamera={{0,5.8,-1.7},0,-1.1};
        if(k=='P')rockPaused=!rockPaused;
        if(k=='N'){rockPaused=true;site.advance();}
        if(k=='X' || k=='R') {
            bool changed=site.edit(site.revision(),k=='X');
            stoneDirty|=changed;
            notice=changed?(site.cut()?"Notch cut    Limestone moved to stock":"Limestone returned"):
                           (site.cut()?"Already open":"Already closed");
            until=GetTickCount64()+1500;
        }
        if(k==VK_HOME || k=='U') {
            specimen.emplace(k=='U');
            stoneDirty=true;
            rockPaused=false;
        }
        if(k==VK_F5 || k==VK_F9) {
            try {
                auto file=terrainDir()/(style==Style::grid?"rock-grid.srv":"rock-mesh.srv");
                if(k==VK_F5) {
                    std::filesystem::create_directories(file.parent_path());
                    save::publish(file,site.checkpoint());
                    notice="Limestone pools saved";
                } else {
                    site=examples::RockSite::restore(save::read(file));
                    stoneDirty=true;
                    rockPaused=true;
                    notice="Restored pools    P Resume";
                }
            } catch(const std::exception &) {notice=k==VK_F9?"No valid pools save":"Save failed";}
            until=GetTickCount64()+1700;
        }
    }
    unsigned mapPages() const {
        return terrain->world().riverlands()?8:terrain->uplands->divided()?7:terrain->world().organic()?6:3;
    }
    void surveyFlight(double x,double z,double lift,double yaw,double pitch) {
        // Select an unobstructed flight position without editing its site.
        x=std::clamp(x,-1992.,1992.);z=std::clamp(z,-1992.,1992.);
        auto &g=terrain->world();
        if(Uplands::contains({x,0,z}))terrain->uplands->admit(g);
        terrain->visit(player,1);
        double y=terrain->supportHeight(x,z);
        terrain->torch=0;
        terrain->exact=false;
        player={{x,std::min(550.,std::max(y,spatial::Riverlands::stage(z))+lift),z},yaw,pitch};
        worldMap=false;
        priorEye.reset();
    }
    void riverTour(int k) {
        spatial::Riverlands plan{terrain->world().regionSeed()};
        switch(k) {
        case 'L':surveyFlight(-161,1878,99,2.75,-.205);break;
        case 'R':surveyFlight(plan.course(-403)-88,-403,92,-.28,-.46);break;
        case 'A':surveyFlight(-538,-820,268,-2.87,-.39);break;
        case 'O':surveyFlight(-1532,-296,37,.65,-.35);break;
        case 'B':surveyFlight(1329,-845,155,2.89,-.4);break;
        case 'W':surveyFlight(-1749,1992,73,2.49,-.48);break;
        case 'G':surveyFlight(981.5,1955.5,1.57,2.83,-.18);break;
        case 'T':{
            double z=1810.;
            while(z<1884. && plan.at(-1543.5,z).marshPool>2.4)z+=.5;
            surveyFlight(-1543.5,z,1.52,.92,-.23);
            break;
        }
        case 'F':surveyFlight(-1532.5,-296.5,1.55,.65,-.25);break;
        case 'E':surveyFlight(-521.5,-237.5,1.5,-.33,-.28);break;
        case 'S':surveyFlight(1420.5,-409.5,1.58,-1.65,-.19);break;
        }
    }
    void terrainKey(int k) {
        // Capture the current frame, including any edit refusal.
        if(k==VK_F12) {capture=true;return;}
        priorEye.reset();
        until=0;
        bool west=terrain->world().regionSeed()!=0 && !rockView;
        if(west && k==VK_OEM_3) {
            worldMap=!worldMap;
            return;
        }
        if(worldMap) {
            if(terrain->world().riverlands() && k>='A' && k<='Z' && std::strchr("LRAOBWGTFES",k)) {
                riverTour(k);
            } else if(k=='J' && terrain->world().organic()) {
                terrain->visitEast(player,13);worldMap=false;
            } else if(k>='1' && k<='9') {
                westPose=k-'1';
                terrain->visitWest(player,westPose);
                worldMap=false;
            } else if(k==VK_TAB)mapLayer=(mapLayer+1)%mapPages();
            else if(k=='M' && terrain->uplands->divided()) {
                terrain->visitEast(player,6);worldMap=false;
            }
            else if(k=='P')terrain->paused=!terrain->paused;
            else if(k==VK_PRIOR || k==VK_HOME) {
                worldMap=false;
                if(k==VK_PRIOR)terrain->visitEast(player,0);
                else terrain->visit(player,1);
            }
            return;
        }
        if(k=='H') show=!show;
        else if(k==VK_F6) {
            if(!terrain->limestone) {
                terrain->limestone.emplace();
                stoneDirty=true;
            }
            rockView=!rockView;
        }
        else if(rockView)rockKey(k);
        else if((k=='L' || k=='B' || k=='J') && keys[VK_CONTROL] && terrain->world().riverlands() && !terrain->section) {
            if(k=='B') {
                auto &f=terrain->timber.foliage;
                f.turn();
                notice=f.wind().x<0?"Leaf wind reversed":f.wind().x>0?"Leaf wind restored":"Leaf wind calm";
            } else {
                notice=k=='L'?axe.shake(*terrain,player):axe.trace(*terrain,player);
                logCloseup.reset();
            }
            until=GetTickCount64()+1800;
        }
        else if(k=='K' && keys[VK_CONTROL] && terrain->world().riverlands()) {
            // Two reproducible approaches in the reference survey. No forced
            // contact or edit. Both stems still have to be struck in reach.
            auto population=terrain->stand();
            bool peer=keys[VK_SHIFT];
            unsigned index=peer?6182:6432;
            if(terrain->world().regionSeed()==3701 && population && index<population->trees.size()
                    && population->trees[index].species==forest::pine) {
                auto &tree=population->trees[index];
                terrain->visitScenic(player,HarvestTool::approach(*terrain,tree,unsigned(peer)),.65);
                axe.inspect(*terrain,*population,index);
                biomePose=forest::pine+1;
                logCloseup=axe.settled?std::optional{player.eye}:std::nullopt;
                notice=peer?"Lower pine    Ctrl+K  First pine":"First pine    Ctrl+Shift+K  Lower pine";
            } else notice="Paired pine approaches use seed 3701";
            until=GetTickCount64()+2000;
        }
        else if(k=='X' && keys[VK_CONTROL] && terrain->world().riverlands()) {
            auto start=Profiler::Clock::now();
            bool assisted=logCloseup && *logCloseup==player.eye && axe.settled;
            auto previous=axe.selected;
            auto pieces=axe.pieces;
            notice=axe.strike(*terrain,player);
            // A recut can swing the crown through the close-up. Return the
            // assisted camera to the side, leaving free-flight poses alone.
            if(assisted && previous && axe.selected==previous && axe.pieces+1==pieces) {
                auto &tree=grove->trees.at(*previous);
                auto pose=HarvestTool::frame(*terrain,tree);
                terrain->visitScenic(player,HarvestTool::overview(tree,pose,axe.cut.side),.65);
                logCloseup.reset();
            }
            profile.pending.edit+=Profiler::elapsed(start);
            until=GetTickCount64()+1800;
        }
        else if(west && k==VK_PRIOR && keys[VK_SHIFT]) {
            westPose=0;
            terrain->visitWest(player,westPose);
        }
        else if(west && player.eye.x< -500 && !terrain->atReach(player) &&
                (k==VK_OEM_COMMA || k==VK_OEM_PERIOD)) {
            westPose=(westPose+(k==VK_OEM_PERIOD?1:Geology::westViews-1))%Geology::westViews;
            terrain->visitWest(player,westPose);
        }
        else if((k==VK_OEM_1 || k==VK_OEM_7) && terrain->uplands &&
                terrain->uplands->profile()==Uplands::Recipe::wild && grove) {
            auto &east=*terrain->uplands;
            east.admit(terrain->world());
            if(k==VK_OEM_7){
                auto view=east.land().landmark(wildPose++%formations::Landscape::landmarks);
                terrain->visitScenic(player,view);
                notice=view.name;
            }else{
                bool detail=keys[VK_SHIFT];
                bool chopping=keys[VK_CONTROL] && terrain->world().riverlands();
                auto species=detail || chopping?(biomePose?biomePose-1:0)%forest::heather:biomePose++%forest::heather;
                auto population=terrain->stand();
                auto index=population->focus[species];
                if(chopping && axe.selected && (axe.cut.stage==Harvest::stump ||
                        axe.nearby(player.eye,population->trees.at(*axe.selected))))index=int(*axe.selected);
                if(!chopping)axe.selected.reset();
                if(index<0){notice="No stand in this climate";until=GetTickCount64()+1800;return;}
                auto &tree=population->trees[index];
                double r=tree.scale;
                if(chopping) {
                    if(tree.species>=forest::reed){notice="Choose a woody tree with ;";until=GetTickCount64()+1800;return;}
                    biomePose=unsigned(tree.species)+1;
                    terrain->visitScenic(player,HarvestTool::approach(*terrain,tree),.65);
                    axe.inspect(*terrain,*population,index);
                    logCloseup=axe.settled?std::optional{player.eye}:std::nullopt;
                }
                else if(detail)terrain->visitScenic(player,population->inspect(tree.species,inspectCrown),.5);
                else terrain->visitScenic(player,{population->viewpoint[tree.species],
                        tree.p+Vec{0,75*r,0},forest::names[tree.species]});
                inspectCrown=detail && !inspectCrown;
                notice=chopping?(axe.log?(axe.settled?"Ctrl+X  Cut the settled log":"Watch the fall    Ctrl+; once settled"):
                    axe.cut.stage==Harvest::stump?"Already harvested":"Ctrl+X  Chop the lower trunk"):forest::names[tree.species];
            }
            until=GetTickCount64()+1800;
        }
        else if(k=='0' && keys[VK_SHIFT]) {
            if(terrain->visitGallery(player))westPose=7;
            else {notice="Dry gallery unavailable on this survey";until=GetTickCount64()+1600;}
        }
        else if(terrain->atGallery(player.eye) && (k=='B' || k=='U' || k=='Y' || k=='F' || k=='T' || k=='O' || k=='K')) {
            auto &s=*terrain->gallery;
            if(k=='F')notice=s.release()?"Tracer released":"Pulse spent    Reload a pre-release save";
            else if(k=='T') {s.wind(-s.wind());notice="Reversed wind";}
            else if(k=='O') {
                for(int i=0;i<1800;++i)terrain->advance(true);
                notice="Advanced all sites by 30 s";
            } else if(k=='K'){
                s.isolateBlind(!s.isolated());notice=s.isolated()?"Side branch sealed":"Side branch open";
            } else {
                auto port=k=='B'?Terrain::Gallery::north:k=='U'?Terrain::Gallery::south:Terrain::Gallery::shaft;
                s.seal(port,!s.sealed(port));notice=s.sealed(port)?"Shutter closed":"Shutter open";
            }
            until=GetTickCount64()+1600;
        }
        else if(k=='0' && !keys[VK_CONTROL] && terrain->uplands && terrain->uplands->crown) {
            auto &s=*terrain->uplands->crown;
            auto p=s.point(s.pass);
            auto v=s.point(s.downstream)-s.point(s.receiver);
            double r=1./std::max(1.,std::hypot(v.x,v.z));
            // Look upstream from the lower bank of a potentially steep ravine.
            auto &u=*terrain->uplands;
            u.admit(terrain->world());
            auto eye=p+Vec{0,18,0};
            double best=1e9;
            for(double offset:{0.,-4.,4.,-8.,8.}) {
                auto q=p+Vec{(v.x*11-v.z*offset)*r,11,(v.z*11+v.x*offset)*r};
                double rise=0;
                for(double f:{.2,.4,.6,.8,1.}) {
                    auto a=p+(q-p)*f;
                    rise=std::max(rise,(u.top(a.x,a.z)-a.y+1.5)/f);
                }
                if(rise>=best)continue;
                best=rise;eye=q+Vec{0,rise,0};
            }
            terrain->visitScenic(player,{eye,p,"Crown spill"});
        }
        else if(terrain->uplands && terrain->uplands->atCrown(player.eye) &&
                (k=='B' || k=='U' || k=='F' || k=='K' || k=='O')) {
            auto &u=*terrain->uplands;
            auto &s=*u.crown;
            if(k=='B' || k=='U')notice=u.earthwork(k=='U',terrain->beforeSlice?terrain->beforeSlice->eye:player.eye,terrain->lantern);
            else if(k=='F') {
                s.feeding=s.source!=s.receiver && s.reserve()>0 && !s.feeding;
                notice=s.feeding?"Crown spring open":"Crown spring closed";
            } else if(k=='K')notice=s.recover()?"Crown water returned":"Resume suspended regions first";
            else {
                for(int i=0;i<1800;++i)terrain->advance(true);
                notice="Advanced all terrain sites by 30 s";
            }
            until=GetTickCount64()+1500;
        }
        else if(k=='J' && terrain->world().organic())terrain->visitEast(player,13);
        else if(terrain->uplands && terrain->uplands->atHollow(player.eye) &&
                (k=='B' || k=='U' || k=='F' || k=='K' || k=='O')) {
            auto &u=*terrain->uplands;
            if(k=='B' || k=='U')notice=u.trench(k=='U',terrain->beforeSlice?terrain->beforeSlice->eye:player.eye,terrain->lantern);
            else if(k=='F') {
                auto &s=*u.hollow;
                s.feeding=s.reserve()>0 && !s.feeding;
                notice=s.feeding?"Spring open":"Spring closed";
            } else if(k=='K')notice=u.hollow->recover()?"Recovered all hollow water":"Resume suspended regions first";
            else {
                for(int step=0;step<7200;++step)terrain->advance(true);
                notice="Advanced terrain sites by 120 s";
            }
            until=GetTickCount64()+1500;
        }
        else if(k==VK_OEM_5)caveView(*terrain,player,cavePose++%8);
        else if(k==VK_PRIOR) {
            if(terrain->uplands)terrain->visitEast(player,0);
            else {notice="Earlier survey    Start fresh for the eastern ranges";until=GetTickCount64()+2200;}
        }
        else if(terrain->eastern(player.eye) && k==VK_SPACE) {
            if(terrain->uplands->fork()) {
                unsigned i=terrain->landmark>=Terrain::forkMark?terrain->landmark-Terrain::forkMark+1:0;
                terrain->visitFork(player,i);
            } else {notice="Earlier survey    Start fresh for Dry Fork";until=GetTickCount64()+2000;}
        }
        else if(terrain->atFork(player.eye) && terrain->uplands->connected() &&
                (k=='B' || k=='U' || k=='Y')) {
            auto eye=terrain->beforeSlice?terrain->beforeSlice->eye:player.eye;
            notice=terrain->uplands->deltaKey(k,eye,terrain->lantern);
            until=GetTickCount64()+2200;
        }
        else if(terrain->atFork(player.eye) && (k=='F' || k=='T' || k=='R' || k=='K' ||
                                               k=='V' || k=='X' || k=='O')) {
            auto &reach=*terrain->uplands->fork();
            if(k=='X')reach.toggleGate();
            else if(k=='V')reach.toggleBranch();
            else if(k=='T')reach.stop();
            else if(k=='K')reach.recover();
            else if(k=='O') {
                for(unsigned i=0;i<300;++i)terrain->advance(true);
                notice="Advanced all terrain sites by 5 s";until=GetTickCount64()+1100;
            } else if(!reach.release(k=='R')) {
                notice="Feed unavailable    K to recover water";until=GetTickCount64()+2000;
            }
        }
        else if(terrain->eastern(player.eye) && (k==VK_OEM_COMMA || k==VK_OEM_PERIOD || k==VK_TAB)) {
            unsigned i=terrain->landmark>=54 && terrain->landmark<Terrain::forkMark?terrain->landmark-54:0;
            terrain->visitEast(player,k==VK_TAB?1:i+(k==VK_OEM_PERIOD?1:terrain->uplands->tourLength()-1));
        }
        else if(terrain->tarns(player.eye) && (k=='F' || k=='U' || k=='Y' || k=='T' ||
                k==VK_OEM_4 || k==VK_OEM_6)) {
            unsigned side=k=='F' || k=='T'?0:k=='U' || k=='Y'?1:2;
            double amount=side==2?100000:1000000;
            if(k=='T' || k=='Y' || k==VK_OEM_4)amount=-amount;
            if(!terrain->uplands->pump(side,amount)) {
                notice="No transfer    Check capacity and reserve";until=GetTickCount64()+1700;
            }
        }
        else if(k==VK_NEXT && terrain->hasBasin()) {
            notice=terrain->visitChamber(player);
            if(*notice)until=GetTickCount64()+2000;
        }
        else if(terrain->chamberView(player.eye) && (k=='F' || k=='U' || k=='K' || k=='O' ||
                (terrain->flood() && (k==VK_OEM_4 || k==VK_OEM_6)))) {
            if(k=='O')notice=terrain->lowerOutlet();
            else if(k=='U')notice=terrain->charge(375,1);
            else notice=terrain->charge(k=='K'?0:k=='F'?5000:k==VK_OEM_4?-250:250);
            if(*notice)until=GetTickCount64()+1400;
        }
        else if(terrain->chamberView(player.eye) &&
                (k=='T' || k=='Y' || k==VK_OEM_4 || k==VK_OEM_6)) {
            if(k=='T') {
                if(!terrain->section)terrain->toggleSection(player);
                terrain->centreChamber(player,!terrain->sideSlice);
            } else if(k=='Y')terrain->wedgeChisel=!terrain->wedgeChisel;
            else {
                terrain->depthSteps=std::clamp(terrain->depthSteps+(k==VK_OEM_4?-1:1),0,32);
                terrain->survey->update(*terrain->basin(),terrain->stage());
            }
        }
        else if(k==VK_RETURN && terrain->hasBasin())terrain->visit(player,30);
        else if(k==VK_END && terrain->hasBasin())
            terrain->visit(player,terrain->landmark>=41 && terrain->landmark<44?terrain->landmark+1:41);
        else if(k==VK_INSERT && terrain->hasBasin())
            terrain->visit(player,terrain->landmark>=45 && terrain->landmark<48?terrain->landmark+1:45);
        else if(k==VK_DELETE && terrain->hasBasin()) {
            terrain->visit(player,terrain->landmark>=49 && terrain->landmark<52?terrain->landmark+1:49);
            if(!terrain->basin()->outcrop()) {
                notice="Earlier survey    Start fresh for the outcrop";
                until=GetTickCount64()+2200;
            }
        }
        else if(k=='V' && !terrain->section && terrain->usingChisel(player,terrain->target(player)))
            terrain->ordinaryTool();
        else if(k=='Y' && terrain->usingChisel(player,terrain->target(player))) {
            if(!terrain->basin()->wedges()) {
                notice="Earlier survey    Start fresh for wedges";
                until=GetTickCount64()+2200;
            } else if(!terrain->section)terrain->wedgeChisel=!terrain->wedgeChisel;
        }
        else if(k=='T' && terrain->usingChisel(player,terrain->target(player)) && terrain->basin()->overlapping()) {
            if(terrain->section)terrain->sideSlice=!terrain->sideSlice;
            else terrain->centeredChisel=!terrain->centeredChisel;
        }
        else if((k==VK_OEM_4 || k==VK_OEM_6) && terrain->usingChisel(player,terrain->target(player))) {
            auto &level=terrain->chiselLevel;
            if(k==VK_OEM_4 && level<6)++level;
            if(k==VK_OEM_6 && level)--level;
        }
        else if(k==VK_TAB && terrain->basinTour(player.eye))terrain->visit(player,35);
        else if(terrain->atWall(player.eye) && (k==VK_OEM_4 || k==VK_OEM_6 ||
                k==VK_OEM_MINUS || k==VK_OEM_PLUS || k=='T' || k=='Y')) {
            using A=Terrain::Adjust;
            notice=terrain->adjust(k==VK_OEM_4?A::narrower:k==VK_OEM_6?A::wider:
                k==VK_OEM_MINUS?A::lower:k==VK_OEM_PLUS?A::higher:k=='T'?A::sill:A::crown);
            if(*notice)until=GetTickCount64()+1400;
        }
        else if(k=='9' && !keys[VK_SHIFT]) terrain->visit(player,20);
        else if(terrain->basinTour(player.eye) && !terrain->touring(player.eye) &&
                (k==VK_OEM_COMMA || k==VK_OEM_PERIOD))
            terrain->visit(player,30+((terrain->landmark>=30?terrain->landmark-30:0)+(k==VK_OEM_COMMA?10:1))%11);
        else if((terrain->touring(player.eye) || terrain->nearFormation(player.eye)) &&
                (k==VK_OEM_COMMA || k==VK_OEM_PERIOD))
            terrain->visit(player,20+((terrain->landmark>=20?terrain->landmark-20:0)+(k==VK_OEM_COMMA?7:1))%8);
        else if((k>='0' && k<='9') || k==VK_HOME) terrain->visit(player,k==VK_HOME?1:k-'0');
        else if(k=='P') terrain->paused=!terrain->paused;
        else if(k=='N') {terrain->paused=true;terrain->advance(true);}
        else if(k=='I') terrain->ledger=!terrain->ledger;
        else if(k==VK_F7 || k==VK_F8 || k==VK_F11)
            terrain->visit(player,k==VK_F7?17:k==VK_F8?18:19);
        else if(terrain->windField() && (k==VK_OEM_COMMA || k==VK_OEM_PERIOD || k==VK_OEM_MINUS)) {
            Vec v=terrain->windField()->wind();
            if(k==VK_OEM_COMMA)v=v*(-1);
            else if(k==VK_OEM_PERIOD)v={v.z,0,-v.x};
            else v=length(v)==0?terrain_air_site::wind:length(v)<6?v*2:Vec{};
            terrain->wind(v);
        }
        else if(k==VK_OEM_2)terrain->streams=!terrain->streams;
        else if(k=='Z') terrain->visit(player,14);
        else if(terrain->atReach(player) && (k=='O' || k=='K')) terrain->visit(player,k=='O'?15:16);
        else if(k=='K') terrain->visit(player,10);
        else if(terrain->atReach(player) && (k=='V' || k==VK_SPACE || k==VK_TAB)) {
            notice=terrain->earthworks(player,k=='V'?reach::Plan::bypass:
                k==VK_TAB?reach::Plan::barrier:reach::Plan::channel);
            until=GetTickCount64()+2300;
        }
        else if(k=='J' || k=='V' || k=='O') terrain->visit(player,k=='J'?11:k=='V'?12:13);
        else if(k=='B') terrain->diagnostic=(terrain->diagnostic+1)%10;
        else if(k=='M' && (terrain->basinTour(player.eye) || terrain->touring(player.eye) || terrain->localStock(player,terrain->target(player))) && terrain->formation())
            terrain->flatFacets=!terrain->flatFacets;
        else if(k=='M') terrain->exact=!terrain->exact;
        else if(k=='C') terrain->toggleSection(player);
        else if(k=='L') terrain->torch=(terrain->torch+1)%3;
        else if(k==VK_F1 && !terrain->section)terrain->lantern=player.eye;
        else if(k==VK_BACK)terrain->lantern.reset();
        else if(k=='G' && !terrain->section) {
            terrain->follow=!terrain->follow;
            if(terrain->follow) terrain->move(player,0,0,0,0);
        } else if(k=='X' || k=='R' || k==VK_F5 || k==VK_F9 || k=='F' || k=='T' ||
                  k=='U' || k=='Y' || k==VK_OEM_4 || k==VK_OEM_6) {
            try {
                if(k=='X') notice=terrain->excavate(player);
                else if(k=='R') notice=terrain->replace(player);
                else if(k=='U' || k=='Y') notice=terrain->pump(k=='U'?14000:-3000,true);
                else if(k=='F' || k=='T' || k==VK_OEM_4 || k==VK_OEM_6)
                    notice=terrain->pump(k=='F'?(terrain->atReach(player)?19000:12000):k=='T'?0:k==VK_OEM_4?-3000:3000);
                else {
                    auto path=terrainDir();
                    auto file=path/(style==Style::grid?"grid.srv":"mesh.srv");
                    if(k==VK_F5) {
                        std::filesystem::create_directories(path);
                        save::publish(file,terrain->checkpoint(player),nullptr,save::Budget::largeField);
                        notice="Terrain saved";
                    } else {
                        *terrain=Terrain::restore(save::read(file,save::Budget::largeField),player);
                        axe={};logCloseup.reset();
                        cover.invalidate();
                        stoneDirty=true;
                        mapLayer=terrain->world().riverlands()?7:0;
                        notice=terrain->eastern(player.eye)?"Restored landscape and water":
                            terrain->chamberView(player.eye)?"Restored chamber and water":
                            terrain->nearOutcrop(player.eye) && terrain->basin()->wedges()?
                            "Restored terrain    PgDn Chamber":"Restored terrain and survey position";
                    }
                }
            } catch(const std::exception &) {notice=k==VK_F9?"No valid terrain save":k=='F'||k=='U'||k==VK_OEM_6?"Unsupported basin geometry":"Operation failed";}
            until=GetTickCount64()+1700;
        }
    }
    unsigned valleyUploaded=~0u;
    std::optional<TractionLab> traction;
    std::optional<ImpactLab> impact;
    std::optional<TrainLab> train;
    bool workbench() const {return pipeLab || lever || sluice || wheel || spill || valley || traction || impact;}
    bool pairedLab() const {return workbench() || blocks || mill || yawLab || peg || train || gearLab;}
    // Called only for pairedLab(). Keep controls and save selection in sync.
    auto withPair(auto visit) {
        if(pipeLab) return visit(*pipeLab,"PipeLab");
        if(lever) return visit(*lever,"LeverLab");
        if(sluice) return visit(*sluice,"SluiceLab");
        if(wheel) return visit(*wheel,wheel->governorLab()?"GovernorLab":"WaterwheelLab");
        if(spill) return visit(*spill,"SpillLab");
        if(valley) return visit(*valley,"NaturalWaterLab");
        if(traction) return visit(*traction,"TractionLab");
        if(impact) return visit(*impact,"ImpactLab");
        if(blocks) return visit(*blocks,"BlockLab");
        if(mill) return visit(*mill,"MillLabRolling");
        if(yawLab) return visit(*yawLab,"YawLab");
        if(peg) return visit(*peg,peg->field()?"SailLab":peg->perpendicular()?"CrossLab":"PegLab");
        if(train) return visit(*train,"TrainLab");
        return visit(*gearLab,gearLab->solver()?"ContactLab":"GearLab");
    }
    bool canStep() const {return pairedLab() && (!gearLab || gearLab->solver());}
    Vec trainAngles{};
    unsigned trainMarks{};
    bool contactSlow{},lastContact{};
    unsigned slowTick{};
    void gearTick() {
        try {
            auto step=[&](auto &lab) {
                if(!lab.resting()) dirty=true;
                lab.advance();
            };
            if(pipeLab) step(*pipeLab);
            else if(lever) step(*lever);
            else if(sluice) step(*sluice);
            else if(wheel) step(*wheel);
            else if(spill) step(*spill);
            else if(valley) {
                step(*valley);
                if(valley->beam() && valley->beam()->finished()) paused=true;
            }
            else if(traction) step(*traction);
            else if(impact) {
                step(*impact);
                if(impact->resting()) paused=true;
            }
            else if(blocks) {
                if(!blocks->body().resting()) dirty=true;
                blocks->advance();
            } else if(mill) {mill->advance();dirty=true;}
            else if(yawLab) {yawLab->advance();dirty=true;}
            else if(peg) peg->advance();
            else if(train) train->advance();
            else gearLab->advance();
        }
        catch(const std::invalid_argument &) {
            paused=true;
            notice="Solver limit   /   Home to restart";
            until=GetTickCount64()+4000;
        }
    }
    double lastB{};
    unsigned gearView{};
    void viewPair() {
        constexpr double views[][3]={{-.32,-.235,1.45},{0,0,1.39},{-1.20,-.39,1.68},{-.14,-1.36,1.65},{-.06,-.06,.78}};
        auto &v=views[gearView];
        player.yaw=v[0];
        player.pitch=v[1];
        distance=v[2];
        if(valley) {
            auto pose=valley->view(gearView);
            player.yaw=pose.yaw;player.pitch=pose.pitch;distance=pose.distance;
        } else if(workbench()) {
            constexpr double pipes[][3]={{-.12,-.19,3.10},{0,0,3.04},{-.68,-.33,3.34},
                                         {-.21,-.16,1.65},{.46,-.32,1.18}};
            constexpr double levers[][3]={{-.17,-.17,2.68},{0,0,2.6},{-.78,-.27,2.84},
                                          {-.26,-.13,.88},{.37,-.20,.98}};
            constexpr double gates[][3]={{-.19,-.18,3.39},{0,0,3.26},{.63,-.53,3.55},
                                         {-.14,-.13,1.05},{-.24,-.21,1.63}};
            constexpr double trays[][3]={{-.18,-.52,2.86},{0,-1.39,2.8},{.71,-.60,3.18},
                                         {-.73,-.27,1.32},{0,-.78,1.58}};
            constexpr double lanes[][3]={{-.11,-.13,2.74},{0,0,2.74},{-.55,-.22,3.18},
                                         {-.23,-.17,.895},{.66,-.32,1.06}};
            constexpr double impacts[][3]={{-.13,-.17,1.94},{0,0,1.82},{-.78,-.41,2.25},
                                           {-.28,-1.25,1.90},{.40,-.23,.72}};
            constexpr double pyramids[][3]={{-.47,-.48,2.86},{0,-.22,2.24},{-.78,-.71,2.94},
                                            {0,-1.41,2.79},{.4,-.66,.85}};
            constexpr double ramps[][3]={{-.15,-.16,2.32},{0,0,2.28},{-.70,-.38,2.44},
                                         {.26,-.26,1.18},{.07,-.12,.87}};
            constexpr double inclines[][3]={{-.08,-.105,2.32},{0,0,2.3},{-.62,-.36,2.62},
                                            {.45,-.27,2.4},{.07,-.12,.87}};
            constexpr double stockViews[][3]={{-.18,-.86,2.72},{0,-1.42,3.31},{.37,-.29,2.52},
                                              {-.8,-.54,2.37},{.09,-.8,1.43}};
            constexpr double wheels[][3]={{-.21,-.21,3.23},{0,0,3.05},{.68,-.45,3.32},
                                          {-.23,-.16,1.14},{.25,-.19,1.36}};
            auto &pose=wheel?wheels[gearView]:pipeLab?pipes[gearView]:lever?levers[gearView]:sluice?gates[gearView]:
                       spill?trays[gearView]:impact && impact->moving()?stockViews[gearView]:
                       impact && impact->rolling()?inclines[gearView]:
                       impact && impact->ramps()?ramps[gearView]:
                       impact?(impact->stack()?pyramids[gearView]:impacts[gearView]):lanes[gearView];
            player.yaw=pose[0];player.pitch=pose[1];distance=pose[2];
        } else if(blocks) {
            constexpr double presets[][3]={{-.16,-.19,2.38},{0,0,2.30},{-.68,-.29,2.4},
                                          {0,-1.32,2.54},{.68,-.26,2.40}};
            auto &pose=presets[gearView];
            player.yaw=pose[0];player.pitch=pose[1];distance=pose[2];
        } else if(mill) {
            constexpr double presets[][3]={{-.79,-.24,2.55},{-1.14,-.23,.81},{-1.12,-.42,1.40},
                                          {0,-1.41,3.4},{-1.94,-.22,2.51}};
            auto &pose=presets[gearView];
            player.yaw=pose[0];player.pitch=pose[1];distance=pose[2];
        } else if(yawLab) {
            constexpr double presets[][3]={{-1.35,-.27,2.18},{0,-1.41,3.38},{-1.96,-.16,2.1},
                                          {-.96,-.15,2.1},{.60,-.29,1.98}};
            auto &pose=presets[gearView];
            player.yaw=pose[0];player.pitch=pose[1];distance=pose[2];
        } else if(peg && peg->field()) {
            constexpr double presets[][3]={{-.90,-.25,2.05},{-.70,-.19,1.63},
                                          {-1.49,-.25,2.02},{-.87,-.44,1.24},{-1.18,-.18,.68}};
            auto &pose=presets[gearView];
            player.yaw=pose[0];player.pitch=pose[1];distance=pose[2];
        } else if(peg && peg->perpendicular()) {
            constexpr double presets[][3]={{-.87,-.42,1.28},{-.21,-.32,1.32},
                                            {-1.48,-.14,1.24},{-.36,-1.22,1.36},{-1.16,-.23,.66}};
            auto &pose=presets[gearView];
            player.yaw=pose[0];player.pitch=pose[1];distance=pose[2];
        } else if(peg) {
            constexpr double ranges[]={1.06,.97,1.45,1.48,.86};
            distance=ranges[gearView];
            if(!gearView) {player.yaw=-.23;player.pitch=-.16;}
        }
        if(train && gearView<4) {
            distance=gearView<2?1.76:2.12;
            if(!gearView) player.pitch=-.15;
        }
    }
    double lastAngle{},queryUs{};
    // Display history only. Rebuild the trace from the restored instant.
    std::array<double,101> rpmTrace{};
    unsigned traceCount{},traceStep{};
    void restartTrace() {
        traceCount=1;
        traceStep=0;
        rpmTrace[0]=machine->read().omega*30/std::numbers::pi;
    }
    void machineKey(int k) {
        if(k==VK_HOME) {
            if(pairedLab()) {
                if(pipeLab) pipeLab.emplace();
                else if(lever) lever.emplace();
                else if(sluice) sluice.emplace();
                else if(wheel) wheel.emplace(wheel->governorLab()?10:2,Race{180});
                else if(spill) spill.emplace();
                else if(valley) valley->reset();
                else if(traction) traction.emplace();
                else if(impact) impact.emplace();
                else if(blocks) blocks.emplace();
                else if(mill) mill.emplace();
                else if(yawLab) yawLab.emplace();
                else if(peg) peg.emplace(2,peg->perpendicular(),bool(peg->field()));
                else if(train) train.emplace();
                else gearLab.emplace(1,gearLab->solver()!=nullptr);
                contactSlow=false;
                slowTick=0;
                gearView=0;
                viewPair();
            } else {
                machine.emplace();
                restartTrace();
                player.yaw=-.69;
                player.pitch=-.40;
                distance=1.08;
            }
            paused=true;
            until=0;
        } else if(k==VK_F5 || k==VK_F9) {
            try {
                auto dir=_wgetenv(L"SPATIAL_SAVE_DIR"),local=_wgetenv(L"LOCALAPPDATA");
                if(!dir && !local) throw std::runtime_error("no save directory");
                auto path=dir?std::filesystem::path(dir):std::filesystem::path(local)/"SpatialEngine"/"Saves";
                path/=pairedLab()?withPair([](auto &,const char *name){return name;}):"MechanicalLab";
                auto file=path/(style==Style::grid?"grid.rot":"mesh.rot");
                if(k==VK_F5) {
                    std::filesystem::create_directories(path);
                    save::publish(file,pairedLab()?withPair([](auto &lab,const char *) {
                        return lab.checkpoint();
                    }):machine->checkpoint());
                    notice=pipeLab?"Pipe saved":valley?"Water saved":spill?"Spill saved":sluice?"Sluice saved":"Assembly saved";
                } else {
                    if(pipeLab) {
                        pipeLab=PipeLab::restore(save::read(file));
                        slowTick=0;
                    } else if(lever) {
                        lever=LeverLab::restore(save::read(file));
                        slowTick=0;
                    } else if(wheel) {
                        auto lab=WheelLab::restore(save::read(file));
                        records::valid(lab.governorLab()==wheel->governorLab());
                        wheel=std::move(lab);
                        slowTick=0;
                    } else if(sluice) {
                        sluice=SluiceLab::restore(save::read(file));
                        slowTick=0;
                    } else if(spill) {
                        spill=SpillLab::restore(save::read(file));
                        slowTick=0;
                    } else if(valley) {
                        valley=NaturalLab::restore(save::read(file));
                        gearView=0;
                        viewPair();
                        slowTick=0;
                    } else if(traction) {
                        traction=TractionLab::restore(save::read(file));
                        slowTick=0;
                    } else if(impact) {
                        impact=ImpactLab::restore(save::read(file));
                        viewPair();
                        slowTick=0;
                    } else if(blocks) {
                        blocks=BlockLab::restore(save::read(file));
                        slowTick=0;
                    } else if(mill) {
                        bool retain=mill->body().requestedRetention();
                        mill=MillLab::restore(save::read(file));
                        mill->setRetained(retain);
                        slowTick=0;
                    } else if(yawLab) {
                        yawLab=YawLab::restore(save::read(file));
                        slowTick=0;
                    } else if(peg) {
                        auto fresh=PegLab::restore(save::read(file));
                        records::valid(peg->perpendicular()==fresh.perpendicular() && bool(peg->field())==bool(fresh.field()));
                        peg=std::move(fresh);
                        slowTick=0;
                    } else if(train) {
                        train=TrainLab::restore(save::read(file));
                        slowTick=0;
                    } else if(gearLab) {
                        auto fresh=GearLab::restore(save::read(file));
                        records::valid(bool(fresh.solver())==bool(gearLab->solver()));
                        gearLab=std::move(fresh);
                        slowTick=0;
                    }
                    else {
                        machine=MechanicalLab::restore(save::read(file));
                        restartTrace();
                    }
                    paused=true;
                    notice="Restored   /   P  Resume";
                }
            } catch(const std::exception &) {notice=k==VK_F5?"Save failed":"No valid save";}
            until=GetTickCount64()+1800;
        } else if(k=='P') {
            if(valley && valley->beam() && valley->beam()->finished()) {
                valley->key('R');
                slowTick=0;
            }
            if(impact && impact->resting()) {
                impact->key('R');
                slowTick=0;
            }
            paused=!paused;
            until=0;
        } else if(k=='H') show=!show;
        else if(k==VK_F12) capture=true;
        else if(pairedLab()) {
            if(valley && k>='1' && k<='5') {
                gearView=unsigned(k-'1');
                viewPair();
            } else if(valley && k>='6' && k<='9') {
                notice=valley->key(k);
                gearView=0;
                viewPair();
                paused=contactSlow=false;
                slowTick=0;
                until=GetTickCount64()+1600;
            } else if(k=='V') {
                gearView=(gearView+1)%5;
                viewPair();
            } else if(canStep() && k=='T') {
                contactSlow=!contactSlow;
                slowTick=0;
            } else if(canStep() && k==VK_OEM_PERIOD && paused) gearTick();
            else if(auto message=withPair([k](auto &lab,const char *){return lab.key(k);})) {
                if(impact && k>='0' && k<='9') {gearView=0;viewPair();}
                if(impact || ((workbench() || blocks || mill || yawLab) ? (k>=(lever?'0':'1') && k<='9') || (wheel && k=='C') : peg ? k>='1' && k<=(peg->perpendicular()?'9':'7') :
                   ((k>='1' && k<='3') || k=='M' || k=='C') && (train?train->body().accepted().time:gearLab->time())==0)) {
                    paused=true;
                    slowTick=0;
                }
                notice=message;
                until=GetTickCount64()+1700;
            }
        } else if(!machine->key(k)) {
            notice="Stop before refitting   /   X  Brake";
            until=GetTickCount64()+1800;
        }
        dirty=true;
    }
    int channel{},substep{};
    bool focusFace{},flowOverlay=true;
    void focusPanel() {
        auto &s=*site;
        focusFace=true;
        distance=2.15;
        player.yaw=s.axis==0?(s.cursor[0]<=3?.94:-.94):s.axis==2?(s.cursor[2]<=3?.63:2.51):.68;
        player.pitch=s.axis==1?-.76:-.27;
    }
    double distance=6.6;
    void siteKey(int k) {
        auto &s=*site;
        auto &a=s.air;
        if(k>='0' && k<=(s.trial?'9':'7')) {
            s.arrange(k-'0');
            if(s.trial && focusFace) focusPanel();
            dirty=true;
        }
        if(s.trial && (k==VK_OEM_4 || k==VK_OEM_6 || k=='X')) {
            int prior=s.travel(),n=std::abs(prior);
            // Fine steps near closure, then eighths of a metre.
            if(k==VK_OEM_6) n=n<8?std::max(1,n*2):std::min(64,n+8);
            if(k==VK_OEM_4) n=n<=8?n/2:n-8;
            if(s.slide(k=='X'?-prior:prior<0?-n:n)) {
                s.editing=true;
                dirty=true;
            } else {
                notice="Fit a panel with Space first";
                until=GetTickCount64()+1800;
            }
        }
        if(k=='P') paused=!paused;
        if(k=='H') show=!show;
        if(k=='F') {
            if(!s.toggleFire()) {notice="Bundle spent   /   M  Swap wood";until=GetTickCount64()+1800;}
        }
        if(s.wood && k=='M') {s.swapBundle();dirty=true;}
        if(s.wood && k=='R') s.cycleRate();
        if(k=='G') s.setWind(a.wind?0:.6);
        if(k=='B') s.setWind(a.wind?-a.wind:-.6);
        if(k==VK_TAB) channel=(channel+1)%(s.trial?4:3);
        if(s.trial) {
            if(k==VK_F7 && s.extra) {
                if(!paused) notice="P  Pause before cold setup";
                else if(!s.cycleSetup()) notice="F6  Restart cold to change airflow";
                else {
                    s.view=AirView::experimental;
                    dirty=true;
                    notice=s.extra->setup==LabAir::Setup::guarded?"Mixed   /   400 ms or 1 K":
                           s.extra->setup==LabAir::Setup::mixed?"Mixed   /   Refresh each tick":"Original Experimental";
                }
                until=GetTickCount64()+1800;
            }
            if(k==VK_F6 || k=='N' || k=='Y') {
                int slot=s.occupant(s.target());
                if(slot<0) slot=s.held;
                if(!paused) notice="P  Pause before cold setup";
                else if(k==VK_F6) {
                    s.restart();
                    substep=0;
                    dirty=true;
                    notice="Cold start   /   P  Run";
                } else if(a.ticks) notice="F6  Restart cold to change stock";
                else if(k=='N' && slot<0) notice="Select or lift a panel first";
                else {
                    int which=k=='Y'?-1:slot;
                    auto type=(s.material(which<0?0:which)+1)%s.materials.size();
                    if(s.setMaterial(which,type)) {
                        dirty=true;
                        notice=which<0?"Full stock changed":"Selected panel changed";
                    }
                }
                until=GetTickCount64()+1800;
            }
            if(k=='Q') {s.cycleView();dirty=true;}
            if(k=='A') flowOverlay=!flowOverlay;
            if(k=='E') focusPanel();
            if(k==VK_HOME) focusFace=false;
        }
        if(k==VK_F12) capture=true;
        if(k==VK_HOME && s.trial) {player={{},.96,-.23};distance=5.4;}
        else if(k==VK_HOME) {player=s.wood?Walker{{},1.62,-.12}:Walker{{},.59,-.35};distance=6.6;}
        if(k=='C') {s.editing=!s.editing;dirty=true;}
        if(k==VK_SPACE) {
            if(!s.toggle()) {notice="All panels are in use";until=GetTickCount64()+1600;s.editing=false;}
            dirty=true;
        }
        if(s.editing) {
            if(k=='V') {
                s.moveFire();
                dirty=true;
            }
            auto old=s.target();
            if(k=='T') s.axis=(s.axis+1)%3;
            int delta[]{(k=='L')-(k=='J'),(k=='I')-(k=='K'),(k=='O')-(k=='U')};
            for(int d=0;d<3;++d) s.cursor[d]=std::clamp(s.cursor[d]+delta[d],int(s.axis==d),5);
            dirty|=old!=s.target();
            if(focusFace && old!=s.target()) focusPanel();
        }
        if(k==VK_F5 || k==VK_F9) {
            try {
                auto overrideDir=_wgetenv(L"SPATIAL_SAVE_DIR"),local=_wgetenv(L"LOCALAPPDATA");
                if(!overrideDir && !local) throw std::runtime_error("no save directory");
                auto path=overrideDir ? std::filesystem::path(overrideDir) :
                       std::filesystem::path(local)/"SpatialEngine"/"Saves";
                path/=s.trial?"AirLab":s.wood?"WoodFire":"Draft";
                auto file=path/(style==Style::grid?"grid.air":"mesh.air");
                if(k==VK_F5) {
                    std::filesystem::create_directories(path);
                    save::publish(file,s.checkpoint());
                    notice=s.extra?"Three histories saved":s.trial?"Both runs saved":s.wood?"Wood, atmosphere and panels saved":"Atmosphere and panels saved";
                } else {
                    s.restore(save::read(file));
                    substep=0;dirty=true;
                    if(focusFace) focusPanel();
                    notice=s.extra?"Three histories restored":s.trial?"Legacy pair restored":s.wood?"Wood, atmosphere and panels restored":"Atmosphere and panels restored";
                }
            } catch(const std::exception &) {notice=k==VK_F5?"Save failed":"No valid save";}
            if(!s.trial) s.editing=false;
            dirty=true;
            until=GetTickCount64()+1800;
        }
    }
    bool building{}, stagedUpload{};
    int selected{}, destination{};
    void choose(int i) {
        selected = i;
        int from = world.workshop.slot(i);
        destination = from < 4 ? from + 4 : from % 4;
        until = 0;
    }
    void selectAim() {
        ++profile.pending.queries;
        int s = world.workshop.aim(player.eye, player.forward());
        if (s < 0)
            return;
        int i = world.workshop.occupant(s);
        if (i >= 0)
            choose(i);
        else {
            destination = s;
            until = 0;
        }
    }
    void publish(Workshop next, std::optional<Hearth> stove = {}) {
        World proposal = world;
        proposal.workshop = std::move(next);
        if (stove)
            proposal.stove = std::move(stove);
        if (!frame.fixedItems || dirty)
            frame = build(style, proposal, layout());
        else
            refreshConstruction(frame, style, proposal);
        world.workshop = std::move(proposal.workshop);
        world.stove = std::move(proposal.stove);
        if (stove)
            resetContacts();
        stagedUpload = true;
    }
    Walker closeup{{0, 1.02, 2.81}, 0, -.66};
    Walker forgeView{{0, .90625, 2.98}, 0, -.68};
    Walker rangeView{{0, .953125, 2.32}, 0, -.41};
    Walker glassView{{1.45, 1.31, 2.453125}, 1.57079632679, -.365};
    Walker yardView{{5.05, 1.16, 2.71}, -1.84, -.43};
    Walker tankView{{5.35, 1.32, 2.19}, -1.08, -.18};
    bool inspectingTank{};
    unsigned selectedCup{};
    bool atStand() const { return world.vessels.slots[selectedCup] == WaterKit::yard; }
    bool inspectingGlass{};
    bool sliding{};
    bool muted{}, windMuted{};
    void shutter(int value) {
        value = std::clamp(value, 0, 8);
        dirty |= value != world.shutter;
        world.shutter = value;
    }
    void skillet(int to) {
        auto &stove = *world.stove;
        int from = stove.column(Hearth::plate);
        if (to == from || to < 0 || to > 2)
            return;
        auto start = Profiler::Clock::now();
        double preparation{};
        stove.move(from, to, &preparation);
        profile.pending.surfaceMs += preparation;
        profile.pending.edit += Profiler::elapsed(start);
        dirty = true; // the pan rim and grip are static trim in this first trial
        resetContacts();
    }
    void rangePointer(HWND win, LPARAM l, bool down) {
        RECT rect{};
        GetClientRect(win, &rect);
        int widthPx = std::min(rect.right, rect.bottom * 16 / 9), heightPx = widthPx * 9 / 16;
        if (!heightPx)
            return;
        double u = (GET_X_LPARAM(l) - rect.right * .5) * layoutWidth / widthPx / 475.;
        double v = (GET_Y_LPARAM(l) - rect.bottom * .5) * layoutHeight / heightPx / 475.;
        auto f = rangeView.forward(), e = rangeView.eye;
        Vec d{u, f.y - v * f.z, f.z + v * f.y};
        auto p = e + d * ((3.32 - e.z) / d.z);
        if (down)
            sliding = std::abs(p.x) < .2 && p.y > .045 && p.y < .223;
        if (sliding)
            shutter(int(std::round(p.x * 32)) + 4);
        else if (down && d.y < 0) {
            auto top = e + d * ((.2734375 - e.y) / d.y);
            if (top.z >= 3.47 && top.z < 3.86 && std::abs(top.x) < .46875)
                skillet(int(std::round(top.x / .3125)) + 1);
            else if (top.z >= 3.86 && std::abs(top.x) < .8)
                key('F');
        }
    }
    bool tending{};
    bool copperTrial{};
    bool afterheatTrial{};
    int lifting = -1;
    void stack(int s) {
        until = 0;
        if (lifting < 0) {
            if (world.stove->top(s) >= 0)
                lifting = s;
            else {
                notice = "Choose a stack with a piece";
                until = GetTickCount64() + 1300;
            }
            return;
        }
        if (s != lifting) {
            auto start = Profiler::Clock::now();
            auto next = *world.stove;
            double preparationMs{};
            next.move(lifting, s, &preparationMs);
            profile.pending.surfaceMs += preparationMs;
            publish(world.workshop, std::move(next));
            profile.pending.edit += Profiler::elapsed(start);
        }
        lifting = -1;
    }
    // Four constant local extents and eight (origin, prototype + tint) records.
    // Additional pairs of vec4 store timber bounds and color. Zero clears a slot.
    static constexpr unsigned opticalOffset = 48 + 8 * (Timber::count + 2);
    static_assert(opticalOffset + 56 == preview::constructionFloats);
    std::array<float, preview::constructionFloats> placements{};
    void optics(Vulkan &renderer, const Draft &draft) {
        auto next = placements;
        std::vector<unsigned> changed;
        for (int i = 0; i < 4; ++i) {
            auto c = world.stove->emission(i);
            auto j = opticalOffset + i * 4;
            for (int k = 0; k < 3; ++k)
                next[j + k] = float(c[k]);
            next[j + 3] = float(world.stove->state(i).liquid);
            if (std::memcmp(&next[j], &placements[j], 16))
                for (unsigned k = 0; k < 4; ++k)
                    changed.push_back(j + k);
        }
        auto &stove = *world.stove;
        std::array<float, 40> water{};
        if (stove.range() && stove.water().kg > 0) {
            auto p = stove.waterSurface();
            auto velocity = world.windAt(p, draft, nullptr).velocity;
            water = {float(p.x), float(p.y), float(p.z), float(stove.water().degrees()),
                     float(velocity.x), float(velocity.z), float(stove.boilingRate() * 1000),
                     float(stove.vapourRate() * 1000)};
        }
        if (stove.range()) {
            water[8] = float(1000 * world.moisture.filmKg / World::glassArea);
            water[9] = world.sash == Sash::sliding ? float(.43 * world.windowSteps) : 0.f;
            water[10] = float(world.vessels.dripRate * 1000);
            water[11] = world.canopy ? 2.f : 1.f;
            const auto &air = frame.air;
            auto [lo,hi] = WaterKit::tank;
            const float reservoir[]{float(lo.x),float(lo.y),float(lo.z),float(world.vessels.level()),
                                    float(hi.x),float(hi.y),float(hi.z),float(world.vessels.dischargeRate),
                                    float(air.tap.centre.x),float(air.tap.centre.y),float(air.tap.centre.z),
                                    float(air.streamStop)};
            std::copy_n(reservoir, 12, water.begin()+28);
            for (unsigned i = 0; i < 2; ++i) {
                UprightVessel v{i+1, world.vessels.cavity(i), world.vessels.cups[i]};
                auto [a,b] = v.inside;
                const float data[]{float(a.x), float(a.y), float(a.z), float(v.level()),
                                   float(b.x), float(b.y), float(b.z), float(v.water.kg)};
                std::copy_n(data, 8, water.begin() + 12 + 8*i);
            }
        }
        for (unsigned k = 0; k < water.size(); ++k) {
            unsigned j = opticalOffset + 16 + k;
            if (next[j] != water[k]) {
                next[j] = water[k];
                changed.push_back(j);
            }
        }
        if (!changed.empty()) {
            profile.pending.opticalBytes += renderer.uploadSamples(next, changed, false);
            placements = next;
        }
    }
    void instances(Vulkan &renderer, bool full) {
        auto next = placements;
        auto extent = [&](int kind, Box b) {
            auto v = b.hi - b.lo;
            for (int k = 0; k < 3; ++k)
                next[4 * kind + k] = float(v[k]);
        };
        auto put = [&](int id, Vec origin, unsigned kind, unsigned color) {
            int start = 16 + id * 4;
            for (int k = 0; k < 3; ++k)
                next[start + k] = float(origin[k]);
            next[start + 3] = std::bit_cast<float>(color | (kind << 28));
        };
        extent(0, Workshop::bounds(0));
        extent(1, Workshop::bounds(8));
        extent(2, world.stove->bounds(0));
        extent(3, world.stove->bounds(Hearth::plate));
        std::vector<unsigned> changed;
        for (int i = 0; i < 4; ++i) {
            int s = world.workshop.slot(i);
            put(i, Workshop::bounds(s).lo, s >= 8 ? 1 : 0, Workshop::wood[i]);
            put(i + 4, world.stove->bounds(i).lo, i == Hearth::plate ? 3 : 2, world.stove->color(i));
        }
        int offset = 48;
        for (auto &p : woodGeometry(world.wood)) {
            for (int k = 0; k < 3; k++) {
                next[offset + k] = float(p.bounds.lo[k]);
                next[offset + 4 + k] = float(p.bounds.hi[k]);
            }
            next[offset + 3] = std::bit_cast<float>(p.color);
            offset += 8;
        }
        for (unsigned j = 16; j < next.size(); j += 4)
            if (std::memcmp(&placements[j], &next[j], 16))
                for (unsigned k = 0; k < 4; ++k)
                    changed.push_back(j + k);
        profile.pending.placement += renderer.uploadSamples(next, changed, full);
        placements = next;
    }
    void construct(bool section) {
        auto start = Profiler::Clock::now();
        try {
            auto next = world.workshop;
            if (section)
                next.section(player.eye);
            else
                next.move(selected, destination, player.eye);
            publish(std::move(next));
            choose(section ? selected : (selected + 1) % 4);
            notice = section ? "Section moved" : "Board placed";
        } catch (const std::exception &) {
            notice = "Move rejected   /   Check slot, reach and clearance";
        }
        profile.pending.edit += Profiler::elapsed(start);
        until = GetTickCount64() + 1500;
    }
    const char *notice = "";
    char transferMessage[96]{};
    ULONGLONG until{};
    void checkpoint(bool load) {
        try {
            auto overrideDir = _wgetenv(L"SPATIAL_SAVE_DIR");
            auto local = _wgetenv(L"LOCALAPPDATA");
            if (!overrideDir && !local)
                throw std::runtime_error("no save directory");
            auto dir = overrideDir ? std::filesystem::path(overrideDir)
                                   : std::filesystem::path(local) / "SpatialEngine" / "Saves";
            if(world.panel) dir /= "WallTrial";
            if (copperTrial)
                dir /= "CopperTrial";
            if (afterheatTrial)
                dir /= "AfterheatTrial";
            if (world.stove->forge())
                dir /= "ForgeTrial";
            if (world.range())
                dir /= "RangeTrial";
            if (world.legacyOxygen)
                dir /= "LegacyOxygen";
            auto file = dir / (style == Style::grid ? "microvoxel.spmt" : "traditional_3d.spmt");
            if (village) {
                file.replace_extension(".village");
                if (load) {
                    village = Village::decode(save::read(file), style, player, bool(world.panel));
                    lifting = -1;
                    inspectingTank = inspectingGlass = sliding = building = false;
                    dirty = true;
                    notice = "Village restored";
                } else {
                    std::filesystem::create_directories(dir);
                    save::publish(file, village.encode(player));
                    notice = "Village saved";
                }
            } else if (tending) {
                file = dir / (style == Style::grid ? "microvoxel.hearth" : "traditional_3d.hearth");
                if (load) {
                    auto bytes = save::read(file);
                    if (bytes.size() >= 4 && bytes[3] == 1) {
                        auto legacy = Hearth::decode(bytes);
                        if (legacy.forge() != world.stove->forge() || legacy.range() != world.range())
                            throw std::invalid_argument("wrong kit");
                        legacy.radiant = world.stove->radiant;
                        legacy.secondary = world.stove->secondary;
                        publish(world.workshop, std::move(legacy));
                        notice = "Legacy save   /   Pieces restored";
                    } else {
                        auto next = World::loadCabin(bytes, player.eye, style);
                        if (next.stove->forge() != world.stove->forge() || next.range() != world.range() ||
                            next.legacyOxygen != world.legacyOxygen)
                            throw std::invalid_argument("wrong kit");
                        world = std::move(next);
                        dirty = true;
                        notice = "Cabin and fuel restored";
                    }
                    lifting = -1;
                } else {
                    std::filesystem::create_directories(dir);
                    save::publish(file, world.saveCabin());
                    notice = "Cabin and fuel saved";
                }
            } else if (!lab) {
                file = dir / (style == Style::grid ? "microvoxel.bay" : "traditional_3d.bay");
                if (load) {
                    publish(Workshop::decode(save::read(file), player.eye));
                    choose(selected);
                    notice = "Construction restored";
                } else {
                    std::filesystem::create_directories(dir);
                    save::publish(file, world.workshop.encode());
                    notice = "Construction saved";
                }
            } else if (load) {
                auto restored = HeatLab::restore(style, save::read(file));
                lab = std::move(restored);
                fieldUploaded = 0;
                notice = "Lab restored";
            } else {
                auto data = lab->saveState();
                std::filesystem::create_directories(dir);
                save::publish(file, data);
                notice = "Lab saved";
            }
        } catch (const std::exception &e) {
            std::cerr << e.what() << std::endl;
            notice = load ? "Load failed   /   Check save" : "Save failed";
        }
        until = GetTickCount64() + 3000;
    }
    Village village;
    VillageView villageView;
    std::unique_ptr<Carpentry> kit;
    preview::Visibility visibility=preview::Visibility::cpu;
    bool indirect{}, overview{};
    VillageLights lights;
    preview::FrameStats lastDraw;
    size_t moduleWrites{};
    World &world = village.current;
    Layout layout() const { return village ? Layout::village : Layout::clearing; }
    double smoke(Vec p) const { return village ? village.smoke(p) : world.concentration(p); }
    void weather(Action action) {
        if (village)
            village.apply(action);
        else
            world.apply(action);
    }
    Walker player;
    Breathing breathing;
    Frame frame;
    std::optional<Ridge> ridge;
    std::optional<HeatLab> lab;
    std::optional<HeatArray> array;
    Revision fieldUploaded{};
    std::array<Revision, 4> pieceUploaded{};
    size_t labBytes{}, fieldBytes{};
    Walker observer;
    bool ridgePaused = false, uploadTrial = false, highlight = true;
    Revision uploaded{};
    size_t fixedBytes{}, partBytes{}, partUploads{};
    double fixedMs{}, partMs{};
    void overlook() { observer = Walker{{7.4, 5.15, -8.25}, -1.045, -.075}; }
    Walker &camera() {
        if(rockView)return rockCamera;
        if(overview) return observer;
        if (!lab && !ridge && tending && world.range() && inspectingGlass)
            return inspectingTank ? tankView : atStand() ? yardView : glassView;
        return lab       ? lab->orbit
               : ridge   ? observer
               : tending ? (world.range() ? rangeView : world.stove->forge() ? forgeView : closeup)
                         : player;
    }
    HDC completedFrame{};
    bool direct{};
    enum class MenuRequest { closed, pause, laboratory } menuRequest=MenuRequest::closed;
    double mouseScale=.004;
    bool dirty = true, show = true, dragging = false, paused = false, capture = false;
    bool keys[256]{};
    std::vector<preview::Cloud> clouds;
    bool trails = true;
    POINT last{};
    int waterLevel = -1;
    size_t distantItems{};
    bool changedPlot{};
    unsigned selectedLot{};
    static Walker wallView() { return {{-5.6,1.57,-1.16},1.57-.71,-.104}; }
    static Walker bucketView() { return {{4.08,.85,-3.36},-.79,-.18}; }
    void panelAction() {
        auto start=Profiler::Clock::now();
        unsigned lot=overview ? selectedLot : village.focus;
        bool store=!Panel::stored(village.house(lot).panel->solid());
        try {
            village.movePanel(lot,store,player,frame);
            if(lot==village.focus) {
                dirty=false;
                waterLevel=int(world.water*4000);
            }
            changedPlot=true;
            notice=store?"West wall moved onto trestles":"West wall reinstalled";
        } catch(const std::invalid_argument &) {
            notice="Move blocked   /   Step clear of the destination";
        } catch(const std::exception &) {
            notice="Panel move failed   /   No change";
        }
        until=GetTickCount64()+1400;
        profile.pending.edit+=Profiler::elapsed(start);
    }
    using Place = Timber::Place;
    bool carrying() const { return world.wood.find(Place::hand) >= 0; }
    unsigned target() {
        ++profile.pending.queries;
        auto id = player.target(frame);
        auto eye = player.eye, dir = player.forward();
        if (carrying() && player.inside() && eye.z > 1.65 && std::abs(eye.x) < 1.15 && dir.z > .5 &&
            dir.y < .32)
            return hearth;
        Vec offset = {-1.875 - eye.x, 0, -3.25 - eye.z};
        double distance = std::hypot(offset.x, offset.z);
        if (id == sawbench || (id >= Timber::first && id < Timber::first + Timber::count)) {
            return distance < 2.65 ? id : 0;
        }
        if (distance < 2.15 && dot(dir, offset) > .58 * distance && dir.y < .25)
            return sawbench;
        return id;
    }
    static bool atBench(unsigned t) {
        return t == sawbench || (t >= Timber::first && t < Timber::first + Timber::count);
    }
    void timberAction(unsigned t) {
        Timber next = world.wood;
        auto start = std::chrono::steady_clock::now();
        try {
            if (t == hearth) {
                if (!next.load())
                    return;
                notice = "Loaded 375 g    /    6.30 MJ";
            } else if (carrying()) {
                if (!next.putBack())
                    return;
                notice = "Returned to bench";
            } else if (next.onBlock()) {
                if (!next.split())
                    return;
                notice = "Split into four pieces";
            } else if (next.number(Place::bench)) {
                if (!next.take(t == sawbench ? next.find(Place::bench) : int(t - Timber::first)))
                    return;
                notice = "Carrying a split log";
            } else {
                if (!next.saw())
                    return;
                notice = "Cut a 25 cm section";
            }
            if (!dirty && frame.fixedItems) {
                World proposal = world;
                proposal.wood = next;
                refreshConstruction(frame, style, proposal);
                stagedUpload = true;
            }
            world.wood = next;
        } catch (const std::exception &) {
            notice = "Wood unchanged   /   Cut failed";
        }
        profile.pending.edit += Profiler::elapsed(start);
        until = GetTickCount64() + 1100;
    }
    void key(int k) {
        if(session && k==VK_F7 && !session->editing()){muted=!muted;return;}
        if(session && k!=VK_F3 && k!=VK_F4)return session->key(*this,k);
        if(geography && k!=VK_F2 && k!=VK_F3 && k!=VK_F4)return geographyKey(k);
        if(terrain && k!=VK_F2 && k!=VK_F3 && k!=VK_F4) return terrainKey(k);
        if((machine || pairedLab()) && k!=VK_F2 && k!=VK_F3 && k!=VK_F4) return machineKey(k);
        if(site && k!=VK_F2 && k!=VK_F3 && k!=VK_F4) return siteKey(k);
        if(kit && k==VK_F11 && !lab && !ridge) {
            lights.cycle();
            return;
        }
        if(kit && village && k==VK_F1 && !building && !tending) {
            overview=!overview;
            selectedLot=village.focus;
            observer=Walker{Vec{28,37,-14}-village.lots[village.focus].origin,0,-.90};
            return;
        }
        if(world.panel && !building && !tending) {
            if(k==VK_SPACE) return panelAction();
            if(overview && (k==VK_OEM_4 || k==VK_OEM_6)) {
                selectedLot=(selectedLot+(k==VK_OEM_4?Village::playable-1:1))%Village::playable;
                return;
            }
            if(!overview && (k=='J' || k=='K')) {
                player=k=='J'?wallView():bucketView();
                return;
            }
        }
        if(overview && k!=VK_F6 && k!=VK_F12 && k!=VK_F3 && k!=VK_F4 &&
           k!=VK_F2 && k!='P' && k!='H' && k!='N' && k!='R') return;
        if(kit && k==VK_F6) {
            visibility=preview::Visibility((unsigned(visibility)+1)%std::size(preview::modes));
            if(!indirect && visibility==preview::Visibility::gpu) visibility=preview::Visibility::region8;
            return;
        }
        if (!inspection && !lab && !ridge && (k == VK_F7 || k == VK_F8)) {
            if (k == VK_F7) {
                muted = !muted;
                notice = muted ? "Sound off" : windMuted ? "Sound on    /    Wind muted" : "Sound on";
            } else {
                windMuted = !windMuted;
                notice = windMuted ? "Wind sound off" : muted ? "Wind on    /    F7 to unmute" : "Wind sound on";
            }
            until = GetTickCount64() + 1200;
            return;
        }
        if (k == VK_F2 && profile.active) {
            profile.right = !profile.right;
            return;
        }
        if (k == VK_F3) {
            profile.toggle();
            return;
        }
        if (k == VK_F4 && profile.active) {
            profile.request = true;
            return;
        }
        if (inspection) {
            auto &a=*inspection;
            if(a.yard && k!='C' && k!='L' && k!='H' && k!=VK_F12)
                return a.yard->key(k,player,a);
            if (k>='1' && k<='7') a.focus(player,k-'0');
            if (k==VK_HOME) {
                a.pairs=1;
                a.mode=0;
                a.sun=1.01f;
                a.shadow=true;
                a.focus(player,1);
            }
            if (k=='B') a.requested=inspection::Path((int(a.requested)+1)%std::size(inspection::names));
            if (k=='R') a.repeat(player);
            if (k=='C') a.mode=(a.mode+1)%4;
            if (k=='L') a.shadow=!a.shadow;
            if (k=='H') show=!show;
            if (k==VK_F12) capture=true;
            return;
        }
        if (!lab && !ridge) {
            if (k == 'U') {
                bool empty = world.starterJ == 0;
                if (world.refuel()) {
                    dirty |= empty;
                    notice = "Added 75 g of wood";
                } else
                    notice = "Rack empty   /   Cut wood left of the path";
                until = GetTickCount64() + 1400;
                return;
            }
            if (k == 'M') {
                tending = !tending;
                inspectingTank = inspectingGlass = false;
                building = false;
                lifting = -1;
                show = true;
                until = 0;
                return;
            }
            if (tending) {
                if (world.range()) {
                    if (k == VK_TAB || k == 'T') {
                        inspectingTank = k == 'T' && !inspectingTank;
                        inspectingGlass = k == 'T' || !inspectingGlass;
                        sliding = false;
                        until = 0;
                        return;
                    }
                    if (inspectingTank && (k == VK_OEM_4 || k == VK_OEM_6 || k == 'B')) {
                        auto &kit = world.vessels;
                        if (k == 'B')
                            kit.board = !kit.board;
                        else {
                            kit.valve = std::clamp(int(kit.valve) + (k == VK_OEM_4 ? -1 : 1), 0, 4);
                            kit.dischargeRate = 0;
                        }
                        dirty = true;
                        return;
                    }
                    if (k == 'N') {
                        weather(Action::daylight);
                        return;
                    }
                    if (k == 'W') {
                        notice = world.stove->pour() ? "Added 250 g of water" :
                                 world.stove->remaining() ? "No room for 250 g" : "Jug empty";
                        until = GetTickCount64() + 1300;
                        return;
                    }
                    if (k == 'Q') {
                        selectedCup ^= 1;
                        until = 0;
                        return;
                    }
                    if (k == 'E' || (inspectingTank && k == 'D')) {
                        auto &cup = world.vessels.cups[selectedCup];
                        double kg = k == 'D' ? world.vessels.refill(selectedCup) : world.stove->pourFrom(cup);
                        std::snprintf(transferMessage, sizeof(transferMessage), "To %s   %.3f g     Retained   %.3f g",
                                      k == 'D' ? "tank" : "pan", kg*1000, cup.kg*1000);
                        notice = kg ? transferMessage : cup.kg ? "Destination full" : "Vessel empty";
                        until = GetTickCount64() + 1900;
                        return;
                    }
                    if (inspectingGlass && k >= '1' && k <= '5') {
                        if (world.vessels.move(selectedCup, k - '1')) {
                            inspectingTank |= k == '5';
                            dirty = true;
                            until = 0;
                        } else {
                            notice = "Occupied   /   Move the other vessel first";
                            until = GetTickCount64() + 1300;
                        }
                        return;
                    }
                    if (inspectingGlass && k == 'R') {
                        weather(Action::rain);
                        return;
                    }
                    if (inspectingGlass && k == 'Y') {
                        world.apply(Action::canopy);
                        dirty = true;
                        return;
                    }
                    if (k == 'I') {
                        world.stove->idealContact = !world.stove->idealContact;
                        return;
                    }
                    if (k == VK_OEM_4 || k == VK_OEM_6) {
                        if (inspectingGlass) {
                            world.apply(k == VK_OEM_4 ? Action::narrower : Action::wider);
                            dirty = true;
                        } else
                            shutter(world.shutter + (k == VK_OEM_4 ? -1 : 1));
                        return;
                    }
                    if (k >= '1' && k <= '3')
                        skillet(k - '1');
                    if (k == 'Y' || (k >= '1' && k <= '4'))
                        return;
                }
                if (k == VK_TAB) {
                    world.fixedCooling = !world.fixedCooling;
                    return;
                }
                if (k == 'Y') {
                    world.stove->secondary = !world.stove->secondary;
                    return;
                }
                if (k == 'I') {
                    world.stove->radiant = !world.stove->radiant;
                    return;
                }
                if (k >= '1' && k <= '4') {
                    stack(k - '1');
                    return;
                }
                if (k != VK_F5 && k != VK_F9 && k != VK_F12 && k != 'H' && k != 'P' && k != 'F' && k != 'C' &&
                    k != 'V' && k != 'O' && k != 'G' && k != 'B')
                    return;
            }
            if (k == 'Q') {
                building = !building;
                if (building) {
                    show = true;
                    choose(2);
                    selectAim();
                }
                until = 0;
                return;
            }
            if (k == VK_F5 || k == VK_F9) {
                checkpoint(k == VK_F9);
                return;
            }
            if (building) {
                if (k >= '1' && k <= '4') {
                    choose(k - '1');
                    return;
                }
                if (k == VK_SPACE) {
                    selectAim();
                    return;
                }
                if (k == VK_TAB) {
                    destination = (destination + 4) % 12;
                    until = 0;
                    return;
                }
                if (k == VK_OEM_4 || k == VK_OEM_6) {
                    destination = destination / 4 * 4 + (destination % 4 + (k == VK_OEM_4 ? 3 : 1)) % 4;
                    until = 0;
                    return;
                }
                if (k == 'E') {
                    construct(false);
                    return;
                }
            }
        }
        if (lab && k == 'A') {
            if (array) {
                array.reset();
                fieldUploaded = 0;
            } else
                array.emplace();
            return;
        }
        if (array) {
            auto &a = *array;
            if (k >= '0' && k <= '4')
                a.reset(a.width, k - '0');
            if (k == VK_OEM_4 && a.width > 64)
                a.reset(a.width / 2, a.level);
            if (k == VK_OEM_6 && a.width < 256)
                a.reset(a.width * 2, a.level);
            if (k == 'R')
                a.reset(a.width, a.level);
            if (k == 'V')
                a.fullSweep = !a.fullSweep;
            if (k == 'U')
                a.upload = a.upload == HeatArray::Upload::automatic ? HeatArray::Upload::patch
                           : a.upload == HeatArray::Upload::patch   ? HeatArray::Upload::full
                                                                    : HeatArray::Upload::automatic;
            if (k == 'P')
                a.paused = !a.paused;
            if (k == VK_F12)
                capture = true;
            return;
        }
        if (village && (k == 'J' || k == 'K'))
            return;
        if (k == 'J' && !ridge) {
            lights.sent=3; // The lab reuses the field buffer.
            until = 0;
            if (lab) {
                lab.reset();
                dirty = true;
            } else {
                lab.emplace(style);
                fieldUploaded = 0;
            }
            return;
        }
        if (lab) {
            auto &l = *lab;
            if (k == VK_TAB) {
                if (l.selected)
                    l.chooseNext();
                return;
            }
            if (k == VK_OEM_4 || k == VK_OEM_6) {
                if (!l.selected)
                    l.sizeSteps = std::clamp(l.sizeSteps + (k == VK_OEM_4 ? -1 : 1), 4, 8);
                return;
            }
            if (k == 'D') {
                if (l.divide()) {
                    fieldUploaded = 0;
                    until = 0;
                } else {
                    notice = l.selected ? "Choose a larger piece or return one" : "Cut a corner with X first";
                    until = GetTickCount64() + 2200;
                }
                return;
            }
            switch (k) {
            case VK_F5:
            case VK_F9:
                checkpoint(k == VK_F9);
                break;
            case 'F':
                l.cooling = false;
                l.pulse = l.pulse ? 0 : 80;
                l.mergedSpread = 0;
                break;
            case 'C':
                l.cooling = !l.cooling;
                l.pulse = 0;
                break;
            case 'V':
                l.mode = (l.mode + 1) % 3;
                break;
            case 'Y':
                if (l.material.piece())
                    l.move(l.slot().offset, !l.slot().spin);
                else
                    l.move(l.shifted, !l.turned);
                break;
            case 'M':
                if (l.material.piece())
                    l.move(!l.slot().offset, l.slot().spin);
                else
                    l.move(!l.shifted, l.turned);
                break;
            case 'X':
                l.toggleCut();
                until = 0;
                fieldUploaded = 0;
                break;
            case 'P':
                l.paused = !l.paused;
                break;
            case 'H':
                show = !show;
                break;
            case 'R':
                lab.emplace(style);
                until = 0;
                lab->pulse = 0;
                fieldUploaded = 0;
                break;
            case VK_F12:
                capture = true;
                break;
            }
            return;
        }
        if (k == 'K') {
            if (ridge) {
                ridge.reset();
                dirty = true;
            } else {
                ridge.emplace().reset(style);
                overlook();
                ridgePaused = false;
                uploadTrial = true;
            }
            return;
        }
        if (ridge) {
            switch (k) {
            case 'M':
                ridge->place(!ridge->shifted, ridge->turned);
                break;
            case 'Y':
                ridge->place(ridge->shifted, !ridge->turned);
                break;
            case 'X':
                ridge->cycle();
                break;
            case VK_OEM_4:
            case VK_OEM_6:
                ridge->adjust(k == VK_OEM_6 ? 1 : -1);
                break;
            case 'C':
                if (ridge->missing >= 0)
                    ridge->edit(ridge->missing, !ridge->painted);
                break;
            case 'R':
                ridge->reset(style);
                uploadTrial = true;
                break;
            case 'B':
                ridge->reverse();
                break;
            case 'T':
                ridge->warm = !ridge->warm;
                ridge->reset(style);
                uploadTrial = true;
                break;
            case 'P':
                ridgePaused = !ridgePaused;
                break;
            case 'I':
                highlight = !highlight;
                break;
            case 'H':
                show = !show;
                break;
            case VK_HOME:
                overlook();
                break;
            case VK_F12:
                capture = true;
                break;
            }
            return;
        }
        if (k == 'E') {
            auto t = target();
            if (atBench(t) || (carrying() && t == hearth)) {
                timberAction(t);
                return;
            }
            switch (t) {
            case door:
                k = 'O';
                break;
            case window:
                k = 'V';
                break;
            case hearth:
                k = 'F';
                break;
            case flue:
                k = 'C';
                break;
            case lantern:
                k = 'L';
                break;
            }
        }
        switch (k) {
        case 'Y':
            world.apply(Action::canopy);
            dirty = true;
            break;
        case 'X':
            construct(true);
            break;
        case 'I':
            trails = !trails;
            break;
        case 'O':
            if (world.opened && player.inDoorway())
                return;
            world.apply(Action::door);
            dirty = true;
            break;
        case 'V':
            world.apply(Action::window);
            dirty = true;
            break;
        case 'T':
            world.apply(Action::ventHeight);
            dirty = true;
            break;
        case 'Z':
            player.eye.y = player.eye.y > 1. ? .85 : 1.57;
            break;
        case VK_OEM_4:
        case VK_OEM_6:
            world.apply(k == VK_OEM_4 ? Action::narrower : Action::wider);
            dirty = true;
            break;
        case 'F':
            if (!world.fuelJ()) {
                notice =
                    world.rack ? "No fuel   /   U   Add wood" : "Find wood at the bench left of the path";
                until = GetTickCount64() + 1800;
                break;
            }
            world.apply(Action::fire);
            dirty = true;
            break;
        case 'C':
            world.apply(Action::flue);
            dirty = true;
            break;
        case 'L':
            world.apply(Action::lamp);
            dirty = true;
            break;
        case 'R':
            weather(Action::rain);
            break;
        case 'G':
            weather(Action::wind);
            break;
        case 'B':
            weather(Action::reverse);
            break;
        case 'N':
            weather(Action::daylight);
            break;
        case 'H':
            show = !show;
            break;
        case 'P':
            paused = !paused;
            break;
        case VK_HOME:
            player = Walker{};
            break;
        case VK_F12:
            capture = true;
            break;
        }
    }
    void update(Vulkan &renderer) {
        if(terrain || geography) return;
        if(machine || pairedLab()) return; // upload the pose after logical ticks, alongside its HUD sample
        if(site) {
            if(dirty) {
                frame.geometry=site->scene(style);
                profile.pending.upload+=renderer.upload(frame.geometry);
                dirty=false;
            }
            return;
        }
        if (inspection && inspection->yard) return inspection->yard->publish(*inspection,player,renderer,profile);
        if (inspection) return inspection->publish(renderer,profile);
        if (array)
            return;
        if (lab) {
            auto &assembly = lab->material;
            auto &solid = assembly.solid();
            auto piece = assembly.piece();
            std::array<Revision, 4> otherRevision{};
            size_t index = 0;
            for (auto &[id, p] : assembly.pieces())
                otherRevision[index++] = p.body.field().revision;
            if (!fieldUploaded) {
                std::vector<const Scene *> extra;
                for (auto &[id, p] : assembly.pieces())
                    if (&p != piece)
                        extra.push_back(&p.scene);
                labBytes = renderer.upload(solid.scene, piece ? &piece->scene : nullptr,
                                           preview::Packing::standard, extra);
                profile.pending.upload += labBytes;
            }
            if (fieldUploaded != solid.body.field().revision || pieceUploaded != otherRevision) {
                std::vector<preview::FieldCell> cells;
                auto append = [&](const ThermalBody &body) {
                    for (auto &r : body.field().regions) {
                        auto [a, b] = r.support;
                        cells.push_back({{float(a.x), float(a.y), float(a.z)},
                                         float(body.degrees(r.value)),
                                         {float(b.x), float(b.y), float(b.z)},
                                         float(r.active)});
                    }
                };
                append(solid.body);
                if (piece)
                    for (auto &[id, p] : assembly.pieces())
                        append(p.body);
                renderer.uploadField(cells);
                fieldBytes = 16 + cells.size() * sizeof(preview::FieldCell);
                fieldUploaded = solid.body.field().revision;
                pieceUploaded = otherRevision;
            }
            return;
        }
        if (ridge) {
            using Clock = std::chrono::steady_clock;
            if (uploadTrial) {
                auto start = Clock::now();
                fixedBytes = renderer.upload(ridge->view.geometry, &ridge->terrace);
                profile.pending.upload += fixedBytes;
                fixedMs = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
            }
            if (uploadTrial ||
                ridge->journal.affects(uploaded, Ridge::panel,
                                       {Channel::geometry, Channel::appearance, Channel::representation})) {
                auto start = Clock::now();
                partBytes = renderer.uploadPart(ridge->boards);
                profile.pending.upload += partBytes;
                partMs = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
                ++partUploads;
            }
            uploaded = ridge->journal.revision();
            uploadTrial = false;
            return;
        }
        int level = int(world.water * 4000);
        if (dirty || level != waterLevel || changedPlot) {
            if (dirty || level != waterLevel)
                frame = build(style, world, layout());
            if (village) {
                auto pages = villageView.pages(village, frame,bool(kit));
                profile.pending.upload += renderer.uploadPages(pages);
                distantItems = 0;
                for (size_t i = 0; i <= village.lots.size(); ++i)
                    if (pages[i].scene)
                        distantItems += pages[i].scene->items.size();
            } else {
                Scene fixed;
                fixed.items.assign(frame.geometry.items.begin(), frame.geometry.items.begin() + frame.fixedItems);
                if(kit) for(size_t i=0;i<fixed.items.size();++i)
                    if(frame.shell.contains(i)) fixed.items[i].color|=0x40000000u;
                profile.pending.upload += renderer.upload(fixed);
            }
            if(kit) {
                moduleWrites=renderer.place(kit->place(world,village));
                profile.pending.placement+=moduleWrites;
            }
            instances(renderer, true);
            dirty = false;
            changedPlot = false;
            waterLevel = level;
        } else if (stagedUpload)
            instances(renderer, false);
        stagedUpload = false;
    }
    void tick(bool physicsOnly=false) {
        if(session)return session->tick(*this);
        if(geography) {
            player.yaw+=(keys[VK_RIGHT]-keys[VK_LEFT])*.024;
            player.pitch=std::clamp(player.pitch+(keys[VK_UP]-keys[VK_DOWN])*.019,-1.48,1.48);
            Vec right{std::cos(player.yaw),0,-std::sin(player.yaw)};
            Vec d{0,double(keys['E']-keys['Q']),0};
            if(!geography->section)d=d+player.forward()*(keys['W']-keys['S'])+right*(keys['D']-keys['A']);
            geography->move(player,d*((keys[VK_SHIFT]?18.:keys[VK_CONTROL]?1.5:6.)*World::step));
            return;
        }
        if(terrain) {
            terrain->advance();

            if(worldMap)return;
            if(rockView) {
                rockCamera.yaw+=(keys[VK_RIGHT]-keys[VK_LEFT])*.024;
                rockCamera.pitch=std::clamp(rockCamera.pitch+(keys[VK_UP]-keys[VK_DOWN])*.024,-1.48,1.48);
                return;
            }
            player.yaw+=(keys[VK_RIGHT]-keys[VK_LEFT])*.024;
            player.pitch=std::clamp(player.pitch+(keys[VK_UP]-keys[VK_DOWN])*.019,-1.48,1.48);
            if(keys['E'] || keys['Q']) terrain->follow=false;
            if(terrain->follow)priorEye=player.eye;
            else priorEye.reset();
            double scale=terrain->nearOutcrop(player.eye)?terrain->chiselSize()*2:1.;
            terrain->move(player,keys['W']-keys['S'],keys['D']-keys['A'],keys['E']-keys['Q'],
                          (keys[VK_SHIFT]?54.:keys[VK_CONTROL]?1.5*scale:terrain->section?6.*scale:6.)*World::step);
            return;
        }
        if(machine || pairedLab()) {
            player.yaw+=(keys[VK_RIGHT]-keys[VK_LEFT])*.024;
            player.pitch=std::clamp(player.pitch+(keys[VK_UP]-keys[VK_DOWN])*.019,-1.42,workbench()?.04:.28);
            if(valley) {
                distance=std::clamp(distance*(1.+(keys['S']-keys['W'])*.018),2.,52.);
                player.pitch=std::clamp(player.pitch,-1.42,valley->tank()?0.:-.20);
            } else distance=std::clamp(distance+(keys['S']-keys['W'])*.012,.60,(yawLab && gearView==1) || mill || blocks || workbench()?3.8:2.2);
            if(!paused) {
                if(pairedLab()) {
                    if(!contactSlow || ++slowTick==10) {slowTick=0;gearTick();}
                    return;
                }
                machine->advance();
                if(++traceStep==6) {
                    traceStep=0;
                    if(traceCount==rpmTrace.size()) {
                        std::move(rpmTrace.begin()+1,rpmTrace.end(),rpmTrace.begin());
                        --traceCount;
                    }
                    rpmTrace[traceCount++]=machine->read().omega*30/std::numbers::pi;
                }
            }
            return;
        }
        if(site) {
            player.yaw+=(keys[VK_RIGHT]-keys[VK_LEFT])*.024;
            player.pitch=std::clamp(player.pitch+(keys[VK_UP]-keys[VK_DOWN])*.019,-1.47,.04);
            distance=std::clamp(distance+(keys['S']-keys['W'])*(focusFace?.028:.065),focusFace?.7:3.5,12.);
            if(!paused) {
                substep+=keys[VK_SHIFT]?16:1;
                bool stocked=site->wood && site->fire().fuel>0;
                while(substep>=3) {
                    site->step(profile.active?&profile.pending.labMs:nullptr);
                    substep-=3;
                    ++profile.pending.advances;
                }
                if(stocked && !site->fire().fuel) dirty=true;
            }
            return;
        }
        if (inspection) {
            double speed=keys[VK_SHIFT] ? .28 : 1.8;
            player.yaw+=(keys[VK_RIGHT]-keys[VK_LEFT])*World::step*1.35;
            player.pitch=std::clamp(player.pitch+(keys[VK_UP]-keys[VK_DOWN])*World::step,-1.48,1.48);
            Vec f{std::sin(player.yaw),0,std::cos(player.yaw)}, right{f.z,0,-f.x};
            auto move=f*(keys['W']-keys['S'])+right*(keys['D']-keys['A'])+Vec{0,double(keys['E']-keys['Q']),0};
            auto p=player.eye+move*(speed*World::step);
            if(inspection->yard)
                player.eye={std::clamp(p.x,-17.,17.),std::clamp(p.y,.03,27.),std::clamp(p.z,-15.,39.)};
            else player.eye={std::clamp(p.x,-20.,20.),std::clamp(p.y,.03,15.),std::clamp(p.z,-16.,18.)};
            inspection->sun+=float((keys['K']-keys['J'])*World::step);
            return;
        }
        if (array) {
            array->tick();
            return;
        }
        if (lab) {
            lab->tick();
            return;
        }
        if (ridge) {
            observer.yaw += (keys[VK_RIGHT] - keys[VK_LEFT]) * World::step * 1.6;
            observer.pitch =
                std::clamp(observer.pitch + (keys[VK_UP] - keys[VK_DOWN]) * World::step * 1.2, -1.48, 1.48);
            Vec forward = observer.forward(), right{std::cos(observer.yaw), 0, -std::sin(observer.yaw)};
            auto p = observer.eye + (forward * (keys['W'] - keys['S']) + right * (keys['D'] - keys['A'])) *
                                        (4 * World::step);
            observer.eye = {std::clamp(p.x, -3., 8.), std::clamp(p.y, 1., 12.), std::clamp(p.z, -14., -6.5)};
            if (!ridgePaused)
                ridge->tick(profile.active ? &profile.pending.air : nullptr);
            return;
        }
        if(!physicsOnly && overview) {
            observer.yaw += (keys[VK_RIGHT] - keys[VK_LEFT]) * World::step * 1.6;
            observer.pitch = std::clamp(observer.pitch + (keys[VK_UP] - keys[VK_DOWN]) * World::step * 1.2, -1.48, 1.48);
        } else if (!physicsOnly && !tending) {
            player.yaw += (keys[VK_RIGHT] - keys[VK_LEFT]) * World::step * 1.6;
            player.pitch =
                std::clamp(player.pitch + (keys[VK_UP] - keys[VK_DOWN]) * World::step * 1.2, -1.48, 1.48);
            player.walk(frame, keys['W'] - keys['S'], keys['D'] - keys['A'], World::step * breathing.pace(), bool(village));
            if (village) {
                if (carrying() && (std::abs(player.eye.x) >= 7 || player.eye.z < -8.5 || player.eye.z >= 7.5)) {
                    notice = "Use or return the log before leaving this plot";
                    until = GetTickCount64() + 1500;
                }
                if (village.cross(player, frame)) {
                    frame = build(style, world, layout());
                    changedPlot = true;
                    dirty = false;
                    waterLevel = int(world.water * 4000);
                    building = false;
                    until = 0;
                }
            }
        }
        if (!paused) {
            int logs = world.wood.number(Place::fire);
            bool starters = world.starterJ > 0;
            bool burning = world.burning;
            double beforeFuel = world.fuelJ(), beforeVent = world.airState.ventilated;
            double wallJ = world.stove->wallWatts(world.airState.room.wall) * World::step;
            auto work = profile.active ? &profile.pending.air : nullptr;
            if (village) {
                village.lots[village.focus].air = frame.air;
                if (village.tick(work)) {
                    dirty = true;
                    frame.air = village.lots[village.focus].air;
                }
            } else
                world.tick(frame.air, World::step, work);
            dirty |= starters != (world.starterJ > 0);
            if (!dirty && logs != world.wood.number(Place::fire)) {
                refreshConstruction(frame, style, world);
                stagedUpload = true;
            }
            profile.pending.burned += beforeFuel - world.fuelJ();
            profile.pending.toAir += world.contact.exported - wallJ;
            profile.pending.ventilation += world.airState.ventilated - beforeVent;
            if (burning && !world.burning) {
                dirty = true;
                notice = world.rack ? "Fire out   /   U   Add wood     F   Relight"
                                    : "Fire out   /   Wood rack empty";
                until = GetTickCount64() + 3500;
            }
            profile.pending.conduction += world.contact.conducted;
            profile.pending.radiated += world.contact.radiated;
            auto mouth = player.breathPoint();
            breathing.tick(smoke(mouth), world.oxygenAt(mouth), World::step);
        }
    }
};
LRESULT CALLBACK process(HWND win, UINT msg, WPARAM w, LPARAM l) {
    auto game = reinterpret_cast<Game *>(GetWindowLongPtr(win, GWLP_USERDATA));
    if (!game)
        return DefWindowProc(win, msg, w, l);
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_SIZE:
        InvalidateRect(win, nullptr, FALSE);
        return 0;
    case WM_PAINT: {
        if (game->direct) {
            ValidateRect(win,nullptr);
            return 0;
        }
        PAINTSTRUCT paint{};
        auto screen = BeginPaint(win, &paint);
        RECT rect{};
        GetClientRect(win, &rect);
        int x = rect.right, y = rect.bottom;
        int a = std::min(x, y * 16 / 9), b = a * 9 / 16;
        if (game->completedFrame && a > 0 && b > 0) {
            int left = (x - a) / 2, top = (y - b) / 2;
            StretchBlt(screen, left, top, a, b, game->completedFrame, 0, 0, width, height, SRCCOPY);
            // Never flash a black frame between the viewport and its letterbox bars.
            ExcludeClipRect(screen, left, top, left + a, top + b);
        }
        FillRect(screen, &rect, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        EndPaint(win, &paint);
        return 0;
    }
    case WM_SYSKEYDOWN:
        if(w!=VK_F10)break;
        [[fallthrough]];
    case WM_KEYDOWN:
        if (w == VK_ESCAPE && game->worldMap)
            game->worldMap=false;
        else if (w == VK_ESCAPE || w==VK_F10) {
            if(!(l&(1<<30)))game->menuRequest=w==VK_F10?Game::MenuRequest::laboratory:Game::MenuRequest::pause;
        }
        else if (w < 256) {
            if (!game->keys[w])
                game->key(int(w));
            game->keys[w] = true;
        }
        return 0;
    case WM_KEYUP:
        if (w < 256)
            game->keys[w] = false;
        return 0;
    case WM_KILLFOCUS:
        game->sliding = false;
        std::fill_n(game->keys, 256, false);
        game->dragging = false;
        return 0;
    case WM_LBUTTONDOWN:
        if(game->session) {
            RECT r{};GetClientRect(win,&r);
            int w=std::min(r.right,r.bottom*16/9),h=w*9/16;
            if(w && h && game->session->click(*game,
                (GET_X_LPARAM(l)-(r.right-w)/2)*layoutWidth/w,
                (GET_Y_LPARAM(l)-(r.bottom-h)/2)*layoutHeight/h))return 0;
        }
        if(game->worldMap) {
            if(game->mapLayer==7) {
                RECT r{};GetClientRect(win,&r);
                int w=std::min(r.right,r.bottom*16/9),h=w*9/16;
                if(!w || !h)return 0;
                double u=((GET_X_LPARAM(l)-(r.right-w)/2)*double(layoutWidth)/w-20)/512;
                double v=((GET_Y_LPARAM(l)-(r.bottom-h)/2)*double(layoutHeight)/h-28)/512;
                if(u>=0 && u<1 && v>=0 && v<1)game->surveyFlight(4000*u-2000,4000*v-2000,112,3.14159265,-.64);
            }
            return 0;
        }
        if (game->tending && game->world.range()) {
            if (game->inspectingGlass) {
                if (!game->atStand() && !game->inspectingTank)
                    game->key('V');
            } else
                game->rangePointer(win, l, true);
            if (game->sliding)
                SetCapture(win);
            return 0;
        }
        if (game->array) {
            RECT r{};
            GetClientRect(win, &r);
            int w = std::min(r.right, r.bottom * 16 / 9), h = w * 9 / 16;
            if (w && h)
                game->array->pulse((GET_X_LPARAM(l) - (r.right - w) / 2) * layoutWidth / w,
                                   (GET_Y_LPARAM(l) - (r.bottom - h) / 2) * layoutHeight / h);
            return 0;
        }
        game->dragging = true;
        game->last = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        SetCapture(win);
        return 0;
    case WM_MOUSEWHEEL:
        if(game->session && game->session->room.active && game->session->room.garden.active){
            game->session->room.garden.pointer(*game->terrain,0,0,double(GET_WHEEL_DELTA_WPARAM(w))/WHEEL_DELTA);
            return 0;
        }
        break;
    case WM_MOUSEMOVE:
        if (game->sliding && game->tending && game->world.range() && !game->inspectingGlass)
            game->rangePointer(win, l, false);
        if (game->dragging && !game->array && !game->tending) {
            POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            double yaw=(p.x-game->last.x)*game->mouseScale;
            double pitch=(game->last.y-p.y)*game->mouseScale;
            if(game->session && game->session->room.active && game->session->room.garden.active)
                game->session->room.garden.pointer(*game->terrain,yaw,pitch,0);
            else{
                auto &camera=game->camera();
                camera.yaw+=yaw;
                camera.pitch=std::clamp(camera.pitch+pitch,-1.48,1.48);
            }
            game->last = p;
        }
        return 0;
    case WM_LBUTTONUP:
        game->sliding = false;
        game->dragging = false;
        ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        game->sliding = false;
        game->dragging = false;
        return 0;
    case WM_CLOSE:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(win, msg, w, l);
}
struct Display {
    HWND win{};
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP image{};
    void *data{};
    double copyMs{}, paintMs{};
    void beginHud(std::span<const uint32_t> pixels) {
        auto start = Profiler::Clock::now();
        GdiFlush();
        if (!pixels.empty())
            std::memcpy(data,pixels.data(),pixels.size_bytes());
        copyMs = Profiler::elapsed(start);
    }
    void finishFrame(Game &g, Vulkan &renderer) {
        auto start = Profiler::Clock::now();
        if (renderer.direct()) {
            GdiFlush();
            renderer.present({static_cast<uint32_t *>(data),width*height},g.capture);
        } else {
            g.completedFrame = dc;
            RedrawWindow(win, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW);
        }
        paintMs = Profiler::elapsed(start);
    }
    HFONT font = CreateFontA(-16, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY,
                             0, "Segoe UI");
    Display(Game &g) {
        WNDCLASSA wc{};
        wc.lpfnWndProc = process;
        wc.lpszClassName = "SpatialClearing";
        wc.hInstance = GetModuleHandle(nullptr);
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClassA(&wc);
        RECT area{0, 0, width, height}, work{};
        AdjustWindowRect(&area, WS_OVERLAPPEDWINDOW, FALSE);
        SystemParametersInfoA(SPI_GETWORKAREA, 0, &work, 0);
        int trimX = area.right - area.left - width, trimY = area.bottom - area.top - height;
        int units = std::max(1, std::min({width / 16, int(work.right - work.left - trimX) / 16,
                                          int(work.bottom - work.top - trimY) / 9}));
        int w = units * 16 + trimX, h = units * 9 + trimY;
        win =
            CreateWindowA(wc.lpszClassName,
                          "A Simple Little World",
                          WS_OVERLAPPEDWINDOW, (work.left + work.right - w) / 2,
                          (work.top + work.bottom - h) / 2, w, h, nullptr, nullptr, wc.hInstance, nullptr);
        if (!win)
            throw std::runtime_error("Could not open window");
        SetWindowLongPtr(win, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&g));
        BITMAPINFO info{};
        info.bmiHeader = {sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
        image = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &data, nullptr, 0);
        if (!image)
            throw std::runtime_error("Could not allocate presentation surface");
        SelectObject(dc, image);
        SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        std::memset(data,0,width*height*4);
    }
    ~Display() {
        DestroyWindow(win);
        DeleteDC(dc);
        DeleteObject(image);
        DeleteObject(font);
    }
    void caption(int x, int y, const char *s, COLORREF color, int minWidth = 0) {
        SIZE size{};
        int n = int(std::strlen(s));
        GetTextExtentPoint32A(dc, s, n, &size);
        RECT box{x, y, x + std::max(int(size.cx) + 20, minWidth), y + 28};
        auto bg = CreateSolidBrush(RGB(18, 31, 32));
        FillRect(dc, &box, bg);
        DeleteObject(bg);
        SetTextColor(dc, color);
        TextOutA(dc, x + 10, y + 3, s, n);
    }
    void drawHeat(Game &g, Vulkan &renderer) {
        auto &l = *g.lab;
        auto &s = l.body();
        auto piece = l.piece();
        auto pose = s.pose();
        auto f = l.orbit.forward();
        preview::Camera camera{};
        camera.forward[0] = float(f.x);
        camera.forward[1] = float(f.y);
        camera.forward[2] = float(f.z);
        camera.hillX = float(pose.origin.x);
        camera.hillY = float(pose.origin.y);
        camera.hillZ = float(pose.origin.z);
        camera.highlight = 2 + l.mode;
        camera.daylight = float(g.show);
        std::vector<preview::FieldPlacement> placements;
        for (auto &[id, p] : l.material.pieces()) {
            auto t = p.body.pose();
            auto [a, b] = p.fragments.front().support;
            placements.push_back({{float(t.origin.x), float(t.origin.y), float(t.origin.z)},
                                  float(t.x.x),
                                  {float(a.x), float(a.y), float(a.z)},
                                  float(t.x.z),
                                  {float(b.x), float(b.y), float(b.z)},
                                  float(id == l.selected)});
        }
        auto pixels = renderer.draw(camera, {}, {}, pose.x, placements);
        beginHud(pixels);
        if (!g.show)
            return;
        constexpr auto white = RGB(229, 243, 255), mint = RGB(107, 233, 213), grey = RGB(165, 190, 215),
                       gold = RGB(255, 194, 110);
        auto label = [&](int x, int y, COLORREF color, const char *format, auto... args) {
            char line[128];
            std::snprintf(line, sizeof(line), format, args...);
            SetTextColor(dc, color);
            TextOutA(dc, x, y, line, int(std::strlen(line)));
        };
        auto field = s.field();
        double peak = 20;
        for (auto &r : field.regions)
            peak = std::max(peak, s.degrees(r.value));
        auto budget = l.material.budget();
        size_t regions = field.regions.size(), active = field.active();
        if (piece) {
            auto other = piece->body.field();
            for (auto &[id, p] : l.material.pieces()) {
                regions += p.body.field().regions.size();
                active += p.body.field().active();
            }

            peak = 20;
            for (auto &r : other.regions)
                peak = std::max(peak, piece->body.degrees(r.value));
        }
        label(26, 20, mint, "THERMAL LAB    /    %s", g.style == Style::grid ? "GRID" : "MESH");
        if (l.paused)
            label(302, 20, gold, "%s", "PAUSED");
        label(26, 47, white, "%s    /    %s    /    %.2f s", piece ? "Piece" : "16 m cube",
              l.pulse     ? "Heating   30 kW"
              : l.cooling ? "Cooling   20 C bath"
                          : "Insulated",
              .05 * (l.ticks / 3));
        label(452, 20, gold, "%s   %.2f C", piece ? "Piece peak" : "Peak", peak);
        if (piece)
            label(452, 47, grey, "#%llu   %s   %s", (unsigned long long)l.selected,
                  l.slot().offset ? "Far" : "Near", l.slot().spin ? "Turned" : "Straight");
        else
            label(452, 47, grey, "Pose   %s m    /    %s", l.shifted ? "+3" : "0",
                  l.turned ? "30 deg" : "0 deg");
        label(713, 29, mint, "%s", l.mode == 0 ? "TEMPERATURE" : l.mode == 1 ? "REGION SIZE" : "ACTIVITY");
        label(713, 54, grey, "%s", piece ? "Original fit   /   2 x 2 m" : "Top face    /    2 x 2 m corner");
        label(713, 351, white, "%s", l.mode == 0 ? "20 C" : l.mode == 1 ? "16 m" : "Idle");
        label(934, 351, white, "%s", l.mode == 0 ? "140+ C" : l.mode == 1 ? "0.25 m" : "Active");
        label(713, 390, mint, "%zu region%s    /    %zu active", regions, regions == 1 ? "" : "s", active);
        label(713, 419, white, "Stored      %.3f kJ", budget.stored / 1000);
        label(713, 444, white, "Input         %.3f kJ", budget.supplied / 1000);
        label(713, 469, white, "To bath    %.3f kJ", budget.exported / 1000);
        if (piece) {
            label(26, 445, white, "Solid   %.3f kJ", s.budget().stored / 1000);
            label(270, 445, gold, "Piece   %.3f kJ   /   %.3f kg", piece->body.budget().stored / 1000,
                  piece->inventory().mass);
        } else
            label(26, 445, grey, "Geometry    %zu %s", l.material.solid().scene.items.size(),
                  g.style == Style::grid ? "box" : "triangles");
        label(26, 470, mint, "Energy residual    %.2g J", budget.residual());
        if (GetTickCount64() < g.until)
            label(315, 470, gold, "%s", g.notice);
        else if (piece)
            label(315, 470, mint, "%zu loose   /   %zu solid boxes", l.slots.size(),
                  l.material.solid().fragments.size());
        else if (l.mergedSpread > 0)
            label(315, 470, grey, "Merged at %.4f K spread", l.mergedSpread);
        else
            label(315, 470, mint, "[ ]   Cut size   %.3f m", l.sizeSteps * .125);
        label(26, 515, white,
              "X  %s     D  Divide     Tab  Select     F  %s     C  %s     V  View     M  Move     Y  Rotate "
              "    Drag  Orbit",
              piece ? "Reattach" : "Cut corner", l.pulse ? "Stop heat" : "Heat 4 s",
              l.cooling ? "Insulate" : "Cool");
        label(26, 543, mint,
              "P  %s    F5  Save    F9  Load    R  Reset    A  Heat array    J  Woodland    H  Hide    Esc  Menu",
              l.paused ? "Resume" : "Pause");
    }
    void drawArray(HeatArray &a, Vulkan &renderer) {
        bool all = a.sendAll();
        a.published(renderer.uploadSamples(a.samples, a.patch, all));
        preview::Camera camera{};
        camera.highlight = 5;
        camera.eye[0] = float(a.width);
        auto pixels = renderer.draw(camera, {}, {});
        beginHud(pixels);
        constexpr auto white = RGB(229, 243, 255), mint = RGB(107, 233, 213), grey = RGB(165, 190, 215),
                       gold = RGB(255, 194, 110);
        auto label = [&](int x, int y, COLORREF color, const char *format, auto... args) {
            char line[160];
            std::snprintf(line, sizeof(line), format, args...);
            SetTextColor(dc, color);
            TextOutA(dc, x, y, line, int(std::strlen(line)));
        };
        label(18, 15, mint, "HEAT ARRAY     /     %u x %u     /     %zu stores", a.width, a.width / 2,
              a.samples.size());
        label(18, 42, grey, "%s", "Each plate conducts internally and cools into a 20 C bath.");
        label(560, 15, gold, "%u of %zu heaters", a.platesOn(), a.samples.size() / 256);
        label(816, 15, mint, "%s", a.paused ? "PAUSED" : "LIVE    /    60 Hz");
        label(816, 91, mint, "%s", a.fullSweep ? "FULL SWEEP" : "SELECTIVE");
        label(816, 120, white, "Visited    %zu", a.last.evaluated);
        label(816, 147, white, "Changed   %zu", a.last.changed);
        label(816, 174, white, "Step   %.1f us", a.stepUs);
        label(816, 218, mint, "%s",
              a.upload == HeatArray::Upload::automatic ? (all ? "AUTO   /   FULL" : "AUTO   /   PATCH")
              : all                                    ? "FULL UPLOAD"
                                                       : "CHANGED ONLY");
        label(816, 246, white, "Sent   %zu B", a.written);
        label(816, 272, grey, "Field   %zu B", a.samples.size() * 4);
        label(816, 320, mint, "%s", "STORED HEAT");
        label(816, 348, white, "%.2f kJ", a.stored / 1000);
        label(816, 426, grey, "%s", "20 C             68+ C");
        label(18, 470, grey, "%s",
              "0   Idle      1   One plate      2   One eighth      3   Half      4   All plates");
        label(18, 513, white,
              "Click   Add heat      [ ]   Size      V   Solver      U   Upload      P   %s      R   Reset",
              a.paused ? "Resume" : "Pause");
        label(18, 542, mint, "%s", "A   Return to thermal lab      Esc   Menu");
    }
    void drawHearth(Game &g) {
        auto &stove = *g.world.stove;
        constexpr auto mint = RGB(116, 245, 203), gold = RGB(255, 203, 118), white = RGB(248, 244, 229);
        char line[176];
        if (stove.range()) {
            auto &w = g.world;
            if (g.inspectingTank) {
                auto &kit = w.vessels;
                auto &air = g.frame.air;
                double head = std::max(0., kit.level()-WaterKit::throat.lo.y);
                std::snprintf(line, sizeof(line), "HEADER TANK    /    %s    %.3f L    %.1f C",
                              g.paused ? "Paused" : w.raining ? "Rain" : "Dry",
                              kit.reservoir.kg, kit.reservoir.degrees());
                caption(14, 14, line, gold);
                std::snprintf(line, sizeof(line), "Head %.1f cm    %.2f kPa    Usable %.3f L",
                              100*head, 9.81*head, kit.drainable());
                caption(14, 46, line, mint);
                std::snprintf(line, sizeof(line), "Valve %u%%    %.1f mm2    %.1f mL/s",
                              25*kit.valve, 1e6*air.tap.area, kit.dischargeRate*1000);
                caption(14, 78, line, white);
                std::snprintf(line, sizeof(line), "%s    Missed %.1f g    Spill %.1f g",
                              kit.board ? "Board in" : "Clear", 1000*kit.missed.kg, 1000*kit.overflow.kg);
                caption(575, 14, line, white);
                constexpr const char *spots[]{"Left","Middle","Right","Yard","Tap"};
                for (unsigned i=0; i<2; ++i) {
                    auto &cup = kit.cups[i];
                    char temp[24] = "Empty";
                    if (cup.kg)
                        std::snprintf(temp, sizeof(temp), "%.1f C", cup.degrees());
                    std::snprintf(line, sizeof(line), "%s%c   %s    %.3f / %.1f g    %s",
                                  i == g.selectedCup ? "> " : "", 'A'+i, spots[kit.slots[i]], cup.kg*1000,
                                  1000*UprightVessel{i+1,kit.cavity(i),cup}.capacity(),temp);
                    caption(575, 46+32*i, line, i == g.selectedCup ? gold : mint);
                }
                caption(14, 474, "[ ] Valve    B Board    Q Vessel    1-3 Shelf    4 Rain stand    5 Under tap", mint);
                caption(14, 506, "D Pour to tank    E Pour to pan    R Rain    Y Canopy    T Shelf    Tab Range    M Walk", gold);
                caption(14, 537, "X 10x    P Pause    F5 Save    F9 Load    F3 Stats    H Hide", white);
                return;
            }
            auto draft = w.draft(g.frame.air);
            std::snprintf(line, sizeof(line), "RANGE    /    %s     Fire %.0f%%     Wood %.0f g     Flue %s",
                          g.paused ? "Paused" : !w.burning ? "Out" : draft.fire.intensity ? "Lit" : "Damped", 100 * draft.fire.intensity,
                          1000 * w.fuelJ() / w.yieldJPerKg, w.damper ? "open" : "closed");
            caption(14, 14, line, gold);
            std::snprintf(line, sizeof(line), "Inlet %.1f cm2     Draft %+.1f L/s     Low O2 %.3f%%",
                          g.frame.air.fireboxArea * 1e4, -1000 * draft.shaft, w.airState.room.low.oxygenFraction * 100);
            caption(14, 46, line, mint);
            std::snprintf(line, sizeof(line), "Iron   %.0f   /   %.0f   /   %.0f C      Pan %.1f C",
                          stove.temperature(0), stove.temperature(1), stove.temperature(2), stove.temperature(3));
            caption(608, 14, line, white);
            const auto &pool = stove.water();
            if (pool.kg)
                std::snprintf(line, sizeof(line), "%s   %.1f g    %.1f C    %.3f g/s",
                              stove.boilingRate() ? "Boiling" : "Water", pool.kg * 1000,
                              pool.degrees(), stove.vapourRate() * 1000);
            else
                std::snprintf(line, sizeof(line), "%s", pool.exportedKg ? "Pan dry" : "Pan empty");
            caption(608, 46, line, mint);
            std::snprintf(line, sizeof(line), "Jug   %u x 250 g    From pan   %.1f g", stove.remaining(),
                          pool.exportedKg * 1000);
            caption(608, 78, line, white);
            std::snprintf(line, sizeof(line), "Room %.1f C    RH %.1f%%    Vapour %.1f g    %s",
                          w.airState.room.mean(), 100*w.humidity(), 1000*w.moisture.vapourKg,
                          w.day ? "Day" : "Night");
            caption(14, 78, line, white);
            std::snprintf(line, sizeof(line), "Glass %.1f C    Film %.2f g    Open %d%%", w.glassC(),
                          1000*w.moisture.filmKg, 25*w.windowSteps);
            caption(608, 110, line, mint);
            caption(14, 110, stove.idealContact ? "I   Contact   /   Ideal" : "I   Contact   /   Resistive", white);
            if (g.village) {
                std::snprintf(line, sizeof(line), "House %02u   /   %u village fires", g.village.focus + 1,
                              g.village.fires());
                caption(14, 142, line, gold);
            }
            if (g.inspectingGlass) {
                auto &kit = w.vessels;
                constexpr const char *places[]{"1 Left", "2 Middle", "3 Right", "4 Yard", "5 Tap"};
                for (unsigned i = 0; i < 2; ++i) {
                    auto &cup = kit.cups[i];
                    double cap = UprightVessel{i+1, kit.cavity(i), cup}.capacity();
                    char temp[24] = "Empty";
                    if (cup.kg)
                        std::snprintf(temp, sizeof(temp), "%.1f C", cup.degrees());
                    std::snprintf(line, sizeof(line), "%s%c   %s    %.3f / %.1f g    %s",
                        i == g.selectedCup ? "> " : "", 'A'+i, places[kit.slots[i]], cup.kg*1000, cap*1000, temp);
                    caption(i ? 535 : 14, 404, line, i == g.selectedCup ? gold : white);
                }
                std::snprintf(line, sizeof(line), "Drips %.3f g/s    Missed %.2f g    Spill %.2f g",
                              1000*kit.dripRate, 1000*kit.missed.kg, 1000*kit.overflow.kg);
                caption(14, g.village ? 174 : 142, line, mint);
                std::snprintf(line, sizeof(line), "%s    %s    Catch %.2f g/s", w.raining ? "Rain" : "Dry",
                              w.canopy ? "Covered" : "Uncovered", 1000*kit.rainRate);
                caption(608, 142, line, white);
                caption(14, 474, "Q Vessel    1 Left drip    2 Middle    3 Right drip    4 Yard    5 Tap    T Tank    E Pour to pan", mint);
            } else {
                std::snprintf(line, sizeof(line), "T Tank    Q %c    %.3f g    E Pour to pan",
                              'A'+g.selectedCup, 1000*w.vessels.cups[g.selectedCup].kg);
                caption(608, 142, line, gold);
            }
            caption(14, 506, g.inspectingGlass
                ? "Tab Range   R Rain   Y Canopy   [ ] Slide window   N Day/night   W Pour 250 g   F Fire   U Fuel"
                : "Tab Glass   W Pour 250 g   Click plate or 1 2 3   Drag slider or [ ]   N Day/night   F Fire   U Fuel   C Flue", gold);
            caption(14, 537, "X 10x   P Pause   V Window   O Door   G Wind   F5 Save   F9 Load   F7 Sound   F8 Wind audio   H Hide   M Walk", white);
            return;
        }
        auto reading = stove.plateReading(g.world.airState.room, g.world.boundary(), g.world.fixedCooling,
                                          g.world.firePower());
        double watts = stove.receiver() < 0 ? 0 : stove.power * g.world.firePower();
        bool forge = stove.forge();
        std::snprintf(line, sizeof(line), "%s   /   %s    |    Fire  %.0f%%     Pad  %.0f W     Flue  %s",
                      forge ? "FORGE" : "HEARTH", g.paused ? "Paused" : "Live", 100 * g.world.firePower(),
                      watts, g.world.damper ? "open" : "closed");
        caption(14, 14, line, gold);
        std::snprintf(line, sizeof(line),
                      "Stone A %.2f C   B %.2f C   C %.2f C    |    Copper %.2f C   %+.4f C/s",
                      stove.temperature(0), stove.temperature(1), stove.temperature(2), stove.temperature(3),
                      reading.rate);
        if (forge)
            std::snprintf(line, sizeof(line),
                          "Iron  %.1f C    |    Wax  %.1f C    %.1f%% liquid    |    X   Hold for 10x",
                          stove.temperature(2), stove.temperature(3), 100 * stove.state(3).liquid);
        caption(14, 46, line, white);
        const char *names[]{"Stone A", "Stone B", "Stone C", "Copper"};
        if (forge) {
            names[2] = "Iron";
            names[3] = "Wax";
        }
        int shelf = stove.top(Hearth::shelf);
        std::snprintf(line, sizeof(line), "4   Rack   /   %s", shelf < 0 ? "Empty" : names[shelf]);
        caption(806, 230, line, g.lifting == Hearth::shelf ? gold : mint);
        int contacts = int(g.world.contact.links);
        for (int s = 0; s < 3; ++s) {
            int i = stove.top(s);
            std::snprintf(line, sizeof(line), "%d    %s", s + 1,
                          i >= 0   ? names[i]
                          : s == 1 ? "Heat pad"
                                   : "Rest");
            caption(448 + (s - 1) * (forge ? 270 : 216), 404, line, s == g.lifting ? gold : mint, 128);
        }
        std::snprintf(line, sizeof(line), "%d contact%s    %.1f W    |    Pieces to air   %+.1f W", contacts,
                      contacts == 1 ? "" : "s", reading.throughput, reading.allToAir);
        caption(14, 78, line, mint);
        auto &w = g.world;
        std::snprintf(line, sizeof(line), "%s   %.1f%% exposed    |    Contact  %+.1f W    To air  %+.1f W",
                      names[3], 100 * reading.fraction, reading.contactWatts, reading.airWatts);
        caption(14, 110, line, white);
        double fire = w.firePower();
        std::snprintf(line, sizeof(line),
                      forge ? "I   Fire rays %s   |   A %.1f    B %.1f    Iron %.1f    Wax %.1f W"
                            : "I   Fire rays %s   |   A %.1f    B %.1f    C %.1f    Copper %.1f W",
                      stove.radiant ? "on" : "off", fire * stove.radiantWatts(0),
                      fire * stove.radiantWatts(1), fire * stove.radiantWatts(2), reading.radiantWatts);
        caption(14, 142, line, gold);
        double net = reading.secondaryWatts;
        bool small = net != 0 && std::abs(net) < .1;
        std::snprintf(line, sizeof(line), "Y   Radiant exchange %s    |    Net to %s  %+.2f %s",
                      stove.secondary ? "on" : "off", forge ? "wax" : "copper", small ? net * 1000 : net,
                      small ? "mW" : "W");
        caption(14, 174, line, mint);
        caption(688, 110,
                w.fixedCooling ? "Tab   Cooling   /   Fixed 14 W/K" : "Tab   Cooling   /   Exposed area",
                gold, 322);
        std::snprintf(line, sizeof(line), "WOOD    %.1f g     |    Spare   %u x 75 g",
                      w.fuelJ() * 1000 / World::yieldJPerKg, w.rack);
        caption(688, 14, line, gold, 322);
        std::snprintf(line, sizeof(line), "%.1f s at full power     U   Add wood",
                      w.fuelJ() / World::fullWatts);
        caption(688, 46, line, white, 322);
        std::snprintf(line, sizeof(line), "Air %.1f C    O2 %.1f%%    Window %d%%",
                      w.airState.room.low.degrees, 100 * w.airState.room.low.oxygenFraction,
                      25 * w.windowSteps);
        caption(688, 78, line, mint, 322);
        if (w.wood.loadedJ() > 0 || w.wood.consumedKg() > 0 || g.carrying()) {
            std::snprintf(line, sizeof(line), "Cut wood   %.1f g    Ash   %.2f g",
                          1000 * w.wood.loadedJ() / Timber::yield, 1000 * w.wood.ashKg());
            caption(688, 142, line, gold, 322);
            if (g.carrying())
                caption(688, 174, "M   Walk to fireplace to load", white, 322);
        }
        if (g.lifting >= 0)
            std::snprintf(line, sizeof(line), "%s selected    /    1 - 4   Place on stack      %d   Cancel",
                          names[stove.top(g.lifting)], g.lifting + 1);
        else if (forge)
            std::snprintf(line, sizeof(line), "1 - 4   Move pieces    /    %s    /    P   %s",
                          stove.top(1) == 2 && stove.top(2) == 3      ? "3 then 2   Set wax on hot iron"
                          : stove.top(1) == 3 && stove.column(2) == 1 ? "2 then 3   Remove tray to cool"
                                                                      : "2   Heat pad    4   Raised rack",
                          g.paused ? "Resume" : "Pause");
        else if (g.afterheatTrial && g.paused && !w.burning && shelf >= 0 && stove.top(2) == Hearth::plate)
            std::snprintf(
                line, sizeof(line),
                "Afterheat   /   Y   Compare copper rate    4 then 1   Move top piece away    P   Resume");
        else if (g.copperTrial && g.paused)
            std::snprintf(line, sizeof(line), "Copper trial   /   %s    Tab   Compare cooling    P   Resume",
                          stove.top(1) == 1 && stove.column(3) == 1 &&
                                  stove.bounds(3).hi.y == stove.bounds(1).lo.y
                              ? "2 then 1   Uncover copper"
                          : stove.top(1) == 3 && stove.top(0) == 1 ? "1 then 2   Cover copper"
                                                                   : "1 - 4   Move pieces");
        else
            std::snprintf(line, sizeof(line), "1 - 4   Pick top piece    /    %s",
                          !w.fuelJ()   ? (w.rack ? "U   Add wood, then F to relight"
                                                 : "M   Get wood at the bench left of the path")
                          : !w.burning ? "F   Light fire    /    2   Hot pad    4   Raised rack"
                          : stove.radiant && stove.top(2) == Hearth::plate && shelf < 0 && stove.top(0) >= 0
                              ? "1 then 4   Shield copper across the gap"
                          : stove.radiant && shelf >= 0 && stove.top(2) == Hearth::plate &&
                                  stove.bounds(shelf).lo.y == .4375
                              ? "4 then 1   Clear the gap above copper"
                          : stove.receiver() < 0 ? "Place a piece on 2 to draw heat from the fire"
                          : stove.top(1) == stove.receiver()
                              ? "Stack another piece on 2 to conduct heat"
                              : "Move the top piece away and watch its temperature");
        caption(14, 502, line, gold);
        caption(14, 536,
                "M Return   F Fire   C Flue   V Window   O Door   G Wind   P Pause   F5 Save   F9 Load   "
                "F7 Sound   F8 Wind audio   H Hide",
                white);
    }
    void drawBuild(Game &g, const Draft &rates) {
        auto &kit = g.world.workshop;
        auto from = kit.slot(g.selected), to = g.destination;
        auto reason = kit.blocked(g.selected, to, g.player.eye);
        constexpr auto mint = RGB(116, 245, 203), gold = RGB(255, 201, 99), white = RGB(250, 248, 227),
                       coral = RGB(255, 119, 99);
        auto edge = reason ? coral : mint;
        auto forward = g.player.forward();
        Vec right{std::cos(g.player.yaw), 0, -std::sin(g.player.yaw)}, up = cross(forward, right);
        auto outline = [&](int slot, COLORREF color, bool ghost) {
            auto b = Workshop::bounds(slot);
            POINT p[8];
            for (int i = 0; i < 8; ++i) {
                Vec v = Vec{i & 1 ? b.hi.x : b.lo.x, i & 2 ? b.hi.y : b.lo.y, i & 4 ? b.hi.z : b.lo.z} -
                        g.player.eye;
                double z = dot(v, forward);
                if (z < .08)
                    return;
                p[i] = {LONG(512 + 475 * dot(v, right) / z), LONG(288 - 475 * dot(v, up) / z)};
            }
            auto pen = CreatePen(PS_SOLID, 2, color);
            auto old = SelectObject(dc, pen);
            for (int i = 0; i < 8; i++)
                for (int bit : {1, 2, 4})
                    if (!(i & bit)) {
                        MoveToEx(dc, p[i].x, p[i].y, nullptr);
                        LineTo(dc, p[i | bit].x, p[i | bit].y);
                    }
            if (ghost) {
                int a = slot >= 8 ? 4 : 1;
                POINT face[]{p[0], p[a], p[a + 2], p[2]};
                auto brush = CreateHatchBrush(HS_BDIAGONAL, color);
                auto prev = SelectObject(dc, brush);
                Polygon(dc, face, 4);
                SelectObject(dc, prev);
                DeleteObject(brush);
            }
            SelectObject(dc, old);
            DeleteObject(pen);
        };
        outline(from, gold, false);
        outline(to, edge, true);
        char line[192];
        auto &piece = kit.board(g.selected);
        auto inv = piece.inventory();
        std::snprintf(line, sizeof(line), "BUILD   /   Oak %d     %.1f kg    %.1f C     |     %s   %d",
                      g.selected + 1, inv.mass, piece.body.degrees(piece.body.field().regions.front().value),
                      Workshop::site(from), from % 4 + 1);
        caption(14, 14, line, gold);
        std::snprintf(line, sizeof(line), "To   %s   %d    /    %s", Workshop::site(to), to % 4 + 1,
                      reason ? reason : "Ready");
        caption(14, 46, line, edge);
        double area = 0;
        for (unsigned i = 0; i < g.frame.air.count; ++i)
            area += g.frame.air.gaps[i].bands.area();
        std::snprintf(line, sizeof(line),
                      "Cabin opening   %.3f m2     |     Air   %+.2f m3/s  (+ in)     Smoke   %.2f", area,
                      rates.gapFlow, g.world.airState.room.smoke());
        caption(14, 468, line, white);
        caption(14, 502,
                "1-4   Board       Space   Pick at sight       Tab   Change wall / rotate       [ ]   Row    "
                "   E   Place       X   Move section",
                white);
        caption(14, 536,
                "Q   Leave build      WASD   Walk      Drag / arrows   Look      F5   Save      F9   Load    "
                "  F3   Profiler",
                mint);
        SetTextColor(dc, white);
        TextOutA(dc, 506, 277, "+", 1);
    }
    void diagnostics(Profiler &p) {
        if (!p.active)
            return;
        auto &s = p.last();
        constexpr auto cyan = RGB(115, 236, 211), white = RGB(240, 243, 239), grey = RGB(185, 209, 222);
        constexpr double mib = 1024 * 1024;
        int y = s.resident ? (p.right ? 206 : 174) : s.mode == "hearth" ? 110 : 146;
        auto row = [&](COLORREF color, const char *fmt, auto... args) {
            char line[136];
            std::snprintf(line, sizeof(line), fmt, args...);
            caption(p.right ? layoutWidth - 364 : 14, y, line, color, 350);
            y += 26;
        };
        row(cyan, "Loop   %.1f fps    %.2f ms    Cap %s", p.fps, p.fps > 0 ? 1000 / p.fps : 0., p.cap.c_str());
        row(grey,"%s > %s   Sleep %.2f ms", preview::name(p.requested), preview::name(s.effective),s.pacingMs);
        row(white, "p50/95/99/max   %.1f  %.1f  %.1f  %.1f", p.p50, p.p95, p.p99, p.worst);
        if (s.resident)
            row(white, "Updates   %.1f / %u Hz    Debt %.1f ms", p.hz, s.targetHz, s.backlog);
        else
            row(white, "Updates   %.1f / %u Hz     Steps   %u", p.hz, s.targetHz, s.steps);
        row(grey, "Sim %.2f  GPU %.2f  Wait %.2f ms", p.meanTick, s.render.computeMs, s.render.waitMs);
        if (!s.resident)
            row(grey, "Debt  %.1f ms     Carry  %.1f ms", s.backlog, s.remainder);
        if (s.resident) {
            row(cyan, "Houses  %u   In view ~%u   Fires %u", s.resident, s.inView, s.fires);
            row(grey, "Clouds   %zu drawn    %zu live", s.drawnPuffs, s.puffs);
        }
        if (s.mode == "clearing" || s.mode == "ridge" || s.resident)
            row(grey, "Flow  %.1f us    Smoke  %.1f us", s.air.airflowMs * 1000,
                (s.air.collectMs + s.air.driftMs) * 1000);
        if (p.lastBytes < 1024)
            row(white, "Last publish   %.2f ms    %zu B", p.lastPublication, p.lastBytes);
        else
            row(white, "Last publish   %.2f ms    %.1f KiB", p.lastPublication, p.lastBytes / 1024.);
        if(s.mode=="air-series" || s.mode=="air-control" || s.mode=="air-experimental") {
            if(p.hz==0) row(cyan,"%s","Model costs   /   resume to measure");
            else if(s.threeModels) row(cyan,"us/tick   Series %.0f   Ctrl %.0f   Exp %.0f",p.labUs[0],p.labUs[1],p.labUs[2]);
            else row(cyan,"us/tick   Series %.0f   Control %.0f",p.labUs[0],p.labUs[1]);
        } else row(grey, "Items   %zu     Pick queries   %u", s.geometry, s.queries);
        if (s.resident)
            row(white, "Private   %.1f MiB    Vulkan   %.1f MiB", s.committed / mib, s.gpu / mib);
        else {
            row(white, "RAM   %.1f MiB     Private   %.1f MiB", s.working / mib, s.committed / mib);
            row(white, "Tracked   %.2f MiB    Vulkan   %.1f MiB", s.tracked / mib, s.gpu / mib);
        }
        row(cyan, "%s",
            GetTickCount64() < p.feedback ? (p.saved ? "CSV exported beside executable" : "CSV export failed")
                                          : "F2   Side       F3   Close       F4   CSV");
    }
    WindowsAudio audio;
    void drawInspection(Game &g,Vulkan &renderer) {
        auto &a=*g.inspection;
        Vec eye=g.player.eye, f=g.player.forward();
        preview::Camera camera{};
        camera.eye[0]=float(eye.x); camera.eye[1]=float(eye.y); camera.eye[2]=-float(eye.z);
        camera.forward[0]=float(f.x); camera.forward[1]=float(f.y); camera.forward[2]=-float(f.z);
        camera.time=a.sun;
        camera.daylight=float(a.mode);
        camera.lowerExtinction=float(a.poses.size()/4);
        camera.wind=float(a.shadow);
        camera.rain=float(a.path);
        beginHud(renderer.draw(camera,{},{},{1,0,0},{},a.draws));
        if (!g.show) return;
        constexpr auto ivory=RGB(250,246,224), mint=RGB(137,232,207), gold=RGB(255,204,121);
        const char *modes[]={"Sunlight","Chunks + shapes","Normals","Palette"};
        char text[150];
        if(a.yard) {
            auto &y=*a.yard;
            if(y.sculpted()) {
                bool arch=y.subject==Yard::Subject::arch;
                std::string title=arch?"STONE ARCH":y.carving()?"OLD OAK":"OLD TRUNK";
                if(y.grove) title+="    /    Tree "+std::to_string(y.selected+1);
                std::snprintf(text,sizeof(text),"%s    /    7.8125 mm    /    %s    /    %s",title.c_str(),inspection::names[int(a.path)],modes[a.mode]);
                caption(14,14,text,gold);
                bool mesh=inspection::rasterized(a.path);
                std::snprintf(text,sizeof(text),"Cut radius    %.0f mm    /    %zu edited blocks    /    %zu %s",
                    y.radius*7.8125,y.pages.copies.contains(y.selected)?y.pages.copies.at(y.selected).damage.size():size_t(0),
                    mesh?a.triangles:a.source.shaped[0],mesh?"triangles":"shaped cells in source");
                caption(14,46,text,mint);
                if(!y.notice.empty())caption(14,78,y.notice.c_str(),ivory);
                if(y.carving())caption(14,110,y.stockText().c_str(),mint);
                SetTextColor(dc,ivory);
                TextOutA(dc,507,277,"+",1);
                caption(14,502,y.carving()?"1 Tree   2 Front   3 Roots   4 Knot   5 Rear   6 Bark   7 Crown   8 Grove   9 Next tree   T Size   Z Return   B Path   C Display":
                                    arch?"1   Arch    2   Front    3   Keystone    4   Pier    5   Rear    X   Cut    T   Size    Z   Restore    B   Path    C   Display":
                                    "1 Trunk   2 Front   3 Roots   4 Knot   5 Rear   6 Bark   7 Crown   X Cut   T Size   Z Restore   B Path   C Display",ivory);
                caption(14,534,y.carving()?"X Scoop   V Cove   Y Pack / Unpack   WASD Move   Q E Height   Drag Look   J K Sun   L Shadows   F3 Stats   H Hide   Esc Menu":
                    "WASD   Move    Q E   Height    Drag   Look    J K   Sun    L   Shadows    F3   Stats    H   Hide    Esc   Menu",mint);
                return;
            }
            std::snprintf(text,sizeof(text),"STOVE YARD    /    %zu of 100 resident    /    %zu cut here",y.resident.size(),y.pages.copies.size());
            caption(14,14,text,gold);
            std::snprintf(text,sizeof(text),"Selected   %02u    /    Cut radius   %.0f mm    /    %s",y.selected+1,y.radius*7.8125,modes[a.mode]);
            caption(14,46,text,ivory);
            std::snprintf(text,sizeof(text),"B   /   %s     %s",inspection::names[int(a.path)],a.shadow?"":"Sun off");
            caption(752,14,text,mint);
            std::snprintf(text,sizeof(text),"Private    %.1f KiB",y.privateBytes/1024.);
            caption(752,46,text,ivory);
            if(!g.profile.active && eye.y<15) {
                std::snprintf(text,sizeof(text),"Last   /   GPU  %.1f KiB    File read  %.1f KiB    Cut blocks  %u    Evicted  %zu",
                    y.uploaded/1024.,y.reloaded/1024.,y.rebuilt,y.evictions);
                caption(14,78,text,mint);
                if(!y.notice.empty()) caption(14,110,y.notice.c_str(),gold);
            }
            SetTextColor(dc,ivory);
            TextOutA(dc,507,277,"+",1);
            caption(14,502,"X   Cut at aim    T   Size    Z   Restore selected    [ ]   Visit    8   Overview    9   Far end    Home   Return",ivory);
            caption(14,534,"WASD   Move    Q E   Height    Drag   Look    B   Path    C   Display    L   Shadows    F3   Stats    H   Hide    Esc   Menu",mint);
            return;
        }
        bool gallery=a.view==3 || a.view==7;
        std::snprintf(text,sizeof(text),"ASSET STUDY    /    %s     /     %s",gallery ? "Shape gallery" :
                      a.view==2 ? "Castle wall" : a.view==4 ? "Courtyard" : "Cast iron stove",modes[a.mode]);
        caption(14,14,text,gold);
        if (gallery)
            caption(14,46,"15 shapes    /    24 rotations    /    10 cm samples",mint);
        else {
            std::snprintf(text,sizeof(text),"7.8125 mm    /    %d pair%s    /    %.2f MiB shared",a.pairs,
                          a.pairs==1?"":"s",a.bytes/1048576.);
            caption(14,46,text,mint);
        }
        if (a.mode==1) caption(14,78,"Turquoise   Chunk edges      Amber   Shaped cells",ivory);
        auto rightCaption=[&](int y,COLORREF color) {
            SIZE size{};
            GetTextExtentPoint32A(dc,text,int(std::strlen(text)),&size);
            caption(layoutWidth-34-int(size.cx),y,text,color);
        };
        std::snprintf(text,sizeof(text),"B  Switch   /   %s%s",inspection::names[int(a.path)],
                      a.shadow ? "" : "     Shadows off");
        rightCaption(14,mint);
        if(a.meshBytes) {
            std::snprintf(text,sizeof(text),"Mesh   %.2f MiB    /    %zu tris",a.meshBytes/1048576.,a.triangles);
            rightCaption(46,ivory);
        }
        if (a.view==3 && !g.profile.active && g.player.eye==Vec{0,1.65,-4.04} &&
            g.player.yaw==0 && g.player.pitch==0) {
            const char *rows[]={"Cube","Half","Wedge","Corner","Chamfer","Round edge","Round corner",
                                "Low slope","Beveled corner","1/8 slab","2/8 slab","3/8 slab","5/8 slab",
                                "6/8 slab","7/8 slab"};
            SetTextColor(dc,ivory);
            for (int i=0;i<15;++i)
                TextOutA(dc,54,98+i*26,rows[i],int(std::strlen(rows[i])));
        }
        caption(14,502,"1  Stove    2  Wall    3  Shapes    4  Both    5  Detail    6  Rear    7  Curves    R  Copies    C  Display    J K  Sun    L  Shadows",ivory);
        caption(14,534,"WASD  Move     Q E  Height     Shift  Slow     Drag / arrows  Look     Home  Reset     F3  Stats     H  Hide     Esc  Menu",mint);
    }
#include "draft_view.inl"
#include "mechanical_view.inl"
#include "traction_view.inl"
#include "impact_view.inl"
#include "spill_view.inl"
#include "natural_view.inl"
#include "rock_view.inl"
#include "regional_map.inl"
#include "survey_map.inl"
#include "comparison_view.inl"
#include "terrain_view.inl"
#include "geography_view.inl"
#include "pipe_view.inl"
#include "lever_view.inl"
#include "sluice_view.inl"
#include "wheel_view.inl"
    void draw(Game &g, Vulkan &renderer) {
        g.update(renderer);
        // Draw HUD primitives in logical coordinates. Restore device pixels
        // before presenting the DIB, including on the laboratory path.
        int saved = SaveDC(dc);
        SetMapMode(dc, MM_ANISOTROPIC);
        SetWindowExtEx(dc, layoutWidth, layoutHeight, nullptr);
        SetViewportExtEx(dc, width, height, nullptr);
        SelectObject(dc, font);
        if (g.geography || g.terrain || g.lab || g.inspection || g.site || g.machine || g.pairedLab()) {
            if(g.geography) drawGeography(g,renderer);
            else if(g.rockView) drawRockSite(g,renderer);
            else if(g.terrain) {
                drawTerrain(g,renderer);
                if(g.session && g.show && g.session->client.frame && g.session->client.frame->station>=0)
                    shared::drawStation(dc,*g.session->client.frame);
            }
            else if(g.pipeLab) drawPipe(g,renderer);
            else if(g.lever) drawLever(g,renderer);
            else if(g.sluice) drawSluice(g,renderer);
            else if(g.wheel) drawWheel(g,renderer);
            else if(g.spill) drawSpill(g,renderer);
            else if(g.valley) drawNatural(g,renderer);
            else if(g.traction) drawTraction(g,renderer);
            else if(g.impact) drawImpact(g,renderer);
            else if(g.blocks) drawBlocks(g,renderer);
            else if(g.mill) drawMill(g,renderer);
            else if(g.yawLab) drawYaw(g,renderer);
            else if(g.peg) drawPegs(g,renderer);
            else if(g.train) drawTrain(g,renderer);
            else if(g.gearLab) drawGears(g,renderer);
            else if(g.machine) drawMachine(g,renderer);
            else if(g.site) drawSite(g,renderer);
            else if (g.inspection)
                drawInspection(g,renderer);
            else if (g.array)
                drawArray(*g.array, renderer);
            else
                drawHeat(g, renderer);
            if(g.session) {
                SoundScene sound{};
                auto &frame=g.session->client.frame;
                if(frame && frame->station>=0 && !g.terrain->paused && !g.muted &&
                   GetForegroundWindow()==win && !g.session->client.channel()->closed)
                    sound=shared::stationSound(shared::stations.at(frame->station).id,frame->sample);
                audio.play(sound);
            } else if(g.lab)audio.play({});
            diagnostics(g.profile);
            RestoreDC(dc, saved);
            finishFrame(g,renderer);
            return;
        }
        auto &w = g.ridge ? g.ridge->valley : g.world;
        auto rates = w.draft(g.ridge ? g.ridge->view.air : g.frame.air);
        auto localWind = g.ridge ? WindSample{} : w.windAt(g.camera().eye, rates, g.frame.air.obstacles.get());
        SoundScene scene{};
        if (!g.ridge && !g.paused && !g.muted && GetForegroundWindow() == win) {
            scene = listen(g.camera(), localWind, rates.fire.intensity, w.stove ? &*w.stove : nullptr,
                           &w.vessels, &g.frame.air);
            if (g.windMuted)
                scene.windSpeed = 0;
        }
        audio.play(scene);
        Vec f = g.camera().forward(), e = g.camera().eye;
        preview::Camera camera{{float(e.x), float(e.y), float(e.z)},
                               float(w.airState.seconds),
                               {float(f.x), float(f.y), float(f.z)},
                               float(w.day),
                               float(w.extinction * w.airState.room.low.density()),
                               w.windy ? (w.reversed ? -1.f : 1.f) : 0.f,
                               float(w.raining),
                               0u,
                               {1.1f, 1.6f, -.5f},
                               float(w.lit),
                               {0, .86f, 3.79f},
                               float(rates.fire.intensity),
                               float(w.extinction * w.airState.room.high.density()),
                               float(w.boundary()),
                               float(w.blend),
                               float(g.breathing.smoke.strain),
                               float(g.breathing.cough / .55),
                               0u,
                               float(g.breathing.shortage.strain)};
        auto &clouds = g.clouds;
        clouds.clear();
        // Same projection as woodland.comp. Keep spheres touching any edge.
        Vec right{std::cos(g.camera().yaw), 0, -std::sin(g.camera().yaw)};
        Vec up = cross(f, right);
        auto visible = [&](Vec p, double radius) {
            Vec q = p - e;
            double depth = dot(q, f);
            return depth >= -radius &&
                   std::abs(dot(q, right)) <= depth * (512. / 475) + radius * 1.48 &&
                   std::abs(dot(q, up)) <= depth * (288. / 475) + radius * 1.18;
        };
        clouds.reserve(w.airState.plumes.clouds.size());
        auto addClouds = [&](const Plumes &pool) {
            for (const auto &p : pool.clouds) {
                auto pos = p.centre + pool.storageOrigin();
                if (g.village)
                    pos = pos - g.village.lots[g.village.focus].origin;
                if (g.village ? !visible(pos, p.radius) : dot(pos - e, f) < -p.radius)
                    continue;
                clouds.push_back({{float(pos.x), float(pos.y), float(pos.z)},
                                  float(p.radius),
                                  float(w.extinction * p.peak()),
                                  float(p.phase),
                                  float(p.age),
                                  float(p.underObstacle)});
            }
        };
        addClouds(w.airState.plumes);
        if (g.village) {
            for (unsigned i = 0; i < g.village.lots.size(); ++i)
                if (i != g.village.focus)
                    addClouds(g.village.house(i).airState.plumes);
            if (clouds.size() > preview::maxClouds) {
                auto distance = [e](const preview::Cloud &c) {
                    Vec d = Vec{c.centre[0], c.centre[1], c.centre[2]} - e;
                    return dot(d, d);
                };
                std::nth_element(clouds.begin(), clouds.begin() + preview::maxClouds, clouds.end(),
                                 [&](auto &a, auto &b) { return distance(a) < distance(b); });
                clouds.resize(preview::maxClouds);
            }
            if (g.profile.active) {
                auto &s = g.profile.pending;
                s.resident = unsigned(g.village.lots.size());
                s.focus = g.village.focus + 1;
                s.fires = g.village.fires();
                s.drawnPuffs = clouds.size();
                for (unsigned i = 0; i < s.resident; ++i) {
                    s.puffs += g.village.house(i).airState.plumes.clouds.size();
                    auto p = g.village.lots[i].origin - g.village.lots[g.village.focus].origin;
                    s.inView += visible(p + Vec{0, 3.6, 2.5}, 6.);
                }
            }
        }
        Rigid hill{};
        if (g.ridge) {
            auto &up = g.ridge->uphill;
            hill = g.ridge->frames->world(Ridge::upper);
            addClouds(up.airState.plumes);
            addClouds(g.ridge->porch.plumes);
            camera.strain = camera.cough = camera.oxygenStrain = 0;
            camera.hillX = float(hill.origin.x);
            camera.hillY = float(hill.origin.y);
            camera.hillZ = float(hill.origin.z);
            camera.hillSmoke = float(w.extinction * up.airState.room.smoke() / up.airState.room.volume());
            camera.highlight = g.highlight;
        }
        std::array<preview::WindTrail, portCount> streams{};
        unsigned streamCount = 0;
        NetworkFlow net;
        double faceArea = 0, screenFlow = 0;
        if (g.ridge) {
            auto &r = *g.ridge;
            net = networkAirflow(r.regions(), r.links);
            auto trail = [&](const Aperture &a, double rate) {
                if (std::abs(rate) < .01 || streamCount >= streams.size())
                    return;
                auto c = hill.point(a.centre);
                auto h = a.top - a.bottom;
                float phase = float(streamCount) * .38197f;
                streams[streamCount++] = {{float(c.x), float(c.y), float(c.z)},
                                          float(a.area / h),
                                          {float(hill.x.x), 0, float(hill.x.z)},
                                          float(h),
                                          float(rate / a.area),
                                          phase};
            };
            for (size_t i = 0; i < r.screen.size(); i++) {
                auto &a = r.screen[i].opening;
                double rate = net.rooms[2].bands[i];
                screenFlow += rate;
                faceArea += a.area;
                if (r.layout != Layout::bare)
                    trail(a, rate);
            }
            // With the screen gone, anchor the trails to the real window.
            if (r.layout == Layout::bare)
                for (size_t i = 0; i < r.links.size(); i++)
                    trail(r.links[i].band, net.links[i]);
        }
        if (g.trails && !g.ridge) {
            for (unsigned i = 0; i < rates.release.size(); i++) {
                auto &band = rates.release[i];
                if (band.inflowSpeed <= .01)
                    continue;
                auto c = band.origin, n = band.normal;
                streams[streamCount++] = {{float(c.x), float(c.y), float(c.z)},
                                          float(band.width),
                                          {float(n.x), float(n.y), float(n.z)},
                                          float(band.height),
                                          float(band.inflowSpeed),
                                          float(i) * .38197f};
            }
        }
        if (!g.ridge) {
            g.optics(renderer, rates);
            if(g.kit) {
                auto start=Profiler::Clock::now();
                auto &l=g.lights;
                auto &s=g.profile.pending;
                s.lightBytes=0;
                if(l.refresh(w,g.village,rates.fire.intensity)) {
                    s.lightBytes=renderer.uploadLights(l.field,l.method);
                    l.sent=l.method;
                }
                s.lightingMs=Profiler::elapsed(start);
                s.sources=unsigned(l.field.sources().size());
                s.activeLights=l.field.active();
                s.lightPath=VillageLights::names[l.method];
            }
            camera.highlight = !g.tending && g.carrying() ? 7 : w.range() ? 8 : 6;
        }
        if(g.kit) renderer.visibility(g.visibility);
        auto pixels = renderer.draw(camera, clouds, std::span(streams).first(streamCount), hill.x);
        beginHud(pixels);
        if(g.show && g.overview) {
            caption(g.profile.active && !g.profile.right?390:14,14,g.paused ? "Village paused    /    F1  Return     P  Resume" :
                                    "Village live    /    F1  Return     P  Pause",RGB(153,234,203));
        } else if (g.show && g.ridge) {
            auto &r = *g.ridge;
            constexpr auto bright = RGB(247, 245, 226), mint = RGB(153, 234, 203);
            char line[256];
            char gap[40];
            std::snprintf(gap, sizeof(gap), "%d board%s removed", r.missing, r.missing == 1 ? "" : "s");
            const char *screen = r.layout == Layout::screen ? "Sealed"
                                 : r.layout == Layout::gap  ? gap
                                                            : "Removed";
            std::snprintf(line, sizeof(line), "%s  /  Ridge   %.1f s   %s   %s   %s",
                          g.style == Style::grid ? "GRID" : "MESH", r.elapsed,
                          r.warm ? "Warm start" : "Ambient start",
                          r.uphill.reversed ? "Uphill wind" : "Downhill wind", g.ridgePaused ? "PAUSED" : "");
            caption(14, 14, line, mint);
            auto &room = r.uphill.airState.room;
            std::snprintf(line, sizeof(line), "Screen   %s   %.2f m2    Rev %llu", screen, faceArea,
                          static_cast<unsigned long long>(r.journal.revision()));
            caption(14, 46, line, bright);
            std::snprintf(line, sizeof(line), "Cabin   %.1f C    O2  %.2f%%", room.mean(),
                          100 * room.oxygen() / room.volume());
            caption(14, 78, line, mint);
            constexpr int panel = 666;
            auto rounded = [](double q) { return std::abs(q) < .005 ? 0. : q; };
            std::snprintf(line, sizeof(line), "Air   m3/s (+ in)    Screen  %+.2f", rounded(screenFlow));
            caption(panel, 14, line, mint, 344);
            std::snprintf(line, sizeof(line), "Window   Low  %+.2f    High  %+.2f", rounded(net.links.at(0)),
                          rounded(net.links.at(1)));
            caption(panel, 46, line, bright, 344);
            // Normalized pressures use a reference density of 1.2 kg/m³ for display.
            std::snprintf(line, sizeof(line), "Pa    Porch  %+.2f    Cabin  %+.2f",
                          rounded(1.2 * net.rooms[2].pressure), rounded(1.2 * net.rooms[1].pressure));
            caption(panel, 78, line, mint, 344);
            std::snprintf(line, sizeof(line), "Smoke    Porch %.5f    Cabin %.5f", r.porch.room.smoke(),
                          room.smoke());
            caption(14, 440, line, bright);
            std::snprintf(line, sizeof(line), "Outside to porch %.5f    Cabin in %.5f    Last step %.5f/s",
                          r.porch.collected, r.uphill.airState.returned, r.receivedRate);
            caption(14, 472, line, mint);
            if (r.firstArrival >= 0)
                std::snprintf(line, sizeof(line), "First arrival   %.2f s", r.firstArrival);
            else
                std::snprintf(line, sizeof(line), "Awaiting smoke");
            caption(792, 472, line, mint);
            if (g.highlight)
                caption(792, 440, "Smoke highlighted", RGB(255, 207, 131));
            caption(14, 504,
                    "X  Screen   [ ]  Boards   C  Paint   B  Wind   T  Warm / ambient   R  Restart   I  "
                    "Smoke   P  Pause   K  Back",
                    bright);
            std::snprintf(line, sizeof(line),
                          "Uphill   M  Shift %s    Y  Turn %s     WASD  Fly    Drag / arrows  Look    Home  "
                          "View    H  Hide    Esc  Menu",
                          r.shifted ? "-3 m" : "0 m", r.turned ? "30 deg" : "0 deg");
            caption(14, 536, line, mint);
        } else if (g.show && g.tending) {
            drawHearth(g);
        } else if (g.show && g.building && !g.ridge) {
            drawBuild(g, rates);
        } else if (g.show) {
            char line[256];
            constexpr auto bright = RGB(247, 245, 226), mint = RGB(153, 234, 203);
            constexpr auto warning = RGB(255, 177, 110);
            std::snprintf(line, sizeof(line), "%s  /  %s   %s   %s   |   Bucket %.2f / 12 L   |   %s  %s",
                          g.style == Style::grid ? "GRID" : "MESH", w.day ? "Day" : "Night",
                          w.windy ? (w.reversed ? "Wind reversed" : "Wind") : "Calm",
                          w.raining ? "Rain" : "Dry", 1000 * w.water,
                          g.player.inside() ? "Inside" : "Outside", g.paused ? "PAUSED" : "");
            caption(14, 14, line, mint);
            std::snprintf(line, sizeof(line), "Low %.1f C   High %.1f C   Layer %.2f m   Smoke %.2f   |   %s",
                          w.airState.room.low.degrees, w.airState.room.high.degrees, w.boundary(),
                          w.airState.room.smoke(), g.frame.air.shaft.area > 0 ? "Flue open" : "Flue blocked");
            caption(14, 46, line, bright);
            auto rounded = [](double q) { return std::abs(q) < .005 ? 0. : q; };
            std::snprintf(line, sizeof(line),
                          "m3/s (+ in)  Door %+.2f  Window %+.2f  Flue %+.2f  Intake %+.2f  Gaps %u  %+.2f",
                          rounded(rates.entrance), rounded(rates.side), rounded(rates.shaft),
                          rounded(rates.intake), g.frame.air.count, rounded(rates.gapFlow));
            caption(14, 78, line, mint);
            std::snprintf(line, sizeof(line),
                          "Window %s%d%%  %.2f m2   Air %.2f m3/s   Eye %.2f m  %.1f C   Light / m %.0f%%",
                          w.sash == Sash::sliding   ? ""
                          : w.sash == Sash::topOpen ? "high "
                                                    : "low ",
                          w.windowSteps * 25, g.frame.air.side.area(), rates.exchange, e.y, w.degreesAt(e),
                          100 * (g.village ? std::exp(-World::extinction * g.smoke(e)) : w.transmission(e)));
            caption(14, 110, line, bright);
            if (g.village) {
                std::snprintf(line, sizeof(line), "Village   House %02u / 20    Fires %u    F5 Save all    F9 Load",
                              g.village.focus + 1, g.village.fires());
                caption(14, 142, line, RGB(255, 217, 136));
            } else if (w.airState.returned > 0) {
                std::snprintf(line, sizeof(line), "Smoke back in %.4f", w.airState.returned);
                caption(14, 142, line, mint);
            }
            const auto &breath = g.breathing;
            const Vec mouth = g.player.breathPoint();
            const double oxygen = w.oxygenAt(mouth);
            const bool low = oxygen < Breathing::lowOxygen;
            const bool clean = g.smoke(mouth) < .011;
            const char *state = breath.cough > 0                  ? "Coughing"
                                : low                             ? "Low oxygen"
                                : clean && breath.effort() > .005 ? "Recovering"
                                : breath.smoke.strain >= .65      ? "Gasping"
                                : breath.smoke.strain >= .25      ? "Laboured"
                                : clean                           ? "Clear"
                                                                  : "Smoky";
            std::snprintf(line, sizeof(line), "Mouth O2  %.1f%%     |     %s", 100 * oxygen, state);
            caption(706, 14, line, low || breath.effort() > .25 ? warning : mint, 304);
            std::snprintf(line, sizeof(line), "Strain     Smoke %.0f%%     O2 %.0f%%",
                          100 * breath.smoke.strain, 100 * breath.shortage.strain);
            caption(706, 46, line, breath.effort() > .25 ? warning : bright, 304);
            std::snprintf(line, sizeof(line), "O2     Low %.1f%%     High %.1f%%",
                          100 * w.airState.room.low.oxygenFraction,
                          100 * w.airState.room.high.oxygenFraction);
            caption(706, 78, line, mint, 304);
            double fire = rates.fire.intensity;
            std::snprintf(line, sizeof(line), "Fire %.0f%%  %.1f kW  |  %.0f g  U Wood", 100 * fire,
                          World::fullWatts * fire / 1000, w.fuelJ() * 1000 / World::yieldJPerKg);
            caption(706, 110, line, w.burning && fire < 1 ? warning : bright, 304);
            std::snprintf(line, sizeof(line), "Local wind  ~%.2f m/s%s", length(localWind.velocity),
                          g.muted ? "    Muted" : g.windMuted ? "    Wind muted" : "");
            caption(706, 142, line, mint, 304);
            if (w.range()) {
                std::snprintf(line, sizeof(line), "Room RH %.1f%%   Film %.2f g", 100*w.humidity(), 1000*w.moisture.filmKg);
                caption(706, 174, line, bright, 304);
            }
            if (!g.village || !g.profile.active || !g.profile.right)
                caption(766, 470, "F7  Sound    F8  Wind audio", mint, 244);
            caption(
                14, 504,
                "WASD Move  Drag/arrows Look  Z Crouch  O Door  V Window  T High/low  Y Canopy  "
                "F Fire  C Flue  L Lantern  H Hide",
                bright);
            caption(14, 536,
                    g.village ? "[] Window  X Boards  R Rain  G Wind  B Reverse  I Trails  N Night  P Pause  Q Build  M Range  F3 Stats" :
                    "[] Window  X Boards  R Rain  G Wind  B Reverse  I Trails  N Night  P Pause  "
                    "Q Build  M Hearth  J Lab  K Ridge  F3 Stats",
                    mint);
            const char *actions[] = {
                "",
                "",
                w.opened ? (g.player.inDoorway() ? "Step clear of door" : "E   Close door") : "E   Open door",
                w.windowSteps ? "E   Close window" : "E   Open window",
                w.burning    ? "E   Put out fire"
                : !w.fuelJ() ? "U   Add wood"
                             : "E   Light fire",
                "E   Lantern",
                "Rain collector",
                "E   Flue"};
            unsigned t = g.target();
            const auto &wood = w.wood;
            using Place = Timber::Place;
            if (g.carrying()) {
                std::snprintf(line, sizeof(line), "Wood #%02d   375 g   /   %s", wood.find(Place::hand) + 1,
                              Game::atBench(t) ? "E   Return to bench"
                              : t == hearth    ? "Ready to load"
                                               : "Carry to the fireplace inside");
                caption(14, 470, line, RGB(255, 220, 164));
            }
            if (Game::atBench(t) && !g.carrying()) {
                int ready = wood.number(Place::bench);
                std::snprintf(line, sizeof(line),
                              "Timber   /   %d sections left    %d pieces ready    |    %s", wood.remaining(),
                              ready,
                              wood.onBlock()     ? "E   Split section"
                              : ready            ? "E   Pick up wood"
                              : wood.remaining() ? "E   Saw section"
                                                 : "Log used up");
                caption(14, 470, line, RGB(255, 220, 164));
            } else if (t == hearth && g.carrying()) {
                caption(433, 345, "E   Load wood", bright);
            } else if (t >= door && t <= flue)
                caption(452, t == hearth ? 464 : 345, actions[t], bright);
            else if (!g.carrying() && e.z < -4 && f.z > .5)
                caption(14, 470, "E   Interact    /    Wood bench left of path    |    Cabin ahead", bright);
            SetTextColor(dc, bright);
            TextOutA(dc, 506, 277, "+", 1);
        }
        if (g.kit && g.show && !g.tending && !g.building && !g.ridge && !g.lab) {
            char status[120];
            auto &s=g.lastDraw;
            std::snprintf(status,sizeof(status),"%sF6  %s    %u / %u parts    %u far    %u tris",
                          g.village && !g.overview?"F1  Overview    ":"",
                          preview::modes[unsigned(g.visibility)],s.visible,s.candidates,s.coarse,s.triangles);
            if(preview::regionSize(g.visibility))
                std::snprintf(status,sizeof(status),"F6  %s    %u groups    %u / %u tested    %u drawn",
                              preview::modes[unsigned(g.visibility)],s.groupTests,s.partTests,s.candidates,s.visible);
            int x=g.profile.active && !g.profile.right?390:14;
            caption(x,395,status,RGB(255,216,145));
            auto &l=g.lights;
            std::snprintf(status,sizeof(status),"F11  %s    %u / %zu lights on",
                          VillageLights::names[l.method],l.field.active(),l.field.sources().size());
            if(g.profile.active)
                std::snprintf(status+std::strlen(status),sizeof(status)-std::strlen(status),
                              "   Sample   %u tests   %u rays   %u lit",s.lightVisits,s.shadowRays,s.lightHits);
            caption(x,367,status,RGB(255,216,145));
            if(w.panel) {
                auto i=g.overview ? g.selectedLot : g.village.focus;
                auto &house=g.village.house(i);
                auto &part=house.panel->solid();
                auto inv=part.inventory();
                bool stored=Panel::stored(part);
                auto &air=i==g.village.focus ? g.frame.air : g.village.lots[i].air;
                double opening=0;
                for(unsigned j=0;j<air.count;++j)
                    if(air.gaps[j].normal.x<0) opening+=air.gaps[j].bands.area();
                std::snprintf(status,sizeof(status),"Panel %02u    %.1f kg    %.2f MJ    West %.2f m2    Bucket %s",
                              i+1,inv.mass,inv.energy/1e6,opening,air.bucketCovered?"covered":"exposed");
                caption(x,g.profile.active?311:174,status,RGB(153,234,203));
                std::snprintf(status,sizeof(status),"Space  %s     %s",
                              stored?"Reinstall panel":"Move to trestles",g.overview?"[ ]  Select house":"J  Wall     K  Bucket");
                caption(x,g.profile.active?339:202,status,RGB(255,216,145));
                auto heat=house.panelReading();
                std::snprintf(status,sizeof(status),"%s %.3f C    %s %.3f C    %s",
                              stored?"Top":"Inner",heat.degrees[0],stored?"Under":"Outer",heat.degrees[1],
                              !g.paused && g.keys[VK_SHIFT]?"4x time":"Shift  4x time");
                caption(x,g.profile.active?227:230,status,RGB(153,234,203));
                std::snprintf(status,sizeof(status),"To panel    Room %+.1f W    Outside %+.1f W",
                              0.-heat.low-heat.high,0.-heat.outside);
                caption(x,g.profile.active?255:258,status,RGB(153,234,203));
            }
        }
        if (g.show && w.legacyOxygen)
            caption(14, 395, "Regression   /   accelerated oxygen", RGB(255, 203, 118));
        if (!g.lab && !g.ridge && g.show && g.until > GetTickCount64())
            caption(g.village && g.profile.active && !g.profile.right ? 380 : 14, 435,
                    g.notice, RGB(255, 220, 164));
        diagnostics(g.profile);
        RestoreDC(dc, saved);
        finishFrame(g,renderer);
    }
    void save(const std::filesystem::path &name) {
        GdiFlush();
        std::ofstream stream(name, std::ios::binary);
        stream.exceptions(std::ios::badbit | std::ios::failbit);
        stream << "P6\n" << width << " " << height << "\n255\n";
        auto p = static_cast<unsigned char *>(data);
        for (int i = 0; i < width * height; ++i, p += 4) {
            stream.put(p[2]);
            stream.put(p[1]);
            stream.put(p[0]);
        }
    }
};

#include "surface_check.inl"
#include "yard_check.inl"
#include "module_check.inl"
#include "light_check.inl"
#include "wall_check.inl"
#include "survey_optics.inl"
#include "survey_light.inl"

void benchmarkAssets(Game &g, Display &display, Vulkan &renderer, const std::filesystem::path &dir) {
    std::string prefix=g.style==Style::grid ? "asset-grid-" : "asset-mesh-";
    auto &a=*g.inspection;
    g.show=false;
    std::ofstream output(dir/(prefix+"timings.csv"));
    output.exceptions(std::ios::failbit|std::ios::badbit);
    output<<"view,instances,placement_B,shared_B,allocated_B,publication_ms,frames,compute_p50_ms,"
             "compute_p95_ms,total_p50_ms,total_p95_ms,readback_B\n";
    auto save=[&](std::string name){
        g.capture=true;
        display.draw(g,renderer);
        display.save(dir/(prefix+name+".ppm"));
        std::memset(display.data,0,width*height*4);
        g.capture=false;
    };
    for (auto [key,name] : {std::pair{1,"stove"},{2,"wall"},{5,"detail"},{3,"gallery"},{7,"curves"},
                            {4,"one"},{4,"four"},{4,"twelve"}}) {
        a.mode=0;
        if (key==4 && name!=std::string_view("one")) a.repeat(g.player);
        a.focus(g.player,key);
        if (key==4) g.player=Walker{{6.8,7.5,-8.4},-.53,-.48};
        auto start=Profiler::Clock::now();
        g.update(renderer);
        double publish=Profiler::elapsed(start);
        std::array<double,60> gpu{},total{};
        preview::FrameStats stats;
        for (int i=-10;i<60;++i) {
            MSG msg;
            while (PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) {
                if (msg.message==WM_QUIT) throw std::runtime_error("Inspection interrupted");
                if (msg.message==WM_PAINT || msg.message==WM_SIZE) DispatchMessage(&msg);
            }
            start=Profiler::Clock::now();
            display.draw(g,renderer);
            stats=renderer.retire();
            if (i>=0) {
                total[i]=Profiler::elapsed(start);
                gpu[i]=stats.computeMs;
            }
            if (stats.nodeBytes!=a.bytes || (renderer.direct() && stats.readbackBytes))
                throw std::runtime_error("Unexpected asset transfer");
        }
        std::sort(gpu.begin(),gpu.end());
        std::sort(total.begin(),total.end());
        output<<name<<','<<a.poses.size()/4<<','<<a.poses.size()*4<<','<<a.bytes<<','
              <<renderer.allocatedBytes()<<','<<publish<<",60,"<<gpu[29]<<','<<gpu[56]<<','
              <<total[29]<<','<<total[56]<<','<<stats.readbackBytes<<'\n';
        save(name);
        if (key==1 || key==3) {
            // Normal and coverage pass for the independent surface comparison.
            if (key==1) {
                a.poses.resize(4);
                renderer.uploadSamples(a.poses,{},true);
            }
            a.mode=4;
            save(std::string(name)+"-mask");
        }
    }
}

// Paired replay. Finish each frame for attribution, without the live pacing sleep.
// Capture checks are separate from the measured population.
#include "terrain_study.inl"
#include "pacing_study.inl"
#include "riverlands_study.inl"
#include "survey_settlement.inl"
#include "geography_study.inl"

void benchmarkRenderer(Game &g, Display &display, Vulkan &renderer, const std::filesystem::path &dir) {
    auto id = std::string(g.style == Style::grid ? "grid-" : "mesh-") + (g.direct ? "gpu" : "cpu");
    std::ofstream out(dir/("renderer-"+id+".csv"));
    out.exceptions(std::ios::failbit|std::ios::badbit);
    out << "scene,frame,total_ms,simulation_ms,publication_ms,draw_ms,gpu_compute_ms,gpu_tail_ms,"
           "wait_ms,acquire_ms,submit_ms,present_ms,cpu_copy_ms,finish_ms,hud_pack_ms,geometry_upload_B,"
           "optics_B,overlay_B,readback_B,nodes_B,node_span_B,allocation_B,device_local_B,images\n";
    g.muted = true;
    for (int phase=0; phase<3; ++phase) {
        const char *name = phase == 0 ? "street" : phase == 1 ? "range" : "tank";
        if (phase == 1)
            g.key('M');
        if (phase == 2) {
            g.key('T');
            g.key('5');
            for (int i=0; i<4; ++i)
                g.key(VK_OEM_6);
        }
        for (int i=-20; i<=120; ++i) {
            MSG msg;
            while (PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) {
                if (msg.message == WM_QUIT)
                    throw std::runtime_error("Renderer benchmark interrupted");
                if ((msg.message < WM_KEYFIRST || msg.message > WM_KEYLAST) &&
                    (msg.message < WM_MOUSEFIRST || msg.message > WM_MOUSELAST))
                    DispatchMessage(&msg);
            }
            if (phase == 0)
                g.player.yaw = 1.04+.29*std::sin(.03*i);
            if (i == 40 || i == 80)
                g.key(phase == 2 ? 'B' : 'V');
            g.capture = i == 120;
            g.show = !g.capture;
            g.until = 0;
            auto &sample = g.profile.pending;
            sample = {};
            auto start = Profiler::Clock::now();
            g.update(renderer);
            double publish = Profiler::elapsed(start);
            auto step = Profiler::Clock::now();
            g.tick();
            double simulation = Profiler::elapsed(step);
            auto draw = Profiler::Clock::now();
            display.draw(g,renderer);
            double submission = Profiler::elapsed(draw);
            auto s = renderer.retire();
            double total = Profiler::elapsed(start);
            if (g.capture) {
                display.save(dir/("renderer-"+id+"-"+name+".ppm"));
                std::memset(display.data,0,width*height*4);
                auto state = g.village.encode(g.player);
                std::ofstream f(dir/("renderer-"+id+"-"+name+".village"),std::ios::binary);
                f.exceptions(std::ios::badbit | std::ios::failbit);
                f.write(reinterpret_cast<const char *>(state.data()),std::streamsize(state.size()));
                continue;
            }
            if (i < 0)
                continue;
            if (g.direct && (s.readbackBytes || !s.images))
                throw std::runtime_error("Unexpected direct frame transfer");
            out << name << ',' << i << ',' << total << ',' << simulation << ',' << publish << ','
                << submission << ',' << s.computeMs << ',' << s.transferMs << ',' << s.waitMs << ','
                << s.acquireMs << ',' << s.submitMs << ',' << s.presentMs << ',' << display.copyMs << ','
                << display.paintMs << ',' << s.overlayMs << ',' << sample.upload << ',' << sample.opticalBytes
                << ',' << s.overlayBytes << ',' << s.readbackBytes << ',' << s.nodeBytes << ','
                << s.reservedNodeBytes << ',' << renderer.allocatedBytes() << ',' << s.localBytes
                << ',' << s.images << '\n';
        }
    }
}

// Play the same inputs as the interactive host and capture the composed window surface.
void benchmarkArray(Vulkan &renderer) {
    using Clock = std::chrono::steady_clock;
    for (unsigned w : {64, 128, 256})
        for (unsigned level : {0, 1, 3, 4}) {
            HeatArray a(w, level);
            preview::Camera camera{};
            camera.highlight = 5;
            camera.eye[0] = float(w);
            auto frame = [&] { return renderer.draw(camera, {}, {}); };
            for (int i = 0; i < 90; i++)
                a.tick();
            a.published(renderer.uploadSamples(a.samples, {}, true));
            std::vector<unsigned> pixels(width * height);
            auto capture = [&] {
                auto p = frame();
                std::copy(p.begin(), p.end(), pixels.begin());
            };
            capture();
            unsigned invalid[]{w + 1, unsigned(a.samples.size())};
            auto wrong = a.samples;
            wrong[w + 1] = 1000;
            try {
                renderer.uploadSamples(wrong, invalid, false);
                throw std::runtime_error("invalid patch accepted");
            } catch (const std::invalid_argument &) {
            }
            if (!std::equal(pixels.begin(), pixels.end(), frame().begin()))
                throw std::runtime_error("invalid patch committed");
            std::array<std::vector<double>, 5> times;
            size_t bytes = 0;
            for (int i = 0; i < 105; i++) {
                auto timed = [&](int channel, auto fn) {
                    auto start = Clock::now();
                    fn();
                    if (i >= 5)
                        times[channel].push_back(
                            std::chrono::duration<double, std::micro>(Clock::now() - start).count());
                };
                timed(0, [&] { a.tick(); });
                timed(1, [&] { a.published(renderer.uploadSamples(a.samples, a.patch, false)); });
                if (i >= 5)
                    bytes += a.written;
                std::span<const unsigned> result;
                timed(2, [&] { result = frame(); });
                std::copy(result.begin(), result.end(), pixels.begin());
                timed(3, [&] { renderer.uploadSamples(a.samples, {}, true); });
                timed(4, [&] { result = frame(); });
                if (!std::equal(pixels.begin(), pixels.end(), result.begin()))
                    throw std::runtime_error("array patch pixels differ");
            }
            std::cout << "array " << a.samples.size() << " heaters " << a.platesOn() << " mean_patch_B "
                      << bytes / 100. << " full_B " << a.samples.size() * sizeof(float);
            for (auto &v : times) {
                std::sort(v.begin(), v.end());
                std::cout << " us " << v[50] << "/" << v[94] << "/" << v[98] << "/" << v[99];
            }
            std::cout << std::endl;
        }
}
void benchmarkGrid(Game &g, Display &display, Vulkan &renderer) {
    if (g.style != Style::grid)
        throw std::invalid_argument("Use microvoxel for grid benchmark");
    g.key('J');
    g.show = false;
    for (int i = 0; i < 240; i++)
        g.tick();
    g.key('P');
    g.key('Y');
    using Clock = std::chrono::steady_clock;
    Scene columns;
    for (int x = 0; x < 64; x++)
        for (int z = 0; z < 64; z++) {
            double a = x * .25 - 8, b = z * .25 - 8;
            double height = 8. - .25 * ((x * 5 + z * 7) % 9);
            gridBox(columns, {{a, -8, b}, {a + .25, height, b + .25}}, 1, 0xffffff);
        }
    for (int phase = 0; phase < 3; phase++) {
        if (phase) {
            g.key('X');
            g.key('Y');
        }
        g.update(renderer);
        auto &m = g.lab->material;
        const Scene &primary = phase == 2 ? columns : m.solid().scene;
        int repetitions = phase == 2 ? 30 : 2000;
        std::vector<unsigned> baseline(width * height);
        for (auto packing :
             {preview::Packing::standard, preview::Packing::minimumPitch, preview::Packing::adaptive}) {
            size_t bytes{};
            auto publish = [&] {
                bytes = renderer.upload(primary, m.piece() ? &m.piece()->scene : nullptr, packing);
            };
            publish();
            for (int i = 0; i < 4; i++)
                display.drawHeat(g, renderer);
            if (packing == preview::Packing::standard)
                std::memcpy(baseline.data(), display.data, baseline.size() * 4);
            else if (std::memcmp(baseline.data(), display.data, baseline.size() * 4))
                throw std::runtime_error("packed grid pixels differ");
            auto start = Clock::now();
            for (int i = 0; i < repetitions; i++)
                publish();
            auto ready = Clock::now();
            for (int i = 0; i < 60; i++)
                display.drawHeat(g, renderer);
            auto done = Clock::now();
            std::cout << "fixture " << phase << " encoding " << int(packing) << " bytes " << bytes
                      << " publish us "
                      << std::chrono::duration<double, std::micro>(ready - start).count() / repetitions
                      << " frame ms " << std::chrono::duration<double, std::milli>(done - ready).count() / 60
                      << std::endl;
        }
    }
}
// Run ordinary controls and simulation ticks. No temperatures or rates are
// assigned by the trial. Leave the last placement for the player.
template <class Input> void prepareCopper(Input key) {
    key('M');
    key('I'); // Preserve the contact and convection control.
    key('Y');
    key('U');
    key('O');
    key('V');
    key('1');
    key('2');
    key('F', 3600);
    key('2');
    key('3');
    key('1');
    key('2', 480);
    key('F');
    key('2');
    key('1');
    key('3');
    key('2');
    key('3');
    key('2', 2400);
    key('P');
}
template <class Input> void prepareForge(Input key) {
    key('M');
    key('U');
    key('U');
    key('U');
    key('O');
    key('V');
    key('F', 12600);
    key('F');
    key('P');
}
template <class Input> void prepareAfterheat(Input key) {
    key('M');
    key('U');
    key('O');
    key('V');
    key('1');
    key('2');
    key('F', 6600);
    key('F');
    key('2');
    key('4');
    key('P');
}
void tour(Game &g, Display &display, Vulkan &renderer, const std::filesystem::path &root) {
    std::filesystem::create_directories(root);
    auto check = [](bool ok, const char *message) {
        if (!ok)
            throw std::runtime_error(message);
    };
    auto view = [&](const char *name) {
        display.draw(g, renderer);
        display.save(root / (std::string(name) + ".ppm"));
        std::cout << name << " " << g.camera().eye.x << " " << g.camera().eye.z << " target " << g.target()
                  << std::endl;
    };
    auto key = [&](int k, int ticks = 0) {
        SendMessage(display.win, WM_KEYDOWN, k, 0);
        g.update(renderer);
        for (int i = 0; i < ticks; i++)
            g.tick();
        SendMessage(display.win, WM_KEYUP, k, 0);
    };
    view("arrival");
    auto initial = g.world;
    key(VK_LEFT, 23);
    key('W', 83);
    key(VK_RIGHT, 19);
    key(VK_DOWN, 25);
    auto staticBytes = g.profile.pending.upload;
    auto woodBytes = g.profile.pending.placement;
    view("wood-bench");
    check(Game::atBench(g.target()), "bench out of reach");
    key('E');
    check(g.world.wood.onBlock(), "could not saw stock");
    view("wood-cut");
    key('E');
    view("wood-split");
    key('E');
    check(g.carrying(), "no split in hand");
    check(g.profile.pending.upload == staticBytes &&
              g.profile.pending.placement == woodBytes + 16 + 32 + 5 * 32 + 32,
          "timber publication size");
    key('E');
    check(!g.carrying(), "return failed");
    key('E');
    key(VK_UP, 25);
    key(VK_RIGHT, 25);
    key('W', 63);
    view("wood-carry");
    check(g.target() == door, "lost door while carrying");
    key('E');
    key('W', 23);
    key(VK_LEFT, 11);
    key('W', 47);
    key(VK_DOWN, 24);
    view("wood-load");
    check(g.target() == hearth, "lost hearth while carrying");
    key('E');
    check(!g.carrying() && g.world.wood.loadedJ() == Timber::pieceJ, "load failed");
    key('M');
    view("wood-grate");
    key('M');
    key('F', 600);
    key('M');
    view("wood-burning");
    check(g.world.wood.ashKg() > 0 && g.world.starterJ == World::chargeJ, "wrong burn order");
    key('M');
    g.world = initial;
    g.player = {};
    g.until = 0;
    g.dirty = true;
    key('M');
    key('F', 600);
    auto &screenTrial = *g.world.stove;
    check(screenTrial.temperature(3) > 12 && screenTrial.radiantWatts(3) > 0, "no radiant heating");
    view("radiant-open");
    key('1');
    key('4', 600);
    view("radiant-shield");
    std::cout << "radiant-plate " << screenTrial.radiantWatts(3) << " W, shield "
              << screenTrial.temperature(2) << " C" << std::endl;
    check(screenTrial.radiantWatts(3) == 0 && screenTrial.temperature(2) > 12, "rack failed to shield plate");
    key('4');
    key('1');
    check(screenTrial.radiantWatts(3) > 0, "shield persisted");
    key('M');
    g.world = initial;
    g.dirty = true;
    prepareAfterheat(key);
    auto read = [&] {
        return g.world.stove->plateReading(g.world.airState.room, g.world.boundary(), false,
                                           g.world.firePower());
    };
    auto on = read();
    check(g.paused && !g.world.burning && on.secondaryWatts > 0 && !on.contactWatts && !on.radiantWatts,
          "afterheat gap");
    view("afterheat-on");
    key('Y');
    check(!read().secondaryWatts && read().rate < on.rate, "secondary control");
    view("afterheat-off");
    key('Y');
    key('4');
    key('1');
    check(read().secondaryWatts < on.secondaryWatts, "stale radiant cache");
    key('P');
    key('M');
    g.world = initial;
    g.world.stove.emplace(true);
    g.resetContacts();
    g.dirty = true;
    prepareForge(key);
    auto &kit = *g.world.stove;
    auto glow = kit.emission(2);
    check(g.paused && !g.world.burning && glow.x > 1 && !kit.state(3).liquid, "forge start");
    view("forge-start");
    key('2');
    key('4');
    check(kit.emission(2) == glow, "motion changed emission");
    view("forge-rack");
    key('4');
    key('2');
    key('3');
    key('2');
    key('P', 1200);
    check(kit.state(3).liquid > .2 && kit.state(3).liquid < .8 && kit.temperature(3) == 56, "melting");
    view("forge-melt");
    key('P');
    key('2');
    key('3');
    key('P', 18000);
    check(kit.state(3).liquid == 0 && kit.emission(2).x < glow.x, "refreeze");
    view("forge-cool");
    key('M');
    g.world = initial;
    g.world.stove.emplace(false, true);
    g.resetContacts();
    g.dirty = true;
    key('M');
    key('U');
    key('U');
    key('F', 7200);
    g.until = 0;
    view("range-hot");
    for (int i = 0; i < 7; ++i)
        key(VK_OEM_4);
    check(g.world.firePower(g.frame.air) < .6, "restricted inlet");
    view("range-low");
    key(VK_OEM_4);
    check(g.world.firePower(g.frame.air) == 0, "closed inlet");
    key('F');
    key('I'); // Compare against the original ideal-contact range.
    key('2', 600);
    check(g.world.stove->temperature(3) > 80, "retained plate heat");
    key('H');
    view("range-pan");
    key('H');
    key('I');
    for (int i = 0; i < 8; ++i)
        key(VK_OEM_6);
    for (int i = 0; i < 5; ++i)
        key('U');
    key('W');
    key('F', 7200);
    g.until = 0;
    check(g.world.stove->boilingRate() > 0, "water did not boil");
    view("range-boiling");
    key('F', 300);
    check(g.world.stove->boilingRate() > 0, "lost stored heat");
    key('H');
    view("range-mist");
    key('H');
    key('F', 10800);
    check(g.world.stove->water().kg == 0, "water did not evaporate");
    view("range-dry");
    key(VK_TAB);
    check(g.inspectingGlass && g.world.moisture.filmKg > 0, "cold pane did not collect water");
    view("range-glass");
    {
        auto before = g.world;
        auto &kit = g.world.vessels;
        key('2', 120);
        check(kit.missed.kg > 0 && kit.cups[1].kg > 0, "missed drip");
        key('4');
        key('R', 1800);
        check(kit.cups[0].kg > .58, "yard rain");
        view("range-rain");
        key('Y', 60);
        check(!kit.rainRate, "canopy interception");
        view("range-covered");
        key('1');
        key('Q');
        key('E');
        check(!kit.cups[1].kg && g.world.stove->water().kg > 0, "pour condensate");
        key('Q');
        key('E');
        check(g.world.stove->water().kg > .58, "pour rain");
        key('Y');
        key('R');
        key('T');
        key('5');
        for (int i=0; i<4; ++i)
            key(VK_OEM_6);
        key('Q', 360);
        check(kit.cups[0].kg > .5 && kit.dischargeRate > .08, "tap did not fill vessel");
        view("tank-open");
        double missed = kit.missed.kg;
        key('B', 120);
        check(kit.missed.kg > missed+.1, "board failed to intercept tap");
        view("tank-blocked");
        key('B');
        key('Q');
        key('D');
        check(kit.reservoir.kg > 3.7 && !kit.cups[0].kg, "tank refill");
        key('4', 4800);
        check(!kit.dischargeRate && kit.reservoir.kg > .61, "outlet cutoff");
        view("tank-low");
        key('T');
        g.world = before;
        g.dirty = true;
        g.until = 0;
    }
    key(VK_OEM_6);
    key(VK_OEM_6);
    check(g.world.windowSteps == 2 && g.world.shutter == 8, "sash moved firebox shutter");
    key('H');
    view("range-half");
    key('H');
    double priorVapour = g.world.moisture.vapourKg;
    key('O', 7200);
    check(g.world.moisture.vapourKg < priorVapour && !g.world.moisture.filmKg, "pane failed to clear");
    view("range-clear");
    key('M');
    g.world = initial;
    g.dirty = true;
    prepareCopper(key);
    const auto &trial = *g.world.stove;
    auto rate = [&] {
        return trial.plateReading(g.world.airState.room, g.world.boundary(), g.world.fixedCooling, 0).rate;
    };
    double bareRate = rate();
    view("area-open");
    auto now = g.world.airState.seconds;
    key('1');
    key('2');
    check(trial.temperature(1) < trial.temperature(3) && rate() > bareRate,
          "covered plate did not accelerate");
    view("area-covered");
    key(VK_TAB);
    check(g.world.fixedCooling && rate() < bareRate, "fixed cooling switch failed");
    view("area-fixed");
    key(VK_TAB);
    key('2');
    key('1');
    check(!g.world.fixedCooling && rate() == bareRate && g.world.airState.seconds == now,
          "paused stack changed");
    key('P');
    g.world = initial;
    g.dirty = true;
    g.resetContacts();
    g.update(renderer);
    view("hearth-start");
    key('1');
    auto bytes = g.profile.pending.placement, fixed = g.profile.pending.upload;
    key('2');
    check(g.profile.pending.placement == bytes + 16 && g.profile.pending.upload == fixed,
          "stone republished scenery");
    key('3');
    key('2');
    key('F', 1800);
    auto &stove = *g.world.stove;
    check(stove.temperature(3) > 12.1 && stove.temperature(2) > stove.temperature(3), "plate stayed cold");
    view("hearth-heat");
    key('2');
    key('3', 60);
    check(stove.temperature(3) > 12 &&
              stove.plateReading(g.world.airState.room, g.world.boundary(), false, 1).contactWatts == 0,
          "hot plate did not separate");
    view("hearth-rest");
    key('3');
    key('2', 60);
    check(stove.plateReading(g.world.airState.room, g.world.boundary(), false, 1).contactWatts > 0,
          "contact not restored");
    key('V', 1800);
    check(!g.world.burning && !g.world.fuelJ() && g.world.contact.exported > 0, "no post-fire heat");
    view("hearth-embers");
    key('U');
    key('F', 120);
    check(g.world.burning && g.world.fuelJ() < World::chargeJ, "refuel failed");
    view("hearth-relit");
    g.until = 0;
    key('M');
    g.world = initial;
    g.dirty = true;
    key('Q');
    key('3');
    view("bay-preview");
    bytes = g.profile.pending.placement;
    fixed = g.profile.pending.upload;
    key('E');
    check(g.profile.pending.placement == bytes + 16 && g.profile.pending.upload == fixed,
          "board republished scenery");
    check(g.world.workshop.slot(2) == 6 && g.frame.air.count == 1, "board not transferred");
    view("bay-open");
    key('3');
    key(VK_TAB);
    key(VK_TAB);
    key('E');
    check(g.world.workshop.slot(2) == 10, "return placement");
    key('3');
    key('E');
    check(!g.frame.air.count, "reseal failed");
    key('Q');
    key('W', 103);
    view("door");
    check(g.target() == door, "could not target door");
    key('E');
    key('W', 40);
    check(g.player.inDoorway(), "missed threshold");
    key('O');
    check(g.world.opened, "door closed on player");
    key('W', 34);
    check(g.player.inside(), "door blocked entry");
    key(VK_RIGHT, 118);
    view("inside");
    check(g.target() == door, "open doorway not selectable from inside");
    key('E');
    check(!g.world.opened, "inside close failed");
    view("closed");
    key(VK_LEFT, 118);
    key(VK_RIGHT, 17);
    key(VK_DOWN, 19);
    // Replay the closed-cabin report separately from the blocked-flue test.
    auto clean = g.world;
    auto fresh = g.breathing;
    key('U');
    key('U');
    key('N');
    key('R');
    key('F', 300);
    view("full-fire");
    for (int i = 0; i < 6900; ++i)
        g.tick();
    view("rainy-hearth");
    check(g.world.airState.room.smoke() == 0 && g.world.airState.exhausted > 0,
          "unexpected spillage with adequate draft");
    check(g.world.firePower() == 1 && g.breathing.shortage.strain == 0 && g.breathing.smoke.strain == 0,
          "clear intake and flue failed to sustain the calibrated hearth");
    key('P');
    double saved = g.world.airState.room.oxygen();
    key('V', 60);
    check(saved == g.world.airState.room.oxygen(), "oxygen changed while paused");
    key('P');
    key('O', 1500);
    view("fresh-air");
    check(g.world.firePower() == 1 && g.breathing.effort() == 0, "cross draft did not restore oxygen");
    g.world = clean;
    g.breathing = fresh;
    g.dirty = true;
    key('C');
    view("hearth");
    check(g.target() == hearth, "could not target hearth");
    key('E', 42);
    view("warm");
    for (int i = 0; i < 1458; ++i)
        g.tick();
    check(g.world.burning && g.world.airState.room.smoke() > 1, "blocked flue should accumulate smoke");
    view("smoky");
    double before = g.world.airState.room.smoke();
    key('P');
    key(VK_UP, 19);
    view("standing");
    double standing = g.world.transmission(g.player.eye);
    key('Z');
    check(g.world.transmission(g.player.eye) > standing, "crouch should improve visibility");
    view("crouch");
    key('Z');
    auto roomPlayer = g.player;
    auto roomState = g.world;
    auto roomBreath = g.breathing;
    key('P');
    for (int i = 0; i < 360; i++)
        g.tick();
    view("breathing");
    check(g.breathing.smoke.strain > .5 && g.breathing.pace() < 1, "breathing did not respond");
    auto smoky = g.world;
    key(VK_HOME);
    key('O');
    key('V');
    key('B');
    key('H');
    g.player.pitch = .20;
    for (int i = 0; i < 270; i++) {
        g.tick();
        if (i == 59)
            view("spill");
        if (i == 159)
            view("eave");
    }
    view("door-cloud");
    key('H');
    view("recovering");
    key('O');
    key('V', 840);
    check(g.breathing.smoke.strain == 0 && g.world.airState.plumes.clouds.empty(), "outdoor recovery failed");
    view("recovered");
    g.world = smoky;
    g.dirty = true;
    key('O');
    key('V');
    key('H');
    g.player = Walker{{5., 1.57, -.75}, -.55, .18};
    auto beforeCanopy = g.world;
    for (int i = 0; i < 255; ++i)
        g.tick();
    view("window-cloud");
    g.world = beforeCanopy;
    key('Y', 255);
    view("canopy");
    bool under = false;
    for (auto &p : g.world.airState.plumes.clouds)
        under |= p.underObstacle && p.centre.x > 3.55 && p.centre.x < 4.74;
    check(under, "no smoke below new canopy");
    key('Y', 65);
    view("uncovered");
    g.player = Walker{{5., 1.57, -4.1}, -.68, .13};
    view("inlet");
    key('B', 24);
    key('H');
    check(g.world.airState.returned > 0, "no tracer returned through window");
    view("reentry");
    key('H');
    key('X', 180);
    check(g.frame.air.count == 1 && g.world.draft(g.frame.air).gapFlow < 0, "missing board exhaust");
    view("gap");
    key('X');
    check(g.frame.air.count == 0, "failed to reseal wall");
    g.world = smoky;
    g.dirty = true;
    key('G');
    key('V');
    key('O', 230);
    view("both-outlets");
    key('H');
    g.world = roomState;
    g.breathing = roomBreath;
    g.player = roomPlayer;
    g.dirty = true;
    key('P');
    key(VK_DOWN, 19);
    key('O');
    auto inside = g.player;
    key(VK_HOME);
    key('S', 38);
    view("distant-smoke");
    key('P');
    g.player = inside;
    key('C');
    key('V', 1800);
    key('N');
    check(g.world.airState.room.smoke() < before && g.world.draft(g.frame.air).exchange > 3,
          "cross draft should reduce accumulated smoke");
    view("fire");
    key(VK_RIGHT, 46);
    key(VK_UP, 19);
    view("window");
    check(g.target() == window, "open window target missing");
    key(VK_OEM_4);
    key(VK_OEM_4);
    view("half");
    key('T');
    view("high");
    key('T');
    view("low");
    key(VK_OEM_4);
    key(VK_OEM_6);
    auto normal = g.world.draft(g.frame.air);
    key('B');
    auto reverse = g.world.draft(g.frame.air);
    check(normal.side < 0 && reverse.side > 0, "window flow did not reverse");
    view("reverse");
    key('B');
    key('E');
    check(g.target() == window, "closed window target missing");
    key('E');
    check(g.world.windowSteps == 4, "window failed to open");
    key('F');
    key('R', 2700);
    check(g.world.airState.room.smoke() < before * .15, "ventilation failed after extinguishing");
    key(VK_HOME);
    key('W', 65);
    view("lantern");
    key('L');
    view("dark");
    key('L');
    key('R');
    key('N');
    key('W', 20);
    key(VK_RIGHT, 37);
    key('W', 19);
    key(VK_DOWN, 43);
    view("bucket");
    check(g.target() == bucket, "collector target missing");
    key('R', 3300);
    check(g.world.water == World::capacity && g.world.spilled > 0, "collector did not overflow");
    key('R');
    view("full");
    key(VK_HOME);
    key('W', 65);
    key(VK_RIGHT, 58);
    view("stream");
    check(g.world.water > 0, "no rain captured");
    key(VK_HOME);
    key(VK_RIGHT, 40);
    key(VK_DOWN, 49);
    view("grass");
    key(VK_HOME);
    key('F', 400);
    key('H');
    view("clearing");
    key('H');
    auto beforeTrial = g.world.airState.seconds;
    key('K', 480);
    view("ridge-closed");
    check(g.ridge->uphill.airState.returned == 0, "sealed screen leaked");
    key('X', 360);
    view("ridge-gap");
    check(g.ridge->uphill.airState.returned > 0, "no smoke after removing boards");
    key('X');
    key('R', 480);
    view("ridge-bare");
    key('I');
    view("ridge-normal");
    check(g.ridge->firstArrival > 0, "missing open arrival");
    key('T', 600);
    key('B', 90);
    view("ridge-reverse");
    check(!g.ridge->porch.plumes.clouds.empty(), "no upper exhaust before move");
    auto flow = networkAirflow(g.ridge->regions(), g.ridge->links);
    check(flow.links[0] + flow.links[1] < 0, "wind reversal did not exhaust through window");
    key('I');
    key('P');
    view("ridge-before");
    auto held = g.ridge->frames;
    key('M');
    key('Y');
    view("ridge-moved");
    check(held->revision() + 2 == g.ridge->frames->revision() &&
              held->get(Ridge::upper).geometry == g.ridge->receiver.obstacles,
          "pose update rebuilt the terrace");
    key('P', 90);
    view("ridge-turned");
    key('I');
    key('X');
    key('T');
    key('T', 30);
    view("ridge-counterflow");
    flow = networkAirflow(g.ridge->regions(), g.ridge->links);
    check(flow.links[0] > 0 && flow.links[1] < 0 && g.ridge->screen.empty(), "no sealed counterflow");
    key('P');
    auto uploads = g.partUploads;
    key('Y');
    check(g.partUploads == uploads, "pose caused a board upload");
    auto original = g.ridge->frames;
    key('C');
    check(g.ridge->frames == original && g.partUploads == uploads + 1,
          "paint changed collision or missed upload");
    view("ridge-painted");
    key(VK_OEM_6);
    check(g.ridge->missing == 1 && g.partUploads == uploads + 2 && !g.ridge->screen.empty(),
          "board edit missed");
    view("ridge-board");
    std::cout << "ridge upload fixed " << g.fixedBytes << " bytes " << g.fixedMs << " ms, board part "
              << g.partBytes << " bytes " << g.partMs << " ms\n";
    // Same frozen pose, state and HUD, this time republishing every hierarchy.
    auto pixels = static_cast<unsigned char *>(display.data);
    std::vector<unsigned char> partial(pixels, pixels + width * height * 4);
    g.uploadTrial = true;
    display.draw(g, renderer);
    GdiFlush();
    check(std::equal(partial.begin(), partial.end(), pixels),
          "partial screen upload differed from complete upload");
    key(VK_OEM_4);
    check(g.ridge->screen.empty(), "board closure failed");
    key('X');
    key('P', 180);
    view("ridge-local");
    key('K');
    check(!g.ridge && g.world.airState.seconds == beforeTrial, "clearing changed during trial");
    key('J');
    view("heat-cold");
    for (int i = 0; i < 240; i++)
        g.tick();
    key('P');
    view("heat-hot");
    auto hot = g.lab->body();
    check(hot.budget().stored > 119999 && hot.field().regions.size() > 1, "no corner heating");
    key('V');
    key('M');
    key('Y');
    view("heat-detail");
    check(hot.field().regions.data() == g.lab->body().field().regions.data() &&
              g.lab->body().pose().origin.x == 3 && g.lab->turned,
          "thermal motion resampled field");
    key('V');
    view("heat-active");
    key('C');
    key('V');
    key('P', 660);
    view("heat-cool");
    check(g.lab->body().field().regions.size() == 1 && g.lab->body().budget().exported > 119990 &&
              std::abs(g.lab->body().budget().residual()) < 1e-5,
          "thermal recovery failed");
    key('R');
    key('F', 240);
    key('P');
    key('X');
    view("cut-hot");
    auto heldPiece = *g.lab->material.piece();
    check(heldPiece.inventory().energy > 50000 && g.lab->material.budget().supplied == 120000,
          "missing piece heat");
    key('M');
    key('Y');
    key('C');
    key('P', 210);
    key('P');
    view("cut-cooled");
    auto stored = g.lab->material.budget().stored;
    check(g.lab->material.piece()->inventory().energy < 4000 && stored > 20000, "independent bath failed");
    key('X');
    view("cut-returned");
    check(!g.lab->material.piece() && std::abs(stored - g.lab->body().budget().stored) < 1e-6,
          "lost heat on return");
    key('P', 30);
    key('P');
    key('X');
    key('D');
    key('D');
    key('D');
    check(g.lab->slots.size() == 4, "division failed");
    key(VK_TAB);
    key('Y');
    key('M');
    key('C');
    key('P', 96);
    key('P');
    view("fragment-cooling");
    std::cout << "fragment publication " << g.labBytes << " field " << g.fieldBytes << std::endl;
    key('X');
    key(VK_TAB);
    key('X');
    view("fragment-partial");
    key('X');
    key('X');
    check(g.lab->material.solid().fragments.size() == 1 && !g.lab->piece() &&
              g.lab->material.budget().balanced(),
          "recovery failed");
    view("fragment-recovered");
    key('J');
    view("return-clearing");
    check(!g.lab && g.world.airState.seconds == beforeTrial, "heat lab advanced clearing");
    key('J');
    auto heldLab = g.lab->saveState();
    key('A', 110);
    view("array-half");
    key('0', 2);
    key('U');
    display.draw(g, renderer);
    g.array->pulse(150, 152);
    key('V', 40);
    view("array-pulse");
    check(g.array->written > 0 && g.array->written <= 256 * 4 && g.array->last.evaluated == 8192,
          "pulse publication");
    key('V', 1);
    check(g.array->last.evaluated <= 256, "inactive plates advanced");
    key(VK_OEM_6, 1);
    key('4', 80);
    key('P');
    view("array-max");
    check(g.array->last.evaluated == 32768 && g.array->written == 131072, "array population");
    key('A');
    view("array-return");
    check(g.lab->saveState() == heldLab, "array advanced lab");
    key('J');

    // Compare incremental publication with rebuilding every page from the
    // same paused state. Bypass text and cursor overlays for pixel comparisons.
    g.village = Village(g.style, Village::playable, Village::Start::mixed, 1, true);
    g.player = Walker{{-5.8, 1.57, -6.6}, 1.04, .025};
    g.dirty = g.paused = true;
    g.show = g.building = g.tending = g.profile.active = false;
    auto prior = g.profile.pending.upload;
    view("village");
    auto full = g.profile.pending.upload - prior;
    auto comparePages = [&] {
        GdiFlush();
        std::vector<unsigned char> pixels(width * height * 4);
        std::memcpy(pixels.data(), display.data, pixels.size());
        auto unchanged = [&] {
            display.draw(g, renderer);
            GdiFlush();
            check(!std::memcmp(pixels.data(), display.data, pixels.size()), "village page pixels changed");
        };
        auto pages = g.villageView.pages(g.village, g.frame);
        check(renderer.uploadPages(pages) == 0, "unchanged village republished");
        // Stage a replacement, then fail a later slot. The old pixels and
        // directory must both survive. No re-upload between rejection and draw.
        auto broken = pages;
        broken[0].scene = std::make_shared<Scene>(Scene{{{scenery, Box{{-100,-1,-100},{100,1,100}}, 1}}, {}});
        broken.back().capacity = 1;
        bool rejected = false;
        try {
            renderer.uploadPages(broken);
        } catch (const std::length_error &) {
            rejected = true;
        }
        check(rejected, "oversized village page accepted");
        unchanged();
        check(renderer.uploadPages(pages) == 0, "rejected publication changed page identities");
        renderer.upload(*pages.front().scene); // discard the incremental cache
        auto fresh = VillageView{}.pages(g.village, g.frame);
        check(renderer.uploadPages(fresh) > full / 2, "expected complete village publication");
        unchanged();
    };
    prior = g.profile.pending.upload;
    key('V');
    view("village-window");
    auto edit = g.profile.pending.upload - prior;
    check(edit && edit < full / 10, "window republished unrelated houses");
    comparePages();
    prior = g.profile.pending.upload;
    g.player = Walker{{6.98, 1.57, -6}, 1.57, 0};
    key('W', 2);
    check(g.village.focus == 3, "village crossing");
    g.player.yaw = -1.1;
    view("village-crossing");
    auto crossing = g.profile.pending.upload - prior;
    check(crossing && crossing < full / 3, "crossing republished village");
    comparePages();
    std::cout << "Village bytes full " << full << " window " << edit << " crossing " << crossing << '\n';
}
#include "application.inl"

int runView(Application &app,Style style,int argc,char **argv) {
        bool scripted = argc == 3 && std::string(argv[1]) == "--tour";
        bool opticalStudy=argc==4 && std::string_view(argv[1])=="--survey-optics";
        bool rayStudy=argc==4 && std::string_view(argv[1])=="--survey-light";
        auto dir = std::filesystem::absolute(argv[0]).parent_path();
        bool assetCheck = argc == 2 && std::string_view(argv[1])=="--asset-check";
        bool compare = argc==2 && std::string_view(argv[1])=="--surface-check";
        bool yardCheck=argc==2 && std::string_view(argv[1])=="--yard-check";
        bool referenceTree=argc==2 && std::string_view(argv[1])=="--sculpt-tree-g2";
        bool paceOak=argc==2 && std::string_view(argv[1])=="--oak-pacing-study";
        bool strataControl=argc==2 && std::string_view(argv[1])=="--strata-control";
        bool strataPace=strataControl || (argc==2 && std::string_view(argv[1])=="--strata-study");
        bool basinControl=argc==2 && std::string_view(argv[1])=="--basin-control";
        bool basinPace=basinControl || (argc==2 && std::string_view(argv[1])=="--basin-study");
        bool paceTerrain=basinPace || strataPace || (argc==2 && std::string_view(argv[1])=="--pacing-study");
        bool trunk=referenceTree || paceOak || (argc==2 && std::string_view(argv[1])=="--sculpt-tree");
        bool sculpt=trunk || (argc==2 && std::string_view(argv[1])=="--sculpt");
        bool yard=yardCheck || sculpt || (argc==2 && std::string_view(argv[1])=="--yard");
        bool surfaces = yard || compare || (argc==2 && std::string_view(argv[1])=="--assets");
        bool inspect = assetCheck || surfaces;
        bool moduleCheck=argc==2 && std::string_view(argv[1])=="--module-check";
        bool lightCheck=argc==2 && std::string_view(argv[1])=="--light-check";
        bool settlement=argc==4 && std::string_view(argv[1])=="--survey-settlement";
        bool wallCheck=argc==2 && std::string_view(argv[1])=="--wall-check";
        bool walls=wallCheck || (argc==2 && std::string_view(argv[1])=="--wall-trial");
        bool night=settlement || walls || lightCheck || (argc==2 && std::string_view(argv[1])=="--night-village");
        bool town=night || (argc==2 && std::string_view(argv[1])=="--modular-village");
        bool modular=moduleCheck || town || (argc==2 && std::string_view(argv[1])=="--modular-cabin");
        bool route=argc==2 && std::string_view(argv[1])=="--riverlands-study";
        bool survey=argc==2 && std::string_view(argv[1])=="--terrain-study";
        bool twinTour=argc==2 && std::string_view(argv[1])=="--twin-pools-study";
        bool reachTour=argc==2 && std::string_view(argv[1])=="--reach-study";
        bool fallsTour=argc==2 && std::string_view(argv[1])=="--falls-study";
        bool waterTour=fallsTour || reachTour || twinTour || (argc==2 && std::string_view(argv[1])=="--terrain-water-study");
        bool control=strataControl || (argc==2 && std::string_view(argv[1])=="--terrain-geo1");
        bool browser=argc==2 && std::string_view(argv[1])=="--laboratory";
        bool resumeWorld=argc==2 && std::string_view(argv[1])=="--resume";
        bool studio=argc==2 && std::string_view(argv[1])=="--studio";
        bool embedded=studio || browser || resumeWorld || (argc==2 && std::string_view(argv[1])=="--embedded");
        bool online=(argc==2 || argc==3) && std::string_view(argv[1])=="--connect";
        bool listen=(argc==2 || argc==3) && std::string_view(argv[1])=="--host";
        bool session=embedded || online || listen;
        bool terrain=route || session || rayStudy || paceTerrain || survey || waterTour || control || (argc==2 && std::string_view(argv[1])=="--terrain");
        bool geoStudy=argc==2 && std::string_view(argv[1])=="--geography-study";
        bool geography=geoStudy || (argc==2 && std::string_view(argv[1])=="--geography");
        auto shader = (dir / (session?"shared.spv":geography?"geography.spv":terrain ? "terrain.spv" : modular ? "modules.comp.spv" : yard ? "yard.comp.spv" : surfaces ? "surface.comp.spv" : inspect ? "inspection.spv" : "woodland.spv")).string();
        if(rayStudy)shader=(dir/"survey-rays.spv").string();
        preview::ScreenPass bins;
        bool canopyBins=false;
        auto binShader=(dir/"grove_bins.spv").string();
        if(session || route || (argc==2 && std::string_view(argv[1])=="--terrain")) {
            if(auto b=std::getenv("SPATIAL_SCREEN");b && std::string_view(b)!="0") {
                std::string_view size=b;
                if(size=="canopy") {
                    shader=(dir/(session?"shared-canopy.spv":"terrain-canopy.spv")).string();
                    canopyBins=true;
                } else if(size=="8" || size=="16" || size=="32") {
                    shader=(dir/(session?"shared-bins.spv":"terrain-bins.spv")).string();
                    bins={binShader.c_str(),size=="8"?8u:size=="16"?16u:32u,64,75*75};
                } else
                    throw std::invalid_argument("SPATIAL_SCREEN expects 0, 8, 16, 32 or canopy");
            }
        }
        if(route && std::getenv("SPATIAL_ROUTE_COUNTS")) {
            if(!std::getenv("SPATIAL_ROUTE_VERIFY") || !(canopyBins || bins.shader))
                throw std::invalid_argument("Counting requires SPATIAL_ROUTE_VERIFY and a screen or canopy experiment");
            shader=(dir/(canopyBins?"count-canopy.spv":"count-screen.spv")).string();
        }
        auto prefix=(dir/(modular?"modules":yard?"yard":"surface")).string();
        if (argc == 2 && std::string(argv[1]) == "--array-bench") {
            Vulkan renderer(shader.c_str());
            benchmarkArray(renderer);
            return 0;
        }
        app.progress(online?"Preparing the Riverlands connection":session?
            app.privateWorld?"Returning to Riverlands":resumeWorld?"Loading the saved world":"Starting the local server":
            "Preparing the local comparison");
        TerrainStartup startup(terrain || geography);
        Game g{style};
        const auto predict=std::getenv("SPATIAL_STREAM");
        const auto sunlight=std::getenv("SPATIAL_SUN");
        g.retainSun=sunlight && std::string_view(sunlight)=="1";
        g.canopyBins=canopyBins;
        g.predictTerrain=(session || route || (argc==2 && std::string_view(argv[1])=="--terrain")) &&
                         (!predict || std::string_view(predict)!="0");
        inspection::Assets assets;
        startup.game=startup.mark();
        if(geography) {
            g.geography=std::make_unique<Geography>();
            g.geography->visit(g.player,0);
            assets.words={1};
            startup.terrain=startup.atlas=startup.mark();
        } else if(terrain) {
            if(session) {
                shared::Options config;
                config.file=g.terrainDir()/(style==Style::grid?"shared-grid.srv":"shared-mesh.srv");
                config.studio=studio;
                if(studio)config.file=g.terrainDir().parent_path()/"Studio"/"test.srv";
                config.resume=resumeWorld;
                auto port=(online || listen)?(argc==3?shared::parsePort(argv[2]):shared::defaultPort):0;
                g.terrain=std::make_unique<Terrain>();
                if(embedded && app.privateWorld) {
                    g.session=std::move(app.privateWorld);
                    g.session->forgetView();
                } else if(!online)
                    g.session=std::make_unique<shared::SharedPlay>(port,listen,config,*g.terrain);
                app.progress("Preparing initial terrain");
                shared::populate(*g.terrain,config.seed);
                if(online)g.session=std::make_unique<shared::SharedPlay>(port,listen,config,*g.terrain);
                g.terrain->visit(g.player,7);
                app.progress(online?"Connecting to the local server":"Receiving the first world update");
                app.waitForWorld(g,resumeWorld);
                if(studio)g.session->key(g,VK_RETURN);
                if(browser)g.menuRequest=Game::MenuRequest::laboratory;
            } else {
                using Recipe=formations::BasinSite::Recipe;
                auto v2=std::getenv("SPATIAL_BASIN_V2");
                auto v3=std::getenv("SPATIAL_BASIN_V3");
                auto v4=std::getenv("SPATIAL_BASIN_V4");
                auto v5=std::getenv("SPATIAL_BASIN_V5");
                auto v6=std::getenv("SPATIAL_BASIN_V6");
                g.terrain=std::make_unique<Terrain>(!control,!basinControl && !strataPace,
                    v2 && std::string_view(v2)=="1"?Recipe::vault:
                    (v3 && std::string_view(v3)=="1") || std::getenv("SPATIAL_FIT_STUDY")?Recipe::fitted:
                    (v4 && std::string_view(v4)=="1") || std::getenv("SPATIAL_TOWER_STUDY")?Recipe::joined:
                    v5 && std::string_view(v5)=="1"?Recipe::outcrop:
                    v6 && std::string_view(v6)=="1"?Recipe::overlapping:Recipe::wedge);
                bool east=(!paceTerrain || std::getenv("SPATIAL_RANGE_STUDY")) && !control && !basinControl &&
                          !v2 && !v3 && !v4 && !v5 && !v6 && !std::getenv("SPATIAL_PRIOR_TERRAIN");
                if(east) {
                    auto begin=Profiler::Clock::now();
                    bool regional=!std::getenv("SPATIAL_WQ2_TERRAIN");
                    bool connected=regional && !std::getenv("SPATIAL_WQ3_TERRAIN");
                    unsigned seed=Geology::defaultSeed;
                    if(auto env=std::getenv("SPATIAL_REGION_SEED");connected && env) {
                        auto end=env+std::strlen(env);
                        auto [p,ec]=std::from_chars(env,end,seed);
                        if(p!=end || ec!=std::errc() || !seed)
                            throw std::invalid_argument("SPATIAL_REGION_SEED must be a positive 32-bit unsigned integer");
                    }
                    bool organic=connected && !std::getenv("SPATIAL_WQ4_TERRAIN");
                    auto recipe=Uplands::Recipe::authored;
                    auto layout=Geology::Layout::classic;
                    if(organic && !std::getenv("SPATIAL_WQ5_TERRAIN")) {
                        recipe=Uplands::Recipe::wild;
                        layout=Geology::Layout::riverlands;
                        if(auto preset=std::getenv("SPATIAL_RELIEF")) {
                            std::string_view p=preset;
                            if(p!="riverlands")layout=Geology::Layout::classic;
                            if(p=="uplift")recipe=Uplands::Recipe::uplift;
                            else if(p=="rugged")recipe=Uplands::Recipe::rugged;
                            else if(p=="incised")recipe=Uplands::Recipe::incised;
                            else if(p!="wild" && p!="riverlands")throw std::invalid_argument("SPATIAL_RELIEF accepts riverlands, uplift, incised, rugged or wild");
                        }
                    }
                    g.terrain->populate(regional,connected,seed,organic,recipe,layout);
                    if(g.terrain->world().riverlands()) {
                        g.mapLayer=7;
                        g.riverTour('L');
                    } else if(recipe==Uplands::Recipe::wild)g.terrain->visitScenic(g.player,g.terrain->uplands->land().landmark(0));
                    else g.terrain->visitEast(g.player,0);
                    std::cout<<"Eastern ranges prepare_ms "<<Profiler::elapsed(begin)<<std::endl;
                } else g.terrain->visit(g.player,1);
            }
            auto start=Profiler::Clock::now();
            startup.terrain=start;
            assets.words=Display::horizon(g.terrain->world());
            g.atlasSeed=g.terrain->world().regionSeed();
            g.atlasLayout=g.terrain->world().layout();
            g.atlasOrganic=g.terrain->world().organic();
            startup.atlas=startup.mark();
            std::cout<<"Relief "<<assets.words.size()*4<<" bytes, "<<Profiler::elapsed(start)<<" ms"<<std::endl;
        }
        if (inspect) {
            // Release bundles ship the two authored sources under the
            // executable directory. Development builds can use the checkout.
            auto root=dir;
            for(int i=0;i<2 && !std::filesystem::exists(root/"examples/Cast_iron_stove.mvx");++i)
                root=root.parent_path();
            auto start=Profiler::Clock::now();
            assets=referenceTree ? woodcraft::stump() : trunk ? woodcraft::oldOak() :
                   sculpt ? masonry::arch() : yard ? inspection::stove(root) : inspection::load(root);
            auto &a=g.inspection.emplace();
            a.root=root;
            if(yard) {
                auto overrideDir=_wgetenv(L"SPATIAL_SAVE_DIR"), local=_wgetenv(L"LOCALAPPDATA");
                if(!local && !overrideDir && !yardCheck) throw std::runtime_error("Missing yard save path");
                auto save=yardCheck ? dir/("yard-test-"+std::to_string(Profiler::Clock::now().time_since_epoch().count())) :
                        overrideDir ? std::filesystem::path(overrideDir) : std::filesystem::path(local)/"SpatialEngine"/"Saves";
                a.source=std::move(assets);
                if(sculpt) {
                    save/=referenceTree?"SculptTree2":trunk?"SculptTree3":"Sculpt";
                    a.requested=trunk?inspection::Path::skip:inspection::Path::greedy;
                }
                auto subject=trunk ? Yard::Subject::trunk : sculpt ? Yard::Subject::arch : Yard::Subject::yard;
                a.yard=std::make_unique<Yard>(a.source,save/(style==Style::grid?"GridYard":"MeshYard"),subject);
                assets.words=std::move(a.yard->lib.packed);
                a.yard->visit(g.player);
            }
            a.loadMs=Profiler::elapsed(start);
            a.bytes=assets.words.size()*4;
            if(!yard) a.focus(g.player,1);
            std::cout<<"Inspection "<<a.bytes<<" bytes, prepare "<<Profiler::elapsed(start)<<" ms"<<std::endl;
        }
        bool benchmark = argc == 2 && std::string(argv[1]) == "--grid-bench";
        bool renderBench = argc == 2 && std::string(argv[1]) == "--renderer-bench";
        bool trainMode=argc==2 && std::string_view(argv[1])=="--train-lab";
        size_t capacity=trainMode?49152:32768;
        app.progress("Preparing presentation");
        Display display(g);
        auto requested = std::getenv("SPATIAL_PRESENT");
        auto policy=preview::presentation(requested?requested:"");
        bool offscreen=policy==preview::Presentation::offscreen;
        if(offscreen && !(route || paceTerrain || paceOak))
            throw std::invalid_argument("Offscreen rendering is only available during a pacing study");
        FramePacer limiter;
        g.profile.requested=policy;
        g.profile.cap=limiter.label();
        g.profile.right=terrain || geography;
        bool baseline = rayStudy || scripted || opticalStudy || benchmark || policy==preview::Presentation::cpu;
        std::unique_ptr<Vulkan> backend;
        std::span<const uint32_t> fixed=assets.words;
        if(terrain)fixed={}; // F9 can switch the survey's seed and recipe.
        size_t pages=geography?1:terrain?Terrain::mapWords+Terrain::tailWords+forest::maxWords+(g.retainSun?SunBounds::count:0)+
                            (g.canopyBins?forest::Canopy::words:0):yard?g.inspection->yard->initialWords():0;
        auto objectStart=unsigned(pages);
        std::vector<uint32_t> objects;
        if(session) {
            objects=g.session->objects(objectStart);
            pages+=objects.size();
        }
        startup.window=startup.mark();
        if (!baseline) {
            try {
                // Keep legacy benchmark controls fully shaded on every draw.
                auto option=std::getenv("SPATIAL_RETAIN");
                bool retain=(session || route || (argc==2 && std::string_view(argv[1])=="--terrain")) &&
                            (!option || std::string_view(option)!="0");
                backend = std::make_unique<Vulkan>(shader.c_str(),display.win,fixed,(modular||surfaces)?prefix.c_str():nullptr,pages,modular,capacity,policy,
                                                   retain?preview::Retention::terrain:preview::Retention::none,bins);
            } catch (const std::exception &e) {
                if (route || paceTerrain || paceOak || wallCheck || lightCheck || moduleCheck || renderBench || assetCheck || compare || yardCheck || (requested && std::string_view(requested)=="gpu"))
                    throw;
                std::cerr << "Vulkan presentation unavailable: " << e.what() << ". Using DIB." << std::endl;
            }
        }
        if (!backend)
            backend = std::make_unique<Vulkan>(shader.c_str(),nullptr,fixed,(modular||surfaces)?prefix.c_str():nullptr,pages,modular,capacity,preview::Presentation::fifo,preview::Retention::none,bins);
        if(terrain)Display::publishAtlas(g,*backend,assets.words);
        if(!objects.empty()) {
            auto cut=g.session->fieldStart()-objectStart;
            auto resume=cut+unsigned(std::tuple_size_v<appearance::Fields>);
            Vulkan::Write sections[]={{objectStart,std::span(objects).first(cut)},
                                      {objectStart+resume,std::span(objects).subspan(resume)}};
            backend->uploadWords(sections);
            auto start=Profiler::Clock::now();
            const auto &field=appearance::fields();
            auto prep=Profiler::elapsed(start);
            Vulkan::Write tile{g.session->fieldStart(),field};
            start=Profiler::Clock::now();backend->uploadWords({&tile,1});
            std::cout<<"Field bytes "<<sizeof(field)<<" prepare ms "<<prep<<" mapped write ms "<<Profiler::elapsed(start)<<std::endl;
            std::cout<<"Authored scene "<<objects.size()*4<<" GPU bytes"<<std::endl;
            std::vector<uint32_t>().swap(objects);
        }
        startup.backend=startup.mark();
        if(yard) {
            auto &lib=g.inspection->yard->lib;
            lib.packed.assign(assets.words.begin(),assets.words.begin()+lib.directory+lib.slots);
        }
        else if(surfaces) g.inspection->source=std::move(assets);
        assets={};
        auto &renderer = *backend;
        g.direct = renderer.direct();
        if(modular) {
            auto start=Profiler::Clock::now();
            g.kit=std::make_unique<Carpentry>();
            renderer.uploadMesh(g.kit->surfaces);
            g.indirect=renderer.indirect();
            if(g.indirect) g.visibility=preview::Visibility::detail;
            std::cout<<"Modules "<<g.kit->library.size()<<" types, "<<g.kit->plan.size()<<" pieces, "
                     <<g.kit->occupied<<" occupied, "<<g.kit->surfaces.bytes()<<" bytes, build and upload "
                     <<Profiler::elapsed(start)<<" ms, indirect "<<g.indirect<<std::endl;
        }
        if(rayStudy) {
            surveyLight(g,display,renderer,argv[2],argv[3]);
            return 0;
        }
        if(opticalStudy) {
            surveyOptics(g,display,renderer,argv[2],argv[3]);
            return 0;
        }
        if (!scripted && !benchmark && !offscreen && !app.interactive)
            ShowWindow(display.win, SW_SHOW);
        if(route) {
            riverlandsStudy(g,display,renderer,dir,startup);
            return 0;
        }
        if(geoStudy) {
            geographyStudy(g,display,renderer,dir,startup);
            return 0;
        }
        if(paceTerrain || paceOak) {
            pacingStudy(g,display,renderer,dir,limiter,strataPace,basinPace,startup);
            return 0;
        }
        if(waterTour) {
            if(fallsTour)fallsStudy(g,display,renderer,dir);
            else waterStudy(g,display,renderer,dir,twinTour,reachTour);
            return 0;
        }
        if(survey) {
            terrainStudy(g,display,renderer,dir);
            return 0;
        }
        if(yardCheck) {
            benchmarkYard(g,display,renderer,dir);
            return 0;
        }
        if (compare) {
            benchmarkSurfaces(g,display,renderer,dir);
            return 0;
        }
        if (assetCheck) {
            benchmarkAssets(g,display,renderer,dir);
            return 0;
        }
        if (town || moduleCheck || renderBench || (argc == 2 && std::string(argv[1]) == "--village")) {
            g.village = Village(style, Village::playable, Village::Start::mixed, 1, true,walls);
            g.player = Walker{{-5.8, 1.57, -6.6}, 1.04, .025};
        }
        if(modular) g.player=Walker{{4.77,1.57,-7.33},-.51,.084};
        if(night) {
            g.visibility=preview::Visibility::region8;
            if(!walls) g.weather(Action::daylight);
            g.player={{-5.5,1.57,-6.2},.91,.058};
        }
        if(settlement) {
            surveySettlement(g,display,renderer,limiter,argv[2],argv[3]);
            return 0;
        }
        if(walls) {
            g.player=Game::wallView();
            g.village.prepareWallTrial();
            g.paused=true;
        }
        bool woodFire=argc==2 && std::string_view(argv[1])=="--wood-fire";
        bool crossed=argc==2 && std::string_view(argv[1])=="--cross-lab";
        bool windDriven=argc==2 && std::string_view(argv[1])=="--sail-lab";
        if(argc==2 && std::string_view(argv[1])=="--pipe-lab") {
            g.pipeLab.emplace();
            g.machineKey(VK_HOME);
        }
        if(argc==2 && std::string_view(argv[1])=="--lever-lab") {
            g.lever.emplace();
            g.machineKey(VK_HOME);
        }
        if(argc==2 && std::string_view(argv[1])=="--sluice-lab") {
            g.sluice.emplace();
            g.machineKey(VK_HOME);
        }
        if(argc==2 && (std::string_view(argv[1])=="--waterwheel-lab" ||
                      std::string_view(argv[1])=="--governor-lab")) {
            g.wheel.emplace(std::string_view(argv[1])=="--governor-lab"?10:2,Race{180});
            g.machineKey(VK_HOME);
        }
        if(argc==2 && std::string_view(argv[1])=="--spill-lab") {
            g.spill.emplace();
            g.machineKey(VK_HOME);
        }
        if(argc==2 && std::string_view(argv[1])=="--natural-water-lab") {
            g.valley.emplace();
            g.viewPair();
        }
        if(argc==2 && std::string_view(argv[1])=="--traction-lab") {
            g.traction.emplace();
            g.machineKey(VK_HOME);
        }
        if(argc==2 && std::string_view(argv[1])=="--impact-lab") {
            g.impact.emplace();
            g.machineKey(VK_HOME);
        }
        if(argc==2 && std::string_view(argv[1])=="--block-lab") {
            g.blocks.emplace();
            g.machineKey(VK_HOME);
        }
        if(argc==2 && std::string_view(argv[1])=="--mill-lab") {
            g.mill.emplace();
            g.machineKey(VK_HOME);
        }
        if(argc==2 && std::string_view(argv[1])=="--yaw-lab") {
            g.yawLab.emplace();
            g.machineKey(VK_HOME);
        }
        if(windDriven || crossed || (argc==2 && std::string_view(argv[1])=="--peg-lab")) {
            g.peg.emplace(2,crossed,windDriven);
            g.machineKey(VK_HOME);
        }
        if(trainMode) {
            g.train.emplace();
            g.machineKey(VK_HOME);
        }
        if(argc==2 && (std::string_view(argv[1])=="--gear-lab" || std::string_view(argv[1])=="--contact-lab")) {
            g.gearLab.emplace(1,std::string_view(argv[1])=="--contact-lab");
            g.machineKey(VK_HOME);
        }
        if(argc==2 && std::string_view(argv[1])=="--mechanical-lab") g.machineKey(VK_HOME);
        bool airLab=argc==2 && std::string_view(argv[1])=="--air-lab";
        if(airLab || woodFire || (argc==2 && std::string_view(argv[1])=="--draft")) {
            g.site=airLab?std::make_unique<DraftSite>(true,g.style,LabModels::all):std::make_unique<DraftSite>(woodFire);
            g.siteKey(VK_HOME);
        }
        if(wallCheck) {
            checkWall(g,display,renderer);
            return 0;
        }
        if(lightCheck) {
            benchmarkLights(g,display,renderer,dir);
            return 0;
        }
        if(moduleCheck) {
            benchmarkModules(g,display,renderer,dir);
            return 0;
        }
        if (argc >= 2 && std::string(argv[argc - 1]) == "--legacy-oxygen") {
            g.world.legacyOxygen = true;
            --argc;
        }
        g.copperTrial = argc == 2 && std::string(argv[1]) == "--copper";
        g.afterheatTrial = argc == 2 && std::string(argv[1]) == "--afterheat";
        bool forge = argc == 2 && std::string(argv[1]) == "--forge";
        if (argc == 2 && std::string(argv[1]) == "--range") {
            g.world.stove.emplace(false, true);
            g.resetContacts();
            g.key('M');
            g.key('U');
            g.key('U');
            g.key('F');
            g.until = 0;
        }
        if (forge) {
            g.world.stove.emplace(true);
            g.resetContacts();
        }
        if (g.copperTrial || g.afterheatTrial || forge) {
            auto key = [&](int k, int steps = 0) {
                g.key(k);
                g.update(renderer);
                for (int i = 0; i < steps; i++)
                    g.tick();
            };
            if (forge)
                prepareForge(key);
            else if (g.copperTrial)
                prepareCopper(key);
            else
                prepareAfterheat(key);
            g.until = 0;
        }
        if(argc==2 && std::string_view(argv[1])=="--ridge")g.key('K');
        if(argc==2 && (std::string_view(argv[1])=="--thermal-lab" || std::string_view(argv[1])=="--heat-array")) {
            g.key('J');
            if(std::string_view(argv[1])=="--heat-array")g.key('A');
        }
        if (renderBench) {
            benchmarkRenderer(g,display,renderer,dir);
            return 0;
        }
        if (benchmark) {
            benchmarkGrid(g, display, renderer);
            return 0;
        }
        if (scripted) {
            tour(g, display, renderer, argv[2]);
            return 0;
        }
        if(app.interactive) {
            app.progress(session?"Entering Riverlands":"Entering the comparison");
            auto configured=limiter.budget;
            app.apply(g,limiter);
            if(studio)g.show=true;
            if(std::getenv("SPATIAL_FPS")) {
                limiter.budget=configured;
                g.profile.cap=limiter.label();
            }
            app.front.hide();
            ShowWindow(display.win,SW_SHOW);
            SetForegroundWindow(display.win);
        }
        std::cout<<"Application cap "<<limiter.label()<<", presentation "<<preview::name(renderer.policy())<<std::endl;
        bool trace=std::getenv("ASLW_UI_TRACE")!=nullptr;
        bool firstFrame=true;
        shared::Id receipt{},generation{};
        int previousStation=-1;
        bool settledLog=false;
        double pacingMs=0;
        using Clock = std::chrono::steady_clock;
        auto last = Clock::now();
        auto presented = last;
        double credit = 0;
        while (true) {
            auto frameStart=Clock::now();
            auto timing = renderer.retire();
            if(g.geography && timing.computeMs>=0.)
                g.geography->gpuMs=timing.computeMs;
            // Interactive retirement also includes any intervening frame cap.
            if(startup.active && startup.drawn!=Clock::time_point{})startup.finish(timing);
            g.lastDraw=timing;
            if (g.profile.active && g.profile.total)
                g.profile.history[(g.profile.total-1)%Profiler::capacity].render = timing;
            MSG msg;
            while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT)
                    return 0;
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
            app.checkSession(g);
            if(g.menuRequest!=Game::MenuRequest::closed) {
                if(!app.panel(g,display,limiter,embedded))return 0;
                last=presented=Clock::now();
                pacingMs=0;
                continue;
            }
            if (IsIconic(display.win)) {
                if(g.session) {
                    g.session->tick(g);
                    MsgWaitForMultipleObjects(0,nullptr,FALSE,50,QS_ALLINPUT);
                } else WaitMessage();
                last = Clock::now();
                presented = last;
                pacingMs=0;
                continue;
            }
            auto &profile = g.profile;
            auto &sample = profile.pending;
            sample.pacingMs=pacingMs;
            sample.effective=renderer.policy();
            auto updateStart = Clock::now();
            g.update(renderer);
            sample.publish = Profiler::elapsed(updateStart);
            auto now = Clock::now();
            double elapsed=std::chrono::duration<double>(now-last).count();
            if(g.session && g.session->room.active)g.session->room.garden.travel(g.keys,elapsed);
            credit+=elapsed;
            last = now;
            sample.mode = g.session ? (online?"remote":listen?"host":"embedded") : g.terrain ? "terrain" : g.valley ? "valley" : g.impact ? "impact" : g.wheel ? "waterwheel" : g.pipeLab ? "pipe" : g.lever ? "lever" : g.sluice ? "sluice" : g.spill ? "spill" : g.traction ? "traction"
                          : g.blocks ? "blocks" : g.mill ? "mill" : g.yawLab ? "yaw" : g.peg ? (g.peg->field()?"sails":g.peg->perpendicular()?"cross":"pegs") : g.train ? "train" : g.gearLab ? (g.gearLab->solver()?"contact":"gears") : g.machine ? "mechanical" : g.site ? (g.site->trial?(g.site->experimental()?"air-experimental":g.site->adaptive()?"air-series":"air-control"):g.site->wood?"wood-fire":"draft") : g.inspection && g.inspection->yard ? "yard" : g.inspection ? "inspection"
                          : g.array     ? "array"
                          : g.lab     ? "lab"
                          : g.ridge   ? "ridge"
                          : g.village ? "village"
                          : g.tending ? (g.world.range() ? "range" : g.world.stove->forge() ? "forge" : "hearth")
                                      : "clearing";
            sample.targetHz = g.site ? (g.keys[VK_SHIFT]?320:20) : g.lab && !g.array ? 20 : 60;
            while (credit >= World::step) {
                ++sample.steps;
                if (g.session || g.geography ? false : g.terrain ? (g.rockView?!g.terrain->limestonePaused:(g.terrain->liquid() || g.terrain->flood() || g.terrain->uplands || g.terrain->windField()) && !g.terrain->paused) : g.site ? false : g.array   ? !g.array->paused
                    : g.lab   ? (!g.lab->paused && (g.lab->ticks + 1) % 3 == 0)
                    : g.ridge ? !g.ridgePaused
                              : !g.paused)
                    ++sample.advances;
                g.tick();
                if (g.tending && !g.paused && !g.lab && !g.ridge && (g.world.stove->forge() || g.world.range()) && g.keys['X']) {
                    for (int i = 1; i < 10; ++i)
                        g.tick();
                    sample.advances += 9;
                    sample.targetHz = 600;
                } else if (g.world.panel && !g.tending && !g.paused && g.keys[VK_SHIFT]) {
                    for(int i=1;i<4;++i) g.tick(true);
                    sample.advances+=3;
                    sample.targetHz=240;
                }
                credit -= World::step;
            }
            sample.remainder = credit * 1000;
            g.renderFraction=credit/World::step;
            sample.backlog = sample.steps > 1 ? (sample.steps - 1) * World::step * 1000 : 0;
            sample.simulation = Profiler::elapsed(now);
            auto drawing = Clock::now();
            display.draw(g, renderer);
            if(trace) {
                if(firstFrame) {
                    ui::trace(argc>1?argv[1]:"--clearing");
                    firstFrame=false;
                }
                if(g.session) {
                    auto &client=g.session->client;
                    auto &f=*client.frame;
                    if(f.stamp.generation!=generation) {
                        generation=f.stamp.generation;
                        std::cout<<"UI Generation "<<generation<<std::endl;
                    }
                    if(f.station!=previousStation) {
                        previousStation=f.station;
                        std::cout<<"UI Station "<<(f.station>=0?shared::stations.at(f.station).title:"Riverlands")<<std::endl;
                    }
                    if(client.result && client.result->sequence!=receipt) {
                        auto &r=*client.result;
                        receipt=r.sequence;
                        std::cout<<"UI Result "<<shared::name(r.action)<<" "<<shared::name(r.result)<<std::endl;
                    }
                    if(f.station<0) {
                        auto &logs=g.terrain->timber.logs();
                        bool settled=std::ranges::any_of(logs,[](auto &entry){return entry.second.settled;});
                        if(settled && !settledLog)ui::trace("Settled log");
                        settledLog=settled;
                        if(g.capture) {
                            // Read only the frame used for this screenshot. The
                            // desktop check has no server or save-file access.
                            auto &v=f.workshop;
                            auto &r=v.hearth;
                            auto &m=f.mill;
                            if(f.objects) {
                                auto &v=*f.objects;
                                auto hit=shared::MaterialScene::target(v,f.self.pose);
                                std::cout<<"UI Objects rev="<<v.revision<<" count="<<v.items.size()
                                    <<" hit="<<(hit?hit->id:0)<<" held="<<v.carrying<<" waiting="<<v.waiting
                                    <<" source="<<v.source<<" parcelMg="<<std::llround(v.parcelKg*1.e6)
                                    <<" rackMg="<<std::llround(v.storedKg*1.e6);
                                for(auto &p:v.items)std::cout<<" id"<<p.pose.id<<"="<<std::llround(p.kg*1.e6)
                                    <<" cuts"<<p.pose.id<<"="<<p.cuts.size()<<" ticks"<<p.pose.id<<"="<<p.ticks;
                                std::cout<<std::endl;
                            }
                            std::cout<<"UI Mill id="<<m.definition.id<<" revision="<<f.millRevision
                                <<" visible="<<f.millVisible<<" index="<<f.millIndex<<" count="<<f.millCount
                                <<" editing="<<g.session->editing()<<" studio="<<f.authoring<<" paused="<<g.terrain->paused
                                <<" gate="<<m.gate<<" brake="<<m.brake<<" load="<<m.load<<" clutch="<<m.clutch
                                <<" ticks="<<m.ticks<<" radius="<<std::llround(1000*m.definition.radius)
                                <<" yaw="<<std::llround(180*m.definition.yaw/std::numbers::pi)
                                <<" x="<<std::llround(m.definition.origin.x)<<" z="<<std::llround(m.definition.origin.z)
                                <<" sourceG="<<std::llround(1000*m.upstreamKg)<<" raceG="<<std::llround(1000*m.transitKg)
                                <<" basinG="<<std::llround(1000*m.downstreamKg)<<" exportG="<<std::llround(1000*m.exportKg)
                                <<" angle="<<std::llround(1000*m.angle)<<" speed="<<std::llround(1000*m.speed)
                                <<" work="<<std::llround(1000*m.loadJ)<<" carrying="<<f.carryingWater
                                <<" waiting="<<f.waterWaiting<<" tankG="<<std::llround(1000*r.reservoirKg)
                                <<" queued="<<v.queued<<" spent="<<v.spentBeams<<std::endl;
                            std::cout<<"UI Workshop revision="<<v.revision<<" visible="<<v.visible
                                <<" rock="<<v.carryingRock<<" wood="<<v.carryingWood<<" parcels="<<v.usedParcels
                                <<" timberL="<<std::llround(1000*v.usedTimber)
                                <<" west="<<unsigned(v.blocks[0])<<" east="<<unsigned(v.blocks[1])
                                <<" bridge="<<v.bridge<<" deposit="<<r.received<<" split="<<r.made
                                <<" bench="<<r.benchMask<<" hand="<<r.handMask<<" fire="<<r.fireMask
                                <<" door="<<r.door<<" flue="<<r.flue<<" sash="<<r.window
                                <<" burning="<<r.burning<<" ticks="<<r.ticks<<" watts="<<std::llround(r.watts)
                                <<" fuelJ="<<std::llround(r.fuelJ)<<" plateMilliC="<<std::llround(1000*r.plateC)
                                <<" outMl="<<std::llround(-1e6*r.shaftFlow)<<" valve="<<r.valve<<" tap="<<r.cup
                                <<" tankG="<<std::llround(1000*r.reservoirKg)<<" cupG="<<std::llround(1000*r.cupKg)
                                <<" panG="<<std::llround(1000*r.panKg)<<" transferG="<<std::llround(1000*r.transferKg)
                                <<std::endl;
                        }
                    }
                }
            }
            auto done = Clock::now();
            if(startup.active) {
                startup.drawing=drawing;
                startup.drawn=done;
            }
            if (profile.active) {
                sample.draw = Profiler::elapsed(drawing);
                sample.interval = std::chrono::duration<double, std::milli>(done - presented).count();
                sample.gpu = renderer.allocatedBytes();
                if(g.geography) {
                    sample.mode="geography";
                    sample.tracked+=g.geography->bytes();
                    sample.geometry=(g.geography->frame.words.size()-Geography::Frame::header)/9;
                } else if(g.terrain) {
                    sample.tracked+=g.terrain->storageBytes();
                    if(g.rockView) {
                        sample.mode="rock";
                        sample.geometry=g.terrain->limestone->surface().size();

                    }
                } else if (!g.pairedLab() && !g.machine && !g.site && !g.lab && !g.ridge && !g.inspection) {
                    sample.links = g.world.contact.links;
                    if(g.world.panel) {
                        sample.panelLot=(g.overview ? g.selectedLot : g.village.focus)+1;
                        auto &house=g.village.house(sample.panelLot-1);
                        auto heat=house.panelReading();
                        sample.panelInner=heat.degrees[0];
                        sample.panelOuter=heat.degrees[1];
                        sample.panelRoomW=0.-heat.low-heat.high;
                        sample.panelOutsideW=0.-heat.outside;
                        sample.panelRoomJ=-house.panelToRoom;
                        sample.panelOutsideJ=-house.panelToOutside;
                        sample.panelEnergy=house.panel->solid().inventory().energy;
                    }
                    sample.fuel = g.world.fuelJ();
                    auto &w = g.world;
                    auto flow = w.draft(g.frame.air);
                    double power = flow.fire.intensity;
                    sample.oxygen = w.airState.room.low.oxygenFraction;
                    sample.oxygenUse = flow.fire.oxygenRate;
                    sample.flue = -flow.shaft;
                    sample.inlet = g.frame.air.fireboxArea;
                    sample.intensity = power;
                    auto q = w.stove->plateReading(w.airState.room, w.boundary(), w.fixedCooling, power);
                    sample.fixedCooling = w.fixedCooling;
                    sample.exposure = q.fraction;
                    sample.plateToAir = q.airWatts;
                    sample.plateFromStone = q.contactWatts;
                    sample.plateRate = q.rate;
                    sample.direct = w.stove->radiant;
                    sample.secondary = w.stove->secondary;
                    sample.secondaryWatts = q.secondaryWatts;
                    for (int i = 0; i < 4; ++i)
                        sample.absorbed[i] = w.stove->radiantWatts(i) * power;
                    if (w.range()) {
                        sample.ironC = w.stove->temperature(1);
                        sample.panC = w.stove->temperature(3);
                        sample.wallWatts = w.stove->wallWatts(w.airState.room.wall);
                        sample.panContact = q.contactWatts;
                        sample.liquidKg = w.stove->water().kg;
                        sample.waterC = w.stove->water().degrees();
                        sample.vapourKg = w.stove->water().exportedKg;
                        sample.vapourJ = w.stove->water().exportedJ;
                        sample.boilRate = w.stove->boilingRate();
                        sample.vapourRate = w.stove->vapourRate();
                        sample.resistance = w.stove->resistance();
                        sample.roomVapour = w.moisture.vapourKg;
                        sample.relativeHumidity = w.humidity();
                        sample.glassC = w.glassC();
                        sample.filmKg = w.moisture.filmKg;
                        auto &kit = w.vessels;
                        sample.cupA = kit.cups[0].kg;
                        sample.cupB = kit.cups[1].kg;
                        sample.running = kit.travelling.kg;
                        sample.missed = kit.missed.kg;
                        sample.overflow = kit.overflow.kg;
                        sample.rainIn = kit.rainIn.kg;
                        sample.poured = w.stove->fromVessels().kg;
                        sample.tank = kit.reservoir.kg;
                        sample.tapRate = kit.dischargeRate;
                        sample.tapArea = g.frame.air.tap.area;
                        sample.moistureOut = w.moisture.netOutKg;
                        sample.moistureOutJ = w.moisture.netOutJ;
                        std::fill_n(sample.absorbed, 4, 0.);
                        sample.exposure = sample.plateToAir = sample.plateFromStone = sample.plateRate =
                            sample.secondaryWatts = 0;
                    }
                    if (w.stove->forge()) {
                        sample.ironC = w.stove->temperature(2);
                        sample.waxC = w.stove->temperature(3);
                        sample.liquid = w.stove->state(3).liquid;
                        sample.waxContact = q.contactWatts;
                        sample.waxAir = q.airWatts;
                        sample.waxSecondary = q.secondaryWatts;
                        sample.ironFire = sample.absorbed[2];
                        sample.waxFire = sample.absorbed[3];
                        sample.absorbed[2] = sample.absorbed[3] = 0;
                        sample.exposure = sample.plateToAir = sample.plateFromStone = sample.plateRate =
                            sample.secondaryWatts = 0;
                        sample.waxNet = q.radiantWatts + q.secondaryWatts + q.contactWatts - q.airWatts +
                                        (w.stove->receiver() == 3 ? Hearth::power * power : 0.);
                    }
                }
                if(g.kit) {
                    sample.surfacePath=preview::modes[unsigned(g.visibility)];
                    sample.meshBytes=g.kit->surfaces.bytes();
                }
                if(g.site) {
                    auto &a=g.site->air;
                    auto &f=g.site->fire();
                    auto probe=g.site->at(f.position);
                    sample.tracked=a.bytes();
                    sample.geometry=g.frame.geometry.items.size();
                    sample.links=a.links.size();
                    sample.flowCells=a.cells.size();
                    sample.tracers=a.smoke.size();
                    sample.probeC=probe.degrees;
                    sample.probeSmoke=probe.smoke;
                    sample.upward=g.site->lift();
                    sample.heatError=a.residual().joules;
                    sample.prepared=a.work.prepared;
                    sample.sleeping=a.work.sleeping;
                    sample.skippedFaces=a.work.skippedFaces;
                    sample.idleSheets=a.work.idleSheets;
                    sample.fieldMerges=a.merges;
                    sample.oxygen=probe.oxygen;
                    if(auto &pair=g.site->trial) {
                        auto stats=pair->field.stats();
                        sample.tracked+=pair->solids.bytes()+stats.air.bytes+stats.smoke.bytes+stats.mapBytes-stats.sharedBytes+
                                        (pair->flow.mass.capacity()+pair->flow.flux.capacity())*sizeof(double);
                        if(auto &extra=g.site->extra) {
                            sample.threeModels=true;
                            auto census=extra->gas.census(LabAir::bounds);
                            sample.tracked+=extra->solids.bytes()+census.recordBytes;
                            if(g.site->experimental()) {
                                sample.links=extra->links;
                                sample.flowCells=extra->gas.air().records();
                                sample.tracers=census.soot;
                                sample.heatError=extra->residual().joules;
                                sample.prepared=extra->prepared;
                                sample.sleeping=sample.skippedFaces=sample.idleSheets=sample.fieldMerges=0;
                            }
                        }
                        if(g.site->adaptive()) {
                            sample.links=stats.air.faces;
                            sample.flowCells=stats.air.cells;
                            sample.tracers=stats.smoke.cells;
                            sample.heatError=pair->field.residual().joules;
                            sample.prepared=sample.flowCells;
                            sample.sleeping=sample.skippedFaces=sample.idleSheets=sample.fieldMerges=0;
                        }
                    }
                    sample.fuel=g.site->wood?g.site->rack().remaining(f,g.site->rack().selected).releasedJ:f.fuel;
                    sample.intensity=planBurn(f.model,probe.oxygen,f.on,f.fuel,a.dt).rate.intensity;
                } else if (g.inspection) {
                    sample.tracked=g.inspection->poses.capacity()*sizeof(float)+g.inspection->source.words.capacity()*4;
                    if(auto &yard=g.inspection->yard) {
                        sample.tracked+=yard->lib.packed.size()*4;
                        sample.pageBytes=yard->privateBytes;
                    }
                    sample.geometry=g.inspection->poses.size()/4;
                    sample.surfacePath=inspection::names[int(g.inspection->path)];
                    sample.meshBytes=g.inspection->meshBytes;
                    for(auto range:g.inspection->draws) sample.triangles+=range.count/3;
                } else if (g.array) {
                    sample.tracked = g.array->samples.capacity() * sizeof(float);
                } else if (g.lab) {
                    auto count = [&](const SolidPart &part) {
                        sample.tracked +=
                            part.body.storageBytes() + part.scene.items.capacity() * sizeof(Item);
                        sample.geometry += part.scene.items.size();
                    };
                    count(g.lab->material.solid());
                    for (auto &[id, piece] : g.lab->material.pieces())
                        count(piece);
                } else {
                    auto &f = g.ridge ? g.ridge->view : g.frame;
                    auto scene = [&](const Scene &s) {
                        sample.geometry += s.items.size();
                        sample.tracked += s.items.capacity() * sizeof(Item);
                    };
                    scene(f.geometry);
                    if (g.village)
                        sample.geometry += g.distantItems;
                    if (g.ridge) {
                        scene(g.ridge->terrace);
                        scene(g.ridge->boards);
                    }
                    if (f.air.obstacles)
                        sample.tracked += f.air.obstacles->storageBytes();
                }
                sample.copyMs = display.copyMs;
                sample.paintMs = display.paintMs;
                if (profile.request)
                    sample.render = renderer.retire();
                profile.record();
                if (profile.request) {
                    auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
                    profile.exportCsv(dir / ((style == Style::grid ? "profile-grid-" : "profile-mesh-") +
                                             std::to_string(stamp) + ".csv"));
                }
            } else
                sample = {};
            presented = done;
            if (g.capture) {
                auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
                auto path=dir;
                if(auto folder=_wgetenv(L"ASLW_CAPTURE_DIR"))path=folder;
                display.save(path / ("capture-" + std::to_string(stamp) + ".ppm"));
                ui::trace("Captured");
                if (g.direct)
                    std::memset(display.data,0,width*height*4);
                g.capture = false;
            }
            pacingMs=limiter.wait(frameStart,now);
        }
}
} // namespace

int play(Style style,int argc,char **argv) {
    try {
        if(argc>1 && std::string_view(argv[1])=="--traditional") {
            style=Style::mesh;
            for(int i=1;i<argc;++i)argv[i]=argv[i+1];
            --argc;
        }
        if(argc>1 && std::string_view(argv[1])=="--server")return shared::runServer(argc-1,argv+1);
        SetProcessDPIAware();
        if(auto dir=_wgetenv(L"ASLW_SAVE_DIR");dir && *dir)
            if(_wputenv_s(L"SPATIAL_SAVE_DIR",dir))throw std::runtime_error("Invalid ASLW_SAVE_DIR");
        Application app;
        using enum ui::Event;
        app.front.prefs.read();
        std::string error,mode,address;
        bool direct=argc>1;
        if(direct) {
            std::string_view arg=argv[1];
            app.interactive=arg=="--embedded" || arg=="--host" || arg=="--connect" || arg=="--studio" ||
                            arg=="--laboratory" || arg=="--resume";
        } else app.next.event=menu;
        for(;;) {
            if(!direct) {
                if(app.next.event==menu) {
                    app.privateWorld.reset();
                    app.interactive=true;
                    app.next=app.front.main(std::move(error));
                    error.clear();
                }
                address.clear();
                switch(app.next.event) {
                case menu:continue;
                case start:case returnToWorld:mode="--embedded";break;
                case host:mode="--host";address=app.front.portText;break;
                case connect:mode="--connect";address=app.front.addressText+":"+app.front.portText;break;
                case compare:mode=ui::comparisons[app.next.id].argument;break;
                default:return 0;
                }
            }
            app.next={};
            char *args[]={argv[0],mode.data(),address.data(),nullptr};
            try {
                int status=direct?runView(app,style,argc,argv):runView(app,style,address.empty()?2:3,args);
                if(status || app.next.event==none || app.next.event==quit)return status;
            } catch(const ui::Cancel &cancel) {
                if(cancel.quit)return 0;
                app.next.event=app.privateWorld?returnToWorld:menu;
            } catch(const std::exception &e) {
                if(!app.interactive)throw;
                error=e.what();
                std::cerr<<error<<std::endl;
                app.next.event=menu;
            }
            direct=false;
        }
    } catch (const std::exception &e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }
}
} // namespace clearing
