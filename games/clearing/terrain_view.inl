void drawTerrain(Game &g,Vulkan &renderer) {
    auto &t=*g.terrain;
    auto &w=g.player;
    auto &land=t.world();
    auto start=Profiler::Clock::now();
    auto changed=t.prepare(w.eye);
    if(!changed.empty()) {
        std::vector<Vulkan::Write> writes;
        for(auto id:changed) writes.push_back({Terrain::mapWords+id*Terrain::pageWords,t.page(id).words});
        renderer.uploadWords(writes);
        g.profile.pending.upload+=changed.size()*Terrain::pageWords*4;
        std::cout<<"Terrain pages "<<changed.size()<<" bytes "<<changed.size()*Terrain::pageWords*4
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
    caption(14,470,"1 Vista    2 Cave mouth    3 Chamber    4 Vein    5 Section    6 High view    M Cells    L Lamp",sand);
    caption(14,502,t.section?"A D  Across    Q E  Height    W S  Slice depth    Shift  Fast    1 - 4  Return to 3D":
            "WASD Fly    Q E Height    Drag / arrows Look    Shift Fast    G Follow ground    X Dig    R Replace",mint);
    caption(14,534,"C Local section    F5 Save    F9 Load    F3 Stats    H Hide    Home Vista    Esc Exit",cream);
}
