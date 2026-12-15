// fxmgr.cpp
//
// TU 1162, 66 functions, 0x00a338c0 .. 0x00a37d61.
// Original path (TU source string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/fx/fxmgr.cpp
// Reconstruction by render-42 (50 functions) and render-57 (the other 16).
//
// What it is: the effects manager g_172e520, one global object (constructor sub_0a33bb0,
// destructor sub_0a33dc0 registered with __cxa_atexit by the static initialiser 0xa37d30).  It
// owns, by offset [V]:
//   +0x00 bool   materials loaded (GetMaterials is re-run when set)
//   +0x01..+0x04 flags (master enable, +0x02 checked by sub_0a34e10, no blood, blood mask)
//   +0xa0 U32, +0xa4 U32 count of the 0xb0-byte records at +0xa8 (pointer)
//   +0xb0 / +0xb8 two material sets (+0x178 material table), sub_0a33eb0 / sub_0a34510
//   +0xc0 float (1.0 after sub_0a353f0)
//   +0xc4  8 x Unk_0a38bc0 (0x374 bytes each, the masks)
//   +0x1c68 DameMask, +0x1ca0 8 x Unk_0a385b0 (0x170 bytes each, wet rectangles per character)
//   +0x2830 Unk_0a39a40 (wetfx.cpp probes)
//   +0xf954 U32[8] masks updated this frame, +0xf974 their count, +0xf980 object of TU 1432
//   +0x10fa8 U32 script id, +0x10fb0 its LookupPointer result
// g_172e520 is declared U8[] (unk/ndlib-fx.h, unk/render.h); fields are reached by offset.
//
// Names with image evidence: GetMaterials, ComputeLaserVertexStream (DB names, string evidence).
// Everything else is sub_ / Unk_ / field by offset.
//
// Reconstructed: 66 of 66 (render-42: 50; render-57: the constructor 0xa33bb0, destructor
// 0xa33dc0, static initialiser 0xa37d30, 0xa33ed0, GetMaterials, 0xa345e0, 0xa34730, 0xa348e0,
// 0xa34ac0, 0xa350c0, 0xa35270, 0xa35dd0, ComputeLaserVertexStream, 0xa37520, 0xa37710,
// 0xa378e0).  render-57 additions to the layout [V]:
//   +0x08 float time (clock frame / 300, sub_0a348e0); +0x10 the 0x90-byte settings block of
//   sub_0a33aa0 (laser debug: +0x48 enable, +0x50 / +0x60 points, +0x70 vector, +0x80 width,
//   +0x88 unit index); +0x2820 U32, +0x2824 float, +0x2828 byte; +0xf950 U32 1; +0xf978 float
//   0.98 (per-frame wet rectangle); +0xf980 TU 1432 laser list (U32 count, 0x50-byte lasers from
//   +0xf990); +0x10f70 byte; +0x10fe0 the MaterialDescObserver (tu_1166.cpp Unk_14ec310).
//   The 0xb0-byte units, the lasers, the laser vertices and the per-frame snow state are
//   file-local structs below (Unk_FxUnit, Unk_FxLaser, Unk_FxLaserVertex, Unk_FxFrameState).
// The constructor and destructor are written as functions over g_172e520's bytes; the static
// initialiser calls them explicitly (as tu_1212.cpp sub_0a75780 does).  The observer constructor
// is reached through its symbol (sub_0a3d960 in unk/ndlib-fx.h) because Unk_14ec310 is
// file-local to tu_1166.cpp.
// Signatures of Unk_0a38bc0::sub_0a38df0 / sub_0a38e00 / sub_0a392b0 (wetmask.cpp) were widened to
// the arguments these callers pass [V 0xa358a4, 0xa359b0, 0xa35ad0].
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"       // g_1524a70, sub_0c84610, sub_0c84a70
#include "unk/process.h"       // Unk_1524a70_18
#include "unk/script.h"        // LookupPointer
#include "unk/render.h"        // sub_0afe0f0, Unk_MaterialTable, g_1a39230
#include "unk/ndlib-util.h"    // sub_09b1f00, sub_09b1e60
#include "unk/job.h"
#include "../../corelib/job/job-system.h"   // GetActiveJobId, GetCurrent, sub_0c823a0, Unk_Thread
#include "unk/simd-vec.h"      // UnkV_Dot3, UnkV_RsqrtNR
#include "unk/ndlib-fx.h"      // g_172e520, Unk_0a38bc0, Unk_0a385b0, DameMask, Unk_0a39a40
#include "unk/corelib-memory.h" // sub_0c7cfe0, sub_0c7e290, sub_0c81070, operator new overloads
#include "unk/ndlib-gui.h"     // sub_0b32ad0, sub_0b32ae0
#include "unk/joint-modifiers.h"   // sub_0a74fc0
#include "unk/assert.h"
#include <math.h>              // _FSin

#define FXMGR_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/fx/fxmgr.cpp"

// @func 0x00a338c0 sym=_ZL11sub_0a338c0PcmPKcz
// @func 0x00a33980 sym=_ZL11sub_0a33980PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a338c0, sub_0a33980)

template <typename T>
static inline T *FxAt(U8 *pFx, uint32_t off) { return (T *)(pFx + off); }

// Material lookup in a material set (+0x178: table; +0x08 of the table: 0x28-byte entries).
static inline void *FxFindMaterial(U8 *pSet, U32 id)
{
    U8 *pTable = *(U8 **)(pSet + 0x178);
    if (!pTable)
        return NULL;
    U32 index = sub_0afe0f0((Unk_MaterialTable *)pTable, id);
    if (index == 0xffffffffu)
        return NULL;
    return *(U8 **)(pTable + 8) + (U64)index * 0x28;
}

// @func 0x00a33aa0
// Initial values of a 0x90-byte settings block (callers not found) [V].  Constants
// (0, 2, 0, 2) at 0x115ecd0, (50, 2, 50, 2) at 0x115ece0, 1.0 at 0x115ee10.
void sub_0a33aa0(U8 *p)
{
    __builtin_memset(p, 0, 0x90);   // 32-byte clears at +0x00 .. +0x70 [V]
    *FxAt<float>(p, 0x28) = 1.0f;
    *FxAt<float>(p, 0x2c) = 1.0f;
    *FxAt<float>(p, 0x08) = 6.0f;
    p[0x15] = 0;
    p[0x16] = 0;
    p[0x17] = 1;
    p[0x38] = 0;
    FxAt<float>(p, 0x40)[0] = 0.0f;  FxAt<float>(p, 0x40)[1] = 2.0f;
    FxAt<float>(p, 0x40)[2] = 0.0f;  FxAt<float>(p, 0x40)[3] = 2.0f;
    FxAt<float>(p, 0x50)[0] = 50.0f; FxAt<float>(p, 0x50)[1] = 2.0f;
    FxAt<float>(p, 0x50)[2] = 50.0f; FxAt<float>(p, 0x50)[3] = 2.0f;
    FxAt<float>(p, 0x60)[0] = 1.0f;  FxAt<float>(p, 0x60)[1] = 0.0f;
    FxAt<float>(p, 0x60)[2] = 0.0f;  FxAt<float>(p, 0x60)[3] = 0.0f;
    *FxAt<float>(p, 0x70) = 1.0f;
    *FxAt<float>(p, 0x74) = 1.0f;
    p[0x35] = 0;
    p[0x36] = 1;
    p[0x37] = 0;
    p[0x34] = 0;
    p[0x7c] = 0;
    *FxAt<float>(p, 0x80) = 10.0f;
    p[0x89] = 0;
    p[0x8a] = 0;
    p[0x8b] = 0;
    *FxAt<U32>(p, 0x84) = 0;
}

// @func 0x00a33b60
// Material of a material set by id, or NULL (also for a NULL set).  The id arrives in esi and is
// passed on unchanged [V 0xa33b7e].
void *sub_0a33b60(U8 *pSet, U32 id)
{
    if (!pSet)
        return NULL;
    return FxFindMaterial(pSet, id);
}

// @func 0x00a33eb0
// Stores a material set: the second (+0xb8) when 'second', otherwise the first (+0xb0).
void sub_0a33eb0(U8 *pFx, U8 *pSet, bool second)
{
    if (second)
        *FxAt<U8 *>(pFx, 0xb8) = pSet;
    else
        *FxAt<U8 *>(pFx, 0xb0) = pSet;
}

// @func 0x00a340a0
// Copies a {U32 id, pointer} pair to +0x10fa8 / +0x10fb0.
void sub_0a340a0(U8 *pFx, const U8 *pSrc)
{
    *FxAt<U32>(pFx, 0x10fa8) = *(const U32 *)pSrc;
    *FxAt<U64>(pFx, 0x10fb0) = *(const U64 *)(pSrc + 8);
}

// @func 0x00a344e0
// Re-resolves the script id at +0x10fa8.
void sub_0a344e0(U8 *pFx)
{
    *FxAt<const void *>(pFx, 0x10fb0) = LookupPointer(*FxAt<U32>(pFx, 0x10fa8));
}

// @func 0x00a34510
// Material by id: the second set (+0xb8) first, then the first set (+0xb0); NULL when the first
// set is missing.  Reads g_172e520 directly; rdi is never read [V].
void *sub_0a34510(U8 *, U32 id)
{
    U8 *pFirst = *FxAt<U8 *>(g_172e520, 0xb0);
    if (!pFirst)
        return NULL;
    U8 *pSecond = *FxAt<U8 *>(g_172e520, 0xb8);
    if (pSecond) {
        void *p = FxFindMaterial(pSecond, id);
        if (p)
            return p;
    }
    return FxFindMaterial(pFirst, id);
}

// @func 0x00a345b0
// Clears byte +0 when byte +0 is clear and +0x08 and +0x58 are set: a store of the value it
// already has (original behaviour, kept) [V 0xa345b0..0xa345c3].
void sub_0a345b0(U8 *p)
{
    if (!p[0] && *FxAt<U64>(p, 0x08) && *FxAt<U64>(p, 0x58))
        p[0] = 0;
}

// @func 0x00a345d0
// Returns 0.  Arguments UNRESOLVED.
I32 sub_0a345d0()
{
    return 0;
}

// @func 0x00a34860
// Shutdown of the masks and the DameMask textures.
void sub_0a34860(U8 *pFx)
{
    for (int i = 0; i < 8; ++i)
        FxAt<Unk_0a38bc0>(pFx, 0xc4)[i].sub_0a38c20();
    FxAt<DameMask>(pFx, 0x1c68)->sub_0a397a0();
}

// @func 0x00a34e10
// Counts a use of record 'index' (+0xa8 records, +0xa8 counter in each) and forwards the call to
// the object at +0xf980, unless the frame-timing float +0x60 is 0, the flag +0x02 is set or
// index >= +0xa4.  rdx, rcx, r8, r9 and xmm0 are passed through untouched [V].
void sub_0a34e10(U8 *pFx, U32 index, const void *a, const void *b, const void *c, const void *d,
                 float f)
{
    if (*(const float *)((const U8 *)g_1524a70.field_18 + 0x60) == 0.0f)
        return;
    if (pFx[2])
        return;
    if (index >= *FxAt<U32>(pFx, 0xa4))
        return;
    U8 *pRecords = *FxAt<U8 *>(pFx, 0xa8);
    ++*(I32 *)(pRecords + (U64)index * 0xb0 + 0xa8);
    sub_0c1e940(pFx + 0xf980, index, a, b, c, d, f, 1);
}

// @func 0x00a34e80
void sub_0a34e80()
{
}

// @func 0x00a34e90
// Kicks the wetness probes (+0x2830).
void sub_0a34e90(U8 *pFx)
{
    FxAt<Unk_0a39a40>(pFx, 0x2830)->sub_0a39f60();
}

// @func 0x00a350b0
void sub_0a350b0()
{
}

// @func 0x00a353f0
void sub_0a353f0(U8 *pFx)
{
    *FxAt<float>(pFx, 0xc0) = 1.0f;
}

// @func 0x00a35400
void sub_0a35400()
{
}

// @func 0x00a35710
float sub_0a35710(U8 *pFx)
{
    return *FxAt<float>(pFx, 0xc0);
}

// @func 0x00a361a0
// Render-target set of the wet rectangles of character 'id' (slot id & 7), or -1 when the slot
// belongs to another id or holds no rectangle (+0x16c <= 0).
I32 sub_0a361a0(U8 *pFx, I32 id)
{
    Unk_0a385b0 *p = &FxAt<Unk_0a385b0>(pFx, 0x1ca0)[id & 7];
    if (p->field_0c == id && (I32)p->field_16c > 0)
        return (I32)p->field_04;
    return -1;
}

// @func 0x00a362d0
void *sub_0a362d0()
{
    return g_1a39230;
}

// @func 0x00a362e0
// Requests a clear of the wet rectangles of character 'id' (same slot test as sub_0a361a0).
void sub_0a362e0(U8 *pFx, I32 id)
{
    Unk_0a385b0 *p = &FxAt<Unk_0a385b0>(pFx, 0x1ca0)[id & 7];
    if (p->field_0c == id && (I32)p->field_16c > 0)
        p->field_18 = true;
}

// @func 0x00a36310
// Records mask 'id' as updated this frame (at most 8, each once).
void sub_0a36310(U8 *pFx, U32 id)
{
    U32 count = *FxAt<U32>(pFx, 0xf974);
    if (count > 7) {
        sub_0c84610(6);
        sub_0c84a70("Trying to update too many fx render masks in a single frame\n");
        return;
    }
    U32 *pIds = FxAt<U32>(pFx, 0xf954);
    U32 i = 0;
    for (; i < count; ++i) {
        if (pIds[i] == id) {
            sub_0c84610(6);
            sub_0c84a70("Trying to update same fx render mask twice in a single frame\n");
            return;
        }
    }
    *FxAt<U32>(pFx, 0xf974) = i + 1;
    pIds[i] = id;
}

// @func 0x00a36380
// Requests a clear of all eight wet-rectangle slots.
void sub_0a36380(U8 *pFx)
{
    for (int i = 0; i < 8; ++i)
        FxAt<Unk_0a385b0>(pFx, 0x1ca0)[i].field_18 = true;
}

// @func 0x00a363c0
// First word of the DameMask texture 'index' (only index <= 0 accepted; the second texture when
// +0xa0 is set), or NULL when that texture's byte +0x10 is clear.  The index is not checked
// against negative values (original) [V].
void *sub_0a363c0(U8 *pFx, I32 index)
{
    if (index > 0)
        return NULL;
    U8 *pTex;
    // The index is sign-extended and scaled in 64 bits (movsxd; imul), so a negative index
    // reaches below the table; FxAt's 32-bit offset would wrap it instead.
    if (*FxAt<U32>(pFx, 0xa0))
        pTex = *(U8 **)(pFx + 0x1c80 + (I64)index * 0x38);
    else
        pTex = *(U8 **)(pFx + 0x1c78 + (I64)index * 0x38);
    if (!pTex[0x10])
        return NULL;
    return *(void **)pTex;
}

// The three 'accumulates snow' queries: the per-frame block of the previous frame
// (sub_09b1e60(*sub_09b1f00() - 1)), its +0x178 state byte, else the manager's debug flag.
static inline bool FxSnowQuery(U8 *pFx, U32 stateByte, U32 debugByte)
{
    U8 *pFrame = (U8 *)sub_09b1e60(*(int64_t *)sub_09b1f00() - 1);
    if (!pFrame)
        return false;
    U8 *pState = *(U8 **)(pFrame + 0x178);
    if (!pState)
        return false;
    if (pState[stateByte])
        return true;
    return pFx[debugByte] != 0;
}

// @func 0x00a37bb0
// Snow from ground: state byte +0x08, debug flag +0x45.
bool sub_0a37bb0(U8 *pFx)
{
    return FxSnowQuery(pFx, 0x08, 0x45);
}

// @func 0x00a37c00
// Snow from sky: state byte +0x09, debug flag +0x44.
bool sub_0a37c00(U8 *pFx)
{
    return FxSnowQuery(pFx, 0x09, 0x44);
}

// @func 0x00a37c50
// Snow from water: state byte +0x0a, debug flag +0x46.
bool sub_0a37c50(U8 *pFx)
{
    return FxSnowQuery(pFx, 0x0a, 0x46);
}

// The three setters (called by the script natives set-state-character-accumulates-snow-from-*).
// They read +0x178 of the pointer sub_09b1f00 returns itself, unlike the queries above, which
// dereference it as a frame number [V 0xa37ca8..0xa37cbe].  UNRESOLVED: whether that is an
// original bug; kept as in the image.
static inline void FxSnowSet(U32 stateByte, bool value)
{
    U8 *p = sub_09b1f00();
    if (!p)
        return;
    U8 *pState = *(U8 **)(p + 0x178);
    if (pState)
        pState[stateByte] = value;
}

// @func 0x00a37ca0
void sub_0a37ca0(U8 *, bool value)
{
    FxSnowSet(0x08, value);
}

// @func 0x00a37cd0
void sub_0a37cd0(U8 *, bool value)
{
    FxSnowSet(0x09, value);
}

// @func 0x00a37d00
void sub_0a37d00(U8 *, bool value)
{
    FxSnowSet(0x0a, value);
}

// ---------------------------------------------------------------------------
// Locked accessors.  The manager's recursive job lock (owner +0x10fc0, count +0x10fd0) is the
// scheme of unk/gamelib-tasks.h Unk_TaskMgrLock; copied here because ndlib must not include a
// gamelib header.  Lock(): owner id = active job id, or native thread | bit 62; spin with
// cmpxchg until owned; ++count; lfence.  Unlock(): sfence; if owner, --count, release at 0 [V].
// ---------------------------------------------------------------------------
struct Unk_FxMgrLock
{
    volatile I64 m_owner;   // +0x00 (manager +0x10fc0)
    U64          field_08;
    U32          m_count;   // +0x10 (manager +0x10fd0)

    static I64 OwnerId()
    {
        I64 id = GetActiveJobId();
        if (id < 0) {
            Unk_Thread t = GetCurrent();
            id = (I64)(uintptr_t)sub_0c823a0(&t) | 0x4000000000000000LL;
        }
        return id;
    }
    void Lock()
    {
        I64 id = OwnerId();
        while (m_owner != id && !__sync_bool_compare_and_swap(&m_owner, (I64)0, id))
            ;
        ++m_count;
        __builtin_ia32_lfence();
    }
    void Unlock()
    {
        __builtin_ia32_sfence();
        I64 id = OwnerId();
        if (m_owner == id && --m_count == 0)
            __sync_lock_test_and_set(&m_owner, (I64)0);
    }
};
static inline Unk_FxMgrLock *FxLock(U8 *pFx) { return FxAt<Unk_FxMgrLock>(pFx, 0x10fc0); }
static inline Unk_0a38bc0 *FxMasks(U8 *pFx) { return FxAt<Unk_0a38bc0>(pFx, 0xc4); }
static inline Unk_0a385b0 *FxWetRects(U8 *pFx) { return FxAt<Unk_0a385b0>(pFx, 0x1ca0); }
static inline DameMask *FxDameMask(U8 *pFx) { return FxAt<DameMask>(pFx, 0x1c68); }

// @func 0x00a35410
// Sets mask field +0x10 of all eight masks (caller: $script::set-time-to-dry-period).
void sub_0a35410(U8 *pFx, float v)
{
    FxLock(pFx)->Lock();
    for (int i = 0; i < 8; ++i)
        FxMasks(pFx)[i].field_10 = v;
    FxLock(pFx)->Unlock();
}

// @func 0x00a35510
// Sets mask field +0x14 of all eight masks.
void sub_0a35510(U8 *pFx, float v)
{
    FxLock(pFx)->Lock();
    for (int i = 0; i < 8; ++i)
        FxMasks(pFx)[i].field_14 = v;
    FxLock(pFx)->Unlock();
}

// @func 0x00a35610
// Texture of mask 'index' (NULL when index > 7 or materials not loaded).
void *sub_0a35610(U8 *pFx, U32 index)
{
    FxLock(pFx)->Lock();
    void *p = NULL;
    if (index <= 7 && pFx[0])
        p = FxMasks(pFx)[index].sub_0a393e0();
    FxLock(pFx)->Unlock();
    return p;
}

// @func 0x00a35720
// Rate-limited full-screen rectangle on mask 'index', v scaled by +0xc0.
void sub_0a35720(U8 *pFx, U32 index, float v)
{
    FxLock(pFx)->Lock();
    if (index <= 7)
        FxMasks(pFx)[index].sub_0a39380(v * *FxAt<float>(pFx, 0xc0));
    FxLock(pFx)->Unlock();
}

// @func 0x00a35820
void sub_0a35820(U8 *pFx, U32 index, bool b)
{
    FxLock(pFx)->Lock();
    if (index <= 7)
        FxMasks(pFx)[index].sub_0a38df0(b);
    FxLock(pFx)->Unlock();
}

// @func 0x00a35910
// Forwards (a, b * +0xc0, c) to mask 'index' (the callee is empty).
void sub_0a35910(U8 *pFx, U32 index, float a, float b, float c)
{
    FxLock(pFx)->Lock();
    if (index <= 7)
        FxMasks(pFx)[index].sub_0a38e00(a, b * *FxAt<float>(pFx, 0xc0), c);
    FxLock(pFx)->Unlock();
}

// @func 0x00a35a10
// Adds a rectangle to mask 'index' (when the materials are loaded); last float from +0x2824.
void sub_0a35a10(U8 *pFx, U32 charId, bool sub, bool type1, float u0, float v0, float u1, float v1,
                 float value)
{
    FxLock(pFx)->Lock();
    if (charId <= 7 && pFx[0])
        FxMasks(pFx)[charId].sub_0a392b0(sub, type1, u0, v0, u1, v1, value,
                                         *FxAt<float>(pFx, 0x2824));
    FxLock(pFx)->Unlock();
}

// @func 0x00a35b40
// Full-screen rectangle (value) on mask 'charId', or on all eight masks when 'all' (the index
// is still checked first) [V 0xa35bb8..0xa35bc5].
void sub_0a35b40(U8 *pFx, U32 charId, bool all, float value)
{
    FxLock(pFx)->Lock();
    if (charId <= 7) {
        if (all) {
            for (int i = 0; i < 8; ++i)
                FxMasks(pFx)[i].sub_0a38c80(value);
        } else {
            FxMasks(pFx)[charId].sub_0a38c80(value);
        }
    }
    FxLock(pFx)->Unlock();
}

// @func 0x00a35cc0
// Makes mask 'index' wetter (delta * +0xc0 > 0) or drier (its absolute value) [V 0xa35d67].
void sub_0a35cc0(U8 *pFx, I32 index, float delta)
{
    FxLock(pFx)->Lock();
    if ((U32)index <= 7) {
        float v = delta * *FxAt<float>(pFx, 0xc0);
        if (v > 0.0f)
            FxMasks(pFx)[index].sub_0a39300(v);
        else
            FxMasks(pFx)[index].sub_0a39340(__builtin_fabsf(v));
    }
    FxLock(pFx)->Unlock();
}

// @func 0x00a35f40
// Takes a reference on the wet-rectangle slot of 'id', or allocates the first free slot (use
// count +0x16c == 0) with a new id ((counter * 8) % 0x7ffffff8 | slot; counter +0x2820) and
// requests its clear.  When every slot is in use the given id is returned unchanged [V 0xa35fdf].
// No lock is taken.
I32 sub_0a35f40(U8 *pFx, I32 id)
{
    Unk_0a385b0 *pRects = FxWetRects(pFx);
    if (id != -1) {
        Unk_0a385b0 *p = &pRects[id & 7];
        if (p->field_0c == id && (I32)p->field_16c > 0) {
            ++p->field_16c;
            return id;
        }
    }
    U32 slot = 0;
    while (pRects[slot].field_16c != 0) {
        if (++slot == 8)
            return id;
    }
    U32 counter = (*FxAt<U32>(pFx, 0x2820))++;
    pRects[slot].field_16c = 1;
    I32 newId = (I32)(((counter * 8) % 0x7ffffff8u) | slot);
    pRects[slot].field_0c = newId;
    pRects[slot].field_18 = true;
    return newId;
}

// @func 0x00a360b0
// Drops a reference on the wet-rectangle slot of 'id'.
void sub_0a360b0(U8 *pFx, I32 id)
{
    FxLock(pFx)->Lock();
    Unk_0a385b0 *p = &FxWetRects(pFx)[id & 7];
    if (p->field_0c == id && (I32)p->field_16c > 0)
        --p->field_16c;
    FxLock(pFx)->Unlock();
}

// @func 0x00a361d0
// Texture of the wet rectangles of 'id', or the fallback texture g_1a39230.
void *sub_0a361d0(U8 *pFx, I32 id)
{
    FxLock(pFx)->Lock();
    void *p;
    Unk_0a385b0 *pSlot = &FxWetRects(pFx)[id & 7];
    if (pSlot->field_0c == id && (I32)pSlot->field_16c > 0)
        p = pSlot->sub_0a38ba0();
    else
        p = g_1a39230;
    FxLock(pFx)->Unlock();
    return p;
}

// The DameMask accessors: only index 0 exists.

// @func 0x00a36400
void sub_0a36400(U8 *pFx, U32 charId, float value)
{
    FxLock(pFx)->Lock();
    if (charId == 0)
        FxDameMask(pFx)->sub_0a39760(value);
    FxLock(pFx)->Unlock();
}

// @func 0x00a364e0
void sub_0a364e0(U8 *pFx, U32 index, U32 x, U32 y, float value)
{
    FxLock(pFx)->Lock();
    if (index == 0)
        FxDameMask(pFx)->sub_0a394f0(x, y, value);
    FxLock(pFx)->Unlock();
}

// @func 0x00a365d0
void sub_0a365d0(U8 *pFx, U32 charId, float u0, float v0, float u1, float v1, float value)
{
    FxLock(pFx)->Lock();
    if (charId == 0)
        FxDameMask(pFx)->sub_0a39530(u0, v0, u1, v1, value);
    FxLock(pFx)->Unlock();
}

// @func 0x00a366e0
void sub_0a366e0(U8 *pFx, U32 index, float u0, float v0, float u1, float v1, float value)
{
    FxLock(pFx)->Lock();
    if (index == 0)
        FxDameMask(pFx)->sub_0a39660(u0, v0, u1, v1, value);
    FxLock(pFx)->Unlock();
}

// @func 0x00a367f0
// Like sub_0a34e10 with a direction: normalize(*pTo - *pFrom) (rsqrt plus one Newton step) is
// passed twice to the TU 1432 object, last argument 0; xmm0 passes through [V].
void sub_0a367f0(U8 *pFx, U32 index, const float *pFrom, const float *pTo, float f)
{
    if (*(const float *)((const U8 *)g_1524a70.field_18 + 0x60) == 0.0f)
        return;
    if (pFx[2])
        return;
    if (index >= *FxAt<U32>(pFx, 0xa4))
        return;
    U8 *pRecords = *FxAt<U8 *>(pFx, 0xa8);
    ++*(I32 *)(pRecords + (U64)index * 0xb0 + 0xa8);
    __m128 d = _mm_sub_ps(_mm_loadu_ps(pTo), _mm_loadu_ps(pFrom));
    float dir[4];
    _mm_storeu_ps(dir, _mm_mul_ps(d, UnkV_RsqrtNR(UnkV_Dot3(d, d))));
    sub_0c1e940(pFx + 0xf980, index, pFrom, dir, pTo, dir, f, 0);
}

// @func 0x00a34ea0
// Binds the targets of the eight masks, then of the eight wet-rectangle objects.
void sub_0a34ea0(U8 *pFx, Unk_GfxContext *pCtx)
{
    for (int i = 0; i < 8; ++i)
        FxMasks(pFx)[i].sub_0a39230(pCtx);
    for (int i = 0; i < 8; ++i)
        FxWetRects(pFx)[i].sub_0a38640(pCtx);
}

// @func 0x00a34fb0
// When +0x00, +0x01 (read together as one U16 [V 0xa3501b]) and +0x25 are set, adds a
// full-screen (0, 0, 1, 1) rectangle with value 1 and alpha 1 to mask 0.
void sub_0a34fb0(U8 *pFx)
{
    FxLock(pFx)->Lock();
    if (pFx[0] && pFx[1] && pFx[0x25])
        FxMasks(pFx)[0].sub_0a38d60(false, false, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    FxLock(pFx)->Unlock();
}

// @func 0x00a37420
// Copies 27 dwords of g_1a85e50 (+0x58c .. +0x5f8) into a parameter block, in this order [V].
void sub_0a37420(U8 *pDst)
{
    *FxAt<U32>(pDst, 0x10) = *FxAt<U32>(g_1a85e50, 0x5b4);
    *FxAt<U32>(pDst, 0x14) = *FxAt<U32>(g_1a85e50, 0x5c0);
    *FxAt<U32>(pDst, 0x18) = *FxAt<U32>(g_1a85e50, 0x5b0);
    *FxAt<U32>(pDst, 0x1c) = *FxAt<U32>(g_1a85e50, 0x5bc);
    *FxAt<U32>(pDst, 0x20) = *FxAt<U32>(g_1a85e50, 0x5b8);
    *FxAt<U32>(pDst, 0x24) = *FxAt<U32>(g_1a85e50, 0x5c4);
    *FxAt<U32>(pDst, 0x00) = *FxAt<U32>(g_1a85e50, 0x5ac);
    *FxAt<U32>(pDst, 0x04) = *FxAt<U32>(g_1a85e50, 0x594);
    *FxAt<U32>(pDst, 0x08) = *FxAt<U32>(g_1a85e50, 0x58c);
    *FxAt<U32>(pDst, 0x0c) = *FxAt<U32>(g_1a85e50, 0x590);
    *FxAt<U32>(pDst, 0x28) = *FxAt<U32>(g_1a85e50, 0x59c);
    *FxAt<U32>(pDst, 0x34) = *FxAt<U32>(g_1a85e50, 0x598);
    *FxAt<U32>(pDst, 0x30) = *FxAt<U32>(g_1a85e50, 0x5a4);
    *FxAt<U32>(pDst, 0x6c) = *FxAt<U32>(g_1a85e50, 0x5a8);
    *FxAt<U32>(pDst, 0x68) = *FxAt<U32>(g_1a85e50, 0x5c8);
    *FxAt<U32>(pDst, 0x38) = *FxAt<U32>(g_1a85e50, 0x5d0);
    *FxAt<U32>(pDst, 0x3c) = *FxAt<U32>(g_1a85e50, 0x5e4);
    *FxAt<U32>(pDst, 0x40) = *FxAt<U32>(g_1a85e50, 0x5d8);
    *FxAt<U32>(pDst, 0x44) = *FxAt<U32>(g_1a85e50, 0x5f0);
    *FxAt<U32>(pDst, 0x48) = *FxAt<U32>(g_1a85e50, 0x5d4);
    *FxAt<U32>(pDst, 0x4c) = *FxAt<U32>(g_1a85e50, 0x5e8);
    *FxAt<U32>(pDst, 0x60) = *FxAt<U32>(g_1a85e50, 0x5cc);
    *FxAt<U32>(pDst, 0x64) = *FxAt<U32>(g_1a85e50, 0x5e0);
    *FxAt<U32>(pDst, 0x50) = *FxAt<U32>(g_1a85e50, 0x5dc);
    *FxAt<U32>(pDst, 0x54) = *FxAt<U32>(g_1a85e50, 0x5ec);
    *FxAt<U32>(pDst, 0x58) = *FxAt<U32>(g_1a85e50, 0x5f4);
    *FxAt<U32>(pDst, 0x5c) = *FxAt<U32>(g_1a85e50, 0x5f8);
}

// ===========================================================================
// render-57: the remaining 16 functions of the TU.
// ===========================================================================

// The 0xb0-byte fx unit records at +0xa8 (count +0xa4), allocated by GetMaterials, one per entry
// of the material description (+0x10fb0).  Two 0x50-byte halves [V]: the beam quads (+0x00) and
// the end caps (+0x50) of the lasers (ComputeLaserVertexStream).  Roles [I].  File-local: no other
// reconstructed TU reaches the records.
struct Unk_FxUnitHalf
{
    U8    field_00;        // +0x00 [V] 0 (sub_0a345b0)
    U8    pad_01[7];
    void *field_08;        // +0x08 [V] material (0x28-byte material table entry)
    float field_10[4];     // +0x10 [V] colour (x, y, z of the description entry, 1)
    float field_20;        // +0x20 [V] size (half width of the beam / of the cap)
    U32   field_24;        // +0x24 [V] first vertex
    U32   field_28;        // +0x28 [V] vertex count
    U32   field_2c;        // +0x2c [V] next vertex to write
    U8    field_30[0x20];  // +0x30 [V] zeroed only

    // INFERRED: inline constructor (0xa341a0 loop body).
    Unk_FxUnitHalf() : field_00(0), field_08(NULL), field_20(0.0f), field_24(0), field_28(0), field_2c(0)
    {
        field_10[0] = 0.0f; field_10[1] = 0.0f; field_10[2] = 0.0f; field_10[3] = 1.0f;
        __builtin_memset(field_30, 0, sizeof(field_30));
    }
};
struct Unk_FxUnit
{
    Unk_FxUnitHalf field_00;   // +0x00 [V] beam
    Unk_FxUnitHalf field_50;   // +0x50 [V] caps
    U64   field_a0;            // +0xa0 [V] zeroed only
    I32   field_a8;            // +0xa8 [V] uses this frame (sub_0a34e10); not set by the constructor
    bool  field_ac;            // +0xac [V] cap at the start point
    bool  field_ad;            // +0xad [V] cap at the end point
    U8    pad_ae[2];

    Unk_FxUnit() : field_a0(0) {}
};
static inline Unk_FxUnit *FxUnits(U8 *pFx) { return *FxAt<Unk_FxUnit *>(pFx, 0xa8); }

// Laser of the TU 1432 object at +0xf980 (U32 count at +0xf980, 0x50-byte lasers from +0xf990),
// as filled by sub_0c1e940 (a, b, c, d, f, e of sub_0a34e10 / sub_0a367f0).  Roles [I].
struct Unk_FxLaser
{
    float field_00[4];   // +0x00 [V] start point
    float field_10[4];   // +0x10 [V] end point
    float field_20[4];   // +0x20 [V] direction (used when field_48 is set)
    float field_30[4];   // +0x30 (not read here)
    float field_40;      // +0x40 [V] width
    U32   field_44;      // +0x44 [V] fx unit index
    bool  field_48;      // +0x48 [V] orient by field_20 rather than by the camera
    U8    pad_49[7];
};
static inline Unk_FxLaser *FxLasers(U8 *pFx) { return FxAt<Unk_FxLaser>(pFx, 0xf990); }

void sub_0a35270(U8 *pFx);   // defined below (same TU), called by sub_0a350c0

// Vertex written by ComputeLaserVertexStream, 0x50 bytes [V stride].  Roles [I].
struct Unk_FxLaserVertex
{
    float field_00[3];   // +0x00 [V] position
    U32   pad_0c;
    float field_10[4];   // +0x10 [V] colour
    float field_20;      // +0x20 [V] u
    float field_24;      // +0x24 [V] v
    U8    pad_28[8];
    float field_30[4];   // +0x30 [V] (time, 0, 0, 0)
    float field_40[3];   // +0x40 [V] normal (beam quads only)
    U32   pad_4c;
};

// Snow-accumulation state of a frame block (sub_09b1f00() +0x178), 0x10 bytes [V 0xa34a50].
// The state bytes are read by sub_0a37bb0 / sub_0a37c00 / sub_0a37c50.
struct Unk_FxFrameState
{
    Unk_GfxContext *field_00;   // +0x00 [V] the 'FxWork' context (sub_0a350c0)
    bool  field_08;             // +0x08 [V] snow from ground: 1
    bool  field_09;             // +0x09 [V] snow from sky: 0
    bool  field_0a;             // +0x0a [V] snow from water: 1
    U8    pad_0b[5];

    Unk_FxFrameState() : field_00(NULL), field_08(true), field_09(false), field_0a(true) {}
};

// Inlined vector code (the yzx cross product of the vector library and a normalise).
static inline __m128 FxYzx(__m128 v) { return _mm_permute_ps(v, 0x09); }
static inline __m128 FxCross(__m128 a, __m128 b)
{
    return FxYzx(_mm_sub_ps(_mm_mul_ps(a, FxYzx(b)), _mm_mul_ps(FxYzx(a), b)));
}
static inline __m128 FxNormalize(__m128 v)
{
    return _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot3(v, v)));
}

// @func 0x00a33bb0
// Constructor of the manager (g_172e520 is U8[], so this is written as a function over its
// bytes).  Member initialisers in offset order, then the 0x90-byte settings block at +0x10 with
// the values of sub_0a33aa0 (inlined there; stores here [V 0xa33cec..0xa33da2]).
void sub_0a33bb0(U8 *pFx)
{
    pFx[0] = 0;
    pFx[1] = 1;
    pFx[3] = 0;
    pFx[4] = 1;
    *FxAt<float>(pFx, 0xc0) = 1.0f;
    for (int i = 0; i < 8; ++i)
        FxMasks(pFx)[i].sub_0a38bc0();
    for (int i = 0; i < 8; ++i)
        FxWetRects(pFx)[i].sub_0a385b0();
    pFx[0x2828] = 1;
    FxAt<Unk_0a39a40>(pFx, 0x2830)->sub_0a39a40();
    *FxAt<U32>(pFx, 0xf950) = 1;
    *FxAt<U32>(pFx, 0xf974) = 0;
    *FxAt<float>(pFx, 0xf978) = 0.98f;   // 0x3f7ae148
    *FxAt<U32>(pFx, 0xf980) = 0;
    __atomic_store_n(&FxLock(pFx)->m_owner, (I64)0, __ATOMIC_SEQ_CST);   // xchg [V 0xa33cd6]
    FxLock(pFx)->m_count = 0;
    sub_0a3d960(pFx + 0x10fe0);   // Unk_14ec310 (tu_1166.cpp) constructor

    U8 *p = pFx + 0x10;
    __builtin_memset(p, 0, 0x90);
    *FxAt<float>(p, 0x28) = 1.0f;
    *FxAt<float>(p, 0x2c) = 1.0f;
    *FxAt<float>(p, 0x08) = 6.0f;
    p[0x15] = 0;
    p[0x16] = 0;
    p[0x17] = 1;
    p[0x38] = 0;
    FxAt<float>(p, 0x40)[0] = 0.0f;  FxAt<float>(p, 0x40)[1] = 2.0f;
    FxAt<float>(p, 0x40)[2] = 0.0f;  FxAt<float>(p, 0x40)[3] = 2.0f;
    FxAt<float>(p, 0x50)[0] = 50.0f; FxAt<float>(p, 0x50)[1] = 2.0f;
    FxAt<float>(p, 0x50)[2] = 50.0f; FxAt<float>(p, 0x50)[3] = 2.0f;
    FxAt<float>(p, 0x60)[0] = 1.0f;  FxAt<float>(p, 0x60)[1] = 0.0f;
    FxAt<float>(p, 0x60)[2] = 0.0f;  FxAt<float>(p, 0x60)[3] = 0.0f;
    *FxAt<float>(p, 0x70) = 1.0f;
    *FxAt<float>(p, 0x74) = 1.0f;
    p[0x35] = 0;
    p[0x36] = 1;
    p[0x37] = 0;
    p[0x34] = 0;
    p[0x7c] = 0;
    *FxAt<float>(p, 0x80) = 10.0f;
    p[0x89] = 0;
    p[0x8a] = 0;
    p[0x8b] = 0;
    *FxAt<U32>(p, 0x84) = 0;
}

// @func 0x00a33dc0
// Destructor: the cast job of the wetness probes, then the wet-rectangle and mask objects in
// reverse order.  No call for the observer at +0x10fe0 [V].
void sub_0a33dc0(U8 *pFx)
{
    sub_0927c10(FxAt<Unk_0a39a40>(pFx, 0x2830)->Job());
    for (int i = 7; i >= 0; --i)
        FxWetRects(pFx)[i].sub_0a38620();
    for (int i = 7; i >= 0; --i)
        FxMasks(pFx)[i].sub_0a38c20();
}

// @func 0x00a33ed0
// Initialisation (caller 0x404c0): stores the material-description reference, and when the first
// material set exists registers the observer, sets up the masks (indices 0..7), the DameMask
// (32 x 32) and the wet-rectangle slots (render-target sets 0x65..0x6c), then loads the materials.
void sub_0a33ed0(U8 *pFx, const U8 *pRef)
{
    sub_0a340a0(pFx, pRef);
    if (!*FxAt<U8 *>(pFx, 0xb0))
        return;
    sub_0bba720((Unk_ScriptObserver *)(pFx + 0x10fe0));
    for (U32 i = 0; i < 8; ++i)
        FxMasks(pFx)[i].sub_0a38bf0(i);
    FxDameMask(pFx)->InitMemory(0x20, 0x20);
    *FxAt<U32>(pFx, 0x2820) = 0;
    for (U32 i = 0; i < 8; ++i)
        FxWetRects(pFx)[i].sub_0a397e0((I32)i, 0x65 + i);
    *FxAt<U32>(pFx, 0xa0) = *(const U32 *)((const U8 *)g_1524a70.field_18 + 0x30) & 1;
    GetMaterials(pFx, 0);
    *FxAt<U32>(pFx, 0xf974) = 0;
    *FxAt<U32>(pFx, 0xf980) = 0;
    pFx[0] = 1;
}

// Material by id from the second set, then the first (as sub_0a34510, with the sets in locals).
static inline void *FxFindMaterial2(U8 *pFirst, U8 *pSecond, U32 id)
{
    if (pSecond) {
        void *p = FxFindMaterial(pSecond, id);
        if (p)
            return p;
    }
    return FxFindMaterial(pFirst, id);
}

// @func 0x00a340c0
// GetMaterials [N].  The material sets are read from g_172e520, the description from pFx
// (+0x10fb0: U32 count, then 0x40-byte entries at +0x08).  The unit array is reallocated when
// the count changed; each unit gets the beam material (entry +0x08) and the cap material
// (entry +0x18), both required.  The second argument is never read [V].
void GetMaterials(U8 *pFx, I32)
{
    U8 *pFirst = *FxAt<U8 *>(g_172e520, 0xb0);
    if (!pFirst)
        return;
    const U8 *pDesc = *FxAt<const U8 *>(pFx, 0x10fb0);
    if (!pDesc)
        return;
    U8 *pSecond = *FxAt<U8 *>(g_172e520, 0xb8);

    if (*FxAt<U32>(pFx, 0xa4) != *(const U32 *)pDesc) {
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext push = {0x36};
        sub_0c7e290(&push);
        if (FxUnits(pFx))
            sub_0c81070(FxUnits(pFx));
        Unk_AllocContext ctx = {0x36};
        *FxAt<Unk_FxUnit *>(pFx, 0xa8) = new (&ctx, 0x80) Unk_FxUnit[*(const I32 *)pDesc];
        RECON_ASSERTF(FxUnits(pFx) != NULL, "m_fxUnits != NULL", FXMGR_FILE, "GetMaterials", 0xf0,
                      "Failed to allocate memory for fx units");
    }
    *FxAt<U32>(pFx, 0xa4) = *(const U32 *)pDesc;
    if (!*(const U32 *)pDesc)
        return;

    for (U32 i = 0; i < *(const U32 *)pDesc; ++i) {
        Unk_FxUnit *pUnit = &FxUnits(pFx)[i];
        pUnit->field_00.field_00 = 0;
        pUnit->field_00.field_08 = NULL;
        __builtin_memset(&pUnit->field_00.field_20, 0, 0x30);   // +0x20 .. +0x4f
        pUnit->field_50.field_00 = 0;
        pUnit->field_50.field_08 = NULL;
        __builtin_memset(&pUnit->field_50.field_20, 0, 0x30);   // +0x70 .. +0x9f
        pUnit->field_a0 = 0;
        pUnit->field_a8 = 0;

        const U8 *pEntry = *(const U8 *const *)(pDesc + 8) + (U64)i * 0x40;
        U32 beamId = *(const U32 *)(pEntry + 0x08);
        U32 capId  = *(const U32 *)(pEntry + 0x18);
        void *pBeam = FxFindMaterial2(pFirst, pSecond, beamId);
        void *pCap  = FxFindMaterial2(pFirst, pSecond, capId);

        pUnit = &FxUnits(pFx)[i];
        pUnit->field_00.field_00 = 0;
        pUnit->field_00.field_2c = 0;
        pUnit->field_00.field_24 = 0;
        pUnit->field_00.field_28 = 0;
        pUnit->field_00.field_08 = NULL;
        pUnit->field_50.field_2c = 0;
        pUnit->field_50.field_24 = 0;
        pUnit->field_50.field_28 = 0;
        pUnit->field_50.field_08 = NULL;
        if (pBeam && pCap) {
            pUnit->field_00.field_08 = pBeam;
            pUnit->field_50.field_08 = pCap;
            pEntry = *(const U8 *const *)(pDesc + 8) + (U64)i * 0x40;
            pUnit->field_00.field_20 = *(const float *)(pEntry + 0x24);
            pUnit->field_50.field_20 = *(const float *)(pEntry + 0x28);
            pUnit->field_ac = pEntry[0x20];
            pUnit->field_ad = pEntry[0x21];
            pUnit->field_00.field_10[0] = ((const float *)(pEntry + 0x30))[0];
            pUnit->field_00.field_10[1] = ((const float *)(pEntry + 0x30))[1];
            pUnit->field_00.field_10[2] = ((const float *)(pEntry + 0x30))[2];
            pUnit->field_00.field_10[3] = 1.0f;
            sub_0a345b0((U8 *)&FxUnits(pFx)[i]);
        }
    }
}

// @func 0x00a34730
// Sets byte +0x01 of mask 'index', or of all eight masks when 'all' (the index is still checked
// first).  Callers: $script::set-character-wet-mask-state, 0x4a2350, sub_0a345e0.
void sub_0a34730(U8 *pFx, U32 index, bool value, bool all)
{
    FxLock(pFx)->Lock();
    if (index <= 7) {
        if (all) {
            for (int i = 0; i < 8; ++i)
                FxMasks(pFx)[i].field_01 = value;
        } else {
            FxMasks(pFx)[index].field_01 = value;
        }
    }
    FxLock(pFx)->Unlock();
}

// @func 0x00a345e0
// Resets every mask to a full-screen rectangle of 0, resets the wetness probes and sets material
// parameter 0x91592a21 to 0 through set-table-shader-material-values-param (self = that native,
// as in tu_1166.cpp) [V 0xa346f4].
void sub_0a345e0(U8 *pFx)
{
    sub_0a34730(pFx, 0, true, true);
    for (int i = 0; i < 8; ++i)
        FxMasks(pFx)[i].sub_0a38c30();
    for (int i = 0; i < 8; ++i)
        FxMasks(pFx)[i].sub_0a38c80(0.0f);
    FxAt<Unk_0a39a40>(pFx, 0x2830)->sub_0a39bd0();
    Unk_ScriptValue argv[2] = {};
    argv[0].m_u32 = 0x91592a21;
    argv[1].m_float = 0.0f;   // dword 0 [V 0xa34714]
    sub_0bb9f90(2, argv, (const void *)&sub_0bb9f90);
}

// @func 0x00a348e0
// Per-frame update (GameLoopUpdate).  Collects the wetness probes; +0x02 'paused' when the frame
// delta (+0x60) is 0 or the frame-timing float +0xa8 is 0.  Otherwise clears the laser count and
// the per-unit counters, stores the time (frame / 300) at +0x08, and gives the current frame block
// a new snow state (+0x178) [V].
void sub_0a348e0(U8 *pFx)
{
    FxLock(pFx)->Lock();
    FxAt<Unk_0a39a40>(pFx, 0x2830)->sub_0a3a340();
    const U8 *pTiming = (const U8 *)g_1524a70.field_18;
    if (*(const float *)(pTiming + 0x60) == 0.0f) {
        pFx[2] = 1;
    } else {
        float f = *(const float *)(pTiming + 0xa8);
        pFx[2] = (f == 0.0f);
        if (f != 0.0f) {
            *FxAt<U32>(pFx, 0xf980) = 0;
            for (U64 i = 0; i < *FxAt<U32>(pFx, 0xa4); ++i) {
                Unk_FxUnit *pUnit = &FxUnits(pFx)[i];
                pUnit->field_a8 = 0;
                pUnit->field_00.field_28 = 0;
                pUnit->field_50.field_28 = 0;
            }
            *FxAt<float>(pFx, 0x08) = (float)sub_0a74fc0()->m_frame / 300.0f;
            pFx[0x10f70] = 0;
            *FxAt<float>(pFx, 0x2824) = 1.0f;
            *FxAt<U32>(pFx, 0xa0) = *(const U32 *)((const U8 *)g_1524a70.field_18 + 0x30) & 1;
            U8 *pFrame = sub_09b1f00();
            Unk_AllocContext ctx = {0x31};
            *(Unk_FxFrameState **)(pFrame + 0x178) = new (&ctx, 0x10) Unk_FxFrameState;
        }
    }
    FxLock(pFx)->Unlock();
}

// @func 0x00a34ac0
// Pre-render work (PreRenderFxWork): when the materials are loaded (+0x00), the manager enabled
// (+0x01) and 'skip' is clear, runs the periodic fade of the masks that allow it and polls the
// wet-rectangle objects; with the laser debug flag (settings +0x38, byte +0x48) adds five debug
// lasers between the settings points +0x50 and +0x60, offset on a circle of radius 0.1 around
// the segment; then the 'Animate Material Param' tick of tu_1166.cpp.  The frame block
// (sub_09b1f00) is fetched and not used [V 0xa34ad7].
void sub_0a34ac0(U8 *pFx, bool skip)
{
    sub_09b1f00();
    if (!pFx[0] || !pFx[1] || skip)
        return;
    for (int i = 0; i < 8; ++i) {
        if (FxMasks(pFx)[i].sub_0a38de0())
            FxMasks(pFx)[i].sub_0a38cc0();
    }
    for (int i = 0; i < 8; ++i)
        FxWetRects(pFx)[i].sub_0a38630();
    if (pFx[0x48]) {
        const __m128 kUp = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);   // 0x115ed10
        for (I32 i = 0; i != 5; ++i) {
            float angle = (float)i * 3.14159274f / 5.0f;
            __m128 d = _mm_sub_ps(_mm_loadu_ps(FxAt<float>(pFx, 0x60)), _mm_loadu_ps(FxAt<float>(pFx, 0x50)));
            __m128 side = FxNormalize(FxCross(d, kUp));
            float c = _FSin(angle, 1) * 0.1f;
            float s = _FSin(angle, 0) * 0.1f;
            __m128 offset = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(s), kUp), _mm_mul_ps(_mm_set1_ps(c), side));
            float p0[4], p1[4];
            _mm_storeu_ps(p0, _mm_add_ps(offset, _mm_loadu_ps(FxAt<float>(pFx, 0x50))));
            _mm_storeu_ps(p1, _mm_add_ps(offset, _mm_loadu_ps(FxAt<float>(pFx, 0x60))));
            sub_0a34e10(pFx, *FxAt<U32>(pFx, 0x88), p0, pFx + 0x70, p1, pFx + 0x70,
                        *FxAt<float>(pFx, 0x80));
        }
    }
    sub_0a3d870(pFx);
}

// @func 0x00a350c0
// The 'FxWork' render pass (RenderFrameJob): when the current frame block has a snow state,
// creates a graphics context (stored in that state), renders the masks, applies the per-frame
// wet-rectangle updates (sub_0a35270), renders the wet rectangles and the wetness compute pass.
// +0xc0 is reset to 1 in every case.
void sub_0a350c0(U8 *pFx)
{
    U8 *pFrame = sub_09b1f00();
    if (*(Unk_FxFrameState **)(pFrame + 0x178)) {
        Unk_AllocContext ctx = {0x32};
        Unk_GfxContext *pCtx = sub_0b4ab00(0, (void *)"FxWork", 0xffffffffu, *(void **)pFrame, &ctx);
        (*(Unk_FxFrameState **)(pFrame + 0x178))->field_00 = pCtx;
        sub_0b2b930(pCtx, 0);
        sub_0b32ad0(pCtx, "FxWork");
        for (int i = 0; i < 8; ++i)
            FxMasks(pFx)[i].sub_0a38e10(pCtx);
        sub_0a35270(pFx);
        for (int i = 0; i < 8; ++i)
            FxWetRects(pFx)[i].sub_0a386c0(pCtx);
        FxAt<Unk_0a39a40>(pFx, 0x2830)->sub_0a3a030(pCtx);
        sub_0b32ae0(pCtx);
        sub_0b2ba90(pCtx, 0);
        sub_0b2bba0(pCtx, NULL);
    }
    *FxAt<float>(pFx, 0xc0) = 1.0f;
}

// @func 0x00a35270
// Adds a full-screen rectangle (+0xf978, 0.98 at construction) to the wet rectangles of every
// character recorded by sub_0a36310 this frame, empties that list, then for each slot whose clear
// request (+0x18) is set: clears the request and calls sub_0a39810, which sets it again
// (as in the image; whether that is intended is UNRESOLVED).
void sub_0a35270(U8 *pFx)
{
    for (U32 i = 0; i < *FxAt<U32>(pFx, 0xf974); ++i) {
        I32 id = (I32)FxAt<U32>(pFx, 0xf954)[i];
        Unk_0a385b0 *p = &FxWetRects(pFx)[id & 7];
        if (p->field_0c == id && (I32)p->field_16c > 0)
            p->sub_0a39820(*FxAt<float>(pFx, 0xf978));
    }
    *FxAt<U32>(pFx, 0xf974) = 0;
    for (int i = 0; i < 8; ++i) {
        Unk_0a385b0 *p = &FxWetRects(pFx)[i];
        if (p->field_18) {
            p->field_18 = false;
            p->sub_0a39810();
        }
    }
}

// @func 0x00a35dd0
// UpdateWetness (wetfx.cpp) on the probes at +0x2830 under the manager lock; every argument is
// passed through (six callers in the game code, roles UNRESOLVED).
void sub_0a35dd0(U8 *pFx, const void *a, U32 b, const void *c, U32 d, const void *e, U32 f,
                 const void *g, U32 h, const void *i, const void *j, U32 k, const void *l, bool m,
                 bool n, bool o, bool p, bool q)
{
    FxLock(pFx)->Lock();
    UpdateWetness(FxAt<Unk_0a39a40>(pFx, 0x2830), a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p, q);
    FxLock(pFx)->Unlock();
}

static inline void FxPutVertex(Unk_FxLaserVertex *pV, __m128 pos, __m128 color, float u, float v)
{
    pV->field_00[0] = _mm_cvtss_f32(pos);
    pV->field_00[1] = _mm_cvtss_f32(_mm_permute_ps(pos, 0x55));
    pV->field_00[2] = _mm_cvtss_f32(_mm_permute_ps(pos, 0xaa));
    _mm_storeu_ps(pV->field_10, color);
    pV->field_20 = u;
    pV->field_24 = v;
}
static inline void FxPutNormal(Unk_FxLaserVertex *pV, __m128 n)
{
    pV->field_40[0] = _mm_cvtss_f32(n);
    pV->field_40[1] = _mm_cvtss_f32(_mm_permute_ps(n, 0x55));
    pV->field_40[2] = _mm_cvtss_f32(_mm_permute_ps(n, 0xaa));
}

// @func 0x00a368d0
// ComputeLaserVertexStream [N] (no direct caller).  Lays out the vertex ranges of the units used
// this frame (8 beam vertices per use; 4 per enabled cap per use), allocates the stream
// (context 0xc, 0x80-aligned) and writes, per laser, two crossed beam quads and the caps.  Camera
// rows +0x200 / +0x210 / +0x220 give the billboard axes.  Returns the buffer (NULL when nothing
// is drawn) and the vertex count in *pNumVerts.
void *ComputeLaserVertexStream(U8 *pFx, U32 *pNumVerts, const Unk_RenderCamera *pCam)
{
    *pNumVerts = 0;
    if (!*FxAt<U32>(pFx, 0xf980))
        return NULL;
    U32 numUnits = *FxAt<U32>(pFx, 0xa4);
    if (!numUnits)
        return NULL;
    U32 total = 0;
    U32 numUses = 0;
    for (U64 i = 0; i < numUnits; ++i) {
        Unk_FxUnit *pUnit = &FxUnits(pFx)[i];
        U32 uses = (U32)pUnit->field_a8;
        if (uses) {
            pUnit->field_00.field_24 = total;
            numUses += uses;
            pUnit->field_00.field_28 = uses * 8;
            pUnit->field_00.field_2c = total;
            total += uses * 8;
            U32 caps = ((U32)pUnit->field_ac + (U32)pUnit->field_ad) * uses;
            pUnit->field_50.field_24 = total;
            pUnit->field_50.field_28 = caps * 4;
            pUnit->field_50.field_2c = total;
            total += caps * 4;
        }
    }
    if (!numUses)
        return NULL;
    *pNumVerts = total;
    Unk_AllocContext ctx = {0xc};
    Unk_FxLaserVertex *pBuffer = (Unk_FxLaserVertex *)sub_0c812c0((U64)total * 0x50, &ctx, 0x80);
    RECON_ASSERT(pBuffer, "pBuffer", FXMGR_FILE, "ComputeLaserVertexStream", 0x58c);

    if (!*FxAt<U32>(pFx, 0xf980))
        return pBuffer;
    const __m128 kZero = _mm_setzero_ps();
    const __m128 kUp = _mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f);   // 0x115eda0
    __m128 right = FxNormalize(_mm_loadu_ps(pCam->m_200.m));
    __m128 up = FxNormalize(_mm_loadu_ps(pCam->m_210.m));
    // The camera direction is negated twice [V 0xa36a22, 0xa36a42].
    __m128 dir = _mm_sub_ps(kZero, _mm_sub_ps(kZero, _mm_loadu_ps(pCam->m_220.m)));
    __m128 side = FxNormalize(FxCross(dir, kUp));
    __m128 up2 = FxNormalize(FxCross(side, dir));

    for (U32 j = 0; j < *FxAt<U32>(pFx, 0xf980); ++j) {
        Unk_FxLaser *pL = &FxLasers(pFx)[j];
        Unk_FxUnit *pUnit = &FxUnits(pFx)[pL->field_44];
        __m128 tv = _mm_set_ss(*FxAt<float>(pFx, 0x08));
        U32 v = pUnit->field_00.field_2c;
        float size = pUnit->field_00.field_20;
        float capSize = pUnit->field_50.field_20;
        __m128 color = _mm_setr_ps(pUnit->field_00.field_10[0], pUnit->field_00.field_10[1],
                                   pUnit->field_00.field_10[2], pUnit->field_00.field_10[3]);
        __m128 offA, offB;
        if (pL->field_48) {
            __m128 d = _mm_loadu_ps(pL->field_20);
            __m128 n = FxNormalize(_mm_sub_ps(kUp, _mm_mul_ps(d, UnkV_Dot3(d, kUp))));
            offA = _mm_mul_ps(_mm_set1_ps(size), n);
            offB = _mm_mul_ps(_mm_set1_ps(size), FxNormalize(FxCross(d, n)));
        } else {
            offA = _mm_mul_ps(_mm_set1_ps(size), up);
            offB = _mm_mul_ps(_mm_set1_ps(-size), right);
        }

        __m128 p0 = _mm_loadu_ps(pL->field_00);
        __m128 p1 = _mm_loadu_ps(pL->field_10);
        __m128 axis = _mm_sub_ps(p1, p0);
        __m128 nA = FxNormalize(FxCross(axis, offA));
        __m128 nB = FxNormalize(FxCross(nA, axis));
        __m128 w = _mm_set1_ps(pL->field_40);
        __m128 wA = _mm_mul_ps(offA, w);
        Unk_FxLaserVertex *pV = pBuffer;
        FxPutVertex(&pV[v + 0], _mm_sub_ps(p0, wA), color, 0.0f, 0.0f);
        _mm_storeu_ps(pV[v + 0].field_30, tv);
        FxPutNormal(&pV[v + 0], nA);
        FxPutVertex(&pV[v + 1], _mm_sub_ps(p1, wA), color, 0.0f, 1.0f);
        _mm_storeu_ps(pV[v + 1].field_30, tv);
        FxPutNormal(&pV[v + 1], nA);
        FxPutVertex(&pV[v + 2], _mm_add_ps(p1, wA), color, 1.0f, 1.0f);
        _mm_storeu_ps(pV[v + 2].field_30, tv);
        FxPutNormal(&pV[v + 2], nA);
        FxPutVertex(&pV[v + 3], _mm_add_ps(p0, wA), color, 1.0f, 0.0f);
        _mm_storeu_ps(pV[v + 3].field_30, tv);
        FxPutNormal(&pV[v + 3], nA);

        __m128 wB = _mm_mul_ps(offB, w);
        p0 = _mm_loadu_ps(pL->field_00);
        p1 = _mm_loadu_ps(pL->field_10);
        FxPutVertex(&pV[v + 4], _mm_sub_ps(p0, wB), color, 0.0f, 0.0f);
        _mm_storeu_ps(pV[v + 4].field_30, tv);
        FxPutNormal(&pV[v + 4], nB);
        FxPutVertex(&pV[v + 5], _mm_sub_ps(p1, wB), color, 0.0f, 1.0f);
        _mm_storeu_ps(pV[v + 5].field_30, tv);
        FxPutNormal(&pV[v + 5], nB);
        FxPutVertex(&pV[v + 6], _mm_add_ps(wB, p1), color, 1.0f, 1.0f);
        _mm_storeu_ps(pV[v + 6].field_30, tv);
        FxPutNormal(&pV[v + 6], nB);
        FxPutVertex(&pV[v + 7], _mm_add_ps(wB, p0), color, 1.0f, 0.0f);
        _mm_storeu_ps(pV[v + 7].field_30, tv);
        FxPutNormal(&pV[v + 7], nB);
        pUnit->field_00.field_2c = v + 8;

        if (pUnit->field_ad) {
            // Cap at the end point.  ORIGINAL BUG (kept): the +0x30 word of the second vertex is
            // never written; the image writes the first vertex's instead [V 0xa371f4..0xa37223].
            U32 c = pUnit->field_50.field_2c;
            __m128 s = _mm_set1_ps(capSize);
            __m128 a, b;
            if (pL->field_48) {
                a = _mm_mul_ps(_mm_mul_ps(s, offA), _mm_set1_ps(pL->field_40));
                b = _mm_mul_ps(_mm_mul_ps(s, offB), _mm_set1_ps(pL->field_40));
            } else {
                a = _mm_mul_ps(_mm_mul_ps(s, up2), _mm_set1_ps(pL->field_40));
                b = _mm_mul_ps(_mm_mul_ps(s, side), _mm_set1_ps(pL->field_40));
            }
            __m128 e = _mm_loadu_ps(pL->field_10);
            __m128 lo = _mm_sub_ps(e, a);
            __m128 hi = _mm_add_ps(a, e);
            FxPutVertex(&pV[c + 0], _mm_sub_ps(lo, b), color, 0.0f, 0.0f);
            FxPutVertex(&pV[c + 1], _mm_add_ps(b, lo), color, 1.0f, 0.0f);
            _mm_storeu_ps(pV[c + 0].field_30, tv);
            FxPutVertex(&pV[c + 2], _mm_add_ps(b, hi), color, 1.0f, 1.0f);
            _mm_storeu_ps(pV[c + 2].field_30, tv);
            FxPutVertex(&pV[c + 3], _mm_sub_ps(hi, b), color, 0.0f, 1.0f);
            _mm_storeu_ps(pV[c + 3].field_30, tv);
            pUnit->field_50.field_2c = c + 4;
        }
        if (pUnit->field_ac) {
            // Cap at the start point: always camera-facing (field_48 is not tested here) [V].
            __m128 s = _mm_set1_ps(capSize);
            __m128 a = _mm_mul_ps(_mm_mul_ps(s, up2), _mm_set1_ps(pL->field_40));
            __m128 b = _mm_mul_ps(_mm_mul_ps(s, side), _mm_set1_ps(pL->field_40));
            __m128 e = _mm_loadu_ps(pL->field_00);
            U32 c = pUnit->field_50.field_2c;
            __m128 lo = _mm_sub_ps(e, a);
            __m128 hi = _mm_add_ps(e, a);
            FxPutVertex(&pV[c + 0], _mm_sub_ps(lo, b), color, 0.0f, 0.0f);
            _mm_storeu_ps(pV[c + 0].field_30, tv);
            FxPutVertex(&pV[c + 1], _mm_add_ps(b, lo), color, 1.0f, 0.0f);
            _mm_storeu_ps(pV[c + 1].field_30, tv);
            FxPutVertex(&pV[c + 2], _mm_add_ps(b, hi), color, 1.0f, 1.0f);
            _mm_storeu_ps(pV[c + 2].field_30, tv);
            FxPutVertex(&pV[c + 3], _mm_sub_ps(hi, b), color, 0.0f, 1.0f);
            _mm_storeu_ps(pV[c + 3].field_30, tv);
            pUnit->field_50.field_2c = c + 4;
        }
    }
    return pBuffer;
}

// The three functions below inline sub_0a37420 (the 0x70-byte parameter block of tu_1163.cpp,
// filled from g_1a85e50) and evaluate it at t = clock frame / 300.  Block words used here: +0x00
// angle in degrees, +0x30, +0x34 scale, +0x6c.

// @func 0x00a37520
// sub_0a38190 at (pPos, pDir) scaled by +0x34; also returns the rotation (cos, 0, sin, 0) of the
// block's angle and the words +0x30 / +0x6c.  No caller found; the manager argument (rsi) is
// never read [V].
Unk_Vec4 sub_0a37520(U8 *, const Unk_Vec4 *pPos, const Unk_Vec4 *pDir, Unk_Vec4 *pRot, float *pA,
                     float *pB)
{
    alignas(16) U8 params[0x70];
    sub_0a37420(params);
    float t = (float)sub_0a74fc0()->m_frame / 300.0f;
    Unk_Vec4 r = sub_0a38190(pPos, pDir, (const Unk_1163Params *)params, t);
    r.m = _mm_mul_ps(_mm_set1_ps(*FxAt<float>(params, 0x34)), r.m);
    float angle = *FxAt<float>(params, 0x00) * 0.0174532924f;
    float c = _FSin(angle, 1);
    float s = _FSin(angle, 0);
    pRot->m = _mm_setr_ps(c, 0.0f, s, 0.0f);
    *pA = *FxAt<float>(params, 0x30);
    *pB = *FxAt<float>(params, 0x6c);
    return r;
}

// @func 0x00a37710
// sub_0a37f50 at pPos, rotated by (cos, 0, -sin, 0) of the block's angle (component-wise
// product) and scaled by +0x34.  No caller found; rsi never read [V].
Unk_Vec4 sub_0a37710(U8 *, const Unk_Vec4 *pPos)
{
    alignas(16) U8 params[0x70];
    sub_0a37420(params);
    float t = (float)sub_0a74fc0()->m_frame / 300.0f;
    Unk_Vec4 r = sub_0a37f50(pPos, (const Unk_1163Params *)params, t);
    float angle = *FxAt<float>(params, 0x00) * 0.0174532924f;
    float c = _FSin(angle, 1);
    float s = _FSin(angle, 0);
    __m128 rot = _mm_setr_ps(c, 0.0f, -s, 0.0f);
    return Unk_Vec4(_mm_mul_ps(_mm_mul_ps(rot, r.m), _mm_set1_ps(*FxAt<float>(params, 0x34))));
}

// @func 0x00a378e0
// Length of sub_0a38190 at pos with direction (1, 1, 1, 1), under the manager lock (caller
// 0x711420).  The position arrives as a by-value float triple (xmm0 = x, y; xmm1 = z); the w lane
// of the vector built from it holds y in the image [V 0xa37a79..0xa37ac1].
float sub_0a378e0(U8 *pFx, Unk_Float3 pos)
{
    FxLock(pFx)->Lock();
    alignas(16) U8 params[0x70];
    sub_0a37420(params);
    float t = (float)sub_0a74fc0()->m_frame / 300.0f;
    Unk_Vec4 p(_mm_setr_ps(pos.x, pos.y, pos.z, pos.y));
    Unk_Vec4 d(_mm_set1_ps(1.0f));
    Unk_Vec4 r = sub_0a38190(&p, &d, (const Unk_1163Params *)params, t);
    __m128 len = UnkV_SafeSqrt(UnkV_Dot3(r.m, r.m));
    FxLock(pFx)->Unlock();
    return _mm_cvtss_f32(len);
}

// @func 0x00a37d30
// Static initialiser of the TU: constructs g_172e520 and registers its destructor.  Written as a
// function (as in tu_1212.cpp sub_0a75780) because g_172e520 is declared U8[].
void sub_0a37d30(void)
{
    sub_0a33bb0(g_172e520);
    __cxa_atexit((void (*)(void *))sub_0a33dc0, g_172e520, g_1520448);
}
