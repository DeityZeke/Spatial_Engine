#include "forest_pack.hpp"
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <chrono>
#include <iostream>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>

namespace clearing::forest {
namespace {
#include "forest_manifest.hpp"
bool matches(std::vector<unsigned char> &data) {
    BCRYPT_ALG_HANDLE algorithm{};
    if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return false;
    unsigned char digest[32]{};
    BCRYPT_HASH_HANDLE hash{};
    auto status=BCryptCreateHash(algorithm,&hash,nullptr,0,nullptr,0,0);
    if(status>=0) {
        status=BCryptHashData(hash,data.data(),ULONG(data.size()),0);
        if(status>=0)status=BCryptFinishHash(hash,digest,sizeof(digest),0);
        BCryptDestroyHash(hash);
    }
    BCryptCloseAlgorithmProvider(algorithm,0);
    if(status<0)return false;
    constexpr char hex[]="0123456789abcdef";
    for(unsigned i=0;i<sizeof(digest);++i)
        if(hex[digest[i]>>4]!=forestDigest[2*i] || hex[digest[i]&15]!=forestDigest[2*i+1])return false;
    return true;
}
}
std::optional<Library> readPack(const std::filesystem::path &path) {
    std::ifstream in(path,std::ios::binary|std::ios::ate);
    if(!in || in.tellg()!=std::streamoff(forestBytes))return {};
    std::vector<unsigned char> data(forestBytes);
    if(!in.seekg(0).read(reinterpret_cast<char *>(data.data()),data.size()) || !matches(data))return {};
    PackHeader header,expected;
    std::memcpy(&header,data.data(),sizeof(header));
    expected.count=header.count;
    if(header!=expected || header.count>maxWords-libraryOffset ||
       forestBytes!=sizeof(header)+sizeof(Report)+sizeof(Word)*header.count)return {};
    Report reports;
    auto payload=data.data()+sizeof(header);
    std::memcpy(&reports,payload,sizeof(reports));
    std::vector<Word> words(header.count);
    std::memcpy(words.data(),payload+sizeof(reports),words.size()*sizeof(Word));
    return Library(std::move(words),reports);
}
void configurePack() {
    // Register the immutable factory before starting any threads. Even the
    // main menu stays independent of forest I/O until the first consumer.
    Library::loader=[]()->std::optional<Library> {
        auto start=std::chrono::steady_clock::now();
        wchar_t name[32768];
        auto n=GetModuleFileNameW(nullptr,name,std::size(name));
        if(!n || n>=std::size(name))return {};
        auto models=readPack(std::filesystem::path(name).parent_path()/"forest.asl");
        if(std::getenv("SPATIAL_STARTUP"))
            std::cout<<"Forest pack "<<(models?"accepted":"unavailable, regenerating")<<" bytes="<<forestBytes
                     <<" read_ms="<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<'\n';
        return models;
    };
}
}
