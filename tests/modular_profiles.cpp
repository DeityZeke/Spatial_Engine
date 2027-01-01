#include "voxel_modular.hpp"
#include "voxel_profiles.hpp"
#include "authored_scene.hpp"
#include <bit>
#include <cstdlib>
#include <climits>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <source_location>
#include <set>

// Profile ordinary allocations in this single-threaded executable only.
namespace requests {
bool enabled{};
size_t count{},bytes{};
void start() {count=bytes=0;enabled=true;}
}
void *operator new(std::size_t n) {
    if(requests::enabled){++requests::count;requests::bytes+=n;}
    if(auto p=std::malloc(n?n:1))return p;
    throw std::bad_alloc();
}
void *operator new[](std::size_t n) {return ::operator new(n);}
void operator delete(void *p) noexcept {std::free(p);}
void operator delete(void *p,std::size_t) noexcept {std::free(p);}
void operator delete[](void *p) noexcept {std::free(p);}
void operator delete[](void *p,std::size_t) noexcept {std::free(p);}

namespace {
using namespace voxel;
using Scene=clearing::shared::AuthoredScene;
using Clock=std::chrono::steady_clock;
constexpr double pi=std::numbers::pi;
#define VOXEL_PREVIEW_HEADLESS
#include "voxel_preview.inl"

void check(bool ok,std::source_location where=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Modular profile check at line "+std::to_string(where.line()));
}
void close(double a,double b,double epsilon=1e-5,std::source_location where=std::source_location::current()) {
    if(std::abs(a-b)>epsilon)std::cerr<<a<<" versus "<<b<<"\n";
    check(std::abs(a-b)<=epsilon,where);
}
struct Point {double x,y;};
struct Polygon {
    std::vector<Point> q;
    double area{};
    int sides{};
    explicit Polygon(int d) {
        // Independent whole-outline reference. Integrate four oriented
        // polygon sectors and intersect their boundary segments directly.
        double r=d*.5;
        if(d<=3) {
            for(int i=0;i<=4;++i)q.push_back({r*std::sin(i*pi/8),r*std::cos(i*pi/8)});
            sides=16;
        } else {
            auto p=DiskRuns::choose(d);
            double a=p.a(),b=p.b,c=p.c;
            q={{0,r},{a,r},{a+2*b,r-b},{a+2*b+c,r-b-c},{r,a},{r,0}};
            sides=4+8*(b!=0)+4*(c!=0);
            if(d==10)check(a==1 && b==1 && c==1);
        }
        for(size_t i=1;i<q.size();++i) {
            auto [x,y]=q[i-1];auto [u,v]=q[i];
            check(u>=x-1.e-9 && y>=v-1.e-9);
            area+=2*(u*y-v*x);
            if(i>1) {
                auto [p,z]=q[i-2];
                check((x-p)*(v-y)-(y-z)*(u-x)<=1.e-9);
            }
        }
    }
    double radius(double a,double b) const {
        double answer=1.e9;
        for(size_t i=1;i<q.size();++i) {
            auto [x,y]=q[i-1];auto [u,v]=q[i];
            double projection=(y-v)*std::abs(a)+(u-x)*std::abs(b);
            if(projection>0)answer=std::min(answer,(y*u-x*v)/projection);
        }
        return answer;
    }
};
double volume(const Object &obj) {
    double total=0;
    obj.each([&](Key,unsigned word){total+=Scene::fraction(word);});
    return total;
}
Object stamp(Key size,const auto &brush) {
    Object obj;
    for(int z=0;z<size[2];++z)for(int y=0;y<size[1];++y)for(int x=0;x<size[0];++x) {
        if(auto w=brush(Key{x,y,z}))obj.put({x-size[0]/2,y-1,z-size[2]/2},w);
    }
    return obj;
}
void templates() {
    for(unsigned s=15;s<spatial::cellShapeCount;++s)for(unsigned t=0;t<24;++t) {
        auto w=19u|(s<<12)|(t<<20);
        double v=0;
        for(auto &f:hull(w)) {
            auto &p=f.vertices;
            for(auto point:p)for(int axis=0;axis<3;++axis)check(std::abs(point[axis])<.500001);
            for(size_t i=2;i<p.size();++i)v+=dot(p[0],cross(p[i-1],p[i]))/6;
        }
        check(v>0 && v<=1);
        close(v,Scene::fraction(w),1.e-6);
        if(s==15)close(v,.75);
        if(s==16)close(v,2*std::sin(pi/8));
        if(s==19)close(v,1./6);
        if(s==20)close(v,.25);
    }
}
// Compare both directions of each side intersection. Two convex caps
// coincide iff each contains the other's vertices. Deliberate exposed
// walls face empty cells. Include joins across negative chunk boundaries.
unsigned joins(const Object &obj) {
    unsigned count=0;
    obj.each([&](Key p,unsigned w){
        for(int a=0;a<3;++a) {
            auto other=p;++other[a];
            unsigned adjacent=obj.at(other);
            if(!adjacent)continue;
            ++count;
            if(!((adjacent|w)&0xff000))continue;
            auto match=[&](unsigned one,unsigned two,int side) {
                for(auto &face:hull(one))if(face.side==side)for(auto v:face.vertices) {
                    constexpr Vec unit[]={{1,0,0},{0,1,0},{0,0,1}};
                    v=v-unit[a]*(side%2?1:-1);
                    for(auto &f:hull(two))
                        check(dot(f.normal,v-f.vertices.front())<1.e-6);
                }
            };
            match(w,adjacent,2*a+1);match(adjacent,w,2*a);
        }
    });
    return count;
}
void forms() {
    for(int d=2;d<=256;++d) {
        ModularBrush brush(Modular::solid,{d,1,d},0,1,19);
        double area=0;
        for(int x=0;x<d;++x)for(int z=0;z<d;++z) {
            unsigned w=brush({x,0,z});
            if(w)area+=Scene::fraction(w);
        }
        close(area,Polygon(d).area);
        if(d>=8) {
            ModularBrush tube(Modular::tube,{d,1,d},0,2,19);
            double wall=0;
            for(int x=0;x<d;++x)for(int z=0;z<d;++z)
                if(auto w=tube({x,0,z}))wall+=Scene::fraction(w);
            close(wall,area-Polygon(d-4).area);
        }
    }
    // All supported tube widths leave enough room that a cell can
    // never contain both partial boundaries. Test the support gap
    // along the three facet directions of every quadrant.
    auto support=[](DiskRuns p) {
        double a=p.a(),r=p.diameter*.5;
        return std::array<double,3>{r,(a+2*r)/std::sqrt(5.),(a+p.b+r)/std::sqrt(2.)};
    };
    std::array<std::array<double,3>,257> bounds{};
    for(int d=4;d<=256;++d) {
        bounds[d]=support(DiskRuns::choose(d));
        for(int inner=4+d%2;inner<=d-4;inner+=2)
            for(int k=0;k<3;++k)check(bounds[d][k]-bounds[inner][k]>=std::sqrt(2.)-1.e-10);
    }
    auto run=[](Modular form,Key local,int wall,double expected) {
        unsigned orientations=0;
        for(int a=-3;a<=3;++a)for(int b=-3;b<=3;++b)if(a && b && std::abs(a)!=std::abs(b)) {
            Key dims{};
            dims[std::abs(a)-1]=local[0];
            dims[std::abs(b)-1]=local[1];
            dims[5-std::abs(a)-std::abs(b)]=local[2];
            unsigned t=clearing::inspection::oriented(0,a,b)>>20;
            auto m=stamp(dims,ModularBrush(form,dims,t,wall,19));
            close(volume(m),expected);
            check(joins(m)>0);
            check(decodeAsset(encode(m)).chunks==m.chunks);
            ++orientations;
        }
        check(orientations==24);
    };
    run(Modular::solid,{2,6,2},2,Polygon(2).area*6);
    run(Modular::solid,{3,6,3},2,Polygon(3).area*6);
    run(Modular::tube,{15,3,15},2,(Polygon(15).area-Polygon(11).area)*3);
    run(Modular::arch,{26,13,3},2,(Polygon(26).area-Polygon(22).area)*1.5);
    run(Modular::grip,{13,26,3},2,(Polygon(26).area-Polygon(22).area)*1.5);
    for(int d:{4,5,8,12,13}) {
        int k=std::round(d*(1-std::sqrt(.5)));
        run(Modular::knob,{d,d,d},2,d*d*d-6*k*k*(d-k));
        // Integrate square width (d-2t) minus four corner triangles
        // of leg max(k-t,0) over the tapered height.
        for(int w=1;w<d/2;++w) {
            int h=w==1?1:d;
            double f=std::max(k-w,0);
            double integral=(h-w)*(d*d-2*k*k)+w*d*d-2*d*w*w+4.*w*w*w/3-2.*(k*k*k-f*f*f)/3;
            run(w==1?Modular::rim:Modular::taper,{d,h,d},w,integral);
        }
    }
    auto reject=[](Modular m,Key size,int wall=2,unsigned rotation=0) {
        try{ModularBrush bad(m,size,rotation,wall,1);}
        catch(const std::invalid_argument &){return;}
        check(false);
    };
    reject(Modular::solid,{1,1,1});reject(Modular::tube,{8,1,8},1);
    reject(Modular::tube,{8,1,8},3);reject(Modular::knob,{4,5,4});
    reject(Modular::rim,{8,2,8});reject(Modular::taper,{8,1,8},2);
    reject(Modular::arch,{10,4,3});reject(Modular::grip,{4,10,3});
    reject(Modular::solid,{256,3,256});reject(Modular::solid,{3,1,3},2,24);
    reject(Modular::tube,{10,3,10},INT_MAX);
}

struct Radial {
    double mean{},peak{},jump{},inward{},outward{};
    int runs{},backsteps{},count{};
    double first{},last{};
    Vec firstNormal{},previous{};
    void turn(Vec n) {
        if(dot(n,previous)<.99999) {
            ++runs;
            backsteps+=previous.x*n.z-previous.z*n.x< -1.e-5;
        }
        previous=n;
    }
    void sample(double radius,double target,Vec normal) {
        if(!count){first=radius;firstNormal=previous=normal;}
        else jump=std::max(jump,std::abs(radius-last));
        last=radius;
        turn(normal);
        inward=std::max(inward,target-radius);
        outward=std::max(outward,radius-target);
        double error=std::abs(radius-target);
        mean+=error;
        peak=std::max(peak,error);
        ++count;
    }
    void finish() {
        turn(firstNormal);
        jump=std::max(jump,std::abs(first-last));
        mean/=count;
    }
};
constexpr int rays=2048;
const auto &directions() {
    static const auto table=[]{
        std::array<Vec,rays> result;
        for(int i=0;i<rays;++i) {
            auto a=2*pi*(i+.37)/rays;
            result[i]={std::cos(a),0,std::sin(a)};
        }
        return result;
    }();
    return table;
}
struct Probe {
    Vec centre;
    Scene::Instance item;
    double radius;
    explicit Probe(int d):centre{(d%2)*.5/128.,-.5/128.,(d%2)*.5/128.},radius(d*.5) {
        double lo=-(d/2)/128.,hi=lo+d/128.;
        item={1,0,0,{},{Vec{lo,-1./128,lo},Vec{hi,0,hi}}};
    }
    Scene::Hit trace(const Object &obj,Vec dir,bool inner=false) const {
        auto h=Scene::probe(item,obj,{},inner?centre:centre+dir*((radius+3)/128.),
                            inner?dir:dir*(-1.),2.);
        check(bool(h));
        return *h;
    }
    Radial measure(const Object &obj,int d,bool inside,bool modular) const {
        Radial r;
        Polygon p(d);
        for(auto dir:directions()) {
            auto hit=trace(obj,dir,inside);
            double dist=inside?128*hit.distance:radius+3-128*hit.distance;
            if(modular)close(dist,p.radius(dir.x,dir.z));
            auto [x,y,z]=hit.cell;
            auto at=centre*128.+dir*dist-Vec{x+.5,y+.5,z+.5};
            Vec normal{};
            double error=1.e9;
            for(auto &f:hull(hit.word)) {
                if(dot(f.normal,dir)*(inside?-1:1)<1.e-5)continue;
                auto gap=std::abs(dot(at-f.vertices.front(),f.normal));
                if(gap<error){error=gap;normal=f.normal;}
            }
            check(error<1.e-5);
            r.sample(dist,d*.5,normal);
        }
        r.finish();
        if(modular) {
            check(r.runs==p.sides && r.backsteps==0);
            check(r.jump<.09);
        }
        return r;
    }
};
struct Trial {
    double median,p95;
    size_t calls,bytes;
};
Trial measure(int n,auto fn) {
    std::vector<double> elapsed;
    size_t calls=0,bytes=0;
    fn();
    for(int i=0;i<n;++i) {
        requests::start();
        auto start=Clock::now();
        fn();
        auto stop=Clock::now();
        requests::enabled=false;
        elapsed.push_back(std::chrono::duration<double,std::micro>(stop-start).count());
        calls+=requests::count;bytes+=requests::bytes;
    }
    std::sort(elapsed.begin(),elapsed.end());
    return {elapsed[n/2],elapsed[(95*n-1)/100],calls/n,bytes/n};
}
enum class Strategy { cube,fit,runs };
Object section(int d,bool tube,Strategy method) {
    Key size{d,1,d};
    if(method==Strategy::cube)return stamp(size,[&](Key p) {
        int x=2*p[0]+1-d,z=2*p[2]+1-d;
        int l=x*x+z*z;
        return l<=d*d && (!tube || l>=(d-4)*(d-4))?19u:0u;
    });
    return method==Strategy::runs?stamp(size,ModularBrush(tube?Modular::tube:Modular::solid,size,0,2,19)):
                                  stamp(size,FittedBrush(tube?Profile::tube:Profile::solid,size,0,2,19));
}
// A player's nearest corner straddles the diagonal support. The outside
// case still overlaps the broad bounds, so the clipped cells must decide.
void outlines(bool report) {
    if(report)std::cout<<"diameter,circle,perimeter,inward,outward,pair_us,pair_p95_us,volume_us,volume_p95_us\n";
    for(int d:{2,3,4,8,10,16,26,52,128}) {
        Probe p(d);
        Polygon poly(d);
        Scene scene;
        scene.instances.push_back(p.item);
        auto &obj=scene.definitions.emplace_back().object;
        obj=section(d,false,Strategy::runs);
        auto stats=p.measure(obj,d,false,true);
        double diag=std::sqrt(.5);
        double at=poly.radius(diag,diag);
        auto walker=[&](double radius) {
            double offset=.25+diag*radius/128.;
            return p.centre+Vec{offset,1,offset};
        };
        auto contact=[&] {
            check(scene.blocks(walker(at-.1)));
            check(!scene.blocks(walker(at+.1)));
        };
        contact();
        if(!report)continue;
        double perimeter=0;
        for(size_t i=1;i<poly.q.size();++i)
            perimeter+=4*std::hypot(poly.q[i].x-poly.q[i-1].x,poly.q[i].y-poly.q[i-1].y);
        auto pair=measure(101,contact);
        auto occupied=measure(101,[&]{close(volume(obj),poly.area);});
        std::cout<<d<<','<<pi*d<<','<<perimeter<<','<<stats.inward<<','<<stats.outward<<','
                 <<pair.median<<','<<pair.p95<<','<<occupied.median<<','<<occupied.p95<<'\n';
    }
}
// Compare the actual knob against the old ellipsoid mask and a stack
// of fitted disks. Even layer widths preserve one centre across courses.
void knobs(bool report) {
    if(report)std::cout<<"diameter,method,templates,cells,volume,sphere,mean_error,max_error,mvx_B\n";
    for(int d:{2,6,18}) {
        double r=.5*d;
        Key dims{d,d,d};
        auto knob=stamp(dims,ModularBrush(Modular::knob,dims,0,1,10));
        auto ball=stamp(dims,[&](Key p){
            double x=p[0]+.5-r,y=p[1]+.5-r,z=p[2]+.5-r;
            return x*x+y*y+z*z<=r*r?10u:0u;
        });
        Object layers;
        for(int y=0;y<d;++y) {
            double h=y+.5-r;
            int width=2*int(std::round(std::sqrt(r*r-h*h)));
            section(width,false,Strategy::fit).each([&](Key p,unsigned w){
                p[1]=y-1;
                layers.put(p,(w&~4095u)|10u);
            });
        }
        Probe probe(d);
        probe.centre.y=(r-1)/128.;
        probe.item.bounds.hi.y=(d-1)/128.;
        auto measureForm=[&](const Object &obj,const char *label,bool native) {
            std::set<unsigned> shapes;
            obj.each([&](Key,unsigned w){shapes.insert((w>>12)&255);});
            double mean=0,peak=0;
            int trim=std::max(1,int(std::round(d*(1-std::sqrt(.5)))));
            for(int i=0;i<rays;++i) {
                double y=1-2*(i+.5)/rays,h=std::sqrt(1-y*y);
                double a=(i+.37)*pi*(3-std::sqrt(5.));
                Vec dir{h*std::cos(a),y,h*std::sin(a)};
                double radius=r+3-128*probe.trace(obj,dir).distance;
                if(native) {
                    // Intersect independent full-size axial and diagonal planes.
                    double u=std::abs(dir.x),v=std::abs(y),w=std::abs(dir.z);
                    close(radius,std::min(r/std::max({u,v,w}),(d-trim)/std::max({u+v,u+w,v+w})));
                }
                double error=std::abs(r-radius);
                peak=std::max(peak,error);
                mean+=error;
            }
            if(native && d==2)check(obj.cells==8 && shapes.size()==1);
            if(report)std::cout<<d<<','<<label<<','<<shapes.size()<<','<<obj.cells<<','<<volume(obj)
                <<','<<4*pi*r*r*r/3<<','<<mean/rays<<','<<peak<<','<<encode(obj).size()<<'\n';
        };
        measureForm(knob,"knob",true);
        measureForm(layers,"fitted_layers",false);
        measureForm(ball,"ellipsoid",false);
    }
}
void compare(int d,bool tube,Strategy method,bool report) {
    bool modular=method==Strategy::runs;
    auto make=[&]{return section(d,tube,method);};
    auto obj=make();
    auto data=encode(obj);
    check(decodeAsset(data).chunks==obj.chunks);
    auto area=volume(obj);
    std::set<unsigned> ids,variants;
    obj.each([&](Key,unsigned w){ids.insert((w>>12)&255);variants.insert(w>>12);});
    auto probe=Probe(d);
    auto outer=probe.measure(obj,d,false,modular);
    Radial inner;
    if(tube)inner=probe.measure(obj,d-4,true,modular);
    if(modular) {
        close(area,Polygon(d).area-(tube?Polygon(d-4).area:0));
        check(joins(obj)>0);
        if(d==2)check(obj.cells==4 && ids.size()==1);
        if(d==3)check(obj.cells==9 && ids.size()==3);
    }
    auto hit=probe.trace(obj,directions()[321]);
    auto skin=boundary(obj);
    Stroke delta{{hit.cell,hit.word,0}};
    auto edit=[&] {
        editBoundary(obj,skin,delta,false);
        check(!obj.at(hit.cell));
        editBoundary(obj,skin,delta,true);
    };
    edit();
    check(encode(obj)==data);
    auto reference=boundary(obj);
    check(reference.size()==skin.size());
    for(size_t i=0;i<skin.size();++i)
        check(skin[i].cell==reference[i].cell && skin[i].face==reference[i].face);
    if(!report)return;
    constexpr int n=31;
    auto author=measure(n,[&]{check(make().cells==obj.cells);});
    auto preview=measure(n,[&]{check(boundary(obj).size()==skin.size());});
    auto timed=measure(n,edit);
    auto query=measure(n,[&]{
        double sum=0;
        for(auto dir:directions())sum+=probe.trace(obj,dir).distance;
        check(sum>0);
    });
    std::cout<<d<<','<<(tube?"tube":"disk")<<','<<(modular?"runs":method==Strategy::cube?"cube":"fit")<<','
             <<ids.size()<<','<<variants.size()<<','<<obj.cells<<','<<area<<','<<skin.size()<<','
             <<obj.chunks.size()*sizeof(Block)<<','<<data.size()<<','
             <<outer.runs<<','<<outer.backsteps<<','<<outer.mean<<','<<outer.peak<<','<<outer.jump<<','
             <<inner.runs<<','<<inner.backsteps<<','<<inner.mean<<','<<inner.peak<<','<<inner.jump<<','
             <<author.median<<','<<author.p95<<','<<author.calls<<','<<author.bytes<<','
             <<preview.median<<','<<preview.p95<<','<<timed.median<<','<<timed.p95<<','
             <<query.median/rays<<','<<query.p95/rays<<"\n";
}

// Parameterized control. Retain one quadrant of an inscribed regular
// polygon and mirror the query into its frame. Only central radial
// queries are comparable. There is no editing or asset path for this
// control, and no hidden conversion of the measured MVX objects.
void parameterized(bool report) {
    if(report)std::cout<<"diameter,facets,area_cells,mean_error,max_error,normal_bytes,radial_p50_us,radial_p95_us\n";
    for(int d:{2,3,10,26,52,128})for(int n:{8,16,32,64}) {
        double r=.5*d,offset=r*std::cos(pi/n);
        std::vector<Point> normals;
        for(int i=0;i<n/4;++i)normals.push_back({std::cos((2*i+1)*pi/n),std::sin((2*i+1)*pi/n)});
        auto radial=[&](Vec v){
            double longest=0;
            for(auto p:normals)longest=std::max(longest,p.x*std::abs(v.x)+p.y*std::abs(v.z));
            return offset/longest;
        };
        double sum=0,peak=0;
        for(auto dir:directions()) {
            double error=r-radial(dir);
            check(error>=-1.e-9 && error<=r-offset+1.e-9);
            sum+=error;
            peak=std::max(peak,error);
        }
        if(!report)continue;
        auto cost=measure(31,[&]{
            double total=0;
            for(auto dir:directions())total+=radial(dir);
            close(total,r*rays-sum,1.e-7);
        });
        std::cout<<d<<','<<n<<','<<n*.5*r*r*std::sin(2*pi/n)<<','<<sum/rays<<','<<peak<<','
                 <<normals.size()*sizeof(Point)<<','<<cost.median/rays<<','<<cost.p95/rays<<"\n";
    }
}

// Direct orthographic top caps of the preview hulls. All line widths
// below are diagram annotations and have no effect on measured volume.
void diagram() {
    std::cout<<R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1080 864" width="1080" height="864" font-family="Segoe UI,sans-serif" fill="#172d38">
<rect width="1080" height="864" fill="#f5f4ef"/>
<text x="42" y="47" font-size="28" font-weight="bold">Shared sections</text>
<text x="42" y="77" font-size="18">Native cells on the upper face. Each disk fills its own frame.</text>
<path d="M42 440H1038" stroke="#a4b4ad"/>
<text x="42" y="482" font-size="26" font-weight="bold">The same tube, three ways</text>
<text x="42" y="511" font-size="18">26 cells across, two-cell wall setting. Pale lines mark individual pieces.</text>
)"<<std::fixed<<std::setprecision(3);
    auto pane=[](int column,bool tube,int d,Strategy method,std::string_view label) {
        auto obj=section(d,tube,method);
        double scale=256./d;
        int top=tube?538:106,left=52+360*column;
        std::cout<<"<g stroke=\"#f5f4ef\" stroke-width=\""<<(tube?.4:1.8)<<"\" stroke-linejoin=\"round\">\n";
        obj.each([&](Key p,unsigned w) {
            auto id=(w>>12)&255;
            auto colour=tube?"#136967":id==0?"#2b756e":id==17 || id==15?"#da8d2b":
                        id==7?"#864d3a":"#284e72";
            for(auto &face:hull(w))if(face.side==3) {
                std::cout<<"<polygon fill=\""<<colour<<"\" points=\"";
                for(auto v:face.vertices)
                    std::cout<<left+scale*(p[0]+d/2+.5+v.x)<<','<<top+scale*(p[2]+d/2+.5+v.z)<<' ';
                std::cout<<"\"/>\n";
            }
        });
        std::cout<<"</g>\n<text x=\""<<left+128<<"\" y=\""<<top+295
                 <<"\" font-size=\"19\" text-anchor=\"middle\">"<<label<<"</text>\n";
    };
    pane(0,false,2,Strategy::runs,"2 x 2   /   Four quarters");
    pane(1,false,3,Strategy::runs,"3 x 3   /   Side, corner, core");
    pane(2,false,10,Strategy::runs,"10 x 10   /   Repeated slopes");
    pane(0,true,26,Strategy::cube,"Centre-selected cubes");
    pane(1,true,26,Strategy::fit,"C3i fitted cells");
    pane(2,true,26,Strategy::runs,"G1a compatible runs");
    std::cout<<"</svg>\n";
}
}
int main(int argc,char **argv) try {
    templates();forms();
    if(argc==2 && std::string_view(argv[1])=="--diagram"){diagram();return 0;}
    bool lengths=argc==2 && std::string_view(argv[1])=="--outlines";
    outlines(lengths);
    if(lengths)return 0;
    bool spheres=argc==2 && std::string_view(argv[1])=="--knobs";
    knobs(spheres);
    if(spheres)return 0;
    bool controls=argc==2 && std::string_view(argv[1])=="--controls";
    parameterized(controls);
    if(controls)return 0;
    bool report=argc==2 && std::string_view(argv[1])=="--profile";
    if(report)std::cout<<std::setprecision(8)
        <<"diameter,form,method,unique_templates,oriented_variants,placements,area_cells,preview_faces,"
          "chunk_B,mvx_B,outer_runs,outer_reversals,outer_mean,outer_max,outer_jump,"
          "inner_runs,inner_reversals,inner_mean,inner_max,inner_jump,author_p50_us,author_p95_us,"
          "author_requests,author_B,preview_p50_us,preview_p95_us,edit_undo_p50_us,edit_undo_p95_us,"
          "ray_p50_us,ray_p95_us\n";
    for(int d:{2,3,4,5,7,8,10,16,25,26,32,47,52,64,128})
        for(auto method:{Strategy::runs,Strategy::fit,Strategy::cube}) {
            compare(d,false,method,report);
            if(d==8 || d==25 || d==26 || d==64 || d==128)compare(d,true,method,report);
        }
    if(!report)std::cout<<"Modular disk, tube, arch, grip, rim, taper, knob, joins and radial probes passed.\n";
} catch(const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
