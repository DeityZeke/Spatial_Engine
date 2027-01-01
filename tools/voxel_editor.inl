// Win32 authoring view. Each face in the pick buffer refers to an occupied
// cell and a signed side. Paint, remove and add all edit the same MVX blocks.
struct Panel {
    struct Side {Key p; int axis,sign; unsigned color;};
    struct Edit {Key p;unsigned before;};
    HWND window{},resolution{},solid{},up{},rebuild{},undo{},saveAs{};
    HFONT font{};
    Object model;
    Path source;
    Options options;
    std::vector<Side> sides;
    std::vector<Edit> history;
    std::vector<unsigned> pixels,ids;
    Vec center{};
    double span=1,yaw=.54,tilt=.32,zoom=1;
    int width{},height{},lastX{},lastY{};
    bool orbit{},dirty{};
    unsigned brush=11;
    static constexpr int top=60,bottom=98;
    enum {Import=1,Create,Save,Rebuild,Undo,Home};
    void controls() {
        font=CreateFontW(-16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                         OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,0,L"Segoe UI");
        auto control=[&](const wchar_t *type,const wchar_t *text,int x,int w,int id,DWORD style=0) {
            auto child=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,x,14,w,
                std::wstring_view(type)==L"COMBOBOX"?250:32,window,reinterpret_cast<HMENU>(INT_PTR(id)),
                GetModuleHandleW(nullptr),nullptr);
            SendMessageW(child,WM_SETFONT,WPARAM(font),TRUE);
            return child;
        };
        control(L"BUTTON",L"Import / Open",14,122,Import);
        control(L"BUTTON",L"New",143,60,Create);
        saveAs=control(L"BUTTON",L"Save MVX...",210,106,Save);
        undo=control(L"BUTTON",L"Undo",323,62,Undo);
        control(L"BUTTON",L"Fit",392,52,Home);
        control(L"STATIC",L"Longest side",468,99,0,SS_CENTERIMAGE);
        resolution=control(L"COMBOBOX",L"",566,73,0,CBS_DROPDOWNLIST);
        for(unsigned size:{16u,32u,48u,64u,96u,128u,160u,192u,options.cells}) {
            auto txt=std::to_wstring(size);
            int i=int(SendMessageW(resolution,CB_FINDSTRINGEXACT,-1,LPARAM(txt.c_str())));
            if(i<0)i=int(SendMessageW(resolution,CB_ADDSTRING,0,LPARAM(txt.c_str())));
            SendMessageW(resolution,CB_SETITEMDATA,i,size);
            if(size==options.cells)SendMessageW(resolution,CB_SETCURSEL,i,0);
        }
        solid=control(L"BUTTON",L"Fill interior",653,112,0,BS_AUTOCHECKBOX);
        up=control(L"BUTTON",L"Z up",774,69,0,BS_AUTOCHECKBOX);
        SendMessageW(solid,BM_SETCHECK,options.fill,0);
        SendMessageW(up,BM_SETCHECK,options.zUp,0);
        rebuild=control(L"BUTTON",L"Voxelize",848,102,Rebuild);
    }
    static std::vector<Side> boundary(const Object &m) {
        std::vector<Side> result;
        m.each([&](Key p,unsigned color) {
            for(int axis=0;axis<3;++axis)for(int sign:{-1,1}) {
                Key q=p;q[axis]+=sign;
                if(!m.at(q)) {
                    if(result.size()>=1500000)throw std::runtime_error("Too many faces for preview. Reduce the resolution");
                    result.push_back({p,axis,sign,color});
                }
            }
        });
        return result;
    }
    void invalidate() {
        ids.clear();
        EnableWindow(undo,!history.empty());
        EnableWindow(saveAs,model.cells!=0);
        EnableWindow(rebuild,!source.empty() && extension(source)!=".mvx");
        InvalidateRect(window,nullptr,FALSE);
    }
    void fit() {
        Key lo{256,256,256},hi{-256,-256,-256};
        for(auto &s:sides)for(int i=0;i<3;++i){lo[i]=std::min(lo[i],s.p[i]);hi[i]=std::max(hi[i],s.p[i]);}
        center={(hi[0]+lo[0]+1)*.5,(hi[1]+lo[1]+1)*.5,(hi[2]+lo[2]+1)*.5};
        span=std::max({4,hi[0]-lo[0]+1,hi[1]-lo[1]+1,hi[2]-lo[2]+1});
        zoom=1;
        invalidate();
    }
    void replace(Object m,Path file) {
        if(m.cells && m.inspection().cells[0]!=m.cells)throw std::runtime_error("Invalid MVX cell count");
        auto faces=boundary(m);
        model=std::move(m);
        sides=std::move(faces);
        source=std::move(file);
        history.clear();dirty=false;
        SetWindowTextW(window,L"Make Voxel Object");
        fit();
    }
    bool discard() const {
        return !dirty || MessageBoxW(window,L"Discard unsaved cell edits?",L"Make Voxel Object",
                                      MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES;
    }
    Path choose(bool output) {
        wchar_t buffer[32768]{};
        OPENFILENAMEW file{};
        file.lStructSize=sizeof(file);
        file.hwndOwner=window;
        file.lpstrFile=buffer;
        file.nMaxFile=32768;
        file.lpstrTitle=output?L"Save editable voxel object":L"Open a mesh or a saved voxel object";
        file.lpstrFilter=output?L"Microvoxel object (*.mvx)\0*.mvx\0":
            L"Mesh or voxel object\0*.obj;*.fbx;*.blend;*.glb;*.gltf;*.stl;*.ply;*.mvx\0"
            L"Wavefront OBJ\0*.obj\0FBX or Blender\0*.fbx;*.blend\0Voxel object\0*.mvx\0";
        file.lpstrDefExt=output?L"mvx":nullptr;
        file.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_EXPLORER|
                   (output?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
        if(output?GetSaveFileNameW(&file):GetOpenFileNameW(&file))return buffer;
        return {};
    }
    void command(int id) {
        if(id==Home){fit();return;}
        if(id==Undo && !history.empty()) {
            auto e=history.back();
            change(e.p,e.before,false);
            history.pop_back();invalidate();
        } else if(id==Save && model.cells) {
            auto path=choose(true);
            if(path.empty())return;
            save(model,path,true);dirty=false;invalidate();
            SetWindowTextW(window,(L"Make Voxel Object   |   Saved "+path.filename().wstring()).c_str());
        } else if(id==Create && discard()) {
            Object m;m.put({0,0,0},brush);
            replace(std::move(m),{});
        } else if(id==Import || id==Rebuild) {
            auto path=id==Import?choose(false):source;
            if(path.empty() || !discard())return;
            Options cfg;
            auto row=SendMessageW(resolution,CB_GETCURSEL,0,0);
            cfg.cells=unsigned(SendMessageW(resolution,CB_GETITEMDATA,row,0));
            cfg.fill=SendMessageW(solid,BM_GETCHECK,0,0)==BST_CHECKED;
            cfg.zUp=SendMessageW(up,BM_GETCHECK,0,0)==BST_CHECKED;
            cfg.material=brush;
            auto cursor=SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(32514)));
            try {replace(load(path,cfg),path);}
            catch(...) {SetCursor(cursor);throw;}
            SetCursor(cursor);
            options=cfg;
        }
    }
    void change(Key p,unsigned color,bool record=true) {
        unsigned before=model.at(p);
        if(color==before || (!color && model.cells==1))return;
        model.put(p,color);
        try {
            auto updated=boundary(model);
            if(record)history.push_back({p,before});
            sides=std::move(updated);
        } catch(...) {model.put(p,before);throw;}
        SetWindowTextW(window,L"Make Voxel Object");
        dirty=true;invalidate();
    }
    void pick(int x,int y,WPARAM flags) {
        if(y>=top+height+10 && y<top+height+43 && x>=18 && x<18+16*33) {
            brush=1+(x-18)/33;invalidate();return;
        }
        y-=top;
        if(x<0 || y<0 || x>=width || y>=height || ids.empty())return;
        auto id=ids[y*width+x];
        if(!id)return;
        auto face=sides[id-1];
        if(flags&MK_CONTROL)change(face.p,0);
        else if(flags&MK_SHIFT)change(face.p,brush);
        else {face.p[face.axis]+=face.sign;change(face.p,brush);}
    }
    // Sort exposed unit faces along an orthographic ray. Every picked
    // pixel stores the same face index that produced its visible colour.
    void draw(HDC dc) {
        RECT rc{};
        GetClientRect(window,&rc);
        width=rc.right;height=rc.bottom-top-bottom;
        if(width<1 || height<1 || double(width)*height>24000000)return;
        pixels.resize(width*height);ids.assign(width*height,0);
        for(int y=0;y<height;++y) {
            unsigned grey=unsigned(20+15.*y/height);
            std::fill_n(pixels.begin()+width*y,width,(grey<<16)|((grey+7)<<8)|(grey+13));
        }
        double scale=.77*zoom*std::min(width,height)/span;
        Vec toward{std::sin(yaw)*std::cos(tilt),std::sin(tilt),std::cos(yaw)*std::cos(tilt)};
        Vec right{std::cos(yaw),0,-std::sin(yaw)},vertical=cross(toward,right);
        auto project=[&](Vec pos) {
            auto d=pos-center;
            return std::array{width*.5+scale*dot(d,right),height*.5-scale*dot(d,vertical)};
        };
        std::vector<std::pair<double,unsigned>> order;
        for(unsigned i=0;i<sides.size();++i) {
            auto &s=sides[i];
            if(s.sign*toward[s.axis]>1e-10)order.emplace_back(
                dot({s.p[0]+.5,s.p[1]+.5,s.p[2]+.5},toward),i);
        }
        std::sort(order.begin(),order.end());
        for(auto &[depth,id]:order) {
            auto &s=sides[id];
            int u=(s.axis+1)%3,v=(s.axis+2)%3;
            std::array<std::array<double,2>,4> points;
            double ymin=height,ymax=0;
            for(int j=0;j<4;++j) {
                Key q=s.p;q[s.axis]+=s.sign>0;q[u]+=j==1 || j==2;q[v]+=j>=2;
                points[j]=project({double(q[0]),double(q[1]),double(q[2])});
                ymin=std::min(ymin,points[j][1]);ymax=std::max(ymax,points[j][1]);
            }
            double shade=s.axis==1?(s.sign>0?1.48:.59):s.axis==0?(s.sign>0?.82:1.08):1.16;
            unsigned rgb=0;
            for(int j:{0,8,16})rgb|=std::min(255u,unsigned(((colors[s.color]>>j)&255)*shade))<<j;
            for(int y=std::max(0,int(std::ceil(ymin-.5)));y<std::min(height,int(std::ceil(ymax-.5)));++y) {
                double left=width,rightEdge=0;
                for(int j=0;j<4;++j) {
                    auto [x0,y0]=points[j];
                    auto [x1,y1]=points[(j+1)%4];
                    if((y0<=y+.5)==(y1<=y+.5))continue;
                    double x=x0+(x1-x0)*(y+.5-y0)/(y1-y0);
                    left=std::min(left,x);rightEdge=std::max(rightEdge,x);
                }
                int start=std::max(0,int(std::ceil(left-.5))),end=std::min(width,int(std::ceil(rightEdge-.5)));
                for(int x=start;x<end;++x) {pixels[y*width+x]=rgb;ids[y*width+x]=id+1;}
            }
        }
        BITMAPINFO info{};
        info.bmiHeader={sizeof(BITMAPINFOHEADER),width,-height,1,32,BI_RGB,0,0,0,0,0};
        SetDIBitsToDevice(dc,0,top,width,height,0,0,0,height,pixels.data(),&info,DIB_RGB_COLORS);
        RECT footer{0,top+height,width,rc.bottom};
        FillRect(dc,&footer,GetSysColorBrush(COLOR_BTNFACE));
        SelectObject(dc,font);
        SetBkMode(dc,TRANSPARENT);
        auto text=[&](int x,int y,std::wstring s){TextOutW(dc,x,y,s.c_str(),int(s.size()));};
        SetTextColor(dc,RGB(221,230,235));
        if(!model.cells) {
            SetTextAlign(dc,TA_CENTER);
            text(width/2,top+height/2-32,L"Import a 3D mesh or start a new voxel object");
            text(width/2,top+height/2,L"OBJ opens directly. FBX, BLEND, GLB, GLTF, STL and PLY use local Blender.");
            text(width/2,top+height/2+32,L"Choose the longest side in cells and click Import / Open.");
            SetTextAlign(dc,TA_LEFT);
        } else {
            text(18,top+13,(dirty?L"* ":L"")+source.filename().wstring()+L"     "+
                 std::to_wstring(model.cells)+L" cells     "+std::to_wstring(model.chunks.size())+
                 L" chunks     128 cells / m");
        }
        int base=top+height;
        SetTextColor(dc,RGB(26,36,42));
        for(unsigned i=1;i<=16;++i) {
            int x=18+int(i-1)*33;
            RECT area{x,base+13,x+29,base+42};
            unsigned c=colors[i];
            auto b=CreateSolidBrush(RGB(c>>16,c>>8,c));
            FillRect(dc,&area,b);DeleteObject(b);
            if(i==brush) {
                InflateRect(&area,2,2);
                FrameRect(dc,&area,GetSysColorBrush(COLOR_HIGHLIGHT));
            }
        }
        std::string label=names[brush];
        text(560,base+17,L"Brush    "+std::wstring(label.begin(),label.end()));
        text(18,base+51,L"Click to add     Shift + click to paint     Ctrl + click to erase     Right drag to orbit     Wheel to zoom     Ctrl + Z to undo");
        text(18,base+73,L"Voxelize rebuilds the source mesh with the selected size, fill, axis and brush. Fill closes sealed cavities.");
    }
};

LRESULT CALLBACK panelProc(HWND window,UINT message,WPARAM w,LPARAM l) {
    auto *p=reinterpret_cast<Panel *>(GetWindowLongPtrW(window,GWLP_USERDATA));
    if(message==WM_NCCREATE) {
        p=static_cast<Panel *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        p->window=window;
        SetWindowLongPtrW(window,GWLP_USERDATA,LONG_PTR(p));
    }
    if(p)try {
        int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);
        switch(message) {
        case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO *>(l)->ptMinTrackSize={990,530};return 0;
        case WM_CREATE:p->controls();return 0;
        case WM_COMMAND:
            if(LOWORD(w)){p->command(LOWORD(w));SetFocus(window);}
            return 0;
        case WM_PRINTCLIENT:p->draw(HDC(w));return 0;
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            auto dc=BeginPaint(window,&paint);
            try {p->draw(dc);}catch(...) {EndPaint(window,&paint);throw;}
            EndPaint(window,&paint);return 0;
        }
        case WM_LBUTTONDOWN:p->pick(x,y,w);return 0;
        case WM_RBUTTONDOWN:p->orbit=true;p->lastX=x;p->lastY=y;SetCapture(window);return 0;
        case WM_RBUTTONUP:p->orbit=false;ReleaseCapture();return 0;
        case WM_CAPTURECHANGED:p->orbit=false;return 0;
        case WM_MOUSEMOVE:
            if(p->orbit) {
                p->yaw+=(x-p->lastX)*.01;
                p->tilt=std::clamp(p->tilt+(y-p->lastY)*.01,-1.56,1.56);
                p->lastX=x;p->lastY=y;p->invalidate();
            }
            return 0;
        case WM_MOUSEWHEEL:p->zoom=std::clamp(p->zoom*(GET_WHEEL_DELTA_WPARAM(w)>0?1.18:1/1.18),.2,20.);
            p->invalidate();return 0;
        case WM_KEYDOWN:
            if(GetKeyState(VK_CONTROL)<0) {
                if(w=='Z')p->command(Panel::Undo);
                if(w=='O')p->command(Panel::Import);
                if(w=='S')p->command(Panel::Save);
            }
            return 0;
        case WM_CLOSE:if(p->discard())DestroyWindow(window);return 0;
        case WM_DESTROY:DeleteObject(p->font);PostQuitMessage(0);return 0;
        }
    } catch(const std::exception &e) {
        MessageBoxA(window,e.what(),"Make Voxel Object",MB_OK|MB_ICONWARNING);
        return 0;
    }
    return DefWindowProcW(window,message,w,l);
}
int editor(Object model,Path source,Options cfg) {
    SetProcessDPIAware();
    Panel p;
    p.options=cfg;p.brush=cfg.material;
    WNDCLASSW wc{};
    wc.style=CS_HREDRAW|CS_VREDRAW;
    wc.lpfnWndProc=panelProc;
    wc.hInstance=GetModuleHandleW(nullptr);
    wc.hbrBackground=GetSysColorBrush(COLOR_BTNFACE);
    wc.lpszClassName=L"SpatialVoxelObject";
    wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    if(!RegisterClassW(&wc))throw std::runtime_error("Cannot register authoring window");
    auto hwnd=CreateWindowExW(0,wc.lpszClassName,L"Make Voxel Object",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,1080,800,nullptr,nullptr,wc.hInstance,&p);
    if(!hwnd)throw std::runtime_error("Cannot create authoring window");
    p.replace(std::move(model),std::move(source));
    ShowWindow(hwnd,SW_SHOW);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    return 0;
}
