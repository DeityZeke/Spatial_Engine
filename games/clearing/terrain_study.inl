// Render the same physical history with different observer schedules.
// Camera-only state and the view cache never enter the comparison.
void waterStudy(Game &g,Display &display,Vulkan &renderer,const std::filesystem::path &dir,bool twins) {
    auto &t=*g.terrain;
    auto &w=g.player;
    Terrain reference;
    Walker origin;
    const bool grid=g.style==Style::grid;
    auto folder=dir/(twins?(grid?"pools-grid":"pools-mesh"):(grid?"water-grid":"water-mesh"));
    std::filesystem::create_directories(folder);
    std::ofstream log(folder/"water.csv");
    log.exceptions(std::ios::failbit|std::ios::badbit);
    log<<"tick,view,water_check,pool_kg,falling_kg,";
    log<<(twins?"south_kg,crossing_m3s,":"collector_kg,")<<"uploaded_B,gpu_ms,draw_retire_ms,device_B\n";
    auto draw=[&](int tick,unsigned view,const char *photo=nullptr){
        MSG msg;
        while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) {
            if(msg.message==WM_QUIT)throw std::runtime_error("Water study interrupted");
            if(msg.message==WM_PAINT || msg.message==WM_SIZE)DispatchMessage(&msg);
        }
        g.capture=photo!=nullptr;
        g.profile.pending.upload=0;
        auto start=Profiler::Clock::now();
        display.draw(g,renderer);
        auto stats=renderer.retire();
        double duration=Profiler::elapsed(start);
        if(photo) {
            display.save(folder/(std::string(photo)+".ppm"));
            std::memset(display.data,0,width*height*4);
            g.capture=false;
            return;
        }
        auto bytes=t.liquid()->checkpoint(t.world());
        records::valid(bytes==reference.liquid()->checkpoint(reference.world()) &&
                       t.world().checkpoint()==reference.world().checkpoint());
        auto b=t.liquid()->balance();
        log<<tick<<','<<view<<','<<records::checksum(bytes)<<','<<b.source<<','<<b.flight<<',';
        if(twins)log<<b.receiver<<','<<b.intoReceiverM3s;
        else log<<b.collected;
        log<<','<<g.profile.pending.upload<<','<<stats.computeMs<<','<<duration<<','<<renderer.allocatedBytes()<<'\n';
    };
    if(twins) {
        auto start=[](Terrain &s,Walker &p){
            s.visit(p,13);s.excavate(p);s.visit(p,11);s.pump(6000);s.excavate(p);
            records::valid(s.world().count()==2 && s.liquid() && s.liquid()->site()==Terrain::lakes);
        };
        start(t,w);start(reference,origin);
        unsigned view=11;
        for(int tick=1;tick<=720;++tick) {
            t.advance();reference.advance();
            if(tick==30) {
                records::valid(t.liquid()->balance().flight>200);
                t.ledger=true;t.paused=true;
                auto snap=t.checkpoint(w);
                t.pump(0);
                t=Terrain::restore(snap,w);
                records::valid(t.checkpoint(w)==snap);
                draw(tick,view,"arrival");
                t.ledger=false;t.paused=false;
            }
            if(tick==180){draw(tick,view,"open");view=6;t.visit(w,view);}
            if(tick==240){view=11;t.visit(w,view);}
            if(tick==300){
                t.replace(w);reference.replace(origin);
                records::valid(t.world().count()==1);
            }
            if(tick==360){
                view=12;t.visit(w,view);reference.visit(origin,view);
                t.excavate(w);reference.excavate(origin);
                records::valid(t.world().count()==2);
            }
            if(tick==480){
                draw(tick,view,"bypass");
                t.pump(14000,true);reference.pump(14000,true);
                t.pump(-3000);reference.pump(-3000);
            }
            if(tick==600){
                records::valid(t.liquid()->balance().intoReceiverM3s<0);
                draw(tick,view,"reverse");
            }
            if(tick%(grid?4:6)==0)draw(tick,view);
        }
        return;
    }
    reference.visit(origin,7);
    reference.pump(12000);
    reference.excavate(origin);
    t.visit(w,7);
    t.pump(12000);
    draw(0,7,"filled");
    t.excavate(w);
    unsigned view=7;
    for(int tick=1;tick<=720;++tick) {
        t.advance();
        reference.advance();
        if(tick==180)draw(tick,view,"opened");
        if(tick==240){view=0;t.visit(w,view);}
        if(tick==360){
            draw(tick,view,"drop");
            t.ledger=true;
            t.paused=true;
            auto snapshot=t.checkpoint(w);
            t.replace(w);
            t=Terrain::restore(snapshot,w);
            records::valid(t.checkpoint(w)==snapshot);
            draw(tick,view,"resumed");
            t.paused=false;t.ledger=false;
        }
        if(tick==420) {view=6;t.visit(w,view);}
        if(tick==540) {view=7;t.visit(w,view);}
        if(tick==600) {
            t.replace(w);reference.replace(origin);
            draw(tick,view,"closed");
        }
        if(tick%(grid?4:6)==0)draw(tick,view);
    }
    t.pump(0);
    t.visit(w,10);t.excavate(w);
    t.visit(w,7);t.pump(12000);t.excavate(w);
    for(int i=0;i<1500;++i)t.advance();
    t.visit(w,10);
    draw(1500,10,"catch");
}

// Same route, seed and lens on both clients. Time normal frames separately
// from the explicit capture readback. Repeated poses exercise GPU cost.
void terrainStudy(Game &g,Display &display,Vulkan &renderer,const std::filesystem::path &dir) {
    auto &t=*g.terrain;
    auto &w=g.player;
    auto folder=dir/(g.style==Style::grid?"survey-grid":"survey-mesh");
    std::filesystem::create_directories(folder);
    std::ofstream log(folder/"tour.csv");
    log.exceptions(std::ios::failbit|std::ios::badbit);
    log<<"view,pass,x,y,z,published_B,gpu_ms,submit_through_retire_ms,device_B\n";
    g.show=false;
    auto frame=[&](std::string label,int pass,bool photo=false) {
        MSG msg;
        while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) {
            if(msg.message==WM_QUIT) throw std::runtime_error("Survey interrupted");
            if(msg.message==WM_PAINT || msg.message==WM_SIZE) DispatchMessage(&msg);
        }
        g.capture=photo;
        g.profile.pending.upload=0;
        auto start=Profiler::Clock::now();
        display.draw(g,renderer);
        auto stats=renderer.retire();
        double duration=Profiler::elapsed(start);
        if(photo) {
            display.save(folder/(label+".ppm"));
            std::memset(display.data,0,width*height*4);
            g.capture=false;
        } else log<<label<<','<<pass<<','<<w.eye.x<<','<<w.eye.y<<','<<w.eye.z<<','
                  <<g.profile.pending.upload<<','<<stats.computeMs<<','<<duration<<','<<renderer.allocatedBytes()<<'\n';
    };
    auto view=[&](std::string name){
        for(int i=0;i<7;++i) frame(name,i);
        frame(name,7,true);
    };
    t.visit(w,1);view("ridge");
    auto low=[&](int x,int z,double yaw,double pitch){
        w={{x+.5,t.world().surface(x,z)+2.4,z+.5},yaw,pitch};
    };
    low(-74,-197,-.143,-.154);view("grass");
    low(-110,610,-.45,-.30);view("bed");
    low(-2,-15,.53,-.15);view("fault");
    low(373,-81,-1.42,-.28);view("rock");
    t.visit(w,6);view("high");
    t.visit(w,2);view("mouth");
    w.eye.z-=47;w.pitch=-.055;view("approach");
    t.visit(w,3);view("cave");
    t.visit(w,4);view("ore");
    t.excavate(w);t.excavate(w);view("cut");
    t.exact=true;view("cells");t.exact=false;
    t.visit(w,5);view("section");
    t.visit(w,1);
    Vec focus{-74.5,t.world().relief(-74.5,-197.5),-197.5};
    auto distance=[&](double metres){
        w.yaw=-.143;w.pitch=-.68;
        w.eye=focus-w.forward()*metres;
    };
    for(int metres:{1000,500,250,100,50,20,5,1}) {
        distance(metres);view("slope"+std::to_string(metres));
    }
    for(int i=0;i<=240;++i) {
        distance(2.+std::abs(i-120)*.6);
        frame("flight",i);
        if(i==40 || i==44 || i==48 || i==192 || i==196 || i==200) frame("edge"+std::to_string(i),i,true);
    }
}
