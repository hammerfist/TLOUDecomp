// process.cpp
//
// TU 1220, 118 functions, 0x00a7c8f0 .. 0x00a809ca.
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/process.cpp'
//
// The Process base class (layout in unk/process.h) and the per-frame process
// machinery around it:
//   * per-job "context process" hashes (g_1771580: process whose code runs on a
//     job; g_17715e0: process being updated on a job), reader/writer locked;
//   * Process construction, the state machine (a state is a polymorphic object
//     built by its state record's factory inside a buffer owned by the process;
//     Active and Die are the base states), event dispatch, relocation;
//   * ExecuteProcesses: per bucket, the parallel list runs as jobs
//     (AsyncProcExecuteUpdateJob through SpawnerJob), the serial list inline;
//     snapshots are refreshed before and after by ProcessUpdateSnapshotJob jobs;
//   * KillTree, the dead list, CleanupDeadList, DestroyProcess;
//   * debug access checks (CheckProcessAccessConflict, RecordProcessAccess).
//
// Names: strings in the image (assert function names, expression texts, type,
// state and job names) give the curated names; everything else is INFERRED and
// keeps a sub_ name.  Reconstructed by recon-proc from the disassembly.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/hashtable.h"
#include "unk/msg.h"
#include "unk/memory.h"
#include "unk/job.h"
#include "unk/text.h"
#include "../../corelib/job/job-system.h"
#include "../../corelib/memory/allocator-heap.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/process.cpp";

// @func 0x00a7c8f0 sym=_ZL11sub_0a7c8f0PcmPKcz
// @func 0x00a7c9b0 sym=_ZL11sub_0a7c9b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a7c8f0, sub_0a7c9b0)

// ---------------------------------------------------------------------------
// Callees in other TUs (declared here so unk/process.h stays small).
// ---------------------------------------------------------------------------
// process-tree.cpp (TU 1203)
void     sub_0a6ef30(Process* p, const char* name);   // copy the debug name
void     sub_0a6f140(Process* p);                     // unlink from the tree [I]
Process* sub_0a6f450(Process* p, Process* root);      // pre-order next inside root's subtree
Process* sub_0a6f4d0(Process* p);                     // p when (m_flags & 1), else NULL
// process-heap.cpp (TU 1214) defines ProcessHeap (base RelocatableHeap); only the
// member called here is repeated.  INFERRED view: same mangled name as the real one.
class ProcessHeap
{
public:
    void ScanForProcessDroppings();   // 0xa75e70 [N]
};
// debug-selection.cpp (TU 1209)
StringIdSelection* sub_0a73e90();     // DebugSelection::Get() [N from KillTree's assert text]
// level code (TU outside ndlib/process): attach / detach a process [I]
void sub_079dde0(void* pLevel, Process* p);
void sub_079df80(void* pLevel, Process* p);
// relocatable heap (TU outside ndlib/process): free a process block [I]
void sub_09881a0(void* pHeap, Unk_ProcessHandleRec* pRec);
// UNRESOLVED role, called after waiting for the bucket-7 spawner job
void sub_0a5ccc0();
// type factory (type-factory.cpp): record is (derived from) id
bool sub_0bebb00(const Unk_TypeRecord* rec, uint32_t id);
// StringId wrapper constructor: stores the value [I]
void sub_09c9810(U32* pOut, U32 value);
// Save-buffer access (TU outside ndlib/process): data pointer at +0x18 [V]
void sub_0808f40(void* pBuf, U32* pSize, U32 align);
void sub_0808800(void* pBuf, U32 size);
// unk/ndlib-util.h cannot be included next to unk/process.h (Unk_ProcessHandle
// clash).  Same declaration as there:
uint8_t* sub_09b1f00(void);
// Layout-identical view of Unk_BitStream (unk/ndlib-util.h, TU 1386); the
// constructor is not called here, only the init overload 0xbfe1d0.
struct Unk_BitStream
{
    uint8_t* m_data;
    uint32_t m_numBits;
    uint32_t m_maxBits;
    uint32_t field_10;
    void sub_0bfe1d0(const void* data, uint32_t bytes);
};
// "Exec legend" debug text printed after the process tree dump (rodata 0x1167b88).
extern const char g_1167b88[];
// Previous/current value pair copied before each process update [V]; role UNRESOLVED.
extern U64 g_17697a0[2];
// Bucket names (8 entries), indexed by ProcessBucket (relro 0x14ee050; only 0xa7cad0 reads it).
static const char* const g_14ee050[8] = {
    "Task", "MainDriver", "Platform", "Default", "Character", "Attach", "SubAttach", "Effect",
};
// g_assertWhenSelectedProcessKilled [N: assert text in KillTree]
extern U8 g_17699f0;

// ---------------------------------------------------------------------------
// State machine types.
// ---------------------------------------------------------------------------
typedef Unk_ProcessStateObj* (*Unk_StateFactoryFn)(const Unk_StateRecord* pRecord, void* pMem);

// State descriptor, 0x20 bytes, built by sub_001b9a0 [V].  Type name UNRESOLVED.
struct Unk_StateRecord
{
    const char*        m_className;   // +0x00 [V] "Process"
    const char*        m_stateName;   // +0x08 [V] "Active" (returned by 0xa7f210)
    Unk_StateFactoryFn m_factory;     // +0x10 [V] called by SwitchToNewState
    StringId32         m_stateId;     // +0x18 [V] SID(m_stateName)
    I32                m_priority;    // +0x1c [V] compared by vf_160
};
void sub_001b9a0(Unk_StateRecord* pRecord, const char* className, const char* stateName,
                 Unk_StateFactoryFn factory, StringId32 stateId, I32 priority);   // TU 3

// State object base, 0x18 bytes.  Name UNRESOLVED.  Vtable: D1, D0, OnEvent,
// Enter, Exit, Update, Relocate [slot roles V from the calls below].
class Unk_ProcessStateObj
{
public:
    virtual ~Unk_ProcessStateObj();                                    // +0x00/+0x08 0xa7d4a0 / 0xa7d4b0
    virtual void OnEvent(Unk_Event* pEvent);                           // +0x10 0xa7d4c0
    virtual void Enter() {}                                            // +0x18 UNRESOLVED base body
    virtual void Exit() {}                                             // +0x20 UNRESOLVED base body
    virtual void Update() {}                                           // +0x28 UNRESOLVED base body
    virtual void Relocate(I64 delta, uintptr_t lo, uintptr_t hi);      // +0x30 0xa7d4d0

    Process*               m_pOwner;   // +0x08 [V] set by SwitchToNewState
    const Unk_StateRecord* m_pRecord;  // +0x10 [V] set by the factory
};

class Process::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // DB 'Process::Active::$StateFactory'
};
class Process::Die : public Unk_ProcessStateObj
{
public:
    virtual ~Die();
    virtual void Enter();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // DB 'Process::Die::$StateFactory'
};

// ---------------------------------------------------------------------------
// Globals (.bss 0x1771520 .. 0x17717e0).
// ---------------------------------------------------------------------------
// Context hash: job id -> Process*, with a reader/writer lock word (bit 63 =
// writer, low bits = reader count).  'm_contextHash' [N].  0x60 bytes.
struct Unk_ProcessContextHash
{
    Unk_HashTable<U64, Process*> m_table;   // +0x00
    U64                          pad_48;
    volatile I64                 m_lock;    // +0x50
    U64                          pad_58;

    Unk_ProcessContextHash()
    {
        m_table.m_buckets = NULL;
        m_table.m_pDeadList = NULL;
        m_table.m_numBuckets = 0;
        m_table.m_initialized = false;
        __sync_lock_test_and_set(&m_lock, (I64)0);
    }
    void LockRead()
    {
        for (;;) {
            const I64 v = m_lock & 0x7fffffffffffffffLL;
            if (__sync_bool_compare_and_swap(&m_lock, v, v + 1))
                break;
        }
        __builtin_ia32_lfence();
    }
    void UnlockRead()
    {
        __builtin_ia32_sfence();
        __sync_fetch_and_sub(&m_lock, (I64)1);
    }
    void LockWrite()
    {
        while (!__sync_bool_compare_and_swap(&m_lock, (I64)0, (I64)0x8000000000000000ULL)) {
        }
        __builtin_ia32_lfence();
    }
    void UnlockWrite()
    {
        __builtin_ia32_sfence();
        __sync_lock_test_and_set(&m_lock, (I64)0);
    }
};

struct Unk_ProcessSpinLockInit
{
    Unk_SpinLock m_lock;
    Unk_ProcessSpinLockInit()
    {
        __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
        m_lock.field_10 = 0;
    }
};
static Unk_ProcessSpinLockInit g_1771520;          // dead-list lock
Unk_ProcessContextHash  g_1771580;          // context process per job
Unk_ProcessContextHash  g_17715e0;          // updating process per job
static U32                     g_1771560;          // user-id counter (atomic)
Process*                g_1771570;          // dead list head (linked through +0x98)
U8                      g_1771578;          // set while ProcessMgr::Init builds the tree nodes
U8                      g_177157a;          // g_cleanupDeadListInProgress [N]
U8                      g_177157b;          // Process::s_assertParallelUpdateAccessTrap [N]
U8                      g_177157c;
U8                      g_177157d;
Process*                g_1771760;          // process being run by the serial loop
U32                     g_1771768;          // g_currentBucket [N]

// ---------------------------------------------------------------------------
// Bucket names and context hashes
// ---------------------------------------------------------------------------

// @func 0x00a7cad0
// INFERRED: ProcessBucket -> name, "<unknown>" outside 0..7.
const char* sub_0a7cad0(int bucket)
{
    if ((U32)bucket <= 7)
        return g_14ee050[bucket];
    return "<unknown>";
}

// @func 0x00a7cb10
// INFERRED: initialise one context hash (64 entries).
void sub_0a7cb10(Unk_ProcessContextHash* pHash)
{
    pHash->m_table.Init(0x40, "", 0, "");
}

// @func 0x00a7caf0
// INFERRED: init both context hashes (called by ProcessMgr::Init).
void sub_0a7caf0()
{
    sub_0a7cb10(&g_1771580);
    sub_0a7cb10(&g_17715e0);
}

static inline Process* Unk_LookupContext(Unk_ProcessContextHash* pHash)
{
    const U64 job = (U64)GetActiveJobId();
    if (!pHash->m_table.m_initialized)
        return NULL;
    pHash->LockRead();
    Unk_HashTable<U64, Process*>::Node* end = pHash->m_table.EndNode();
    Unk_HashTable<U64, Process*>::Iter it = pHash->m_table.Find(job);
    Process* p = it.node != end ? it.node->value : g_1769bb0.field_1b8;   // IdleProcess
    pHash->UnlockRead();
    return p;
}

// @func 0x00a7d160
// Process running on the current job; IdleProcess when none is registered.
Process* GetContextProcess()
{
    return Unk_LookupContext(&g_1771580);
}

// @func 0x00a7d230
// INFERRED: process being updated on the current job (same body, g_17715e0).
Process* sub_0a7d230()
{
    return Unk_LookupContext(&g_17715e0);
}

void SetProcessContextForJobId(Unk_ProcessContextHash* pHash, U64 jobId, Process* pProcess);

// @func 0x00a7d300
// INFERRED: set the updating process of the current job.
void sub_0a7d300(Process* p)
{
    SetProcessContextForJobId(&g_17715e0, (U64)GetActiveJobId(), p);
}

// @func 0x00a7d330
// IdleProcess (or NULL) removes the entry.
void SetProcessContextForJobId(Unk_ProcessContextHash* pHash, U64 jobId, Process* pProcess)
{
    Process* value = pProcess != g_1769bb0.field_1b8 ? pProcess : NULL;
    pHash->LockWrite();
    RECON_ASSERT(pHash->m_table.m_pDeadList != NULL, "!m_contextHash.IsFull()", s_file,
                 "SetProcessContextForJobId", 0x119);
    if (value) {
        pHash->m_table.Insert(jobId, value, 0);
    } else {
        Unk_HashTable<U64, Process*>::Iter it = pHash->m_table.Find(jobId);
        if (it.node != pHash->m_table.EndNode())
            pHash->m_table.Erase(it);
    }
    pHash->UnlockWrite();
}

// @func 0x00a80600 sym=_ZN13Unk_HashTableImP7ProcessE6InsertEmRKS1_i
// corelib hashtable Insert, instantiated for the context hashes (unk/hashtable.h).

// ---------------------------------------------------------------------------
// State object base
// ---------------------------------------------------------------------------

// @func 0x00a7d4a0 sym=_ZN19Unk_ProcessStateObjD2Ev
Unk_ProcessStateObj::~Unk_ProcessStateObj()
{
}
// @func 0x00a7d4b0 sym=_ZN19Unk_ProcessStateObjD0Ev
// (deleting destructor: operator delete)

// @func 0x00a7d4c0
// Default event handling: forward to the owner (Process slot +0x78).
void Unk_ProcessStateObj::OnEvent(Unk_Event* pEvent)
{
    m_pOwner->vf_78(pEvent);
}

// Q14: the pointer is read once into a local, so the range tests come before the null test as in the original.
#define UNK_RELOCATE(ptr, delta, lo, hi)                                              \
    do {                                                                              \
        uintptr_t value_ = (uintptr_t)(ptr);                                          \
        if (value_ < (hi) && value_ >= (lo) && value_ != 0)                           \
            *(uintptr_t*)&(ptr) = value_ + (delta);                                   \
    } while (0)

// @func 0x00a7d4d0
void Unk_ProcessStateObj::Relocate(I64 delta, uintptr_t lo, uintptr_t hi)
{
    UNK_RELOCATE(m_pOwner, delta, lo, hi);
}

// @func 0x00a7d4f0
// INFERRED: validate + relocate every process in the process heap.
void sub_0a7d4f0()
{
    sub_0a75f90((ProcessHeap*)g_1769bb0.field_1c0);
}

// @func 0x00a7d510
// INFERRED: scan the process heap.
void sub_0a7d510()
{
    ((ProcessHeap*)g_1769bb0.field_1c0)->ScanForProcessDroppings();
}

// @func 0x00a7d530
// DB 'Process::$TypeFactory': Process is abstract for the type registry (NULL).
void* Process_TypeFactory(void* a, void* b)
{
    (void)a;
    (void)b;
    return NULL;
}

// @func 0x00a7d540
// DB 'ProcessTreeNode::$TypeFactory'.
void* ProcessTreeNode_TypeFactory(void* a, void* b)
{
    (void)a;
    (void)b;
    return NULL;
}

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------

// @func 0x00a7d650
// INFERRED: next unique process id (never 0; the counter wraps).
U32 sub_0a7d650()
{
    static U32 s_nextId = 0;
    U32 id = __sync_fetch_and_add(&s_nextId, 1);
    if (id == 0)
        id = __sync_fetch_and_add(&s_nextId, 1);
    return id;
}

// @func 0x00a7d550 sym=_ZN7ProcessC2Ev
Process::Process()
{
    field_28 = NULL;
    field_30 = 0;
    field_38 = NULL;
    field_88 = 0;
    field_50 = NULL;
    field_58 = NULL;
    field_60 = NULL;
    field_68 = NULL;
    field_70 = 0;
    m_pHandle = NULL;
    field_8c = sub_0a7d650();
    field_90 = NULL;
    field_98 = 0;
    m_pLevel = NULL;
    field_a8 = 0;
    field_ac = -1;
    field_b0 = NULL;
    field_b8 = 0;
    m_flags = 0x120001;
    field_80 = NULL;
    field_48 = -1;
    m_name[0] = 0;
}

// @func 0x00a7d6b0 sym=_ZN7ProcessC2EPKcP20Unk_ProcessHandleRec
// Tree-node constructor (ProcessMgr::Init): typed "ProcessTreeNode" [I from the id].
Process::Process(const char* name, Unk_ProcessHandleRec* pHandle)
{
    field_28 = name;
    field_30 = StringToStringId(name, true);
    field_38 = sub_0bebb70(&g_1a89ce8, 0x971d03e4);
    field_50 = NULL;
    field_58 = NULL;
    field_60 = NULL;
    field_68 = NULL;
    field_70 = 0;
    m_pHandle = pHandle;
    field_88 = 0;
    field_8c = 0;
    field_90 = NULL;
    field_98 = 0;
    m_pLevel = NULL;
    field_a8 = 0;
    field_ac = -1;
    field_b0 = NULL;
    field_b8 = 0;
    field_80 = NULL;
    m_flags = 0;
    pHandle->m_pProcess = this;
    sub_0a6ef30(this, name);
}

// @func 0x00a7d770 sym=_ZN7ProcessD2Ev
// @func 0x00a7d7d0 sym=_ZN7ProcessD0Ev
Process::~Process()
{
    if (!g_17152a0 && m_pLevel != NULL)
        RECON_ASSERT_FAIL("!m_pLevel", s_file, "~Process", "", 0x1b8);
}

// @func 0x00a7d840
// INFERRED: set the user-id name counter.
void sub_0a7d840(U32 value)
{
    __sync_lock_test_and_set(&g_1771560, value);
}

// @func 0x00a7d850
// Init: give the process a unique user id "<name>-<n>" when it has none.
I32 Process::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    (void)pInfo;
    m_flags |= 0x40;
    if (field_a8 == 0) {
        char name[0x30];
        char digits[0x10];
        const char* base = vf_30();
        const U32 len = (U32)strlen(base);
        strcpy(name, base);
        name[len] = '-';
        U32 n = g_1771560 & 0x7fffffff;
        U32 count = 0;
        do {
            digits[count++] = (char)('0' | (n % 10));
            n /= 10;
        } while (n != 0);
        char* out = &name[len + 1];
        for (U32 i = count; i != 0; --i)
            *out++ = digits[i - 1];
        name[len + 1 + count] = 0;
        __sync_fetch_and_add(&g_1771560, 1);
        field_a8 = StringToStringId(name, true);
    }
    return 0;
}

// @func 0x00a7da70
I32 Process::vf_68(Unk_ProcessSpawnInfo* pInfo)
{
    (void)pInfo;
    m_flags |= 0x80;
    return 0;
}

// @func 0x00a7da80
void Process::vf_78(Unk_Event* pEvent)
{
    (void)pEvent;
}

// @func 0x00a7da90
void Process::vf_150()
{
}

// @func 0x00a7daa0
// OnKillProcess [N medium, see process.h]: sets m_reachedOnKill, leaves the level.
void Process::vf_158()
{
    m_flags |= 0x100;
    if (m_pLevel != NULL) {
        sub_079df80(m_pLevel, this);
        m_pLevel = NULL;
    }
}

// @func 0x00a7dae0
// May the pending state be replaced by pState (strictly lower priority value wins).
bool Process::vf_160(const void* pState)
{
    const Unk_StateRecord* pending = field_90->m_pPending;
    return pending == NULL || ((const Unk_StateRecord*)pState)->m_priority < pending->m_priority;
}

// @func 0x00a7db00
ProcessSnapshot* Process::vf_170()
{
    return sub_0a73910(this);
}

// @func 0x00a7db10
// INFERRED: refresh the process's own snapshot.
void sub_0a7db10(Process* p)
{
    p->RefreshSnapshot((ProcessSnapshot*)p->field_80);
}

// @func 0x00a7db30
// Event dispatch: to the current state, else to vf_78.
void Process::vf_c0(Unk_Event* pEvent, bool a2)
{
    // With a2 set or flag 2 set the event is dropped: both tests branch straight to the ret.
    if (a2 || (m_flags & 2))
        return;
    __builtin_ia32_lfence();
    field_46 = 1;
    __builtin_ia32_sfence();
    Unk_ProcessState* fsm = field_90;
    if (fsm != NULL && fsm->m_pCurrent != NULL) {
        fsm->m_pCurrent->OnEvent(pEvent);
        return;
    }
    vf_78(pEvent);
}

// @func 0x00a7db70
// INFERRED: index of the process's handle record in the heap's record array.
U32 sub_0a7db70(const Process* p)
{
    const Unk_ProcessHandleRec* records = *(Unk_ProcessHandleRec* const*)((const U8*)p->field_70 + 0x90);
    return (U32)(p->m_pHandle - records);
}

// @func 0x00a7db90
void Process::vf_70()
{
    vf_58();
}

// @func 0x00a7dba0
U32 Process::vf_80()
{
    return 0x100;
}

// @func 0x00a7dbb0
// Relocate the snapshot, the state machine and the state object.
void Process::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    if (field_80 != NULL) {
        ((ProcessSnapshot*)field_80)->vf_08(delta, lo, hi);
        UNK_RELOCATE(field_80, delta, lo, hi);
    }
    Unk_ProcessState* fsm = field_90;
    if (fsm != NULL) {
        UNK_RELOCATE(fsm->field_20, delta, lo, hi);
        if (fsm->m_pCurrent != NULL)
            fsm->m_pCurrent->Relocate(delta, lo, hi);
        UNK_RELOCATE(fsm->m_pCurrent, delta, lo, hi);
        UNK_RELOCATE(field_90, delta, lo, hi);
    }
    m_flags |= 0x400;
}

// @func 0x00a7dc90
void Process::vf_40()
{
    m_flags &= ~0x400u;
    if (field_80 != NULL)
        ((ProcessSnapshot*)field_80)->field_53 = false;
}

// @func 0x00a7dcb0
void Process::vf_48()
{
}

// The link field is read only after the handle test, so it is passed as a member pointer.
static inline Process* Unk_TreeLink(const Process* p, Unk_ProcessHandleRec* Process::*link)
{
    if (p->m_pHandle == NULL)
        return NULL;
    Unk_ProcessHandleRec* rec = p->*link;
    return rec != NULL ? rec->m_pProcess : NULL;
}

// @func 0x00a7dcc0
Process* sub_0a7dcc0(const Process* p)
{
    return Unk_TreeLink(p, &Process::field_50);
}

// @func 0x00a7dce0
Process* sub_0a7dce0(const Process* p)
{
    return Unk_TreeLink(p, &Process::field_50);
}

// @func 0x00a7dd00
Process* sub_0a7dd00(const Process* p)
{
    return Unk_TreeLink(p, &Process::field_58);
}

// @func 0x00a7dd20
Process* sub_0a7dd20(const Process* p)
{
    return Unk_TreeLink(p, &Process::field_60);
}

// @func 0x00a7dd40
Process* sub_0a7dd40(const Process* p)
{
    return Unk_TreeLink(p, &Process::field_68);
}

// @func 0x00a7dd60
U64 Process::vf_138()
{
    return 0;
}

// @func 0x00a7dd70
void Process::vf_140(EntitySpawner* pSpawner)
{
    (void)pSpawner;
}

// ---------------------------------------------------------------------------
// State machine
// ---------------------------------------------------------------------------

// @func 0x00a7dd80
void* sub_0a7dd80(const Process* p)
{
    return p->field_90 != NULL ? p->field_90->m_pCurrent : NULL;
}

// @func 0x00a7dda0
// INFERRED: updates spent in the current state.
U32 sub_0a7dda0(const Process* p)
{
    return p->field_90 != NULL ? p->field_90->field_2c : 0;
}

// @func 0x00a7ddc0
// INFERRED: restart the state timer.
void sub_0a7ddc0(Process* p)
{
    Unk_ProcessState* fsm = p->field_90;
    if (fsm != NULL) {
        fsm->field_28 = p->field_b0->m_frame;
        fsm->field_2c = 0;
    }
}

// @func 0x00a7ddf0
// INFERRED: at least *pFrames frames in the current state.
bool sub_0a7ddf0(const Process* p, const I32* pFrames)
{
    const Unk_ProcessState* fsm = p->field_90;
    return fsm != NULL && (I32)(p->field_b0->m_frame - fsm->field_28) >= *pFrames;
}

// @func 0x00a7de20
// INFERRED: at least *pFrames frames since *pStart.
bool sub_0a7de20(const Process* p, const I32* pFrames, const I32* pStart)
{
    return p->field_b0->m_frame - *pStart >= *pFrames;
}

// @func 0x00a7de40
Unk_ProcessFrames Process::vf_b0() const
{
    Unk_ProcessFrames r;
    const Unk_ProcessState* fsm = field_90;
    if (fsm != NULL && fsm->m_pCurrent != NULL)
        r.m_value = field_b0->m_frame - (I32)fsm->field_28;
    else
        r.m_value = 0;
    return r;
}

// @func 0x00a7de70
bool sub_0a7de70(const Process* p)
{
    return p->field_90 != NULL && p->field_90->m_pCurrent != NULL;
}

// @func 0x00a7de90
bool sub_0a7de90(const Process* p)
{
    return p->field_90 != NULL && p->field_90->m_pPending != NULL;
}

// @func 0x00a7deb0
// SwitchToNewState [N, assert function name; the name is also used by 0xc029c0]: build the pending state in the state buffer (a heap
// allocator over it is pushed while the factory and Enter run), then measure
// what the state used.
void sub_0a7deb0(Process* p)
{
    Unk_ProcessState* fsm = p->field_90;
    AllocatorHeap allocInst(NULL);
    allocInst.sub_0c7ec20(fsm->field_20, fsm->m_stateAllocSize);
    PushAllocator((Unk_Allocator*)&allocInst, "", 0, "");
    const U32 numAllocators = GetAllocatorStackDepth();
    p->m_flags |= 0x10000;
    fsm->m_stateSize = 0;
    const Unk_StateRecord* rec = fsm->m_pPending;
    Unk_ProcessStateObj* state = rec->m_factory(rec, fsm->field_20);
    fsm->m_pCurrent = state;
    state->m_pOwner = p;
    fsm->m_pPending = NULL;
    sub_0a7ddc0(p);
    p->m_flags &= ~0x1000u;
    state->Enter();

    HeapArena* arena = allocInst.sub_0c7ebb0();
    RECON_ASSERT(arena->field_08 >= arena->m_pTop, "GetStackCurrent() >= GetHeapCurrent()",
                 ".\\corelib/memory/heaparena.h", "GetFreeSize", 0xbd);
    const U32 freeSize = (U32)(arena->field_08 - arena->m_pTop);
    fsm->m_stateSize = (U16)((fsm->m_stateAllocSize - freeSize + 3) & 0xfffc);
    RECON_ASSERT(fsm->m_stateSize <= fsm->m_stateAllocSize, "fsm.m_stateSize <= fsm.m_stateAllocSize",
                 s_file, "SwitchToNewState", 0x38f);
    p->m_flags = (p->m_flags & 0xfffef7ffu) | 0x800;
    RECON_ASSERT(GetAllocatorStackDepth() == numAllocators,
                 "Memory::GetAllocatorStackDepth() == numAllocators", s_file, "SwitchToNewState", 0x395);
    Unk_Allocator* pAllocInst = PopAllocator();
    RECON_ASSERT(pAllocInst == NULL || pAllocInst == (Unk_Allocator*)&allocInst,
                 "pAllocInst == &allocInst", s_file, "SwitchToNewState", 0x399);
}

// @func 0x00a7e0d0
// INFERRED: leave the current state (Exit, remember its record, destroy it).
void sub_0a7e0d0(Process* p)
{
    Unk_ProcessState* fsm = p->field_90;
    if (fsm == NULL || fsm->m_pCurrent == NULL)
        return;
    fsm->m_pCurrent->Exit();
    p->m_flags &= ~0x800u;
    Unk_ProcessStateObj* state = fsm->m_pCurrent;
    fsm->field_10 = state->m_pRecord;
    state->~Unk_ProcessStateObj();
    fsm->m_pCurrent = NULL;
    if (g_1769bb0.field_02)
        ((ProcessHeap*)g_1769bb0.field_1c0)->ScanForProcessDroppings();
}

// @func 0x00a7e140
// INFERRED: next handle record in pre-order inside root's subtree (+0x58 first
// child, +0x60 next sibling, +0x50 parent of the record's process).
Unk_ProcessHandleRec* sub_0a7e140(Unk_ProcessHandleRec* rec, Unk_ProcessHandleRec* root)
{
    Process* p = rec->m_pProcess;
    if (p->field_58 != NULL)
        return p->field_58;
    if (rec == root)
        return NULL;
    for (;;) {
        if (p->field_60 != NULL)
            return p->field_60;
        Unk_ProcessHandleRec* parent = p->field_50;
        if (parent == NULL || parent == root)
            return NULL;
        p = parent->m_pProcess;
    }
}

void sub_0a7e280(const char* file, int line, const char* func);

// @func 0x00a7e190
// INFERRED: script update of one process (slot +0x98) under its critical section.
// allocatorDepth: passed by every caller, unused here.
void sub_0a7e190(Process* p, U32 allocatorDepth)
{
    (void)allocatorDepth;
    const U64 job = (U64)GetActiveJobId();
    sub_0a765c0(&g_1769a10, p, "", 0, "");
    SetProcessContextForJobId(&g_1771580, job, p);
    g_17697a0[1] = g_17697a0[0];
    if (GetProcessDeltaTime() > 0.0f || !(p->m_flags & 0x20000))
        p->vf_98();
    sub_0a7e280("", 0, "");
}

// @func 0x00a7e220
// Enter p's critical section and make it the context process of this job.
void sub_0a7e220(Process* p, const char* file, int line, const char* func)
{
    const U64 job = (U64)GetActiveJobId();
    sub_0a765c0(&g_1769a10, p, file, line, func);
    SetProcessContextForJobId(&g_1771580, job, p);
}

// @func 0x00a7e280
// INFERRED: leave the context process's critical section and clear the context.
void sub_0a7e280(const char* file, int line, const char* func)
{
    const U64 job = (U64)GetActiveJobId();
    Process* cur = GetContextProcess();
    sub_0a76640(&g_1769a10, cur, file, line, func);
    SetProcessContextForJobId(&g_1771580, job, NULL);
}

// @func 0x00a7e3a0
// INFERRED: region-control update of one process (slot +0xa0).
void sub_0a7e3a0(Process* p)
{
    const U64 job = (U64)GetActiveJobId();
    sub_0a765c0(&g_1769a10, p, "", 0, "");
    SetProcessContextForJobId(&g_1771580, job, p);
    g_17697a0[1] = g_17697a0[0];
    if (GetProcessDeltaTime() > 0.0f || !(p->m_flags & 0x20000))
        p->vf_a0();
    sub_0a7e280("", 0, "");
}

// @func 0x00a7e430
// Debug flag letters: U/T (update; T when field_0b and 0x2000000), S, R.
void Process::vf_148(char* flagsOut)
{
    if (m_flags & 0x100000) {
        char c = 'U';
        if (g_1769bb0.field_0b)
            c = (m_flags & 0x2000000) ? 'T' : 'U';
        flagsOut[0] = c;
    }
    if (m_flags & 0x200000)
        flagsOut[1] = 'S';
    if (m_flags & 0x400000)
        flagsOut[2] = 'R';
}

// @func 0x00a7e480
// INFERRED: legend for the vf_148 letters.
const char* sub_0a7e480()
{
    return g_1167b88;
}

// Does the process need its update this frame.  INFERRED helper (inlined).
static inline bool Unk_NeedsUpdate(U32 f, const Unk_ProcessState* fsm)
{
    if (f & 0x100000)
        return true;
    if (fsm != NULL)
        return fsm->m_pCurrent == NULL || fsm->m_pPending != NULL;
    return !(f & 0x8000);
}

void sub_0a7e5d0(Process* p);

// @func 0x00a7e490
// Job body for the parallel list of ExecuteProcesses.
void AsyncProcExecuteUpdateJob(uint64_t arg)
{
    Process* p = (Process*)arg;
    sub_0a769c0(&g_1769a10, "", 0, "");
    U32 f = p->m_flags;
    if (Unk_NeedsUpdate(f, p->field_90)) {
        const U64 job = (U64)GetActiveJobId();
        sub_0a765c0(&g_1769a10, p, "", 0, "");
        SetProcessContextForJobId(&g_1771580, job, p);
        sub_0a7e5d0(p);
        sub_0a7e280("", 0, "");
        f = p->m_flags;
    }
    if (f & 0x200000)
        g_1769bb0.AddProcessForScriptUpdate(p);
    if (f & 0x400000) {
        RECON_ASSERT(g_1771768 <= 5, "g_currentBucket <= kProcessBucketAttach", s_file,
                     "AsyncProcExecuteUpdateJob", 0x465);
        g_1769bb0.AddProcessForRegionControlUpdate(p);
    }
    DisableCriticalSections(&g_1769a10, "", 0, "");
}

// @func 0x00a7e5d0
// INFERRED: per-frame update of one process: pending state switch, then the
// state's Update (or ProcessUpdate without a state machine).
void sub_0a7e5d0(Process* p)
{
    if (!(GetProcessDeltaTime() > 0.0f) && (p->m_flags & 0x20000))
        return;
    p->m_flags |= 0x20;
    const U64 job = (U64)GetActiveJobId();
    SetProcessContextForJobId(&g_17715e0, job, p);
    p->field_b8 = 0;
    p->vf_88();
    if (p->field_90 != NULL) {
        if (p->field_90->m_pPending != NULL) {
            sub_0a7e0d0(p);
            if (!(p->m_flags & 4))
                sub_0a7deb0(p);
        }
        if (!(p->m_flags & 4)) {
            Unk_ProcessStateObj* state = p->field_90->m_pCurrent;
            if (state != NULL) {
                state->Update();
                p->field_90->field_2c++;
            }
            p->m_flags |= 0x8000;
        }
    } else {
        p->ProcessUpdate();
        p->m_flags |= 0x8000;
    }
    SetProcessContextForJobId(&g_17715e0, job, g_1769bb0.field_1b8);
    p->m_flags &= ~0x20u;
    __builtin_ia32_lfence();
    p->field_46 = (U8)((p->m_flags >> 15) & 1);
    __builtin_ia32_sfence();
}

// ---------------------------------------------------------------------------
// Snapshots and bucket execution
// ---------------------------------------------------------------------------

// Work data of RefreshSnapshotsForProcesses, 0x40 bytes ('pWorkData' [N]).
struct Unk_SnapshotWorkData
{
    U32          m_sentinel0;   // +0x00 0xfacebeef ('SentinalCheck' [N])
    U32          pad_04;
    Process**    m_ppProcesses; // +0x08
    I64          m_count;       // +0x10
    U64          pad_18;
    volatile I64 m_next;        // +0x20 index taken (downwards) by the jobs
    U64          pad_28;
    U32          m_sentinel1;   // +0x30 0xfacebeef
    U32          pad_34;
    U64          pad_38;

    bool SentinalCheck() const { return m_sentinel0 == 0xfacebeef && m_sentinel1 == 0xfacebeef; }
};

// @func 0x00a7e720
void ProcessUpdateSnapshotJob(uint64_t arg)
{
    Unk_SnapshotWorkData* wd = (Unk_SnapshotWorkData*)arg;
    ScopedTempAllocator temp("", 0, "");
    Process* const* ppProcesses = wd->m_ppProcesses;
    I64 i;
    while ((i = __sync_fetch_and_add(&wd->m_next, (I64)-1)) >= 0) {
        Process* pProcess = ppProcesses[i];
        ProcessSnapshot* pSnapshot = (ProcessSnapshot*)pProcess->field_80;
        RECON_ASSERT(pSnapshot != NULL, "pSnapshot", s_file, "UpdateSnapshotJob", 0x48e);
        RECON_ASSERT(pProcess->field_48 == -1, "pProcess->m_snapshotRefreshJobId == -1", s_file,
                     "UpdateSnapshotJob", 0x490);
        pProcess->field_48 = GetActiveJobId();
        __builtin_ia32_lfence();
        pProcess->field_44 = 0;
        __builtin_ia32_sfence();
        pProcess->RefreshSnapshot(pSnapshot);
        RECON_ASSERTF(pProcess->field_44, "pProcess->m_reachedRefresh", s_file, "UpdateSnapshotJob", 0x49c,
                      "Process '%s' (%s) Did not properly call it's parent class' RefreshSnapshot!\n",
                      pProcess->vf_30(), pProcess->field_28);
        RECON_ASSERT(pProcess->field_48 != -1, "pProcess->m_snapshotRefreshJobId != -1", s_file,
                     "UpdateSnapshotJob", 0x49e);
        pProcess->field_48 = -1;
    }
}

// @func 0x00a7e8f0
// Refresh the snapshots of the processes in both lists that need it, as jobs.
void RefreshSnapshotsForProcesses(U32 bucket, Process** list2, U32 count2, Process** list, U32 count)
{
    (void)bucket;
    ScopedTempAllocator temp("", 0, "");
    Process** procs = new Process*[(U32)(count2 + count)];
    const U32 dist = g_1769bb0.field_14;
    I64 n = 0;
    for (U32 i = 0; i < count2; ++i) {
        __builtin_prefetch(list2[dist + i]);
        Process* p = list2[i];
        if (p != NULL && (p->m_flags & 5) == 1 && p->field_80 != NULL && p->field_46)
            procs[n++] = p;
    }
    for (U32 i = 0; i < count; ++i) {
        __builtin_prefetch(list[dist + i]);
        Process* p = list[i];
        if (p != NULL && (p->m_flags & 5) == 1 && p->field_80 != NULL && p->field_46)
            procs[n++] = p;
    }
    if (n <= 0)
        return;
    Unk_SnapshotWorkData* pWorkData = new Unk_SnapshotWorkData;
    pWorkData->m_sentinel0 = 0xfacebeef;
    pWorkData->m_sentinel1 = 0xfacebeef;
    pWorkData->m_ppProcesses = procs;
    pWorkData->m_count = n;
    __sync_lock_test_and_set(&pWorkData->m_next, n - 1);
    Unk_JobDesc descs[4];
    for (int k = 0; k < 4; ++k) {
        memset(&descs[k], 0, sizeof(descs[k]));
        descs[k].field_00 = ProcessUpdateSnapshotJob;
        descs[k].field_08 = (uint64_t)pWorkData;
    }
    const U32 numJobs = n < 4 ? (U32)n : 4;
    Unk_JobHandle* handle = NULL;
    sub_0c6ad30(descs, numJobs, &handle, "", 0, "", 3, 0x3f);
    sub_0c6b090(handle, 0, 0);
    RECON_ASSERT(pWorkData->SentinalCheck(), "pWorkData->SentinalCheck()", s_file,
                 "RefreshSnapshotsForProcesses", 0x4f8);
}

// @func 0x00a7eb90
// Run one update bucket: list2 (parallel processes) as jobs, list serially.
void ExecuteProcesses(U32 bucket, Process** list2, U32 count2, Process** list, U32 count)
{
    g_1771768 = bucket;
    RefreshSnapshotsForProcesses(bucket, list2, count2, list, count);
    Unk_AllocContext ctx = { 0 };
    PushAllocator(&ctx, "", 0, "");
    const U32 dist = g_1769bb0.field_14;
    GetAllocatorStackDepth();
    sub_0a769c0(&g_1769a10, "", 0, "");
    Unk_JobHandle* handle = NULL;
    if (count2 != 0) {
        const Unk_AllocContext descCtx = { 0xb };
        Unk_JobDesc* descs = (Unk_JobDesc*)sub_0c812c0((U64)count2 * sizeof(Unk_JobDesc), &descCtx, 0x40);
        U64 numDescs = 0;
        for (U32 i = 0; i < count2; ++i) {
            __builtin_prefetch(list2[dist + i]);
            Process* p = list2[i];
            if (p == NULL || (p->m_flags & 5) != 1)
                continue;
            U32 f = p->m_flags;
            if ((f & 0x4000) && (f & 0x8000)) {
                f &= ~0x4000u;
                p->m_flags = f;
            }
            if (Unk_NeedsUpdate(f, p->field_90) || (f & 0x200000)) {
                Unk_JobDesc* d = &descs[numDescs++];
                d->field_00 = AsyncProcExecuteUpdateJob;
                d->field_08 = (uint64_t)p;
                memset(d->field_10, 0, sizeof(d->field_10));
                d->field_38 = (d->field_38 & 0xf) | 0x10;
            }
        }
        Unk_SpawnerJobData data;
        data.field_00 = descs;
        data.field_08 = numDescs;
        data.m_jobsPerBatch = 8;
        if (bucket == 7) {
            Unk_JobDesc d;
            memset(&d, 0, sizeof(d));
            d.field_00 = SpawnerJob;
            d.field_08 = (uint64_t)&data;
            sub_0c6ad30(&d, 1, &handle, "", 0, "", 3, 0x3f);
        } else {
            sub_0c6af50(SpawnerJob, &data, 0, "", 0, "");
        }
    }
    DisableCriticalSections(&g_1769a10, "", 0, "");

    for (U32 i = 0; i < count; ++i) {
        __builtin_prefetch(list[dist + i]);
        Process* p = list[i];
        g_1771760 = p;
        if (p == NULL || (p->m_flags & 5) != 1)
            continue;
        U32 f = p->m_flags;
        if ((f & 0x4000) && (f & 0x8000)) {
            f &= ~0x4000u;
            p->m_flags = f;
        }
        if (Unk_NeedsUpdate(f, p->field_90)) {
            const U64 job = (U64)GetActiveJobId();
            sub_0a765c0(&g_1769a10, p, "", 0, "");
            SetProcessContextForJobId(&g_1771580, job, p);
            g_17697a0[1] = g_17697a0[0];
            sub_0a7e5d0(p);
            f = p->m_flags;
        }
        if (f & 0x200000)
            g_1769bb0.AddProcessForScriptUpdate(p);
        if (f & 0x400000) {
            RECON_ASSERT(bucket <= 5, "bucket <= ProcessBucket::kProcessBucketAttach", s_file,
                         "ExecuteProcesses", 0x577);
            g_1769bb0.AddProcessForRegionControlUpdate(p);
        }
    }
    if (handle != NULL) {
        sub_0c6b090(handle, 0, 0);
        handle = NULL;
        sub_0a5ccc0();
    }
    sub_0a7e280("", 0, "");
    PopAllocator();
    RefreshSnapshotsForProcesses(bucket, list2, count2, list, count);
}

// @func 0x00a7f140
void Process::vf_88()
{
}

// @func 0x00a7f150
void Process::ProcessUpdate()
{
}

// @func 0x00a7f160
void Process::vf_98()
{
}

// @func 0x00a7f170
void Process::vf_a0()
{
}

// ---------------------------------------------------------------------------
// State queries
// ---------------------------------------------------------------------------

// @func 0x00a7f180
bool sub_0a7f180(const Process* p, StringId32 stateId)
{
    const Unk_ProcessState* fsm = p->field_90;
    return fsm != NULL && fsm->m_pCurrent != NULL && fsm->m_pCurrent->m_pRecord->m_stateId == stateId;
}

// @func 0x00a7f1b0
bool sub_0a7f1b0(const Process* p, StringId32 stateId)
{
    const Unk_ProcessState* fsm = p->field_90;
    return fsm != NULL && fsm->field_10 != NULL && fsm->field_10->m_stateId == stateId;
}

// @func 0x00a7f1e0
bool sub_0a7f1e0(const Process* p, StringId32 stateId)
{
    const Unk_ProcessState* fsm = p->field_90;
    return fsm != NULL && fsm->m_pPending != NULL && fsm->m_pPending->m_stateId == stateId;
}

// @func 0x00a7f210
const char* sub_0a7f210(const Process* p)
{
    const Unk_ProcessState* fsm = p->field_90;
    if (fsm != NULL && fsm->m_pCurrent != NULL)
        return fsm->m_pCurrent->m_pRecord->m_stateName;
    return "<no state>";
}

// @func 0x00a7f240
U32 sub_0a7f240(const Process* p)
{
    const Unk_ProcessState* fsm = p->field_90;
    return fsm != NULL && fsm->m_pCurrent != NULL ? fsm->m_pCurrent->m_pRecord->m_stateId : 0;
}

// @func 0x00a7f260
const char* sub_0a7f260(const Process* p)
{
    const Unk_ProcessState* fsm = p->field_90;
    return fsm != NULL && fsm->field_10 != NULL ? fsm->field_10->m_stateName : NULL;
}

// @func 0x00a7f280
U32 sub_0a7f280(const Process* p)
{
    const Unk_ProcessState* fsm = p->field_90;
    return fsm != NULL && fsm->field_10 != NULL ? fsm->field_10->m_stateId : 0;
}

// @func 0x00a7f2a0
const char* sub_0a7f2a0(const Process* p)
{
    const Unk_ProcessState* fsm = p->field_90;
    return fsm != NULL && fsm->m_pPending != NULL ? fsm->m_pPending->m_stateName : NULL;
}

// @func 0x00a7f2c0
U32 sub_0a7f2c0(const Process* p)
{
    const Unk_ProcessState* fsm = p->field_90;
    return fsm != NULL && fsm->m_pPending != NULL ? fsm->m_pPending->m_stateId : 0;
}

// @func 0x00a7f2e0
void Process::vf_130(char* buf, int size)
{
    if (buf != NULL && size > 0)
        buf[0] = 0;
}

// @func 0x00a7f2f0
// INFERRED: mark the process as failed (flags 0x80002, id cleared) with a message.
void sub_0a7f2f0(Process* p, const char* fmt, ...)
{
    if (p->m_flags & 2)
        return;
    char buf[0x100];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    p->vf_150();
    p->field_8c = 0;
    p->m_flags |= 0x80002;
    p->vf_168(buf);
}

// @func 0x00a7f3f0
void sub_0a7f3f0(Process* p, void* pLevel)
{
    if (pLevel != NULL) {
        sub_079dde0(pLevel, p);
    } else if (p->m_pLevel != NULL) {
        sub_079df80(p->m_pLevel, p);
    }
}

// @func 0x00a7f420
// INFERRED: empty.
void sub_0a7f420()
{
}

// @func 0x00a7f430
// INFERRED: restore a process's saved data: find it by user id, hand it a bit
// stream over the save buffer (slot +0x120).
void sub_0a7f430(void* pSaveBuf, StringId32 userId)
{
    U32 size;
    sub_0808f40(pSaveBuf, &size, 4);
    Process* p = sub_0a7a3d0(&g_1769bb0, userId);
    if (p != NULL) {
        Unk_BitStream bs;
        bs.sub_0bfe1d0(*(void**)((U8*)pSaveBuf + 0x18), size);
        p->vf_120(&bs);
    }
    sub_0808800(pSaveBuf, size);
}

// @func 0x00a7f4a0
// ValidateInternalPointer [N]: the state buffer must lie inside the process's
// own block when it lies inside the process heap.
void Process::vf_b8()
{
    Unk_ProcessState* fsm = field_90;
    if (fsm == NULL)
        return;
    const U8* ptr = (const U8*)fsm->field_20;
    const U8* pHeap = (const U8*)field_70;
    const U8* lowerBound = (const U8*)m_pHandle->m_pProcess;
    const U8* upperBound = m_pHandle->field_20 + lowerBound;
    RECON_ASSERT(pHeap != NULL, "pHeap", s_file, "ValidateInternalPointer", 0x290);
    if (ptr != NULL && *(const U8* const*)(pHeap + 0xa0) <= ptr && *(const U8* const*)(pHeap + 0xa8) > ptr)
        RECON_ASSERT(ptr >= lowerBound && ptr < upperBound, "ptr >= lowerBound && ptr < upperBound", s_file,
                     "ValidateInternalPointer", 0x297);
}

// @func 0x00a7f570
bool Process::vf_e8(U32 kind)
{
    switch (kind) {
    case 7:
        return true;
    case 6:
        if (!(m_flags & 0x1000000))
            return true;
        break;
    default:
        if (!(m_flags & 0x40000))
            return true;
        break;
    }
    return (m_flags >> 1) & 1;
}

// ---------------------------------------------------------------------------
// Kill / dead list / destroy
// ---------------------------------------------------------------------------

// @func 0x00a7f5a0
void sub_0a7f5a0(Process* p)
{
    KillTree(p);
}

// @func 0x00a7f5b0
void sub_0a7f5b0(Process* p)
{
    if (p != NULL)
        KillTree(p);
}

// Handle resolution with the access hooks, using the critical-section variant
// of RecordProcessAccess.  INFERRED helper (inlined).
static inline Process* Unk_ResolveForKill(Unk_ProcessHandleRec* rec, U32 id)
{
    if (rec == NULL || id == 0)
        return NULL;
    Process* p = rec->m_pProcess;
    if (p == NULL || p->field_8c != id)
        return NULL;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        sub_0a766f0(&g_1769a10, sub_0a7d230(), p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return p;
}

// @func 0x00a7f5c0
// INFERRED: kill the process behind a handle {record, id}.
void sub_0a7f5c0(Unk_ProcessHandleRec* rec, U32 id)
{
    Process* p = Unk_ResolveForKill(rec, id);
    if (p != NULL)
        KillTree(p);
}

// @func 0x00a7f650
// Kill p and its subtree: OnKillProcess (slot +0x158), OnProcessKilled, then the
// dead list.
void KillTree(Process* pRoot)
{
    RECON_ASSERT(g_1769bb0.field_28, "g_processMgr.IsKillProcessAllowed()", s_file, "KillTree", 0x70f);
    Unk_ProcessHandleRec* root = pRoot->m_pHandle;
    if (root == NULL)
        return;
    Unk_ProcessHandleRec* rec = root;
    do {
        Process* pProcess = rec->m_pProcess;
        if ((pProcess->m_flags & 5) == 1) {
            if ((*(U8* const*)&g_1524a70)[0x2e7f] && g_17699f0) {
                StringIdSelection* sel = sub_0a73e90();
                bool selected = false;
                Unk_ProcessHandleRec* own = pProcess->m_pHandle;
                if (own != NULL && pProcess->field_8c != 0) {
                    Process* q = own->m_pProcess;
                    if (q != NULL && q->field_8c == pProcess->field_8c && q->field_80 != NULL &&
                        sub_0a73a90((ProcessSnapshot*)q->field_80)) {
                        const void* cls = sub_0a73930();
                        ProcessSnapshot* snap = (ProcessSnapshot*)q->field_80;
                        if (snap != NULL && Unk_TypeRecordIsA(snap->m_pTypeRecord, cls) &&
                            sel->sub_0bead10(snap->field_20))
                            selected = true;
                    }
                }
                RECON_ASSERT(!selected,
                             "!g_assertWhenSelectedProcessKilled || !DebugSelection::Get().IsProcessSelected(pProcess)",
                             s_file, "KillTree", 0x71c);
            }
            if (!(pProcess->m_flags & 0x200)) {
                pProcess->m_flags |= 0x200;
                pProcess->vf_158();
                RECON_ASSERTF(pProcess->m_flags & 0x100, "pProcess->m_flags.m_reachedOnKill", s_file, "KillTree",
                              0x726, "Process '%s' @ 0x%p apparently didn't call its parent class' OnKillProcess()",
                              pProcess->m_name, pProcess);
                RECON_ASSERTF(pProcess->m_flags & 0x200, "pProcess->m_flags.m_enteredOnKill", s_file, "KillTree",
                              0x727, "Something is very wrong with process '%s' @ 0x%p just after OnKillProcess()",
                              pProcess->m_name, pProcess);
                g_1769bb0.OnProcessKilled(pProcess);
                RECON_ASSERTF(pProcess->m_flags & 0x200, "pProcess->m_flags.m_enteredOnKill", s_file, "KillTree",
                              0x72b,
                              "Something is very wrong with process '%s' @ 0x%p just after g_processMgr.OnProcessKilled()",
                              pProcess->m_name, pProcess);
                RECON_ASSERTF(pProcess->m_flags & 0x100, "pProcess->m_flags.m_reachedOnKill", s_file, "KillTree",
                              0x72c,
                              "Something is very wrong with process '%s' @ 0x%p just after g_processMgr.OnProcessKilled()",
                              pProcess->m_name, pProcess);
                if (!(pProcess->m_flags & 4)) {
                    pProcess->m_flags |= 0x80004;
                    pProcess->field_8c = 0;
                    pProcess->field_c0 = *(const U64*)sub_09b1f00();
                    Unk_SpinLockAcquire(&g_1771520.m_lock.m_word);
                    pProcess->field_98 = (U64)g_1771570;
                    g_1771570 = pProcess;
                    Unk_SpinLockRelease(&g_1771520.m_lock.m_word);
                }
            }
        }
        rec = sub_0a7e140(rec, root);
    } while (rec != NULL);
}

// @func 0x00a7fa90
// INFERRED: resolves a handle {record, id} with the access hooks and sets field_46,
// like sub_0a7f5c0 but without the KillTree call; reports whether it resolved.
bool sub_0a7fa90(Unk_ProcessHandleRec* rec, U32 id)
{
    return Unk_ResolveForKill(rec, id) != NULL;
}

// @func 0x00a7fb20
// INFERRED: alive (not failed, not killed).
bool sub_0a7fb20(const Process* p)
{
    return p != NULL && !(p->m_flags & 2) && !(p->m_flags & 4);
}

// @func 0x00a7fb40
// INFERRED: push onto the dead list.
void sub_0a7fb40(Process* p)
{
    Unk_SpinLockAcquire(&g_1771520.m_lock.m_word);
    p->field_98 = (U64)g_1771570;
    g_1771570 = p;
    Unk_SpinLockRelease(&g_1771520.m_lock.m_word);
}

// @func 0x00a7fbc0
// INFERRED: take the whole dead list.
bool sub_0a7fbc0(Process** ppOut)
{
    Unk_SpinLockAcquire(&g_1771520.m_lock.m_word);
    *ppOut = g_1771570;
    g_1771570 = NULL;
    bool any = *ppOut != NULL;
    Unk_SpinLockRelease(&g_1771520.m_lock.m_word);
    return any;
}

// @func 0x00a7fc50
// INFERRED: leave the current state of every killed process under root.
void sub_0a7fc50(Process* pRoot)
{
    Unk_ProcessHandleRec* root = pRoot->m_pHandle;
    if (root == NULL)
        return;
    Unk_ProcessHandleRec* rec = root;
    do {
        Process* p = rec->m_pProcess;
        if ((p->m_flags & 5) == 5 && p->field_90 != NULL && p->field_90->m_pCurrent != NULL) {
            const U64 job = (U64)GetActiveJobId();
            sub_0a765c0(&g_1769a10, p, "", 0, "");
            SetProcessContextForJobId(&g_1771580, job, p);
            g_17697a0[1] = g_17697a0[0];
            sub_0a7e0d0(p);
        }
        rec = sub_0a7e140(rec, root);
    } while (rec != NULL);
}

// @func 0x00a7fda0
// Run the destructor of a dead process with its own block as the allocator.
void DestroyProcess(Process* pProcess)
{
    RECON_ASSERTF(!(pProcess->m_flags & 0x10), "!pProcess->IsProcessSpawning()", s_file, "DestroyProcess", 0x775,
                  "%s process '%s' is being destroyed when it didn't finish spawning!", pProcess->field_28,
                  pProcess->vf_30());
    if (!sub_0bebb00((const Unk_TypeRecord*)pProcess->field_38, 0x5ee1555c) && (pProcess->m_flags & 0x20))
        RECON_ASSERT_FAIL("!pProcess->IsProcessUpdating()", s_file, "DestroyProcess", "", 0x77b);
    const Unk_AllocContext ctx = { 0x26 };
    sub_0c7d170(&ctx);
    AllocatorHeap allocInst(NULL);
    allocInst.sub_0c7ec20(pProcess, pProcess->field_88);
    allocInst.vf_48(pProcess->field_88, 1, "", 0, "");
    PushAllocator((Unk_Allocator*)&allocInst, "", 0, "");
    const U64 job = (U64)GetActiveJobId();
    sub_0a765c0(&g_1769a10, pProcess, "", 0, "");
    SetProcessContextForJobId(&g_1771580, job, pProcess);
    if (g_1769bb0.field_02 && (void*)pProcess->field_70 == g_1769bb0.field_1c0)
        ((ProcessHeap*)pProcess->field_70)->ScanForProcessDroppings();
    Unk_ProcessHandleRec* rec = pProcess->m_pHandle;
    pProcess->~Process();
    rec->field_24 = 1;
    pProcess->m_flags |= 8;
    *(void**)pProcess = NULL;
    if (g_1769bb0.field_02 && (void*)pProcess->field_70 == g_1769bb0.field_1c0)
        ((ProcessHeap*)pProcess->field_70)->ScanForProcessDroppings();
    sub_0a7e280("", 0, "");
    PopAllocator();
}

// @func 0x00a7ffa0
// INFERRED: destroy every dead process under p (children first).
void sub_0a7ffa0(Process* p)
{
    Unk_ProcessHandleRec* child = p->m_pHandle != NULL ? p->field_58 : NULL;
    while (child != NULL) {
        Process* c = child->m_pProcess;
        if (c == NULL)   // a record without a process ends the walk (0xa7ffcb)
            break;
        sub_0a7ffa0(c);
        child = c->m_pHandle != NULL ? c->field_60 : NULL;
    }
    if ((p->m_flags & 9) == 1)
        DestroyProcess(p);
}

// @func 0x00a80000
// INFERRED: free the process's block in its heap.
void sub_0a80000(Process* p)
{
    sub_09881a0((void*)p->field_70, p->m_pHandle);
}

// @func 0x00a80010
// INFERRED: unlink and free p and its subtree (children first).
void sub_0a80010(Process* p)
{
    while (Process* child = Unk_TreeLink(p, &Process::field_58))
        sub_0a80010(child);
    sub_0a6f140(p);
    if (p->m_flags & 1)
        sub_09881a0((void*)p->field_70, p->m_pHandle);
}

// @func 0x00a80070
// Move every process on the dead list under the dead tree, leave their states and
// destroy them; repeat until the list stays empty.
void CleanupDeadList()
{
    RECON_ASSERT(!g_177157a, "!g_cleanupDeadListInProgress", s_file, "CleanupDeadList", 0x7ec);
    g_177157a = 1;
    if (g_1769bb0.field_02)
        ((ProcessHeap*)g_1769bb0.field_1c0)->ScanForProcessDroppings();
    Process* pDeadTree = g_1769bb0.m_pDeadTree;
    Process* list;
    while (sub_0a7fbc0(&list)) {
        U32 moveProcessCount = 0;
        for (Process* p = list; p != NULL; p = (Process*)p->field_98) {
            p->ChangeParentProcess(pDeadTree);
            if (++moveProcessCount >= 0x2710) {
                RECON_ASSERT_FAIL("moveProcessCount < kWatchdogCounter", s_file, "CleanupDeadList", "", 0x80a);
                break;
            }
        }
        sub_0a7fc50(pDeadTree);
        sub_0a7ffa0(pDeadTree);
    }
    g_177157a = 0;
}

// @func 0x00a80210
Process* LookupProcessByPid(Process* pRoot, U32 pid)
{
    if (pid == 0) {
        RECON_ASSERT_FAIL("pid != 0", s_file, "LookupProcessByPid", "", 0x81c);
        return NULL;
    }
    for (Process* p = pRoot; p != NULL; p = sub_0a6f450(p, pRoot)) {
        Process* q = sub_0a6f4d0(p);
        if (q != NULL && q->field_8c == pid)
            return q;
    }
    return NULL;
}

// @func 0x00a802a0
// INFERRED: GoState - request a state change when vf_160 allows it.
bool sub_0a802a0(Process* p, const Unk_StateRecord* pState)
{
    if (p->field_90 == NULL || !p->vf_160(pState))
        return false;
    // Q14: the state block is read before the flag update, as in the original (keeps the 32-bit or).
    Unk_ProcessState* fsm = p->field_90;
    p->m_flags |= 0x1000;
    fsm->m_pPending = pState;
    return true;
}

// @func 0x00a802f0
// Set the user id, keeping the manager's id table in step.
void sub_0a802f0(Process* p, StringId32 userId)
{
    if (p->field_a8 == userId)
        return;
    if (p->m_flags & 0x80)
        g_1769bb0.OnProcessKilled(p);
    p->field_a8 = userId;
    if (p->m_flags & 0x80)
        g_1769bb0.OnProcessSpawned(p);
}

Unk_StateRecord g_17717a0;   // Process "Active", priority 6
Unk_StateRecord g_17717c0;   // Process "Die", priority 0

// @func 0x00a80350
Unk_ProcessStateObj* Process::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00a80380
void Process::vf_58()
{
    sub_0a802a0(this, &g_17717a0);
}

// @func 0x00a803d0
Unk_ProcessStateObj* Process::Die::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Die* s = new Die;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00a80400
void Process::vf_50()
{
    sub_0a802a0(this, &g_17717c0);
}

// ---------------------------------------------------------------------------
// Access checks
// ---------------------------------------------------------------------------

// @func 0x00a80450
void CheckProcessAccessConflict(Process* pProcess)
{
    Process* cur = sub_0a7d230();
    if (cur == NULL || cur == pProcess)
        return;
    if (sub_0a7a0e0(&g_1769bb0, pProcess) != sub_0a7a0e0(&g_1769bb0, cur))
        return;
    if (!(cur->m_flags & 0x2000000) && !(pProcess->m_flags & 0x2000000))
        return;
    RECON_ASSERTF(!g_177157b, "!Process::s_assertParallelUpdateAccessTrap", s_file, "CheckProcessAccessConflict",
                  0x87c, "Process %s trying to access process %s while both are updating.", cur->vf_30(),
                  pProcess->vf_30());
    if (g_177157c) {
        sub_0c84610(6);
        sub_0c84a70("Process %s trying to access process %s while both are updating.\n", cur->vf_30(),
                    pProcess->vf_30());
    }
}

// @func 0x00a805a0
void RecordProcessAccess(Process* pProcess, const char* file, int line, const char* func)
{
    sub_0a766f0(&g_1769a10, sub_0a7d230(), pProcess, file, line, func);
}

// @func 0x00a805e0
// INFERRED: may the updating process convert its section to a write lock.
bool sub_0a805e0()
{
    return sub_0a76580(&g_1769a10, sub_0a7d230());
}

// @func 0x00a807a0 sym=_ZN7Process6ActiveD2Ev
Process::Active::~Active()
{
}
// @func 0x00a807b0 sym=_ZN7Process6ActiveD0Ev

// @func 0x00a807c0 sym=_ZN7Process3DieD2Ev
Process::Die::~Die()
{
}
// @func 0x00a807d0 sym=_ZN7Process3DieD0Ev

// @func 0x00a807e0
void Process::Die::Enter()
{
    KillTree(m_pOwner);
}

// ---------------------------------------------------------------------------
// Registrations (static initialiser 0xa807f0, in this order)
// ---------------------------------------------------------------------------
struct Unk_ProcessTypeInit
{
    Unk_ProcessTypeInit(Unk_TypeRecord* rec, const char* name, Unk_TypeCreateFn fn)
    {
        const U32 id = StringToStringId(name, true);
        U32 parent;
        sub_09c9810(&parent, 0);
        sub_0beb8e0(rec, (void*)name, id, fn, 0x10000, parent);
        __cxa_atexit((void (*)(void*))sub_0bebaa0, rec, g_1520448);
    }
};
// Type records are 0x90 bytes (0x1771640 .. 0x17716d0) [V from the addresses].
U8 g_1771640[0x90] __attribute__((aligned(16)));   // "Process"
U8 g_17716d0[0x90] __attribute__((aligned(16)));   // "ProcessTreeNode"
static Unk_ProcessTypeInit s_processType((Unk_TypeRecord*)g_1771640, "Process", Process_TypeFactory);
static Unk_ProcessTypeInit s_treeNodeType((Unk_TypeRecord*)g_17716d0, "ProcessTreeNode",
                                          ProcessTreeNode_TypeFactory);

struct Unk_ProcessCounterInit
{
    Unk_ProcessCounterInit() { __sync_lock_test_and_set(&g_1771560, 1u); }
};
static Unk_ProcessCounterInit s_counterInit;

struct Unk_ProcessJobNameInit
{
    Unk_ProcessJobNameInit(Unk_JobNameRecord* rec, const char* name, void (*fn)(uint64_t))
    {
        sub_0002570(rec, name, fn);
    }
};
Unk_JobNameRecord g_1771770;
Unk_JobNameRecord g_1771788;
static Unk_ProcessJobNameInit s_asyncJobName(&g_1771770, "ProcessAsyncProcExecuteUpdateJob",
                                             AsyncProcExecuteUpdateJob);
static Unk_ProcessJobNameInit s_snapshotJobName(&g_1771788, "ProcessUpdateSnapshotJob", ProcessUpdateSnapshotJob);

struct Unk_ProcessStateInit
{
    Unk_ProcessStateInit(Unk_StateRecord* rec, const char* cls, const char* state, Unk_StateFactoryFn fn,
                         I32 priority)
    {
        sub_001b9a0(rec, cls, state, fn, StringToStringId(state, true), priority);
    }
};
static Unk_ProcessStateInit s_activeState(&g_17717a0, "Process", "Active", Process::Active::StateFactory, 6);
static Unk_ProcessStateInit s_dieState(&g_17717c0, "Process", "Die", Process::Die::StateFactory, 0);

// @func 0x00a807f0 sym=_GLOBAL__sub_I_process.cpp
// (compiler-generated from the definitions above)
