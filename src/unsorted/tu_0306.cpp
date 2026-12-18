// TU 306, skill table (vtable 0x149b178). No original path. Reconstructed by pending1.
// Class name and type of the symbol lookup table inferred.
#include "unk/skill-fsm.h"

const void* LookupPointer(U32);
class Unk_SkillTable {
public:
    explicit Unk_SkillTable(Unk_Npc*);
    virtual ~Unk_SkillTable();
    void Install(Unk_Npc*,U32,Unk_Skill*);
    void Relocate(intptr_t,uintptr_t,uintptr_t);
    Unk_Skill** slots;
};

// The concrete classes are private to their own translation units.
// Use the constructor symbols and allocation sizes observed in 0x275ab0.
void constructIdleSkill(void*) asm("_ZN9IdleSkillC2Ev");
void constructScriptSkill(void*) asm("_ZN11ScriptSkillC2Ev");
void constructThrowAssistSkill(void*) asm("_ZN16ThrowAssistSkillC2Ev");
void constructAvoidSkill(void*) asm("_ZN10AvoidSkillC2Ev");
void constructInfectedThrowSkill(void*) asm("_ZN18InfectedThrowSkillC2Ev");
void constructInfectedAmbushSkill(void*) asm("_ZN19InfectedAmbushSkillC2Ev");
void constructInfectedLightReactSkill(void*) asm("_ZN23InfectedLightReactSkillC2Ev");
void constructInfectedOnFireSkill(void*) asm("_ZN19InfectedOnFireSkillC2Ev");
void constructInfectedChaseSkill(void*) asm("_ZN18InfectedChaseSkillC2Ev");
void constructInfectedSearchSkill(void*) asm("_ZN19InfectedSearchSkillC2Ev");
void constructInfectedFollowSkill(void*) asm("_ZN19InfectedFollowSkillC2Ev");
void constructInfectedSleepSkill(void*) asm("_ZN18InfectedSleepSkillC2Ev");
void constructInfectedWanderSkill(void*) asm("_ZN19InfectedWanderSkillC2Ev");
void constructTurretSkill(void*) asm("_ZN11TurretSkillC2Ev");
void sub_066ece0(void*);
void constructSurpriseSkill(void*) asm("_ZN13SurpriseSkillC2Ev");
void constructPanicSkill(void*) asm("_ZN10PanicSkillC2Ev");
void constructHideSkill(void*) asm("_ZN9HideSkillC2Ev");
void constructChargeSkill(void*) asm("_ZN11ChargeSkillC2Ev");
void constructEscapeSkill(void*) asm("_ZN11EscapeSkillC2Ev");
void constructDefendSkill(void*) asm("_ZN11DefendSkillC2Ev");
void constructPickupWeaponSkill(void*) asm("_ZN17PickupWeaponSkillC2Ev");
void constructThrowGrenadeSkill(void*) asm("_ZN17ThrowGrenadeSkillC2Ev");
void constructInvestigateSkill(void*) asm("_ZN16InvestigateSkillC2Ev");
void constructSearchSkill(void*) asm("_ZN11SearchSkillC2Ev");
void constructCloseInSkill(void*) asm("_ZN12CloseInSkillC2Ev");
void constructFlankSkill(void*) asm("_ZN10FlankSkillC2Ev");
void constructApproachSkill(void*) asm("_ZN13ApproachSkillC2Ev");
void constructAdvanceSkill(void*) asm("_ZN12AdvanceSkillC2Ev");
void constructCombatSkill(void*) asm("_ZN11CombatSkillC2Ev");
void constructMeleeSkill(void*) asm("_ZN10MeleeSkillC2Ev");
void constructCombatFollowSkill(void*) asm("_ZN17CombatFollowSkillC2Ev");
void constructFollowSkill(void*) asm("_ZN11FollowSkillC2Ev");
void constructExploreSkill(void*) asm("_ZN12ExploreSkillC2Ev");
void constructLeadSkill(void*) asm("_ZN9LeadSkillC2Ev");
void constructNetSkill(void*) asm("_ZN8NetSkillC2Ev");
void constructPrototypeSkill(void*) asm("_ZN14PrototypeSkillC2Ev");
void constructKnockedDownSkill(void*) asm("_ZN16KnockedDownSkillC2Ev");
void constructPickupFirearmSkill(void*) asm("_ZN18PickupFirearmSkillC2Ev");

// @func 0x00275ab0
Unk_SkillTable::Unk_SkillTable(Unk_Npc* n) : slots(new Unk_Skill*[41]())
{
    auto add=[&](U32 index,size_t size,void (*ctor)(void*)) {
        if (sub_009a490(n,index)) {
            auto skill=(Unk_Skill*)operator new(size);
            ctor(skill);
            Install(n,index,skill);
        }
    };
    add(36,0x90,constructIdleSkill);
    add(0,0x190,constructScriptSkill);
    add(37,0x80,constructThrowAssistSkill);
    add(38,0x88,constructAvoidSkill);
    add(3,0x98,constructInfectedThrowSkill);
    add(4,0x90,constructInfectedAmbushSkill);
    add(5,0x90,constructInfectedLightReactSkill);
    add(6,0x80,constructInfectedOnFireSkill);
    add(7,0xa0,constructInfectedChaseSkill);
    add(8,0xb0,constructInfectedSearchSkill);
    add(9,0xa0,constructInfectedFollowSkill);
    add(11,0xa0,constructInfectedSleepSkill);
    add(10,0xb0,constructInfectedWanderSkill);
    add(29,0xd0,constructTurretSkill);
    add(30,0xa0,sub_066ece0);
    add(20,0x80,constructSurpriseSkill);
    add(18,0x88,constructPanicSkill);
    add(22,0x88,constructHideSkill);
    add(28,0x80,constructChargeSkill);
    add(31,0x80,constructEscapeSkill);
    add(27,0x98,constructDefendSkill);
    add(26,0x98,constructPickupWeaponSkill);
    add(25,0x80,constructThrowGrenadeSkill);
    add(21,0x250,constructInvestigateSkill);
    add(12,0x130,constructSearchSkill);
    add(15,0x80,constructCloseInSkill);
    add(19,0x790,constructFlankSkill);
    add(16,0x88,constructApproachSkill);
    add(17,0x88,constructAdvanceSkill);
    add(23,0x90,constructCombatSkill);
    add(24,0xb0,constructMeleeSkill);
    add(32,0xb8,constructCombatFollowSkill);
    add(33,0xc0,constructFollowSkill);
    add(34,0x2d0,constructExploreSkill);
    add(35,0x80,constructLeadSkill);
    add(39,0x80,constructNetSkill);
    add(1,0x80,constructPrototypeSkill);
    add(40,0x80,constructKnockedDownSkill);
    add(2,0x98,constructPickupFirearmSkill);
}

// @func 0x00276500
void Unk_SkillTable::Install(Unk_Npc* n,U32 index,Unk_Skill* skill)
{
    if (index<=40) {
        slots[index]=skill;
        skill->Init(n,index);
    }
}

// @func 0x00276520 sym=_ZN14Unk_SkillTableD2Ev
// @func 0x00276580 sym=_ZN14Unk_SkillTableD0Ev
Unk_SkillTable::~Unk_SkillTable()
{
    for (int i=0;i<41;++i) delete slots[i];
    delete[] slots;
}

template<class T> static void adjust(T*& p,intptr_t delta,uintptr_t lo,uintptr_t hi)
{
    char* q=(char*)p;
    if (q<(char*)hi && q>=(char*)lo && q) p=(T*)(q+delta);
}

// @func 0x002765e0
void Unk_SkillTable::Relocate(intptr_t delta,uintptr_t lo,uintptr_t hi)
{
    for (int i=0;i<41;++i) {
        if (slots[i]) slots[i]->vf_20(delta,lo,hi);
        adjust(slots[i],delta,lo,hi);
    }
    adjust(slots,delta,lo,hi);
}

// @func 0x00276670
Unk_Skill* sub_0276670(const void* p,U32 index)
{
    return index<=40 ? ((const Unk_SkillTable*)p)->slots[index] : nullptr;
}

// @func 0x00276690
const char* sub_0276690(void* p,U32 index)
{
    auto s=sub_0276670(p,index);
    return s?s->m_pName:nullptr;
}

// @func 0x002766b0
const char* sub_02766b0(U32 id)
{
    struct Entry { U32 id; const char* name; U64 field_10; };
    struct Table { Entry* entries; U32 count; };
    auto table=(const Table*)LookupPointer(0xf435a940);
    if (!table) return "<null>";
    for (U32 i=0;i<table->count;++i)
        if (table->entries[i].id==id) return table->entries[i].name;
    return "<unknown>";
}
