#pragma once
#include "flow_projection.hpp"
#include <array>
#include <cmath>
#include <numbers>

namespace spatial::projection {
// Direct correction for a unit grid with quarter-square-metre conductances.
// All samples remain on the fine grid. The two shorter axes diagonalize
// independently, leaving one tridiagonal system per pair of spatial modes.
class BoxProjection {
    using Values=std::vector<double>;
    struct Basis {
        Values forward,inverse,eigen;
        void prepare(int n,bool low,bool high) {
            forward.resize(n*n);
            inverse.resize(n*n);
            eigen.resize(n);
            // An open end has zero exterior potential, a closed end has
            // zero correction flux. A mixed interval is half a cell longer
            // than a closed one. Reflect it to put the closed end first.
            int ends=int(low)+int(high);
            double length=n+.5*ends;
            for(int k=0;k<n;++k) {
                double theta=std::numbers::pi*(k+.5*ends)/length;
                double s=std::sin(.5*theta);
                eigen[k]=4*s*s;
                double norm=std::sqrt((k==0 && !ends?1.:2.)/length);
                for(int j=0;j<n;++j) {
                    int x=low && !high?n-1-j:j;
                    // Reduce before evaluating so high frequencies retain
                    // accuracy even when the mode number is large.
                    int phase=((2*k+ends)*(2*x+(ends==2?2:1)))%(4*(2*n+ends));
                    double a=std::numbers::pi*phase/(2*(2*n+ends));
                    double v=norm*(ends==2?std::sin(a):std::cos(a));
                    forward[k*n+j]=inverse[j*n+k]=v;
                }
            }
        }
    };
    // Internal order from fastest to slowest axis. The longest lines
    // double as independent lanes for the two transverse transforms.
    std::array<int,3> size,stride;
    Basis middle,outer;
    Values reciprocal;
    static void transform(const Values &matrix,int n,int lanes,const Values &in,Values &out) {
        for(int base=0;base<int(in.size());base+=n*lanes) {
            for(int row=0;row<n;++row) {
                auto weights=matrix.data()+row*n;
                int col=0;
                for(;col+16<=lanes;col+=16) {
                    std::array<double,16> sums{};
                    for(int k=0;k<n;++k) {
                        auto p=in.data()+base+k*lanes+col;
                        for(int j=0;j<16;++j) sums[j]+=weights[k]*p[j];
                    }
                    std::copy(sums.begin(),sums.end(),out.begin()+base+row*lanes+col);
                }
                for(;col<lanes;++col) {
                    double sum=0;
                    for(int k=0;k<n;++k) sum+=weights[k]*in[base+k*lanes+col];
                    out[base+row*lanes+col]=sum;
                }
            }
        }
    }
  public:
    BoxProjection(std::array<int,3> dims,std::array<bool,3> low,std::array<bool,3> high) {
        std::array<int,3> axes{0,1,2},original{1,dims[0],dims[0]*dims[1]};
        std::stable_sort(axes.begin(),axes.end(),[&](int a,int b){return dims[a]>dims[b];});
        for(int d=0;d<3;++d) {
            size[d]=dims[axes[d]];
            stride[d]=original[axes[d]];
        }
        auto [x,y,z]=axes;
        auto [nx,ny,nz]=size;
        middle.prepare(ny,low[y],high[y]);
        outer.prepare(nz,low[z],high[z]);
        reciprocal.reserve(nx*ny*nz);
        for(int k=0;k<nz;++k) for(int j=0;j<ny;++j) {
            double shift=middle.eigen[j]+outer.eigen[k],previous=0;
            for(int i=0;i<nx;++i) {
                double diagonal=2+shift-(i==0 && !low[x])-(i==nx-1 && !high[x]);
                // The all-closed constant mode has one arbitrary additive
                // potential. Fix its last sample, retaining all face differences.
                bool pin=i==nx-1 && !low[x] && !high[x] && shift==0;
                previous=pin?0:1/(diagonal-previous);
                reciprocal.push_back(previous);
            }
        }
    }

    // Do not publish or mutate the caller's residual on a failed check.
    bool correct(std::span<const Edge> edges,const Values &rhs,Values &potential,double &norm) const {
        auto [nx,ny,nz]=size;
        int n=nx*ny*nz;
        Values u,v;
        u.reserve(n+1);
        u.resize(n);
        v.reserve(n+1);
        v.resize(n);
        for(int k=0;k<nz;++k) for(int j=0;j<ny;++j) {
            int offset=k*stride[2]+j*stride[1];
            for(int i=0;i<nx;++i) u[(k*ny+j)*nx+i]=4*rhs[offset+i*stride[0]];
        }
        transform(middle.forward,ny,nx,u,v);
        transform(outer.forward,nz,nx*ny,v,u);
        for(int line=0;line<n;line+=nx) {
            double last=0;
            for(int i=line;i<line+nx;++i) {
                last=(u[i]+last)*reciprocal[i];
                u[i]=last;
            }
            for(int i=line+nx-2;i>=line;--i) u[i]+=reciprocal[i]*u[i+1];
        }
        transform(outer.inverse,nz,nx*ny,u,v);
        transform(middle.inverse,ny,nx,v,u);
        for(int k=0;k<nz;++k) for(int j=0;j<ny;++j) {
            int offset=k*stride[2]+j*stride[1];
            for(int i=0;i<nx;++i) v[offset+i*stride[0]]=u[(k*ny+j)*nx+i];
        }
        v.push_back(0);
        u=rhs;
        for(auto e:edges) {
            double q=e.area*(v[e.a]-v[e.b]);
            u[e.a]-=q;
            u[e.b]+=q;
        }
        double squared=std::inner_product(u.begin(),u.begin()+n,u.begin(),0.);
        norm=std::sqrt(squared);
        if(!(squared<=residualLimitSquared(n))) return false;
        for(int i=0;i<n;++i) potential[i]+=v[i];
        return true;
    }
};
} // namespace spatial::projection
