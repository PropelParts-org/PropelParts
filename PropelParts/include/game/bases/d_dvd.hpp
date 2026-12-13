#pragma once
#include <types.h>
#include <lib/egg/core/eggHeap.h>

namespace dDvd {

class loader_c {
public:
    loader_c();

    virtual ~loader_c();
    virtual void freeHeap();

    void *request(const char *name, u8 allocDirection, EGG::Heap *heap);
    bool freeResouce();

    inline void *getBuffer() { return mpBuffer; }
    inline u32 getSize() { return mSize; }
private:
    u32 mSize;
    u32 mCommand;
    EGG::Heap* mpHeap;
    void* mpBuffer;
};

void create(long, EGG::Heap *, EGG::Heap *);

} // namespace dDvd
