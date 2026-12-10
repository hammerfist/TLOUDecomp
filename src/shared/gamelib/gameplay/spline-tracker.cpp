// spline-tracker.cpp
//
// TU 806, 67 functions, 0x007c4a70 .. 0x007c92c4.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/spline-tracker.cpp
//
// What it is: an object that tracks a distance along a spline of the spline manager
// (g_1643670, 300 slots of 0x120 bytes), with a ring of up to 4 queued spline transfers
// (SetupTransferRequest / CheckForTransfer) and a derived follower that moves the
// distance with a speed, acceleration and scale.  The $script:: spline natives at the
// end of the TU drive game objects through it.
//
// All 67 functions of the TU are reconstructed here (none byte-identical beyond the
// small accessors; see the DB for per-function status).
//
// Names with image evidence: GetLastTransferSpline (assert function name), the DB names
// SetupTransferRequest, CheckForTransfer, DetermineDistancePastTransferPoint_m,
// GetCurrentPoint, GetCurrentTangent, DcSplineLocatorAtDistance and the $script::
// natives.  Class names are placeholders (Unk_SplineTracker: INFERRED from the file
// name; the original class name is UNRESOLVED).
#include <float.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/gamelib-script.h"
#include "unk/game-object.h"
#include "unk/msg.h"        // sub_0c84640 (PrintToActiveMsgOutput)   // NdGameObject slots +0x30 / +0x248 / +0x440 / +0x458

// ---- spline manager (TUs 768-769 catmull-rom.cpp, outside the batch; roles INFERRED) ----
struct Unk_SplineTag              // 0x10 bytes [V stride]
{
    StringId32 m_key;             // +0x00
    U32        pad_04;
    U32        m_value;           // +0x08
    U32        pad_0c;
};
struct Unk_SplineData             // DC spline data [V offsets]
{
    StringId32     m_nameId;      // +0x00 name id
    U8             pad_04[0x0c];
    U32            m_type;        // +0x10 set by set-spline-type
    U32            pad_14;
    U32            m_numTags;     // +0x18
    U32            pad_1c;
    Unk_SplineTag* m_tags;        // +0x20
    U32            m_numPoints;   // +0x28 vertex count
    U32            pad_2c;
    Unk_Vec4*      m_points;      // +0x30 control points (16 bytes each)
};
struct Unk_Spline                 // object of a spline slot, 0x110 bytes
{
    U8              m_flags;      // +0x00 bit 2: deactivated (spline-activate) [V]
    U8              pad_01[0x0f];
    Unk_SplineData* m_pData;      // +0x10 spline data [V]
    U8              pad_18[0x110 - 0x18];
};
struct Unk_SplineSlot             // 0x120 bytes [V stride]
{
    void*      m_pUsed;           // +0x00 non-NULL when the slot is in use
    U64        pad_08;
    Unk_Spline m_spline;          // +0x10
};
// Weak reference to a spline: slot index + data pointer (0x10 bytes).
struct Unk_SplineHandle
{
    U32                   m_index;   // +0x00 0xffffffff = none
    U32                   pad_04;
    const Unk_SplineData* m_pData;   // +0x08 must equal the slot's spline data
};
// Position on a spline: segment index + parameter (returned packed in rax). [V]
struct Unk_SplineParam
{
    I32   m_segment;
    float m_t;
};
Unk_SplineSlot* sub_0782cd0(void* pLock);                                   // slot array
void            sub_078b000(Unk_SplineHandle* pHandle, const Unk_Spline* pSpline);   // handle constructor
float           sub_0785ea0(const Unk_Spline* pSpline);                  // length
float           sub_0788d20(const Unk_Spline* pSpline, const void* pPos, I32* pHint);   // distance of the closest point
const char*     sub_0784d80(const Unk_Spline* pSpline);                  // spline name (for messages)
void            sub_07835c0(Unk_Spline* pSpline);                        // rebuild after a control point changed [I]
Unk_SplineParam sub_0787200(const Unk_Spline* pSpline, float distance, I32* pHint);  // segment + t of a distance
Unk_Vec4        sub_07855e0(const Unk_Spline* pSpline, I32 index);       // control point [I]
Unk_Vec4        sub_0786340(const Unk_Spline* pSpline, I32 segment, float t);   // position [I]
Unk_Vec4        sub_0786720(const Unk_Spline* pSpline, I32 segment, float t);   // tangent [I]
U32             sub_0785870(const Unk_Spline* pSpline);                  // point count [I]
bool            sub_0785810(const Unk_Spline* pSpline);                  // looped [I]
// TU 777 parameter-list lookup (spline tags have the same 16-byte key/value layout):
const Unk_ParamEntry* sub_07a3700(StringId32 key, I32 count, const Unk_ParamEntry* pEntries);
const StringId32*     sub_07a3830(const Unk_ParamEntry* e, const StringId32* pDef);
void            sub_0bedd70(const char* fmt, ...);                       // script error print [I]
void            EvaluateLocal(const Unk_Spline* pSpline, I32 segment, float t, Unk_Vec4* pPos,
                              Unk_Vec4* pOut2, Unk_Vec4* pTangent);     // 0x786aa0 [DB name]
// 0x789590: distance of a spawner along a spline; false when the spawner is not found. [I]
bool            sub_0789590(float* pOut, StringId32 spawnerId, StringId32 splineId, const char* who);

// Callees outside gamelib/spline (signatures from the call sites):
inline void* operator new(size_t, void* p) noexcept { return p; }
extern int g_1647b98;     // 0 (bss): "don't advance" for optional arguments [V]
extern U8  g_1645b08;
extern U8  g_1646234[];   // debug options (bss); byte +0x14 enables the follower's speed print [V]; owner UNRESOLVED     // TU 806 bss byte cleared by wait-spline-distance [V]; role UNRESOLVED
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);   // send an event now (TU 1205)
bool  sub_0becf20(const Unk_BoxedValue* v, bool def);     // boxedvalue.cpp: as bool
float sub_0bed080(const Unk_BoxedValue* v, float def);    // boxedvalue.cpp: as float
void  sub_0bbd5a0(Unk_ScriptValue* argv);                 // script-manager.cpp: suspend the calling script [I]
void  sub_0c6f650(Locator* pOut, const Unk_Mat44& m);     // TU 1489: locator from a 4x4 matrix

static inline const Unk_Spline* Unk_ResolveSpline(const Unk_SplineHandle& h)
{
    if (h.m_index == 0xffffffffu)
        return NULL;
    if (sub_0782cd0(&g_1643670)[h.m_index].m_spline.m_pData != h.m_pData)
        return NULL;
    return &sub_0782cd0(&g_1643670)[h.m_index].m_spline;
}

// Queued transfer (0x28 bytes).
struct Unk_SplineTransfer
{
    Unk_SplineHandle m_spline;    // +0x00 target spline
    union {
        U64          m_value;     // +0x10
        struct {
            I32      m_mode;      // +0x10 0 none, 1 split (leave at m_point), 2 join (end of the current spline)
            float    m_point;     // +0x14 transfer distance
        };
    };
    Unk_SplineHandle m_from;      // +0x18 spline the transfer leaves
    Unk_SplineTransfer() : m_value(0)
    {
        sub_078b000(&m_spline, NULL);
        sub_078b000(&m_from, NULL);
    }
};

// Blend between the spline being left and the current one (0x38 bytes).  Member names
// m_pSplineA / m_pSplineB from the asserts in GetCurrentPoint [string-evidence].
struct Unk_SplineBlend
{
    const Unk_Spline* m_pSplineA;  // +0x00
    float             m_distA;     // +0x08
    I32*              m_pHintA;    // +0x10 (relocated by sub_07c4dd0)
    const Unk_Spline* m_pSplineB;  // +0x18
    float             m_distB;     // +0x20
    I32*              m_pHintB;    // +0x28 (relocated by sub_07c4dd0)
    float             m_t;         // +0x30 0: A only, 1: B only
};

// ---------------------------------------------------------------------------
// Spline tracker (vtable 0x14dffb8: two slots, no destructor).
// ---------------------------------------------------------------------------
class Unk_SplineTracker
{
public:
    Unk_SplineTracker();
    Unk_SplineTracker(const Unk_Spline* pSpline, float distance);
    virtual StringId32 vf_00() const;                          // type id
    virtual void       vf_08(const Unk_Spline* pSpline, bool b);   // set the spline (b: used by the follower; follow-spline passes it only to followers) [V]

    static I32 sub_07c4a70(I32 mode);
    void  sub_07c4da0(float distance);
    void  sub_07c4dd0(I64 delta, uintptr_t lo, uintptr_t hi);
    float sub_07c4e30() const;
    bool  sub_07c4f50();
    bool  SetupTransferRequest(const Unk_Spline* pInitialSpline, const Unk_Spline* pNewSpline, I32 mode,
                               Unk_SplineTransfer* transfer);
    bool  sub_07c5510(Unk_SplineTransfer* pOut, const Unk_Spline* pNew, I32 mode, const Unk_Spline* pCur);
    bool  sub_07c5660(const Unk_Spline* pSpline, I32 mode);
    void  sub_07c50a0(const Unk_Spline* pSpline, float offset);
    bool  CheckForTransfer();
    bool  sub_07c5bb0();
    const struct Unk_SplineBlend* sub_07c5be0();
    const Unk_Spline* sub_07c5f60(I32 n) const;
    bool  sub_07c6070(const Unk_Spline* pSpline, float distance);
    float DetermineDistancePastTransferPoint_m(const Unk_SplineTransfer* t) const;
    bool  sub_07c6380(const Unk_SplineTransfer* t, float* pOut);
    Unk_Vec4 GetCurrentPoint();
    Unk_Vec4 GetCurrentTangent();
    void  sub_07c6e70(const Unk_SplineTransfer* t) const;
    const Unk_Spline* GetLastTransferSpline() const;
    bool  sub_07c5ba0() const;
    StringId32 sub_07c6050() const;
    void  sub_07c6180();
    float sub_07c61c0() const;
    void  sub_07c61d0(float v);
    float sub_07c6370(bool b);
    Unk_Spline*       sub_07c6500();
    const Unk_Spline* sub_07c6560() const;
    StringId32 sub_07c65c0() const;
    void  sub_07c6630(const void* pPos);
    float sub_07c66d0(float d) const;
    float sub_07c66e0(float d, bool clamp) const;

    U64              pad_08;
    Unk_Vec4         m_point;           // +0x10 cached GetCurrentPoint (field_50 bit 1)
    Unk_Vec4         m_tangent;         // +0x20 cached GetCurrentTangent (field_50 bit 2)
    Unk_SplineHandle m_spline;          // +0x30
    float            m_distance;        // +0x40 virtual distance
    float            m_offset;          // +0x44 subtracted from spline distances
    I32              m_hint;            // +0x48 closest-point search hint, -1
    I32              field_4c;          // +0x4c -1; search hint on the spline being left
    U32              field_50;          // +0x50 cache bits (1 blend, 2 point, 4 tangent); 8 allows a big gap
    U32              pad_54;
    I32              field_58;          // +0x58 transfer ring: oldest slot
    U32              field_5c;          // +0x5c transfer ring: next slot
    I32              field_60;          // +0x60 queued transfers
    U32              pad_64;
    Unk_SplineTransfer* m_pTransfers;   // +0x68 ring storage (m_transfers)
    I32              m_maxTransfers;    // +0x70 4
    U32              pad_74;
    Unk_SplineTransfer m_transfers[4];  // +0x78
    Unk_SplineTransfer m_pending;       // +0x118
    Unk_SplineBlend  m_blend;           // +0x140 (sub_07c5be0)
    float            field_178;         // +0x178 >= 0
};

// Follower (vtable 0x14dffd8).  Class name [string-evidence, medium]: the spline natives
// test vf_00() == 0x518743f0 and otherwise print "... has a spline tracker, but it is not an
// AutoSplineTracker"; the base class name is UNRESOLVED (INFERRED: SplineTracker).
class AutoSplineTracker : public Unk_SplineTracker
{
public:
    AutoSplineTracker();
    AutoSplineTracker(const Unk_Spline* pSpline, float speed, float targetSpeed, float distance);
    virtual StringId32 vf_00() const;
    virtual void       vf_08(const Unk_Spline* pSpline, bool b);   // 0x7c7040

    void sub_07c6f70();
    void sub_07c7160(bool* pReachedEnd);
    void sub_07c7120(float speed);
    void sub_07c7140(float speed);
    void sub_07c7150(float scale);

    float field_17c;     // +0x17c speed change rate (critically damped spring state)
    float m_targetSpeed; // +0x180 ('Target speed' in the debug print of 0x7c7160)
    float m_curSpeed;    // +0x184 ('Current speed')
    float m_scale;       // +0x188 1.0: spring stiffness
    bool  m_wrap;        // +0x18c wrap the distance (looped spline) [V]
};

// @func 0x007c4a70
// Mode 1 -> 1, 2 -> 2, anything else -> 0.
I32 Unk_SplineTracker::sub_07c4a70(I32 mode)
{
    I32 r = (mode == 2) ? 2 : 0;
    if (mode == 1)
        r = mode;
    return r;
}

// @func 0x007c4a90 sym=_ZN17Unk_SplineTrackerC2Ev
Unk_SplineTracker::Unk_SplineTracker()
{
    sub_078b000(&m_spline, NULL);
    m_distance = 0.0f;
    m_offset = 0.0f;
    m_hint = -1;
    field_4c = -1;
    field_50 = 0;
    field_58 = 0;
    field_5c = 0;
    field_60 = 0;
    m_pTransfers = NULL;
    m_maxTransfers = 0;
    m_pTransfers = m_transfers;
    m_maxTransfers = 4;
    m_blend.m_pSplineA = NULL;
    m_blend.m_pHintB = NULL;
    m_blend.m_pHintA = NULL;
    m_blend.m_pSplineB = NULL;
    m_pending.m_value = 0;
}

// @func 0x007c4c00 sym=_ZN17Unk_SplineTrackerC2EPK10Unk_Splinef
Unk_SplineTracker::Unk_SplineTracker(const Unk_Spline* pSpline, float distance)
{
    sub_078b000(&m_spline, NULL);
    m_distance = 0.0f;
    m_offset = 0.0f;
    field_50 = 0;
    field_58 = 0;
    field_5c = 0;
    field_60 = 0;
    m_pTransfers = NULL;
    m_maxTransfers = 0;
    m_pTransfers = m_transfers;
    m_maxTransfers = 4;
    m_blend.m_pSplineA = NULL;
    m_blend.m_pHintB = NULL;
    m_blend.m_pHintA = NULL;
    m_blend.m_pSplineB = NULL;
    m_pending.m_value = 0;
    vf_08(pSpline, false);
    m_distance = distance;
    field_50 = 0;
    CheckForTransfer();
}

// @func 0x007c4da0
void Unk_SplineTracker::sub_07c4da0(float distance)
{
    m_distance = distance;
    field_50 = 0;
    CheckForTransfer();
}

// @func 0x007c4dc0
StringId32 Unk_SplineTracker::vf_00() const
{
    return 0xbed75a7f;
}

// @func 0x007c4dd0
// Relocate the internal pointers inside [lo, hi) by delta.
void Unk_SplineTracker::sub_07c4dd0(I64 delta, uintptr_t lo, uintptr_t hi)
{
    const uintptr_t a = (uintptr_t)m_blend.m_pHintA;
    if (a < hi && a >= lo && a)
        m_blend.m_pHintA = (I32*)(a + delta);
    const uintptr_t b = (uintptr_t)m_blend.m_pHintB;
    if (b < hi && b >= lo && b)
        m_blend.m_pHintB = (I32*)(b + delta);
    const uintptr_t p = (uintptr_t)m_pTransfers;
    if (p < hi && p >= lo && p)
        m_pTransfers = (Unk_SplineTransfer*)(p + delta);
}

// @func 0x007c4e30
// Length of the current spline (0 without one).
float Unk_SplineTracker::sub_07c4e30() const
{
    const Unk_Spline* s = Unk_ResolveSpline(m_spline);
    if (!s)
        return 0.0f;
    return sub_0785ea0(s);
}

// @func 0x007c4ea0
// Slot +0x08: switch to pSpline (the search hint is dropped when it changes).
void Unk_SplineTracker::vf_08(const Unk_Spline* pSpline, bool b)
{
    (void)b;
    if (Unk_ResolveSpline(m_spline) != pSpline)
        m_hint = -1;
    Unk_SplineHandle h;
    sub_078b000(&h, pSpline);
    m_spline = h;
    m_offset = 0.0f;
    field_50 = 0;
    sub_07c4f50();
}

// @func 0x007c50a0
// Same as vf_08 with a distance offset.
void Unk_SplineTracker::sub_07c50a0(const Unk_Spline* pSpline, float offset)
{
    if (Unk_ResolveSpline(m_spline) != pSpline)
        m_hint = -1;
    Unk_SplineHandle h;
    sub_078b000(&h, pSpline);
    m_spline = h;
    m_offset = offset;
    field_50 = 0;
    sub_07c4f50();
}

// @func 0x007c5740
// Name: assert function name 'GetLastTransferSpline' [string-evidence].
// Target spline of the newest queued transfer (NULL when none is queued).
const Unk_Spline* Unk_SplineTracker::GetLastTransferSpline() const
{
    (void)Unk_ResolveSpline(m_spline);
    if (field_60 == 0)
        return NULL;
    I32 iNewest = -1;
    if (field_60 > 0)
        iNewest = (I32)(field_5c ? field_5c : (U32)m_maxTransfers) - 1;
    RECON_ASSERT(iNewest >= 0, "iNewest >= 0",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/spline-tracker.cpp",
                 "GetLastTransferSpline", 0x12d);
    return Unk_ResolveSpline(m_pTransfers[iNewest % m_maxTransfers].m_spline);
}

// @func 0x007c5ba0
bool Unk_SplineTracker::sub_07c5ba0() const
{
    return field_60 != 0;
}

// @func 0x007c6050
// Name id of the newest transfer target (0 when none).
StringId32 Unk_SplineTracker::sub_07c6050() const
{
    const Unk_Spline* s = GetLastTransferSpline();
    if (s && s->m_pData)
        return s->m_pData->m_nameId;
    return 0;
}

// @func 0x007c6180
void Unk_SplineTracker::sub_07c6180()
{
    m_distance = sub_07c66e0(m_distance, true);
    m_offset = 0.0f;
    field_50 = 0;
}

// @func 0x007c61c0
float Unk_SplineTracker::sub_07c61c0() const
{
    return m_distance;
}

// @func 0x007c61d0
void Unk_SplineTracker::sub_07c61d0(float v)
{
    field_178 = 0.0f > v ? 0.0f : v;
}

// @func 0x007c6370
float Unk_SplineTracker::sub_07c6370(bool b)
{
    return sub_07c66e0(m_distance, b);
}

// @func 0x007c6500
Unk_Spline* Unk_SplineTracker::sub_07c6500()
{
    return (Unk_Spline*)Unk_ResolveSpline(m_spline);
}

// @func 0x007c6560
const Unk_Spline* Unk_SplineTracker::sub_07c6560() const
{
    return Unk_ResolveSpline(m_spline);
}

// @func 0x007c65c0
// Name id of the current spline (0 without one).
StringId32 Unk_SplineTracker::sub_07c65c0() const
{
    const Unk_Spline* s = Unk_ResolveSpline(m_spline);
    if (s && s->m_pData)
        return s->m_pData->m_nameId;
    return 0;
}

// @func 0x007c6630
// Snap the distance to the point of the spline closest to pPos.
void Unk_SplineTracker::sub_07c6630(const void* pPos)
{
    const Unk_Spline* s = Unk_ResolveSpline(m_spline);
    if (!s || !s->m_pData)
        return;
    m_distance = sub_0788d20(s, pPos, &m_hint) - m_offset;
    field_50 = 0;
    CheckForTransfer();
}

// @func 0x007c66d0
float Unk_SplineTracker::sub_07c66d0(float d) const
{
    return d - m_offset;
}

// ---- transfer requests and blending ----------------------------------------
#define SPLINE_TRACKER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/spline-tracker.cpp"

static inline Unk_SplineHandle Unk_MakeSplineHandle(const Unk_Spline* pSpline)
{
    Unk_SplineHandle h;
    sub_078b000(&h, pSpline);
    return h;
}

// Position / tangent of a spline at a distance.
static inline Unk_Vec4 Unk_SplinePointAt(const Unk_Spline* s, float distance, I32* pHint)
{
    const Unk_SplineParam p = sub_0787200(s, distance, pHint);
    return sub_0786340(s, p.m_segment, p.m_t);
}
static inline __m128 Unk_SplineDirAt(const Unk_Spline* s, float distance, I32* pHint)
{
    const Unk_SplineParam p = sub_0787200(s, distance, pHint);
    const __m128 v = sub_0786720(s, p.m_segment, p.m_t).m;
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_set_ss(1.0f));
}

static inline float Unk_Clamp01(float f)
{
    f = f > 0.0f ? f : 0.0f;
    return f < 1.0f ? f : 1.0f;
}

// INFERRED: two splines may be joined when their end points are less than 100 m apart.
static inline bool Unk_GapIsSmall(__m128 a, __m128 b)
{
    const __m128 d = _mm_sub_ps(a, b);
    return _mm_movemask_ps(_mm_add_ps(UnkV_Dot3(d, d), _mm_set1_ps(-10000.0f))) != 0;
}

// @func 0x007c4f50
// After the spline changed: a spline that carries a transfer tag (0xf515bd98: target
// spline name, 0x579f53b1: 0x91654a83 -> join, 0x1f198bb6 -> split) sets up m_pending;
// otherwise m_pending is cleared.
bool Unk_SplineTracker::sub_07c4f50()
{
    if (m_spline.m_index != 0xffffffffu
        && sub_0782cd0(&g_1643670)[m_spline.m_index].m_spline.m_pData == m_spline.m_pData) {
        const Unk_Spline* s = &sub_0782cd0(&g_1643670)[m_spline.m_index].m_spline;
        StringId32 noTarget = 0;
        if (s->m_pData) {
            const Unk_ParamEntry* e = sub_07a3700(0xf515bd98, s->m_pData->m_numTags,
                                                  (const Unk_ParamEntry*)s->m_pData->m_tags);
            if (e) {
                const StringId32 targetId = *sub_07a3830(e, &noTarget);
                if (targetId) {
                    StringId32 defMode = 0x91654a83;
                    StringId32 mode = 0x91654a83;
                    if (s->m_pData) {
                        e = sub_07a3700(0x579f53b1, s->m_pData->m_numTags,
                                        (const Unk_ParamEntry*)s->m_pData->m_tags);
                        if (e)
                            mode = *sub_07a3830(e, &defMode);
                    }
                    const Unk_Spline* pTarget = (const Unk_Spline*)sub_07824a0(&g_1643670, targetId, 0);
                    if (pTarget) {
                        SetupTransferRequest(s, pTarget,
                                             mode == 0x91654a83 ? 2 : (mode == 0x1f198bb6),
                                             &m_pending);
                        return true;
                    }
                }
            }
        }
    }
    m_pending.m_mode = 0;
    return false;
}

// @func 0x007c5160
// Mode 1 (split): leave pInitialSpline where it is closest to the first point of
// pNewSpline.  Other modes (join): enter pNewSpline where it is closest to the last point
// of pInitialSpline.  Fails when the gap is too big unless field_50 bit 8 is set.
bool Unk_SplineTracker::SetupTransferRequest(const Unk_Spline* pInitialSpline, const Unk_Spline* pNewSpline,
                                             I32 mode, Unk_SplineTransfer* transfer)
{
    RECON_ASSERT(pInitialSpline != NULL, "pInitialSpline != NULL", SPLINE_TRACKER_FILE,
                 "SetupTransferRequest", 0x87);
    RECON_ASSERT(pNewSpline != NULL, "pNewSpline != NULL", SPLINE_TRACKER_FILE, "SetupTransferRequest", 0x88);
    RECON_ASSERT(pInitialSpline != pNewSpline, "pInitialSpline != pNewSpline", SPLINE_TRACKER_FILE,
                 "SetupTransferRequest", 0x89);
    // INFERRED: GetSegmentCount() inlined as "point count > 1".
    const U32 nNewPoints = sub_0785870(pNewSpline);
    RECON_ASSERT(nNewPoints != 0 && nNewPoints != 1, "pNewSpline->GetSegmentCount() != 0", SPLINE_TRACKER_FILE,
                 "SetupTransferRequest", 0x8a);
    RECON_ASSERT(transfer != NULL, "transfer != NULL", SPLINE_TRACKER_FILE, "SetupTransferRequest", 0x8b);

    if (mode == 1) {
        const Unk_Vec4 first = sub_07855e0(pNewSpline, 0);
        const float d = sub_0788d20(pInitialSpline, &first, NULL);
        const Unk_Vec4 there = Unk_SplinePointAt(pInitialSpline, d, NULL);
        if (!Unk_GapIsSmall(first.m, there.m)) {
            sub_0bedd70("transfer-to-spline: Gap between splines '%s' and '%s' is too big\n",
                        sub_0784d80(pInitialSpline), sub_0784d80(pNewSpline));
            if (!(field_50 & 8))
                return false;
        }
        transfer->m_spline = Unk_MakeSplineHandle(pNewSpline);
        transfer->m_mode = 1;
        transfer->m_point = d;
        transfer->m_from = Unk_MakeSplineHandle(pInitialSpline);
        return true;
    }

    I32 iLastPoint = (I32)sub_0785870(pInitialSpline);
    RECON_ASSERT(iLastPoint > 0, "iLastPoint > 0", SPLINE_TRACKER_FILE, "SetupTransferRequest", 0xa7);
    iLastPoint--;
    const Unk_Vec4 last = sub_07855e0(pInitialSpline, iLastPoint);
    const float d = sub_0788d20(pNewSpline, &last, NULL);
    const Unk_Vec4 there = Unk_SplinePointAt(pNewSpline, d, NULL);
    if (!Unk_GapIsSmall(there.m, last.m)) {
        sub_0bedd70("transfer-to-spline: Gap between splines '%s' and '%s' is too big\n",
                    sub_0784d80(pInitialSpline), sub_0784d80(pNewSpline));
        if (!(field_50 & 8))
            return false;
    }
    transfer->m_spline = Unk_MakeSplineHandle(pNewSpline);
    transfer->m_mode = mode;
    transfer->m_point = d;
    transfer->m_from = Unk_MakeSplineHandle(pNewSpline);   // [V] the new spline again (not pInitialSpline)
    return true;
}

// @func 0x007c5510
// Validate a transfer-to-spline request (messages from the image); mode 0 or no current
// spline gives an immediate switch (m_mode 0).
bool Unk_SplineTracker::sub_07c5510(Unk_SplineTransfer* pOut, const Unk_Spline* pNew, I32 mode,
                                    const Unk_Spline* pCur)
{
    if (mode == 0 || pCur == NULL) {
        pOut->m_from = Unk_MakeSplineHandle(NULL);
        pOut->m_spline = Unk_MakeSplineHandle(pNew);
        pOut->m_value = 0;
        return true;
    }
    const char* curName = sub_0784d80(pCur);
    if (pNew == NULL) {
        sub_0bedd70("transfer-to-spline: New spline is NULL (cur spline is '%s')\n", curName);
        return false;
    }
    const char* newName = sub_0784d80(pNew);
    if (pNew == pCur) {
        sub_0bedd70("transfer-to-spline: Transfer to current spline '%s' -- IGNORED.\n", newName);
        return false;
    }
    U32 n = sub_0785870(pNew);
    if (n != 0 && n != 1)
        return SetupTransferRequest(pCur, pNew, mode, pOut);
    n = sub_0785870(pNew);
    if (n == 0 || n == 1)
        sub_0bedd70("transfer-to-spline: New spline '%s' has no segments.\n", newName);
    else if ((U32)field_60 >= 3)
        sub_0bedd70("transfer-to-spline: Too many queued transfer requests (transfer to '%s').\n", newName);
    else
        sub_0bedd70("transfer-to-spline: Unknown error ('%s' to '%s')\n", curName, newName);
    return false;
}

// @func 0x007c5660
// Queue a transfer to pSpline after the newest queued one (mode 0: switch now).
bool Unk_SplineTracker::sub_07c5660(const Unk_Spline* pSpline, I32 mode)
{
    Unk_SplineTransfer t;
    if (!sub_07c5510(&t, pSpline, mode, GetLastTransferSpline()))
        return false;
    if (t.m_mode == 0) {
        vf_08(pSpline, false);
        return true;
    }
    if ((U32)field_60 > 2)
        return false;
    field_60++;
    const I32 i = (I32)field_5c;
    field_5c = (i + 1 == m_maxTransfers) ? 0 : i + 1;
    m_pTransfers[i] = t;
    if (mode == 1)
        CheckForTransfer();
    return true;
}

// @func 0x007c5870
// Take the oldest queued transfer (or m_pending) once the distance passed its point.
bool Unk_SplineTracker::CheckForTransfer()
{
    bool fromQueue;
    Unk_SplineTransfer* t;
    if (field_60 > 0 && field_58 >= 0) {
        fromQueue = true;
        t = &m_pTransfers[field_58 % m_maxTransfers];
        if (!t)
            return false;
    } else {
        fromQueue = false;
        if (m_pending.m_mode == 0)
            return false;
        t = &m_pending;
    }
    if (!Unk_ResolveSpline(t->m_spline)) {
        if (!fromQueue)
            return false;
    } else {
        const Unk_Spline* pTarget = Unk_ResolveSpline(t->m_spline);
        if (pTarget != Unk_ResolveSpline(m_spline)) {
            float past = DetermineDistancePastTransferPoint_m(t);
            if (!(past >= 0.0f))
                return false;
            if (t->m_mode == 1) {
            } else if (t->m_mode == 2) {
                past += t->m_point;
            } else {
                RECON_ASSERT_FAIL("false", SPLINE_TRACKER_FILE, "CheckForTransfer", "", 0x1ef);
                past = 0.0f;
            }
            const float offset = past - m_distance;
            const Unk_Spline* pNew = Unk_ResolveSpline(t->m_spline);
            if (Unk_ResolveSpline(m_spline) != pNew)
                m_hint = -1;
            m_spline = Unk_MakeSplineHandle(pNew);
            m_offset = offset;
            field_50 = 0;
            sub_07c4f50();
            if (fromQueue) {
                field_60--;
                if (++field_58 >= m_maxTransfers)
                    field_58 -= m_maxTransfers;
            }
            return true;
        }
        if (!fromQueue)
            return false;
    }
    // drop a queued transfer whose target is gone or already current
    field_60--;
    if (++field_58 >= m_maxTransfers)
        field_58 -= m_maxTransfers;
    return false;
}

// @func 0x007c5bb0
// True while blending between two splines.
bool Unk_SplineTracker::sub_07c5bb0()
{
    const float t = sub_07c5be0()->m_t;
    return t > 0.0f && 1.0f > t;
}

// @func 0x007c5be0
// Blend state (cached, field_50 bit 1): after a split (mode 1) the previous spline fades
// out over field_178 metres; before a join (mode 2) the target spline fades in.
const Unk_SplineBlend* Unk_SplineTracker::sub_07c5be0()
{
    if (!(field_50 & 1)) {
        field_50 |= 1;
        const float d = sub_07c66e0(m_distance, true);
        const Unk_Spline* pCur = Unk_ResolveSpline(m_spline);
        m_blend.m_pSplineA = pCur;
        m_blend.m_distA = d;
        m_blend.m_pHintA = &m_hint;
        m_blend.m_pSplineB = NULL;
        m_blend.m_distB = 0.0f;
        m_blend.m_pHintB = NULL;
        m_blend.m_t = 0.0f;
        if (pCur && field_60 > 0 && field_58 >= 0) {
            const I32 iOldest = field_58;
            const I32 iPrev = iOldest > 0 ? iOldest - 1 : 3;
            if (iPrev >= 0 && field_178 > 0.01f) {
                Unk_SplineTransfer& t = m_pTransfers[iPrev % m_maxTransfers];
                if (t.m_mode == 1) {
                    m_blend.m_pSplineA = Unk_ResolveSpline(t.m_from);
                    m_blend.m_distA = d + t.m_point;
                    m_blend.m_pHintA = &field_4c;
                    m_blend.m_pSplineB = pCur;
                    m_blend.m_distB = d;
                    m_blend.m_pHintB = &m_hint;
                    const float f = d / field_178;
                    m_blend.m_t = f;
                    if (f >= 1.0f)
                        t.m_mode = 0;
                    m_blend.m_t = sqrtf(Unk_Clamp01(f));
                }
            }
            if (field_178 > 0.01f) {
                Unk_SplineTransfer& t = m_pTransfers[iOldest % m_maxTransfers];
                if (t.m_mode == 2) {
                    const float left = sub_0785ea0(pCur) - d;
                    m_blend.m_pSplineA = Unk_ResolveSpline(t.m_spline);
                    m_blend.m_distA = t.m_point - left;
                    m_blend.m_pHintA = &field_4c;
                    m_blend.m_pSplineB = pCur;
                    m_blend.m_distB = d;
                    m_blend.m_pHintB = &m_hint;
                    m_blend.m_t = sqrtf(Unk_Clamp01(left / field_178));
                }
            }
        }
    }
    return &m_blend;
}

// @func 0x007c5f60
// Target spline of the n-th queued transfer (the newest one when fewer are queued).
const Unk_Spline* Unk_SplineTracker::sub_07c5f60(I32 n) const
{
    const I32 count = field_60;
    U64 first = 0xffffffffu;
    if (count > 0)
        first = (U32)field_58;
    const Unk_Spline* r = NULL;
    if (count != 0 && n > 0) {
        for (I32 i = 1;; i++) {
            r = Unk_ResolveSpline(m_pTransfers[(I32)(first + i - 1) % m_maxTransfers].m_spline);
            if (count == i || i >= n)
                break;
        }
    }
    return r;
}

// @func 0x007c6070
// Switch to pSpline at a distance (a negative distance keeps the current one).
bool Unk_SplineTracker::sub_07c6070(const Unk_Spline* pSpline, float distance)
{
    if (Unk_ResolveSpline(m_spline) != pSpline)
        m_hint = -1;
    const float cur = sub_07c66e0(m_distance, true);
    m_distance = cur;
    m_offset = 0.0f;
    field_50 = 0;
    const float d = distance < 0.0f ? cur : distance;
    m_spline = Unk_MakeSplineHandle(pSpline);
    m_distance = d;
    field_50 = 0;
    CheckForTransfer();
    sub_07c4f50();
    field_50 = 0;
    return true;
}

// @func 0x007c61f0
// Distance past the transfer point (-1 without a current spline or for an unknown mode).
float Unk_SplineTracker::DetermineDistancePastTransferPoint_m(const Unk_SplineTransfer* t) const
{
    if (m_spline.m_index == 0xffffffffu)
        return -1.0f;
    const float d = m_distance + m_offset;
    const Unk_Spline* s = Unk_ResolveSpline(m_spline);
    if (!s)
        return -1.0f;
    if (t->m_mode == 2)
        return d - sub_0785ea0(s);
    if (t->m_mode != 1)
        return -1.0f;
    const float past = d - t->m_point;
    if (!sub_0785810(s))
        return past;
    const float len = sub_0785ea0(s);
    const float distancePast_m = past < 0.0f ? past + len : past;
    RECON_ASSERT(distancePast_m >= 0.0f, "distancePast_m >= 0.0f", SPLINE_TRACKER_FILE,
                 "DetermineDistancePastTransferPoint_m", 0x170);
    return len * 0.25f < distancePast_m ? distancePast_m - len : distancePast_m;
}

// @func 0x007c6380
// Distance (relative to m_distance) at which transfer t takes place; false when it
// cannot.  *pOut is m_offset on failure.
bool Unk_SplineTracker::sub_07c6380(const Unk_SplineTransfer* t, float* pOut)
{
    *pOut = m_offset;
    if (!Unk_ResolveSpline(t->m_spline))
        return false;
    if (Unk_ResolveSpline(t->m_spline) == Unk_ResolveSpline(m_spline))
        return false;
    const float past = DetermineDistancePastTransferPoint_m(t);
    float v = 0.0f;
    if (t->m_mode == 2) {
        if (!(past >= 0.0f))
            return false;
        v = past + t->m_point;
        if (v == FLT_MAX)
            return false;
    } else if (t->m_mode == 1) {
        if (!(past >= 0.0f))
            return false;
        v = past;
        if (v == FLT_MAX)
            return false;
    }
    *pOut = v - m_distance;
    return true;
}

// @func 0x007c66e0
// Spline distance of a virtual distance: wrapped on a looped spline, clamped to
// [0, length] otherwise (clamp == false: only the offset is applied).
float Unk_SplineTracker::sub_07c66e0(float d, bool clamp) const
{
    const float x = d + m_offset;
    if (!clamp)
        return x;
    const Unk_Spline* s = Unk_ResolveSpline(m_spline);
    if (s && sub_0785810(s)) {
        const Unk_Spline* s2 = Unk_ResolveSpline(m_spline);
        const float len = s2 ? sub_0785ea0(s2) : 0.0f;
        const float r = fmodf(x, len);
        return r < 0.0f ? r + len : r;
    }
    if (0.0f > x)
        return 0.0f;
    const Unk_Spline* s2 = Unk_ResolveSpline(m_spline);
    const float len = s2 ? sub_0785ea0(s2) : 0.0f;
    return len < x ? len : x;
}

// @func 0x007c6870
// Name: DB name [assert function name 'GetCurrentPoint'].  Cached (field_50 bit 2).
Unk_Vec4 Unk_SplineTracker::GetCurrentPoint()
{
    if (!(field_50 & 2)) {
        field_50 |= 2;
        if (!Unk_ResolveSpline(m_spline)) {
            m_point = Unk_Vec4(_mm_setzero_ps());
        } else {
            (void)Unk_ResolveSpline(m_spline);
            const Unk_SplineBlend& blend = *sub_07c5be0();
            if (blend.m_t > 0.0f && 1.0f > blend.m_t) {
                RECON_ASSERT(blend.m_pSplineA && blend.m_pSplineB, "blend.m_pSplineA && blend.m_pSplineB",
                             SPLINE_TRACKER_FILE, "GetCurrentPoint", 0x301);
                const __m128 a = Unk_SplinePointAt(blend.m_pSplineA, blend.m_distA, blend.m_pHintA).m;
                const __m128 b = Unk_SplinePointAt(blend.m_pSplineB, blend.m_distB, blend.m_pHintB).m;
                m_point = Unk_Vec4(_mm_add_ps(a, _mm_mul_ps(_mm_sub_ps(b, a), _mm_set1_ps(blend.m_t))));
            } else if (blend.m_t == 0.0f) {
                RECON_ASSERT(blend.m_pSplineA, "blend.m_pSplineA", SPLINE_TRACKER_FILE, "GetCurrentPoint", 0x308);
                m_point = Unk_SplinePointAt(blend.m_pSplineA, blend.m_distA, blend.m_pHintA);
            } else {
                RECON_ASSERT(blend.m_pSplineB, "blend.m_pSplineB", SPLINE_TRACKER_FILE, "GetCurrentPoint", 0x30d);
                m_point = Unk_SplinePointAt(blend.m_pSplineB, blend.m_distB, blend.m_pHintB);
            }
        }
    }
    return m_point;
}

// @func 0x007c6ae0
// Name: DB name [assert function name 'GetCurrentTangent'].  Unit tangent, cached
// (field_50 bit 4); (0,0,1) without a spline, (1,0,0) for a degenerate tangent.
Unk_Vec4 Unk_SplineTracker::GetCurrentTangent()
{
    if (!(field_50 & 4)) {
        field_50 |= 4;
        if (!Unk_ResolveSpline(m_spline)) {
            m_tangent = Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
        } else {
            (void)Unk_ResolveSpline(m_spline);
            const Unk_SplineBlend& blend = *sub_07c5be0();
            if (blend.m_t > 0.0f && 1.0f > blend.m_t) {
                RECON_ASSERT(blend.m_pSplineA && blend.m_pSplineB, "blend.m_pSplineA && blend.m_pSplineB",
                             SPLINE_TRACKER_FILE, "GetCurrentTangent", 0x328);
                const __m128 a = Unk_SplineDirAt(blend.m_pSplineA, blend.m_distA, blend.m_pHintA);
                const __m128 b = Unk_SplineDirAt(blend.m_pSplineB, blend.m_distB, blend.m_pHintB);
                m_tangent = Unk_Vec4(_mm_add_ps(a, _mm_mul_ps(_mm_sub_ps(b, a), _mm_set1_ps(blend.m_t))));
            } else if (blend.m_t == 0.0f) {
                RECON_ASSERT(blend.m_pSplineA, "blend.m_pSplineA", SPLINE_TRACKER_FILE, "GetCurrentTangent", 0x32f);
                m_tangent = Unk_Vec4(Unk_SplineDirAt(blend.m_pSplineA, blend.m_distA, blend.m_pHintA));
            } else {
                RECON_ASSERT(blend.m_pSplineB, "blend.m_pSplineB", SPLINE_TRACKER_FILE, "GetCurrentTangent", 0x334);
                m_tangent = Unk_Vec4(Unk_SplineDirAt(blend.m_pSplineB, blend.m_distB, blend.m_pHintB));
            }
        }
    }
    return m_tangent;
}

// @func 0x007c6e70
// Debug text of a queued transfer; the text and the position are computed and dropped
// (UNRESOLVED: the debug draw that used them is compiled out).
void Unk_SplineTracker::sub_07c6e70(const Unk_SplineTransfer* t) const
{
    const Unk_Spline* s = Unk_ResolveSpline(t->m_from);
    if (!s)
        return;
    const Unk_Vec4 pos = Unk_SplinePointAt(s, t->m_point, NULL);
    (void)pos;
    char text[0x100];
    snprintf(text, 0xff, "%.2f -> %s @ %.2f (real %.2f)", m_distance, t->m_mode == 1 ? "SPLIT" : "JOIN",
             t->m_point - m_offset, t->m_point);
}

// @func 0x007c6f70
void AutoSplineTracker::sub_07c6f70()
{
}

// @func 0x007c6f80 sym=_ZN17AutoSplineTrackerC2Ev
AutoSplineTracker::AutoSplineTracker()
{
    field_17c = 0;
    m_targetSpeed = 0.0f;
    m_curSpeed = 0.0f;
    m_scale = 1.0f;
}

// @func 0x007c6fd0
StringId32 AutoSplineTracker::vf_00() const
{
    return 0x518743f0;
}

// @func 0x007c6fe0 sym=_ZN17AutoSplineTrackerC2EPK10Unk_Splinefff
AutoSplineTracker::AutoSplineTracker(const Unk_Spline* pSpline, float targetSpeed, float speed,
                                       float distance)
    : Unk_SplineTracker(pSpline, distance)
{
    field_17c = 0;
    m_targetSpeed = targetSpeed;
    m_curSpeed = speed;
    m_scale = 1.0f;
}

// @func 0x007c7120
void AutoSplineTracker::sub_07c7120(float speed)
{
    m_curSpeed = speed;
    m_targetSpeed = speed;
    field_17c = 0;
}

// @func 0x007c7140
void AutoSplineTracker::sub_07c7140(float speed)
{
    m_targetSpeed = speed;
}

// @func 0x007c7150
void AutoSplineTracker::sub_07c7150(float scale)
{
    m_scale = scale;
}

// @func 0x007c7040
// Slot +0x08: the base switch, then the speeds restart from zero; b enables wrapping.
void AutoSplineTracker::vf_08(const Unk_Spline* pSpline, bool b)
{
    if (Unk_ResolveSpline(m_spline) != pSpline)
        m_hint = -1;
    m_spline = Unk_MakeSplineHandle(pSpline);
    m_offset = 0.0f;
    field_50 = 0;
    sub_07c4f50();
    m_curSpeed = 0.0f;
    m_targetSpeed = 0.0f;
    field_17c = 0.0f;
    m_wrap = b;
}

// @func 0x007c7160
// Per-frame update: m_curSpeed follows m_targetSpeed with a critically damped spring
// (stiffness m_scale; 1 + x + 0.48x^2 + 0.235x^3 approximates exp(x)), the distance
// advances by the speed and is wrapped (m_wrap) or clamped to the spline.  *pReachedEnd
// is set when the end of the spline was crossed this frame.
void AutoSplineTracker::sub_07c7160(bool* pReachedEnd)
{
    const float dt = GetProcessDeltaTime();
    const float k = m_scale;
    const float x = dt * k;
    const float inv = 1.0f / (1.0f + x + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    const float diff = m_curSpeed - m_targetSpeed;
    const float temp = dt * (field_17c + k * diff);
    field_17c = inv * (field_17c - k * temp);
    const float speed = m_targetSpeed + inv * (diff + temp);
    m_curSpeed = speed;

    const float oldDistance = m_distance;
    const float newDistance = GetProcessDeltaTime() * speed + oldDistance;
    float len = 0.0f;
    if (const Unk_Spline* s = Unk_ResolveSpline(m_spline))
        len = sub_0785ea0(s);
    m_distance = newDistance;
    field_50 = 0;
    CheckForTransfer();
    if (g_1646234[0x14]) {
        sub_0c84610(2);
        sub_0c84640("Spline dist:   %0.2f\n", (double)newDistance);
        sub_0c84610(2);
        sub_0c84640("Target speed:  %0.2f\n", (double)m_targetSpeed);
        sub_0c84610(2);
        sub_0c84640("Current speed: %0.2f\n", (double)m_curSpeed);
    }
    const float offset = m_offset;
    float d = offset + newDistance;
    if (pReachedEnd)
        *pReachedEnd = len > offset + oldDistance && d >= len;
    if (m_wrap) {
        d = fmodf(d, len);
        if (0.0f > d)
            d += len;
    }
    if (0.0f > d) {
        m_distance = -offset;
    } else if (d > len) {
        m_distance = len - offset;
    } else {
        return;
    }
    field_50 = 0;
    CheckForTransfer();
}

// ===========================================================================
// Script natives (registered by the static initialiser below).
// ===========================================================================

static const char kNoTracker[] = "%s: object '%s' is missing can-track-spline=1 in Charter\n";
static const char kNotAuto[] =
    "%s: Object '%s' has a spline tracker, but it is not an AutoSplineTracker -- ask a programmer to help";

static inline Unk_SplineTracker* Unk_GoTracker(Process* p)
{
    return (Unk_SplineTracker*)static_cast<NdGameObject*>(p)->vf_440();   // slot +0x440: spline tracker [V]
}

// @func 0x007c73c0 sym=_ZL11sub_07c73c0iP15Unk_ScriptValuePKv
// Name: '$script::spline-activate' [string-evidence].  (spline, active): bit 2 of the
// spline flags is "deactivated".
static Unk_ScriptValue sub_07c73c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Unk_Spline* pSpline = (Unk_Spline*)it.sub_0812d60(1, g_1520710, g_1520714);
    const bool active = it.sub_08119d0(true, g_1520714);
    U64 r = 0;
    if (pSpline) {
        sub_0776450(&g_1642b90, 1, "spline-activate '%s' -> %s", sub_0784d80(pSpline), active ? "#t" : "#f");
        r = 1;
        pSpline->m_flags = ((pSpline->m_flags & ~4) | (active << 2)) ^ 4;
    }
    return Unk_SV(r);
}

// @func 0x007c74a0 sym=_ZL11sub_07c74a0iP15Unk_ScriptValuePKv
// Name: '$script::spline-distance-spawner' [string-evidence].  (spline, spawner) -> distance.
static Unk_ScriptValue sub_07c74a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const StringId32 splineId = it.NextStringId(g_1520710, g_1520714);
    const StringId32 spawnerId = it.NextStringId(g_1520710, g_1520714);
    U64 r;
    if (splineId == 0 || spawnerId == 0) {
        it.sub_08118f0("%s: NULL or empty spawner name.\n", it.sub_0811900());
        r = 0;
    } else {
        float d;
        if (sub_0789590(&d, spawnerId, splineId, "spline-distance-spawner")) {
            r = *(U32*)&d;
        } else {
            it.sub_08118f0("%s: Unable to find spawner '%s'.\n", it.sub_0811900(), "");
            r = 0;
        }
    }
    return Unk_SV(r);
}

// @func 0x007c7590 sym=_ZL11sub_07c7590iP15Unk_ScriptValuePKv
// Name: '$script::spline-distance-locator' [string-evidence].  (spline, bound-frame) ->
// distance of the closest point.
static Unk_ScriptValue sub_07c7590(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Spline* pSpline = (const Unk_Spline*)it.sub_0812d60(0, g_1520710, g_1520714);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    float d = 0.0f;
    Unk_ScriptValue r;
    r.m_u64 = 0;
    if (pSpline && pFrame) {
        I32 hint = -1;
        Locator loc = pFrame->GetLocatorWs();
        Unk_Vec4 pos = loc.m_pos;
        d = sub_0788d20(pSpline, &pos, &hint);
        r.m_float = d;
    }
    return r;
}

// @func 0x007c7660 sym=_ZL25DcSplineLocatorAtDistanceiP15Unk_ScriptValuePKv
// Name: DB 'DcSplineLocatorAtDistance' [string-evidence: __FUNCTION__ of the assert];
// registered as 'spline-locator-at-distance'.  (spline, distance) -> BoundFrame in
// single-frame memory, oriented along the tangent (side = up x tangent).
static Unk_ScriptValue DcSplineLocatorAtDistance(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const Unk_Spline* pSpline = (const Unk_Spline*)args.sub_0812d60(0, g_1520710, g_1520714);
    const float dist = args.NextFloat(FLT_MAX, g_1520714);
    BoundFrame* pFrame = NULL;
    if (pSpline && dist != FLT_MAX) {
        const Unk_SplineParam p = sub_0787200(pSpline, dist, 0);
        Unk_Vec4 pos, v1, tangent;
        EvaluateLocal(pSpline, p.m_segment, p.m_t, &pos, &v1, &tangent);
        const __m128 t = tangent.m;
        const __m128 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        const __m128 ex = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        const __m128 zero = _mm_setzero_ps();
        // side = normalize(up x t), (1,0,0) when degenerate
        __m128 c = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(t, 9), up), _mm_mul_ps(t, ex));
        __m128 side = _mm_permute_ps(c, 9);
        side = UnkV_NormalizeOr(side, UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(side, side))), ex);
        // up' = normalize(t x side), (0,1,0) when degenerate
        __m128 c2 = _mm_sub_ps(_mm_mul_ps(t, _mm_permute_ps(side, 9)), _mm_mul_ps(_mm_permute_ps(t, 9), side));
        __m128 up2 = _mm_permute_ps(c2, 9);
        up2 = UnkV_NormalizeOr(up2, UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(up2, up2))), up);
        Unk_Mat44 m;
        m.row[0].m = _mm_blend_ps(side, zero, 8);
        m.row[1].m = _mm_blend_ps(up2, zero, 8);
        m.row[2].m = _mm_blend_ps(t, zero, 8);
        m.row[3].m = _mm_blend_ps(pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
        Unk_AllocContext ctx;
        ctx.field_00 = 0xb;   // single-frame memory [I]
        void* mem = sub_0c81270(0x60, &ctx, 0x10);
        Locator loc;
        sub_0c6f650(&loc, m);
        Unk_Binding binding;
        pFrame = new (mem) BoundFrame(loc, binding);
        RECON_ASSERT(args.sub_0811990(pFrame), "args.AllocSucceeded(pFrame)",
                     "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/spline-tracker.cpp",
                     "DcSplineLocatorAtDistance", 0x433);
    }
    return Unk_SVPtr(pFrame);
}

// @func 0x007c7920 sym=_ZL11sub_07c7920iP15Unk_ScriptValuePKv
// Name: '$script::follow-spline' [string-evidence].  (object, [spline], [flag]): event
// 0x985239f to the object first; when nobody handled it, set the tracker's spline.
static Unk_ScriptValue sub_07c7920(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    const StringId32 splineId = it.NextStringId(g_1647b94, g_1647b98);
    const Unk_Spline* pSpline = NULL;
    if (splineId)
        pSpline = (const Unk_Spline*)it.sub_0812d60(0, g_1520710, g_1520714);
    const bool flag = it.sub_08119d0(false, g_1520714);
    U64 r = 0;
    if (pObj) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        *(U32*)&p0.m_value = splineId;  p0.m_type = 3;
        *(U8*)&p1.m_value = flag;       p1.m_type = 1;
        p2.m_value = 0;                 p2.m_type = 0;
        p3.m_value = 0;                 p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0x985239f, pObj->m_pHandle, pObj->field_8c, &p0, &p1, &p2, &p3);
        if (ret.m_type == 0) {
            Unk_SplineTracker* pTracker = Unk_GoTracker(pObj);
            if (pTracker) {
                pTracker->vf_08(pSpline, pTracker->vf_00() == 0x518743f0 ? flag : false);
                static_cast<NdGameObject*>(pObj)->vf_248();
                r = 1;
            } else {
                it.sub_08118f0(kNoTracker, it.sub_0811900(), pObj->vf_30());
            }
        }
    }
    return Unk_SV(r);
}

// @func 0x007c7b00 sym=_ZL11sub_07c7b00iP15Unk_ScriptValuePKv
// Name: '$script::set-spline-follow-speed' [string-evidence].  (object, speed, [immediate]).
static Unk_ScriptValue sub_07c7b00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    const float speed = it.NextFloat(0.0f, g_1520714);
    const bool immediate = it.sub_08119d0(false, g_1520714);
    U64 r = 0;
    if (pObj) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        *(float*)&p0.m_value = speed;    p0.m_type = 6;
        *(U8*)&p1.m_value = immediate;   p1.m_type = 1;
        p2.m_value = 0;                  p2.m_type = 0;
        p3.m_value = 0;                  p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0x26344b84, pObj->m_pHandle, pObj->field_8c, &p0, &p1, &p2, &p3);
        if (ret.m_type == 0) {
            AutoSplineTracker* pTracker = (AutoSplineTracker*)Unk_GoTracker(pObj);
            if (!pTracker) {
                it.sub_08118f0(kNoTracker, it.sub_0811900(), pObj->vf_30());
            } else if (pTracker->vf_00() != 0x518743f0) {
                it.sub_08118f0(kNotAuto, it.sub_0811900(), pObj->vf_30());
            } else if (immediate) {
                pTracker->m_curSpeed = speed;
                pTracker->m_targetSpeed = speed;
                pTracker->field_17c = 0;
            } else {
                pTracker->m_targetSpeed = speed;
            }
        }
        r = 1;
    }
    return Unk_SV(r);
}

// @func 0x007c7d00 sym=_ZL11sub_07c7d00iP15Unk_ScriptValuePKv
// Name: '$script::set-spline-follow-acceleration' [string-evidence].  (object, scale).
static Unk_ScriptValue sub_07c7d00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    const float accel = it.NextFloat(1.0f, g_1520714);
    U64 r = 0;
    if (pObj) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        *(float*)&p0.m_value = accel;   p0.m_type = 6;
        p1.m_value = 0;                 p1.m_type = 0;
        p2.m_value = 0;                 p2.m_type = 0;
        p3.m_value = 0;                 p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0x7d6c9090, pObj->m_pHandle, pObj->field_8c, &p0, &p1, &p2, &p3);
        if (ret.m_type == 0) {
            AutoSplineTracker* pTracker = (AutoSplineTracker*)Unk_GoTracker(pObj);
            if (!pTracker)
                it.sub_08118f0(kNoTracker, it.sub_0811900(), pObj->vf_30());
            else if (pTracker->vf_00() != 0x518743f0)
                it.sub_08118f0(kNotAuto, it.sub_0811900(), pObj->vf_30());
            else
                pTracker->m_scale = accel;
        }
        r = 1;
    }
    return Unk_SV(r);
}

// @func 0x007c7ec0 sym=_ZL11sub_07c7ec0iP15Unk_ScriptValuePKv
// Name: '$script::set-spline-follow-distance' [string-evidence].  (object, distance).
static Unk_ScriptValue sub_07c7ec0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    const float dist = it.NextFloat(0.0f, g_1520714);
    U64 r = 0;
    if (pObj) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        *(float*)&p0.m_value = dist;    p0.m_type = 6;
        p1.m_value = 0;                 p1.m_type = 0;
        p2.m_value = 0;                 p2.m_type = 0;
        p3.m_value = 0;                 p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0x490dc812, pObj->m_pHandle, pObj->field_8c, &p0, &p1, &p2, &p3);
        if (ret.m_type == 0) {
            Unk_SplineTracker* pTracker = Unk_GoTracker(pObj);
            if (pTracker)
                pTracker->sub_07c4da0(dist);
            else
                it.sub_08118f0(kNoTracker, it.sub_0811900(), pObj->vf_30());
        }
        r = 1;
    }
    return Unk_SV(r);
}

// @func 0x007c8040 sym=_ZL11sub_07c8040iP15Unk_ScriptValuePKv
// Name: '$script::get-object-spline' [string-evidence].  Asks the object (event
// 0xdc3d0961); the answer's low word is the spline id, 0 when unanswered.
static Unk_ScriptValue sub_07c8040(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812670(g_1520710, g_1520714);
    U64 r = 0;
    if (pObj) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_value = 0; p0.m_type = 0;
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0xdc3d0961, pObj->m_pHandle, pObj->field_8c, &p0, &p1, &p2, &p3);
        r = ret.m_type != 0 ? (U32)ret.m_value : 0;
    }
    return Unk_SV(r);
}

// @func 0x007c8140 sym=_ZL11sub_07c8140iP15Unk_ScriptValuePKv
// Name: '$script::transfer-to-spline' [string-evidence].  (object, spline, [mode]):
// event 0xf515bd98 with the spline id and the mode mapped like sub_07c4a70.
static Unk_ScriptValue sub_07c8140(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* pObj = it.sub_0812670(g_1520710, g_1520714);
    const StringId32 splineId = it.NextStringId(g_1520710, g_1520714);
    const I32 mode = it.sub_08119f0(0, g_1520714);
    if (pObj) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        *(U32*)&p0.m_value = splineId;                       p0.m_type = 3;
        *(I32*)&p1.m_value = Unk_SplineTracker::sub_07c4a70(mode); p1.m_type = 2;
        p2.m_value = 0;                                      p2.m_type = 0;
        p3.m_value = 0;                                      p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0xf515bd98, pObj->m_pHandle, pObj->field_8c, &p0, &p1, &p2, &p3);
    }
    return Unk_SV(0);
}

// @func 0x007c8270 sym=_ZL11sub_07c8270iP15Unk_ScriptValuePKv
// Name: '$script::spline-transfer-pending?' [string-evidence].
static Unk_ScriptValue sub_07c8270(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    bool r = false;
    if (pObj) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_value = 0; p0.m_type = 0;
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0x3fb7b87, pObj->m_pHandle, pObj->field_8c, &p0, &p1, &p2, &p3);
        if (ret.m_type != 0) {
            r = sub_0becf20(&ret, false);
        } else {
            Unk_SplineTracker* pTracker = Unk_GoTracker(pObj);
            if (pTracker)
                r = pTracker->field_60 != 0;
            else
                it.sub_08118f0(kNoTracker, it.sub_0811900(), pObj->vf_30());
        }
    }
    return Unk_SV(r);
}

// @func 0x007c83e0 sym=_ZL11sub_07c83e0iP15Unk_ScriptValuePKv
// Name: '$script::wait-spline-distance' [string-evidence].  (object, distance): asks the
// object (slot +0x458) to signal the current track at the distance and suspends.
static Unk_ScriptValue sub_07c83e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    const float dist = it.NextFloat(FLT_MAX, g_1520714);
    SsInstance* pInst = it.sub_0813110(g_1520710);
    Unk_SsGroupInstance* pGroup = sub_0762560(sub_0761c10(), -1);
    Unk_SsTrackInstance* pTrack = (Unk_SsTrackInstance*)sub_0762610(sub_0761c10(), -1);
    if (pObj && pInst && pGroup && pTrack && sub_0773eb0(pGroup)) {
        if (dist < 1.70141173e38f) {   // FLT_MAX / 2 (0x7effffff)
            const bool waiting = static_cast<NdGameObject*>(pObj)->vf_458(
                (U64)sub_0773eb0(pGroup), (U64)(I64)pTrack->m_pTrackDef->field_04, dist);
            if (waiting) {
                sub_0776450(&g_1642b90, 1, "wait-spline-distance '%s' %.4f meters", pObj->vf_30(), (double)dist);
                g_1645b08 = 0;
                // INFERRED: the original passes the native name in rdi; the callee ignores it.
                ((void (*)(const char*))sub_07748e0)("wait-spline-distance");
                sub_0bbd5a0(argv);
            } else {
                sub_0776450(&g_1642b90, 1,
                            "wait-spline-distance '%s' %.4f meters (already there or not on spline - not waiting)",
                            pObj->vf_30(), (double)dist);
            }
        } else {
            it.sub_08118f0("wait-spline-distance: Invalid distance - not waiting.\n");
        }
    }
    return Unk_SV(0);
}

// @func 0x007c8590 sym=_ZL11sub_07c8590iP15Unk_ScriptValuePKv
// Name: '$script::get-spline-distance' [string-evidence].  -1 when unknown.
static Unk_ScriptValue sub_07c8590(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    float d = -1.0f;
    if (pObj) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_value = 0; p0.m_type = 0;
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0xda169d5e, pObj->m_pHandle, pObj->field_8c, &p0, &p1, &p2, &p3);
        if (ret.m_type != 0) {
            d = sub_0bed080(&ret, 0.0f);
        } else {
            Unk_SplineTracker* pTracker = Unk_GoTracker(pObj);
            if (pTracker) {
                d = pTracker->sub_07c66e0(pTracker->m_distance, true);
            } else {
                it.sub_08118f0(kNoTracker, it.sub_0811900(), pObj->vf_30());
                d = -1.0f;
            }
        }
    }
    return Unk_SVFloat(d);
}

// @func 0x007c8720 sym=_ZL11sub_07c8720iP15Unk_ScriptValuePKv
// Name: '$script::get-pending-spline-distance' [string-evidence].  Only the object's
// answer to event 0xd6704b5; -1 otherwise.
static Unk_ScriptValue sub_07c8720(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    Unk_ScriptValue r;
    r.m_u64 = 0xbf800000u;   // -1.0f
    if (pObj) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_value = 0; p0.m_type = 0;
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0xd6704b5, pObj->m_pHandle, pObj->field_8c, &p0, &p1, &p2, &p3);
        if (ret.m_type != 0) {
            r.m_u64 = 0;
            r.m_float = sub_0bed080(&ret, 0.0f);
        }
    }
    return r;
}

// @func 0x007c8840 sym=_ZL11sub_07c8840iP15Unk_ScriptValuePKv
// Name: '$script::get-spline-length' [string-evidence].
static Unk_ScriptValue sub_07c8840(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const Unk_Spline* pSpline = (const Unk_Spline*)it.sub_0812d60(0, g_1520710, g_1520714);
    Unk_ScriptValue r;
    r.m_u64 = 0;
    if (pSpline)
        r.m_float = sub_0785ea0(pSpline);
    return r;
}

// @func 0x007c88c0 sym=_ZL11sub_07c88c0iP15Unk_ScriptValuePKv
// Name: '$script::get-spline-index-count' [string-evidence].
static Unk_ScriptValue sub_07c88c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const Unk_Spline* pSpline = (const Unk_Spline*)it.sub_0812d60(0, g_1520710, g_1520714);
    U64 r = 0;
    if (pSpline) {
        if (pSpline->m_pData)
            r = pSpline->m_pData->m_numPoints;
        else
            it.sub_08118f0("get-spline-index-count: Invalid spline data for spline '%s'\n", sub_0784d80(pSpline));
    }
    return Unk_SV(r);
}

// @func 0x007c8960 sym=_ZL11sub_07c8960iP15Unk_ScriptValuePKv
// Name: '$script::set-spline-transfer-blend-distance' [string-evidence].
static Unk_ScriptValue sub_07c8960(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    const float d = it.NextFloat(0.0f, g_1520714);
    if (pObj) {
        Unk_SplineTracker* pTracker = Unk_GoTracker(pObj);
        if (pTracker)
            pTracker->sub_07c61d0(d);
        else
            it.sub_08118f0(kNoTracker, it.sub_0811900(), pObj->vf_30());
    }
    return Unk_SV(0);
}

// @func 0x007c8a30 sym=_ZL11sub_07c8a30iP15Unk_ScriptValuePKv
// Name: '$script::get-spline-point' [string-evidence].  (spline, index) -> point copy in
// single-frame memory (zero when the index is invalid).
static Unk_ScriptValue sub_07c8a30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Spline* pSpline = (const Unk_Spline*)it.sub_0812d60(0, g_1520710, g_1520714);
    const I32 index = it.sub_08119f0(-1, g_1520714);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;   // single-frame memory [I]
    Unk_Vec4* pOut = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
    pOut->m = _mm_setzero_ps();
    if (pSpline && pOut) {
        const Unk_SplineData* pData = pSpline->m_pData;
        if (!pData) {
            it.sub_08118f0("get-spline-point: Invalid spline data for spline '%s'\n", sub_0784d80(pSpline));
            pOut = NULL;
        } else if (index >= 0 && (U32)index < pData->m_numPoints) {
            *pOut = pData->m_points[index];
        } else {
            it.sub_08118f0("get-spline-point: Invalid index (%d) for spline '%s' with %d verts\n", index,
                           sub_0784d80(pSpline), pData->m_numPoints);
            pOut = NULL;
        }
    }
    return Unk_SVPtr(pOut);
}

// @func 0x007c8b60 sym=_ZL11sub_07c8b60iP15Unk_ScriptValuePKv
// Name: '$script::set-spline-point' [string-evidence].  (spline, index, point).
static Unk_ScriptValue sub_07c8b60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Unk_Spline* pSpline = (Unk_Spline*)it.sub_0812d60(0, g_1520710, g_1520714);
    const I32 index = it.sub_08119f0(-1, g_1520714);
    const Unk_Vec4* pPoint = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    if (pSpline && pPoint) {
        Unk_SplineData* pData = pSpline->m_pData;
        if (!pData) {
            it.sub_08118f0("set-spline-point: Invalid spline data for spline '%s'\n", sub_0784d80(pSpline));
        } else if (index >= 0 && (U32)index < pData->m_numPoints) {
            pData->m_points[index] = *pPoint;
            sub_07835c0(pSpline);
        } else {
            it.sub_08118f0("set-spline-point: Invalid index (%d) for spline '%s' with %d verts\n", index,
                           sub_0784d80(pSpline), pData->m_numPoints);
        }
    }
    return Unk_SV(0);
}

// @func 0x007c8c70 sym=_ZL11sub_07c8c70iP15Unk_ScriptValuePKv
// Name: '$script::set-spline-type' [string-evidence].  (spline, type): writes the type
// into every spline-type tag (keys 0xcf8f2c99, 0x4c1a3cbf, 0x25666a68) and the data.
static Unk_ScriptValue sub_07c8c70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Spline* pSpline = (const Unk_Spline*)it.sub_0812d60(0, g_1520710, g_1520714);
    const StringId32 type = it.NextStringId(g_1520710, g_1520714);
    if (pSpline) {
        Unk_SplineData* pData = pSpline->m_pData;
        if (!pData) {
            it.sub_08118f0("set-spline-type (%s): Invalid spline data\n", sub_0784d80(pSpline));
        } else {
            bool found = false;
            for (U64 i = 0; i < pData->m_numTags; i++) {
                const StringId32 key = pData->m_tags[i].m_key;
                if (key == 0xcf8f2c99 || key == 0x4c1a3cbf || key == 0x25666a68) {
                    pData->m_tags[i].m_value = type;
                    found = true;
                }
            }
            if (found)
                pData->m_type = type;
            else
                it.sub_08118f0("set-spline-type (%s): No spline type tag found. Set spline type tag in Charter "
                               "before calling set-spline-type\n",
                               sub_0784d80(pSpline));
        }
    }
    return Unk_SV(0);
}

// @func 0x007c8d90 sym=_ZL11sub_07c8d90iP15Unk_ScriptValuePKv
// Name: '$script::get-closest-spline-index' [string-evidence].  (spline, bound-frame) ->
// index of the nearest control point (the frame's world locator is recomputed per point).
static Unk_ScriptValue sub_07c8d90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Spline* pSpline = (const Unk_Spline*)it.sub_0812d60(0, g_1520710, g_1520714);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    I64 best = 0;
    if (pSpline && pFrame) {
        const Unk_SplineData* pData = pSpline->m_pData;
        if (!pData) {
            it.sub_08118f0("get-spline-point: Invalid spline data for spline '%s'\n", sub_0784d80(pSpline));
            best = 0;
        } else {
            I32 idx = 0;
            if (pData->m_numPoints != 0) {
                float minD = FLT_MAX;
                for (U64 i = 0; i < pData->m_numPoints; i++) {
                    Locator loc = pFrame->GetLocatorWs();
                    const __m128 d = _mm_sub_ps(loc.m_pos.m, pData->m_points[i].m);
                    const float d2 = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, d)));
                    if (minD > d2)
                        idx = (I32)i;
                    minD = d2 < minD ? d2 : minD;
                }
            }
            best = idx;
        }
    }
    return Unk_SV((U64)best);
}

// @func 0x007c8ef0 sym=_GLOBAL__sub_I_spline_tracker.cpp
// Static initialiser: the 21 spline natives.
Unk_ScriptNativeRecord g_1645b18, g_1645b30, g_1645b48, g_1645b60, g_1645b78, g_1645b90, g_1645ba8,
    g_1645bc0, g_1645bd8, g_1645bf0, g_1645c08, g_1645c20, g_1645c38, g_1645c50, g_1645c68, g_1645c80,
    g_1645c98, g_1645cb0, g_1645cc8, g_1645ce0, g_1645cf8;
static void RegisterNatives()
{
    RECON_REGISTER_NATIVE(g_1645b18, "spline-activate", sub_07c73c0);
    RECON_REGISTER_NATIVE(g_1645b30, "spline-distance-spawner", sub_07c74a0);
    RECON_REGISTER_NATIVE(g_1645b48, "spline-distance-locator", sub_07c7590);
    RECON_REGISTER_NATIVE(g_1645b60, "spline-locator-at-distance", DcSplineLocatorAtDistance);
    RECON_REGISTER_NATIVE(g_1645b78, "follow-spline", sub_07c7920);
    RECON_REGISTER_NATIVE(g_1645b90, "set-spline-follow-speed", sub_07c7b00);
    RECON_REGISTER_NATIVE(g_1645ba8, "set-spline-follow-acceleration", sub_07c7d00);
    RECON_REGISTER_NATIVE(g_1645bc0, "set-spline-follow-distance", sub_07c7ec0);
    RECON_REGISTER_NATIVE(g_1645bd8, "get-object-spline", sub_07c8040);
    RECON_REGISTER_NATIVE(g_1645bf0, "transfer-to-spline", sub_07c8140);
    RECON_REGISTER_NATIVE(g_1645c08, "spline-transfer-pending?", sub_07c8270);
    RECON_REGISTER_NATIVE(g_1645c20, "wait-spline-distance", sub_07c83e0);
    RECON_REGISTER_NATIVE(g_1645c38, "get-spline-distance", sub_07c8590);
    RECON_REGISTER_NATIVE(g_1645c50, "get-pending-spline-distance", sub_07c8720);
    RECON_REGISTER_NATIVE(g_1645c68, "get-spline-length", sub_07c8840);
    RECON_REGISTER_NATIVE(g_1645c80, "get-spline-index-count", sub_07c88c0);
    RECON_REGISTER_NATIVE(g_1645c98, "set-spline-transfer-blend-distance", sub_07c8960);
    RECON_REGISTER_NATIVE(g_1645cb0, "get-spline-point", sub_07c8a30);
    RECON_REGISTER_NATIVE(g_1645cc8, "set-spline-point", sub_07c8b60);
    RECON_REGISTER_NATIVE(g_1645ce0, "set-spline-type", sub_07c8c70);
    RECON_REGISTER_NATIVE(g_1645cf8, "get-closest-spline-index", sub_07c8d90);
}
static struct Unk_Init806 { Unk_Init806() { RegisterNatives(); } } s_init806;
