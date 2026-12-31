// A temporary survey at 8 m intervals. Reuse the eastern packet even if
// the observer is too far away for the detailed landscape to be resident.
static constexpr int mapSide=500;
static constexpr Vec biomeColours[]={{210,222,226},{49,117,126},{71,150,92},{202,120,65},{195,183,90}};
std::vector<uint32_t> surveyPixels;
static constexpr Vec habitatColours[]={{209,226,236},{126,152,150},{44,114,108},{85,152,83},{89,187,156},
    {213,182,97},{191,126,74},{165,179,102},{54,142,193}};
static constexpr const char *habitatNames[]={"Alpine","Cold heath","Pine forest","Mixed forest","Wet meadow",
                                      "Grassland","Dry scrub","Open woods","River margin"};
static constexpr const char *reliefLabel(Uplands::Recipe recipe) {
    using Recipe=Uplands::Recipe;
    switch(recipe) {
    case Recipe::authored: return "Authored";
    case Recipe::uplift: return "Uplift only";
    case Recipe::incised: return "Incised";
    case Recipe::rugged: return "Rugged";
    case Recipe::wild: return "Wild";
    }
    return "Unknown relief";
}
void prepareSurveyMap(const Terrain &t) {
    constexpr int n=mapSide;
    auto &land=t.world();
    std::vector<float> heights(n*n);
    auto pos=[](int i){return -1996.+8*i;};
    auto east=[](double x,double z){return Uplands::contains({x,0,z});};
    for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
        double x=pos(i),z=pos(j);
        heights[i+j*n]=float(east(x,z)?
            t.uplands->overview((int(x)-Uplands::Map::x0)/4,(int(z)-Uplands::Map::z0)/4):
            land.relief(x,z));
    }
    auto rgb=[](Vec c,double lum) {
        auto byte=[lum](double v){return uint32_t(std::clamp(v*lum,1.,255.));};
        return (byte(c.x)<<16)|(byte(c.y)<<8)|byte(c.z);
    };
    auto mix=[](Vec a,Vec b,double f){return a+(b-a)*std::clamp(f,0.,1.);};
    bool divided=t.uplands->divided();
    formations::Biomes biomes;
    if(divided) {
        std::array<int,biomes.side*biomes.side> count{};
        for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
            int k=(2*i+1)*biomes.side/(2*n)+(2*j+1)*biomes.side/(2*n)*biomes.side;
            biomes.elevation[k]+=heights[i+n*j];++count[k];
        }
        for(size_t i=0;i<count.size();++i)biomes.elevation[i]/=count[i];
    }
    surveyPixels.resize((divided?7:land.organic()?6:3)*n*n);
    for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
        int k=i+j*n;
        double x=pos(i),z=pos(j),h=heights[k];
        double dx=heights[k+(i<n-1)]-heights[k-(i>0)];
        double dz=heights[k+n*(j<n-1)]-heights[k-n*(j>0)];
        double shade=.9+.57*(dx+dz)/std::sqrt(220+2*(dx*dx+dz*dz));
        auto region=land.organic()?land.habitat(x,z,h):land.territory(x,z);
        auto tint=mix({62,116,103},{174,184,118},(h-15)/92);
        tint=mix(tint,{196,150,102},(h-105)/55);
        tint=mix(tint,{239,235,212},(h-160)/88);
        auto weather=mix({216,152,83},{65,150,116},(region.moisture-.22)*1.8);
        weather=mix(weather,{170,201,225},(.52-region.warmth)*2.);
        auto zone=east(x,z)?Vec{222,159,89}:region.influence>0?Vec{90,188,156}:Vec{99,117,133};
        bool grid=!land.organic() && (i%125==0 || j%125==0);
        surveyPixels[k]=rgb(tint,shade*(grid?.86:1.));
        if(divided)surveyPixels[k+6*n*n]=rgb(biomeColours[biomes.at(land.regionSeed(),x,z)],.55+.46*shade);
        surveyPixels[k+n*n]=rgb(weather,(.64+.4*shade)*(1.-.54*region.mixing));
        surveyPixels[k+2*n*n]=rgb(zone,(.42+.55*shade)*(grid?.83:1.));
        if(land.organic()) {
            surveyPixels[k+n*n]=rgb(habitatColours[region.id],.53+.5*shade);
            surveyPixels[k+3*n*n]=rgb(weather,.58+.47*shade);
            // Rock at the upper solid (or the sheet's first layer).
            auto m=east(x,z)?Rock((t.uplands->baseWord((int(x)-320)/4,(int(z)-384)/4)>>16)&15):
                land.sample(int(x),land.surface(int(x),int(z))-1,int(z));
            constexpr Vec rocks[]={{45,50,60},{129,139,78},{222,191,120},{142,157,161},{175,87,65},
                {103,108,126},{218,206,177},{201,139,95},{105,127,154},{61,55,68},{205,107,38},{50,50,50}};
            surveyPixels[k+4*n*n]=rgb(rocks[unsigned(m)],.48+.54*shade);
        }
    }
}
void drawSurveyMap(Game &g) {
    if(g.mapLayer==7){drawRiverlands(g);return;}
    auto &land=g.terrain->world();
    if(surveyPixels.empty())prepareSurveyMap(*g.terrain);
    constexpr auto paper=RGB(240,239,215),mint=RGB(126,225,192),amber=RGB(255,200,120);
    auto fill=[&](int x,int y,int w,int h,COLORREF c) {
        RECT rect{x,y,x+w,y+h};
        SetDCBrushColor(dc,c);
        FillRect(dc,&rect,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    };
    auto label=[&](int x,int y,COLORREF c,const char *s) {
        SetTextColor(dc,c);
        TextOutA(dc,x,y,s,int(std::strlen(s)));
    };
    constexpr auto deep=RGB(16,31,33),rule=RGB(58,83,80);
    fill(0,0,1024,576,deep);
    fill(23,35,502,502,rule);
    BITMAPINFO map{};
    map.bmiHeader={sizeof(BITMAPINFOHEADER),mapSide,-mapSide,1,32,BI_RGB,0,0,0,0,0};
    SetStretchBltMode(dc,HALFTONE);
    SetBrushOrgEx(dc,0,0,nullptr);
    if(g.mapLayer==5) {
        // Match the J camera looking along -Z, with +X on screen left.
        // Sample the same triangle, bed and horizontal stage as Terrain.
        using Pool=Uplands::Basin;
        auto &w=*g.terrain->uplands->hollow;
        for(int y=0;y<mapSide;++y)for(int x=0;x<mapSide;++x) {
            double u=std::clamp((489.5-x)/15.,0.,31.99999);
            double v=std::clamp((y-9.5)/15.,0.,31.99999);
            int i=int(u),j=int(v),a=i+j*Pool::n;
            u-=i;v-=j;
            auto &h=w.heights;
            double bed=((1.-std::max(u,v))*h[a]+std::abs(u-v)*h[a+(u>v?1:Pool::n)]
                       +std::min(u,v)*h[a+Pool::n+1])/16.;
            double depth=w.stage(2*(i+j*32)+(v>u))-bed;
            unsigned tone=unsigned(std::clamp((bed-82)*13.,0.,150.));
            unsigned blue=unsigned(std::clamp(depth*60.,0.,89.));
            surveyPixels[(5*mapSide+y)*mapSide+x]=depth>0?0x27c0dc-blue*256:
                ((41+tone)<<16)|((77+tone/2)<<8)|(74+tone/4);
        }
    }
    StretchDIBits(dc,24,36,mapSide,mapSide,0,0,mapSide,mapSide,
                  surveyPixels.data()+mapSide*mapSide*g.mapLayer,&map,DIB_RGB_COLORS,SRCCOPY);
    if(g.mapLayer==5) {
        using Pool=Uplands::Basin;
        auto &water=*g.terrain->uplands->hollow;
        auto coord=[](int i){return 15*i+10;};
        auto plot=[&](int k,int r,COLORREF c) {
            fill(24+coord(Pool::width-k%Pool::n)-r,36+coord(k/Pool::n)-r,2*r+1,2*r+1,c);
        };
        if(water.partitioned())for(int i=Pool::span;i<Pool::width;i+=Pool::span) {
            for(int j=0;j<480;j+=6) {
                fill(24+coord(i),46+j,1,3,RGB(190,213,194));
                fill(34+j,36+coord(i),3,1,RGB(190,213,194));
            }
        }
        for(int k:water.sinks)plot(k,4,paper);
        for(int k:water.trench)plot(k,5,RGB(243,130,90));
        for(int k:water.path(water.receiver()))plot(k,3,mint);
        if(water.receiver()>=0)plot(water.receiver(),7,RGB(49,223,255));
        plot(water.source,7,amber);
    }
    if(land.organic()){
        constexpr const char *layers[]={"01    /    Relief","02    /    Habitats","03    /    Terrain coverage","04    /    Climate tendencies","05    /    Surface material","06    /    Reed Hollow","07    /    Major biomes"};
        label(24,9,mint,layers[g.mapLayer]);
    } else label(24,9,mint,g.mapLayer==0?"01    /    Relief":g.mapLayer==1?"02    /    Territory plan":"03    /    Terrain coverage");
    label(349,9,paper,g.mapLayer==5?"128 m      Top is -Z":"4 x 4 km      Top is -Z");
    fill(24,552,125,3,paper);fill(24,548,2,7,paper);fill(147,548,2,7,paper);
    label(158,541,paper,g.mapLayer==5?"33 m":"1 km");
    label(276,541,mint,"Tab    Change map      Esc    Return");
    auto eye=g.player.eye;
    int hereX=24+int((eye.x+2000)/8),hereY=36+int((eye.z+2000)/8);
    if(!land.organic() && g.mapLayer==1)for(int j=0;j<4;++j)for(int i=0;i<4;++i) {
        auto reg=land.territory(-1500+i*1000,-1500+j*1000);
        SIZE size{};
        GetTextExtentPoint32A(dc,reg.name,int(std::strlen(reg.name)),&size);
        int x=24+62+i*125-size.cx/2,y=36+52+j*125;
        if(hereX>x-12 && hereX<x+size.cx+12 && std::abs(hereY-y-10)<20)y+=(hereY<y+10?23:-23);
        fill(x-5,y-2,size.cx+10,24,deep);
        label(x,y,paper,reg.name);
    }
    auto marker=[&](Vec p,const char *s,COLORREF c) {
        int x=24+int((p.x+2000)/8),y=36+int((p.z+2000)/8);
        int half=std::strlen(s)>1?17:10;
        if(std::abs(hereX-x)<half+7 && std::abs(hereY-y)<18)x+=half+18;
        fill(x-half,y-10,half*2,21,deep);
        label(x-half+5,y-10,c,s);
    };
    if(!g.mapLayer) {
        for(unsigned i=0;i<6;++i)marker(land.westView(i).eye,i==5?"6-9":std::to_string(i+1).c_str(),paper);
        marker({862,0,992},"F",mint);
        marker({1088,0,1152},"T",mint);
        if(land.organic())marker({1184,0,1468},"J",amber);
        if(g.terrain->uplands->divided())marker({600,0,1110},"M",paper);
    }
    if(g.mapLayer!=5){fill(hereX-5,hereY-5,11,11,deep);fill(hereX-3,hereY-3,7,7,amber);}
    char text[128];
    std::snprintf(text,sizeof(text),"FIELD ATLAS     /     Seed %u",land.regionSeed());
    label(558,34,mint,text);
    auto zone=land.organic()?land.habitat(eye.x,eye.z,g.terrain->eastern(eye)?g.terrain->uplands->top(eye.x,eye.z):land.relief(eye.x,eye.z)):land.territory(eye.x,eye.z);
    std::snprintf(text,sizeof(text),"You    X %.0f    Z %.0f m     /    %s",eye.x,eye.z,zone.name);
    label(558,65,amber,text);
    fill(558,101,439,1,rule);
    label(558,117,mint,"WESTERN ROUTE     /     Press a number to visit");
    for(unsigned i=0;i<Geology::westViews;++i) {
        int py=151+int(i)*29;
        label(559,py,amber,std::to_string(i+1).c_str());
        label(590,py,paper,land.westView(i).name);
    }
    label(790,151,mint,"PgUp    Eastern Ranges");
    label(790,180,paper,"Then Space    Dry Fork");
    label(790,209,paper,"Or Tab    High Tarns");
    label(790,238,mint,"Home    Central vista");
    if(land.organic())label(790,274,amber,"J     Reed Hollow");
    if(g.terrain->uplands->divided()){
        label(790,306,mint,"M    Crown Massif");
        label(790,334,paper,land.riverlands()?"Riverlands":reliefLabel(g.terrain->uplands->profile()));
        if(g.mapLayer==5)label(790,370,paper,"Dashes    32 m regions");
    }
    fill(558,419,439,1,rule);
    if(g.mapLayer==0) {
        label(558,441,paper,"Broad relief at 8 m intervals. Caves lie below this view.");
        label(558,470,mint,land.organic()?"F    Dry Fork      T    High Tarns      J    Reed Hollow":"F    Dry Fork         T    High Tarns");
    } else if(g.mapLayer==5) {
        label(558,434,paper,"Gold source    Cyan receiver    White sinks");
        label(558,459,mint,"Mint spill path    Coral cut plan    Blue water");
        label(558,484,paper,"J   Visit    /    Matches J view    /    Left is +X");
    } else if(g.mapLayer==6) {
        for(int i=0;i<5;++i) {
            Vec c=biomeColours[i];
            int x=558+148*(i%3),y=431+(i/3)*24;
            fill(x,y+5,11,11,RGB(int(c.x),int(c.y),int(c.z)));
            label(x+17,y,paper,formations::Biomes::names[i]);
        }
        label(558,484,mint,"Broad climate    /    See 02 for local habitat");
    } else if(g.mapLayer==4) {
        label(558,434,paper,"Green soil    Red clay    Gold sand    Grey gravel");
        label(558,464,paper,"Blue granite    Cream limestone    Ochre sandstone");
    } else if(g.mapLayer==1 && land.organic()) {
        for(int i=0;i<9;++i) {
            Vec c=habitatColours[i];
            int x=558+148*(i%3),y=431+(i/3)*24;
            fill(x,y+5,11,11,RGB(int(c.x),int(c.y),int(c.z)));
            label(x+17,y,paper,habitatNames[i]);
        }
    } else if(g.mapLayer==3) {
        label(558,441,paper,"Cold blue    Humid green    Dry ochre");
        label(558,470,mint,"Generation tendencies at surface height");
    } else if(g.mapLayer==1) {
        label(558,441,paper,"Warmth and moisture guide the regional plan.");
        label(558,470,mint,"Darker bands mark overlapping influences.");
    } else {
        label(558,441,paper,"Western geology     /     Eastern sheet     /     Earlier sites");
        fill(558,470,117,7,RGB(90,188,156));fill(716,470,113,7,RGB(222,159,89));fill(870,470,105,7,RGB(99,117,133));
    }
    label(558,514,amber,g.terrain->paused?"Paused    /    P resumes time":"Live    /    P pauses time");
}
