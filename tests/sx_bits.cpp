#include "../benchmarks/sx_bits.hpp"
#include <random>
#include <source_location>
#include <string>

namespace {
using namespace sx_bits;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("SX1 bits "+std::to_string(at.line()));
}
// Independent gather across three axes, with the tested page immediately
// below zero. Offsets -4..-1 belong to the centre page.
Word oracle(Word page,const std::array<Word,6> &adjacent) {
    Word out{};
    for(int i=0;i<64;++i)for(int direction=0;direction<6;++direction) {
        int p[]{i%4-4,i/4%4-4,i/16-4};
        int &axis=p[direction/2];
        axis+=direction%2?1:-1;
        bool cross=axis>=0 || axis< -4;
        if(cross)axis+=axis>=0?-4:4;
        int j=p[0]+4+4*(p[1]+4)+16*(p[2]+4);
        if((cross?adjacent[direction]:page)>>j&1)out|=Word{1}<<i;
    }
    return out;
}
void evidence(Page p) {
    Evidence e(p);
    auto c=e.coverage;
    check(c.valid());
    bool missing=false,empty=true,full=true;
    for(unsigned i=0;i<64;++i) {
        auto b=Word{1}<<i;
        check(index(i%4,i/4%4,i/16)==i);
        check(bool(c.clear(b))==(p[i]==0));
        check(bool(c.candidates(b))==(p[i]!=0));
        check(bool(c.full&b)==(p[i]>0 && p[i]<unknown));
        for(unsigned m=1;m<unknown;++m)
            check(bool(e.material(m)&b)==(p[i]==unknown || (p[i]&15)==m));
        empty&=p[i]==0;
        full&=p[i]>0 && p[i]<unknown;
        missing|=p[i]==unknown;
    }
    auto summary=missing?State::unknown:empty?State::empty:full?State::full:State::partial;
    check(c.summary()==summary);
}
void aggregate() {
    // A 16^3 parent with 64 child pages. A single changed child can
    // remove a full or empty proof even when all siblings agree.
    for(Cell background:{Cell{0},Cell{1}})for(unsigned changed=0;changed<64;++changed)
        for(Cell foreground:{Cell{0},Cell{1},Cell{2},Cell{3|partial},unknown}) {
            Coverage parent;
            for(unsigned child=0;child<64;++child) {
                Page page;
                page.fill(background);
                if(child==changed)page[63-changed]=foreground;
                parent.add(child,Evidence(page).coverage.summary());
            }
            State expect=State::partial;
            if(foreground==unknown)expect=State::unknown;
            else if(background && foreground && foreground<unknown)expect=State::full;
            else if(!background && !foreground)expect=State::empty;
            check(parent.valid() && parent.summary()==expect);
            if(foreground==unknown)check(!(parent.clear(~Word{})&(Word{1}<<changed)));
        }
}
}
int main() {
    aggregate();
    Page p{};
    for(Cell value:{Cell{0},Cell{1},Cell{2|partial},unknown}) {
        p.fill(value);
        evidence(p);
    }
    check(!Coverage{0,1,0}.valid() && !Coverage{1,0,1}.valid());
    for(unsigned i=0;i<64;++i) {
        Word b=Word{1}<<i;
        check(neighbours(b,{})==oracle(b,{}));
        for(unsigned d=0;d<6;++d) {
            std::array<Word,6> around{};
            around[d]=b;
            check(neighbours(0,around)==oracle(0,around));
        }
        p.fill(0);p[i]=partial|1;evidence(p);
        p.fill(1);p[i]=unknown;evidence(p);
    }
    std::mt19937_64 rng(3701);
    for(int t=0;t<2048;++t) {
        for(auto &v:p) {
            v=Cell(rng()%16);
            if(v && v!=unknown && rng()%2)v|=partial;
        }
        evidence(p);
        Word a=rng(),b=rng();
        std::array<Word,6> around;
        for(auto &w:around)w=rng();
        check(neighbours(a,around)==oracle(a,around));
        Word region=a&(Word{1}<<(t%64));
        Word expected=region;
        while(auto more=oracle(expected,{})&a&~expected)expected|=more;
        check(connected(a,region)==expected);
        Word changed{};
        int count=0;
        for(Word bits=a^b;bits;bits&=bits-1) {
            changed|=Word{1}<<std::countr_zero(bits);
            ++count;
        }
        check(changed==((a&~b)|(b&~a)) && std::popcount(a^b)==count);
    }
    for(Cell bad:{partial,Cell{31},Cell{128}}) {
        p.fill(bad);
        try { Evidence invalid(p);check(false); } catch(const std::invalid_argument &) {}
    }
}
