#include "carpentry.hpp"
#include "condensed.hpp"
#include "village_view.hpp"
#include <stdexcept>

using namespace clearing;

static void require(bool ok,const char *message) {
    if(!ok) throw std::runtime_error(message);
}

int main() {
    Carpentry kit;
    auto &mesh=kit.surfaces;
    uint64_t occupied=0;
    for(auto &[_,m]:kit.library) {
        occupied+=m.occupied;
        require(m.occupied && m.coarse.count && m.coarse.count<=m.fine.count,"Empty or larger detail tier");
        // Each quad should face away from solid material. Independently sample
        // one cell on either side of its centre in the original stamp list.
        for(auto range:{m.fine,m.coarse}) {
            require(range.count%6==0 && range.first+range.count<=mesh.indices.size(),"Index range");
            for(unsigned i=range.first;i<range.first+range.count;i+=6) {
                auto &a=mesh.vertices.at(mesh.indices[i]);
                auto &b=mesh.vertices.at(mesh.indices[i+2]);
                int in[3],out[3];
                for(unsigned k=0;k<3;++k) {
                    float mid=(a.point[k]+b.point[k])*64;
                    in[k]=int(std::floor(mid-a.normal[k]*.5f));
                    out[k]=int(std::floor(mid+a.normal[k]*.5f));
                }
                if(range.first==m.fine.first)
                    require(m.cell(in[0],in[1],in[2])==a.color && !m.cell(out[0],out[1],out[2]),"Face mismatch");
            }
        }
    }
    require(occupied==kit.occupied,"Occupied count");
    auto &flue=kit.library.at("flue-course");
    for(int y=0;y<74;++y)
        require(!flue.cell(54,y,48) && flue.cell(12,y,48),"Chimney must be open through every layer");
    // Reconstruct an actual course at 8 minimum ticks per voxel, including
    // its void and overlapping paint operations, via the independent field.
    using Stock=spatial::Condensed<unsigned>;
    Stock stock(spatial::alignedBox({flue.bounds.lo*(1./128),flue.bounds.hi*(1./128)}),8);
    for(auto &stamp:flue.stock) {
        spatial::GridBox b{};
        for(int a=0;a<3;++a) { b.lo[a]=8*stamp.lo[a];b.hi[a]=8*stamp.hi[a]; }
        stock=stock.painted(b,stamp.material?Stock::Value::solid(stamp.material):Stock::Value{});
    }
    require(stock.summary().occupied==flue.occupied,"Independent flue stock volume");
    for(int y=0;y<74;++y) for(int z=-2;z<100;++z) for(int x=-1;x<109;++x)
        require(stock.at({x*8,y*8,z*8}).payload.value_or(0)==flue.cell(x,y,z),"Flue cell mismatch");
    auto &deck=kit.library.at("deck");
    require(deck.occupied==128*128*9+4*31*128 && !deck.cell(128,0,0),"Floor stock mismatch");

    Village empty;
    World world;
    auto single=kit.place(world,empty);
    auto changed=[&] {
        auto parts=kit.place(world,empty);
        require(parts.size()==single.size(),"Unexpected part count");
        size_t n=0;
        for(size_t i=0;i<parts.size();++i) n+=parts[i]!=single[i];
        single=std::move(parts);
        return n;
    };
    world.opened=true;
    require(changed()==1,"Sliding door isolation");
    world.lit=false;
    require(changed()==1,"Lantern isolation");
    world.canopy=true;
    auto covered=kit.place(world,empty);
    require(covered.size()==single.size()+1 && std::equal(single.begin(),single.end(),covered.begin()),"Canopy isolation");
    for(auto &m:covered) {
        for(auto r:{preview::IndexRange{m.first,m.count},preview::IndexRange{m.coarse,m.lowCount}})
            for(unsigned i=r.first;i<r.first+r.count;++i) {
                auto p=mesh.vertices.at(mesh.indices.at(i)).point;
                for(int k=0;k<3;++k) {
                    float v=m.origin[k]+p[0]*m.x[k]+p[1]*m.y[k]+p[2]*m.z[k];
                    require(std::abs(v-m.centre[k])<=m.extent[k]+1e-5f,"Bounds miss part of a mesh");
                }
            }
    }
    float eye[3]{},forward[]{0.f,0.f,1.f};
    preview::Instance edge{};
    edge.centre[2]=1;
    edge.centre[0]=512.f/475+1;
    edge.extent[0]=1;
    require(preview::inView(edge,eye,forward),"Edge touch rejected");
    edge.centre[0]+=.01f;
    require(!preview::inView(edge,eye,forward),"Outside frustum accepted");
    edge.centre[0]=0;
    edge.centre[2]=-1;
    require(!preview::inView(edge,eye,forward),"Object behind camera accepted");

    for(auto style:{Style::grid,Style::mesh}) {
        Village v(style,Village::playable,Village::Start::mixed,1,true);
        auto before=v.encode(Walker{});
        VillageView view;
        auto frame=build(style,v.current,Layout::village);
        auto village=kit.place(v.current,v);
        require(village.size()==single.size()*v.lots.size(),"Missing plot");
        for(bool use:{false,true,false}) {
            auto pages=view.pages(v,frame,use);
            for(unsigned i=0;i<v.lots.size();++i) if(i!=v.focus) {
                auto &lot=v.lots[i];
                require(lot.shell.floor<lot.shell.equipment && lot.shell.end<=lot.exterior->items.size(),"Shell bounds");
                for(size_t j=0;j<lot.exterior->items.size();++j)
                    require(bool(pages[i].scene->items[j].color&0x40000000u)==(use && lot.shell.contains(j)),
                            "Remote shell tags leaked between views");
            }
        }
        require(before==v.encode(Walker{}),"Rendering changed the saved village");
    }
}
