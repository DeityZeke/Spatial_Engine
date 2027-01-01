void drawGeography(Game &g,Vulkan &renderer) {
    auto &lab=*g.geography;
    lab.publish();
    auto &image=lab.frame;
    if(!image.writes.empty()) {
        std::vector<Vulkan::Write> updates;
        for(auto [first,n]:image.writes) {
            updates.push_back({first+1,std::span(image.words).subspan(first,n)});
            g.profile.pending.upload+=4*n;
        }
        if(image.rebuild)renderer.publishWords({image.words.size(),true,updates,{},{}},[]{});
        else renderer.uploadWords(updates);
    }
    auto &s=lab.recipe();
    using Recipe=Geography::Recipe;
    bool fin=s.family==Recipe::fin;
    preview::Camera cam{};
    auto eye=s.toChart(g.player.eye),d=s.direction(g.player.forward());
    Vec light=s.direction({-.76,.51,-.23});
    light=light*(1/length(light));
    for(int i=0;i<3;++i) {
        cam.eye[i]=float(eye[i]);cam.forward[i]=float(d[i]);cam.lamp[i]=float(light[i]);
    }
    cam.time=float(s.family);
    cam.daylight=float(lab.section);
    cam.lowerExtinction=float(lab.slice);
    cam.wind=float(lab.zoom);
    cam.rain=float(g.show);
    cam.lit=float(lab.diagnostic);
    bool aligned=s.mode==Geography::Mode::aligned;
    cam.fire[0]=aligned?1.f:float(std::cos(s.radians()));
    cam.fire[1]=aligned?0.f:float(std::sin(s.radians()));
    cam.fire[2]=aligned?0.f:float(s.offset());
    if(s.inspector() && s.shape.diagonal) {
        cam.fire[0]=0.f;cam.fire[1]=-1.f;
    }
    beginHud(renderer.draw(cam,{},{}));
    if(!g.show)return;
    constexpr auto sand=RGB(255,204,130),mint=RGB(141,237,212),cream=RGB(250,247,229);
    auto line=[&](int x,int y,COLORREF ink,const char *fmt,auto...args) {
        char s[148];
        std::snprintf(s,sizeof(s),fmt,args...);caption(x,y,s,ink);
    };
    constexpr const char *family[]{"Fin ridge","Crescent dunes","Rolling meadow","Split mesa","Alpine arete",
                                   "Single","Neighbours","Twin outcrops"};
    constexpr const char *mode[]{"1 m grid","Refined grid","Aligned planes","Joined slopes"};
    constexpr const char *layers[]{"Lit","Materials","Face normals","Shading normals","Triangles","Flat lit"};
    auto dip=s.worldDip();
    if(s.inspector()) {
        constexpr const char *curves[]{"Linear","Recess","Bulge"};
        auto shape=s.shape;
        line(14,14,mint,"SHAPES   /   %s    %u x %u    /    %s   /   %u bands",family[s.family],
             s.width(),s.width(),curves[shape.curve],shape.bands);
        if(s.family==Recipe::terraces)
            line(14,46,cream,"3 rises    Diagonal %s     %g m each     Dip %u",shape.diagonal?"10-01":"00-11",shape.side(),s.tilt);
        else line(14,46,cream,"Mask %u    Diagonal %s     %g m each     Dip %u",shape.mask,shape.diagonal?"10-01":"00-11",shape.side(),s.tilt);
        if(s.family!=Recipe::terraces)
            line(14,142,cream,"Corners  00 %u   10 %u   01 %u   11 %u",shape.mask&1,(shape.mask>>1)&1,
                 (shape.mask>>2)&1,(shape.mask>>3)&1);
        if(shape.scale==2)line(14,110,mint,"Initial profile volume    %.3f L",lab.profileVolume*1000);
        else line(14,110,mint,"Initial profile volume    %.4f m3",lab.profileVolume);
    } else {
        line(14,14,mint,"GEOGRAPHY   /   %s    %u   /   %s",family[s.family],s.seed+1,mode[unsigned(s.mode)]);
        if(fin)line(14,46,cream,"%+.0f deg    Offset %.2f m    Dip X %+.2f%%    Z %+.2f%%",
                   s.radians()*180/std::numbers::pi,s.offset(),dip.x*100,dip.z*100);
        else line(14,46,cream,"48 x 48 m    Dip X %+.2f%%    Z %+.2f%%",dip.x*100,dip.z*100);
    }
    if(GetTickCount64()<g.until)caption(14,78,g.notice,sand);
    else if(lab.section && s.inspector())line(14,78,sand,"Section at %+.3f m    Q / E Slide    Z Zoom    Grid %g m",
                                              lab.slice,s.shape.side()*(lab.zoom?.25:1.));
    else if(lab.section)line(14,78,sand,"Section at %+.2f m    Q / E Slide    Z Zoom    Grid %u m",lab.slice,lab.zoom?1:5);
    else if(auto hit=lab.pick(g.player)) {
        auto nx=lab.tiles()[0]->layout().x.size();
        bool shared=hit->side?hit->knot<nx:hit->knot+nx>=lab.tiles()[0]->layout().nodes.size();
        line(14,78,sand,"%s    %.2f m    Cut %s    %s",Geology::name(hit->material),hit->metres,
             shared?"A + B":hit->side?"B":"A",layers[lab.diagnostic]);
    }
    if(fin && s.seed==0)
        line(14,110,mint,"Crest  %.3f to %.3f m    Range %.3f m",lab.minCrest,lab.maxCrest,lab.maxCrest-lab.minCrest);
    if(!g.profile.active) {
        auto stock=lab.ledger(true);
        auto all=Strata::total(stock);
        bool small=s.inspector() && s.shape.scale==2;
        line(700,14,sand,small?"%u %s    %.2f mL    %.2f g":"%u %s    %.4f m3    %.1f kg",
             lab.edits(),lab.edits()==1?"cut":"cuts",all.volume*(small?1.e6:1.),all.mass*(small?1000.:1.));
        line(700,46,cream,"%u x %u knots    GPU %.2f ms",image.words[0],image.words[1],lab.gpuMs);
        if(lab.inventory) {
            auto held=lab.ledger(false);
            caption(700,78,small?"Rock    In place m3    Stock mL":"Rock m3         In place       Stock",mint);
            int y=110;
            for(unsigned j=1;j<held.size();++j)if(held[j].volume || stock[j].volume) {
                line(700,y,cream,"%-11s  %8.2f    %7.4f",Geology::name(Rock(j)),held[j].volume,stock[j].volume*(small?1.e6:1.));
                y+=28;
            }
            line(700,y,mint,small?"A %.3f mL    B %.3f mL":"A %.4f m3    B %.4f m3",
                 Strata::total(lab.tiles()[0]->stock()).volume*(small?1.e6:1.),
                 Strata::total(lab.tiles()[1]->stock()).volume*(small?1.e6:1.));
            line(700,y+30,sand,"Build %.2f   Pack %.2f   Edit %.2f ms",lab.generationMs,lab.packMs,lab.editMs);
        }
    }
    if(s.inspector()) {
        caption(14,452,"1-5 Terrain   6 Single   7 Neighbours   8 Outcrops     , / . Mask   F Diagonal   Tab Bend   N Bands   O Size",mint);
        caption(14,482,"V View   End Detail   B Inspect   T Dip   C Section   J Aim at join   X Cut   R Undo   I Stock",cream);
    } else {
        caption(14,452,"1 Ridge   2 Dunes   3 Meadow   4 Mesa   5 Arete   6-8 Shapes   N Seed   Tab Grid   T Dip   B Inspect   C Section",mint);
        if(fin)caption(14,482,"F Mirror test    , / . Rotate    O Offset    V View    J Aim at join    X Cut    R Undo    I Stock",cream);
        else if(s.family>=Recipe::mesa)caption(14,482,"End Close up    V View    J Aim at join    X Cut    R Undo    I Stock    Home Overview",cream);
        else caption(14,482,"V View     J Aim at join     X Cut     R Undo     I Stock     Home Overview",cream);
    }
    caption(14,512,"WASD Fly    Q / E Height    Drag / arrows Look    F5 Save    F9 Load    F3 Stats    H Hide    Esc Menu",sand);
}
