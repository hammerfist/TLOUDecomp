// shared/src/gamelib/ndphys/collision-cast.cpp (TU 948, 0x927ab0..0x9284e5, 42 functions).
// Reconstruction by o55-gphys-6.  Path from the assert file string (0x114514b).
//
// ICollCastJob, the base class of the ray and sphere cast jobs (havok-collision-cast.cpp, TU 958),
// declared in unk/ndphys.h: memory for the probes (caller-provided or taken from one of the Havok
// allocators), the open / close / wait protocol (a spin lock, a "close once" counter and a job
// counter), and the static counter of all cast jobs waited for by HavokClose and the frame code.
//
// Names with image evidence: Open (assert function name), IsAllComplete (assert text
// 'ICollCastJob::IsAllComplete()' in frame-params.cpp), ICollCastJob (message text, see the header).
//
// Several functions of this TU are empty (`ret`) and unreferenced, or referenced only as empty
// virtual slots; their parameters are UNRESOLVED where no caller shows them.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/startup.h"   // Unk_JobHandle, Unk_Allocator, sub_0c6b090, sub_0c84610, g_1524a70
#include "unk/process.h"   // Unk_1524a70_18
#include "unk/msg.h"       // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/memory.h"    // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/ndphys.h"
#include "../../corelib/job/job-system.h"   // sub_0c6a5e0, sub_0c6a740, sub_0c6b160, sub_0c6b440, sub_0c6b4a0

typedef uint8_t  U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef int32_t  I32;
typedef int64_t  I64;

#define COLLISION_CAST_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/collision-cast.cpp"

// Globals of this TU.  g_16d8b58, g_16d8b60 and g_16d8ba8 are reached through their address
// (lea + load: external linkage); the tag buffer, the message switch and the lock are accessed
// directly (internal).
void*          g_16d8b58;
volatile U8    g_16d8b60;   // UNRESOLVED: read and discarded before every wait-all (volatile [I])
Unk_JobHandle* g_16d8ba8;
float          g_1520980 = -3.4028234663852886e+38f;   // .data value 0xff7fffff

static char          s_16d8b90[3];   // kind tag returned by sub_0927ab0
static volatile bool s_16d8b93;      // print the wait message; never written in the image [I volatile]

// Allocator slot +0x80 (inside Unk_Allocator_vtbl::slot_50): true when (size, align) can be
// served [I].  Called with the two arguments only [V 0x927d21].
typedef bool (*Unk_AllocCanAllocFn)(Unk_Allocator* self, U32 size, U32 align);
static inline bool Unk_AllocatorCanAlloc(Unk_Allocator* pAlloc, U32 size, U32 align)
{
    return ((Unk_AllocCanAllocFn)pAlloc->vtbl->slot_50[6])(pAlloc, size, align);
}

// Lock object constructed by the static initialiser only (0x20 bytes at 0x16d8b70; no function of
// the image reads it).  File-local type: no other TU touches it.
struct Unk_CollCastLock
{
    Unk_SpinLock m;
    Unk_CollCastLock()
    {
        __sync_lock_test_and_set(&m.m_word, (int64_t)0);
        m.field_10 = 0;
    }
};

// @func 0x00927ab0
// Kind tag in a static buffer: 'R' for a ray job (kind 1), else 'S'; then 'b' when Open flag
// bit 1 is set, else 'n'.
const char* ICollCastJob::sub_0927ab0() const
{
    U32 flags = field_44;
    s_16d8b90[0] = (char)(((flags & 0x70000) != 0x10000) | 'R');
    s_16d8b90[1] = (flags & 2) ? 'b' : 'n';
    s_16d8b90[2] = 0;
    return s_16d8b90;
}

// @func 0x00927af0
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_0927af0()
{
}

// @func 0x00927b00
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_0927b00()
{
}

// @func 0x00927b10 sym=_ZN12ICollCastJobC2Ev
// Constructor: the lock, then the base reset (inlined).
ICollCastJob::ICollCastJob()
{
    __sync_lock_test_and_set(&field_20.m_word, (int64_t)0);
    field_20.field_10 = 0;
    ICollCastJob::vf_00();
}

// @func 0x00927ba0
// Reset (slot +0x00, pure in this class; the derived resets tail-call it).
void ICollCastJob::vf_00()
{
    field_40 = 0xdeadf00d;
    field_48 = 0;
    field_4c = 0xffffffff;
    field_80 = NULL;
    field_50 = 0;
    // INFERRED: +0x94..+0xab and +0x58..+0x6f are each cleared as one 0x18-byte block (16 + 8
    // byte stores, not per field).
    __builtin_memset(&field_94, 0, 0x18);
    field_44 = 0xffff;
    __builtin_memset(&m_pTempCastMemory, 0, 0x18);
    __sync_lock_test_and_set(&field_20.m_word, (int64_t)0);   // lock word cleared again
    g_16d8b58 = NULL;
}

// @func 0x00927c10 sym=_ZN12ICollCastJobD2Ev
// @func 0x00927c90 sym=_ZN12ICollCastJobD0Ev
// Destructor: closes the job (slot +0x20 body, inlined); the deleting destructor 0x927c90 then
// frees with operator delete.
ICollCastJob::~ICollCastJob()
{
    ICollCastJob::vf_20();
}

// @func 0x00927c80
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_0927c80()
{
}

// @func 0x00927cf0
// True when the job's allocator (contexts 0x20 / 0x21 by flags & 3) or the fallback allocator can
// serve (size, align).  Unreferenced.
bool ICollCastJob::sub_0927cf0(U32 size, U32 align) const
{
    Unk_Allocator* pAlloc = (field_44 & 3) ? sub_0915c20() : sub_0915c40();
    if (Unk_AllocatorCanAlloc(pAlloc, size, align))
        return true;
    return Unk_AllocatorCanAlloc(sub_0917750((U16)field_44), size, align);
}

// @func 0x00927d60
// Probe memory for Open: from the job's allocator when Havok is running (sub_08e4210) and the
// allocator has room; otherwise *pOutOfMemory is set (for the 0x21 allocator only while
// sub_0917790 holds), the time of the event is kept at most every 5 s (the message it throttled is
// not in this build), and the memory comes from the fallback allocator, which bit 24 records.
// a3..a5 are never read and Open leaves their registers unset: UNRESOLVED.
void* ICollCastJob::sub_0927d60(U32 size, U32 align, I32 a3, I32 a4, I32 a5, bool* pOutOfMemory)
{
    void* p = NULL;
    if (sub_08e4210()) {
        if (field_44 & 3) {
            Unk_Allocator* pAlloc = sub_0915c20();
            if (Unk_AllocatorCanAlloc(pAlloc, size, align)) {
                p = pAlloc->vtbl->slot_48(pAlloc, size, align, "", 0, "");
            } else {
                if (pOutOfMemory)
                    *pOutOfMemory = true;
                I32 ticks;
                sub_08e4190(&ticks);
                float t = (float)ticks / 300.0f;
                if (t - g_1520980 >= 5.0f)
                    g_1520980 = t;
            }
        } else {
            Unk_Allocator* pAlloc = sub_0915c40();
            if (Unk_AllocatorCanAlloc(pAlloc, size, align)) {
                p = pAlloc->vtbl->slot_48(pAlloc, size, align, "", 0, "");
            } else if (sub_0917790()) {
                if (pOutOfMemory)
                    *pOutOfMemory = true;
                I32 ticks;
                sub_08e4190(&ticks);
                float t = (float)ticks / 300.0f;
                if (t - g_1520980 >= 5.0f)
                    g_1520980 = t;
            }
        }
    }
    U32 flags = field_44;
    field_44 = (flags & ~0x1000000u) | ((U32)(p == NULL) << 24);
    if (p == NULL) {
        Unk_Allocator* pAlloc = sub_0917750((U16)flags);
        p = pAlloc->vtbl->slot_48(pAlloc, size, align, "", 0, "");
    }
    return p;
}

// @func 0x00927ec0
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_0927ec0()
{
}

// @func 0x00927ed0
// Frame number of the clock block g_1524a70.field_18: +0x30 when bit 24 is set, else +0x38.
// Unreferenced (inlined into Open and sub_0927ef0).  Fields at +0x30 / +0x38 [V], roles [I].
U32 ICollCastJob::sub_0927ed0() const
{
    const U8* pClock = (const U8*)g_1524a70.field_18;
    const U32* pFrame = (field_44 & 0x1000000) ? (const U32*)(pClock + 0x30) : (const U32*)(pClock + 0x38);
    return *pFrame;
}

// @func 0x00927ef0
// True with caller memory (bit 23); otherwise the frame at Open must be the current one, or for
// jobs without Open flags 0..1 also the previous one.
bool ICollCastJob::sub_0927ef0() const
{
    U32 flags = field_44;
    if (flags & 0x800000)
        return true;
    U32 frame = sub_0927ed0();
    if (flags & 3)
        return field_4c == frame;
    return field_4c == frame || field_4c + 1 == frame;
}

// @func 0x00927f40
// Value of sub_0c6b440 (job-system.cpp) raised to at least 4 (flags & 0x1001) or 6 (otherwise);
// unchanged for flags & 0x802.  Called by the Havok cast job entry points (TU 1003).  Role [I].
int32_t ICollCastJob::sub_0927f40(U32 flags)
{
    I32 n = (I32)sub_0c6b440();
    if (flags & 0x802)
        return n;
    if (flags & 0x1001)
        return n > 3 ? n : 4;
    return n > 5 ? n : 6;
}

// @func 0x00927f80
// Waits for an open, kicked job (bits 19 and 21, not 20): waits on its counter, then under the
// lock runs the completion slot once.
void ICollCastJob::sub_0927f80()
{
    if ((field_44 & 0x380000) != 0x280000)
        return;
    if (field_80)
        sub_0c6b160(field_80, 0, 0);
    Unk_SpinLockAcquire(&field_20.m_word);
    if (!(field_44 & 0x100000)) {
        field_44 |= 0x100000;
        vf_48();
    }
    Unk_SpinLockRelease(&field_20.m_word);
}

// @func 0x00928030
// Open: closes a job still open, records the probe count and a4, keeps Open flags in bits 0..15
// and marks the job open; with probes, takes memory for vf_08(count, a2) bytes (pResultBuffer when
// given, which must be 16-byte aligned) and asserts on failure.  Records the current frame.
// a6 is not read (the derived Opens pass it on).
void ICollCastJob::Open(U32 count, U32 a2, U32 flags, U32 a4, void* pResultBuffer, I32 a6)
{
    U32 jobFlags = field_44;
    if (jobFlags & 0x80000) {
        vf_20();
        jobFlags = field_44;
    }
    field_48 = a4;
    field_50 = count;
    m_pTempCastMemory = NULL;
    field_60 = NULL;
    field_68 = NULL;
    __sync_lock_test_and_set(&field_70, (int64_t)1);
    field_44 = (jobFlags & 0xff470000) | (U16)flags | 0x80000;
    if (count) {
        U32 bytes = vf_08(count, a2);
        bool outOfMemory = false;
        if (pResultBuffer) {
            RECON_ASSERT(!((uintptr_t)pResultBuffer & 0xF), "!(uintptr_t(pResultBuffer) & 0xF)",
                         COLLISION_CAST_FILE, "Open", 0x1e7);
            m_pTempCastMemory = pResultBuffer;
            field_44 |= 0x800000;
        } else {
            m_pTempCastMemory = sub_0927d60(bytes, 0x10, 0, 0, 0, &outOfMemory);
        }
        RECON_ASSERTF(m_pTempCastMemory, "m_pTempCastMemory", COLLISION_CAST_FILE, "Open", 0x1f1,
                      "Out of collision cast memory");
        field_68 = (U8*)m_pTempCastMemory + bytes;
    }
    field_4c = sub_0927ed0();
}

// @func 0x009281d0
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_09281d0()
{
}

// @func 0x009281e0
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_09281e0()
{
}

// @func 0x009281f0
// Close (slot +0x20; the derived closes tail-call it): once per Open (field_70 counts the
// calls), waits for the job counter when the job system exists and drops it, then clears the
// open and kicked bits.
void ICollCastJob::vf_20()
{
    if (field_44 & 0x80000) {
        if (__sync_fetch_and_add(&field_70, (int64_t)1) <= 1) {
            if (sub_0c6b4a0() && field_80) {
                sub_0c6b090(field_80, 0, 0);
                field_80 = NULL;
            }
            field_44 &= ~0x280000u;
        }
    }
}

// @func 0x00928250
// field_70 = value (atomic exchange).  Unreferenced.
void ICollCastJob::sub_0928250(U32 value)
{
    __sync_lock_test_and_set(&field_70, (int64_t)value);
}

// @func 0x00928260
// Called from havok.cpp (0x9341c0): sub_08e4470, then waits for all cast jobs.
void ICollCastJob::sub_0928260()
{
    sub_08e4470();
    (void)g_16d8b60;
    sub_09282b0();
}

// @func 0x009282b0
// Waits for the counter of all cast jobs.  Unreferenced (inlined into its callers).
void ICollCastJob::sub_09282b0()
{
    (void)g_16d8b60;
    if (s_16d8b93) {
        sub_0c84610(2);
        sub_0c84640("ICollCastJob: Waiting for all jobs\n");
    }
    if (g_16d8ba8)
        sub_0c6b160(g_16d8ba8, 0, 0);
}

// @func 0x00928300
// HavokInit: creates the counter of all cast jobs.
void ICollCastJob::sub_0928300()
{
    g_16d8ba8 = sub_0c6a5e0("", 0, "", 0);
}

// @func 0x00928330
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_0928330()
{
}

// @func 0x00928340
// HavokClose: waits for all cast jobs, frees the counter.
void ICollCastJob::sub_0928340()
{
    sub_09282b0();
    sub_0c6a740(g_16d8ba8);
    g_16d8ba8 = NULL;
}

// @func 0x009283b0
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_09283b0()
{
}

// @func 0x009283c0
// Empty; tail-called by 0x6ed4e0 (cedgedb.cpp TU 709) with three arguments whose types are
// UNRESOLVED (a pointer-sized value and two values derived from a loaded qword).
void sub_09283c0(void* a0, uint64_t a1, uint64_t a2)
{
}

// @func 0x009283d0
// IsAllComplete [string-evidence: assert text 'ICollCastJob::IsAllComplete()']: no counter, or
// its value is 0.
bool ICollCastJob::IsAllComplete()
{
    Unk_JobHandle* pCounter = g_16d8ba8;
    if (pCounter == NULL)
        return true;
    return pCounter->field_20 == 0;
}

// @func 0x009283f0
// Valid job (magic 0xdeadf00d) whose id is `id`.  Unreferenced.
bool ICollCastJob::sub_09283f0(U32 id) const
{
    if (field_40 != 0xdeadf00d)
        return false;
    return field_94 == id;
}

// @func 0x00928410
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_0928410()
{
}

// @func 0x00928420
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_0928420()
{
}

// @func 0x00928430
// Empty; called with the job by the completion slots of both jobs (0x935ee3, 0x937153).
void ICollCastJob::sub_0928430()
{
}

// @func 0x00928440
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_0928440()
{
}

// @func 0x00928450
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_0928450()
{
}

// @func 0x00928460
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_0928460()
{
}

// @func 0x00928470
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_0928470()
{
}

// @func 0x00928480
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_0928480()
{
}

// @func 0x00928490
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_0928490()
{
}

// @func 0x009284a0
// Slot +0x28: returns 0 (the ray job's override 0x936ef0 too).  Return type UNRESOLVED.
U32 ICollCastJob::vf_28()
{
    return 0;
}

// @func 0x009284b0
// Slot +0x30: empty (debug draw [I]).
void ICollCastJob::vf_30(U32 a1, I32 a2, I32 a3, const Unk_Vec4* pA, const Unk_Vec4* pB)
{
}

// @func 0x009284c0
// Slot +0x48: empty (run once by sub_0927f80 when the job completes).
void ICollCastJob::vf_48()
{
}

// @func 0x009284d0 sym=_GLOBAL__sub_I_collision_cast.cpp
// Static initialiser: constructs the lock at 0x16d8b70.
static Unk_CollCastLock s_16d8b70;
