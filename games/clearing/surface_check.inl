// Desktop comparison only. Keep the capture passes outside all timing windows.
struct SurfaceImage {
    std::vector<uint32_t> lit,normal,depth;
};
void benchmarkSurfaces(Game &g,Display &display,Vulkan &renderer,const std::filesystem::path &dir) {
    using inspection::Path;
    auto &a=*g.inspection;
    auto file=dir/(g.style==Style::grid ? "surface-grid.csv" : "surface-mesh.csv");
    std::ofstream out(file);
    out.exceptions(std::ios::failbit|std::ios::badbit);
    out<<"path,view,instances,load_ms,build_ms,upload_ms,shared_B,mesh_B,allocation_B,placement_B,tree_B,triangles,"
          "submitted_triangles,raster_p50_ms,gpu_p50_ms,gpu_p95_ms,total_p50_ms,total_p95_ms,"
          "covered,coverage_diff,normal_diff,depth_diff,lit_diff,readback_B\n";
    struct Scenario { const char *name; int key,pairs; };
    constexpr Scenario views[]={{"stove",1,1},{"detail",5,1},{"wall",2,1},{"rear",6,1},
                                {"gallery",3,1},{"curves",7,1},{"one",4,1},{"four",4,4},{"twelve",4,12}};
    std::array<SurfaceImage,std::size(views)> baseline;
    g.show=false;
    auto capture=[&](int mode,std::vector<uint32_t> &image) {
        a.mode=mode;
        g.capture=true;
        display.draw(g,renderer);
        auto p=static_cast<uint32_t *>(display.data);
        image.assign(p,p+width*height);
        std::memset(p,0,width*height*4);
        g.capture=false;
        a.mode=0;
    };
    auto differs=[](unsigned x,unsigned y,int tolerance) {
        for (int i:{0,8,16})
            if(std::abs(int((x>>i)&255)-int((y>>i)&255))>tolerance) return true;
        return false;
    };
    bool failed=false;
    for (Path path:{Path::native,Path::skip,Path::tree,Path::faces,Path::greedy,Path::archive}) {
        a.requested=path;
        std::cout<<"Checking "<<inspection::names[int(path)]<<std::endl;
        for(size_t v=0;v<std::size(views);++v) {
            auto [name,key,pairs]=views[v];
            a.pairs=pairs;
            a.focus(g.player,key);
            if(key==4) g.player=Walker{{6.8,7.5,-8.4},-.53,-.48};
            g.update(renderer);
            size_t triangles=0;
            for(auto range:a.draws) triangles+=range.count/3;
            std::array<double,40> gpu{},raster{},total{};
            preview::FrameStats stats;
            for(int i=-8;i<40;++i) {
                MSG msg;
                while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) {
                    if(msg.message==WM_QUIT) throw std::runtime_error("Surface comparison interrupted");
                    if(msg.message==WM_PAINT || msg.message==WM_SIZE) DispatchMessage(&msg);
                }
                auto start=Profiler::Clock::now();
                display.draw(g,renderer);
                stats=renderer.retire();
                if(i>=0) {
                    total[i]=Profiler::elapsed(start);
                    raster[i]=stats.rasterMs;
                    gpu[i]=stats.computeMs;
                }
                if(stats.readbackBytes || stats.nodeBytes!=a.bytes || stats.computeMs<0)
                    throw std::runtime_error("Surface check requires direct display and GPU timestamps");
            }
            std::sort(total.begin(),total.end());
            std::sort(raster.begin(),raster.end());
            std::sort(gpu.begin(),gpu.end());
            SurfaceImage test;
            auto &ref=baseline[v];
            auto &current=path==Path::native ? ref : test;
            capture(0,current.lit);
            capture(4,current.normal);
            capture(5,current.depth);
            int covered=0,coverage=0,normal=0,depth=0,lit=0;
            for(int j=0;j<width*height;++j) {
                int x=ref.depth[j]&0xffffff, y=current.depth[j]&0xffffff;
                covered+=x!=0;
                coverage+=(!x)!=(!y);
                if(x && y) {
                    normal+=differs(ref.normal[j],current.normal[j],1);
                    depth+=std::abs(x-y)>25;
                }
                lit+=differs(ref.lit[j],current.lit[j],4);
            }
            if(covered<1000 || coverage>covered/500 || depth>covered/200 ||
               normal>covered/200 || lit>covered/100) {
                std::cerr<<name<<" differences of "<<covered<<": "<<coverage<<","<<normal<<","<<depth<<","<<lit<<std::endl;
                failed=true;
            }
            out<<inspection::names[int(path)]<<','<<name<<','<<a.poses.size()/4<<','<<a.loadMs<<','
               <<a.buildMs<<','<<a.uploadMs<<','<<a.bytes<<','<<a.meshBytes<<','<<renderer.allocatedBytes()
               <<','<<a.poses.size()*4<<','<<a.treeBytes<<','<<a.triangles<<','<<triangles<<','<<raster[19]<<','<<gpu[19]<<','
               <<gpu[37]<<','<<total[19]<<','<<total[37]<<','<<covered<<','<<coverage<<','<<normal<<','
               <<depth<<','<<lit<<','<<stats.readbackBytes<<std::endl;
        }
    }
    if(failed) throw std::runtime_error("Surface comparison exceeded tolerance");
}
