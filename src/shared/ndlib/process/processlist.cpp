// processlist.cpp
//
// TU 1201, 13 functions, 0x00a6e010 .. 0x00a6ea05.
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/processlist.cpp'
// (tus.path_evidence = unique-cpp-path-string).
//
// What it is: a global pool of ProcessListNodes, 0x20-byte intrusive list nodes
// that hold a process handle (handle record + unique id).  The pool
// (g_pProcessListNodePool, 0x30 bytes) has a list head at +0x00 (searched by
// sub_0a6e8a0), the node array at +0x10, its capacity (kProcessListNodePoolCapacity,
// 0x400) at +0x18 and the free list at +0x20.  One spin lock (g_1769510) guards
// it.  Alloc takes the first free node and stores the handle of the given
// process; Free returns a node to the tail of the free list.
//
// Names from strings: StartUp, Alloc, Free (assert function names),
// IsValidNode (assert expressions 'pNode->IsValidNode()', 'IsValidNode()'),
// ProcessListNode and kProcessListNodePoolCapacity ('Out of ProcessListNodes --
// please increase kProcessListNodePoolCapacity'), g_pProcessListNodePool
// ('!g_pProcessListNodePool').  The member/static split is INFERRED.
#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/startup.h"
#include "unk/corelib-memory.h"
#include "unk/memory.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/processlist.cpp";

// @func 0x00a6e010 sym=_ZL11sub_0a6e010PcmPKcz
// @func 0x00a6e0d0 sym=_ZL11sub_0a6e0d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a6e010, sub_0a6e0d0)

enum { kProcessListNodePoolCapacity = 0x400 };   // [N] name, value from StartUp

struct ProcessListNode
{
    ProcessListNode*      m_pNext;   // +0x00 [V]
    ProcessListNode*      m_pPrev;   // +0x08 [V]
    Unk_ProcessHandle     m_hProcess;   // +0x10 [V] process handle record, id (Process+0x8c at Alloc time) at +0x18

    ProcessListNode();
    ~ProcessListNode();

    bool     IsValidNode() const;              // 0xa6e5d0
    void     Free();                           // 0xa6e6a0
    void     SetProcess(const Process* p);     // 0xa6e680 [I name]
    Process* GetProcess() const;               // 0xa6e820 [I name]
    bool     sub_0a6e8a0() const;

    static void             StartUp();         // 0xa6e1f0
    static void             sub_0a6e350();     // INFERRED: ShutDown
    static ProcessListNode* Alloc(const Process* p);   // 0xa6e3e0
};

// List head with next/prev only (the pool's +0x00 and +0x20).  [I]
struct Unk_ProcessListHead
{
    ProcessListNode* m_pNext;
    ProcessListNode* m_pPrev;
};

struct Unk_ProcessListNodePool       // 0x30 bytes (operator new(0x30))
{
    Unk_ProcessListHead m_list;      // +0x00 [V] self-linked when empty
    ProcessListNode*    m_pNodes;    // +0x10 [V] new ProcessListNode[capacity]
    U32                 m_capacity;  // +0x18 [V]
    U32                 pad_1c;
    Unk_ProcessListHead m_free;      // +0x20 [V] free list (the head's address is the sentinel)
};

Unk_ProcessListNodePool* g_1769500;   // g_pProcessListNodePool [N]
Unk_SpinLock             g_1769510;   // pool lock (0x20 bytes, Unk_SpinLock idiom)

static inline ProcessListNode* FreeSentinel(Unk_ProcessListNodePool* pool)
{
    return (ProcessListNode*)&pool->m_free;
}

static inline ProcessListNode* ListSentinel(Unk_ProcessListNodePool* pool)
{
    return (ProcessListNode*)&pool->m_list;
}

// Range and alignment test, inlined under the lock by Alloc/Free/sub_0a6e8a0.
static inline bool IsValidNodeUnlocked(const ProcessListNode* node)
{
    Unk_ProcessListNodePool* pool = g_1769500;
    if (!pool)
        return false;
    const ProcessListNode* first = pool->m_pNodes;
    if (node < first || node >= first + pool->m_capacity)
        return false;
    return (((U32)(uintptr_t)node - (U32)(uintptr_t)first) & 0x1f) == 0;
}

// @func 0x00a6e3c0
ProcessListNode::ProcessListNode()
    : m_pNext(NULL), m_pPrev(NULL), m_hProcess{NULL, 0}
{
}

// @func 0x00a6e3d0
// Destructor: empty, but non-trivial (the node array carries an array cookie and
// is freed through operator delete[] at node - 8).
ProcessListNode::~ProcessListNode()
{
}

// @func 0x00a6e1f0
// Creates the pool under allocator context 0x3c.
void ProcessListNode::StartUp()
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x3c;
    PushAllocator(&ctx, "", 0, "");

    RECON_ASSERT(!g_1769500, "!g_pProcessListNodePool", s_file, "StartUp", 0x14);

    Unk_ProcessListNodePool* pool = new Unk_ProcessListNodePool;
    pool->m_list.m_pNext = ListSentinel(pool);
    pool->m_list.m_pPrev = ListSentinel(pool);
    pool->m_pNodes = NULL;
    pool->m_free.m_pNext = NULL;
    pool->m_free.m_pPrev = NULL;
    pool->m_capacity = kProcessListNodePoolCapacity;

    ProcessListNode* nodes = new ProcessListNode[kProcessListNodePoolCapacity];
    pool->m_pNodes = nodes;
    U32 cap = pool->m_capacity;
    for (U64 i = 0; i < cap; ++i) {
        nodes[i].m_pNext = &nodes[i + 1];
        nodes[i].m_pPrev = &nodes[i] - 1;
    }
    nodes[0].m_pPrev = FreeSentinel(pool);
    g_1769500 = pool;
    nodes[cap - 1].m_pNext = FreeSentinel(pool);
    pool->m_free.m_pPrev = &nodes[cap - 1];
    pool->m_free.m_pNext = nodes;
    pool->m_list.m_pNext = ListSentinel(pool);
    pool->m_list.m_pPrev = ListSentinel(pool);
    __sync_lock_test_and_set(&g_1769510.m_word, (int64_t)0);

    PopAllocator();
}

// @func 0x00a6e350
// INFERRED: ShutDown.  Frees the node array and the pool under context 0x3c.
// UNRESOLVED: meaning of sub_0c7cfe0("", 0, "") and sub_0c7e290 (allocator
// bookkeeping of memory.cpp).
void ProcessListNode::sub_0a6e350()
{
    if (!g_1769500)
        return;
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx;
    ctx.field_00 = 0x3c;
    sub_0c7e290(&ctx);
    Unk_ProcessListNodePool* pool = g_1769500;
    if (pool) {
        delete[] pool->m_pNodes;
        delete pool;
    }
    g_1769500 = NULL;
}

// @func 0x00a6e3e0
ProcessListNode* ProcessListNode::Alloc(const Process* p)
{
    Unk_SpinLockAcquire(&g_1769510.m_word);
    Unk_ProcessListNodePool* pool = g_1769500;
    ProcessListNode* node = pool->m_free.m_pNext;
    if (node == FreeSentinel(pool)) {
        Unk_SpinLockRelease(&g_1769510.m_word);
        RECON_ASSERTF(false, "pNode", s_file, "Alloc", 0x3f,
                      "Out of ProcessListNodes -- please increase kProcessListNodePoolCapacity");
        return NULL;
    }
    node->m_pNext->m_pPrev = node->m_pPrev;
    node->m_pPrev->m_pNext = node->m_pNext;
    node->m_pNext = NULL;
    node->m_pPrev = NULL;
    Unk_SpinLockRelease(&g_1769510.m_word);

    Unk_SpinLockAcquire(&g_1769510.m_word);
    bool valid = IsValidNodeUnlocked(node);
    Unk_SpinLockRelease(&g_1769510.m_word);
    RECON_ASSERT(valid, "pNode->IsValidNode()", s_file, "Alloc", 0x42);

    node->SetProcess(p);
    return node;
}

// @func 0x00a6e5d0
bool ProcessListNode::IsValidNode() const
{
    Unk_SpinLockAcquire(&g_1769510.m_word);
    bool valid = IsValidNodeUnlocked(this);
    Unk_SpinLockRelease(&g_1769510.m_word);
    return valid;
}

// @func 0x00a6e680
void ProcessListNode::SetProcess(const Process* p)
{
    // Q14: one if filling both locals keeps the two zero constants before the test.
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (p) {
        pRec = p->m_pHandle;
        id = p->field_8c;
    }
    m_hProcess.m_pRec = pRec;
    m_hProcess.m_id = id;
}

// @func 0x00a6e6a0
void ProcessListNode::Free()
{
    m_hProcess.m_pRec = NULL;
    m_hProcess.m_id = 0;

    Unk_SpinLockAcquire(&g_1769510.m_word);
    bool valid = IsValidNodeUnlocked(this);
    Unk_SpinLockRelease(&g_1769510.m_word);
    RECON_ASSERT(valid, "IsValidNode()", s_file, "Free", 0x4e);

    Unk_SpinLockAcquire(&g_1769510.m_word);
    Unk_ProcessListNodePool* pool = g_1769500;
    m_pNext->m_pPrev = m_pPrev;
    m_pPrev->m_pNext = m_pNext;
    m_pNext = NULL;
    m_pPrev = NULL;
    // The free-list head is used as a node (sentinel): its accesses may alias this node's
    // links, so the NULL stores stay and m_pPrev is reloaded [V 0xa6e7ee, 0xa6e806].
    ProcessListNode* head = FreeSentinel(pool);
    m_pPrev = head->m_pPrev;
    m_pNext = head;
    head->m_pPrev = this;
    m_pPrev->m_pNext = this;
    Unk_SpinLockRelease(&g_1769510.m_word);
}

// @func 0x00a6e820
// The process the node refers to, if it is still alive (handle dereference with
// the access hooks).
Process* ProcessListNode::GetProcess() const
{
    return Unk_ProcessFromHandle(m_hProcess);
}

// @func 0x00a6e8a0
// True when the node is valid and linked into the pool's list at +0x00 (which
// nothing in this TU fills).  Role UNRESOLVED.
bool ProcessListNode::sub_0a6e8a0() const
{
    Unk_SpinLockAcquire(&g_1769510.m_word);
    bool valid = IsValidNodeUnlocked(this);
    Unk_SpinLockRelease(&g_1769510.m_word);
    if (!valid || !g_1769500)
        return false;

    Unk_SpinLockAcquire(&g_1769510.m_word);
    Unk_ProcessListNodePool* pool = g_1769500;
    for (ProcessListNode* n = pool->m_list.m_pNext; n != ListSentinel(pool); n = n->m_pNext) {
        if (n == this) {
            Unk_SpinLockRelease(&g_1769510.m_word);
            return true;
        }
    }
    Unk_SpinLockRelease(&g_1769510.m_word);
    return false;
}

// @func 0x00a6e9f0
// Static initialiser of the TU (no callers, last function): constructs the lock.
// Written as a function because the project build cannot name the compiler's
// _GLOBAL__sub_I symbol through a marker.
void sub_0a6e9f0(void)
{
    __sync_lock_test_and_set(&g_1769510.m_word, (int64_t)0);
    g_1769510.field_10 = 0;
}
