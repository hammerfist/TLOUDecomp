// t1ps4/src/game/ai/query/throw-probe.cpp (TU 260, 0x22fb30..0x232527, 13 functions).
// Reconstruction by opus-night.  Path from the assert strings 'IsFinite(currentPoint)' (function
// GetArcPoint, line 0x1bb) and the file string of sub_0230d70 / sub_022fd30.
//
// Throw arcs for NPC throws.  sub_0230d70 computes a throw: the release point from the throw
// animation (pTarget->m_68, or 0xfccd6c3d in cover) channels 0x1bffbc8b / 0x76655cc5 and the
// align channel 0xeb87513f, the target point from the entity (sub_020cc60 / sub_020b6c0, ahead on
// the target NPC's path when it moves), and fills an arc (Unk_ThrowArc) and optionally the
// pick-up/throw controller parameters.  The arc is sampled by GetArcPoint (sub_02321e0) with
// sub_0232150 points.  Two static probe descriptions (g_1586ae0, built once by sub_022fb50) are
// probed per NPC by sub_022fd30 (the per-NPC throw probe object constructed by sub_022fce0 in
// Npc::Npc).
//
//
// Names with image evidence: GetArcPoint (assert function).  Everything else is a placeholder.
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/assert.h"
#include "unk/process.h"           // Process, Unk_ProcessFromHandle, Unk_TypeRecordIsA
#include "unk/bound-frame.h"       // BoundFrame, Locator, UnkQ_*
#include "unk/simd-vec.h"
#include "unk/game-object.h"       // Character, sub_07dcc00
#include "unk/game-ai.h"           // Unk_AiEntity, throw probe types, sub_00c81c0, sub_00ae460
#include "unk/ai-controller.h"     // Unk_NavCharacter, sub_086b860, sub_0867170
#include "unk/nav.h"               // Unk_PathWaypoints, sub_0878740
#include "unk/anim-layer.h"        // Unk_9f99e0_Entry, sub_09f99e0, sub_09dc5f0, sub_09dc800
#include "unk/game-weapon.h"       // sub_06b9670
#include "unk/ndlib-util.h"        // sub_0be8750
#include "unk/player-tu0875-extra.h"   // sub_0873a20

#define THROW_PROBE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/query/throw-probe.cpp"
#define PATH_WAYPOINTS_FILE "../../shared/src\\gamelib/gameplay/nav/path-waypoints.h"

template <typename Fn>
static inline Fn Unk_Slot(const void* p, size_t offset)
{
    return (*(Fn* const*)p)[offset / sizeof(void*)];
}

static inline Unk_NavCharacter* Unk_AsNav(void* p) { return (Unk_NavCharacter*)p; }

// Character slot +0x850: the action pack the NPC is at [I] (as in behavior-scavenge.cpp).
static inline const Unk_ActionPack* Unk_CharActionPack(Character* pChar)
{
    return Unk_Slot<const Unk_ActionPack* (*)(Character*)>(pChar, 0x850)(pChar);
}

// Horizontal (x, z) direction of v, or +z when its squared length is at most 1e-30. [V 0x2312a2]
static inline __m128 Unk_DirXZOrZ(__m128 v)
{
    v = _mm_blend_ps(v, _mm_setzero_ps(), 0xa);
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}
// Direction of v, or 0 when its squared length is at most 1e-30.
static inline __m128 Unk_DirOrZero(__m128 v)
{
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setzero_ps());
}

// Clamp to [0, 1] and scale to a byte (maxss/minss then truncation). [V 0x231464]
static inline U8 Unk_ColorByte(float f)
{
    f = f > 0.0f ? f : 0.0f;
    f = f < 1.0f ? f : 1.0f;
    return (U8)(I32)(f * 255.0f);
}
static inline U32 Unk_PackColor(const Unk_Vec4& c)
{
    union { U8 b[4]; U32 u; } r;
    r.b[3] = Unk_ColorByte(c.m[3]);
    r.b[0] = Unk_ColorByte(c.m[0]);
    r.b[1] = Unk_ColorByte(c.m[1]);
    r.b[2] = Unk_ColorByte(c.m[2]);
    return r.u;
}

// The rotation matrix of conj(q) with the translation InvRotate(q, -p): the matrix of the
// inverse of the locator (p, q), as inlined at 0x231ec0..0x232013.
static inline Unk_Mat44 Unk_InverseLocatorMatrix(__m128 p, __m128 q)
{
    __m128 t = UnkQ_InvRotate(q, _mm_sub_ps(_mm_setzero_ps(), p));
    __m128 c = UnkQ_Conj(q);
    __m128 c2 = _mm_add_ps(c, c);
    __m128 sq = _mm_mul_ps(c, c2);
    __m128 w2 = UnkV_Splat3(c2);
    __m128 cyzx = _mm_permute_ps(c, 9);
    __m128 czxy = _mm_permute_ps(c, 0x12);
    __m128 diag = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)), _mm_permute_ps(sq, 0x12));
    __m128 a = _mm_add_ps(_mm_mul_ps(czxy, c2), _mm_mul_ps(cyzx, w2));
    __m128 b = _mm_sub_ps(_mm_mul_ps(cyzx, c2), _mm_mul_ps(czxy, w2));
    a = _mm_blend_ps(a, _mm_setzero_ps(), 8);
    b = _mm_blend_ps(b, _mm_setzero_ps(), 8);
    diag = _mm_blend_ps(diag, _mm_setzero_ps(), 8);
    Unk_Mat44 m;
    m.row[0] = _mm_blend_ps(_mm_blend_ps(a, diag, 1), b, 4);
    m.row[1] = _mm_blend_ps(_mm_blend_ps(diag, b, 1), a, 4);
    m.row[2] = _mm_blend_ps(_mm_blend_ps(b, a, 1), diag, 4);
    m.row[3] = _mm_blend_ps(t, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    return m;
}

// ---------------------------------------------------------------------------
// Debug text label (vtables 0x14966c8 / 0x14966e0), constructed on the stack by sub_0230d70 and
// never drawn there.  An inline class emitted out of line in this TU; TU 513 has its own copy
// (0x4f0590, PlayerProbe::Label).  File-local view [I] (player-strafe-state.h declares the
// constructor as the free function sub_02323a0).
// ---------------------------------------------------------------------------
class Unk_DebugLabelBase
{
public:
    Unk_DebugLabelBase(const Unk_Vec4& pos, const U32& color, float scale)
        : m_pos(pos), m_color(color), m_scale(scale), m_flag(false) {}
    virtual const char* GetText() = 0;   // slot 0, pure (0x1086010)

    Unk_Vec4 m_pos;     // +0x10
    U32      m_color;   // +0x20
    float    m_scale;   // +0x24
    bool     m_flag;    // +0x28
};

class Unk_DebugLabel : public Unk_DebugLabelBase
{
public:
    Unk_DebugLabel(const Unk_Vec4& pos, const U32& color, float scale, const char* fmt, ...);
    virtual const char* GetText();

    char m_text[0x100];   // +0x29
};

// ---------------------------------------------------------------------------
// File-local layouts [I] (behavior-throw.cpp keeps its own view of the description, Unk_ThrowTarget).
// ---------------------------------------------------------------------------
// Throw probe description (0x80 bytes, two static instances at 0x1586ae0).
struct Unk_ThrowProbeInput
{
    BoundFrame m_frame;    // +0x00 [V 0x2311d8] frame of the throw when m_60
    bool       m_60;       // +0x60 [V] use m_frame
    U32        m_64;       // +0x64 [V 0x22fbc4] sub_0be8750(0x82a8f6ea, i, true); not read here
    StringId32 m_68;       // +0x68 [V] throw animation
    I32        m_6c;       // +0x6c [V] passed to sub_00ae460
    float      m_70;      // +0x70 [V] the arc ends this far short of the target
    float      m_74;      // +0x74 [V] copied to Unk_ThrowArc::m_step
    float      m_78;      // +0x78 [V] copied to Unk_ThrowArc::m_speed
    bool       m_7c;       // +0x7c [V] valid with any entity process

    Unk_ThrowProbeInput() : m_60(false), m_64(0), m_68(0), m_6c(0), m_70(0.0f), m_74(4.0f), m_78(16.0f), m_7c(false) {}
    Unk_ThrowProbeInput(U32 id, StringId32 anim)
        : m_60(false), m_64(id), m_68(anim), m_6c(0), m_70(0.0f), m_74(2.0f), m_78(16.0f), m_7c(true) {}
};

// Throw arc (output of sub_0230d70, input of GetArcPoint / sub_0232150).
struct Unk_ThrowArc
{
    Unk_Vec4 m_start;   // +0x00 [V] throw point
    Unk_Vec4 m_end;     // +0x10 [V] end point
    U8       pad_20[8];
    float    m_speed;   // +0x28 [V 0x2321f6] launch speed (sub_06b9670)
    float    m_step;    // +0x2c [V 0x232195] sample spacing
};

// The NPC's throw probe (constructed in Npc::Npc by sub_022fce0).  Two 0x40-byte slots, a sphere
// cast job at +0x80, the current slot at +0x150.
class Unk_NpcThrowProbe
{
public:
    struct Slot
    {
        U8   pad_00[0x30];
        bool m_active;     // +0x30 [V 0x22fcef]
        U8   pad_31[0xf];
    };
    Unk_NpcThrowProbe();
    void sub_022fd10();

    Slot              m_slots[2];   // +0x00
    Unk_SphereCastJob m_job;        // +0x80 [V 0x22fce8]
    U16               m_current;    // +0x150 [V] 0xffff: none
};

void                 sub_022fb50();
Unk_ThrowProbeInput* sub_022fb30();
I32                  sub_022fcc0();
float                sub_022fcd0();
I32                  sub_0232150(const Unk_ThrowArc* pArc);
Unk_Vec4             GetArcPoint(const Unk_ThrowArc* pArc, float t);

// ---------------------------------------------------------------------------
// Static data
// ---------------------------------------------------------------------------
// @func 0x00232480 sym=_GLOBAL__sub_I_throw_probe.cpp
// Static initialiser: the five words of g_1586ac0 (the same 0, 150, 300, 300 as other TUs, then an
// animation id) and the two descriptions g_1586ae0, default constructed.
// 0x1586ac0: five words written by the initialiser; only +0x10 (an animation id) is read here.
struct Unk_ThrowProbeStatics
{
    U32        m_00;       // +0x00 0
    U32        m_04;       // +0x04 150
    U32        m_08;       // +0x08 300
    U32        m_0c;       // +0x0c 300
    StringId32 m_animId;   // +0x10 0xd331846f [V 0x22fb87]
    Unk_ThrowProbeStatics() : m_00(0), m_04(0x96), m_08(0x12c), m_0c(0x12c), m_animId(0xd331846f) {}
};
static Unk_ThrowProbeStatics g_1586ac0;
static Unk_ThrowProbeInput   g_1586ae0[2];   // the two probe descriptions
static bool                  g_1586be0;      // set once they are built

// @func 0x0022fb30
// The probe descriptions (built on first use).  Callers 0xb75f0, 0xb7a30.
Unk_ThrowProbeInput* sub_022fb30()
{
    sub_022fb50();
    return g_1586ae0;
}

// @func 0x0022fb50
// Build the two probe descriptions once: names sub_0be8750(0x82a8f6ea, 0 / 1, true), the
// animation g_1586ac0.m_animId.
void sub_022fb50()
{
    if (g_1586be0)
        return;
    g_1586ae0[0] = Unk_ThrowProbeInput(sub_0be8750(0x82a8f6ea, 0, true), g_1586ac0.m_animId);
    g_1586ae0[1] = Unk_ThrowProbeInput(sub_0be8750(0x82a8f6ea, 1, true), g_1586ac0.m_animId);
    g_1586be0 = true;
}

// @func 0x0022fcc0
// The number of probe descriptions (after building them).  Tail-called by 0xb7520.
I32 sub_022fcc0()
{
    sub_022fb50();
    return 2;
}

// @func 0x0022fcd0
// Caller 0x16e910 (pick-up controller).
float sub_022fcd0()
{
    return 16.0f;
}

// @func 0x0022fce0 sym=_ZN17Unk_NpcThrowProbeC2Ev
// Constructor of the NPC's throw probe (in Npc::Npc): the sphere cast job at +0x80, both slots
// idle, no current slot.
Unk_NpcThrowProbe::Unk_NpcThrowProbe()
{
    m_slots[0].m_active = false;
    m_slots[1].m_active = false;
    m_current = 0xffff;
}

// @func 0x0022fd10
// Reset: both slots idle, no current slot.  No callers.
void Unk_NpcThrowProbe::sub_022fd10()
{
    m_slots[0].m_active = false;
    m_slots[1].m_active = false;
    m_current = 0xffff;
}

// @func 0x00230d70
// Compute a throw at pEntity.  False without an entity process, when the entity is not valid
// for the throw (byte +0x1fd bit 0, or only the process when pTarget->m_7c), or without the
// throw animation.  Otherwise:
//  * aim point: sub_020b6c0 of the entity position; for a moving NPC with a path, the path point
//    2 or 4 (horizontal speed above 2) along it;
//  * animation: pTarget->m_68, or 0xfccd6c3d with the cover flag (+0xc4 == 0) at a cover pack;
//    phase sub_016c130 (0.5 without);
//  * entry / release locators: from the align channel relative to pTarget->m_frame when
//    pTarget->m_60, else derived from the channels (see the branches); the throw point is the
//    hand channel 0x1bffbc8b at release;
//  * the target is the entity point sub_00ae460 offset to the aim point; the arc ends
//    pTarget->m_70 short of it, towards the throw point.
// pCtrlParams (may be NULL) receives the animation, the NPC frame, the entry frame, the phase
// and the target.
bool sub_0230d70(Character* pNpc, Unk_AiEntity* pEntity, const void* pTargetRaw, void* pOutRaw, void* pCtrlRaw)
{
    const Unk_ThrowProbeInput* pTarget = (const Unk_ThrowProbeInput*)pTargetRaw;
    Unk_ThrowArc* pOut = (Unk_ThrowArc*)pOutRaw;
    Unk_PickUpParams* pCtrl = (Unk_PickUpParams*)pCtrlRaw;

    Process* pProc = pEntity ? Unk_ProcessFromHandle(pEntity->field_38.m_pRec, pEntity->field_38.m_id) : NULL;
    bool valid;
    if (pTarget->m_7c) {
        valid = pProc != NULL;
    } else {
        if (pEntity == NULL)
            return false;
        valid = *((const U8*)pEntity + 0x1fd) & 1;   // [V 0x230e5b]
    }
    if (pProc == NULL || !valid)
        return false;

    Unk_Vec4 entPos = sub_020cc60(pEntity);
    Unk_Vec4 aimPos = sub_020b6c0(pEntity, entPos);
    if (Unk_TypeRecordIsA(pProc->field_38, g_156feb0)) {
        const Unk_PathWaypoints* pPath = (const Unk_PathWaypoints*)sub_086b860(Unk_AsNav(pProc));
        if (sub_0867170(Unk_AsNav(pProc)) && pPath) {
            // Inlined GetWaypointCount (path-waypoints.h line 0x26).
            I32 count = *(const I32*)pPath;
            RECON_ASSERT((U32)count <= Unk_PathWaypoints::kMaxCount, "m_count >= 0 && m_count <= kMaxCount",
                         PATH_WAYPOINTS_FILE, "GetWaypointCount", 0x26);
            count = *(const I32*)pPath;
            if (count > 0 && (U32)count <= Unk_PathWaypoints::kMaxCount) {
                static const float kAhead[2] = { 2.0f, 4.0f };   // 0x10b74e0
                __m128 v = ((const Unk_Vec4*)((const U8*)pProc + 0x230))->m;   // velocity [V]
                v = _mm_mul_ps(v, v);
                float speed = _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(v), UnkV_Splat2(v))));
                aimPos = pPath->sub_0897b70(kAhead[speed > 2.0f]);
            }
        }
    }

    StringId32 animId = pTarget->m_68;
    bool coverFlag;
    if (*((const U8*)pNpc + 0x494) & 2) {
        coverFlag = false;
    } else if (sub_00c81c0(Unk_CharActionPack(pNpc)) != NULL) {
        const Unk_ActionPack* pAp = Unk_CharActionPack(pNpc);
        animId = 0xfccd6c3d;
        coverFlag = *(const U32*)((const U8*)pAp + 0xc4) == 0;
    } else {
        coverFlag = false;
    }
    const Unk_9f99e0_Entry* pAnim = sub_09f99e0(sub_07dcc00(pNpc), animId);
    if (pAnim == NULL)
        return false;

    Locator entry(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    Locator release(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    Unk_Vec4 base = pNpc->m_boundFrame.m_loc.m_pos;
    if (const Unk_CoverActionPack* pCover = sub_00c81c0(Unk_CharActionPack(pNpc))) {
        Unk_Vec4 half = _mm_set1_ps(0.5f);
        base = sub_0878740((const Unk_ActionPack*)pCover, half);
    }
    U32 skelId = Unk_Slot<U32 (*)(Character*, I32)>(pNpc, 0x2c0)(pNpc, 0);
    const BoundFrame* pFrame = pTarget->m_60 ? &pTarget->m_frame : NULL;
    const float* pPhase = sub_016c130(pAnim);
    float phase = pPhase ? *pPhase : 0.5f;

    Locator hand;      // channel 0x1bffbc8b
    Locator handRef;   // channel 0x76655cc5
    Unk_Vec4 throwPos;
    if (sub_09dc5f0(skelId, pAnim, 0x1bffbc8b, &hand, coverFlag, false, 0, phase) &&
        sub_09dc5f0(skelId, pAnim, 0x76655cc5, &handRef, coverFlag, false, 0, phase)) {
        if (pFrame != NULL) {
            Locator ws = ((BoundFrame*)pFrame)->GetLocatorWs();
            sub_09dc800(skelId, pAnim, &ws, 0xeb87513f, &entry, coverFlag, 0.0f);
            Locator ws2 = ((BoundFrame*)pFrame)->GetLocatorWs();
            sub_09dc800(skelId, pAnim, &ws2, 0xeb87513f, &release, coverFlag, phase);
            throwPos = _mm_add_ps(UnkQ_Rotate(release.m_rot.m, hand.m_pos.m), release.m_pos.m);
        } else {
            Unk_Vec4 zero = _mm_setzero_ps();
            Unk_Vec4 eps = _mm_set1_ps(0.1f);
            Unk_Vec4 refPos = handRef.m_pos;
            if (sub_06e0110(refPos, zero, eps)) {
                // The reference channel sits at the origin: face the aim point horizontally.
                Unk_Vec4 dir = Unk_DirXZOrZ(_mm_sub_ps(aimPos.m, base.m));
                Unk_Vec4 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
                Unk_Vec4 q = sub_0c6e230(dir, up, true);
                entry.m_pos = base;
                entry.m_rot = q;
                release.m_pos = _mm_add_ps(base.m, UnkQ_Rotate(q.m, handRef.m_pos.m));
                release.m_rot = UnkQ_Mul(q.m, handRef.m_rot.m);
                throwPos = _mm_add_ps(release.m_pos.m, UnkQ_Rotate(release.m_rot.m, hand.m_pos.m));
            } else {
                // Place the NPC so that the reference channel's forward axis points at the aim
                // point (law of sines on the horizontal triangle).
                __m128 refXZ = _mm_blend_ps(_mm_setzero_ps(), handRef.m_pos.m, 5);
                __m128 r = handRef.m_rot.m;
                __m128 rx = UnkV_Splat0(r), ry = UnkV_Splat1(r), rz = UnkV_Splat2(r), rw = UnkV_Splat3(r);
                __m128 rr = _mm_mul_ps(r, r);
                __m128 fwd = _mm_unpackhi_ps(
                    _mm_unpackhi_ps(_mm_add_ps(_mm_mul_ps(rx, rz), _mm_mul_ps(rw, ry)),
                                    _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(rr), UnkV_Splat1(rr)))),
                    _mm_sub_ps(_mm_mul_ps(ry, rz), _mm_mul_ps(rw, rx)));
                fwd = _mm_add_ps(_mm_add_ps(fwd, fwd), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
                Unk_Vec4 fwdXZ = _mm_blend_ps(fwd, _mm_setzero_ps(), 0xa);
                __m128 baseY = _mm_blend_ps(_mm_setzero_ps(), base.m, 2);
                Unk_Vec4 aimFlat = _mm_blend_ps(aimPos.m, base.m, 2);   // aim point at the NPC's height
                float refLen = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(refXZ, refXZ)));
                Unk_Vec4 negRef = _mm_sub_ps(_mm_setzero_ps(), refXZ);
                Unk_Vec4 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
                float angle = sub_0c6fd60(negRef, fwdXZ, up) * 0.017453292f;
                float absAngle = fabsf(angle);
                float s = sinf(angle);
                Unk_Vec4 offset;
                if (fabsf(s) > 1.17549435e-38f) {
                    __m128 d = _mm_sub_ps(base.m, aimFlat.m);
                    float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
                    float inv = _mm_cvtss_f32(UnkV_RecipNR(_mm_set_ss(dist)));
                    float a = fabsf(asinf(s * inv * refLen));
                    float turn = (3.14159274f - a) - absAngle;
                    float sign = angle >= 0.0f ? 1.0f : -1.0f;
                    Unk_Vec4 turnVec = _mm_set1_ps(sign * turn);
                    Unk_Vec4 rel = _mm_sub_ps(aimFlat.m, base.m);
                    Unk_Vec4 p = sub_0c6ff60(rel, up, *(const float*)&turnVec.m);
                    offset = _mm_mul_ps(Unk_DirOrZero(p.m), _mm_set1_ps(refLen));
                } else {
                    float sign = absAngle > 3.14159274f ? 1.0f : -1.0f;
                    offset = _mm_mul_ps(_mm_set1_ps(refLen * sign), Unk_DirOrZero(_mm_sub_ps(aimFlat.m, base.m)));
                }
                base = _mm_add_ps(base.m, offset.m);
                Unk_Vec4 dir = Unk_DirOrZero(_mm_sub_ps(aimFlat.m, base.m));
                Unk_Vec4 q = sub_0c6e230(dir, up, true);
                release.m_pos = base;
                release.m_rot = q;
                Unk_Vec4 handOffset = UnkQ_Rotate(q.m, hand.m_pos.m);
                Unk_Mat44 inv = Unk_InverseLocatorMatrix(handRef.m_pos.m, handRef.m_rot.m);
                Unk_Vec4 invRot;
                sub_0cd1060(&invRot, inv);
                // Entry: the release frame times the inverse reference locator, at the NPC's height.
                __m128 p = _mm_add_ps(UnkQ_Rotate(q.m, inv.row[3].m), base.m);
                entry.m_rot = UnkQ_Mul(q.m, invRot.m);
                entry.m_pos = _mm_or_ps(_mm_blend_ps(p, _mm_setzero_ps(), 2), baseY);
                if (g_15761d0[0x27]) {
                    Unk_Vec4 color = sub_0873a20(pAnim->field_18, 1.0f);   // result unused
                    (void)color;
                }
                throwPos = _mm_add_ps(handOffset.m, base.m);
            }
        }
    } else {
        // Without the channels: face the aim point horizontally from the base point; the hand
        // is at (-0.4, 1.6, 0) in that frame.
        Unk_Vec4 dir = Unk_DirXZOrZ(_mm_sub_ps(aimPos.m, base.m));
        Unk_Vec4 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        Unk_Vec4 q = sub_0c6e230(dir, up, true);
        entry.m_pos = base;
        release.m_pos = base;
        entry.m_rot = q;
        release.m_rot = q;
        throwPos = _mm_add_ps(base.m, UnkQ_Rotate(q.m, _mm_setr_ps(-0.4f, 1.6f, 0.0f, 1.6f)));
    }

    if (g_15761d0[0x27]) {
        // Debug labels, built and dropped (the draw calls are compiled out).
        Unk_Vec4 color = sub_0873a20(pAnim->field_18, 1.0f);
        U32 c0 = Unk_PackColor(color);
        Unk_DebugLabel entryLabel(entry.m_pos, c0, 0.8f, "%s entry", pAnim->field_00);
        U32 c1 = Unk_PackColor(color);
        Unk_DebugLabel releaseLabel(release.m_pos, c1, 0.8f, "%s release", pAnim->field_00);
    }

    Locator procLoc = ((Character*)pProc)->m_boundFrame.GetLocatorWs();
    Unk_Vec4 procPos = procLoc.m_pos;
    Unk_Vec4 hit = sub_00ae460(pNpc, pProc, pTarget->m_6c, true);
    Unk_Vec4 target = _mm_add_ps(_mm_sub_ps(hit.m, procPos.m), aimPos.m);
    if (pCtrl) {
        pCtrl->field_00 = pTarget->m_68;
        pCtrl->Frame10() = pNpc->m_boundFrame;
        pCtrl->Frame70() = pCtrl->Frame10();
        pCtrl->Frame70().SetLocatorWs(entry);
        pCtrl->field_d0 = phase;
        pCtrl->field_e0 = target;
    }
    pOut->m_start = throwPos;
    __m128 back = UnkV_NormalizeOr(_mm_sub_ps(throwPos.m, target.m),
                                   UnkV_Dot3(_mm_sub_ps(throwPos.m, target.m), _mm_sub_ps(throwPos.m, target.m)),
                                   _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    pOut->m_end = _mm_add_ps(target.m, _mm_mul_ps(back, _mm_set1_ps(pTarget->m_70)));
    pOut->m_step = pTarget->m_74;
    pOut->m_speed = pTarget->m_78;
    return true;
}

// @func 0x00232150
// Number of points to sample the arc with: one per m_step of the straight distance, rounded
// up, plus one; at least 2.  No callers (inlined into sub_022fd30).
I32 sub_0232150(const Unk_ThrowArc* pArc)
{
    __m128 d = _mm_sub_ps(pArc->m_end.m, pArc->m_start.m);
    float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    __m128 q = _mm_set_ss(dist / pArc->m_step);
    I32 n = (I32)_mm_cvtss_f32(_mm_round_ss(q, q, 0xa)) + 1;   // ceil (vroundss 0xa)
    return n > 1 ? n : 2;
}

// @func 0x002321e0
// Name: GetArcPoint [string-evidence: assert function, line 0x1bb].  The point of the arc at
// fraction t of its flight time: launch velocity sub_06b9670 (speed m_speed), flight time the
// straight distance over the horizontal speed (0.5 when that is 0), gravity 9.8.
Unk_Vec4 GetArcPoint(const Unk_ThrowArc* pArc, float t)
{
    Unk_Vec4 accel = _mm_setzero_ps();
    Unk_Vec4 vel = sub_06b9670(pArc->m_start, &pArc->m_end, &accel, pArc->m_speed);
    __m128 h = _mm_blend_ps(vel.m, _mm_setzero_ps(), 0xa);
    float hSpeed = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(h, h)));
    __m128 start = pArc->m_start.m;
    float time;
    if (hSpeed > 0.0f) {
        __m128 d = _mm_sub_ps(pArc->m_end.m, start);
        time = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))) / hSpeed;
    } else {
        time = 0.5f;
    }
    float x = time * t;
    __m128 p = _mm_add_ps(start, _mm_mul_ps(vel.m, _mm_set1_ps(x)));
    p = _mm_add_ps(p, _mm_mul_ps(_mm_set1_ps(x * x * 0.5f * 9.8f), _mm_setr_ps(0.0f, -1.0f, 0.0f, -1.0f)));
    Unk_Vec4 currentPoint = p;
    __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    RECON_ASSERT(_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(_mm_permute_ps(p, 0xa4), inf), inf)) == 0,
                 "IsFinite(currentPoint)", THROW_PROBE_FILE, "GetArcPoint", 0x1bb);
    return currentPoint;
}

// @func 0x002323a0 sym=_ZN14Unk_DebugLabelC2ERK8Unk_Vec4RKjfPKcz
Unk_DebugLabel::Unk_DebugLabel(const Unk_Vec4& pos, const U32& color, float scale, const char* fmt, ...)
    : Unk_DebugLabelBase(pos, color, scale)
{
    m_text[0] = 0;
    if (fmt) {
        va_list args;
        va_start(args, fmt);
        vsnprintf(m_text, 0xff, fmt, args);
        va_end(args);
        m_text[0xff] = 0;
    }
}

// @func 0x00232470
const char* Unk_DebugLabel::GetText()
{
    return m_text;
}

#include "unk/ndphys.h"
#include "unk/ai-ray.h"
class Unk_RayCaster;
Unk_Ray* ray260(Unk_RayCaster*,U32) asm("_ZN13Unk_RayCaster6GetRayEj");
void sphereOpen260(Unk_CastJob*,U32,U32,U32,U32,void*,I32) asm("_ZN16Unk_958SphereJob4OpenEjjjjPvi");


// @func 0x0022fd30
void sub_022fd30(void* p,Character* npc)
{
    auto probe=(Unk_NpcThrowProbe*)p;
    auto count=Unk_Slot<U32(*)(Character*)>(npc,0xda8)(npc);
    if(!count) return;
    auto getRay=[&](U32 i) {
        auto caster=*(Unk_RayCaster**)((U8*)npc+0xf38);
        RECON_ASSERT(caster,"m_pRayCaster",".\\game/ai/agent/npc.h","GetRayCaster",0x306);
        return ray260(caster,i);
    };
    Unk_Ray* lower[]={getRay(16),getRay(18)};
    Unk_Ray* upper[]={getRay(17),getRay(19)};
    auto entity=sub_009c740(npc);
    auto target=entity?Unk_ProcessFromHandle(entity->field_38.m_pRec,entity->field_38.m_id):nullptr;
    auto job=(Unk_CastJob*)&probe->m_job;
    auto input=[&](U32 id){return Unk_Slot<Unk_ThrowProbeInput(*)(Character*,U32)>(npc,0xdb0)(npc,id);};
    auto cancel=[&](U32 id){Unk_Slot<void(*)(Character*,U32)>(npc,0xdb8)(npc,id);};
    auto color=[&](U32 id) {
        auto anim=sub_07dcc00((NdGameObject*)npc);
        auto animId=sub_09f9960(anim,input(id).m_68).m_animId;
        sub_0873a20(animId,1);
        return animId;
    };
    auto hitsTarget=[&](Unk_Ray* ray) {
        if(!target || !ray->m_hit || !ray->GetHitBody()) return false;
        auto& h=*(Unk_ProcessHandle*)((U8*)ray->GetHitBody()+0x88);
        return Unk_ProcessFromHandle(h.m_pRec,h.m_id)==target;
    };
    auto& next=*(U32*)((U8*)p+0x154);
    for(U32 i=0;i<2;++i) {
        auto& state=probe->m_slots[i];
        auto& arc=*(Unk_ThrowArc*)&state;
        auto& id=*(U32*)((U8*)&state+0x20);
        auto& sample=*(I16*)((U8*)&state+0x24);
        auto& clear=*(bool*)((U8*)&state+0x31);
        auto calculate=[&](Unk_ThrowArc* result) {
            auto desc=input(id);
            if(sub_0230d70(npc,entity,&desc,result,nullptr)) return true;
            cancel(id);
            return false;
        };
        bool restart=!state.m_active;
        if(!restart) {
            id%=count;
            Unk_ThrowArc current;
            restart=!calculate(&current) || !sub_06e0110(arc.m_start,arc.m_start,Unk_Vec4(_mm_set1_ps(.1f))) ||
                    fabsf(arc.m_speed-current.m_speed)>.1f;
        }
        if(!restart) {
            if(probe->m_current==i && sub_0937210(job)) {
                ((ICollCastJob*)job)->sub_0927f80();
                if(sub_09377f0(job,0)) {
                    cancel(id);
                    restart=true;
                } else clear=true;
                if(g_15761d0[0x27]) {
                    color(id);
                    sub_09376d0(job,0);
                    sub_09376f0(job,0);
                    sub_0937710(job,0);
                    if(clear) sub_09376f0(job,0);
                    else sub_0937a60(job,0,0);
                }
                probe->m_current=0xffff;
            }
            if(lower[i]->m_hasResult) {
                bool reached=hitsTarget(lower[i]) && hitsTarget(upper[i]);
                bool blocked=(lower[i]->m_hit || upper[i]->m_hit) && !reached;
                if(blocked) {
                    cancel(id);
                    restart=true;
                    if(g_15761d0[0x27]) sub_0873a20(color(id),1);
                } else if(!reached && sample<sub_0232150(&arc)-1) ++sample;
                else if(clear) {
                    Unk_Slot<void(*)(Character*,U32,const Unk_Vec4*)>(npc,0xdc0)(npc,id,&arc.m_end);
                    restart=true;
                    if(g_15761d0[0x27]) sub_0873a20(color(id),1);
                }
            }
        }
        if(restart) {
            if(probe->m_current==i) probe->m_current=0xffff;
            sample=1;
            id=next++%count;
            clear=false;
            if(!calculate(&arc)) {
                state.m_active=false;
                continue;
            }
        }
        float steps=float(sub_0232150(&arc)-1);
        auto start=GetArcPoint(&arc,(sample-1)/steps);
        auto end=GetArcPoint(&arc,sample/steps);
        auto set=[&](Unk_Ray* ray,float y) {
            auto offset=_mm_setr_ps(0,y,0,y);
            ray->SetSourcePosWs(Unk_Vec4(start.m+offset));
            ray->SetDestPosWs(Unk_Vec4(end.m+offset));
            ray->m_enabled=true;
        };
        set(lower[i],-.2f);
        set(upper[i],.2f);
        state.m_active=true;
        if((probe->m_current==0xffff || probe->m_current==i) && !clear) {
            Unk_Vec4 accel=_mm_setzero_ps();
            auto velocity=sub_06b9670(arc.m_start,&arc.m_end,&accel,arc.m_speed);
            sphereOpen260(job,1,1,0,0,nullptr,0);
            auto dir=Unk_DirOrZero(velocity.m);
            Unk_Vec4 dest=arc.m_start.m+dir+dir;
            sub_0937240(job,0,&arc.m_start,&dest);
            sub_09372b0(job,0,.2f);
            Unk_ProcessHandle ignore={};
            sub_09372e0(job,0x10001a,0,&ignore);
            sub_09370e0(job,"",0,"",1);
            probe->m_current=i;
        }
        if(g_15761d0[0x27]) color(id);
    }
}
