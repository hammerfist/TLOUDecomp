// TU 198, 0x0192a40..0x01946f8, 40 functions. No source path string.
// game/ai/controller inferred by neighbour-interpolation. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

#include "unk/joint-modifiers.h"
#include "unk/game-net.h"
void* LookupPointerOrDefault(U32,void*);
void* sub_07e05f0(Process*);
bool sub_0a053b0(void*,void*,U32);
U32 sub_01bdfd0(U32);
Unk_ProcessHandle sub_00bf980(Character*);
U32 sub_0be8610(U32,const char*,bool);
void sub_0becb40(void**,void*);
const char* sub_0874ca0(U32,bool);

// Vtable 0x14942c0, dual simple layers and two full-body actions.
// State 2 is the empty pending transition. Track pairs selected by item type.
struct Unk_PairedTracks { U32 mask,b1,a1,b2,a2; };
class Unk_14942b0 : public Unk_AnimActionController {
public:
    Unk_14942b0();
    ~Unk_14942b0() override;
    void Init(Unk_NavCharacter*,Unk_NavControl*) override;
    void Relocate(I64,uintptr_t,uintptr_t) override;
    void CtrlVf38() override;
    void UpdateStatus() override;
    void CtrlVf58() override;
    bool CtrlVf60() const override;
    virtual void vf_90(U32 next);
    virtual U32 vf_98();
    virtual U32 vf_a0();
    virtual void vf_a8(U32 next,bool force,bool stop);
    virtual void vf_b0();
    virtual bool vf_b8();
    virtual void vf_c0();
    virtual void vf_c8();
    virtual void vf_d0();
    virtual void vf_d8();
    virtual void vf_e0(const BoundFrame*);
    virtual bool vf_e8();
    virtual float vf_f0();
    virtual void vf_f8();
    virtual void vf_100(bool);
    virtual void vf_108();
    virtual void vf_110();
    virtual bool vf_118();
    virtual bool vf_120();
    virtual bool vf_128();
    virtual void vf_130(float,float);
    virtual bool vf_138();
    virtual void vf_140(U32);
    virtual U32 vf_148();
    virtual void vf_150();
    virtual void vf_158();
    virtual void vf_160(U32);
    bool sub_01941e0();
    bool sub_01943d0();
    const Unk_PairedTracks* sub_0194590();
    bool playPair(void*,U32);
    AnimAction a,b,left,right;
    U32 state=1,pending=2;
    bool playing=false,visible=false,enabled=true;
    Unk_AnimTrack main,secondary,trackA[2],trackB[2];
    U32 table=0xdc1d2706;
    bool changed=false,requested=false;
    float phase=0,direction=0;
    static constexpr U32 leftId=0xa0e45840,rightId=0xf39e5c5f;
};
static_assert(sizeof(Unk_14942b0)==0x178,"factory");

static bool fadeFinished(AnimAction& action,void* ac,U32 id)
{
    if (!action.m_1c) return true;
    if (action.m_1c==1) return false;
    auto layer=sub_09fa9e0(ac,id);
    if (sub_09c6e50(layer)>0) sub_09f5120(layer, 0, .3f, 2);
    if (!(slot<float>(layer,8)<=0)) return false;
    action.Reset();
    return true;
}

static void refreshTrack(Unk_AnimTrack& track,void* ac,U32 id)
{
    auto layer=sub_09f9d20(ac,id);
    if (!layer) return;
    auto next=sub_09f9790(ac,track);
    if (next.d!=track.d) {
        bool started=false;
        if (next.m_10) {
            Unk_AnimSimplePlayParams params;
            params.m_08=.1f;
            started=sub_09e1050(layer,next.d,&params);
        }
        sub_09f5120((AnimLayer*)layer, started ? 1.f : 0.f, .1f, 1);
    }
    track=next;
}

// Q14: the action is named by member pointer so its address is formed after the fade call,
// where the original computes it [V 0x193fef lea rdi,[r14+0x58]].
static void stopLayer(void* ac,Unk_14942b0* self,AnimAction Unk_14942b0::* action,U32 id)
{
    auto layer=sub_09f9d20(ac,id);
    if (layer) {
        if (auto inst=sub_09b5ef0(layer)) at<U8>(inst,0x98)|=4;
        sub_09f5120((AnimLayer*)layer, 0, .1f, 1);
        (self->*action).Reset();
    }
}

static ProcessSnapshot* checkedSnapshot(Process* p,bool checked)
{
    auto snapshot=at<ProcessSnapshot*>(p,0x80);
    if (checked && !snapshot) return nullptr;
    bool valid=sub_0a73a90(snapshot);
    if (checked && !valid) return nullptr;
    auto bit=at<U32>((void*)sub_00c6a30(),0x14);
    snapshot=at<ProcessSnapshot*>(p,0x80);
    if (checked && !snapshot) return nullptr;
    if (!(at<U64>(at<void*>(snapshot,8),32+8*(bit>>6))&(U64(1)<<(bit&63)))) return nullptr;
    return snapshot;
}


// @func 0x00192a40
Unk_AnimActionController* sub_0192a40() { return new Unk_14942b0; }

// @func 0x00192a70 sym=_ZN11Unk_14942b0C2Ev
Unk_14942b0::Unk_14942b0() : left(leftId),right(rightId)
{
    main.Set(0x791687e5);
    secondary.Set(0x8f0728e2);
}

// @func 0x00192c70 sym=_ZN11Unk_14942b0D2Ev


// @func 0x00192c80 sym=_ZN11Unk_14942b0D0Ev
Unk_14942b0::~Unk_14942b0() {}

// @func 0x00192c90
void Unk_14942b0::Init(Unk_NavCharacter* c,Unk_NavControl* control)
{
    Unk_AnimActionController::Init(c,control);
    a.Reset();
    b.Reset();
    left.Reset();
    right.Reset();
    vf_150();
}

// @func 0x00192ce0
void Unk_14942b0::Relocate(I64 d,uintptr_t lo,uintptr_t hi)
{
    Unk_AnimActionController::Relocate(d,lo,hi);
}

// @func 0x00192cf0
void Unk_14942b0::CtrlVf38()
{
    auto c=GetCharacter();
    auto ac=anim(c);
    bool ready=fadeFinished(left,ac,leftId);
    if (fadeFinished(right,ac,rightId) && ready) {
        if (pending!=2) {
            vf_a8(pending,false,false);
            pending=2;
        }
        playing=false;
    }
    visible=slot<float>(sub_09fa9e0(ac,leftId),8)>0;
    refreshTrack(main,ac,0x2dcf3713);
    refreshTrack(secondary,ac,0x8f0728e2);
    auto modifier=sub_0a0d160(slot<Unk_JointModifiers*>(c,0x308),2);
    if (!modifier) return;
    auto p=at<Process*>(at<void*>(c,0x78),8);
    auto snapshot=checkedSnapshot(p,false);
    bool desired=at<U32>(snapshot,0x728)!=0 && enabled;
    if (slot<bool>(modifier,0x50)) {
        if ((slot<float>(modifier,0x78)>0)==desired) return;
        if (!desired) { slot<void>(modifier,0x68); return; }
    } else if (!desired) return;
    slot<void>(modifier,0x40);
    slot<void>(modifier,0x70);
}

// @func 0x00193190
void Unk_14942b0::UpdateStatus()
{
    auto ac=anim(GetCharacter());
    a.Update(ac);
    b.Update(ac);
    left.Update(ac);
    right.Update(ac);
}

// @func 0x001931f0
void Unk_14942b0::CtrlVf58() {} // single ret

// @func 0x00193200
bool Unk_14942b0::CtrlVf60() const
{
    bool running=a.m_1c==1 || left.m_1c==1 || b.m_1c==1;
    return const_cast<Unk_14942b0*>(this)->vf_b8() || running;
}

// @func 0x00193230
void Unk_14942b0::vf_90(U32 next)
{
    if (next>1 || next==state) return;
    GetCharacter();
    if (!(next ? sub_01941e0() : sub_01943d0())) vf_a8(next,false,false);
}

// @func 0x001932b0
U32 Unk_14942b0::vf_98() { return state; }

// @func 0x001932c0
U32 Unk_14942b0::vf_a0()
{
    auto c=at<void*>(this,8) ? GetCharacter() : nullptr;
    return c && slot<bool>(c,0x730) ? state : 0;
}

// @func 0x00193300
void Unk_14942b0::vf_a8(U32 next,bool force,bool stop)
{
    if (state==next && !force) return;
    auto c=GetCharacter();
    sub_0874ca0(next,false);
    if (stop) vf_158();
    state=next;
    auto modifier=sub_0a0d160(slot<Unk_JointModifiers*>(GetCharacter(),0x308),2);
    if (modifier) {
        bool active=slot<bool>(modifier,0x50);
        if (next==1) {
            if (!active && enabled) {
                slot<void>(modifier,0x70);
                slot<void>(modifier,0x40);
            }
        } else if (active) slot<void>(modifier,0x48);
    }
    vf_160(next);
    auto layer=sub_09fad80(anim(c));
    if (layer && sub_09ccfd0(layer,0xddd0db46)) sub_09cd8e0(layer,0xddd0db46,nullptr,-1);
    slot<void>(c,0x958);
}

// @func 0x00193430
void Unk_14942b0::vf_b0()
{
    if (CtrlVf60()) return;
    auto c=GetCharacter();
    auto prop=slot<void*>(c,0x718);
    if (prop && sub_06c11b0(prop)==13) {
        struct {
            U64 field_00;
            U32 pad_08,field_0c;
            U64 pad_10;
            U32 kind,flags;
            float values[5];
            U32 pad_34;
            U64 field_38;
        } data={0,0,0,0,11,0,{-1,0,-1,-1,-1},0,0};
        auto gestures=at<void*>(c,0xad0);
        auto point=sub_086b5d0((Character*)c);
        if (slot<bool>(gestures,0x38,0xccdb5df5,&point,&data)) return;
    }
    auto ac=anim(c);
    auto l=sub_09f9d20(ac,leftId);
    auto r=sub_09f9d20(ac,rightId);
    if (sub_09f99e0(ac,0x9e4223d8)) {
        sub_09f5120((AnimLayer*)l, 1, .3f, 1);
        left.FadeToAnim(ac,0x9e4223d8,2,false,false,0,.3f);
    }
    if (sub_09f99e0(ac,0xbd5909c5)) {
        sub_09f5120((AnimLayer*)r, 1, .3f, 1);
        right.FadeToAnim(ac,0xbd5909c5,2,false,false,0,.3f);
    }
    playing=true;
}

// @func 0x001935e0
bool Unk_14942b0::vf_b8() { return playing && visible; }

// @func 0x00193600
void Unk_14942b0::vf_c0() { stopLayer(anim(GetCharacter()),this,&Unk_14942b0::left,leftId); }

// @func 0x00193670
void Unk_14942b0::vf_c8()
{
    auto c=(Character*)GetCharacter();
    auto prop=slot<Process*>(c,0x718);
    if (!prop) return;
    if (sub_06c11b0(prop)==13) {
        auto controller=at<void*>(c,0xad0);
        auto point=sub_086b5d0(c);
        slot<void>(controller,0x38,0xccdb5df5,&point,nullptr);
        Unk_SsAnimateParams params;
        params.m_animId=0x0283a5db;
        Unk_BoxedValue msg={0,0,15},empty={},result;
        sub_0becb40((void**)&msg.m_value,&params);
        sub_0a71ca0(&result,c ? c->m_pHandle : nullptr,c ? c->field_8c : 0,0x09a3f435,
                     prop->m_pHandle,prop->field_8c,&msg,&empty,&empty,&empty);
    }
    auto ac=anim(c);
    auto layer=sub_09f9d20(ac,rightId);
    if (!layer) return;
    U32 id=sub_0be8610(sub_06c0f30(prop),"-fire-recoil",true);
    if (sub_09f99e0(ac,id)) {
        sub_09f5120((AnimLayer*)layer, 1, 0, 1);
        Unk_AnimSimplePlayParams params;
        params.m_89=1;
        sub_09e1050(layer,id,&params);
    }
}

// @func 0x001938d0
void Unk_14942b0::vf_d0()
{
    auto c=GetCharacter();
    a.sub_09c80f0(anim(c),0xd8815ab8,0,nullptr,false,false,.4f,.4f,1,2,0);
    if (!slot<bool>(c,0xa28)) slot<void>(c,0xa20,0,0);
}

// @func 0x00193970
void Unk_14942b0::vf_d8()
{
    auto c=GetCharacter();
    b.sub_09c80f0(anim(c),0x9c52cc37,0,nullptr,false,false,.4f,.4f,1,2,0);
    slot<void>(c,0xa20,0,0);
}

// @func 0x001939f0
void Unk_14942b0::vf_e0(const BoundFrame* frame)
{
    auto c=GetCharacter();
    a.sub_09c80f0(anim(c),0x5698c68f,0,frame,false,false,.4f,.4f,1,2,0);
    if (!slot<bool>(c,0xa28)) slot<void>(c,0xa20,0,0);
}

// @func 0x00193a90
bool Unk_14942b0::vf_e8()
{
    auto ac=anim(GetCharacter());   // Q14: the controller is fetched before the action's address is formed
    return a.Request(ac,0xaf443dc1,1,nullptr,-1);
}

// @func 0x00193ad0
float Unk_14942b0::vf_f0()
{
    auto c=GetCharacter();
    return c ? a.GetAnimPhase(anim(c)) : -1;
}

// @func 0x00193b10
void Unk_14942b0::vf_f8() { vf_c0(); vf_158(); }

// @func 0x00193b40
void Unk_14942b0::vf_100(bool value) { enabled=value; }

// @func 0x00193b50
void Unk_14942b0::vf_108()
{
    if (!requested) {
        GetCharacter();
        changed=requested=true;
    }
}

// @func 0x00193b80
void Unk_14942b0::vf_110()
{
    if (requested) {
        GetCharacter();
        changed=true;
        requested=false;
    }
}

// @func 0x00193bb0
bool Unk_14942b0::vf_118() { return requested; }

// @func 0x00193bc0
bool Unk_14942b0::vf_120() { return phase>.9f; }

// @func 0x00193be0
bool Unk_14942b0::vf_128()
{
    if (changed) return false;
    if (direction<=1.17549435e-38f) return phase<.9f;
    return phase>=.9f;
}

// @func 0x00193c30
void Unk_14942b0::vf_130(float amount,float dir)
{
    changed=false;
    direction=dir;
    phase=dir<1.17549435e-38f ? 1-amount : amount;
}

// @func 0x00193c70
bool Unk_14942b0::vf_138()
{
    auto c=GetCharacter();
    auto prop=slot<void*>(c,0x718);
    bool result=true;   // Q14: result variable instead of early returns, for the shared exit
    if (prop && sub_06c11b0(prop)==13) {
        if (slot<I32>(at<void*>(c,0xad0),0x70,0xccdb5df5)>=0) {
            result=false;
        } else {
            auto ac=anim(c);
            auto first=(void*)sub_09fabc0(ac,0xc2b22d8a);
            auto second=(void*)sub_09fabc0(ac,0xcf305d88);
            if (slot<float>(second,8)>0 || slot<float>(first,8)>0) result=false;
        }
    }
    return result;
}

// @func 0x00193d20
void Unk_14942b0::vf_140(U32 id) { table=id; }

// @func 0x00193d30
U32 Unk_14942b0::vf_148() { return table; }

// @func 0x00193d40
void Unk_14942b0::vf_150()
{
    auto names=sub_0194590();
    trackA[0].Set(names ? names->a1 : 0xa25a7a5c);
    trackB[0].Set(names ? names->b1 : 0x7fa2681c);
    trackA[1].Set(names ? names->a2 : 0xc8326ead);
    trackB[1].Set(names ? names->b2 : 0x15ca7ced);
}

// @func 0x00193f90
void Unk_14942b0::vf_158()
{
    auto ac=anim(GetCharacter());
    stopLayer(ac,this,&Unk_14942b0::left,leftId);
    stopLayer(ac,this,&Unk_14942b0::right,rightId);
    pending=2;
}

// @func 0x00194060
void Unk_14942b0::vf_160(U32 next)
{
    GetCharacter();
    sub_0874ca0(next,false);
    auto c=Unk_NavCharProcess(GetCharacter());
    if (!c) return;
    auto prop=slot<NdAttachableObject*>(c,0x718);
    if (!prop) return;
    auto system=sub_07e05f0(c);
    if (!system) return;
    U8 primary=g_115ae20.m_value,secondarySlot=g_115ae20.m_value;
    U32 id=0x61a48e01;
    if (auto npc=sub_0095ba0(c)) {
        RECON_ASSERT(at<void*>(npc,0x1040),"m_pInfo",".\\game/ai/skill/archetype.h","GetInfo",0x24);
        if (at<U8>(at<void*>(npc,0x1040),0x38)) id=0xe446a2ce;
    }
    sub_0a053b0(system,&primary,id);
    auto other=sub_01bdfd0(sub_06c11b0(prop));
    if (other) sub_0a053b0(system,&secondarySlot,other);
    auto current=at<U8>(prop,0x544);
    if (next==1 && primary!=current && primary!=g_115ae20.m_value) prop->sub_07d5010(id);
    if (next==0 && secondarySlot!=current && secondarySlot!=g_115ae20.m_value) prop->sub_07d5010(other);
}

bool Unk_14942b0::playPair(void* ac,U32 next)
{
    auto l=sub_09f9d20(ac,leftId);
    auto r=sub_09f9d20(ac,rightId);
    auto& x=trackA[next];
    auto& y=trackB[next];
    x=sub_09f9790(ac,x);
    y=sub_09f9790(ac,y);
    if (!x.m_10) return false;
    auto active=at<U32>(l,0x84) ? sub_09e1350(l,0) : nullptr;
    if (!active || at<void*>(active,0x60)!=x.m_10) {
        left.FadeToAnim(ac,at<U32>(x.m_10,0x18),2,false,false,0,.3f);
        sub_09f5120((AnimLayer*)l, 1, .2f, 1);
        right.FadeToAnim(ac,y.d,2,false,false,0,.3f);
        sub_09f5120((AnimLayer*)r, 1, .2f, 1);
    }
    pending=next;
    return true;
}

// @func 0x001941e0
bool Unk_14942b0::sub_01941e0()
{
    auto c=GetCharacter();
    if (auto ctrl=slot<void*>(c,0x2d0)) slot<void>(ctrl,0x40);
    return playPair(anim(c),1);
}

// @func 0x001943d0
bool Unk_14942b0::sub_01943d0() { return playPair(anim(GetCharacter()),0); }

// @func 0x00194590
const Unk_PairedTracks* Unk_14942b0::sub_0194590()
{
    auto data=LookupPointerOrDefault(table,nullptr);
    if (!data) return nullptr;
    auto c=(Character*)GetCharacter();
    ProcessSnapshot* snapshot=nullptr;
    if (c && c->m_pHandle && c->field_8c) {
        auto obj=at<Process*>(c->m_pHandle,8);
        if (obj && obj->field_8c==c->field_8c) snapshot=checkedSnapshot(obj,true);
    }
    U32 kind=0;
    if (snapshot) kind=at<U32>(snapshot,0x734);
    else {
        Unk_ScopedProcessWriteLock lock("",0,"");
        c=(Character*)GetCharacter();
        auto h=sub_00bf980(c);
        auto p=h.m_pRec && h.m_id ? at<Process*>(h.m_pRec,8) : nullptr;
        if (p && p->field_8c==h.m_id) kind=sub_06c11b0(slot<void*>(c,0x718));
    }
    auto names=at<Unk_PairedTracks*>(data,0);
    U32 mask=1u<<(kind&31);
    for (U32 i=0;i<at<U32>(data,8);i++) if (names[i].mask&mask) return names+i;
    return nullptr;
}
