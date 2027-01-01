#include "shared_world.hpp"
#include "save_file.hpp"
#include <chrono>
#include <iostream>

int main(int argc,char **argv) try {
    using namespace clearing::shared;
    namespace fs=std::filesystem;
    using spatial::save::read;
    if(argc!=2)return 1;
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
} catch(const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
}
