// t1ps4/src/game/ai/skill/net-skill.cpp (TU 298, 0x26edb0..0x26efd1, 8 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// NetSkill: the AI skill of a networked NPC (vtable 0x149a4b0, base vtable 0x14981e0).
// Slots 2..4 are inherited (0x241250, 0x241260, 0x253a30).
//
// Names with image evidence: NetSkill (name passed to the base constructor), OnEnter and
// pNpc->IsDead() (assert in slot 7).  The base class name is a placeholder.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"

#define NET_SKILL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/net-skill.cpp"

class Unk_Npc;   // NPC process (other TUs); virtual calls by slot offset

static inline void* Unk_NpcVfn(const Unk_Npc* pNpc, size_t offset)
{
    return (*(void* const* const*)pNpc)[offset / 8];
}

void  sub_0869fc0(Unk_Npc* pNpc, float value);
void  sub_08691d0(Unk_Npc* pNpc, const char* a, int b, const char* c);
void  sub_0869130(Unk_Npc* pNpc);
void  sub_0869210(Unk_Npc* pNpc, const char* a, int b, const char* c);
bool  sub_0870fc0(Unk_Npc* pNpc);
void* sub_07dcc00(Unk_Npc* pNpc);                                   // anim control [I]
void* sub_09fa650(void* pAnimControl, uint32_t layerName);          // layer by name [I]
void  sub_09f5120(void* pLayer, int32_t a2, float a3, float a4);    // fade [I]

class Unk_NetSkillTarget;   // returned by sub_0391f40
Unk_NetSkillTarget* sub_0391f40(void* pObj, float* pA, float* pB);
void                sub_06b0740(Unk_NetSkillTarget* pTarget, Unk_Npc* pNpc);

// Base member at +0x08 (destructor 0xc026a0).
struct Unk_SkillMember
{
    ~Unk_SkillMember();
    uint8_t data[8];
};

// Skill base class (other TU; constructor 0x253780, vtable 0x14981e0).
class Unk_Skill
{
public:
    Unk_Skill(const char* name);
    virtual ~Unk_Skill() {}
    virtual void vf_10();
    virtual void vf_18();
    virtual void vf_20();
    virtual bool vf_28(Unk_Npc* pNpc);
    virtual bool vf_30(Unk_Npc* pNpc);
    virtual void OnEnter(Unk_Npc* pNpc);
    virtual void OnExit(Unk_Npc* pNpc);
    virtual void vf_48(Unk_Npc* pNpc);

    Unk_SkillMember m_08;
};

class NetSkill : public Unk_Skill
{
public:
    NetSkill();
    virtual ~NetSkill();
    virtual bool vf_28(Unk_Npc* pNpc);
    virtual bool vf_30(Unk_Npc* pNpc);
    virtual void OnEnter(Unk_Npc* pNpc);
    virtual void OnExit(Unk_Npc* pNpc);
    virtual void vf_48(Unk_Npc* pNpc);
};

// @func 0x0026edb0 sym=_ZN8NetSkillC2Ev
// Caller sub_0275ab0.
NetSkill::NetSkill() : Unk_Skill("NetSkill")
{
}

// @func 0x0026ede0
// Name: OnEnter [string-evidence: assert function name, expression '!pNpc->IsDead()' (0x21)].
void NetSkill::OnEnter(Unk_Npc* pNpc)
{
    typedef bool (*IsDeadFn)(Unk_Npc*);
    RECON_ASSERT(!((IsDeadFn)Unk_NpcVfn(pNpc, 0x6c0))(pNpc), "!pNpc->IsDead()", NET_SKILL_FILE, "OnEnter", 0x21);
    sub_0869fc0(pNpc, -1.0f);
    sub_08691d0(pNpc, "", 0, "");
    void* pLayer = sub_09fa650(sub_07dcc00(pNpc), 0x7efa5a21);
    sub_09f5120(pLayer, 1, 1.0f, 0.1f);
}

// @func 0x0026ee90
void NetSkill::OnExit(Unk_Npc* pNpc)
{
    void* pLayer = sub_09fa650(sub_07dcc00(pNpc), 0x7efa5a21);
    sub_09f5120(pLayer, 1, 0.0f, 0.2f);
    sub_0869130(pNpc);
    sub_0869210(pNpc, "", 0, "");
}

// @func 0x0026eef0
// Updates the networked target; keeps running while the NPC lacks flag 0x4000 (+0xcd0).
bool NetSkill::vf_30(Unk_Npc* pNpc)
{
    typedef void* (*GetFn)(Unk_Npc*);
    void* pObj = ((GetFn)Unk_NpcVfn(pNpc, 0xba8))(pNpc);
    float a, b;
    Unk_NetSkillTarget* pTarget = sub_0391f40(pObj, &a, &b);
    if (pTarget) {
        sub_06b0740(pTarget, pNpc);
        typedef void (*SetFn)(Unk_NetSkillTarget*, float, float);
        ((SetFn)(*(void* const* const*)pTarget)[0x7a8 / 8])(pTarget, a, b);
    }
    if (sub_0870fc0(pNpc))
        return false;
    return !(*(uint64_t*)((uint8_t*)pNpc + 0xcd0) & 0x4000);
}

// @func 0x0026ef70
bool NetSkill::vf_28(Unk_Npc* pNpc)
{
    return vf_30(pNpc);
}

// @func 0x0026ef80 sym=_ZN8NetSkillD2Ev
NetSkill::~NetSkill()
{
}

// @func 0x0026efa0 sym=_ZN8NetSkillD0Ev

// @func 0x0026efd0
void NetSkill::vf_48(Unk_Npc* pNpc)
{
}
