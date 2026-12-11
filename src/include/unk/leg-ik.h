// Provisional declarations for the leg IK area (shared/src/gamelib/gameplay/leg-ik/, TUs 984-989)
// and the 2D convex hull it uses (TU 998, path unknown).
// NOT an original header.  Owner: o55-gik-1.  Other agents may append; keep edits small.
// Evidence tags: [V] offset/role read from the machine code (address given), [N] name from image
// text, [I] inferred.
//
// globe-hand-ik.cpp and scripted-move-leg-ik.cpp (TUs 987/988) derive from ILegIk below.
#ifndef UNK_LEG_IK_H
#define UNK_LEG_IK_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"    // U8, U32
#include "unk/simd-vec.h"   // Unk_Vec4, Unk_Mat44
#include "unk/anim-layer.h" // Unk_JointChain, Unk_LegIkChain, Unk_ArmIkChain, Unk_LegIkRequest

// ---- 2D convex hull (TU 998, not reconstructed) -----------------------------------------------

// Point hull in the x/z plane.  At most 32 points (sub_0973b00 clamps the count to 0x20). [V]
// sub_0973ad0 / sub_0973ae0 clear the 16 bytes at +0x400.
struct Unk_IkHull
{
    U8       pad_000[0x200];
    Unk_Vec4 m_pts[32];      // +0x200 [V 0x967b60, 0x9668f0] hull points
    U32      m_400;          // +0x400 [V 0x973ad0 clear]
    U32      m_numPts;       // +0x404 [V 0x967b60, 0x9668f0]
    U8       pad_408[8];     // +0x408 [V 0x973ad0 clear]
};
void sub_0973ad0(Unk_IkHull* pHull);    // clear (+0x400, 16 bytes)
// Build the hull from `count` points; `pParam` is a vector the callers pass as (0.25, 0.25, 0.25,
// 0.25) [V 0x967b25].  Role of the vector UNRESOLVED.
void sub_0973b00(Unk_IkHull* pHull, const Unk_Vec4* pPts, U32 count, const Unk_Vec4* pParam);

// ---- ik-ground-model.cpp (TU 989) -------------------------------------------------------------

// Ground model of a leg IK solver: a world->local frame and a hull of ground points in the local
// x/z plane.  INFERRED name (Unk_ placeholder; the file is ik-ground-model.cpp).
struct Unk_IkGroundModel
{
    Unk_Mat44  m_worldToLocal;  // +0x000 [V 0x967620 forward transform; 0x966c20 stores an inverse]
    Unk_IkHull m_hull;          // +0x040 [V 0x967820]
    Unk_Vec4   m_plane450;      // +0x450 [V 0x9668f0] plane used when x <= m_474
    Unk_Vec4   m_plane460;      // +0x460 [V 0x9668f0] plane used when x >  m_474
    float      m_470;           // +0x470 [V 0x9668f0] x range low
    float      m_474;           // +0x474 [V 0x9668f0] x range high
    bool       m_valid;         // +0x478 [V 0x967810, 0x967820]
};

// Hit result: position and a valid flag (0x20 bytes, returned through sret). [V 0x9668f0]
struct Unk_IkGroundHit
{
    Unk_Vec4 m_pos;     // +0x00
    bool     m_hit;     // +0x10
};

Unk_IkGroundHit CastRayToHull(const Unk_IkGroundModel* pModel, const Unk_Vec4& start,
                              const Unk_Vec4& dir);                                    // 0x9668f0 [N]
Unk_IkGroundHit sub_0967620(const Unk_IkGroundModel* pModel, const Unk_Vec4& pos);    // 0x967620
bool            sub_0967810(const Unk_IkGroundModel* pModel);                         // 0x967810
void            sub_0967820(Unk_IkGroundModel* pModel);                               // 0x967820
void            sub_0967860(Unk_IkGroundModel* pModel, const Unk_Vec4& pos);          // 0x967860
Unk_Vec4        sub_0967b60(const Unk_IkGroundModel* pModel, const Unk_Vec4& pos);    // 0x967b60

// ---- joint chain and foot IK request -------------------------------------------------------
// The joint-chain classes (Unk_JointChain, Unk_LegIkChain, Unk_ArmIkChain; ndlib/anim/ik/
// joint-chain.cpp, TU 1133), the chain accessors sub_0a17480 / sub_0a186c0 / sub_0a195a0 and the
// foot IK request Unk_LegIkRequest / SolveLegIk (footik.cpp, TU 1105) are declared in
// unk/anim-layer.h (included above).  The former POD view of the chain here is gone: its +0x3d
// and +0x40 bytes are Unk_LegIkChain::m_joints[0] and m_joints[3].

// ---- leg-ik.cpp (TU 984): ILegIk base -------------------------------------------------------

// Object whose vtable slot +0x148 returns a float (ILegIk slot 9 multiplies m_blend by it).
// Class UNRESOLVED (NdGameObject's slot +0x148 is a void(char*) method, so not that one).
class Unk_LegIkScaleSource
{
public:
    virtual void vf_0(); virtual void vf_8(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40(); virtual void vf_48(); virtual void vf_50(); virtual void vf_58();
    virtual void vf_60(); virtual void vf_68(); virtual void vf_70(); virtual void vf_78();
    virtual void vf_80(); virtual void vf_88(); virtual void vf_90(); virtual void vf_98();
    virtual void vf_a0(); virtual void vf_a8(); virtual void vf_b0(); virtual void vf_b8();
    virtual void vf_c0(); virtual void vf_c8(); virtual void vf_d0(); virtual void vf_d8();
    virtual void vf_e0(); virtual void vf_e8(); virtual void vf_f0(); virtual void vf_f8();
    virtual void vf_100(); virtual void vf_108(); virtual void vf_110(); virtual void vf_118();
    virtual void vf_120(); virtual void vf_128(); virtual void vf_130(); virtual void vf_138();
    virtual void vf_140();
    virtual float vf_148();     // +0x148 [V 0x9600a8]
};

// Per-character leg IK state passed to the root adjustment (rdx of slots 12..14).  Only the
// offsets the Simple variant touches. [V 0x960a38..0x960b88]
struct Unk_LegIkState
{
    U8    pad_000[0xe64];
    float m_rootOffset;     // +0xe64 [V] filtered root height offset
    U8    pad_e68[0x1c];
    bool  m_e84;            // +0xe84 [V] initialised
    U8    pad_e85[3];
    float m_e88;            // +0xe88 [V] root y at init
    float m_e8c;            // +0xe8c [V] root y at init
    float m_e90;            // +0xe90 [V] 0 at init
    float m_e94;            // +0xe94 [V] 0 at init
    float m_rootVelocity;   // +0xe98 [V] spring velocity
};

// ILegIk (name: assert texts 'This variant of ILegIk::InitLegIk() ...' in the derived classes).
// Vtable vt_14e8f58 (address point 0x14e8f68), 20 slots; slot 5 is __cxa_pure_virtual.  Slots
// 6, 7, 8, 15, 16, 17 point to shared one-instruction functions in TUs 825/826 (not this TU).
class ILegIk
{
public:
    // Inline (empty): the derived destructors 0x9668d0 / 0x966570 are a bare ret.  Emitted with
    // the vtable in leg-ik.cpp.
    virtual ~ILegIk() {}                                                  // 0, 1 0x960fe0 / 0x960ff0
    virtual void InitLegIk(void* a, Unk_LegIkChain* pChains);             // 2  0x95ff60
    virtual void Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi);   // 3  0x95ff70
    virtual void vf_20();                                                 // 4  0x95ffb0
    // Slot 5, pure.  Arguments from the overrides: GlobeHandIk 0x9666c0 reads rsi (character),
    // ScriptedMoveLegIk 0x965ff0 reads rsi, rdx and ecx.  Types of the last two UNRESOLVED.
    virtual void vf_28(U8* pCharacter, void* pArg, bool flag) = 0;        // 5  pure
    virtual void vf_30();                                                 // 6  0x7f17c0 (empty)
    virtual void vf_38();                                                 // 7  0x7f17d0 (empty)
    virtual float vf_40();                                                // 8  0x7f19d0 (constant)
    virtual float vf_48(Unk_LegIkScaleSource* pSource);                   // 9  0x960090
    virtual void vf_50(Unk_LegIkRequest* pReq);                           // 10 0x9600c0
    virtual void vf_58();                                                 // 11 0x9600d0 (empty)
    virtual void AdjustRootPositionFromLegs(void* pObject, Unk_LegIkState* pState,
                                            const Unk_Vec4& leftLeg, const Unk_Vec4& rightLeg); // 12 0x9600e0
    virtual void AdjustRootPositionFromLegs_Simple(void* pObject, Unk_LegIkState* pState,
                                                   const Unk_Vec4& leftLeg, const Unk_Vec4& rightLeg); // 13 0x960920
    virtual void DoLegIk(void* pObject, Unk_LegIkState* pState,
                         const Unk_Vec4& leftLeg, const Unk_Vec4& rightLeg); // 14 0x960ba0
    // Slots 15 / 16 (signatures from the TU 826 overrides 0x7f18f0 / 0x7f1900, o55-glp-2): the
    // base returns its argument unchanged (bare ret) and writes nothing.
    virtual float vf_78(float def);                                       // 15 0x7f17f0 (returns def)
    virtual void vf_80(float* pLo, float* pHi);                           // 16 0x7f1800 (empty)
    virtual bool vf_88();                                                 // 17 0x7f1810 (returns 0)
    virtual Unk_IkGroundHit vf_90();                                      // 18 0x960fb0
    virtual void vf_98(Unk_IkGroundHit* pHits);                           // 19 0x960fc0

    void sub_095ffc0(float blend);      // 0x95ffc0 sets m_blend
    void sub_095ffd0(float rate);       // 0x95ffd0 m_blend toward 1
    void sub_0960030(float rate);       // 0x960030 m_blend toward 0

    Unk_LegIkChain* m_pLeft;    // +0x08 [V 0x95ff60, 0x960c97]
    Unk_LegIkChain* m_pRight;   // +0x10 [V 0x95ff68, 0x960e14] = m_pLeft + 1 (0x48 bytes)
    float           m_blend;    // +0x18 [V 0x95ffb0, 0x95ffd0] [I role]
};

extern float g_1520ab0;     // root spring stiffness [V 0x960a9c] [I role]

// ---- TUs 825, 826, 827 (paths unknown; src/unsorted/tu_0825.cpp .. tu_0827.cpp) ---------------
// Appended by o55-glp-2.  The three ILegIk solvers embedded in the leg IK controller (+0x10,
// +0xe0, +0xa0).  Unk_14e3990 (TU 827) is the base of the other two: its DoLegIk override
// 0x7f2df0 is slot 14 of all three vtables (and of ScriptedMoveLegIk vt_14e9140, whose slot 5
// 0x965ff0 calls 0x7f31f0 directly, so ScriptedMoveLegIk derives from it too [V]), and the
// members of TUs 825 / 826 start at its size 0x40.  Class names UNRESOLVED (placeholders by
// vtable).  The second argument of slot 5 (vf_28) and the pState of slots 12..14 are the
// controller (0x7f31f0 reads its raycaster +0xf10 and calls 0x7ef750 on it) [V].
class Unk_14e36d0;
class Character;
struct Unk_LegRaycaster;    // character-leg-raycaster.cpp (TU 796), file-local there

// character-leg-raycaster.cpp (TU 796): same prototypes as the definitions there.
const U8* sub_07bb780(Unk_LegRaycaster* self, U32 foot, float maxDist);   // ground hit record of a foot
bool      sub_07bc7e0(const Unk_LegRaycaster* self);

// TU 986 (not reconstructed): a plane (normal xyz, -distance w) under the character, built from
// its bound frame.  [V 0x965490] [I role]
Unk_Vec4 sub_0965490(Character* pCharacter);

extern float g_1520ab4;     // foot height spring stiffness [V 0x7f1abc] [I role]
extern float g_1520ab8;     // ground normal spring stiffness [V 0x7f2590] [I role]
extern bool  g_16e3271;     // apply the foot offsets below to the stored local feet [V 0x7f12c7] [I]
extern float g_16e3274[2];  // per-foot height offset [V 0x7f1f28, 0x7f1340] [I role]

// Five heights recorded by Unk_14e38e0's root adjustment (0x7f1910). [V]
struct Unk_LegIkHeights
{
    float m_00;     // +0x00 left ankle y (chain joint 3)
    float m_04;     // +0x04 right ankle y
    float m_08;     // +0x08 left goal y
    float m_0c;     // +0x0c right goal y
    float m_10;     // +0x10 root y (left chain joint 0)
};
// Returned by 0x7f18b0 (controller slot 30): the heights and a valid flag. [V 0x7f18b0]
struct Unk_LegIkHeightsResult
{
    Unk_LegIkHeights m_heights;     // +0x00
    bool             m_valid;       // +0x14

    Unk_LegIkHeightsResult() : m_valid(false) {}
};
// Returned in xmm0 / xmm1 by 0x7f1860. [V]
struct Unk_LegIkRange
{
    float m_0;
    float m_4;
    float m_8;
};
Unk_LegIkRange sub_07f1860(const Unk_LegIkHeights& h);     // 0x7f1860 (TU 826; callers in t1ps4)

// TU 827.  0x40 bytes. vtable vt_14e3990 (address point 0x14e39a0), 20 slots.
class Unk_14e3990 : public ILegIk
{
public:
    virtual void vf_20();                                                     // 4  0x7f19f0
    virtual void vf_28(U8* pCharacter, void* pArg, bool flag);                // 5  0x7f31f0
    virtual void DoLegIk(void* pObject, Unk_LegIkState* pState,
                         const Unk_Vec4& leftLeg, const Unk_Vec4& rightLeg);  // 14 0x7f2df0

    // The first argument of 0x7f1a00 / 0x7f1b70 / 0x7f2370 (and `this` of the first two) is
    // never read; the callers leave it unset (dead-argument elimination).  Type UNRESOLVED.
    void sub_07f1a00(void* pUnused, Unk_14e36d0* pCtrl, Unk_Vec4* pFoot, float y);
    void sub_07f1b70(void* pUnused, Unk_14e36d0* pCtrl, Unk_Vec4* pFoot, float y);
    Unk_Vec4 sub_07f1ce0(Character* pCharacter, Unk_14e36d0* pCtrl, Unk_Vec4 plane, U32 leg, float y,
                         Unk_Vec4 foot, bool* pHitFlag, int32_t unused);
    void sub_07f2370(void* pUnused, Unk_14e36d0* pCtrl, Unk_Vec4 normal, U32 leg,
                     const Unk_Vec4& ref, float t);
    Unk_Vec4 sub_07f2c90(const Unk_Vec4& a, const Unk_Vec4& b);

    bool     m_1c;      // +0x1c [V 0x7f33a1] left foot hit flag (0x7f1ce0 out)
    bool     m_1d;      // +0x1d [V 0x7f3469] right foot hit flag
    U8       pad_1e[2];
    Unk_Vec4 m_20;      // +0x20 [V 0x7f2c60] left ankle target axis
    Unk_Vec4 m_30;      // +0x30 [V 0x7f2a4e] right ankle target axis
};

// TU 825.  0x90 bytes (controller +0x10 .. +0xa0). vtable vt_14e3830 (address point 0x14e3840).
class Unk_14e3830 : public Unk_14e3990
{
public:
    virtual void vf_20();                                                     // 4  0x7f11a0
    virtual void vf_28(U8* pCharacter, void* pArg, bool flag);                // 5  0x7f11d0
    virtual float vf_40() { return -0.3f; }                                   // 8  0x7f17e0 (inline: emitted with the vtable)
    virtual float vf_48(Unk_LegIkScaleSource* pSource);                       // 9  0x7f11c0
    virtual void vf_58();                                                     // 11 0x7f1790

    Unk_Vec4 m_40;      // +0x40 [V 0x7f12a4] left ankle in the character's frame
    Unk_Vec4 m_50;      // +0x50 [V 0x7f1334] right ankle in the character's frame
    Unk_Vec4 m_60;      // +0x60 [V 0x7f16ee] left result in the character's frame
    Unk_Vec4 m_70;      // +0x70 [V 0x7f1737] right result in the character's frame
    bool     m_80;      // +0x80 [V 0x7f138f] m_40 / m_50 recorded
    bool     m_81;      // +0x81 [V 0x7f173e] m_60 / m_70 recorded
};

// TU 826.  0x60 bytes (controller +0xe0 .. +0x140). vtable vt_14e38e0 (address point 0x14e38f0).
class Unk_14e38e0 : public Unk_14e3990
{
public:
    virtual void vf_20();                                                     // 4  0x7f1820
    virtual float vf_48(Unk_LegIkScaleSource* pSource) { return m_blend; }    // 9  0x7f19e0 (inline)
    virtual void AdjustRootPositionFromLegs(void* pObject, Unk_LegIkState* pState,
                                            const Unk_Vec4& leftLeg, const Unk_Vec4& rightLeg); // 12 0x7f1910
    virtual float vf_78(float def);                                           // 15 0x7f18f0
    virtual void vf_80(float* pLo, float* pHi);                               // 16 0x7f1900

    void sub_07f1850(float value);                                           // controller slot 29
    Unk_LegIkHeightsResult sub_07f18b0(Character* pCharacter);               // controller slot 30 (argument unread)

    float            m_40;      // +0x40 [V 0x7f1850] value returned by slot 15 when m_44
    bool             m_44;      // +0x44 [V 0x7f1855]
    bool             m_45;      // +0x45 [V 0x7f192d] m_heights recorded
    U8               pad_46[2];
    Unk_LegIkHeights m_heights; // +0x48 [V 0x7f1937..0x7f1996]
};

// ---- character-leg-ik-controller.cpp (TU 824) ----------------------------------------------
// Appended by o55-glp-1.  The character's leg IK controller: owns one instance of each ILegIk
// variant, the two leg chains and two arm chains they solve, the leg raycaster, and selects the
// active solver (m_pCurrent).  Class name UNRESOLVED (placeholder by vtable vt_14e36d0, 42
// slots, all in TU 824).  0x1480 bytes (factory 0x7eef50).  Allocated by t1ps4 player code
// (0x49d6b0).  The ILegIk root adjustment's Unk_LegIkState (rdx of ILegIk slots 12..14, above)
// is a view of this object: its +0xe64..+0xe98 fields are the ones listed here.
//
// The embedded solver objects at +0x140.. are opaque byte ranges here: their classes are defined
// file-locally in their own TUs (ScriptedMoveLegIk, GlobeHandIk) or not reconstructed (TUs 983,
// 985); those of TUs 825-827 are declared above.  The constructor 0x7eef80 stores their vtables.
// [V 0x7eef86..0x7ef018]
class Character;
struct Unk_LegRaycaster;    // character-leg-raycaster.cpp (TU 796), file-local there

// Two 0x50-byte records at +0x13c0 (index * 0x50 [V 0x7f0ef0]).  Roles UNRESOLVED.
struct Unk_LegIkCtrlRec50
{
    Unk_Vec4 m_00;      // +0x00 [V 0x7ef0a8] 0 at construction
    Unk_Vec4 m_10;      // +0x10 [V 0x7ef0b0] (0, 0, 0, 1) at construction
    Unk_Vec4 m_20;      // +0x20 [V 0x7ef0b8] 0
    Unk_Vec4 m_30;      // +0x30 [V 0x7ef0c0] (0, 0, 0, 1)
    float    m_40;      // +0x40 [V 0x7ef0c8, 0x7ef5b6] 0
    float    m_44;      // +0x44 [V 0x7ef0d2] 0
    float    m_48;      // +0x48 [V 0x7ef0dc] 100.0
    bool     m_4c;      // +0x4c [V 0x7f0ef0] set when a joint index is valid [I]
};

class Unk_14e36d0
{
public:
    Unk_14e36d0();                                                  // 0x7eef80 (not reconstructed)
    virtual ~Unk_14e36d0();                                         // 0, 1  0x7f1080 / 0x7f1100 (not reconstructed)
    // Slot signatures of functions not reconstructed are from their register use; UNRESOLVED
    // where marked.
    virtual void sub_07ef1c0(Character* pCharacter, bool flag);     // 2  init chains and solvers [V rsi, dl -> +0x1310]
    virtual void sub_07ef3a0(ptrdiff_t delta, uintptr_t lo, uintptr_t hi);   // 3  relocate
    virtual void sub_07ef8f0(void* pArg);                           // 4  'Update' [N assert function]; rsi type UNRESOLVED
    virtual void sub_07ef510();                                     // 5  reset
    virtual void sub_07ef5e0();                                     // 6
    virtual void sub_07ef630();                                     // 7
    virtual void sub_07f0f60();                                     // 8
    virtual void sub_07effd0(int32_t mode, float time);             // 9  dispatch to slots 19, 10..13
    virtual void sub_07f0020(float time);                           // 10 mode 1 (solver +0x10)
    virtual void sub_07f0120(float time);                           // 11 mode 2 (solver +0xa0 or +0x1f0)
    virtual void sub_07f0220(float time);                           // 12 mode 3 (solver +0xe0)
    virtual void sub_07f0320(float time);                           // 13
    virtual void sub_07f0420(float time);                           // 14 mode 4
    virtual void sub_07f0520(float time);                           // 15 mode 4 (solver +0x1c0)
    virtual void sub_07ef1a0();                                     // 16
    virtual void sub_07f0630(float time);                           // 17
    virtual void sub_07f0f20(float time);                           // 18
    virtual void sub_07eff60(float time);                           // 19 mode 0
    virtual int32_t sub_07effa0();                                  // 20 m_mode
    virtual bool sub_07ef730();                                     // 21
    virtual void sub_07f0100();                                     // 22
    virtual void sub_07f0110();                                     // 23
    virtual void sub_07ef8b0();                                     // 24
    virtual bool sub_07ef8d0();                                     // 25
    virtual Unk_LegRaycaster* sub_07effb0();                        // 26
    virtual const Unk_LegRaycaster* sub_07effc0() const;            // 27 (same code as 26; const INFERRED)
    virtual float sub_07f0620();                                    // 28
    virtual void sub_07f05e0(float value);                          // 29 forwards to 0x7f1850 on +0xe0 (o55-glp-2)
    virtual Unk_LegIkHeightsResult sub_07f05f0();                   // 30 result of 0x7f18b0 (o55-glp-2)
    virtual int32_t sub_07f1180();                                  // 31
    virtual int32_t sub_07f1190();                                  // 32
    virtual void sub_07ef390(bool flag);                            // 33
    virtual void sub_07f0720(void* pArg);                           // 34 rsi type UNRESOLVED
    virtual void sub_07f0e80(StringId32 joint0, StringId32 joint1); // 35
    virtual void sub_07f0e70();                                     // 36
    virtual void sub_07f06c0();                                     // 37 empty
    virtual void sub_07f06b0();                                     // 38 empty
    virtual Unk_IkGroundHit sub_07f1010();                          // 39
    virtual void sub_07f1050(Unk_IkGroundHit* pHits);               // 40
    virtual float sub_07ef1b0();                                    // 41 (+0x148: the Unk_LegIkScaleSource slot) [V 0x9600a8]

    bool  sub_07ef710() const;
    void  sub_07ef740(bool b);
    void  sub_07ef750(bool b);      // callers in TUs 825, 827, 983
    void  sub_07ef760(bool b);      // callers in TUs 825, 827, 983
    bool  sub_07ef770() const;
    bool  sub_07ef780() const;
    bool  sub_07ef790(const Unk_Vec4& a, const Unk_Vec4& b);
    void  sub_07eff20(float time);
    void  sub_07f0670(float target, float time);
    void  sub_07f0d50();
    float sub_07f0dd0(const Unk_Vec4& a, const Unk_Vec4& b) const;
    void  sub_07f0ef0(uint32_t index, int32_t joint);

    Character*         m_pCharacter;     // +0x008 [N assert 'IsFinite(m_pCharacter->GetBoundFrame())']
    Unk_14e3830        m_ik010;          // +0x010 solver, vt_14e3830 (TU 825) [V 0x7eefb4]
    Unk_14e3990        m_ik0a0;          // +0x0a0 solver, vt_14e3990 (TU 827) [V 0x7eefbf]
    Unk_14e38e0        m_ik0e0;          // +0x0e0 solver, vt_14e38e0 (TU 826) [V 0x7eefd5]
    U8                 m_ik140[0x30];    // +0x140 solver, vt_14e8ea0 (scripted-leg-ik.cpp, TU 983) [V 0x7eeffb]
    U8                 m_ik170[0x50];    // +0x170 ScriptedMoveLegIk, vt_14e9140 [V 0x7ef011]
    U8                 m_ik1c0[0x30];    // +0x1c0 GlobeHandIk, vt_14e91f8 [V 0x7ef018]
    U8                 m_ik1f0[0xbc0];   // +0x1f0 solver of TU 985 (ctor 0x964be0, dtor 0x964c60); default
    ILegIk*            m_pCurrent;       // +0xdb0 [V] active solver, NULL until chosen
    bool               m_db8;            // +0xdb8 [V 0x7f0100] true at construction
    U8                 pad_db9[7];
    Unk_LegIkChain     m_legs[2];        // +0xdc0, +0xe08 [V 0x7ef024]
    bool               m_e50;            // +0xe50 [V]
    U8                 pad_e51[3];
    float              m_e54;            // +0xe54 [V 0x7eff34] rate: 1 / time, 100 for time 0
    bool               m_e58;            // +0xe58 [V]
    bool               m_e59;            // +0xe59 [V]
    bool               m_e5a;            // +0xe5a [V]
    U8                 pad_e5b;
    float              m_e5c;            // +0xe5c [V 0x7ef534] 0 on reset [I type]
    float              m_e60;            // +0xe60 [V 0x7f0620]
    float              m_rootOffset;     // +0xe64 (Unk_LegIkState::m_rootOffset)
    float              m_e68;            // +0xe68 [V 0x7ef1b0] 1 on reset
    int32_t            m_e6c;            // +0xe6c [V 0x7ef911] incremented by Update
    bool               m_e70;            // +0xe70 [V 0x7ef526]
    bool               m_e71;            // +0xe71 [V 0x7ef52d]
    U8                 pad_e72[2];
    float              m_e74;            // +0xe74 [V 0x7ef58d] 0 on reset [I type]
    float              m_e78;            // +0xe78 [V 0x7ef597] 0 on reset [I type]
    float              m_e7c;            // +0xe7c [V 0x7ef047] [I type]
    float              m_e80;            // +0xe80 [V 0x7ef051] [I type]
    bool               m_e84;            // +0xe84 (Unk_LegIkState::m_e84)
    U8                 pad_e85[3];
    float              m_e88;            // +0xe88 (Unk_LegIkState)
    float              m_e8c;            // +0xe8c (Unk_LegIkState)
    float              m_e90;            // +0xe90 (Unk_LegIkState)
    float              m_e94;            // +0xe94 (Unk_LegIkState)
    float              m_rootVelocity;   // +0xe98 (Unk_LegIkState)
    bool               m_e9c;            // +0xe9c [V 0x7ef54f]
    U8                 pad_e9d[3];
    Unk_Vec4           m_ea0;            // +0xea0 [V 0x7ef556] (0, 1, 0, 0) on reset
    Unk_Vec4           m_eb0;            // +0xeb0 [V 0x7ef55e] (0, 1, 0, 0) on reset
    Unk_Vec4           m_ec0;            // +0xec0 [V 0x7ef566] 0 on reset
    bool               m_ed0;            // +0xed0 [V 0x7ef56e] false on reset
    U8                 pad_ed1[15];
    Unk_Vec4           m_ee0;            // +0xee0 [V 0x7ef575] (0, 1, 0, 0) on reset
    Unk_Vec4           m_ef0;            // +0xef0 [V 0x7ef57d] (0, 1, 0, 0) on reset
    Unk_Vec4           m_f00;            // +0xf00 [V 0x7ef585] 0 on reset
    U8                 m_raycaster[0x400];   // +0xf10 Unk_LegRaycaster (ctor 0x7bb040, SetCharacter 0x7bb350)
    bool               m_1310;           // +0x1310 [V 0x7ef390]
    bool               m_1311;           // +0x1311 [V 0x7ef1a0] true at construction
    U8                 pad_1312[2];
    int32_t            m_mode;           // +0x1314 [V] 0..4, set by slots 10..15, 19 [I name]
    Unk_ArmIkChain     m_arms[2];        // +0x1318, +0x1368 [V 0x7ef084]
    U8                 pad_13b8[8];
    Unk_LegIkCtrlRec50 m_13c0[2];        // +0x13c0, +0x1410 [V 0x7ef0a8]
    float              m_1460;           // +0x1460 [V 0x7f0d50] moves toward m_1464
    float              m_1464;           // +0x1464 [V] target
    float              m_1468;           // +0x1468 [V] rate: 1 / time, 100 for time 0
    int32_t            m_146c;           // +0x146c [V 0x7f1180]
    int32_t            m_1470;           // +0x1470 [V 0x7f1190]
};
Unk_14e36d0* sub_07eef50();             // 0x7eef50 factory (new + constructor)
float        sub_07f06d0(float x);      // 0x7f06d0 (no caller in the image)

#endif // UNK_LEG_IK_H
