// t1ps4/src/game/ai/component/look-aim.cpp (TU 209, 0x1a9090..0x1aba17, 98 functions).
// Reconstruction by night-a.  Path from the assert file string (every 'IsFinite(p)' assert).
//
// NPC look/aim modes.  A mode is a small polymorphic object (base Unk_LookAimMode, vt_1494c28,
// 7 slots: D1, D0, Update, Evaluate, clone-into-storage, type id, an empty slot) that the NPC
// keeps in a 0x40-byte Unk_LookAimStorage and asks every frame where to look (Evaluate returns
// a 0x40-byte answer, Unk_BuddyLookAimResult: valid flag, two points, a flag and a weight).
// Fourteen vtables live here (0x1494c28..0x1495018, unk/game-ai.h); the modes compute:
//   dd8  nothing (g_157dea0, the "no answer" result)          e20  5 m ahead at height + 1.4
//   e68  the nav character's move target                      eb0  the current target entity
//   ef8  12 m along the NPC's path (else e20)                  f40  sub_08695f0 raised by 1.4
//   f88  eb0, else ef8 / f40, then e20                         fd0  player 0
//   1495018 the process's slot +0x768 point                    c70  a given point
//   cb8  a direction from the process                          d00  a process (attach point / joint)
//   d48  one of the closest threats, re-chosen at random       d90  a random idle point
// The answer constructor's asserts name the function "success" [N assert text]; it is emitted
// twice out of line (one point 0x1a90c0, two points 0x1a9150) and inlined everywhere else.
//
// Modes that call another mode's Evaluate directly (f88, ef8, d48) do so on a local object; the
// callee never reads `this`, and the original passes no `this` register at those calls
// (0x1a9cf4, 0x1a9d2d): the argument was dropped as dead by the optimiser.  The implicit
// destructors of those local objects are why 0x1a9b40, 0x1aa060..0x1aa080 and 0x1ab030 sit in
// the middle of the file.
//
// Names with evidence: none beyond the assert function name "success" (kept as placeholders
// sub_01a90c0 / sub_01a9150: two overloads would collide).  Slot names Update / Evaluate come
// from the buddy override's asserts (buddy-look-aim.cpp).  Type ids (slot +0x28) are string
// ids whose strings are UNRESOLVED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"     // Character, NdLocatableObject, NdGameObject, sub_07dc010, sub_08695f0
#include "unk/bound-frame.h"     // BoundFrame, Locator, UnkQ_Rotate
#include "unk/simd-vec.h"
#include "unk/ai-controller.h"   // Unk_NavCharacter, sub_086b860, sub_0867170 (unk/nav.h: Unk_PathWaypoints)
#include "unk/gamelib-script.h"  // sub_0a053b0, sub_09f6a80, sub_07e00e0
#include "unk/anim-layer.h"      // GetLocator, Unk_AttachIndex
#include "unk/camera.h"          // sub_074a020
#include "unk/game-ai.h"

#define LOOK_AIM_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/look-aim.cpp"

inline void* operator new(size_t, void* p) noexcept { return p; }

// ---------------------------------------------------------------------------
// File statics.
// ---------------------------------------------------------------------------

// @func 0x001ab9c0 sym=_GLOBAL__sub_I_look_aim.cpp
// Static initialiser (compiler-generated from the three definitions below, in this order).

// 0x157de80: four dwords (0, 150, 300, 300) set by the static initialiser and never read in the
// image (same block as behavior-interact-env-move.cpp's 0x1577e80: a header static [I]).
struct Unk_157de80
{
    U32 m_00, m_04, m_08, m_0c;
    Unk_157de80() : m_00(0), m_04(0x96), m_08(0x12c), m_0c(0x12c) {}
};
Unk_157de80 g_157de80;

// 0x157de90: 1.4 in every lane; its y lane is the look height above the process (read directly,
// mov [rip+...]: internal).
static Unk_Vec4 s_157de90(_mm_set1_ps(1.4f));

// 0x157dea0: the "no answer" result (default constructed).
Unk_BuddyLookAimResult g_157dea0;

// A compiler-only fence keeps the startup stores from folding into static data.
static struct Unk_Init1ab9c0
{
    Unk_Init1ab9c0() { __atomic_signal_fence(__ATOMIC_RELEASE); }
} s_retainStartup;

// ---------------------------------------------------------------------------
// Inline helpers (operation for operation as inlined in the image).
// ---------------------------------------------------------------------------

// Lanes x, y, z have a finite exponent (w ignored: lane mask 0xa4).
static inline bool Unk_LaIsFinite(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    const __m128 e = _mm_and_ps(_mm_permute_ps(v, 0xa4), inf);
    return _mm_movemask_ps(_mm_cmpeq_ps(e, inf)) == 0;
}

// Local axes of a rotation quaternion (x, y, z, w): 2 * (...) + unit axis.
static inline __m128 Unk_LaAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), z = UnkV_Splat2(q), y = UnkV_Splat1(q), w = UnkV_Splat3(q);
    __m128 qq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

static inline __m128 Unk_LaAxisY(__m128 q)
{
    __m128 x = UnkV_Splat0(q), z = UnkV_Splat2(q), y = UnkV_Splat1(q), w = UnkV_Splat3(q);
    __m128 qq = _mm_mul_ps(q, q);
    __m128 a = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 c = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat2(qq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
}

static inline __m128 Unk_LaAxisX(__m128 q)
{
    __m128 x = UnkV_Splat0(q), z = UnkV_Splat2(q), y = UnkV_Splat1(q), w = UnkV_Splat3(q);
    __m128 qq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 c = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat1(qq), UnkV_Splat2(qq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(b, c), a);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_set_ss(1.0f));
}

// Point v of the parent space ps in world space.
static inline Unk_Vec4 Unk_LaToWorld(const Locator* ps, __m128 v)
{
    return _mm_add_ps(UnkQ_Rotate(ps->m_rot.m, v), ps->m_pos.m);
}

static inline BoundFrame& Unk_LaFrame(Process* p)
{
    return ((NdLocatableObject*)p)->m_boundFrame;
}

// The process position raised by the look height (y lane of s_157de90).
static inline __m128 Unk_LaHead(const BoundFrame& bf)
{
    return _mm_add_ps(bf.m_loc.m_pos.m, _mm_mul_ps(s_157de90.m, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)));
}

static inline I32 Unk_LaNow(const Process* p)
{
    return p->field_b0->m_frame;
}

static inline Unk_AiFrame Unk_LaTicks(I32 ticks)
{
    Unk_AiFrame f;
    f.m_value = ticks;
    return f;
}

// Character slot 0x7f0 returns a locator through sret (rdi = result, rsi = this). [V 0x1aa0b6]
static inline Locator Unk_LaSlotLocator(Character* p)
{
    typedef Locator (*Fn)(Character*);
    return ((Fn)(*(void***)p)[0x7f0 / 8])(p);
}

// The process behind a handle with the access hooks and the +0x46 mark, but without the
// record / id checks (0x1aacea..0x1aad2b, right after a checked lookup of the same handle). [I]
static inline Process* Unk_LaHandleProcessUnchecked(const Unk_ProcessHandle& h)
{
    Process* p = h.m_pRec->m_pProcess;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return p;
}

// ---------------------------------------------------------------------------
// Unk_LookAimMode (vt_1494c28) and the answer constructors.
// ---------------------------------------------------------------------------

// @func 0x001a9090
Unk_LookAimMode::Unk_LookAimMode()
{
}

// @func 0x001a90a0 sym=_ZN15Unk_LookAimModeD2Ev
// @func 0x001a90b0 sym=_ZN15Unk_LookAimModeD0Ev
Unk_LookAimMode::~Unk_LookAimMode()
{
}

// @func 0x001a90c0
// "success" with one point: both answer points are p.
Unk_BuddyLookAimResult sub_01a90c0(const Unk_Vec4& p)
{
    RECON_ASSERT(Unk_LaIsFinite(p.m), "IsFinite(p)", LOOK_AIM_FILE, "success", 0x23);
    return Unk_BuddyLookAimResult(p, p);
}

// @func 0x001a9150
// "success" with two points.
Unk_BuddyLookAimResult sub_01a9150(const Unk_Vec4& p, const Unk_Vec4& p2)
{
    RECON_ASSERT(Unk_LaIsFinite(p.m), "IsFinite(p)", LOOK_AIM_FILE, "success", 0x29);
    RECON_ASSERT(Unk_LaIsFinite(p2.m), "IsFinite(p2)", LOOK_AIM_FILE, "success", 0x2a);
    return Unk_BuddyLookAimResult(p, p2);
}

// @func 0x001a9240
Unk_BuddyLookAimResult Unk_LookAimMode_1494dd8::Evaluate(Process* p)
{
    return g_157dea0;
}

// @func 0x001a9270
// 5 m along the process's forward axis, at its height + 1.4, in world space.
Unk_BuddyLookAimResult Unk_LookAimMode_1494e20::Evaluate(Process* p)
{
    BoundFrame& bf = Unk_LaFrame(p);
    __m128 ahead = _mm_add_ps(bf.m_loc.m_pos.m, _mm_mul_ps(Unk_LaAxisZ(bf.m_loc.m_rot.m), _mm_set1_ps(5.0f)));
    __m128 head = Unk_LaHead(bf);
    return sub_01a90c0(Unk_LaToWorld(bf.GetParentSpace(), _mm_blend_ps(head, ahead, 0xd)));
}

// @func 0x001a9410
// The nav character's move target.
Unk_BuddyLookAimResult Unk_LookAimMode_1494e68::Evaluate(Process* p)
{
    NdGameObject* pObj = sub_0866f70(p);
    if (pObj)
        return sub_01a90c0(sub_086a810((Unk_NavCharacter*)pObj));
    return g_157dea0;
}

// @func 0x001a94e0
// The NPC's current target entity: two of its points (sub_02121c0, sub_0212520) in world space,
// unless bit 6 of the entity's byte +0x1fd is set.
Unk_BuddyLookAimResult Unk_LookAimMode_1494eb0::Evaluate(Process* p)
{
    Character* pNpc = sub_0095be0(p);
    if (pNpc) {
        Unk_AiEntity* pEnt = sub_009c740(pNpc);
        if (pEnt && !(((const U8*)pEnt)[0x1fd] & 0x40)) {   // +0x1fd [V] role UNRESOLVED
            BoundFrame& bf = Unk_LaFrame(p);
            Unk_Vec4 a = Unk_LaToWorld(bf.GetParentSpace(), sub_02121c0(pEnt).m);
            Unk_Vec4 b = Unk_LaToWorld(bf.GetParentSpace(), sub_0212520(pEnt).m);
            return sub_01a9150(a, b);
        }
    }
    return g_157dea0;
}

// @func 0x001a9740
// A point 12 m along the NPC's path (at its height + 1.4) when the path is longer than the +0x54
// float of the NPC's +0x770 block; otherwise e20's point with the answer's +0x30 cleared.
Unk_BuddyLookAimResult Unk_LookAimMode_1494ef8::Evaluate(Process* p)
{
    Character* pNpc = sub_0095be0(p);
    if (!pNpc)
        return g_157dea0;
    const Unk_PathWaypoints* pPath = (const Unk_PathWaypoints*)sub_086b860((Unk_NavCharacter*)pNpc);
    float minLen = *(const float*)((const U8*)sub_086a4d0(pNpc) + 0x54);   // +0x54 [V] role UNRESOLVED
    bool moving = sub_0867170((Unk_NavCharacter*)pNpc);
    if (pPath && moving && pPath->sub_08975f0() > minLen) {
        Unk_PathWalker walker;
        sub_0108080(&walker, pPath);
        Unk_Vec4 step(_mm_set1_ps(12.0f));
        sub_0107d40(&walker, &step);
        Unk_Vec4 pt = sub_0108250(&walker);
        if (sub_0108240(&walker))
            pt = _mm_add_ps(_mm_mul_ps(walker.m_10.m, _mm_set1_ps(12.0f)), pt.m);
        BoundFrame& bf = Unk_LaFrame(p);
        __m128 local = _mm_blend_ps(pt.m, Unk_LaHead(bf), 2);
        return sub_01a90c0(Unk_LaToWorld(bf.GetParentSpace(), local));
    }
    Unk_LookAimMode_1494e20 ahead;
    Unk_BuddyLookAimResult r = ahead.Unk_LookAimMode_1494e20::Evaluate(p);
    r.field_30 = false;
    return r;
}

// @func 0x001a9b50
// sub_08695f0 of the NPC raised by 1.4, in world space; the answer's +0x30 cleared.
Unk_BuddyLookAimResult Unk_LookAimMode_1494f40::Evaluate(Process* p)
{
    Character* pNpc = sub_0095be0(p);
    if (!pNpc)
        return g_157dea0;
    BoundFrame& bf = Unk_LaFrame(p);
    Unk_BuddyLookAimResult r = sub_01a90c0(Unk_LaToWorld(
        bf.GetParentSpace(),
        _mm_add_ps(_mm_mul_ps(s_157de90.m, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)), sub_08695f0(pNpc).m)));
    r.field_30 = false;
    return r;
}

// @func 0x001a9cc0
// With a target entity: eb0's answer; without: ef8's, then f40's.  Falls back to e20.
Unk_BuddyLookAimResult Unk_LookAimMode_1494f88::Evaluate(Process* p)
{
    Character* pNpc = sub_0095be0(p);
    if (!pNpc)
        return g_157dea0;
    if (sub_009c740(pNpc)) {
        Unk_LookAimMode_1494eb0 target;
        Unk_BuddyLookAimResult r = target.Unk_LookAimMode_1494eb0::Evaluate(p);
        if (r.m_valid)
            return r;
    } else {
        {
            Unk_LookAimMode_1494ef8 path;
            Unk_BuddyLookAimResult r = path.Unk_LookAimMode_1494ef8::Evaluate(p);
            if (r.m_valid)
                return r;
        }
        Unk_LookAimMode_1494f40 raised;
        Unk_BuddyLookAimResult r = raised.Unk_LookAimMode_1494f40::Evaluate(p);
        if (r.m_valid)
            return r;
    }
    Unk_LookAimMode_1494e20 ahead;
    return ahead.Unk_LookAimMode_1494e20::Evaluate(p);
}

// @func 0x001aa090
// Player 0's locator position.
Unk_BuddyLookAimResult Unk_LookAimMode_1494fd0::Evaluate(Process* p)
{
    Character* pPlayer = GetPlayer(0);
    if (pPlayer)
        return sub_01a90c0(Unk_LaSlotLocator(pPlayer).m_pos);
    return g_157dea0;
}

// @func 0x001aa170
// The process's slot +0x768 point (sret; parent space) in world space.
Unk_BuddyLookAimResult Unk_LookAimMode_1495018::Evaluate(Process* p)
{
    typedef Unk_Vec4 (*Fn)(Process*);
    Unk_Vec4 local = ((Fn)(*(void***)p)[0x768 / 8])(p);
    return sub_01a90c0(Unk_LaToWorld(Unk_LaFrame(p).GetParentSpace(), local.m));
}

// ---------------------------------------------------------------------------
// Unk_LookAimAtPoint (vt_1494c70)
// ---------------------------------------------------------------------------

// @func 0x001aa290 sym=_ZN18Unk_LookAimAtPointC2ERK8Unk_Vec4b
Unk_LookAimAtPoint::Unk_LookAimAtPoint(const Unk_Vec4& pos, bool flag)
    : m_pos(pos), m_20(0.0f), m_24(false), m_25(flag)
{
}

// @func 0x001aa2c0 sym=_ZN18Unk_LookAimAtPointC2ERK8Unk_Vec4fb
Unk_LookAimAtPoint::Unk_LookAimAtPoint(const Unk_Vec4& pos, float f, bool flag)
    : m_pos(pos), m_20(f), m_24(true), m_25(flag)
{
}

// @func 0x001aa2f0
Unk_BuddyLookAimResult Unk_LookAimAtPoint::Evaluate(Process* p)
{
    Unk_BuddyLookAimResult r = sub_01a90c0(m_pos);
    r.field_30 = m_25;
    if (m_24)
        r.field_34 = m_20;
    return r;
}

// @func 0x001aa3a0
Unk_LookAimMode* Unk_LookAimAtPoint::vf_20(void* pMem) const
{
    if (m_24)
        return new (pMem) Unk_LookAimAtPoint(m_pos, m_20, m_25);
    return new (pMem) Unk_LookAimAtPoint(m_pos, m_25);
}

// ---------------------------------------------------------------------------
// Unk_LookAimMode_1494cb8
// ---------------------------------------------------------------------------

// @func 0x001aa400
Unk_LookAimMode_1494cb8::Unk_LookAimMode_1494cb8(const Unk_Vec4& dir)
    : m_10(dir)
{
}

// @func 0x001aa420
// The process position + (0, 1.5, 0, 1.5) + 10 * m_10.
Unk_BuddyLookAimResult Unk_LookAimMode_1494cb8::Evaluate(Process* p)
{
    Locator loc = Unk_LaFrame(p).GetLocatorWs();
    __m128 base = _mm_add_ps(loc.m_pos.m, _mm_setr_ps(0.0f, 1.5f, 0.0f, 1.5f));
    return sub_01a90c0(_mm_add_ps(base, _mm_mul_ps(m_10.m, _mm_set1_ps(10.0f))));
}

// @func 0x001aa4e0
Unk_LookAimMode* Unk_LookAimMode_1494cb8::vf_20(void* pMem) const
{
    return new (pMem) Unk_LookAimMode_1494cb8(m_10);
}

// ---------------------------------------------------------------------------
// Unk_LookAimMode_1494d00: look at a process
// ---------------------------------------------------------------------------

// @func 0x001aa500 sym=_ZN23Unk_LookAimMode_1494d00C2EP7Process
Unk_LookAimMode_1494d00::Unk_LookAimMode_1494d00(Process* pProcess)
{
    m_hObj.m_pRec = pProcess->m_pHandle;
    m_hObj.m_id = pProcess->field_8c;
    field_18 = 0;
}

// @func 0x001aa530 sym=_ZN23Unk_LookAimMode_1494d00C2EP7Processj
Unk_LookAimMode_1494d00::Unk_LookAimMode_1494d00(Process* pProcess, StringId32 id)
{
    m_hObj.m_pRec = pProcess->m_pHandle;
    m_hObj.m_id = pProcess->field_8c;
    field_18 = id;
}

// @func 0x001aa560
// The process's attach point field_18 (attach system), else its joint field_18, else its slot
// +0x258 point 0xb7483642; without field_18 the slot +0x258 point directly.  A process that is not
// a game object answers its bound frame position.
Unk_BuddyLookAimResult Unk_LookAimMode_1494d00::Evaluate(Process* p)
{
    Process* pTarget = Unk_ProcessFromHandleNoMark(m_hObj.m_pRec, m_hObj.m_id);
    if (!pTarget)
        return g_157dea0;
    NdGameObject* pObj = (NdGameObject*)sub_07dc010(pTarget);
    Unk_Vec4 pos;
    if (!pObj) {
        pos = Unk_LaFrame(pTarget).GetLocatorWs().m_pos;
    } else {
        bool found = false;
        if (field_18 != 0) {
            void* pAttach = sub_07e3df0(pObj);
            if (pAttach) {
                Unk_AttachIndex index(0xff);
                if (sub_0a053b0(pAttach, &index, field_18)) {
                    pos = GetLocator(pAttach, index).m_pos;
                    found = true;
                }
            }
            if (!found) {
                I32 joint = sub_07e00e0(pObj, field_18);
                if (joint >= 0) {
                    void* pAnim = sub_07dcc00(pObj);
                    if (pAnim) {
                        void* pJoints = *(U8**)((U8*)pAnim + 0x18) + 0x28;   // +0x18 [V] joint cache [I]
                        pos = sub_09f6a80(pJoints, joint)->m_pos;
                        found = true;
                    }
                }
            }
        }
        if (!found) {
            typedef Unk_Vec4 (*Fn)(NdGameObject*, StringId32);
            pos = ((Fn)(*(void***)pObj)[0x258 / 8])(pObj, 0xb7483642);
        }
    }
    return sub_01a90c0(pos);
}

// @func 0x001aa770
// Copy for a live process; the "no answer" mode once the process is gone.
Unk_LookAimMode* Unk_LookAimMode_1494d00::vf_20(void* pMem) const
{
    Process* pTarget = Unk_ProcessFromHandleNoMark(m_hObj.m_pRec, m_hObj.m_id);
    if (pTarget) {
        if (field_18)
            return new (pMem) Unk_LookAimMode_1494d00(pTarget, field_18);
        return new (pMem) Unk_LookAimMode_1494d00(pTarget);
    }
    return new (pMem) Unk_LookAimMode_1494dd8();
}

// ---------------------------------------------------------------------------
// Unk_LookAimMode_1494d48: one of the closest threats
// ---------------------------------------------------------------------------

// @func 0x001aa840
Unk_LookAimMode_1494d48::Unk_LookAimMode_1494d48(Unk_AiFrame interval)
    : m_08(0), m_0c(interval.m_value), m_10((I32)0xc0000000)
{
}

// @func 0x001aa860
// Re-chooses the threat (weighted random, sub_0104b50) when the index is out of range or the
// interval has passed.
void Unk_LookAimMode_1494d48::Update(Process* p)
{
    Character* pNpc = sub_0095ba0(p);
    if (!pNpc)
        return;
    Unk_AiEntity* ents[12];
    float weights[12];
    U32 n = sub_01aaa50(pNpc, ents, weights, 12);
    if (n == 0)
        return;
    if (m_08 < n && Unk_LaNow(p) - m_10 < m_0c)
        return;
    m_08 = (U8)sub_0104b50(0, n - 1, weights, -1.0f);
    m_10 = Unk_LaNow(p);
}

// @func 0x001aaa50
U32 sub_01aaa50(Character* pNpc, Unk_AiEntity** ppEnts, float* pWeights, U32 maxCount)
{
    U32 n = 0;
    if (((const U8*)pNpc)[0x494] & 2) {   // +0x494 bit 1 [V] role UNRESOLVED
        Unk_AiEntity* pPlayerEnt = GetEntityAssociatedWithGameObject(Unk_NpcKnowledge(pNpc), sub_04aac00(0));
        if (n < maxCount && pPlayerEnt) {
            ppEnts[n] = pPlayerEnt;
            pWeights[n] = 1.0f;
            n++;
        }
    }
    float dist[maxCount];
    U32 count = 0;
    CollectClosestThreats(pNpc, ppEnts + n, dist + n, maxCount - n, &count);
    if (count) {
        float w = 1.0f / (float)count;
        for (U32 i = 0; i < count; i++)
            pWeights[n + i] = w;
        n += count;
    }
    return n;
}

// @func 0x001aab70
// The chosen threat: player 0 when the threat's process is a g_15dfea8 object and the NPC's
// +0x494 bit 1 is set, else two points of the entity (sub_020cc60, sub_0212520) in world space.
Unk_BuddyLookAimResult Unk_LookAimMode_1494d48::Evaluate(Process* p)
{
    Character* pNpc = sub_0095be0(p);
    if (!pNpc)
        return g_157dea0;
    Unk_AiEntity* ents[12];
    float weights[12];
    U32 n = sub_01aaa50(pNpc, ents, weights, 12);
    if (m_08 >= n)
        return g_157dea0;
    Unk_AiEntity* pEnt = ents[m_08];
    if ((((const U8*)pNpc)[0x494] & 2)
        && Unk_ProcessFromHandle(pEnt->field_38.m_pRec, pEnt->field_38.m_id)
        && Unk_TypeRecordIsA(Unk_LaHandleProcessUnchecked(pEnt->field_38)->field_38, g_15dfea8)) {
        Unk_LookAimMode_1494fd0 player;
        return player.Unk_LookAimMode_1494fd0::Evaluate(p);
    }
    BoundFrame& bf = Unk_LaFrame(p);
    Unk_Vec4 a = Unk_LaToWorld(bf.GetParentSpace(), sub_020cc60(pEnt).m);
    Unk_Vec4 b = Unk_LaToWorld(bf.GetParentSpace(), sub_0212520(pEnt).m);
    return sub_01a9150(a, b);
}

// @func 0x001ab040
Unk_LookAimMode* Unk_LookAimMode_1494d48::vf_20(void* pMem) const
{
    Unk_LookAimMode_1494d48* pCopy = new (pMem) Unk_LookAimMode_1494d48(Unk_LaTicks(m_0c));
    pCopy->m_08 = m_08;
    pCopy->m_10 = m_10;
    return pCopy;
}

// ---------------------------------------------------------------------------
// Unk_LookAimMode_1494d90: random idle point
// ---------------------------------------------------------------------------

// @func 0x001ab070
Unk_LookAimMode_1494d90::Unk_LookAimMode_1494d90(Unk_AiFrame interval)
    : m_10(_mm_setzero_ps()), m_20(interval.m_value), m_24((I32)0xc0000000), m_28(0.0f), m_2c(false),
      m_30(1.05f)
{
}

// @func 0x001ab0b0
// A random point in front of the camera (m_2c: 10 m ahead, +-2.5 sideways and up) or of the
// process (5 m ahead, +-2.5 sideways, m_28 + 1.0 .. m_28 + 4.5 up), in world space.
Unk_Vec4 Unk_LookAimMode_1494d90::sub_01ab0b0(Process* p)
{
    if (m_2c) {
        Locator cam = sub_074a020(0);
        __m128 up = Unk_LaAxisY(cam.m_rot.m);
        __m128 side = Unk_LaAxisX(cam.m_rot.m);
        __m128 fwd = _mm_mul_ps(Unk_LaAxisZ(cam.m_rot.m), _mm_set1_ps(10.0f));
        __m128 v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(sub_0104ae0(-2.5f, 2.5f)), side), fwd);
        v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(sub_0104ae0(-2.5f, 2.5f)), up), v);
        return _mm_add_ps(v, cam.m_pos.m);
    }
    BoundFrame& bf = Unk_LaFrame(p);
    Locator loc = bf.GetLocatorWs();
    __m128 up = Unk_LaAxisY(loc.m_rot.m);
    __m128 side = Unk_LaAxisX(loc.m_rot.m);
    __m128 fwd = _mm_mul_ps(Unk_LaAxisZ(loc.m_rot.m), _mm_set1_ps(5.0f));
    __m128 v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(sub_0104ae0(-2.5f, 2.5f)), side), fwd);
    v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(sub_0104ae0(m_28 + 1.0f, m_28 + 4.5f)), up), v);
    return _mm_add_ps(v, bf.GetLocatorWs().m_pos.m);
}

// @func 0x001ab380
void Unk_LookAimMode_1494d90::Update(Process* p)
{
    if (Unk_LaNow(p) - m_24 >= m_20) {
        m_10 = sub_01ab0b0(p);
        m_24 = Unk_LaNow(p);
    }
}

// @func 0x001ab3e0
// The point while it is younger than m_20 * m_30 ticks (answer +0x30 cleared, weight 0.5).
Unk_BuddyLookAimResult Unk_LookAimMode_1494d90::Evaluate(Process* p)
{
    I32 limit = (I32)((float)m_20 / 300.0f * m_30 * 300.0f);
    if (Unk_LaNow(p) - m_24 > limit)
        return g_157dea0;
    Unk_BuddyLookAimResult r = sub_01a90c0(m_10);
    r.field_30 = false;
    r.field_34 = 0.5f;
    return r;
}

// @func 0x001ab4e0
Unk_LookAimMode* Unk_LookAimMode_1494d90::vf_20(void* pMem) const
{
    Unk_LookAimMode_1494d90* pCopy = new (pMem) Unk_LookAimMode_1494d90(Unk_LaTicks(m_20));
    pCopy->m_10 = m_10;
    pCopy->m_24 = m_24;
    pCopy->m_28 = m_28;
    pCopy->m_2c = m_2c;
    pCopy->m_30 = m_30;
    return pCopy;
}

// @func 0x001ab540
void Unk_LookAimMode_1494d90::sub_01ab540(float f)
{
    m_28 = f;
}

// @func 0x001ab550
void Unk_LookAimMode_1494d90::sub_01ab550()
{
    m_2c = true;
}

// @func 0x001ab560
void Unk_LookAimMode_1494d90::sub_01ab560(float f)
{
    m_30 = f;
}

// ---------------------------------------------------------------------------
// Unk_LookAimStorage
// ---------------------------------------------------------------------------

// @func 0x001ab570
Unk_LookAimStorage::Unk_LookAimStorage()
{
    new (this) Unk_LookAimMode_1494dd8();
}

// @func 0x001ab580
Unk_LookAimStorage::~Unk_LookAimStorage()
{
    Get()->~Unk_LookAimMode();
    __builtin_memset(m_data, 0, sizeof(m_data));
}

// @func 0x001ab5b0 sym=_ZN18Unk_LookAimStorage3GetEv
Unk_LookAimMode* Unk_LookAimStorage::Get()
{
    return (Unk_LookAimMode*)this;
}

// @func 0x001ab5c0 sym=_ZNK18Unk_LookAimStorage3GetEv
const Unk_LookAimMode* Unk_LookAimStorage::Get() const
{
    return (const Unk_LookAimMode*)this;
}

// @func 0x001ab5d0 sym=_ZN18Unk_LookAimStorageaSERK15Unk_LookAimMode
Unk_LookAimStorage& Unk_LookAimStorage::operator=(const Unk_LookAimMode& mode)
{
    Get()->~Unk_LookAimMode();
    mode.vf_20(this);
    return *this;
}

// @func 0x001ab600 sym=_ZN18Unk_LookAimStorageaSERKS_
Unk_LookAimStorage& Unk_LookAimStorage::operator=(const Unk_LookAimStorage& other)
{
    Get()->~Unk_LookAimMode();
    other.Get()->vf_20(this);
    return *this;
}

// ---------------------------------------------------------------------------
// Type ids (slot +0x28)
// ---------------------------------------------------------------------------

// @func 0x001ab630
StringId32 Unk_LookAimMode_1494dd8::vf_28() const { return 0x1bfdf56c; }
// @func 0x001ab640
StringId32 Unk_LookAimMode_1494e20::vf_28() const { return 0xadea8c80; }
// @func 0x001ab650
StringId32 Unk_LookAimMode_1494e68::vf_28() const { return 0xbea238d6; }
// @func 0x001ab660
StringId32 Unk_LookAimMode_1494eb0::vf_28() const { return 0xea85140b; }
// @func 0x001ab670
StringId32 Unk_LookAimMode_1494ef8::vf_28() const { return 0xd4dc6bae; }
// @func 0x001ab680
StringId32 Unk_LookAimMode_1494f40::vf_28() const { return 0xd5419ed3; }
// @func 0x001ab690
StringId32 Unk_LookAimMode_1494f88::vf_28() const { return 0x999a317e; }
// @func 0x001ab6a0
StringId32 Unk_LookAimMode_1494fd0::vf_28() const { return 0x0e463389; }
// @func 0x001ab6b0
StringId32 Unk_LookAimMode_1495018::vf_28() const { return 0xdef1ee42; }
// @func 0x001ab6c0
StringId32 Unk_LookAimAtPoint::vf_28() const { return 0x81e8ecb9; }
// @func 0x001ab6d0
StringId32 Unk_LookAimMode_1494cb8::vf_28() const { return 0xd1d42abb; }
// @func 0x001ab6e0
StringId32 Unk_LookAimMode_1494d00::vf_28() const { return 0xad6d5954; }
// @func 0x001ab6f0
StringId32 Unk_LookAimMode_1494d48::vf_28() const { return 0xcdbc1cf1; }
// @func 0x001ab700
StringId32 Unk_LookAimMode_1494d90::vf_28() const { return 0x9376583e; }

// ---------------------------------------------------------------------------
// Implicit destructors (empty D1, D0 = operator delete) and the base's empty slots.  The
// destructors are inline in the class declarations (unk/game-ai.h) and emitted here with the
// vtables.
// ---------------------------------------------------------------------------

// @func 0x001ab710 sym=_ZN23Unk_LookAimMode_1494dd8D1Ev
// @func 0x001ab720 sym=_ZN23Unk_LookAimMode_1494dd8D0Ev
// @func 0x001a9b40 sym=_ZN23Unk_LookAimMode_1494e20D1Ev
// @func 0x001ab770 sym=_ZN23Unk_LookAimMode_1494e20D0Ev
// @func 0x001ab7a0 sym=_ZN23Unk_LookAimMode_1494e68D1Ev
// @func 0x001ab7b0 sym=_ZN23Unk_LookAimMode_1494e68D0Ev
// @func 0x001aa060 sym=_ZN23Unk_LookAimMode_1494eb0D1Ev
// @func 0x001ab7e0 sym=_ZN23Unk_LookAimMode_1494eb0D0Ev
// @func 0x001aa070 sym=_ZN23Unk_LookAimMode_1494ef8D1Ev
// @func 0x001ab810 sym=_ZN23Unk_LookAimMode_1494ef8D0Ev
// @func 0x001aa080 sym=_ZN23Unk_LookAimMode_1494f40D1Ev
// @func 0x001ab840 sym=_ZN23Unk_LookAimMode_1494f40D0Ev
// @func 0x001ab870 sym=_ZN23Unk_LookAimMode_1494f88D1Ev
// @func 0x001ab880 sym=_ZN23Unk_LookAimMode_1494f88D0Ev
// @func 0x001ab030 sym=_ZN23Unk_LookAimMode_1494fd0D1Ev
// @func 0x001ab8b0 sym=_ZN23Unk_LookAimMode_1494fd0D0Ev
// @func 0x001ab8e0 sym=_ZN23Unk_LookAimMode_1495018D1Ev
// @func 0x001ab8f0 sym=_ZN23Unk_LookAimMode_1495018D0Ev
// @func 0x001ab920 sym=_ZN18Unk_LookAimAtPointD1Ev
// @func 0x001ab930 sym=_ZN18Unk_LookAimAtPointD0Ev
// @func 0x001ab940 sym=_ZN23Unk_LookAimMode_1494cb8D1Ev
// @func 0x001ab950 sym=_ZN23Unk_LookAimMode_1494cb8D0Ev
// @func 0x001ab960 sym=_ZN23Unk_LookAimMode_1494d00D1Ev
// @func 0x001ab970 sym=_ZN23Unk_LookAimMode_1494d00D0Ev
// @func 0x001ab980 sym=_ZN23Unk_LookAimMode_1494d48D1Ev
// @func 0x001ab990 sym=_ZN23Unk_LookAimMode_1494d48D0Ev
// @func 0x001ab9a0 sym=_ZN23Unk_LookAimMode_1494d90D1Ev
// @func 0x001ab9b0 sym=_ZN23Unk_LookAimMode_1494d90D0Ev
// (implicit: empty)

// @func 0x001ab730
void Unk_LookAimMode::Update(Process* p)
{
}

// @func 0x001ab760
void Unk_LookAimMode::vf_30()
{
}

// ---------------------------------------------------------------------------
// Copies into storage (slot +0x20) of the data-less modes.
// ---------------------------------------------------------------------------

// @func 0x001ab740
Unk_LookAimMode* Unk_LookAimMode_1494dd8::vf_20(void* pMem) const { return new (pMem) Unk_LookAimMode_1494dd8(); }
// @func 0x001ab780
Unk_LookAimMode* Unk_LookAimMode_1494e20::vf_20(void* pMem) const { return new (pMem) Unk_LookAimMode_1494e20(); }
// @func 0x001ab7c0
Unk_LookAimMode* Unk_LookAimMode_1494e68::vf_20(void* pMem) const { return new (pMem) Unk_LookAimMode_1494e68(); }
// @func 0x001ab7f0
Unk_LookAimMode* Unk_LookAimMode_1494eb0::vf_20(void* pMem) const { return new (pMem) Unk_LookAimMode_1494eb0(); }
// @func 0x001ab820
Unk_LookAimMode* Unk_LookAimMode_1494ef8::vf_20(void* pMem) const { return new (pMem) Unk_LookAimMode_1494ef8(); }
// @func 0x001ab850
Unk_LookAimMode* Unk_LookAimMode_1494f40::vf_20(void* pMem) const { return new (pMem) Unk_LookAimMode_1494f40(); }
// @func 0x001ab890
Unk_LookAimMode* Unk_LookAimMode_1494f88::vf_20(void* pMem) const { return new (pMem) Unk_LookAimMode_1494f88(); }
// @func 0x001ab8c0
Unk_LookAimMode* Unk_LookAimMode_1494fd0::vf_20(void* pMem) const { return new (pMem) Unk_LookAimMode_1494fd0(); }
// @func 0x001ab900
Unk_LookAimMode* Unk_LookAimMode_1495018::vf_20(void* pMem) const { return new (pMem) Unk_LookAimMode_1495018(); }
