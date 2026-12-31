// A temporary survey at 8 m intervals. Reuse the eastern packet even if
// the observer is too far away for the detailed landscape to be resident.
static constexpr int mapSide=500;
std::vector<uint32_t> surveyPixels;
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
    surveyPixels.resize(3*n*n);
    for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
        int k=i+j*n;
        double x=pos(i),z=pos(j),h=heights[k];
        double dx=heights[k+(i<n-1)]-heights[k-(i>0)];
        double dz=heights[k+n*(j<n-1)]-heights[k-n*(j>0)];
        double shade=.9+.57*(dx+dz)/std::sqrt(220+2*(dx*dx+dz*dz));
        auto region=land.territory(x,z);
        auto tint=mix({62,116,103},{174,184,118},(h-15)/92);
        tint=mix(tint,{196,150,102},(h-105)/55);
        tint=mix(tint,{239,235,212},(h-160)/88);
        auto weather=mix({216,152,83},{65,150,116},(region.moisture-.22)*1.8);
        weather=mix(weather,{170,201,225},(.52-region.warmth)*2.);
        auto zone=east(x,z)?Vec{222,159,89}:region.influence>0?Vec{90,188,156}:Vec{99,117,133};
        bool grid=(i%125==0 || j%125==0);
        surveyPixels[k]=rgb(tint,shade*(grid?.86:1.));
        surveyPixels[k+n*n]=rgb(weather,(.64+.4*shade)*(1.-.54*region.mixing));
        surveyPixels[k+2*n*n]=rgb(zone,(.42+.55*shade)*(grid?.83:1.));
    }
}
void drawSurveyMap(Game &g) {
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
    StretchDIBits(dc,24,36,mapSide,mapSide,0,0,mapSide,mapSide,
                  surveyPixels.data()+mapSide*mapSide*g.mapLayer,&map,DIB_RGB_COLORS,SRCCOPY);
    label(24,9,mint,g.mapLayer==0?"01    /    Relief":g.mapLayer==1?"02    /    Territory plan":"03    /    Terrain coverage");
    label(349,9,paper,"4 x 4 km      Top is -Z");
    fill(24,552,125,3,paper);fill(24,548,2,7,paper);fill(147,548,2,7,paper);
    label(158,541,paper,"1 km");
    label(276,541,mint,"Tab    Change map      Esc    Return");
    auto eye=g.player.eye;
    int hereX=24+int((eye.x+2000)/8),hereY=36+int((eye.z+2000)/8);
    if(g.mapLayer==1)for(int j=0;j<4;++j)for(int i=0;i<4;++i) {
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
    }
    fill(hereX-5,hereY-5,11,11,deep);fill(hereX-3,hereY-3,7,7,amber);
    char text[128];
    std::snprintf(text,sizeof(text),"FIELD ATLAS     /     Seed %u",land.regionSeed());
    label(558,34,mint,text);
    auto zone=land.territory(eye.x,eye.z);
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
    fill(558,419,439,1,rule);
    if(g.mapLayer==0) {
        label(558,441,paper,"Broad relief at 8 m intervals. Caves lie below this view.");
        label(558,470,mint,"F    Dry Fork         T    High Tarns");
    } else if(g.mapLayer==1) {
        label(558,441,paper,"Warmth and moisture guide the regional plan.");
        label(558,470,mint,"Darker bands mark overlapping influences.");
    } else {
        label(558,441,paper,"Western geology     /     Eastern sheet     /     Earlier sites");
        fill(558,470,117,7,RGB(90,188,156));fill(716,470,113,7,RGB(222,159,89));fill(870,470,105,7,RGB(99,117,133));
    }
    label(558,514,amber,g.terrain->paused?"Paused    /    P resumes time":"Live    /    P pauses time");
}
