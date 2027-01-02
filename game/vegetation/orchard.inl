// Reuse the production author, sparse field, incisions and periodic spray
// fitter. None of this changes the regional library or mutable stand.
std::vector<Word> trialField(const std::vector<Trial> &sections){
    Tree tree(oak);
    tree.leaves.clear();
    tree.limbs.clear();
    for(auto &s:sections)tree.limb(s.a,s.b,s.start,s.tip);
    return Field(tree,false,true).cuts;
}
CrownModel compose(Species kind,unsigned variation,bool bare,bool hybrid) {
    if(kind!=oak && kind!=birch && kind!=pine)throw std::invalid_argument("Unsupported crown");
    using Clock=std::chrono::steady_clock;
    auto start=Clock::now();
    auto split=[&]{
        auto now=Clock::now();
        double ms=std::chrono::duration<double,std::milli>(now-start).count();
        start=now;return ms;
    };
    CrownModel model;
    Tree tree(kind,Crown::selected,variation,hybrid);
    auto &source=model.source;
    auto &s=model.report;
    s.limbs=int(tree.limbs.size());
    s.sprays=int(tree.leaves.size());
    source.reserve(s.limbs+s.sprays);
    // Original order starts with eleven two-section root flares. Put the
    // leader first in the structural ledger. Root collars overlap its axis.
    auto append=[&](const sculpt::Limb &l,Bough::Role role,unsigned parent,double socket){
        source.push_back({l.a,l.b,l.r,l.s,socket,parent,role});
    };
    auto join=[&](Vec p,unsigned first,unsigned last) {
        double best=1.e10,at=0.;
        unsigned id=0;
        for(unsigned i=first;i<last;++i){
            auto &a=source[i];
            Vec d=a.end-a.start;
            double t=std::clamp(dot(p-a.start,d)/dot(d,d),0.,1.);
            Vec gap=p-(a.start+d*t);
            double r=dot(gap,gap);
            if(r<best){best=r;at=t;id=i+1;}
            if(r<1.e-18)break;
        }
        valid(id && best<1.e-12);
        return std::pair{id,at};
    };
    append(tree.limbs.at(22),Bough::leader,0,0.);
    unsigned leader=1;
    for(unsigned i=23;i<tree.limbs.size();++i) {
        auto &l=tree.limbs[i];
        auto [parent,at]=hybrid?std::pair{tree.links[i].parent-22,tree.links[i].at}:
            join(l.a,0,unsigned(source.size()));
        bool trunk=hybrid?tree.links[i].leader:
            parent==leader && l.r>0. && std::abs(l.r-source[leader-1].tip)<1.e-7;
        append(l,trunk?Bough::leader:l.r<=.86?Bough::twig:Bough::limb,parent,at);
        if(trunk)leader=unsigned(source.size());
    }
    for(unsigned i=0;i<22;i+=2){
        auto &l=tree.limbs[i];
        unsigned id=1;
        for(unsigned j=0;j<source.size();j++)if(source[j].role==Bough::leader && source[j].end.y>=l.a.y){id=j+1;break;}
        auto &axis=source[id-1];
        append(l,Bough::root,id,(l.a.y-axis.start.y)/(axis.end.y-axis.start.y));
        append(tree.limbs[i+1],Bough::root,unsigned(source.size()),1.);
    }
    for(auto &bud:tree.leaves) {
        auto [parent,at]=hybrid?std::pair{tree.buds[&bud-tree.leaves.data()]-22,1.}:
            join(bud.centre,0,unsigned(s.limbs));
        source.push_back({bud.centre,bud.centre+bud.radius,0,0,at,parent,Bough::spray});
    }
    if(hybrid){
        // Preserve the carved trunk, buttresses and substantial spreading
        // forks. Remove every axis assigned to the continuous packet before
        // fitting cuts or carving. The field never receives foliage here.
        tree.limbs.resize(22);
        for(unsigned i=0;i<unsigned(s.limbs);++i){
            auto &b=source[i];
            if(b.role==Bough::root){b.field=true;continue;}
            if(b.role!=Bough::leader){
                auto &p=source.at(b.parent-1);
                double width=std::lerp(p.radius,p.tip,b.socket);
                // In production even the last oak tier starts at radius
                // 4.56 on a leader ending at 1.04. Keep the original path.
                double limit=width*(p.role==Bough::leader?.88:1.);
                double scale=std::min(1.,limit/b.radius);
                b.radius*=scale;
                b.tip=std::min(b.radius*.86,b.tip*std::sqrt(scale));
                if(b.role==Bough::twig)b.tip*=.59;
            }
            b.field=b.role==Bough::leader || (b.tip>=1.92 && source[b.parent-1].field);
            if(b.field)tree.limb(b.start,b.end,b.radius,b.tip);
        }
    }
    if(bare || hybrid)tree.leaves.clear();
    model.sourceMs=split();
    auto &out=model.words;
    out.resize(sprayBase+1+types);
    out[kind]=unsigned(out.size());
    {
        Field field(tree,false,true);
        model.fieldMs=split();
        model.fieldBytes=field.distance.capacity()*sizeof(float)+field.colour.capacity()+field.cuts.capacity()*sizeof(Word);
        field.pack(out,s,false);
        model.packMs=split();
    }
    out[sprayBase+1+kind]=Word(s.halfWidth)|(Word(s.top)<<8);
    Words tiles;
    carve(tree,kind,out,tiles,true);
    model.reliefBytes=tiles.size()*sizeof(Word);
    out[barkBase]=unsigned(out.size());
    out.insert(out.end(),tiles.begin(),tiles.end());
    model.carveMs=split();
    return model;
}
Sprays arrange(Species kind,const Outline &outline) {
    if(kind!=oak && kind!=pine && kind!=birch)throw std::invalid_argument("Unsupported spray");
    Sprays result;
    std::array<LeafCounts,reed> counts{};
    bakeSprays(result.words,Fit::space,&counts,kind,&outline,&result);
    result.pruned=counts[kind].removed;
    return result;
}
