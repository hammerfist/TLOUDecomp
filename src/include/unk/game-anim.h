// Provisional declarations for the game's anim code (t1ps4/src/game/anim/: gesture-*.cpp,
// plugins/*.plugin.cpp).  First user: gesture-util.cpp (TU 324).
// NOT an original header.  Owner: o55-ganim-1.  Other agents may append; keep edits small.
// Evidence tags: [V] offset/role read from the machine code (address given), [N] name from image
// text, [I] inferred.
#ifndef UNK_GAME_ANIM_H
#define UNK_GAME_ANIM_H

#include <stddef.h>
#include <stdint.h>

#include "unk/bound-frame.h"   // Locator, Unk_Vec4
#include "unk/process.h"       // Process, U8, U32
#include "unk/anim-layer.h"    // Unk_AnimTrack, Unk_AnimSnapshotNode(Blend), Unk_AnimStateSnapshot

class NdGameObject;

// ---------------------------------------------------------------------------
// gesture-util.cpp (TU 324)
// ---------------------------------------------------------------------------

// DC gesture definition: DC symbol type 0xaadf2adc [V 0x27fb20, 0x27f9b0], looked up in the
// modules 0xec7867e6 then 0x39dfbeaf (sub_027ec80).  0x7c bytes [V copy 0x27ec20].
// m_kind 3 / 5 / 9 selects how many entries are used [V 0x27eda0]; a 9-entry gesture is matched
// against a 3x3 grid of animation ids [V 0x27f9b0].  Names [I].
struct Unk_GestureEntry
{
    U32   m_animA;   // +0x00 [V 0x27f9b0] animation id compared with the grid
    U32   m_animB;   // +0x04 [V 0x27f9b0] second animation id compared with the grid
    float m_angle;   // +0x08 [V 0x27eda0] angle limit read for entries 0, 2 and 4
};
struct Unk_GestureDef
{
    U32              m_kind;          // +0x00 [V] 3, 5 or 9
    Unk_GestureEntry m_entries[9];    // +0x04 [V]
    float            m_70;            // +0x70 [V 0x27edcb] second limit pair (kind 9)
    float            m_74;            // +0x74 (copied only)
    float            m_78;            // +0x78 [V 0x27edd7]
};

// Two angle-limit pairs returned in xmm0 / xmm1 by GetGestureAngleLimits [N assert function].
struct Unk_GestureAngleLimits
{
    float m_00;   // entry 0 angle
    float m_04;   // entry 2 (kind 3, 9) or entry 4 (kind 5) angle
    float m_08;   // -90 (kind 3, 5) or m_70 (kind 9)
    float m_0c;   // 90 (kind 3, 5) or m_78 (kind 9)
};

// Object that holds a gesture definition copy at +0x08 (sub_027ec20 assigns it).  Type of
// +0x00 UNRESOLVED (never written by the assignment).
struct Unk_GestureDefHolder
{
    U64            m_00;    // +0x00 not touched by sub_027ec20
    Unk_GestureDef m_def;   // +0x08 [V 0x27ec20]

    Unk_GestureDefHolder& operator=(const Unk_GestureDef& def);   // 0x27ec20
};

// Two floats with a user-written assignment that copies them one by one [V 0x27ec70].
struct Unk_GestureVec2
{
    float m_x;
    float m_y;

    Unk_GestureVec2& operator=(const Unk_GestureVec2& o);   // 0x27ec70
};

// Animation track with one more word (0x28 bytes) [V 0x27ecc0].
struct Unk_GestureAnimTrack
{
    Unk_AnimTrack m_track;   // +0x00
    U32           m_20;      // +0x20 [V] track id d unless it is 0x63d128db, else 0
    U32           pad_24;

    // INFERRED: the inline constructor clears the track a second time [V 0x27ecf4, 0x27ecfc].
    Unk_GestureAnimTrack()
    {
        m_track.Clear();
        m_20 = 0;
    }
};

// The record whose +0x80 id selects the gesture's reference joint / target [V 0x27f190, 0x27f2c0,
// 0x27ee60].  Only +0x80 is read in TU 324.  Type UNRESOLVED.
struct Unk_GestureTargetInfo
{
    U8  pad_00[0x80];
    U32 m_80;   // +0x80 [V] 0xa399fa92, 0xe83a8507 or 0x6cc50261
};

// Aim record read by sub_027ee60 (r8).  Type UNRESOLVED.
struct Unk_GestureAim
{
    U8       pad_00[0x50];
    bool     m_50;    // +0x50 [V 0x27eecf] use m_70
    U8       pad_51[0x1f];
    Unk_Vec4 m_70;    // +0x70 [V 0x27ef9f] rotation quaternion
};

// Locator of a joint and whether it was found (bool after the locator) [V 0x27f190].
struct Unk_GestureJointLoc
{
    Locator m_loc;     // +0x00 [V] pos = joint translation, rot = joint rotation
    bool    m_valid;   // +0x20 [V]
};
// Same with the flag first [V 0x27f220].
struct Unk_GestureOptLocator
{
    bool    m_valid;   // +0x00 [V]
    U8      pad_01[0xf];
    Locator m_loc;     // +0x10 [V]
};
// Direction and whether it is valid [V 0x27ee60].
struct Unk_GestureOptDir
{
    bool     m_valid;  // +0x00 [V]
    U8       pad_01[0xf];
    Unk_Vec4 m_dir;    // +0x10 [V]

    Unk_GestureOptDir() : m_valid(false) {}   // [V guarded static 0x27eea1]
};

// Query of sub_027f6f0: the snapshot node to start from.  16 bytes cleared by the caller
// [V 0x27eb94]; only +0x00 is read.
struct Unk_GestureQuery
{
    Unk_AnimSnapshotNode* m_pNode;   // +0x00 [V]
    U64                   m_08;      // +0x08 zero, never read in TU 324
};

// Result of sub_027f8a0, returned in rax:rdx [V 0x27f98c].
struct Unk_GestureBlendHit
{
    Unk_AnimSnapshotNode* m_pNode;    // +0x00 [V] node whose blend flag 0x80 is set, or NULL
    U32                   m_animId;   // +0x08 [V] +0x2c of the sibling's anim node, or 0
    float                 m_blend;    // +0x0c [V] parent blend node m_blend (+0x48), or 0
};

extern bool g_151a210;   // [V] byte, 1 at load; registered as a 1-byte setting by sub_027eb30;
                         // read by $script::allow-idle-gestures? (TU 326) [I idle gestures allowed]

void  sub_027eb30();   // 0x27eb30 init (GameInitInternal) [I]
void  sub_027ebe0();   // 0x27ebe0 shutdown, empty (GameCloseInternal) [I]
void  sub_027eb80(Unk_AnimSnapshotNode* pNode, Unk_AnimStateSnapshot* pSnap, char* pBuf, U32 size);   // 0x27eb80 debug name callback
void  sub_027f9b0(void* pCtx, U32 nameId, U32 typeId, U64 value);   // 0x27f9b0 symbol-walk callback (Unk_ScriptSymbolFn)
bool  sub_027ebf0();   // 0x27ebf0 gesture DC symbols changed since sub_027ec00 [I]
void  sub_027ec00();   // 0x27ec00 clear that flag
void  sub_027ec10();   // 0x27ec10 set that flag
const Unk_GestureDef*  sub_027ec80(U32 gestureId);                                       // 0x27ec80
Unk_GestureAnimTrack   sub_027ecc0(const Unk_AnimTrack& cur, void* pAnimControl);        // 0x27ecc0
Unk_GestureAngleLimits GetGestureAngleLimits(const Unk_GestureDef* pDef);                // 0x27eda0 [N]
Unk_GestureOptDir      sub_027ee60(const Unk_GestureTargetInfo* pInfo, Process* pObj,
                                   const Locator* pLoc, const Unk_GestureAim* pAim);    // 0x27ee60
Unk_GestureJointLoc    sub_027f190(const Unk_GestureTargetInfo* pInfo,
                                   const Unk_AnimStateInstance* pInst);                  // 0x27f190
Unk_GestureOptLocator  sub_027f220(const Unk_GestureTargetInfo* pInfo,
                                   const Unk_AnimStateLayer* pLayer);                    // 0x27f220
Unk_Vec4               sub_027f2c0(const Unk_GestureTargetInfo* pInfo, NdGameObject* pObj);   // 0x27f2c0
Unk_AnimSnapshotNode*  sub_027f5c0(Unk_AnimSnapshotNode* pNode, Unk_AnimStateSnapshot* pSnap);   // 0x27f5c0 child A
Unk_AnimSnapshotNode*  sub_027f5f0(Unk_AnimSnapshotNode* pNode, Unk_AnimStateSnapshot* pSnap);   // 0x27f5f0 child B
Unk_AnimSnapshotNode*  Deref(Unk_AnimSnapshotNode* pNode, I32 which, Unk_AnimStateSnapshot* pSnap);   // 0x27f620 [N]
U32                    sub_027f6f0(const Unk_GestureQuery* pQuery, Unk_AnimStateSnapshot* pSnap);   // 0x27f6f0
U32                    sub_027f820(const U32* pGrid);                                    // 0x27f820
Unk_GestureBlendHit    sub_027f870(Unk_AnimStateSnapshot* pSnap);                        // 0x27f870
Unk_GestureBlendHit    sub_027f8a0(Unk_AnimSnapshotNode* pNode, Unk_AnimStateSnapshot* pSnap,
                                   const void* pAnimNode, const Unk_AnimSnapshotNodeBlend* pParent);   // 0x27f8a0


// ---------------------------------------------------------------------------
// plugins/leg-ik-solver.plugin.cpp (TU 327), partial.
// ---------------------------------------------------------------------------
// Solver parameters (plugin data +0x120).  Only the members read by the reconstructed functions
// of TU 327; roles [I].
struct Unk_LegIkSolverParams
{
    U8       m_kind;          // +0x000 [V 0x2837a8] 1: solver vt_149b808; 2, 3: solver vt_149b7e0
    U8       pad_001[0xf];
    U8       m_10;            // +0x010 [V 0x283649] bit 0 required by vt_149b808's solve
    U8       pad_011[0x2f];
    U8       m_40;            // +0x040 [V 0x283653] bit 0 required too
    U8       pad_041[0x9f];
    Unk_Vec4 m_e0;            // +0x0e0 [V 0x2836c2] world point, left [I]
    Unk_Vec4 m_f0;            // +0x0f0 [V 0x2836d6] world point, right [I]
    U8       pad_100[4];
    int16_t  m_104;           // +0x104 [V 0x28148f] skeleton joint, leg 0
    U8       pad_106[8];
    int16_t  m_10e;           // +0x10e [V 0x2815b2] skeleton joint, leg 1
    U8       pad_110[4];
    bool     m_114;           // +0x114 [V 0x281dfc] (kind 3) m_118 is valid
    U8       pad_115[3];
    float    m_118;           // +0x118 [V 0x281e05]
};

// Plugin data block handed to the solver entry sub_0283790 (by TU 328's sub_02839b0).  [V]
struct Unk_LegIkPluginData
{
    U8                    m_flags;     // +0x000 [V 0x28379f] bit 3: solve
    U8                    pad_001[0x11f];
    Unk_LegIkSolverParams m_params;    // +0x120 [V]
    U8                    pad_23c[0x370 - 0x120 - sizeof(Unk_LegIkSolverParams)];
    U8                    m_out[0xa0]; // +0x370 [V 0x2837c5] solver output; TU 328 copies +0x370..+0x40f
                                       //        and clears the word at +0x3c0
};

// Solver entry: solve with the chain and transform when m_flags bit 3 is set.  The fourth
// argument (passed by sub_02839b0) is never read [V abi 0x283790].
void sub_0283790(Unk_JointChainBase* pChain, const Unk_Mat44* pXform, Unk_LegIkPluginData* pData,
                 void* pUnused);   // 0x283790

// ---- appended by opus-night for tu_0319.cpp / tu_0328.cpp ----
// Status returned by sret from the plugin job sub_02839b0 (only the word +0 is written, 0).  The
// user-provided copy makes it returned in memory as in the image [I].
struct Unk_PluginStatus
{
    uint32_t m_code;   // +0x00 [V 0x283a56]
    Unk_PluginStatus() {}
    Unk_PluginStatus(const Unk_PluginStatus& o) : m_code(o.m_code) {}
};
// Argument block of sub_02839b0 (built on the stack by sub_027cce0).
struct Unk_LegIkJobArgs
{
    Unk_LegIkPluginData* m_pData;    // +0x00 [V]
    Unk_JointChainBase*  m_pChain;   // +0x08 [V]
    const Unk_Mat44*     m_pXform;   // +0x10 [V]
    U8*                  m_pOut;     // +0x18 [V] receives the 0xa0 output bytes (m_pData->m_out)
};
// TU 328: run the leg-IK solver and copy its output; the second to fourth arguments are not read.
Unk_PluginStatus sub_02839b0(void* a, void* b, void* c, const Unk_LegIkJobArgs* pArgs);   // 0x2839b0

#endif // UNK_GAME_ANIM_H
