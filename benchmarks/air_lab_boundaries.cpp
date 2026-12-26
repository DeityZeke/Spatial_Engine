#include "draft_site.hpp"
#include <charconv>
#include <iomanip>
#include <iostream>
#include <string_view>

using namespace clearing;
namespace {
using records::valid;
using Model=std::string_view;
constexpr Model variants[]{"control","series","experimental","original","advect","noHeatMix","noInterior","noExterior"};
constexpr double dt=AirField::dt;
constexpr Vec up{0,1,0},east{1,0,0};
Box moveBox(Box b,Vec shift) {return {b.lo+shift,b.hi+shift};}

// The same 26 panels and charge as Air Lab preset 6. Translate the
// apparatus by whole metres to preserve the original half-metre phase.
struct Fixture {
    AirField stock;
    Vec offset;
    Burner fire;
    Scene scene;
    BoundaryHeat step;
    double seed;
    Fixture(int w,bool warm):offset{w*.5-3,0,w*.5-3},seed(warm?1e6:0) {
        DraftSite site(true,Style::grid,LabModels::all);
        site.arrange(6);
        fire=site.fire();
        fire.position=fire.position+offset;
        fire.on=!warm;
        stock=std::move(site.air);
        unsigned id=0,count=0;
        for(auto &s:stock.sheets) {
            ++id;
            if(!s.shape) continue;
            ++count;
            s.shape=moveBox(*s.shape,offset);
            gridBox(scene,*s.shape,id,0);
            auto pose=s.owner.solid().body.pose();
            pose.origin=pose.origin+offset;
            auto def=s.owner.definitions().front();
            def.initial+=seed/26/(def.density*def.specificHeat/16);
            MaterialAssembly m(SolidGeometry::boxes,s.owner.highWater(),pose,{def},AirField::ambient);
            m.layers(2,1./128);
            s.owner=std::move(m);
        }
        valid(count==26);
        step.cuts[0]={0,moveBox({{2,0,3},{2.01,1,4}},offset)};
        step.cuts[1]={1,moveBox({{3,3,3},{4,3.01,4}},offset)};
        step.cuts[2]={1,moveBox({{3,4,3},{4,4.01,4}},offset)};
    }
};

// Experimental has no explicit mixing. All 12 cut tiles lie in the
// fine, eager panel neighbourhood. Reconstruct transfer from the old
// donor energy density and the signed volume actually moved this step.
struct Donors {
    struct Face { Vec p; double low,high; };
    Face faces[3][4];
    void sample(const SharedAir &field,const BoundaryHeat &meter) {
        for(int i=0;i<3;++i) {
            auto &cut=meter.cuts[i];
            Vec n=cut.axis?up:east;
            int k=0;
            for(double a:{.25,.75}) for(double z:{.25,.75}) {
                Vec p=cut.bounds.lo+(cut.axis?Vec{a,0,z}:Vec{0,a,z});
                faces[i][k++]={p,field.at(p-n*.25).joules/.125,field.at(p+n*.25).joules/.125};
            }
        }
    }
    void report(const SharedAir &field,BoundaryHeat &meter) const {
        meter=meter.fresh();
        for(int i=0;i<3;++i) for(auto &f:faces[i]) {
            auto &cut=meter.cuts[i];
            double q=field.flux(f.p,cut.axis)*dt;
            cut.add(q,q*(q>0?f.low:f.high),0);
        }
    }
};

struct Accumulator {
    double top{},side{},externalMix{};
    std::array<double,3> carried{},mixed{};
    int topOpen{},sidesOpen{};
    void record(const BoundaryHeat &b) {
        top+=b.top.total();
        side+=b.other.total();
        externalMix+=b.top.mixed+b.other.mixed;
        for(int i=0;i<3;++i) {
            carried[i]+=b.cuts[i].carried;
            mixed[i]+=b.cuts[i].mixed;
        }
    }
};
void run(Model model,int w,int h,int halo,bool warm) {
    bool experimental=model=="experimental",control=model=="control";
    valid(w>=6 && h>=6 && w%2==0 && h%2==0 && w<=48 && h<=48);
    valid(std::ranges::find(variants,model)!=std::end(variants));
    valid(experimental?(halo>=0 && halo<=8):halo==1);
    Fixture f(w,warm);
    auto &step=f.step;
    auto panels=IndependentAir::panels(w,h,f.scene);
    auto walls=bindPanels(f.stock,{},panels);
    valid(std::abs(walls.stored()-f.seed)<.001);
    Box world{{},{double(w),double(h),double(w)}};
    std::optional<AirField> baseline;
    std::optional<CombustionAir> gas;
    IndependentAir series(w,h);
    auto policy=IndependentAir::series();
    policy.panels=panels;
    if(model=="original") policy.mixing=IndependentAir::Mixing::original;
    if(model=="advect") policy.mixing=IndependentAir::Mixing::advectionOnly;
    policy.mixInteriorHeat=model!="noHeatMix" && model!="noInterior";
    policy.mixExteriorHeat=model!="noHeatMix" && model!="noExterior";
    if(control) {
        baseline.emplace(w,h);
        std::vector<std::optional<Box>> layout;
        for(auto &s:f.stock.sheets) layout.push_back(s.shape);
        baseline->layout(layout);
        for(size_t i=0;i<layout.size();++i) if(layout[i])
            baseline->sheets[i].owner=f.stock.sheets[i].owner;
        baseline->fires.push_back(f.fire);
    } else if(experimental) {
        gas.emplace(w,h,world,SharedAir::Resolution::fine,false,CombustionAir::Execution::equivalent,8,
                    ThermalFlow::maxRegionTiles,ThermalFlow::Solver::separable,CombustionAir::Coverage::dense,
                    TransportOptions{.retainInputs=true,.localShelter=true,.halo=halo?double(halo):1.,.extended=!halo});
        gas->light(f.fire.position,.5,WoodRack::rates[2]/3600,WoodRack::charge(0));
        gas->enable(0,!warm);
    } else series.burners().push_back(f.fire);
    auto read=[&](Vec p) {
        if(control) return baseline->at(p);
        if(!gas) return series.at(p);
        auto v=gas->air().at(p);
        return FieldReading{AirField::ambient+v.joules/150,gas->oxygen(p),v.smoke/.125,1};
    };
    Accumulator total;
    Gas out;
    Box support{};
    for(int t=1;t<=(warm?6000:4000);++t) {
        if(control) {
            baseline->step(false,nullptr,&step);
            out=baseline->exported;
        } else if(gas) {
            Donors donors;
            donors.sample(gas->air(),step);
            auto work=gas->advance(0,panels,&walls);
            donors.report(gas->air(),step);
            valid(work.air.planned==0);
            step.top.advected=work.air.topJ;
            step.other.advected=work.air.exported.joules-work.air.topJ;
            out=out+Gas{0,work.air.exported.joules,0,work.air.exported.smoke};
            support=gas->air().pressureSupport(f.fire.position).value();
            total.topOpen+=support.hi.y==h;
            total.sidesOpen+=(support.lo.x==0)+(support.lo.z==0)+(support.hi.x==w)+(support.hi.z==w);
        } else {
            series.step(policy,nullptr,nullptr,&step,&walls);
            out=series.exports();
        }
        total.record(step);
        if(t!=20 && t!=100 && t%400) continue;
        auto &burner=control?baseline->fires.front():gas?gas->sources().front().burner:series.burners().front();
        auto use=WoodRack{}.spent(burner);
        double wall=walls.stored();
        Gas air;
        if(control) {
            wall=0;
            for(auto &s:baseline->sheets) wall+=s.owner.budget().stored;
            air=baseline->inventory();
            air.joules-=wall;
        } else if(gas) {
            auto v=gas->air().inventory();
            air={0,v.joules,0,v.smoke};
        } else air=series.inventory();
        double residual=air.joules+wall+out.joules-use.airJ-f.seed;
        valid(std::abs(residual)<.001 && std::abs(air.smoke+out.smoke-1000*use.sootKg)<1e-8);
        valid(std::abs(total.top+total.side-out.joules)<.001);
        // Exact for constant leaf values. All boundaries are on the .5 m lattice.
        double near=0;
        if(gas) near=gas->air().inventory(moveBox({{},{6,6,6}},f.offset)).joules;
        else for(double x=.25;x<6;x+=.5) for(double y=.25;y<6;y+=.5) for(double z=.25;z<6;z+=.5) {
            auto v=read(f.offset+Vec{x,y,z});
            near+=(v.degrees-AirField::ambient)*v.density*150;
        }
        if(w==6 && h==6) valid(std::abs(air.joules-near)<.001);
        auto local=read(f.fire.position);
        std::cout<<model<<','<<w<<','<<h<<',';
        if(gas) std::cout<<halo;
        std::cout<<','<<f.seed<<','<<t*dt<<','<<use.fuelKg*1000<<','<<use.airJ<<','<<local.oxygen<<','<<local.degrees;
        for(Vec p:{Vec{3.25,4.25,3.25},Vec{3.25,5.75,3.25},Vec{1.25,4.25,3.25}})
            std::cout<<','<<read(p+f.offset).degrees;
        for(int i=0;i<3;++i) {
            auto &c=step.cuts[i];
            std::cout<<','<<c.forward/dt<<','<<c.backward/dt<<','<<total.carried[i]<<','<<total.mixed[i];
        }
        std::cout<<','<<air.smoke<<','<<out.smoke<<','<<wall<<','<<near<<','<<air.joules-near<<','<<out.joules<<','<<residual;
        std::cout<<','<<total.top<<','<<total.side<<','<<total.externalMix;
        if(gas) {
            auto a=support.lo,b=support.hi;
            std::cout<<','<<a.x<<','<<b.x<<','<<a.z<<','<<b.z<<','<<b.y<<','<<double(total.topOpen)/t<<','<<total.sidesOpen/(4.*t);
        } else std::cout<<",,,,,,,";
        std::cout<<std::endl;
    }
}
}
int main(int argc,char **argv) try {
    bool suite=argc==2 && Model(argv[1])=="--suite";
    if(!suite && argc!=6) {
        std::cerr<<"air_lab_boundaries --suite | model width height halo(0=full) seed(0|1)\n";
        return 2;
    }
    std::cout<<"model,width_m,height_m,halo_m,seed_J,seconds,burned_g,input_J,source_O2,source_C,mouth_C,above_C,side_C";
    for(auto p:{"intake","shaft","outlet"})
        std::cout<<','<<p<<"_forward_m3_s,"<<p<<"_back_m3_s,"<<p<<"_carried_J,"<<p<<"_mixed_J";
    std::cout<<",gas_soot_g,export_soot_g,panels_J,near_J,far_J,export_J,residual_J,top_J,sides_J,external_mix_J,"
              "xmin_m,xmax_m,zmin_m,zmax_m,ymax_m,top_open_fraction,side_open_fraction\n"<<std::setprecision(12);
    if(suite) {
        for(Model model:variants) {
            for(int edge:{6,12}) for(bool warm:{false,true}) run(model,edge,edge,1,warm);
            if(model=="experimental" || model=="series" || model=="advect" || model=="control") {
                for(int edge:{12,24,48}) {
                    run(model,edge,6,1,false);
                    if(model=="control" && edge>AirField::maxHeight) continue;
                    run(model,6,edge,1,false);
                    if(edge>12) run(model,edge,edge,1,false);
                }
            }
        }
        for(int halo:{0,2,3,4}) {
            run("experimental",12,12,halo,false);
            if(halo<=2) run("experimental",12,12,halo,true);
        }
        return 0;
    }
    valid(std::string_view(argv[5])=="0" || std::string_view(argv[5])=="1");
    auto number=[](Model s) {
        int value{};
        auto end=s.data()+s.size();
        auto result=std::from_chars(s.data(),end,value);
        valid(result.ec==std::errc{} && result.ptr==end);
        return value;
    };
    run(argv[1],number(argv[2]),number(argv[3]),number(argv[4]),argv[5][0]=='1');
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
