// Reconstruction of TU 764, shared/src/gamelib/state-script/ss-track-group.cpp
// (path from the assert in Init, 0x773040), 0x772db0..0x775474, 69 functions.
//
// A track group runs the (on ...) block of a state script handler: the block's
// definition (Unk_SsTrackGroupDef, DC data at Unk_SsHandlerDef+0x10) lists tracks,
// each a list of lambdas.  The running group (Unk_SsGroupInstance, 0x6a0 bytes;
// the text 'SsTrackGroup::kMaxTrackCount' suggests the class name SsTrackGroup)
// owns one Unk_SsTrackInstance per track (TU 762), the signals the tracks wait on
// (Unk_SsSignals, TU 759) and a lock on the script module.  It normally lives in
// an SsTrackGroupProcess (type record "SsTrackGroupProcess", factory 0x7752d0),
// which updates it every frame and kills itself when every track has finished.
// Immediate-mode groups (sub_07733c0) have no process and run on the caller's
// SsInstance instead.
//
// Shared declarations: src/include/unk/state-script.h, section TU 764.  Names are
// placeholders unless marked [N]; roles are INFERRED from log texts and callers.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/msg.h"
#include "unk/script.h"
#include "unk/startup.h"
#include "unk/state-script.h"

void* operator new(size_t size);
void* operator new[](size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }   // placement new (no <new> here)

void     sub_0bedd70(const char* fmt, ...);              // script error print
SsInstance* sub_0764c10(Process* p);                     // TU 757: SsInstance of a process (event 0xdbb01bf4); see unk/gamelib-script.h
Process* sub_07dbfd0(Process* p);                        // nd-game-object.cpp (TU 818) [I: game object of a process]
void     sub_079df80(void* pLevel, Process* p);          // level.cpp (TU 773): detach process from its level
ScriptModule* sub_0bbb8e0(uint32_t moduleId);            // TU 1372: module by id

extern U8           g_15205ec;     // [V] non-zero: do not lock script modules
extern char         g_163b290[];   // [V] static buffer for "%s%08x" display names (TU 759)
extern float        g_163b2d4;     // [V] longest track-group update (ms)
extern U64          g_153d958;     // [V] TSC ticks per second
alignas(16) U8      g_163b2d8[0x90];   // type record "SsTrackGroupProcess" (m_index at +0x14 = g_163b2ec)

typedef void (*Unk_MsgIndentFn)(Unk_MsgOutput* self, int depth);   // slot +0x38 [I]

static const char kSsTrackGroupFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-track-group.cpp";

enum
{
    kTypeSsTrackGroupProcess = 0xb80f53f8,   // SID("SsTrackGroupProcess") [N assert text]
    kMsgDie                  = 0xc799f880,   // 'die  [I: "Event 'die or 'stop Received"]
    kMsgStop                 = 0xc8887624,   // 'stop [I]
};

static_assert(offsetof(Unk_SsGroupInstance, m_signals) == 0x70, "group layout");
static_assert(offsetof(Unk_SsGroupInstance, m_pEvent) == 0x630, "group layout");
static_assert(offsetof(Unk_SsGroupInstance, m_flags) == 0x660, "group layout");
static_assert(offsetof(Unk_SsGroupInstance, m_running) == 0x678, "group layout");
static_assert(sizeof(Unk_SsGroupInstance) == 0x6a0, "group size");
static_assert(sizeof(Unk_SsTrackInstance) == 0x50, "track size");
static_assert(offsetof(SsTrackGroupProcess, m_group) == 0xd0, "process layout");
static_assert(offsetof(SsTrackGroupProcess, m_bDone) == 0x770, "process layout");
static_assert(sizeof(SsTrackGroupProcess) == 0x780, "process size");

// ---------------------------------------------------------------------------
// Inlined helpers (INFERRED; the original inlines these everywhere)
// ---------------------------------------------------------------------------

// Owner handle refers to a live process (no access hooks).
static inline bool Unk_OwnerValid(const Unk_SsGroupInstance* p)
{
    return p->m_pOwnerRec != NULL && p->m_ownerPid != 0 && p->m_pOwnerRec->m_pProcess != NULL &&
           p->m_pOwnerRec->m_pProcess->field_8c == p->m_ownerPid;
}

static inline Process* Unk_Owner(const Unk_SsGroupInstance* p)
{
    // The {record, id} pair at +0 is a process handle: the id is loaded after the record test.
    return Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&p->m_pOwnerRec);
}

// Current time of the group's clock in 1/300 s ticks: the net clock of the script
// instance when it uses one (SsInstance flag 0x10), else the game clock
// (g_1524a70.field_18 +0x48, m_frame at +0x58).
static inline I32 Unk_GroupClock(const Unk_SsGroupInstance* p)
{
    SsInstance* inst = sub_0774510(p);
    if (inst != NULL && (inst->m_flags & 0x10))
        return (I32)(GetNetTimeSeconds(inst) * 300.0f);
    return ((const Clock*)((const U8*)g_1524a70.field_18 + 0x48))->m_frame;
}

static inline float Unk_GroupSeconds(const Unk_SsGroupInstance* p)
{
    I32 now = Unk_GroupClock(p);
    return (float)(now - p->m_startTime) / 300.0f;
}

// ndlib/script/script-manager.h 'Lock' (assert 'm_pModule', line 0x11d) [N].
static inline void Unk_ScriptPointerLock(const Unk_ScriptPointer* sp)
{
    Unk_ScriptModuleInfo* info = sp->m_pInfo;
    if (info->m_pModule == NULL)
        RECON_ASSERT_FAIL("m_pModule", ".\\ndlib/script/script-manager.h", "Lock", "", 0x11d);
    sub_0bc6c60(info->m_pModule);
}

static inline void Unk_ScriptPointerUnlock(const Unk_ScriptPointer* sp)
{
    if (sp->m_pInfo->m_pModule != NULL)
        sub_0bc6c70(sp->m_pInfo->m_pModule);
}

// Ask the owner process to kill itself at its next update (sub_07743a0).
static inline void Unk_MarkOwnerDone(const Unk_SsGroupInstance* p)
{
    Process* owner = Unk_Owner(p);
    if (owner != NULL && owner->field_30 == kTypeSsTrackGroupProcess)
        ((SsTrackGroupProcess*)owner)->m_bDone = true;
}

static inline void Unk_Relocate(void* pSlot, I64 delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t v = *(uintptr_t*)pSlot;
    if (v < hi && v >= lo && v != 0)
        *(uintptr_t*)pSlot = v + delta;
}

static inline void Unk_RelocateRing(Unk_SsTrackLink* head, I64 delta, uintptr_t lo, uintptr_t hi)
{
    Unk_SsTrackLink* n = head->m_next;
    if (n == NULL)
        return;
    if (n != head) {
        do {
            Unk_SsTrackLink* next = n->m_next;
            Unk_Relocate(&n->m_next, delta, lo, hi);
            Unk_Relocate(&n->m_prev, delta, lo, hi);
            n = next;
        } while (n != head);
    }
    Unk_Relocate(&head->m_next, delta, lo, hi);
    Unk_Relocate(&head->m_prev, delta, lo, hi);
}

static inline void Unk_Unlink(Unk_SsTrackLink* t)
{
    t->m_next->m_prev = t->m_prev;
    t->m_prev->m_next = t->m_next;
    t->m_next = NULL;
    t->m_prev = NULL;
}

static inline void Unk_PushBack(Unk_SsTrackLink* head, Unk_SsTrackLink* t)
{
    Unk_SsTrackLink* last = head->m_prev;
    t->m_next = last->m_next;
    t->m_prev = last;
    t->m_next->m_prev = t;
    t->m_prev->m_next = t;
}

// Mark every track's continuation aborted (sub_0774720, inlined in OnKillProcess).
static inline void Unk_AbortTracks(Unk_SsGroupInstance* p)
{
    U32 i = 0;
    for (Unk_SsTrackLink* n = p->m_running.m_next; n != &p->m_running && i < p->m_numTracks; ++i) {
        sub_07700b0((Unk_SsTrackInstance*)n);
        n = n->m_next;
    }
    for (Unk_SsTrackLink* n = p->m_waiting.m_next; n != &p->m_waiting && i < p->m_numTracks; ++i) {
        sub_07700b0((Unk_SsTrackInstance*)n);
        n = n->m_next;
    }
}

// ---------------------------------------------------------------------------
// Unk_SsTrackGroupDef
// ---------------------------------------------------------------------------

// @func 0x00772db0
// Empty: residue of an inline accessor called on a definition (sub_076fa00, sub_07749a0).
void sub_0772db0(const Unk_SsTrackGroupDef* p)
{
    (void)p;
}

// @func 0x00772dc0
void sub_0772dc0(Unk_SsTrackGroupDef* p, const char* stateName, const char* onName)
{
    p->m_stateName = stateName;
    p->m_onName = onName;
}

// @func 0x00772dd0
const char* sub_0772dd0(const Unk_SsTrackGroupDef* p)
{
    return p->m_name;
}

// @func 0x00772de0
const char* sub_0772de0(const Unk_SsTrackGroupDef* p)
{
    return p->m_stateName;
}

// @func 0x00772df0
const char* sub_0772df0(const Unk_SsTrackGroupDef* p)
{
    return p->m_onName;
}

// @func 0x00772e00
// field_08 of the first lambda of the first track, 0 when there is none.
U32 sub_0772e00(const Unk_SsTrackGroupDef* p)
{
    if (p->m_numTracks > 0 && p->m_tracks != NULL && p->m_tracks[0].m_numLambdas > 0)
        return p->m_tracks[0].m_lambdas[0].field_08;
    return 0;
}

// @func 0x00772e30
const Unk_SsTrackDef* sub_0772e30(const Unk_SsTrackGroupDef* p, U32 i)
{
    return &p->m_tracks[i];
}

// @func 0x00772e40
// Track definition by id.
const Unk_SsTrackDef* sub_0772e40(const Unk_SsTrackGroupDef* p, StringId32 id)
{
    U32 n = (U32)(I32)p->m_numTracks;
    U32 i;
    for (i = 0; i < n; ++i)
        if (p->m_tracks[i].m_id == id)
            break;
    if (i < n)
        return &p->m_tracks[i];
    return NULL;
}

// @func 0x00772e80
// Debug dump (the printed text was compiled out; only the indent calls remain).
void sub_0772e80(const Unk_SsTrackGroupDef* p, int indent)
{
    Unk_MsgOutput* out = sub_0c845c0(0x11);
    ((Unk_MsgIndentFn)out->vtbl->slot_38)(out, indent);
    int inner = indent + 2;   // Q14: computed once, before the second output call [V 0x772eaf]
    out = sub_0c845c0(0x11);
    ((Unk_MsgIndentFn)out->vtbl->slot_38)(out, inner);
    out = sub_0c845c0(0x11);
    ((Unk_MsgIndentFn)out->vtbl->slot_38)(out, inner);
    for (U32 i = 0; i < (U32)(I32)p->m_numTracks; ++i)
        sub_076f8e0(&p->m_tracks[i], indent + 4);
    out = sub_0c845c0(0x11);
    ((Unk_MsgIndentFn)out->vtbl->slot_38)(out, inner);
    out = sub_0c845c0(0x11);
    ((Unk_MsgIndentFn)out->vtbl->slot_38)(out, indent);
}

// ---------------------------------------------------------------------------
// Unk_SsGroupInstance
// ---------------------------------------------------------------------------

// @func 0x00772f50
// Constructor (inlined into the process constructor 0x774d20 and the factory).
// m_tracks is left uninitialised.
Unk_SsGroupInstance::Unk_SsGroupInstance()
{
    m_pOwnerRec = NULL;
    m_ownerPid = 0;
    m_script.m_ptr = NULL;
    m_script.m_loadCount = -1;
    m_pInst = NULL;
    m_script.m_id = 0;
    m_script.m_pInfo = NULL;
    m_startTime = 0;
    pad_02c = 0;
    sub_076e9c0(&m_action);
    m_pDef = NULL;
    // m_signals: Unk_SsSignals() (0x76d5a0) runs as a member constructor.
    m_returnValue.m_type = 0;
    m_returnValue.m_value = 0;
    m_flags = 0;
    m_numTracks = 0;
    m_numRunning = 0;
    m_pEvent = NULL;
    m_pEventProcRec = NULL;
    m_eventProcId = 0;
    m_running.m_next = &m_running;
    m_running.m_prev = &m_running;
    m_waiting.m_next = &m_waiting;
    m_waiting.m_prev = &m_waiting;
    m_pOldScript = NULL;
    m_pEndReason = NULL;
}

// @func 0x00773030
void sub_0773030(Unk_SsGroupInstance* p)
{
    p->m_pEndReason = NULL;
}

// @func 0x00773040
// Name: __FUNCTION__ 'Init' with file ss-track-group.cpp [N].  Init of a process
// group (called by SsTrackGroupProcess::vf_60): owner handle, start time, the
// action's process handle, a PersistentEvent copy of the triggering event, then
// the common setup.  Returns 0 or 0xcf10002.
I32 sub_0773040(Unk_SsGroupInstance* p, const Unk_SsTrackGroupInit* pInit, Process* pOwner)
{
    p->m_pOwnerRec = pOwner->m_pHandle;
    p->m_ownerPid = pOwner->field_8c;
    p->m_pInst = NULL;
    p->m_startTime = 0;
    p->m_startTime = Unk_GroupClock(p) - p->m_startTime;
    if (pOwner->field_30 != kTypeSsTrackGroupProcess) {
        RECON_ASSERT_FAIL("ownerProcess.IsType(StringId(0xb80f53f8U))", kSsTrackGroupFile, "Init", "", 0xb3);
        if (pOwner->field_30 != kTypeSsTrackGroupProcess)
            goto no_action;
    }
    p->m_action.m_pProcessRec = pOwner->m_pHandle;
    p->m_action.m_processId = pOwner->field_8c;
no_action:
    p->m_pEvent = NULL;
    {
        Unk_ProcessHandleRec* rec = NULL;
        U32 id = 0;
        if (pInit->m_pEvent != NULL) {
            Process* ev = sub_0a754a0(pInit->m_pEvent, 0);
            if (ev != NULL) {
                rec = ev->m_pHandle;
                id = ev->field_8c;
            }
        }
        p->m_pEventProcRec = rec;
        p->m_eventProcId = id;
    }
    return sub_07731e0(p, pInit->m_pDef, pInit->m_script);
}

// @func 0x00773180
// Ticks (1/300 s) since the group started.
Unk_ProcessFrames sub_0773180(const Unk_SsGroupInstance* p)
{
    Unk_ProcessFrames r;
    r.m_value = Unk_GroupClock(p) - p->m_startTime;
    return r;
}

// @func 0x007731e0
// Common setup: bind the definition and script, create and start one track per
// track definition (at most 0x40), lock the script module and run the first
// update.  Returns 0, or 0xcf10002 with a script error when there are no tracks
// or too many.
I32 sub_07731e0(Unk_SsGroupInstance* p, const Unk_SsTrackGroupDef* pDef, Unk_ScriptPointer script)
{
    p->m_flags = 0;
    p->m_pDef = pDef;
    p->m_script.m_ptr = script.m_ptr;
    p->m_script.m_id = script.m_id;
    p->m_script.m_pInfo = script.m_pInfo;
    p->m_script.m_loadCount = script.m_loadCount;
    p->m_running.m_next = &p->m_running;
    p->m_running.m_prev = &p->m_running;
    p->m_waiting.m_next = &p->m_waiting;
    p->m_waiting.m_prev = &p->m_waiting;
    sub_076e180(&p->m_signals);
    p->m_numTracks = (U32)(I32)pDef->m_numTracks;
    const char* fmt;
    if (p->m_numTracks < 0x41) {
        if (pDef->m_numTracks != 0) {
            sub_0776650(&g_1642b90, 1, p, NULL,
                        "---------------------------------------------------\nTrack Group '%s' activated",
                        pDef->m_name);
            p->m_tracks = new Unk_SsTrackInstance[p->m_numTracks];
            if (!g_15205ec)
                Unk_ScriptPointerLock(&p->m_script);
            for (U32 i = 0; i < p->m_numTracks; ++i) {
                sub_076f9e0(&p->m_tracks[i], pDef, &pDef->m_tracks[i]);
                sub_0770050(&p->m_tracks[i], p);
            }
            sub_0773420(p);
            return 0;
        }
        fmt = "'%s':\nNo tracks in (on ...) block - no code to execute.";
    } else {
        fmt = "'%s':\nToo many tracks - ask a programmer to increase SsTrackGroup::kMaxTrackCount.";
    }
    sub_0bedd70(fmt, pDef->m_name);
    return 0xcf10002;
}

// @func 0x007733c0
// Init of an immediate-mode group (no process; runs on the caller's instance).
I32 sub_07733c0(Unk_SsGroupInstance* p, const Unk_SsTrackGroupDef* pDef, SsInstance* pInst,
                const Unk_Event* pEvent, Unk_ScriptPointer script)
{
    p->m_pOwnerRec = NULL;
    p->m_ownerPid = 0;
    p->m_pInst = pInst;
    p->m_pEvent = pEvent;
    p->m_pEventProcRec = NULL;
    p->m_eventProcId = 0;
    return sub_07731e0(p, pDef, script);
}

// @func 0x00773420
// Update (inlined into SsTrackGroupProcess::vf_98).  Without a script instance the
// group ends ("No Script Instance").  Otherwise, at the group time: fire due
// signals and wake the tracks waiting on them, run every runnable track, and
// repeat while signals are due.  The update time is profiled (g_163b2d4, print
// with manager flag +0x30).  When no track is running any more the group ran to
// completion and the owner process is told to die.
void sub_0773420(Unk_SsGroupInstance* p)
{
    SsInstance* inst = sub_0774510(p);
    if (Unk_OwnerValid(p))
        Unk_Owner(p);
    else if (p->m_pInst == NULL)
        sub_0bedd70("*** WARNING: running track group with no process and no immediate-mode script ***\n");
    if (!Unk_OwnerValid(p) && p->m_pInst == NULL)
        sub_0bedd70("*** WARNING: running track group when dead ***\n");

    if (inst == NULL) {
        if (p->m_pEndReason == NULL)
            p->m_pEndReason = "No Script Instance";
        Unk_MarkOwnerDone(p);
        return;
    }

    sub_076e200(&p->m_signals);
    float now = Unk_GroupSeconds(p);
    U64 start = __builtin_ia32_rdtsc();
    Unk_AllocContext ctx = {0xb};
    PushAllocator(&ctx, "", 0, "");
    Unk_SsTrackInstance** list = new Unk_SsTrackInstance*[p->m_numTracks];
    do {
        if (p->m_numRunning == 0)
            break;
        for (;;) {
            Unk_SsSignalId sig;
            if (!sub_076e450(&p->m_signals, now, &sig))
                break;
            Unk_SsTrackLink* n = p->m_waiting.m_next;
            while (n != &p->m_waiting) {
                Unk_SsTrackInstance* t = (Unk_SsTrackInstance*)n;
                n = n->m_next;
                if (sub_076fee0(t, sig) && sub_076ff80(t))
                    sub_0770600(t, p);
            }
        }
        Unk_SsTrackLink* n = p->m_running.m_next;
        if (n != &p->m_running) {
            U32 max = p->m_numTracks;
            U64 count = 0;
            do {
                if (count >= max)
                    break;
                list[count++] = (Unk_SsTrackInstance*)n;
                n = n->m_next;
            } while (n != &p->m_running);
            for (U64 i = 0; i < (U32)count; ++i) {
                if (!Unk_OwnerValid(p) && p->m_pInst == NULL)
                    break;
                Unk_SsTrackInstance* t = list[i];
                if (sub_076ff90(t))
                    sub_0770700(t, p, now);
            }
        }
    } while (sub_076e290(&p->m_signals, now, NULL));

    U64 cycles = __builtin_ia32_rdtsc() - start;
    U64 q = cycles / g_153d958;
    float ms = ((float)q + (float)(cycles - q * g_153d958) / (float)g_153d958) * 1000.0f;
    if (ms > g_163b2d4)
        g_163b2d4 = ms;
    if (((const U8*)&g_1642b90)[0x30]) {
        sub_0c84610(2);
        sub_0c84640("%-64s %6.2f us\n", p->m_pDef != NULL ? p->m_pDef->m_name : "<unknown>", (double)(ms * 100.0f));
    }
    if (p->m_numRunning == 0) {
        sub_0769820(inst, p);
        if (p->m_pEndReason == NULL)
            p->m_pEndReason = "Ran to Completion";
        Unk_MarkOwnerDone(p);
    }
    PopAllocator();
}

// @func 0x007739a0
// Unlock the script module (once; flag 4).
void sub_07739a0(Unk_SsGroupInstance* p)
{
    if (!g_15205ec)
        Unk_ScriptPointerUnlock(&p->m_script);
    p->m_flags |= 4;
}

// @func 0x007739e0
// Shut down (destructor body of the group): stop every track, release the action,
// kill the PersistentEvent holding the event, unlock the module.  The track list
// and the track array are not freed here (allocator context 0xb).
void sub_07739e0(Unk_SsGroupInstance* p)
{
    if (!(p->m_flags & 1)) {
        Unk_AllocContext ctx = {0xb};
        PushAllocator(&ctx, "", 0, "");
        U64 max = p->m_numTracks;
        Unk_SsTrackInstance** list = new Unk_SsTrackInstance*[max];
        U64 count = 0;
        for (Unk_SsTrackLink* n = p->m_running.m_next; n != &p->m_running && count < max; ++count) {
            list[count] = (Unk_SsTrackInstance*)n;
            n = n->m_next;
        }
        for (Unk_SsTrackLink* n = p->m_waiting.m_next; n != &p->m_waiting && (U32)count < max; ++count) {
            list[(U32)count] = (Unk_SsTrackInstance*)n;
            n = n->m_next;
        }
        for (U32 i = (U32)count; i != 0; --i)
            sub_07700c0(*list++, p);
        sub_076ec60(&p->m_action);
        Process* ev = Unk_ProcessFromHandle(p->m_pEventProcRec, p->m_eventProcId);
        if (ev != NULL)
            sub_0a7f5b0(ev);
        p->m_pEventProcRec = NULL;
        p->m_eventProcId = 0;
        p->m_pEvent = NULL;
        p->m_pOwnerRec = NULL;
        p->m_ownerPid = 0;
        p->m_pDef = NULL;
        p->m_numTracks = 0;
        p->m_numRunning = 0;
        if (!(p->m_flags & 4) && !g_15205ec)
            Unk_ScriptPointerUnlock(&p->m_script);
        p->m_flags = 0;
        *(U8*)&p->m_flags = 5;
        PopAllocator();
    }
    sub_076d8a0(&p->m_signals);
}

// @func 0x00773bd0
// Relocate the track array pointer and both rings.
void sub_0773bd0(Unk_SsGroupInstance* p, I64 delta, uintptr_t lo, uintptr_t hi)
{
    Unk_Relocate(&p->m_tracks, delta, lo, hi);
    Unk_RelocateRing(&p->m_running, delta, lo, hi);
    Unk_RelocateRing(&p->m_waiting, delta, lo, hi);
}

// @func 0x00773d20
// Relocate the definition pointers (DC data moved: every track, then m_pDef).
void sub_0773d20(Unk_SsGroupInstance* p, I64 delta, uintptr_t lo, uintptr_t hi)
{
    for (U32 i = 0; i < p->m_numTracks; ++i)
        sub_076fe70(&p->m_tracks[i], delta, lo, hi);
    Unk_Relocate(&p->m_pDef, delta, lo, hi);
}

// @func 0x00773db0
// Before a script reload: remember the current script (for sub_0773f30) and kill
// the owner process (through the NULL-checking wrapper sub_0a7f5b0).
void sub_0773db0(Unk_SsGroupInstance* p)
{
    p->m_pOldScript = (const StateScript*)Unk_ScriptPointerGet(&p->m_script);
    Process* owner = Unk_Owner(p);
    if (owner != NULL)
        sub_0a7f5b0(owner);
}

// @func 0x00773e70
StateScript* sub_0773e70(Unk_SsGroupInstance* p)
{
    return (StateScript*)Unk_ScriptPointerGet(&p->m_script);
}

// @func 0x00773eb0
Process* sub_0773eb0(const Unk_SsGroupInstance* p)
{
    return Unk_Owner(p);
}

// @func 0x00773f30
// After a script reload: find this group's handler in the new script (state by
// SID(m_stateName); handler kind 0/1/3 by fixed SIDs, kind 2 by event id, compared
// with SID(m_onName)), re-bind every track (sub_076fa00) and take the new
// definition.  m_pOldScript is cleared in any case.
void sub_0773f30(Unk_SsGroupInstance* p, const StateScript* pNewScript, U32 moduleId)
{
    StringId32 stateId = StringToStringId(p->m_pDef->m_stateName, true);
    ScriptModule* module = sub_0bbb8e0(moduleId);
    for (U32 s = 0; s < (U32)(I32)pNewScript->m_stateCount; ++s) {
        const Unk_SsStateDef& state = pNewScript->m_states[s];
        if (state.m_stateId != stateId)
            continue;
        for (U32 h = 0; h < (U32)state.m_numHandlers; ++h) {
            const Unk_SsHandlerDef& handler = state.m_handlers[h];
            StringId32 onId = StringToStringId(p->m_pDef->m_onName, true);
            bool match;
            switch (handler.m_kind) {
            case 0: match = onId == 0x83613a82; break;
            case 1: match = onId == 0xfa5eb96e; break;
            case 2: match = onId == handler.m_eventId; break;
            case 3: match = onId == 0x7b6aae13; break;
            default: match = false; break;
            }
            if (!match)
                continue;
            const Unk_SsTrackGroupDef* newDef = (const Unk_SsTrackGroupDef*)handler.m_trackGroup;
            for (U32 i = 0; i < p->m_numTracks; ++i)
                sub_076fa00(&p->m_tracks[i], p->m_pOldScript, pNewScript, newDef, module);
            p->m_pDef = newDef;
            break;
        }
        break;
    }
    p->m_pOldScript = NULL;
}

// @func 0x007740d0
// Name id of the group's script (StateScript::m_nameId), 0 without script.
StringId32 sub_07740d0(Unk_SsGroupInstance* p)
{
    const StateScript* s = (const StateScript*)Unk_ScriptPointerGet(&p->m_script);
    return s != NULL ? sub_076f610(s) : 0;   // accessor call, not inlined [V 0x774110]
}

// @func 0x00774120
// Event handler.  'die / 'stop end the group.  Events 0x5339a92d / 0x5ff6cfa9 /
// 0x6f86970a are consumed (returns true); when the sender is alive and the first
// parameter is a track index, that track's "@~done" signal is raised now.
bool sub_0774120(Unk_SsGroupInstance* p, const Unk_Event* pEvent)
{
    StringId32 msg = pEvent->m_message;
    if (msg == kMsgDie || msg == kMsgStop) {
        if (p->m_pEndReason == NULL)
            p->m_pEndReason = "Event 'die or 'stop Received";
        Unk_MarkOwnerDone(p);
        return false;
    }
    if (msg != 0x5339a92d && msg != 0x5ff6cfa9 && msg != 0x6f86970a)
        return false;
    if (Unk_ProcessFromHandle(pEvent->m_senderRec, pEvent->m_senderPid) != NULL && pEvent->m_numParams > 0) {
        U32 index = (U32)pEvent->m_params[0].m_value;
        if (index < p->m_numTracks) {
            Unk_SsTrackInstance* t = &p->m_tracks[index];
            if (t != NULL && !(p->m_flags & 1)) {
                float now = Unk_GroupSeconds(p);
                sub_076d9e0(&p->m_signals, 1, now, sub_076ddd0(t));
            }
        }
    }
    return true;
}

// @func 0x00774380
// Set the end reason unless one is set.
void sub_0774380(Unk_SsGroupInstance* p, const char* reason)
{
    if (p->m_pEndReason == NULL)
        p->m_pEndReason = reason;
}

// @func 0x007743a0
void sub_07743a0(const Unk_SsGroupInstance* p)
{
    Unk_MarkOwnerDone(p);
}

// @func 0x00774430
// Track whose index is the event's first parameter.
Unk_SsTrackInstance* sub_0774430(const Unk_SsGroupInstance* p, const Unk_Event* pEvent)
{
    if (pEvent->m_numParams > 0 && (U32)pEvent->m_params[0].m_value < p->m_numTracks)
        return &p->m_tracks[(U32)pEvent->m_params[0].m_value];
    return NULL;
}

// @func 0x00774460
// Raise the track's "@~done" signal now (unless the group is shut down).
void sub_0774460(Unk_SsGroupInstance* p, const Unk_SsTrackInstance* pTrack)
{
    if (!(p->m_flags & 1)) {
        float now = Unk_GroupSeconds(p);
        sub_076d9e0(&p->m_signals, 1, now, sub_076ddd0(pTrack));
    }
}

// @func 0x00774510
// Script instance: the immediate-mode instance, else the one of the owner's
// parent process (sub_0764c10 asks it with event 0xdbb01bf4).
SsInstance* sub_0774510(const Unk_SsGroupInstance* p)
{
    if (p->m_pInst != NULL)
        return p->m_pInst;
    Process* parent = NULL;
    Process* owner = Unk_Owner(p);
    if (owner != NULL)
        parent = sub_0a7dce0(owner);
    return sub_0764c10(parent);
}

// @func 0x007745b0
// The group is dead: owner gone and not in immediate mode.
bool sub_07745b0(const Unk_SsGroupInstance* p)
{
    if (Unk_OwnerValid(p))
        return false;
    return p->m_pInst == NULL;
}

// @func 0x007745e0
const Unk_SsTrackGroupDef* sub_07745e0(const Unk_SsGroupInstance* p)
{
    return p->m_pDef;
}

// @func 0x007745f0
// Seconds since the group started.
float sub_07745f0(const Unk_SsGroupInstance* p)
{
    return Unk_GroupSeconds(p);
}

// @func 0x00774650
// Wake every waiting track whose signal is `id` (passed on the stack).
void sub_0774650(Unk_SsGroupInstance* p, Unk_SsSignalId id)
{
    Unk_SsTrackLink* n = p->m_waiting.m_next;
    if (n == &p->m_waiting)
        return;
    do {
        Unk_SsTrackInstance* t = (Unk_SsTrackInstance*)n;
        n = n->m_next;
        if (sub_076fee0(t, id) && sub_076ff80(t))
            sub_0770600(t, p);
    } while (n != &p->m_waiting);
}

// @func 0x007746e0
bool sub_07746e0(const Unk_SsGroupInstance* p)
{
    return p->m_numRunning == 0;
}

// @func 0x007746f0
// End reason, else the script instance's pending reason (SsInstance::field_70).
const char* sub_07746f0(const Unk_SsGroupInstance* p)
{
    const char* r = p->m_pEndReason;
    if (r == NULL) {
        SsInstance* inst = sub_0774510(p);
        if (inst != NULL)
            return sub_07643c0(inst);   // accessor call, not inlined [V 0x774713]
        r = NULL;
    }
    return r;
}

// @func 0x00774720
void sub_0774720(Unk_SsGroupInstance* p)
{
    Unk_AbortTracks(p);
}

// @func 0x007747a0
Unk_SsProcessHandle sub_07747a0(const Unk_SsGroupInstance* p)
{
    Unk_SsProcessHandle h;
    h.m_pRec = p->m_pOwnerRec;
    h.m_id = p->m_ownerPid;
    return h;
}

// @func 0x007747b0
// Parent of the owner process.
Process* sub_07747b0(const Unk_SsGroupInstance* p)
{
    Process* owner = Unk_Owner(p);
    if (owner == NULL)
        return NULL;
    return sub_0a7dce0(owner);
}

// @func 0x00774840
// The PersistentEvent process holding the triggering event.
Process* sub_0774840(const Unk_SsGroupInstance* p)
{
    // The {record, id} pair is a process handle: the id is loaded after the record test.
    return Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&p->m_pEventProcRec);
}

// @func 0x007748d0
const Unk_Event* sub_07748d0(const Unk_SsGroupInstance* p)
{
    return p->m_pEvent;
}

// @func 0x007748e0
// The current track waits for its own "@~done" signal (log "wait-for '%s'").
void sub_07748e0()
{
    Unk_SsGroupInstance* group = sub_0762560(sub_0761c10(), -1);
    if (group == NULL)
        return;
    Unk_SsTrackInstance* t = TrackInstance(sub_0761c10(), -1);
    Unk_SsSignalId id = sub_076ddd0(t);
    const char* name = id.m_name;
    if (id.m_hasIndex) {
        sprintf(g_163b290, "%s%08x", id.m_name, id.m_index);
        name = g_163b290;
    }
    sub_0776450(&g_1642b90, 1, "wait-for '%s'", name);
    sub_0770200(t, group, id);
}

// @func 0x007749a0
// The handler of the current script whose track-group definition is m_pDef.
const Unk_SsHandlerDef* sub_07749a0(Unk_SsGroupInstance* p)
{
    const StateScript* s = (const StateScript*)Unk_ScriptPointerGet(&p->m_script);
    if (s == NULL || p->m_pDef == NULL)
        return NULL;
    return sub_076f690(s, p->m_pDef);   // tail call, not inlined [V 0x7749eb]
}

// @func 0x00774a00
Unk_SsTrackInstance* sub_0774a00(const Unk_SsGroupInstance* p, StringId32 id)
{
    for (U32 i = 0; i < p->m_numTracks; ++i)
        if (sub_0770000(&p->m_tracks[i]) == id)
            return &p->m_tracks[i];
    return NULL;
}

// @func 0x00774a80
Unk_SsTrackInstance* sub_0774a80(const Unk_SsGroupInstance* p, U32 i)
{
    if (i < p->m_numTracks)
        return &p->m_tracks[i];
    return NULL;
}

// @func 0x00774aa0
// Append a (new) track to the running ring.
void sub_0774aa0(Unk_SsGroupInstance* p, Unk_SsTrackInstance* t)
{
    Unk_PushBack(&p->m_running, t);
    ++p->m_numRunning;
}

// @func 0x00774ad0
// Move a track to the waiting ring.
void sub_0774ad0(Unk_SsGroupInstance* p, Unk_SsTrackInstance* t)
{
    Unk_Unlink(t);
    Unk_PushBack(&p->m_waiting, t);
}

// @func 0x00774b10
// Move a track back to the running ring.
void sub_0774b10(Unk_SsGroupInstance* p, Unk_SsTrackInstance* t)
{
    Unk_Unlink(t);
    Unk_PushBack(&p->m_running, t);
}

// @func 0x00774b50
// A running track stops.
void sub_0774b50(Unk_SsGroupInstance* p, const Unk_SsTrackInstance* t)
{
    if (sub_076ff80(t))
        --p->m_numRunning;
}

// @func 0x00774b80
// Return value set by the script (flag 2).
bool sub_0774b80(const Unk_SsGroupInstance* p, Unk_BoxedValue* pOut)
{
    const U8& flags = *(const U8*)&p->m_flags;   // tested as a byte, read again after the copy
    if (flags & 2)
        *pOut = p->m_returnValue;
    return (flags & 2) != 0;
}

// @func 0x00774bb0
void sub_0774bb0(Unk_SsGroupInstance* p, const Unk_BoxedValue* v)
{
    p->m_returnValue = *v;
    p->m_flags |= 2;
}

// @func 0x00774bd0
// Owner process of the current execution context's script instance; for a
// process of type 0xc013a7cd the game object of its parent (when there is one).
// The group instance its callers pass is not read.
Process* sub_0774bd0(void*)
{
    SsInstance* inst = sub_07624b0(sub_0761c10(), -1);
    if (inst == NULL)
        return NULL;
    Process* owner = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&inst->m_pOwnerRec);   // handle form [V]
    if (owner == NULL)
        return NULL;
    if (owner->field_30 == 0xc013a7cd) {
        Process* r = sub_07dbfd0(sub_0a7dce0(owner));
        return r == NULL ? owner : r;
    }
    return owner;
}

// @func 0x00774ca0
// Checked cast to SsTrackGroupProcess (type-record is-a, class index g_163b2ec).
SsTrackGroupProcess* sub_0774ca0(Process* p)
{
    SsTrackGroupProcess* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, g_163b2d8))
        r = (SsTrackGroupProcess*)p;
    return r;
}

// @func 0x00774ce0
// Identical copy of sub_0774ca0.
SsTrackGroupProcess* sub_0774ce0(Process* p)
{
    SsTrackGroupProcess* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, g_163b2d8))
        r = (SsTrackGroupProcess*)p;
    return r;
}

// ---------------------------------------------------------------------------
// SsTrackGroupProcess
// ---------------------------------------------------------------------------

// @func 0x00774d20 sym=_ZN19SsTrackGroupProcessC2Ev
// Constructor (out-of-line copy; the factory inlines it).  m_bDone is not set.
SsTrackGroupProcess::SsTrackGroupProcess()
{
}

// @func 0x00774e30
// Spawn an SsTrackGroupProcess under `pParent` for the definition (Init args at
// spawn info +0x28).
void sub_0774e30(const Unk_SsTrackGroupDef* pDef, const Unk_Event* pEvent, Process* pParent,
                 Unk_ScriptPointer script)
{
    Unk_SsTrackGroupInit init;
    // Q14: member-wise copy in this order; the original moves the four fields one by one [V 0x774e3c].
    init.m_script.m_ptr = script.m_ptr;
    init.m_script.m_id = script.m_id;
    init.m_script.m_pInfo = script.m_pInfo;
    init.m_script.m_loadCount = script.m_loadCount;
    init.m_pDef = pDef;
    init.m_pEvent = pEvent;
    Unk_SpawnInfo_14ed1f0 info(kTypeSsTrackGroupProcess, pParent, NULL, &init);
    sub_0a80bb0(&info, NULL);
}

// @func 0x00774eb0
// Script update (slot +0x98): kill the process once the group is done, else update
// the group.
void SsTrackGroupProcess::vf_98()
{
    if (m_bDone) {
        sub_0a7f5b0(this);
        return;
    }
    sub_0773420(&m_group);
}

// @func 0x00774ed0
// Init: base Init, then the group Init with the spawn arguments (+0x28).  The
// process takes update kind 0x200000 and the parent's 0x800000 bit.
I32 SsTrackGroupProcess::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 rc = Process::vf_60(pInfo);
    if (rc < 1) {
        m_bDone = false;
        rc = 0xcf10002;
        m_flags &= ~0x100000u;
        const Unk_SsTrackGroupInit* init = (const Unk_SsTrackGroupInit*)pInfo->field_28;
        if (init != NULL && init->m_pDef != NULL) {
            rc = sub_0773040(&m_group, init, this);
            Process* parent = sub_0a7dce0(this);
            m_flags = (m_flags & 0xff5fffff) + (parent->m_flags & 0x800000) + 0x200000;
        }
    }
    return rc;
}

// @func 0x00774f50
// Ticks since the group started.
Unk_ProcessFrames SsTrackGroupProcess::vf_b0() const
{
    Unk_ProcessFrames r;
    r.m_value = Unk_GroupClock(&m_group) - m_group.m_startTime;
    return r;
}

// @func 0x00774fb0
void SsTrackGroupProcess::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    sub_0773bd0(&m_group, delta, lo, hi);
    Process::vf_10(delta, lo, hi);
}

// @func 0x00774ff0
// Relocate the definition pointers of the process's group (sub_0773d20 inlined);
// called by the manager (TU 765, 0x775d10) after a DC module moved.
void sub_0774ff0(SsTrackGroupProcess* p, I64 delta, uintptr_t lo, uintptr_t hi)
{
    for (U32 i = 0; i < p->m_group.m_numTracks; ++i)
        sub_076fe70(&p->m_group.m_tracks[i], delta, lo, hi);
    Unk_Relocate(&p->m_group.m_pDef, delta, lo, hi);
}

// @func 0x00775080
// OnKillProcess: abort the tracks, unlock the module, notify the script instance
// when the group ended without a reason (manager flag +0x3e), then the base.
void SsTrackGroupProcess::vf_158()
{
    Unk_AbortTracks(&m_group);
    if (!g_15205ec)
        Unk_ScriptPointerUnlock(&m_group.m_script);
    m_group.m_flags |= 4;
    if (((const U8*)&g_1642b90)[0x3e] && m_group.m_pEndReason == NULL) {
        SsInstance* inst = sub_0774510(&m_group);
        if (inst != NULL)
            sub_07643c0(inst);
    }
    Process::vf_158();
}

// @func 0x00775160 sym=_ZN19SsTrackGroupProcessD2Ev
// @func 0x007751a0 sym=_ZN19SsTrackGroupProcessD0Ev
// Name: DB 'SsTrackGroupProcess::~SsTrackGroupProcess' [string-evidence].
SsTrackGroupProcess::~SsTrackGroupProcess()
{
    sub_07739e0(&m_group);
}

// @func 0x007751e0
// Event handler: 'die / 'stop end the group; other events go to the group, and
// those it does not consume to the base handler.
void SsTrackGroupProcess::vf_78(Unk_Event* pEvent)
{
    if (pEvent->m_message == kMsgStop || pEvent->m_message == kMsgDie) {
        if (m_group.m_pEndReason == NULL)
            m_group.m_pEndReason = "Event 'die or 'stop Received";
        Unk_MarkOwnerDone(&m_group);
        return;
    }
    if (!sub_0774120(&m_group, pEvent))
        Process::vf_78(pEvent);
}

// @func 0x007752d0 sym=_ZL31SsTrackGroupProcess_TypeFactoryPvS_
// Name: DB 'SsTrackGroupProcess::$TypeFactory' [string-evidence].
static void* SsTrackGroupProcess_TypeFactory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(SsTrackGroupProcess));
    return new (b) SsTrackGroupProcess();
}

// @func 0x007753f0
U32 SsTrackGroupProcess::vf_80()
{
    return 0;
}

// @func 0x00775400
// Static initialiser of the TU: registers type "SsTrackGroupProcess" (parent
// "Process", field60 0x1f80).  Written as a function, see deferred-event.cpp.
void sub_0775400(void)
{
    static const char kName[] = "SsTrackGroupProcess";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0((Unk_TypeRecord*)g_163b2d8, (void*)kName, id, SsTrackGroupProcess_TypeFactory, 0x1f80,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, g_163b2d8, g_1520448);
}
