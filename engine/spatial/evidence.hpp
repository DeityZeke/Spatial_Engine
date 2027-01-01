#pragma once
#include "changes.hpp"
#include <memory>

namespace spatial {
// Assign a fresh identity on every restore, provider replacement or fork.
// Copies represent the SAME unbranched history, including older snapshots.
class EvidenceLine {
    std::shared_ptr<const char> id=std::make_shared<const char>();
public:
    bool operator==(const EvidenceLine &) const=default;
    explicit operator bool() const {return bool(id);}
};

// One predicate and support. The owner serializes lookup / request / publish
// against its current journal. Workers get an immutable source cut and ticket,
// never the slot itself. Readers may retain a result for that cut indefinitely.
// Domain zero uses world bounds. Include pose for world-relative predicates.
// Nonlocal dependencies require a wider support or a different validator.
template<class T, Channel... Dependencies>
class EvidenceSlot {
    static_assert(sizeof...(Dependencies)>0);
    struct Source {EvidenceLine line;Revision revision;};
public:
    using Ticket=std::shared_ptr<const Source>;
    using View=std::shared_ptr<const T>;
    EvidenceSlot(DomainId frame,Box support):frame(frame),support(support) {
        // Validate bounds even on a cold lookup.
        Journal{}.affects(1,frame,{Dependencies...},support);
    }
    EvidenceSlot(const EvidenceSlot &)=delete;
    EvidenceSlot &operator=(const EvidenceSlot &)=delete;
    void discard() {pending.reset();view.reset();stamp.reset();}
    View lookup(const EvidenceLine &line,const Journal &current) {
        if(!stamp)return {};
        if(!valid(*stamp,line,current)) {
            view.reset();
            stamp.reset();
            return {};
        }
        stamp->revision=current.revision();
        return view;
    }
    // A new request supersedes outstanding work. A ticket cannot install
    // into an evicted or replaced slot, even at an identical revision.
    Ticket request(const EvidenceLine &line,const Journal &source) {
        if(!line)throw std::invalid_argument("empty evidence lineage");
        pending=std::make_shared<const Source>(Source{line,source.revision()});
        return pending;
    }
    View publish(const Ticket &ticket,const EvidenceLine &line,const Journal &current,T result) {
        if(!ticket || ticket!=pending)return {};
        pending.reset();
        if(!valid(*ticket,line,current))return {};
        auto next=std::make_shared<const T>(std::move(result));
        stamp=Source{line,current.revision()};
        view=std::move(next);
        return view;
    }
private:
    DomainId frame;
    Box support;
    Ticket pending;
    View view;
    std::optional<Source> stamp;
    bool valid(const Source &s,const EvidenceLine &line,const Journal &journal) const {
        return s.line==line && s.revision<=journal.revision() &&
            (s.revision==journal.revision() || !journal.affects(s.revision,frame,{Dependencies...},support));
    }
};
} // namespace spatial
