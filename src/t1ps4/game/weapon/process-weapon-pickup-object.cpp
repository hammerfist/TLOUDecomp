// t1ps4/src/game/weapon/process-weapon-pickup-object.cpp
// TU 667 (0x693330..0x695c21), 64 functions. Reconstruction by gp5.
// Path from the assertions in OnAddContact, DetermineAvailability and RequestInteract.
// ProcessWeaponPickupObject and its three states are named by the registrations at
// 0x695b00. [I] Callback types and roles are inferred from the calls and vtables.
#include "unk/static-init.h"
#include "unk/game-weapon-pickups.h"
using namespace Unk_Pickup;

static const char kFile[]="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/process-weapon-pickup-object.cpp";
class ProcessWeaponPickupObject;
struct Unk_PickupListener {
    void** table;
    U32 count,capacity;
    Unk_ProcessHandle* contacts;
};
extern void* vt_14ce290[];
class ProcessWeaponPickupObject : public ProcessWeaponBase {
public:
    class Active;
    class Thrown;
    class Broken;
    Unk_PickupListener listener;     // +0x760
    Unk_ProcessHandle source;        // +0x778
    BoundFrame target;               // +0x790
    V velocity;                      // +0x7f0
    Locator last;                    // +0x800
    bool contacted;                  // +0x820
    I32 damage;                      // +0x824
    U8 pad_828[0x18];
    ProcessWeaponPickupObject() {
        listener.table=vt_14ce290+2;
        listener.count=0;
        listener.capacity=4;
        listener.contacts=(Unk_ProcessHandle*)::operator new[](64);
        assign(source,nullptr);
    }
    ~ProcessWeaponPickupObject() override;
    void vf_10(I64,uintptr_t,uintptr_t) override;
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_78(Unk_Event*) override;
    void vf_158() override;
    void vf_350() override;
    I32 vf_6b8() override;
    bool vf_708() override;
    float vf_738() override;
    NdInteractControl* vf_760() override;
    virtual void vf_768();
    virtual void vf_770();
    RigidBody* body() { return (RigidBody*)vf_658(); }
    I32& timer() { return at<I32>(this,0x758); }
    void sub_06937f0(Unk_Event*);
    void sub_0693bd0(const V&);
    V sub_0694170(const V&);
    V sub_0694280();
    const struct Unk_WeaponPickupDef* sub_0694ce0();   // looked-up record, layout UNRESOLVED
    void OnAddContact(RigidBody*,Process*);
};
static_assert(sizeof(ProcessWeaponPickupObject)==0x840,"factory size");
static_assert(__builtin_offsetof(ProcessWeaponPickupObject,contacted)==0x820,"contact latch");
using Pickup=ProcessWeaponPickupObject;
class ProcessWeaponPickupObject::Active : public ProcessWeaponBase::Active {
public:
    ~Active() override;
    void Update() override;
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
};
class ProcessWeaponPickupObject::Broken : public ProcessWeaponPickupObject::Active {
public:
    ~Broken() override;
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
};
class ProcessWeaponPickupObject::Thrown : public ProcessWeaponPickupObject::Active {
public:
    I32 start;
    I32 field_1c;
    bool field_20;
    ~Thrown() override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
};
class Unk_14ce178 : public Unk_14d4db0 {
public:
    ~Unk_14ce178() override;
    I32 vf_08(const void*,Unk_ProcessHandleRec*,U32) override;
    void vf_28(Process*,Process*,bool,bool) override;
    void vf_60(const void*,const void*,bool,bool) override;
};


// @func 0x00693330
void* ProcessWeaponPickupObject_Factory(void*,void* p) {
    if (!p) p=::operator new(sizeof(Pickup));
    return new(p) Pickup;
}

// @func 0x00693420
Pickup* sub_0693420(Process* p) {
    return p && Unk_TypeRecordIsA(p->field_38,&g_160f4f8) ? (Pickup*)p : nullptr;
}

// @func 0x00693460
const Pickup* sub_0693460(const Process* p) {
    return p && Unk_TypeRecordIsA(p->field_38,&g_160f4f8) ? (const Pickup*)p : nullptr;
}
static inline void SendPickup(Process* from,Process* to,bool flag,BoundFrame* frame,V* vel,V* origin) {
    Unk_BoxedValue a,b,c,d,result;   // frame order a..d, then the result [V 0x69355a, 0x69355e]
    auto r=from ? from->m_pHandle : nullptr;
    auto id=from ? from->field_8c : 0;
    auto receiver=to ? to->m_pHandle : nullptr;
    auto pid=to ? to->field_8c : 0;
    a.m_type=1;
    at<bool>(&a)=flag;
    b.m_type=13;
    sub_0becb40((void**)&b,frame);
    c.m_type=11;
    sub_0becb40((void**)&c,vel);
    d.m_type=10;
    sub_0becb40((void**)&d,origin);
    sub_0a71ca0(&result,r,id,0x150dcb2e,receiver,pid,&a,&b,&c,&d);
}

// @func 0x006934a0
void sub_06934a0(Process* from,Process* to,BoundFrame* frame,V* vel,V* origin) {
    SendPickup(from,to,false,frame,vel,origin);
}

// @func 0x006935a0
void sub_06935a0(Process* from,Process* to,bool flag,BoundFrame* frame,V* vel,V* origin) {
    SendPickup(from,to,flag,frame,vel,origin);
}

// @func 0x006936a0
I32 ProcessWeaponPickupObject::vf_60(Unk_ProcessSpawnInfo* info) {
    damage=-1;
    I32 status=ProcessWeaponBase::vf_60(info);
    if (status<=0) {
        sub_09f8750(sub_07dcc00(this),16);
        // Q14: Resolve the body before taking the address of its listener.
        auto* pBody = body();
        at<void*>(pBody, 0x80) = &listener;
        sub_09094f0(body(),true);
        sub_0909710(body(),false);
    }
    // Both status paths reach the timer reset at 0x69371f.
    timer() = 0;
    if (m_weaponId==0xb2a7bceb && field_210) {
        sub_091c500(field_210,2);
        timer()=2;
    }
    return status;
}

// @func 0x00693760
void ProcessWeaponPickupObject::vf_158() { ProcessWeaponBase::vf_158(); }

// @func 0x00693770
void ProcessWeaponPickupObject::vf_78(Unk_Event* event) {
    if (event->m_message==0x150dcb2e) return sub_06937f0(event);
    if (event->m_message==0x28dcc05a) {
        V a=_mm_setzero_ps(),b=_mm_setzero_ps();
        sub_07d6dc0(&a,&b,false,false,.1f);
    }
    ProcessWeaponBase::vf_78(event);
}

// @func 0x006937f0
void ProcessWeaponPickupObject::sub_06937f0(Unk_Event* event) {
    auto owner=resolve(this,0x3e0);
    assign(source,sub_07dbfd0(resolve(event,8)));
    if (event->m_numParams>=2) target=*(BoundFrame*)Unk_AsBoxed(&event->m_params[1])->GetPointer();
    else {
        if (!owner) return;
        auto& frame=at<BoundFrame>(owner,0xd0);
        BoundFrame temp(frame);
        auto forward=UnkQ_Rotate(frame.m_loc.m_rot.m,axisZ());
        auto parent=frame.GetParentSpace();
        temp.sub_0a7c000(parent->m_pos.m+UnkQ_Rotate(parent->m_rot.m,frame.m_loc.m_pos.m+forward*_mm_set1_ps(10)));
        target=temp;
    }
    velocity=_mm_setzero_ps();
    if (event->m_numParams>2) {
        auto vel=((V*)event->m_params[2].m_value)->m;
        velocity=UnkQ_InvRotate(target.GetLocatorWs().m_rot.m,vel);
    }
    V origin;
    if (event->m_numParams>=4) origin=*(V*)event->m_params[3].m_value;
    else if (owner) origin=at<BoundFrame>(owner,0xd0).GetLocatorWs().m_pos.m+_mm_setr_ps(0,1.5f,0,1.5f);
    else origin=m_boundFrame.GetLocatorWs().m_pos.m+_mm_setr_ps(0,1,0,1);
    sub_0693bd0(origin);
}

// @func 0x00693bd0
void ProcessWeaponPickupObject::sub_0693bd0(const V& origin) {
    at<float>(this,0x508)=-1;
    at<V>(this,0x4b0)=_mm_setzero_ps();
    at<U8>(this,0x54c)&=0xf4;
    V pos=sub_0694170(origin);
    sub_07cde20(pos);
    V angular=sub_0694280();
    V vel=UnkQ_Rotate(target.GetLocatorWs().m_rot.m,velocity.m);
    auto dest=target.GetLocatorWs().m_pos;
    auto linear=sub_02c1b50(&pos,&dest,&vel,0,12);
    auto location=sub_090b000(body());
    location.m_pos=pos;
    sub_090b4b0(body(),&location);
    sub_0909570(body(),0,1);
    sub_0909b90(body(),&linear,&angular);
    sub_0909670(body(),g_160f588);
    sub_0908d70(body(),3);
    auto b=body();
    at<U8>(b,0x104)|=3;
    sub_090bd60(b,true);
    if (auto player=sub_049c950(resolve(&source,0))) assign(at<Unk_ProcessHandle>(player,0x1f50),this);
    vf_768();
    listener.count=0;
    contacted=false;
}

// @func 0x00694110
void ProcessWeaponPickupObject::vf_350() {
    ProcessWeaponBase::vf_350();
    if (contacted) sub_0909570(body(),1,1);
}

// @func 0x00694160
void sub_0694160(void*) {}

// @func 0x00694170
V ProcessWeaponPickupObject::sub_0694170(const V& origin) {
    auto pos=m_boundFrame.GetLocatorWs().m_pos.m;
    auto d=unit(target.GetLocatorWs().m_pos.m-origin.m,_mm_setr_ps(1,0,0,0));
    return origin.m+d*(UnkV_Dot3(pos-origin.m,d)+_mm_set1_ps(.5f));
}

// @func 0x00694280
V ProcessWeaponPickupObject::sub_0694280() {
    float dt=GetProcessDeltaTime();
    float rate=dt>=1.f/300 ? 1/dt : 0;
    auto rot=m_boundFrame.GetLocatorWs().m_rot.m;
    m_boundFrame.GetLocatorWs();
    auto q=UnkQ_Mul(rot,UnkQ_Conj(last.m_rot.m));
    auto axis=unit(_mm_permute_ps(q,0x64));
    float angle=acosf(q[3]<-1 ? -1 : q[3]>1 ? 1 : q[3]);
    if (fabsf(angle)>.52359878f) angle*=.52359878f/fabsf(angle);
    return axis*_mm_set1_ps(angle*rate*.25f);
}

// @func 0x00694440
Unk_ProcessStateObj* ProcessWeaponPickupObject::Thrown::StateFactory(const Unk_StateRecord* rec,void*) {
    auto p=new(::operator new(sizeof(Thrown))) Thrown;
    p->start=0;   // Q14: stored before the record, as in the original
    p->m_pRecord=rec;
    return p;
}

// @func 0x00694480
void ProcessWeaponPickupObject::vf_768() { sub_0a802a0(this,&g_160f590); }

// @func 0x00694490
Unk_ProcessStateObj* ProcessWeaponPickupObject::Active::StateFactory(const Unk_StateRecord* rec,void*) {
    auto p=new(::operator new(sizeof(Active))) Active;
    p->m_pRecord=rec;
    return p;
}

// @func 0x006944c0
void ProcessWeaponPickupObject::vf_58() { sub_0a802a0(this,&g_160f5b0); }

// @func 0x006944d0
Unk_ProcessStateObj* ProcessWeaponPickupObject::Broken::StateFactory(const Unk_StateRecord* rec,void*) {
    auto p=new(::operator new(sizeof(Broken))) Broken;
    p->m_pRecord=rec;
    return p;
}

// @func 0x00694500
void ProcessWeaponPickupObject::vf_770() { sub_0a802a0(this,&g_160f5d0); }

// @func 0x00694510
void ProcessWeaponPickupObject::OnAddContact(RigidBody* other,Process* hit) {
    auto from=resolve(&source,0);
    if (from && from==hit) return;
    bool first=!contacted;
    contacted=true;
    sub_0909570(body(),1,1);
    auto def=sub_0694ce0();
    if (sub_0a7f240(this)==0xae76715f) {
        auto pos=m_boundFrame.GetLocatorWs().m_pos;
        Unk_BoxedValue id={field_a8,0,3},empty={};
        sub_0777390(&g_1642b90,0x8fa5df3b,&id,&empty,&empty,&empty);
        V dir=unit(at<V>(this,0x230).m,axisZ());
        if (from && first) {
            V d=dir.m*_mm_set1_ps(1.5f);
            V start=at<BoundFrame>(from,0xd0).GetLocatorWs().m_pos;
            V prev=pos.m-d.m,cur=pos.m+d.m;
            sub_06b97f0((NdGameObject*)from,hit,&start,&prev,&cur,false);
            auto sel=sub_0a73e90();
            auto rec=from->m_pHandle;
            auto p=rec ? rec->m_pProcess : nullptr;
            if (p && from->field_8c && p->field_8c==from->field_8c && p->field_80 &&
                sub_0a73a90((ProcessSnapshot*)p->field_80)) {
                auto type=sub_0a73930();
                if (p->field_80 && Unk_TypeRecordIsA(at<void*>(p->field_80,8),type))
                    sel->sub_0bead10(at<U32>(p->field_80,0x20));
            }
        }
        if (hit && Unk_TypeRecordIsA(hit->field_38,&g_1645530)) {
            for (U32 i=0;i<listener.count;++i)
                if (resolve(&listener.contacts[i],0)==hit) goto done;
            // [V] The original directly reads the sender faction here.
            if (!g_1645f10.sub_07ce550(at<U8>(from,0x178),at<U8>(hit,0x178))) goto done;
            Unk_ProcessHandle h;
            assign(h,hit);
            RECON_ASSERTF(listener.count<listener.capacity,"m_size < m_allocSize",
                "../../shared/src\\corelib/containers/list-array.h","PushBack",196,
                "ListArray: m_size(%u) met or exceeded m_allocSize(%u)",listener.count,listener.capacity);
            auto& entry=listener.contacts[listener.count++];
            entry.m_pRec=h.m_pRec;
            entry.m_id=h.m_id;
            alignas(16) U8 storage[sizeof(Unk_BulletAttack)];
            auto attack=(Unk_BulletAttack*)storage;
            Unk_BulletAttack_Open(attack,0);
            attack->m_damageType=4;
            attack->m_weaponId=0;
            attack->m_frame=m_boundFrame;
            attack->m_flags&=~9;
            U32 amount=damage;
            if (damage<0) amount=def ? (U32)at<float>(def,0xec) : 20;
            attack->m_points.m_damage=amount;
            attack->m_points.m_numPoints=1;
            at<U32>(attack,0x840)=0;
            auto& point=attack->m_points.m_points[0];
            sub_0a6dec0(&point.m_hBody,other);
            point.m_pos=pos;
            point.m_dir=dir;
            point.m_normal=_mm_setzero_ps()-dir.m;
            point.m_damage=amount;
            point.m_40=at<U64>(other,0x40);
            Process* actor=from ? from : this;
            assign(attack->m_hAttacker,actor);
            if (g_15dee08[0x32]) {
                if (auto tracker=sub_03f4800(g_15d5d40,actor))
                    attack->m_878=(attack->m_878&~1)|at<U8>(tracker,0xabe);
            }
            RECON_ASSERT(UnkV_Dot3(point.m_dir.m,point.m_dir.m)[0]>0,
                "LengthSqr(attackInfo.m_damageInfo.m_damagePoints[0].m_impactDir) > 0.0f",kFile,"OnAddContact",495);
            sub_003c800(attack->Get(),hit->m_pHandle,hit->field_8c);
            Unk_BulletAttack_Close(attack);
        }
    }
done:
    if (def && at<bool>(def,0xf0)) sub_0a7f5b0(this);
}

// @func 0x00694ce0
const Unk_WeaponPickupDef* ProcessWeaponPickupObject::sub_0694ce0() {
    auto table=sub_06c10f0(this);
    return table && at<U32>(table) ? (const Unk_WeaponPickupDef*)sub_0bc4c30(at<U32>(table)) : nullptr;
}

// @func 0x00694d10
void ProcessWeaponPickupObject::vf_10(I64 delta,uintptr_t lo,uintptr_t hi) {
    char* q=(char*)listener.contacts;
    if (q<(char*)hi && q>=(char*)lo && q) listener.contacts=(decltype(listener.contacts))(q+delta);
    ProcessWeaponBase::vf_10(delta,lo,hi);
}

// @func 0x00694d40
void sub_0694d40(Unk_PickupListener*,RigidBody* self,void*,Unk_HkRigidBody* other) {
    if (!resolve(self,0x88)) return;
    auto p=(Pickup*)resolve(self,0x88);
    auto b=(at<U64>(other,0x18)&3)==1 ? sub_0904fa0(other) : nullptr;
    p->OnAddContact(b,b ? resolve(b,0x88) : nullptr);
}

// @func 0x00694f10
void sub_0694f10(Unk_PickupListener*,Pickup* p,U32 index,U32 first,U32 count) {
    auto composite=p->field_210;
    auto set=[&](U32 i) {
        // Q14: Scale the index at pointer width.
        auto b=(RigidBody*)(at<U8*>(composite,0x48)+i*0x120ll);
        sub_0909570(b,1,1);
    };
    set(index);
    for (U32 i=first;i<first+count-1;++i) set(i);
    if (p && p->field_30==0x0c8e0c46 && !(p->m_748&16)) p->vf_770();
}

// Q14: speed() with the original's add operand order in the dot product (Dot3P).
static inline float speedP(RigidBody* b) {
    auto v=sub_0909b20(b).m;
    return UnkV_SafeSqrt(UnkV_Dot3P(v,v))[0];
}

// @func 0x00694fe0
bool sub_0694fe0(void*,Pickup* p) {
    if (!sub_0a7f180(p,0xae76715f)) return false;
    auto state=(ProcessWeaponPickupObject::Thrown*)sub_0a7dd80(p);
    auto owner=(Pickup*)state->m_pOwner;
    return ticks(owner)-state->start<150 || sub_06c0f30(owner)==0x95578cb4 || speedP(owner->body())>1;
}

// @func 0x006950e0
I32 Unk_14ce178::vf_08(const void* p,Unk_ProcessHandleRec* rec,U32 id) {
    auto self=sub_0693420((Process*)p);
    RECON_ASSERT(self,"pSelf",kFile,"DetermineAvailability",594);
    if (sub_0694fe0(this,self)) return -1;
    return Unk_14d4db0::vf_08(p,rec,id);
}

// @func 0x00695260
void Unk_14ce178::vf_60(const void* p,const void* who,bool a,bool b) {
    auto self=sub_0693420((Process*)p);
    RECON_ASSERT(self,"pSelf",kFile,"DrawInteractHudIcon",611);
    if (!sub_0694fe0(this,self)) Unk_14d4db0::vf_60(p,who,a,b);
}

// @func 0x006953f0
void Unk_14ce178::vf_28(Process* p,Process* who,bool a,bool b) {
    auto self=sub_0693420(p);
    RECON_ASSERT(self,"pSelf",kFile,"RequestInteract",628);
    if (!sub_0694fe0(this,self)) Unk_14d4db0::vf_28(p,who,a,b);
}
// @func 0x00695580 sym=_ZN11Unk_14d4db05vf_20EP7Process
// Inherited interaction forwarding slot in game-weapon.h.

// @func 0x00695590 sym=_ZN11Unk_14ce178D2Ev
// @func 0x006955a0 sym=_ZN11Unk_14ce178D0Ev
Unk_14ce178::~Unk_14ce178() {}

// @func 0x006955c0
void sub_06955c0(Unk_PickupListener*) {}

// @func 0x006955d0
void sub_06955d0(Unk_PickupListener* p) { ::operator delete(p); }

// @func 0x006955e0 sym=_ZN25ProcessWeaponPickupObjectD2Ev
// @func 0x00695600 sym=_ZN25ProcessWeaponPickupObjectD0Ev
ProcessWeaponPickupObject::~ProcessWeaponPickupObject() { listener.count=0; }

// Slots inherited by this class and emitted here from game-weapon.h.
// @func 0x00695640 sym=_ZN17ProcessWeaponBase6vf_6a8Ev
// @func 0x00695650 sym=_ZN17ProcessWeaponBase6vf_6b0Ev
// @func 0x00695670 sym=_ZN17ProcessWeaponBase6vf_6c8Ev
// @func 0x00695680 sym=_ZN17ProcessWeaponBase6vf_6d0Ev
// @func 0x00695690 sym=_ZN17ProcessWeaponBase6vf_6d8Ev
// @func 0x00695700 sym=_ZN17ProcessWeaponBase6vf_710Ev
// @func 0x00695710 sym=_ZN17ProcessWeaponBase6vf_718Ev
// @func 0x00695730 sym=_ZN17ProcessWeaponBase6vf_758EPji
// @func 0x006956a0 sym=_ZN17ProcessWeaponBase6vf_6e0Ev
// @func 0x006956b0 sym=_ZN17ProcessWeaponBase6vf_6e8Ev
// @func 0x006956c0 sym=_ZN17ProcessWeaponBase6vf_6f0Ev
// @func 0x006956d0 sym=_ZN17ProcessWeaponBase6vf_6f8Ev
// @func 0x006956e0 sym=_ZN17ProcessWeaponBase6vf_700Ev

// @func 0x00695660
I32 ProcessWeaponPickupObject::vf_6b8() { return 1; }

// @func 0x006956f0
bool ProcessWeaponPickupObject::vf_708() { return true; }

// @func 0x00695720
float ProcessWeaponPickupObject::vf_738() { return 20; }

// @func 0x00695740
NdInteractControl* ProcessWeaponPickupObject::vf_760() { return new Unk_14ce178; }

// @func 0x00695780 sym=_ZN25ProcessWeaponPickupObject6ThrownD2Ev
// @func 0x00695790 sym=_ZN25ProcessWeaponPickupObject6ThrownD0Ev
ProcessWeaponPickupObject::Thrown::~Thrown() {}

// @func 0x006957b0
void ProcessWeaponPickupObject::Thrown::Enter() {
    start=ticks(m_pOwner);
    field_20=false;
    ((Pickup*)m_pOwner)->contacted=false;
}

// @func 0x006957d0
void ProcessWeaponPickupObject::Thrown::Exit() {
    ProcessWeaponBase::Active::Exit();
    auto p=(Pickup*)m_pOwner;
    sub_0909670(p->body(),9);
    sub_07e0100(p,true);
    start=ticks(p);
    p->damage=-1;
}

// @func 0x00695830
void ProcessWeaponPickupObject::Thrown::Update() {
    auto p=(Pickup*)m_pOwner;
    auto vel=sub_0909b20(p->body()).m;
    if (ticks(p)-start>150 && UnkV_Dot3(vel,vel)[0]==0) p->vf_670();
    if (ticks(p)-start>150) {
        if (auto player=sub_049c950(resolve(&p->source,0)))
            at<Unk_14b8110>(player,0x1e30).sub_0485b80(p);
    }
    if (!(at<U8>(p,0x54c)&1) && g_15dee08[0x32] && !sub_090b2e0(p->body())) {
        I32 frame=at<I32>(g_156a480,0x250);
        if (frame>=at<I32>(p,0x690)) {
            slot<void>(at<void*>(p,0x2e0),0x28,p);
            at<I32>(p,0x690)=frame+30;
        }
    }
    ProcessWeaponPickupObject::Active::Update();
}

// @func 0x006959e0 sym=_ZN25ProcessWeaponPickupObject6ActiveD2Ev
// @func 0x006959f0 sym=_ZN25ProcessWeaponPickupObject6ActiveD0Ev
ProcessWeaponPickupObject::Active::~Active() {}

// @func 0x00695a10
void ProcessWeaponPickupObject::Active::Update() {
    ProcessWeaponBase::Active::Update();
    auto p=(Pickup*)m_pOwner;
    p->last=p->m_boundFrame.GetLocatorWs();
    p=(Pickup*)m_pOwner;
    if (p->timer() && !--p->timer()) sub_091c500(p->field_210,8);
    p=(Pickup*)m_pOwner;
    if (p->m_weaponId!=0xb2a7bceb) return;
    auto composite=p->field_210;
    if (composite && at<U32>(composite,0x10)>=2)
        sub_0a6c7a0((RigidBody*)(at<U8*>(composite,0x48)+0x120),p->body());
}

// @func 0x00695ad0 sym=_ZN25ProcessWeaponPickupObject6BrokenD2Ev
// @func 0x00695ae0 sym=_ZN25ProcessWeaponPickupObject6BrokenD0Ev
ProcessWeaponPickupObject::Broken::~Broken() {}

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
static Unk_StaticWord g_160f4f0(0);

// @func 0x00695b00 sym=_GLOBAL__sub_I_process_weapon_pickup_object.cpp
struct Unk_Init667 {
    Unk_Init667() {
        static const char name[]="ProcessWeaponPickupObject";
        U32 id=StringToStringId(name,true);
        sub_0beb8e0(&g_160f4f8,(void*)name,id,ProcessWeaponPickupObject_Factory,0x10000,
                    StringToStringId("ProcessWeaponBase",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_160f4f8,g_1520448);
        sub_001b9a0(&g_160f590,name,"Thrown",ProcessWeaponPickupObject::Thrown::StateFactory,StringToStringId("Thrown",true),6);
        sub_001b9a0(&g_160f5b0,name,"Active",ProcessWeaponPickupObject::Active::StateFactory,StringToStringId("Active",true),6);
        sub_001b9a0(&g_160f5d0,name,"Broken",ProcessWeaponPickupObject::Broken::StateFactory,StringToStringId("Broken",true),6);
    }
} s_init667;
}  // namespace
