// Vehicle declarations (t1ps4/src/game/vehicle/): vehicle-spline-tracker.cpp (TU 646), used by
// rail-vehicle.cpp (TU 638).
// NOT an original header.  Owner: o55-gspl-3.  Others may append; keep edits small.
// Evidence tags: [V] offset / role read from the machine code (address given), [N] name from
// image text (assert / __FUNCTION__ strings), [I] inferred.
#ifndef UNK_GAME_VEHICLE_H
#define UNK_GAME_VEHICLE_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"    // U8..U64, I32, I64, StringId32
#include "unk/simd-vec.h"   // Unk_Vec4
#include "unk/spline.h"     // Unk_SplineTracker, Unk_CatmullRom

// ---------------------------------------------------------------------------
// VehicleSplineTracker (vehicle-spline-tracker.cpp, TU 646).  Name [N]: __FUNCTION__
// 'VehicleSplineTracker' of the constructor's assert (0x665a76).  Not polymorphic; 0x330 bytes
// (the default constructor 0x665980 initialises up to +0x330), embedded in RailVehicle.
// Two spline trackers held a wheelbase apart (m_wheelOffsetFront_m + m_wheelOffsetRear_m) on
// the same spline; the vehicle position and direction are derived from their two points.
// "mode" arguments: 0 front tracker, 1 rear tracker, 2 the vehicle point between them [V].
// ---------------------------------------------------------------------------
class VehicleSplineTracker
{
public:
    VehicleSplineTracker();                                                     // 0x665980
    VehicleSplineTracker(const Unk_CatmullRom* pSpline, float wheelOffsetFront_m,
                         float wheelOffsetRear_m);                              // 0x6659d0 [N]
    void sub_0665c20();                                                         // position + direction from the two points
    void sub_0665dc0(I64 delta, uintptr_t lo, uintptr_t hi);                    // relocate both trackers
    Unk_SplineTracker*       sub_0665e00(I32 which);                            // 1: rear, else front
    const Unk_SplineTracker* sub_0665e10(I32 which) const;                      // same code as 0x665e00
    void  SetSpline(const Unk_CatmullRom* pSpline, float wheelOffsetFront_m,
                    float wheelOffsetRear_m);                                   // 0x665e20 [N]
    void  SetCurrentVirtualDistance_m(float distance, I32 mode);                // 0x666080 [N]
    Unk_CatmullRom*       sub_0666360();                                        // front tracker's spline
    const Unk_CatmullRom* sub_0666370() const;                                  // front tracker's spline
    StringId32 sub_0666380() const;                                             // front tracker's spline name id
    float sub_0666390() const;                                                  // wheelbase
    float sub_06663b0() const;                                                  // front tracker's spline length
    float sub_06663c0() const;
    float sub_0666400(I32 mode) const;                                          // distance of a mode
    float sub_06664b0(I32 mode, bool b);                                        // same through sub_07c6370
    void  sub_0666570();
    bool  sub_06665a0();                                                        // reached the end of an open spline [I]
    bool  sub_0666620() const;                                                  // a transfer is queued
    float sub_0666650() const;                                                  // field_328
    float sub_0666660() const;                                                  // field_32c
    void  sub_0666670(float a, float b);                                        // field_328, field_32c
    Unk_Vec4 sub_0666690(I32 mode);                                             // point of a mode
    Unk_Vec4 sub_06666e0(I32 mode);                                             // direction of a mode
    void  sub_0666730(Unk_Vec4* pFront, Unk_Vec4* pRear, Unk_Vec4* pPos, Unk_Vec4* pDir);
    bool  sub_0666840(const Unk_CatmullRom* pSpline, I32 mode);                 // both trackers' sub_07c5660
    bool  sub_0666880();
    bool  sub_06668e0(const Unk_CatmullRom* pSpline, float distance);           // both trackers' sub_07c6070
    void  sub_0666a70() const;                                                  // empty (called by RailVehicle::DebugDraw)

    Unk_SplineTracker m_front;                // +0x000 [V] ahead by the wheelbase (front/rear [I])
    Unk_SplineTracker m_rear;                 // +0x180 [V]
    Unk_Vec4          m_pos;                  // +0x300 [V 0x665c20] vehicle point
    Unk_Vec4          m_dir;                  // +0x310 [V 0x665c20] unit rear -> front direction
    float             m_wheelOffsetFront_m;   // +0x320 [N assert 0x665a51]
    float             m_wheelOffsetRear_m;    // +0x324 [N]
    float             field_328;              // +0x328 [V] sideways offset of m_pos (along cross(up, m_dir))
    float             field_32c;              // +0x32c [V] backwards offset of m_pos (along -m_dir)
};

// ---------------------------------------------------------------------------
// hug-ground-controller.cpp (TU 639).  Appended by o55-gveh-1.
// Class names [N]: 'HugGroundController' (__FUNCTION__ of the constructor 0x65ece0),
// 'HugSolidGroundController' (__FUNCTION__ of the derived constructor 0x660860),
// 'HugGroundManager' (prefix of the RemoveGroundHugger message).  Field names [N] from
// assert text: m_pHugGroundInfo, m_numGroundHuggers, kMaxGroundHuggers, m_type.
// ---------------------------------------------------------------------------
#include "unk/game-object.h"    // NdGameObject, Unk_ParticleRef, Unk_CastJob, Locator
#include "unk/state-script.h"   // Unk_ScriptPointer

// One wheel of a HugGroundController (0xe0 bytes, 8 of them at +0x30) [V].
struct Unk_HugGroundWheel
{
    U8              pad_00[0x90];
    I32             field_90;     // +0x90 [V 0x6623e0] < 0: the controller casts no rays
    U8              pad_94[0xc0 - 0x94];
    Unk_ParticleRef field_c0;     // +0xc0 [V 0x660a10] particle, killed by HugSolidGroundController::vf_08
    U8              pad_d0[5];
    U8              field_d5;     // +0xd5 [V 0x6623e0] cleared when the rays are counted
    U8              pad_d6[0xe0 - 0xd6];
};

// Abstract base (vtable 0x14ca448, 10 slots; slots 0 and 1 are __cxa_pure_virtual).  0x760 bytes.
class HugGroundController
{
public:
    HugGroundController(NdGameObject* pObject, StringId32 hugGroundInfoId);   // 0x65ece0 [N]
    virtual void vf_00(I64 delta, uintptr_t lo, uintptr_t hi) = 0;   // +0x00 relocate
    virtual void vf_08() = 0;                                        // +0x08 shut down
    virtual void UpdateWheels();                                     // +0x10 0x65fd40 [N]
    virtual bool HugGround(U64 a1, U64 a2);                          // +0x18 0x662900 false [I name: override 0x660ac0]
    virtual U32  vf_20();                                            // +0x20 0x662910 0
    virtual U32  vf_28();                                            // +0x28 0x662920 0: ray count
    virtual void PopulateRayCastJobNoLock(I32* pRayIndex, Locator loc);   // +0x30 0x662930 empty [I name: override 0x662430]
    virtual Unk_Vec4 vf_38();                                        // +0x38 0x662940 (0,1,0,0)
    virtual Unk_Vec4 vf_40();                                        // +0x40 0x662950 (0,1,0,0)
    virtual void vf_48(bool b);                                      // +0x48 0x662960 field_75c = b

    void     InitWheels();                                           // 0x65ef20 [N]
    Process* sub_065ec60();                                          // object of the handle (no caller)
    float    sub_065f5c0() const;                                    // field_754
    float    sub_065f5d0() const;                                    // field_758
    float    sub_0660730();                                          // reply to event 0x80d9115e from the object

    Unk_ProcessHandleRec* field_08;   // +0x08 [V] handle of the object passed to the constructor
    U32                   field_10;   // +0x10 [V] its process id
    U32                   pad_14;
    Unk_ScriptPointer     m_pHugGroundInfo;   // +0x18 [N] DC record; m_type (+0x00) [N]
    Unk_HugGroundWheel    field_30[8];        // +0x30 [V]
    U32                   field_730;   // +0x730 [V] loop count of UpdateWheels
    U32                   field_734;   // +0x734 [V]
    U32                   field_738;   // +0x738 [V] wheels with rays / particles
    U32                   pad_73c;
    Unk_Vec4              field_740;   // +0x740 [V] (1,0,0,0) after construction
    I32                   field_750;   // +0x750 [V] 2 after construction
    float                 field_754;   // +0x754 [V]
    float                 field_758;   // +0x758 [V]
    U8                    field_75c;   // +0x75c [V] 1 after construction, set by vf_48
    U8                    field_75d;   // +0x75d [V] set: no rays
    U8                    field_75e;   // +0x75e [V]
    U8                    pad_75f;
};

// vtable 0x14ca4a8, 0x7d0 bytes (operator new size in 0x660120) [V].
class HugSolidGroundController : public HugGroundController
{
public:
    HugSolidGroundController(NdGameObject* pObject, StringId32 hugGroundInfoId);   // 0x660860 [N]
    virtual void vf_00(I64 delta, uintptr_t lo, uintptr_t hi);       // +0x00 0x660930
    virtual void vf_08();                                            // +0x08 0x660a10
    virtual bool HugGround(U64 a1, U64 a2);                          // +0x18 0x660ac0 [N]
    virtual U32  vf_20();                                            // +0x20 0x662970 field_7a4
    virtual U32  vf_28();                                            // +0x28 0x6623e0
    virtual void PopulateRayCastJobNoLock(I32* pRayIndex, Locator loc);   // +0x30 0x662430 [N]
    virtual Unk_Vec4 vf_38();                                        // +0x38 0x662980 field_7b0
    virtual Unk_Vec4 vf_40();                                        // +0x40 0x662990 field_7c0

    // Out-of-line copies of the 1- and 3-point cases that HugGround inlines (its switch on the
    // wheel count calls CalcVehicleUpVector_2 / _4 [N] for the other cases).  No callers; `this`
    // is not read; class membership [I].  pPoints: 0x30-byte records, position at +0x00 [V].
    struct Point { Unk_Vec4 m_pos; U8 pad_10[0x20]; };   // 0x30 bytes [V stride]; rest UNRESOLVED
    void sub_0661c20(Unk_Vec4* pUp, Unk_Vec4* pPos, const Point* pPoints, const Unk_Vec4* pDefaultUp);
    void sub_06620a0(Unk_Vec4* pUp, Unk_Vec4* pPos, const Point* pPoints, const Unk_Vec4* pDefaultUp,
                     U32 i0, U32 i1, U32 i2);

    Unk_Vec4 field_760;   // +0x760 [V] (0,1,0,0)
    Unk_Vec4 field_770;   // +0x770 [V] 0
    U32      field_780;   // +0x780 [V] 0
    U8       pad_784[0xc];
    Unk_Vec4 field_790;   // +0x790 [V] (0,1,0,0)
    U8       field_7a0;   // +0x7a0 [V] 0
    U8       pad_7a1[3];
    U32      field_7a4;   // +0x7a4 [V] 0; HugGround returns field_7a4 != 0
    U8       pad_7a8[8];
    Unk_Vec4 field_7b0;   // +0x7b0 [V] (0,1,0,0), written by HugGround
    Unk_Vec4 field_7c0;   // +0x7c0 [V] (0,1,0,0)
};

// Registry of the live controllers (g_1601020) [V].  The ray-cast job is shared by all of them.
class HugGroundManager
{
public:
    enum { kMaxGroundHuggers = 0x40 };   // [N] assert text, value [V 0x65e73b]
    HugGroundManager();                                   // 0x65e670 (inlined in the static initialiser)
    ~HugGroundManager();                                  // 0x65e660
    void AddGroundHugger(HugGroundController* pHGC);      // 0x65e6b0 [N]
    void RemoveGroundHugger(HugGroundController* pHGC);   // 0x65e7a0 [N]
    void sub_065e8d0(HugGroundController* pHGC, I64 delta, uintptr_t lo, uintptr_t hi);   // relocate one entry
    Unk_CastJob* sub_065e9b0();                           // &m_job
    void sub_065e9c0();                                   // SetUpCollCasts unless the frame delta is 0
    void SetUpCollCasts();                                // 0x65e9f0 [N]

    Unk_SpinLock         m_lock;                           // +0x000 [V]
    HugGroundController* m_huggers[kMaxGroundHuggers];     // +0x020 [V]
    I32                  m_numGroundHuggers;               // +0x220 [N]
    U8                   pad_224[0xc];
    U8                   m_job[0xd0];                      // +0x230 [V] cast job (ctor sub_0935bc0, dtor sub_0927c10)
};
extern HugGroundManager g_1601020;
extern U8 g_1601010;   // [V] set: HugSolidGroundController casts no rays (written by 0x66de00, debug [I])

HugGroundController* CreateHugGroundController(NdGameObject* pObject, StringId32 hugGroundInfoId);   // 0x660120 [N]

// ---------------------------------------------------------------------------
// rail-vehicle.cpp (TU 638).  Appended by o55-gveh-1.
// RailVehicle [N]: type record g_1600ee8 ("RailVehicle", parent "NdSimpleObject"), vtable
// 0x14c9d18 (212 slots: NdSimpleObject's 208 + 4), 0x860 bytes (factory 0x659f60).  Field names
// [N] from assert text: m_dcVehicleClassStructId, m_pDcVehicleClass, m_igcBindCount.
// ---------------------------------------------------------------------------
struct Unk_SpawnInfo_14ed1f0;   // unk/process.h

// DC rail-vehicle class record (LookupPointer(m_dcVehicleClassStructId)); only what is read [V].
struct Unk_DcRailVehicleClass
{
    U8         pad_00[0x14];
    StringId32 field_14;   // +0x14 [V 0x65a355] hug-ground info id (CreateHugGroundController)
    U8         pad_18[0xb0 - 0x18];
    float      field_b0;   // +0xb0 [V] lower bound of |speed| (rail-set-speed)
    float      field_b4;   // +0xb4 [V] upper bound of |speed|
};

class RailVehicle : public NdSimpleObject
{
public:
    RailVehicle();                                               // 0x65a0b0 (inlined in the factory)
    virtual ~RailVehicle();                                      // +0x000 D1 0x65a170, +0x008 D0 0x65a190
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x65b0a0 relocate
    virtual void vf_58();                                        // +0x058 0x65df20 go to Active
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x65a1c0 Init
    virtual void vf_70();                                        // +0x070 0x65e410 vf_58 again
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x65b780
    virtual void vf_a0();                                        // +0x0a0 0x65d4a0
    virtual void vf_128();                                       // +0x128 0x65dbf0
    virtual void vf_158();                                       // +0x158 0x65bd30 OnKillProcess [I]
    virtual void vf_340();                                       // +0x340 0x65ce30
    virtual void vf_348();                                       // +0x348 0x65d510
    virtual void vf_350();                                       // +0x350 0x65daf0
    virtual bool vf_458(U64 a1, U32 a2, float f1);               // +0x458 0x65be40
    virtual U32  vf_5d8(U64 a1);                                 // +0x5d8 0x65aff0
    // --- slots introduced by RailVehicle ---
    virtual bool vf_680();                                       // +0x680 0x65bf20 past the end of the spline [I]
    virtual bool vf_688();                                       // +0x688 0x65e420 flag bit 0
    virtual bool vf_690();                                       // +0x690 0x65e430 flag bit 1
    virtual void DebugDraw();                                    // +0x698 0x65dc00 [N]

    class Active;                                                // state "Active" (record g_1600f78) [N]

    static StringId32 sub_065a9b0(const Unk_SpawnInfo_14ed1f0* pInfo);   // vehicle class id property
    const Unk_DcRailVehicleClass* GetVehicleClass();             // 0x65aa00 [N]
    void sub_065b140(bool b);
    bool sub_065b160() const;
    void sub_065b170(bool b);
    bool sub_065b1a0() const;
    const Unk_CatmullRom* sub_065b1b0() const;
    void  sub_065b1c0(float speed);                              // rail-set-speed target [I]
    float sub_065b260();
    float sub_065b280();
    void  sub_065b2a0(float speed);                              // rail-set-speed immediate [I]
    void  sub_065b5d0(bool b);
    bool  sub_065b5f0() const;
    bool  sub_065b630() const;
    void  sub_065b640(bool b);
    bool  sub_065b670() const;
    void  OnIgcBind();                                           // 0x65b680 [N]
    void  OnIgcUnbind();                                         // 0x65b6f0 [N]
    U32   sub_065bd20();

    // NdSimpleObject ends at 0x410.
    U8                   pad_410[0x460 - 0x410];   // track and ground locators, previous position at +0x450
    StringId32           m_dcVehicleClassStructId; // +0x460 [N]
    U32                  pad_464;
    const Unk_DcRailVehicleClass* m_pDcVehicleClass;   // +0x468 [N]
    VehicleSplineTracker field_470;                // +0x470 [V] (0x330 bytes)
    HugGroundController* field_7a0;                // +0x7a0 [V] CreateHugGroundController in Init
    Unk_ScriptPointer    field_7a8;                // +0x7a8 [V] {0, -1, 0, 0} after construction
    U8                   pad_7c0[8];
    float                field_7c8;                // +0x7c8 [V] target speed (signed) [I]
    float                field_7cc;                // +0x7cc [V] speed [I]
    U32                  pad_7d0;
    U32                  field_7d4;                // +0x7d4 [V] 0 after construction
    U8                   pad_7d8[8];
    U32                  field_7e0;                // +0x7e0 [V] 0 after construction
    I32                  m_igcBindCount;           // +0x7e4 [N]
    float                field_7e8;                // +0x7e8 [V] g_15203b0 + 0.1 when the last IGC unbinds
    I32                  field_7ec;                // +0x7ec [V] -1 on IGC bind
    U32                  field_7f0;                // +0x7f0 [V] 0 when the last IGC unbinds
    U8                   pad_7f4[0x808 - 0x7f4];
    U32                  field_808;                // +0x808 [V] 0 after construction
    U8                   pad_80c[0x828 - 0x80c];
    void*                field_828;                // +0x828 [V] polymorphic object, relocated by vf_10
    U32                  field_830;                // +0x830 [V] 0 after construction
    U32                  field_834;                // +0x834 [V]
    U32                  field_838;                // +0x838 [V]
    U32                  pad_83c;
    union {
        U16 field_840;                             // +0x840 [V] flags
        struct {
            U16 m_bit0 : 1;   // vf_688
            U16 m_bit1 : 1;   // vf_690
            U16 m_bit2 : 1;
            U16 m_bit3 : 1;   // sub_065b140 / sub_065b160
            U16 m_bit4 : 1;
            U16 m_bit5 : 1;   // set when the last IGC unbinds
            U16 m_bit6 : 1;   // sub_065b170 / sub_065b1a0 (stored inverted)
            U16 m_bit7 : 1;   // sub_065b640 / sub_065b670 (stored inverted)
            U16 m_bit8 : 1;
            U16 m_bit9 : 1;   // set when the last IGC unbinds
            U16 m_bits10 : 6;
        };
    };
    U8                   pad_842[0x860 - 0x842];
};
class RailVehicle::Active : public NdSimpleObject::Active   // vtable 0x14ca400, 0x18 bytes
{
public:
    virtual ~Active();                                          // 0x65e440 / 0x65e450
    virtual void Enter();                                       // 0x65e470
    virtual void Exit();                                        // 0x65e490 empty
    virtual void Update();                                      // 0x65e4a0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x65def0 [N]
};
extern Unk_TypeRecord  g_1600ee8;   // type record "RailVehicle" [N]
extern Unk_StateRecord g_1600f78;   // RailVehicle "Active" [N]
extern U8    g_15203ac;   // [V] .data, 1: sub_065b5f0 ignores IGC binds
extern float g_15203b0;   // [V] .data, 0.5: added to 0.1 into field_7e8 by OnIgcUnbind
RailVehicle*       sub_065a030(Process* p);         // checked downcasts [I]
const RailVehicle* sub_065a070(const Process* p);

// Appended by o55-gply-18 for player/player-ride-horse.cpp (TU 493): horse.cpp (TU 648), as the rider controller calls them.  [V abi]  Roles [I].
class Character;
struct Locator;
// Locator of the horse's joint 0xb2b16599 (sret).  The callers pass a mode in edx (0 or the
// controller's +0x144); the body never reads it [V 0x667200].
Locator sub_0667200(Process* pHorse, I32 mode);                 // 0x667200
// Mounts / updates the rider on the horse with a mode (0 / 1 / 2).  Return value UNRESOLVED
// (unused by every caller in TU 493; declared void).
void    sub_0669710(Process* pHorse, Character* pRider, I32 mode);   // 0x669710

// TU 632 (tu_0632.cpp, o55-weap-1): flag behind the 'Horse Debugging Aids' [N] dev-menu item. [V 0x6573c4]
extern bool g_1600e80;
struct Unk_DMenu;
void sub_06573b0(Unk_DMenu* pMenu);   // 0x6573b0 append the item to pMenu (caller sub_00648c0)

// [V] Horse and controller entry points (TUs 641, 644, 647-652).
struct Unk_AnimDataSub28;
struct Unk_AnimStateLayerParams;
class Unk_AnimStateLayer;
struct Unk_EntityDbTable;
struct Unk_EntityDbValue;
struct Unk_NdGameObject;
class Unk_14c9ce8;
Unk_14c9ce8* sub_0659e90();
void* sub_0664d70();
void* sub_0666a80();
void sub_066b230(void*,Process*);
void sub_066b5a0(void*);
bool sub_066cde0(void*,Unk_Event*);
void sub_066d270(void*,I64,uintptr_t,uintptr_t);
void sub_066d4a0(void*);
void sub_066d550(void*);
Unk_Vec4 sub_066d5e0(void*,const Unk_Vec4*,const Unk_Vec4*);
void sub_066d660(Process*);
void sub_066e700(Process*);
float sub_0667b10(Process*);
Character* sub_06691a0(Process*,I32);
bool sub_0669ef0(Process*);
void* sub_066a0c0(Process*);
Unk_Vec4 sub_0669fe0(Process*);
void* sub_0669480(Process*);
extern U32 g_16017f0[6];

#endif // UNK_GAME_VEHICLE_H
