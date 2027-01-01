void vessels(const Path &folder){
    for(std::string file:{"lobed","serrate","quill","cupped","rush","bench","cultivator","urn","porcelain","pinched"}){
        auto path=folder/(file+".mvx");
        if(!std::filesystem::exists(path))path=folder/"parts"/(file+".mvx");
        auto m=open(path,{});
        auto other=decodeAsset(encode(m));
        check(other.chunks==m.chunks && other.finish==m.finish && other.field==m.field);
        auto size=Component(m).extent({});
        unsigned groups=linked(m);
        std::cout<<file<<" cells "<<m.cells<<" volume "<<actualVolume(m)<<" mL "<<actualVolume(m)*1e6/std::pow(m.scale,3)
                 <<" groups "<<groups<<" finish "<<m.finish.size()<<" mm";
        for(auto s:size)std::cout<<" "<<s*1000./m.scale;
        std::cout<<"\n";
        check(groups==1);
        if(file!="urn" && file!="porcelain" && file!="pinched")continue;
        Scene::Instance item{1,0,0,{},{Vec{-.2,0,-.2},Vec{.2,.25,.2}}};
        auto floor=Scene::probe(item,m,{},{.001,.24,.002},{0,-1,0},.35);
        check(floor && std::abs((.24-floor->distance)*128.-2.)<.001);
        double deviation=0,wall=100,minRadius=100,maxRadius=0;
        int rays=0;
        for(int y=2;y<(file=="urn"?23:25);++y){
            Vec c{0,(y+.37)/128,0};
            std::array<double,32> outer{},inner{};
            for(int i=0;i<128;i++){
                double angle=(i+.203)*2*std::numbers::pi/128;
                Vec dir{std::cos(angle),0,std::sin(angle)};
                auto outside=Scene::probe(item,m,{},c+dir*.22,dir*-1.,.22);
                auto inside=Scene::probe(item,m,{},c,dir,.22);
                rays+=2;
                if(!outside || !inside){check(file=="pinched" && y>=23);continue;}
                double a=(.22-outside->distance)*128,b=inside->distance*128;
                if(i<32){outer[i]=a;inner[i]=b;}
                else if(y<23 || file!="pinched")
                    deviation=std::max({deviation,std::abs(a-outer[i%32]),std::abs(b-inner[i%32])});
                if(y==9){minRadius=std::min(minRadius,a);maxRadius=std::max(maxRadius,a);}
                wall=std::min(wall,a-b);
            }
        }
        std::cout<<"rays "<<rays<<" base cells 2 wall min "<<wall<<" rotation error cells "<<deviation
                 <<" belly range cells "<<minRadius<<".."<<maxRadius<<"\n";
        check(wall>1.25);
        if(file=="pinched")check(deviation>.5 && !m.at({11,24,0}) && m.at({-12,24,0}));
        else check(deviation<.001);
    }
}
