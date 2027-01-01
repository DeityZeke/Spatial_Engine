#include "geography.hpp"
#include "strata_view.hpp"
#include <chrono>

namespace clearing {
namespace {
using Clock=std::chrono::steady_clock;
double ms(Clock::time_point t) {return std::chrono::duration<double,std::milli>(Clock::now()-t).count();}
using records::valid;
using Recipe=Geography::Recipe;
constexpr uint32_t magic=0x3142414c;
constexpr uint32_t shapeMagic=0x3242414c;
Recipe readKey(records::Reader &r) {
    auto tag=r.get();
    valid(tag==magic || tag==shapeMagic);
    Recipe key{Recipe::Family(r.get()),Geography::Mode(r.get()),r.get(),r.get(),r.get(),r.get()};
    valid(key.inspector()==(tag==shapeMagic));
    if(key.inspector())key.shape={r.get(),r.get(),r.get(),r.get(),r.get()};
    valid(key.valid());
    return key;
}
double specimenVolume(const Strata::Layout &l) {
    // Integrate the two accepted triangles in each cell up to the
    // central join. Both triangles touch the low and high diagonal.
    double sum=0.;
    size_t nx=l.x.size();
    size_t first=l.z.front()==0.?0:2,last=l.z.size()-(l.z.back()==0.?1:3);
    for(size_t z=first;z<last;++z)
    for(size_t x=2;x+3<nx;++x) {
        size_t i=z*nx+x;
        double y=2*(l.nodes[i].ground+l.nodes[i+nx+1].ground)+
                 l.nodes[i+1].ground+l.nodes[i+nx].ground;
        sum+=(l.x[x+1]-l.x[x])*(l.z[z+1]-l.z[z])*y/6.;
    }
    return sum;
}
// A cut on the shared row is one history entry and two physical debits.
// Check every paired operation before allowing undo on a restored pair.
void verify(const Geography::Pair &pair,std::span<const uint8_t> order) {
    size_t index[2]{};
    for(auto mask:order) {
        valid(mask && mask<=3);
        std::optional<Strata::Cut> mate;
        for(unsigned s:{0,1})if(mask&(1u<<s)) {
            auto &tile=*pair[s];
            auto &l=tile.layout();
            valid(index[s]<tile.cuts().size());
            auto cut=tile.cuts()[index[s]++];
            auto row=cut.knot/l.x.size();
            valid((mask==3)==(s?row==0:row+1==l.z.size()));
            if(mate)valid(mate->knot%l.x.size()==cut.knot%l.x.size() &&
                          mate->previous==cut.previous && mate->value==cut.value);
            mate=cut;
        }
    }
    for(unsigned s:{0,1})valid(index[s]==pair[s]->cuts().size());
}
}
Geography::Geography(Recipe key) {install(key,{});}
void Geography::install(Recipe key,records::View data) {
    auto start=Clock::now();
    auto layouts=formations::tiles(key);
    double volume=key.inspector()?specimenVolume(layouts[0])+specimenVolume(layouts[1]):0.;
    Pair next;
    std::vector<uint8_t> log;
    std::array<Strata::Ledger,2> baseline;
    records::Reader r{};
    if(!data.empty()) {
        r=records::openChecked(data);
        valid(readKey(r)==key);
        auto bytes=r.take(r.get());
        valid(bytes.size()<=2*Strata::maxEdits);
        log.assign(bytes.begin(),bytes.end());
    }
    for(unsigned s:{0,1}) {
        auto &l=layouts[s];
        auto tile=data.empty()?Strata(std::move(l)):Strata::restore(std::move(l),r.take(r.get()));
        baseline[s]=tile.retained();
        for(unsigned i=1;i<baseline[s].size();++i)baseline[s][i].volume+=tile.stock()[i].volume;
        next[s]=std::make_shared<const Strata>(std::move(tile));
    }
    valid(r.rest.empty());
    verify(next,log);
    regions=std::move(next);
    initial=baseline;
    profileVolume=volume;
    order=std::move(log);
    setting=key;
    full=true;dirty={};
    lastEye.reset();
    generationMs=ms(start);
    editMs=0;
}
void Geography::select(Recipe key) {
    if(key==setting)return;
    valid(key.valid());
    if(!order.empty())stored[setting]=checkpoint();
    else stored.erase(setting);
    auto old=stored.find(key);
    install(key,old==stored.end()?records::View{}:records::View(old->second));
    stored.erase(key);
}
save::Bytes Geography::checkpoint() const {
    records::Writer w;
    w.put(setting.inspector()?shapeMagic:magic);
    w.put(setting.family);w.put(unsigned(setting.mode));w.put(setting.seed);
    w.put(setting.angle);w.put(setting.shift);w.put(setting.tilt);
    if(setting.inspector()) {
        auto s=setting.shape;
        w.put(s.mask);w.put(s.diagonal);w.put(s.curve);w.put(s.scale);w.put(s.bands);
    }
    w.put(unsigned(order.size()));
    w.data.insert(w.data.end(),order.begin(),order.end());
    for(auto &tile:regions) {
        auto bytes=tile->checkpoint();
        w.put(unsigned(bytes.size()));
        w.data.insert(w.data.end(),bytes.begin(),bytes.end());
    }
    records::seal(w);
    return std::move(w.data);
}
void Geography::load(records::View bytes) {
    auto r=records::openChecked(bytes);
    auto key=readKey(r);
    if(key!=setting && !order.empty())stored[setting]=checkpoint();
    install(key,bytes);
    stored.erase(key);
}
std::optional<Geography::Aim> Geography::pick(const Walker &w) const {
    if(section)return {};
    if(lastEye && w.eye==lastEye->eye && w.pitch==lastEye->pitch && w.yaw==lastEye->yaw)
        return lastHit;
    auto eye=setting.toChart(w.eye),d=setting.direction(w.forward());
    std::optional<Aim> best;
    for(unsigned i:{1,0}) {
        auto hit=regions[i]->first(eye,d,112.);
        if(hit && (!best || hit->metres<best->metres-1.e-8))
            best=Aim{i,hit->knot,hit->face.rock,hit->metres};
    }
    lastEye=w;lastHit=best;
    return best;
}
bool Geography::change(const Pair &expected,unsigned s,unsigned k,std::optional<Vec> returnAt) {
    auto start=Clock::now();
    bool returning=returnAt.has_value();
    if(s>1 || regions!=expected || (returning && order.empty()))return false;
    auto &l=regions[s]->layout();
    if(k>=l.nodes.size())return false;
    unsigned nx=unsigned(l.x.size()),x=k%nx;
    bool seam=s?k<nx:k>=l.nodes.size()-nx;
    unsigned mask=seam?3:1u<<s;
    if(returning && mask!=order.back())return false;
    auto next=regions;
    auto changed=dirty;
    for(unsigned i:{0,1})if(mask&(1u<<i)) {
        auto tile=std::make_shared<Strata>(*regions[i]);
        unsigned knot=i==s?k:i?x:unsigned(tile->layout().nodes.size())-nx+x;
        if(returning) {
            if(tile->cuts().empty() || tile->cuts().back().knot!=knot ||
               !tile->replace(tile->revision()))return false;
        } else if(!tile->dig(tile->revision(),knot,Strata::floor,
                              setting.inspector()?setting.shape.side()/8:.625))return false;
        next[i]=std::move(tile);
        changed[i]=knot;
    }
    if(returning) {
        auto p=setting.toChart(*returnAt);
        auto floor=next[p.z>=0]->column(p.x,p.z);
        if(floor && p.y<=floor->height()+clearance())return false;
        order.pop_back();
    }
    else order.push_back(uint8_t(mask));
    if(dirty[0] || dirty[1])full=true;
    dirty=changed;
    regions=std::move(next);
    lastEye.reset();
    editMs=ms(start);
    return true;
}
bool Geography::cut(const Walker &w) {
    auto hit=pick(w);
    return hit && change(regions,hit->side,hit->knot);
}
bool Geography::undo(const Walker &w) {
    if(order.empty())return false;
    unsigned side=order.back()&1?0:1;
    return change(regions,side,regions[side]->cuts().back().knot,w.eye);
}
bool Geography::clear(Vec world) const {
    auto p=setting.toChart(world);
    auto column=regions[p.z>=0]->column(p.x,p.z);
    return !column || p.y>column->height()+clearance();
}
void Geography::move(Walker &w,Vec d) {
    if(setting.inspector())d=d*(setting.shape.side()*.25);
    if(section) {
        slice=std::clamp(slice+d.y,-16.,16.);
        return;
    }
    auto pos=w.eye+d;
    pos.x=std::clamp(pos.x,-65.,65.);
    pos.z=std::clamp(pos.z,-65.,65.);
    pos.y=std::clamp(pos.y,-6.,60.);
    if(clear(pos))w.eye=pos;
}
void Geography::visit(Walker &w,unsigned index) {
    bool close=index==detail && setting.family>=Recipe::mesa;
    view=close?detail:index%views;
    section=false;
    auto &a=regions[0]->layout();
    auto x=*std::lower_bound(a.x.begin(),a.x.end(),0.);
    auto local=Vec{x,regions[1]->column(x,0)->height(),0};
    auto mid=setting.mode==Mode::aligned?setting.fromFeature(local):local;
    Vec from,to=mid;
    bool fin=setting.family==Recipe::fin;
    if(setting.inspector()) {
        double side=setting.shape.side(),span=side*setting.width();
        bool outcrop=setting.family==Recipe::terraces;
        to={0,(outcrop?1.:.30)*side,0};
        switch(view) {
        case 0: from=outcrop?Vec{.78*span,side+.74*span,-1.34*span}:
                             Vec{.91*span,side+1.28*span,-1.57*span};break;
        case 1: from={-.95*span,side+.36*span,-1.30*span};break;
        case 2: from={1.24*span,side+.32*span,.86*span};break;
        // Stay within the desktop look limit (1.48 radians). The
        // first input tick must leave the reticle on the shared node.
        case 3: from=mid+Vec{0,2.*side,-.20*side};to=mid;break;
        case detail:
            from=outcrop?Vec{0,2.45*side,-2.7*side}:Vec{.42*side,1.1*side,-1.05*side};
            if(outcrop)to={-2.2*side,1.7*side,.35*side};
            break;
        default: from={0,side+1.22*span,-.24*span};
        }
    } else switch(view) {
    case 0: from={10,13,-26}; to={0,fin?2.:1.,0};break;
    case 1:
        from=setting.fromFeature(fin?Vec{5,7.6,-10}:Vec{6,11,-13});
        to=setting.fromFeature(fin?Vec{0,5.,2}:Vec{0,2,3});break;
    case 2: from=setting.fromFeature({16,5,-2});to=setting.fromFeature({0,3,0});break;
    case 3: from=mid+Vec{0,10,-1};break;
    case detail:
        if(setting.family==Recipe::mesa) {
            from={3.7,4.05,-12.3};to={5.,2.25,-9.340059};
            for(auto p:{&from,&to}) {
                p->z+=setting.seed;
                p->x-=.13*setting.seed*p->z;
            }
            slice=to.z;
        } else {
            from={-2.4,13.4,-7.6};
            to={.12+2.15*std::sin(double(setting.seed)),10.7,0};
            slice=0.;
        }
        break;
    default: from={8,42,-43};to={0,0,0};
    }
    if(!clear(from))from.y=17;
    auto d=to-from;
    w={from,std::atan2(d.x,d.z),std::atan2(d.y,std::hypot(d.x,d.z))};
}
size_t Geography::bytes() const {
    size_t sum=regions[0]->storageBytes()+regions[1]->storageBytes()+order.capacity()+frame.words.capacity()*4;
    for(auto &[key,value]:stored)sum+=value.capacity();
    return sum;
}
Strata::Ledger Geography::ledger(bool stock) const {
    Strata::Ledger result{};
    for(unsigned i=1;i<result.size();++i) {
        double volume=0;
        for(unsigned j:{0,1}) {
            double cut=regions[j]->stock()[i].volume;
            volume+=stock?cut:std::max(0.,initial[j][i].volume-cut);
        }
        result[i]=Geology::inventory(Rock(i),volume);
    }
    return result;
}

void Geography::publish() {
    frame.rebuild=full;
    frame.writes.clear();
    if(!full && !dirty[0] && !dirty[1])return;
    auto start=Clock::now();
    auto &a=regions[0]->layout(),&b=regions[1]->layout();
    unsigned nx=unsigned(a.x.size()),nz=unsigned(a.z.size()+b.z.size()-1);
    unsigned split=Frame::header+9*unsigned(a.nodes.size()-nx);
    if(full) {
        frame.words.assign(Frame::header+nx*nz*9,0);
        auto &v=frame.words;
        auto bits=[](double x){return std::bit_cast<uint32_t>(float(x));};
        v[0]=nx;v[1]=nz;
        v[2]=bits(a.dipX);v[3]=bits(a.dipZ);
        v[4]=unsigned(a.beds.size());
        valid(5+2*a.beds.size()<=Frame::header-3);
        for(unsigned i=0;i<a.beds.size();++i) {
            v[5+2*i]=bits(a.beds[i].base);
            v[6+2*i]=unsigned(a.beds[i].rock);
        }
        if(setting.inspector()) {
            v[45]=bits(setting.shape.side());
            v[46]=bits(setting.shape.side()*setting.width());
            v[47]=setting.width();
        }
    }
    for(unsigned j:{0,1})if(full || dirty[j]) {
        unsigned base=j?split:Frame::header;
        auto part=std::span(frame.words).subspan(base,9*regions[j]->layout().nodes.size());
        packChartRegion(*regions[j],full?std::nullopt:dirty[j],part,
            [&](unsigned at,auto data) {
                // B writes the shared row when both ends changed.
                if(!full && (j || !dirty[1] || base+at<split))
                    frame.writes.push_back({base+at,unsigned(data.size())});
            },regions[1-j].get());
    }
    if(full)frame.writes.push_back({0,unsigned(frame.words.size())});
    full=false;dirty={};
    packMs=ms(start);
    if(setting.family==Recipe::fin && setting.seed==0) {
        minCrest=1.e6;maxCrest=-1.e6;
        for(int j=-256;j<=256;++j) {
            auto p=setting.toChart(setting.fromFeature({0,0,j/32.}));
            double h=regions[p.z>=0]->column(p.x,p.z)->ground;
            minCrest=std::min(minCrest,h);
            maxCrest=std::max(maxCrest,h);
        }
    }
}
} // namespace clearing
