// ss-context.cpp
//
// TU 756, 31 functions, 0x00761540 .. 0x007634a3.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-context.cpp
//
// What it is: SsContext (unk/state-script.h), the execution context of the state
// scripts that run on one job: a stack of up to kMaxStackDepth frames, each
// {script instance, track group, track, event}.  BeginExec / EndExec push and pop
// frames around every lambda the state-script code runs; the $script functions read
// the current frame through the getters (index < 0 = current frame).
//
// The contexts are kept in a corelib hash table keyed by job id (g_163b120), with a
// reference count per job (CreateSsContextForJobId / DeleteSsContextForJobId).  A job
// without an entry gets the default context g_163ae10 (copied into the end node of
// the table, a quirk kept as compiled).
//
// Names: SsContext, m_contextStack, m_curStackIndex, kMaxStackDepth, m_contextHash,
// m_pGroupInst, m_pTrackInst and the function names CreateSsContextForJobId,
// DeleteSsContextForJobId, HasSsContextForJobId, BeginExec, EndExec,
// ScriptInstance, GroupInstance, TrackInstance, GetScriptInstance,
// GetGroupInstance, GetTrackInstance, GetEvent, GetScriptName, GetGroupName and
// GetTrackName come from the assert texts and __FUNCTION__ strings of this file.
// The getters GetScriptInstance / GetGroupInstance / GetTrackInstance keep their
// sub_ symbols here because other translation units already declare them so.
// Everything else is INFERRED.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/hashtable.h"
#include "unk/level.h"          // EntitySpawner (m_name), sub_07dbfd0
#include "unk/memory.h"         // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/msg.h"            // ScopedTempAllocator
#include "unk/process.h"
#include "unk/state-script.h"

I64   GetActiveJobId(void);            // 0xc68c90 (corelib/job/job-system.h)
void* operator new[](size_t size);     // 0xc81030

EntitySpawner* sub_07636e0(SsInstance* pInst);   // TU 757: m_pSpawner

static const char kSsContextFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-context.cpp";

// ---------------------------------------------------------------------------
// The context table (0x70 bytes): hash table job id -> SsContext, then a lock.
// Member name m_contextHash from the assert texts [N]; the type name is a
// placeholder.  Node size 0x320 (0x18 + sizeof(SsContext)) [V].
// ---------------------------------------------------------------------------
struct Unk_SsContextTable
{
    Unk_HashTable<U64, SsContext> m_contextHash;   // +0x00 [N]
    U64                           pad_48;
    Unk_SpinLock                  m_lock;          // +0x50 [V]

    // Constructor as inlined into the static initialiser 0x763450.
    Unk_SsContextTable()
    {
        m_contextHash.m_buckets = NULL;
        m_contextHash.m_pDeadList = NULL;
        m_contextHash.m_numBuckets = 0;
        m_contextHash.m_initialized = false;
        __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
        m_lock.field_10 = 0;
    }
};

typedef Unk_HashTable<U64, SsContext>::Iter Unk_SsContextIter;

// Default context, used while the table is not initialised.
SsContext g_163ae10;
// Contexts of the jobs.
Unk_SsContextTable g_163b120;

void sub_0761550(Unk_SsContextTable* pTable);
void CreateSsContextForJobId(Unk_SsContextTable* pTable, I64 jobId);
void DeleteSsContextForJobId(Unk_SsContextTable* pTable, I64 jobId);
SsContext* sub_0761c30(Unk_SsContextTable* pTable, I64 jobId);
bool HasSsContextForJobId(Unk_SsContextTable* pTable, I64 jobId);

// @func 0x00761540
// INFERRED: initialise the context table (called at startup).
void sub_0761540()
{
    sub_0761550(&g_163b120);
}

// @func 0x00761550
// INFERRED: table Init: unlock, then room for 0x20 jobs.
void sub_0761550(Unk_SsContextTable* pTable)
{
    __sync_lock_test_and_set(&pTable->m_lock.m_word, (int64_t)0);
    pTable->m_contextHash.Init(0x20, "", 0, "");
}

// @func 0x007618f0
// Create (or reference) the context of the active job.
void sub_07618f0()
{
    CreateSsContextForJobId(&g_163b120, GetActiveJobId());
}

// @func 0x00761910
void CreateSsContextForJobId(Unk_SsContextTable* pTable, I64 jobId)
{
    Unk_SpinLockAcquire(&pTable->m_lock.m_word);
    // Tests the dead list, so the text says IsFull [N].
    RECON_ASSERT(pTable->m_contextHash.m_pDeadList != NULL, "!m_contextHash.IsFull()", kSsContextFile,
                 "CreateSsContextForJobId", 0x5d);
    Unk_SsContextIter it = pTable->m_contextHash.Find((U64)jobId);
    if (it.node == pTable->m_contextHash.EndNode()) {
        SsContext fresh;
        it = pTable->m_contextHash.Insert((U64)jobId, fresh, 0);
    }
    ++it.node->value.m_refCount;
    Unk_SpinLockRelease(&pTable->m_lock.m_word);
}

// @func 0x00761a70
// Drop a reference to the context of the active job.
void sub_0761a70()
{
    DeleteSsContextForJobId(&g_163b120, GetActiveJobId());
}

// @func 0x00761a90
void DeleteSsContextForJobId(Unk_SsContextTable* pTable, I64 jobId)
{
    Unk_SpinLockAcquire(&pTable->m_lock.m_word);
    Unk_SsContextIter found = pTable->m_contextHash.Find((U64)jobId);
    RECON_ASSERT(found.node != pTable->m_contextHash.EndNode(), "found != m_contextHash.End()", kSsContextFile,
                 "DeleteSsContextForJobId", 0x71);
    if (found.node != pTable->m_contextHash.EndNode()) {
        if (--found.node->value.m_refCount < 1)
            pTable->m_contextHash.Erase(found);
    }
    Unk_SpinLockRelease(&pTable->m_lock.m_word);
}

// @func 0x00761c10
// Context of the active job.
SsContext* sub_0761c10()
{
    return sub_0761c30(&g_163b120, GetActiveJobId());
}

// @func 0x00761c30
// Context of a job.  Before the table is initialised every job shares the default
// context.  A job without an entry gets the end node's value, which is first reset
// to a copy of the default context (as compiled; all such jobs share that node).
SsContext* sub_0761c30(Unk_SsContextTable* pTable, I64 jobId)
{
    if (!pTable->m_contextHash.m_initialized)
        return &g_163ae10;
    Unk_SpinLockAcquire(&pTable->m_lock.m_word);
    Unk_HashTable<U64, SsContext>::Node* end = pTable->m_contextHash.EndNode();
    Unk_SsContextIter it = pTable->m_contextHash.Find((U64)jobId);
    SsContext* pCtx = &it.node->value;
    if (it.node == end)
        memcpy(pCtx, &g_163ae10, sizeof(SsContext));
    Unk_SpinLockRelease(&pTable->m_lock.m_word);
    return pCtx;
}

// @func 0x00761d40
// Same body as sub_0761c10.
SsContext* sub_0761d40()
{
    return sub_0761c30(&g_163b120, GetActiveJobId());
}

// @func 0x00761d60
bool sub_0761d60()
{
    return HasSsContextForJobId(&g_163b120, GetActiveJobId());
}

// @func 0x00761d80
bool HasSsContextForJobId(Unk_SsContextTable* pTable, I64 jobId)
{
    RECON_ASSERT(pTable->m_contextHash.m_initialized, "m_contextHash.IsInitialized()", kSsContextFile,
                 "HasSsContextForJobId", 0x3c);
    Unk_SpinLockAcquire(&pTable->m_lock.m_word);
    Unk_HashTable<U64, SsContext>::Node* end = pTable->m_contextHash.EndNode();
    Unk_SsContextIter it = pTable->m_contextHash.Find((U64)jobId);
    Unk_SpinLockRelease(&pTable->m_lock.m_word);
    return it.node != end;
}

// @func 0x00761e80
SsContext::SsContext()
{
    m_curStackIndex = -1;
    m_refCount = 0;
    memset(m_contextStack, 0, sizeof(m_contextStack));
}

// Print the call stack (output compiled out: only the chunking loop over 0x200-byte
// pieces is left).  Inlined into BeginExec and sub_0762080.
static inline void PrintCallStack(SsContext* pCtx)
{
    ScopedTempAllocator alloc("", 0, "");
    char* buf = (char*)operator new[](0x4000);   // never freed (temp allocator)
    sub_0762be0(pCtx, buf, 0x4000);
    buf[0x3fff] = 0;
    for (U32 left = (U32)strlen(buf); left != 0;) {
        U32 chunk = left < 0x200 ? left : 0x200;
        left -= chunk;
    }
}

// @func 0x00761ea0
void BeginExec(SsContext* pCtx, SsInstance* pInst, Unk_SsGroupInstance* pGroup, Unk_SsTrackInstance* pTrack,
               Process* pEventProcess, const Unk_Event* pEvent)
{
    RECON_ASSERT(pCtx->m_curStackIndex >= -1, "m_curStackIndex >= -1", kSsContextFile, "BeginExec", 0xb4);
    if (pCtx->m_curStackIndex >= SsContext::kMaxStackDepth - 1) {
        PrintCallStack(pCtx);
        RECON_ASSERT(pCtx->m_curStackIndex < SsContext::kMaxStackDepth - 1, "m_curStackIndex < kMaxStackDepth - 1",
                     kSsContextFile, "BeginExec", 0xb9);
    }
    ++pCtx->m_curStackIndex;
    if (pInst)
        pCtx->m_contextStack[pCtx->m_curStackIndex].m_pScriptInst = pInst;
    else
        pCtx->m_contextStack[pCtx->m_curStackIndex].m_pScriptInst = pGroup ? sub_0774510(pGroup) : NULL;
    pCtx->m_contextStack[pCtx->m_curStackIndex].m_pGroupInst = pGroup;
    pCtx->m_contextStack[pCtx->m_curStackIndex].m_pTrackInst = pTrack;
    Unk_SsContextFrame& frame = pCtx->m_contextStack[pCtx->m_curStackIndex];
    // Q14: Take the record reference before loading both words of the event handle.
    auto& recOut = frame.m_pEventProcRec;
    Unk_ProcessHandle handle{pEventProcess ? pEventProcess->m_pHandle : nullptr,
                             pEventProcess ? pEventProcess->field_8c : 0};
    recOut = handle.m_pRec;
    frame.m_eventProcPid = handle.m_id;
    pCtx->m_contextStack[pCtx->m_curStackIndex].m_pEvent = pEvent;
}

// @func 0x00762080
// INFERRED: dump the call stack (debug output compiled out).
void sub_0762080(SsContext* pCtx)
{
    PrintCallStack(pCtx);
}

// @func 0x00762110
void EndExec(SsContext* pCtx)
{
    RECON_ASSERT(pCtx->m_curStackIndex >= 0, "m_curStackIndex >= 0", kSsContextFile, "EndExec", 0xd1);
    RECON_ASSERT(pCtx->m_curStackIndex < SsContext::kMaxStackDepth, "m_curStackIndex < kMaxStackDepth",
                 kSsContextFile, "EndExec", 0xd2);
    pCtx->m_contextStack[pCtx->m_curStackIndex].m_pScriptInst = NULL;
    pCtx->m_contextStack[pCtx->m_curStackIndex].m_pGroupInst = NULL;
    pCtx->m_contextStack[pCtx->m_curStackIndex].m_pTrackInst = NULL;
    // Q14: Address the event process record and PID through one frame reference.
    Unk_SsContextFrame& frame = pCtx->m_contextStack[pCtx->m_curStackIndex];
    frame.m_pEventProcRec = NULL;
    frame.m_eventProcPid = 0;
    pCtx->m_contextStack[pCtx->m_curStackIndex].m_pEvent = NULL;
    --pCtx->m_curStackIndex;
}

// ---------------------------------------------------------------------------
// Frame getters.  `curStackIndex` = depth, or the current index when depth < 0.
// The strict ones (ScriptInstance, GroupInstance, TrackInstance) require a frame;
// the Get* ones return NULL when the stack is empty.
// ---------------------------------------------------------------------------

// @func 0x00762210
SsInstance* ScriptInstance(SsContext* pCtx, int depth)
{
    int curStackIndex = depth;
    if (curStackIndex < 0) {
        curStackIndex = pCtx->m_curStackIndex;
        RECON_ASSERT(curStackIndex >= 0, "curStackIndex >= 0", kSsContextFile, "ScriptInstance", 0xe2);
    }
    RECON_ASSERT(curStackIndex < SsContext::kMaxStackDepth, "curStackIndex < kMaxStackDepth", kSsContextFile,
                 "ScriptInstance", 0xe3);
    // Tests (and names) the group instance, not the script instance: as compiled.
    RECON_ASSERT(pCtx->m_contextStack[curStackIndex].m_pGroupInst, "m_contextStack[curStackIndex].m_pGroupInst",
                 kSsContextFile, "ScriptInstance", 0xe4);
    return pCtx->m_contextStack[curStackIndex].m_pScriptInst;
}

// @func 0x007622f0
Unk_SsGroupInstance* GroupInstance(SsContext* pCtx, int depth)
{
    int curStackIndex = depth;
    if (curStackIndex < 0) {
        curStackIndex = pCtx->m_curStackIndex;
        RECON_ASSERT(curStackIndex >= 0, "curStackIndex >= 0", kSsContextFile, "GroupInstance", 0xed);
    }
    RECON_ASSERT(curStackIndex < SsContext::kMaxStackDepth, "curStackIndex < kMaxStackDepth", kSsContextFile,
                 "GroupInstance", 0xee);
    RECON_ASSERT(pCtx->m_contextStack[curStackIndex].m_pGroupInst, "m_contextStack[curStackIndex].m_pGroupInst",
                 kSsContextFile, "GroupInstance", 0xef);
    return pCtx->m_contextStack[curStackIndex].m_pGroupInst;   // reloaded after the assert
}

// @func 0x007623d0
Unk_SsTrackInstance* TrackInstance(SsContext* pCtx, int depth)
{
    int curStackIndex = depth;
    if (curStackIndex < 0) {
        curStackIndex = pCtx->m_curStackIndex;
        RECON_ASSERT(curStackIndex >= 0, "curStackIndex >= 0", kSsContextFile, "TrackInstance", 0xf8);
    }
    RECON_ASSERT(curStackIndex < SsContext::kMaxStackDepth, "curStackIndex < kMaxStackDepth", kSsContextFile,
                 "TrackInstance", 0xf9);
    RECON_ASSERT(pCtx->m_contextStack[curStackIndex].m_pTrackInst, "m_contextStack[curStackIndex].m_pTrackInst",
                 kSsContextFile, "TrackInstance", 0xfa);
    return pCtx->m_contextStack[curStackIndex].m_pTrackInst;   // reloaded after the assert
}

// Bounds checks shared by the lenient getters (the assert lines differ per getter).
#define SS_CONTEXT_INDEX(pCtx, depth, func, line)                                                   \
    int curStackIndex = (depth);                                                                    \
    if (curStackIndex < 0) {                                                                        \
        curStackIndex = (pCtx)->m_curStackIndex;                                                    \
        RECON_ASSERT(curStackIndex >= -1, "curStackIndex >= -1", kSsContextFile, func, (line));     \
    }                                                                                               \
    RECON_ASSERT(curStackIndex < SsContext::kMaxStackDepth, "curStackIndex < kMaxStackDepth",       \
                 kSsContextFile, func, (line) + 1)

// @func 0x007624b0
// GetScriptInstance [N __FUNCTION__].
SsInstance* sub_07624b0(SsContext* pCtx, int depth)
{
    SS_CONTEXT_INDEX(pCtx, depth, "GetScriptInstance", 0x103);
    if (curStackIndex < 0)
        return NULL;
    return pCtx->m_contextStack[curStackIndex].m_pScriptInst;
}

// @func 0x00762560
// GetGroupInstance [N __FUNCTION__].
Unk_SsGroupInstance* sub_0762560(SsContext* pCtx, int depth)
{
    SS_CONTEXT_INDEX(pCtx, depth, "GetGroupInstance", 0x10d);
    if (curStackIndex < 0)
        return NULL;
    return pCtx->m_contextStack[curStackIndex].m_pGroupInst;
}

// @func 0x00762610
// GetTrackInstance [N __FUNCTION__].  Declared returning void* (unk/gamelib-script.h).
void* sub_0762610(SsContext* pCtx, int depth)
{
    SS_CONTEXT_INDEX(pCtx, depth, "GetTrackInstance", 0x117);
    if (curStackIndex < 0)
        return NULL;
    return pCtx->m_contextStack[curStackIndex].m_pTrackInst;
}

// @func 0x007626c0
// The event of a frame: the copy held by the event's PersistentEvent process while
// that process is alive, otherwise the pointer given to BeginExec.
Unk_Event* GetEvent(SsContext* pCtx, int depth)
{
    SS_CONTEXT_INDEX(pCtx, depth, "GetEvent", 0x121);
    if (curStackIndex < 0)
        return NULL;
    Unk_SsContextFrame& frame = pCtx->m_contextStack[curStackIndex];
    Process* p = Unk_ProcessFromHandle(frame.m_pEventProcRec, frame.m_eventProcPid);
    if (p)
        return &((PersistentEvent*)p)->m_event;
    return (Unk_Event*)frame.m_pEvent;
}

// @func 0x007627f0
// INFERRED: owner object of the frame's script (GetGroupInstance inlined).  The
// original calls sub_0774bd0 as a member of the group instance, which it ignores.
Process* sub_07627f0(SsContext* pCtx, int depth)
{
    Unk_SsGroupInstance* pGroup = sub_0762560(pCtx, depth);
    return pGroup ? sub_0774bd0() : NULL;
}

// @func 0x007628b0
// INFERRED: user id (+0xa8) of that owner, 0 without one.
StringId32 sub_07628b0(SsContext* pCtx, int depth)
{
    Unk_SsGroupInstance* pGroup = sub_0762560(pCtx, depth);
    if (pGroup) {
        Process* p = sub_0774bd0();
        if (p)
            return p->field_a8;
    }
    return 0;
}

// @func 0x00762990
// Script name: the id is fetched but the name text is compiled out ("").
const char* GetScriptName(SsContext* pCtx, int depth)
{
    SS_CONTEXT_INDEX(pCtx, depth, "GetScriptName", 0x13f);
    if (curStackIndex < 0)
        return NULL;
    SsInstance* pInst = pCtx->m_contextStack[curStackIndex].m_pScriptInst;
    if (!pInst)
        return NULL;
    StateScript* pScript = sub_0763bc0(pInst);
    if (!pScript)
        return NULL;
    sub_076f610(pScript);
    return "";
}

// @func 0x00762a60
const char* GetGroupName(SsContext* pCtx, int depth)
{
    SS_CONTEXT_INDEX(pCtx, depth, "GetGroupName", 0x152);
    if (curStackIndex < 0)
        return NULL;
    Unk_SsGroupInstance* pGroup = pCtx->m_contextStack[curStackIndex].m_pGroupInst;
    if (!pGroup)
        return NULL;
    const Unk_SsTrackGroupDef* pDef = sub_07745e0(pGroup);
    if (!pDef)
        return NULL;
    return sub_0772dd0(pDef);
}

// @func 0x00762b20
const char* GetTrackName(SsContext* pCtx, int depth)
{
    SS_CONTEXT_INDEX(pCtx, depth, "GetTrackName", 0x165);
    if (curStackIndex >= 0) {
        Unk_SsContextFrame& frame = pCtx->m_contextStack[curStackIndex];
        if (frame.m_pGroupInst && frame.m_pTrackInst)
            return sub_076fff0(frame.m_pTrackInst);
    }
    return " ";
}

#undef SS_CONTEXT_INDEX

// @func 0x00762be0
// INFERRED: write the state-script call stack into buf (at most size bytes), newest
// frame first; returns the length written.  With the manager's source display on
// (g_1642b90.field_35 && !field_36) a frame shows its source line.
int sub_0762be0(SsContext* pCtx, char* buf, U32 size)
{
    char* const end = buf + size;
    int n = snprintf(buf, size, "STATE SCRIPT CALL STACK\n");
    char* p = buf + n;
    p += snprintf(p, (I64)size > n ? (size_t)(end - p) : 0, "=======================\n");

    for (int i = pCtx->m_curStackIndex; i >= 0; --i) {
        SsInstance* pInst = sub_07624b0(pCtx, i);
        StateScript* pScript = pInst ? sub_0763bc0(pInst) : NULL;
        Unk_SsGroupInstance* pGroup = sub_0762560(pCtx, i);
        Unk_SsTrackInstance* pTrack = (Unk_SsTrackInstance*)sub_0762610(pCtx, i);
        Unk_Event* pEvent = GetEvent(pCtx, i);

        if (!pInst || !pScript || !pGroup) {
            p += snprintf(p, end > p ? (size_t)(end - p) : 0,
                          "--incomplete-frame-- (si=0x%08X gi=0x%08X ti=0x%08X)\n", pInst, pGroup, pTrack);
            continue;
        }

        sub_076f610(pScript);   // script id; its text is compiled out
        Process* pOwner = Unk_ProcessFromHandle(pInst->m_pOwnerRec, pInst->m_ownerPid);
        EntitySpawner* pSpawner = sub_07636e0(pInst);
        const char* name = pOwner ? pOwner->vf_30() : (pSpawner ? pSpawner->m_name : NULL);

        const Unk_SsTrackGroupDef* pDef = sub_07745e0(pGroup);
        if (!pDef) {
            p += snprintf(p, end > p ? (size_t)(end - p) : 0, "%-4d %s [file: %s]\n", (int)pScript->field_3a, name,
                          sub_095b760(pScript->field_40));
            continue;
        }

        const char* onName = sub_0772df0(pDef);
        if (!onName)
            onName = "???";
        U32 line = sub_0772e00(pDef);
        bool haveLine = false;
        if (pTrack) {
            const Unk_SsTrackDef* pTrackDef = pTrack->m_pTrackDef;
            I32 idx = sub_0770010(pTrack, true);
            if (idx >= 0 && idx < pTrackDef->m_numLambdas) {
                line = pTrackDef->m_lambdas[idx].field_08;
                haveLine = true;
            }
        }

        p += snprintf(p, end > p ? (size_t)(end - p) : 0, "%-4d %s\n", line, name);
        if (pInst->m_pRegion)
            p += snprintf(p, end > p ? (size_t)(end - p) : 0, "     [script: %s region: %s file: %s]\n", "",
                          *(const char**)pInst->m_pRegion, sub_095b760(pScript->field_40));
        else
            p += snprintf(p, end > p ? (size_t)(end - p) : 0, "     [script: %s file: %s]\n", "",
                          sub_095b760(pScript->field_40));
        p += snprintf(p, end > p ? (size_t)(end - p) : 0, "     (state ('%s)", sub_0772de0(pDef));
        if (pEvent) {
            char text[0x80];
            snprintf(text, 0x7f, " (on (event '%s)", onName);
            text[0x7f] = 0;
            p += snprintf(p, end > p ? (size_t)(end - p) : 0, text);   // text used as the format, as compiled
        } else {
            p += snprintf(p, end > p ? (size_t)(end - p) : 0, " (on (%s)", onName);
        }

        const char* close = "))";
        if (pTrack && pDef->m_numTracks >= 2) {
            p += snprintf(p, end > p ? (size_t)(end - p) : 0, " (track ('%s)", sub_076fff0(pTrack));
            close = ")))";
        }

        SsSourceFile* pSource = NULL;
        if (g_1642b90.field_35 && !g_1642b90.field_36)
            pSource = sub_07787f0(&g_1642b90, pScript->field_40);
        if (haveLine && pSource)
            p += snprintf(p, end > p ? (size_t)(end - p) : 0, "\n%s\n     %s\n", sub_095b700(pSource, (int)line),
                          close);
        else
            p += snprintf(p, end > p ? (size_t)(end - p) : 0, " ...%s\n", close);
    }

    n = snprintf(p, end > p ? (size_t)(end - p) : 0, "=======================\n");
    return n + (int)(p - buf);
}

// @func 0x00763290
// INFERRED: returns 0 (11 callers among the $script npc functions; role UNRESOLVED,
// possibly a stub whose body is compiled out in this build).
U64 sub_0763290()
{
    return 0;
}

// @func 0x007632a0 sym=_ZN13Unk_HashTableIm9SsContextE6InsertEmRKS0_i
// Out-of-line Unk_HashTable<U64, SsContext>::Insert (unk/hashtable.h), used by
// CreateSsContextForJobId.
template Unk_HashTable<U64, SsContext>::Iter Unk_HashTable<U64, SsContext>::Insert(U64 key, const SsContext& value,
                                                                                   int mode);

// @func 0x00763450 sym=_GLOBAL__sub_I_ss_context.cpp
// Static initialiser: constructs g_163ae10 and g_163b120 (definitions above).
