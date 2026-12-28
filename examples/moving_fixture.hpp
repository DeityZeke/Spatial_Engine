#pragma once
#include "moving_material.hpp"

namespace spatial::examples {
// M3e. A 1.25 m bar with an iron end. B cuts at x=0 in the stock frame.
// X withdraws the platform. K cycles +spin, zero spin and -spin.
class MovingFixture {
    mechanics::MovingMaterial bar;
    std::shared_ptr<const Domains> fixed;
    Journal edits;
    unsigned spin{},splitAt{},removeAt{};
    double lost{};
    mechanics::MaterialStep last{};
    void release();
public:
    static constexpr Box timber{{-.625,0,-.125},{.5625,.1875,.125}};
    static constexpr Box iron{{.5625,0,-.125},{.625,.1875,.125}};
    static constexpr Box platform{{-1.875,.8125,-1.875},{1.875,.875,1.875}};
    static constexpr Box floor{{-1.875,.0625,-1.875},{1.875,.125,1.875}};
    static constexpr double rates[]={.80,0,-.80};
    static constexpr unsigned duration=150;
    explicit MovingFixture(unsigned preset=0);
    const mechanics::MovingMaterial &motion() const {return bar;}
    const auto &stock() const {return bar.stock();}
    const auto &report() const {return last;}
    unsigned preset() const {return spin;}
    bool supported() const {return fixed->revision()==1;} // platform present
    bool split() const {return stock().piece()!=nullptr;}
    bool finished() const {return bar.ticks()==duration;}
    double lossJ() const {return lost;}
    void advance();
    const char *key(int);
    save::Bytes checkpoint() const;
    static MovingFixture restore(records::View);
};
} // namespace spatial::examples
