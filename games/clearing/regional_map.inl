// A generalised chart of the seed's regional plan. Text and the current
// observer stay separate from the terrain colours and drainage strokes.
static constexpr int chartSide=768;
unsigned chartSeed{};
std::vector<uint32_t> chartPixels;
void prepareRiverlands(const Terrain &t) {
    using R=spatial::Riverlands;
    using namespace spatial::geology_detail;
    R plan{t.world().regionSeed()};
    constexpr unsigned palette[]={
        0xbacbc7,0x789969,0x8da793,0x416f54,0x67915d,0xaab978,0x99a486,
        0x709d87,0x568c7e,0xc38c5e,0xcab975,0xc9c789,0x93b692,0x528da6};
    static_assert(std::size(palette)==R::count);
    constexpr int n=chartSide;
    chartPixels.resize(n*n);
    for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
        double x=(i+.5)*(4000./n)-2000,z=(j+.5)*(4000./n)-2000;
        auto p=plan.at(x,z);
        double fine=noise(x,z,62,plan.seed+710),shape=noise(x,z,310,plan.seed+711);
        double tone=.99+.064*shape+.021*fine+.038*(double(hash(i,j,plan.seed)>>24)/255.-.5);
        unsigned ink=palette[p.area];
        // Irregularly spaced tree, ridge, sedge and grass symbols.
        bool high=p.area==R::alpine || p.area==R::karst || p.area==R::badlands;
        bool woods=p.area==R::oldGrowth || p.area==R::mixed || p.area==R::wetWood || p.area==R::foothills;
        int step=high?54:woods?24:33;
        int u=i+(j/step%2)*step/2;
        unsigned h=hash(u/step,j/step,plan.seed+68);
        double a=(u%step+.5)/step-.5+.16*((h&255)/127.-1.);
        double b=(j%step+.5)/step-.5+.19*(((h>>8)&255)/127.-1.);
        double r=std::hypot(a,b);
        if(high && p.bank()>40 && (h>>27)>7) {
            double foot=.19+.075*(double((h>>16)&255)/255.);
            if(b<foot && b>1.31*std::abs(a)-.27) {
                tone*=a>0?.81:1.07;
                if(b<-.05+.043*std::sin(a*34) && p.area==R::alpine)ink=0xf0f0dc;
            }
        } else if(woods && (h>>27)>6 && p.bank()>35) {
            if(p.area==R::foothills || p.area==R::oldGrowth) {
                if((b<.18 && b>2.1*std::abs(a)-.28) || (b>.15 && b<.28 && std::abs(a)<.046))tone*=a<0?.79:.64;
            } else if(r<.19)tone*=a+b>-.1?.79:1.14;
        } else if(p.area==R::marsh && (h>>27)>9) {
            if(std::abs(b-.05*std::sin(14*a))<.038 && std::abs(a)<.31)tone*=.74;
        } else if((h>>28)>10 && r<.12 && std::abs(b-.66*std::abs(a))<.045)tone*=.84;
        if(p.bank()<9.) {
            ink=p.bank()<0?0x42849e:0xa2cacf;
            tone=1.+.042*fine+.026*shape;
            if(p.shore<-39. && std::abs(std::remainder(z+7*std::sin(x*.041),51.))<3.2 && fine>.04)tone+=.31;
        }
        auto byte=[&](unsigned n){return unsigned(std::clamp((n&255)*tone,0.,255.));};
        chartPixels[i+j*n]=(byte(ink>>16)<<16)|(byte(ink>>8)<<8)|byte(ink);
    }
    chartSeed=plan.seed;
}
void drawRiverlands(Game &g) {
    using R=spatial::Riverlands;
    R plan{g.terrain->world().regionSeed()};
    if(chartSeed!=plan.seed)prepareRiverlands(*g.terrain);
    constexpr auto bg=RGB(17,36,37),rule=RGB(58,85,79),panel=RGB(27,53,51),
        gold=RGB(245,199,120),soft=RGB(168,196,179),paper=RGB(249,243,218),mint=RGB(123,218,192);
    auto box=[&](int x,int y,int w,int h,COLORREF colour) {
        RECT r{x,y,x+w,y+h};
        SetDCBrushColor(dc,colour);
        FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    };
    auto text=[&](int x,int y,COLORREF colour,const char *str) {
        SetTextColor(dc,colour);
        TextOutA(dc,x,y,str,int(std::strlen(str)));
    };
    auto centre=[&](int x,int y,COLORREF colour,const char *str,bool halo=false) {
        SIZE size{};
        GetTextExtentPoint32A(dc,str,int(std::strlen(str)),&size);
        int left=x-size.cx/2,top=y-size.cy/2;
        if(halo)for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i)if(i || j)
            text(left+i,top+j,RGB(40,61,48),str);
        text(left,top,colour,str);
    };
    auto type=[&](int size,bool serif) {
        return CreateFontA(-size,0,0,0,serif?FW_BOLD:FW_SEMIBOLD,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,
                           0,serif?"Georgia":"Segoe UI");
    };
    auto names=type(15,true),headline=type(40,true),small=type(13,false);
    auto here=g.player.eye;
    auto area=plan.at(here.x,here.z).area;
    auto mx=[](double x){return 276+int(std::round(x*.128));};
    auto mz=[](double z){return 284+int(std::round(z*.128));};
    int px=mx(here.x),py=mz(here.z);
    box(0,0,1024,576,bg);
    box(19,27,514,514,soft);
    BITMAPINFO map{};
    map.bmiHeader={sizeof(BITMAPINFOHEADER),chartSide,-chartSide,1,32,BI_RGB,0,0,0,0,0};
    SetStretchBltMode(dc,HALFTONE);
    SetBrushOrgEx(dc,0,0,nullptr);
    StretchDIBits(dc,20,28,512,512,0,0,chartSide,chartSide,chartPixels.data(),&map,DIB_RGB_COLORS,SRCCOPY);
    auto prev=SelectObject(dc,names);
    for(int i=0;i<R::count;++i) {
        auto &label=R::labels[i];
        int x=mx(label.x),y=mz(label.z);
        if(i==R::mixed)y-=8;
        if(i==R::karst){x+=11;y+=8;}
        if(i==R::foothills)y-=12;
        if(std::abs(px-x)<66 && std::abs(py-y)<21)y+=py<y?21:-21;
        if(i==R::oldGrowth) {
            centre(x,y-9,paper,"Old-growth",true);centre(x,y+8,paper,"Forest",true);
        } else centre(x,y,paper,label.name,true);
    }
    // Brass sight with a light centre against dark and pale districts.
    auto ring=[&](int r,COLORREF c) {
        SetDCBrushColor(dc,c);
        Ellipse(dc,px-r,py-r,px+r+1,py+r+1);
    };
    auto brush=SelectObject(dc,GetStockObject(DC_BRUSH)),pen=SelectObject(dc,GetStockObject(NULL_PEN));
    ring(9,bg);ring(7,gold);ring(4,bg);ring(2,paper);
    SelectObject(dc,pen);SelectObject(dc,brush);
    SelectObject(dc,small);
    text(20,6,soft,"REGIONAL MAP");
    text(391,6,soft,"4 km  x  4 km");
    text(503,6,gold,"N");
    box(523,9,1,11,gold);
    for(int j=0;j<5;++j)box(523-j,7+j,1+2*j,1,gold);
    box(20,553,128,2,paper);
    for(int i=0;i<=4;++i)box(20+32*i,549,1,7,paper);
    text(158,545,paper,"1 km");
    text(343,545,soft,"Click the map to fly there");
    // Survey and travel controls stay outside the region labels.
    char buf[100];
    std::snprintf(buf,sizeof(buf),"FIELD ATLAS     /     SEED %u",plan.seed);
    text(569,29,mint,buf);
    text(948,29,gold,g.terrain->paused?"Paused":"Live");
    SelectObject(dc,headline);
    text(566,52,paper,"Riverlands");
    SelectObject(dc,font);
    box(568,118,426,43,panel);
    box(568,118,3,43,gold);
    text(586,129,gold,R::labels[area].name);
    std::snprintf(buf,sizeof(buf),"X %.0f    Z %.0f m",here.x,here.z);
    text(817,129,paper,buf);
    SelectObject(dc,small);
    text(569,184,mint,"RIVER AND RIDGE");
    box(707,192,287,1,rule);
    auto key=[&](int x,int y,const char *k,const char *name) {
        int w=std::strlen(k)>1?52:26;
        box(x,y,w,24,panel);
        centre(x+w/2,y+12,gold,k);
        text(x+w+10,y+2,paper,name);
    };
    SelectObject(dc,font);
    key(569,213,"A","Alpine overlook");key(788,213,"O","Old-growth forest");
    key(569,245,"R","River bend");key(788,245,"B","Badlands");
    key(569,277,"L","Lake shore");key(788,277,"W","Marsh");
    SelectObject(dc,small);
    text(569,315,mint,"ON FOOT");
    box(644,323,350,1,rule);
    SelectObject(dc,font);
    key(569,337,"G","Prairie");key(788,337,"T","Marsh edge");
    key(569,367,"E","Meadows");key(788,367,"F","Forest floor");
    key(569,397,"S","Dry steppe");key(788,397,"J","Reed Hollow");
    SelectObject(dc,small);
    text(569,434,soft,"1 - 9   West       PgUp   East       M   Crown Massif       Home   Vista");
    text(569,468,soft,"Blue marks the river, lake and tributaries at their initial level.");
    box(569,501,425,1,rule);
    SelectObject(dc,font);
    key(569,520,"Tab","Layers");key(720,520,"P",g.terrain->paused?"Resume":"Pause");key(859,520,"Esc","Return");
    SelectObject(dc,prev);
    DeleteObject(headline);DeleteObject(names);DeleteObject(small);
}
