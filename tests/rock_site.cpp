#include "../examples/rock_site.hpp"
#include <iomanip>
#include <iostream>
#include <set>
#include <source_location>

namespace {
using namespace spatial;
using spatial::examples::RockSite;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("rock site at "+std::to_string(at.line()));
}
void near(double a,double b,double tolerance=1.e-10,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<=tolerance*(1+std::abs(b)),at);
}
void rejected(const save::Bytes &data) {
    try{RockSite::restore(data);}
    catch(const std::invalid_argument &){return;}
    check(false);
}
// Paired edges alone can also describe a folded, self-intersecting shell.
// Check every open edge segment against the other planes. Coplanar
// overlap is outside this test, endpoints belong to adjoining triangles.
void crossings(const RockSite &r) {
    for(auto &face:r.surface()) {
        auto t=face.triangle;
        auto u=t.b-t.a,v=t.c-t.a,n=cross(u,v);
        for(auto &other:r.surface()) {
            auto s=other.triangle;
            Vec a=s.c;
            for(Vec b:{s.a,s.b,s.c}) {
                auto d=b-a;
                auto m=dot(n,d);
                if(std::abs(m)>1.e-9) {
                    double q=dot(n,t.a-a)/m;
                    if(q>1.e-7 && q<1.-1.e-7) {
                        auto p=a+d*q-t.a;
                        double e=dot(cross(p,v),n),g=dot(cross(u,p),n);
                        check(e<0 || g<0 || e+g>dot(n,n));
                    }
                }
                a=b;
            }
        }
    }
}
void topology(const RockSite &r) {
    using Key=std::array<double,3>;
    auto key=[](Vec p)->Key{return {p.x,p.y,p.z};};
    std::set<std::pair<Key,Key>> edges;
    std::set<Key> nodes;
    check(r.surface().size()<=RockSite::maxStone);
    check(r.scene().items.size()==r.surface().size());
    size_t i=0;
    double volume=0;
    for(auto &[t,rgb]:r.surface()) {
        auto &item=r.scene().items.at(i++);
        check(item.id==i && std::get<Triangle>(item.shape)==t && rgb==item.color);
        auto a=key(t.a),b=key(t.b),c=key(t.c);
        nodes.insert({a,b,c});
        for(auto e:{std::pair{a,b},std::pair{b,c},std::pair{c,a}})check(edges.insert(e).second);
        Vec centre=(t.a+t.b+t.c)*(1./3),normal=cross(t.b-t.a,t.c-t.a);
        check(length(normal)>.0001);
        Vec offset=normal*(1.e-5/length(normal));
        check(r.sample(centre+offset)==Rock::air && r.sample(centre-offset)==Rock::limestone);
        // Integrate column widths in x, independently of signed tetrahedra.
        volume+=centre.x*normal.x*.5;
    }
    for(auto &[a,b]:edges)check(edges.contains({b,a}));
    check(nodes.size()+r.surface().size()==edges.size()/2); // one through arch
    crossings(r);
    near(volume,r.retained().volume);
    check(r.sample({0.,2.,6.})==Rock::air && r.sample({0.,5.,6.})==Rock::limestone);
    check(r.sample({0.,6.7,6.})==Rock::air);
    check(!r.scene().first({0.,2.,-4.},{0,0,1},18.).closestKnown);
    auto roof=r.scene().first({.1,2.,6.},{0,1,0},6.);
    check(roof.closestKnown && roof.closestKnown->metres>1.5 && roof.closestKnown->metres<3);
    std::cout<<"facets "<<i<<" vertices "<<nodes.size()<<" solid_m3 "<<volume<<'\n';
}

void reconcile(const RockSite &r,const RockSite &initial) {
    auto solid=r.retained(),stock=r.stock(),base=initial.retained();
    near(solid.volume+stock.volume,base.volume);
    near(solid.mass+stock.mass,base.mass);
    near(solid.capacity+stock.capacity,base.capacity);
    near(solid.energy+stock.energy,base.energy);
    near(r.water().kg+r.tail().kg,initial.water().kg+initial.tail().kg);
    near(r.water().joules+r.tail().joules,initial.water().joules+initial.tail().joules);
    near(r.tail().kg,4000*r.tailLevel());
    check(r.sill()==(r.cut()?.5:1.));
}

void ownership() {
    RockSite r;
    auto pristine=r;
    topology(r);
    Vec p{.05,.85,.94};
    check(r.sample(p)==Rock::limestone && r.depth(p)==0);
    check(r.edit(0,true));
    topology(r);
    check(pristine.sample(p)==Rock::limestone && r.sample(p)==Rock::air && r.depth(p)>0);
    near(r.stock().volume,.25);
    near(r.stock().mass,650);
    near(r.stock().capacity,559000);
    near(r.stock().energy,6708000);
    near(r.water().kg,pristine.water().kg);
    check(r.level()<pristine.level());
    auto snap=r.checkpoint();
    check(!r.edit(0,false) && !r.edit(1,true) && r.checkpoint()==snap);
    auto damaged=snap;
    damaged.at(7)^=2;
    rejected(damaged);
    // Force a missing receipt and then a mismatched material under a
    // fresh outer checksum. A restore must reject both before publication.
    auto forge=[&](size_t offset,size_t n) {
        records::Writer w;
        w.data.assign(snap.begin(),snap.end()-4);
        std::fill_n(w.data.begin()+offset,n,0);
        records::seal(w);
        rejected(w.data);
    };
    forge(12,8);
    forge(8,4);
    auto copy=RockSite::restore(snap);
    check(copy.edit(1,false) && !copy.edit(1,false));
    reconcile(copy,pristine);
    check(copy.sample(p)==Rock::limestone && copy.revision()==2 && copy.stock().mass==0);
    check(r.revision()==1 && r.stock().mass>0);
    unsigned changed=0;
    for(unsigned i=0;i<r.surface().size();++i) {
        changed+=pristine.surface()[i].triangle!=r.surface()[i].triangle;
        check(pristine.surface()[i].triangle==copy.surface()[i].triangle);
    }
    std::cout<<"changed faces "<<changed<<" save_B "<<snap.size()<<"\n";
    check(changed>0 && changed<=6);
}

// Numerical integration over a stratified sample of the visual shoreline.
// Support comes from ray intersections with the delivered triangles.
void capacity(const RockSite &r) {
    auto wet=r.waterSurface();
    check(wet.size()<=RockSite::maxWater);
    Obstacles solid(r.scene());
    Scene water;
    for(auto &[tri,c]:wet)water.items.push_back({unsigned(water.items.size()+1),tri,c});
    Obstacles surface(water);
    constexpr int count=256;
    double sum=0,peak=0;
    for(int j=0;j<count;++j)for(int i=0;i<count;++i) {
        // Offset alternating rows to avoid all rays striking diagonals.
        Vec top{-1+2*(i+(j%2?.25:.75))/count,2,-1+4*(j+.5)/count};
        auto ground=solid.distance(top,{0,-1,0},3);
        check(ground.has_value());
        auto free=surface.distance(top,{0,-1,0},3);
        double depth=free?*ground-*free:0;
        check(depth>=-1.e-9);
        double y=2-*ground+.00001;
        Vec p{top.x,y,top.z};
        double difference=std::abs(r.depth(p)-std::max(0.,depth-.00001));
        peak=std::max(peak,difference);
        sum+=depth;
    }
    double kg=sum*8000/(count*count);
    double error=kg-(r.water().kg+r.tail().kg);
    std::cout<<"wet_integral_error_kg "<<error<<" peak_depth_error_m "<<peak<<'\n';
    check(std::abs(error)<.1 && peak<1.e-10);
}
void flow(bool high) {
    RockSite initial(high),r=initial;
    capacity(r);
    for(int i=0;i<60;++i)r.advance();
    check(r.discharge()==0 && r.level()==initial.level());
    check(r.edit(0,true));
    capacity(r);
    r.advance();
    double first=r.discharge();
    check(high?first<0:first>0);
    std::cout<<"first_m3s "<<first<<" source_m "<<r.level()<<" receiver_m "<<r.tailLevel()<<'\n';
    auto copy=RockSite::restore(r.checkpoint());
    for(int tick=1;tick<=1200;++tick) {
        if(tick==31 || tick==99)for(auto s:{&r,&copy})check(s->edit(s->revision(),tick==99));
        r.advance();
        copy.advance();
        if(tick>=31 && tick<99)check(r.discharge()==0);
        if(tick%10==0) {
            auto snap=r.checkpoint();
            check(copy.checkpoint()==snap);
            copy=RockSite::restore(snap);
        }
        reconcile(r,initial);
    }
    capacity(r);
    check(std::abs(r.discharge())<std::abs(first));
    std::cout<<"final_m3s "<<r.discharge()<<" source_m "<<r.level()<<" receiver_m "<<r.tailLevel()<<'\n';
}
}
int main() {
    std::cout<<std::setprecision(12);
    ownership();
    flow(false);
    flow(true);
}
