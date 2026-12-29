#pragma once
#include <stdexcept>
#include <string_view>

namespace preview {
enum class Presentation { fifo, mailbox, immediate, cpu, offscreen };

constexpr const char *name(Presentation mode) {
    switch(mode) {
        case Presentation::mailbox: return "mailbox";
        case Presentation::immediate: return "immediate";
        case Presentation::cpu: return "cpu";
        case Presentation::offscreen: return "offscreen";
        default: return "fifo";
    }
}

inline Presentation presentation(std::string_view request) {
    if(request.empty() || request=="gpu" || request=="fifo")return Presentation::fifo;
    if(request=="mailbox")return Presentation::mailbox;
    if(request=="immediate")return Presentation::immediate;
    if(request=="cpu")return Presentation::cpu;
    if(request=="offscreen")return Presentation::offscreen;
    throw std::invalid_argument("SPATIAL_PRESENT expects fifo, mailbox, immediate, cpu, gpu or offscreen");
}

constexpr Presentation selectPresentation(Presentation request,bool mailbox,bool immediate) {
    if((request==Presentation::mailbox && !mailbox) ||
       (request==Presentation::immediate && !immediate))return Presentation::fifo;
    return request;
}
} // namespace preview
