// TU 193, 0x018d990..0x018eecb, 18 functions. No source path string.
// game/ai/controller inferred by neighbour-interpolation. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

#include "unk/state-script.h"
#include "unk/process.h"
#include "unk/simd-vec.h"

Locator sub_0667200(Process*,I32);
void sub_0667880(Process*,Process*);
float sub_0667ad0(Process*);
bool sub_0667b60(Process*);
Process* sub_06682d0(void*,U32);
U32 sub_06685a0(Process*);
Character* sub_06691a0(Process*,I32);
void* sub_0669480(Process*);
void sub_0669a80(Process*,Process*,U32);
U32 sub_07e1a90(NdGameObject*);
SsAnimate* riderScriptController(const void*,U32) __asm__("_ZNK24Unk_AnimationControllers19GetScriptControllerEj");

class Unk_RiderCtrl : public Unk_AnimActionController {
public:
    Unk_RiderCtrl():action(0x7339d08c) {}
    ~Unk_RiderCtrl() override;
    void CtrlVf38() override;
    void UpdateStatus() override;
    void CtrlVf50() override;
    bool CtrlVf60() const override;
    bool CtrlVf68() const override;
    virtual void vf_90();
    virtual void vf_98(Process*,U32);
    virtual void vf_a0(U32);
    virtual bool vf_a8(bool);
    virtual void vf_b0(U32);
    virtual bool vf_b8();
    virtual bool vf_c0();
    virtual void vf_c8();
    virtual void vf_d0();

    struct SeatChoice { U32 seat; I32 direction; bool valid; };
    SeatChoice sub_018edb0();
    Process* horse() { return Unk_ProcessFromHandle(handle,serial); }
    Process* owner() const { return (Process*)GetCharacter(); }
    void detach(Process* h) {
        sub_0667880(h,nullptr);
        for (U32 i=0;i<2;++i) {
            auto rider=sub_06682d0(h,i);
            if (rider==owner()) sub_0669a80(h,nullptr,i);
        }
    }

    Unk_ProcessHandleRec* handle=nullptr;
    U32 serial=0,pad24,seat;
    I32 refs=0;
    U32 state,transition=0,target=~0u;
    bool first=true;
    Locator previous;
    bool blend=false;
    U8 m_61[0xf];   // INFERRED: not touched in this TU; the action sits at +0x70 [V ctor 0x18d9b3, m_1c at +0x8c]
    AnimAction action;
};
static_assert(sizeof(Unk_RiderCtrl)==0x90,"rider layout");


// @func 0x0018d990
Unk_RiderCtrl* sub_018d990() { return new Unk_RiderCtrl; }

// @func 0x0018da00 sym=_ZN13Unk_RiderCtrlD2Ev


// @func 0x0018da10 sym=_ZN13Unk_RiderCtrlD0Ev
Unk_RiderCtrl::~Unk_RiderCtrl() {}

static void riderFade(Unk_AnimStateLayer* layer,U32 id,float phase,float duration)
{
    Unk_AnimFadeParams fade;
    fade.m_a0=phase;
    fade.m_a4=fade.m_a8=duration;
    fade.m_c8=1;
    fade.m_hasApRef=fade.m_c9_9=0;
    sub_09cd0d0(layer,id,&fade);
}

// @func 0x0018da20
void Unk_RiderCtrl::CtrlVf38()
{
    auto h=horse();
    if (!h) return;
    auto rider=owner();
    if (!rider) return;
    auto ac=anim(rider);
    if (!ac) return;
    auto base=sub_09fad80(ac);
    if (!base) return;
    auto simple=sub_09f9d20(ac,0xb759b8a4);
    if (sub_0667b60(h) && vf_c0()) {
        if (simple) sub_09f5120((AnimLayer*)simple, 0, 1, 1);
    } else {
        if (!simple) {
            simple=(Unk_AnimSimpleLayer*)sub_09f9c90(ac,0xb759b8a4);
            sub_09f5190((AnimLayer*)simple,0);
        }
        if (simple && !at<U32>(simple,0x84)) {
            sub_09f5120((AnimLayer*)simple, .8f, .4f, 1);
            Unk_AnimSimplePlayParams p;
            p.m_08=.4f;
            sub_09e1050(simple,seat?0x7ae01fb6:0x3f41c20d,&p);
        }
    }
    auto capture=[&] {
        previous=at<BoundFrame>(rider,0xd0).GetLocatorWs();
        blend=true;
    };
    if (action.sub_09c8f10(ac,at<BoundFrame>(h,0xd0))) capture();
    if (action.GetAnimPhase(ac)>.7f) action.Reset();
    action.Update(ac);
    if (refs>0) {
        auto npc=sub_0095ba0(rider);
        if (npc && at<void*>(npc,0x610)) {
            auto script=riderScriptController(at<void*>(npc,0x610),0x18);
            if (script && script->sub_075daa0() && at<U32>(script,0x84)==10) capture();
        }
        first=false;
        sub_0667880(h,nullptr);
        return;
    }
    if (!blend && sub_07e1a90((NdGameObject*)rider)==0xc16536ee) capture();
    sub_0667880(h,rider);
    auto inst=sub_09fbd50(base);
    if (transition) {
        if (!inst || inst->sub_09e2b40()!=transition || !(inst->sub_09e2e50()<.99f)) {
            vf_b0(target);
            transition=0;
            target=~0u;
        }
        return;
    }
    auto from=seat;
    auto choice=sub_018edb0();
    if (choice.valid && from!=choice.seat && choice.direction) {
        auto suffix=choice.direction>0?"-r":"-l";
        U32 id=sub_0be8610(from?0x96dd64d8:0x65f70088,suffix,true);
        if (from) id=sub_0be8610(id,"-b",true);
        if (id) {
            sub_09ce110(base,2);
            riderFade(base,id,0,.3f);
            transition=id;
            target=choice.seat;
            return;
        }
    }
    transition=0;
    target=~0u;
    if (auto data=sub_09fa7b0(ac)) {
        auto name=state;
        if (auto info=sub_0669480(h)) {
            auto id=at<U32>(info,0x18);
            auto back=sub_0be8610(id,"-b",true);
            if (name==id || name==back) at<float>(data,0x64)=sub_0667ad0(h);
        }
        if (auto horseAc=anim(h))
            if (auto src=sub_09fa7b0(horseAc)) at<U32>(data,0x68)=at<U32>(src,0x98);
    }
    auto phase=sub_0667ad0(h);
    auto current=sub_09cd890(base);
    if (!state || current==state || action.m_1c==1) return;
    if (current!=0x5d2424dc) first=false;
    float duration=first?0:.6f;
    sub_09ce110(base,2);
    riderFade(base,state,phase,duration);
    first=false;
}

// @func 0x0018e130
void Unk_RiderCtrl::UpdateStatus() {}

// @func 0x0018e140
void Unk_RiderCtrl::CtrlVf50()
{
    auto h=horse();
    if (!h) return;
    auto rider=(NdGameObject*)GetCharacter();
    if (auto ac=anim(rider))
        if (auto layer=sub_09fad80(ac))
            if (auto inst=sub_09fbd50(layer))
                if (at<U8>(inst,0xf8)&8) return;
    if (!blend) {
        rider->sub_07cdd90(sub_0667200(h,seat));
        return;
    }
    auto ac=anim(rider);
    float weight=sub_09df4d0(ac?sub_09fad80(ac):nullptr,8,0);
    auto frame=sub_0667200(h,seat);
    auto t=_mm_set1_ps(weight);
    frame.m_pos.m+=t*(previous.m_pos.m-frame.m_pos.m);
    frame.m_rot=sub_0cd19b0(frame.m_rot,previous.m_rot,Unk_Vec4(t));
    rider->sub_07cdd90(frame);
    if (weight<.01f) blend=false;
}

// @func 0x0018e310
bool Unk_RiderCtrl::CtrlVf60() const { return false; }

// @func 0x0018e320
bool Unk_RiderCtrl::CtrlVf68() const
{
    auto rider=owner();
    if (!rider) return false;
    auto ac=anim(rider);
    if (!ac) return false;
    auto layer=(Unk_AnimStateLayer*)sub_09fade0(ac);
    if (!layer) return false;
    switch (sub_09cd890(layer)) {
    case 0xc5d0dfe1: case 0xc7b2625a: case 0xcb9b0936:
    case 0x72bf287a: case 0x740d1fe4: case 0x7561d864:
    case 0x8bd1093c: case 0x8c59e5c1: case 0x8f6f9e56:
    case 0xfeb8fabf: case 0x7ccdcb0: case 0xc945a25:
    case 0xb54fa49b: case 0xb72d1920: case 0xbb04724c:
    case 0x6182af3b: case 0x62347ed6: case 0x69aa090f:
    case 0x9bc5a29b: case 0x9c4c5f0f: case 0x9d8f66eb:
    case 0x1b081d7f: case 0x20f1d507: case 0x3cd4bc76:
    case 0xe4b828ce: case 0xe4bc074d: case 0xe924bde5:
    case 0x75a8398c: case 0x76ef30c4: case 0x7753a7ca:
    case 0x814ff879: case 0x82480efb: case 0xecd32475:
    case 0xfb4e7246: case 0xa4f83052: case 0xb3647708:
    case 0x52f63b81: case 0x5cbae66f: case 0x98f3d90c:
    case 0x9a6aff03: case 0x108bbf86: case 0x17b25925: return true;
    default: return false;
    }
}


// @func 0x0018e610
void Unk_RiderCtrl::vf_90()
{
    auto h=horse();
    bool back=false;
    if (h) {
        auto passenger=sub_06682d0(h,1);
        back=passenger==owner();
        detach(h);
    }
    auto rider=owner();
    if (auto npc=sub_0095ba0(rider))
        if (auto body=at<void*>(npc,0x210)) sub_091dd60(body,6);
    handle=nullptr;
    serial=0;
    if (!h) return;
    auto ac=anim(rider);
    if (!ac) return;
    auto layer=sub_09fad80(ac);
    if (!layer) return;
    bool alt=sub_06685a0(h)==0x82e223e7;
    U32 pose=back?(alt?0xa4f83052:0xb3647708):(alt?0xcb9b0936:0xbb04724c);
    riderFade(layer,pose,0,.2f);
    if (auto simple=sub_09f9d20(ac,0xb759b8a4)) sub_09f5120((AnimLayer*)simple, 0, 1, 1);
}

// @func 0x0018e8d0
void Unk_RiderCtrl::vf_98(Process* h,U32 index)
{
    if (!h) return vf_90();
    auto old=horse();
    if (old && old!=h) detach(old);
    if (auto npc=sub_0095ba0(owner())) sub_0669a80(h,(Process*)npc,index);
    sub_0869130(GetCharacter());
    handle=at<Unk_ProcessHandleRec*>(h,0x78);
    serial=h->field_8c;
    seat=index;
    blend=false;
    vf_a0(0x9d8f66eb);
}

// @func 0x0018ea60
void Unk_RiderCtrl::vf_a0(U32 id)
{
    state=id && seat==1?sub_0be8610(id,"-b",true):id;
}

// @func 0x0018eaa0
bool Unk_RiderCtrl::vf_a8(bool alt)
{
    if (action.m_1c==1) return false;
    auto h=horse();
    if (!h) return false;
    BoundFrame ref(at<BoundFrame>(h,0xd0));
    action.sub_09c80f0(anim(owner()),alt?0xb72d1920:0xc7b2625a,0,&ref,false,false,.4f,.4f,2,2,0);
    first=false;
    return true;
}

// @func 0x0018ebf0
void Unk_RiderCtrl::vf_b0(U32 index)
{
    auto h=horse();
    if (!h) return;
    auto rider=owner();
    if (!rider) return;
    if (sub_06682d0(h,seat)==rider) sub_0669a80(h,nullptr,seat);
    seat=index;
    sub_0669a80(h,(Process*)sub_0095ba0(rider),index);
}

// @func 0x0018ece0
// Q14: Check the horse handle before fetching its serial.
bool Unk_RiderCtrl::vf_b8() { return (handle ? horse() : nullptr)!=nullptr; }

// @func 0x0018ed70
bool Unk_RiderCtrl::vf_c0() { return transition!=0; }

// @func 0x0018ed80
void Unk_RiderCtrl::vf_c8() { ++refs; }

// @func 0x0018ed90
void Unk_RiderCtrl::vf_d0() { refs=refs>0?refs-1:0; }

// @func 0x0018edb0
Unk_RiderCtrl::SeatChoice Unk_RiderCtrl::sub_018edb0()
{
    auto h=horse();
    if (!h) return {0,0,false};
    auto player=sub_06691a0(h,0);
    auto rider=sub_06682d0(h,0);
    if (!player) return {U32(rider && rider!=owner()),0,true};
    auto& ctrl=at<void*>(player,0x1180);
    bool back=!ctrl || !slot<bool>(ctrl,0xa8);
    return {U32(back),ctrl?slot<I32>(ctrl,0xb0):0,true};
}
