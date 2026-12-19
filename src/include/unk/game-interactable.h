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

bool sub_02dea50(const Unk_MagnetProbes*,const Unk_MagnetProbes*,const Unk_Vec4*,U32,Locator*,I32*,float,float);

// Interact control embedded in PushObject at +0x4c8 (vtable 0x14a3108, address point 0x14a3118;
// PushObject::vf_1e8 returns it) [V 0x2e9570].  Further overrides: +0x08
// 0x2df840, +0x28 0x2dfb40, +0x30 0x2dfcf0, +0x60 0x2dfa20; its
// destructor is inline (PushObject's destructor calls NdInteractControl's D1 for it) [V 0x2e94f6].
// Name UNRESOLVED.  push-object.cpp (TU 363; o55-gint-4).
class Unk_PushInteractControl : public Unk_GameInteractControl
{
public:
    virtual void vf_20(Process* pObj);                                        // +0x20 0x2df830 vf_00(pObj)
    virtual void vf_50(Unk_InteractRadii* pOut, const void* a, const void* b, bool alt);   // +0x50 0x2df9e0
    virtual void vf_38(Process* pObj, U32 a, float b);   // +0x38 0x2dfe50 OnNetInteract [N assert] (o55-gint-5)
    I32 vf_08(const void*,Unk_ProcessHandleRec*,U32) override;
    void vf_28(Process*,Process*,bool,bool) override;
    void vf_30(Process*,Process*,U32) override;
    void vf_60(const void*,const void*,bool,bool) override;
    virtual ~Unk_PushInteractControl() {}                                  // +0xf0 D1 0x2dfed0, +0xf8 D0 0x2dfee0
};

struct Unk_365Property;        // push-object-physics-driven.cpp: the record of PushObject +0x5b4
struct Unk_PushObjectRec5b8;   // the record of PushObject +0x5b8, layout UNRESOLVED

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

// Inferred contact listener. The vtable at 0x14a3a70 has destructor slots +0/+8,
// and the asserted OnAddContact at +0x18. Unobserved virtuals are left unspecified.
class Unk_PushContact
{
public:
    virtual ~Unk_PushContact();
    virtual bool vf_10(void*,I32); // 0x90f0a0
    virtual void OnAddContact(RigidBody*,void*,struct Unk_HkRigidBody*,void*);
    virtual void vf_20();
    virtual void vf_28();
    virtual bool vf_30(void*,U64,void*);
    virtual void vf_38();
};

class PushObject : public NdSimpleObject
{
public:
    // Destructor: D1 0x2e94c0 / D0 0x2e9510 in push-object-physics-driven.cpp (TU 365), with the
    // inline virtuals below: the vtable is emitted in TU 365 [V] (o55-gint-4).
    virtual ~PushObject();
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_78(Unk_Event*) override;
    Locator vf_1f0(Unk_ProcessHandleRec*,U32) override;
    U32 vf_530(U64,U64,float,float,float) override;
    bool sub_02da760(Unk_ProcessHandleRec*,U32);
    bool sub_02df530(Process*);
    void sub_02dee50();
    void sub_02def70();
    void sub_02d7090();
    float sub_02dc8d0();
    bool sub_02dd0f0(const Unk_Vec4*,Unk_Vec4*,Locator*);
    void sub_02dcc90(float,float,float);
    Locator sub_02dcfa0(U32);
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
    virtual bool vf_480(U64 a1) { return true; }                  // +0x480 0x2e9590 (al = 1)
    virtual bool vf_548() { return true; }                        // +0x548 0x2e95a0 (al = 1)
    virtual bool vf_550() { return (m_flags & 0x200) != 0; }      // +0x550 0x2e95b0 (al)
    virtual bool vf_588() { return (m_flags & 0x200) == 0; }      // +0x588 0x2e95c0 (al)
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
    bool     sub_02d3f40(Unk_Vec4* pA, Unk_Vec4* pB);
    void     sub_02d49f0();
    bool     sub_02d6080();
    void     sub_02d6180();
    bool     sub_02d61b0(const Unk_Vec4* pPos, Unk_Vec4* pOut0, Unk_Vec4* pOut1, float extend);
    Unk_Vec4 sub_02d6460(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& c) const;
    void     sub_02d6670();
    void     GatherMagnetProbes(Unk_MagnetProbes& probes);           // 0x2d6ea0 [N __FUNCTION__]

    // push-object.cpp (TU 363); prototypes from the TU 361 call sites [V].
    BoundFrame sub_02db0f0(const Unk_Vec4& pos);                    // sret 0x2db0f0 [I role]
    void*      sub_02dcdc0();                                       // tested for NULL only
    // push-object-physics-driven.cpp (TU 365).
    RigidBody* sub_02e1220(bool warn);   // root-joint body of the composite body (+0x210); prints
                                         // 'Push Object %s has no rigid body bound to root joint!' [N]
    Locator    sub_02e12a0();            // root-body locator, else the bound frame's (sret)
    void       sub_02e66f0();
    void vf_528(U64,U64,U64,U64) override;
    bool sub_02de660(const Unk_Vec4*,Unk_Vec4*);
    void sub_02dca30();
    void sub_02e3700();
    void sub_02e4d00();
    void sub_02e5740(const void*,const Unk_Vec4*,const Unk_Vec4*,float);
    void sub_02e6490(const void*);
    bool sub_02e6740(Unk_Vec4*,Unk_Vec4*,bool,U32);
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
    const Unk_365Property* sub_02de470();                           // LookupPointer(+0x5b4) or NULL
    const Unk_PushObjectRec5b8* sub_02de490();                      // LookupPointer(+0x5b8) or NULL
    I32         sub_02de4b0();
    bool        sub_02df500();
    void        sub_02dd900();                                      // void [V abi]
    Unk_Vec4    sub_02de3a0();      // sret; conj(+0x430) * bound-frame rotation (o55-gint-5)
    // push-object-physics-driven.cpp (TU 365); called with this [V] (o55-gint-5).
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
// point 0x14a3230): overrides Update (+0x28 0x2dff30).  Its D1 tail-calls
// Unk_ProcessStateObj's D1 0xa7d4a0 [V 0x2dff00].  push-object.cpp (TU 363; o55-gint-4).
class PushObject::Active : public NdSimpleObject::Active
{
public:
    void Update() override;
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
    virtual void   vf_10(Process* pObj, Process* pWho, const Unk_InteractAnimArgs* pArgs);                // 0x2d96c0 OnInteract [N]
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
    void vf_10(Process* pObj, Process* pWho, const Unk_InteractAnimArgs* pArgs) override;  // 0x2c11b0 OnInteract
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
    virtual bool vf_698(Process* pWho);                // +0x698 0x2c0ea0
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

// TU 78 (src/unsorted/tu_0078.cpp): game difficulty [I] -- 0x727f0 returns the level (net games:
// sub_03f8dc0, else options +0x2f30), 0x72830 the DC settings of that level (LookupPointer of a
// table entry).  Both are called with &g_15198f8 in rdi and do not read it [V].
struct Unk_15198f8
{
    I32       sub_00727f0();
    const U8* sub_0072830();   // float +0x7c: amount scale [V 0x2c0bf4]
    bool      sub_0073190();   // 0x73190 (TU 78) bool in al; FillHudInventoryState then posts message 0x93adae21 [V 0x8a835] (opus-night)

    void* const* table;
    I32 count;
    bool active;
    bool field_d;
    U8 pad_e[2];
    I32 frames[4];
    I32 field_20;
    I32       m_24;            // +0x24 [V 0x8a85e, 0x8a879] context-process clock frame stored by FillHudInventoryState (opus-night)
    I32 field_28, field_2c, field_30;
    U32 unlocked, group, item, overrideGroup, overrideItem;
    float timers[3];
    float elapsed;
    U32 task;
    U16 field_5c;
    bool allowed, crafted, overrideActive, restricted;
    U8 shown[256]; // +0x62, 0x736b0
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
    virtual void     vf_10(Process* pObj, Process* pWho, const Unk_InteractAnimArgs* pArgs);                   // +0x10 0x2e0db0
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

// item-pickup.cpp (TU 355): restore an item pickup from its
// serial-save record (asserts pData).  Prototype from the call site in serial-save-data.cpp
// [V 0x6d0b18]; role [I] (o55-gmisc-3).
void sub_02c1090(StringId32 levelId, const U8* pData);

// door.cpp (TU 366); appended by o55-gply-13 for player/player-door.cpp.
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
// (openable.cpp, TU 354, play-6) and Door (door.cpp, TU 366; o55-gply-24).  OpenableObject's
// constructor and destructor are inline in the original (OpenableObject::$TypeFactory 0x2bd380
// only runs the NdSimpleObject part) [V].
// ---------------------------------------------------------------------------
class OpenableObject : public NdSimpleObject
{
public:
    OpenableObject() {}
    virtual ~OpenableObject();                                   // +0x000 D1 0x2c0490, +0x008 D0 0x2c04b0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x2bd4c0
    virtual void vf_58();                                        // +0x058 0x2be940 go to state Active
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x2bd3e0 Init
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x2be780 event handler
    virtual void vf_158();                                       // +0x158 0x2bd530
    virtual void vf_1f8();                                       // +0x1f8 0x2bd540 load the saved flags [I]
    virtual void vf_200();                                       // +0x200 0x2bd590 save [I]
    virtual U64  vf_1e8() { return (U64)m_pInteractCtrl; }        // +0x1e8 0x2c04e0 (inline) [V]
    // --- slots introduced by OpenableObject [V vtable 0x14a0940 +0x680..+0x6d0] ---
    virtual void vf_680();                         // +0x680 0x2beb50 go to state Closed [I]
    virtual void vf_688();                         // +0x688 0x2bec20 go to state Opening [I]
    virtual void vf_690();                         // +0x690 0x2becc0 go to state Open [I]
    virtual bool vf_698(bool b);                   // +0x698 0x2bd7d0 jump to open (b) / closed; true when it did (result tested at 0x2be8cb) [V]
    virtual void vf_6a0(bool b);                   // +0x6a0 0x2bdbb0 flag 0x1 of field_418 = b, then vf_200
    virtual bool vf_6a8() { return field_418 & 1; }   // +0x6a8 0x2c04f0 (inline) [V]
    virtual bool vf_6b0();                         // +0x6b0 0x2bdbd0 flag 0x2 of field_418 is clear [V]
    virtual bool vf_6b8(Process* pWho, float radius, float cosAngle);   // +0x6b8 0x2bdbe0 pWho inside the interaction region with these limits [V]
    virtual U32  vf_6c0(I32 side, Process* pWho, bool b);   // +0x6c0 0x2bdfe0 open animation id for pWho on a side (0/1); b: the object's, else pWho's [V arguments, I roles]
    virtual void vf_6c8();                         // +0x6c8 0x2be820
    virtual NdInteractControl* vf_6d0();           // +0x6d0 0x2c0500 (inline: new control, vtable 0x14a0818) [V]

    class Active;
    class Closed;
    class Opening;
    class Open;

    class Unk_ActionPack* sub_02bd5e0(I32 side);            // 0x2bd5e0 the spawner's cinematic action pack (side 1: its vf_40 partner)
    bool sub_02bd640(const Unk_Vec4& posWs);                // 0x2bd640 the point is not on the +z side (two-sided definitions, m_type 6, only)
    U32  sub_02bda40();                                     // 0x2bda40 animation id from player 0's action-pack definition, 0 without
    void sub_02bdf00(bool b);                               // 0x2bdf00 m_pInteractCtrl->sub_07af250(b, false); b also enables both action packs
    BoundFrame sub_02be0a0(I32 side);                       // 0x2be0a0 the object's frame, turned half round about y for side 1
    void sub_02be120();                                     // 0x2be120 focus enter / leave for each screen's player
    void sub_02be470(Process* pWho, U32 animId, float phase);   // 0x2be470 play the open animation from phase

    NdInteractControl* m_pInteractCtrl;   // +0x410 [V 0x2bdf13, 0x2c04e0]
    U8  field_418;                        // +0x418 [V] flags: 0x1 vf_6a0 / vf_6a8, 0x2 set by Opening/Open Enter, cleared by Closed Enter
    // dsize 0x419: Door places its members from +0x41c (tail padding) [V 0x2e9627].
};

// OpenableObject states (vtables 0x14a1060 / 0x14a10a8 / 0x14a10f0).  Their Enter calls 0x7e9990
// and Closed::Update tail-calls NdDrawableObject::Active::Update 0x7a7e30 [V]; base
// NdSimpleObject::Active [I].
class OpenableObject::Active : public NdSimpleObject::Active    // vtable 0x14a1018, record g_158b6d8 (play-6)
{
public:
    virtual ~Active();                         // 0x2c0540 / 0x2c0550
    virtual void Enter();                      // 0x2be850 byte +0x400 = 0 [V]
    virtual void Exit();                       // 0x2be900 byte +0x400 = 1 [V]
    virtual void Update();                     // 0x2be870
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2be910
};
class OpenableObject::Closed : public NdSimpleObject::Active
{
public:
    virtual ~Closed() {}                      // 0x2c0570 / 0x2c0580 (inline in the original)
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2beb20
    virtual void OnEvent(Unk_Event* pEvent);   // 0x2be990
    virtual void Enter();                      // 0x2be950 field_418 &= ~0x2, vf_200 [V]
    virtual void Update();                     // 0x2be980
};
class OpenableObject::Opening : public NdSimpleObject::Active
{
public:
    virtual ~Opening() {}                     // 0x2c05a0 / 0x2c05b0 (inline in the original)
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2bebf0
    virtual void Enter();                      // 0x2beb60 byte +0x400 = 0, field_418 |= 0x2, vf_200 [V]
    virtual void Exit();                       // 0x2bebe0
    virtual void Update();                     // 0x2beb90
};
class OpenableObject::Open : public NdSimpleObject::Active
{
public:
    virtual ~Open() {}                        // 0x2c05d0 / 0x2c05e0 (inline in the original)
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2bec90
    virtual void Enter();                      // 0x2bec30 field_418 |= 0x2, vf_200 [V]
    virtual void Update();                     // 0x2bec60
};

// Interact controls: OpenableObject's (vtable 0x14a0818, created by OpenableObject::vf_6d0) and Door's (vtable 0x14a4870).  Door's overrides:
// +0x08 0x2eb660 DetermineAvailability, +0x28 0x2eb980 RequestInteract, +0x60 0x2ebae0
// DrawInteractHudIcon, +0x68 0x2ea950 GetEntryLocation, +0x90 0x2eb510 EndInteraction [N assert
// function names].  Both destructors are inline down to NdInteractControl's (Door D1 0x2ebc90
// tail-calls 0x7adae0) [V].  Class names UNRESOLVED.
class Unk_OpenableInteractControl : public Unk_GameInteractControl
{
public:
    virtual I32      vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id);       // +0x08 0x2bed80 DetermineAvailability [N]
    virtual void     vf_10(Process* pObj, Process* pWho, const Unk_InteractAnimArgs* pArgs);   // +0x10 0x2c01f0 OnInteract [N]
    virtual void     vf_20(Process* pObj);                                          // +0x20 0x2becf0 Update [N]
    virtual void     vf_28(Process* pObj, Process* pWho, bool a, bool b);           // +0x28 0x2c0010 RequestInteract [N]
    virtual __m128   vf_58(const void* a, const void* b);                           // +0x58 0x2bf1c0 GetBaseCost [N]
    virtual void     vf_60(const void* a, const void* b, bool c, bool d);           // +0x60 0x2bff00 DrawInteractHudIcon [N]
    virtual U32      vf_68(const void* a, const void* b, const void* c, U32* pOut); // +0x68 0x2bf280 GetEntryLocation [N]; c: BoundFrame written
    virtual Unk_Vec4 vf_80(const void* a, const Unk_Vec4* p);                       // +0x80 0x2bfbd0 GetLookAtTargetWs [N]
    virtual ~Unk_OpenableInteractControl() {}                                       // +0xf0 D1 0x2c0460, +0xf8 D0 0x2c0470 (inline in the original)
    // Slots +0x70, +0x88 and +0x90 [V vtable].  NdInteractControl declares them without these
    // arguments, so they are plain members here until those declarations are corrected
    // (proposal in the subsystem write-up; play-6).
    U32              GetApReference(Process* pObj, Process* pWho, BoundFrame* pOut);                       // 0x2bf8e0 [N]
    U32              GetAnimationId(Process* pObj, Process* pWho);                                         // 0x2bfca0 [N]
    void             EndInteraction(Process* pObj);                                                        // 0x2c0350 [N]
    bool             sub_02becd0(const Process* pObj);                              // 0x2becd0 not in state Closed
};
class Unk_DoorInteractControl : public Unk_OpenableInteractControl
{
public:
    I32 vf_08(const void*,Unk_ProcessHandleRec*,U32) override;
    void vf_28(Process*,Process*,bool,bool) override;
    void vf_60(const void*,const void*,bool,bool) override;
    U32 vf_68(const void*,const void*,const void*,U32*) override;
    void EndInteraction(Process*);
    virtual ~Unk_DoorInteractControl();       // D1 0x2ebc90, D0 0x2ebca0
};

// Door [N type record g_158bc70: vtable 0x14a4140, size 0x440, parent OpenableObject].  Lock
// state m_lockState: 1..5 (assert 'newState >= kLockStateUnlocked && newState < kLockStateMax');
// names 1 "unlocked", 2 "locked", 3 "obstructed", 4 "booted", 5 locked unless the player holds
// item 0xf46242eb [V 0x2e9790].  Additional overrides [gp2]: +0x060 0x2e9830 (Init),
// +0x350 0x2e9e80, +0x600 0x2ea690, +0x698 0x2ea2c0, +0x6c0 0x2eb310.
class Door : public OpenableObject
{
public:
    enum { kLockStateUnlocked = 1, kLockStateMax = 6 };   // [N assert text] values [V 0x2ea12f]

    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_350() override;
    void vf_600(U64,U64,U64) override;
    bool vf_698(bool) override;
    U32 vf_6c0(I32,Process*,bool) override;
    void sub_02e9c90();
    bool sub_02ea7e0(Process*,U32,float);
    Door();                                                      // 0x2e96d0 (inlined into the factory)
    virtual ~Door();                                             // +0x000 D1 0x2e9740, +0x008 D0 0x2e9760
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x2ea1e0
    virtual I32  vf_68(Unk_ProcessSpawnInfo* pInfo);             // +0x068 0x2e9e40
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x2ea070 event handler
    virtual void vf_1f8();                                       // +0x1f8 0x2ea1f0 load the saved lock state [I]
    virtual void vf_200();                                       // +0x200 0x2ea260 save it [I]
    virtual bool vf_540() { return true; }                       // +0x540 0x2ebcc0 (mov al, 1)
    virtual bool vf_588() { return 0; }                          // +0x588 0x2ebcd0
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
const char* sub_02e9790(Process* pPlayer, I32 state, U32 kind, bool b);
// 0x2eb890: 1 unless pDoor->field_42e; then 0 without a player, else whether the player's
// +0x11c0 object answers slot +0xa8 >= slot +0xc0 for id 0x2ce414c0.  rdi unread [V abi].
I32 sub_02eb890(const void* pUnused, Door* pDoor, Process* pPlayer);

// ===========================================================================
// CarryObject [N type record g_158b818]: vtable 0x14a1ab0 (address point 0x14a1ac0), size 0xde0
// [V 0x2ca0ee], parent NdRigidBodyObject [N].  Code in carry-object.cpp (TU 356, play-5) and
// carry-object-ladder-plank-utils.cpp (TU 358, play-6).  Section appended by play-5; play-6 may
// correct the block of TU 358 members.  Roles in comments are [I] unless tagged.
// ===========================================================================
#include "unk/state-script.h"   // Unk_ScriptPointer

struct Unk_ActionPack;          // unk/nav.h

// DC record of a carry object (LookupPointer; CarryObject +0x680).  Only the members read by
// TU 356.  Name UNRESOLVED.
struct Unk_CarryObjectDef
{
    U32             m_typeId;        // +0x00 [V] script "get-carry-object-type"
    U32             m_flags;         // +0x04 [V] copied to CarryObject +0x518
    float           field_08;        // +0x08 [V] throw speed
    float           field_0c;        // +0x0c [V]
    const char*     field_10;        // +0x10 [V] object type to spawn when it breaks (-> +0x600)
    float           field_18;        // +0x18 [V] height offset
    U8              field_1c;        // +0x1c [V]
    U8              field_1d;        // +0x1d [V]
    U8              pad_1e[2];
    U32             m_numGrabJoints; // +0x20 [V] <= kMaxGrabJoints (16) [N assert text]
    U32             pad_24;
    const U32*      m_grabJoints;    // +0x28 [V] joint name ids
    U32             field_30;        // +0x30 [V] -> CarryObject +0xd40
    U32             field_34;        // +0x34 [V] -> CarryObject +0xd44
    const float*    field_38;        // +0x38 [V] three Euler angles in degrees
    const Unk_Vec4* field_40;        // +0x40 [V] offset
    const Unk_Vec4* field_48;        // +0x48 [V] throw direction
    float           field_50;        // +0x50 [V] probe radius
    U32             field_54;        // +0x54 [V] HUD icon
    U32             field_58;        // +0x58 [V] HUD icon
    U32             pad_5c;
    const char*     field_60;        // +0x60 [V] explosion name
    U32             pad_68;
    I32             field_6c;        // +0x6c [V]
    void*           field_70;        // +0x70 [V]
    U32             m_interactDefId; // +0x78 [V] argument of the interact control's Init
    U8              pad_7c[0xc];
    U32             m_explosionId;   // +0x88 [V]
    U32             field_8c;        // +0x8c [V] default of the spawn key 0xcb7c8b47
};
static_assert(offsetof(Unk_CarryObjectDef, field_8c) == 0x8c, "Unk_CarryObjectDef layout");

// Probe helper (0xf0 bytes; functions in TU 515: sub_04f3fb0, sub_04f4190, sub_04f41a0,
// SetupGapDetectionProbes, CheckGapDetectionResult).  Name UNRESOLVED.
class Unk_CarryProbe
{
public:
    Unk_CarryProbe();                // inline in CarryObject's constructor [V 0x2ca6e8..]
    ~Unk_CarryProbe();               // inline in the destructor [V 0x2ca3df..]
    void*          m_pResults;       // +0x00 [V] deleted by its user once the probe is done
    void*          m_pProbes;        // +0x08 [V] same
    alignas(16) U8 m_job[0xd0];      // +0x10 [V] cast job (constructor sub_0936f00, destructor sub_0927c10)
    I32            m_count;          // +0xe0 [V]
    U8             field_e4;         // +0xe4 [V]
    U8             field_e5;         // +0xe5 [V]
    U8             pad_e6[0xa];
};
static_assert(sizeof(Unk_CarryProbe) == 0xf0, "Unk_CarryProbe size");

// Interact control embedded at +0xcc0 (vtable 0x14a19a8, address point 0x14a19b8).  Function
// names in comments are [N assert function name].  Class name UNRESOLVED.
class Unk_CarryInteractControl : public Unk_GameInteractControl
{
public:
    virtual I32    vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id);          // 0x2c9570 DetermineAvailability
    virtual void   vf_10(Process* pObj, Process* pWho, const Unk_InteractAnimArgs* pArgs);                       // 0x2c4bd0 OnInteract
    virtual void   vf_20(Process* pObj);                                              // 0x2c3f00 vf_00(pObj)
    virtual void   vf_28(Process* pObj, Process* pWho, bool a, bool b);               // 0x2c48b0 RequestInteract
    virtual void   vf_30(Process* pObj, Process* pWho, U32 c);                        // 0x2c4d60
    virtual void   vf_38(Process* pObj, U32 a, float b);                              // 0x2c4e70
    // 0x2c4b30 GetGrabPoints sits in slot +0x40 [V vtable].  The base declares vf_40 without
    // arguments, so it is a plain member here until that declaration takes (pObj, pOut, max, pPos).
    U32            GetGrabPoints(const void* a, Unk_Vec4* pOut, U32 max, const Unk_Vec4* pPos);
    virtual Unk_Vec4 vf_48(const void* a, const void* b, const float* p);             // 0x2c4590 GetInteractionRadius
    virtual void   vf_50(Unk_InteractRadii* pOut, const void* a, const void* b, bool alt);   // 0x2c41d0 GetInteractThresholds
    virtual __m128 vf_58(const void* a, const void* b);                               // 0x2c3f80 GetBaseCost
    virtual void   vf_60(const void* a, const void* b, bool c, bool d);               // 0x2c46f0 DrawInteractHudIcon
    virtual U32    vf_98(const void* a, Process* pWho);                               // 0x2c4420 GetHudIcon
    virtual ~Unk_CarryInteractControl();                                              // D1 0x2ca390, D0 0x2ca3a0
    bool           sub_02c4190(Process* pObj);                // 0x2c4190 not selectable (this unread)
};

struct Unk_HandlePair                // {record, unique id} of a process as stored in game objects
{
    Unk_ProcessHandleRec* m_rec;     // +0x00 [V]
    U32                   m_pid;     // +0x08 [V]
};

class CarryObject : public NdRigidBodyObject
{
public:
    CarryObject();                                               // 0x2ca600
    virtual ~CarryObject();                                      // D1 0x2ca3c0, D0 0x2ca460
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x2c5ca0 relocate
    virtual void vf_58();                                        // +0x058 0x2ca150 go Active
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x2c4f00 Init [N assert]
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x2c8770 events
    virtual U32  vf_80();                                        // +0x080 0x2c9ff0 0x120 (state size)
    virtual void vf_a0();                                        // +0x0a0 0x2c7630
    virtual U32  vf_d0();                                        // +0x0d0 0x2ca510 vf_190()
    virtual void vf_158();                                       // +0x158 0x2c5c20 OnKillProcess
    virtual U32  vf_190();                                       // +0x190 0x2c8740 spawner id, else +0x608
    virtual U64  vf_1e8();                                       // +0x1e8 0x2ca520 &m_interactCtrl
    virtual Locator vf_1f0(Unk_ProcessHandleRec* pWho, U32 whoId);   // +0x1f0 0x2d0df0 (TU 358)
    virtual void vf_340();                                       // +0x340 0x2c70f0
    virtual void vf_350();                                       // +0x350 0x2c76a0
    virtual bool vf_3e0();                                       // +0x3e0 0x2ca540 is a ladder (flag 0x2000)
    virtual bool vf_3e8();                                       // +0x3e8 0x2ca550 is a plank (flag 0x4000 or bit 17)
    virtual bool vf_3f0();                                       // +0x3f0 0x2ca570
    virtual U32  vf_460();                                       // +0x460 0x2c3f10
    virtual bool vf_480(U64 a1);                                 // +0x480 0x2ca590 true
    virtual U32  vf_570(U64 a1, U64 a2, U64 a3);                 // +0x570 0x2cd5f0 (TU 358) (pPlayer, Unk_Vec4* pOut0, Unk_Vec4* pOut1) [V]
    virtual bool vf_588();                                       // +0x588 0x2ca5a0
    // --- slots introduced by CarryObject ---
    virtual void vf_658();                                       // +0x658 0x2ca190 go Carried
    virtual void vf_660();                                       // +0x660 0x2ca200 go PhysicsMove
    virtual void vf_668();                                       // +0x668 0x2ca260 go NetMove
    virtual void vf_670();                                       // +0x670 0x2ca2a0 go NpcCarry
    virtual void vf_678();                                       // +0x678 0x2ca300 go ProbeForLean
    virtual void vf_680();                                       // +0x680 0x2ca360 go ProbeForPlaceAcrossGap
    virtual bool vf_688();                                       // +0x688 0x2ca5f0 true

    class Active;                    // states [N state records g_158b8c0..g_158b980]
    class Carried;
    class PhysicsMove;
    class NetMove;
    class NpcCarry;
    class ProbeForLean;
    class ProbeForPlaceAcrossGap;

    // TU 356 (carry-object.cpp), non-virtual.
    Process* sub_02c1f90();                                      // process carrying the object (+0x670)
    I32      sub_02c20d0(Locator* pOut, U32* pJoints, U32 max, const Unk_Vec4* pPos);   // grab locators, count
    Locator  sub_02c23a0(U32 jointNameId);                       // world locator of a joint (uninitialised when there is none)
    I32      GetGrabPointsLs(Unk_Vec4* pOut, U32 max, const Unk_Vec4* pPos);            // 0x2c2410 [N assert]
    bool     GetBestGrabLocatorWs(Locator* pOut, const Unk_Vec4* pPos);                 // 0x2c2610 [N assert]
    Locator  sub_02c2780(Process* pHolder);                      // hand attach point of pHolder (0xe446a2ce / 0x61a48e01, def flag 0x40)
    Locator  sub_02c27e0(Process* pObj, U32 pointId);            // attach point of pObj (this unread)
    void     sub_02c2830(NdLocatableObject* pObj, Process* pHolder);   // grab rotation -> +0x6f0
    Locator  sub_02c30a0(Process* pHolder);                      // world locator when held by pHolder
    Locator  sub_02c3340(Process* pNpc);                         // attach point when carried by an NPC
    Unk_Vec4 GetThrowVector(const Unk_Vec4* pPos, bool b, float scale);                 // 0x2c33d0 [N assert]
    BoundFrame sub_02c3620(const Unk_Vec4* pPos);                // own frame turned away from *pPos
    bool     sub_02c37f0(Process* p);
    void     sub_02c3860();                                      // follow the carrying player
    void     sub_02c3de0();                                      // follow the carrying NPC
    U32      sub_02c3f20();                                      // type id of the DC record
    void     sub_02c5a90();                                      // nav blocker box
    bool     sub_02c62b0(Process* p);                            // in m_hitList
    void     sub_02c6590(const Unk_Vec4* pPos, bool b);          // request drop kind 1
    void     sub_02c65c0(const Unk_Vec4* pPos, bool b);          // request drop kind 2
    void     sub_02c65f0();                                      // carry the requested drop out
    void     sub_02c77b0();                                      // network HUD icons
    void     sub_02c7f30(Process* p);                            // explode
    bool     sub_02c8300(const Unk_Vec4* pFrom, const Unk_Vec4* pTo, bool* pHit);   // near or nothing in between (this unread)
    bool     sub_02c8480(NdLocatableObject* pFrom, const Unk_Vec4* pTo);   // something in between (this unread)
    U32      sub_02c85a0();                                      // carry type (spawner key 0x1d50437f)
    U32      sub_02c8700();                                      // net member id of the owner
    float    sub_02c9430();
    void     sub_02c94a0(bool pickup, const I32* pStart, const I32* pEnd);   // pick-up / drop in progress
    void     sub_02c9500();
    I32      sub_02c9510();
    void*    sub_02c9f30();
    bool     sub_02c9f90();

    // TU 358 (carry-object-ladder-plank-utils.cpp; play-6), as called from TU 356 [V arguments].
    bool     sub_02cd3b0(Unk_ActionPack** ppA, Unk_ActionPack** ppB);   // the spawner's action pack and its partner
    void     sub_02cd4e0();
    void     sub_02cd560();
    I32      sub_02cd740();                                      // 0 / 1 / 2 from the tilt of the local z axis [I]
    float    sub_02ce080();
    bool     sub_02ce250(I32 kind, float dy);                    // dy inside the reach window (kind compared with 1 [V 0x2ce3e4])
    void     sub_02ce8f0();
    Locator  sub_02cf960();                                      // highest grab joint
    Locator  sub_02cfa10();                                      // lowest grab joint
    bool     sub_02d0200(Process* pPlayer);
    bool     sub_02d0500(Process* pPlayer, I32 kind, U32 a);
    bool     sub_02d0640(Process* pPlayer, I32 kind, U32 a, const Unk_Vec4* pPos);
    bool     sub_02d0950(Process* pPlayer, const Locator* pLoc);
    Locator  sub_02d0bd0(U32 jointNameId, const Locator* pLoc);
    float    sub_02d0db0(U32 settingsId);
    Unk_Vec4 sub_02d12f0(Unk_ProcessHandleRec* pRec, U32 id, bool* pValid);
    void     sub_02d1380(Locator* pLoc, U32 settingsId);
    void     sub_02d13f0();
    void     sub_02d1410();
    void     sub_02d14b0();
    void     sub_02d1780();

    // +0x510..+0x51f lie in the tail padding NdRigidBodyObject declares above (pad_50d ends at
    // +0x520; the original object ends at +0x510 [V 0x2ca64b]), so they are reached by accessors.
    void* Unk_Listener()     { return (U8*)this + 0x510; }            // +0x510 [V] body listener (vtable 0x14a1958)
    U32&  Unk_Flags()        { return *(U32*)((U8*)this + 0x518); }   // +0x518 [V] copy of the DC record's m_flags
    I32&  Unk_DropRequest()  { return *(I32*)((U8*)this + 0x51c); }   // +0x51c [V] 0 none, 1, 2, 3, 4

    // +0x520: 23 one-bit flags [V].  m_f<n> = bit n.
    U32 m_f0  : 1;   // blending to the hand
    U32 m_f1  : 1;   // explosion / break pending
    U32 m_f2  : 1;
    U32 m_f3  : 1;
    U32 m_f4  : 1;   // pick-up in progress (network)
    U32 m_f5  : 1;   // drop in progress (network)
    U32 m_f6  : 1;
    U32 m_f7  : 1;   // set by vf_340
    U32 m_f8  : 1;
    U32 m_f9  : 1;   // gap found
    U32 m_f10 : 1;   // +0xd50 valid
    U32 m_f11 : 1;   // lean failed
    U32 m_f12 : 1;
    U32 m_f13 : 1;   // spawn key 0x2dcd9dbc
    U32 m_f14 : 1;   // spawn key 0x5b960919
    U32 m_f15 : 1;
    U32 m_f16 : 1;
    U32 m_f17 : 1;   // spawn key 0x7f126deb
    U32 m_f18 : 1;
    U32 m_f19 : 1;
    U32 m_f20 : 1;
    U32 m_f21 : 1;
    U32 m_f22 : 1;
    U8  pad_523;     // +0x523 [V] not part of the flag word: the flags are read and written as 3 bytes (0x2ca570)

    I32               field_524;     // +0x524 [V] time stamp (sub_0a75080)
    U8                pad_528[8];
    Unk_Vec4          field_530;     // +0x530 [V] position of the previous network sync
    Unk_Vec4          field_540;     // +0x540 [V] drop position
    float             field_550;     // +0x550 [V] height found by sub_04f41a0
    U32               pad_554[3];
    Unk_Vec4          field_560;     // +0x560 [V]
    void*             field_570;     // +0x570 [V] network snapshots (0x5c0 bytes, constructor sub_0c05250)
    U64               pad_578;
    BoundFrame        field_580;     // +0x580 [V]
    Unk_Vec4          field_5e0;     // +0x5e0 [V]
    struct Unk_HandleList            // 'ListArray' of process handles, capacity 4 [N list-array.h assert]
    {
        U32             m_size;      // +0x00 [V][N]
        U32             m_allocSize; // +0x04 [V][N]
        Unk_HandlePair* m_data;      // +0x08 [V] new[0x40]
        Unk_HandleList();            // inline
        ~Unk_HandleList() { m_size = 0; }
    } m_hitList;                     // +0x5f0 [V] processes hit by the current throw
    const char*       field_600;     // +0x600 [V] DC record +0x10
    StringId32        field_608;     // +0x608 [V] name id of the spawner
    U32               pad_60c;
    Unk_HandlePair    field_610;     // +0x610 [V] thrower
    Unk_Vec4          field_620;     // +0x620 [V]
    I32               field_630;     // +0x630 [V] clock stamp, set by Active::Enter in network games
    I32               field_634;     // +0x634 [V] -1
    I32               field_638;     // +0x638 [V] spawn key 0x4792901
    I32               field_63c;     // +0x63c [V] spawn key 0x4a63b752
    U64               field_640;     // +0x640 [V] handle {record, id +0x648}
    U32               field_648;     // +0x648 [V]
    U32               pad_64c;
    float             field_650;     // +0x650 [V] spawn key 0xb1578c13
    float             field_654;     // +0x654 [V] spawn key 0xfcc661d5
    U32               field_658;     // +0x658 [V] HUD icon, spawn key 0x6087e2e9
    float             field_65c;     // +0x65c [V] radius, spawn key 0x25f154ce
    I32               field_660;     // +0x660 [V] start / end time of sub_02c94a0
    I32               field_664;     // +0x664 [V]
    U32               field_668;     // +0x668 [V] net member id of the carrier
    U32               pad_66c;
    Unk_HandlePair    field_670;     // +0x670 [V] carrier
    Unk_ScriptPointer m_pDef;        // +0x680 [V] Unk_CarryObjectDef
    float             field_698;     // +0x698 [V] blend to the hand, 0..1
    U32               pad_69c;
    Locator           field_6a0;     // +0x6a0 [V] blend start
    Locator           field_6c0;     // +0x6c0 [V]
    I32               field_6e0;     // +0x6e0 [V] time stamp (sub_0a75080)
    float             field_6e4;     // +0x6e4 [V]
    U8                pad_6e8[8];
    Unk_Vec4          field_6f0;     // +0x6f0 [V] grab rotation
    I32               field_700;     // +0x700 [V] throw kind 0 / 1 / 2
    U32               pad_704;
    Unk_HandlePair    field_708;     // +0x708 [V] carrying NPC
    U64               pad_718;
    Unk_CarryProbe    field_720;     // +0x720 [V]
    Unk_CarryProbe    field_810;     // +0x810 [V]
    Unk_CarryProbe    field_900;     // +0x900 [V]
    Unk_CarryProbe    field_9f0;     // +0x9f0 [V]
    Unk_CarryProbe    field_ae0;     // +0xae0 [V]
    Unk_CarryProbe    field_bd0;     // +0xbd0 [V]
    Unk_CarryInteractControl m_interactCtrl;   // +0xcc0 [V]
    U32               m_numGrabJoints;   // +0xd28 [V] valid joints of the DC record
    U32               pad_d2c;
    U32*              m_grabJoints;  // +0xd30 [V] joint name ids
    U32               field_d38;     // +0xd38 [V] joint name id
    U32               pad_d3c;
    U32               field_d40;     // +0xd40 [V] joint name ids of the two ends [I]
    U32               field_d44;     // +0xd44 [V]
    U32               field_d48;     // +0xd48 [V] id passed to sub_02d0db0 / sub_02d1380
    U32               pad_d4c;
    Locator           field_d50;     // +0xd50 [V] wall / tap locator
    I32               field_d70;     // +0xd70 [V]
    U32               pad_d74[3];
    Unk_Vec4          field_d80;     // +0xd80 [V]
    Locator           field_d90;     // +0xd90 [V]
    U32               field_db0;     // +0xdb0 [V] 0
    float             field_db4;     // +0xdb4 [V] 1.0
    float             field_db8;     // +0xdb8 [V] 1.0
    I32               field_dbc;     // +0xdbc [V] 5
    Locator           field_dc0;     // +0xdc0 [V] event 0x88432cd0
};
static_assert(sizeof(CarryObject) == 0xde0, "CarryObject size");
static_assert(offsetof(CarryObject, field_524) == 0x524, "CarryObject +0x524");
static_assert(offsetof(CarryObject, field_580) == 0x580, "CarryObject +0x580");
static_assert(offsetof(CarryObject, m_pDef) == 0x680, "CarryObject +0x680");
static_assert(offsetof(CarryObject, field_720) == 0x720, "CarryObject +0x720");
static_assert(offsetof(CarryObject, m_interactCtrl) == 0xcc0, "CarryObject +0xcc0");
static_assert(offsetof(CarryObject, field_dc0) == 0xdc0, "CarryObject +0xdc0");

CarryObject*       sub_02c1ad0(Process* p);         // checked downcasts (type record g_158b818; declared as U8[] in unk/game-ai.h) [V]
const CarryObject* sub_02c1b10(const Process* p);
// 0x2c1b50: velocity that throws a body from *pFrom to *pTo (kind 0 / 1 / other) [I].
Unk_Vec4 sub_02c1b50(const Unk_Vec4* pFrom, const Unk_Vec4* pTo, const Unk_Vec4* pTargetVel, I32 kind, float speed);
// ---- end of the CarryObject section (play-5) ----

// ---------------------------------------------------------------------------
// play-6: DebrisObject (src/unsorted/tu_0352.cpp) and BreakableWindow (tu_0353.cpp).
// ---------------------------------------------------------------------------
struct Unk_RigidBodyData;      // unk/ndphys.h

// Wind applied to debris: g_158b530, 0x20 bytes [V 0x2bbae0, 0x2bc21b].  Name UNRESOLVED.
struct Unk_DebrisWind
{
    Unk_Vec4 m_wind;     // +0x00 [V] last wind vector, physics world space turned to game space [I]
    U8       field_10;   // +0x10 [V] 0 (static initialiser); no reader in TU 352
    Unk_DebrisWind() { field_10 = 0; }

    void sub_02bbf60();  // per-frame reset (PhysicsUpdate 0x5a30); rdi not read [V]
    void sub_02bbd80(Unk_RigidBodyData* pBody, float scale);   // samples the wind, pushes the body
};
extern Unk_DebrisWind g_158b530;

// DebrisObject [N type record g_158b498: vtable 0x149fa70, size 0x420, parent NdSimpleObject].
class DebrisObject : public NdSimpleObject
{
public:
    virtual ~DebrisObject();                           // +0x000 D1 0x2bc0c0, +0x008 D0 0x2bc0d0
    virtual void vf_58();                              // +0x058 0x2bbf40 go to Active
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);   // +0x060 0x2bb960 Init
    virtual void vf_78(Unk_Event* pEvent);             // +0x078 0x2bba70 event handler

    class Active;

    void sub_02bbae0();          // apply the wind to every dynamic body
    bool sub_02bc0f0() const;    // low byte of field_400 set and no wind

    // +0x40c (NdSimpleObject::field_40c) is a float here: wind scale, spawn key 0xdbc908c1 and
    // event 0x5c9f5d46 [V 0x2bb98f, 0x2bba98].
    float&       WindScale()       { return *(float*)&field_40c; }
    const float& WindScale() const { return *(const float*)&field_40c; }

    U8 pad_410[0x420 - 0x410];   // size 0x420 [V factory]; nothing read there in TU 352
};
class DebrisObject::Active : public NdSimpleObject::Active   // vtable 0x14a0108, record g_158b550
{
public:
    virtual ~Active();                                 // 0x2bc110 / 0x2bc120
    virtual void Update();                             // +0x28 0x2bc140
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2bbf10
};

// BreakableWindow [N type record g_158b5b0: vtable 0x14a0188, size 0x460, parent NdSimpleObject]:
// a window with the traversal action pack of the spawner in field_40c (spawn key 0x3dd6db05).
class BreakableWindow : public NdSimpleObject
{
public:
    BreakableWindow() { m_hAp = 0xffffffff; }          // inlined into the factory [V 0x2bc2ed]
    virtual ~BreakableWindow();                        // +0x000 D1 0x2bc8d0, +0x008 D0 0x2bc8e0
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);   // +0x060 0x2bc310 Init
    virtual void vf_78(Unk_Event* pEvent);             // +0x078 0x2bc490 event handler

    U32     m_hAp;         // +0x410 [V] action-pack handle (sub_0898520 / sub_0898540), -1 none
    U32     pad_414[3];
    Locator field_420;     // +0x420 [V] world locator at Init; the window plane is its z axis [V 0x2bc4ec]
    float   field_440;     // +0x440 [V] spawn key 0x04a015e0: base path cost [I role]
    float   field_444;     // +0x444 [V] spawn key 0xd3f7c5b5: cost added in proportion to event 0xba75f277
    U32     field_448;     // +0x448 [V] 0 (Init); divisor of that proportion (unsigned), never set in TU 353
    U8      pad_44c[0x460 - 0x44c];   // size 0x460 [V factory]
};
// ---- end play-6 (TUs 352, 353) ----

// ---------------------------------------------------------------------------
// play-6: openable.cpp (TU 354) helpers; used by door.cpp's interact control too.
// ---------------------------------------------------------------------------
// Third argument of OnInteract (interact control slot +0x10); NULL: both 0. [V 0x2c0278]
struct Unk_InteractAnimArgs
{
    float m_phase;    // +0x00 start phase
    U32   m_animId;   // +0x04 animation id, 0: the object's own
};

// Interaction region of an openable object (0x60 bytes), filled from its interact definition. [V]
struct Unk_OpenableRegion
{
    Unk_Vec4 m_pos;        // +0x00 centre; w: radius (def +0x20)
    Unk_Vec4 field_10;     // +0x10 centre without the z offset: the mirror point of sub_02bcb80
    Unk_Vec4 field_20;     // +0x20 the object's position (y: height compared with field_50)
    Unk_Vec4 m_dir;        // +0x30 the object's z axis
    Unk_Vec4 m_cosAngle;   // +0x40 cosine of def +0x24 (degrees), splatted
    float    field_50;     // +0x50 height limit (def +0x28), used when > 0
    U8       field_54;     // +0x54 two-sided (def m_type == 6)
    U8       pad_55[0xb];

    void sub_02bc980(OpenableObject* pObj);              // 0x2bc980 fill from pObj
    void sub_02bcb80();                                  // 0x2bcb80 mirror to the other side
    bool sub_02bcbc0(Process* pWho, float cosAngle) const;   // 0x2bcbc0 pWho inside this side
    bool sub_02bcd00(Process* pWho) const;               // 0x2bcd00 inside either side, own angle
    bool sub_02bcfd0(Process* pWho, float cosAngle) const;   // 0x2bcfd0 inside either side
};

// Cinematic action-pack definition returned by sub_008ff30, as read by the openable objects
// (layout-compatible view of Unk_CapAnimDef, unk/game-ai.h). [V 0x2bdb7b, 0x2be07c, 0x2be082]
struct Unk_CapOpenDef
{
    U8  pad_00[0x18];
    U32 field_18;   // +0x18 animation id, the character's [I]
    U32 field_1c;   // +0x1c animation id, the object's [I]
    U32 field_20;   // +0x20 animation id of the already open object [I]
};

OpenableObject*       sub_02bd300(Process* p);         // 0x2bd300 checked downcast
const OpenableObject* sub_02bd340(const Process* p);   // 0x2bd340 same, const
extern Unk_TypeRecord  g_158b648;   // type record "OpenableObject"
extern Unk_StateRecord g_158b6d8;   // OpenableObject "Active"
extern Unk_StateRecord g_158b6f8;   // OpenableObject "Closed"
extern Unk_StateRecord g_158b718;   // OpenableObject "Opening"
extern Unk_StateRecord g_158b738;   // OpenableObject "Open"
// ---- end play-6 (TU 354) ----

// ---- play-8 (player-inventory.cpp, TU 464) ----
// Callees of player-inventory.cpp.  Prototypes from abi and the call sites [V]; roles [I].
void sub_0073280(Unk_15198f8* self);      // 0x73280 statistics update after a craft (does not read self [I])
void sub_004cf10(StringId32 groupId);     // 0x4cf10 (item-drop.cpp)
// ---- end play-8 ----
