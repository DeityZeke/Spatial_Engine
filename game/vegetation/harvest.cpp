#include "terrain.hpp"
#include "timber_contact.hpp"
#include <numbers>

namespace clearing {
using records::valid;
namespace {
constexpr Vec foot{80,12,80};
constexpr Vec up{0,1,0};
constexpr Vec fall[]={{-1,0,0},{1,0,0},{0,0,-1},{0,0,1}};
constexpr double gravity=9.81;
constexpr double initialRate=.28; // angular impulse from severing the last fibres
constexpr double minRock=.1;
constexpr double limitAngle=.82*std::numbers::pi;

struct Slice {
    unsigned edge{},removed{};
    Box bounds{};
};
// Backed by the same upper wood and foliage as the rendered model. A
// section owns all branches in its axial interval. Grip is the narrower
// central region where the tool can be applied.
struct Section {
    unsigned low{},high{},wood{},leaves{};
    Box grip{{160,224,160},{0,0,0}};
    // Four forward woody witnesses plus a point on each newly sawn end.
    std::array<std::array<Vec,5>,4> contacts{};
    Vec sum{};
    double second[2]{};
};
struct Profile {
    LeafFall::Layout sprays{};
    std::array<std::array<Slice,Harvest::stump+1>,4> notch{};
    std::array<Section,3> parts{};
    std::array<double,4> edge{};
    unsigned litter{};
    double first{},second[2]{};
};
bool leaf(forest::Word w) {return (w>>18)&255u;}
forest::Word parent(forest::Species kind,unsigned x,unsigned y,unsigned z) {
    auto &data=forest::library().words;
    unsigned ref=data[data[kind]+x/8+20*(z/8+20*(y/8))];
    return ref?forest::envelope(data,kind,data[ref+x%8+8*(z%8+8*(y%8))]):0;
}
Profile measure(forest::Species kind) {
    using namespace forest;
    auto &model=library();
    auto &report=model.report[kind];
    Profile table{};
    unsigned below=0;
    std::vector<std::array<unsigned,2>> section;
    auto bound=[&](unsigned i){return Harvest::high+i*(report.top-Harvest::high)/3;};
    for(unsigned i=0;i<3;++i) {
        table.parts[i].low=bound(i);
        table.parts[i].high=bound(i+1);
    }
    // Walk allocated bricks once. Neither a cut nor a moving log needs
    // to re-materialize any geometry.
    for(unsigned b=0;b<20*20*28;++b) {
        auto ref=model.words[model.words[kind]+b];
        if(!ref)continue;
        for(unsigned k=0;k<512;++k) {
            auto v=envelope(model.words,kind,model.words[ref+k]);
            if(!v)continue;
            unsigned x=b%20*8+k%8,y=b/400*8+k/64,z=b/20%20*8+k/8%8;
            if(leaf(v) && y>=Harvest::low) {
                unsigned part=y<Harvest::high?0:1+unsigned(y>=bound(1))+unsigned(y>=bound(2));
                unsigned mid=part?(bound(part-1)+bound(part))/2:24;
                unsigned sector=(x>=80)+2*(z>=80)+4*(y>=mid);
                auto &spray=table.sprays[32*part+8*LeafFall::wave(x,y,z)+sector];
                ++spray.count;
                spray.sum=spray.sum+Vec{x+.5,y+.5,z+.5}-foot;
            }
            if(y<Harvest::high) {
                if(leaf(v))table.litter+=y>=Harvest::low;
                else if(y<Harvest::low)++below;
                else section.push_back({x,z});
                continue;
            }
            auto &part=table.parts[unsigned(y>=bound(1))+unsigned(y>=bound(2))];
            if(leaf(v)){++part.leaves;continue;}
            ++part.wood;
            Vec p{x+.5,y+.5,z+.5};
            if(std::abs(p.x-80)<16 && std::abs(p.z-80)<16) {
                auto &box=part.grip;
                box.lo={std::min(box.lo.x,p.x-.5),std::min(box.lo.y,p.y-.5),std::min(box.lo.z,p.z-.5)};
                box.hi={std::max(box.hi.x,p.x+.5),std::max(box.hi.y,p.y+.5),std::max(box.hi.z,p.z+.5)};
            }
            double arm=p.y-Harvest::high;
            table.first+=arm;
            table.second[0]+=arm*arm+(p.x-80)*(p.x-80)+1./6;
            table.second[1]+=arm*arm+(p.z-80)*(p.z-80)+1./6;
            Vec r=p-foot;
            part.sum=part.sum+r;
            part.second[0]+=r.y*r.y+r.x*r.x+1./6;
            part.second[1]+=r.y*r.y+r.z*r.z+1./6;
            auto band=(y-part.low)*4/(part.high-part.low);
            for(unsigned side=0;side<4;++side) {
                auto d=fall[side];
                auto &point=part.contacts[side][band];
                if(point.y && dot(p-point,d)<=0)continue;
                // A twig can flex instead of holding a whole tree upright.
                // Require a woody core behind the outward face, with wood
                // either side, above and below. Retain the sawn chords too.
                auto occupied=[&](int along,int across,int rise=0) {
                    return Harvest::wood(kind,int(x)+int(d.x)*along+int(d.z)*across,
                                         int(y)+rise,int(z)+int(d.z)*along+int(d.x)*across);
                };
                if(!occupied(1,0) && occupied(-1,0) && occupied(-2,0) &&
                   occupied(-1,1) && occupied(-1,-1) && occupied(-1,0,1) && occupied(-1,0,-1))
                    point=p+d*.5-up*.5;
            }
        }
    }
    valid(below && !section.empty());
    for(auto &part:table.parts)valid(part.wood && part.grip.hi.y>part.grip.lo.y);
    // The old cut band can also intersect a root or hanging twig.
    // Roll about the trunk's widest continuous chord at the saw plane
    // instead of pivoting the whole log around a distant twig.
    for(auto &part:table.parts)for(int axis=0;axis<2;++axis) {
        int widest=0;
        for(int u=0;u<width;++u) {
            int run=0;
            for(int i=0;i<width;++i) {
                run=Harvest::wood(kind,axis?u:i,part.low,axis?i:u)?run+1:0;
                if(run<=widest)continue;
                widest=run;
                auto chord=[&](double k) {
                    return Vec{axis?u+.5:k,double(part.low),axis?k:u+.5};
                };
                part.contacts[2*axis][4]=chord(i+1-run);
                part.contacts[2*axis+1][4]=chord(i+1);
            }
        }
        if(part.low==Harvest::high) {
            valid(widest>0);
            for(int s=2*axis;s<2*axis+2;++s)table.edge[s]=dot(part.contacts[s][4]-foot,fall[s]);
        }
    }
    for(unsigned side=0;side<4;++side) {
        unsigned axis=side/2;
        auto [a,b]=std::minmax_element(section.begin(),section.end(),
            [axis](auto u,auto v){return u[axis]<v[axis];});
        unsigned lo=(*a)[axis],hi=(*b)[axis]+1;
        auto &path=table.notch[side];
        for(unsigned stage=0;stage<Harvest::stump;++stage) {
            unsigned depth=(hi-lo)*stage/Harvest::stump;
            auto &slice=path[stage];
            slice.edge=(side&1)?lo+depth:hi-depth;
            auto &box=slice.bounds;
            box={{width,Harvest::low,width},{0,Harvest::high,0}};
            for(auto cell:section) {
                if((side&1)?cell[axis]<slice.edge:cell[axis]>=slice.edge) {
                    ++slice.removed;
                    continue;
                }
                box.lo.x=std::min(box.lo.x,double(cell[0]));
                box.lo.z=std::min(box.lo.z,double(cell[1]));
                box.hi.x=std::max(box.hi.x,double(cell[0]+1));
                box.hi.z=std::max(box.hi.z,double(cell[1]+1));
            }
            valid(slice.removed<section.size() && (!stage || path[stage-1].removed<slice.removed));
        }
        path.back().removed=unsigned(report.wood)-below;
        valid(path.back().removed==section.size()+table.parts[0].wood+table.parts[1].wood+table.parts[2].wood);
    }
    return table;
}
const Profile &profile(forest::Species kind) {
    static const auto profiles=[] {
        std::array<Profile,forest::reed> all;
        for(unsigned i=0;i<all.size();++i)all[i]=measure(forest::Species(i));
        return all;
    }();
    return profiles.at(kind);
}
double volume(unsigned cells,double scale){return cells*scale*scale*scale;}
void assign(forest::Species kind,Harvest::Cut &c,Harvest::Log &log) {
    auto &p=profile(kind);
    auto &slot=p.notch[c.side][c.stage];
    c.edge=slot.edge;
    c.cells=slot.removed;
    log.cells=log.leaves=0;
    if(c.stage==Harvest::stump) {
        c.litter=p.litter;
        for(unsigned j=0;j<3;j++) {
            auto &part=p.parts[j];
            if(j<3-log.pieces){c.litter+=part.leaves;continue;}
            log.cells+=part.wood;
            log.leaves+=part.leaves;
        }
        c.cells-=log.cells;
    }
    c.volume=volume(c.cells,log.scale);
    if(log.pieces) {
        auto &part=p.parts[3-log.pieces];
        log.index=c.index;
        log.low=part.low;
        log.high=part.high;
        log.grip=Harvest::grip(kind,log.scale,log.pieces);
        log.volume=volume(log.cells,log.scale);
    }
}
// Rotate away from the first cut. A pivot at the far lip clears the
// stump. Motion is constrained to this plane. Axial gravity work uses
// the wood-weighted distance and second moment about the cut centre,
// ignoring lateral imbalance and any aerodynamic or foliage mass.
Rigid pose(const forest::Instance &tree,unsigned side,double angle,double pivotY,double run=0) {
    auto frame=Rigid::rotation(up,tree.angle,tree.p);
    auto d=fall[side];
    double edge=profile(tree.species).edge[side];
    Vec hinge=(d*edge+up*(Harvest::high-foot.y))*tree.scale;
    Vec pivot=frame.point(hinge+d*run);
    pivot.y=pivotY;
    auto result=frame.compose(Rigid::rotation(cross(up,d),angle));
    result.origin=pivot-result.direction(hinge);
    return result;
}
double acceleration(const forest::Instance &tree,unsigned side) {
    auto &p=profile(tree.species);
    return gravity*p.first/(p.second[side/2]*tree.scale);
}
double speed(const forest::Instance &tree,unsigned side,double angle) {
    return std::sqrt(initialRate*initialRate+2*acceleration(tree,side)*(1-std::cos(angle)));
}
struct Contact {
    Vec pivot{};
    double gap=1.e6,acceleration{};
};
// Support is sampled on the accepted terrain, independent of the camera.
// Roll on the nearest supporting point to the centre of mass until two
// points bracket it in the fall plane. Ignore the lateral degree of freedom.
Contact support(const Terrain &t,const forest::Instance &tree,unsigned side,const Harvest::Log &log) {
    auto &pieces=profile(tree.species).parts;
    Contact result;
    std::array<std::pair<Vec,double>,15> hits;
    unsigned count=0;
    Vec sum{};
    double moment=0.;
    for(unsigned j=3-log.pieces;j<3;j++) {
        sum=sum+pieces[j].sum;
        moment+=pieces[j].second[side/2];
        for(auto point:pieces[j].contacts[side]) {
            if(!point.y)continue;
            Vec local=(point-foot)*tree.scale;
            auto world=log.pose.point(local);
            auto gap=world.y-t.supportHeight(world.x,world.z);
            result.gap=std::min(result.gap,gap);
            hits[count++]={local,gap};
        }
    }
    valid(std::isfinite(result.gap) && result.gap<1.e6);
    Vec centre=sum*(tree.scale/log.cells);
    Vec along=Rigid::rotation(up,tree.angle).direction(fall[side]);
    double arm=1.e6;
    for(unsigned i=0;i<count;++i) {
        auto [local,gap]=hits[i];
        if(gap>result.gap+.0005)continue;
        double a=dot(log.pose.direction(centre-local),along);
        if(std::abs(a)<.001 || (arm!=1.e6 && arm*a<=0.))return result;
        if(std::abs(a)<std::abs(arm)){arm=a;result.pivot=local;}
    }
    // Parallel-axis theorem about the actual witness in the fall plane.
    Vec offset=result.pivot-centre*2;
    double inertia=moment*tree.scale*tree.scale/log.cells+offset.y*result.pivot.y+
                   dot(offset,fall[side])*dot(result.pivot,fall[side]);
    result.acceleration=gravity*arm/inertia;
    return result;
}
void move(const Terrain &t,const forest::Instance &tree,unsigned side,Harvest::Log &log) {
    auto set=[&](double a) {
        log.angle=a;
        log.pose=pose(tree,side,a,log.pivotY,log.run);
    };
    constexpr double dt=World::step;
    log.settled=false;
    if(!log.rocking && (log.omega>0 || log.released)) {
        // Midpoint advancement on the gravitational energy curve, limited
        // to short angular spans. Bracket a first strike before arresting it.
        double initial=log.angle,rate=log.omega,k=acceleration(tree,side);
        double mid=initial+rate*dt*.5;
        // A caught stem lost the impact energy. Resume from rest and
        // earn speed only over the newly travelled gravitational arc.
        double average=log.released?rate+.5*dt*k*std::sin(mid):speed(tree,side,mid);
        double target=std::min(limitAngle,log.angle+average*dt);
        while(log.angle<target) {
            double lo=log.angle,hi=std::min(target,lo+.025);
            set(hi);
            if(support(t,tree,side,log).gap<=0.) {
                for(int i=0;i<10;++i) {
                    set((lo+hi)*.5);
                    if(support(t,tree,side,log).gap>0)lo=log.angle;
                    else hi=log.angle;
                }
                set(hi);
                log.omega=0;
                break;
            }
            double omega=log.released?std::sqrt(rate*rate+2*k*(std::cos(initial)-std::cos(hi)))
                                     :speed(tree,side,hi);
            log.omega=target>=limitAngle && hi==target?0.:omega;
        }
        if(log.omega>0)return;
        log.released=false;
    }
    // On losing its support (recut or excavation), fall vertically first.
    auto contact=support(t,tree,side,log);
    log.dropSpeed+=gravity*dt;
    double descent=std::min(contact.gap,log.dropSpeed*dt);
    log.pivotY-=descent;
    set(log.angle);
    if(descent<contact.gap){log.rocking=false;log.omega=0;return;}
    log.dropSpeed=0;
    if(contact.acceleration) {
        // Inelastic strike. Release the stump and fix the witness in
        // world space while the unsupported end swings down under gravity.
        log.rocking=true;
        if(log.omega*contact.acceleration<0)log.omega=0.;
        log.omega=std::clamp(log.omega+contact.acceleration*dt,-1.5,1.5);
        double start=log.angle;
        double next=std::clamp(start+log.omega*dt,std::min(minRock,start),limitAngle);
        Vec fixed=log.pose.point(contact.pivot);
        Vec along=Rigid::rotation(up,tree.angle).direction(fall[side]);
        auto turn=[&](double a) {
            auto shift=fixed-pose(tree,side,a,0).point(contact.pivot);
            log.pivotY=shift.y;
            log.run=dot(shift,along);
            set(a);
            return support(t,tree,side,log);
        };
        auto strike=turn(next);
        if(strike.gap< -1.e-7) {
            double from=start,to=next;
            for(int i=0;i<12;++i) {
                if(turn((from+to)*.5).gap< -1.e-7)to=log.angle;
                else from=log.angle;
            }
            strike=turn(to);
            log.omega=0;
        }
        log.pivotY-=strike.gap;
        set(log.angle);
        if(strike.acceleration && std::abs(log.angle-start)>1.e-9)return;
    }
    log.omega=0;
    log.rocking=false;
    log.settled=true;
}
// Advance only through certified separation. A local point travels no
// farther than pivot translation plus its arc length in this plane.
void arrest(const Terrain &t,const forest::Stand &stand,const spatial::Domains *rest,
            unsigned side,const Harvest::Log &from,Harvest::Log &next) {
    timber::Neighbours peers(t,stand,rest,from,next);
    if(peers.entries.empty())return;
    auto &tree=stand.trees.at(from.index);
    double reach=std::abs(next.pivotY-from.pivotY)+std::abs(next.run-from.run)+
                 250*tree.scale*std::abs(next.angle-from.angle);
    if(!reach)return;
    auto trial=from;
    double f=0;
    for(unsigned i=0;i<64;++i) {
        timber::Bearing hit;
        double gap=peers.clearance(tree,trial,(1-f)*reach+.0001,hit);
        if(!hit.id)return;
        if(gap<=.0001 && trial.angle>0) {
            trial.held=trial.settled=true;
            trial.rocking=false;
            trial.released=false;
            trial.omega=trial.dropSpeed=0;
            trial.onLog=hit.onLog;
            trial.bearing=hit.id;
            next=trial;
            return;
        }
        if(f==1.)return;
        f=std::min(1.,f+std::max(1.e-7,gap/reach));
        trial.angle=std::lerp(from.angle,next.angle,f);
        trial.pivotY=std::lerp(from.pivotY,next.pivotY,f);
        trial.run=std::lerp(from.run,next.run,f);
        trial.pose=pose(tree,side,trial.angle,trial.pivotY,trial.run);
    }
    // A nearly tangent approach may consume the iteration budget. Retain
    // only the last certified fraction and continue on the next tick.
    if(!trial.rocking && (trial.omega>0 || trial.released)) {
        double work=2*acceleration(tree,side)*(std::cos(from.angle)-std::cos(trial.angle));
        trial.omega=trial.released?std::sqrt(std::max(0.,from.omega*from.omega+work)):
                                   speed(tree,side,trial.angle);
    }
    next=trial;
}
}

const LeafFall::Layout &LeafFall::layout(forest::Species kind) {return profile(kind).sprays;}

bool Harvest::wood(forest::Species kind,int x,int y,int z) {
    if(kind>=forest::reed || unsigned(x)>=forest::width || unsigned(z)>=forest::width ||
            unsigned(y)>=forest::height)return false;
    auto w=parent(kind,x,y,z);
    return w && !leaf(w);
}
bool Harvest::occupied(Id id,const Log &body,Vec point) const {
    Vec cell=body.pose.localPoint(point)*(1/body.scale)+foot;
    if(cell.y<body.low || cell.y>=forest::height || cell.x<0 || cell.z<0 ||
       cell.x>=forest::width || cell.z>=forest::width)return false;
    unsigned x=unsigned(cell.x),y=unsigned(cell.y),z=unsigned(cell.z);
    auto value=parent(forest::Species((id>>24)&7),x,y,z);
    return value && (!leaf(value) || LeafFall::wave(x,y,z)>=foliage.stage(id));
}
Box Harvest::grip(forest::Species kind,double scale,unsigned pieces) {
    auto &box=profile(kind).parts.at(3-pieces).grip;
    return {(box.lo-foot)*scale,(box.hi-foot)*scale};
}

std::shared_ptr<const forest::Stand> Terrain::stand() {
    if(!uplands || uplands->profile()!=Uplands::Recipe::wild)return {};
    if(!population) {
        uplands->admit(ground);
        population=std::make_shared<const forest::Stand>(uplands->land(),ground);
    }
    return population;
}
bool Terrain::chop(unsigned index,unsigned side) {
    if(!ground.riverlands() || side>=4)return false;
    auto trees=stand();
    return trees && timber.advance(*this,*trees,index,side);
}

Harvest::Id Harvest::id(unsigned seed,const forest::Instance &tree) {
    if(tree.species>=forest::reed)return 0;
    // Woody candidates are separated by at least 1.3 m on one horizontal
    // axis in the east and 2 m elsewhere. The candidate grids do not overlap.
    auto x=unsigned(int(std::floor(tree.p.x))+Terrain::side/2);
    auto z=unsigned(int(std::floor(tree.p.z))+Terrain::side/2);
    valid(seed && x<Terrain::side && z<Terrain::side);
    static_assert(Terrain::side<=4096 && forest::reed<=8);
    return (Id(seed)<<32)|(unsigned(tree.species)<<24)|(z<<12)|x;
}
std::optional<Box> Harvest::band(forest::Species kind,Cut change) {
    if(kind>=forest::reed || change.stage>=stump)return {};
    return profile(kind).notch.at(change.side).at(change.stage).bounds;
}
bool Harvest::advance(Terrain &t,const forest::Stand &stand,unsigned index,unsigned side) {
    if(index>=stand.trees.size())return false;
    auto &tree=stand.trees[index];
    auto key=id(t.world().regionSeed(),tree);
    auto previous=cut(key);
    if(!key || previous.stage==stump)return false;
    if(previous.stage) {
        if(previous.index!=index)return false;
        side=previous.side;
    }
    Cut next{index,previous.stage+1,side};
    Log log;
    log.scale=tree.scale;
    if(next.stage==stump) {
        if(detached.size()>=forest::maxLogs)return false;
        log.pieces=3;
        // Match the standing instance exactly at handoff. Western roots
        // already include buttress burial. Only eastern roots follow grades.
        double root=t.eastern(tree.p)?t.supportHeight(tree.p.x,tree.p.z):tree.p.y;
        log.pivotY=root+(high-foot.y)*tree.scale;
        log.pose=pose(tree,side,0,log.pivotY);
        log.omega=initialRate;
    }
    assign(tree.species,next,log);
    // Publish the cut only after both new owners have storage.
    if(log.pieces) {
        log.leaves-=foliage.missing(key,3);
        if(!detached.emplace(key,log).second)return false;
        try {foliage.release(key,index,0,log.pose,tree.scale,false);}
        catch(...) {detached.erase(key);throw;}
        moving=true;
        ++logChanges;
    }
    changes.insert_or_assign(key,next);
    ++strokes;
    return true;
}
bool Harvest::gather(Id key) {
    auto it=detached.find(key);
    if(it==detached.end() || !it->second.settled)return false;
    auto &c=changes.at(key);
    auto &log=it->second;
    foliage.release(key,log.index,4-log.pieces,log.pose,log.scale,false);
    --log.pieces;
    assign(forest::Species((key>>24)&7),c,log);
    log.leaves-=foliage.missing(key,log.pieces);
    if(!log.pieces)detached.erase(it);
    else {
        log.settled=log.held=log.onLog=log.released=false;
        log.bearing=0;
        moving=true;
    }
    ++supportRevision;
    ++logChanges;
    return true;
}
void Harvest::tick(Terrain &t,bool timberContacts) {
    if(detached.empty())return;
    bool edited=groundRevision!=t.world().revision() || bedRevision!=t.uplands->bedRevision();
    bool timberEdited=timberContacts && (indexedRevision!=supportRevision || strokes!=seenCuts);
    if(!edited && !moving && !timberEdited)return;
    auto stand=t.stand();
    if(timberContacts && indexedRevision!=supportRevision) {
        resting=timber::grounded(*stand,*this);
        indexedRevision=supportRevision;
    }
    seenCuts=strokes;
    bool active=false;
    for(auto &[id,log]:detached) {
        if(log.settled && !edited && !(log.held && timberEdited))continue;
        auto &tree=stand->trees.at(log.index);
        auto side=changes.at(id).side;
        if(log.held) {
            timber::Bearing hit;
            if(timberContacts) {
                timber::Neighbours peers(t,*stand,resting.get(),log,log);
                peers.clearance(tree,log,.0002,hit);
            }
            log.bearing=hit.id;
            log.onLog=hit.onLog;
            if(hit.id)continue;
            log.held=log.settled=false;
            log.released=log.pieces==3 && !log.run && log.angle<limitAngle;
        }
        if(log.settled) {
            // One of two contacts may have disappeared while the other
            // remains flush. Recheck balance before keeping a log asleep.
            auto c=support(t,tree,side,log);
            bool canRock=c.acceleration>0?log.angle<limitAngle:c.acceleration<0 && log.angle>minRock;
            if(!canRock && std::abs(c.gap)<1e-7)continue;
        }
        auto prior=log;
        move(t,tree,side,log);
        if(timberContacts)arrest(t,*stand,resting.get(),side,prior,log);
        if(prior.settled || (log.settled && !log.held))++supportRevision;
        active|=!log.settled;
        ++logChanges;
    }
    groundRevision=t.world().revision();
    bedRevision=t.uplands->bedRevision();
    moving=active;
}
double Harvest::milledVolume(Id key,bool includeNext) const {
    auto c=cut(key);
    if(c.stage!=stump || !c.cells)return 0.;
    auto it=detached.find(key);
    unsigned delivered=3-(it==detached.end()?0u:it->second.pieces);
    if(includeNext && delivered<3)++delivered;
    auto &p=profile(forest::Species((key>>24)&7));
    unsigned cells{};
    for(unsigned i=0;i<delivered;++i)cells+=p.parts[i].wood;
    return c.volume*(double(cells)/c.cells);
}
double Harvest::stock() const {
    // No second mutable balance. Iterate in stable key order on restart.
    double total=0.;
    for(auto &[key,c]:changes)total+=c.volume;
    return total;
}
std::uint64_t Harvest::litter() const {
    std::uint64_t total=0;
    // Historical receipts include foliage from sections already sawn.
    // Add only the shed portion of sections still owned by a stem or log.
    for(auto &[key,c]:changes)total+=c.litter;
    for(auto &[key,source]:foliage.sources())if(source.waves) {
        auto body=detached.find(key);
        auto left=cut(key).stage<stump?4:body==detached.end()?0:body->second.pieces;
        total+=foliage.missing(key,left);
    }
    return total;
}

// Stages 1..4 are unchanged WQ9 records, including already credited
// stumps. Codes 5..7 carry 1..3 remaining sections and a motion suffix.
// The volume and counts are replay witnesses, never independent balances.
void Harvest::write(records::Writer &out,unsigned seed) const {
    out.put(unsigned(4+changes.size()*12+detached.size()*52));
    out.put(seed);
    for(auto &[key,c]:changes) {
        valid(unsigned(key>>32)==seed);
        auto it=detached.find(key);
        unsigned code=c.stage+(it==detached.end()?0:it->second.pieces);
        out.put(unsigned(key)|(c.side<<27)|(code<<29));
        out.real(c.volume);
        if(it!=detached.end()) {
            auto &log=it->second;
            out.put(log.cells);
            out.put(log.leaves+foliage.missing(key,log.pieces)); // WQ10 section witness
            out.put(log.held?(log.onLog?5u:4u):log.released?6u:log.settled?2u:log.rocking?3u:log.omega>0?0u:1u);
            out.real(log.angle);
            out.real(log.pivotY);
            out.real(log.dropSpeed);
            out.real(log.run);
            out.real(log.omega);
        }
    }
}
Harvest Harvest::read(records::View bytes,unsigned seed,const forest::Stand &stand) {
    records::Reader r{bytes};
    valid(r.get()==seed && !r.rest.empty() && r.rest.size()%4==0);
    Harvest result;
    while(!r.rest.empty()) {
        auto packed=r.get();
        Id key=(Id(seed)<<32)|(packed&0x07ffffffu);
        unsigned code=packed>>29,side=(packed>>27)&3;
        valid(code && result.changes.size()<stand.trees.size() &&
              (result.changes.empty() || result.changes.rbegin()->first<key));
        unsigned stage=std::min(code,stump);
        result.changes.emplace_hint(result.changes.end(),key,Cut{0,stage,side,0,0,r.real()});
        result.strokes+=stage;
        if(code>stump) {
            valid(result.detached.size()<forest::maxLogs);
            auto &log=result.detached[key];
            log.pieces=code-stump;
            log.cells=r.get();
            log.leaves=r.get();
            auto phase=r.get();
            log.angle=r.real();
            log.pivotY=r.real();
            log.dropSpeed=r.real();
            log.run=r.real();
            log.omega=r.real();
            bool hinged=phase==0 || phase==6;
            valid(phase<=6 && log.angle>=0 && log.angle<=limitAngle &&
                  log.pivotY>=-512 && log.pivotY<=640 &&
                  std::abs(log.run)<=256 &&
                  log.dropSpeed>=0 && log.dropSpeed<=160 &&
                  (phase==1 || !log.dropSpeed) &&
                  (hinged || (phase==3 ? std::abs(log.omega)<=1.5 : !log.omega)) &&
                  (!hinged || (log.pieces==3 && log.angle<limitAngle && !log.run && log.omega>0)) &&
                  (phase==0 || log.angle>0));
            log.held=phase==4 || phase==5;
            log.settled=phase==2 || log.held;
            log.onLog=phase==5;
            log.released=phase==6;
            log.rocking=phase==3;
        }
    }
    // Resolve by original placement. Reject missing or ambiguous roots
    // and inconsistent ownership even if a damaged file was resealed.
    size_t found=0;
    for(unsigned i=0;i<stand.trees.size();++i) {
        auto &tree=stand.trees[i];
        auto key=id(seed,tree);
        auto it=result.changes.find(key);
        if(it==result.changes.end())continue;
        auto &c=it->second;
        valid(!c.cells);
        auto owner=result.detached.find(key);
        Log empty;
        auto &log=owner==result.detached.end()?empty:owner->second;
        auto wood=log.cells,leaves=log.leaves;
        double credit=c.volume;
        c.index=i;
        log.scale=tree.scale;
        assign(tree.species,c,log);
        valid(credit==c.volume && wood==log.cells && leaves==log.leaves);
        if(log.pieces) {
            log.pose=pose(tree,c.side,log.angle,log.pivotY,log.run);
            if(log.released)valid(log.omega<=speed(tree,c.side,log.angle)+1.e-12);
            else if(log.omega && !log.rocking)valid(std::abs(log.omega-speed(tree,c.side,log.angle))<1.e-12);
        }
        ++found;
    }
    valid(found==result.changes.size());
    return result;
}
} // namespace clearing
