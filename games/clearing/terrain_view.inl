void drawTerrain(Game &g,Vulkan &renderer) {
    auto &t=*g.terrain;
    auto &w=g.player;
    auto &land=t.world();
    auto start=Profiler::Clock::now();
    auto changed=t.prepare(w.eye);
    if(!changed.empty()) {
        std::vector<Vulkan::Write> writes;
        size_t bytes=0;
        for(auto id:changed) t.page(id).ranges([&](unsigned offset,auto words){
            writes.push_back({Terrain::mapWords+id*Terrain::pageWords+offset,words});
            bytes+=words.size_bytes();
        });
        renderer.uploadWords(writes);
        g.profile.pending.upload+=bytes;
        std::cout<<"Terrain pages "<<changed.size()<<" bytes "<<bytes
                 <<" prepare+publish_ms "<<Profiler::elapsed(start)<<'\n';
    }
    preview::Camera cam{};
    auto d=w.forward();
    for(int a=0;a<3;++a) {
        cam.eye[a]=float(w.eye[a]);
        cam.forward[a]=float(d[a]);
    }
    cam.time=float(t.floorY());
    cam.daylight=t.section?2.f:t.exact?1.f:0.f;
    cam.lowerExtinction=float(t.torch);
    cam.wind=float(g.style==Style::grid);
    cam.rain=float(g.show);
    cam.lit=float(t.diagnostic);
    if(g.show && t.inspectRim(w)) {
        if(!t.terrace || t.terrace->revision!=land.revision()) {
            t.terrace=Terrace::inspect(land,-211,-16);
            std::array<uint32_t,16> mask{};
            auto mark=[&](int x,int z){
                int i=x+215,j=z+23;
                if(i>=0 && i<16 && j>=0 && j<16) mask[j]|=1u<<i;
            };
            for(auto box:t.terrace->interior) mark(int(box.lo.x),int(box.lo.z));
            for(auto [x,z]:t.terrace->path) mark(x,z);
            Vulkan::Write write{Terrain::maskStart,mask};
            renderer.uploadWords({&write,1});
            g.profile.pending.upload+=sizeof(mask);
        }
        cam.lamp[0]=float(t.terrace->floor);
        cam.lamp[1]=t.terrace->result==Terrace::Result::closed?1.f:2.f;
    }
    beginHud(renderer.draw(cam,{},{}));
    if(!g.show) return;
    constexpr auto sand=RGB(255,204,130),mint=RGB(141,237,212),cream=RGB(250,247,229);
    auto line=[&](int x,int y,COLORREF ink,const char *fmt,auto...args) {
        char s[144];
        std::snprintf(s,sizeof(s),fmt,args...);
        caption(x,y,s,ink);
    };
    const char *mode=t.section?"Section":t.follow?"Surface":"Flight";
    line(14,14,mint,"TERRAIN    /    4 km    /    %s    %s",mode,t.section?"":t.exact?"Cells":"Relief");
    line(14,46,cream,"X  %.1f    Y  %.1f    Z  %.1f m",w.eye.x,w.eye.y,w.eye.z);
    line(705,14,sand,"Stock    %zu m3    %.2f t",land.count(),land.inventory().mass/1000);
    if(auto hit=t.target(w))
        line(705,46,mint,"%s    %.1f m    /    %zu in stock",Geology::name(hit->kind),hit->metres,land.count(hit->kind));
    else line(705,46,cream,"128 x 128 m    /    %zu tiles fresh",changed.size());
    if(GetTickCount64()<g.until) caption(14,82,g.notice,sand);
    if(cam.lamp[1]>0 && !t.diagnostic) {
        auto &b=*t.terrace;
        if(b.result==Terrace::Result::closed)
            line(14,115,mint,"Dry basin    Capacity %zu m3    Lip %d m    X Cut rim",b.interior.size(),b.floor+1);
        else if(b.result==Terrace::Result::lower)
            line(14,115,sand,"Dry basin    Open path to lower ground    %zu cells    R Return",b.path.size());
        else caption(14,115,"Dry basin    Incomplete or complex enclosure",cream);
    }
    constexpr const char *views[]={"Shaded","Unlit","Normals","Cover / slope","Occlusion","Direct sun","LOD weights","Pixel footprint","Cell difference","Near material"};
    if(!t.section) line(14,438,mint,"7 Dry basin    8 Hillside    9 Lake bed    B Inspect    %s",views[t.diagnostic]);
    caption(14,470,"1 Vista    2 Cave mouth    3 Chamber    4 Vein    5 Section    6 High view    M Cells    L Lamp",sand);
    caption(14,502,t.section?"A D  Across    Q E  Height    W S  Slice depth    Shift  Fast    1 - 4  Return to 3D":
            "WASD Fly    Q E Height    Drag / arrows Look    Shift Fast    G Follow ground    X Dig    R Replace",mint);
    caption(14,534,"C Local section    F5 Save    F9 Load    F3 Stats    H Hide    Home Vista    Esc Exit",cream);
}
