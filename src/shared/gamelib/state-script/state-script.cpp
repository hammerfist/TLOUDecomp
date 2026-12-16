// state-script.cpp
//
// TU 761, 37 functions, 0x0076edc0 .. 0x0076f8d0.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/state-script.cpp
//
// What it is: accessors of the compiled state-script data (DC type 0x45c51f9f):
// StateScript -> states (Unk_SsStateDef) -> handlers (Unk_SsHandlerDef) -> one
// track group definition each (TU 764).  Handler kinds are "start", "end",
// "event" and "update" (names from the two 4-entry tables below).  The run
// functions hand a handler's track group to SsInstance (sub_07692f0, TU 757):
// "start" groups get their own SsTrackGroupProcess, "end" / "update" groups run
// immediately, "event" groups run after their optional condition lambda passed.
//
// Names: 'StateScript' (0x76f3c0) is the function name of its own asserts; the
// member names m_stateCount (assert text) and the type id check are from there.
// Everything else is INFERRED; the original member functions of the DC classes are
// written as free functions taking the object first.
//
// The three 1-byte functions (0x76edc0, 0x76eed0, 0x76f8d0) are empty bodies whose
// role is UNRESOLVED (inline destructors / relocate hooks of the DC classes are
// candidates).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/msg.h"
#include "unk/script.h"
#include "unk/state-script.h"

static const char kStateScriptFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/state-script.cpp";

// script-manager.cpp (ndlib/script, TU 1372): run a lambda to completion.
Unk_ScriptValue sub_0bbd9e0(const Unk_ScriptLambda* lambda, int argc, const Unk_ScriptValue* argv);
// ss-manager.cpp (TU 765): nesting counter of immediate group runs, and the
// per-script record lookup stored in StateScript::field_20.
void  sub_0777130(Unk_SsManager* pMgr);
void  sub_0777140(Unk_SsManager* pMgr);
void* sub_0775db0(Unk_SsManager* pMgr, U32 id);
// ss-instance.cpp (TU 757): run one track group of the instance's script.
void  sub_07692f0(SsInstance* self, const Unk_SsTrackGroupDef* pDef, bool spawnProcess, Unk_Event* pEvent);

typedef void (*Unk_MsgIndentFn)(Unk_MsgOutput* self, int depth);   // slot +0x38 [I] (as ss-track.cpp)
static inline void Unk_DumpIndent(int depth)
{
    Unk_MsgOutput* out = sub_0c845c0(0x11);
    ((Unk_MsgIndentFn)out->vtbl->slot_38)(out, depth);
}

// Handler kind names (.data.rel.ro pointer tables).                       [V]
const char* const g_14db350[4] = { "start", "end", "event", "update" };
const char* const g_14db370[4] = { "start", "end", "", "update" };

static inline const char* Unk_KindName370(I32 kind)
{
    return (U64)(I64)kind < 4 ? g_14db370[kind] : "???";
}

// @func 0x0076edc0
// Empty.  UNRESOLVED role.
void sub_076edc0()
{
}

// @func 0x0076edd0
// INFERRED: give the handler's group its state name and kind name (tail call).
void sub_076edd0(Unk_SsHandlerDef* h, const char* stateName)
{
    sub_0772dc0(Unk_SsHandlerGroup(h), stateName, Unk_KindName370(h->m_kind));
}

// @func 0x0076ee00
const char* sub_076ee00(const Unk_SsHandlerDef* h)
{
    return Unk_KindName370(h->m_kind);
}

// @func 0x0076ee20
Unk_SsTrackGroupDef* sub_076ee20(Unk_SsHandlerDef* h)
{
    sub_0772db0(Unk_SsHandlerGroup(h));
    return Unk_SsHandlerGroup(h);
}

// @func 0x0076ee40
// Debug dump of a handler on message channel 0x11 (the text was compiled out; only
// the indentation calls are left).
void sub_076ee40(const Unk_SsHandlerDef* h, int indent)
{
    Unk_DumpIndent(indent);
    // Q14: the inner indent is computed before the group calls (the image keeps it in r15).
    const int inner = indent + 2;
    sub_0772db0(Unk_SsHandlerGroup(h));
    sub_0772e80(Unk_SsHandlerGroup(h), inner);
    Unk_DumpIndent(indent);
}

// @func 0x0076eeb0
const char* sub_076eeb0(const Unk_SsHandlerDef* h)
{
    return (U64)(I64)h->m_kind < 4 ? g_14db350[h->m_kind] : "???";
}

// @func 0x0076eed0
// Empty.  UNRESOLVED role.
void sub_076eed0()
{
}

// @func 0x0076eee0
// INFERRED: name the groups of every handler of a state ("" state name).
void sub_076eee0(Unk_SsStateDef* st)
{
    for (I64 i = 0; i < st->m_numHandlers; ++i) {
        Unk_SsHandlerDef* h = &st->m_handlers[i];
        sub_0772dc0(Unk_SsHandlerGroup(h), "", Unk_KindName370(h->m_kind));
    }
}

// @func 0x0076ef60
StringId32 sub_076ef60(const Unk_SsStateDef* st)
{
    return st->m_stateId;
}

// @func 0x0076ef70
Unk_SsHandlerDef* sub_076ef70(const Unk_SsStateDef* st, int i)
{
    return &st->m_handlers[i];
}

// @func 0x0076ef80
// First handler of the kind; "event" handlers must also match eventId.
Unk_SsHandlerDef* sub_076ef80(const Unk_SsStateDef* st, I32 kind, StringId32 eventId)
{
    const I64 n = st->m_numHandlers;
    if (n > 0) {
        Unk_SsHandlerDef* h = st->m_handlers;
        if (kind == kSsHandlerEvent) {
            for (I64 i = 0; i < n; ++i, ++h)
                if (h->m_kind == kSsHandlerEvent && h->m_eventId == eventId)
                    return h;
        } else {
            for (I64 i = 0; i < n; ++i, ++h)
                if (h->m_kind == kind)
                    return h;
        }
    }
    return NULL;
}

// INFERRED inline: first handler of a kind (shared by the three runners below).
static inline Unk_SsHandlerDef* Unk_FindHandler(const Unk_SsStateDef* st, I32 kind)
{
    for (I64 i = 0; i < st->m_numHandlers; ++i)
        if (st->m_handlers[i].m_kind == kind)
            return &st->m_handlers[i];
    return NULL;
}

// @func 0x0076efe0
// Run the state's "start" handler in its own track-group process.
void sub_076efe0(const Unk_SsStateDef* st, SsInstance* pInst)
{
    Unk_SsHandlerDef* h = Unk_FindHandler(st, kSsHandlerStart);
    if (h == NULL)
        return;
    sub_0772db0(Unk_SsHandlerGroup(h));
    sub_07692f0(pInst, Unk_SsHandlerGroup(h), true, NULL);
}

// @func 0x0076f050
// Run the state's "end" handler immediately.
void sub_076f050(const Unk_SsStateDef* st, SsInstance* pInst)
{
    Unk_SsHandlerDef* h = Unk_FindHandler(st, kSsHandlerEnd);
    if (h == NULL)
        return;
    sub_0772db0(Unk_SsHandlerGroup(h));
    sub_07692f0(pInst, Unk_SsHandlerGroup(h), false, NULL);
}

// @func 0x0076f0c0
bool sub_076f0c0(const Unk_SsStateDef* st, StringId32 eventId)
{
    for (I64 i = 0; i < st->m_numHandlers; ++i)
        if (st->m_handlers[i].m_kind == kSsHandlerEvent && st->m_handlers[i].m_eventId == eventId)
            return true;
    return false;
}

// @func 0x0076f100
// Run every "event" handler of the state that matches the event.  A handler with a
// condition lambda runs it first (in a fresh SsContext frame, argument = the event)
// and is skipped when it returns 0.  Event 0xfd1c5374 on an instance with a region
// (SsInstance::m_pRegion) runs immediately inside the manager's nesting counter;
// everything else gets its own track-group process.                      [V]
void sub_076f100(const Unk_SsStateDef* st, SsInstance* pInst, Unk_Event* pEvent)
{
    for (I64 i = 0; i < st->m_numHandlers; ++i) {
        Unk_SsHandlerDef* h = &st->m_handlers[i];
        if (h->m_kind != kSsHandlerEvent || h->m_eventId != pEvent->m_message)
            continue;
        Unk_SsTrackGroupDef* pGroup = Unk_SsHandlerGroup(h);
        sub_0772db0(pGroup);
        if (h->m_pCondition != NULL) {
            sub_07618f0();
            BeginExec(sub_0761d40(), pInst, NULL, NULL, NULL, pEvent);
            Unk_ScriptValue arg;
            arg.m_ptr = pEvent;
            Unk_ScriptValue r = sub_0bbd9e0((const Unk_ScriptLambda*)h->m_pCondition, 1, &arg);
            EndExec(sub_0761d40());
            sub_0761a70();
            if (r.m_i32 == 0)
                continue;
        }
        if (pInst->m_pRegion != NULL && h->m_eventId == 0xfd1c5374) {
            sub_0777130(&g_1642b90);
            sub_0772db0(pGroup);
            sub_07692f0(pInst, pGroup, false, pEvent);
            sub_0777140(&g_1642b90);
        } else {
            sub_0772db0(pGroup);
            sub_07692f0(pInst, pGroup, true, pEvent);
        }
    }
}

// @func 0x0076f270
// Run the state's "update" handler immediately, inside the manager's nesting counter.
void sub_076f270(const Unk_SsStateDef* st, SsInstance* pInst)
{
    Unk_SsHandlerDef* h = Unk_FindHandler(st, kSsHandlerUpdate);
    if (h == NULL)
        return;
    sub_0777130(&g_1642b90);
    sub_0772db0(Unk_SsHandlerGroup(h));
    sub_07692f0(pInst, Unk_SsHandlerGroup(h), false, NULL);
    sub_0777140(&g_1642b90);
}

// @func 0x0076f2f0
// Debug dump of a state (indentation only, see sub_076ee40).
void sub_076f2f0(const Unk_SsStateDef* st, int indent)
{
    Unk_DumpIndent(indent);
    for (int i = 0; i < st->m_numHandlers; ++i) {
        const Unk_SsTrackGroupDef* pGroup = Unk_SsHandlerGroup(&st->m_handlers[i]);
        Unk_DumpIndent(indent + 2);
        sub_0772db0(pGroup);
        sub_0772e80(pGroup, indent + 4);
        Unk_DumpIndent(indent + 2);
    }
    Unk_DumpIndent(indent);
}

// @func 0x0076f3c0
// 'StateScript' [N]: post-load setup of a StateScript.  Checks the DC type and the
// state count (an absurd count marks the script as failed), names every handler's
// track group ("" state name, kind name), and caches the manager record for the
// script's name id.  The second argument is set by the caller ("") and unused.
void sub_076f3c0(StateScript* pScript, const char* unused)
{
    (void)unused;
    RECON_ASSERT(((const U32*)pScript)[-1] == 0x45c51f9f,
                 "ScriptManager::TypeOf(this) == StringId(0x45c51f9fU)", kStateScriptFile, "StateScript", 0x11a);
    RECON_ASSERT(pScript->m_stateCount > 0 && pScript->m_stateCount < 1024,
                 "m_stateCount > 0 && m_stateCount < 1024", kStateScriptFile, "StateScript", 0x11b);
    if ((U16)pScript->m_stateCount > 0x400) {
        sub_076f550(pScript, "Whacked out state count in %s\n", "");
        return;
    }
    for (I64 i = 0; i < pScript->m_stateCount; ++i) {
        Unk_SsStateDef* st = &pScript->m_states[i];
        for (I64 j = 0; j < st->m_numHandlers; ++j) {
            Unk_SsHandlerDef* h = &st->m_handlers[j];
            sub_0772dc0(Unk_SsHandlerGroup(h), "", Unk_KindName370(h->m_kind));
        }
    }
    pScript->field_20 = sub_0775db0(&g_1642b90, pScript->m_nameId);
}

// @func 0x0076f550
// Mark the script as failed.  The message is not stored in this build.
void sub_076f550(StateScript* pScript, const char* fmt, ...)
{
    (void)fmt;
    pScript->m_flags |= 1;
}

// @func 0x0076f560
const char* sub_076f560(const StateScript* pScript)
{
    if (!(pScript->m_flags & 1))
        return NULL;
    return pScript->m_pError ? pScript->m_pError : "Unknown error.";
}

// @func 0x0076f580
bool sub_076f580(const StateScript* pScript)
{
    return !(pScript->m_flags & 1);
}

// @func 0x0076f590
void sub_076f590(StateScript* pScript, bool b)
{
    if (b)
        pScript->m_flags |= 8;
    else
        pScript->m_flags &= ~8;
}

// @func 0x0076f5b0
bool sub_076f5b0(const StateScript* pScript)
{
    return (pScript->m_flags >> 3) & 1;
}

// @func 0x0076f5c0
void sub_076f5c0(StateScript* pScript, bool b)
{
    if (b)
        pScript->m_flags |= 0x10;
    else
        pScript->m_flags &= ~0x10;
}

// @func 0x0076f5e0
bool sub_076f5e0(const StateScript* pScript)
{
    return (pScript->m_flags >> 4) & 1;
}

// @func 0x0076f5f0
void sub_076f5f0(StateScript* pScript, StringId32 id)
{
    pScript->field_50 = id;
}

// @func 0x0076f600
StringId32 sub_076f600(const StateScript* pScript)
{
    return pScript->field_50;
}

// @func 0x0076f610
StringId32 sub_076f610(const StateScript* pScript)
{
    return pScript->m_nameId;
}

// @func 0x0076f620
void sub_076f620(StateScript* pScript)
{
    pScript->m_flags |= 2;
}

// @func 0x0076f630
void sub_076f630(StateScript* pScript)
{
    pScript->m_flags |= 4;
}

// @func 0x0076f640
Unk_SsStateDef* sub_076f640(const StateScript* pScript, int i)
{
    return &pScript->m_states[i];
}

// @func 0x0076f650
// INFERRED: the loops below index through the int-index accessors sub_076f640 / sub_076ef70
// with an unsigned counter (the image sign-extends the counter on every access).
const Unk_SsStateDef* sub_076f650(const StateScript* pScript, StringId32 stateId)
{
    for (U32 i = 0; i < (U32)(I32)pScript->m_stateCount; ++i)
        if (sub_076f640(pScript, i)->m_stateId == stateId)
            return sub_076f640(pScript, i);
    return NULL;
}

// @func 0x0076f690
// The handler whose track group is pGroup (pointer identity), or NULL.
const Unk_SsHandlerDef* sub_076f690(const StateScript* pScript, const Unk_SsTrackGroupDef* pGroup)
{
    for (U32 i = 0; i < (U32)(I32)pScript->m_stateCount; ++i) {
        const Unk_SsStateDef* st = sub_076f640(pScript, i);
        for (U32 j = 0; j < (U32)st->m_numHandlers; ++j) {
            const Unk_SsHandlerDef* h = sub_076ef70(st, j);
            sub_0772db0(Unk_SsHandlerGroup(h));
            if (Unk_SsHandlerGroup(h) == pGroup)
                return h;
        }
    }
    return NULL;
}

// @func 0x0076f750
bool sub_076f750(const StateScript* pScript, StringId32 eventId)
{
    for (U32 i = 0; i < (U32)(I32)pScript->m_stateCount; ++i) {
        const Unk_SsStateDef* st = sub_076f640(pScript, i);
        for (I64 j = 0; j < st->m_numHandlers; ++j)
            if (st->m_handlers[j].m_kind == kSsHandlerEvent && st->m_handlers[j].m_eventId == eventId)
                return true;
    }
    return false;
}

// @func 0x0076f7c0
// eventId is listed in the options' id list at +0x20.  Role of the list [I].
bool sub_076f7c0(const StateScript* pScript, StringId32 eventId)
{
    if (pScript->m_pOptions == NULL)
        return false;
    const Unk_SsIdList* pList = pScript->m_pOptions->m_pEventList;
    if (pList == NULL || pList->m_count == 0)
        return false;
    for (U32 i = 0; i < pList->m_count; ++i)
        if (pList->m_ids[i] == eventId)
            return true;
    return false;
}

// @func 0x0076f800
// Debug dump of a script (indentation only).
void sub_076f800(const StateScript* pScript, int indent)
{
    Unk_DumpIndent(indent);
    Unk_DumpIndent(indent + 2);
    Unk_DumpIndent(indent + 2);
    Unk_DumpIndent(indent + 2);
    for (I64 i = 0; i < pScript->m_stateCount; ++i)
        sub_076f2f0(&pScript->m_states[i], indent + 2);
    Unk_DumpIndent(indent);
}

// @func 0x0076f8d0
// Empty.  UNRESOLVED role.
void sub_076f8d0()
{
}
