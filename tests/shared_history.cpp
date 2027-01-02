#include "shared_world.hpp"
#include "save_file.hpp"
#include <chrono>
#include <iostream>

int main(int argc,char **argv) try {
    using namespace clearing::shared;
    namespace fs=std::filesystem;
    using spatial::save::read;
    if(argc!=2)return 1;
    // Actual G1g embedded session, 51 definitions. Preserve its claims
    // when re-saving under the extended physical catalogue.
    auto materials=MaterialScene::restore(read(fs::path(argv[1])/"g1g.mat"));
    auto upgraded=materials.checkpoint();
    auto previous=materials.view(1);
    if(previous.items.size()!=4 || previous.items[0].cuts.empty() || previous.storedKg<=0 ||
       upgraded.at(3)!='1' || MaterialScene::restore(upgraded).view(1)!=previous)
        throw std::runtime_error("G1g workshop migration");
    std::cout<<"G1g MAT1 preserved edited workshop and delivered mass "<<previous.storedKg<<" kg\n";
    // Copies of four original, independently created pre-C3 QA checkpoints.
    // Save only to disposable storage. A direct re-save must preserve the
    // complete original v1 envelope and its embedded SRVB checkpoint.
    const struct {const char *name;unsigned step;} cases[]={
        {"p1qa.srv",732},{"p1iqa.srv",736},{"p1kqa.srv",742},{"p2checkqa.srv",731}};
    auto tmp=fs::temp_directory_path()/("shared-v1-"+std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count())+".srv");
    for(auto [name,step]:cases) {
        auto source=fs::path(argv[1])/name;
        auto bytes=read(source);
        fs::copy_file(source,tmp);
        Options options;
        options.file=tmp;
        options.resume=true;
        Authority world(options);
        if(world.metrics().physical!=step)throw std::runtime_error("bad restored step");
        world.save();
        auto saved=read(tmp);
        fs::remove(tmp);
        if(saved!=bytes)throw std::runtime_error(std::string("changed v1 checkpoint ")+name);
        for(int i=0;i<120;++i)world.tick();
        if(world.metrics().physical!=step+120)throw std::runtime_error("clock did not restart");
        std::cout<<name<<" resumed at "<<step<<", exact round trip and 120 steps\n";
    }
    // Captured after the stationSaveVersion assertion of the reviewed
    // e0d127e shared_stations test. The wheel has water in flight.
    auto original=fs::path(argv[1])/"e0d127e.srv";
    fs::copy_file(original,tmp);
    Options options;
    options.file=tmp;
    options.resume=true;
    Authority host(options);
    host.save();
    if(read(tmp)!=read(original))throw std::runtime_error("changed v2 checkpoint");
    fs::remove(tmp);
    auto seat=std::make_shared<Channel>();
    if(!host.join(seat,true))throw std::runtime_error("v2 join");
    host.publish();
    auto f=seat->take().frame;
    if(f->physical!=59 || !seat->send({f->stamp.generation,f->self.visit,1,Action::visit,
                                      0.,0.,{},unsigned(Trial::wheel)}))throw std::runtime_error("v2 clock");
    host.tick();host.publish();
    f=seat->take().frame;
    if(f->sample.steps!=59 || f->sample.values[4]<=0. ||
       !seat->send({f->stamp.generation,f->self.visit,2,Action::resume}))throw std::runtime_error("v2 transit");
    host.tick();host.publish();
    if(seat->take().frame->sample.steps!=60)throw std::runtime_error("v2 restart");
    std::cout<<"e0d127e.srv exact v2, resumed wheel with transit at step 59\n";
    // C3i stock after cutting #601, depositing and releasing the guide.
    // Loading it under an extended catalogue must never seed the new plan.
    fs::copy_file(fs::path(argv[1])/"16ba4f3.srv",tmp);
    for(unsigned pass=0;pass<2;++pass) {
        Authority old(options);
        auto user=std::make_shared<Channel>();
        if(!old.join(user,true))throw std::runtime_error("v6 join");
        old.publish();
        auto start=user->take().frame;
        if(!user->send({start->stamp.generation,start->self.visit,1,Action::objects}))
            throw std::runtime_error("v6 workshop entry");
        old.tick();old.publish();
        auto frame=user->take().frame;
        if(!frame->objects)throw std::runtime_error("missing v6 stock");
        auto &v=*frame->objects;
        if(v.items.size()!=4 || v.items[0].pose.definition!=0 || v.items[0].ticks!=22 ||
           v.items[0].cuts.size()!=1 || v.items[1].pose.definition!=0 || !v.items[1].cuts.empty() ||
           std::abs(v.storedKg-.010986328125)>1.e-10)
            throw std::runtime_error("substituted v6 history");
        if(!pass)old.save();
    }
    fs::remove(tmp);
    std::cout<<"16ba4f3.srv resumed the original pair, damage, settlement and delivered stock twice\n";
} catch(const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
}
