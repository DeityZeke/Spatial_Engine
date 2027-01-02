#pragma once
#include "material_scene.hpp"
#include "records.hpp"
#include <sstream>

namespace clearing::shared {
// Creative placement only. Positions are centimetres relative to the
// pad centre. A reference to an earlier row names the supporting table.
struct RoomLayout {
    using M=MaterialScene;
    using A=AuthoredScene;
    struct Prop {
        unsigned id,def;
        int x,z;
        unsigned turn,support;
        bool operator==(const Prop &)const=default;
    };
    static constexpr unsigned limit=16;
    std::vector<Prop> props;
    static const auto &defs(){return M::library().definitions;}
    static void require(bool ok,const char *why){if(!ok)throw std::invalid_argument(why);}
    static unsigned find(const std::string &name) {
        auto &index=M::library().byFile;
        auto it=index.find(name);
        require(it!=index.end(),"Unknown object");
        return it->second;
    }
    M::View project() const {
        M::View view;
        require(props.size()<=limit,"Room is full");
        for(auto p:props) {
            require(p.id && p.id<=999999 && p.def<defs().size() && p.turn<4 &&
                std::ranges::none_of(view.items,[&](auto &v){return v.pose.id==p.id;}),"Invalid or repeated placement");
            M::Item item;
            item.supported=false; // no workshop plinth in a room draft
            auto &d=defs()[p.def];
            auto &pose=item.pose;
            pose.id=p.id;pose.definition=p.def;pose.yaw=p.turn;
            auto basis=pose.frame();
            auto a=basis.point(d.local.lo),b=basis.point(d.local.hi);
            Vec lo{std::min(a.x,b.x),a.y,std::min(a.z,b.z)};
            auto size=a+b-lo*2.;
            double x=3.65+.01*p.x,z=-2.70+.01*p.z;
            Vec foot{x-size.x*.5,0,z-size.z*.5};
            require(foot.x>=2.90 && foot.x+size.x<=4.45 && foot.z>=-4.70 && foot.z+size.z<=-.85,
                    "Outside the protected floor");
            if(p.support) {
                auto it=std::ranges::find_if(view.items,[&](auto &v){return v.pose.id==p.support;});
                require(it!=view.items.end() && defs()[it->pose.definition].file=="parts/trestle.mvx" &&
                        !props[size_t(it-view.items.begin())].support,"Choose an earlier floor table");
                auto &top=it->pose;
                // Stay inside the clear top, away from chamfers and pins.
                require(foot.x>=top.bounds.lo.x+.105 && foot.x+size.x<=top.bounds.hi.x-.105 &&
                        foot.z>=top.bounds.lo.z+.105 && foot.z+size.z<=top.bounds.hi.z-.105,"Outside clear tabletop");
                auto surface=M::acquire(top.definition);
                for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j) {
                    Vec eye{x+size.x*i*.49+.00001,2.,z+size.z*j*.49+.00001};
                    auto h=A::probe(top,*surface,{},eye,{0,-1,0},2.);
                    require(bool(h),"No support below object");
                    double y=2.-h->distance;
                    if(i==-1 && j==-1)foot.y=y;
                    require(std::abs(y-foot.y)<1.e-6,"Uneven support");
                }
            }
            pose.bounds={foot,foot+size};pose.origin=foot-lo;
            require(pose.bounds.hi.y<=2.75,"Above ceiling");
            for(auto &other:view.items)if(other.pose.id!=p.support) {
                auto box=other.pose.bounds;
                bool gap=false;
                for(int i=0;i<3;++i)gap|=box.lo[i]>=pose.bounds.hi[i]+.002 || foot[i]>=box.hi[i]+.002;
                require(gap,"Objects overlap or touch");
            }
            view.items.push_back(item);
        }
        M::checkWorkingSet(view);
        return view;
    }
    void write(const A::Path &path)const {
        project();
        std::ostringstream s;s.imbue(std::locale::classic());
        s<<"ROOM1 "<<props.size()<<'\n';
        for(auto p:props)s<<p.id<<' '<<defs()[p.def].file<<' '<<p.x<<' '<<p.z<<' '<<p.turn<<' '<<p.support<<'\n';
        auto text=s.str();
        save::publish(path,{reinterpret_cast<const uint8_t *>(text.data()),text.size()});
    }
    static RoomLayout read(const A::Path &path){
        auto bytes=save::read(path);
        require(bytes.size()<=4096,"Room too large");
        std::istringstream s(std::string(bytes.begin(),bytes.end()));s.imbue(std::locale::classic());
        std::string name;
        unsigned n;
        require(s>>name>>n && name=="ROOM1" && n<=limit,"Invalid room");
        RoomLayout result;
        for(unsigned i=0;i<n;++i) {
            Prop p{};
            require(bool(s>>p.id>>name>>p.x>>p.z>>p.turn>>p.support),"Missing prop");
            p.def=find(name);result.props.push_back(p);
        }
        s>>std::ws;
        require(s.eof(),"Trailing room data");
        result.project();
        return result;
    }
};
}
