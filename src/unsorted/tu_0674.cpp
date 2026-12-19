// TU 674, 0x6a0250..0x6a1f70, 24 functions. No source path string.
// ProcessWeaponBow and Active from registration at 0x6a1eb0. gp7.
// Animation sampling and application at the weighted hand joint. The
// five-slot visitor type and its value layout are inferred from 0x6a1850.
#include <stddef.h>
#include "unk/static-init.h"
#include "unk/game-weapon-pose.h"
#include "unk/assert.h"

void* operator new(size_t);
inline void* operator new(size_t, void* p) noexcept { return p; }
using namespace Unk_WeaponPose;

Unk_TypeRecord g_160fa18;
Unk_StateRecord g_160faa8;
static Unk_StaticWord64 g_160fa08(0x4000000);
static Unk_StaticWord g_160fa10(0);
extern U8 g_160fa14;

// @func 0x006a0250
void* ProcessWeaponBow_Factory(void*,void* p)
{
    if (!p) p=::operator new(sizeof(ProcessWeaponBow));
    return new(p) ProcessWeaponBow;
}
// @func 0x006a0470
Unk_ProcessStateObj* ProcessWeaponBow::Active::StateFactory(const Unk_StateRecord* rec,void*)
{
    auto obj=new(::operator new(sizeof(Active))) Active;
    obj->m_pRecord=rec;
    return obj;
}
// @func 0x006a04a0
void ProcessWeaponBow::vf_58() { sub_0a802a0(this,&g_160faa8); }
// @func 0x006a04b0 sym=_ZN16ProcessWeaponBowD1Ev
// @func 0x006a04c0 sym=_ZN16ProcessWeaponBowD0Ev
ProcessWeaponBow::~ProcessWeaponBow() {}
// @func 0x006a04e0
I32 ProcessWeaponBow::vf_60(Unk_ProcessSpawnInfo* info)
{
    field_9c0=0;
    I32 status=ProcessWeapon::vf_60(info);
    if (!status) {
        Unk_SsAnimateParams params;
        params.m_animId=0x41c84248;
        auto sender=GetContextProcess();
        Unk_BoxedValue value={0,0,15},blank={};
        sub_0becb40((void**)&value.m_value,&params);
        sub_0a72150(sender ? sender->m_pHandle : nullptr,sender ? sender->field_8c : 0,
                    &g_176fe00,0x9a3f435,m_pHandle,field_8c,&value,&blank,&blank,&blank);
        field_9bc=sub_07e00e0(this,0x8ce052a6);
    }
    return status;
}
// @func 0x006a0630
void ProcessWeaponBow::vf_78(Unk_Event* event)
{
    if (event->m_message==0xb101e4f1) field_9c0=1;
    else if (event->m_message==0x3e1b51c0) field_9c0=0;
    ProcessWeapon::vf_78(event);
}
// @func 0x006a13b0
void ProcessWeaponBow::vf_350()
{
    ProcessWeapon::vf_350();
    sub_09c7650(sub_07dea90(this),3);
}
// @func 0x006a13e0
Locator ProcessWeaponBow::vf_728()
{
    if (m_magazineJoint<0) return m_boundFrame.GetLocatorWs();
    auto cache=(U8*)sub_07dcab0(this)+0x28;
    auto loc=*sub_09f6a80((void*)cache,m_magazineJoint);
    loc.m_pos.m+=forward(loc.m_rot.m).m*_mm_set1_ps(0.6f);
    return loc;
}
// @func 0x006a14b0
I32 ProcessWeaponBow::vf_770()
{
    if (m_attachIndex!=g_115ae20.m_value) return 2;
    if (auto layer=sub_09f9d20(sub_07dcc00(this),0x7339d08c)) {
        auto anim=at<U32>(sub_09b5ef0(layer),0x68);
        if (anim==0x8ef07ec2 || anim==0x665445ab) return 2;
    }
    return m_flags&1;
}
// @func 0x006a1520
float ProcessWeaponBow::vf_778() { return field_9c4; }
// @func 0x006a1530
void ProcessWeaponBow::vf_780(float x) { field_9c4=x; }
// @func 0x006a1540 sym=_ZN16ProcessWeaponBow6ActiveD1Ev
// @func 0x006a1550 sym=_ZN16ProcessWeaponBow6ActiveD0Ev
ProcessWeaponBow::Active::~Active() {}
// @func 0x006a1570
void ProcessWeaponBow::Active::Update()
{
    auto w=(ProcessWeaponBow*)m_pOwner;
    if (!w->field_9c0) {
        auto p=holder(w);
        if (player(p)) {
            U64 tmp[2];
            bool special=sub_04b16d0((Character*)p,tmp);
            if (!special) {
                auto option=at<void*>(sub_04a0d90((Character*)p),0x48);
                special=option && at<U8>(option,8);
            }
            U32 id=special ? 0x3622f930 : w->sub_06bfcd0();
            auto layer=sub_09f9d20(sub_07dcc00(w),0x7339d08c);
            auto anim=[&]() { return at<U32>(sub_09b5ef0(layer),0x68); };
            if (!layer || !sub_09b5ef0(layer) || (anim()!=id && anim()!=w->sub_06c5c90(true) &&
                                                 anim()!=w->sub_06c5c90(false)))
                w->m_animId=id;
        }
    }
    ProcessWeapon::Active::Update();
}
// @func 0x006a1710
U32 sub_06a1710(ProcessWeaponBow* w)
{
    if (at<U8>(w,0x54c)&3) {
        auto p=holder(w);
        if (player(p)) {
            auto sys=(Unk_AttachSystem*)sub_07e3df0((NdGameObject*)p);
            auto index=at<U8>(w,0x544);
            if (sys && index!=g_115ae20.m_value && GetPointSpec(sys,index)->m_id==0x61a48e01)
                return 0x57f325c7;
        } else if (p && Unk_TypeRecordIsA(p->field_38,g_15c2338) && at<U8>(p,0xc3a4)==1)
            return 0x57f325c7;
    }
    return 0x658ac43c;
}

struct Unk_14d0528_Value {
    Unk_Vec4 pos,rot;
    bool valid;
    alignas(16) float weight;
};
struct Unk_14d0528 {
    virtual ~Unk_14d0528();
    virtual Unk_14d0528_Value vf_10();
    virtual bool vf_18(Unk_AnimStateInstance*,Unk_14d0528_Value*);
    virtual Unk_14d0528_Value vf_20(const Unk_14d0528_Value&,const Unk_14d0528_Value&,float,float,float);
};
// @func 0x006a1850
Unk_14d0528_Value sub_06a1850(Unk_14d0528* visitor,const Unk_AnimStateLayer* layer,const Unk_14d0528_Value& initial)
{
    auto value=initial;
    if (!layer) return {value.pos,value.rot,value.valid,value.weight};
    for (U32 i=0;i<layer->m_numTracks;i++) {
        auto track=layer->m_ppTracks[layer->m_numTracks-1-i];
        if (!track) continue;
        auto current=value;
        for (int j=track->m_numInstances-1;j>=0;j--) {
            auto instance=track->sub_09b7380(j);
            Unk_14d0528_Value sample;
            sample.valid=false;
            sample.weight=0;
            if (!instance || !visitor->vf_18(instance,&sample)) continue;
            float b=1,c=1;
            if (j!=track->m_numInstances-1) { b=instance->m_148; c=instance->m_154; }
            current=visitor->vf_20(current,sample,c<b ? c : b,b,c);
        }
        float a=1,b=1,c=1;
        if (i) {
            a=track->sub_09b7760();
            b=track->sub_09b7790();
            c=track->sub_09b77c0();
        }
        value=visitor->vf_20(value,current,a,b,c);
    }
    return {value.pos,value.rot,value.valid,value.weight};
}
// @func 0x006a1b20 sym=_ZN11Unk_14d0528D1Ev
// @func 0x006a1b30 sym=_ZN11Unk_14d0528D0Ev
Unk_14d0528::~Unk_14d0528() {}
// @func 0x006a1b40
Unk_14d0528_Value Unk_14d0528::vf_10()
{
    Unk_14d0528_Value v;
    v.valid=false;
    v.weight=0;
    return v;
}
// @func 0x006a1b50
bool Unk_14d0528::vf_18(Unk_AnimStateInstance* instance,Unk_14d0528_Value* out)
{
    const U32 ids[]={0x7f9f0b1b,0x945d2353};
    Unk_AnimJointSqt pair[2];
    if ((sub_09b6a50(instance,ids,2,pair,true,nullptr,true)&3)==3) {
        auto q=pair[0].m_rot;
        if (instance->m_12c&1) {
            Unk_Vec4 f=-forward(q.m).m,u=-up(q.m).m;
            q=sub_0c6e230(f,u,true);
        }
        auto scale=pair[1].m_scale.m;
        auto yz=scale[1]<scale[2] ? scale[1] : scale[2];
        out->pos.m=UnkQ_InvRotate(q.m,pair[1].m_trans.m-pair[0].m_trans.m);
        out->rot.m=UnkQ_Mul(UnkQ_Conj(q.m),pair[1].m_rot.m);
        out->valid=true;
        out->weight=scale[0]<yz ? scale[0] : yz;
    }
    return true;
}
// @func 0x006a1da0
Unk_14d0528_Value Unk_14d0528::vf_20(const Unk_14d0528_Value& a,const Unk_14d0528_Value& b,float,float t,float)
{
    auto result=vf_10();
    if (a.valid && b.valid) {
        Unk_Vec4 weight=_mm_set1_ps(t);
        result.pos.m=a.pos.m+(b.pos.m-a.pos.m)*weight.m;
        result.rot=sub_0cd19b0(a.rot,b.rot,weight);
        result.valid=true;
    } else if (a.valid) result=a;
    else if (b.valid) result=b;
    if (result.valid) result.weight=(1-t)*a.weight+t*b.weight;
    return result;
}
// @func 0x006a1eb0 sym=_GLOBAL__sub_I_tu_0674.cpp
static struct Unk_Init674 {
    Unk_Init674() {
        static const char name[]="ProcessWeaponBow";
        U32 id=StringToStringId(name,true);
        sub_0beb8e0(&g_160fa18,(void*)name,id,ProcessWeaponBow_Factory,0x10000,StringToStringId("ProcessWeapon",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_160fa18,g_1520448);
        sub_001b9a0(&g_160faa8,name,"Active",ProcessWeaponBow::Active::StateFactory,StringToStringId("Active",true),6);
    }
} s_init674;

static Unk_14d0528_Value BowLayers(void* ac,Process* owner)
{
    using Layer=const Unk_AnimStateLayer*;
    Layer first[]={(Layer)sub_09fade0(ac),sub_09fabc0(ac,0x66ae73e1),sub_09fabc0(ac,0xe2b990b9)};
    Layer second[]={(Layer)sub_09fade0(ac),sub_09fabc0(ac,0xc2b22d8a),sub_09fabc0(ac,0xcf305d88)};
    // The second triplet of lookups is repeated at 0x6a09c5.
    sub_09fade0(ac);
    sub_09fabc0(ac,0xc2b22d8a);
    sub_09fabc0(ac,0xcf305d88);
    auto layers=sub_0bebb00(owner->field_38,0xf7eda26f) ? first : second;
    Unk_14d0528 visitor;
    auto result=visitor.vf_10();
    for (int i=0;i<3;i++) {
        if (!layers[i]) continue;
        auto initial=visitor.vf_10();
        auto v=sub_06a1850(&visitor,layers[i],initial);
        float t=slot<float>((void*)layers[i],8);
        result=visitor.vf_20(result,v,t,t,t);
    }
    return result;
}
// @func 0x006a0660
void ProcessWeaponBow::vf_348()
{
    auto attach=m_attachIndex;
    m_attachIndex=0xff;
    ProcessWeapon::vf_348();
    m_attachIndex=attach;
    if (holder(this) && !sub_0bebb00(access(field_3e0)->field_38,0xf2c86c22)) {
        if (field_9c0 || sub_0a7f180(this,0xff44a856) || vf_6b8()<=0) m_flags|=1;
        else m_flags&=~1;
    }
    if (g_160fa14) m_flags|=1;
    if (!field_9c0 && field_9bc>=0) {
        auto data=at<U8*>(sub_07dcc00(this),0x18);
        auto cache=(Unk_AnimDataSub28*)(data+0x28);
        auto setScale=[cache](int j,float value) {
            auto x=((Unk_AnimJointXform*)cache->m_08)[j];
            x.m_scale.m=_mm_set1_ps(value);
            sub_09f7160(cache,j,&x);
        };
        for (int i=1;i<at<U16>(cache->m_00,0xe);i++) setScale(i,1);
        auto pose=m_boundFrame.GetLocatorWs();
        sub_09f75e0(cache,&pose);
        sub_09f6c50(cache,field_9bc);
        auto base=*sub_09f6a80((void*)cache,field_9bc);
        auto owner=sub_06c65f0();
        bool useStored=owner && owner->field_30==0xf2c86c22;
        auto target=base.m_pos;
        float weight=0;
        U32 jointId=sub_06a1710(this);
        if (useStored) {
            weight=field_9c4;
            int index=sub_07e00e0(owner,jointId);
            auto cache2=sub_09f88d0(sub_07dcc00(owner));
            target=sub_09f6a80(cache2,index)->m_pos;
        } else if (owner) {
            if (auto ac=sub_07dcc00(owner)) {
                I32 index=sub_07e00e0(owner,jointId);
                Locator hand;
                if (index>=0) hand=*sub_09f6a80((void*)sub_09f8930(ac),index);
                auto value=BowLayers(ac,owner);
                if (index>=0 && value.valid) {
                    auto world=hand.m_pos.m+UnkQ_Rotate(hand.m_rot.m,value.pos.m);
                    Unk_Vec4 q=UnkQ_Mul(hand.m_rot.m,value.rot.m);
                    weight=value.weight;
                    Unk_Vec4 t=_mm_set1_ps(weight);
                    target.m=base.m_pos.m+(world-base.m_pos.m)*t.m;
                    sub_0cd19b0(base.m_rot,q,t);
                }
            }
        }
        float factor=player(owner) ? sub_04df470((Character*)owner) : 1;
        auto delta=target.m-base.m_pos.m;
        weight*=factor;
        if (!useStored) field_9c4=weight;
        Unk_Vec4 displacement=delta*_mm_set1_ps(useStored ? field_9c4 : factor);
        sub_09f7830(cache,field_9bc,&displacement);
        if (m_magazineJoint>=0) {
            if (m_flags&1) setScale(m_magazineJoint,0);
            else {
                auto old=*sub_09f6a80((void*)cache,m_magazineJoint);
                auto root=*sub_09f6a80((void*)cache,0);
                auto from=old;
                if (owner && m_attachIndex!=0xff)
                    from=GetLocator(sub_07e05f0(owner),m_attachIndex);
                Unk_Vec4 t=_mm_set1_ps(weight);
                auto pos=from.m_pos.m+(target.m-from.m_pos.m)*t.m;
                auto offset=_mm_setr_ps(0.015472f,0.055634f,-0.02f,0.055634f);
                Unk_Vec4 aim=root.m_pos.m+UnkQ_Rotate(root.m_rot.m,offset)-pos;
                auto rot=sub_0c6e230(aim,up(root.m_rot.m),true);
                auto q=sub_0cd19b0(from.m_rot,rot,t);
                Unk_Vec4 step=pos-old.m_pos.m;
                sub_09f7830(cache,m_magazineJoint,&step);
                Unk_Vec4 rel=UnkQ_Mul(q.m,UnkQ_Conj(old.m_rot.m));
                sub_09f7e00(cache,m_magazineJoint,rel);
            }
        }
    }
    if ((at<U8>(this,0x748)&1) && !field_9c0 && !sub_0a7f180(this,0xff44a856)) {
        auto p=(Character*)sub_049c950(holder(this));
        if (p && slot<ProcessWeapon*>(p,0x718)==this) {
            auto count=vf_6b8();
            auto control=slot<void*>(at<void*>(p,0x10a8),0xb8);
            if (count>0) sub_051d470(control,p,this);
            else sub_051daf0(control);
        }
    }
}
