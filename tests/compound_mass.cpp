#include "compound_mass.hpp"
#include <source_location>
#include <string>

using namespace spatial;
using namespace spatial::mechanics;
namespace {
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("compound mass line "+std::to_string(at.line()));
}
// Independent integration of the quadratic angular momentum integrand
// with two Gauss points per axis, using the part's world basis.
void verify(const MaterialAssembly &stock,DomainId id) {
    const auto &part=stock.part(id);
    auto p=compoundMass(stock,id);
    auto &frame=part.body.pose();
    check(std::abs(part.inventory().mass-p.kg)<1e-10);
    for(Vec w:{Vec{1,0,0},Vec{0,1,0},Vec{0,0,1}}) {
        Vec momentum{},first{};
        for(auto &[box,source]:part.fragments) {
            auto size=box.hi-box.lo;
            auto m=size.x*size.y*size.z*stock.definitions()[source].density/8;
            for(int bits=0;bits<8;++bits) {
                auto u=[&](int k){return .5+((bits>>k)&1?1.:-1.)/std::sqrt(12.);};
                auto point=box.lo+Vec{u(0)*size.x,u(1)*size.y,u(2)*size.z};
                auto r=frame.direction(point-p.centre);
                first=first+r*m;
                momentum=momentum+cross(r,cross(w,r))*m;
            }
        }
        check(length(first)<1e-9);
        check(length(frame.direction(p.momentum(frame.localDirection(w)))-momentum)<1e-9);
    }
}
void cut(SolidGeometry kind) {
    constexpr Box cube{{0,0,0},{1,1,1}};
    const auto pose=Rigid::rotation({1,2,-1},.76,{70000,20,-300});
    MaterialAssembly stock(kind,1,pose,{{cube,600,1700,.15,20}},20);
    auto start=compoundMass(stock,1);
    check(start.kg==600 && start.diagonal==Vec{100,100,100});
    // Offset internal cavity. A detached insert is still accounted for
    // exactly once even when held at the original pose.
    Box voidBox{{.125,.25,.375},{.625,.625,.875}};
    stock.cut(voidBox,2);
    auto shell=compoundMass(stock,1),piece=compoundMass(stock,2);
    check(shell.revision>start.revision && shell.xy!=0 && shell.yz!=0 && shell.xz!=0);
    check(shell.kg+piece.kg==start.kg);
    check(length(shell.centre*shell.kg+piece.centre*piece.kg-start.centre*start.kg)<1e-10);
    verify(stock,1);verify(stock,2);
    stock.reattach();
    verify(stock,1);
    check(compoundMass(stock,1).diagonal==start.diagonal);
    // Mixed densities. Temperature refinement does not change inertia.
    MaterialAssembly mixed(kind,3,pose,{{cube,600,1700,.15,20},
                                      {{{1,.25,.125},{1.25,.5,.25}},7850,470,48,20}},20);
    auto full=compoundMass(mixed,3);
    check(full.kg>600 && full.centre.x>.5 && full.xy>0);
    verify(mixed,3);
    mixed.refine(3,cube,.25);
    check(compoundMass(mixed,3).diagonal==full.diagonal);
    mixed.cut(mixed.definitions()[1].support,4);
    check(compoundMass(mixed,3).kg==600 && compoundMass(mixed,4).kg==full.kg-600);
    verify(mixed,3);verify(mixed,4);
}
}
int main() {
    for(auto kind:{SolidGeometry::grid,SolidGeometry::mesh,SolidGeometry::boxes}) cut(kind);
}
