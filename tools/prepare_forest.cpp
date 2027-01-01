#include "forest_pack.hpp"
#include <chrono>
#include <fstream>
#include <iostream>

int main(int argc,char **argv) try {
    if(argc!=2)throw std::invalid_argument("Expected forest output path");
    using namespace clearing::forest;
    auto start=std::chrono::steady_clock::now();
    Library models;
    PackHeader header;
    header.count=Word(models.words.size());
    std::ofstream file(argv[1],std::ios::binary);
    file.exceptions(std::ios::failbit|std::ios::badbit);
    file.write(reinterpret_cast<const char *>(&header),sizeof(header));
    file.write(reinterpret_cast<const char *>(&models.report),sizeof(models.report));
    file.write(reinterpret_cast<const char *>(models.words.data()),models.words.size()*sizeof(Word));
    file.close();
    std::cout<<"Forest preparation "<<header.count<<" words in "
             <<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<" ms\n";
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
