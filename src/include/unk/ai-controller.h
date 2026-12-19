// AI animation-action controllers (t1ps4/src/game/ai/controller, TUs 181-202, and their gamelib
// base shared/src/gamelib/gameplay/ai/controller/animaction-controller.cpp TU 881).
// NOT an original header.  Owner: o55-gctl-1 (first author, for
// traversal-controller-jump-vault.cpp TU 194).  Others may append; do not reorder existing
// declarations.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
#ifndef UNK_AI_CONTROLLER_H
#define UNK_AI_CONTROLLER_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"       // Process, U8..I64, StringId32
#include "unk/bound-frame.h"   // BoundFrame, Locator
#include "unk/anim-layer.h"    // AnimAction, Unk_AnimActionEx, Unk_9f99e0_Entry
#include "unk/game-object.h"   // NdLocatableObject
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "unk/nav.h"              // Unk_NavMeshHandle (traversal controller +0x220; o55-gctl-5)

class TraversalActionPack;     // unk/nav.h
struct Unk_NavMesh;            // unk/nav.h
struct Unk_NavControl;         // unk/nav.h

// ---------------------------------------------------------------------------
// animaction-controller.cpp (TU 881).  The common base of every NPC controller, 18 slots
// (o55-gctl-4, from vt_14e54a8 = TU 881's own vtable, slot 0 at 0x14e54a8): slots 0..7 are
// TU 881's out-of-line functions; slots 8 (+0x40) and 12 (+0x60) are __cxa_pure_virtual
// (import zr094EQ39Ww at 0x14e54e8 / 0x14e5508); slots 9..11 and 13..17 are inline default
// bodies, emitted once in TU 177 (0x1577e0..0x157860; @func markers in src/unsorted/tu_0177.cpp)
// and shared by all ~20 controller vtables and the script controllers' secondary vtables.
// The placeholder slots are named CtrlVfXX (not vf_XX) because the script controllers derive
// from both this class and SsAnimate, whose placeholder slots are also vf_20, vf_38, vf_58...
// (o55-gctl-4 merged the former second declaration Unk_AiControllerIf into this one.)
// TU 881's file includes this header (o55-gctl-5; it formerly kept a file-local copy with the
// names vf_18/vf_20/vf_28/vf_38).
// Return types of the inline slots: +0x68 bool (overriders 0x16f560 setne, 0x195810 tail-calls
// +0x60); +0x80 a flag mask (overriders return 0x80000 / 0x40000000 / 1 / 8: 0x664120,
// 0x16f590, 0x15dfc0); +0x70 / +0x88 return 0 and are never overridden: width INFERRED.
// ---------------------------------------------------------------------------
struct Unk_NavCharacter;   // the owning NavCharacter (nav-character.cpp TU 874); a Process [V]

class Unk_AnimActionController
{
public:
    // Inlined in the derived factories (two pointers zeroed with one 16-byte store,
    // 0x1971d2); not in TU 881's copy.
    Unk_AnimActionController() : m_pNavCharacter(NULL), m_pNavControl(NULL) {}
    virtual ~Unk_AnimActionController() {}   // slot 0/1 (0x877670 in TU 881; inlined into the derived destructors, 0x1971f0)
    virtual void Init(Unk_NavCharacter* pNavChar, Unk_NavControl* pNavControl);   // +0x10 0x877540
    virtual void CtrlVf18();                                   // +0x18 0x877550 (TU 881 'vf_18')
    virtual void CtrlVf20();                                   // +0x20 0x877560 (TU 881 'vf_20')
    virtual void CtrlVf28();                                   // +0x28 0x877570 (TU 881 'vf_28')
    virtual void Relocate(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x30 0x877580 INFERRED name
    virtual void CtrlVf38();                                   // +0x38 0x8775c0 (TU 881 'vf_38')
    virtual void UpdateStatus() = 0;                           // +0x40 pure [N assert function name in TUs 188, 192]
    virtual void CtrlVf48() {}                                 // +0x48 0x1577e0 (TU 177)
    virtual void CtrlVf50() {}                                 // +0x50 0x1577f0 (TU 177)
    virtual void CtrlVf58() {}                                 // +0x58 0x157800 (TU 177)
    virtual bool CtrlVf60() const = 0;                         // +0x60 pure; bool [V 0x194cf5]
    virtual bool CtrlVf68() const { return false; }            // +0x68 0x157820 (TU 177)
    virtual U32  CtrlVf70() { return 0; }                      // +0x70 0x157830 (TU 177) INFERRED: width
    virtual void CtrlVf78() {}                                 // +0x78 0x157840 (TU 177)
    virtual U32  CtrlVf80() { return 0; }                      // +0x80 0x157850 (TU 177) flag mask
    virtual U32  CtrlVf88(void* context=nullptr) { return 0; }                      // +0x88 0x157860 (TU 177) INFERRED: width

    Unk_NavCharacter* GetCharacter() const;    // 0x8775d0 [N]
    Unk_NavControl*   GetNavControl() const;   // 0x877620 [N]

    Unk_NavCharacter* m_pNavCharacter;   // +0x08 [N]
    Unk_NavControl*   m_pNavControl;     // +0x10 [N]
};

// NavCharacter as seen from the controllers.  The object is a Process (NdGameObject /
// Character); its own members are reached through these accessors.  [V offsets]
static inline Process* Unk_NavCharProcess(Unk_NavCharacter* p) { return (Process*)(void*)p; }
static inline NdLocatableObject* Unk_NavCharLocatable(Unk_NavCharacter* p) { return (NdLocatableObject*)(void*)p; }
// Slot +0x2c0 (NdGameObject::vf_2c0, 0x7e1a60: GetSkeletonId of the look) called with a NULL
// out-pointer. [V 0x18ef59]
static inline U32 Unk_NavCharSkeletonId(Unk_NavCharacter* p)
{
    return ((NdGameObject*)(void*)p)->vf_2c0(NULL);
}
// +0x110 = NdLocatableObject::m_boundFrame.m_loc.m_pos (parent-space position), read unaligned. [V 0x190528]
static inline __m128 Unk_NavCharPos110(const Unk_NavCharacter* p)
{
    return _mm_loadu_ps((const float*)((const U8*)p + 0x110));
}

// nav-character.cpp (TU 874), not reconstructed.  Roles [I].
Unk_NavControl* sub_08693c0(const Unk_NavCharacter* pChar);   // 0x8693c0 returns +0x5f8 (nav control)

// ---------------------------------------------------------------------------
// Intermediate base of the action-pack controllers (o55-gctl-4).  Four vtables share slots 23..25
// and 28..30 (bodies emitted in TU 177, 0x158050..0x1580c0): vt_14921c8 (TU 177),
// vt_1492458 (TU 180), vt_1492680 (traversal, TU 182) and vt_1493c80 (cinematic, TU 192); slot 26
// (0x158080) is shared by TU 177 and TU 180.  Slots 18..22, 27 are overridden by all four: pure
// here [I].  Slot count 31 [I]: the four vtables have nothing in common after slot 30.
// Slot 21 is 'Enter' [N assert function name of the cinematic override 0x18c3b0].
// Signatures from the four overriders [V abi]: slots 18..20 (this, unused, pack, out) -> bool
// (0x157870, 0x18b320, 0x15e0f0, 0x1599f0; rsi never read); 21 (this, pack, params);
// 26 (this, pack, bool) -> bool (0x18c1f0 calls +0x98 and +0xa8 with its stack record).
// Class name INFERRED (behaviour: every slot takes an action pack).
// ---------------------------------------------------------------------------
class Unk_ActionPack;          // unk/nav.h
struct Unk_CinematicParams;    // below (cinematic-controller.cpp)

class Unk_ApController : public Unk_AnimActionController
{
public:
    // +0x90..+0xa0: fill pOut from the pack [I]; the first argument is never read by TU 177.
    virtual bool vf_90(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut) = 0;
    virtual bool vf_98(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut) = 0;
    virtual bool vf_a0(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut) = 0;
    virtual void Enter(Unk_ActionPack* pAp, const Unk_CinematicParams* pParams) = 0;   // +0xa8 [N]
    virtual void vf_b0(void* context = nullptr) = 0;                                  // +0xb0
    virtual void vf_b8() {}                                    // +0xb8 0x158050 (TU 177)
    virtual U32  vf_c0() { return 0; }                         // +0xc0 0x158060 (TU 177) INFERRED: width
    virtual U32  vf_c8(Unk_ActionPack* = nullptr, const Unk_CinematicParams* = nullptr) { return 0; } // +0xc8 0x158070 [I] arguments per 0x19ca50
    virtual bool vf_d0(Unk_ActionPack* pAp, bool b) { return false; }   // +0xd0 0x158080 (TU 177)
    virtual void vf_d8() = 0;                                  // +0xd8
    virtual U32  vf_e0() { return 0; }                         // +0xe0 0x1580a0 (TU 177) INFERRED: width
    virtual bool vf_e8() const { return !CtrlVf60(); }         // +0xe8 0x1580b0 (TU 177)
    virtual U32  vf_f0() { return 0; }                         // +0xf0 0x1580c0 (TU 177) INFERRED: width
};

// ---------------------------------------------------------------------------
// traversal-controller.cpp (TU 182) and traversal-controller-jump-vault.cpp
// (TU 194): one class, vtable vt_1492680 (slot 37, +0x128, is 0x18f320 of TU 194).  Slots 2, 3,
// 5, 6 are the TU 881 base's; slots 8.. mix TU 182 and the inline bodies (TU 177) of
// Unk_AnimActionController and Unk_ApController (o55-gctl-4).  Class name INFERRED from the file names.  Only members touched by TU 194
// are declared.
// ---------------------------------------------------------------------------

// One exit animation of the variable traversal anims (0x48 bytes: index * 9 * 8). [V]
struct Unk_TapExitAnim
{
    U32                        m_animId;   // +0x00 [V] sub_09f99e0 key
    U32                        field_04;   // +0x04 [V] != 0 tested (0x190361, 0x1902b9)
    U64                        pad_08;
    const Unk_AnimActionBlend* m_pBlend;   // +0x10 [V] passed to Unk_AnimActionEx::sub_09c9150
    U8                         pad_18[0xc];
    float                      field_24;   // +0x24 [V] phase rate override when >= 0 [I]
    float                      field_28;   // +0x28 [V] phase rate override when >= 0 [I]
    U8                         pad_2c[0x1c];
};

// [N 'm_pVarTapAnims->m_exitList', 'm_pVarTapAnims->m_exitList->m_count > 0']
struct Unk_TapExitList
{
    Unk_TapExitAnim* m_pData;   // +0x00 [V]
    I32              m_count;   // +0x08 [N]
};

struct Unk_VarTapAnims
{
    U64              pad_00;
    U32              field_08;     // +0x08 [V] animation id (jump / vault anim [I])
    U32              pad_0c;
    Unk_TapExitList* m_exitList;   // +0x10 [N]
};

// Animation set of a controller (traversal +0x1f8, corner +0xc0; a DC record [I]). [V]
struct Unk_CtrlAnimSet
{
    U32                        m_animId;   // +0x00 [V] entry animation id [I]
    U8                         pad_04[0xc];
    float                      field_10;   // +0x10 [V] phase compared (0x18f51f)
    U8                         pad_14[0x24];
    const Unk_AnimActionBlend* m_pBlend;   // +0x38 [V] blend for Unk_AnimActionEx::sub_09c9150 (0x1967f8)
    float*                     field_40;   // +0x40 [V] phase threshold, &field_10 when NULL
};

// View of the object returned by sub_09f9630 (anim control +0x40, anim-control.cpp TU 1114).
struct Unk_AnimCtrl40
{
    U8    pad_00[0xd0];
    float field_d0;   // +0xd0 [V] playback speed [I]; 1.0 on entering a state
    U8    pad_d4[0x10];
    float field_e4;   // +0xe4 [V] (1 + yaw) / 2 of the turret controller (0x158baa, o55-gctl-4) [I role]
    float field_e8;   // +0xe8 [V] (1 - pitch) / 2 (0x158bbb, o55-gctl-4) [I role]
    U8    pad_ec[0x10];
    U32   field_fc;   // +0xfc [V] string id (0x1903db)
};

// o55-gctl-4: derives from Unk_ApController (slots 23..25, 28..30 are the TU 177 bodies); the
// overrides below are the slots vt_1492680 points into TU 182 (not reconstructed).
class Unk_TraversalController : public Unk_ApController
{
public:
    Unk_TraversalController();
    // o55-gctl-5: the destructor, vf_b0 and vf_118 are the last functions of TU 182
    // (0x163170..0x1631a0, vtable order): vf_b0 and vf_118 inline bodies [I]; the destructor is
    // out of line (TU 182 defines it last) so that a separate D2 is emitted, as in the image.
    virtual ~Unk_TraversalController();   // +0x00 0x163170, +0x08 deleting 0x163180
    virtual void CtrlVf20();       // +0x20 0x15cf50 reset of the state [I] (o55-gctl-5)
    virtual void CtrlVf38();       // +0x38 0x15d010
    virtual void UpdateStatus();   // +0x40 0x15d340
    virtual void CtrlVf50();       // +0x50 0x15d8f0
    virtual bool CtrlVf60() const; // +0x60 0x15d2c0
    virtual U32  CtrlVf80();       // +0x80 0x15dfc0
    virtual bool vf_90(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut);   // +0x90 0x15e0f0
    virtual bool vf_98(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut);   // +0x98 0x15e4d0
    virtual bool vf_a0(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut);   // +0xa0 0x15eab0
    virtual void Enter(Unk_ActionPack* pAp, const Unk_CinematicParams* pParams);               // +0xa8 0x15eca0
    virtual void vf_b0(void* context = nullptr) {}                                    // +0xb0 0x163190 (inline, o55-gctl-5)
    virtual bool vf_d0(Unk_ActionPack* pAp, bool b);           // +0xd0 0x15fe40
    virtual void vf_d8();                                      // +0xd8 0x15ff80 (empty)
    // o55-gctl-5: return types of +0xf8..+0x118 [V 0x15ff90, 0x160090, 0x162950, 0x162990,
    // 0x1631a0]; const INFERRED (+0xf8 is called by the const CtrlVf60).
    virtual bool  vf_f8() const;               // +0xf8 0x15ff90 !m_flags6
    virtual bool  vf_100(U32 kind) const;      // +0x100 0x160090 kind 1 or 2 (pack +0x1a0, 0x15e000)
    virtual float vf_108() const;              // +0x108 0x162950 blend curve of field_22c
    virtual float vf_110() const;              // +0x110 0x162990 m_flags1 ? 1 : 0
    virtual bool  vf_118() const { return true; }   // +0x118 0x1631a0 (inline)
    virtual Unk_Vec4 vf_120();                 // +0x120 0x15ffa0 sret [V]: per-frame offset in states 3 / 9 [I]
    virtual bool vf_128() const;   // +0x128 0x18f320 (TU 194) [V]
    virtual void vf_130();         // +0x130 0x15dcc0 (last slot, 39 slots) (o55-gctl-5)

    // traversal-controller.cpp (TU 182).  Prototypes from the TU 194 call sites [V abi].
    BoundFrame sub_01600a0(TraversalActionPack* pAp);                        // sret; frame of the pack [I]
    BoundFrame sub_0160160(TraversalActionPack* pAp, U32 animId);            // sret; ap reference of an anim [I]
    void       sub_01622c0(TraversalActionPack* pAp, bool b);                // 0x1622c0 empty
    Unk_NavMesh* sub_01622d0();                                              // mesh of the handle at +0x220
    void       sub_01622e0(TraversalActionPack* pAp, U32 animId, const BoundFrame* pApRef,
                           U32 name, U32 finishCondition, U32* pOut, const Unk_AnimActionBlend* pBlend,
                           bool useAction20);
    void       sub_01629b0();
    void       sub_015f570(StringId32 msg, Unk_NavCharacter* pChar, TraversalActionPack* pAp);   // rdi unused [V abi]
    void       sub_0162670(TraversalActionPack* pAp, Unk_AnimStateInstance* pInst);
    // o55-gctl-5: functions of TU 182 without callers or table references [V: no xrefs].
    bool       sub_015d250() const;                                          // 0x15d250
    void       sub_015d260();                                                // 0x15d260
    bool       sub_015d330() const;                                          // 0x15d330
    void       sub_015d8e0();                                                // 0x15d8e0 empty
    void       sub_015f3a0();                                                // 0x15f3a0
    bool       sub_0161db0(const TraversalActionPack* pAp, U32 animId);      // 0x161db0 (one caller)
    void       sub_0162230();                                                // 0x162230 empty
    I32        sub_0162240(const TraversalActionPack* pAp);                  // 0x162240
    void       sub_01622b0();                                                // 0x1622b0 empty

    // traversal-controller-jump-vault.cpp (TU 194).
    void  sub_018eed0(TraversalActionPack* pAp);
    void  sub_018f340(TraversalActionPack* pAp);
    float sub_018f210(const Unk_AnimStateInstance* pInst);
    float sub_018f290(const Unk_AnimStateInstance* pInst);
    void  sub_018fca0(TraversalActionPack* pAp);
    void  sub_018fd50(TraversalActionPack* pAp);
    void  sub_01900c0();
    void  RefreshExitAnimSelection(TraversalActionPack* pAp);   // 0x190110 [N]
    bool  sub_01904e0();
    void  sub_0190580(TraversalActionPack* pAp);

    // Inlined bounds-checked lookup of the current exit anim [V 0x18f210].
    bool HasCurExitAnim() const
    {
        return m_pVarTapAnims && m_exitIndex < (U32)m_pVarTapAnims->m_exitList->m_count;
    }
    const Unk_TapExitAnim& CurExitAnimRef() const { return m_pVarTapAnims->m_exitList->m_pData[m_exitIndex]; }

    U8                pad_18[8];
    Unk_AnimActionEx  m_action20;        // +0x20 [V] (+0x3c m_1c, +0xb1 m_91; sub_01622e0 picks it by flag)
    Unk_AnimActionEx  m_actionC0;        // +0xc0 [V] (+0xcc m_instanceId, +0xdc m_1c)
    U8                pad_160[0x98];
    Unk_CtrlAnimSet*   m_pAnimSet;        // +0x1f8 [V]
    U8                pad_200[0x20];
    Unk_NavMeshHandle m_hMesh220;        // +0x220 [V] (sub_01622d0; cleared by 0x15d260) (o55-gctl-5)
    float             field_228;         // +0x228 [V] 0.5 on reset (0x15cf50) (o55-gctl-5)
    float             field_22c;         // +0x22c [V]
    float             field_230;         // +0x230 [V]
    float             field_234;         // +0x234 [V]
    U8                field_238;         // +0x238 [V] 1 or 3
    U8                pad_239[7];
    Unk_Vec4          field_240;         // +0x240 [V] exit offset in pack space [I]
    I32               m_state;           // +0x250 [V] 1..4 (switch of 0x18f340), 3..10 tested by vf_128
    float             field_254;         // +0x254 [V] -1 on entering state 2
    float             field_258;         // +0x258 [V] -1 on entering state 2
    U32               field_25c;         // +0x25c [V] out-value of sub_01622e0
    U32               pad_260;
    float             field_264;         // +0x264 [V] scaled duration of the anim [I]
    U64               pad_268;
    Unk_Vec4          field_270;         // +0x270 [V] offset in pack space [I]
    U32               m_exitIndex;       // +0x280 [V] index into m_exitList, -1 none
    U32               pad_284;
    Unk_VarTapAnims*  m_pVarTapAnims;    // +0x288 [N]
    U16               m_flags0 : 1;      // +0x290 bit 0 [V] exit anim has field_04 == 0
    U16               m_flags1 : 1;      //        bit 1 [V]
    // o55-gctl-5: bits 2..10 split [V 0x15cf50 mask 0xf883, 0x15d250 0x3c, 0x161db0 0x24].
    U16               m_flags2 : 1;      //        bit 2 [V] the anim of sub_0161db0 is missing
    U16               m_flags3 : 1;      //        bit 3
    U16               m_flags4 : 1;      //        bit 4
    U16               m_flags5 : 1;      //        bit 5 [V] the anim lacks a needed channel (sub_0161db0)
    U16               m_flags6 : 1;      //        bit 6 [V] set on reset; vf_f8 returns !bit 6
    U16               m_flags7 : 1;      //        bit 7
    U16               m_flags8 : 1;      //        bit 8 [V] cleared on reset
    U16               m_flags9 : 1;      //        bit 9 [V] cleared on reset
    U16               m_flags10 : 1;     //        bit 10 [V] cleared on reset and by 0x15d260 (byte +0x291 bit 2)
    U16               m_flags11 : 1;     //        bit 11 [V] (byte +0x291 bit 3)
    U16               m_flags12 : 4;
    U8                pad_292[0xe];
    Locator           m_apLoc;           // +0x2a0 [V] world locator of the pack
    I32               field_2c0;         // +0x2c0 [V] frame counter at the exit start
    I32               field_2c4;         // +0x2c4 [V] frame counter at the exit anim request
    I32               field_2c8;         // +0x2c8 [V] -1 on reset (0x15cfe6) (o55-gctl-5)
};

// nav-character.cpp (TU 874), not reconstructed (cont.).  [V]
struct Unk_NavCharAnimNotify;
struct Unk_AiFrame;   // unk/game-ai.h
Unk_AiFrame sub_0872ad0(const Unk_NavCharacter* pChar);   // 0x872ad0 (+0x600 ? +0x600->+0x3f4 : 0xc0000000), sret [V]
void* sub_086b860(const Unk_NavCharacter* pChar);   // 0x86b860 returns (+0x600) + 0x440
// Forwards (p, s1, a, s2) to slot +0x1b8 of the object returned by slot +0x30 of +0x610. [V 0x872a20]
void  sub_0872a20(Unk_NavCharacter* pChar, const Unk_NavCharAnimNotify* p, const char* s1, U32 a, const char* s2);
static inline U32 Unk_NavCharField668(const Unk_NavCharacter* p)   // +0x668 [V 0x1902bf]
{
    return *(const U32*)((const U8*)p + 0x668);
}

// TU 879 (no path; next to animaction-controller.cpp).  Request description handed to sub_0872a20
// (0x18 bytes on the stack). [V 0x190268..0x1902d7, 0x195788..0x1957a9]
struct Unk_NavCharAnimNotify
{
    U32   m_mode;        // +0x00 [V] 3, or NavCharacter +0x668
    float field_04;      // +0x04 [V] -1.0
    float field_08;      // +0x08 [V] 0, or the exit anim's field_24
    U32   field_0c;      // +0x0c [V] 0; string id 0xe5dfb0f0 in RefreshExitAnimSelection
    U32   m_instanceId;  // +0x10 [V] g_1156a40 (no instance)
    U32   field_14;      // +0x14 [V] -1; reset when m_instanceId changes

    // Q14: assigned in the body, instance id first: the image stores +0x10/+0x14 before +0x00..+0x0c
    // (0x195874..0x19588e); a member-initialiser list gives the declaration order.
    Unk_NavCharAnimNotify()
    {
        m_instanceId = g_1156a40;
        field_14 = 0xffffffff;
        m_mode = 3;
        field_04 = -1.0f;
        field_08 = 0.0f;
        field_0c = 0;
    }
};
void sub_0874e10(Unk_NavCharAnimNotify* p, U32 instanceId);   // 0x874e10 set m_instanceId (field_14 = -1 on change)

// TU 880 (no path).  Picks the exit animation of pList that fits best [I]; returns the entry or
// NULL, *pOut gets its frame [I].  (7685 bytes, not reconstructed.) [V abi]
const Unk_TapExitAnim* sub_08751d0(Unk_AnimActionController* pCtrl, void* p1, const BoundFrame* pApRef,
                                   const Unk_TapExitList* pList, BoundFrame* pOut, U32 channelId, bool b);

// Anim clip of an Unk_9f99e0_Entry (field_28): two floats past the members anim-layer.h
// declares. [V 0x18f163]
static inline float Unk_ClipField28(const Unk_9f99e0_Clip* p) { return *(const float*)((const U8*)p + 0x28); }
static inline float Unk_ClipField2c(const Unk_9f99e0_Clip* p) { return *(const float*)((const U8*)p + 0x2c); }

// ---------------------------------------------------------------------------
// corner-controller.cpp (TU 201).  Appended by o55-gctl-1.  vtable vt_1494850 (22 slots: 0/1
// destructors 0x1971f0 / 0x197200; slots 3, 5, 6, 7 from TU 881; 9..11, 14..17 from TU 177,
// UNRESOLVED), 0xd0 bytes (factory 0x1971b0).  Class name INFERRED from the file name.
// ---------------------------------------------------------------------------
class Unk_ActionPack;   // unk/nav.h

// NavCharacter slot +0xa78: a record with two floats at +0x14 / +0x18 and the id of a DC map
// at +0x3c (looked up with LookupPointerOrDefault). [V 0x1958fb, 0x1959e4] Role UNRESOLVED.
struct Unk_NavCharA78
{
    U8    pad_00[0x14];
    float field_14;   // +0x14 [V]
    float field_18;   // +0x18 [V]
    U8    pad_1c[0x20];
    U32   field_3c;   // +0x3c [V] DC map id
};
static inline const Unk_NavCharA78* Unk_NavCharVfA78(Unk_NavCharacter* p)
{
    typedef const Unk_NavCharA78* (*Fn)(Unk_NavCharacter*);
    return ((Fn)(*(void***)p)[0xa78 / 8])(p);
}
// NavCharacter slot +0x660: a vector returned through sret. [V 0x195a44] Role UNRESOLVED.
static inline Unk_Vec4 Unk_NavCharVf660(Unk_NavCharacter* p)
{
    typedef Unk_Vec4 (*Fn)(Unk_NavCharacter*);
    return ((Fn)(*(void***)p)[0x660 / 8])(p);
}
// nav-character.cpp (TU 874): assert on the character, then a virtual call (+0x130 for
// 0x867170).  Roles UNRESOLVED. [V abi]
bool sub_0867170(Unk_NavCharacter* pChar);
U32  sub_08671d0(Unk_NavCharacter* pChar);

// Movement description of a NavCharacter (0xf0 bytes [I: last member +0xe0]).  The constructor
// 0x7d3810 is defined in src/unsorted/tu_0812.cpp as `void sub_07d3810(U8*)` (raw offsets);
// these members are the offsets it writes and corner-controller.cpp 0x195970 fills. [V]
struct Unk_NavCharMoveRecord
{
    Unk_NavCharMoveRecord();   // 0x7d3810

    BoundFrame m_frame;      // +0x00 [V] character's m_boundFrame
    U32        field_60;     // +0x60 [V] 0
    Unk_Vec4   field_70;     // +0x70 [V] 0
    U32        field_80;     // +0x80 [V] 3; sub_08671d0 of the character
    U32        field_84;     // +0x84 [V] 0
    float      field_88[6];  // +0x88 [V] g_1120560 / 0 / 0.25 by default; 3, A78 +0x14, +0x18, 75, 45 (0x1959ea)
    void*      field_a0;     // +0xa0 [V] anim control
    Unk_NavControl* field_a8;   // +0xa8 [V] nav control
    U32        field_b0;     // +0xb0 [V] skeleton id
    Unk_Vec4   field_c0;     // +0xc0 [V] slot +0x660 of the character
    Unk_Vec4   field_d0;     // +0xd0 [V] 0
    bool       field_e0;     // +0xe0 [V] sub_0867170 of the character (dword 0 in the constructor)
};

// Entry definition handed to the corner controller's slots +0x90 / +0x98 (copied out by 0x196d60;
// strings 'pOutDef' / 'outDef' in 0x195b40 / 0x196120). [V offsets]
struct Unk_CornerEntryDef
{
    BoundFrame             m_apRef;      // +0x00 [V] ap reference of the request
    Unk_Vec4               field_60;     // +0x60 [V]
    Unk_Vec4               field_70;     // +0x70 [V]
    Unk_Vec4               field_80;     // +0x80 [V]
    U32                    m_animId;     // +0x90 [V]
    U32                    pad_94;
    const Unk_CtrlAnimSet* m_pAnimSet;   // +0x98 [V] -> controller +0xc0
    U64                    field_a0;     // +0xa0 [V]
    U32                    field_a8;     // +0xa8 [V]
    U32                    field_ac;     // +0xac [V]
    float                  field_b0;     // +0xb0 [V] blend time of the request [I]
    U8                     field_b4;     // +0xb4 [V]
};

class Unk_CornerController : public Unk_AnimActionController
{
public:
    virtual ~Unk_CornerController();                                      // 0x1971f0, D0 0x197200
    virtual void Init(Unk_NavCharacter* pNavChar, Unk_NavControl* pNavControl);   // +0x10 0x1956b0
    virtual void CtrlVf20();                                              // +0x20 0x1956d0
    virtual void UpdateStatus();                                          // +0x40 0x195700
    virtual bool CtrlVf60() const;                                        // +0x60 0x195800
    virtual bool CtrlVf68() const;                                        // +0x68 0x195810
    virtual void vf_90(const Unk_ActionPack* pAp, const Unk_CornerEntryDef* pDef);   // +0x90 0x196700
    virtual void vf_98(const Unk_ActionPack* pAp, const Unk_CornerEntryDef* pDef);   // +0x98 0x196830
    virtual bool vf_a0(const Unk_ActionPack* pAp, Unk_CornerEntryDef* pOut);   // +0xa0 0x196d60
    virtual BoundFrame vf_a8(const Unk_ActionPack* pAp) const;            // +0xa8 0x195af0

    void  sub_0195820();
    const void* sub_01958e0(U32 kind, bool b);   // value of the DC map, a pointer (no tail call: int-to-pointer) [V]
    void  sub_0195970(Unk_NavCharMoveRecord* pOut);

    U8                     pad_18[8];
    Unk_AnimActionEx       m_action20;   // +0x20 [V] constructor 0x9c8f90 in the factory
    const Unk_CtrlAnimSet* m_pAnimSet;   // +0xc0 [V] from the entry def (0x1967f1)
    U64                    pad_c8;
};
Unk_CornerController* sub_01971b0();   // 0x1971b0 factory: new (0xd0)


// Appended by o55-gagt-1 for ai/agent/npc-snapshot.cpp (TU 107).  nav-character.cpp (TU 874),
// not reconstructed.  [V]
U32   sub_08682a0(const Unk_NavCharacter* pChar);   // 0x8682a0 returns +0x940
// 0x867170: asserts 'pLocomotionController' (slot +0x38 of +0x610) in 'IsMoving' [string-evidence
// of the assert function name] and tail-calls that controller's slot +0x130.
bool  sub_0867170(Unk_NavCharacter* pChar);
// 0x869260: the (+0x600)+0x2dc handle has a target and (+0x600)->+0x10->+0x10 == g_1512b60.
bool  sub_0869260(const Unk_NavCharacter* pChar);
void* sub_0868880(const Unk_NavCharacter* pChar);   // 0x868880 sub_0898540(&(+0x600)->+0x2dc)

// ---------------------------------------------------------------------------
// pick-up-controller.cpp (TU 188).  Appended by o55-gctl-1.  vtable vt_1492bd8 (31 slots: 0/1
// destructors 0x16c2c0 / 0x16c2d0; slots 2..6 from TU 881; 9..11, 13..17 from TU 177,
// UNRESOLVED), 0x230 bytes (factory 0x16c1b0).  Class name INFERRED from the file name;
// 'UpdateStatus' and 'HandTransitionSection' are assert function names in the TU.
// ---------------------------------------------------------------------------

// Pick-up request (0xf0 bytes; constructor 0x16c170, also used by BehaviorThrow's constructor
// 0x112230).  Copied into the controller at +0x130. [V]
// The two frames are kept as raw storage: the constructor builds +0x10 with the second BoundFrame
// constructor (sub_0a7b8e0, called with a zero second argument the callee never reads) and
// +0x70 with BoundFrame(), in that order; the assignment copies both with BoundFrame::operator=.
struct Unk_PickUpParams
{
    Unk_PickUpParams();        // 0x16c170
    Unk_PickUpParams& operator=(const Unk_PickUpParams& o)   // member-wise (inlined, 0x16d9c2)
    {
        field_00 = o.field_00;
        Frame10() = o.Frame10();
        Frame70() = o.Frame70();
        field_d0 = o.field_d0;
        field_e0 = o.field_e0;
        return *this;
    }
    BoundFrame&       Frame10()       { return *(BoundFrame*)m_frame10; }
    const BoundFrame& Frame10() const { return *(const BoundFrame*)m_frame10; }
    BoundFrame&       Frame70()       { return *(BoundFrame*)m_frame70; }
    const BoundFrame& Frame70() const { return *(const BoundFrame*)m_frame70; }

    U32        field_00;       // +0x00 [V] 0; -> controller +0x130 (tested non-zero, 0x16c6ec)
    U32        pad_04[3];
    alignas(16) U8 m_frame10[0x60];   // +0x10 [V] BoundFrame
    alignas(16) U8 m_frame70[0x60];   // +0x70 [V] BoundFrame
    float      field_d0;       // +0xd0 [V] 1.0; phase that ends the pick-up anim [I]
    U32        pad_d4[3];
    Unk_Vec4   field_e0;       // +0xe0 [V] not set by the constructor
};

// A 4-byte argument passed by value through a hidden reference (callers copy it to the stack
// first, 0x16cca1), so not trivially copyable.  Role UNRESOLVED. [V]
struct Unk_PickUpArg
{
    U32 m_value;
    Unk_PickUpArg(const Unk_PickUpArg& o) : m_value(o.m_value) {}
};

class Unk_PickUpController : public Unk_AnimActionController
{
public:
    Unk_PickUpController();
    virtual ~Unk_PickUpController();                                   // 0x16c2c0, D0 0x16c2d0
    virtual void CtrlVf38();                                           // +0x38 0x16c2e0
    virtual void UpdateStatus();                                       // +0x40 0x16c330 [N assert function]
    virtual bool CtrlVf60() const;                                     // +0x60 0x16c770
    virtual void vf_90(Process* pItem);                                // +0x90 0x16c780
    virtual void vf_98();                                              // +0x98 0x16c7e0
    virtual void vf_a0();                                              // +0xa0 0x16caf0
    virtual void vf_a8(Process* pItem, U32 a2, Unk_PickUpArg a3);       // +0xa8 0x16cb00
    virtual void vf_b0(Process* pItem, Unk_Vec4 pos, U32 a2, Unk_PickUpArg a3);   // +0xb0 0x16cc90
    virtual bool vf_b8(const Unk_Vec4& from, const Unk_Vec4& target, Unk_PickUpParams* out);                                              // +0xb8 0x16cce0
    virtual void vf_c0(const Unk_PickUpParams* pParams, Process* pItem, U32 a2, Unk_PickUpArg a3);   // +0xc0 0x16d990
    virtual void vf_c8(Process* item);                                              // +0xc8 0x16da10
    virtual void vf_d0();                                              // +0xd0 0x16db90
    virtual void vf_d8();                                              // +0xd8 0x16dba0
    virtual bool vf_e0();                                              // +0xe0 0x16dbb0
    virtual Process* vf_e8() const;                                    // +0xe8 0x16dd60
    virtual Process* vf_f0() const;                                    // +0xf0 0x16ddf0

    const void* sub_016c0e0(U32 key, U32 mapId) const;   // DC record of entry key in DC map mapId, or NULL
    void sub_016de80();
    void sub_016df70();
    void sub_016e910();
    void sub_016ef90();
    void sub_016f070();
    void sub_016f1f0();

    U8                pad_18[8];
    Unk_AnimActionEx  m_action20;   // +0x20 [V] (+0x3c m_1c)
    Unk_ProcessHandle m_hC0;        // +0xc0 [V] process handle (item [I]); killed in state 5
    Unk_ProcessHandle m_hD0;        // +0xd0 [V] item to pick up [I] (PickupItemImmediate)
    Unk_ProcessHandle m_hE0;        // +0xe0 [V]
    Unk_ProcessHandle m_hF0;        // +0xf0 [V]
    Unk_Vec4          field_100;    // +0x100 [V]
    U32               field_110;    // +0x110 [V]
    U32               field_114;    // +0x114 [V]
    U32               m_hAp;        // +0x118 [V] action pack handle (sub_0898540), -1 none
    U8                field_11c;    // +0x11c [V]
    U8                pad_11d[3];
    U32               field_120;    // +0x120 [V]
    U8                field_124;    // +0x124 [V] set by slot +0xd0
    U8                field_125;    // +0x125 [V] set by slot +0xd8
    U8                field_126;    // +0x126 [V] set by slot +0xa0
    U8                pad_127[9];
    Unk_PickUpParams  m_params;     // +0x130 [V]
    U32               m_state;      // +0x220 [V] 0..5 (UpdateStatus)
    U32               pad_224[3];
};
Unk_PickUpController* sub_016c1b0();   // 0x16c1b0 factory: new (0x230)
// 0x16c130 sub_016c130 is declared in unk/game-ai.h (const float* result).

// NavCharacter slot +0xa80: a name string (formatted into '-%s-hands-high'). [V 0x16f152]
// (sub_0869260 is declared above by o55-gagt-1.)
static inline const char* Unk_NavCharVfA80(Unk_NavCharacter* p)
{
    typedef const char* (*Fn)(Unk_NavCharacter*);
    return ((Fn)(*(void***)p)[0xa80 / 8])(p);
}
// devmenu.cpp (TU 74), no header: vsnprintf into a 0x100-byte buffer. [V 0x6dc00]
void sub_006dc00(char* pBuf, const char* fmt, ...);

// Appended by o55-gagt-3 for npc-follow.cpp (TU 112).
// nav-state-machine.cpp (TU 883): the action pack of the handle at +0x230 (sub_0898540). [V 0x87c510]
Unk_ActionPack* sub_087c510(void* pNavStateMachine);   // argument: Npc +0x600 (a pointer)
// nav-character.cpp (TU 874): action pack of the handle (+0x600)->+0x2d8 when (+0x600)->+0x2e0 is
// non-zero, else NULL. [V 0x868840]
const Unk_ActionPack* sub_0868840(const Unk_NavCharacter* pChar);

// Appended by o55-gbeh-3 for ai/behavior/behavior-avoid.cpp (TU 153).  nav-character.cpp (TU 874),
// not reconstructed.  [V]
// 0x86a680: +0x840 = (pos.x, (+0x110).y, pos.z, pos.w) (word blend), clears bit 15 of +0x5f0.
// The position is passed by value (the caller copies it to a fresh slot).
void sub_086a680(Unk_NavCharacter* pChar, Unk_Vec4 pos);
void sub_086a760(Unk_NavCharacter* pChar);   // 0x86a760 sets bit 7 of byte +0x5f1

// 0x8729f0: (+0x600)->+0x10 non-NULL and its +0x10 == g_1512f88.  Role UNRESOLVED.
bool sub_08729f0(const Unk_NavCharacter* pChar);

// Appended by o55-gply-7 (cover-ap-tracker.cpp): nav-character.cpp (TU 874), tail-calls 0x87f260 on
// (+0x600).  The result goes to sub_00c81a0 (an action pack).  [V 0x8688a0]
Unk_ActionPack* sub_08688a0(Unk_NavCharacter* pChar);

// ---------------------------------------------------------------------------
// evade-controller.cpp (TU 181).  Appended by o55-gctl-2.  vtable vt_1492578 (29 slots: 0/1
// destructors 0x15cd60 / 0x15cd70; slots 3..6 from TU 881; 9, 10, 13..17 from TU 177,
// UNRESOLVED), 0x80 bytes (factory 0x15a260).  Class name INFERRED from the file name;
// 'GetCollideGesturePhase' is an assert function name in the TU.
// ---------------------------------------------------------------------------
class Character;   // unk/game-object.h

// Gesture controller of a character: slot +0x2d0 of the character (assert 'pGestureController'
// in GetCollideGesturePhase, 0x15c540).  Opaque; slots used by TU 181 [V]. Roles [I].
struct Unk_GestureController;

// Play request handed to gesture controller slot +0x38 (built on the stack, 0x15cb6a).  Only the
// offsets the code writes are declared; +0x08, +0x10, +0x14, +0x34 are left unwritten. [V]
struct Unk_GesturePlayParams
{
    U64      field_00;   // +0x00 [V] 0
    U32      pad_08;
    U32      field_0c;   // +0x0c [V] 0
    U32      pad_10[2];
    U32      field_18;   // +0x18 [V] 8
    U8       field_1c;   // +0x1c [V] 0
    U8       field_1d;   // +0x1d [V] 0
    U8       pad_1e[2];
    Unk_Vec4 field_20;   // +0x20 [V] (-1, 0, -1, -1)
    float    field_30;   // +0x30 [V] -1
    U32      pad_34;
    U64      field_38;   // +0x38 [V] 0
};

static inline Unk_GestureController* Unk_ProcessGestureController(Process* p)   // slot +0x2d0 [V]
{
    typedef Unk_GestureController* (*Fn)(Process*);
    return ((Fn)(*(void***)p)[0x2d0 / 8])(p);
}
// +0x38: play gesture `id` towards `dir` [I]. [V 0x15cbc3]
static inline void Unk_GestureCtrlPlay(Unk_GestureController* p, U32 id, Unk_Vec4 dir,
                                       const Unk_GesturePlayParams* pParams)
{
    typedef void (*Fn)(Unk_GestureController*, U32, Unk_Vec4, const Unk_GesturePlayParams*);
    ((Fn)(*(void***)p)[0x38 / 8])(p, id, dir, pParams);
}
// +0x48: stop the gesture of slot `index` [I] (second argument 0). [V 0x15a430]
static inline void Unk_GestureCtrlStop(Unk_GestureController* p, U32 index, U32 a2)
{
    typedef void (*Fn)(Unk_GestureController*, U32, U32);
    ((Fn)(*(void***)p)[0x48 / 8])(p, index, a2);
}
// +0x78: slot index of gesture `id`, or -1 when it is not playing [I]. [V 0x15a41e]
static inline U32 Unk_GestureCtrlFind(Unk_GestureController* p, U32 id)
{
    typedef U32 (*Fn)(Unk_GestureController*, U32);
    return ((Fn)(*(void***)p)[0x78 / 8])(p, id);
}
// +0x90: phase of the gesture of slot `index` [N 'GetCollideGesturePhase']. [V 0x15c59f]
static inline float Unk_GestureCtrlPhase(Unk_GestureController* p, U32 index)
{
    typedef float (*Fn)(Unk_GestureController*, U32);
    return ((Fn)(*(void***)p)[0x90 / 8])(p, index);
}
// Character slot +0x7f0: a vector (sret). [V 0x15cb55] Role UNRESOLVED.
static inline Unk_Vec4 Unk_ProcessVf7f0(Process* p)
{
    typedef Unk_Vec4 (*Fn)(Process*);
    return ((Fn)(*(void***)p)[0x7f0 / 8])(p);
}

// Two sets of up to four capsules (segment p0..p1, radius splatted) and up to sixteen
// overlapping (a, b) index pairs, filled and read by 0x15c620 / 0x15c7b0 (and the large
// 0x15ba60, which keeps one on its stack). [V offsets] Roles [I].
struct Unk_EvadeCapsule
{
    Unk_Vec4 m_p0;       // +0x00 [V]
    Unk_Vec4 m_p1;       // +0x10 [V]
    Unk_Vec4 m_radius;   // +0x20 [V] 0.35 splatted
};
struct Unk_EvadeCapsulePair
{
    U32 m_a;   // +0x00 [I] index into m_a
    U32 m_b;   // +0x04 [I] index into m_b
};
struct Unk_EvadeCapsules
{
    Unk_EvadeCapsule     m_a[4];        // +0x000 [V]
    Unk_EvadeCapsule     m_b[4];        // +0x0c0 [V]
    Unk_EvadeCapsulePair m_pairs[16];   // +0x180 [V] (stored as one zero qword)
    Unk_Vec4             m_margin;      // +0x200 [V] 0.1 splatted
    U32                  m_numA;        // +0x210 [V]
    U32                  m_numB;        // +0x214 [V]
    U32                  m_numPairs;    // +0x218 [V]
};

class Unk_EvadeController : public Unk_AnimActionController
{
public:
    Unk_EvadeController();                                                // 0x15a2c0
    virtual ~Unk_EvadeController();                                       // 0x15cd60, D0 0x15cd70
    virtual void Init(Unk_NavCharacter* pNavChar, Unk_NavControl* pNavControl);   // +0x10 0x15a310
    virtual void CtrlVf38();                                              // +0x38 0x15a320
    virtual void UpdateStatus();                                          // +0x40 0x15a720
    virtual void CtrlVf58();                                              // +0x58 0x15a8f0 (empty)
    virtual bool CtrlVf60() const;                                        // +0x60 0x15a810
    virtual void vf_90(bool b);                                           // +0x90 0x15cd80
    virtual bool vf_98() const;                                           // +0x98 0x15cd90
    virtual bool vf_a0(const Locator& loc);                               // +0xa0 0x15ba20
    virtual Unk_Vec4 vf_a8(const Process* pPlayer, bool* pOut) const;     // +0xa8 0x15cd30
    virtual bool vf_b0(U32* pIndex) const;                                // +0xb0 0x15a860
    virtual void vf_b8(bool b);                                           // +0xb8 0x15cda0
    virtual bool vf_c0() const;                                           // +0xc0 0x15cdb0
    virtual bool vf_c8(const Unk_Vec4& a, const Unk_Vec4& b);             // +0xc8 0x15a900
    virtual bool vf_d0() const;                                           // +0xd0 0x15a850
    virtual U32  vf_d8() const;                                           // +0xd8 0x15cdc0
    virtual Unk_Vec4 vf_e0() const;                                       // +0xe0 0x15cdd0

    bool     sub_015a390() const;
    void     sub_015a3f0();
    void     sub_015a4b0();
    Unk_Vec4 sub_015aa80(const Unk_Vec4& a, const Unk_Vec4& b);
    bool     sub_015abe0(const Unk_Vec4& dir);
    U32      sub_015b910(const Unk_Vec4& rot, const Unk_Vec4& dir) const;
    bool     sub_015ba60(const Locator& loc, Character* pPlayer);
    bool     GetCollideGesturePhase(float* pPhase) const;                 // 0x15c540 [N]
    bool     sub_015c620(NdGameObject* pObj, const Unk_Vec4& pos, Unk_EvadeCapsules* pCaps);
    bool     sub_015c7b0(NdGameObject* pObj, const Unk_Vec4& target, const Unk_EvadeCapsules* pCaps,
                         float* pOut) const;
    bool     sub_015c9f0(const Locator* pLoc, NdGameObject* pObj, bool b);
    U32      sub_015cbe0(Locator loc, Unk_Vec4 pos) const;
    void     sub_015cca0(NdGameObject* pPlayer, bool a, bool b);

    AnimAction m_action18;   // +0x18 [V] (+0x34 m_1c)
    AnimAction m_action38;   // +0x38 [V] (+0x54 m_1c)
    U64        pad_58;
    Unk_Vec4   field_60;     // +0x60 [V] returned by slots +0xa8 / +0xe0
    U32        field_70;     // +0x70 [V] user id (Process +0xa8) of the player field_60 belongs to [I]
    float      field_74;     // +0x74 [V] anim phase of m_action18
    bool       field_78;     // +0x78 [V]
    bool       field_79;     // +0x79 [V] returned through slot +0xa8
    bool       field_7a;     // +0x7a [V] 1; slots +0x90 / +0x98 (enabled [I])
    bool       field_7b;     // +0x7b [V] slots +0xb8 / +0xc0
    U32        pad_7c;
};
Unk_EvadeController* sub_015a260();   // 0x15a260 factory: new (0x80)

// nav-character.cpp (TU 874), not reconstructed.  [V]
// 0x8725d0: assert 'm_pAnimData' in 'GetEyeLocBindPoseLs' [string-evidence of the function name];
// returns the y of the eye locator splatted (sret).
Unk_Vec4 sub_08725d0(const Unk_NavCharacter* pChar);
bool     sub_086b7d0(const Unk_NavCharacter* pChar);   // 0x86b7d0 (+0x600)->+0x208 is 1 or 2
float    sub_086b870(const Unk_NavCharacter* pChar);   // 0x86b870 (+0x600)->+0x430

// ---------------------------------------------------------------------------
// cinematic-controller.cpp (TU 192).  Appended by o55-gctl-2.  vtable vt_1493c70 (38 slots: 0/1
// destructors 0x18d970 / 0x18d980; slots 2, 3, 5, 6, 7 from TU 881; 9..11, 13..17, 23..25,
// 28..30 from TU 177, UNRESOLVED), 0x1b0 bytes (factory 0x18d850).  Class name INFERRED from
// the file name; 'UpdateStatus' and 'Enter' are assert function names in the TU.
// ---------------------------------------------------------------------------

// Entry request of the cinematic controller (0xc0 bytes): at controller +0xc0, and built on the
// stack by slot +0xd0 (0x18c24b).  The frame is built by the second BoundFrame constructor
// (sub_0a7b8e0, called with a zero second argument the callee never reads); kept as raw storage
// as in Unk_PickUpParams.  Field widths of the zeroed words [I]. [V offsets]
// Raw BoundFrame storage whose assignment is BoundFrame::operator= (o55-gctl-4): keeps the
// record's constructor free to call the second BoundFrame constructor while its implicit copy
// assignment stays member-wise (non-trivial). [I]
struct Unk_BoundFrameStorage
{
    alignas(16) U8 m[0x60];
    Unk_BoundFrameStorage& operator=(const Unk_BoundFrameStorage& o)
    {
        *(BoundFrame*)m = *(const BoundFrame*)o.m;
        return *this;
    }
};

struct Unk_CinematicParams
{
    Unk_CinematicParams()
    {
        sub_0a7b8e0((BoundFrame*)m_frame.m);
        field_60 = _mm_setzero_ps();
        field_70 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        field_98 = 0;
        field_a0 = 0;
        field_80 = _mm_setzero_ps();
        field_90 = 0;
        field_a4 = 1;
        field_a8 = 0;
        field_ac = 0;
        field_b0 = 0;
        m_b4 = 0;
    }
    // The implicit copy assignment is inlined in the turret controller's Enter (0x157bc4..0x157c3b,
    // o55-gctl-4): BoundFrame::operator= for the frame, then memcpy runs +0x60..+0x94,
    // +0x98..+0xb4 and the byte +0xb4; +0x94..+0x98 and +0xb5.. are not copied, so they are
    // padding, not members. [V]
    BoundFrame& Frame() { return *(BoundFrame*)m_frame.m; }   // o55-gctl-4

    Unk_BoundFrameStorage m_frame;   // +0x00 [V] BoundFrame
    Unk_Vec4   field_60;   // +0x60 [V] 0
    Unk_Vec4   field_70;   // +0x70 [V] (0, 0, 0, 1) (identity rotation [I])
    Unk_Vec4   field_80;   // +0x80 [V] 0
    U32        field_90;   // +0x90 [V] 0
    U64        field_98;   // +0x98 [V] 0
    U32        field_a0;   // +0xa0 [V] 0
    U32        field_a4;   // +0xa4 [V] 1
    U32        field_a8;   // +0xa8 [V] 0
    U32        field_ac;   // +0xac [V] 0 (one qword store with +0xb0)
    U32        field_b0;   // +0xb0 [V] 0
    U8         m_b4 : 7;   // +0xb4 bits 0..6 [V] cleared (and 0x80)
    U8         m_b4_7 : 1; //        bit 7 [V] left as it is
};                         // 0xc0 bytes (alignment 16)

struct Unk_CapWeightedAnim;
struct Unk_CapAnimSimple;   // unk/game-ai.h

class Unk_CinematicController : public Unk_ApController
{
public:
    Unk_CinematicController();                                            // 0x18ae30
    virtual ~Unk_CinematicController();                                   // 0x18d970, D0 0x18d980
    virtual void CtrlVf20();                                              // +0x20 0x18af50
    virtual void UpdateStatus();                                          // +0x40 0x18d6e0 [N assert function]
    virtual bool CtrlVf60() const;                                        // +0x60 0x18d830
    // Unk_ApController slots (o55-gctl-4: signatures of the base, see there).
    virtual bool vf_90(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut);   // +0x90 0x18b320
    virtual bool vf_98(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut);   // +0x98 0x18b6f0
    virtual bool vf_a0(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut);   // +0xa0 0x18c000
    virtual void Enter(Unk_ActionPack* pAp, const Unk_CinematicParams* pParams);               // +0xa8 0x18c3b0 [N Enter]
    virtual void vf_b0(void* context = nullptr);                                                 // +0xb0 0x18cd30
    virtual bool vf_d0(Unk_ActionPack* pAp, bool b);                      // +0xd0 0x18c1f0
    virtual void vf_d8();                                                 // +0xd8 0x18d840 (empty)
    virtual void vf_f8(const Unk_CapWeightedAnim* anim, bool notify);      // +0xf8 0x18d440
    virtual void vf_100();                                                // +0x100 0x18d2f0
    virtual bool vf_108();                                                // +0x108 0x18d680
    virtual void vf_110(Unk_ActionPack* pAp, const Unk_CapAnimSimple* pAnim);   // +0x110 0x18cb70
    virtual bool vf_118() const;                                          // +0x118 0x18cc60
    virtual bool vf_120() const;                                          // +0x120 0x18cd10
    virtual bool vf_128() const;                                          // +0x128 0x18cd20

    void sub_018af90(U32 id, Process* pChar, U32 value) const;   // `this` not read
    void sub_018b1a0(Unk_NavCharMoveRecord* pOut);
    static void sub_018c320(BoundFrame* pFrame);
    U32  sub_018d250();
    U32  sub_018d2a0();
    U32  sub_018d3f0();
    U32  sub_018d630();

    U8                  pad_18[8];
    Unk_AnimActionEx    m_action20;   // +0x20 [V] (+0x2c m_instanceId, +0x3c m_1c)
    Unk_CinematicParams m_params;     // +0xc0 [V]
    Unk_NavCharAnimNotify m_notify;   // +0x180 [V]
    U32                 field_198;    // +0x198 [V] 1
    float               field_19c;    // +0x19c [V] -1; phase at which UpdateStatus ends the action [I]
    bool                field_1a0;    // +0x1a0 [V] slot +0x120
    bool                field_1a1;    // +0x1a1 [V] slot +0x128
    bool                field_1a2;    // +0x1a2 [V] set by slot +0xd0
    U8                  pad_1a3[0xd];
};
Unk_CinematicController* sub_018d850();   // 0x18d850 factory: new (0x1b0)

// ---------------------------------------------------------------------------
// script-controller.cpp (TU 199).  Appended by o55-gctl-3.
// ---------------------------------------------------------------------------
#include "unk/state-script.h"   // SsAnimate, Unk_SsAnimateSimple, Unk_SsAnimateRequest

// The script controllers are also NPC controllers: Unk_AnimActionController is their secondary
// base (18-slot secondary vtables vt_1494468, vt_14945b8, vt_1494708 [V]).  o55-gctl-4 merged the
// former separate declaration Unk_AiControllerIf into Unk_AnimActionController (its CtrlVfXX slot
// names avoid SsAnimate's vf_XX placeholders); the base constructor is one 16-byte store [V 0x194730].

// Script controller on a simple (layer-only) animate: vtable vt_1494428 (primary 4 slots,
// secondary at +0xb0), 0xd0 bytes (new 0xd0 in 0x12fd00).  Name INFERRED from the file name.
class Unk_ScriptLayerController : public Unk_SsAnimateSimple, public Unk_AnimActionController
{
public:
    Unk_ScriptLayerController(Process* pOwner, StringId32 layer, bool additive);   // 0x194700
    virtual ~Unk_ScriptLayerController();    // D1 0x195040, D0 0x195050 (empty)
    virtual void UpdateStatus();             // 0x194770 (thunk 0x194780)
    virtual bool CtrlVf60() const;           // 0x194790 (thunk 0x1947b0)

    bool m_started;   // +0xc8 [V] the action's m_bStarted, sampled by UpdateStatus
};

// Script controller on the "base" layer (0x7339d08c): vtable vt_1494508 (primary 20 slots,
// +0x80 pure; secondary at +0x168), 0x190 bytes.  Name INFERRED from the file name;
// GetNpcScriptInfo and HookGetPluggableStateId are assert function names [N].
class Unk_ScriptControllerBase : public SsAnimate, public Unk_AnimActionController
{
public:
    Unk_ScriptControllerBase(Process* pOwner, StringId32 layer);   // 0x1947d0
    virtual ~Unk_ScriptControllerBase();                            // D1 0x1950b0, D0 0x1950c0 (empty)
    virtual Unk_SsAnimatePlayback* vf_38();                         // +0x38 0x194920
    virtual const void* vf_40(bool b);                              // +0x40 0x194a50 (NULL)
    virtual StringId32 HookGetPluggableStateId(const Unk_SsAnimateRequest& req, bool looping);   // +0x48 0x194930
    virtual void UpdateStatus();                                    // +0x88 0x194a60 (thunk 0x194a80)
    virtual bool vf_90() const { return !m_180; }                   // +0x90 0x1950e0
    virtual bool CtrlVf60() const;                                  // +0x98 0x194ab0 (thunk 0x194ac0)

    // Reference returns [I]: the callers do not tail-call them (return attributes differ).
    Process& sub_0194820();                     // *GetOwner() (no callers)
    Unk_SsAnimatePlayback& GetNpcScriptInfo();  // 0x194830 [N]

    bool m_180;   // +0x180 [V] params flag bit 6 of the last request (subclass slot +0x18)
    bool m_181;   // +0x181 [V] slot +0x10 sampled by UpdateStatus
};

// The concrete NPC script controller: vtable vt_1494658, 0x190 bytes (new 0x190 in 0x12fc18).
// Name INFERRED.
class Unk_ScriptController : public Unk_ScriptControllerBase
{
public:
    explicit Unk_ScriptController(Process* pOwner);                 // 0x194ad0
    virtual ~Unk_ScriptController();                                // D1 0x195130, D0 0x195140 (empty)
    virtual bool vf_10();                                           // +0x10 0x195010
    virtual I32  RequestStartAnimation(const Unk_SsAnimateParams& params,
                                       Unk_ProcessHandleRec* pWaitRec, U32 waitPid);   // +0x18 0x194b20
    virtual void vf_20();                                           // +0x20 0x194fc0
    virtual void vf_58();                                           // +0x58 0x194b80
    virtual void vf_60();                                           // +0x60 0x194c80
    virtual bool HookFadeToState(const Unk_SsAnimateRequest& req, StringId32 stateId, bool additive,
                                 const BoundFrame* pApRef, U32* pFadeHandle);   // +0x68 0x194ba0
    virtual bool vf_70();                                           // +0x70 0x194cc0
    virtual U32  vf_78() { return 1; }                              // +0x78 0x195160
    virtual bool vf_80();                                           // +0x80 0x194ff0
};

// TU 879 (no path): m_instanceId = g_1156a40, field_14 = value. [V 0x874e20]
void sub_0874e20(Unk_NavCharAnimNotify* p, U32 value);
// nav-character.cpp (TU 874), not reconstructed.  [V abi]
U32  sub_086a2e0(Unk_NavCharacter* pChar);   // slot +0x120 of (+0x610 slot +0x38)
void sub_086a250(Unk_NavCharacter* pChar, U32 index, U32 a2);   // sets +0x940 when index < +0x990 and slot non-NULL
void sub_0869130(Unk_NavCharacter* pChar);   // nav control (+0x5f8) refresh from +0x110 [I]
void sub_08726f0(Unk_NavCharacter* pChar);   // +0x728 object: slot 0, else slot 1
void sub_0872780(Unk_NavCharacter* pChar);   // +0x728 object: slot 0, then slot 3

// ---------------------------------------------------------------------------
// TU 177 (no path; src/unsorted/tu_0177.cpp).  Appended by o55-gctl-4.  The NPC controller of a
// turret action pack: vtable vt_14921c8 (38 slots, header words at 0x14921b8: 0/1 destructors
// 0x1576f0 / 0x157700; slots 2, 3, 5..7 from TU 881), 0x1a0 bytes (factory 0x157600).
// Class name INFERRED from its behaviour: slot +0x90 accepts only
// Unk_ActionPack::kTurretActionPack, Enter hands the character to weapon/turret.cpp (0x6b0740)
// and slot +0x120 aims at the turret process of the pack.
// ---------------------------------------------------------------------------
class Unk_TurretController : public Unk_ApController
{
public:
    Unk_TurretController();                                   // inlined in the factory 0x157600
    virtual ~Unk_TurretController();                          // 0x1576f0, D0 0x157700
    virtual void CtrlVf20();                                  // +0x20 0x157710
    virtual void UpdateStatus();                              // +0x40 0x157750
    virtual bool CtrlVf60() const;                            // +0x60 0x157810
    virtual bool vf_90(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut);   // +0x90 0x157870
    virtual bool vf_98(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut);   // +0x98 0x157b80
    virtual bool vf_a0(const void* pUnused, Unk_ActionPack* pAp, Unk_CinematicParams* pOut);   // +0xa0 0x157b90
    virtual void Enter(Unk_ActionPack* pAp, const Unk_CinematicParams* pParams);               // +0xa8 0x157ba0
    virtual void vf_b0(void* context = nullptr);                                     // +0xb0 0x157ec0
    virtual void vf_d8();                                     // +0xd8 0x158090 (empty)
    virtual void vf_f8(Process* pTurret);                     // +0xf8 0x1580d0
    virtual void vf_100();                                    // +0x100 0x1582c0
    virtual bool vf_108();                                    // +0x108 0x158370
    virtual void vf_110();                                    // +0x110 0x1583e0
    virtual void vf_118();                                    // +0x118 0x158590
    virtual void vf_120(Process* pTurret);                    // +0x120 0x158740
    virtual bool vf_128();                                    // +0x128 0x158ca0

    AnimAction          m_action18;    // +0x18 [V] (+0x34 m_1c)
    AnimAction          m_action38;    // +0x38 [V] (+0x54 m_1c)
    U64                 pad_58;
    Unk_CinematicParams m_params;      // +0x60 [V] copied from Enter's argument
    U32                 m_hAp;         // +0x120 [V] action pack handle (sub_0898520 / sub_0898540), -1 none
    U8                  pad_124[0xc];
    BoundFrame          m_frame130;    // +0x130 [V] frame of the current anim state (sub_09ce530)
    bool                m_active;      // +0x190 [V] set by Enter, cleared by slot +0xb0 [I name]
    float               field_194;     // +0x194 [V] 0; state of sub_0075980
    U64                 pad_198;
};
Unk_TurretController* sub_0157600();   // 0x157600 factory: new (0x1a0); callers 0x9f2b0, 0x12fb20

// 0x151a114 (.data, owner TU UNRESOLVED; read only by TU 177): pi / 3, the turret yaw range
// [I role]; lea + load. [V]
extern float g_151a114;

// ---------------------------------------------------------------------------
// TU 642 (no path; src/unsorted/tu_0642.cpp).  Appended by o55-gunk-5.  An NPC controller,
// vtable vt_14ca540 (22 slots: 0/1 destructors 0x6640e0 / 0x6640f0; slots 2..7 from TU 881,
// 9..11, 13..15, 17 from TU 177), 0x20 bytes (factory 0x6640b0, registered next to the turret
// controller by 0x9f2b0 / 0x12fb20).  Slot +0x90 plays state 0x4f2b2893 on the base state layer
// with the given object's frame as the ap reference.  Class name and roles INFERRED.
// ---------------------------------------------------------------------------
class Unk_14ca540 : public Unk_AnimActionController
{
public:
    Unk_14ca540() : m_active(false) {}                 // inlined in the factory 0x6640b0
    virtual ~Unk_14ca540();                            // 0x6640e0, D0 0x6640f0
    virtual void UpdateStatus();                       // +0x40 0x664100 (empty)
    virtual bool CtrlVf60() const;                     // +0x60 0x664110 m_active
    virtual U32  CtrlVf80();                           // +0x80 0x664120 0x80000
    virtual void vf_90(NdGameObject* pObj);            // +0x90 0x664130
    virtual void vf_98();                              // +0x98 0x664280 clears m_active
    virtual void vf_a0();                              // +0xa0 0x664290 (empty)
    virtual void vf_a8();                              // +0xa8 0x6642a0 (empty)

    bool m_active;   // +0x18 [V] set by vf_90, cleared by vf_98 [I name]
};
Unk_14ca540* sub_06640b0();   // 0x6640b0 factory: new (0x20); callers 0x9f2b0, 0x12fb20

// Appended by o55-gbeh-6 (behavior-search.cpp, TU 144).  Objects compared (through their GOT
// entries 0x1512bd8 / 0x1512b60) with (+0x600)->+0x10->+0x10, like g_1512f88 in sub_08729f0:
// records of the nav character's state machine [I]; owner TU UNRESOLVED.
extern U8 g_167b288[];
extern U8 g_167b300[];

// Appended by o55-gbeh-7 (behavior-interact-env-move.cpp, TU 154).  corner-controller.cpp (TU 201),
// not reconstructed; declared as free functions on the controller (member form UNRESOLVED).
// [V abi; roles from the strings 'pOutDef' (0x195b40) / 'outDef' (0x196120) and TU 154's use]
struct Unk_MoveCandidate;   // tu_0812.cpp (file-local layout there); 0x100 bytes on TU 154's stack
void sub_07d37c0(Unk_MoveCandidate* p);   // 0x7d37c0 (tu_0812.cpp): BoundFrame, then zeroed
bool sub_0195b40(Unk_CornerController* pCtrl, const Unk_NavCharMoveRecord* pRec, const Unk_ActionPack* pAp,
                 bool checkBothSides, Unk_MoveCandidate* pCand, Unk_CornerEntryDef* pOutDef);   // 0x195b40
bool sub_0196010(Unk_CornerController* pCtrl, const Unk_NavCharMoveRecord* pRec, const Unk_ActionPack* pAp,
                 Unk_MoveCandidate* pCand);                                                     // 0x196010
bool sub_0196120(Unk_CornerController* pCtrl, const Unk_ActionPack* pAp, bool checkBothSides,
                 Unk_CornerEntryDef* pOutDef);                                                  // 0x196120

// nav-character.cpp (TU 874), not reconstructed.  Appended by o55-melee-1 (npc-melee-control.cpp).
// Names from assert/function strings in the image [string-evidence]; parameter roles [I]. [V abi]
void SetLookAtObject(Unk_NavCharacter* pChar, Process* pObj, U32 attachIndex, U32 a);   // 0x86ab30
void DisableLookAt(Unk_NavCharacter* pChar, U32 a);                                    // 0x86adc0
int32_t sub_086a380(Character* pChar);                                                 // 0x86a380 (32-bit result)

// ---- night-a sync-action-controller.cpp ----
// sync-action-controller.cpp (TU 197).  The controller (class file-local there, vtable
// vt_1493fe0, 0x2f0 bytes [V new 0x190cd6]) derives from Unk_AnimActionController and from this
// interface, whose subobject (vptr only) sits at +0x18; its vtable group is 0x14941f0
// (offset-to-top -0x18), slots 0x1494200..0x14942c8.  All 26 slots are overridden by the
// controller (the entries are non-virtual thunks); the interface's own vtable is never emitted
// (no pure-virtual import in the group), so its slots are declared pure [I].  Class and slot
// names are placeholders; signatures from the overriders [V abi] (night-a).
struct Unk_05afd30;   // unk/melee-magnet.h (melee-magnet.cpp TU 576): the member at +0x80
class Unk_SyncActionIf
{
public:
    virtual void SyncVf00(Process* pAction) = 0;   // 0x191d60 (thunk 0x192420)
    virtual void SyncVf08() = 0;                   // 0x191aa0
    virtual void SyncVf10() = 0;                   // 0x191ab0
    virtual void SyncVf18() = 0;                   // 0x191ac0
    virtual Process* SyncVf20() = 0;               // 0x1920d0 the +0x20 handle's process (access-marked)
    virtual Process* SyncVf28() = 0;               // 0x192150 same body as SyncVf20
    virtual Unk_ProcessHandle SyncVf30() const = 0;   // 0x1921d0 the +0x20 handle (rax:rdx)
    virtual bool SyncVf38() const = 0;             // 0x1921e0 the +0x20 handle is live
    virtual bool SyncVf40() = 0;                   // 0x191ad0
    virtual bool SyncVf48() = 0;                   // 0x191d10
    virtual U32  SyncVf50() const = 0;             // 0x191a80 (+0x60) INFERRED: width/sign
    virtual void SyncVf58(U32 value) = 0;          // 0x191a90 (+0x60)
    virtual U32  SyncVf60() const = 0;             // 0x192220 (+0x44)
    virtual U32  SyncVf68() const = 0;             // 0x192230 returns 3
    virtual void SyncVf70() = 0;                   // 0x192240 ++(+0x44), ++(+0x40)
    virtual void SyncVf78() = 0;                   // 0x192250 (+0x44) = 0
    virtual void SyncVf80() = 0;                   // 0x192260
    virtual U32  SyncVf88() const = 0;             // 0x1922a0 (+0x48)
    virtual U32  SyncVf90() const = 0;             // 0x1922b0 (+0x4c)
    virtual bool SyncVf98() const = 0;             // 0x1922c0 (+0x5c)
    virtual void SyncVfa0() = 0;                   // 0x1922d0 (+0x5c) = true
    virtual void SyncVfa8(Process* p) = 0;         // 0x1920b0 handle +0x30 = p
    virtual bool SyncVfb0(Process* p) = 0;         // 0x1922e0
    virtual U32  SyncVfb8() const = 0;             // 0x192400 (+0x78)
    virtual void SyncVfc0() = 0;                   // 0x192210 handle +0x68 cleared
    virtual Unk_05afd30* SyncVfc8() = 0;           // 0x192410 &(+0x80)
};
// 0x190cd0 factory: new (0x2f0).  Callers in npc.cpp (0x9f2b0) and 0x12fb20, 0x133b70.
Unk_AnimActionController* sub_0190cd0();
// ---- end night-a sync-action-controller.cpp ----

// nav-character.cpp (TU 874): the state machine is in one of five action-pack states [V 0x8692f0].
// Declared for hit-reaction.cpp (opus-night).
bool sub_08692f0(const Unk_NavCharacter* p);

#endif // UNK_AI_CONTROLLER_H
