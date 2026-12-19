// t1ps4/src/game/ai/requests/requests.cpp (TU 265, 0x237fb0..0x2389ca, 32 functions).
// Reconstruction by o55-gai-11.  Path from the assert strings (AiRequest, AiExploreRequest,
// SetRequest).
//
// NPC requests: small records whose first word is a type id (AiRequest, unk/game-ai.h), built by
// the npc-request-* script natives and copied by value into one of the NPC's two request slots:
// the movement slot (Npc +0xf88, vtable 0x1496990, 0x60 bytes of storage aligned to 16) and the
// attack slot (Npc +0xf90, vtable 0x14969a8, 8 bytes aligned to 4).  SetRequest accepts only the
// types of its slot (assert 'Request type/request slot type mismatch: %s' otherwise), cancels the
// slot's state-script action if a request was already stored, and stamps the slot with the frame
// counter g_156a480->+0xa0.  The movement slot also sends event 0xcbda08e8 to its NPC with a
// pointer to the request (the argument, not the slot copy).
//
// Request types (type id, constructor): 0x84511448 hold (0x238030), 0x8d3e4821 AiExploreRequest
// (0x238060), 0x32b6f90c follow a leader (0x2380e0 / 0x238270), 0x2d1b9df6 two vectors
// (0x2383e0), 0xeaa3cd15 action pack (0x2384b0); attack slot: 0xe402cdad, 0x2b19eb7f,
// 0x10bfa774 (0x238850..0x238870).  The 'hold' / 'dont-attack' style labels come from the
// script natives that call the constructors ($script::npc-request-hold etc.) and are [I].
//
// Names with image evidence: AiRequest, AiExploreRequest (constructor __FUNCTION__ strings),
// SetRequest (assert function name), m_settingsId (assert text).  Other names are placeholders.
// The four 1-byte functions (0x2380d0, 0x2383d0, 0x2384a0, 0x238550) have no references; their
// prototypes are UNRESOLVED.
//
// Byte matching (clang 3.8.1): the remaining differences are vmovaps vs vmovups on Unk_Vec4,
// register allocation, the order of the type compares in SetRequest (not decided by the source
// order) and the stack temporaries of the region handle in the follow request.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"         // Process, Unk_ProcessFromHandle, Unk_BoxedValue, sub_0a71ca0
#include "unk/startup.h"         // g_156a480, g_1524a70
#include "unk/level.h"           // sub_07a0120, Unk_LevelHandle
#include "unk/region.h"          // Unk_RegionHandle, Unk_Region, sub_0808290
#include "unk/state-script.h"    // Unk_SsAction, sub_076ec60
#include "unk/ndlib-util.h"      // sub_0becb40
#include "unk/gamelib-script.h"  // sub_0898520, sub_0898540
#include "unk/game-faction.h"    // sub_0062a80
#include "unk/game-object.h"     // Character
#include "unk/simd-vec.h"
#include "unk/ailib.h"           // Unk_AiPostRef, sub_06da7c0, sub_06da760
#include "unk/game-ai.h"         // AiRequest and the request / slot classes

#define REQUESTS_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/requests/requests.cpp"
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Stored request of a slot: the storage at +0x20 rounded up to the request alignment. [V]
static inline AiRequest* Unk_MoveSlotRequest(const Unk_1496990* pSlot)
{
    return (AiRequest*)(((uintptr_t)pSlot->m_storage + 15) & ~(uintptr_t)15);
}
static inline AiRequest* Unk_AttackSlotRequest(const Unk_14969a8* pSlot)
{
    return (AiRequest*)(((uintptr_t)pSlot->m_storage + 3) & ~(uintptr_t)3);
}

// The slots copy a fixed number of bytes whatever the request type (0x60 / 8) [V].
template <size_t N> struct Unk_RequestBytes { U8 m_bytes[N]; };

// Inline post reset (same stores as tu_0702.cpp's Unk_ResetPostRef). [V 0x238449..0x238481]
static inline void Unk_RequestResetPost(Unk_AiPostRef* p)
{
    p->m_00.m_v[0] = 0.0f;
    p->m_00.m_v[1] = 0.0f;
    p->m_00.m_v[2] = 0.0f;
    p->m_00.m_v[3] = 0.0f;
    p->m_10 = 0xffffffff;
    p->m_14 = 0.0f;
    p->m_18 = 0.0f;
    p->m_1c = 0.0f;
    p->m_20 = 0.0f;
    p->m_24 = 0.0f;
    p->m_28 = 0.0f;
    p->m_2c = 0.0f;
    p->m_30 = 0.0f;
    p->m_34 = 0;
    p->m_38 = -1;
    p->m_3a = -1;
    p->m_3c = 0;
}

// Inline region handle code (the same shape as zone.cpp's Unk_ZoneRegionHandle). [V]
static inline void Unk_RequestRegionClear(Unk_RegionHandle& h)
{
    h.m_nameId  = 0;
    h.m_pRegion = NULL;
    sub_0808290((Unk_LevelHandle*)&h.m_pLevel, NULL);
}

// @func 0x00237fb0
AiRequest::AiRequest(StringId32 id)
{
    m_type   = id;
    m_flag04 = false;
    RECON_ASSERT(id != 0, "id != INVALID_STRING_ID", REQUESTS_FILE, "AiRequest", 0x16);
}

// @func 0x00238000
StringId32 AiRequest::sub_0238000() const
{
    return m_type;
}

// @func 0x00238010
bool AiRequest::sub_0238010() const
{
    return m_flag04;
}

// @func 0x00238020
void AiRequest::sub_0238020(bool b)
{
    m_flag04 = b;
}

// @func 0x00238030
// Type 0x84511448: the argument when positive, else 10.0.
Unk_0238030::Unk_0238030(float f)
    : AiRequest(0x84511448)
{
    m_08 = f > 0.0f ? f : 10.0f;
}

// @func 0x00238060
AiExploreRequest::AiExploreRequest(U32 a, U32 b, StringId32 settingsId, bool flag)
    : AiRequest(0x8d3e4821)
{
    m_08         = a;
    m_0c         = b;
    m_settingsId = settingsId;
    m_flag14     = flag;
    RECON_ASSERT(m_settingsId != 0, "m_settingsId != INVALID_STRING_ID", REQUESTS_FILE,
                 "AiExploreRequest", 0x41);
    if (m_flag14)
        m_flag04 = true;
}

// @func 0x002380d0
// UNRESOLVED: no references; prototype unknown (empty body).
void sub_02380d0()
{
}

// @func 0x002380e0 sym=_ZN11Unk_02380e0C2E17Unk_ProcessHandlebjj
// Type 0x32b6f90c: follow the leader h; body as 0x2381d0 after the region handle is cleared.
Unk_02380e0::Unk_02380e0(Unk_ProcessHandle hLeader, bool b, StringId32 settingsId,
                         StringId32 regionId)
    : AiRequest(0x32b6f90c)
{
    Unk_RequestRegionClear(m_region);
    sub_02381d0(hLeader, b, settingsId, regionId);
}

// @func 0x002381d0
// Leader, flags (bits 0 and 1 cleared, bit 3 = b), settings id (0x25a16fb3 when 0) and the region
// named regionId (looked up in the level manager; empty handle when there is none).
void Unk_02380e0::sub_02381d0(Unk_ProcessHandle hLeader, bool b, StringId32 settingsId,
                              StringId32 regionId)
{
    m_pLeaderRec = hLeader.m_pRec;
    m_leaderId   = hLeader.m_id;
    m_hasPos     = 0;
    m_bit1       = 0;
    m_bit3       = b;
    m_settingsId = settingsId ? settingsId : 0x25a16fb3;
    m_0c         = 0;
    Unk_Region* pRegion = (Unk_Region*)sub_07a0120(g_1524a70.field_48, regionId);
    Unk_RegionHandle tmp;   // [V] a stack temporary (name id and region kept in memory over the call)
    tmp.m_nameId  = pRegion ? pRegion->m_nameId : 0;
    tmp.m_pRegion = pRegion;
    sub_0808290((Unk_LevelHandle*)&tmp.m_pLevel, pRegion ? pRegion->m_pLevel : NULL);
    m_region.m_nameId  = tmp.m_nameId;
    m_region.m_pRegion = tmp.m_pRegion;
    m_region.m_pLevel  = tmp.m_pLevel;
    m_region.m_levelId = tmp.m_levelId;
}

// @func 0x00238270 sym=_ZN11Unk_02380e0C2E17Unk_ProcessHandleRK8Unk_Vec4bjj
// Type 0x32b6f90c with a position: settings id 0xd43bade6 when 0, m_pos valid, m_flag04 set.
Unk_02380e0::Unk_02380e0(Unk_ProcessHandle hLeader, const Unk_Vec4& pos, bool b,
                         StringId32 settingsId, StringId32 regionId)
    : AiRequest(0x32b6f90c)
{
    Unk_RequestRegionClear(m_region);
    sub_02381d0(hLeader, b, settingsId ? settingsId : 0xd43bade6, regionId);
    m_hasPos = 1;
    m_pos    = pos;
    m_flag04 = true;
}

// @func 0x00238370
// True when the NPC is not of faction 10 (sub_0062a80) and its vf_740 answers true; otherwise
// flag bit 3.  A NULL NPC gives bit 3.
bool Unk_02380e0::sub_0238370(Character* pNpc) const
{
    if (pNpc != NULL && pNpc->field_178 != sub_0062a80() && pNpc->vf_740())
        return true;
    return m_bit3;
}

// @func 0x002383d0
// UNRESOLVED: no references; prototype unknown (empty body).
void sub_02383d0()
{
}

// @func 0x002383e0
// Type 0x2d1b9df6 (m_flag04 set).
Unk_02383e0::Unk_02383e0(const Unk_Vec4& a, const Unk_Vec4& b)
    : AiRequest(0x2d1b9df6)
{
    m_flag04 = true;
    m_10     = a;
    m_20     = b;
}

// @func 0x00238400
// Squared length (x, y, z) of m_20 greater than FLT_EPSILON (0x34000000).
bool Unk_02383e0::sub_0238400() const
{
    return UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(1.1920928955078125e-07f), UnkV_Dot3P(m_20.m, m_20.m)));   // Q14: swapped-pair add order
}

// @func 0x00238440
// A post at m_10 (sub_06da7c0 with -1, 0.0).
Unk_AiPostRef Unk_02383e0::sub_0238440() const
{
    Unk_AiPostRef post;
    Unk_RequestResetPost(&post);
    sub_06da7c0(&post, &m_10, -1, 0.0f);
    return post;
}

// @func 0x002384a0
// UNRESOLVED: no references; prototype unknown (empty body).
void sub_02384a0()
{
}

// @func 0x002384b0
// Type 0xeaa3cd15: handle of the action pack pAp (m_flag04 set).
Unk_02384b0::Unk_02384b0(const void* pAp)
    : AiRequest(0xeaa3cd15)
{
    sub_0898520(&m_hAp, pAp);
    m_flag04 = true;
}

// @func 0x002384e0
// A post at the action pack (sub_06da760 with -1, 0.0) while the pack still exists, else the
// reset post.
Unk_AiPostRef Unk_02384b0::sub_02384e0() const
{
    Unk_AiPostRef post;
    Unk_RequestResetPost(&post);
    if (sub_0898540((void*)&m_hAp) != NULL)
        sub_06da760(&post, m_hAp, -1, 0.0f);
    return post;
}

// @func 0x00238550
// UNRESOLVED: no references; prototype unknown (empty body).
void sub_0238550()
{
}

// @func 0x00238560
void Unk_1496990::SetRequest(const AiRequest& req)
{
    StringId32 type = req.m_type;
    if (type == 0x84511448 || type == 0x8d3e4821 || type == 0xeaa3cd15 || type == 0x2d1b9df6 ||
        type == 0x32b6f90c) {
        AiRequest* pCur = Unk_MoveSlotRequest(this);
        if (pCur->m_type != 0) {
            Unk_SsAction* pAction = (Unk_SsAction*)m_action;
            if (pAction->m_flags.m_bStarted)
                sub_076ec60(pAction);
            m_94 = false;
            m_08 = 0;
            m_0c = 0;
        }
        *(Unk_RequestBytes<0x60>*)pCur = *(const Unk_RequestBytes<0x60>*)&req;
        m_time = UNK_AT(I32, g_156a480, 0xa0);
        if (!req.m_flag04)
            m_94 = true;

        Process* pOwner = Unk_ProcessFromHandle(m_pOwnerRec, m_ownerId);
        Unk_ProcessHandleRec* pRec = NULL;
        U32 id = 0;
        if (pOwner != NULL) {
            pRec = pOwner->m_pHandle;
            id   = pOwner->field_8c;
        }
        Unk_BoxedValue ret, p0, p1, p2, p3;
        p0.m_type = 9;
        sub_0becb40((void**)&p0.m_value, (void*)&req);
        p1.m_type  = 0;
        p2.m_type  = 0;
        p3.m_type  = 0;
        p1.m_value = 0;
        p2.m_value = 0;
        p3.m_value = 0;
        sub_0a71ca0(&ret, NULL, 0, 0xcbda08e8, pRec, id, &p0, &p1, &p2, &p3);
    } else {
        RECON_ASSERTF(false, "0", REQUESTS_FILE, "SetRequest", 0xf7,
                      "Request type/request slot type mismatch: %s", "");
    }
}

// @func 0x002387b0
const Unk_0238030* sub_02387b0(const void* pSlot)
{
    const AiRequest* p = Unk_MoveSlotRequest((const Unk_1496990*)pSlot);
    const Unk_0238030* pResult = NULL;
    if (p != NULL)
        pResult = p->m_type == 0x84511448 ? (const Unk_0238030*)p : NULL;
    return pResult;
}

// @func 0x002387d0
const Unk_02387d0* sub_02387d0(const void* pSlot)
{
    const AiRequest* p = Unk_MoveSlotRequest((const Unk_1496990*)pSlot);
    const Unk_02387d0* pResult = NULL;
    if (p != NULL)
        pResult = p->m_type == 0x32b6f90c ? (const Unk_02387d0*)p : NULL;
    return pResult;
}

// @func 0x002387f0
const AiExploreRequest* sub_02387f0(const void* pSlot)
{
    const AiRequest* p = Unk_MoveSlotRequest((const Unk_1496990*)pSlot);
    const AiExploreRequest* pResult = NULL;
    if (p != NULL)
        pResult = p->m_type == 0x8d3e4821 ? (const AiExploreRequest*)p : NULL;
    return pResult;
}

// @func 0x00238810
const Unk_02383e0* sub_0238810(const void* pSlot)
{
    const AiRequest* p = Unk_MoveSlotRequest((const Unk_1496990*)pSlot);
    const Unk_02383e0* pResult = NULL;
    if (p != NULL)
        pResult = p->m_type == 0x2d1b9df6 ? (const Unk_02383e0*)p : NULL;
    return pResult;
}

// @func 0x00238830
const Unk_02384b0* sub_0238830(const void* pSlot)
{
    const AiRequest* p = Unk_MoveSlotRequest((const Unk_1496990*)pSlot);
    const Unk_02384b0* pResult = NULL;
    if (p != NULL)
        pResult = p->m_type == 0xeaa3cd15 ? (const Unk_02384b0*)p : NULL;
    return pResult;
}

// @func 0x00238850
Unk_0238850::Unk_0238850()
    : AiRequest(0xe402cdad)
{
}

// @func 0x00238860
Unk_0238860::Unk_0238860()
    : AiRequest(0x2b19eb7f)
{
}

// @func 0x00238870
Unk_0238870::Unk_0238870()
    : AiRequest(0x10bfa774)
{
}

// @func 0x00238880
void Unk_14969a8::SetRequest(const AiRequest& req)
{
    StringId32 type = req.m_type;
    if (type == 0xe402cdad || type == 0x10bfa774 || type == 0x2b19eb7f) {
        AiRequest* pCur = Unk_AttackSlotRequest(this);
        if (pCur->m_type != 0) {
            Unk_SsAction* pAction = (Unk_SsAction*)m_action;
            if (pAction->m_flags.m_bStarted)
                sub_076ec60(pAction);
            m_30 = false;
            m_08 = 0;
            m_0c = 0;
        }
        *(Unk_RequestBytes<8>*)pCur = *(const Unk_RequestBytes<8>*)&req;
        m_time = UNK_AT(I32, g_156a480, 0xa0);
        if (!req.m_flag04)
            m_30 = true;
    } else {
        RECON_ASSERTF(false, "0", REQUESTS_FILE, "SetRequest", 0x11e,
                      "Request type/request slot type mismatch: %s", "");
    }
}

// @func 0x00238970
const Unk_0238850* sub_0238970(const void* pSlot)
{
    const AiRequest* p = Unk_AttackSlotRequest((const Unk_14969a8*)pSlot);
    const Unk_0238850* pResult = NULL;
    if (p != NULL)
        pResult = p->m_type == 0xe402cdad ? (const Unk_0238850*)p : NULL;
    return pResult;
}

// @func 0x00238990
const Unk_0238860* sub_0238990(const void* pSlot)
{
    const AiRequest* p = Unk_AttackSlotRequest((const Unk_14969a8*)pSlot);
    const Unk_0238860* pResult = NULL;
    if (p != NULL)
        pResult = p->m_type == 0x2b19eb7f ? (const Unk_0238860*)p : NULL;
    return pResult;
}

// @func 0x002389b0
const Unk_0238870* sub_02389b0(const void* pSlot)
{
    const AiRequest* p = Unk_AttackSlotRequest((const Unk_14969a8*)pSlot);
    const Unk_0238870* pResult = NULL;
    if (p != NULL)
        pResult = p->m_type == 0x10bfa774 ? (const Unk_0238870*)p : NULL;
    return pResult;
}
