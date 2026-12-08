// Reconstruction of TU 1205 (0xa71ac0..0xa72a36, 15 functions).
// No source-path string of its own; the event class is inlined from
// '.\ndlib/process/event.h' (assert file of PushParam).  INFERRED: event.cpp.
//
// What it is: sending events to processes, directly or through an event queue.
//  * An event (Unk_Event, 0x430 bytes) carries a message id, the sender's handle
//    (record + unique id), a response BoxedValue and up to 64 BoxedValue
//    parameters (kMaxFixedParams).
//  * sub_0a72050 sends an event to a process: it switches the context process to
//    the target, calls the target's virtual slot +0xc0 (Process::vf_c0, the event
//    dispatcher) and restores the context.  Dead targets (flag 0x4) get the empty
//    response g_17697c0.
//  * sub_0a71ca0 builds an event and sends it, returning the response (sret).
//  * sub_0a72150 posts: when the queue is not being flushed and sub_0a78070 allows
//    it, the event is copied into the queue (operator new under the queue's
//    allocator context), otherwise it is sent at once.
//  * sub_0a72700 flushes a queue in passes until no new events arrive, keeping
//    high-water marks of events per pass and passes per flush.
//  * g_176fdb0 is the global queue, flushed by sub_0a726c0 between
//    sub_0a780a0(&g_processMgr, 1) and (.., 0).
// All function names UNRESOLVED (role names in comments are INFERRED).
#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/startup.h"
#include "unk/corelib-memory.h"
#include "unk/memory.h"

// @func 0x00a71ac0 sym=_ZL11sub_0a71ac0PcmPKcz
// @func 0x00a71b80 sym=_ZL11sub_0a71b80PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a71ac0, sub_0a71b80)

static const char s_eventH[] = ".\\ndlib/process/event.h";

// Object whose pointer is the first qword of g_1524a70; slot +0x88 takes queued
// events flagged with bit 1.  Other slots UNRESOLVED.
class Unk_EventSink_1524a70
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40(); virtual void vf_48(); virtual void vf_50(); virtual void vf_58();
    virtual void vf_60(); virtual void vf_68(); virtual void vf_70(); virtual void vf_78();
    virtual void vf_80();
    virtual void vf_88(Unk_QueuedEvent* pEvent);   // +0x88 [V 0xa72900]
};

// Static linear buffer descriptor set by sub_0a723c0.  [V] 4 qwords.
struct Unk_17697a0
{
    U8* m_pBegin;
    U8* m_pCur;
    U8* m_pEnd;
    U8* field_18;
};
Unk_17697a0    g_17697a0;
Unk_BoxedValue g_17697c0;    // empty response value
Unk_EventQueue g_176fdb0;    // global event queue (constructed elsewhere: UNRESOLVED)

// A process snapshot that is valid (sub_0a73a90) and of kind ProcessSnapshot lets
// event code skip dereferencing the live process.  The kind test reads the type
// record's index (+0x14) and is-a bit set (+0x20) of the snapshot's type record.
static inline bool Unk_SnapshotUsable(Process* p)
{
    ProcessSnapshot* s = (ProcessSnapshot*)p->field_80;
    if (!s || !sub_0a73a90(s))
        return false;
    U32 bit = *(const U32*)((const U8*)sub_0a73930() + 0x14);
    s = (ProcessSnapshot*)p->field_80;
    if (!s)
        return false;
    const U64* bits = (const U64*)((const U8*)s->m_pTypeRecord + 0x20);
    return (bits[bit >> 6] & (1ULL << (bit & 63))) != 0;
}

// Handle "touch": dereference (with the access hooks) unless a snapshot can be used.
// The result is not used (as compiled).
static inline void Unk_TouchHandle(Unk_ProcessHandleRec* rec, U32 pid)
{
    if (!rec || !pid)
        return;
    Process* p = rec->m_pProcess;
    if (!p || p->field_8c != pid)
        return;
    if (Unk_SnapshotUsable(p))
        return;
    (void)Unk_ProcessFromHandle(rec, pid);
}

// Event::PushParam (event.h, inlined).
static inline void Unk_EventPushParam(Unk_Event* ev, const Unk_BoxedValue* v)
{
    RECON_ASSERT(ev->m_numParams < 0x40, "m_numParams < kMaxFixedParams", s_eventH, "PushParam", 0xb8);
    ev->m_params[ev->m_numParams] = *v;
    ev->m_numParams++;
}

// Event copy (inlined into sub_0a72240, out of line as sub_0a725e0).  The response
// is reset, the copy is flagged with bit 0.
static inline void Unk_EventCopy(Unk_Event* dst, const Unk_Event* src)
{
    dst->m_message = src->m_message;
    dst->m_senderPid = src->m_senderPid;
    dst->m_senderRec = src->m_senderRec;
    dst->m_response = g_17697c0;
    dst->m_numParams = src->m_numParams;
    dst->m_flags = src->m_flags;
    *(U8*)&dst->m_flags |= 1;
    if (dst->m_numParams) {
        U32 i = 0;
        do {
            sub_0becbd0(Unk_AsBoxed(&dst->m_params[i]), Unk_AsBoxed(&src->m_params[i]));
            ++i;
        } while (i < (U32)(I32)dst->m_numParams);
    }
}

bool sub_0a72050(Unk_Event* ev, Process* target, bool flag);

// @func 0x00a71ca0
// Builds an event and sends it to the target now; returns the response (sret).
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3)
{
    Unk_TouchHandle(senderRec, senderPid);
    Process* target = NULL;
    Unk_Event ev;
    if (targetRec && targetPid) {
        Unk_TouchHandle(targetRec, targetPid);
        sub_0084f80(&ev, msg, senderRec, senderPid, p0, p1, p2, p3);
        target = Unk_ProcessFromHandle(targetRec, targetPid);
    } else {
        sub_0084f80(&ev, msg, senderRec, senderPid, p0, p1, p2, p3);
    }
    sub_0a72050(&ev, target, false);
    sub_0becd80(Unk_AsBoxed(ret), Unk_AsBoxed(&ev.m_response));
    return ret;
}

// @func 0x00a72050
// Sends an event to a process: false (and the empty response) when the target is
// NULL or flagged 0x4 (dying); otherwise runs target->vf_c0(ev, flag) with the
// target as context process.
bool sub_0a72050(Unk_Event* ev, Process* target, bool flag)
{
    if (!target || (target->m_flags & 4)) {
        ev->m_response = g_17697c0;
        return false;
    }
    (void)Unk_ProcessFromHandle(ev->m_senderRec, ev->m_senderPid);
    Process* ctx = GetContextProcess();
    sub_0a7e220(target, "", 0, "");
    target->vf_c0(ev, flag);
    sub_0a7e220(ctx, "", 0, "");
    return true;
}

void sub_0a72240(Unk_EventQueue* queue, const Unk_Event* ev, Unk_ProcessHandleRec* targetRec, U32 targetPid);

// @func 0x00a72150
// Posts an event: queued (copy) when the queue is idle and sub_0a78070 allows it,
// otherwise sent immediately (response discarded).
void sub_0a72150(Unk_ProcessHandleRec* senderRec, U32 senderPid, Unk_EventQueue* queue, StringId32 msg,
                 Unk_ProcessHandleRec* targetRec, U32 targetPid,
                 const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                 const Unk_BoxedValue* p2, const Unk_BoxedValue* p3)
{
    if (!queue->m_hasEvents && sub_0a78070(&g_1769bb0)) {
        Unk_Event ev;
        sub_0084f80(&ev, msg, senderRec, senderPid, p0, p1, p2, p3);
        sub_0a72240(queue, &ev, targetRec, targetPid);
        return;
    }
    Unk_BoxedValue ret;
    sub_0a71ca0(&ret, senderRec, senderPid, msg, targetRec, targetPid, p0, p1, p2, p3);
}

// @func 0x00a72240
// Appends a copy of the event (with its target handle) to the queue.
void sub_0a72240(Unk_EventQueue* queue, const Unk_Event* ev, Unk_ProcessHandleRec* targetRec, U32 targetPid)
{
    Unk_SpinLockAcquire(&queue->m_lock);
    Unk_AllocContext ctx;
    ctx.field_00 = queue->m_allocContext;
    PushAllocator(&ctx, "", 0, "");

    Unk_QueuedEvent* node = (Unk_QueuedEvent*)::operator new(sizeof(Unk_QueuedEvent));
    sub_0779750(&node->m_event);
    node->m_targetRec = NULL;
    node->m_targetPid = 0;
    Unk_EventCopy(&node->m_event, ev);
    node->m_targetRec = targetRec;
    node->m_targetPid = targetPid;
    node->m_pNext = NULL;
    if (queue->m_pTail) {
        queue->m_pTail->m_pNext = node;
        queue->m_pTail = node;
    } else {
        queue->m_pTail = node;
        queue->m_pHead = node;
    }

    PopAllocator();
    Unk_SpinLockRelease(&queue->m_lock);
}

// @func 0x00a723c0
// Sets the static buffer descriptor g_17697a0 to [buf, buf + size).
void sub_0a723c0(U8* buf, U64 size)
{
    g_17697a0.m_pBegin = buf;
    g_17697a0.m_pCur = buf;
    g_17697a0.m_pEnd = buf + size;
    g_17697a0.field_18 = buf;
}

// @func 0x00a723e0
// Pushes up to four parameters, stopping at the first invalid (type 0) one.
void sub_0a723e0(Unk_Event* ev, const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                 const Unk_BoxedValue* p2, const Unk_BoxedValue* p3)
{
    if (!p0->m_type)
        return;
    Unk_EventPushParam(ev, p0);
    if (!p1->m_type)
        return;
    Unk_EventPushParam(ev, p1);
    if (!p2->m_type)
        return;
    Unk_EventPushParam(ev, p2);
    if (!p3->m_type)
        return;
    Unk_EventPushParam(ev, p3);
}

// @func 0x00a725e0
// Event copy (see Unk_EventCopy).
void sub_0a725e0(Unk_Event* dst, const Unk_Event* src)
{
    Unk_EventCopy(dst, src);
}

// @func 0x00a72680
// Empty body (45 callers).  Called with an Event in rdi after every stack Event
// (send-simple-event, send-event, broadcast-event in TU 1204) and from the
// PersistentEvent destructors: the Event destructor [I].
void sub_0a72680(Unk_Event*)
{
}

// @func 0x00a72690
// Event queue constructor (name, allocator context, flag passed to sends).
void sub_0a72690(Unk_EventQueue* queue, const char* name, const Unk_AllocContext* ctx, bool flag)
{
    __sync_lock_test_and_set(&queue->m_lock, (I64)0);
    queue->field_10 = 0;
    queue->m_hasEvents = false;
    queue->m_allocContext = ctx->field_00;
    queue->field_28 = name;
    queue->m_pHead = NULL;
    queue->m_pTail = NULL;
    queue->m_maxBatch = 0;
    queue->m_maxPasses = 0;
    queue->m_flag48 = flag;
}

void sub_0a72700(Unk_EventQueue* queue);

// @func 0x00a726c0
// Flushes the global queue g_176fdb0 between sub_0a780a0(&g_processMgr, true/false).
void sub_0a726c0(void)
{
    sub_0a780a0(&g_1769bb0, true);
    sub_0a72700(&g_176fdb0);
    sub_0a780a0(&g_1769bb0, false);
}

// @func 0x00a72700
// Flushes a queue.  Each pass detaches the whole list, resets the queue's
// allocator context (sub_0c7d0e0(ctx, false)) and delivers the events; passes repeat
// while new events were posted meanwhile.  Events flagged 0x2 go to the sink in
// g_1524a70 instead.  UNRESOLVED: the detached nodes are delivered after their
// allocator context was reset (as compiled).
void sub_0a72700(Unk_EventQueue* queue)
{
    Unk_SpinLockAcquire(&queue->m_lock);
    bool has = queue->m_pHead != NULL;
    Unk_SpinLockRelease(&queue->m_lock);
    queue->m_hasEvents = has;

    I32 passes = 0;
    while (has) {
        Unk_SpinLockAcquire(&queue->m_lock);
        Unk_QueuedEvent* node = queue->m_pHead;
        queue->m_pHead = NULL;
        queue->m_pTail = NULL;
        Unk_AllocContext ctx;
        ctx.field_00 = queue->m_allocContext;
        sub_0c7d0e0(&ctx, false);
        Unk_SpinLockRelease(&queue->m_lock);

        U32 n = 0;
        for (; node; node = node->m_pNext, ++n) {
            if (node->m_event.m_flags & 2) {
                Unk_EventSink_1524a70* sink = *(Unk_EventSink_1524a70**)&g_1524a70;
                sink->vf_88(node);
            } else {
                Process* target = Unk_ProcessFromHandle(node->m_targetRec, node->m_targetPid);
                sub_0a72050(&node->m_event, target, queue->m_flag48);
            }
        }
        ++passes;
        if (queue->m_maxBatch < n)
            queue->m_maxBatch = n;

        Unk_SpinLockAcquire(&queue->m_lock);
        has = queue->m_pHead != NULL;
        Unk_SpinLockRelease(&queue->m_lock);
        queue->m_hasEvents = has;
    }
    if (queue->m_maxPasses < passes)
        queue->m_maxPasses = passes;
}

// @func 0x00a729b0
// True when events are queued.
bool sub_0a729b0(Unk_EventQueue* queue)
{
    Unk_SpinLockAcquire(&queue->m_lock);
    bool has = queue->m_pHead != NULL;
    Unk_SpinLockRelease(&queue->m_lock);
    return has;
}

// @func 0x00a72a20
// Static initialiser of the TU: constructs the empty BoxedValue g_17697c0.
void sub_0a72a20(void)
{
    g_17697c0.m_type = 0;
    g_17697c0.m_value = 0;
}
