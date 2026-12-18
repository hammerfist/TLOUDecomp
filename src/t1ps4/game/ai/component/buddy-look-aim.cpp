// t1ps4/src/game/ai/component/buddy-look-aim.cpp (TU 231, 0x1d2d90..0x1d4a59, 24 functions).
// Reconstruction by o55-gaic-2.  Path from the assert strings ('pNpc' in Evaluate / Update).
//
// Where a buddy NPC looks and aims.  Two parts:
//  * Unk_BuddyLookAimMode (vt_1495298), a look/aim mode (look-aim.cpp base Unk_LookAimMode):
//    Update forwards to the component, Evaluate returns the component's last answer or a point
//    50 m ahead of the NPC.
//  * Unk_BuddyLookAim (0xa0 bytes, unk/game-ai.h), held by the NPC at (+0xf78)->+0x08.  Other
//    TUs request a look (position, entity/process, player) with a priority and a duration in
//    clock ticks (1/300 s).  Each update answers the request; without one it tries, in order:
//    the point the NPC is moving to (within 7.5 m, 65 degrees), the moving player (10 m, 45
//    degrees, at most every 10 s), a nearby character (7.5 m, 45 degrees), and finally an idle
//    direction that is re-chosen at random every 5 s and oscillates slowly.
//
// Names with image evidence: Update, Evaluate (assert function names).  Class names
// (Unk_BuddyLookAimMode, Unk_BuddyLookAim, Unk_BuddyLookAimResult) are placeholders from the
// file name.  Angles are measured in the XZ plane between the NPC's forward (z) axis and the
// normalised direction to the point.
//
// The image calls _FSin with esi = 0 as a third register (0x1d4766); compat/math.h declares the
// two-argument form, so the recompiled calls leave esi unset (UNRESOLVED: third parameter).
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"    // Character, NdLocatableObject, sub_07be6b0, sub_07c1f30, sub_08695f0
#include "unk/bound-frame.h"    // BoundFrame, Locator, UnkQ_Rotate, UnkQ_Mul
#include "unk/simd-vec.h"
#include "unk/ai-controller.h"  // Unk_NavCharacter, sub_0867170
#include "unk/game-net.h"       // Unk_ScopedProcessWriteLock, Unk_NetHandleOf
#include "unk/game-ai.h"

#define BUDDY_LOOK_AIM_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/buddy-look-aim.cpp"

static const I32 kBuddyTimeNever = (I32)0xc0000000;   // [V] "no time" stamp

inline void* operator new(size_t, void* p) noexcept { return p; }

// Current time of the NPC's clock (1/300 s ticks).
static inline I32 Unk_BuddyNow(const Process* p)
{
    return p->field_b0->m_frame;
}

// A duration in clock ticks (Unk_AiFrame has no value constructor).
static inline Unk_AiFrame Unk_BuddyTicks(I32 ticks)
{
    Unk_AiFrame f;
    f.m_value = ticks;
    return f;
}

// Character slot 0x7f0 returns a locator through sret (rdi = result, rsi = this); only its
// position is used here. [V 0x1d3599]
static inline Unk_Vec4 Unk_BuddyHeadPos(Character* p)
{
    typedef Locator (*Fn)(Character*);
    return ((Fn)(*(void***)p)[0x7f0 / 8])(p).m_pos;
}

// Forward (z) axis of a rotation quaternion, as inlined at every use.
static inline __m128 Unk_BuddyForward(__m128 q, __m128 zAxis)
{
    __m128 x = UnkV_Splat0(q), z = UnkV_Splat2(q), y = UnkV_Splat1(q), w = UnkV_Splat3(q);
    __m128 qq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    __m128 fwd = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(fwd, fwd), zAxis);
}

// Angle in degrees between the XZ parts of the locator's forward axis and dir (cosine clamped
// to [-1, 1]).
static inline float Unk_BuddyAngleDeg(const Locator& loc, __m128 dir)
{
    __m128 m = _mm_mul_ps(Unk_BuddyForward(loc.m_rot.m, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)), dir);
    float d = _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(m), UnkV_Splat2(m)));
    float c = d > -1.0f ? d : -1.0f;
    c = d <= 1.0f ? c : 1.0f;
    return acosf(c) * 57.29578f;
}

// Process of a handle, with the process-access hooks but without the +0x46 store of
// Unk_ProcessFromHandle (0x1d35db..0x1d364f).
static inline Process* Unk_BuddyHandleProcess(const Unk_ProcessHandle& h)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return NULL;
    Process* p = h.m_pRec->m_pProcess;
    if (p == NULL || p->field_8c != h.m_id)
        return NULL;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    return p;
}

// @func 0x001d2d90
Unk_BuddyLookAimMode::Unk_BuddyLookAimMode()
{
}

// @func 0x001d2dc0
StringId32 Unk_BuddyLookAimMode::vf_28() const
{
    return 0x7de3791b;
}

// @func 0x001d2dd0
// The component's last answer, else a point 50 m along the NPC's forward axis.
Unk_BuddyLookAimResult Unk_BuddyLookAimMode::Evaluate(Process* p)
{
    Character* pNpc = sub_0095be0(p);
    RECON_ASSERT(pNpc, "pNpc", BUDDY_LOOK_AIM_FILE, "Evaluate", 0x27);
    if (Unk_BuddyLookAim* pComp = Unk_NpcBuddyLookAim(pNpc)) {
        Unk_BuddyLookAimResult r = pComp->sub_01d2f30();
        if (r.m_valid)
            return r;
    }
    BoundFrame& bf = ((NdLocatableObject*)pNpc)->m_boundFrame;
    Unk_Vec4 pos = bf.GetLocatorWs().m_pos;
    __m128 fwd = Unk_BuddyForward(bf.GetLocatorWs().m_rot.m, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    Unk_Vec4 target = _mm_add_ps(_mm_mul_ps(fwd, _mm_set1_ps(50.0f)), pos.m);
    return Unk_BuddyLookAimResult(target, target);
}

// @func 0x001d2f30
Unk_BuddyLookAimResult Unk_BuddyLookAim::sub_01d2f30() const
{
    return field_40;
}

// @func 0x001d2f60
void Unk_BuddyLookAimMode::Update(Process* p)
{
    Character* pNpc = sub_0095ba0(p);
    RECON_ASSERT(pNpc, "pNpc", BUDDY_LOOK_AIM_FILE, "Update", 0x3b);
    if (Unk_BuddyLookAim* pComp = Unk_NpcBuddyLookAim(pNpc))
        pComp->sub_01d2fe0(pNpc);
}

// @func 0x001d2fe0
// Drops an expired request, then takes the first valid answer of: the request, the movement
// look, the player look, the nearby-character look; the idle direction otherwise.
void Unk_BuddyLookAim::sub_01d2fe0(Character* pNpc)
{
    if (field_08 != kBuddyTimeNever && Unk_BuddyNow(pNpc) >= field_08) {
        field_08 = kBuddyTimeNever;
        field_00 = 0;
        field_04 = 0;
    }

    Unk_BuddyLookAimResult r = sub_01d3550();
    if (!r.m_valid)
        r = sub_01d3720(pNpc);
    if (!r.m_valid)
        r = sub_01d3ad0(pNpc);
    if (!r.m_valid)
        r = sub_01d3da0(pNpc);
    if (r.m_valid) {
        __m128 d = _mm_sub_ps(r.field_10.m, Unk_BuddyHeadPos(pNpc).m);
        field_20 = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
        field_14 = Unk_BuddyNow(pNpc);
    } else {
        r = sub_01d40a0(pNpc);
    }
    r.field_34 = 1.5f;
    field_40 = r;
}

// @func 0x001d3230
void Unk_BuddyLookAimMode::vf_30()
{
}

// @func 0x001d3240
Unk_BuddyLookAim::Unk_BuddyLookAim()
    : field_00(0), field_04(0), field_08(0), field_0c(0), field_10(0), field_14(0), field_18(0)
{
    // INFERRED: +0x00..+0x1b are zeroed before the times are set (0x1d3250 / 0x1d3255 store
    // zeros that 0x1d326d / 0x1d3274 overwrite).
    field_08 = field_0c = field_10 = field_14 = field_18 = kBuddyTimeNever;
    field_90.m_pRec = NULL;
    field_90.m_id = 0;
}

// @func 0x001d3290
// True when target is within maxDist of the NPC's head and its direction lies in
// [minAngle, maxAngle) degrees from the NPC's forward axis.
bool sub_01d3290(Character* pNpc, const Unk_Vec4& target, float maxDist, float minAngle, float maxAngle)
{
    Unk_Vec4 head = Unk_BuddyHeadPos(pNpc);
    __m128 d = _mm_sub_ps(target.m, head.m);
    __m128 n = UnkV_Dot3(d, d);
    if (_mm_cvtss_f32(UnkV_SafeSqrt(n)) > maxDist)
        return false;
    __m128 dir = UnkV_NormalizeOr(d, n, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    float angle = Unk_BuddyAngleDeg(((NdLocatableObject*)pNpc)->m_boundFrame.GetLocatorWs(), dir);
    return maxAngle > angle && minAngle <= angle;
}

// @func 0x001d3440
// A lone `ret`: no callers and no table references.  Owner class, parameters and role
// UNRESOLVED (an empty inline member emitted out of line is likely).
void sub_01d3440()
{
}

// @func 0x001d3450
void Unk_BuddyLookAim::sub_01d3450(Character* pNpc, const Unk_Vec4& pos, Unk_AiFrame duration, I32 priority)
{
    if (field_04 <= priority) {
        field_04 = priority;
        field_00 = 2;
        field_08 = Unk_BuddyNow(pNpc) + duration.m_value;
        field_80 = pos;
    }
}

// @func 0x001d3480
void Unk_BuddyLookAim::sub_01d3480(Character* pNpc, const Unk_AiEntity* pEntity, Unk_AiFrame duration, I32 priority)
{
    if (field_04 <= priority) {
        Unk_ProcessHandleRec* pRec = pEntity->field_38.m_pRec;
        U32 id = pEntity->field_38.m_id;
        if (pRec && id && pRec->m_pProcess && pRec->m_pProcess->field_8c == id) {
            // Q14: Read the requested duration before updating the active target.
            const auto frames = duration.m_value;
            field_04 = priority;
            field_00 = 3;
            field_08 = Unk_BuddyNow(pNpc) + frames;
            field_90.m_pRec = pRec;
            field_90.m_id = id;
        }
    }
}

// @func 0x001d34e0
void Unk_BuddyLookAim::sub_01d34e0(Character* pNpc, Unk_ProcessHandle hProcess, Unk_AiFrame duration, I32 priority)
{
    if (field_04 <= priority) {
        field_04 = priority;
        field_00 = 3;
        field_08 = Unk_BuddyNow(pNpc) + duration.m_value;
        field_90.m_pRec = hProcess.m_pRec;
        field_90.m_id = hProcess.m_id;
    }
}

// @func 0x001d3510
void Unk_BuddyLookAim::sub_01d3510(Character* pNpc, Unk_AiFrame duration, I32 priority)
{
    if (field_04 <= priority && Unk_BuddyNow(pNpc) - field_0c >= 3000) {
        field_04 = priority;
        field_00 = 1;
        field_08 = duration.m_value + Unk_BuddyNow(pNpc);
        field_0c = Unk_BuddyNow(pNpc);
    }
}

// @func 0x001d3550
// Answer of the current request: the player's head, the position, or the process (its head
// when it is a Character, else its locator position).
Unk_BuddyLookAimResult Unk_BuddyLookAim::sub_01d3550()
{
    switch (field_00) {
    case 1: {
        Character* pPlayer = GetPlayer(0);
        if (pPlayer)
            return Unk_BuddyLookAimResult(Unk_BuddyHeadPos(pPlayer), Unk_BuddyHeadPos(pPlayer));
        break;
    }
    case 2:
        return Unk_BuddyLookAimResult(field_80, field_80);
    case 3: {
        Process* p = Unk_BuddyHandleProcess(field_90);
        if (p) {
            Character* pChar = (Character*)sub_07be6b0(p);
            if (pChar)
                return Unk_BuddyLookAimResult(Unk_BuddyHeadPos(pChar), Unk_BuddyHeadPos(pChar));
            BoundFrame& bf = ((NdLocatableObject*)p)->m_boundFrame;
            return Unk_BuddyLookAimResult(bf.GetLocatorWs().m_pos, bf.GetLocatorWs().m_pos);
        }
        break;
    }
    }
    return Unk_BuddyLookAimResult();
}

// @func 0x001d3720
// At most every 10 s while moving: look at the NPC's nav target point (sub_08695f0, world space,
// at head height) when it is within 5 m (XZ) of the NPC, 7.5 m of the head and 65 degrees of
// the forward axis.  Requests it as position for 3 s at priority 1.
Unk_BuddyLookAimResult Unk_BuddyLookAim::sub_01d3720(Character* pNpc)
{
    typedef void* (*Vf850)(Character*);
    if (Unk_BuddyNow(pNpc) - field_18 > 3000 && ((Vf850)(*(void***)pNpc)[0x850 / 8])(pNpc) == NULL &&
        sub_0867170((Unk_NavCharacter*)pNpc)) {
        BoundFrame& bf = ((NdLocatableObject*)pNpc)->m_boundFrame;
        __m128 posPs = bf.m_loc.m_pos.m;
        __m128 dxz = _mm_sub_ps(posPs, sub_08695f0(pNpc).m);
        dxz = _mm_mul_ps(dxz, dxz);
        __m128 distXz = UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(dxz), UnkV_Splat2(dxz)));
        if (5.0f > _mm_cvtss_f32(distXz)) {
            const Locator* pParent = bf.GetParentSpace();
            __m128 v = sub_08695f0(pNpc).m;
            __m128 target = _mm_add_ps(UnkQ_Rotate(pParent->m_rot.m, v), pParent->m_pos.m);
            target = _mm_blend_ps(target, Unk_BuddyHeadPos(pNpc).m, 2);
            __m128 d = _mm_sub_ps(target, Unk_BuddyHeadPos(pNpc).m);
            __m128 n = UnkV_Dot3(d, d);
            if (!(_mm_cvtss_f32(UnkV_SafeSqrt(n)) > 7.5f)) {
                __m128 dir = UnkV_NormalizeOr(d, n, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
                float angle = Unk_BuddyAngleDeg(bf.GetLocatorWs(), dir);
                if (65.0f > angle && !(0.0f > angle)) {
                    sub_01d3450(pNpc, Unk_Vec4(target), Unk_BuddyTicks(900), 1);
                    field_18 = Unk_BuddyNow(pNpc);
                    return sub_01d3550();
                }
            }
        }
    }
    return Unk_BuddyLookAimResult();
}

// @func 0x001d3ad0
// At most every 10 s: look at the player when it moves (field_230 longer than 1) within 10 m
// of the head and 45 degrees of the forward axis (player request, 1 s, priority 0).
Unk_BuddyLookAimResult Unk_BuddyLookAim::sub_01d3ad0(Character* pNpc)
{
    if (Unk_BuddyNow(pNpc) - field_0c > 3000) {
        Character* pPlayer = GetPlayer(0);
        if (pPlayer) {
            __m128 vel = ((NdGameObject*)pPlayer)->field_230.m;
            if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(vel, vel))) > 1.0f) {
                Unk_Vec4 pos = ((NdLocatableObject*)pPlayer)->m_boundFrame.GetLocatorWs().m_pos;
                __m128 d = _mm_sub_ps(pos.m, Unk_BuddyHeadPos(pNpc).m);
                __m128 n = UnkV_Dot3(d, d);
                if (!(_mm_cvtss_f32(UnkV_SafeSqrt(n)) > 10.0f)) {
                    __m128 dir = UnkV_NormalizeOr(d, n, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
                    float angle = Unk_BuddyAngleDeg(((NdLocatableObject*)pNpc)->m_boundFrame.GetLocatorWs(), dir);
                    if (45.0f > angle && !(0.0f > angle)) {
                        sub_01d3510(pNpc, Unk_BuddyTicks(300), 0);
                        field_0c = Unk_BuddyNow(pNpc);
                        return sub_01d3550();
                    }
                }
            }
        }
    }
    return Unk_BuddyLookAimResult();
}

// @func 0x001d3da0
// At most every 10 s: look at the first of up to 10 nearby characters (sub_07c1f30) that is an
// NPC within 7.5 m of the head and 45 degrees of the forward axis (process request, 1 s,
// priority 0).  Runs under a process write lock.
Unk_BuddyLookAimResult Unk_BuddyLookAim::sub_01d3da0(Character* pNpc)
{
    if (Unk_BuddyNow(pNpc) - field_10 > 3000) {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        Process* list[10];
        I32 count = (I32)sub_07c1f30(pNpc, 10, list);
        for (I64 i = 0; i < count; i++) {
            Character* pOther = sub_0095ba0(list[i]);
            if (pOther == NULL)
                continue;
            Unk_Vec4 pos = ((NdLocatableObject*)pOther)->m_boundFrame.GetLocatorWs().m_pos;
            __m128 d = _mm_sub_ps(pos.m, Unk_BuddyHeadPos(pNpc).m);
            __m128 n = UnkV_Dot3(d, d);
            if (_mm_cvtss_f32(UnkV_SafeSqrt(n)) > 7.5f)
                continue;
            __m128 dir = UnkV_NormalizeOr(d, n, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
            float angle = Unk_BuddyAngleDeg(((NdLocatableObject*)pNpc)->m_boundFrame.GetLocatorWs(), dir);
            if (45.0f > angle && !(0.0f > angle)) {
                sub_01d34e0(pNpc, Unk_NetHandleOf(pOther), Unk_BuddyTicks(300), 0);
                field_10 = Unk_BuddyNow(pNpc);
                return sub_01d3550();
            }
        }
    }
    return Unk_BuddyLookAimResult();
}

// @func 0x001d40a0
// Idle look: a point 5 m along field_20 from the head.  A new direction is chosen when the last
// is older than 5 s, or the point is farther than 10 m or outside 25 (moving) / 50 degrees;
// after 2 s the oscillating direction field_30 is used instead.
Unk_BuddyLookAimResult Unk_BuddyLookAim::sub_01d40a0(Character* pNpc)
{
    if (field_14 == kBuddyTimeNever)
        return Unk_BuddyLookAimResult();
    if (Unk_BuddyNow(pNpc) - field_14 > 1500)
        sub_01d4390(pNpc);

    __m128 target = _mm_add_ps(_mm_mul_ps(field_20.m, _mm_set1_ps(5.0f)), Unk_BuddyHeadPos(pNpc).m);
    bool moving = sub_0867170((Unk_NavCharacter*)pNpc);
    __m128 d = _mm_sub_ps(target, Unk_BuddyHeadPos(pNpc).m);
    __m128 n = UnkV_Dot3(d, d);
    bool keep = false;
    if (!(_mm_cvtss_f32(UnkV_SafeSqrt(n)) > 10.0f)) {
        float maxAngle = moving ? 25.0f : 50.0f;
        __m128 dir = UnkV_NormalizeOr(d, n, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        float angle = Unk_BuddyAngleDeg(((NdLocatableObject*)pNpc)->m_boundFrame.GetLocatorWs(), dir);
        keep = maxAngle > angle && !(0.0f > angle);
    }
    if (!keep) {
        sub_01d4390(pNpc);
        target = _mm_add_ps(_mm_mul_ps(field_20.m, _mm_set1_ps(5.0f)), Unk_BuddyHeadPos(pNpc).m);
    }
    if (Unk_BuddyNow(pNpc) - field_14 > 600) {
        sub_01d4710(pNpc);
        target = _mm_add_ps(_mm_mul_ps(field_30.m, _mm_set1_ps(5.0f)), Unk_BuddyHeadPos(pNpc).m);
    }
    return Unk_BuddyLookAimResult(Unk_Vec4(target), Unk_Vec4(target));
}

// @func 0x001d4390
// New idle direction: the NPC's forward axis flattened to XZ, turned about +Y by a random yaw
// of either sign (5..20 degrees when moving, else 15..45), then about the horizontal side
// axis by a random pitch in [-10, 0] (moving) or [-20, 10] degrees.  Stamps field_14.
void Unk_BuddyLookAim::sub_01d4390(Character* pNpc)
{
    bool moving = sub_0867170((Unk_NavCharacter*)pNpc);
    float yawMin = moving ? 5.0f : 15.0f;
    float yawMax = moving ? 20.0f : 45.0f;
    __m128 pitchLo = _mm_set1_ps(moving ? 10.0f : 20.0f);
    __m128 pitchHi = _mm_set1_ps(moving ? 0.0f : 10.0f);

    float s = sub_0104ae0(-1.0f, 1.0f);
    float sign = s < 0.0f ? -1.0f : (s == 0.0f ? 0.0f : 1.0f);
    __m128 yaw = _mm_set1_ps(sub_0104ae0(yawMin, yawMax) * sign);
    __m128 lo = _mm_sub_ps(_mm_setzero_ps(), pitchLo);
    __m128 t = _mm_set1_ps(sub_0104ae0(0.0f, 1.0f));
    __m128 pitch = _mm_add_ps(lo, _mm_mul_ps(_mm_sub_ps(pitchHi, lo), t));

    Locator loc = ((NdLocatableObject*)pNpc)->m_boundFrame.GetLocatorWs();
    __m128 fwd = Unk_BuddyForward(loc.m_rot.m, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    const __m128 deg2rad = _mm_set1_ps(0.017453292f);

    Unk_Vec4 flat = _mm_blend_ps(fwd, _mm_setzero_ps(), 2);
    Unk_Vec4 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    Unk_Vec4 yawRad = _mm_mul_ps(yaw, deg2rad);
    // sub_0c6ff60 reads the first lane of the splatted angle vector.
    __m128 r1 = sub_0c6ff60(flat, up, *(const float*)&yawRad).m;
    Unk_Vec4 dir = UnkV_NormalizeOr(r1, UnkV_Dot3(r1, r1), fwd);

    // side = up x dir (yzx-shuffle form), normalised, zero when degenerate
    __m128 c = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(dir.m, 9), up.m),
                          _mm_mul_ps(dir.m, _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f)));
    __m128 side = _mm_permute_ps(c, 9);
    Unk_Vec4 axis = UnkV_NormalizeOr(side, UnkV_Dot3(side, side), _mm_setzero_ps());
    Unk_Vec4 pitchRad = _mm_mul_ps(deg2rad, pitch);
    field_20 = sub_0c6ff60(dir, axis, *(const float*)&pitchRad);
    field_14 = Unk_BuddyNow(pNpc);
}

// @func 0x001d4710
// field_30 = field_20 rotated by a slow oscillation: pitch 7 sin(b) cos(3.5 b) about X and yaw
// 12 cos(a) cos(3.5 a) about Y (degrees), a = (0.3 t + 0.5) pi, b = (0.2 t + 0.5) pi, t = seconds
// since field_14.
void Unk_BuddyLookAim::sub_01d4710(Character* pNpc)
{
    float t = (float)(Unk_BuddyNow(pNpc) - field_14) / 300.0f;
    float a = (t * 0.3f + 0.5f) * 3.1415927f;
    float ca = cosf(a * 3.5f);
    float yaw = cosf(a) * ca * 12.0f;
    float b = (t * 0.2f + 0.5f) * 3.1415927f;
    float cb = cosf(b * 3.5f);
    float pitch = sinf(b) * cb * 7.0f;

    float hp = pitch * 0.017453292f * 0.5f;
    __m128 sx = _mm_mul_ps(_mm_set1_ps(sinf(hp)), _mm_set_ss(1.0f));
    __m128 qx = _mm_blend_ps(_mm_permute_ps(_mm_set_ss(cosf(hp)), 0x24), sx, 7);
    qx = _mm_mul_ps(qx, UnkV_RsqrtNR(UnkV_Dot4(qx, qx)));

    float hy = 0.017453292f * yaw * 0.5f;
    __m128 sy = _mm_mul_ps(_mm_set1_ps(sinf(hy)), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    __m128 qy = _mm_blend_ps(_mm_permute_ps(_mm_set_ss(cosf(hy)), 0x24), sy, 7);
    qy = _mm_mul_ps(qy, UnkV_RsqrtNR(UnkV_Dot4(qy, qy)));

    field_30 = UnkQ_Rotate(UnkQ_Mul(qx, qy), field_20.m);
}

// @func 0x001d4a00 sym=_ZN20Unk_BuddyLookAimModeD1Ev
// @func 0x001d4a10 sym=_ZN20Unk_BuddyLookAimModeD0Ev
// Unk_BuddyLookAimMode::~Unk_BuddyLookAimMode is inline in unk/game-ai.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.

// @func 0x001d4a30
Unk_LookAimMode* Unk_BuddyLookAimMode::vf_20(void* pMem) const
{
    return new (pMem) Unk_BuddyLookAimMode();
}
