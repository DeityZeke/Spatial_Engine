void geographyStudy(Game &g,Display &display,Vulkan &renderer,
                    const std::filesystem::path &dir,TerrainStartup &startup) {
    using Mode=Geography::Mode;
    using Recipe=Geography::Recipe;
    auto &lab=*g.geography;
    g.show=false;
    auto file=dir/(g.style==Style::grid?"geography-grid.csv":"geography-mesh.csv");
    std::ofstream out(file);
    out.exceptions(std::ios::failbit|std::ios::badbit);
    out<<"scene,mode,presentation,pass,frames,knots,provider_B,projection_B,renderer_B,build_ms,pack_ms,"
         "first_frame_ms,gpu_ms,mean_ms,p95_ms,max_ms,seam_cut_us,edited_pack_us,patch_B,undo_us\n";
    auto render=[&] {
        MSG msg;
        while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) {
            if(msg.message==WM_QUIT)throw std::runtime_error("Formation study interrupted");
            if(msg.message==WM_PAINT || msg.message==WM_SIZE)DispatchMessage(&msg);
        }
        if(startup.active)startup.drawing=startup.mark();
        display.draw(g,renderer);
        if(startup.active)startup.drawn=startup.mark();
        auto data=renderer.retire();
        if(startup.active)startup.finish(data);
        return data.computeMs;
    };
    auto run=[&](const char *name,Recipe key,unsigned pose,bool section=false) {
        lab.select(key);lab.visit(g.player,pose);
        lab.section=section;
        auto start=Profiler::Clock::now();
        render();
        double first=Profiler::elapsed(start),pack=lab.packMs;
        auto &v=lab.frame.words;
        size_t bytes=lab.tiles()[0]->storageBytes()+lab.tiles()[1]->storageBytes();
        auto before=v;
        for(unsigned j=0;j<10;++j)render();
        for(unsigned pass:{1,2}) {
            std::array<double,80> intervals{};
            double gpu=0.,wall=0.;
            for(auto &sample:intervals) {
                auto begin=Profiler::Clock::now();
                gpu+=render();
                wall+=sample=Profiler::elapsed(begin);
            }
            std::sort(intervals.begin(),intervals.end());
            double n=double(intervals.size());
            out<<name<<','<<unsigned(key.mode)<<','<<preview::name(renderer.policy())<<','<<pass<<','
               <<n<<','<<v[0]*v[1]<<','<<bytes<<','<<v.size()*4<<','<<renderer.allocatedBytes()<<','
               <<lab.generationMs<<','<<pack<<','<<first<<','<<gpu/n<<','<<wall/n<<','
               <<intervals[75]<<','<<intervals.back()<<',';
            // Repeat J/X and undo outside the frame timing.
            auto old=g.player;
            lab.visit(g.player,3);
            auto edit=Profiler::Clock::now();
            if(!lab.cut(g.player) || lab.lastMask()!=3)throw std::runtime_error("Expected paired cut");
            auto cut=Profiler::elapsed(edit);
            render();
            unsigned uploaded=0;
            for(auto q:lab.frame.writes)uploaded+=4*q.count;
            auto packing=lab.packMs;
            auto undo=Profiler::Clock::now();
            if(!lab.undo(g.player))throw std::runtime_error("Undo failed");
            auto returned=Profiler::elapsed(undo);
            render();
            if(lab.frame.words!=before || uploaded!=324)throw std::runtime_error("Publication mismatch");
            out<<cut*1000<<','<<packing*1000<<','<<uploaded<<','<<returned*1000<<std::endl;
            g.player=old;lab.section=section;
            render();
        }
    };
    for(auto mode:{Mode::coarse,Mode::refined,Mode::aligned}) {
        run("ridge",{Recipe::fin,mode,0,7,0,1},1);
        run("horizontal",{Recipe::fin,mode,0,7,0,0},1);
    }
    run("dunes",{Recipe::dunes,Mode::refined,0,0,0,0},0);
    run("meadow",{Recipe::grass,Mode::refined,0,0,0,0},0);
    run("mesa",{Recipe::mesa,Mode::refined,0,0,0,1},0);
    run("section",{},0,true);
    for(auto mode:{Mode::coarse,Mode::refined,Mode::compound}) {
        run("tower",{Recipe::mesa,mode,0,0,0,1},Geography::detail);
        run("plateau",{Recipe::mesa,mode,0,0,0,1},0);
        run("arete",{Recipe::arete,mode,0,0,0,1},Geography::detail);
    }
    run("saddle",{Recipe::sample,Mode::refined,0,0,0,0},0);
    run("neighbours",{Recipe::quilt,Mode::refined,0,0,0,0,{9,1,1,1,4}},0);
    run("outcrops",{Recipe::terraces,Mode::refined,0,0,0,0,{9,0,2,0,4}},0);
    std::cout<<"Wrote "<<file.filename().string()<<std::endl;
}
