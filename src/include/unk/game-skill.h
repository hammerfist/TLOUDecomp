// AI skills (t1ps4/src/game/ai/skill/): the skill base class (skill.cpp, TU 282), its state
// machine and the skill state base, shared by every skill TU (net-skill.cpp TU 298,
// close-in-skill.cpp TU 302, lead-skill.cpp TU 294, ...).
// NOT an original header.  Owner: o55-gskill-1 (built from skill.cpp's constructor 0x253780 and
// the vtable 0x14981e0, replacing the file-local copies in skill.cpp, net-skill.cpp and
// close-in-skill.cpp).  Others may append.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/ndlib-util.h"   // Unk_Fsm_14f2948, Unk_FsmState, Unk_FsmStateDesc

struct Unk_Npc;   // the NPC that owns the skill (unk/behavior.h; layout with npc.cpp, TU 105)
struct Unk_Event; // ndlib event (unk/process.h)
struct Unk_FollowSettings;   // follow settings (unk/game-ai.h; npc-follow.cpp TU 112)

// ---------------------------------------------------------------------------
// Archetype info (archetype.h, inlined): the owner's m_pInfo at +0x1040 [N 'm_pInfo', assert
// function GetInfo, file '.\\game/ai/skill/archetype.h' line 0x24].
// ---------------------------------------------------------------------------
// One skill entry of the info's list (0x18 bytes). [V 0x2538f0]
struct Unk_ArchetypeSkillDef
{
    int32_t  m_skillNum;    // +0x00 [V]
    uint8_t  pad_04[0x0c];
    int32_t  m_priority;    // +0x10 [V] 1 = high priority [I]
    uint32_t pad_14;
};
struct Unk_ArchetypeSkillList
{
    Unk_ArchetypeSkillDef* m_pDefs;   // +0x00 [V]
    uint32_t               m_count;   // +0x08 [V]
};
struct Unk_ArchetypeInfo
{
    uint8_t                 pad_00[0x20];
    Unk_ArchetypeSkillList* m_pSkills;    // +0x20 [V 0x2538f0]
    uint8_t                 pad_28[0x98];
    float                   field_c0;     // +0xc0 [V 0x2725c0] scaled by 300 into a time threshold
};

// archetype.h GetInfo on the skill owner (assert, then the member is read again). [V 0x253914]
static inline Unk_ArchetypeInfo* Unk_ArchetypeGetInfo(Unk_Npc* pOwner)
{
    Unk_ArchetypeInfo* const* ppInfo = (Unk_ArchetypeInfo* const*)((const uint8_t*)pOwner + 0x1040);
    RECON_ASSERT(*ppInfo, "m_pInfo", ".\\game/ai/skill/archetype.h", "GetInfo", 0x24);
    return *ppInfo;
}

// ---------------------------------------------------------------------------
// The skill's state machine (vtable 0x14982b0: destructor 0x253d50 / D0 0x253d60, then the
// base's relocate slot).  The base constructor (inlined into the skill constructor) zeroes
// every member.  [V 0x253780]
// ---------------------------------------------------------------------------
// The derived skills' destructors call the base machine destructor 0xc026a0 directly [V
// 0x2662d0, 0x271390], so this destructor is inline and trivial.  skill.cpp, which emits the
// vtable, still emits the 0x253d50 body (a tail call to 0xc026a0) under clang 3.8.1.
class Unk_SkillFsm : public Unk_Fsm_14f2948
{
public:
    virtual ~Unk_SkillFsm() {}   // 0x253d50 / D0 0x253d60
};

// ---------------------------------------------------------------------------
// Skill base (vtable 0x14981e0, address point 0x14981f0, 24 slots; 0x80 bytes).  Slots
// +0x28..+0x48 are __cxa_pure_virtual (libc import zr094EQ39Ww) [V relocations].  The
// non-pure slots outside skill.cpp point at small bodies in TUs 267/268/270/275 (header-inline
// virtuals emitted once there [I]); their bodies below are those instructions.  The destructor
// is inline: derived destructors (e.g. 0x2662d0) store this vtable and call the machine's base
// destructor 0xc026a0 directly [V].
// ---------------------------------------------------------------------------
class Unk_Skill
{
public:
    Unk_Skill(const char* name);                                       // 0x253780
    virtual ~Unk_Skill() {}                                            // +0x00 0x253d00, +0x08 0x253d20
    virtual void vf_10(Unk_Npc* pOwner) {}                             // +0x10 0x241250 (Init's tail call)
    virtual void vf_18() {}                                            // +0x18 0x241260
    virtual void vf_20(intptr_t delta, uintptr_t lo, uintptr_t hi);    // +0x20 0x253a30 relocate
    virtual bool Think(Unk_Npc* pNpc) = 0;                             // +0x28 [N lead-skill 0x266070 assert function]
    virtual bool vf_30(Unk_Npc* pNpc) = 0;                             // +0x30 update [I]
    virtual void OnEnter(Unk_Npc* pNpc) = 0;                           // +0x38 [N net-skill assert]
    virtual void OnExit(Unk_Npc* pNpc) = 0;                            // +0x40 [I]
    virtual void vf_48(Unk_Npc* pNpc) = 0;                             // +0x48
    // +0x50 0x2426b0: an event for the skill.  Parameters (npc, event) [V rdx = Unk_Event* in
    // InfectedFollowSkill's override 0x257b50 (message +0, params +0x28, count +0x428) and
    // ChargeSkill's 0x263350]; changed from () by o55-gai-6 (no override or caller used them).
    virtual void vf_50(Unk_Npc* pNpc, Unk_Event* pEvent) {}
    virtual bool vf_58() { return true; }                              // +0x58 0x2426c0
    virtual bool vf_60() { return true; }                              // +0x60 0x241270
    // +0x68 0x241280 (xor eax): follow settings of the owner.  Parameters (npc, settings) and the
    // bool result [V FollowSkill's three calls through the slot (0x24cfd8, 0x24d363, 0x24d51e) and
    // its override 0x24cef0]; changed from `uint32_t vf_68()` by opus-night (no other override or
    // caller).
    virtual bool vf_68(Unk_Npc* pNpc, Unk_FollowSettings* pOut) { return false; }
    virtual uint32_t vf_70() { return 0x20; }                          // +0x70 0x241290 state size for the machine (Init)
    virtual const char* GetStateName() { return ""; }                  // +0x78 0x24b770 [I name]
    virtual void vf_80() {}                                            // +0x80 0x243c20
    virtual void vf_88() {}                                            // +0x88 0x2412a0
    // +0x90 0x2412b0: parameters (npc, key) [V overrides 0x274300 (passes rsi and edx to
    // sub_0135d10(Character*, U32)), 0x257c90, 0x250f50, 0x271940 (pass edx)]; no other override
    // reads them.  Was `float vf_90()`.
    virtual float vf_90(Unk_Npc* pNpc, uint32_t key) { return 1.0f; }
    virtual uint32_t vf_98() { return 0; }                             // +0x98 0x2412c0 (xor eax; type [I])
    virtual void vf_a0() {}                                            // +0xa0 0x2412d0
    virtual void vf_a8() {}                                            // +0xa8 0x2412e0
    // +0xb0 0x2412f0: parameter (npc) [V IdleSkill's override 0x273020 passes rsi on to 0x273030,
    // which reads it]; was `void vf_b0()`.
    virtual void vf_b0(Unk_Npc* pNpc) {}
    // +0xb8 0x253ab0 (skill.cpp, not reconstructed): a target test returning an int (-1 when the
    // first argument is NULL).  Argument types UNRESOLVED (four integer registers).
    virtual int32_t vf_b8(void* a1, void* a2, void* a3, void* a4);

    void Init(Unk_Npc* pOwner, int32_t skillNum);   // 0x253800 [N assert function]
    void SetHighPriority(bool highPriority);         // 0x2538f0 [N assert function]
    void sub_0253a00();                              // 0x253a00 destroy the current state
    bool sub_0253a80();                              // 0x253a80 apply a pending switch, update the state

    Unk_SkillFsm m_fsm;                   // +0x08 [V]
    Unk_Npc*     m_pOwner;                // +0x68 [V] set by Init
    const char*  m_pName;                 // +0x70 [V]
    uint32_t     m_nameId;                // +0x78 [V] StringToStringId(m_pName)
    int32_t      m_skillNum : 16;         // +0x7c [N] DC::kAiArchetypeSkillCount (0x29) until Init
    uint32_t     m_highPriority : 1;      //       bit 16 [I]
    uint32_t     m_wantHighPriority : 1;  //       bit 17 [I]
    uint32_t     m_flag18 : 1;            //       bit 18 (cleared by the constructor)
    // The bit-fields occupy 24 bits only (word +0x7c and byte +0x7e are accessed separately
    // [V 0x253814]): byte +0x7f is tail padding, where derived skills (CloseInSkill, LeadSkill)
    // place their own one-bit member (cleared in their constructors [V 0x2723c0, 0x265e13]).
};

// ---------------------------------------------------------------------------
// Skill state descriptor, registered by the static initialisers through 0xe9700
// (simple-locomotion.cpp, TU 114; the same function as unk/behavior.h's sub_00e9700):
// create function, name at +8, priority. [V 0x2723f0, 0x272e40]
// ---------------------------------------------------------------------------
class Unk_SkillState;
struct Unk_SkillStateDesc
{
    typedef Unk_SkillState* (*CreateFn)(const Unk_SkillStateDesc* pDesc, void* pBuf);
    Unk_SkillStateDesc(CreateFn create, const char* name, int32_t priority);   // 0xe9700
    CreateFn    m_create;     // +0x00 [V]
    const char* m_name;       // +0x08 [V]
    int32_t     field_10;
    int32_t     m_priority;   // +0x14 [V]
};

// Skill state base (the finite-state-machine.h state for a skill owner): owner +8 ('pSelf' in
// LatchStartTime's assert), descriptor +0x10, start time +0x18.  9 slots. [V 0x149ac48,
// 0x1499cc0]
class Unk_SkillState
{
public:
    Unk_SkillState(const Unk_SkillStateDesc* pDesc) : m_pDesc(pDesc), field_18(0) {}
    // The descriptor is stored by the derived constructor after its vptr (CreateAvoidState 0x271350).
    Unk_SkillState() : field_18(0) {}
    virtual ~Unk_SkillState() {}
    virtual void vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);   // +0x10 0xea2d0 relocate m_pOwner
    virtual void OnEnter() = 0;                                       // +0x18
    virtual void OnExit() = 0;                                        // +0x20
    virtual void LatchStartTime();                                    // +0x28 0x2414d0 [N assert function]
    virtual bool Eval() = 0;                                          // +0x30 update [N lead-skill 0x266390 assert function]
    virtual void vf_38();                                             // +0x38
    virtual void vf_40();                                             // +0x40

    Unk_Skill*                m_pOwner;   // +0x08 [V][N 'pSelf']
    const Unk_SkillStateDesc* m_pDesc;    // +0x10 [V]
    int32_t                   field_18;   // +0x18 [V] start time (LatchStartTime: owner +0x68 -> +0xb0 clock +0x10)

    Unk_Npc* GetNpc() const { return m_pOwner->m_pOwner; }
};
