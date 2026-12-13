#pragma once
#include "unk/game-net.h"
#include "unk/ndphys.h"
extern void* vt_14b2458[];
void sub_0927c10(Unk_CastJob*);
void operator delete(void*) noexcept;
struct Unk_NetProbes {
    void** table;
    Unk_ProcessHandle owner;
    Unk_Vec4 offset, secondary;
    Locator last;
    Unk_Vec4 normal;
    Unk_SimpleProbe probes[3];
    U8 storage[0xd0];
    bool hit;
    Unk_CastJob* job() { return (Unk_CastJob*)storage; }
};
static_assert(offsetof(Unk_NetProbes,hit)==0x320, "probe layout");
static_assert(sizeof(Unk_NetProbes)==0x330, "allocation size");
