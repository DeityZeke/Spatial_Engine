// Internal Windows host utilities. Physics never reads the limiter.
struct FramePacer {
    FrameBudget budget;
    HANDLE timer{};
    FramePacer() {
        auto value=std::getenv("SPATIAL_FPS");
        budget=FrameBudget::parse(value?value:"");
        if(budget.fps) {
            // CREATE_WAITABLE_TIMER_HIGH_RESOLUTION. Fall back on older systems.
            timer=CreateWaitableTimerExW(nullptr,nullptr,0x00000002,TIMER_MODIFY_STATE|SYNCHRONIZE);
        }
    }
    FramePacer(const FramePacer &)=delete;
    ~FramePacer() {if(timer)CloseHandle(timer);}
    std::string label() const {
        return budget.legacy?"legacy":budget.fps?std::to_string(budget.fps):"off";
    }
    double wait(FrameBudget::Time frame, FrameBudget::Time sim) const {
        if(!budget.fps && !budget.legacy)return 0;
        auto until=budget.deadline(frame,sim);
        auto start=Profiler::Clock::now();
        if(start>=until)return 0;
        LARGE_INTEGER due{};
        using Quantum=std::chrono::duration<long long,std::ratio<1,10000000>>;
        due.QuadPart=-std::chrono::ceil<Quantum>(until-start).count();
        if(!timer || !SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE) ||
           WaitForSingleObject(timer,INFINITE)!=WAIT_OBJECT_0)
            std::this_thread::sleep_until(until);
        return Profiler::elapsed(start);
    }
};

// Observe existing startup work and the first submitted frame. No
// extra draw, queue wait or cache reset. Vulkan phases nest in backend.
struct TerrainStartup {
    using Clock=Profiler::Clock;
    using Stamp=Clock::time_point;
    bool active{};
    Stamp start{},game{},terrain{},atlas{},window{},backend{},drawing{},drawn{};
    explicit TerrainStartup(bool survey) {
        auto enabled=std::getenv("SPATIAL_STARTUP");
        active=survey && enabled && std::string_view(enabled)=="1";
        start=mark();
    }
    Stamp mark() const {return active?Clock::now():Stamp{};}
    void finish(const preview::FrameStats &frame) {
        auto end=Clock::now();
        auto ms=[](Stamp a,Stamp b){return std::chrono::duration<double,std::milli>(b-a).count();};
        std::cout<<"Startup Terrain game_ms="<<ms(start,game)<<" terrain_ms="<<ms(game,terrain)
                 <<" atlas_ms="<<ms(terrain,atlas)<<" window_ms="<<ms(atlas,window)
                 <<" backend_ms="<<ms(window,backend)<<" before_draw_ms="<<ms(backend,drawing)
                 <<" draw_ms="<<ms(drawing,drawn)<<" until_retire_ms="<<ms(drawn,end)
                 <<" total_ms="<<ms(start,end)<<" gpu_ms="<<frame.computeMs
                 <<" fence_ms="<<frame.waitMs<<std::endl;
        active=false;
    }
};

// Warm up upload and shader work separately. Every run spans the same
// 75 ticks, irrespective of the number of submitted views. Time from
// launch of one loop to the next after pacing and the single fence.
void pacingStudy(Game &g,Display &display,Vulkan &renderer,const std::filesystem::path &dir,
                 const FramePacer &limiter,bool strata,bool basin,TerrainStartup &startup) {
    using Clock=Profiler::Clock;
    auto requested=preview::name(g.profile.requested);
    auto file=std::string(basin?(g.terrain->basin()?"basin":"unextended"):strata?(g.terrain->formation()?"strata":"geo1"):g.terrain?"terrain":"oak")+"-pace-"+(g.style==Style::grid?"grid-":"mesh-")+
              requested+"-"+limiter.label()+".csv";
    bool fitStudy=basin && g.terrain->basin() && std::getenv("SPATIAL_FIT_STUDY");
    if(fitStudy)file=std::string(g.terrain->basin()->fitted()?"fit-":"original-")+file;
    bool towerStudy=basin && g.terrain->basin() && std::getenv("SPATIAL_TOWER_STUDY");
    if(towerStudy)file=std::string(g.terrain->basin()->joined()?"joined-":"prior-")+file;
    bool chiselStudy=basin && g.terrain->basin() && g.terrain->basin()->outcrop() && std::getenv("SPATIAL_CHISEL_STUDY");
    if(chiselStudy)file="chisel-"+file;
    bool unionStudy=basin && g.terrain->basin() && g.terrain->basin()->overlapping() && std::getenv("SPATIAL_UNION_STUDY");
    if(unionStudy)file="union-"+file;
    bool wedgeStudy=basin && g.terrain->basin() && g.terrain->basin()->wedges() && std::getenv("SPATIAL_WEDGE_STUDY");
    if(wedgeStudy)file="wedge-"+file;
    bool chamberStudy=basin && g.terrain->basin() && g.terrain->basin()->wedges() && std::getenv("SPATIAL_WET_STUDY");
    if(chamberStudy)file="wet-"+file;
    bool rangeStudy=basin && g.terrain->uplands && std::getenv("SPATIAL_RANGE_STUDY");
    if(rangeStudy)file="east-"+file;
    auto caveStudy=basin?std::getenv("SPATIAL_CAVE_STUDY"):nullptr;
    unsigned caveFrames=caveStudy && std::string_view(caveStudy)=="long"?120:10;
    if(caveStudy)file=(caveFrames==10?"cave-":"cave-long-")+file;
    bool forkStudy=rangeStudy && g.terrain->uplands->fork() && std::getenv("SPATIAL_FORK_STUDY");
    if(forkStudy)file="fork-"+file;
    bool worldStudy=rangeStudy && g.terrain->uplands->connected() && std::getenv("SPATIAL_WORLD_STUDY");
    if(worldStudy)file="world-"+file;
    std::ofstream out(dir/file);
    // Buffer one entire pass. Do not interleave file writes with measured frames.
    struct Interval {
        double total,update,simulation,draw,pace,retire;
        preview::FrameStats gpu;
        size_t bytes;
    };
    std::ofstream trace;
    if(caveStudy && std::getenv("SPATIAL_FRAME_TRACE")) {
        trace.exceptions(std::ios::failbit|std::ios::badbit);
        trace.open(dir/("frames-"+file));
        trace<<"scene,pass,frame,ms,update,simulation,draw,pace,retire,fence,acquire,submit,present,gpu,tail,overlay,bytes\n";
    }
    out.exceptions(std::ios::failbit|std::ios::badbit);
    out<<"scene,pass,cap,requested,effective,frames,wall_ms,loop_fps,p50_ms,p95_ms,p99_ms,max_ms,"
         "sleep_ms,update_ms,simulation_ms,draw_ms,wait_ms,acquire_ms,submit_ms,present_ms,"
         "gpu_pipeline_ms,gpu_raster_ms,gpu_tail_ms,overlay_ms,dib_copy_ms,frames_with_wsi,"
         "ticks,max_ticks,advance_s,water_check,allocated_B\n";
    auto messages=[&] {
        MSG msg;
        while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) {
            if(msg.message==WM_QUIT)throw std::runtime_error("Pacing study interrupted");
            if(msg.message==WM_PAINT || msg.message==WM_SIZE) DispatchMessage(&msg);
        }
        if(IsIconic(display.win))throw std::runtime_error("Pacing study minimized");
    };
    g.show=false;
    auto run=[&](const char *scene) {
        for(int i=0;i<(caveStudy?3:12);++i) {
            messages();
            if(startup.active)startup.drawing=Clock::now();
            display.draw(g,renderer);
            if(startup.active)startup.drawn=Clock::now();
            auto first=renderer.retire();
            if(startup.active)startup.finish(first);
        }
        bool water=!caveStudy && g.terrain && (g.terrain->liquid() || g.terrain->flood() || g.terrain->uplands);
        auto wet=water?g.terrain->checkpoint(g.player):save::Bytes{};
        unsigned torch=water?g.terrain->torch:0;
        save::Bytes reference;
        for(int pass=1;pass<=2;++pass) {
            if(water)*g.terrain=Terrain::restore(wet,g.player);
            if(worldStudy)g.terrain->torch=torch;
            // Prime after restart too, so admission does not affect a single run.
            display.draw(g,renderer);
            renderer.retire();
            std::vector<double> intervals;
            intervals.reserve(8192);
            std::vector<Interval> samples;
            if(trace.is_open())samples.reserve(caveFrames);
            double sleep=0,update=0,simulation=0,draw=0,wait=0,acquire=0,submit=0,present=0;
            double pipeline=0,raster=0,tail=0,hud=0,copy=0;
            unsigned ticks=0,peak=0,wsi=0;
            auto first=Clock::now(),frame=first;
            constexpr unsigned target=75;
            do {
                messages();
                g.profile.pending={};
                auto start=Clock::now();
                g.update(renderer);
                auto sim=Clock::now();
                double cpu=std::chrono::duration<double,std::milli>(sim-start).count();
                update+=cpu;
                auto due=std::min(target,unsigned(std::chrono::duration<double>(sim-first).count()/World::step));
                peak=std::max(peak,due-ticks);
                while(ticks<due) {g.tick();++ticks;}
                double physics=Profiler::elapsed(sim);
                simulation+=physics;
                start=Clock::now();
                display.draw(g,renderer);
                double render=Profiler::elapsed(start);
                draw+=render;
                double pace=limiter.wait(frame,sim);
                sleep+=pace;
                auto retire=Clock::now();
                auto s=renderer.retire();
                wait+=s.waitMs;
                acquire+=s.acquireMs;
                submit+=s.submitMs;
                present+=s.presentMs;
                pipeline+=s.computeMs;
                raster+=s.rasterMs;
                tail+=s.transferMs;
                hud+=s.overlayMs;
                copy+=display.copyMs;
                wsi+=s.images!=0;
                auto end=Clock::now();
                intervals.push_back(std::chrono::duration<double,std::milli>(end-frame).count());
                if(trace.is_open())samples.push_back({intervals.back(),cpu,physics,render,pace,
                    std::chrono::duration<double,std::milli>(end-retire).count(),s,renderer.allocatedBytes()});
                frame=end;
            } while(caveStudy?intervals.size()<caveFrames:ticks<target);
            auto wall=std::chrono::duration<double,std::milli>(frame-first).count();
            unsigned index=0;
            for(auto &t:samples) {
                auto &s=t.gpu;
                trace<<scene<<','<<pass<<','<<++index<<','<<t.total<<','<<t.update<<','<<t.simulation
                     <<','<<t.draw<<','<<t.pace<<','<<t.retire<<','<<s.waitMs<<','<<s.acquireMs<<','
                     <<s.submitMs<<','<<s.presentMs<<','<<s.computeMs<<','<<s.transferMs<<','
                     <<s.overlayMs<<','<<t.bytes<<'\n';
            }
            auto state=!water?save::Bytes{}:g.terrain->uplands?g.terrain->uplands->checkpoint():
                       g.terrain->flood()?g.terrain->flood()->checkpoint():
                       g.terrain->liquid()->checkpoint(g.terrain->world());
            if(pass==1)reference=state;
            else records::valid(reference==state);
            if(g.inspection && g.inspection->path!=g.inspection->requested)
                throw std::runtime_error("Requested oak presentation path unavailable");
            std::sort(intervals.begin(),intervals.end());
            auto n=intervals.size();
            auto p=[&](unsigned rank){return intervals[(rank*n-1)/100];};
            out<<scene<<','<<pass<<','<<limiter.label()<<','<<requested<<','<<preview::name(renderer.policy())
               <<','<<n<<','<<wall<<','<<1000.*n/wall<<','<<p(50)<<','<<p(95)<<','<<p(99)<<','<<intervals.back()
               <<','<<sleep/n<<','<<update/n<<','<<simulation/n<<','<<draw/n<<','<<wait/n<<','<<acquire/n
               <<','<<submit/n<<','<<present/n<<','<<pipeline/n<<','<<raster/n<<','<<tail/n<<','<<hud/n
               <<','<<copy/n<<','<<wsi<<','<<ticks<<','<<peak<<','<<ticks*World::step
               <<','<<(water?records::checksum(state):0)<<','<<renderer.allocatedBytes()<<std::endl;
        }
    };
    if(caveStudy) {
        for(unsigned i=0;i<8;++i) {
            caveView(*g.terrain,g.player,i);
            std::cout<<"Cave "<<i<<" material "<<int(g.terrain->materialAt(g.player.eye))<<std::endl;
            run(((i<4?"underground_":"entrance_")+std::to_string(i%4)).c_str());
        }
    } else if(worldStudy) {
        auto &s=*g.terrain;
        s.visitWest(g.player,0);run("ice_gate");
        s.visitWest(g.player,2);run("bend");
        s.visitWest(g.player,5);run("karst");
        s.visitWest(g.player,6);run("north");
        s.visitWest(g.player,7);run("skylight");
        s.visitWest(g.player,8);run("south");
        s.visitFork(g.player,5);
        s.uplands->fork()->toggleBranch();
        s.uplands->fork()->toggleGate();
        records::valid(s.uplands->fork()->release());
        for(int i=0;i<7200;++i)s.advance();
        run("bowl");
        s.visitFork(g.player,6);
        s.uplands->deltaKey('B',g.player.eye,s.lantern);
        records::valid(s.uplands->fork()->delta()->cut());
        for(int i=0;i<2400;++i)s.advance();
        g.show=true;
        run("spill");
    } else if(forkStudy) {
        auto &s=*g.terrain;
        s.visitEast(g.player,0);run("overview");
        s.visitEast(g.player,12);run("kettle");
        s.visitEast(g.player,13);run("hollow");
        s.visitEast(g.player,14);run("sands");
        s.visitFork(g.player,0);run("dry_fork");
        records::valid(s.uplands->fork()->release());
        for(int i=0;i<1800;++i)s.advance();
        run("pulse");
        s.visitFork(g.player,2);
        s.uplands->fork()->toggleGate();
        s.uplands->fork()->toggleBranch();
        g.show=true;
        run("divert");
        s.toggleSection(g.player);run("section");
    } else if(rangeStudy) {
        auto &s=*g.terrain;
        s.visitEast(g.player,0);run("eastern_overview");
        s.visitEast(g.player,6);run("crown");
        s.visitEast(g.player,9);run("bluffs");
        s.visitEast(g.player,1);run("tarns");
        for(int i=0;i<4;++i)s.excavate(g.player);
        records::valid(s.uplands->water().state().cuts==4);
        run("lowered");
        s.visitEast(g.player,2);
        g.show=true;
        run("divide_hud");
        s.toggleSection(g.player);
        run("section");
    } else if(chamberStudy) {
        auto &s=*g.terrain;
        s.visitChamber(g.player);
        records::valid(s.chamberView(g.player.eye));
        s.excavate(g.player);
        run("dry_section");
        s.toggleSection(g.player);
        g.player.eye.y=-7.84;g.player.pitch=-.24;
        run("dry_room");
        s.charge(5000);
        records::valid(s.flood()!=nullptr);
        run("wet_room");
        s.toggleSection(g.player);
        run("wet_section");
        g.show=true;
        run("wet_hud");
    } else if(wedgeStudy) {
        auto &s=*g.terrain;
        auto cut=[&](bool wedge,const char *tag) {
            s.chiselLevel=wedge?0:1;
            s.wedgeChisel=wedge;
            auto n=s.basin()->scars().size();
            s.excavate(g.player);
            records::valid(s.basin()->scars().size()==n+1);
            run(tag);
        };
        auto reset=[&] {
            while(!s.basin()->scars().empty()) {
                auto n=s.basin()->scars().size();
                s.replace(g.player);
                records::valid(s.basin()->scars().size()+1==n);
            }
        };
        s.visit(g.player,49);run("intact");
        cut(false,"box");
        cut(true,"box_wedge");
        auto pair=s.basin()->scars();
        reset();
        cut(true,"wedge");
        cut(false,"wedge_box");
        records::valid(pair[0]==s.basin()->scars()[1] && pair[1]==s.basin()->scars()[0]);
        reset();
        s.visit(g.player,51);run("wide");
        // Find the same 512 sites for the fine wedge and cube controls.
        // Both tools must be able to recover material in the unedited chart.
        s.chiselLevel=6;
        std::vector<Box> sites;
        for(unsigned i=0;i<1024 && sites.size()<512;++i) {
            unsigned cell=(i*353)%1024;
            Walker down{{-109.875+.25*(cell%32),3,628.125+.25*(cell/32)},0,-std::atan2(1.,0.)};
            auto b=s.aimedCell(down,s.target(down));
            if(b && s.basin()->preview(*b,true))sites.push_back(*b);
        }
        records::valid(sites.size()==512);
        for(unsigned pattern=0;pattern<3;++pattern) {
            for(size_t i=0;i<sites.size();++i)
                records::valid(s.carve(sites[i],pattern==2 || (pattern==1 && (i&1))));
            records::valid(s.basin()->supportCount()==512);
            run(pattern==0?"box_512":pattern==1?"mixed_512":"wedge_512");
            reset();
        }
    } else if(unionStudy) {
        auto &s=*g.terrain;
        auto carve=[&](const Walker &w) {
            auto n=s.basin()->scars().size();
            s.excavate(w);
            records::valid(s.basin()->scars().size()==n+1);
        };
        auto reset=[&] {
            while(!s.basin()->scars().empty()) {
                auto n=s.basin()->scars().size();
                s.replace(g.player);
                records::valid(s.basin()->scars().size()==n-1);
            }
        };
        s.visit(g.player,49);run("intact");
        s.chiselLevel=1;carve(g.player);run("small");
        s.chiselLevel=0;carve(g.player);run("enlarged");
        s.centeredChisel=true;carve(g.player);run("cross");
        s.replace(g.player);run("undo");
        reset();
        s.centeredChisel=false;carve(g.player);run("direct");
        reset();
        s.visit(g.player,52);s.chiselLevel=6;run("close");
        for(unsigned i=0;i<32;++i)carve(g.player);
        run("fine_32");
        reset();
        s.visit(g.player,51);run("wide");
        for(unsigned i=0;i<1024 && s.basin()->scars().size()<512;++i) {
            unsigned cell=(i*353)%1024;
            Walker down{{-109.875+.25*(cell%32),3,628.125+.25*(cell/32)},0,-std::atan2(1.,0.)};
            if(!s.aimedCell(down,s.target(down)))continue;
            carve(down);
            auto n=s.basin()->scars().size();
            if(n==32 || n==33 || n==128 || n==512) {
                records::valid(s.basin()->supportCount()==n);
                run(("scattered_"+std::to_string(n)).c_str());
            }
        }
        records::valid(s.basin()->supportCount()==512);
    } else if(basin) {
        auto &s=*g.terrain;
        s.visit(g.player,30);run("approach");
        s.visit(g.player,31);run("mesa");
        if(towerStudy) {
            s.visit(g.player,45);run("wall_foot");
            s.visit(g.player,46);run("east_corner");
            s.visit(g.player,47);run("saddle");
            s.visit(g.player,48);run("overlook");
        }
        if(fitStudy) {
            s.visit(g.player,41);run("up_fracture");
            s.visit(g.player,42);run("down_fracture");
            s.visit(g.player,43);run("west_lip");
            s.visit(g.player,44);run("plateau");
        }
        s.visit(g.player,35);run("blocked");
        if(s.basin() && std::getenv("SPATIAL_BASIN_LIGHTS")) {
            s.lightingStudy=1;run("primary");
            s.lightingStudy=2;run("sun");
            s.lightingStudy=4;run("full_chart");
            s.lightingStudy=0;s.lantern=g.player.eye;run("placed");
            s.lantern.reset();
        }
        if(s.basin())s.excavate(g.player);
        run("breach");
        s.visit(g.player,36);run("seam");
        s.visit(g.player,39);run("far");
        s.visit(g.player,20);run("gates");
        if(chiselStudy) {
            s.visit(g.player,49);run("intact");
            auto carve=[&](unsigned expected) {
                s.excavate(g.player);
                records::valid(s.basin()->scars().size()==expected);
            };
            carve(1);run("mixed");
            carve(2);carve(3);run("deep");
            s.visit(g.player,51);run("wide");
            for(int i=0;i<3;++i)s.replace(g.player);
            s.visit(g.player,52);s.chiselLevel=6;
            run("close");
            carve(1);run("fine");
            for(unsigned i=2;i<=32;++i)carve(i);
            run("fine_32");
            s.visit(g.player,51);run("wide_32");
        }
    } else if(strata) {
        auto &s=*g.terrain;
        s.visit(g.player,20);run("gates");
        s.flatFacets=true;run("facets");s.flatFacets=false;
        s.visit(g.player,21);run("ridge");
        s.visit(g.player,25);run("skylight");
        s.visit(g.player,26);run("approach");
        s.visit(g.player,27);run("far");
        s.visit(g.player,2);run("legacy_mouth");
    } else if(g.terrain) {
        auto &s=*g.terrain;
        s.visit(g.player,6);g.player.pitch=1.35;run("sky");
        s.visit(g.player,6);run("panorama");
        s.visit(g.player,8);run("grass");
        s.visit(g.player,1);run("ridge");
        s.visit(g.player,2);run("mouth");
        s.visit(g.player,3);s.torch=false;run("cave");
        s.torch=true;run("lamp");
        s.torch=0;s.visit(g.player,4);
        auto place=g.player.eye;
        g.player.eye.z-=1.5;
        run("ore");
        s.lantern=place;run("placed");
        s.lantern.reset();
        g.key(VK_F6);g.key('1');g.key('P');run("arch");
        g.key('2');g.key('X');g.key('N');run("notch");
        g.key(VK_F6);
        s.torch=true;
        s.visit(g.player,14);
        s.pump(19000);
        s.earthworks(g.player,reach::Plan::channel);
        for(int i=0;i<90;++i)s.advance();
        records::valid(s.liquid() && s.liquid()->balance().flight>0);
        run("cascade");
        s.torch=0;
        s.visit(g.player,18);s.excavate(g.player);s.visit(g.player,19);
        for(int i=0;i<240;++i)s.advance();
        run("open_roof");
    } else {
        run("oak_direct");
        g.key('B');run("oak_mesh");
        g.key('B');g.key('8');run("grove");
    }
    std::cout<<"Wrote "<<file<<std::endl;
}
