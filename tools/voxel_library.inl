// Included in the maker after its common boundary and history operations.
class ComponentShelf {
    enum {List=60,Load,Mirror,Tint,Repeat=110};
    HWND list{},mirror{},tint{};
    std::array<HWND,4> values{};
    std::vector<Path> paths;
    std::optional<voxel::Component> selected;
    int add(const Path &path) {
        auto existing=std::find(paths.begin(),paths.end(),path);
        if(existing!=paths.end())return int(existing-paths.begin())+1;
        auto group=path.parent_path()==appDir/"objects" ? L"Object" :
                   path.parent_path()==appDir/"objects"/"parts" ? L"Part" : L"File";
        auto title=std::wstring(group)+L"  /  "+path.stem().wstring();
        paths.push_back(path);
        auto row=SendMessageW(list,CB_ADDSTRING,0,LPARAM(title.c_str()));
        if(row<0){paths.pop_back();throw std::runtime_error("Cannot add library entry.");}
        return int(row);
    }
    static Path browse(HWND window) {
        wchar_t buffer[32768]{};
        OPENFILENAMEW file{};
        file.lStructSize=sizeof(file);file.hwndOwner=window;
        file.lpstrFile=buffer;file.nMaxFile=32768;
        file.lpstrTitle=L"Place an MVX part into this object";
        file.lpstrFilter=L"Microvoxel part (*.mvx)\0*.mvx\0";
        file.lpstrDefExt=L"mvx";
        file.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_EXPLORER|OFN_FILEMUSTEXIST;
        if(GetOpenFileNameW(&file))return buffer;
        return {};
    }
    int number(unsigned i) const {
        wchar_t text[10]{};
        GetWindowTextW(values[i],text,10);
        wchar_t *end{};
        auto n=std::wcstol(text,&end,10);
        if(!text[0] || *end || n<0 || n>511)
            throw std::invalid_argument("Enter repeat 1 to 64 and step XYZ 0 to 511.");
        return int(n);
    }
    voxel::Placement placement(Key p,unsigned orientation,unsigned brush) const {
        return {p,orientation,SendMessageW(mirror,BM_GETCHECK,0,0)==BST_CHECKED,
                unsigned(number(0)),{number(1),number(2),number(3)},
                SendMessageW(tint,BM_GETCHECK,0,0)==BST_CHECKED?brush:0};
    }
public:
    void controls(auto control,HWND) {
        auto label=[&](int x,int w,const wchar_t *text){control(x,102,w,0,text,L"STATIC",SS_CENTERIMAGE);};
        label(8,62,L"Library");
        list=control(69,102,230,List,L"",L"COMBOBOX",CBS_DROPDOWNLIST|WS_VSCROLL);
        SendMessageW(list,CB_ADDSTRING,0,LPARAM(L"Brush tools"));
        SendMessageW(list,CB_SETCURSEL,0,0);
        SendMessageW(list,CB_SETDROPPEDWIDTH,365,0);
        control(305,102,106,Load,L"Load part...");
        mirror=control(422,102,92,Mirror,L"Mirror X",L"BUTTON",BS_AUTOCHECKBOX);
        tint=control(515,102,122,Tint,L"Tint with pick",L"BUTTON",BS_AUTOCHECKBOX);
        label(643,60,L"Repeat");
        label(763,82,L"Step XYZ");
        for(int i=0;i<4;++i) {
            values[i]=control(i?845+(i-1)*62:701,102,58,Repeat+i,i?L"0":L"1",
                              L"EDIT",ES_CENTER|ES_AUTOHSCROLL|WS_BORDER|ES_NUMBER);
            SendMessageW(values[i],EM_SETLIMITTEXT,3,0);
        }
        label(1037,88,L"in cells");
        for(auto dir:{appDir/"objects"/"parts",appDir/"objects"}) {
            std::vector<Path> files;
            std::error_code ec;
            for(fs::directory_iterator it(dir,ec),end;it!=end && !ec;it.increment(ec))
                if(it->path().extension()==L".mvx" && !it->is_symlink(ec) && it->is_regular_file(ec))
                    files.push_back(it->path());
            std::sort(files.begin(),files.end());
            for(auto &p:files)add(p);
        }
        reset();
    }
    void reset() {
        selected.reset();
        SendMessageW(list,CB_SETCURSEL,0,0);
        for(auto h:{mirror,tint}){SendMessageW(h,BM_SETCHECK,0,0);EnableWindow(h,FALSE);}
        for(auto h:values)EnableWindow(h,FALSE);
    }
    bool command(int id,HWND window,unsigned,std::wstring &message) {
        if(id<List || id>Tint)return false;
        if(id==Mirror || id==Tint)return true;
        int row=int(SendMessageW(list,CB_GETCURSEL,0,0));
        if(id==Load) {
            auto file=browse(window);
            if(file.empty())return true;
            if(extension(file)!=".mvx")throw std::invalid_argument("Load part accepts MVX files only.");
            row=add(file);
        }
        reset();
        if(row<=0)return true;
        auto &file=paths.at(row-1);
        selected.emplace(voxel::open(file,{}));
        SendMessageW(list,CB_SETCURSEL,row,0);
        for(auto h:{mirror,tint})EnableWindow(h,TRUE);
        for(unsigned i=0;i<4;++i) {
            EnableWindow(values[i],TRUE);
            SetWindowTextW(values[i],i?L"0":L"1");
        }
        auto size=extent(0);
        auto mm=[&](int v){return std::to_wstring(std::lround(v*1000./selected->scale()));};
        message=file.filename().wstring()+L"   "+mm(size[0])+L" x "+mm(size[1])+L" x "+mm(size[2])+L" mm   /   "+std::to_wstring(selected->count())+
                L" cells    /    1/"+std::to_wstring(selected->scale())+L" m    /    Preview then Apply XYZ";
        return true;
    }
    bool active() const {return selected.has_value();}
    Key extent(unsigned orientation) const {return selected->extent(placement({},orientation,0));}
    Stroke stamp(const Object &model,Key lower,unsigned orientation,unsigned brush) const {
        return selected->place<Stroke>(model,placement(lower,orientation,brush));
    }
};
