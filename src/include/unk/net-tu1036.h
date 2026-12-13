#pragma once
#include "unk/sce-net.h"
#include "unk/nd-http.h"
struct Unk_04f45d0 { uint32_t storage[4]; };
extern "C" int sceRtcGetCurrentTick(uint64_t*);
extern "C" int sceRtcTickAddSeconds(uint64_t*,const uint64_t*,int64_t);
extern "C" double difftime(int64_t,int64_t);

extern uint8_t g_16f12e0;
extern uint64_t g_16f12e8,g_16f12f0;
namespace Unk_NetTime {
inline int32_t frame() {
    return *(int32_t*)((uint8_t*)g_1524a70.field_18+0x250);
}
}
