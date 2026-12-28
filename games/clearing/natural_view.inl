void drawNatural(Game &g,Vulkan &renderer) {
    auto &lab=*g.valley;
    if(g.dirty) {
        // Retain terrain and its forest until an accepted edit changes the bed.
        // Replace just the water surfaces and stream geometry on ordinary ticks.
        if(g.valleyUploaded!=lab.terrainKey()) {
            auto forest=lab.woodland(g.style);
            g.frame.geometry=lab.terrain(g.style);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry,&forest);
            g.valleyUploaded=lab.terrainKey();
        }
        g.profile.pending.upload+=renderer.uploadPart(lab.surface(g.show));
        g.dirty=false;
    }
    const auto &v=lab.body();
    const auto &water=v.water;
    auto f=g.player.forward();
    auto view=lab.view(g.gearView);
    auto eye=lab.project(view.focus-f*g.distance);
    preview::Camera camera{};
    camera.daylight=.97f;
    camera.time=float(water.seconds());
    for(int i=0;i<3;++i) {
        camera.forward[i]=float(f[i]);
        camera.eye[i]=float(eye[i]);
    }
    beginHud(renderer.draw(camera,{},{}));
    if(!g.show) return;
    constexpr auto mint=RGB(144,241,213),ivory=RGB(250,244,225),gold=RGB(255,197,111);
    auto line=[&](int x,int y,COLORREF color,const char *fmt,auto...args) {
        char text[128];
        std::snprintf(text,sizeof(text),fmt,args...);
        caption(x,y,text,color,316);
    };
    auto phase=g.paused?"Paused":lab.resting()?"Settled":g.contactSlow?"Slow":"Live";
    line(14,14,gold,"WATER   /   %s    %s",view.name,phase);
    line(14,44,ivory,"%.1f s    Total %.2f m3",water.seconds(),water.m3());
    line(354,14,mint,"Upper %.2f m    Lower %.2f m",water.level(Valley::source),water.level(Valley::lake));
    line(354,44,ivory,"Depth %.2f m       %.2f m",water.depth(Valley::source),water.depth(Valley::lake));
    line(694,14,gold,"Dam %s    Bypass %s",v.dammed()?"up":"down",v.diverted()?"open":"closed");
    line(694,44,ivory,"Outlet %s   Ledge %s",v.excavated()?"cut":"intact",v.raised()?"raised":"low");
    if(lab.arrows()) {
        double leaving=0;
        for(auto flux:water.flows())
            if(flux.from==Valley::outlet) leaving+=flux.m3s;
        line(14,74,mint,"Wet %u    In flight %.3f m3",water.wet(),water.transitM3());
        line(354,74,mint,"Main outflow %.3f m3/s",leaving);
        line(694,74,mint,"Added %.1f    Taken %.1f m3",water.addedM3(),water.removedM3());
    }
    if(GetTickCount64()<g.until) caption(14,lab.arrows()?106:76,g.notice,gold);
    caption(14,472,"A Add    R Remove    D Dam    B Bypass    E Cut outlet    L Landing ledge    F Flow",mint);
    caption(14,503,"1 Valley    2 Map    3 Falls    4 Dam    5 Bypass    V Cycle    Drag Orbit    W S Zoom",gold);
    caption(14,534,"P Run / pause    . Step    T Slow    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
}
