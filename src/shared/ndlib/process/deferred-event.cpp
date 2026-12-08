// deferred-event.cpp
//
// TU 1207, 12 functions, 0x00a72d50 .. 0x00a73635.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/deferred-event.cpp
//
// What it is: sending an event to a process by user id, deferring it when the
// receiver does not exist yet.  sub_0a73120 sends at once when the receiver
// process exists; otherwise, when a spawner with that id exists, it spawns a
// DeferredEvent (a PersistentEvent, TU 1212) holding a copy of the event.  Each
// update the DeferredEvent looks for the spawner's process, delivers the event
// when it is found and has entered a state, and dies; it also dies after the
// timeout (frames on the global clock).  Statistics g_17697d4 are printed by
// sub_0a72f50 ("Deferred Event Stats").  Registered as type "DeferredEvent"
// (record g_1769800, parent "DeferredEventParent", field60 0x10000).
// Names from strings: DeferredEvent, m_pReceiver, ProcessUpdate.  The rest is
// INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/msg.h"            // sub_0c84610 / sub_0c84640 (thread channel, print)
#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/startup.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }   // placement new (no <new> here)

bool  sub_0a72050(Unk_Event* ev, Process* target, bool flag);   // tu_1205.cpp: send now
void  sub_0bedd70(const char* fmt, ...);                         // tu_1388.cpp: error print
struct Unk_1642b90;
extern Unk_1642b90 g_1642b90;                                    // tu_1388.cpp
void  sub_0776450(Unk_1642b90* p, int level, const char* fmt, ...);   // 0x776450 log [I]

// Spawner (TU 1255 region, sub_07a0730 looks it up by id in the object at
// g_1524a70 +0x48).  Only the members read here.  Name UNRESOLVED.
struct Unk_Spawner_1207
{
    U8                    pad_00[0x30];
    Unk_ProcessHandleRec* m_pProcessRec;   // +0x30 [V] spawned process handle
    U32                   m_processId;     // +0x38 [V]
    U32                   pad_3c;
    U8                    pad_40[0x18];
    void*                 m_pLevel;        // +0x58 [V] passed to sub_0a7f3f0
};
Unk_Spawner_1207* sub_07a0730(void* pSpawnerTable, StringId32 id);   // 0x7a0730

extern U8    g_17697f8;   // [V] when set, a missing receiver is an error (no deferral)
extern float g_1525cf8;   // [V] default deferral timeout, seconds (30.0 in the image)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/deferred-event.cpp";

// Statistics (9 dwords at g_17697d4).  Field roles from the printed labels.
struct Unk_DeferredEventStats
{
    U32   m_total;            // +0x00 'TOTAL event send requests'
    U32   m_immediate;        // +0x04 'Events sent immediately'
    U32   m_deferred;         // +0x08 'Events deferred'
    U32   m_failedImmediate;  // +0x0c 'Events failed immediately'
    U32   m_delivered;        // +0x10 'Deferred events delivered'
    U32   m_failed;           // +0x14 'Deferred events failed'
    U32   m_timedOut;         // +0x18 'Deferred events timed out'
    float m_deliverTime;      // +0x1c sum of seconds until delivery
    float m_failTime;         // +0x20 sum of seconds until failure
};
Unk_DeferredEventStats g_17697d4;

// DeferredEvent: 0x520 bytes, vtable vt_14ed248.
class DeferredEvent : public PersistentEvent
{
public:
    DeferredEvent() { m_timeout = 0; }
    virtual ~DeferredEvent();                          // 0xa734d0 / 0xa73510
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);   // 0xa732f0
    virtual void ProcessUpdate();                      // 0xa73320
    virtual void vf_158();                             // 0xa734c0

    Unk_Spawner_1207* m_pReceiver;   // +0x500 [N 'm_pReceiver']
    const char*       field_508;     // +0x508 [V] receiver name for messages ("" in this image)
    I32               m_timeout;     // +0x510 [V] frames
    U8                pad_514[0xc];
};

// @func 0x00a72d50 sym=_ZL11sub_0a72d50PcmPKcz
// @func 0x00a72e10 sym=_ZL11sub_0a72e10PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a72d50, sub_0a72e10)

// Type record (0x90 bytes, .bss; constructed by sub_0a735c0).
alignas(16) U8 g_1769800[0x90];

// @func 0x00a72f30
// INFERRED: reset the statistics.
void sub_0a72f30()
{
    g_17697d4 = Unk_DeferredEventStats();
}

// @func 0x00a72f50
// INFERRED: print the statistics on channel 2.  Averages are in frames at 30 Hz.
void sub_0a72f50()
{
    const Unk_DeferredEventStats& s = g_17697d4;
    const float avgDeliver = s.m_deliverTime / (float)s.m_delivered * 30.0f;
    const float avgFail = s.m_failTime / (float)s.m_failed * 30.0f;
    static const char kLine[] = "-------------------------------\n";
    sub_0c84610(2); sub_0c84640(kLine);
    sub_0c84610(2); sub_0c84640("Deferred Event Stats\n");
    sub_0c84610(2); sub_0c84640(kLine);
    sub_0c84610(2); sub_0c84640("TOTAL event send requests: %4u\n", s.m_total);
    sub_0c84610(2); sub_0c84640("Events sent immediately:   %4u\n", s.m_immediate);
    sub_0c84610(2); sub_0c84640("Events deferred:           %4u\n", s.m_deferred);
    sub_0c84610(2); sub_0c84640("Deferred events delivered: %4u\n", s.m_delivered);
    sub_0c84610(2); sub_0c84640("Avg deferral time:   %7.1f fr\n", (double)avgDeliver);
    sub_0c84610(2); sub_0c84640("- - - - - - - - - - - - - - - -\n");
    sub_0c84610(2); sub_0c84640("Events failed immediately: %4u\n", s.m_failedImmediate);
    sub_0c84610(2); sub_0c84640("Deferred events failed:    %4u\n", s.m_failed);
    sub_0c84610(2); sub_0c84640("Deferred events timed out: %4u\n", s.m_timedOut);
    sub_0c84610(2); sub_0c84640("Avg time to fail:    %7.1f fr\n", (double)avgFail);
    sub_0c84610(2); sub_0c84640(kLine);
}

// @func 0x00a73120
// INFERRED: send `ev` to the process with user id `receiverId`.  Returns 0 when sent
// now, 1 when deferred (*pOut = the DeferredEvent), 2 on failure.  A negative
// timeout means g_1525cf8 seconds.  The "%s" arguments are TU-local "".
I32 sub_0a73120(Unk_Event* ev, StringId32 receiverId, DeferredEvent** pOut, float timeout)
{
    const char* msg;
    ++g_17697d4.m_total;
    if (pOut)
        *pOut = NULL;
    Process* p = sub_0a7a3d0(&g_1769bb0, receiverId);
    if (p) {
        if (p->m_flags & 0xe) {
            msg = "Cannot send event '%s' to '%s' - process in error state, dead or destroyed\n";
            goto fail;
        }
        sub_0776450(&g_1642b90, 1, "send-event (IMMEDIATE) '%s' to receiver '%s'", "", "");
        sub_0a72050(ev, p, false);
        ++g_17697d4.m_immediate;
        return 0;
    }
    if (g_17697f8) {
        msg = "Cannot send event '%s' to '%s' - receiver not found or not ready\n";
        goto fail;
    }
    {
        Unk_Spawner_1207* pSpawner =
            sub_07a0730(*(void**)((U8*)&g_1524a70 + 0x48), receiverId);
        if (!pSpawner) {
            msg = "Cannot send event '%s' to '%s' - no such spawner\n";
            goto fail;
        }
        Process* pContext = GetContextProcess();
        if (pContext && (pContext->m_flags & 4))
            goto failCount;
        sub_0776450(&g_1642b90, 1, "send-event (DEFERRED) '%s' to receiver '%s'", "", "");
        DeferredEvent* d = (DeferredEvent*)sub_0a754a0(ev, 0xacfefa74);   // SID "DeferredEvent"
        if (!d) {
            msg = "Cannot send event '%s' to '%s' - out of process heap memory!\n";
            goto fail;
        }
        d->m_pReceiver = pSpawner;
        d->field_508 = "";
        I32 frames = (I32)(timeout * 300.0f);
        if (frames < 0)
            frames = (I32)(g_1525cf8 / 30.0f * 300.0f);
        d->m_timeout = frames;
        sub_0a7f3f0(d, pSpawner->m_pLevel);
        if (pOut)
            *pOut = d;
        ++g_17697d4.m_deferred;
        return 1;
    }
fail:
    sub_0bedd70(msg, "", "");
failCount:
    ++g_17697d4.m_failedImmediate;
    return 2;
}

// @func 0x00a732f0
// INFERRED: Init.  Kills itself when PersistentEvent::Init fails; sets flag 0x100000.
I32 DeferredEvent::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const I32 r = PersistentEvent::vf_60(pInfo);
    if (r > 0) {
        sub_0a7f5b0(this);
        return r;
    }
    ((U8*)&m_flags)[2] |= 0x10;
    return 0;
}

// @func 0x00a73320
// Name: assert function name 'ProcessUpdate' (expr 'm_pReceiver', line 0xca).
void DeferredEvent::ProcessUpdate()
{
    RECON_ASSERT(m_pReceiver, "m_pReceiver", s_file, "ProcessUpdate", 0xca);
    const Unk_ProcessFrames frames = vf_b0();
    Process* p = Unk_ProcessFromHandle(m_pReceiver->m_pProcessRec, m_pReceiver->m_processId);
    if (p && (p->field_90 == NULL || sub_0a7dd80(p) != NULL)) {
        if (sub_0a72050(&m_event, p, false)) {
            ++g_17697d4.m_delivered;
            g_17697d4.m_deliverTime += (float)frames.m_value / 300.0f;
        } else {
            ++g_17697d4.m_failed;
            g_17697d4.m_failTime += (float)frames.m_value / 300.0f;
            sub_0bedd70("Unable to send deferred event '%s' to %s!\n", "", field_508);
        }
        sub_0a7f5a0(this);
        return;
    }
    if (frames.m_value >= m_timeout) {
        ++g_17697d4.m_timedOut;
        sub_0bedd70("Deferred event '%s' to %s timed out... does the receiver exist?\n", "", field_508);
        sub_0a7f5a0(this);
    }
}

// @func 0x00a734c0
// INFERRED: override that only calls the base (Process::vf_158, 0xa7daa0).
void DeferredEvent::vf_158()
{
    Process::vf_158();
}

// Name: DB (destructors).  Empty body; PersistentEvent's inline destructor follows.
// @func 0x00a73510 sym=_ZN13DeferredEventD0Ev
// @func 0x00a734d0 sym=_ZN13DeferredEventD2Ev
DeferredEvent::~DeferredEvent()
{
}

// @func 0x00a73550 sym=_ZL25DeferredEvent_TypeFactoryPvS_
// Name: DB 'DeferredEvent::$TypeFactory'.
static void* DeferredEvent_TypeFactory(void* a, void* b)
{
    if (b == NULL)
        b = operator new(sizeof(DeferredEvent));
    return new (b) DeferredEvent();
}

// @func 0x00a735c0
// Static initialiser of the TU: registers type "DeferredEvent".  Written as a
// function, see processlist.cpp sub_0a6e9f0.
void sub_0a735c0(void)
{
    static const char kName[] = "DeferredEvent";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0((Unk_TypeRecord*)g_1769800, (void*)kName, id, DeferredEvent_TypeFactory, 0x10000,
                StringToStringId("DeferredEventParent", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, g_1769800, g_1520448);
}
