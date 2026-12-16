// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 292, 0x0263760..0x0264057, 21 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include "unk/behavior-controller.h"
#include "unk/facts.h"
extern Unk_TypeRecord g_160f4f8;
extern ConversationHandle g_16207d0;
I32 sub_0197c20(void*);
bool sub_0105ee0(Character*);
bool sub_01b5960(void*,Unk_Npc*);
Process* sub_0105e80(Character*);
void sub_0105910(Character*,U32);
bool sub_0104d50();

// Same declaration as behavior-throw.cpp.
class BehaviorThrow : public Behavior
{
public:
    struct Params   // 0x20 bytes
    {
        U32                   m_typeId;   // +0x00 [V][N]
        U32                   pad_04;
        Unk_ProcessHandleRec* m_hRec;     // +0x08 [V] target object handle
        U32                   m_hId;      // +0x10 [V]
        U32                   pad_14;
        U32                   field_18;   // +0x18 [V] passed (by address) to the controller
        U32                   pad_1c;

        Params();
    };

    BehaviorThrow(const void* pRawParams);
    virtual ~BehaviorThrow();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);
    Unk_AiEntity* sub_0112740(Unk_Npc* pNpc);

    Params m_params;                                         // +0x38 [V]
    __attribute__((aligned(16))) U8 m_ctrlParams[0xe0];     // +0x60 [V] sub_016c170; filled by throw-probe
    Unk_Vec4 m_targetPos;                                    // +0x140 [V] aimed position (no-probe path)
};   // 0x150 [V]

extern Unk_TypeRecord g_15771c8;   // BehaviorThrow type record


// Vtable 0x1499818
class ThrowAssistSkill : public Unk_Skill {
public:
    ThrowAssistSkill();
    ~ThrowAssistSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    const char* GetStateName() override;
    void vf_80() override;
};

// Vtable 0x14998e8
class Unk_14998e8 : public Unk_SkillState {
public:
    Unk_14998e8(const Unk_SkillStateDesc* d) { m_pDesc = d; }   // descriptor stored after the vptr [V 0x2639c0]
    ~Unk_14998e8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
};

extern Unk_SkillStateDesc g_1587f78;   // Throw

// @func 0x00263760
ThrowAssistSkill::ThrowAssistSkill() : Unk_Skill("ThrowAssistSkill") {}

// @func 0x00263790
const char* ThrowAssistSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x002637c0
bool sub_02637c0(ThrowAssistSkill*,Unk_Npc* n)
{
    auto target=slot<Process*>(n,0xb90);
    if (!target || !Unk_TypeRecordIsA(target->field_38,g_156feb0)) return false;
    auto ctrl=at<void*>(at<void*>(n,0x610),8);
    if (sub_0197c20(at<void*>(ctrl,8))==7) return false;
    auto buddy=at<void*>(n,0xf78);
    return buddy && at<void*>(buddy,0);
}

// @func 0x00263850
bool ThrowAssistSkill::Think(Unk_Npc* n)
{
    if (!sub_02637c0(this,n)) return false;
    if (slot<void*>(n,0x718) && !sub_0105ee0(chr(n))) return false;
    auto p=sub_0095ba0(slot<Process*>(n,0xb90));
    if (!p || slot<bool>(p,0x6c0)) return false;
    auto buddy=at<void*>(n,0xf78);
    return sub_01b5960(buddy?at<void*>(buddy,0):nullptr,n);
}

// @func 0x00263950
void ThrowAssistSkill::OnEnter(Unk_Npc* n) { transition(this,g_1587f78); }

// @func 0x00263970
void sub_0263970(ThrowAssistSkill* skill) { transition(skill,g_1587f78); }

// @func 0x00263990
bool ThrowAssistSkill::vf_30(Unk_Npc* n) { return sub_0253a80(); }

// @func 0x002639a0
void ThrowAssistSkill::OnExit(Unk_Npc* n) {}

// @func 0x002639b0
void ThrowAssistSkill::vf_80() {}

// @func 0x002639c0
Unk_SkillState* sub_02639c0(const Unk_SkillStateDesc* d,void*) { return new Unk_14998e8(d); }

// @func 0x00263a00 sym=_ZN16ThrowAssistSkillD2Ev
// @func 0x00263a20 sym=_ZN16ThrowAssistSkillD0Ev
ThrowAssistSkill::~ThrowAssistSkill() {}

// @func 0x00263a50
void ThrowAssistSkill::vf_48(Unk_Npc* n) {}

// @func 0x00263a60 sym=_ZN11Unk_14998e8D2Ev
// @func 0x00263a70 sym=_ZN11Unk_14998e8D0Ev
Unk_14998e8::~Unk_14998e8() {}

// @func 0x00263a80
void Unk_14998e8::OnEnter()
{
    auto n=GetNpc();
    auto p=slot<Process*>(n,0xb90);
    if (p) {
        auto item=sub_0105e80(chr(n));
        if (!item) {
            sub_0105910(chr(n),sub_0104d50()?0x31826fe5:0xc316475b);
            item=sub_0105e80(chr(n));
        }
        if (item) {
            if (Unk_TypeRecordIsA(item->field_38,&g_160f4f8)) at<I32>(item,0x824)=0;
            BehaviorThrow::Params params;
            params.m_hRec=p->m_pHandle;
            params.m_hId=p->field_8c;
            startChild<BehaviorThrow>(n,params);
            Unk_BoxedValue actor={at<U32>(n,0xa8),0,3},target={p->field_a8,0,3},a={},b={};
            sub_0777390(&g_1642b90,0x5ccc8172,&actor,&target,&a,&b);
            auto buddy=at<void*>(n,0xf78);
            if (buddy && at<Unk_BuddyLookAim*>(buddy,8)) {
                Unk_AiFrame duration;
                duration.m_value=300;
                Unk_ProcessHandle handle={p->m_pHandle,p->field_8c};
                at<Unk_BuddyLookAim*>(buddy,8)->sub_01d34e0(chr(n),handle,duration,2);
            }
            Unk_BoxedValue out,args[4]={};
            sub_0a71ca0(&out,nullptr,0,0x1b7cc6e7,at<Unk_ProcessHandleRec*>(n,0x78),
                        at<U32>(n,0x8c),args,args+1,args+2,args+3);
            FactEntry entries[16];
            FactDictionary facts={entries,16,0};
            actor.m_value=at<U32>(n,0xa8);
            FactEntry first(0xb01c028e,actor);
            sub_0007480(&facts,&first);
            Unk_BoxedValue special={Unk_TypeRecordIsA(p->field_38,&g_15790d0),0,1};
            FactEntry second(0x04702672,special);
            sub_0007480(&facts,&second);
            sub_0016fc0(g_1565d90,0x1d5ce3b2,&facts,&g_16207d0,nullptr);
            return;
        }
    }
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x00263f20
void Unk_14998e8::OnExit()
{
    auto n=GetNpc();
    auto b=child(n);
    bool success=b && (at<U32>(b,8)&3)==3;
    auto item=sub_0105e80(chr(n));
    if (item && Unk_TypeRecordIsA(item->field_38,&g_160f4f8)) at<I32>(item,0x824)=-1;
    runner(n)->DestroyChildBehavior(n);
    if (success) at<I32>(n,0x10d0)=ticks(n);
}

// @func 0x00263fc0
bool Unk_14998e8::Eval()
{
    auto b=child(GetNpc());
    return b && (b->m_status|1)!=3;   // neither failed (2) nor completed (3)
}

// @func 0x00263ff0
void Unk_14998e8::vf_38() {}

// @func 0x00264000
void Unk_14998e8::vf_40() {}

// @func 0x00264010 sym=_GLOBAL__sub_I_tu_0292.cpp
U32 g_1587f68;
U32 g_1587f6c;
U32 g_1587f70;
U32 g_1587f74;
static struct Unk_Init1587f68 {
    Unk_Init1587f68() {
        g_1587f68 = 0;
        g_1587f6c = 150;
        g_1587f70 = 300;
        g_1587f74 = 300;
    }
} s_init1587f68;
Unk_SkillStateDesc g_1587f78(sub_02639c0,"Throw",3);
