#include <cstdlib>
// Match river_mill's single-threaded ordinary allocation control. This
// counts requested bytes during each operation, not resident set size.
namespace requests {
bool recording{};
size_t count{},bytes{},fail=SIZE_MAX;
void start(size_t fault=SIZE_MAX) {recording=true;count=bytes=0;fail=fault;}
void stop() {recording=false;}
}
void *operator new(std::size_t n) {
    if(requests::recording) {
        requests::bytes+=n;
        if(requests::count++==requests::fail)throw std::bad_alloc();
    }
    if(auto p=std::malloc(n?n:1))return p;
    throw std::bad_alloc();
}
void *operator new[](std::size_t n) {return ::operator new(n);}
void operator delete(void *p) noexcept {std::free(p);}
void operator delete(void *p,std::size_t) noexcept {std::free(p);}
void operator delete[](void *p) noexcept {std::free(p);}
void operator delete[](void *p,std::size_t) noexcept {std::free(p);}
