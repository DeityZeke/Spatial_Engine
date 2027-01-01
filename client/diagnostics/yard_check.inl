void benchmarkYard(Game &g,Display &display,Vulkan &renderer,const std::filesystem::path &dir) {
    auto &a=*g.inspection;
    auto &y=*a.yard;
    using Path=inspection::Path;
    using Image=std::vector<uint32_t>;
    g.show=false;
    std::ofstream csv(dir/(g.style==Style::grid?"yard-grid.csv":"yard-mesh.csv"));
    csv.exceptions(std::ios::failbit|std::ios::badbit);
    csv<<"phase,path,stoves,cut_stoves,removed,dirty_blocks,shared_B,private_B,mesh_B,allocated_B,"
          "page_write_B,pose_write_B,file_read_B,file_write_B,load_ms,publication_ms,gpu_p50_ms,gpu_p95_ms,total_p50_ms,readback_B\n";
    auto require=[](bool ok,const char *why) {if(!ok) throw std::runtime_error(why);};
    auto capture=[&] {
        g.capture=true;
        display.draw(g,renderer);
        auto p=static_cast<uint32_t *>(display.data);
        Image img(p,p+width*height);
        std::memset(p,0,width*height*4);
        g.capture=false;
        return img;
    };
    auto step=[&](const char *phase,int key=0) {
        auto &s=g.profile.pending;
        s={};
        if(key) g.key(key);
        auto start=Profiler::Clock::now();
        g.update(renderer);
        double pub=Profiler::elapsed(start);
        require(a.requested==a.path,"Incomplete yard publication");
        size_t removed=0;
        for(auto &[_,c]:y.pages.copies)
            for(auto &[k,mask]:c.damage) for(auto bits:mask) removed+=std::popcount(bits);
        std::array<double,20> gpu{},total{};
        preview::FrameStats stats;
        for(int i=-5;i<20;++i) {
            MSG msg;
            while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) {
                if(msg.message==WM_QUIT) throw std::runtime_error("Yard check interrupted");
                if(msg.message==WM_PAINT || msg.message==WM_SIZE) DispatchMessage(&msg);
            }
            start=Profiler::Clock::now();
            display.draw(g,renderer);
            stats=renderer.retire();
            if(i>=0) {
                gpu[i]=stats.computeMs;
                total[i]=Profiler::elapsed(start);
            }
            require(!stats.readbackBytes && stats.computeMs>=0,"Missing direct GPU timing");
        }
        std::sort(gpu.begin(),gpu.end());
        std::sort(total.begin(),total.end());
        csv<<phase<<','<<inspection::names[int(a.path)]<<','<<y.resident.size()<<','<<y.pages.copies.size()
           <<','<<removed<<','<<s.patchBlocks<<','<<a.bytes<<','<<y.privateBytes<<','<<a.meshBytes
           <<','<<renderer.allocatedBytes()<<','<<s.upload<<','<<s.placement<<','<<s.fileRead<<','<<s.fileWrite
           <<','<<a.loadMs<<','<<pub<<','<<gpu[9]<<','<<gpu[18]<<','<<total[9]<<','<<stats.readbackBytes<<std::endl;
        std::cout<<phase<<" "<<inspection::names[int(a.path)]<<" "<<removed<<" removed"<<std::endl;
    };
    auto diff=[](const Image &x,const Image &y) {
        unsigned bad=0;
        for(size_t i=0;i<x.size();++i)
            for(int shift:{0,8,16})
                if(std::abs(int(x[i]>>shift&255)-int(y[i]>>shift&255))>4) { ++bad;break; }
        return bad;
    };
    bool blocked=false;
    uint32_t zero=0;
    Vulkan::Write invalid{0,{&zero,1}};
    try { renderer.uploadWords({&invalid,1}); }
    catch(const std::out_of_range &) { blocked=true; }
    require(blocked,"Immutable prefix accepted a write");
    step("start");
    require(y.resident.size()==100 && !y.privateBytes,"Initial yard");
    auto original=capture();
    step("neighbour",VK_OEM_6);
    auto neighbour=capture();
    g.key(VK_OEM_4);
    step("surface",'B');
    auto pristine=capture();
    require(diff(original,pristine)<5000,"Original surface mismatch");
    step("cut",'X');
    auto cut=capture();
    require(y.pages.copies.size()==1 && y.pages.copies.contains(4) && y.rebuilt &&
            y.uploaded<a.meshBytes/2 && diff(pristine,cut)>500,"Missing local damage");
    g.key('T');
    step("deepen",'X');
    auto deep=capture();
    auto mask=y.pages.copies.at(4).damage;
    require(diff(deep,cut)>500 && y.rebuilt && y.uploaded<a.meshBytes/2,"Second cut");
    step("overview",'8');
    require(y.resident.size()==100,"Overview membership");
    step("away",'9');
    require(y.evictions==1 && !y.privateBytes && y.pages.copies.empty(),"Failed eviction");
    // A private record that is currently out of view still consumes save
    // budget. A failed reservation must leave both files and ledger intact.
    bool denied=false;
    auto written=y.store.writes;
    try { y.store.save(y.lib,5,mask,y.store.footprint.at(4)); }
    catch(const std::length_error &) { denied=true; }
    require(denied && written==y.store.writes && !y.store.footprint.at(5),"Save budget");
    step("return",VK_HOME);
    require(y.reloaded && y.pages.copies.at(4).damage==mask && capture()==deep,"Reload mismatch");
    for(auto path:{Path::faces,Path::skip,Path::tree,Path::native}) {
        step("switch",'B');
        auto n=diff(capture(),deep);
        std::cout<<"pixels differing from edited Greedy "<<n<<std::endl;
        require(a.path==path && n<5000 && y.pages.copies.at(4).damage==mask,"Edited surface mismatch");
    }
    step("isolation",VK_OEM_6);
    require(neighbour==capture(),"Neighbour changed");
    g.key(VK_OEM_4);
    step("restore",'Z');
    require(!y.privateBytes && capture()==original && y.store.load(y.lib,4).empty(),"Restore mismatch");
    std::filesystem::remove(y.store.directory/"4.yard");
    std::filesystem::remove(y.store.directory);
    std::filesystem::remove(y.store.directory.parent_path());
}
