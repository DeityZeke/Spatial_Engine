void organicControls(const Path &folder,bool costs) {
    namespace appearance=clearing::appearance;
    auto get=[&](std::string name){return open(folder/(name+".mvx"),{});};
    for(auto file:{"turned","urn","wax","slate","granite","pebble","daisy","aster","meadow",
                   "parts/sprig","parts/shoot","parts/corolla","grain"}) {
        auto obj=get(file);
        auto bytes=encode(obj);
        auto again=decodeAsset(bytes);
        check(again.field==obj.field && obj.chunks==again.chunks);
        auto groups=linked(obj);
        std::cout<<file<<" cells "<<obj.cells<<" volume "<<actualVolume(obj)<<" faces "<<boundary(obj).size()
                 <<" bytes "<<bytes.size()<<" groups "<<groups<<" field "<<obj.field<<"\n";
        check(groups==1);
        auto before=obj.inspection();
        obj.field=0;obj.variation=false;
        check(before.words==obj.inspection().words);
    }
    auto bowl=get("turned");
    auto vessel=[&] {
        shaping::Turned wheel({36,13,36},4,false,L"9/0 9/0 10/7 11/8 12/9 13/10 14/11 15/12 16/13 17/14 18/15 18/16 18/16 18/16");
        Object fresh;
        for(int x=0;x<36;++x)for(int z=0;z<36;++z)for(int y=0;y<13;++y) {
            auto word=wheel({x,y,z},(y==0||y>=11)?20:19);
            if(word)fresh.put({x-18,y,z-18},word);
        }
        check(fresh.chunks==bowl.chunks);
    };
    vessel();
    // Area by four polygon corners. For one quarter remove the
    // diagonal triangle and the two unit-half triangles.
    auto area=[](double r){return 4*(r*r-.5*(r-5)*(r-5)-1);};
    auto integral=[&](double lo,double hi){return (area(lo)+4*area((lo+hi)*.5)+area(hi))/6;};
    double outer=area(9)+9*integral(9,18)+3*area(18);
    double inner=9*integral(7,16)+2*area(16);
    std::cout<<"Turned exterior "<<outer<<" cavity "<<inner<<" retained "<<outer-inner<<"\n";
    check(std::abs(actualVolume(bowl)-(outer-inner))<1.e-4);
    Scene::Instance item{1,0,0,{},{Vec{-.2,0,-.2},Vec{.2,.2,.2}}};
    auto ray=[&](Vec eye,Vec aim,double distance) {
        auto hit=Scene::probe(item,bowl,{},eye*(1./128),aim,1.);
        check(hit && std::abs(hit->distance*128-distance)<.00001);
    };
    ray({.1,20,.1},{0,-1,0},18);
    for(int i=0;i<8;++i) {
        double y=i+2.25;
        ray({0,y,.2},{1,0,0},5+y);
        ray({24,y,.2},{-1,0,0},24-(8+y));
    }
    Scene solid;
    solid.definitions.push_back(Scene::decodeDefinition("turned.mvx",encode(bowl)));
    solid.instances.push_back(item);
    // The near corner of the walking box clips only the broad phase at
    // the dry foot. At the same X but higher Y it intersects the flare.
    check(!solid.blocks({.25+14./128,3./128-.1,0}));
    check(solid.blocks({.25+14./128,9./128-.1,0}));
    check(!solid.blocks({0,1.65+13.01/128,0}));
    auto candle=get("wax");
    item.bounds={{-.1,0,-.1},{.1,.4,.1}};
    auto wick=Scene::probe(item,candle,{},Vec{.25,50,.25}*(1./128),{0,-1,0},1.);
    check(wick && std::abs(wick->distance*128-13)<1.e-6);
    candle.each([&](Key p,unsigned){check(p[1]<37);});
    std::cout<<"Walking box misses foot void, hits flare, clears rim. Wick height 37, no solid above.\n";
    auto rock=[&](unsigned seed) {
        Object obj;
        auto edits=shaping::weather({36,33,36},{},obj,6,seed);
        for(auto &e:edits)obj.put(e.p,e.after);
        return obj.chunks;
    };
    auto fixed=rock(83);
    check(fixed==get("granite").chunks && fixed==rock(83) && fixed!=rock(84));
    auto start=std::chrono::steady_clock::now();
    auto &data=appearance::fields();
    std::cout<<"Bank bytes "<<sizeof(data)<<" first access us "
        <<std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()<<"\n";
    for(unsigned f=0;f<appearance::families;++f)for(auto n:{appearance::planeBytes,appearance::volumeBytes}){
        double sum=0;
        for(unsigned i=0;i<n;++i){
            unsigned j=f*appearance::stride+(n==appearance::volumeBytes?appearance::planeBytes:0)+i;
            sum+=(data[j/4]>>(8*(j%4)))&255;
        }
        check(std::abs(sum/n-128)<.55);
    }
    for(unsigned mode=3;mode<=8;++mode){
        unsigned cfg=appearance::pack(mode,1,62,1,0);
        auto panel=[&](int pitch,int inset) {
            Object o;o.field=cfg;o.scale=pitch;
            for(int x=-pitch/8;x<pitch/8;++x)for(int y=-pitch/16;y<pitch/16;++y)
                o.put({x,y,-1-inset*pitch/64},17);
            Canvas c;c.pitch=pitch;c.field=cfg;
            c.start(192,128,0,0,512./pitch,{},0);
            for(auto &s:boundary(o))c.render(s,1);
            check(c.id[64*192+96]);
            return c.rgb;
        };
        for(int inset:{0,1})check(panel(128,inset)==panel(256,inset));
        double range=0;
        for(int i=-200;i<200;++i){
            Vec p{(i+.31)/128.,.0165,.042};
            auto v=appearance::gain(cfg,17,p);
            range=std::max(range,std::abs(v-1));
            check(v==appearance::gain(cfg,18,p));
            item.yaw=unsigned(i+200)%4;item.origin={11.25,3.,-7.5};
            auto frame=item.frame();
            check(std::abs(v-appearance::gain(cfg,17,frame.localPoint(frame.point(p))))<1.e-10);
            check(appearance::gain(cfg,17,p,.08)==1.);
            check(appearance::gain(cfg&~0xff00u,17,p)==1.);
            if(mode!=5)check(std::abs(v-appearance::gain(cfg,17,p+Vec{.256,0,0}))<1.e-9);
        }
        check(range>.02);
    }
    bowl.field=3|(81<<8);
    bool invalid=false;
    try{(void)encode(bowl);}catch(const std::exception &){invalid=true;}
    check(invalid);
    std::cout<<"Reopen, deterministic cutting, physical words, neutral tiles, pitch, repeat, contrast, filtering passed\n";
    if(!costs)return;
    auto bench=[](const char *name,auto fn) {
        std::array<double,21> t;
        for(auto &v:t){
            auto start=std::chrono::steady_clock::now();
            fn();
            v=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
        }
        std::sort(t.begin(),t.end());requests::start();fn();requests::stop();
        std::cout<<name<<" us median "<<t[10]<<" p95 "<<t[19]<<" max "<<t.back()
            <<" requests "<<requests::count<<" bytes "<<requests::bytes<<"\n";
    };
    bench("turn",vessel);
    bench("weather",[&]{check(rock(83)==fixed);});
    Component flower(get("parts/corolla"));
    Object target;target.scale=256;
    bench("petals",[&]{check(!flower.place<Stroke>(target,{{},3,true}).empty());});
    for(int mode=1;mode<=8;++mode){
        auto wood=get("grain");wood.variation=mode!=1;
        wood.field=mode<=2?0:appearance::pack(mode,1,62,1,0);
        auto sides=boundary(wood);
        bench(("canvas"+std::to_string(mode)).c_str(),[&]{
            Canvas c;c.pitch=128;c.field=wood.field;
            c.start(640,480,.58,.6,8,{},0);
            for(auto &s:sides)c.render(s,1);
            check(c.id[240*640+320]);
        });
    }
}
