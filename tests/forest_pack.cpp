#include "forest_pack.hpp"
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>

int main(int argc,char **argv) {
    using namespace clearing::forest;
    using namespace std::filesystem;
    using Clock=std::chrono::steady_clock;
    if(argc!=2)return 1;
    auto start=Clock::now();
    auto loaded=readPack(argv[1]);
    if(!loaded)return 2;
    auto warm=Clock::now();
    Library generated;
    if(loaded->words!=generated.words ||
       std::memcmp(&loaded->report,&generated.report,sizeof(Report)))return 3;
    auto cold=Clock::now();
    std::cout<<"pack bytes "<<file_size(argv[1])<<" load_ms "
             <<std::chrono::duration<double,std::milli>(warm-start).count()
             <<" regenerate_and_compare_ms "<<std::chrono::duration<double,std::milli>(cold-warm).count()<<'\n';
    auto copy=temp_directory_path()/("forest-"+std::to_string(start.time_since_epoch().count())+".asl");
    if(readPack(copy))return 4;
    copy_file(argv[1],copy);
    { std::fstream corrupt(copy,std::ios::in|std::ios::out|std::ios::binary);
      corrupt.seekp(0);corrupt.put('X'); }
    if(readPack(copy))return 5;
    resize_file(copy,31);
    if(readPack(copy))return 6;
    remove(copy);
}
