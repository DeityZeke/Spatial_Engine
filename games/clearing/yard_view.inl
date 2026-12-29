// Host policy for the optional stove yard. Membership in the draw list
// only controls residency. The edit files remain keyed by stable yard ID.
struct Yard {
    using Path=inspection::Path;
    unsigned tailWords;
    inspection::Library lib;
    inspection::Store store;
    inspection::Pages pages;
    std::vector<unsigned> resident;
    unsigned selected=4;
    enum class Subject { yard,arch,trunk };
    Subject subject;
    bool grove{};
    bool sculpted() const {return subject!=Subject::yard;}
    bool carving() const {return subject==Subject::trunk && lib.source.words[10];}
    int action{},radius=12;
    size_t uploaded{},reloaded{},evictions{},privateBytes{};
    unsigned rebuilt{};
    std::string notice;
    explicit Yard(const inspection::Assets &source,std::filesystem::path dir,Subject specimen=Subject::yard)
        :tailWords(inspection::yardWords(specimen==Subject::trunk)),lib(source,source.words[10]!=0),store{std::move(dir)},subject(specimen) {
        pages.start=unsigned(lib.packed.size());
        pages.limit=pages.start+tailWords;
    }
    static Vec position(unsigned id) {
        return {(int(id%10)-4)*2.5,0,-2.5*int(id/10)};
    }
    void visit(Walker &p) const {
        if(subject==Subject::trunk) {
            p={{1.8,1.68,-3.2},-.51,-.207};
            return;
        }
        if(subject==Subject::arch) {
            p={{1.52,1.70,-2.72},-.51,-.167};
            return;
        }
        auto v=position(selected);
        p={{v.x+.34,1.11,-v.z-2.03},-.145,-.14};
    }
    void key(int k,Walker &p,Inspection &a) {
        if(k=='X' || k=='Z' || (k=='V' && carving())) action=k;
        if(k=='T') radius=radius==12?20:radius==20?5:12;
        if(sculpted()) {
            if(carving()) {
                if(k=='8') {grove=true;p={{3.8,3.45,-6.6},-.42,-.26};return;}
                if(k=='9') {grove=true;selected=5;p={{2.63,1.01,-1.04},-.14,-.14};return;}
                if((k>='1' && k<='7') || k==VK_HOME) {grove=false;selected=4;}
            }
            if(k==VK_HOME || k=='1') visit(p);
            if(subject==Subject::arch) {
                if(k=='2') p={{0,1.17,-2.90},0,-.018};
                if(k=='3') p={{.39,2.13,-.87},-.59,-.21};
                if(k=='4') p={{.59,.79,-1.06},.216,-.18};
                if(k=='5') p={{-1.51,1.68,2.71},2.63,-.16};
            } else {
                if(k=='2') p={{0,1.06,-3.3},0,-.08};
                if(k=='3') p={{-.64,1.10,-1.65},.345,-.61};
                if(k=='4') p={{.13,1.01,-1.04},-.14,-.14};
                if(k=='5') p={{-1.68,1.68,3},2.63,-.2};
                if(k=='6') p={{.49,1.055,-.536},-.72,-.34};
                if(k=='7') p={{-.13,2.45,-.46},-.49,-.72};
            }
            if(k=='B') a.requested=a.requested==Path::greedy?Path::skip:Path::greedy;
            return;
        }
        if(k==VK_OEM_4 || k==VK_OEM_6) {
            selected=(selected+(k==VK_OEM_4?99:1))%100;
            visit(p);
        }
        if(k==VK_HOME || k=='1') visit(p);
        if(k=='8') p={{1.25,26,-4},0,-1.115};
        if(k=='9') p={{1.25,8,37},3.14159265,-.39};
        if(k=='B') {
            switch(a.requested) {
                case Path::native: a.requested=Path::greedy; break;
                case Path::greedy: a.requested=Path::faces; break;
                case Path::faces: a.requested=Path::skip; break;
                case Path::skip: a.requested=Path::tree; break;
                default: a.requested=Path::native; break;
            }
        }
    }
    static Vec world(Vec p) { return {p.x,p.y,-p.z}; }
    void publish(Inspection &a,Walker &p,Vulkan &renderer,Profiler &profile) {
        Vec eye=world(p.eye),dir=world(p.forward());
        std::vector<unsigned> ids;
        ids.reserve(100);
        for(unsigned i=0;i<100;++i) {
            if(grove) {
                if(i/10>=3 || i%10<3 || i%10>5)continue;
            } else if(sculpted() && i!=selected)continue;
            auto v=position(i)-eye;
            bool here=std::binary_search(resident.begin(),resident.end(),i);
            if(v.x*v.x+v.z*v.z<(here?33*33:31*31)) ids.push_back(i);
        }
        if(!action && a.requested==a.path && ids==resident) return;
        int op=std::exchange(action,0);
        auto before=store.reads, written=store.writes;
        bool publishing=false;
        try {
            // A camera jump during startup can skip some placements.
            // Include their saved footprints in the Native restart budget.
            if(resident.empty() && ids.size()<store.footprint.size())
                for(unsigned i=0;i<store.footprint.size();++i)
                    if(!std::binary_search(ids.begin(),ids.end(),i)) store.load(lib,i);
            auto next=pages;
            bool remesh=a.path!=a.requested;
            if(remesh) {
                next={};
                next.start=pages.start;
                next.limit=pages.limit;
                next.mesh(lib,a.requested);
            }
            unsigned evicted=0;
            for(unsigned id:resident) if(!std::binary_search(ids.begin(),ids.end(),id)) {
                evicted+=pages.copies.contains(id);
                next.evict(id);
            }
            for(unsigned id:ids) {
                if(!std::binary_search(resident.begin(),resident.end(),id))
                    next.update(lib,a.requested,id,store.load(lib,id));
                else if(remesh && pages.copies.contains(id))
                    next.update(lib,a.requested,id,pages.copies.at(id).damage);
            }
            std::optional<unsigned> edit;
            inspection::Damage damage;
            std::string message;
            unsigned dirty=0;
            if(op) {
                unsigned target=selected;
                if(op=='X' || op=='V') {
                    double distance=4.;
                    Vec point;
                    const inspection::Damage empty;
                    for(auto id:ids) {
                        auto it=next.copies.find(id);
                        auto hit=lib.pick(it==next.copies.end()?empty:it->second.damage,
                                          eye-position(id),dir,distance);
                        if(hit) { point=*hit; edit=id; }
                    }
                    if(edit) {
                        target=*edit;
                        auto it=next.copies.find(target);
                        auto &old=it==next.copies.end()?empty:it->second.damage;
                        damage=carving()?lib.scoop(old,point,radius,op=='V'):lib.cut(old,point,radius);
                        auto delta=inspection::difference(old,damage);
                        size_t removed=0;
                        for(auto &[slot,m]:delta)for(auto n:m)removed+=std::popcount(n);
                        dirty=unsigned(lib.affected(delta).size());
                        if(carving()) {
                            char volume[112];
                            std::snprintf(volume,sizeof(volume),"%s    /    %zu cells changed    /    %.1f cm3 removed total",
                                          op=='V'?"Cove":"Scoop",removed,lib.removedVolume(damage)*1e6);
                            message=volume;
                        } else message="Cut "+std::to_string(removed)+" cells";
                    } else message=sculpted()?"Aim at the model within 4 m":"Aim at a stove within 4 m";
                } else if(next.copies.contains(selected) && length(position(selected)-eye)<4.) {
                    edit=selected;
                    message="Restored from shared source";
                } else message=sculpted()?"Return to an edited model to restore":"Return to a cut stove to restore";
                if(edit) next.update(lib,a.requested,target,damage);
            } else if(evicted) message="Private detail evicted";
            else if(store.reads>before) message="Restored from disk";
            else if(remesh && !sculpted()) message="Changed surface path";
            std::vector<float> poses;
            std::vector<preview::IndexRange> draws;
            size_t triangles=0;
            for(unsigned id:ids) {
                auto v=position(id);
                unsigned directory=next.copies.contains(id)?next.copies.at(id).volume.first:lib.directory;
                next.draw(id,unsigned(poses.size()/4),draws);
                poses.insert(poses.end(),{float(v.x),float(v.y),float(v.z),inspection::directoryWord(directory)});
            }
            for(auto r:draws) triangles+=r.count/3;
            auto packed=poses;
            if(a.requested==Path::tree) {
                std::swap(a.poses,poses);
                a.bounds(packed,0,a.poses.size()/4);
                std::swap(a.poses,poses);
            }
            std::vector<Vulkan::Write> writes;
            size_t bytes=0,volumes=0;
            for(auto &[offset,w]:next.writes) {
                writes.push_back({offset,w});
                bytes+=w.size()*4;
            }
            for(auto &[_,c]:next.copies) volumes+=c.volume.count*4;
            // No mapped writes or releases until staging and file replacement
            // succeed. No submission until all page and pose writes complete.
            renderer.retire();
            if(edit) store.save(lib,*edit,damage,tailWords);
            publishing=true;
            renderer.uploadWords(writes);
            if(!packed.empty()) {
                if(ids==resident && !remesh && edit) {
                    auto it=std::lower_bound(ids.begin(),ids.end(),*edit);
                    unsigned word=unsigned(it-ids.begin())*4+3;
                    if(std::bit_cast<unsigned>(poses[word])!=std::bit_cast<unsigned>(a.poses[word]))
                        profile.pending.placement+=renderer.uploadSamples(packed,{&word,1},false);
                } else if(remesh || ids!=resident)
                    profile.pending.placement+=renderer.uploadSamples(packed,{},true);
            }
            profile.pending.upload+=bytes;
            next.writes.clear();
            resident=std::move(ids);
            pages=std::move(next);
            a.treeBytes=(packed.size()-poses.size())*4;
            a.poses=std::move(poses);
            a.draws=std::move(draws);
            a.meshBytes=pages.live()-volumes;
            a.triangles=triangles;
            a.path=a.requested;
            if(edit) selected=*edit;
            privateBytes=pages.live()-pages.common.count*4;
            uploaded=bytes;
            reloaded=store.reads-before;
            evictions+=evicted;
            rebuilt=inspection::rasterized(a.path)?dirty:0;
            profile.pending.fileRead+=reloaded;
            profile.pending.fileWrite+=store.writes-written;
            profile.pending.patchBlocks+=rebuilt;
            notice=std::move(message);
        } catch(const std::runtime_error &e) {
            if(resident.empty() || publishing) throw;
            a.requested=a.path;
            notice=e.what();
        } catch(const std::length_error &e) {
            // The persisted mask budget guarantees a native restart.
            // Very extensive edits can exceed the extra mesh space.
            if(sculpted() && !publishing && resident.empty() && a.requested==Path::greedy) {
                a.requested=Path::skip;
                publish(a,p,renderer,profile);
                notice="Mesh space full   /   Showing edited cells";
                return;
            }
            if(resident.empty() || publishing) throw;
            a.requested=a.path;
            notice=e.what();
        }
    }
};
