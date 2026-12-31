#include "soft_beds.hpp"
#include <iostream>
#include <limits>

using namespace formations::atlas;
void check(bool value) {if(!value)throw std::runtime_error("deposit control failed");}
double thickness(Column c,Facies mat) {
    double sum=0;
    for(auto b:c.beds) if(b.material==mat)sum+=b.high-b.low;
    return sum;
}
int main() {
    using enum Facies;
    Column c;
    c.add(0,3,gravel);
    c.add(4,6,ice);
    check(c.at(0)==gravel && !c.at(3) && c.at(4)==ice && !c.at(6));
    for(double low:{5.,-1.,8.,std::numeric_limits<double>::infinity()}) {
        try {c.add(low,7,sand); check(false);}
        catch(const std::invalid_argument &) {}
    }
    for(unsigned seed:{3701u,7793u,9187u}) {
        auto centre=coppice(0,0,seed);
        check(centre.beds.back().material==wood && centre.beds.size()==3);
        auto lee=coppice(16,0,seed),windward=coppice(-16,0,seed);
        check(lee.beds.size()==3 && windward.beds.size()==2 && lee.beds[2].material==sand);
        auto bowl=bog(0,0,seed),rim=bog(91,0,seed);
        check(bog.source!=fen.source && bowl.beds[0].high<rim.beds[0].high-6 &&
              bowl.top()>rim.top()+2 && thickness(bowl,peat)>10);
        int bare=0,thick=0,strings=0;
        bool high=false;
        for(int i=-120;i<=120;i++) {
            auto site=loess(i,0,seed);
            if(site.at(site.top()-.01)==shale)++bare;
            if(thickness(site,silt)>12.)++thick;
            if(std::abs(i)>49)continue;
            auto wet=fen(i,0,seed);
            check(wet.beds.front().material==gravel && wet.beds.back().material==peat);
            double d=thickness(wet,peat);
            if(!high && d>2.65) {++strings;high=true;}
            if(d<1.25)high=false;
        }
        check(strings>=5 && bare>=8 && thick>=120);
        std::cout<<seed<<" silt exposed "<<bare<<" thick "<<thick<<" ridges "<<strings<<'\n';
    }
}
