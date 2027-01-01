// Independent section, finish and graphical-save controls.
void shapingControls(const Path &folder) {
    using namespace shaping;
    auto read=[&](std::string name) {
        auto file=folder/(name+".mvx");
        if(!std::filesystem::exists(file))file=folder/"parts"/(name+".mvx");
        return open(file,{});
    };
    auto refuses=[](auto fn){
        try{fn();}catch(const std::exception &){return;}
        check(false);
    };
    for(auto name:{"blank","single","octagon","selected","sixteen","tool-grip","stone","seat","glazed",
                   "half-glaze","s-stem","blade","flat-petal","cup","blossom","bowl","trestle","terrace","landing"}) {
        auto m=read(name);
        auto bytes=encode(m);
        auto copy=decodeAsset(bytes);
        check(copy.chunks==m.chunks && copy.finish==m.finish);
        auto n=linked(m);
        std::cout<<name<<" cells "<<m.cells<<" volume "<<actualVolume(m)<<" faces "<<boundary(m).size()
            <<" finished "<<m.finish.size()<<" bytes "<<bytes.size()<<" blocks "<<m.chunks.size()<<" connected groups "<<n<<'\n';
        check(n==(View(name)=="terrace"?3u:1u));
    }
    {
        auto landing=read("landing");
        Scene::Instance frame{1,0,0,{},{Vec{-1,0,-1},Vec{1,1.1,1}}};
        auto level=[&](double x,double z,double expected) {
            auto hit=Scene::probe(frame,landing,{},Vec{x/128.,1.,z/128.},Vec{0,-1,0},1.5);
            check(hit && std::abs((1-hit->distance)*128-expected)<1.e-5);
        };
        for(int i=0;i<64;++i) {
            double x=i+.375;
            level(x,-40.3,i<32?32:16);
            for(double z:{61.875,62.125})level(x,z,32-x*.5);
        }
        for(double z:{-40.3,61.875,62.125})level(-20.5,z,32);
        std::cout<<"195 tread, slope seam and threshold heights passed\n";
    }
    auto m=read("blank");
    auto skin=boundary(m);
    Selection box{{},{24,5,24},4,7};
    auto stage=[&](int op,const char *name,int facets,double area){
        if(op>=0) {
            auto delta=shape(m,box,op);
            auto old=encode(m);
            editBoundary(m,skin,delta,false);
            editBoundary(m,skin,delta,true);
            check(encode(m)==old);
            editBoundary(m,skin,delta,false);
        }
        check(read(name).chunks==m.chunks && std::abs(actualVolume(m)-area*5)<.0001);
        // Sample outer directions by clipping against the real admitted cells.
        Scene::Instance object{1,0,0,{},{Vec{},Vec{24./128,5./128,24./128}}};
        Vec c{12./128,2.5/128,12./128};
        std::set<int> normals;
        for(int i=0;i<1024;++i) {
            double angle=(i+.23)*2*std::numbers::pi/1024;
            Vec dir{std::cos(angle),0,std::sin(angle)};
            auto hit=Scene::probe(object,m,{},c+dir*.25,dir*-1.,.5);
            check(bool(hit));
            auto k=hit->cell;
            auto point=(c+dir*(.25-hit->distance))*128.-Vec{k[0]+.5,k[1]+.5,k[2]+.5};
            for(auto &f:hull(hit->word))if(dot(f.normal,dir)>0 &&
                std::abs(dot(f.normal,point-f.vertices.front()))<1.e-6)
                normals.insert(int(std::round(1000*std::atan2(f.normal.z,f.normal.x))));
        }
        std::cout<<name<<" outer directions "<<normals.size()<<" area "<<area<<'\n';
        check(normals.size()==size_t(facets));
    };
    stage(-1,"blank",4,576);
    stage(diagonal,"single",5,576-24.5);
    box.corner=0;
    stage(diagonal,"octagon",8,478);
    box.depth=9;box.corner=4;
    stage(refine,"selected",10,474);
    box.corner=0;
    stage(refine,"sixteen",16,462);
    auto before=encode(m);
    box.depth=8;
    refuses([&]{shape(m,box,bevel);}); // multiple layers
    refuses([&]{intersect(1u|(1u<<12),1u|(2u<<12));});
    check(encode(m)==before);
    auto top=shape(m,{{0,4,0},{24,1,24}},bevel);
    editBoundary(m,skin,top,false);
    // Offset the original support lines continuously over the top layer.
    // Compare the four quadrants against their polygon cross sections.
    auto area=[](double t) {
        double r=12-t,a=3,b=2,c=3-t;
        return 2*(2*a*r+2*((a+2*b)*r-a*(r-b))+(a+2*b+r-b)*c);
    };
    std::cout<<"bevel volume "<<actualVolume(m)<<'\n';
    check(std::abs(actualVolume(m)-(4*462+(area(0)+4*area(.5)+area(1))/6))<.001);
    auto source=read("mug-mod"),gloss=read("glazed"),half=read("half-glaze");
    auto raw=source.inspection();
    check(gloss.chunks==source.chunks && half.chunks==source.chunks && !half.finish.empty() &&
          gloss.finish.size()>half.finish.size() && raw.words==gloss.inspection().words);
    check(gloss.display().words!=raw.words);
    Selection wall{{-13,4,-13},{26,20,26}};
    auto faces=boundary(source);
    auto delta=shape(source,wall,sand);
    editBoundary(source,faces,delta,false);
    check(encode(source)==encode(gloss));
    refuses([&]{editBoundary(source,faces,delta,false);});
    for(auto &[p,bits]:gloss.finish) {
        auto f=art::Finish::read(bits);
        check(wall.contains(p) && f.axis==1 && f.normal({1.,1.,1.},{0,1,0})==Vec{0,1,0});
        if(p[0]>=0)check(!half.treatment(p));
    }
    auto trial=[&](Selection part,int op) {
        auto control=read("mug-mod");
        auto strokes=shape(control,part,op);
        check(!strokes.empty());
        SkinList visible;
        editBoundary(control,visible,strokes,false);
        check(control.chunks==source.chunks && control.inspection().words==raw.words);
        for(auto &[key,bits]:control.finish) {
            auto f=art::Finish::read(bits);
            check(part.contains(key) && f.inner==(op==bore));
            if(part.plane==1)check(key[0]>=13 && f.axis==2);
        }
        std::cout<<(op==bore?"inner":"handle quadrant")<<" finish "<<strokes.size()<<" cells\n";
    };
    trial(wall,bore);
    trial({{4,4,-2},{18,18,4},4,1,1},sand);
    // Remove a one-cell corner along a finished wall using the real tool.
    auto key0=source.finish.begin()->first;
    auto recut=shape(source,{key0,{1,1,1},1,2},diagonal);
    editBoundary(source,faces,recut,false);
    check(!source.treatment(key0) && source.finish.size()+1==gloss.finish.size());
    editBoundary(source,faces,recut,true);
    check(encode(source)==encode(gloss));
    auto erase=shape(source,wall,flat);
    editBoundary(source,faces,erase,false);
    check(encode(source)==encode(read("mug-mod")));
    editBoundary(source,faces,erase,true);
    auto bytes=encode(source);
    bytes.back()^=128;
    refuses([&]{decodeAsset(bytes);});
    bytes.back()^=128;
    bytes.pop_back();refuses([&]{decodeAsset(bytes);});
    auto key=source.finish.begin()->first;
    auto word=source.at(key);
    Stroke remove{{key,word,0,source.treatment(key),0}};
    editBoundary(source,faces,remove,false);
    check(!source.treatment(key));
    editBoundary(source,faces,remove,true);
    check(encode(source)==encode(gloss));
    auto draw=[](const Object &model){
        Canvas c;c.start(320,320,.68,.28,7,{0,12,0},0);
        unsigned i=0;
        for(auto &s:boundary(model))c.render(s,++i);
        return c;
    };
    auto a=draw(read("mug-mod")),b=draw(gloss);
    check(a.id==b.id && a.depth==b.depth && a.rgb!=b.rgb);
    Component part(gloss);
    for(unsigned rot=0;rot<24;++rot)for(bool mirror:{false,true}) {
        Object result;result.scale=256;
        auto adds=part.place<Stroke>(result,{{-22,0,0},rot,mirror});
        SkinList view;
        editBoundary(result,view,adds,false);
        check(result.finish.size()==gloss.finish.size());
        auto checkImage=result.display();
        check(checkImage.cells[0]==gloss.cells);
    }
    std::cout<<"Finish masks and depth, picking, shape words, display, undo and 48 transforms passed\n";
}

void finishProfile(const Path &folder) {
    using namespace shaping;
    auto time=[](const char *operation,auto fn) {
        std::vector<double> samples;
        fn();
        for(int i=0;i<51;++i) {
            auto start=std::chrono::steady_clock::now();
            fn();
            samples.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count());
        }
        std::sort(samples.begin(),samples.end());
        requests::start();
        fn();
        requests::stop();
        std::cout<<operation<<','<<samples[25]<<','<<samples[48]<<','<<samples.back()<<','<<requests::count<<','<<requests::bytes<<'\n';
    };
    std::cout<<"operation,p50_us,p95_us,max_us,new_calls,requested_bytes\n";
    auto blank=voxel::open(folder/"blank.mvx",{}),cup=voxel::open(folder/"mug-mod.mvx",{}),gloss=voxel::open(folder/"glazed.mvx",{});
    for(auto file:{"mug","mug-g1","mug-mod","glazed","seat","blank","sixteen","terrace"}) {
        auto obj=voxel::open(folder/(std::string(file)+".mvx"),{});
        auto name=std::string(file);
        auto v=actualVolume(obj);
        std::cerr<<file<<','<<obj.cells<<','<<v<<','<<encode(obj).size()<<','<<obj.chunks.size()*sizeof(clearing::mvx::Block)
            <<','<<obj.finish.size()<<','<<boundary(obj).size()<<'\n';
        time((name+"_volume").c_str(),[&]{check(actualVolume(obj)==v);});
        time((name+"_boundary").c_str(),[&]{check(!boundary(obj).empty());});
    }
    auto cuts=shape(blank,{{},{24,5,24},0,7},diagonal);
    auto skin=boundary(blank);
    time("four_cut_plan",[&]{check(shape(blank,{{},{24,5,24},0,7},diagonal).size()==cuts.size());});
    time("four_cut_apply_undo",[&]{editBoundary(blank,skin,cuts,false);editBoundary(blank,skin,cuts,true);});
    Selection wall{{-13,4,-13},{26,20,26}};
    auto delta=shape(cup,wall,sand);
    skin=boundary(cup);
    time("select_outer",[&]{check(shape(cup,wall,sand).size()==delta.size());});
    time("finish_apply_undo",[&]{editBoundary(cup,skin,delta,false);editBoundary(cup,skin,delta,true);});
    for(auto obj:{&cup,&gloss}) {
        auto bytes=encode(*obj);
        auto faces=boundary(*obj);
        auto variance=obj==&gloss;
        time(variance?"finish_reopen":"flat_reopen",[&]{check(decodeAsset(bytes).cells==6716);});
        time(variance?"finish_save":"flat_save",[&]{check(encode(*obj)==bytes);});
        time(variance?"finish_upload_prep":"flat_upload_prep",[&]{check(obj->display().cells[0]==6716);});
        time(variance?"finish_canvas":"flat_canvas",[&]{
            Canvas c;c.start(640,480,.68,.28,11,{0,12,0},0);
            for(auto &face:faces)c.render(face,1);
            check(c.id[320+640*240]);
        });
        Scene::Instance test{1,0,0,{},{Vec{-.1,0,-.1},Vec{.1,.15,.1}}};
        time(variance?"finish_256_rays":"flat_256_rays",[&]{
            for(int i=0;i<256;++i) {
                double angle=2*std::numbers::pi*(i+.32)/256;
                Vec dir{std::cos(angle),0,std::sin(angle)};
                check(bool(Scene::probe(test,*obj,{},dir*.2+Vec{0,.05,0},dir*-1.,1)));
            }
        });
    }
}
