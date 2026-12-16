// ss-action.cpp
//
// TU 760, 10 functions, 0x0076e9c0 .. 0x0076edbf.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-action.cpp
//
// What it is: Unk_SsAction (unk/state-script.h), a small value object a process
// embeds while it performs something a script waits for (animations, track
// groups, ScriptFailDelay, NPC commands; 22 constructor call sites).  It holds the
// acting process and the waiting process.  When the action ends, Notify sends the
// waiter an event from the actor with the action argument as parameter 0.
// Message ids: 0x5ff6cfa9 is sent on cancel (sub_076ec50 / sub_076ec60); callers
// pass 0x6f86970a when an animation finishes.  Their names are UNRESOLVED.
//
// Names: Notify and Start come from their own assert function strings; the member
// names m_bInited / m_bStarted from the assert expressions.  Everything else is
// INFERRED.  The type has no vtable; the original methods are members of an
// unnamed class, written here as free functions taking the object first.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/state-script.h"

// gamelib/script (nd-script-funcs.cpp): send an event now and return the response.
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid, StringId32 msg,
                            Unk_ProcessHandleRec* targetRec, U32 targetPid, const Unk_BoxedValue* p0,
                            const Unk_BoxedValue* p1, const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);

static const char kSsActionFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-action.cpp";

// @func 0x0076e9c0
// Constructor: no actor, no waiter, argument 0xffffffff, flags clear.
void sub_076e9c0(Unk_SsAction* pAction)
{
    pAction->m_pProcessRec = NULL;
    pAction->m_processId = 0;
    pAction->m_pWaiterRec = NULL;
    pAction->m_waiterPid = 0;
    *(U64*)&pAction->m_arg = 0xffffffffull;   // m_arg = -1 and m_flags = 0 in one store [V]
}

// @func 0x0076e9f0
// INFERRED: reset (all flags cleared, so a later stop does not notify).
void sub_076e9f0(Unk_SsAction* pAction)
{
    *(U32*)&pAction->m_flags = 0;
}

// @func 0x0076ea00
// INFERRED: bit 3 ("quiet") = !notify.
void sub_076ea00(Unk_SsAction* pAction, bool notify)
{
    pAction->m_flags.m_bQuiet = !notify;
}

// @func 0x0076ea20
// INFERRED: initialise with the waiter, not started (flags = inited only).
void sub_076ea20(Unk_SsAction* pAction, Unk_ProcessHandleRec* pWaitRec, U32 waitPid, U32 arg)
{
    pAction->m_pWaiterRec = pWaitRec;
    pAction->m_waiterPid = waitPid;
    pAction->m_arg = arg;
    pAction->m_flags.m_bInited = 1;
    pAction->m_flags.m_bStarted = 0;
    pAction->m_flags.m_bNotified = 0;
}

// @func 0x0076ea40
// INFERRED: initialise with the waiter and start (flags = inited | started).
void sub_076ea40(Unk_SsAction* pAction, Unk_ProcessHandleRec* pWaitRec, U32 waitPid, U32 arg)
{
    pAction->m_pWaiterRec = pWaitRec;
    pAction->m_waiterPid = waitPid;
    pAction->m_arg = arg;
    pAction->m_flags.m_bInited = 1;
    pAction->m_flags.m_bStarted = 1;
    pAction->m_flags.m_bNotified = 0;
}

// @func 0x0076ea60
// 'Start' [N]: start an initialised action (asserts at lines 0x5c / 0x5d).
void sub_076ea60(Unk_SsAction* pAction)
{
    RECON_ASSERT(pAction->m_flags.m_bInited, "m_bInited", kSsActionFile, "Start", 0x5c);
    RECON_ASSERT(!pAction->m_flags.m_bStarted, "!m_bStarted", kSsActionFile, "Start", 0x5d);
    pAction->m_flags.m_bStarted = 1;
}

// @func 0x0076eaf0
// 'Notify' [N]: mark notified and send eventId to the waiter (also as sender), with
// m_arg as parameter 0 (BoxedValue type 3, a U32).  The response is discarded.
void Notify(Unk_SsAction* pAction, StringId32 eventId)
{
    RECON_ASSERT(eventId != 0, "eventId != INVALID_STRING_ID", kSsActionFile, "Notify", 0x68);
    pAction->m_flags.m_bNotified = 1;

    // The waiter is resolved and used as both sender and target (rsi/r8 and edx/r9d
    // hold the same values at the call) [V].  m_pProcessRec is not read here.
    Unk_ProcessHandleRec* rec = NULL;
    U32 pid = 0;
    if (Process* pWaiter = Unk_ProcessFromHandle(pAction->m_pWaiterRec, pAction->m_waiterPid)) {
        rec = pWaiter->m_pHandle;
        pid = pWaiter->field_8c;
    }

    Unk_BoxedValue p0, p1, p2, p3, ret;
    *(U32*)&p0.m_value = pAction->m_arg;   // only the low word is written [V 0x76ec3a]
    p0.m_type = 3;
    p1.m_value = 0; p1.m_type = 0;
    p2.m_value = 0; p2.m_type = 0;
    p3.m_value = 0; p3.m_type = 0;
    sub_0a71ca0(&ret, rec, pid, eventId, rec, pid, &p0, &p1, &p2, &p3);
}

// @func 0x0076ec50
// INFERRED: notify with the cancel message 0x5ff6cfa9 (tail call).
void sub_076ec50(Unk_SsAction* pAction)
{
    Notify(pAction, 0x5ff6cfa9);
}

// @func 0x0076ec60
// INFERRED: cancel.  Copies the action, clears the flags, and when it was started
// and not quiet and the waiter still exists, notifies 0x5ff6cfa9 from the copy.
void sub_076ec60(Unk_SsAction* pAction)
{
    Unk_SsAction copy = *pAction;
    *(U32*)&pAction->m_flags = 0;
    if (copy.m_flags.m_bStarted && !copy.m_flags.m_bQuiet
        && Unk_ProcessFromHandle(copy.m_pWaiterRec, copy.m_waiterPid) != NULL)
        Notify(&copy, 0x5ff6cfa9);
}

// @func 0x0076ed10
// INFERRED: stop with a message: as sub_076ec60 but with the caller's message id.
void sub_076ed10(Unk_SsAction* pAction, StringId32 msg)
{
    Unk_SsAction copy = *pAction;
    *(U32*)&pAction->m_flags = 0;
    if (copy.m_flags.m_bStarted && !copy.m_flags.m_bQuiet
        && Unk_ProcessFromHandle(copy.m_pWaiterRec, copy.m_waiterPid) != NULL)
        Notify(&copy, msg);
}
