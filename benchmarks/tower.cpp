#include "basin_site.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace spatial;
using formations::BasinSite;
using Recipe=BasinSite::Recipe;
namespace author=formations::basin_detail;
using Clock=std::chrono::steady_clock;

void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("tower check failed at line "+std::to_string(at.line()));
}
Vec world(Vec p){return p+Vec{-96,0,672};}

// Find the foot in the continuous authoring curves before chart sampling.
// Reject any track where a different formation obscures this intersection.
Vec foot(double x) {
    constexpr author::Knob tower{13,-24,2.3,12,.21};
    auto gap=[&](double z){
        auto [wall,skirt]=tower.slopes(x,z);
        return wall-skirt;
    };
    double lo=-28,hi=-25;
    check(gap(lo)<0 && gap(hi)>0);
    for(int i=0;i<48;++i) {
        auto mid=(lo+hi)*.5;
        if(gap(mid)<0)lo=mid;else hi=mid;
    }
    double y=author::wash(x,hi)+tower.slopes(x,hi).skirt;
    check(std::abs(gap(hi))<1.e-9 && std::abs(author::relief(x,hi,false).ground-y)<=.5/1024);
    return {x,y,hi};
}

struct Comparison {
    double squared[2]{},peak[2]{},bias[2]{},variation[2]{},previous[2]{};
    unsigned n=0,better=0,worse=0;
    double worstLoss=0,worstX=0,worstZ=0;
    void add(Vec p,double old,double next,bool track=false) {
        const double errors[]{old,next};
        for(int i:{0,1}) {
            auto e=errors[i];
            bias[i]+=e;
            squared[i]+=e*e;
            peak[i]=std::max(peak[i],std::abs(e));
            if(track && n)variation[i]+=std::abs(e-previous[i]);
            previous[i]=e;
        }
        ++n;
        double loss=std::abs(next)-std::abs(old);
        better+=loss<-.001;
        worse+=loss>.001;
        if(loss>worstLoss){worstLoss=loss;worstX=p.x;worstZ=p.z;}
    }
    void write(const char *region,const char *axis) const {
        std::cout<<region<<','<<axis<<','<<n;
        for(int i:{0,1})
            std::cout<<','<<bias[i]/n<<','<<std::sqrt(squared[i]/n)<<','<<peak[i]<<','<<variation[i];
        std::cout<<','<<better<<','<<worse<<','<<worstLoss<<','<<worstX<<','<<worstZ<<'\n';
    }
};

double vertical(const Strata &s,Vec p,bool roof=false) {
    auto w=world(p);
    auto c=s.column(w.x,w.z).value();
    check(c.roof()==roof);
    double y=roof?c.soffit:c.ground;
    double start=roof?-8.:30.,sign=roof?1.:-1.;
    auto hit=s.first({w.x,start,w.z},{0,sign,0},50).value();
    check(hit.face.part==(roof?Strata::ceiling:Strata::floor));
    check(std::abs(start+sign*hit.metres-y)<1.e-9);
    return y-p.y;
}
double horizontal(const Strata &s,Vec p) {
    auto start=world({p.x,p.y,-29});
    double z=start.z+s.first(start,{0,0,1},6).value().metres;
    check(std::abs(s.column(start.x,z).value().ground-p.y)<1.e-9);
    return z-world(p).z;
}
void printProfiles(const Strata &old,const Strata &next) {
    std::cout<<"region,axis,n,fitted_bias_m,fitted_rms_m,fitted_peak_m,fitted_variation_m,"
               "joined_bias_m,joined_rms_m,joined_peak_m,joined_variation_m,better_gt_mm,worse_gt_mm,"
               "worst_increase_m,at_x_m,at_z_m\n";
    for(int half:{0,1}) {
        Comparison height,advance;
        for(int i=0;i<256;++i) {
            Vec p=foot(12.5+1.25*(half+(i+.5)/256));
            for(int j=0;j<128;++j) {
                double z=std::lerp(-29.,p.z,j/128.);
                check(author::relief(p.x,z,false).ground<p.y);
            }
            height.add(p,vertical(old,p),vertical(next,p),true);
            advance.add(p,horizontal(old,p),horizontal(next,p),true);
        }
        height.write(half?"east":"west","y");
        advance.write(half?"east":"west","z");
    }
    auto grid=[&](const char *name,int x,int z,int width,int depth,bool control,bool roof=false) {
        Comparison region;
        for(int j=0;j<depth*32;++j)for(int i=0;i<width*32;++i) {
            Vec p{x+(i+.5)/32,0,z+(j+.5)/32};
            auto k=author::relief(p.x,p.z,false);
            p.y=roof?k.soffit:k.ground;
            auto a=vertical(old,p,roof),b=vertical(next,p,roof);
            if(control)check(a==b);
            region.add(p,a,b);
        }
        region.write(name,"y");
    };
    grid("footprint",9,-29,8,9,false);
    grid("front",12,-28,4,3,false);
    grid("warp",28,-26,3,4,true);
    grid("roof",-1,-8,2,3,true,true);
}

// Independent signed integral over oriented output triangles. Clip each
// against the horizontal bed and integrate positive thickness above it.
// Downward faces remove the space below each vault from the upper solid.
double above(Triangle t,double level) {
    std::array<Vec,4> poly;
    unsigned n=0;
    auto a=t.c;
    for(auto b:{t.a,t.b,t.c}) {
        if((a.y>level)!=(b.y>level))poly[n++]=a+(b-a)*((level-a.y)/(b.y-a.y));
        if(b.y>level)poly[n++]=b;
        a=b;
    }
    double sum=0;
    for(unsigned i=2;i<n;++i) {
        auto p=poly[0],q=poly[i-1],r=poly[i];
        sum+=cross(q-p,r-p).y*(p.y+q.y+r.y-3*level)/6;
    }
    return sum;
}
using Volumes=std::array<double,Strata::Ledger{}.size()>;
Volumes measure(const Strata &s) {
    auto &l=s.layout();
    check(!l.dipX && !l.dipZ && l.beds.front().base==l.bottom);
    std::vector<long double> integral(l.beds.size()+1);
    double area=0;
    for(auto &face:s.surface()) {
        auto t=face.triangle;
        area+=cross(t.b-t.a,t.c-t.a).y*.5;
        for(size_t i=0;i<l.beds.size();++i)integral[i]+=above(t,l.beds[i].base);
    }
    check(std::abs(area-128*64)<1.e-7);
    Volumes result{};
    for(size_t i=0;i<l.beds.size();++i)
        result[unsigned(l.beds[i].rock)]+=double(integral[i]-integral[i+1]);
    return result;
}
unsigned target(const Strata &s) {
    auto aim=world({13.5,30,-27});
    auto k=s.first(aim,{0,-1,0},50).value().knot;
    auto &l=s.layout();
    check(l.stationX(k)==aim.x && l.z[k/l.x.size()]==aim.z);
    return k;
}
void ledger(BasinSite &site,Recipe recipe) {
    auto &s=site.regions[0];
    auto before=measure(s);
    auto full=s.retained(),afterBore=site.retained(0);
    auto k=target(s);
    check(!site.protectedKnot(0,k) && s.dig(s.revision(),k,Strata::floor));
    auto after=measure(s);
    auto cut=s.retained(),stock=s.stock();
    check(Strata::total(stock).volume>0 && s.replace(s.revision()));
    check(measure(s)==before);
    for(unsigned i=1;i<before.size();++i) {
        double error=std::max(std::abs(full[i].volume-before[i]),std::abs(cut[i].volume-after[i]));
        double residual=before[i]-after[i]-stock[i].volume;
        check(error<1.e-7 && std::abs(residual)<1.e-7);
        if(!before[i])continue;
        std::cout<<unsigned(recipe)<<','<<Geology::name(Rock(i))<<','<<before[i]<<','<<afterBore[i].volume
                 <<','<<after[i]<<','<<stock[i].volume<<','<<stock[i].mass<<','<<error<<','<<residual<<'\n';
    }
}

double medianUs(auto fn,int batch=1) {
    std::array<double,9> runs;
    fn();
    for(auto &u:runs) {
        auto start=Clock::now();
        for(int i=0;i<batch;++i)fn();
        u=std::chrono::duration<double,std::micro>(Clock::now()-start).count()/batch;
    }
    std::sort(runs.begin(),runs.end());
    return runs[runs.size()/2];
}
void costs(const Geology &g,Recipe recipe,bool reverse) {
    BasinSite site(g,recipe);
    auto &s=site.regions[0];
    auto bytes=s.storageBytes()+site.regions[1].storageBytes();
    auto faces=s.surface().size();
    auto build=medianUs([&]{
        BasinSite fresh(g,recipe);
        check(fresh.regions[0].storageBytes()==s.storageBytes());
    });
    auto surface=medianUs([&]{check(s.surface().size()==faces);});
    auto retained=medianUs([&]{check(Strata::total(site.retained(0)).volume>0);});
    std::array<Vec,512> points,roof;
    for(size_t i=0;i<points.size();++i) {
        points[i]=world(foot(12.5+2.5*(i+.5)/points.size()));
        roof[i]=world({-1.+(i%32+.5)/16,-8,-8.+(i/32+.5)*3/16});
    }
    auto rate=[&](auto query) {
        double sum=0;
        auto elapsed=medianUs([&]{
            for(size_t i=0;i<points.size();++i)sum+=query(i);
        },4);
        check(std::isfinite(sum) && sum!=0);
        return elapsed/points.size();
    };
    auto columns=rate([&](size_t i){auto p=points[i];return s.column(p.x,p.z).value().ground;});
    auto down=rate([&](size_t i){auto p=points[i];p.y=30;return s.first(p,{0,-1,0},50).value().metres;});
    auto along=rate([&](size_t i){auto p=points[i];p.z=672-29;return s.first(p,{0,0,1},6).value().metres;});
    auto ceiling=rate([&](size_t i){return s.first(roof[i],{0,1,0},50).value().metres;});
    auto k=target(s);
    auto cycle=medianUs([&]{
        check(s.dig(s.revision(),k,Strata::floor) && s.replace(s.revision()));
    },32);
    BasinSite edited(g,recipe);
    auto &region=edited.regions[0];
    check(region.dig(region.revision(),k,Strata::floor));
    auto saved=edited.checkpoint();
    auto replay=medianUs([&]{check(BasinSite::restore(g,saved,true).checkpoint()==saved);});
    std::cout<<(reverse?"reverse":"forward")<<','<<unsigned(recipe)<<','<<s.layout().folds.size()
             <<','<<faces<<','<<bytes<<','<<saved.size()<<','<<build<<','<<surface<<','<<retained
             <<','<<columns<<','<<down<<','<<along<<','<<ceiling<<','<<cycle<<','<<replay<<'\n';
}
} // namespace

int main(int argc,char **argv) {
    Geology g;
    std::cout<<std::setprecision(15);
    std::array modes{Recipe::fitted,Recipe::joined};
    if(argc==1) {
        BasinSite old(g,modes[0]),next(g,modes[1]);
        printProfiles(old.regions[0],next.regions[0]);
        return 0;
    }
    check(argc==2);
    std::string_view arg=argv[1];
    if(arg=="--ledger") {
        std::cout<<"recipe,rock,initial_A_m3,post_bore_A_m3,after_dig_A_m3,stock_m3,stock_kg,max_error_m3,residual_m3\n";
        for(auto r:modes) {
            BasinSite site(g,r);
            ledger(site,r);
        }
        return 0;
    }
    check(arg=="--cost" || arg=="--reverse");
    bool reverse=arg=="--reverse";
    if(reverse)std::reverse(modes.begin(),modes.end());
    std::cout<<"order,recipe,folds,faces_A,providers_B,save_B,build_us,surface_A_us,retained_A_us,"
               "column_us,down_us,along_us,roof_up_us,dig_replace_us,reload_check_us\n";
    for(auto r:modes)costs(g,r,reverse);
}
