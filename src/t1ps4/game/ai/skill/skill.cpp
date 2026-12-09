// t1ps4/src/game/ai/skill/skill.cpp (TU 282, 0x253780..0x253d7c, 11 functions; 10 reconstructed).
// Reconstruction by opus55-speech-1.  Path from the assert strings.
//
// The AI skill base class (vtable 0x14981e0, address point 0x14981f0; the base of every
// skill vtable in 0x14969e0..0x149b1c8, e.g. NetSkill in net-skill.cpp).  A skill owns a
// finite state machine (ndlib/util/finite-state-machine.cpp, Unk_Fsm_14f2948) at +0x08
// whose derived vtable is 0x14982b0, an owner set by Init (+0x68, the object whose
// m_pInfo is read through archetype.h's GetInfo), a name and its string id, and a
// 24-bit field: the skill number (low 16 bits, DC::kAiArchetypeSkillCount = 0x29 until
// Init) and flags (bit 16 high priority, bit 17 requested high priority).
//
// Not reconstructed (UNRESOLVED, notes in the DB): slot 0xb8 0x253ab0, a target test
// (process flag +0x144 bit 1, sub_020c9f0, squared distance against params +0x10, then
// the angle acosf(dot(normalised a - owner+0x110, b - owner+0x110)) against params +0x20).
//
// Names with image evidence: Init, SetHighPriority (assert function names), m_skillNum,
// DC::kAiArchetypeSkillCount (assert expression), GetInfo / m_pInfo (archetype.h assert).
// Class names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/ndlib-util.h"

#define SKILL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/skill.cpp"
#define ARCHETYPE_H ".\\game/ai/skill/archetype.h"

void operator delete(void* p);
uint32_t StringToStringId(const char* str, bool flag);   // 0xbe85e0

static const int kAiArchetypeSkillCount = 0x29;   // DC::kAiArchetypeSkillCount [N]

// One skill entry of the archetype info's list (0x18 bytes). [V offsets]
struct Unk_ArchetypeSkillDef
{
    int32_t  m_skillNum;    // +0x00
    uint8_t  pad_04[0x0c];
    int32_t  m_priority;    // +0x10 1 = high priority [I]
    uint32_t pad_14;
};
struct Unk_ArchetypeSkillList
{
    Unk_ArchetypeSkillDef* m_pDefs;   // +0x00
    uint32_t               m_count;   // +0x08
};
struct Unk_ArchetypeInfo
{
    uint8_t                 pad_00[0x20];
    Unk_ArchetypeSkillList* m_pSkills;   // +0x20
};

// Owner of a skill (archetype.h; only m_pInfo is read here).
struct Unk_Archetype
{
    uint8_t            pad_0000[0x1040];
    Unk_ArchetypeInfo* m_pInfo;   // +0x1040 [N]

    // archetype.h GetInfo (assert line 0x24).
    Unk_ArchetypeInfo* GetInfo() const
    {
        RECON_ASSERT(m_pInfo, "m_pInfo", ARCHETYPE_H, "GetInfo", 0x24);
        return m_pInfo;
    }
};

// The skill's state machine (vtable 0x14982b0).  The base constructor (inlined into the
// skill constructor) zeroes every member.
class Unk_SkillFsm : public Unk_Fsm_14f2948
{
public:
    virtual ~Unk_SkillFsm();
};

class Unk_Skill
{
public:
    Unk_Skill(const char* name);
    virtual ~Unk_Skill();
    virtual void     vf_10(Unk_Archetype* pOwner);                     // 0x241250 (Init's tail call)
    virtual void     vf_18();                                          // 0x241260
    virtual void     vf_20(intptr_t delta, uintptr_t lo, uintptr_t hi);   // relocate
    virtual void     vf_28();  virtual void vf_30();  virtual void vf_38();
    virtual void     vf_40();  virtual void vf_48();  virtual void vf_50();
    virtual void     vf_58();  virtual void vf_60();  virtual void vf_68();
    virtual uint32_t vf_70();                                          // 0x241290 state size for the FSM

    void Init(Unk_Archetype* pOwner, int32_t skillNum);
    void SetHighPriority(bool highPriority);
    void sub_0253a00();
    bool sub_0253a80();

    Unk_SkillFsm   m_fsm;            // +0x08 [V]
    Unk_Archetype* m_pOwner;         // +0x68 [V]
    const char*    m_pName;          // +0x70 [V]
    uint32_t       m_nameId;         // +0x78 [V]
    int32_t        m_skillNum : 16;  // +0x7c [N]
    uint32_t       m_highPriority : 1;         // bit 16 [I]
    uint32_t       m_wantHighPriority : 1;     // bit 17 [I]
    uint32_t       m_flag18 : 1;               // bit 18
};

// ===========================================================================

// @func 0x00253780 sym=_ZN9Unk_SkillC2EPKc
// Base constructor (39 callers: every skill constructor, e.g. NetSkill::NetSkill).
Unk_Skill::Unk_Skill(const char* name)
{
    m_skillNum = kAiArchetypeSkillCount;
    m_highPriority = 0;
    m_wantHighPriority = 0;
    m_flag18 = 0;
    m_pName = name;
    m_nameId = StringToStringId(name, true);
    m_pOwner = NULL;
}

// @func 0x00253800
// Name: Init [string-evidence: assert function name; expression
// 'm_skillNum == DC::kAiArchetypeSkillCount', message 'Attempt to reinitialize skill %s
// (skill num %d)', line 0x17].  Callers sub_0275ab0, sub_0276500.
void Unk_Skill::Init(Unk_Archetype* pOwner, int32_t skillNum)
{
    RECON_ASSERTF(m_skillNum == kAiArchetypeSkillCount, "m_skillNum == DC::kAiArchetypeSkillCount",
                  SKILL_FILE, "Init", 0x17, "Attempt to reinitialize skill %s (skill num %d)",
                  m_pName, skillNum);
    m_skillNum = skillNum;
    m_pOwner = pOwner;
    SetHighPriority(m_wantHighPriority);
    uint32_t stateSize = vf_70();
    m_fsm.InitRaw(this, stateSize >= 0x20 ? stateSize : 0x20, 0);
    vf_10(pOwner);
}

// @func 0x002538f0
// Name: SetHighPriority [string-evidence: assert function name, expression '!"Attempt to set
// a skill to high priority that has no high-priority def in DC"', line 0x4d].  Sets the
// flag only when the owner's info lists this skill with priority 1.  Callers Init,
// sub_00ad810, sub_00dacf0, sub_00dadb0.
void Unk_Skill::SetHighPriority(bool highPriority)
{
    if (!highPriority) {
        m_highPriority = 0;
        return;
    }
    const Unk_ArchetypeSkillList* pList = m_pOwner->GetInfo()->m_pSkills;
    if (pList->m_count == 0)
        return;
    bool found = false;
    for (uint32_t i = 0; i < pList->m_count; ++i) {
        if (m_skillNum == pList->m_pDefs[i].m_skillNum) {
            found = true;
            if (pList->m_pDefs[i].m_priority == 1) {
                m_highPriority = 1;
                return;
            }
        }
    }
    if (found)
        RECON_ASSERT_FAIL("!\"Attempt to set a skill to high priority that has no high-priority def in DC\"",
                          SKILL_FILE, "SetHighPriority", "", 0x4d);
}

// @func 0x00253a00
// Destroys the current state (if any) and drops any pending switch.  Caller sub_00ad810.
void Unk_Skill::sub_0253a00()
{
    if (m_fsm.m_pState == NULL)
        return;
    m_fsm.sub_0c026f0();
    m_fsm.m_pNextState = NULL;
}

// @func 0x00253a30
// Slot 4: relocate the state machine (its slot 2) and the owner pointer.
void Unk_Skill::vf_20(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    m_fsm.sub_0c028a0(delta, (const void*)lo, (const void*)hi);
    char* p = (char*)m_pOwner;
    if (p < (char*)hi && p >= (char*)lo && p)
        m_pOwner = (Unk_Archetype*)(p + delta);
}

// @func 0x00253a80
// Applies a pending state switch, then returns the current state's slot 6 result (true
// when there is none).  35 callers (skill update functions).
bool Unk_Skill::sub_0253a80()
{
    m_fsm.sub_0c02960();
    Unk_FsmState* pState = m_fsm.m_pState;
    if (pState == NULL)
        return true;
    typedef bool (*Fn)(Unk_FsmState*);
    return ((Fn)(*(void***)pState)[0x30 / 8])(pState);
}

// @func 0x00253d00 sym=_ZN9Unk_SkillD2Ev
Unk_Skill::~Unk_Skill()
{
}

// @func 0x00253d20 sym=_ZN9Unk_SkillD0Ev

// @func 0x00253d50 sym=_ZN12Unk_SkillFsmD2Ev
Unk_SkillFsm::~Unk_SkillFsm()
{
}

// @func 0x00253d60 sym=_ZN12Unk_SkillFsmD0Ev
