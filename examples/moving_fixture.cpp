#include "moving_fixture.hpp"

namespace spatial::examples {
namespace {
using records::valid;
using Fixture=MovingFixture;
constexpr DomainId deck=100;
mechanics::MovingMaterial makeBar(unsigned preset) {
    valid(preset<std::size(Fixture::rates));
    MaterialAssembly stock(SolidGeometry::grid,1,{{0,Fixture::platform.hi.y,0}},
                           {{Fixture::timber,600,1700,.13,12},{Fixture::iron,7850,450,80,12}},0);
    return {std::move(stock),{},Fixture::rates[preset]};
}
Domain slab(DomainId id,Box b) {
    Scene s;
    s.items.push_back({1,alignedBox(b),0});
    return {id,0,{},std::make_shared<const Obstacles>(s)};
}
}
MovingFixture::MovingFixture(unsigned preset):bar(makeBar(preset)),spin(preset) {
    std::array parts{slab(deck,platform),slab(101,floor)};
    fixed=Domains::paged(1,parts);
}
void MovingFixture::release() {
    auto next=fixed->updated(1,{},std::array{deck});
    edits=edits.stage(1,1,{{deck,Channel::geometry,Support{platform,{}},{}}});
    fixed=std::move(next);
    removeAt=unsigned(bar.ticks())+1;
}
void MovingFixture::advance() {
    if(finished()) return;
    last=bar.step(bar.revision(),1./60,{0,-9.81,0},fixed,edits);
    lost+=last.lossJ;
}
const char *MovingFixture::key(int k) {
    if(k=='K' || k=='R') {
        *this=MovingFixture((spin+(k=='K'))%std::size(rates));
        return "Ready   /   P  Run";
    }
    if(k=='X' || k=='B') {
        if(finished()) return "End   /   R  Rewind";
        if(k=='X') {
            if(!supported()) return "Platform already out";
            release();
            return "Platform removed   /   P  Run";
        }
        if(split()) return "Bar already split";
        bar.cut(bar.revision(),1,{{0,0,-.125},{.625,.1875,.125}},2);
        splitAt=unsigned(bar.ticks())+1;
        return "Bar split   /   P  Run";
    }
    return nullptr;
}
save::Bytes MovingFixture::checkpoint() const {
    records::Writer w;
    w.put(0x3158464d); // MFX1
    w.put(spin);
    w.put(removeAt);
    w.put(splitAt);
    auto bytes=bar.checkpoint();
    w.data.insert(w.data.end(),bytes.begin(),bytes.end());
    records::seal(w);
    return std::move(w.data);
}
MovingFixture MovingFixture::restore(records::View bytes) {
    auto r=records::openChecked(bytes);
    valid(r.get()==0x3158464d);
    MovingFixture result(r.get());
    auto removed=r.get(),cut=r.get();
    auto saved=mechanics::MovingMaterial::restore(r.rest);
    auto count=saved.ticks();
    valid(count<=duration && removed<=duration && cut<=duration && removed<=count+1 && cut<=count+1);
    // This short closed fixture can also check the saved state against
    // the exact input history and reconstruct transient support receipts.
    for(unsigned i=0;i<=count;++i) {
        if(removed==i+1) result.key('X');
        if(cut==i+1) result.key('B');
        if(i<count) result.advance();
    }
    valid(result.bar.checkpoint()==saved.checkpoint());
    return result;
}
} // namespace spatial::examples
