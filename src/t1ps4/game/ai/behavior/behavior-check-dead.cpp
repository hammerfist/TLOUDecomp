// t1ps4/src/game/ai/behavior/behavior-check-dead.cpp (TU 156, 0x1295b0..0x12ac0d, 25 functions;
// 25 reconstructed here).  Reconstruction by o55-gbeh-2 and pending3.  Path from the assert file string in
// DoCheckBody::OnEnter ('startPhase >= 0.f && startPhase <= 1.f'); class and state names from the
// type record "BehaviorCheckDead" (parent "BehaviorFsm") and the state records "MoveToDeadBody"
// and "DoCheckBody".
//
// BehaviorCheckDead (vtable 0x1483790, 0x210 bytes, type id 0x150f4edd): on start, finds a spot
// near the body (sub_00c1a40, within 2 m of the parameter position and 0.5 m in height), the
// check animation (anim id param +0x70) start locator, its distance (+0x140) and facing (+0x150),
// then MoveToDeadBody walks the NPC there (look/aim mode from the parameters) and DoCheckBody
// plays the animation (anim 0x8b9e86e, start phase matching the remaining distance) until the
// action stops running; leaving it early requests anim 0x39513371.
//
// The class is a file-local overlay: the only other user is the caller of the constructor and
// Params (0x2656e0); move it to unk/behavior.h when that TU is reconstructed.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // BoundFrame, Locator, Unk_Binding, UnkQ_*
#include "unk/game-object.h"   // NdLocatableObject, sub_07dcc00
#include "unk/anim-layer.h"    // Unk_AnimActionEx, sub_09dcbd0, sub_09f99e0, ComputePhaseToMatchDistance
#include "unk/nav.h"           // Unk_NavControl
#include "unk/startup.h"       // g_156a488
#include "unk/ndlib-util.h"    // Unk_TypeRecord
#include "unk/game-ai.h"
#include "unk/behavior.h"

#define BEHAVIOR_CHECK_DEAD_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-check-dead.cpp"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const U32 kBehaviorCheckDeadTypeId = 0x150f4edd;

static inline NdLocatableObject* Unk_NpcLocatable(Unk_Npc* pNpc) { return (NdLocatableObject*)(void*)pNpc; }
static inline void* Unk_NpcAnimControl(Unk_Npc* pNpc) { return sub_07dcc00((NdGameObject*)(void*)pNpc); }
static inline float HSum3f(__m128 m) { return _mm_cvtss_f32(UnkV_HSum3(m)); }

// g_156a488 slot 0x50 (role UNRESOLVED; same test as behavior-throw.cpp).
static inline bool Unk_GameInfoSlot50()
{
    typedef bool (*Fn)(Unk_156a488_target*);
    return Unk_VirtualSlot<Fn>(g_156a488, 0x50)(g_156a488);
}

class BehaviorCheckDead : public BehaviorFsm
{
public:
    struct Params   // 0x80 bytes
    {
        U32                m_typeId;   // +0x00 [V][N]
        U32                pad_04[3];
        Unk_Vec4           field_10;   // +0x10 [V] body position [I]
        U32                field_20;   // +0x20 [V] passed to the move (+4) and stored at npc +0x668
        U32                pad_24[3];
        Unk_LookAimStorage m_lookAim;  // +0x30 [V] look/aim mode while moving
        U32                field_70;   // +0x70 [V] check animation id (sub_09f99e0)
        U32                field_74;   // +0x74 [V]
        U32                field_78;   // +0x78 [V]
        U32                pad_7c;

        Params();
    };

    class MoveToDeadBody : public Unk_BehaviorFsmState
    {
    public:
        MoveToDeadBody(const Unk_FsmStateDesc* pDesc) : Unk_BehaviorFsmState(pDesc) {}
        virtual ~MoveToDeadBody();
        virtual void OnEnter();
        virtual void OnExit();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorCheckDead* Self() const { return (BehaviorCheckDead*)m_pSelf; }
    };

    class DoCheckBody : public Unk_BehaviorFsmState
    {
    public:
        DoCheckBody(const Unk_FsmStateDesc* pDesc) : Unk_BehaviorFsmState(pDesc) {}
        virtual ~DoCheckBody();
        virtual void OnEnter();
        virtual void OnExit();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        bool sub_012a5b0(Locator* pApLoc, const Unk_Vec4* pTarget, Locator* pStart);
        BehaviorCheckDead* Self() const { return (BehaviorCheckDead*)m_pSelf; }
    };

    BehaviorCheckDead(const void* pRawParams);
    virtual ~BehaviorCheckDead();
    virtual void vf_48();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);
    bool GoMoveToDeadBody();
    bool GoDoCheckBody();

    Params           m_params;     // +0x0a0 [V]
    Unk_Vec4         field_120;    // +0x120 [V] spot near the body (sub_00c1a40)
    Unk_Vec4         field_130;    // +0x130 [V] walk target
    float            field_140;    // +0x140 [V] start distance of the check animation
    U32              pad_144[3];
    Unk_Vec4         field_150;    // +0x150 [V] facing (conjugated yaw quaternion)
    bool             field_160;    // +0x160 [V] check animation stopped / exit anim requested
    U8               pad_161[0xf];
    Unk_AnimActionEx m_action;     // +0x170 [V]
};   // 0x210 [V]

extern Unk_TypeRecord   g_1578158;   // BehaviorCheckDead type record
extern Unk_FsmStateDesc g_15781e8;   // "MoveToDeadBody"
extern Unk_FsmStateDesc g_1578200;   // "DoCheckBody"

// @func 0x001295b0 sym=_ZN17BehaviorCheckDead6ParamsC2Ev
// Caller sub_02656e0.  The search look/aim mode is assigned through a temporary.
BehaviorCheckDead::Params::Params()
    : m_typeId(kBehaviorCheckDeadTypeId), field_70(0x417b9141), field_74(0x7a081371), field_78(0xc644db8b)
{
    field_20 = 0;
    m_lookAim = Unk_SearchLookAimMode();
}

// @func 0x00129620 sym=_ZN17BehaviorCheckDead11TypeFactoryEPvS0_
// Type factory (the image names it BehaviorCheckDead::$TypeFactory).
void* BehaviorCheckDead::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x210);
    new (pMem) BehaviorCheckDead(pParams);
    return pMem;
}

// @func 0x00129660 sym=_ZN17BehaviorCheckDeadC2EPKv
BehaviorCheckDead::BehaviorCheckDead(const void* pRawParams) : BehaviorFsm(kBehaviorCheckDeadTypeId)
{
    const Params* pParams = BehaviorPunRequired<Params>(pRawParams, m_typeId);
    m_params = *pParams;
}

// @func 0x00129800
// Start: base start; find the spot near the body (fail 0xc67d68ec), reject it when more than
// 2 m away or (with g_156a488 slot 0x50) 0.5 m off in height (fail 0x8ccff127); needs an
// animation id (fail 0xb7d2374a) whose start locator relative to the origin is known (fail
// 0xcea5fc18): its distance -> field_140, its facing -> field_150; then MoveToDeadBody.
void BehaviorCheckDead::vf_50(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_50(pNpc);
    Unk_Vec4* pSpot = &field_120;
    Unk_Vec4* pBody = &m_params.field_10;
    if (!sub_00c1a40(Unk_NpcAsCharacter(pNpc), pSpot, pBody, 0, 2.0f, 0.0f)) {
        sub_010dd90(0xc67d68ec);
        return;
    }
    __m128 d = _mm_sub_ps(pBody->m, pSpot->m);
    if (HSum3f(_mm_mul_ps(d, d)) > 4.0f) {
        sub_010dd90(0x8ccff127);
        return;
    }
    if (Unk_GameInfoSlot50()) {
        __m128 dy = _mm_movehdup_ps(_mm_sub_ps(pSpot->m, pBody->m));
        if (_mm_cvtss_f32(_mm_and_ps(dy, _mm_castsi128_ps(_mm_cvtsi32_si128(0x7fffffff)))) > 0.5f) {
            sub_010dd90(0x8ccff127);
            return;
        }
    }
    if (m_params.field_70 == 0) {
        sub_010dd90(0xb7d2374a);
        return;
    }
    Locator apRef(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    Locator start;
    if (!sub_09dcbd0(Unk_NpcAnimControl(pNpc), m_params.field_70, &apRef, &start, false, 0.0f)) {
        sub_010dd90(0xcea5fc18);
        return;
    }
    __m128 a = apRef.m_pos.m, b = start.m_pos.m;
    __m128 toStart = _mm_sub_ps(b, a);
    __m128 back = _mm_sub_ps(a, b);
    field_140 = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(toStart, toStart)));
    Unk_Vec4 dir(UnkV_NormalizeOr(back, UnkV_Dot3(back, back), _mm_setzero_ps()));
    field_150.m = UnkQ_Conj(sub_0c6e0b0(dir).m);
    field_130.m = _mm_setzero_ps();
    m_fsm.SetupNextState(&g_15781e8, NULL, 0);
}

// @func 0x00129a70
// No callers (inlined elsewhere).
bool BehaviorCheckDead::GoMoveToDeadBody()
{
    return m_fsm.SetupNextState(&g_15781e8, NULL, 0);
}

// @func 0x00129a90
// Stop: the base stop only.
void BehaviorCheckDead::vf_58(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_58(pNpc);
}

// @func 0x00129aa0
// Update: apply a pending state switch, then update the current state.
void BehaviorCheckDead::vf_60(Unk_Npc* pNpc)
{
    m_fsm.sub_0c02960();
    if (Unk_BehaviorFsmState* pState = (Unk_BehaviorFsmState*)(void*)m_fsm.m_pState)
        pState->vf_30();
}

// @func 0x00129ad0
// Vtable slot +0x48: empty.
void BehaviorCheckDead::vf_48()
{
}

// @func 0x00129ae0 sym=_ZN17BehaviorCheckDead14MoveToDeadBody12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorCheckDead::MoveToDeadBody::$StateFactory).
Unk_BehaviorFsmState* BehaviorCheckDead::MoveToDeadBody::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new MoveToDeadBody(pDesc);
}

// @func 0x00129b20 sym=_ZN17BehaviorCheckDead11DoCheckBody12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorCheckDead::DoCheckBody::$StateFactory).
Unk_BehaviorFsmState* BehaviorCheckDead::DoCheckBody::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new DoCheckBody(pDesc);
}

// @func 0x00129b60
// No callers (inlined elsewhere).
bool BehaviorCheckDead::GoDoCheckBody()
{
    return m_fsm.SetupNextState(&g_1578200, NULL, 0);
}

// @func 0x00129b80 sym=_ZN17BehaviorCheckDeadD2Ev
// @func 0x00129bd0 sym=_ZN17BehaviorCheckDeadD0Ev
BehaviorCheckDead::~BehaviorCheckDead()
{
}

// @func 0x00129c20 sym=_ZN17BehaviorCheckDead14MoveToDeadBodyD2Ev
// @func 0x00129c30 sym=_ZN17BehaviorCheckDead14MoveToDeadBodyD0Ev
BehaviorCheckDead::MoveToDeadBody::~MoveToDeadBody()
{
}

// Parent-space helpers of the NPC's frame (bound-frame quaternion sequences).
static inline __m128 ToParentSpace(const Locator* pPs, __m128 posWs)
{
    return UnkQ_InvRotate(pPs->m_rot.m, _mm_sub_ps(posWs, pPs->m_pos.m));
}

// @func 0x00129c40
// Enter: walk to the spot (in parent space) with the parameter's move value, and set the
// parameter look/aim mode (priority 2).
void BehaviorCheckDead::MoveToDeadBody::OnEnter()
{
    BehaviorCheckDead* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    const Locator* pPs = Unk_NpcLocatable(pNpc)->m_boundFrame.GetParentSpace();
    Unk_Vec4 posPs(ToParentSpace(pPs, pSelf->field_120.m));
    Unk_NavMoveParams params;
    params.m_00 = 0.1f;
    params.m_04 = pSelf->m_params.field_20;
    params.m_08 = 0;
    params.m_0c = 1;
    params.m_10 = 0;
    for (int i = 0; i < 5; i++)
        params.m_18[i] = 0;
    sub_0869710(Unk_NpcAsCharacter(pNpc), &posPs, &params);
    sub_08721b0(Unk_NpcAsCharacter(pNpc), 0, 0);
    sub_00ac0f0(Unk_NpcAsCharacter(pNpc), "", 0, "", pSelf->m_params.m_lookAim.Get(), 2, -1.0f);
}

// @func 0x00129d60
void BehaviorCheckDead::MoveToDeadBody::OnExit()
{
}

// @func 0x00129d70
// Update by move state (sub_086b7c0): 0 / 2 moving (fail 0x3e82d92d after 0x79 frames),
// 1 nothing, 3 arrived -> DoCheckBody, 4 fail 0xb840f19e.  While moving and within 10 m of the
// spot, the walk target becomes the spot (or, when the nav grid bit at the spot is set, the
// nearest free point within 2 m).  When the target is reachable in a straight line and within
// the animation distance (XZ), DoCheckBody; otherwise a new target is passed on.
bool BehaviorCheckDead::MoveToDeadBody::vf_30()
{
    BehaviorCheckDead* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    switch (sub_086b7c0(Unk_NpcAsCharacter(pNpc))) {
    case 0:
    case 2: {
        if (sub_086b8b0(Unk_NpcAsCharacter(pNpc)).m_value >= 0x79) {
            pSelf->sub_010dd90(0x3e82d92d);
            break;
        }
        BoundFrame* pFrame = &Unk_NpcLocatable(pNpc)->m_boundFrame;
        Unk_Vec4* pSpot = &pSelf->field_120;
        __m128 d = _mm_sub_ps(pFrame->GetLocatorWs().m_pos.m, pSpot->m);
        bool haveTarget = false;
        if (100.0f > HSum3f(_mm_mul_ps(d, d))) {
            Unk_Npc* pNpc2 = Self()->m_pNpc;
            Unk_Vec4 freePs(_mm_setzero_ps());
            BoundFrame* pFrame2 = &Unk_NpcLocatable(pNpc2)->m_boundFrame;
            Unk_Vec4 spotPs(ToParentSpace(pFrame2->GetParentSpace(), pSpot->m));
            Unk_Vec4 probe = spotPs;
            if (!sub_08681a0(Unk_NpcAsCharacter(pNpc2))->sub_089f900(probe)) {
                pSelf->field_130 = *pSpot;
                haveTarget = true;
            } else if (sub_08681a0(Unk_NpcAsCharacter(pNpc2))->sub_089f9c0(spotPs, &freePs, 2.0f)) {
                const Locator* pPs = pFrame2->GetParentSpace();
                pSelf->field_130.m = _mm_add_ps(UnkQ_Rotate(pPs->m_rot.m, freePs.m), pPs->m_pos.m);
                haveTarget = true;
            }
        }
        Unk_Vec4 navPos = *(const Unk_Vec4*)((const U8*)pNpc + 0x110);   // npc +0x110 [V] position (parent space) [I]
        const Locator* pPs = pFrame->GetParentSpace();
        Unk_Vec4* pTarget = haveTarget ? &pSelf->field_130 : pSpot;
        Unk_Vec4 targetPs(ToParentSpace(pPs, pTarget->m));
        if (sub_08681a0(Unk_NpcAsCharacter(pNpc))->sub_089f670(navPos, targetPs)) {
            __m128 sq = _mm_sub_ps(targetPs.m, navPos.m);
            sq = _mm_mul_ps(sq, sq);
            float xz = _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
            float r = pSelf->field_140;
            if (r * r >= xz) {
                pSelf->m_fsm.SetupNextState(&g_1578200, NULL, 0);
                break;
            }
        }
        if (haveTarget) {
            BehaviorCheckDead* pSelf2 = Self();
            Unk_Npc* pNpc3 = pSelf2->m_pNpc;
            sub_08693d0(Unk_NpcAsCharacter(pNpc3), &targetPs);
            *(U32*)((U8*)pNpc3 + 0x668) = pSelf2->m_params.field_20;   // npc +0x668 [V]
            sub_08721b0(Unk_NpcAsCharacter(pNpc3), 0, 0);
        }
        break;
    }
    case 3:
        pSelf->m_fsm.SetupNextState(&g_1578200, NULL, 0);
        break;
    case 4:
        pSelf->sub_010dd90(0xb840f19e);
        break;
    }
    return true;
}

// @func 0x0012a100 sym=_ZN17BehaviorCheckDead11DoCheckBodyD2Ev
// @func 0x0012a110 sym=_ZN17BehaviorCheckDead11DoCheckBodyD0Ev
BehaviorCheckDead::DoCheckBody::~DoCheckBody()
{
}

// @func 0x0012a120
// Enter: stop moving, look up the check animation (fail 0xd20a8d0b), start it at the phase that
// matches the distance left to the walk target, aligned (sub_012a5b0, fail 0xdcab9dbb) at the
// target facing the NPC's approach direction combined with field_150.
void BehaviorCheckDead::DoCheckBody::OnEnter()
{
    BehaviorCheckDead* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    void* pAnimControl = Unk_NpcAnimControl(pNpc);
    sub_0869fc0(Unk_NpcAsCharacter(pNpc), -1.0f);
    sub_08691d0(Unk_NpcAsCharacter(pNpc), "", 0, "");
    const Unk_9f99e0_Entry* pAnim = sub_09f99e0(Unk_NpcAnimControl(pNpc), pSelf->m_params.field_70);
    if (pAnim == NULL) {
        pSelf->sub_010dd90(0xd20a8d0b);
        return;
    }
    Unk_AnimActionEx* pAction = &pSelf->m_action;
    pAction->Reset();
    __m128 npcPos = Unk_NpcLocatable(pNpc)->m_boundFrame.GetLocatorWs().m_pos.m;
    Unk_Vec4 target = pSelf->field_130;
    __m128 d = _mm_sub_ps(npcPos, target.m);
    float startPhase = ComputePhaseToMatchDistance(pAnim, 0, _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))),
                                                   1.0f, 0.0f, 1.0f);
    RECON_ASSERT(startPhase >= 0.f && startPhase <= 1.f, "startPhase >= 0.f && startPhase <= 1.f",
                 BEHAVIOR_CHECK_DEAD_FILE, "OnEnter", 0x131);
    BehaviorCheckDead* pSelf2 = Self();
    __m128 dir = _mm_sub_ps(target.m, npcPos);
    Unk_Vec4 dirN(UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), _mm_setzero_ps()));
    __m128 yaw = sub_0c6e0b0(dirN).m;
    Locator apLoc(target.m, UnkQ_Mul(yaw, pSelf2->field_150.m));
    Locator startLoc(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    if (!sub_012a5b0(&apLoc, &target, &startLoc)) {
        pSelf->sub_010dd90(0xdcab9dbb);
        return;
    }
    Unk_Binding b1;
    BoundFrame apFrame(apLoc, b1);   // constructed, not used further [V]
    Unk_Binding b2;
    BoundFrame startFrame(startLoc, b2);
    pAction->sub_09c80f0(pAnimControl, 0x8b9e86e, &startFrame, false, false, startPhase, 0.6f, 0.4f, 1, 2, 0);
    pSelf->field_160 = false;
}

// @func 0x0012a4e0
// Exit: undo sub_08691d0 when sub_0869230 holds; if the animation did not finish, request
// anim 0x39513371.
void BehaviorCheckDead::DoCheckBody::OnExit()
{
    BehaviorCheckDead* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    if (sub_0869230(Unk_NpcAsCharacter(pNpc)))
        sub_0869210(Unk_NpcAsCharacter(pNpc), "", 0, "");
    if (!pSelf->field_160) {
        pSelf->m_action.Request(Unk_NpcAnimControl(pNpc), 0x39513371, 0, NULL, -1.0f);
        pSelf->field_160 = true;
    }
}

// @func 0x0012a560
// Update the animation; once it is no longer running (m_1c != 1) the behaviour completes.
bool BehaviorCheckDead::DoCheckBody::vf_30()
{
    BehaviorCheckDead* pSelf = Self();
    pSelf->m_action.Update(Unk_NpcAnimControl(pSelf->m_pNpc));
    if (pSelf->m_action.m_1c != 1) {
        pSelf->field_160 = true;
        pSelf->sub_010dae0();
    }
    return true;
}

extern "C" float _FSin(float, unsigned int);

// @func 0x0012a5b0
// Try the requested orientation, then both signs of successive 15 degree turns.
// The animation probe supplies the other end of the navigation ray. The result
// is the candidate locator itself, not the probe output.
bool BehaviorCheckDead::DoCheckBody::sub_012a5b0(Locator* pApLoc, const Unk_Vec4*, Locator* pStart)
{
    BehaviorCheckDead* self = Self();
    Unk_Npc* npc = self->m_pNpc;
    Locator probe;
    if (!sub_09dcbd0(Unk_NpcAnimControl(npc), self->m_params.field_70, pApLoc, &probe, false, 1.0f))
        return false;
    BoundFrame& frame = Unk_NpcLocatable(npc)->m_boundFrame;
    Unk_Vec4 start(ToParentSpace(frame.GetParentSpace(), pApLoc->m_pos.m));
    auto clear = [&]() {
        Unk_Vec4 end(ToParentSpace(frame.GetParentSpace(), probe.m_pos.m));
        return sub_08681a0(Unk_NpcAsCharacter(npc))->sub_089f670(start, end);
    };
    if (clear()) {
        *pStart = *pApLoc;
        return true;
    }
    for (int step = 1; step <= 8; ++step) {
        float angle = step * 0.261799395f;
        for (int sign = 1; sign >= -1; sign -= 2) {
            float half = angle * (sign * 0.5f);
            float s = _FSin(half, 0);
            __m128 q = _mm_setr_ps(0, s, 0, _FSin(half, 1));
            q = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
            Locator candidate(pApLoc->m_pos.m, UnkQ_Mul(pApLoc->m_rot.m, q));
            if (sub_09dcbd0(Unk_NpcAnimControl(npc), self->m_params.field_70, &candidate, &probe,
                            false, 1.0f) && clear()) {
                *pStart = candidate;
                return true;
            }
        }
    }
    return false;
}

// 0x1578150: a dword zeroed by the static initialiser, not otherwise used here (UNRESOLVED).
struct Unk_1578150 { U32 m_value; Unk_1578150() : m_value(0) {} };
Unk_1578150 g_1578150;

Unk_FsmStateDesc g_15781e8;
Unk_FsmStateDesc g_1578200;

static void RegisterTypes()
{
    StringId32 id = StringToStringId("BehaviorCheckDead", true);
    sub_0beb8e0(&g_1578158, (void*)"BehaviorCheckDead", id, (Unk_TypeCreateFn)BehaviorCheckDead::TypeFactory, 0x210,
                StringToStringId("BehaviorFsm", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1578158, g_1520448);
    sub_00e9700(&g_15781e8, BehaviorCheckDead::MoveToDeadBody::StateFactory, "MoveToDeadBody", 3);
    sub_00e9700(&g_1578200, BehaviorCheckDead::DoCheckBody::StateFactory, "DoCheckBody", 3);
}

// @func 0x0012ab50 sym=_GLOBAL__sub_I_behavior_check_dead.cpp
// Static initialiser: g_1578150, the BehaviorCheckDead type record (parent "BehaviorFsm") and
// the two state records (priority 3).
static struct Unk_Init156 { Unk_Init156() { RegisterTypes(); } } s_init156;
