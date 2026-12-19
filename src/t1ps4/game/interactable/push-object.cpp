// t1ps4/src/game/interactable/push-object.cpp (TU 363, 0x2d9ea0..0x2e03c5, 67 functions).
// Reconstruction by o55-gint-4 (partial: the small accessors, the Active state and two interact
// control slots).  Path from the assert strings ('pSelf' in the interact control's +0x38 slot).
//
// PushObject (type record g_158bae8 "PushObject", parent NdSimpleObject, vtable 0x14a3ab0,
// 0xd20 bytes; unk/game-interactable.h): an object the player pushes or pulls.  Its settings
// record is LookupPointer(+0x5a8) (Unk_PushObjectDef) and further DC records are looked up by
// +0x5ac..+0x5b8.  Its interact control is embedded at +0x4c8 (vtable 0x14a3118).  The vtable
// itself is emitted with push-object-physics-driven.cpp (TU 365).
//
// gp2 reconstructed the remaining 32 functions from TU 363, including the factory,
// interaction and contact logic, update, animation transforms, and TAP and magnet helpers.
//
// Names with image evidence: PushObject, PushObject::Active (type / state records).  Everything
// else stays sub_ / vf_.
#include <stddef.h>
#include <stdint.h>

#include "unk/static-init.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"         // Unk_TypeRecord
#include "unk/script.h"             // LookupPointer
#include "unk/bound-frame.h"
#include "unk/game-object.h"
#include "unk/gamelib-script.h"     // sub_07dcc00, sub_07e00e0, sub_09f6a80
#include "unk/anim-layer.h"         // sub_09f88d0
#include "unk/nd-interactable.h"
#include "unk/game-interactable.h"  // PushObject
#include "unk/game-ai.h"            // sub_0649970
#include "unk/ndphys.h"             // sub_090b000, sub_0909b90, Unk_FloatCtrl
#include "unk/game-net.h"           // Unk_NetIsNetGame, g_15deb40
#include "unk/simd-vec.h"           // UnkV_Dot3
#include "unk/assert.h"

#define PUSH_OBJECT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/push-object.cpp"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;

Unk_TypeRecord  g_158bae8;   // type record "PushObject" (registered by 0x2e0310)
Unk_StateRecord g_158bb78;   // PushObject "Active", priority 6 (registered by 0x2e0310)

// @func 0x002da010
PushObject* sub_02da010(Process* p)
{
    PushObject* pResult = NULL;
    if (p != NULL && Unk_TypeRecordIsA(p->field_38, &g_158bae8))
        pResult = (PushObject*)p;
    return pResult;
}

// @func 0x002da050
const PushObject* sub_02da050(const Process* p)
{
    const PushObject* pResult = NULL;
    if (p != NULL && Unk_TypeRecordIsA(p->field_38, &g_158bae8))
        pResult = (const PushObject*)p;
    return pResult;
}

// @func 0x002da720
const Unk_PushObjectDef* PushObject::sub_02da720() const
{
    return (const Unk_PushObjectDef*)LookupPointer(field_5a8);
}

// @func 0x002da730
// a: +0xd08 = 2.0; otherwise +0xd08 = -1.0 and the low byte of NdSimpleObject +0x400 cleared
// (a byte store [V 0x2da74e]).  Roles UNRESOLVED.
void PushObject::sub_02da730(bool a)
{
    if (a) {
        field_d08 = 2.0f;
    } else {
        *(U8*)&field_400 = 0;
        field_d08 = -1.0f;
    }
}

// @func 0x002dad40
// The object has a joint cache and the joint jointId.
bool PushObject::sub_02dad40(StringId32 jointId)
{
    if (!sub_09f88d0(sub_07dcc00(this)))
        return false;
    return sub_07e00e0(this, jointId) >= 0;
}

// @func 0x002dad80
// Locator of joint jointId.  The result is left unwritten when there is no joint cache or no
// such joint (as compiled [V 0x2dadaa, 0x2dadb9]).
Locator PushObject::sub_02dad80(StringId32 jointId)
{
    Locator loc;
    void* pJoints = sub_09f88d0(sub_07dcc00(this));
    if (pJoints) {
        const I32 index = sub_07e00e0(this, jointId);
        if (index >= 0)
            loc = *sub_09f6a80(pJoints, index);
    }
    return loc;
}

// @func 0x002dadf0
// Relocate: the interact control (a virtual call), then the +0x6e8 object (sub_08f3fe0 relocates a
// float controller, so +0x6e8 is one [I]) and the pointer itself.
void PushObject::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    m_interactCtrl.vf_18(delta, lo, hi);
    // Q14: Reload the controller after relocation and compare its byte address with the bounds.
    auto* controller=(Unk_FloatCtrl*)field_6e8;
    char* q = (char*)controller;
    if (controller) {
        sub_08f3fe0(controller, delta, lo, hi);
        q = (char*)field_6e8;
    }
    if (q >= (char*)lo && q && q < (char*)hi)
        field_6e8 = q + delta;
    NdSimpleObject::vf_10(delta, lo, hi);
}

// @func 0x002dc890
Unk_Vec4 PushObject::sub_02dc890()
{
    const Locator loc = m_boundFrame.GetLocatorWs();
    return Unk_Vec4(_mm_sub_ps(loc.m_pos.m, field_420.m));
}

// @func 0x002dced0
// Base slot, then (when the +0x2c8 object exists) sub_07fe830 with the previous position +0x5c0
// and the current world position, which becomes the new +0x5c0.  Roles UNRESOLVED.
void PushObject::vf_340()
{
    NdSimpleObject::vf_340();
    void* p = sub_07e29c0(this);
    if (p) {
        Locator loc = m_boundFrame.GetLocatorWs();
        Unk_Vec4 pos = loc.m_pos;
        sub_07fe830(p, &field_5c0, &pos, this, 0, 0.0f, 0.01f);
        field_5c0 = pos;
    }
}

// @func 0x002dcf50
// In network games the object is removed from the net interactable manager (no kill).
void PushObject::vf_158()
{
    sub_02e9220();
    sub_02e15b0();
    if (Unk_NetIsNetGame())
        g_15deb40.RemoveNetInteractable(field_a8, false);
    NdSimpleObject::vf_158();
    sub_02d6180();
}

// @func 0x002ddbc0
Unk_ProcessStateObj* PushObject::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002ddbf0
void PushObject::vf_58()
{
    sub_0a802a0(this, &g_158bb78);
}

// @func 0x002ddc00
Locator PushObject::vf_618()
{
    Locator loc = m_boundFrame.GetLocatorWs();
    if (RigidBody* pBody = sub_02e1220(false))
        loc = sub_090b000(pBody);
    return loc;
}

// @func 0x002de130
// a1: the world locator to move to (copied into +0x530; +0x550 = 3).  Roles UNRESOLVED.
void PushObject::vf_510(U64 a1)
{
    field_550 = 3;
    field_530 = *(const Locator*)a1;
    sub_02e16d0();
    sub_07cdd90(field_530);
    sub_02da730(false);
    vf_248();
}

// @func 0x002de1a0
// a1: a locator (copied into +0x560); the current world locator goes to +0x580.  Roles UNRESOLVED.
void PushObject::vf_518(U64 a1, float f1, float f2)
{
    field_5a0 = f2;
    field_5a4 = f1;
    field_560 = *(const Locator*)a1;
    field_580 = m_boundFrame.GetLocatorWs();
    sub_02da730(false);
    vf_248();
}

// @func 0x002de230
// Both vectors longer than 0.1 (squared xyz length > 0.01): pass them to the root body.  The
// body is fetched twice (as compiled).
void PushObject::vf_520(U64 a1, U64 a2)
{
    const Unk_Vec4* pA = (const Unk_Vec4*)a1;
    const Unk_Vec4* pB = (const Unk_Vec4*)a2;
    // Q14: Dot3P reproduces the original's add operand order.
    if (_mm_cvtss_f32(UnkV_Dot3P(pA->m, pA->m)) > 0.01f &&
        _mm_cvtss_f32(UnkV_Dot3P(pB->m, pB->m)) > 0.01f && sub_02e1220(false))
        sub_0909b90(sub_02e1220(false), pA, pB);
}

// @func 0x002de2d0
U32 PushObject::vf_460()
{
    return 0xe78389b9;
}

// @func 0x002de2e0
// Callers: DoLinearCollisionCheck (0x517520).
void PushObject::sub_02de2e0(U32* pA, U32* pB)
{
    const Unk_PushObjectDef* pDef = (const Unk_PushObjectDef*)LookupPointer(field_5a8);
    *pA = pDef->field_a4;
    *pB = pDef->field_a8;
}

// @func 0x002de310
// Callers: DoRotationCollisionCheck (0x517630).
void PushObject::sub_02de310(U32* pA, U32* pB)
{
    const Unk_PushObjectDef* pDef = (const Unk_PushObjectDef*)LookupPointer(field_5a8);
    *pA = pDef->field_ac;
    *pB = pDef->field_b0;
}

// @func 0x002de340
float PushObject::sub_02de340()
{
    return ((const Unk_PushObjectDef*)LookupPointer(field_5a8))->field_a0;
}

// @func 0x002de360
// +0x67c when sub_0649970() (difficulty [I], game-ai.h) is 3 or 4 (called twice), else +0x678.
U32 PushObject::sub_02de360()
{
    if (sub_0649970() == 3 || sub_0649970() == 4)
        return field_67c;
    return field_678;
}

// @func 0x002de3a0
// No callers or table references in the image.  conj(+0x430) * (world rotation).
Unk_Vec4 PushObject::sub_02de3a0()
{
    const Locator loc = m_boundFrame.GetLocatorWs();
    return Unk_Vec4(UnkQ_Mul(UnkQ_Conj(field_430.m), loc.m_rot.m));
}

// @func 0x002de450
const void* PushObject::sub_02de450()
{
    return LookupPointer(field_5ac);
}

// @func 0x002de460
// Record of at least three floats: sub_02e4510 reads [1] and [2] as a range [V 0x2e451e].
const float* PushObject::sub_02de460()
{
    return (const float*)LookupPointer(field_5b0);
}

// @func 0x002de470
const Unk_365Property* PushObject::sub_02de470()
{
    if (!field_5b4)
        return NULL;
    return (const Unk_365Property*)LookupPointer(field_5b4);
}

// @func 0x002de490
const Unk_PushObjectRec5b8* PushObject::sub_02de490()
{
    if (!field_5b8)
        return NULL;
    return (const Unk_PushObjectRec5b8*)LookupPointer(field_5b8);
}

// @func 0x002de4b0
I32 PushObject::sub_02de4b0()
{
    const Unk_PushObjectDef* pDef = (const Unk_PushObjectDef*)LookupPointer(field_5a8);
    if (!pDef)
        return -1;
    return pDef->field_b8;
}

// @func 0x002df500
bool PushObject::sub_02df500()
{
    const Unk_PushObjectDef* pDef = (const Unk_PushObjectDef*)LookupPointer(field_5a8);
    if (!pDef)
        return false;
    const I32* pCount = pDef->field_c0;
    if (!pCount)
        return false;
    return *pCount > 0;
}

// @func 0x002df830
void Unk_PushInteractControl::vf_20(Process* pObj)
{
    vf_00(pObj);
}

// @func 0x002df9e0
// Base radii, then m_a = -1.5 (alt) or -1.0 and m_b = 1.5.
void Unk_PushInteractControl::vf_50(Unk_InteractRadii* pOut, const void* a, const void* b, bool alt)
{
    NdInteractControl::vf_50(pOut, a, b, alt);
    pOut->m_a = alt ? -1.5f : -1.0f;
    pOut->m_b = 1.5f;
}

// @func 0x002dfe50
// Name: OnNetInteract [string-evidence: assert function name].  Remove (kill) the object from the
// net interactable manager.  a, b are not read.
void Unk_PushInteractControl::vf_38(Process* pObj, U32 a, float b)
{
    PushObject* pSelf = sub_02da010(pObj);
    RECON_ASSERT(pSelf, "pSelf", PUSH_OBJECT_FILE, "OnNetInteract", 0x76f);
    g_15deb40.RemoveNetInteractable(pSelf->field_a8, true);
}

// Out of line to retain D1 with the new factory and first virtual.
// @func 0x002dfee0 sym=_ZN23Unk_PushInteractControlD0Ev
// @func 0x002dfed0 sym=_ZN23Unk_PushInteractControlD1Ev
// Unk_PushInteractControl::~Unk_PushInteractControl is inline in unk/game-interactable.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.

// @func 0x002dff10 sym=_ZN10PushObject6ActiveD0Ev

// @func 0x002dff00 sym=_ZN10PushObject6ActiveD1Ev
PushObject::Active::~Active()
{
}

#include "unk/interaction-math.h"
#include "unk/region.h"
#include "unk/state-script.h"
using namespace Unk_Interaction;
inline void* operator new(size_t,void* p) noexcept {return p;}
extern "C" float atan2f(float,float);

// @func 0x002d9ea0
static void* PushFactory(void*,void* storage)
{
    if (!storage) storage=operator new(0xd20);
    auto* p=new(storage) PushObject;
    at<U32>(p,0x3f8)=8;
    new((U8*)p+0x410) Unk_PushContact;
    new((U8*)p+0x440) BoundFrame;
    at<Unk_ProcessHandle>(p,0x4b0)={};
    at<Unk_ProcessHandle>(p,0x680)={};
    at<U32>(p,0x6b8)=at<U32>(p,0x6bc)=0;
    at<Unk_ProcessHandle>(p,0x728)={};
    sub_0808290(&at<Unk_LevelHandle>(p,0x738),nullptr);
    at<U32>(p,0x790)=0;
    at<U8>(p,0x7a0)=0;
    sub_0936f00((Unk_CastJob*)p->m_job7b0);
    at<V>(p,0x880)=zero();
    at<U8>(p,0x9f0)=0;
    sub_0936f00((Unk_CastJob*)p->m_jobA00);
    at<V>(p,0xad0)=zero();
    at<U32>(p,0xd04)=0;
    at<I32>(p,0xd0c)=at<I32>(p,0xd10)=-1;
    at<U32>(p,0xd14)=0;
    return p;
}

// @func 0x002dc8d0
float PushObject::sub_02dc8d0()
{
    V delta=sub_02de3a0().m;
    float angle=2*atan2f(x(UnkV_SafeSqrt(UnkV_Dot3(delta,delta))),x(UnkV_Splat3(delta)));
    return y(unit(delta))>0 ? angle : -angle;
}

namespace {
void clearProbes(PushObject* p)
{
    for (int base=0x7a0;base<=0x9f0;base+=0x250) {
        at<U8>(p,base)=0;
        for (int i=0xe0;i<0x1b0;i+=16) at<V>(p,base+i)=zero();
        at<U32>(p,base+0x1b0)=0;
        for (int i=0x1c0;i<0x240;i+=16) at<V>(p,base+i)=zero();
        at<float>(p,base+0x240)=-1;
    }
}
}

// @func 0x002dca30
void PushObject::sub_02dca30()
{
    if (m_flags&0x40000) {
        m_flags&=~0x40000;
        clearProbes(this);
    }
}

// @func 0x002dcb40
bool PushObject::IsPlatformAligned(const Unk_Vec4* direction,float threshold)
{
    if (field_6fc-3<2) return false;
    RECON_ASSERT(threshold>=0 && threshold<.5f,"threshold >= 0.f && threshold < 0.5f",
                 PUSH_OBJECT_FILE,"IsPlatformAligned",0x5a2);
    // Q14: Dot3P reproduces the original's add operand order.
    float d=fabsf(x(UnkV_Dot3P(axisZ(world(this).m_rot.m),direction->m)));
    return d>1-threshold || d<threshold;
}

// @func 0x002dcc90
void PushObject::sub_02dcc90(float a,float b,float c)
{
    if (m_flags&0x40000) return;
    m_flags|=0x40000;
    clearProbes(this);
    at<float>(this,0xc40)=a;
    at<float>(this,0xc44)=b;
    at<float>(this,0xc48)=c;
}

// @func 0x002dcdc0
void* PushObject::sub_02dcdc0()
{
    if (!(at<U8>(this,0x145)&0x20)) return nullptr;
    auto* list=ptr(this,0x278);
    if (!list) return nullptr;
    for (U32 i=0;i<64;i++) {
        auto* p=resolve(list,0x18+16*i);
        if (p && Unk_TypeRecordIsA(p->field_38,(Unk_TypeRecord*)g_156feb0)) return p;
    }
    return nullptr;
}

// @func 0x002dcfa0
Locator PushObject::sub_02dcfa0(U32 id)
{
    auto base=world(this);
    auto joint=sub_02dad80(id);
    auto inv=conjugate(base.m_rot.m);
    return Locator(rotate(inv,joint.m_pos.m-base.m_pos.m),product(inv,joint.m_rot.m));
}

static Unk_StaticWord g_158bae0(0);
// @func 0x002e0310 sym=_GLOBAL__sub_I_push_object.cpp
static struct Unk_Init363 {
    Unk_Init363() {
        static const char name[]="PushObject";
        U32 id=StringToStringId(name,true);
        sub_0beb8e0(&g_158bae8,(void*)name,id,PushFactory,0x10000,StringToStringId("NdSimpleObject",true));
        __cxa_atexit((void (*)(void*))sub_0bebaa0,&g_158bae8,g_1520448);
        sub_001b9a0(&g_158bb78,name,"Active",PushObject::Active::StateFactory,StringToStringId("Active",true),6);
    }
} s_init363;

namespace {
ProcessSnapshot* pushSnapshot(Process* p,bool player)
{
    auto* snapshot=at<ProcessSnapshot*>(p,0x80);
    if (!snapshot || !sub_0a73a90(snapshot)) return nullptr;
    auto* type=player ? sub_04d6c80() : sub_07dc960();
    U64 bit=at<U32>(type,20);
    snapshot=at<ProcessSnapshot*>(p,0x80);
    const U64* bits=&at<U64>(ptr(snapshot,8),32);
    return bits[bit>>6]&(1ull<<(bit&63)) ? snapshot : nullptr;
}
inline Unk_Vec4 snapshotPos(ProcessSnapshot* snap) { return at<BoundFrame>(snap,0x60).GetLocatorWs().m_pos; }
}

// @func 0x002da760
bool PushObject::sub_02da760(Unk_ProcessHandleRec* rec,U32 id)
{
    auto* who=rec && id ? rec->m_pProcess : nullptr;
    if (!who || who->field_8c!=id || (m_flags&2) || field_4a8) return false;
    auto* snap=pushSnapshot(who,true);
    if (at<U8>(snap,0x19c)) return false;
    auto& held=at<Unk_ProcessHandle>(snap,0x188);
    if (at<U8>(snap,0x19b) && valid(&held,0) && held.m_pRec==m_pHandle && held.m_id==field_8c)
        return false;
    BoundFrame frame=at<BoundFrame>(snap,0x60);
    V center=world(this).m_pos.m;
    V dir=unit(frame.GetLocatorWs().m_pos.m-center);
    bool floating=m_flags&0x200;
    V horizontal=unit(flat(dir));
    for (I32 i=0;i<at<I32>(this,0x650);++i) {
        U32 joint=at<U32>(this,0x5d0+4*i);
        if (!sub_02dad40(joint)) continue;
        auto loc=sub_02dad80(joint);
        if (fabsf(y(loc.m_pos.m)-y(frame.GetLocatorWs().m_pos.m))>(floating ? 1.5f : 1.f)) continue;
        V radial=unit(loc.m_pos.m-center);
        if (floating) {
            if (at<U8>(snap,0x19a) && !at<U8>(snap,0x199) && !at<U8>(snap,0x198) &&
                dot(unit(flat(radial)),horizontal)>.8f) return true;
        } else if (dot(radial,dir)>.8f && dot(axisY(loc.m_rot.m),horizontal)<.3f) return true;
    }
    return false;
}

// @func 0x002de950
Locator PushObject::vf_1f0(Unk_ProcessHandleRec* rec,U32 id)
{
    if (!sub_02da760(rec,id)) return sub_02e12a0();
    auto* p=rec && id ? rec->m_pProcess : nullptr;
    auto* snap=p && p->field_8c==id ? pushSnapshot(p,false) : nullptr;
    auto frame=sub_02db0f0(snapshotPos(snap));
    return frame.GetLocatorWs();
}

// @func 0x002dece0
U32 PushObject::vf_530(U64 id,U64 region,float a,float b,float c)
{
    at<U32>(this,0x6f8)=U32(id);
    m_flags|=0x1000;
    at<Unk_RegionHandle>(this,0x728).sub_08082d0(I32(region));
    sub_02dcc90(a,b,c);
    return m_flags; // base slot declared U32, eax retains the flags
}

// @func 0x002dee50
void PushObject::sub_02dee50()
{
    auto* p=resolve(this,0x680);
    auto* source=p ? sub_07dbfd0(p) : nullptr;
    if (field_4a8!=1 || !source || !(m_flags&8)) return;
    auto& delay=at<float>(this,0xc50);
    if ((delay-=GetProcessDeltaTime())<0) {
        delay=1;
        auto pos=world(this).m_pos;
        sub_01d0bb0(0xe78389b9,&pos,source,0,1);
    }
}

// @func 0x002df530
bool PushObject::sub_02df530(Process* user)
{
    auto* def=sub_02da720();
    auto ref=sub_02db0f0(world(user).m_pos).GetLocatorWs();
    auto* list=ptr(def,0xc0);
    for (U32 i=0;i<at<U32>(list);++i) {
        auto* entry=(U8*)ptr(list,8)+24*i;
        V offset=at<V>(ptr(entry,0));
        float distance=at<float>(entry,8);
        float radius=at<float>(entry,12);
        Unk_Vec4 start=ref.m_pos.m+rotate(ref.m_rot.m,offset);
        V end;
        if (at<U8>(entry,16)) end=ref.m_pos.m+rotate(ref.m_rot.m,offset+forward()*splat(distance));
        else end=world(user).m_pos.m+_mm_setr_ps(0,radius+distance,0,radius+distance);
        alignas(16) U8 result[0x60]={},filter[0x30]={};
        at<float>(result,0x28)=-1;
        at<U64>(filter)=0x10001a;
        at<void*>(filter,16)=m_pHandle;
        at<U32>(filter,24)=field_8c;
        sub_0923d00("",0,"");
        Unk_Vec4 dir=end-start.m;
        if (_SimpleProbe(&start,&dir,result,filter,radius,false,0,0)>=0) return true;
    }
    return false;
}

// @func 0x002df840
I32 Unk_PushInteractControl::vf_08(const void* obj,Unk_ProcessHandleRec* rec,U32 id)
{
    auto* self=sub_02da010((Process*)obj);
    RECON_ASSERT(self,"pSelf",PUSH_OBJECT_FILE,"DetermineAvailability",0x70b);
    auto* user=Unk_ProcessFromHandle(rec,id);
    if (!sub_07ae640() || (self->m_flags&0x10000) || self->vf_3f0()) return -1;
    if (!self->sub_02da760(user ? user->m_pHandle : nullptr,user ? user->field_8c : 0)) return -1;
    if (self->m_flags&2) return 0;
    auto* def=self->sub_02da720();
    auto* list=def ? ptr(def,0xc0) : nullptr;
    // Q14: Match the branch order at the return.
    if (list && at<I32>(list)>0 && self->sub_02df530(user)) return -1;
    return 1;
}

// @func 0x002dfa20
void Unk_PushInteractControl::vf_60(const void* obj,const void* user,bool,bool alt)
{
    auto* self=sub_02da010((Process*)obj);
    auto* p=(Process*)user;
    RECON_ASSERT(self,"pSelf",PUSH_OBJECT_FILE,"DrawInteractHudIcon",0x747);
    RECON_ASSERT(p,"pUser",PUSH_OBJECT_FILE,"DrawInteractHudIcon",0x748);
    if (!(self->m_flags&2))
        vf_b8(self,p,alt,vf_08(self,p ? p->m_pHandle : nullptr,p ? p->field_8c : 0),false);
}

namespace {

// The event goes to the object as passed in (null tested [V 0x2dfc22]), not to the checked downcast.
inline void sendPushLocation(PushObject* self,Process* obj,Process* user)
{
    auto loc=world(self);
    Unk_ProcessHandleRec* objRec=obj ? obj->m_pHandle : nullptr;
    const U32 objId=obj ? obj->field_8c : 0;
    Unk_ProcessHandleRec* userRec=user ? user->m_pHandle : nullptr;
    const U32 userId=user ? user->field_8c : 0;
    Unk_BoxedValue arg,a1,a2,a3,ret;
    arg.m_type=12;
    sub_0becb40(&at<void*>(&arg),&loc);
    a1.m_type=0;
    a1.m_value=0;
    a2.m_type=0;
    a2.m_value=0;
    a3.m_type=0;
    a3.m_value=0;
    sub_0a71ca0(&ret,objRec,objId,0x4825a9f1,userRec,userId,&arg,&a1,&a2,&a3);
}
}

// @func 0x002dfb40
void Unk_PushInteractControl::vf_28(Process* obj,Process* user,bool,bool)
{
    auto* self=sub_02da010(obj);
    RECON_ASSERT(self,"pSelf",PUSH_OBJECT_FILE,"RequestInteract",0x753);
    if (!self->field_210 || !at<U32>(self->field_210,16)) return;
    if (Unk_NetIsNetGame()) sub_041d1a0(user,self->field_a8);
    else sendPushLocation(self,obj,user);
}

// @func 0x002dfcf0
void Unk_PushInteractControl::vf_30(Process* obj,Process* user,U32)
{
    auto* self=sub_02da010(obj);
    RECON_ASSERT(self,"pSelf",PUSH_OBJECT_FILE,"RequestNetInteract",0x766);
    sendPushLocation(self,obj,user);
}

#include "unk/sfx-process.h"
#include "unk/facts.h"
#include "unk/game-player.h"
extern U8 g_1565d90[];
void sub_0016fc0(void*,U32,const FactDictionary*,const ConversationHandle*,void*);

namespace {
Unk_BoxedValue pushActorKey(Process* p)
{
    Unk_BoxedValue value={};
    value.m_value=p->field_a8;
    value.m_type=3;
    return value;
}

void pushDialogue(PushObject* p,U32 id)
{
    auto* who=resolve(p,0x680);
    if (!who) return;
    FactEntry entries[16];
    FactDictionary dict={entries,16,0};
    FactEntry actor(0xb01c028e,pushActorKey(who));
    sub_0007480(&dict,&actor);
    FactEntry object(0xe78389b9,pushActorKey(p));
    sub_0007480(&dict,&object);
    sub_0016fc0(g_1565d90,id,&dict,&g_16207d0,nullptr);
}

void pushEvent(PushObject* p,U32 id)
{
    auto obj=pushActorKey(p);
    Unk_BoxedValue nil={};
    sub_0777390(&g_1642b90,id,&obj,&nil,&nil,&nil);
}

void buoyancy(void* ctrl,float f)
{
    RECON_ASSERT(f>0,"f > 0.f","../../shared/src\\gamelib/ndphys/buoyancy.h","SetBuoyancy",84);
    at<float>(ctrl,0x150)=f;
}
}

// @func 0x002dd480
void sub_02dd480(PushObject* p,Character* who)
{
    if (ptr(p,0x278) && !(p->m_flags&0x200)) p->sub_02d6670();
    if ((p->m_flags&0x200) && p->sub_02e1300()) buoyancy(p->sub_02e1300(),at<float>(p,0x6e4)-.1f);
    p->m_interactCtrl.sub_07af250(false,false);
    p->field_4a8=1;
    at<U8>(p,0x400)=0;
    p->field_d08=-1;
    p->vf_248();
    p->sub_02e1650(true);
    sub_07e0100(p,true);
    auto& user=at<Unk_ProcessHandle>(p,0x680);
    user.m_pRec=who ? who->m_pHandle : nullptr;
    user.m_id=who ? who->field_8c : 0;
    auto* body=p->sub_02e1220(false);
    auto* hk=ptr(body,0x40);
    p->sub_02e85d0();
    at<float>(g_15f5110,0x268)=sub_0a6ca20(body);
    at<U32>(g_15f5110,0x26c)=at<U32>(hk,0xcc);
    at<U32>(g_15f5110,0x270)=U32(at<U16>(hk,0x214))<<16;
    at<float>(p,0x4c0)=-1;
    p->sub_02e4510();
    if (Unk_NetIsNetGame()) {
        if (auto* tracker=sub_03f42e0(g_15d5d40,who)) at<U32>(p,0x6e0)=slot<U32>(tracker,0);
        sub_041da90(who,p->field_a8,-1);
    }
    pushEvent(p,0x0f36d150);
}

// @func 0x002dd6d0
void sub_02dd6d0(PushObject* p,Character* who)
{
    world(who);
    if (ptr(p,0x278) && !(p->m_flags&0x200) && p->vf_3f0()) p->sub_02d6690();
    p->sub_02e88e0();
    if ((p->m_flags&0x200) && p->sub_02e1300()) {
        RECON_ASSERT(at<float>(p,0x6e4)>0,"m_initBuoyancy > 0.f",PUSH_OBJECT_FILE,"OnRelease",0x39c);
        buoyancy(p->sub_02e1300(),at<float>(p,0x6e4));
    }
    p->m_interactCtrl.sub_07af250(true,false);
    if (p->field_4a8!=2 && !(p->m_flags&0x400640)) p->field_d08=2;
    p->field_4a8=0;
    at<Unk_ProcessHandle>(p,0x680)={};
    p->sub_02e1650(false);
    sub_07e0100(p,true);
    if (Unk_NetIsNetGame()) {
        g_15deb40.RemoveNetInteractable(p->field_a8,false);
        at<U32>(p,0x6e0)=0;
        sub_041ea00(p);
    }
    p->sub_02dd900();
    pushEvent(p,0x3cdb9e83);
}

// @func 0x002dd900
void PushObject::sub_02dd900()
{
    if (!(m_flags&8)) return;
    auto& sound=at<Unk_ProcessHandle>(this,0x4b0);
    sub_0a7f5c0(sound.m_pRec,sound.m_id);
    m_flags&=~8;
    pushDialogue(this,0x0211ea48);
}

// @func 0x002ddc60
void sub_02ddc60(PushObject* p,bool alt)
{
    slot<void>(p,0x3a8);
    auto* body=p->sub_02e1220(false);
    U32 sound=alt ? 0xbecd5506 : 0xf20e5278;
    if (body && ptr(body,0x48)) {
        auto* def=ptr(ptr(body,0x48),0x20);
        if (U32 value=at<U32>(def,alt ? 0x98 : 0x94)) sound=value;
    }
    alignas(16) U8 info[0x220];
    Unk_ProcessHandle parent={p->m_pHandle,p->field_8c};
    sub_0702e10((Unk_SfxSpawnInfo*)info,sound,parent,0x20,0,1);
    auto* sfx=sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
    auto& handle=at<Unk_ProcessHandle>(p,0x4b0);
    handle.m_pRec=sfx ? sfx->m_pHandle : nullptr;
    handle.m_id=sfx ? sfx->field_8c : 0;
    p->m_flags=(p->m_flags&~0x28)|8|(alt ? 0x20 : 0);
    if (auto* actor=resolve(p,0x680)) {
        if (auto* who=sub_07dbfd0(actor)) {
            auto pos=world(p).m_pos;
            sub_01d0bb0(0xe78389b9,&pos,who,0,1);
            at<float>(p,0xc50)=1;
        }
    }
}

// @func 0x002dde40
void sub_02dde40(PushObject* p)
{
    if (!(p->m_flags&8)) {
        sub_02ddc60(p,p->m_flags&0x10);
        pushDialogue(p,0x413c0970);
    } else if (((p->m_flags>>4)^(p->m_flags>>5))&1) {
        p->sub_02dd900();
        sub_02ddc60(p,p->m_flags&0x10);
    }
}

#include "unk/spline.h"

// @func 0x002dd0f0
bool PushObject::sub_02dd0f0(const Unk_Vec4* pos,Unk_Vec4* local,Locator* out)
{
    float closest=3.402823466e38f;
    bool found=false;
    for (I32 i=0;i<at<I32>(this,0x650);++i) {
        U32 id=at<U32>(this,0x5d0+4*i);
        if (!sub_02dad40(id)) continue;
        auto joint=sub_02dad80(id);
        V delta=pos->m-joint.m_pos.m;
        float d=dot(delta,delta);
        if (!(closest>d)) continue;
        found=true;
        closest=d;
        auto frame=world(this);
        V q=frame.m_rot.m;
        *local=rotate(conjugate(q),joint.m_pos.m-frame.m_pos.m);
        *out=joint;
        if (at<U32>(this,0x674)==3) {
            V extra=at<V>(this,0x660);
            if (dot(extra,extra)>.001f) {
                local->m+=extra;
                out->m_pos=frame.m_pos.m+rotate(q,local->m);
                out->m_rot=product(q,product(conjugate(q),joint.m_rot.m));
            }
        }
    }
    return found;
}

namespace {
V pushSplinePoint(Unk_CatmullRom* spline,Unk_Vec4 pos)
{
    float splineParam=sub_0787b80(spline,&pos,-1,nullptr);
    auto param=sub_0786e20(spline,splineParam);
    return sub_0786340(spline,param.m_segment,param.m_t).m;
}
}

// @func 0x002de4e0
Unk_CatmullRom* sub_02de4e0(PushObject* p)
{
    auto pos=world(p).m_pos;
    Unk_CatmullRom* curves[32]={};
    U32 n=sub_07827b0(&g_1643670,pos,curves,32,0xd28223d4,0,3);
    Unk_CatmullRom* best=nullptr;
    float dist=3.402823466e38f;
    for (U32 i=0;i<n;++i) {
        V d=pushSplinePoint(curves[i],pos)-pos.m;
        float sq=dot(d,d);
        if (sq<dist) { best=curves[i]; dist=sq; }
    }
    return best;
}

// @func 0x002de660
bool PushObject::sub_02de660(const Unk_Vec4* target,Unk_Vec4* out)
{
    *out=zero();
    auto* spline=sub_02de4e0(this);
    if (!spline) return false;
    V pos=pushSplinePoint(spline,world(this).m_pos);
    V dir=flat(pushSplinePoint(spline,*target)-pos);
    if (dot(dir,dir)<.01f) return false;
    *out=unit(dir,target->m);
    return true;
}

// @func 0x002dea50
bool sub_02dea50(const Unk_MagnetProbes* a,const Unk_MagnetProbes* b,const Unk_Vec4* dir,
                 U32 state,Locator* out,I32* selected,float threshold,float radius)
{
    if (state!=2) return false;
    for (int i=0;i<4;++i) {
        if (!a->m_hit[i] || dot(dir->m,a->m_probeContactNorm[i].m)>threshold) continue;
        V contact=a->m_probeContactPt[i].m;
        V anchor=_mm_blend_ps(contact,b->m_probeContactPt[i].m,2);
        V q=sub_0c6e230(a->m_probeContactNorm[i],_mm_setr_ps(0,1,0,1),true).m;
        float d=-a->field_240;
        out->m_pos=anchor+rotate(q,_mm_setr_ps(0,d,d,d));
        out->m_rot=q;
        *selected=i;
        V delta=a->field_f0[i].m-contact;
        return radius*radius>dot(delta,delta);
    }
    return false;
}

// @func 0x002dae70
Locator sub_02dae70(PushObject* p,Character* who)
{
    auto* body=p->sub_02e1220(false);
    auto ref=p->sub_02db0f0(world(who).m_pos);
    auto& base=body->m_loc;
    V pos=base.m_pos.m+rotate(base.m_rot.m,ref.m_loc.m_pos.m);
    V q=product(base.m_rot.m,ref.m_loc.m_rot.m);
    Locator loc(pos,q),result;
    if (auto* player=sub_049c950(who)) {
        U32 anim=(p->m_flags&0x200) ? 0xb2219eb2 : 0xbbb8d1e5;
        if (sub_09dcbd0(sub_07dcc00(player),anim,&loc,&result,false,0)) return result;
    }
    return Locator(loc.m_pos.m+rotate(loc.m_rot.m,_mm_setr_ps(0,0,-.5f,0)),loc.m_rot.m);
}

// @func 0x002db0f0
BoundFrame PushObject::sub_02db0f0(const Unk_Vec4& pos)
{
    auto* body=sub_02e1220(false);
    auto* entity=ptr(body,0x40);
    auto loc=world(this);
    BoundFrame out(loc,Unk_Binding(body));
    out.sub_0a7c000(pos);
    if (!entity) return out;
    Locator center,joint;
    Unk_Vec4 size,local;
    sub_02e3a20(&center,&size);
    world(this);
    V rel=rotate(conjugate(center.m_rot.m),pos.m-center.m_pos.m);
    float ratio=z(size.m)*x(UnkV_RecipNR(UnkV_Splat0(size.m)));
    float dz=z(unit(flat(rel)));
    V face=fabsf(dz)>ratio ? forward()*splat(dz<0 ? -1.f : 1.f) :
                            _mm_setr_ps(x(rel)<0 ? -1.f : 1.f,0,0,0);
    V dir=zero()-face;
    if (!sub_02dd0f0(&pos,&local,&joint)) {
        V offset=_mm_blend_ps(face,splat(-1),2)*size.m*UnkV_RecipNR(splat(2));
        auto rot=sub_0c6e0b0(dir);
        out.SetLocatorWs(Locator(center.m_pos.m+rotate(center.m_rot.m,offset),product(center.m_rot.m,rot.m)));
        return out;
    }
    switch (at<U32>(this,0x674)) {
    case 0: {
        V top=axisY(world(this).m_rot.m);
        auto root=sub_02e12a0();
        V axis=axisY(joint.m_rot.m);
        if (dot(axis,top)<0) axis=zero()-axis;
        V radial=unit(root.m_pos.m-joint.m_pos.m);
        V projected=cross(axis,cross(radial,axis));
        auto rot=sub_0c6e230(projected,axis,true);
        out.SetLocatorWs(Locator(joint.m_pos.m,rot.m));
        return out;
    }
    case 1: dir=unit(_mm_blend_ps(zero()-local.m,zero(),6)); break;
    case 2: dir=unit(_mm_blend_ps(zero()-local.m,zero(),3)); break;
    case 3: out.SetLocatorWs(joint); return out;
    }
    auto rot=sub_0c6e230(dir,up(),true);
    loc=world(this);
    out.SetLocatorWs(Locator(loc.m_pos.m+rotate(loc.m_rot.m,local.m),product(loc.m_rot.m,rot.m)));
    return out;
}

#include "unk/nav.h"
#include "unk/push-object-physics-driven-player.h"
#include <stdio.h>
extern "C" float acosf(float);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);

// @func 0x002da090
I32 PushObject::vf_60(Unk_ProcessSpawnInfo* info)
{
    field_4a8=0;
    field_d08=-1;
    field_530=field_560=field_580=Locator(zero(),identity());
    field_550=~0u;
    field_5a0=field_5a4=-1;
    at<float>(this,0x5bc)=1;
    at<U64>(this,0xcd8)=0;
    field_ce0=0;
    at<U32>(this,0x650)=at<U32>(this,0x6e0)=0;
    at<U64>(this,0x6b0)=0;
    _mm_storeu_ps(&at<float>(this,0x674),zero());
    at<U64>(this,0x684)=0;
    at<U32>(this,0x6b8)=at<U32>(this,0x6bc)=0xc0000000;
    at<float>(this,0x6c0)=-1;
    at<float>(this,0xc50)=0;
    at<float>(this,0xc54)=-1;
    m_flags=(m_flags&0x3e3f3804)|0x4000;
    at<U32>(this,0xd04)=at<U32>(this,0xd14)=0xc0000000;
    at<U32>(this,0x3f8)=Unk_NetIsNetGame() ? 2 : 8;
    I32 result=NdSimpleObject::vf_60(info);
    if (result>0) return result;
    at<U8>(this,0x400)=0;
    U32 defId=0xbc02d606;
    U32 interaction=slot<U32>(info,0x20,0xea570736,&defId);
    slot<void>(&m_interactCtrl,0xb0,this,info,interaction,0,0);
    defId=0x67790b0b;
    field_5a8=slot<U32>(info,0x20,0x93b7bef3,&defId);
    auto* def=sub_02da720();
    field_5ac=field_5b0=field_5b4=field_5b8=0;
    m_flags&=~0x2000000;
    at<V>(this,0xc40)=_mm_setr_ps(.25f,5,.1f,0);
    auto* composite=(Unk_CompositeBodyData*)field_210;
    if (!composite || !ptr(composite,16) || !sub_02e1220(false) || !def) return 0xcf10002;
    I32 n=at<I32>(def,8);
    for (I32 i=0;i<n;++i) at<U32>(this,0x5d0+4*i)=at<U32*>(def,16)[i];
    at<V>(this,0x660)=at<V>(ptr(def,0x18));
    at<I32>(this,0x650)=n;
    at<U32>(this,0x670)=at<U32>(def,0x8c);
    auto setFlag=[&](int bit,int offset) {
        m_flags=(m_flags&~(1u<<bit))|(U32(at<U8>(def,offset))<<bit);
    };
    setFlag(14,0x90);
    at<U32>(this,0x674)=at<U32>(def,0x94);
    field_678=at<U32>(def,0x98);
    field_67c=at<U32>(def,0x9c);
    setFlag(8,0xb6);
    field_5ac=at<U32>(def,0x58);
    field_5b0=at<U32>(def,0x5c);
    field_5b4=at<U32>(def,0x34);
    field_5b8=at<U32>(def,0x38);
    setFlag(19,0xb4);
    setFlag(20,0xb5);
    setFlag(21,0x88);
    at<U32>(this,0xc4c)=at<U32>(def,0x48);
    sub_02e1650(false);
    at<void*>(sub_02e1220(true),0x80)=(U8*)this+0x410;
    at<BoundFrame>(this,0x440)=m_boundFrame;
    auto loc=world(this);
    field_420=loc.m_pos;
    field_430=loc.m_rot;
    m_flags&=~4;
    if (Unk_NetIsNetGame()) {
        U32 kind=at<U32>(info,0x3c);
        if (!kind) {
            I32 frame=0;
            g_15deb40.AddNetInteractable(this,&frame);
        } else if (kind==1) {
            m_flags|=4;
            if (auto* platform=at<Unk_PlatformControl*>(this,0x278)) sub_08a2430(platform,this);
            m_interactCtrl.sub_07af250(false,false);
        }
        if (auto* spawner=slot<void*>(this,0x138)) at<U8>(spawner,0x50)|=4;
    }
    _mm_storeu_ps(&at<float>(this,0x6e8),zero());
    setFlag(9,0xb7);
    bool defBool=false;
    bool enabled=slot<bool>(info,8,0xd1c8449b,&defBool);
    m_flags=(m_flags&0xfff8c3ff)|(U32(enabled)<<10);
    for (int i=0x6fc;i<0x728;i+=4) at<U32>(this,i)=0;
    at<Unk_RegionHandle>(this,0x728).sub_08082d0(0);
    at<I32>(this,0x748)=-1;
    sub_0898520(&at<U32>(this,0xd0c),nullptr);
    sub_0898520(&at<U32>(this,0xd10),nullptr);
    at<float>(this,0x6e4)=0;
    InitializeBuoyancy(info);
    sub_02e1720();
    OverridePhysicalProperty();
    at<U32>(this,0x6f8)=0;
    sub_02d3aa0();
    sub_02d6180();
    auto* control=(Unk_07fde00*)operator new(0x40);
    sub_07fde00(control,vf_460(),true);
    sub_07dea80(this,control);
    field_5c0=world(this).m_pos;
    if (m_flags&0x200) at<U8>(this,0x2f0)|=2;
    InitializeCollisionShapes();
    sub_02e1500();
    composite=(Unk_CompositeBodyData*)field_210;
    sub_091dd60(composite,3);
    sub_0921890(composite,0);
    if (!vf_550()) field_d08=2;
    return 0;
}

// @func 0x002def70
void PushObject::sub_02def70()
{
    auto* rider=sub_02dcdc0();
    if (!rider) {
        m_flags&=~0x1800000;
        return;
    }
    if (!(m_flags&0x1000000)) return;
    auto callback=[&](){return slot<void*>(ptr(rider,0x610),0x60);};
    auto& delay=at<float>(this,0xc54);
    if (field_6fc==2) {
        Locator target;
        I32 index;
        auto& probes=at<Unk_MagnetProbes>(this,0x7a0);
        if (sub_02dea50(&probes,&probes,&at<Unk_Vec4>(this,0x710),2,&target,&index,-.8f,
                        at<float>(this,0xc48)*3)) {
            delay=-1;
            slot<void>(callback(),0x190);
            return;
        }
    }
    V normal=axisY(sub_02e12a0().m_rot.m);
    V dir=axisZ(world(rider).m_rot.m);
    V right=unit(cross(up(),dir));
    V look=unit(cross(right,up()));
    V orient=sub_0c6e230(look,up(),true).m;
    V relative=rotate(conjugate(orient),normal);
    float degrees=acosf(x(_mm_max_ps(splat(-1),_mm_min_ps(splat(1),UnkV_Dot3(relative,up())))))*57.29578f;
    delay-=GetProcessDeltaTime();
    if (!(degrees>5 && delay<=0)) return;
    if (fabsf(z(relative))>fabsf(x(relative))) slot<void>(callback(),z(relative)>0 ? 0x170 : 0x178);
    else slot<void>(callback(),x(relative)>0 ? 0x180 : 0x188);
    delay=.3f;
}

// @func 0x002dff30
void PushObject::Active::Update()
{
    NdDrawableObject::Active::Update();
    auto* p=(PushObject*)m_pOwner;
    if (p->m_flags&4) return;
    if (p->field_d08>=0 && (p->field_d08-=GetProcessDeltaTime())<0) {
        at<U8>(p,0x400)=1;
        p->field_d08=-1;
    }
    if (p->field_4a8==1) {
        p->sub_07cdd90(sub_090b000(p->sub_02e1220(false)));
        if (ptr(p,0x260)) sub_07e0100(p,true);
    }
    if (p->field_4a8==1 && g_15f5110[0x25b]) {
        char msg[128];
        const char* name=p->vf_30();
        V delta=world(p).m_pos.m-p->field_420.m;
        float length=x(UnkV_SafeSqrt(UnkV_Dot3(delta,delta)));
        snprintf(msg,sizeof(msg),"PushObject:%s LinearDelta:%0.3f\n",name,length);
        sub_0c84610(2);
        sub_0c84640(msg);
        float angle=p->sub_02dc8d0();
        snprintf(msg,sizeof(msg),"PushObject:%s RotationDeltaRad:%0.3f, RotationDeltaDeg:%0.3f\n",
                 p->vf_30(),angle,angle*57.29578f);
        sub_0c84610(2);
        sub_0c84640(msg);
    }
    p->sub_02e4af0();
    p->sub_02e4ba0();
    p->sub_02e4d00();
    p->sub_02d7090();
    p->sub_02e7100();
    p->sub_02e7310();
    p->sub_02e70b0();
    p->sub_02d3b80();
    p->sub_02def70();
    p->sub_02dee50();
    UpdatePlayerCollisionShape(p);
    slot<void>((void*)p->vf_1e8(),0x20,p);
}

Process* sub_04e8c10(I32 screen);
void sub_084b110(I32,StringId32,bool,float,float);

// @func 0x002db940
void PushObject::vf_78(Unk_Event* event)
{
    auto* sender=sub_07dbfd0(resolve(event,8));
    auto arg=[&](int i)->Unk_BoxedValue* {
        return event->m_numParams>i ? &event->m_params[i] : &g_17697c0;
    };
    auto vec=[&](int i){return at<Unk_Vec4>(ptr(arg(i),0));};
    auto reply=[&](bool v){
        event->m_response.m_value=v;
        event->m_response.m_type=1;
    };
    auto result=[&](float v){
        at<float>(&event->m_response)=v;
        event->m_response.m_type=6;
    };
    switch (event->m_message) {
    case 0xd4ae2339: m_flags|=0x800; return;
    case 0x01ad8f21: m_flags&=~0x800; return;
    case 0x4e79a741: m_flags&=~2; return;
    case 0xdd064503: m_flags|=2; return;
    case 0xa0b77669: {
        auto a=vec(0),b=vec(1);
        if (m_flags&0x10000) sub_02e7010(&a,&b);
        else vf_528((U64)&a,(U64)&b,0,at<U32>(arg(2)));
        sub_02dcc90(.25f,-1,-1);
        return;
    }
    case 0x1d99e5bf: {
        auto* player=sub_049c950(sender);
        bool show=g_15f5110[0xbb]!=0;
        auto* active=sub_04e8c10(player ? at<I32>(player,0x27d4) : 0);
        reply(show && !(m_flags&2) && active==this);
        return;
    }
    case 0x7d4c72e6: {
        auto pos=vec(0);
        vf_5b0((U64)&pos,0,at<float>(arg(1)));
        return;
    }
    case 0x97bbde3a: {
        auto* rider=sub_02dcdc0();
        if (!rider) return;
        m_flags|=0x800000;
        V velocity=at<V>(rider,0x230);
        Unk_Vec4 a=world(rider).m_pos;
        Unk_Vec4 b=a.m+splat(2)*axisZ(world(rider).m_rot.m);
        auto* body=sub_02e1220(false);
        Unk_Vec4 first=velocity*splat(200)*splat(GetProcessDeltaTime());
        Unk_Vec4 second=_mm_setr_ps(0,-200,0,0)*splat(GetProcessDeltaTime());
        sub_090c2c0(body,&a,&first);
        sub_090c2c0(body,&b,&second);
        if (auto* p=sub_049c950(resolve(this,0x680)))
            sub_084b110(at<I32>(p,0x27d4),0xd4f765f6,false,1,-1);
        return;
    }
    case 0x01c3f838: {
        V d=world(this).m_pos.m-field_420.m;
        result(x(UnkV_SafeSqrt(UnkV_Dot3(d,d))));
        return;
    }
    case 0xa22d7683:
        if (vf_550()) {
            if (auto* rider=sub_02dcdc0()) {
                m_flags=(m_flags&~0x1800000)|0x1000000;
                BoundFrame target=at<BoundFrame>(Unk_AsBoxed(arg(0))->GetPointer());
                auto* ctrl=slot<void*>(ptr(rider,0x610),0x60);
                slot<void>(ctrl,0x168,&target);
            }
        }
        return;
    case 0xb7521b92:
        if (ptr(this,0x278) && !(m_flags&0x200)) sub_02d6690();
        return;
    case 0x1efe8dfa:
        if (auto* user=resolve(this,0x680)) {
            Unk_BoxedValue ret={},nil={};
            sub_0a71ca0(&ret,m_pHandle,field_8c,0x6a2005f0,user->m_pHandle,user->field_8c,&nil,&nil,&nil,&nil);
        }
        return;
    case 0x3507ad42: sub_02e1b10(); return;
    case 0x9ad8cfa3: result(sub_02dc8d0()*57.29578f); return;
    case 0x9cb080af:
    case 0x04dc952a:
    case 0xd4f7b5a1: {
        U32 mask=event->m_message==0x9cb080af ? 0x80000 : event->m_message==0x04dc952a ? 0x100000 : 0x200000;
        bool value=sub_0becf20(Unk_AsBoxed(arg(0)),false);
        m_flags=(m_flags&~mask)|(value ? mask : 0);
        return;
    }
    case 0x168f379c: m_flags|=0x2000; sub_02dca30(); return;
    case 0xdb8b1cd7:
        sub_02e16d0();
        m_flags|=0x400000;
        sub_07cdd90(sub_090b000(sub_02e1220(false)));
        return;
    case 0x5b20ef2d:
        if (field_6fc-3<2) reply(false);
        else {
            auto dir=vec(0);
            reply(IsPlatformAligned(&dir,field_6fc==2 ? .2f : .05f));
        }
        return;
    case 0x6d2e2b30: sub_02e66f0(); sub_02dca30(); return;
    case 0x8b7c5ac8:
        sub_02e1780(Unk_AsBoxed(arg(0))->GetPointer(),at<float>(arg(1)),at<float>(arg(2)));
        return;
    default: NdDrawableObject::vf_78(event); return;
    }
}
