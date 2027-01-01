using Scene=clearing::shared::AuthoredScene;
void compareSkin(const SkinList &s,const Object &m) {
    auto full=boundary(m);
    check(s.size()==full.size());
    for(size_t i=0;i<s.size();++i)
        check(s[i].face==full[i].face && s[i].cell==full[i].cell && s[i].colour==full[i].colour);
}
void localChanges(bool measure) {
    auto m=open(Path(__FILE__).parent_path().parent_path()/"examples/Cast_iron_stove.mvx",{});
    auto s=boundary(m);
    auto k=s.front().cell;
    auto w=m.at(k);
    Stroke paint{{k,w,(w&~4095u)|(1+w%16)}};
    Stroke across;
    auto brush=FittedBrush(Profile::tube,{16,2,16},0,2,5);
    for(int x=0;x<16;++x)for(int y=0;y<2;++y)for(int z=0;z<16;++z) {
        Key p{x-8,y-1,z-8};
        unsigned word=brush({x,y,z});
        if(word)across.push_back({p,m.at(p),word});
    }
    for(auto *d:{&paint,&across}) {
        editBoundary(m,s,*d,false);compareSkin(s,m);
        editBoundary(m,s,*d,true);compareSkin(s,m);
    }
    bool refused=false;
    try{editBoundary(m,s,{{k,w,0},{{256,0,0},0,1}},false);}
    catch(const std::runtime_error &){refused=true;}
    check(refused && m.at(k)==w);compareSkin(s,m);
    if(!measure)return;
    std::cout<<"iteration,mode,fit_us,paint_us,undo_paint_us,brush_us,undo_brush_us,redo_brush_us,brush_words,faces\n";
    for(int i=0;i<100;++i)for(int j=0;j<2;++j) {
        bool local=(j+i)%2;
        std::cout<<i<<','<<(local?"local":"full");
        auto timed=[](auto fn){
            auto start=std::chrono::steady_clock::now();
            fn();
            std::cout<<','<<std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
        };
        timed([&]{brush=FittedBrush(Profile::tube,{16,2,16},0,2,5);});
        timed([&]{editBoundary(m,s,paint,false,local);});
        timed([&]{editBoundary(m,s,paint,true,local);});
        timed([&]{editBoundary(m,s,across,false,local);});
        timed([&]{editBoundary(m,s,across,true,local);});
        timed([&]{editBoundary(m,s,across,false,local);});
        std::cout<<','<<across.size()<<','<<s.size()<<'\n';
        editBoundary(m,s,across,true,local);
    }
}
bool occupies(unsigned word,Vec offset) {
    if(!word)return false;
    for(auto &face:hull(word))
        if(dot(face.normal,offset-face.vertices.front())>1.e-7)return false;
    return true;
}
bool touches(unsigned a,unsigned b,int axis,int dir) {
    if(!((a|b)&0xff000))return true;
    for(int x=0;x<8;++x)for(int y=0;y<8;++y) {
        double p[3]{};
        p[(axis+1)%3]=(x-3.5)/8;p[(axis+2)%3]=(y-3.5)/8;
        p[axis]=dir*.499;
        if(!occupies(a,{p[0],p[1],p[2]}))continue;
        p[axis]*=-1;
        if(occupies(b,{p[0],p[1],p[2]}))return true;
    }
    return false;
}
size_t linked(const Object &object) {
    // Probe shared faces from both cells. A corner touch is insufficient.
    std::set<Key> left;
    object.each([&](Key k,unsigned){left.insert(k);});
    unsigned components=0;
    std::vector<Key> queue;
    while(!left.empty()) {
        ++components;
        queue.assign(1,*left.begin());left.erase(left.begin());
        for(size_t i=0;i<queue.size();++i) {
            auto k=queue[i];unsigned v=object.at(k);
            for(int axis=0;axis<3;++axis)for(int d:{1,-1}) {
                auto next=k;
                next[axis]+=d;
                auto found=left.find(next);
                if(found!=left.end() && touches(v,object.at(next),axis,d)){
                    queue.push_back(next);
                    left.erase(found);
                }
            }
        }
        if(components>1)std::cout<<" part("<<queue.front()[0]<<','<<queue.front()[1]<<','<<queue.front()[2]<<")="<<queue.size();
    }
    return components;
}
double actualVolume(const Object &obj) {
    double total=0;
    std::map<unsigned,double> fractions;
    obj.each([&](Key,unsigned word){
        auto &part=fractions[word>>12];
        if(!part) {
            part=volume(word);
            check(std::abs(part-Scene::fraction(word))<1.e-6);
        }
        total+=part;
    });
    return total;
}
Object stamp(Profile profile,Key dims,int wall=2,unsigned orientation=0) {
    Object result;
    FittedBrush brush(profile,dims,orientation,wall,19);
    for(int x=0;x<dims[0];++x)for(int y=0;y<dims[1];++y)for(int z=0;z<dims[2];++z)
        result.put({x,y,z},brush({x,y,z}));
    return result;
}
void roundTest(int size,bool hollow) {
    double r=size*.5,inner=hollow?r-2:0;
    Object fitted=stamp(hollow?Profile::tube:Profile::solid,{size,1,size}),base;
    for(int x=0;x<size;++x)for(int z=0;z<size;++z) {
        double d=std::hypot(x+.5-r,z+.5-r);
        if(d>=inner && d<=r)base.put({x,0,z},19);
    }
    double target=std::numbers::pi*(r*r-inner*inner);
    auto accepted=actualVolume(fitted);
    std::cout<<"disk diameter "<<size<<" inner "<<inner*2<<" ideal "<<target<<" fitted "<<accepted
             <<" cubes "<<actualVolume(base)<<" partial "<<fitted.inspection().shaped[0]<<"\n";
    check(std::abs(accepted-target)<.04*target && linked(fitted)==1);
    constexpr int rays=2048;
    auto error=[&](const Object &m) {
        double sum=0,peak=0;
        Scene::Instance item{1,0,0,{},{Vec{},Vec{size/128.,1./128,size/128.}}};
        Vec centre{r/128.,.5/128,r/128.};
        for(int i=0;i<rays;++i) {
            double theta=2*std::numbers::pi*(i+.37)/rays;
            Vec out{std::cos(theta),0,std::sin(theta)};
            auto hit=Scene::probe(item,m,{},centre+out*((r+1)/128.),out*(-1.),1);
            check(bool(hit));
            double e=std::abs(128*hit->distance-1);
            sum+=e;peak=std::max(e,peak);
            if(hollow) {
                auto inside=Scene::probe(item,m,{},centre,out,1);
                check(bool(inside));
                double d=std::abs(128*inside->distance-inner);
                sum+=d;peak=std::max(d,peak);
            }
        }
        double mean=sum/(rays*(1+hollow));
        std::cout<<"  "<<(&m==&base?"cube":"fit")<<" radial abs mean "<<mean<<" max "<<peak<<" cells\n";
        return mean;
    };
    double a=error(base),b=error(fitted);
    check(b<a);
    check(decodeAsset(encode(fitted)).chunks==fitted.chunks);
}
void fittedControls() {
    roundTest(25,true);roundTest(52,false);
    auto ramp=stamp(Profile::ramp,{12,12,3});
    check(std::abs(actualVolume(ramp)-216)<1.e-5 && linked(ramp)==1);
    Scene::Instance item{1,0,0,{},{Vec{},Vec{12./128,12./128,3./128}}};
    for(int i=1;i<192;++i) {
        double x=i/16.;
        auto hit=Scene::probe(item,ramp,{},{x/128.,.25,.01},{0,-1,0},1);
        check(hit && std::abs(128*hit->distance-(32-x))<1.e-5);
    }
    for(unsigned o=0;o<24;++o) {
        auto turn=stamp(Profile::ramp,{5,5,5},1,o);
        check(std::abs(actualVolume(turn)-62.5)<1.e-5);
    }
    for(int r=1;r<=3;++r) {
        auto quarter=stamp(Profile::fillet,{r,r,3});
        check(linked(quarter)==1);
        check(std::abs(actualVolume(quarter)-.75*std::numbers::pi*r*r)<1);
    }
    for(auto style:{Profile::tube,Profile::grip,Profile::ramp,Profile::diagonal,Profile::rim}) {
        bool refused=false;
        try {stamp(style,{4,3,4},5);}
        catch(const std::invalid_argument &){refused=true;}
        check(refused);
    }
    auto root=Path(__FILE__).parent_path().parent_path();
    for(std::string name:{"mug","stool","flower","stove"}) {
        auto path=root/"game/content/objects"/(name+"-g1.mvx");
        auto obj=open(path,{});
        auto image=obj.inspection();
        std::cout<<name<<" cells "<<obj.cells<<" shaped "<<image.shaped[0]<<" volume_cells "<<actualVolume(obj);
        check(decodeAsset(encode(obj)).chunks==obj.chunks);
        if(name!="stove") {
            auto n=linked(obj);
            std::cout<<" components "<<n;
            check(n==1);
        } else {
            auto old=open(root/"examples/Cast_iron_stove.mvx",{});
            unsigned changed=0;
            obj.each([&](Key k,unsigned v){
                auto before=old.at(k);
                check(before && before>>12==v>>12);
                changed+=before!=v;
            });
            check(obj.cells==old.cells && changed>0 && changed<10 && old.palette==obj.palette);
            std::cout<<" changed_words "<<changed;
        }
        std::cout<<'\n';
    }
}
