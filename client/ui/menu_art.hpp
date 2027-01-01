#pragma once
#include <algorithm>
#include <string_view>
#include <initializer_list>
#include <cmath>

namespace clearing::ui {
// Paint once per menu change in logical 1280 x 720 units. The title screen
// has no dependency on a renderer, terrain generation or a running world.
struct Canvas {
    HDC dc;
    static constexpr auto paper=RGB(254,244,214),sky=RGB(157,222,202),
        ink=RGB(15,42,44), accent=RGB(255,203,125), soft=RGB(197,217,201);
    explicit Canvas(HDC target):dc(target) {
        SelectObject(dc,GetStockObject(NULL_PEN));
        SelectObject(dc,GetStockObject(DC_BRUSH));
        SetBkMode(dc,TRANSPARENT);
    }
    void box(int x,int y,int w,int h,COLORREF color) {
        RECT r{x,y,x+w,y+h};
        SetDCBrushColor(dc,color);
        FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    }
    void shape(COLORREF color,std::initializer_list<POINT> points) {
        SetDCBrushColor(dc,color);
        Polygon(dc,points.begin(),static_cast<int>(points.size()));
    }
    void label(int x,int y,int size,std::string_view text,COLORREF color,int weight=FW_NORMAL,
               int width=0,const char *face="Segoe UI") {
        auto font=CreateFontA(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,
                              ANTIALIASED_QUALITY,0,face);
        auto old=SelectObject(dc,font);
        SetTextColor(dc,color);
        RECT r{x,y,x+(width?width:1280),720};
        DrawTextA(dc,text.data(),static_cast<int>(text.size()),&r,DT_NOPREFIX|(width?DT_WORDBREAK:DT_SINGLELINE));
        SelectObject(dc,old);
        DeleteObject(font);
    }
    void fir(int x,int y,int h,COLORREF color) {
        int w=std::max(1,h/50);
        box(x-w,y-h*3/4,w*2,h*3/4,color);
        for(int i=0;i<5;++i) {
            int a=y-h+i*h/8,b=a+h/3,r=h*(12+3*i)/100;
            shape(color,{{x,a},{x+r,b},{x,b-h/26},{x-r,b}});
        }
    }
    void riverlands() {
        for(int j=0;j<345;++j)
            box(0,j,1280,1,RGB(117+136*j/345,181+38*j/345,184-35*j/345));
        SetDCBrushColor(dc,RGB(255,242,192));
        Ellipse(dc,865,127,1017,279);
        shape(RGB(251,229,186),{{683,196},{741,186},{789,188},{863,196}});
        shape(RGB(251,229,186),{{1066,122},{1148,108},{1194,109},{1279,122}});
        shape(RGB(169,158,144),{{454,360},{633,189},{684,243},{782,179},{932,332},{1112,214},{1280,324},{1280,402},{454,402}});
        shape(paper,{{702,231},{782,179},{846,245},{792,217},{786,226},{766,208}});
        shape(RGB(84,125,125),{{494,119},{629,245},{699,271},{786,344},{925,385},{1119,282},{1260,156},{1280,172},{1280,410},{494,410}});
        shape(RGB(43,95,91),{{518,273},{631,327},{743,339},{808,367},{940,393},{1071,344},{1144,307},{1280,287},{1280,440},{518,440}});
        for(int i=0;i<130;++i) {
            int x=552+i*6;
            fir(x,399-std::abs(925-x)/4,18+(i*47%16),RGB(43,95,91));
        }
        box(0,393,1280,327,RGB(88,155,148));
        for(int i=0;i<60;++i) {
            int y=397+i*4;
            box(940+(i*79)%108-70-i/2,y,32+(i*13)%55,1+i/18,RGB(243,204,144));
        }
        shape(RGB(25,75,71),{{530,309},{697,380},{730,409},{895,439},{654,454},{539,562}});
        shape(RGB(28,69,66),{{1280,280},{1163,347},{1060,426},{991,446},{1240,458},{1280,520}});
        for(int i=0;i<16;++i) {
            fir(1096+i*15,418-i*3,62+(i*23)%63,RGB(28,69,66));
            fir(572+i*12,424,54+(i*29)%56,RGB(25,75,71));
        }
        shape(ink,{{0,443},{605,439},{696,512},{816,550},{936,597},{683,615},{719,720},{0,720}});
        shape(ink,{{1280,416},{1201,478},{1102,538},{1033,543},{940,645},{756,670},{610,720},{1280,720}});
        fir(1167,568,255,ink); fir(1253,598,406,ink); fir(1071,570,146,ink);
        fir(650,571,267,ink); fir(703,553,138,ink); fir(573,506,352,ink);
        for(int i=0;i<3;++i) {
            int x=789+i*38,y=99+(i*19)%34;
            shape(ink,{{x-13,y},{x,y+4},{x+13,y-3},{x,y+8}});
        }
        box(0,0,535,720,ink);
        shape(ink,{{534,0},{615,0},{561,214},{603,424},{534,720}});
    }
};
} // namespace clearing::ui
