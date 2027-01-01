#include "clearing.hpp"

namespace clearing {
namespace {
enum class Air { lower,upper,exterior };
struct Boundaries {
    PanelReading sample;
    std::vector<Film> films;
    std::vector<Air> destinations;

    explicit Boundaries(const World &w) {
        auto &p=w.panel->solid();
        auto &body=p.body;
        auto &pose=body.pose();
        auto &skin=Panel::skin();
        if(!skin.matches(body)) throw std::invalid_argument("Stale panel heat layout");
        auto regions=body.field().regions;
        auto &room=w.airState.room;
        double line=w.boundary();
        double outdoorFilm=6+3*length(w.windVelocity());
        films.reserve(skin.faces().size());
        destinations.reserve(skin.faces().size());
        for(auto &[i,face]:skin.faces()) {
            // Broad faces only. Edges and mounting hardware are insulated.
            if(face.axis!=2) continue;
            auto &r=regions[i];
            auto &m=w.panel->definitions()[p.fragments[r.value.material].source];
            double resistance=(r.support.hi.z-r.support.lo.z)/(2*m.conductivity);
            double t=body.degrees(r.value), area=face.area();
            int side=face.positive?0:1;
            sample.degrees[side]+=area*t;
            sample.area[side]+=area;
            auto couple=[&](Air medium,double portion,double temp,double coefficient,double &watts) {
                if(portion<=0) return;
                double g=portion/(resistance+1./coefficient);
                films.push_back({i,g,temp});
                destinations.push_back(medium);
                watts+=g*(t-temp);
            };
            // Sample just beyond the stepped siding. Both supported sockets
            // are axis aligned and local Y points up on the vertical wall.
            auto centre=pose.point((face.bounds.lo+face.bounds.hi)*.5);
            auto normal=pose.z*(face.positive?1.:-1.);
            auto probe=centre+normal*.04;
            // The room ends at the finished floor. A partly buried strip on
            // its side of the wall cannot use outside air as a heat sink.
            if(pose.y.y==1) probe.y=std::max(probe.y,World::floorY+.001);
            if(World::indoors(probe)) {
                double indoors=face.above(World::floorY-pose.origin.y);
                double high=face.above(std::max(line,World::floorY)-pose.origin.y);
                couple(Air::lower,indoors-high,room.low.degrees,5,sample.low);
                couple(Air::upper,high,room.high.degrees,5,sample.high);
            } else couple(Air::exterior,area,w.outside(),outdoorFilm,sample.outside);
        }
        for(int i:{0,1}) sample.degrees[i]/=sample.area[i];
    }
};
}
PanelReading World::panelReading() const {
    return panel ? Boundaries(*this).sample : PanelReading{};
}
SolidOwner World::advancePanel(double dt,Environment &env,double &roomJ,double &outsideJ) const {
    Boundaries boundary(*this);
    auto next=std::make_shared<MaterialAssembly>(*panel);
    auto heat=next->exchange(next->highWater(),Panel::skin(),boundary.films,dt);
    double low=0,high=0,weather=0;
    for(size_t i=0;i<heat.size();++i) {
        switch(boundary.destinations[i]) {
        case Air::lower: low+=heat[i]; break;
        case Air::upper: high+=heat[i]; break;
        case Air::exterior: weather+=heat[i]; break;
        }
    }
    env.lowExchangeWatts+=low/dt;
    env.highExchangeWatts+=high/dt;
    roomJ=panelToRoom+low+high;
    outsideJ=panelToOutside+weather;
    if(!std::isfinite(roomJ+outsideJ)) throw std::invalid_argument("Panel heat overflow");
    return next;
}
} // namespace clearing
