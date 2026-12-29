#include "geography.hpp"
#include <iostream>
#include <source_location>

using namespace clearing;
using Recipe=Geography::Recipe;
using Mode=Geography::Mode;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("formation test "+std::to_string(loc.line()));
}
void near(double x,double y) {check(std::abs(x-y)<1.e-7);}
void inspectShapes() {
    Walker w;
    Recipe key{Recipe::sample,Mode::refined,0,0,0,0};
    Geography lab(key);
    auto &s=key.shape;
    // Compare columns from the accepted chart with the source functions
    // between every pair of band stations. Integrate independently using
    // the source triangles, whose triangulation differs from Strata's.
    for(unsigned mask=0;mask<16;++mask)
    for(unsigned diagonal:{0,1})for(unsigned curve:{0,1,2})for(unsigned scale:{0,1,2}) {
        s={mask,diagonal,curve,scale,2u<<scale};
        lab.select(key);
        double side=s.side();
        profiles::Profile p(mask,diagonal,s.bands,s.bend());
        double expected=0.;
        p.surface([&](auto t){
            expected+=cross(t.b-t.a,t.c-t.a).y*(t.a.y+t.b.y+t.c.y)/6.;
        });
        near(lab.profileVolume,expected*side*side*side);
        if(mask==9 && !curve)near(expected,diagonal?1./3.:2./3.);
        for(unsigned i=0;i<=17;++i)for(unsigned j=0;j<=17;++j) {
            double x=i/17.,z=j/17.;
            auto q=key.toChart({(x-.5)*side,0,(z-.5)*side});
            near(lab.tiles()[q.z>=0]->column(q.x,q.z)->height(),p.height(x,z)*side);
        }
    }
    for(auto family:{Recipe::sample,Recipe::quilt,Recipe::terraces})
    for(unsigned diagonal:{0,1})for(unsigned scale:{0,1,2}) {
        key.family=family;
        s={9,diagonal,scale,scale,4};
        lab.select(key);
        lab.publish();
        auto original=lab.frame.words;
        for(unsigned i=0;i<key.width();++i)for(unsigned j=0;j<key.width();++j) {
            double x=.23,z=.67,y=0;
            for(unsigned k=0;k<3;++k) {
                auto m=formations::shape_detail::maskAt(s,key.width(),i,j,k);
                y+=profiles::Profile(m,s.diagonal,s.bands,s.bend()).height(x,z);
            }
            auto q=key.toChart({(i+x-key.width()*.5)*s.side(),0,(j+z-key.width()*.5)*s.side()});
            near(lab.tiles()[q.z>=0]->column(q.x,q.z)->height(),y*s.side());
        }
        lab.visit(w,3);
        check(std::abs(w.pitch)<=1.48);
        auto hit=lab.pick(w);
        auto before=lab.ledger(false);
        check(hit && lab.cut(w) && lab.lastMask()==3 && lab.pick(w)->metres>hit->metres);
        lab.publish();
        check(lab.frame.words!=original && lab.frame.writes.size()==3 && !lab.frame.rebuild);
        for(auto r:lab.frame.writes)check(r.count==27);
        auto stock=lab.ledger(true);
        double step=s.side()/s.bands;
        near(Strata::total(stock).volume,step*step*s.side()/8);
        auto a=lab.tiles()[0]->retained(),b=lab.tiles()[1]->retained();
        for(unsigned i=1;i<a.size();++i)near(a[i].volume+b[i].volume+stock[i].volume,before[i].volume);
        auto saved=lab.checkpoint();
        Geography replay;
        replay.load(saved);replay.publish();
        check(replay.recipe()==key && replay.frame.words==lab.frame.words && replay.checkpoint()==saved);
        for(unsigned index:{0,28,32,36,40,44}) {
            records::Writer forged{saved};
            forged.data.resize(saved.size()-4);
            forged.data[index]=99;
            records::seal(forged);
            bool rejected=false;
            try {lab.load(forged.data);}catch(const std::invalid_argument &){rejected=true;}
            check(rejected && lab.checkpoint()==saved);
        }
        auto other=key;other.shape.diagonal^=1;
        lab.select(other);check(!lab.edits());lab.select(key);check(lab.checkpoint()==saved);
        check(lab.undo(w));lab.publish();
        check(!lab.edits() && lab.frame.words==original);
    }
}
int main() {
    inspectShapes();
    Geography lab;
    Walker w;
    // Same sampled solids, different diagonals. Also test a level crest
    // which is uniformly too low after a sub-cell translation.
    for(auto mode:{Mode::coarse,Mode::refined,Mode::aligned}) {
        lab.select({Recipe::fin,mode,0,7,0,1});
        lab.publish();
        double range=lab.maxCrest-lab.minCrest;
        if(mode==Mode::aligned)near(range,0);
        else if(mode==Mode::coarse)check(range>2.85);
        else check(range>.08 && range<.09);
        lab.select({Recipe::fin,mode,0,3,0,1});
        lab.publish();
        near(lab.minCrest,6);
    }
    lab.select({Recipe::fin,Mode::coarse,0,0,1,0});
    lab.publish();
    near(lab.minCrest,lab.maxCrest);
    check(lab.maxCrest<5.1);
    check(!Recipe{Recipe::fin,Mode::compound,0,0,0,0}.valid());
    check(!Recipe{Recipe::grass,Mode::compound,0,0,0,0}.valid());
    for(auto family:{Recipe::fin,Recipe::dunes,Recipe::grass,Recipe::mesa,Recipe::arete})
    for(auto mode:{Mode::aligned,Mode::coarse,Mode::refined,Mode::compound}) {
        bool fin=family==Recipe::fin;
        if(!fin && mode==Mode::aligned)continue;
        if(family<Recipe::mesa && mode==Mode::compound)continue;
        Recipe spec{family,mode,0,fin?7u:0u,fin?2u:0u,1};
        lab.select(spec);
        lab.publish();
        auto original=lab.frame.words;
        auto first=lab.tiles();
        auto before=lab.ledger(false);
        lab.visit(w,3);
        auto aim=lab.pick(w);
        check(aim && aim->side==1 && aim->knot<first[1]->layout().x.size());
        check(lab.cut(w) && lab.lastMask()==3);
        auto cut=lab.tiles();
        check(lab.pick(w)->metres>aim->metres);
        for(unsigned j:{0,1}) {
            check(cut[j]!=first[j] && first[j]->cuts().empty());
            auto &s=*cut[j];
            check(s.cuts().size()==1);
            double x=s.layout().x[aim->knot];
            auto y=s.layout().nodes[s.cuts().back().knot].ground;
            near(y,first[j]->layout().nodes[s.cuts().back().knot].ground-.625);
            auto world=mode==Mode::aligned?spec.fromFeature({x,y,0}):Vec{x,y,0};
            near(s.layout().dipX*x+(mode==Mode::aligned?spec.offset()*s.layout().dipX:0),dot(world,spec.worldDip()));
        }
        check(!lab.change(first,0,1));
        // Returning over a viewer must leave the accepted generation
        // intact, including the shared edit and both inventories.
        Vec foot{first[1]->layout().x[aim->knot],first[1]->layout().nodes[aim->knot].ground-.25,0};
        Walker observer{mode==Mode::aligned?spec.fromFeature(foot):foot};
        check(!lab.undo(observer) && lab.tiles()==cut && lab.lastMask()==3);
        auto stock=lab.ledger(true);
        check(Strata::total(stock).volume>0.);
        auto a=cut[0]->retained(),b=cut[1]->retained();
        for(unsigned i=1;i<stock.size();++i)near(a[i].volume+b[i].volume+stock[i].volume,before[i].volume);
        lab.publish();
        auto patch=lab.frame.words;
        check(patch!=original && !lab.frame.rebuild && lab.frame.writes.size()==3);
        check(lab.undo(w) && lab.cut(w));
        lab.publish();
        check(lab.frame.words==patch);
        check(lab.undo(w));
        lab.publish();
        check(lab.cut(w));
        lab.publish();
        check(lab.frame.words==patch && !lab.frame.rebuild && lab.frame.writes.size()==3);
        for(auto &r:lab.frame.writes)check(r.count==27);
        auto saved=lab.checkpoint();
        Geography fresh;
        fresh.load(saved);fresh.publish();
        check(fresh.frame.words==patch && saved==fresh.checkpoint());
        // Reject a resealed, one-sided history and a flipped dip setting.
        for(unsigned index:{32,24}) {
            auto copy=saved;
            copy[index]=index==32?1:0;
            copy.resize(copy.size()-4);
            records::Writer forged{copy};records::seal(forged);
            bool rejected=false;
            try {lab.load(forged.data);}catch(const std::invalid_argument &){rejected=true;}
            check(rejected && lab.checkpoint()==saved);
        }
        auto horizontal=spec;
        horizontal.tilt=0;
        lab.select(horizontal);
        check(!lab.edits() && lab.tiles()[0]->layout().dipX==0.);
        lab.select(spec);
        check(lab.checkpoint()==saved);
        lab.publish();
        auto prior=lab.tiles();
        auto &l=prior[0]->layout();
        auto k=unsigned(l.nodes.size()-l.x.size()*2+aim->knot);
        check(lab.change(prior,0,k) && lab.tiles()[1]==prior[1]);
        lab.publish();
        fresh.load(lab.checkpoint());fresh.publish();
        check(lab.frame.words==fresh.frame.words);
        check(lab.undo(w) && lab.undo(w));
        lab.publish();
        check(original==lab.frame.words && !lab.edits());
        check(!lab.change(lab.tiles(),0,0));
    }
    // Both owners sample the same uncut seam, including the crease
    // between stations. Confirm that the sparse payload suffices on
    // every cell, even if only one endpoint has a record.
    for(auto family:{Recipe::mesa,Recipe::arete})for(unsigned seed:{0,1,2}) {
        Recipe key{family,Mode::compound,seed,0,0,1};
        Geography test(key);
        test.publish();
        auto base=test.frame.words;
        auto pair=test.tiles();
        for(unsigned owner:{0,1}) {
            auto &tile=*pair[owner];
            auto &l=tile.layout();
            check(!l.folds.empty() && l.folds.size()<l.nodes.size()/8);
            size_t nx=l.x.size();
            for(size_t z=1;z<l.z.size();++z)for(size_t x=1;x<nx;++x) {
                auto planes=[&](double a,double b) {
                    auto p=family==Recipe::arete?formations::areteSlopes(key,a,b):formations::mesaSlopes(key,a,b);
                    return Vec{std::round(p.wall*1024.)/1024.,std::round(p.skirt*1024.)/1024.,0};
                };
                auto a=planes(l.x[x-1],l.z[z-1]),d=planes(l.x[x],l.z[z]);
                for(bool left:{false,true}) {
                    auto m=left?planes(l.x[x-1],l.z[z]):planes(l.x[x],l.z[z-1]);
                    auto h=a*.25+d*.25+m*.5;
                    auto p=tile.column(std::lerp(l.x[x-1],l.x[x],left?.25:.75),
                                       std::lerp(l.z[z-1],l.z[z],left?.75:.25)).value();
                    near(p.height(),family==Recipe::arete?std::min(h.x,h.y):std::max(h.x,h.y));
                }
            }
        }
        test.visit(w,Geography::detail);
        check(test.cut(w));
        test.publish();
        check(!test.frame.rebuild && test.frame.writes.size()==3);
        Geography replay;
        replay.load(test.checkpoint());replay.publish();
        check(replay.frame.words==test.frame.words);
        auto controls=key;controls.mode=Mode::refined;
        test.select(controls);
        check(!test.edits());
        test.select(key);
        check(test.checkpoint()==replay.checkpoint());
        check(test.undo(w));test.publish();
        check(test.frame.words==base);
    }
    std::cout<<"Geography passed shape profiles, joined and single-region edits, sparse folds, packed replay and undo\n";
}
