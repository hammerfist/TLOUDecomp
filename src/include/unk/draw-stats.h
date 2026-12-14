#pragma once
#include "unk/render.h"
#include "unk/startup.h"
#include "unk/ndlib-io.h"
#include <x86intrin.h>
extern uint8_t g_181a770[];
extern const char* g_14f2ce0[27];
void sub_0badd90(Unk_WindowContext*, float, float, uint32_t, const char*, ...);

namespace DrawStats1436 {
struct Histogram {
    uint64_t bins[31], count;
};
struct Counters {
    uint64_t value[5], pad, lock, spare;
};
struct Pass {
    uint64_t visible, drawn;
    Counters counters;
    uint64_t field_50, tail;
};
struct Frame {
    uint64_t header[2];
    Pass passes[27];
};
struct Stats {
    Frame frames[4];
    uint32_t current;
    float fps, seconds;
    uint32_t framesSeen, lastFrame;
    Histogram histogram;
};
static_assert(sizeof(Frame)==0xa30 && sizeof(Stats)==0x29d8,"stats layout");

inline void enabled() { g_1aa0100=g_181a770[0xdb]!=0; }
inline uint32_t coord(int offset) { return *(uint32_t*)((uint8_t*)&g_179f820+offset); }
inline void unlock(Counters& c) { __atomic_exchange_n(&c.lock,0,__ATOMIC_SEQ_CST); }
inline void add(Counters& c,const Counters& other) {
    for (unsigned spin=1; ; ++spin) {
        uint64_t expected=0;
        if (!__atomic_load_n(&c.lock,__ATOMIC_RELAXED) &&
            __atomic_compare_exchange_n(&c.lock,&expected,~uint64_t(0),false,__ATOMIC_SEQ_CST,__ATOMIC_RELAXED))
            break;
        if (spin>10000) sub_0c823f0(1);
        _mm_pause();
    }
    _mm_lfence();
    for (int i=0;i<5;++i) c.value[i]+=other.value[i];
    _mm_sfence();
    unlock(c);
}
}
void sub_0c224b0(DrawStats1436::Frame*);
