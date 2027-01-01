#include "contact_islands.hpp"
#include <numeric>

namespace spatial::mechanics::contacts {
namespace {
double speed(Bodies bodies,const Row &q) {
    return dot(q.normal,bodies[q.a].velocity-(q.b==wall?Vec{}:bodies[q.b].velocity));
}
void push(Bodies bodies,Row &q,double change) {
    bodies[q.a].velocity=bodies[q.a].velocity+q.normal*(change*q.inverseA);
    if(q.b!=wall) bodies[q.b].velocity=bodies[q.b].velocity-q.normal*(change*q.inverseB);
    q.impulse+=change;
}
// For a straight chain the post-impact speeds must increase by at least
// each contact's target. Subtract cumulative targets, then project onto
// nondecreasing speeds by pooling adjacent, mass-weighted blocks.
bool chain(Bodies bodies,Rows rows) {
    if(rows.size()<3) return false;
    Vec axis=rows.front().normal;
    struct Link {size_t left,right;Row *row;};
    std::vector<Link> links;
    for(auto &q:rows) {
        if(q.b==wall || length(cross(q.normal,axis))>1e-14) return false;
        if(dot(q.normal,axis)>0) links.push_back({q.b,q.a,&q});
        else links.push_back({q.a,q.b,&q});
    }
    std::sort(links.begin(),links.end(),[&](auto x,auto y){
        return dot(bodies[x.left].pose.origin,axis)<dot(bodies[y.left].pose.origin,axis);
    });
    for(size_t i=1;i<links.size();++i)
        if(links[i-1].right!=links[i].left) return false;
    struct Pool {size_t first;double mass,momentum;};
    std::vector<Pool> pools;
    std::vector<double> offsets;
    auto member=[&](size_t i) {return i?links[i-1].right:links[0].left;};
    double offset=0;
    for(size_t i=0;i<=links.size();++i) {
        auto &b=bodies[member(i)];
        if(i) offset+=links[i-1].row->minimum;
        offsets.push_back(offset);
        Pool next{i,b.mass(),b.mass()*(dot(b.velocity,axis)-offset)};
        while(!pools.empty()) {
            auto &last=pools.back();
            if(last.momentum*next.mass<=next.momentum*last.mass) break;
            next={last.first,last.mass+next.mass,last.momentum+next.momentum};
            pools.pop_back();
        }
        pools.push_back(next);
    }
    for(size_t k=0;k<pools.size();++k) {
        auto p=pools[k];
        double transferred=0;
        size_t end=k+1<pools.size()?pools[k+1].first:links.size()+1;
        for(size_t i=p.first;i<end;++i) {
            auto &b=bodies[member(i)];
            double delta=(p.momentum/p.mass+offsets[i])-dot(b.velocity,axis);
            b.velocity=b.velocity+axis*delta;
            transferred-=b.mass()*delta;
            if(i+1<end) links[i].row->impulse+=std::max(0.,transferred);
        }
    }
    return true;
}
double residual(Bodies bodies,Rows rows) {
    double worst=0;
    for(auto &q:rows) {
        double delta=speed(bodies,q)-q.minimum;
        worst=std::max(worst,q.impulse>q.released?std::abs(delta):-delta);
    }
    return worst;
}
} // namespace

std::vector<Island> partition(Bodies bodies,std::vector<Row> &rows) {
    if(rows.empty()) return {};
    std::vector<size_t> parent(bodies.size());
    std::vector<unsigned> count(bodies.size(),1);
    std::iota(parent.begin(),parent.end(),size_t{});
    auto root=[&](size_t i){
        while(parent[i]!=i) {
            parent[i]=parent[parent[i]];
            i=parent[i];
        }
        return i;
    };
    for(auto &q:rows) if(q.b!=wall) {
        auto a=root(q.a),b=root(q.b);
        if(a==b) continue;
        if(bodies[b].id<bodies[a].id) std::swap(a,b);
        parent[b]=a;
        count[a]+=count[b];
    }
    for(auto &q:rows) q.group=bodies[root(q.a)].id;
    std::stable_sort(rows.begin(),rows.end(),[&](const Row &x,const Row &y) {
        if(x.group!=y.group) return x.group<y.group;
        if(x.a!=y.a) return bodies[x.a].id<bodies[y.a].id;
        if(x.b==wall || y.b==wall) return x.b<y.b;
        return bodies[x.b].id<bodies[y.b].id;
    });
    std::vector<Island> groups;
    for(size_t i=0;i<rows.size();) {
        size_t start=i;
        bool active=false;
        do {
            // Roundoff from an earlier impulse must not reawaken a
            // touching train when an unrelated collision occurs.
            active|=rows[i].incoming<rows[i].minimum-1e-11;
            ++i;
        } while(i<rows.size() && rows[start].group==rows[i].group);
        if(active) groups.push_back({start,i,count[root(rows[start].a)]});
    }
    return groups;
}

Solution resolve(Bodies bodies,Rows rows,double e) {
    // Project impulses onto the compressive half line. A separating
    // neighbour may later carry load, but can never pull the group.
    Solution result;
    constexpr double tolerance=2e-12;
    for(auto &q:rows) {
        q.inverseA=1/bodies[q.a].mass();
        q.inverseB=q.b==wall?0:1/bodies[q.b].mass();
    }
    auto compress=[&] {
        if(chain(bodies,rows)) {
            ++result.iterations;
            records::valid(residual(bodies,rows)<=1e-10);
            return;
        }
        double relax=rows.size()>6?1.45:1.;
        for(;;) {
            if(++result.iterations>4096)
                throw std::invalid_argument("contact iteration limit");
            for(auto &q:rows) {
                double change=relax*(q.minimum-speed(bodies,q))/(q.inverseA+q.inverseB);
                push(bodies,q,std::max(q.released-q.impulse,change));
            }
            if(residual(bodies,rows)<=tolerance) break;
        }
    };
    compress();
    if(e) {
        // Return a fraction of the compression impulse. A neighbour
        // already separating on entry may now be closing. Project the
        // rebound again without returning any more stored energy.
        for(auto &q:rows) {
            push(bodies,q,e*q.impulse);
            q.released=q.impulse;
        }
        if(residual(bodies,rows)>1e-11) compress();
    }
    double absolute=0;
    for(auto &q:rows) {
        if(q.impulse>0) ++result.hits;
        double work=.5*q.impulse*(q.incoming+speed(bodies,q));
        result.loss-=work;
        absolute+=std::abs(q.impulse*q.incoming);
    }
    if(!(result.loss>=-1e-10*(1+absolute) && std::isfinite(absolute)))
        throw std::invalid_argument("contact energy gain");
    result.loss=std::max(0.,result.loss);
    return result;
}

Solution resolveGrip(Bodies bodies,Rows rows,std::span<const Body3> initial,ContactLaw law) {
    // One common witness per pair, including speculative rows across a
    // small gap. Sharing that gap in proportion to radii keeps the two
    // torques consistent with the change in orbital angular momentum.
    struct Patch {
        Vec a,b;
        double inverse,limit;
        Vec slip(std::span<const Body3> state,const Row &q) const {
            auto v=state[q.a].velocityAt(a);
            if(q.b!=wall) v=v-state[q.b].velocityAt(b);
            return v-q.normal*dot(q.normal,v);
        }
        Vec target(Vec velocity,const Row &q,double slide,bool apply=false) {
            auto desired=q.tangent-velocity*(1/inverse);
            double size=length(desired);
            if(size<=limit*q.impulse) return desired;
            // Once grip breaks, keep the kinetic bound for this step.
            // A later normal correction must not flip between cones.
            if(apply && q.impulse>0) limit=slide;
            return desired*(slide*q.impulse/size);
        }
    };
    constexpr double slipTolerance=1e-10;
    std::vector<Patch> patches;
    patches.reserve(rows.size());
    for(auto &q:rows) {
        const auto &a=bodies[q.a];
        q.inverseA=1/a.mass();
        double r=a.size.x,s=0;
        if(q.b!=wall) {
            const auto &b=bodies[q.b];
            q.inverseB=1/b.mass();
            double scale=length(a.pose.origin-b.pose.origin)/(r+b.size.x);
            r*=scale;
            s=b.size.x*scale;
        }
        // Uniform spheres have the same effective mass in both
        // tangential directions, independent of orientation.
        double k=q.inverseA+q.inverseB+r*r/a.principal().x;
        if(q.b!=wall) k+=s*s/bodies[q.b].principal().x;
        records::valid(k>0 && std::isfinite(k));
        auto &p=patches.emplace_back(Patch{q.normal*(-r),q.normal*s,k,law.grip});
        // An existing skid has only kinetic friction available to stop
        // it. A rolling contact can use the full static cone.
        if(length(p.slip(initial,q))>slipTolerance) p.limit=law.slide;
    }
    Solution result;
    for(;;) {
        if(++result.iterations>4096) throw std::invalid_argument("friction iteration limit");
        for(size_t i=0;i<rows.size();++i) {
            auto &q=rows[i];
            auto &p=patches[i];
            double change=(q.minimum-speed(bodies,q))/(q.inverseA+q.inverseB);
            push(bodies,q,std::max(-q.impulse,change));
            auto next=p.target(p.slip(bodies,q),q,law.slide,true);
            auto impulse=next-q.tangent;
            q.tangent=next;
            auto &a=bodies[q.a];
            a.velocity=a.velocity+impulse*q.inverseA;
            a.spinMomentum=a.spinMomentum+cross(p.a,impulse);
            if(q.b!=wall) {
                auto &b=bodies[q.b];
                b.velocity=b.velocity-impulse*q.inverseB;
                b.spinMomentum=b.spinMomentum-cross(p.b,impulse);
            }
        }
        // A later row can change both the normal load and slip on a
        // previous contact. Require both projections to agree at exit.
        double error=residual(bodies,rows);
        for(size_t i=0;i<rows.size();++i) {
            auto &q=rows[i];
            auto &p=patches[i];
            auto wanted=p.target(p.slip(bodies,q),q,law.slide);
            error=std::max(error,length(wanted-q.tangent)*p.inverse);
        }
        if(error<=2e-12) break;
    }
    for(size_t i=0;i<rows.size();++i) {
        auto &q=rows[i];
        if(q.impulse<=0) continue;
        ++result.hits;
        auto slip=patches[i].slip(bodies,q);
        double v=length(slip),loss=-dot(slip,q.tangent);
        records::valid(std::isfinite(v+loss) && loss>=-1e-10*(1+length(q.tangent)));
        result.maxSlip=std::max(result.maxSlip,v);
        result.sliding+=v>slipTolerance;
        result.loss+=std::max(0.,loss);
    }
    return result;
}
} // namespace spatial::mechanics::contacts
