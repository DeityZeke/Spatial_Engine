#pragma once
#include "shared_world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include "suspensions.hpp"
#include <numbers>
#include <windows.h>

namespace clearing::shared {
// Instrument projection only. No clock, interpolation or simulated pose.
// Use the committed sample delivered with this frame, including while paused.
inline void drawStation(HDC dc,const Frame &frame) {
    if(frame.station<0)return;
    const auto id=stations.at(frame.station).id;
    const auto &[a,b,c,d,e,f,g,h]=frame.sample.values;
    constexpr COLORREF base=RGB(18,31,32),edge=RGB(52,81,80),mint=RGB(141,237,212),
                       gold=RGB(255,200,117),cyan=RGB(88,182,219),cream=RGB(250,247,229);
    auto saved=SaveDC(dc);
    if(!saved)return;
    IntersectClipRect(dc,678,140,1004,402);
    SelectObject(dc,GetStockObject(DC_PEN));
    SelectObject(dc,GetStockObject(DC_BRUSH));
    auto box=[&](int x,int y,int w,int z,COLORREF color) {
        SetDCPenColor(dc,color);SetDCBrushColor(dc,color);
        Rectangle(dc,x,y,x+w,y+z);
    };
    auto line=[&](int x,int y,int u,int v,COLORREF color) {
        SetDCPenColor(dc,color);
        MoveToEx(dc,x,y,nullptr);
        LineTo(dc,u,v);
    };
    auto text=[&](int x,int y,const char *label,COLORREF color) {
        SetTextColor(dc,color);
        TextOutA(dc,x,y,label,int(std::strlen(label)));
    };
    auto rotor=[&](int x,int y,int r,double angle,COLORREF color) {
        SetDCPenColor(dc,color);SetDCBrushColor(dc,base);
        Ellipse(dc,x-r,y-r,x+r,y+r);
        for(int i=0;i<8;++i) {
            double theta=angle+i*std::numbers::pi/4;
            line(x,y,x+int(r*std::cos(theta)),y-int(r*std::sin(theta)),i?edge:color);
        }
        box(x-2,y-2,5,5,color);
    };
    auto length=[](double value,double scale=1.) {
        return int(145*std::clamp(value/scale,0.,1.));
    };
    auto column=[&](int x,int value,COLORREF color) {
        box(x,201,46,149,edge);
        box(x+2,203,42,145,base);
        if(value)box(x+2,348-value,42,value,color);
    };
    auto stores=[&](double first,double second,double capacity) {
        column(702,length(first,capacity),cyan);
        column(933,length(second,capacity),mint);
    };
    auto pairBars=[&](double first,double second) {
        auto scale=std::max({std::abs(first),std::abs(second),1.e-12});
        column(742,length(std::abs(first),scale),cyan);
        column(886,length(std::abs(second),scale),gold);
    };
    auto triple=[&](double first,double second,double third) {
        auto scale=std::max({std::abs(first),std::abs(second),std::abs(third),1.e-12});
        column(719,length(std::abs(first),scale),cyan);
        column(818,length(std::abs(second),scale),mint);
        column(917,length(std::abs(third),scale),gold);
    };
    box(678,140,326,262,base);
    for(int y=203;y<349;y+=29)line(695,y,986,y,edge);
    text(695,151,"Station instruments",cream);
    const char *label="Current state";
    using enum Trial;
    switch(id) {
    case ear:
        column(742,length(a),gold);column(886,length(b),mint);
        label="Fire intensity / listener gain";
        break;
    case panSound:case jetSound:
        column(742,length(a),gold);column(886,length(b),cyan);
        label=id==panSound?"Sizzle / bubbling":"Stream / impact gain";
        break;
    case sourceAir:case residualAir:
        pairBars(a,b);label="Relative flow magnitudes";
        break;
    case airPair:case wallAir:
        pairBars(a,b);label="Relative active cell counts";
        break;
    case canopyAir:
        pairBars(b,c);label="Soot / aligned cell counts";
        break;
    case bearingDrive:
        pairBars(a,b);label="Relative candidate counts";
        break;
    case toothDrive:
        rotor(763,271,60,a,gold);rotor(918,271,60,b,mint);
        label="Output angles / radians";
        break;
    case archEdit:case stoveFaces:
        pairBars(a,b);label="Relative triangle counts";
        break;
    case stoveCopies:
        pairBars(c,d);label="Private / shared bytes";
        break;
    case panelMove:
        pairBars(c,d);label="Relative face temperatures";
        break;
    case oakStock:
        triple(a,b,c);label="Oak / loose / packet mass";
        break;
    case foldedRidge:
        pairBars(a,b);label="Excavated volume by owner";
        break;
    case habitat:
        column(742,length(f),gold);column(886,length(g),cyan);
        label="Warmth / moisture";
        break;
    case wheel:case feedback:case governor:
        stores(c,d,1500.);
        rotor(841,274,64,a,gold);
        label="Left and right stores / rotor angle";
        break;
    case gate:case winch:
        stores(a,b,1000.);
        box(824,337-length(c,.30),34,10,gold);
        line(841,201,841,338-length(c,.30),gold);
        label="Water / gate lift / water";
        break;
    case lever:case leverWater: {
        int dx=int(116*std::cos(a)),dy=int(116*std::sin(a));
        line(841-dx,270+dy,841+dx,270-dy,cream);
        box(836,265,10,10,mint);
        box(829-dx,270+dy,24,2+length(c,60),cyan);
        box(829+dx,270-dy,24,2+length(d,60),gold);
        label="Hinge angle and suspended loads";
        break;
    }
    case pendulum:case lightBob:case heavyBob: {
        auto metres=id==pendulum?1.:id==lightBob?content::shortWood.length:content::longIron.length;
        int x=841+int(98*metres*std::sin(a)),y=205+int(98*metres*std::cos(a));
        line(841,205,x,y,cream);
        box(837,201,8,8,cyan);
        box(x-8,y-8,16,16,id==heavyBob?cream:gold);
        label="Angle from vertical";
        break;
    }
    case spill:
        stores(a,b,48);column(818,length(e,48),gold);
        label="Left store / tank / right store";
        break;
    case tank:
        column(742,length(a,3.),cyan);column(886,length(b,3.),gold);
        label="Water level and bottom of timber";
        break;
    case pipe:case valley:case flume:case pool:case basin:case settled: {
        double left=a,right=id==basin?e:b;
        stores(left,right,std::max({left,right,1.e-6}));
        label=id==pipe || id==basin || id==settled?"Relative water masses":"Relative water levels";
        break;
    }
    case timber:case pitching:
        rotor(841,275,62,id==timber?b:c,gold);
        label=id==timber?"Log yaw":"Beam pitch";
        break;
    case shelf:case beam:case impact:case stack:case columns:case ramp:case rolling: {
        auto mark=[&](double x,double y,COLORREF color) {
            box(835+int(92*std::clamp(x,-1.4,1.4)),340-int(90*std::clamp(y,0.,1.65)),12,12,color);
        };
        mark(c,d,gold);mark(a,b,mint);
        label="Tracked centres in the vertical plane";
        break;
    }
    case traction:
        rotor(841+int(78*std::clamp(a,-1.5,1.5)),234,28,b,gold);
        rotor(841+int(78*std::clamp(c,-1.5,1.5)),315,28,d,cyan);
        label="Disc positions and rotation";
        break;
    case shaft:
        rotor(841,275,72,a,gold);label="Shaft angle";
        break;
    case train:
        rotor(748,275,42,a,mint);rotor(841,275,42,b,gold);rotor(934,275,42,c,cyan);
        label="Driven, middle and output angles";
        break;
    case pair:case teeth:case pegs:case crossed:case sails:case mill:case yaw:
        rotor(768,275,61,a,gold);rotor(914,275,61,b,mint);
        label=id==yaw?"Head and rotor angles":"Input and output angles";
        break;
    case air:
        column(719,length(a,250.),cyan);column(818,length(b,250.),mint);column(917,length(c,250.),gold);
        label="Control / series / experimental, 0-250 C";
        break;
    case forge:case range:
        column(742,length(a,900.),gold);column(886,length(b,90.),mint);
        label="Plate 0-900 C / room air 0-90 C";
        break;
    case heat:
        column(719,length(b,120.),cyan);column(818,length(c,120.),mint);column(917,length(d,120.),gold);
        label="Stored / input / bath, 0-120 kJ";
        break;
    case clock:
        pairBars(a,b);label="Relative beats, tower and case";
        break;
    case cord: {
        int y=201+length(a,1.5);
        box(814,198,54,5,mint);
        line(841,203,841,y,cream);box(831,y-5,20,10,gold);
        label="Suspended mass, 0-1.5 m";
        break;
    }
    case cloth: {
        int y=215+int(120*std::clamp(a,-.1,1.));
        box(719,210,10,10,mint);box(953,210,10,10,mint);
        line(724,215,841,y,cream);line(841,y,958,215,cream);
        box(835,y-6,12,12,gold);
        label="Centre sag below pins, 0-1 m";
        break;
    }
    case tie:
        pairBars(a,b);label="Relative tension and strength";
        break;
    case tipping:
        rotor(768,275,61,d,gold);rotor(914,275,61,e,mint);
        label="Initial and final angles";
        break;
    case tumble:
        pairBars(d,f);label="Normal / vertical speed magnitudes";
        break;
    case grains:case activity:
        for(int i=0;i<8;++i)box(707+34*i,264,28,28,i<a?gold:edge);
        label=id==grains?"Past wall / total":"Sleeping / total";
        break;
    case gears:case swell:
        pairBars(a,b);label=id==gears?"Relative ring speeds":"Surface and deep speed magnitudes";
        break;
    case weather:
        triple(a,b,d);label="Ice + snow / runoff / film + vapour";
        break;
    case grove:
        triple(a,b,d);label="Relative soil / tank / losses";
        break;
    case core:
        pairBars(a,b);label="Relative rock and heat leaf counts";
        break;
    case evidence:
        pairBars(a,b);label="Current / prepared revision";
        break;
    case bounds:
        pairBars(a,b);label="Candidates and positive volume hits";
        break;
    case inertia:
        triple(c,d,e);label="Relative inertia, XX / YY / ZZ";
        break;
    case stock:
        pairBars(a,b);label="Relative stock and pooled mass";
        break;
    case pages:case partition:case cache:
        pairBars(c,d);label="Relative pressure row counts";
        break;
    case barrier:
        pairBars(a,b);label="Wind and panel speed magnitudes";
        break;
    case buoyant:
        triple(a,b,c);label="Gas / exported / reserve energy";
        break;
    case exterior:case drift:
        pairBars(a,b);label="Relative retained / exported smoke";
        break;
    case resolution:
        pairBars(a,b);label="Relative unknown counts";
        break;
    case oxygen:
        triple(a,b,c);label="Fine / coarse / fixed record counts";
        break;
    case selective:
        pairBars(a,b);label="Relative write counts";
        break;
    case renewals:
        triple(a,b,c);label="Renewals / holds / shared";
        break;
    case deferred:
        triple(a,b,c);label="Deferred / settled / refreshed";
        break;
    case frequency:
        triple(d,e,f);label="Relative steps at 10 / 12 / 20 Hz";
        break;
    case diffusion:
        triple(a,b,c);label="Owners / crossings / doses";
        break;
    case blockEdit:
        pairBars(a,b);label="Relative body and fragment mass";
        break;
    case plane: {
        int y=340-length(a,1.2);
        line(707,348,974,348,cream);box(833,y-8,16,16,gold);
        label="Height above plane, 0-1.2 m";
        break;
    }
    case twins:
        triple(a,c,b);label="North / flight / south by mass";
        break;
    case workshop:
        for(int i=0;i<64;++i)box(753+22*(i%8),204+18*(i/8),17,14,i<a?gold:edge);
        label="Active shafts / total";
        break;
    case plumes:
        triple(d,e,f);label="Records at 1 / 6 / 384 m spacing";
        break;
    case observer:
        triple(e,f,g);label="Reader / prepared / history bytes";
        break;
    case population:
        pairBars(c,g);label="Current / held logical index bytes";
        break;
    case seam:case boards:
        pairBars(a,b);label=id==seam?"Root and detached mass":"Cabin and fence mass";
        break;
    case firewood:
        triple(c,d,e/.375);label="Bench / hand / loaded quarters";
        break;
    case panel:
        pairBars(a,b);label="Two face temperatures, relative";
        break;
    case plates:
        triple(a,b,c);label="Active / total / queued stores";
        break;
    case copper:
        triple(c,d,e);label="Air / contact / radiant magnitudes";
        break;
    case pane:
        triple(b,c,d);label="Relative film / falling / collected";
        break;
    case tap:
        triple(a,d,e);label="Tank / cup / missed, by mass";
        break;
    case awning:
        triple(a,b,c);label="Bucket / spill / cup, by volume";
        break;
    case openings:
        triple(a,b,c);label="Door / flue / side flow magnitudes";
        break;
    case breath: {
        int y=348-length(b,3.2),eye=348-length(a,3.2);
        box(784,203,114,y-203,edge);
        line(777,y,905,y,mint);
        line(813,eye,869,eye,gold);box(837,eye-4,8,8,gold);
        label="Probe and layer interface, 0-3.2 m";
        break;
    }
    case hillside:
        triple(a,b,c);label="Relative valley / porch / uphill";
        break;
    case settlement:
        triple(e,f,g);label="Emitted / returned / indoors";
        break;
    case charges:
        column(742,length(a,.005),cyan);column(886,length(b,.005),gold);
        label="Burnt mass, 0-5 g per charge";
        break;
    case breach:
        triple(a,b,c);label="North / south / reserve mass";
        break;
    default: {
        // The replay instruments have separate SI units. Display individual
        // numbers rather than inferring comparable ranges.
        for(int i=0;i<8;++i) {
            char line[36]{};
            std::snprintf(line,sizeof(line),"%02d    %+.5g",i+1,frame.sample.values[i]);
            text(702+(i%2)*145,210+(i/2)*36,line,i%2?mint:gold);
        }
        label="Raw channels / unused channels zero";
    }
    }
    text(695,365,label,mint);
    RestoreDC(dc,saved);
}
}
