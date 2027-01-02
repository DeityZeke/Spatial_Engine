void rockChecks(const Path &folder){
    using namespace stone;
    unsigned islands=0;
    for(auto file:{"crag","basalt","mossrock","redbed","flagstone","obsidian","marble","quartz","mudrock","ironore","pail","pickaxe"}){
        auto obj=open(folder/(std::string(file)+".mvx"),{});
        auto groups=linked(obj);
        islands+=groups!=1;
        auto bytes=encode(obj);
        auto copy=decodeAsset(bytes);
        check(copy.chunks==obj.chunks && copy.finish==obj.finish && copy.paintFields==obj.paintFields);
        unsigned shaped=0;
        double sum=0;
        obj.each([&](Key,unsigned word){
            shaped+=(word&0xff000)!=0;
            sum+=volume(word);
        });
        check(shaped && std::abs(sum-actualVolume(obj))<1.e-5*sum);
        std::cout<<file<<" cells "<<obj.cells<<" clipped "<<shaped<<" sanded "<<obj.finish.size()
                 <<" groups "<<groups<<" bytes "<<bytes.size()<<" volume cells "<<sum<<"\n";
    }
    auto fresh=blank(128);
    Settings s{fractured,893,8,34,82,85,0};
    auto make=[&](Settings q,unsigned slot=1,Key dims={54,39,46}){
        auto obj=fresh;
        auto edits=generate(dims,{},obj,slot,q);
        for(auto e:edits){
            obj.put(e.p,e.after);
            if(e.nextFinish)obj.finish.emplace(e.p,e.nextFinish);
        }
        obj.validateFinish();
        return obj;
    };
    for(unsigned shape=fractured;shape<=column;++shape)for(unsigned wear:{0u,100u}){
        auto specimen=make({shape,wear?65535u:1u,wear?16u:4u,wear,wear,wear,0},2,{17,13,19});
        check(linked(specimen)==1);
    }
    auto start=std::chrono::steady_clock::now();
    auto granite=make(s);
    std::cout<<"granite ms "<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<"\n";
    check(granite.chunks==open(folder/"crag.mvx",{}).chunks);
    check(encode(granite)==encode(make(s)));
    auto other=s;other.seed++;
    check(make(other).chunks!=granite.chunks);
    auto outside=[&](const Object &dst,Settings q,Key dims){
        auto before=dst.chunks;
        try{generate(dims,{},dst,1,q);check(false);}catch(const std::invalid_argument &){}
        check(before==dst.chunks);
    };
    outside(granite,s,{54,39,46});
    outside(fresh,s,{128,128,128});
    for(auto bad: {Settings{1,0,8,45,45,0,0},Settings{1,1,17,45,45,25,0},Settings{1,1,8,101,45,25,0}})
        outside(fresh,bad,{12,9,12});
    auto sanded=s;sanded.form=pebble;sanded.sanding=100;
    auto raw=sanded;raw.sanding=0;
    auto a=make(raw,8,{22,14,22}),b=make(sanded,8,{22,14,22});
    check(!b.finish.empty() && a.chunks==b.chunks && a.inspection().words==b.inspection().words);
    check(islands==0);
}
