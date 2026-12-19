// t1ps4/src/game/interactable/door.cpp (TU 366, 0x2e95d0..0x2ec197, 62 functions).
// Reconstruction by o55-gply-24 and gp2.  Path from the assert strings
// ('newState >= kLockStateUnlocked && newState < kLockStateMax' in ChangeLockState, 'pSelf' in the
// interact-control functions).
//
// Door (type record g_158bc70, vtable 0x14a4140, 0x440 bytes, parent OpenableObject; declarations
// in unk/game-interactable.h): an openable object with a lock state (1..5, see the header), kept
// per spawner in the serial save data together with the open flag; states Closed / Opening /
// Open derive from OpenableObject's.  Events 0x73135843 / 0x410ec875 and 0x9ec2a616 call
// vf_698(false / true); 0x3289e945 and 0x8e88fd69 set lock state 3 / 1.  The door's anim plays on
// the simple layer 0x7339d08c while the process is in state 0x9141528d.
//
// Names with image evidence: Door, Closed, Opening, Open (type / state records), ChangeLockState
// (assert function name), kLockStateUnlocked / kLockStateMax (assert text).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/nd-interactable.h"
#include "unk/game-interactable.h"  // OpenableObject, Door
#include "unk/game-ai.h"            // sub_049c950
#include "unk/anim-layer.h"         // simple layer / instance
#include "unk/nav.h"                // sub_08991d0
#include "unk/state-script.h"       // g_1642b90, sub_0777390
#include "unk/save.h"               // g_16107e8, sub_06d0ec0, sub_06d1020
#include "unk/gamelib-script.h"     // sub_07e00e0

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define DOOR_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/door.cpp"

Unk_TypeRecord  g_158bc70;   // type record "Door"
Unk_StateRecord g_158bd00;   // Door "Closed", priority 6
Unk_StateRecord g_158bd20;   // Door "Opening", priority 6
Unk_StateRecord g_158bd40;   // Door "Open", priority 6

// The player's +0x11c0 object (inventory [I]): slots +0xa8 / +0xc0 take an item id [V 0x2e9810,
// 0x2eb8be, 0x2eb8d6].  The player class is not declared here.
typedef I32 (*Unk_DoorItemQueryFn)(void* pThis, StringId32 itemId);
static inline I32 Unk_PlayerItemQuery(Process* pPlayer, U32 slot, StringId32 itemId)
{
    void* pInv = *(void**)((U8*)pPlayer + 0x11c0);
    return (*(Unk_DoorItemQueryFn*)(*(U8**)pInv + slot))(pInv, itemId);
}

// Lock states 2..5 (a switch in the original: the result is a branch, not a setcc) [V 0x2ea1b1].
// INFERRED helper.
static inline bool Unk_IsLockedState(I32 state)
{
    switch (state) {
    case 2:
    case 3:
    case 4:
    case 5:
        return true;
    default:
        return false;
    }
}

static inline bool Unk_IsDoor(const Process* p)
{
    return Unk_TypeRecordIsA(p->field_38, &g_158bc70);
}

// @func 0x002e95d0 sym=_ZL12Door_FactoryPvS_
// Name: DB 'Door::$TypeFactory' [string-evidence: type record].
static void* Door_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(Door));
    return new (b) Door;
}

// @func 0x002e9650
Door* sub_02e9650(Process* p)
{
    if (p && Unk_IsDoor(p))
        return (Door*)p;
    return NULL;
}

// @func 0x002e9690
const Door* sub_02e9690(const Process* p)
{
    if (p && Unk_IsDoor(p))
        return (const Door*)p;
    return NULL;
}

// @func 0x002e96d0
Door::Door()
{
    field_420 = 0.0f;
    field_41c = 0.0f;
    m_lockState = 0;
    field_42f = 0;
}

// @func 0x002e9760 sym=_ZN4DoorD0Ev

// @func 0x002e9740 sym=_ZN4DoorD1Ev
// The original stores OpenableObject's vtable (0x14a0930) and tail-calls NdDrawableObject's
// destructor: every destructor between them is inline and empty [V].
Door::~Door()
{
}

// @func 0x002e9790
// No callers (the same selection is inlined into 0x2eab90 and 0x2eb310).
const char* sub_02e9790(Process* pPlayer, I32 state, U32 kind, bool b)
{
    if ((U8)kind == 1 && !b)
        return "locked";
    switch (state) {
    case 1:
        return "unlocked";
    case 2:
        return "locked";
    case 3:
        return "obstructed";
    case 4:
        return "booted";
    case 5: {
        Process* p = sub_049c950(pPlayer);
        if (!p)
            return "locked";
        return Unk_PlayerItemQuery(p, 0xa8, 0xf46242eb) > 0 ? "unlocked" : "locked";
    }
    default:
        return "unknown";
    }
}

// @func 0x002e9e40
I32 Door::vf_68(Unk_ProcessSpawnInfo* pInfo)
{
    const I32 result = OpenableObject::vf_68(pInfo);
    vf_698((field_418 & 2) != 0);
    return result;
}

// @func 0x002ea050
// UNRESOLVED role: no callers or table references.  vf_608 with the composite body.
void Door::sub_02ea050()
{
    if (field_210)
        vf_608((U64)field_210);
}

// @func 0x002ea070
void Door::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0x410ec875:
    case 0x73135843:
        vf_698(false);
        return;
    case 0x9ec2a616:
        vf_698(true);
        return;
    case 0x3289e945:
        ChangeLockState(3);
        return;
    case 0x8e88fd69:
        ChangeLockState(1);
        return;
    default:
        OpenableObject::vf_78(pEvent);
        return;
    }
}

// @func 0x002ea120
// The flag passed to OpenableObject::vf_6a0 is computed from the OLD state (2..5) [V 0x2ea1a7].
void Door::ChangeLockState(I32 newState)
{
    RECON_ASSERTF(newState >= kLockStateUnlocked && newState < kLockStateMax,
                  "newState >= kLockStateUnlocked && newState < kLockStateMax", DOOR_FILE,
                  "ChangeLockState", 0x161, "Attempted to set invalid door lock state '%d'", newState);
    const I32 oldState = m_lockState;
    if (oldState == newState)
        return;
    m_lockState = newState;
    // Q14: one call per branch; the original's result is a branch, not a setcc [V 0x2ea1b1].
    if (Unk_IsLockedState(oldState))
        OpenableObject::vf_6a0(true);
    else
        OpenableObject::vf_6a0(false);
}

// @func 0x002ea1e0
void Door::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    OpenableObject::vf_10(delta, lo, hi);
}

// @func 0x002ea1f0
// Restore the 6-byte record (m_lockState, field_438, field_439) saved for the spawner;
// field_439 becomes the flags.
void Door::vf_1f8()
{
    EntitySpawner* pSpawner = (EntitySpawner*)vf_138();
    if (!pSpawner)
        return;
    uint32_t size = 0;
    const uint8_t* pData = sub_06d0ec0(&g_16107e8, pSpawner, &size);
    if (pData && size == 6) {
        // memmove: both loads precede both stores, as in the original.
        __builtin_memmove(&m_lockState, pData, 6);
        field_418 = field_439;
    }
}

// @func 0x002ea260
void Door::vf_200()
{
    if (!field_418)
        return;
    EntitySpawner* pSpawner = (EntitySpawner*)vf_138();
    if (!pSpawner)
        return;
    field_439 = field_418;
    sub_06d1020(&g_16107e8, pSpawner, (const uint8_t*)&m_lockState, 6);
}

// @func 0x002ea5f0
void Door::vf_6a0(bool b)
{
    if (b && vf_6a8())
        return;
    ChangeLockState(b + 1);
    OpenableObject::vf_6a0(b);
}

// @func 0x002ea670
// States 2..5 are locked, 1 is not; otherwise flag 0x1.
bool Door::vf_6a8()
{
    switch (m_lockState) {
    case 1:
        return false;
    case 2:
    case 3:
    case 4:
    case 5:
        return true;
    default:
        return field_418 & 1;
    }
}

// @func 0x002eada0
bool Door::sub_02eada0()
{
    return sub_0a7f180(this, 0x23c53e6);
}

// @func 0x002eadb0
// In state 0x9141528d: move the instance of simple layer 0x7339d08c to frame (as a phase of its
// clip) and set its bit 2.
void Door::sub_02eadb0(float frame)
{
    if (!sub_0a7f180(this, 0x9141528d))
        return;
    Unk_AnimSimpleLayer* pLayer = sub_09f9d20(sub_07dcc00(this), 0x7339d08c);
    if (!pLayer)
        return;
    Unk_AnimSimpleInstance* pInst = sub_09b5ef0(pLayer);
    if (!pInst)
        return;
    const float phase = sub_09dc530(sub_09e0300(pInst), frame);
    pInst->m_f2 = 1;
    sub_09e01f0(pInst, phase, false);
}

// @func 0x002eae30
void Door::sub_02eae30()
{
    if (!sub_0a7f180(this, 0x9141528d))
        return;
    Unk_AnimSimpleLayer* pLayer = sub_09f9d20(sub_07dcc00(this), 0x7339d08c);
    if (!pLayer)
        return;
    Unk_AnimSimpleInstance* pInst = sub_09b5ef0(pLayer);
    if (!pInst)
        return;
    pInst->m_f2 = 0;
}

// @func 0x002eae80
// In state 0x9141528d: play anim 0x41c84248 on simple layer 0x7339d08c (default parameters),
// then vf_248 and go to Closed.
void Door::sub_02eae80()
{
    if (!sub_0a7f180(this, 0x9141528d))
        return;
    Unk_AnimSimpleLayer* pLayer = sub_09f9d20(sub_07dcc00(this), 0x7339d08c);
    if (pLayer) {
        Unk_AnimSimplePlayParams params;
        sub_09e1050(pLayer, 0x41c84248, &params);
    }
    vf_248();
    vf_680();
}

// @func 0x002eaf50
// 0 without joint 0x34ab49e7; else 1 when the joint lies on the +x side of the door's locator
// (x of the offset rotated into the locator's space > 0), 2 otherwise.
I32 Door::sub_02eaf50()
{
    const I32 index = sub_07e00e0(this, 0x34ab49e7);
    I32 result = 0;
    if (index >= 0) {
        void* pJoints = sub_07dcab0(this);
        if (pJoints) {
            const Unk_Vec4* pJointPos =
                sub_09f6a80((const Unk_AnimDataSub28*)((U8*)pJoints + 0x28), (uint32_t)index);
            const Locator loc = m_boundFrame.GetLocatorWs();
            const __m128 local = UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(pJointPos->m, loc.m_pos.m));
            result = _mm_cvtss_f32(local) > 0.0f ? 1 : 2;
        }
    }
    return result;
}

// @func 0x002eb030
bool Door::sub_02eb030()
{
    return field_42d;   // returned as a byte [V mov al]
}

// @func 0x002eb890
I32 sub_02eb890(const void* pUnused, Door* pDoor, Process* pPlayer)
{
    (void)pUnused;
    if (!pDoor->field_42e)
        return 1;
    if (!pPlayer)
        return 0;
    const I32 a = Unk_PlayerItemQuery(pPlayer, 0xa8, 0x2ce414c0);
    return a >= Unk_PlayerItemQuery(pPlayer, 0xc0, 0x2ce414c0);
}

// @func 0x002eb8f0
void Door::vf_6c8()
{
    const bool locked = vf_6a8();
    vf_248();
    if (locked)
        vf_680();
    else
        vf_690();
}

// @func 0x002eb940
Unk_ProcessStateObj* Door::Closed::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Closed* s = new Closed;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002eb970
void Door::vf_680()
{
    sub_0a802a0(this, &g_158bd00);
}

// @func 0x002ebc10
Unk_ProcessStateObj* Door::Opening::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Opening* s = new Opening;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002ebc40
void Door::vf_688()
{
    sub_0a802a0(this, &g_158bd20);
}

// @func 0x002ebc50
Unk_ProcessStateObj* Door::Open::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Open* s = new Open;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002ebc80
void Door::vf_690()
{
    sub_0a802a0(this, &g_158bd40);
}

// @func 0x002ebca0 sym=_ZN23Unk_DoorInteractControlD0Ev

// @func 0x002ebc90 sym=_ZN23Unk_DoorInteractControlD1Ev
Unk_DoorInteractControl::~Unk_DoorInteractControl()
{
}

// Inline virtuals emitted here [V]:
// @func 0x002ebcc0 sym=_ZN4Door6vf_540Ev
// @func 0x002ebcd0 sym=_ZN4Door6vf_588Ev
// @func 0x002ebce0 sym=_ZN4Door6vf_668Ev
// @func 0x002ebcf0 sym=_ZN4Door6vf_6d0Ev

// @func 0x002ebd40 sym=_ZN4Door6ClosedD0Ev

// @func 0x002ebd30 sym=_ZN4Door6ClosedD1Ev
Door::Closed::~Closed()
{
}

// @func 0x002ebd60
void Door::Closed::Enter()
{
    Door* pSelf = (Door*)m_pOwner;
    if (sub_07e64f0(pSelf))
        sub_07dc5c0(pSelf, true);
    pSelf->sub_02bdf00(true);
    pSelf->field_41c = 0.0f;
    *(U8*)&pSelf->field_400 = 0;
    OpenableObject::Closed::Enter();
}

// @func 0x002ebdc0
// Block the nav poly under the door when it has none yet; mark +0x400 once it has one.
void Door::Closed::Update()
{
    OpenableObject::Closed::Update();
    Door* pSelf = (Door*)m_pOwner;
    const NavPolyHandle* pPoly = (const NavPolyHandle*)&pSelf->field_270;
    if (!sub_08991d0(pPoly))
        sub_07dc5c0(pSelf, true);
    if (sub_08991d0(pPoly))
        *(U8*)&pSelf->field_400 = 1;
}

// @func 0x002ebe20 sym=_ZN4Door7OpeningD0Ev

// @func 0x002ebe10 sym=_ZN4Door7OpeningD1Ev
Door::Opening::~Opening()
{
}

// @func 0x002ebe40
void Door::Opening::Enter()
{
    Door* pSelf = (Door*)m_pOwner;
    if (!pSelf->vf_6a8())
        sub_07dc5c0(pSelf, false);
    OpenableObject::Opening::Enter();
}

// Broadcast 0x55c77d0d {user id} to the state scripts [V 0x2ebf0e, 0x2ebfdb].  INFERRED helper.
static inline void Unk_DoorBroadcast(Door* pSelf)
{
    Unk_BoxedValue p0, p1, p2, p3;
    const U32 id = pSelf->field_a8;
    p0.m_type = 3;
    p1.m_type = 0; p2.m_type = 0; p3.m_type = 0;   // Q14: tags stored before the values, as in the original
    p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
    *(U32*)&p0.m_value = id;   // only the low dword is written [V]
    sub_0777390(&g_1642b90, 0x55c77d0d, &p0, &p1, &p2, &p3);
}

// @func 0x002ebe80
// While field_433 is set: once the door anim's frame reaches field_428 (field_42c set) or
// field_424 (clear), clear it and broadcast.
void Door::Opening::Update()
{
    Door* pSelf = (Door*)m_pOwner;
    if (pSelf->field_433) {
        void* pAnim = sub_07dcc00(pSelf);
        if (pAnim) {
            Unk_AnimSimpleLayer* pLayer = sub_09f9d20(pAnim, 0x7339d08c);
            if (pLayer) {
                Unk_AnimSimpleInstance* pInst = sub_09b5ef0(pLayer);
                if (pInst) {
                    const float frame = sub_09d0690(pInst);
                    if ((pSelf->field_42c && (I32)frame >= pSelf->field_428) ||
                        (!pSelf->field_42c && (I32)frame >= pSelf->field_424)) {
                        pSelf->field_433 = 0;
                        Unk_DoorBroadcast(pSelf);
                    }
                }
            }
        }
    }
    OpenableObject::Opening::Update();
}

// @func 0x002ebfa0 sym=_ZN4Door4OpenD0Ev

// @func 0x002ebf90 sym=_ZN4Door4OpenD1Ev
Door::Open::~Open()
{
}

// @func 0x002ebfc0
void Door::Open::Enter()
{
    Door* pSelf = (Door*)m_pOwner;
    if (pSelf->field_433) {
        pSelf->field_433 = 0;
        Unk_DoorBroadcast(pSelf);
    }
    if (pSelf->field_260)
        *(U32*)((U8*)pSelf->field_260 + 0x18) = 0;   // UNRESOLVED: type of field_260 (+0x18 dword)
    sub_07dc5c0(pSelf, false);
    *(U8*)&pSelf->field_400 = 1;
    OpenableObject::Open::Enter();
}

// @func 0x002ec080 sym=_GLOBAL__sub_I_door.cpp
// Static initialiser: type "Door" (parent OpenableObject, 0x10000), states Closed / Opening /
// Open (priority 6).
static void RegisterTypes()
{
    static const char kName[] = "Door";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_158bc70, (void*)kName, id, Door_Factory, 0x10000,
                StringToStringId("OpenableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_158bc70, g_1520448);
    sub_001b9a0(&g_158bd00, kName, "Closed", Door::Closed::StateFactory,
                StringToStringId("Closed", true), 6);
    sub_001b9a0(&g_158bd20, kName, "Opening", Door::Opening::StateFactory,
                StringToStringId("Opening", true), 6);
    sub_001b9a0(&g_158bd40, kName, "Open", Door::Open::StateFactory,
                StringToStringId("Open", true), 6);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init366 { Unk_Init366() { RegisterTypes(); } } s_init366;
}  // namespace

#include "unk/interaction-math.h"
#include "unk/script.h"
using namespace Unk_Interaction;
void* sub_0bc4cb0(U32,bool);

// @func 0x002e9830
I32 Door::vf_60(Unk_ProcessSpawnInfo* info)
{
    I32 rc=OpenableObject::vf_60(info);
    if (rc>0) return rc;
    vf_248();
    field_420=-2;
    field_42e=0;
    auto flag=[&](U32 key){bool def=false;return slot<bool>(info,8,key,&def);};
    if (!m_lockState) {
        field_438=0;
        m_lockState=1+(at<U8>(this,0x418)&1);
        if (flag(0xfa1e7b44)) at<U8>(this,0x418)|=2;
        else if (flag(0x7bf9298f)) m_lockState=3;
        else if (flag(0xeec26089) || flag(0x22f3fd93)) {
            m_lockState=4;
            field_438=1;
            OpenableObject::vf_6a0(true);
        } else if (flag(0x3172101f)) {
            m_lockState=5;
            OpenableObject::vf_6a0(true);
        }
    }
    field_42d=flag(0xae2000db);
    field_42f=flag(0x5015df32);
    field_430=flag(0xbfeed5a3);
    field_431=flag(0x56dcf5ad);
    pad_432=flag(0x43d4f018);
    at<U8>(this,0x400)=0;
    sub_02e9c90();
    if (auto* map=(Unk_DcMap*)sub_0bc4cb0(0x1b405df2,false)) {
        auto* draw=sub_07e0050(this);
        U32 count=at<U32>(draw,0x20);
        for (U32 i=0;i<count;++i) {
            void* entry=ptr(ptr(draw,0x18),0x10+i*0x210);
            auto key=StringToStringId(at<const char*>(entry),true);
            if (auto value=sub_0bc4820(map,key)) slot<void>(ptr(this,0x160),0x18,value);
        }
    }
    I32 def=-1;
    field_424=field_428=slot<I32>(info,0x10,0x3051d554,&def);
    field_433=field_424!=-1;
    if (field_433) field_428=slot<I32>(info,0x10,0x7d8c04e8,&def);
    field_42c=0;
    return 0;
}

// @func 0x002e9c90
void Door::sub_02e9c90()
{
    I32 index=sub_07e00e0(this,0x34ab49e7);
    if (index<0) return;
    auto* anim=sub_07dcc00(this);
    if (!anim) return;
    auto* cache=(const Unk_AnimDataSub28*)sub_09f8930(anim);
    if (!cache) return;
    auto* joint=sub_09f6a80(cache,(U32)index);
    auto sat=[](float f){return !(f<=1) ? 1.f : f>=0 ? f : 0.f;};
    float d=sat(dot(axisZ(joint[1].m),axisZ(world(this).m_rot.m)));
    field_41c=sat((.999f-d*d)*1.002f);
}

// @func 0x002e9e80
void Door::vf_350()
{
    NdSimpleObject::vf_350();
    U64 collision=at<U64>(this,0x210);
    if (collision) vf_608(collision);
    sub_02e9c90();
}

// @func 0x002ea2c0
bool Door::vf_698(bool open)
{
    auto* anim=sub_07dcc00(this);
    if (!anim) return false;
    auto* layer=sub_09f9d20(anim,0x7339d08c);
    if (!layer) return false;
    Unk_AnimSimplePlayParams params;
    if (open) params.m_04=1;
    if (!sub_09e1050(layer,open ? 0xbcecf1f1 : 0x41c84248,&params)) return false;
    vf_248();
    if (open) vf_690();
    else vf_680();
    sub_02e9c90();
    return true;
}

#include <stdio.h>
#include "unk/level.h"
extern U8 g_15ff120[];

// @func 0x002ea690
void Door::vf_600(U64 arg,U64 arg2,U64 arg3)
{
    auto& loc=at<Locator>((void*)arg);
    V q=loc.m_rot.m;
    V twist=_mm_blend_ps(q,zero(),5);
    V fallback=sub_0c6e230(axisY(q),up(),true).m;
    V norm=UnkV_Dot3(twist,twist)+UnkV_Splat3(twist*twist);
    Locator upright(loc.m_pos.m,UnkV_NormalizeOr(twist,norm,fallback));
    NdGameObject::vf_600((U64)&upright,arg2,arg3);
}

// @func 0x002ea7e0
bool Door::sub_02ea7e0(Process* who,U32 name,float phase)
{
    auto* layer=sub_09f9d20(sub_07dcc00(this),0x7339d08c);
    if (!layer) return false;
    Unk_AnimSimplePlayParams params;
    params.m_04=phase;
    if (!sub_09e1050(layer,name,&params)) return false;
    if ((field_438 && !field_42e) || m_lockState==5) field_42e=1;
    else {
        vf_6a0(false);
        sub_02bdf00(false);
        vf_688();
    }
    if (auto* inst=sub_09b5ef0(layer)) at<U8>(inst,0x98)&=~4;
    vf_248();
    if (auto* player=sub_049c950(who)) field_42c=slot<U8>(player,0x668);
    return true;
}

// @func 0x002ea950
U32 Unk_DoorInteractControl::vf_68(const void* a,const void* b,const void* c,U32* out)
{
    auto* door=sub_02e9650((Process*)a);
    RECON_ASSERT(door,"pSelf",DOOR_FILE,"GetEntryLocation",417);
    if (sub_02becd0((Process*)a)) return Unk_OpenableInteractControl::vf_68(a,b,c,out);
    if (out) *out=0;
    auto* frame=(BoundFrame*)c;
    *frame=door->m_boundFrame;
    if (!slot<bool>(this,0x70,door,b,frame)) return 1;
    auto* player=sub_049c950((Process*)b);
    if (!player) return 1;
    Unk_Vec4 pos=world(player).m_pos;
    U32 key=sub_02eab90(door,(Character*)b,pos);
    auto* anim=sub_07dcc00(player);
    auto* entry=slot<U32*>(ptr(player,0x11d0),0x88,player,key);
    if (!entry) return 1;
    U32 id=sub_09f9960(anim,*entry).m_animId;
    auto ref=door->sub_02be0a0(door->sub_02bd640(pos));
    Locator loc(zero(),identity()),ws=ref.GetLocatorWs();
    bool ok=sub_09dcbd0(anim,id,&ws,&loc,false,0);
    if (out) *out=id;
    if (ok) frame->SetLocatorWs(loc);
    return 1;
}

// @func 0x002eab90
U32 sub_02eab90(Door* self,Character* who,const Unk_Vec4& pos)
{
    I32 i=sub_07e00e0(self,0x34ab49e7);
    if (i<0) return 0;
    auto* data=(U8*)sub_07dcab0(self);
    if (!data) return 0;
    auto* joint=sub_09f6a80((const Unk_AnimDataSub28*)(data+0x28),(U32)i);
    auto frame=world(self);
    float side=x(rotate(conjugate(frame.m_rot.m),joint->m-frame.m_pos.m));
    bool push=self->sub_02bd640(pos);
    const char* state=sub_02e9790(who,self->m_lockState,self->field_438,self->field_42e);
    char name[256];
    sprintf(name,"%s-%s-%s",side>0 ? "default-r" : "default-l",push ? "push" : "pull",state);
    return StringToStringId(name,true);
}

// @func 0x002eb040
void sub_02eb040(const void* prefixes,void* out)
{
    const char* directions[]={"pull","push"};
    const char* actions[]={"close","open"};
    const char* actors[]={"object","user"};
    const char* states[]={"locked","unlocked","obstructed","booted"};
    for (U32 i=0;i<at<U32>(prefixes);++i)
        for (auto* dir:directions)
            for (auto* action:actions)
                for (auto* actor:actors)
                    for (auto* state:states) {
                        char name[128];
                        sprintf(name,"door-%s-%s-%s-%s-%s",at<const char**>(prefixes,8)[i],actor,action,dir,state);
                        U32 key=StringToStringId(name,true);
                        U32& n=at<U32>(out);
                        U32 cap=at<U32>(out,4);
                        RECON_ASSERTF(n<cap,"m_size < m_allocSize","../../shared/src\\corelib/containers/list-array.h",
                                      "PushBack",196,"ListArray: m_size(%u) met or exceeded m_allocSize(%u)",n,cap);
                        at<U32*>(out,8)[n++]=key;
                    }
}

// @func 0x002eb310
U32 Door::vf_6c0(I32 side,Process* who,bool object)
{
    auto* spawner=slot<void*>(this,0x138);
    if (!who || !spawner) return 0;
    const char* def=nullptr;
    auto* value=sub_079ea80(at<Unk_EntityDbTable*>(spawner,0x68),0x4366da5e);
    auto* prefix=sub_079ebd0(value,&def);
    if (!*prefix) return 0;
    const char* state=sub_02e9790(who,m_lockState,field_438,field_42e);
    char name[128];
    sprintf(name,"door-%s-%s-%s-%s-%s",prefix,object ? "object" : "user",
            sub_0a7f180(this,0x023c53e6) ? "close" : "open",side ? "push" : "pull",state);
    U32 key=StringToStringId(name,true);
    auto* anim=sub_07dcc00(who);
    return anim ? sub_09f9960(anim,key).m_animId : key;
}

// @func 0x002eb510
void Unk_DoorInteractControl::EndInteraction(Process* obj)
{
    auto* door=sub_02e9650(obj);
    RECON_ASSERT(door,"pSelf",DOOR_FILE,"EndInteraction",636);
    if (sub_0a7f180(door,0x9141528d)) {
        auto* anim=sub_07dcc00(door);
        if (anim) {
            if (auto* layer=sub_09f9d20(anim,0x7339d08c)) {
                Unk_AnimSimplePlayParams params;
                sub_09e1050(layer,0x41c84248,&params);
            }
        }
        door->vf_248();
        door->vf_680();
    }
    Unk_OpenableInteractControl::EndInteraction(obj);
}

// @func 0x002eb660
I32 Unk_DoorInteractControl::vf_08(const void* obj,Unk_ProcessHandleRec* rec,U32 id)
{
    auto* door=sub_02e9650((Process*)obj);
    RECON_ASSERT(door,"pSelf",DOOR_FILE,"DetermineAvailability",658);
    if (sub_02becd0((Process*)obj)) return Unk_OpenableInteractControl::vf_08(obj,rec,id);
    auto* who=Unk_ProcessFromHandle(rec,id);
    if (!who || !sub_07ae640()) return -1;
    auto* player=sub_049c950(who);
    Unk_OpenableRegion region;
    region.sub_02bc980(door);
    if (!region.sub_02bcd00(who)) return -1;
    switch (door->m_lockState) {
    case 1:
    case 3: return 1;
    case 2: return at<U8>(&g_1644ad0,0x12) ? -1 : 1;
    case 4: return sub_02eb890(this,door,player);
    case 5:
        if (player && Unk_PlayerItemQuery(player,0xa8,0xf46242eb)>0) return 1;
        return door->field_42e^1;
    default: return -1;
    }
}

// @func 0x002eb980
void Unk_DoorInteractControl::vf_28(Process* obj,Process* who,bool a,bool b)
{
    auto* door=sub_02e9650(obj);
    RECON_ASSERT(door,"pSelf",DOOR_FILE,"RequestInteract",842);
    if (!sub_02becd0(obj) && door->field_42f) {
        if (door->m_lockState==1) return;
        if (door->m_lockState==4 || door->m_lockState==5) {
            auto* p=sub_049c950(who);
            if (p && door->m_lockState==5 && Unk_PlayerItemQuery(p,0xa8,0xf46242eb)>0) return;
            if (p && door->m_lockState==4) {
                I32 held=Unk_PlayerItemQuery(p,0xa8,0x2ce414c0);
                if (held>=Unk_PlayerItemQuery(p,0xc0,0x2ce414c0)) return;
            }
        }
    }
    Unk_OpenableInteractControl::vf_28(obj,who,a,b);
}

// @func 0x002ebae0
void Unk_DoorInteractControl::vf_60(const void* obj,const void* who,bool a,bool b)
{
    auto* door=sub_02e9650((Process*)obj);
    RECON_ASSERT(door,"pSelf",DOOR_FILE,"DrawInteractHudIcon",886);
    auto* p=(Process*)who;
    if (!sub_02becd0((Process*)obj) && door->m_lockState==4 && door->field_42e && !b &&
        vf_08(door,p ? p->m_pHandle : nullptr,p ? p->field_8c : 0)==1) {
        slot<void>(g_15ff120,0x38,0x7b737bb3,1.f);
        return;
    }
    Unk_OpenableInteractControl::vf_60(obj,who,a,b);
}
