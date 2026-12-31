// Exercise the real modular village on a level datum in a restored survey.
// The observer path follows the survey's relief. The lots remain level.
void surveySettlement(Game &g,Display &display,Vulkan &renderer,FramePacer &pacer,
                      const std::filesystem::path &input,const std::filesystem::path &root) {
    auto require=[](bool ok,const char *what) {
        if(!ok)throw std::runtime_error(what);
    };
    require(renderer.direct() && g.indirect,"Direct Vulkan and indirect drawing required");
    Walker survey;
    auto saved=save::read(input);
    auto terrain=Terrain::restore(saved,survey);
    auto &ground=terrain.world();
    auto aim=ground.westView(2).aim;
    int x=int(std::floor(aim.x)),z=int(std::floor(aim.z));
    double base=ground.surface(x,z);
    std::filesystem::create_directories(root);
    g.paused=true;
    g.show=g.trails=false;
    g.update(renderer);
    auto draw=[&](const std::string &name){
        g.capture=true;
        display.draw(g,renderer);
        if(!name.empty())display.save(root/(name+".ppm"));
        auto *pixels=static_cast<uint32_t *>(display.data);
        std::vector<uint32_t> image(pixels,pixels+width*height);
        std::fill_n(pixels,width*height,0);
        g.capture=false;
        return image;
    };
    auto pump=[] {
        MSG msg;
        while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT)throw std::runtime_error("Settlement check interrupted");
            if(msg.message==WM_PAINT || msg.message==WM_SIZE)DispatchMessage(&msg);
        }
    };
    using Mode=preview::Visibility;
    using Image=std::vector<uint32_t>;
    std::vector<Walker> path;
    for(int i=-2;i<=2;i++) {
        double h=ground.surface(x+4*i,z-6);
        path.push_back({{4.*i,3.+std::max(h-base,0.),-6.},-.12*i,-.11});
    }
    std::vector<Image> views;
    for(int pass=0;pass<2;pass++)for(size_t j=0;j<path.size();j++) {
        pump();
        size_t k=pass?path.size()-1-j:j;
        g.player=path[k];
        auto before=g.village.encode(g.player);
        g.visibility=Mode::all;
        auto full=draw(!pass && k==2?"street":"");
        auto fullStats=renderer.retire();
        g.visibility=Mode::gpu;
        auto selected=draw("");
        auto gpu=renderer.retire();
        g.visibility=Mode::region16;
        auto regional=draw("");
        auto grouped=renderer.retire();
        require(before==g.village.encode(g.player),"Camera changed settlement");
        if(!pass)views.push_back(regional);
        else require(regional==views[k],"Visible set changed on backtrack");
        auto changes=[&](const Image &other) {
            size_t n=0;
            for(size_t i=0;i<other.size();i++)n+=full[i]!=other[i];
            return n;
        };
        std::cout<<"pose "<<k<<" height "<<g.player.eye.y<<" all/gpu/group "<<fullStats.visible
                 <<'/'<<gpu.visible<<'/'<<grouped.visible<<" differing "<<changes(selected)<<'/'<<changes(regional)<<std::endl;
        require(gpu.visible && gpu.visible==grouped.visible && gpu.visible<=fullStats.visible &&
                changes(selected)<100,"Culling changed full resolution geometry");
    }
    g.player={{.2,1.57,-1.85},-.1,.02};
    auto compare=[&](const char *name){
        auto savedVillage=g.village.encode(g.player);
        g.lights.method=VillageLights::all;
        g.lights.sent=3;
        auto all=draw(name);
        auto exhaustive=renderer.retire();
        g.lights.method=VillageLights::tiles;
        g.lights.sent=3;
        auto tiled=draw("");
        auto stats=renderer.retire();
        std::cout<<name<<" lights "<<exhaustive.lightVisits<<"/"<<stats.lightVisits<<" shadows "<<stats.shadowRays<<std::endl;
        require(tiled==all && exhaustive.shadowRays==stats.shadowRays && stats.lightHits==exhaustive.lightHits &&
                savedVillage==g.village.encode(g.player),"Tile selection mismatch");
        return all;
    };
    auto initial=compare("start");
    auto old=g.kit->place(g.world,g.village);
    g.key('O');
    g.profile.pending={};
    g.update(renderer);
    auto changed=g.profile.pending.upload;
    auto next=g.kit->place(g.world,g.village);
    auto door=compare("door");
    require(old.size()==next.size() && initial!=door && g.moduleWrites==sizeof(preview::Instance),
            "Door did not update one component");
    unsigned edits=0;
    for(size_t i=0;i<old.size();i++)edits+=!(old[i]==next[i]);
    require(edits==1,"Unrelated component changed");
    auto pages=g.villageView.pages(g.village,g.frame,true);
    require(!renderer.uploadPages(pages),"Repeated page upload");
    // Switch to the backdrop alone to evict the incremental page cache.
    renderer.upload(*pages[g.village.lots.size()].scene);
    auto replacement=VillageView{}.pages(g.village,g.frame,true);
    auto uploadStart=Profiler::Clock::now();
    auto full=renderer.uploadPages(replacement);
    std::cout<<"complete page upload ms "<<Profiler::elapsed(uploadStart)<<std::endl;
    std::cout<<"door bytes "<<changed<<" complete "<<full<<std::endl;
    require(changed && changed<full && door==draw(""),"Complete scene and patch disagree");
    g.key('L');
    require(compare("lamp")!=door,"Lamp change invisible");

    // The comparison has one simulation tick per submitted frame. Save all
    // 20 lots, restart the same scene and reverse only the profiler setting.
    auto start=g.village.encode(g.player);
    save::Bytes control;
    std::ofstream out(root/"timing.csv");
    out.exceptions(std::ios::failbit|std::ios::badbit);
    out<<"stats,frame,simulation_ms,publication_ms,upload_bytes,draw_retire_ms,raster_ms,compute_ms,pacer_ms\n";
    using Clock=Profiler::Clock;
    for(bool active:{false,true}) {
        g.village=Village::decode(start,g.style,g.player);
        g.dirty=true;
        g.update(renderer);
        g.paused=false;
        if(g.profile.active!=active)g.profile.toggle();
        g.show=active;
        for(int frame=0;frame<32;frame++) {
            pump();
            g.profile.pending={};
            g.profile.pending.mode="village";
            auto now=Clock::now();
            g.tick();
            double simulation=Profiler::elapsed(now);
            auto begin=Clock::now();
            g.update(renderer);
            double publication=Profiler::elapsed(begin);
            begin=Clock::now();
            display.draw(g,renderer);
            auto gpu=renderer.retire();
            auto drawMs=Profiler::elapsed(begin);
            auto &s=g.profile.pending;
            auto uploads=s.upload+s.placement+s.lightBytes+s.opticalBytes;
            if(active){
                s.render=gpu;
                s.draw=drawMs;
                s.simulation=simulation;
                s.publish=publication;
                s.steps=s.advances=1;
                s.targetHz=60;
                s.interval=Profiler::elapsed(now);
                g.profile.record();
            }
            double wait=pacer.wait(now,now);
            out<<active<<','<<frame<<','<<simulation<<','<<publication<<','<<uploads
               <<','<<drawMs<<','<<gpu.rasterMs<<','<<gpu.computeMs<<','<<wait<<'\n';
            if(frame==15)g.key('O');
        }
        auto end=g.village.encode(g.player);
        if(active) {
            draw("diagnostics");
            require(g.profile.total==32 && end==g.village.encode(g.player),"Profiler samples missing");
        }
        if(active)require(end==control,"Profiler changed settlement");
        else control=end;
    }
    require(control!=start && terrain.checkpoint(survey)==saved,"Settlement control failed");
}
