// TU 177 (no source path; 0x157600..0x158d03, 34 functions).  Reconstruction by o55-gctl-4.
//
// Why the path is unknown: no __FILE__ or other path string in the TU.  It sits just before the
// t1ps4/src/game/ai/controller TUs (evade-controller.cpp TU 181, traversal-controller.cpp TU 182,
// ...): an NPC controller of that directory [I].
//
// Contents (class declarations in unk/ai-controller.h):
//   * Unk_TurretController (vt_14921c8, 38 slots; class name INFERRED): the NPC controller of a
//     turret action pack, 0x1a0 bytes.  Factory 0x157600, destructors, and its slots 4, 8, 12,
//     18..22, 27, 31..37.
//   * The inline default bodies of the common base Unk_AnimActionController (slots 9..11,
//     13..17: 0x1577e0..0x157860) and of the intermediate base Unk_ApController (slots 23..26,
//     28..30: 0x158050..0x1580c0), emitted once here because this TU is the first in link order
//     to need them; ~20 other controller vtables point at them.  They are defined in the classes
//     (unk/ai-controller.h); their markers are below, in address order.
//
// UNRESOLVED:
//   * Every _FSin call site here also zeroes esi (0x158438, 0x15846b, ...): the libc helper may
//     take a third integer argument that compat/math.h does not declare.
//   * The roles of the anim state names (string ids) and of sub_0075980 (TU 85).
#include <stddef.h>
#include <stdint.h>

#include "compat/math.h"          // _FSin, acosf, fmodf
#include "unk/ai-controller.h"
#include "unk/anim-layer.h"       // AnimAction, Unk_AnimStateLayer, Unk_AnimFadeParams, ...
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_*
#include "unk/game-ai.h"          // g_156feb0, sub_008f3f0, sub_06b0740, sub_06b2c90, sub_0075980
#include "unk/game-object.h"      // NdLocatableObject
#include "unk/gamelib-anim.h"     // sub_09f9630
#include "unk/gamelib-script.h"   // sub_07dcc00, sub_0898520, sub_0898540
#include "unk/joint-modifiers.h"  // UnkLoc_Untransform
#include "unk/nav.h"              // Unk_ActionPack
#include "unk/process.h"          // Unk_TypeRecordIsA
#include "unk/simd-vec.h"         // UnkV_*, sub_0c6e230

// Anim state names (string ids) used by this controller. [V]  Roles UNRESOLVED.
enum
{
    kTurretBaseLayer = 0x7339d08c,   // the "base" state layer (as in script-controller.cpp)
};

// ---------------------------------------------------------------------------
// File-local accessors (raw offsets the code reads; the classes are not declared that far).
// ---------------------------------------------------------------------------

// The character's +0x610 object: its slot +0x40 returns a sub-object whose slot +0x90 takes a
// bool and slot +0xa0 returns an int. [V 0x157e74, 0x157efe]  Roles UNRESOLVED.
static inline void* Unk_NavChar610Vf40(Process* pChar)
{
    void* pObj = *(void**)((U8*)pChar + 0x610);
    typedef void* (*Fn)(void*);
    return ((Fn)(*(void***)pObj)[0x40 / 8])(pObj);
}
static inline void Unk_Obj610Vf90(void* pObj, bool b)
{
    typedef void (*Fn)(void*, bool);
    ((Fn)(*(void***)pObj)[0x90 / 8])(pObj, b);
}
static inline I32 Unk_Obj610VfA0(void* pObj)
{
    typedef I32 (*Fn)(void*);
    return ((Fn)(*(void***)pObj)[0xa0 / 8])(pObj);
}
// Character slot +0x6c0 (bool). [V 0x157f14]
static inline bool Unk_ProcessVf6c0(Process* p)
{
    typedef bool (*Fn)(Process*);
    return ((Fn)(*(void***)p)[0x6c0 / 8])(p);
}
// Turret slot +0x728: a world locator through sret (NdGameObject::vf_728 is declared void). [V 0x15813d]
static inline Locator Unk_ProcessVf728(Process* p)
{
    typedef Locator (*Fn)(Process*);
    return ((Fn)(*(void***)p)[0x728 / 8])(p);
}
// Turret floats read by slot +0x120 (radians [I]). [V 0x158a06, 0x158a1c, 0x158a6c]
static inline float Unk_TurretFieldA28(const Process* p) { return *(const float*)((const U8*)p + 0xa28); }
static inline float Unk_TurretFieldA2c(const Process* p) { return *(const float*)((const U8*)p + 0xa2c); }
static inline float Unk_TurretFieldA34(const Process* p) { return *(const float*)((const U8*)p + 0xa34); }

// Local z axis of a rotation quaternion, 2 (xz + wy, yz - wx, -(xx + yy), yz - wx) + (0, 0, 1, 0),
// operation for operation as inlined (0x158165, 0x1587bc, 0x158c20). [V]
static inline __m128 Unk_QuatAxisZ(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 qq = _mm_mul_ps(q, q);
    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}
// Local x axis: 2 (-(yy + zz), xy + wz, xz - wy, xy + wz) + (1, 0, 0, 0). [V 0x1588a8]
static inline __m128 Unk_QuatAxisX(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 qq = _mm_mul_ps(q, q);
    const __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat1(qq), UnkV_Splat2(qq)));
    const __m128 c = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 e = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(b, c), e);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_set_ss(1.0f));
}
// q * rsqrt(dot4(q, q)) (no zero guard). [V 0x1584a3]
static inline __m128 Unk_QuatNormalize(__m128 q)
{
    return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
}
// Rotation by `angle` about y: (0, sin(angle / 2), 0, cos(angle / 2)) normalised. [V 0x158446]
static inline __m128 Unk_QuatAboutY(float half)
{
    const __m128 xyz = _mm_mul_ps(_mm_set1_ps(_FSin(half, 0)), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    const __m128 q = _mm_blend_ps(_mm_set1_ps(_FSin(half, 1)), xyz, 7);
    return Unk_QuatNormalize(q);
}
// Degrees in (-180, 180] of an angle in degrees, via fmodf. [V 0x158a35]
static inline float Unk_WrapDegrees(float deg)
{
    float r = fmodf(deg, 360.0f);
    if (-180.0f > r)
        r += 360.0f;
    else if (r > 180.0f)
        r += -360.0f;
    return r;
}
static inline float Unk_Clamp1(float v)
{
    v = v > -1.0f ? v : -1.0f;
    return v < 1.0f ? v : 1.0f;
}

// @func 0x00157600
// Factory: a new controller (0x1a0 bytes).  Callers 0x9f2b0, 0x12fb20.
Unk_TurretController* sub_0157600()
{
    return new Unk_TurretController;
}

// Constructor (inlined in the factory).
Unk_TurretController::Unk_TurretController() : m_hAp(0xffffffff), m_active(false), field_194(0.0f)
{
}

// @func 0x001576f0 sym=_ZN20Unk_TurretControllerD2Ev
// @func 0x00157700 sym=_ZN20Unk_TurretControllerD0Ev
// Destructor: nothing of its own (D0 0x157700 frees the object).
Unk_TurretController::~Unk_TurretController()
{
}

// @func 0x00157710
// Slot +0x20: reset both actions and drop the pack handle.
void Unk_TurretController::CtrlVf20()
{
    m_action18.Reset();
    m_action38.Reset();
    struct { U32 m_value; } h;   // 8-aligned slot: a one-member object
    sub_0898520(&h, NULL);
    m_hAp = h.m_value;
}

// @func 0x00157750
// Slot +0x40: update both actions; while active, aim at the turret of the pack (slot +0x120).
void Unk_TurretController::UpdateStatus()
{
    m_action18.Update(sub_07dcc00(Unk_NavCharProcess(GetCharacter())));
    m_action38.Update(sub_07dcc00(Unk_NavCharProcess(GetCharacter())));
    if (m_active) {
        if (Unk_ActionPack* pAp = (Unk_ActionPack*)sub_0898540(&m_hAp)) {
            if (Process* pTurret = sub_008f3f0(pAp))
                vf_120(pTurret);
        }
    }
}

// @func 0x001577e0 sym=_ZN24Unk_AnimActionController8CtrlVf48Ev
// @func 0x001577f0 sym=_ZN24Unk_AnimActionController8CtrlVf50Ev
// @func 0x00157800 sym=_ZN24Unk_AnimActionController8CtrlVf58Ev
// (inline in Unk_AnimActionController: empty)

// @func 0x00157810
// Slot +0x60: either action is running (m_1c == 1).
bool Unk_TurretController::CtrlVf60() const
{
    return m_action18.m_1c == 1 || m_action38.m_1c == 1;
}

// @func 0x00157820 sym=_ZNK24Unk_AnimActionController8CtrlVf68Ev
// @func 0x00157830 sym=_ZN24Unk_AnimActionController8CtrlVf70Ev
// @func 0x00157840 sym=_ZN24Unk_AnimActionController8CtrlVf78Ev
// @func 0x00157850 sym=_ZN24Unk_AnimActionController8CtrlVf80Ev
// @func 0x00157860 sym=_ZN24Unk_AnimActionController8CtrlVf88EPv
// (inline in Unk_AnimActionController: false / 0 / empty / 0 / 0)

// @func 0x00157870
// Slot +0x90: for a turret pack, the entry frame: the pack's frame, and in its parent space
// either the character's locator (state 0) or the end locator of anim 0x85b4c818 (state
// 0x77271403), whichever is nearer the pack.  False without pOut, for another pack type, or when
// the anim lookup fails.
bool Unk_TurretController::vf_90(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut)
{
    if (!pOut)
        return false;
    if (pAp->m_type != Unk_ActionPack::kTurretActionPack)
        return false;

    void* pAc = sub_07dcc00(Unk_NavCharProcess(GetCharacter()));
    Locator animLoc;
    Locator apLoc = pAp->m_frame.GetLocatorWs();
    const bool ok = sub_09dcc40(pAc, 0x85b4c818, &apLoc, &animLoc, false);
    if (ok) {
        Locator charLoc = Unk_NavCharLocatable(GetCharacter())->m_boundFrame.GetLocatorWs();
        const __m128 dChar = UnkV_HSum3(_mm_mul_ps(_mm_sub_ps(charLoc.m_pos.m, apLoc.m_pos.m),
                                                   _mm_sub_ps(charLoc.m_pos.m, apLoc.m_pos.m)));
        const __m128 dAnim = UnkV_HSum3(_mm_mul_ps(_mm_sub_ps(animLoc.m_pos.m, apLoc.m_pos.m),
                                                   _mm_sub_ps(animLoc.m_pos.m, apLoc.m_pos.m)));
        pOut->Frame() = pAp->m_frame;
        if (_mm_cvtss_f32(dAnim) > _mm_cvtss_f32(dChar)) {
            pOut->field_90 = 0;
            const Locator l = UnkLoc_Untransform(*pAp->m_frame.GetParentSpace(), charLoc);
            pOut->field_60 = l.m_pos;
            pOut->field_70 = l.m_rot;
        } else {
            pOut->field_90 = 0x77271403;
            const Locator l = UnkLoc_Untransform(*pAp->m_frame.GetParentSpace(), animLoc);
            pOut->field_60 = l.m_pos;
            pOut->field_70 = l.m_rot;
        }
    }
    return ok;
}

// @func 0x00157b80
// Slot +0x98: false.
bool Unk_TurretController::vf_98(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut)
{
    return false;
}

// @func 0x00157b90
// Slot +0xa0: true.
bool Unk_TurretController::vf_a0(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut)
{
    return true;
}

// Fade the base layer to `name` with the pack's frame as apReference (0.3 s blends) [I roles].
// Inlined in both branches of Enter (two stack records). [V 0x157c87, 0x157d5b]
static inline void Unk_TurretFadeTo(Unk_AnimStateLayer* pLayer, U32 name, const BoundFrame& apRef)
{
    Unk_AnimFadeParams params;
    params.m_a0 = 0.0f;
    params.m_a4 = 0.3f;
    params.m_a8 = 0.3f;
    params.m_c8 = 4;
    params.m_apRef = apRef;
    params.m_hasApRef = 1;
    params.m_c9_9 = 0;
    sub_09cd0d0(pLayer, name, &params);
}

// @func 0x00157ba0
// Slot +0xa8 'Enter' (the name of the slot in cinematic-controller.cpp): take the parameters,
// fade the base layer to the entry state (m_params.field_90, or 0x23e8fa77 without one), keep a
// handle of the pack, make the character the turret's user, and on an NPC tell its +0x610
// controller (slot +0x90, false).
void Unk_TurretController::Enter(Unk_ActionPack* pAp, const Unk_CinematicParams* pParams)
{
    m_params = *pParams;
    Unk_NavCharacter* pNavChar = GetCharacter();
    Process* pChar = Unk_NavCharProcess(pNavChar);
    Unk_AnimStateLayer* pLayer = sub_09fa100(sub_07dcc00(pChar), kTurretBaseLayer);
    sub_09ce110(pLayer, 2);
    const U32 state = m_params.field_90;
    if (state)
        Unk_TurretFadeTo(pLayer, state, pAp->m_frame);
    else
        Unk_TurretFadeTo(pLayer, 0x23e8fa77, pAp->m_frame);
    U32 h;
    sub_0898520(&h, pAp);
    m_hAp = h;
    if (Process* pTurret = sub_008f3f0(pAp)) {
        sub_06b0740(pTurret, pChar);
        sub_06b2c90(pTurret);
    }
    if (Unk_TypeRecordIsA(pChar->field_38, g_156feb0))
        Unk_Obj610Vf90(Unk_NavChar610Vf40(pChar), false);
    m_active = true;
    field_194 = 0.0f;
}

// @func 0x00157ec0
// Slot +0xb0: leave the turret.  On an NPC whose slot +0x6c0 is false and whose +0x610
// controller's slot +0xa0 is 0, that controller's slot +0x90 (true); release the turret; reset
// the base layer (0xff) if the first action was running; then request state 0xf17aea1 on the
// second action when the layer has it, else fade it to 0x5d2424dc.
void Unk_TurretController::vf_b0(void*)
{
    Unk_NavCharacter* pNavChar = GetCharacter();
    Process* pChar = Unk_NavCharProcess(pNavChar);
    if (Unk_TypeRecordIsA(pChar->field_38, g_156feb0)) {
        void* pObj = Unk_NavChar610Vf40(pChar);
        if (!Unk_ProcessVf6c0(pChar) && Unk_Obj610VfA0(pObj) == 0)
            Unk_Obj610Vf90(pObj, true);
    }
    if (Unk_ActionPack* pAp = (Unk_ActionPack*)sub_0898540(&m_hAp)) {
        if (Process* pTurret = sub_008f3f0(pAp))
            sub_06b0740(pTurret, NULL);
    }
    m_active = false;
    if (m_action18.m_1c == 1)
        sub_09ce110(sub_09fa100(sub_07dcc00(Unk_NavCharProcess(GetCharacter())), kTurretBaseLayer), 0xff);
    void* pAc = sub_07dcc00(Unk_NavCharProcess(GetCharacter()));
    if (sub_09ccfd0(sub_09fad80(pAc), 0xf17aea1))
        m_action38.Request(pAc, 0xf17aea1, 1, NULL, -1.0f);
    else
        m_action38.sub_09c80f0(pAc, 0x5d2424dc, 0.0f, NULL, false, false, 0.3f, 0.3f, 0, 2, 0);
}

// @func 0x00158050 sym=_ZN16Unk_ApController5vf_b8Ev
// @func 0x00158060 sym=_ZN16Unk_ApController5vf_c0Ev
// @func 0x00158070 sym=_ZN16Unk_ApController5vf_c8EP14Unk_ActionPackPK19Unk_CinematicParams
// @func 0x00158080 sym=_ZN16Unk_ApController5vf_d0EP14Unk_ActionPackb
// (inline in Unk_ApController: empty / 0 / 0 / false)

// @func 0x00158090
// Slot +0xd8: empty.
void Unk_TurretController::vf_d8()
{
}

// @func 0x001580a0 sym=_ZN16Unk_ApController5vf_e0Ev
// @func 0x001580b0 sym=_ZNK16Unk_ApController5vf_e8Ev
// @func 0x001580c0 sym=_ZN16Unk_ApController5vf_f0Ev
// (inline in Unk_ApController: 0 / !CtrlVf60() / 0)

// INFERRED: an inlined helper (its `up` slot sits above the caller's locals).
static inline Unk_Vec4 rotationUp(const Unk_Vec4& dir)
{
    Unk_Vec4 up;
    up.m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    return sub_0c6e230(dir, up, true);
}

// @func 0x001580d0
// Slot +0xf8: request state 0xa0c81788 on the first action with the turret's frame turned to
// face along its +0x728 locator's z axis flattened to xz, then state 0x41c84248 with the frame
// of the current anim state.
void Unk_TurretController::vf_f8(Process* pTurret)
{
    BoundFrame stateFrame;
    sub_09ce530(sub_09fad80(sub_07dcc00(Unk_NavCharProcess(GetCharacter()))), &stateFrame);
    BoundFrame frame(static_cast<NdLocatableObject*>(pTurret)->m_boundFrame);
    Unk_Vec4 dir;
    __m128 fwd = _mm_mul_ps(Unk_QuatAxisZ(Unk_ProcessVf728(pTurret).m_rot.m), _mm_setr_ps(1.0f, 0.0f, 1.0f, 0.0f));
    // Q14: the original adds the swapped pair as `vaddps x, swapped, t`.
    dir.m = _mm_mul_ps(fwd, UnkV_RsqrtNR(UnkV_Dot3P(fwd, fwd)));
    const Unk_Vec4 rot = rotationUp(dir);
    frame.sub_0a7c0a0(rot);
    m_action18.Request(sub_07dcc00(Unk_NavCharProcess(GetCharacter())), 0xa0c81788, 1, &frame, -1.0f);
    m_action18.Request(sub_07dcc00(Unk_NavCharProcess(GetCharacter())), 0x41c84248, 1, &stateFrame, -1.0f);
}

// @func 0x001582c0
// Slot +0x100: fade the simple layer 0xf39e5c5f in (mode 1, 1.0, immediately) and play
// 0x2f4d5cc0 on it with default parameters.
void Unk_TurretController::vf_100()
{
    Unk_AnimSimpleLayer* pLayer = sub_09f9d20(sub_07dcc00(Unk_NavCharProcess(GetCharacter())), 0xf39e5c5f);
    sub_09f5120(pLayer, 1.0f, 0.0f, 1);
    Unk_AnimSimplePlayParams params;
    sub_09e1050(pLayer, 0x2f4d5cc0, &params);
}

// @func 0x00158370
// Slot +0x108: request state 0xacacd4c9 on the first action when the layer can take it.
bool Unk_TurretController::vf_108()
{
    if (sub_09cd010(sub_09fad80(sub_07dcc00(Unk_NavCharProcess(GetCharacter()))), 0xacacd4c9)) {
        m_action18.Request(sub_07dcc00(Unk_NavCharProcess(GetCharacter())), 0xacacd4c9, 1, NULL, -1.0f);
        return true;
    }
    return false;
}

// @func 0x001583e0
// Slot +0x110: turn the current state's frame by g_151a114 / 2 about y and request state
// 0x913c4fa9 with it.
void Unk_TurretController::vf_110()
{
    const float range = g_151a114;
    sub_09ce530(sub_09fad80(sub_07dcc00(Unk_NavCharProcess(GetCharacter()))), &m_frame130);
    const Locator loc = m_frame130.GetLocatorWs();
    Unk_Vec4 rot;
    rot.m = UnkQ_Mul(loc.m_rot.m, Unk_QuatAboutY(range * 0.5f));
    m_frame130.sub_0a7c0a0(rot);
    m_action18.Request(sub_07dcc00(Unk_NavCharProcess(GetCharacter())), 0x913c4fa9, 1, &m_frame130, -1.0f);
}

// @func 0x00158590
// Slot +0x118: as slot +0x110 the other way (-g_151a114 / 2), state 0xc50c20e1.
void Unk_TurretController::vf_118()
{
    const float range = g_151a114;
    sub_09ce530(sub_09fad80(sub_07dcc00(Unk_NavCharProcess(GetCharacter()))), &m_frame130);
    const Locator loc = m_frame130.GetLocatorWs();
    Unk_Vec4 rot;
    rot.m = UnkQ_Mul(loc.m_rot.m, Unk_QuatAboutY(range * -0.5f));
    m_frame130.sub_0a7c0a0(rot);
    m_action18.Request(sub_07dcc00(Unk_NavCharProcess(GetCharacter())), 0xc50c20e1, 1, &m_frame130, -1.0f);
}

// @func 0x00158740
// Slot +0x120: aim at the turret.  a = the angle between the turret's z axis and the direction
// from the character to the turret (the character's z axis when they coincide), signed by the
// side of the character's x axis.  In degrees: pitch = turret +0xa28, yaw = wrap(+0xa2c - a),
// turn = wrap(+0xa34 - a).  When idle (slot +0x60 false), a turn beyond g_151a114 / 2 either
// way starts slot +0x118 or +0x110.  The anim control block gets (1 + yaw / 60) / 2 at +0xe4
// and (1 - pitch / 30) / 2 at +0xe8 (both clamped to [-1, 1] first); then sub_0075980 with the
// z axis of the turret's slot +0x728 locator.  Roles [I].
void Unk_TurretController::vf_120(Process* pTurret)
{
    BoundFrame& turretFrame = static_cast<NdLocatableObject*>(pTurret)->m_boundFrame;
    __m128 dir = turretFrame.GetLocatorWs().m_pos.m;
    dir = _mm_sub_ps(dir, Unk_NavCharLocatable(GetCharacter())->m_boundFrame.GetLocatorWs().m_pos.m);
    const __m128 charFwd = Unk_QuatAxisZ(Unk_NavCharLocatable(GetCharacter())->m_boundFrame.GetLocatorWs().m_rot.m);
    dir = UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), charFwd);
    const __m128 charX = Unk_QuatAxisX(Unk_NavCharLocatable(GetCharacter())->m_boundFrame.GetLocatorWs().m_rot.m);
    const __m128 turretFwd = Unk_QuatAxisZ(turretFrame.GetLocatorWs().m_rot.m);
    const float angle = acosf(_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(turretFwd, dir))));
    const __m128 side = UnkV_Dot3(turretFwd, charX);
    const __m128 zero = _mm_setzero_ps();
    const __m128 sign = _mm_or_ps(_mm_and_ps(_mm_cmplt_ps(side, zero), _mm_castsi128_ps(_mm_cvtsi32_si128((int)0xbf800000))),
                                  _mm_and_ps(_mm_cmple_ps(zero, side), _mm_castsi128_ps(_mm_cvtsi32_si128(0x3f800000))));
    const float signedAngle = angle * _mm_cvtss_f32(sign);

    float pitch = 57.29578f * Unk_TurretFieldA28(pTurret);
    float yaw = Unk_WrapDegrees((Unk_TurretFieldA2c(pTurret) - signedAngle) * 57.29578f);
    const float turn = Unk_WrapDegrees((Unk_TurretFieldA34(pTurret) - signedAngle) * 57.29578f);
    pitch = Unk_Clamp1(pitch / 30.0f);
    yaw = Unk_Clamp1(yaw / 60.0f);

    if (!CtrlVf60()) {
        const float turnRad = turn * 0.0174532924f;
        const float range = g_151a114;
        if (turnRad > range * 0.5f)
            vf_118();
        else if (range * -0.5f > turnRad)
            vf_110();
    }

    Unk_AnimCtrl40* p40 = (Unk_AnimCtrl40*)sub_09f9630(sub_07dcc00(Unk_NavCharProcess(GetCharacter())));
    p40->field_e4 = (1.0f + yaw) * 0.5f;
    p40->field_e8 = (1.0f - pitch) * 0.5f;

    const U32 state = sub_09cd890(sub_09fad80(sub_07dcc00(Unk_NavCharProcess(GetCharacter()))));
    Process* pChar = Unk_NavCharProcess(GetCharacter());
    const Locator turretLoc = Unk_ProcessVf728(pTurret);
    Unk_Vec4 turretDir;
    turretDir.m = Unk_QuatAxisZ(turretLoc.m_rot.m);
    sub_0075980(&field_194, pChar, turretDir, state == 0x23e8fa77);
}

// @func 0x00158ca0
// Slot +0x128: the base layer's current state is one of the six turret states.
bool Unk_TurretController::vf_128()
{
    switch (sub_09cd890(sub_09fad80(sub_07dcc00(Unk_NavCharProcess(GetCharacter()))))) {
    case 0x23e8fa77:
    case 0x41c3650d:
    case 0x77271403:
    case 0xb1308152:
    case 0xc446b42e:
    case 0xd0a5678d:
        return true;
    default:
        return false;
    }
}
