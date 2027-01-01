#pragma once
#include "menu_art.hpp"
#include "comparison_routes.hpp"
#include "stations.hpp"
#include "station_guide.hpp"
#include "replay_station.hpp"
#include "technical.hpp"
#include "version.hpp"
#include <charconv>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <iostream>
#include <string>
#include <vector>

namespace clearing::ui {
// Opt-in markers let the desktop checks wait for the real lifecycle rather
// than guessing how long terrain preparation or a handshake might take.
inline void trace(std::string_view status) {
    if(std::getenv("ASLW_UI_TRACE"))std::cout<<"UI "<<status<<std::endl;
}
struct Preferences {
    static constexpr unsigned rates[]={60,90,120,144,0,30};
    unsigned rate{},sensitivity=2;
    bool profile{},hud=true;
    static std::filesystem::path file() {
        if(auto path=_wgetenv(L"SPATIAL_SAVE_DIR"))return std::filesystem::path(path)/"client.ini";
        if(auto path=_wgetenv(L"LOCALAPPDATA"))return std::filesystem::path(path)/"SpatialEngine"/"client.ini";
        throw std::runtime_error("No client settings directory");
    }
    void read() {
        std::ifstream input(file());
        Preferences value;
        unsigned version;
        if(input>>version>>value.rate>>value.sensitivity>>value.profile>>value.hud &&
           version==1 && value.rate<std::size(rates) && value.sensitivity<=6)
            *this=value;
    }
    bool write() const {
        auto path=file();
        std::error_code error;
        std::filesystem::create_directories(path.parent_path(),error);
        if(error)return false;
        auto temp=path;
        temp+=L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
        std::ofstream out(temp);
        out<<"1 "<<rate<<' '<<sensitivity<<' '<<profile<<' '<<hud<<'\n';
        out.close();
        if(out && MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING))return true;
        std::filesystem::remove(temp,error);
        return false;
    }
};
enum class Page {title,connect,settings,pause,lab,search,sites,groups,fixtures,locations,loading,error,checks,working,report};
enum class Event {none,goBack,start,connect,host,menu,quit,resume,save,settings,network,
                  lab,sites,groups,fixtures,locations,travel,visit,compare,returnToWorld,
                  changeHost,port,rate,look,profile,hud,checks,check};
struct Choice {
    std::string label;
    Event event;
    int id{};
    std::string details,keys;
};
struct Cancel {bool quit;};

class FrontEnd {
    HWND win{};
    Page page=Page::title;
    std::string title,subtitle,section,notice,query;
    std::vector<Choice> rows;
    int selected{},scroll{};
    bool playing{},single{},admin{},comparison{},preserved{},typing{};
    POINT pointer{};
    bool quitWhenReady{};
    unsigned diagnostic{};
    static constexpr int x=62,w=414;
    static RECT viewport(HWND window) {
        RECT client{};
        GetClientRect(window,&client);
        int a=std::min(client.right,client.bottom*16/9),b=a*9/16;
        int l=(client.right-a)/2,t=(client.bottom-b)/2;
        return {l,t,l+a,t+b};
    }
    // Pointer focus must never move the row out from under a click.
    void reveal() {scroll=std::clamp(scroll,std::max(0,selected-8),selected);}
    int top() const {return page==Page::title?290:page==Page::report?483:page==Page::error?449:176;}
    int stride() const {return page==Page::title?72:rows.size()>7?51:61;}
    void draw(HDC target) const {
        auto dc=CreateCompatibleDC(target);
        auto bitmap=CreateCompatibleBitmap(target,1280,720);
        auto old=SelectObject(dc,bitmap);
        Canvas a(dc);
        a.riverlands();
        if(page==Page::title) {
            a.label(x,67,56,"A SIMPLE",a.paper,FW_BOLD,0,"Georgia");
            a.label(x,123,56,"LITTLE WORLD",a.paper,FW_BOLD,0,"Georgia");
            a.label(x,210,26,"What will you make of it?",a.sky);
        } else {
            a.label(x,38,16,"A   S I M P L E   L I T T L E   W O R L D",a.accent,FW_SEMIBOLD);
            a.label(x,73,title.size()>17?35:42,title,a.paper,FW_BOLD,0,"Georgia");
            a.label(x,131,19,subtitle,a.sky);
        }
        if(page==Page::title)a.label(1005,658,16,"Spatial Engine   " SPATIAL_ENGINE_VERSION,a.soft);
        for(int i=scroll;i<std::min(scroll+9,int(rows.size()));++i) {
            int y=top()+(i-scroll)*stride();
            auto active=i==selected;
            auto background=active?a.accent:RGB(29,64,63);
            a.box(x,y,w,stride()-9,background);
            a.label(x+19,y+(stride()-39)/2,23,rows[i].label,active?a.ink:a.paper,FW_SEMIBOLD);
            if(active)a.label(x+w-36,y+(stride()-39)/2,23,">",a.ink,FW_BOLD);
        }
        if(!rows.empty() && !rows[selected].details.empty()) {
            auto &row=rows[selected];
            bool station=row.event==Event::visit;
            int y=station?293:411;
            a.box(696,y,513,629-y,a.ink);
            a.box(696,y,5,629-y,a.accent);
            a.label(728,y+23,25,row.label,a.paper,FW_BOLD);
            if(station) {
                auto id=shared::stations.at(row.id).id;
                auto cap=shared::replayTickLimit(id);
                a.label(728,364,20,stationGuide(id),a.paper,FW_NORMAL,445);
                std::string scope="Isolated trial    /    12 m reach    /    ";
                scope+=cap?std::to_string(cap/60)+" s limit":"Native checkpoint";
                a.label(728,432,17,scope,a.sky,FW_SEMIBOLD);
                a.box(728,465,445,1,RGB(49,89,84));
            }
            a.label(728,479,20,row.details,a.soft,FW_NORMAL,445);
            a.label(728,570,17,row.keys,a.accent,FW_SEMIBOLD,445);
        }
        if(page==Page::report || page==Page::working) {
            a.box(x,185,1106,246,RGB(29,64,63));
            a.label(x+24,206,26,diagnostics[diagnostic].title,a.accent,FW_SEMIBOLD);
            a.label(x+24,262,22,notice,a.paper,FW_NORMAL,1040,"Consolas");
        }
        else if(page==Page::loading || page==Page::error)a.label(x,219,24,notice,a.paper,FW_NORMAL,433);
        else if(rows.size()>9)a.label(x,630,16,std::to_string(selected+1)+" / "+std::to_string(rows.size())+"   Scroll for more",a.sky);
        else if(!notice.empty())a.label(x,609,17,notice,a.accent,FW_SEMIBOLD,459);
        a.label(x,660,17,page==Page::lab?"Type a name or ID to find a trial      Enter   Open      Esc   Back":
            page==Page::search?"Backspace   Erase      Enter   Open      Esc   Clear":
            page==Page::working?"Please wait for this check to finish":page==Page::loading?"Esc   Cancel":page==Page::title?
            "Up / Down     Select          Enter     Confirm":"Up / Down     Select          Enter     Confirm          Esc     Back",a.soft);
        auto r=viewport(win);
        RECT client{};
        GetClientRect(win,&client);
        SetStretchBltMode(target,HALFTONE);
        SetBrushOrgEx(target,0,0,nullptr);
        StretchBlt(target,r.left,r.top,r.right-r.left,r.bottom-r.top,dc,0,0,1280,720,SRCCOPY);
        ExcludeClipRect(target,r.left,r.top,r.right,r.bottom);
        FillRect(target,&client,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        SelectObject(dc,old);
        DeleteObject(bitmap);
        DeleteDC(dc);
    }
    void choose(Page next,bool keep=false) {
        page=next;
        if(!keep) {selected=scroll=0;notice.clear();}
        rows.clear();
        typing=false;
        auto add=[&](std::string text,Event event,int id=0,std::string hint={},std::string keys={}) {
            rows.push_back({std::move(text),event,id,std::move(hint),std::move(keys)});
        };
        auto addBack=[&]{add("Back",Event::goBack);};
        auto toggle=[](bool flag){return flag?"On":"Off";};
        auto matches=[&](std::string_view text) {
            std::string key;
            for(char c:text) {
                if(c>='a' && c<='z')c+='A'-'a';
                if((c>='A' && c<='Z') || (c>='0' && c<='9'))key+=c;
            }
            return key.find(query)!=std::string::npos;
        };
        auto addStation=[&](int i) {
            auto &s=shared::stations[i];
            add(s.title,Event::visit,i,s.controls,
                std::string(s.ids)+"    /    "+std::to_string(s.x)+", "+std::to_string(s.z)+" m"+
                (admin?"\nSpace   Run or pause      Backspace   Reset":"\nObserve only"));
        };
        auto addLocations=[&] {
            auto place=[&](const char *name,int number,const char *hint) {
                if(page==Page::locations || matches(name) || matches("Riverlands"))
                    add(name,Event::travel,number,hint,"Riverlands    /    Press "+
                        (number==VK_F1?std::string("F1"):number==VK_F2?std::string("F2"):std::string(1,char(number)))+
                        " in the shared world");
            };
            place("Hillside",'1',"X digs a parcel. Y takes or returns the latest parcel. R restores free earth.");
            place("Oak",'2',"C four times fells the oak. Wait for the log to settle, then press 2 and G to take a beam.");
            place("River",'3',"F pours water from the reserve. T recovers it.");
            place("Overlook",'4',"Observe the tree from a distance. 2 returns to its base.");
            place("Workshop and sawbench",'5',"V sets a beam across two piers. J delivers a beam, then saws, splits, takes and loads fuel.");
            place("Cabin stove",'6',"I lights the range. K adjusts the flue, O the door and M the sash. U adds water.");
            place("West pier",'7',"Press Y to set down or lift a full parcel of earth. Remove the beam first.");
            place("East pier",'8',"Press Y to set down or lift a full parcel of earth. Two piers support a beam.");
            place("Workshop cistern",'9',"T moves the cup. Z opens or closes the tap. Return the cup to the shelf, then 6 and F to pour.");
            place("Workshop objects",VK_PRIOR,"GEO-08 MAT-03 RIG-03. PgDn cycles. Delete cuts, 5 then Home deposits. End releases the support.");
            place("Watermill",VK_F1,"X gate, C brake, V clutch and L load. A finite Riverlands supply. See HYD-03 for the lab control.");
            place("Next watermill",VK_F2,"Cycle through authored sites. T takes 250 mL after the race clears. 9 then G delivers to the cistern.");
        };
        using enum Event;
        switch(page) {
        case Page::title:
            title="Title";
            add("Single Player",start);
            add("Multiplayer",network);
            add("Settings",settings);
            add("Exit",quit);
            break;
        case Page::connect:
            title="Multiplayer";subtitle="Trusted local TCP only. No encryption.";
            add("Address     "+addressText,changeHost,0,"Select localhost or 127.0.0.1. Start a dedicated server or host a game on this computer.");
            add("Port             "+portText,port,0,"Type a port from 1 to 65535. Backspace erases a digit. Enter selects Connect.");
            add("Connect",connect,0,"Join a game on this computer. You must run the same game version as the host.");
            add("Host a game",host,0,"Play with others on this computer. Leaving this session stops the host.");
            addBack();
            if(!keep)selected=2;
            break;
        case Page::settings: {
            title="Settings";subtitle="Client preferences";
            auto fps=Preferences::rates[prefs.rate];
            add("Frame limit             "+(fps?std::to_string(fps)+" fps":std::string("Uncapped")),rate,0,
                "Limit presentation frequency. Display synchronization can still limit frame rate.");
            add("Mouse look             "+std::to_string(50+25*prefs.sensitivity)+"%",look,0,
                "Drag in the game window to turn. This setting changes the distance you turn.");
            add(std::string("Performance overlay     ")+toggle(prefs.profile),profile,0,
                "Show live measurements. F3 toggles the overlay. F4 exports a profile while it is open.");
            add(std::string("Game hints             ")+toggle(prefs.hud),hud,0,
                "Show or hide the in-game readouts. H toggles the current view.");
            addBack();
            break;
        }
        case Page::pause:
            title=comparison?"Comparison":single?"Paused":"Multiplayer";
            subtitle=comparison?"Local trial paused":single?"Private Riverlands":"The server keeps running";
            add("Resume",resume);
            add("World Laboratory",lab);
            if(comparison)add(preserved?"Return to Riverlands":"Enter Riverlands",returnToWorld);
            else if(admin)add("Save",save);
            add("Settings",settings);
            add("Main menu",menu,0,"End this session. Unsaved progress will be lost.");
            add("Exit",quit,0,"Close the application. Unsaved progress will be lost.");
            break;
        case Page::lab:
            query.clear();
            title="World Laboratory";subtitle=comparison?"Local comparisons":"Shared world locations";
            if(comparison)add(preserved?"Return to Riverlands":"Enter Riverlands",returnToWorld);
            else {
                add("Riverlands",locations,0,"Dig earth, fell the oak, build two piers or fuel the workshop stove.");
                std::string_view last;
                for(auto &station:shared::stations)if(last!=station.category) {
                    last=station.category;
                    add(station.category,sites,0,"Visit a station in the shared world. Active experiments continue after you leave.",
                        admin?"Host controls enabled":"Observe the host's experiment");
                }
            }
            if(single || comparison) {
                add("Technical checks",checks,0,
                    "Run an independent, bounded inspection here. These checks use their own inputs.");
                add("Local comparisons",groups,0,
                    "Open a separate reference scene. The private world stays active. Changes in this scene stay local.");
            }
            addBack();
            break;
        case Page::search:
            title="Find an experiment";
            if(!comparison)addLocations();
            if(!comparison)for(int i=0;i<int(shared::stations.size());++i) {
                auto &s=shared::stations[i];
                if(matches(s.title) || matches(s.ids) || matches(s.category))addStation(i);
            }
            if(single || comparison) {
                for(int i=0;i<int(std::size(diagnostics));++i) {
                    auto &d=diagnostics[i];
                    if(matches(d.title) || matches(d.ids))
                        add(d.title,check,i,d.detail,std::string("Technical check    /    ")+d.ids);
                }
                for(int i=0;i<int(std::size(comparisons));++i) {
                    auto &item=comparisons[i];
                    if(matches(item.title) || matches(item.ids) || matches(item.section))
                        add(item.title,compare,i,item.hint,std::string("Local comparison    /    ")+item.ids);
                }
            }
            subtitle=query+"     /     "+std::to_string(rows.size())+" results";
            addBack();
            break;
        case Page::locations:
            title="Riverlands";subtitle="World Laboratory";
            addLocations();
            addBack();
            break;
        case Page::sites:
            title=section;subtitle="World Laboratory";
            for(int i=0;i<int(shared::stations.size());++i)
                if(section==shared::stations[i].category)addStation(i);
            addBack();
            break;
        case Page::groups: {
            title="Local comparisons";subtitle="Separate reference scenes";
            std::string_view last;
            for(auto &item:comparisons)if(last!=item.section) {
                last=item.section;
                add(item.section,fixtures);
            }
            addBack();
            break;
        }
        case Page::fixtures:
            title=section;subtitle="Local comparison    /    Separate state";
            for(int i=0;i<int(std::size(comparisons));++i) {
                auto &item=comparisons[i];
                if(section==item.section)add(item.title,compare,i,item.hint,item.ids);
            }
            addBack();
            break;
        case Page::checks:
            title="Technical checks";subtitle="Local diagnostics";
            for(int i=0;i<int(std::size(diagnostics));++i) {
                auto &d=diagnostics[i];
                add(d.title,check,i,d.detail,d.ids);
            }
            addBack();
            break;
        case Page::working:case Page::report:
            title="Technical checks";subtitle=diagnostics[diagnostic].ids;
            if(page==Page::report)addBack();
            else notice="Running...";
            break;
        case Page::loading:title="Please wait";subtitle="Preparing your session";break;
        case Page::error:title="Session ended";subtitle="";add("Main menu",menu);add("Exit",quit);break;
        }
        if(std::getenv("ASLW_UI_TRACE")) {
            std::cout<<"UI Items";
            for(auto &row:rows)std::cout<<"|"<<row.label;
            std::cout<<std::endl;
            trace(title);
        }
        if(win)InvalidateRect(win,nullptr,FALSE);
    }
    void previous() {
        switch(page) {
        case Page::title: case Page::pause: case Page::error:
            result.event=page==Page::title?Event::quit:page==Page::pause?Event::resume:Event::menu;break;
        case Page::sites:case Page::locations:case Page::groups:case Page::checks:case Page::search:choose(Page::lab);break;
        case Page::working:return;
        case Page::report:choose(Page::checks);selected=int(diagnostic);reveal();break;
        case Page::fixtures:choose(Page::groups);break;
        case Page::loading:result.event=Event::menu;break;
        default:choose(playing?Page::pause:Page::title);
        }
    }
    void activate() {
        if(rows.empty())return;
        using enum Event;
        auto row=rows[selected];
        switch(row.event) {
        case goBack:previous();return;
        case settings:choose(Page::settings);return;
        case network:choose(Page::connect);return;
        case sites:section=row.label;choose(Page::sites);return;
        case locations:choose(Page::locations);return;
        case lab:choose(Page::lab);return;
        case groups:choose(Page::groups);return;
        case checks:choose(Page::checks);return;
        case check:
            diagnostic=unsigned(row.id);
            choose(Page::working);
            return;
        case fixtures:section=row.label;choose(Page::fixtures);return;
        case changeHost:addressText=addressText=="localhost"?"127.0.0.1":"localhost";choose(page,true);return;
        case port:selected=2;typing=false;break;
        case connect:case host:
            try {shared::parsePort(portText);}
            catch(const std::exception &) {notice="Use a port between 1 and 65535.";selected=1;break;}
            [[fallthrough]];
        default:result=row;return;
        case rate:prefs.rate=(prefs.rate+1)%std::size(Preferences::rates);break;
        case look:prefs.sensitivity=(prefs.sensitivity+1)%7;break;
        case profile:prefs.profile=!prefs.profile;break;
        case hud:prefs.hud=!prefs.hud;break;
        }
        if(page==Page::settings)notice=prefs.write()?"Saved":"Could not save settings. Changes apply this session.";
        choose(page,true);
    }
    void input(int key) {
        GetCursorPos(&pointer);
        if(key==VK_ESCAPE){previous();return;}
        if(rows.empty())return;
        if(page==Page::lab || page==Page::search) {
            if(key==VK_BACK && !query.empty())query.pop_back();
            else if((key>='A' && key<='Z') || (key>='0' && key<='9')) {
                if(query.size()<28)query+=char(key);
            } else if(page==Page::search && (key==VK_SPACE || key==VK_OEM_MINUS || key==VK_SUBTRACT))return;
            else return navigate(key);
            choose(query.empty()?Page::lab:Page::search);
            return;
        }
        navigate(key);
    }
    void navigate(int key) {
        int count=int(rows.size());
        if(key==VK_RETURN || key==VK_SPACE){activate();return;}
        if(page==Page::connect && selected==1 && (key==VK_BACK || (key>='0' && key<='9'))) {
            notice.clear();
            if(key==VK_BACK){if(!portText.empty())portText.pop_back();}
            else {
                if(!typing)portText.clear();
                if(portText.size()<5)portText.push_back(char(key));
            }
            choose(page,true);
            typing=true;
            return;
        }
        if(key==VK_HOME)selected=0;
        if(key==VK_END)selected=count-1;
        if(key==VK_PRIOR)selected=std::max(0,selected-9);
        if(key==VK_NEXT)selected=std::min(count-1,selected+9);
        if(key==VK_UP || (key==VK_TAB && GetKeyState(VK_SHIFT)<0))selected=(selected+count-1)%count;
        else if(key==VK_DOWN || key==VK_TAB)selected=(selected+1)%count;
        reveal();
        typing=false;
        InvalidateRect(win,nullptr,FALSE);
    }
    static LRESULT CALLBACK receive(HWND window,UINT message,WPARAM wParam,LPARAM lParam) {
        auto p=reinterpret_cast<FrontEnd *>(GetWindowLongPtr(window,GWLP_USERDATA));
        if(!p)return DefWindowProcA(window,message,wParam,lParam);
        switch(message) {
        case WM_ERASEBKGND:return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            auto dc=BeginPaint(window,&ps);
            p->draw(dc);
            EndPaint(window,&ps);
            return 0;
        }
        case WM_PRINTCLIENT:
            p->draw(reinterpret_cast<HDC>(wParam));return 0;
        case WM_CLOSE:
            if(p->page==Page::working)p->quitWhenReady=true;
            else p->result.event=Event::quit;
            return 0;
        case WM_KEYDOWN:
            if(!(lParam&(1<<30)) || wParam==VK_BACK || wParam==VK_UP || wParam==VK_DOWN)
                p->input(wParam>=VK_NUMPAD0 && wParam<=VK_NUMPAD9?int(wParam-VK_NUMPAD0)+'0':int(wParam));
            return 0;
        case WM_MOUSEWHEEL: {
            int last=int(p->rows.size())-1;
            if(last<0)return 0;
            int delta=GET_WHEEL_DELTA_WPARAM(wParam)<0?1:-1;
            p->scroll=std::clamp(p->scroll+delta,0,std::max(0,last-8));
            p->selected=std::clamp(p->selected+delta,0,last);
            p->reveal();
            InvalidateRect(window,nullptr,FALSE);
            return 0;
        }
        case WM_LBUTTONDOWN:case WM_MOUSEMOVE: {
            // Resizing or showing a window can emit mouse movement with the
            // pointer stationary. Keep the keyboard selection in that case.
            POINT now{};
            GetCursorPos(&now);
            if(message==WM_MOUSEMOVE && now.x==p->pointer.x && now.y==p->pointer.y)return 0;
            p->pointer=now;
            auto r=viewport(window);
            if(r.right<=r.left || r.bottom<=r.top)return 0;
            int u=(GET_X_LPARAM(lParam)-r.left)*1280/(r.right-r.left);
            int v=(GET_Y_LPARAM(lParam)-r.top)*720/(r.bottom-r.top)-p->top();
            int row=p->scroll+v/p->stride();
            if(u>=x && u<x+w && v>=0 && row<std::min(p->scroll+9,int(p->rows.size())) && v%p->stride()<p->stride()-9) {
                if(p->selected!=row) {
                    p->selected=row;
                    p->typing=false;
                    InvalidateRect(window,nullptr,FALSE);
                }
                // Clicking Port gives it keyboard focus. Enter explicitly
                // advances to Connect after the user has finished editing.
                if(message==WM_LBUTTONDOWN && p->rows[row].event!=Event::port)p->activate();
            }
            return 0;
        }
        }
        return DefWindowProcA(window,message,wParam,lParam);
    }
    void open() {
        GetCursorPos(&pointer);
        if(!win) {
            WNDCLASSA wc{};
            wc.lpfnWndProc=receive;
            wc.lpszClassName="SpatialFrontEnd";
            wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
            wc.hInstance=GetModuleHandle(nullptr);
            RegisterClassA(&wc);
            RECT work{},trim{};
            SystemParametersInfoA(SPI_GETWORKAREA,0,&work,0);
            AdjustWindowRect(&trim,WS_OVERLAPPEDWINDOW,FALSE);
            int dx=trim.right-trim.left,dy=trim.bottom-trim.top;
            int units=std::max(1,std::min({80,int(work.right-work.left-dx)/16,int(work.bottom-work.top-dy)/9}));
            int width=units*16+dx,height=units*9+dy;
            win=CreateWindowA(wc.lpszClassName,"A Simple Little World",WS_OVERLAPPEDWINDOW,
                (work.left+work.right-width)/2,(work.top+work.bottom-height)/2,width,height,
                nullptr,nullptr,wc.hInstance,nullptr);
            if(!win)throw std::runtime_error("Could not create the main menu");
            SetWindowLongPtr(win,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this));
        }
        if(!IsWindowVisible(win)) {
            ShowWindow(win,SW_SHOW);
            SetForegroundWindow(win);
        }
        RedrawWindow(win,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW);
    }
    void pump() {
        MSG msg{};
        while(result.event==Event::none && PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) {
            if(msg.message==WM_QUIT){result.event=Event::quit;return;}
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    void pollCheck(std::future<std::string> &work) {
        try {
            if(!work.valid()) {
                work=std::async(std::launch::async,[index=diagnostic]{return runDiagnostic(index);});
            }
            if(work.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready)return;
            auto answer=work.get();
            choose(Page::report);
            notice=std::move(answer);
            trace(std::string("Completed ")+diagnostics[diagnostic].title);
        } catch(const std::exception &e) {
            choose(Page::report);
            notice=std::string("Check failed. ")+e.what();
            trace("Check failed");
        }
        if(quitWhenReady)result.event=Event::quit;
    }
    Choice result{};
public:
    Preferences prefs;
    std::string addressText="127.0.0.1",portText=std::to_string(shared::defaultPort);
    FrontEnd()=default;
    FrontEnd(const FrontEnd &)=delete;
    ~FrontEnd() {if(win)DestroyWindow(win);}
    void hide() {if(win)ShowWindow(win,SW_HIDE);}
    Choice run(Page initial,std::string message={},std::function<void()> service={}) {
        std::future<std::string> work;
        quitWhenReady=false;
        result={};
        choose(initial);
        notice=std::move(message);
        open();
        while(result.event==Event::none) {
            pump();
            if(result.event!=Event::none)break;
            if(service)service();
            if(page==Page::working)pollCheck(work);
            MsgWaitForMultipleObjectsEx(0,nullptr,(service || work.valid())?40:INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        }
        return result;
    }
    Choice main(std::string error={}) {
        playing=false;
        auto page=error.empty()?Page::title:Page::error;
        return run(page,std::move(error));
    }
    Choice pause(bool browser,bool embedded,bool controls,bool local,bool held,std::function<void()> service) {
        playing=true;single=embedded;admin=controls;comparison=local;preserved=held;
        return run(browser?Page::lab:Page::pause,{},std::move(service));
    }
    void progress(std::string text) {
        result={};
        choose(Page::loading);
        notice=std::move(text);
        open();
        checkCancel();
    }
    void checkCancel() {
        pump();
        if(result.event!=Event::none)throw Cancel{result.event==Event::quit};
    }
};
} // namespace clearing::ui
