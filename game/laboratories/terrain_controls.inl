// Controlled local frames using the original survey owners, keyed by Trial.
// Geological edits are applied through the coupled owners wherever water is present.
namespace survey {
struct Arch {
    examples::RockSite rock;
    explicit Arch(bool primed):rock(primed){}
    bool key(int){return rock.edit(rock.revision(),!rock.cut());}
    void advance(unsigned){rock.advance();}
    Values sample() const {
        return {rock.water().kg,rock.tail().kg,rock.sill(),rock.level(),rock.tailLevel(),
                rock.discharge(),rock.stock().mass,double(rock.revision())};
    }
};

struct River {
    Geology ground;
    TerrainWater stream{ground,reach::site};
    bool dam{},secondary{},lowered{};
    River(){
        valid(stream.transfer(0,19000));
        for(unsigned i=0;i<10;++i)stream.advance();
        valid(earth(reach::Plan::channel,false));
    }
    bool earth(reach::Plan task,bool returning) {
        return stream.editBatch(ground,ground.revision(),reach::work(ground,task,returning),returning);
    }
    bool key(int k) {
        if(k=='V'){
            if(!stream.edit(ground,ground.revision(),reach::sill,lowered))return false;
            lowered=!lowered;
        }else if(k=='B'){
            if(!earth(reach::Plan::barrier,!dam))return false;
            dam=!dam;
        }else{
            if(secondary || !earth(reach::Plan::bypass,false))return false;
            secondary=true;
        }
        return true;
    }
    void advance(unsigned){if(stream.active())stream.advance();}
    Values sample() const {
        auto b=stream.balance();
        return {b.source,b.receiver,b.flight,b.overflow,b.netOutM3s,double(dam),
                double(secondary),double(lowered)};
    }
};

struct Chamber {
    using Owner=formations::ChamberWater;
    using Hall=formations::Chamber;
    formations::BasinSite site{Geology{}};
    Owner flow;
    int opening{};
    double stock{};
    Chamber(){
        valid(Hall::prepare(site));
        flow=Owner::create(site).value();
        valid(flow.pump(0,5000));
        stock=Strata::total(site.chips()).mass;
    }
    bool key(int k) {
        if(opening && opening!=k)return false;
        if(!flow.edit(site,Hall::tool,k=='V',opening!=0))return false;
        opening=opening?0:k;
        return true;
    }
    void advance(unsigned){flow.advance();}
    Values sample() const {
        auto &p=flow.state();
        return {p.pools[0].kg,p.pools[1].kg,p.reserve.kg,p.displaced,
                flow.opening().area(),flow.discharge(),Strata::total(site.chips()).mass-stock,double(opening=='V')};
    }
};

struct Tarns {
    formations::Landscape land{Geology{}};
    formations::Lakes lakes{land};
    bool key(int k) {
        if(k=='V')return lakes.pump(0,100000);
        return lakes.state().cuts?lakes.restoreCut(land):lakes.cut(land);
    }
    void advance(unsigned){lakes.advance();}
    Values sample() const {
        auto &s=lakes.state();
        return {s.pools[0].kg*.001,s.pools[1].kg*.001,lakes.sill(),lakes.discharge(),
                lakes.stock().volume,s.pools[2].kg*.001,s.reserve.kg*.001};
    }
};

struct Fork {
    formations::Landscape land{Geology{},true,true};
    formations::DryFork site{land,true};
    bool key(int k) {
        if(k=='X')return site.bank(land,site.delta()->cut());
        if(k=='V')site.toggleBranch();
        if(k=='G')site.toggleGate();
        if(k=='F' || k=='R') {
            if(site.state().feed==(k=='F'?1:-1))site.stop();
            else return site.release(k=='R');
        }
        return true;
    }
    void advance(unsigned){site.advance();}
    Values sample() const {
        auto &s=site.state();
        return {site.stored()*.001,s.side.kg*.001,s.flux,s.supply.kg*.001,
                double(s.closed),double(s.branch),site.delta()->soil(),double(s.feed)};
    }
};

struct Hollow {
    using Sheet=formations::Watershed;
    Sheet river{formations::Landscape(Geology(4000,384,3701,3701,true),true,true),
                Sheet::Layout::regions,Sheet::Frontier::retained};
    bool cut{};
    double across{};
    bool key(int k) {
        if(k=='F'){river.feeding=!river.feeding;return true;}
        // The whole trench and its soil are one operation. Discard all
        // changes if a vertex is inadmissible under the current wet load.
        auto next=river;
        if(river.trench.empty())return false;
        if(cut){
            for(auto i=river.trench.rbegin();i!=river.trench.rend();++i)
                if(!next.change(*i,4))return false;
        }else for(int v:river.trench)if(!next.change(v,-4))return false;
        river=std::move(next);
        cut=!cut;
        return true;
    }
    void advance(unsigned){
        for(int step=0;step<5;++step){
            for(int i=0;i<6;++i)river.advance();
            across+=river.last.acrossKg*.001;
        }
    }
    Values sample() const {
        auto &p=river.outlets.at(0);
        return {river.reserve(),across,double(river.wetCount()),double(river.resident()),
                double(p.sink),p.level/16.,double(cut),double(river.feeding)};
    }
};

struct Summit {
    formations::CrownWater water{formations::Landscape(Geology(4000,384,3701,3701,true),
            true,true,formations::Landscape::Recipe::wild),3701};
    double spill=water.spill().value();
    bool key(int k) {
        if(k=='F'){water.feeding=!water.feeding;return true;}
        if(!(k=='X'?water.cut(!water.excavated()):water.barrier(!water.placed())))return false;
        spill=water.spill().value();
        return true;
    }
    void advance(unsigned){for(int i=0;i<6;++i)water.advance();}
    Values sample() const {
        return {water.reserve(),water.gross(),spill,water.stock().volume,double(water.wetCount()),
                double(water.wetPages()),double(water.steps()),double(water.feeding)};
    }
};

struct Roof {
    Geology ground;
    TerrainAir air{ground,terrain_air_site::bounds};
    bool open{};
    Roof(){air.setWind(terrain_air_site::wind);}
    bool key(int k) {
        if(k=='R'){air.setWind(air.wind()*-1.);return true;}
        auto [x,y,z]=terrain_air_site::cut;
        if(!(open?ground.replace(x,y,z):ground.dig(x,y,z)))return false;
        valid(air.sync(ground));
        open=!open;
        return true;
    }
    void advance(unsigned){air.advance();}
    Values sample() const {
        using namespace terrain_air_site;
        return {air.flux(1,vent),air.driving().z,length(air.velocity(inside).value()),
                length(air.velocity(outside).value()),double(open),double(ground.revision())};
    }
};

struct Passage {
    using Gas=formations::GalleryAir;
    Gas air{Geology(4000,384,3701,3701,true)};
    Passage(){air.wind(6);}
    bool key(int k) {
        if(k=='F')return air.release();
        if(k=='R')air.wind(-air.wind());
        else {
            auto p=k=='B'?Gas::south:Gas::shaft;
            air.seal(p,!air.sealed(p));
        }
        return true;
    }
    void advance(unsigned){air.advance();}
    Values sample() const {
        return {air.inventory().smoke,air.exported().smoke,air.flux(Gas::north),air.flux(Gas::south),
                air.flux(Gas::shaft),double(air.sealed(Gas::south)),double(air.sealed(Gas::shaft)),air.wind()};
    }
};
} // namespace survey
