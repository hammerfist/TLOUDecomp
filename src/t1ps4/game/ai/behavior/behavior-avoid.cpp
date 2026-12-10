// t1ps4/src/game/ai/behavior/behavior-avoid.cpp (TU 153, 0x123090..0x1262cd, 33 functions;
// 31 reconstructed here).  Reconstruction by o55-gbeh-3.  Path from the assert file string in
// ComputeAvoidPointCircle / ComputeAvoidPointCapsule ('pNavControl'); class and state names from
// the type record "BehaviorAvoid" (parent "BehaviorFsm") and the state records "Idle" and "Move".
//
// BehaviorAvoid (vtable 0x1483168, 0x160 bytes, type id 0x15a00e3f): keeps the NPC out of a
// segment that starts at an object (parameter handle) or a point and runs 8 m along a direction
// (sub_0125180).  Idle waits until sub_0125ce0 finds an avoid point (ComputeAvoidPoint*) and
// starts a BehaviorMoveTo there (Move); Move goes back to Idle when no avoid point is needed and
// the move is over.  Event 0x693a259d completes the behaviour, 0x7b12b052 answers the radius
// plus 2 m, 0x84683f26 answers the segment start in world space.
//
// Left out (released), with their names [string-evidence: assert function names]:
//   0x1236b0 ComputeAvoidPointCircle  (2793 bytes) and
//   0x124240 ComputeAvoidPointCapsule (2954 bytes): candidate point searches around the circle /
//   capsule with an inlined corelib/util/bigsort.h QuickSort, nav-control probes and debug text.
//
// The class is a file-local overlay: the other users (the Params constructor callers 0x25c350,
// 0x26c8b0, 0x271150..0x271460) are not reconstructed; move it to unk/behavior.h when they are.
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>    // vsnprintf (compat)

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_*
#include "unk/game-object.h"      // NdLocatableObject
#include "unk/ndlib-util.h"       // Unk_TypeRecord, sub_0becb40
#include "unk/gamelib-script.h"   // sub_0bebb00
#include "unk/camera.h"           // sub_074a020
#include "unk/ai-controller.h"    // Unk_NavCharacter, sub_0867170, sub_0869260, sub_086a680, sub_086a760
#include "unk/game-ai.h"
#include "unk/behavior.h"
#include "unk/behavior-params.h"   // BehaviorMoveTo

#define BEHAVIOR_AVOID_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-avoid.cpp"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const U32 kBehaviorAvoidTypeId = 0x15a00e3f;

static inline NdLocatableObject* Unk_NpcLocatable(Unk_Npc* pNpc) { return (NdLocatableObject*)(void*)pNpc; }
static inline Unk_NavCharacter* Unk_NpcNavChar(Unk_Npc* pNpc) { return (Unk_NavCharacter*)(void*)pNpc; }
static inline __m128 Unk_NpcPos110(Unk_Npc* pNpc) { return Unk_NavCharPos110(Unk_NpcNavChar(pNpc)); }
static inline U32& Unk_NpcField668(Unk_Npc* pNpc) { return *(U32*)((U8*)pNpc + 0x668); }   // npc +0x668 [V]

// A point stored as three floats (loaded back as (x, y, z, y)).
struct Unk_AvoidPoint { float x, y, z; };
// The segment to avoid, in the NPC's parent space (filled by sub_0125180). [V]
struct Unk_AvoidSegment
{
    Unk_AvoidPoint m_start;   // +0x00
    Unk_AvoidPoint m_end;     // +0x0c
};
static inline __m128 Load3(const Unk_AvoidPoint& p) { return _mm_setr_ps(p.x, p.y, p.z, p.y); }
static inline void Store3(Unk_AvoidPoint* p, __m128 v)
{
    p->x = _mm_cvtss_f32(v);
    p->y = _mm_cvtss_f32(_mm_movehdup_ps(v));
    p->z = _mm_cvtss_f32(_mm_permute_ps(v, 0xaa));
}

// Handle resolve as inlined here: the checked {record, id} lookup with the access hooks, without
// the fences of Unk_ProcessFromHandle.  [V 0x1251a7..0x12520b]  INFERRED helper.
static inline Process* Unk_AvoidResolve(Unk_ProcessHandleRec* pRec, U32 id)
{
    if (pRec == NULL || id == 0)
        return NULL;
    Process* p = pRec->m_pProcess;
    if (p == NULL || p->field_8c != id)
        return NULL;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    return p;
}
// The same test without the hooks. [V 0x125590]
static inline bool Unk_AvoidHandleValid(Unk_ProcessHandleRec* pRec, U32 id)
{
    if (pRec == NULL || id == 0)
        return false;
    Process* p = pRec->m_pProcess;
    return p != NULL && p->field_8c == id;
}

static inline __m128 ToParentSpace(const Locator* pPs, __m128 posWs)
{
    return UnkQ_InvRotate(pPs->m_rot.m, _mm_sub_ps(posWs, pPs->m_pos.m));
}

// Basis vectors of a rotation quaternion (x, y, z, w), as the image builds them: the 2(..) terms
// gathered with unpckhps, doubled, plus the unit lane.
static inline __m128 QuatAxisX(__m128 q)
{
    __m128 sq = _mm_mul_ps(q, q);
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 a = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat1(sq), UnkV_Splat2(sq)));
    __m128 b = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(r, r), _mm_set_ss(1.0f));
}
static inline __m128 QuatAxisY(__m128 q)
{
    __m128 sq = _mm_mul_ps(q, q);
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 a = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 b = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
    __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(r, r), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
}
static inline __m128 QuatAxisZ(__m128 q)
{
    __m128 sq = _mm_mul_ps(q, q);
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(r, r), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}
// 1 where 0 <= d, -1 where d < 0.
static inline __m128 SignOf(__m128 d)
{
    __m128 zero = _mm_setzero_ps();
    return _mm_or_ps(_mm_and_ps(_mm_cmplt_ps(d, zero), _mm_set1_ps(-1.0f)),
                     _mm_and_ps(_mm_cmple_ps(zero, d), _mm_set1_ps(1.0f)));
}
// a x (0, 1, 0), with the shuffles of the image's cross product (the constant side folded).
static inline __m128 CrossUp(__m128 a)
{
    const __m128 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    __m128 t = _mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(up, 9)), _mm_mul_ps(_mm_permute_ps(a, 9), up));
    return _mm_permute_ps(t, 9);
}

class BehaviorAvoid : public BehaviorFsm
{
public:
    struct Params   // 0xb0 bytes [V: members up to +0xa0, 16-byte aligned]
    {
        U32                   m_typeId;      // +0x00 [V][N]
        U32                   pad_04;
        Unk_ProcessHandleRec* m_hObjRec;     // +0x08 [V] object to avoid (handle record)
        U32                   m_hObjId;      // +0x10 [V] its process id
        U32                   pad_14[3];
        Unk_Vec4              field_20;      // +0x20 [V] point to avoid when there is no object
        Unk_Vec4              field_30;      // +0x30 [V] avoid direction (used when non-zero)
        float                 field_40;      // +0x40 [V] radius (6.0)
        float                 field_44;      // +0x44 [V] margin (1.0): blocked when farther than radius - margin
        U8                    field_48_0 : 1;   // +0x48 bit 0 [V] never hurry
        U8                    field_48_1 : 1;   //        bit 1 [V] always hurry (cleared by Reset)
        U8                    field_48_2 : 1;   //        bit 2 [V] no direction: zero-length segment
        U8                    pad_48 : 5;
        U8                    pad_49[3];
        float                 field_4c;      // +0x4c [V] copied to the move's +0x44 (1.5)
        float                 field_50;      // +0x50 [V] copied to the move's +0x48 (0)
        U32                   pad_54[3];
        Unk_LookAimStorage    m_lookAim;     // +0x60 [V] copied to the move
        I32                   field_a0;      // +0xa0 [V] copied to the move's +0x94 (-1); 2: no turn when blocked

        Params();
        void Reset();
    };

    class Idle : public Unk_BehaviorFsmState
    {
    public:
        Idle(const Unk_FsmStateDesc* pDesc) : Unk_BehaviorFsmState(pDesc) {}
        virtual ~Idle();
        virtual void OnEnter();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorAvoid* Self() const { return (BehaviorAvoid*)m_pSelf; }
    };

    class Move : public Unk_BehaviorFsmState
    {
    public:
        Move(const Unk_FsmStateDesc* pDesc) : Unk_BehaviorFsmState(pDesc) {}
        virtual ~Move();
        virtual void OnEnter();
        virtual void OnExit();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorAvoid* Self() const { return (BehaviorAvoid*)m_pSelf; }
    };

    BehaviorAvoid(const void* pRawParams);
    virtual ~BehaviorAvoid();
    virtual void vf_30(Unk_BehaviorRunner* pNpc, void* pEvent);
    virtual void vf_48();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);
    bool GoIdle();
    bool GoMove();
    bool sub_0125ce0(Unk_Npc* pNpc);

    Params m_params;     // +0x0a0 [V]
    bool   field_150;    // +0x150 [V] set by event 0x693a259d: complete on the next update
    U8     pad_151[3];
    I32    field_154;    // +0x154 [V] npc clock frame when the NPC last stood still in front of the segment
};   // 0x160 [V]

extern Unk_TypeRecord   g_1577dc0;   // BehaviorAvoid type record
extern Unk_FsmStateDesc g_1577e50;   // "Idle"
extern Unk_FsmStateDesc g_1577e68;   // "Move"

// 0x1577da0: a dword zeroed by the static initialiser, not otherwise used here (UNRESOLVED).
struct Unk_1577da0 { U32 m_value; Unk_1577da0() : m_value(0) {} };
Unk_1577da0 g_1577da0;

// Length of the avoid segment, every lane 8.0 (set by the static initialiser). [V 0x12622b]
static Unk_Vec4 g_1577db0(_mm_set1_ps(8.0f));

bool sub_0125180(Unk_Npc* pNpc, const BehaviorAvoid::Params* pParams, Unk_AvoidSegment* pOut);

// Not reconstructed (see the file header).
bool ComputeAvoidPointCircle(Unk_Vec4* pOut, Unk_Npc* pNpc, const Unk_Vec4& npcPos, Unk_Vec4 center,
                             float radius, bool flag);                                      // 0x1236b0
bool ComputeAvoidPointCapsule(Unk_Vec4* pOut, Unk_Npc* pNpc, const Unk_Vec4& npcPos, const Unk_Vec4& dir,
                              const Unk_AvoidSegment& seg, float radius, bool flag);        // 0x124240

// @func 0x00123090
// The basis axis of rotation q most aligned with dir (largest |dot|), signed towards dir.  No
// callers: inlined in sub_0125180.
Unk_Vec4 sub_0123090(const Unk_Vec4& dir, const Unk_Vec4& q)
{
    __m128 ax = QuatAxisX(q.m);
    __m128 dx = UnkV_Dot3(dir.m, ax);
    __m128 ay = QuatAxisY(q.m);
    __m128 dy = UnkV_Dot3(dir.m, ay);
    __m128 az = QuatAxisZ(q.m);
    __m128 dz = UnkV_Dot3(dir.m, az);
    __m128 absX = UnkV_Abs(dx), absY = UnkV_Abs(dy), absZ = UnkV_Abs(dz);
    if (UnkV_AllTrue(_mm_cmplt_ps(absY, absX))) {
        if (UnkV_AllTrue(_mm_cmplt_ps(absZ, absX)))
            return Unk_Vec4(_mm_mul_ps(SignOf(dx), ax));
    } else if (UnkV_AllTrue(_mm_cmplt_ps(absZ, absY))) {
        return Unk_Vec4(_mm_mul_ps(ay, SignOf(dy)));
    }
    return Unk_Vec4(_mm_mul_ps(az, SignOf(dz)));
}

// @func 0x00123290
// Distance from p to the segment a-b (to a when a and b are within 0.01), splatted.  No callers:
// inlined in sub_0124dd0.
Unk_Vec4 sub_0123290(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& p)
{
    Unk_Vec4 eps(_mm_set1_ps(0.01f));
    __m128 d;
    if (sub_06e0110(a, b, eps)) {
        d = _mm_sub_ps(p.m, a.m);
    } else {
        __m128 ab = _mm_sub_ps(b.m, a.m);
        __m128 t = _mm_mul_ps(UnkV_Dot3(_mm_sub_ps(p.m, a.m), ab), UnkV_RecipNR(UnkV_Dot3(ab, ab)));
        t = _mm_min_ps(_mm_max_ps(t, _mm_setzero_ps()), _mm_set1_ps(1.0f));
        d = _mm_sub_ps(p.m, _mm_add_ps(a.m, _mm_mul_ps(ab, t)));
    }
    return Unk_Vec4(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
}

// @func 0x00123410
// Component of (b - a) along the horizontal normal of the line c-d, on a's side (or along the
// direction c -> a when c and d are within 0.01), splatted.  No callers (inlined elsewhere).
Unk_Vec4 sub_0123410(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& c, const Unk_Vec4& d)
{
    Unk_Vec4 eps(_mm_set1_ps(0.01f));
    __m128 ab = _mm_sub_ps(b.m, a.m);
    __m128 dir;
    if (sub_06e0110(d, c, eps)) {
        __m128 ca = _mm_sub_ps(a.m, c.m);
        dir = UnkV_NormalizeOr(ca, UnkV_Dot3(ca, ca), _mm_set_ss(1.0f));
    } else {
        __m128 n = CrossUp(_mm_sub_ps(d.m, c.m));
        __m128 proj = _mm_mul_ps(n, UnkV_Dot3(_mm_sub_ps(a.m, c.m), n));
        dir = UnkV_NormalizeOr(proj, UnkV_Dot3(proj, proj), _mm_setzero_ps());
    }
    return Unk_Vec4(UnkV_Dot3(dir, ab));
}

// @func 0x001235d0 sym=_ZN13BehaviorAvoid6ParamsC2Ev
// Callers 0x25c350, 0x26c8b0, 0x271150, 0x2711d0, 0x271460.
BehaviorAvoid::Params::Params()
    : m_typeId(kBehaviorAvoidTypeId), m_hObjRec(NULL), m_hObjId(0), field_4c(1.5f), field_50(0.0f)
{
    field_a0 = -1;
    Reset();
}

// @func 0x00123640 sym=_ZN13BehaviorAvoid6Params5ResetEv
// No callers (inlined in the constructors): no object, no point or direction, radius 6, margin 1,
// clear bit 1.  [I name]
void BehaviorAvoid::Params::Reset()
{
    m_hObjRec = NULL;
    m_hObjId = 0;
    field_20.m = _mm_setzero_ps();
    field_30.m = _mm_setzero_ps();
    field_40 = 6.0f;
    field_44 = 1.0f;
    field_48_1 = 0;
}

// @func 0x00123670 sym=_ZN13BehaviorAvoid11TypeFactoryEPvS0_
// Type factory (the image names it BehaviorAvoid::$TypeFactory).
void* BehaviorAvoid::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x160);
    new (pMem) BehaviorAvoid(pParams);
    return pMem;
}

// @func 0x001241a0
// vsnprintf into a 16-byte buffer.  Callers ComputeAvoidPointCircle/Capsule and 0x6e26a0 (TU 706):
// probably a header inline emitted here [I].
void sub_01241a0(char* pBuf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(pBuf, 0x10, fmt, ap);
}

// @func 0x00124dd0
// Build the move-to parameters for the avoid point.  Not when sub_0869260 holds; no segment or the
// NPC farther than radius - margin from it sets *pBlocked.  The avoid point is searched around the
// start (segment shorter than FLT_MIN in XZ) or around the capsule.
bool sub_0124dd0(Unk_Npc* pNpc, const BehaviorAvoid::Params* pParams, BehaviorMoveTo::Params* pMove,
                 bool* pBlocked, bool flag)
{
    if (sub_0869260(Unk_NpcNavChar(pNpc)))
        return false;
    Unk_Vec4 npcPos(Unk_NpcPos110(pNpc));
    Unk_AvoidSegment seg;
    if (!sub_0125180(pNpc, pParams, &seg)) {
        *pBlocked = true;
        return false;
    }
    __m128 d = _mm_setr_ps(seg.m_end.x - seg.m_start.x, 0.0f, seg.m_end.z - seg.m_start.z, 0.0f);
    __m128 lenSq = UnkV_Dot3(d, d);
    Unk_Vec4 dir(UnkV_NormalizeOr(d, lenSq, _mm_set_ss(1.0f)));
    Unk_Vec4 a(Load3(seg.m_start));
    Unk_Vec4 b(Load3(seg.m_end));
    float dist = _mm_cvtss_f32(sub_0123290(a, b, npcPos).m);
    float radius = pParams->field_40;
    if (dist > radius - pParams->field_44) {
        *pBlocked = true;
        return false;
    }
    Unk_Vec4 target;
    if (UnkV_AllTrue(_mm_cmple_ps(UnkV_SafeSqrt(lenSq), _mm_set1_ps(1.17549435e-38f)))) {
        if (!ComputeAvoidPointCircle(&target, pNpc, npcPos, a, radius, flag))
            return false;
    } else if (!ComputeAvoidPointCapsule(&target, pNpc, npcPos, dir, seg, radius, flag)) {
        return false;
    }
    pMove->m_pos = target;
    pMove->field_4c = 0;
    pMove->field_94 = pParams->field_a0;
    pMove->field_48 = pParams->field_50;
    pMove->field_44 = pParams->field_4c;
    pMove->m_lookAim = pParams->m_lookAim;
    return true;
}

// Avoid direction when the parameters give none: the object's forward (Z) axis, or for an object
// of type 0x683456b5 the axis of it most aligned with the screen-0 camera's forward, 8 m long;
// zero without an object.  Inlined in sub_0125180. [V 0x1252ec..0x125583, 0x12574f]
static inline __m128 Unk_AvoidObjectDir(const BehaviorAvoid::Params* pParams)
{
    Process* pObj = Unk_AvoidResolve(pParams->m_hObjRec, pParams->m_hObjId);
    if (pObj == NULL)
        return _mm_setzero_ps();
    if (!sub_0bebb00(pObj->field_38, 0x683456b5)) {
        Locator objWs = ((NdLocatableObject*)pObj)->m_boundFrame.GetLocatorWs();
        return QuatAxisZ(objWs.m_rot.m);
    }
    Locator cam = sub_074a020(0);
    Unk_Vec4 camFwd(QuatAxisZ(cam.m_rot.m));
    Locator objWs = ((NdLocatableObject*)pObj)->m_boundFrame.GetLocatorWs();
    return _mm_mul_ps(sub_0123090(camFwd, objWs.m_rot).m, g_1577db0.m);
}

// @func 0x00125180
// The segment to avoid, in the NPC's parent space.  With a live object: from the object along the
// parameter direction (or Unk_AvoidObjectDir), flattened, normalised and 8 m long; a direction
// shorter than sqrt(0.1) in XZ gives a zero-length segment.  With a handle that is still valid
// here (never, after a failed resolve) false.  Without an object: from the parameter point along
// the parameter direction, or to the NPC; the end keeps the start's height.
bool sub_0125180(Unk_Npc* pNpc, const BehaviorAvoid::Params* pParams, Unk_AvoidSegment* pOut)
{
    if (Process* pObj = Unk_AvoidResolve(pParams->m_hObjRec, pParams->m_hObjId)) {
        const Locator* pPs = Unk_NpcLocatable(pNpc)->m_boundFrame.GetParentSpace();
        Locator objWs = ((NdLocatableObject*)pObj)->m_boundFrame.GetLocatorWs();
        Store3(&pOut->m_start, ToParentSpace(pPs, objWs.m_pos.m));
        __m128 dir;
        if (pParams->field_48_2)
            dir = _mm_setzero_ps();
        else if (UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(1.17549435e-38f),
                                           UnkV_Dot3(pParams->field_30.m, pParams->field_30.m))))
            dir = pParams->field_30.m;
        else
            dir = Unk_AvoidObjectDir(pParams);
        __m128 sq = _mm_mul_ps(dir, dir);
        if (UnkV_AllTrue(_mm_cmplt_ps(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)), _mm_set1_ps(0.1f)))) {
            pOut->m_end = pOut->m_start;
        } else {
            __m128 start = Load3(pOut->m_start);
            __m128 flat = _mm_blend_ps(dir, _mm_setzero_ps(), 2);
            __m128 n = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), _mm_setzero_ps());
            Store3(&pOut->m_end, _mm_add_ps(start, _mm_mul_ps(n, g_1577db0.m)));
        }
        return true;
    }
    if (Unk_AvoidHandleValid(pParams->m_hObjRec, pParams->m_hObjId))
        return false;
    __m128 pos = pParams->field_20.m;
    Store3(&pOut->m_start, pos);
    __m128 end;
    if (!pParams->field_48_2 &&
        UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(1.17549435e-38f), UnkV_Dot3(pParams->field_30.m, pParams->field_30.m))))
        end = _mm_add_ps(pParams->field_30.m, pos);
    else
        end = Unk_NpcPos110(pNpc);
    Store3(&pOut->m_end, end);
    pOut->m_end.y = _mm_cvtss_f32(_mm_movehdup_ps(pos));
    return true;
}

// @func 0x00125860 sym=_ZN13BehaviorAvoidC2EPKv
BehaviorAvoid::BehaviorAvoid(const void* pRawParams)
    : BehaviorFsm(kBehaviorAvoidTypeId), field_150(false), field_154((I32)0xc0000000)
{
    if (const Params* pParams = BehaviorPunOptional<Params>(pRawParams, m_typeId))
        m_params = *pParams;
}

// @func 0x00125a10 sym=_ZN13BehaviorAvoidD2Ev
// @func 0x00125a60 sym=_ZN13BehaviorAvoidD0Ev
BehaviorAvoid::~BehaviorAvoid()
{
}

// @func 0x00125ab0
// Start: base start, not completing, Idle.
void BehaviorAvoid::vf_50(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_50(pNpc);
    field_150 = false;
    m_fsm.SetupNextState(&g_1577e50, NULL, 0);
}

// @func 0x00125af0
// No callers (inlined elsewhere).
bool BehaviorAvoid::GoIdle()
{
    return m_fsm.SetupNextState(&g_1577e50, NULL, 0);
}

// @func 0x00125b10
// Stop: base stop, then sub_086a760 on the NPC.
void BehaviorAvoid::vf_58(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_58(pNpc);
    sub_086a760(Unk_NpcNavChar(pNpc));
}

// @func 0x00125b30
// Update unless failed or completed: complete when field_150 is set, else apply a pending state
// switch and update the current state.
void BehaviorAvoid::vf_60(Unk_Npc* pNpc)
{
    if (m_status == kStatusFailed || m_status == kStatusCompleted)
        return;
    if (field_150) {
        sub_010dae0();
        return;
    }
    m_fsm.sub_0c02960();
    if (Unk_BehaviorFsmState* pState = (Unk_BehaviorFsmState*)(void*)m_fsm.m_pState)
        pState->vf_30();
}

// @func 0x00125b90
// Events: 0x693a259d completes on the next update; 0x7b12b052 answers radius + 2 (float);
// 0x84683f26 answers the segment start in world space, boxed as a pointer to a local of this
// function (type 10).  The pointer dangles once this returns: original behaviour, kept.
void BehaviorAvoid::vf_30(Unk_BehaviorRunner* pRunner, void* pEventRaw)
{
    Unk_Event* pEvent = (Unk_Event*)pEventRaw;
    switch (pEvent->m_message) {
    case 0x693a259d:
        field_150 = true;
        break;
    case 0x7b12b052:
        *(float*)&pEvent->m_response.m_value = m_params.field_40 + 2.0f;
        pEvent->m_response.m_type = 6;
        break;
    case 0x84683f26: {
        Unk_Npc* pNpc = (Unk_Npc*)(void*)pRunner;
        Unk_AvoidSegment seg;
        if (sub_0125180(pNpc, &m_params, &seg)) {
            const Locator* pPs = Unk_NpcLocatable(pNpc)->m_boundFrame.GetParentSpace();
            Unk_Vec4 posWs(_mm_add_ps(UnkQ_Rotate(pPs->m_rot.m, Load3(seg.m_start)), pPs->m_pos.m));
            Unk_BoxedValue v;
            v.m_type = 10;
            sub_0becb40((void**)&v.m_value, &posWs);
            pEvent->m_response = v;
        }
        break;
    }
    }
}

// @func 0x00125cd0
// Vtable slot +0x48: empty.
void BehaviorAvoid::vf_48()
{
}

// @func 0x00125ce0
// Decide and drive the avoid move.  The NPC "waits" (field_154 restarted) while it stands still
// more than 5 m ahead along the segment and not within 2 m of the start; moving NPCs get
// sub_086a760, others sub_086a680 towards the start.  The move hurries (speed fields -1, mode 1)
// when the NPC waited at most 449 frames and is more than 5 m from the parameter point, or when
// parameter bit 1 is set, never with bit 0.  With an avoid point: retarget a running BehaviorMoveTo
// child or start a new one (true).  Blocked: unless field_a0 is 2, replace the child with a
// BehaviorTurnToFace (false).  Otherwise update npc +0x668 to the hurry flag while moving.
bool BehaviorAvoid::sub_0125ce0(Unk_Npc* pNpc)
{
    Unk_AvoidSegment seg;
    if (!sub_0125180(pNpc, &m_params, &seg))
        return false;
    __m128 d = _mm_setr_ps(seg.m_end.x - seg.m_start.x, seg.m_end.y - seg.m_start.y,
                           seg.m_end.z - seg.m_start.z, seg.m_end.y - seg.m_start.y);
    __m128 start = Load3(seg.m_start);
    Unk_Vec4 npcPos(Unk_NpcPos110(pNpc));
    Unk_Vec4 a(start);
    bool ahead = UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(5.0f), UnkV_Dot3(d, _mm_sub_ps(npcPos.m, start))));
    Unk_Vec4 two(_mm_set1_ps(2.0f));
    bool nearStart = sub_06e0110(npcPos, a, two);
    bool moving = sub_0867170(Unk_NpcNavChar(pNpc));
    Clock* pClock = Unk_NpcAsProcess(pNpc)->field_b0;
    if (ahead && !moving && !nearStart)
        field_154 = pClock->m_frame;
    I32 waited = pClock->m_frame - field_154;
    if (sub_0867170(Unk_NpcNavChar(pNpc)))
        sub_086a760(Unk_NpcNavChar(pNpc));
    else
        sub_086a680(Unk_NpcNavChar(pNpc), Unk_Vec4(start));
    bool hurry;
    if (waited <= 0x1c1) {
        Unk_Vec4 pos(Unk_NpcPos110(pNpc));
        Unk_Vec4 five(_mm_set1_ps(5.0f));
        hurry = !sub_06e0110(m_params.field_20, pos, five);
    } else {
        hurry = false;
    }
    if (m_params.field_48_0)
        hurry = false;
    else
        hurry = hurry || m_params.field_48_1;

    bool blocked = false;
    BehaviorMoveTo::Params move(0);
    if (sub_0124dd0(pNpc, &m_params, &move, &blocked, false)) {
        if (hurry) {
            move.field_48 = -1.0f;
            move.field_44 = -1.0f;
            move.field_4c = 1;
        }
        Behavior* pChild = m_pChildBehavior;
        if (pChild && sub_0bebb00(pChild->field_18, 0xba209099) &&
            !(pChild->m_status == kStatusFailed || pChild->m_status == kStatusCompleted)) {
            ((BehaviorMoveTo*)pChild)->sub_010c9c0(pNpc, &move.m_pos, move.field_4c);
            return true;
        }
        sub_010df00(pNpc);
        ChangeChildBehavior(pNpc, new BehaviorMoveTo(&move));
        return true;
    }
    if (blocked) {
        if (m_params.field_a0 != 2) {
            sub_010df00(pNpc);
            BehaviorTurnToFace::Params turn;
            turn.field_04 = 0;
            ChangeChildBehavior(pNpc, new BehaviorTurnToFace(&turn));
        }
    } else if (sub_0867170(Unk_NpcNavChar(pNpc))) {
        if ((Unk_NpcField668(pNpc) == 0) ^ hurry)
            Unk_NpcField668(pNpc) = hurry;
    }
    return false;
}

// @func 0x00126040 sym=_ZN13BehaviorAvoid4Idle12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorAvoid::Idle::$StateFactory).
Unk_BehaviorFsmState* BehaviorAvoid::Idle::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new Idle(pDesc);
}

// @func 0x00126080 sym=_ZN13BehaviorAvoid4Move12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorAvoid::Move::$StateFactory).
Unk_BehaviorFsmState* BehaviorAvoid::Move::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new Move(pDesc);
}

// @func 0x001260c0
// No callers (inlined elsewhere).
bool BehaviorAvoid::GoMove()
{
    return m_fsm.SetupNextState(&g_1577e68, NULL, 0);
}

// @func 0x001260e0 sym=_ZN13BehaviorAvoid4IdleD2Ev
// @func 0x001260f0 sym=_ZN13BehaviorAvoid4IdleD0Ev
BehaviorAvoid::Idle::~Idle()
{
}

// @func 0x00126100
void BehaviorAvoid::Idle::OnEnter()
{
    sub_0869fc0(Unk_NpcAsCharacter(Self()->m_pNpc), -1.0f);
}

// @func 0x00126120
// Move once there is an avoid move.
bool BehaviorAvoid::Idle::vf_30()
{
    BehaviorAvoid* pSelf = Self();
    if (pSelf->sub_0125ce0(pSelf->m_pNpc))
        pSelf->m_fsm.SetupNextState(&g_1577e68, NULL, 0);
    return true;
}

// @func 0x00126160 sym=_ZN13BehaviorAvoid4MoveD2Ev
// @func 0x00126170 sym=_ZN13BehaviorAvoid4MoveD0Ev
BehaviorAvoid::Move::~Move()
{
}

// INFERRED: empty.  The vtable slot (0x1483278) holds 0x10d1b0, a one-byte `ret` shared by many
// vtables (identical bodies folded at link time, TU 129), so this body has no address of its own.
void BehaviorAvoid::Move::OnEnter()
{
}

// @func 0x00126180
void BehaviorAvoid::Move::OnExit()
{
    BehaviorAvoid* pSelf = Self();
    pSelf->DestroyChildBehavior(pSelf->m_pNpc);
}

// @func 0x00126190
// Back to Idle when no avoid move is needed and the child is not a running BehaviorMoveTo.
bool BehaviorAvoid::Move::vf_30()
{
    BehaviorAvoid* pSelf = Self();
    if (!pSelf->sub_0125ce0(pSelf->m_pNpc)) {
        Behavior* pChild = pSelf->m_pChildBehavior;
        if (!pChild || !sub_0bebb00(pChild->field_18, 0xba209099) ||
            pChild->m_status == kStatusFailed || pChild->m_status == kStatusCompleted)
            pSelf->m_fsm.SetupNextState(&g_1577e50, NULL, 0);
    }
    return true;
}

Unk_FsmStateDesc g_1577e50;
Unk_FsmStateDesc g_1577e68;

static void RegisterTypes()
{
    StringId32 id = StringToStringId("BehaviorAvoid", true);
    sub_0beb8e0(&g_1577dc0, (void*)"BehaviorAvoid", id, (Unk_TypeCreateFn)BehaviorAvoid::TypeFactory, 0x160,
                StringToStringId("BehaviorFsm", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1577dc0, g_1520448);
    sub_00e9700(&g_1577e50, BehaviorAvoid::Idle::StateFactory, "Idle", 3);
    sub_00e9700(&g_1577e68, BehaviorAvoid::Move::StateFactory, "Move", 3);
}

// @func 0x00126200 sym=_GLOBAL__sub_I_behavior_avoid.cpp
// Static initialiser: g_1577da0, g_1577db0 (8, 8, 8, 8), the BehaviorAvoid type record (parent
// "BehaviorFsm") and the two state records (priority 3).
static struct Unk_Init153 { Unk_Init153() { RegisterTypes(); } } s_init153;
