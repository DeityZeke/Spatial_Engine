void joinery(const Path &folder) {
    for(std::string file:{"chair","crate","mallet","caddy","shale","spire","cobble"}){
        auto model=open(folder/(file+".mvx"),{});
        auto native=model.inspection().words;
        auto copy=decodeAsset(encode(model));
        check(copy.chunks==model.chunks && copy.field==model.field && copy.paintFields==model.paintFields);
        unsigned looks=0;
        for(unsigned i=1;i<model.palette.size();++i)if(model.paintFields[i])++looks;
        if(file=="shale")check(looks==1 && model.look(6)!=model.look(21));
        else if(file=="spire" || file=="cobble")check(looks==0);
        else check(looks==2);
        auto size=Component(model).extent({});
        auto components=linked(model);
        std::cout<<file<<" cells "<<model.cells<<" volume "<<actualVolume(model)<<" at "<<model.scale
                 <<" cells/m, size mm "<<size[0]*1000./model.scale<<" "<<size[1]*1000./model.scale
                 <<" "<<size[2]*1000./model.scale<<" groups "<<components<<" paint fields "<<looks<<"\n";
        check(components==1);
        if(file=="chair")check(!model.at({0,66,-16}) && model.at({0,75,-16}));
        if(file=="crate")check(!model.at({0,15,0}) && model.at({0,2,0}) && !model.at({25,30,0}));
        if(file=="caddy")check(!model.at({0,15,0}) && model.at({0,20,0}));
        auto invalid=model;
        invalid.paintFields[17]=1;
        bool rejected=false;
        try{(void)encode(invalid);}catch(const std::exception &){rejected=true;}
        check(rejected);
        model.paintFields={};model.field=0;model.variation=false;
        check(native==model.inspection().words);
    }
}