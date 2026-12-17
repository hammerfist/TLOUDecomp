// t1ps4/src/game/player/ground-move-update-for-strafe-move.cpp (TU 543, 0x5395f0..0x53d9a1, 28
// functions; 28 here).  Reconstruction by o55-gply-8 and player9.  Path from the assert __FILE__ string
// (IsFinite(currentFacing), 0x53b904).
//
// The player's strafe ground-move update: a move component (placeholder Unk_14bda88, named after
// its vtable; 0x40 bytes, factories 0x539660 / 0x5396b0) whose update (slot +0x18, 0x5397a0)
//   1. walks the instances of the player's state layer with a visitor (Unk_14bdad8, vtable
//      0x14bdad8) that turns each instance's align mode (settings +0x28 / +0x2c, mapped through a
//      switch to eight modes; names in the table 0x14bda30) into a desired locator, and blends
//      them by the instance and track fades (0x53a990);
//   2. lets the align source (+0x38, Unk_14bdb10) adjust the result (slot +0x38);
//   3. moves the player through its collision (+0x1e30) in one of three move modes ("GroundMove",
//      "GroundMove Blend in", "Non ground move": table 0x14bda70; inline GetMoveMode below);
//   4. records the fall speed (+0x30), the yaw rate (+0x20), anim-state speeds, and re-places the
//      layer's instances in the new frame (visitor 0x53d6b0).
//
// Vtables: 0x14bda88 (8 slots: 0x49a620 [TU 480], 0x4582a0 [TU 462], 0x539780, 0x5397a0,
// 0x4582d0 [TU 462], 0x53a3d0, 0x53a460, 0x53a480); 0x14bdad8 (5 slots: D1 0x53ac30, D0 0x53ac40,
// 0x53ac50, 0x53ac70, 0x53b710); 0x14bdb10 (3 slots: 0x53d980, 0x505810 [TU 520, inline virtual
// emitted there], 0x53d9a0).
//
// Names with evidence: ComputeDesiredAlignProcedural (__FUNCTION__ of its assert, DB name);
// ComputeDesiredAlignProceduralFaceAnimTrans (DB name, same evidence).  The mode names in the two
// string tables are reproduced as the image's tables.  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_Mul, UnkQ_Rotate, UnkQ_InvRotate, UnkQ_Conj
#include "unk/process.h"          // Process, GetProcessDeltaTime
#include "unk/game-object.h"      // Character, NdGameObject, sub_07dcc00
#include "unk/anim-layer.h"       // Unk_AnimStateLayer, Unk_AnimStateInstance(Track), sub_09fad80, ...
#include "unk/ndphys.h"           // Unk_ProbeFilter28, _SimpleProbe, sub_0923d00
#include "unk/level.h"            // sub_07a0730, sub_0795d20
#include "unk/startup.h"          // g_1524a70, sub_0c84610
#include "unk/msg.h"              // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/ndlib-util.h"       // sub_0bf7a70
#include "unk/game-net.h"         // g_15dee08
#include "unk/gamelib-player.h"   // Unk_NdPlayerCollision, sub_07f9950, sub_07be490, SetVelocity*
#include "unk/game-player.h"      // Unk_PlayerMoveSettings, Unk_14ba1a0, g_15f5110, sub_04a0890, ...

void* operator new(size_t size);
void  operator delete(void* p);

#define GROUND_MOVE_STRAFE_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/ground-move-update-for-strafe-move.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// ===========================================================================
// Inline helpers (operation for operation as inlined in this TU)
// ===========================================================================

// Lanes x, y, z are finite (w ignored); same test as player-move-stick.cpp's IsFinite3.
static inline bool IsFinite3(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 e = _mm_and_ps(_mm_permute_ps(v, 0xa4), inf);
    return _mm_movemask_ps(_mm_cmpeq_ps(e, inf)) == 0;
}

// Z axis of a rotation quaternion (same sequence as npc-accuracy.cpp's Unk_QuatLocalZ).
static inline __m128 Unk_QuatLocalZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), z = UnkV_Splat2(q), y = UnkV_Splat1(q), w = UnkV_Splat3(q);
    __m128 qq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    __m128 fwd = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(fwd, fwd), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// X axis of a rotation quaternion.  [V 0x53cba7..0x53cc07]
static inline __m128 Unk_QuatLocalX(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 qq = _mm_mul_ps(q, q);
    __m128 wz = _mm_mul_ps(w, z);
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat1(qq), UnkV_Splat2(qq)));
    __m128 a = _mm_add_ps(_mm_mul_ps(x, y), wz);
    __m128 c = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(n, c), a);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_set_ss(1.0f));
}

// q * r, or q unchanged when the vector part of r is below 1e-5 in every lane.  [V 0x53ad4f]
static inline __m128 Unk_QuatMulUnlessIdentity(__m128 q, __m128 r)
{
    const float eps = 1e-5f;
    if (eps > fabsf(_mm_cvtss_f32(r)) && eps > fabsf(_mm_cvtss_f32(_mm_movehdup_ps(r))) &&
        eps > fabsf(_mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(r), 1)))))
        return q;
    return UnkQ_Mul(q, r);
}

// Degrees wrapped into [-180, 180].
static inline float Unk_WrapDegrees(float a)
{
    a = fmodf(a, 360.0f);
    if (-180.0f > a)
        a += 360.0f;
    else if (a > 180.0f)
        a += -360.0f;
    return a;
}

// Yaw of a direction (x, z) in degrees, wrapped.
static inline float Unk_YawDegrees(__m128 dir)
{
    return Unk_WrapDegrees(atan2f(_mm_cvtss_f32(dir),
                                  _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(dir), 1)))) *
                           57.29578f);
}

// Length of the (x, z) part of v, splatted (0 below FLT_MIN).
static inline __m128 Unk_HorizontalLength(__m128 v)
{
    __m128 sq = _mm_mul_ps(v, v);
    return UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
}

// Shortest-arc rotation taking the unit direction `from` to `to` (same sequence as armik.cpp's
// ArmIk_ShortestArc): identity when they are (nearly) equal, (0, 1, 0, 0) when the cross product
// vanishes and they point apart.
static inline __m128 Unk_ShortestArc(__m128 from, __m128 to)
{
    __m128 q = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    float dot = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(from, to)));
    if (0.999999f > dot) {
        __m128 c = _mm_sub_ps(_mm_mul_ps(from, _mm_permute_ps(to, 9)), _mm_mul_ps(_mm_permute_ps(from, 9), to));
        __m128 cSq = UnkV_Splat0(UnkV_HSum3(_mm_permute_ps(_mm_mul_ps(c, c), 9)));
        float len = _mm_cvtss_f32(UnkV_SafeSqrt(cSq));
        if (len > 1e-5f) {
            float h = dot * 0.5f;
            float cw2 = h + 0.5f;
            float cw = cw2 <= 0.0f ? 0.0f : sqrtf(cw2);
            float sw2 = 0.5f - h;
            float sw = sw2 <= 0.0f ? 0.0f : sqrtf(sw2);
            __m128 v = _mm_mul_ps(_mm_permute_ps(c, 9), _mm_set1_ps(sw / len));
            __m128 p = _mm_castpd_ps(_mm_blend_pd(_mm_castps_pd(v),
                                                  _mm_castps_pd(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)), 2));
            __m128 v4 = _mm_shuffle_ps(p, _mm_shuffle_ps(v, p, 0xf6), 0x84);
            __m128 cwv = _mm_permute_ps(_mm_set_ss(cw), 0x24);
            q = _mm_shuffle_ps(v4, _mm_shuffle_ps(cwv, v4, 0xe7), 0x24);
        } else if (0.0f > dot) {
            q = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        }
    }
    return q;
}

// ===========================================================================
// Types (file-local: no other TU touches these layouts)
// ===========================================================================

// Desired locator of one instance plus a validity flag (0x30 bytes; copied as two vectors and
// the byte +0x20 [V 0x53a9b7..0x53a9e9]).  The constructor sets only the flag (the default
// locator is written explicitly where one is wanted, 0x53ac50 / 0x53aa77).
struct Unk_AlignResult
{
    Locator m_loc;     // +0x00
    bool    m_valid;   // +0x20 [V]

    Unk_AlignResult() : m_valid(false) {}
};

// Align target of the align source (0x30 bytes): a velocity, a desired facing direction, a turn
// rate and a byte.  [V 0x53b800 (+0x00 scaled by dt), 0x53b926 (+0x20 float, +0x10 direction)]
struct Unk_AlignTarget
{
    Unk_Vec4 m_vel;    // +0x00 [V] added to the position times dt
    Unk_Vec4 m_dir;    // +0x10 [V] desired facing
    float    m_20;     // +0x20 [V] spring rate of sub_053c910
    U8       m_24;     // +0x24 [V] disable steering [I, 0x53bf24]
};

// Object at +0x28 of the component (class UNRESOLVED): slot 0 called by slot +0x10 of the
// component, slot 1 relocates it.  [V 0x539780, 0x53a42e]
class Unk_0539780
{
public:
    virtual void vf_00(void* arg);
    virtual void vf_08(intptr_t delta, uintptr_t lo, uintptr_t hi);
};

// Align source (+0x38 of the component).  0x14bdb10 is its default implementation (8 bytes,
// built by 0x5396b0).  Slot 1 (0x505810, returns `desired` unchanged) is emitted in TU 520.
class Unk_14bdb10
{
public:
    virtual Unk_AlignTarget vf_00(Character* pPlayer);                                 // 0x53d980
    virtual Locator         vf_08(Character* pPlayer, Locator locWs, Locator desired);  // 0x505810 (TU 520)
    virtual void            vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);          // 0x53d9a0
};

// The move component (0x40 bytes).  Slots 0, 1 and 4 are empty functions of other TUs
// (commonactions.cpp's component base [I]).
class Unk_14bda88
{
public:
    Unk_14bda88(Unk_14bdb10* pAlign, Unk_0539780* p28)
        : m_spring(_mm_setzero_ps()), m_yawRate(0.0f), m_28(p28), m_fallSpeed(0.0f), m_pAlign(pAlign)
    {
    }

    virtual void            vf_00();                                                    // 0x49a620 (TU 480)
    virtual void            vf_08();                                                    // 0x4582a0 (TU 462)
    virtual void            vf_10(void* arg);                                           // 0x539780
    virtual void            vf_18(Character* pPlayer);                                  // 0x5397a0 update
    virtual void            vf_20();                                                    // 0x4582d0 (TU 462)
    virtual void            vf_28(intptr_t delta, uintptr_t lo, uintptr_t hi);          // 0x53a3d0 relocate
    virtual Unk_AlignTarget vf_30(Character* pPlayer);                                  // 0x53a460
    virtual Locator         vf_38(Character* pPlayer, Locator locWs, Locator desired);  // 0x53a480

    Locator sub_053a4e0(Character* pPlayer, Locator locWs, Locator desired);   // move (mode switch)
    Locator sub_053caf0(Character* pPlayer, Locator locWs, Locator desired);   // "GroundMove"
    Locator sub_053ce90(Character* pPlayer, Locator locWs, Locator desired);   // "GroundMove Blend in"
    Locator sub_053d3d0(Character* pPlayer, Locator locWs, Locator desired);   // "Non ground move"

    U64          pad_08;
    Unk_Vec4     m_spring;      // +0x10 [V 0x53d2a0] velocity of the blend-in height spring [I]
    float        m_yawRate;     // +0x20 [V 0x53a2ea] degrees per second; read by sub_053c910
    U32          pad_24;
    Unk_0539780* m_28;          // +0x28 [V]
    float        m_fallSpeed;   // +0x30 [V 0x539dc9] [N 'fall speed: %f']
    U32          pad_34;
    Unk_14bdb10* m_pAlign;      // +0x38 [V]
};

// Visitor over the instances of the state layer (vtable 0x14bdad8, built on the stack by
// 0x5397a0; 0xa0 bytes).
class Unk_14bdad8
{
public:
    virtual ~Unk_14bdad8();                                                           // 0x53ac30 / D0 0x53ac40
    virtual Unk_AlignResult vf_10();                                                  // 0x53ac50 default result
    virtual bool            vf_18(Unk_AnimStateInstance* pInst, Unk_AlignResult* pOut);   // 0x53ac70
    virtual Unk_AlignResult vf_20(const Unk_AlignResult& a, const Unk_AlignResult& b, float f0, float f1,
                                  float f2);                                          // 0x53b710 blend

    Unk_14bda88*    m_pComponent;   // +0x08 [V]
    Character*      m_pPlayer;      // +0x10 [V]
    U64             pad_18;
    Locator         m_loc;          // +0x20 [V] player world locator
    Locator         m_delta;        // +0x40 [V] player +0x1ea0 / +0x1eb0 (anim delta [I])
    Unk_AlignTarget m_target;       // +0x60 [V] align source slot 0
    I32             m_moveMode;     // +0x90 [V] GetMoveMode; non-zero forces align mode 0
};

// Context of the instance visitor 0x53d6b0 (0x48 bytes on the stack of 0x5397a0).
struct Unk_53d6b0Ctx
{
    Unk_Vec4               m_oldPos;     // +0x00 [V]
    Unk_Vec4               m_oldRot;     // +0x10 [V]
    Unk_Vec4               m_newPos;     // +0x20 [V]
    Unk_Vec4               m_newRot;     // +0x30 [V]
    Unk_AnimStateInstance* m_pCurrent;   // +0x40 [V] current instance of the layer
};

// Probe output (0x58 bytes on the stack, fields cleared as in player-climb-jumps.cpp's view).
struct Unk_GroundMoveProbeOut
{
    Unk_Vec4 field_00;   // +0x00 [V] 0
    Unk_Vec4 field_10;   // +0x10
    U64      field_20;   // +0x20 [V] 0
    float    field_28;   // +0x28 [V] -1
    U32      field_2c;
    U32      field_30[7];   // +0x30..+0x4b [V] 0
    U32      field_4c;
    U32      field_50;      // +0x50 [V] 0
};

// Functions of this TU called before their definitions.
Unk_AlignResult sub_053a990(Unk_14bdad8* pVisitor, Unk_AnimStateLayer* pLayer, Unk_AlignResult init);
Locator         ComputeDesiredAlignProcedural(Unk_14bda88* pComp, Character* pPlayer, Locator loc,
                                              Locator unused, Unk_AlignTarget target);
// Same arguments as ComputeDesiredAlignProcedural [V 0x53ae03..].
Locator         sub_053bb00(Unk_14bda88* pComp, Character* pPlayer, Locator loc, Locator delta,
                            Unk_AlignTarget target);
Locator         ComputeDesiredAlignProceduralFaceAnimTrans(Unk_14bda88* pComp, Character* pPlayer, Locator loc,
                                                           Locator delta, Unk_AlignTarget target);
Unk_Vec4        sub_053c910(Unk_14bda88* pComp, const Unk_Vec4& currentFacing, const Unk_Vec4& desiredDir,
                            float rate);
bool            sub_053d6b0(Unk_AnimStateInstance* pInst, Unk_AnimStateLayer* pLayer, void* pCtx);

static inline Unk_NdPlayerCollision* Unk_Collision(Character* pPlayer)
{
    return (Unk_NdPlayerCollision*)((U8*)pPlayer + 0x1e30);
}

// Move mode: 0 "GroundMove", 1 "GroundMove Blend in", 2 "Non ground move" (table 0x14bda70).
// Inlined everywhere; 0x539720 is its "== 0" test.  [V 0x539720, 0x539911, 0x53a6cb]
static inline int GetMoveMode(Character* pPlayer)
{
    if (sub_04a0890(pPlayer)->m_08 != 0)
        return 0;
    const float blend = sub_051ed50(pPlayer);
    const float g = sub_0534f90(pPlayer);
    if (1.0f > blend)
        return 1;
    return g > 0.0f ? 2 : 0;
}

// ===========================================================================
// Functions
// ===========================================================================

// @func 0x005395f0
// Settings of an instance's state: the state info's +0x68 (snapshot m_58), or the default
// record's when either is NULL.  Inlined elsewhere in the TU.  Caller 0x4d0010.
const Unk_PlayerMoveSettings* sub_05395f0(const Unk_AnimStateInstance* pInst)
{
    const Unk_PlayerStateInfo* pInfo;
    if ((const Unk_PlayerStateInfo*)sub_09e2cf0(pInst)->m_58 != NULL &&
        ((const Unk_PlayerStateInfo*)sub_09e2cf0(pInst)->m_58)->m_68 != NULL)
        pInfo = (const Unk_PlayerStateInfo*)sub_09e2cf0(pInst)->m_58;
    else
        pInfo = sub_04a0d80();
    return pInfo->m_68;
}

static const char* const s_alignModeNames[8] = {   // 0x14bda30
    "Anim",
    "Procedural",
    "Anim delta with Procedural direction",
    "Procedural with anim speed",
    "Anim rot zero trans",
    "Procedural face anim trans",
    "Procedural trans anim ap facing",
    "Procedural trans anim speed and ap facing",
};
static const char* const s_moveModeNames[3] = {   // 0x14bda70
    "GroundMove",
    "GroundMove Blend in",
    "Non ground move",
};

// @func 0x00539640
// Name of an align mode (no range check).
const char* sub_0539640(U32 mode)
{
    return s_alignModeNames[mode];
}

// @func 0x00539650
// Name of a move mode (no range check).
const char* sub_0539650(U32 mode)
{
    return s_moveModeNames[mode];
}

// @func 0x00539660
// Factory: the component with an align source and the +0x28 object.  5 callers.
Unk_14bda88* sub_0539660(Unk_14bdb10* pAlign, Unk_0539780* p28)
{
    return new Unk_14bda88(pAlign, p28);
}

// @func 0x005396b0
// Factory: the component with a default align source and no +0x28 object.
Unk_14bda88* sub_05396b0()
{
    return new Unk_14bda88(new Unk_14bdb10, NULL);
}

// @func 0x00539720
// True in the "GroundMove" mode.  Callers 0x4feab0, 0x4ffdc0.
bool sub_0539720(Character* pPlayer)
{
    return GetMoveMode(pPlayer) == 0;
}

// @func 0x00539780
// INFERRED: one argument is passed through unchanged. The slot load is not folded into the tail
// jump, which clang 3.8 does only when the tail call forwards arguments. UNRESOLVED: its type and
// register (a pointer-sized integer argument is assumed).
void Unk_14bda88::vf_10(void* arg)
{
    if (m_28 != NULL)
        m_28->vf_00(arg);
}

// @func 0x005397a0
// Update (slot +0x18).
void Unk_14bda88::vf_18(Character* pPlayer)
{
    const __m128 animDeltaPos = UNK_AT(__m128, pPlayer, 0x1ea0);
    const __m128 animDeltaRot = UNK_AT(__m128, pPlayer, 0x1eb0);
    const Locator locWs = pPlayer->m_boundFrame.GetLocatorWs();
    const Unk_AlignTarget target = vf_30(pPlayer);
    __m128 animPos = locWs.m_pos.m;
    const __m128 animRot = Unk_QuatMulUnlessIdentity(locWs.m_rot.m, animDeltaRot);
    const int moveMode = GetMoveMode(pPlayer);

    Unk_14bdad8 visitor;
    visitor.m_pComponent = this;
    visitor.m_pPlayer = pPlayer;
    visitor.m_loc = Locator(animPos, locWs.m_rot.m);
    visitor.m_delta = Locator(animDeltaPos, animDeltaRot);
    visitor.m_target = target;
    visitor.m_moveMode = moveMode;

    Unk_AnimStateLayer* pLayer = sub_09fad80(sub_07dcc00(pPlayer));
    Unk_AlignResult init;
    init.m_loc = Locator(animPos, locWs.m_rot.m);
    Unk_AlignResult res = sub_053a990(&visitor, pLayer, init);
    res.m_loc = vf_38(pPlayer, locWs, res.m_loc);

    __m128 animDelta = _mm_sub_ps(locWs.m_pos.m, res.m_loc.m_pos.m);
    const float dt = GetProcessDeltaTime();

    // Debug: pull the result towards a spawner along its z axis (g_15f5110 +0x2e4: spawner id,
    // +0x2e8: rate, +0x2ec: disabled).  [V 0x539ac3..0x539c83]
    const U32 spawnerId = UNK_AT(U32, g_15f5110, 0x2e4);
    if (spawnerId != 0 && !UNK_AT(U8, g_15f5110, 0x2ec)) {
        if (EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, spawnerId)) {
            const __m128 d = _mm_sub_ps(res.m_loc.m_pos.m, locWs.m_pos.m);
            const Locator spawnerLoc = sub_0795d20(pSpawner);
            __m128 axis = _mm_blend_ps(Unk_QuatLocalZ(spawnerLoc.m_rot.m), _mm_setzero_ps(), 0xa);
            axis = UnkV_NormalizeOr(axis, UnkV_Dot3(axis, axis), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
            const float rate = UNK_AT(float, g_15f5110, 0x2e8);
            const float along = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, axis)));
            float lim = GetProcessDeltaTime() * rate + along;
            lim = 0.0f < lim ? 0.0f : lim;
            const float clamped = along > lim ? along : lim;
            const __m128 side = _mm_sub_ps(d, _mm_mul_ps(axis, _mm_set1_ps(along)));
            res.m_loc.m_pos = _mm_add_ps(locWs.m_pos.m, _mm_add_ps(side, _mm_mul_ps(axis, _mm_set1_ps(clamped))));
        }
    }

    animPos = _mm_add_ps(animPos, animDeltaPos);
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    const Locator final = sub_053a4e0(pPlayer, locWs, res.m_loc);

    __m128 finalPos = final.m_pos.m;
    __m128 finalRot;
    if (GetProcessDeltaTime() > 0.0f) {
        const __m128 vel = _mm_mul_ps(UnkV_RecipNR(_mm_set1_ps(dt)), animDelta);
        SetVelocityFromDelta(pColl, Unk_Vec4(_mm_sub_ps(finalPos, locWs.m_pos.m)));
        const float fall = m_fallSpeed;
        const float v = GetProcessDeltaTime() * -10.0f + fall;
        const float minFall = UNK_AT(float, pPlayer, 0x1e94);
        m_fallSpeed = minFall > v ? minFall : v;

        if (g_15f70f8) {
            sub_0c84610(2);
            sub_0c84640("fall speed: %f\n", (double)m_fallSpeed);
            sub_0c84610(2);
            sub_0c84640("On ground: %s\n", sub_07f9950(pColl) ? "true" : "false");
            sub_0c84610(2);
            float len = _mm_cvtss_f32(Unk_HorizontalLength(_mm_sub_ps(animPos, locWs.m_pos.m)));
            sub_0c84640("Anim velocity: %f\n", (double)(len / GetProcessDeltaTime()));
            sub_0c84610(2);
            len = _mm_cvtss_f32(Unk_HorizontalLength(_mm_sub_ps(res.m_loc.m_pos.m, locWs.m_pos.m)));
            sub_0c84640("Desired velocity: %f\n", (double)(len / GetProcessDeltaTime()));
            sub_0c84610(2);
            len = _mm_cvtss_f32(Unk_HorizontalLength(_mm_sub_ps(finalPos, locWs.m_pos.m)));
            sub_0c84640("Final velocity: %f\n", (double)(len / GetProcessDeltaTime()));
        }

        Unk_9fa7b0_Data* pData = sub_09fa7b0(sub_07dcc00(pPlayer));
        const __m128 speed = Unk_HorizontalLength(UNK_AT(__m128, pPlayer, 0x1e90));
        const __m128 velLen = Unk_HorizontalLength(vel);
        UNK_AT(float, pData, 0x350) = _mm_cvtss_f32(_mm_min_ps(speed, velLen));
        UNK_AT(float, sub_09fa7a0(sub_07dcc00(pPlayer)), 0x10) = _mm_cvtss_f32(velLen);

        const float yawFrom = Unk_YawDegrees(Unk_QuatLocalZ(locWs.m_rot.m));
        finalRot = final.m_rot.m;
        const float yawTo = Unk_YawDegrees(Unk_QuatLocalZ(finalRot));
        const float turn = Unk_WrapDegrees(yawTo - yawFrom);
        m_yawRate = turn / GetProcessDeltaTime();
    } else {
        finalRot = final.m_rot.m;
    }

    Unk_AnimStateLayer* pLayer2 = sub_09fad80(sub_07dcc00(pPlayer));
    Unk_53d6b0Ctx ctx;
    ctx.m_oldPos = animPos;
    ctx.m_oldRot = animRot;
    ctx.m_newPos = finalPos;
    ctx.m_newRot = finalRot;
    ctx.m_pCurrent = sub_09fbd50(pLayer2);
    sub_09fe530(pLayer2, sub_053d6b0, &ctx);

    if (GetMoveMode(pPlayer) == 0 && sub_07f9950(pColl))
        sub_04a4940(pPlayer);
}

// @func 0x0053a3d0
// Relocate (slot +0x28): the align source and the +0x28 object, then the pointers to them.
void Unk_14bda88::vf_28(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    if (m_pAlign != NULL) {
        m_pAlign->vf_10(delta, lo, hi);
        char* q = (char*)m_pAlign;
        if (q < (char*)hi && q >= (char*)lo && q)
            m_pAlign = (Unk_14bdb10*)(q + delta);
    }
    if (m_28 != NULL) {
        m_28->vf_08(delta, lo, hi);
        char* q = (char*)m_28;
        if (q < (char*)hi && q >= (char*)lo && q)
            m_28 = (Unk_0539780*)(q + delta);
    }
}

// @func 0x0053a460
Unk_AlignTarget Unk_14bda88::vf_30(Character* pPlayer)
{
    return m_pAlign->vf_00(pPlayer);
}

// @func 0x0053a480
Locator Unk_14bda88::vf_38(Character* pPlayer, Locator locWs, Locator desired)
{
    return m_pAlign->vf_08(pPlayer, locWs, desired);
}

// @func 0x0053a4e0
// Applies the desired locator through the collision in the current move mode.  In network
// games with the move stick pushed, the target is first pulled towards an object near it
// (handle kept at player +0x1f50 / +0x1f58); the +0x11d0 object's slot +0x60 result replaces that
// handle.  The handle is cleared at the end.  Case 3 cannot be reached (GetMoveMode returns 0..2).
Locator Unk_14bda88::sub_053a4e0(Character* pPlayer, Locator locWs, Locator desired)
{
    __m128 pos = desired.m_pos.m;
    const __m128 rot = desired.m_rot.m;
    if (g_15dee08[0x32] && sub_07be490((Unk_PlayerJoypad*)((U8*)pPlayer + 0x1cb0), 0) > 0.0f) {
        if (NdGameObject* pObj = sub_0485ee0(Unk_Collision(pPlayer), desired.m_pos, 0.2f)) {
            const __m128 p = desired.m_pos.m;
            const Locator objLoc = pObj->m_boundFrame.GetLocatorWs();
            UNK_AT(Unk_ProcessHandleRec*, pPlayer, 0x1f50) = pObj->m_pHandle;
            UNK_AT(U32, pPlayer, 0x1f58) = pObj->field_8c;
            const __m128 d = _mm_blend_ps(_mm_sub_ps(p, objLoc.m_pos.m), _mm_setzero_ps(), 2);
            const __m128 lenSq = UnkV_Dot3(d, d);
            const __m128 rs = UnkV_RsqrtNR(lenSq);
            const __m128 len = _mm_and_ps(_mm_mul_ps(lenSq, rs), _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), lenSq));
            const __m128 dir = _mm_blendv_ps(_mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f), _mm_mul_ps(d, rs),
                                             _mm_cmplt_ps(_mm_set1_ps(1e-30f), lenSq));
            float t = _mm_cvtss_f32(len);
            t = t + t;
            t = t > 0.0f ? t : 0.0f;
            t = t < 1.0f ? t : 1.0f;
            const float w = (1.0f - t) * 0.5f + t * 0.0f;
            pos = _mm_add_ps(pos, _mm_mul_ps(dir, _mm_set1_ps(w)));
        }
    }
    void* p11d0 = UNK_AT(void*, pPlayer, 0x11d0);
    if (Process* pOther = UNK_VCALL(Process*, p11d0, 0x60)(p11d0)) {
        UNK_AT(Unk_ProcessHandleRec*, pPlayer, 0x1f50) = pOther->m_pHandle;
        UNK_AT(U32, pPlayer, 0x1f58) = pOther->field_8c;
    }

    const int mode = GetMoveMode(pPlayer);
    Locator result(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    switch (mode) {
    case 1:
        result = sub_053ce90(pPlayer, locWs, Locator(pos, rot));
        break;
    case 2:
        result = sub_053d3d0(pPlayer, locWs, Locator(pos, rot));
        break;
    case 3: {
        Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
        SetVelocityFromDelta(pColl, Unk_Vec4(_mm_sub_ps(pos, locWs.m_pos.m)));
        sub_07f8210(pColl);
        pPlayer->sub_07cded0(Unk_Vec4(rot));
        result = pPlayer->m_boundFrame.GetLocatorWs();
        break;
    }
    default:
        result = sub_053caf0(pPlayer, locWs, Locator(pos, rot));
        break;
    }
    UNK_AT(Unk_ProcessHandleRec*, pPlayer, 0x1f50) = NULL;
    UNK_AT(U32, pPlayer, 0x1f58) = 0;
    return result;
}

// @func 0x0053a990
// Blended desired locator over the state layer: tracks newest first, inside each track the
// instances newest first; each blend gets (1, 1, 1) for the first element and else (min of the
// two fades, fade, fade target) / the track's three values.  NULL layer: init.
Unk_AlignResult sub_053a990(Unk_14bdad8* pVisitor, Unk_AnimStateLayer* pLayer, Unk_AlignResult init)
{
    if (pLayer == NULL)
        return init;
    Unk_AlignResult r = init;
    const U32 numTracks = pLayer->m_numTracks;
    for (U32 i = 0; i != numTracks; i++) {
        Unk_AnimStateInstanceTrack* pTrack = pLayer->m_ppTracks[numTracks - 1 - i];
        if (pTrack == NULL)
            continue;
        Unk_AlignResult tr = r;
        I32 j = 0;
        for (I32 k = pTrack->m_numInstances - 1; k != -1; k--, j--) {
            Unk_AnimStateInstance* pInst = pTrack->sub_09b7380(k);
            if (pInst == NULL)
                continue;
            Unk_AlignResult leaf;
            leaf.m_loc = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
            if (!pVisitor->vf_18(pInst, &leaf))
                continue;
            float f0 = 1.0f, f1 = 1.0f, f2 = 1.0f;
            if (j != 0) {
                f1 = pInst->m_148;
                f2 = pInst->m_154;
                f0 = f2 < f1 ? f2 : f1;
            }
            tr = pVisitor->vf_20(tr, leaf, f0, f1, f2);
        }
        float f0 = 1.0f, f1 = 1.0f, f2 = 1.0f;
        if (i != 0) {
            f0 = pTrack->sub_09b7760();
            f1 = pTrack->sub_09b7790();
            f2 = pTrack->sub_09b77c0();
        }
        r = pVisitor->vf_20(r, tr, f0, f1, f2);
    }
    return r;
}

// @func 0x0053ac30 sym=_ZN11Unk_14bdad8D2Ev
Unk_14bdad8::~Unk_14bdad8()
{
}

// @func 0x0053ac40 sym=_ZN11Unk_14bdad8D0Ev
// (deleting destructor; defined with ~Unk_14bdad8 above)

// @func 0x0053ac50
Unk_AlignResult Unk_14bdad8::vf_10()
{
    Unk_AlignResult r;
    r.m_loc = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    r.m_valid = false;
    return r;
}

// @func 0x0053ac70
// Desired locator of one instance by its align mode.  The DC mode (+0x28, or +0x2c when the
// state's record +0x18 is set and +0x2c is non-zero) is 1-based; 9 maps to 0 like the default.
// Mode 0 is forced when the visitor's move mode is not 0 or sub_051ed50 is 0.  Always true.
bool Unk_14bdad8::vf_18(Unk_AnimStateInstance* pInst, Unk_AlignResult* pOut)
{
    int alignMode = 0;
    if (sub_051ed50(m_pPlayer) != 0.0f) {
        const Unk_PlayerMoveSettings* s = sub_05395f0(pInst);
        int v = s->m_alignMode;
        if (UNK_AT(U32, sub_09e2d10(pInst), 0x18) != 0 && s->m_alignModeAlt != 0)
            v = s->m_alignModeAlt;
        switch (v) {
        case 1: alignMode = 0; break;
        case 2: alignMode = 1; break;
        case 3: alignMode = 2; break;
        case 4: alignMode = 3; break;
        case 5: alignMode = 4; break;
        case 6: alignMode = 5; break;
        case 7: alignMode = 6; break;
        case 8: alignMode = 7; break;
        case 9: alignMode = 0; break;
        default: alignMode = 0; break;
        }
    }
    const int mode = m_moveMode == 0 ? alignMode : 0;

    __m128 pos, rot;
    bool valid;
    switch (mode) {
    case 0:   // "Anim": the anim delta applied, not valid
        pos = _mm_add_ps(m_loc.m_pos.m, m_delta.m_pos.m);
        rot = Unk_QuatMulUnlessIdentity(m_loc.m_rot.m, m_delta.m_rot.m);
        valid = false;
        break;
    case 1: {   // "Procedural"
        const Locator l = ComputeDesiredAlignProcedural(m_pComponent, m_pPlayer, m_loc, m_delta, m_target);
        pos = l.m_pos.m;
        rot = l.m_rot.m;
        valid = true;
        break;
    }
    case 2: {   // "Anim delta with Procedural direction"
        const Locator l = sub_053bb00(m_pComponent, m_pPlayer, m_loc, m_delta, m_target);
        pos = l.m_pos.m;
        rot = l.m_rot.m;
        valid = true;
        break;
    }
    case 3: {   // "Procedural with anim speed"
        Character* pPlayer = m_pPlayer;
        Unk_14bda88* pComp = m_pComponent;
        const __m128 targetVel = m_target.m_vel.m;
        const __m128 animDelta = m_delta.m_pos.m;
        const __m128 velLen = UnkV_SafeSqrt(UnkV_Dot3(targetVel, targetVel));
        __m128 dir = 0.01f > _mm_cvtss_f32(velLen) ? animDelta : targetVel;
        dir = UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), _mm_setzero_ps());
        const __m128 speed = UnkV_SafeSqrt(UnkV_Dot3(animDelta, animDelta));
        float invDt = 0.0f;
        if (GetProcessDeltaTime() > 0.0f)
            invDt = 1.0f / GetProcessDeltaTime();
        Unk_AlignTarget t;
        t.m_vel = _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(invDt), speed), dir);
        t.m_dir = m_target.m_dir;
        t.m_20 = m_target.m_20;
        t.m_24 = m_target.m_24;
        // UNRESOLVED: the fourth argument is a stack slot this case never writes (the callee does
        // not read it) [V 0x53b114].
        Locator unused;
        const Locator l = ComputeDesiredAlignProcedural(pComp, pPlayer, m_loc, unused, t);
        pos = l.m_pos.m;
        rot = l.m_rot.m;
        valid = true;
        break;
    }
    case 4:   // "Anim rot zero trans"
        rot = Unk_QuatMulUnlessIdentity(m_loc.m_rot.m, m_delta.m_rot.m);
        pos = m_loc.m_pos.m;
        valid = true;
        break;
    case 5: {   // "Procedural face anim trans"
        const Locator l =
            ComputeDesiredAlignProceduralFaceAnimTrans(m_pComponent, m_pPlayer, m_loc, m_delta, m_target);
        pos = l.m_pos.m;
        rot = l.m_rot.m;
        valid = true;
        break;
    }
    case 6: {   // "Procedural trans anim ap facing"
        Unk_AlignTarget t = m_target;
        const __m128 facing = Unk_QuatMulUnlessIdentity(m_loc.m_rot.m, m_delta.m_rot.m);
        Locator unused;   // UNRESOLVED: never written, not read by the callee [V 0x53b6a0]
        Locator l = ComputeDesiredAlignProcedural(m_pComponent, m_pPlayer, m_loc, unused, t);
        l.m_rot = facing;
        pos = l.m_pos.m;
        rot = l.m_rot.m;
        valid = true;
        break;
    }
    case 7: {   // "Procedural trans anim speed and ap facing"
        Character* pPlayer = m_pPlayer;
        Unk_14bda88* pComp = m_pComponent;
        const __m128 animDelta = m_delta.m_pos.m;
        const __m128 targetVel = m_target.m_vel.m;
        const __m128 lenSq = UnkV_Dot3(animDelta, animDelta);
        const __m128 rs = UnkV_RsqrtNR(lenSq);
        const __m128 animDir = _mm_blendv_ps(_mm_setzero_ps(), _mm_mul_ps(animDelta, rs),
                                             _mm_cmplt_ps(_mm_set1_ps(1e-30f), lenSq));
        const __m128 dir = UnkV_NormalizeOr(targetVel, UnkV_Dot3(targetVel, targetVel), animDir);
        const __m128 speed =
            _mm_and_ps(_mm_mul_ps(lenSq, rs), _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), lenSq));
        const __m128 vel = _mm_mul_ps(dir, speed);
        float invDt = 0.0f;
        if (GetProcessDeltaTime() > 0.0f)
            invDt = 1.0f / GetProcessDeltaTime();
        Unk_AlignTarget t;
        t.m_vel = _mm_mul_ps(_mm_set1_ps(invDt), vel);
        t.m_dir = m_target.m_dir;
        t.m_20 = m_target.m_20;
        t.m_24 = m_target.m_24;
        const __m128 facing = Unk_QuatMulUnlessIdentity(m_loc.m_rot.m, m_delta.m_rot.m);
        Locator unused;   // UNRESOLVED: never written, not read by the callee [V 0x53b535]
        Locator l = ComputeDesiredAlignProcedural(pComp, pPlayer, m_loc, unused, t);
        l.m_rot = facing;
        pos = l.m_pos.m;
        rot = l.m_rot.m;
        valid = true;
        break;
    }
    default:
        pos = m_loc.m_pos.m;
        rot = m_loc.m_rot.m;
        valid = false;
        break;
    }
    pOut->m_loc.m_pos = pos;
    pOut->m_loc.m_rot = rot;
    pOut->m_valid = valid;
    return true;
}

// @func 0x0053b710
// Blend: an invalid b gives b's locator (flag clear); otherwise position lerp and rotation slerp
// (sub_0cd19b0) by f2, valid when either is.  f0 and f1 are not used.
Unk_AlignResult Unk_14bdad8::vf_20(const Unk_AlignResult& a, const Unk_AlignResult& b, float f0, float f1,
                                   float f2)
{
    (void)f0;
    (void)f1;
    Unk_AlignResult r;
    if (b.m_valid) {
        const __m128 t = _mm_set1_ps(f2);
        const __m128 pos = _mm_add_ps(a.m_loc.m_pos.m, _mm_mul_ps(t, _mm_sub_ps(b.m_loc.m_pos.m, a.m_loc.m_pos.m)));
        const Unk_Vec4 rot = sub_0cd19b0(a.m_loc.m_rot, b.m_loc.m_rot, Unk_Vec4(t));
        r.m_loc.m_pos = pos;
        r.m_loc.m_rot = rot;
        r.m_valid = a.m_valid || b.m_valid;
    } else {
        r.m_loc = b.m_loc;
    }
    return r;
}

// @func 0x0053b7e0
// Name: ComputeDesiredAlignProcedural [string-evidence] (DB).  Position: loc + target velocity
// * dt.  Rotation: loc's rotation turned by the shortest arc from the current (flattened) facing
// to sub_053c910's facing.  pPlayer and the fourth argument are not read.
Locator ComputeDesiredAlignProcedural(Unk_14bda88* pComp, Character* pPlayer, Locator loc, Locator unused,
                                      Unk_AlignTarget target)
{
    (void)pPlayer;
    (void)unused;
    Locator r;
    r.m_pos = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(GetProcessDeltaTime()), target.m_vel.m), loc.m_pos.m);
    __m128 f = _mm_blend_ps(Unk_QuatLocalZ(loc.m_rot.m), _mm_setzero_ps(), 0xa);
    f = _mm_mul_ps(f, UnkV_RsqrtNR(UnkV_Dot3(f, f)));
    const Unk_Vec4 currentFacing(f);
    RECON_ASSERT(IsFinite3(currentFacing.m), "IsFinite(currentFacing)", GROUND_MOVE_STRAFE_FILE,
                 "ComputeDesiredAlignProcedural", 0x137);
    const Unk_Vec4 desired = sub_053c910(pComp, currentFacing, target.m_dir, target.m_20);
    const __m128 arc = Unk_ShortestArc(f, desired.m);
    r.m_rot = UnkQ_Mul(loc.m_rot.m, arc);
    return r;
}

// @func 0x0053c910
// Facing turned from currentFacing towards desiredDir by the angle spring sub_0bf7a70 (rate,
// velocity read from the component's +0x20 into a local copy: the spring velocity is not written
// back).  Returns (sin, 0, cos) of the new yaw, normalised, or desiredDir when degenerate.
Unk_Vec4 sub_053c910(Unk_14bda88* pComp, const Unk_Vec4& currentFacing, const Unk_Vec4& desiredDir, float rate)
{
    const float from = Unk_YawDegrees(currentFacing.m);
    const float to = Unk_YawDegrees(desiredDir.m);
    float vel = pComp->m_yawRate;
    const float yaw = Unk_WrapDegrees(sub_0bf7a70(&vel, 0, from, to, GetProcessDeltaTime(), rate)) * 0.017453292f;
    const float s = sinf(yaw);
    const float c = cosf(yaw);
    const __m128 v = _mm_setr_ps(s, 0.0f, c, 0.0f);
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), desiredDir.m);
}

// @func 0x0053caf0
// "GroundMove": optional ground probe ahead of the player (settings +0x34; offsets along the x
// and z axes from the collision's +0x470 / +0x474), the move through the collision with the fall
// speed while airborne, and a snap back to the start when the player was on the ground and the
// probe or the ground check fails afterwards.
Locator Unk_14bda88::sub_053caf0(Character* pPlayer, Locator locWs, Locator desired)
{
    const bool probe = sub_04a0890(pPlayer)->m_34 != 0;
    Unk_14ba1a0 groundProbe;
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    const bool wasOnGround = sub_07f9950(pColl);
    if (probe) {
        const __m128 xOff = _mm_mul_ps(_mm_set1_ps(sub_0483a20(pColl)),
                                       Unk_QuatLocalX(pPlayer->m_boundFrame.GetLocatorWs().m_rot.m));
        const __m128 zAxis = Unk_QuatLocalZ(pPlayer->m_boundFrame.GetLocatorWs().m_rot.m);
        const __m128 zOff = _mm_mul_ps(_mm_set1_ps(sub_0483a30(pColl)), zAxis);
        groundProbe.sub_04b2380(Unk_Vec4(_mm_add_ps(_mm_add_ps(zOff, xOff), desired.m_pos.m)));
    }
    SetVelocityFromDelta(pColl, Unk_Vec4(_mm_sub_ps(desired.m_pos.m, locWs.m_pos.m)));
    const float fall = m_fallSpeed;
    if (!sub_07f9950(pColl))
        SetVelocity(pColl, Unk_Vec4(_mm_add_ps(_mm_setr_ps(0.0f, fall, 0.0f, fall), UNK_AT(__m128, pPlayer, 0x1e90))));
    UNK_AT(float, pPlayer, 0x22c8) = fall;
    sub_07f8210(pColl);
    UNK_AT(float, pPlayer, 0x22c8) = 0.0f;
    if (probe) {
        const bool hit = groundProbe.Unk_14ba1a0::sub_04b25e0(false);
        if (wasOnGround) {
            const bool onGround = sub_07f9950(pColl);
            if (!(hit & onGround)) {
                const __m128 start = locWs.m_pos.m;
                const Locator cur = pPlayer->m_boundFrame.GetLocatorWs();
                sub_07f75e0(pColl, Unk_Vec4(_mm_sub_ps(start, cur.m_pos.m)),
                            Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)));
                UNK_AT(U8, pPlayer, 0x226c) = 1;
            }
        }
    }
    pPlayer->sub_07cded0(desired.m_rot);
    return pPlayer->m_boundFrame.GetLocatorWs();
}

// @func 0x0053ce90
// "GroundMove Blend in": the target (optionally the state's align channel 0xeb87513f, and the
// height from sub_09ce590 when settings +0x32 is set) is probed downwards; the height error is
// smoothed by a critically damped spring (velocity at +0x10, stiffness 20..1000 by the blend-in
// control) and applied, scaled by the control, through the collision.
Locator Unk_14bda88::sub_053ce90(Character* pPlayer, Locator locWs, Locator desired)
{
    const float control = sub_051ed50(pPlayer);
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    float height = UNK_VCALL(float, pColl, 0x78, int)(pColl, 0);
    const float scale = pPlayer->vf_1a0();
    if (g_15f70f9) {
        sub_0c84610(2);
        sub_0c84640("Blend in collision amount: %f\n", (double)control);
    }
    __m128 target = desired.m_pos.m;
    const Unk_PlayerMoveSettings* s = sub_04a0890(pPlayer);
    Unk_AnimStateLayer* pLayer = sub_09fad80(sub_07dcc00(pPlayer));
    Unk_AnimStateInstance* pInst = (Unk_AnimStateInstance*)sub_09fbd30(pLayer);
    if (pInst->GetSnapshot()->m_flags & 8) {
        const float phase = s->m_14;
        const U32 skel = UNK_VCALL(U32, pPlayer, 0x2c0, int)(pPlayer, 0);
        const Unk_9f99e0_Entry* pAnim = (const Unk_9f99e0_Entry*)sub_09b6a30(pInst);
        Locator ap = ((BoundFrame&)pInst->sub_09e2d40()).GetLocatorWs();
        Locator out;
        if (sub_09dc800(skel, pAnim, &ap, 0xeb87513f, &out, pInst->m_12c & 1, phase))
            target = out.m_pos.m;
    }
    height = scale * height;
    if (s->m_32) {
        Locator out;
        if (sub_09ce590(pLayer, &out))
            target = _mm_blend_ps(target, out.m_pos.m, 2);
    }

    Unk_GroundMoveProbeOut out;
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
    Unk_Vec4 start(_mm_add_ps(_mm_setr_ps(0.0f, height + height, 0.0f, height + height), target));
    Unk_Vec4 dir(_mm_setr_ps(0.0f, height * -2.0f, 0.0f, height * -2.0f));
    float frac = _SimpleProbe(&start, &dir, &out, &filter, height, false, 0, 0.0f);
    frac = frac < 0.0f ? 1.0f : frac;
    const float off = (0.5f - frac) * height;
    __m128 offset = _mm_setr_ps(0.0f, off + off, 0.0f, off + off);
    if (frac == 0.0f)
        offset = _mm_setzero_ps();
    if (g_15f70f9) {
        sub_0c84610(2);
        sub_0c84640("delta pre: %f\n", (double)_mm_cvtss_f32(_mm_movehdup_ps(offset)));
        sub_0c84610(2);
        sub_0c84640("Control: %f\n", (double)control);
    }

    float t = control * 4.0f;
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    const float omega = (1.0f - t) * 20.0f + t * 1000.0f;
    const float dt = GetProcessDeltaTime();
    const float x = omega * dt;
    const float e = 1.0f / (x + 1.0f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    const __m128 vel = m_spring.m;
    const __m128 temp = _mm_mul_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(omega), offset), vel), _mm_set1_ps(dt));
    m_spring = _mm_mul_ps(_mm_sub_ps(vel, _mm_mul_ps(_mm_set1_ps(omega), temp)), _mm_set1_ps(e));
    const __m128 smoothed = _mm_add_ps(_mm_mul_ps(_mm_add_ps(offset, temp), _mm_set1_ps(e)), _mm_setzero_ps());
    const __m128 delta = _mm_sub_ps(offset, smoothed);
    if (g_15f70f9) {
        sub_0c84610(2);
        sub_0c84640("delta post: %f\n", (double)_mm_cvtss_f32(_mm_movehdup_ps(delta)));
    }

    UNK_AT(U8, pPlayer, 0x226c) = 1;
    SetVelocityFromDelta(pColl, Unk_Vec4(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(control), delta),
                                                    _mm_sub_ps(desired.m_pos.m, locWs.m_pos.m))));
    sub_07f7130(pColl);
    if (g_15f70f9) {
        // A world locator is read here and not used (debug drawing compiled out [I]). [V 0x53d37b]
        Locator unusedLoc = pPlayer->m_boundFrame.GetLocatorWs();
        (void)unusedLoc;
    }
    pPlayer->sub_07cded0(desired.m_rot);
    return pPlayer->m_boundFrame.GetLocatorWs();
}

// @func 0x0053d3d0
// "Non ground move": the move with gravity on the fall speed while airborne; then either a snap
// back to the start (on the ground before, and the probe or the ground check failing after) or
// a blend of the world locator towards the target by sub_0534f90.
Locator Unk_14bda88::sub_053d3d0(Character* pPlayer, Locator locWs, Locator desired)
{
    const bool probe = sub_04a0890(pPlayer)->m_34 != 0;
    Unk_14ba1a0 groundProbe;
    Unk_NdPlayerCollision* pColl = Unk_Collision(pPlayer);
    const bool wasOnGround = sub_07f9950(pColl);
    if (probe)
        groundProbe.sub_04b2380(desired.m_pos);
    SetVelocityFromDelta(pColl, Unk_Vec4(_mm_sub_ps(desired.m_pos.m, locWs.m_pos.m)));
    if (!sub_07f9950(pColl)) {
        m_fallSpeed = GetProcessDeltaTime() * -10.0f + m_fallSpeed;
        const float fall = m_fallSpeed;
        SetVelocity(pColl, Unk_Vec4(_mm_add_ps(_mm_setr_ps(0.0f, fall, 0.0f, fall), UNK_AT(__m128, pPlayer, 0x1e90))));
    }
    sub_07f8990(pColl);

    bool snap = false;
    if (probe) {
        const bool hit = groundProbe.Unk_14ba1a0::sub_04b25e0(false);
        if (wasOnGround) {
            const bool onGround = sub_07f9950(pColl);
            snap = !(hit & onGround);
        }
    }
    if (snap) {
        const __m128 start = locWs.m_pos.m;
        const Locator cur = pPlayer->m_boundFrame.GetLocatorWs();
        sub_07f75e0(pColl, Unk_Vec4(_mm_sub_ps(start, cur.m_pos.m)), Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)));
        UNK_AT(U8, pPlayer, 0x226c) = 1;
    } else {
        const float g = sub_0534f90(pPlayer);
        const Locator cur = pPlayer->m_boundFrame.GetLocatorWs();
        const __m128 t = _mm_set1_ps(g);
        Locator l;
        l.m_pos = _mm_add_ps(cur.m_pos.m, _mm_mul_ps(t, _mm_sub_ps(desired.m_pos.m, cur.m_pos.m)));
        l.m_rot = sub_0cd19b0(cur.m_rot, desired.m_rot, Unk_Vec4(t));
        pPlayer->sub_07cdd90(l);
    }
    pPlayer->sub_07cded0(desired.m_rot);
    return pPlayer->m_boundFrame.GetLocatorWs();
}

// @func 0x0053d6b0
// Instance visitor (sub_09fe530): moves each instance flagged 8 in its snapshot (and not in
// sub_0492bb0's state set) from the old player frame to the new one; for the layer's current
// instance with settings +0x31 only its height follows.  Always true.
bool sub_053d6b0(Unk_AnimStateInstance* pInst, Unk_AnimStateLayer* pLayer, void* pCtx)
{
    (void)pLayer;
    const Unk_53d6b0Ctx* ctx = (const Unk_53d6b0Ctx*)pCtx;
    if (!(pInst->GetSnapshot()->m_flags & 8))
        return true;
    if (sub_0492bb0(pInst->GetSnapshot()->m_08))
        return true;
    const Locator frame = ((BoundFrame&)pInst->sub_09e2d40()).GetLocatorWs();
    const __m128 localPos = UnkQ_InvRotate(ctx->m_oldRot.m, _mm_sub_ps(frame.m_pos.m, ctx->m_oldPos.m));
    const __m128 localRot = UnkQ_Mul(UnkQ_Conj(ctx->m_oldRot.m), frame.m_rot.m);
    Locator l;
    l.m_pos = _mm_add_ps(UnkQ_Rotate(ctx->m_newRot.m, localPos), ctx->m_newPos.m);
    const __m128 q = UnkQ_Mul(ctx->m_newRot.m, localRot);
    l.m_rot = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
    BoundFrame bf(pInst->sub_09e2d40());
    if (ctx->m_pCurrent == pInst && sub_05395f0(pInst)->m_31) {
        const Locator cur = bf.GetLocatorWs();
        bf.sub_0a7c000(Unk_Vec4(_mm_blend_ps(cur.m_pos.m, l.m_pos.m, 2)));
    } else {
        bf.SetLocatorWs(l);
    }
    pInst->sub_09e2cc0(bf);
    return true;
}

// @func 0x0053d980
// Default align target: slot +0x70 of the player's +0x1190 object.
Unk_AlignTarget Unk_14bdb10::vf_00(Character* pPlayer)
{
    void* p = UNK_AT(void*, pPlayer, 0x1190);
    return UNK_VCALL(Unk_AlignTarget, p, 0x70)(p);
}

// @func 0x0053d9a0
void Unk_14bdb10::vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    (void)delta;
    (void)lo;
    (void)hi;
}

// @func 0x0053bb00
Locator sub_053bb00(Unk_14bda88* pComp, Character* pPlayer, Locator loc, Locator delta, Unk_AlignTarget target)
{
    Locator anim;
    anim.m_pos = _mm_add_ps(loc.m_pos.m, delta.m_pos.m);
    anim.m_rot = Unk_QuatMulUnlessIdentity(loc.m_rot.m, delta.m_rot.m);
    const __m128 zero = _mm_setzero_ps();
    __m128 travel = _mm_blend_ps(_mm_sub_ps(anim.m_pos.m, loc.m_pos.m), zero, 0xa);
    Unk_Vec4 facing = UnkV_NormalizeOr(travel, UnkV_Dot3(travel, travel), zero);

    // A tagged animation may supply its own end point. The fallback channel is local.
    auto* inst = sub_09fbd50(sub_09fad80(sub_07dcc00(pPlayer)));
    if (inst->GetSnapshot()->m_flags & 8) {
        U32 skel = UNK_VCALL(U32, pPlayer, 0x2c0, int)(pPlayer, 0);
        auto* entry = inst->sub_09b6a30();
        Locator base = ((BoundFrame&)inst->sub_09e2d40()).GetLocatorWs();
        Locator end;
        bool found = sub_09dc800(skel, entry, &base, 0xeb87513f, &end, inst->m_12c & 1, 1.0f);
        if (!found) {
            skel = UNK_VCALL(U32, pPlayer, 0x2c0, int)(pPlayer, 0);
            Locator local;
            found = sub_09dc5f0(skel, inst->sub_09b6a30(), 0x76655cc5, &local, inst->m_12c & 1, false, 0, 1.0f);
            if (found) {
                base = ((BoundFrame&)inst->sub_09e2d40()).GetLocatorWs();
                end.m_pos = _mm_add_ps(UnkQ_Rotate(base.m_rot.m, local.m_pos.m), base.m_pos.m);
                end.m_rot = UnkQ_Mul(base.m_rot.m, local.m_rot.m);
            }
        }
        if (found) {
            travel = _mm_blend_ps(_mm_sub_ps(end.m_pos.m, loc.m_pos.m), zero, 0xa);
            facing = UnkV_NormalizeOr(travel, UnkV_Dot3(travel, travel), zero);
        }
    }

    __m128 velocity = _mm_blend_ps(target.m_24 ? zero : target.m_vel.m, zero, 0xa);
    __m128 lengthSq = UnkV_Dot3(facing.m, facing.m);
    __m128 fallback = UnkV_NormalizeOr(facing.m, lengthSq, zero);
    Unk_Vec4 desired = UnkV_NormalizeOr(velocity, UnkV_Dot3(velocity, velocity), fallback);
    float blend = sub_051ed50(pPlayer);
    if (!(_mm_cvtss_f32(UnkV_SafeSqrt(lengthSq)) > 0.0f))
        return anim;

    const Unk_Vec4 identity(_mm_setr_ps(0, 0, 0, 1));
    Unk_Vec4 arc = identity;
    if (!target.m_24) {
        Unk_Vec4 turned = sub_053c910(pComp, facing, desired, target.m_20);
        arc = Unk_ShortestArc(facing.m, turned.m);
    }
    arc = sub_0cd19b0(identity, arc, Unk_Vec4(_mm_set1_ps(blend)));
    if (_mm_cvtss_f32(UnkV_Dot3(desired.m, facing.m)) < 0)
        arc = identity;

    // Apply the original local animation step in the corrected frame.
    __m128 rot = UnkQ_Mul(loc.m_rot.m, arc.m);
    __m128 move = UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(anim.m_pos.m, loc.m_pos.m));
    __m128 turn = UnkQ_Mul(UnkQ_Conj(loc.m_rot.m), anim.m_rot.m);
    anim.m_pos = _mm_add_ps(loc.m_pos.m, UnkQ_Rotate(rot, move));
    anim.m_rot = UnkQ_Mul(rot, turn);
    return anim;
}

// @func 0x0053c490
Locator ComputeDesiredAlignProceduralFaceAnimTrans(Unk_14bda88* pComp, Character* pPlayer, Locator loc, Locator delta, Unk_AlignTarget target)
{
    (void)pPlayer;
    Locator anim;
    anim.m_pos = _mm_add_ps(loc.m_pos.m, delta.m_pos.m);
    anim.m_rot = Unk_QuatMulUnlessIdentity(loc.m_rot.m, delta.m_rot.m);
    __m128 f = _mm_blend_ps(Unk_QuatLocalZ(loc.m_rot.m), _mm_setzero_ps(), 0xa);
    f = _mm_mul_ps(f, UnkV_RsqrtNR(UnkV_Dot3(f, f)));
    const Unk_Vec4 currentFacing(f);
    RECON_ASSERT(IsFinite3(currentFacing.m), "IsFinite(currentFacing)", GROUND_MOVE_STRAFE_FILE,
                 "ComputeDesiredAlignProceduralFaceAnimTrans", 0x1a8);
    Unk_Vec4 desired = sub_053c910(pComp, currentFacing, target.m_dir, target.m_20);
    __m128 forward = _mm_blend_ps(Unk_QuatLocalZ(anim.m_rot.m), _mm_setzero_ps(), 0xa);
    forward = _mm_mul_ps(forward, UnkV_RsqrtNR(UnkV_Dot3(forward, forward)));
    anim.m_rot = UnkQ_Mul(anim.m_rot.m, Unk_ShortestArc(forward, desired.m));
    return anim;
}
