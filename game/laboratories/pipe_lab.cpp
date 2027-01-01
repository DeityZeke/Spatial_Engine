#include "pipe_lab.hpp"

namespace clearing {
double PipeLab::startKg(unsigned trial) {return trial>=4?80:140;}
WaterLine PipeLab::setup(unsigned trial) {
    records::valid(trial>=1 && trial<=5);
    auto water=[](double kg,double temp){return Liquid{kg,kg*WaterPool::specificHeat*temp};};
    Bore bore=trial==5?Bore{10,.1,.004}:Bore{2,.15,.004};
    auto kg=bore.capacityKg(),left=startKg(trial);
    double area=trial==3?0.:.16;
    std::vector<Liquid> prime{water(kg,trial==5?52:12)};
    if(trial==2) prime={water(kg*.25,12),water(kg*.20,68),water(kg*.55,12)};
    WaterLine l(bore,{area,160,water(left,trial==2?12:65)},
                     {area,160,water(160-left,12)},std::move(prime));
    l.control(trial==5?0:1,trial==3 || trial==4?.5:0);
    return l;
}
const char *PipeLab::name() const {
    constexpr const char *names[]={"Balance","Pulse","Regulated","Pressure","Isolated"};
    return names[kit-1];
}
const char *PipeLab::key(int k) {
    if(k>='1' && k<='5') {
        *this=PipeLab(k-'0');
        return kit==5?"B   Release trapped water":"Ready   /   P  Run";
    }
    if(line.broken()) return "Line open   /   1 - 5  Refit";
    auto valve=line.opening(),bias=line.pressureHead();
    switch(k) {
    case ' ': valve=valve?0:1;break;
    case 'F': valve=valve==.25?.5:valve==.5?1:.25;break;
    case 'A':bias=-1;break;
    case 'D':bias=1;break;
    case 'X':bias=0;break;
    case 'B':
        if(valve) return "Space   Isolate first";
        line.rupture(collector,90);
        return "Line drained into tray";
    default:return nullptr;
    }
    line.control(valve,bias);
    return nullptr;
}
save::Bytes PipeLab::checkpoint() const {
    records::Writer w;
    w.put(0x314c5057); // WPL1
    w.put(kit);w.real(gross);w.real(collector.kg);w.real(collector.joules);
    auto data=line.checkpoint();
    w.data.insert(w.data.end(),data.begin(),data.end());
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
PipeLab PipeLab::restore(records::View data) {
    using records::valid;
    valid(data.size()>=4 && records::Reader{data.last(4)}.get()==records::checksum(data.first(data.size()-4)));
    records::Reader r{data.first(data.size()-4)};
    valid(r.get()==0x314c5057);
    PipeLab lab(r.get());
    lab.gross=r.real();lab.collector={r.real(),r.real()};
    auto line=WaterLine::restore(r.rest);
    auto &a=line.bore(),&b=lab.line.bore();
    valid(a.length==b.length && a.diameter==b.diameter && a.effectiveArea==b.effectiveArea);
    for(auto i:{0,1}) valid(line.tank(i).capacityKg==160 && line.tank(i).area==lab.line.tank(i).area);
    auto total=[](const WaterLine &l,Liquid extra){
        extra.add(l.inventory());
        for(auto i:{0,1}) extra.add(l.tank(i).water);
        return extra;
    };
    auto sum=total(line,lab.collector),expected=total(lab.line,{});
    valid(std::abs(sum.kg-expected.kg)<1e-7 && std::abs(sum.joules-expected.joules)<.02);
    valid(std::abs(lab.collector.kg-(line.broken()?a.capacityKg():0.))<1e-7);
    auto v=line.opening(),p=line.pressureHead();
    valid((v==0 || v==.25 || v==.5 || v==1) && (p==0 || std::abs(p)==1 || p==lab.line.pressureHead()));
    lab.line=std::move(line);
    valid(lab.gross>=0 && lab.gross+1e-7>=std::abs(lab.net()) && lab.gross<=32*lab.line.seconds()+1e-7);
    return lab;
}
} // namespace clearing
