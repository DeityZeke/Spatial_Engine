// Use the spatial index's preorder and skip links. Only the render copy
// narrows to local float vertices. Water levels never rebuild the stone.
void drawRockSite(Game &g,Vulkan &renderer) {
    static_assert(Terrain::mapWords+Terrain::tailWords-Terrain::wetRockStart>=
                  10*(examples::RockSite::maxWater+2));
    auto &site=*g.terrain->limestone;
    auto &w=g.rockCamera;
    auto begin=Profiler::Clock::now();
    std::vector<uint32_t> out;
    auto point=[&](Vec p){
        for(int k=0;k<3;++k)out.push_back(std::bit_cast<uint32_t>(float(p[k])));
    };
    auto triangle=[&](const examples::RockSite::Facet &f){
        auto [a,b,c]=f.triangle;
        point(a);point(b);point(c);
        out.push_back(f.rgb);
    };
    auto publish=[&](unsigned start,unsigned end) {
        if(out.size()>end-start)throw std::length_error("rock view buffer");
        if(out.empty())return;
        Vulkan::Write write{start,out};
        renderer.uploadWords({&write,1});
        g.profile.pending.upload+=out.size()*4;
        out.clear();
    };
    if(g.stoneDirty) {
        std::vector<Box> boxes;
        for(const auto &item:site.scene().items)boxes.push_back(item.bounds());
        const bounds_detail::BoundsIndex tree(boxes);
        g.stoneNodes=unsigned(tree.nodes.size());
        out.reserve(9*g.stoneNodes+10*tree.slots.size());
        for(const auto &node:tree.nodes) {
            point(node.bounds.lo);point(node.bounds.hi);
            out.push_back(unsigned(node.end));out.push_back(unsigned(node.begin));out.push_back(unsigned(node.count));
        }
        for(auto slot:tree.slots)triangle(site.surface()[slot]);
        publish(Terrain::rockStart,Terrain::wetRockStart);
        g.stoneDirty=false;
    }
    auto wet=site.waterSurface();
    for(auto &f:wet)triangle(f);
    // Direct exchange has no in-flight store. Show the instantaneous
    // outgoing sheet down the receiver wall, anchored to the V and pool.
    if(site.discharge()>0 && site.tailLevel()<site.sill()) {
        double y=site.level(),land=site.tailLevel();
        double a=(y-site.sill())/(1-site.sill());
        double b=.65*a;
        Vec u{-a,y,1},v{a,y,1},s{-b,land,1.18},t{b,land,1.18};
        triangle({{u,s,t},0x56b6b0});triangle({{u,t,v},0x56b6b0});
    }
    auto wetCount=out.size()/10;
    publish(Terrain::wetRockStart,Terrain::mapWords+Terrain::tailWords);
    preview::Camera cam{};
    auto dir=w.forward();
    for(int a=0;a<3;++a) {
        cam.eye[a]=float(w.eye[a]);
        cam.forward[a]=float(dir[a]);
    }
    cam.daylight=3;
    cam.fire[0]=Terrain::rockStart;
    cam.fire[1]=float(g.stoneNodes);
    cam.fire[2]=Terrain::wetRockStart;
    cam.burn=float(wetCount);
    cam.time=float(site.discharge());
    g.profile.pending.edit+=Profiler::elapsed(begin);
    beginHud(renderer.draw(cam,{},{}));
    if(!g.show)return;
    constexpr auto sand=RGB(255,204,130),mint=RGB(141,237,212),cream=RGB(250,247,229);
    auto line=[&](int y,COLORREF ink,const char *fmt,auto...args){
        char s[150];
        std::snprintf(s,sizeof(s),fmt,args...);
        caption(14,y,s,ink);
    };
    line(14,mint,"LIMESTONE    /    %s    /    %s    Sill %.2f m",g.terrain->limestonePaused?"Paused":"Live",
        site.cut()?"V notch":"Intact",site.sill());
    line(46,cream,"Bowl %.3f m    Tail %.3f m    To tail %+.2f L/s",site.level(),site.tailLevel(),site.discharge()*1000);
    line(78,sand,"Stock %.2f m3   %.0f kg    Water %.1f + %.1f L",site.stock().volume,site.stock().mass,site.water().kg,site.tail().kg);
    if(GetTickCount64()<g.until)caption(14,112,g.notice,cream);
    caption(14,470,"1 Arch    2 Notch    3 Pools    Drag / arrows Look    X Cut lip    R Return    P Pause    N Step",mint);
    caption(14,502,"Home Reset    U Reset with high tail    F5 Save pools    F9 Load pools    F6 Back to survey",sand);
    caption(14,534,"F3 Stats    H Hide    F12 Capture    Esc Menu",cream);
}
