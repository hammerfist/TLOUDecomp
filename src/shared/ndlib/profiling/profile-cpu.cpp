// profile-cpu.cpp
//
// TU 1230 (0xa863b0..0xa8680e, 11 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/profiling/profile-cpu.cpp
//
// CPU profiling helpers around the profiler (sub_0a81b60): timed markers stamped with the
// time-stamp counter, ProfileNugget [N] ('IsPointerAligned(this, kAlign4)' [N]), a
// formatted marker (0x80-byte buffer) and a scoped timer that adds its elapsed ticks
// and a count to a counter atomically.  Names other than ProfileNugget are placeholders.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"   // RECON_ASSERT

#include <stdint.h>
#include <stdarg.h>

typedef uint8_t  U8;
typedef uint32_t U32;
typedef uint64_t U64;
typedef int64_t  I64;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/profiling/profile-cpu.cpp";

static inline U64 Unk_ReadTsc()
{
    return __builtin_ia32_rdtsc();
}

// Profiler (TU 1222/1223, not reconstructed here).
struct Unk_ProfileMarker
{
    U64         m_start;    // +0x00 [V]
    U64         m_end;      // +0x08 [V]
    U32         m_jobId;    // +0x10 [V]
    U32         pad_14;
    U64         field_18;   // +0x18 [V]
    const void* m_pName;    // +0x20 [V]
    U64         field_28;   // +0x28 [V]
};
void*              sub_0a81b60();                           // the profiler
Unk_ProfileMarker* sub_0a82150(void* pProfiler, U8 thread);
void*              sub_0a82810(void* pProfiler, U32 id);
void               sub_0a82300(void* pProfiler, const char* text);
U64                sub_0c69540();                           // current profile thread index [I]
I64                GetActiveJobId();                        // 0xc68c90 (job-system.cpp)

class Unk_ProfileScope;
void sub_0a82930(Unk_ProfileScope* p);

// @func 0x00a863b0 sym=_ZL11sub_0a863b0PcmPKcz
// @func 0x00a86470 sym=_ZL11sub_0a86470PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a863b0, sub_0a86470)

// @func 0x00a86590
// INFERRED: open a timed marker for the current thread (job id recorded for threads 0..5).
Unk_ProfileMarker* sub_0a86590(const void* pName)
{
    const U64 thread = sub_0c69540();
    Unk_ProfileMarker* pMarker = sub_0a82150(sub_0a81b60(), (U8)thread);
    if (pMarker) {
        pMarker->m_pName = pName;
        pMarker->m_start = Unk_ReadTsc();
        if (thread <= 5) {
            pMarker->m_jobId = (U32)GetActiveJobId();
            pMarker->field_18 = 0;
        }
    }
    return pMarker;
}

// @func 0x00a86600
// INFERRED: close a timed marker.
void sub_0a86600(Unk_ProfileMarker* pMarker)
{
    if (pMarker)
        pMarker->m_end = Unk_ReadTsc();
}

class ProfileNugget
{
public:
    ProfileNugget(U32 id, void* p);
    void sub_0a86690();

    U32   field_00;   // +0x00 [V]
    U32   pad_04;
    void* field_08;   // +0x08 [V] profiler entry of `id`
    void* field_10;   // +0x10 [V]
};

// @func 0x00a86620 sym=_ZN13ProfileNuggetC2EjPv
ProfileNugget::ProfileNugget(U32 id, void* p)
{
    field_00 = 0;
    field_10 = p;
    RECON_ASSERT(((uintptr_t)this & 3) == 0, "IsPointerAligned(this, kAlign4)", s_file,
                 "ProfileNugget", 0x35);
    field_08 = sub_0a82810(sub_0a81b60(), id);
}

// @func 0x00a86690
void ProfileNugget::sub_0a86690()
{
    field_08 = sub_0a82810(sub_0a81b60(), 0);
}

// @func 0x00a866c0
// No callers found.
void sub_0a866c0(Unk_ProfileMarker** ppMarker, U64 value)
{
    if (Unk_ProfileMarker* pMarker = *ppMarker)
        pMarker->field_28 = value;
}

// @func 0x00a866d0
// INFERRED: formatted marker text (no callers found).
void sub_0a866d0(const char* fmt, ...)
{
    char text[0x80];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    sub_0a82300(sub_0a81b60(), text);
}

class Unk_ProfileScope
{
public:
    void sub_0a867b0(void* p);

    volatile U64 field_00;   // +0x00
    U64          field_08;
    volatile U64 field_10;   // +0x10
    U64          field_18;
    void*        field_20;   // +0x20
};

// @func 0x00a867b0
// No callers found.
void Unk_ProfileScope::sub_0a867b0(void* p)
{
    field_20 = p;
    __atomic_exchange_n(&field_00, 0, __ATOMIC_SEQ_CST);
    __atomic_exchange_n(&field_10, 0, __ATOMIC_SEQ_CST);
    sub_0a82930(this);
}

// Accumulating counter: ticks at +0, count at +0x10.
struct Unk_ProfileCounter
{
    volatile U64 m_ticks;   // +0x00
    U64          pad_08;
    volatile U64 m_count;   // +0x10
};

class Unk_ScopedTimer
{
public:
    Unk_ScopedTimer(Unk_ProfileCounter* pCounter);
    ~Unk_ScopedTimer();

    U64                 m_start;      // +0x00
    Unk_ProfileCounter* m_pCounter;   // +0x08
};

// @func 0x00a867d0 sym=_ZN15Unk_ScopedTimerC2EP18Unk_ProfileCounter
Unk_ScopedTimer::Unk_ScopedTimer(Unk_ProfileCounter* pCounter)
{
    m_pCounter = pCounter;
    m_start = Unk_ReadTsc();
}

// @func 0x00a867f0 sym=_ZN15Unk_ScopedTimerD2Ev
Unk_ScopedTimer::~Unk_ScopedTimer()
{
    __atomic_fetch_add(&m_pCounter->m_ticks, Unk_ReadTsc() - m_start, __ATOMIC_SEQ_CST);
    __atomic_fetch_add(&m_pCounter->m_count, 1, __ATOMIC_SEQ_CST);
}
