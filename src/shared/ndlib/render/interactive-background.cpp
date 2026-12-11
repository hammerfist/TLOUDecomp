// shared/src/ndlib/render/interactive-background.cpp (TU 1236, 0xa9ff00..0xaa49a9, 36 functions;
// 32 here).  Reconstruction by render-11.  Path from the assert strings of LoginLevel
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
// Not reconstructed (released): sub_0aa0800 (1923 bytes), sub_0aa0ff0 (4848 bytes, the plant
// animation: GetProcessDeltaTime, sinf), sub_0aa24e0 (2492 bytes, billboards), LoginLevel
// (3223 bytes, asserts on kMaxBillboards / kMaxUniquePrototypes / kMaxInteractives ...).
//
// Names with image evidence: InteractiveBackgroundJob, InteractiveBackgroundBillboardsJob (job
// name strings registered with their entry points by the static initialiser), LoginLevel (assert
// function name).  Menu labels give the setting field names.  Everything else keeps placeholders.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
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

// @func 0x00aa2ea0
// Job entry (argument: &g_179ca28->m_camera, unused): both updates under the read lock.
void InteractiveBackgroundJob(uint64_t arg)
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
void InteractiveBackgroundBillboardsJob(uint64_t arg)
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
    if (msg == 7) {
        sub_0a28a30(&g_172e1b0, p->m_animatePlantsJob);
    } else if (msg == 6) {
        Unk_ParserNode* const pNode = g_172e3b8;
        if (sub_0be7470(pNode))
            p->m_animatePlantsJob = sub_0be7bb0(pNode) != 0;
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
