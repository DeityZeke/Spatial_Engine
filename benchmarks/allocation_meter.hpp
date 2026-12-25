#pragma once
#include <algorithm>
#include <cstdlib>
#include <new>
#include <cstdint>
#include <cstddef>

// Include in exactly one translation unit of the instrumented executable.
// Single-threaded benchmark only. Measure requested bytes through ordinary
// C++ allocations, including the overlap of old, staged and scratch state.
namespace allocation {
struct alignas(std::max_align_t) Header {size_t size;};
size_t live{},peak{},calls{};
}
void *operator new(size_t n) {
    using namespace allocation;
    if(n>SIZE_MAX-sizeof(Header)) throw std::bad_alloc();
    auto p=static_cast<Header*>(std::malloc(sizeof(Header)+n));
    if(!p) throw std::bad_alloc();
    p->size=n;
    ++calls;
    live+=n;peak=std::max(live,peak);
    return p+1;
}
void operator delete(void *ptr) noexcept {
    if(!ptr) return;
    auto p=static_cast<allocation::Header*>(ptr)-1;
    allocation::live-=p->size;
    std::free(p);
}
void *operator new[](size_t n) {return ::operator new(n);}
void operator delete[](void *p) noexcept {::operator delete(p);}
void operator delete(void *p,size_t) noexcept {::operator delete(p);}
void operator delete[](void *p,size_t) noexcept {::operator delete(p);}
