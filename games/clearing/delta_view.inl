// Called from drawTerrain for the connected version of Dry Fork.
using Delta=Uplands::Delta;
auto &q=*east.fork();
auto &s=q.state();
auto &d=*q.delta();
double moving=0;
for(unsigned i=0;i<Delta::rows;++i)moving+=d.kg(i);
line(14,14,mint,"DRY FORK   /   %s   /   %s",mode,t.paused?"Paused":"Live");
line(14,78,sand,"Feed  %s   Gate  %s   Branch  %s",
     s.feed>0?"Upper":s.feed<0?"Lower":"Off",s.closed?"Closed":"Open",s.branch?"Open":"Closed");
line(14,110,cream,"To branch %+.2f    To bowl %+.2f m3/s",s.diversion,d.inlet());
line(14,142,mint,"Crest %.3f m   Spill %+.3f m3/s",d.sill(),d.spill());
line(558,14,cream,"Supply %.1f   Exit %.1f m3",s.supply.kg*.001,s.exit.kg*.001);
line(558,46,mint,"Main %.1f   Branch %.1f m3",q.stored()*.001,moving*.001);
auto pool=[&](int y,const char *name,unsigned i) {
    if(d.kg(i))line(558,y,cream,"%s %.1f m3   %.3f m",name,d.kg(i)*.001,d.level(i));
    else line(558,y,cream,"%s dry",name);
};
pool(78,"Bowl",Delta::bowl);
pool(110,"Floodplain",Delta::plain);
line(558,142,sand,"Bank %s   Soil %.0f m3",d.cut()?"lowered":"intact",d.soil());
if(t.ledger) {
    line(14,216,cream,"Gate %+.2f    Exit %.2f m3/s",s.flux,s.outflow);
    line(558,216,mint,"Time %.1f s   Soil %.2f t",s.ticks/60.,d.earth().mass*.001);
}
caption(14,406,"F Feed   T Stop   R Reverse feed   X Gate   V Branch   K Recover   Space Views",cream);
caption(14,438,"B Cut / restore bank     U Supply bowl     Y Drain floodplain",mint);
caption(14,470,"P Pause    N Step    O +5 s    I Flow    C Section    F5 Save    F9 Load",sand);
