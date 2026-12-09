// t1ps4/src/game/ai/coordinator/coordinator-manager.cpp (TU 240, 0x2014b0..0x201b04, 11 functions).
// Reconstruction by claude-opus.  Path from the assert strings.
//
// The coordinator manager (global g_157e480, 0x8580 bytes): one search coordinator at +0
// (search-coordinator.cpp, TU 235) and a pool of four combat coordinators (0x620 bytes each,
// combat-coordinator.cpp, TU 236) whose use is tracked in a 4-bit mask at +0x8578.  The
// search coordinator is started on first use; combat coordinators are started on demand and
// returned to the pool when their NPC group empties.
//
// Names with image evidence: FindBestSearchCoordinator, FindBestCombatCoordinator (assert
// function names), CanBeMember (assert expression 'pCoordinator->CanBeMember(pNpc)').
// Class names follow the file names (INFERRED); everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>

#include "unk/startup.h"     // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/assert.h"
#include "unk/process.h"     // GetProcessDeltaTime, g_1520448, __cxa_atexit

#define COORDINATOR_MANAGER_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/coordinator/coordinator-manager.cpp"

class Unk_NpcGroup;
int sub_01d4ff0(Unk_NpcGroup* pGroup);   // npc-group.cpp (TU 234): non-zero while the group has members [I]
void sub_01dda10();                      // combat-coordinator.cpp (TU 236): reset static settings

// Interface shared by both coordinator kinds (slots used here).
class Coordinator
{
public:
    virtual ~Coordinator();
    virtual void Start();                                       // +0x10
    virtual void vf_18();
    virtual void Stop();                                        // +0x20
    virtual void Update();                                      // +0x28
    virtual void vf_30();
    virtual bool CanBeMember(void* pNpc);                       // +0x38 [N: assert expression]
    virtual void vf_40();  virtual void vf_48();  virtual void vf_50();  virtual void vf_58();
    virtual void vf_60();  virtual void vf_68();  virtual void vf_70();  virtual void vf_78();
    virtual void vf_80();  virtual void vf_88();  virtual void vf_90();
    virtual void vf_98(void* a1, int a2, void* a3, void* a4);  // +0x98 broadcast by sub_02018c0

    Unk_NpcGroup* GetGroup() { return (Unk_NpcGroup*)((uint8_t*)this + 8); }   // group at +0x08 [V]
};

class SearchCoordinator : public Coordinator    // 0x6cf0 bytes
{
public:
    SearchCoordinator();                         // 0x1d6d90
    ~SearchCoordinator();                        // 0x1d7490
    void sub_01d7550();                          // start (first use)
    void sub_01d77a0();                          // group empty
    void sub_01d82c0();                          // update
    uint8_t m_data[0x6cf0 - 8];
};

class CombatCoordinator : public Coordinator    // 0x620 bytes
{
public:
    CombatCoordinator();                         // 0x1ddb80
    ~CombatCoordinator();                        // 0x1ddd30
    uint8_t m_data[0x620 - 8];
};

static const uint32_t kNumCombatCoordinators = 4;

class CoordinatorManager
{
public:
    CoordinatorManager() : m_combatUsed(0) {}
    ~CoordinatorManager();

    void               sub_0201510();
    void               sub_0201540();
    void               sub_0201560();
    SearchCoordinator* FindBestSearchCoordinator(void* pNpc);
    CombatCoordinator* FindBestCombatCoordinator(void* pNpc);
    void               sub_02018c0(void* a1, int a2, void* a3, void* a4);

    SearchCoordinator m_search;                                  // +0x0000
    CombatCoordinator m_combat[kNumCombatCoordinators];          // +0x6cf0
    bool              m_searchStarted;                           // +0x8570
    uint64_t          m_combatUsed;                              // +0x8578 one bit per m_combat
};

// Values set by the static initialiser just before the manager (roles UNRESOLVED).
struct Unk_CoordinatorTimes
{
    Unk_CoordinatorTimes() : field_0(0), field_4(150), field_8(300), field_c(300) {}
    uint32_t field_0, field_4, field_8, field_c;
};

static Unk_CoordinatorTimes g_157e468;   // .bss 0x157e468
static CoordinatorManager g_157e480;     // .bss 0x157e480 (reached through sub_0201500)

// lzcnt semantics (64 for 0).  INFERRED: the original subtracts the count from 63 instead
// of folding it to an xor, so its count was defined for 0.
static inline uint64_t Unk_Lzcnt64(uint64_t x)
{
    return x ? (uint64_t)__builtin_clzll(x) : 64;
}

// Iteration over the set bits of a coordinator mask: removes the lowest set bit from `bits`
// and returns its index, ~0 when none is left.  INFERRED helper (inlined everywhere).
static inline uint32_t Unk_PopLowestBit(uint64_t& bits)
{
    if (!bits)
        return ~0u;
    const uint64_t lowest = bits & -bits;
    bits ^= lowest;
    return 63 - Unk_Lzcnt64(lowest);
}

// List of every active coordinator: the search coordinator, then each combat coordinator
// in use.  0x30 bytes; stack copies are 32-byte aligned [V].
struct __attribute__((aligned(32))) Unk_CoordinatorList
{
    Unk_CoordinatorList();
    Coordinator* m_items[1 + kNumCombatCoordinators];   // +0x00
    int          m_count;                               // +0x28
};

// @func 0x002014b0 sym=_ZN18CoordinatorManagerD2Ev
CoordinatorManager::~CoordinatorManager()
{
}

// @func 0x00201500
// INFERRED: the manager instance.
CoordinatorManager* sub_0201500()
{
    return &g_157e480;
}

// @func 0x00201510
// Game init: combat settings reset, nothing in use.
void CoordinatorManager::sub_0201510()
{
    sub_01dda10();
    m_combatUsed = 0;
    m_searchStarted = false;
}

// @func 0x00201540
// Game close.
void CoordinatorManager::sub_0201540()
{
    m_combatUsed = 0;
    m_searchStarted = false;
}

// @func 0x00201560
// Update: coordinators whose group emptied are stopped (combat ones go back to the pool).
void CoordinatorManager::sub_0201560()
{
    if (m_searchStarted) {
        if (sub_01d4ff0(m_search.GetGroup())) {
            if (GetProcessDeltaTime() > 0.0f)
                m_search.sub_01d82c0();
        } else {
            m_search.sub_01d77a0();
        }
    }
    uint64_t bits = m_combatUsed;
    for (uint32_t i = Unk_PopLowestBit(bits); i < kNumCombatCoordinators; i = Unk_PopLowestBit(bits)) {
        CombatCoordinator& coordinator = m_combat[i];
        if (sub_01d4ff0(coordinator.GetGroup())) {
            if (GetProcessDeltaTime() > 0.0f)
                coordinator.Update();
        } else {
            (&m_combatUsed)[i >> 6] &= ~(1ull << (i & 63));
            coordinator.Stop();
        }
    }
}

// @func 0x00201680
void sub_0201680()
{
}

// @func 0x00201690
SearchCoordinator* CoordinatorManager::FindBestSearchCoordinator(void* pNpc)
{
    if (!m_searchStarted) {
        Unk_AllocContext ctx = { 0x39 };
        PushAllocator(&ctx, "", 0, "");
        m_searchStarted = true;
        m_search.sub_01d7550();
        PopAllocator();
    }
    SearchCoordinator* pCoordinator = &m_search;
    RECON_ASSERT(pCoordinator->CanBeMember(pNpc), "pCoordinator->CanBeMember(pNpc)",
                 COORDINATOR_MANAGER_FILE, "FindBestSearchCoordinator", 0x64);
    return pCoordinator;
}

// @func 0x00201730
// Name: FindBestCombatCoordinator [string-evidence: assert function name].
CombatCoordinator* CoordinatorManager::FindBestCombatCoordinator(void* pNpc)
{
    uint64_t bits = m_combatUsed;
    for (uint32_t i = Unk_PopLowestBit(bits); i < kNumCombatCoordinators; i = Unk_PopLowestBit(bits)) {
        if (m_combat[i].CanBeMember(pNpc))
            return &m_combat[i];
    }

    const uint64_t used = m_combatUsed;
    const uint64_t lowestClear = ~used & (used + 1);
    const uint64_t i = lowestClear ? 63 - Unk_Lzcnt64(lowestClear) : ~0ull;
    if ((uint32_t)i < kNumCombatCoordinators) {
        Unk_AllocContext ctx = { 0x39 };
        PushAllocator(&ctx, "", 0, "");
        (&m_combatUsed)[(uint32_t)i >> 6] |= 1ull << (i & 63);
        CombatCoordinator* pCoordinator = &m_combat[(uint32_t)i];
        pCoordinator->Start();
        PopAllocator();
        return pCoordinator;
    }
    RECON_ASSERTF(0, "0", COORDINATOR_MANAGER_FILE, "FindBestCombatCoordinator", 0x7f,
                  "Unable to spawn new combat coordinator!");
    return NULL;
}

// @func 0x002018c0
// Calls slot +0x98 of every active coordinator with the same arguments.
void CoordinatorManager::sub_02018c0(void* a1, int a2, void* a3, void* a4)
{
    Unk_CoordinatorList list;
    for (int i = 0; i < list.m_count; i++)
        list.m_items[i]->vf_98(a1, a2, a3, a4);
}

// @func 0x002019e0
Unk_CoordinatorList::Unk_CoordinatorList()
{
    for (uint32_t i = 0; i < 1 + kNumCombatCoordinators; i++)
        m_items[i] = NULL;
    m_items[0] = &g_157e480.m_search;
    m_count = 1;
    uint64_t bits = g_157e480.m_combatUsed;
    for (uint32_t i = Unk_PopLowestBit(bits); i < kNumCombatCoordinators; i = Unk_PopLowestBit(bits)) {
        m_items[m_count] = &g_157e480.m_combat[i];
        m_count++;
    }
}


// @func 0x00201a70 sym=_GLOBAL__sub_I_coordinator_manager.cpp
// Static initialiser: g_157e468, then the manager (destroyed at exit).
