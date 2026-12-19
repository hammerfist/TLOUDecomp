// Shared provisional declarations for gamelib/gameplay (TUs 783-822): the game-object
// class hierarchy (NdLocatableObject -> NdGameObject -> NdDrawableObject -> ...).
// NOT an original header.  Owner: recon-obj (Phase 3d).  See docs/subsystems/gamelib-gameplay.md.
//
// Evidence tags: [V] seen in the machine code (address given); [N] name from a string in the
// image (type-registration records built by sub_0beb8e0, state records built by sub_001b9a0,
// assert / __FUNCTION__ text); [I] inferred.
//
// Class names and parents are [N]: each comes from the class's type-registration record
// (name, SID, factory, heap size, SID of the parent name).  Every other name in this file is a
// placeholder unless tagged otherwise.
//
// Virtual slots are named vf_<byte offset from the vptr> exactly like Process (unk/process.h).
// Each declaration carries the slot offset and the implementation this class's vtable holds.
// Signatures of the slots a class introduces were derived from `tlou.py abi` over every
// implementation of the slot in every descendant vtable in the image: parameter counts are
// lower bounds and the types (U64 / float) are placeholders [I].  Integer and float parameters
// are listed ints-first; under SysV that assigns the same registers as any interleaving.
// Implementations at 0x36600..0x36650 (TU 28) and 0x38440..0x388b0 (TU 31) are inline
// functions from a shared header that the linker took from those earlier TUs.
//
// Rules for editing (several agents work on these TUs at the same time):
//   * re-read this file immediately before every edit and edit only small regions;
//   * virtual signatures: placeholders from the abi pass.  Corrections must change the
//     base declaration and every override together (grep `::vf_<off>(` in src/), and the
//     build must keep its MATCH set.  Applied so far: vf_340 / vf_348 / vf_350 return
//     void.  Pending, evidence-backed proposals: docs/subsystems/gamelib-gameplay.md;
//   * data members: every class ends in an m_unk_<off> pad array that reaches the class's
//     data size (from its constructor / factory); add fields only by splitting a pad
//     array so every later offset stays the same; never rename or remove a member someone
//     else added; a member's type may only change to one of the same size and alignment;
//   * the owner of a class (list below) curates its fields; others may add a field they
//     have [V] evidence for, following the rules above;
//   * Itanium tail-padding reuse: a derived class's members start at the parent's data size
//     (dsize), so a pad array must end exactly at that offset.
//
// Class ownership (TU of the class's constructor / factory):
//   NdLocatableObject, NdLocatableSnapshot ............ TU 809 (no path)
//   NdGameObject, NdGameObjectSnapshot ................. TU 818 nd-game-object.cpp
//   NdDrawableObject ................................... TU 783 nd-drawable-object.cpp
//   NdSimpleObject, NdSimpleObjectLarge ................ TU 795 nd-simple-object.cpp
//   NdAttachableObject ................................. TU 813 nd-attachable-object.cpp
//   NdMultiAttachable .................................. TU 823 (outside this batch; slots only)
//   NdRigidBodyObject .................................. TU 805 (no path)
//   SimplePhysicsObject ................................ TU 798 (no path)
//   Character .......................................... TU 801 character.cpp
//   NdProcessRagdoll ................................... TU 793 nd-process-ragdoll.cpp
//   ProcessPhysRope .................................... TU 808 process-phys-rope.cpp
//   ProcessCharCloth ................................... TU 819 process-char-cloth.cpp
//   NdBgAnimObject ..................................... TU 820 nd-bg-anim-object.cpp
//   NdBuoyantObject .................................... TU 822 nd-buoyant-object.cpp
//   ParticleSpawner .................................... TU 785 particle-spawner.cpp
//   WaterfallEffectSpawner ............................. TU 815 (no path)
//   ParticleMultiSpawner ............................... TU 816 particle-multi-spawner.cpp
#ifndef UNK_GAME_OBJECT_H
#define UNK_GAME_OBJECT_H

#include "unk/attach-index.h"   // g_115ae20
#include <stddef.h>
#include <stdint.h>
#include "unk/simd-vec.h"  // Unk_Vec4
#include "unk/process-handle.h"
#include "unk/process.h"   // Process, U8..U64, I64, StringId32, Unk_ProcessSpawnInfo, Unk_Event
#include "unk/bound-frame.h"   // BoundFrame, Unk_Binding, Locator, RigidBody (NdLocatableObject, recon-obj-b)

class ProcessSnapshot;
class EntitySpawner;
class Unk_SsAnimateSimple;   // unk/state-script.h (TU 763)

// Particle reference of the particle manager g_16970f0 (functions 0x8cxxxx): {pointer,
// generation}, returned in rax:edx.  Layout-identical to the private copy in
// src/shared/gamelib/script/nd-script-funcs.cpp (recon-obj-f, TU 785).
struct Unk_CastJob;                       // ray / sphere cast job (TU 948; private definition in nd-phys-script-funcs.cpp)
void sub_0935bc0(Unk_CastJob* job);       // ray-cast job constructor [I]
void sub_0927c10(Unk_CastJob* job);       // job release (destructor) [I]

struct Unk_ParticleRef
{
    void* m_p;     // +0x00 [V]
    U32   m_gen;   // +0x08 [V]
    Unk_ParticleRef() : m_p(NULL), m_gen(0) {}   // [V] new[] in 0x7da8b0 zeroes each element in a loop
};

// ===========================================================================
// Class hierarchy (vtable slots generated from the image, fields per owner)
// ===========================================================================

// NdLocatableObject: vtable vt_14e06e0 (58 slots), parent Process.
class NdLocatableObject : public Process
{
public:
    NdLocatableObject();                                         // 0x7cd740 [N: DB name]; Process(), BoundFrame(), +0x130/+0x138 = 0
    virtual ~NdLocatableObject();                             // +0x000 D1 0x07cd790, +0x008 D0 0x07cd7a0
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07cd8e0
    virtual U32 vf_80();                                         // +0x080 0x07cd7c0
    virtual void vf_128();                                       // +0x128 0x07ce0e0
    virtual U64 vf_138();                                        // +0x138 0x0036600
    virtual void vf_140(EntitySpawner* pSpawner);                // +0x140 0x0036610
    virtual ProcessSnapshot* vf_170();                           // +0x170 0x07cd8a0
    virtual void RefreshSnapshot(ProcessSnapshot* pSnapshot);    // +0x178 0x07cd7e0
    // --- slots introduced by NdLocatableObject (signatures: abi lower bounds over all overrides [I]) ---
    virtual void vf_180(U64 a1);                                 // +0x180 0x07cdcf0
    virtual void vf_188();                                       // +0x188 0x0036620 bare ret [V]
    virtual U32 vf_190();                                        // +0x190 0x07cdff0
    virtual void vf_198(float f1);                               // +0x198 0x0036630
    virtual float vf_1a0();                                      // +0x1a0 0x0036640
    virtual void vf_1a8(U64 a1);                                 // +0x1a8 0x07cdb00
    virtual void vf_1b0(U64 a1);                                 // +0x1b0 0x07cdf50
    virtual void vf_1b8(U64 a1, U64 a2);                         // +0x1b8 0x07cdf30
    virtual void vf_1c0(U64 a1, U64 a2, U64 a3);                 // +0x1c0 0x07cdf40
    virtual void vf_1c8();                                       // +0x1c8 0x0036650

    // Fields (recon-obj-b, TU 809).  Names are [I].
    U64            field_c8;         // +0xc8 UNRESOLVED: never touched by the TU 809 code (alignment gap before the BoundFrame?)
    BoundFrame     m_boundFrame;     // +0xd0 [V] built by the ctor; every TU 809 locator setter writes it, then calls vf_1c8
    EntitySpawner* m_pSpawner;       // +0x130 [V] vf_138 / vf_140 (0x36600 / 0x36610); set by vf_60 from spawn info +0x58 unless spawner flag 0x800
    StringId32     m_bindSpawnerId;  // +0x138 [V] m_nameId of the bind spawner (vf_60: spawn info +0x70) or of the bound-to process's spawner (vf_1a8)

    // Non-virtual members (TU 809; roles [I]).
    void        sub_07cdd90(const Locator& locWs);     // 0x7cdd90 SetLocatorWs + vf_1c8 (64 callers)
    void        sub_07cddc0(const BoundFrame& frame);  // 0x7cddc0 set m_boundFrame + vf_1c8
    void        sub_07cddf0(const Locator& locPs);     // 0x7cddf0 set m_boundFrame.m_loc (parent space) + vf_1c8
    void        sub_07cde20(const Unk_Vec4& posWs);    // 0x7cde20 set world position + vf_1c8
    void        sub_07cde50(const Unk_Vec4& posPs);    // 0x7cde50 set parent-space position + vf_1c8
    void        sub_07cde70(const Unk_Vec4& deltaWs);  // 0x7cde70 move by a world offset + vf_1c8
    void        sub_07cded0(const Unk_Vec4& rotWs);    // 0x7cded0 set world rotation + vf_1c8
    void        sub_07cdf00(const Unk_Vec4& rotPs);    // 0x7cdf00 set parent-space rotation + vf_1c8
    RigidBody*  sub_07cdf20() const;                   // 0x7cdf20 bound rigid body (51 callers)
    Unk_Binding sub_07cdf80() const;                   // 0x7cdf80 binding part of m_boundFrame (sret)
    Process*    sub_07cdfc0() const;                   // 0x7cdfc0 process owning the bound body
    // Data size is 0x13c, sizeof 0x140 [V: ctor 0x7cd740 writes up to +0x138 (U32); NdGameObject's
    // ctor 0x7dc050 stores a qword at +0x13c] -- derived members start at +0x13c (recon-obj-a).
};

// NdLocatableSnapshot: snapshot of NdLocatableObject.  Type record "NdLocatableSnapshot"
// (parent "ProcessSnapshot", size 0xd0) [N]; vtable 0x1480540 holds only the ProcessSnapshot
// slots.  Owner recon-obj-b (TU 809).
class NdLocatableSnapshot : public ProcessSnapshot
{
public:
    // Inline in the factory 0x7ce010 [V]: ProcessSnapshot(owner, SID("NdLocatableSnapshot")),
    // the BoundFrame through its second constructor 0xa7b8e0, +0xc0 / +0xc8 = 0.
    explicit NdLocatableSnapshot(Process* pOwner)
        : ProcessSnapshot(pOwner, StringToStringId("NdLocatableSnapshot", true)), m_boundFrame(0)
    {
        m_pSpawner = NULL;
        m_bindSpawnerId = 0;
    }

    // Added by recon-obj-a: NdGameObjectSnapshot's factory 0x7dc870 runs this same inline
    // constructor with its own type id (SID "NdGameObjectSnapshot") [V].
    NdLocatableSnapshot(Process* pOwner, StringId32 typeId)
        : ProcessSnapshot(pOwner, typeId)
    {
        m_pSpawner = NULL;
        m_bindSpawnerId = 0;
    }

    U64            pad_58;           // +0x58
    BoundFrame     m_boundFrame;     // +0x60 [V] copy of the owner's m_boundFrame (RefreshSnapshot 0x7cd7e0)
    EntitySpawner* m_pSpawner;       // +0xc0 [V] owner +0x130
    StringId32     m_bindSpawnerId;  // +0xc8 [V] owner +0x138
};

// NdGameObjectSnapshot: snapshot of NdGameObject.  Type record "NdGameObjectSnapshot" (g_1646308,
// parent "NdLocatableSnapshot", size 0x130) [N]; vtable 0x14e1b60 overrides slot 0 (0x7dca10).
// Owner recon-obj-a (TU 818).  Fields [V] from the factory 0x7dc870 and RefreshSnapshot 0x7dcac0 /
// vf_00 0x7dca10; roles [I].
class NdGameObjectSnapshot : public NdLocatableSnapshot
{
public:
    explicit NdGameObjectSnapshot(Process* pOwner);           // inline in the factory 0x7dc870
    // Added by o55-gagt-1: the same inline constructor with the derived snapshot's type id, as
    // inlined in NpcSnapshot::NpcSnapshot 0xc6a80 (stores +0xc0..+0x118 as above) [V].
    NdGameObjectSnapshot(Process* pOwner, StringId32 typeId)
        : NdLocatableSnapshot(pOwner, typeId)
    {
        field_d0 = _mm_setzero_ps();
        field_e0 = 0;
        field_f0 = _mm_setzero_ps();
        field_100 = 0;
        field_104 = 0;
        field_108 = NULL;
        field_118 = NULL;
    }
    virtual U32 vf_00(Process* pOwner);                         // 0x7dca10 refresh from the owner

    U32       pad_cc;
    Unk_Vec4  field_d0;     // +0xd0 [V] bounding sphere (anim data ->+0xf0->+0x20), else locator position with w = 1
    U32       field_e0;     // +0xe0 [V] owner vf_250()
    U32       pad_e4[3];
    Unk_Vec4  field_f0;     // +0xf0 [V] owner field_230
    U8        field_100;    // +0x100 [V] owner field_178
    U8        pad_101[3];
    U32       field_104;    // +0x104 [V] owner vf_260()
    void*     field_108;    // +0x108 [V] owner field_260
    U32       field_110;    // +0x110 [V] owner field_144
    U32       pad_114;
    void*     field_118;    // +0x118 [V] owner field_158
    U64       field_120;    // +0x120 [V] owner vf_4a8() (rax read although the slot is declared void [I])
    bool      field_128;    // +0x128 [V] owner field_150 != NULL
    U8        pad_129[7];
};

// phys-fx.cpp (TU 954): phys-fx set of a look / a skeleton id, NULL without one.
const void* sub_0933eb0(StringId32 id);
const void* sub_0933f00(StringId32 id);

// NdGameObject: vtable vt_14e14c0 (201 slots), parent NdLocatableObject.
class NdGameObject : public NdLocatableObject
{
public:
    NdGameObject();                                              // 0x7dc050 [N: DB name]; ends by calling vf_3a8
    virtual ~NdGameObject();                                  // +0x000 D1 0x07dc220, +0x008 D0 0x07dc850
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x07e1400
    virtual void vf_58();                                        // +0x058 0x07e9fb0
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07dcc60
    virtual I32 vf_68(Unk_ProcessSpawnInfo* pInfo);              // +0x068 0x07debb0
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x07df110
    virtual U32 vf_80();                                         // +0x080 0x07dc210
    virtual void vf_88();                                        // +0x088 0x07e8050
    virtual void vf_98();                                        // +0x098 0x07e7a80
    virtual void vf_a0();                                        // +0x0a0 0x07e7b00
    virtual void vf_c0(Unk_Event* pEvent, bool a2);              // +0x0c0 0x07e0380
    virtual void ChangeParentProcess(Process* pNewParent);       // +0x0c8 0x07e61e0
    virtual void vf_e0();                                        // +0x0e0 0x07e2a90
    virtual U64 vf_f0();                                         // +0x0f0 0x07e7b60
    virtual U64 vf_f8();                                         // +0x0f8 0x07e7bf0
    virtual U64 vf_100();                                        // +0x100 0x07e7c80
    virtual U64 vf_108();                                        // +0x108 0x07e7d00
    virtual U64 vf_110();                                        // +0x110 0x07e7d80
    virtual void vf_118(void* pStream);                          // +0x118 0x07e3ce0
    virtual void vf_120(void* pStream);                          // +0x120 0x07e3d00
    virtual void vf_128();                                       // +0x128 0x07e9920
    virtual void vf_130(char* buf, int size);                    // +0x130 0x07e7ef0
    virtual void vf_148(char* flagsOut);                         // +0x148 0x07e97d0
    virtual void vf_158();                                       // +0x158 0x07e1860
    virtual void vf_168(const char* pMessage);                   // +0x168 0x07e0430
    virtual ProcessSnapshot* vf_170();                           // +0x170 0x07dc9f0
    virtual void RefreshSnapshot(ProcessSnapshot* pSnapshot);    // +0x178 0x07dcac0
    virtual void vf_1b8(U64 a1, U64 a2);                         // +0x1b8 0x07e55b0
    virtual void vf_1c0(U64 a1, U64 a2, U64 a3);                 // +0x1c0 0x07e5610
    // --- slots introduced by NdGameObject (signatures: abi lower bounds over all overrides [I]) ---
    virtual bool vf_1d0();                                       // +0x1d0 0x0038440
    virtual void vf_1d8();                                       // +0x1d8 0x07e0540 GoToInitialScriptState
    virtual U32 vf_1e0(U64 a1);                                  // +0x1e0 0x07deb60
    virtual U64 vf_1e8();                                        // +0x1e8 0x0038450
    // +0x1f0 locator for an interactor {pWho, whoId}, returned by value (sret rdi; overrides 0x2d0df0,
    // 0x2de950, 0x66a170 read rdx / ecx; caller 0x2d329c..0x2d32b2) [V]; argument roles [I].
    virtual Locator vf_1f0(Unk_ProcessHandleRec* pWho, U32 whoId);   // +0x1f0 0x0038460
    virtual void vf_1f8();                                       // +0x1f8 0x0038480
    virtual void vf_200();                                       // +0x200 0x0038490
    virtual U64 vf_208();                                        // +0x208 0x00384a0
    virtual U32 vf_210();                                        // +0x210 0x00384b0
    virtual bool vf_218();                                       // +0x218 0x00384c0
    virtual bool vf_220();                                       // +0x220 0x00384d0
    virtual void vf_228();                                       // +0x228 0x07e7aa0
    virtual void vf_230();                                       // +0x230 0x07e0600 DisableAnimation
    virtual void vf_238();                                       // +0x238 0x07e1110
    virtual void vf_240();                                       // +0x240 0x07e1190
    virtual void vf_248();                                       // +0x248 0x07e1250
    virtual bool vf_250();                                       // +0x250 0x00384e0
    virtual U64 vf_258(U64 a1, U64 a2);                          // +0x258 0x07e13a0
    virtual U32 vf_260();                                        // +0x260 0x008c2b0
    virtual U32 vf_268();                                        // +0x268 0x07e13c0
    virtual U32 vf_270();                                        // +0x270 0x07e13d0
    virtual U32 vf_278();                                        // +0x278 0x00384f0
    virtual U32 vf_280();                                        // +0x280 0x0038500
    virtual void vf_288();                                       // +0x288 0x07e4390
    virtual void vf_290(struct Unk_MeshRes* pGeo);               // +0x290 0x0038510 (empty in the base); called with
                                                                 // a mesh being logged out (TU 318 0x27cc9f, opus-night)
    virtual void vf_298(U64 a1, U32 a2);                         // +0x298 0x07e44c0
    virtual void vf_2a0(U64 a1, U64 a2, U64 a3, U32 a4);         // +0x2a0 0x07e4570
    virtual void vf_2a8(float f1);                               // +0x2a8 0x0038520
    virtual void vf_2b0(U64 a1);                                 // +0x2b0 0x0038530
    virtual void vf_2b8(U64 a1);                                 // +0x2b8 0x0038540
    virtual U32 vf_2c0(U32* pErr);                               // +0x2c0 0x07e1a60 skeleton id (tail GetSkeletonId) [V]
    virtual U32 vf_2c8(U64 a1, U64 a2, U64 a3, U64 a4);          // +0x2c8 0x07e2990
    virtual U64 vf_2d0();                                        // +0x2d0 0x0038550
    virtual U32 vf_2d8();                                        // +0x2d8 0x0038560
    virtual bool vf_2e0();                                       // +0x2e0 0x07e2130
    virtual bool vf_2e8(U64 a1);                                 // +0x2e8 0x07e2220
    virtual bool vf_2f0(U64 a1);                                 // +0x2f0 0x07e21c0
    virtual void vf_2f8(U64 a1);                                 // +0x2f8 0x07e2810
    virtual U64 vf_300();                                        // +0x300 0x0038570
    virtual U64 vf_308();                                        // +0x308 0x0038580
    virtual U64 vf_310();                                        // +0x310 0x0038590
    virtual void vf_318(U64 a1);                                 // +0x318 0x00385a0
    virtual U64 vf_320();                                        // +0x320 0x00385c0
    virtual U64 vf_328();                                        // +0x328 0x00385f0
    virtual U32 vf_330(U64 a1);                                  // +0x330 0x0038620
    virtual bool vf_338();                                        // +0x338 0x0043f40
    virtual void vf_340();                                          // +0x340 0x07e2ac0
    virtual void vf_348();                                          // +0x348 0x07e2ad0
    virtual void vf_350();                                          // +0x350 0x07e2b10
    virtual void vf_358();                                       // +0x358 0x07e3b70
    virtual U32 vf_360(U64 a1);                                  // +0x360 0x07e3ba0
    virtual bool vf_368();                                       // +0x368 0x07e3d20
    virtual U64 vf_370();                                        // +0x370 0x07e3dc0
    virtual void vf_378(U64 a1);                                 // +0x378 0x07e3de0
    virtual U32 vf_380(U64 a1);                                  // +0x380 0x07e4a00
    virtual U64 vf_388();                                        // +0x388 0x0038630
    virtual void vf_390(U32 a1);                                 // +0x390 0x07e5330
    virtual U32 vf_398();                                        // +0x398 0x0038640
    virtual void vf_3a0();                                       // +0x3a0 0x0038650
    virtual const void* vf_3a8();                                // +0x3a8 0x07e51c0
    virtual U32 vf_3b0();                                        // +0x3b0 0x0038660
    virtual void vf_3b8(U8 a1);                                 // +0x3b8 0x07e62d0
    virtual void vf_3c0(U64 a1, U64 a2);                         // +0x3c0 0x07eb190
    virtual void vf_3c8(U64 a1);                                 // +0x3c8 0x07eb240
    virtual U32 vf_3d0();                                        // +0x3d0 0x0038670
    virtual U32 vf_3d8();                                        // +0x3d8 0x0038680
    virtual bool vf_3e0();                                       // +0x3e0 0x0038690 bool: callers test al [V 0x2ce927]
    virtual bool vf_3e8();                                       // +0x3e8 0x00386a0 bool [V 0x2ce93f]
    virtual bool vf_3f0();                                       // +0x3f0 0x00386b0 (bool [V]: callers test al, PushObject 0x2e9580 sets al; o55-gint-1)
    virtual void vf_3f8();                                       // +0x3f8 0x00386c0
    virtual void vf_400();                                       // +0x400 0x00386d0
    virtual void vf_408(U64 a1);                                 // +0x408 0x07e7510
    virtual U64 vf_410();                                        // +0x410 0x07e3b90
    virtual RigidBody* vf_418(U32 a1);                           // +0x418 0x07e5470
    virtual U32 vf_420();                                        // +0x420 0x00386e0
    virtual void vf_428();                                       // +0x428 0x07eb2c0
    virtual void vf_430();                                       // +0x430 0x07eb300
    virtual U64 vf_438();                                        // +0x438 0x07e54f0
    virtual U64 vf_440();                                        // +0x440 0x00386f0
    virtual void vf_448();                                       // +0x448 0x07e7740
    virtual void vf_450();                                       // +0x450 0x07e7780
    virtual bool vf_458(U64 a1, U32 a2, float f1);               // +0x458 0x07e79a0
    virtual U32 vf_460();                                        // +0x460 0x07e2a50
    virtual U32 vf_468();                                        // +0x468 0x0038700
    virtual void vf_470(U64 a1);                                 // +0x470 0x07e62e0
    virtual U32 vf_478(U64 a1);                                  // +0x478 0x07e6310
    virtual bool vf_480(U64 a1);                                 // +0x480 0x07e6340 (bool: every override returns in al [BOOLVF])
    virtual bool vf_488(U64 a1);                                 // +0x488 0x07e63a0
    virtual bool vf_490(U64 a1);                                 // +0x490 0x07e63d0
    virtual bool vf_498();                                        // +0x498 0x0038710
    virtual U32 vf_4a0();                                        // +0x4a0 0x0038720
    virtual void vf_4a8();                                       // +0x4a8 0x0038730
    virtual U32 vf_4b0();                                        // +0x4b0 0x07e6400
    virtual U64 vf_4b8();                                        // +0x4b8 0x07e6420
    virtual bool vf_4c0();                                       // +0x4c0 0x0038740; bool: test al (0x7e7ad3), mov al,1 (0x43f60)
    virtual U32 vf_4c8();                                        // +0x4c8 0x07deba0
    virtual U32 vf_4d0();                                        // +0x4d0 0x0038760
    virtual void vf_4d8(U64 a1);                                 // +0x4d8 0x0038770
    virtual U32 vf_4e0();                                        // +0x4e0 0x0038780
    virtual U32 vf_4e8();                                        // +0x4e8 0x0038790
    virtual U32 vf_4f0();                                        // +0x4f0 0x00387a0
    virtual U32 vf_4f8(U64 a1);                                  // +0x4f8 0x00387b0
    virtual void vf_500();                                       // +0x500 0x07eb280
    virtual U32 vf_508();                                        // +0x508 0x0043f70
    virtual void vf_510(U64 a1);                                 // +0x510 0x00387d0
    virtual void vf_518(U64 a1, float f1, float f2);             // +0x518 0x00387e0
    virtual void vf_520(U64 a1, U64 a2);                         // +0x520 0x00387f0
    virtual void vf_528(U64 a1, U64 a2, U64 a3, U64 a4);         // +0x528 0x0038800
    virtual U32 vf_530(U64 a1, U64 a2, float f1, float f2, float f3); // +0x530 0x0038810
    virtual void vf_538();                                       // +0x538 0x0038820
    virtual bool vf_540();                                       // +0x540 0x0038830
    virtual bool vf_548();                                       // +0x548 0x0038840
    virtual bool vf_550();                                        // +0x550 0x0038850
    virtual bool vf_558();                                       // +0x558 0x0038860 (bool [V]: PushObject 0x2d6b60 sets al; o55-gint-1)
    virtual bool vf_560(U64 a1);                                 // +0x560 0x0038870 (bool [V]: PushObject 0x2d6bd0; o55-gint-1)
    virtual bool vf_568();                                       // +0x568 0x0038880 (bool [V]: PushObject 0x2d6e40; o55-gint-1)
    virtual U32 vf_570(U64 a1, U64 a2, U64 a3);                  // +0x570 0x0038890
    virtual U64 vf_578();                                        // +0x578 0x00388a0
    virtual void vf_580(U32 a1, float f1, float f2);             // +0x580 0x07ea3c0
    virtual bool vf_588();                                        // +0x588 0x07eb320
    virtual void vf_590();                                       // +0x590 0x07e8060
    virtual void vf_598();                                       // +0x598 0x07e9870
    virtual void vf_5a0();                                       // +0x5a0 0x07e7e50
    virtual void vf_5a8(U64 a1, U64 a2, U64 a3, float f1, float f2); // +0x5a8 0x00388b0
    virtual void vf_5b0(U64 a1, U64 a2, float f1);               // +0x5b0 0x00388c0
    virtual void vf_5b8();                                       // +0x5b8 0x07e99b0 ProcessUpdateInternal
    virtual U64 vf_5c0(U64 a1);                                  // +0x5c0 0x07e1d90
    virtual U32 vf_5c8(U64 a1);                                  // +0x5c8 0x07e1eb0
    virtual U32 vf_5d0(U64 a1);                                  // +0x5d0 0x07e1fc0
    virtual U32 vf_5d8(U64 a1);                                  // +0x5d8 0x07e20b0
    virtual U32 vf_5e0(U64 a1, U64 a2);                          // +0x5e0 0x07e2290
    virtual void vf_5e8();                                       // +0x5e8 0x07e26c0
    virtual bool vf_5f0(U64 a1);                                 // +0x5f0 0x07e7710
    virtual void vf_5f8(U64 a1);                                 // +0x5f8 0x00388d0
    virtual void vf_600(U64 a1, U64 a2, U64 a3);                 // +0x600 0x07e6a60
    virtual void vf_608(U64 a1);                                 // +0x608 0x07e7130
    virtual void vf_610(U32 a1);                                 // +0x610 0x07ea270 AddAmbientOccludersToDrawControl
    virtual Locator vf_618();                                    // +0x618 0x07ea3a0 sret Locator (also 0x2ddc00) [V]
    virtual bool vf_620();                                        // +0x620 0x00388e0
    virtual U64 vf_628();                                        // +0x628 0x00388f0
    virtual bool vf_630(U64 a1);                                // +0x630 0x0038900
    virtual U32 vf_638();                                        // +0x638 0x0038910
    virtual void vf_640();                                       // +0x640 0x07e3ec0

    // --- data, owner recon-obj-a (TU 818).  Offsets [V] from the constructor 0x7dc050 (stores
    // up to +0x3b0; NdDrawableObject's constructor 0x7a7210 starts at +0x3b8) and the
    // destructor 0x7dc220.  Roles [I] unless tagged.
    U32       field_13c;      // +0x13c [V] 4 (ctor qword store 0x100000004 covers +0x13c/+0x140)
    U32       field_140;      // +0x140 [V] 1
    union {
        U32   field_144;      // +0x144 [V] flag word; snapshot copies it (0x7dcac0)
        U8    field_144b[4];  //        bytes +0x145..+0x147 are tested one by one
    };
    void*     field_148;      // +0x148 [V] draw control: +0x18 array of 0x210-byte mesh entries, +0x20 count; destroyed by sub_0acd990
    void*     field_150;      // +0x150 [V] returned by sub_07dcc00 (anim control [I])
    void*     field_158;      // +0x158 [V] returned by sub_07dcab0; ->+0xf0->+0x20 bounding sphere; freed into the pool g_172ad80
    void*     field_160;      // +0x160 [V] 0
    void*     field_168;      // +0x168 [V] 0
    void*     field_170;      // +0x170 [V] 0
    U8        field_178;      // +0x178 [V] 0xff; snapshot copies it
    U8        pad_179[7];
    U64       field_180;      // +0x180 [V] 0
    U64       field_188;      // +0x188 [V] 0
    U32       field_190;      // +0x190 [V] 0
    U32       field_194;      // +0x194 [V] 0
    void*     field_198;      // +0x198 [V] 0
    Unk_Vec4  field_1a0;      // +0x1a0 [V] (0,0,0,1)
    Unk_Vec4  field_1b0;      // +0x1b0
    Unk_Vec4  field_1c0;      // +0x1c0
    U32       field_1d0;      // +0x1d0 [V] -1
    U8        field_1d4;      // +0x1d4
    U8        pad_1d5[3];
    void*     field_1d8;      // +0x1d8
    U32       field_1e0[4];   // +0x1e0 [V] 0
    U32       field_1f0;      // +0x1f0
    U8        field_1f4;      // +0x1f4
    U8        pad_1f5[3];
    U32       field_1f8;      // +0x1f8
    U32       field_1fc;      // +0x1fc
    U32       field_200;      // +0x200
    U32       field_204;      // +0x204
    U32       field_208;      // +0x208
    U32       field_20c;      // +0x20c [V] 0; released by sub_08e4280 in the destructor
    void*     field_210;      // +0x210 [V] composite body (DestroyCompositeBody 0x91c7d0, then deleted)
    U64       field_218;      // +0x218
    Unk_Vec4  field_220;      // +0x220 [V] (FLT_MAX x4)
    Unk_Vec4  field_230;      // +0x230 [V] 0; snapshot copies it
    Unk_Vec4  field_240;      // +0x240 [V] (FLT_MAX x4)
    Unk_Vec4  field_250;      // +0x250 [V] 0
    void*     field_260;      // +0x260 [V] 0; unregistered from g_167b450 by sub_0887c50 in the destructor
    U64       field_268;      // +0x268 [V] 0
    U64       field_270;      // +0x270 [V] nav-poly handle (8 bytes; the ctor zeroes it as u16,u16,u32)
    void*     field_278;      // +0x278 [V] 0; released by sub_08a15a0(p, this)
    U32       field_280;      // +0x280 [V] initialised by sub_0898520(&field_280, 0); list head via sub_0898540
    U32       field_284;      // +0x284
    U8        field_288[0x28]; // +0x288 [V] object built by sub_076e9c0
    U8        field_2b0[0x10]; // +0x2b0 [V] object built by sub_078aff0
    U64       field_2c0;      // +0x2c0 [V] 0
    void*     field_2c8;      // +0x2c8 [V] 0; released by sub_07fe060(p, this)
    U32       field_2d0;      // +0x2d0
    U32       pad_2d4;
    U64       field_2d8;      // +0x2d8 [V] 0
    U64       field_2e0;      // +0x2e0 [V] 0
    void**    field_2e8;      // +0x2e8 [V] 0; 8 pointers released into g_1622210 by the destructor
    U8        field_2f0;      // +0x2f0 [V] 0x20
    U8        field_2f1;      // +0x2f1
    U8        pad_2f2[6];
    void*     field_2f8;      // +0x2f8 [V] list of probe-tree weight controls ('FreeProbeTreeWeightControls' [N]), linked through +0x10
    U32       field_300;      // +0x300 [V] 0
    U32       field_304;
    void*     field_308;      // +0x308 [V] shimmer setting reference {ptr, gen +0x310, id +0x314, owner +0x318}, resolved by sub_002e8f0
    U32       field_310;      // +0x310 [V] -1
    U32       field_314;      // +0x314 [V] 0 shimmer setting id ('Shimmer setting was not found' [N])
    void*     field_318;      // +0x318 [V] 0
    U8        field_320;      // +0x320 shimmer enabled
    U8        pad_321[3];
    float     field_324;      // +0x324 shimmer intensity (sub_07ddf80)
    U32       field_328;      // +0x328
    U32       field_32c;      // +0x32c
    U64       field_330;      // +0x330
    U64       field_338;      // +0x338 [V] 0
    U64       field_340;      // +0x340 [V] 0
    U64       field_348;      // +0x348 [V] 0
    U32       field_350;      // +0x350 [V] 0
    U32       field_354;      // +0x354 [V] 0
    U64       field_358;      // +0x358 [V] 0
    U64       field_360;      // +0x360 [V] 0
    U64       field_368;      // +0x368 [V] 0
    U64       field_370;      // +0x370 [V] 0
    U64       field_378;      // +0x378
    Unk_Vec4  field_380;      // +0x380 [V] vector pushed to every mesh instance (sub_07deaa0)
    Locator   field_390;      // +0x390 [V] world locator saved by vf_240 (0x7e1190)
    void*     field_3b0;      // +0x3b0 [V] 0
};

// Composite-body description (0x80 bytes, 32-byte aligned) [V: 0x7e4efd..0x7e4f86] (TU 818;
// also built by nd-cutscene-actor.cpp, TU 751).
struct __attribute__((aligned(32))) Unk_CompositeBodyDesc
{
    NdGameObject* m_pOwner;     // +0x00
    U64           field_08;     // +0x08
    U32           field_10;     // +0x10 8
    U32           m_count;      // +0x14 *pSrc
    const void*   m_pPhysFxSet; // +0x18 slot +0x3a8
    void**        m_pCloths;    // +0x20 cloth prototypes (FindClothPrototypes)
    void**        m_pClothInst; // +0x28 zeroed, same size
    U32           field_30;
    U32           field_34;
    U32           m_numCloths;  // +0x38
    U32           field_3c;
    void*         m_pSrcA;      // +0x40 source (0x7e4ea0)
    void*         m_pSrcB;      // +0x48 source (0x7e5020)
    float         field_50;     // +0x50 1.0
    float         field_54;     // +0x54 -1.0
    U8            field_58, field_59, field_5a, field_5b, field_5c;   // 0,1,0,1,0
    U8            pad_5d[3];
    Unk_Vec4      field_60;     // +0x60 0
    U8            field_70;     // +0x70 1
    U8            pad_71[3];
    U32           field_74;     // +0x74 0
    U64           field_78;     // +0x78 0
};

// NdDrawableObject: vtable vt_14dba70 (203 slots), parent NdGameObject.
class NdDrawableObject : public NdGameObject
{
public:
    virtual ~NdDrawableObject();                              // +0x000 D1 0x07a75b0, +0x008 D0 0x07a75f0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x07a7630
    virtual void vf_58();                                        // +0x058 0x07a7200
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07a7260
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x07a7930
    virtual void vf_128();                                       // +0x128 0x07a77e0
    virtual U32 vf_260();                                        // +0x260 0x07a77f0
    virtual void vf_2f8(U64 a1);                                 // +0x2f8 0x07a7890
    virtual void vf_340();                                          // +0x340 0x07a7750
    virtual U32 vf_5e0(U64 a1, U64 a2);                          // +0x5e0 0x07a7560
    // --- slots introduced by NdDrawableObject (signatures: abi lower bounds over all overrides [I]) ---
    virtual U32 vf_648();                                        // +0x648 0x07a7880
    virtual void* vf_650(U64 a1, U64 a2);                        // +0x650 0x07a7540

    NdDrawableObject();                                          // 0x7a7210 [N: DB name]
    Unk_SsAnimateSimple* GetAnimateCtrl(I32 index);              // 0x7a7800 [N: assert function name]
    I32  sub_07a7530() const;                                    // 0x7a7530 2n+1 (non-virtual GetNumAnimateLayers [I])
    class Active;                                                // state "Active" (record g_1644460) [N]

    // Fields (recon-obj-b, TU 783).  Offsets [V] from the constructor 0x7a7210 / Init 0x7a7260.
    Unk_SsAnimateSimple** m_pSsAnimateCtrl;  // +0x3b8 [N 'm_pSsAnimateCtrl' in the GetAnimateCtrl assert] 2n+1 controllers
    I32                   m_numLayerPairs;   // +0x3c0 [V] n (spawn key 0x560619f3, 0..255); layers = 2n+1 [I name]
    U32                   pad_3c4;
    U64                   field_3c8;         // +0x3c8 [V] 1 after Init; event 0xcf882b69 reads / 0xa2b128a4 writes it
    StringId32            field_3d0;         // +0x3d0 [V] id (process name / spawner / key 0x38aff77d); vf_260 returns it
    U32                   field_3d4;         // +0x3d4 [V] passed to the prop control's init
    void*                 m_pPropCtrl;       // +0x3d8 [V] prop control (TU 784 nd-prop-control.cpp) [I name]
};

// NdSimpleObject: vtable vt_14dd7e0 (208 slots), parent NdDrawableObject.
void sub_09040f0(void* pBody);   // gamephys.cpp: RigidBody constructor [I]
void sub_0904430(void* pBody);   // gamephys.cpp: RigidBody destructor [I]
// Objects embedded in NdAttachableObject (TU 813) [V]; base classes not identified.
class Unk_AttachHookBase
{
public:
    Unk_AttachHookBase();                                             // 0x938220 [I]
    virtual ~Unk_AttachHookBase();
    // TU 959, vtable 0x14e8738. The callback data is the fifth argument (r8).
    virtual bool vf_10(void* rec, I32 kind);                       // 0x90f0a0
    virtual void vf_18(void* rec, void* a2, void* other, const struct Unk_ContactCallbackInfo& info);
    virtual void vf_20(void* rec, void* a2, void* other, const struct Unk_ContactCallbackInfo& info);
    virtual void vf_28(void* rec, void* a2, void* other, const struct Unk_PairRemovedInfo& info);
    virtual void vf_30();                                         // 0x4bd70
    virtual void vf_38();                                         // 0x4bd80
    U8 pad_08[8];
    float field_10[4];   // +0x10 previous platform velocity [I]
    RigidBodyHandle field_20;
    U32 field_30;        // +0x30 state, labels in g_14e8790
    float field_34;      // +0x34 last contact change in seconds
    U64 field_38;        // +0x38 contact mask
    float field_40[4];   // +0x40 average normal [I]
    float field_50;      // +0x50 passed to 0x909570
    bool field_54;
    bool field_55;
    U8 pad_56[10];
};
inline Unk_AttachHookBase::~Unk_AttachHookBase() {}
static_assert(sizeof(Unk_AttachHookBase) == 0x60, "attachment hook");
class Unk_AttachHook : public Unk_AttachHookBase                    // vtable 0x14e1058
{
public:
    Unk_AttachHook() { field_60 = 0; field_68 = 0; }
    virtual ~Unk_AttachHook();                                        // +0x00/+0x08 0x7d3e50 / 0x7d8610
    // +0x10 0x90f0a0, +0x18 0x7d6f40 (TU 813), +0x20 0x9387f0, +0x28 0x938c00, +0x30 0x4bd70, +0x38 0x4bd80
    virtual void vf_18(void* pRec, void* a2, void* pCollidable, const Unk_ContactCallbackInfo& info); // 0x7d6f40
    U64 field_60;   // +0x60 [V] 0 (object +0x5b0)
    U32 field_68;   // +0x68 [V] 0 (object +0x5b8)
    U32 pad_6c;
};
class Unk_AttachCtrl
{
public:
    Unk_AttachCtrl();     // 0x935bc0 [I]
    ~Unk_AttachCtrl();    // 0x927c10 [I]
    U8 m_data[0xd0];
};

// Rigid-body callback object embedded in NdSimpleObject at +0x3e0 (vtable 0x14dd790, TU 795).
// Slots +0x20/+0x28/+0x38 hold shared defaults (0x4bd50/0x4bd60/0x4bd80) of a base class
// not identified; the bodies' owner process is found through body +0x88/+0x90 [V].
class Unk_SimpleObjectListener
{
public:
    // Inline and empty: derived destructors in other TUs (0x2bc0c0, 0x2bc8d0) jump straight to
    // NdDrawableObject's, with no listener destructor call [V].
    virtual ~Unk_SimpleObjectListener() {}                            // +0x00/+0x08 0x7bae70 / 0x7bae80
    virtual bool vf_10(void* pBody, I32 kind);                        // +0x10 0x7ba6b0
    virtual void vf_18(void* pBody, U64 a2, void* pOther);            // +0x18 0x7ba3c0 contact
    virtual void vf_20();                                             // +0x20 0x004bd50
    virtual void vf_28();                                             // +0x28 0x004bd60
    virtual bool vf_30(void* pBody, U64 a2, void* pOther);            // +0x30 0x7ba5f0 may collide
    virtual void vf_38();                                             // +0x38 0x004bd80
};
// 0x190-byte floating controller (constructor 0x8f3b40, update 0x8f4010; used by
// NdRigidBodyObject +0x500 and NdBuoyantObject +0x418) [V].  Destructor not seen [I].
struct Unk_FloatCtrl;
void sub_08f3b40(Unk_FloatCtrl* p);
struct Unk_HkRigidBody;   // unk/ndphys.h
// Members below +0x150 from the buoyancy.cpp functions (TU 930, o55-gphys-4): constructor
// 0x8f3b40, Init 0x8f3be0 [N assert function 'Init'], SyncBuoyancyObjectDef 0x8f66a0.
struct alignas(16) Unk_FloatCtrl
{
    Unk_FloatCtrl() { sub_08f3b40(this); }
    ~Unk_FloatCtrl();
    Unk_HkRigidBody* m_pBody;          // +0x000 [V 0x8f3dd7] physics body ('pBody' in Init) [I name]
    const void*      m_pHkShape;       // +0x008 [N 'm_pHkShape'] shape of m_pBody (body+0x20)
    float            field_10;         // +0x010 [V 0x8f3d91] convex radius (largest of a list shape's children)
    U16              field_14;         // +0x014 [V] 0
    U16              field_16;         // +0x016 [V] 0
    U8               pad_18[0x50 - 0x18];
    U8               m_triangle[0x60]; // +0x050 [V] library triangle shape (Unk_HkTriangleShape, unk/ndphys.h)
    U8               pad_b0[0xd0 - 0xb0];
    __m128           field_d0;         // +0x0d0 [V] zeroed by Init
    U8               pad_e0[0xf0 - 0xe0];
    __m128           field_f0;         // +0x0f0 [V] zeroed by Init
    I32              field_100;        // +0x100 [V] -1
    U32              field_104;        // +0x104 [V] 0
    U8               field_108_0 : 1;  // +0x108 bit 0 [V] cleared by Init
    U8               m_useExpensiveSimulation : 1;   // bit 1 [N assert text] from the def (+0x20)
    U8               field_108_2 : 1;  // bit 2 [V] cleared by Init
    U8               pad_109[3];
    float            field_10c;        // +0x10c [V] def +0x08 (0.25 without a def)
    float            field_110;        // +0x110 [V] def +0x0c (1.0)
    float            field_114;        // +0x114 [V] def +0x10 (1.1)
    float            field_118;        // +0x118 [V] def +0x14 (4.0)
    float            field_11c;        // +0x11c [V] def +0x18; > 0: body linear damping [I]
    float            field_120;        // +0x120 [V] def +0x1c; > 0: body angular damping [I]
    float            field_124;        // +0x124 [V] def +0x24
    float            field_128;        // +0x128 [V] def +0x28
    float            field_12c;        // +0x12c [V] def +0x2c
    __m128           field_130;        // +0x130 [V] *def +0x30
    float            field_140;        // +0x140 [V] 0
    float            field_144;        // +0x144 [V] 0 (Init)
    Unk_Vec4*        m_fractionSamplesLocal;   // +0x148 [N assert text] new[0x2000] when m_useExpensiveSimulation
    U32   field_150;      // +0x150 [V] buoyancy value ("set-body-buoyancy" param 0)
    U8    pad_154[0x170 - 0x154];
    float field_170;      // +0x170 [V] -1.0 (constructor)
    float field_174;      // +0x174 [V] scale * g_1520a00
    float field_178;      // +0x178 [V] spawn float 0x5fdb81e6 (negative -> 0.9)
    float field_17c;      // +0x17c [V] 1.0 (constructor)
    U32   field_180;      // +0x180 [V] copied from g_1524a70.field_18 +0x38 by Init
    bool  field_184;      // +0x184 [V] Init succeeded (convex or list-of-convex shape)
    U8    pad_185[0x190 - 0x185];
};
static_assert(sizeof(Unk_FloatCtrl) == 0x190, "Unk_FloatCtrl size");
static_assert(offsetof(Unk_FloatCtrl, m_fractionSamplesLocal) == 0x148, "Unk_FloatCtrl samples");
// Buoyancy settings read by Init / SyncBuoyancyObjectDef [V 0x8f66a0].  Name UNRESOLVED
// (the function name suggests 'BuoyancyObjectDef' [I]).
struct Unk_BuoyancyDef
{
    U32           pad_00;
    float         field_04;               // +0x04 [V] SyncBuoyancyObjectDef -> ctrl field_150
    float         field_08, field_0c, field_10, field_14, field_18, field_1c;   // -> ctrl +0x10c..+0x120
    bool          m_useExpensiveSimulation;   // +0x20 [V] -> ctrl bit [I name]
    U8            pad_21[3];
    float         field_24, field_28, field_2c;   // -> ctrl +0x124..+0x12c
    const Unk_Vec4* field_30;             // +0x30 [V] -> ctrl field_130
    bool          m_useFirstChildShape;   // +0x38 [N '!pDef->m_useFirstChildShape']
};
// buoyancy.cpp (TU 930, o55-gphys-4).  Callers in nd-buoyant-object.cpp / tu_0805.cpp still use
// their own void* declarations of 0x8f3be0 / 0x8f4010.
void sub_08f3be0(Unk_FloatCtrl* pCtrl, Unk_HkRigidBody* pBody, const Unk_BuoyancyDef* pDef, float buoyancy, float scale);   // Init [N]
void sub_08f3fe0(Unk_FloatCtrl* pCtrl, I64 delta, uintptr_t lo, uintptr_t hi);   // relocate m_fractionSamplesLocal
void SyncBuoyancyObjectDef(Unk_FloatCtrl* pCtrl, const Unk_BuoyancyDef* pDef);   // 0x8f66a0 [N]

// Composite-body callback object embedded in NdBuoyantObject at +0x410 (vtable 0x14e2900).
// Slots +0x10..+0x30 are shared defaults (0x90f0a0, 0x4bd40..0x4bd70) of an unidentified base.
class Unk_BuoyancyListener
{
public:
    virtual ~Unk_BuoyancyListener();                                  // +0x00/+0x08 0x7ee460 / 0x7ee470
    virtual void vf_10();  virtual void vf_18();  virtual void vf_20();
    virtual void vf_28();  virtual void vf_30();
    virtual void vf_38(class NdBuoyantObject* pOwner, U32 srcIndex, U32 first, U32 count);   // +0x38 0x7edec0
};
class NdSimpleObject : public NdDrawableObject
{
public:
    virtual ~NdSimpleObject() {}                          // +0x000 D1 0x07bae90, +0x008 D0 0x07baea0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x07bad90
    virtual void vf_58();                                        // +0x058 0x07bae60
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07b9480
    virtual I32 vf_68(Unk_ProcessSpawnInfo* pInfo);              // +0x068 0x07ba7c0
    virtual U32 vf_260();                                        // +0x260 0x07bad50
    virtual bool vf_338();                                        // +0x338 0x07baa90
    virtual void vf_350();                                          // +0x350 0x07bac00
    virtual void vf_378(U64 a1);                                 // +0x378 0x07ba8f0
    virtual U32 vf_4c8();                                        // +0x4c8 0x0038750
    virtual U32 vf_508();                                        // +0x508 0x00387c0
    virtual U32 vf_5c8(U64 a1);                                  // +0x5c8 0x07ba1f0
    virtual U32 vf_5d8(U64 a1);                                  // +0x5d8 0x07ba270
    // --- slots introduced by NdSimpleObject (signatures: abi lower bounds over all overrides [I]) ---
    virtual void vf_658(U64 a1);                                 // +0x658 0x07ba180
    virtual void vf_660();                                       // +0x660 0x07badc0
    virtual float vf_668();                                      // +0x668 0x0038920
    virtual void vf_670(U64 a1);                                 // +0x670 0x0038930
    virtual void vf_678(U64 a1);                                 // +0x678 0x0038940

    NdSimpleObject() { field_3f8 = 8; }                          // inlined into both factories [V]
    class Active;                                                // state "Active" (record g_1645388) [N]
    bool sub_07ba9a0();                                          // 0x7ba9a0 any layer still animating [I]

    Unk_SimpleObjectListener m_listener;  // +0x3e0 [V] vtable 0x14dd790 (rigid-body callbacks)
    U8        field_3e8;      // +0x3e8 [V] send contact message 0xd08447c4 when set (listener +0x18)
    U8        pad_3e9[7];
    void*     field_3f0;      // +0x3f0 [V] per-body array, 0x30 bytes per entry (index sub_091e1a0); relocated by vf_10
    I32       field_3f8;      // +0x3f8 [V] 8 after construction
    U8        field_3fc;      // +0x3fc [V] minimum instance count of the base layer (vf_5d8)
    U8        field_3fd;      // +0x3fd [V] vf_5c8 configures two channels when set
    U8        field_3fe;      // +0x3fe [V] change the body's motion type on activation (listener +0x10)
    U8        pad_3ff;
    U16       field_400;      // +0x400 [V] low byte: vf_240 when idle; high byte: vf_230 when idle
    U8        pad_402[0x40c - 0x402];   // UNRESOLVED: written by Init 0x7b9480 (not reconstructed)
    U32       field_40c;      // +0x40c [V] NdSimpleObjectLarge: spawn key 0x78c6bbdb (0 = 42, vf_280); NdBgAnimObject: tag id
    // dsize 0x410: NdBuoyantObject places its own members at +0x410 (tail padding) [V].
};

// NdAttachableObject: vtable vt_14e08d8 (211 slots), parent NdDrawableObject.
class NdAttachableObject : public NdDrawableObject
{
public:
    NdAttachableObject();                                        // 0x7d3bd0 (out of line) [V]
    virtual ~NdAttachableObject();                            // +0x000 D1 0x07d3cd0, +0x008 D0 0x07d3e60
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x07d4c20
    virtual void vf_58();                                        // +0x058 0x07d39f0
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07d3e80
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x07d5fd0
    virtual U32 vf_80();                                         // +0x080 0x07d6db0
    virtual void vf_340();                                          // +0x340 0x07d61c0
    virtual void vf_348();                                          // +0x348 0x07d61f0
    virtual void vf_350();                                          // +0x350 0x07d6260
    virtual void vf_428();                                       // +0x428 0x07d8300
    virtual U64 vf_438();                                        // +0x438 0x07d52a0
    virtual bool vf_488(U64 a1);                                 // +0x488 0x0043f50
    virtual bool vf_4c0();                                       // +0x4c0 0x0043f60
    virtual void vf_500();                                       // +0x500 0x07d84b0
    // --- slots introduced by NdAttachableObject (signatures: abi lower bounds over all overrides [I]) ---
    virtual U64 vf_658();                                        // +0x658 0x0043f80
    virtual bool vf_660();                                       // +0x660 0x0043f90 (al: every override sets al [V 0x43f90, 0x6c22e0, 0x6cba60])
    virtual void vf_668();                                       // +0x668 0x07d5d20
    virtual void vf_670();                                       // +0x670 0x07d3a30
    virtual void vf_678();                                       // +0x678 0x07d3a80
    virtual void vf_680(U64 a1, U64 a2);                         // +0x680 0x07d7610
    virtual bool vf_688(U64 a1);                                 // +0x688 0x07d4b90
    virtual void vf_690(U64 a1, U64 a2);                         // +0x690 0x0043fa0

    class Active;                                                // state "Active"     (record g_1645fc0, priority 6) [N]
    class Dropped;                                               // state "Dropped"    (record g_1645fe0, priority 5) [N]
    class NetDropped;                                            // state "NetDropped" (record g_1646000, priority 5) [N]
    void  sub_07d3da0();                                         // release the parent's joint/hand slot field_544
    Unk_AttachIndex sub_07d4ae0(U32 id);                                // query through the parent (sub_0a053b0)
    void  sub_07d4ba0(I32 a, I32 b, float f0, float f1);         // start a timed blend (fields +0x524..+0x540)
    void  sub_07d4c70();                                         // as sub_07d3da0, passing the own user id
    Unk_Vec4 sub_07d5330() const;                                // linear velocity of field_510 (sub_0909b20) [V sret: rdi result, rsi this]
    StringId32 sub_07d5e60();                                    // 0x7d5e60 attach-point id (GetPointSpec +0x20) of the parent slot field_544
    Locator sub_07d5350(const Locator& parentLoc);               // 0x7d5350 (named, not reconstructed) locator to follow while held [I]
    StringId32 sub_07d5f30();                                    // the other hand of sub_07d5e60
    bool  sub_07d5010(U32 attachId);                             // 0x7d5010 move to another attach point of the holder [I]
    void  sub_07d47f0(NdGameObject* pParent, U8 slot);           // 0x7d47f0 attach to pParent at slot [I]
    bool  sub_07d4d20(NdGameObject* pParent, U32 attachId);      // 0x7d4d20 attach to pParent at attach point attachId [I]
    void  sub_07d6dc0(const Unk_Vec4* pA, const Unk_Vec4* pB, bool flag, bool immediate, float time);   // 0x7d6dc0 detach / drop [I]
    void  sub_07d5f60();                                         // count down field_508, then vf_670

    // Fields [V] from the constructor 0x7d3bd0, destructor 0x7d3cd0 and the accessors; roles [I].
    Unk_ProcessHandleRec* field_3e0;   // +0x3e0 [V] parent (holder) process handle
    U32       field_3e8;               // +0x3e8 [V] parent process id
    U8        pad_3ec[0x410 - 0x3ec];  // UNRESOLVED: set by Init 0x7d3e80
    Locator   field_410;               // +0x410 [V] locator from event 0x62a2de03 (vf_78), applied with sub_07cdd90
    BoundFrame field_430;              // +0x430 [V] default-constructed
    U8        pad_490[0x4a0 - 0x490];  // UNRESOLVED
    U8        field_4a0[0x10];         // +0x4a0 [V] linear velocity of the body (sub_0909b20), refreshed by Dropped::Update while the body sleeps
    Unk_Vec4  field_4b0;               // +0x4b0 [V] detach vector 1 (sub_07d6dc0), passed to vf_680
    Unk_Vec4  field_4c0;               // +0x4c0 [V] detach vector 2
    U8        field_4d0;               // +0x4d0 [V] detach flag; 1 once vf_680 ran
    U8        pad_4d1[3];
    U32       field_4d4;               // +0x4d4 [V] frame when dropped (Dropped::Enter)
    Unk_ProcessHandleRec* field_4d8;   // +0x4d8 [V] holder handle when dropped
    U32       field_4e0;               // +0x4e0 [V] holder process id when dropped
    U32       pad_4e4;
    U64       field_4e8;               // +0x4e8 [V] 0
    I32       field_4f0;               // +0x4f0 [V] -1
    U32       field_4f4;               // +0x4f4 [V] 0
    U64       field_4f8;               // +0x4f8 [V] 0
    float     field_500;               // +0x500 [V] 1.0 on event 0x62a2de03
    U32       field_504;               // +0x504 [V] param 1 of event 0x62a2de03
    float     field_508;               // +0x508 [V] countdown (sub_07d5f60)
    U32       pad_50c;
    void*     field_510;               // +0x510 [V] rigid body; relocated by vf_10
    void    (*field_518)(NdAttachableObject* p);   // +0x518 [V] called when the countdown ends
    U32       field_520;               // +0x520 [V] 0
    float     field_524;               // +0x524 [V] sub_07d4ba0
    float     field_528;               // +0x528 [V]
    I32       field_52c;               // +0x52c [V]
    I32       field_530;               // +0x530 [V]
    U32       field_534;               // +0x534 [V] frame (sub_0a74fc0()->+0x10)
    U32       field_538;               // +0x538 [V] frame
    float     field_53c;               // +0x53c [V] 1.0
    U8        field_540;               // +0x540 [V] blend active
    U8        pad_541[3];
    U8        field_544;               // +0x544 [V] parent joint/hand slot; 0xff = none (byte g_115ae20)
    U8        pad_545[3];
    I32       field_548;               // +0x548 [V] joint index (vf_78, event 0xb0a3d176)
    U16       field_54c;               // +0x54c [V] flags: 0x8 countdown, 0x40 / 0x100 cleared by the constructor
    U16       pad_54e;
    Unk_AttachHook field_550;          // +0x550 [V] vtable 0x14e1058
    Unk_AttachCtrl field_5c0;          // +0x5c0 [V] constructor 0x935bc0, destructor 0x927c10
    U32       field_690;               // +0x690 [V] 0
    U8        pad_694[0x6a0 - 0x694];
};

// NdMultiAttachable: vtable vt_14e3028 (211 slots), parent NdAttachableObject.
class NdMultiAttachable : public NdAttachableObject
{
public:
    virtual ~NdMultiAttachable() {}                          // +0x000 D1 0x07eeea0, +0x008 D0 0x07eeeb0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x07ee940
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07ee5d0
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x07eee70
    virtual void vf_348();                                          // +0x348 0x07ee990

    U8 m_unk_6a0[0x6c0 - 0x6a0];   // UNRESOLVED: fields (split this array, keep offsets)
};

// NdRigidBodyObject: vtable vt_14df908 (203 slots), parent NdDrawableObject.
class NdRigidBodyObject : public NdDrawableObject
{
public:
    virtual ~NdRigidBodyObject();                             // +0x000 D1 0x07c48c0, +0x008 D0 0x07c4900
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x07c47b0
    virtual void vf_58();                                        // +0x058 0x07c4590
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07c45a0
    virtual void vf_158();                                       // +0x158 0x07c4890
    virtual void vf_340();                                          // +0x340 0x07c4850
    virtual U64 vf_388();                                        // +0x388 0x02ca530

    NdRigidBodyObject() { sub_09040f0(m_body); }               // inlined into both factories [V]
    class Active;                                                // state "Active" (record g_1645ae8) [N]

    // +0x3e0 rigid body (gamephys.cpp; constructed by 0x9040f0, destroyed by 0x904430) [V].
    // Kept as raw storage: RigidBody in unk/bound-frame.h models only its first 0x40 bytes.
    // Used here: +0x40 (object +0x420) pointer to the physics body; +0xad (object +0x48d) flag byte.
    alignas(16) U8 m_body[0x120];
    void*     field_500;      // +0x500 [V] 0x190-byte buoyancy-like controller (sub_08f3b40), relocated by vf_10
    float     field_508;      // +0x508 [V] spawn float 0x6fefb470 (default 6.0); times g_1520a00 into controller +0x174
    U8        field_50c;      // +0x50c [V] controller active (Active::Update ticks it)
    U8        pad_50d[0x520 - 0x50d];
};

// Character: vtable vt_14debd0 (204 slots), parent NdGameObject.
// Result of Character::vf_7e8 (0x497a0), returned through the hidden pointer in rdi; the function
// stores only the dword at +0x00.  INFERRED: the size, only known to exceed 16 bytes (an sret return).
struct Unk_Character_7e8Result { U32 m_00; U8 pad04[0x14]; };

class Character : public NdGameObject
{
public:
    virtual ~Character();                                     // +0x000 D1 0x07be880, +0x008 D0 0x07be9e0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x07c1e30
    virtual void vf_58();                                        // +0x058 0x07c2210
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07bea00
    virtual I32 vf_68(Unk_ProcessSpawnInfo* pInfo);              // +0x068 0x07bf230
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x07bf540
    virtual void vf_a8();                                        // +0x0a8 0x07bf4b0
    virtual void vf_128();                                       // +0x128 0x07bf270
    virtual void vf_150();                                       // +0x150 0x07bf600
    virtual void vf_158();                                       // +0x158 0x07bf630
    virtual void RefreshSnapshot(ProcessSnapshot* pSnapshot);    // +0x178 0x07bec90
    virtual void vf_198(float f1);                               // +0x198 0x07bf2a0
    virtual float vf_1a0();                                      // +0x1a0 0x07bf2d0
    virtual U64 vf_300();                                        // +0x300 0x07beed0
    virtual void vf_340();                                          // +0x340 0x07bf350
    virtual void vf_348();                                          // +0x348 0x07bf480
    virtual void vf_350();                                          // +0x350 0x07bf500
    virtual bool vf_368();                                       // +0x368 0x0049450
    virtual U32 vf_398();                                        // +0x398 0x0049470
    virtual const void* vf_3a8();                                // +0x3a8 0x07bf280
    virtual void vf_408(U64 a1);                                 // +0x408 0x07bf670
    virtual void vf_470(U64 a1);                                 // +0x470 0x07bf8a0
    virtual bool vf_480(U64 a1);                                 // +0x480 0x0049480
    virtual U32 vf_4d0();                                        // +0x4d0 0x00494a0
    virtual void vf_4d8(U64 a1);                                 // +0x4d8 0x00494b0
    virtual void vf_590();                                       // +0x590 0x00494c0
    virtual bool vf_620();                                        // +0x620 0x00494d0
    // --- slots introduced by Character (signatures: abi lower bounds over all overrides [I]) ---
    // Character is abstract: +0x660 is __cxa_pure_virtual (data import NID zr094EQ39Ww), so the
    // vtable has 293 slots (0x000..0x920), not 204 as a scan that stops at the first
    // non-function entry reports [V vtable 0x14debd0]. Implementations at 0x49450..0x499b0
    // (TU 53) and 0x95150..0x951d0 (TU 104) are inline header functions emitted there.
    virtual void vf_648();                                       // +0x648 0x07c2250
    virtual void vf_650();                                       // +0x650 0x07bf2e0
    virtual void vf_658();                                       // +0x658 0x00494f0
    virtual U64 vf_660(U64 a1) = 0;                              // +0x660 pure (__cxa_pure_virtual)
    virtual U32 vf_668();                                        // +0x668 0x0049510
    virtual bool vf_670();                                       // +0x670 0x0049520
    virtual U32 vf_678();                                        // +0x678 0x0049530
    virtual U32 vf_680();                                        // +0x680 0x0049540
    virtual U32 vf_688();                                        // +0x688 0x0049550
    virtual U64 vf_690();                                        // +0x690 0x07bf7d0
    virtual void vf_698();                                       // +0x698 0x0049560
    virtual U32 vf_6a0();                                        // +0x6a0 0x07bf870
    virtual U64 vf_6a8();                                        // +0x6a8 0x0049570
    virtual U32 vf_6b0();                                        // +0x6b0 0x0049580
    virtual void vf_6b8();                                       // +0x6b8 0x07bf880
    virtual bool vf_6c0();                                       // +0x6c0 0x0049590
    virtual bool vf_6c8();                                       // +0x6c8 0x00495b0
    virtual bool vf_6d0();                                       // +0x6d0 0x0095150
    virtual float vf_6d8();                                      // +0x6d8 0x07c2730
    virtual float vf_6e0();                                      // +0x6e0 0x07c2740
    virtual float vf_6e8();                                      // +0x6e8 0x00495d0
    virtual void vf_6f0(U64 a1);                                  // +0x6f0 0x00495e0
    virtual float vf_6f8();                                      // +0x6f8 0x00495f0
    virtual float vf_700();                                      // +0x700 0x0049600
    virtual U32 vf_708();                                        // +0x708 0x07c2640
    virtual void vf_710(U64 a1);                                 // +0x710 0x07bf8c0
    virtual void* vf_718();                                      // +0x718 0x0049610 (returns 0); pointer result: tested and passed as rdi at 0x609fab / 0x624c92 (render-50; was U32)
    virtual void* vf_720();                                      // +0x720 0x0049620 (returns 0); 64-bit result tested at 0x4968d
    virtual void* vf_728();                                      // +0x728 0x0049630 returns vf_720()
    virtual U32 vf_730();                                        // +0x730 0x0049640
    virtual U32 vf_738();                                       // +0x738 0x0049650
    virtual bool vf_740();                                       // +0x740 0x0049660
    virtual bool vf_748();                                       // +0x748 0x0049680
    virtual U32 vf_750();                                        // +0x750 0x00496a0
    virtual U32 vf_758();                                        // +0x758 0x00496b0
    virtual U32 vf_760();                                        // +0x760 0x00496c0
    virtual Unk_Vec4 vf_768();                                  // +0x768 0x00496d0
    virtual void vf_770(U64 a1);                                 // +0x770 0x07c2260
    virtual void vf_778(U64 a1);                                 // +0x778 0x07c2270
    virtual U64 vf_780();                                        // +0x780 0x0095170
    virtual U64 vf_788();                                        // +0x788 0x0095180
    virtual U32 vf_790();                                        // +0x790 0x0049700
    virtual bool vf_798();                                       // +0x798 0x07c0720
    virtual void vf_7a0();                                       // +0x7a0 0x07c03f0
    virtual U32 vf_7a8();                                        // +0x7a8 0x0049710
    virtual U32 vf_7b0();                                        // +0x7b0 0x0049720
    virtual U32 vf_7b8();                                        // +0x7b8 0x0049730
    virtual Locator vf_7c0();                                  // +0x7c0 0x0049740
    virtual void vf_7c8();                                       // +0x7c8 0x0049760
    virtual U32 vf_7d0(U64 a1);                                  // +0x7d0 0x07c2290
    virtual Locator vf_7d8();                                  // +0x7d8 0x0049770
    virtual void vf_7e0(U64 a1);                                  // +0x7e0 0x0049790
    virtual Unk_Character_7e8Result vf_7e8();                    // +0x7e8 0x00497a0 (returned through rdi)
    virtual U64 vf_7f0(U64 a1);                                  // +0x7f0 0x07c26b0
    virtual U64 vf_7f8();                                        // +0x7f8 0x00497b0
    virtual Unk_ProcessHandle vf_800();                                        // +0x800 0x00497c0
    virtual U32 vf_808();                                        // +0x808 0x00497d0
    virtual U32 vf_810();                                        // +0x810 0x00497e0
    virtual U64 vf_818();                                        // +0x818 0x00497f0
    virtual U64 vf_820();                                        // +0x820 0x0049800
    virtual Unk_ProcessHandle vf_828();                                        // +0x828 0x0049810
    virtual Unk_ProcessHandle vf_830();                                        // +0x830 0x0049820
    virtual U32 vf_838();                                        // +0x838 0x0049830
    virtual void vf_840(U64 a1);                                 // +0x840 0x0049840
    virtual bool vf_848();                                       // +0x848 0x0049860
    virtual U32 vf_850();                                        // +0x850 0x07c2670
    virtual U32 vf_858(U64 a1);                                  // +0x858 0x07c2690
    virtual U32 vf_860();                                        // +0x860 0x07c2680
    virtual U32 vf_868();                                        // +0x868 0x07c26a0
    virtual U32 vf_870();                                        // +0x870 0x0049870
    virtual U32 vf_878();                                        // +0x878 0x0049880
    virtual U32 vf_880();                                        // +0x880 0x0049890
    virtual U32 vf_888();                                        // +0x888 0x00498a0
    virtual Unk_Vec4 vf_890();                                  // +0x890 0x00498b0
    virtual bool vf_898(U64 a1);                                 // +0x898 0x07c2750
    virtual bool vf_8a0();                                       // +0x8a0 0x00498c0
    virtual bool vf_8a8();                                       // +0x8a8 0x00498d0
    virtual float vf_8b0();                                      // +0x8b0 0x00498e0
    virtual U64 vf_8b8();                                        // +0x8b8 0x00498f0
    virtual void vf_8c0();                                       // +0x8c0 0x0049900
    virtual U32 vf_8c8(U64 a1);                                  // +0x8c8 0x00951d0
    virtual U32 vf_8d0();                                        // +0x8d0 0x0049910
    virtual void vf_8d8();                                       // +0x8d8 0x0049920
    virtual void vf_8e0(U64 a1, U64 a2);                         // +0x8e0 0x0049930
    virtual U32 vf_8e8();                                        // +0x8e8 0x0049940
    virtual U64 vf_8f0();                                        // +0x8f0 0x0049950
    virtual U32 vf_8f8();                                        // +0x8f8 0x0049960
    virtual U32 vf_900();                                        // +0x900 0x0049970
    virtual U32 vf_908();                                        // +0x908 0x0049980
    virtual U32 vf_910();                                        // +0x910 0x0049990
    virtual U32 vf_918();                                        // +0x918 0x00499a0
    virtual float vf_920();                                      // +0x920 0x00499b0

    class Active;                    // state "Active" (record g_16455f0, vtable 0x14df508) [V]
    class Dead;                      // state "Dead" (record g_1645610, vtable 0x14df550) [V]

    Character();                     // 0x7be6f0 (DB name 'NdProcessRagdoll::NdProcessRagdoll' is wrong: it
                                     // installs Character's vtable 0x14debd0; called by ProcessRagdoll, NpcStandIn,
                                     // PlayerBase and 0x8672c0 factories) [V]

    // --- data, owner recon-obj-c (TU 801).  Data size 0x5e8 [V]: the constructor stores up to
    // +0x5e0; NdProcessRagdoll's relocate (0x7b79d0) owns the pointer at +0x5e8.  Roles [I].
    // "Frame stamps" are clock frame numbers (Process::field_b0->+0x10); 0xc0000000 = never.
    U32               field_3b8;       // +0x3b8 UNRESOLVED (not initialised by the constructor)
    float             field_3bc[4];    // +0x3bc [V] (-15, 45, 45, -15); vf_770 copies a vector here
    float             field_3cc[4];    // +0x3cc [V] (-45, 20, 85, 45); vf_778 copies a vector here
    float             field_3dc;       // +0x3dc [V] -15; vf_778 copies the fifth float
    I32               field_3e0;       // +0x3e0 [V] -1; set by sub_07c1f20
    U32               pad_3e4;
    void*             field_3e8;       // +0x3e8 [V] polymorphic controller from sub_07b21b0 (vf_60 fails with
                                       //        0xcf10004 without one); slots +0x28, +0x50(0), +0x108 -> float
    Unk_ProcessHandle field_3f0;       // +0x3f0 [V] process handle set by vf_710, resolved by sub_07bf8f0
    Unk_ProcessHandle field_400[6];    // +0x400 [V] processes spawned by sub_07bef60, killed by sub_07bf110 / dtor
    I32               field_460;       // +0x460 [V] frame stamp (0xc0000000 after vf_60)
    U32               field_464;       // +0x464 [V] 0
    U32               field_468;       // +0x468 [V] 0
    U32               pad_46c;
    void*             field_470;       // +0x470 [V] 0x290-byte object (ctor sub_095e9a0), built by vf_60
    float             field_478;       // +0x478 [V] 0.2: ragdoll blend time (sub_07bfbe0 stores its argument)
    float             field_47c;       // +0x47c [V] -1: ragdoll power fade time (FadeOutRagdollPower resets it)
    U32               field_480;       // +0x480 [V] bit 0 read by the inline vf_6c8 (0x495b0)
    U32               pad_484;
    struct Unk_HandleList* field_488;  // +0x488 [V] {Unk_ProcessHandle* data; U32 count; U32 frame}, vf_60
    U32               field_490;       // +0x490 [V] capacity of field_488 (0 in the constructor)
    U8                field_494;       // +0x494 [V] flag byte: 0x20 set by the constructor; bits 2/3/4 setters
                                       //        0x7bf2f0/0x7bf310/0x7bf330; bit 1 copied to the snapshot
    U8                pad_495[3];
    void*             field_498;       // +0x498 [V] composite body of the alternative ragdoll path (0x138 bytes,
                                       //        ctor sub_091a260, sub_07bf9d0), used when g_1525c90[1] is set
    U8                field_4a0[0xd0]; // +0x4a0 [V] object built by sub_0935bc0, destroyed by sub_0927c10
    U32               field_570;       // +0x570 [V] cleared by sub_07bfbe0
    I32               field_574;       // +0x574 [V] -1; id registered in g_172e520 (released by sub_0a360b0)
    U8                field_578;       // +0x578 [V] bit 0 copied to the snapshot
    U8                pad_579[3];
    float             field_57c;       // +0x57c [V] angle limit in degrees (sub_07c2580; sub_07c2290)
    float             field_580;       // +0x580 [V] angle limit in degrees
    U32               pad_584[3];
    Unk_Vec4          field_590;       // +0x590 [V] (1,0,0,0) after vf_60; normalised XZ direction (sub_07c25a0)
    I32               field_5a0;       // +0x5a0 [V] 7; mode set by sub_07bec40
    I32               field_5a4;       // +0x5a4 [V] frame stamp of the last mode change
    I32               field_5a8;       // +0x5a8 [V] frame stamp (mode 2 / 0xc entered)
    I32               field_5ac;       // +0x5ac [V] 0
    I32               field_5b0;       // +0x5b0 [V] frame stamp; copied to the snapshot (+0x12c)
    I32               field_5b4;       // +0x5b4 [V] frame stamp (vf_340, vf_800 handle valid)
    I32               field_5b8;       // +0x5b8 [V] frame stamp (vf_340, vf_838 true); copied to the snapshot
    U8                pad_5bc[0x24];
    I32               field_5e0;       // +0x5e0 [V] frame stamp (vf_78 event 0xc6144e96)
    U32               pad_5e4;
};

// NdSimpleObjectLarge: vtable vt_14dde70 (208 slots), parent NdSimpleObject.
class NdSimpleObjectLarge : public NdSimpleObject
{
public:
    virtual ~NdSimpleObjectLarge();                           // +0x000 D1 0x07baec0, +0x008 D0 0x07baed0
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07b9430
    virtual U32 vf_280();                                        // +0x280 0x07ba080

    NdSimpleObjectLarge() { field_40c = 0; }                     // inlined into the factory [V]
};

// NdBgAnimObject: vtable vt_14e2228 (208 slots), parent NdSimpleObject.
class NdBgAnimObject : public NdSimpleObject
{
public:
    virtual ~NdBgAnimObject();                                // +0x000 D1 0x07ed930, +0x008 D0 0x07ed940
    virtual void vf_58();                                        // +0x058 0x07ed8e0
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07ed3a0
    virtual I32 vf_68(Unk_ProcessSpawnInfo* pInfo);              // +0x068 0x07ed4f0
    virtual void vf_348();                                          // +0x348 0x07ed5b0
    virtual U32 vf_5d8(U64 a1);                                  // +0x5d8 0x07ed480

    class Active;                                                // state "Active" (record g_1647210) [N]
    enum { kMaxNumMappings = 500 };                              // [N assert 'm_numMappings < kMaxNumMappings'], value [V]

    // field_40c (NdSimpleObject) holds the spawn tag id 0xec3a4b3a ("AttachedFGTagName" [N message]).
    I32       m_numMappings;                 // +0x410 [N assert text]
    U32       pad_414;
    void*     field_418[kMaxNumMappings];    // +0x418 [V] attached bg entries (+0x100 stamp, +0x128 count, +0x130 0x18-byte mappings)
    U32       field_13b8[kMaxNumMappings];   // +0x13b8 [V] entry stamp (+0x100) when mapped; a change triggers a rebuild
    const void* field_1b88[kMaxNumMappings]; // +0x1b88 [V] mapping record (0x18 bytes: +0xc tag, +0x10 joint id)
    I32       field_2b28[kMaxNumMappings];   // +0x2b28 [V] joint index (sub_09c78a0), -1 initially
    I32       field_32f8[kMaxNumMappings];   // +0x32f8 [V] mapping index inside the entry, -1 initially
    U8        pad_3ac8[0x3ae0 - 0x3ac8];
};

// NdBuoyantObject: vtable vt_14e2950 (208 slots), parent NdSimpleObject.
class NdBuoyantObject : public NdSimpleObject
{
public:
    virtual ~NdBuoyantObject();                               // +0x000 D1 0x07ee480, +0x008 D0 0x07ee490
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x07ee250
    virtual void vf_58();                                        // +0x058 0x07ee450
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07edfe0
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x07ee280
    virtual void vf_340();                                          // +0x340 0x07ee350

    class Active;                                                // state "Active" (record g_16472c8) [N]

    Unk_BuoyancyListener m_bodyListener;   // +0x410 [V] vtable 0x14e2900, registered on the composite body by vf_60
    Unk_FloatCtrl*  field_418;   // +0x418 [V] new[] array, one per body of the composite body (field_210)
    float           field_420;   // +0x420 [V] spawn float 0x6fefb470 (default 6.0)
    U32             pad_424;
    const void*     field_428;   // +0x428 [V] settings looked up by id (spawn 0x79b8583c, default 0xe0d040fe)
    U8              pad_430[0x440 - 0x430];
};

// SimplePhysicsObject: vtable vt_14de548 (203 slots), parent NdRigidBodyObject.
class SimplePhysicsObject : public NdRigidBodyObject
{
public:
    virtual ~SimplePhysicsObject();                           // +0x000 D1 0x07bcbc0, +0x008 D0 0x07bcc00
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07bcb40

};

// ProcessPhysRope: vtable vt_14e0018 (206 slots), parent NdDrawableObject.
class ProcessPhysRope : public NdDrawableObject
{
public:
    virtual ~ProcessPhysRope();                               // +0x000 D1 0x07cd520, +0x008 D0 0x07cd540
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x07caff0
    virtual void vf_58();                                        // +0x058 0x07ca500
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07ca510
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x07cb240
    virtual void vf_158();                                       // +0x158 0x07cb2a0
    virtual void vf_348();                                          // +0x348 0x07cb540
    virtual void vf_350();                                          // +0x350 0x07cc7c0
    // --- slots introduced by ProcessPhysRope (signatures: abi lower bounds over all overrides [I]) ---
    virtual void vf_658();                                       // +0x658 0x07cb510
    virtual void vf_660(U64 a1);                                 // +0x660 0x07cc8b0
    virtual void vf_668();                                       // +0x668 0x07cc9c0

    class Active;                    // state "Active" (record g_1645dc0, vtable 0x14e0698) [V]
    ProcessPhysRope();               // inlined in $TypeFactory 0x7ca470 [V]

    // --- data, owner recon-obj-c (TU 808).  Object size 0x660 [V: $TypeFactory allocates 0x660].
    U8                m_rope[0x218];  // +0x3e0 [V] embedded rope simulation (ctor sub_094a160; passed to
                                      //        sub_094c050 / sub_094b320 / sub_0953670 / sub_094f3f0).
                                      //        Members read in place [V]: +0x42b U8, +0x430 U64 flags
                                      //        (bits 5..7 sub_07ccd50), +0x4b8 U32 count, +0x4c8 float*,
                                      //        +0x4d0 U8*, +0x5a1 U8, +0x5a2 U8 (events 0x35b51789 /
                                      //        0x299bf93f), +0x5b0 / +0x5c0 Vec4, +0x5d0 / +0x5e0 Vec4, +0x5f0 float
    Unk_ProcessHandle field_5f8;      // +0x5f8 [V] process set by vf_660 (0 in the factory)
    U32               field_608;      // +0x608 [V] first joint index of the followed skeleton (sub_07cb090)
    float             field_60c;      // +0x60c [V] compared with the rope's float array (sub_07cd2a0)
    U32               pad_610;
    U32               field_614;      // +0x614 [V] 0 (sub_07ccbe0)
    U32               pad_618;
    float             field_61c;      // +0x61c [V] -1 (sub_07ccbe0)
    U64               field_620;      // +0x620 [V] copied to the rope flags +0x430 (sub_07cb4d0)
    float             field_628;      // +0x628 [V] temp layer-mask timer: counts down by the clock delta, restores
                                      //        the mask at 0 (0x7cb3d0); set by SetTempLayerMask (0x7ccd80, default 10)
    float             field_62c;      // +0x62c [V] wind strength scale (0x7cc640)
    float             field_630;      // +0x630 [V] clamped to [0, 1] (sub_07cd4e0)
    float             field_634;      // +0x634 [V]
    U8                field_638;      // +0x638 [V] flags: bit 0 grab points valid? (set 0x7ccb40, cleared sub_07ccbe0),
                                      //        bit 1 m_tempLayerMaskActive [N assert '!m_tempLayerMaskActive'],
                                      //        bit 2 m_layerMaskCached [N assert '!m_layerMaskCached'] (SetTempLayerMask)
    U8                pad_639[7];
    U8*               field_640;      // +0x640 [V] pointer relocated by vf_10 (0x7caff0)
    U8                pad_648[0x18];
};

// ProcessCharCloth: vtable vt_14e1b80 (211 slots), parent NdMultiAttachable.
class ProcessCharCloth : public NdMultiAttachable
{
public:
    virtual ~ProcessCharCloth();                              // +0x000 D1 0x07eb600, +0x008 D0 0x07eb650
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07eb6a0
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x07ec440
    virtual void vf_348();                                          // +0x348 0x07ec150
    virtual void vf_350();                                          // +0x350 0x07ebd50
    virtual U32 vf_4c8();                                        // +0x4c8 0x07ec430
    virtual U32 vf_4d0();                                        // +0x4d0 0x07ed230
    virtual void vf_4d8(U64 a1);                                 // +0x4d8 0x07ed240
    virtual U32 vf_508();                                        // +0x508 0x07ed250
    virtual void vf_668();                                       // +0x668 0x07eb9e0

    ProcessCharCloth();                                          // 0x7eb550 (also inlined into the factory)

    // Fields [V] from the constructor 0x7eb550 and the accessors; roles [I].
    U32       field_6c0;      // +0x6c0 [V] 0
    U32       pad_6c4[3];
    U64       field_6d0[2];   // +0x6d0 [V] 0 (16 bytes)
    U8        field_6e0;      // +0x6e0 [V] 0
    U8        pad_6e1[3];
    U32       field_6e4;      // +0x6e4 [V] 0 (bytes +0x6e4..+0x6f0 cleared together)
    U32       field_6e8;      // +0x6e8 [V] 0
    U8        field_6ec[5];   // +0x6ec [V] 0
    U8        pad_6f1[3];
    float     field_6f4;      // +0x6f4 [V] 1.0
    U64       field_6f8[4];   // +0x6f8 [V] 0 (32 bytes)
    U64       field_718;      // +0x718 [V] 0
    I32       field_720;      // +0x720 [V] -1; id registered in g_172e520 (released by sub_0a360b0); vf_4d0/vf_4d8
    I32       field_724;      // +0x724 [V] -1; returned by vf_4c8
    U8        pad_728[0x740 - 0x728];
};

// NdProcessRagdoll: vtable vt_14dce08 (204 slots), parent Character.
class NdProcessRagdoll : public Character
{
public:
    virtual ~NdProcessRagdoll();                              // +0x000 D1 0x07b7e80, +0x008 D0 0x07b7e90
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x07b79d0
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07b79c0

    // --- data, owner recon-obj-c (TU 793).  Fields [V] from 0x7b79d0 (relocate), 0x7b7a60, 0x7b7cd0.
    // Data size 0x609 (last store: byte +0x608) [V]; roles [I].
    U64*     field_5e8;   // +0x5e8 [V] pose buffer: one 16-byte bit mask per joint group (sub_07b7a60);
                          //        handed to the ragdoll layer 0xb65365ad
    void*    field_5f0;   // +0x5f0 [V] sub_09f88d0(anim control)->+0x08
    void*    field_5f8;   // +0x5f8 [V] 0 (sub_07b7a60); relocated
    U32      field_600;   // +0x600 [V] GetSkeleton(anim control)->+0x04
    U32      pad_604;
    U8       field_608;   // +0x608 [V] the layer 0x711d8d5b animation was started with flag b (sub_07b7cd0)
};

// ParticleSpawner: vtable vt_14dc1a0 (58 slots), parent NdLocatableObject.
class ParticleSpawner : public NdLocatableObject
{
public:
    ParticleSpawner() {}   // inlined into the factory 0x7aaeb0: m_particle = {0, 0} [V]
    virtual ~ParticleSpawner();                               // +0x000 D1 0x07ab120, +0x008 D0 0x07ab180
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x07ab1f0
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07aaf80
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x07ab3b0
    virtual U32 vf_80();                                         // +0x080 0x07ab900
    virtual void ProcessUpdate();                                // +0x090 0x07ab200
    virtual void vf_128();                                       // +0x128 0x07ab890
    virtual void vf_1c0(U64 a1, U64 a2, U64 a3);                 // +0x1c0 0x07ab8a0

    // Fields (recon-obj-f, TU 785).  Names [I]; spawn-info keys are SIDs [V].
    StringId32      m_effectId;     // +0x13c [V] spawn key 0xe57536b9; Init fails (0xcf10002) when 0
    U16             m_levelStamp;   // +0x140 [V] copy of particle manager +0xf0c when the effect was spawned
    U8              pad_142[6];
    Unk_ParticleRef m_particle;     // +0x148 [V] {pointer, generation} of the spawned effect
    U8              m_flags;        // +0x158 [V] 0x1 stopped by event (no respawn); 0x2 key 0x392f5b59;
                                    //        0x4 key 0xae00db4d (bits 1/2 go to sub_08cee40); 0x8 key 0xe6427fe1 (kill flag)
    U8              pad_159[7];
    Unk_Vec4        m_color;        // +0x160 [V] key 0x71e73c6c (default constant 0x111cd80) -> sub_08cf490
    float           m_alpha;        // +0x170 [V] key 0xe13adc9f (default 1.0) -> sub_08cf520
    float           m_timeScale;    // +0x174 [V] 1.0 -> sub_08cf5a0
    // Data size 0x178 (sizeof 0x180): WaterfallEffectSpawner stores a float at +0x178 [V 0x7da3d6].
};

// WaterfallEffectSpawner: vtable vt_14e10a8 (58 slots), parent ParticleSpawner.
class WaterfallEffectSpawner : public ParticleSpawner
{
public:
    WaterfallEffectSpawner() { sub_0935bc0((Unk_CastJob*)m_rayJob); }   // inlined into the factory 0x7da620 [V]
    virtual ~WaterfallEffectSpawner();                        // +0x000 D1 0x07da680, +0x008 D0 0x07da6c0
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07da380
    virtual void ProcessUpdate();                                // +0x090 0x07da400

    // Fields (recon-obj-f, TU 815).  Names [I].
    float m_rayHeight;     // +0x178 [V] spawn key 0x438447fb (default 0): ray start above the spawner
    U32   pad_17c;
    U8    m_rayJob[0xd0];  // +0x180 [V] ray-cast job (ctor sub_0935bc0, dtor sub_0927c10; same type as Character +0x4a0)
    U8    m_unk_250[0x10]; // +0x250 UNRESOLVED: untouched by TU 815 (rest of the job object or padding)
};

// ParticleMultiSpawner: vtable vt_14e1288 (58 slots), parent NdLocatableObject.
class ParticleMultiSpawner : public NdLocatableObject
{
public:
    virtual ~ParticleMultiSpawner();                          // +0x000 D1 0x07dae40, +0x008 D0 0x07daee0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x07dbdd0
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x07da8b0
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x07db760
    virtual U32 vf_80();                                         // +0x080 0x07dbec0
    virtual void ProcessUpdate();                                // +0x090 0x07daf90
    virtual void vf_128();                                       // +0x128 0x07dbeb0

    ParticleMultiSpawner()   // inlined into the factory 0x7da7c0 [V]
        : m_particles(NULL), m_spawners(NULL), m_queryHandle(-1), pad_154(0), m_positions(NULL), m_prevHeights(NULL),
          m_states(NULL), m_count(0) {}

    // Fields (recon-obj-f, TU 816).  Names [I]; spawn-info keys are SIDs [V].  One effect per
    // entity spawner listed under key 0x1cf04f9e.
    U32              pad_13c;
    Unk_ParticleRef* m_particles;     // +0x140 [V] new[count]
    EntitySpawner**  m_spawners;      // +0x148 [V] spawners looked up by id (sub_07a0730)
    I32              m_queryHandle;   // +0x150 [V] -1; async surface query of g_1a999a0 (sub_0c129d0 / sub_0c12d30)
    U32              pad_154;
    struct Unk_Float3* m_positions;   // +0x158 [V] query positions, allocated when flag 0x10 or a rise/fall effect is set
    float*           m_prevHeights;   // +0x160 [V] last queried height per spawner (rise/fall effects only)
    U8*              m_states;        // +0x168 [V] 0x1 rise/fall effect fired, 0x2 moving up, 0x4 has an effect id, 0x8 no spawner
    Unk_Vec4         m_color;         // +0x170 [V] multiplies each spawner's colour (0x71e73c6c)
    float            m_alpha;         // +0x180 [V] multiplies each spawner's alpha (0xe13adc9f)
    float            m_timeScale;     // +0x184 [V]
    U32              m_count;         // +0x188 [V] spawners found
    U16              m_levelStamp;    // +0x18c [V] particle manager +0xf0c at the last update
    U8               m_flags;         // +0x18e [V] as ParticleSpawner bits 0..3; 0x10 key 0x07f2d60d (follow the queried surface)
    U8               pad_18f;
    StringId32       m_riseEffect;    // +0x190 [V] key 0x9374b24d: spawned when the surface starts rising
    StringId32       m_fallEffect;    // +0x194 [V] key 0x4aa6f234: spawned when it starts falling
    float            m_riseSpeed;     // +0x198 [V] key 0xa164b413: minimum speed for m_riseEffect
    float            m_fallSpeed;     // +0x19c [V] key 0xe0fa0b53: minimum speed for m_fallEffect
};

// ===========================================================================
// Process state-machine types (added by recon-obj-c).  Layout-identical copies of the
// definitions private to src/shared/ndlib/process/process.cpp (TU 1220), which does not
// include this header; keep both identical.  Every state class of this batch
// (<Class>::Active / Dead / Dropped ...) derives from Unk_ProcessStateObj and is created
// by a "$StateFactory" (new State, m_pRecord = record); records are built by sub_001b9a0.
// ===========================================================================
struct Unk_StateRecord;
class Unk_ProcessStateObj;
typedef Unk_ProcessStateObj* (*Unk_StateFactoryFn)(const Unk_StateRecord* pRecord, void* pMem);
struct Unk_StateRecord
{
    const char*        m_className;   // +0x00 [V]
    const char*        m_stateName;   // +0x08 [V]
    Unk_StateFactoryFn m_factory;     // +0x10 [V]
    StringId32         m_stateId;     // +0x18 [V] SID(m_stateName)
    I32                m_priority;    // +0x1c [V]
};
void sub_001b9a0(Unk_StateRecord* pRecord, const char* className, const char* stateName,
                 Unk_StateFactoryFn factory, StringId32 stateId, I32 priority);   // TU 3
bool sub_0a802a0(Process* p, const Unk_StateRecord* pState);                     // request state (process.cpp)
class Unk_ProcessStateObj
{
public:
    virtual ~Unk_ProcessStateObj();                                    // +0x00/+0x08 0xa7d4a0 / 0xa7d4b0
    virtual void OnEvent(Unk_Event* pEvent);                           // +0x10 0xa7d4c0
    virtual void Enter() {}                                            // +0x18
    virtual void Exit() {}                                             // +0x20
    virtual void Update() {}                                           // +0x28
    virtual void Relocate(I64 delta, uintptr_t lo, uintptr_t hi);      // +0x30 0xa7d4d0

    Process*               m_pOwner;   // +0x08 [V]
    const Unk_StateRecord* m_pRecord;  // +0x10 [V]
};

// ===========================================================================
// Per-TU sections: non-virtual prototypes, shared helper types (one section per TU owner)
// ===========================================================================

// ---- TU 809 (NdLocatableObject; recon-obj-b) ----
struct Unk_TypeRecord;
extern Unk_TypeRecord g_1645df0;   // type record "NdLocatableObject"
extern Unk_TypeRecord g_1645e80;   // type record "NdLocatableSnapshot"
NdLocatableObject*         sub_07cd6c0(Process* p);                // 0x7cd6c0 checked downcast [I]
const NdLocatableObject*   sub_07cd700(const Process* p);          // 0x7cd700 same, const [I]
NdLocatableSnapshot*       sub_07cd860(ProcessSnapshot* p);        // 0x7cd860 checked downcast [I]
const NdLocatableSnapshot* sub_07ce0a0(const ProcessSnapshot* p);  // 0x7ce0a0 same, const [I]
ProcessSnapshot*           sub_07cd8c0(NdLocatableObject* p);      // 0x7cd8c0 create snapshot (= vf_170) [I]
Unk_TypeRecord*            sub_07ce090();                          // 0x7ce090 &g_1645e80
// Outside the batch, used here:
Process* sub_0a6c2d0(const RigidBody* pBody);   // 0xa6c2d0 (TU 1198) process owning a rigid body [I] (76 callers)

// ---- TU 783 (nd-drawable-object.cpp; recon-obj-b) ----
// State "Active" (vtable 0x14dc0d8, record g_1644460, priority 6) [N].  Its Enter slot holds
// 0x7e9990 (TU 818, NdGameObject's Active) and Update calls 0x7e99a0 first, so the original
// derives it from NdGameObject::Active [I]; modelled on Unk_ProcessStateObj until that class
// exists here.  NdSimpleObject::Active (0x14de500) inherits this Update.
class NdDrawableObject::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active() {}                                          // 0x7a7e50 / 0x7a7e60
    virtual void Update();                                            // 0x7a7e30
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x7a71d0
};
extern Unk_TypeRecord  g_16443d0;   // type record "NdDrawableObject"
extern Unk_StateRecord g_1644460;   // NdDrawableObject "Active"

// ---- TU 805 (NdRigidBodyObject; recon-obj-b) ----
class NdRigidBodyObject::Active : public NdDrawableObject::Active   // vtable 0x14dff70
{
public:
    virtual ~Active() {}                                          // 0x7c4940 / 0x7c4950
    virtual void Update();                                            // 0x7c4810
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x7c4560
};
extern Unk_TypeRecord  g_1645a38;   // type record "NdRigidBodyObject"
extern U8              g_1645ac8[]; // type alias "ProcessRigidBody" -> NdRigidBodyObject (Unk_TypeAlias)
extern Unk_StateRecord g_1645ae8;   // NdRigidBodyObject "Active"

// ---- TU 798 (SimplePhysicsObject; recon-obj-b) ----
extern Unk_TypeRecord  g_16453a8;   // type record "SimplePhysicsObject" (parent NdRigidBodyObject)

// ---- TU 795 (nd-simple-object.cpp; recon-obj-b) ----
class NdSimpleObject::Active : public NdDrawableObject::Active   // vtable 0x14de500; Update inherited [V]
{
public:
    virtual ~Active() {}                                          // 0x7baef0 / 0x7baf00
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x7bae30
};
extern U16             g_1645260;   // low byte set: NdSimpleObject::vf_350 never puts objects to sleep
extern Unk_TypeRecord  g_1645268;   // type record "NdSimpleObjectLarge"
extern Unk_TypeRecord  g_16452f8;   // type record "NdSimpleObject"
extern Unk_StateRecord g_1645388;   // NdSimpleObject "Active"
NdSimpleObjectLarge*       sub_07b93b0(Process* p);         // checked downcasts [I]
const NdSimpleObjectLarge* sub_07b93f0(const Process* p);
NdSimpleObject*            sub_07ba100(Process* p);
const NdSimpleObject*      sub_07ba140(const Process* p);

// ---- TU 819 (process-char-cloth.cpp; recon-obj-b) ----
extern Unk_TypeRecord g_16464a8;    // type record "ProcessCharCloth" (parent NdMultiAttachable, 0x40000)
bool sub_07ecf10(const Unk_Event* pEvent);   // 0x7ecf10 message is one of the 17 cloth events [I]

// ---- TU 813 (nd-attachable-object.cpp; recon-obj-b) ----
class NdAttachableObject::Active : public NdDrawableObject::Active   // vtable 0x14e0f80
{
public:
    virtual ~Active() {}                                          // 0x7d8580 / 0x7d8590
    virtual void OnEvent(Unk_Event* pEvent);                          // 0x7d73e0
    // Update 0x7d7030 (not reconstructed); Enter 0x7e9990 (NdGameObject)
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x7d39c0
};
class NdAttachableObject::Dropped : public Unk_ProcessStateObj      // vtable 0x14e0fc8
{
public:
    virtual ~Dropped() {}                                            // 0x7d85b0 / 0x7d85c0
    virtual void OnEvent(Unk_Event* pEvent);                          // 0x7d7f30
    virtual void Exit();                                              // 0x7d7f00
    virtual void Update();                                            // 0x7d7cb0
    virtual void Enter();                                             // 0x7d7990
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x7d3a00
};
class NetDroppedBase_ : public NdDrawableObject::Active {};       // INFERRED: Update calls 0x7a7e30 first
class NdAttachableObject::NetDropped : public NetDroppedBase_     // vtable 0x14e1010, 0x20 bytes
{
public:
    NetDropped() { field_18 = 0; }
    virtual ~NetDropped() {}                                         // 0x7d85e0 / 0x7d85f0
    virtual void OnEvent(Unk_Event* pEvent);                          // 0x7d80e0
    virtual void Exit();                                              // 0x7d82f0
    virtual void Enter();                                             // 0x7d80f0
    virtual void Update();                                            // 0x7d8250
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x7d3a40
    U32 field_18;   // +0x18 [V] 0
    U8  field_1c;   // +0x1c [V] cleared when the frame was refreshed (Update)
};
extern Unk_TypeRecord  g_1645f30;   // type record "NdAttachableObject" (parent NdDrawableObject)
extern Unk_StateRecord g_1645fc0, g_1645fe0, g_1646000;   // Active, Dropped, NetDropped
NdAttachableObject*       sub_07d3a90(Process* p);    // checked downcasts [I]
const NdAttachableObject* sub_07d3ad0(const Process* p);

// ---- TU 820 (nd-bg-anim-object.cpp; recon-obj-b) ----
class NdBgAnimObject::Active : public NdSimpleObject::Active     // vtable 0x14e28b8
{
public:
    virtual ~Active();                                                // 0x7ed960 / 0x7ed970
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x7ed8b0
};
// Per-frame list of objects whose mappings the async job applies (64 records max).
struct Unk_BgAnimJob
{
    I32          m_count;      // +0x00 m_numMappings
    U32          pad_04;
    I32*         m_pMapIdx;    // +0x08 &field_32f8
    void**       m_pEntries;   // +0x10 &field_418
    void*        m_pSkel;      // +0x18 anim data +0x38
    I32*         m_pJointIdx;  // +0x20 &field_2b28
    const void** m_pMappings;  // +0x28 &field_1b88
};
extern Unk_BgAnimJob g_1646610[64];
extern Unk_TypeRecord  g_1646568;   // type record "NdBgAnimObject" (parent NdSimpleObject)
extern Unk_StateRecord g_1647210;   // NdBgAnimObject "Active"
void sub_07ed8f0();                 // 0x7ed8f0 clears g_1646600

// ---- TU 822 (nd-buoyant-object.cpp; recon-obj-b) ----
class NdBuoyantObject::Active : public NdSimpleObject::Active    // vtable 0x14e2fe0
{
public:
    virtual ~Active();                                                // 0x7ee4b0 / 0x7ee4c0
    virtual void Update();                                            // 0x7ee3b0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x7ee420
};
extern Unk_TypeRecord  g_1647238;   // type record "NdBuoyantObject" (parent NdSimpleObject)
extern Unk_StateRecord g_16472c8;   // NdBuoyantObject "Active"
NdBuoyantObject*       sub_07ede40(Process* p);       // checked downcasts [I]
const NdBuoyantObject* sub_07ede80(const Process* p);

// ---------------------------------------------------------------------------
// TU 794 nd-effect-control.cpp (recon-obj-d)
// ---------------------------------------------------------------------------
#include "unk/bound-frame.h"   // BoundFrame (Unk_EffInfo)
#include "unk/simd-vec.h"

// Process handle with a clearing constructor (as in Unk_EffInfo: each handle is
// stored {0, 0} before anything else).  [V]
struct Unk_EffHandle
{
    Unk_ProcessHandleRec* m_pRec;   // +0x00
    U32                   m_id;     // +0x08 Process+0x8c
    U32                   pad_0c;
    Unk_EffHandle() : m_pRec(NULL), m_id(0) {}
};

// Effect record, 0x190 bytes (constructors 0x7b8050 / 0x7b8180 / 0x7b8330, reset
// 0x7b7f50; 16 callers of the default constructor).  Original name UNRESOLVED.
struct Unk_EffInfo
{
    U32           field_00;     // +0x00
    U32           field_04;     // +0x04 [V] ctor arg 1
    U32           field_08;     // +0x08 [V] ctor arg 2
    U32           pad_0c;
    Unk_EffHandle m_hOwner;     // +0x10 [V] cleared by Reset [I role]
    Unk_EffHandle m_hTarget;    // +0x20 [V] process passed to 0x7b8180
    Unk_EffHandle field_30;     // +0x30 [V] cleared by the constructors only
    float         field_40;     // +0x40 [V] 1.0
    float         field_44;     // +0x44 [V] FLT_MAX
    U32           field_48;
    float         field_4c;     // +0x4c [V] 1.0
    float         field_50;     // +0x50 [V] -1.0
    float         field_54;     // +0x54 [V] -1.0
    U8            field_58;     // +0x58 [V] ctor byte argument
    U8            field_59;     // +0x59 [V] same value
    U8            pad_5a[0xe];
    U32           field_68;     // +0x68 [V]
    U8            pad_6c[0x24];
    U32           field_90;     // +0x90 [V] 3
    U32           field_94;     // +0x94 [V] 3
    U8            pad_98[0x18];
    Unk_Vec4      m_rot;        // +0xb0 [V] identity quaternion (0,0,0,1)
    U8            pad_c0[0x48];
    U64           field_108;    // +0x108 [V] last ctor argument
    BoundFrame    m_frame;      // +0x110 [V]
    U8            pad_170[0x20];

    Unk_EffInfo();                                                                     // 0x7b8050
    Unk_EffInfo(U32 a1, U32 a2, Process* pTarget, U32 a4, U8 a5, U64 a6);             // 0x7b8180
    Unk_EffInfo(U32 a1, U32 a2, const BoundFrame& frame, U8 a4, U64 a5);              // 0x7b8330
    void Reset();                                                                      // 0x7b7f50
};
const void* sub_07b9030(void* pUnused, Process* a, Process* b, const void* pDefault, StringId32 defunId); // eval EFF defun
void sub_07b7f40();   // register the EFF script observer (GameInitInternal)

// ---------------------------------------------------------------------------
// TU 787 targetable.cpp (recon-obj-d)
// ---------------------------------------------------------------------------
// Aim/target spots of a game object.  NdGameObject +0x170 points at one (0x7e27b0
// returns it).  Original class name UNRESOLVED (file targetable.cpp); 'kNumSpots',
// 'IsSpotValid(index)', 'AddSpot', 'RemoveSpot' from assert text [N].
struct Unk_TargetSpot   // 0x30 bytes [V]
{
    Unk_Vec4 m_pos;        // +0x00 [V] current world position
    Unk_Vec4 m_prevPos;    // +0x10 [V] position before the last update
    U8       field_20;     // +0x20 [V] 0
    U8       m_attachIdx;  // +0x21 [V] attach point index, 0xff = none
    Unk_TargetSpot() : m_pos(_mm_setzero_ps()), m_prevPos(_mm_setzero_ps()), field_20(0), m_attachIdx(0xff) {}
    void sub_07b0c20(const void* pAttachSystem);   // 0x7b0c20 advance: prev = pos, pos = attach position
};

struct Unk_Targetable
{
    enum { kNumSpots = 15 };              // [N 'index < kNumSpots'] value [V]
    Unk_TargetSpot m_spots[kNumSpots];    // +0x000 [V]
    U16            m_validMask;           // +0x2d0 [V] bit per valid spot
    U16            m_numSpots;            // +0x2d2 [V]
    U32            pad_2d4;
    Unk_EffHandle  m_hOwner;              // +0x2d8 [V] owning game object
    U8             pad_2e8[8];
    Unk_Vec4       m_velocity;            // +0x2f0 [V] owner velocity (delta / dt)
    Unk_Vec4       m_lastPos;             // +0x300 [V] owner position at the last update
    U32            field_310;             // +0x310 [V] 0
    U32            field_314;             // +0x314 [V] 0
    U8             field_318;             // +0x318 [V] 0
    U8             pad_319[7];

    Unk_Targetable(Process* pOwner);                          // 0x7b0920
    bool     IsSpotValid(U32 index) const                     // inlined [N assert text]
    {
        return index < kNumSpots && (m_validMask & (1u << index)) != 0;
    }
    Process* sub_07b0b00();                                   // owner (access-checked)
    Process* sub_07b0b90() const;                             // same body
    void     sub_07b0c60(const void* pAttachSystem);          // per-frame update
    U32      AddSpot(U32 index, const Unk_TargetSpot& spot);  // 0x7b0e90 [N]
    void     RemoveSpot(U32 index);                           // 0x7b0f80 [N]
};
Unk_Targetable* sub_07b0890(const Unk_ProcessHandle* pHandle);   // targetable of the game object in a handle
U32  sub_07b1050(void* pUnused, U32 a);                          // (a + 1) & 0xe
void sub_07b1060();                                              // empty

// ---------------------------------------------------------------------------
// TU 818 nd-game-object.cpp (owner recon-obj-a)
// ---------------------------------------------------------------------------
extern U8 g_1646278[];   // type record "NdGameObject" [N] (same declaration as ss-instance.cpp)
extern U8 g_1646308[];   // type record "NdGameObjectSnapshot" [N]
NdGameObject*       sub_07dbfd0(Process* p);                 // checked downcast (NULL if not a game object)
const NdGameObject* sub_07dc010(const Process* p);           // same, const
void  sub_07dc5c0(NdGameObject* pObj, bool b);               // block / unblock the nav poly under the object [I]
void  sub_07dc720(NdGameObject* pObj);                       // send vf_50 to attached children [I]
void  sub_07dc7b0(NdGameObject* pObj);                       // free probe-tree weight controls
ProcessSnapshot*            sub_07dc940(NdGameObject* pObj); // create snapshot through g_1646308
void*                       sub_07dc960();                   // &g_1646308
NdGameObjectSnapshot*       sub_07dc970(ProcessSnapshot* p); // checked downcast
const NdGameObjectSnapshot* sub_07dc9b0(const ProcessSnapshot* p);
void*    sub_07dcab0(NdGameObject* pObj);                    // field_158 (anim / skeleton data [I])
Unk_Vec4 sub_07dcbe0(NdGameObject* pObj);                    // bounding sphere from the anim data
void*    sub_07dcc00(NdGameObject* pObj);                    // field_150 (anim control [I])
U32      sub_07dcc10(U32 baseId, I32* pIndexOut);            // "<base>-<n>" string id

// ---------------------------------------------------------------------------
// TU 801 character.cpp, TU 793 nd-process-ragdoll.cpp, TU 807 character-manager.cpp
// (owner recon-obj-c)
// ---------------------------------------------------------------------------
extern Unk_TypeRecord g_1645530;   // type record "Character" [N]
extern Unk_TypeRecord g_1645630;   // type record "CharacterSnapshot" [N]
extern Unk_TypeRecord g_1645128;   // type record "NdProcessRagdoll" [N]
void*    sub_07be670(Process* p);                  // checked downcast to Character (as in gamelib-script.h)
const Process* sub_07be6b0(const Process* p);      // same, const
bool     IsRagdollPhysicalized(Character* self);   // 0x7bee70 [string-evidence]
void     FadeOutRagdollPower(float t, Character* self);            // 0x7c00b0 [DB]
void     sub_07bfbe0(float t, Character* self, bool b, U32 a2);    // go ragdoll (blend t) [I]
void     sub_07bff10(Character* self);                             // leave ragdoll [I]
void     sub_07c0020(float t, Character* self);                    // fade the ragdoll power [I]
void*    sub_07c01e0(Character* self);                             // the composite ragdoll [I]
void     sub_07bec40(Character* self, I32 mode);                   // set mode +0x5a0 [I]
Process* sub_07bf8f0(Character* self);                             // process of the handle +0x3f0
U32      sub_07c1f30(Character* self, U32 max, Process** pOut);    // nearby characters (cached per frame)
void     CreateRagdollPoseNode(Character* self);                   // 0x7b7c20 [DB]
bool     sub_07b7cd0(NdProcessRagdoll* self, StringId32 anim, bool b);   // play on layer 0x711d8d5b [I]

// Character manager (TU 807).  Singleton s_pSingleton = g_1645d10 [N: assert 's_pSingleton == NULL'].
// Class name UNRESOLVED.  0x30 bytes [V: Init allocates 0x30].
class Unk_CharacterListener   // vtable 0x14dfff8 (2 slots, both empty in the base) [V]
{
public:
    virtual void OnRegister(Process* pChar);     // +0x00 0x7ca070, called by Register [I name]
    virtual void OnUnRegister(Process* pChar);   // +0x08 0x7ca080, called by UnRegister [I name]
    Unk_CharacterListener* m_pNext;              // +0x08 [V]
    Unk_CharacterListener* m_pPrev;              // +0x10 [V]
};
struct Unk_CharacterManager
{
    Unk_ProcessHandle*    m_pHandles;            // +0x00 [V]
    U32                   m_maxCharacterCount;   // +0x08 [N assert text]
    I32                   m_characterCount;      // +0x0c [N assert text]
    Unk_CharacterListener m_listeners;           // +0x10 [V] list sentinel
    U32                   m_listenerCount;       // +0x28 [V] 0 (role [I])
    U32                   pad_2c;

    explicit Unk_CharacterManager(U32 maxCount);         // 0x7c93f0
    static void       Init(U32 maxCount);                // 0x7c92d0 [N]
    Process*          GetCharacter(U32 index);           // 0x7c9500 [N]
    Unk_ProcessHandle GetCharacterHandle(U32 index);     // 0x7c9b10 [N]
    void              Register(Process* pChar);          // 0x7c9660 [N]
    bool              UnRegister(Process* pChar);        // 0x7c97c0 [N]
};
extern void* g_1645d10;                                  // s_pSingleton (Unk_CharacterManager*), as in gamelib-script.h
void* sub_07c99c0(void* pMgr, StringId32 id);            // character by user id (special ids) [I]
I32   sub_07c9cb0(void* pMgr, U8 team, Process** pOut, U32 max);       // living characters passing the relation test
void  sub_07c9b70(void* pMgr, const Unk_Vec4* pPos, Process** pList, U32 count);   // sort by distance
void  sub_07c9d70(Unk_CharacterManager* self);            // leg raycaster updates, players first
void  sub_07c9fd0(Unk_CharacterManager* self);
void  sub_07ca030(Unk_CharacterManager* self, Unk_CharacterListener* l);   // add listener

// ---- TU 785 (particle-spawner.cpp; recon-obj-f) ----
// Particle manager g_16970f0 (TU of 0x8cxxxx, outside the batch; roles [I]).  Same
// prototypes as the private copies in src/shared/gamelib/script/nd-script-funcs.cpp.
extern U8 g_16970f0[];   // +0xf0c U16 level/generation stamp, +0xf88 U8 [V]
Unk_ParticleRef sub_08cffe0(void* pMgr, const BoundFrame* pFrame, StringId32 effect, Unk_ProcessHandleRec* rec, U32 pid,
                            const char* file, int line);              // spawn at a bound frame
void  sub_08ce0a0(void* pMgr, const Unk_ParticleRef* pRef, bool b);   // kill
bool  sub_08cf1b0(void* pMgr, const Unk_ParticleRef* pRef, const BoundFrame* pFrame);
bool  sub_08cf490(void* pMgr, const Unk_ParticleRef* pRef, const Unk_Vec4* pColor);
bool  sub_08cf520(void* pMgr, const Unk_ParticleRef* pRef, float alpha);
bool  sub_08cf5a0(void* pMgr, const Unk_ParticleRef* pRef, float timeScale);
bool  sub_08cee40(void* pMgr, const Unk_ParticleRef* pRef, bool a, bool b);
bool  sub_08ce1a0(void* pMgr, const Unk_ParticleRef* pRef, U32 id, float f);
bool  sub_08ce270(void* pMgr, const Unk_ParticleRef* pRef, U32 id, const Unk_Vec4* pVec);
bool  sub_08cf040(void* pMgr, const Unk_ParticleRef* pRef, Unk_Vec4 pos, Unk_Vec4 rot);   // move to a world locator (args copied by the callers) [I]
extern Unk_TypeRecord g_1644488;   // type record "ParticleSpawner"
ParticleSpawner*       sub_07aaf00(Process* p);         // checked downcast [I]
const ParticleSpawner* sub_07aaf40(const Process* p);   // same, const [I]

// ---- TU 790 (no path; recon-obj-e) ----
// Hit-point controller interface (vtable vt_14dc680: destructor + 51 pure virtual slots
// [V: __cxa_pure_virtual data imports]).  Its only implementation in the image is
// Unk_HealthCtrl (tu_0790.cpp, vtable vt_14dc838), created by sub_07b21b0 and kept at
// Character +0x3e8 (Character Init 0x7bea00) and by 0x467a80.  Roles [I]: the slot
// 0x7b2190 maps the mode (+0x54) to "invalid" / "mortal" / "cannot-die" / "invincible"
// [string table 0x14dc9f0]; times are clock ticks of 1/300 s.  Slot names vf_<offset>.
struct Unk_HealthParams;   // Init argument (tu_0790.cpp)
class Unk_HealthIface
{
public:
    virtual ~Unk_HealthIface();                                  // +0x00 0x7b2170 / +0x08 0x7b2180
    virtual void  vf_10(const Unk_HealthParams* p) = 0;          // Init from parameters
    virtual void  vf_18(U32 damage, bool a2, bool a3) = 0;       // apply damage [I]
    virtual bool  vf_20(I32 amount) = 0;                         // would this damage kill [I]
    virtual bool  vf_28() = 0;                                   // dead [I]
    virtual void  vf_30() = 0;                                   // clear lives / counters, set health 0
    virtual bool  vf_38() = 0;                                   // +0x4c above vf_108
    virtual void  vf_40(float f) = 0;                            // set +0x4c
    virtual float vf_48() = 0;                                   // +0x4c
    virtual void  vf_50(I32 health) = 0;                         // set health (stamps damage / heal time)
    virtual void  vf_58(I32 max) = 0;                            // set +0x3c (max per life)
    virtual void  vf_60(I32 bonus) = 0;                          // set +0x44 (max bonus), add the increase
    virtual void  vf_68(float rate) = 0;                         // set +0x2c regen rate
    virtual void  vf_70(float delay) = 0;                        // set +0x28 regen delay
    virtual void  vf_78(I32 health, const I32* pTime) = 0;       // restore health and damage time
    virtual Unk_ProcessFrames vf_80() const = 0;                 // damage time (+0x20)
    virtual Unk_ProcessFrames vf_88() const = 0;                 // ticks since damage
    virtual Unk_ProcessFrames vf_90() const = 0;                 // heal time (+0x24)
    virtual Unk_ProcessFrames vf_98() const = 0;                 // ticks since heal
    virtual I32   vf_a0() = 0;                                   // health cached at the last update (+0x34)
    virtual float vf_a8() = 0;                                   // vf_a0 / vf_b8
    virtual I32   vf_b0() = 0;                                   // current health including regeneration
    virtual I32   vf_b8() = 0;                                   // max health (+0x3c + +0x44)
    virtual I32   vf_c0() = 0;                                   // +0x38
    virtual float vf_c8() = 0;                                   // regen rate (+0x2c)
    virtual bool  vf_d0() = 0;                                   // regenerating now
    virtual I32   vf_d8() = 0;                                   // lives (+0x08 + 1)
    virtual I32   vf_e0() = 0;                                   // max lives (+0x40)
    virtual float vf_e8() = 0;                                   // health fraction of one life
    virtual void  vf_f0() = 0;                                   // add a life (up to +0x40)
    virtual void  vf_f8(I32 v) = 0;                              // set +0x48
    virtual I32   vf_100() = 0;                                  // +0x48, or vf_b8 when negative
    virtual float vf_108() = 0;                                  // health fraction over all lives
    virtual float vf_110() = 0;                                  // health fraction (regen included, 1 with spare lives)
    virtual void  vf_118(const Unk_Vec4* pVec, float f) = 0;     // set +0x10 / +0x50
    virtual bool  vf_120(Unk_Vec4* pOut) = 0;                    // get +0x10; +0x50 > 0
    virtual I32   vf_128(bool a1) = 0;                           // mode (+0x54); 0 when a1 and !+0x58
    virtual void  vf_130(I32 mode, bool a2) = 0;                 // set mode, then vf_f8
    virtual bool  vf_138() = 0;                                  // +0x58
    virtual void  vf_140(float f) = 0;                           // +0x64 = min(vf_148 + f, +0x68)
    virtual float vf_148() = 0;                                  // +0x64 decayed by +0x6c per second
    virtual float vf_150() = 0;                                  // +0x68
    virtual void  vf_158(float f) = 0;                           // set +0x68
    virtual void  vf_160(float f) = 0;                           // set +0x6c
    virtual void  vf_168(const I32* pTicks) = 0;                 // +0x60 = ticks / 300
    virtual void  vf_170(float scale) = 0;                       // set +0x70 (damage scale)
    virtual float vf_178() = 0;                                  // +0x78 grown by +0x80 per second, max +0x7c
    virtual float vf_180() = 0;                                  // +0x7c
    virtual void  vf_188(float f) = 0;                           // +0x78 = max(vf_178 - f, 0)
    virtual float vf_190() = 0;                                  // vf_178 / +0x7c
    virtual void  vf_198() = 0;                                  // +0x78 = vf_180
    virtual void  vf_1a0() = 0;                                  // vf_50(vf_b0), restamp damage time
};
Unk_HealthIface* sub_07b21b0();            // 0x7b21b0 new Unk_HealthCtrl (0xb0 bytes)
const char*      sub_07b2190(I32 mode);    // 0x7b2190 mode name ("invalid" for -1, "???" out of range)

// ---- TU 815 (no path: WaterfallEffectSpawner; recon-obj-f) ----
extern Unk_TypeRecord g_1646028;   // type record "WaterfallEffectSpawner"

// ---- TU 816 (particle-multi-spawner.cpp; recon-obj-f) ----
struct Unk_Float3 { float x, y, z; };   // 12-byte position (stored component-wise) [V]
extern Unk_TypeRecord g_16460d8;   // type record "ParticleMultiSpawner"
ParticleMultiSpawner*       sub_07da830(Process* p);         // checked downcast [I]
const ParticleMultiSpawner* sub_07da870(const Process* p);   // same, const [I]

// ---- TU 804 (smoke-bomb-list.cpp; recon-obj-f) ----
// Active smoke clouds (spheres with an expiry tick) behind a reader/writer spin lock.
// 'm_numSmokeBombs' [N assert text in CleanupList]; class name SmokeBombList [I from the
// file name].  One instance, returned by sub_07c4000 (17 callers, e.g.
// $script::is-line-in-smoke).  sizeof 0x1f8 [V: guard-initialised static 0x1645830].
class SmokeBombList
{
public:
    enum { kMaxSmokeBombs = 20 };
    SmokeBombList() : m_lastFrame(0), m_numSmokeBombs(0), m_lock(0)
    { for (int i = 0; i < kMaxSmokeBombs; i++) m_expireTick[i] = 0; }

    void sub_07c4070(const Unk_Vec4& pos, float radius, float seconds);   // add (drops it when 19 are active)
    void CleanupList();                                                  // 0x7c4110 [N] drop expired, once per frame
    void sub_07c4220();                                                  // remove all
    bool sub_07c4260(const Unk_Vec4& pt);                                // point inside any cloud
    bool sub_07c4330(const Unk_Vec4& a, const Unk_Vec4& b);              // segment a-b touches any cloud
    I32  sub_07c4400();                                                  // number of clouds
    Unk_Vec4 sub_07c4450(I32 i);                                         // centre of cloud i
    float sub_07c44b0(I32 i);                                            // radius of cloud i

    U64          m_lastFrame;                     // +0x000 [V] frame counter at the last cleanup
    I32          m_numSmokeBombs;                 // +0x008 [N]
    U32          pad_0c;
    Unk_Vec4     m_pos[kMaxSmokeBombs];           // +0x010 [V]
    float        m_radius[kMaxSmokeBombs];        // +0x150 [V]
    I32          m_expireTick[kMaxSmokeBombs];    // +0x1a0 [V] clock tick at which it expires
    volatile I64 m_lock;                          // +0x1f0 [V] bit 63 writer, low bits reader count
};
SmokeBombList* sub_07c4000();   // the instance (function-local static)

// ---- TU 811 (path unknown; recon-obj-f) ----
// Faction relation table: n factions (names, SIDs) and two n*n bit matrices.  Relation
// values 0 neutral, 1 friendly, 2 enemy [V: legend '(. = neutral, + = friendly, - = enemy)'
// printed by the dump 0x7ce780].  Global instance g_1645f10.  NdGameObject +0x178 holds
// the object's faction index (0xff none).  Class / member names [I].
struct Unk_FactionEntry      // 0x10 bytes [V]
{
    const char* m_name;      // +0x00 [V]
    StringId32  m_id;        // +0x08 [V] SID(m_name)
    StringId32  m_id2;       // +0x0c [V] SID of the optional second name, else 0
};
// INFERRED: a one-byte faction index passed by value as a one-member struct.  The callee
// zero-extends sil itself [V 0x7ce753] and a caller passes a plain dword load [V 0x217b05], so
// the argument carries no zero-extension guarantee, which no plain 8-bit integer type gives.
struct Unk_FactionArg
{
    U8 m_index;
    Unk_FactionArg(U8 index) : m_index(index) {}
};
struct Unk_FactionTable
{
    U8                m_count;        // +0x00 [V] at most 0x100 names are read
    U8                pad_01[7];
    U8*               m_enemyBits;    // +0x08 [V] bit (count*j + i)
    U8*               m_friendBits;   // +0x10 [V]
    Unk_FactionEntry* m_entries;      // +0x18 [V]

    void        sub_07ce270();                                             // clear (no free)
    void        sub_07ce290(const char* const* names, const char* const* names2);   // build from NULL-terminated name lists
    void        sub_07ce420();                                             // free and clear
    const char* sub_07ce210(U8 i) const;                                   // name or "<unknown>"
    StringId32  sub_07ce250(U8 i) const;                                   // id or 0
    StringId32  sub_07ce760(U8 i) const;                                   // second id or 0
    I32         sub_07ce4e0(U8 i, U8 j) const;                             // relation 0/1/2
    bool        sub_07ce520(U8 i, U8 j) const;                             // friendly
    bool        sub_07ce550(U8 i, U8 j) const;                             // enemy
    void        sub_07ce580(U8 i, U8 j, I32 rel);                          // set both directions
    U8          sub_07ce710(StringId32 id) const;                          // index of id, 0xff if absent
    bool        sub_07ce750(Unk_FactionArg i) const;                       // i < count
    void        sub_07ce780(void* pStream) const;                          // print the matrix (stream: +0x20 puts, +0x28 printf)
};
extern Unk_FactionTable g_1645f10;
const char* sub_07ce1e0(const U8* pFaction);    // name of a faction index in g_1645f10
StringId32  sub_07ce230(const U8* pFaction);    // id of a faction index in g_1645f10
void sub_07ce480(U8* bits, U32 i);              // set bit
void sub_07ce4a0(U8* bits, U32 i);              // clear bit
bool sub_07ce4c0(const U8* bits, U32 i);        // test bit

// Cast-job helpers (shared/src/gamelib/ndphys/collision-cast.cpp TU 948, havok-collision-cast.cpp
// TU 958), same prototypes as the private copies in tu_0815.cpp / nd-phys-script-funcs.cpp (o55-ailib-1).
void sub_0927f80(Unk_CastJob* job);       // wait for completion [I]
bool sub_0935fa0(Unk_CastJob* job);       // IsValid [N assert text 'pJob->IsValid()']
void sub_0935fc0(Unk_CastJob* job);       // close the finished query [I]
bool sub_07e6460(NdGameObject* pObj);    // 0x7e6460 nd-game-object.cpp: true without a net controller (+0x2e0), else its answer (o55-ndnet-2)

// Used by ailib potential-targets.cpp (o55-ailib-2); same prototypes as the definitions.
void*    sub_07e0050(Process* pObj);              // 0x7e0050 nd-game-object.cpp: draw control (+0x148)
void*    sub_0acf4e0(void* pDrawControl);         // 0xacf4e0 draw-control.cpp: (+0x08)->+0xf0 + 0x20 [V]
float    sub_0870f40(Process* pNavChar, bool b);  // 0x870f40 nav-character.cpp (TU 874): a radius (+0x67c fallback) [V]
bool     sub_0870fc0(Process* pNavChar);          // 0x870fc0 nav-character.cpp (TU 874): answer of the +0x728 object's slot 0 [V] (o55-gjm-1)
bool     sub_086ae70(Process* pNavChar, U32 i);   // 0x86ae70 nav-character.cpp (TU 874): flag +0x58 of entry i of the +0x620 table (i >= 2: +0xc8 or +0x58 of entry 0) [V] (o55-gjm-1)
Unk_Vec4 sub_08695f0(Process* pNavChar);          // 0x8695f0 nav-character.cpp: (+0x600)->+0x2a0 vector [V]

// nd-game-object.cpp (TU 818), declared for ambient-shadows.cpp (o55-rnd-3).  The type is
// file-local to nd-game-object.cpp; these prototypes match its definitions.
struct Unk_GoAmbientOccluders;
void Shutdown(Unk_GoAmbientOccluders* ao);      // 0x7eab40 [N]
void sub_07eab30(Unk_GoAmbientOccluders* ao);   // 0x7eab30 (calls Shutdown)

// character.cpp (TU 801, defined there with this signature): vf_758(a) when vf_750 allows it.
// Declared here by o55-gaico-1 for threat-group.cpp, which passes the address of a bounding
// sphere (sub_07dcbe0) as `a` and tests the low byte of the result. [V 0x2004c3..0x2004d7]
bool sub_07c2770(Character* self, U64 a);   // 0x7c2770

// t1ps4 game/faction.cpp (TU 68): constant faction indices used with g_1645f10 and
// NdGameObject::field_178.  Declared by o55-gaico-1 for coordinator.cpp. [V]
U8 sub_0062a50();   // 0x62a50 returns 2
U8 sub_0062b40();   // 0x62b40 returns 0xff (no faction, as NdGameObject +0x178 after construction)
U8 sub_0062a70();   // 0x62a70 returns 4 (declared by o55-gkn-1 for target-appraiser.cpp)

// Appended by o55-gply-1 (bow-aim-control.cpp): gameplay/ai/point-curve.cpp (TU 872); the type
// is file-local there (also declared file-locally by npc-accuracy.cpp).
struct Unk_PointCurve;
float sub_0866810(const Unk_PointCurve* pCurve, float x);   // 0x866810 value at x
float sub_0866d50(const Unk_PointCurve* pCurve);            // 0x866d50 x of the last point

// ---- nd-game-object.cpp (TU 818) free functions; declared by o55-gint-1 for item-pickup.cpp (same
// prototypes as the definitions) ----
void sub_07dde20(NdGameObject* pObj, U32 id, bool apply);   // select the shimmer setting [I]
void sub_07ddf80(NdGameObject* pObj, float intensity);      // shimmer intensity [I]

// draw-control.cpp (TU 1266) 0xad0930: applies a flag word to every mesh entry of a draw control
// (+0x18 entries of 0x210 bytes, +0x20 count); role [I].  Appended by o55-gply-3 (flashlight.cpp).
void sub_0ad0930(void* pDrawControl, U32 flags);
// nd-game-object.cpp (TU 818); same prototypes as the definitions / nd-drawable-object.cpp's
// declaration.  Declared by o55-gint-1 for conversation-piece.cpp.
void sub_07e0100(NdGameObject* pObj, bool b);   // enable the nav blocker [I]
void sub_07e8f60(NdGameObject* p);              // called after the Active update [I]

// character.cpp (TU 801); same prototypes as the definitions.  Declared by o55-gnet-2.
void sub_07c2580(float yaw, float pitch, Character* self);   // angle limits +0x57c / +0x580 [I]
void sub_07c25a0(Character* self, const Unk_Vec4* pDir);     // facing direction +0x590 [I]

// character-util.cpp (TU 30), appended by o55-gply-3.  Custom attach point specs: array
// {specs, count}, 0x20-byte entries [V 0x37949, 0x37a99..0x37b30].
struct Unk_CustomAttachSpec
{
    StringId32 m_id;          // +0x00 [V] attach point id
    StringId32 m_jointId;     // +0x04 [V] joint name id; 0xa7cd2ff2 = no joint (index -1)
    float      m_pos[3];      // +0x08 [V] offset position
    float      m_angles[3];   // +0x14 [V] Euler angles in degrees (scaled by pi/180)
};
struct Unk_CustomAttachSpecArray
{
    const Unk_CustomAttachSpec* m_pSpecs;   // +0x00 [V]
    U32                         m_count;    // +0x08 [V]
};
void sub_0037890(...);   // 0x37890 empty (27 callers pass arguments; compiled-out debug output [I])
U32  CountCustomAttachPoints(Process* pObj, const Unk_CustomAttachSpecArray* pSpecArray);   // 0x378a0
void AddCustomAttachPoints(Process* pObj, const Unk_CustomAttachSpecArray* pSpecArray);     // 0x379a0
bool sub_0037b70(Process* pObj);   // 0x37b70

// character-hand-ik.cpp (TU 71): allocate and construct the hand IK object (0x270 bytes, vtable
// 0x147b9b8; layout file-local in that file).  Caller 0x49d6b0.  Appended by o55-gply-3.
class Unk_147b9b8;
Unk_147b9b8* sub_0066cb0();

// Callees of process-pickup.cpp (TU 362), appended by o55-gint-2.  Prototypes as declared
// locally by nd-game-object.cpp / nd-attachable-object.cpp / character.cpp; roles [I].
void sub_0ad2480(void* pDrawControl);                 // draw-control.cpp
void sub_0ad2400(void* pDrawControl, bool b);         // draw-control.cpp
void sub_0acfc90(void* pDrawControl, I32 i);          // draw-control.cpp
void sub_0acf840(void* pDrawControl, I32 i);          // draw-control.cpp
void sub_0ad11e0(void* pDrawControl, U32 id);         // draw-control.cpp
void sub_0ad09c0(void* pDrawControl, U32 flags);      // draw-control.cpp clear flags
void sub_0ad1250(void* pDrawControl);                 // draw-control.cpp (tail-calls 0x7ead60)
void sub_07e0830(NdGameObject* pObj, U32 a);
void sub_07e0830(Process* pObj, U32 a);               // nd-game-object.cpp
void sub_07e9990();
void sub_07e9990(Unk_ProcessStateObj* pState);        // nd-game-object.cpp: empty Enter of NdGameObject's Active
void sub_091dd60(void* pBody, U32 a);                 // composite-body.cpp
void sub_09f6ee0(void* pJoints, Unk_Mat44* pOut, U32 index) __asm__("_Z11sub_09f6ee0PvP9Unk_Mat44i");   // TU 1113: joint transform (object space)
void sub_0a1f8d0(void* p, const Locator* pLoc, const Locator* pJointLocs, U32 count, void* p70,
                 void* p140);                          // TU 1144 (7 arguments: [rsp] at 0x2d7fb3)

// nd-game-object.cpp (TU 818): attach system of the object (+0x168), same prototype as the
// definition.  Appended by o55-ganim-1 for t1ps4/game/anim/gesture-util.cpp.
void* sub_07e3df0(NdGameObject* pObj);   // 0x7e3df0

// character.cpp (TU 801), same prototype as the definition.  Appended by o55-gmel-1.
bool sub_07c0330(Character* self);   // 0x7c0330

// nd-game-object.cpp (TU 818) 0x7e99a0: NdGameObject::Active's Update body, same prototype as
// the definition.  Appended by o55-gply-10 (process-character-sync.cpp calls it first).
void sub_07e99a0(U8* pState);

// nd-game-object.cpp (TU 818): same prototypes as the definition (0x7e29c0) and as that file's
// local declaration (0x7fe830, TU 831, not reconstructed; roles [I]).  Appended by o55-gint-5
// for push-object.cpp.
void* sub_07e29c0(NdGameObject* pObj);   // returns +0x2c8
void  sub_07fe830(void* p, const void* pBox, const Unk_Vec4* pPos, NdGameObject* pObj, U32 a, float f0, float f1);

// nd-game-object.cpp (TU 818), same prototypes as the definitions.  Appended by o55-gmisc-2
// (simple-explosive.cpp).
bool sub_07e64f0(NdGameObject* pObj);                 // 0x7e64f0 spawner tag 0xa88f1ca6 not set [I]
void SetNavBlocker(NdGameObject* pObj, void* pBlocker);   // 0x7e6540 [N]
// nav-blocker-mgr.cpp (TU 888) NavBlockerMgr::Allocate 0x8879e0 [N], called on g_167b450; the
// class is file-local there, so this is the free-function view nd-game-object.cpp uses.
void* sub_08879e0(void* pMgr, NdGameObject* pObj, U32 a, U32 b);

// .rodata byte 0xff at 0x115ae20: "no attach slot" (NdGameObject +0x544) [V]; read, not folded, so it
// is an extern const of another TU.  Declared here for tu_0377.cpp (o55-ghud-2); identical to the
// local declarations in nd-attachable-object.cpp / nd-particle-tracker.cpp.

// nd-game-object.cpp (TU 818) 0x7e2eb0: same prototype as the definition.  Appended by o55-gunk-2
// for tu_0577.cpp (0x5b3820 passes its +0x108 object).
void sub_07e2eb0(NdGameObject* pObj, void* pList);

// nd-game-object.cpp (TU 818) 0x7e3e00: index of the attach point `id` (asserts 'found'); same
// prototype as the definition.  Appended by o55-gply-13 (player-door.cpp).
Unk_AttachIndex FindAttachPoint(NdGameObject* pObj, StringId32 id);   // one byte by value [V 0x7e3e76]

// human-center-of-mass.cpp (TU 980) 0x95d030: centre of mass from the object's attach system
// (sret); same prototype as the definition.  Appended by o55-gply-15 (nd-player-collision.cpp).
Unk_Vec4 sub_095d030(void* pAttachSystem);

// human-center-of-mass.cpp (TU 980, not reconstructed) 0x95d3d0: centre of mass of skeleton
// skelId from its joint matrices (sret).  The third argument is NULL in TU 1077 and selects an
// alternative table walk when set (type UNRESOLVED).  Appended by o55-ndanim-12
// (debug-anim-channels.cpp).  [V 0x95d3d0, 0x9c68c4]
Unk_Vec4 sub_095d3d0(U32 skelId, const Unk_Mat44* pJointMats, void* p);

// Appended by o55-gply-17 (player-script.cpp): process-phys-rope.cpp 0x7ccbe0, defined there
// (clears grab flag bit 0, +0x614, +0x61c = -1, then vf_668).  [V 0x7ccbe0]
void sub_07ccbe0(ProcessPhysRope* self);

// Appended by o55-glib-1 (render/particle/module-pool.cpp): particle manager g_16970f0
// (particle.cpp, TU 914, not reconstructed): sets byte +0xf1b, and +0xf1c when b.  [V 0x8cd610]
void sub_08cd610(void* pMgr, bool b);

// Appended by o55-gai-13 (t1ps4/game/ai/characters/npc-stand-in.cpp): nd-game-object.cpp 0x7e27a0
// stores the targetable (+0x170); same prototype as the definition.
void sub_07e27a0(NdGameObject* pObj, void* pTargetable);

// Appended by o55-gply-25 (player-heal.cpp): nd-game-object.cpp 0x7e27b0, same prototype as the
// definition (GetTargetable() [N assert text in process-platform.cpp]).
void* sub_07e27b0(NdGameObject* pObj);

// ---- Appended by o55-weap-1 for weapon/empty-magazine.cpp (TU 659) ----
// nd-game-object.cpp (TU 818; same prototypes as the definitions there).
RigidBody* sub_07e49a0(NdGameObject* pObj);                                // 0x7e49a0 platform body of the binding chain [I]
Unk_Vec4   sub_07e5d30(NdGameObject* pObj, const Unk_Vec4* pVel, U32 mode); // 0x7e5d30 platform-space velocity -> world [I]
void       InitPhysFx(NdGameObject* pObj, U8* pTarget);                    // 0x7e5220 [N]
// TU 959 (no path): rigid-body hook base (Unk_AttachHookBase, constructor 0x938220).  [V abi]
void sub_0938320(Unk_AttachHookBase* pHook, bool b);           // 0x938320 byte store, `b` 0 at 0x674eea [I]
void sub_0938340(Unk_AttachHookBase* pHook, RigidBody* pBody); // 0x938340 bind to a body
void sub_0938f10(Unk_AttachHookBase* pHook, Process* pOwner);  // 0x938f10 (EmptyMagazine::vf_350 tail-calls it) [I]
// buoyancy.cpp (TU 930): per-frame update of the floating controller (0x8f4010).
void sub_08f4010(Unk_FloatCtrl* pCtrl);

// Empty gamelib hooks called in a row by tu_0715.cpp (0x6ed540; o55-weap-1).  Definitions:
// tu_0799.cpp, process-char-cloth.cpp, TU 766 (not reconstructed), light-update.cpp, tu_0810.cpp.
void sub_07bccc0();   // 0x7bccc0
void sub_07ed000();   // 0x7ed000
void sub_077a710();   // 0x77a710
void sub_08c1220();   // 0x8c1220
void sub_07ce1d0();   // 0x7ce1d0

// ---- render-79: nd-game-object.cpp 0x7e27b0 (defined there), called by TU 616 ----
void* sub_07e27b0(NdGameObject* pObj);   // targetable (+0x170)
// ---- end render-79 ----

U64 sub_07e51a0(NdGameObject* pObj); // TU 818, single body or vf_388

// ---- play-4: callees of the projectile processes ----
// particle.cpp (TU 914) 0x8ceed0: move a live effect to a parent-space position [I].
bool  sub_08ceed0(void* pMgr, const Unk_ParticleRef* pRef, const Unk_Vec4* pPos);
// ---- end play-4 ----


// ---- play-1: callees of t1ps4 weapon/process-weapon-base.cpp ----
// nd-attachable-object.cpp (TU 813) 0x7d7030: NdAttachableObject::Active::Update, not reconstructed (the
// class above does not declare the override).
void sub_07d7030(NdAttachableObject::Active* pState);
// nd-game-object.cpp (TU 818), same prototypes as the definitions: act on every rigid body.
void sub_07e0260(NdGameObject* pObj, float f0, void* p, float f1, bool a, bool b);
void sub_07e0300(NdGameObject* pObj, float f, void* p);
// nav-character.cpp area (TU 874), not reconstructed.  [V abi]
Process* sub_0866f30(Process* p);   // 0x866f30 checked downcast (type record g_167af58)
bool sub_0871150(Process* p, Unk_Vec4* pOut, const Unk_Vec4* pFrom, const Unk_Vec4* pTo, bool b);   // 0x871150 tail sub_0873d30 [I role: reach pTo from pFrom, hit in *pOut]
bool sub_08711f0(Process* p, const Unk_Vec4* pPos, bool b);   // 0x8711f0 not(sub_089f960 / sub_089f900 of the +0x5f8 object), false without it
// ---- end play-1 ----

// ---- play-7: callees of player-base.cpp (TU 465) [V abi], roles [I] ----
// nd-game-object.cpp (TU 818); same prototypes as the definitions / curated names.
void InitTextureInstanceTable(NdGameObject* pObj);                                   // 0x7de6b0 [N assert function name]
bool sub_07e42b0(NdGameObject* pObj, U32 entry, U32 param, const Unk_Vec4* pColor);  // 0x7e42b0 colour of one mesh entry
void sub_07e6440(NdGameObject* pObj, U64 a);                                         // 0x7e6440
// composite-body.cpp (TU 939).
void DestroyCompositeBody(void* pBody);                                              // 0x91c7d0 [N: DB name]
void sub_091c500(void* pBody, U32 a);                                                // 0x91c500
I32  sub_091c710(void* pComposite, I32 jointIndex);                                  // 0x91c710 rigid-body index of a joint, -1 none
void sub_091dcd0(Unk_ProcessHandleRec* pRec, U32 id);                                // 0x91dcd0 drop the process from the 0x100-entry table 0x16cea80
// Members of the composite body (field_210) read by the player code [V 0x46d9e0, 0x46e530].
struct Unk_CompositeBodyBodies
{
    U8   pad_00[0x10];
    U32  m_numBodies;   // +0x10 [V]
    U8   pad_14[0x34];
    U8*  m_pBodies;     // +0x48 [V] rigid bodies, 0x120 bytes each
};
// ---- end play-7 ----

// ---- play-5 (carry-object.cpp): callees of TU 356 [V abi; roles I] ----
struct Unk_07fde00;                                           // unk/region.h
void sub_07dea80(NdGameObject* pObj, void* p);         // 0x7dea80 +0x2c8 = p
extern float g_1520a00;   // .data tunable multiplied into the buoyancy controller's +0x174 [V]
extern float g_151a4bc;   // .data tunables read by carry-object.cpp [V]
extern float g_151a4c0;
extern float g_151a4c4;
// ---- end play-5 ----

// ---- play-3: defined in gamelib, called by weapon/projectile-base.cpp (same prototypes as the definitions) ----
I32  sub_07d9200(const Unk_Vec4* pSphere, NdGameObject** ppOut, I32 max);             // 0x7d9200 nd-game-object-collector.cpp
bool sub_07ea830(NdGameObject* pObj, float a, float b, float c, float d);             // 0x7ea830 nd-game-object.cpp
void sub_07ea930(NdGameObject* pObj, float a, float b);                               // 0x7ea930 nd-game-object.cpp
struct Unk_DecalEmitterList;                                                          // src/unsorted/tu_0912.cpp
void sub_08c1490(Unk_DecalEmitterList* list, StringId32 effect, StringId32 level, BoundFrame* pFrame);   // 0x8c1490
extern Unk_DecalEmitterList g_1694c60;
// ---- end play-3 ----

// ---- play-8 (player-inventory.cpp, TU 464) ----
// save position pair read by ProcessInventoryBackPack (player-inventory.cpp): +0x0c / +0x14 are
// indices, negative when unset [V 0x45bc1d, 0x45bc4c].  Type UNRESOLVED.
struct Unk_156aad0
{
    void* const* table;  // 0x147b1a0 + 16
    I32 m_08;
    I32 m_0c;
    I32 m_10;
    I32 m_14;
    I32 m_18;   // +0x18 [V] Ellie hat index, TU52 0x44460
    bool m_hatRequested; // +0x1c TU67 0x623bf
};
extern Unk_156aad0 g_156aad0;
// nd-prop-control.cpp (TU 784): members of Unk_PropControl there; free functions on the object for
// callers that only hold the pointer (player +0xfe0).
I32      sub_07a96d0(const void* pPropCtrl, U32 type);      // 0x7a96d0 index of the first prop of a type
Process* sub_07a9990(void* pPropCtrl, I32 index);           // 0x7a9990
void     sub_07aaa10(void* pPropCtrl, U32 type);            // 0x7aaa10
void     sub_07aaaf0(void* pPropCtrl, U32 type);            // 0x7aaaf0
// ---- end play-8 ----

// ---- play-9 (player-fire.cpp, player-targeting.cpp, grenade-magnet.cpp, tu_0497/0498.cpp) ----
// nd-game-object-collector.cpp (TU 814): live game objects, up to max; returns the count.
I32 sub_07d8740(NdGameObject** ppOut, I32 max);   // 0x7d8740
// ---- end play-9 ----

// ---- play-2: callees of weapon/processweapon.cpp ----
// nd-game-object.cpp (TU 818), same prototypes as the definitions there.
Unk_Vec4 sub_07e5b40(NdGameObject* pObj, const Unk_Vec4* pVel, U32 mode);   // 0x7e5b40 world velocity -> platform space [I]
Locator  sub_07e5f20(NdGameObject* pObj, const Locator* pIn);               // 0x7e5f20 world locator -> platform space [I]
// ---- end play-2 ----

#endif // UNK_GAME_OBJECT_H
