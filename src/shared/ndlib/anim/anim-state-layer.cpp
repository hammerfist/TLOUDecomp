// shared/src/ndlib/anim/anim-state-layer.cpp (TU 1083, 0x9cc020..0x9ceadc, 53 functions).
// Reconstruction by o55-ndanim-4 (partial: 38 of 53; 46 with o55-ndanim-23).  Path from the assert strings
// ('destStateId != INVALID_STRING_ID' at 0x9ce0a9 passes this file name with function name
// 'RequestTransitionByFinalState').
//
// The state animation layer (type 2, vt_14ead08, 11 slots).  It holds up to four pending
// requests (Unk_AnimStateRequest, +0x60), four finished-request records (+0x420), a list of
// instance tracks (+0x4b8; the first is the current one [I]) and a pool of 0x190-byte state
// instances with a used-bit word (+0x4c8 / +0x4d0).  Declarations in unk/anim-layer.h.
// 0x9cc020 / 0x9cc0e0 are the TU's copies of the static helpers.
//
// Names with image evidence: RequestTransitionByFinalState, SetApRefOnCurrentState,
// UpdateCurrentApReference (__FUNCTION__ of their asserts).  Everything else is a placeholder.
//
// Added by o55-ndanim-23: the reset 0x9ccbc0, Setup 0x9cce80 (slot 5), and 0x9ce820 with the
// 5-slot visitor it builds on the stack for sub_00e8b30 (TU 114) (vt_14ead70: 0x9ce8c0,
// 0x9ce9d0, 0x9ce9e0, 0x9cea00, 0x9cea70).
//
// Constructor, relocation, queued requests and command generation reconstructed by pending5.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/anim-layer.h"
#include "unk/bound-frame.h"
#include "unk/simd-vec.h"     // sub_0cd19b0

#define ANIM_STATE_LAYER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-state-layer.cpp"

// @func 0x009cc020 sym=_ZL11sub_09cc020PcmPKcz
// @func 0x009cc0e0 sym=_ZL11sub_09cc0e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09cc020, sub_09cc0e0)

// IsFinite of a locator: x, y, z of the position (z repeated in lane 3) and all four lanes of
// the rotation have no all-ones exponent (mask 0x7f800000, 0x1156a00).
static inline bool Unk_IsFiniteLocator(const Locator& loc)
{
    const __m128 kExp = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 p = _mm_and_ps(_mm_permute_ps(loc.m_pos.m, 0xa4), kExp);
    if (_mm_movemask_ps(_mm_cmpeq_ps(p, kExp)) != 0)
        return false;
    __m128 r = _mm_and_ps(loc.m_rot.m, kExp);
    return _mm_movemask_ps(_mm_cmpeq_ps(r, kExp)) == 0;
}

// Index of the lowest set bit of `w` in the 64-bit word that holds bit `base`, or ~0 when none
// (blsi + lzcnt, 0x9ce93a).
static inline uint64_t Unk_LowestBit(uint64_t w, uint64_t base)
{
    uint64_t b = w & (0 - w);
    return b ? (base | 63) - _lzcnt_u64(b) : ~(uint64_t)0;
}

// Index of the finished-request record with `id` among the four, or -1.
static inline int32_t Unk_FindDone(const Unk_AnimStateLayer* self, uint32_t id)
{
    for (int32_t i = 0; i < 4; i++)
        if (self->m_done[i].m_id == id)
            return i;
    return -1;
}

// Reset of the tracks, the instance bits and the request bookkeeping shared by 0x9ccbc0 and
// Setup 0x9cce80 (o55-ndanim-23).
static inline void StateLayer_Reset(Unk_AnimStateLayer* pLayer)
{
    for (uint32_t i = 0; i < pLayer->m_numTrackPool; i++)
        pLayer->m_pTrackPool[i].sub_09b72d0();
    pLayer->m_trackUsed[0] = 0;
    pLayer->m_numTracks = 0;
    pLayer->m_used[0] = 0;
    pLayer->m_4dc = 0;
    pLayer->m_4e0 = 0;
    pLayer->m_numRequests = 0;
    pLayer->m_498 = 0;
    pLayer->m_4e8 = 1;
    for (int32_t i = 0; i < 8; i++)
        pLayer->m_508[i] = 0;
}

// @func 0x009ccbc0
// The layer reset on its own (no callers in the image).
void sub_09ccbc0(Unk_AnimStateLayer* pLayer)
{
    StateLayer_Reset(pLayer);
}

// @func 0x009cce80 sym=_ZN18Unk_AnimStateLayer5SetupEjj
// Slot 5: reset, then the base layer's Setup (0x9c6df0, tail call).
void Unk_AnimStateLayer::Setup(uint32_t a, uint32_t b)
{
    StateLayer_Reset(this);
    AnimLayer::Setup(a, b);
}

// @func 0x009ccf60 sym=_ZN18Unk_AnimStateLayer11sub_09ccf60EjjPK21Unk_AnimTreeKeySource
// Slot 10: Setup(a, b) through the vtable (slot 5), then the key source.
void Unk_AnimStateLayer::sub_09ccf60(uint32_t a, uint32_t b, const Unk_AnimTreeKeySource* pSource)
{
    Setup(a, b);
    m_40 = pSource;
}

// @func 0x009ccf80 sym=_ZNK18Unk_AnimStateLayer5vf_20Ev
// Slot 4: a current instance exists.
bool Unk_AnimStateLayer::vf_20() const
{
    return sub_09fbd30(this) != NULL;
}

// @func 0x009ccfa0 sym=_ZNK18Unk_AnimStateLayer11sub_09ccfa0Ev
// Slot 9: flip bit of the current instance.
bool Unk_AnimStateLayer::sub_09ccfa0() const
{
    if (!sub_09fbd70(this))
        return false;
    return sub_09fbd30(this)->m_12c & 1;
}

// @func 0x009ccfd0
// The current state has a transition named `name` (sub_09f6180 on the snapshot's state record).
bool sub_09ccfd0(Unk_AnimStateLayer* pLayer, uint32_t name)
{
    const Unk_AnimStateSnapshot* pSnap = sub_09fbd70(pLayer);
    if (!pSnap)
        return false;
    // INFERRED: the snapshot begins with the copy of the DC state record.
    return sub_09f6180((const Unk_DcAnimState*)pSnap, name, pLayer->m_10, pLayer->m_18);
}

// @func 0x009cd010
// 0x9ccfd0 and, through the current instance, sub_09e39c0 finds something for `id`.
bool sub_09cd010(Unk_AnimStateLayer* pLayer, uint32_t id)
{
    const Unk_AnimStateInstance* pInst = sub_09fbd30(pLayer);
    if (!pInst)
        return false;
    if (!sub_09ccfd0(pLayer, id))
        return false;
    return sub_09e39c0(pInst, id, pLayer->m_4f0) != NULL;
}

// @func 0x009cd080
// The word sub_09e3c20 returns for `id` on the current instance, or 0.
uint32_t sub_09cd080(const Unk_AnimStateLayer* pLayer, uint32_t id)
{
    const Unk_AnimStateInstance* pInst = sub_09fbd30(pLayer);
    uint32_t result = 0;
    if (pInst) {
        const uint32_t* p = sub_09e3c20(pInst, id, pLayer->m_4f0);
        if (p)
            result = *p;
    }
    return result;
}

// @func 0x009cd620
// Pending request by index, or NULL past the count.
Unk_AnimStateRequest* sub_09cd620(Unk_AnimStateLayer* pLayer, int32_t index)
{
    if ((uint32_t)index < pLayer->m_numRequests)
        return &pLayer->m_requests[index];
    return NULL;
}

// @func 0x009cd640
// Request slot with instance id `id` (all four slots, regardless of the count), or NULL.
Unk_AnimStateRequest* sub_09cd640(Unk_AnimStateLayer* pLayer, uint32_t id)
{
    for (int32_t i = 0; i < 4; i++)
        if (pLayer->m_requests[i].m_id == id)
            return &pLayer->m_requests[i];
    return NULL;
}

// @func 0x009cd740
// Passes the key source to every track.
void sub_09cd740(Unk_AnimStateLayer* pLayer)
{
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++)
        pLayer->m_ppTracks[i]->sub_09f1420(pLayer->m_40);
}

// @func 0x009cd680
// Sets the key source, passes it to every track (0x9cd740 inlined) and clears the per-slot
// words of the requests and finished records.
void sub_09cd680(Unk_AnimStateLayer* pLayer, const Unk_AnimTreeKeySource* pSource)
{
    pLayer->m_40 = pSource;
    sub_09cd740(pLayer);
    for (int32_t i = 0; i < 4; i++) {
        pLayer->m_requests[i].m_d8 = 0;
        pLayer->m_done[i].m_08 = 0;
    }
}

// @func 0x009cd790
void sub_09cd790(Unk_AnimStateLayer* pLayer)
{
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++)
        pLayer->m_ppTracks[i]->sub_09f13e0();
}

// @func 0x009cd7e0
void sub_09cd7e0(Unk_AnimStateLayer* pLayer, void* p)
{
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++)
        pLayer->m_ppTracks[i]->sub_09b72b0(p);
}

// @func 0x009cd830 sym=_ZN18Unk_AnimStateLayer5vf_38Ev
// Slot 7: empty.
void Unk_AnimStateLayer::vf_38()
{
}

// @func 0x009cd840
// A request is pending.
bool sub_09cd840(const Unk_AnimStateLayer* pLayer)
{
    return pLayer->m_numRequests != 0;
}

// @func 0x009cd850 sym=_ZNK18Unk_AnimStateLayer11sub_09cd850Ev
// Slot 3: number of instances over all tracks, minus one (0 when none).
uint32_t Unk_AnimStateLayer::sub_09cd850() const
{
    uint32_t n = sub_09fbc70(this);
    return n ? n - 1 : 0;
}

// @func 0x009cd870
// The current state's snapshot flags lack bit 1 (false without a current instance).
bool sub_09cd870(Unk_AnimStateLayer* pLayer)
{
    const Unk_AnimStateSnapshot* pSnap = sub_09fbd70(pLayer);
    if (!pSnap)
        return false;
    return !(pSnap->m_flags & 2);
}

// @func 0x009cd890
// Id of the current state (snapshot +0x08), or 0.
uint32_t sub_09cd890(const Unk_AnimStateLayer* pLayer)
{
    const Unk_AnimStateSnapshot* pSnap = sub_09fbd70(pLayer);
    return pSnap ? pSnap->m_08 : 0;
}

// @func 0x009cd8b0
// Snapshot +0x24 of the current state, or 0.
uint32_t sub_09cd8b0(const Unk_AnimStateLayer* pLayer)
{
    const Unk_AnimStateSnapshot* pSnap = sub_09fbd70(pLayer);
    return pSnap ? pSnap->m_24 : 0;
}

// @func 0x009cd8d0
uint32_t sub_09cd8d0(const Unk_AnimStateLayer* pLayer)
{
    return pLayer->m_4e0;
}

// @func 0x009cdde0
// Status of instance id `instanceId`: from a pending request, else from a finished record,
// else 1 (also for the invalid id 0xffffff).
uint8_t sub_09cdde0(Unk_AnimStateLayer* pLayer, uint32_t instanceId)
{
    uint8_t status = 1;
    if (instanceId != 0xffffff) {
        for (uint32_t i = 0; i < pLayer->m_numRequests; i++)
            if (pLayer->m_requests[i].m_id == instanceId)
                return pLayer->m_requests[i].m_dd;
        int32_t d = Unk_FindDone(pLayer, instanceId);
        if (d >= 0)
            status = pLayer->m_done[d].m_status;
    }
    return status;
}

// @func 0x009cde70
// Used instance whose key is that of the finished record for `instanceId` (const).
const Unk_AnimStateInstance* sub_09cde70(const Unk_AnimStateLayer* pLayer, uint32_t instanceId)
{
    if (instanceId == 0xffffff)
        return NULL;
    int32_t d = Unk_FindDone(pLayer, instanceId);
    if (d < 0)
        return NULL;
    uint32_t key = pLayer->m_done[d].m_key;
    for (uint64_t i = 0; i < pLayer->m_numInstances; i++)
        if (((pLayer->m_used[i >> 6] >> (i & 63)) & 1) && pLayer->m_pInstances[i].m_164 == key)
            return &pLayer->m_pInstances[i];
    return NULL;
}

// @func 0x009cdf30
// Used instance with key `key`, or NULL.
Unk_AnimStateInstance* sub_09cdf30(Unk_AnimStateLayer* pLayer, uint32_t key)
{
    Unk_AnimStateInstance* pResult = NULL;
    for (uint64_t i = 0; (uint32_t)i < pLayer->m_numInstances; i++)
        if (((pLayer->m_used[i >> 6] >> (i & 63)) & 1) && pLayer->m_pInstances[i].m_164 == key)
        {
            pResult = &pLayer->m_pInstances[i];
            break;
        }
    return pResult;
}

// @func 0x009cdfa0
// Non-const variant of 0x9cde70.
Unk_AnimStateInstance* sub_09cdfa0(Unk_AnimStateLayer* pLayer, uint32_t instanceId)
{
    if (instanceId == 0xffffff)
        return NULL;
    int32_t d = Unk_FindDone(pLayer, instanceId);
    if (d < 0)
        return NULL;
    uint32_t key = pLayer->m_done[d].m_key;
    for (uint64_t i = 0; i < pLayer->m_numInstances; i++)
        if (((pLayer->m_used[i >> 6] >> (i & 63)) & 1) && pLayer->m_pInstances[i].m_164 == key)
            return &pLayer->m_pInstances[i];
    return NULL;
}

// @func 0x009ce060
// Asks the current instance (sub_09b6cd0) for the state name leading to `destStateId` and
// requests it through sub_09cd8e0 (fade -1.0); 0xffffff when already there or when none.
uint32_t RequestTransitionByFinalState(Unk_AnimStateLayer* pLayer, uint32_t destStateId, const BoundFrame* pApRef,
                                       void* pArg)
{
    RECON_ASSERT(destStateId != 0, "destStateId != INVALID_STRING_ID", ANIM_STATE_LAYER_FILE,
                 "RequestTransitionByFinalState", 0x257);
    const Unk_AnimStateSnapshot* pSnap = sub_09fbdb0(pLayer);
    if (pSnap && pSnap->m_08 != destStateId) {
        auto pName = sub_09fbd50(pLayer)->sub_09b6cd0(destStateId, pLayer->m_4f0, (Unk_AnimStateResolver*)pArg);
        if (pName)
            return sub_09cd8e0(pLayer, pName->m_name, pApRef, -1.0f);
    }
    return 0xffffff;
}

// @func 0x009ce110
// Removes (sub_09fc5b0) every pending request whose flags meet `mask`, except those with
// status bit 6.  The count is taken once; a removal keeps the index.
void sub_09ce110(Unk_AnimStateLayer* pLayer, uint8_t mask)
{
    int32_t count = (int32_t)pLayer->m_numRequests;
    int32_t i = 0;
    for (; count > 0; count--) {
        if ((pLayer->m_requests[i].m_dc & mask) && !(pLayer->m_requests[i].m_dd & 0x40))
            sub_09fc5b0(pLayer, i);
        else
            i++;
    }
}

// @func 0x009ce190
// Slot 4 of the layer, through the vtable (caller 0x9faf50).
bool sub_09ce190(Unk_AnimStateLayer* pLayer)
{
    return pLayer->vf_20();
}

// @func 0x009ce410
void sub_09ce410(Unk_AnimStateLayer* pLayer, const BoundFrame& frame, bool (*pFilter)(uint32_t))
{
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++)
        pLayer->m_ppTracks[i]->sub_09f14c0(frame, pFilter);
}

// @func 0x009ce470
void sub_09ce470(Unk_AnimStateLayer* pLayer, const Unk_Vec4& posWs, bool (*pFilter)(uint32_t))
{
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++)
        pLayer->m_ppTracks[i]->sub_09f1560(posWs, pFilter);
}

// @func 0x009ce4d0
void sub_09ce4d0(Unk_AnimStateLayer* pLayer, const Locator& from, const Locator& to)
{
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++)
        pLayer->m_ppTracks[i]->sub_09f1860(from, to);
}

// @func 0x009ce530
// The current instance's frame; without one the second BoundFrame constructor's frame
// (sub_0a7b8e0) and false.
bool sub_09ce530(const Unk_AnimStateLayer* pLayer, BoundFrame* pOut)
{
    const Unk_AnimStateInstance* pInst = sub_09fbd30(pLayer);
    if (pInst) {
        *pOut = pInst->sub_09e2d40();
    } else {
        // UNRESOLVED: the image passes a second, zero argument to sub_0a7b8e0 (declared with one).
        alignas(16) uint8_t buf[sizeof(BoundFrame)];
        BoundFrame* pTmp = (BoundFrame*)buf;
        sub_0a7b8e0(pTmp);
        *pOut = *pTmp;
    }
    return pInst != NULL;
}

// @func 0x009ce590
// World locator of the current instance's frame (0x9ce530 inlined).
bool sub_09ce590(const Unk_AnimStateLayer* pLayer, Locator* pOut)
{
    BoundFrame frame;
    bool ok = sub_09ce530(pLayer, &frame);
    *pOut = frame.GetLocatorWs();
    return ok;
}

// @func 0x009ce640
// Sets the current instance's ap reference, asserting that it is finite.
void SetApRefOnCurrentState(Unk_AnimStateLayer* pLayer, const BoundFrame& apReference)
{
    // INFERRED: const_cast because GetLocatorWs is declared non-const (bound-frame.h).
    Locator loc = const_cast<BoundFrame&>(apReference).GetLocatorWs();
    RECON_ASSERT(Unk_IsFiniteLocator(loc), "IsFinite(apReference)", ANIM_STATE_LAYER_FILE,
                 "SetApRefOnCurrentState", 0x34e);
    Unk_AnimStateInstance* pInst = sub_09fbd50(pLayer);
    if (pInst)
        pInst->sub_09e2cc0(apReference);
}

// @func 0x009ce6f0
// As 0x9ce640 without the NULL check on the current instance.
void UpdateCurrentApReference(Unk_AnimStateLayer* pLayer, const BoundFrame& apReference)
{
    Locator loc = const_cast<BoundFrame&>(apReference).GetLocatorWs();
    RECON_ASSERT(Unk_IsFiniteLocator(loc), "IsFinite(apReference)", ANIM_STATE_LAYER_FILE,
                 "UpdateCurrentApReference", 0x35b);
    sub_09fbd50(pLayer)->sub_09e2cc0(apReference);
}

// @func 0x009ce7a0
// The first pending request's ap reference unless its bit 0 of +0xde is set; otherwise the
// current instance's frame (0x9ce530 inlined).
void sub_09ce7a0(const Unk_AnimStateLayer* pLayer, BoundFrame* pOut)
{
    if (pLayer->m_numRequests != 0 && !(pLayer->m_requests[0].m_de & 1)) {
        *pOut = pLayer->m_requests[0].m_params.m_apRef;
        return;
    }
    sub_09ce530(pLayer, pOut);
}

// Visitor of sub_00e8b30 built on the stack by 0x9ce820 (vt_14ead70, 5 slots; o55-ndanim-23):
// the locator of channel m_channelId of each instance (sub_09b6a50), blended linearly
// (position) and by sub_0cd19b0 (rotation).
class Unk_StateLayerChannelVisitor : public Unk_AnimLayerLocatorVisitor
{
public:
    Unk_StateLayerChannelVisitor(uint32_t channelId) : m_found(false), m_missing(false), m_channelId(channelId) {}
    virtual ~Unk_StateLayerChannelVisitor();
    virtual Locator vf_10();
    virtual bool    vf_18(const Unk_AnimStateInstance* pInst, Locator* pOut);
    virtual Locator vf_20(const Locator& a, const Locator& b, float t0, float t1);

    bool     m_found;       // +0x08 [V 0x9cea51] an instance had the channel
    bool     m_missing;     // +0x09 [V 0x9cea57] an instance lacked it
    uint32_t m_channelId;   // +0x0c [V 0x9ce853]
};

// @func 0x009ce820
// Locator of a channel blended over the layer's instances (from pDefault, or the identity);
// *pFound: some instance had it, *pAllFound: every instance did.
Locator sub_09ce820(const Unk_AnimStateLayer* pLayer, uint32_t channelId, bool* pFound, bool* pAllFound,
                    const Locator* pDefault)
{
    Unk_StateLayerChannelVisitor visitor(channelId);
    Locator init;
    if (pDefault) {
        init = *pDefault;
    } else {
        init.m_pos = _mm_setzero_ps();
        init.m_rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    }
    Locator result = sub_00e8b30(&visitor, pLayer, &init);
    if (pFound)
        *pFound = visitor.m_found;
    if (pAllFound)
        *pAllFound = visitor.m_found ? !visitor.m_missing : false;
    return result;
}

// @func 0x009ce8c0 sym=_ZN28Unk_StateLayerChannelVisitorD1Ev
// @func 0x009ce9d0 sym=_ZN28Unk_StateLayerChannelVisitorD0Ev
// Slots 0 / 1: empty destructor; the deleting one tail-calls operator delete.
Unk_StateLayerChannelVisitor::~Unk_StateLayerChannelVisitor()
{
}

// @func 0x009ce8d0
// `pInst` is a used instance of this layer.
bool sub_09ce8d0(const Unk_AnimStateLayer* pLayer, const Unk_AnimStateInstance* pInst)
{
    if (!pInst)
        return false;
    int64_t idx = pInst - pLayer->m_pInstances;
    if (idx >= (int64_t)pLayer->m_numInstances)
        return false;
    uint64_t u = (uint64_t)idx;
    return (pLayer->m_used[u >> 6] >> (u & 63)) & 1;
}

// @func 0x009ce920 sym=_ZN18Unk_AnimStateLayer5vf_40Ev
// Slot 8: releases (sub_09e2d70) every used instance and clears its bit.
void Unk_AnimStateLayer::vf_40()
{
    for (uint64_t i = Unk_LowestBit(m_used[0], 0); i < m_numInstances;) {
        m_pInstances[i].sub_09e2d70();
        uint64_t bit = (uint64_t)1 << (i & 63);
        uint64_t w = m_used[i >> 6];
        m_used[i >> 6] = w & ~bit;
        i = Unk_LowestBit(w & ~(bit | (bit - 1)), i);
    }
}

// @func 0x009ce9e0 sym=_ZN28Unk_StateLayerChannelVisitor5vf_10Ev
// Slot 2: the identity locator (position 0, rotation (0,0,0,1) at 0x1156a30).
Locator Unk_StateLayerChannelVisitor::vf_10()
{
    return Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// @func 0x009cea00 sym=_ZN28Unk_StateLayerChannelVisitor5vf_18EPK21Unk_AnimStateInstanceP7Locator
// Slot 3: the channel's locator on one instance (translation, rotation of the result).
bool Unk_StateLayerChannelVisitor::vf_18(const Unk_AnimStateInstance* pInst, Locator* pOut)
{
    Unk_AnimJointSqt result;
    if (sub_09b6a50(pInst, &m_channelId, 1, &result, false, NULL, false)) {
        *pOut = Locator(result.m_trans.m, result.m_rot.m);
        m_found = true;
        return true;
    }
    m_missing = true;
    return false;
}

// @func 0x009cea70 sym=_ZN28Unk_StateLayerChannelVisitor5vf_20ERK7LocatorS2_ff
// Slot 4: blend by t1 (t0 unused): position a + t1 * (b - a), rotation sub_0cd19b0.
Locator Unk_StateLayerChannelVisitor::vf_20(const Locator& a, const Locator& b, float t0, float t1)
{
    Locator out;
    Unk_Vec4 t(_mm_set1_ps(t1));
    out.m_pos = _mm_add_ps(a.m_pos.m, _mm_mul_ps(t.m, _mm_sub_ps(b.m_pos.m, a.m_pos.m)));
    Unk_Vec4 rotA = a.m_rot;
    Unk_Vec4 rotB = b.m_rot;
    out.m_rot = sub_0cd19b0(rotA, rotB, t);
    return out;
}
#include <string.h>
#include "unk/ndlib-util.h"

using Layer = Unk_AnimStateLayer;
using Request = Unk_AnimStateRequest;
using Track = Unk_AnimStateInstanceTrack;
using Instance = Unk_AnimStateInstance;
struct StateLayerMemory { void* address; };
inline void* operator new(size_t,StateLayerMemory p) { return p.address; }
namespace {
void defaultFade(Unk_AnimFadeParams& fade)
{
    sub_0a7b8e0(&fade.m_apRef);
    fade.m_a0=fade.m_a4=0;
    fade.m_c8=1;
    fade.m_hasApRef=0;
}
void copyFade(Unk_AnimFadeParams& dst,const Unk_AnimFadeParams& src)
{
    dst.m_apRef=src.m_apRef;
    memcpy((char*)&dst+0x60,(const char*)&src+0x60,0x6b);
}
void copyRequest(Request& dst,const Request& src)
{
    copyFade(dst.m_params,src.m_params);
    memcpy(&dst.m_id,&src.m_id,15);
    memcpy(dst.pad_df+1,src.pad_df+1,4);
}
void setTarget(Request& r,uint32_t name) { memcpy(r.pad_df+1,&name,4); }
void stamp(Request& r)
{
    float time=sub_09dc4a0();
    memcpy(&r.pad_d4,&time,4);
    r.m_d8=0;
}
}

// @func 0x009cc200 sym=_ZN18Unk_AnimStateLayerC2EPK13Unk_AnimTableP17Unk_AnimTreeTableP16Unk_AnimCtrlInfoP15Unk_AnimOverlayPK24Unk_AnimStateLayerParams
Layer::Unk_AnimStateLayer(const Unk_AnimTable* table,Unk_AnimTreeTable* tree,Unk_AnimCtrlInfo* info,
                                       Unk_AnimOverlay* overlay,const Unk_AnimStateLayerParams* p)
    : AnimLayer(2,const_cast<Unk_AnimTable*>(table),overlay),m_40(nullptr),m_490(0),
      pad_4e4(0),m_4f0(info)
{
    static_assert(sizeof(Layer)==0x550,"state layer allocation");
    memset(pad_48,0,sizeof(pad_48));
    memset(pad_4f8,0,sizeof(pad_4f8));
    memcpy(pad_4f8,&tree,sizeof(tree));
    ((uint8_t*)this)[0x548]=p->m_36;
    memset(m_requests,0,0x430);
    for (unsigned i=0; i<4; ++i) {
        auto& request=m_requests[i];
        request.m_id=m_done[i].m_id=0xffffff;
        request.m_dd=m_done[i].m_status=1;
        Unk_AnimFadeParams defaults;
        defaultFade(defaults);
        copyFade(request.m_params,defaults);
    }
    m_pTrackPool=new Track[p->m_08];
    m_numTrackPool=p->m_08;
    for (unsigned i=0; i<m_numTrackPool; ++i)
        m_pTrackPool[i].Allocate(p->m_0c,p->m_2e[7] ? (const Unk_AnimTrackInit*)overlay : nullptr);
    m_pInstances=(Instance*)sub_0c810b0(p->m_0c*sizeof(Instance),128);
    m_numInstances=p->m_0c;
    for (unsigned i=0; i<m_numInstances; ++i)
        new (StateLayerMemory{m_pInstances+i}) Instance();
    m_ppTracks=(Track**)sub_0c810b0((8ull*m_numTrackPool+24)&~31ull,16);
    for (unsigned i=0; i<m_numTrackPool; ++i) m_ppTracks[i]=nullptr;
    auto& heap=*(Unk_SnapshotNodeHeap**)pad_48;
    auto& external=*(Unk_SnapshotNodeHeap**)(pad_48+8);
    if (p->m_20) external=(Unk_SnapshotNodeHeap*)p->m_20;
    else if (uint32_t(p->m_10) && (p->m_10>>32)) {
        uint32_t size=p->m_10>>32;
        void* mem=sub_0c810b0(size,16);
        heap=new Unk_SnapshotNodeHeap;
        heap->Init(mem,size,uint32_t(p->m_10),p->m_seed);
    }
    for (unsigned i=0; i<m_numInstances; ++i)
        m_pInstances[i].sub_09b6620(this,const_cast<Unk_AnimTable*>(table),overlay,tree,
            external ? external : heap,*(const uint32_t* const*)&p->m_28,
            *(const uint32_t*)(p->m_2e+2),(const Unk_AnimStateDesc*)info,p->m_2e[6]!=0);
    StateLayer_Reset(this);
}

// @func 0x009ccc90 sym=_ZN18Unk_AnimStateLayer8RelocateElmm
void Layer::Relocate(int64_t delta,uintptr_t lo,uintptr_t hi)
{
    auto relocate=[&](void* slot) {
        uintptr_t v;
        memcpy(&v,slot,8);
        if (v && lo<=v && v<hi) {
            v+=delta;
            memcpy(slot,&v,8);
        }
    };
    relocate(&m_4f0);
    relocate(pad_4f8);
    for (unsigned i=0; i<m_numInstances; ++i) m_pInstances[i].sub_09b68a0(delta,lo,hi);
    relocate(&m_pInstances);
    for (unsigned i=0; i<m_numTrackPool; ++i) m_pTrackPool[i].Relocate(delta,lo,hi);
    relocate(&m_pTrackPool);
    for (unsigned i=0; i<m_numTracks; ++i) relocate(m_ppTracks+i);
    relocate(&m_ppTracks);
    if (auto heap=*(Unk_SnapshotNodeHeap**)pad_48) {
        heap->Relocate(delta,lo,hi);
        relocate(pad_48);
    }
    relocate(pad_48+8);
    AnimLayer::Relocate(delta,lo,hi);
}

// @func 0x009cd0d0
uint32_t sub_09cd0d0(Layer* p,uint32_t name,const Unk_AnimFadeParams* params)
{
    if (!params->m_c9_9)
        for (unsigned i=0; i<p->m_numRequests; ++i)
            if (p->m_requests[i].m_dc!=4) sub_09fc5b0(p,0);
    if (p->m_numRequests>=4) sub_09fc5b0(p,0);
    unsigned index=p->m_numRequests;
    if (params->m_c9_9) {
        // The shipping loop copies in increasing index order.
        for (unsigned i=0; i<p->m_numRequests; ++i) copyRequest(p->m_requests[i+1],p->m_requests[i]);
        index=0;
    }
    ++p->m_numRequests;
    auto& r=p->m_requests[index];
    r.m_id=p->m_490++;
    r.m_dc=4;
    r.m_dd=8;
    stamp(r);
    setTarget(r,name);
    r.m_de=(r.m_de&~1)|!params->m_hasApRef;
    copyFade(r.m_params,*params);
    r.m_params.m_b0[0]=(uintptr_t)sub_09fbd50(p);
    if (r.m_params.m_a8<0) r.m_params.m_a8=r.m_params.m_a4;
    return r.m_id;
}

// @func 0x009cd450
Request sub_09cd450(const Layer* p)
{
    Request out;
    defaultFade(out.m_params);
    out.m_id=0xffffff;
    if (p->m_numRequests) copyRequest(out,p->m_requests[0]);
    return out;
}

// Q14: the helper has one caller (0x9cdb60), so it is expanded there; 0x9cd8e0 spells the same
// body out, as both are full-size functions in the original (637 bytes each) and 0x9ce060
// tail-calls 0x9cd8e0 rather than expanding it.
static uint32_t enqueueState(Layer* p,uint32_t name,const BoundFrame* ref,float fade,uint8_t status)
{
    BoundFrame frame=ref ? BoundFrame(*ref) : BoundFrame();
    if (p->m_numRequests>=4) return 2;
    auto& r=p->m_requests[p->m_numRequests++];
    uint32_t id=p->m_490++;
    r.m_id=id;
    r.m_dc=2;
    setTarget(r,name);
    r.m_dd=status;
    stamp(r);
    Unk_AnimFadeParams defaults;
    defaultFade(defaults);
    copyFade(r.m_params,defaults);
    r.m_params.m_apRef=frame;
    r.m_de=(r.m_de&~1)|!ref;
    r.m_params.m_a0=fade;
    return id;
}

// @func 0x009cd8e0
uint32_t sub_09cd8e0(Layer* p,uint32_t name,const BoundFrame* ref,float fade)
{
    BoundFrame frame=ref ? BoundFrame(*ref) : BoundFrame();
    if (p->m_numRequests>=4) return 2;
    auto& r=p->m_requests[p->m_numRequests++];
    uint32_t id=p->m_490++;
    r.m_id=id;
    r.m_dc=2;
    setTarget(r,name);
    r.m_dd=8;
    stamp(r);
    Unk_AnimFadeParams defaults;
    defaultFade(defaults);
    copyFade(r.m_params,defaults);
    r.m_params.m_apRef=frame;
    r.m_de=(r.m_de&~1)|!ref;
    r.m_params.m_a0=fade;
    return id;
}

// @func 0x009cdb60
uint32_t sub_09cdb60(Layer* p,uint32_t name,const BoundFrame* ref,float fade)
{
    return enqueueState(p,name,ref,fade,0x48);
}

// @func 0x009ce1a0
void sub_09ce1a0(Layer* p,Unk_AnimCmdList* list,uint32_t index,void*,bool blend,
                  void* context,Unk_AnimData* data)
{
    auto mode=sub_09c6e20(p);
    float fade=p->GetCurrentFade();
    auto mix=[&](unsigned slot,float t) {
        auto words=list->m_pWords+list->m_numWords;
        AnimCmdHeader(words,0,9,6);
        words[1]=slot-1;
        words[2]=slot;
        words[3]=slot-1;
        words[4]=1;
        memcpy(words+5,&t,4);
        list->m_numWords+=6;
        if (list->m_maxInstance<slot) list->m_maxInstance=slot;
    };
    unsigned slot=blend;
    for (unsigned i=0; i<p->m_numTracks; ++i) {
        unsigned j=p->m_numTracks-i-1;
        auto track=p->m_ppTracks[j];
        auto& cb=*(Unk_AnimCmdCallback*)p->m_508;
        track->GenerateCommands(list,index,blend,slot,context,fade,mode,cb,j,data);
        if (i) mix(slot,track->sub_09b7790());
        else ++slot;
    }
    if (!blend) return;
    auto hook=[&](unsigned k) {
        if (auto fn=(Unk_AnimLayerCmdHook)p->m_508[3+k])
            fn(list,((Unk_AnimCmdGenInfo*)context)->m_50,0,1,0,1);
        else if (auto extended=(void(*)(Unk_AnimCmdList*,unsigned,unsigned,unsigned,unsigned,unsigned,void*))p->m_508[5+k])
            extended(list,((Unk_AnimCmdGenInfo*)context)->m_50,0,1,0,1,(void*)p->m_508[7]);
    };
    hook(0);
    mix(1,1);
    hook(1);
}
