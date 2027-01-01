// Per-column stage, bed, signed transport and the bounds of actual
// falling receipts on each incident face. No visual copy owns liquid.
void publishWater(Game &g,Vulkan &renderer) {
    auto &t=*g.terrain;
    auto &water=*t.liquid();
    WaterView view(water);
    auto published=std::span(view.words).first(8*water.size());
    Vulkan::Write write{Terrain::maskStart+16,published};
    renderer.uploadWords({&write,1});
    g.profile.pending.upload+=published.size_bytes();
    t.waterDirty=false;
}
// The first received image can already contain excavations, including on
// reconnect or --resume. The horizon uses only the unedited recipe. Exact
// cuts arrive on local pages at both startup and world replacement.
static auto horizon(const Geology &land) {
    return Terrain::atlas(Geology(land.extent(),land.depth(),land.seed(),land.regionSeed(),land.organic(),land.layout()));
}
static size_t publishAtlas(Game &g,Vulkan &renderer,std::span<const uint32_t> atlas) {
    Vulkan::Write base{0,atlas};
    renderer.uploadWords({&base,1});
    if(!g.retainSun || !g.terrain->world().riverlands())return atlas.size_bytes();
    static_assert(forest::maxWords==12*1024*1024 && Terrain::stencilPage==3072 && Terrain::slots==256);
    auto start=Profiler::Clock::now();
    auto heights=SunBounds::build(atlas);
    Vulkan::Write sun{Terrain::mapWords+Terrain::tailWords+forest::maxWords,heights};
    renderer.uploadWords({&sun,1});
    std::cout<<"Sun bounds "<<heights.size()*4<<" bytes, "<<Profiler::elapsed(start)<<" ms"<<std::endl;
    return atlas.size_bytes()+heights.size()*4;
}
void drawTerrain(Game &g,Vulkan &renderer) {
    auto &t=*g.terrain;
    auto w=g.player;
    if(g.session && g.session->client.frame) {
        if(g.session->room.active)w=g.session->room.view(t);
        else w.eye=g.session->renderEye(t);
        if(g.session->comparing())return drawComparison(g,renderer,w);
    } else if(g.priorEye)w.eye=t.renderEye(*g.priorEye,w.eye,g.renderFraction);
    auto &land=t.world();
    if(g.atlasLayout!=land.layout() || g.atlasSeed!=land.regionSeed() || g.atlasOrganic!=land.organic()) {
        auto atlas=horizon(land);
        g.profile.pending.upload+=publishAtlas(g,renderer,atlas);
        g.atlasSeed=land.regionSeed();g.atlasOrganic=land.organic();
        g.atlasLayout=land.layout();
    }
    auto start=Profiler::Clock::now();
    auto changed=g.predictTerrain?t.prepareMoving(w.eye,g.terrainStream):t.prepare(w.eye);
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
    const auto projected=t.projectCorners(changed);
    if(!projected.empty()) {
        std::vector<Vulkan::Write> writes;
        for(size_t i=0;i<projected.size();) {
            auto first=projected[i++];
            while(i<projected.size() && projected[i]==projected[i-1]+1)++i;
            unsigned offset=first*Terrain::stencilPage;
            size_t count=(projected[i-1]+1-first)*Terrain::stencilPage;
            writes.push_back({Terrain::stencilStart+offset,std::span(t.stencil).subspan(offset,count)});
            g.profile.pending.upload+=count*4;
        }
        renderer.uploadWords(writes);
    }
    if(auto s=t.formation()) {
        cam.oxygenStrain=float(Terrain::strataStart);
        cam.hillX=float(s->layout().x.size());
        cam.hillY=float(s->layout().z.size());
        cam.hillSmoke=float(t.flatFacets);
        if(t.strataDirty) {
            auto count=s->layout().nodes.size()*9;
            records::valid(count<=Terrain::strataWords);
            t.publishedChart.resize(count);
            std::vector<Vulkan::Write> writes;
            packChartRegion(*s,t.editedKnot,t.publishedChart,[&](unsigned offset,auto words){
                writes.push_back({Terrain::strataStart+offset,words});
                g.profile.pending.upload+=words.size_bytes();
            });
            renderer.uploadWords(writes);
            t.strataDirty=false;
            t.editedKnot.reset();
        }
    }
    if(t.hasBasin()) {
        cam.hillZ=float(Terrain::districtStart)*(t.wallOpen()?-1.f:1.f);
        if(t.fullBasin || t.dirtyProfile || t.dirtyChips || t.dirtyBasin[0] || t.dirtyBasin[1]) {
            std::vector<Vulkan::Write> writes;
            packBasin(t,[&](unsigned offset,auto words){
                writes.push_back({Terrain::districtStart+offset,words});
                g.profile.pending.upload+=words.size_bytes();
            });
            renderer.uploadWords(writes);
            t.fullBasin=t.dirtyProfile=t.dirtyChips=false;
            t.dirtyBasin={};
        }
        t.retireDistantBasin(w.eye);
    }
    if(t.uplands) {
        auto &east=*t.uplands;
        static_assert(Terrain::uplandStart+Uplands::hollowStart+2048==Terrain::stencilStart);
        cam.highlight=east.connected()?3:east.fork()?2:1;
        std::vector<Vulkan::Write> writes;
        bool stationsChanged=false;
        east.publish([&](unsigned offset,auto data){
            if(offset<Uplands::edges && offset+data.size()>4)stationsChanged=true;
            writes.push_back({Terrain::uplandStart+offset,data});
            g.profile.pending.upload+=data.size_bytes();
        });
        static_assert(Uplands::crownStart+Uplands::crownWords==forest::libraryOffset);
        if(auto [first,levels]=east.publishCrown();!levels.empty()){
            writes.push_back({Terrain::mapWords+Terrain::tailWords+Uplands::crownStart+first,levels});
            g.profile.pending.upload+=levels.size_bytes();
        }
        if(!writes.empty())renderer.uploadWords(writes);
        if(auto stand=t.stand();stand && stand!=g.grove) {
            // Loading an older save can undo an edit even on the same seed.
            // Rebind by stand, including newly restored sparse cut records.
            g.grove=std::move(stand);
            g.logPacket.clear();
            g.litterView.clear();
            auto data=g.grove->publish();
            records::valid(data.size()<=(land.riverlands()?flora::start:Uplands::crownStart));
            for(auto &[key,cut]:t.timber.entries()) {
                auto kind=g.grove->trees.at(cut.index).species;
                data.at(g.grove->speciesWord(cut.index))=HarvestTool::tag(kind,cut);
            }
            for(auto &[id,source]:t.timber.foliage.sources())
                data.at(g.grove->speciesWord(source.index))|=source.waves<<24;
            if((t.timber.revision() || t.timber.foliage.persistent()) && !g.axe.selected)
                g.axe.resume(t,*g.grove,w);
            auto base=Terrain::mapWords+Terrain::tailWords;
            std::vector<Vulkan::Write> trees{{base,data}};
            if(!g.treeLibraryUploaded)trees.push_back({base+forest::libraryOffset,forest::library().words});
            unsigned seed=land.regionSeed();
            std::vector<forest::Word> canopy;
            if(land.riverlands()) {
                if(g.canopyBins) {
                    auto begin=Profiler::Clock::now();
                    canopy=forest::Canopy::build(data);
                    unsigned offset=forest::maxWords+(g.retainSun?SunBounds::count:0);
                    trees.push_back({base+offset,canopy});
                    std::cout<<"Canopy masks "<<canopy.size()*4<<" bytes, "<<Profiler::elapsed(begin)<<" ms"<<std::endl;
                }
                trees.push_back({base+flora::seedWord,{&seed,1}});
                records::valid(flora::models+flora::library().size()<=forest::logStart);
                trees.push_back({base+flora::models,flora::library()});
            }
            for(auto &write:trees)g.profile.pending.upload+=write.words.size_bytes();
            renderer.uploadWords(trees);
            g.treeLibraryUploaded=true;
            g.axe.pending.clear();
        } else if(!g.axe.pending.empty()) {
            writes.clear();
            for(auto &[offset,tag]:g.axe.pending)
                writes.push_back({Terrain::mapWords+Terrain::tailWords+offset,{&tag,1}});
            renderer.uploadWords(writes);
            g.profile.pending.upload+=writes.size()*sizeof(unsigned);
            g.axe.pending.clear();
        }
        if(land.riverlands()) {
            static_assert(flora::models<=forest::logStart && forest::logEnd<=Uplands::crownStart);
            writes.clear();
            static_assert(LitterView::end<=Uplands::crownStart);
            auto &f=t.timber.foliage;
            if(auto packet=g.litterView.update(f.clouds(),w.eye,w.forward(),f.seconds());!packet.empty()) {
                writes.push_back({Terrain::mapWords+Terrain::tailWords+LitterView::start,packet});
                g.profile.pending.upload+=packet.size_bytes();
            }
            for(auto log:g.logPacket.update(*g.grove,t.timber)) {
                writes.push_back({Terrain::mapWords+Terrain::tailWords+log.offset,log.words});
                g.profile.pending.upload+=log.words.size_bytes();
            }
            if(!writes.empty())renderer.uploadWords(writes);
            auto dirty=g.cover.update(t,w.eye,stationsChanged);
            writes.clear();
            for(size_t i=0;i<dirty.size();) {
                auto first=dirty[i++];
                while(i<dirty.size() && dirty[i]==dirty[i-1]+1)++i;
                auto offset=first*flora::pageWords;
                auto count=(dirty[i-1]+1-first)*flora::pageWords;
                writes.push_back({Terrain::mapWords+Terrain::tailWords+flora::start+offset,
                                  std::span(g.cover.packet).subspan(offset,count)});
                g.profile.pending.upload+=count*4;
            }
            if(!writes.empty())renderer.uploadWords(writes);
        }
        if(!Uplands::contains(w.eye,240))east.retire();
    }
    auto d=w.forward();
    cam.highlight|=Terrain::stencilStart<<2;
    for(int a=0;a<3;++a) {
        cam.eye[a]=float(w.eye[a]);
        cam.forward[a]=float(d[a]);
    }
    cam.time=float(t.floorY());
    bool local=t.waterView(w);
    bool tool=t.atWall(w.eye);
    auto hit=g.show?t.target(w):std::optional<Terrain::Target>{};
    bool chamber=t.chamberView(g.player.eye);
    auto wet=t.flood();
    auto cell=chamber?std::optional<Box>{}:t.aimedCell(w,hit);
    bool shaping=t.usingChisel(w,hit);
    auto chip=cell?t.basin()->preview(*cell,t.wedgeChisel):std::optional<StrataCell>{};
    if(chamber && t.section) {
        cam.fire[0]=float(t.sideSlice);
        cam.fire[1]=float(t.stage());
        cam.fire[2]=1.f;
        cam.burn=t.sideSlice?-.23f:-.60f;
    } else if(chip) {
        if(t.wedgeChisel)cam.lamp[2]=-1.f;
        for(int a=0;a<3;++a)cam.fire[a]=float(cell->lo[a]);
        cam.burn=-float(t.chiselSize());
    } else if(shaping && t.section) {
        cam.fire[0]=float(t.sideSlice);
        cam.burn=-float(t.chiselSize());
    }
    auto plan=tool?t.aimedCut(w,hit):std::optional<formations::BasinCut>{};
    if(plan) {
        cam.fire[0]=float(plan->offset());
        cam.fire[1]=1;
    }
    static const bool reference=std::getenv("SPATIAL_BASIN_REFERENCE")!=nullptr;
    if(t.lightingStudy || reference)cam.cough=t.lightingStudy?-float(t.lightingStudy):-4.f;
    cam.daylight=t.section?2.f:(local || t.exact)?1.f:0.f;
    cam.lowerExtinction=float(t.torch);
    cam.wind=float(g.style==Style::grid)+(land.riverlands()?(g.retainSun?24.f:8.f):0.f)+(land.organic()?2.f:0.f)+
             (t.uplands && t.uplands->profile()==Uplands::Recipe::wild?4.f:0.f);
    cam.rain=g.plantStudy?-float(g.plantStudy):float(g.show);
    cam.lit=float(t.diagnostic);
    if(wet && length(w.eye-formations::Chamber::inside)<48.) {
        // Both absolute levels are negative in this lab. The unclipped
        // spans stay valid across camera motion and HUD changes.
        cam.lamp[0]=float(wet->level(0));
        cam.lamp[1]=float(wet->level(1));
        if(chamber && t.section) {
            double q=wet->discharge();
            cam.fire[1]=q==0?0.f:float(std::copysign(1.+(wet->state().ticks%60)/60.,q));
            cam.fire[2]=0.f;
        }
    }
    if(local) {
        if(t.waterDirty)publishWater(g,renderer);
        cam.lamp[2]=1.f+float(std::fmod(t.liquid()->seconds(),3600.));
        auto s=t.liquid()->site();
        cam.fire[0]=float(s.x);cam.fire[1]=float(s.z);
        cam.fire[2]=float(s.width);cam.burn=float(s.depth);
    }
    if(!g.session && !t.liquid() && g.show && t.inspectRim(w)) {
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
    if(t.lantern && length(*t.lantern-w.eye)<47) {
        cam.upperExtinction=float(t.lantern->x);cam.boundary=float(t.lantern->y);
        cam.blend=float(t.lantern->z);cam.strain=8;
    }
    bool wind=t.atWind(w);
    std::array<preview::WindTrail,16> arrows{};
    unsigned samples=0;
    if(t.atGallery(w.eye) && !t.diagnostic) {
        // Show up to sixteen high-mass zones. A negative width selects
        // the tracer diagnostic on the existing wind observation buffer.
        auto &s=*t.gallery;
        cam.cough=float((s.clock()%216000)/60.);
        s.visitTracer([&](Vec p,double grams,int volume){
            if(grams<.001 || length(p-w.eye)>110)return;
            preview::WindTrail a{};
            for(int i=0;i<3;++i)a.centre[i]=float(p[i]);
            a.speed=float(grams);
            a.width=-float(std::clamp(.52*std::cbrt(double(volume)),.65,4.2));
            a.height=float(grams/volume);
            a.phase=float(p.x+p.z);
            for(auto &entry:arrows)if(a.speed>entry.speed)std::swap(a,entry);
            samples=std::min<unsigned>(samples+1,unsigned(arrows.size()));
        });
    }
    if(wind && t.streams && !t.diagnostic) {
        auto &field=*t.windField();
        cam.cough=float(std::fmod(field.seconds(),3600.));
        auto probe=[&](Vec p) {
            auto velocity=field.velocity(p);
            if(!velocity || length(*velocity)<.025 || samples==arrows.size())return;
            double speed=length(*velocity);
            auto &a=arrows[samples++];
            for(int i=0;i<3;++i) {
                a.centre[i]=float(p[i]);a.normal[i]=float((*velocity)[i]/speed);
            }
            a.speed=float(speed);
        };
        for(int y=43;y<=49;++y)probe({-255.5,y+.5,1269.5});
        for(int z:{1266,1269,1272})for(int x:{-258,-256,-254})
            probe({x+.5,double(land.surface(x,z))+1.5,z+.5});
    }
    if(t.eastern(w.eye))cam.lamp[0]=float(t.uplands->water().state().ticks%3600)/60.f;
    if(g.session)samples=g.session->surveyors(arrows,t);
    auto site=g.session?g.session->installation(renderer):nullptr;
    beginHud(renderer.draw(cam,{},{arrows.data(),samples},{1,0,0},{},{},site));
    if(g.worldMap) {
        drawSurveyMap(g);
        return;
    }
    if(!surveyPixels.empty())std::vector<uint32_t>().swap(surveyPixels);
    if(!g.show) return;
    constexpr auto sand=RGB(255,204,130),mint=RGB(141,237,212),cream=RGB(250,247,229);
    auto line=[&](int x,int y,COLORREF ink,const char *fmt,auto...args) {
        char s[144];
        std::snprintf(s,sizeof(s),fmt,args...);
        caption(x,y,s,ink);
    };
    if(g.session) {
        if(g.session->client.frame && !g.session->editing())comparisonLink(false);
        return g.session->hud(t,line);
    }
    const char *mode=t.section?"Section":t.follow?"Surface":"Flight";
    if(g.axe.selected && g.grove && land.riverlands() && !t.section && !t.diagnostic) {
        auto &stem=g.grove->trees.at(*g.axe.selected);
        g.axe.refresh(t,*g.grove);
        if(g.axe.nearby(w.eye,stem)) {
            auto cut=g.axe.cut;
            line(14,14,mint,"TIMBER    /    %s    /    %s",forest::names[stem.species],mode);
            if(g.axe.log)line(14,46,sand,"%s    %.3f m3 in log    %u sections left",
                g.axe.held?(g.axe.onLog?"On a log":"Caught on tree"):t.paused?"Paused":g.axe.settled?"Settled":"Falling",g.axe.remaining,g.axe.pieces);
            else line(14,46,sand,cut.stage==Harvest::stump?"Stump    /    %.3f m3 recovered":"From this stem    %.3f m3",cut.volume);
            line(679,14,cream,"Wood stock    %.3f m3",g.axe.stock);
            line(679,46,mint,"Test 4.0   Lee %.2f m/s",g.axe.lee);
            auto &f=t.timber.foliage;
            auto key=Harvest::id(land.regionSeed(),stem);
            if(f.persistent()) {
                line(14,80,cream,"Shed %u/%u    World  %u aloft    Ground %llu / %llu cells",
                     f.stage(key),LeafFall::limit(stem.species),f.flying(),
                     (unsigned long long)f.grounded(),(unsigned long long)f.released());
                line(679,80,mint,"Drift %s    Here %.2f m/s",f.wind().x>0?"+X":f.wind().x<0?"-X":"off",
                     length(f.breeze(t,*g.grove,w.eye)));
            }
            if(GetTickCount64()<g.until && *g.notice)caption(14,114,g.notice,sand);
            caption(14,438,"Ctrl+L  Shed    Ctrl+B  Wind    Ctrl+J  Find litter    Ctrl+K / Ctrl+Shift+K  Pines",cream);
            if(g.axe.held)caption(14,470,"Ctrl+;  Approach    Ctrl+X  Saw    Remove support to restart fall    P  Pause",sand);
            else if(g.axe.log)caption(14,470,t.paused?"P Resume     N Step    Ctrl+;  Approach log":
                g.axe.settled?"Ctrl+;  Approach log    Ctrl+X  Cut section    ;  Next stand":
                              "Tree falling    P  Pause    Ctrl+;  Watch fall",sand);
            else if(cut.stage==Harvest::stump)caption(14,470,"Timber recovered    ;  Next stand    Ctrl+;  Visit stump",sand);
            else line(14,470,sand,"Cut %u / %u    Ctrl+X  Chop low trunk     Ctrl+;  Approach     ;  Next stand",cut.stage,Harvest::stump);
            caption(14,502,"WASD Move    Q E Height    Drag / arrows Look    G Follow ground    Shift+; Detail",mint);
            caption(14,534,"F5 Save    F9 Load    F3 Stats    H Hide    Backtick Atlas    Home Vista    Esc Menu",cream);
            return;
        }
    }
    if(t.atGallery(w.eye)) {
        auto &s=*t.gallery;
        auto port=[&](int y,Terrain::Gallery::Port k,const char *key) {
            line(690,y,s.sealed(k)?sand:mint,"%s    %s    %+.2f m3/s",key,s.sealed(k)?"Shut":"Open",s.flux(k));
        };
        auto gas=s.inventory();
        line(14,14,mint,"SKYLIGHT HALL    /    %s    %.1f s",t.paused?"Paused":"Live",s.clock()/60.);
        line(14,46,cream,"Tracer  %.2f g    Out  %.2f g",gas.smoke,s.exported().smoke);
        line(14,78,sand,"Heat  %.2f kJ    Wind  %+.0f m/s",gas.joules*.001,s.wind());
        line(14,110,cream,"Blind branch    %s    %.2f g",s.isolated()?"Shut":"Open",s.blindContents().smoke);
        port(14,Terrain::Gallery::north,"B  North");
        port(46,Terrain::Gallery::south,"U  South");
        port(78,Terrain::Gallery::shaft,"Y  Shaft");
        if(GetTickCount64()<g.until && *g.notice)caption(14,168,g.notice,sand);
        caption(14,438,s.used()?"Cyan    Tracer samples     Positive flow leaves the cave":
            "F    Release 1 kg tracer + 100 kJ once    F5 before release to repeat",mint);
        caption(14,470,"B North    U South    Y Shaft    K Side branch    T Reverse    O +30 s    P Pause",cream);
        caption(14,502,"Shift 0 Return    , / . West tour    L Light    0 Crown spill    F5 Save    F9 Load",sand);
        caption(14,534,"WASD Move    Q E Height    Drag / arrows Look    H Hide    Esc Menu",mint);
        return;
    }
    if(t.eastern(w.eye)) {
        auto &east=*t.uplands;
        if(east.profile()==Uplands::Recipe::wild)caption(14,405,land.riverlands()?
            "; Trees   Shift+; Detail   Ctrl+; Approach   Ctrl+X Chop    ' Landmarks    0 Spill   Shift+0 Cave air":
            "; Trees   Shift+; Detail   ' Landmarks   0 Spill   Shift+0 Cave air",mint);
        if(!t.atFork(w.eye) && !east.atHollow(w.eye) && !east.atCrown(w.eye))line(14,14,mint,"EAST    /    %s    /    %s",east.land().regionName(w.eye.x,w.eye.z),mode);
        line(14,46,cream,"X %.1f   Y %.1f   Z %.1f m",w.eye.x,w.eye.y,w.eye.z);
        if(east.atCrown(w.eye)) {
            auto &s=*east.crown;
            line(14,14,mint,"CROWN SPILL   /   %s    %s",t.paused?"Paused":"Live",s.feeding?"Spring on":"Spring off");
            line(14,78,cream,"Reserve %.1f    Released %.1f m3",s.reserve(),std::max(0.,s.supply-s.reserve()));
            line(14,110,sand,"Pass %.2f m    %s    Kit %.0f m3",s.point(s.pass).y,
                s.placed()?"Raised":s.excavated()?"Cut":"Original",s.stock().volume);
            line(690,14,cream,"Pocket %.2f    Below %.2f m3",s.around(s.receiver),s.around(s.downstream));
            line(690,46,mint,"Wet facets %d    Pages %d",s.wetCount(),s.wetPages());
            line(690,78,sand,"Gross seam flow %.2f m3",s.gross());
            caption(14,438,"F Spring    K Recover    O +30 s    P Pause    B Raise / return    U Cut / return",mint);
            caption(14,470,"0 Return to saddle    C Section    F5 Save    F9 Load",sand);
        } else if(east.atHollow(w.eye)) {
            auto &s=*east.hollow;
            line(14,14,mint,"REED HOLLOW   /   %s    %s",t.paused?"Paused":"Live",s.feeding?"Spring on":"Spring off");
            line(14,78,cream,"Reserve %.1f    In hollow %.1f m3",s.reserve(),std::max(0.,s.supply-s.reserve()));
            line(690,14,mint,"%u sinks    Source %d",unsigned(s.sinks.size()),s.source);
            if(!s.outlets.empty())line(690,46,cream,"To %d   Pass %.3f m",s.receiver(),s.outlets.front().level/16.);
            line(690,78,sand,"Cut %.1f m3    Plan %.0f m3",east.stock().volume,4.*s.trench.size());
            if(s.partitioned()) {
                line(14,110,mint,"Wet regions %d / 16    Triangles %d",s.resident(),s.wetCount());
                if(s.last.edges)line(690,110,mint,"Across seams %.2f L / step",s.last.acrossKg);
            }
            caption(14,438,"F Spring    K Recover    O +120 s    P Pause    B Cut pass    U Restore pass",mint);
            caption(14,470,"X Grade    R Undo    ~ Tab to drainage map    C Section    F5 Save    F9 Load",sand);
        } else if(t.atFork(w.eye) && east.connected()) {
#include "delta_view.inl"
        } else if(t.atFork(w.eye)) {
            auto &q=*east.fork();
            auto &s=q.state();
            line(14,14,mint,"DRY FORK    /    %s    /    %s",mode,t.paused?"Paused":"Live");
            line(14,78,sand,"Feed   %s     Gate   %s     Branch   %s",
                 s.feed>0?"Upper":s.feed<0?"Lower":"Off",s.closed?"Closed":"Open",s.branch?"Open":"Off");
            line(14,110,cream,"Gate  %+.2f     Exit  %.2f     Side  %.2f m3/s",s.flux,s.outflow,s.diversion);
            line(694,14,cream,"Supply   %.1f m3",s.supply.kg*.001);
            line(694,46,mint,"In transit   %.1f m3",q.stored()*.001);
            line(694,78,cream,"Exit   %.1f m3",s.exit.kg*.001);
            line(694,110,sand,"Side   %.1f m3",s.side.kg*.001);
            if(t.ledger) {
                constexpr unsigned row=Uplands::Fork::gate-1;
                line(14,146,mint,"Gate depth   %.2f m    Speed  %+.2f m/s",
                     std::max(0.,q.level(row)-q.bottom(row)),q.velocity(row));
                line(694,146,mint,"Water time  %.1f s",s.ticks/60.);
            }
            caption(14,438,"F Upper feed   T Stop   R Lower feed   X Gate   V Branch   K Recover   Space Views",cream);
            caption(14,470,"P Pause    N Step    O +5 s    I Flow    C Section    F5 Save    F9 Load",sand);
        } else if(t.tarns(w.eye)) {
            auto &q=east.water();
            auto &s=q.state();
            line(14,78,sand,"Pass  %.2f m    %u / %u cuts    %s",q.sill(),s.cuts,q.cutLimit,
                 t.paused?"Paused":q.asleep()?"Settled":"Live");
            line(14,110,mint,"To east  %+.3f m3/s    Wet  %.2f m2",q.discharge(),q.area());
            for(unsigned i=0;i<3;++i)
                line(694,14+32*i,cream,"%s    %.2f m    %.1f m3",i==0?"West":i==1?"East":"Pond",
                     q.level(i),s.pools[i].kg/1000.);
            line(694,110,sand,"Stock  %.1f t    Tank  %.0f m3",q.soilKg()/1000.,s.reserve.kg/1000.);
            if(t.ledger) {
                line(14,146,cream,"Net  %+.3f m3    Displaced  %.3f m3",(s.forward-s.reverse)/1000.,s.displaced/1000.);
                line(694,146,mint,"Water time  %.1f s",s.ticks/60.);
            }
            caption(14,438,"X  Lower pass    R  Return soil    P  Pause    N  Step    I  Balance    C  Slice",cream);
            caption(14,470,"F / T  West + / -    U / Y  East + / -    [ ]  Pond - / +    F5 Save    F9 Load",mint);
        } else {
            line(696,14,cream,"Grade    %u cuts    %.1f m3",east.count(),east.stock().volume);
            if(hit)line(696,46,sand,"%s    %.2f m",Geology::name(hit->kind),hit->metres);
            caption(14,470,"X Grade ground    R Undo    C Section    B Inspect    F5 Save    F9 Load",sand);
        }
        if(GetTickCount64()<g.until && *g.notice)caption(14,184,g.notice,sand);
        if(east.hollow)caption(14,502,"~ Atlas    J Reed Hollow    Shift PgUp West    PgUp East    Tab Tarns    Space Dry Fork",cream);
        else if(east.connected())caption(14,502,"~ Map    Shift PgUp West    PgUp East    Tab Tarns    Space Dry Fork    , / . Tour    PgDn Chamber",cream);
        else if(east.fork())caption(14,502,"PgUp East    Tab Tarns    Space Dry Fork    , / . Tour    PgDn Chamber    Home Vista",cream);
        else caption(14,502,"PgUp  Eastern ranges    Tab  High Tarns    , / .  Tour    PgDn Chamber    Home Vista",cream);
        caption(14,534,"WASD Fly   Q E Height   Drag / arrows Look   Shift Fast   G Follow   H Hide   Esc Menu",mint);
        return;
    }
    if(chamber) {
        if(wet) {
            auto &s=wet->state();
            auto &port=wet->opening();
            auto floor=formations::Chamber::room.lo.y;
            double a=wet->level(0),b=wet->level(1);
            line(14,14,mint,"WATER    /    %s    %.1f s    /    %s",t.paused?"Paused":wet->asleep()?"Settled":"Live",
                 s.ticks/60.,t.wedgeChisel?"Wedge":"Box");
            line(14,46,cream,"Room    %.1f / %.1f L    %.3f m",s.pools[0].kg,wet->limitKg(0),a-floor);
            line(14,78,cream,"Shaft     %.1f / %.1f L    %.3f m",s.pools[1].kg,wet->limitKg(1),b-floor);
            line(616,14,sand,"Tank  %.1f L    Displaced  %.2f L",s.reserve.kg,s.displaced);
            line(616,46,mint,"To shaft    %+.2f L/s    Net    %+.1f L",1000*wet->discharge(),s.forward-s.reverse);
            if(std::isfinite(port.sill()))
                line(616,78,cream,"Sill    %.3f m    Wet    %.5f m2",port.sill()-floor,port.area(std::max(a,b)));
            else caption(616,78,"Wall sealed",cream);
            if(GetTickCount64()<g.until && *g.notice)caption(14,110,g.notice,sand);
            caption(14,438,"F  Add 5000 L    [ ]  Room -/+ 250 L    U  Shaft +375 L    K  Recover    P  Pause    N  Step",mint);
            caption(14,470,"X  Cut    Y  Wedge / box    O  Lower outlet    R  Undo    T  Slice    C  3D    F5 Save    F9 Load    H Hide",cream);
            return;
        }
        t.survey->update(*t.basin(),t.stage());
        auto &r=t.survey->reading;
        line(14,14,sand,"RED BASIN    /    Chamber    /    %s",t.section?(t.sideSlice?"Aperture":"Shaft section"):"Inside");
        line(676,14,sand,"Dry test    /    Pinned %s",t.wedgeChisel?"wedge":"box");
        if(r) {
            line(14,46,cream,"Room  %.3f m3    Wall void  %.1f L    Opening  %.3f m2",r->room,r->channel*1000,r->area);
            line(676,46,cream,"Depth  %.5g m    Fits  %.0f L",t.depthSteps/16.,r->capacity*1000);
            if(r->path.connected)
                line(14,78,mint,"Shaft connected    Sill  %.3f m    %s",r->path.spill-formations::Chamber::room.lo.y,
                     t.stage()>r->path.spill?"Above sill":"At or below sill");
            else caption(14,78,"No path to shaft",mint);
            line(676,78,mint,"Below level    %.5f m2",r->below);
        } else caption(14,46,"Survey unavailable    Check room and shaft",cream);
        if(GetTickCount64()<g.until)caption(14,110,g.notice,sand);
        caption(14,438,"F  Fill 5000 L    U  Fill shaft    X  Cut wall    Y  Wedge / box    R  Undo    [ ]  Test depth",mint);
        caption(14,470,"T  Shaft / aperture    C  Section / 3D    Del  Outcrop    F5 Save    F9 Load    H Hide    Home Vista",cream);
        return;
    }
    bool localStock=t.localStock(w,hit);
    bool gorge=t.formation() && (localStock || t.touring(w.eye));
    bool basin=t.basinTour(w.eye) && !t.touring(w.eye);
    int side=t.localRegion(w,hit);
    line(14,14,mint,"TERRAIN    /    4 km    /    %s    %s",mode,t.section?"":basin?(t.flatFacets?"Basin facets":"Red Basin"):gorge?(t.flatFacets?"GEO2 facets":"GEO2"):local?"Wet cells":t.exact?(land.riverlands()?"Parcel edges":"Cells"):"Relief");
    line(14,46,cream,"X  %.1f    Y  %.1f    Z  %.1f m",w.eye.x,w.eye.y,w.eye.z);
    if(shaping) {
        auto q=Strata::total(t.basin()->chips());
        if(q.volume<.001)line(705,14,sand,"Chips    %.3f mL    %.3f g",q.volume*1e6,q.mass*1000);
        else line(705,14,sand,"Chips    %.3f L    %.3f kg",q.volume*1000,q.mass);
        line(705,46,mint,"Cuts %zu    /    Pieces %zu",t.basin()->scars().size(),t.basin()->supportCount());
    } else if(side>=0) {
        auto &s=t.basin()->regions[side];
        auto q=Strata::total(s.stock());
        line(705,14,sand,"Region %c    %.3f m3    %.1f kg",'A'+side,q.volume,q.mass);
        if(hit)line(705,46,mint,"%s    %.2f m    /    %zu cuts",Geology::name(hit->kind),hit->metres,s.cuts().size());
    } else if(localStock) {
        auto stock=Strata::total(t.formation()->stock());
        line(705,14,sand,"Gorge stock    %.3f m3    %.1f kg",stock.volume,stock.mass);
        if(hit)line(705,46,mint,"%s    %.2f m    /    %zu cuts",Geology::name(hit->kind),hit->metres,t.formation()->cuts().size());
        else caption(705,46,"Gorge    /    64 x 64 m",cream);
    } else {
        line(705,14,sand,"Stock    %zu m3    %.2f t",land.count(),land.inventory().mass/1000);
        if(hit)
            line(705,46,mint,"%s    %.1f m    /    %zu in stock",Geology::name(hit->kind),hit->metres,land.count(hit->kind));
        else line(705,46,cream,"128 x 128 m    /    %zu tiles fresh",changed.size());
    }
    if(GetTickCount64()<g.until) caption(14,82,g.notice,sand);
    else if(tool) {
        auto p=plan.value_or(t.tool());
        line(14,82,sand,"%s    %.2f x %.2f m    Sill %.2f m    Grade %+.0f%%    Z %+.3f m",
             p.round?"Rounded":"Bevel",p.width*.25,p.height*.25,p.sill(),p.grade()*100,p.offset());
    }
    if(cam.lamp[1]>0 && !t.diagnostic) {
        auto &b=*t.terrace;
        if(b.result==Terrace::Result::closed)
            line(14,115,mint,"Dry basin    Capacity %zu m3    Lip %d m    7 then X to cut rim",b.interior.size(),b.floor+1);
        else if(b.result==Terrace::Result::lower)
            line(14,115,sand,"Dry basin    Open path to lower ground    %zu cells    R Return last cut",b.path.size());
        else caption(14,115,"Dry basin    Incomplete or complex enclosure",cream);
    }
    constexpr const char *views[]={"Shaded","Unlit","Normals","Cover / slope","Occlusion","Direct sun","LOD weights","Pixel footprint","Cell difference","Near material"};
    bool twin=t.atLakes(w);
    bool ridge=t.atReach(w);
    if(basin) {
        if(shaping) {
            auto &site=*t.basin();
            double mm=t.chiselSize()*1000;
            const char *mode=t.wedgeChisel?(t.centeredChisel?"Wedge centered":"Wedge grid"):
                                           (t.centeredChisel?"Box centered":"Box grid");
            if(chip) {
                auto q=Strata::total(chip->ledger);
                if(q.volume<.001)line(14,115,mint,"%s  %.7g mm    New rock    %.3f mL    %.3f g",mode,mm,q.volume*1e6,q.mass*1000);
                else line(14,115,mint,"%s  %.7g mm    New rock    %.3f L    %.3f kg",mode,mm,q.volume*1000,q.mass);
            } else if(t.section)line(14,115,mint,"%s section    %.7g mm    [ ] Zoom",t.sideSlice?"Side":"Front",mm);
            else line(14,115,sand,"%s  %.7g mm    %s",mode,mm,!cell?"Aim at the sculpted outcrop":
                      !site.overlapping()?"Earlier survey    Overlapping cut":
                      !formations::Outcrop::valid(*cell,true)?"Tool crosses the rim":
                      t.wedgeChisel?"No new rock in wedge    Y Box":"No new rock");
            if(t.ledger) {
                auto &stock=site.chips();
                auto last=site.lastReceipt();
                unsigned row=146;
                // Use independent units for the next, last and cumulative
                // amounts so a fine chip stays legible beside a large cut.
                auto volume=[](double v) {
                    char s[36];
                    if(v<.001)std::snprintf(s,sizeof(s),"%.3f mL",v*1e6);
                    else std::snprintf(s,sizeof(s),"%.3f L",v*1000);
                    return std::string(s);
                };
                for(unsigned i=1;i<stock.size();++i) {
                    auto selected=chip?chip->ledger[i].volume:0.;
                    if(selected<=0 && stock[i].volume<=0)continue;
                    if(t.section)line(14,row,cream,"%s    Last %s    Total %s",Geology::name(Rock(i)),
                        volume(last[i].volume).c_str(),volume(stock[i].volume).c_str());
                    else line(14,row,cream,"%s    Next %s    Last %s    Total %s",Geology::name(Rock(i)),
                        volume(selected).c_str(),volume(last[i].volume).c_str(),volume(stock[i].volume).c_str());
                    row+=31;
                }
            }
        } else if(w.eye.x>=-87 && w.eye.x<=-75 && w.eye.z>=632 && w.eye.z<=652 &&
           (w.eye.x< -79 || t.landmark<41 || t.landmark>44)) {
            constexpr const char *poses[]={"Wall foot    X Cut","East corner","Rear saddle","Overview"};
            auto kind=t.basin()->joined()?"Joined":"Original";
            if(t.section || t.landmark<45 || t.landmark>48)
                line(14,115,mint,"Twin towers    %s    Ins    Tour tower",kind);
            else line(14,115,mint,"Twin towers    %s    %s    Ins  %u/4",kind,poses[t.landmark-45],t.landmark-44);
        } else if(w.eye.x>=-79 && w.eye.x<=-52 && w.eye.z>=635 && w.eye.z<=658) {
            constexpr const char *poses[]={"Up the fracture","Down the fracture","West lip    X Cut","Overview"};
            auto kind=t.basin()->fitted()?"Aligned":"Original";
            if(t.section || t.landmark<41 || t.landmark>44)
                line(14,115,mint,"East mesa    %s    End    Tour fractures",kind);
            else line(14,115,mint,"East mesa    %s    %s    End  %u/4",kind,poses[t.landmark-41],t.landmark-40);
        } else if(t.atHollow(w.eye)) {
            auto p=t.hollowMeasure();
            if(p)line(14,115,mint,"Dry hollow   %.4f m3 to spill   Rim Y %.3f m    X Cut    R Restore",p->volume,p->spill);
            else caption(14,115,"No supported depression at the marker",sand);
        } else {
            auto receipt=t.basin()->receipt();
            line(14,115,mint,"Upper crossing   %s    Wall stock   %.2f m3    %.2f t",
                t.basin()->open()?"Open":"Blocked",receipt.volume,receipt.mass/1000);
        }
        if(t.ledger && !shaping)for(unsigned i=0;i<2;++i) {
            auto q=Strata::total(t.basin()->regions[i].stock());
            line(14,146+31*i,cream,"Region %c    %.4f m3    %.1f kg    %.1f kJ",'A'+i,q.volume,q.mass,q.energy/1000);
        }
        if(t.ledger && !shaping && t.basin()->open() && !t.atHollow(w.eye)) {
            auto stock=t.basin()->stock();
            line(14,208,sand,"Wall m3    Sandstone %.2f    Limestone %.2f    Shale %.2f",
                stock[unsigned(Rock::sandstone)].volume,stock[unsigned(Rock::limestone)].volume,
                stock[unsigned(Rock::shale)].volume);
            auto &p=t.basin()->passage;
            line(14,239,mint,"Opening %.3f m2    Low lip %.3f m    Below 1 m %.3f m3",
                 p.cutArea(),p.spillHeight(),p.cutVolumeBelow(1.));
        }
    } else if(wind) {
        auto &field=*t.windField();
        auto goal=field.wind(),drive=field.driving();
        line(14,115,mint,"%s %.1f s    Target X %+.1f Z %+.1f    Wind X %+.2f Z %+.2f m/s",
             t.paused?"Paused":"Air",field.seconds(),goal.x,goal.z,drive.x,drive.z);
        line(14,146,cream,"Roof %s   Up %+.2f m3/s   Chamber %.2f m/s",
             land.parcel(-256,47,1269)?"open":"intact",field.flux(1,terrain_air_site::vent),
             length(field.velocity(terrain_air_site::inside).value_or(Vec{})));
        if(auto v=field.velocity(w.eye))line(14,177,sand,"At eye %.2f m/s    X %+.2f   Y %+.2f   Z %+.2f",length(*v),v->x,v->y,v->z);
        if(t.ledger) line(14,208,mint,"Geology %llu   Air cells %zu    Max residual %.2g",
              (unsigned long long)field.revision(),field.work().cells,field.work().imbalance);
    } else if(t.liquid() && t.liquid()->site().reach) {
        auto &water=*t.liquid();
        auto b=water.balance();
        // A shallow film can still discharge litres per second below
        // the precision of the ordinary cubic-metre readout.
        auto measure=[](double cubic,bool rate=false) {
            std::array<char,32> text{};
            double magnitude=std::abs(cubic);
            if(magnitude>=.1)
                std::snprintf(text.data(),text.size(),rate?"%+.2f m3/s":"%.2f m3",cubic);
            else if(magnitude>=.0000005)
                std::snprintf(text.data(),text.size(),rate?"%+.3g L/s":"%.3g L",cubic*1000);
            else // Below half a millilitre, including numerical traces on an advancing front.
                std::snprintf(text.data(),text.size(),"%s",rate?"0 L/s":"0 L");
            return text;
        };
        line(14,115,mint,"%s %.1f s   Upper %s   Lower %s   West %s",
            t.paused?"Paused":"Ridge",water.seconds(),measure(b.source/1000).data(),
            measure(b.receiver/1000).data(),measure(b.overflow/1000).data());
        line(14,146,cream,"Out %s   Lower %s   West %s",measure(b.netOutM3s,true).data(),
            measure(b.intoReceiverM3s,true).data(),measure(b.intoOverflowM3s,true).data());
        if(t.ledger) {
            line(14,177,cream,"Reach %.1f kg   In flight %.1f kg",b.reach,b.flight);
            line(14,208,cream,"Supply %.1f kg   Export %.1f kg",b.supply,b.collected);
            line(14,239,mint,"Balance  %+.2g kg    %+.2g J",b.kgError,b.jouleError);
        }
    } else if(t.liquid() && t.liquid()->site().receiver) {
        auto &water=*t.liquid();
        auto b=water.balance();
        double q=b.intoReceiverM3s;
        line(14,115,mint,"%s  %.1f s   North %.2f m3   South %.2f m3",t.paused?"Paused":"Pools",water.seconds(),b.source/1000,b.receiver/1000);
        line(14,146,cream,"%s   %.3f m3/s    In flight %.1f kg",std::abs(q)<.0005?"Across divide":q>0?"To south":"To north",std::abs(q),b.flight);
        if(t.ledger) {
            line(14,177,cream,"Cuts %.1f kg   Reserve %.1f kg",b.outlet+b.reach+b.lower,b.supply);
            line(14,208,cream,"Poured %.1f kg    Withdrawn %.1f",b.filled,b.withdrawn);
            line(14,239,mint,"Balance  %+.2g kg    %+.2g J",b.kgError,b.jouleError);
        }
    } else if(auto water=t.liquid()) {
        auto b=water->balance();
        line(14,115,mint,"%s  %.2f s    Pool %.2f m3    Out %+.3f m3/s",t.paused?"Paused":"Water",water->seconds(),b.source/1000,b.netOutM3s);
        if(t.ledger) {
            line(14,146,cream,"Outlet %.1f kg    Shelf %.1f    Falling %.2f",b.outlet,b.reach,b.flight);
            line(14,177,cream,"Lower %.1f kg    Collector %.1f    Supply %.1f",b.lower,b.collected,b.supply);
            line(14,208,cream,"Poured %.1f kg    Withdrawn %.1f",b.filled,b.withdrawn);
            line(14,239,mint,"Balance  %+.2g kg    %+.2g J",b.kgError,b.jouleError);
        }
    } else if(twin)caption(14,115,"Twin pools    F Fill north    U Fill south    X Dig at crosshair",cream);
    if(ridge) {
        caption(14,438,"Z Ridge   K Falls   O Sill   F Fill upper   Space Cut reach   Tab Dam / reopen   V Bypass",sand);
        caption(14,470,"U Fill lower    Y Drain lower    [ ] Upper - / + 3 m3    T Recover    I Balance    P Pause    N Step",mint);
    } else if(twin) {
        caption(14,438,"J Main cut    V Bypass    O Landing    X Dig    R Return last cut    7 Hillside basin",sand);
        caption(14,470,"F North   [ ] - / + 3 m3   U South   Y -3 m3   T Recover   I Balance   P Pause   N Step",mint);
    } else if(!tool && !wind && !t.section && (t.liquid() || t.inspectRim(w)))
        caption(14,405,"F Fill    [ ] - / + 3 m3    T Recover all    P Pause    N Step    I Balance    Ctrl 0 Downstream",sand);
    if(tool && !t.wallOpen())
        caption(14,405,"Aim to shift    [ ] Width    - + Height    T Sill    Y Shape    X Cut",cream);
    else if(!t.section && !ridge && !twin && (!t.liquid() || wind || tool))
        line(14,405,cream,"L Inspect %s    F1 Place light    Backspace Remove    World light %s",
            !t.torch?"off":t.torch==1?"low":"high",t.lantern?"on":"off");
    if(!land.riverlands() && land.regionSeed() && w.eye.x< -500 && !ridge) {
        auto region=land.territory(w.eye.x,w.eye.z);
        line(14,438,mint,"WEST    /    %s    Seed %u    ~ Map     , / . Tour     PgUp East",region.name,land.regionSeed());
        caption(14,470,"M Cells    P Pause    N Step    B Inspect surface",sand);
    } else if(wind) {
        caption(14,438,"F7 Ridge    F8 Roof    F11 Inside    X Open    R Return    I Stats    P Pause    N Step",mint);
        caption(14,470,"Comma Reverse    Period Turn    Minus Speed    / Arrows    M Cells    1 Vista",sand);
    } else if(basin) {
        caption(14,438,shaping?(t.section?"C  Return    Del  Outcrop views    [ ] Zoom    R Restore    I Stock    Ctrl Slow":
                "Del  Outcrop views    [ ] Size    X Carve    R Restore    I Stock    Ctrl Slow    M Facets"):
                "Del Outcrop   Ins Tower   End Mesa   Tab Wall   Enter , Hollow   X Cut   R Restore   I Stock",mint);
        if(shaping && t.basin()->overlapping())
            caption(14,470,t.section?"T  Switch side / front    C Return to tool":
                    t.basin()->wedges()?"V  Terrain sizes    Y  Box / wedge    T  Grid / centered    C  Slice last cut    H  Hide":
                    "T  Grid / centered    X Cut new rock    C Slice last cut    H Hide",sand);
        else line(14,470,sand,"Comma / period  Tour    9 Stone gates    B Inspect    %s",views[t.diagnostic]);
    } else if(gorge) {
        line(14,438,mint,"9 Stone gates    Comma / period  Tour    M Facets    B Inspect    %s",views[t.diagnostic]);
        caption(14,470,t.basin()?"Enter Red Basin    2 Cave mouth    X Cut    R Return    C Slice":
                "1 Vista    2 Cave mouth    Shift 9 Lake    X Cut    R Return    C Slice",sand);
    } else if(land.riverlands() && !twin && !ridge && !t.section) {
        auto r=spatial::Riverlands{land.regionSeed()}.at(w.eye.x,w.eye.z);
        line(14,438,mint,"RIVERLANDS    /    %s    /    Seed %u    /    Backtick  Atlas",
             spatial::Riverlands::labels[r.area].name,land.regionSeed());
        caption(14,470,"; Trees   Shift+; Detail   Ctrl+; Approach   Ctrl+X Chop    ' Landmarks    0 Spill   Shift+0 Cave air",sand);
    } else if(!twin && !ridge) {
        if(!t.section) line(14,438,mint,"Enter Canyon   Del Outcrop   Ins Tower   End Mesa   Z Ridge   J Pools   7 Basin   9 Gates   B %s",views[t.diagnostic]);
        caption(14,470,"1 Vista    2 Cave    3 Chamber    4 Vein    5 Section    PgUp East    PgDn Dig chamber    L Lamp",sand);
    }
    caption(14,502,t.section?"A D  Across    Q E  Height    W S  Slice depth    Shift  Fast    1 - 4  Return to 3D":
            "WASD Fly    Q E Height    Drag / arrows Look    Shift Fast    G Follow ground    X Dig    R Replace    M Geometry",mint);
    caption(14,534,"C Section    F5 Save    F9 Load    F6 Rock    F7 Wind    F3 Stats    H Hide    Home Vista    Esc Menu",cream);
}
