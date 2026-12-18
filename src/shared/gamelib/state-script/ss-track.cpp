// Reconstruction of TU 762, shared/src/gamelib/state-script/ss-track.cpp
// (path from the assert in EndForeachInGroup), 0x76f8e0..0x7709e6, 24 functions.
//
// A track instance (Unk_SsTrackInstance, 0x50 bytes) is one track of a running
// track group (TU 764).  It walks the lambdas of its Unk_SsTrackDef in order; each
// lambda runs as a resumable script continuation (ndlib/script) and may stop the
// track until a signal is raised ("Waiting on signal '%s'").  The group keeps the
// tracks in two rings: runnable (+0x678) and waiting (+0x688).
//
// Shared declarations: src/include/unk/state-script.h, section TU 762.  All type
// and function names are placeholders unless marked [N]; roles are INFERRED from
// the log texts and the $script:: callers (wait-for, wait-one-frame, wait-int32,
// wait-boolean, wait-for-event, begin/end-foreach-in-group).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/msg.h"
#include "unk/script.h"
#include "unk/startup.h"
#include "unk/state-script.h"

uint32_t sub_0be8610(uint32_t seed, const char* str, bool flag);   // tu_1381.cpp: extend a string id
void     sub_0bedd70(const char* fmt, ...);                        // script error print
float    sub_0c73930(float x);                                     // tu_1496.cpp: next float towards +inf

// ndlib/script continuation helpers (script-manager.cpp; its own copy of the
// continuation struct is layout-identical to Unk_ScriptContinuation).
void sub_0bbbd90(void* self);                                      // {ptr, u32} reset
void sub_0bbbe80(Unk_ScriptContinuation* cont);                    // free the frame chain
bool sub_0bbc020(Unk_ScriptContinuation* cont, Unk_ScriptValue* pResult);  // resume
bool sub_0bbd5c0(const Unk_ScriptContinuation* cont);              // still running
bool sub_0bbd5d0(Unk_ScriptContinuation* cont, Unk_ScriptValue* pResult, const Unk_ScriptLambda* lambda,
                 int argc, const Unk_ScriptValue* argv);          // run

extern char         g_163b290[];   // [V] static buffer for "%s%08x" display names (TU 759)
extern ScriptModule* g_1a7efb8;    // [V] module being reloaded (script-manager.cpp; the old module)

typedef void (*Unk_MsgIndentFn)(Unk_MsgOutput* self, int depth);   // slot +0x38 [I]

static const char kSsTrackFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-track.cpp";

// INFERRED inline: effective string id of a signal id (same helper as TU 759).
static inline StringId32 Unk_SignalIdKey(const Unk_SsSignalId& id)
{
    if (!id.m_hasIndex)
        return id.m_sid;
    char buf[9];
    snprintf(buf, 9, "%08x", id.m_index);
    buf[8] = 0;
    return sub_0be8610(id.m_sid, buf, false);
}

static inline void Unk_ClearSignal(Unk_SsSignalId& id)
{
    id.m_name = NULL;
    id.m_sid = 0;
    id.m_index = 0;
    id.m_hasIndex = false;
}

// INFERRED inline: remove the track from whatever ring it is in, and when it was
// running log "Stopping" and reset it to idle (m_pc = -2).  Then free the
// continuation's frames.  Inlined in the two Stop copies, WakeUp and Run.
static inline void Unk_TrackStop(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup)
{
    if (p->m_pc < 0) {
        p->m_next->m_prev = p->m_prev;
        p->m_prev->m_next = p->m_next;
        p->m_next = NULL;
        p->m_prev = NULL;
    } else {
        sub_0776650(&g_1642b90, 2, pGroup, p, "Stopping");
        sub_0774b50(pGroup, p);
        p->m_next->m_prev = p->m_prev;
        p->m_prev->m_next = p->m_next;
        p->m_next = NULL;
        p->m_prev = NULL;
        p->m_pc = -2;
        Unk_ClearSignal(p->m_waitSignal);
    }
    sub_0bbbe80(&p->m_cont);
}

// @func 0x0076f8e0
// Debug dump of a track: seven indent calls on message channel 0x11 (the printed
// text was compiled out).  Called per track by the group dump sub_0772e80.
void sub_076f8e0(const Unk_SsTrackDef* p, int indent)
{
    (void)p;
    Unk_MsgOutput* out = sub_0c845c0(0x11);
    ((Unk_MsgIndentFn)out->vtbl->slot_38)(out, indent);
    const int inner = indent + 2;
    for (int i = 0; i < 5; ++i) {
        out = sub_0c845c0(0x11);
        ((Unk_MsgIndentFn)out->vtbl->slot_38)(out, inner);
    }
    out = sub_0c845c0(0x11);
    ((Unk_MsgIndentFn)out->vtbl->slot_38)(out, indent);
}

// @func 0x0076f990
// Constructor (new[] element constructor of sub_07731e0).
Unk_SsTrackInstance::Unk_SsTrackInstance()
{
    m_next = NULL;
    m_prev = NULL;
    // The constructor skips +0x10. Init binds the group later.
    m_pTrackDef = NULL;
    m_pc = -2;
    m_foreachInGroupNesting = 0;
    m_waitSignal.m_name = "<unknown>";
    m_waitSignal.m_sid = 0;
    m_waitSignal.m_index = 0;
    m_waitSignal.m_hasIndex = false;
    sub_0bbbd90(&m_cont);
}

// @func 0x0076f9e0
// Init: bind to the definitions; idle, no wait signal.
void sub_076f9e0(Unk_SsTrackInstance* p, const Unk_SsTrackGroupDef* pGroupDef, const Unk_SsTrackDef* pTrackDef)
{
    p->m_pGroupDef = pGroupDef;
    p->m_pTrackDef = pTrackDef;
    // Q14: the nesting count is stored before m_pc, which keeps it out of the
    // signal's zero-fill (the original merges m_pc/nesting into one qword store).
    p->m_foreachInGroupNesting = 0;
    p->m_pc = -2;
    Unk_ClearSignal(p->m_waitSignal);
}

// @func 0x0076fa00
// After a script module reload: re-point every frame of the running continuation
// at the corresponding lambda of the new script.  A frame's lambda is looked up in
// the old script (state -> handler -> track -> lambda index); the new lambda is the
// one in the same state, a handler of the same kind (kind 2: same event id), the
// track with the same id, and the same index (clamped to the new count).  Not
// found in the new script: the frame's lambda becomes NULL.  Lambdas not owned by
// the old script are looked up by symbol id in g_1a7efb8 (entry type 0x9ed499e1)
// and replaced by the new module's symbol of the same id; if the lambdas differ at
// +0x14 the frame restarts (registers cleared, m_pc = 0).
// Finally the track is bound to the new group definition.
void sub_076fa00(Unk_SsTrackInstance* p, const StateScript* pOldScript, const StateScript* pNewScript,
                 const Unk_SsTrackGroupDef* pNewDef, const void* pNewModule)
{
    const ScriptModule* newModule = (const ScriptModule*)pNewModule;
    U32 trackIndex = 0;
    for (;;) {
        if (trackIndex >= (U32)(I32)pNewDef->m_numTracks)
            return;
        if (pNewDef->m_tracks[trackIndex].m_id == p->m_pTrackDef->m_id)
            break;
        ++trackIndex;
    }

    for (Unk_ScriptStackFrame* frame = p->m_cont.m_pFrame; frame != NULL; frame = frame->m_pParent) {
        // Search the old script.
        for (U64 s = 0; s < (U32)(I32)pOldScript->m_stateCount; ++s) {
            const Unk_SsStateDef& oldState = pOldScript->m_states[s];
            for (U64 h = 0; h < (U32)oldState.m_numHandlers; ++h) {
                const Unk_SsHandlerDef& oldHandler = oldState.m_handlers[h];
                const Unk_SsTrackGroupDef* oldGroup = (const Unk_SsTrackGroupDef*)oldHandler.m_trackGroup;
                for (U64 t = 0; t < (U32)(I32)oldGroup->m_numTracks; ++t) {
                    const Unk_SsTrackDef& oldTrack = oldGroup->m_tracks[t];
                    for (U32 l = 0; l < (U32)(I32)oldTrack.m_numLambdas; ++l) {
                        if (oldTrack.m_lambdas[l].m_pLambda != frame->m_pLambda)
                            continue;
                        // Found: look for the same place in the new script.
                        for (U64 ns = 0; ns < (U32)(I32)pNewScript->m_stateCount; ++ns) {
                            const Unk_SsStateDef& newState = pNewScript->m_states[ns];
                            if (newState.m_stateId != oldState.m_stateId || newState.m_numHandlers == 0)
                                continue;
                            for (U64 nh = 0; nh < (U32)newState.m_numHandlers; ++nh) {
                                const Unk_SsHandlerDef& newHandler = newState.m_handlers[nh];
                                if (oldHandler.m_kind == 2) {
                                    if (newHandler.m_kind != 2 || newHandler.m_eventId != oldHandler.m_eventId)
                                        continue;
                                } else if (newHandler.m_kind != oldHandler.m_kind) {
                                    continue;
                                }
                                const Unk_SsTrackGroupDef* newGroup = (const Unk_SsTrackGroupDef*)newHandler.m_trackGroup;
                                for (U32 nt = 0; nt < (U32)(I32)newGroup->m_numTracks; ++nt) {
                                    const Unk_SsTrackDef& newTrack = newGroup->m_tracks[nt];
                                    if (newTrack.m_id != oldTrack.m_id)
                                        continue;
                                    U32 idx = (U32)((I32)newTrack.m_numLambdas - 1);
                                    if (l < idx)
                                        idx = l;
                                    frame->m_pLambda = newTrack.m_lambdas[idx].m_pLambda;
                                    goto next_frame;
                                }
                            }
                        }
                        frame->m_pLambda = NULL;
                        goto next_frame;
                    }
                }
            }
        }

        // Not a lambda of the old script: look it up by symbol.
        if (g_1a7efb8 != NULL && g_1a7efb8->m_numEntries != 0) {
            const Unk_DcModuleEntry* entries = g_1a7efb8->m_entries;
            const Unk_ScriptLambda* oldLambda = frame->m_pLambda;
            for (U64 i = 0; i < (U64)(I64)g_1a7efb8->m_numEntries; ++i) {
                if (entries[i].m_typeId != 0x9ed499e1 || entries[i].m_value != (U64)(uintptr_t)oldLambda)
                    continue;
                for (U64 j = 0; j < (U64)(I64)newModule->m_numEntries; ++j) {
                    if (newModule->m_entries[j].m_nameId != entries[i].m_nameId)
                        continue;
                    const Unk_ScriptLambda* newLambda = (const Unk_ScriptLambda*)(uintptr_t)newModule->m_entries[j].m_value;
                    frame->m_pLambda = newLambda;
                    if (*(const I32*)((const U8*)newLambda + 0x14) != *(const I32*)((const U8*)oldLambda + 0x14)) {
                        memset(frame->m_regs, 0, sizeof(frame->m_regs));
                        frame->m_pc = 0;
                    }
                    goto next_frame;
                }
            }
        }
    next_frame:;
    }

    p->m_pTrackDef = &pNewDef->m_tracks[trackIndex];
    sub_0772db0(pNewDef);
    p->m_pGroupDef = pNewDef;
}

// @func 0x0076fe70
// Relocate pointers inside [lo, hi) by delta: the lambda of every frame, then the
// two definition pointers.
void sub_076fe70(Unk_SsTrackInstance* p, I64 delta, uintptr_t lo, uintptr_t hi)
{
    for (Unk_ScriptStackFrame* frame = p->m_cont.m_pFrame; frame != NULL; frame = frame->m_pParent) {
        uintptr_t v = (uintptr_t)frame->m_pLambda;
        if (v < hi && v >= lo && v != 0)
            frame->m_pLambda = (const Unk_ScriptLambda*)(v + delta);
    }
    uintptr_t v = (uintptr_t)p->m_pTrackDef;
    if (v < hi && v >= lo && v != 0)
        p->m_pTrackDef = (const Unk_SsTrackDef*)(v + delta);
    v = (uintptr_t)p->m_pGroupDef;
    if (v < hi && v >= lo && v != 0)
        p->m_pGroupDef = (const Unk_SsTrackGroupDef*)(v + delta);
}

// @func 0x0076fee0
// Is the track waiting on `id` (compared by effective string id).
bool sub_076fee0(const Unk_SsTrackInstance* p, Unk_SsSignalId id)
{
    StringId32 mine = Unk_SignalIdKey(p->m_waitSignal);
    return mine == Unk_SignalIdKey(id);
}

// @func 0x0076ff80
bool sub_076ff80(const Unk_SsTrackInstance* p)
{
    return p->m_pc >= 0;
}

// @func 0x0076ff90
// Running and not waiting on a signal.
bool sub_076ff90(const Unk_SsTrackInstance* p)
{
    if (p->m_pc < 0)
        return false;
    return Unk_SignalIdKey(p->m_waitSignal) == 0;
}

// @func 0x0076fff0
// Track name: always "<unknown>" (names not kept in this build).  Used by
// GetTrackName (TU 756).
const char* sub_076fff0(const Unk_SsTrackInstance* p)
{
    (void)p;
    return "<unknown>";
}

// @func 0x00770000
StringId32 sub_0770000(const Unk_SsTrackInstance* p)
{
    return p->m_pTrackDef != NULL ? p->m_pTrackDef->m_id : 0;
}

// @func 0x00770010
// Index of the current lambda: -1 when not running.  Unless `raw`, a lambda that
// has not started yet (continuation empty) counts as the previous one.
I32 sub_0770010(const Unk_SsTrackInstance* p, bool raw)
{
    I32 pc = p->m_pc;
    if (pc < 0 || raw)
        return pc >= 0 ? pc : -1;
    return p->m_pc - (!sub_0bbd5c0(&p->m_cont) & 1);
}

// @func 0x00770050
// Start: log "Running", put the track in the runnable ring, start at lambda 0.
void sub_0770050(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup)
{
    sub_0776650(&g_1642b90, 2, pGroup, p, "Running");
    sub_0774aa0(pGroup, p);
    p->m_pc = 0;
    Unk_ClearSignal(p->m_waitSignal);
}

// @func 0x007700b0
// Mark the continuation's status -1 (on kill / abort, see sub_0774720 / 0x775080).
void sub_07700b0(Unk_SsTrackInstance* p)
{
    p->m_cont.m_status = (uint32_t)-1;
}

// @func 0x007700c0
// Stop the track (called by the group shutdown for every track).
void sub_07700c0(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup)
{
    Unk_TrackStop(p, pGroup);
}

// @func 0x00770160
// Byte-identical copy of sub_07700c0 (no callers).
void sub_0770160(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup)
{
    Unk_TrackStop(p, pGroup);
}

// @func 0x00770200
// Wait on a signal: only when `id` is set and the track is not already waiting.
// A signal that was already raised in this group does not block ("No need to wait
// on past signal"); otherwise the id is stored and the track moves to the waiting
// ring.  Callers: wait-for, wait-frames, wait-one-frame, the watch waits.
void sub_0770200(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup, Unk_SsSignalId id)
{
    if (Unk_SignalIdKey(id) == 0)
        return;
    if (Unk_SignalIdKey(p->m_waitSignal) != 0)
        return;
    bool raised = sub_076de00(&pGroup->m_signals, Unk_SignalIdKey(id));
    const char* name = id.m_name;
    if (id.m_hasIndex) {
        sprintf(g_163b290, "%s%08x", id.m_name, id.m_index);
        name = g_163b290;
    }
    if (raised) {
        sub_0776650(&g_1642b90, 2, pGroup, p, "No need to wait on past signal '%s'", name);
    } else {
        sub_0776650(&g_1642b90, 2, pGroup, p, "Waiting on signal '%s'", name);
        p->m_waitSignal.m_name = id.m_name;
        p->m_waitSignal.m_sid = id.m_sid;
        p->m_waitSignal.m_hasIndex = id.m_hasIndex;
        p->m_waitSignal.m_index = id.m_index;
        sub_0774ad0(pGroup, p);
    }
}

// @func 0x007703b0
// Wait one frame: schedule a fresh "@~timer" signal just after the current group
// time and wait on it.  ($script::wait-one-frame)
void sub_07703b0(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup)
{
    float t = sub_0c73930(sub_07745f0(pGroup));
    Unk_SsSignalId id = sub_076dd10(&pGroup->m_signals);
    sub_076d9e0(&pGroup->m_signals, 1, t, id);
    sub_0770200(p, pGroup, id);
}

// @func 0x00770440
// Wait for an event ($script::wait-for-event): register a watch on the script
// instance and wait on the signal it will raise.
bool sub_0770440(Unk_SsTrackInstance* p, StringId32 eventId, U32 arg, SsInstance* pInst, Unk_SsGroupInstance* pGroup)
{
    Unk_SsSignalId id;
    id.m_name = "<unknown>";
    id.m_sid = eventId;
    id.m_index = arg;
    id.m_hasIndex = true;
    AddWatchEvent(pInst, eventId, arg, &id);
    sub_0770200(p, pGroup, id);
    return true;
}

// @func 0x007704a0
// $script::wait-int32: when the variable exists and differs from `value`, watch
// it and wait.
bool sub_07704a0(Unk_SsTrackInstance* p, StringId32 name, I32 value, SsInstance* pInst, Unk_SsGroupInstance* pGroup)
{
    I32 current = 0;
    bool found = sub_0766130(pInst, name, &current);
    if (current == value || found != true)
        return false;
    Unk_SsSignalId id;
    id.m_name = "<unknown>";
    id.m_sid = name;
    id.m_index = (U32)value;
    id.m_hasIndex = true;
    AddWatchInt(pInst, name, value, &id);
    sub_0770200(p, pGroup, id);
    return true;
}

// @func 0x00770540
// $script::wait-boolean.  The error text prints "" instead of the variable name
// (as compiled).
bool sub_0770540(Unk_SsTrackInstance* p, StringId32 name, bool value, SsInstance* pInst, Unk_SsGroupInstance* pGroup)
{
    bool current = false;
    if (!sub_0766750(pInst, name, &current)) {
        sub_0bedd70("wait-boolean, waiting for non-existant boolean %s\n", "");
        return false;
    }
    if (current == value)
        return false;
    Unk_SsSignalId id;
    id.m_name = "<unknown>";
    id.m_sid = name;
    id.m_index = value ? 0xff : 0;
    id.m_hasIndex = true;
    AddWatchInt(pInst, name, value, &id);
    sub_0770200(p, pGroup, id);
    return true;
}

// @func 0x00770600
// Wake up: the awaited signal was raised.  Back to the runnable ring; a track that
// already ran its last lambda stops.
void sub_0770600(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup)
{
    sub_0776650(&g_1642b90, 2, pGroup, p, "Waking up");
    Unk_ClearSignal(p->m_waitSignal);
    sub_0774b10(pGroup, p);
    if (p->m_pc != p->m_pTrackDef->m_numLambdas)
        return;
    Unk_TrackStop(p, pGroup);
}

// @func 0x00770700
// Run the track for this frame: inside an execution context (BeginExec/EndExec)
// start or resume lambdas until the track waits, the group dies, or the track
// stops.  Lambdas get three arguments: the lambda entry, the group definition and
// the group time.  After the last lambda the track stops.
void sub_0770700(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup, float time)
{
    const Unk_SsTrackGroupDef* groupDef = p->m_pGroupDef;
    sub_07618f0();
    SsContext* ctx = sub_0761d40();
    Process* eventProcess = sub_0774840(pGroup);
    BeginExec(ctx, NULL, pGroup, p, eventProcess, sub_07748d0(pGroup));
    if (p->m_pc >= 0) {
        I32 pc;
        do {
            if (Unk_SignalIdKey(p->m_waitSignal) != 0)
                break;
            if (sub_07745b0(pGroup))
                break;
            if (p->m_pc >= p->m_pTrackDef->m_numLambdas)
                break;
            const Unk_SsLambdaRef* entry = &p->m_pTrackDef->m_lambdas[p->m_pc];
            Unk_ScriptValue result;
            result.m_u64 = 0;
            if (!sub_0bbd5c0(&p->m_cont)) {
                Unk_ScriptValue argv[3];
                argv[0].m_ptr = (void*)entry;
                argv[1].m_ptr = (void*)groupDef;
                argv[2].m_u64 = 0;
                argv[2].m_float = time;
                sub_0bbd5d0(&p->m_cont, &result, entry->m_pLambda, 3, argv);
            } else {
                sub_0bbc020(&p->m_cont, &result);
            }
            if (p->m_pc == -2)
                break;
            pc = p->m_pc;
            if (!sub_0bbd5c0(&p->m_cont))
                p->m_pc = ++pc;
        } while (pc >= 0);
    }
    EndExec(sub_0761d40());
    sub_0761a70();

    if (p->m_pc >= 0 && Unk_SignalIdKey(p->m_waitSignal) == 0 && p->m_pc == p->m_pTrackDef->m_numLambdas)
        Unk_TrackStop(p, pGroup);
}

// @func 0x00770980
// $script::begin-foreach-in-group.
void sub_0770980(Unk_SsTrackInstance* p)
{
    ++p->m_foreachInGroupNesting;
}

// @func 0x00770990
// Name: DB 'EndForeachInGroup' [string-evidence].  $script::end-foreach-in-group.
void EndForeachInGroup(Unk_SsTrackInstance* p)
{
    if (p->m_foreachInGroupNesting < 1) {
        RECON_ASSERT_FAIL("m_foreachInGroupNesting > 0", kSsTrackFile, "EndForeachInGroup", "", 0x278);
        if (p->m_foreachInGroupNesting < 1)
            return;
    }
    --p->m_foreachInGroupNesting;
}
