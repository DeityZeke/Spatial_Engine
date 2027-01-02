#include "voxel_preview.inl"
#include "voxel_library.inl"
#include "voxel_shaping.inl"
#include "voxel_organic.inl"
#include "voxel_stone.inl"
#include "voxel_textile.inl"
struct Panel {
    ComponentShelf shelf;
    HWND operation{},corner{},plane{},depthField{},mask{};
    int tool() const {return int(SendMessageW(operation,CB_GETCURSEL,0,0))-1;}
    void brushTools() {SendMessageW(operation,CB_SETCURSEL,0,0);}
    unsigned firstShape{};
    bool sections{};
    double volume{};
    static double fraction(unsigned word) {
        if(!word)return 0;
        return word&0xff000 ? clearing::shared::AuthoredScene::fraction(word) : 1.;
    }
    HWND window{},resolution{},solid{},up{},rebuild{},undo{},redo{},saveAs{},profile{},detail{},vary{};
    std::array<HWND,8> fields{};
    HFONT font{};
    Object model;
    Path source;
    Options options;
    SkinList sides;
    using Change=Stroke;
    std::vector<Change> history,future;
    std::optional<Key> selected,hover;
    Canvas view;
    Vec center{};
    double span=14,yaw=.54,tilt=.32,zoom=1;
    int width{},height{},lastX{},lastY{},drag{};
    bool dirty{},setting{},preview{};
    unsigned brush=17,shape{},orientation{};
    static constexpr int top=234,bottom=122,left=282;
    enum {Import=1,Create,Save,Rebuild,Undo,Home,Redo,Add,Paint,Erase,Sample,TurnX,TurnY,TurnZ,Reset,
          Front,Side,Top,Three,Preview,Stamp,Variation,Profile,Pitch};
    int mode=Add;
    std::wstring message;
    static std::wstring wide(const std::string &s) {
        if(s.empty())return {};
        int n=MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0);
        std::wstring out(n,L' ');
        MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),out.data(),n);
        return out;
    }
    void controls() {
        font=CreateFontW(-15,0,0,0,FW_MEDIUM,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                         OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,0,L"Segoe UI");
        auto control=[&](int x,int y,int w,int id,const wchar_t *text,const wchar_t *type=L"BUTTON",DWORD style=0) {
            auto child=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,x,y,w,
                std::wstring_view(type)==L"COMBOBOX"?280:27,window,reinterpret_cast<HMENU>(INT_PTR(id)),
                GetModuleHandleW(nullptr),nullptr);
            SendMessageW(child,WM_SETFONT,WPARAM(font),TRUE);
            return child;
        };
        auto label=[&](int x,int y,int w,const wchar_t *text){control(x,y,w,0,text,L"STATIC",SS_CENTERIMAGE);};
        auto combo=[&](int x,int y,int w,int id,std::initializer_list<const wchar_t *> items) {
            auto h=control(x,y,w,id,L"",L"COMBOBOX",CBS_DROPDOWNLIST);
            for(auto s:items)SendMessageW(h,CB_ADDSTRING,0,LPARAM(s));
            SendMessageW(h,CB_SETCURSEL,0,0);
            return h;
        };
        control(8,4,54,Create,L"New");
        control(65,4,112,Import,L"Open / Import");
        saveAs=control(180,4,93,Save,L"Save MVX...");
        undo=control(282,4,60,Undo,L"Undo");
        redo=control(345,4,60,Redo,L"Redo");
        control(419,4,52,Home,L"Fit");
        control(474,4,57,Front,L"Front");
        control(534,4,50,Side,L"Side");
        control(587,4,48,Top,L"Top");
        control(638,4,50,Three,L"3D");
        label(705,4,82,L"Mesh cells");
        resolution=combo(787,4,65,0,{});
        for(unsigned size:{16u,32u,48u,64u,96u,128u,160u,192u,options.cells}) {
            auto txt=std::to_wstring(size);
            int i=int(SendMessageW(resolution,CB_FINDSTRINGEXACT,-1,LPARAM(txt.c_str())));
            if(i<0)i=int(SendMessageW(resolution,CB_ADDSTRING,0,LPARAM(txt.c_str())));
            SendMessageW(resolution,CB_SETITEMDATA,i,size);
            if(size==options.cells)SendMessageW(resolution,CB_SETCURSEL,i,0);
        }
        solid=control(862,4,105,0,L"Fill interior",L"BUTTON",BS_AUTOCHECKBOX);
        up=control(969,4,63,0,L"Z up",L"BUTTON",BS_AUTOCHECKBOX);
        SendMessageW(solid,BM_SETCHECK,options.fill,0);
        SendMessageW(up,BM_SETCHECK,options.zUp,0);
        rebuild=control(1034,4,91,Rebuild,L"Voxelize");
        int x=8;
        for(auto [id,s]:std::initializer_list<std::pair<int,const wchar_t *>>{
            {Add,L"Add"},{Paint,L"Paint"},{Erase,L"Erase"},{Sample,L"Pick"}}) {
            control(x,36,63,id,s,L"BUTTON",BS_CHECKBOX|BS_PUSHLIKE);x+=66;
        }
        label(285,36,52,L"Rotate");
        control(340,36,45,TurnX,L"X +");
        control(388,36,45,TurnY,L"Y +");
        control(436,36,45,TurnZ,L"Z +");
        control(484,36,55,Reset,L"Reset");
        label(554,36,48,L"Brush");
        profile=combo(603,36,126,Profile,{L"Box",L"Cylinder Y",L"Hollow ring Y",L"Ellipsoid",
            L"Fit cylinder",L"Fit tube",L"Slope 1:1",L"Fillet XY",L"Leaf / petal",L"Bent stem",
            L"Grip arc",L"Leaf diagonal",L"Bevel disk",
            L"Modular disk",L"Modular tube",L"Modular arch",L"Modular grip",
            L"Modular rim",L"Tapered rod",L"Faceted knob",L"Curved rod",L"Petal cup",L"Leaf ridge",L"Turn 16 sides",L"Turn 8 sides",L"Rock cuts",L"Taper stem",L"Rising leaf",L"Rosette 8",
            L"Stone by mineral",L"Fractured",L"Weathered",L"Layered",L"River pebble",L"Mossy",L"Column",
            L"Pleated cloth",L"Draped cover",L"Cushion",L"Woven basket",L"Tied sack"});
        detail=combo(740,36,164,Pitch,{L"1/128 m   (7.81 mm)",L"1/256 m   (3.91 mm)"});
        vary=control(916,36,204,Variation,L"Material variation",L"BUTTON",BS_AUTOCHECKBOX);
        label(8,69,102,L"Size   X / Y / Z");
        label(305,69,131,L"Lower corner XYZ");
        label(630,69,82,L"Snap cells");
        for(int i=0;i<7;++i)
            fields[i]=control(i<3?111+i*60:i<6?437+(i-3)*60:712,69,56,100+i,
                i>=3 && i<6?L"0":L"1",L"EDIT",ES_CENTER|ES_AUTOHSCROLL|WS_BORDER);
        control(785,69,91,Preview,L"Preview");
        control(880,69,103,Stamp,L"Apply XYZ");
        label(990,69,88,L"Wall / stem");
        fields[7]=control(1075,69,50,107,L"2",L"EDIT",ES_CENTER|ES_AUTOHSCROLL|WS_BORDER);
        shelf.controls(control,window);
        label(8,135,73,L"Shaping");
        operation=combo(81,135,181,70,{L"Use brush / part",L"Cut corner 1:1",L"Refine pair 2:1",L"Cut first 2:1",
            L"Cut second 1:2",L"Bevel top layer",L"Sand outside",L"Sand inside",L"Restore flat"});
        label(273,135,56,L"Plane");
        plane=combo(329,135,72,71,{L"XZ",L"XY",L"ZY"});
        label(412,135,64,L"Corner");
        corner=combo(476,135,142,72,{L"All corners",L"Low / Low",L"High / Low",L"Low / High",L"High / High"});
        label(630,135,57,L"Depth");
        depthField=control(687,135,50,114,L"1",L"EDIT",ES_CENTER|ES_AUTOHSCROLL|WS_BORDER);
        mask=control(751,135,119,73,L"Finish mask",L"BUTTON",BS_AUTOCHECKBOX);
        control(880,135,113,74,L"Select bounds");
        label(1002,135,120,L"Use Apply XYZ");
        control(8,168,112,85,L"Turn outer/inner",L"STATIC",SS_CENTERIMAGE);
        control(120,168,470,115,L"9/0 10/0 11/7 12/8 13/9 14/10 14/11 14/11",L"EDIT",ES_AUTOHSCROLL|WS_BORDER);
        control(595,168,158,86,L"Y + 1 pairs / Wall = flat",L"STATIC",SS_CENTERIMAGE);
        control(766,168,126,83,L"New stone");
        constexpr const wchar_t *params[]{L"Sides",L"Bevel %",L"Rough %",L"Split %",L"Sand %"};
        constexpr const wchar_t *values[]{L"8",L"55",L"45",L"24",L"0"};
        for(int i=0;i<5;++i){
            control(8+150*i,168,75,87+i,params[i],L"STATIC",SS_CENTERIMAGE);
            control(84+150*i,168,55,118+i,values[i],L"EDIT",ES_CENTER|WS_BORDER);
        }
        control(8,168,135,126,L"Spacing (4-48)",L"STATIC",SS_CENTERIMAGE);
        control(145,168,60,123,L"12",L"EDIT",ES_CENTER|WS_BORDER);
        control(222,168,145,127,L"Trim paint (1-24)",L"STATIC",SS_CENTERIMAGE);
        control(375,168,60,124,L"19",L"EDIT",ES_CENTER|WS_BORDER);
        control(452,168,255,125,L"Smooth fold crests",L"BUTTON",BS_AUTOCHECKBOX);
        label(907,168,99,L"Rock seed");
        control(1005,168,88,116,L"7",L"EDIT",ES_CENTER|WS_BORDER);
        label(8,201,54,L"Detail");
        combo(62,201,166,75,{L"Original",L"Shared 2D",L"Shared 3D",L"Hybrid",L"Coarse 16 mm",L"Filtered",L"Fine 2 mm"});
        combo(235,201,125,76,{L"By paint",L"Wood",L"Mineral",L"Ceramic",L"Metal",L"Foliage",L"Fabric"});
        label(369,201,81,L"Strength %");
        control(449,201,56,117,L"24",L"EDIT",ES_CENTER|WS_BORDER);
        label(515,201,62,L"Repeat");
        combo(580,201,106,77,{L"128 mm",L"256 mm",L"512 mm"});
        combo(694,201,96,78,{L"Along X",L"Along Y",L"Along Z"});
        control(800,201,122,79,L"Apply look");
        control(929,201,90,80,L"Reset all");
        control(1025,201,116,81,L"Set paint");
        control(1147,201,120,82,L"Read paint");
    }
    void showLook(bool paint=false) {
        unsigned f=model.field?(paint?model.look(brush):model.field):clearing::appearance::defaults;
        setting=true;
        SendDlgItemMessageW(window,75,CB_SETCURSEL,model.field?(f&15)-2:0,0);
        SendDlgItemMessageW(window,76,CB_SETCURSEL,(f>>4)&15,0);
        SetDlgItemInt(window,117,(f>>8)&255,FALSE);
        SendDlgItemMessageW(window,77,CB_SETCURSEL,(f>>16)&3,0);
        SendDlgItemMessageW(window,78,CB_SETCURSEL,f>>18,0);
        setting=false;
    }
    void invalidate() {
        auto brushId=SendMessageW(profile,CB_GETCURSEL,0,0);
        bool cloth=brushId>=36,stoneBrush=brushId>=29 && !cloth;
        for(int id:{123,124,125,126,127})ShowWindow(GetDlgItem(window,id),cloth?SW_SHOWNA:SW_HIDE);
        EnableWindow(GetDlgItem(window,125),brushId==36 || brushId==37);
        for(int id:{85,86,115})ShowWindow(GetDlgItem(window,id),stoneBrush || cloth?SW_HIDE:SW_SHOWNA);
        for(int i=0;i<5;++i)for(int id:{87+i,118+i})
            ShowWindow(GetDlgItem(window,id),stoneBrush?SW_SHOWNA:SW_HIDE);
        const int op=tool();
        const bool section=op>=0 && op!=shaping::bevel && op!=shaping::flat;
        EnableWindow(plane,section);
        EnableWindow(corner,section);
        EnableWindow(depthField,op>=0 && op<shaping::bevel);
        EnableWindow(undo,!history.empty());
        EnableWindow(redo,!future.empty());
        EnableWindow(saveAs,model.cells!=0);
        EnableWindow(detail,model.cells==0 && history.empty() && future.empty());
        EnableWindow(rebuild,!source.empty() && extension(source)!=".mvx");
        SendMessageW(vary,BM_SETCHECK,model.variation,0);
        SendMessageW(detail,CB_SETCURSEL,model.scale==256,0);
        for(int i=Add;i<=Sample;++i)SendDlgItemMessageW(window,i,BM_SETCHECK,i==mode,0);
        InvalidateRect(window,nullptr,FALSE);
    }
    void fit() {
        if(model.cells) {
            Key lo{256,256,256},hi{-256,-256,-256};
            for(auto &s:sides)for(int i=0;i<3;++i){lo[i]=std::min(lo[i],s.cell[i]);hi[i]=std::max(hi[i],s.cell[i]);}
            center={(hi[0]+lo[0]+1)*.5,(hi[1]+lo[1]+1)*.5,(hi[2]+lo[2]+1)*.5};
            span=std::max({2,hi[0]-lo[0]+1,hi[1]-lo[1]+1,hi[2]-lo[2]+1});
        } else {center={.5,.5,.5};span=14;}
        zoom=1;hover.reset();preview=false;
        invalidate();
    }
    void replace(Object m,Path file) {
        if(m.cells && m.inspection().cells[0]!=m.cells)throw std::runtime_error("Invalid MVX cell count");
        auto faces=boundary(m);
        double nextVolume=0;
        m.each([&](Key,unsigned word){nextVolume+=fraction(word);});
        volume=nextVolume;
        brushTools();shelf.reset();firstShape=0;
        model=std::move(m);showLook();sides=std::move(faces);source=std::move(file);
        history.clear();future.clear();dirty=false;
        if(brush>=model.palette.size())brush=1;
        selected.reset();mode=Add;shape=orientation=0;
        setting=true;
        for(int i=0;i<7;++i)SetWindowTextW(fields[i],i>=3&&i<6?L"0":L"1");
        SendMessageW(profile,CB_SETCURSEL,0,0);
        setting=false;
        SetWindowTextW(window,L"Make Voxel Object");
        message=source.filename().wstring();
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
    int value(int field) const {
        wchar_t buf[18]{};GetWindowTextW(fields[field],buf,18);
        wchar_t *end{};
        long v=std::wcstol(buf,&end,10);
        if(!buf[0] || *end || v<(field>=3 && field<6?-256:1) || v>256)
            throw std::runtime_error("Enter cell coordinates -256 to 255 and dimensions 1 to 256.");
        return int(v);
    }
    Key xyz(int field) const {return {value(field),value(field+1),value(field+2)};}
    void showPoint(Key p) {
        setting=true;
        for(int i=0;i<3;++i)SetWindowTextW(fields[3+i],std::to_wstring(p[i]).c_str());
        setting=false;
    }
    Change stamp(Key origin,int action) const {
        if(shelf.active() && action==Add)return shelf.stamp(model,origin,orientation,brush);
        auto size=xyz(0);
        if(tool()>=0 && action==Add) {
            int depth=tool()<shaping::bevel?GetDlgItemInt(window,114,nullptr,FALSE):1;
            return shaping::shape(model,{origin,size,int(SendMessageW(corner,CB_GETCURSEL,0,0)),depth,
                int(SendMessageW(plane,CB_GETCURSEL,0,0))},tool());
        }
        auto style=SendMessageW(profile,CB_GETCURSEL,0,0);
        if(style<36 && size[0]*size[1]*size[2]>131072)throw std::runtime_error("Reduce brush to 131072 cells or fewer.");
        Change result;
        std::optional<shaping::Turned> turned;
        if(style>=23) {
            shaping::require(action==Add,"These shape tools create new forms. Select Box to paint or erase a region.");
            for(int i=0;i<3;++i)shaping::require(origin[i]>=-256 && origin[i]<=256-size[i],"Outside editable region.");
            if(orientation)throw std::invalid_argument("Reset rotation before shaping.");
            if(style>=29){
                auto param=[&](int id){
                    BOOL ok{};
                    auto value=GetDlgItemInt(window,id,&ok,FALSE);
                    shaping::require(ok,"Enter whole brush parameters.");
                    return value;
                };
                if(style>=36)return textile::generate(size,origin,model,brush,textile::Brush(style-36),
                    int(param(123)),param(124),IsDlgButtonChecked(window,125)==BST_CHECKED);
                return stone::generate(size,origin,model,brush,
                    {unsigned(style-29),param(116),param(118),param(119),param(120),param(121),param(122)});
            }
            if(style==25)return shaping::weather(size,origin,model,brush,GetDlgItemInt(window,116,nullptr,FALSE));
            if(style<=24){
                wchar_t radii[2049]{};GetDlgItemTextW(window,115,radii,2049);
                turned.emplace(size,value(7),style==24,radii);
            }
        }
        std::optional<FittedBrush> fitted;
        std::optional<ModularBrush> modular;
        if(style>=20) {
            if(orientation)throw std::invalid_argument("Reset rotation. Save the form as a part to rotate it.");
        } else if(style>=13)modular.emplace(Modular(style),size,orientation,value(7),brush);
        else if(style>=4)fitted.emplace(voxel::Profile(style),size,orientation,value(7),brush);
        auto sq=[](double d){return d*d;};
        for(int z=0;z<size[2];++z)for(int y=0;y<size[1];++y)for(int x=0;x<size[0];++x) {
            unsigned add=brush|(shape<<12)|(orientation<<20);
            if(style>=23) {
                Key p{x,y,z};
                add=turned?(*turned)(p,brush):style==26?shaping::sweep(p,size,brush,true):
                    style==27?shaping::ribbon(p,size,brush):shaping::rosette(p,size,brush);
                if(!add)continue;
            } else if(style>=20) {
                add=style==20?shaping::sweep({x,y,z},size,brush):shaping::blade({x,y,z},size,brush,style==22);
                if(!add)continue;
            } else if(modular) {
                add=(*modular)({x,y,z});
                if(!add)continue;
            } else if(fitted) {
                add=(*fitted)({x,y,z});
                if(!add)continue;
            } else if(style) {
                double u=x+.5-.5*size[0],v=z+.5-.5*size[2];
                if(sq(2*u/size[0])+sq(2*v/size[2])+(style==3?sq((2*y+1.)/size[1]-1.):0.)>1.)continue;
                if(style==2 && size[0]>2 && size[2]>2 &&
                   sq(2*u/(size[0]-2))+sq(2*v/(size[2]-2))<=1.)continue;
            }
            Key p{origin[0]+x,origin[1]+y,origin[2]+z};
            for(int c:p)if(c<-256 || c>255)throw std::runtime_error("Outside the editable region.");
            unsigned old=model.at(p),word=old;
            if(action==Add && !old)word=add;
            if(action==Paint && old)word=(old&~4095u)|brush;
            if(action==Erase)word=0;
            if(old && action==Add && style>=23)throw std::invalid_argument("Move the form clear of existing cells.");
            if(old!=word)result.push_back({p,old,word,model.treatment(p),word?model.treatment(p):0});
        }
        return result;
    }
    void apply(const Change &delta,bool reverse) {
        bool first=!model.cells;
        editBoundary(model,sides,delta,reverse);
        for(auto &e:delta)volume+=(reverse?-1.:1.)*(fraction(e.after)-fraction(e.before));
        if(!model.cells)volume=0;
        if(first && model.cells)fit();
        selected.reset();preview=false;hover.reset();dirty=true;
        SetWindowTextW(window,L"Make Voxel Object    *");
        message=std::to_wstring(delta.size())+L" cells changed";
        invalidate();
    }
    void commit(Key p,int action) {
        if(action==Sample) {
            auto word=model.at(p);
            if(!word){message=L"Pick an occupied cell";invalidate();return;}
            selected=p;brush=word&4095;shape=(word>>12)&255;orientation=word>>20;
            shelf.reset();firstShape=shape/15*15;
            SendMessageW(profile,CB_SETCURSEL,0,0);
            mode=Add;showPoint(p);message=L"Sampled shape and material";
            hover.reset();preview=false;invalidate();return;
        }
        auto change=stamp(p,action);
        if(change.empty()){message=L"No change at these coordinates";invalidate();return;}
        history.reserve(history.size()+1);
        apply(change,false);
        if(history.size()>=64)history.erase(history.begin());
        history.push_back(std::move(change));future.clear();invalidate();
    }
    void command(int id) {
        message.clear();hover.reset();
        if(id==83){
            if(!discard())return;
            replace(stone::blank(model.scale),{});
            brush=1;
            SendMessageW(profile,CB_SETCURSEL,29,0);
            setting=true;
            for(int j=0;j<3;++j)SetDlgItemInt(window,100+j,j==1?31:44,FALSE);
            setting=false;preview=true;
            message=L"Choose a mineral on the top row, then a brush. Sand uses equal X and Z.";
            command(Preview);return;
        }
        if(id==74) {
            if(!model.cells)return;
            Key lo{256,256,256},hi{-256,-256,-256};
            for(auto &s:sides)for(int i=0;i<3;++i){lo[i]=std::min(lo[i],s.cell[i]);hi[i]=std::max(hi[i],s.cell[i]);}
            showPoint(lo);
            setting=true;
            for(int i=0;i<3;++i)SetDlgItemInt(window,100+i,hi[i]-lo[i]+1,FALSE);
            setting=false;preview=false;invalidate();return;
        }
        if(id==70){shelf.reset();mode=Add;preview=false;}
        if(id==Profile || (id>=Add && id<=Sample))brushTools();
        if(shelf.command(id,window,orientation,message)){brushTools();mode=Add;preview=false;invalidate();return;}
        if(id==Profile){shelf.reset();mode=Add;}
        if(id==Home){fit();return;}
        if(id>=Add && id<=Sample) {
            mode=id;
            if(id!=Add)shelf.reset();
        }
        if(id>=TurnX && id<=TurnZ)orientation=art::turn(orientation,id-TurnX);
        if(id==Reset)orientation=0;
        if(id==Front || id==Side || id==Top || id==Three) {
            yaw=id==Side?1.57079632679:id==Three?.54:0;
            tilt=id==Top?1.57079632679:id==Three?.32:0;
            preview=false;
        }
        if(id==Pitch && !model.cells)model.scale=SendMessageW(detail,CB_GETCURSEL,0,0)?256:128;
        if(id==82){showLook(true);message=L"Selected paint or inherited object look";invalidate();return;}
        if(id==79 || id==80 || id==81){
            auto choice=[&](int i){return unsigned(SendDlgItemMessageW(window,i,CB_GETCURSEL,0,0));};
            BOOL ok{};
            auto intensity=GetDlgItemInt(window,117,&ok,FALSE);
            auto next=id==80 || !choice(75)?0:clearing::appearance::pack(choice(75)+2,choice(76),ok?intensity:81,choice(77),choice(78));
            auto temp=model;
            if(id==81){
                if(!temp.field)throw std::invalid_argument("Apply a shared base look first.");
                temp.paintFields.at(brush)=next;
            }else{
                temp.field=next;
                if(!next)temp.paintFields={};
            }
            temp.variation=true;
            sides=boundary(temp);model=std::move(temp);
            showLook(id==81);preview=false;dirty=true;
            message=id==81?L"Appearance assigned to selected paint":L"Appearance applied to this object";
        }
        if(id==Variation) {
            auto temp=model;temp.variation=!model.variation;
            sides=boundary(temp);model.variation=temp.variation;dirty=true;
        }
        if(id==Preview){
            auto p=xyz(3),size=shelf.active() && mode==Add?shelf.extent(orientation):xyz(0);
            auto hi=p;
            for(int i=0;i<3;++i)hi[i]+=size[i];
            for(auto &s:sides)for(int i=0;i<3;++i) {
                p[i]=std::min(p[i],s.cell[i]);hi[i]=std::max(hi[i],s.cell[i]+1);
            }
            center={(p[0]+hi[0])*.5,(p[1]+hi[1])*.5,(p[2]+hi[2])*.5};
            span=std::max({2,hi[0]-p[0],hi[1]-p[1],hi[2]-p[2]});
            zoom=1;
            preview=true;
        }
        if(id==Stamp){commit(xyz(3),mode);return;}
        if(id==Undo || id==Redo) {
            auto &from=id==Undo?history:future;
            auto &to=id==Undo?future:history;
            if(!from.empty()) {
                to.reserve(to.size()+1);apply(from.back(),id==Undo);
                to.push_back(std::move(from.back()));from.pop_back();
            }
        } else if(id==Save && model.cells) {
            auto path=choose(true);
            if(path.empty())return;
            save(model,path,true);dirty=false;
            SetWindowTextW(window,(L"Make Voxel Object   |   Saved "+path.filename().wstring()).c_str());
            message=L"Saved "+path.filename().wstring();
        } else if(id==Create && discard()) {
            Object m;m.scale=model.scale;replace(std::move(m),{});
        } else if(id==Import || id==Rebuild) {
            auto path=id==Import?choose(false):source;
            if(path.empty() || !discard())return;
            Options cfg;
            auto row=SendMessageW(resolution,CB_GETCURSEL,0,0);
            cfg.cells=unsigned(SendMessageW(resolution,CB_GETITEMDATA,row,0));
            cfg.fill=SendMessageW(solid,BM_GETCHECK,0,0)==BST_CHECKED;
            cfg.zUp=SendMessageW(up,BM_GETCHECK,0,0)==BST_CHECKED;
            cfg.material=brush;cfg.scale=model.scale;
            auto cursor=SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(32514)));
            try {replace(load(path,cfg),path);}
            catch(...) {SetCursor(cursor);throw;}
            SetCursor(cursor);
            options=cfg;
        }
        invalidate();
    }
    int tileH() const {return (height-34)/5;}
    int swatchW() const {return (width+left-16)/12;}
    int action(WPARAM keys) const {return (keys&MK_CONTROL)?Erase:(keys&MK_SHIFT)?Paint:mode;}
    std::optional<Key> point(int x,int y,int op) const {
        if(tool()>=0 || SendMessageW(profile,CB_GETCURSEL,0,0)>=23)return {};
        x-=left;y-=top;
        if(x<0 || y<0 || x>=view.w || y>=view.h)return {};
        if(!model.cells)return Key{0,0,0};
        auto id=view.id[y*view.w+x];
        if(!id || id>sides.size())return {};
        auto &s=sides[id-1];
        auto p=s.cell;
        if(op!=Add)return p;
        auto n=s.face->normal;
        int axis=0;
        for(int i=1;i<3;++i)if(std::abs(n[i])>std::abs(n[axis]))axis=i;
        int snap=value(6);
        auto size=shelf.active()?shelf.extent(orientation):xyz(0);
        for(int i=0;i<3;++i) {
            int dim=size[i];
            int raw=s.cell[i]+(axis==i?(n[i]>0?1:-dim):-(dim-1)/2);
            p[i]=int(std::round(double(raw)/snap))*snap;
        }
        return p;
    }
    void pick(int x,int y,WPARAM flags) {
        if(y>=top+height && y<top+height+76 && x>=8 && x<8+12*swatchW()) {
            unsigned i=1+(x-8)/swatchW()+12*((y-top-height)/38);
            if(i<model.palette.size())brush=i;
        } else if(y>=top && y<top+34 && x<left) {
            if(x<160)firstShape=firstShape?0:15;
            else sections=!sections;
        } else if(y>=top+34 && y<top+34+tileH()*5 && x<left) {
            unsigned i=firstShape+3*((y-top-34)/tileH())+x/(left/3);
            if(i>=art::shapeNames.size())return;
            brushTools();shelf.reset();shape=i;
            if(SendMessageW(profile,CB_GETCURSEL,0,0)>=4)SendMessageW(profile,CB_SETCURSEL,0,0);
            mode=Add;
        } else if(auto p=point(x,y,action(flags))) {
            showPoint(*p);commit(*p,action(flags));return;
        }
        message.clear();invalidate();
    }
    void draw(HDC dc) {
        RECT rc{};GetClientRect(window,&rc);
        width=rc.right-left;height=rc.bottom-top-bottom;
        if(width<1 || height<50 || double(width)*height>24000000)return;
        auto mem=CreateCompatibleDC(dc);auto image=CreateCompatibleBitmap(dc,rc.right,rc.bottom);
        auto old=SelectObject(mem,image);
        SelectObject(mem,font);SetBkMode(mem,TRANSPARENT);
        auto block=[&](int x,int y,int w,int h,unsigned c) {
            RECT r{x,y,x+w,y+h};
            SetDCBrushColor(mem,RGB(c>>16,c>>8,c));
            FillRect(mem,&r,HBRUSH(GetStockObject(DC_BRUSH)));
        };
        auto text=[&](int x,int y,std::wstring s,unsigned colour=0xe6eef0,int w=0) {
            SetTextColor(mem,RGB(colour>>16,colour>>8,colour));
            if(!w)TextOutW(mem,x,y,s.c_str(),int(s.size()));
            else {RECT r{x,y,x+w,y+20};DrawTextW(mem,s.c_str(),-1,&r,DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);}
        };
        block(0,top,rc.right,rc.bottom-top,0x192631);
        block(2,top+2,154,29,0x285157);
        text(12,top+8,firstShape?L"<  Modules   2 / 2":L"Shapes   1 / 2    >",0x87dfd0);
        block(160,top+2,120,29,sections?0x236860:0x344754);
        text(173,top+8,sections?L"Cell lines   on":L"Cell lines   off");
        Canvas icon;
        for(unsigned i=firstShape;i<std::min(size_t(firstShape+15),art::shapeNames.size());++i) {
            int x=i%3*(left/3),y=top+34+(i-firstShape)/3*tileH();
            unsigned bg=i==shape?0x236860:0x293b49;
            block(x+2,y+2,left/3-4,tileH()-4,bg);
            int side=std::min(61,tileH()-26);
            icon.start(side,side,.68,.52,side*.57,{.5,.5,.5},bg);
            for(auto &face:hull(1|(i<<12)|(orientation<<20)))icon.render({{},&face,i==shape?0xffda8dU:0xd2e4eeU},1);
            icon.display(mem,x+(left/3-side)/2,y+2+(tileH()-25-side)/2);
            text(x+1,y+tileH()-23,wide(art::shapeNames[i]),0xf1f6f8,left/3-2);
        }
        if(firstShape && tileH()>70) {
            int y=top+40+tileH()*4;
            text(12,y,L"INCLINED PLANE",0x87dfd0);
            text(12,y+22,L"Four depths of a 2:2:1 slope");
        }
        view.field=model.variation?model.field:0;view.pitch=model.scale;view.paintFields=model.paintFields;
        view.start(width,height,yaw,tilt,.72*zoom*std::min(width,height)/span,center,0x101b26);
        for(int y=0;y<height;++y)
            std::fill_n(view.rgb.begin()+width*y,width,0x101b26+(y*17/height)*0x10101);
        bool showMask=SendMessageW(mask,BM_GETCHECK,0,0)==BST_CHECKED;
        for(unsigned i=0;i<sides.size();++i) {
            auto s=sides[i];if(selected==s.cell)s.colour=0xffc953;
            view.render(s,i+1,false,showMask);
        }
        auto label=message;
        if(sections)for(int y=1;y<height;++y)for(int x=1;x<width;++x) {
            int i=y*width+x;
            unsigned a=view.id[i],b=view.id[i-1],c=view.id[i-width];
            if(!a || (a==b && a==c))continue;
            auto different=[&](unsigned p){return !p || sides[p-1].cell!=sides[a-1].cell;};
            if(different(b)||different(c))view.rgb[i]=!b||!c?0x8bf1da:0x223143;
        }
        std::wstring dims;
        try {
            auto size=shelf.active() && mode==Add?shelf.extent(orientation):xyz(0);
            wchar_t mm[120];
            double pitch=1000./model.scale;
            std::swprintf(mm,120,L"%.2f x %.2f x %.2f mm brush",size[0]*pitch,size[1]*pitch,size[2]*pitch);
            dims=mm;
            if((hover || preview) && mode!=Sample) {
                auto p=hover?*hover:xyz(3);
                auto edits=stamp(p,hover?hoverOp:mode);
                label=edits.empty()?L"No eligible cells":L"Preview  "+std::to_wstring(edits.size())+L" cells";
                label+=L"   at "+std::to_wstring(p[0])+L", "+std::to_wstring(p[1])+L", "+std::to_wstring(p[2]);
                if(tool()>=0 && !edits.empty()) {
                    Object candidate=model;
                    SkinList skin;
                    editBoundary(candidate,skin,edits,false,false);
                    // Compare the original and retained front depths. Colour
                    // discarded material translucently over the actual cut.
                    auto old=view.depth;
                    view.start(width,height,yaw,tilt,.72*zoom*std::min(width,height)/span,center,0x101b26);
                    for(auto s:skin)view.render(s,0,false,showMask);
                    if(tool()<=shaping::bevel) {
                        for(size_t i=0;i<old.size();++i)if(old[i]>view.depth[i]+.0001f)
                            view.rgb[i]=((view.rgb[i]&0xfefefe)>>1)+0x781c16;
                        label+=L"    Red = removed    /    Natural = retained";
                    }
                } else {
                Object ghost;ghost.variation=false;ghost.palette=model.palette;
                for(auto &e:edits)ghost.put(e.p,e.after?e.after:e.before);
                for(auto &s:boundary(ghost)) {
                    s.colour=edits[0].after?0x6fffe1:0xff5345;
                    view.render(s,0,true);
                }
                }
            }
        } catch(const std::exception &e){label=wide(e.what());}
        view.display(mem,left,top);
        if(!model.cells && !preview && !hover) {
            text(left,top+height/2-25,L"Choose a shape and material. Click here to start at the origin.",0xe7f7fc,width);
            text(left,top+height/2+2,L"Or set the brush size and lower corner, then choose Apply XYZ.",0x86daca,width);
        }
        wchar_t amount[96];
        std::swprintf(amount,96,L"    /    %.3f cm³    /    Rotation %u    /    ",volume*1.e6/(model.scale*model.scale*model.scale),orientation);
        text(left+14,top+12,L"1/"+std::to_wstring(model.scale)+L" m    /    "+std::to_wstring(model.cells)+L" cells"+amount+dims);
        text(left+14,top+height-28,label,0x93efdb);
        int base=top+height;
        for(unsigned i=1;i<model.palette.size();++i) {
            int x=8+((i-1)%12)*swatchW(),y=base+(i-1)/12*38;
            block(x,y+3,swatchW()-3,34,i==brush?0x287c72:0x293b49);
            block(x+4,y+7,23,26,model.palette[i]);
            auto name=wide(model.labels[i]);
            if(name==L"Ivory ceramic")name=L"Ivory";
            if(name==L"Blue ceramic")name=L"Glaze";
            if(name.starts_with(L"Iron raised "))name=name.substr(5);
            text(x+29,y+11,name,0xe6eef0,swatchW()-33);
        }
        int style=int(SendMessageW(profile,CB_GETCURSEL,0,0));
        std::wstring tool=shelf.active() && mode==Add?L"Object placement":style>=13?L"Modular profile":
            style>=4?L"Fitted brush":L"Stamp   "+wide(art::shapeNames[shape]);
        if(style>=36 && this->tool()<0)text(12,base+79,L"Textile    /    Trim is a palette number    /    X across folds    /    Z along folds    /    Choose Fabric in Detail",0xa2ecdb);
        else if(style>=29 && this->tool()<0)text(12,base+79,L"Stone    /    Pick mineral in first row    /    4-16 sides    /    Sand lower sides with equal X and Z    /    New stone replaces draft",0xa2ecdb);
        else if(this->tool()>=0)text(12,base+79,L"Selection = lower corner + size XYZ     /     Sand a round section or quadrant     /     Bevel uses one top XZ layer     /     Esc cancels preview",0xa2ecdb);
        else text(12,base+79,tool+L"    /    "+wide(model.labels[brush])+(shelf.active() && mode==Add ?
            L"       Original palette unless tinted. Overlap rejects the group. Step uses world cells." :
            L"       Add fills empty cells only. Pick samples a cell. Shift paints. Ctrl erases."),0xa2ecdb);
        text(12,base+100,L"Right drag orbits     Middle drag pans     Wheel zooms     F fits     Q / E rotate Y     Ctrl+Z / Y undo / redo     Snap affects face clicks only");
        BitBlt(dc,0,top,rc.right,rc.bottom-top,mem,0,top,SRCCOPY);
        SelectObject(mem,old);DeleteObject(image);DeleteDC(mem);
    }
    int hoverOp=Add;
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
        case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO *>(l)->ptMinTrackSize={1150,675};return 0;
        case WM_CREATE:p->controls();return 0;
        case WM_SIZE:
            // Hit testing must work even before the first queued paint.
            if(w!=SIZE_MINIMIZED) {
                p->width=int(LOWORD(l))-Panel::left;
                p->height=int(HIWORD(l))-Panel::top-Panel::bottom;
            }
            return 0;
        case WM_COMMAND:
            if(LOWORD(w)>=100) {
                if((HIWORD(w)==EN_CHANGE || (LOWORD(w)==125 && HIWORD(w)==BN_CLICKED)) && LOWORD(w)!=117 && !p->setting) {
                    p->hover.reset();p->preview=true;p->invalidate();
                }
            } else if(LOWORD(w) && (HIWORD(w)==BN_CLICKED || HIWORD(w)==CBN_SELCHANGE)) {
                p->command(LOWORD(w));SetFocus(window);
            }
            return 0;
        case WM_PRINTCLIENT:p->draw(HDC(w));return 0;
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            auto dc=BeginPaint(window,&paint);
            try {p->draw(dc);}catch(...) {EndPaint(window,&paint);throw;}
            EndPaint(window,&paint);return 0;
        }
        case WM_LBUTTONDOWN:SetFocus(window);p->pick(x,y,w);return 0;
        case WM_MBUTTONDOWN:case WM_RBUTTONDOWN:
            if(x<Panel::left || y<Panel::top || y>=Panel::top+p->height)return 0;
            SetFocus(window);p->hover.reset();p->preview=false;
            p->drag=message==WM_RBUTTONDOWN?1:2;p->lastX=x;p->lastY=y;SetCapture(window);return 0;
        case WM_MBUTTONUP:case WM_RBUTTONUP:p->drag=0;ReleaseCapture();return 0;
        case WM_CAPTURECHANGED:p->drag=0;return 0;
        case WM_MOUSEMOVE:
            if(p->drag) {
                int dx=x-p->lastX,dy=y-p->lastY;
                if(p->drag==1) {
                    p->yaw-=dx*.01;
                    p->tilt=std::clamp(p->tilt+dy*.01,-1.57079632679,1.57079632679);
                } else if(p->view.scale>0) {
                    p->center=p->center+(p->view.up*dy-p->view.right*dx)*(1./p->view.scale);
                }
                p->lastX=x;p->lastY=y;p->invalidate();
            } else {
                auto op=p->action(w);
                std::optional<Key> loc;
                try {loc=p->point(x,y,op);}catch(const std::exception &){}
                if(loc!=p->hover || op!=p->hoverOp) {
                    p->hover=loc;p->hoverOp=op;InvalidateRect(window,nullptr,FALSE);
                }
            }
            return 0;
        case WM_MOUSEWHEEL:{
            POINT pt{x,y};ScreenToClient(window,&pt);
            if(pt.x<Panel::left || pt.y<Panel::top || pt.y>=Panel::top+p->height)return 0;
            p->zoom=std::clamp(p->zoom*(GET_WHEEL_DELTA_WPARAM(w)>0?1.18:1/1.18),.1,240.);
            p->hover.reset();p->invalidate();return 0;
        }
        case WM_KEYDOWN:
            if(w==VK_ESCAPE){p->preview=false;p->hover.reset();p->invalidate();return 0;}
            if(w=='F')p->command(Panel::Home);
            if(w=='E' || w=='Q')for(int i=0;i<(w=='Q'?3:1);++i)p->command(Panel::TurnY);
            if(w=='Y' && GetKeyState(VK_CONTROL)<0)p->command(Panel::Redo);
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
    p.options=cfg;p.brush=source.empty()?17:cfg.material;
    WNDCLASSW wc{};
    wc.style=CS_HREDRAW|CS_VREDRAW;
    wc.lpfnWndProc=panelProc;
    wc.hInstance=GetModuleHandleW(nullptr);
    wc.hbrBackground=GetSysColorBrush(COLOR_BTNFACE);
    wc.lpszClassName=L"SpatialVoxelObject";
    wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    if(!RegisterClassW(&wc))throw std::runtime_error("Cannot register authoring window");
    auto hwnd=CreateWindowExW(0,wc.lpszClassName,L"Make Voxel Object",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,1320,972,nullptr,nullptr,wc.hInstance,&p);
    if(!hwnd)throw std::runtime_error("Cannot create authoring window");
    p.replace(std::move(model),std::move(source));
    ShowWindow(hwnd,SW_SHOW);
    UpdateWindow(hwnd);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0){
        if(msg.message==WM_KEYDOWN && IsChild(hwnd,msg.hwnd)) {
            if(msg.wParam==VK_RETURN || msg.wParam==VK_ESCAPE) {
                SetFocus(hwnd);
                if(msg.wParam==VK_RETURN)SendMessageW(hwnd,WM_COMMAND,Panel::Preview,0);
                else {p.preview=false;p.hover.reset();p.invalidate();}
                continue;
            }
            if(msg.wParam==VK_TAB) {
                SetFocus(GetNextDlgTabItem(hwnd,msg.hwnd,GetKeyState(VK_SHIFT)<0));
                continue;
            }
            if(GetKeyState(VK_CONTROL)<0 && (msg.wParam=='S'||msg.wParam=='O')) {
                SendMessageW(hwnd,WM_KEYDOWN,msg.wParam,0);continue;
            }
        }
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
    return 0;
}
