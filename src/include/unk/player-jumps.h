// unk/player-jumps.h: t1ps4/src/game/player/jumps/ (player-climb-jumps.cpp TU 565,
// player-jump.cpp TU 572 and the other jump TUs 566-573), plus the jump base TU 564 (no path).
//
// NOT an original header.  Provisional declarations for the player's jump descriptions: one
// singleton object per jump kind, created by a factory that the TU's static initialiser
// registers with sub_059cde0.  Owner: o55-gply-6.  Others may append; keep edits small.
// Evidence tags: [V] offset read/written as described (address given), [N] name from image
// text (assert / __FUNCTION__ / message strings), [I] inferred.
#ifndef UNK_PLAYER_JUMPS_H
#define UNK_PLAYER_JUMPS_H

#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // BoundFrame, Locator
#include "unk/feature.h"       // Unk_FeatureEdgeRef
#include "unk/gamelib-player.h" // MoveActionController

class Character;
class Process;
struct Unk_DMenu;
class Unk_MoveAction;

// The controller the jump virtuals receive (rsi).  A move action controller (CreateAction
// 0x7f4b40 and 0x7f4cd0 are called on it [V 0x5801ad, 0x580264]) owned by the player (+0x118)
// with at least one more virtual at +0xb0 [V 0x57faba].  Derived class UNRESOLVED; the base is
// MoveActionController (unk/gamelib-player.h; switched from a local view by o55-gmac-1).
class Unk_JumpController : public MoveActionController
{
};

// Jump description interface.  43 virtual slots [V vtables 0x14bf908 (TU 564) and 0x14bfa98
// (TU 565)]; the abstract interface's own vtable is not in the image (its constructor is inline
// and its vtable store is dead).  Slots 0x20 and 0x30 are pure in 0x14bf908 (__cxa_pure_virtual
// 0x1086010).  Default bodies shared by the vtables (TU 564): 0x28 0x57ef10
// (empty), 0x38 0x57ef20 (zero vector), 0x58 0x57ef70 (true), 0x78 0x57ef80 (false), and
// 0x57ef90.. for the later slots.  Unused arguments and types of constant return slots remain inferred.  Data: 0x20 bytes [I] (TU 564's class keeps an object pointer at +0x20).
class Unk_PlayerJump
{
public:
    // Inline constructors [V 0x57f9c5..0x57f9d8, 0x57ed47..0x57ed52, 0x57ed77..0x57ed82]: every
    // derived constructor stores m_pName and m_18 before m_kind and m_0c, so the name is set in the
    // initialiser list and the kind and flags in the body.  The second form takes the +0x0c value
    // (TU 564 0x57ed70 stores it before its own vtable pointer).
    Unk_PlayerJump(int32_t kind, const char* pName) : m_pName(pName), m_18(true) { m_kind = kind; m_0c = 0; }
    Unk_PlayerJump(int32_t kind, int32_t flags, const char* pName) : m_pName(pName), m_18(true)
    {
        m_kind = kind;
        m_0c = flags;
    }
    virtual ~Unk_PlayerJump() {}                                          // +0x00 / +0x08 (inline, empty [V 0x57fa30])

    virtual void     vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);  // +0x10 relocate [V 0x57eda0]
    virtual void     vf_18(Unk_JumpController* pCtrl);                   // +0x18
    virtual void     vf_20(Unk_JumpController* pCtrl) = 0;               // +0x20
    virtual void     vf_28(Unk_JumpController*);                                            // +0x28
    virtual bool     vf_30(Unk_JumpController* pCtrl, const Unk_Vec4& pos, Unk_Vec4* pDir,
                           void** ppEdges, float stick) = 0;             // +0x30 [V 0x57fae0]
    virtual Unk_Vec4 vf_38();                                            // +0x38
    virtual void     vf_40(Unk_JumpController* pCtrl);                   // +0x40
    virtual bool     vf_48();                                            // +0x48
    virtual bool     vf_50();                                            // +0x50
    virtual bool     vf_58();                                            // +0x58
    virtual bool     vf_60();                                            // +0x60
    virtual int32_t  vf_68();                                            // +0x68
    virtual void     GetEdgeData(Unk_FeatureEdgeRef& edge, Locator& edgeLocator);   // +0x70 [N 0x5802e0 assert]
    virtual bool     vf_78();                                            // +0x78
    virtual bool     vf_80();
    virtual bool     vf_88();
    virtual bool     vf_90(Unk_JumpController*, Unk_Vec4);
    virtual Unk_Vec4 vf_98();
    virtual bool     vf_a0();
    virtual bool     vf_a8(void*);
    virtual void     vf_b0(Unk_DMenu*);
    virtual uint32_t vf_b8();
    virtual bool     vf_c0(void** out);
    virtual bool     vf_c8();
    virtual bool     vf_d0();
    virtual bool     vf_d8();
    virtual bool     vf_e0();
    virtual void     vf_e8(Process** target, Locator* ap); // [I] outputs at 0x596020
    virtual bool     vf_f0();
    virtual float    vf_f8();
    virtual bool     vf_100(const Unk_Vec4& from, const Unk_Vec4& to, float scale);
    virtual bool     vf_108(const Unk_Vec4& from, const Unk_Vec4& to, float scale);
    virtual bool     vf_110(const Unk_Vec4& from, const Unk_Vec4& to, float scale);
    virtual bool     vf_118(const Unk_Vec4& from, const Unk_Vec4& to, float scale);
    virtual bool     vf_120(const Unk_Vec4& from, const Unk_Vec4& to, float scale);
    virtual bool     vf_128(const Unk_Vec4& from, const Unk_Vec4& to, float scale);
    virtual bool     vf_130();
    virtual void     vf_138(Unk_JumpController*, const Unk_Vec4&, Unk_Vec4*, void**, float);
    virtual void     vf_140(float);
    virtual Process* vf_148();
    virtual bool     vf_150(Character*, void*);

    int32_t     m_kind;    // +0x08 [V] 0x16 for AutoClimbToLadder [I role: jump kind]
    int32_t     m_0c;      // +0x0c [V] 0
    const char* m_pName;   // +0x10 [V] "AutoClimbToLadder"
    bool        m_18;      // +0x18 [V] true
};

typedef Unk_PlayerJump* (*Unk_PlayerJumpFactory)();

// player-jump.cpp (TU 572): append a factory to the table g_15f7900 (count g_15f7b00).  [V 0x59cde0]
void sub_059cde0(Unk_PlayerJumpFactory factory);

// ---- player-climb-jumps.cpp (TU 565) ----
// Edge / circle test in the XZ plane (see the definition).  Callers 0x580fd0, 0x5928c0.
bool sub_057f1f0(const Unk_FeatureEdgeRef* pEdge, const Unk_Vec4* pCenter, const Unk_Vec4* pDir,
                 Unk_Vec4* pOut, float radius, float maxAngleDeg);
// Called by player.cpp 0x4a67d0 (debug drawing compiled out, see the definition).
void sub_057f610(Character* pPlayer);
// Get / set of the TU's id g_15f7840 (0xac7c61f2 after static initialisation).  No callers or
// table references found [V]; role UNRESOLVED.
uint32_t sub_057f5f0();
void     sub_057f600(uint32_t id);
// The AutoClimbToLadder jump singleton, stored by its factory 0x57f9a0 [V 0x57fa0f].
extern Unk_PlayerJump* g_15f77f8;
// 16 bytes zeroed by the TU's static initialiser [V 0x580435]; no other reference found.  Type
// UNRESOLVED (a vector-sized object).
extern Unk_Vec4 g_15f7810;

// Cone half-angle in degrees read by sub_057f610 [V 0x57f722].  Owner TU UNRESOLVED (.data).
extern float g_15202f0;

// ---- TU 479 (no path; not reconstructed) ----
// Edge search for a jump: reads a count (+0x00) and an array (+0x08) from pEdges, writes the
// frame and the edge on success.  Prototype from abi 0x496b10 and the call at 0x57fcb4; roles [I].
bool    sub_0496b10(void* pEdges, const Locator& loc, BoundFrame* pFrame, Unk_FeatureEdgeRef* pEdge,
                    float f0, float f1);
// Locator adjusted to an edge (sret; the locator is passed by value, the caller copies it
// [V 0x58033b]).  [V abi 0x495670]
Locator sub_0495670(Locator loc, const Unk_FeatureEdgeRef* pEdge);

// Appended by o55-gply-7 (cover-ap-tracker.cpp 0x43b470): player-jump.cpp (TU 572), not
// reconstructed.  The four vectors and the up vector arrive by value (hidden copies), the result
// point through pOut, the angle (45.0 at the caller) in xmm0; bool in al.  Roles [I]. [V abi]
bool sub_059bc50(Unk_Vec4 a, Unk_Vec4 b, Unk_Vec4 c, Unk_Vec4 d, Unk_Vec4* pOut, Unk_Vec4 up, float angle);

// player-climb-jumps-new.cpp (TU 568, not reconstructed); appended by o55-gply-9 for throw-arc.cpp.
// Anim track of animId (sret, 0x20 bytes); *ppCache holds the anim entry looked up last (reused
// when its +8 equals animId) [V 0x588de1..0x588e18].  Roles [I].
struct Unk_AnimTrack;   // unk/anim-layer.h
class Character;
Unk_AnimTrack sub_0588dc0(Character* pChar, uint32_t animId, Unk_AnimTrack* pTrack, void** ppCache);   // 0x588dc0

#endif // UNK_PLAYER_JUMPS_H
