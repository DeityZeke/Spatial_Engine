// Three small witnesses use original providers. A placement or reader never
// takes ownership of the object it references.
struct Cargo : StaticExperiment {
    static constexpr Box hull{{-.5,0,-.25},{.5,.75,.25}};
    std::shared_ptr<const Domains> scene;
    bool coarse{};
    Cargo() {
        Scene geometry;
        gridBox(geometry,hull,1,0);
        Domain crate{1,2,Rigid::rotation({0,1,0},.273,{.217,.413,-.127}),
                     std::make_shared<const Obstacles>(geometry)};
        Domain deck{2,0,Rigid::rotation({0,1,0},.25,{1.25,1.5,0}),{}};
        scene=Domains::paged(1,std::array{crate,deck});
    }
    bool key(int k) {
        if(k=='V'){coarse=!coarse;return true;}
        auto revision=scene->revision();
        auto part=scene->get(k=='X'?1:2);
        if(k=='X') {
            // Reparent at the same continuous pose, including the far vertex.
            part.parent=part.parent?0:2;
            part.local=part.parent?scene->relative(1,2):scene->world(1);
        } else {
            double step=k=='J'?-.125:.125;
            part.local=Rigid::rotation({0,1,0},step,{step,0,0}).compose(part.local);
        }
        scene=scene->updated(revision,{&part,1});
        return true;
    }
    Values sample() const {
        auto grid=alignedBox(hull);
        auto codec=preview::GridEncoding::choose({&grid,1},coarse).value();
        auto far=codec.encode(hull.hi);
        auto decode=[&](int axis){return pitch*(codec.origin[axis]+Cell(far[axis])*codec.stride);};
        Vec decoded{decode(0),decode(1),decode(2)};
        auto &mount=scene->world(1);
        auto ray=scene->obstacles().first(mount.point({0,2,0}),{0,-1,0},3);
        valid(ray.complete && ray.closestKnown && ray.closestKnown->domain==1);
        return {mount.origin.x,mount.origin.z,double(scene->get(1).parent),ray.closestKnown->metres,
                double(codec.bits),double(codec.stride),double(far[0]),
                length(mount.point(decoded)-mount.point(hull.hi))};
    }
};

struct BlockEdit : StaticExperiment {
    static constexpr Box tool{{.25,.25,0},{.75,.75,1}};
    MaterialCheckpoint record{MaterialAssembly(SolidGeometry::grid,1,{},
        {{{{0,0,0},{1,1,1}},600,1700,.15,20}},20),0,{}};
    SolidOwner reader=std::make_shared<const MaterialAssembly>(record.material);
    unsigned rejected{};
    bool key(int k) {
        auto &m=record.material;
        if(k=='C'){reader=std::make_shared<const MaterialAssembly>(m);return true;}
        if(k=='X') {
            if(m.piece())return false;
            m.cut(tool,m.highWater()+1);
            m.place(m.highWater(),Rigid{{2,0,0}});
            return true;
        }
        if(k=='R') {
            if(!m.piece())return false;
            m.join(m.highWater());
            return true;
        }
        // Exercise a real budget or overlap rejection. The saved model must
        // remain identical before acknowledging the diagnostic command.
        auto before=record.encode();
        try {
            if(m.piece())m.place(m.highWater(),Rigid{{.125,0,0}});
            else m.cutFrom(1,tool,m.highWater()+1,nullptr,EditBudget{1});
        }catch(const std::invalid_argument &) {
            valid(record.encode()==before);
            ++rejected;
            return true;
        }
        throw std::invalid_argument("Unexpected material admission");
    }
    Values sample() const {
        auto &m=record.material;
        auto current=m.solid().body.snapshot();
        auto held=reader->solid().body.snapshot();
        auto blocked=[](const Domains &s) {
            auto cast=s.obstacles().first({.5,.5,-1},{0,0,1},3);
            valid(cast.complete);
            return double(cast.closestKnown.has_value());
        };
        return {m.solid().inventory().mass,m.piece()?m.piece()->inventory().mass:0.,
                double(current->revision()),double(held->revision()),blocked(*current),blocked(*held),
                double(rejected),double(m.solid().fragments.size())};
    }
};

struct Sculpted : StaticExperiment {
    sculpt::Sample stone{sculpt::Form::stone};
    Values state{};
    Sculpted(){measure();}
    bool key(int k) {
        if(k=='X')stone.cut=!stone.cut;
        else stone.form=stone.form==sculpt::Form::stone?sculpt::Form::hill:sculpt::Form::stone;
        measure();
        return true;
    }
    void measure() {
        auto point=stone.centre();
        Vec eye{point.x-.0071,2.8,point.z-.0187};
        Scene narrow;
        auto shape=sculpt::sweep(stone,16,false,[&](Triangle tri) {
            auto [a,b,c]=tri;
            if(eye.x<std::min({a.x,b.x,c.x}) || eye.x>std::max({a.x,b.x,c.x}) ||
               eye.z<std::min({a.z,b.z,c.z}) || eye.z>std::max({a.z,b.z,c.z}))return;
            narrow.items.push_back({unsigned(narrow.items.size()+1),tri,0});
        });
        auto ray=narrow.first(eye,{0,-1,0},4);
        valid(ray.complete);
        double depth=ray.closestKnown?ray.closestKnown->metres:0.;
        state={shape.volume,depth,double(shape.triangles),double(shape.mixed),
               ray.closestKnown?sculpt::value(stone,eye-Vec{0,depth,0},16):0.,
               double(stone.cut),double(stone.form==sculpt::Form::hill),double(ray.closestKnown.has_value())};
    }
    Values sample() const {return state;}
};
