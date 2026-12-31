#pragma once
#include "terrain.hpp"

namespace clearing {
// Aiming, a diagnostic wind probe and dirty draw records only. Terrain
// owns the seeded placements, completed strokes and recovered inventory.
struct HarvestTool {
    std::map<unsigned,unsigned> pending;
    std::optional<unsigned> selected;
    double stock{},lee{};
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
    static Rigid frame(const Terrain &t,const forest::Instance &tree) {
        Vec foot=tree.p;
        if(t.eastern(foot))foot.y=t.uplands->top(foot.x,foot.z);
        return Rigid::rotation({0,1,0},tree.angle,foot);
    }
    static Geology::View approach(const Terrain &t,const forest::Instance &tree) {
        auto pose=frame(t,tree);
        auto box=band(tree);
        auto aim=(box.lo+box.hi)*.5;
        auto state=t.timber.cut(Harvest::id(t.world().regionSeed(),tree));
        // View across one corner of the cut so that the remaining column
        // and the exposed horizontal faces are both visible.
        double sign=(state.side&1)?-1.:1.;
        auto eye=aim+Vec{1.05,.55,1.05};
        if(state.side<2)eye.x=(sign>0?box.hi.x:box.lo.x)+sign*1.92;
        else eye.z=(sign>0?box.hi.z:box.lo.z)+sign*1.92;
        return {pose.point(eye),pose.point(aim),forest::names[tree.species]};
    }
    // A fixed crosswind, measured 1.5 m downwind at the middle of the
    // original cut band. This compares the single stem before and after
    // each stroke. Neighbours and the regional atmosphere are excluded.
    static double probe(const forest::Instance &tree,Harvest::Cut state) {
        if(state.stage==Harvest::stump)return 4.;
        auto whole=band(tree);
        auto point=(whole.lo+whole.hi)*.5;
        Vec wind;
        if(state.side<2){point.z=whole.hi.z+1.5;wind.z=4.;}
        else {point.x=whole.hi.x+1.5;wind.x=4.;}
        Scene scene;
        scene.items.push_back({1,band(tree,state),0});
        Obstacles obstacle(scene);
        return length(exposedWind(wind,point,&obstacle));
    }
    void inspect(const Terrain &t,const forest::Stand &stand,unsigned index) {
        selected=index;
        auto &tree=stand.trees.at(index);
        cut=t.timber.cut(Harvest::id(t.world().regionSeed(),tree));
        stock=t.timber.stock();
        lee=probe(tree,cut);
    }
    struct Aim {unsigned index,side;};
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
            // Reject by the full rotated specimen square before asking
            // the eastern terrain provider for a fitted root.
            double radius=limit+114.*tree.scale+.2;
            if(std::abs(tree.p.x-w.eye.x)>radius || std::abs(tree.p.z-w.eye.z)>radius)continue;
            if(t.eastern(tree.p))t.uplands->admit(t.world());
            auto pose=frame(t,tree);
            auto box=band(tree);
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
        return found;
    }
    const char *strike(Terrain &t,const Walker &w) {
        auto stand=t.stand();
        if(!stand || !stand->regional)return "Harvest needs a Riverlands stand";
        auto aim=pick(t,*stand,w);
        if(!aim)return "Aim at a low trunk within 4 m    Ctrl+;  Approach";
        auto i=aim->index;
        if(!t.chop(i,aim->side)) {
            inspect(t,*stand,i);
            return cut.stage==Harvest::stump?"Already harvested":"Cannot cut this stem";
        }
        inspect(t,*stand,i);
        pending[stand->speciesWord(i)]=tag(stand->trees[i].species,cut);
        return cut.stage==Harvest::stump?"Upper stem and limbs recovered":"Notch cut    Chips recovered";
    }
};
} // namespace clearing
