#pragma once
#include "preview.hpp"
#include "village.hpp"

namespace clearing {
// One stable slot per plot plus the horizon. The focused plot is represented
// instead by independently replaceable local parts and the construction buffer.
class VillageView {
    struct Proxy {
        std::shared_ptr<const Scene> source, boxes;
        bool modular{};
    };
    std::array<Proxy, Village::playable> proxies;
    std::shared_ptr<const Scene> horizon;
    static unsigned paint(unsigned plot, unsigned color) {
        constexpr unsigned roofs[]{0x048b3925, 0x04525454, 0x04834b2a, 0x043a6057, 0x0465352d};
        return color == 0x048b3925 ? roofs[(plot * 3 + plot / Village::columns) % 5] : color;
    }

  public:
    std::vector<preview::ScenePage> pages(const Village &v, const Frame &frame,bool modular=false) {
        if (v.lots.size() != proxies.size() || v.focus >= proxies.size())
            throw std::logic_error("unexpected village layout");
        std::vector<preview::ScenePage> result;
        Vec base = v.lots[v.focus].origin;
        for (unsigned i = 0; i < proxies.size(); ++i) {
            auto &lot = v.lots[i];
            auto &cached = proxies[i];
            if (i != v.focus && !lot.exterior)
                throw std::logic_error("missing village exterior");
            if (i != v.focus && (cached.source != lot.exterior || cached.modular!=modular)) {
                auto scene = std::make_shared<Scene>();
                for (size_t j=0;j<lot.exterior->items.size();++j) {
                    auto &part=lot.exterior->items[j];
                    unsigned tag=modular && lot.shell.contains(j) ? 0x40000000u : 0;
                    scene->items.push_back({scenery, part.bounds(), paint(i, part.color)|tag});
                }
                cached = {lot.exterior, std::move(scene),modular};
            }
            result.push_back({i == v.focus ? nullptr : cached.boxes, lot.origin - base, v.current.panel ? 1160u : 1120u});
        }
        if (!horizon)
            horizon = std::make_shared<Scene>(Village::backdrop());
        result.push_back({horizon, Vec{} - base, 1200});

        constexpr size_t limits[]{3072, 320, 1024, 128, 1664, 1152, 720};
        std::array<Scene, std::size(limits)> parts;
        for (size_t i = 0; i < frame.fixedItems; ++i) {
            auto item = frame.geometry.items[i];
            item.color = paint(v.focus, item.color);
            if(modular && frame.shell.contains(i)) item.color|=0x40000000u;
            size_t group = item.id == door || item.id == window ? 1
                         : item.id == hearth ? 2 : item.id == lantern ? 3
                         : item.id == bucket ? 4 : item.id == flue ? 5 : item.id == sidingPanel ? 6 : 0;
            parts[group].items.push_back(item);
        }
        for (size_t i = 0; i < parts.size() - (v.current.panel ? 0 : 1); ++i)
            result.push_back({parts[i].items.empty() ? nullptr : std::make_shared<Scene>(std::move(parts[i])),
                              {}, limits[i]});
        return result;
    }
};
} // namespace clearing
