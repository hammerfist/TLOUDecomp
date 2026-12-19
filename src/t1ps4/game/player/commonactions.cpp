// t1ps4/src/game/player/commonactions.cpp (TU 480, 0x497770..0x49aee1, 76 functions).
// Reconstruction by play-10.  Path: assert file string
// 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/commonactions.cpp' (RequestDesiredState,
// ValidatePointers); asserts of inlined header code name '.\game/player/commonactions.h'.
//
// The player's common move actions: Unk_CommonAction (vtable 0x14b9270) with a move component, a
// finish condition and an update component; the component classes of the vtables 0x14b8c18 ..
// 0x14b93e0.  Classes, layouts and vtable slots: unk/game-player.h (section play-10).  Names with
// evidence: ValidatePointers, ValidCommonActionComponent, RequestDesiredState,
// PlayerUpdateRequestAliasUntilTaken, m_desiredState, m_transitionName, m_pMove, m_pFinishCondition,
// m_pUpdate (assert strings).  Everything else is a placeholder or INFERRED.
//
// Player fields used: +0x1e30 the player collision (its m_70 / m_80 hold the animation's motion of
// the frame [I], m_velocity, m_43c).
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"          // GetProcessDeltaTime
#include "unk/game-object.h"      // Character, sub_07dcc00, sub_07cded0, sub_0935bc0, sub_0927c10
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_*
#include "unk/anim-layer.h"       // state layer functions, Unk_AnimFadeParams
#include "unk/msg.h"              // ScopedTempAllocator
#include "unk/ndphys.h"           // _SimpleProbe, sub_0923d00, Unk_ProbeFilter28
#include "unk/startup.h"          // sub_0c84610
#include "unk/job.h"              // sub_0c84640
#include "unk/gamelib-player.h"   // Unk_MoveAction, Unk_NdPlayerCollision, PlayerMoveSequencer
#include "unk/game-player.h"      // the component classes, sub_049dc80, Unk_14ba1a0

#define COMMONACTIONS_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/commonactions.cpp"
#define COMMONACTIONS_H ".\\game/player/commonactions.h"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

static inline Unk_NdPlayerCollision* Unk_Collision(Character* pPlayer)
{
    return (Unk_NdPlayerCollision*)((U8*)pPlayer + 0x1e30);
}

static inline Unk_AnimStateLayer* Unk_Layer(Character* pPlayer, uint32_t layerId)
{
    return sub_09fa100(sub_07dcc00(pPlayer), layerId);
}

static inline Unk_AnimStateLayer* Unk_BaseLayer(Character* pPlayer)
{
    return sub_09fad80(sub_07dcc00(pPlayer));
}

// Z / X axis of a rotation quaternion, as inlined (same sequences as
// ground-move-update-for-strafe-move.cpp).
static inline __m128 Unk_QuatAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, n), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}
static inline __m128 Unk_QuatAxisX(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat1(sq), UnkV_Splat2(sq)));
    __m128 a = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 c = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(n, c), a);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_set_ss(1.0f));
}

// Inlined in every move component: turn the player by the animation's rotation, unless its vector
// part is below 1e-5 in every lane.  Name INFERRED.
static inline void Unk_ApplyRotationDelta(Character* pPlayer)
{
    const __m128 r = Unk_Collision(pPlayer)->m_80.m;
    const float eps = 1e-5f;
    if (eps > fabsf(_mm_cvtss_f32(r)) && eps > fabsf(_mm_cvtss_f32(_mm_movehdup_ps(r))) &&
        eps > fabsf(_mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(r), 1)))))
        return;
    Locator loc = pPlayer->m_boundFrame.GetLocatorWs();
    pPlayer->sub_07cded0(Unk_Vec4(UnkQ_Mul(loc.m_rot.m, r)));
}

// Inlined: face the player along the horizontal projection of its own Z axis.  Name INFERRED.
static inline void Unk_KeepUpright(Character* pPlayer)
{
    Locator loc = pPlayer->m_boundFrame.GetLocatorWs();
    pPlayer->sub_07cded0(sub_0c6e0b0(Unk_Vec4(Unk_QuatAxisZ(loc.m_rot.m))));
}

// The animation's motion with an upward part removed.
static inline __m128 Unk_DeltaWithoutRise(Character* pPlayer)
{
    __m128 delta = Unk_Collision(pPlayer)->m_70.m;
    if (_mm_cvtss_f32(_mm_movehdup_ps(delta)) > 0.0f)
        delta = _mm_blend_ps(delta, _mm_setzero_ps(), 2);
    return delta;
}

// Inlined: shift the ap-reference of the base layer 0x7339d08c (looked up twice) by `offset`.
// Name INFERRED.
static inline void Unk_ShiftBaseApRef(Character* pPlayer, __m128 offset)
{
    BoundFrame frame;
    sub_09ce530(Unk_Layer(pPlayer, 0x7339d08c), &frame);
    Locator loc = frame.GetLocatorWs();
    frame.sub_0a7c000(Unk_Vec4(_mm_add_ps(offset, loc.m_pos.m)));
    SetApRefOnCurrentState(Unk_Layer(pPlayer, 0x7339d08c), frame);
}

// @func 0x00497770
// Request the final state whose id the sequencer keeps in block 0x66be5a20.
void Unk_14b9198::vf_08(Character* pPlayer)
{
    const uint32_t* pState = (const uint32_t*)sub_049dc80(pPlayer)->sub_07f4490(0x66be5a20);
    if (pState == NULL)
        return;
    const uint32_t state = *pState;
    if (state == 0)
        return;
    sub_09ce110(Unk_Layer(pPlayer, 0x7339d08c), 2);
    Unk_AnimStateLayer* pLayer = Unk_Layer(pPlayer, 0x7339d08c);
    RequestTransitionByFinalState(pLayer, state, m_hasApRef ? &m_apRef : NULL, NULL);
}

// @func 0x00497810 sym=_ZN11Unk_14b8c18C2Ev
// No callers.
Unk_14b8c18::Unk_14b8c18() : m_layerId(0x7339d08c)
{
}

// @func 0x00497830
void Unk_14b8c18::vf_08(Character* pPlayer)
{
    if (m_state != 0)
        return;
    const uint32_t* pState = (const uint32_t*)sub_049dc80(pPlayer)->sub_07f4490(0x66be5a20);
    const uint32_t state = pState ? *pState : 0;
    // Q14: Resolve the player animation controller before reading the layer ID.
    auto* pController = sub_07dcc00(pPlayer);
    if (sub_09cd890(sub_09fa100(pController, m_layerId)) == state)
        m_state = 1;
}

// The asserting constructor of commonactions.h (inlined by the two derived constructors).
inline PlayerUpdateRequestAliasUntilTaken::PlayerUpdateRequestAliasUntilTaken(uint32_t desiredState,
                                                                              const BoundFrame* pApRef, Checked)
    : m_desiredState(desiredState), m_layerId(0x7339d08c), m_taken(false), m_hasApRef(pApRef != NULL),
      m_instanceId(g_1156a40)
{
    if (pApRef)
        m_apRef = *pApRef;
    RECON_ASSERT(desiredState != 0, "desiredState != INVALID_STRING_ID", COMMONACTIONS_H,
                 "PlayerUpdateRequestAliasUntilTaken", 0x14d);
}

// @func 0x004978a0 sym=_ZN11Unk_14b8c40C2EjjPK10BoundFrameff
// No callers.
Unk_14b8c40::Unk_14b8c40(uint32_t stateId, uint32_t desiredState, const BoundFrame* pApRef, float f90, float f94)
    : PlayerUpdateRequestAliasUntilTaken(desiredState, pApRef, Checked()), m_stateId(stateId), m_90(f90), m_94(f94)
{
}

// @func 0x00497990 sym=_ZN11Unk_14b8c98C2Ej
// No callers.
Unk_14b8c98::Unk_14b8c98(uint32_t stateId) : m_layerId(0x7339d08c), m_stateId(stateId)
{
}

// @func 0x004979b0 sym=_ZN11Unk_14b8cc0C2Ej
Unk_14b8cc0::Unk_14b8cc0(uint32_t stateId)
    : m_stateId(stateId), m_10(0), m_layerId(0x7339d08c), m_wasInState(0)
{
}

// @func 0x004979e0
void Unk_14b8cc0::vf_08(Character* pPlayer)
{
    if (m_state != 0)
        return;
    // Q14: Resolve the player animation controller before reading the layer ID.
    auto* pController = sub_07dcc00(pPlayer);
    if (sub_09cd890(sub_09fa100(pController, m_layerId)) == m_stateId)
        m_wasInState = 1;
    else if (m_wasInState != 0)
        m_state = 1;
}

// @func 0x00497a30 sym=_ZN11Unk_14b8ce8C2Ej
Unk_14b8ce8::Unk_14b8ce8(uint32_t stateId) : m_stateId(stateId), m_layerId(0x7339d08c), m_wasInState(0)
{
}

// @func 0x00497a60 sym=_ZN11Unk_14b8ce8C2Ejj
Unk_14b8ce8::Unk_14b8ce8(uint32_t stateId, uint32_t layerId)
    : m_stateId(stateId), m_layerId(layerId), m_wasInState(0)
{
}

// @func 0x00497a90
void Unk_14b8ce8::vf_08(Character* pPlayer)
{
    if (m_state != 0)
        return;
    // Q14: Resolve the player animation controller before reading the layer ID.
    auto* pController = sub_07dcc00(pPlayer);
    if (sub_09cd890(sub_09fa100(pController, m_layerId)) == m_stateId)
        m_wasInState = 1;
    else if (m_wasInState != 0)
        m_state = 1;
}

// @func 0x00497ae0 sym=_ZN11Unk_14b8d10C2Ejf
Unk_14b8d10::Unk_14b8d10(uint32_t stateId, float phase)
    : m_stateId(stateId), m_layerId(0x7339d08c), m_phase(phase), m_18(0)
{
}

// @func 0x00497b10
void Unk_14b8d10::vf_08(Character* pPlayer)
{
    if (m_state != 0)
        return;
    Unk_AnimStateLayer* pLayer = sub_09fa100(sub_07dcc00(pPlayer), m_layerId);
    if (sub_09cd890(pLayer) == m_stateId && sub_09fbd50(pLayer)->sub_09e2e50() >= m_phase)
        m_state = 1;
}

// @func 0x00497b70 sym=_ZN11Unk_14b8d38C2Ev
Unk_14b8d38::Unk_14b8d38()
{
    m_state  = 0;
    m_id     = -1;
    m_flags  = 0;
    m_pOwner = NULL;
    m_stateId = 0;
    m_finalStateId = 0;
    m_layerId = 0x7339d08c;
    m_pMove = NULL;
    m_pFinishCondition = NULL;
    m_pUpdate = NULL;
}

// @func 0x00497bf0 sym=_ZN11Unk_14b8da8C2EjPK10BoundFramefffbb
Unk_14b8da8::Unk_14b8da8(uint32_t stateId, const BoundFrame* pApRef, float fadeIn, float f14, float f18,
                         bool b1c, bool b1d)
    : m_stateId(stateId), m_layerId(0x7339d08c), m_10(fadeIn), m_14(f14), m_18(f18), m_1c(b1c), m_1d(b1d),
      m_instanceId(g_1156a40), m_hasApRef(pApRef != NULL), m_mode(0)
{
    if (pApRef)
        m_apRef = *pApRef;
}

// @func 0x00497c80 sym=_ZN11Unk_14b8da8C2EjjPK10BoundFramefffbb
Unk_14b8da8::Unk_14b8da8(uint32_t stateId, uint32_t layerId, const BoundFrame* pApRef, float fadeIn, float f14,
                         float f18, bool b1c, bool b1d)
    : m_stateId(stateId), m_layerId(layerId), m_10(fadeIn), m_14(f14), m_18(f18), m_1c(b1c), m_1d(b1d),
      m_instanceId(g_1156a40), m_hasApRef(pApRef != NULL), m_mode(0)
{
    if (pApRef)
        m_apRef = *pApRef;
}

// @func 0x00497d10
void Unk_14b8da8::vf_00(Character* pPlayer)
{
    sub_09ce110(Unk_Layer(pPlayer, m_layerId), 0xff);
    Unk_AnimStateLayer* pLayer = Unk_Layer(pPlayer, m_layerId);
    Unk_AnimFadeParams params;
    params.m_a0 = m_18;
    params.m_a4 = m_10;
    params.m_a8 = m_14;
    params.m_c8 = 2;
    params.m_mode = m_mode;
    params.m_c9_2 = m_1c;
    params.m_c9_3 = m_1d;
    params.m_hasApRef = false;
    if (m_hasApRef) {
        params.m_apRef = m_apRef;
        params.m_hasApRef = true;
    }
    params.m_c9_9 = 0;
    m_instanceId = sub_09cd0d0(pLayer, m_stateId, &params);
}

// @func 0x00497e90
// Fade the layer in first; when it was fully out, the state itself starts without a fade.
void Unk_14b91e0::vf_00(Character* pPlayer)
{
    Unk_AnimStateLayer* pLayer = sub_09fa100(sub_07dcc00(pPlayer), m_layerId);
    sub_09c6ed0(pLayer);
    UNK_AT(bool, pLayer, 0x4e8) = true;
    sub_09f5120(pLayer, m_94, m_10, 1);
    const float fade = sub_09c6e60(pLayer) ? 0.0f : m_10;
    m_10 = fade;
    m_14 = fade;
    Unk_14b8da8::vf_00(pPlayer);
}

// @func 0x00497f20
void Unk_14b9228::vf_00(Character* pPlayer)
{
    Unk_AnimStateLayer* pLayer = sub_09fa100(sub_07dcc00(pPlayer), m_layerId);
    const uint32_t transition = sub_09cd080(pLayer, m_stateId);
    if (transition != 0) {
        sub_09ce110(pLayer, 0xff);
        m_instanceId = sub_09cd8e0(pLayer, transition, m_hasApRef ? &m_apRef : NULL, -1.0f);
    } else {
        Unk_14b8da8::vf_00(pPlayer);
    }
}

// @func 0x00497fb0 sym=_ZN11Unk_14b8df0C2EjPK10BoundFrame
Unk_14b8df0::Unk_14b8df0(uint32_t desiredState, const BoundFrame* pApRef)
    : PlayerUpdateRequestAliasUntilTaken(desiredState, pApRef, Checked())
{
}

// @func 0x00498070 sym=_ZN34PlayerUpdateRequestAliasUntilTakenC2EjPK10BoundFrame
// Without the assert of the inlined variant [V].
PlayerUpdateRequestAliasUntilTaken::PlayerUpdateRequestAliasUntilTaken(uint32_t desiredState,
                                                                       const BoundFrame* pApRef)
    : m_desiredState(desiredState), m_layerId(0x7339d08c), m_taken(false), m_hasApRef(pApRef != NULL),
      m_instanceId(g_1156a40)
{
    if (pApRef)
        m_apRef = *pApRef;
}

// @func 0x004980f0
// Without an ap-reference, once the requested instance is the current one (and not the one that was
// current at the request) and its snapshot has flag bit 3: give it the frame of the previous
// instance when that has the flag too, else the player's frame moved by the instance's locator
// 0xeb87513f.
void PlayerUpdateRequestAliasUntilTaken::vf_10(Character* pPlayer)
{
    Unk_AnimStateLayer* pLayer = Unk_BaseLayer(pPlayer);
    if (m_hasApRef)
        return;
    const uint32_t prevId = m_88;
    if (prevId == sub_09fbd50(Unk_BaseLayer(pPlayer))->m_164)
        return;
    if (sub_09cdfa0(pLayer, m_instanceId) != sub_09fbd50(pLayer))
        return;
    if (!(sub_09fbd50(pLayer)->GetSnapshot()->m_flags & 8))
        return;
    Unk_AnimStateInstance* pInst = sub_09fbd50(pLayer);
    Unk_AnimStateInstance* pPrev = sub_09fbcb0(pLayer, m_88);
    if (pPrev != NULL && (pPrev->GetSnapshot()->m_flags & 8)) {
        pInst->sub_09e2cc0(pPrev->sub_09e2d40());
        return;
    }
    BoundFrame frame(pPlayer->m_boundFrame);
    uint32_t channel = 0xeb87513f;
    Unk_AnimJointSqt sqt;
    if (pInst->sub_09b6a50(&channel, 1, (Unk_AnimEvalResult*)&sqt, false, NULL, false)) {
        const Locator loc = pPlayer->m_boundFrame.GetLocatorWs();
        Locator res;
        res.m_pos.m = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, sqt.m_trans.m), loc.m_pos.m);
        res.m_rot.m = UnkQ_Mul(loc.m_rot.m, sqt.m_rot.m);
        frame.SetLocatorWs(res);
    }
    pInst->sub_09e2cc0(frame);
}

// @func 0x00498350
// RequestDesiredState: nothing once taken; otherwise request the state (slot +0x40 gives the
// transition argument), falling back to the transition 0x11e3b022 when no instance was started.
void PlayerUpdateRequestAliasUntilTaken::RequestDesiredState(Character* pPlayer)
{
    if (m_taken)
        return;
    if (sub_09cd890(sub_09fa100(sub_07dcc00(pPlayer), m_layerId)) == m_desiredState) {
        m_taken = true;
        return;
    }
    sub_09ce110(sub_09fa100(sub_07dcc00(pPlayer), m_layerId), 2);
    RECON_ASSERT(m_desiredState != 0, "m_desiredState != INVALID_STRING_ID", COMMONACTIONS_FILE,
                 "RequestDesiredState", 0x145);
    ScopedTempAllocator tempAllocator("", 0, "");
    Unk_AnimStateLayer* pLayer = sub_09fa100(sub_07dcc00(pPlayer), m_layerId);
    const uint32_t desiredState = m_desiredState;
    const BoundFrame* pFrame = &pPlayer->m_boundFrame;
    if (m_hasApRef)
        pFrame = &m_apRef;
    m_instanceId = RequestTransitionByFinalState(pLayer, desiredState, pFrame, vf_40());
    if (g_1156a40 == m_instanceId) {
        pLayer = sub_09fa100(sub_07dcc00(pPlayer), m_layerId);
        pFrame = &pPlayer->m_boundFrame;
        if (m_hasApRef)
            pFrame = &m_apRef;
        m_instanceId = sub_09cd8e0(pLayer, 0x11e3b022, pFrame, -1.0f);
    }
}

// @func 0x004984d0 sym=_ZN11Unk_14b8ea0C2EjPK10BoundFrame
Unk_14b8ea0::Unk_14b8ea0(uint32_t transitionName, const BoundFrame* pApRef)
    : m_transitionName(transitionName), m_layerId(0x7339d08c), m_hasApRef(pApRef != NULL)
{
    if (pApRef)
        m_apRef = *pApRef;
}

// @func 0x00498530 sym=_ZN11Unk_14b7fe0C2EjPK10BoundFrameiff
Unk_14b7fe0::Unk_14b7fe0(uint32_t stateId, const BoundFrame* pApRef, int b81, float f10, float f14)
    : m_stateId(stateId), m_layerId(0x7339d08c), m_10(f10), m_14(f14), m_instanceId(g_1156a40),
      m_hasApRef(pApRef != NULL), m_81((uint8_t)b81)
{
    if (pApRef)
        m_apRef = *pApRef;
}

// @func 0x004985b0 sym=_ZN11Unk_14b8ee8C2EjPK10BoundFramefff
// No callers.
Unk_14b8ee8::Unk_14b8ee8(uint32_t stateId, const BoundFrame* pApRef, float f18, float f10, float f14)
    : m_stateId(stateId), m_layerId(0x7339d08c), m_10(f10), m_14(f14), m_18(f18), m_instanceId(g_1156a40),
      m_hasApRef(pApRef != NULL)
{
    if (pApRef)
        m_apRef = *pApRef;
}

// @func 0x00498630 sym=_ZN11Unk_14b8f30C2Ej
Unk_14b8f30::Unk_14b8f30(uint32_t stateId) : m_stateId(stateId), m_layerId(0x7339d08c)
{
}

// @func 0x00498650
void Unk_14b8f98::vf_18(Character* pPlayer)
{
    Unk_KeepUpright(pPlayer);
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    if (m_08)
        sub_07f8210(pColl);
    else
        sub_07f7130(pColl);
}

// @func 0x00498730
// Off the ground the accumulated speed m_0c (10 m/s^2) is added to the current velocity each frame.
void Unk_14b8fd8::vf_18(Character* pPlayer)
{
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    if (m_08) {
        if (sub_07f9950(pColl)) {
            m_0c = 0.0f;
        } else {
            m_0c = GetProcessDeltaTime() * -10.0f + m_0c;
            const __m128 add = _mm_permute_ps(_mm_set_ss(m_0c), 0x11);   // (0, speed, 0, speed)
            SetVelocity(pColl, Unk_Vec4(_mm_add_ps(add, pColl->m_velocity.m)));
        }
    }
    Unk_KeepUpright(pPlayer);
    if (m_08)
        sub_07f8210(pColl);
    else
        sub_07f7130(pColl);
}

// @func 0x00498870
void Unk_14b9018::vf_18(Character* pPlayer)
{
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    SetVelocityFromDelta(pColl, Unk_Vec4(pColl->m_70));
    if (m_08)
        MoveAtCurrentVelocity(pColl);
    else
        sub_07f7130(pColl);
    Unk_ApplyRotationDelta(pPlayer);
}

// @func 0x004989b0
void Unk_14b92e0::vf_18(Character* pPlayer)
{
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    SetVelocityFromDelta(pColl, Unk_Vec4(Unk_DeltaWithoutRise(pPlayer)));
    sub_07f8210(pColl);
    Unk_ApplyRotationDelta(pPlayer);
}

// @func 0x00498af0
// As above; off the ground the vertical part of the motion is a 10 m/s^2 fall from the current
// velocity.
void Unk_14b9320::vf_18(Character* pPlayer)
{
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    __m128 delta = Unk_DeltaWithoutRise(pPlayer);
    if (!sub_07f9950(pColl)) {
        const float dt = GetProcessDeltaTime();
        const float velY = _mm_cvtss_f32(UnkV_Splat1(pColl->m_velocity.m));
        delta = _mm_blend_ps(_mm_set1_ps(dt * (velY + dt * -10.0f)), delta, 0xd);
    }
    SetVelocityFromDelta(pColl, Unk_Vec4(delta));
    sub_07f8210(pColl);
    Unk_ApplyRotationDelta(pPlayer);
}

// @func 0x00498c70
// The rotation is applied only while the base layer's snapshot has flag bit 3.
void Unk_14b9360::vf_18(Character* pPlayer)
{
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    SetVelocityFromDelta(pColl, Unk_Vec4(Unk_DeltaWithoutRise(pPlayer)));
    sub_07f8210(pColl);
    if (sub_09fbdb0(Unk_BaseLayer(pPlayer))->m_flags & 8)
        Unk_ApplyRotationDelta(pPlayer);
}

// @func 0x00498dd0
// With m_08 the move is collided (two variants by m_09) and the correction also shifts the
// ap-reference of the base layer's state; it is printed on message channel 2.
void Unk_14b9058::vf_18(Character* pPlayer)
{
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    SetVelocityFromDelta(pColl, Unk_Vec4(pColl->m_70));
    if (m_08) {
        const Unk_Vec4 from = pPlayer->m_boundFrame.GetLocatorWs().m_pos;
        const Unk_Vec4 to(_mm_add_ps(from.m, pColl->m_70.m));
        Unk_Vec4 pos(_mm_setzero_ps());
        if (m_09)
            pos = sub_07fce40(pColl, &from, &to, true, false, NULL, false);
        else
            pos = sub_07fd1a0(pColl, &from, &to, false, NULL);
        const __m128 delta = _mm_sub_ps(pos.m, to.m);
        sub_0c84610(2);
        sub_0c84640("delta = %f %f %f\n", (double)_mm_cvtss_f32(delta),
                    (double)_mm_cvtss_f32(_mm_movehdup_ps(delta)),
                    (double)_mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(delta), 1))));
        pPlayer->sub_07cde20(pos);
        Unk_ShiftBaseApRef(pPlayer, delta);
    } else {
        sub_07f7130(pColl);
    }
    Unk_ApplyRotationDelta(pPlayer);
}

// Result record of _SimpleProbe (the stores of ground-move-update-for-strafe-move.cpp's copy;
// file-local).
struct Unk_CommonProbeOut
{
    __m128   field_00;       // +0x00 [V] hit normal [I]; its y is compared with 0.7
    uint8_t  pad_10[0x10];
    uint64_t field_20;       // +0x20 [V] 0
    float    field_28;       // +0x28 [V] -1
    uint32_t pad_2c;
    uint32_t field_30[7];    // +0x30 [V] 0
    uint32_t pad_4c;
    uint32_t field_50;       // +0x50 [V] 0
};

// @func 0x00499090
// Put the player at the end of the animation's motion, moved onto ground found by a probe from 0.6
// above it downwards (normal y over 0.7), and shift the base layer's ap-reference by the correction.
void Unk_14b9098::vf_18(Character* pPlayer)
{
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    SetVelocityFromDelta(pColl, Unk_Vec4(pColl->m_70));
    const __m128 motionFrom = pPlayer->m_boundFrame.GetLocatorWs().m_pos.m;
    const __m128 target = _mm_add_ps(pColl->m_70.m, motionFrom);
    Unk_Vec4 pos(target);

    Unk_CommonProbeOut out;
    out.field_00 = _mm_setzero_ps();
    out.field_20 = 0;
    out.field_28 = -1.0f;
    for (int i = 0; i < 7; i++)
        out.field_30[i] = 0;
    out.field_50 = 0;
    sub_0923d00("", 0, "");
    Unk_ProbeFilter28 filter;
    filter.m_layers = 0x10001a;
    filter.field_08 = 0;
    filter.field_10 = NULL;
    filter.field_18 = 0;
    filter.field_20 = 0;
    const Unk_Vec4 start(_mm_add_ps(target, _mm_setr_ps(0.0f, 0.6f, 0.0f, 0.6f)));
    const Unk_Vec4 dir(_mm_setr_ps(0.0f, -1.0f, 0.0f, -1.0f));
    const float frac = _SimpleProbe(&start, &dir, &out, &filter, 0.1f, false, 0, 0.0f);
    if (frac >= 0.0f && _mm_cvtss_f32(_mm_movehdup_ps(out.field_00)) > 0.7f)
        pos.m = _mm_add_ps(_mm_permute_ps(_mm_set_ss(0.5f - frac), 0x11), target);   // y and w

    const __m128 delta = _mm_sub_ps(pos.m, target);
    pPlayer->sub_07cde20(pos);
    Unk_ShiftBaseApRef(pPlayer, delta);
    Unk_ApplyRotationDelta(pPlayer);
}

// @func 0x004993a0
// With m_08: collided move; the correction shifts the base layer's ap-reference.
void Unk_14b90d8::vf_18(Character* pPlayer)
{
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    SetVelocityFromDelta(pColl, Unk_Vec4(pColl->m_70));
    if (m_08) {
        const __m128 motionFrom = pPlayer->m_boundFrame.GetLocatorWs().m_pos.m;
        const __m128 target = _mm_add_ps(pColl->m_70.m, motionFrom);
        MoveAtCurrentVelocity(pColl);
        const Unk_Vec4 pos = pPlayer->m_boundFrame.GetLocatorWs().m_pos;
        const __m128 delta = _mm_sub_ps(pos.m, target);
        pPlayer->sub_07cde20(pos);
        Unk_ShiftBaseApRef(pPlayer, delta);
    } else {
        sub_07f7130(pColl);
    }
    Unk_ApplyRotationDelta(pPlayer);
}

// Inlined in the next two functions: the xyz part of v turned by a quaternion through its row
// matrix (w = 0).
static inline __m128 Unk_RotateByMatrix(__m128 q, __m128 v)
{
    const __m128 zero = _mm_setzero_ps();
    __m128 q2 = _mm_add_ps(q, q);
    __m128 yzx = _mm_permute_ps(q, 9), zxy = _mm_permute_ps(q, 0x12);
    __m128 sq = _mm_mul_ps(q, q2);
    __m128 w2 = UnkV_Splat3(q2);
    __m128 d = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)), _mm_permute_ps(sq, 0x12));
    __m128 b = _mm_add_ps(_mm_mul_ps(zxy, q2), _mm_mul_ps(yzx, w2));
    __m128 a = _mm_sub_ps(_mm_mul_ps(yzx, q2), _mm_mul_ps(zxy, w2));
    b = _mm_blend_ps(b, zero, 8);
    a = _mm_blend_ps(a, zero, 8);
    d = _mm_blend_ps(d, zero, 8);
    const __m128 row0 = _mm_blend_ps(_mm_blend_ps(b, d, 1), a, 4);
    const __m128 row1 = _mm_blend_ps(_mm_blend_ps(d, a, 1), b, 4);
    const __m128 row2 = _mm_blend_ps(_mm_blend_ps(a, b, 1), d, 4);
    v = _mm_blend_ps(zero, v, 7);
    const __m128 xy = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), row0), _mm_mul_ps(UnkV_Splat1(v), row1));
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), row2), xy);
}

// Common part of the next two: the animation's motion turned from the player's rotation to rot.
static inline void Unk_MoveInRotation(Character* pPlayer, const bool& b, const Unk_Vec4& rot)
{
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    const __m128 delta = pColl->m_70.m;
    const Locator loc = pPlayer->m_boundFrame.GetLocatorWs();
    const __m128 rel = UnkQ_Mul(rot.m, UnkQ_Conj(loc.m_rot.m));
    SetVelocityFromDelta(pColl, Unk_Vec4(Unk_RotateByMatrix(rel, delta)));
    if (b)
        MoveAtCurrentVelocity(pColl);
    else
        sub_07f7130(pColl);
}

// @func 0x004995e0
// The rotation delta is applied without the identity test of the other components.
void Unk_14b9118::vf_18(Character* pPlayer)
{
    Unk_MoveInRotation(pPlayer, m_08, m_rot);
    ((Unk_14b8110*)Unk_Collision(pPlayer))->Unk_14b8110::vf_68();
    const Locator loc = pPlayer->m_boundFrame.GetLocatorWs();
    pPlayer->sub_07cded0(Unk_Vec4(UnkQ_Mul(loc.m_rot.m, Unk_Collision(pPlayer)->m_80.m)));
}

// @func 0x00499810
void Unk_14b9158::vf_18(Character* pPlayer)
{
    Unk_MoveInRotation(pPlayer, m_08, m_rot);
    const Locator loc = pPlayer->m_boundFrame.GetLocatorWs();
    pPlayer->sub_07cded0(Unk_Vec4(UnkQ_Mul(loc.m_rot.m, Unk_Collision(pPlayer)->m_80.m)));
}

// @func 0x00499a40
void Unk_14b93a0::vf_18(Character* pPlayer)
{
    Unk_ApplyRotationDelta(pPlayer);
}

// @func 0x00499b30
void Unk_14b93e0::vf_18(Character* pPlayer)
{
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    Unk_Vec4 delta(pColl->m_70);
    const __m128 motionFrom = pPlayer->m_boundFrame.GetLocatorWs().m_pos.m;
    const __m128 target = _mm_add_ps(delta.m, motionFrom);
    if (_mm_cvtss_f32(_mm_movehdup_ps(delta.m)) > 0.0f)
        delta.m = _mm_blend_ps(delta.m, _mm_setzero_ps(), 2);
    SetVelocityFromDelta(pColl, delta);
    sub_07f8210(pColl);
    const __m128 offset = _mm_sub_ps(pPlayer->m_boundFrame.GetLocatorWs().m_pos.m, target);
    BoundFrame frame;
    Unk_AnimStateLayer* pLayer = Unk_BaseLayer(pPlayer);
    sub_09ce530(pLayer, &frame);
    frame.sub_0a7c000(Unk_Vec4(_mm_add_ps(offset, frame.GetLocatorWs().m_pos.m)));
    SetApRefOnCurrentState(pLayer, frame);
    Unk_ApplyRotationDelta(pPlayer);
}

// @func 0x00499d40 sym=_ZN11Unk_14b8f58C2Ev
Unk_14b8f58::Unk_14b8f58() : m_08(0.6f)
{
}

// @func 0x00499d60 sym=_ZN11Unk_14b8f58C2Ef
Unk_14b8f58::Unk_14b8f58(float f) : m_08(f)
{
}

// @func 0x00499d80
// Collided move with a ground probe around the target (offset by the collision's two floats along
// the player's axes): a player that was on the ground is put back where it was when it has left
// the ground or the probe's check fails.  Roles [I].
void Unk_14b8f58::vf_18(Character* pPlayer)
{
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    const bool wasOnGround = sub_07f9950(pColl);
    SetVelocityFromDelta(pColl, Unk_Vec4(pColl->m_70));
    const __m128 axisX = Unk_QuatAxisX(pPlayer->m_boundFrame.GetLocatorWs().m_rot.m);
    const __m128 offX = _mm_mul_ps(_mm_set1_ps(sub_0483a20(pColl)), axisX);
    const __m128 axisZ = Unk_QuatAxisZ(pPlayer->m_boundFrame.GetLocatorWs().m_rot.m);
    const __m128 offset = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(sub_0483a30(pColl)), axisZ), offX);
    const Unk_Vec4 from = pPlayer->m_boundFrame.GetLocatorWs().m_pos;
    const Unk_Vec4 to(_mm_add_ps(from.m, pColl->m_70.m));

    const float radius = m_08;
    Unk_14ba1a0 probe;
    probe.m_ec = radius;   // INFERRED: a constructor argument in the original (one store)
    probe.sub_04b2380(Unk_Vec4(_mm_add_ps(to.m, offset)));
    Unk_Vec4 pos = sub_07fce40(pColl, &from, &to, true, false, NULL, false);
    const Unk_Vec4 dir(pColl->m_70);
    // The original calls 0x4b25e0 directly.  Its second argument is a pointer to a direction or
    // NULL [V 0x4b260f]; unk/game-player.h declares it bool, hence the call through slot 0.
    const bool hit = UNK_VCALL(bool, &probe, 0, const Unk_Vec4*)(&probe, &dir);
    if (wasOnGround) {
        if (!(sub_07f9950(pColl) & hit)) {   // both evaluated
            sub_07f75e0(pColl, Unk_Vec4(_mm_sub_ps(from.m, pos.m)), Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)));
            pColl->m_43c = true;
            pos = from;
        }
    }
    const __m128 delta = _mm_sub_ps(pos.m, to.m);
    pPlayer->sub_07cde20(pos);
    {
        BoundFrame frame;
        Unk_AnimStateLayer* pLayer = Unk_BaseLayer(pPlayer);
        sub_09ce530(pLayer, &frame);
        frame.sub_0a7c000(Unk_Vec4(_mm_add_ps(delta, frame.GetLocatorWs().m_pos.m)));
        SetApRefOnCurrentState(pLayer, frame);
    }
    Unk_ApplyRotationDelta(pPlayer);
}

// @func 0x0049a220
// Start the components; without a finish condition the action is complete at once.
void Unk_CommonAction::vf_10(void* pOwner)
{
    Character* pPlayer = (Character*)pOwner;
    ValidatePointers();
    if (m_pUpdate)
        m_pUpdate->vf_00(pPlayer);
    if (m_pMove)
        m_pMove->vf_00(pPlayer);
    if (m_pFinishCondition)
        m_pFinishCondition->vf_00(pPlayer);
    else
        m_state = kMoveActionComplete;
}

// Body of ValidCommonActionComponent (0x49a600), inlined in ValidatePointers.
static inline bool Unk_ValidComponent(const void* pAction, const void* pComponent)
{
    if (pComponent == NULL)
        return true;
    intptr_t d = (intptr_t)pAction - (intptr_t)pComponent;
    return (d < 0 ? -d : d) < 0x500;
}

// @func 0x0049a280
void Unk_CommonAction::ValidatePointers()
{
    RECON_ASSERT(Unk_ValidComponent(this, m_pMove), "ValidCommonActionComponent(this, m_pMove)",
                 COMMONACTIONS_FILE, "ValidatePointers", 0x3de);
    RECON_ASSERT(Unk_ValidComponent(this, m_pFinishCondition),
                 "ValidCommonActionComponent(this, m_pFinishCondition)", COMMONACTIONS_FILE, "ValidatePointers",
                 0x3df);
    RECON_ASSERT(Unk_ValidComponent(this, m_pUpdate), "ValidCommonActionComponent(this, m_pUpdate)",
                 COMMONACTIONS_FILE, "ValidatePointers", 0x3e0);
}

// @func 0x0049a390
void Unk_CommonAction::vf_18(void* pOwner)
{
    Character* pPlayer = (Character*)pOwner;
    ValidatePointers();
    if (m_pUpdate)
        m_pUpdate->vf_28(pPlayer);
    if (m_pMove)
        m_pMove->vf_20(pPlayer);
}

// @func 0x0049a3e0
void Unk_CommonAction::vf_28(void* pOwner)
{
    Character* pPlayer = (Character*)pOwner;
    ValidatePointers();
    if ((m_state | 1) != 3 && m_pFinishCondition) {   // neither failed nor complete
        m_pFinishCondition->vf_08(pPlayer);
        const int32_t state = m_pFinishCondition->m_state;
        if (state == 1)
            m_state = kMoveActionComplete;
        else if (state == 2)
            m_state = kMoveActionFailed;
    }
    if (m_pUpdate)
        m_pUpdate->vf_08(pPlayer);
    if (m_pMove)
        m_pMove->vf_08(pPlayer);
}

// @func 0x0049a460
void Unk_CommonAction::vf_30(void* pOwner)
{
    Character* pPlayer = (Character*)pOwner;
    ValidatePointers();
    if (m_pUpdate)
        m_pUpdate->vf_10(pPlayer);
    if (m_pMove)
        m_pMove->vf_10(pPlayer);
}

// @func 0x0049a4b0
void Unk_CommonAction::vf_38(void* pOwner)
{
    Character* pPlayer = (Character*)pOwner;
    ValidatePointers();
    if (m_pUpdate)
        m_pUpdate->vf_18(pPlayer);
    if (m_pMove)
        m_pMove->vf_18(pPlayer);
}

// @func 0x0049a500
void Unk_CommonAction::vf_40(void* pOwner)
{
    Character* pPlayer = (Character*)pOwner;
    ValidatePointers();
    if (m_pUpdate)
        m_pUpdate->vf_20(pPlayer);
}

template <class T>
static inline void Unk_Relocate(T*& p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// @func 0x0049a530
void Unk_CommonAction::sub_07f4930(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    ValidatePointers();
    if (m_pMove) {
        m_pMove->vf_28(delta, lo, hi);
        Unk_Relocate(m_pMove, delta, lo, hi);
    }
    if (m_pFinishCondition) {
        m_pFinishCondition->vf_10(delta, lo, hi);
        Unk_Relocate(m_pFinishCondition, delta, lo, hi);
    }
    if (m_pUpdate) {
        m_pUpdate->vf_30(delta, lo, hi);
        Unk_Relocate(m_pUpdate, delta, lo, hi);
    }
    Unk_MoveAction::sub_07f4930(delta, lo, hi);
}

// @func 0x0049a600
bool ValidCommonActionComponent(const void* pAction, const void* pComponent)
{
    return Unk_ValidComponent(pAction, pComponent);
}

// @func 0x0049a620
void Unk_CommonMoveA::vf_00(Character*)
{
}

// @func 0x0049a630
void PlayerUpdateRequestAliasUntilTaken::vf_00(Character* pPlayer)
{
    RequestDesiredState(pPlayer);
}

// @func 0x0049a640
void PlayerUpdateRequestAliasUntilTaken::vf_08(Character* pPlayer)
{
    RequestDesiredState(pPlayer);
    m_88 = sub_09fbd50(Unk_BaseLayer(pPlayer))->m_164;
}

// @func 0x0049a680
void* PlayerUpdateRequestAliasUntilTaken::vf_40()
{
    return NULL;
}

// The base destructor is declared out of line in unk/gamelib-player.h; the original inlines an
// empty one here and in Unk_14b8d38.
// Inline in unk/game-player.h; emitted here with the vtable.
// @func 0x0049a690 sym=_ZN16Unk_CommonActionD1Ev
// @func 0x0049a6a0 sym=_ZN16Unk_CommonActionD0Ev

// @func 0x0049a6b0
void Unk_14b9320::vf_00(Character*)
{
}

// @func 0x0049a6c0
void Unk_14b93a0::vf_00(Character*)
{
}

// @func 0x0049a6d0
void Unk_14b93e0::vf_00(Character*)
{
}

// @func 0x0049a6e0
void Unk_14b8c40::vf_00(Character* pPlayer)
{
    sub_09ce110(Unk_Layer(pPlayer, m_layerId), 2);
    Unk_AnimStateLayer* pLayer = Unk_Layer(pPlayer, m_layerId);
    Unk_AnimFadeParams params;
    params.m_a0 = 0.0f;
    params.m_a4 = m_90;
    params.m_a8 = m_94;
    params.m_c8 = 2;
    params.m_hasApRef = false;
    if (m_hasApRef) {
        params.m_apRef = m_apRef;
        params.m_hasApRef = true;
    }
    params.m_c9_9 = 0;
    sub_09cd0d0(pLayer, m_stateId, &params);
}

// @func 0x0049a840
void Unk_14b8c40::vf_08(Character* pPlayer)
{
    // Q14: Resolve the player animation controller before reading the layer ID.
    auto* pController = sub_07dcc00(pPlayer);
    if (sub_09cd890(sub_09fa100(pController, m_layerId)) != m_stateId)
        return;
    RequestDesiredState(pPlayer);
    m_88 = sub_09fbd50(Unk_BaseLayer(pPlayer))->m_164;
}

// @func 0x0049a8b0
void Unk_14b8c98::vf_08(Character* pPlayer)
{
    if (m_state != 0)
        return;
    // Q14: Resolve the player animation controller before reading the layer ID.
    auto* pController = sub_07dcc00(pPlayer);
    if (sub_09cd890(sub_09fa100(pController, m_layerId)) == m_stateId)
        m_state = 1;
}

// @func 0x0049a8f0 sym=_ZN11Unk_14b8d38D2Ev
// @func 0x0049a900 sym=_ZN11Unk_14b8d38D0Ev
Unk_14b8d38::~Unk_14b8d38()
{
}

// @func 0x0049a910
void Unk_14b8d38::vf_10(void* pOwner)
{
    Character* pPlayer = (Character*)pOwner;
    if (m_pMove)
        m_pMove->vf_00(pPlayer);
    if (m_pUpdate)
        m_pUpdate->vf_00(pPlayer);
    if (m_pFinishCondition)
        m_pFinishCondition->vf_00(pPlayer);
    if (m_stateId != 0) {
        sub_09ce110(Unk_Layer(pPlayer, m_layerId), 2);
        Unk_AnimStateLayer* pLayer = Unk_Layer(pPlayer, m_layerId);
        const uint32_t stateId = m_stateId;
        Unk_AnimFadeParams params;
        params.m_a0 = 0.0f;
        params.m_a4 = 0.2f;
        params.m_a8 = 0.2f;
        params.m_c8 = 2;
        params.m_apRef = m_apRef;
        params.m_hasApRef = true;
        params.m_c9_9 = 0;
        sub_09cd0d0(pLayer, stateId, &params);
    } else if (m_finalStateId != 0) {
        sub_09ce110(Unk_Layer(pPlayer, m_layerId), 2);
        Unk_AnimStateLayer* pLayer = Unk_Layer(pPlayer, m_layerId);
        RequestTransitionByFinalState(pLayer, m_finalStateId, &m_apRef, NULL);
    } else {
        m_state = kMoveActionComplete;
    }
}

// @func 0x0049aaf0
void Unk_14b8d38::vf_18(void* pOwner)
{
    Character* pPlayer = (Character*)pOwner;
    if (m_pUpdate)
        m_pUpdate->vf_28(pPlayer);
    if (m_pMove)
        m_pMove->vf_20(pPlayer);
}

// @func 0x0049ab40
void Unk_14b8d38::vf_28(void* pOwner)
{
    Character* pPlayer = (Character*)pOwner;
    if ((m_state | 1) != 3 && m_pFinishCondition) {
        m_pFinishCondition->vf_08(pPlayer);
        const int32_t state = m_pFinishCondition->m_state;
        if (state == 1)
            m_state = kMoveActionComplete;
        else if (state == 2)
            m_state = kMoveActionFailed;
    }
    if (m_pUpdate)
        m_pUpdate->vf_08(pPlayer);
    if (m_pMove)
        m_pMove->vf_08(pPlayer);
}

// @func 0x0049abd0
void Unk_14b8d38::vf_30(void* pOwner)
{
    Character* pPlayer = (Character*)pOwner;
    if (m_pUpdate)
        m_pUpdate->vf_10(pPlayer);
    if (m_pMove)
        m_pMove->vf_10(pPlayer);
}

// @func 0x0049ac20
void Unk_14b8d38::vf_38(void* pOwner)
{
    Character* pPlayer = (Character*)pOwner;
    if (m_pUpdate)
        m_pUpdate->vf_18(pPlayer);
    if (m_pMove)
        m_pMove->vf_18(pPlayer);
}

// @func 0x0049ac70
void Unk_14b8d38::vf_40(void*)
{
}

// @func 0x0049ac80
void Unk_14b8ea0::vf_00(Character* pPlayer)
{
    RequestDesiredState(pPlayer);
}

// @func 0x0049ac90
void Unk_14b8ea0::vf_08(Character*)
{
}

// @func 0x0049aca0
void Unk_14b8ee8::vf_00(Character* pPlayer)
{
    sub_09ce110(Unk_Layer(pPlayer, m_layerId), 2);
    Unk_AnimStateLayer* pLayer = Unk_Layer(pPlayer, m_layerId);
    const uint32_t stateId = m_stateId;
    Unk_AnimFadeParams params;
    params.m_a0 = m_18;
    params.m_a4 = m_10;
    params.m_a8 = m_14;
    params.m_c8 = 2;
    params.m_hasApRef = false;
    if (m_hasApRef) {
        params.m_apRef = m_apRef;
        params.m_hasApRef = true;
    }
    params.m_c9_9 = 0;
    m_instanceId = sub_09cd0d0(pLayer, stateId, &params);
}

// @func 0x0049ae00
void Unk_14b8f30::vf_08(Character* pPlayer)
{
    if (m_state != 0)
        return;
    // Q14: Resolve the player animation controller before reading the layer ID.
    auto* pController = sub_07dcc00(pPlayer);
    if (sub_09cd890(sub_09fa100(pController, m_layerId)) == m_stateId)
        m_state = 1;
}

// @func 0x0049ae40
void Unk_14b8ea0::RequestDesiredState(Character* pPlayer)
{
    sub_09ce110(sub_09fa100(sub_07dcc00(pPlayer), m_layerId), 2);
    RECON_ASSERT(m_transitionName != 0, "m_transitionName != INVALID_STRING_ID", COMMONACTIONS_H,
                 "RequestDesiredState", 0x17c);
    Unk_AnimStateLayer* pLayer = sub_09fa100(sub_07dcc00(pPlayer), m_layerId);
    sub_09cd8e0(pLayer, m_transitionName, m_hasApRef ? &m_apRef : NULL, -1.0f);
}
