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
int main() {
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
    for(auto family:{Recipe::fin,Recipe::dunes,Recipe::grass,Recipe::mesa})
    for(auto mode:{Mode::aligned,Mode::coarse,Mode::refined}) {
        bool fin=family==Recipe::fin;
        if(!fin && mode==Mode::aligned)continue;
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
    std::cout<<"Nine specimens passed joined and single-region edits, packed replay and undo\n";
}
