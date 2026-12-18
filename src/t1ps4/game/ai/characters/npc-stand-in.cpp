// t1ps4/src/game/ai/characters/npc-stand-in.cpp (TU 161, 0x12cde0..0x12df95, 22 functions;
// 22 reconstructed).  Reconstruction by o55-gai-13.  Path from the assert strings
// ('GetDrawControl()' in SetupAttachSystem, 'i == 0' in GetSimpleController).
//
// NpcStandIn (type record g_15784f0, vtable 0x1484a30, 0x700 bytes, parent Character): a
// character stand-in that only animates through one simple state-script animate controller
// (layer 0x7339d08c) and carries props.  Its Init (vf_60) requires a non-zero id from the
// spawner (error 0xcf60003) and a spawner (0xcf60006), builds a targetable with 15 spots on fixed
// attach points, then the prop control (error 0xcf10004 when it fails) with the prop set named by
// spawn key 0xe3db0e62.  Slot +0x928 (new in this class) returns the prop of type 4.
//
// Names with image evidence: NpcStandIn (type record, string-evidence), SetupAttachSystem and
// GetSimpleController (assert function names).  Everything else is a placeholder.
//
// Layout: Character ends at +0x5e4 (data size; Itanium tail padding), NpcStandIn's first member
// sits there.  unk/game-object.h declares that word as Character::pad_5e4; it is used here as the
// stand-in's id (see the report: the pad belongs to the derived class).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"     // Unk_TypeRecord
#include "unk/script.h"         // LookupPointer, sub_0bc4d50
#include "unk/bound-frame.h"    // Locator, BoundFrame
#include "unk/anim-layer.h"     // GetLocator
#include "unk/state-script.h"   // Unk_SsAnimateController, Unk_SsAnimateSimple, TryHandleEvent
#include "unk/game-object.h"    // Character, Unk_Targetable, FindAttachPoint

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define NPC_STAND_IN_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/characters/npc-stand-in.cpp"

// ---------------------------------------------------------------------------
// Prop control.  FILE-LOCAL OVERLAY of the gamelib prop control (nd-prop-control.cpp, TU 784,
// where the class is file-local too; t1ps4/game/prop-control.cpp keeps a similar overlay): only
// the members used here, same names and prototypes as the definitions.  UNRESOLVED: no shared
// header owns this class yet.
// ---------------------------------------------------------------------------
struct Unk_PropDef
{
    U8  pad_00[0x5c];
    U32 m_flags;   // +0x5c [V 0x12d441] bit 0: dropped by vf_158
};

class Unk_PropControl
{
public:
    virtual ~Unk_PropControl();   // D1 0x7a80d0

    void               sub_07a8100(const void* pSource);
    bool               Init(Process* pOwner, const Unk_SpawnInfo_14ed1f0* pInfo, I32 extraCapacity);
    void               sub_07a8670(intptr_t delta, uintptr_t lo, uintptr_t hi);
    void               sub_07a8840();
    void               sub_07a8c90();
    I32                sub_07a96d0(U32 type) const;
    Process*           sub_07a9990(I32 index) const;
    const Unk_PropDef* sub_07a9a80(I32 index) const;
    void               sub_07a9e30(I32 index);

    U8  pad_08[0x30];
    U32 m_size;        // +0x38 [N 'm_storedProps' size in TU 784]
    U8  pad_3c[0x1c];
};

// Game prop control of TU 219 (path-less; vtable 0x1495080, 0x60 bytes, constructor 0x1bddb0,
// also used at 0x969d0 / 0xefb20).  Name UNRESOLVED.  Only what this TU calls.
struct Unk_1495080;
void sub_01bdff0(Unk_1495080*,void*,I32,bool);
class Unk_PropControl1495080 : public Unk_PropControl
{
public:
    Unk_PropControl1495080();                                    // 0x1bddb0

    I32 field_58;   // +0x58 [V 0x1bddde] -1
    U32 pad_5c;
};

// ---------------------------------------------------------------------------
// NpcStandIn (file-local: no other TU touches the class).
// ---------------------------------------------------------------------------
class NpcStandIn : public Character
{
public:
    NpcStandIn() {}   // inlined into the factory
    virtual ~NpcStandIn();                                       // +0x000 D1 0x12d4a0, +0x008 D0 0x12d4f0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x12de10
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x12ce40
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x12d360
    virtual void vf_158();                                       // +0x158 0x12d3f0
    virtual U64  vf_258(U64 a1, U64 a2);                         // +0x258 0x12dd70 (Locator sret, see body)
    virtual U32  vf_260();                                       // +0x260 0x12de70
    virtual void vf_378(U64); // SetupAttachSystem, 0x12d580
    virtual void vf_340();                                       // +0x340 0x12d3c0
    virtual U32  vf_5e0(U64 a1, U64 a2);                         // +0x5e0 0x12d320
    virtual U64  vf_660(U64 a1);                                 // +0x660 0x12de80 (Unk_Vec4 sret, see body)
    // --- slot introduced by NpcStandIn ---
    virtual NdGameObject* vf_928();                              // +0x928 0x12d540 (return type [I])

    void sub_012cf70(Unk_Targetable* pTargetable);

    // +0x5e4: Character::pad_5e4 holds the stand-in's id (vf_60 / vf_260) [V].
    U8                     pad_5e8[8];
    Unk_SsAnimateSimple    m_animSimple;   // +0x5f0 [V] ctor 0x7709f0, layer 0x7339d08c
    Unk_PropControl1495080 m_props;        // +0x6a0 [V] ctor 0x1bddb0
};

static_assert(offsetof(NpcStandIn, m_animSimple) == 0x5f0, "NpcStandIn layout");
static_assert(offsetof(NpcStandIn, m_props) == 0x6a0, "NpcStandIn layout");
static_assert(sizeof(NpcStandIn) == 0x700, "NpcStandIn size");

// Controller view of the stand-in's single animate layer (vtable 0x1485370, built on the stack by
// vf_78).  Name UNRESOLVED.
class Unk_StandInAnimCtrl : public Unk_SsAnimateController
{
public:
    virtual void      vf_00();
    virtual void      vf_08();
    virtual Process*  GetOwner();
    virtual void      GetIndices(Unk_SsAnimateIndices* pOut);
    virtual SsAnimate* GetAnimate(I32 index);
    virtual Unk_SsAnimateSimple* GetSimple(I32 index);

    NpcStandIn* m_pObject;   // +0x08 [V]
};

Unk_TypeRecord g_15784f0;   // type record "NpcStandIn"

// Spawn-info slot +0x20: U32 getter (key, default).  Same helper as item-pickup.cpp.
static inline U32 Unk_InfoGetU32(Unk_ProcessSpawnInfo* p, StringId32 key, const U32* pDef)
{
    typedef U32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const U32*);
    return ((Fn)(*(void***)p)[4])(p, key, pDef);
}

// File-local: the default of the set lookup sits in an 8-byte slot [V rbp-0x30 at 0x12cec7].
// The placement of a class object: INFERRED a 4-byte wrapper; UNRESOLVED: the original type.
struct Unk_StandInSetDefault
{
    U32 m_value;
};

// @func 0x0012cde0 sym=_ZL18NpcStandIn_FactoryPvS_
// Name: DB 'NpcStandIn::$TypeFactory' [string-evidence: type record].
static void* NpcStandIn_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(NpcStandIn));
    return new (b) NpcStandIn;
}

// @func 0x0012ce40
// Init: id from the spawner (0xcf60003 when none), Character's Init, targetable with 15 spots,
// then the props of the set named by spawn key 0xe3db0e62 and the animate controller.
I32 NpcStandIn::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    Unk_SpawnInfo_14ed1f0* pSpawn = (Unk_SpawnInfo_14ed1f0*)pInfo;
    pad_5e4 = pSpawn->sub_0a6ecf0();
    if (pad_5e4 == 0)
        return 0xcf60003;

    I32 rc = Character::vf_60(pInfo);
    if (rc > 0)
        return rc;

    Unk_Targetable* pTargetable = new Unk_Targetable(this);
    sub_07e27a0(this, pTargetable);
    sub_012cf70(pTargetable);

    if (pSpawn->field_58 == NULL)
        return 0xcf60006;

    Unk_StandInSetDefault def;
    def.m_value = 0;
    StringId32 setId = Unk_InfoGetU32(pInfo, 0xe3db0e62, &def.m_value);
    const void* pSet = sub_0bc4d50(setId, ((const U32*)LookupPointer(0x5bfca00e))[1], NULL);
    if (!m_props.Init(this, pSpawn, pSet != NULL))
        return 0xcf10004;
    m_props.sub_07a8840();
    sub_01bdff0((Unk_1495080*)&m_props, (void*)pSet, -1, false);
    m_animSimple.sub_0770a60(this, 0x7339d08c, false);
    return rc;
}

// @func 0x0012cf70
// The 15 target spots, each on a fixed attach point.
void NpcStandIn::sub_012cf70(Unk_Targetable* pTargetable)
{
    Unk_TargetSpot s0;
    s0.m_attachIdx = FindAttachPoint(this, 0x4f62cd9d);
    pTargetable->AddSpot(0, s0);
    Unk_TargetSpot s1;
    s1.m_attachIdx = FindAttachPoint(this, 0x9c4fb3b0);
    pTargetable->AddSpot(1, s1);
    Unk_TargetSpot s7;
    s7.m_attachIdx = FindAttachPoint(this, 0xc41df4de);
    pTargetable->AddSpot(7, s7);
    Unk_TargetSpot s2;
    s2.m_attachIdx = FindAttachPoint(this, 0x1ec37151);
    pTargetable->AddSpot(2, s2);
    Unk_TargetSpot s14;
    s14.m_attachIdx = FindAttachPoint(this, 0x8e1d5eef);
    pTargetable->AddSpot(14, s14);
    Unk_TargetSpot s8;
    s8.m_attachIdx = FindAttachPoint(this, 0x879756d8);
    pTargetable->AddSpot(8, s8);
    Unk_TargetSpot s9;
    s9.m_attachIdx = FindAttachPoint(this, 0x3411880a);
    pTargetable->AddSpot(9, s9);
    Unk_TargetSpot s3;
    s3.m_attachIdx = FindAttachPoint(this, 0xf23d57ff);
    pTargetable->AddSpot(3, s3);
    Unk_TargetSpot s4;
    s4.m_attachIdx = FindAttachPoint(this, 0xc7ccd918);
    pTargetable->AddSpot(4, s4);
    Unk_TargetSpot s5;
    s5.m_attachIdx = FindAttachPoint(this, 0xce0d66d3);
    pTargetable->AddSpot(5, s5);
    Unk_TargetSpot s6;
    s6.m_attachIdx = FindAttachPoint(this, 0xbed82340);
    pTargetable->AddSpot(6, s6);
    Unk_TargetSpot s10;
    s10.m_attachIdx = FindAttachPoint(this, 0x56b68bd7);
    pTargetable->AddSpot(10, s10);
    Unk_TargetSpot s11;
    s11.m_attachIdx = FindAttachPoint(this, 0x63470530);
    pTargetable->AddSpot(11, s11);
    Unk_TargetSpot s12;
    s12.m_attachIdx = FindAttachPoint(this, 0xf336091c);
    pTargetable->AddSpot(12, s12);
    Unk_TargetSpot s13;
    s13.m_attachIdx = FindAttachPoint(this, 0xc6c787fb);
    pTargetable->AddSpot(13, s13);
}

// @func 0x0012d320
U32 NpcStandIn::vf_5e0(U64 a1, U64 a2)
{
    m_props.sub_07a8100((const void*)a2);
    return Character::vf_5e0(a1, a2);
}

// @func 0x0012d360
// Events: script animate events through the controller view, then Character's handler.
void NpcStandIn::vf_78(Unk_Event* pEvent)
{
    Unk_StandInAnimCtrl ctrl;
    ctrl.m_pObject = this;
    if (!TryHandleEvent(pEvent, &ctrl))
        Character::vf_78(pEvent);
}

// @func 0x0012d3b0
void Unk_StandInAnimCtrl::vf_00()
{
}

// @func 0x0012d3c0
// Per-frame: Character's update, then the animate controller.
void NpcStandIn::vf_340()
{
    Character::vf_340();
    m_animSimple.sub_0772640(this);
}

// @func 0x0012d3f0
// Drop (detach) every prop whose definition has flag bit 0, last to first, then Character's.
void NpcStandIn::vf_158()
{
    for (I32 i = m_props.m_size - 1; i >= 0; i--) {
        const Unk_PropDef* pDef = m_props.sub_07a9a80(i);
        if (!pDef)
            continue;
        Process* pProp = m_props.sub_07a9990(i);
        if (!pProp || !(pDef->m_flags & 1))
            continue;
        Unk_Vec4 a = _mm_setzero_ps();
        Unk_Vec4 b = _mm_setzero_ps();
        ((NdAttachableObject*)pProp)->sub_07d6dc0(&a, &b, false, false, 0.0f);
        m_props.sub_07a9e30(i);
    }
    Character::vf_158();
}

// @func 0x0012d4a0 sym=_ZN10NpcStandInD1Ev
// @func 0x0012d4f0 sym=_ZN10NpcStandInD0Ev
NpcStandIn::~NpcStandIn()
{
    m_props.sub_07a8c90();
}

// @func 0x0012d540
// The prop of type 4, or NULL.  INFERRED: game-object return type; with the cast the call stays out
// of tail position as in the original (a Process* return compiles to a tail call).
NdGameObject* NpcStandIn::vf_928()
{
    I32 index = m_props.sub_07a96d0(4);
    NdGameObject* pProp = NULL;
    if (index >= 0)
        pProp = (NdGameObject*)m_props.sub_07a9990(index);
    return pProp;
}

// @func 0x0012dd70
// Locator of a named point, returned through the hidden pointer: the frozen base signature
// (U64 vf_258(U64, U64)) puts the result buffer in `this`, the object in a1 and the id in a2
// (same convention as NdGameObject::vf_258 in nd-game-object.cpp).  Three ids map to attach
// points; anything else is the object's world locator.
U64 NpcStandIn::vf_258(U64 a1, U64 a2)
{
    NpcStandIn* self = (NpcStandIn*)a1;
    void* pAttach;
    StringId32 point;
    switch ((StringId32)a2) {
    case 0x0fb430ff:
        pAttach = sub_07e3df0(self);
        point = 0x1ec37151;
        break;
    case 0xb7483642:
        pAttach = sub_07e3df0(self);
        point = 0xf1a6ec92;
        break;
    case 0x3664cf97:
        pAttach = sub_07e3df0(self);
        point = 0x4f62cd9d;
        break;
    default:
        new ((void*)this) Locator(self->m_boundFrame.GetLocatorWs());
        return (U64)this;
    }
    new ((void*)this) Locator(GetLocator(pAttach, FindAttachPoint(self, point)));
    return (U64)this;
}

// @func 0x0012de10
// Relocation: the animate controller and the prop control, then Character's.
void NpcStandIn::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    m_animSimple.sub_0770ae0();
    m_props.sub_07a8670(delta, lo, hi);
    Character::vf_10(delta, lo, hi);
}

// @func 0x0012de70
U32 NpcStandIn::vf_260()
{
    return pad_5e4;
}

// @func 0x0012de80
// Returns a zero Unk_Vec4 through the hidden pointer; the frozen base signature (pure
// U64 vf_660(U64) in Character) puts that buffer in `this`.  Same body as 0x49500.
U64 NpcStandIn::vf_660(U64 a1)
{
    (void)a1;
    *(Unk_Vec4*)this = _mm_setzero_ps();
    return (U64)this;
}

// @func 0x0012de90
// INFERRED: deleting form of the empty destructor slot (emitted as a thunk to operator delete).
void Unk_StandInAnimCtrl::vf_08()
{
    operator delete(this);
}

// @func 0x0012dea0
Process* Unk_StandInAnimCtrl::GetOwner()
{
    return m_pObject;
}

// @func 0x0012deb0
// One full-body layer only: every index range is empty.
void Unk_StandInAnimCtrl::GetIndices(Unk_SsAnimateIndices* pOut)
{
    pOut->m_fullBody = 0;
    pOut->m_layer2First = 0;
    pOut->m_layer2Last = 0;
    pOut->m_layer1First = 0;
    pOut->m_layer1Last = 0;
}

// @func 0x0012dec0
SsAnimate* Unk_StandInAnimCtrl::GetAnimate(I32 index)
{
    (void)index;
    return NULL;
}

// @func 0x0012ded0
// Name: GetSimpleController [string-evidence: own assert function name]; the virtual slot is
// declared as GetSimple by unk/state-script.h.
Unk_SsAnimateSimple* Unk_StandInAnimCtrl::GetSimple(I32 i)
{
    RECON_ASSERT(i == 0, "i == 0", NPC_STAND_IN_FILE, "GetSimpleController", 0x61);
    return &m_pObject->m_animSimple;
}

// @func 0x0012df20 sym=_GLOBAL__sub_I_npc_stand_in.cpp
// Static initialiser: type "NpcStandIn" (parent "Character", 0x10000).
static void RegisterTypes()
{
    StringId32 id = StringToStringId("NpcStandIn", true);
    sub_0beb8e0(&g_15784f0, (void*)"NpcStandIn", id, NpcStandIn_Factory, 0x10000,
                StringToStringId("Character", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15784f0, g_1520448);
}
static struct Unk_Init161 { Unk_Init161() { RegisterTypes(); } } s_init161;


void* sub_07e05f0(Process*);
I32 sub_07e00e0(Process*,U32);

// @func 0x0012d580
void NpcStandIn::vf_378(U64)
{
    using Vec=__m128;
    RECON_ASSERT(sub_07e0050(this),"GetDrawControl()",NPC_STAND_IN_FILE,"SetupAttachSystem",0xd4);
    sub_0a04e30((Unk_AttachSystem*)sub_07e05f0(this),28);
    auto add=[&](U32 key,U32 joint){
        Unk_AttachPointSpec point(key,joint?sub_07e00e0(this,joint):0);
        sub_0a05200((Unk_AttachSystem*)sub_07e05f0(this),&point);
    };
    auto offset=[&](U32 key,U32 joint,Vec pos,Vec rotation){
        Locator loc;
        loc.m_pos.m=pos;
        loc.m_rot.m=rotation;
        Unk_AttachPointSpec point(key,sub_07e00e0(this,joint),loc);
        sub_0a05200((Unk_AttachSystem*)sub_07e05f0(this),&point);
    };
    Vec identity=_mm_setr_ps(0,0,0,1);
    Vec raised=_mm_setr_ps(0,0,0.07f,0);
    auto tilt=[](float angle){
        Vec q=_mm_setr_ps(__builtin_sinf(angle),0,0,__builtin_cosf(angle));
        return q/_mm_sqrt_ps(_mm_set1_ps(q[0]*q[0]+q[3]*q[3]));
    };
    add(0x19d64d2a,0);
    offset(0x9c4fb3b0,0x12249e7c,raised,identity);
    offset(0xc41df4de,0x1f67b8a5,raised,identity);
    add(0x4f62cd9d,0xb5afab6e);
    add(0x5994133b,0xabe8fb6b);
    offset(0x8e1d5eef,0xaf29e6dc,_mm_setzero_ps(),tilt(0.91629786f));
    add(0x1ec37151,0x5c11c590);
    add(0x879756d8,0x756e4e81);
    add(0x3411880a,0x43cd3726);
    add(0xf23d57ff,0x56f87b24);
    add(0xc7ccd918,0x64819adf);
    add(0xf336091c,0x57f325c7);
    add(0xc6c787fb,0x658ac43c);
    add(0x7141cb0e,0x0d9c305d);
    add(0xc2c715dc,0x6051b77f);
    add(0xce0d66d3,0x9ac23022);
    add(0xbed82340,0xaf33bec5);
    add(0x56b68bd7,0xf273a70c);
    add(0x63470530,0xc00a46f7);
    add(0x61a48e01,0x05fc3888);
    add(0xe446a2ce,0xa7479ec2);
    add(0xb1cfbb99,0x12249e7c);
    add(0x9d7786d1,0x12249e7c);
    add(0xcc286738,0x1f67b8a5);
    add(0xad047a,0xaf29e6dc);
    offset(0xf1a6ec92,0x12249e7c,raised,tilt(0.78539816f));
}
