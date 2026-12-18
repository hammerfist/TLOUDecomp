// splashers.cpp
//
// TU 857, 51 functions, 0x8452d0 .. 0x84994c.  Reconstruction by render-51 and render-71
// (module gamelib/fx).
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/fx/splashers.cpp
//
// Per-object "splasher" effects.  NdGameObject::vf_3c0 (nd-game-object.cpp 0x7eb190) creates
// two helpers for a game object:
//   +0x180  a 0x110-byte joint set (Unk_SplasherJoints below): constructor 0x845390, init
//           0x845450 (script definition id, InitJointInfo 0x845580 [N assert]), destructor
//           0x8453c0, relocation 0x845b00, copy 0x8477a0 (0x7eb240), reload 0x847730;
//   +0x188  a 0x14a0-byte splasher set (Unk_Splashers below), present when the second id is
//           non-zero: constructor 0x8478e0, init 0x847970 / 0x847a80, relocation 0x847980 /
//           0x8479c0.
// Both look up a script definition through an Unk_ScriptPointer.
//
// Joint set (render-71).  Each joint record of the definition (0x70 bytes) names a skeleton joint,
// an Euler-angle rotation (degrees) and an offset; the per-frame update 0x845b80 (called from
// 0x7e2b10) moves each joint locator (0x8464a0), derives a smoothed velocity (+0x40), an
// acceleration smoothed by a critically damped spring (+0x50 / +0x60; 1 / (1 + x + 0.48 x^2 +
// 0.235 x^3)), updates an optional water detector (Unk_WaterDetector, 0x948730 / 0x9487d0), and
// queues one ray cast per joint between two other joints (0x846660) in the 0xd0-byte cast job at
// +0x30.  The next update reads the hits (surface bits, point, normal, distance).  0x846a70 tells
// whether the two special joints (0x1a3967e3 / 0x6aa61c99) are in water; the result is bit 8 of
// the owner's u16 at +0x2f0.  0x846f20 returns a direction (axes of the joint or the object
// rotation, velocity, owner +0x230, hit normal) by mode 0..26.
//
// Splasher set (render-71).  The definition is {count, records (0x38 bytes)}; each record names a
// joint and up to four condition groups (+0x10 / +0x18 / +0x20 / +0x30) and an effect list
// (+0x28).  0x847c20 -> 0x847cf0 runs the per-splasher state machine (state 1 / 2), 0x848260
// evaluates a condition group ({mode 0..3: all / any / none / not all}, optional joint id, list),
// 0x848f20 one condition (types 1..22), 0x848520 runs an effect list (type 1 particle, 2 ripple
// ring, 3 sound process, 4 script lambda).  A particle spawned with position mode 2 / 3 is kept
// in the state (+0x28) and moved every frame (0x848e50 locator).
//
// The classes and records are file-local views: their names are not in the image (placeholders)
// and only the offsets the reconstructed functions touch are given.  Joint-entry ids 0x1a3967e3 /
// 0x6aa61c99 are compared as StringId32 values; their strings are not known.  Effect and
// condition payloads are read by offset (SPL_AT) because their meaning depends on the type.
// Quaternion / vector math uses the shared helpers (UnkQ_Rotate / UnkQ_Mul, UnkV_*), which are
// the same operations with some multiplications commuted.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"         // U8..U64, Process
#include "unk/script.h"          // LookupPointer, Unk_ScriptNativeRecord
#include "unk/simd-vec.h"        // Unk_Vec4
#include "unk/startup.h"         // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/corelib-memory.h"  // sub_0c81070 (operator delete[])
#include "unk/state-script.h"    // Unk_ScriptPointer, sub_002e8f0, Unk_ScriptPointerGet
#include "unk/ndlib-io.h"        // sub_00fad40
#include "unk/game-object.h"     // Unk_CastJob, sub_0935bc0, sub_0927c10, sub_0935fc0
#include "unk/level.h"           // Unk_DMenu, Unk_DMenuItem, sub_0a2da80, sub_0a29510, sub_0a2dcc0
#include "unk/gamelib-script.h"  // ScriptArgIterator, RECON_REGISTER_NATIVE, g_1520710 / g_1520714
#include "unk/ndlib-fx.h"        // SplasherUpdateDebugObjectMenu, sub_08452d0, sub_09c78a0, ripples
#include "unk/ndphys.h"          // Unk_CastJob functions, Unk_WaterDetector
#include "unk/bound-frame.h"     // Locator, BoundFrame, Unk_Binding, UnkQ_Rotate / UnkQ_Mul
#include "unk/mat33.h"           // sub_0c73ab0
#include "unk/memory.h"          // sub_0c6f700
#include "unk/joint-modifiers.h" // sub_0a74fc0 (Clock)
#include "unk/sfx-process.h"     // sub_0703250
#include "unk/game-ai.h"         // g_1519620
#include <math.h>                 // acosf, fmodf, _FSin

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/fx/splashers.cpp";

// INFERRED: Memory::IsDebugMemoryAvailable() [N assert text] is a constant false in this build;
// the assertion fires whenever a menu is given (0x845303), as in spawner-selection.cpp.
static inline bool Memory_IsDebugMemoryAvailable() { return false; }

// ---------------------------------------------------------------------------
// File-local layouts (placeholders, offsets [V] from the functions cited).
// ---------------------------------------------------------------------------

// Script definition record of a joint (0x70 bytes, array at definition +0x08) [V 0x845770,
// 0x846e30, 0x8457e0, 0x8464a0, 0x846660, 0x845b80, 0x847630].  Roles [I].
struct Unk_SplasherJointDef
{
    StringId32      m_00;     // +0x00 compared by 0x845770 / 0x848100 (joint id [I])
    StringId32      m_04;     // +0x04 skeleton joint id (sub_09c78a0)
    StringId32      m_08;     // +0x08 compared by 0x846e30
    U32             pad_0c;
    const Unk_Vec4* m_10;     // +0x10 Euler angles in degrees (0x8457e0)
    const Unk_Vec4* m_18;     // +0x18 offset, times owner vf_1a0 (0x8464a0)
    bool            m_20;     // +0x20 offset in object space (rotated by the object locator)
    bool            m_21;     // +0x21 offset not rotated
    U8              pad_22[2];
    float           m_24;     // +0x24 maximum speed
    float           m_28;     // +0x28 spring coefficient of the acceleration smoothing
    bool            m_2c;     // +0x2c cast start offset in object space
    bool            m_2d;     // +0x2d cast start offset not rotated
    U8              pad_2e[2];
    StringId32      m_30;     // +0x30 joint id of the cast start
    U32             pad_34;
    const Unk_Vec4* m_38;     // +0x38 cast start offset
    float           m_40;     // +0x40 cast start extension
    bool            m_44;     // +0x44 cast end offset in object space
    bool            m_45;     // +0x45 cast end offset not rotated
    U8              pad_46[2];
    StringId32      m_48;     // +0x48 joint id of the cast end
    U32             pad_4c;
    const Unk_Vec4* m_50;     // +0x50 cast end offset
    float           m_58;     // +0x58 cast end extension
    U32             pad_5c;
    bool            m_60;     // +0x60 sets entry flag 4
    bool            m_61;     // +0x61 water detector (entry flag 2)
    U8              pad_62[2];
    StringId32      m_64;     // +0x64 joint whose water detector is shared
    U8              m_68;     // +0x68 bit in Unk_SplasherJoints::m_104
    U8              pad_69[3];
    U32             m_6c;     // +0x6c cast filter flags (sub_0846a30)
};
// The symbol value is a pointer to the definition; definition +0x08 is the record array.
struct Unk_SplasherJointsDef
{
    I32                   m_count;    // +0x00 [V InitJointInfo]
    U32                   pad_04;
    Unk_SplasherJointDef* m_joints;   // +0x08 [V]
};

// Joint entry (0xf0 bytes, array at Unk_SplasherJoints +0x20).  Copied member by member by
// 0x8477a0 (+0x00 / +0x08 / +0x10 / +0x20..+0xdf / +0xe0) [V].
struct Unk_SplasherJoint
{
    U32                m_00;      // +0x00 record id (0x8457e0)
    U32                pad_04;
    Unk_WaterDetector* m_08;      // +0x08 owned (flag 2) or shared water detector (operator delete in 0x8453c0)
    I16                m_10;      // +0x10 skeleton joint index, -1 none
    U8                 m_12;      // +0x12 record +0x68
    bool               m_13;      // +0x13 locator valid
    U8                 pad_14[0x0c];
    Unk_Vec4           m_20;      // +0x20 locator position (0x8464a0 writes +0x20..+0x3f as a Locator)
    Unk_Vec4           m_30;      // +0x30 locator rotation
    Unk_Vec4           m_40;      // +0x40 smoothed velocity
    Unk_Vec4           m_50;      // +0x50 smoothed acceleration
    Unk_Vec4           m_60;      // +0x60 rate of m_50 (zeroed by the array constructor)
    Unk_Vec4           m_70;      // +0x70 rotation quaternion of the record angles
    I32                m_80;      // +0x80 entry index of the cast start, -1 none
    I32                m_84;      // +0x84 entry index of the cast end, -1 none
    bool               m_88;      // +0x88 cast queued
    U8                 pad_89[3];
    I32                m_8c;      // +0x8c cast index in the job
    Unk_Vec4           m_90;      // +0x90 cast start
    Unk_Vec4           m_a0;      // +0xa0 cast end
    U8                 m_b0;      // +0xb0 result read
    U8                 m_b1;      // +0xb1 hit; tested by 0x847520
    U8                 pad_b2[6];
    U64                m_b8;      // +0xb8 hit surface bits (low byte: surface type); 0x847520 returns the low byte
    Unk_Vec4           m_c0;      // +0xc0 hit point; returned by 0x846ec0 (modes 1 / 3)
    Unk_Vec4           m_d0;      // +0xd0 hit normal
    float              m_e0;      // +0xe0 distance of m_20 above the hit plane
    U32                m_e4;      // +0xe4 bit 1: owns m_08, bit 2: record +0x60, bit 3: surface 27/28/41/63
    U8                 pad_e8[8];

    // INFERRED: the new[] loop of InitJointInfo zeroes +0x60 of each element (0x845660).
    Unk_SplasherJoint() : m_60(_mm_setzero_ps()) {}
};

// NdGameObject +0x180, 0x110 bytes [V operator new in 0x7eb190].
struct Unk_SplasherJoints
{
    NdGameObject*      m_owner;      // +0x00 [V 0x845468]
    Unk_ScriptPointer  m_def;        // +0x08 [V] -> Unk_SplasherJointsDef*
    Unk_SplasherJoint* m_entries;    // +0x20 [V] new[] in InitJointInfo
    I32                m_count;      // +0x28 [V] ('m_numJoints < 32' [N assert])
    U32                pad_2c;
    U8                 m_castJob[0xd0];   // +0x30 [V] ray-cast job (sub_0935bc0 / sub_0927c10)
    I32                m_100;        // +0x100 [V] casts queued this frame (0x845b80)
    U32                m_104;        // +0x104 [V] bit i: record i +0x68 (0x8457e0)
    bool               m_108;        // +0x108 [V] both special joints present (0x845450)
    U8                 pad_109[7];
};

// Splasher state (0x50 bytes, 64 at Unk_Splashers +0x30, one more at +0x1430) [V 0x8478e0, 0x8479c0].
struct Unk_SplasherTail           // +0x28..+0x47, copied as one block by 0x8479c0
{
    U64 m_00;                     // +0x28 [V] 0 in the constructor; particle (Unk_ParticleRef m_p)
    I32 m_08;                     // +0x30 [V] 0 in the constructor; particle generation
    U32 pad_0c;
    U32 m_10;                     // +0x38 [V 0x848520] position mode of the kept particle
    U32 m_14;                     // +0x3c [V] direction mode 1
    U32 m_18;                     // +0x40 [V] direction mode 2
    I32 m_1c;                     // +0x44 [V] joint index
};
struct Unk_SplasherState
{
    I32              m_00;        // +0x00 [V] 1 after reset (0 for the extra entry); state 1 / 2 (0x847cf0)
    U8               m_04;        // +0x04 [V] 0 after reset (1 for the extra entry); start recorded
    U8               pad_05[0x0b];
    Unk_Vec4         m_10;        // +0x10 [V] zero after reset; joint position at the start
    I32              m_20;        // +0x20 [V] 0 in the constructor; clock frame at the start
    U32              pad_24;
    Unk_SplasherTail m_28;        // +0x28
    U8               pad_48[8];
};

// NdGameObject +0x188, 0x14a0 bytes [V operator new in 0x7eb190].
struct Unk_Splashers
{
    NdGameObject*       m_owner;       // +0x00 [V 0x847970]
    Unk_SplasherJoints* m_joints;      // +0x08 [V] owner +0x180
    Unk_ScriptPointer   m_def;         // +0x10 [V] -> Unk_SplashersDef
    U8                  pad_28[8];
    Unk_SplasherState   m_states[64];  // +0x30 [V] loop bound 0x1460 in 0x8478e0
    Unk_SplasherState   m_extra;       // +0x1430 [V] used for a negative index (0x848240)
    I32                 m_1480;        // +0x1480 [V] 0 (twice) in 0x847cf0; role UNRESOLVED
    U8                  pad_1484[0x10];
    U8                  m_1494;        // +0x1494 [V] 0 before, 1 after the state conditions (0x847cf0); role UNRESOLVED
    U8                  pad_1495[0x0b];
};

// Splasher definition record (0x38 bytes) [V 0x847cf0].
struct Unk_SplasherCond;
struct Unk_SplasherDef
{
    U32                     pad_00;
    StringId32              m_04;     // +0x04 joint record id
    U64                     pad_08;
    const Unk_SplasherCond* m_10;     // +0x10 state 1 -> 2 (runs the effects m_28)
    const Unk_SplasherCond* m_18;     // +0x18 state 1 -> 2 (no effects)
    const Unk_SplasherCond* m_20;     // +0x20 state 2 -> 1
    const void*             m_28;     // +0x28 effect list (Unk_SplasherEffect)
    const Unk_SplasherCond* m_30;     // +0x30 evaluated every update
};
// Value of the splasher-set symbol (sub_00fad40 result) [V 0x847c20, 0x847cf0].
struct Unk_SplashersDef
{
    I32                    m_count;   // +0x00
    U32                    pad_04;
    const Unk_SplasherDef* m_recs;    // +0x08
};

// Condition (also a condition group: 0x848260 reads +0x10 mode, +0x14 joint id, +0x18 list;
// type 17 passes a condition as a group).  Payload from +0x10 by type, read with SPL_AT.
struct Unk_SplasherCond
{
    I32                     m_type;   // +0x00 1..22 (0x848f20)
    U32                     pad_04;
    const Unk_SplasherCond* m_next;   // +0x08
};
// Effect (list linked through +0x08) [V 0x848520]; payload from +0x18 by type.
struct Unk_SplasherEffect
{
    I32                       m_type;   // +0x00 1..4
    U32                       pad_04;
    const Unk_SplasherEffect* m_next;   // +0x08
    const Unk_SplasherCond*   m_cond;   // +0x10 group, NULL: always
};
#define SPL_AT(T, p, off) (*(const T*)((const U8*)(p) + (off)))

static inline void Splasher_InitScriptPointer(Unk_ScriptPointer* p, StringId32 id)
{
    p->m_ptr = NULL;
    p->m_loadCount = -1;
    p->m_id = id;
    p->m_pInfo = NULL;
}

static inline void Splasher_Relocate(void* pSlot, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* p = *(char**)pSlot;
    if (p < (char*)hi && p >= (char*)lo && p)
        *(char**)pSlot = p + delta;
}

// Index of the joint record whose +0x00 id is `id`, or -1 (0x845770; inlined into 0x845450,
// 0x849730 and the native).
static inline I32 Splasher_FindJoint(Unk_SplasherJoints* p, StringId32 id)
{
    // Q14: Promote the index before comparing it to the joint count.
    for (I32 i = 0; ptrdiff_t(i) < p->m_count; ++i) {
        const Unk_SplasherJointsDef* pDef = *(Unk_SplasherJointsDef* const*)sub_00fad40(&p->m_def);
        if (pDef->m_joints[i].m_00 == id)
            return i;
    }
    return -1;
}

// Joint definition (sub_00fad40 reached through the script pointer each time, as compiled).
static inline const Unk_SplasherJointsDef* Splasher_Def(Unk_SplasherJoints* p)
{
    return *(Unk_SplasherJointsDef* const*)sub_00fad40(&p->m_def);
}

// lo..hi test of the condition evaluator (0x849604): vminss / vmaxss operand order kept.
static inline bool Splasher_InRange(float v, float a, float b)
{
    const float lo = b < a ? b : a;
    const float hi = a > b ? a : b;
    return hi >= v && v >= lo;
}

// Lane 0 of x + y + z of v * v.
static inline float Splasher_LenSq(__m128 v)
{
    return _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(v, v)));
}

// Length as x * rsqrt(x), 0 below FLT_MIN (0x849266 / 0x849479).
static inline float Splasher_SafeLen(__m128 v)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v)));
}

// Axes of a rotation quaternion (0x846fd7 / 0x847058 / 0x8470dd ...); lane 3 is a by-product.
static inline __m128 Splasher_QAxisX(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 qq = _mm_mul_ps(q, q);
    const __m128 a = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat1(qq), UnkV_Splat2(qq)));
    const __m128 b = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 c = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    const __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(r, r), _mm_set_ss(1.0f));
}
static inline __m128 Splasher_QAxisY(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 qq = _mm_mul_ps(q, q);
    const __m128 a = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    const __m128 b = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat2(qq)));
    const __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(r, r), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
}
static inline __m128 Splasher_QAxisZ(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 qq = _mm_mul_ps(q, q);
    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    const __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(r, r), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// Angle in degrees (fmodf result) brought into [-180, 180] (0x8489ac / 0x848b6f / 0x848cd0).
static inline float Splasher_WrapDeg(float a)
{
    if (-180.0f > a)
        a += 360.0f;
    else if (a > 180.0f)
        a += -360.0f;
    return a;
}

// Water state of a detector (inlined in 0x846a70).
static inline bool Splasher_WaterValid(const Unk_WaterDetector* d)
{
    if (d->m_80)
        return d->m_30 && d->m_31;
    return d->m_pResult != NULL && d->m_pResult->m_hit;
}
static inline __m128 Splasher_WaterSurface(const Unk_WaterDetector* d)
{
    if (d->m_80)
        return d->m_surface.m;
    return d->m_pResult != NULL ? d->m_pResult->m_waterSurface.m : _mm_setzero_ps();
}
// Entry of joint `id` with a valid locator and a water detector, else NULL (0x846a70).
static inline const Unk_SplasherJoint* Splasher_WaterJoint(Unk_SplasherJoints* p, StringId32 id)
{
    const I32 i = Splasher_FindJoint(p, id);
    if (i < 0)
        return NULL;
    const Unk_SplasherJoint* e = &p->m_entries[i];
    if (e == NULL || !e->m_13 || e->m_08 == NULL)
        return NULL;
    return e;
}

void sub_0845580(Unk_SplasherJoints* p);
void sub_08457e0(Unk_SplasherJoints* p);
bool sub_08464a0(Unk_SplasherJoints* p, I32 i, Locator* pOut);
bool sub_0846660(Unk_SplasherJoints* p, I32 i, Unk_Vec4* pFrom, Unk_Vec4* pTo);
U32 sub_0846a30(U32 f);
bool sub_0846a70(Unk_SplasherJoints* p);
Unk_Vec4 sub_0846ec0(const Unk_SplasherJoints* p, I32 i, I32 mode);
Unk_Vec4 sub_0846f20(const Unk_SplasherJoints* p, I32 i, U32 mode);
bool sub_0847630(Unk_SplasherJoints* p);
void sub_0847cf0(Unk_Splashers* p, I32 i);
Unk_SplasherState* sub_0848240(Unk_Splashers* p, I32 i);
bool sub_0848260(Unk_Splashers* p, I32 joint, I32 i, const Unk_SplasherCond* pGroup, bool b);
void sub_0848520(Unk_Splashers* p, I32 index, I32 a, const void* pEffect);
Locator sub_0848e50(const Unk_Splashers* p, I32 joint, U32 posMode, U32 mode1, U32 mode2);
bool sub_0848f20(Unk_Splashers* p, I32 joint, I32 i, const Unk_SplasherCond* c, bool b, bool* pOut);
void sub_0847b90(Unk_Splashers* p);

// Test hook called by condition type 18 with (joint position, w = condition +0x10).  Set by
// sub_004ae90 (TU 54) to sub_004ace0 [V 0x4ae9e]; it sits just before g_1677150 in .bss, hence
// defined here (INFERRED owner).
bool (*g_1677148)(const Unk_Vec4* pPos);

// ---------------------------------------------------------------------------

// @func 0x008452d0
// Submenu-item callback: on message 4 (INFERRED: open) refreshes the item's submenu.
bool sub_08452d0(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 4)
        SplasherUpdateDebugObjectMenu(pItem->m_pSubMenu);
    return true;
}

// @func 0x008452f0
// SplasherUpdateDebugObjectMenu [N]: with debug memory (allocator context 10) clears the menu and
// adds one separator item; the list of objects is empty in this build.
void SplasherUpdateDebugObjectMenu(Unk_DMenu* pMenu)
{
    if (pMenu == NULL)
        return;
    RECON_ASSERT(Memory_IsDebugMemoryAvailable(), "Memory::IsDebugMemoryAvailable()", s_file,
                 "SplasherUpdateDebugObjectMenu", 0x16d);
    Unk_AllocContext debugCtx;
    debugCtx.field_00 = 10;
    PushAllocator(&debugCtx, "", 0, "");
    sub_0a2da80(pMenu);
    Unk_DMenuItem* pItem = (Unk_DMenuItem*)operator new(0x90);
    sub_0a29510(pItem);
    sub_0a2dcc0(pMenu, pItem);
    PopAllocator();
}

// @func 0x00845390
// Unk_SplasherJoints constructor: empty script pointer, ray-cast job.  The owner, entry array and
// count are left as they are (set by 0x845450).
void sub_0845390(void* pv)
{
    Unk_SplasherJoints* p = (Unk_SplasherJoints*)pv;
    p->m_def.m_ptr = NULL;
    p->m_def.m_loadCount = -1;
    p->m_def.m_id = 0;
    p->m_def.m_pInfo = NULL;
    sub_0935bc0((Unk_CastJob*)p->m_castJob);
}

// @func 0x008453c0
// Unk_SplasherJoints destructor: frees each entry's +0x08 block and the entry array, closes and
// destroys the ray-cast job.
void sub_08453c0(void* pv)
{
    Unk_SplasherJoints* p = (Unk_SplasherJoints*)pv;
    if (p->m_entries != NULL) {
        for (I32 i = 0; i < p->m_count; ++i) {
            if (p->m_entries[i].m_08 != NULL) {
                operator delete(p->m_entries[i].m_08);
                p->m_entries[i].m_08 = NULL;
            }
        }
        if (p->m_entries != NULL)
            sub_0c81070(p->m_entries);
    }
    sub_0935fc0((Unk_CastJob*)p->m_castJob);
    sub_0927c10((Unk_CastJob*)p->m_castJob);
}

// @func 0x00845450
// Init: owner, script definition `defId`, no entries; InitJointInfo; then +0x108 = the
// definition has both joints 0x1a3967e3 and 0x6aa61c99.
void sub_0845450(void* pv, NdGameObject* pOwner, U32 defId)
{
    Unk_SplasherJoints* p = (Unk_SplasherJoints*)pv;
    p->m_owner = pOwner;
    Unk_ScriptPointer sp;
    Splasher_InitScriptPointer(&sp, defId);
    sub_002e8f0(&sp);
    p->m_def = sp;
    p->m_entries = NULL;
    p->m_count = 0;
    sub_0845580(p);
    p->m_108 = Splasher_FindJoint(p, 0x1a3967e3) >= 0 && Splasher_FindJoint(p, 0x6aa61c99) >= 0;
}

// @func 0x00845580
// InitJointInfo [N assert]: reads the joint count of the definition, allocates and clears the
// entries, creates a water detector for each record with +0x61 (entry flag 2) and sets flag 4 for
// +0x60; then 0x8457e0.  The previous array is not freed (0x847730 calls this again): kept.
void sub_0845580(Unk_SplasherJoints* p)
{
    if (Unk_ScriptPointerGet(&p->m_def) == NULL)
        return;
    p->m_count = Splasher_Def(p)->m_count;
    RECON_ASSERT(p->m_count < 32, "m_numJoints < 32", s_file, "InitJointInfo", 0x1b1);
    p->m_entries = new Unk_SplasherJoint[p->m_count];
    memset(p->m_entries, 0, p->m_count * sizeof(Unk_SplasherJoint));
    for (I32 i = 0; i < p->m_count; ++i) {
        p->m_entries[i].m_08 = NULL;
        if (Splasher_Def(p)->m_joints[i].m_61) {
            // UNRESOLVED: 0x90 bytes are allocated, Unk_WaterDetector is 0x88 in unk/ndphys.h.
            Unk_WaterDetector* pDet = (Unk_WaterDetector*)operator new(0x90);
            pDet->sub_0948730();
            p->m_entries[i].m_08 = pDet;
            *(U8*)&p->m_entries[i].m_e4 |= 2;   // byte OR [V 0x845705]
        }
        if (Splasher_Def(p)->m_joints[i].m_60)
            p->m_entries[i].m_e4 |= 4;
    }
    sub_08457e0(p);
}

// @func 0x00845770
// Index of the joint record whose +0x00 id is `id`, or -1.
I32 sub_0845770(Unk_SplasherJoints* p, StringId32 id)
{
    return Splasher_FindJoint(p, id);
}

// @func 0x008457e0
// Resets the entries from the definition: record id, flags, rotation quaternion of the record
// angles (degrees * pi/180, sub_0c73ab0 order 0), cast joint indices, skeleton joint index, the
// +0x68 bit mask, and the water detector (shared from record +0x64 when that joint exists).
void sub_08457e0(Unk_SplasherJoints* p)
{
    void* pSkel = sub_07dea90(p->m_owner);
    p->m_104 = 0;
    for (I32 i = 0; i < p->m_count; ++i) {
        Unk_SplasherJoint& e = p->m_entries[i];
        e.m_00 = Splasher_Def(p)->m_joints[i].m_00;
        e.m_13 = false;
        e.m_88 = false;
        e.m_b0 = 0;
        e.m_40 = Unk_Vec4(_mm_setzero_ps());
        e.m_50 = Unk_Vec4(_mm_setzero_ps());
        e.m_60 = Unk_Vec4(_mm_setzero_ps());
        // angles in radians
        e.m_70 = sub_0c73ab0(Unk_Vec4(_mm_mul_ps(_mm_set1_ps(0.0174532924f), Splasher_Def(p)->m_joints[i].m_10->m)), 0);
        e.m_80 = Splasher_FindJoint(p, Splasher_Def(p)->m_joints[i].m_30);
        e.m_84 = Splasher_FindJoint(p, Splasher_Def(p)->m_joints[i].m_48);
        e.m_10 = -1;
        const U8 bit = Splasher_Def(p)->m_joints[i].m_68;
        e.m_12 = bit;
        p->m_104 |= (U32)bit << i;
        if (pSkel != NULL)
            e.m_10 = sub_09c78a0(pSkel, Splasher_Def(p)->m_joints[i].m_04);
        if (!(e.m_e4 & 2))
            e.m_08 = NULL;
        if (Splasher_Def(p)->m_joints[i].m_64 != 0) {
            const I32 k = Splasher_FindJoint(p, Splasher_Def(p)->m_joints[i].m_64);
            if (k >= 0)
                e.m_08 = p->m_entries[k].m_08;
        }
    }
}

// @func 0x00845b00
// Relocation: moves the entries' +0x08 pointers, the owner and the entry array that lie in
// [lo, hi) by `delta`.
void sub_0845b00(Unk_SplasherJoints* p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    if (p->m_entries != NULL) {
        for (I32 i = 0; i < p->m_count; ++i) {
            char* q = (char*)p->m_entries[i].m_08;
            if (q && q < (char*)hi && q >= (char*)lo)
                p->m_entries[i].m_08 = (Unk_WaterDetector*)(q + delta);
        }
    }
    Splasher_Relocate(&p->m_owner, delta, lo, hi);
    Splasher_Relocate(&p->m_entries, delta, lo, hi);
}

// @func 0x00845b80
// Per-frame update (caller 0x7e2b10).  Reads the cast results of the previous frame, restarts the
// job, then for each joint: locator (0x8464a0), velocity clamped to record +0x24 and smoothed by
// min(10 dt, 1), acceleration smoothed by a critically damped spring (omega = record +0x28), water
// detector update (height 5), and the cast between the two cast joints (0x846660).  Joints whose
// +0x68 bit is set are skipped when the owner's vf_3d0 is false and vf_3d8 false.  Finally the
// water state of the special joints (0x846a70) goes to bit 8 of the owner's u16 at +0x2f0.
void sub_0845b80(Unk_SplasherJoints* p)
{
    if (Unk_ScriptPointerGet(&p->m_def) == NULL)
        return;
    const float dt = GetProcessDeltaTime();
    if (0.0f >= dt)
        return;
    // INFERRED: vf_3d0 / vf_3d8 are tested as bytes (al).
    bool skipFlagged;
    if ((U8)p->m_owner->vf_3d0())
        skipFlagged = false;
    else
        skipFlagged = !(U8)p->m_owner->vf_3d8();

    Unk_CastJob* pJob = (Unk_CastJob*)p->m_castJob;
    if (sub_0935fa0(pJob)) {
        sub_0927f80(pJob);
        for (I32 i = 0; i < p->m_count; ++i) {
            Unk_SplasherJoint& e = p->m_entries[i];
            e.m_e4 &= ~8u;
            if (!e.m_88) {
                e.m_b0 = 0;
                e.m_b1 = 0;
                continue;
            }
            e.m_b0 = 1;
            e.m_b1 = sub_09367e0(pJob, e.m_8c) != 0;
            if (e.m_b1) {
                e.m_b8 = sub_0936970(pJob, e.m_8c, 0);
                e.m_c0 = sub_0936a50(pJob, e.m_8c, 0);
                e.m_d0 = sub_0936ab0(pJob, e.m_8c, 0);
                e.m_e0 = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(e.m_d0.m, _mm_sub_ps(e.m_20.m, e.m_c0.m))));
                if (e.m_e4 & 4) {
                    switch ((U8)e.m_b8) {   // surface types 27, 28, 41, 63 (bt mask 0x1000004003 - 27)
                    case 27:
                    case 28:
                    case 41:
                    case 63:
                        e.m_e4 |= 8;
                        break;
                    }
                }
            } else if (((const U8*)g_1524a70.field_00)[0x2f7c]) {
                memset(&e.m_b8, 0, 0x2c);   // +0xb8..+0xe3 [V two 32-byte stores]
            }
        }
    } else {
        for (I32 i = 0; i < p->m_count; ++i) {
            p->m_entries[i].m_b0 = 0;
            p->m_entries[i].m_b1 = 0;
            *(U8*)&p->m_entries[i].m_e4 &= 0xf7;   // byte AND [V 0x845df8]
        }
    }

    sub_0935fc0(pJob);
    sub_0935c70(pJob, p->m_count, 1, 0, 0x10, 0, 0);
    p->m_100 = 0;
    const Unk_SplasherJointsDef* pDef = Splasher_Def(p);
    const __m128 vDt = _mm_set1_ps(dt);
    const __m128 vInv = UnkV_RecipNR(vDt);
    const __m128 vK = _mm_set1_ps(dt * 10.0f < 1.0f ? dt * 10.0f : 1.0f);
    for (I32 i = 0; i < p->m_count; ++i) {
        Unk_SplasherJoint& e = p->m_entries[i];
        if (skipFlagged && ((p->m_104 >> i) & 1)) {
            e.m_13 = false;
            e.m_88 = false;
            continue;
        }
        const Unk_SplasherJointDef& jd = pDef->m_joints[i];
        const __m128 prev = e.m_20.m;
        const bool wasValid = e.m_13;
        e.m_13 = sub_08464a0(p, i, (Locator*)&e.m_20);
        if (e.m_13 && wasValid) {
            __m128 vel = _mm_mul_ps(_mm_sub_ps(e.m_20.m, prev), vInv);
            const float len2 = Splasher_LenSq(vel);
            const float maxSpeed = jd.m_24;
            if (len2 > maxSpeed * maxSpeed)
                vel = _mm_mul_ps(vel, _mm_set1_ps(maxSpeed / _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(len2)))));
            const __m128 old = e.m_40.m;
            const __m128 smoothed = _mm_add_ps(old, _mm_mul_ps(_mm_sub_ps(vel, old), vK));
            e.m_40 = smoothed;
            const __m128 acc = _mm_mul_ps(vInv, _mm_sub_ps(smoothed, old));
            // Critically damped spring towards acc.
            const float omega = jd.m_28;
            const float x = omega * dt;
            const float k = 1.0f / ((x + 1.0f + x * (x * 0.48f)) + x * (x * (x * 0.235f)));
            const __m128 vOmega = _mm_set1_ps(omega);
            const __m128 vExp = _mm_set1_ps(k);
            const __m128 rate = e.m_60.m;
            const __m128 change = _mm_sub_ps(e.m_50.m, acc);
            const __m128 temp = _mm_mul_ps(_mm_add_ps(rate, _mm_mul_ps(vOmega, change)), vDt);
            e.m_60 = _mm_mul_ps(_mm_sub_ps(rate, _mm_mul_ps(vOmega, temp)), vExp);
            e.m_50 = _mm_add_ps(acc, _mm_mul_ps(_mm_add_ps(change, temp), vExp));
            if (jd.m_61 && e.m_08 != NULL) {
                const Unk_Vec4 pos = e.m_20;
                e.m_08->Update(pos, 5.0f);
            }
        } else {
            e.m_40 = Unk_Vec4(_mm_setzero_ps());
            e.m_50 = Unk_Vec4(_mm_setzero_ps());
            e.m_60 = Unk_Vec4(_mm_setzero_ps());
        }
        e.m_88 = sub_0846660(p, i, &e.m_90, &e.m_a0);
        if (e.m_88) {
            e.m_8c = p->m_100;
            struct { U64 a; U32 b; } ignore = { 0, 0 };   // [V -0x90 / -0x88]; type UNRESOLVED
            sub_0936310(pJob, p->m_100, sub_0846a30(jd.m_6c), 0, &ignore);   // 0x846a30 inlined
            sub_0935fd0(pJob, p->m_100, &e.m_90, &e.m_a0);
            p->m_100++;
        }
    }
    if (p->m_100 > 0)
        sub_0935e50(pJob, "", 0, "", p->m_100);
    if (p->m_108) {
        NdGameObject* pOwner = p->m_owner;
        const bool inWater = sub_0846a70(p);
        U16* pFlags = (U16*)&pOwner->field_2f0;
        *pFlags = (U16)((*pFlags & 0xfeff) | ((U32)inWater << 8));
    }
}

// @func 0x008464a0
// World locator of joint i: skeleton joint locator rotated by the entry quaternion (+0x70), plus
// the record offset scaled by the owner's vf_1a0, rotated by the object locator (record +0x20),
// not rotated (+0x21) or rotated by the joint.  False without a skeleton joint.
bool sub_08464a0(Unk_SplasherJoints* p, I32 i, Locator* pOut)
{
    const Unk_SplasherJointsDef* pDef = Splasher_Def(p);
    if (p->m_entries[i].m_10 < 0)
        return false;
    void* pSkel = sub_07dea90(p->m_owner);
    const Locator* pJoint = sub_09f6a80((U8*)pSkel + 0x28, p->m_entries[i].m_10);
    *pOut = *pJoint;
    pOut->m_rot = UnkQ_Mul(pJoint->m_rot.m, p->m_entries[i].m_70.m);
    const Unk_SplasherJointDef& jd = pDef->m_joints[i];
    const __m128 offset = jd.m_18->m;
    __m128 off = _mm_mul_ps(_mm_set1_ps(p->m_owner->vf_1a0()), offset);
    if (jd.m_20)
        off = UnkQ_Rotate(p->m_owner->m_boundFrame.GetLocatorWs().m_rot.m, off);
    else if (!jd.m_21)
        off = UnkQ_Rotate(pOut->m_rot.m, off);
    pOut->m_pos = _mm_add_ps(off, pOut->m_pos.m);
    return true;
}

// @func 0x00846660
// Cast segment of joint i: from the cast-start joint (+0x80) to the cast-end joint (+0x84), each
// with its record offset (rotated like 0x8464a0), extended by record +0x40 / +0x58 along the
// direction (fallback (0,-1,0,-1)).  False when either joint is missing or has no locator.
bool sub_0846660(Unk_SplasherJoints* p, I32 i, Unk_Vec4* pFrom, Unk_Vec4* pTo)
{
    const Unk_SplasherJointsDef* pDef = Splasher_Def(p);
    const I32 a = p->m_entries[i].m_80;
    const I32 b = p->m_entries[i].m_84;
    if ((a | b) < 0)
        return false;
    if (!p->m_entries[a].m_13)
        return false;
    if (!p->m_entries[b].m_13)
        return false;
    const __m128 posA = p->m_entries[a].m_20.m;
    const __m128 rotA = p->m_entries[a].m_30.m;
    const __m128 posB = p->m_entries[b].m_20.m;
    const __m128 rotB = p->m_entries[b].m_30.m;
    const Unk_SplasherJointDef& jd = pDef->m_joints[i];

    const __m128 offsetA = jd.m_38->m;
    __m128 offA = _mm_mul_ps(_mm_set1_ps(p->m_owner->vf_1a0()), offsetA);
    if (jd.m_2c)
        offA = UnkQ_Rotate(p->m_owner->m_boundFrame.GetLocatorWs().m_rot.m, offA);
    else if (!jd.m_2d)
        offA = UnkQ_Rotate(rotA, offA);

    const __m128 offsetB = jd.m_50->m;
    __m128 offB = _mm_mul_ps(_mm_set1_ps(p->m_owner->vf_1a0()), offsetB);
    if (jd.m_44)
        offB = UnkQ_Rotate(p->m_owner->m_boundFrame.GetLocatorWs().m_rot.m, offB);
    else if (!jd.m_45)
        offB = UnkQ_Rotate(rotB, offB);

    *pFrom = _mm_add_ps(offA, posA);
    *pTo = _mm_add_ps(offB, posB);
    const __m128 d = _mm_sub_ps(pTo->m, pFrom->m);
    const __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setr_ps(0.0f, -1.0f, 0.0f, -1.0f));
    *pFrom = _mm_sub_ps(pFrom->m, _mm_mul_ps(dir, _mm_set1_ps(jd.m_40)));
    *pTo = _mm_add_ps(_mm_mul_ps(dir, _mm_set1_ps(jd.m_58)), pTo->m);
    return true;
}

// @func 0x00846a30
// Bit remap of a 4..6-bit flag word (bits 0-1 -> 1-2, 2 -> 14, 3 -> 0x100018, 4 -> 12, 5 -> 13).
// Role UNRESOLVED (no caller found).
U32 sub_0846a30(U32 f)
{
    return ((f << 1) & 6) | ((f & 8) ? 0x100018 : 0) | ((f & 4) << 12) | ((f << 8) & 0x1000) |
           ((f << 8) & 0x2000);
}

// @func 0x00846a70
// Water state of the special joints 0x1a3967e3 / 0x6aa61c99 (each needs a locator and a water
// detector).  When the owner's vf_3d8 is true: true if either detector reports water.  Otherwise
// the first joint whose detector reports water decides: its water surface is at most 2.5 above
// the joint.  False when neither joint qualifies.
bool sub_0846a70(Unk_SplasherJoints* p)
{
    NdGameObject* pOwner = p->m_owner;
    if (pOwner != NULL && (U8)pOwner->vf_3d8()) {   // INFERRED: tested as a byte (al)
        const Unk_SplasherJoint* e = Splasher_WaterJoint(p, 0x1a3967e3);
        if (e != NULL && Splasher_WaterValid(e->m_08))
            return true;
        e = Splasher_WaterJoint(p, 0x6aa61c99);
        if (e != NULL && Splasher_WaterValid(e->m_08))
            return true;
        return false;
    }
    const Unk_SplasherJoint* e = Splasher_WaterJoint(p, 0x1a3967e3);
    if (e == NULL || !Splasher_WaterValid(e->m_08))
        e = Splasher_WaterJoint(p, 0x6aa61c99);
    if (e == NULL || !Splasher_WaterValid(e->m_08))
        return false;
    const float d = _mm_cvtss_f32(_mm_movehdup_ps(Splasher_WaterSurface(e->m_08))) -
                    _mm_cvtss_f32(_mm_movehdup_ps(e->m_20.m));
    return !(d > 2.5f);
}

// @func 0x00846e30
// Index of the joint record whose +0x08 id is `id`, or -1.
I32 sub_0846e30(Unk_SplasherJoints* p, StringId32 id)
{
    // Q14: Promote the index before comparing it to the count.
    for (I32 i = 0; ptrdiff_t(i) < p->m_count; ++i) {
        const Unk_SplasherJointsDef* pDef = *(Unk_SplasherJointsDef* const*)sub_00fad40(&p->m_def);
        if (pDef->m_joints[i].m_08 == id)
            return i;
    }
    return -1;
}

// @func 0x00846ea0
Unk_SplasherJoint* sub_0846ea0(Unk_SplasherJoints* p, I32 i)
{
    return &p->m_entries[i];
}

// @func 0x00846eb0
// Same code as 0x846ea0 (INFERRED: the const overload).
const Unk_SplasherJoint* sub_0846eb0(const Unk_SplasherJoints* p, I32 i)
{
    return &p->m_entries[i];
}

// @func 0x00846ec0
// Entry vector by mode: 0 / 2 -> +0x20, 1 / 3 -> +0xc0, otherwise zero.
Unk_Vec4 sub_0846ec0(const Unk_SplasherJoints* p, I32 i, I32 mode)
{
    Unk_Vec4 r(_mm_setzero_ps());
    switch (mode) {
    case 0:
    case 2:
        r = p->m_entries[i].m_20;
        break;
    case 1:
    case 3:
        r = p->m_entries[i].m_c0;
        break;
    }
    return r;
}

// @func 0x00846f20
// Direction of joint i by mode: 0-5 +X / -X / +Y / -Y / +Z / -Z axis of the joint rotation (+0x30),
// 6-11 the same for the object locator, 18 (0,1,0,1), 19 (0,-1,0,-1), 20 / 21 normalised velocity
// (+0x40; 21 without y), 22 / 23 normalised owner +0x230 (23 without y), 24 / 25 the two opposite
// normalised directions derived from the hit normal and the X / Y axes (op for op), 26 the hit
// normal; fallback of the normalisations (0,0,1,0); zero otherwise.
Unk_Vec4 sub_0846f20(const Unk_SplasherJoints* p, I32 i, U32 mode)
{
    const Unk_SplasherJoint* pEntries = p->m_entries;
    Unk_Vec4 r(_mm_setzero_ps());
    const __m128 fwd = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    const __m128 zero = _mm_setzero_ps();
    switch (mode) {
    case 0:  r = Splasher_QAxisX(pEntries[i].m_30.m); break;
    case 1:  r = _mm_sub_ps(zero, Splasher_QAxisX(pEntries[i].m_30.m)); break;
    case 2:  r = Splasher_QAxisY(pEntries[i].m_30.m); break;
    case 3:  r = _mm_sub_ps(zero, Splasher_QAxisY(pEntries[i].m_30.m)); break;
    case 4:  r = Splasher_QAxisZ(pEntries[i].m_30.m); break;
    case 5:  r = _mm_sub_ps(zero, Splasher_QAxisZ(pEntries[i].m_30.m)); break;
    case 6:  r = Splasher_QAxisX(p->m_owner->m_boundFrame.GetLocatorWs().m_rot.m); break;
    case 7:  r = _mm_sub_ps(zero, Splasher_QAxisX(p->m_owner->m_boundFrame.GetLocatorWs().m_rot.m)); break;
    case 8:  r = Splasher_QAxisY(p->m_owner->m_boundFrame.GetLocatorWs().m_rot.m); break;
    case 9:  r = _mm_sub_ps(zero, Splasher_QAxisY(p->m_owner->m_boundFrame.GetLocatorWs().m_rot.m)); break;
    case 10: r = Splasher_QAxisZ(p->m_owner->m_boundFrame.GetLocatorWs().m_rot.m); break;
    case 11: r = _mm_sub_ps(zero, Splasher_QAxisZ(p->m_owner->m_boundFrame.GetLocatorWs().m_rot.m)); break;
    case 18: r = _mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f); break;
    case 19: r = _mm_setr_ps(0.0f, -1.0f, 0.0f, -1.0f); break;
    case 20: {
        const __m128 v = pEntries[i].m_40.m;
        r = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fwd);
        break;
    }
    case 21: {
        const __m128 v = _mm_blend_ps(zero, pEntries[i].m_40.m, 5);
        r = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fwd);
        break;
    }
    case 22: {
        const __m128 v = p->m_owner->field_230.m;
        r = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fwd);
        break;
    }
    case 23: {
        const __m128 v = _mm_blend_ps(zero, p->m_owner->field_230.m, 5);
        r = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fwd);
        break;
    }
    case 24:
    case 25: {
        const __m128 n = pEntries[i].m_d0.m;
        const __m128 t = _mm_sub_ps(_mm_mul_ps(n, _mm_set_ss(1.0f)),
                                    _mm_mul_ps(_mm_permute_ps(n, 9), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)));
        __m128 c;
        if (mode == 24)
            c = _mm_sub_ps(_mm_permute_ps(_mm_mul_ps(n, t), 9), _mm_mul_ps(n, _mm_permute_ps(t, 0x52)));
        else
            c = _mm_sub_ps(_mm_mul_ps(n, _mm_permute_ps(t, 0x52)), _mm_permute_ps(_mm_mul_ps(n, t), 9));
        const __m128 v = _mm_permute_ps(c, 9);
        const __m128 n2 = UnkV_Splat0(UnkV_HSum3(_mm_permute_ps(_mm_mul_ps(c, c), 9)));
        r = UnkV_NormalizeOr(v, n2, fwd);
        break;
    }
    case 26: r = pEntries[i].m_d0; break;
    default:
        break;
    }
    return r;
}

// @func 0x00847520
// Entry i's +0xb8 flag when the index is valid, +0xb1 is set and +0xe4 has bits 2 and 3; else 0.
U8 sub_0847520(const Unk_SplasherJoints* p, I32 i)
{
    if (i < 0 || i >= p->m_count)
        return 0;
    const Unk_SplasherJoint* e = &p->m_entries[i];
    if (e == NULL || !e->m_b1 || (e->m_e4 & 0xc) != 0xc)
        return 0;
    return e->m_b8;
}

// @func 0x00847570
// Empty (no caller found).
void sub_0847570() {}

// @func 0x00847580
// Empty (no caller found).
void sub_0847580() {}

// @func 0x00847590
// Bit remap of an 8-bit flag word (0 -> 14, 1 -> 20, 2 -> 17, 3-5 -> 8-10, 6 -> 13, 7 -> 19).
// Role UNRESOLVED (no caller found).
U32 sub_0847590(U32 f)
{
    U32 r = ((f & 1) << 14) | ((f & 2) << 19) | ((f & 4) << 15) | ((f << 5) & 0x100) |
            ((f << 5) & 0x200) | ((f << 5) & 0x400) | ((f & 0x40) << 7);
    if ((int8_t)f < 0)
        r |= 0x80000;
    return r;
}

// @func 0x008475f0
// InitJointInfo under allocator context 8 (no caller found; o55-glib-2).
void sub_08475f0(Unk_SplasherJoints* p)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    PushAllocator(&ctx, "", 0, "");
    sub_0845580(p);
    PopAllocator();
}

// @func 0x00847630
// True when the joint definition no longer matches the entries: different count, or a record
// whose id (+0x00) or flag byte (+0x61) differs from entry id / entry +0xe4 bit 1.  False without
// a definition.  (o55-glib-2)
bool sub_0847630(Unk_SplasherJoints* p)
{
    if (Unk_ScriptPointerGet(&p->m_def) == NULL)
        return false;
    const I32 n = (*(Unk_SplasherJointsDef* const*)sub_00fad40(&p->m_def))->m_count;
    if (n != p->m_count)
        return true;
    if (n <= 0)
        return false;
    for (I64 i = 0; i < p->m_count; ++i) {
        if ((*(Unk_SplasherJointsDef* const*)sub_00fad40(&p->m_def))->m_joints[i].m_00 !=
            p->m_entries[i].m_00)
            return true;
        if ((*(Unk_SplasherJointsDef* const*)sub_00fad40(&p->m_def))->m_joints[i].m_61 !=
            ((p->m_entries[i].m_e4 >> 1) & 1))   // bextr 0x101 [V 0x8476e6]
            return true;
    }
    return false;
}

// @func 0x00847730
// For a game object with a joint set: InitJointInfo (allocator context 8) when the definition
// changed, else 0x8457e0.  Always true.  No caller found; the Process argument and bool result
// suggest a process-walk callback [I].  (o55-glib-2)
bool sub_0847730(Process* pProcess)
{
    NdGameObject* pObj = sub_07dbfd0(pProcess);
    if (pObj == NULL)
        return true;
    Unk_SplasherJoints* pJoints = (Unk_SplasherJoints*)pObj->field_180;   // joint set (+0x180)
    if (pJoints == NULL)
        return true;
    if (sub_0847630(pJoints)) {
        Unk_AllocContext ctx;
        ctx.field_00 = 8;
        PushAllocator(&ctx, "", 0, "");
        sub_0845580(pJoints);
        PopAllocator();
    } else {
        sub_08457e0(pJoints);
    }
    return true;
}

// @func 0x008477a0
// Copies the entries of `pvSrc` into this set (count of this set), keeping each entry's +0x08
// water detector (caller 0x7eb240, the snapshot copy).
void sub_08477a0(void* pvDst, void* pvSrc)
{
    Unk_SplasherJoints* p = (Unk_SplasherJoints*)pvDst;
    const Unk_SplasherJoints* pSrc = (const Unk_SplasherJoints*)pvSrc;
    for (I32 i = 0; i < p->m_count; ++i) {
        Unk_WaterDetector* pKeep = p->m_entries[i].m_08;
        p->m_entries[i] = pSrc->m_entries[i];
        p->m_entries[i].m_08 = pKeep;
    }
}

// @func 0x008478e0
// Unk_Splashers constructor: empty script pointer and the 65 states' constructors.
void sub_08478e0(void* pv)
{
    Unk_Splashers* p = (Unk_Splashers*)pv;
    p->m_def.m_ptr = NULL;
    p->m_def.m_loadCount = -1;
    p->m_def.m_id = 0;
    p->m_def.m_pInfo = NULL;
    for (int i = 0; i < 64; ++i) {   // the state constructor (+0x20, +0x28, +0x30 = 0), inlined
        p->m_states[i].m_20 = 0;
        p->m_states[i].m_28.m_00 = 0;
        p->m_states[i].m_28.m_08 = 0;
    }
    p->m_extra.m_20 = 0;
    p->m_extra.m_28.m_00 = 0;
    p->m_extra.m_28.m_08 = 0;
}

// @func 0x00847960
// Empty (no caller found).
void sub_0847960() {}

// @func 0x00847970
// Owner and the owner's joint set (+0x180).
void sub_0847970(void* pv, NdGameObject* pOwner)
{
    Unk_Splashers* p = (Unk_Splashers*)pv;
    p->m_owner = pOwner;
    p->m_joints = *(Unk_SplasherJoints* const*)((const U8*)pOwner + 0x180);
}

// @func 0x00847980
// Relocation of the owner and joint-set pointers.
void sub_0847980(Unk_Splashers* p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Splasher_Relocate(&p->m_owner, delta, lo, hi);
    Splasher_Relocate(&p->m_joints, delta, lo, hi);
}

// @func 0x008479c0
// Copies the states of `pSrc` (as many as the definition's count) when the definition resolves.
void sub_08479c0(void* pvDst, void* pvSrc)
{
    Unk_Splashers* p = (Unk_Splashers*)pvDst;
    const Unk_Splashers* pSrc = (const Unk_Splashers*)pvSrc;
    if (Unk_ScriptPointerGet(&p->m_def) == NULL)
        return;
    for (I32 i = 0; i < *(const I32*)sub_00fad40(&p->m_def); ++i) {
        Unk_SplasherState& d = p->m_states[i];
        const Unk_SplasherState& s = pSrc->m_states[i];
        d.m_04 = s.m_04;
        d.m_00 = s.m_00;
        d.m_10 = s.m_10;
        d.m_20 = s.m_20;
        d.m_28 = s.m_28;
    }
}

// @func 0x00847a80
// Init with script definition `defId`; when it resolves (or the id is 0) resets the states
// (0x847b90, inlined).  The id-0 path reads the definition count anyway (kept as compiled).
void sub_0847a80(void* pv, U32 defId)
{
    Unk_Splashers* p = (Unk_Splashers*)pv;
    Unk_ScriptPointer sp;
    Splasher_InitScriptPointer(&sp, defId);
    sub_002e8f0(&sp);
    p->m_def = sp;
    if (defId != 0 && Unk_ScriptPointerGet(&p->m_def) == NULL)
        return;
    sub_0847b90(p);
}

// @func 0x00847b90
// Resets the states: the first `count` to {1, 0, zero}, the extra one to {0, 1, zero}.
void sub_0847b90(Unk_Splashers* p)
{
    for (I32 i = 0; i < *(const I32*)sub_00fad40(&p->m_def); ++i) {
        p->m_states[i].m_00 = 1;
        p->m_states[i].m_04 = 0;
        p->m_states[i].m_10 = Unk_Vec4(_mm_setzero_ps());
    }
    p->m_extra.m_00 = 0;
    p->m_extra.m_04 = 1;
    p->m_extra.m_10 = Unk_Vec4(_mm_setzero_ps());
}

// @func 0x00847c20
// Splasher update (caller 0x7e2b10): when both definitions resolve, 0x847cf0 for each splasher.
void sub_0847c20(Unk_Splashers* p)
{
    if (Unk_ScriptPointerGet(&p->m_def) == NULL)
        return;
    if (p->m_joints == NULL)
        return;
    Unk_ScriptPointer jointsDef = p->m_joints->m_def;
    if (Unk_ScriptPointerGet(&jointsDef) == NULL)
        return;
    for (I32 i = 0; i < *(const I32*)sub_00fad40(&p->m_def); ++i)
        sub_0847cf0(p, i);
}

// @func 0x00847cf0
// Splasher i: records the start (joint position, clock frame) once the joint has a locator, runs
// the state machine (state 1: group +0x10 spawns the effects +0x28 and goes to state 2, else group
// +0x18 goes to state 2; state 2: group +0x20 goes back to state 1), evaluates group +0x30, then
// kills the kept particle in state 1 or moves it to the joint (0x848e50 inlined; position modes
// 1 / 3 need a cast hit).
void sub_0847cf0(Unk_Splashers* p, I32 i)
{
    const Unk_SplashersDef* pDef = (const Unk_SplashersDef*)sub_00fad40(&p->m_def);
    Unk_SplasherJoints* pJoints = p->m_joints;
    Unk_SplasherState* st = sub_0848240(p, i);   // inlined
    const Unk_SplasherDef& rec = pDef->m_recs[i];
    const I32 joint = Splasher_FindJoint(pJoints, rec.m_04);
    if (joint < 0)
        return;
    Unk_SplasherJoint* pEntries = p->m_joints->m_entries;
    if (!st->m_04 && pEntries[joint].m_13) {
        st->m_10 = pEntries[joint].m_20;
        st->m_20 = sub_0a74fc0()->m_frame;
        st->m_04 = 1;
    }
    p->m_1494 = 0;
    p->m_1480 = 0;
    if (st->m_00 == 2) {
        if (rec.m_20 != NULL && sub_0848260(p, joint, i, rec.m_20, true)) {
            st->m_00 = 1;
            st->m_04 = 0;
        }
    } else if (st->m_00 == 1) {
        if (sub_0848260(p, joint, i, rec.m_10, true)) {
            sub_0848520(p, joint, i, rec.m_28);
            st->m_00 = 2;
            st->m_04 = 0;
        } else if (rec.m_18 != NULL && sub_0848260(p, joint, i, rec.m_18, true)) {
            st->m_00 = 2;
            st->m_04 = 0;
        }
    }
    p->m_1494 = 1;
    p->m_1480 = 0;
    if (rec.m_30 != NULL)
        sub_0848260(p, joint, i, rec.m_30, true);

    Unk_ParticleRef* pRef = (Unk_ParticleRef*)&st->m_28.m_00;
    if (pRef->m_p == NULL || pRef->m_gen == 0 || *(U32* const*)pRef->m_p == NULL ||
        **(U32* const*)pRef->m_p != pRef->m_gen)
        return;
    if (st->m_00 == 1) {
        sub_08ce0a0(g_16970f0, pRef, true);
        pRef->m_p = NULL;
        pRef->m_gen = 0;
        return;
    }
    const U32 posMode = st->m_28.m_10;
    if ((posMode | 2) == 3 && !pEntries[joint].m_b1)
        return;
    const Locator loc = sub_0848e50(p, st->m_28.m_1c, posMode, st->m_28.m_14, st->m_28.m_18);
    const Unk_Binding binding;
    const BoundFrame frame(loc, binding);
    sub_08cf1b0(g_16970f0, pRef, &frame);
}

// @func 0x00848100
// Joint index of `id` in the owner's joint set (0x845770 inlined), -1 without a joint set.
I32 sub_0848100(const Unk_Splashers* p, StringId32 id)
{
    Unk_SplasherJoints* pJoints = p->m_joints;
    if (pJoints == NULL)
        return -1;
    return Splasher_FindJoint(pJoints, id);
}

// @func 0x00848170
// Index of the joint record whose +0x08 id is `id`, -1 without a joint set or match.  (o55-glib-2)
I32 sub_0848170(const Unk_Splashers* p, StringId32 id)
{
    Unk_SplasherJoints* pJoints = p->m_joints;
    if (pJoints == NULL)
        return -1;
    for (I64 i = 0; i < pJoints->m_count; ++i) {
        if ((*(Unk_SplasherJointsDef* const*)sub_00fad40(&pJoints->m_def))->m_joints[i].m_08 == id)
            return (I32)i;
    }
    return -1;
}

// @func 0x008481f0
// sub_0847520 on the owner's joint set (inlined), 0 without one.  Called from TU 9 (0x58e20,
// 0x59400).  (o55-glib-2)
U32 sub_08481f0(const Unk_Splashers* p, I32 i)   // zero-extended to 32 bits [V 0x848233]
{
    if (i < 0 || p->m_joints == NULL)
        return 0;
    return sub_0847520(p->m_joints, i);
}

// @func 0x00848240
// State i, or the extra state for a negative index.
Unk_SplasherState* sub_0848240(Unk_Splashers* p, I32 i)
{
    return i >= 0 ? &p->m_states[i] : &p->m_extra;
}

// @func 0x00848260
// Condition group of splasher i: false until the start is recorded; the joint is `joint` or the
// group's joint id (+0x14, -1 when absent: entry -1 is then read, kept as compiled) and must have
// a cast result (+0xb0).  Mode (+0x10): 0 all true, 1 any true, 2 none true, 3 not all true; the
// list (+0x18) stops as soon as the answer is known.  An empty list gives true for modes 0 / 2.
bool sub_0848260(Unk_Splashers* p, I32 joint, I32 i, const Unk_SplasherCond* pGroup, bool b)
{
    if (!sub_0848240(p, i)->m_04)   // inlined
        return false;
    I32 j = joint;
    const StringId32 id = SPL_AT(StringId32, pGroup, 0x14);
    if (id != 0)
        j = Splasher_FindJoint(p->m_joints, id);
    if (!p->m_joints->m_entries[j].m_b0)
        return false;
    const U32 mode = SPL_AT(U32, pGroup, 0x10);
    const bool all = (mode | 2) == 2;
    bool result = all;
    bool out;   // INFERRED: the 6th argument is a byte flag (only type 17 writes it, 0x84942a)
    for (const Unk_SplasherCond* c = SPL_AT(const Unk_SplasherCond*, pGroup, 0x18); c != NULL && result == all;
         c = c->m_next) {
        const bool r = sub_0848f20(p, j, i, c, b, &out);
        switch (SPL_AT(U32, pGroup, 0x10)) {
        case 0:
            if (!r)
                result = false;
            break;
        case 1:
            if (r)
                result = true;
            break;
        case 2:
            if (r)
                result = false;
            break;
        case 3:
            if (!r)
                result = true;
            break;
        }
    }
    return result;
}

// @func 0x00848520
// Runs an effect list for joint `joint` of splasher i (index -1: the extra state; 0x849730 and the
// native).  Each effect whose condition group holds:
//   1 particle +0x18 at the locator 0x848e50(+0x1c position mode, +0x20 / +0x24 direction modes);
//     position modes 2 / 3 replace the particle kept in the state (killed first);
//   2 ring of +0x28 ripples around the position (mode +0x18): radius lerp(+0x1c, +0x20) by the
//     joint speed / +0x24 (both clamped to 0..1), start offset +0x2c along X rotated about Y by a
//     random multiple of 360 / count;
//   3 sound process +0x18 at the position (mode +0x1c) (sub_0703250, SpawnProcess);
//   4 script lambda +0x18 called with the owner's user id.
void sub_0848520(Unk_Splashers* p, I32 joint, I32 i, const void* pEffect)
{
    const Unk_SplasherEffect* e = (const Unk_SplasherEffect*)pEffect;
    if (e == NULL)
        return;
    Unk_SplasherState* st = sub_0848240(p, i);   // inlined
    for (; e != NULL; e = e->m_next) {
        if (e->m_cond != NULL && !sub_0848260(p, joint, i, e->m_cond, false))
            continue;
        switch (e->m_type) {
        case 1: {
            const Locator loc = sub_0848e50(p, joint, SPL_AT(U32, e, 0x1c), SPL_AT(U32, e, 0x20),
                                            SPL_AT(U32, e, 0x24));   // inlined
            const Unk_Binding binding;
            const BoundFrame frame(loc, binding);
            if (SPL_AT(StringId32, e, 0x18) == 0)
                break;
            if ((SPL_AT(U32, e, 0x1c) & ~1u) == 2) {
                Unk_ParticleRef* pRef = (Unk_ParticleRef*)&st->m_28.m_00;
                sub_08ce0a0(g_16970f0, pRef, true);
                *pRef = sub_08cffe0(g_16970f0, &frame, SPL_AT(StringId32, e, 0x18), NULL, 0, s_file, 0x710);
                st->m_28.m_1c = joint;
                st->m_28.m_10 = SPL_AT(U32, e, 0x1c);
                st->m_28.m_14 = SPL_AT(U32, e, 0x20);
                st->m_28.m_18 = SPL_AT(U32, e, 0x24);
            } else {
                sub_08cffe0(g_16970f0, &frame, SPL_AT(StringId32, e, 0x18), NULL, 0, s_file, 0x71c);
            }
            break;
        }
        case 2: {
            const Unk_Vec4 base = sub_0846ec0(p->m_joints, joint, SPL_AT(U32, e, 0x18));   // inlined
            const __m128 vel = p->m_joints->m_entries[joint].m_40.m;
            const float radiusMax = SPL_AT(float, e, 0x20);
            const float speedMax = SPL_AT(float, e, 0x24);
            const __m128 vStart = _mm_set1_ps(SPL_AT(float, e, 0x2c));
            const float step = 360.0f / (float)SPL_AT(I32, e, 0x28);
            float a = Splasher_WrapDeg(fmodf(sub_0c6f700() * step + 0.0f, 360.0f)) * 0.0174532924f * 0.5f;
            const float s = _FSin(a, 0);
            const float c = _FSin(a, 1);
            if (SPL_AT(I32, e, 0x28) <= 0)
                break;
            float t = Splasher_SafeLen(vel) / speedMax;
            float rMin = SPL_AT(float, e, 0x1c);
            float rMax = radiusMax;
            rMin = rMin > 0.0f ? rMin : 0.0f;
            t = t > 0.0f ? t : 0.0f;
            rMax = rMax > 0.0f ? rMax : 0.0f;
            t = t < 1.0f ? t : 1.0f;
            rMin = rMin < 1.0f ? rMin : 1.0f;
            rMax = rMax < 1.0f ? rMax : 1.0f;
            const float radius = rMax * t + rMin * (1.0f - t);
            __m128 off = UnkQ_Rotate(_mm_setr_ps(0.0f, s, 0.0f, c), _mm_mul_ps(vStart, _mm_set_ss(1.0f)));
            const float stepRad = Splasher_WrapDeg(fmodf(step, 360.0f)) * 0.0174532924f * 0.5f;
            for (I32 k = 0; k < SPL_AT(I32, e, 0x28); ++k) {
                const __m128 pt = _mm_add_ps(base.m, off);
                Unk_Vec3f pos;
                pos.x = _mm_cvtss_f32(pt);
                pos.y = _mm_cvtss_f32(_mm_shuffle_ps(pt, pt, 0x55));
                pos.z = _mm_cvtss_f32(_mm_shuffle_ps(pt, pt, 0xaa));
                sub_0c119a0(g_1a93220, &pos, 3, 0, 0.0f, radius);
                const float s2 = _FSin(stepRad, 0);
                const float c2 = _FSin(stepRad, 1);
                off = UnkQ_Rotate(_mm_setr_ps(0.0f, s2, 0.0f, c2), off);
            }
            break;
        }
        case 3: {
            const Unk_Vec4 pos = sub_0846ec0(p->m_joints, joint, SPL_AT(U32, e, 0x1c));   // inlined
            alignas(16) U8 info[0x220];   // spawn info of the sound process (sfx-process.cpp) [I size]
            sub_0703250(info, SPL_AT(StringId32, e, 0x18), pos, 0);
            sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
            break;
        }
        case 4: {
            Unk_ScriptValue arg;
            arg.m_u64 = p->m_owner != NULL ? p->m_owner->field_a8 : 0;
            EvalEx(SPL_AT(const Unk_ScriptLambda*, e, 0x18), 1, &arg);
            break;
        }
        }
    }
}

// @func 0x00848e50
// Locator of joint `joint`: position by mode (0x846ec0), rotation sub_0c6e230 of two directions
// (0x846f20).
Locator sub_0848e50(const Unk_Splashers* p, I32 joint, U32 posMode, U32 mode1, U32 mode2)
{
    const Unk_Vec4 pos = sub_0846ec0(p->m_joints, joint, posMode);   // inlined
    const Unk_Vec4 a = sub_0846f20(p->m_joints, joint, mode1);
    const Unk_Vec4 b = sub_0846f20(p->m_joints, joint, mode2);
    const Unk_Vec4 q = sub_0c6e230(a, b, false);
    return Locator(pos.m, q.m);
}

// @func 0x00848f20
// One condition of splasher i on joint `joint` (type at +0x00; payload from +0x10; ranges are
// inclusive and either order).  1 cast hit; 2 surface type name (g_1519620) == id; 3 surface bits
// contain all of mask(+0x10) and none of mask(+0x14) (0x847590 inlined); 4 seconds since the start
// >= +0x10; 5 distance from the start >= +0x10; 6 hit-normal angle from up (degrees) in range;
// 7 height above the hit plane in range; 8 height above joint id +0x10 in [+0x14, +0x18]; 9 / 10 /
// 11 owner +0x230 length / XZ length / y; 12 / 19 joint velocity / acceleration length; 13 / 20
// velocity XZ length; 14 / 21 velocity y; 15 / 22 velocity / acceleration along the direction
// *(+0x10) rotated by the object locator, in [+0x18, +0x1c]; 16 script lambda; 17 nested group
// (the condition itself); 18 hook g_1677148.
bool sub_0848f20(Unk_Splashers* p, I32 joint, I32 i, const Unk_SplasherCond* c, bool b, bool* pOut)
{
    Unk_SplasherJoints* pJoints = p->m_joints;
    const Unk_SplasherJoint* pEntries = pJoints->m_entries;
    const Unk_SplasherJoint& e = pEntries[joint];
    switch (c->m_type) {
    case 1:
        return e.m_b1;
    case 2: {
        const U32 type = (U8)e.m_b8;
        const char* pName = type <= 0x48 ? g_1519620[type] : "invalid-data";
        return SPL_AT(StringId32, c, 0x10) == StringToStringId(pName, true);
    }
    case 3: {
        const U64 masks = SPL_AT(U64, c, 0x10);
        const U64 need = sub_0847590((U32)masks);           // inlined
        const U64 reject = sub_0847590((U32)(masks >> 32));  // inlined
        const bool hasAll = (e.m_b8 & need) == need;
        if (e.m_b8 & reject)
            return false;
        return hasAll;
    }
    case 4: {
        const I32 now = sub_0a74fc0()->m_frame;
        return (float)(now - sub_0848240(p, i)->m_20) / 300.0f >= SPL_AT(float, c, 0x10);
    }
    case 5: {
        const float d2 = Splasher_LenSq(_mm_sub_ps(e.m_20.m, sub_0848240(p, i)->m_10.m));
        const float r = SPL_AT(float, c, 0x10);
        return d2 >= r * r;
    }
    case 6: {
        if (!e.m_b1)
            return false;
        const float cosA = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(e.m_d0.m, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f))));
        return Splasher_InRange(acosf(cosA) * 57.2957802f, SPL_AT(float, c, 0x10), SPL_AT(float, c, 0x14));
    }
    case 7:
        return Splasher_InRange(e.m_e0, SPL_AT(float, c, 0x10), SPL_AT(float, c, 0x14));
    case 8: {
        float d = 0.0f;
        const I32 k = Splasher_FindJoint(pJoints, SPL_AT(StringId32, c, 0x10));
        if (k >= 0)
            d = _mm_cvtss_f32(_mm_movehdup_ps(e.m_20.m)) -
                _mm_cvtss_f32(_mm_movehdup_ps(p->m_joints->m_entries[k].m_20.m));
        return Splasher_InRange(d, SPL_AT(float, c, 0x14), SPL_AT(float, c, 0x18));
    }
    case 9:
        return Splasher_InRange(Splasher_SafeLen(p->m_owner->field_230.m), SPL_AT(float, c, 0x10),
                                SPL_AT(float, c, 0x14));
    case 10:
        return Splasher_InRange(Splasher_SafeLen(_mm_blend_ps(_mm_setzero_ps(), p->m_owner->field_230.m, 0xd)),
                                SPL_AT(float, c, 0x10), SPL_AT(float, c, 0x14));
    case 11:
        return Splasher_InRange(SPL_AT(float, p->m_owner, 0x234), SPL_AT(float, c, 0x10), SPL_AT(float, c, 0x14));
    case 12:
        return Splasher_InRange(Splasher_SafeLen(e.m_40.m), SPL_AT(float, c, 0x10), SPL_AT(float, c, 0x14));
    case 13:
    case 20:
        return Splasher_InRange(Splasher_SafeLen(_mm_blend_ps(_mm_setzero_ps(), e.m_40.m, 0xd)),
                                SPL_AT(float, c, 0x10), SPL_AT(float, c, 0x14));
    case 14:
    case 21:
        return Splasher_InRange(SPL_AT(float, &e, 0x44), SPL_AT(float, c, 0x10), SPL_AT(float, c, 0x14));
    case 15:
    case 22: {
        const Unk_Vec4* pDir = SPL_AT(const Unk_Vec4*, c, 0x10);
        const __m128 dir = pDir != NULL ? pDir->m : _mm_setzero_ps();
        const __m128 v = UnkQ_Rotate(p->m_owner->m_boundFrame.GetLocatorWs().m_rot.m, dir);
        const __m128 n = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setzero_ps());
        const __m128 w = c->m_type == 15 ? e.m_40.m : e.m_50.m;
        const float d = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(n, w)));
        return Splasher_InRange(d, SPL_AT(float, c, 0x18), SPL_AT(float, c, 0x1c));
    }
    case 16: {
        Unk_ScriptValue arg;
        arg.m_u64 = p->m_owner != NULL ? p->m_owner->field_a8 : 0;
        return EvalEx(SPL_AT(const Unk_ScriptLambda*, c, 0x10), 1, &arg).m_i32 != 0;
    }
    case 17: {
        const bool r = sub_0848260(p, joint, i, c, b);
        *pOut = false;
        return r;
    }
    case 18: {
        bool (*pHook)(const Unk_Vec4*) = g_1677148;
        if (pHook == NULL)
            return false;
        const Unk_Vec4 v(_mm_blend_ps(_mm_set1_ps(SPL_AT(float, c, 0x10)), e.m_20.m, 7));
        return pHook(&v);
    }
    case 19:
        return Splasher_InRange(Splasher_SafeLen(e.m_50.m), SPL_AT(float, c, 0x10), SPL_AT(float, c, 0x14));
    }
    return false;
}

// @func 0x008496c0
// Empty (no caller found).
void sub_08496c0() {}

// @func 0x008496d0
// Combines a flag by mode and stores the new value in *pOut (rdi is not read):
//   0: *pOut = v,  result v ? def : false     1: *pOut = v,  result v ? true : def
//   2: *pOut = !v, result v ? false : def     3: *pOut = !v, result v ? def : true
//   other: result def.  Role UNRESOLVED (no caller found).
bool sub_08496d0(void* pUnused, bool v, bool def, U32 mode, bool* pOut)
{
    (void)pUnused;
    switch (mode) {
    case 0:
        *pOut = v;
        if (!v)
            return false;
        break;
    case 1:
        *pOut = v;
        if (v)
            return true;
        break;
    case 2:
        *pOut = !v;
        if (v)
            return false;
        break;
    case 3:
        *pOut = !v;
        if (!v)
            return true;
        break;
    }
    return def;
}

// @func 0x00849720
// Empty (no caller found).
void sub_0849720() {}

// @func 0x00849730
// Spawns the effect `LookupPointer(effectId)` on joint `jointId` (0x848520 with -1) when the joint
// exists and the effect resolves.
void sub_0849730(Unk_Splashers* p, StringId32 jointId, StringId32 effectId)
{
    Unk_SplasherJoints* pJoints = p->m_joints;
    if (pJoints == NULL)
        return;
    const I32 index = Splasher_FindJoint(pJoints, jointId);
    if (index < 0)
        return;
    const void* pEffect = LookupPointer(effectId);
    if (pEffect != NULL)
        sub_0848520(p, index, -1, pEffect);
}

// @func 0x008497e0
// $script::spawn-splasher-effect [N registration]: (effect-id, object, joint-id).  Calls 0x849730
// on the object's splasher set (inlined).  Returns 0.
static Unk_ScriptValue sub_08497e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    const U32 effectId = it.sub_0811a90(0, g_1520714);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    const U32 jointId = it.sub_0811a90(0, g_1520714);
    if (pObj != NULL) {
        Unk_Splashers* pSet = *(Unk_Splashers* const*)((const U8*)pObj + 0x188);
        if (pSet != NULL)
            sub_0849730(pSet, jointId, effectId);
    }
    return Unk_SV(0);
}

// @func 0x00849900
// Empty (no caller found).
void sub_0849900() {}

Unk_ScriptNativeRecord g_1677150;   // 0x1677150 [V lea in 0x849934]

// @func 0x00849910 sym=_GLOBAL__sub_I_splashers.cpp
// Static initialiser: registers the native "spawn-splasher-effect".
static void RegisterNatives()
{
    RECON_REGISTER_NATIVE(g_1677150, "spawn-splasher-effect", sub_08497e0);
}
static struct Unk_Init857 { Unk_Init857() { RegisterNatives(); } } s_init857;
