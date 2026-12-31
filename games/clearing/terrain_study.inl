// Trace the fixed sill face across direct transport, launch, landing and
// the point where per-packet 8-bit truncation used to hide the entire fall.
void fallsStudy(Game &g,Display &display,Vulkan &renderer,const std::filesystem::path &dir) {
    auto &t=*g.terrain;
    auto &eye=g.player;
    bool grid=g.style==Style::grid;
    auto folder=dir/(grid?"falls-grid":"falls-mesh");
    std::filesystem::create_directories(folder);
    std::ofstream out(folder/"face.csv");
    out.exceptions(std::ios::failbit|std::ios::badbit);
    out<<"tick,lip_m,landing_m,lip_pz,landing_pz,q_m3s,packets,flight_L,depart_L,land_L,old_strength,strength,lo_cm,hi_cm,observed\n";
    g.show=false;
    t.visit(eye,14);
    t.pump(19000);
    t.earthworks(eye,reach::Plan::channel);
    t.visit(eye,16);
    constexpr auto a=reach::index(-881,17),b=reach::index(-881,18);
    double previous=0;
    for(int tick=1;tick<=9000;++tick) {
        if(tick==241 || tick==1761)t.earthworks(eye,reach::Plan::barrier);
        t.advance();
        if(tick==300) {
            auto bytes=t.checkpoint(eye);
            t=Terrain::restore(bytes,eye);
            records::valid(bytes==t.checkpoint(eye));
        }
        const auto &w=*t.liquid();
        double q=0,litres=0,depart=0;
        unsigned count=0,old=0;
        for(auto f:w.flows()) {
            if(f.from==a && f.to==b)q=f.m3s;
            if(f.from==b && f.to==a)q=-f.m3s;
        }
        for(auto f:w.flights())if(f.from==a && f.to==b) {
            ++count;
            old=std::min(255u,old+unsigned(f.m3*15000));
            litres+=1000*f.m3;
            if(!f.age)depart+=1000*f.m3;
        }
        auto word=WaterView(w).curtain(a,b,w.site().width);
        bool sample=(tick<=60 || (tick>490 && tick<560) || (tick>=8400 && tick<=8470))
                     && tick%(grid?2:3)==0;
        bool photo=tick==90 || tick==526 || tick==527 || tick==600 || tick==1670 || tick==8460;
        out<<tick<<','<<w.level(a)<<','<<w.level(b)<<','<<w.momentum(a).z<<','<<w.momentum(b).z<<','
           <<q<<','<<count<<','<<litres<<','<<depart<<','<<previous+depart-litres<<','<<old<<','
           <<(word>>24)<<','<<(word&4095)<<','<<((word>>12)&4095)<<','<<(sample||photo)<<'\n';
        previous=litres;
        if(!sample && !photo)continue;
        MSG msg;
        while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) {
            if(msg.message==WM_QUIT)throw std::runtime_error("Fall study interrupted");
            if(msg.message==WM_PAINT || msg.message==WM_SIZE)DispatchMessage(&msg);
        }
        g.capture=photo;
        display.draw(g,renderer);
        renderer.retire();
        if(photo) {
            display.save(folder/(std::to_string(tick)+".ppm"));
            std::memset(display.data,0,width*height*4);
            if(!old && (word>>24)) {
                // Replay this face's old zero-opacity result with the
                // current shader and identical time, camera and inventory.
                uint32_t hidden=0;
                Vulkan::Write prior{Terrain::maskStart+16+8*b+4+WaterView::face(a,b,w.site().width)%4,{&hidden,1}};
                renderer.uploadWords({&prior,1});
                g.capture=true;
                display.draw(g,renderer);
                renderer.retire();
                display.save(folder/("hidden-"+std::to_string(tick)+".ppm"));
                std::memset(display.data,0,width*height*4);
                t.waterDirty=true;
            }
        }
    }
    g.capture=false;
}


// Render the same physical history with different observer schedules.
// Camera-only state and the view cache never enter the comparison.
void waterStudy(Game &g,Display &display,Vulkan &renderer,const std::filesystem::path &dir,bool twins,bool ridge) {
    auto &t=*g.terrain;
    auto &w=g.player;
    Terrain reference;
    Walker origin;
    const bool grid=g.style==Style::grid;
    auto folder=dir/(ridge?(grid?"ridge-grid":"ridge-mesh"):twins?(grid?"pools-grid":"pools-mesh"):(grid?"water-grid":"water-mesh"));
    std::filesystem::create_directories(folder);
    std::ofstream log(folder/"water.csv");
    log.exceptions(std::ios::failbit|std::ios::badbit);
    log<<"tick,view,water_check,pool_kg,falling_kg,";
    if(ridge)log<<"reach_kg,lower_kg,west_kg,out_m3s,lower_m3s,west_m3s,";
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
        if(ridge)log<<b.reach<<','<<b.receiver<<','<<b.overflow<<','<<b.netOutM3s<<','<<b.intoReceiverM3s<<','<<b.intoOverflowM3s<<',';
        if(twins)log<<b.receiver<<','<<b.intoReceiverM3s;
        else log<<b.collected;
        log<<','<<g.profile.pending.upload<<','<<stats.computeMs<<','<<duration<<','<<renderer.allocatedBytes()<<'\n';
    };
    if(ridge) {
        g.show=false;
        auto both=[&](auto action){action(t,w);action(reference,origin);};
        both([](Terrain &s,Walker &p) {
            s.visit(p,14);
            s.pump(19000);
            records::valid(s.liquid() && s.liquid()->balance().source==19000);
        });
        unsigned view=14;
        auto look=[&](unsigned i){view=i;t.visit(w,i);};
        draw(0,view,"filled");
        auto work=[&](reach::Plan plan){
            both([&](Terrain &s,Walker &p){
                if(!s.atReach(p))s.visit(p,14);
                auto prior=s.world().revision();
                s.earthworks(p,plan);
                records::valid(s.world().revision()!=prior);
            });
        };
        work(reach::Plan::channel);
        for(int tick=1;tick<=1440;++tick) {
            t.advance();reference.advance();
            if(tick==90) {
                records::valid(t.liquid()->balance().flight>0);
                look(16);
                auto bytes=t.checkpoint(w);
                t.pump(0);
                t=Terrain::restore(bytes,w);
                records::valid(t.checkpoint(w)==bytes);
                draw(tick,view,"fall");
            }
            if(tick==120)look(14);
            if(tick==240){draw(tick,view,"open");work(reach::Plan::barrier);}
            if(tick==330)draw(tick,view,"closed");
            if(tick==360)work(reach::Plan::barrier);
            if(tick==420)look(6);
            if(tick==540)look(14);
            if(tick==960){look(15);draw(tick,view,"overflow");}
            if(tick==1170) {
                auto target=t.target(w);
                records::valid(t.liquid()->balance().overflow>0 && target && target->cell==reach::sill);
                both([](Terrain &s,Walker &p){s.visit(p,15);s.excavate(p);});
                records::valid(t.world().parcel(-882,45,25)!=nullptr);
            }
            if(tick==1200)draw(tick,view,"notch");
            if(tick==1260) {
                both([](Terrain &s,Walker &p){s.replace(p);});
                records::valid(!t.world().parcel(-882,45,25));
                look(14);work(reach::Plan::bypass);
            }
            if(tick==1440)draw(tick,view,"bypass");
            if(tick%(grid?6:9)==0)draw(tick,view);
        }
        return;
    }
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
    // Repeat a fixed patch at several ranges with the normal lens. The
    // control suppresses intermediate and far vegetation on the same seed.
    if(t.world().riverlands() && std::getenv("SPATIAL_FIELD_STUDY")) {
        for(int key:{'G','E','T','F','S','O'}) {
            g.riverTour(key);
            const char *site=key=='G'?"prairie":key=='E'?"flowers":key=='T'?"marsh":
                             key=='F'?"understory":key=='S'?"steppe":"overhead";
            for(int k:{0,4}) {
                g.plantStudy=k;
                view(std::string(site)+(k?"-near":""));
            }
        }
        for(auto site:{"meadow","grassland"}) {
            if(std::string_view(site)=="meadow")g.riverTour('E');
            else g.surveyFlight(1551.5,1764.5,1.6,-1.1,-.25);
            auto aim=w.eye-Vec{0,1.3,0};
            w.pitch=-.56;
            for(int distance:{10,18,24,36,48,80,160,320}) {
                w.eye=aim-w.forward()*double(distance);
                for(int k:{0,4}) {
                    g.plantStudy=k;
                    view(std::string(site)+std::to_string(distance)+(k?"-near":""));
                }
            }
        }
        g.plantStudy=0;
        return;
    }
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
    // Exercise the actual atlas labels and navigation outside the timed flight.
    if(t.world().regionSeed()) {
        g.terrainKey(VK_OEM_3);
        unsigned layers=t.world().riverlands()?8:t.uplands->divided()?7:t.world().organic()?6:3;
        unsigned first=t.world().riverlands()?7:0;
        for(unsigned i=0;i<layers;++i) {
            if(!g.worldMap || g.mapLayer!=(first+i)%layers)throw std::runtime_error("Atlas layer unavailable");
            frame("atlas"+std::to_string(g.mapLayer+1),0,true);
            g.terrainKey(VK_TAB);
        }
        g.terrainKey(VK_OEM_3);
        if(g.worldMap || g.mapLayer!=first)throw std::runtime_error("Atlas failed to wrap or close");
    }
    if(g.grove)for(unsigned i=0;i<forest::reed;++i) {
        auto kind=forest::Species(i);
        g.biomePose=i;
        if(g.grove->focus[i]<0)continue;
        g.terrainKey(VK_OEM_1);
        view(forest::names[i]);
        for(bool crown:{false,true}) {
            t.visitScenic(w,g.grove->inspect(kind,crown),.5);
            view(std::string(forest::names[i])+(crown?"-spray":"-bark"));
        }
    }
    if(t.world().riverlands()) {
        auto stop=[&](int key,const char *name) {
            g.terrainKey(VK_OEM_3);
            g.terrainKey(key);
            if(g.worldMap)throw std::runtime_error("Missing habitat on regional map");
            view(name);
        };
        stop('G',"prairie");stop('T',"marsh");stop('F',"understory");
        stop('E',"flowers");stop('S',"steppe");
        g.surveyFlight(1551.5,1764.5,1.6,-1.1,-.25);
        view("east-grass");
        // Matched full-dispatch measurements. Repeat in reverse order to
        // reduce ordering bias. Controls affect observation only.
        auto sample=[&](std::string site){
            constexpr const char *mode[]={"full","no-herbs","no-tree-shadows","no-tree-view"};
            for(int i=0;i<8;++i) {
                g.plantStudy=i<4?i:7-i;
                for(int j=0;j<6;++j)frame(site+"-"+mode[g.plantStudy],j+(i>=4?6:0));
            }
        };
        g.riverTour('G');sample("plain");
        g.riverTour('F');sample("roots");
        g.riverTour('O');sample("overhead");
        if(g.grove && g.grove->focus[forest::oak]>=0) {
            auto aim=g.grove->inspect(forest::oak,true);
            t.visitScenic(w,aim,.5);sample("fork");
        }
    }
}
