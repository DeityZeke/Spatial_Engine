void benchmarkModules(Game &g,Display &display,Vulkan &renderer,const std::filesystem::path &dir) {
    using Image=std::vector<uint32_t>;
    auto require=[](bool ok,const char *why) { if(!ok) throw std::runtime_error(why); };
    require(renderer.direct() && g.indirect,"Module check requires GPU indirect and direct presentation");
    g.paused=true;
    g.show=false;
    std::ofstream csv(dir/(g.style==Style::grid?"modules-grid.csv":"modules-mesh.csv"));
    csv.exceptions(std::ios::failbit|std::ios::badbit);
    csv<<"view,order,path,candidates,visible,far,triangles,mesh_B,allocated_B,instance_write_B,publication_ms,"
          "raster_p50_ms,gpu_p50_ms,gpu_p95_ms,total_p50_ms,total_p95_ms,readback_B,changed_pixels,over4_pixels\n";
    struct Result {
        preview::FrameStats stats;
        std::array<double,20> raster{},gpu{},total{};
        Image image;
    };
    unsigned pass=0;
    auto step=[&](const char *name) {
        g.profile.pending={}; g.moduleWrites=0;
        auto start=Profiler::Clock::now();
        g.update(renderer);
        double publication=Profiler::elapsed(start);
        auto before=g.village.encode(g.player);
        auto instances=g.kit->place(g.world,g.village);
        require(!renderer.place(instances),"Redundant instance writes");
        auto invalid=instances.front();
        invalid.count=UINT32_MAX;
        bool rejected=false;
        try { renderer.place({&invalid,1}); }
        catch(const std::invalid_argument &) { rejected=true; }
        require(rejected,"Out of bounds instance accepted");
        std::array<Result,4> results;
        for(unsigned order=0;order<4;++order) {
            unsigned path=(pass+order)%4;
            g.visibility=preview::Visibility(path);
            auto &r=results[path];
            for(int i=-5;i<20;++i) {
                MSG msg;
                while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) {
                    if(msg.message==WM_QUIT) throw std::runtime_error("Module check interrupted");
                    if(msg.message==WM_PAINT || msg.message==WM_SIZE) DispatchMessage(&msg);
                }
                start=Profiler::Clock::now();
                display.draw(g,renderer);
                r.stats=renderer.retire();
                if(i>=0) {
                    r.total[i]=Profiler::elapsed(start);
                    r.raster[i]=r.stats.rasterMs;
                    r.gpu[i]=r.stats.computeMs;
                }
                require(!r.stats.readbackBytes && r.stats.computeMs>=0 &&
                        r.stats.candidates==instances.size(),"Missing direct GPU frame");
            }
            for(auto a:{&r.raster,&r.gpu,&r.total}) std::sort(a->begin(),a->end());
            g.capture=true;
            display.draw(g,renderer);
            auto p=static_cast<uint32_t *>(display.data);
            r.image.assign(p,p+width*height);
            std::memset(p,0,width*height*4);
            g.capture=false;
            require(g.village.encode(g.player)==before,"Presentation changed a village record");
        }
        auto &full=results[0];
        require(full.stats.visible==instances.size() && full.stats.triangles,"Missing full-detail draws");
        require(results[1].stats.triangles==results[2].stats.triangles &&
                results[2].stats.triangles>=results[3].stats.triangles,"Triangle selection mismatch");
        for(unsigned i=0;i<4;++i) {
            auto &r=results[i];
            auto &s=r.stats;
            if(i) require(results[1].stats.visible==s.visible,"Frustum disagreement");
            unsigned changed=0,bad=0;
            for(size_t j=0;j<r.image.size();++j) {
                auto a=full.image[j],b=r.image[j];
                if(a==b) continue;
                ++changed;
                for(int shift:{0,8,16})
                    if(std::abs(int(a>>shift&255)-int(b>>shift&255))>4) { ++bad;break; }
            }
            csv<<name<<','<<(i+4-pass%4)%4<<','<<preview::modes[i]<<','<<s.candidates<<','<<s.visible
               <<','<<s.coarse<<','<<s.triangles<<','<<g.kit->surfaces.bytes()<<','<<renderer.allocatedBytes()
               <<','<<g.moduleWrites<<','<<publication<<','<<r.raster[9]<<','<<r.gpu[9]
               <<','<<r.gpu[18]<<','<<r.total[9]<<','<<r.total[18]<<','<<s.readbackBytes
               <<','<<changed<<','<<bad<<std::endl;
            require(!changed || (i==3 && s.coarse),"Culling changed full-detail image");
        }
        std::cout<<name<<" "<<results[1].stats.visible<<"/"<<instances.size()<<" visible"<<std::endl;
        ++pass;
        return results[3].stats;
    };
    auto porch=step("porch");
    require(porch.visible>0 && porch.visible<porch.candidates && porch.coarse>0 && porch.coarse<porch.visible,
            "Expected near and distant pieces at the porch");
    g.key('O');
    g.player={{.2,1.57,-1.4},-.1,-.14};
    step("closed");
    require(g.moduleWrites==sizeof(preview::Instance),"Door changed unrelated instances");
    g.key('O');
    g.key('V');
    g.player={{.28,1.57,1.29},.34,-.18};
    step("inside");
    g.key('Y');
    g.player={{5.9,1.57,1.2},-1.22,.19};
    step("window");
    g.key('N');
    g.player={{6.4,1.57,-3.4},1.52,.09};
    step("lane");
    g.key('N');
    g.key(VK_F1);
    auto overview=step("overview");
    require(overview.visible==overview.candidates && overview.coarse==overview.visible,"Incomplete overview");
    // Looking away from the settlement exercises zero visible commands.
    g.observer={{0,4,-10},3.14159265,.14};
    require(!step("away").visible,"Unexpected visible modules behind the camera");
}
