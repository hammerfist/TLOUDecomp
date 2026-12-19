// Reconstruction of TU 12 (0x1be60..0x1c5a7, 12 functions): the game's music manager.
// Reconstruction by o55-caudio-5.
//
// No source-path string: the TU has no assert and no __FILE__.  It sits between
// common/audio/vox-process.cpp (TU 11) and common/audio/vox-action.cpp (TU 13), so the module map
// gives common/audio (neighbour interpolation, medium); the file name is unknown and stays
// tu_0012.cpp (src/unsorted/AGENTS.md).
//
// The TU holds the one class the game derives from NdMusicManager (gamelib/audio/music.cpp,
// TU 726; layout in unk/sfx-process.h) and its single instance g_1566198 (static initialiser
// 0x1c540, destroyed at exit).  Vtable 0x1474648: slots +0x10/+0x18 (forward to the base),
// +0x50 (per-frame update), the two pure virtuals +0x58 (playlist to play) / +0x60 (level) and a
// new slot +0x68.  The derived members are one level per faction (count from
// g_factionMgr.GetFactionCount(), passed by GameInitInternal 0xd12b..0xd133, capped at 32):
// +0x50 counts, per faction, the NPCs whose target is friendly to the player and adds a value
// to the base's +0x2c for every enemy NPC within a radius of the player; +0x60 sums the base's
// per-id values of the first 16 faction ids weighted by these levels.  Roles INFERRED.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/static-init.h"
#include "unk/sfx-process.h"   // NdMusicManager, Unk_1566198, g_1566198
#include "unk/game-ai.h"       // GetPlayer, sub_00d5900, sub_00d2060, sub_0062b50, sub_00c6a30, sub_0649970, sub_0648fa0
#include "unk/game-object.h"   // Character, NdGameObjectSnapshot, g_1645f10, sub_07ce230, sub_07dc960
#include "unk/bound-frame.h"   // BoundFrame, Locator
#include "unk/script.h"        // sub_0bc4d50
#include "unk/startup.h"       // g_1524a70
#include "unk/simd-vec.h"      // UnkV_Dot3, UnkV_Splat0, UnkV_AllTrue

void operator delete(void* p) noexcept;

// INFERRED: four words written only by this TU's static initialiser (0x1c54d..0x1c56b), before
// g_1566198; no other reference in the image.  Type and roles UNRESOLVED.
// @func 0x0001c540 sym=_GLOBAL__sub_I_tu_0012.cpp
// Static initialiser (compiler-generated from these two definitions): g_1566188, then g_1566198
// with its constructor inlined and its destructor registered with __cxa_atexit.
static Unk_StaticWord g_1566188(0);
static Unk_StaticWord g_156618c(150);
static Unk_StaticWord g_1566190(300);
static Unk_StaticWord g_1566194(300);
Unk_1566198 g_1566198;

// The process's snapshot if it is up to date and an NpcSnapshot (sub_00c6a30), else NULL.
// Inlined in vf_50; same shape as Unk_GetSfxSnapshot (bit test written as in
// demeanor-helper.cpp's Unk_GetNpcSnapshot).  INFERRED helper.
static inline const ProcessSnapshot* Unk_NpcSnapshotOf(const Process* pProc)
{
    if (pProc->field_80 && sub_0a73a90((const ProcessSnapshot*)pProc->field_80)) {
        const U64 index = *(const U32*)((const U8*)sub_00c6a30() + 0x14);
        const ProcessSnapshot* p = (const ProcessSnapshot*)pProc->field_80;
        if (p && (*(const U64*)((const U8*)p->m_pTypeRecord + 0x20 + ((index >> 3) & 0x1ffffff8)) &
                  (1ull << index)))
            return p;
    }
    return NULL;
}

static inline U32 Unk_MusicModuleId()
{
    return *(const U32*)((const U8*)g_1524a70.field_00 + 0x2f8c);
}

// @func 0x0001be60
Unk_1566198::Unk_1566198()
{
}

// @func 0x0001be90 sym=_ZN11Unk_1566198D1Ev
// @func 0x0001bea0 sym=_ZN11Unk_1566198D0Ev
Unk_1566198::~Unk_1566198()
{
}

// @func 0x0001bec0
// NdMusicManager::Initialize, then the faction count (capped at 32) and cleared levels.
// The base returns an error code (0xcf10000...) tested as signed > 0 [V test; jg].
I32 Unk_1566198::sub_001bec0(U32 numValues, I32 numFactions)
{
    const I32 result = (I32)Initialize(numValues);
    if (result > 0)
        return result;
    // Q14: Use a strict comparison so a count equal to the limit selects the limit.
    m_numFactions = numFactions < 32 ? numFactions : 32;
    memset(m_factionLevels, 0, sizeof(m_factionLevels));
    return 0;
}

// @func 0x0001bf20
void Unk_1566198::vf_50()
{
    Unk_Vec4 playerPos;
    Character* pPlayer = GetPlayer(0);
    if (pPlayer)
        playerPos = pPlayer->m_boundFrame.GetLocatorWs().m_pos;
    else
        playerPos = _mm_set1_ps(3.40282347e+38f);   // FLT_MAX x4 (0x108b8d0)

    I32 counts[32] = {0};
    const float radius = sub_072afa0(0xa39d8f5e);
    const float add = sub_072afa0(0x1fab02fa);
    const U8 playerFaction = sub_0062b50(0);

    Unk_ProcessHandle handles[8];
    for (int i = 0; i < 8; i++) {
        handles[i].m_pRec = NULL;
        handles[i].m_id = 0;
    }
    const U32 count = sub_00d2060(sub_00d5900(), handles);
    for (U32 i = 0; i < count; i++) {
        Unk_ProcessHandleRec* pRec = handles[i].m_pRec;
        if (pRec == NULL || handles[i].m_id == 0)
            continue;
        Process* pNpc = pRec->m_pProcess;
        if (pNpc == NULL || pNpc->field_8c != handles[i].m_id)
            continue;
        NdGameObjectSnapshot* pSnap = (NdGameObjectSnapshot*)Unk_NpcSnapshotOf(pNpc);
        if (pSnap == NULL)
            continue;
        // UNRESOLVED: NpcSnapshot byte +0x129 bit 1 (inside NdGameObjectSnapshot's padding).
        if (((const U8*)pSnap)[0x129] & 2)
            continue;

        if (g_1645f10.sub_07ce550(pSnap->field_100, playerFaction)) {
            const Locator loc = pSnap->m_boundFrame.GetLocatorWs();
            const __m128 d = _mm_sub_ps(loc.m_pos.m, playerPos.m);
            __m128 r = _mm_undefined_ps();
            r[0] = radius;
            r = UnkV_Splat0(r);
            if (UnkV_AllTrue(_mm_cmple_ps(UnkV_Dot3(d, d), _mm_mul_ps(r, r))))
                m_2c += add;
        }

        // NpcSnapshot +0x7a0: handle of another process (the NPC's target [I]); resolved without
        // the access hooks.
        const Unk_ProcessHandle& hTarget = *(const Unk_ProcessHandle*)((const U8*)pSnap + 0x7a0);
        if (hTarget.m_pRec == NULL || hTarget.m_id == 0)
            continue;
        Process* pTarget = hTarget.m_pRec->m_pProcess;
        if (pTarget == NULL || pTarget->field_8c != hTarget.m_id)
            continue;
        // UNRESOLVED: the validity result is unused and the snapshot is not tested for NULL before
        // the type test and the faction read (as compiled).
        sub_0a73a90((const ProcessSnapshot*)pTarget->field_80);
        const U64 index = *(const U32*)((const U8*)sub_07dc960() + 0x14);
        const ProcessSnapshot* pTs = (const ProcessSnapshot*)pTarget->field_80;
        if (!(*(const U64*)((const U8*)pTs->m_pTypeRecord + 0x20 + ((index >> 3) & 0x1ffffff8)) &
              (1ull << index)))
            pTs = NULL;
        if (g_1645f10.sub_07ce520(((const NdGameObjectSnapshot*)pTs)->field_100, playerFaction) &&
            pSnap->field_100 < m_numFactions)
            counts[pSnap->field_100]++;
    }

    for (I32 i = 0; i < m_numFactions; i++)
        sub_001c300(i, (float)counts[i]);
}

// @func 0x0001c300
void Unk_1566198::sub_001c300(I32 faction, float value)
{
    // Q14: Keep the initialization flag as a byte in the faction range test.
    const uint8_t initialized = m_initialized != 0;
    if (faction >= 0 && initialized && faction < m_numFactions &&
        m_factionLevels[faction] != value) {
        m_factionLevels[faction] = value;
        m_44 = true;
    }
}

// @func 0x0001c340
void Unk_1566198::vf_10(U32 id)
{
    if (m_initialized)
        NdMusicManager::vf_10(id);
}

// @func 0x0001c350
void Unk_1566198::vf_18(U32 mode)
{
    memset(m_factionLevels, 0, sizeof(m_factionLevels));
    NdMusicManager::vf_18(mode);
}

// @func 0x0001c380
// Playlist to play from the tension state (sub_0649970): the task id of kind 3 (state 2),
// 4 (state 4) or 5 (state 3, *pOut4d set) when its record exists, else the id of kind 6 or 0.
U32 Unk_1566198::vf_58(bool* pOut4c, bool* pOut4d)
{
    *pOut4c = true;
    *pOut4d = false;
    switch (sub_0649970()) {
    case 2: {
        const U32 id = sub_0648fa0(3, NULL);
        if (id && sub_0bc4d50(id, Unk_MusicModuleId(), NULL)) {
            *pOut4c = false;
            *pOut4d = false;
            return id;
        }
        break;
    }
    case 4: {
        const U32 id = sub_0648fa0(4, NULL);
        if (id && sub_0bc4d50(id, Unk_MusicModuleId(), NULL)) {
            *pOut4c = false;
            *pOut4d = false;
            return id;
        }
        break;
    }
    case 3: {
        const U32 id = sub_0648fa0(5, NULL);
        if (id && sub_0bc4d50(id, Unk_MusicModuleId(), NULL)) {
            *pOut4c = false;
            *pOut4d = true;
            return id;
        }
        break;
    }
    }
    const U32 id = sub_0648fa0(6, NULL);
    if (id && sub_0bc4d50(id, Unk_MusicModuleId(), NULL))
        return id;
    return 0;
}

// @func 0x0001c480
float Unk_1566198::vf_60()
{
    const I32 n = m_numFactions <= 16 ? m_numFactions : 16;
    float sum = 0.0f;
    for (I32 i = 0; i < n; i++) {
        U8 faction = (U8)i;
        sum += sub_072afa0(sub_07ce230(&faction)) * m_factionLevels[i];
    }
    return sum;
}

// @func 0x0001c510
// INFERRED: returns vf_58's result (rax passes through; no caller seen).
U32 Unk_1566198::vf_68()
{
    bool a = false;
    bool b = false;
    return vf_58(&a, &b);
}
