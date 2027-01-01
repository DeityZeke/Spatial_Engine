#include "space_flow.hpp"
#include "basin.hpp"

namespace spatial {
namespace {
void requireFlow(bool ok) {
    if(!ok)throw std::invalid_argument("invalid two-pool water state");
}
} // namespace

std::optional<SpaceFlow> SpaceFlow::make(std::span<const SpaceFace> faces) {
    SpaceFlow result;
    size_t work=4'194'304;
    for(auto &face:faces) {
        const auto &v=face.vertices;
        const auto n=face.normal;
        if(v.size()<3 || v.size()>256 || work<v.size()*v.size() ||
           !(std::abs(n.y)<=1.e-12 && std::abs(length(n)-1.)<=1.e-12))return {};
        work-=v.size()*v.size();
        const auto horizontal=cross(Vec{0,1,0},n);
        std::vector<double> heights;
        double scale=1.;
        for(auto p:v) {
            if(!std::isfinite(length(p)))return {};
            scale=std::max(scale,length(p));
            heights.push_back(p.y);
        }
        const double epsilon=16*std::numeric_limits<double>::epsilon()*scale;
        for(size_t i=0;i<v.size();++i) {
            Vec edge=v[(i+1)%v.size()]-v[i];
            if(std::abs(dot(n,v[i]-v[0]))>epsilon)return {};
            Vec inward=cross(n,edge);
            double tolerance=epsilon*length(edge);
            for(auto p:v)if(dot(p-v[i],inward)<-tolerance)return {};
        }
        std::sort(heights.begin(),heights.end());
        auto last=std::unique(heights.begin(),heights.end());
        // Between two successive vertex heights the horizontal slice has
        // linearly varying width. Project edge endpoints once per band.
        double area=0.;
        for(auto cut=heights.begin()+1;cut!=last;++cut) {
            double lo=cut[-1],hi=*cut;
            double width0=0.,width1=0.;
            int count=0;
            Vec a=v.back();
            for(auto b:v) {
                if(std::min(a.y,b.y)<=lo && std::max(a.y,b.y)>=hi) {
                    double x0=dot(horizontal,a-v[0]),x1=dot(horizontal,b-v[0]);
                    auto x=[&](double y){return std::lerp(x0,x1,(y-a.y)/(b.y-a.y));};
                    width0=x(lo)-width0;
                    width1=x(hi)-width1;
                    ++count;
                }
                a=b;
            }
            if(count!=2 || result.bands.size()>=65536)return {};
            auto &band=result.bands.emplace_back(lo,hi,std::abs(width0),std::abs(width1));
            area+=band.area(hi);
        }
        if(!(area>0 && std::isfinite(area) && std::abs(face.area()-area)<=1.e-8*area))return {};
    }
    std::sort(result.bands.begin(),result.bands.end(),[](const Band &a,const Band &b){
        return a.bottom<b.bottom;
    });
    return result;
}

double SpaceFlow::Band::width(double y) const {
    return std::lerp(width0,width1,(y-bottom)/(top-bottom));
}
double SpaceFlow::Band::area(double y) const {
    if(y<=bottom)return 0;
    y=std::min(y,top);
    return .5*(y-bottom)*(width0+width(y));
}

double SpaceFlow::area(double y) const {
    requireFlow(!std::isnan(y));
    double total=0.;
    for(auto &band:bands) {
        if(band.bottom>=y)break;
        total+=band.area(y);
    }
    return total;
}

// Integrate horizontal strips weighted by sqrt(local head / head).
// Below both free surfaces this weight is constant. Above the lower
// surface integrate the two linear width basis functions analytically.
// Factoring by endpoint speeds avoids subtracting near-equal powers
// when an opening is thin compared with the source depth.
double SpaceFlow::Band::equivalent(double high,double low,double head) const {
    double wet=area(low);
    double lo=std::max(bottom,low),hi=std::min(top,high);
    if(lo>=hi)return wet;
    double x=std::sqrt((high-lo)/head),z=std::sqrt((high-hi)/head);
    double sum=x+z;
    auto weight=[](double a,double b){return 2*a*a*a+4*a*a*b+6*a*b*b+3*b*b*b;};
    double free=(width(lo)*weight(z,x)+width(hi)*weight(x,z))*(2./15)/(sum*sum);
    return wet+(hi-lo)*free;
}

double SpaceFlow::rate(double a,double b) const {
    requireFlow(std::isfinite(a) && std::isfinite(b));
    double high=std::max(a,b),low=std::min(a,b);
    double head=high-std::max(low,sill());
    if(head<=headTolerance)return 0;
    double opening=0.;
    for(auto &band:bands) {
        if(band.bottom>=high)break;
        opening+=band.equivalent(high,low,head);
    }
    return hydraulicVolume(a>b?head:-head,0.,coefficient*opening,gravity,1.);
}

double SpaceFlow::advance(const CapacityCurve &a,const CapacityCurve &b,Liquid &left,Liquid &right,double dt) const {
    constexpr double rho=SettledBasin::density;
    left.validate();
    right.validate();
    requireFlow(&left!=&right && dt>=0 && std::isfinite(dt) &&
                left.kg<=rho*a.capacity() && right.kg<=rho*b.capacity());
    if(!dt || bands.empty())return 0;
    double start=rate(a.level(left.kg/rho),b.level(right.kg/rho));
    if(!start)return 0;
    const auto &from=start>0?a:b;
    const auto &to=start>0?b:a;
    Liquid donor=start>0?left:right,receiver=start>0?right:left;
    double retained=rho*from.capacity(sill()),maximum=rho*to.capacity();
    double limit=std::min(donor.kg-retained,maximum-receiver.kg);
    if(limit<=0)return 0;
    auto high=[&](double kg){return from.level((donor.kg-kg)/rho);};
    auto low=[&](double kg){return to.level((receiver.kg+kg)/rho);};
    // Explicit trapezoid with a limited predictor. The second estimate
    // cannot reverse the transfer. Limit its result again at equal head.
    double prediction=std::min(limit,std::abs(start)*rho*dt);
    double end=std::max(0.,rate(high(prediction),low(prediction)));
    double kg=std::min(limit,.5*(std::abs(start)+end)*rho*dt);
    if(high(kg)<low(kg)) {
        double lo=0,hi=kg;
        for(int i=0;i<54;++i) {
            double mid=lo+(hi-lo)*.5;
            if(high(mid)<low(mid))hi=mid;
            else lo=mid;
        }
        kg=lo;
    }
    // The limiting difference can round up before it is added back.
    // Reduce the shared transfer rather than clipping either inventory.
    if(donor.kg-kg<retained || receiver.kg+kg>maximum)kg=std::nextafter(kg,0.);
    if(donor.kg-kg==donor.kg || receiver.kg+kg==receiver.kg)return 0;
    receiver.add(donor.take(kg));
    donor.validate();
    requireFlow(donor.kg>=retained && receiver.kg<=maximum);
    left=start>0?donor:receiver;
    right=start>0?receiver:donor;
    return std::copysign(kg/rho,start);
}
} // namespace spatial
