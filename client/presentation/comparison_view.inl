void comparisonLink(bool returning) {
    using UI=shared::SharedPlay;
    caption(UI::linkX,returning?14:UI::linkY,returning?"0    Return to last position":"0    Visit size comparison",
            RGB(135,242,211),UI::linkWidth);
}
void drawComparison(Game &g,Vulkan &renderer,const Walker &w) {
    using S=shared::SizeComparison;
    auto pos=w.eye-S::origin;
    static const bool traceMotion=std::getenv("ASLW_MOTION_TRACE")!=nullptr;
    if(traceMotion) {
        auto us=std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        std::cout<<"Motion "<<us<<" "<<(g.keys['W']-g.keys['S'])<<" "
                 <<std::llround(1e6*g.player.eye.z)<<" "<<std::llround(1e6*w.eye.z)<<'\n';
    }
    auto f=w.forward();
    preview::Camera camera{};
    camera.daylight=4; // isolated off-map scene, no terrain paging or atlas queries
    for(int k=0;k<3;++k){camera.eye[k]=float(pos[k]);camera.forward[k]=float(f[k]);}
    std::array<preview::WindTrail,16> peers{};
    unsigned count=g.session->surveyors(peers,*g.terrain);
    beginHud(renderer.draw(camera,{},{peers.data(),count},{1,0,0},{},{},&shared::WorkshopScene::comparison()));
    if(!g.show)return;
    constexpr auto mint=RGB(143,239,211),ivory=RGB(250,245,228),gold=RGB(255,203,127);
    comparisonLink(true);
    caption(14,14,"SIZE COMPARISON     /     16 m x 16 m",mint);
    caption(14,78,"O    Inspect next authored object",mint);
    auto &scene=shared::AuthoredScene::installed();
    if(auto target=scene.target(pos,f)) {
        auto &d=scene.definitions.at(target->definition);
        auto material=target->word&4095;
        char info[192];
        std::snprintf(info,sizeof(info),"#%u   %s    /    %s    /    %.2f cm3 in object",
            target->id,d.file.c_str(),d.object.labels.at(material).c_str(),1.e6*d.cubicMetres.at(material));
        caption(14,110,info,gold);
    }
    int selected=-1;
    for(unsigned i=0;i<=9;i++)if(S::view(i).eye==w.eye)selected=int(i);
    if(selected>=1 && selected<=8) {
        auto &b=S::blocks[selected-1];
        char title[96];
        if(selected<=3)std::snprintf(title,sizeof(title),"Cube %d    /    %s per side",selected,b.label);
        else std::snprintf(title,sizeof(title),"Cube %d    /    %s per side    /    %.6g mm",selected,b.label,b.side*1000);
        caption(14,46,title,ivory);
    } else if(selected==9) {
        char title[96];
        std::snprintf(title,sizeof(title),"Small set    /    %s to %.6g mm",S::blocks.front().label,S::blocks[3].side*1000);
        caption(14,46,title,ivory);
    } else caption(14,46,"One metre floor grid    /    Cubes share a front edge",ivory);
    caption(14,489,"WASD  Walk     Shift  Faster     Drag  Look     H  Hide labels     Click a size or use its key",ivory);

    // Project leaders from the common top/front edge. Suppress overlapping
    // labels when viewed from the end of the bench.
    Vec right{std::cos(w.yaw),0,-std::sin(w.yaw)},up=cross(f,right);
    std::array<int,8> occupied{};
    unsigned labels=0;
    for(int i=7;i>=0;--i) {
        if(selected>=1 && selected<=8)break;
        auto &b=S::blocks[i];
        bool group=i<4 && length(pos-Vec{-1.94,0,0})>.25;
        if(group && i!=3)continue;
        Vec delta=Vec{b.x,b.side,0}-pos;
        double z=dot(delta,f);
        if(z<=.0001)continue;
        double zoom=(974.*layoutWidth/width)/z;
        int x=int(layoutWidth*.5+zoom*dot(delta,right));
        int y=int(layoutHeight*.5-zoom*dot(delta,up));
        if(x<18 || x>1006 || y<141 || y>479)continue;
        int labelX=std::clamp(x-(group?62:0),55,969);
        bool crowded=false;
        for(unsigned j=0;j<labels;++j)crowded|=std::abs(occupied[j]-labelX)<82;
        if(crowded)continue;
        occupied[labels++]=labelX;
        auto pen=CreatePen(PS_SOLID,1,RGB(235,226,192));
        auto old=SelectObject(dc,pen);
        MoveToEx(dc,x,y-4,nullptr);LineTo(dc,labelX,y-33);
        SelectObject(dc,old);DeleteObject(pen);
        caption(labelX-37,y-61,group?"Small set":b.label,ivory,74);
    }
    for(int i=0;i<10;i++) {
        char text[32];
        if(i<8)std::snprintf(text,sizeof(text),"%d   %s",i+1,S::blocks[i].label);
        else std::snprintf(text,sizeof(text),"%s",i==8?"9   Small":"Space  All");
        int x=12+i*100;
        caption(x,528,text,selected==(i+1)%10?gold:ivory,96);
        auto rgb=i<8?S::blocks[i].rgb:0x86ebcd;
        RECT strip{x,556,x+96,selected==(i+1)%10?562:559};
        auto brush=CreateSolidBrush(RGB(rgb>>16,(rgb>>8)&255,rgb&255));
        FillRect(dc,&strip,brush);DeleteObject(brush);
    }
}
