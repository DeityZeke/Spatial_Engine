#include "geography.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing;
using Recipe=Geography::Recipe;
using Mode=Geography::Mode;

void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("joint check failed at line "+std::to_string(at.line()));
}
double timeUs(auto f) {
    using Clock=std::chrono::steady_clock;
    auto start=Clock::now();
    f();
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
double median(auto values) {
    std::sort(values.begin(),values.end());
    return values[values.size()/2];
}

// Same nine controls as mesa.cpp, plus a transect through the second owner.
struct Site {const char *name; double left,right; bool positive=false;};
struct Plane {const char *name; double base; bool dip=false;};
constexpr Site west{"west",4,5.75},north{"second",-14.75,-13,true};
constexpr Plane foot{"foot",2.25},lowerFoot{"foot",1.85};
double level(Recipe key,Plane plane,double x,double z) {
    return plane.base+(plane.dip?dot(key.worldDip(),Vec{x,0,z}):0.);
}
double crossing(Recipe key,Site line,Plane plane,double x) {
    const int sign=line.positive?-1:1;
    const double origin=line.positive?11.:-13.;
    auto error=[&](double t) {
        double z=origin+sign*t;
        return formations::rollingLand(key,x,z)-level(key,plane,x,z);
    };
    check(error(0)<0 && error(7)>0);
    double lo=0,hi=0;
    for(int i=1;i<=7*64;++i) {
        double t=i/64.;
        if(error(t)<0)check(!hi);
        else if(!hi){lo=t-1./64;hi=t;}
    }
    for(int i=0;i<48;++i) {
        auto m=.5*(lo+hi);
        if(error(m)<0)lo=m;else hi=m;
    }
    check(std::abs(error(hi))<1.e-9);
    return origin+sign*hi;
}

struct Errors {
    double lo=1.e20,hi=-1.e20,previous=0,variation=0,square=0;
    void add(double e) {
        if(lo<=hi)variation+=std::abs(e-previous);
        lo=std::min(lo,e);hi=std::max(hi,e);
        square+=e*e;previous=e;
    }
    void write(int n) const {
        std::cout<<','<<std::sqrt(square/n)<<','<<std::max(-lo,hi)<<','<<hi-lo<<','<<variation;
    }
};
void profile(const Geography &lab,const char *mode,Site line,Plane plane) {
    auto key=lab.recipe();
    auto &tile=*lab.tiles()[line.positive];
    constexpr int count=257;
    std::array<Vec,count> down,along;
    double start=line.positive?11.:-13.,sign=line.positive?-1.:1.;
    Vec d{0,plane.dip?sign*key.worldDip().z:0.,sign};
    Errors height,advance;
    for(int i=0;i<count;++i) {
        double x=std::lerp(line.left,line.right,double(i)/(count-1));
        double z=crossing(key,line,plane,x),y=level(key,plane,x,z);
        down[i]={x,20,z};
        along[i]={x,level(key,plane,x,start),start};
        double ground=20-tile.first(down[i],{0,-1,0},28).value().metres;
        check(std::abs(tile.column(x,z).value().ground-ground)<1.e-9);
        height.add(ground-y);
        auto hit=tile.first(along[i],d,8).value();
        double contact=start+sign*hit.metres/length(d);
        double at=level(key,plane,x,contact);
        check(std::abs(tile.column(x,contact).value().ground-at)<1.e-9);
        if(plane.dip) {
            check(tile.sample({x,at-1.e-6,contact})==Rock::sandstone);
            check(tile.rockAt({x,at+1.e-6,contact},Rock::unknown)==Rock::limestone);
        }
        advance.add(contact-z);
    }
    std::cout<<mode<<','<<line.name<<','<<plane.name<<','<<count;
    height.write(count);advance.write(count);
    auto rate=[&](const auto &origins,Vec direction,double reach) {
        std::array<double,7> times;
        for(auto &elapsed:times) {
            double sum=0;
            elapsed=timeUs([&]{for(auto o:origins)sum+=tile.first(o,direction,reach).value().metres;});
            check(sum>0);
        }
        return median(times)/count;
    };
    std::cout<<','<<rate(down,{0,-1,0},28)<<','<<rate(along,d,8)<<'\n';
}

// Independent integration on the emitted surface. Project each triangle
// onto XZ after clipping to positive thickness above a tilted bed plane.
// Subtract the same integral on the flat bottom. Taking differences of
// consecutive cumulative volumes separates beds with the same material.
double clip(Triangle t,Vec dip,double level) {
    std::array<Vec,4> polygon;
    unsigned count=0;
    auto height=[&](Vec p){p.y-=dot(p,dip)+level;return p;};
    Vec a=height(t.c);
    for(auto b:{height(t.a),height(t.b),height(t.c)}) {
        if((a.y>0)!=(b.y>0))polygon[count++]=a+(b-a)*(a.y/(a.y-b.y));
        if(b.y>0)polygon[count++]=b;
        a=b;
    }
    double result=0;
    for(unsigned i=2;i<count;++i) {
        auto p=polygon[0],q=polygon[i-1],r=polygon[i];
        result+=cross(q-p,r-p).y*(p.y+q.y+r.y)/6;
    }
    return result;
}
struct Audit {
    std::vector<double> layers;
    Strata::Ledger ledger{};
    double worst=0;
    size_t triangles=0;
};
Audit inspect(const Geography &lab) {
    Audit result;
    for(auto &tile:lab.tiles()) {
        auto &l=tile->layout();
        Vec dip{l.dipX,0,l.dipZ};
        std::vector<long double> cumulative(l.beds.size()+1);
        double area=0;
        for(auto &face:tile->surface()) {
            check(face.part==Strata::floor);
            auto t=face.triangle;
            double weight=cross(t.b-t.a,t.c-t.a).y*.5;
            check(weight>0);
            area+=weight;
            ++result.triangles;
            cumulative[0]+=weight*((t.a.y+t.b.y+t.c.y)/3-l.bottom);
            Triangle base=t;
            base.a.y=base.b.y=base.c.y=l.bottom;
            for(size_t i=1;i<l.beds.size();++i)
                cumulative[i]+=clip(t,dip,l.beds[i].base)-clip(base,dip,l.beds[i].base);
        }
        check(std::abs(area-48*24)<1.e-7);
        Strata::Ledger group{};
        result.layers.resize(l.beds.size());
        for(unsigned i=0;i<l.beds.size();++i) {
            double volume=double(cumulative[i]-cumulative[i+1]);
            check(volume>=-1.e-9);
            result.layers[i]+=volume;
            group[unsigned(l.beds[i].rock)].volume+=volume;
        }
        auto measured=tile->retained();
        for(unsigned i=1;i<group.size();++i) {
            result.worst=std::max(result.worst,std::abs(measured[i].volume-group[i].volume));
            result.ledger[i].volume+=group[i].volume;
        }
    }
    check(result.worst<1.e-7);
    return result;
}

void costs(Recipe key,const char *mode,const char *where,double x,double z,unsigned mask,bool reverse) {
    std::array<double,7> build,full,reload;
    std::optional<Geography> trial;
    for(unsigned i=0;i<build.size();++i) {
        trial.reset();
        build[i]=timeUs([&]{trial.emplace(key);});
        full[i]=timeUs([&]{trial->publish();});
    }
    auto &lab=*trial;
    auto provider=[&]{return lab.tiles()[0]->storageBytes()+lab.tiles()[1]->storageBytes();};
    auto size=provider(),tracked=lab.bytes();
    auto before=inspect(lab);
    auto original=lab.frame.words;
    Walker eye{{x,20,z},0,-std::numbers::pi/2};
    std::array<double,31> pick,cut,pack,undo;
    size_t patch=0;
    for(unsigned i=0;i<pick.size();++i) {
        pick[i]=timeUs([&]{check(lab.pick(eye).has_value());});
        cut[i]=timeUs([&]{check(lab.cut(eye));});
        check(lab.lastMask()==mask);
        pack[i]=timeUs([&]{lab.publish();});
        check(!lab.frame.rebuild && lab.frame.words!=original);
        patch=0;
        for(auto w:lab.frame.writes)patch+=4*w.count;
        check(patch==324);
        undo[i]=timeUs([&]{check(lab.undo(eye));});
        lab.publish();
        check(lab.frame.words==original);
    }
    // Measure a fresh single-edit checkpoint, independent of timed
    // cycle history. Validate the packed patch against a full rebuild.
    Geography edited(key);
    edited.publish();
    size_t held=0;
    auto old=edited.tiles();
    for(unsigned i:{0,1})if(mask&(1u<<i))held+=old[i]->storageBytes();
    auto aim=edited.pick(eye).value();
    check(edited.cut(eye) && edited.lastMask()==mask);
    edited.publish();
    auto after=inspect(edited);
    auto stock=edited.ledger(true);
    double worst=0;
    for(unsigned i=1;i<stock.size();++i)
        worst=std::max(worst,std::abs(before.ledger[i].volume-after.ledger[i].volume-stock[i].volume));
    auto removed=Strata::total(stock);
    check(worst<1.e-7 && removed.volume>0.);
    auto bytes=edited.checkpoint();
    for(auto &duration:reload) {
        Geography replay;
        duration=timeUs([&]{replay.load(bytes);});
        replay.publish();
        check(replay.frame.words==edited.frame.words && replay.checkpoint()==bytes);
        check(std::abs(Strata::total(replay.ledger(true)).volume-removed.volume)<1.e-10);
    }
    std::cout<<(reverse?"reverse":"forward")<<','<<mode<<','<<where<<','<<mask<<','<<x<<','<<z<<','<<aim.knot
             <<','<<before.triangles<<','<<size<<','<<original.size()*4<<','<<tracked
             <<','<<edited.bytes()<<','<<edited.bytes()+held<<','<<patch<<','<<bytes.size()
             <<','<<median(build)<<','<<median(full)<<','<<median(pick)<<','<<median(cut)
             <<','<<median(pack)<<','<<median(undo)<<','<<median(reload)
             <<','<<Strata::total(before.ledger).volume<<','<<Strata::total(after.ledger).volume
             <<','<<removed.volume<<','<<removed.mass<<','<<std::max(before.worst,after.worst)<<','<<worst;
    for(size_t j=0;j<before.layers.size();++j) {
        double out=before.layers[j]-after.layers[j];
        check(out>=-1.e-8);
        std::cout<<','<<before.layers[j]<<','<<(std::abs(out)<1.e-10?0.:out);
    }
    std::cout<<'\n';
}
}

int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--crest") {
        std::cout<<"mode,seed,probes,rms_m,max_m,range_m,variation_m\n"<<std::setprecision(12);
        for(auto mode:{Mode::coarse,Mode::refined,Mode::compound})for(unsigned seed:{0,1,2}) {
            Recipe key{Recipe::arete,mode,seed,0,0,1};
            Geography lab(key);
            Errors errors;
            for(int i=-384;i<=384;++i) {
                double z=i/32.;
                double x=.12+.25*z+2.15*std::sin(.25*z+seed);
                auto &s=*lab.tiles()[i>=0];
                double y=s.column(x,z).value().ground;
                auto hit=s.first({x,20,z},{0,-1,0},30.);
                check(hit && std::abs(20.-hit->metres-y)<1.e-9);
                errors.add(y-formations::rollingLand(key,x,z));
            }
            std::cout<<unsigned(mode)<<','<<seed<<",769";
            errors.write(769);
            std::cout<<'\n';
        }
        return 0;
    }
    bool tracks=argc==2 && std::string_view(argv[1])=="--tracks";
    bool reverse=argc==2 && std::string_view(argv[1])=="--reverse";
    check(argc==1 || tracks || reverse);
    std::cout<<std::setprecision(13);
    if(tracks)
        std::cout<<"mode,site,plane,pairs,rms_y_m,max_y_m,range_y_m,variation_y_m,rms_z_m,max_z_m,range_z_m,variation_z_m,down_us,along_us\n";
    else {
        std::cout<<"order,mode,cut,owner_mask,x_m,z_m,knot,triangles,providers_B,projection_B,tracked_B,edited_B,with_old_reader_B,patch_B,save_B,"
                   "build_us,pack_us,pick_us,cut_us,repack_us,undo_us,load_us,initial_m3,retained_m3,stock_m3,"
                   "stock_kg,worst_ledger_m3,worst_stock_m3";
        auto layouts=formations::tiles({Recipe::mesa,Mode::coarse,0,0,0,1});
        for(auto b:layouts[0].beds)
            std::cout<<','<<Geology::name(b.rock)<<'_'<<b.base<<"_m3,cut_"<<b.base<<"_m3";
        std::cout<<'\n';
    }
    // Reverse the two equal-pitch candidates to test order sensitivity.
    std::array modes{Mode::coarse,Mode::refined,Mode::compound};
    if(reverse)std::swap(modes[1],modes[2]);
    for(auto mode:modes) {
        Recipe key{Recipe::mesa,mode,0,0,0,1};
        const char *name=mode==Mode::coarse?"coarse":mode==Mode::refined?"refined":"compound";
        if(tracks) {
            Geography lab(key);
            for(Site site:{west,Site{"east",6.75,8.5},Site{"mesa",-5.,-2.}})
                for(Plane plane:{foot,Plane{"wall",4.},Plane{"limestone",2.45,true}})
                    profile(lab,name,site,plane);
            profile(lab,name,north,lowerFoot);
        } else {
            costs(key,name,"west",5.,crossing(key,west,foot,5.),1,reverse);
            costs(key,name,"second",-13.5,crossing(key,north,lowerFoot,-13.5),2,reverse);
            costs(key,name,"seam",0,0,3,reverse);
        }
    }
}
