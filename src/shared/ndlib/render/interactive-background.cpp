// shared/src/ndlib/render/interactive-background.cpp (TU 1236, 0xa9ff00..0xaa49a9, 36 functions;
// 36 here).  Reconstruction by render-11.  Path from the assert strings of LoginLevel
// (unique-cpp-path-string).
//
// The interactive background manager (Unk_InteractiveBg, unk/render.h, 0xf240 bytes, one instance
// in g_179ca28 created by sub_0aa4890): per-level data registered by LoginLevel / removed by
// sub_0aa43b0, an instance list (+0x110) and a billboard list (+0x4120), the debug-menu settings
// (+0xa924..), a copy of the frame camera (+0xa950) that is the argument of the two frame jobs
// InteractiveBackgroundJob / InteractiveBackgroundBillboardsJob, and a queue of script events
// (+0xad70) broadcast on the main thread.
//
// Locks: +0xaf80 is the corelib spin lock (unk/memory.h); +0xafa0 is a reader/writer word:
// readers add 1 to the count in bits 0..62, the writer sets bit 63 once the word is 0.
//
// sub_0aa0800 (element refresh, file-local view IB_Element of the +0x4120 list) added by
// render-27.  Added by render-48: sub_0aa0ff0 (plant animation and list compaction), sub_0aa24e0
// (billboard matrices) and LoginLevel; they fill the padding of Unk_IbgPrototype /
// Unk_IbgLevelData (unk/render.h) and add fields to the file-local IB_ElementSet / IB_Element.
// sub_0aa0ff0 calls sub_0aa04c0 where the image has it inlined.  Not reconstructed: none.
//
// Names with image evidence: InteractiveBackgroundJob, InteractiveBackgroundBillboardsJob (job
// name strings registered with their entry points by the static initialiser), LoginLevel (assert
// function name).  Menu labels give the setting field names.  Everything else keeps placeholders.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"          // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/corelib-memory.h"  // operator new (size, Unk_AllocContext*)
#include "unk/job.h"             // Unk_JobNameRecord, sub_0002570
#include "unk/process.h"         // Unk_BoxedValue, sub_0a80bb0
#include "unk/sfx-process.h"     // sub_0703250
#include "unk/state-script.h"    // g_1642b90, sub_0777390
#include "unk/ndlib-util.h"      // sub_0becb40
#include "unk/text.h"            // sub_0be7470, sub_0be7bb0
#include "unk/dmenu.h"           // g_172e1b0, g_172e3b8
#include "unk/level.h"           // Unk_DMenu / Unk_DMenuItem and their constructors
#include "unk/render.h"
#include "../../corelib/job/job-system.h"   // sub_0c6a5e0, sub_0c6ad30, sub_0c6b090

// @func 0x00a9ff00 sym=_ZL11sub_0a9ff00PcmPKcz
// @func 0x00a9ffc0 sym=_ZL11sub_0a9ffc0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a9ff00, sub_0a9ffc0)

Unk_InteractiveBg* g_179ca28;

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/interactive-background.cpp";

// Job-name records (.bss 0x179ca38 / 0x179ca50), filled by the static initialiser.
static Unk_JobNameRecord g_179ca38;
static Unk_JobNameRecord g_179ca50;

// ---------------------------------------------------------------------------------------------
// Reader/writer word at +0xafa0 (inlined everywhere in this TU).
static inline void IB_ReadLock(volatile int64_t* p)
{
    for (;;) {   // [V 0xaa0fb0..0xaa0fc9]
        const int64_t cur = *p & 0x7fffffffffffffffLL;
        if (__sync_bool_compare_and_swap(p, cur, cur + 1))
            break;
    }
    __builtin_ia32_lfence();
}
static inline void IB_ReadUnlock(volatile int64_t* p)
{
    __builtin_ia32_sfence();
    __sync_fetch_and_sub(p, (int64_t)1);   // lock dec
}
static inline void IB_WriteLock(volatile int64_t* p)
{
    while (!__sync_bool_compare_and_swap(p, (int64_t)0, (int64_t)0x8000000000000000ULL)) {
    }   // [V 0xaa4480]
    __builtin_ia32_lfence();
}

// Lowest set bit of the level bit set at or above `from` (48 entries), or ~0 when none
// [V 0xaa43c8..0xaa43e4 first, 0xaa4414..0xaa4455 next].  INFERRED: an inlined bit-array iterator.
static inline uint64_t IB_FirstLevel(const Unk_InteractiveBg* p)
{
    const uint64_t bits = p->m_usedLevels;
    return bits ? (uint64_t)__builtin_ctzll(bits) : ~(uint64_t)0;
}
static inline uint64_t IB_NextLevel(const Unk_InteractiveBg* p, uint64_t index)
{
    const uint64_t bit = (uint64_t)1 << (index & 63);
    const uint64_t rest = (&p->m_usedLevels)[index >> 6] & ~(bit | (bit - 1));
    return rest ? ((index | 63) - (uint64_t)__builtin_clzll(rest & (0 - rest))) : ~(uint64_t)0;
}

// ---------------------------------------------------------------------------------------------
// @func 0x00aa00e0 sym=_ZN17Unk_InteractiveBgC2Ev
// Constructor: the camera member's constructor, cleared level set, both locks, the 48 embedded
// backgrounds (sub_0a9abc0), empty lists and the menu defaults (on, on, on, off; 15 / 2 / 16 / 2).
Unk_InteractiveBg::Unk_InteractiveBg()
{
    m_usedLevels = 0;
    __sync_lock_test_and_set(&m_eventLock, (int64_t)0);
    m_af90 = 0;
    __sync_lock_test_and_set(&m_rwLock, (int64_t)0);
    for (int i = 0; i < 48; ++i)   // unrolled in the image [V 0xaa0176..0xaa03aa]
        sub_0a9abc0(&m_backgrounds[i]);
    m_num000 = 0;
    m_numInstances = 0;
    m_debugDraw = false;
    m_debugDrawBb = false;
    m_animatePlantsJob = false;
    m_overwriteSettings = false;
    m_enable = true;
    m_enableBillboard = true;
    m_billboardJob = true;
    m_speedAccel = 15;          // 0x116b000 = { 15, 2, 16, 2 }
    m_speedDamping = 2;
    m_speedAccelTouch = 16;
    m_speedDampingTouch = 2;
    m_numLevels = 0;
    m_firstBillboard = -1;
    m_numEvents = 0;
    m_a940 = 0;
    m_pJobCounter = NULL;
}

// @func 0x00aa0440
// Empties the instance, billboard and event lists and the level set; releases the event lock.
void sub_0aa0440(Unk_InteractiveBg* p)
{
    p->m_numInstances = 0;
    p->m_numBillboards = 0;
    p->m_firstBillboard = -1;
    p->m_pJobCounter = NULL;
    p->m_usedLevels = 0;
    p->m_numEvents = 0;
    __sync_lock_test_and_set(&p->m_eventLock, (int64_t)0);   // xchg, no sfence [V 0xaa0480]
}

// @func 0x00aa0490
// Appends a vector to the list at +0x000; ignored once it holds 16.
void sub_0aa0490(Unk_InteractiveBg* p, const Unk_Vec4f* pV)
{
    const uint32_t n = p->m_num000;
    if (n < 16) {
        p->m_num000 = n + 1;
        p->m_000[n] = *pV;
    }
}

// @func 0x00aa04c0
// Queues a script event of `type` at *pPos (at most 16 per frame), under the event lock.
void sub_0aa04c0(Unk_InteractiveBg* p, int32_t type, const Unk_Vec4f* pPos)
{
    Unk_SpinLockAcquire(&p->m_eventLock);
    const int64_t n = p->m_numEvents;
    if ((uint64_t)n < 16) {   // unsigned compare of the sign-extended count [V 0xaa0526]
        p->m_numEvents = (int32_t)n + 1;
        p->m_events[n].m_pos = *pPos;
        p->m_events[n].m_type = type;
    }
    Unk_SpinLockRelease(&p->m_eventLock);
}

// Broadcast of one queued event: spawn the sound process at the position, then send the
// state-script message with the position (boxed pointer, type 10) as first argument.
// UNRESOLVED: names of the string ids (sound 0xb836dbdb / 0x0ade7757, messages 0xc1bebff1 /
// 0x40c7b0bf).
static inline void IB_SendEvent(Unk_IbgEventRequest* pEvent, StringId32 soundId, StringId32 msg)
{
    alignas(16) uint8_t info[0x220];   // sound-process spawn info (sfx-process.cpp) INFERRED: size
    sub_0703250(info, soundId, Unk_Vec4(_mm_loadu_ps(pEvent->m_pos.m)), 0);
    sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 10;
    sub_0becb40((void**)&p0.m_value, pEvent);
    p1.m_type = 0;
    p2.m_type = 0;
    p3.m_type = 0;
    p1.m_value = 0;
    p2.m_value = 0;
    p3.m_value = 0;
    sub_0777390(&g_1642b90, msg, &p0, &p1, &p2, &p3);
}

// @func 0x00aa0570
// Broadcasts the queued events (type 1 and 2; others are dropped) and empties the queue.
void sub_0aa0570(Unk_InteractiveBg* p)
{
    Unk_SpinLockAcquire(&p->m_eventLock);
    for (int64_t i = 0; i < p->m_numEvents; ++i) {
        Unk_IbgEventRequest* pEvent = &p->m_events[i];
        if (pEvent->m_type == 2)
            IB_SendEvent(pEvent, 0x0ade7757, 0x40c7b0bf);
        else if (pEvent->m_type == 1)
            IB_SendEvent(pEvent, 0xb836dbdb, 0xc1bebff1);
    }
    p->m_numEvents = 0;
    Unk_SpinLockRelease(&p->m_eventLock);
}

// @func 0x00aa07e0
// Returns true.  No callers or references in the image.  UNRESOLVED: role and parameters.
bool sub_0aa07e0()
{
    return true;
}

// @func 0x00aa07f0
// Empty.  No callers or references in the image.  UNRESOLVED: role and parameters.
void sub_0aa07f0()
{
}

// ---------------------------------------------------------------------------------------------
// Interactive element update (render-27).
//
// File-local view of an m_billboards element as sub_0aa0800 fills it (the shared declaration
// keeps generic members; proposal: name these there) [V 0xaa0af6..0xaa0ec5].
struct IB_Element
{
    Unk_Vec4          m_xform[4];   // +0x00 element matrix (prototype +0xe0 table)
    Unk_Vec4          m_pivot;      // +0x40 params 4..6 through m_xform
    Unk_Vec4          m_side;       // +0x50 up x (horizontal push direction)
    float             m_060;        // +0x60 cleared; angle (sub_0aa0ff0, render-48)
    float             m_064;        // +0x64 cleared; angular velocity (sub_0aa0ff0, render-48)
    void*             m_pObject;    // +0x68 prototype +0x08 (key with m_index)
    uint32_t          m_index;      // +0x70 element index in the prototype
    uint8_t           pad_74[4];
    Unk_IbgPrototype* m_pProto;     // +0x78
    Unk_Vec4          m_params;     // +0x80 (params 0..2, sqrt(param 3))
    Unk_Vec4          m_090[2];
    Unk_Background*   m_pBg;        // +0xb0
    int32_t           m_next;       // +0xb8
    uint8_t           m_0bc;        // +0xbc cleared; touched last frame (sub_0aa0ff0, render-48)
    uint8_t           pad_bd[0xd0 - 0xbd];
};
static_assert(sizeof(IB_Element) == sizeof(Unk_IbgBillboard), "IB_Element size");

// Prototype members inside Unk_IbgPrototype's padding [V 0xaa09c1..0xaa09d3, 0xaa0e64].
struct IB_ElementSet               // prototype +0x10 [I]
{
    uint8_t      pad_00[0x08];
    uint32_t     m_id;             // +0x08 name id matched by LoginLevel [V 0xaa3920] (render-48)
    int32_t      m_mode;           // +0x0c 3: use m_speed [V 0xaa13a3] (render-48)
    float        m_speed[4];       // +0x10 accel, damping, accel / damping touching [V 0xaa13ae..0xaa1439]
    uint32_t     m_count;          // +0x20
    uint8_t      pad_24[4];
    const float* m_params;         // +0x28 7 floats per element
};
static inline IB_ElementSet* IB_ProtoSet(Unk_IbgPrototype* p) { return *(IB_ElementSet**)((uint8_t*)p + 0x10); }
static inline __m128 IB_ProtoSphere(Unk_IbgPrototype* p) { return _mm_loadu_ps((const float*)((uint8_t*)p + 0x20)); }
static inline const Unk_Vec4f* IB_ProtoMatrices(Unk_IbgPrototype* p) { return *(const Unk_Vec4f**)((uint8_t*)p + 0xe0); }
static inline uint32_t* IB_ProtoHits(Unk_IbgPrototype* p) { return (uint32_t*)((uint8_t*)p + 0x100); }

static inline __m128 IB_Yzx(__m128 v) { return _mm_permute_ps(v, 9); }

// d rotated by the inverse of the unit quaternion q (two cross products) [V 0xaa09f6..0xaa0a4a].
static inline __m128 IB_InvRotate(__m128 d, __m128 q)
{
    const __m128 t = _mm_sub_ps(_mm_mul_ps(d, IB_Yzx(q)), _mm_mul_ps(q, IB_Yzx(d)));
    const __m128 c = IB_Yzx(t);
    __m128 u = _mm_sub_ps(IB_Yzx(_mm_mul_ps(q, t)), _mm_mul_ps(q, IB_Yzx(c)));
    u = _mm_add_ps(_mm_mul_ps(c, UnkV_Splat3(q)), IB_Yzx(u));
    return _mm_add_ps(d, _mm_add_ps(u, u));
}

static inline __m128 IB_MulRow(__m128 v, __m128 m0, __m128 m1, __m128 m2, __m128 m3)
{
    __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), m0), _mm_mul_ps(UnkV_Splat1(v), m1));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), m2), r);
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat3(v), m3), r);
}

// @func 0x00aa0800
// Refresh of the interactive elements: first the objects of the current elements get their value
// back (sub_0b764f0), then, for every logged-in level whose background has prototypes, every
// prototype element near one of the points of m_000 (xyz position, w radius; tested in the
// background's local space, game or render frame as background.cpp chooses) becomes an element
// of the list at +0x4120, unless it is already in it (same object and index), at most 128.
// An element is kept (counted) only when the point touches its sphere (params: centre 0..2,
// size param 3 / sqrt(3)); it then stores the horizontal push direction and the prototype's hit
// count (+0x100) is incremented.
void sub_0aa0800(Unk_InteractiveBg* p)
{
    for (uint32_t i = 0; i < p->m_numBillboards; ++i) {
        Unk_IbgPrototype* pProto = ((IB_Element*)&p->m_billboards[i])->m_pProto;
        sub_0b764f0(pProto->m_pMesh, pProto->m_018, pProto->m_094, false);
    }
    for (uint64_t level = IB_FirstLevel(p); (uint32_t)level < 0x30; level = IB_NextLevel(p, level)) {
        Unk_IbgLevelData* pLevel = p->m_levels[(uint32_t)level];
        if (pLevel->m_pPrototypesA == NULL)
            continue;
        Unk_Background* pBg = pLevel->m_pBg;
        __m128 pos = _mm_setzero_ps();
        __m128 rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        Unk_c6acc0_out info;
        const bool ok = sub_0c6acc0(&info);
        const Unk_BgFlags* pFlags = (ok && info.field_38 < 0) ? &pBg->m_120 : &pBg->m_11c;
        if (!pFlags->m_b6) {
            const bool ok2 = sub_0c6acc0(&info);
            const Unk_Vec4f* pFrame = (ok2 && info.field_38 < 0) ? &pBg->m_0b0 : &pBg->m_090;
            pos = _mm_loadu_ps(pFrame[0].m);
            rot = _mm_loadu_ps(pFrame[1].m);
        }
        for (uint32_t j = 0; j < pLevel->m_numA; ++j) {
            if (p->m_numBillboards > 0x7f)
                break;
            if (p->m_num000 == 0)
                continue;
            Unk_IbgPrototype* pProto = &pLevel->m_pPrototypesA[j];
            void* pObject = pProto->m_pMesh;
            IB_ElementSet* pSet = IB_ProtoSet(pProto);
            const Unk_Vec4f* pMatrices = IB_ProtoMatrices(pProto);
            for (uint32_t k = 0; k < p->m_num000 && p->m_numBillboards < 0x80; ++k) {
                const __m128 point = _mm_loadu_ps(p->m_000[k].m);
                const __m128 local = IB_InvRotate(_mm_sub_ps(point, pos), rot);
                const __m128 sphere = IB_ProtoSphere(pProto);
                const __m128 reach = _mm_add_ps(point, sphere);
                const __m128 d = _mm_sub_ps(sphere, local);
                if (!UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(d, d), UnkV_Splat3(_mm_mul_ps(reach, reach)))))
                    continue;
                for (uint32_t m = 0; m < pSet->m_count; ++m) {
                    uint32_t e = 0;
                    for (; e < p->m_numBillboards; ++e) {
                        const IB_Element* pE = (const IB_Element*)&p->m_billboards[e];
                        if (pE->m_pObject == pObject && pE->m_index == m)
                            break;
                    }
                    if (e != p->m_numBillboards)
                        continue;
                    const uint32_t n = p->m_numBillboards;
                    IB_Element* pE = (IB_Element*)&p->m_billboards[n];
                    pE->m_060 = 0;
                    pE->m_064 = 0;
                    pE->m_index = m;
                    __m128 x[4];
                    for (int r = 0; r < 4; ++r) {
                        x[r] = _mm_loadu_ps(pMatrices[m * 4 + r].m);
                        pE->m_xform[r] = Unk_Vec4(x[r]);
                    }
                    const float* prm = &pSet->m_params[m * 7];
                    const float size = sqrtf(prm[3]);
                    pE->m_pivot = Unk_Vec4(_mm_add_ps(
                        x[3], _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(prm[4]), x[0]),
                                                    _mm_mul_ps(_mm_set1_ps(prm[5]), x[1])),
                                         _mm_mul_ps(_mm_set1_ps(prm[6]), x[2]))));
                    pE->m_pObject = pObject;
                    pE->m_params = Unk_Vec4(_mm_setr_ps(prm[0], prm[1], prm[2], size));
                    pE->m_pBg = pBg;
                    pE->m_0bc = 0;
                    pE->m_pProto = &pLevel->m_pPrototypesA[j];
                    // Element matrix in the object's space (object transform at +0x10..+0x4f).
                    const Unk_Vec4f* pObj = (const Unk_Vec4f*)((const uint8_t*)pObject + 0x10);
                    const __m128 zero = _mm_setzero_ps();
                    const __m128 o0 = _mm_blend_ps(zero, _mm_loadu_ps(pObj[0].m), 7);
                    const __m128 o1 = _mm_blend_ps(zero, _mm_loadu_ps(pObj[1].m), 7);
                    const __m128 o2 = _mm_blend_ps(zero, _mm_loadu_ps(pObj[2].m), 7);
                    const __m128 o3 = _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), _mm_loadu_ps(pObj[3].m), 7);
                    const __m128 r0 = IB_MulRow(x[0], o0, o1, o2, o3);
                    const __m128 r1 = IB_MulRow(x[1], o0, o1, o2, o3);
                    const __m128 r2 = IB_MulRow(pE->m_xform[2].m, o0, o1, o2, o3);
                    const __m128 r3 = IB_MulRow(pE->m_xform[3].m, o0, o1, o2, o3);
                    // size / sqrt(3) (reciprocal with one Newton step) [V 0xaa0d23].
                    float rcp = _mm_cvtss_f32(_mm_rcp_ps(_mm_set1_ps(1.73204994f)));
                    rcp = rcp + rcp * (0.0f - (rcp * 1.73204994f + -1.0f));
                    const __m128 s = _mm_set1_ps(size * rcp);
                    const __m128 centre = _mm_add_ps(
                        r3, _mm_add_ps(_mm_mul_ps(_mm_set1_ps(prm[2]), r2),
                                       _mm_add_ps(_mm_mul_ps(_mm_set1_ps(prm[0]), r0),
                                                  _mm_mul_ps(_mm_set1_ps(prm[1]), r1))));
                    __m128 axes = _mm_add_ps(_mm_mul_ps(r0, s), _mm_mul_ps(r1, s));
                    axes = _mm_add_ps(_mm_mul_ps(r3, zero), _mm_add_ps(_mm_mul_ps(r2, s), axes));
                    const __m128 radius = UnkV_SafeSqrt(UnkV_Dot3(axes, axes));
                    const __m128 sum = _mm_add_ps(radius, _mm_loadu_ps(p->m_000[k].m));
                    __m128 dir = _mm_sub_ps(local, _mm_blend_ps(centre, radius, 8));
                    if (!UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(dir, dir), UnkV_Splat3(_mm_mul_ps(sum, sum)))))
                        continue;
                    ++*IB_ProtoHits(&pLevel->m_pPrototypesA[j]);
                    dir = _mm_blend_ps(dir, zero, 2);
                    dir = _mm_mul_ps(dir, UnkV_RsqrtNR(UnkV_Dot3(dir, dir)));
                    const __m128 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
                    pE->m_side = Unk_Vec4(IB_Yzx(_mm_sub_ps(_mm_mul_ps(IB_Yzx(dir), up),
                                                            _mm_mul_ps(dir, _mm_set_ss(1.0f)))));
                    ++p->m_numBillboards;
                }
            }
        }
    }
}

// @func 0x00aa0f90
// Same body as InteractiveBackgroundJob without the job argument: both updates under the read
// lock.  No direct callers in the image.
void sub_0aa0f90()
{
    Unk_InteractiveBg* const p = g_179ca28;
    IB_ReadLock(&p->m_rwLock);
    sub_0aa0800(g_179ca28);
    sub_0aa0ff0(g_179ca28);
    IB_ReadUnlock(&p->m_rwLock);
}

// ---------------------------------------------------------------------------------------------
// Plant animation (render-48).
//
// Point v (w ignored) through rows r0..r3: r3 + (v.z r2 + (v.x r0 + v.y r1)) [V 0xaa12dc..0xaa1312,
// 0xaa3b5c..0xaa3bc8].
static inline __m128 IB_XformPoint(__m128 v, __m128 r0, __m128 r1, __m128 r2, __m128 r3)
{
    __m128 t = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), r0), _mm_mul_ps(UnkV_Splat1(v), r1));
    t = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), r2), t);
    return _mm_add_ps(r3, t);
}

// @func 0x00aa0ff0
// Animates the elements of the list at +0x4120 and compacts it (count +0xa920; the point list
// +0x100 is emptied at the end).  Per element:
//  * a mesh still using its prototype's element data (+0x18) gets a private copy (count * 0x30
//    bytes, context 0x32) through sub_0b764f0;
//  * its sphere: params 0..2 through (element matrix * mesh matrix), radius = length of
//    (r, r, r) through the same matrix with r = params 3 / sqrt(3);
//  * speeds: the element set's four values (+0x10..+0x1c) when its mode (+0x0c) is 3 and
//    'Overwrite Settings' is off, else the four menu values; each times the frame time;
//  * every point of +0x000 (in the background's local frame) inside the sphere pushes: the
//    horizontal direction up x d is blended into +0x50 and the angular velocity +0x64 is
//    driven towards 1 - d^2 / reach^2; without a touch it is driven towards 0;
//  * the angle +0x60 integrates the velocity, then (0.25 - |angle|) * 4 * velocity;
//  * touch start / end queue script event 1 / 2 at the sphere (sub_0aa04c0 inlined);
//  * an untouched element with |velocity| and |angle| <= 0.001 is dropped (its prototype's hit
//    count is decremented; at 0 the prototype data goes back to the mesh);
//  * otherwise the element's 3x4 rows in the mesh data (index +0x70) become the element
//    matrix rotated about the pivot (+0x40) by the angle around the mesh-local side axis.
void sub_0aa0ff0(Unk_InteractiveBg* p)
{
    uint32_t n = 0;
    if (p->m_numBillboards != 0) {
        const float invSqrt3 = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(1.73204994f)));
        const __m128 zero = _mm_setzero_ps();
        const __m128 e0 = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        const __m128 e1 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        const __m128 e2 = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
        const __m128 e3 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        for (uint32_t i = 0; i < p->m_numBillboards; ++i) {
            IB_Element* pE = (IB_Element*)&p->m_billboards[i];
            Unk_NgenMesh* pMesh = (Unk_NgenMesh*)pE->m_pObject;
            const IB_ElementSet* pSet = IB_ProtoSet(pE->m_pProto);
            const void* pCur = pMesh->m_e8 != NULL ? pMesh->m_e8->m_30 : NULL;
            if (pCur == pE->m_pProto->m_018) {
                Unk_AllocContext ctx = { 0x32 };
                void* pCopy = sub_0c812c0((uint64_t)pE->m_pProto->m_094 * 0x30, &ctx, 0x10);
                memcpy(pCopy, pMesh->m_e8 != NULL ? pMesh->m_e8->m_30 : NULL, (uint64_t)pE->m_pProto->m_094 * 0x30);
                sub_0b764f0(pMesh, pCopy, pE->m_pProto->m_094, false);
            }

            const __m128 r0 = _mm_blend_ps(UnkR_Load(pMesh->m_10[0]), zero, 8);
            const __m128 r1 = _mm_blend_ps(UnkR_Load(pMesh->m_10[1]), zero, 8);
            const __m128 r2 = _mm_blend_ps(UnkR_Load(pMesh->m_10[2]), zero, 8);
            const __m128 tr = _mm_blend_ps(e3, UnkR_Load(pMesh->m_10[3]), 7);
            const __m128 w0 = IB_MulRow(pE->m_xform[0].m, r0, r1, r2, tr);
            const __m128 w1 = IB_MulRow(pE->m_xform[1].m, r0, r1, r2, tr);
            const __m128 w2 = IB_MulRow(pE->m_xform[2].m, r0, r1, r2, tr);
            const __m128 w3 = IB_MulRow(pE->m_xform[3].m, r0, r1, r2, tr);
            const __m128 params = pE->m_params.m;
            const float s = _mm_cvtss_f32(UnkV_Splat3(params)) * invSqrt3;
            const __m128 centre = IB_XformPoint(params, w0, w1, w2, w3);
            const __m128 ext = IB_MulRow(_mm_setr_ps(s, s, s, 0.0f), w0, w1, w2, w3);
            const __m128 radius = UnkV_SafeSqrt(UnkV_Dot3(ext, ext));

            float accel, damp, accelTouch, dampTouch;
            if (!p->m_overwriteSettings && pSet->m_mode == 3) {
                accel = GetProcessDeltaTime() * pSet->m_speed[0];
                damp = GetProcessDeltaTime() * pSet->m_speed[1];
                accelTouch = GetProcessDeltaTime() * pSet->m_speed[2];
                dampTouch = GetProcessDeltaTime() * pSet->m_speed[3];
            } else {
                accelTouch = GetProcessDeltaTime() * (float)p->m_speedAccelTouch;
                dampTouch = GetProcessDeltaTime() * (float)p->m_speedDampingTouch;
                accel = GetProcessDeltaTime() * (float)p->m_speedAccel;
                damp = GetProcessDeltaTime() * (float)p->m_speedDamping;
            }

            const __m128 sphere = _mm_blend_ps(centre, radius, 8);
            bool touched = false;
            for (uint32_t k = 0; k < p->m_num000; ++k) {
                __m128 pos = zero;
                __m128 rot = e3;
                Unk_c6acc0_out info;
                const bool ok = sub_0c6acc0(&info);
                const Unk_BgFlags* pFlags = (ok && info.field_38 < 0) ? &pE->m_pBg->m_120 : &pE->m_pBg->m_11c;
                if (!pFlags->m_b6) {
                    const Unk_Background* pBg = pE->m_pBg;
                    const bool ok2 = sub_0c6acc0(&info);
                    const Unk_Vec4f* pFrame = (ok2 && info.field_38 < 0) ? &pBg->m_0b0 : &pBg->m_090;
                    pos = UnkR_Load(pFrame[0]);
                    rot = UnkR_Load(pFrame[1]);
                }
                const __m128 point = _mm_loadu_ps(p->m_000[k].m);
                const __m128 d = _mm_sub_ps(IB_InvRotate(_mm_sub_ps(point, pos), rot), sphere);
                const __m128 distSq = UnkV_Dot3(d, d);
                const __m128 reach = _mm_add_ps(point, radius);
                const __m128 reachSq = UnkV_Splat3(_mm_mul_ps(reach, reach));
                if (!UnkV_AllTrue(_mm_cmplt_ps(distSq, reachSq)))
                    continue;
                __m128 dir = _mm_blend_ps(d, zero, 2);
                dir = _mm_mul_ps(dir, UnkV_RsqrtNR(UnkV_Dot3(dir, dir)));
                const __m128 side = IB_Yzx(_mm_sub_ps(_mm_mul_ps(IB_Yzx(dir), e1), _mm_mul_ps(dir, e0)));
                const float dt = GetProcessDeltaTime();
                const __m128 old = pE->m_side.m;
                const __m128 v = _mm_add_ps(old, _mm_mul_ps(_mm_set1_ps(dt), _mm_sub_ps(side, old)));
                pE->m_side = Unk_Vec4(_mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot3(v, v))));
                __m128 push = _mm_sub_ps(_mm_set1_ps(1.0f), _mm_mul_ps(UnkV_RecipNR(reachSq), distSq));
                if (_mm_movemask_ps(push) != 0)
                    push = zero;
                touched = true;
                const float vel = (_mm_cvtss_f32(push) - pE->m_060) * accelTouch + pE->m_064;
                pE->m_064 = vel - vel * dampTouch;
            }

            float vel;
            if (!touched) {
                vel = (0.0f - pE->m_060) * accel + pE->m_064;
                vel = vel - damp * vel;
                pE->m_064 = vel;
            } else {
                vel = pE->m_064;
            }
            const float angle = GetProcessDeltaTime() * vel + pE->m_060;
            pE->m_060 = angle;
            const float sign = angle > 0.0f ? 1.0f : -1.0f;   // rodata pair {-1, 1} [V 0xaa199d]
            const float spring = (0.25f - angle * sign) * 4.0f * pE->m_064;
            pE->m_060 = GetProcessDeltaTime() * spring + pE->m_060;

            Unk_Vec4f sphereV;
            UnkR_Store(sphereV, sphere);
            const bool wasTouching = pE->m_0bc != 0;
            if (touched) {
                if (!wasTouching)
                    sub_0aa04c0(p, 1, &sphereV);   // inlined in the image [V 0xaa1a15..0xaa1b38]
                pE->m_0bc = touched;
            } else {
                if (wasTouching)
                    sub_0aa04c0(p, 2, &sphereV);   // inlined in the image [V 0xaa1a75..0xaa1b38]
                pE->m_0bc = touched;
                if (!(fabsf(pE->m_064) > 0.001f) && !(fabsf(pE->m_060) > 0.001f)) {
                    Unk_IbgPrototype* pProto = pE->m_pProto;
                    if (--pProto->m_100 == 0)
                        sub_0b764f0(pMesh, pProto->m_018, pProto->m_094, false);
                    continue;
                }
            }

            // Side axis in mesh-local space: inverse of the mesh 3x3 (cofactors / determinant).
            const __m128 m0 = UnkR_Load(pMesh->m_10[0]);
            const __m128 m1 = UnkR_Load(pMesh->m_10[1]);
            const __m128 m2 = UnkR_Load(pMesh->m_10[2]);
            const __m128 c01 = IB_Yzx(_mm_sub_ps(_mm_mul_ps(m0, IB_Yzx(m1)), _mm_mul_ps(IB_Yzx(m0), m1)));
            const __m128 c20 = IB_Yzx(_mm_sub_ps(_mm_mul_ps(IB_Yzx(m0), m2), _mm_mul_ps(m0, IB_Yzx(m2))));
            const __m128 c12 = IB_Yzx(_mm_sub_ps(_mm_mul_ps(m1, IB_Yzx(m2)), _mm_mul_ps(IB_Yzx(m1), m2)));
            const __m128 invDet = _mm_blend_ps(UnkV_RecipNR(UnkV_Dot3(m2, c01)), zero, 8);
            const __m128 lo = _mm_unpacklo_ps(c12, c20);
            const __m128 hi = _mm_unpackhi_ps(c12, c20);
            const __m128 i0 = _mm_mul_ps(_mm_shuffle_ps(lo, c01, 0x04), invDet);
            const __m128 i1 = _mm_mul_ps(_mm_shuffle_ps(lo, c01, 0x1e), invDet);
            const __m128 i2 = _mm_mul_ps(_mm_shuffle_ps(hi, c01, 0x24), invDet);
            const __m128 sv = _mm_blend_ps(pE->m_side.m, zero, 8);
            const __m128 axis = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(sv), i2),
                                           _mm_add_ps(_mm_mul_ps(UnkV_Splat0(sv), i0), _mm_mul_ps(UnkV_Splat1(sv), i1)));

            // Quaternion of half the angle about that axis, normalised, as rows.
            const float half = 0.5f * pE->m_060;
            const __m128 qxyz = _mm_mul_ps(_mm_set1_ps(sinf(half)), _mm_blend_ps(axis, zero, 8));
            __m128 q = _mm_blend_ps(_mm_set1_ps(cosf(half)), qxyz, 7);
            q = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
            const __m128 q2 = _mm_add_ps(q, q);
            const __m128 qyzx = IB_Yzx(q);
            const __m128 qzxy = _mm_permute_ps(q, 0x12);
            const __m128 q2w = UnkV_Splat3(q2);
            const __m128 pq = _mm_mul_ps(q, q2);
            const __m128 a = _mm_blend_ps(_mm_sub_ps(_mm_mul_ps(qyzx, q2), _mm_mul_ps(qzxy, q2w)), zero, 8);
            const __m128 b = _mm_blend_ps(_mm_add_ps(_mm_mul_ps(qzxy, q2), _mm_mul_ps(qyzx, q2w)), zero, 8);
            const __m128 c = _mm_blend_ps(_mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), IB_Yzx(pq)), _mm_permute_ps(pq, 0x12)),
                                          zero, 8);
            __m128 qr0 = _mm_blend_ps(_mm_blend_ps(b, c, 1), a, 4);
            __m128 qr1 = _mm_blend_ps(_mm_blend_ps(c, a, 1), b, 4);
            __m128 qr2 = _mm_blend_ps(_mm_blend_ps(a, b, 1), c, 4);
            __m128 qr3 = e3;
            _MM_TRANSPOSE4_PS(qr0, qr1, qr2, qr3);

            // Element matrix * translate(-pivot) * rotation * translate(pivot), transposed into
            // the element's three rows of the mesh data.
            const __m128 pivot = pE->m_pivot.m;
            const __m128 pivotNeg = _mm_blend_ps(_mm_sub_ps(zero, pivot), e3, 8);
            const __m128 pivotPos = _mm_blend_ps(pivot, e3, 8);
            __m128 out[4];
            for (uint32_t k = 0; k < 4; ++k) {
                __m128 r = IB_MulRow(pE->m_xform[k].m, e0, e1, e2, pivotNeg);
                r = IB_MulRow(r, qr0, qr1, qr2, qr3);
                out[k] = IB_MulRow(r, e0, e1, e2, pivotPos);
            }
            _MM_TRANSPOSE4_PS(out[0], out[1], out[2], out[3]);
            Unk_Vec4f* pRows = (Unk_Vec4f*)((Unk_NgenMesh*)pE->m_pObject)->m_e8->m_30 + (uint32_t)(pE->m_index * 3);
            UnkR_Store(pRows[0], out[0]);
            UnkR_Store(pRows[1], out[1]);
            UnkR_Store(pRows[2], out[2]);
            if (n != i)
                p->m_billboards[n] = p->m_billboards[i];
            n++;
        }
    }
    p->m_numBillboards = n;
    p->m_num000 = 0;
}

// @func 0x00aa22e0
// Orthonormal basis with rows x, y, z (w = 0) and (0, 0, 0, 1): x = normalize(up x dir) (when
// that cross product is degenerate, (1,0,0) or, if |dir.x| > 0.999, (0,1,0)); then either
// z = dir and y = normalize(dir x x) (keepDir), or y = up and z = normalize(x x up).
// Inputs are used as given (not normalised).  No callers in the image.
void sub_0aa22e0(Unk_Mat44* pOut, const Unk_Vec4f* pDir, const Unk_Vec4f* pUp, bool keepDir)
{
    const __m128 dir = _mm_loadu_ps(pDir->m);
    const __m128 up = _mm_loadu_ps(pUp->m);
    const __m128 dx = UnkV_Abs(UnkV_HSum3(_mm_mul_ps(dir, _mm_set_ss(1.0f))));
    const __m128 fallback = UnkV_Select(_mm_cmplt_ps(_mm_set1_ps(0.999f), dx),
                                        _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f),
                                        _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
    const __m128 c = UnkR_Cross(up, dir);
    const __m128 x = UnkV_NormalizeOr(c, UnkV_Dot3(c, c), fallback);
    __m128 y, z;
    if (keepDir) {
        const __m128 t = UnkR_Cross(dir, x);
        y = _mm_mul_ps(t, UnkV_RsqrtNR(UnkV_Dot3(t, t)));
        z = dir;
    } else {
        const __m128 t = UnkR_Cross(x, up);
        y = up;
        z = _mm_mul_ps(t, UnkV_RsqrtNR(UnkV_Dot3(t, t)));
    }
    const __m128 zero = _mm_setzero_ps();
    pOut->row[0] = Unk_Vec4(_mm_blend_ps(x, zero, 8));
    pOut->row[1] = Unk_Vec4(_mm_blend_ps(y, zero, 8));
    pOut->row[2] = Unk_Vec4(_mm_blend_ps(z, zero, 8));
    pOut->row[3] = Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// Billboard update (render-48).
// Local transform rows of the prototype mesh (Unk_NgenMesh +0x10) [V 0xaa266c..0xaa2691].
static inline __m128 IB_MeshRow(const void* pMesh, uint32_t i) { return _mm_loadu_ps(((const Unk_NgenMesh*)pMesh)->m_10[i].m); }

// @func 0x00aa24e0
// Billboards (when 'Enable Billboard'), under the read lock: for every logged-in level and every
// prototype of its list B, allocates count * 0x30 bytes (context 0x32, align 16), hands them to
// the prototype mesh (sub_0b764f0 with false) and fills one transposed 3x4 matrix per instance:
//   p = instance * W (W: the instance's matrix, prototype +0xe0), world = p * mesh matrix,
//   dir = normalize(world - camera position) ((0,0,1) when degenerate), basis rows x, up, z, w
//   as sub_0aa22e0 builds them with keepDir false (up = mesh row 1),
//   E = W * translate(-p) * basis * transpose(mesh 3x3) * translate(p).
// The instance vectors of a prototype are the level's pivots from m_pFirstPivot[prototype +0x90];
// the count is prototype +0x94, sign-extended for the size, unsigned in the loop.
void sub_0aa24e0(Unk_InteractiveBg* p, const Unk_RenderCamera* pCam)
{
    if (!p->m_enableBillboard)
        return;
    IB_ReadLock(&p->m_rwLock);
    const __m128 camPos = _mm_loadu_ps(pCam->m_230.m);
    const __m128 zero = _mm_setzero_ps();
    const __m128 e0 = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    const __m128 e1 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    const __m128 e2 = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    const __m128 e3 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    for (uint64_t level = IB_FirstLevel(p); (uint32_t)level < 0x30; level = IB_NextLevel(p, (uint32_t)level)) {
        Unk_IbgLevelData* pLevel = p->m_levels[(uint32_t)level];
        if (pLevel->m_pPrototypesB == NULL)
            continue;
        for (uint32_t j = 0; j < pLevel->m_numB; ++j) {
            Unk_IbgPrototype* pProto = &pLevel->m_pPrototypesB[j];
            const Unk_Vec4f* pInst = pLevel->m_pPivots + pLevel->m_pFirstPivot[pProto->m_090];
            const int32_t count = (int32_t)pProto->m_094;
            void* pMesh = pProto->m_pMesh;
            const Unk_Vec4f* pMats = IB_ProtoMatrices(pProto);
            Unk_AllocContext ctx = { 0x32 };
            Unk_Vec4f* pOut = (Unk_Vec4f*)sub_0c812c0((uint64_t)(int64_t)count * 0x30, &ctx, 0x10);
            sub_0b764f0(pMesh, pOut, (uint32_t)count, false);

            const __m128 r0 = _mm_blend_ps(IB_MeshRow(pMesh, 0), zero, 8);
            const __m128 up = _mm_blend_ps(IB_MeshRow(pMesh, 1), zero, 8);
            const __m128 r2 = _mm_blend_ps(IB_MeshRow(pMesh, 2), zero, 8);
            const __m128 tr = _mm_blend_ps(e3, IB_MeshRow(pMesh, 3), 7);
            __m128 c0 = r0, c1 = up, c2 = r2, c3 = e3;
            _MM_TRANSPOSE4_PS(c0, c1, c2, c3);
            for (uint32_t i = 0; i < (uint32_t)count; ++i) {
                const __m128 w0 = _mm_loadu_ps(pMats[i * 4 + 0].m);
                const __m128 w1 = _mm_loadu_ps(pMats[i * 4 + 1].m);
                const __m128 w2 = _mm_loadu_ps(pMats[i * 4 + 2].m);
                const __m128 w3 = _mm_loadu_ps(pMats[i * 4 + 3].m);
                const __m128 pos = IB_MulRow(_mm_loadu_ps(pInst[i].m), w0, w1, w2, w3);
                const __m128 world = IB_MulRow(pos, r0, up, r2, tr);
                const __m128 posBack = _mm_blend_ps(pos, e3, 8);
                const __m128 posNeg = _mm_blend_ps(_mm_sub_ps(zero, pos), e3, 8);

                // Basis (sub_0aa22e0 inlined, keepDir false).
                const __m128 d = _mm_sub_ps(_mm_permute_ps(world, 0x64), camPos);
                const __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), e2);
                const __m128 dx = UnkV_Splat0(UnkV_Abs(UnkV_HSum3(_mm_mul_ps(dir, e0))));
                const __m128 fallback = UnkV_Select(_mm_cmplt_ps(_mm_set1_ps(0.999f), dx), e1, e0);
                const __m128 c = IB_Yzx(_mm_sub_ps(_mm_mul_ps(up, IB_Yzx(dir)), _mm_mul_ps(IB_Yzx(up), dir)));
                const __m128 x = UnkV_NormalizeOr(c, UnkV_Dot3(c, c), fallback);
                const __m128 t = IB_Yzx(_mm_sub_ps(_mm_mul_ps(IB_Yzx(up), x), _mm_mul_ps(up, IB_Yzx(x))));
                const __m128 z = _mm_mul_ps(t, UnkV_RsqrtNR(UnkV_Dot3(t, t)));
                const __m128 bx = _mm_blend_ps(x, zero, 8);
                const __m128 bz = _mm_blend_ps(z, zero, 8);

                __m128 m[4];
                const __m128 w[4] = { w0, w1, w2, w3 };
                for (uint32_t k = 0; k < 4; ++k) {
                    __m128 r = IB_MulRow(w[k], e0, e1, e2, posNeg);
                    r = IB_MulRow(r, bx, up, bz, e3);
                    r = IB_MulRow(r, c0, c1, c2, c3);
                    m[k] = IB_MulRow(r, e0, e1, e2, posBack);
                }
                _MM_TRANSPOSE4_PS(m[0], m[1], m[2], m[3]);
                _mm_storeu_ps(pOut[i * 3 + 0].m, m[0]);
                _mm_storeu_ps(pOut[i * 3 + 1].m, m[1]);
                _mm_storeu_ps(pOut[i * 3 + 2].m, m[2]);
            }
        }
    }
    IB_ReadUnlock(&p->m_rwLock);
}

// @func 0x00aa2ea0
// Job entry (argument: &g_179ca28->m_camera, unused): both updates under the read lock.
// Internal linkage (with the billboards job): every reference is a direct `lea` from this TU
// [V 0xaa4982, 0xaa499c].
static void InteractiveBackgroundJob(uint64_t arg)
{
    (void)arg;
    Unk_InteractiveBg* const p = g_179ca28;
    IB_ReadLock(&p->m_rwLock);
    sub_0aa0800(g_179ca28);
    sub_0aa0ff0(g_179ca28);
    IB_ReadUnlock(&p->m_rwLock);
}

// @func 0x00aa2f00
// Job entry: billboards for the camera passed as the job argument.
static void InteractiveBackgroundBillboardsJob(uint64_t arg)
{
    sub_0aa24e0(g_179ca28, (const Unk_RenderCamera*)arg);
}

// @func 0x00aa2f20
// When enabled: allocates the job counter, copies the camera and kicks both frame jobs with the
// camera copy as argument (one job array of 2, priority 3).
void sub_0aa2f20(Unk_InteractiveBg* p, const Unk_RenderCamera* pCam)
{
    if (!p->m_enable)
        return;
    p->m_pJobCounter = sub_0c6a5e0("", 0, "", 2);
    p->m_camera = *pCam;
    Unk_JobDesc descs[2];
    descs[0].field_00 = InteractiveBackgroundJob;
    descs[0].field_08 = (uint64_t)&p->m_camera;
    descs[0].field_10[0] = (uint64_t)p->m_pJobCounter;
    descs[0].field_10[1] = 0;
    descs[0].field_10[2] = 0;
    descs[0].field_10[3] = 0;
    descs[0].field_10[4] = 0;
    descs[0].field_38 = 0;
    descs[1].field_00 = InteractiveBackgroundBillboardsJob;
    descs[1].field_08 = (uint64_t)&p->m_camera;
    descs[1].field_10[0] = (uint64_t)p->m_pJobCounter;
    descs[1].field_10[1] = 0;
    descs[1].field_10[2] = 0;
    descs[1].field_10[3] = 0;
    descs[1].field_10[4] = 0;
    descs[1].field_38 = 0;
    sub_0c6ad30(descs, 2, NULL, "", 0, "", 3, 0x3f);
}

// @func 0x00aa32a0
// When enabled: waits for the frame jobs' counter to reach 0.
void sub_0aa32a0(Unk_InteractiveBg* p)
{
    if (p->m_enable)
        sub_0c6b090(p->m_pJobCounter, 0, 0);
}

// @func 0x00aa32c0
// Tail call of sub_0aa0570.  No callers in the image.  UNRESOLVED: why a separate copy exists.
void sub_0aa32c0(Unk_InteractiveBg* p)
{
    sub_0aa0570(p);
}

// @func 0x00aa32d0
// Empty.  No callers.  UNRESOLVED: role and parameters.
void sub_0aa32d0()
{
}

// @func 0x00aa32e0
// Empty.  No callers.  UNRESOLVED: role and parameters.
void sub_0aa32e0()
{
}

// @func 0x00aa32f0
// Empty.  No callers.  UNRESOLVED: role and parameters.
void sub_0aa32f0()
{
}

// @func 0x00aa3300
// Menu callback of 'AnimatePlants SPU job ' (item data = the manager): message 6 loads the value
// from the config entry g_172e3b8 when it is an integer, 7 saves it; returns the flag.
bool sub_0aa3300(Unk_DMenuItem* pItem, int32_t msg)
{
    Unk_InteractiveBg* const p = (Unk_InteractiveBg*)pItem->m_data;
    // Q14: tests written in the reverse of the original's compare order (7 first), the order
    // 3.8.1 reverses back; the two cases are exclusive.
    if (msg == 6) {
        Unk_ParserNode* const pNode = g_172e3b8;
        if (sub_0be7470(pNode))
            p->m_animatePlantsJob = sub_0be7bb0(pNode) != 0;
    } else if (msg == 7) {
        sub_0a28a30(&g_172e1b0, p->m_animatePlantsJob);
    }
    return p->m_animatePlantsJob;
}

// Int item of the menu: width 8, "%d", range 0..100, steps 10 / 1 [V 0xaa33d8..0xaa344f].
static inline void IB_AddIntItem(Unk_DMenu* pMenu, const char* name, int32_t* pValue)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2ae00(it, name, sub_0a29e90, 8, "%d", pValue, 0);
    *(int32_t*)((uint8_t*)it + 0xa0) = *pValue;   // INFERRED: the item's copy of the value
    sub_0a2b040(it, 0, 100);
    sub_0a2b0a0(it, 10, 1);
    sub_0a2dcc0(pMenu, it);
}
static inline void IB_AddBoolItem(Unk_DMenu* pMenu, const char* name, Unk_DMenuCallback cb, U64 data)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29930(it, name, cb, data, 0);
    sub_0a2dcc0(pMenu, it);
}

// @func 0x00aa3360
// Builds the 'Interactive Background' debug menu.
Unk_DMenu* sub_0aa3360(Unk_InteractiveBg* p)
{
    Unk_DMenu* pMenu = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(pMenu, "Interactive Background", 0, 0);
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29930(it, "Overwrite Settings", sub_0a298a0, (U64)&p->m_overwriteSettings, 0);
    *((uint8_t*)it + 0x98) = p->m_overwriteSettings;   // INFERRED: the item's copy of the value
    sub_0a2dcc0(pMenu, it);
    IB_AddIntItem(pMenu, "Speed Acceleration", &p->m_speedAccel);
    IB_AddIntItem(pMenu, "Speed Damping", &p->m_speedDamping);
    IB_AddIntItem(pMenu, "Speed Acceleration Touching", &p->m_speedAccelTouch);
    IB_AddIntItem(pMenu, "Speed Damping Touching", &p->m_speedDampingTouch);
    IB_AddBoolItem(pMenu, "DebugDraw ", sub_0a298a0, (U64)&p->m_debugDraw);
    IB_AddBoolItem(pMenu, "Enable Interactive Bg", sub_0a298a0, (U64)&p->m_enable);
    IB_AddBoolItem(pMenu, "Enable Billboard", sub_0a298a0, (U64)&p->m_enableBillboard);
    IB_AddBoolItem(pMenu, "Billboard SPU job ", sub_0a298a0, (U64)&p->m_billboardJob);
    IB_AddBoolItem(pMenu, "AnimatePlants SPU job ", sub_0aa3300, (U64)p);
    IB_AddBoolItem(pMenu, "DebugDraw Billboards", sub_0a298a0, (U64)&p->m_debugDrawBb);
    return pMenu;
}

// ---------------------------------------------------------------------------------------------
// Level login (render-48).
//
// Mesh descriptor at Unk_NgenMesh +0x108 (inside the declared padding) as LoginLevel reads it
// [V 0xaa38d8..0xaa38f0, 0xaa3972].  File-local view.
struct IB_MeshDesc
{
    uint8_t        pad_00[0x10];
    const char*    m_name;      // +0x10 hashed with StringToStringId(.., false)
    uint8_t        pad_18[0x08];
    const uint8_t* m_flags;     // +0x20 byte 5: interactive at all; byte 0xe: billboard
};
static inline IB_MeshDesc* IB_MeshDescOf(const Unk_NgenMesh* pMesh)
{
    return *(IB_MeshDesc* const*)((const uint8_t*)pMesh + 0x108);
}
// Element sets of the geometry description (Unk_GeometryDesc +0x60, count +0x58; 0x30 bytes each).
static inline IB_ElementSet* IB_DescSets(const Unk_GeometryDesc* pDesc) { return (IB_ElementSet*)pDesc->m_60; }

// Inlined default constructor of the 0x110-byte prototype: empty bounding box [V 0xaa37e8..0xaa384e].
static inline void IB_InitPrototypes(Unk_IbgPrototype* pArray, uint64_t bytes)
{
    for (uint64_t off = 0; off != bytes; off += sizeof(Unk_IbgPrototype)) {
        Unk_IbgPrototype* pProto = (Unk_IbgPrototype*)((uint8_t*)pArray + off);
        UnkR_Store(pProto->m_030, _mm_set1_ps(3.4028234663852886e+38f));
        UnkR_Store(pProto->m_040, _mm_set1_ps(-3.4028234663852886e+38f));
    }
}

// Element matrices of a prototype: the 3x4 rows of each element (12 floats) transposed into 4
// rows with last column (0, 0, 0, 1) [V 0xaa3ce0..0xaa3d47].
struct IB_Mat4f
{
    Unk_Vec4f m_rows[4];
};
static inline Unk_Vec4f* IB_NewElementMatrices(int32_t count, const float* pData)
{
    IB_Mat4f* pOut = new (0x10u) IB_Mat4f[count];
    for (int32_t k = 0; k < count; ++k) {
        __m128 r0 = _mm_loadu_ps(&pData[12 * k + 0]);
        __m128 r1 = _mm_loadu_ps(&pData[12 * k + 4]);
        __m128 r2 = _mm_loadu_ps(&pData[12 * k + 8]);
        __m128 r3 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        _MM_TRANSPOSE4_PS(r0, r1, r2, r3);
        UnkR_Store(pOut[k].m_rows[0], r0);
        UnkR_Store(pOut[k].m_rows[1], r1);
        UnkR_Store(pOut[k].m_rows[2], r2);
        UnkR_Store(pOut[k].m_rows[3], r3);
    }
    return pOut[0].m_rows;
}

// @func 0x00aa3710
// 'LoginLevel' [N].  When enabled and the background has a created geometry with mesh
// instances: every mesh instance whose descriptor is flagged (byte 5) and whose name id has an
// element set in the geometry description becomes a prototype, either a billboard (descriptor
// byte 0xe; up to 256, its element set registered once per descriptor in the unique prototype
// table) or an interactive (up to 256; bounding sphere from the transformed bounding box).
// With at least one prototype, the write lock is taken, the lowest free level slot gets a
// 0x40-byte level block, both prototype arrays are copied into new arrays and, for billboards,
// the pivots (params 4..6 of each element of each unique set, w 1) and the first pivot of each
// unique set are stored.
void LoginLevel(Unk_InteractiveBg* p, Unk_Background* pBg)
{
    if (!p->m_enable)
        return;
    if (pBg->m_pBgGeometry == NULL || pBg->m_pBgGeometry->m_10 == NULL)
        return;
    RECON_ASSERT(sub_0b03820(pBg->m_pBgGeometry), "pBackground->GetBgGeometry()->HasBeenCreated()", kFile,
                 "LoginLevel", 0x625);
    const Unk_GeometryDesc* pDesc = pBg->m_pBgGeometry->m_00;
    {
        Unk_c6acc0_out info;
        const bool ok = sub_0c6acc0(&info);
        const Unk_BgFlags* pFlags = (ok && info.field_38 < 0) ? &pBg->m_120 : &pBg->m_11c;
        // UNRESOLVED: the second call's result is not used (an inlined frame selection whose
        // value is dead in the image).
        if (!pFlags->m_b6)
            sub_0c6acc0(&info);
    }

    Unk_IbgPrototype billboards[256];
    Unk_IbgPrototype interactives[256];
    IB_InitPrototypes(interactives, sizeof(interactives));
    IB_InitPrototypes(billboards, sizeof(billboards));
    const IB_MeshDesc* uniqueKeys[256];
    IB_ElementSet* uniqueSets[256];
    uniqueKeys[0] = NULL;

    uint32_t numInteractives = 0;
    uint32_t numBillboards = 0;
    uint32_t numUniquePrototypes = 0;
    uint32_t numUniquePrototypeSpheres = 0;
    uint32_t numInstances = 0;
    uint32_t lastUnique = 0;
    const __m128 half = UnkV_RecipNR(_mm_set1_ps(2.0f));
    for (int32_t i = 0; i < pBg->m_pBgGeometry->m_10->m_08; ++i) {
        Unk_NgenMesh* pMesh = pBg->m_pBgGeometry->m_10->m_10[i];
        if (!IB_MeshDescOf(pMesh)->m_flags[5])
            continue;
        const uint32_t id = StringToStringId(IB_MeshDescOf(pMesh)->m_name, false);
        IB_ElementSet* pSet = NULL;
        for (int64_t k = 0; k < pDesc->m_58; ++k) {
            if (IB_DescSets(pDesc)[k].m_id == id) {
                pSet = &IB_DescSets(pDesc)[k];
                break;
            }
        }
        if (pSet == NULL)
            continue;
        const float* pData = pMesh->m_e8 != NULL ? (const float*)pMesh->m_e8->m_30 : NULL;
        const IB_MeshDesc* pKey = IB_MeshDescOf(pMesh);
        if (pKey->m_flags[0xe]) {
            RECON_ASSERT(numBillboards < 0x100, "numBillboards < kMaxBillboards", kFile, "LoginLevel", 0x66a);
            Unk_IbgPrototype& bb = billboards[numBillboards];
            bb.m_pMesh = pMesh;
            bb.m_018 = (void*)pData;
            if (uniqueKeys[lastUnique] != pKey) {
                uint32_t u = 0;
                for (; u < numUniquePrototypes; ++u) {
                    if (uniqueKeys[u] == pKey)
                        break;
                }
                if (u < numUniquePrototypes) {
                    lastUnique = u;
                } else {
                    uniqueSets[numUniquePrototypes] = pSet;
                    uniqueKeys[numUniquePrototypes] = pKey;
                    numUniquePrototypeSpheres += pSet->m_count;
                    const uint32_t index = numUniquePrototypes;
                    numUniquePrototypes++;
                    RECON_ASSERT(numUniquePrototypes < 0x100, "numUniquePrototypes < kMaxUniquePrototypes", kFile,
                                 "LoginLevel", 0x699);
                    RECON_ASSERT(numUniquePrototypeSpheres < 0x64, "numUniquePrototypeSpheres < kMaxUniquePivots",
                                 kFile, "LoginLevel", 0x69a);
                    lastUnique = index;
                }
            }
            const __m128 zero = _mm_setzero_ps();
            UnkR_Store(bb.m_0a0[0], _mm_blend_ps(UnkR_Load(pMesh->m_10[0]), zero, 8));
            UnkR_Store(bb.m_0a0[1], _mm_blend_ps(UnkR_Load(pMesh->m_10[1]), zero, 8));
            UnkR_Store(bb.m_0a0[2], _mm_blend_ps(UnkR_Load(pMesh->m_10[2]), zero, 8));
            UnkR_Store(bb.m_0a0[3], _mm_blend_ps(UnkR_Load(pMesh->m_10[3]), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8));
            bb.m_0f0 = pMesh->m_10[3];
            bb.m_090 = (int32_t)lastUnique;
            bb.m_094 = pSet->m_count;
            bb.m_0e0 = IB_NewElementMatrices((int32_t)pSet->m_count, pData);
            numInstances += pSet->m_count;
            numBillboards++;
        } else {
            RECON_ASSERT(numInteractives < 0x100, "numInteractives < kMaxInteractives", kFile, "LoginLevel", 0x6b4);
            Unk_IbgPrototype& ia = interactives[numInteractives];
            ia.m_pMesh = pMesh;
            const __m128 bmin = UnkR_Load(pMesh->m_90);
            const __m128 bmax = UnkR_Load(pMesh->m_a0);
            const __m128 r0 = UnkR_Load(pMesh->m_10[0]);
            const __m128 r1 = UnkR_Load(pMesh->m_10[1]);
            const __m128 r2 = UnkR_Load(pMesh->m_10[2]);
            const __m128 r3 = UnkR_Load(pMesh->m_10[3]);
            UnkR_Store(ia.m_030, bmin);
            UnkR_Store(ia.m_040, bmax);
            UnkR_Store(ia.m_050[0], r0);
            UnkR_Store(ia.m_050[1], r1);
            UnkR_Store(ia.m_050[2], r2);
            UnkR_Store(ia.m_050[3], r3);
            const __m128 lo = IB_XformPoint(bmin, r0, r1, r2, r3);
            const __m128 hi = IB_XformPoint(bmax, r0, r1, r2, r3);
            const __m128 d = _mm_sub_ps(hi, lo);
            const __m128 centre = _mm_add_ps(lo, _mm_mul_ps(d, _mm_set1_ps(0.5f)));
            const __m128 radius = _mm_mul_ps(UnkV_SafeSqrt(UnkV_Dot3(d, d)), half);
            UnkR_Store(ia.m_020, _mm_blend_ps(centre, radius, 8));
            ia.m_018 = (void*)pData;
            ia.m_094 = pSet->m_count;
            ia.m_010 = pSet;
            ia.m_100 = 0;
            ia.m_0e0 = IB_NewElementMatrices((int32_t)pSet->m_count, pData);
            numInteractives++;
        }
    }
    RECON_ASSERT(!(numBillboards > 0 && numUniquePrototypes == 0), "!(numBillboards > 0 && numUniquePrototypes == 0)",
                 kFile, "LoginLevel", 0x6d4);
    if (numInteractives == 0 && numBillboards == 0)
        return;

    IB_WriteLock(&p->m_rwLock);
    const uint64_t used = p->m_usedLevels;
    const uint64_t freeBit = ~used & (used + 1);
    const uint64_t iBackgroundData = freeBit != 0 ? 63 - (uint64_t)__builtin_clzll(freeBit) : ~(uint64_t)0;
    RECON_ASSERT(iBackgroundData < 0x30, "iBackgroundData < kMaxBackgrounds", kFile, "LoginLevel", 0x743);
    Unk_IbgLevelData* pData = (Unk_IbgLevelData*)sub_0c81090(0x40, 0x10);
    p->m_levels[iBackgroundData] = pData;
    (&p->m_usedLevels)[iBackgroundData >> 6] |= (uint64_t)1 << (iBackgroundData & 63);
    pData->m_pBg = pBg;
    pData->m_numA = numInteractives;
    pData->m_numB = numBillboards;
    pData->m_numUniquePrototypes = numUniquePrototypes;
    pData->m_numPivots = numUniquePrototypeSpheres;
    pData->m_numInstances = numInstances;
    pData->m_pPrototypesA = NULL;
    pData->m_pPrototypesB = NULL;
    if (numInteractives != 0) {
        const uint64_t bytes = (uint64_t)numInteractives * sizeof(Unk_IbgPrototype);
        Unk_IbgPrototype* pArray = (Unk_IbgPrototype*)sub_0c810b0(bytes, 0x10);
        IB_InitPrototypes(pArray, bytes);
        pData->m_pPrototypesA = pArray;
        memcpy(pArray, interactives, bytes);
    }
    if (numBillboards != 0) {
        RECON_ASSERT(numUniquePrototypeSpheres < 0x100, "numUniquePrototypeSpheres < kMaxUniquePrototypes", kFile,
                     "LoginLevel", 0x759);
        pData->m_pPivots = (Unk_Vec4f*)sub_0c810b0((uint64_t)numUniquePrototypeSpheres * 0x10, 0x10);
        pData->m_pFirstPivot = (int32_t*)sub_0c810b0((uint64_t)numUniquePrototypes * 4, 0x10);
        if (numUniquePrototypes != 0) {
            uint32_t pivot = 0;
            for (uint32_t u = 0; u < numUniquePrototypes; ++u) {
                pData->m_pFirstPivot[u] = (int32_t)pivot;
                const IB_ElementSet* pSet = uniqueSets[u];
                for (uint32_t k = 0; k < pSet->m_count; ++k) {
                    const float* pParams = pSet->m_params;
                    const uint32_t pivotIndex = pivot + k;
                    UnkR_Store(pData->m_pPivots[pivotIndex],
                               _mm_setr_ps(pParams[7 * k + 4], pParams[7 * k + 5], pParams[7 * k + 6], 1.0f));
                    RECON_ASSERT(pivotIndex < numUniquePrototypeSpheres, "pivotIndex < numUniquePrototypeSpheres",
                                 kFile, "LoginLevel", 0x76c);
                }
                pivot += pSet->m_count;
            }
        }
        const uint64_t bytes = (uint64_t)numBillboards * sizeof(Unk_IbgPrototype);
        Unk_IbgPrototype* pArray = (Unk_IbgPrototype*)sub_0c810b0(bytes, 0x10);
        IB_InitPrototypes(pArray, bytes);
        pData->m_pPrototypesB = pArray;
        memcpy(pArray, billboards, bytes);
    }
    p->m_numLevels++;
    Unk_SpinLockRelease(&p->m_rwLock);   // sfence; xchg [lock], 0
}

// @func 0x00aa43b0
// Logs a level out: finds its data in the level set, removes its instances and billboards
// (compacting both lists and relinking the billboard chain) under the write lock, resets the
// prototype meshes (sub_0b764f0 with false), then frees the slot.
void sub_0aa43b0(Unk_InteractiveBg* p, Unk_Background* pBg)
{
    Unk_IbgLevelData* pData = NULL;
    uint64_t slot = IB_FirstLevel(p);
    while ((uint32_t)slot < 48) {
        Unk_IbgLevelData* const pCand = p->m_levels[(uint32_t)slot];
        if (pCand->m_pBg == pBg) {
            pData = pCand;
            break;
        }
        slot = IB_NextLevel(p, (uint32_t)slot);
    }
    if (pData == NULL)
        return;

    IB_WriteLock(&p->m_rwLock);
    uint32_t n = 0;
    for (uint32_t i = 0; i < p->m_numInstances; ++i) {
        if (p->m_instances[i].m_pBg == pBg)
            continue;
        if (i != n)
            p->m_instances[n] = p->m_instances[i];
        ++n;
    }
    p->m_numInstances = n;

    if (p->m_numBillboards == 0) {
        p->m_numBillboards = 0;
        p->m_firstBillboard = -1;
    } else {
        uint32_t m = 0;
        for (uint32_t i = 0; i < p->m_numBillboards; ++i) {
            if (p->m_billboards[i].m_pBg == pBg)
                continue;
            if (i != m)
                p->m_billboards[m] = p->m_billboards[i];
            ++m;
        }
        p->m_numBillboards = m;
        if (m != 0) {
            const uint32_t last = m - 1;
            for (uint32_t i = 0; i < last; ++i)
                p->m_billboards[i].m_next = (int32_t)(i + 1);
            p->m_billboards[last].m_next = -1;
            p->m_firstBillboard = 0;
        } else {
            p->m_firstBillboard = -1;
        }
    }

    for (uint64_t i = 0; i < pData->m_numB; ++i) {
        Unk_IbgPrototype* pProto = &pData->m_pPrototypesB[i];
        sub_0b764f0(pProto->m_pMesh, pProto->m_018, pProto->m_094, false);
    }
    for (uint64_t i = 0; i < pData->m_numA; ++i) {
        Unk_IbgPrototype* pProto = &pData->m_pPrototypesA[i];
        sub_0b764f0(pProto->m_pMesh, pProto->m_018, pProto->m_094, false);
    }
    (&p->m_usedLevels)[(slot >> 6) & 0x3ffffff] &= ~((uint64_t)1 << (slot & 63));
    --p->m_numLevels;
    Unk_SpinLockRelease(&p->m_rwLock);   // sfence; xchg [lock], 0
}

// @func 0x00aa47f0
// LoginLevel on g_179ca28 when it exists (called from level.cpp).
void sub_0aa47f0(Unk_Background* pBg)
{
    if (g_179ca28 != NULL)
        LoginLevel(g_179ca28, pBg);
}

// @func 0x00aa4810
// sub_0aa43b0 on g_179ca28 (called from level.cpp; no NULL check, unlike sub_0aa47f0).
void sub_0aa4810(Unk_Background* pBg)
{
    sub_0aa43b0(g_179ca28, pBg);
}

// @func 0x00aa4830
void sub_0aa4830()
{
    sub_0aa0570(g_179ca28);
}

// @func 0x00aa4840
// sub_0aa32a0 on g_179ca28 (inlined).
void sub_0aa4840()
{
    sub_0aa32a0(g_179ca28);
}

// @func 0x00aa4870
void sub_0aa4870(const Unk_RenderCamera* pCam)
{
    sub_0aa2f20(g_179ca28, pCam);
}

// @func 0x00aa4890
// Creates the manager (memory context 0x36) into g_179ca28 and resets it (sub_0aa0440 inlined).
void sub_0aa4890()
{
    Unk_AllocContext ctx = { 0x36 };
    Unk_InteractiveBg* const p = new (&ctx) Unk_InteractiveBg;
    g_179ca28 = p;
    sub_0aa0440(p);
}

// @func 0x00aa4910
Unk_DMenu* sub_0aa4910()
{
    return sub_0aa3360(g_179ca28);
}

// @func 0x00aa4930
// sub_0aa0490 on g_179ca28 (inlined).
void sub_0aa4930(const Unk_Vec4f* pV)
{
    sub_0aa0490(g_179ca28, pV);
}

// @func 0x00aa4960
// Empty.  No callers.  UNRESOLVED: role and parameters.
void sub_0aa4960()
{
}

// @func 0x00aa4970 sym=_GLOBAL__sub_I_interactive_background.cpp
// Static initialiser: registers both job entry points under their names.
namespace {
struct IB_JobRegistration
{
    IB_JobRegistration()
    {
        sub_0002570(&g_179ca38, "InteractiveBackgroundJob", InteractiveBackgroundJob);
        sub_0002570(&g_179ca50, "InteractiveBackgroundBillboardsJob", InteractiveBackgroundBillboardsJob);
    }
};
IB_JobRegistration s_jobRegistration;
}
