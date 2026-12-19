// t1ps4/src/game/ai/skill/search-skill.cpp
// TU 293, 0x0264060..0x0265de7, 62 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include "unk/facts.h"
extern ConversationHandle g_16207d0;
void RemoveBodyEntities(void*);
void sub_00c2a70(Unk_Npc*);
void sub_00c2b70(Unk_Npc*);
void sub_01dd910(void*,Unk_Npc*) __asm__("_Z11sub_01dd910P20Unk_SearchCoordGroupP9Character");
void sub_022a420(Unk_SearchKnowledge*);
Unk_Npc* sub_01f7230(void*,I32);
void sub_01d8260(void*,Unk_Npc*) __asm__("_Z11sub_01d8260P20Unk_SearchCoordGroupP9Character");
bool sub_01f69b0(void*,Unk_Npc*);
I32 sub_01f6b70(void*,Unk_Npc*);
bool sub_01f7070(void*,Unk_Npc*);
void sub_01d8250(void*,Unk_Npc*) __asm__("_Z11sub_01d8250P20Unk_SearchCoordGroupP9Character");
void* sub_01f6860(void*,U32);
void sub_01e7f50(void*,Unk_Npc*,void*);
class SearchSkill;
bool sub_02641e0(SearchSkill*,Unk_Npc*);
static Unk_SearchKnowledge* search(Unk_Npc* n) {
    return at<Unk_SearchKnowledge*>(at<void*>(n,0xf40),0x118);
}
// Flag word at +0x04 of the search knowledge: one 24-bit bit-field unit, the original rewrites the
// word and the byte +0x06 together [V 0x265c36, 0x26527c].  Bits named by position.
struct Unk_SearchStateFlags {
    U32 pad_00;
    U32 bits_00 : 2;
    U32 bit_02 : 1;
    U32 bit_03 : 1;
    U32 bit_04 : 1;
    U32 bit_05 : 1;
    U32 bit_06 : 1;     // set while the Search state runs [V 0x265232]
    U32 bit_07 : 1;     // set when its child behaviour is done [V 0x265320]
    U32 bit_08 : 1;
    U32 bit_09 : 1;
    U32 bit_0a : 1;
    U32 bits_0b : 2;
    U32 bit_0d : 1;
    U32 bit_0e : 1;
    U32 bit_0f : 1;
    U32 bit_10 : 1;
    U32 bits_11 : 7;
    U8 field_07;        // own byte, as in Unk_SearchKnowledge (unk/game-ai.h)
};
static Unk_SearchStateFlags& stateFlags(Unk_SearchKnowledge* k) {
    return *(Unk_SearchStateFlags*)k;
}
static void resetSearch(Unk_SearchKnowledge* k) {
    at<I32>(k,0x1168)=-1;
    at<Unk_Vec4>(k,0x1170)=_mm_setzero_ps();
}
static void resetCommand(Unk_SkCommand& cmd) {
    cmd.field_00=0;
    cmd.field_04=0;
    cmd.field_08.m_value=cmd.field_0c=0xc0000000;
    cmd.field_10=0;
    cmd.field_18=0;
    sub_0808290((Unk_LevelHandle*)&cmd.field_20,nullptr);
    cmd.field_30=0;
    cmd.field_34=g_151a1c8;
    cmd.field_40=cmd.field_60=_mm_setzero_ps();
    cmd.field_50=0;
}
// Private declaration from unsorted/tu_0142.cpp
class BehaviorInvestigate : public Behavior
{
public:
    struct Params {
        Params();
        U32 m_typeId;
    };
    explicit BehaviorInvestigate(const void* raw);
    ~BehaviorInvestigate() override;
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    Params params;
    AnimAction action;
    bool done;
};

// Private declaration from unsorted/tu_0147.cpp
class BehaviorSearchRegroup : public BehaviorFsm {
public:
    class Idle : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~Idle() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    class MoveToRegroup : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~MoveToRegroup() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    class SearchAroundRegroup : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~SearchAroundRegroup() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    class RegroupDone : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~RegroupDone() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    static void* TypeFactory(void*,void*);
    ~BehaviorSearchRegroup() override;
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    struct Params {
        Params();
        U32 m_typeId,field_04;
        Unk_Vec4 center;
        U32 graph;
    };
    explicit BehaviorSearchRegroup(const void*);
    void vf_30(Unk_BehaviorRunner*,void*) override;
    void vf_48() override;
    void sub_0118de0();
    bool sub_0118f30(Unk_Npc*,const Unk_Vec4&,Character**);
    void sub_0119280();
    void sub_01192a0(Process*);
    void sub_01192e0();
    void sub_0119490();
    void search(Unk_Npc*);
    bool state(U64 id) { return m_fsm.m_pState && at<U64>(m_fsm.m_pState,0x10)==id; }
    Params params;
    U8 flags;
    Unk_ProcessHandle target;
    I32 started,finished;
};

// Private declaration from unsorted/tu_0157.cpp
class BehaviorSearchAutonomous : public BehaviorFsm {
public:
    class Idle : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~Idle() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    class SearchMove : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~SearchMove() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;
        void sub_012b2b0(Unk_Npc*);
    };
    static void* TypeFactory(void*,void*);
    ~BehaviorSearchAutonomous() override;
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    struct Params {
        Params();
        U32 m_typeId;
        U8 flags : 2;
        float field_08;
    };
    explicit BehaviorSearchAutonomous(const void*);
    void sub_012aea0();
    void sub_012aec0();
    void vf_48() override;
    Params params;
    bool idle,moving,first;
    I32 endFrame,attempts;
    float elapsed;
};

// Private declaration from t1ps4/game/ai/behavior/behavior-check-dead.cpp
class BehaviorCheckDead : public BehaviorFsm
{
public:
    struct Params   // 0x80 bytes
    {
        U32                m_typeId;   // +0x00 [V][N]
        U32                pad_04[3];
        Unk_Vec4           field_10;   // +0x10 [V] body position [I]
        U32                field_20;   // +0x20 [V] passed to the move (+4) and stored at npc +0x668
        U32                pad_24[3];
        Unk_LookAimStorage m_lookAim;  // +0x30 [V] look/aim mode while moving
        U32                field_70;   // +0x70 [V] check animation id (sub_09f99e0)
        U32                field_74;   // +0x74 [V]
        U32                field_78;   // +0x78 [V]
        U32                pad_7c;

        Params();
    };

    class MoveToDeadBody : public Unk_BehaviorFsmState
    {
    public:
        MoveToDeadBody(const Unk_FsmStateDesc* pDesc) : Unk_BehaviorFsmState(pDesc) {}
        virtual ~MoveToDeadBody();
        virtual void OnEnter();
        virtual void OnExit();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorCheckDead* Self() const { return (BehaviorCheckDead*)m_pSelf; }
    };

    class DoCheckBody : public Unk_BehaviorFsmState
    {
    public:
        DoCheckBody(const Unk_FsmStateDesc* pDesc) : Unk_BehaviorFsmState(pDesc) {}
        virtual ~DoCheckBody();
        virtual void OnEnter();
        virtual void OnExit();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        bool sub_012a5b0(Locator* pApLoc, const Unk_Vec4* pTarget, Locator* pStart);   // not reconstructed
        BehaviorCheckDead* Self() const { return (BehaviorCheckDead*)m_pSelf; }
    };

    BehaviorCheckDead(const void* pRawParams);
    virtual ~BehaviorCheckDead();
    virtual void vf_48();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);
    bool GoMoveToDeadBody();
    bool GoDoCheckBody();

    Params           m_params;     // +0x0a0 [V]
    Unk_Vec4         field_120;    // +0x120 [V] spot near the body (sub_00c1a40)
    Unk_Vec4         field_130;    // +0x130 [V] walk target
    float            field_140;    // +0x140 [V] start distance of the check animation
    U32              pad_144[3];
    Unk_Vec4         field_150;    // +0x150 [V] facing (conjugated yaw quaternion)
    bool             field_160;    // +0x160 [V] check animation stopped / exit anim requested
    U8               pad_161[0xf];
    Unk_AnimActionEx m_action;     // +0x170 [V]
};

// Private declaration from t1ps4/game/ai/behavior/behavior-search-clear-graph.cpp
class BehaviorSearchClearGraph : public BehaviorFsm
{
public:
    struct Params   // 0x10 bytes
    {
        U32        m_typeId;                // +0x00 [V][N]
        StringId32 m_searchRegionNameId;    // +0x04 [V][N assert text]
        U32        field_08;                // +0x08 [V] search graph id (0xffffffff by default)
        float      field_0c;                // +0x0c [V] passed to BehaviorSearch +0x50 (0.04565)

        Params();
    };

    class Idle : public Unk_BehaviorFsmState
    {
    public:
        Idle(const Unk_FsmStateDesc* pDesc) : Unk_BehaviorFsmState(pDesc) {}
        virtual ~Idle();
        virtual void OnEnter();
        virtual void OnExit();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorSearchClearGraph* Self() const { return (BehaviorSearchClearGraph*)m_pSelf; }
    };

    class SearchMove : public Unk_BehaviorFsmState
    {
    public:
        SearchMove(const Unk_FsmStateDesc* pDesc) : Unk_BehaviorFsmState(pDesc) {}
        virtual ~SearchMove();
        virtual void OnEnter();
        virtual void OnExit();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        void PrepareAndDoMove(Unk_Npc* pNpc);
        bool sub_012bed0(Unk_Npc* pNpc);
        BehaviorSearchClearGraph* Self() const { return (BehaviorSearchClearGraph*)m_pSelf; }
    };

    BehaviorSearchClearGraph(const void* pRawParams);
    virtual ~BehaviorSearchClearGraph();
    virtual void vf_48();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);
    bool sub_012b7d0(Unk_Npc* pNpc, bool skipCount, U32* pResult, U32* pFailReason);
    bool GoIdle();
    bool GoSearchMove();

    Params m_params;     // +0xa0 [V]
    bool   field_b0;     // +0xb0 [V] in Idle
    bool   field_b1;     // +0xb1 [V] in SearchMove
    bool   field_b2;     // +0xb2 [V] Idle timed out: passed to BehaviorSearch (+0x04 bit 7)
    U8     pad_b3;
    U32    field_b4;     // +0xb4 [V] result of sub_012b7d0 (0 ok, 1 no group, 2 region/graph, 3 count)
    I32    field_b8;     // +0xb8 [V] context clock frame at which Idle ends
    float  field_bc;     // +0xbc [V] Idle duration in seconds (<= 0: 60 frames); -1 after use
    I32    field_c0;     // +0xc0 [V] remaining BehaviorSearch starts (10000 on SearchMove entry)
    float  field_c4;     // +0xc4 [V] seconds accumulated by sub_012bed0
};


// Vtable 0x1499940
class SearchSkill : public Unk_Skill {
public:
    SearchSkill();
    ~SearchSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    void vf_50(Unk_Npc* n,Unk_Event* event) override;
    U32 vf_70() override;
    const char* GetStateName() override;
    I32 vf_b8(void* a,void* b,void* c,void* d) override;
    I32 previousMode;
    Unk_ProcessHandleRec* record;
    U32 id,pad;
    float distance;
    U32 pad_9c;
    I32 previousNav,value,startTime;
    Unk_SkCommand command;
    I32 field_120;
    U8 flags;
    bool sub_02646a0(Unk_Npc*);
};

// Vtable 0x1499a10
class Unk_1499a10 : public Unk_SkillState {
public:
    Unk_1499a10(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499a10() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void sub_0264fb0(Unk_Npc*);
};

// Vtable 0x1499a60
class Unk_1499a60 : public Unk_SkillState {
public:
    Unk_1499a60(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499a60() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void GoSearchSubGraph(Unk_Npc*,SearchSkill*);
};

// Vtable 0x1499ab0
class Unk_1499ab0 : public Unk_SkillState {
public:
    Unk_1499ab0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499ab0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void sub_0265370(Unk_Npc*);
};

// Vtable 0x1499b00
class Unk_1499b00 : public Unk_SkillState {
public:
    Unk_1499b00(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499b00() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1499b50
class Unk_1499b50 : public Unk_SkillState {
public:
    Unk_1499b50(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499b50() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1499ba0
class Unk_1499ba0 : public Unk_SkillState {
public:
    Unk_1499ba0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499ba0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

extern Unk_SkillStateDesc g_1587fa0;   // Search
extern Unk_SkillStateDesc g_1587fb8;   // SearchAssignedSubGraph
extern Unk_SkillStateDesc g_1587fd0;   // SearchScripted
extern Unk_SkillStateDesc g_1587fe8;   // SearchRegroup
extern Unk_SkillStateDesc g_1588000;   // SearchCheckDeadBody
extern Unk_SkillStateDesc g_1588018;   // SearchTalkToNoResponseNpc

// @func 0x00264060
SearchSkill::SearchSkill() : Unk_Skill("SearchSkill")
{
    id=0;   // Q14: the id is stored before the record, as in the original
    record=nullptr;
    distance=-1.f;
    previousNav=0;
    value=0;
    startTime=0;
    resetCommand(command);
    flags&=~1;
}

// @func 0x00264140
const char* SearchSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x00264170
bool SearchSkill::Think(Unk_Npc* n) { return sub_02641e0(this,n); }

// @func 0x002641e0
bool sub_02641e0(SearchSkill*,Unk_Npc* n)
{
    auto coordinator=at<void*>(n,0xeb8);
    auto e=sub_009c740(chr(n));
    if (coordinator) return at<U8>(coordinator,0x6ce8)&1;
    auto k=search(n);
    if (k && !at<I32>(k,0x1168)) return true;
    return !e && ((at<U64>(n,0xcd0)>>58)&1);
}

// @func 0x00264250
void SearchSkill::OnEnter(Unk_Npc* n)
{
    if (auto e=sub_009c740(chr(n))) at<U8>(e,0x1ff)|=4;
    RemoveBodyEntities(at<void*>(n,0xf40));
    sub_00c0e20(chr(n));
    previousMode=at<I32>(at<void*>(n,0xf18),0x840);
    mode(n,0);
    record=nullptr;
    id=0;
    distance=-1.f;
    flags&=0xba;
    field_120=0;
    auto k=search(n);
    if (at<I32>(k,0x1168)) stateFlags(k).bit_0d=stateFlags(k).bit_0e=0;
    else {
        transition(this,g_1587fd0);
        stateFlags(k).bit_0d=stateFlags(k).bit_0e=1;
        sub_086a760((Unk_NavCharacter*)n);
    }
    previousNav=sub_08682a0((Unk_NavCharacter*)n);
    if (previousNav!=4 && !sub_086a1d0(chr(n),4,-1)) stateFlags(k).bit_0d=1;
    sub_00c2a70(n);
}

// @func 0x00264360
void sub_0264360(SearchSkill* skill) { transition(skill,g_1587fd0); }

// @func 0x00264380
void SearchSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x00264390
void SearchSkill::OnExit(Unk_Npc* n)
{
    float values[]={-45,20,85,45,-15};
    slot<void>(n,0x778,values);
    sub_00c0e30(chr(n));
    mode(n,previousMode);
    RemoveBodyEntities(at<void*>(n,0xf40));
    auto k=search(n);
    auto c=at<void*>(n,0xeb8);
    if (c && (at<U8>(c,0x6ce8)&1)) {
        auto& next=at<Unk_SkCommand>(k,0x290);
        if (command.field_04) sub_022a2d0(k,&command);
        else if (!next.field_00 && next.field_04) sub_022a2d0(k,&next);
        else if (stateFlags(k).bit_04 || (flags&64)) {
            Unk_SkCommand fallback;
            resetCommand(fallback);
            fallback.field_04=1;
            sub_022a2d0(k,&fallback);
        }
    }
    sub_022a3c0(k);
    stateFlags(k).bit_0d=stateFlags(k).bit_0e=0;
    sub_086a1d0(chr(n),previousNav,-1);
    sub_00c2b70(n);
    resetSearch(k);
    runner(n)->DestroyChildBehavior(n);
    flags&=~1;
}

// @func 0x00264560
bool SearchSkill::vf_30(Unk_Npc* n)
{
    if (flags&1) return false;
    sub_009c740(chr(n));
    auto group=at<void*>(n,0xeb8);
    if (!sub_02641e0(this,n)) return false;
    sub_02646a0(n);
    sub_01dd910(group,n);
    auto k=search(n);
    if (!stateFlags(k).bit_0d && sub_08682a0((Unk_NavCharacter*)n)==4) stateFlags(k).bit_0d=1;
    if (!stateFlags(k).bit_0e && !sub_0869260((Unk_NavCharacter*)n)) {
        sub_0869fc0(chr(n),-1.f);
        sub_086a760((Unk_NavCharacter*)n);
        stateFlags(k).bit_0e=1;
    }
    return sub_0253a80();
}

// @func 0x002646a0
bool SearchSkill::sub_02646a0(Unk_Npc* n)
{
    if (sub_0869260((Unk_NavCharacter*)n)) return false;
    auto k=search(n);
    if (!stateFlags(k).bit_0e || (stateFlags(k).bit_06 && !stateFlags(k).bit_07)) return false;
    auto cmd=&at<Unk_SkCommand>(k,0x290);
    bool secondary=!cmd->field_04 || cmd->field_00;
    if (secondary) {
        cmd=&at<Unk_SkCommand>(k,0x300);
        if (!cmd->field_04 || cmd->field_00) return false;
    }
    switch (cmd->field_04) {
    case 1:
        if (!m_fsm.m_pState || (const void*)m_fsm.m_pState->field_10!=&g_1587fa0)
            transition(this,g_1587fa0);
        break;
    case 2: transition(this,g_1587fb8); break;
    case 3: transition(this,g_1587fe8); break;
    case 4: transition(this,g_1588000); break;
    case 5: transition(this,g_1588018); break;
    }
    if (secondary) {
        FactEntry entries[16];
        FactDictionary dict={entries,16,0};
        Unk_BoxedValue actor={at<U32>(n,0xa8),0,3};
        FactEntry entry(0xb01c028e,actor);
        sub_0007480(&dict,&entry);
        sub_0016fc0(g_1565d90,0x6bd1853f,&dict,&g_16207d0,nullptr);
    }
    command=*cmd;
    if (secondary) sub_022a640(k);
    else {
        sub_022a420(k);
        sub_022a680(k);
    }
    return true;
}

// @func 0x00264b90
void SearchSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    forward(n,event);
    if (auto st=m_fsm.m_pState) slot<void>(st,0x38,n,this,event);
}

// @func 0x00264bf0
void sub_0264bf0(SearchSkill* skill) { transition(skill,g_1587fa0); }

// @func 0x00264c10
void sub_0264c10(SearchSkill* skill) { transition(skill,g_1587fb8); }

// @func 0x00264c30
void sub_0264c30(SearchSkill* skill) { transition(skill,g_1587fe8); }

// @func 0x00264c50
void sub_0264c50(SearchSkill* skill) { transition(skill,g_1588000); }

// @func 0x00264c70
void sub_0264c70(SearchSkill* skill) { transition(skill,g_1588018); }

// @func 0x00264c90
I32 SearchSkill::vf_b8(void* a,void* b,void* c,void* d) { return Unk_Skill::vf_b8(a,b,c,d); }

// @func 0x00264ca0
void sub_0264ca0(SearchSkill* skill) { transition(skill,g_1587fd0); }

// @func 0x00264cc0
Unk_SkillState* sub_0264cc0(const Unk_SkillStateDesc* d,void*) { return new Unk_1499a10(d); }

// @func 0x00264d00
Unk_SkillState* sub_0264d00(const Unk_SkillStateDesc* d,void*) { return new Unk_1499a60(d); }

// @func 0x00264d40
Unk_SkillState* sub_0264d40(const Unk_SkillStateDesc* d,void*) { return new Unk_1499ab0(d); }

// @func 0x00264d80
Unk_SkillState* sub_0264d80(const Unk_SkillStateDesc* d,void*) { return new Unk_1499b00(d); }

// @func 0x00264dc0
Unk_SkillState* sub_0264dc0(const Unk_SkillStateDesc* d,void*) { return new Unk_1499b50(d); }

// @func 0x00264e00
Unk_SkillState* sub_0264e00(const Unk_SkillStateDesc* d,void*) { return new Unk_1499ba0(d); }

// @func 0x00264e40 sym=_ZN11SearchSkillD2Ev
// @func 0x00264e60 sym=_ZN11SearchSkillD0Ev
SearchSkill::~SearchSkill() {}

// @func 0x00264e90
U32 SearchSkill::vf_70() { return 0xa0; }

// @func 0x00264ea0 sym=_ZN11Unk_1499a10D2Ev
// @func 0x00264eb0 sym=_ZN11Unk_1499a10D0Ev
Unk_1499a10::~Unk_1499a10() {}

// @func 0x00264ec0
void Unk_1499a10::OnEnter()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    stateFlags(search(n)).bit_05=1;
    sub_0264fb0(n);
}

// @func 0x00264f20
void Unk_1499a10::OnExit()
{
    auto n=GetNpc();
    stateFlags(search(n)).bit_05=0;
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x00264f60
bool Unk_1499a10::Eval()
{
    auto n=GetNpc();
    if (finished(child(n))) sub_0264fb0(n);
    return true;
}

// @func 0x00264fa0
void Unk_1499a10::vf_38() {}

// @func 0x00264fb0
void Unk_1499a10::sub_0264fb0(Unk_Npc* n)
{
    // Q14: dead read of the state; it keeps the argument that OnEnter passes in rdi.
    const void* pOwner=m_pOwner;
    (void)pOwner;
    BehaviorSearchAutonomous::Params params;
    if (at<U8>((void*)GetCombatParams(chr(n)),0x17)) {
        at<U32>(&params,8)=0x529c08f9;
        params.flags|=2;
    }
    runner(n)->DestroyChildBehavior(n);
    startChild<BehaviorSearchAutonomous>(n,params);
}

// @func 0x00265040 sym=_ZN11Unk_1499a60D2Ev
// @func 0x00265050 sym=_ZN11Unk_1499a60D0Ev
Unk_1499a60::~Unk_1499a60() {}

// @func 0x00265060
void Unk_1499a60::OnEnter()
{
    auto s=(SearchSkill*)m_pOwner;
    auto n=GetNpc();
    stateFlags(search(n)).bit_02=1;
    GoSearchSubGraph(n,s);
}

// @func 0x002650a0
void Unk_1499a60::OnExit() { stateFlags(search(GetNpc())).bit_02=0; }

// @func 0x002650e0
bool Unk_1499a60::Eval() { return true; }

// @func 0x002650f0
void Unk_1499a60::GoSearchSubGraph(Unk_Npc* n,SearchSkill* s)
{
    // Q14: dead read of the state; it keeps the argument that OnEnter passes in rdi.
    const void* pOwner=m_pOwner;
    (void)pOwner;
    BehaviorSearchClearGraph::Params params;
    const I32& regionNameId=s->command.field_30;
    RECON_ASSERT(regionNameId,"pSkill->m_currentCommand.m_searchRegionNameId != INVALID_STRING_ID",
        "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/search-skill.cpp","GoSearchSubGraph",0x1ef);
    params.m_searchRegionNameId=regionNameId;
    params.field_08=s->command.field_34;
    if (at<U8>((void*)GetCombatParams(chr(n)),0x17)) at<U32>(&params,12)=0x529c08f9;
    runner(n)->DestroyChildBehavior(n);
    startChild<BehaviorSearchClearGraph>(n,params);
}

// @func 0x002651d0 sym=_ZN11Unk_1499ab0D2Ev
// @func 0x002651e0 sym=_ZN11Unk_1499ab0D0Ev
Unk_1499ab0::~Unk_1499ab0() {}

// @func 0x002651f0
void Unk_1499ab0::OnEnter()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    auto k=search(n);
    stateFlags(k).bit_06=1;
    stateFlags(k).bit_07=0;
    ((SearchSkill*)m_pOwner)->flags|=64;
    sub_0265370(n);
}

// @func 0x00265260
void Unk_1499ab0::OnExit()
{
    auto n=GetNpc();
    auto k=search(n);
    stateFlags(k).bit_06=0;
    runner(n)->DestroyChildBehavior(n);
    resetSearch(k);
}

// @func 0x002652d0
bool Unk_1499ab0::Eval()
{
    auto n=GetNpc();
    auto k=search(n);
    if (!stateFlags(k).bit_07) {
        auto b=child(n);
        if (!b || finished(b))
            stateFlags(k).bit_07=1;
        else if (at<U32>(b,0x10)==0xb64f0905 &&
            ((BehaviorSearch*)b)->sub_0115c50(n,5.f) && stateFlags(k).bit_03)
            stateFlags(k).bit_07=1;
    }
    return true;
}

// @func 0x00265370
void Unk_1499ab0::sub_0265370(Unk_Npc* n)
{
    // Q14: dead read of the state; it keeps the argument that OnEnter passes in rdi.
    const void* pOwner=m_pOwner;
    (void)pOwner;
    auto e=sub_009c740(chr(n));
    auto k=search(n);
    BehaviorSearch::Params params;
    params.m_lookAim=Unk_SearchLookAimMode();
    params.field_80.field_10=e?sub_020b6c0(e,sub_020cc60(e)):at<Unk_Vec4>(k,0x1170);
    params.field_80.field_30=1;
    params.field_80.field_00_0=stateFlags(k).bit_10;
    params.field_80.field_04=at<U32>(k,0x1164);
    startChild<BehaviorSearch>(n,params);
}

// @func 0x002654a0 sym=_ZN11Unk_1499b00D2Ev
// @func 0x002654b0 sym=_ZN11Unk_1499b00D0Ev
Unk_1499b00::~Unk_1499b00() {}

// @func 0x002654c0
void Unk_1499b00::OnEnter()
{
    auto s=(SearchSkill*)m_pOwner;
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    stateFlags(search(n)).bit_08=1;
    BehaviorSearchRegroup::Params params;
    at<float>(&params,4)=sub_0104ae0(0.4f,1.f);
    params.center=s->command.field_40;
    params.graph=s->command.field_34;
    startChild<BehaviorSearchRegroup>(n,params);
}

// @func 0x00265590
void Unk_1499b00::OnExit()
{
    auto n=GetNpc();
    stateFlags(search(n)).bit_08=0;
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x002655d0
bool Unk_1499b00::Eval() { return true; }

// @func 0x002655e0 sym=_ZN11Unk_1499b50D2Ev
// @func 0x002655f0 sym=_ZN11Unk_1499b50D0Ev
Unk_1499b50::~Unk_1499b50() {}

// @func 0x00265600
void Unk_1499b50::OnEnter()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    auto s=(SearchSkill*)m_pOwner;
    stateFlags(search(n)).bit_09=1;
    sub_0869fc0(chr(n),-1.f);
    s->startTime=now();
    s->flags&=~32;
}

// @func 0x00265680
void Unk_1499b50::OnExit()
{
    auto n=GetNpc();
    stateFlags(search(n)).bit_09=0;
    runner(n)->DestroyChildBehavior(n);
    sub_086a760((Unk_NavCharacter*)n);
}

// @func 0x002656e0
bool Unk_1499b50::Eval()
{
    auto s=(SearchSkill*)m_pOwner;
    auto n=GetNpc();
    auto group=at<void*>(n,0xeb8);
    if (group && sub_01f7230(group,s->command.field_50)==n) {
        auto b=child(n);
        if (!b || finished(b)) sub_01d8260(group,n);
        return true;
    }
    if (!(s->flags&32)) {
        if (group && sub_01f69b0(group,n)) {
            s->flags|=32;
            return true;
        }
        if (now()-s->startTime>=301) {
            BehaviorMoveTo::Params params(0);
            auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
            params.m_pos=UnkQ_InvRotate(parent->m_rot.m,s->command.field_60.m-parent->m_pos.m);
            params.field_4c=0;
            params.field_44=params.field_48=-1;
            params.field_94=0;
            params.m_lookAim=Unk_SearchLookAimMode();
            params.field_98=0;
            params.field_9c=1.f;
            moveTo(n,params);
            s->flags|=32;
            return true;
        }
    }
    if (!group || sub_01f69b0(group,n)) return true;
    int id=s->command.field_50;
    int order=0;
    if (!finished(child(n))) {
        auto coord=at<void*>(n,0xeb8);
        if (coord) order=sub_01f6b70(coord,n);
        float radius=6.f+3.5f*order;
        auto d=s->command.field_60.m-position(n).m;
        if (!(UnkV_Dot3(d,d)[0]<radius*radius)) return true;
        if (order<=0 && sub_022ac70(&at<Unk_SkVisibility>(search(n),0x1a0),id)) return true;
    }
    bool check=sub_01f7070(group,n);
    sub_01d8250(group,n);
    runner(n)->DestroyChildBehavior(n);
    if (check) {
        auto body=sub_01f6860(group,s->command.field_50);
        if (body && !at<U8>(body,0x2d)) sub_01e7f50(group,n,body);
        BehaviorCheckDead::Params params;
        params.field_20=0;
        params.field_10=s->command.field_60;
        params.m_lookAim=Unk_SearchLookAimMode();
        startChild<BehaviorCheckDead>(n,params);
    } else {
        if (order==2) {
            auto d=s->command.field_60.m-position(n).m;
            sub_086a680((Unk_NavCharacter*)n,position(n).m-d);
        }
        sub_0869fc0(chr(n),-1.f);
        if (order==1) {
            BehaviorInvestigate::Params params;
            startChild<BehaviorInvestigate>(n,params);
        }
    }
    return true;
}

// @func 0x00265c00 sym=_ZN11Unk_1499ba0D2Ev
// @func 0x00265c10 sym=_ZN11Unk_1499ba0D0Ev
Unk_1499ba0::~Unk_1499ba0() {}

// @func 0x00265c20
void Unk_1499ba0::OnEnter()
{
    auto s=(SearchSkill*)m_pOwner;
    stateFlags(search(GetNpc())).bit_0a=1;
    s->flags&=~16;
}

// @func 0x00265c60
void Unk_1499ba0::OnExit()
{
    auto n=GetNpc();
    stateFlags(search(n)).bit_0a=0;
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x00265ca0
bool Unk_1499ba0::Eval()
{
    auto s=(SearchSkill*)m_pOwner;
    if (!(s->flags&16)) {
        auto n=GetNpc();
        auto b=child(n);
        if (!b || finished(b)) {
            sub_0869fc0(chr(n),-1.f);
            s->flags|=16;
        }
    }
    return true;
}

// @func 0x00265d00 sym=_GLOBAL__sub_I_search_skill.cpp
U32 g_1587f90;
U32 g_1587f94;
U32 g_1587f98;
U32 g_1587f9c;
static struct Unk_Init1587f90 {
    Unk_Init1587f90() {
        g_1587f90 = 0;
        g_1587f94 = 150;
        g_1587f98 = 300;
        g_1587f9c = 300;
    }
} s_init1587f90;
Unk_SkillStateDesc g_1587fa0(sub_0264cc0,"Search",3);
Unk_SkillStateDesc g_1587fb8(sub_0264d00,"SearchAssignedSubGraph",3);
Unk_SkillStateDesc g_1587fd0(sub_0264d40,"SearchScripted",3);
Unk_SkillStateDesc g_1587fe8(sub_0264d80,"SearchRegroup",3);
Unk_SkillStateDesc g_1588000(sub_0264dc0,"SearchCheckDeadBody",3);
Unk_SkillStateDesc g_1588018(sub_0264e00,"SearchTalkToNoResponseNpc",3);
