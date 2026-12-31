#pragma once
#include "records.hpp"

namespace fabric_trial {
using namespace spatial;

// A tension-only cord network with lumped masses and still-air drag.
struct Cloth {
    struct Node {
        Vec x,v{};
        double kg;
        bool pinned{};
        bool operator==(const Node &) const = default;
    };
    struct Link {size_t a,b;double rest,k;};
    std::vector<Node> nodes;
    std::vector<Link> links;
    double energy(double floor,double g=9.81) const {
        double value=0;
        for(auto &q:nodes)value+=q.kg*(g*(q.x.y-floor)+.5*dot(q.v,q.v));
        for(auto &e:links) {
            double x=std::max(0.,length(nodes.at(e.b).x-nodes.at(e.a).x)-e.rest);
            value+=.5*e.k*x*x;
        }
        return value;
    }
    struct Receipt {Vec reaction;double work,heat;};
    // Use a secant of the elastic potential so that the transferred work
    // includes slack-to-taut transitions. The fixed point is trial state.
    Receipt step(double dt,double drag,size_t index,Vec force={},double g=9.81) {
        records::valid(dt>0 && dt<=.01 && drag>=0 && index<nodes.size() &&
                       std::isfinite(g+drag+length(force)));
        for(auto &q:nodes)records::valid(q.kg>0 && (!q.pinned || q.v==Vec{}) &&
                                        std::isfinite(q.kg+length(q.x)+length(q.v)));
        for(auto &e:links)records::valid(e.a<nodes.size() && e.b<nodes.size() && e.a!=e.b &&
                                         e.rest>0 && e.k>0 && std::isfinite(e.rest+e.k));
        auto trial=nodes;
        std::vector<Vec> f(nodes.size());
        for(int pass=0;pass<48;++pass) {
            for(size_t i=0;i<nodes.size();++i)
                f[i]=Vec{0,-g*nodes[i].kg,0}-(nodes[i].v+trial[i].v)*(.5*drag);
            f[index]=f[index]+force;
            for(auto &e:links) {
                Vec a=nodes[e.b].x-nodes[e.a].x,b=trial[e.b].x-trial[e.a].x;
                double x=length(a),y=length(b);
                double u=std::max(0.,x-e.rest),v=std::max(0.,y-e.rest);
                if(!u && !v)continue;
                double engaged=u && v?1.:(v-u)/(y-x);
                Vec pull=(a+b)*(.5*e.k*(u+v)*engaged/(x+y));
                f[e.a]=f[e.a]+pull;
                f[e.b]=f[e.b]-pull;
            }
            double change=0,heat=0;
            Vec reaction{};
            for(size_t i=0;i<nodes.size();++i) {
                auto &q=nodes[i];
                if(q.pinned) {reaction=reaction-f[i];continue;}
                auto v=q.v+f[i]*(dt/q.kg);
                Vec mean=(q.v+v)*.5;
                records::valid(std::isfinite(length(v)));
                change=std::max(change,length(v-trial[i].v));
                trial[i].v=v;
                trial[i].x=q.x+mean*dt;
                heat+=drag*dot(mean,mean)*dt;
            }
            if(change<1e-10) {
                double work=dot(force,trial[index].x-nodes[index].x);
                nodes.swap(trial);
                return {reaction,work,heat};
            }
        }
        throw std::invalid_argument("Cloth step did not converge");
    }
};
}
