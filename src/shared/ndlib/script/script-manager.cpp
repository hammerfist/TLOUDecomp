// shared/src/ndlib/script/script-manager.cpp (TU 1372, 0xbba500..0xbc395d).
// Original path from the TU's own assert strings.
//
// The script manager owns:
//   * the observer registry (s_observerTable, a hashtable.h table keyed by a u32
//     plus one global observer ring, g_1a7eec8),
//   * g_scriptManagerData (0x1a7f080): spin lock, module request lists, module
//     info / loaded-module tables, native map (layouts in unk/script.h),
//   * the stack-frame pool used by the DC script interpreter (ExecuteScriptCode),
//   * module loading / reloading jobs (GenerateLoadsJob, ScriptManagerUpdateJob).
// Names are placeholders unless a comment gives the evidence.

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <strings.h>

#include "unk/assert.h"
#include "unk/hash.h"
#include "unk/memory.h"
#include "unk/msg.h"
#include "unk/startup.h"
#include "unk/nd-tu-statics.h"
#include "unk/script.h"
#include "unk/job.h"
#include "../../corelib/memory/allocator-heap.h"


inline void *operator new(size_t, void *p) throw() { return p; }   // placement new (no <new> here)

// Single storage for the manager and the byte view in nd-script-funcs.cpp.
// The registry list at +0xe0 is part of this same .bss object (0x1a7f080).
Unk_ScriptManagerData g_scriptManagerData;
extern uint8_t g_1a7f080[sizeof(g_scriptManagerData)] __attribute__((alias("g_scriptManagerData")));

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/script/script-manager.cpp";

// @func 0x00bba500 sym=_ZL11sub_0bba500PcmPKcz
// @func 0x00bba5c0 sym=_ZL11sub_0bba5c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bba500, sub_0bba5c0)

// ===========================================================================
// Observers
// ===========================================================================

// 4-byte value passed by value to the observer callbacks.  Every caller copies it
// into a temporary and passes the temporary's address, which is the ABI of a
// non-trivially-copyable argument.  INFERRED type; meaning UNRESOLVED.
struct Unk_ScriptObserverArg
{
    uint32_t m_value;
    Unk_ScriptObserverArg() {}
    Unk_ScriptObserverArg(const Unk_ScriptObserverArg &o) : m_value(o.m_value) {}
};

// Observer base class, vtable 0x14f2430 (8 slots).  Slots 2..7 are the default
// implementations at 0x2de60, 0x17f00, 0x2de70, 0x17f10, 0x56680, 0x17f20 (other
// TUs).  Constructor arguments (file, line, func, key) from the static
// initialiser: the global observer is built with this file and line 0x57.
// Class name UNRESOLVED ("RegisterObserver" names the registration function).
// INFERRED: the ring link is a base class of its own: the constructor clears it before the
// vtable pointer is stored [V 0xbba6eb, 0xbba6f4].
class Unk_ScriptObserver;
struct Unk_ScriptObserverLink
{
    Unk_ScriptObserver *m_next;    // +0x08 ring link
    Unk_ScriptObserver *m_prev;    // +0x10

    Unk_ScriptObserverLink() : m_next(NULL), m_prev(NULL) {}
};

class Unk_ScriptObserver : public Unk_ScriptObserverLink
{
public:
    Unk_ScriptObserver(const char *file, uint32_t line, const char *func, uint32_t key);
    virtual ~Unk_ScriptObserver();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, uint64_t d, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, uint64_t c, uint64_t d, uint64_t e);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    uint32_t            m_key;     // +0x18 0 = global ring
    const char         *m_file;    // +0x20
    uint32_t            m_line;    // +0x28
};

typedef Unk_HashTable<uint32_t, Unk_ScriptObserver *> Unk_ObserverTable;

extern Unk_ObserverTable  g_1a7ee80;   // s_observerTable (name from the assert text) [N]
extern Unk_ScriptObserver g_1a7eec8;   // global observer ring sentinel
extern Unk_SpinLock       g_1a7ee60;   // lock initialised next to the table; not used in this TU

// @func 0x00bba6e0
// Constructor.  The func argument is not stored.
Unk_ScriptObserver::Unk_ScriptObserver(const char *file, uint32_t line, const char *, uint32_t key)
    : m_key(key), m_file(file), m_line(line)
{
}

// @func 0x00bc3060 sym=_ZN18Unk_ScriptObserverD0Ev
// @func 0x00bba710 sym=_ZN18Unk_ScriptObserverD2Ev
// Complete destructor (slot 0): empty.  The D0 deleting destructor (slot 1,
// `jmp operator delete`) is 0x0bc3060.
Unk_ScriptObserver::~Unk_ScriptObserver()
{
}


// @func 0x00bba720
// RegisterObserver (function name from its assert, line 0x5b).  Key 0 links the
// observer into the global ring after the sentinel; otherwise the table entry for
// the key holds the first observer of a ring, and the new observer is linked
// after it (or becomes the entry when the key is new).
void sub_0bba720(Unk_ScriptObserver *obs)
{
    RECON_ASSERTF(g_1a7ee80.m_initialized, "s_observerTable.IsInitialized()", kFile, "RegisterObserver",
                  0x5b, "ScriptManager::RegisterObserver() called before ScriptManager::Initialize() has been called!");
    obs->m_next = obs;
    obs->m_prev = obs;
    Unk_ScriptObserver *head;
    uint32_t key = obs->m_key;
    if (key == 0) {
        head = &g_1a7eec8;
    } else {
        Unk_ObserverTable::Iter it = g_1a7ee80.Find(key);
        if (it.node == g_1a7ee80.EndNode()) {
            g_1a7ee80.Insert(obs->m_key, obs, 0);
            return;
        }
        head = it.node->value;
    }
    obs->m_next = head->m_next;
    obs->m_prev = head;
    head->m_next->m_prev = obs;
    obs->m_prev->m_next = obs;
}

// @func 0x00bba850
// UnregisterObserver (INFERRED): drops the table entry when it points at this
// observer, then unlinks the observer from its ring.
void sub_0bba850(Unk_ScriptObserver *obs)
{
    if (obs->m_key != 0) {
        Unk_ObserverTable::Iter it = g_1a7ee80.Find(obs->m_key);
        if (it.node != g_1a7ee80.EndNode() && it.node->value == obs)
            g_1a7ee80.Erase(it);
    }
    Unk_ScriptObserver *next = obs->m_next;
    next->m_prev = obs->m_prev;
    obs->m_prev->m_next = next;
    obs->m_next = NULL;
    obs->m_prev = NULL;
}

// @func 0x00bba940
// Initialize (INFERRED from the RegisterObserver message): 64-node observer table,
// then the global ring is emptied.
void sub_0bba940(void)
{
    g_1a7ee80.Init(0x40, "", 0, "");
    g_1a7eec8.m_next = &g_1a7eec8;
    g_1a7eec8.m_prev = &g_1a7eec8;
}

// Calls `fn` on every observer of the key's ring, then on the global ring.
#define RECON_NOTIFY_KEYED(key, CALL)                                              \
    do {                                                                           \
        Unk_ObserverTable::Iter it_ = g_1a7ee80.Find(key);                         \
        if (it_.node != g_1a7ee80.EndNode()) {                                     \
            Unk_ScriptObserver *first_ = it_.node->value;                          \
            if (first_) {                                                          \
                Unk_ScriptObserver *o_ = first_;                                   \
                do {                                                               \
                    o_->CALL;                                                      \
                    o_ = o_->m_next;                                               \
                } while (o_ != first_);                                            \
            }                                                                      \
        }                                                                          \
        for (Unk_ScriptObserver *o_ = g_1a7eec8.m_next; o_ != &g_1a7eec8; o_ = o_->m_next) \
            o_->CALL;                                                              \
    } while (0)

// Calls `fn` on the first observer of every table entry, then on the global ring.
#define RECON_NOTIFY_ALL(CALL)                                                     \
    do {                                                                           \
        Unk_ObserverTable::Iter it_;                                               \
        it_.bucket = g_1a7ee80.m_buckets;                                          \
        while (it_.bucket != g_1a7ee80.m_pBucketsEnd && *it_.bucket == NULL)       \
            ++it_.bucket;                                                          \
        it_.node = *it_.bucket;                                                    \
        while (it_.node != g_1a7ee80.EndNode()) {                                  \
            Unk_ScriptObserver *o_ = it_.node->value;                              \
            if (o_)                                                                \
                o_->CALL;                                                          \
            Unk_ObserverTable::Advance(it_);                                       \
        }                                                                          \
        for (Unk_ScriptObserver *o_ = g_1a7eec8.m_next; o_ != &g_1a7eec8; o_ = o_->m_next) \
            o_->CALL;                                                              \
    } while (0)

// @func 0x00bbafd0
// Notify slot +0x10 (keyed by the third argument).
void sub_0bbafd0(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, Unk_ScriptObserverArg arg)
{
    RECON_NOTIFY_KEYED(key, vf_10(a, b, key, d, e, arg));
}

// @func 0x00bbb130
// Notify slot +0x18 (keyed by the third argument).
void sub_0bbb130(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f, uint64_t g,
                 Unk_ScriptObserverArg arg)
{
    RECON_NOTIFY_KEYED(key, vf_18(a, b, key, d, e, f, g, arg));
}

// @func 0x00bbb2f0
// Notify slot +0x20 (keyed by the third argument).
void sub_0bbb2f0(uint32_t a, uint32_t b, uint32_t key, uint64_t d, Unk_ScriptObserverArg arg)
{
    RECON_NOTIFY_KEYED(key, vf_20(a, b, key, d, arg));
}

// @func 0x00bbb440
// Notify slot +0x28 (all table heads, then the global ring).
void sub_0bbb440(uint32_t a, Unk_ScriptObserverArg arg)
{
    RECON_NOTIFY_ALL(vf_28(a, arg));
}

// @func 0x00bbb530
// Notify slot +0x30 (all table heads, then the global ring).
void sub_0bbb530(uint32_t a, Unk_ScriptObserverArg arg, uint64_t c, uint64_t d, uint64_t e)
{
    RECON_NOTIFY_ALL(vf_30(a, arg, c, d, e));
}

// @func 0x00bbb670
// Notify slot +0x38 (all table heads, then the global ring).
void sub_0bbb670(uint32_t a, Unk_ScriptObserverArg arg)
{
    RECON_NOTIFY_ALL(vf_38(a, arg));
}

// ===========================================================================
// g_scriptManagerData lookups
// ===========================================================================

#define SM_LOCK()   Unk_SpinLockAcquire(&g_scriptManagerData.m_lock.m_word)
#define SM_UNLOCK() Unk_SpinLockRelease(&g_scriptManagerData.m_lock.m_word)

// @func 0x00bbb760
// Module info for a module id (table +0x98), NULL when unknown.  Locked.
Unk_ScriptModuleInfo *sub_0bbb760(uint32_t moduleId)
{
    SM_LOCK();
    auto it = g_scriptManagerData.m_moduleInfos.Find(moduleId);
    Unk_ScriptModuleInfo *r = it.node != g_scriptManagerData.m_moduleInfos.EndNode() ? it.node->value : NULL;
    SM_UNLOCK();
    return r;
}

// Node type searched by sub_0bbb840: ring linked through +0x08, id at +0x28.
struct Unk_ScriptIdRingNode
{
    Unk_ScriptIdRingNode *field_00;
    Unk_ScriptIdRingNode *m_next;   // +0x08
    uint8_t               pad_10[0x18];
    uint32_t              m_id;     // +0x28
};

// @func 0x00bbb840
// Finds the node with id `id` in the ring whose sentinel's link field is `pHeadNext`
// (sentinel = pHeadNext - 8 bytes); NULL when absent.  Under the manager lock.
// UNRESOLVED: the owning list type.
Unk_ScriptIdRingNode *sub_0bbb840(uint32_t id, Unk_ScriptIdRingNode **pHeadNext)
{
    SM_LOCK();
    Unk_ScriptIdRingNode *sentinel = (Unk_ScriptIdRingNode *)((uint8_t *)pHeadNext - 8);
    Unk_ScriptIdRingNode *found = NULL;
    for (Unk_ScriptIdRingNode *n = *pHeadNext; n != sentinel; n = n->m_next) {
        if (n->m_id == id) {
            found = n;
            break;
        }
    }
    SM_UNLOCK();
    return found;
}

// @func 0x00bbb8e0
// Loaded module for a module id (table +0xf8), NULL when unknown or before the
// table is initialised.  Locked.  18 callers.
ScriptModule *sub_0bbb8e0(uint32_t moduleId)
{
    SM_LOCK();
    ScriptModule *r = NULL;
    if (g_scriptManagerData.m_modules.m_initialized) {
        auto it = g_scriptManagerData.m_modules.Find(moduleId);
        if (it.node != g_scriptManagerData.m_modules.EndNode())
            r = it.node->value;
    }
    SM_UNLOCK();
    return r;
}

// @func 0x00bbb9c0
// Records a loaded module (table +0xf8, Insert mode 0).  Locked.
void sub_0bbb9c0(uint32_t moduleId, ScriptModule *module)
{
    SM_LOCK();
    g_scriptManagerData.m_modules.Insert(moduleId, module, 0);
    SM_UNLOCK();
}

// @func 0x00bbba50
// Forgets a loaded module (table +0xf8).  Locked.
void sub_0bbba50(uint32_t moduleId)
{
    SM_LOCK();
    auto it = g_scriptManagerData.m_modules.Find(moduleId);
    if (it.node != g_scriptManagerData.m_modules.EndNode())
        g_scriptManagerData.m_modules.Erase(it);
    SM_UNLOCK();
}

// ===========================================================================
// Messages
// ===========================================================================

// TU-owned (.data, initial value 0x11): every access in the image is a direct rip-relative one from
// this TU.
static uint32_t g_153bad8 = 0x11;   // script message channel

// @func 0x00bbbb70
void sub_0bbbb70(void)
{
    g_153bad8 = 0x11;
}

// @func 0x00bbbb80
void sub_0bbbb80(uint32_t channel)
{
    g_153bad8 = channel;
}

// @func 0x00bbbb90
bool sub_0bbbb90(void)
{
    return g_153bad8 == 0;
}

// @func 0x00bbbba0
// Script error print: to the script channel, then formatted into a dead local
// buffer (kept: the vsnprintf call is in the machine code).
void sub_0bbbba0(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    Unk_MsgOutput *out = sub_0c845c0(g_153bad8);
    out->vtbl->slot_30(out, fmt, args, NULL);
    char buf[0x200];
    vsnprintf(buf, sizeof(buf), fmt, args);
}

// @func 0x00bbbc80
void sub_0bbbc80(void)
{
}

// @func 0x00bbbc90
// Script print: script channel, channel 6, and channel 0x16 when +0x20 is set.
void sub_0bbbc90(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    Unk_MsgOutput *out = sub_0c845c0(g_153bad8);
    out->vtbl->slot_30(out, fmt, args, NULL);
    out = sub_0c845c0(6);
    out->vtbl->slot_30(out, fmt, args, NULL);
    if (g_scriptManagerData.m_echoToChannel16) {
        out = sub_0c845c0(0x16);
        out->vtbl->slot_30(out, fmt, args, NULL);
    }
}

// @func 0x00bbbd90
// {ptr, u32} reset.  UNRESOLVED owner type.
void sub_0bbbd90(void *self)
{
    *(void **)self = NULL;
    *(uint32_t *)((uint8_t *)self + 8) = 0;
}

// ===========================================================================
// Stack frames
// ===========================================================================

// TU-owned (.bss): only this TU accesses it, always directly ([rip + g] loads).
static Unk_ScriptFramePool g_1a7ef00;   // frame pool (m_aFramePool name from Init's assert)

static_assert(sizeof(Unk_ScriptStackFrame) == 0x160, "frame size");
static_assert(offsetof(Unk_ScriptManagerData, m_pNativeMap) == 0x188, "manager layout");
static_assert(offsetof(Unk_ScriptManagerData, m_collections) == 0x140, "manager layout");

// Returns a frame to the pool (inlined everywhere; the original helper is not
// emitted).
static inline void FreeFrame(Unk_ScriptStackFrame *frame)
{
    Unk_SpinLockAcquire(&g_1a7ef00.m_lock.m_word);
    --g_1a7ef00.m_used;
    frame->m_retReg = 0xf8eef8ee;
    frame->m_pLambda = NULL;
    frame->m_pNextFree = g_1a7ef00.m_pFree;
    g_1a7ef00.m_pFree = frame;
    Unk_SpinLockRelease(&g_1a7ef00.m_lock.m_word);
}

// Takes a frame from the pool (NULL when empty) and clears +0x08..+0x1b.
static inline Unk_ScriptStackFrame *AllocFrame()
{
    Unk_SpinLockAcquire(&g_1a7ef00.m_lock.m_word);
    Unk_ScriptStackFrame *frame = g_1a7ef00.m_pFree;
    if (!frame) {
        Unk_SpinLockRelease(&g_1a7ef00.m_lock.m_word);
        return NULL;
    }
    g_1a7ef00.m_pFree = frame->m_pNextFree;
    frame->m_pLambda = NULL;
    frame->m_pParent = NULL;
    frame->m_retReg = 0;
    // Q14: the counters compare signed (jl on the old count): int arithmetic on the
    // uint32_t fields.
    const int32_t used = (int32_t)g_1a7ef00.m_used + 1;
    g_1a7ef00.m_used = used;
    if (used > (int32_t)g_1a7ef00.m_peak)
        g_1a7ef00.m_peak = used;
    Unk_SpinLockRelease(&g_1a7ef00.m_lock.m_word);
    return frame;
}

// Frees a chain of frames linked through m_pParent.
static inline void FreeFrameChain(Unk_ScriptStackFrame *frame)
{
    while (frame) {
        Unk_ScriptStackFrame *parent = frame->m_pParent;
        FreeFrame(frame);
        frame = parent;
    }
}

// Continuation {frame, status} (two copies of the free routine below operate on it).
struct Unk_ScriptContinuation
{
    Unk_ScriptStackFrame *m_pFrame;   // +0x00
    uint32_t              m_status;   // +0x08
};

// @func 0x00bbbda0
// Frees the continuation's frame chain and clears it.  Byte-identical to
// 0x0bbbe80 (two class members or two inline copies; owner UNRESOLVED).
void sub_0bbbda0(Unk_ScriptContinuation *cont)
{
    FreeFrameChain(cont->m_pFrame);
    cont->m_pFrame = NULL;
}

// @func 0x00bbbe80
// Same body as 0x0bbbda0.
void sub_0bbbe80(Unk_ScriptContinuation *cont)
{
    FreeFrameChain(cont->m_pFrame);
    cont->m_pFrame = NULL;
}

// @func 0x00bbbf60
// Frees a frame chain.
void sub_0bbbf60(Unk_ScriptStackFrame *frame)
{
    FreeFrameChain(frame);
}

// ExecuteScriptCode (0x0bbc050, name from its own __FUNCTION__ string): runs
// frames until completion or a yield; returns the frame to resume (NULL when
// done).
Unk_ScriptStackFrame *ExecuteScriptCode(Unk_ScriptStackFrame *frame, Unk_ScriptValue *pResult,
                                        uint32_t *pStatus);

// @func 0x00bbc020
// Resume a continuation.
bool sub_0bbc020(Unk_ScriptContinuation *cont, Unk_ScriptValue *pResult)
{
    cont->m_status = 0;
    cont->m_pFrame = ExecuteScriptCode(cont->m_pFrame, pResult, &cont->m_status);
    return cont->m_pFrame != NULL;
}

// @func 0x00bbd5a0
// Called by ~44 natives with their argv: argv[-1] (register 23 of the calling
// frame) = 1.  INFERRED: yield / wait request flag read by the interpreter.
void sub_0bbd5a0(Unk_ScriptValue *argv)
{
    argv[-1].m_i64 = 1;
}

// @func 0x00bbd5b0
// argv[-1] = 2 (see 0x0bbd5a0).
void sub_0bbd5b0(Unk_ScriptValue *argv)
{
    argv[-1].m_i64 = 2;
}

// @func 0x00bbd5c0
// Continuation still has a frame (not finished).
bool sub_0bbd5c0(const Unk_ScriptContinuation *cont)
{
    return cont->m_pFrame != NULL;
}

// Copies the arguments into registers 24.. of a fresh frame.
static inline void SetupFrame(Unk_ScriptStackFrame *frame, uint32_t retReg, const Unk_ScriptLambda *lambda,
                              int argc, const Unk_ScriptValue *argv)
{
    for (uint64_t i = 0; i < (uint64_t)(int64_t)argc; ++i)
        frame->m_regs[24 + i] = argv[i];
    frame->m_retReg = retReg;
    frame->m_pLambda = lambda;
    frame->m_argc = argc;
    frame->m_pc = 0;
}

// @func 0x00bbd5d0
// Run (name from the assert, line 0x3b9): start `lambda` with the arguments in a
// new frame and execute until completion or yield.  Out of frames: assert,
// *pResult = 0, false.  Returns whether the script is still running.
bool sub_0bbd5d0(Unk_ScriptContinuation *cont, Unk_ScriptValue *pResult, const Unk_ScriptLambda *lambda,
                 int argc, const Unk_ScriptValue *argv)
{
    cont->m_pFrame = NULL;
    Unk_ScriptStackFrame *frame = AllocFrame();
    if (!frame) {
        RECON_ASSERT_FAIL("!\"*** DC STACK OVERFLOW -- OUT OF STACK FRAMES! ***\"", kFile, "Run", "", 0x3b9);
        pResult->m_i64 = 0;
        return false;
    }
    frame->m_pParent = NULL;
    SetupFrame(frame, 0x28, lambda, argc, argv);
    cont->m_status = 0;
    cont->m_pFrame = ExecuteScriptCode(frame, pResult, &cont->m_status);
    return cont->m_pFrame != NULL;
}

// @func 0x00bbd810
// Pushes a call frame for `lambda` under `parent`; the result goes to the
// parent's register `retReg`.  NULL when the pool is empty (no assert).
Unk_ScriptStackFrame *sub_0bbd810(Unk_ScriptStackFrame *parent, uint32_t retReg, const Unk_ScriptLambda *lambda,
                                  int argc, const Unk_ScriptValue *argv)
{
    Unk_ScriptStackFrame *frame = AllocFrame();
    if (!frame)
        return NULL;
    frame->m_pParent = parent;
    SetupFrame(frame, retReg, lambda, argc, argv);
    return frame;
}

// @func 0x00bbd9e0
// Synchronous call: Run, then free whatever frames a yield left behind; returns
// the result value.
Unk_ScriptValue sub_0bbd9e0(const Unk_ScriptLambda *lambda, int argc, const Unk_ScriptValue *argv)
{
    Unk_ScriptContinuation cont;
    cont.m_pFrame = NULL;
    Unk_ScriptValue result;
    result.m_i64 = 0;
    cont.m_status = 0;   // Q14: stored after the result, as the original orders the stores
    sub_0bbd5d0(&cont, &result, lambda, argc, argv);
    FreeFrameChain(cont.m_pFrame);
    return result;
}

// @func 0x00bbdaf0
// Return from a frame: the value of register b of the last executed instruction
// (code[(pc - 1) * 4 + 2]) goes to the parent's m_retReg register, or to
// *pResult for the outermost frame; the frame is freed.  Returns the parent.
Unk_ScriptStackFrame *sub_0bbdaf0(Unk_ScriptStackFrame *frame, Unk_ScriptValue *pResult)
{
    Unk_ScriptStackFrame *parent = frame->m_pParent;
    uint8_t reg = frame->m_pLambda->m_code[(uint64_t)(frame->m_pc - 1)].m_a;
    if (parent)
        parent->m_regs[frame->m_retReg] = frame->m_regs[reg];
    else
        *pResult = frame->m_regs[reg];
    FreeFrame(frame);
    return parent;
}

// @func 0x00bbdbc0
// Prints the frame-pool usage on channel 2.  The original inlines the active-output
// print; the call to PrintToActiveMsgOutput (sub_0c84640) is equivalent.
void sub_0bbdbc0(void)
{
    sub_0c84610(2);
    sub_0c84640("StackFrames Used (Total):  %d (%d)\n", g_1a7ef00.m_used, g_1a7ef00.m_count);
}

// DC hash table (open addressing, linear probing).  Field names from the
// ValidateDcHashTable asserts (m_count, m_data; "keys", "data").          [N]
struct Unk_DcHashTable
{
    uint32_t  m_count;   // +0x00 [N]
    uint32_t  pad_04;
    uint32_t *m_keys;    // +0x08
    void    **m_data;    // +0x10 [N]
};

// @func 0x00bbdbf0
// DC hash table lookup (113 callers): probe from key % m_count; an empty key (0)
// or a full wrap ends the search.  NULL table or miss: NULL.
void *sub_0bbdbf0(const Unk_DcHashTable *table, uint32_t key)
{
    if (!table)
        return NULL;
    uint32_t start = key % table->m_count;
    uint32_t i = start;
    uint32_t k = table->m_keys[i];
    while (k != key) {
        i = (i + 1) % table->m_count;
        if (k == 0 || i == start)
            return NULL;
        k = table->m_keys[i];
    }
    return table->m_data[i];
}

// ===========================================================================
// Module requests, loads, collections
// ===========================================================================

// EvalEx (0x0bc3f10, TU 1373): runs a lambda synchronously in a local register file.
Unk_ScriptValue EvalEx(const Unk_ScriptLambda *lambda, uint32_t argc, const Unk_ScriptValue *argv);
const uint64_t *sub_0bc6bf0(const ScriptModule *m, uint32_t nameId);   // TU 1374 symbol lookup
void *operator new(size_t size);       // 0x0c81010
void *operator new[](size_t size);     // 0x0c81030
void *sub_0c81190(size_t size, const Unk_AllocContext *context);   // new (context)
void *sub_0c811e0(size_t size, const Unk_AllocContext *context);   // new[] (context)

// ListArray (name and m_size / m_allocSize from the message text in
// '.\corelib/containers/list-array.h' PushBack).                         [N]
template <typename T>
struct ListArray
{
    uint32_t m_size;        // +0x00 [N]
    uint32_t m_allocSize;   // +0x04 [N]
    T       *m_data;        // +0x08

    void PushBack(const T &value)
    {
        RECON_ASSERTF(m_size < m_allocSize, "m_size < m_allocSize", ".\\corelib/containers/list-array.h",
                      "PushBack", 0xc4, "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", m_size,
                      m_allocSize);
        m_data[m_size++] = value;
    }
};

// Work lists filled by GenerateLoadsJob (GenerateLoads 0x0bc1800) and consumed by
// ScriptManagerUpdateJob: modules to unload and requests still to load.     [V]
struct Unk_ScriptLoadBatch
{
    ListArray<ScriptModule *>            m_unloads;   // +0x00 capacity 0x80
    ListArray<Unk_ScriptModuleRequest *> m_loads;     // +0x10 capacity 0x600
    bool                                 m_hasWork;   // +0x20 GenerateLoads result

    Unk_ScriptLoadBatch();
    explicit Unk_ScriptLoadBatch(const Unk_AllocContext &ctx);
};
struct Unk_ScriptUpdateJobArgs
{
    Unk_ScriptLoadBatch *m_pBatch;
    bool                 m_sleep;     // sleep 1 ms while the loader thread is busy
};

static void GenerateLoadsJob(uint64_t arg);          // 0x0bc1680
void ScriptManagerUpdateJob(uint64_t arg);    // 0x0bc1b60

// One synchronous pass of the loader: both jobs run to completion with temp
// memory.  Inlined in several functions (no out-of-line copy).
static inline void PumpLoads(bool sleep)
{
    ScopedTempAllocator temp("", 0, "");
    Unk_ScriptLoadBatch batch;
    sub_0c6af50(GenerateLoadsJob, &batch, 0, "", 0, "");
    Unk_ScriptUpdateJobArgs args;
    args.m_pBatch = &batch;
    args.m_sleep = sleep;
    sub_0c6af50(ScriptManagerUpdateJob, &args, 0, "", 0, "");
}

static inline Unk_ScriptRingLink *RequestSentinel()
{
    return &g_scriptManagerData.m_pRequests->m_active;
}

// Request for a module id, or NULL (unlocked walk of the active list).
static inline Unk_ScriptModuleRequest *FindRequest(uint32_t moduleId)
{
    Unk_ScriptRingLink *s = RequestSentinel();
    for (Unk_ScriptModuleRequest *r = (Unk_ScriptModuleRequest *)s->m_next;
         r != (Unk_ScriptModuleRequest *)s; r = r->m_next)
        if (r->m_moduleId == moduleId)
            return r;
    return NULL;
}

static inline Unk_ScriptModuleInfo *LookupInfo(uint32_t moduleId)
{
    SM_LOCK();
    auto it = g_scriptManagerData.m_moduleInfos.Find(moduleId);
    Unk_ScriptModuleInfo *info =
        it.node != g_scriptManagerData.m_moduleInfos.EndNode() ? (Unk_ScriptModuleInfo *)it.node->value : NULL;
    SM_UNLOCK();
    return info;
}

bool AddModuleRequest(uint32_t moduleId, const Unk_AllocContext *pCtx, bool flag);

// @func 0x00bbdc50
// Request a module (flag 0) and pump the loader until it is loaded, the request
// is gone, or the game is quitting (sub_09b32f0).  Returns whether a request was
// made.
bool sub_0bbdc50(uint32_t moduleId, const Unk_AllocContext *pCtx)
{
    Unk_AllocContext ctx = *pCtx;   // by-value argument copy
    bool result = false;
    if (AddModuleRequest(moduleId, &ctx, false)) {
        do {
            PumpLoads(true);
            result = true;
        } while (FindRequest(moduleId) && !sub_0bbb8e0(moduleId) && !sub_09b32f0());
    }
    return result;
}

// @func 0x00bbdd90
// Asynchronous request (flag 0).
bool sub_0bbdd90(uint32_t moduleId, const Unk_AllocContext *pCtx)
{
    Unk_AllocContext ctx = *pCtx;
    return AddModuleRequest(moduleId, &ctx, false);   // result left in al [V]
}

// @func 0x00bbddb0
// One loader pass with the given update flag.
void sub_0bbddb0(bool flag)
{
    PumpLoads(flag);
}

// @func 0x00bbde70
// A request exists and the module is not loaded yet.
bool sub_0bbde70(uint32_t moduleId)
{
    if (!FindRequest(moduleId))
        return false;
    return sub_0bbb8e0(moduleId) == NULL;
}

// @func 0x00bbdec0
// As 0x0bbdc50 with request flag 1.
bool sub_0bbdec0(uint32_t moduleId, const Unk_AllocContext *pCtx)
{
    Unk_AllocContext ctx = *pCtx;
    bool result;
    if (!AddModuleRequest(moduleId, &ctx, true)) {
        result = false;
    } else {
        do {
            PumpLoads(true);
            result = true;
        } while (FindRequest(moduleId) && !sub_0bbb8e0(moduleId) && !sub_09b32f0());
    }
    return result;
}

// @func 0x00bbe000
// Asynchronous request (flag 1).
bool sub_0bbe000(uint32_t moduleId, const Unk_AllocContext *pCtx)
{
    Unk_AllocContext ctx = *pCtx;
    return AddModuleRequest(moduleId, &ctx, true);   // result left in al [V]
}

void sub_0bbff10(Unk_ScriptModuleInfo *info, const Unk_AllocContext *pCtx);

// @func 0x00bbe030
// AddModuleRequest (name from its asserts).  Context 8 ("debug" by
// sub_0bc2320) is refused.  An existing request is ref-counted; otherwise the
// module info must exist (assert 'pInfo', line 0x65b, unless quitting), its
// condition lambda must not evaluate to 0, dependencies are requested
// (sub_0bbff10), and a node from the free list is appended to the active list
// (assert line 0x66e when none is left).  The module name in the messages is
// always "" in this build.
bool AddModuleRequest(uint32_t moduleId, const Unk_AllocContext *pCtx, bool flag)
{
    if (pCtx->field_00 == 8)
        return false;
    Unk_ScriptModuleRequest *existing = FindRequest(moduleId);
    if (existing) {
        ++existing->m_refCount;
        return true;
    }
    Unk_ScriptModuleInfo *info = LookupInfo(moduleId);
    if (!info) {
        if (sub_09b32f0())
            return false;
        RECON_ASSERTF(false, "pInfo", kFile, "AddModuleRequest", 0x65b,
                      "ScriptManager: request for unknown module '%s'", "");
        info = NULL;
    }
    if (info->m_pCondition) {
        const Unk_ScriptLambda *cond = *(const Unk_ScriptLambda **)((uint8_t *)info->m_pCondition + 0x18);
        if (cond && EvalEx(cond, 0, NULL).m_i32 == 0)
            return false;
    }
    Unk_AllocContext ctx = *pCtx;
    sub_0bbff10(info, &ctx);

    SM_LOCK();
    Unk_ScriptModuleRequestLists *lists = g_scriptManagerData.m_pRequests;
    Unk_ScriptModuleRequest *req = (Unk_ScriptModuleRequest *)lists->m_free.m_next;
    if (req != (Unk_ScriptModuleRequest *)&lists->m_free) {
        Unk_ScriptModuleRequest *next = req->m_next;
        next->m_prev = req->m_prev;
        req->m_prev->m_next = next;
        req->m_next = NULL;
        req->m_prev = NULL;
        SM_UNLOCK();
        if (req) {
            SM_LOCK();
            uint32_t ctxId = pCtx->field_00;
            bool b5d = info->field_5d;
            req->m_next = NULL;
            req->m_prev = NULL;
            req->m_moduleId = moduleId;
            req->field_18 = 0;
            req->m_allocCtx = ctxId;
            req->field_28 = 0;
            req->field_2c = flag;
            req->field_2d = b5d;
            req->field_2e = false;
            req->m_refCount = 1;
            Unk_ScriptModuleRequest *tail = (Unk_ScriptModuleRequest *)g_scriptManagerData.m_pRequests->m_active.m_prev;
            Unk_ScriptModuleRequest *after = tail->m_next;
            req->m_next = after;
            req->m_prev = tail;
            after->m_prev = req;
            req->m_prev->m_next = req;
            SM_UNLOCK();
            return true;
        }
    } else {
        SM_UNLOCK();
    }
    sub_0bbbba0("ScriptManager::AddModuleRequest: Can't allocate ModuleRequest for module '%s'!\n", "");
    RECON_ASSERTF(false, "0", kFile, "AddModuleRequest", 0x66e,
                  "ScriptManager::AddModuleRequest: Can't allocate ModuleRequest for module '%s'!\n", "");
    return false;
}

void sub_0bbe8a0(uint32_t moduleId, uint32_t collectionId);

// @func 0x00bbe3d0
// RemoveModule (name from its assert, line 0x6b7): drops one reference; the last
// one moves the request to the free list, releases the module's dependencies
// that are known modules (recursively, without waiting), removes the module from
// every collection, and with `wait` pumps the loader until it is unloaded.
void sub_0bbe3d0(uint32_t moduleId, bool wait)
{
    Unk_ScriptModuleRequest *req = FindRequest(moduleId);
    if (!req)
        return;
    int32_t refs = req->m_refCount--;
    if (refs >= 2)
        return;

    Unk_ScriptModuleInfo *info = LookupInfo(moduleId);
    if (!info) {
        RECON_ASSERTF(false, "pInfo", kFile, "RemoveModule", 0x6b7,
                      "ScriptManager::RemoveModule: request for unknown module '%s'", "");
        info = NULL;
    }
    Unk_ScriptModuleRequestLists *lists = g_scriptManagerData.m_pRequests;
    Unk_ScriptModuleRequest *next = req->m_next;
    next->m_prev = req->m_prev;
    req->m_prev->m_next = next;
    req->m_next = NULL;
    req->m_prev = NULL;
    req->m_prev = (Unk_ScriptModuleRequest *)lists->m_free.m_prev;
    req->m_next = (Unk_ScriptModuleRequest *)&lists->m_free;
    lists->m_free.m_prev = req;
    req->m_prev->m_next = req;

    for (int32_t i = 0; i < info->m_numDeps; ++i) {
        uint32_t dep = info->m_pDeps[i];
        if (LookupInfo(dep))
            sub_0bbe3d0(info->m_pDeps[i], false);
    }

    SM_LOCK();
    Unk_ScriptCollectionTable &coll = g_scriptManagerData.m_collections;
    Unk_ScriptCollectionTable::Iter it;
    it.bucket = coll.m_buckets;
    while (it.bucket != coll.m_pBucketsEnd && *it.bucket == NULL)
        ++it.bucket;
    it.node = *it.bucket;
    while (it.node != coll.EndNode()) {
        Unk_ScriptModuleCollection *c = (Unk_ScriptModuleCollection *)it.node->value;
        for (uint32_t i = 0; i < c->m_numModules; ++i) {
            if (c->m_pModules[i] == moduleId) {
                sub_0bbe8a0(moduleId, it.node->key);
                break;
            }
        }
        Unk_ScriptCollectionTable::Advance(it);
    }
    SM_UNLOCK();

    if (wait) {
        do {
            PumpLoads(true);
            if (!sub_0bbb8e0(moduleId))
                return;
        } while (!sub_09b32f0());
    }
}

// @func 0x00bbe8a0
// RemoveModuleFromCollection (INFERRED): finds the first non-zero entry equal to
// the module id and closes the gap.  Called with the manager lock held.
void sub_0bbe8a0(uint32_t moduleId, uint32_t collectionId)
{
    auto it = g_scriptManagerData.m_collections.Find(collectionId);
    if (it.node == g_scriptManagerData.m_collections.EndNode())
        return;
    Unk_ScriptModuleCollection *c = (Unk_ScriptModuleCollection *)it.node->value;
    uint32_t n = c->m_numModules;
    if (n == 0)
        return;
    uint32_t i = 0;
    for (;; ++i) {
        if (i >= n)
            return;
        if (c->m_pModules[i] != 0 && c->m_pModules[i] == moduleId)
            break;
    }
    if ((int32_t)i < 0)
        return;
    uint32_t last = n - 1;
    for (uint64_t j = i; j < last; ++j)
        c->m_pModules[j] = c->m_pModules[j + 1];
    c->m_numModules = last;
}

// @func 0x00bbe9f0
// InitializeCollection (name from its assert, line 0x6e1): an existing collection
// is emptied (its maximum must match); otherwise one is allocated from context
// 0x12 with a zeroed id array.
void sub_0bbe9f0(uint32_t collectionId, uint32_t maxModules)
{
    auto it = g_scriptManagerData.m_collections.Find(collectionId);
    if (it.node != g_scriptManagerData.m_collections.EndNode()) {
        Unk_ScriptModuleCollection *c = (Unk_ScriptModuleCollection *)it.node->value;
        RECON_ASSERTF(c->m_maxModules == maxModules, "maxModulesInCollection == pColl->m_maxModules", kFile,
                      "InitializeCollection", 0x6e1,
                      "Collection %s reinitialized with a different max modules limit!", "");
        c->m_numModules = 0;
        return;
    }
    Unk_AllocContext ctx = { 0x12 };
    Unk_ScriptModuleCollection *c = (Unk_ScriptModuleCollection *)sub_0c81190(0x10, &ctx);
    Unk_AllocContext ctx2 = { 0x12 };
    uint32_t *ids = (uint32_t *)sub_0c811e0((size_t)maxModules << 2, &ctx2);
    memset(ids, 0, (size_t)maxModules << 2);
    c->m_maxModules = maxModules;
    c->m_numModules = 0;
    c->m_pModules = ids;
    Unk_ScriptModuleCollection *value = c;
    g_scriptManagerData.m_collections.Insert(collectionId, value, 0);
}

// @func 0x00bbeb70
// AddModuleToCollection (name from its assert, line 0x706): no-op when the
// collection is unknown or already holds the module.
void sub_0bbeb70(uint32_t moduleId, uint32_t collectionId)
{
    auto it = g_scriptManagerData.m_collections.Find(collectionId);
    if (it.node == g_scriptManagerData.m_collections.EndNode())
        return;
    Unk_ScriptModuleCollection *c = (Unk_ScriptModuleCollection *)it.node->value;
    for (uint32_t i = 0; i < c->m_numModules; ++i)
        if (c->m_pModules[i] == moduleId)
            return;
    RECON_ASSERTF(c->m_numModules < c->m_maxModules, "pCollection->m_numModules < pCollection->m_maxModules",
                  kFile, "AddModuleToCollection", 0x706, "Too many modules in collection %s!", "");
    c->m_pModules[c->m_numModules++] = moduleId;
}

int  sub_037d320(char *buf, const char *fmt, ...);   // snprintf-like into a 0x400 buffer [I]
void PrefetchFile(void *ctx, const char *path, int a2, int a3, int a4);   // 0x0a4ba80 (prefetch.cpp)

// @func 0x00bbec90
// Prefetches every module file "<root>/dc1/<name>.bin".  Locked.
void sub_0bbec90(void *ctx)
{
    SM_LOCK();
    Unk_ScriptRingLink *s = &g_scriptManagerData.m_infoRing;
    for (Unk_ScriptModuleInfo *i = (Unk_ScriptModuleInfo *)s->m_next; i != (Unk_ScriptModuleInfo *)s; i = i->m_next) {
        char path[0x400];
        sub_037d320(path, "%s/dc%u/%s.bin", (const char *)(g_scriptManagerData.m_pConfig + 0x1dd8), 1, i->m_name);
        PrefetchFile(ctx, path, 3, 1, 1);
    }
    SM_UNLOCK();
}

// @func 0x00bbed90
// Module info that defines symbol `nameId`: a module whose condition lambda is
// absent or true; with `loadedOnly`, only modules with a loaded ScriptModule.
// Fallback (config +0x2e3d clear): the first module with +0x5c set whose loaded
// module has the symbol (sub_0bc6bf0).  NULL when none.
Unk_ScriptModuleInfo *sub_0bbed90(uint32_t nameId, bool loadedOnly)
{
    SM_LOCK();
    Unk_ScriptRingLink *s = &g_scriptManagerData.m_infoRing;
    Unk_ScriptModuleInfo *found = NULL;
    for (Unk_ScriptModuleInfo *i = (Unk_ScriptModuleInfo *)s->m_next; i != (Unk_ScriptModuleInfo *)s; i = i->m_next) {
        if (loadedOnly && !i->m_pModule)
            continue;
        for (int32_t k = 0; k < i->m_numSymbols; ++k) {
            if (i->m_symbolIds[k] == nameId) {
                const Unk_ScriptLambda *cond =
                    i->m_pCondition ? *(const Unk_ScriptLambda **)((uint8_t *)i->m_pCondition + 0x18) : NULL;
                if (!cond || EvalEx(cond, 0, NULL).m_i32 != 0) {
                    found = i;
                    goto done;
                }
                break;
            }
        }
    }
    if (g_scriptManagerData.m_pConfig && !g_scriptManagerData.m_pConfig[0x2e3d]) {
        for (Unk_ScriptModuleInfo *i = (Unk_ScriptModuleInfo *)s->m_next; i != (Unk_ScriptModuleInfo *)s; i = i->m_next) {
            if (i->field_5c && i->m_pModule && sub_0bc6bf0(i->m_pModule, nameId)) {
                found = i;
                break;
            }
        }
    }
done:
    SM_UNLOCK();
    return found;
}

// @func 0x00bbef90
// Whether any collection contains the module.  Locked.
bool sub_0bbef90(uint32_t moduleId)
{
    SM_LOCK();
    Unk_ScriptCollectionTable &coll = g_scriptManagerData.m_collections;
    Unk_ScriptCollectionTable::Iter it;
    it.bucket = coll.m_buckets;
    while (it.bucket != coll.m_pBucketsEnd && *it.bucket == NULL)
        ++it.bucket;
    it.node = *it.bucket;
    while (it.node != coll.EndNode()) {
        Unk_ScriptModuleCollection *c = (Unk_ScriptModuleCollection *)it.node->value;
        for (uint32_t i = 0; i < c->m_numModules; ++i) {
            if (c->m_pModules[i] == moduleId) {
                SM_UNLOCK();
                return true;
            }
        }
        Unk_ScriptCollectionTable::Advance(it);
    }
    SM_UNLOCK();
    return false;
}

// @func 0x00bbf0b0
// Request the module that defines a symbol (flag = not in a collection).
bool sub_0bbf0b0(uint32_t nameId, const Unk_AllocContext *pCtx)
{
    Unk_ScriptModuleInfo *info = sub_0bbed90(nameId, false);
    if (!info)
        return false;
    bool inColl = sub_0bbef90(info->m_id);
    Unk_AllocContext ctx = *pCtx;
    return AddModuleRequest(info->m_id, &ctx, !inColl);
}

// @func 0x00bbf120
// Request-and-wait (0x0bbdec0) for the module that defines a symbol.
bool sub_0bbf120(uint32_t nameId, const Unk_AllocContext *pCtx)
{
    Unk_ScriptModuleInfo *info = sub_0bbed90(nameId, false);
    if (!info)
        return false;
    const uint32_t id = info->m_id;
    Unk_AllocContext ctx = *pCtx;
    return sub_0bbdec0(id, &ctx);
}

// @func 0x00bbf160
// Release the module that defines a symbol.
void sub_0bbf160(uint32_t nameId)
{
    Unk_ScriptModuleInfo *info = sub_0bbed90(nameId, false);
    if (info)
        sub_0bbe3d0(info->m_id, false);
}

// @func 0x00bbf180
// Name of the module that defines a symbol, or NULL.
const char *sub_0bbf180(uint32_t nameId)
{
    Unk_ScriptModuleInfo *info = sub_0bbed90(nameId, false);
    return info ? info->m_name : NULL;
}

// @func 0x00bbf1b0
// Whether the module defining a symbol is loaded (true when no module defines it).
bool sub_0bbf1b0(uint32_t nameId)
{
    Unk_ScriptModuleInfo *info = sub_0bbed90(nameId, false);
    if (!info)
        return true;
    return sub_0bbb8e0(info->m_id) != NULL;
}

// @func 0x00bbf1e0
// Whether a module is loaded.
bool sub_0bbf1e0(uint32_t moduleId)
{
    return sub_0bbb8e0(moduleId) != NULL;
}

// ===========================================================================
// Module (re)loading, symbol iteration, job entry points
// ===========================================================================

// @func 0x00bbe9d0
// Same body as 0x0bbf1e0: whether a module is loaded.
bool sub_0bbe9d0(uint32_t moduleId)
{
    return sub_0bbb8e0(moduleId) != NULL;
}

// @func 0x00bbed80
// Wrapper of 0x0bbed90 (bool argument normalised).
Unk_ScriptModuleInfo *sub_0bbed80(uint32_t nameId, bool loadedOnly)
{
    return sub_0bbed90(nameId, loadedOnly);
}

// File-system stat result (StatSync).  Only the size is read.
struct Unk_FileStat
{
    uint64_t m_size;          // +0x00 [V]
    uint8_t  pad_08[0x48];
};
int sub_0a488c0(void *fs, const char *path, Unk_FileStat *st);   // StatSync (file-system-fios2.cpp)
int sub_01316e0(char *buf, const char *fmt, ...);               // fixed-size (0x80) snprintf [I]

// DC heap (a RelocatableHeap, process/process-heap.cpp): built by Initialize;
// slot 0 (0x987560) is called under g_1a7ee60 after unloading modules
// (INFERRED: compaction pass).
struct Unk_DcHeap
{
    virtual void vf_00();
};
static Unk_DcHeap *g_1a7ef40;   // TU-owned (.bss): only this TU accesses it, always directly
extern ScriptModule *g_1a7efb8;   // module being reloaded (cleared afterwards)
extern int32_t       g_1a7ee48;   // reload counter

static inline void CompactDcHeap()
{
    Unk_SpinLockAcquire(&g_1a7ee60.m_word);
    g_1a7ef40->vf_00();
    Unk_SpinLockRelease(&g_1a7ee60.m_word);
}

// @func 0x00bbf200
// Reload a module from "<root>/dc1/<name>.bin": the info must exist and the file
// must stat; an existing request gets one more reference and is re-pointed at
// the context, otherwise one is added (flag = not in a collection).  When the
// module was loaded, its entries are unbound first; the loader is pumped until
// the new copy is in, then the old one is detached and the DC heap compacted.
// Prints "<Loaded|Reloaded> module ''!!" (module name "" in this build).
bool sub_0bbf200(uint32_t moduleId, const Unk_AllocContext *pCtx)
{
    Unk_ScriptModuleInfo *info = LookupInfo(moduleId);
    if (!info) {
        sub_0bbbba0("Can't add module with no debug memory (id: 0x%08x)!\n", moduleId);
        return false;
    }
    char path[0x400];
    sub_037d320(path, "%s/dc%u/%s.bin", (const char *)(g_scriptManagerData.m_pConfig + 0x1dd8), 1, info->m_name);
    Unk_FileStat st;
    // INFERRED: g_1524a70 +0x28 is a file-system object (as in TU 1374).
    if (sub_0a488c0(*(void **)((char *)&g_1524a70 + 0x28), path, &st) > 0) {
        sub_0bbbba0("Can't stat file \"%s\"!\n", path);
        return false;
    }
    info->m_fileSize = st.m_size;
    info->field_5c = true;
    info->field_5d = true;

    SM_LOCK();
    Unk_ScriptModuleRequest *req = FindRequest(moduleId);
    if (!req) {
        SM_UNLOCK();
        bool inColl = sub_0bbef90(moduleId);
        Unk_AllocContext ctx = *pCtx;
        return AddModuleRequest(moduleId, &ctx, !inColl);
    }
    ++req->m_refCount;
    req->m_allocCtx = pCtx->field_00;
    req->field_2d = true;
    SM_UNLOCK();

    ScriptModule *old = sub_0bbb8e0(moduleId);
    const char *verb;
    if (old) {
        g_1a7efb8 = old;
        sub_0bc71c0(old);
        verb = "Reloaded";
    } else {
        verb = "Loaded";
    }
    do {
        PumpLoads(true);
    } while (FindRequest(moduleId) && !sub_0bbb8e0(moduleId));
    if (old) {
        sub_0bc7270(old);
        CompactDcHeap();
    }
    g_1a7efb8 = NULL;
    info->m_pModule = sub_0bbb8e0(moduleId);
    ++g_1a7ee48;
    char msg[0x80];
    sub_01316e0(msg, "%s module '%s'!!\n", verb, "");
    sub_0bbbba0(msg);
    return true;
}

// Array of pointers to module ids (argument of reload-demand-loaded).  [V]
struct Unk_ScriptIdPtrArray
{
    const uint32_t **m_data;    // +0x00
    uint32_t         m_count;   // +0x08
};

// @func 0x00bbf670
// Reload every module of the list: loaded modules and unknown ids are
// (re)loaded with 0x0bbf200; a known module that is not loaded is only marked
// local (+0x5d, message once) and stat-on-load (+0x5e).  False when any reload
// failed.
bool sub_0bbf670(const Unk_ScriptIdPtrArray *ids, const Unk_AllocContext *pCtx)
{
    bool result = true;
    for (uint32_t i = 0; i < ids->m_count; ++i) {
        uint32_t id = *ids->m_data[i];
        Unk_ScriptModuleInfo *info = LookupInfo(id);
        bool ok;
        if (info) {
            if (!info->m_pModule) {
                if (!info->field_5d) {
                    info->field_5d = true;
                    sub_0bbbba0("Marking '%s' local.\n", info->m_name);
                }
                info->m_statOnLoad = true;
                continue;
            }
            Unk_AllocContext ctx = *pCtx;
            ok = sub_0bbf200(info->m_id, &ctx);
        } else {
            Unk_AllocContext ctx = *pCtx;
            ok = sub_0bbf200(id, &ctx);
        }
        if (!ok)
            result = false;
    }
    return result;
}

// @func 0x00bbf800
uint64_t sub_0bbf800(void)
{
    return 0;
}

// @func 0x00bbf810
// Removes a symbol id from the table at +0x40.  Locked.
void sub_0bbf810(uint32_t nameId)
{
    SM_LOCK();
    auto it = g_scriptManagerData.m_table40.Find(nameId);
    if (it.node != g_scriptManagerData.m_table40.EndNode())
        g_scriptManagerData.m_table40.Erase(it);
    SM_UNLOCK();
}

typedef void (*Unk_ScriptSymbolFn)(void *ctx, uint32_t nameId, uint32_t typeId, uint64_t value);

// @func 0x00bbf910
// Calls `fn` for every symbol of a module: the pseudo-module SID("native")
// walks the native map (locked; value = address of the function pointer),
// other ids the loaded module's entries (sub_0bc7150).
void sub_0bbf910(Unk_ScriptSymbolFn fn, uint32_t moduleId, void *ctx)
{
    if (!fn || !moduleId)
        return;
    if (moduleId != 0xaaefa679) {   // SID("native")
        ScriptModule *m = sub_0bbb8e0(moduleId);
        if (m)
            sub_0bc7150(m, fn, ctx);
        return;
    }
    SM_LOCK();
    Unk_ScriptNativeMap *map = g_scriptManagerData.m_pNativeMap;
    if (map && map->m_count) {
        for (Unk_ScriptNativeMapEntry *e = map->m_entries;
             e != g_scriptManagerData.m_pNativeMap->m_entries + g_scriptManagerData.m_pNativeMap->m_count; ++e)
            fn(ctx, e->m_sid, e->pad_04, (uint64_t)&e->m_fn);
    }
    SM_UNLOCK();
}

// @func 0x00bbfa20
// As 0x0bbf910 for every module of a collection (no lock).
void sub_0bbfa20(Unk_ScriptSymbolFn fn, uint32_t collectionId, void *ctx)
{
    if (!fn || !collectionId)
        return;
    auto it = g_scriptManagerData.m_collections.Find(collectionId);
    if (it.node == g_scriptManagerData.m_collections.EndNode())
        return;
    Unk_ScriptModuleCollection *c = it.node->value;
    for (uint32_t i = 0; i < c->m_numModules; ++i)
        sub_0bbf910(fn, c->m_pModules[i], ctx);
}

// @func 0x00bbfaf0
// The DC heap (TU 1374 frees module records in it under g_1a7ee60).
void *sub_0bbfaf0(void)
{
    return g_1a7ef40;
}

// @func 0x00bbfb00
void sub_0bbfb00(void)
{
}

// @func 0x00bbfb10
// Handler of the "dc" console command (registered by the static initialiser):
// empty in this build.
void sub_0bbfb10(void)
{
}

// @func 0x00bbfb20
void sub_0bbfb20(void)
{
}

bool sub_0bc1800(ListArray<ScriptModule *> *unloads, ListArray<Unk_ScriptModuleRequest *> *loads, bool checkOnly);

// @func 0x00bbfb30
// LoadModuleFromFile (name from its asserts, lines 0x95a / 0x988): loads a
// module from an explicit path (request +0x18) with a minimum allocation
// (+0x28) and waits until no load or unload is pending.  Context 8 and an
// existing request are refused.
bool sub_0bbfb30(uint32_t moduleId, const char *name, const char *path, uint32_t minSize,
                 const Unk_AllocContext *pCtx, bool flag)
{
    if (pCtx->field_00 == 8)
        return false;
    if (FindRequest(moduleId)) {
        RECON_ASSERTF(false, "0", kFile, "LoadModuleFromFile", 0x95a,
                      "LoadModuleFromFile: module '%s' already loaded\n", name);
        return false;
    }
    Unk_ScriptModuleInfo *info = LookupInfo(moduleId);
    if (!info)
        return false;
    info->m_statOnLoad = true;
    Unk_AllocContext ctx = *pCtx;
    sub_0bbff10(info, &ctx);

    SM_LOCK();
    Unk_ScriptModuleRequestLists *lists = g_scriptManagerData.m_pRequests;
    Unk_ScriptModuleRequest *req = (Unk_ScriptModuleRequest *)lists->m_free.m_next;
    if (req == (Unk_ScriptModuleRequest *)&lists->m_free) {
        SM_UNLOCK();
        goto fail;
    }
    {
        Unk_ScriptModuleRequest *next = req->m_next;
        next->m_prev = req->m_prev;
        req->m_prev->m_next = next;
        req->m_next = NULL;
        req->m_prev = NULL;
        SM_UNLOCK();
        if (!req)
            goto fail;
        req->m_next = NULL;
        req->m_prev = NULL;
        req->m_moduleId = moduleId;
        req->field_18 = (uint64_t)path;
        req->m_allocCtx = pCtx->field_00;
        req->field_2c = flag;
        req->field_2d = false;
        req->field_2e = false;
        req->m_refCount = 1;
        req->field_28 = minSize;
        SM_LOCK();
        Unk_ScriptModuleRequest *tail = (Unk_ScriptModuleRequest *)g_scriptManagerData.m_pRequests->m_active.m_prev;
        Unk_ScriptModuleRequest *after = tail->m_next;
        req->m_next = after;
        req->m_prev = tail;
        after->m_prev = req;
        req->m_prev->m_next = req;
        SM_UNLOCK();
    }
    do {
        sub_0c823f0(1);
        if ((!FindRequest(moduleId) || sub_0bbb8e0(moduleId)) && !g_scriptManagerData.m_loading &&
            !sub_0bc1800(NULL, NULL, true))
            return true;
    } while (!sub_09b32f0());
    return true;

fail:
    sub_0bbbba0("LoadModuleFromFile: Can't allocate ModuleRequest for file \"%s\"!\n", path);
    RECON_ASSERTF(false, "0", kFile, "LoadModuleFromFile", 0x988,
                  "LoadModuleFromFile: Can't allocate ModuleRequest for file \"%s\"!\n", path);
    return false;
}

// @func 0x00bbff10
// Requests the dependencies of a module that are known modules (flag = not in
// a collection).
void sub_0bbff10(Unk_ScriptModuleInfo *info, const Unk_AllocContext *pCtx)
{
    for (uint32_t *dep = info->m_pDeps; dep != info->m_pDeps + info->m_numDeps; ++dep) {
        uint32_t id = *dep;
        if (!LookupInfo(id))
            continue;
        bool inColl = sub_0bbef90(id);
        Unk_AllocContext ctx = *pCtx;
        AddModuleRequest(id, &ctx, !inColl);
    }
}

// @func 0x00bc0080
// Whether a load or unload is pending (loader busy, or GenerateLoads finds work).
bool sub_0bc0080(void)
{
    if (g_scriptManagerData.m_loading)
        return true;
    return sub_0bc1800(NULL, NULL, true);
}

static inline ScriptModule::Loader *ModuleLoader()
{
    return (ScriptModule::Loader *)g_scriptManagerData.m_loader;
}

void sub_0987260(void *heap);   // RelocatableHeap::RelocatableHeap (0x987260, TU 1015)
void sub_09872e0(void *heap, void *mem, uint32_t size, uint32_t maxRecords, uint32_t a4, uint32_t a5);
int  sub_0bc0850(const void *a, const void *b);
void *sub_0c814f0(uint64_t size, uint32_t memId);   // operator new[] (memory-map id overload)
void sub_0bc0550(Unk_ScriptFramePool *pool);

// Native map entry with its constructor (clears the function pointer).
struct Unk_ScriptNativeMapSlot : Unk_ScriptNativeMapEntry
{
    Unk_ScriptNativeMapSlot() { m_fn = NULL; }
};

// @func 0x00bc00b0
// Initialize (INFERRED; the RegisterObserver message names
// ScriptManager::Initialize()).  Under the manager lock: loader mutex, config
// and file system, frame pool, the DC heap (memory-map 0x6b, context 5, built
// as a RelocatableHeap of 0x180 records), the symbol table at +0x40 (sized from
// memory-map 0x6d), the observer table, the sorted native map (context 0x12)
// and the module info table (0x898 nodes).
void sub_0bc00b0(uint8_t *config, void *fileSystem)
{
    SM_LOCK();
    ModuleLoader()->sub_0bc57d0();
    g_scriptManagerData.m_pConfig = config;
    g_scriptManagerData.m_pFileSystem = fileSystem;
    sub_0bc6540(config, fileSystem);
    sub_0bc0550(&g_1a7ef00);

    {
        uint32_t size = (uint32_t)sub_0c7d010(0x6b);
        AllocatorHeap heap;
        Unk_AllocContext ctx = { 5 };
        void *mem = sub_0c812c0(size, &ctx, 0x80);
        g_scriptManagerData.m_pHeapMem = mem;
        heap.sub_0c7ec20(mem, size);
        PushAllocator((Unk_Allocator *)&heap, "", 0, "");
        void *dcHeap = operator new(0x100);
        sub_0987260(dcHeap);
        g_1a7ef40 = (Unk_DcHeap *)dcHeap;
        uint8_t *base = heap.sub_0c7ebb0()->m_pTop;
        HeapArena *arena = heap.sub_0c7ebb0();
        // inlined HeapArena::GetFreeSize ('.\corelib/memory/heaparena.h')
        RECON_ASSERT(arena->field_08 >= arena->m_pTop, "GetStackCurrent() >= GetHeapCurrent()",
                     ".\\corelib/memory/heaparena.h", "GetFreeSize", 0xbd);
        sub_09872e0(dcHeap, base, (uint32_t)(arena->field_08 - arena->m_pTop), 0x180, 1, 0);
        PopAllocator();
    }
    {
        static uint64_t s_tableSize = sub_0c7d010(0x6d);   // guard 0x1a7ef80, value 0x1a7ef78
        uint64_t size = s_tableSize;
        int32_t numNodes = (int32_t)((uint32_t)(((size & ~(uint64_t)15) - 0x48) / 0x28) & ~15u);
        void *mem = operator new[](size);
        g_scriptManagerData.m_pMem630 = mem;
        AllocatorHeap heap;
        heap.sub_0c7ec20(mem, size);
        PushAllocator((Unk_Allocator *)&heap, "", 0, "");
        g_scriptManagerData.m_table40.Init(numNodes, "", 0, "");
        PopAllocator();
    }
    sub_0bba940();

    int64_t count = g_1a7f6e0;
    Unk_AllocContext ctx = { 0x12 };
    size_t bytes;
    if (__builtin_mul_overflow((uint64_t)count, (uint64_t)sizeof(Unk_ScriptNativeMapSlot), &bytes))
        bytes = (size_t)-1;
    Unk_ScriptNativeMapSlot *entries = (Unk_ScriptNativeMapSlot *)sub_0c811e0(bytes, &ctx);
    for (int64_t i = 0; i < count; ++i)
        entries[i].m_fn = NULL;
    Unk_ScriptNativeMapEntry *e = entries;
    for (Unk_ScriptNativeRecord *rec = g_1a7f6d8; rec; rec = rec->m_next, ++e) {
        e->m_sid = rec->m_sid;
        e->m_fn = rec->m_fn;
    }
    qsort(entries, (size_t)count, sizeof(Unk_ScriptNativeMapEntry), sub_0bc0850);
    Unk_AllocContext ctx2 = { 0x12 };
    Unk_ScriptNativeMap *map = (Unk_ScriptNativeMap *)sub_0c81190(sizeof(Unk_ScriptNativeMap), &ctx2);
    map->m_entries = entries;
    map->m_count = (int32_t)count;
    g_scriptManagerData.m_pNativeMap = map;

    g_scriptManagerData.m_moduleInfos.Init(0x898, "", 0, "");
    SM_UNLOCK();
}

// @func 0x00bc0550
// Unk_ScriptFramePool::Init (function name "Init" and m_aFramePool from its
// asserts, lines 0x188 / 0x18d): frames from memory-map 0x6c, registers
// cleared, free list linked in order, counters reset.
void sub_0bc0550(Unk_ScriptFramePool *pool)
{
    RECON_ASSERT(!pool->m_aFramePool, "!m_aFramePool", kFile, "Init", 0x188);
    uint64_t total = sub_0c7d010(0x6c);
    uint32_t count = (uint32_t)(total / sizeof(Unk_ScriptStackFrame));
    pool->m_count = count;
    Unk_ScriptStackFrame *frames =
        (Unk_ScriptStackFrame *)sub_0c814f0((uint64_t)count * sizeof(Unk_ScriptStackFrame), 0x6c);
    for (uint32_t i = 0; i < count; ++i)
        memset(frames[i].m_regs, 0, sizeof(frames[i].m_regs));
    pool->m_aFramePool = frames;
    RECON_ASSERT(pool->m_aFramePool, "m_aFramePool", kFile, "Init", 0x18d);
    if (pool->m_aFramePool) {
        Unk_ScriptStackFrame *f = pool->m_aFramePool;
        Unk_ScriptStackFrame *end = f + pool->m_count;
        for (; f != end; ++f) {
            f->m_pNextFree = f + 1;
            f->m_retReg = 0xf8eef8ee;
        }
        end[-1].m_pNextFree = NULL;
        pool->m_pFree = pool->m_aFramePool;
    }
    pool->m_used = 0;
    pool->m_peak = 0;
    Unk_SpinLockRelease(&pool->m_lock.m_word);
}

// @func 0x00bc0850
// qsort comparator of the native map (unsigned string ids); same body as TU
// 1373's sub_0bc3ee0.
int sub_0bc0850(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a;
    uint32_t y = *(const uint32_t *)b;
    if (x > y)
        return 1;
    return x == y ? 0 : -1;
}


// @func 0x00bc11e0
// Loads the "modules" index module synchronously through the loader (request
// and info on the stack, minimum size memory-map 0x6a) and returns the value of
// its "*modules*" symbol (0 when it failed).  Context 8 is refused.
uint64_t sub_0bc11e0(bool b2d, bool b2e, const Unk_AllocContext *pCtx)
{
    if (pCtx->field_00 == 8)
        return 0;
    SM_LOCK();
    Unk_ScriptModuleRequest req;
    req.m_next = NULL;
    req.m_prev = NULL;
    req.m_moduleId = 0x6f9a3ce3;   // SID("modules")
    req.field_18 = 0;
    req.m_allocCtx = pCtx->field_00;
    req.m_refCount = 0;
    req.field_2c = false;
    req.field_2d = b2d;
    req.field_28 = (uint32_t)sub_0c7d010(0x6a);
    req.field_2e = b2e;
    Unk_ScriptModuleInfo info;
    memset(&info, 0, sizeof(info));
    info.m_name = "modules";
    info.m_id = StringToStringId("modules", true);
    ScriptModule::Loader *loader = ModuleLoader();
    loader->Start(&req, &info);
    while (g_scriptManagerData.m_loading)
        sub_0c823f0(1);
    uint64_t result = 0;
    if (ModuleLoader()->sub_0bc5f00()) {
        loader->sub_0bc5f40();
        loader->sub_0bc5f30();
        if (g_scriptManagerData.field_61b) {
            ScriptModule *m = ModuleLoader()->sub_0bc5f50();
            const uint64_t *p = sub_0bc6bf0(m, 0xe77785e8);   // SID("*modules*")
            result = p ? *p : 0;
        }
        ModuleLoader()->sub_0bc6190();
    }
    SM_UNLOCK();
    return result;
}

int sub_0a49590(void *fs, int32_t op) asm("_ZN14Unk_FileSystem11sub_0a49590Ei");
void ReleaseOp(void *fs, int32_t op);   // 0x0a49620 (file-system-fios2.cpp)

// @func 0x00bc1500
// Shutdown (INFERRED): releases the pending file op, the frame pool, the
// loader mutex and the two heap blocks.
void sub_0bc1500(void)
{
    if (g_scriptManagerData.m_fileOp) {
        sub_0a49590(g_scriptManagerData.m_pFileSystem, g_scriptManagerData.m_fileOp);
        ReleaseOp(g_scriptManagerData.m_pFileSystem, g_scriptManagerData.m_fileOp);
    }
    if (g_1a7ef00.m_aFramePool)
        operator delete[](g_1a7ef00.m_aFramePool);
    g_1a7ef00.m_aFramePool = NULL;
    ModuleLoader()->sub_0bc5810();
    if (g_scriptManagerData.m_pHeapMem)
        operator delete[](g_scriptManagerData.m_pHeapMem);
    if (g_scriptManagerData.m_pMem630)
        operator delete[](g_scriptManagerData.m_pMem630);
}

// @func 0x00bc1590 sym=_ZN19Unk_ScriptLoadBatchC2Ev
// Default constructor: lists from operator new[].
Unk_ScriptLoadBatch::Unk_ScriptLoadBatch()
{
    m_unloads.m_size = 0;
    m_unloads.m_allocSize = 0x80;
    m_unloads.m_data = (ScriptModule **)operator new[](0x80 * sizeof(ScriptModule *));
    m_loads.m_size = 0;
    m_loads.m_allocSize = 0x600;
    m_loads.m_data = (Unk_ScriptModuleRequest **)operator new[](0x600 * sizeof(Unk_ScriptModuleRequest *));
    m_hasWork = false;
}

// @func 0x00bc15e0 sym=_ZN19Unk_ScriptLoadBatchC2ERK16Unk_AllocContext
// Constructor with an allocator context (context 0: operator new[]).
Unk_ScriptLoadBatch::Unk_ScriptLoadBatch(const Unk_AllocContext &ctx)
{
    m_unloads.m_size = 0;
    m_unloads.m_allocSize = 0x80;
    m_unloads.m_data = NULL;
    if (ctx.field_00) {
        Unk_AllocContext c = ctx;
        m_unloads.m_data = (ScriptModule **)sub_0c811e0(0x80 * sizeof(ScriptModule *), &c);
    } else {
        m_unloads.m_data = (ScriptModule **)operator new[](0x80 * sizeof(ScriptModule *));
    }
    m_loads.m_size = 0;
    m_loads.m_allocSize = 0x600;
    m_loads.m_data = NULL;
    if (ctx.field_00) {
        Unk_AllocContext c = ctx;
        m_loads.m_data = (Unk_ScriptModuleRequest **)sub_0c811e0(0x600 * sizeof(Unk_ScriptModuleRequest *), &c);
    } else {
        m_loads.m_data = (Unk_ScriptModuleRequest **)operator new[](0x600 * sizeof(Unk_ScriptModuleRequest *));
    }
    m_hasWork = false;
}

// @func 0x00bc1680
// GenerateLoadsJob (job name registered by the static initialiser): fills the
// batch.
void GenerateLoadsJob(uint64_t arg)
{
    Unk_ScriptLoadBatch *batch = (Unk_ScriptLoadBatch *)arg;
    batch->m_hasWork = sub_0bc1800(&batch->m_unloads, &batch->m_loads, false);
}

extern Unk_JobHandle *g_1a7ee50;   // counter of the asynchronous GenerateLoadsJob

// @func 0x00bc16a0
// Starts GenerateLoadsJob asynchronously (counter g_1a7ee50).
void sub_0bc16a0(Unk_ScriptLoadBatch *batch)
{
    Unk_JobDesc desc;
    desc.field_00 = GenerateLoadsJob;
    desc.field_08 = (uint64_t)batch;
    for (int i = 0; i < 5; ++i)
        desc.field_10[i] = 0;
    desc.field_38 = 0;
    sub_0c6ad30(&desc, 1, &g_1a7ee50, "", 0, "", 3, 0x3f);
}

// @func 0x00bc1710
// Waits for the job started by 0x0bc16a0.
void sub_0bc1710(void)
{
    if (g_1a7ee50) {
        sub_0c6b090(g_1a7ee50, 0, 0);
        g_1a7ee50 = NULL;
    }
}

// @func 0x00bc1740
// Runs GenerateLoadsJob synchronously.
void sub_0bc1740(Unk_ScriptLoadBatch *batch)
{
    sub_0c6af50(GenerateLoadsJob, batch, 0, "", 0, "");
}

// @func 0x00bc1770
// Unloads every module that is no longer requested.
void sub_0bc1770(void)
{
    ScriptModule *buf[0x80];
    ListArray<ScriptModule *> unloads{};   // zero-filled first: the original stores a zero qword
    unloads.m_allocSize = 0x80;
    unloads.m_data = buf;
    sub_0bc1800(&unloads, NULL, false);
    // Walked by pointer from m_data to m_data + m_size (the original's begin/end loop).
    for (ScriptModule **it = unloads.m_data, **end = unloads.m_data + unloads.m_size; it != end; ++it) {
        sub_0bc71c0(*it);
        sub_0bc7270(*it);
    }
}

static inline ScriptModule *ModuleRingSentinel()
{
    return (ScriptModule *)g_scriptManagerData.m_moduleRing;
}

// @func 0x00bc1800
// GenerateLoads (INFERRED from the job name): loaded modules of contexts
// 8/0x12/0x23 without a request go to `unloads`; requests whose module is not
// loaded go to `loads`.  With checkOnly, returns true at the first such item.
// No lock.  Request ids are collected in a 0x200-entry local list.
bool sub_0bc1800(ListArray<ScriptModule *> *unloads, ListArray<Unk_ScriptModuleRequest *> *loads, bool checkOnly)
{
    uint32_t idBuf[0x200];
    ListArray<uint32_t> ids;
    ids.m_size = 0;
    ids.m_allocSize = 0x200;
    ids.m_data = idBuf;
    for (Unk_ScriptModuleRequest *r = (Unk_ScriptModuleRequest *)RequestSentinel()->m_next;
         r != (Unk_ScriptModuleRequest *)RequestSentinel(); r = r->m_next)
        ids.PushBack(r->m_moduleId);

    ScriptModule *sentinel = ModuleRingSentinel();
    for (ScriptModule *m = sentinel->m_prev; m != sentinel; m = m->m_prev) {
        if (!sub_0bc7320(m))
            continue;
        bool requested = false;
        for (uint32_t i = 0; i < ids.m_size; ++i) {
            if (ids.m_data[i] == m->m_nameId) {
                requested = true;
                break;
            }
        }
        if (requested)
            continue;
        if (checkOnly)
            return true;
        unloads->PushBack(m);
    }

    if (loads || checkOnly) {
        for (Unk_ScriptModuleRequest *r = (Unk_ScriptModuleRequest *)RequestSentinel()->m_next;
             r != (Unk_ScriptModuleRequest *)RequestSentinel(); r = r->m_next) {
            if (sub_0bbb8e0(r->m_moduleId))
                continue;
            if (checkOnly)
                return true;
            loads->PushBack(r);
        }
    }
    return false;
}

static bool g_1a7efa0;   // enables the heap-overflow report in UpdateJob; TU-owned (.bss, direct access only)

// @func 0x00bc1b50
void sub_0bc1b50(void)
{
    g_1a7efa0 = true;
}

extern volatile int64_t g_1a7efc0;   // g_scriptMgrUpdateReentrancy [N]

// @func 0x00bc1b60
// ScriptManagerUpdateJob ("UpdateJob" in its asserts).  Optional reports on
// channel 2 (requested modules; script heap overflow).  While the loader thread
// has a module (+0x61d): wait (optionally sleeping) until it can be joined, then
// take the new module: context 0x23 modules only drop a request reference,
// others are linked into the module ring and the module table; then bound
// (sub_0bc6af0).  Otherwise unload the batch's modules and start the first
// pending load, or compact the DC heap.
void ScriptManagerUpdateJob(uint64_t arg)
{
    Unk_ScriptUpdateJobArgs *args = (Unk_ScriptUpdateJobArgs *)arg;
    RECON_ASSERT(g_1a7efc0 == 0, "g_scriptMgrUpdateReentrancy.Get() == 0LL", kFile, "UpdateJob", 0xb94);
    __atomic_add_fetch(&g_1a7efc0, 1, __ATOMIC_SEQ_CST);

    if (g_scriptManagerData.m_printRequests) {
        sub_0c84610(2);
        sub_0c84640("Requested modules: ");
        Unk_ScriptRingLink *s = RequestSentinel();
        Unk_ScriptModuleRequest *r = (Unk_ScriptModuleRequest *)s->m_next;
        sub_0c84610(2);
        for (uint32_t i = 1; r != (Unk_ScriptModuleRequest *)s; ++i) {
            sub_0c84640("%s%s", "", (i & 3) ? "  " : "\n");
            r = r->m_next;
            s = RequestSentinel();
            sub_0c84610(2);
        }
        sub_0c84640("\n");
    }
    if (g_scriptManagerData.field_24) {
        g_scriptManagerData.field_24 = false;
        for (Unk_ScriptModuleRequest *r = (Unk_ScriptModuleRequest *)RequestSentinel()->m_next;
             r != (Unk_ScriptModuleRequest *)RequestSentinel(); r = r->m_next) {
        }
    }
    if (g_1a7efa0) {
        if (g_scriptManagerData.m_heapOverflow) {
            sub_0c84610(2);
            sub_0c84640("ScriptManager: !!!! modules overflowed script heap: !!!!\n");
        }
        if (g_scriptManagerData.field_25 && !g_scriptManagerData.field_27) {
            ScriptModule *sentinel = ModuleRingSentinel();
            for (ScriptModule *m = sentinel->m_prev; m != sentinel; m = m->m_prev) {
                if (m->m_flags.m_bit2) {
                    sub_0c84610(2);
                    sub_0c84640("           (%6d) %s\n", m->m_allocSize, m->m_name);
                }
            }
        }
        if (g_scriptManagerData.m_heapOverflow) {
            sub_0c84610(2);
            sub_0c84640("ScriptManager: !!!! (the game will crash on retail) !!!!\n");
        }
    }

    ScriptModule::Loader *loader = ModuleLoader();
    if (loader->field_48d) {
        if (g_scriptManagerData.m_loading || !ModuleLoader()->sub_0bc5f20()) {
            if (args->m_sleep)
                sub_0c823f0(1);
        } else {
            loader->sub_0bc5f40();
            loader->sub_0bc5f30();
            RECON_ASSERTF(g_scriptManagerData.field_61b, "g_scriptManagerData.m_moduleLoader.NewModuleReady()",
                          kFile, "UpdateJob", 0xbeb, "Script module '%s' failed to load!", loader->m_name);
            if (g_scriptManagerData.field_61b) {
                ScriptModule *m = ModuleLoader()->sub_0bc5f50();
                RECON_ASSERT(m != NULL, "pModule != NULL", kFile, "UpdateJob", 0xbef);
                if (m->m_allocCtx == 0x23) {
                    Unk_ScriptModuleRequest *req = FindRequest(m->m_nameId);
                    if (req && --req->m_refCount == 0) {
                        Unk_ScriptModuleRequestLists *lists = g_scriptManagerData.m_pRequests;
                        Unk_ScriptModuleRequest *next = req->m_next;
                        next->m_prev = req->m_prev;
                        req->m_prev->m_next = next;
                        req->m_next = NULL;
                        req->m_prev = NULL;
                        req->m_prev = (Unk_ScriptModuleRequest *)lists->m_free.m_prev;
                        req->m_next = (Unk_ScriptModuleRequest *)&lists->m_free;
                        lists->m_free.m_prev = req;
                        req->m_prev->m_next = req;
                    }
                } else {
                    ScriptModule *after = ModuleRingSentinel()->m_next;
                    m->m_prev = after->m_prev;
                    m->m_next = after;
                    after->m_prev->m_next = m;
                    m->m_next->m_prev = m;
                    uint32_t id = m->m_nameId;
                    ScriptModule *value = m;
                    SM_LOCK();
                    g_scriptManagerData.m_modules.Insert(id, value, 0);
                    SM_UNLOCK();
                }
                sub_0bc6af0(m);
            }
            ModuleLoader()->sub_0bc6190();
        }
    } else {
        Unk_ScriptLoadBatch *batch = args->m_pBatch;
        for (ScriptModule **p = batch->m_unloads.m_data; p != batch->m_unloads.m_data + batch->m_unloads.m_size; ++p) {
            sub_0bc71c0(*p);
            sub_0bc7270(*p);
        }
        batch = args->m_pBatch;
        if (batch->m_unloads.m_size == 0 && batch->m_loads.m_size != 0) {
            Unk_ScriptModuleRequest *req = batch->m_loads.m_data[0];
            Unk_ScriptModuleInfo *info = LookupInfo(req->m_moduleId);
            RECON_ASSERTF(info, "pInfo", kFile, "UpdateJob", 0xc23, "Error: unknown module requested '%s'\n", "");
            ModuleLoader()->Start(req, info);
        } else {
            CompactDcHeap();
        }
    }
    __atomic_sub_fetch(&g_1a7efc0, 1, __ATOMIC_SEQ_CST);
}

// ScriptManagerUpdateJob arguments for 0x0bc2260: batch at 0x1a7efa8, sleep flag at 0x1a7efb0
// (+8), passed to the job by address.  TU-owned (.bss): written directly ([rip + g]).
static Unk_ScriptUpdateJobArgs g_1a7efa8;

// @func 0x00bc2260
// Starts ScriptManagerUpdateJob asynchronously with the static argument block.
void sub_0bc2260(Unk_JobHandle **outHandle, Unk_ScriptLoadBatch *batch, bool sleep)
{
    g_1a7efa8.m_pBatch = batch;
    g_1a7efa8.m_sleep = sleep;
    Unk_JobDesc desc;
    desc.field_00 = ScriptManagerUpdateJob;
    desc.field_08 = (uint64_t)&g_1a7efa8;
    // INFERRED: field_10..field_38 cleared as one 0x30-byte block (two unaligned ymm zero
    // stores over +0x10..+0x40), then field_38 set.
    __builtin_memset(desc.field_10, 0, sizeof(desc.field_10) + sizeof(desc.field_38));
    desc.field_38 = 0x10;
    sub_0c6ad30(&desc, 1, outHandle, "", 0, "", 3, 0x3f);
}

// @func 0x00bc22f0
void sub_0bc22f0(void)
{
}

// @func 0x00bc2300
// Called by TU 1373 symbol registration (sub_0bc4f00 / sub_0bc4fa0); empty.
void sub_0bc2300(void)
{
}

// @func 0x00bc2310
// Called by GameFramePostRenderUpdate; empty.
void sub_0bc2310(void)
{
}

// @func 0x00bc2320
// Allocator context of a heap id: SID("debug") -> 8 (never loaded),
// 0x1aa8a79b (SID UNRESOLVED) -> 0xb, otherwise 0x12.
Unk_AllocContext *sub_0bc2320(Unk_AllocContext *out, uint32_t heapId)
{
    switch (heapId) {
    case 0xa4ddded4:
        out->field_00 = 8;
        return out;
    case 0x1aa8a79b:
        out->field_00 = 0xb;
        return out;
    default:
        out->field_00 = 0x12;
        return out;
    }
}

// @func 0x00bc2350
// ProcessModuleArray (name from its assert, line 0xcb8): each entry whose
// condition lambda is absent or true is requested (add) or released (!add);
// SID("none") entries recurse into a nested array.  The info of every named
// entry gets the entry as its condition holder (+0x50).
void ProcessModuleArray(const Unk_ScriptModuleArray *array, bool add)
{
    for (int64_t i = 0; i < array->m_count; ++i) {
        Unk_ScriptModuleArrayEntry *entries = array->m_entries;
        uint32_t id = entries[i].m_moduleId;
        if (id != 0xf114b39d) {   // SID("none")
            Unk_ScriptModuleInfo *info = LookupInfo(id);
            RECON_ASSERTF(info, "pInfo", kFile, "ProcessModuleArray", 0xcb8,
                          "ScriptManager: request for unknown module '%s'", "");
            info->m_pCondition = &array->m_entries[i];
        }
        const Unk_ScriptLambda *cond = entries[i].m_pCondition;
        if (cond && EvalEx(cond, 0, NULL).m_i32 == 0)
            continue;
        if (entries[i].m_moduleId == 0xf114b39d) {
            ProcessModuleArray(entries[i].m_pNested, add);
        } else if (!add) {
            sub_0bbe3d0(entries[i].m_moduleId, false);
        } else {
            Unk_AllocContext ctx;
            sub_0bc2320(&ctx, entries[i].m_heapId);
            AddModuleRequest(entries[i].m_moduleId, &ctx, entries[i].m_flag);
        }
    }
}

// LookupPointerInModule (0xbc4cd0) / sub_0bc4d50: declared in unk/script.h
extern bool g_1a7f6e6;   // set while the startup modules load (module flag bit 3)

static inline bool StartupPending()
{
    return (FindRequest(0x64bc6080) && !sub_0bbb8e0(0x64bc6080)) || g_scriptManagerData.m_loading ||
           sub_0bc1800(NULL, NULL, true);
}

// @func 0x00bc25c0
// Loads the "startup" module (context 0x12) and waits; then requests its
// "*module-array*" and the array named 0x7576132e (SID UNRESOLVED) and waits
// again.  Nothing when quitting.
void sub_0bc25c0(void)
{
    if (sub_09b32f0())
        return;
    g_1a7f6e6 = true;
    Unk_AllocContext ctx = { 0x12 };
    AddModuleRequest(0x64bc6080, &ctx, false);   // SID("startup")
    do {
        PumpLoads(true);
    } while (StartupPending() && !sub_09b32f0());
    if (!sub_09b32f0()) {
        ProcessModuleArray((const Unk_ScriptModuleArray *)LookupPointerInModule(0x940cef39, 0x64bc6080), true);   // SID("*module-array*")
        const Unk_ScriptModuleArray *extra = (const Unk_ScriptModuleArray *)sub_0bc4d50(0x7576132e, 0x64bc6080, NULL);
        if (extra)
            ProcessModuleArray(extra, true);
        do {
            PumpLoads(true);
        } while (StartupPending() && !sub_09b32f0());
    }
    g_1a7f6e6 = false;
}

// {string, string id} pair.
struct Unk_NamedId
{
    const char *m_name;
    uint32_t    m_id;
};

// @func 0x00bc2900
// {*p, StringToStringId(*p)}.
Unk_NamedId sub_0bc2900(const char *const *p)
{
    Unk_NamedId r;
    r.m_name = *p;
    r.m_id = StringToStringId(*p, true);
    return r;
}

// @func 0x00bc2930
// $script::reload-module (registered name): reload with context 0x12.
Unk_ScriptValue sub_0bc2930(int, Unk_ScriptValue *argv, const void *)
{
    uint32_t id = argv[0].m_u32;
    Unk_AllocContext ctx = { 0x12 };
    Unk_ScriptValue r;
    r.m_i64 = sub_0bbf200(id, &ctx);
    return r;
}

// @func 0x00bc2960
// $script::reload-demand-loaded: 0x0bbf670 with context 0x12.
Unk_ScriptValue sub_0bc2960(int, Unk_ScriptValue *argv, const void *)
{
    const Unk_ScriptIdPtrArray *ids = (const Unk_ScriptIdPtrArray *)argv[0].m_ptr;
    Unk_AllocContext ctx = { 0x12 };
    Unk_ScriptValue r;
    r.m_i64 = sub_0bbf670(ids, &ctx);
    return r;
}

// Directory entry filled by sub_0a484d0 (INFERRED: read next directory entry).
struct Unk_DirEntry
{
    uint64_t m_size;          // +0x00
    uint32_t field_08;
    uint16_t m_nameOffset;    // +0x0c
    char     m_name[0x10a];   // +0x0e name at m_name + m_nameOffset
};
// Directory list node (operator new, 0x418 bytes; never freed).
struct Unk_DirNode
{
    Unk_DirNode *m_next;
    Unk_DirNode *m_prev;
    char         m_path[0x400];
    int32_t      m_len;          // strlen + 1
};
extern uint8_t g_1743038[];      // file system object (file-system-fios2.cpp)
int  OpenDirectorySync(void *fs, const char *path, uint32_t *handle);   // 0x0a48350
int  sub_0a484d0(void *fs, uint32_t handle, Unk_DirEntry *entry);       // > 0: end
int  sub_0a48470(void *fs, uint32_t handle);                            // close directory
bool sub_0a4eae0(const char *path, int a1);                             // is directory [I]

static inline void PushDir(Unk_DirNode *sentinel, const char *path)
{
    Unk_DirNode *n = (Unk_DirNode *)operator new(sizeof(Unk_DirNode));
    n->m_next = NULL;
    n->m_prev = NULL;
    int32_t len = (int32_t)strlen(path) + 1;
    strncpy(n->m_path, path, (uint32_t)len);
    n->m_len = len;
    Unk_DirNode *tail = sentinel->m_prev;
    n->m_next = tail->m_next;
    n->m_prev = tail;
    tail->m_next->m_prev = n;
    n->m_prev->m_next = n;
}

// @func 0x00bc2990
// $script::dc:scan-particle-directories: walks "<root>/dc1/particles"
// recursively (allocator context 8) and adds a module info for every "*.bin"
// whose id ("particles/<rel path>" without extension) is unknown.
Unk_ScriptValue sub_0bc2990(int, Unk_ScriptValue *, const void *)
{
    Unk_DirNode sentinel;
    sentinel.m_next = &sentinel;
    sentinel.m_prev = &sentinel;
    char root[0x400];
    sub_037d320(root, "%s/dc%u/particles", (const char *)(g_scriptManagerData.m_pConfig + 0x1dd8), 1);
    size_t rootLen = strlen(root);
    Unk_AllocContext ctx = { 8 };
    PushAllocator(&ctx, "", 0, "");
    char full[0x200];
    PushDir(&sentinel, root);
    for (Unk_DirNode *dir = sentinel.m_next; dir != &sentinel; dir = dir->m_next) {
        uint32_t handle;
        OpenDirectorySync(g_1743038, dir->m_path, &handle);
        Unk_DirEntry entry;
        while (sub_0a484d0(g_scriptManagerData.m_pFileSystem, handle, &entry) <= 0) {
            snprintf(full, sizeof(full), "%s/%s", dir->m_path, entry.m_name + entry.m_nameOffset);
            if (sub_0a4eae0(full, 0)) {
                PushDir(&sentinel, full);
                continue;
            }
            char *ext = full + strlen(full) - 4;
            if (strncasecmp(ext, ".bin", 4) != 0)
                continue;
            *ext = 0;
            const char *rel = full + (int32_t)(rootLen - 9);
            uint32_t sid = StringToStringId(rel, true);
            SM_LOCK();
            auto it = g_scriptManagerData.m_moduleInfos.Find(sid);
            bool known = it.node != g_scriptManagerData.m_moduleInfos.EndNode() && it.node->value != NULL;
            SM_UNLOCK();
            if (known)
                continue;
            char *name = (char *)operator new[](strlen(rel) + 1);
            strcpy(name, rel);
            uint64_t size = entry.m_size;
            Unk_ScriptModuleInfo *info = (Unk_ScriptModuleInfo *)operator new(sizeof(Unk_ScriptModuleInfo));
            memset(info, 0, sizeof(*info));
            info->m_name = name;
            info->m_id = StringToStringId(name, true);
            info->m_fileSize = size;
            SM_LOCK();
            Unk_ScriptRingLink *ring = &g_scriptManagerData.m_infoRing;
            Unk_ScriptModuleInfo *tail = (Unk_ScriptModuleInfo *)ring->m_prev;
            info->m_next = tail->m_next;
            info->m_prev = tail;
            tail->m_next->m_prev = info;
            info->m_prev->m_next = info;
            Unk_ScriptModuleInfo *value = info;
            g_scriptManagerData.m_moduleInfos.Insert(info->m_id, value, 1);
            SM_UNLOCK();
        }
        sub_0a48470(g_1743038, handle);
    }
    PopAllocator();
    Unk_ScriptValue r;
    r.m_i64 = 0;
    return r;
}

// @func 0x00bc2e10
// $script::reload-particle-module: scans the particle directories first when
// the module is not loaded, then reloads it with context 8.
Unk_ScriptValue sub_0bc2e10(int argc, Unk_ScriptValue *argv, const void *self)
{
    uint32_t id = argv[0].m_u32;
    if (!sub_0bbb8e0(id))
        sub_0bc2990(argc, argv, self);
    Unk_AllocContext ctx = { 8 };
    Unk_ScriptValue r;
    r.m_i64 = sub_0bbf200(id, &ctx);
    return r;
}

void sub_0bc4f00(uint32_t nameId, const uint64_t *pValue);   // TU 1373: register a symbol value

// @func 0x00bc2e50
// $script::import-value: registers argv[1] under the id argv[0], then notifies
// the observers (type id = the u32 before the value, context 8).
Unk_ScriptValue sub_0bc2e50(int, Unk_ScriptValue *argv, const void *)
{
    uint32_t id = argv[0].m_u32;
    uint64_t value = argv[1].m_u64;
    sub_0bc4f00(id, &argv[1].m_u64);
    Unk_ScriptObserverArg arg;
    arg.m_value = 8;
    sub_0bbafd0(0, id, *(const uint32_t *)(value - 4), value, 0, arg);
    Unk_ScriptValue r;
    r.m_i64 = 1;
    return r;
}

void sub_0be03b0(void);   // render-settings.cpp: reset

// @func 0x00bc2ea0
// $script::render-settings-reset.
Unk_ScriptValue sub_0bc2ea0(int, Unk_ScriptValue *, const void *)
{
    sub_0be03b0();
    Unk_ScriptValue r;
    r.m_i64 = 1;
    return r;
}

// @func 0x00bc2eb0
// ValidateDcHashTable (name from its asserts): the table and its arrays, and
// every data pointer, lie within [lowerBound, upperBound).
void ValidateDcHashTable(const Unk_DcHashTable *pHash, uintptr_t lowerBound, uintptr_t upperBound)
{
    uintptr_t hash = (uintptr_t)pHash;
    if (!hash)
        return;
    RECON_ASSERT(hash >= lowerBound && hash < upperBound, "hash == 0 || hash >= lowerBound && hash < upperBound",
                 kFile, "ValidateDcHashTable", 0xd94);
    uintptr_t keys = (uintptr_t)pHash->m_keys;
    uintptr_t data = (uintptr_t)pHash->m_data;
    RECON_ASSERT(keys == 0 || (keys >= lowerBound && keys < upperBound),
                 "keys == 0 || keys >= lowerBound && keys < upperBound", kFile, "ValidateDcHashTable", 0xd9a);
    RECON_ASSERT(data == 0 || (data >= lowerBound && data < upperBound),
                 "data == 0 || data >= lowerBound && data < upperBound", kFile, "ValidateDcHashTable", 0xd9b);
    if (pHash->m_count == 0)
        return;
    RECON_ASSERT(pHash->m_data != NULL, "pHash->m_count == 0 || pHash->m_data != NULL", kFile,
                 "ValidateDcHashTable", 0xd9d);
    for (int32_t i = 0; i < (int32_t)pHash->m_count; ++i) {
        uintptr_t ptr = (uintptr_t)pHash->m_data[i];
        RECON_ASSERT(ptr == 0 || (ptr >= lowerBound && ptr < upperBound),
                     "ptr == 0 || ptr >= lowerBound && ptr < upperBound", kFile, "ValidateDcHashTable", 0xda3);
    }
}

// @func 0x00bc3070
// Print on message channel 0x16.
void sub_0bc3070(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    Unk_MsgOutput *out = sub_0c845c0(0x16);
    out->vtbl->slot_30(out, fmt, args, NULL);
}

// Out-of-line hash-table instantiations (the image has one copy per value type).
// @func 0x00bc0710 sym=_ZN13Unk_HashTableIjPvE4InitEiPKcjS3_
template void Unk_HashTable<uint32_t, void *>::Init(int32_t, const char *, uint32_t, const char *);
// @func 0x00bc13c0 sym=_ZN13Unk_HashTableIjP20Unk_ScriptModuleInfoE4InitEiPKcjS4_
template void Unk_HashTable<uint32_t, Unk_ScriptModuleInfo *>::Init(int32_t, const char *, uint32_t, const char *);
// @func 0x00bc3130 sym=_ZN13Unk_HashTableIjP20Unk_ScriptModuleInfoE6InsertEjRKS1_i
template Unk_HashTable<uint32_t, Unk_ScriptModuleInfo *>::Iter
Unk_HashTable<uint32_t, Unk_ScriptModuleInfo *>::Insert(uint32_t, Unk_ScriptModuleInfo *const &, int);
// @func 0x00bc32b0 sym=_ZN13Unk_HashTableIjP18Unk_ScriptObserverE6InsertEjRKS1_i
template Unk_HashTable<uint32_t, Unk_ScriptObserver *>::Iter
Unk_HashTable<uint32_t, Unk_ScriptObserver *>::Insert(uint32_t, Unk_ScriptObserver *const &, int);
// @func 0x00bc3430 sym=_ZN13Unk_HashTableIjP12ScriptModuleE6InsertEjRKS1_i
template Unk_HashTable<uint32_t, ScriptModule *>::Iter
Unk_HashTable<uint32_t, ScriptModule *>::Insert(uint32_t, ScriptModule *const &, int);
// @func 0x00bc35b0 sym=_ZN13Unk_HashTableIjP26Unk_ScriptModuleCollectionE6InsertEjRKS1_i
template Unk_HashTable<uint32_t, Unk_ScriptModuleCollection *>::Iter
Unk_HashTable<uint32_t, Unk_ScriptModuleCollection *>::Insert(uint32_t, Unk_ScriptModuleCollection *const &, int);

// Native registration records (Unk_ScriptNativeRecord, 0x18 bytes each).
extern Unk_ScriptNativeRecord g_1a7efe8, g_1a7f000, g_1a7f018, g_1a7f030, g_1a7f048, g_1a7f060;
extern Unk_JobNameRecord      g_1a7ef88, g_1a7efd0;
extern uint8_t                g_1a7ef70[];   // console command record ("dc")
static Unk_SpinLock           g_1a7ef50;     // lock next to the frame pool; TU-owned (xchg [rip + g])
// Register console command; same prototype as unk/ndlib-io.h (rdx -> record +0x28,
// rcx -> +0x30, r8b -> +0x38 [V 0x9adac8]).  This caller fills +0x30, not +0x28.
typedef void (*Unk_CmdHandler)(void);
void sub_09ada40(void *rec, const char *name, Unk_CmdHandler handler, void *arg, bool flag);
void sub_09c9810(uint32_t *out, int a1);                                         // anim-snapshot-node-blend.cpp [I]

#define RECON_REGISTER_NATIVE(rec, name, func)                   \
    do {                                                          \
        Unk_ScriptNativeFn fn_ = (func);                          \
        sub_0bc3b70(&(rec), &fn_, StringToStringId((name), true)); \
    } while (0)

// @func 0x00bc3730
// Static initialiser of the TU: locks, observer table and global observer
// (this file, line 0x57), frame pool, the "dc" console command, the two job
// names and six natives.
void sub_0bc3730(void)
{
    Unk_SpinLockRelease(&g_1a7ee60.m_word);
    g_1a7ee80.m_numBuckets = 0;
    g_1a7ee80.m_initialized = false;
    *(uint64_t *)((uint8_t *)&g_1a7ee60 + 0x10) = 0;
    g_1a7ee80.m_buckets = NULL;
    g_1a7ee80.m_pDeadList = NULL;
    uint32_t key;
    sub_09c9810(&key, 0);
    new (&g_1a7eec8) Unk_ScriptObserver(kFile, 0x57, "", key);
    g_1a7ef00.m_used = 0;
    g_1a7ef00.m_peak = 0;
    g_1a7ef00.m_aFramePool = NULL;
    g_1a7ef00.m_pFree = NULL;
    Unk_SpinLockRelease(&g_1a7ef00.m_lock.m_word);
    *(uint64_t *)((uint8_t *)&g_1a7ef00 + 0x30) = 0;
    Unk_SpinLockRelease(&g_1a7ef50.m_word);
    *(uint64_t *)((uint8_t *)&g_1a7ef50 + 0x10) = 0;
    sub_09ada40(g_1a7ef70, "dc", NULL, (void *)sub_0bbfb10, true);   // rdx = 0, rcx = fn [V 0xbc37c2]
    sub_0002570(&g_1a7ef88, "GenerateLoadsJob", GenerateLoadsJob);
    Unk_SpinLockRelease(&g_1a7efc0);
    sub_0002570(&g_1a7efd0, "ScriptManagerUpdateJob", ScriptManagerUpdateJob);
    RECON_REGISTER_NATIVE(g_1a7efe8, "reload-module", sub_0bc2930);
    RECON_REGISTER_NATIVE(g_1a7f000, "reload-demand-loaded", sub_0bc2960);
    RECON_REGISTER_NATIVE(g_1a7f018, "dc:scan-particle-directories", sub_0bc2990);
    RECON_REGISTER_NATIVE(g_1a7f030, "reload-particle-module", sub_0bc2e10);
    RECON_REGISTER_NATIVE(g_1a7f048, "import-value", sub_0bc2e50);
    RECON_REGISTER_NATIVE(g_1a7f060, "render-settings-reset", sub_0bc2ea0);
}

namespace ScriptIndex1372 {
struct Ids { int32_t count; uint32_t* values; };
struct Item {
    const char* name;
    uint32_t id;
    uint32_t pad;
    int32_t size;
    Ids *deps,*symbols;
};
struct Index { int32_t count; Item* items; };
static Unk_ScriptModuleInfo* create(const Item& entry,bool primary,bool flag) {
    Unk_AllocContext c;
    c.field_00=8;
    auto info=primary ? new Unk_ScriptModuleInfo : (Unk_ScriptModuleInfo*)sub_0c81190(0x60,&c);
    info->m_next=info->m_prev=nullptr;
    info->m_name=entry.name;
    info->m_id=entry.id;
    info->m_fileSize=entry.size;
    info->m_pDeps=entry.deps->values;
    info->m_numDeps=entry.deps->count;
    info->m_symbolIds=entry.symbols->values;
    info->m_numSymbols=entry.symbols->count;
    info->m_pModule=nullptr;
    info->m_pCondition=nullptr;
    info->m_loadCount=0;
    info->field_5c=false;
    info->field_5d=flag;
    info->m_statOnLoad=false;
    return info;
}
static void link(Unk_ScriptModuleInfo* info) {
    auto tail=(Unk_ScriptModuleInfo*)g_scriptManagerData.m_infoRing.m_prev;
    info->m_next=tail->m_next;
    info->m_prev=tail;
    info->m_next->m_prev=info;
    tail->m_next=info;
    g_scriptManagerData.m_moduleInfos.Insert(info->m_id,info,1);
}
}
// InitializeModuleIndex

// @func 0x00bc0870
void sub_0bc0870() {
    using namespace ScriptIndex1372;
    auto& data=g_scriptManagerData;
    int mode=*(int*)(data.m_pConfig+0x2e38);
    Index *a=nullptr,*b=nullptr;
    Unk_AllocContext ctx;
    if (mode!=3) {
        ctx.field_00=42;
        if (mode!=2) a=(Index*)sub_0bc11e0(true,mode!=0,&ctx);
        if (mode!=0) {
            if (mode!=2) ctx.field_00=8;
            b=(Index*)sub_0bc11e0(false,mode!=2,&ctx);
        }
    }
    mode=*(int*)(data.m_pConfig+0x2e38);
    bool primaryFlag=mode!=2;
    Index* primary=a;
    Index* extra=b;
    if (mode==2) { primary=b; extra=nullptr; }
    else if (!mode) extra=nullptr;
    else if (!b) { primary=nullptr; extra=a; primaryFlag=false; }

    int count=primary ? primary->count : 0;
    int maxCount=extra && extra->count>count ? extra->count : count;
    *(int*)&data.m_moduleRing[0]=maxCount;
    unsigned slots=maxCount+5;
    uint64_t required=count*sizeof(Unk_ScriptModuleInfo)+slots*sizeof(Unk_ScriptModuleRequest)
                      +Unk_ScriptModuleTable::AllocSize(slots);
    uint64_t size=sub_0c7d010(0x68);
    RECON_ASSERTF(required<=size,"size <= scriptInfosAllocSize",kFile,"InitializeModuleIndex",2659,
                  "Out of memory for script module info -- increase ALLOCATION_SCRIPT_INFOS. %i required",int(required));
    auto mem=new uint8_t[size];
    AllocatorHeap heap(nullptr);
    heap.sub_0c7ec20(mem,size);
    PushAllocator((Unk_Allocator*)&heap,"",0,"");
    if (primary) {
        SM_LOCK();
        for (int i=0;i<primary->count;++i)
            link(create(primary->items[i],true,primaryFlag));
        SM_UNLOCK();
    }
    if (extra) {
        for (int i=0;i<extra->count;++i) {
            auto& e=extra->items[i];
            bool duplicate=false;
            if (primary) {
                for (int j=0;j<primary->count;++j)
                    if (primary->items[j].id==e.id) { duplicate=true; break; }
            }
            if (duplicate) continue;
            auto info=create(e,false,!primaryFlag);
            SM_LOCK();
            link(info);
            SM_UNLOCK();
        }
    }
    SM_LOCK();
    auto lists=new Unk_ScriptModuleRequestLists{};
    lists->m_active.m_next=lists->m_active.m_prev=&lists->m_active;
    auto requests=new Unk_ScriptModuleRequest[slots]{};
    *(Unk_ScriptModuleRequest**)lists->pad_10=requests;
    *(uint32_t*)(lists->pad_10+8)=slots;
    auto sentinel=(Unk_ScriptModuleRequest*)&lists->m_free;
    for (unsigned i=0;i<slots;++i) {
        requests[i].m_prev=i ? requests+i-1 : sentinel;
        requests[i].m_next=i+1<slots ? requests+i+1 : sentinel;
    }
    lists->m_free.m_next=requests;
    lists->m_free.m_prev=requests+slots-1;
    data.m_pRequests=lists;
    data.m_modules.Init(slots,"",0,"");
    data.m_collections.Init(4,"",0,"");
    SM_UNLOCK();
    PopAllocator();
}

#include <math.h>
#include <x86intrin.h>
void sub_0bedd70(const char*,...);

// The debug dispatch table precedes the execution table. It inspects
// register values before the destination is overwritten.
static void TraceInstruction(Unk_ScriptStackFrame* frame,const Unk_ScriptInstruction& instr) {
    auto regs=frame->m_regs;
    auto pool=frame->m_pLambda->m_constants;
    unsigned d=instr.m_dst,a=instr.m_a,b=instr.m_b;
    switch (instr.m_op) {
    case 0x00: sub_0bc3070("%p:%3u - DC::kScriptCodeReturn\n",frame,frame->m_pc); break;
    case 0x01: sub_0bc3070("%p:%3u - IADD %u, %u(%d) %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x02: sub_0bc3070("%p:%3u - ISUB %u, %u(%d) %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x03: sub_0bc3070("%p:%3u - IMUL %u, %u(%d) %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x04: sub_0bc3070("%p:%3u - IDIV %u, %u(%d) %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x05: sub_0bc3070("%p:%3u - FADD %u, %u(%.3f) %u(%.3f)\n",frame,frame->m_pc,d,a,regs[a].m_float,b,regs[b].m_float); break;
    case 0x06: sub_0bc3070("%p:%3u - FSUB %u, %u(%.3f) %u(%.3f)\n",frame,frame->m_pc,d,a,regs[a].m_float,b,regs[b].m_float); break;
    case 0x07: sub_0bc3070("%p:%3u - FMUL %u, %u(%.3f) %u(%.3f)\n",frame,frame->m_pc,d,a,regs[a].m_float,b,regs[b].m_float); break;
    case 0x08: sub_0bc3070("%p:%3u - FDIV %u, %u(%.3f) %u(%.3f)\n",frame,frame->m_pc,d,a,regs[a].m_float,b,regs[b].m_float); break;
    case 0x09: sub_0bc3070("%p:%3u - LoadStaticInt %u, %d\n",frame,frame->m_pc,d,int(pool[regs[a].m_i32])); break;
    case 0x0a: sub_0bc3070("%p:%3u - LoadStaticFloat %u, %.2f\n",frame,frame->m_pc,d,*(const float*)&pool[regs[a].m_i32]); break;
    case 0x0b: sub_0bc3070("%p:%3u - LoadStaticPointer %u, %010llX\n",frame,frame->m_pc,d,pool[regs[a].m_i32]); break;
    case 0x0c: sub_0bc3070("%p:%3u - LoadImm %u, %d\n",frame,frame->m_pc,d,(b<<8)|a); break;
    case 0x0d: sub_0bc3070("%p:%3u - LoadInt %u, %u\n",frame,frame->m_pc,d,*(uint32_t*)regs[a].m_ptr); break;
    case 0x0e: sub_0bc3070("%p:%3u - LoadFloat %u, %.2f\n",frame,frame->m_pc,d,*(float*)regs[a].m_ptr); break;
    case 0x0f: sub_0bc3070("%p:%3u - LoadPointer %u, %010llX\n",frame,frame->m_pc,d,*(uint64_t*)regs[a].m_ptr); break;
    case 0x10: sub_0bc3070("%p:%3u - DC::kScriptCodeStoreInteger\n",frame,frame->m_pc); break;
    case 0x11: sub_0bc3070("%p:%3u - DC::kScriptCodeStoreFloat\n",frame,frame->m_pc); break;
    case 0x12: sub_0bc3070("%p:%3u - DC::kScriptCodeStorePointer\n",frame,frame->m_pc); break;
    case 0x13: sub_0bc3070("%p:%3u - Lookup[I/F/P] %d %s\n",frame,frame->m_pc,d,""); break;
    case 0x14: sub_0bc3070("%p:%3u - Lookup[I/F/P] %d %s\n",frame,frame->m_pc,d,""); break;
    case 0x15: sub_0bc3070("%p:%3u - Lookup[I/F/P] %d %s\n",frame,frame->m_pc,d,""); break;
    case 0x16: sub_0bc3070("%p:%3u - DC::kScriptCodeMoveInteger\n",frame,frame->m_pc); break;
    case 0x17: sub_0bc3070("%p:%3u - DC::kScriptCodeMoveFloat\n",frame,frame->m_pc); break;
    case 0x18: sub_0bc3070("%p:%3u - DC::kScriptCodeMovePointer\n",frame,frame->m_pc); break;
    case 0x19: sub_0bc3070("%p:%3u - DC::kScriptCodeCastInteger\n",frame,frame->m_pc); break;
    case 0x1a: sub_0bc3070("%p:%3u - DC::kScriptCodeCastFloat\n",frame,frame->m_pc); break;
    case 0x1b: sub_0bc3070("%p:%3u - DC::kScriptCodeCall\n",frame,frame->m_pc); break;
    case 0x1c: sub_0bc3070("%p:%3u - DC::kScriptCodeCallFf\n",frame,frame->m_pc); break;
    case 0x1d: sub_0bc3070("%p:%3u - EQUAL %u, %u(%d), %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x1e: sub_0bc3070("%p:%3u - GT %u, %u(%d), %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x1f: sub_0bc3070("%p:%3u - GTE %u, %u(%d), %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x20: sub_0bc3070("%p:%3u - LT %u, %u(%d), %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x21: sub_0bc3070("%p:%3u - LTE %u, %u(%d), %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x22: sub_0bc3070("%p:%3u - EQUAL %u, %u(%.2f), %u(%.2f)\n",frame,frame->m_pc,d,a,regs[a].m_float,b,regs[b].m_float); break;
    case 0x23: sub_0bc3070("%p:%3u - GT %u, %u(%.2f), %u(%.2f)\n",frame,frame->m_pc,d,a,regs[a].m_float,b,regs[b].m_float); break;
    case 0x24: sub_0bc3070("%p:%3u - GTE %u, %u(%.2f), %u(%.2f)\n",frame,frame->m_pc,d,a,regs[a].m_float,b,regs[b].m_float); break;
    case 0x25: sub_0bc3070("%p:%3u - LT %u, %u(%.2f), %u(%.2f)\n",frame,frame->m_pc,d,a,regs[a].m_float,b,regs[b].m_float); break;
    case 0x26: sub_0bc3070("%p:%3u - LTE %u, %u(%.2f), %u(%.2f)\n",frame,frame->m_pc,d,a,regs[a].m_float,b,regs[b].m_float); break;
    case 0x27: sub_0bc3070("%p:%3u - IMOD %u, %u(%d) %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x28: sub_0bc3070("%p:%3u - FMOD %u, %u(%.3f) %u(%.3f)\n",frame,frame->m_pc,d,a,regs[a].m_float,b,regs[b].m_float); break;
    case 0x29: sub_0bc3070("%p:%3u - IABS %u, %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32); break;
    case 0x2a: sub_0bc3070("%p:%3u - FABS %u, %u(%.3f)\n",frame,frame->m_pc,d,a,regs[a].m_float); break;
    case 0x2b: sub_0bc3070("%p:%3u - UNKNOWN OPCODE\n",frame,frame->m_pc); break;
    case 0x2c: sub_0bc3070("%p:%3u - UNKNOWN OPCODE\n",frame,frame->m_pc); break;
    case 0x2d: sub_0bc3070("%p:%3u - Branch %u\n",frame,frame->m_pc,(b<<8)|d); break;
    case 0x2e: sub_0bc3070("%p:%3u - Branch IF(%d) %u\n",frame,frame->m_pc,regs[a].m_i32,(b<<8)|d); break;
    case 0x2f: sub_0bc3070("%p:%3u - Branch IF NOT(%d) %u\n",frame,frame->m_pc,regs[a].m_i32,(b<<8)|d); break;
    case 0x30: sub_0bc3070("%p:%3u - NOT(logic) %u, %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32); break;
    case 0x31: sub_0bc3070("%p:%3u - AND(bitwise) %u, %u(%d), %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x32: sub_0bc3070("%p:%3u - NOT(bitwise) %u, %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32); break;
    case 0x33: sub_0bc3070("%p:%3u - OR(bitwise) %u, %u(%d), %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x34: sub_0bc3070("%p:%3u - XOR(bitwise) %u, %u(%d), %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x35: sub_0bc3070("%p:%3u - NOR(bitwise) %u, %u(%d), %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x36: sub_0bc3070("%p:%3u - AND(logic) %u, %u(%d), %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x37: sub_0bc3070("%p:%3u - OR(logic) %u, %u(%d), %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x38: sub_0bc3070("%p:%3u - INEG %u, %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32); break;
    case 0x39: sub_0bc3070("%p:%3u - FNEG %u, %u(%.3f)\n",frame,frame->m_pc,d,a,regs[a].m_float); break;
    case 0x3a: sub_0bc3070("%p:%3u - LoadParamCnt %u, %d\n",frame,frame->m_pc,d,frame->m_argc); break;
    case 0x3b: sub_0bc3070("%p:%3u - IADDIMM %u, %u(%d) %u\n",frame,frame->m_pc,d,a,regs[a].m_i32,b); break;
    case 0x3c: sub_0bc3070("%p:%3u - ISUBIMM %u, %u(%d) %u\n",frame,frame->m_pc,d,a,regs[a].m_i32,b); break;
    case 0x3d: sub_0bc3070("%p:%3u - IMULIMM %u, %u(%d) %u\n",frame,frame->m_pc,d,a,regs[a].m_i32,b); break;
    case 0x3e: sub_0bc3070("%p:%3u - IDIVIMM %u, %u(%d) %u\n",frame,frame->m_pc,d,a,regs[a].m_i32,b); break;
    case 0x3f: sub_0bc3070("%p:%3u - LoadStaticI32Imm %u, %d (%s)\n",frame,frame->m_pc,d,int(pool[a]),""); break;
    case 0x40: sub_0bc3070("%p:%3u - LoadStaticFloatImm %u, %.2f\n",frame,frame->m_pc,d,*(const float*)&pool[a]); break;
    case 0x41: sub_0bc3070("%p:%3u - LoadStaticPointerImm %u, %010llX\n",frame,frame->m_pc,d,pool[a]); break;
    case 0x42: sub_0bc3070("%p:%3u - IASH %u, %u(%d) %u(%d)\n",frame,frame->m_pc,d,a,regs[a].m_i32,b,regs[b].m_i32); break;
    case 0x43: sub_0bc3070("%p:%3u - MOVE %d %d(%p)\n",frame,frame->m_pc,d,a,regs[a].m_ptr); break;
    case 0x44: sub_0bc3070("%p:%3u - LoadStaticU32Imm %u, %d (%s)\n",frame,frame->m_pc,d,unsigned(pool[a]),""); break;
    case 0x45: sub_0bc3070("%p:%3u - LoadStaticI8Imm %u, %d\n",frame,frame->m_pc,d,int8_t(pool[a])); break;
    case 0x46: sub_0bc3070("%p:%3u - LoadStaticU8Imm %u, %d\n",frame,frame->m_pc,d,uint8_t(pool[a])); break;
    case 0x47: sub_0bc3070("%p:%3u - LoadStaticI16Imm %u, %d\n",frame,frame->m_pc,d,int16_t(pool[a])); break;
    case 0x48: sub_0bc3070("%p:%3u - LoadStaticU16Imm %u, %d\n",frame,frame->m_pc,d,uint16_t(pool[a])); break;
    case 0x49: sub_0bc3070("%p:%3u - LoadStaticI64Imm %u, %d\n",frame,frame->m_pc,d,int(pool[a])); break;
    case 0x4a: sub_0bc3070("%p:%3u - LoadStaticU64Imm %u, %u\n",frame,frame->m_pc,d,unsigned(pool[a])); break;
    case 0x4b: sub_0bc3070("%p:%3u - LoadInt %u, %d\n",frame,frame->m_pc,d,*(int8_t*)regs[a].m_ptr); break;
    case 0x4c: sub_0bc3070("%p:%3u - LoadInt %u, %u\n",frame,frame->m_pc,d,*(uint8_t*)regs[a].m_ptr); break;
    case 0x4d: sub_0bc3070("%p:%3u - LoadInt %u, %d\n",frame,frame->m_pc,d,*(int16_t*)regs[a].m_ptr); break;
    case 0x4e: sub_0bc3070("%p:%3u - LoadInt %u, %u\n",frame,frame->m_pc,d,*(uint16_t*)regs[a].m_ptr); break;
    case 0x4f: sub_0bc3070("%p:%3u - LoadInt %u, %d\n",frame,frame->m_pc,d,*(int32_t*)regs[a].m_ptr); break;
    case 0x50: sub_0bc3070("%p:%3u - LoadInt %u, %d\n",frame,frame->m_pc,d,*(int32_t*)regs[a].m_ptr); break;
    case 0x51: sub_0bc3070("%p:%3u - LoadInt %u, %u\n",frame,frame->m_pc,d,*(uint32_t*)regs[a].m_ptr); break;
    default: sub_0bc3070("%p:%3u - UNKNOWN OPCODE\n",frame,frame->m_pc); break;
    }
}

// Shares arithmetic and memory opcodes with EvalEx. Script-to-script calls
// here push resumable frames, while native calls carry a yield flag in argv[-1].

// @func 0x00bbc050
Unk_ScriptStackFrame* ExecuteScriptCode(Unk_ScriptStackFrame* frame,Unk_ScriptValue* pResult,
                                        uint32_t* pStatus) {
    const bool echo=g_scriptManagerData.m_echoToChannel16;
    while (frame) {
        const auto script=frame->m_pLambda;
        const auto constants=script->m_constants;
        auto regs=frame->m_regs;
        auto instr=script->m_code[frame->m_pc];
        RECON_ASSERT(frame->m_pc*sizeof(instr)<size_t(script->m_size),
                     "(pCurrentStackFrame->m_instr * sizeof(DC::ScriptInstruction)) < script->m_size",
                     kFile,"ExecuteScriptCode",997);
        if (echo) TraceInstruction(frame,instr);
        ++frame->m_pc;
        unsigned d=instr.m_dst,a=instr.m_a,b=instr.m_b;
        // Byte operands are immediates on some paths, so only index the
        // register array in cases that actually consume a register.
        switch (instr.m_op) {
        case 0:
            frame=sub_0bbdaf0(frame,pResult);
            break;
        case 0x01: regs[d].m_i64 = regs[b].m_i64 + regs[a].m_i64; break;
        case 0x02: regs[d].m_i64 = regs[a].m_i64 - regs[b].m_i64; break;
        case 0x03: regs[d].m_i64 = regs[b].m_i64 * regs[a].m_i64; break;
        case 0x04: regs[d].m_i64 = regs[a].m_i64 / regs[b].m_i64; break;
        case 0x05: regs[d].m_float = regs[a].m_float + regs[b].m_float; break;
        case 0x06: regs[d].m_float = regs[a].m_float - regs[b].m_float; break;
        case 0x07: regs[d].m_float = regs[a].m_float * regs[b].m_float; break;
        case 0x08: regs[d].m_float = regs[a].m_float / regs[b].m_float; break;
        case 0x09:
        case 0x0b: regs[d].m_u64 = constants[regs[a].m_i64]; break;
        case 0x0a: regs[d].m_u32 = (uint32_t)constants[regs[a].m_i64]; break;
        case 0x0c: regs[d].m_u64 = b << 8 | a; break;
        case 0x0d: regs[d].m_u64 = *(const uint32_t *)regs[a].m_ptr; break;
        case 0x0e: regs[d].m_u32 = *(const uint32_t *)regs[a].m_ptr; break;
        case 0x0f:
        case 0x50:
        case 0x51: regs[d].m_u64 = *(const uint64_t *)regs[a].m_ptr; break;
        case 0x10: {
            const uint64_t v = regs[b].m_u64;
            *(uint64_t *)regs[a].m_ptr = v;
            regs[d].m_u64 = v;
            break;
        }
        case 0x11: {
            const uint32_t v = regs[b].m_u32;
            *(uint32_t *)regs[a].m_ptr = v;
            regs[d].m_u32 = v;
            break;
        }
        case 0x12:
            *(uint64_t *)regs[a].m_ptr = regs[b].m_u64;
            regs[d].m_u64 = regs[b].m_u64;
            break;
        case 0x13:
        case 0x14:
        case 0x15: {
            const uint64_t *p = sub_0bc46b0((uint32_t)constants[a]);
            if (p) {
                regs[d].m_u64 = *p;
            } else {
                sub_0bbbc90("Script load symbol failed with hashid 0x%08x ('%s')!\n", (uint32_t)constants[a], "");
                sub_0bedd70("Script load symbol failed with hashid 0x%08x ('%s')!\n", (uint32_t)constants[a], "");
                regs[d].m_ptr = (void *)&sub_0bc3b40;
            }
            break;
        }
        case 0x16:
        case 0x18:
        case 0x43: regs[d].m_u64 = regs[a].m_u64; break;
        case 0x17: regs[d].m_u32 = regs[a].m_u32; break;
        case 0x19: regs[d].m_i64 = (int32_t)regs[d].m_float; break;    // reads dst, not a
        case 0x1a: regs[d].m_float = (float)regs[d].m_i32; break;      // reads dst, not a
        case 0x1b: {
            auto callee=(const Unk_ScriptLambda*)regs[a].m_ptr;
            if ((const void*)callee==(const void*)&sub_0bc3b40) {
                sub_0bbbc90("Unable to call defun (check TTY for load symbol failed) - is it defined in a .dc file that is (include)d?  Use (load-relative) instead.\n");
                regs[d].m_u64=0;
                break;
            }
            auto child=AllocFrame();
            if (!child) {
                RECON_ASSERTF(child,"pNewFrame",kFile,"ExecuteScriptCode",1324,"*** DC STACK OVERFLOW ***");
                pResult->m_u64=0;
                return nullptr;
            }
            child->m_pParent=frame;
            SetupFrame(child,d,callee,b,regs+24);
            frame=child;
            break;
        }
        case 0x1c: {
            auto fn=(Unk_ScriptNativeFn)regs[a].m_ptr;
            if (!fn) break;
            Unk_ScriptValue args[41]={};
            // The outgoing register window is 16 values. The native scratch
            // array reserves 40, plus one preceding state slot. The image
            // copies 40 from regs+24, extending beyond this frame. Keep
            // the 24 out-of-frame words zero in this reconstruction.
            memcpy(args+1,regs+24,16*sizeof(Unk_ScriptValue));
            (void)__rdtsc();
            regs[d]=fn(b,args+1,(const void*)fn);
            (void)__rdtsc();
            uint64_t action=pStatus && *pStatus ? 2 : args[0].m_u64;
            if (action==1 || action==2) {
                pResult->m_u64=0;
                if (action==1) return frame;
                FreeFrameChain(frame);
                return nullptr;
            }
            break;
        }
        case 0x1d: regs[d].m_i64 = regs[a].m_i64 == regs[b].m_i64; break;
        case 0x1e: regs[d].m_i64 = regs[a].m_i64 > regs[b].m_i64 ? -1 : 0; break;
        case 0x1f: regs[d].m_i64 = regs[a].m_i64 >= regs[b].m_i64 ? -1 : 0; break;
        case 0x20: regs[d].m_i64 = regs[a].m_i64 < regs[b].m_i64 ? -1 : 0; break;
        case 0x21: regs[d].m_i64 = regs[a].m_i64 <= regs[b].m_i64 ? -1 : 0; break;
        case 0x22: regs[d].m_float = regs[a].m_float == regs[b].m_float ? 1.0f : 0.0f; break;
        case 0x23: regs[d].m_i64 = regs[a].m_float > regs[b].m_float ? -1 : 0; break;
        case 0x24: regs[d].m_i64 = regs[a].m_float >= regs[b].m_float ? -1 : 0; break;
        case 0x25: regs[d].m_i64 = regs[a].m_float < regs[b].m_float ? -1 : 0; break;
        case 0x26: regs[d].m_i64 = regs[a].m_float <= regs[b].m_float ? -1 : 0; break;
        case 0x27: regs[d].m_i64 = regs[a].m_i64 % regs[b].m_i64; break;
        case 0x28: regs[d].m_float = fmodf(regs[a].m_float, regs[b].m_float); break;
        case 0x29: regs[d].m_i64 = regs[a].m_i64 > 0 ? regs[a].m_i64 : -regs[a].m_i64; break;
        case 0x2a: regs[d].m_float = __builtin_fabsf(regs[a].m_float); break;
        case 0x2d: frame->m_pc=(b<<8)|d; break;
        case 0x2e: if (regs[a].m_i64) frame->m_pc=(b<<8)|d; break;
        case 0x2f: if (!regs[a].m_i64) frame->m_pc=(b<<8)|d; break;
        case 0x30: regs[d].m_i64 = regs[a].m_i64 == 0 ? -1 : 0; break;
        case 0x31: regs[d].m_u64 = regs[b].m_u64 & regs[a].m_u64; break;
        case 0x32: regs[d].m_u64 = ~regs[a].m_u64; break;
        case 0x33: regs[d].m_u64 = regs[b].m_u64 | regs[a].m_u64; break;
        case 0x34: regs[d].m_u64 = regs[b].m_u64 ^ regs[a].m_u64; break;
        case 0x35: regs[d].m_u64 = ~(regs[b].m_u64 | regs[a].m_u64); break;
        case 0x36: regs[d].m_i64 = -(int64_t)(regs[a].m_i64 != 0 && regs[b].m_i64 != 0); break;
        case 0x37: regs[d].m_i64 = -(int64_t)(regs[a].m_i64 != 0 || regs[b].m_i64 != 0); break;
        case 0x38: regs[d].m_i64 = -regs[a].m_i64; break;
        case 0x39: regs[d].m_float = -regs[a].m_float; break;
        case 0x3a: regs[d].m_i64 = frame->m_argc; break;
        case 0x3b: regs[d].m_i64 = regs[a].m_i64 + (int64_t)b; break;
        case 0x3c: regs[d].m_i64 = regs[a].m_i64 - (int64_t)b; break;
        case 0x3d: regs[d].m_i64 = regs[a].m_i64 * (int64_t)b; break;
        case 0x3e: regs[d].m_i64 = regs[a].m_i64 / (int64_t)b; break;
        case 0x3f: regs[d].m_i64 = *(const int32_t *)&constants[a]; break;
        case 0x40: regs[d].m_u32 = *(const uint32_t *)&constants[a]; break;
        case 0x41:
        case 0x49:
        case 0x4a: regs[d].m_u64 = constants[a]; break;
        case 0x42: {
            const int64_t shift = regs[b].m_i64;
            regs[d].m_i64 = shift >= 0 ? (int64_t)(regs[a].m_u64 << (shift & 63)) : regs[a].m_i64 >> ((0u-uint64_t(shift)) & 63);
            break;
        }
        case 0x44: regs[d].m_u64 = *(const uint32_t *)&constants[a]; break;
        case 0x45: regs[d].m_i64 = *(const int8_t *)&constants[a]; break;
        case 0x46: regs[d].m_u64 = *(const uint8_t *)&constants[a]; break;
        case 0x47: regs[d].m_i64 = *(const int16_t *)&constants[a]; break;
        case 0x48: regs[d].m_u64 = *(const uint16_t *)&constants[a]; break;
        case 0x4b: regs[d].m_i64 = *(const int8_t *)regs[a].m_ptr; break;
        case 0x4c: regs[d].m_u64 = *(const uint8_t *)regs[a].m_ptr; break;
        case 0x4d: regs[d].m_i64 = *(const int16_t *)regs[a].m_ptr; break;
        case 0x4e: regs[d].m_u64 = *(const uint16_t *)regs[a].m_ptr; break;
        case 0x4f: regs[d].m_i64 = *(const int32_t *)regs[a].m_ptr; break;
        default:
            sub_0bbbc90("Eval: Unknown opcode '0x%x' encountered!\n",instr.m_op);
            frame=sub_0bbdaf0(frame,pResult);
            break;
        }
    }
    return nullptr;
}
