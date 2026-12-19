// TU 189, 0x016f450..0x0170367, 19 functions. No source path string.
// game/ai/controller inferred by neighbour-interpolation. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

// 0x1492ce0 controller. Candidate layout follows move-performance.cpp.
struct Unk_MoveChoice {
    U32 animId,field_04;
    Unk_Vec4 data[6];
    BoundFrame a,b;
    U64 field_130;
    void* def;
};
static_assert(sizeof(Unk_MoveChoice)==0x140,"choice stride");

class Unk_1492cd0 : public Unk_AnimActionController {
public:
    ~Unk_1492cd0() override;
    void CtrlVf20() override;
    void UpdateStatus() override;
    bool CtrlVf60() const override;
    bool CtrlVf68() const override;
    U32 CtrlVf80() override;
    virtual bool vf_90();
    virtual bool vf_98();
    virtual bool vf_a0();
    virtual bool vf_a8();
    virtual bool vf_b0(int side,const Unk_Vec4* direction);
    virtual bool vf_b8(int side,const Unk_Vec4* direction);
    virtual bool vf_c0(const Unk_Vec4* direction);
    virtual void vf_c8();
    bool sub_016fac0(U32 table,const Unk_Vec4* direction,bool random);
    I32 sub_0170070(U32 table,const Unk_MoveChoice* choices,U32 count);
    bool sub_0170200(U32 animId,Locator* result);
    bool start(Unk_NavCharacter* c,U32 id) {
        if (!c || at<U32>(c,0x30)!=0x72294e11) return false;
        active=true;
        sub_0107320(Unk_NavCharProcess(c),id,0,0,false);
        action.sub_09c9120();
        action.sub_09c80f0(anim(c),0xd831fe14,0,&at<BoundFrame>(c,0xd0),false,false,.4f,.4f,1,2,0);
        return true;
    }
    alignas(16) Unk_AnimActionEx action;
    bool active=false;
    U32 lastTable=0;
    Unk_MoveChoice last;
};
static_assert(sizeof(Unk_1492cd0)==0x210,"factory");

// @func 0x0016f450
Unk_AnimActionController* sub_016f450() { return new Unk_1492cd0; }

// @func 0x0016f4c0 sym=_ZN11Unk_1492cd0D2Ev


// @func 0x0016f4d0 sym=_ZN11Unk_1492cd0D0Ev
Unk_1492cd0::~Unk_1492cd0() {}

// @func 0x0016f4e0
void Unk_1492cd0::CtrlVf20()
{
    action.Reset();
    active=false;
    lastTable=0;
}

// @func 0x0016f510
void Unk_1492cd0::UpdateStatus()
{
    if (auto c=GetCharacter()) if (auto ac=anim(c)) action.Update(ac);
}

// @func 0x0016f550
bool Unk_1492cd0::CtrlVf60() const { return action.m_1c==1; }

// @func 0x0016f560
bool Unk_1492cd0::CtrlVf68() const { return CtrlVf60() && active; }

// @func 0x0016f590
U32 Unk_1492cd0::CtrlVf80()
{
    auto c=(Character*)GetCharacter();
    if (!c) return 0;
    if (!sub_0135b60(c,"melee-charge")) return U32(sub_0136bf0(c))<<28;
    if (auto ac=anim(c)) {
        auto layer=(Unk_AnimStateLayer*)sub_09fade0(ac);
        if (layer) {
            if (auto state=sub_09fbd30(layer)) {
                U32 id=state->sub_09b6a20();
                if (id==0xe53be083 || id==0x06ad7bfd || id==0x46bb2782) return 0x20000000;
            }
        }
    }
    return 0x40000000;
}

// @func 0x0016f630
bool Unk_1492cd0::vf_90()
{
    auto c=GetCharacter();
    auto ac=c ? anim(c) : nullptr;
    if (!ac) return false;
    if (sub_08682a0(c)) sub_086a250(c,0,-1);
    action.sub_09c80f0(ac,0x8b3c0a12,0,nullptr,false,false,.4f,.4f,0,2,0);
    return true;
}

// @func 0x0016f6e0
bool Unk_1492cd0::vf_98()
{
    auto c=GetCharacter();
    auto ac=c ? anim(c) : nullptr;
    if (!ac) return false;
    action.Request(ac,0xa6cfee7d,1,nullptr,-1);
    return true;
}

// @func 0x0016f740
bool Unk_1492cd0::vf_a0() { return start(GetCharacter(),0x840d1523); }

// @func 0x0016f800
bool Unk_1492cd0::vf_a8() { return start(GetCharacter(),0xd331846f); }

// @func 0x0016f8c0
bool Unk_1492cd0::vf_b0(int side,const Unk_Vec4* direction)
{
    auto c=(Character*)GetCharacter();
    if (!c || at<U32>(c,0x30)!=0x72294e11) return false;
    auto params=(void*)sub_0133640(c);
    // The field address is selected, then read [V 0x16f90a].
    return params && sub_016fac0(*(side==1 ? &at<U32>(params,0x138) : &at<U32>(params,0x140)),direction,false);
}

// @func 0x0016f930
bool Unk_1492cd0::vf_b8(int side,const Unk_Vec4* direction)
{
    auto c=(Character*)GetCharacter();
    if (!c || at<U32>(c,0x30)!=0x72294e11) return false;
    auto params=(void*)sub_0133640(c);
    // The field address is selected, then read [V 0x16f97a].
    return params && sub_016fac0(*(side==1 ? &at<U32>(params,0x13c) : &at<U32>(params,0x144)),direction,false);
}

// @func 0x0016f9a0
bool Unk_1492cd0::vf_c0(const Unk_Vec4* direction)
{
    return sub_016fac0(0xe5feeb22,direction,!direction);
}

// @func 0x0016f9c0
void Unk_1492cd0::vf_c8()
{
    auto c=GetCharacter();
    auto ac=c ? anim(c) : nullptr;
    if (!ac) return;
    U32 ids[]={0x18b92640,0x35d63c99};
    for (U32 id:ids) {
        auto layer=(AnimLayer*)sub_09f9d20(ac,id);
        if (!sub_09c6e60(layer)) sub_09f5120(layer, 0, .1f, 1);
    }
    if (CtrlVf60()) {
        sub_09ce110(sub_09fad80(ac),2);
        sub_09cd8e0(sub_09fad80(ac),0x0f17aea1,nullptr,-1);
        action.Reset();
        active=false;
    }
}

// @func 0x0016fac0
bool Unk_1492cd0::sub_016fac0(U32 table,const Unk_Vec4* direction,bool random)
{
    auto c=(Character*)GetCharacter();
    if (!c) return false;
    alignas(16) U8 perf[0x1d0];
    npcMpInit(perf);
    npcMpAdd(perf,c,0xbe79b84f,table);
    auto capacity=npcMpCount(perf);
    Unk_AllocContext ctx={11};
    auto choices=new(&ctx) Unk_MoveChoice[capacity];
    bool ok=false;
    if (choices) {
        Unk_Vec4 forward(axisZ(at<Locator>(c,0x110).m_rot.m));
        auto n=npcMpQuery(perf,c,nullptr,&forward,3,capacity,choices);
        I32 index=-1;
        if (n && direction) {
            auto owner=GetCharacter();
            auto ac=owner ? anim(owner) : nullptr;
            if (ac) {
                auto from=at<Locator>(owner,0x110);
                float best=0;
                for (U32 i=0;i<n;i++) {
                    Locator to;
                    U32 id=choices[i].animId;
                    if (!sub_09dcbd0(ac,id,&from,&to,false,1)) continue;
                    float weight=lastTable==table && last.animId==id ? .5f : 1;
                    float score=weight*dot(to.m_pos.m-from.m_pos.m,direction->m);
                    if (score>best) {
                        best=score;
                        index=i;
                    }
                }
            }
        } else if (n && random) {
            index=sub_0104b20(0,n-1);
            if (lastTable==table && choices[index].animId==last.animId) index=(index+1)%n;
        } else if (n) index=sub_0170070(table,choices,n);
        if (index!=-1) {
            auto& chosen=choices[index];
            ok=start(GetCharacter(),chosen.animId);
            action.sub_09c9150(at<const Unk_AnimActionBlend*>(chosen.def,8),c->m_boundFrame,false);
            if (ok) {
                lastTable=table;
                last=chosen;
            }
        }
    }
    npcMpRemove(perf,c,0xbe79b84f);
    npcMpJobEnd(perf+0x90);
    return ok;
}

// @func 0x00170070
I32 Unk_1492cd0::sub_0170070(U32 table,const Unk_MoveChoice* choices,U32 count)
{
    auto c=(Character*)GetCharacter();
    if (!c) return -1;
    auto scorer=at<void*>(c,0x44c0);
    if (!scorer) return -1;
    I32 selected=-1;
    U32 best=0;
    for (U32 i=0;i<count;i++) {
        U32 id=choices[i].animId;
        Locator end,local;
        if (!sub_0170200(id,&end)) continue;
        sub_0137d00(c,&end,&local);
        float weight=lastTable==table && last.animId==id ? .5f : 1;
        U32 score=U32(float(sub_01be830(scorer,&local))*weight);
        if (score>best) {
            selected=i;
            best=score;
        }
    }
    return selected;
}

// @func 0x00170200
bool Unk_1492cd0::sub_0170200(U32 animId,Locator* result)
{
    auto c=GetCharacter();
    auto ac=c ? anim(c) : nullptr;
    if (!ac) return false;
    auto entry=sub_09f99e0(ac,animId);
    if (!entry || !at<void*>(entry,0x28)) return false;
    auto events=at<void*>(entry,0x48);
    if (!events) return false;
    auto from=at<Locator>(c,0x110);
    float phase=-1;
    for (U32 i=0;i<at<U32>(events,4);i++) {
        auto event=at<U8*>(events,8)+24*i;
        if (sub_0a0c2a0(event)!=0xbbdfcc06) continue;
        float value=sub_09dc530(at<Unk_9f99e0_Clip*>(entry,0x28),sub_0a0c2b0(event));
        if (value>phase) phase=value;
    }
    phase=phase>0 ? phase : 0;
    if (phase>1) phase=1;
    return sub_09dcbd0(ac,animId,&from,result,false,phase);
}
