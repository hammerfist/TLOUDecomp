// Game interactables: t1ps4/src/game/interactable/ (TUs 355-368).  Classes registered by the
// game (type records, docs/structures/type-system.md) and the functions of their TUs that other
// TUs call.  NOT an original header.  Owner: o55-gint-1.  Others may append; keep edits small.
// Evidence tags: [V] offset/behaviour read from the machine code (address given), [N] name from
// image text, [I] inferred.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // BoundFrame, Locator, RigidBody
#include "unk/game-object.h"   // NdSimpleObject
#include "unk/nd-interactable.h"   // Unk_GameInteractControl

struct Unk_Mat33;              // unk/mat33.h

// ---------------------------------------------------------------------------
// PushObject [N type record]: vtable 0x14a3ab0 (address point 0x14a3ac0), size 0xd20, parent
// NdSimpleObject.  Code in push-object.cpp (TU 363), push-object-taps.cpp (TU 361) and
// push-object-physics-driven.cpp (TU 365).  Only the members touched by TU 361 are declared.
// ---------------------------------------------------------------------------

// Magnet probe set filled by GatherMagnetProbes (0x2d6ea0) [V 0x2d6ea0..0x2d707f].  Member
// names m_probeContactPt / m_probeContactNorm [N assert text]; the others by offset.
struct Unk_MagnetProbes
{
    bool     m_valid;                  // +0x000 [V] results pending; cleared after gathering [I]
    U8       pad_001[0xf];
    U8       m_job[0xd0];              // +0x010 [V] sphere cast job (Unk_CastJob), 4 probes
    Unk_Vec4 field_e0;                 // +0x0e0 [V] zeroed with the results
    Unk_Vec4 field_f0[12];             // +0x0f0 [V] zeroed with the results (roles UNRESOLVED)
    bool     m_hit[4];                 // +0x1b0 [V] probe ii hit
    U8       pad_1b4[0xc];
    Unk_Vec4 m_probeContactPt[4];      // +0x1c0 [V][N]
    Unk_Vec4 m_probeContactNorm[4];    // +0x200 [V][N]
    float    field_240;                // +0x240 [V] -1.0 when cleared
};

// Interact control embedded in PushObject at +0x4c8 (vtable 0x14a3108, address point 0x14a3118;
// PushObject::vf_1e8 returns it) [V 0x2e9570].  Further overrides not yet declared: +0x08
// 0x2df840, +0x28 0x2dfb40, +0x30 0x2dfcf0, +0x60 0x2dfa20; its
// destructor is inline (PushObject's destructor calls NdInteractControl's D1 for it) [V 0x2e94f6].
// Name UNRESOLVED.  push-object.cpp (TU 363; o55-gint-4).
class Unk_PushInteractControl : public Unk_GameInteractControl
{
public:
    virtual void vf_20(Process* pObj);                                        // +0x20 0x2df830 vf_00(pObj)
    virtual void vf_50(Unk_InteractRadii* pOut, const void* a, const void* b, bool alt);   // +0x50 0x2df9e0
    virtual void vf_38(Process* pObj, U32 a, float b);   // +0x38 0x2dfe50 OnNetInteract [N assert] (o55-gint-5)
    virtual ~Unk_PushInteractControl() {}                                     // +0xf0 D1 0x2dfed0, +0xf8 D0 0x2dfee0
};

// Settings record of a push object: LookupPointer(PushObject +0x5a8) [V 0x2da720].  Name
// UNRESOLVED; only the members read by the reconstructed functions (o55-gint-4).
struct Unk_PushObjectDef
{
    U8          pad_00[0xa0];
    float       field_a0;   // +0xa0 [V 0x2de34f] returned by sub_02de340
    U32         field_a4;   // +0xa4 [V 0x2de2f8] first output of sub_02de2e0 (4 bytes, type UNRESOLVED)
    U32         field_a8;   // +0xa8 [V] second output of sub_02de2e0
    U32         field_ac;   // +0xac [V 0x2de328] first output of sub_02de310
    U32         field_b0;   // +0xb0 [V] second output of sub_02de310
    U32         pad_b4;
    I32         field_b8;   // +0xb8 [V 0x2de4cc] returned by sub_02de4b0 (-1 without a record)
    U32         pad_bc;
    const I32*  field_c0;   // +0xc0 [V 0x2df514] count read by sub_02df500 (> 0, signed)
    U8          field_c8;   // +0xc8 [V 0x2e85e3] tested by sub_02e85d0
};

class PushObject : public NdSimpleObject
{
public:
    // Destructor: D1 0x2e94c0 / D0 0x2e9510 in push-object-physics-driven.cpp (TU 365), with the
    // inline virtuals below: the vtable is emitted in TU 365 [V] (o55-gint-4).
    virtual ~PushObject();
    virtual void vf_58();              // +0x058 0x2ddbf0 go to Active (TU 363)
    virtual U64  vf_1e8() { return (U64)&m_interactCtrl; }        // +0x1e8 0x2e9570 the interact control
    virtual bool vf_3f0() { return (m_flags & 0x800) != 0; }      // +0x3f0 0x2e9580
    virtual U32  vf_460();             // +0x460 0x2de2d0 (TU 363)
    virtual Locator vf_618();          // +0x618 0x2ddc00 root-body locator, else the bound frame's (TU 363) [V]
    // TU 363 overrides reconstructed by o55-gint-5 (slot offsets from the address point) [V].
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);    // +0x010 0x2dadf0 relocate
    virtual void vf_158();                                         // +0x158 0x2dcf50
    virtual void vf_340();                                         // +0x340 0x2dced0
    virtual void vf_510(U64 a1);       // +0x510 0x2de130 a1: const Locator* (world) [V]
    virtual void vf_518(U64 a1, float f1, float f2);   // +0x518 0x2de1a0 a1: const Locator* [V]
    virtual void vf_520(U64 a1, U64 a2);   // +0x520 0x2de230 a1, a2: const Unk_Vec4* [V]
    virtual U32  vf_480(U64 a1) { return true; }                  // +0x480 0x2e9590 (al = 1; base declared U32)
    virtual U32  vf_548() { return true; }                        // +0x548 0x2e95a0 (al = 1)
    virtual U32  vf_550() { return (m_flags & 0x200) != 0; }      // +0x550 0x2e95b0 (al)
    virtual U32  vf_588() { return (m_flags & 0x200) == 0; }      // +0x588 0x2e95c0 (al)
    // vtable slot overrides defined in TU 361 (slot offsets from the address point) [V].
    virtual bool vf_558();             // +0x558 0x2d6b60
    virtual bool vf_560(U64 a1);       // +0x560 0x2d6bd0 a1: a process (the player) [V]
    virtual bool vf_568();             // +0x568 0x2d6e40

    // push-object-taps.cpp (TU 361)
    void     sub_02d3aa0();
    void     sub_02d3b00();
    void     sub_02d3b40();
    void     sub_02d3b80();
    void     sub_02d3de0();
    bool     sub_02d3f20() const;
    bool     sub_02d3f40(Unk_Vec4* pA, Unk_Vec4* pB);               // not reconstructed
    void     sub_02d49f0();                                         // not reconstructed
    bool     sub_02d6080();
    void     sub_02d6180();
    bool     sub_02d61b0(const Unk_Vec4* pPos, Unk_Vec4* pOut0, Unk_Vec4* pOut1, float extend);
    Unk_Vec4 sub_02d6460(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& c) const;
    void     sub_02d6670();
    void     GatherMagnetProbes(Unk_MagnetProbes& probes);           // 0x2d6ea0 [N __FUNCTION__]

    // push-object.cpp (TU 363), not reconstructed; prototypes from the TU 361 call sites [V].
    BoundFrame sub_02db0f0(const Unk_Vec4& pos);                    // sret 0x2db0f0 [I role]
    void*      sub_02dcdc0();                                       // tested for NULL only
    // push-object-physics-driven.cpp (TU 365), not reconstructed.
    RigidBody* sub_02e1220(bool warn);   // root-joint body of the composite body (+0x210); prints
                                         // 'Push Object %s has no rigid body bound to root joint!' [N]
    Locator    sub_02e12a0();            // root-body locator, else the bound frame's (sret)
    void       sub_02e66f0();
    void       sub_02e7010(Unk_Vec4* pA, Unk_Vec4* pB);
    void       sub_02e88e0();

    // push-object.cpp (TU 363), reconstructed by o55-gint-4.
    class Active;
    const Unk_PushObjectDef* sub_02da720() const;                   // LookupPointer(+0x5a8)
    void        sub_02da730(bool a);
    bool        sub_02dad40(StringId32 jointId);
    Locator     sub_02dad80(StringId32 jointId);                    // sret; uninitialised without the joint
    Unk_Vec4    sub_02dc890();
    void        sub_02de2e0(U32* pA, U32* pB);
    void        sub_02de310(U32* pA, U32* pB);
    float       sub_02de340();
    U32         sub_02de360();
    const void* sub_02de450();                                      // LookupPointer(+0x5ac)
    const float* sub_02de460();                                     // LookupPointer(+0x5b0)
    const void* sub_02de470();                                      // LookupPointer(+0x5b4) or NULL
    const void* sub_02de490();                                      // LookupPointer(+0x5b8) or NULL
    I32         sub_02de4b0();
    bool        sub_02df500();
    void        sub_02dd900();                                      // not reconstructed (void [V abi])
    Unk_Vec4    sub_02de3a0();      // sret; conj(+0x430) * bound-frame rotation (o55-gint-5)
    // push-object-physics-driven.cpp (TU 365), not reconstructed; called with this [V] (o55-gint-5).
    void        sub_02e15b0();      // 0x2e15b0
    void        sub_02e16d0();      // 0x2e16d0 composite body (+0x210) calls
    void        sub_02e9220();      // 0x2e9220 empty (ret); member and void are [I]
    // push-object-physics-driven.cpp (TU 365), reconstructed by o55-gint-4.
    void OverridePhysicalProperty();
    void sub_02e1500();
    void sub_02e1650(bool enable);
    void sub_02e1720();
    float sub_02e2170();
    Unk_Vec4 sub_02e21c0();
    void GetOriginalMainBodyShapeAabb(const struct Unk_HkTransform* transform, struct Unk_HkAabb* box);
    Unk_Vec4 sub_02e4130();
    Unk_Vec4 sub_02e41d0();
    void sub_02d6690();
    void sub_02e4af0();
    void sub_02e63c0();
    void InitializeBuoyancy(void* params);
    void sub_02e7310();
    void InitializeCollisionShapes();
    I32 sub_02e8620(NdGameObject*, struct Unk_HkShape*, const Locator*);
    void ChangeCollisionShapesOnGrab(I32 index);
    void sub_02e3a20(Locator* center, Unk_Vec4* size);
    void sub_02e3b40(Unk_Vec4* corners, Unk_Vec4* center);
    void sub_02e3d70(Unk_Vec4* size);
    void sub_02e3df0(Unk_Vec4* edges, Unk_Vec4* center);
    void sub_02e4010(Unk_Vec4* offsets);
    void sub_02e1b10();
    void sub_02e1e10(float low, float high);
    void sub_02e3270(float direction, float magnitude, float scale);
    void sub_02e34a0(bool damp, bool clamp);
    void sub_02e3800();
    void sub_02e43f0();
    void sub_02e7100();
    void sub_02e73e0(void*, const Unk_Vec4*, const Unk_Vec4*, float, float);
    void sub_02e7a00(const Unk_Vec4*, const Unk_Vec4*, float, float);
    void sub_02e1780(const void* curve, float duration, float amount);
    float sub_02e2330(I32 mode, bool reverse, float t);
    float sub_02e23e0(bool reverse, I32 mode, float t);
    void sub_02e3180(const Unk_Vec4* a, const Unk_Vec4* b, float scale);
    virtual void vf_608(U64 composite);   // UpdateNavBlockerPolyFromCollision [V base 0x7e7130]
    void sub_02e2ad0(const Unk_Vec4* direction, float amount, float scale, I32 mode);
    void sub_02e4270(const Unk_Vec4* direction, float amount, bool skipProbe);
    void sub_02e4ba0();
    bool IsPlatformAligned(const Unk_Vec4* direction, float threshold);  // TU 363, 0x2dcb40 [I signature]
    void UpdateMagnetRotate(const void* settings, const Unk_Vec4* point, const Unk_Vec4* normal, float dt);
    bool sub_02e5c10(const Unk_Vec4* target, const Unk_Vec4* normal, Locator* out);
    void*       sub_02e1300();
    float       sub_02e2270(float t, const float* p0, const float* p1, const float* p2, const float* p3);   // rdi unused: member [I]
    float       sub_02e22d0(float t, const float* p);                                                    // rdi unused: member [I]
    void        sub_02e1be0();
    Unk_Vec4    sub_02e40f0(const Unk_Vec4* pA, const Unk_Vec4* pB, const Unk_Vec4* pC);
    void        sub_02e4510();
    void        sub_02e70b0();
    void        sub_02e85d0();

    U8  pad_410[0x420 - 0x410];
    Unk_Vec4 field_420;                 // +0x420 [V 0x2dc8b9] subtracted from the locator position by sub_02dc890 (o55-gint-4)
    Unk_Vec4 field_430;                 // +0x430 [V 0x2de3c1] rotation quaternion [I] (conjugated by sub_02de3a0) (o55-gint-5)
    U8  pad_440[0x4a0 - 0x440];
    // +0x4a0 flag word [V]; bits read by TU 361: 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x8000,
    // 0x10000, 0x800000.  Roles UNRESOLVED.  (Compiled as byte operations on +0x4a1: probably a
    // bit-field in the original [I].)
    U32 m_flags;                        // +0x4a0
    // Members below appended by o55-gint-4 (TUs 363 / 365) [V].
    U32 pad_4a4;
    I32 field_4a8;                      // +0x4a8 [V 0x2e70b6] state: 0, 2 (sub_02e70b0)
    U8  pad_4ac[0x4c4 - 0x4ac];
    float field_4c4;                    // +0x4c4 [V 0x2e452d] random value from sub_02de460's range
    Unk_PushInteractControl m_interactCtrl;   // +0x4c8 [V 0x2e9570, 0x2e94ef] (0x68 bytes)
    // +0x530..+0x5a4 and +0x5c0 appended by o55-gint-5 [V 0x2de130, 0x2de1a0, 0x2dced0].
    Locator field_530;                  // +0x530 locator copied by vf_510, then applied (SetLocatorWs)
    U32 field_550;                      // +0x550 set to 3 by vf_510
    U8  pad_554[0x560 - 0x554];
    Locator field_560;                  // +0x560 locator copied by vf_518
    Locator field_580;                  // +0x580 bound-frame world locator at vf_518
    float field_5a0;                    // +0x5a0 vf_518 third argument (xmm1)
    float field_5a4;                    // +0x5a4 vf_518 second argument (xmm0)
    StringId32 field_5a8;               // +0x5a8 [V] settings id (Unk_PushObjectDef)
    StringId32 field_5ac;               // +0x5ac [V] DC record ids, looked up by sub_02de450..490
    StringId32 field_5b0;               // +0x5b0 [V]
    StringId32 field_5b4;               // +0x5b4 [V] 0: none
    StringId32 field_5b8;               // +0x5b8 [V] 0: none
    U8  pad_5bc[0x5c0 - 0x5bc];
    Unk_Vec4 field_5c0;                 // +0x5c0 [V 0x2dcf10] previous position for sub_07fe830, then the new one (vf_340)
    U8  pad_5d0[0x678 - 0x5d0];
    U32 field_678;                      // +0x678 [V 0x2de386] returned by sub_02de360 (difficulty not 3 / 4)
    U32 field_67c;                      // +0x67c [V 0x2de37d] returned for difficulty 3 or 4
    U8  pad_680[0x6b0 - 0x680];
    float field_6b0;                    // +0x6b0 [V 0x2e70ce] > 0 lets state 0 become 2
    U8  pad_6b4[0x6e8 - 0x6b4];
    void* field_6e8;                    // +0x6e8 [V 0x2e1300]
    U8  pad_6f0[0x6fc - 0x6f0];
    U32 field_6fc;                      // +0x6fc [V 0x2e670e] cleared by sub_02e66f0
    __m128 field_700;                   // +0x700 [V 0x2e6706] cleared (one 32-byte store with +0x710)
    __m128 field_710;                   // +0x710 [V]
    U32 field_720;                      // +0x720 [V] cleared by sub_02e66f0
    U32 field_724;                      // +0x724 [V] cleared by sub_02e66f0
    U8  pad_728[0x7b0 - 0x728];
    U8  m_job7b0[0xd0];                 // +0x7b0 [V 0x2e94e3] cast job (dtor sub_0927c10)
    U8  pad_880[0xa00 - 0x880];
    U8  m_jobA00[0xd0];                 // +0xa00 [V 0x2e94d0] cast job (dtor sub_0927c10)
    U8  pad_ad0[0xce0 - 0xad0];
    I32 field_ce0;                      // +0xce0 [V 0x2e8600] > 0 (signed) for sub_02e85d0
    U8  pad_ce4[0xd08 - 0xce4];
    float field_d08;                    // +0xd08 [V 0x2da73d] 2.0 / -1.0 (sub_02da730)
    U8  pad_d0c[0xd20 - 0xd0c];         // size 0xd20 [V type record]
};

// PushObject::Active (state record g_158bb78 "Active", priority 6; vtable 0x14a3220, address
// point 0x14a3230): overrides Update (+0x28 0x2dff30, not reconstructed).  Its D1 tail-calls
// Unk_ProcessStateObj's D1 0xa7d4a0 [V 0x2dff00].  push-object.cpp (TU 363; o55-gint-4).
class PushObject::Active : public NdSimpleObject::Active
{
public:
    virtual ~Active();                                                 // 0x2dff00 / 0x2dff10
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2ddbc0
};

// push-object.cpp (TU 363): checked downcasts to PushObject (type record g_158bae8 "PushObject"),
// NULL-safe [V 0x2da010, 0x2da050]; the first has 14 callers, the second none (const pair [I]).
PushObject*       sub_02da010(Process* p);
const PushObject* sub_02da050(const Process* p);

// ---------------------------------------------------------------------------
// ProcessPickup [N type record g_158b9c8]: vtable 0x14a2928 (address point 0x14a2938), size 0x500,
// parent NdSimpleObject; process-pickup.cpp (TU 362, o55-gint-2).  ItemPickup (TU 355) inlines
// its constructor and destructor [V 0x2c0890, 0x2c0900].
// ---------------------------------------------------------------------------
struct Unk_CastJob;

// Interact control of ProcessPickup (process-pickup.cpp; vtable 0x14a2810, address point
// 0x14a2820, 0x68 bytes [V 0x2d9c40]) on interactable.cpp's control.  Name UNRESOLVED.
// Overrides +0x08, +0x10, +0x20, +0x28, +0x30, +0x38, +0x58, +0x60, +0x98 [V].  +0x30 / +0x38
// declared after NdInteractControl's slots were corrected (o55-gint-3).
class Unk_PickupInteractControl : public Unk_GameInteractControl
{
public:
    virtual I32    vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id);   // 0x2d9030 DetermineAvailability [N]
    virtual void   vf_10(Process* pObj, Process* pWho, bool a);                // 0x2d96c0 OnInteract [N]
    virtual void   vf_20(Process* pObj);                                       // 0x2d9020
    virtual void   vf_28(Process* pObj, Process* pWho, bool a, bool b);        // 0x2d94b0 RequestInteract [N]
    virtual void   vf_30(Process* pObj, Process* pWho, U32 c);                 // 0x2d98a0 RequestNetInteract [N]
    virtual void   vf_38(Process* pObj, U32 a, float b);                       // 0x2d9a50 OnNetInteract [N]
    virtual __m128 vf_58(const void* a, const void* b);                        // 0x2d91b0 GetBaseCost [N]
    virtual void   vf_60(const void* a, const void* b, bool c, bool d);        // 0x2d9380 DrawInteractHudIcon [N]
    virtual U32    vf_98(const void* a, Process* pWho);                        // 0x2d92a0 GetHudIcon [N]
    virtual ~Unk_PickupInteractControl() {}                                    // +0xf0 D1 0x2d9b90, +0xf8 D0 0x2d9ba0

    bool sub_02d8fe0(const Process* pObj) const;   // 0x2d8fe0 pObj in state 0x8eb432dc or 0xaaa290e1 [V]
};

class ProcessPickup : public NdSimpleObject
{
public:
    ProcessPickup()                                    // inlined into ItemPickup's constructor [V 0x2c0899..0x2c08d9]
    {
        field_40c = 0;
        sub_0935bc0((Unk_CastJob*)m_job);
    }
    virtual ~ProcessPickup()                           // inlined into ItemPickup's destructor [V 0x2c0906..0x2c091e]
    {
        sub_0927c10((Unk_CastJob*)m_job);
    }
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x2d8070 relocate
    virtual void vf_58();                              // +0x058 0x2d86e0 go to Active
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);   // +0x060 0x2d7a10 Init
    virtual void vf_78(Unk_Event* pEvent);             // +0x078 0x2d81d0
    virtual void vf_158();                             // +0x158 0x2d7fe0 OnKillProcess
    virtual void vf_1f8();                             // +0x1f8 0x2d8230 load the saved flags [I]
    virtual void vf_200();                             // +0x200 0x2d8280 save the flags [I]
    virtual U32  vf_5d0(U64 a1);                       // +0x5d0 0x2d7d40
    // slots introduced by ProcessPickup (+0x6a8 is the shared stub 0x3a900, not declared)
    virtual void vf_680();                             // +0x680 0x2d8b20 go to PickedUp
    virtual void vf_688();                             // +0x688 0x2d8d40 go to SnapToGround
    virtual void vf_690();                             // +0x690 0x2d8fd0 go to Reveal
    virtual bool vf_698(Process* pWho);                // +0x698 0x2d8170
    virtual Unk_PickupInteractControl* vf_6a0();       // +0x6a0 0x2d9c40 create the interact control

    class Active;
    class PickedUp;
    class SnapToGround;
    class Reveal;

    void  sub_02d8050();
    float sub_02d80e0() const;
    void  sub_02d81a0(Unk_Event* pEvent);
    void  sub_02d82d0();
    void  sub_02d83e0();
    bool  sub_02d84b0();

    // field_40c (NdSimpleObject): net respawn tick (clock +0x250 ticks, 1/300 s) [V 0x2d984e].
    float                      field_410;              // +0x410 [V] spawn key 0x6bcf0125 (respawn time) [I role]
    float                      field_414;              // +0x414 [V] spawn key 0xedb10959 (random extra time) [I role]
    float                      field_418;              // +0x418 [V] spawn key 0x0cea90fd (player distance blocking respawn) [I role]
    float                      field_41c;              // +0x41c [V] respawn delay chosen on PickedUp entry
    U32                        field_420;              // +0x420 [V] HUD icon (0x9bdcabe0 by default; ItemPickup: DC entry +0x04)
    U8                         m_instantRespawn : 1;   // +0x424 bit 0 [N '!pickup.m_instantRespawn'] spawn key 0xee13e985
    U8                         field_424_1 : 1;        //        bit 1 [V] spawn key 0x251c7d92
    U8                         field_424_2 : 1;        //        bit 2 [V] spawn key 0x27444940 (default true): net interactable
    U8                         field_424_3 : 1;        //        bit 3 [V] last RequestInteract's first flag
    U8                         field_425;              // +0x425 [V] saved flags: 0x1 picked up, 0x2 event 0x7c3f0d67 [I]
    U8                         pad_426[2];
    Unk_PickupInteractControl* m_pInteractCtrl;        // +0x428 [V][N 'm_pInteractCtrl' assert in ItemPickup Init]
    U8                         m_job[0xd0];            // +0x430 [V] ray-cast job (ctor sub_0935bc0, dtor sub_0927c10)
};

// State "Active" of ProcessPickup (vtable 0x14a2fe8): OnEvent 0x2d85d0, Enter 0x2d8520, Exit
// 0x2d85b0 [V]; ItemPickup::Active (vtable 0x14a1910) inherits them.
class ProcessPickup::Active : public NdSimpleObject::Active
{
public:
    virtual ~Active() {}                                // 0x2d9c80 / 0x2d9c90
    virtual void OnEvent(Unk_Event* pEvent);
    virtual void Enter();
    virtual void Exit();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2d86b0
};

ProcessPickup*       sub_02d7990(Process* p);         // checked downcasts (type record g_158b9c8) [V]
const ProcessPickup* sub_02d79d0(const Process* p);
void                 sub_02d82f0(bool on);            // pickup highlight on / off (caller UpdateAppliedBuffs 0x383190) [I role]
extern Unk_TypeRecord g_158b9c8;                     // type record "ProcessPickup" (process-pickup.cpp)

// ---------------------------------------------------------------------------
// ItemPickup [N type record g_158b760]: vtable 0x14a1138, size 0x520, parent ProcessPickup;
// item-pickup.cpp (TU 355, o55-gint-1).
// ---------------------------------------------------------------------------
class Unk_ItemPickupInteractControl : public Unk_PickupInteractControl   // vtable 0x14a17f8, 0x68 bytes
{
public:
    virtual ~Unk_ItemPickupInteractControl();          // +0xf0 D1 0x2c1930, +0xf8 D0 0x2c1940
    virtual U32 vf_a8(const void* a);                  // +0xa8 0x2c1840 GetHudAmmoCount [N] (o55-gint-3)
};

class ItemPickup : public ProcessPickup
{
public:
    ItemPickup();                                      // 0x2c0890
    virtual ~ItemPickup();                             // +0x000 D1 0x2c0900, +0x008 D0 0x2c0940
    virtual void vf_58();                              // +0x058 0x2c1920 go to Active
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);   // +0x060 0x2c0980 Init [N assert function name]
    virtual void vf_158();                             // +0x158 0x2c0e00
    virtual bool vf_698(Process* pWho);                // +0x698 0x2c0ea0 (not reconstructed)
    virtual Unk_PickupInteractControl* vf_6a0();       // +0x6a0 0x2c1960

    class Active;

    const struct Unk_ItemPickupEntry* sub_02c0c90() const;   // DC entry of m_itemId
    bool sub_02c0d10(bool b);
    bool sub_02c0e50();

    U32 field_500;      // +0x500 [V] 0 (constructor); save record +0x18 / DC entry ...
    U32 m_itemId;       // +0x504 [V] DC entry key (spawn key 0xb9458182) [I name]
    I32 m_amount;       // +0x508 [V] spawn key 0x7ae5b88d (-1: random in the entry's range) [I name]
    U8  field_50c;
    U8  field_50d;      // +0x50d [V] spawn key 0xa488ec77 != 0
    U8  field_50e;      // +0x50e [V] spawn key 0x7d7dfda0 (bool)
    U8  pad_50f[0x520 - 0x50f];
};

class ItemPickup::Active : public ProcessPickup::Active   // vtable 0x14a1910
{
public:
    virtual ~Active();                                                 // 0x2c19a0 / 0x2c19b0
    virtual void Update();                                             // 0x2c19d0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2c18f0
};

ItemPickup*       sub_02c0810(Process* p);         // checked downcasts (type record g_158b760) [V]
const ItemPickup* sub_02c0850(const Process* p);

// TU 78 (no path; not reconstructed): game difficulty [I] -- 0x727f0 returns the level (net games:
// sub_03f8dc0, else options +0x2f30), 0x72830 the DC settings of that level (LookupPointer of a
// table entry).  Both are called with &g_15198f8 in rdi and do not read it [V].
struct Unk_15198f8
{
    I32       sub_00727f0();
    const U8* sub_0072830();   // float +0x7c: amount scale [V 0x2c0bf4]
};
extern Unk_15198f8 g_15198f8;

// ---------------------------------------------------------------------------
// ConversationPiece [N type record g_158bba0, alias "ConversationPieceLarge" g_158bc30]: vtable
// 0x14a3380, size 0x420, parent NdSimpleObject; conversation-piece.cpp (TU 364, o55-gint-1).
// ---------------------------------------------------------------------------
class Unk_ConversationInteractControl : public Unk_GameInteractControl   // vtable 0x14a3268, 0x68 bytes
{
public:
    virtual I32      vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id);       // +0x08 0x2e0a30
    virtual void     vf_10(Process* pObj, Process* pWho, bool a);                   // +0x10 0x2e0db0
    virtual void     vf_20(Process* pObj);                                          // +0x20 0x2e0a70 Update [N]
    virtual void     vf_28(Process* pObj, Process* pWho, bool a, bool b);           // +0x28 0x2e0be0 RequestInteract [N]
    virtual __m128   vf_58(const void* a, const void* b);                           // +0x58 0x2e0b20
    virtual void     vf_60(const void* a, const void* b, bool c, bool d);           // +0x60 0x2e0b70
    virtual Unk_Vec4 vf_80(const void* a, const Unk_Vec4* p);                       // +0x80 0x2e0b40
    virtual ~Unk_ConversationInteractControl();                                     // +0xf0 D1 0x2e1010, +0xf8 D0 0x2e1020
};

class ConversationPiece : public NdSimpleObject
{
public:
    virtual ~ConversationPiece();                               // +0x000 D1 0x2e1040, +0x008 D0 0x2e1060
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);  // +0x010 0x2e0810 relocate
    virtual void vf_58();                                       // +0x058 0x2e1000 go to Active
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);            // +0x060 0x2e0770 Init
    virtual U64  vf_1e8();                                      // +0x1e8 0x2e1090 the interact control
    virtual void vf_1f8();                                      // +0x1f8 0x2e0dd0 load the saved flags [I]
    virtual void vf_200();                                      // +0x200 0x2e0e20 save the flags [I]
    virtual Unk_ConversationInteractControl* vf_680();          // +0x680 0x2e10a0 create the interact control

    class Active;

    void sub_02e0880();

    Unk_ConversationInteractControl* m_pInteractCtrl;   // +0x410 [V] (name as ProcessPickup's [I])
    U8  field_418;      // +0x418 [V] saved flags: 0x1 requested, 0x2 finished [I]
    U8  pad_419[7];
};

class ConversationPiece::Active : public NdSimpleObject::Active   // vtable 0x14a3a18
{
public:
    virtual ~Active();                                                 // 0x2e10e0 / 0x2e10f0
    virtual void OnEvent(Unk_Event* pEvent);                           // 0x2e0eb0
    virtual void Update();                                             // 0x2e0e70
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2e0fd0
};

// Type record read by interactable.cpp (vf_c0 0x2d230f), owned by process-ragdoll.cpp (TU 53,
// not reconstructed) [N type record name 'ProcessRagdoll'] (o55-gint-3).
extern Unk_TypeRecord g_1569448;

// item-pickup.cpp (TU 355, function not reconstructed): restore an item pickup from its
// serial-save record (asserts pData).  Prototype from the call site in serial-save-data.cpp
// [V 0x6d0b18]; role [I] (o55-gmisc-3).
void sub_02c1090(StringId32 levelId, const U8* pData);

// door.cpp (TU 366, not reconstructed); appended by o55-gply-13 for player/player-door.cpp.
// Door [N type record: vtable 0x14a4140, size 0x440, parent OpenableObject].  Its layout is not
// declared: player-door.cpp reads bytes +0x430 / +0x431 by offset.
class Door;
// Checked downcast to Door (type record g_158bc70, bit test on the object's type mask), NULL
// otherwise.  [V 0x2e9650]
Door* sub_02e9650(Process* p);
// Door type id for the player at pos (passed by pointer: the first 16 bytes of the player's
// locator) [V abi rdi, rsi, rdx; eax used as a DC key by player-door.cpp 0x544d1e].  Role [I].
U32   sub_02eab90(Door* pDoor, Character* pPlayer, const Unk_Vec4& pos);

// ---------------------------------------------------------------------------
// OpenableObject [N type record 0x158b648: vtable 0x14a0930, size 0x420, parent NdSimpleObject]
// (openable.cpp, TU 354, not reconstructed) and Door (door.cpp, TU 366; o55-gply-24).  Only the
// slots and members door.cpp uses.  OpenableObject's constructor and destructor are inline
// (OpenableObject::$TypeFactory 0x2bd380 only runs the NdSimpleObject part) [V].
// ---------------------------------------------------------------------------
class OpenableObject : public NdSimpleObject
{
public:
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x2bd4c0
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x2be780 event handler
    virtual void vf_1f8();                                       // +0x1f8 0x2bd540
    virtual void vf_200();                                       // +0x200 0x2bd590 save [I]
    virtual U64  vf_1e8() { return (U64)m_pInteractCtrl; }        // +0x1e8 0x2c04e0 (inline) [V]
    // --- slots introduced by OpenableObject [V vtable 0x14a0940 +0x680..+0x6d0] ---
    virtual void vf_680();                         // +0x680 0x2beb50 go to state Closed [I]
    virtual void vf_688();                         // +0x688 0x2bec20 go to state Opening [I]
    virtual void vf_690();                         // +0x690 0x2becc0 go to state Open [I]
    virtual void vf_698(bool b);                   // +0x698 0x2bd7d0 (bool: Door 0x2e9e5e passes a bit)
    virtual void vf_6a0(bool b);                   // +0x6a0 0x2bdbb0 flag 0x1 of field_418 = b, then vf_200
    virtual bool vf_6a8() { return field_418 & 1; }   // +0x6a8 0x2c04f0 (inline) [V]
    virtual void vf_6b0();                         // +0x6b0 0x2bdbd0 (signature UNRESOLVED)
    virtual void vf_6b8();                         // +0x6b8 0x2bdbe0 (signature UNRESOLVED)
    virtual void vf_6c0();                         // +0x6c0 0x2bdfe0 (signature UNRESOLVED; Door's override reads rdi, esi, rdx, ecx)
    virtual void vf_6c8();                         // +0x6c8 0x2be820
    virtual NdInteractControl* vf_6d0();           // +0x6d0 0x2c0500 (inline: new control, vtable 0x14a0818) [V]

    class Closed;
    class Opening;
    class Open;

    void sub_02bdf00(bool b);   // 0x2bdf00 (TU 354) m_pInteractCtrl->sub_07af250(b, false), ... [V partial]

    NdInteractControl* m_pInteractCtrl;   // +0x410 [V 0x2bdf13, 0x2c04e0]
    U8  field_418;                        // +0x418 [V] flags: 0x1 vf_6a0 / vf_6a8, 0x2 set by Opening/Open Enter, cleared by Closed Enter
    // dsize 0x419: Door places its members from +0x41c (tail padding) [V 0x2e9627].
};

// OpenableObject states (vtables 0x14a1060 / 0x14a10a8 / 0x14a10f0).  Their Enter calls 0x7e9990
// and Closed::Update tail-calls NdDrawableObject::Active::Update 0x7a7e30 [V]; base
// NdSimpleObject::Active [I].
class OpenableObject::Closed : public NdSimpleObject::Active
{
public:
    virtual void OnEvent(Unk_Event* pEvent);   // 0x2be990
    virtual void Enter();                      // 0x2be950 field_418 &= ~0x2, vf_200 [V]
    virtual void Update();                     // 0x2be980
};
class OpenableObject::Opening : public NdSimpleObject::Active
{
public:
    virtual void Enter();                      // 0x2beb60 byte +0x400 = 0, field_418 |= 0x2, vf_200 [V]
    virtual void Exit();                       // 0x2bebe0
    virtual void Update();                     // 0x2beb90
};
class OpenableObject::Open : public NdSimpleObject::Active
{
public:
    virtual void Enter();                      // 0x2bec30 field_418 |= 0x2, vf_200 [V]
    virtual void Update();                     // 0x2bec60
};

// Interact controls: OpenableObject's (vtable 0x14a0818, created by OpenableObject::vf_6d0;
// overrides +0x10 0x2c01f0, +0x20 0x2becf0, +0x58 0x2bf1c0, +0x70 0x2bf8e0, +0x80 0x2bfbd0,
// +0x88 0x2bfca0 in TU 354) and Door's (vtable 0x14a4870).  Door's overrides, not reconstructed:
// +0x08 0x2eb660 DetermineAvailability, +0x28 0x2eb980 RequestInteract, +0x60 0x2ebae0
// DrawInteractHudIcon, +0x68 0x2ea950 GetEntryLocation, +0x90 0x2eb510 EndInteraction [N assert
// function names].  Both destructors are inline down to NdInteractControl's (Door D1 0x2ebc90
// tail-calls 0x7adae0) [V].  Class names UNRESOLVED.
class Unk_OpenableInteractControl : public Unk_GameInteractControl
{
public:
    virtual ~Unk_OpenableInteractControl() {}
};
class Unk_DoorInteractControl : public Unk_OpenableInteractControl
{
public:
    virtual ~Unk_DoorInteractControl();       // D1 0x2ebc90, D0 0x2ebca0
};

// Door [N type record g_158bc70: vtable 0x14a4140, size 0x440, parent OpenableObject].  Lock
// state m_lockState: 1..5 (assert 'newState >= kLockStateUnlocked && newState < kLockStateMax');
// names 1 "unlocked", 2 "locked", 3 "obstructed", 4 "booted", 5 locked unless the player holds
// item 0xf46242eb [V 0x2e9790].  Overrides not reconstructed: +0x060 0x2e9830 (Init),
// +0x350 0x2e9e80, +0x600 0x2ea690, +0x698 0x2ea2c0, +0x6c0 0x2eb310.
class Door : public OpenableObject
{
public:
    enum { kLockStateUnlocked = 1, kLockStateMax = 6 };   // [N assert text] values [V 0x2ea12f]

    Door();                                                      // 0x2e96d0 (inlined into the factory)
    virtual ~Door();                                             // +0x000 D1 0x2e9740, +0x008 D0 0x2e9760
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x2ea1e0
    virtual I32  vf_68(Unk_ProcessSpawnInfo* pInfo);             // +0x068 0x2e9e40
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x2ea070 event handler
    virtual void vf_1f8();                                       // +0x1f8 0x2ea1f0 load the saved lock state [I]
    virtual void vf_200();                                       // +0x200 0x2ea260 save it [I]
    virtual U32  vf_540() { return 1; }                          // +0x540 0x2ebcc0 (mov al, 1)
    virtual U32  vf_588() { return 0; }                          // +0x588 0x2ebcd0
    virtual float vf_668() { return field_41c; }                 // +0x668 0x2ebce0
    virtual void vf_680();                                       // +0x680 0x2eb970 go to Door::Closed
    virtual void vf_688();                                       // +0x688 0x2ebc40 go to Door::Opening
    virtual void vf_690();                                       // +0x690 0x2ebc80 go to Door::Open
    virtual void vf_6a0(bool b);                                 // +0x6a0 0x2ea5f0
    virtual bool vf_6a8();                                       // +0x6a8 0x2ea670 locked [I]
    virtual void vf_6c8();                                       // +0x6c8 0x2eb8f0
    virtual NdInteractControl* vf_6d0() { return new Unk_DoorInteractControl; }   // +0x6d0 0x2ebcf0

    class Closed;
    class Opening;
    class Open;

    void ChangeLockState(I32 newState);   // 0x2ea120 [N assert function name]
    void sub_02ea050();
    bool sub_02eada0();
    void sub_02eadb0(float frame);
    void sub_02eae30();
    void sub_02eae80();
    I32  sub_02eaf50();
    bool sub_02eb030();

    float field_41c;      // +0x41c [V] 0 (constructor, Closed::Enter); vf_668
    float field_420;      // +0x420 [V] 0; -2.0 (0xc0000000) in Init [I float]
    I32   field_424;      // +0x424 [V] Opening::Update: frame threshold when field_42c is clear
    I32   field_428;      // +0x428 [V] Opening::Update: frame threshold when field_42c is set
    U8    field_42c;      // +0x42c [V]
    bool  field_42d;      // +0x42d [V] returned by sub_02eb030 (mov al) [I bool]
    U8    field_42e;      // +0x42e [V] cleared by Init; tested by sub_02eb890
    U8    field_42f;      // +0x42f [V] 0 (constructor)
    U8    field_430;      // +0x430 [V] read by player-door.cpp
    U8    field_431;      // +0x431 [V] read by player-door.cpp
    U8    pad_432;
    U8    field_433;      // +0x433 [V] Opening::Update / Open::Enter: broadcast 0x55c77d0d once
    I32   m_lockState;    // +0x434 [V][N 'newState' assert] saved with the next two bytes (6 bytes)
    U8    field_438;      // +0x438 [V] saved / restored with m_lockState
    U8    field_439;      // +0x439 [V] copy of field_418 in the saved record
};

class Door::Closed : public OpenableObject::Closed   // vtable 0x14a4988, record g_158bd00
{
public:
    virtual ~Closed();                         // 0x2ebd30 / 0x2ebd40
    virtual void Enter();                      // 0x2ebd60
    virtual void Update();                     // 0x2ebdc0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2eb940
};
class Door::Opening : public OpenableObject::Opening   // vtable 0x14a49d0, record g_158bd20
{
public:
    virtual ~Opening();                        // 0x2ebe10 / 0x2ebe20
    virtual void Enter();                      // 0x2ebe40
    virtual void Update();                     // 0x2ebe80
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2ebc10
};
class Door::Open : public OpenableObject::Open   // vtable 0x14a4a18, record g_158bd40
{
public:
    virtual ~Open();                           // 0x2ebf90 / 0x2ebfa0
    virtual void Enter();                      // 0x2ebfc0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2ebc50
};

extern Unk_TypeRecord g_158bc70;   // type record "Door"
const Door* sub_02e9690(const Process* p);   // 0x2e9690 const variant of sub_02e9650
// Lock-state name [V 0x2e9790]: "locked" when kind == 1 and !b; else by state (5: "unlocked"
// when the player sub_049c950(pPlayer) holds item 0xf46242eb).  Roles of kind / b UNRESOLVED.
const char* sub_02e9790(Process* pPlayer, I32 state, U8 kind, bool b);
// 0x2eb890: 1 unless pDoor->field_42e; then 0 without a player, else whether the player's
// +0x11c0 object answers slot +0xa8 >= slot +0xc0 for id 0x2ce414c0.  rdi unread [V abi].
I32 sub_02eb890(const void* pUnused, Door* pDoor, Process* pPlayer);
