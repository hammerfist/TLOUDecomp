// Provisional declarations for the leg IK area (shared/src/gamelib/gameplay/leg-ik/, TUs 984-989)
// and the 2D convex hull it uses (TU 998, path unknown).
// NOT an original header.  Owner: o55-gik-1.  Other agents may append; keep edits small.
// Evidence tags: [V] offset/role read from the machine code (address given), [N] name from image
// text, [I] inferred.
//
// Note: globe-hand-ik.cpp and scripted-move-leg-ik.cpp (TUs 987/988, opus55-nav-1) still carry
// file-local views of the ILegIk base (Unk_LegIkBase); they predate this header.
#ifndef UNK_LEG_IK_H
#define UNK_LEG_IK_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"    // U8, U32
#include "unk/simd-vec.h"   // Unk_Vec4, Unk_Mat44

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

// ---- joint chain (ndlib/anim/ik/joint-chain.cpp, TU 1133, not reconstructed) ------------------

// Joint chain: vtable at +0; the joint array is reached through +0x28 (+0x08 of that, 0x20-byte
// joints {pos, rot}) [V 0xa17480].  Bytes +0x3d / +0x40 are joint indices [V 0x9609e4, 0x9609f5].
// Same view as globe-hand-ik.cpp's file-local one.
struct Unk_JointChain
{
    U8     pad_00[0x3d];
    int8_t m_3d;            // +0x3d [V 0x9609e4] joint index (root side) [I role]
    U8     pad_3e[2];
    int8_t m_endJoint;      // +0x40 [V 0x960cbf] end (ankle) joint index
};
// Joint `joint` as two vectors: [0] position, [1] rotation (world space) [V 0x960cc8 reads +0x10].
const Unk_Vec4* sub_0a17480(Unk_JointChain* pChain, int joint);
// Sets the rotation of `joint` (normalised product with `rot`) and refreshes; returns through sret
// (16 bytes).  INFERRED role.
Unk_Vec4 sub_0a186c0(Unk_JointChain* pChain, int joint, const Unk_Vec4& rot, bool flag);
// Moves the chain by `offset`.  INFERRED role.
void sub_0a195a0(Unk_JointChain* pChain, const Unk_Vec4& offset, bool flag);

// ---- foot IK solve request (ndlib/anim/footik.cpp, TU 1105, not reconstructed) ---------------

// 0x60 bytes; sub_09efc60 zeroes it and sets +0x50 to (0, pi, -pi, pi). [V 0x9efc60]
struct Unk_LegIkRequest
{
    Unk_JointChain* m_pChain;   // +0x00 [V 0x960ca1]
    U8              pad_08[8];
    Unk_Vec4        m_target;   // +0x10 [V 0x960cad] goal position
    U8              pad_20[0x30];
    Unk_Vec4        m_50;       // +0x50 [V 0x9600c8, 0x9efc7a] (0, pi, -pi, pi) [I angle limits]
};
void sub_09efc60(Unk_LegIkRequest* pReq);   // constructor
void SolveLegIk(Unk_LegIkRequest* pReq);    // 0x9efc80 [N]; return value unused here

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
    virtual ~ILegIk();                                                    // 0, 1 0x960fe0 / 0x960ff0
    virtual void InitLegIk(void* a, Unk_JointChain* pChains);             // 2  0x95ff60
    virtual void Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi);   // 3  0x95ff70
    virtual void vf_20();                                                 // 4  0x95ffb0
    virtual void vf_28() = 0;                                             // 5  pure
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
    virtual void vf_78();                                                 // 15 0x7f17f0 (empty)
    virtual void vf_80();                                                 // 16 0x7f1800 (empty)
    virtual bool vf_88();                                                 // 17 0x7f1810 (returns 0)
    virtual Unk_IkGroundHit vf_90();                                      // 18 0x960fb0
    virtual void vf_98(Unk_IkGroundHit* pHits);                           // 19 0x960fc0

    void sub_095ffc0(float blend);      // 0x95ffc0 sets m_blend
    void sub_095ffd0(float rate);       // 0x95ffd0 m_blend toward 1
    void sub_0960030(float rate);       // 0x960030 m_blend toward 0

    Unk_JointChain* m_pLeft;    // +0x08 [V 0x95ff60, 0x960c97]
    Unk_JointChain* m_pRight;   // +0x10 [V 0x95ff68, 0x960e14] = m_pLeft + 0x48 bytes
    float           m_blend;    // +0x18 [V 0x95ffb0, 0x95ffd0] [I role]
};

extern float g_1520ab0;     // root spring stiffness [V 0x960a9c] [I role]

#endif // UNK_LEG_IK_H
