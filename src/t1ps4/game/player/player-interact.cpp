// t1ps4/src/game/player/player-interact.cpp (TU 492, 0x4c8010..0x4c98e6, 41 functions).
// Reconstruction by o55-gply-16.  Path from the assert __FILE__ string in End (0x4c8360) and
// UpdateArmIK (unique to this TU).
//
// The player's interact controller (placeholder Unk_14baf48, named after its vtable; 0x1c0
// bytes, factory 0x4c8870, called from player.cpp 0x49db79, which stores it at player +0x11b8),
// derived from the move action controller of gamelib/player/moveactioncontroller.cpp (TU 829;
// MoveActionController in unk/gamelib-player.h).  It keeps the handle of the object being used
// (+0x128) and the frame where the interaction plays (+0x150), and drives an arm IK move action
// (Unk_14baed8, channel 3) that reaches for a joint of the object.  A scripted move towards the
// object (Unk_14bae70, also used by player-door.cpp) and the Player state "Interact" (record
// g_15ea970, priority 6; state object of 0x18 bytes, vtable 0x14bafc8) on the Player state base
// of unk/game-player.h, which drives the controller through player +0x11b8.
//
// Controller vtable 0x14baf48 (14 slots): D1 0x4c89b0, D0 0x4c89d0, 0x7f4b10 (base), relocate
// 0x4c8a00, 0x7f4b30 (base), 0x439ac0 (empty, other TU), 0x4c8a10, 0x4c8ef0, 0x4c9160, 0x4c9200,
// 0x4c9290, 0x4c92e0, 0x4c9310, 0x4c9320.
// Scripted move vtable 0x14bae70 and arm IK action vtable 0x14baed8: see unk/game-player.h.
// State vtable 0x14bafc8: D1 0x4c96c0, D0 0x4c96d0, OnEvent 0x4c96f0, Enter 0x4c9700, Exit
// 0x4c9750, Update 0x4c97b0, Relocate 0xa7d4d0, 0x4c9880, then the Player state base slots.
//
// Names with evidence: Player / Interact (state registration strings), End and UpdateArmIK
// (__FUNCTION__ strings of asserts; 'End' is slot +0x48 of the scripted move, kept as vf_48 to
// override the base), GetArmIk (assert text 'GetArmIk() == NULL').  Other names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"          // Process, Unk_Event, Unk_ProcessFromHandle, StringToStringId, GetProcessDeltaTime
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "unk/game-object.h"      // Character, NdGameObject, Unk_StateRecord, sub_001b9a0, sub_07dbfd0
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_*
#include "unk/anim-layer.h"       // Unk_ArmIkChain, Unk_ArmIkRequest, SolveArmIk, sub_09fad80, ...
#include "unk/gamelib-script.h"   // sub_07dcc00, sub_07e00e0, sub_09f6a80
#include "unk/state-script.h"     // g_1642b90, sub_0777390
#include "unk/msg.h"              // ScopedTempAllocator
#include "unk/nd-interactable.h"  // NdInteractControl, Unk_InteractDef, sub_07ad600
#include "unk/game-ai.h"          // sub_049e590
#include "unk/gamelib-player.h"   // MoveActionController, Unk_14b9260, Unk_14b9008, Unk_14b8d98, Unk_14b8cd8
#include "unk/game-player.h"      // Unk_PlayerStateBase, Unk_ScriptedMoveSlot, Unk_14bae70, Unk_14baed8

void* operator new(size_t size);
void* operator new(size_t size, void* p);

#define PLAYER_INTERACT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-interact.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Z axis of a rotation quaternion: (2(xz + wy), 2(yz - wx), 1 - 2(x^2 + y^2)).  [V 0x4c80d0]
static inline __m128 Unk_QuatAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// DC record looked up by the interact definition's arm IK id (module 0xf5d942ec).  Only the
// fields read here; roles [I].  File-local view.
struct Unk_InteractArmIkDef
{
    U32   m_00;
    U32   m_armId;      // +0x04 [V 0x4c941c] 0x5a329348 selects arm index 1
    float m_x;          // +0x08 [V 0x4c9417] offset in the joint's frame
    float m_y;          // +0x0c [V 0x4c9412] (also copied to w)
    float m_z;          // +0x10 [V 0x4c9426]
    float m_maxPhase;   // +0x14 [V 0x4c9433] anim phase at which the reach stops
};

// Process handle with a clearing constructor (the factory stores {NULL, 0} for both handles
// before the BoundFrame member is constructed [V 0x4c88a0..0x4c88d5]).
struct Unk_InteractHandle
{
    Unk_ProcessHandleRec* m_pRec;
    U32                   m_id;
    U32                   pad_0c;

    Unk_InteractHandle() : m_pRec(NULL), m_id(0) {}
};

class Unk_14baf48 : public MoveActionController
{
public:
    Unk_14baf48() : m_148(0)
    {
        m_1b0 = false;
    }
    virtual ~Unk_14baf48();
    virtual void     vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual bool     vf_30(Process* pObj);   // +0x30 interact with pObj (walking there first when g_15ea968)
    virtual bool     vf_38(Process* pObj);   // +0x38 start the interaction animation
    virtual void     vf_40();                // +0x40 stop
    virtual Process* vf_48();                // +0x48 the object
    virtual void     vf_50();                // +0x50 update
    virtual bool     vf_58();                // +0x58 busy
    virtual void     vf_60();                // +0x60 (empty)
    virtual bool     vf_68();                // +0x68 true

    // The arm IK action of channel 3 while it is running ('GetArmIk() == NULL' [N assert]);
    // inlined, no out-of-line copy.  INFERRED shape.
    Unk_14baed8* GetArmIk()
    {
        Unk_14baed8* pIk = static_cast<Unk_14baed8*>(sub_07f4f20(3, false));
        if (pIk != NULL && pIk->m_id == 1 && !pIk->m_100)
            return pIk;
        return NULL;
    }
    void UpdateArmIK();

    Unk_InteractHandle m_hObj;  // +0x128 [V 0x4c8f35]
    Unk_InteractHandle m_138;   // +0x138 [V 0x4c88b5] cleared by the factory only
    U64               m_148;    // +0x148 [V 0x4c88ca] cleared by the factory only
    BoundFrame        m_150;    // +0x150 [V 0x4c8da7] where the interaction plays [I]
    bool              m_1b0;    // +0x1b0 [V 0x4c95f4] arm IK started
    U8                pad_1b1[0xf];   // sizeof 0x1c0 [V 0x4c8876]
};

class Unk_PlayerInteract : public Unk_PlayerStateBase
{
public:
    virtual ~Unk_PlayerInteract();
    virtual void OnEvent(Unk_Event* pEvent);   // +0x10
    virtual void Enter();                      // +0x18
    virtual void Exit();                       // +0x20
    virtual void Update();                     // +0x28
    virtual void vf_38();                      // +0x38
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

static inline Unk_14baf48* Unk_InteractCtrl(Process* pPlayer)
{
    return UNK_AT(Unk_14baf48*, pPlayer, 0x11b8);   // [V player.cpp 0x49db7e]
}

bool g_15ea968;
Unk_StateRecord g_15ea970;

// @func 0x004c8010
// Scripted move towards pObj: target = `target`, its rotation replaced by the halfway slerp
// between it and the yaw facing from the player to the target (the player's forward axis when
// they coincide in XZ).
Unk_14bae70::Unk_14bae70(Character* pPlayer, const Locator& target, Process* pObj)
{
    m_hObj.m_pRec = NULL;
    m_hObj.m_id = 0;
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pObj != NULL) {
        pRec = pObj->m_pHandle;
        id = pObj->field_8c;
    }
    m_hObj.m_pRec = pRec;
    m_hObj.m_id = id;
    m_target = target;
    const __m128 pos = target.m_pos.m;
    const __m128 d =
        _mm_blend_ps(_mm_sub_ps(pos, pPlayer->m_boundFrame.GetLocatorWs().m_pos.m), _mm_setzero_ps(), 0xa);
    const __m128 fwd = Unk_QuatAxisZ(pPlayer->m_boundFrame.GetLocatorWs().m_rot.m);
    const Unk_Vec4 dir(UnkV_NormalizeOr(d, UnkV_Dot3(d, d), fwd));
    const Unk_Vec4 yaw = sub_0c6e0b0(dir);
    m_target.m_rot = sub_0cd19b0(yaw, Unk_Vec4(target.m_rot), Unk_Vec4(_mm_set1_ps(0.5f)));
    m_40 = false;
    m_41 = false;
    m_42 = true;
}

// @func 0x004c81f0
void Unk_14bae70::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
}

// @func 0x004c8200
Locator Unk_14bae70::vf_18()
{
    return m_target;
}

// @func 0x004c8220
void Unk_14bae70::vf_40(Character* pPlayer)
{
    m_40 = false;
    m_41 = false;
}

// @func 0x004c8230
// Arrived when the player is within 0.25 of the target in XZ.  With m_42, a pushed stick 0 while
// m_41 is set finishes at once (and sets m_40 when not arrived yet); a released stick sets m_41.
bool Unk_14bae70::vf_20(Character* pPlayer)
{
    const __m128 pos = m_target.m_pos.m;
    const __m128 d =
        _mm_blend_ps(_mm_sub_ps(pos, pPlayer->m_boundFrame.GetLocatorWs().m_pos.m), _mm_setzero_ps(), 0xa);
    pPlayer->m_boundFrame.GetLocatorWs();   // second call, result unused [V 0x4c8283]
    const bool arrived =
        UnkV_AllTrue(_mm_cmple_ps(UnkV_SafeSqrt(UnkV_Dot3(d, d)), _mm_set1_ps(0.25f)));
    if (m_42) {
        if (sub_07be490(&UNK_AT(Unk_PlayerJoypad, pPlayer, 0x1cb0), 0) > 0.0f) {
            if (!arrived && m_41 && m_42)
                m_40 = true;
            if (m_41)
                return true;
        } else if (m_42) {
            m_41 = true;
        }
    }
    return arrived;
}

// @func 0x004c8360
// End [N]: when the object is alive and m_40 is clear, and the interact controller accepts it
// (slot +0x38), the object's interact control is used (0x7ad600) and the player's slot +0xb08
// runs; otherwise sub_04b1590.
void Unk_14bae70::vf_48(Character* pPlayer)
{
    Process* pObj = Unk_ProcessFromHandle(m_hObj.m_pRec, m_hObj.m_id);
    if (pObj != NULL && !m_40 && Unk_InteractCtrl(pPlayer)->vf_38(pObj)) {
        NdInteractControl* pInteractCtrl = UNK_VCALL(NdInteractControl*, pObj, 0x1e8)(pObj);
        RECON_ASSERT(pInteractCtrl, "pInteractCtrl", PLAYER_INTERACT_FILE, "End", 0x66);
        sub_07ad600(pInteractCtrl, pObj, pPlayer, false);
        UNK_VCALL(void, pPlayer, 0xb08)(pPlayer);
        return;
    }
    sub_04b1590(pPlayer);
}

// @func 0x004c8490
// Arm IK action: chain on the player's arm (index 1 when armId is 0x5a329348), reaching for joint
// animId of pObj moved by *pOffset; fade rate 5/s; stopped at once without a joint.
Unk_14baed8::Unk_14baed8(Character* pPlayer, Process* pObj, U32 animId, U32 armId, const Unk_Vec4* pOffset)
    : m_80(1.0f), m_d0(0)
{
    // INFERRED: the original stores these base fields before m_chain is constructed (a base
    // class constructor); written here in the body.
    m_state = 0;
    m_id = -1;
    m_flags = 0;
    m_pOwner = NULL;
    if (pObj != NULL) {
        m_hObj.m_pRec = pObj->m_pHandle;
        m_hObj.m_id = pObj->field_8c;
    } else {
        m_hObj.m_pRec = NULL;
        m_hObj.m_id = 0;
    }
    m_animId = animId;
    m_offset = *pOffset;
    m_104f = 5.0f;
    m_chain.Init(pPlayer, armId == 0x5a329348, false, true);
    m_100 = animId == 0;
}

// @func 0x004c85a0
void Unk_14baed8::vf_10(void* pOwner)
{
}

// @func 0x004c85b0
void Unk_14baed8::vf_18(void* pOwner)
{
}

// @func 0x004c85c0
void Unk_14baed8::sub_04c85c0()
{
    if (m_d0++ == 0)
        sub_0a17d80(&m_chain);
}

// @func 0x004c85e0
void Unk_14baed8::sub_04c85e0()
{
    if (--m_d0 == 0)
        sub_0a180d0(&m_chain, true);
}

// @func 0x004c8600
void Unk_14baed8::sub_07f4930(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_MoveAction::sub_07f4930(delta, lo, hi);
    Unk_JointChainBase* pChain = &m_chain;
    pChain->vf_18(delta, lo, hi);
}

// @func 0x004c8640
// Update: once stopped (m_100), fade m_80 to 0 at m_104f per second and complete (state 3, flag 1)
// below 0.01.  Otherwise solve the arm IK towards the object's joint m_animId moved by m_offset,
// with m_80 as the blend.
void Unk_14baed8::vf_40(void* pOwner)
{
    if (m_100) {
        const float rate = m_104f;
        float step = GetProcessDeltaTime() * rate;
        step = step > 0.0f ? step : 0.0f;
        const float diff = 0.0f - m_80;
        float d;
        if (0.0f > diff) {
            const float lo = -step;
            d = diff > lo ? diff : lo;
        } else {
            d = diff < step ? diff : step;
        }
        m_80 = m_80 + d;
        if (0.01f > m_80) {
            m_state = kMoveActionComplete;
            m_flags |= 1;
            return;
        }
    }
    Process* pObj = Unk_ProcessFromHandle(m_hObj.m_pRec, m_hObj.m_id);
    if (pObj == NULL)
        return;
    void* pJoints = sub_09f88d0(sub_07dcc00(pObj));
    const Locator* pLoc = sub_09f6a80(pJoints, sub_07e00e0(pObj, m_animId));
    const __m128 target = _mm_add_ps(UnkQ_Rotate(pLoc->m_rot.m, m_offset.m), pLoc->m_pos.m);
    ScopedTempAllocator alloc("", 0, "");
    sub_04c85c0();
    m_ik.m_pChain = &m_chain;
    m_ik.m_target = Unk_Vec4(target);
    m_ik.m_blend = m_80;
    SolveArmIk(&m_ik);
    sub_04c85e0();
}

// @func 0x004c8870
// Factory of the interact controller (caller player.cpp 0x49db79).
Unk_14baf48* sub_04c8870()
{
    return new Unk_14baf48;
}

// @func 0x004c88f0 sym=_ZN18Unk_PlayerInteract12StateFactoryEPK15Unk_StateRecordPv
Unk_ProcessStateObj* Unk_PlayerInteract::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Unk_PlayerInteract* s = new Unk_PlayerInteract;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x004c8920
// Request the Player::Interact state.
bool sub_04c8920(Process* p)
{
    return sub_0a802a0(p, &g_15ea970);
}

// @func 0x004c8930 sym=_ZN11Unk_14bae70D1Ev
// @func 0x004c8940 sym=_ZN11Unk_14bae70D0Ev
// (implicit destructor of the scripted move, emitted with its vtable)

// @func 0x004c8950
bool Unk_14bae70::vf_28()
{
    return true;
}

// @func 0x004c8960 sym=_ZN11Unk_14baed8D1Ev
Unk_14baed8::~Unk_14baed8()
{
}

// @func 0x004c8980 sym=_ZN11Unk_14baed8D0Ev

// @func 0x004c89b0 sym=_ZN11Unk_14baf48D1Ev
Unk_14baf48::~Unk_14baf48()
{
}

// @func 0x004c89d0 sym=_ZN11Unk_14baf48D0Ev

// @func 0x004c8a00
void Unk_14baf48::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x004c8a10
// Interact with pObj: its interact control gives the approach frame (slot +0x68) and the
// interaction frame (slot +0x70).  m_150 becomes the interaction frame turned by the yaw
// difference between the directions (XZ) from it to the object and from it to the player.
// With g_15ea968 the player walks to the approach frame (scripted move); otherwise, when slot
// +0x38 accepts, the interaction starts at once (0x7ad600, player slot +0xb08), else sub_04b1590.
bool Unk_14baf48::vf_30(Process* pObj)
{
    if (pObj == NULL || m_pOwner == NULL)
        return false;
    NdInteractControl* pIc = UNK_VCALL(NdInteractControl*, pObj, 0x1e8)(pObj);
    BoundFrame frame;
    BoundFrame approach;
    if (!UNK_VCALL(bool, pIc, 0x68, Process*, Character*, BoundFrame*, void*)(pIc, pObj, m_pOwner, &approach,
                                                                             NULL))
        return false;
    if (!UNK_VCALL(bool, pIc, 0x70, Process*, Character*, BoundFrame*)(pIc, pObj, m_pOwner, &frame))
        return false;
    const __m128 playerPos = m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m;
    const __m128 objPos = approach.GetLocatorWs().m_pos.m;
    const Unk_Vec4 toObj(_mm_blend_ps(_mm_sub_ps(objPos, frame.GetLocatorWs().m_pos.m), _mm_setzero_ps(), 2));
    const Unk_Vec4 toPlayer(
        _mm_blend_ps(_mm_sub_ps(playerPos, frame.GetLocatorWs().m_pos.m), _mm_setzero_ps(), 2));
    const __m128 qA = sub_0c6e230(toObj, Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)), true).m;
    const __m128 qB = sub_0c6e230(toPlayer, Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)), true).m;
    // Locator (0, qB) expressed in the space of (0, qA), then applied to the frame's locator.
    const __m128 relPos = UnkQ_InvRotate(qA, _mm_setzero_ps());
    const __m128 relRot = UnkQ_Mul(UnkQ_Conj(qA), qB);
    const Locator loc = frame.GetLocatorWs();
    const Locator result(_mm_add_ps(UnkQ_Rotate(loc.m_rot.m, relPos), loc.m_pos.m), UnkQ_Mul(loc.m_rot.m, relRot));
    m_150 = BoundFrame(result, frame);
    if (g_15ea968) {
        UNK_AT(Unk_ScriptedMoveSlot, m_pOwner, 0x28d0).sub_0520330();
        Unk_ScriptedMoveBase* pMove = new Unk_14bae70(m_pOwner, approach.GetLocatorWs(), pObj);
        UNK_AT(Unk_ScriptedMoveSlot, m_pOwner, 0x28d0).sub_05203c0();
        if (pMove->vf_20(m_pOwner)) {
            pMove->vf_48(m_pOwner);
            UNK_AT(Unk_ScriptedMoveSlot, m_pOwner, 0x28d0).sub_0520390();
        } else {
            UNK_AT(Unk_ScriptedMoveSlot, m_pOwner, 0x28d0).SetMove(pMove);
            UNK_VCALL(void, m_pOwner, 0x9e8)(m_pOwner);
        }
        return true;
    }
    if (Unk_InteractCtrl(m_pOwner)->vf_38(pObj)) {
        sub_07ad600(pIc, pObj, m_pOwner, false);
        UNK_VCALL(void, m_pOwner, 0xb08)(m_pOwner);
        return true;
    }
    sub_04b1590(m_pOwner);
    return true;
}

// @func 0x004c8ef0
// Start on pObj: keep its handle; the interact control names the animation (slot +0x88) and the
// frame (slot +0x70).  Stores the animation id in the anim data (+0x148), broadcasts 0xcbbdf7f9
// (object and player user ids), clears channel 0 and queues a common action playing 0x469caa91
// at the frame (update component 0.5 / 0.8 / 0).  Roles [I].
bool Unk_14baf48::vf_38(Process* pObj)
{
    if (pObj == NULL || m_pOwner == NULL)
        return false;
    m_hObj.m_pRec = pObj->m_pHandle;
    m_hObj.m_id = pObj->field_8c;
    NdInteractControl* pIc = UNK_VCALL(NdInteractControl*, pObj, 0x1e8)(pObj);
    const U32 animId = UNK_VCALL(U32, pIc, 0x88, Process*, Character*)(pIc, pObj, m_pOwner);
    BoundFrame frame;
    const bool ok = UNK_VCALL(bool, pIc, 0x70, Process*, Character*, BoundFrame*)(pIc, pObj, m_pOwner, &frame);
    if (animId == 0 || !ok)
        return false;
    UNK_AT(U32, sub_09fa7b0(sub_07dcc00(m_pOwner)), 0x148) = animId;
    Unk_BoxedValue v0, v1, v2, v3;
    *(U32*)&v0.m_value = pObj->field_a8;   // only the low dword is written [V 0x4c8ff4]
    v0.m_type = 3;
    *(U32*)&v1.m_value = m_pOwner->field_a8;
    v1.m_type = 3;
    v2.m_value = 0;
    v2.m_type = 0;
    v3.m_value = 0;
    v3.m_type = 0;
    sub_0777390(&g_1642b90, 0xcbbdf7f9, &v0, &v1, &v2, &v3);
    sub_07f4e80(0, true);
    CreateAction(0);
    // Allocation order [V 0x4c905f..0x4c90d2]: the action, the update component, the move
    // component, the finish condition; the action is built last (placement new, INFERRED shape).
    void* pMem = operator new(sizeof(Unk_14b9260));
    Unk_14b8d98* pUpdate = new Unk_14b8d98(0x469caa91, &frame, false, false, 0.5f, 0.8f, 0.0f);
    Unk_14b9008* pMove = new Unk_14b9008;
    Unk_14b8cd8* pFinish = new Unk_14b8cd8(0x469caa91);
    Unk_14b9260* pAction = new (pMem) Unk_14b9260(pMove);
    pAction->m_pFinishCondition = pFinish;
    pAction->m_pUpdate = pUpdate;
    pAction->ValidatePointers();
    sub_07f4cd0(0, pAction);
    m_1b0 = false;
    return true;
}

// @func 0x004c9160
// Stop: in state 0x25d76468 (current or 0xa7f1e0) all of channel 3 goes; otherwise the running
// arm IK action is told to stop.
void Unk_14baf48::vf_40()
{
    m_1b0 = false;
    if (sub_0a7f180(m_pOwner, 0x25d76468) || sub_0a7f1e0(m_pOwner, 0x25d76468)) {
        sub_07f4e80(3, true);
        return;
    }
    if (GetArmIk() != NULL)
        static_cast<Unk_14baed8*>(sub_07f4f20(3, false))->m_100 = true;
}

// @func 0x004c9200
Process* Unk_14baf48::vf_48()
{
    return Unk_ProcessFromHandle(m_hObj.m_pRec, m_hObj.m_id);
}

// @func 0x004c9290
// Update: when the first action of channel 0 is done (failed or complete) and has id 0, clear
// channel 0; otherwise UpdateArmIK.
void Unk_14baf48::vf_50()
{
    Unk_MoveAction* pAction = sub_07f4f20(0, false);
    if (pAction != NULL && (pAction->m_state | 1) == kMoveActionComplete && pAction->m_id == 0) {
        sub_07f4e80(0, true);
        return;
    }
    UpdateArmIK();
}

// @func 0x004c92e0
// Busy: the first action of channel 0 is neither failed nor complete.
bool Unk_14baf48::vf_58()
{
    bool busy = false;
    Unk_MoveAction* pAction = sub_07f4f20(0, false);
    if (pAction != NULL)
        busy = (pAction->m_state | 1) != kMoveActionComplete;
    return busy;
}

// @func 0x004c9310
void Unk_14baf48::vf_60()
{
}

// @func 0x004c9320
bool Unk_14baf48::vf_68()
{
    return true;
}

// @func 0x004c9330
// Arm IK on the object's interact definition: its arm IK DC record (+0xb4 / +0xb8 / +0xbc /
// +0xc0, chosen by sub_049e590 and the move mode's sub_0473060) gives the arm, the offset and the
// phase limit.  Starts the arm IK action once (channel 3, joint +0xb0); then ramps its blend to 1
// at 5/s and stops it when the current anim state's phase reaches the limit.  Without a
// definition, asserts that no arm IK runs.
void Unk_14baf48::UpdateArmIK()
{
    NdGameObject* pObj = sub_07dbfd0(vf_48());
    const Unk_InteractDef* pDef = NULL;
    if (pObj != NULL) {
        NdInteractControl* pIc = UNK_VCALL(NdInteractControl*, pObj, 0x1e8)(pObj);
        if (pIc != NULL)
            pDef = pIc->sub_07ac430();
    }
    if (pDef == NULL) {
        RECON_ASSERT(GetArmIk() == NULL, "GetArmIk() == NULL", PLAYER_INTERACT_FILE, "UpdateArmIK", 0x12e);
        return;
    }
    const bool b1 = sub_049e590(m_pOwner);
    const bool b2 = sub_0473060(&UNK_AT(U8, m_pOwner, 0x2528));
    // Definition +0xb0..+0xc0 lie in Unk_InteractDef's padding.
    const U32* pId;
    if (b1)
        pId = b2 ? &UNK_AT(U32, pDef, 0xc0) : &UNK_AT(U32, pDef, 0xbc);
    else
        pId = b2 ? &UNK_AT(U32, pDef, 0xb8) : &UNK_AT(U32, pDef, 0xb4);
    const U32 ikId = *pId;
    float maxPhase = 1.0f;
    U32 armId = 0;
    Unk_Vec4 offset(_mm_setzero_ps());
    if (ikId != 0) {
        const Unk_InteractArmIkDef* pIk = (const Unk_InteractArmIkDef*)sub_0bc4d50(ikId, 0xf5d942ec, NULL);
        if (pIk != NULL) {
            armId = pIk->m_armId;
            offset = Unk_Vec4(_mm_setr_ps(pIk->m_x, pIk->m_y, pIk->m_z, pIk->m_y));
            maxPhase = pIk->m_maxPhase;
        }
    }
    if (!m_1b0 && GetArmIk() == NULL) {
        CreateAction(1);
        Unk_14baed8* pAction = new Unk_14baed8(m_pOwner, pObj, UNK_AT(U32, pDef, 0xb0), armId, &offset);
        sub_07f4cd0(3, pAction);
        pAction->m_80 = 0.0f;
        m_1b0 = true;
        return;
    }
    Unk_14baed8* pIk = GetArmIk();
    const float phase = sub_09fbd50(sub_09fad80(sub_07dcc00(m_pOwner)))->sub_09e2e50();
    if (pIk == NULL || pIk->m_100)
        return;
    if (phase >= maxPhase) {
        pIk->m_100 = true;
    } else {
        const float f = pIk->m_80;
        if (1.0f > f) {
            const float n = GetProcessDeltaTime() * 5.0f + f;
            pIk->m_80 = (n < 1.0f) ? n : 1.0f;
        }
    }
}

// @func 0x004c96c0 sym=_ZN18Unk_PlayerInteractD1Ev
Unk_PlayerInteract::~Unk_PlayerInteract()
{
}

// @func 0x004c96d0 sym=_ZN18Unk_PlayerInteractD0Ev

// @func 0x004c96f0
void Unk_PlayerInteract::OnEvent(Unk_Event* pEvent)
{
    Unk_PlayerStateBase::OnEvent(pEvent);
}

// @func 0x004c9700
// Slot +0x58 (0.2) of the player's +0x10b0 object; when the player's slot +0x720 returns an
// object, slot +0x278 of its +0x1088 object.  Roles [I].
void Unk_PlayerInteract::Enter()
{
    Process* pPlayer = m_pOwner;
    void* p10b0 = UNK_AT(void*, pPlayer, 0x10b0);
    UNK_VCALL(void, p10b0, 0x58, float)(p10b0, 0.2f);
    if (UNK_VCALL(void*, pPlayer, 0x720)(pPlayer) != NULL) {
        void* p1088 = UNK_AT(void*, pPlayer, 0x1088);
        UNK_VCALL(void, p1088, 0x278)(p1088);
    }
}

// @func 0x004c9750
// Clears player byte +0x13a9, tells the object's interact control (slot +0x90) and stops the
// interact controller.
void Unk_PlayerInteract::Exit()
{
    Process* pPlayer = m_pOwner;
    UNK_AT(U8, pPlayer, 0x13a9) = 0;
    Process* pObj = Unk_InteractCtrl(pPlayer)->vf_48();
    if (pObj != NULL) {
        void* pIc = UNK_VCALL(void*, pObj, 0x1e8)(pObj);
        UNK_VCALL(void, pIc, 0x90, Process*)(pIc, pObj);
    }
    Unk_InteractCtrl(pPlayer)->vf_40();
}

// @func 0x004c97b0
// Slot +0x98 (0.2) of the player's +0x10b0 object; with a pushed stick 0, animation 0x41c84248
// (when the base layer has it) is started and sub_04b1590 runs.  Then the controller update,
// sub_04b1590 when the controller is idle, and the common Player state update.
void Unk_PlayerInteract::Update()
{
    Process* pPlayer = m_pOwner;
    void* p10b0 = UNK_AT(void*, pPlayer, 0x10b0);
    UNK_VCALL(void, p10b0, 0x98, float)(p10b0, 0.2f);
    if (Unk_InteractCtrl(pPlayer)->vf_68() &&
        sub_07be490(&UNK_AT(Unk_PlayerJoypad, pPlayer, 0x1cb0), 0) > 0.0f) {
        Unk_AnimStateLayer* pLayer = sub_09fad80(sub_07dcc00(pPlayer));
        if (sub_09cd010(pLayer, 0x41c84248)) {
            sub_09cd8e0(pLayer, 0x41c84248, NULL, -1.0f);
            sub_04b1590(static_cast<Character*>(pPlayer));
        }
    }
    Unk_InteractCtrl(pPlayer)->vf_50();
    if (!Unk_InteractCtrl(pPlayer)->vf_58())
        sub_04b1590(static_cast<Character*>(pPlayer));
    sub_054ca70(this);
}

// @func 0x004c9880
void Unk_PlayerInteract::vf_38()
{
    Unk_InteractCtrl(m_pOwner)->vf_60();
}

// @func 0x004c98a0 sym=_GLOBAL__sub_I_player_interact.cpp
static void RegisterStates()
{
    sub_001b9a0(&g_15ea970, "Player", "Interact", Unk_PlayerInteract::StateFactory,
                StringToStringId("Interact", true), 6);
}
static struct Unk_Init492 { Unk_Init492() { RegisterStates(); } } s_init492;
