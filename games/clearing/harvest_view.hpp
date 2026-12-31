#pragma once
#include "terrain.hpp"

namespace clearing {
// Aiming, a diagnostic wind probe and dirty draw records only. Terrain
// owns the seeded placements, detached pieces and recovered inventory.
struct HarvestTool {
    std::map<unsigned,unsigned> pending;
    std::optional<unsigned> selected;
    double stock{},lee{},remaining{};
    unsigned pieces{};
    bool log{},settled{},held{},onLog{};
    Harvest::Cut cut{};
    static constexpr double reach=4.;

    // The unedited instance word is the species alone. See forest.glsl.
    static unsigned tag(forest::Species kind,Harvest::Cut c) {
        static_assert(Harvest::low==22 && Harvest::high==26 && Harvest::stump==4);
        return unsigned(kind)|(c.stage<<8)|(c.side<<11)|(c.edge<<13);
    }
    static Box band(const forest::Instance &tree,Harvest::Cut state={}) {
        auto b=Harvest::band(tree.species,state).value();
        constexpr Vec foot{80,12,80};
        return {(b.lo-foot)*tree.scale,(b.hi-foot)*tree.scale};
    }
    // Hanging twigs at the same height can make the whole cut plane
    // several metres wider than the trunk and hide a neighbour's log.
    // Use the central stem for approach and targeting at all cut stages.
    static Box handle(const forest::Instance &tree) {
        auto b=band(tree);
        auto radius=12.*tree.scale;
        b.lo.x=std::max(b.lo.x,-radius);
        b.lo.z=std::max(b.lo.z,-radius);
        b.hi.x=std::min(b.hi.x,radius);
        b.hi.z=std::min(b.hi.z,radius);
        return b;
    }
    static Rigid frame(const Terrain &t,const forest::Instance &tree) {
        Vec foot=tree.p;
        if(t.eastern(foot))foot.y=t.uplands->top(foot.x,foot.z);
        return Rigid::rotation({0,1,0},tree.angle,foot);
    }
    // View across the fall plane from clear of its sweep.
    static Geology::View overview(const forest::Instance &tree,Rigid pose,unsigned side) {
        auto across=side<2?pose.z:pose.x;
        auto along=(side<2?pose.x:pose.z)*((side&1)?1.:-1.);
        double span=forest::library().report[tree.species].top*tree.scale;
        auto focus=pose.origin+along*(.37*span)+Vec{0,.40*span,0};
        return {focus+across*span+Vec{0,.14*span,0},focus,forest::names[tree.species]};
    }
    static Geology::View canopy(const forest::Instance &tree,const Rigid &pose) {
        auto h=(forest::library().report[tree.species].top-12)*tree.scale;
        auto focus=pose.origin+Vec{0,h*.5,0};
        return {focus+Vec{.26*h,-.14*h,-.93*h},focus,"Shedding"};
    }
    // A grip bounds the next cut. For real hits and framing, use the woody
    // parent cells inside that grip, excluding air and detached foliage.
    static void gripCells(const forest::Instance &tree,const Harvest::Log &body,auto visit) {
        auto a=body.grip.lo*(1./tree.scale)+Vec{80,12,80};
        auto b=body.grip.hi*(1./tree.scale)+Vec{80,12,80};
        for(int y=int(body.low);y<int(body.high);++y)
        for(int z=int(std::floor(a.z));z<int(std::ceil(b.z));++z)
        for(int x=int(std::floor(a.x));x<int(std::ceil(b.x));++x) {
            Vec centre=Vec{x-79.5,y-11.5,z-79.5}*tree.scale;
            if(body.grip.contains(centre) && Harvest::wood(tree.species,x,y,z))visit(centre);
        }
    }
    static Geology::View approach(Terrain &t,const forest::Instance &tree,unsigned face=0) {
        auto pose=frame(t,tree);
        auto box=handle(tree);
        auto aim=(box.lo+box.hi)*.5;
        auto key=Harvest::id(t.world().regionSeed(),tree);
        auto state=t.timber.cut(key);
        if(!state.stage)state.side=face;
        double sign=(state.side&1)?-1.:1.;
        if(auto it=t.timber.logs().find(key);it!=t.timber.logs().end()) {
            auto &body=it->second;
            if(body.settled) {
                constexpr std::array fractions{.5,.25,.75,.05,.95};
                std::array<Vec,fractions.size()> targets{};
                std::array<double,fractions.size()> best;
                best.fill(1e9);
                gripCells(tree,body,[&](Vec p){
                    auto d=p-(body.grip.lo+body.grip.hi)*.5;
                    for(unsigned j=0;j<fractions.size();++j) {
                        d.y=p.y-std::lerp(body.grip.lo.y,body.grip.hi.y,fractions[j]);
                        if(dot(d,d)<best[j]){targets[j]=p;best[j]=dot(d,d);}
                    }
                });
                auto side=state.side<2?pose.z:pose.x;
                // A neighbouring stem may now be between the camera and
                // the fallen wood. Prefer an unobstructed side and recheck
                // the same ground clearance and reach as the actual tool.
                auto stand=t.stand();
                // A grippable centre may still be hidden inside a crown.
                // Check the sight line against the remaining parent cells,
                // including other logs' branches outside their handles.
                auto visibility=[&](Vec eye,Vec d) {
                    int clear=24;
                    for(auto &[id,log]:t.timber.logs()) {
                        if(length(log.pose.origin-eye)>log.scale*250+reach)continue;
                        for(int j=0;j<clear;++j)
                            if(t.timber.occupied(id,log,eye+d*(j/24.)))clear=j;
                    }
                    return clear;
                };
                int clearest=-1;
                auto fallback=body.pose.point(targets.front());
                Geology::View shot{fallback+Vec{0,2.4,0},fallback,forest::names[tree.species]};
                for(auto target:targets)for(auto offset:{side*1.93,side*(-1.93),body.pose.y*(-2.25)}) {
                    auto focus=body.pose.point(target);
                    auto eye=focus+offset+Vec{0,2.45,0};
                    if(t.eastern(eye))t.uplands->admit(t.world());
                    eye.y=std::max(eye.y,t.supportHeight(eye.x,eye.z)+.65);
                    auto d=focus-eye;
                    int clear=visibility(eye,d);
                    if(clear<=clearest)continue;
                    Walker view{eye,std::atan2(d.x,d.z),std::atan2(d.y,std::hypot(d.x,d.z))};
                    auto chosen=pick(t,*stand,view);
                    if(chosen && chosen->onLog && chosen->index==body.index) {
                        shot={eye,focus,forest::names[tree.species]};
                        clearest=clear;
                        if(clear>=18)return shot;
                    }
                }
                return shot;
            }
            return overview(tree,pose,state.side);
        }
        // View across one corner of the cut so that the remaining column
        // and the exposed horizontal faces are both visible.
        auto eye=aim+Vec{1.05,.55,1.05};
        if(state.side<2)eye.x=(sign>0?box.hi.x:box.lo.x)+sign*1.92;
        else eye.z=(sign>0?box.hi.z:box.lo.z)+sign*1.92;
        return {pose.point(eye),pose.point(aim),forest::names[tree.species]};
    }

private:
    Vec point,wind,anchor,wide,crown;
    double gripRadius{};
    Scene nearbyStems;
    std::uint64_t lastMotion{};
    // The existing five-ray shelter query expects a scene in one frame.
    // Supply rotated stem segments, avoiding the extra wind shadow that
    // would result from using the world bounding box of a tilted log.
    void obstacle(Rigid pose,Box b,unsigned id) {
        auto world=pose.bounds(b);
        for(int i=0;i<3;++i)
            if(point[i]<world.lo[i]-8. || point[i]>world.hi[i]+8.)return;
        auto &items=nearbyStems.items;
        auto start=items.size();
        meshBox(nearbyStems,b,id,0);
        for(auto j=start;j<items.size();++j) {
            auto &tri=std::get<spatial::Triangle>(items[j].shape);
            tri={pose.point(tri.a),pose.point(tri.b),pose.point(tri.c)};
        }
    }
    void upper(const forest::Instance &tree,const Rigid &pose,unsigned count,unsigned id) {
        for(unsigned j=count;j>0;--j)obstacle(pose,Harvest::grip(tree.species,tree.scale,j),id);
    }
    void probe(const Terrain &t,const forest::Stand &stand) {
        auto base=nearbyStems.items.size();
        log=settled=held=onLog=false;
        remaining=gripRadius=0;
        pieces=0;
        for(auto &[key,body]:t.timber.logs()) {
            auto &tree=stand.trees.at(body.index);
            upper(tree,body.pose,body.pieces,body.index);
            if(body.index==selected) {
                log=true;
                settled=body.settled;
                held=body.held;
                onLog=body.onLog;
                remaining=body.volume;
                pieces=body.pieces;
                anchor=body.pose.point((body.grip.lo+body.grip.hi)*.5);
                gripRadius=.5*length(body.grip.hi-body.grip.lo);
            }
        }
        Obstacles obstacle(nearbyStems);
        lee=length(exposedWind(wind,point,&obstacle));
        nearbyStems.items.resize(base);
        lastMotion=t.timber.logRevision();
    }
public:
    // Fixed comparison point 1.5 m downwind of the original cut band.
    // Build stationary obstacles on tool use. Only moving segments need
    // to be supplied again while a tree is falling.
    void inspect(const Terrain &t,const forest::Stand &stand,unsigned index) {
        auto &tree=stand.trees.at(index);
        if(selected!=index)anchor=tree.p;
        selected=index;
        cut=t.timber.cut(Harvest::id(t.world().regionSeed(),tree));
        stock=t.timber.stock();
        auto pose=frame(t,tree);
        wide=overview(tree,pose,cut.side).eye;
        crown=canopy(tree,pose).eye;
        auto whole=band(tree);
        auto p=(whole.lo+whole.hi)*.5;
        if(cut.side<2){p.z=whole.hi.z+1.5;wind=pose.z*4.;}
        else {p.x=whole.hi.x+1.5;wind=pose.x*4.;}
        point=pose.point(p);
        nearbyStems.items.clear();
        for(unsigned i=0;i<stand.trees.size();++i) {
            auto &other=stand.trees[i];
            if(other.species>=forest::reed)continue;
            double radius=8.+114.*other.scale;
            if(std::abs(other.p.x-point.x)>radius || std::abs(other.p.z-point.z)>radius)continue;
            auto part=t.timber.cut(Harvest::id(t.world().regionSeed(),other));
            auto base=frame(t,other);
            auto stump=band(other);
            stump.hi.y=stump.lo.y;
            stump.lo.y=0.;
            obstacle(base,stump,i);
            if(part.stage==Harvest::stump)continue;
            obstacle(base,band(other,part),i);
            upper(other,base,3,i);
        }
        probe(t,stand);
    }
    void refresh(const Terrain &t,const forest::Stand &stand) {
        if(selected && lastMotion!=t.timber.logRevision())probe(t,stand);
    }
    bool nearby(Vec eye,const forest::Instance &tree) const {
        return length(eye-tree.p)<7. || length(eye-anchor)<7.+gripRadius || length(eye-crown)<4. || (cut.stage==Harvest::stump && length(eye-wide)<7.);
    }
    struct Aim {unsigned index,side;bool onLog{};};
    // Called on a key press only. The player aims at the original lower
    // stem even after opening a notch. Ground nearer than the stem wins.
    static std::optional<Aim> pick(Terrain &t,const forest::Stand &stand,const Walker &w) {
        if(t.section || !t.world().riverlands())return {};
        if(t.eastern(w.eye))t.uplands->admit(t.world());
        double limit=reach;
        if(auto ground=t.target(w))limit=std::min(limit,ground->metres);
        std::optional<Aim> found;
        Scene local;
        for(unsigned i=0;i<stand.trees.size();++i) {
            auto &tree=stand.trees[i];
            if(tree.species>=forest::reed)continue;
            // Reject by the rotated handle before asking for a fitted root.
            double radius=limit+17.*tree.scale+.2;
            if(std::abs(tree.p.x-w.eye.x)>radius || std::abs(tree.p.z-w.eye.z)>radius)continue;
            if(t.eastern(tree.p))t.uplands->admit(t.world());
            auto pose=frame(t,tree);
            auto box=handle(tree);
            constexpr Vec tolerance{.1,.85,.1};
            local.items.clear();
            local.items.push_back({i,Box{box.lo-tolerance,box.hi+tolerance},0});
            auto origin=pose.localPoint(w.eye);
            auto hit=local.first(origin,pose.localDirection(w.forward()),limit).closestKnown;
            if(!hit || (found && hit->metres>=limit))continue;
            limit=hit->metres;
            auto p=origin-(box.lo+box.hi)*.5;
            found=Aim{i,std::abs(p.x)>=std::abs(p.z)?unsigned(p.x<0):2u+unsigned(p.z<0)};
        }
        // A moved log can be well outside the original trunk's reach.
        // Query it in its own frame and require a woody cell before
        // transferring any material. A hit in the air between boughs fails.
        for(auto &[key,body]:t.timber.logs()) {
            auto origin=body.pose.localPoint(w.eye);
            auto d=body.pose.localDirection(w.forward());
            local.items.clear();
            local.items.push_back({body.index,body.grip,0});
            if(!body.grip.contains(origin) && !local.first(origin,d,limit).closestKnown)continue;
            auto &tree=stand.trees.at(body.index);
            auto h=Vec{.5,.5,.5}*tree.scale;
            local.items.clear();
            gripCells(tree,body,[&](Vec centre){
                // Only material near the finite ray needs a box test.
                auto v=centre-origin;
                auto offset=v-d*std::clamp(dot(v,d),0.,limit);
                if(dot(offset,offset)<=dot(h,h)+1e-12)
                    local.items.push_back({body.index,Box{centre-h,centre+h},0});
            });
            auto hit=local.first(origin,d,limit).closestKnown;
            if(!hit || (found && hit->metres>=limit))continue;
            limit=hit->metres;
            found=Aim{body.index,0,true};
        }
        return found;
    }
    void resume(Terrain &t,const forest::Stand &stand,const Walker &w) {
        if(t.section || !t.world().riverlands())return;
        // The overview can face empty space when a log settles. Recover
        // the observed tree without treating that view as a remote hit.
        for(auto &[key,entry]:t.timber.entries()) {
            if(entry.stage!=Harvest::stump)continue;
            auto &tree=stand.trees.at(entry.index);
            auto view=overview(tree,frame(t,tree),entry.side);
            if(length(view.eye-w.eye)<2.) {
                inspect(t,stand,entry.index);
                return;
            }
        }
        for(auto &[key,entry]:t.timber.foliage.sources()) {
            auto &tree=stand.trees.at(entry.index);
            if(length(canopy(tree,frame(t,tree)).eye-w.eye)<2.) {
                inspect(t,stand,entry.index);
                return;
            }
        }
        // A saved inspection of a drifting spray may face only air.
        // Recover a nearby observation without granting tool reach.
        const LeafCloud *nearest=nullptr;
        double best=2.7;
        for(auto &c:t.timber.foliage.clouds()) {
            auto offset=c.p-w.eye;
            double distance=length(offset);
            if(distance<best && dot(offset,w.forward())>.65*distance) {
                nearest=&c;
                best=distance;
            }
        }
        if(nearest) {
            inspect(t,stand,t.timber.foliage.sources().at(nearest->tree).index);
            anchor=nearest->p;
        } else if(auto aim=pick(t,stand,w))inspect(t,stand,aim->index);
    }
    void publish(Terrain &t,const forest::Stand &stand,unsigned i) {
        auto &tree=stand.trees[i];
        auto key=Harvest::id(t.world().regionSeed(),tree);
        pending[stand.speciesWord(i)]=tag(tree.species,t.timber.cut(key))|(t.timber.foliage.stage(key)<<24);
    }
    const char *shake(Terrain &t,Walker &w) {
        auto stand=t.stand();
        if(!stand || t.section)return "Return to the forest first";
        auto aim=pick(t,*stand,w);
        auto index=selected;
        if(index && length(w.eye-crown)<4.)aim.reset();
        if(aim && !aim->onLog)index=aim->index;
        else if(!index || (length(w.eye-crown)>=4. && length(w.eye-stand->trees.at(*index).p)>=7.))
            return "Ctrl+;  Approach a tree first";
        auto &tree=stand->trees.at(*index);
        if(!t.timber.shed(t,*index))return LeafFall::limit(tree.species)==2?
            "No more loose needles":"No more leaves on this stem";
        inspect(t,*stand,*index);
        publish(t,*stand,*index);
        t.visitScenic(w,canopy(tree,frame(t,tree)),.65);
        return t.paused?"P  Resume to watch the fall":"Ctrl+J  Find fallen foliage";
    }
    const char *trace(Terrain &t,Walker &w) {
        auto clouds=t.timber.foliage.clouds();
        if(clouds.empty())return "Ctrl+L  Shake a tree first";
        auto stand=t.stand();
        auto &last=clouds.back();
        auto &cloud=*std::max_element(clouds.begin(),clouds.end(),[&](auto &a,auto &b){
            return (a.tree==last.tree?a.count:0)<(b.tree==last.tree?b.count:0);
        });
        auto index=t.timber.foliage.sources().at(cloud.tree).index;
        inspect(t,*stand,index);
        auto p=cloud.p;
        t.visitScenic(w,{p+Vec{.43,1.1,-1.6},p,"Foliage"},.45);
        anchor=p;
        return cloud.resting?"Ground litter":"Airborne foliage";
    }
    const char *strike(Terrain &t,const Walker &w) {
        auto stand=t.stand();
        if(!stand || !stand->regional)return "Harvest needs a Riverlands stand";
        auto aim=pick(t,*stand,w);
        if(!aim)return "Aim at a low trunk or a log within 4 m    Ctrl+;  Approach";
        auto i=aim->index;
        if(aim->onLog) {
            bool taken=t.timber.gather(Harvest::id(t.world().regionSeed(),stand->trees[i]));
            inspect(t,*stand,i);
            if(!taken)return "Wait for the log to settle";
            return log?"Section recovered    Ctrl+;  Approach next cut":"Last section recovered";
        }
        bool chopped=t.chop(i,aim->side);
        inspect(t,*stand,i);
        if(!chopped) {
            if(log)return settled?"Stump    Ctrl+;  Approach the log":"Wait for the log to settle";
            return cut.stage==Harvest::stump?"Already harvested":"Cannot cut this stem";
        }
        publish(t,*stand,i);
        return log?"Tree released    Wait for it to settle":"Notch cut    Chips recovered";
    }
};
} // namespace clearing
