// TU 180, 0x0159860..0x015a258, 18 functions. No source path string.
// game/ai/controller inferred by neighbour-interpolation. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

class Unk_1492458 : public Unk_ApController {
public:
    ~Unk_1492458() override;
    void CtrlVf38() override;
    void UpdateStatus() override;
    bool CtrlVf60() const override;
    bool vf_90(const void*,Unk_ActionPack*,Unk_CinematicParams*) override;
    bool vf_98(const void*,Unk_ActionPack*,Unk_CinematicParams*) override;
    bool vf_a0(const void*,Unk_ActionPack*,Unk_CinematicParams*) override;
    void Enter(Unk_ActionPack*,const Unk_CinematicParams*) override;
    void vf_b0(void* = nullptr) override;
    void vf_d8() override;
    virtual bool vf_f8();
    virtual bool vf_100();
    virtual void vf_108();
    virtual void vf_110();
    virtual void vf_118();
    bool sub_0159fd0(void* entry);
    AnimAction a,b;
    Unk_CinematicParams params;
    float phase;
    U32 id=0x76d30954;
    bool enabled=false;
};
static_assert(sizeof(Unk_1492458)==0x130,"factory");

// @func 0x00159860
Unk_AnimActionController* sub_0159860() { return new Unk_1492458; }

// @func 0x00159930 sym=_ZN11Unk_1492458D2Ev


// @func 0x00159940 sym=_ZN11Unk_1492458D0Ev
Unk_1492458::~Unk_1492458() {}

// @func 0x00159950
void Unk_1492458::CtrlVf38()
{
    if (!enabled) return;
    auto c=GetCharacter();
    if (Unk_TypeRecordIsA(Unk_NavCharProcess(c)->field_38,g_156feb0)) slot<void>(c,0xab0);
}

// @func 0x001599a0
void Unk_1492458::UpdateStatus()
{
    auto ac=anim(GetCharacter());
    a.Update(ac);
    b.Update(ac);
}

// @func 0x001599e0
bool Unk_1492458::CtrlVf60() const { return a.m_1c==1 || b.m_1c==1; }

// @func 0x001599f0
bool Unk_1492458::vf_90(const void*,Unk_ActionPack* pack,Unk_CinematicParams* out)
{
    if (!out || pack->m_type!=0xac710204) return false;
    BoundFrame ref(pack->m_frame);
    Locator loc;
    if (!sub_09dcc40(anim(GetCharacter()),0xd6b7e41c,&at<Locator>(&ref,0x40),&loc,false)) return false;
    out->Frame()=ref;
    out->field_90=0;
    out->field_60=loc.m_pos;
    out->field_70=loc.m_rot;
    out->m_b4|=1;
    auto point=loc.m_pos;
    auto nav=GetNavControl();
    return nav && nav->sub_089f9c0(loc.m_pos,&point,1.f);
}

// @func 0x00159b10
bool Unk_1492458::vf_98(const void*,Unk_ActionPack*,Unk_CinematicParams*) { return false; }

// @func 0x00159b20
bool Unk_1492458::vf_a0(const void*,Unk_ActionPack*,Unk_CinematicParams*) { return true; }

// @func 0x00159b30
void Unk_1492458::Enter(Unk_ActionPack* pack,const Unk_CinematicParams* p)
{
    enabled=true;
    params.m_frame=p->m_frame;
    params.field_60=p->field_60;
    params.field_70=p->field_70;
    params.field_80=p->field_80;
    params.field_90=p->field_90;
    params.field_98=p->field_98;
    params.field_a0=p->field_a0;
    params.field_a4=p->field_a4;
    params.field_a8=p->field_a8;
    params.field_ac=p->field_ac;
    params.field_b0=p->field_b0;
    params.m_b4=p->m_b4;
    params.m_b4_7=p->m_b4_7;
    id=at<U32>(pack,0xb8);
    auto layer=sub_09fa100(anim(GetCharacter()),0x7339d08c);
    sub_09ce110(layer,2);
    Unk_AnimFadeParams fade;
    fade.m_a0=0;
    fade.m_a4=fade.m_a8=.3f;
    fade.m_c8=4;
    fade.m_apRef=pack->m_frame;
    fade.m_hasApRef=1;
    fade.m_c9_9=0;
    sub_09cd0d0(layer,0xb19b7b57,&fade);
}

// @func 0x00159cd0
void Unk_1492458::vf_b0(void*)
{
    auto c=GetCharacter();
    if (c) {
        if (auto ac=anim(c))
            a.Request(ac,0x41c84248,0,nullptr,-1);
    }
    enabled=false;
}

// @func 0x00159d20
void Unk_1492458::vf_d8() {}

// @func 0x00159d30
bool Unk_1492458::vf_f8()
{
    auto list=(Unk_DcMap*)LookupPointerOrDefault(0x2f02d794,nullptr);
    if (!list) return false;
    auto item=(Unk_DcMap*)sub_0bc4820(list,at<U32>(slot<void*>(GetCharacter(),0xa78),0x38));
    if (!item) return false;
    auto choices=(void*)sub_0bc4820(item,id);
    if (!choices || !at<U32>(choices,0)) return false;
    U32 index=g_15761d0[0xfc]?0:sub_0c6f800()%at<U32>(choices,0);
    // File-local view of the 24-byte choice entries (fields read by sub_0159fd0).
    struct Choice { U8 bytes[24]; };
    return sub_0159fd0(&at<Choice*>(choices,8)[index]);
}

// @func 0x00159df0
bool Unk_1492458::vf_100() { return b.m_1c==1; }

// @func 0x00159e00
void Unk_1492458::vf_108()
{
    auto ac=anim(GetCharacter());
    auto layer=sub_09f9d20(ac,0xf39e5c5f);
    if (!layer) return;
    auto name=at<U32>(sub_09f9630(ac),0x110);
    if (!name) return;
    Unk_AnimSimplePlayParams p;
    p.m_84=.2f;
    p.m_88=4;
    p.m_89=1;
    if (sub_09e1050(layer,name,&p)) sub_09f5120(layer, 1, 0, 1);
}

// @func 0x00159ee0
void Unk_1492458::vf_110()
{
    if (!vf_100()) return;
    auto ac=anim(GetCharacter());
    float t=!(phase<=1)?1:phase<0?0:phase;
    if (!(sub_09fbd50(sub_09fad80(ac))->sub_09e2e50()>=t))
        b.sub_09c80f0(ac,0x83215287,t,nullptr,true,false,.2f,.2f,2,2,0);
}

// @func 0x00159fc0
void Unk_1492458::vf_118() {}

// @func 0x00159fd0
bool Unk_1492458::sub_0159fd0(void* entry)
{
    auto c=GetCharacter();
    auto ac=anim(c);
    auto info=sub_09f99e0(ac,at<U32>(entry,0));
    if (!info || !at<void*>(info,0x28)) return false;
    sub_0107320(Unk_NavCharProcess(c),at<U32>(entry,0),at<U32>(entry,4),at<U32>(entry,8),false);
    auto data=sub_09f9630(ac);
    at<Unk_Vec4>(data,0x100).m=_mm_setr_ps(0,0,.75f,.9f);
    at<U32>(data,0x110)=at<U32>(entry,12);
    phase=at<float>(entry,16);
    if (auto events=at<void*>(info,0x48)) {
        for (U32 i=0;i<at<U32>(events,4);++i) {
            auto ev=at<U8*>(events,8)+i*24;
            auto key=sub_0a0c2a0(ev);
            auto clip=at<const Unk_9f99e0_Clip*>(info,0x28);
            if (key==0x63cb10d9) phase=sub_09dc530(clip,sub_0a0c2b0(ev));
            if (key!=0x1379cc87 && key!=0xe93e6bf3) continue;
            int off=key==0xe93e6bf3?0x100:0x108;
            at<float>(data,off)=sub_09dc530(clip,sub_0a0c2b0(ev));
            auto attr=sub_0a0c330(ev,0x7aecd810);
            float dt=attr?sub_09d4630(attr):.2f;
            at<float>(data,off+4)=at<float>(data,off)+sub_09dc570(at<const Unk_9f99e0_Clip*>(info,0x28),dt);
        }
    }
    b.sub_09c80f0(ac,0x83215287,0,nullptr,false,false,.2f,.2f,2,2,0);
    return true;
}
