// TU 686, t1ps4/src/game/weapon/melee-weapon.cpp. Reconstruction by gplead.
// Type and state records from 0x6cbc40, virtual offsets from 0x14d5db8.
// Fields after ProcessWeaponBase are inferred from the spawn and save paths.
#include "unk/assert.h"
#include "unk/vehicle-probes.h"
#include "unk/game-weapon.h"
#include "unk/save.h"
#include "unk/game-player.h"
#include "unk/ndlib-util.h"
using Unk_Vehicle::at;
using Unk_Vehicle::slot;
using Unk_Vehicle::job;

#define MELEE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/melee-weapon.cpp"
inline void* operator new(size_t,void* p) noexcept { return p; }
U32 sub_06c0f30(const void*);
Process* sub_049c950(Process*);
I32 sub_0402f60(void*,I32,I32);
void sub_0403d90(void*,U32,U32,bool);
void sub_0404a60(void*,U32,U32);
Unk_TypeRecord g_16106d0;
Unk_StateRecord g_1610760,g_1610780;
float g_152041c=.3f;
U32 g_1610670;
struct Unk_16107a8 { Unk_ProcessHandleRec* rec; U32 id,pad; I32 body,point; };
Unk_16107a8 g_16107a8,g_16107c0;

class MeleeWeapon : public ProcessWeaponBase {
public:
    class Active : public ProcessWeaponBase::Active {
    public:
        ~Active() override;
        void Update() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
    };
    class Dropped : public ProcessWeaponBase::Dropped {
    public:
        ~Dropped() override;
        void Enter() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
    };
    MeleeWeapon();
    ~MeleeWeapon() override;
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_70() override;
    void vf_78(Unk_Event*) override;
    void vf_158() override;
    void vf_348() override;
    void vf_350() override;
    bool vf_660() override;
    void vf_670() override;
    void vf_730(U16,U32) override;
    I32 vf_740() override;
    I32 vf_748() override;
    I32 vf_750() override;
    I32 vf_758(U32*,I32) override;
    virtual bool vf_768();
    void ResetNetPowerWeapon();
    void SetNetPowerWeaponCanRepurchase();
    Unk_SphereCastJob cast;
    U8 pad_830[0x30];
    bool field_860;
    U32 field_864,field_868,field_86c,field_870,field_874;
    bool field_878;
};
static_assert(sizeof(MeleeWeapon)==0x880,"type record");
static_assert(offsetof(MeleeWeapon,field_860)==0x860,"cast storage");


// @func 0x006c92e0
void* MeleeWeapon_TypeFactory(void*,void* mem)
{
    if (!mem) mem=operator new(sizeof(MeleeWeapon));
    return new(mem) MeleeWeapon;
}

// @func 0x006c93a0
MeleeWeapon* sub_06c93a0(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_16106d0) ? (MeleeWeapon*)p : nullptr;
}

// @func 0x006c93e0
MeleeWeapon* sub_06c93e0(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_16106d0) ? (MeleeWeapon*)p : nullptr;
}

// @func 0x006c9420 sym=_ZN11MeleeWeaponC2Ev
MeleeWeapon::MeleeWeapon() : ProcessWeaponBase(),field_860(false),field_870(0) {}

// @func 0x006c94d0
I32 MeleeWeapon::vf_60(Unk_ProcessSpawnInfo* info)
{
    I32 rc=ProcessWeaponBase::vf_60(info);
    if (rc>0) return rc;
    at<U32>(sub_07dea90(this),0x178)=1;
    auto& body=at<void*>(this,0x210);
    if (body && at<void*>(this,0x510)) {
        for (U32 i=0;i<at<U32>(body,0x10);i++) {
            auto part=(RigidBody*)(at<U8*>(body,0x48)+i*0x120);
            if (part!=at<void*>(this,0x510)) sub_0908d70(part,0);
        }
    }
    field_864=sub_06c97c0(this);
    field_868=sub_06c97d0(this);
    field_86c=field_874=0;
    field_878=false;
    if (auto spawn=at<void*>(info,0x28)) {
        if (at<I32>(spawn,0xa4)>=0) field_864=at<U32>(spawn,0xa4);
        if (at<I32>(spawn,0xa8)>=0) field_868=at<U32>(spawn,0xa8);
        field_86c=at<U32>(spawn,0xac);
        auto owner=[&]() { return Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(spawn,0x40),at<U32>(spawn,0x48)); };
        auto spawner=[&]() { return slot<void*>(owner(),0x138); };
        if (owner() && spawner() && at<void*>(spawner(),0x58))
            field_874=at<U32>(at<void*>(spawner(),0x58),0x74);
        field_878=at<bool>(spawn,0xb4);
    }
    field_860=false;
    return 0;
}

// @func 0x006c97c0
U32 sub_06c97c0(MeleeWeapon* p) { return at<U32>(p->sub_06c10b0(),0); }

// @func 0x006c97d0
I32 sub_06c97d0(MeleeWeapon* p)
{
    // Q14: Read the weapon field after resolving the entry.
    return p->field_710 ? at<U32>(p->sub_06c10b0(),4)+p->field_86c : 0;
}

// @func 0x006c9dd0
void MeleeWeapon::vf_348() { NdAttachableObject::vf_348(); }

// @func 0x006c9de0
void sub_06c9de0(MeleeWeapon* p,U32 amount)
{
    if (p->field_868) {
        if (p->field_868>amount) {
            p->field_868-=amount;
            return;
        }
        p->field_868=0;
        return;
    }
    if (p->field_864<amount) {
        p->field_864=0;
        p->ResetNetPowerWeapon();
    } else {
        p->field_864-=amount;
        p->SetNetPowerWeaponCanRepurchase();
    }
}
// Q14: `allow` is a template argument so that each caller gets its own copy of the body, as
// the originals do (0x6c9e30 and 0x6c9f90 each hold a full 340-byte body).
template<bool allow>
static inline void updateBooster(MeleeWeapon* p)
{
    if (!Unk_NetIsNetGame()) return;
    auto owner=p->sub_06c65f0();
    if (!owner || at<U32>(owner,0x30)!=0xa5a63e9b) return;
    U32 screen=at<U32>(owner,0x27d4);
    RECON_ASSERT(screen<2,"screenIndex >= 0 && screenIndex < 2",MELEE_FILE,
                 allow ? "SetNetPowerWeaponCanRepurchase" : "ResetNetPowerWeapon",allow ? 0x12e : 0x103);
    auto id=sub_06c0f30(p);
    for (I32 i=0;i<(I32)sub_0404e50(g_15dd368,screen);i++) {
        auto record=sub_0403a80(g_15dd368,screen,i,-1);
        if (!record) continue;
        int tier=sub_0402f60(g_15dd368,screen,i);
        if (tier<0) continue;
        auto level=sub_0403800(g_15dd368,record,tier);
        if (!level) continue;
        for (U32 j=0;j<level->m_numEffects;j++) {
            auto& effect=level->m_pEffects[j];
            if (effect.m_type!=0x47a25f2c || effect.m_id!=id) continue;
            if (allow) sub_0403d90(g_15dd368,screen,i,true);
            else sub_0404a60(g_15dd368,screen,i);
            break;
        }
    }
}

// @func 0x006c9e30
void MeleeWeapon::ResetNetPowerWeapon() { updateBooster<false>(this); }

// @func 0x006c9f90
void MeleeWeapon::SetNetPowerWeaponCanRepurchase() { updateBooster<true>(this); }

// @func 0x006ca0f0 sym=_ZN11MeleeWeapon6Active12StateFactoryEPK15Unk_StateRecordPv
Unk_ProcessStateObj* MeleeWeapon::Active::StateFactory(const Unk_StateRecord* rec,void*)
{
    auto state=new Active;
    state->m_pRecord=rec;
    return state;
}

// @func 0x006ca120
void MeleeWeapon::vf_58() { sub_0a802a0(this,&g_1610760); }

// @func 0x006ca130
void MeleeWeapon::Active::Update() { ProcessWeaponBase::Active::Update(); }

// @func 0x006ca140 sym=_ZN11MeleeWeapon7Dropped12StateFactoryEPK15Unk_StateRecordPv
Unk_ProcessStateObj* MeleeWeapon::Dropped::StateFactory(const Unk_StateRecord* rec,void*)
{
    auto state=new Dropped;
    state->m_pRecord=rec;
    return state;
}

// @func 0x006ca170
void MeleeWeapon::vf_670() { sub_0a802a0(this,&g_1610780); }

// @func 0x006ca180
void MeleeWeapon::Dropped::Enter()
{
    ProcessWeaponBase::Dropped::Enter();
    auto p=(MeleeWeapon*)m_pOwner;
    if (!(p->m_748&16) && p->field_874) sub_06ca1c0(p,true);
}

// @func 0x006ca1c0
bool sub_06ca1c0(MeleeWeapon* p,bool create)
{
    if (Unk_NetIsNetGame() || (p->m_748&16) || sub_0a7f240(p)!=0xff44a856 || !p->field_874) return false;
    struct Record { Locator loc; U32 user,name,version,id; };
    Record data={p->m_boundFrame.GetLocatorWs(),at<U32>(p,0xa8),p->vf_260(),1,p->m_weaponId};
    auto write=create ? sub_06d1160 : sub_06d11c0;
    write(&g_16107e8,at<U32>(p,0xa8),at<U32>(p,0x30),p->field_874,&data,0x30);
    return true;
}

// @func 0x006ca2b0
void MeleeWeapon::vf_78(Unk_Event* event)
{
    switch (event->m_message) {
    case 0x084eae82:
        if (event->m_numParams>0) field_870=sub_0bed100(Unk_AsBoxed(event->m_params),0);
        break;
    case 0x9cd64d13: sub_0a7f5b0(this); break;
    case 0x3e1b51c0:
        m_744=at<I32>(at<void*>(this,0xb0),0x10)+(I32)(g_152041c*300);
        m_animId=0x41c84248;
        return;
    case 0x57867593: ResetNetPowerWeapon(); return;
    }
    ProcessWeaponBase::vf_78(event);
}

// @func 0x006ca360
bool sub_06ca360(MeleeWeapon* p,Locator* out)
{
    out->m_pos.m=_mm_setzero_ps();
    out->m_rot.m=_mm_setr_ps(0,0,0,1);
    auto ac=sub_07dcc00(p);
    if (!ac) return false;
    auto cache=(Unk_AnimDataSub28*)sub_09f8930(ac);
    if (!cache) return false;
    auto joint=sub_09f6c50(cache,at<U32>(p,0x548));
    const auto rot=joint->m_rot;
    const auto pos=joint->m_trans;
    out->m_pos=pos;
    out->m_rot=rot;
    return true;
}


// @func 0x006cb660
void MeleeWeapon::vf_730(U16 mask,U32 bonus)
{
    field_710=mask;
    if (mask) {
        field_86c=bonus;
        // Q14: Read back the bonus after the call and pass the enable flag from each branch.
        auto data=sub_06c10b0();
        field_868=at<U32>(data,4)+field_86c;
        sub_06c0c50(true);
    } else {
        // The zero-mask path clears both words with one 64-bit store.
        field_868=0;
        field_86c=0;
        sub_06c0c50(false);
    }
}

// @func 0x006cb6c0
I32 MeleeWeapon::vf_758(U32* out,I32 max)
{
    auto n=sub_045a1d0(field_710,out,max);
    if ((U32)n<(U32)max && field_870) out[n++]=field_870;
    return n;
}
bool sub_06cb760(MeleeWeapon*);

// @func 0x006cb710
void MeleeWeapon::vf_158()
{
    sub_06cb760(this);
    ProcessWeaponBase::vf_158();
}

// @func 0x006cb760
bool sub_06cb760(MeleeWeapon* p)
{
    return !Unk_NetIsNetGame() && p->field_874 &&
        sub_06d1bf0(&g_16107e8,at<U32>(p,0xa8),at<U32>(p,0x30),p->field_874);
}

// @func 0x006cb7a0
void sub_06cb7a0(StringId32 levelId,const U8* pData)
{
    RECON_ASSERT(pData,"pData",MELEE_FILE,"SpawnFromSaveNoLock",0x38c);
    Unk_WeaponSpawnData spawn;
    memcpy(&spawn,pData,0x20);
    spawn.m_50=at<U32>((void*)pData,0x24);
    at<U32>(&spawn,0x54)=at<U32>((void*)pData,0x20);
    spawn.m_78=at<U32>((void*)pData,0x2c);
    spawn.m_b4=1;
    sub_06be9d0(spawn.m_78);
    Unk_SpawnInfo_14ed1f0 info(0x7b10e2e3,g_1769bb0.field_f8);
    info.field_28=&spawn;
    info.field_60=(U32)spawn.m_50;
    sub_0a80bb0(&info,nullptr);
    info.field_60=at<U32>((void*)pData,0x24);
    if (auto result=sub_0a80bb0(&info,nullptr)) at<U32>(result,0x874)=levelId;
}

// @func 0x006cb960 sym=_ZN11MeleeWeapon6ActiveD1Ev


// @func 0x006cb970 sym=_ZN11MeleeWeapon6ActiveD0Ev
MeleeWeapon::Active::~Active() {}

// @func 0x006cb990 sym=_ZN11MeleeWeapon7DroppedD1Ev


// @func 0x006cb9a0 sym=_ZN11MeleeWeapon7DroppedD0Ev
MeleeWeapon::Dropped::~Dropped() {}

// @func 0x006cb9c0 sym=_ZN11MeleeWeaponD1Ev


// @func 0x006cba00 sym=_ZN11MeleeWeaponD0Ev
MeleeWeapon::~MeleeWeapon() {}

// @func 0x006cba40
void MeleeWeapon::vf_70() { if (field_878) vf_670(); else vf_58(); }

// @func 0x006cba60
bool MeleeWeapon::vf_660() { return !(m_748&16); }

// @func 0x006cba70
I32 MeleeWeapon::vf_740() { return field_864; }

// @func 0x006cba80
I32 MeleeWeapon::vf_748() { return field_868; }

// @func 0x006cba90
I32 MeleeWeapon::vf_750() { return field_86c; }

// @func 0x006cbaa0
bool MeleeWeapon::vf_768() { return true; }

// @func 0x006cbab0
bool sub_06cbab0(Process* p,void* result)
{
    static U32 id=0x13864199;
    auto obj=sub_07d3a90(p);
    if (!obj) return false;
    auto holder=[&]() { return Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(obj,0x3e0),at<U32>(obj,0x3e8)); };
    if (!holder() || !sub_049c950(holder()) || obj->vf_260()!=id) return false;
    *(Process**)result=p;
    return true;
}

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x006cbc40 sym=_GLOBAL__sub_I_melee_weapon.cpp
struct Unk_Init686 {
    Unk_Init686() {
        static const char name[]="MeleeWeapon";
        g_1610670=0;
        auto id=StringToStringId(name,true);
        sub_0beb8e0(&g_16106d0,(void*)name,id,MeleeWeapon_TypeFactory,0x10000,StringToStringId("ProcessWeaponBase",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_16106d0,g_1520448);
        sub_001b9a0(&g_1610760,name,"Active",MeleeWeapon::Active::StateFactory,StringToStringId("Active",true),6);
        sub_001b9a0(&g_1610780,name,"Dropped",MeleeWeapon::Dropped::StateFactory,StringToStringId("Dropped",true),6);
        g_16107a8=g_16107c0={nullptr,0,0,-1,-1};
    }
} s_init686;
}  // namespace

static __m128 meleeUnit(__m128 v,__m128 fallback)
{
    return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),fallback);
}

// @func 0x006c9800
void MeleeWeapon::vf_350()
{
    ProcessWeaponBase::vf_350();
    auto character=sub_07be670(Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(this,0x3e0),at<U32>(this,0x3e8)));
    if (!character || slot<void*>(character,0x720)!=this) return;
    auto ac=sub_07dcc00(this);
    if (!ac) return;
    auto cache=(Unk_AnimDataSub28*)sub_09f88d0(ac);
    if (!cache) return;
    auto root=sub_09f6a80(cache,(U32)0);
    auto offset=UnkQ_Rotate(root[1].m,_mm_setr_ps(0,0,.85f,0));
    Unk_Vec4 positions[3]={root[0].m+offset*_mm_set1_ps(.5f),
        root[0].m+offset*_mm_set1_ps(.75f),root[0].m+offset};
    auto casts=job(this,0x760);
    auto old=&at<Unk_Vec4>(this,0x830);
    if (sub_0937210(casts) && (at<U8>(this,0x7a6)&32)) {
        sub_0927f80(casts);
        for (int i=0;i<3;++i) {
            if (!sub_0937810(casts,i,0)) continue;
            auto hit=sub_0937a60(casts,i,0);
            auto obj=sub_0937b40(casts,i,0);
            auto entity=at<Unk_HkRigidBody*>(&obj,0x18);
            if (!entity) continue;
            auto body=(Unk_RigidBodyData*)sub_0904fa0(entity);
            if (!body || !sub_0947730(body)) continue;
            auto normal=sub_0937ab0(casts,i,0);
            auto d=positions[i].m-old[i].m;
            auto dir=meleeUnit(d,normal.m);
            float dt=GetProcessDeltaTime();
            auto vel=dt<0?_mm_setzero_ps():d/_mm_set1_ps(dt);
            auto speed=_mm_sqrt_ps(UnkV_Dot3(vel,vel));
            float scale=slot<RigidBody*>(this,0x658)?sub_0a6ca20(slot<RigidBody*>(this,0x658)):1.f;
            Unk_ImpulseRequest req={};
            req.m_point=hit;
            req.field_10.m=dir;
            req.field_20.m=req.field_30.m=_mm_max_ps(_mm_set1_ps(10),speed*_mm_set1_ps(scale));
            req.field_40.m=_mm_set1_ps(.05f);
            req.field_50.m=_mm_set1_ps(1);
            req.field_60.m=speed;
            if (sub_09477b0(body,&req)) break;
        }
        sub_0937230(casts);
    }
    if (field_860) {
        sub_0936fc0(casts,3,1,0,0,nullptr,0);
        Unk_ProcessHandle self={m_pHandle,field_8c};
        sub_09372e0(casts,0x178a58,0,&self);
        for (int i=0;i<3;++i) {
            sub_0937240(casts,i,&old[i],&positions[i]);
            sub_09372b0(casts,i,.05f);
        }
        sub_09370e0(casts,"",0,"",3);
    }
    memcpy(old,positions,48);
    field_860=true;
}

// @func 0x006cb100
bool sub_06cb100(Unk_16107a8* ref,Unk_Vec4* out)
{
    out->m=_mm_setzero_ps();
    if (ref->body<0 || ref->point<0) return false;
    auto go=(NdGameObject*)Unk_ProcessFromHandle(ref->rec,ref->id);
    if (!go) return false;
    auto composite=at<Unk_CompositeBody*>(go,0x210);
    if (!composite || U32(ref->body)>=at<U32>(composite,0x38)) return false;
    auto data=sub_091a360(composite,ref->body);
    if (!data) return false;
    Locator pose=go->m_boundFrame.GetLocatorWs();
    if (auto obj=sub_07d3a90(go)) {
        auto holder=(NdGameObject*)Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(obj,0x3e0),at<U32>(obj,0x3e8));
        auto sys=holder?sub_07e3df0(holder):nullptr;
        int joint=at<I32>(obj,0x548);
        U8 index=at<U8>(obj,0x544);
        if (!sys || joint==-1 || index==g_115ae20.m_value) pose=obj->m_boundFrame.GetLocatorWs();
        else {
            auto x=sub_09f6c50((Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(obj)),joint);
            auto inv=UnkQ_Conj(x->m_rot.m);
            auto q=at<Unk_Vec4>(obj,0x400).m;
            auto rel=at<Unk_Vec4>(obj,0x3f0).m+UnkQ_Rotate(q,UnkQ_Rotate(inv,-x->m_trans.m));
            auto attach=GetLocator(sys,Unk_AttachIndex(index));
            pose.m_pos.m=attach.m_pos.m+UnkQ_Rotate(attach.m_rot.m,rel);
            pose.m_rot.m=UnkQ_Mul(attach.m_rot.m,UnkQ_Mul(q,inv));
        }
    }
    auto pt=at<Unk_Vec4*>(data,0xf0)[ref->point];
    auto joint=sub_09f6c50((Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(go)),at<U16>(data,0x4fc));
    out->m=pose.m_pos.m+UnkQ_Rotate(pose.m_rot.m,joint->m_trans.m+UnkQ_Rotate(joint->m_rot.m,pt.m));
    return true;
}

U8 g_16107a0,g_1610674,g_16107d8,g_1520420=1,g_152042c=1;
float g_16107dc,g_1520428=.03f,g_1520430=5;
Unk_Vec4 g_1610680,g_16106a0;

// @func 0x006ca3d0
void sub_06ca3d0(MeleeWeapon* p)
{
    if (!g_16107a0 && !g_1520420) return;
    auto holder=Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,0x3e0),at<U32>(p,0x3e8));
    auto player=sub_049c950(holder);
    if (!player) return;
    if (slot<void*>(player,0x720)==p) {
        g_1610674=0;
        return;
    }
    Process* result=nullptr;
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_f8,sub_06cbab0,&result);
    auto other=sub_07dbfd0(result);
    Locator joint;
    if (!other || !sub_06ca360(p,&joint)) return;
    auto world=p->m_boundFrame.GetLocatorWs();
    auto base=world.m_pos.m+UnkQ_Rotate(world.m_rot.m,joint.m_pos.m);
    auto q=UnkQ_Mul(world.m_rot.m,joint.m_rot.m);
    auto dir=Unk_Vehicle::forward(q);
    auto tip=base+dir*_mm_set1_ps(.85f);
    auto oq=other->m_boundFrame.GetLocatorWs().m_rot.m;
    Unk_Vec4 a,b;
    auto resolve=[&](){
        auto first=g_16107a8,second=g_16107c0;
        return sub_06cb100(&first,&a) && sub_06cb100(&second,&b);
    };
    if (!g_16107d8 || !resolve()) {
        g_16107a8={other->m_pHandle,other->field_8c,0,0,25};
        g_16107c0={other->m_pHandle,other->field_8c,0,0,15};
        g_16107d8=resolve();
        if (!g_16107d8) return;
    }
    auto dot=[](__m128 u,__m128 v){return _mm_cvtss_f32(UnkV_Dot3(u,v));};
    auto len2=[&](__m128 v){return dot(v,v);};
    if (len2(base-a.m)>25 || len2(tip-b.m)>25) return;

    // Project the two body points onto the fixed-length segment.
    using Unk_Vehicle::cycle;
    auto right=UnkQ_Rotate(oq,_mm_setr_ps(1,0,0,0));
    auto cross=cycle(right*cycle(-dir)+dir*cycle(right));
    auto alt=meleeUnit(cross,-Unk_Vehicle::forward(oq));
    auto delta=meleeUnit(right-alt*_mm_set1_ps(g_16107dc),_mm_setzero_ps())*_mm_set1_ps(g_1520428);
    a.m+=delta;
    b.m+=delta;
    auto newDir=meleeUnit(b.m-a.m,dir);
    auto span=newDir*_mm_set1_ps(.85f);
    auto saturate=[](float x){return __builtin_fminf(1.f,__builtin_fmaxf(0.f,x));};
    float t=saturate(dot(a.m-base,span)/__builtin_fmaxf(__FLT_MIN__,len2(span)));
    auto goal=base+(a.m-(base+span*_mm_set1_ps(t)));
    if (g_152042c) {
        // Keep the interpolation history in object space.
        auto localA=UnkQ_InvRotate(world.m_rot.m,goal-world.m_pos.m);
        auto localB=UnkQ_InvRotate(world.m_rot.m,goal+span-world.m_pos.m);
        if (!g_1610674) {
            g_1610680.m=localA;
            g_16106a0.m=localB;
            g_1610674=1;
        }
        auto weight=_mm_set1_ps(saturate(g_1520430*at<float>(at<void*>(p,0xb0),0x18)));
        g_1610680.m+=(localA-g_1610680.m)*weight;
        g_16106a0.m+=(localB-g_16106a0.m)*weight;
        goal=world.m_pos.m+UnkQ_Rotate(world.m_rot.m,g_1610680.m);
        auto end=world.m_pos.m+UnkQ_Rotate(world.m_rot.m,g_16106a0.m);
        newDir=meleeUnit(end-goal,newDir);
    }
    if (!g_1520420) return;
    auto deltaQ=sub_0cd1ad0(Unk_Vec4(dir),Unk_Vec4(newDir));
    auto newQ=UnkQ_Mul(deltaQ.m,q);
    Locator out;
    out.m_rot.m=UnkQ_Mul(newQ,UnkQ_Conj(joint.m_rot.m));
    out.m_pos.m=goal+UnkQ_Rotate(out.m_rot.m,-joint.m_pos.m);
    if (__builtin_isfinite(len2(out.m_pos.m))) p->sub_07cdd90(out);
}
