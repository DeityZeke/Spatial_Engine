void benchmarkLights(Game &g,Display &display,Vulkan &renderer,const std::filesystem::path &dir) {
    auto require=[](bool ok,const char *why) {if(!ok) throw std::runtime_error(why);};
    require(renderer.direct(),"Direct presentation required");
    using Image=std::vector<uint32_t>;
    std::ofstream csv(dir/(g.style==Style::grid?"lights-grid.csv":"lights-mesh.csv"));
    csv.exceptions(std::ios::failbit|std::ios::badbit);
    csv<<"view,method,order,sources,lit,light_write_B,first_prepare_ms,prepare_p50_ms,visits,shadow_tests,"
          "contributions,centre_red,gpu_p50_ms,gpu_p95_ms,total_p50_ms,readback_B,changed_pixels\n";
    g.show=g.trails=false;
    g.visibility=preview::Visibility::region16;
    // Advance all four working ranges before freezing this smoke distribution.
    for(int i=0;i<180;++i) {
        g.update(renderer);
        g.tick();
    }
    g.paused=true;
    unsigned pass=0;
    auto compare=[&](const char *name) {
        g.update(renderer);
        auto before=g.village.encode(g.player);
        Image reference;
        preview::FrameStats first;
        double red=0;
        for(unsigned order=0;order<2;++order) {
            g.lights.method=(order+pass)%2?VillageLights::all:VillageLights::tiles;
            SetWindowTextA(display.win,("Night lighting check / "+std::string(name)+
                (g.lights.method==VillageLights::all?" / All":" / Tiles")).c_str());
            g.lights.sent=3;
            std::array<double,20> gpu{},total{},prep{};
            size_t bytes=0;
            double prepare=0;
            preview::FrameStats stats;
            auto &s=g.profile.pending;
            for(int i=-5;i<20;++i) {
                MSG msg;
                while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) {
                    if(msg.message==WM_QUIT) throw std::runtime_error("Light check interrupted");
                    if(msg.message==WM_PAINT || msg.message==WM_SIZE) DispatchMessage(&msg);
                }
                auto start=Profiler::Clock::now();
                display.draw(g,renderer);
                stats=renderer.retire();
                if(i==-5) { bytes=s.lightBytes;prepare=s.lightingMs; }
                else require(!s.lightBytes,"Rewriting unchanged lights");
                if(i>=0) {
                    total[i]=Profiler::elapsed(start);
                    prep[i]=s.lightingMs;
                    gpu[i]=stats.computeMs;
                }
                require(!stats.readbackBytes && stats.computeMs>0,"Invalid GPU measurement");
            }
            for(auto a:{&gpu,&total,&prep}) std::sort(a->begin(),a->end());
            g.capture=true;
            display.draw(g,renderer);
            auto p=static_cast<uint32_t *>(display.data);
            Image image(p,p+width*height);
            std::memset(p,0,width*height*4);
            g.capture=false;
            require(before==g.village.encode(g.player),"Lighting changed saved state");
            red=0;
            for(int y=height/2-32;y<height/2+32;++y)
                for(int x=width/2-32;x<width/2+32;++x)
                    red+=double((image[y*width+x]>>16)&255)/4096.;
            size_t diff=0;
            if(order) {
                for(size_t i=0;i<image.size();++i) diff+=reference[i]!=image[i];
                require(first.shadowRays==stats.shadowRays && first.lightHits==stats.lightHits,
                        "Light candidate selection lost a ray");
            } else {
                reference=std::move(image);
                first=stats;
            }
            csv<<name<<','<<s.lightPath<<','<<order<<','<<s.sources<<','<<s.activeLights<<','<<bytes<<','
               <<prepare<<','<<prep[9]<<','<<stats.lightVisits<<','<<stats.shadowRays<<','<<stats.lightHits
               <<','<<red<<','<<gpu[9]<<','<<gpu[18]<<','<<total[9]<<','<<stats.readbackBytes<<','<<diff<<std::endl;
            require(!diff,"Tiles changed lighting");
        }
        ++pass;
        std::cout<<name<<" centre red "<<red<<std::endl;
        return red;
    };
    compare("street");
    g.key(VK_F1);
    compare("overview");
    g.key(VK_F1);
    // Both the fire and the moving door are behind the observer. The central
    // patch is on the path outside. Changing the door affects only light there.
    g.key('L');
    g.player={{0,1.57,-.6},3.14159265,-1.16};
    double open=compare("open");
    g.key('O');
    double shut=compare("closed");
    require(open>shut+2,"Missing fireplace spill through open door");
    g.key('O');
    g.key('F');
    require(compare("extinguished")<open-2,"Stale fire illumination");
    // Look east into the next plot. The original lantern is now behind
    // the camera and the target patch lies beyond the x=7 ownership seam.
    g.player={{6.75,1.57,-4.8},1.5707963,-.9};
    double dark=compare("boundary-off");
    g.key('L');
    double bright=compare("boundary-on");
    require(bright>dark+.5,"Off-camera light did not reach the adjacent plot");
    g.player.eye.x=7.05;
    require(g.village.cross(g.player,g.frame),"Did not enter next plot");
    g.dirty=true;
    auto remote=compare("next-plot");
    auto &old=g.village.house(2);
    old.apply(Action::lamp);
    g.village.rebuild(2,true);
    g.changedPlot=true;
    require(remote>compare("remote-off")+.5,"Remote lamp did not affect current plot");
}
