#include "draft_site.hpp"
namespace clearing {
DraftSite::DraftSite() {
    air.fires.push_back({{3.25,.25,3.25},World::hearthModel,18e6,true});
    arrange(0);
}
void DraftSite::step() {
    BoundaryHeat q;
    air.step(false,nullptr,&q);
    lastHeat=q;
}
Box DraftSite::plane(int x,int y,int z,int d) {
    Vec p{double(x),double(y),double(z)},n{double(d==0),double(d==1),double(d==2)};
    return {p-n*(1./32),p+Vec{1,1,1}-n*(31./32)};
}
int DraftSite::occupant(Box b) const {
    for(int i=0;i<stock;++i) if(air.sheets[i].shape==b) return i;
    return -1;
}
// Construction shortcuts only. Match in-place owners before reusing stock.
void DraftSite::arrange(int stage) {
    std::vector<Box> plan;
    for(int i=2;i<4;++i) for(int j=0;j<2;++j) {
        bool gap=i==3 && j==0;
        if(stage && !(gap && stage>=4)) plan.push_back(plane(2,j,i,0));
        if(stage>=2) {
            if(!(gap && stage==5)) plan.push_back(plane(4,j,i,0));
            plan.push_back(plane(i,j,2,2));
            plan.push_back(plane(i,j,4,2));
        }
        if(stage>=3 && !(stage>=6 && i==3 && j==1)) plan.push_back(plane(i,2,j+2,1));
    }
    if(stage>=6) for(int y=2;y<4;++y) for(int p:{3,4}) {
        plan.push_back(plane(p,y,3,0));
        plan.push_back(plane(3,y,p,2));
    }
    if(stage==7) plan.push_back(plane(3,4,3,1));
    std::vector<std::optional<Box>> next(stock);
    std::vector<Box> add;
    for(auto b:plan) {
        int i=occupant(b);
        if(i>=0) next[i]=b;
        else add.push_back(b);
    }
    for(auto b:add) *std::find(next.begin(),next.end(),std::nullopt)=b;
    air.layout(next);
    held=-1;
    editing=false;
}
bool DraftSite::toggle() {
    std::vector<std::optional<Box>> next;
    for(auto &s:air.sheets) next.push_back(s.shape);
    int i=occupant(target());
    if(i!=-1) {
        next[i].reset();
        air.layout(next);
        held=i;
    } else {
        if(held==-1) {
            auto it=std::find(next.begin(),next.end(),std::nullopt);
            if(it==next.end()) return false;
            i=int(it-next.begin());
        } else i=held;
        next[i]=target();
        air.layout(next);
        held=-1;
    }
    editing=true;
    return true;
}
save::Bytes DraftSite::checkpoint() const {
    records::Writer payload;
    payload.put(held+1);
    payload.put(axis);
    for(int i:cursor) payload.put(i);
    auto state=air.save();
    payload.data.insert(payload.data.end(),state.begin(),state.end());
    records::Writer file;
    file.put(0x01544644);
    file.put(records::checksum(payload.data));
    file.data.insert(file.data.end(),payload.data.begin(),payload.data.end());
    return file.data;
}
void DraftSite::restore(records::View data) {
    records::Reader r{data};
    records::valid(r.get()==0x01544644);
    auto hash=r.get();
    records::valid(records::checksum(r.rest)==hash);
    auto piece=r.get(),normal=r.get();
    records::valid(piece<=stock && normal<3);
    int pos[3];
    for(unsigned d=0;d<3;++d) {
        pos[d]=int(r.get());
        records::valid(pos[d]>=int(normal==d) && pos[d]<6);
    }
    auto next=AirField::load(r.rest);
    records::valid(next.width==6 && next.height==6 && next.sheets.size()==stock && next.fires.size()==1);
    auto m=next.fires[0].model;
    auto h=World::hearthModel;
    records::valid(m.cutoff==h.cutoff && m.full==h.full && m.watts==h.watts && m.smokeRate==h.smokeRate &&
                   m.oxygenRate==h.oxygenRate);
    auto p=next.fires[0].position;
    records::valid((!piece || !next.sheets[piece-1].shape) && p.y==.25 &&
                   p.x==int(p.x)+.25 && p.z==int(p.z)+.25);
    air=std::move(next);
    lastHeat.reset();
    held=int(piece)-1;
    axis=int(normal);
    std::copy_n(pos,3,cursor);
}
double DraftSite::lift() const {
    return air.flow(1,{{3,3,3},{4,3.01,4}});
}
Scene DraftSite::scene(Style style) const {
    Scene s;
    unsigned id=1;
    auto add=[&](Box b,unsigned colour) {
        if(style==Style::grid) {
            auto snap=[](Vec v) {return Vec{std::round(v.x*128),std::round(v.y*128),std::round(v.z*128)}*(1./128);};
            gridBox(s,{snap(b.lo),snap(b.hi)},id++,colour);
        }
        else meshBox(s,b,id++,colour);
    };
    auto box=[&](Vec p,Vec half,unsigned colour){add({p-half,p+half},colour);};
    box({3,-.5,3},{40,.375,40},0x01415c41);
    // Slate foundation, inset survey lines and brass corner marks.
    for(int x=0;x<6;++x) for(int z=0;z<6;++z)
        box({x+.5,-.075,z+.5},{.495,.075,.495},(x+z)%2?0x08636d74:0x08546169);
    for(int x:{1,5}) for(int z:{1,5})
        box({double(x),.01,double(z)},{.075,.01,.075},0x13dc9c3e);
    for(int i=0;i<52;++i) {
        double r=10.+(i*31%9),angle=i*2.399;
        double x=3+r*std::sin(angle),z=3+r*std::cos(angle),h=3+(i*7%9)*.45;
        box({x,h*.34-.12,z},{.16,h*.34,.16},0x03492e20);
        for(int j=0;j<6;++j) {
            double l=(6-j)*.16*h/5;
            box({x,h*(.34+.12*j),z},{l,h*.095,l},j%2?0x02214e46:0x02275b48);
        }
    }
    for(auto &sheet:air.sheets) if(sheet.shape) {
        auto &p=sheet.owner.solid().body.pose();
        auto local=[&](double u,double v,double w,double h,double thick,unsigned col) {
            add({p.point({u,v,-thick}),p.point({u+w,v+h,thick})},col);
        };
        add(*sheet.shape,0x044a291b);
        for(int j=0;j<6;++j) local(.01,j/6.+.006,.98,.154,.038,j%2?0x04ad653b:0x04bf7848);
        for(double v:{.05,.89}) {
            local(.01,v,.98,.06,.054,0x0839464c);
            for(double u:{.055,.91}) local(u,v+.013,.033,.033,.062,0x13eeaa48);
        }
    }
    if(editing) {
        auto b=target();
        Vec centre=(b.lo+b.hi)*.5;
        Vec a{double(axis==2),double(axis==0),double(axis==1)};
        Vec c{double(axis==1),double(axis==2),double(axis==0)};
        Vec d{double(axis==0),double(axis==1),double(axis==2)};
        for(double sign:{-.5,.5}) {
            box(centre+a*sign,c*.51+d*.064+a*.011,0x07ffbb36);
            box(centre+c*sign,a*.51+d*.064+c*.011,0x07ffbb36);
        }
    }
    auto f=air.fires.front().position;
    box({f.x,.065,f.z},{.235,.065,.235},0x08292d31);
    for(double k:{-.12,.12}) {
        box({f.x+k,.16,f.z},{.058,.048,.19},0x03553521);
        box({f.x,.245,f.z+k},{.18,.045,.046},0x04321c16);
    }
    return s;
}
} // namespace clearing
