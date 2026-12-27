#include "rotor_contact.hpp"
#include <tuple>

namespace spatial::mechanics {
namespace {
void require(bool ok) {
    if(!ok) throw std::invalid_argument("invalid rotor contact system");
}
Vec scale(Vec v,Vec by) {return {v.x*by.x,v.y*by.y,v.z*by.z};}
struct Row {
    Vec normal;
    double target,weight;
    unsigned id;
};
}

// Project free motion onto the intersection of all permitted half spaces
// in kinetic energy coordinates. At most three independent active normals
// are needed. This bounded reference trades generality for a direct solve.
RotorSolution solveRotors(Vec inertia,Vec momentum,std::span<const RotorLimit> limits,double capacity) {
    require(limits.size()<=32 && capacity>=0 && std::isfinite(capacity));
    for(int i=0;i<3;++i) require(inertia[i]>0 && std::isfinite(inertia[i]) && std::isfinite(momentum[i]));
    Vec d{1/std::sqrt(inertia.x),1/std::sqrt(inertia.y),1/std::sqrt(inertia.z)};
    std::array<Row,32> rows;
    int count=0;
    for(auto r:limits) {
        auto n=scale(r.arms,d);
        double norm=std::sqrt(dot(n,n));
        require(norm>0 && std::isfinite(norm) && std::isfinite(r.minimumSpeed) && r.minimumSpeed<=0);
        rows[count]={n*(1/norm),r.minimumSpeed/norm,1/norm,unsigned(count)};
        ++count;
    }
    // Stable tie handling when several teeth supply equivalent constraints.
    std::sort(rows.begin(),rows.begin()+count,[](Row a,Row b) {
        return std::tie(a.normal.x,a.normal.y,a.normal.z,a.target,a.weight)<
               std::tie(b.normal.x,b.normal.y,b.normal.z,b.target,b.weight);
    });
    RotorSolution answer{};
    const double eps=1e-11;
    // Either C slides against the entire capacity or a smaller static
    // reaction holds it at zero. Each branch still solves both interfaces.
    auto branch=[&](int sign) {
        bool hold=sign==0;
        Vec free=scale(momentum+Vec{0,0,-sign*capacity},d);
        auto attempt=[&](int i=-1,int j=-1,int k=-1) {
            int indices[]={i,j,k};
            int n=(i>=0)+(j>=0)+(k>=0)+int(hold);
            Vec basis[3],v=free;
            double upper[3][3]{},lambda[3]{};
            // QR of active normals, including the optional static reaction.
            for(int col=0;col<n;++col) {
                auto row=hold && col==n-1 ? Row{{0,0,1},0,1,0} : rows[indices[col]];
                Vec w=row.normal;
                for(int l=0;l<col;++l) {
                    upper[l][col]=dot(w,basis[l]);
                    w=w-basis[l]*upper[l][col];
                }
                double norm=std::sqrt(dot(w,w));
                if(norm<1e-10) return false;
                upper[col][col]=norm;
                basis[col]=w*(1/norm);
                lambda[col]=(row.target-dot(row.normal,v))/norm;
                v=v+basis[col]*lambda[col];
            }
            double resistance=-sign*capacity;
            for(int l=n-1;l>=0;--l) {
                for(int r=l+1;r<n;++r) lambda[l]-=upper[l][r]*lambda[r];
                lambda[l]/=upper[l][l];
                if(hold && l==n-1) {
                    resistance=lambda[l]/d.z;
                    if(std::abs(resistance)>capacity+eps) return false;
                } else if(lambda[l]<-eps) return false;
            }
            if(hold) v.z=0;
            else if(sign*v.z < -eps) return false;
            for(int l=0;l<count;++l)
                if(dot(rows[l].normal,v)<rows[l].target-eps) return false;
            for(int l=0;l<n-int(hold);++l) {
                auto &r=rows[indices[l]];
                answer.impulse[r.id]=std::max(0.,lambda[l])*r.weight;
            }
            answer.speed=scale(v,d);
            answer.resistance=resistance;
            return true;
        };
        if(attempt()) return true;
        for(int i=0;i<count;++i) if(attempt(i)) return true;
        for(int i=0;i<count;++i) for(int j=i+1;j<count;++j) if(attempt(i,j)) return true;
        if(!hold) for(int i=0;i<count;++i) for(int j=i+1;j<count;++j)
            for(int k=j+1;k<count;++k) if(attempt(i,j,k)) return true;
        return false;
    };
    int direction=momentum.z<0?-1:1;
    if((std::abs(momentum.z)<=capacity && branch(0)) || branch(direction) ||
       (std::abs(momentum.z)>capacity && branch(0)) || branch(-direction)) return answer;
    throw std::invalid_argument("unresolved rotor contacts");
}
} // namespace spatial::mechanics
