void houseChecks(const Path &folder){
    Object blank;
    blank.scale=256;
    auto make=[&](Key size,textile::Brush form,int pitch,bool smooth){
        Object o=blank;
        for(auto &e:textile::generate(size,{-47,3,-2},blank,19,form,pitch,20,smooth)){
            check(!o.at(e.p));
            o.put(e.p,e.after);
            if(e.nextFinish)o.finish[e.p]=e.nextFinish;
        }
        o.validateFinish();
        return o;
    };
    // Each section spans one vertical cell. The two native ramps must
    // reconstruct its volume and leave no break at a change of slope.
    for(int w:{12,17,65,88})for(int step:{6,13,18,48}){
        Key size{w,12,11};
        auto folded=make(size,textile::pleat,step,true);
        auto bare=make(size,textile::pleat,step,false);
        check(bare.chunks==folded.chunks && bare.finish.empty());
        check(std::abs(actualVolume(folded)-w*11)<.0001 && linked(folded)==1);
        auto cover=make(size,textile::drape,step,true);
        check(linked(cover)==1 && cover.at({-47,3,-2}) && cover.at({-48+w,3,-2}));
    }
    auto rejected=[&](const Object &o,int step,unsigned edge,Key at){
        auto before=o.chunks;
        try{textile::generate({18,9,20},at,o,19,textile::pleat,step,edge,true);check(false);}
        catch(const std::invalid_argument &){}
        check(o.chunks==before);
    };
    rejected(blank,5,19,{});
    rejected(blank,18,25,{});
    rejected(blank,18,19,{240,0,0});
    auto used=blank;
    used.put({},20);
    rejected(used,18,19,{});
    std::cout<<"16 fold profiles, draped edges, 4 rejected edits checked\n";
    unsigned failed=0;
    for(auto file:{"cot","hutch","chest","hamper","linen","cushion","sack","chisel"}){
        auto obj=open(folder/(std::string(file)+".mvx"),{});
        auto n=linked(obj);
        if(std::string_view(file)=="linen"){
            check(obj.scale==256 && !obj.finish.empty() && std::abs(actualVolume(obj)-90*112)<.01);
            check(((obj.field>>4)&15)==6);
        }
        if(std::string_view(file)=="hamper")check(obj.at({0,0,0}) && !obj.at({0,16,0}));
        if(std::string_view(file)=="chest")check(obj.at({0,4,0}) && !obj.at({0,25,0}));
        failed+=n!=1;
        auto bytes=encode(obj);
        auto copy=decodeAsset(bytes);
        check(copy.chunks==obj.chunks && copy.finish==obj.finish && copy.paintFields==obj.paintFields);
        std::cout<<file<<" cells "<<obj.cells<<" chunks "<<obj.chunks.size()<<" finishes "<<obj.finish.size()
                 <<" groups "<<n<<" bytes "<<bytes.size()<<" occupied cell volumes "<<actualVolume(obj)<<"\n";
    }
    check(!failed);
}
