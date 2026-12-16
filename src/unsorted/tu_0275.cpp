// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 275, 0x024b3c0..0x024b778, 10 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;


// Vtable 0x14976b0
class KnockedDownSkill : public Unk_Skill {
public:
    KnockedDownSkill();
    ~KnockedDownSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
};


// @func 0x0024b3c0
bool sub_024b3c0(Unk_Npc* n)
{
    if (!g_15dee08[0x32]) return false;
    auto faction=at<U8>(n,0x178);
    return !g_1645f10.sub_07ce550(faction,sub_0062a50()) && sub_009a490(n,40);
}

// @func 0x0024b420
KnockedDownSkill::KnockedDownSkill() : Unk_Skill("KnockedDownSkill") {}

// @func 0x0024b450
bool KnockedDownSkill::Think(Unk_Npc* n)
{
    if (!sub_024b3c0(n) || !sub_0418770(g_15dee08) || !slot<bool>(n,0x6c8)) return false;
    auto controller=slot<void*>(n,0x8b8);
    return controller && sub_04147f0(controller);
}

// @func 0x0024b4f0
void KnockedDownSkill::OnEnter(Unk_Npc* n)
{
    if (auto c=slot<void*>(n,0x8b8)) sub_0414680(c);
    if (auto h=sub_03f5870(g_15d5d40,at<U32>(n,0xa8)))
        at<U64>((void*)h,0x88)=0;
}

// @func 0x0024b540
bool KnockedDownSkill::vf_30(Unk_Npc* n)
{
    if (!sub_024b3c0(n) || !slot<bool>(n,0x6c8)) return false;
    auto c=slot<void*>(n,0x8b8);
    if (!c) return true;
    if (auto h=sub_03f5870(g_15d5d40,at<U32>(n,0xa8))) {
        at<float>((void*)h,0x88)=sub_04151c0(c);
        at<float>((void*)h,0x8c)=sub_0414df0(c);
    }
    if (sub_0414dd0(c)) {
        at<U8>(n,0x480)&=~1;
        auto obj=at<void*>(n,0x3e8);
        auto fn=at<void(*)(void*,U32)>(*(void**)obj,0x50);
        fn(obj,at<U32>((void*)sub_04147f0(c),0xc));
        sub_0414900(c,chr(n));
        auto layer=sub_09fa100(sub_07dcc00((NdGameObject*)n),0x7339d08c);
        sub_09cd8e0(layer,0x0f17aea1,nullptr,-1.f);
        return false;
    }
    if (sub_0415070(c)) {
        at<U8>(n,0x480)&=~1;
        slot<void>(at<void*>(n,0x3e8),0x50,0);
        sub_0237d80(chr(n),0,0x76e465f6,nullptr);
    }
    return true;
}

// @func 0x0024b6e0
void KnockedDownSkill::OnExit(Unk_Npc* n)
{
    if (auto h=sub_03f5870(g_15d5d40,at<U32>(n,0xa8)))
        at<U64>((void*)h,0x88)=0;
}

// @func 0x0024b710 sym=_ZN16KnockedDownSkillD2Ev
// @func 0x0024b730 sym=_ZN16KnockedDownSkillD0Ev
KnockedDownSkill::~KnockedDownSkill() {}

// @func 0x0024b760
void KnockedDownSkill::vf_48(Unk_Npc* n) {}

// @func 0x0024b770 sym=_ZN9Unk_Skill12GetStateNameEv
// Unk_Skill's inline default virtual (unk/game-skill.h), emitted here with this TU's skill vtable;
// the base vtable 0x14981e0 holds the same address.
