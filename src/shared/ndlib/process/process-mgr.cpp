// process-mgr.cpp
//
// TU 1218, 45 functions, 0x00a77d80 .. 0x00a7b460.
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/process-mgr.cpp'
//
// The process manager singleton g_processMgr (g_1769bb0, layout in unk/process.h,
// tag Unk_ProcessMgr).  It owns
//   * the process heap: m_pBuf (memory-map entry 0x58) managed by a relocatable
//     heap object at +0x1c0 (optional second heap at +0x1c8);
//   * twenty static tree-node processes built by Init: RootTree with the update
//     buckets below it, plus DeadTree, InactiveTree and IdleProcess;
//   * the user-id table (corelib hashtable, key Process+0xa8 -> {handle record,
//     unique id}) used by the lookups sub_0a7a3d0 / sub_0a7a540;
//   * per-frame script-update lists (sync, async, region control, 0x400 each);
//   * a recursive lock (+0x80 owner / +0x90 count) taken by nearly every entry.
// Per frame, sub_0a78470(bucket) flattens one bucket's subtree into the update
// list(s) and hands them to ExecuteProcesses (process.cpp), then cleans the dead
// list.  ExecuteProcessScriptUpdate runs the script lists (async ones as jobs).
//
// Names from strings: Init, AddProcessForRegionControlUpdate,
// AddProcessForScriptUpdate, ExecuteProcessScriptUpdate, OnProcessSpawned,
// SetPreRelocateCallback, ProcessAsyncScriptExecuteUpdateJob, member names in
// assert text.  Everything else is INFERRED and keeps its sub_ name.
//
// Reconstructed by recon-proc from the disassembly.
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/hashtable.h"
#include "unk/msg.h"
#include "../../corelib/job/job-system.h"
#include "../../corelib/memory/allocator-heap.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/process-mgr.cpp";

// @func 0x00a77d80 sym=_ZL11sub_0a77d80PcmPKcz
// @func 0x00a77e40 sym=_ZL11sub_0a77e40PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a77d80, sub_0a77e40)

// ---------------------------------------------------------------------------
// Callees in other TUs (declared here so unk/process.h stays small).
// ---------------------------------------------------------------------------
// process-tree.cpp (TU 1203)
void     sub_0a6f040(Process* parent, Process* child);   // add child
Process* sub_0a6f450(Process* p, Process* root);         // pre-order next inside root's subtree
Process* sub_0a6f4d0(Process* p);                        // p when (m_flags & 1), else NULL
// process.cpp (TU 1220)
Unk_ProcessHandleRec* sub_0a7e140(Unk_ProcessHandleRec* rec, Unk_ProcessHandleRec* root); // same walk on records
void     sub_0a7e190(Process* p, U32 allocatorDepth);   // script update of one process [I]
void     sub_0a7e3a0(Process* p);                       // region-control update of one process [I]
void     sub_0a7fc50(Process* p);
void     sub_0a7ffa0(Process* p);
void     sub_0a80010(Process* p);
void     CleanupDeadList();                             // 0xa80070 [curated]
Process* LookupProcessByPid(Process* root, U32 pid);    // 0xa80210 [curated]
void     ExecuteProcesses(U32 bucket, Process** list2, U32 count2, Process** list, U32 count); // 0xa7eb90 [curated]
void     sub_0a7caf0();
const char* sub_0a7e480();                              // debug-flag legend printed after the tree
extern U8 g_1771578;                                    // set while Init builds the tree nodes
// tu_1205.cpp (events)
void     sub_0a72690(Unk_EventQueue* queue, const char* name, const Unk_AllocContext* ctx, bool flag);
void     sub_0a726c0();                                 // flush g_176fdb0
// process heap (relocatable heap, 0x100-byte object; TU outside ndlib/process)
void     sub_0a75e30(void* pHeap);                      // constructor [I]
void     sub_09872e0(void* pHeap, void* mem, U32 size, U32 maxRecords, U32 a4, U32 a5);
I32      sub_0988840(void* pHeap);
// misc
void     sub_0a03100(void* p, U32 bucket, U32 a2);
extern U8 g_172ad80[];
bool     sub_0bebb00(const Unk_TypeRecord* rec, uint32_t id);   // type-factory.cpp: record is (derived from) id
void    *sub_0c810b0(size_t size, uint32_t align);              // same prototype as unk/ndlib-util.h
bool     sub_0761d60();
void*    sub_0761c10();
void*    sub_0762560(void* p, I32 a1);
Process* sub_0774bd0(void* p);

// Relocatable heap at ProcessMgr+0x1c0 / +0x1c8.  Name from the inlined
// '.\ndlib/memory/relocatable-heap.h' GetRecord assert; layout [V] for the
// members used here only.
struct Unk_RelocatableHeap;
struct Unk_RelocatableHeap_vtbl
{
    void (*slot_00)(Unk_RelocatableHeap* self);   // +0x00 called once per frame by sub_0a79ab0 [I]
};
struct Unk_RelocatableHeapRecord                  // 40 bytes
{
    U64   field_00;
    void* field_08;                               // +0x08 returned by sub_0a79ea0
    U8    pad_10[0x18];
};
struct Unk_RelocatableHeap
{
    const Unk_RelocatableHeap_vtbl* vtbl;         // +0x00
    void*                      m_pPreRelocateCallback; // +0x08 [I] set by SetPreRelocateCallback
    U8                         pad_10[0x80];
    Unk_RelocatableHeapRecord* m_pRecords;        // +0x90
    U32                        field_98;
    U32                        m_maxRecordCount;  // +0x9c [N 'iRec < m_maxRecordCount']
};
static_assert(offsetof(Unk_RelocatableHeap, m_maxRecordCount) == 0x9c, "heap");

// The id table is a corelib/containers/hashtable.h instantiation.
typedef Unk_HashTable<StringId32, Unk_ProcessHandle> Unk_ProcessIdHashTable;
static_assert(sizeof(Unk_ProcessIdHashTable) == sizeof(Unk_ProcessIdTable), "table");
static_assert(sizeof(Unk_ProcessIdHashTable::Node) == sizeof(Unk_ProcessIdNode), "node");
static inline Unk_ProcessIdHashTable* Unk_IdTable(Unk_ProcessIdTable* t)
{
    return (Unk_ProcessIdHashTable*)t;
}

// Message output slots used by the tree dump (C-style vtable in unk/msg.h).
typedef void (*Unk_MsgPutsFn)(Unk_MsgOutput* self, const char* text);       // +0x20
typedef void (*Unk_MsgPrintfFn)(Unk_MsgOutput* self, const char* fmt, ...); // +0x28
typedef void (*Unk_MsgIndentFn)(Unk_MsgOutput* self, int depth);            // +0x38 [I]

// ---------------------------------------------------------------------------
// Recursive manager lock, inlined into every locked entry.  INFERRED names.
// ---------------------------------------------------------------------------
static inline I64 Unk_ProcessMgrLockOwnerId()
{
    I64 id = GetActiveJobId();
    if (id < 0) {
        Unk_Thread t = GetCurrent();
        id = (I64)(uintptr_t)sub_0c823a0(&t) | 0x4000000000000000LL;
    }
    return id;
}

static inline void Unk_ProcessMgrLock(Unk_ProcessMgr* mgr)
{
    I64 id = Unk_ProcessMgrLockOwnerId();
    while (mgr->m_lockOwner != id && !__sync_bool_compare_and_swap(&mgr->m_lockOwner, (I64)0, id))
        ;
    ++mgr->m_lockCount;
    __builtin_ia32_lfence();
}

static inline void Unk_ProcessMgrUnlock(Unk_ProcessMgr* mgr)
{
    __builtin_ia32_sfence();
    I64 id = Unk_ProcessMgrLockOwnerId();
    if (mgr->m_lockOwner == id && --mgr->m_lockCount == 0)
        __sync_lock_test_and_set(&mgr->m_lockOwner, (I64)0);
}

// ---------------------------------------------------------------------------
// Globals defined by this TU.
// ---------------------------------------------------------------------------
Unk_ProcessMgr g_1769bb0;                       // g_processMgr [N]
namespace {   // internal: every reference in the image comes from this TU
extern Unk_ProcessMgrInitParams g_176fe60;      // defined (and constructed) at the end of the TU
}

// @func 0x00a77f60 sym=_ZN24Unk_ProcessMgrInitParamsC2Ev
// INFERRED: constructor of the settings block (also inlined for g_176fe60).
Unk_ProcessMgrInitParams::Unk_ProcessMgrInitParams()
{
    m_lookup = NULL;
    m_maxProcesses = 0x400;
}

// @func 0x00a77f70 sym=_ZN14Unk_ProcessMgrC2Ev
// Constructor (inlined into the static initialiser for g_1769bb0).  The id table
// constructor clears its buffer pointers, bucket count and initialized flag.
Unk_ProcessMgr::Unk_ProcessMgr()
{
    m_idTable.m_bucketCount = 0;
    m_idTable.m_initialized = false;
    m_idTable.m_buckets = NULL;
    m_idTable.m_pDeadList = NULL;
    __sync_lock_test_and_set(&m_lockOwner, (I64)0);
    m_lockCount = 0;
    field_00 = 0;
    field_01 = 0;
    field_05 = 0;
    field_10 = 0;
    m_pBuf = NULL;
    field_28 = 1;
    field_0a = 1;
    m_scriptProcessCount = 0;
    m_scriptProcessAsyncCount = 0;
    m_regionControlProcessCount = 0;
    field_61e8 = 0;
    field_61f8 = 0;
    field_07 = 1;
    field_14 = 1;
    field_0b = 1;
    field_0c = 0;
    field_06 = 1;
    field_0e = 0;
    field_0f = 0;
    field_04 = 0;
    m_scriptUpdateInProgress = 0;
    field_02 = 0;
    field_03 = 1;
    // +0xa0 .. +0x1cf: tree pointers, buckets, heaps (one zeroing run)
    memset(&field_a0, 0, offsetof(Unk_ProcessMgr, m_scriptProcesses) - offsetof(Unk_ProcessMgr, field_a0));
}

// @func 0x00a78070
// UNRESOLVED predicate: false while byte +3 or a script update is in progress.
bool sub_0a78070(Unk_ProcessMgr* mgr)
{
    if (mgr->field_03)
        return false;
    return !mgr->m_scriptUpdateInProgress;
}

// @func 0x00a78090
// Swap byte +3 (unlocked), return the old value.
bool sub_0a78090(Unk_ProcessMgr* mgr, bool value)
{
    bool old = mgr->field_03;
    mgr->field_03 = value;
    return old;
}

// @func 0x00a780a0
// Same as sub_0a78090 under the manager lock.
bool sub_0a780a0(Unk_ProcessMgr* mgr, bool value)
{
    Unk_ProcessMgrLock(mgr);
    bool old = mgr->field_03;
    mgr->field_03 = value;
    Unk_ProcessMgrUnlock(mgr);
    return old;
}

// @func 0x00a78180
void sub_0a78180(Unk_ProcessMgr* mgr, bool value)
{
    mgr->field_28 = value;
}

// @func 0x00a78190
void Unk_ProcessMgr::AddProcessForRegionControlUpdate(Process* pProcess)
{
    Unk_ProcessMgrLock(this);
    RECON_ASSERT(m_regionControlProcessCount < 0x400,
                 "m_regionControlProcessCount < kMaxScriptProcessesPerFrame", s_file,
                 "AddProcessForRegionControlUpdate", 0x89);
    if (m_regionControlProcessCount < 0x400)
        m_regionControlProcesses[m_regionControlProcessCount++] = pProcess;
    Unk_ProcessMgrUnlock(this);
}

// @func 0x00a782b0
// Processes with m_flags bit 0x800000 go to the async list.
void Unk_ProcessMgr::AddProcessForScriptUpdate(Process* pProcess)
{
    Unk_ProcessMgrLock(this);
    if (!(pProcess->m_flags & 0x800000)) {
        RECON_ASSERT(m_scriptProcessCount < 0x400, "m_scriptProcessCount < kMaxScriptProcessesPerFrame",
                     s_file, "AddProcessForScriptUpdate", 0x97);
        if (m_scriptProcessCount < 0x400)
            m_scriptProcesses[m_scriptProcessCount++] = pProcess;
    } else {
        RECON_ASSERT(m_scriptProcessAsyncCount < 0x400,
                     "m_scriptProcessAsyncCount < kMaxScriptProcessesPerFrame", s_file,
                     "AddProcessForScriptUpdate", 0x9f);
        if (m_scriptProcessAsyncCount < 0x400)
            m_scriptProcessesAsync[m_scriptProcessAsyncCount++] = pProcess;
    }
    Unk_ProcessMgrUnlock(this);
}

// @func 0x00a78440
void sub_0a78440(Unk_ProcessMgr* mgr)
{
}

// @func 0x00a78450
// Clear the three script-update lists.
void sub_0a78450(Unk_ProcessMgr* mgr)
{
    mgr->m_regionControlProcessCount = 0;
    mgr->m_scriptProcessCount = 0;
    mgr->m_scriptProcessAsyncCount = 0;
}

void sub_0a78620(Unk_ProcessMgr* mgr, Process* pTree);

// @func 0x00a78470
// Update one bucket (0..7): gather its subtree (when field_07), run it, then
// clean the dead list.
void sub_0a78470(Unk_ProcessMgr* mgr, U32 bucket)
{
    if (mgr->field_07) {
        Process* pTree = mgr->m_buckets[bucket];
        Unk_ProcessMgrLock(mgr);
        sub_0a78620(mgr, pTree);
        Unk_ProcessMgrUnlock(mgr);
    }
    ExecuteProcesses(bucket, mgr->field_61f0, mgr->field_61f8, mgr->field_61e0, mgr->field_61e8);
    Unk_ProcessMgrLock(mgr);
    CleanupDeadList();
    Unk_ProcessMgrUnlock(mgr);
    sub_0a03100(g_172ad80, bucket, 0);
}

// @func 0x00a78620
// Flatten a subtree (handle-record walk, at most g_176fe70 entries) into the
// update list(s); the last entry is duplicated one past the end of each list.
// The process name is hashed and the result dropped (debug leftover).
void sub_0a78620(Unk_ProcessMgr* mgr, Process* pTree)
{
    Unk_ProcessHandleRec* pRoot = pTree->m_pHandle;
    Process** listA = mgr->field_61e0;
    Process** listB = mgr->field_61f0;
    mgr->field_61e8 = 0;
    mgr->field_61f8 = 0;
    if (g_176fe60.m_maxProcesses != 0) {
        Unk_ProcessHandleRec* pRec = pRoot;
        U32 i = 0;
        while ((pRec = sub_0a7e140(pRec, pRoot)) != NULL) {
            Process* p = pRec->m_pProcess;
            StringToStringId(p->vf_30(), true);
            if (mgr->field_0b && (p->m_flags & 0x2000000))
                listB[mgr->field_61f8++] = p;
            else
                listA[mgr->field_61e8++] = p;
            if (++i >= g_176fe60.m_maxProcesses)
                break;
        }
    }
    if (mgr->field_61e8 != 0)
        listA[mgr->field_61e8] = listA[mgr->field_61e8 - 1];
    if (mgr->field_61f8 != 0)
        listB[mgr->field_61f8] = listB[mgr->field_61f8 - 1];
}

// @func 0x00a78750
// Region-control update of every queued process without m_flags bit 4.
void sub_0a78750(Unk_ProcessMgr* mgr)
{
    Unk_AllocContext ctx = { 0 };
    PushAllocator(&ctx, "", 0, "");
    GetAllocatorStackDepth();
    for (U32 i = 0; i < mgr->m_regionControlProcessCount; ++i) {
        Process* p = mgr->m_regionControlProcesses[i];
        if (p && !(p->m_flags & 4))
            sub_0a7e3a0(p);
    }
    PopAllocator();
}

// @func 0x00a787d0
// Job entry for one async script process.
void ProcessAsyncScriptExecuteUpdateJob(uint64_t arg)
{
    sub_0a7e190((Process*)arg, GetAllocatorStackDepth());
}

// @func 0x00a787f0
// Async script processes run as jobs (SpawnerJob, 8 per batch, prefetching
// field_14 entries ahead); the sync list runs inline.
void Unk_ProcessMgr::ExecuteProcessScriptUpdate()
{
    RECON_ASSERT(!m_scriptUpdateInProgress, "!m_scriptUpdateInProgress", s_file,
                 "ExecuteProcessScriptUpdate", 0x10b);
    m_scriptUpdateInProgress = 1;
    sub_0a726c0();
    Unk_AllocContext ctx = { 0 };
    PushAllocator(&ctx, "", 0, "");
    U32 depth = GetAllocatorStackDepth();
    if (m_scriptProcessAsyncCount != 0) {
        Unk_AllocContext jobCtx = { 0xb };
        Unk_JobDesc* descs = (Unk_JobDesc*)sub_0c812c0((U64)m_scriptProcessAsyncCount << 6, &jobCtx, 0x40);
        U32 n = 0;
        Unk_JobDesc* d = descs;
        for (; n < m_scriptProcessAsyncCount; ++d) {
            Process* p = m_scriptProcessesAsync[n];
            __builtin_prefetch(m_scriptProcessesAsync[field_14 + n]);
            ++n;
            d->field_00 = ProcessAsyncScriptExecuteUpdateJob;
            d->field_08 = (uint64_t)p;
            memset(d->field_10, 0, sizeof(d->field_10) + sizeof(d->field_38));
            d->field_38 = (d->field_38 & 0xf) | 0x10;   // INFERRED bitfield: bits 4+ = 1, low 4 bits kept
        }
        Unk_SpawnerJobData data;
        data.field_00 = descs;
        data.field_08 = (U64)(I64)(I32)n;
        data.m_jobsPerBatch = 8;
        sub_0c6af50(SpawnerJob, &data, 0, "", 0, "");
    }
    for (U32 i = 0; i < m_scriptProcessCount; ++i) {
        Process* p = m_scriptProcesses[i];
        if (p && !(p->m_flags & 4))
            sub_0a7e190(p, depth);
    }
    PopAllocator();
    m_scriptUpdateInProgress = 0;
}

void sub_0a79950(Unk_ProcessIdTable* table, I32 count, const char* file, U32 line, const char* func);

// @func 0x00a78980
// Build the process heap, the id table, the update lists and the static tree
// nodes.  4044 bytes; the node constructions are function-local statics.
I32 Unk_ProcessMgr::Init(const Unk_ProcessMgrInitParams* pParams)
{
    Unk_ProcessMgrLock(this);
    g_176fe60.m_maxProcesses = pParams->m_maxProcesses;
    g_176fe60.m_lookup = pParams->m_lookup;
    g_176fe60.m_lookupHandle = pParams->m_lookupHandle;
    {
        Unk_AllocContext ctx = { 0x3c };
        PushAllocator(&ctx, "", 0, "");
        PopAllocator();
    }
    sub_0a7caf0();
    sub_0a79950(&m_idTable, g_176fe60.m_maxProcesses, "", 0, "");
    field_61e0 = (Process**)sub_0c810b0((size_t)(g_176fe60.m_maxProcesses + 1) * 8, 4);
    field_61f0 = (Process**)sub_0c810b0((size_t)(g_176fe60.m_maxProcesses + 1) * 8, 4);
    {
        Unk_AllocContext ctx = { 5 };
        m_pBuf = sub_0c812c0(sub_0c7d010(0x58), &ctx, 0x4000);
    }
    {
        AllocatorHeap heap(NULL);
        heap.sub_0c7ec20(m_pBuf, sub_0c7d010(0x58));
        PushAllocator((Unk_Allocator*)&heap, "", 0, "");
        RECON_ASSERT(m_pBuf != 0,
                     "m_pBuf != 0 && (\"ProcessMgr::Init() failed to allocate process heap\")",
                     s_file, "Init", 0x172);

        void* pHeap = ::operator new(0x100);
        sub_0a75e30(pHeap);
        field_1c0 = pHeap;
        U8* pMem = heap.sub_0c7ebb0()->m_pTop;
        HeapArena* pArena = heap.sub_0c7ebb0();
        // inlined HeapArena::GetFreeSize ('.\corelib/memory/heaparena.h')
        RECON_ASSERT(pArena->field_08 >= pArena->m_pTop, "GetStackCurrent() >= GetHeapCurrent()",
                     ".\\corelib/memory/heaparena.h", "GetFreeSize", 0xbd);
        sub_09872e0(pHeap, pMem, (U32)(pArena->field_08 - pArena->m_pTop), g_176fe60.m_maxProcesses, 0,
                    0x64000);

        // Handle records: 0x28 bytes each in the image, guarded statics with no
        // construction code.  INFERRED stand-in type.
        struct Unk_StaticHandleRec : Unk_ProcessHandleRec
        {
            U8 pad_10[0x18];
            Unk_StaticHandleRec() {}
        };
#define ND_PROCESS_TREE_NODE(var, name)            \
    static Unk_StaticHandleRec var##Handle;        \
    static Process var(name, &var##Handle)

        g_1771578 = 1;
        ND_PROCESS_TREE_NODE(s_rootTree, "RootTree");
        ND_PROCESS_TREE_NODE(s_taskTree, "TaskTree");
        ND_PROCESS_TREE_NODE(s_mainDriverTree, "MainDriverTree");
        ND_PROCESS_TREE_NODE(s_platformTree, "PlatformTree");
        ND_PROCESS_TREE_NODE(s_defaultTree, "DefaultTree");
        ND_PROCESS_TREE_NODE(s_characterTree, "CharacterTree");
        ND_PROCESS_TREE_NODE(s_playerTree, "PlayerTree");
        ND_PROCESS_TREE_NODE(s_aiTree, "AiTree");
        ND_PROCESS_TREE_NODE(s_npcTree, "NpcTree");
        ND_PROCESS_TREE_NODE(s_meleeTree, "MeleeTree");
        ND_PROCESS_TREE_NODE(s_scriptTree, "ScriptTree");
        ND_PROCESS_TREE_NODE(s_attachTree, "AttachTree");
        ND_PROCESS_TREE_NODE(s_cameraTree, "CameraTree");
        ND_PROCESS_TREE_NODE(s_subAttachTree, "SubAttachTree");
        ND_PROCESS_TREE_NODE(s_effectTree, "EffectTree");
        ND_PROCESS_TREE_NODE(s_sfxTree, "SfxTree");
        ND_PROCESS_TREE_NODE(s_voxTree, "VoxTree");
        ND_PROCESS_TREE_NODE(s_deadTree, "DeadTree");
        ND_PROCESS_TREE_NODE(s_inactiveTree, "InactiveTree");
        ND_PROCESS_TREE_NODE(s_idleProcess, "IdleProcess");
#undef ND_PROCESS_TREE_NODE
        g_1771578 = 0;

        field_a0 = &s_rootTree;
        field_a8 = &s_taskTree;
        field_b0 = &s_mainDriverTree;
        field_b8 = &s_platformTree;
        field_c0 = &s_defaultTree;
        field_c8 = &s_characterTree;
        field_d0 = &s_playerTree;
        field_d8 = &s_aiTree;
        field_e0 = &s_npcTree;
        field_e8 = &s_meleeTree;
        field_f0 = &s_scriptTree;
        field_f8 = &s_attachTree;
        field_100 = &s_cameraTree;
        field_108 = &s_subAttachTree;
        field_110 = &s_effectTree;
        field_118 = &s_sfxTree;
        field_120 = &s_voxTree;
        m_pDeadTree = &s_deadTree;
        field_1b0 = &s_inactiveTree;
        field_1b8 = &s_idleProcess;

        s_idleProcess.m_flags &= ~0x20000u;
        field_1b8->field_b0 = &g_1524a70.field_18->field_90;
        sub_0a7e220(field_1b8, "", 0, "");

        m_buckets[0] = field_a8;
        m_buckets[1] = field_b0;
        m_buckets[2] = field_b8;
        m_buckets[3] = field_c0;
        m_buckets[4] = field_c8;
        m_buckets[5] = field_f8;
        m_buckets[6] = field_108;
        m_buckets[7] = field_110;

        sub_0a6f040(field_a0, field_110);    // Root      <- Effect
        sub_0a6f040(field_110, field_120);   // Effect    <- Vox
        sub_0a6f040(field_110, field_118);   // Effect    <- Sfx
        sub_0a6f040(field_a0, field_108);    // Root      <- SubAttach
        sub_0a6f040(field_a0, field_f8);     // Root      <- Attach
        sub_0a6f040(field_f8, field_100);    // Attach    <- Camera
        sub_0a6f040(field_a0, field_c8);     // Root      <- Character
        sub_0a6f040(field_c8, field_f0);     // Character <- Script
        sub_0a6f040(field_c8, field_e8);     // Character <- Melee
        sub_0a6f040(field_c8, field_e0);     // Character <- Npc
        sub_0a6f040(field_c8, field_d8);     // Character <- Ai
        sub_0a6f040(field_c8, field_d0);     // Character <- Player
        sub_0a6f040(field_a0, field_c0);     // Root      <- Default
        sub_0a6f040(field_a0, field_b8);     // Root      <- Platform
        sub_0a6f040(field_a0, field_b0);     // Root      <- MainDriver
        sub_0a6f040(field_a0, field_a8);     // Root      <- Task
        PopAllocator();
        field_61fc = 0;
    }
    Unk_ProcessMgrUnlock(this);
    return 0;
}

// @func 0x00a79950
// corelib hashtable Init (out-of-line instantiation for the id table).
void sub_0a79950(Unk_ProcessIdTable* table, I32 count, const char* file, U32 line, const char* func)
{
    Unk_IdTable(table)->Init(count, file, line, func);
}

// @func 0x00a79a80
// Does p point into the process heap memory?
bool sub_0a79a80(Unk_ProcessMgr* mgr, const void* p)
{
    U64 size = sub_0c7d010(0x58);
    const U8* pBuf = (const U8*)mgr->m_pBuf;
    return pBuf <= (const U8*)p && (const U8*)p < pBuf + size;
}

// @func 0x00a79ab0
// Per-frame heap service: slot 0 of both heaps, then track the second heap's
// low-water mark in field_61fc.
void sub_0a79ab0(Unk_ProcessMgr* mgr)
{
    Unk_ProcessMgrLock(mgr);
    Unk_RelocatableHeap* pHeap = (Unk_RelocatableHeap*)mgr->field_1c0;
    pHeap->vtbl->slot_00(pHeap);
    if (mgr->field_1c8) {
        Unk_RelocatableHeap* pHeap2 = (Unk_RelocatableHeap*)mgr->field_1c8;
        pHeap2->vtbl->slot_00(pHeap2);
        I32 v = 0x59 - sub_0988840(mgr->field_1c8);
        if (mgr->field_61fc >= v)
            v = mgr->field_61fc;
        mgr->field_61fc = v;
    }
    Unk_ProcessMgrUnlock(mgr);
}

void sub_0a79cd0(Unk_ProcessMgr* mgr);

// @func 0x00a79bb0
// Kill every process below the root (the root itself is skipped), then clean
// the dead list.
void sub_0a79bb0(Unk_ProcessMgr* mgr)
{
    Unk_ProcessMgrLock(mgr);
    mgr->field_28 = 1;
    if (mgr->field_a0) {
        Process* p = mgr->field_a0;
        while ((p = sub_0a6f450(p, NULL)) != NULL) {
            Process* q = sub_0a6f4d0(p);
            if (q) {
                sub_0a7f5b0(q);
                sub_0a7fc50(q);
            }
        }
        sub_0a79cd0(mgr);
    }
    Unk_ProcessMgrUnlock(mgr);
}

// @func 0x00a79cd0
void sub_0a79cd0(Unk_ProcessMgr* mgr)
{
    Unk_ProcessMgrLock(mgr);
    CleanupDeadList();
    Unk_ProcessMgrUnlock(mgr);
}

// @func 0x00a79d90
void sub_0a79d90(Unk_ProcessMgr* mgr)
{
    Unk_ProcessMgrLock(mgr);
    sub_0a79cd0(mgr);
    if (mgr->field_1b0) {
        sub_0a7ffa0(mgr->field_1b0);
        sub_0a80010(mgr->field_1b0);
    }
    if (mgr->field_a0) {
        sub_0a7ffa0(mgr->field_a0);
        sub_0a80010(mgr->field_a0);
    }
    Unk_ProcessMgrUnlock(mgr);
}

// @func 0x00a79e90
void sub_0a79e90(Unk_ProcessMgr* mgr)
{
}

// @func 0x00a79ea0
// Record i of the process heap (inlined RelocatableHeap::GetRecord), its +8.
void* sub_0a79ea0(Unk_ProcessMgr* mgr, U32 iRec)
{
    Unk_ProcessMgrLock(mgr);
    Unk_RelocatableHeap* pHeap = (Unk_RelocatableHeap*)mgr->field_1c0;
    RECON_ASSERT(iRec < pHeap->m_maxRecordCount, "iRec < m_maxRecordCount",
                 ".\\ndlib/memory/relocatable-heap.h", "GetRecord", 0x39);
    void* r = pHeap->m_pRecords[iRec].field_08;
    Unk_ProcessMgrUnlock(mgr);
    return r;
}

// @func 0x00a79fd0
// The ancestor of p that is a direct child of the root (p itself when p is the
// root); NULL when p is not below the root.
Process* sub_0a79fd0(Unk_ProcessMgr* mgr, Process* p)
{
    Unk_ProcessMgrLock(mgr);
    Process* r;
    if (mgr->field_a0 == p) {
        r = p;
    } else {
        r = NULL;
        do {
            if (sub_0a7dcc0(p) == mgr->field_a0) {
                r = p;
                break;
            }
            p = sub_0a7dcc0(p);
        } while (p);
    }
    Unk_ProcessMgrUnlock(mgr);
    return r;
}

// @func 0x00a7a0e0
// Update bucket of a process (index into m_buckets, 8 = none).
U32 sub_0a7a0e0(Unk_ProcessMgr* pMgr, Process* pProcess)
{
    Unk_ProcessMgrLock(pMgr);
    Process* top = sub_0a79fd0(pMgr, pProcess);
    U32 r;
    if (top == pMgr->field_b8)
        r = 2;
    else if (top == pMgr->field_c0)
        r = 3;
    else if (top == pMgr->field_c8)
        r = 4;
    else if (top == pMgr->field_f8)
        r = 5;
    else if (top == pMgr->field_108)
        r = 6;
    else if (top == pMgr->field_110)
        r = 7;
    else if (top == pMgr->field_b0)
        r = 1;
    else if (top == pMgr->field_a8)
        r = 0;
    else
        r = 8;
    Unk_ProcessMgrUnlock(pMgr);
    return r;
}

// @func 0x00a7a230
void sub_0a7a230(Unk_ProcessMgr* mgr)
{
    Unk_ProcessMgrLock(mgr);
    if (mgr->m_pDeadTree)
        sub_0a80010(mgr->m_pDeadTree);
    Unk_ProcessMgrUnlock(mgr);
}

// @func 0x00a7a300
Process* sub_0a7a300(Unk_ProcessMgr* mgr, U32 pid)
{
    Unk_ProcessMgrLock(mgr);
    Process* p = LookupProcessByPid(mgr->field_a0, pid);
    Unk_ProcessMgrUnlock(mgr);
    return p;
}

// SID("self"); 0xffdb4a90 is UNRESOLVED (maps to the context process).
static const StringId32 kSidSelf = 0xffb75566;
static const StringId32 kSidContext = 0xffdb4a90;

// @func 0x00a7a3d0
// Process by user id (unlocked): the installed hook first, the two special ids,
// then the id table (handle validated, access hooks run).
Process* sub_0a7a3d0(Unk_ProcessMgr* pMgr, StringId32 userId)
{
    if (userId == 0)
        return NULL;
    if (g_176fe60.m_lookup) {
        Process* p = g_176fe60.m_lookup(userId);
        if (p)
            return p;
    }
    if (userId == kSidContext)
        return GetContextProcess();
    if (userId == kSidSelf) {
        if (!sub_0761d60())
            return NULL;
        void* x = sub_0762560(sub_0761c10(), -1);
        if (!x)
            return NULL;
        return sub_0774bd0(x);
    }
    Unk_ProcessIdHashTable* t = Unk_IdTable(&pMgr->m_idTable);
    Unk_ProcessIdHashTable::Iter it = t->Find(userId);
    if (it.node == t->EndNode())
        return NULL;
    return Unk_ProcessFromHandle(it.node->value.m_pRec, it.node->value.m_id);
}

static inline bool Unk_HandleValid(const Unk_ProcessHandle& h)
{
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id;
}

// @func 0x00a7a540
// Handle by user id.  Faithful quirk: when the hook returned an invalid handle
// and the table has no entry (or 'self' is unavailable), that handle is
// returned unchanged.
Unk_ProcessHandle sub_0a7a540(Unk_ProcessMgr* mgr, StringId32 userId)
{
    Unk_ProcessHandle h;
    h.m_pRec = NULL;
    h.m_id = 0;
    if (userId == 0)
        return h;
    if (g_176fe60.m_lookupHandle) {
        h = g_176fe60.m_lookupHandle(userId);
        if (Unk_HandleValid(h))
            return h;
    }
    Process* p;
    if (userId == kSidContext) {
        p = GetContextProcess();
    } else if (userId == kSidSelf) {
        if (!sub_0761d60())
            return h;
        void* x = sub_0762560(sub_0761c10(), -1);
        if (!x)
            return h;
        p = sub_0774bd0(x);
    } else {
        Unk_ProcessIdHashTable* t = Unk_IdTable(&mgr->m_idTable);
        Unk_ProcessIdHashTable::Iter it = t->Find(userId);
        if (it.node == t->EndNode())
            return h;
        p = Unk_ProcessFromHandle(it.node->value.m_pRec, it.node->value.m_id);
    }
    h.m_pRec = NULL;
    h.m_id = 0;
    if (p) {
        h.m_pRec = p->m_pHandle;
        h.m_id = p->field_8c;
    }
    return h;
}

// @func 0x00a7a720
Process* sub_0a7a720(Unk_ProcessMgr* mgr, const char* name)
{
    return sub_0a7a3d0(mgr, StringToStringId(name, true));
}

// @func 0x00a7a750
// Call fn(p, data) for every real, non-dying ((m_flags & 5) == 1) process below
// pRoot until fn returns false.
void sub_0a7a750(Unk_ProcessMgr* pMgr, Process* pRoot, Unk_ProcessWalkFn fn, void* pData)
{
    Unk_ProcessMgrLock(pMgr);
    Process* p = pRoot;
    while ((p = sub_0a6f450(p, pRoot)) != NULL) {
        if ((p->m_flags & 5) == 1 && !fn(p, pData))
            break;
    }
    Unk_ProcessMgrUnlock(pMgr);
}

// @func 0x00a7a870
// Kill every process whose type is (derived from) typeId.  Unlocked.
void sub_0a7a870(Unk_ProcessMgr* mgr, U32 typeId)
{
    Process* next = mgr->field_a0;
    while (next) {
        Process* cur = next;
        next = sub_0a6f450(cur, NULL);
        Process* q = sub_0a6f4d0(cur);
        if (q && sub_0bebb00((const Unk_TypeRecord*)q->field_38, typeId))
            sub_0a7f5b0(q);
    }
}

// @func 0x00a7a8e0
// Debug dump of a subtree: the first `skip` nodes are omitted; each node sets the
// indent to its depth, tree nodes (not real processes) print their name; the
// flag legend follows.
void sub_0a7a8e0(Unk_ProcessMgr* mgr, Process* pRoot, Unk_MsgOutput* out, I32 skip)
{
    Unk_ProcessMgrLock(mgr);
    if (skip > 0)
        ((Unk_MsgPrintfFn)out->vtbl->slot_20[1])(out, " <...%d>\n", skip);
    if (pRoot) {
        Process* p = pRoot;
        I32 i = 0;
        do {
            if (i >= skip) {
                I32 depth = 0;
                for (Process* q = p; q != pRoot; q = sub_0a7dce0(q))
                    ++depth;
                ((Unk_MsgIndentFn)out->vtbl->slot_38)(out, depth);
                if (!sub_0a6f4d0(p))
                    ((Unk_MsgPrintfFn)out->vtbl->slot_20[1])(out, "%s\n", p->vf_30());
            }
            ++i;
            p = sub_0a6f450(p, pRoot);
        } while (p);
    }
    ((Unk_MsgPutsFn)out->vtbl->slot_20[0])(out, sub_0a7e480());
    Unk_ProcessMgrUnlock(mgr);
}

// @func 0x00a7aa90
// Collect up to max processes of a subtree (handle-record walk), optionally
// filtered; returns the count.
I32 sub_0a7aa90(Unk_ProcessMgr* mgr, Process* pTree, Process** out, I32 max, bool (*filter)(Process*))
{
    Unk_ProcessMgrLock(mgr);
    Unk_ProcessHandleRec* pRoot = pTree->m_pHandle;
    I64 n = 0;
    if (filter) {
        if (max > 0) {
            Unk_ProcessHandleRec* r = pRoot;
            while ((r = sub_0a7e140(r, pRoot)) != NULL) {
                Process* p = r->m_pProcess;
                if (filter(p)) {
                    out[n++] = p;
                    if (n >= (I64)max)
                        break;
                }
            }
        }
    } else if (max > 0) {
        Unk_ProcessHandleRec* r = pRoot;
        while ((r = sub_0a7e140(r, pRoot)) != NULL) {
            out[n++] = r->m_pProcess;
            if (n >= (I64)max)
                break;
        }
    }
    Unk_ProcessMgrUnlock(mgr);
    return (I32)n;
}

// @func 0x00a7ac00
void sub_0a7ac00(Unk_ProcessMgr* mgr)
{
}

Unk_ProcessIdHashTable::Iter sub_0a7b150(Unk_ProcessIdTable* table, StringId32 key, const Unk_ProcessHandle* value, I32 mode);

// @func 0x00a7ac10
// Register a new process under its user id.  When the table is full the tree is
// dumped to message channel 1 and an assert fires.  INFERRED: the original
// tests the Find result and calls Insert from two identical branches.
void Unk_ProcessMgr::OnProcessSpawned(Process* pProcess)
{
    Unk_ProcessMgrLock(this);
    StringId32 key = pProcess->field_a8;
    Unk_ProcessIdHashTable* t = Unk_IdTable(&m_idTable);
    Unk_ProcessIdHashTable::Iter it = t->Find(key);
    if (m_idTable.m_pDeadList == NULL) {
        Unk_MsgOutput* out = sub_0c845c0(1);
        if (out)
            sub_0a7a8e0(this, field_a0, out, 0);
        RECON_ASSERTF(false, "false", s_file, "OnProcessSpawned", 0x3da,
                      "We have more than %d Processes!", g_176fe60.m_maxProcesses);
    }
    if (it.node != t->EndNode()) {
        Unk_ProcessHandle h;
        h.m_pRec = pProcess ? pProcess->m_pHandle : NULL;
        h.m_id = pProcess ? pProcess->field_8c : 0;
        sub_0a7b150(&m_idTable, key, &h, 0);
    } else {
        Unk_ProcessHandle h;
        h.m_pRec = pProcess ? pProcess->m_pHandle : NULL;
        h.m_id = pProcess ? pProcess->field_8c : 0;
        sub_0a7b150(&m_idTable, key, &h, 0);
    }
    Unk_ProcessMgrUnlock(this);
}

// @func 0x00a7ae40
// Remove the table entry of p (same key, record pointing at p).  Name from the
// caller's assert text 'g_processMgr.OnProcessKilled()' (process.cpp).
void Unk_ProcessMgr::OnProcessKilled(Process* p)
{
    Unk_ProcessMgr* mgr = this;
    Unk_ProcessMgrLock(mgr);
    StringId32 key = p->field_a8;
    Unk_ProcessIdHashTable* t = Unk_IdTable(&mgr->m_idTable);
    Unk_ProcessIdHashTable::Iter it = t->Find(key);
    while (it.node != t->EndNode() && it.node->key == key) {
        Unk_ProcessHandleRec* rec = it.node->value.m_pRec;
        if (rec && rec->m_pProcess == p) {
            t->Erase(it);
            break;
        }
        Unk_ProcessIdHashTable::Advance(it);
    }
    Unk_ProcessMgrUnlock(mgr);
}

// @func 0x00a7aff0
// UNRESOLVED predicate: field_0a, a second heap, and byte +0x2e7e of the object
// at the first qword of g_1524a70.
bool sub_0a7aff0(Unk_ProcessMgr* mgr)
{
    if (!mgr->field_0a)
        return false;
    if (!mgr->field_1c8)
        return false;
    const U8* p = (const U8*)g_1524a70.field_00;
    return p[0x2e7e] != 0;
}

// @func 0x00a7b020
U32 sub_0a7b020(Unk_ProcessMgr* mgr)
{
    return g_176fe60.m_maxProcesses;
}

// @func 0x00a7b030
void Unk_ProcessMgr::SetPreRelocateCallback(void* pCallback)
{
    Unk_ProcessMgrLock(this);
    RECON_ASSERT(g_1769bb0.field_1c0 != NULL, "g_processMgr.GetHeap()", s_file, "SetPreRelocateCallback",
                 0x40e);
    ((Unk_RelocatableHeap*)field_1c0)->m_pPreRelocateCallback = pCallback;
    if (field_1c8)
        ((Unk_RelocatableHeap*)field_1c8)->m_pPreRelocateCallback = pCallback;
    Unk_ProcessMgrUnlock(this);
}

// @func 0x00a7b150
// corelib hashtable Insert (out-of-line instantiation for the id table).
Unk_ProcessIdHashTable::Iter sub_0a7b150(Unk_ProcessIdTable* table, StringId32 key, const Unk_ProcessHandle* value, I32 mode)
{
    return Unk_IdTable(table)->Insert(key, *value, mode);
}

// ---------------------------------------------------------------------------
// Remaining static objects of this TU, in the order the static initialiser
// constructs them.
// ---------------------------------------------------------------------------
// Event queues "script" (g_176fdb0, alloc context 0x3f) and "bucket" (g_176fe00,
// context 0x40).  g_176fdb0 is defined in src/unsorted/tu_1205.cpp in this tree.
// INFERRED stand-in for the queue constructor call (sub_0a72690).
Unk_EventQueue g_176fe00;
struct Unk_EventQueueInit
{
    Unk_EventQueueInit(Unk_EventQueue* q, const char* name, U32 context)
    {
        Unk_AllocContext ctx = { context };
        sub_0a72690(q, name, &ctx, false);
    }
};
static Unk_EventQueueInit s_scriptQueueInit(&g_176fdb0, "script", 0x3f);
static Unk_EventQueueInit s_bucketQueueInit(&g_176fe00, "bucket", 0x40);

namespace {
Unk_ProcessMgrInitParams g_176fe60;             // settings copied by Init
}

// Job-name registration for ProcessAsyncScriptExecuteUpdateJob.  INFERRED stand-in.
Unk_JobNameRecord g_1771508;
struct Unk_JobNameInit
{
    Unk_JobNameInit(Unk_JobNameRecord* rec, const char* name, void (*fn)(uint64_t))
    {
        sub_0002570(rec, name, fn);
    }
};
static Unk_JobNameInit s_asyncJobName(&g_1771508, "ProcessAsyncScriptExecuteUpdateJob",
                                      ProcessAsyncScriptExecuteUpdateJob);

// @func 0x00a7b2e0 sym=_GLOBAL__sub_I_process_mgr.cpp
// (compiler-generated from the definitions above)
