#include "chamber.hpp"
#include "space_query.hpp"
#include <source_location>
#include <string>

namespace {
using namespace spatial;
using namespace formations;

void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("space read at "+std::to_string(at.line()));
}
void near(double a,double b,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<=2.e-10*std::max(1.,std::abs(b)),at);
}
Box cube(Vec lo,double side=.5) {return {lo,lo+Vec{side,side,side}};}

using C=Chamber;
enum class Cut { sealed, wedge, box };
using Survey=std::array<SpaceRegion,3>;
Survey survey(const auto &provider) {
    return {provider.space(C::room),provider.space(C::wall),provider.space(C::shaft)};
}

// Volume grows with depth in a box and with squared depth in a ramp.
// The entire channel has the same cross section over half a metre.
void verify(const Survey &s,Cut cut) {
    auto &[room,wall,shaft]=s;
    for(auto &r:s) {
        check(r.known() && r.stamp==room.stamp);
        near(r.capacity().value()+r.occupied().value(),volume(r.region));
    }
    near(room.capacity().value(),8);
    near(shaft.capacity().value(),volume(C::shaft));
    SpaceGraph graph(s);
    bool open=cut!=Cut::sealed;
    check(graph.known() && graph.components==(open?1u:2u));
    auto path=graph.path(C::inside,C::outside).value();
    check(path.connected==open);
    if(open)near(path.spill,C::sill);
    else check(path.spill==std::numeric_limits<double>::infinity());
    for(int i=-2;i<=10;++i) {
        double h=i/16.,level=C::sill+h,d=std::clamp(h,0.,.5);
        double area=cut==Cut::box?.5*d:cut==Cut::wedge?.5*d*d:0.;
        near(graph.aperture(0,1,level).value(),area);
        near(graph.aperture(2,1,level).value(),area);
        near(room.capacity(level).value(),4*std::clamp(level-C::room.lo.y,0.,2.));
        near(wall.capacity(level).value(),.5*area);
    }
    double ramp=0;
    for(auto &w:graph.walls) {
        if(w.face.normal.y<.5 || w.face.normal.z>-.5)continue;
        check(cut==Cut::wedge && w.material==unsigned(Rock::sand));
        near(length(w.face.normal-Vec{0,1,-1}*(1./std::sqrt(2.))),0.);
        ramp+=w.face.area();
    }
    near(ramp,cut==Cut::wedge?.25*std::sqrt(2.):0.);
}

void chamber(const Geology &g) {
    BasinSite site(g);
    auto rock=survey(site);
    near(rock[0].occupied().value(),8.);
    near(rock[1].occupied().value(),2.);
    check(C::prepare(site));
    auto sealed=survey(site);
    verify(sealed,Cut::sealed);
    // The other five faces must really be buried. A disconnected path
    // inside three bounded query regions alone cannot establish a seal.
    for(Vec n:{Vec{1,0,0},Vec{0,1,0},Vec{0,-1,0},Vec{0,0,1},Vec{0,0,-1}}) {
        auto face=(C::room.lo+C::room.hi)*.5+n;
        auto half=Vec{1,1,1}-Vec{std::abs(n.x),std::abs(n.y),std::abs(n.z)}*(1-Outcrop::fine);
        auto r=site.space({face-half,face+half});
        near(r.capacity().value(),4*Outcrop::fine);
        near(r.occupied().value(),4*Outcrop::fine);
    }
    auto stock=site.chips();
    auto balance=[&](const Survey &now,Cut cut) {
        verify(now,cut);
        for(unsigned k=1;k<stock.size();++k) {
            double gone=0;
            for(unsigned i=0;i<rock.size();++i)
                gone+=rock[i].occupied(k).value()-now[i].occupied(k).value();
            near(gone,site.chips()[k].volume);
            double channel=k==unsigned(Rock::sand) ? now[1].capacity().value() : 0.;
            near(site.chips()[k].volume-stock[k].volume,channel);
            near(site.chips()[k].mass-stock[k].mass,1650.*channel);
        }
    };
    check(site.carve(site.generation(),C::tool,SIZE_MAX,true));
    auto wedge=survey(site);
    check(wedge[1].stamp!=sealed[1].stamp);
    balance(wedge,Cut::wedge);
    std::array stale{wedge[0],sealed[1],wedge[2]};
    check(SpaceGraph(stale).status==SpaceStatus::invalid);
    auto saved=site.checkpoint();
    BasinRead read(site);
    auto unavailable=[&] {
        auto missing=survey(read);
        for(auto &r:missing)
            check(r.status==SpaceStatus::unavailable && !r.capacity() && !r.occupied());
        SpaceGraph graph(missing);
        check(!graph.known() && !graph.aperture(0,1) && !graph.path(C::inside,C::outside));
    };
    unavailable();
    check(!site.carve(site.generation()-1,C::tool) && site.checkpoint()==saved);
    check(site.carve(site.generation(),C::tool));
    auto box=survey(site);
    check(box[1].stamp!=wedge[1].stamp);
    balance(box,Cut::box);
    for(int i=0;i<2;++i) {
        read.admit(g,0);
        auto retained=survey(read);
        check(retained[1].stamp==wedge[1].stamp);
        read.retire(0);
        unavailable();
        verify(retained,Cut::wedge);
    }
    auto bytes=site.checkpoint();
    site=BasinSite::restore(g,bytes,true,true);
    balance(survey(site),Cut::box);
    check(bytes==site.checkpoint());
    check(site.mend(site.generation()));
    auto smaller=survey(site);
    check(smaller[1].stamp!=wedge[1].stamp);
    balance(smaller,Cut::wedge);
    // Add a separate lower channel. The pass follows the easiest route
    // while both openings contribute to the total area at high stage.
    auto low=cube(C::tool.lo-Vec{0,.75,0});
    check(site.carve(site.generation(),low));
    auto pair=survey(site);
    SpaceGraph graph(pair);
    near(graph.path(C::inside,C::outside).value().spill,low.lo.y);
    near(graph.aperture(0,1,C::sill).value(),.25);
    near(graph.aperture(1,2,C::sill+.25).value(),.25+.03125);
    near(graph.aperture(0,1).value(),.375);
    near(pair[1].capacity().value(),.1875);
    check(site.mend(site.generation()));
    balance(survey(site),Cut::wedge);
    check(site.mend(site.generation()));
    balance(survey(site),Cut::sealed);
}

void retainedSurvey(const Geology &g) {
    BasinSite site(g);
    Box unrelated=cube({-109,-9.5625,631});
    check(site.carve(site.generation(),unrelated));
    check(C::prepare(site));
    auto saved=site.checkpoint();
    check(!C::prepare(site) && site.checkpoint()==saved);
    ChamberSurvey survey;
    auto read=[&](double depth,size_t measured,double area,double wet,std::optional<Box> changed={}) {
        survey.update(site,C::sill+depth,changed);
        check(survey.measured==measured);
        auto result=survey.reading.value();
        near(result.room,8.);
        near(result.channel,.5*area);
        near(result.capacity,4.*(1.+depth));
        near(result.area,area);
        near(result.below,wet);
        check(result.path.connected==(area>0));
        if(area>0)near(result.path.spill,C::sill);
    };
    read(.25,3,0,0);
    check(site.carve(site.generation(),C::tool,SIZE_MAX,true));
    read(.25,4,.125,.03125,C::tool);
    read(.125,4,.125,.0078125);
    read(.125,4,.125,.0078125);
    check(site.carve(site.generation(),C::tool));
    read(.125,5,.25,.0625,C::tool);
    check(site.mend(site.generation()));
    read(.125,6,.125,.0078125,C::tool);
    // The last edit is remote but a skipped revision changed the wall.
    auto remote=cube(unrelated.lo+Vec{0,.5,0});
    check(site.mend(site.generation()));
    check(site.carve(site.generation(),remote));
    read(.125,9,0,0,remote);
    check(site.mend(site.generation()));
    read(.125,9,0,0,remote);
    survey.update(site,std::numeric_limits<double>::quiet_NaN());
    check(!survey.reading);
    read(.125,9,0,0);
}

// Two free cavities in one support. Their common web is one finest
// excavation step thick. Match the unsplit read to three separate reads.
void thinWeb(const Geology &g) {
    BasinSite site(g);
    constexpr double d=Outcrop::fine;
    Box a=cube({-107,-9.75,631}),b=cube(a.lo+Vec{.5+d,0,0});
    Box web{{a.hi.x,a.lo.y,a.lo.z},{b.lo.x,b.hi.y,b.hi.z}};
    Box tip=cube(web.lo+Vec{0,.25,.25},d);
    Vec p=a.lo+Vec{.25,.125,.25},q=b.lo+Vec{.25,.125,.25};
    for(auto box:{a,b})check(site.carve(site.generation(),box));
    for(int state=0;state<=2;++state) {
        if(state)check(site.carve(site.generation(),tip,SIZE_MAX,state==1));
        auto whole=site.space({a.lo,b.hi});
        SpaceGraph one(std::span{&whole,1});
        std::array parts{site.space(a),site.space(web),site.space(b)};
        SpaceGraph three(parts);
        check(one.known() && three.known() && one.components==(state?1u:2u) && one.components==three.components);
        double area=.5*state*d*d;
        near(whole.capacity().value(),.25+area*d);
        near(whole.occupied(unsigned(Rock::clay)).value(),.125*d);
        near(whole.occupied(unsigned(Rock::sand)).value(),.125*d-area*d);
        near(three.aperture(1,0).value(),area);
        near(three.aperture(1,2).value(),area);
        near(three.aperture(0,1,tip.lo.y+d*.5).value(),area*(state==1?.25:.5));
        for(auto graph:{&one,&three}) {
            auto path=graph->path(p,q).value();
            check(path.connected==bool(state));
            if(state)near(path.spill,tip.lo.y);
            else check(path.spill==std::numeric_limits<double>::infinity());
        }
    }
}

// Compare a clipped, partly buried survey cut against the transaction
// ledger. Probe the returned parts against the point owner off all faces.
void surface(const Geology &g) {
    BasinSite site(g);
    Box wedge=cube({-106,-4.5625,629}),step=cube(wedge.lo+Vec{.25,0,.125});
    Box support{wedge.lo,step.hi};
    auto before=site.space(support);
    check(site.carve(site.generation(),wedge,SIZE_MAX,true));
    check(site.carve(site.generation(),step));
    auto now=site.space(support);
    check(before.known() && now.known() && now.stamp!=before.stamp);
    near(now.capacity().value()+now.occupied().value(),volume(support));
    near(now.capacity().value()-before.capacity().value(),Strata::total(site.chips()).volume);
    for(auto rock:{Rock::sandstone,Rock::shale}) {
        unsigned id=unsigned(rock);
        check(site.chips()[id].volume>0);
        near(before.occupied(id).value()-now.occupied(id).value(),site.chips()[id].volume);
    }
    for(int i=0;i<12;++i)for(int j=0;j<8;++j)for(int k=0;k<10;++k) {
        auto p=support.lo+Vec{i+.19,j+.43,k+.67}*(1./16);
        auto expected=site.sample(p);
        int owners=0;
        for(auto &v:now.free)if(v.contains(p)) {
            check(expected==Rock::air);
            ++owners;
        }
        for(auto &v:now.solids)if(v.poly.contains(p)) {
            check(unsigned(expected)==v.material);
            ++owners;
        }
        check(owners==1);
    }
}
}

int main() {
    Geology g;
    chamber(g);
    retainedSurvey(g);
    thinWeb(g);
    surface(g);
}
