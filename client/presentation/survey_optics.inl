// VIEW-08/09. Advance the ordinary cabin at a surveyed origin. Take its
// stationary checkpoint into the clearing renderer's camera-relative frame.
void surveyOptics(Game &g,Display &display,Vulkan &renderer,
                  const std::filesystem::path &input,const std::filesystem::path &root) {
    auto check=[](bool ok) {
        if(!ok)throw std::runtime_error("survey optics comparison");
    };
    Walker eye;
    auto bytes=save::read(input);
    auto t=Terrain::restore(bytes,eye);
    check(t.basin()!=nullptr);
    auto column=t.basin()->regions[0].column(-87,640);
    check(bool(column));
    Vec p{-87,column->height(),640};
    check(t.materialAt(p+Vec{0,.01,0})==Rock::air && Geology::solid(t.materialAt(p-Vec{0,.01,0})));
    std::filesystem::create_directories(root);
    g.show=false;
    g.paused=true;
    auto advance=[&](World &w,int ticks) {
        auto view=build(g.style,w);
        Shelter site{w,view.air,p};
        for(int i=0;i<ticks;i++)tickShelters(std::span(&site,1),World::step);
    };
    auto record=[&](const World &w,Walker observer,std::string name){
        auto saved=w.saveCabin(p);
        g.world=World::loadCabin(saved,observer.eye,g.style);
        g.player=observer;
        g.dirty=true;
        display.draw(g,renderer);
        display.save(root/(name+".ppm"));
        check(g.world.saveCabin()==saved && w.saveCabin(p)==saved);
        auto data=static_cast<unsigned char *>(display.data);
        return std::vector<unsigned char>(data,data+width*height*4);
    };
    World forge;
    forge.stove.emplace(true);
    for(int i=0;i<3;i++)check(forge.refuel());
    forge.apply(Action::window);forge.apply(Action::door);forge.apply(Action::fire);
    advance(forge,12600);
    auto &h=*forge.stove;
    auto glow=h.emission(2);
    forge.apply(Action::fire);
    h.move(1,3);
    check(!forge.burning && glow.x>1 && h.emission(2)==glow);
    World hot=World::loadCabin(forge.saveCabin(p),{},g.style,p);
    advance(forge,7200);
    check(h.emission(2).x<glow.x && h.temperature(2)<hot.stove->temperature(2));
    std::cout<<"iron "<<hot.stove->temperature(2)<<" -> "<<h.temperature(2)<<" C\n";
    int index=0;
    for(auto observer:{g.forgeView,Walker{{1.05,1.13,3.06},-.70,-.84}}) {
        std::string label=std::to_string(++index);
        auto warm=record(hot,observer,"iron"+label);
        auto cool=record(forge,observer,"cool"+label);
        unsigned lostRed=0;
        for(size_t i=2;i<warm.size();i+=4)
            lostRed+=warm[i]>cool[i]+50 && warm[i]>warm[i-1]+60;
        std::cout<<"view "<<index<<" lost red "<<lostRed<<'\n';
        check(lostRed>500);
    }
    World fire;
    fire.stove.emplace();
    fire.apply(Action::flue);fire.apply(Action::fire);
    advance(fire,1860);
    Walker roof{{5.7,1.57,-5.8},-.54,.37};
    for(auto phase:{"first","pause","second"}) {
        fire.apply(Action::flue);
        advance(fire,90);
        record(fire,roof,phase);
    }
    bool old=false,fresh=false;
    for(auto &parcel:fire.airState.plumes.clouds)if(parcel.source==Outlet::chimney) {
        old|=parcel.age>3.1;fresh|=parcel.age<1;
        check(parcel.age<1.75 || parcel.age>2.75);
    }
    check(old && fresh);
    fire.apply(Action::flue);fire.apply(Action::window);fire.apply(Action::door);
    advance(fire,120);
    Walker door{{5.,1.57,-4.1},-.68,.13};
    auto shown=record(fire,door,"inflow");
    g.trails=false;
    auto hidden=record(fire,door,"hidden");
    int changed=0;
    for(size_t i=0;i<shown.size();i+=4)changed+=std::abs(int(shown[i])-hidden[i])>4;
    auto flow=fire.draft(g.frame.air);
    std::cout<<"inflow "<<flow.entrance<<" window "<<flow.side<<" changed "<<changed<<" pixels\n";
    check(flow.entrance>0 && flow.side<0 && changed>100);
    check(t.checkpoint(eye)==bytes);
}
