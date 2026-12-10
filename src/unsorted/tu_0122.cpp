// TU 122 (0x109020..0x1091db, 11 functions), source path unknown.
// Reconstruction by claude-opus.
//
// BehaviorTree: a Behavior (vtable 0x1481160, 0x38 bytes, type record g_1576468 with parent
// "Behavior", behaviour type id 0xf173bea7) that only forwards vf_28 to the runner object
// and otherwise keeps the base behaviour or empty overrides.
//
// Names with image evidence: BehaviorTree (type record name; DB names of the factory and
// destructors).
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/ndlib-util.h"   // Unk_TypeRecord, sub_0beb8e0
#include "unk/behavior.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

class BehaviorTree : public Behavior
{
public:
    BehaviorTree();
    virtual ~BehaviorTree();
    virtual void vf_10();
    virtual void vf_28(Unk_BehaviorRunner* pRunner, void* arg);
    virtual void vf_30(Unk_BehaviorRunner* pNpc, void* pEvent);   // signature: Behavior (TU 131, o55-gbeh-1)
    virtual void vf_48();
    virtual void vf_60(Unk_Npc* pNpc);
    virtual const char* vf_68();
};

Unk_TypeRecord g_1576468;   // type record "BehaviorTree"

// @func 0x00109020 sym=_ZL20BehaviorTree_FactoryPvS_
// Name: DB 'BehaviorTree::$TypeFactory' [string-evidence: type record].
static void* BehaviorTree_Factory(void* pParams, void* pMem)
{
    (void)pParams;
    if (pMem == NULL)
        pMem = operator new(sizeof(BehaviorTree));
    return new (pMem) BehaviorTree();
}

// @func 0x00109080
BehaviorTree::BehaviorTree()
    : Behavior(0xf173bea7)
{
    sub_010dd80(0);
    m_status = 1;
}

// @func 0x001090c0
void BehaviorTree::vf_28(Unk_BehaviorRunner* pRunner, void* arg)
{
    pRunner->vc0(arg, 0);
}

// @func 0x001090f0 sym=_ZN12BehaviorTreeD0Ev

// @func 0x001090e0 sym=_ZN12BehaviorTreeD1Ev
BehaviorTree::~BehaviorTree()
{
}

// @func 0x00109110
void BehaviorTree::vf_10()
{
}

// @func 0x00109120
void BehaviorTree::vf_30(Unk_BehaviorRunner* pNpc, void* pEvent)
{
}

// @func 0x00109130
void BehaviorTree::vf_48()
{
}

// @func 0x00109140
void BehaviorTree::vf_60(Unk_Npc* pNpc)
{
}

// @func 0x00109150
const char* BehaviorTree::vf_68()
{
    return "";
}

// @func 0x00109160 sym=_GLOBAL__sub_I_tu_0122.cpp
// Static initialiser: type "BehaviorTree" (parent Behavior, size 0x38).
static struct Unk_1576460 { U32 m_value; Unk_1576460() : m_value(0) {} } s_1576460;   // UNRESOLVED
static void RegisterTypes()
{
    static const char kName[] = "BehaviorTree";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1576468, (void*)kName, id, BehaviorTree_Factory, sizeof(BehaviorTree),
                StringToStringId("Behavior", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1576468, g_1520448);
}
static struct Unk_Init122 { Unk_Init122() { RegisterTypes(); } } s_init122;
