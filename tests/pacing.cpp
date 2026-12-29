#include "pacing.hpp"
#include "presentation_mode.hpp"
#include <stdexcept>

using namespace std::chrono_literals;
using clearing::FrameBudget;
using preview::Presentation;
using preview::selectPresentation;
void check(bool ok) {
    if(!ok)throw std::runtime_error("pacing policy");
}
int main() {
    auto frame=FrameBudget::Time{};
    auto sim=frame+3ms;
    check(FrameBudget::parse("").fps==60);
    check(FrameBudget::parse("legacy").deadline(frame,sim)==sim+16ms);
    check(FrameBudget::parse("0").deadline(frame,sim)==frame);
    for(auto request:{"30","60","120","144","1000"}) {
        auto cap=FrameBudget::parse(request);
        auto duration=cap.deadline(frame,sim)-frame;
        check(duration*cap.fps>=1s && (duration-FrameBudget::Time::duration{1})*cap.fps<1s);
    }
    for(auto bad:{"-1","1.5","60Hz","1001","4294967296"}) {
        try {FrameBudget::parse(bad);check(false);}catch(const std::invalid_argument &){}
    }
    try {preview::presentation("invalid");check(false);}catch(const std::invalid_argument &){}
    check(preview::presentation("gpu")==Presentation::fifo);
    for(bool mailbox:{false,true})for(bool immediate:{false,true}) {
        check(selectPresentation(Presentation::fifo,mailbox,immediate)==Presentation::fifo);
        check(selectPresentation(Presentation::mailbox,mailbox,immediate)==
              (mailbox?Presentation::mailbox:Presentation::fifo));
        check(selectPresentation(Presentation::immediate,mailbox,immediate)==
              (immediate?Presentation::immediate:Presentation::fifo));
    }
}
