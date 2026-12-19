// t1ps4/src/game/vehicle/horse.cpp, TU 648, 0x666e40..0x66b22f, 86 functions.
// Original path in SetupCollision and rider assertions. Reconstructed by gp9.
// INFERRED: horse-specific fields accessed by byte offsets. The registered
// process size is 0x80000, but the factory at 0x666eb0 allocates 0x740.
#include "unk/game-vehicle.h"
#define UNK_HORSE_CONTROLLERS
#include "unk/vehicle-probes.h"
#include "unk/nd-interactable.h"
#include "unk/startup.h"
#include "unk/assert.h"
using namespace Unk_Vehicle;
#define HORSE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/vehicle/horse.cpp"

alignas(8) U8 g_16015a8[0x90],g_1601638[0x90],g_16016c8[0x90],g_1601758[0x90];
Unk_StateRecord g_1601808;
U32 g_16017f0[6];
U32 g_1601540;
static bool g_1601544;

static inline void* horseAnim(Process* h) { return sub_07dcc00((NdGameObject*)h); }
static inline Locator horseFrame(Process* h) { return at<BoundFrame>(h,0xd0).GetLocatorWs(); }
static inline Process* horseResolve(void* h,int off)
{
    auto& ref=at<Unk_ProcessHandle>(h,off);
    return Unk_ProcessFromHandle(ref.m_pRec,ref.m_id);
}
static inline void horseSet(void* h,int off,Process* obj)
{
    auto& ref=at<Unk_ProcessHandle>(h,off);
    ref.m_pRec=obj ? obj->m_pHandle : nullptr;
    ref.m_id=obj ? obj->field_8c : 0;
}
// The two rider handles at +0x5f0, 16 bytes apart; the slot is zero-extended and scaled in 64 bits
// at every use (mov ecx,esi; shl rcx,4).
static inline Unk_ProcessHandle& horseRiderRef(void* h,U64 slot)
{
    return *(Unk_ProcessHandle*)((U8*)h+0x5f0+slot*16);
}
static inline Process* horseRider(void* h,U64 slot)
{
    auto& ref=horseRiderRef(h,slot);
    return Unk_ProcessFromHandle(ref.m_pRec,ref.m_id);
}
static inline void horseSetRider(void* h,U64 slot,Process* obj)
{
    auto& ref=horseRiderRef(h,slot);
    if (obj) {
        ref.m_pRec=obj->m_pHandle;
        ref.m_id=obj->field_8c;
    } else {
        ref.m_pRec=nullptr;
        ref.m_id=0;
    }
}
static inline Unk_AnimDataSub28* horseJoints(void* data)
{
    return &at<Unk_AnimDataSub28>(data,0x28);
}
void sub_066af90(void*);
void sub_0667050(void*);
I32 sub_0667730(Process*);
void sub_0667880(Process*,Process*);
void sub_0667950(void*,StringId32);
bool sub_06679e0(void*,void*,I32);


// @func 0x00666e40
void* sub_0666e40(void*,void* p) { return p ? p : ::operator new(0x80); }

// @func 0x00666e60
void* sub_0666e60(void*,void* p) { return p ? p : ::operator new(0x10); }

// @func 0x00666e80
void* sub_0666e80(void*,void* p) { return p ? p : ::operator new(0xa0); }

// @func 0x00666ea0
void sub_0666ea0() {}

// @func 0x00666eb0
void* sub_0666eb0(void*,void* p)
{
    if (!p) p=::operator new(0x740);
    sub_0667050(p);
    return p;
}

// @func 0x00666fd0
Process* sub_0666fd0(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,g_1601758) ? p : nullptr;
}

// @func 0x00667010
const Process* sub_0667010(const Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,g_1601758) ? p : nullptr;
}

// @func 0x00667050
void sub_0667050(void* h)
{
    new(h) NdDrawableObject;
    at<void**>(h,0)=vt_014ca758+2;
    memset((U8*)h+0x3ec,0,24);
    sub_066af90((U8*)h+0x408);
    at<U64>(h,0x568)=0;
    horseSet(h,0x598,nullptr);
    at<bool>(h,0x5d0)=false;
    at<Unk_Vec4>(h,0x5e0).m=_mm_setzero_ps();
    horseSet(h,0x5f0,nullptr);
    horseSet(h,0x600,nullptr);
    sub_07ada70((U8*)h+0x610);
    at<void**>(h,0x610)=vt_014cadc8+2;
    at<void**>(h,0x678)=vt_014edf70+2;
    at<U32>(h,0x690)=0;
    memset((U8*)h+0x6a8,0,32);
    at<U32>(h,0x6d8)=0xffffff;
    at<bool>(h,0x6dc)=true;
    at<bool>(h,0x720)=false;
}

// @func 0x00667160
void sub_0667160(NdDrawableObject* h)
{
    at<void**>(h,0)=vt_014ca758+2;
    at<Unk_ProcessStateObj>(h,0x678).Unk_ProcessStateObj::~Unk_ProcessStateObj();
    at<NdInteractControl>(h,0x610).NdInteractControl::~NdInteractControl();
    h->NdDrawableObject::~NdDrawableObject();
}

// @func 0x006671a0
void sub_06671a0(NdInteractControl* c) { c->NdInteractControl::~NdInteractControl(); }

// @func 0x006671b0
void sub_06671b0(NdDrawableObject* h) { sub_0667160(h); sub_0c81050(h); }

// @func 0x00667200
Locator sub_0667200(Process* h,I32)
{
    void* data=at<void*>(horseAnim(h),0x18);
    I16 index=sub_09c78a0(data,0xb2b16599);
    auto v=sub_09f6a80(horseJoints(data),(U32)index);
    return Locator(v[0].m,v[1].m);
}

// @func 0x00667250
I32 sub_0667250(NdDrawableObject* h,Unk_ProcessSpawnInfo* spawn)
{
    at<bool>(h,0x3e0)=sub_08359e0(g_164a780,0x1d13c000);
    if (g_1600e80 && !g_1601544) {
        sub_0a30870(&g_1568970,1);
        g_1601544=true;
    }
    at<void*>(h,0x698)=at<void*>(h,0x6a0)=nullptr;
    at<U8>(h,0x144)|=0x80;
    I32 err=h->NdDrawableObject::vf_60(spawn);
    if (err>0) return err;
    at<U64>(h,0x3e4)=0;
    at<Unk_Vec4>(h,0x570).m=_mm_setr_ps(0,0,0,1);
    slot<void>((U8*)h+0x610,0xb0,h,spawn,0x63e4c921u,0,0);
    err=sub_0667730(h);
    if (err>0) return err;
    auto dir=forward(horseFrame(h).m_rot.m);
    at<float>(h,0x580)=atan2f(dir[0],dir[2]);
    auto full=(SsAnimate*)::operator new(0x170);
    sub_075d510(full,h,0x7339d08c);
    at<void**>(full,0)=vt_014caee0+2;
    at<SsAnimate*>(h,0x588)=full;
    auto simple=new Unk_SsAnimateSimple;
    at<void**>(simple,0)=vt_014caf78+2;
    at<Unk_SsAnimateSimple*>(h,0x590)=simple;
    simple->sub_0770a60(h,0xdc5940a2,true);
    sub_07e0830(h,3);
    sub_0667880(h,h);
    sub_0bee180((Unk_NdGameObject*)h);
    slot<void>(h,0xc8,at<void*>(&g_1769bb0,0xc0));
    void* motion=::operator new(0x150);
    sub_066b230(motion,h);
    at<void*>(h,0x698)=motion;
    sub_0667950(h,0x9cfdd9c9);
    if (auto info=at<void*>(spawn,0x58)) {
        U32 def=0;
        auto val=sub_079ea80(at<Unk_EntityDbTable*>(info,0x68),0xa8b76deb);
        if (val) if (auto key=sub_079eba0(val,&def)) sub_0667950(h,key);
    }
    auto ground=CreateHugGroundController(h,0x27d1f1e0);
    at<void*>(h,0x6a0)=ground;
    at<bool>(ground,0x75e)=true;
    at<void*>(h,0x6b0)=sub_0659e90();
    if (sub_08359e0(g_164a780,0xc2f2eba)) {
        auto controller=at<void*>(h,0x6c0)=sub_0666a80();
        slot<void>(controller,0x10,h);
    }
    if (!at<bool>(h,0x3e0)) {
        auto controller=at<void*>(h,0x6b8)=sub_0664d70();
        slot<void>(controller,0x10,h);
    }
    if (auto ac=horseAnim(h)) {
        bool flag=at<bool>(h,0x3e0);
        at<bool>(sub_09f9630(ac),0x70)=flag;
    }
    if (!at<bool>(h,0x3e0)) {
        sub_07e65a0(h,~0u,(U64)sub_06679e0);
        if (auto nav=at<void*>(h,0x260)) {
            at<U8>(nav,0x20)=sub_0062a50();
            sub_07e0100(h,true);
        }
    }
    at<U64>(h,0x6e4)=0;
    at<bool>(h,0x6e0)=false;
    return 0;
}

// @func 0x00667730
I32 sub_0667730(Process* h)
{
    auto cfg=(U32*)LookupPointer(0x6d849793);
    RECON_ASSERTF(cfg,"pHorseCollision",HORSE_FILE,"SetupCollision",0x496,"Failed to find horse collision settings.");
    alignas(32) U8 params[0x80]={};
    at<Process*>(params,0)=h;
    at<U32>(params,0x10)=2;
    at<U32>(params,0x14)=*cfg;
    at<void*>(params,0x48)=cfg;
    at<float>(params,0x50)=1;
    at<float>(params,0x54)=-1;
    params[0x59]=params[0x5c]=params[0x70]=1;
    I32 err=slot<I32>(h,0x380,params);
    if (err>0) return err;
    auto body=at<void*>(h,0x210);
    if (!body) return 0xcf60005;
    sub_091dd60(body,3);
    sub_091c500(body,2);
    sub_091e0a0((Composite939*)body,0x10000);
    return 0;
}

// @func 0x00667880
void sub_0667880(Process* h,Process* owner)
{
    if (!owner) owner=h;
    // Q14: the handle form (record tested first, the store selected once) gives 0x6678a0..0x667934.
    if (owner!=Unk_ProcessFromHandle(at<Unk_ProcessHandle>(h,0x598))) {
        Unk_ProcessHandleRec* rec=nullptr;
        U32 id=0;
        if (owner) {
            rec=owner->m_pHandle;
            id=owner->field_8c;
        }
        auto& ref=at<Unk_ProcessHandle>(h,0x598);
        ref.m_pRec=rec;
        ref.m_id=id;
    }
}

// @func 0x00667950
void sub_0667950(void* h,StringId32 id)
{
    auto settings=at<void*>(h,0x6c8)=(void*)LookupPointer(id);
    RECON_ASSERTF(settings,"m_moveSettings != NULL",HORSE_FILE,"SetMoveSettings",0x5ce,"Invalid Horse move settings: %s","");
}

// @func 0x006679e0
bool sub_06679e0(void*,void*,I32 mode) { return mode==1; }

// @func 0x006679f0
U32 sub_06679f0(NdDrawableObject* h,U64 a,U64 b) { return h->NdDrawableObject::vf_5e0(a,b); }

// @func 0x00667a00
void sub_0667a00(NdGameObject* h)
{
    if (auto ground=at<void*>(h,0x6a0)) slot<void>(ground,8);
    h->NdGameObject::vf_158();
}

// @func 0x00667a30
void sub_0667a30(Process* h)
{
    RECON_ASSERT(horseAnim(h),"GetAnimControl()",HORSE_FILE,"SetupAttachSystem",0x1a7);
    bool ok=sub_0a04ea0((Unk_AttachSystem*)sub_07e05f0(h),0x71eea63a,0);
    RECON_ASSERT(ok,"ret",HORSE_FILE,"SetupAttachSystem",0x1a9);
}

// @func 0x00667ad0
float sub_0667ad0(Process* h)
{
    auto l=sub_09fad80(horseAnim(h));
    if (l) if (auto i=sub_09fbd30(l)) return i->sub_09e2e50();
    return 0;
}

// @func 0x00667b10
float sub_0667b10(Process* h) { return sub_09df4d0(sub_09fad80(horseAnim(h)),0x400000000ULL,2); }

// @func 0x00667b40
void sub_0667b40(Process* h) { at<SsAnimate*>(h,0x588)->sub_075f690(1); }

// @func 0x00667b60
// Returns bool (callers test al; player-ride-horse.cpp declares it bool); the slot returns bool
// too: the call is not a tail call [V 0x667b73].
bool sub_0667b60(Process* h)
{
    auto c=at<void*>(h,0x6c0);
    return c ? slot<bool>(c,0x30) : false;
}

Process* sub_06682d0(void*,U32);
void sub_06683a0(Process*);
static inline void horseLayer(Process* h,void* anim,bool extended)
{
    if (!anim) return;
    auto layer=sub_09f9d20(anim,0xf21d91d2);
    if (!layer) {
        layer=(Unk_AnimSimpleLayer*)sub_09f9c90(anim,0xf21d91d2);
        if (!extended) sub_09f5190((AnimLayer*)layer,0);
    }
    if (!layer) return;
    if (!extended) {
        auto rider=sub_06682d0(h,0);
        bool show=rider && sub_0bebb00((Unk_TypeRecord*)rider->field_38,0x179bf7e7);
        if (!show) {
            rider=sub_06682d0(h,1);
            show=rider && sub_07e1a90((NdGameObject*)rider)==0x75a8398c;
        }
        if (!show || !sub_09f99e0(anim,0x382a9fc) || at<I32>(h,0x3e4)==1) {
            sub_09f5120((AnimLayer*)layer, 0, .5f, 1);
            return;
        }
    }
    if (!sub_09b5ef0(layer)) {
        if (!extended) sub_09f5120((AnimLayer*)layer, 1, .5f, 1);
        Unk_AnimSimplePlayParams params;
        if (!extended) params.m_08=.5f;
        sub_09e1050(layer,0x382a9fc,&params);
    }
}

// @func 0x00667b80
void sub_0667b80(NdGameObject* h)
{
    if (g_1600e80) g_15f5110[0x71]=1;
    if ((at<U8>(h,0x41)&0x40) && !g_15dee08[0x32]) {
        auto fn=(Unk_ScriptLambda*)LookupPointerOrDefault(0xc6bfc348,nullptr);
        if (fn) {
            Unk_ScriptValue arg;
            arg.m_u64=at<U32>(h,0xa8);
            Unk_ScriptEvalChecked(fn,0xc6bfc348,1,&arg);
        }
    }
    ++at<U32>(h,0x6d8);
    if (at<U8>(h,0x6e0)) --at<U8>(h,0x6e0);
    bool extended=at<bool>(h,0x3e0);
    horseLayer(h,horseAnim(h),extended);
    at<Unk_SsAnimateSimple*>(h,0x590)->sub_0772640(h);
    at<Locator>(h,0x5b0)=horseFrame(h);
    at<bool>(h,0x5d0)=true;
    if (at<void*>(h,0x260)) sub_07e0100(h,true);
    if (auto c=at<void*>(h,0x6c0)) slot<void>(c,0x20);
    if (auto c=at<void*>(h,0x6b8)) slot<void>(c,0x18);
    auto motion=at<void*>(h,0x698);
    if (at<I32>(h,0x3e4)==1) sub_066d4a0(motion);
    else {
        sub_066b5a0(motion);
        sub_066e700(h);
    }
    if (auto c=at<void*>(h,0x6b8)) slot<void>(c,0x20);
    if (auto c=at<void*>(h,0x6c0)) {
        auto pose=horseFrame(h);
        slot<void>(c,0x28,&pose);
    }
    slot<void>((U8*)h+0x610,0x20,h);
    sub_066d660(h);
    if (auto c=at<void*>(h,0x6b0)) {
        auto pose=horseFrame(h);
        float pitch=slot<float>(c,0x18,&pose);
        if (auto ac=horseAnim(h))
            if (auto data=sub_09fa7b0(ac)) at<float>(data,0x98)=pitch;
    }
    sub_06683a0(h);
    auto rider=horseResolve(h,0x5f0);
    if (rider && Unk_TypeRecordIsA(rider->field_38,&g_1645530) && slot<bool>(rider,0x6c0))
        sub_0667880(h,h);
}

// @func 0x006682d0
Process* sub_06682d0(void* h,U32 i)
{
    // Q14: a result variable gives the shared NULL return of the original (0x66837f).
    Process* p=horseRider(h,i);
    Process* r=nullptr;
    if (p && Unk_TypeRecordIsA(p->field_38,g_156feb0)) r=p;
    return r;
}

// @func 0x00668390
bool sub_0668390(Process* h) { return at<I32>(h,0x3e4)==1; }

// @func 0x006683a0
void sub_06683a0(Process* h)
{
    auto info=sub_0669480(h);
    if (!info || at<bool>(info,0x1c)) return;
    for (int i=0;i<2;++i) {
        if (auto p=sub_06691a0(h,i))
            slot<void>(at<void*>(p,0x1180),0xc8,at<U32>(info,0x14),i);
        if (auto p=sub_06682d0(h,i)) {
            auto c=at<void*>(at<void*>(at<void*>(p,0x610),8),0x78);
            slot<void>(c,0xa0,at<U32>(info,0x18));
        }
    }
}

// @func 0x006685a0
U32 sub_06685a0(Process* h)
{
    auto c=at<void*>(h,0x6b8);
    return c ? slot<U32>(c,0x28) : 0x5a329348;
}

// @func 0x006685c0
void sub_06685c0(NdDrawableObject* h)
{
    at<SsAnimate*>(h,0x588)->sub_075f690(0);
    auto before=horseFrame(h);
    Locator after;
    sub_09e6720(sub_09fad80(horseAnim(h)),&before,&after,1);
    auto q=after.m_rot.m;
    auto sq=q*q;
    auto pair=sq+_mm_permute_ps(sq,0x39);
    after.m_rot.m=q*UnkV_RsqrtNR(UnkV_Splat0(pair+_mm_permute_ps(pair,0x4e)));
    auto pos=after.m_pos;
    auto& previous=at<Unk_Vec4>(h,0x5b0);
    if (!sub_0668390(h) && at<bool>(h,0x5d0))
        after.m_pos=sub_066d5e0(at<void*>(h,0x698),&previous,&pos);
    at<Unk_Vec4>(h,0x5e0).m=after.m_pos.m-pos.m;
    h->sub_07cdd90(at<bool>(h,0x720) ? at<Locator>(h,0x700) : after);
    at<bool>(h,0x720)=false;
    at<Unk_Vec4>(h,0x570).m=UnkQ_Mul(UnkQ_Conj(before.m_rot.m),after.m_rot.m);
    h->NdDrawableObject::vf_340();
    if (at<bool>(h,0x5d0)) {
        auto delta=after.m_pos.m-previous.m;
        auto dist=UnkV_SafeSqrt(UnkV_Dot3(delta,delta));
        at<float>(h,0x3ec)=dist[0]/__builtin_fmaxf(.00001f,at<float>(sub_0a74fc0(),0x18));
    }
}

static inline void horseReins(void* data,__m128 goal,int line)
{
    I16 index=sub_09c78a0(data,0x2eaa27ce);
    if (line) {
        RECON_ASSERTF(index!=-1,"horseReinsJoint != -1",HORSE_FILE,"PostAnimBlending_Async",
                      line,"Could not find horse 'reins' joint");
    } else if (index<0) return;
    auto joints=horseJoints(data);
    Unk_Vec4 delta=goal-sub_09f6a80(joints,(U32)index)->m;
    sub_09f7830(joints,index,&delta);
}

static inline bool horseRiderPose(Process* rider)
{
    static const U32 ids[]={
        0x9d8f66eb,0x740d1fe4,0x69aa090f,0x07ccdcb0,0x7753a7ca,0x108bbf86,0x814ff879,0x6182af3b,
        0x17b25925,0x9a6aff03,0x72bf287a,0x8bd1093c,0xfb4e7246,0xecd32475,0x9c4c5f0f
    };
    U32 pose=sub_07e1a90((NdGameObject*)rider);
    for (U32 id:ids) if (pose==id) return true;
    return false;
}

static inline Process* horseReinsRider(Process* h)
{
    auto rider=sub_06682d0(h,0);
    if (rider && horseRiderPose(rider)) return rider;
    rider=sub_06682d0(h,1);
    if (!rider || sub_07e1a90((NdGameObject*)rider)!=0x75a8398c) return nullptr;
    auto ac=horseAnim(rider);
    auto layer=ac ? sub_09fad80(ac) : nullptr;
    auto state=layer ? sub_09fbd50(layer) : nullptr;
    return state && state->sub_09e2e50()>.83f ? rider : nullptr;
}

// @func 0x00668870
void sub_0668870(NdGameObject* h)
{
    h->NdGameObject::vf_348();
    if (auto c=at<void*>(h,0x6a8)) {
        auto pose=horseFrame(h);
        slot<void>(c,0x18,&pose);
        c=at<void*>(h,0x6a8);
        slot<void>(c,0x20,at<void*>(horseAnim(h),0x18));
    }
    U32* binding=&at<U32>(h,at<U8>(h,0x6e0) ? 0x6ec : 0x6e4);
    if (binding[0]) {
        auto obj=sub_07dbfd0(sub_0a7a3d0(&g_1769bb0,binding[0]));
        if (obj) if (auto ac=horseAnim(obj)) {
            auto data=at<void*>(ac,0x18);
            I16 index=sub_09c78a0(data,binding[1]);
            if (index>=0) {
                auto pos=sub_09f6a80(horseJoints(data),(U32)index)->m;
                horseReins(at<void*>(horseAnim(h),0x18),pos,0x3b1);
                return;
            }
        }
    }
    if (auto rider=horseReinsRider(h)) {
        auto offset=sub_0bebb00((Unk_TypeRecord*)rider->field_38,0x179bf7e7)
            ? _mm_setr_ps(-.02f,-.085f,-.05f,-.085f) : _mm_setr_ps(-.031f,-.025f,.017f,-.025f);
        auto saddle=sub_0667200(h,0);
        auto frame=horseFrame(rider);
        Locator hand(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
        if (auto ac=horseAnim(rider)) {
            auto data=at<void*>(ac,0x18);
            I16 index=sub_09c78a0(data,0x81dc7b7e);
            if (index>=0) {
                auto j=sub_09f6a80(horseJoints(data),(U32)index);
                hand=Locator(j[0].m,j[1].m);
            }
        }
        if (auto ac=horseAnim(h)) {
            auto local=inverseRotate(frame.m_rot.m,point(hand,offset).m-frame.m_pos.m);
            horseReins(at<void*>(ac,0x18),point(saddle,local).m,0);
        }
    }
    if (auto rider=sub_06691a0(h,0)) {
        auto ac=horseAnim(h);
        auto ctrl=at<void*>(rider,0x1180);
        auto data=at<void*>(ac,0x18);
        auto offset=slot<Unk_Vec4*>(ctrl,0xe0)->m;
        auto goal=offset+sub_0667200(h,0).m_pos.m;
        if (slot<bool>(ctrl,0xa0) || slot<bool>(ctrl,0xa8) || slot<bool>(ctrl,0x68)) return;
        auto simple=at<void*>(h,0x590);
        if (!simple || !(at<U8>(simple,0x34)&2)) horseReins(data,goal,0x3de);
    }
}

// @func 0x006691a0
Character* sub_06691a0(Process* h,I32 index)
{
    auto p=horseRider(h,(U32)index);
    return p && at<U32>(p,0x30)==0xa5a63e9b ? (Character*)p : nullptr;
}

// @func 0x00669240
void sub_0669240(NdGameObject* h) { h->NdGameObject::vf_350(); }

// @func 0x00669250
void sub_0669250(NdDrawableObject* h,I64 delta,uintptr_t lo,uintptr_t hi)
{
    auto move=[&](int off,int method) {
        auto& ptr=at<void*>(h,off);
        if (!ptr) return;
        if (off==0x698) sub_066d270(ptr,delta,lo,hi);
        else slot<void>(ptr,method,delta,lo,hi);
        relocate(ptr,delta,lo,hi);
    };
    move(0x6a0,0);
    move(0x698,0);
    move(0x6a8,0x10);
    move(0x6b0,0x10);
    move(0x6c0,0x18);
    move(0x6b8,0x38);
    slot<void>((U8*)h+0x610,0x18,delta,lo,hi);
    relocate(at<void*>(h,0x588),delta,lo,hi);
    relocate(at<void*>(h,0x418),delta,lo,hi);
    if (auto simple=at<Unk_SsAnimateSimple*>(h,0x590)) {
        simple->sub_0770ae0();
        relocate(at<void*>(h,0x590),delta,lo,hi);
    }
    h->NdDrawableObject::vf_10(delta,lo,hi);
}

// @func 0x00669480
void* sub_0669480(Process* h)
{
    auto fallback=(void*)LookupPointer(0x5eea2d1f);
    auto layer=sub_09fa100(horseAnim(h),0x7339d08c);
    auto state=layer ? sub_09fbd70(layer) : nullptr;
    auto data=state ? at<void*>((void*)state,0x58) : nullptr;
    return data ? data : fallback;
}


// @func 0x006694e0
void sub_06694e0(NdGameObject* h,void* entry)
{
    auto type=sub_0a0c2a0(at<void*>(entry,8));
    if (type==0x73813f32 || type==0x861f7f79) h->NdGameObject::vf_2f8((U64)entry);
    auto tag=sub_0a0c330(at<void*>(entry,8),0xb726ce12);
    int index=0;
    if (tag) switch (sub_09d4640(tag)) {
    case 0x834c9e87: index=1; break;
    case 0xb5efe720: index=2; break;
    case 0xe9655ba8: index=3; break;
    }
    U64 material=at<U64>(at<void*>(h,0x6a0),0x108+index*0xe0);
    Unk_EffInfo effect;
    slot<void>(at<void*>(h,0x160),0x38,&effect,entry,h,&material,0,0,h,0,0,0,0);
    slot<void>(at<void*>(h,0x160),0x40,&effect);
    U32 noise=at<I32>(h,0x3e8)>3 ? 0x31e67e26 : 0x3c29fb0e;
    auto pos=horseFrame(h).m_pos;
    sub_01d0bb0(noise,&pos,h,(U8)material,1);
    if (auto rider=sub_06691a0(h,0)) {
        pos=horseFrame(h).m_pos;
        sub_01d0bb0(noise,&pos,(Process*)rider,(U8)material,1);
    }
}

// @func 0x00669700
float sub_0669700() { return g_1520678; }

// @func 0x00669710
void sub_0669710(Process* h,Character* rider,I32 mode)
{
    if (!mode && horseResolve(h,0x5f0)) sub_0667880(h,h);
    horseSetRider(h,(U32)mode,(Process*)rider);
    auto other=sub_06682d0(h,sub_06682d0(h,0) ? 0 : 1);
    if (other) if (auto body=at<void*>(other,0x210)) sub_091dd60(body,5);
}

// @func 0x00669a80
void sub_0669a80(Process* h,Process* rider,U32 mode)
{
    horseSetRider(h,mode,rider);
    if (rider && (sub_06691a0(h,1) || sub_06691a0(h,0)))
        if (auto body=at<void*>(rider,0x210)) sub_091dd60(body,5);
}

// @func 0x00669c00
void sub_0669c00(Process* h,I32 state)
{
    at<I32>(h,0x3e4)=state;
    if (!state) at<I32>(h,0x3e8)=0;
}

// @func 0x00669c20
void sub_0669c20(NdDrawableObject* h,Unk_Event* event)
{
    auto motion=at<void*>(h,0x698);
    if (motion && sub_066cde0(motion,event)) return;
    struct { void** table; Process* horse; } controller={vt_014caf98+2,h};
    auto ctrl=(Unk_SsAnimateController*)&controller;
    switch (event->m_message) {
    case 0x156e8c9d:
        if (event->m_numParams==1)
            if (auto frame=(BoundFrame*)sub_0becb50(event->m_params)) {
                at<Locator>(h,0x700)=frame->GetLocatorWs();
                at<bool>(h,0x720)=true;
            }
        return;
    case 0xc05667c7:
        if (event->m_numParams==1) at<U8>(h,0x6dc)=at<U8>(event,0x28);
        return;
    case 0x44ccef5a:
        if (event->m_numParams==1)
            if (auto binding=(U32*)sub_0becb50(event->m_params)) {
                at<U32>(h,0x6ec)=binding[0];
                at<U32>(h,0x6f0)=binding[1];
                at<U8>(h,0x6e0)=2;
            }
        return;
    case 0xf946d2c9: sub_07613d0(event,ctrl); return;
    case 0x05516acb: sub_0761320(event,ctrl); return;
    case 0x269cfceb: sub_07612c0(event,ctrl); return;
    case 0x48582245: sub_0761030(event,ctrl); break;
    case 0xaf4a581f: sub_0760cc0(event,ctrl); break;
    case 0x09a3f435: HandleEventAnimate(event,ctrl); break;
    case 0xd9cb0c6d: sub_0760a30(event,ctrl); break;
    case 0x8c87ce3f: sub_0760e40(event,ctrl); break;
    default: h->NdDrawableObject::vf_78(event); return;
    }
    if (!at<U8>(event,0x18)) TryHandleEvent(event,ctrl);
}

// @func 0x00669ee0
void sub_0669ee0(Process*) {}

// @func 0x00669ef0
bool sub_0669ef0(Process* h) { return at<bool>(h,0x3e0); }

// @func 0x00669f00
I32 sub_0669f00(Process*,void* ac)
{
    I32 result=sub_09f8fa0(ac,0x18446bf8);
    if (result>0) return result;
    U32 ids[]={0x76655cc5,0xeb87513f};
    Unk_AnimStateLayerParams params;
    sub_09f8590(&params);
    params.m_08=1;
    params.m_0c=5;
    // Q14: m_10 written as two dwords (one 16-byte constant store with m_08/m_0c at 0x669f56),
    // and the count stored before the pointer (0x669f5b).
    at<U32>(&params,0x10)=0x40;
    at<U32>(&params,0x14)=0x20000;
    at<U32>(&params,0x30)=2;
    at<U64>(&params,0x28)=(U64)ids;
    at<U8>(&params,0x34)=1;
    sub_09f8b50(ac,0x7339d08c,&params);
    sub_09f8a20(ac,0xf21d91d2,1,15,2);
    sub_09f8a20(ac,0xdc5940a2,2,16,2);
    I32 status=sub_09f9160(ac,0);
    return status>0 ? status : 0;
}

// @func 0x00669fd0
void sub_0669fd0(Process* h) { sub_066d550(at<void*>(h,0x698)); }

// @func 0x00669fe0
Unk_Vec4 sub_0669fe0(Process* h) { return at<Unk_Vec4>(at<void*>(h,0x698),0x110); }

// @func 0x0066a000
float sub_066a000(Process* h)
{
    auto v=sub_0669fe0(h).m;
    // Q14: Dot3P reproduces the original's add operand order.
    return UnkV_SafeSqrt(UnkV_Dot3P(v,v))[0];
}

// @func 0x0066a070
Unk_Vec4 sub_066a070(Process* h)
{
    auto m=at<void*>(h,0x698);
    return at<Unk_Vec4>(m,0x120).m*_mm_set1_ps(at<float>(m,0x130));
}

// @func 0x0066a090
float sub_066a090(void* h) { return at<float>(at<void*>(h,0x698),0x130); }

// @func 0x0066a0a0
float sub_066a0a0(Process* h)
{
    auto c=at<void*>(h,0x6b8);
    return c ? slot<float>(c,0x30) : 0;
}

// @func 0x0066a0c0
void* sub_066a0c0(Process* h) { return at<U32>(h,0x6d8)<3 ? at<void*>(h,0x6d0) : at<void*>(h,0x6c8); }

// @func 0x0066a0e0
void sub_066a0e0(Process* h,U32 id)
{
    auto settings=at<void*>(h,0x6d0)=(void*)LookupPointer(id);
    RECON_ASSERTF(settings,"m_requestedMoveSettings != NULL",HORSE_FILE,"RequestMoveSettings",0x5d5,
                  "Invalid Horse move settings: %s","");
    at<U32>(h,0x6d8)=0;
}

// @func 0x0066a170
Unk_Vec4 sub_066a170(Process* h,Unk_ProcessHandleRec* rec,U32 id)
{
    auto a=point(horseFrame(h),_mm_setr_ps(.3f,1.5f,0,1.5f));
    auto b=point(horseFrame(h),_mm_setr_ps(-.3f,1.5f,0,1.5f));
    auto p=rec && id ? rec->m_pProcess : nullptr;
    auto s=p && p->field_8c==id ? (ProcessSnapshot*)p->field_80 : nullptr;
    if (!s || !sub_0a73a90(s) || !Unk_TypeRecordIsA(at<void*>(s,8),sub_07dc960())) s=nullptr;
    // The image still reads snapshot + 0x60 when validation fails.
    auto origin=at<BoundFrame>(s,0x60).GetLocatorWs().m_pos.m;
    auto da=a.m-origin,db=b.m-origin;
    bool first=da[0]*da[0]+da[2]*da[2] < db[0]*db[0]+db[2]*db[2];
    horseFrame(h);
    return first ? a : b;
}

// @func 0x0066a3a0
Unk_ProcessStateObj* sub_066a3a0(const Unk_StateRecord* rec,void*)
{
    auto state=(Unk_ProcessStateObj*)::operator new(0x18);
    at<void**>(state,0)=vt_014cafd8+2;
    state->m_pRecord=rec;
    return state;
}

// @func 0x0066a3d0
bool sub_066a3d0(Process* h) { return sub_0a802a0(h,&g_1601808); }

static inline bool horseBusy(Process* h,int index)
{
    auto p=sub_06682d0(h,index);
    if (!p) return false;
    auto ctx=at<void*>(p,0x610);
    if (!ctx) return false;
    auto ctrl=at<void*>(at<void*>(ctx,8),0x78);
    return ctrl && slot<bool>(ctrl,0xc0);
}
static inline bool horseTarget(Process* h,Process* other)
{
    auto player=sub_049c950(other);
    if (!player) return false;
    auto ctrl=at<void*>(player,0x1180);
    return ctrl && slot<Process*>(ctrl,0x88)==h;
}

// @func 0x0066a3e0
I32 sub_066a3e0(NdInteractControl*,Process* obj,Unk_ProcessHandleRec* rec,U32 id)
{
    auto h=sub_0666fd0(obj);
    RECON_ASSERT(h,"pSelf",HORSE_FILE,"DetermineAvailability",0x613);
    bool target=horseTarget(h,Unk_ProcessFromHandle(rec,id));
    bool first=horseBusy(h,0);
    bool second=horseBusy(h,1);
    return at<U8>(h,0x6dc) && target && !first && !second;
}

// @func 0x0066a6d0
I32 sub_066a6d0(NdInteractControl*,Process*,Unk_Vec4* out,I32 capacity)
{
    int n=0;
    if (capacity>0) out[n++].m=_mm_setr_ps(.25f,1.5f,0,1.5f);
    if (capacity>n) out[n++].m=_mm_setr_ps(-.25f,1.5f,0,1.5f);
    return n;
}
static inline bool horseOffSide(Process* h,Process* p)
{
    auto from=horseFrame(p);
    auto pose=horseFrame(h);
    auto delta=from.m_pos.m-pose.m_pos.m;
    auto sq=delta*delta;
    auto pairs=sq+_mm_permute_ps(sq,0x39);
    auto len2=UnkV_Splat0(pairs+_mm_permute_ps(pairs,0x4e));
    auto dir=UnkV_NormalizeOr(delta,len2,_mm_setzero_ps());
    auto right=rotate(pose.m_rot.m,_mm_setr_ps(1,0,0,0));
    float side=UnkV_Dot3(dir,right)[0];
    return side>-.6f && side<.6f;
}

// @func 0x0066a710
void sub_066a710(NdInteractControl* ctrl,Process* obj,Process* other,bool,bool force)
{
    auto h=sub_0666fd0(obj);
    RECON_ASSERT(h,"pSelf",HORSE_FILE,"DrawInteractHudIcon",0x63c);
    if (!at<U8>(h,0x6dc) || !horseTarget(h,other)) return;
    bool hide=!other || !h || force || horseOffSide(h,other);
    auto availability=ctrl->vf_08(obj,other ? other->m_pHandle : nullptr,other ? other->field_8c : 0);
    ctrl->vf_b8(h,other,hide,availability,false);
}

// @func 0x0066a990
void sub_066a990(NdInteractControl*,Process* obj,Process* other)
{
    auto h=sub_0666fd0(obj);
    RECON_ASSERT(h,"pSelf",HORSE_FILE,"RequestInteract",0x64e);
    if (!h || !other || horseOffSide(h,other)) return;
    Unk_BoxedValue out,a={},b={},c={},d={};
    sub_0a71ca0(&out,h->m_pHandle,h->field_8c,0x4825a9f1,other->m_pHandle,other->field_8c,&a,&b,&c,&d);
}

// @func 0x0066abe0
__m128 sub_066abe0(NdInteractControl* ctrl,const void* a,const void* b) { return ctrl->vf_c8(a,b,true); }

// @func 0x0066ac00
void sub_066ac00(NdInteractControl* c) { c->NdInteractControl::~NdInteractControl(); sub_0c81050(c); }

// @func 0x0066ac20
NdInteractControl* sub_066ac20(Process* h) { return &at<NdInteractControl>(h,0x610); }

// @func 0x0066ac30
bool sub_066ac30() { return true; }

// @func 0x0066ac40
void sub_066ac40(SsAnimate* a) { a->SsAnimate::~SsAnimate(); }

// @func 0x0066ac50
void sub_066ac50(SsAnimate* a) { a->SsAnimate::~SsAnimate(); sub_0c81050(a); }

// @func 0x0066ac70
void* sub_066ac70(SsAnimate* a)
{
    auto ac=horseAnim(a->GetOwner());
    RECON_ASSERT(ac,"pAnimControl",HORSE_FILE,"HookGetScriptInfo",0x78);
    return (U8*)sub_09fa7b0(ac)+0x50;
}

// @func 0x0066ace0
const void* sub_066ace0(SsAnimate*,bool) { return nullptr; }

// @func 0x0066acf0
U32 sub_066acf0(SsAnimate* a,U32,bool b)
{
    RECON_ASSERT(a->sub_075d7d0()==0x7339d08c,"false",HORSE_FILE,"HookGetPluggableStateId",0x8c);
    return b ? 0x947b928d : 0x7636db49;
}

// @func 0x0066ad50
void sub_066ad50(SsAnimate* a)
{
    a->sub_075fcd0();
    at<I32>(a->GetOwner(),0x3e4)=1;
}

// @func 0x0066ad80
void sub_066ad80(SsAnimate* a)
{
    sub_0669c00(a->GetOwner(),0);
    a->sub_075fea0();
}

// @func 0x0066adb0
void sub_066adb0(SsAnimate*) {}

// @func 0x0066adc0
bool sub_066adc0(SsAnimate* a) { return sub_0668390(a->GetOwner()); }

// @func 0x0066ade0
void sub_066ade0(Unk_SsAnimateSimple* a) { a->Unk_SsAnimateSimple::~Unk_SsAnimateSimple(); }

// @func 0x0066adf0
void sub_066adf0(Unk_SsAnimateSimple* a) { a->Unk_SsAnimateSimple::~Unk_SsAnimateSimple(); sub_0c81050(a); }

// @func 0x0066ae10
void sub_066ae10(void* c) { sub_0c81050(c); }

// @func 0x0066ae20
Process* sub_066ae20(void* c) { return at<Process*>(c,8); }

// @func 0x0066ae30
void sub_066ae30(void*,Unk_SsAnimateIndices* out)
{
    out->m_fullBody=0;
    out->m_layer2First=0;
    out->m_layer2Last=1;
    out->m_layer1First=1;
    out->m_layer1Last=2;
}

// @func 0x0066ae50
SsAnimate* sub_066ae50(void* c,I32 index)
{
    RECON_ASSERT(at<void*>(c,8),"m_pHorse",HORSE_FILE,"GetController",0xcf);
    return !index ? at<SsAnimate*>(at<void*>(c,8),0x588) : nullptr;
}

// @func 0x0066aeb0
Unk_SsAnimateSimple* sub_066aeb0(void* c,I32 index)
{
    RECON_ASSERT(at<void*>(c,8),"m_pHorse",HORSE_FILE,"GetSimpleController",0xd5);
    return index==1 ? at<Unk_SsAnimateSimple*>(at<void*>(c,8),0x590) : nullptr;
}

// @func 0x0066af10
void sub_066af10(Unk_ProcessStateObj* s) { s->Unk_ProcessStateObj::~Unk_ProcessStateObj(); }

// @func 0x0066af20
void sub_066af20(Unk_ProcessStateObj* s) { s->Unk_ProcessStateObj::~Unk_ProcessStateObj(); sub_0c81050(s); }

// @func 0x0066af40
void sub_066af40(Unk_ProcessStateObj*) { sub_07e9990(); }

// @func 0x0066af50
void sub_066af50(Unk_ProcessStateObj*) {}

// @func 0x0066af60
void sub_066af60(NdDrawableObject::Active* s)
{
    slot<void>(s->m_pOwner,0x658);
    s->NdDrawableObject::Active::Update();
}

// @func 0x0066af90
void sub_066af90(void* p)
{
    memset(p,0,12);
    memset((U8*)p+0x10,0,0x14c);
    at<void*>(p,0x10)=(U8*)p+0x1c;
    at<U32>(p,0x18)=40;
}
static inline void registerHorseType(U8* mem,const char* name,const char* base,
                                     Unk_TypeCreateFn create,I64 size)
{
    U32 id=StringToStringId(name,true);
    U32 parent=StringToStringId(base,true);
    sub_0beb8e0((Unk_TypeRecord*)mem,(void*)name,id,create,size,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,mem,g_1520448);
}

// @func 0x0066b040
void sub_066b040()
{
    g_1601540=0;
    registerHorseType(g_16015a8,"AnimHorseInfo","AnimActorInfo",sub_0666e40,0x80);
    registerHorseType(g_1601638,"AnimHorseInstanceInfo","AnimInstanceInfo",sub_0666e60,0x10);
    registerHorseType(g_16016c8,"AnimHorseTopInfo","AnimSyncTopInfo",sub_0666e80,0xa0);
    registerHorseType(g_1601758,"Horse","NdDrawableObject",sub_0666eb0,0x80000);
    const U32 gait[]={0xc80c94ea,0x3c29fb0e,0x45084d87,0xd12b2964,0x31e67e26,0xdec8f7f3};
    memcpy(g_16017f0,gait,sizeof(gait));
    sub_001b9a0(&g_1601808,"Horse","Active",sub_066a3a0,StringToStringId("Active",true),5);
}
