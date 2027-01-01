// One draw, presentation and fence per row. Fixed physical steps and camera
// positions let slower GPUs cover the same path. Readbacks are separate.
void riverlandsStudy(Game &g,Display &display,Vulkan &renderer,const std::filesystem::path &dir,
                     TerrainStartup &startup) {
    auto &t=*g.terrain;
    auto &w=g.player;
    if(!renderer.direct() || !t.world().riverlands())
        throw std::runtime_error("Riverlands study requires GPU presentation and the Riverlands recipe");
    auto out=dir/(g.style==Style::grid?"route-grid":"route-mesh");
    std::filesystem::create_directories(out);
    std::ofstream log(out/"frames.csv");
    log.exceptions(std::ios::failbit|std::ios::badbit);
    log<<"scene,frame,x,y,z,yaw,pitch,mode,total_ms,step_ms,draw_ms,acquire_ms,submit_ms,present_ms,"
          "fence_ms,gpu_ms,tail_ms,hud_ms,upload_B,allocated_B,hit,queued,used,missed,discarded,pending,bin_ms,frame_hash,considered,skipped\n";
    bool count=std::getenv("SPATIAL_ROUTE_COUNTS")!=nullptr;
    bool capture=!count && std::getenv("SPATIAL_ROUTE_PHOTOS")!=nullptr;
    // Read back every image only on explicit correctness runs. Exclude
    // these runs from timing comparisons. Include motion and retained draws.
    bool verify=std::getenv("SPATIAL_ROUTE_VERIFY")!=nullptr;
    g.show=false;
    auto frame=[&](const char *label,int index,bool advance=false,bool photo=false) {
        MSG msg;
        while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) {
            if(msg.message==WM_QUIT || msg.message==WM_CLOSE)throw std::runtime_error("Riverlands study interrupted");
            if(msg.message==WM_PAINT || msg.message==WM_SIZE)DispatchMessage(&msg);
        }
        if(IsIconic(display.win))throw std::runtime_error("Riverlands study minimized");
        g.capture=photo || verify;
        g.profile.pending={};
        auto start=Profiler::Clock::now();
        if(advance)t.advance(true);
        auto draw=Profiler::Clock::now();
        if(startup.active)startup.drawing=draw;
        display.draw(g,renderer);
        auto drawMs=Profiler::elapsed(draw);
        if(startup.active)startup.drawn=Profiler::Clock::now();
        auto s=renderer.retire();
        auto total=Profiler::elapsed(start);
        if(startup.active)startup.finish(s);
        if(photo) {
            display.save(out/(std::string(label)+".ppm"));
            std::memset(display.data,0,width*height*4);
            g.capture=false;
            return;
        }
        uint64_t hash=0,considered=0,skipped=0;
        if(verify) {
            auto pixels=static_cast<const uint32_t *>(display.data);
            if(count) {
                for(int p=0;p<width*height;++p) {
                    uint32_t n=pixels[p]&65535u,rejected=pixels[p]>>16;
                    records::valid(n<65535 && rejected<=n);
                    considered+=n;
                    skipped+=rejected;
                }
            } else {
                hash=14695981039346656037ull;
                for(int p=0;p<width*height;++p)
                    hash=(hash^pixels[p])*1099511628211ull;
            }
            std::memset(display.data,0,width*height*4);
            g.capture=false;
        }
        auto step=std::chrono::duration<double,std::milli>(draw-start).count();
        auto a=g.terrainStream.arrivals;
        log<<label<<','<<index<<','<<w.eye.x<<','<<w.eye.y<<','<<w.eye.z<<','<<w.yaw<<','<<w.pitch<<','
           <<preview::name(renderer.policy())<<','<<total<<','<<step<<','<<drawMs<<','<<s.acquireMs<<','
           <<s.submitMs<<','<<s.presentMs<<','<<s.waitMs<<','<<s.computeMs<<','<<s.transferMs<<','
           <<s.overlayMs<<','<<g.profile.pending.upload<<','<<renderer.allocatedBytes()<<','<<s.reusedScene
           <<','<<a.queued<<','<<a.used<<','<<a.missed<<','<<a.discarded<<','<<a.pending<<','<<s.binMs<<','<<hash<<','<<considered<<','<<skipped<<'\n';
    };
    auto snap=[&](const char *label){if(capture)frame(label,0,false,true);};
    auto stop=[&](const char *label) {
        for(int i=0;i<28;++i)frame(label,i);
        snap(label);
    };
    auto pan=[&](const char *label) {
        for(int i=0;i<40;++i) {
            w.yaw+=.009;
            frame(label,i,true);
        }
        snap(label);
    };
    g.riverTour('L');stop("lake");pan("lake_turn");
    g.riverTour('A');stop("alpine");pan("alpine_turn");
    g.riverTour('T');stop("marsh");
    g.riverTour('G');stop("grass");
    g.riverTour('O');stop("canopy");pan("canopy_turn");
    g.riverTour('F');stop("roots");pan("roots_turn");
    records::valid(g.grove && g.grove->focus[forest::oak]>=0);
    t.visitScenic(w,g.grove->inspect(forest::oak,true),.5);
    stop("leaves");pan("leaves_turn");
    t.visit(w,3);t.torch=0;stop("cave");
    t.torch=2;stop("cave_lit");
    t.torch=0;
    g.riverTour('O');
    for(int i=0;i<128;++i) {
        w.eye.x+=1.5;
        frame("flight",i,true);
        if(i==63)snap("flight_mid");
    }
    snap("flight_end");
    auto oak=g.grove->focus[forest::oak];
    auto tree=g.grove->trees.at(oak);
    t.visitScenic(w,HarvestTool::overview(tree,HarvestTool::frame(t,tree),0),.5);
    stop("oak");
    records::valid(t.timber.shed(t,oak));
    for(unsigned i=0;i<Harvest::stump;++i)records::valid(t.chop(oak,0));
    // Rebind from the changed authoritative records as after a reload.
    g.grove.reset();
    for(int i=0;i<90;++i)frame("fall",i,true);
    snap("fall");
    t.visit(w,7);
    t.pump(12000.);
    records::valid(t.liquid()!=nullptr);
    stop("pool");
    t.excavate(w);
    records::valid(t.removed().size()==1);
    for(int i=0;i<90;++i)frame("spill",i,true);
    snap("spill");
    auto bytes=t.checkpoint(w);
    std::cout<<"Riverlands route seed="<<t.world().regionSeed()<<" saved_B="<<bytes.size()
             <<" checksum="<<records::checksum(bytes)<<std::endl;
    if(!std::getenv("SPATIAL_ROUTE_MOTION"))return;
    // The original 816 rows and their checkpoint remain a common prefix.
    // Alternate cuts at a dry site while the flooded reach keeps advancing.
    t.visit(w,4);
    for(int i=0;i<48;++i) {
        if(i%8==0) {
            if(i%16==0)t.excavate(w);else t.replace(w);
            records::valid(t.removed().size()==(i%16==0?2u:1u));
        }
        frame("edit",i,true);
        if(i==0)snap("cut");
        if(i==8)snap("replaced");
    }
    g.riverTour('O');
    auto origin=w;
    for(int i=0;i<384;++i) {
        int u=i%192;
        double f=u<=96?u:192-u;
        w.eye=origin.eye+Vec{f*1.5,0.,f*.625};
        w.yaw=origin.yaw+.007*i+(u>96?3.141592653589793:0.);
        frame("reverse",i,true);
        if(i==96)snap("outbound");
        if(i==97)snap("inbound");
    }
    w=origin;
    for(int i=0;i<60;++i)frame("watch",i,true);
    bytes=t.checkpoint(w);
    std::cout<<"Riverlands motion saved_B="<<bytes.size()<<" checksum="<<records::checksum(bytes)<<std::endl;
}
