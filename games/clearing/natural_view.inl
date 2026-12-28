void drawNatural(Game &g,Vulkan &renderer) {
    auto &lab=*g.valley;
    if(g.dirty) {
        // Retain terrain and its forest until an accepted edit changes the bed.
        // Replace only the moving surface, float and markers on ordinary ticks.
        if(g.valleyUploaded!=lab.terrainKey()) {
            auto forest=lab.woodland(g.style);
            g.frame.geometry=lab.terrain(g.style);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry,&forest);
            g.valleyUploaded=lab.terrainKey();
        }
        g.profile.pending.upload+=renderer.uploadPart(lab.surface(g.show));
        g.dirty=false;
    }
    auto f=g.player.forward();
    auto view=lab.view(g.gearView);
    auto eye=lab.project(view.focus-f*g.distance);
    preview::Camera camera{};
    camera.daylight=.97f;
    // The valley uses the preview ripple. In the flume, moving highlights
    // should stop or reverse with the measured current.
    camera.time=lab.tank()?float(lab.tank()->rig.seconds()):lab.reach()?0.f:float(lab.body().water.seconds());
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
    if(auto *tank=lab.tank()) {
        const auto &w=tank->rig;
        auto state=w.grounded()?"On bed":w.resting()?"Afloat":w.speed()>.005?"Rising":
            w.speed()<-.005?(w.draft()>0?"Sinking":"Falling"):"Free";
        line(14,14,gold,"FLOAT   /   %s   %s",view.name,phase);
        line(14,44,ivory,"%.1f s    Water %.2f m3",w.seconds(),w.m3());
        line(354,14,mint,"Level %.3f m    %s",w.level(),state);
        line(354,44,ivory,"Draft %.3f m    %+.2f m/s",w.draft(),w.speed());
        line(694,14,gold,"Iron %u/%u    Total %.1f kg",tank->ballast(),FloatTank::maxBallast,w.kg());
        line(694,44,ivory,"Displaced %.4f m3",w.displacedM3());
        if(lab.arrows()) {
            line(14,74,ivory,"Spilled %.3f m3",w.spillM3());
            line(354,74,mint,"Lift %.2f kN",w.liftN()*.001);
            line(694,74,gold,"Weight %.2f kN",w.kg()*w.gravity*.001);
        }
        if(GetTickCount64()<g.until) caption(14,lab.arrows()?106:76,g.notice,gold);
        caption(14,472,"D Dip    B Add iron    X Remove iron    A Fill 4 m3    R Drain 4 m3    F Forces",mint);
        caption(14,503,"1 Tank   2 Profile   3 Deck   4 Gauge   5 Plan   6 New channel   7 New valley   W S Zoom",gold);
        caption(14,534,"P Run / pause    . Step    T Slow    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
        return;
    }
    if(auto *reach=lab.reach()) {
        const auto &w=reach->water;
        constexpr unsigned mid=Reach::length/2;
        double q=w.discharge(mid),head=w.level(mid)-w.level(mid+1);
        bool uphill=std::abs(q)>.01 && std::abs(head)>.0001 && q*head<0.;
        line(14,14,gold,"CHANNEL   /   %s   %s",view.name,phase);
        line(14,44,ivory,"%.1f s    Total %.2f m3",w.seconds(),w.m3());
        line(354,14,mint,"19 m    Flow %+.3f m3/s",q);
        line(354,44,uphill?gold:ivory,"Fall %+.3f m    %s",head,
             uphill?"Uphill":std::abs(q)<.01?"Quiet":q>0?"To tail":"To inlet");
        line(694,14,gold,"Gate %s    %+.2f kN",reach->closed()?"closed":"open",w.gateForce()*.001);
        line(694,44,ivory,"Depth %.2f  |  %.2f m",w.depth(Reach::gate-1),w.depth(Reach::gate));
        if(lab.arrows()) {
            line(14,74,mint,"Momentum %+.2f kN s",w.momentum()*.001);
            line(354,74,mint,"Speed %+.2f m/s   %.1f C",w.velocity(mid),w.temperature(mid));
            line(694,74,mint,"Gate flow %+.3f m3/s",w.discharge(Reach::gate-1));
        }
        if(GetTickCount64()<g.until) caption(14,lab.arrows()?106:76,g.notice,gold);
        caption(14,472,"A Warm pulse    B Cold tailwater    R Drain tail    D Gate    F Flow arrows",mint);
        caption(14,503,"1 Flume   2 Profile   3 Inlet   4 Gate   5 Tail   6 New valley   7 Float tank   W S Zoom",gold);
        caption(14,534,"P Run / pause    . Step    T Slow    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
        return;
    }
    const auto &v=lab.body();
    const auto &water=v.water;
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
    caption(14,503,"1 Valley   2 Map   3 Falls   4 Dam   5 Bypass   6 New channel   7 Float tank   W S Zoom",gold);
    caption(14,534,"P Run / pause    . Step    T Slow    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
}
