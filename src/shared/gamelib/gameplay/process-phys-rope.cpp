// shared/src/gamelib/gameplay/process-phys-rope.cpp (TU 808, 0x7ca470..0x7cd65b, 46 functions).
// Reconstruction by recon-obj-c (Phase 3d).  Path from the assert strings.
//
// ProcessPhysRope: an NdDrawableObject that owns a rope simulation (embedded at +0x3e0)
// and may follow a process (handle +0x5f8).  Type record g_1645d30 "ProcessPhysRope"
// (parent "NdDrawableObject", 0x20000), state "Active" (g_1645dc0, priority 6).
//
// Names with image evidence: ProcessPhysRope, ProcessPhysRope::Active and their
// factories / destructors (DB, registration strings); SetTempLayerMask (assert function name).
// recon-obj-j extended the file (second pass).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/game-object.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

// ---------------------------------------------------------------------------
// External functions / data (roles [I]).
// ---------------------------------------------------------------------------
void  sub_094a160(void* pRope);                     // rope constructor
void  sub_094c050(void* pRope);                     // rope reset [I]
void  sub_094f3f0(void* pMgr, void* pRope);         // unregister the rope from g_16e2798 [I]
void  sub_094b320(float f, void* pRope, const void* a, const void* b, U32 flags);
void* sub_0953670(void* pOut, void* pRope, const void* pBox, void* p);
void  sub_07cc8e0(ProcessPhysRope* self, Process* pTarget);   // attach the rope ends to the target's bodies
void  sub_07cca60(ProcessPhysRope* self, Process* pTarget);   // detach them
void  sub_094f430(void* pMgr, void* pRope, I64 delta, uintptr_t lo, uintptr_t hi);   // relocate in the rope manager [I]
void  sub_094ac40(void* pRope, I64 delta, uintptr_t lo, uintptr_t hi);              // relocate the rope [I]
I32   sub_091e340(void* pComposite, StringId32 joint);   // body index of a joint, -1 when none
void  sub_094f050(void* pRope, void* pBody);            // attach a rope end to a rigid body [I]
void  sub_094f2f0(void* pRope, void* pBody);            // detach from a rigid body [I]
Unk_Vec4 sub_094ae40(void* pRope, float distance);      // point at a distance along the rope [I]
void  sub_094b330(float distance, void* pRope, const Unk_Vec4* pPos, U32 flags);   // pin a rope point [I]
U8*   sub_07dea90(Process* pObj);                       // anim/skeleton data of the object [I]
const Unk_Vec4* sub_09f6a80(void* pJoints, I32 index);  // joint position (first member of a Locator)
void* sub_07e0050(NdGameObject* pObj);                  // bounding-sphere owner (draw/visibility) [I]
void  sub_0ad0e30(void* p, const Unk_Vec4* pSphere);    // set bounding sphere [I]
Clock* sub_0a74fc0();                                   // game clock
struct Unk_WindPoint { float x, y, z, w; };             // 16-byte point passed by value (two SSE eightbytes) [V]
Unk_Float3 sub_0a33380(void* pWind, Unk_WindPoint p, float time);   // wind velocity at a point [I]
void* sub_09f9d20(void* pAnimCtrl, StringId32 layer);   // animation layer by id [I]
void  sub_09e1050(void* pLayer, StringId32 anim, const void* pParams);   // play an animation [I]
void  sub_07e9990(Unk_ProcessStateObj* pState);         // NdGameObject::Active::Enter (empty; TU 818)
void  sub_09f6ee0(void* pJoints, Unk_Mat44* pOut, U32 index);   // joint transform (object space) [I]
extern U8 g_177f750[];                                  // game globals: +0x28 wind system [I]
extern float g_15206b8;                                 // minimum spacing of wind samples (3.0) [V data]
extern U8 g_16e2798[];                              // rope manager
extern Unk_TypeRecord g_1645d30;                    // "ProcessPhysRope"
extern Unk_StateRecord g_1645dc0;                   // ProcessPhysRope "Active"
extern Unk_Vec4 g_1645de0;                          // initialised to FLT_MIN x 4 by the static initialiser
extern U8 g_1520448[];

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

class ProcessPhysRope::Active : public NdDrawableObject::Active
{
public:
    virtual ~Active();
    virtual void Enter();      // 0x7cb2e0
    virtual void Update();     // 0x7cb3d0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

inline ProcessPhysRope::ProcessPhysRope()
{
    sub_094a160(m_rope);
    field_5f8.m_pRec = NULL;
    field_5f8.m_id = 0;
}

// ===========================================================================

// @func 0x007ca470 sym=_ZL27ProcessPhysRope_TypeFactoryPvS_
// Name: DB 'ProcessPhysRope::$TypeFactory' [string-evidence].
__attribute__((used)) static void* ProcessPhysRope_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem == NULL)
        pMem = operator new(0x660);
    return new (pMem) ProcessPhysRope;
}

// @func 0x007ca4d0
// Name: DB 'ProcessPhysRope::Active::$StateFactory' [string-evidence].
Unk_ProcessStateObj* ProcessPhysRope::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007ca500
void ProcessPhysRope::vf_58()
{
    sub_0a802a0(this, &g_1645dc0);
}

// @func 0x007cb230
// INFERRED: reset the rope.
void sub_07cb230(ProcessPhysRope* self)
{
    sub_094c050(self->m_rope);
}

// @func 0x007cb240
// Events: 0x35b51789 / 0x299bf93f set / clear the rope byte +0x5a2, 0x971e51ca calls vf_658.
void ProcessPhysRope::vf_78(Unk_Event* pEvent)
{
    NdDrawableObject::vf_78(pEvent);
    switch (pEvent->m_message) {
    case 0x35b51789:
        UNK_AT(U8, this, 0x5a2) = 1;
        break;
    case 0x299bf93f:
        UNK_AT(U8, this, 0x5a2) = 0;
        break;
    case 0x971e51ca:
        vf_658();
        break;
    }
}

// @func 0x007cb290
void sub_07cb290(ProcessPhysRope* self, bool b)
{
    UNK_AT(U8, self, 0x5a2) = b ^ 1;
}

// @func 0x007cb2a0
void ProcessPhysRope::vf_158()
{
    if (UNK_AT(U8, this, 0x5a1) == 0)
        sub_094f3f0(g_16e2798, m_rope);
    NdDrawableObject::vf_158();
}

// @func 0x007cb4d0
void sub_07cb4d0(ProcessPhysRope* self)
{
    if (UNK_AT(U8, self, 0x42b)) {
        UNK_AT(U8, self, 0x42b) = 0;
        return;
    }
    UNK_AT(U64, self, 0x430) = self->field_620;
    self->field_638 &= 0xfd;
    self->field_628 = 0;
}

// @func 0x007cb510
void ProcessPhysRope::vf_658()
{
    sub_094c050(m_rope);
    UNK_AT(U8, this, 0x5a1) = 0;
}

// @func 0x007cc8a0
// INFERRED: empty function.
void sub_07cc8a0()
{
}

// @func 0x007cc8b0
// vf_660: follow the process a1.
void ProcessPhysRope::vf_660(U64 a1)
{
    Process* p = (Process*)a1;
    field_5f8.m_pRec = p ? p->m_pHandle : NULL;
    field_5f8.m_id = p ? p->field_8c : 0;
    sub_07cc8e0(this, p);
}

// @func 0x007ccbe0
void sub_07ccbe0(ProcessPhysRope* self)
{
    self->field_638 &= 0xfe;
    self->field_614 = 0;
    self->field_61c = -1.0f;
    self->vf_668();
}

// @func 0x007ccc10
void sub_07ccc10(float f, ProcessPhysRope* self, const Unk_Vec4* p)
{
    _mm_storeu_ps((float*)((U8*)self + 0x5d0), _mm_loadu_ps((const float*)&p[0]));
    _mm_storeu_ps((float*)((U8*)self + 0x5e0), _mm_loadu_ps((const float*)&p[1]));
    UNK_AT(float, self, 0x5f0) = f;
}

// @func 0x007ccd50
void sub_07ccd50(ProcessPhysRope* self, bool b)
{
    U64 v = UNK_AT(U64, self, 0x430);
    UNK_AT(U64, self, 0x430) = b ? (v | 0xe0) : (v & ~(U64)0xe0);
}

// @func 0x007cd2a0
// INFERRED: looks up the first rope sample above field_60c but always returns 0 (the
// index is not used; original behaviour kept).
float sub_07cd2a0(ProcessPhysRope* self)
{
    U32 n = UNK_AT(U32, self, 0x4b8);
    if (n >= 2 && (*UNK_AT(U8*, self, 0x4d0) & 1)) {
        const float* a = UNK_AT(const float*, self, 0x4c8);
        // UNRESOLVED: the original keeps this dead search; a modern compiler removes it.
        for (U32 i = 1; i < n; i++) {
            if (self->field_60c < a[i])
                break;
        }
    }
    return 0.0f;
}

// @func 0x007cd3d0
// INFERRED: rope query with the box (p, p) (sret result of sub_0953670).
void* sub_07cd3d0(void* pOut, ProcessPhysRope* self, const Unk_Vec4* p)
{
    __m128 v = _mm_loadu_ps((const float*)p);
    float box[6];
    box[0] = _mm_cvtss_f32(v);
    box[1] = _mm_cvtss_f32(_mm_movehdup_ps(v));
    box[2] = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v), 1)));
    box[3] = box[0];
    box[4] = box[1];
    box[5] = box[2];
    float tmp;
    sub_0953670(pOut, self->m_rope, box, &tmp);
    return pOut;
}

// @func 0x007cd430
void* sub_07cd430(void* pOut, ProcessPhysRope* self, const void* pBox, void* p)
{
    sub_0953670(pOut, self->m_rope, pBox, p);
    return pOut;
}

// @func 0x007cd450
void sub_07cd450(const ProcessPhysRope* self, Unk_Vec4* a, Unk_Vec4* b)
{
    _mm_storeu_ps((float*)a, _mm_loadu_ps((const float*)((const U8*)self + 0x5b0)));
    _mm_storeu_ps((float*)b, _mm_loadu_ps((const float*)((const U8*)self + 0x5c0)));
}

// @func 0x007cd470
void sub_07cd470(float f0, float f1, ProcessPhysRope* self, const void* a, const void* b)
{
    sub_094b320(f0, self->m_rope, a, b, 8);
    sub_094b320(f1, self->m_rope, a, b, 0x18);
}

// @func 0x007cd4c0
// INFERRED: the process type (+0x30) is one of three rope-related types.
bool sub_07cd4c0(const Process* p)
{
    U32 t = p->field_30;
    return t == 0xaaf85ead || t == 0xe35da4e7 || t == 0xf9cb4287;
}

// @func 0x007cd4e0
void sub_07cd4e0(float f0, float f1, ProcessPhysRope* self)
{
    float v = 0.0f <= f0 ? f0 : 0.0f;
    self->field_630 = f0 > 1.0f ? 1.0f : v;
    self->field_634 = f1;
}

// ===========================================================================
// Second pass (recon-obj-j).  The rope object at +0x3e0 is read in place [V]:
//   +0x3f0 float length, +0x42a / +0x42b U8, +0x42c float, +0x430 U64 layer mask,
//   +0x478 U32 point count, +0x480 Unk_Vec4* positions, +0x488 Unk_Vec4* velocities,
//   +0x4a0 float* distance along the rope per point, +0x4b0 U8* point flags (1 pinned,
//   4 attached), +0x4b8 U32 count of the second (skinned) array, +0x4c0 Unk_Vec4*,
//   +0x4c8 float*, +0x4d0 U8* flags, +0x4e0 / +0x4f0 Unk_Vec4 bounding box min / max,
//   +0x5a1 U8 rope not simulated, +0x5a3 U8 registered with the rope manager, +0x5a4 float.
// ===========================================================================

static inline float RopeDist(__m128 a, __m128 b)
{
    __m128 d = _mm_sub_ps(a, b);
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
}

// Rotate v by the unit quaternion q (v + 2 (w (q x v) + q x (q x v))), in the operation
// order of the inlined original sequence (0x7cadb4.., 0x7ccc82..).
static inline __m128 RopeQuatRotate(__m128 q, __m128 v)
{
    __m128 s = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(v, 9)), _mm_mul_ps(v, _mm_permute_ps(q, 9)));
    __m128 a = _mm_permute_ps(s, 9);
    __m128 c = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(a, 9)), _mm_permute_ps(_mm_mul_ps(q, s), 9));
    __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), a), _mm_permute_ps(c, 9));
    return _mm_add_ps(v, _mm_add_ps(r, r));
}

// @func 0x007cad40
// INFERRED: like sub_07cb090, but with the joints' world positions: the object's world
// locator applied to each joint's object-space transform (sub_09f6ee0, translation row).
void sub_07cad40(ProcessPhysRope* self)
{
    Locator loc = self->m_boundFrame.GetLocatorWs();
    U8* pAnim = sub_07dea90(self);
    void* pJoints = pAnim + 0x28;
    U32 last = (U32)(*(U16*)(*(U8**)pJoints + 0xe) - 1);
    Unk_Mat44 mat;
    sub_09f6ee0(pJoints, &mat, self->field_608);
    U32 j = self->field_608;
    __m128 base = _mm_add_ps(RopeQuatRotate(loc.m_rot.m, mat.row[3].m), loc.m_pos.m);
    UNK_AT(Unk_Vec4*, self, 0x480)[0].m = base;
    __m128 cur = base;
    float acc = 0.0f;
    float seg = 0.0f;
    for (U32 k = 1; k < UNK_AT(U32, self, 0x478); k++) {
        float t = UNK_AT(float*, self, 0x4a0)[k];
        if (j < last && t > seg + acc) {
            do {
                float s = seg + acc;
                j++;
                base = cur;
                sub_09f6ee0(pJoints, &mat, j);
                cur = _mm_add_ps(RopeQuatRotate(loc.m_rot.m, mat.row[3].m), loc.m_pos.m);
                acc = s;
                seg = RopeDist(cur, base);
            } while (j < last && t > seg + acc);
        }
        float f = (t - acc) / seg;
        UNK_AT(Unk_Vec4*, self, 0x480)[k].m =
            _mm_add_ps(base, _mm_mul_ps(_mm_sub_ps(cur, base), _mm_set1_ps(f)));
    }
}

// @func 0x007caff0
void ProcessPhysRope::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    if (UNK_AT(U8, this, 0x5a3) && !UNK_AT(U8, this, 0x5a1))
        sub_094f430(g_16e2798, m_rope, delta, lo, hi);
    sub_094ac40(m_rope, delta, lo, hi);
    uintptr_t v = (uintptr_t)field_640;
    if (v < hi && v >= lo && v)
        field_640 = (U8*)(v + delta);
    NdDrawableObject::vf_10(delta, lo, hi);
}

// @func 0x007cb090
// INFERRED: lay the rope points along the followed skeleton's joints starting at joint
// field_608: point k is placed at its rope distance, interpolated between consecutive
// joint positions (cumulative joint-to-joint lengths).
void sub_07cb090(ProcessPhysRope* self)
{
    U8* pAnim = sub_07dea90(self);
    void* pJoints = pAnim + 0x28;
    U32 last = (U32)(*(U16*)(*(U8**)pJoints + 0xe) - 1);
    U32 j = self->field_608;
    __m128 base = sub_09f6a80(pJoints, j)->m;
    Unk_Vec4* pts = UNK_AT(Unk_Vec4*, self, 0x480);
    pts[0].m = base;
    __m128 cur = base;
    float acc = 0.0f;
    float seg = 0.0f;
    for (U32 k = 1; k < UNK_AT(U32, self, 0x478); k++) {
        float t = UNK_AT(float*, self, 0x4a0)[k];
        if (j < last && t > seg + acc) {
            do {
                float s = seg + acc;
                j++;
                base = cur;
                cur = sub_09f6a80(pJoints, j)->m;
                acc = s;
                seg = RopeDist(cur, base);
            } while (j < last && t > seg + acc);
        }
        float f = (t - acc) / seg;
        UNK_AT(Unk_Vec4*, self, 0x480)[k].m =
            _mm_add_ps(base, _mm_mul_ps(_mm_sub_ps(cur, base), _mm_set1_ps(f)));
    }
}

// @func 0x007cb2e0
// Active::Enter: when the rope is not simulated, play animation 0x41c84248 on layer
// 0x7339d08c of the owner's anim control (assert 'Self().GetAnimControl()' [N]).
void ProcessPhysRope::Active::Enter()
{
    if (UNK_AT(U8, m_pOwner, 0x5a1)) {
        if (sub_07dcc00((NdGameObject*)m_pOwner) == NULL)
            RECON_ASSERT_FAIL("Self().GetAnimControl()",
                "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/process-phys-rope.cpp",
                "Enter", "", 0x137);
        void* pLayer = sub_09f9d20(sub_07dcc00((NdGameObject*)m_pOwner), 0x7339d08c);
        // Play parameters on the stack [V]: mode byte 2, a vector (0, 0, 1, 1), zeroed
        // fields, a default BoundFrame, then 0 / 0.3f / 2.  Field roles UNRESOLVED.
        struct {
            U8         m_mode;        // -0xa0
            U8         pad_01[3];
            float      m_vec[4];      // -0x9c
            U32        field_14;      // -0x8c
            U16        field_18;      // -0x88
            U8         field_1a;      // -0x86
            U8         pad_1b[5];
            BoundFrame m_frame;       // -0x80
            U32        field_80;      // -0x20
            float      m_blend;       // -0x1c
            U16        field_88;      // -0x18
        } params;
        params.m_mode = 2;
        params.m_vec[0] = 0.0f;
        params.m_vec[1] = 0.0f;
        params.m_vec[2] = 1.0f;
        params.m_vec[3] = 1.0f;
        params.field_1a = 0;
        params.field_18 = 0;
        params.field_14 = 0;
        params.field_80 = 0;
        params.m_blend = 0.3f;
        params.field_88 = 2;
        sub_09e1050(pLayer, 0x41c84248, &params);
    }
    sub_07e9990(this);
}

// @func 0x007cb3d0
// Active::Update: base update; count the temp layer-mask timer down and restore the
// mask at 0 (same body as sub_07cb4d0); move +0x5a4 toward field_630 at 1/field_634
// per second (snap when field_634 <= 0).
void ProcessPhysRope::Active::Update()
{
    ProcessPhysRope* self = (ProcessPhysRope*)m_pOwner;
    NdDrawableObject::Active::Update();
    float t = self->field_628;
    if (t > 0.0f) {
        t -= self->field_b0->m_deltaTime;
        self->field_628 = t;
        if (0.0f >= t) {
            self->field_628 = 0.0f;
            if (UNK_AT(U8, self, 0x42b)) {
                UNK_AT(U8, self, 0x42b) = 0;
            } else {
                UNK_AT(U64, self, 0x430) = self->field_620;
                self->field_638 &= 0xfd;
                self->field_628 = 0.0f;
            }
        }
    }
    float time = self->field_634;
    if (time > 0.0f) {
        float target = self->field_630;
        float rate = 1.0f / time;
        float step = GetProcessDeltaTime() * rate;
        step = step > 0.0f ? step : 0.0f;
        float cur = UNK_AT(float, self, 0x5a4);
        float diff = target - cur;
        float d;
        if (0.0f > diff)
            d = diff > -step ? diff : -step;
        else
            d = diff < step ? diff : step;
        UNK_AT(float, self, 0x5a4) = cur + d;
    } else {
        UNK_AT(float, self, 0x5a4) = self->field_630;
    }
}

// @func 0x007cc230
// INFERRED: grabbed-rope update (called by vf_348): blend field_614 toward 1 at twice the
// frame delta; pin the rope at the grab points a and b (blended with the rope's current
// points), measured from the last attached point; then, when a hand locator is set
// (+0x5d0 / +0x5e0 with offset +0x5f0), pin the remaining length to it as sub_07ccc40 does.
void sub_07cc230(ProcessPhysRope* self, const Unk_Vec4* a, const Unk_Vec4* b)
{
    float step = GetProcessDeltaTime() * 2.0f;
    step = step > 0.0f ? step : 0.0f;
    float cur = UNK_AT(float, self, 0x614);
    float diff = 1.0f - cur;
    float d;
    if (0.0f > diff)
        d = diff > -step ? diff : -step;
    else
        d = diff < step ? diff : step;
    float blend = cur + d;
    UNK_AT(float, self, 0x614) = blend;

    float dist;
    __m128 p;
    I32 i;
    for (i = (I32)UNK_AT(U32, self, 0x478) - 1; i >= 0; i--) {
        float di = UNK_AT(float*, self, 0x4a0)[i];
        if (UNK_AT(float, self, 0x42c) > di && (UNK_AT(U8*, self, 0x4b0)[i] & 4)) {
            dist = di;
            p = UNK_AT(Unk_Vec4*, self, 0x480)[i].m;
            break;
        }
    }
    if (i < 0) {
        dist = self->field_60c;
        p = sub_094ae40(self->m_rope, dist).m;
    }
    __m128 vblend = _mm_set1_ps(blend);
    float len = UNK_AT(float, self, 0x3f0);
    float d1 = dist + RopeDist(_mm_loadu_ps((const float*)a), p);
    d1 = d1 < len ? d1 : len;
    __m128 q = sub_094ae40(self->m_rope, d1).m;
    Unk_Vec4 pin(_mm_add_ps(q, _mm_mul_ps(vblend, _mm_sub_ps(_mm_loadu_ps((const float*)a), q))));
    sub_094b330(d1, self->m_rope, &pin, 2);
    UNK_AT(float, self, 0x42c) = d1;
    float d2 = d1 + RopeDist(_mm_loadu_ps((const float*)b), _mm_loadu_ps((const float*)a));
    len = UNK_AT(float, self, 0x3f0);
    d2 = d2 < len ? d2 : len;
    if (d2 - d1 > UNK_AT(float, self, 0x41c)) {
        __m128 q2 = sub_094ae40(self->m_rope, d2).m;
        Unk_Vec4 pin2(_mm_add_ps(q2, _mm_mul_ps(_mm_sub_ps(_mm_loadu_ps((const float*)b), q2), vblend)));
        sub_094b330(d2, self->m_rope, &pin2, 0x10);
    }
    float off = UNK_AT(float, self, 0x5f0);
    if (off > 0.0f) {
        __m128 hpos = _mm_loadu_ps((const float*)((U8*)self + 0x5d0));
        float f7 = (d2 + off + ((const float*)b)[1]) - _mm_cvtss_f32(_mm_movehdup_ps(hpos));
        len = UNK_AT(float, self, 0x3f0);
        f7 = len < f7 ? len : f7;
        if (f7 - d2 > UNK_AT(float, self, 0x41c)) {
            __m128 hrot = _mm_loadu_ps((const float*)((U8*)self + 0x5e0));
            Unk_Vec4 pts[2];
            pts[0].m = hpos;
            pts[1].m = _mm_add_ps(hpos, RopeQuatRotate(hrot, _mm_setr_ps(0.0f, 0.0f, -0.02f, 0.0f)));
            sub_094b330(f7, self->m_rope, &pts[0], 0);
            float f8 = f7 + 0.02f;
            if (UNK_AT(float, self, 0x3f0) >= f8)
                sub_094b330(f8, self->m_rope, &pts[1], 0x10);
            sub_094b330(UNK_AT(float, self, 0x3f0), self->m_rope, &pts[1], 0x10);
            self->field_61c = f8;
        }
    }
}

// @func 0x007cc640
// INFERRED: apply wind to the free rope points: sample the wind (g_177f750+0x28, +0x550)
// at points spaced at least g_15206b8 apart along the rope, scaled by field_62c and the
// segment length, added to the point velocities.
void sub_07cc640(ProcessPhysRope* self)
{
    if (!(self->field_62c > 0.0f))
        return;
    sub_094c050(self->m_rope);
    U8* pWindSys = *(U8**)(g_177f750 + 0x28);
    Clock* pClock = sub_0a74fc0();
    if (UNK_AT(U32, self, 0x478) < 2)
        return;
    float time = (float)pClock->m_frame / 300.0f;
    float last = -g_15206b8;
    __m128 wind = _mm_setzero_ps();
    for (U64 i = 1; i < UNK_AT(U32, self, 0x478); i++) {
        if (UNK_AT(U8*, self, 0x4b0)[i] & 1)
            continue;
        float* dist = UNK_AT(float*, self, 0x4a0);
        float d = dist[i];
        if (d - last > g_15206b8) {
            Unk_WindPoint p;
            _mm_storeu_ps(&p.x, UNK_AT(Unk_Vec4*, self, 0x480)[i].m);
            Unk_Float3 w = sub_0a33380(pWindSys + 0x550, p, time);
            wind = _mm_setr_ps(w.x, w.y, w.z, 0.0f);   // INFERRED: w lane is not meaningful
            dist = UNK_AT(float*, self, 0x4a0);
            d = dist[i];
            last = d;
        }
        float segLen = d - dist[i - 1];
        Unk_Vec4* vel = UNK_AT(Unk_Vec4*, self, 0x488);
        vel[i].m = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(wind, _mm_set1_ps(self->field_62c)),
                                         _mm_set1_ps(segLen)), vel[i].m);
    }
}

// @func 0x007cc7c0
// vf_350: base, then (when simulated) the bounding sphere of the rope box.
void ProcessPhysRope::vf_350()
{
    NdDrawableObject::vf_350();
    if (UNK_AT(U8, this, 0x5a1)) {
        UNK_AT(U8, this, 0x42a) = 1;
        return;
    }
    if (void* p = sub_07e0050(this)) {
        __m128 lo = UNK_AT(Unk_Vec4, this, 0x4e0).m;
        __m128 mid = _mm_mul_ps(_mm_add_ps(lo, UNK_AT(Unk_Vec4, this, 0x4f0).m), _mm_set1_ps(0.5f));
        __m128 half = _mm_sub_ps(lo, mid);
        __m128 r = UnkV_SafeSqrt(UnkV_Dot3(half, half));
        Unk_Vec4 sphere(_mm_blend_ps(mid, r, 8));
        sub_0ad0e30(p, &sphere);
    }
    return;   // INFERRED: frozen signature; nothing is returned
}

// Joints of the followed object the rope ends attach to [V].
static const StringId32 kRopeJoints[4] = { 0x64819adf, 0x56f87b24, 0xb42df599, 0x81dc7b7e };

// @func 0x007cc8e0
// Attach the rope to the target's rigid bodies of four joints (bodies are 0x120 bytes in
// the composite body's array at +0x48).
void sub_07cc8e0(ProcessPhysRope* self, Process* pTarget)
{
    void* pBody = ((NdGameObject*)pTarget)->field_210;
    if (pBody == NULL)
        return;
    for (int k = 0; k < 4; k++) {
        I32 i = sub_091e340(pBody, kRopeJoints[k]);
        if (i != -1)
            sub_094f050(self->m_rope, *(U8**)((U8*)pBody + 0x48) + (U32)i * 0x120);
    }
}

// @func 0x007cc9c0
// vf_668: stop following: detach from the followed process and clear the handle.
void ProcessPhysRope::vf_668()
{
    Unk_ProcessHandleRec* pRec = field_5f8.m_pRec;
    if (pRec == NULL || field_5f8.m_id == 0)
        return;
    Process* p = pRec->m_pProcess;
    if (p == NULL || p->field_8c != field_5f8.m_id)
        return;
    if (g_177157c | g_177157b)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    sub_07cca60(this, p);
    field_5f8.m_pRec = NULL;
    field_5f8.m_id = 0;
}

// @func 0x007cca60
void sub_07cca60(ProcessPhysRope* self, Process* pTarget)
{
    void* pBody = ((NdGameObject*)pTarget)->field_210;
    if (pBody == NULL)
        return;
    for (int k = 0; k < 4; k++) {
        I32 i = sub_091e340(pBody, kRopeJoints[k]);
        if (i != -1)
            sub_094f2f0(self->m_rope, *(U8**)((U8*)pBody + 0x48) + (U32)i * 0x120);
    }
}

// @func 0x007ccb40
// INFERRED: grab the rope between two points: reset (vf_658), store the lower point (by y)
// at +0x5b0 and the other at +0x5c0, mark the grab valid, then follow pTarget (vf_660).
void sub_07ccb40(ProcessPhysRope* self, Process* pTarget, const Unk_Vec4* a, const Unk_Vec4* b, bool keep)
{
    self->vf_658();
    __m128 va = _mm_loadu_ps((const float*)a);
    __m128 vb = _mm_loadu_ps((const float*)b);
    bool aHigher = UnkV_AllTrue(_mm_cmplt_ps(UnkV_Splat1(vb), UnkV_Splat1(va)));
    _mm_storeu_ps((float*)((U8*)self + 0x5b0), aHigher ? va : vb);
    _mm_storeu_ps((float*)((U8*)self + 0x5c0), _mm_loadu_ps((const float*)(aHigher ? b : a)));
    self->field_638 |= 1;
    if (!keep)
        UNK_AT(float, self, 0x614) = 1.0f;
    self->vf_660((U64)pTarget);
}

// @func 0x007ccc40
// INFERRED: pin the rope at distance f to the locator and 0.02 further along its -z axis.
void sub_07ccc40(float f, ProcessPhysRope* self, const Locator* pLoc)
{
    if (f > UNK_AT(float, self, 0x3f0))
        return;
    __m128 q = _mm_loadu_ps((const float*)&pLoc->m_rot);
    __m128 pos = _mm_loadu_ps((const float*)&pLoc->m_pos);
    Unk_Vec4 pts[2];
    pts[0].m = pos;
    pts[1].m = _mm_add_ps(pos, RopeQuatRotate(q, _mm_setr_ps(0.0f, 0.0f, -0.02f, 0.0f)));
    sub_094b330(f, self->m_rope, &pts[0], 0);
    float f2 = f + 0.02f;
    if (UNK_AT(float, self, 0x3f0) >= f2)
        sub_094b330(f2, self->m_rope, &pts[1], 0x10);
    sub_094b330(UNK_AT(float, self, 0x3f0), self->m_rope, &pts[1], 0x10);
    self->field_61c = f2;
}

// @func 0x007ccd80
// Name: SetTempLayerMask [string-evidence: assert function name].  Temporarily replace
// the rope's collision layer mask (mask & current) for `time` seconds (default 10 when
// time <= 0); a zero mask only sets +0x42b.
void SetTempLayerMask(float time, ProcessPhysRope* self, U64 mask)
{
    static const char kFile[] =
        "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/process-phys-rope.cpp";
    RECON_ASSERTF(!(self->field_638 & 2), "!m_tempLayerMaskActive", kFile, "SetTempLayerMask", 0x2ef,
                  "%s: Attempt to set temp layer mask more than once", self->vf_30());
    RECON_ASSERTF(!(self->field_638 & 4), "!m_layerMaskCached", kFile, "SetTempLayerMask", 0x2f0,
                  "%s: Attempt to set temp layer mask while grab points valid", self->vf_30());
    if (mask) {
        U64 cur = UNK_AT(U64, self, 0x430);
        self->field_620 = cur;
        UNK_AT(U64, self, 0x430) = mask & cur;
        self->field_638 |= 2;
    } else {
        UNK_AT(U8, self, 0x42b) = 1;
    }
    self->field_628 = 0.0f < time ? time : 10.0f;
}

// @func 0x007ccef0
// INFERRED: the last attached point (flag 4) below the distance +0x42c, or the point at
// field_60c along the rope.
void sub_07ccef0(const ProcessPhysRope* self, float* pDist, Unk_Vec4* pPos)
{
    for (I32 i = (I32)UNK_AT(U32, self, 0x478) - 1; i >= 0; i--) {
        float d = UNK_AT(float*, self, 0x4a0)[i];
        if (UNK_AT(float, self, 0x42c) > d && (UNK_AT(U8*, self, 0x4b0)[i] & 4)) {
            *pDist = d;
            _mm_storeu_ps((float*)pPos, UNK_AT(Unk_Vec4*, self, 0x480)[i].m);
            return;
        }
    }
    *(U32*)pDist = *(const U32*)&self->field_60c;
    Unk_Vec4 p = sub_094ae40((void*)self->m_rope, self->field_60c);
    _mm_storeu_ps((float*)pPos, p.m);
}

// Index of the first skinned sample beyond field_60c (loop shared by 0x7ccf90 / 0x7cd0e0).
static inline U32 FirstSampleAfter(const ProcessPhysRope* self, U32 n)
{
    const float* a = UNK_AT(const float*, self, 0x4c8);
    U32 i = 1;
    while (!(self->field_60c < a[i])) {
        i++;
        if (i >= n)
            break;
    }
    return i;
}

// @func 0x007ccf90
// INFERRED: the free (unpinned) stretch of the skinned points after field_60c: its first
// and last position and its length.  Returns false when there is none.
bool sub_07ccf90(const ProcessPhysRope* self, float* pLen, Unk_Vec4* pFirst, Unk_Vec4* pLast)
{
    *pLen = 0.0f;
    __m128 p0 = UNK_AT(Unk_Vec4*, self, 0x480)[0].m;
    _mm_storeu_ps((float*)pFirst, p0);
    _mm_storeu_ps((float*)pLast, p0);
    U32 n = UNK_AT(U32, self, 0x4b8);
    if (n < 2)
        return false;
    const U8* fl = UNK_AT(const U8*, self, 0x4d0);
    if (!(fl[0] & 1))
        return false;
    U32 i = FirstSampleAfter(self, n);
    if (i >= n || (fl[i] & 1))
        return false;
    const Unk_Vec4* q = UNK_AT(const Unk_Vec4*, self, 0x4c0);
    __m128 prev = q[i].m;
    _mm_storeu_ps((float*)pFirst, prev);
    _mm_storeu_ps((float*)pLast, prev);
    float len = 0.0f;
    for (i++; i < n; i++) {
        if (fl[i] & 1)
            break;
        __m128 c = q[i].m;
        len += RopeDist(c, prev);
        *pLen = len;
        _mm_storeu_ps((float*)pLast, c);
        prev = c;
    }
    return true;
}

// @func 0x007cd0e0
// INFERRED: length of that free stretch plus the distance from its first point to the
// rope start; 0 when there is none.
float sub_07cd0e0(const ProcessPhysRope* self)
{
    U32 n = UNK_AT(U32, self, 0x4b8);
    if (n < 2)
        return 0.0f;
    const U8* fl = UNK_AT(const U8*, self, 0x4d0);
    if (!(fl[0] & 1))
        return 0.0f;
    U32 i = FirstSampleAfter(self, n);
    if (i >= n || (fl[i] & 1))
        return 0.0f;
    const Unk_Vec4* q = UNK_AT(const Unk_Vec4*, self, 0x4c0);
    __m128 start = q[i].m;
    __m128 prev = start;
    float len = 0.0f;
    for (i++; i < n; i++) {
        if (fl[i] & 1)
            break;
        __m128 c = q[i].m;
        len += RopeDist(c, prev);
        prev = c;
    }
    Unk_Vec4 p = sub_094ae40((void*)self->m_rope, 0.0f);
    return RopeDist(start, p.m) + len;
}

// @func 0x007cd2f0
// INFERRED: the first attached point (flag 4) farther than `maxDist` from point 0, else
// the last point.
Unk_Vec4 sub_07cd2f0(const ProcessPhysRope* self, float maxDist)
{
    U32 n = UNK_AT(U32, self, 0x478);
    const Unk_Vec4* pts = UNK_AT(const Unk_Vec4*, self, 0x480);
    for (U64 i = 0; i < n; i++) {
        if (!(UNK_AT(U8*, self, 0x4b0)[i] & 4))
            continue;
        __m128 p = pts[i].m;
        if (RopeDist(pts[0].m, p) > maxDist)
            return Unk_Vec4(p);
    }
    return Unk_Vec4(pts[n - 1].m);
}

// @func 0x007cd520
ProcessPhysRope::~ProcessPhysRope()
{
}
// @func 0x007cd540 sym=_ZN15ProcessPhysRopeD0Ev
// (deleting destructor: operator delete)

// @func 0x007cd570
ProcessPhysRope::Active::~Active()
{
}
// @func 0x007cd580 sym=_ZN15ProcessPhysRope6ActiveD0Ev
// (deleting destructor: operator delete)

// @func 0x007cd5a0 sym=_GLOBAL__sub_I_process_phys_rope.cpp
// Static initialiser: type "ProcessPhysRope" (parent "NdDrawableObject", 0x20000), state
// "Active" (priority 6), and g_1645de0 = FLT_MIN in every lane.
static void RegisterTypes()
{
    static const char kName[] = "ProcessPhysRope";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1645d30, (void*)kName, id, ProcessPhysRope_TypeFactory, 0x20000,
                StringToStringId("NdDrawableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1645d30, g_1520448);
    sub_001b9a0(&g_1645dc0, kName, "Active", ProcessPhysRope::Active::StateFactory,
                StringToStringId("Active", true), 6);
    g_1645de0 = Unk_Vec4(_mm_set1_ps(1.17549435e-38f));
}
static struct Unk_Init808 { Unk_Init808() { RegisterTypes(); } } s_init808;
