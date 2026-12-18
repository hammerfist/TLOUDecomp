// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 284, 0x0254450..0x0255b1c, 33 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include "unk/game-weapon.h"
#include <math.h>
extern U32 g_1587af4;
extern float g_1587af0;
extern __m128 g_1587ae0;
extern I32 g_1587af8;
void sub_00c2d90(Unk_Npc*);
void sub_00c2da0(Unk_Npc*);
void sub_00c2db0(Unk_Npc*,U32);
const char* sub_0137230(Character*);
struct Unk_WeaponDef;
const Unk_WeaponDef* sub_06bfbf0(void*);
struct Unk_NetWeaponDef;
const Unk_NetWeaponDef* sub_06be9d0(U32);
Unk_Vec4 sub_0985cd0(const Unk_Vec4*,const Unk_Vec4*,const Unk_Vec4*,const Unk_Vec4*,const Unk_Vec4*,bool*,bool);
float sub_1085fb0(float,I32,I32);
static bool valid(Unk_ProcessHandleRec* rec,U32 id) {
    return rec && id && rec->m_pProcess && rec->m_pProcess->field_8c==id;
}

// Vtable 0x1498480
class InfectedThrowSkill : public Unk_Skill {
public:
    InfectedThrowSkill();
    ~InfectedThrowSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    void vf_50(Unk_Npc* n,Unk_Event* event) override;
    const char* GetStateName() override;
    void vf_80() override;
    I32 vf_b8(void* a,void* b,void* c,void* d) override;
    Unk_ProcessHandleRec* record;
    U32 id,pad;
    U8 flags;
    bool sub_02545a0();
    bool sub_0254b60(U32);
    Unk_Vec4 sub_0254d10(Unk_AiEntity*,float*);
    bool sub_0254f00(Unk_Vec4*);
    bool sub_0255240(const Unk_Vec4*,const Unk_Vec4*,float);
    float sub_0255400(const Unk_Vec4*,const Unk_Vec4*);
    bool sub_02554a0(const Unk_Vec4*,const Unk_Vec4*);
};

// Vtable 0x1498550
class Unk_1498550 : public Unk_SkillState {
public:
    Unk_1498550(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498550() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

// Vtable 0x1498598
class Unk_1498598 : public Unk_SkillState {
public:
    Unk_1498598(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498598() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

extern Unk_SkillStateDesc g_1587b00;   // Stop
extern Unk_SkillStateDesc g_1587b18;   // Throw

// @func 0x00254450
InfectedThrowSkill::InfectedThrowSkill() : Unk_Skill("InfectedThrowSkill")
{
    record=nullptr;
    id=0;
    flags&=~1;
}

// @func 0x002544a0
bool InfectedThrowSkill::Think(Unk_Npc* n)
{
    if (sub_00ac0e0((Process*)n)==this) return true;
    if (now()<g_1587af8) {
        if (g_1587af8==0x70000000) return false;
        I32 t=now();   // the image reads the global again after the clock call
        if (g_1587af8-t>600) g_1587af8=0xc0000000;
        else return false;
    }
    if (now()<at<I32>(n,0x4510)+at<I32>(n,0x450c)) return false;
    I32 stamp=at<I32>(n,0xc94);
    if (stamp!=I32(0xc0000000) && now()-stamp<I32(g_1587af4)) return false;
    sub_00c2d90(n);
    bool ready=sub_02545a0();
    sub_00c2da0(n);
    sub_00c2db0(n,ready?0x77a4b276:0xf1fbb5a3);
    return ready;
}

// @func 0x002545a0
bool InfectedThrowSkill::sub_02545a0()
{
    auto n=m_pOwner;
    auto e=sub_009c740(chr(n));
    if (!e || (at<U32>(e,0x1fc)&0x84000)) return false;
    auto p=Unk_ProcessFromHandle(at<Unk_ProcessHandle>(e,0x38));
    if (!p) return false;
    auto dest=sub_0254d10(e,nullptr);
    auto settings=(void*)sub_0133640(chr(n));
    auto d=dest.m-position(n).m;
    auto sq=UnkV_Dot3(d,d)[0];
    float lo=at<float>(settings,0xb8),hi=at<float>(settings,0xbc);
    if (sq<lo*lo || sq>hi*hi) return false;
    if (Unk_TypeRecordIsA(p->field_38,&g_1645530)) {
        auto h=slot<Unk_ProcessHandle>(p,0x830);
        if (valid(h.m_pRec,h.m_id)) return false;
    }
    if (sub_021c6b0(at<void*>(n,0xf40),&dest) || sub_07c4000()->sub_07c4260(dest)) return false;
    struct Probe {
        BoundFrame target;
        U8 data[32];
    } probe;
    memset(probe.data,0,sizeof probe.data);
    at<float>(&probe,0x74)=4.f;
    at<float>(&probe,0x78)=16.f;
    if (!sub_00b7a30(chr(n),e,&probe.target)) return false;
    Unk_Vec4 out[4];
    if (!sub_0230d70(chr(n),e,&probe,out,nullptr) || sub_02554a0(out,out+1)) return false;
    return sub_0137230(chr(n))!=nullptr;
}

// @func 0x00254850
void InfectedThrowSkill::OnEnter(Unk_Npc* n)
{
    if (sub_08682a0((Unk_NavCharacter*)n)!=1) sub_086a250((Unk_NavCharacter*)n,1,-1);
    mode(n,2);
    at<U8>(config(n),0)|=4;
    slot<void>(n,0xe98,false);
    flags&=~1;
    g_1587af8=0x70000000;
    transition(this,at<U8>((void*)sub_0133640(chr(n)),0xcc)?g_1587b00:g_1587b18);
}

// @func 0x00254930
void sub_0254930(InfectedThrowSkill* skill) { transition(skill,g_1587b00); }

// @func 0x00254950
void sub_0254950(InfectedThrowSkill* skill) { transition(skill,g_1587b18); }

// @func 0x00254970
bool InfectedThrowSkill::vf_30(Unk_Npc* n) { return !(flags&1) && sub_0253a80(); }

// @func 0x00254990
void InfectedThrowSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    if (event->m_message==0x3aca9e20)
        sub_0254b60(event->m_numParams==1?event->m_params[0].m_value:0x61a48e01);
    else if (event->m_message==0xcc6507cb) {
        auto e=sub_009c740(chr(n));
        if (!e) return;
        U32 point=event->m_numParams==1?event->m_params[0].m_value:0x61a48e01;
        auto index=FindPointIndexById((Unk_AttachSystem*)sub_07e05f0((Process*)n),point);
        auto origin=GetLocator(sub_07e05f0((Process*)n),index).m_pos;
        float speed;
        auto target=sub_0254d10(e,&speed);
        sub_0254f00(&target);
        sub_0255240(&origin,&target,speed);
    }
}

// @func 0x00254b60
bool InfectedThrowSkill::sub_0254b60(U32 point)
{
    auto n=m_pOwner;
    auto item=at<U32>((void*)sub_0133640(chr(n)),0xc8);
    if (!item) return false;
    Unk_WeaponSpawnData data;
    data.m_78=item;
    if (n) {
        data.m_40=at<U64>(n,0x78);
        data.m_48=at<U32>(n,0x8c);
    }
    data.m_5c=0x19d64d2a;
    data.m_58=point;
    data.m_60=1;
    data.m_7c=1;
    if (valid(record,id)) sub_0a7f5c0(record,id);
    auto p=sub_06be8f0(&data);
    if (!p) return false;
    if (!at<U8>((void*)sub_06bfbf0(p),0x70)) ((ProcessWeaponBase*)p)->sub_06c0730();
    record=p->m_pHandle;
    id=p->field_8c;
    return true;
}

// @func 0x00254d10
Unk_Vec4 InfectedThrowSkill::sub_0254d10(Unk_AiEntity* e,float* out)
{
    auto n=m_pOwner;
    auto target=predicted(e);
    auto here=position(n);
    Unk_Vec4 speed=_mm_set1_ps(sub_0255400(&here,&target));
    Unk_AiFrame age=sub_020c9f0(e,at<Unk_AiFrame>(e,0x28));
    if (age.m_value<=299) {
        // [V 0x254e42: divided by 2 through the refined reciprocal, not multiplied by 0.5]
        Unk_Vec4 velocity=_mm_mul_ps(sub_020b7e0(e,at<Unk_Vec4>(e,0xb0)).m,UnkV_RecipNR(_mm_set1_ps(2.0f)));
        Unk_Vec4 limit=_mm_set1_ps(at<float>((void*)sub_0133640(chr(n)),0xbc));
        bool ok=false;
        target=sub_0985cd0(&target,&velocity,&here,&speed,&limit,&ok,false);
    }
    if (out) *out=speed.m[0];
    return target;
}

// @func 0x00254f00
bool InfectedThrowSkill::sub_0254f00(Unk_Vec4* point)
{
    if (!point) return false;
    auto& frame=at<BoundFrame>(m_pOwner,0xd0);
    auto pos=frame.GetLocatorWs().m_pos;
    auto d=point->m-pos.m;
    auto front=UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,1,0));
    auto unit=UnkV_NormalizeOr(d,UnkV_Dot3(d,d),front);
    float dot=UnkV_Dot3(unit,front)[0];
    float angle=acosf(dot>1?1:(dot< -1?-1:dot));
    if (!(angle>g_1587af0)) return false;
    auto right=UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(1,0,0,0));
    float sign=UnkV_Dot3(_mm_setzero_ps()-right,d)[0]>=0?1.f:-1.f;
    float degrees=fmodf((angle-g_1587af0)*sign*57.29578f,360.f);
    if (degrees< -180) degrees+=360;
    else if (degrees>180) degrees-=360;
    float half=degrees*0.017453293f*0.5f;
    float y=sub_1085fb0(half,0,0);
    float w=sub_1085fb0(half,1,0);
    point->m=pos.m+UnkQ_Rotate(_mm_setr_ps(0,y,0,w),d);
    return true;
}

// @func 0x00255240
bool InfectedThrowSkill::sub_0255240(const Unk_Vec4* pos,const Unk_Vec4* target,float speed)
{
    U32 item=at<U32>((void*)sub_0133640(chr(m_pOwner)),0xc8);
    if (!item) return false;
    auto def=sub_06be9d0(item);
    if (!def) return false;
    auto entry=at<void*>((void*)def,0x80);
    Locator loc(pos->m,_mm_setr_ps(0,0,0,1));
    Unk_Vec4 accel=_mm_setzero_ps();
    sub_067afe0(0x13adc5ef,(NdGameObject*)m_pOwner,&loc,target,&accel,entry?at<U32>(entry,16):item,item,speed);
    sub_0a7f5c0(record,id);
    record=nullptr;
    id=0;
    return true;
}

// @func 0x00255330
void InfectedThrowSkill::OnExit(Unk_Npc* n)
{
    float delay=sub_0104ae0(1.5f,2.f);
    g_1587af8=now()+I32(delay*300.f);
    at<I32>(n,0x4510)=now();
}

// @func 0x002553a0
void InfectedThrowSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x002553b0
I32 InfectedThrowSkill::vf_b8(void* a,void* b,void* c,void* d) { return -1; }

// @func 0x002553c0
const char* InfectedThrowSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x002553f0
void InfectedThrowSkill::vf_80() {}

// @func 0x00255400
float InfectedThrowSkill::sub_0255400(const Unk_Vec4* a,const Unk_Vec4* b)
{
    auto d=a->m-b->m;
    // Q14: swapped-pair dot form (vaddps operand order, 0x255420).
    float value=UnkV_SafeSqrt(UnkV_Dot3P(d,d))[0]*0.125f*10.f;
    return value<=16 ? (value>10 ? value : 10) : 16;
}

// @func 0x002554a0
bool InfectedThrowSkill::sub_02554a0(const Unk_Vec4* a,const Unk_Vec4* b)
{
    auto n=m_pOwner;
    auto offset=sub_08725d0((Unk_NavCharacter*)n);
    auto team=at<U8>(n,0x178);
    auto from=a->m;
    auto end=b->m;
    auto margin=g_1587ae0;
    Unk_NpcManagerAccess access;
    auto count=access.m_pMgr->m_numNpc;
    if (!count) return false;
    auto start=from+offset.m*_mm_setr_ps(0,1,0,0);
    auto delta=end-start;
    start+=UnkV_NormalizeOr(delta,UnkV_Dot3(delta,delta),_mm_setzero_ps())*margin;
    delta=end-start;
    auto sq=UnkV_Dot3(delta,delta);
    auto inv=UnkV_RecipNR(sq);
    for (U32 i=0;i<count;++i) {
        auto p=sub_00c9250(access.m_pMgr,i);
        if (!p || slot<bool>(p,0x6c0) || g_1645f10.sub_07ce550(at<U8>(p,0x178),team)) continue;
        auto pos=slot<Unk_Vec4>(p,0x7f0).m;
        auto t=_mm_min_ps(_mm_max_ps(UnkV_Dot3(delta,pos-start)*inv,_mm_setzero_ps()),_mm_set1_ps(1));
        auto d=pos-(start+delta*t);
        auto dist=_mm_set1_ps(lengthFromSq(UnkV_Dot3(d,d)[0]));
        if (_mm_movemask_ps(_mm_cmplt_ps(dist,g_1587ae0))==15) return true;
    }
    return false;
}

// @func 0x002557c0
Unk_SkillState* sub_02557c0(const Unk_SkillStateDesc* d,void*) { return new Unk_1498550(d); }

// @func 0x00255800
Unk_SkillState* sub_0255800(const Unk_SkillStateDesc* d,void*) { return new Unk_1498598(d); }

// @func 0x00255840 sym=_ZN18InfectedThrowSkillD2Ev
// @func 0x00255860 sym=_ZN18InfectedThrowSkillD0Ev
InfectedThrowSkill::~InfectedThrowSkill() {}

// @func 0x00255890 sym=_ZN11Unk_1498550D2Ev
// @func 0x002558a0 sym=_ZN11Unk_1498550D0Ev
Unk_1498550::~Unk_1498550() {}

// @func 0x002558b0
void Unk_1498550::OnEnter()
{
    auto s=(InfectedThrowSkill*)m_pOwner;
    auto n=GetNpc();
    if (auto e=sub_009c740(chr(n))) {
        auto point=s->sub_0254d10(e,nullptr);
        sub_086a6b0(chr(n),&point);
    }
    sub_0869fc0(chr(n),-1.f);
}

// @func 0x00255910
bool Unk_1498550::Eval()
{
    auto s=(InfectedThrowSkill*)m_pOwner;
    auto n=GetNpc();
    if (auto e=sub_009c740(chr(n))) {
        auto point=s->sub_0254d10(e,nullptr);
        sub_086a6b0(chr(n),&point);
    }
    if (!sub_086b7d0((Unk_NavCharacter*)n)) {
        if (s->sub_02545a0()) transition(s,g_1587b18);
        else s->vf_48(n);
    }
    return true;
}

// @func 0x002559a0 sym=_ZN11Unk_1498598D2Ev
// @func 0x002559b0 sym=_ZN11Unk_1498598D0Ev
Unk_1498598::~Unk_1498598() {}

// @func 0x002559c0
void Unk_1498598::OnEnter()
{
    auto n=GetNpc();
    if (auto name=sub_0137230(chr(n))) {
        sub_0135bc0(n,name);
        slot<void>(sleepController(n),0xa8);
    }
}

// @func 0x00255a10
void Unk_1498598::OnExit()
{
    auto s=(InfectedThrowSkill*)m_pOwner;
    auto n=GetNpc();
    sub_0a7f5c0(s->record,s->id);
    sub_0135bc0(n,"no-change");
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x00255a60
bool Unk_1498598::Eval() { return slot<bool>(sleepController(GetNpc()),0x60); }

// @func 0x00255a80 sym=_GLOBAL__sub_I_tu_0284.cpp
U32 g_1587ad0, g_1587ad4, g_1587ad8, g_1587adc;
float g_1587af0;
U32 g_1587af4;
__m128 g_1587ae0;
I32 g_1587af8;
static struct Unk_Init1587ad0 {
    Unk_Init1587ad0() {
        g_1587ad0 = 0;
        g_1587ad4 = 150;
        g_1587ad8 = 300;
        g_1587adc = 300;
        g_1587af0 = 0.7853981634f;
        g_1587af4 = 1500;
        g_1587ae0 = _mm_set1_ps(0.5f);
        g_1587af8 = 0xc0000000;
    }
} s_init1587ad0;
Unk_SkillStateDesc g_1587b00(sub_02557c0,"Stop",3);
Unk_SkillStateDesc g_1587b18(sub_0255800,"Throw",3);
