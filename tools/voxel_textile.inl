// Baked static fabric. Pleats meet along an integer-height polyline,
// with complementary 1:2 cuts at every sloping section.
namespace textile {
enum Brush {pleat,drape,cushion,wicker,sack};
Stroke generate(Key size,Key origin,const Object &target,unsigned paint,Brush form,int pitch,unsigned trim,bool smooth){
    using shaping::require;
    auto [w,h,d]=size;
    require(w>=12 && d>=8 && h>=4 && w<=256 && h<=256 && d<=256 && form<=sack,
            "Use a box at least 12 x 4 x 8 and at most 256 per side.");
    require(pitch>=4 && pitch<=48 && trim && trim<target.palette.size() && paint && paint<target.palette.size(),
            "Use spacing 4-48 and a valid trim paint number.");
    for(int i=0;i<3;++i)require(origin[i]>=-256 && origin[i]<=256-size[i],"Outside editable region.");
    Stroke out;
    auto put=[&](int x,int y,int z,unsigned word,unsigned finish=0){
        if(!word)return;
        Key p{x+origin[0],y+origin[1],z+origin[2]};
        require(!target.at(p),"Move fabric clear of existing cells.");
        require(out.size()<131072,"Reduce the form to 131072 occupied cells.");
        out.push_back({p,0,word,0,finish});
    };
    if(form<=drape){
        require(pitch>=6,"Use spacing 6-48 for folds.");
        int lift=std::min((pitch-2)/4,form==drape?h/3:h-1);
        int low=form==drape?h-lift-1:1;
        for(int x=0;x<w;++x){
            // Leave a flat selvage at each edge. Both vertical drops
            // therefore meet the cloth along a whole face.
            int base=x/pitch*pitch,k=x-base,span=std::min(pitch,w-base);
            int amplitude=std::min(std::max(0,(span-2)/4),lift-int(lift>=3 && x/pitch%3==1));
            int u=std::min(k,span-1-k)-1;
            bool sloped=u>=0 && u<2*amplitude;
            int bottom=low+std::clamp(u,0,2*amplitude)/2-1;
            int sign=2*k<span?1:-1,depth=2-u%2;
            int crest=2*(origin[0]+base)+span;
            for(int z=0;z<d;++z){
                int edge=std::min(z,d-z-1);
                auto slot=edge==0 || edge==3 || (edge==5+(x%6)/3 && d>=24) || x==0 || x==w-1?trim:paint;
                if(form==drape && (x==0 || x==w-1))
                    for(int y=0;y<bottom;++y)put(x,y,z,y==0 || y==3?trim:slot);
                if(!sloped)put(x,bottom,z,slot);
                else{
                    put(x,bottom,z,shaping::phase(slot,-2,sign,3,3-depth,1));
                    unsigned finish=0;
                    if(smooth && amplitude>=1 && u>=2*amplitude-2)
                        finish=art::Finish{2,crest,2*(origin[1]+low+amplitude-6),6,false}.pack();
                    put(x,bottom+1,z,shaping::phase(slot,2,-sign,3,depth,1),finish);
                }
            }
        }
    }else{
        require(w*h*d<=450000,"Reduce the volume of the solid brush.");
        double r=.5*std::min(w,d);
        if(form==wicker)require(r>=12 && h>=12,"Basket needs 24 x 12 x 24.");
        if(form==sack)require(h>=20 && r>=9,"Sack needs 18 x 20 x 18.");
        for(int x=0;x<w;++x)for(int z=0;z<d;++z){
            double u=(2.*x+1)/w-1,v=(2.*z+1)/d-1;
            double radius=std::hypot(u,v),angle=std::atan2(v,u);
            int ribs=2*std::max(4,int(3.14159*r/pitch));
            double phase=(angle/6.283185307+.5)*ribs;
            double across=phase-std::floor(phase);
            for(int y=0;y<h;++y){
                double t=(y+.5)/h;
                if(form==wicker){
                    double inset=r*(.84+.16*t-radius);
                    bool base=y<3,lip=y>=h-3;
                    if(base || lip){
                        if(inset>=0 && (base || inset<4.))put(x,y,z,y==h-2 || inset<1.?trim:paint);
                        continue;
                    }
                    // The upright passes alternately in front of and behind
                    // the flared horizontal strip. Leave real gaps between.
                    bool post=across<.33;
                    bool over=((int(phase)+y/pitch)&1)==0;
                    bool band=y%pitch!=pitch-1;
                    bool rib=post && inset>=.1 && inset<3.6;
                    bool reed=band && inset>=(over?1.:0.) && inset<(over?3.8:2.9);
                    if(rib || reed)put(x,y,z,rib && (over || !reed)?trim:paint);
                }else if(form==cushion){
                    // Puffy centre, pinched corners, accent piping and dimples.
                    double a=std::max(0.,(1-u*u)*(1-v*v));
                    double dent=std::exp(-65*(std::pow(std::abs(u)-.46,2)+std::pow(std::abs(v)-.40,2)));
                    double thick=.48*h*std::pow(a,.30)-.14*h*dent;
                    int row=std::abs(2*y+1-h);
                    if(row*.5>thick)continue;
                    unsigned slot=(row<=2 && a<.25) || (dent>.92 && t>.5)?trim:paint;
                    auto word=slot;
                    if(row*.5+.6>thick && std::abs(u)>.68)
                        word=shaping::phase(slot,u>0?1:-1,t>.5?2:-2,3,1,0);
                    put(x,y,z,word);
                }else{
                    double neck=std::clamp(1.-std::abs(t-.827)*5.,0.,1.);
                    double gather=std::cos((6+pitch/4)*angle+t*2);
                    double width=.93-.45*std::pow(t-.4,2)-.57*neck+.05*gather*(.2+t);
                    if(t>.83)width=.28+(t-.83)*1.25+.074*gather;
                    if(t<.12)width-=.20*(1-t/.12);
                    bool tie=std::abs(t-.82)<.04;
                    if(tie)width=.50;
                    if(radius<=width && (t<.88 || radius>width-.16))
                        put(x,y,z,tie || (t<.72 && std::abs(angle)<.055)?trim:paint);
                }
            }
        }
    }
    require(!out.empty(),"Empty textile.");
    return out;
}
}
