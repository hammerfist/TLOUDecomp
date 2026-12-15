// audiospline.cpp
//
// TU 727 (0x72b950..0x72d401, 12 functions).  Reconstruction by o55-caudio-2.
// Original path (assert file string, 0x72bee6):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/audiospline.cpp
//
// AudioSplineManager [N] (constructor __FUNCTION__ and its singleton assert message) keeps up to
// 64 "audio splines": Catmull-Rom splines whose type is 0x0e3532c9, 0x6749641e or 0x642c65b1
// (catmull-rom-manager.cpp adds and removes them).  Each entry holds the spline's bounding
// sphere, the sound id from the spline tag 0x89e96364 and an optional task-graph node
// (tag 0xe1a8c886).  The per-frame update (0x72c560, called by arm.cpp with two positions) moves
// the two positions into the spline's local space, blends them, and when the blend point is
// inside the sphere grown by the sound's range, averages the spline points within that range
// (forward-difference walk, catmull-rom.h GetNextPoint inlined) into a closest point.  A sound
// process is then spawned there, or the playing one is sent event 0xf4e74c83 with the new
// position; out of range, the process is killed.
//
// The sound definition comes from the DC lookup sub_0bc4d50(soundId, module) with the module id
// at +0x2f84 of the game interface object; it holds two half floats (+0xc range, +0x10 blend).
// Roles of the unnamed functions are INFERRED from these accesses.
//
// The 64-entry used-bit set is inlined (find first / next set bit, find first clear bit); it is
// written out with the file-local helpers below.  The process-handle resolution is
// Unk_ProcessFromHandle (unk/process.h).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"        // RECON_ASSERT, RECON_ASSERTF
#include "unk/process.h"       // Process, Unk_ProcessFromHandle, sub_0a7f5c0, sub_0a7f5b0, sub_0a80bb0, sub_0a71ca0
#include "unk/simd-vec.h"      // Unk_Vec4, UnkV_* helpers
#include "unk/bound-frame.h"   // Locator, UnkQ_Rotate, UnkQ_InvRotate
#include "unk/level.h"         // EntitySpawner, Unk_ParamEntry, sub_07a3700/sub_07a3830, g_164a780, sub_0835a10/sub_08359e0
#include "unk/startup.h"       // g_1524a70
#include "unk/script.h"        // sub_0bc4d50
#include "unk/ndlib-util.h"    // sub_0becb40
#include "unk/spline.h"        // Unk_CatmullRom, FdIterator, sub_0784dd0, sub_0785800, sub_0785870
#include "unk/sfx-process.h"   // AudioSplineManager, sub_0703250

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/audiospline.cpp";

// ---------------------------------------------------------------------------
// File-local views (only this TU reads them)
// ---------------------------------------------------------------------------

// Sound parameters reached through the DC definition (+0x08).  Two IEEE half floats.  [V]
struct Unk_AudioSplineSoundParams
{
    U8  pad_00[0x0c];
    I16 m_range;     // +0x0c [V] half float: sound range (m) [I]
    U16 pad_0e;
    I16 m_blend;     // +0x10 [V] half float: blend factor between the two update positions [I]
};
struct Unk_AudioSplineSoundDef
{
    U64                               field_00;
    const Unk_AudioSplineSoundParams* m_pParams;   // +0x08 [V] never tested for NULL
};

// ---------------------------------------------------------------------------
// Inlined helpers (INFERRED shapes)
// ---------------------------------------------------------------------------

// IEEE half to float as inlined here (same rebasing as Unk_BitStream::sub_0bffa20: no special
// case for denormals or NaN).
static inline float Unk_HalfToFloat(I16 h)
{
    const I32 x = h;
    const U32 em = (U32)x & 0x7fff;
    const U32 mag = em ? (em << 13) + 0x38000000u : 0;
    const U32 inf = em > 0x7bff ? 0x7f800000u : 0;
    union { U32 u; float f; } bits;
    bits.u = (((U32)x << 16) & 0x80000000u) | inf | mag;
    return bits.f;
}

static inline const Unk_AudioSplineSoundDef* Unk_LookupSoundDef(StringId32 soundId)
{
    const U32 module = *(const U32*)((const U8*)g_1524a70.field_00 + 0x2f84);
    return (const Unk_AudioSplineSoundDef*)sub_0bc4d50(soundId, module, NULL);
}

// Used-bit set of one 64-bit word.
static inline U64 Unk_FirstSetBit(const U64* pWords)
{
    const U64 w = pWords[0];
    return w ? 63 - _lzcnt_u64(w & (0 - w)) : ~0ull;
}
static inline U64 Unk_NextSetBit(const U64* pWords, U64 i)
{
    const U64 bit = 1ull << i;
    const U64 rest = pWords[i >> 6] & ~((bit - 1) | bit);
    const U64 low = rest & (0 - rest);
    return low ? (i | 63) - _lzcnt_u64(low) : ~0ull;
}
static inline U64 Unk_FirstClearBit(U64 w)
{
    const U64 low = ~w & (w + 1);
    return low ? 63 - _lzcnt_u64(low) : ~0ull;
}

// ---------------------------------------------------------------------------

// Singleton flag (0x162bc40), right after the manager.
bool g_162bc40;

// @func 0x0072b950
AudioSplineManager::AudioSplineManager() : m_usedBits(), m_initialized(false)
{
    if (g_162bc40) {
        RECON_ASSERTF(false, "0", s_file, "AudioSplineManager", 0x5b,
                      "Error; attempt to construct multiple AudioSplineManager singletons!\n");
    } else {
        g_162bc40 = true;
    }
}

// @func 0x0072bf10
AudioSplineManager::~AudioSplineManager()
{
    // The global singleton's storage survives teardown. Keep both flag clears.
    static_cast<volatile AudioSplineManager*>(this)->m_initialized = false;
    g_162bc40 = false;
}

// @func 0x0072bf30
U32 AudioSplineManager::sub_072bf30()
{
    if (m_initialized)
        return 0xcf10000;
    m_usedBits[0] = 0;
    memset(m_entries, 0, sizeof(m_entries));
    m_initialized = true;
    return 0;
}

// @func 0x0072bf80
U32 AudioSplineManager::sub_072bf80()
{
    if (!m_initialized)
        return 0xcf10000;
    m_initialized = false;
    return 0;
}

// @func 0x0072bfa0
// Adds an audio spline (or refreshes it: an entry for the same spline is reused after its
// process is killed).  pSphere is the spline's bounding sphere.
void AudioSplineManager::sub_072bfa0(Unk_CatmullRom* pSpline, const Unk_Vec4* pSphere)
{
    if (!m_initialized || pSpline == NULL)
        return;
    const Unk_CatmullRomData* pData = pSpline->m_pData;
    if (pData == NULL || pData->m_tags == NULL)
        return;
    if (!sub_0785870(pSpline))
        return;
    const U32 type = pData->m_type;
    if (type != 0x0e3532c9 && type != 0x6749641e && type != 0x642c65b1)
        return;

    StringId32 defSound = 0;
    if (pSpline->m_pData == NULL)
        return;
    const Unk_ParamEntry* pTag =
        sub_07a3700(0x89e96364, pSpline->m_pData->m_numTags, pSpline->m_pData->m_tags);
    if (pTag == NULL)
        return;
    const StringId32 soundId = *sub_07a3830(pTag, &defSound);
    if (soundId == 0)
        return;

    I32 index = sub_072c340(pSpline);
    if (index == -1) {
        index = (I32)Unk_FirstClearBit(m_usedBits[0]);
        // Original bug kept: the compare is signed, so a full set (-1) is not rejected and
        // m_entries[-1] is written below.
        if (index > 63)
            return;
    } else {
        Entry& e = m_entries[index];
        if (Unk_ProcessFromHandle(e.m_hProcess, e.m_processId)) {
            sub_0a7f5c0(e.m_hProcess, e.m_processId);
            e.m_hProcess = NULL;
            e.m_processId = 0;
        }
    }

    Entry& e = m_entries[index];
    memset(&e, 0, sizeof(e));
    e.m_sphere = *pSphere;
    const __m128 radius = UnkV_Splat3(pSphere->m);
    e.m_radius = radius;
    e.m_pSpline = pSpline;
    e.m_soundId = soundId;
    e.m_hProcess = NULL;
    e.m_processId = 0;

    StringId32 defNode = 0;
    StringId32 nodeId = 0;
    if (pSpline->m_pData != NULL) {
        const Unk_ParamEntry* pNode =
            sub_07a3700(0xe1a8c886, pSpline->m_pData->m_numTags, pSpline->m_pData->m_tags);
        if (pNode != NULL)
            nodeId = *sub_07a3830(pNode, &defNode);
    }
    e.m_taskNodeId = nodeId;

    const Unk_AudioSplineSoundDef* pDef = Unk_LookupSoundDef(soundId);
    __m128 range = _mm_setzero_ps();
    if (pDef != NULL)
        range = _mm_set1_ps(Unk_HalfToFloat(pDef->m_pParams->m_range));
    range = _mm_max_ps(_mm_min_ps(range, _mm_set1_ps(3.40282347e+38f)), _mm_setzero_ps());
    __m128 r = _mm_add_ps(_mm_add_ps(range, radius), _mm_set1_ps(2.0f));
    e.m_rangeSq = _mm_mul_ps(r, r);

    m_usedBits[(U64)index >> 6] |= 1ull << (index & 63);
}

// @func 0x0072c340
// Index of the entry holding pSpline, or -1.
I32 AudioSplineManager::sub_072c340(const Unk_CatmullRom* pSpline) const
{
    for (U32 i = (U32)Unk_FirstSetBit(m_usedBits); i < kMaxEntries;
         i = (U32)Unk_NextSetBit(m_usedBits, i)) {
        if (m_entries[i].m_pSpline == pSpline)
            return (I32)i;
    }
    return -1;
}

// @func 0x0072c3d0
// Removes pSpline: kills its sound process and clears the entry.
void AudioSplineManager::sub_072c3d0(Unk_CatmullRom* pSpline)
{
    if (!m_initialized)
        return;
    const I32 index = sub_072c340(pSpline);
    if (index == -1)
        return;
    Entry& e = m_entries[index];
    if (Unk_ProcessFromHandle(e.m_hProcess, e.m_processId))
        sub_0a7f5c0(e.m_hProcess, e.m_processId);
    m_usedBits[(U64)(I64)index >> 6] &= ~(1ull << (index & 63));
    memset(&e, 0, sizeof(e));
}

// @func 0x0072c560
// Per-frame update.  pPosA / pPosB: two world positions given by arm.cpp (0x718da0 passes
// +0x1000 and +0xfe0 of its object); the sound blend factor picks the point between them.
// (The database name 'GetNextPoint' came from the inlined catmull-rom.h assert.)
void AudioSplineManager::sub_072c560(const Unk_Vec4* pPosA, const Unk_Vec4* pPosB)
{
    if (!m_initialized)
        return;
    for (U32 i = (U32)Unk_FirstSetBit(m_usedBits); i < kMaxEntries;
         i = (U32)Unk_NextSetBit(m_usedBits, i)) {
        Entry& e = m_entries[i];
        const Unk_AudioSplineSoundDef* pDef = Unk_LookupSoundDef(e.m_soundId);
        if (pDef == NULL || e.m_pSpline == NULL)
            continue;

        const Locator loc = sub_0784dd0(e.m_pSpline);
        bool   inside;
        __m128 closest = _mm_setzero_ps();

        const Unk_CatmullRomData* pData = e.m_pSpline->m_pData;
        const EntitySpawner* pSpawner = pData ? (const EntitySpawner*)pData->field_08 : NULL;
        if (pSpawner != NULL && pSpawner->GetProcess() == NULL) {
            inside = false;
        } else if (!sub_0785800(e.m_pSpline)) {
            inside = false;
        } else if (!sub_072d050(&e)) {
            inside = false;
        } else {
            const __m128 pos = loc.m_pos.m;
            const __m128 rot = loc.m_rot.m;
            const __m128 a = UnkQ_InvRotate(rot, _mm_sub_ps(pPosA->m, pos));
            const __m128 b = UnkQ_InvRotate(rot, _mm_sub_ps(pPosB->m, pos));
            const Unk_AudioSplineSoundParams* pParams = pDef->m_pParams;
            const __m128 falloff =
                _mm_add_ps(_mm_set1_ps(Unk_HalfToFloat(pParams->m_range)), _mm_set1_ps(2.0f));
            __m128 t = _mm_min_ps(_mm_set1_ps(Unk_HalfToFloat(pParams->m_blend)), _mm_set1_ps(1.0f));
            t = _mm_max_ps(t, _mm_setzero_ps());
            closest = _mm_add_ps(a, _mm_mul_ps(t, _mm_sub_ps(b, a)));

            const __m128 d = _mm_sub_ps(closest, e.m_sphere.m);
            inside = UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(d, d), e.m_rangeSq.m));
            __m128 dist;
            if (!inside) {
                dist = _mm_set1_ps(3.40282347e+38f);
            } else {
                // Weighted average of the offsets to the spline points within the falloff.
                FdIterator it(e.m_pSpline);
                __m128 sumW = _mm_setzero_ps();
                __m128 sumV = _mm_setzero_ps();
                while (it.HasNext()) {
                    const __m128 p = it.GetNextPoint().m;
                    const __m128 off = _mm_sub_ps(p, closest);
                    const __m128 len = UnkV_SafeSqrt(UnkV_Dot3(off, off));
                    __m128 w = _mm_mul_ps(UnkV_RecipNR(falloff), len);
                    w = _mm_max_ps(_mm_min_ps(w, _mm_set1_ps(1.0f)), _mm_setzero_ps());
                    w = _mm_sub_ps(_mm_set1_ps(1.0f), w);
                    sumW = _mm_add_ps(sumW, w);
                    sumV = _mm_add_ps(sumV, _mm_mul_ps(off, w));
                }
                if (UnkV_AllTrue(_mm_cmplt_ps(_mm_setzero_ps(), sumW))) {
                    const __m128 off = _mm_mul_ps(sumV, UnkV_RecipNR(sumW));
                    closest = _mm_add_ps(closest, off);
                    dist = UnkV_SafeSqrt(UnkV_Dot3(off, off));
                } else {
                    dist = _mm_set1_ps(3.40282347e+38f);
                    inside = false;
                }
            }
            if (UnkV_AllTrue(_mm_cmplt_ps(falloff, dist)))
                inside = false;
        }

        Process* pProcess = Unk_ProcessFromHandle(e.m_hProcess, e.m_processId);
        if (!inside) {
            if (pProcess != NULL) {
                sub_0a7f5b0(pProcess);
                e.m_hProcess = NULL;
                e.m_processId = 0;
            }
            continue;
        }

        Unk_Vec4 posWs = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, closest), loc.m_pos.m);
        if (pProcess != NULL) {
            Unk_BoxedValue p0, p1, p2, p3, ret;
            p0.m_type = 10;
            sub_0becb40((void**)&p0.m_value, &posWs);
            p1.m_value = 0; p1.m_type = 0;
            p2.m_value = 0; p2.m_type = 0;
            p3.m_value = 0; p3.m_type = 0;
            sub_0a71ca0(&ret, NULL, 0, 0xf4e74c83, pProcess->m_pHandle, pProcess->field_8c,
                        &p0, &p1, &p2, &p3);
        } else {
            alignas(16) U8 info[0x220];   // sound-process spawn info (sfx-process.cpp) [I size]
            sub_0703250(info, e.m_soundId, posWs, 0);
            Process* pNew = sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
            Unk_ProcessHandleRec* pRec = NULL;
            U32 id = 0;
            if (pNew != NULL) {
                pRec = pNew->m_pHandle;
                id = pNew->field_8c;
            }
            e.m_hProcess = pRec;
            e.m_processId = id;
        }
    }
}

// @func 0x0072d050
// True when the entry has no task node, or when the task graph accepts it: through one of the
// spline's 0x3da64e6a tags when it has any, else through the node itself.
bool AudioSplineManager::sub_072d050(const Entry* pEntry) const
{
    if (pEntry->m_taskNodeId == 0)
        return true;
    const Unk_CatmullRomData* pData = pEntry->m_pSpline->m_pData;
    if (pData != NULL) {
        const U32 numTags = (U32)pData->m_numTags;
        if (numTags != 0) {
            const Unk_ParamEntry* pTags = pData->m_tags;
            I32 count = 0;
            for (U64 i = 0; i < numTags; ++i) {
                if (pTags[i].m_key != 0x3da64e6a)
                    continue;
                if (sub_0835a10(g_164a780, pEntry->m_taskNodeId, pTags[i].m_value.sid))
                    return true;
                ++count;
            }
            if (count != 0)
                return false;
        }
    }
    return sub_08359e0(g_164a780, pEntry->m_taskNodeId);
}

// @func 0x0072d100
// Recomputes m_rangeSq of every entry from its sound definition.
void AudioSplineManager::sub_072d100()
{
    if (!m_initialized)
        return;
    for (U32 i = (U32)Unk_FirstSetBit(m_usedBits); i < kMaxEntries;
         i = (U32)Unk_NextSetBit(m_usedBits, i)) {
        Entry& e = m_entries[i];
        const Unk_AudioSplineSoundDef* pDef = Unk_LookupSoundDef(e.m_soundId);
        __m128 range = _mm_setzero_ps();
        if (pDef != NULL)
            range = _mm_set1_ps(Unk_HalfToFloat(pDef->m_pParams->m_range));
        range = _mm_max_ps(_mm_min_ps(range, _mm_set1_ps(3.40282347e+38f)), _mm_setzero_ps());
        __m128 r = _mm_add_ps(_mm_add_ps(range, e.m_radius.m), _mm_set1_ps(2.0f));
        e.m_rangeSq = _mm_mul_ps(r, r);
    }
}

// @func 0x0072d250
// Kills every playing sound process and clears all entries.
void AudioSplineManager::sub_072d250()
{
    if (!m_initialized)
        return;
    for (U32 i = (U32)Unk_FirstSetBit(m_usedBits); i < kMaxEntries;
         i = (U32)Unk_NextSetBit(m_usedBits, i)) {
        Entry& e = m_entries[i];
        if (Unk_ProcessFromHandle(e.m_hProcess, e.m_processId))
            sub_0a7f5c0(e.m_hProcess, e.m_processId);
    }
    m_usedBits[0] = 0;
    memset(m_entries, 0, sizeof(m_entries));
}

// @func 0x0072d3d0 sym=_GLOBAL__sub_I_audiospline.cpp
// (static initialiser: constructs g_162a420 and registers its destructor with __cxa_atexit.)
AudioSplineManager g_162a420;
