// shared/src/ndlib/anim/anim-state-layer-step.cpp (TU 1115, 0x9fba90..0x9fe694, 39 functions;
// 31 here).  Reconstruction by o55-ndanim-7.  Path from the assert strings
// ('index < m_changeRequestsPending' in RemoveChangeRequestByIndex passes this file name).
//
// The per-frame side of the state layer (Unk_AnimStateLayer, unk/anim-layer.h): queries over
// its instance tracks (m_ppTracks / m_numTracks; entry 0 holds the current instance), release
// of tracks and instances back to the layer's pools (track pool +0x4a0 with used bits +0x4a8,
// instance pool +0x4c8 with used bits +0x4d0), instance allocation, and walks of every instance
// with a visitor.  The track members called here live in TU 1070 (not reconstructed).
//
// 0x9fcb10 (tail jump to 0x9fd450) and the track allocation 0x9fdab0 added by o55-ndanim-23.
//
// Left out (not reconstructed): RemoveChangeRequestByIndex 0x9fc2b0 (756 bytes),
// TakeTransitions 0x9fc5c0 (1346), 0x9fcb20 (1305), 0x9fd040 (452), 0x9fd210 (434), 0x9fd450
// (1476), 0x9fdcd0 (601), BeginStep 0x9fdf30 (1198).  Too large for these batches.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/anim-layer.h"

// @func 0x009fba90 sym=_ZL11sub_09fba90PcmPKcz
// @func 0x009fbb50 sym=_ZL11sub_09fbb50PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09fba90, sub_09fbb50)

// Current instance: the head of track 0.
static inline const Unk_AnimStateInstance* StateLayer_CurrentInstance(const Unk_AnimStateLayer* pLayer)
{
    if (pLayer->m_numTracks == 0)
        return NULL;
    return pLayer->m_ppTracks[0]->sub_09b7370();
}

static inline Unk_AnimStateInstance* StateLayer_CurrentInstance(Unk_AnimStateLayer* pLayer)
{
    if (pLayer->m_numTracks == 0)
        return NULL;
    return pLayer->m_ppTracks[0]->sub_09b7390();
}

// Instance with this id, searching the newest track first.
static inline Unk_AnimStateInstance* StateLayer_FindInstance(const Unk_AnimStateLayer* pLayer, uint32_t id)
{
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++) {
        Unk_AnimStateInstance* pInst = pLayer->m_ppTracks[pLayer->m_numTracks - 1 - i]->sub_09b7430(id);
        if (pInst)
            return pInst;
    }
    return NULL;
}

// Returns an instance to the pool: index by address (the pool size when not found), the
// instance's own release, then its used bit is cleared.
static inline void StateLayer_ReleaseInstance(Unk_AnimStateLayer* pLayer, Unk_AnimStateInstance* pInst)
{
    uint64_t index = 0;
    for (; (uint32_t)index < pLayer->m_numInstances; index++) {
        if (&pLayer->m_pInstances[(uint32_t)index] == pInst)
            break;
    }
    pInst->sub_09e2d70();
    pLayer->m_used[index >> 6] &= ~(1ull << (index & 63));
}

// @func 0x009fbc70
uint32_t sub_09fbc70(const Unk_AnimStateLayer* pLayer)
{
    uint32_t total = 0;
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++)
        total += pLayer->m_ppTracks[pLayer->m_numTracks - 1 - i]->m_numInstances;
    return total;
}

// @func 0x009fbcb0
Unk_AnimStateInstance* sub_09fbcb0(Unk_AnimStateLayer* pLayer, uint32_t id)
{
    return StateLayer_FindInstance(pLayer, id);
}

// @func 0x009fbd30
const Unk_AnimStateInstance* sub_09fbd30(const Unk_AnimStateLayer* pLayer)
{
    return StateLayer_CurrentInstance(pLayer);
}

// @func 0x009fbd50
Unk_AnimStateInstance* sub_09fbd50(Unk_AnimStateLayer* pLayer)
{
    return StateLayer_CurrentInstance(pLayer);
}

// @func 0x009fbd70
const Unk_AnimStateSnapshot* sub_09fbd70(const Unk_AnimStateLayer* pLayer)
{
    const Unk_AnimStateInstance* pInst = StateLayer_CurrentInstance(pLayer);
    return pInst ? (const Unk_AnimStateSnapshot*)pInst->m_snapshot : NULL;
}

// @func 0x009fbdb0
Unk_AnimStateSnapshot* sub_09fbdb0(Unk_AnimStateLayer* pLayer)
{
    Unk_AnimStateInstance* pInst = StateLayer_CurrentInstance(pLayer);
    return pInst ? (Unk_AnimStateSnapshot*)pInst->m_snapshot : NULL;
}

// @func 0x009fbdf0
const Unk_AnimStateSnapshot* sub_09fbdf0(const Unk_AnimStateLayer* pLayer, uint32_t id)
{
    const Unk_AnimStateInstance* pInst = StateLayer_FindInstance(pLayer, id);
    return pInst ? (const Unk_AnimStateSnapshot*)pInst->m_snapshot : NULL;
}

// @func 0x009fbe80
Unk_AnimStateSnapshot* sub_09fbe80(Unk_AnimStateLayer* pLayer, uint32_t id)
{
    Unk_AnimStateInstance* pInst = StateLayer_FindInstance(pLayer, id);
    return pInst ? (Unk_AnimStateSnapshot*)pInst->m_snapshot : NULL;
}

// Releases every track after the first non-empty one whose sub_09b7760() is 1.0, and every
// empty track.  The track list pointer and count are read once.
static inline void StateLayer_PruneTracks(Unk_AnimStateLayer* pLayer)
{
    uint32_t n = pLayer->m_numTracks;
    Unk_AnimStateInstanceTrack** ppTracks = pLayer->m_ppTracks;
    bool found = false;
    for (; n != 0; n--, ppTracks++) {
        Unk_AnimStateInstanceTrack* pTrack = *ppTracks;
        if (!found && pTrack->m_numInstances != 0) {
            if (pTrack->sub_09b7760() == 1.0f)
                found = true;
        } else {
            sub_09fc040(pLayer, pTrack);
        }
    }
}

// @func 0x009fbf10
void sub_09fbf10(Unk_AnimStateLayer* pLayer)
{
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++)
        pLayer->m_ppTracks[i]->sub_09b74c0(pLayer);
    StateLayer_PruneTracks(pLayer);
}

// @func 0x009fbfc0
void sub_09fbfc0(Unk_AnimStateLayer* pLayer)
{
    StateLayer_PruneTracks(pLayer);
}

// @func 0x009fc040
// Releases a track of the pool: its instances, the track itself, and its used bit.  A track
// not in the pool is ignored.
void sub_09fc040(Unk_AnimStateLayer* pLayer, Unk_AnimStateInstanceTrack* pTrack)
{
    uint64_t index = 0;
    for (; (uint32_t)index < pLayer->m_numTrackPool; index++) {
        if (&pLayer->m_pTrackPool[(uint32_t)index] == pTrack)
            break;
    }
    if ((uint32_t)index >= pLayer->m_numTrackPool)
        return;

    uint32_t numInstances = pTrack->m_numInstances;
    for (uint32_t i = 0; i < numInstances; i++)
        StateLayer_ReleaseInstance(pLayer, pTrack->sub_09b73a0(i));
    pTrack->sub_09b72d0();
    pLayer->m_numTracks--;
    pLayer->m_trackUsed[index >> 6] &= ~(1ull << (index & 63));
}

// @func 0x009fc150
void sub_09fc150(Unk_AnimStateLayer* pLayer, Unk_AnimStateInstance* pInst)
{
    StateLayer_ReleaseInstance(pLayer, pInst);
}

// @func 0x009fc1c0
void sub_09fc1c0(Unk_AnimStateLayer* pLayer)
{
    uint32_t n = pLayer->m_numTracks;
    Unk_AnimStateInstanceTrack** ppTracks = pLayer->m_ppTracks;
    for (; n != 0; n--, ppTracks++)
        (*ppTracks)->sub_09b75f0();
}

// @func 0x009fc200
// Byte +0x174 bit 5 of the current instance (inside the m_174_1 bit-field of the header).
void sub_09fc200(Unk_AnimStateLayer* pLayer)
{
    Unk_AnimStateInstance* pInst = StateLayer_CurrentInstance(pLayer);
    if (pInst && (((const uint8_t*)pInst)[0x174] & 0x20))
        pInst->sub_09e2e90(*(void**)((char*)pLayer->m_4f0 + 0x10));
}

// @func 0x009fc250
void sub_09fc250(Unk_AnimStateLayer* pLayer)
{
    if (pLayer->m_numTracks != 0 && pLayer->m_ppTracks[0])
        pLayer->m_ppTracks[0]->sub_09b72b0(pLayer->m_18);
}

// @func 0x009fc280
void sub_09fc280(Unk_AnimStateLayer* pLayer)
{
    if (pLayer->m_numTracks != 0 && pLayer->m_ppTracks[0])
        pLayer->m_18->sub_09eee10(pLayer->m_ppTracks[0]->m_pOverlay);
}

// @func 0x009fc5b0
void sub_09fc5b0(Unk_AnimStateLayer* pLayer, int32_t index)
{
    RemoveChangeRequestByIndex(pLayer, index, 4, NULL);
}

// File-local views of the two records read by sub_09fd3d0 (no other TU known).  [V 0x9fd3d0]
struct Unk_9fd3d0_A
{
    uint8_t  pad_00[8];
    uint32_t m_08;          // +0x08 compared with the instance's snapshot m_08
    uint8_t  pad_0c[0x5c];
    uint8_t  m_68;          // +0x68 bit 2
};
struct Unk_9fd3d0_B
{
    uint8_t  pad_00[0xa4];
    float    m_a4;          // +0xa4
    float    m_a8;          // +0xa8
    uint8_t  pad_ac[0x1d];
    uint8_t  m_c9;          // +0xc9 bit 5
};

// @func 0x009fcb10
// Starts the state record pRec on the layer: a tail jump to sub_09fd450 with the same three
// arguments (o55-ndanim-23).  UNRESOLVED: whether the pointer sub_09fd450 returns is passed on
// (the jump leaves it in rax; the callers in anim-control.cpp ignore it).
void sub_09fcb10(Unk_AnimStateLayer* pLayer, const Unk_AnimTreeKeyRecord* pRec, const Unk_AnimFadeParams* pParams)
{
    sub_09fd450(pLayer, pRec, pParams);
}

// @func 0x009fd3d0
// No callers found; the first argument is not read.  Types of pA / pB UNRESOLVED.
bool sub_09fd3d0(Unk_AnimStateLayer* pLayer, Unk_AnimStateInstance* pInst, const Unk_9fd3d0_A* pA,
                 const Unk_9fd3d0_B* pB)
{
    if (!pInst)
        return false;
    if (!(pB->m_c9 & 0x20))
        return false;
    if (pA->m_08 != pInst->GetSnapshot()->m_08)
        return false;
    if (pA->m_68 & 4)
        return false;
    if (pInst->sub_09e2e50() != 1.0f)
        return false;
    if (pB->m_a4 != 0.0f)
        return false;
    if (pB->m_a8 != 0.0f)
        return false;
    return true;
}

// @func 0x009fda20
// Takes the lowest free instance of the pool; when the pool is full, pops one from the newest
// non-empty track.
Unk_AnimStateInstance* sub_09fda20(Unk_AnimStateLayer* pLayer)
{
    uint64_t bits = pLayer->m_used[0];
    uint64_t lowestClear = ~bits & (bits + 1);
    uint64_t index = lowestClear ? 63 - __builtin_clzll(lowestClear) : ~0ull;
    if (index < pLayer->m_numInstances) {
        pLayer->m_used[index >> 6] |= 1ull << (index & 63);
        return &pLayer->m_pInstances[index];
    }
    for (int i = pLayer->m_numTracks - 1; i >= 0; i--) {
        if (pLayer->m_ppTracks[i]->m_numInstances != 0)
            return pLayer->m_ppTracks[i]->sub_09b73f0();
    }
    return NULL;
}

// @func 0x009fdab0
// A track for a new state (o55-ndanim-23): the lowest free pool track (its used bit is set), or
// else the oldest active one, m_ppTracks[pool size - 1], whose instances go back to the pool;
// the active count then becomes pool size - 1.
Unk_AnimStateInstanceTrack* sub_09fdab0(Unk_AnimStateLayer* pLayer)
{
    uint64_t w = pLayer->m_trackUsed[0];
    uint64_t freeBit = ~w & (w + 1);
    uint64_t top = 63 - _lzcnt_u64(freeBit);   // lzcnt of 0 is 64: computed before the test [V 0x9fdad6]
    uint64_t index = freeBit ? top : ~(uint64_t)0;
    if (index < pLayer->m_numTrackPool) {
        Unk_AnimStateInstanceTrack* pFree = &pLayer->m_pTrackPool[index];
        pLayer->m_trackUsed[index >> 6] |= 1ull << (index & 63);
        return pFree;
    }

    Unk_AnimStateInstanceTrack* pTrack = pLayer->m_ppTracks[pLayer->m_numTrackPool - 1];
    uint32_t numInstances = pTrack->m_numInstances;
    for (uint32_t i = 0; i < numInstances; i++)
        StateLayer_ReleaseInstance(pLayer, pTrack->sub_09b73a0(i));
    pLayer->m_numTracks = pLayer->m_numTrackPool - 1;
    return pTrack;
}

// @func 0x009fdbf0
Unk_AnimStateInstanceTrack* sub_09fdbf0(Unk_AnimStateLayer* pLayer, const Unk_AnimStateInstance* pInst)
{
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++) {
        Unk_AnimStateInstanceTrack* pTrack = pLayer->m_ppTracks[i];
        if (pTrack->sub_09b79f0(pInst))
            return pTrack;
    }
    return NULL;
}

// @func 0x009fdc60
bool sub_09fdc60(Unk_AnimStateLayer* pLayer, const Unk_AnimStateInstance* pInst)
{
    if (!pInst)
        return false;
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++) {
        if (pLayer->m_ppTracks[i]->sub_09b7380(0) == pInst)
            return true;
    }
    return false;
}

// @func 0x009fe3e0
void sub_09fe3e0(Unk_AnimStateLayer* pLayer, float f)
{
    uint8_t r = 0;
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++)
        r = pLayer->m_ppTracks[i]->sub_09b7660(r != 0, f);
}

// @func 0x009fe440
void sub_09fe440(Unk_AnimStateLayer* pLayer, void* p, float f)
{
    bool first = true;
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++) {
        pLayer->m_ppTracks[i]->sub_09b76c0(first, p, f);
        first = false;
    }
}

// @func 0x009fe4c0
void sub_09fe4c0(Unk_AnimStateLayer* pLayer, Unk_AnimInstanceVisitor pFn, void* pCtx)
{
    if (!pFn)
        return;
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++) {
        if (!pLayer->m_ppTracks[i]->sub_09b7910(pFn, pLayer, pCtx))
            return;
    }
}

// @func 0x009fe530
void sub_09fe530(Unk_AnimStateLayer* pLayer, Unk_AnimInstanceVisitor pFn, void* pCtx)
{
    if (!pFn)
        return;
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++) {
        if (!pLayer->m_ppTracks[pLayer->m_numTracks - 1 - i]->sub_09b77f0(pFn, pLayer, pCtx))
            return;
    }
}

// @func 0x009fe5b0
void sub_09fe5b0(Unk_AnimStateLayer* pLayer, Unk_AnimInstanceVisitor pFn, void* pCtx)
{
    if (!pFn)
        return;
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++) {
        if (!pLayer->m_ppTracks[pLayer->m_numTracks - 1 - i]->sub_09b7880(pFn, pLayer, pCtx))
            return;
    }
}

// @func 0x009fe630
void sub_09fe630(Unk_AnimStateLayer* pLayer, Unk_AnimInstanceVisitor pFn, void* pCtx)
{
    if (!pFn)
        return;
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++) {
        if (!pLayer->m_ppTracks[i]->sub_09b7980(pFn, pLayer, pCtx))
            return;
    }
}
