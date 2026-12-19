// TU 190, 0x0170370..0x0171063, 17 functions. No source path string.
// game/ai/controller inferred by neighbour-interpolation. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

#include "unk/game-anim.h"

// NPC flashlight [I: 0x170d1f and 0x170f25 overlay set arguments].
extern U8 g_157dc29;
void sub_0becb40(void**,void*);
SsAnimate* npcScriptController(const void*,U32) __asm__("_ZNK24Unk_AnimationControllers19GetScriptControllerEj");

class Unk_1492db0 : public Unk_AnimActionController {
public:
    ~Unk_1492db0() override;
    void Relocate(I64 delta,uintptr_t lo,uintptr_t hi) override;
    void CtrlVf38() override;
    void UpdateStatus() override;
    bool CtrlVf60() const override;
    void CtrlVf78() override;
    virtual void vf_90(bool draw,const U32* mode);
    virtual bool vf_98();
    virtual bool vf_a0();
    virtual bool vf_a8();
    void sub_0170640(Character* npc,bool force);
    void sub_0170960(Character* npc,void* settings);
    bool sub_0170aa0(Character* npc,void* settings);
    bool sub_0170d60(Character* npc,void* settings);
    bool sub_0170f70(void* gestures,void* ac);
    bool transition(Character* npc,void* settings,bool draw);
    bool drawn=false,requested=false;
    U32 mode=0;
    bool hasMode=false;
    U32 state=0,gesture=0;   // the factory zeroes both with one qword store
    I32 delay=0;
};
static_assert(sizeof(Unk_1492db0)==0x30,"factory");

static Unk_AnimSimpleLayer* flashlightLayer(Character* npc)
{
    auto ac=anim(npc);
    return ac ? sub_09f9d20(ac,0x17cb984d) : nullptr;
}

static Unk_BoxedValue flashlightMessage(Character* npc,U32 id,U32 value,Unk_BoxedValue b={},Unk_BoxedValue c={})
{
    Unk_BoxedValue out,a={value,0,3},empty={};
    sub_0a71ca0(&out,nullptr,0,id,npc ? npc->m_pHandle : nullptr,npc ? npc->field_8c : 0,&a,&b,&c,&empty);
    return out;
}


// @func 0x00170370
Unk_AnimActionController* sub_0170370() { return new Unk_1492db0; }

// @func 0x001703c0 sym=_ZN11Unk_1492db0D2Ev


// @func 0x001703d0 sym=_ZN11Unk_1492db0D0Ev
Unk_1492db0::~Unk_1492db0() {}

// @func 0x001703e0
void Unk_1492db0::Relocate(I64 delta,uintptr_t lo,uintptr_t hi)
{
    Unk_AnimActionController::Relocate(delta,lo,hi);
}

// @func 0x001703f0
void Unk_1492db0::CtrlVf38()
{
    auto npc=sub_0095ba0(Unk_NavCharProcess(GetCharacter()));
    if (!npc) return;
    RECON_ASSERT(at<void*>(npc,0x1040),"m_pInfo",".\\game/ai/skill/archetype.h","GetInfo",0x24);
    auto settings=at<void*>(at<void*>(npc,0x1040),0xd8);
    if (!settings) return;
    sub_0170640(npc,false);
    sub_0170960(npc,settings);
    if (state) return;
    bool changed=false;
    if (!drawn && requested) changed=sub_0170aa0(npc,settings);
    if (drawn && !requested) changed=sub_0170d60(npc,settings);
    if (changed) drawn=requested;
}

// @func 0x001704f0
void Unk_1492db0::UpdateStatus()
{
    auto npc=sub_0095ba0(Unk_NavCharProcess(GetCharacter()));
    if (!npc) return;
    if (auto layer=flashlightLayer(npc))
        if (g_157dc29) sub_09c6e90((AnimLayer*)layer,.2f,1);
    if (state!=1 && state!=2) return;
    if (gesture) {
        auto owner=sub_0095ba0(Unk_NavCharProcess(GetCharacter()));
        if (!owner) return;
        auto ctrl=at<void*>(owner,0xad0);
        if (!ctrl) return;
        // Q14: the slot is fetched before the argument is read, as at 0x170585.
        auto fn=at<I32(*)(void*,U32)>(at<void*>(ctrl,0),0x78);
        if (fn(ctrl,gesture)>=0) return;
    }
    sub_0170640(npc,true);
    state=0;
}

// @func 0x001705b0
bool Unk_1492db0::CtrlVf60() const { return false; }

// @func 0x001705c0
void Unk_1492db0::CtrlVf78() {}

// @func 0x001705d0
void Unk_1492db0::vf_90(bool draw,const U32* value)
{
    requested=draw;
    // Q14: if-form keeps the two selects as one branch (mov ecx,0; je), as at 0x1705de.
    U32 m=0;
    bool has=false;
    if (value) {
        m=*value;
        has=true;
    }
    mode=m;
    hasMode=has;
}

// @func 0x001705f0
bool Unk_1492db0::vf_98() { return vf_a8() && requested; }

// @func 0x00170620
bool Unk_1492db0::vf_a0() { return requested; }

// @func 0x00170630
bool Unk_1492db0::vf_a8() { return state==0; }

// @func 0x00170640
void Unk_1492db0::sub_0170640(Character* npc,bool force)
{
    if (state!=1 && state!=2) return;
    float phase=1;
    if (!force) {
        auto ctrl=at<void*>(npc,0xad0);
        if (!ctrl) return;
        phase=slot<float>(ctrl,0x90,1);
        if (!(phase>=0)) return;
    }
    if (phase>=.5f && state==1) flashlightMessage(npc,0xfc5ef2e6,0xe446a2ce);
    if (phase>=.7f && state==2) flashlightMessage(npc,0xfc5ef2e6,0x26bf9628);
}

// @func 0x00170960
void Unk_1492db0::sub_0170960(Character* npc,void* settings)
{
    if (g_157dc29) return;
    auto ctrl=at<void*>(npc,0xad0);
    if (!ctrl) return;
    U32 id=at<U32>(settings,0xa8);
    if (!id) return;
    auto ac=anim(npc);
    if (!ac) return;
    if (!sub_0170f70(ctrl,ac)) {
        delay=1;
        I32 index=slot<I32>(ctrl,0x78,id);
        if (index>=0) slot<void>(ctrl,0x48,index,0);
    } else if (slot<bool>(ctrl,0x80,1,3)) {
        if (delay) { --delay; return; }
        struct {
            U64 field_00;
            U32 pad_08,target;
            Character* npc;
            U32 kind;
            U8 flags[4];
            float params[5];
            U32 pad_34;
            U64 field_38;
        } data={0,0,0x6cc50261,npc,3,{}, {-1,0,-1,-1,-1},0,0};
        Unk_Vec4 zero(_mm_setzero_ps());
        slot<void>(ctrl,0x38,id,&zero,&data);
    }
}

bool Unk_1492db0::transition(Character* npc,void* settings,bool draw)
{
    gesture=0;
    bool instant=hasMode && !mode;
    float fade=instant ? 0 : .3f;
    if (!instant) {
        U32 id=at<U32>(settings,draw ? 0x9c : 0xa0);
        if (id) {
            Unk_Vec4 zero(_mm_setzero_ps());
            Unk_BoxedValue point={0,0,10},ref={0,0,9};
            sub_0becb40((void**)&point.m_value,&zero);
            sub_0becb40((void**)&ref.m_value,nullptr);
            if (!U8(flashlightMessage(npc,0x1f300d49,id,point,ref).m_value)) return false;
            gesture=id;
        }
    }
    U32 layerAnim=draw ? at<U32>(settings,0xac) : 0;
    if (!draw || layerAnim) {
        if (auto layer=flashlightLayer(npc)) {
            if (g_157dc29) sub_09c6e90((AnimLayer*)layer,.2f,1);
            else {
                if (draw) {
                    Unk_AnimSimplePlayParams params;
                    params.m_08=fade;
                    sub_09e1050(layer,layerAnim,&params);
                }
                sub_09f5120((AnimLayer*)layer, draw ? 1.f : 0.f, fade, 1);
            }
        }
    }
    if (auto ac=anim(npc)) {
        if (auto overlays=at<Unk_AnimOverlays*>(ac,0x48)) {
            if (auto prefix=slot<const char*>(npc,0xa80))
                overlays->sub_09ee180(sub_0108c90(prefix,"flashlight",draw ? "drawn" : "holstered"),false);
        }
    }
    state=draw ? 1 : 2;
    mode=0;
    hasMode=false;
    return true;
}

// @func 0x00170aa0
bool Unk_1492db0::sub_0170aa0(Character* npc,void* settings)
{
    return transition(npc,settings,true);
}

// @func 0x00170d60
bool Unk_1492db0::sub_0170d60(Character* npc,void* settings)
{
    return transition(npc,settings,false);
}

// @func 0x00170f70
bool Unk_1492db0::sub_0170f70(void* gestures,void* ac)
{
    if (state || !requested) return false;
    auto owner=sub_0866f30(Unk_NavCharProcess(GetCharacter()));
    if (owner) {
        if (auto controls=at<void*>(owner,0x610)) {
            auto script=npcScriptController(controls,0x18);
            if (script && slot<bool>(script,0x10)) {
                float threshold=at<float>(script,0xb4);
                if (threshold>=0 && script->sub_075d8a0()>=threshold) return true;
            }
        }
    }
    if (auto layer=(Unk_AnimStateLayer*)sub_09fade0(ac)) {
        if (auto instance=sub_09fbd30(layer))
            if (instance->sub_09e2b40()==0x679d97eb) return true;
    }
    auto def=sub_027ec80(slot<U32>(gestures,0xa8));
    return def && at<U32>((void*)def,0x80)==0xa399fa92;
}
