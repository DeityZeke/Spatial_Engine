#include "rigid_body.hpp"
#include <numbers>
#include <source_location>
#include <string>

using namespace spatial;
using namespace spatial::mechanics;
namespace {
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok) throw std::runtime_error("M3b impact oracle line "+std::to_string(line.line()));
}

// Fixtures specify the bodies at a common impact instant. Find every touching
// pair by direct distance, independent of the sweep and its selected axis.
using State=std::vector<Body3>;
struct Constraint {
    std::array<Vec,5> normal{};
    double speed(const State &s) const {
        double v=0;
        for(size_t i=0;i<s.size();++i) v+=dot(normal[i],s[i].velocity);
        return v;
    }
};
struct Answer {
    State post;
    unsigned hits{};
};
Answer project(const State &pre) {
    check(pre.size()<=5);
    std::vector<Constraint> rows;
    for(size_t i=0;i<pre.size();++i) for(size_t j=0;j<i;++j) {
        Vec d=pre[i].pose.origin-pre[j].pose.origin;
        double gap=length(d)-pre[i].size.x-pre[j].size.x;
        check(gap>=-1e-12);
        if(gap>1e-12) continue;
        Constraint row;
        row.normal[i]=d*(1/length(d));
        row.normal[j]=row.normal[i]*(-1);
        rows.push_back(row);
    }
    check(rows.size()<=6);
    // Exhaust all subsets of load-bearing contacts. For each subset solve
    // J M^-1 J^T p = -J v directly. Only compressive impulses and
    // admissible final speeds at every contact form a solution.
    for(unsigned mask=0;mask<(1u<<rows.size());++mask) {
        std::vector<Constraint> active;
        for(size_t i=0;i<rows.size();++i) if(mask&(1u<<i)) active.push_back(rows[i]);
        const size_t n=active.size();
        double a[6][7]{};
        for(size_t i=0;i<n;++i) {
            for(size_t j=0;j<n;++j) for(size_t b=0;b<pre.size();++b)
                a[i][j]+=dot(active[i].normal[b],active[j].normal[b])/pre[b].mass();
            a[i][n]=-active[i].speed(pre);
        }
        for(size_t i=0;i<n;++i) {
            // Both fixtures have independent contact rows, hence SPD minors.
            double pivot=a[i][i];
            check(pivot>1e-12);
            for(size_t k=i;k<=n;++k) a[i][k]/=pivot;
            for(size_t j=0;j<n;++j) if(i!=j) {
                double f=a[j][i];
                for(size_t k=i;k<=n;++k) a[j][k]-=f*a[i][k];
            }
        }
        State post=pre;
        bool feasible=true;
        for(size_t i=0;i<n;++i) {
            const double impulse=a[i][n];
            if(impulse<=1e-11) {feasible=false;break;}
            for(size_t b=0;b<pre.size();++b)
                post[b].velocity=post[b].velocity+active[i].normal[b]*(impulse/pre[b].mass());
        }
        if(!feasible) continue;
        for(auto &row:rows) if(row.speed(post)<-1e-11) feasible=false;
        if(feasible) return {post,unsigned(n)};
    }
    throw std::runtime_error("no feasible active set in impact fixture");
}
void exercise(const State &pre,double lead,unsigned hits) {
    constexpr double tail=1./60;
    constexpr Vec g{1,-3,2};
    for(double e:{0.,.45,1.}) {
        auto expected=project(pre);
        check(expected.hits==hits);
        for(size_t i=0;i<pre.size();++i) {
            auto &v=expected.post[i].velocity;
            v=v+(v-pre[i].velocity)*e;
        }
        expected=project(expected.post);
        State start=pre;
        for(auto &b:start) {
            b.pose.origin=b.pose.origin-(b.velocity-g*(.5*lead))*lead;
            b.velocity=b.velocity-g*lead;
        }
        State reordered;
        for(auto it=start.rbegin();it!=start.rend();++it)
            reordered.push_back(Body3::restore(it->checkpoint()));
        auto result=sweepBalls(start,lead+tail,g,{e});
        check(result.islands==1 && result.hits==hits);
        Vec linear{},angular{};
        double loss=0;
        for(size_t i=0;i<start.size();++i) {
            const auto &in=pre[i],&out=expected.post[i];
            auto &actual=start[i];
            check(actual.id==in.id && actual.spinMomentum==in.spinMomentum);
            check(length(actual.velocity-out.velocity-g*tail)<1e-8);
            check(length(actual.pose.origin-in.pose.origin-(out.velocity+g*(.5*tail))*tail)<1e-8);
            // Remove uniform acceleration to audit across just the impulse.
            auto velocity=actual.velocity-g*tail;
            auto change=(velocity-in.velocity)*in.mass();
            linear=linear+change;
            angular=angular+cross(in.pose.origin,change);
            loss+=.5*in.mass()*(dot(in.velocity,in.velocity)-dot(velocity,velocity));
        }
        check(length(linear)<1e-8 && length(angular)<1e-8);
        check(loss>=-1e-8 && std::abs(loss-result.lossJ)<1e-8);
        for(auto method:{PairSearch::exhaustive,PairSearch::adaptive,PairSearch::hierarchy}) {
            auto trial=reordered;
            sweepBalls(trial,lead+tail,g,{e},method);
            for(size_t i=0;i<start.size();++i)
                check(start[i].checkpoint()==trial[start.size()-1-i].checkpoint());
        }
    }
}
}
int main() {
    constexpr std::array<Vec,4> corners={Vec{1,1,1},{1,-1,-1},{-1,1,-1},{-1,-1,1}};
    auto axes=Rigid::rotation({2,3,-1},.72);
    auto ball=[](unsigned id,Vec p,Vec v) {
        return Body3{id,1,Solid::ball,{.5,0,0},(1+.08*id)*6/std::numbers::pi,{p},v,{.1,-.3,.2}};
    };
    State tetrahedron,branches{ball(5,{},{})};
    for(unsigned i=0;i<4;++i) {
        Vec n=axes.direction(corners[i])*(1/std::sqrt(3.));
        tetrahedron.push_back(ball(i+1,n*std::sqrt(3./8),n*(-2)));
        // A blow reaches the stationary and slowly receding branches.
        // The rapidly separating fourth branch should receive no impulse.
        constexpr double speed[]={-2,0,.05,3};
        branches.push_back(ball(i+1,n,n*speed[i]));
    }
    exercise(tetrahedron,.125,6);
    exercise(branches,0,3);
}
