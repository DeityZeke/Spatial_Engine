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
