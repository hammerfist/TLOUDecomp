// tu_1212.cpp
//
// TU 1212, 14 functions, 0x00a75200 .. 0x00a757f5.  No path string in the TU
// (the class name suggests ndlib/process/persistent-event.cpp; UNRESOLVED).
//
// What it is: PersistentEvent, a Process that holds a copy of an event (+0xc8)
// and the clock frame at which it was spawned (+0x4f8).  It runs on the global
// clock at g_1524a70.field_18 + 0x90.  sub_0a754a0 spawns one under "TaskTree"
// (g_1769bb0.field_a8); sub_0a75690 kills every PersistentEvent older than 30 s.
// Registered as type "PersistentEvent" (record g_1769960, parent "Process",
// field60 0x1100).  DeferredEvent (TU 1207) derives from it.
// Names from strings: PersistentEvent, Process.  Everything else is INFERRED.
// Layout: unk/process.h (class PersistentEvent).
#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/startup.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }   // placement new (no <new> here)

// Event helpers (tu_1205.cpp, TU 1205; TU 765).
void sub_0a725e0(Unk_Event* dst, const Unk_Event* src);   // 0xa725e0 event copy

// boxedvalue.cpp (TU 1386): descriptor lookup by type id.
struct Unk_BoxableType;
const Unk_BoxableType* Lookup(uint32_t typeId);   // 0xbeca60
struct Unk_BoxableTypeView   // layout of Unk_BoxableType (unk/ndlib-util.h)
{
    U8  pad_00[0x14];
    I32 typeId;              // +0x14 (compared signed here)
};

// @func 0x00a75200 sym=_ZL11sub_0a75200PcmPKcz
// @func 0x00a752c0 sym=_ZL11sub_0a752c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a75200, sub_0a752c0)

// Type record (0x90 bytes, .bss; constructed by sub_0a75780).
alignas(16) U8 g_1769960[0x90];

PersistentEvent::PersistentEvent()
{
    sub_0779750(&m_event);
    m_spawnFrame = 0;
}

// @func 0x00a753e0 sym=_ZL27PersistentEvent_TypeFactoryPvS_
// Name: DB 'PersistentEvent::$TypeFactory'.  b = memory (operator new when NULL).
static void* PersistentEvent_TypeFactory(void* a, void* b)
{
    if (b == NULL)
        b = operator new(sizeof(PersistentEvent));
    return new (b) PersistentEvent();
}

// @func 0x00a75440 sym=_Z11sub_0a75440P28Unk_PersistentEventSpawnInfoPK9Unk_Eventj
// INFERRED: in-place constructor of the spawn info (out of line copy).
void sub_0a75440(Unk_PersistentEventSpawnInfo* pInfo, const Unk_Event* pEvent, StringId32 type)
{
    new (pInfo) Unk_PersistentEventSpawnInfo(pEvent, type);
}

// @func 0x00a754a0
// INFERRED: spawn a process carrying a copy of the event; type 0 means
// PersistentEvent (SID 0x325de5a2).  7 callers.
Process* sub_0a754a0(const Unk_Event* pEvent, StringId32 type)
{
    Unk_PersistentEventSpawnInfo info(pEvent, type ? type : 0x325de5a2);
    return sub_0a80bb0(&info, NULL);
}

// @func 0x00a75520
// INFERRED: Init.  0xcf10002 without an event; else base Init, then copy the event,
// clear flags 0x800000 / 0x200000 / 0x100000 and switch to the global clock.
I32 PersistentEvent::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    Unk_PersistentEventSpawnInfo* pSpawn = static_cast<Unk_PersistentEventSpawnInfo*>(pInfo);
    if (pSpawn->m_pEvent == NULL)
        return 0xcf10002;
    const I32 r = Process::vf_60(pInfo);
    if (r > 0)
        return r;
    ((U8*)&m_flags)[2] &= 0x4f;
    sub_0a725e0(&m_event, pSpawn->m_pEvent);
    Unk_1524a70_18* pTiming = g_1524a70.field_18;
    field_b0 = &pTiming->field_90;
    m_spawnFrame = pTiming->field_90.m_frame;
    return 0;
}

// @func 0x00a75590
// INFERRED: relocate; parameters whose boxed type id is >= 9 hold pointers.
void PersistentEvent::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    const I64 n = m_event.m_numParams;
    for (U64 i = 0; i < (U64)n; ++i) {
        const Unk_BoxableTypeView* t = (const Unk_BoxableTypeView*)Lookup(m_event.m_params[i].m_type);
        if (t->typeId >= 9) {
            const U64 v = m_event.m_params[i].m_value;
            if (v < hi && v >= lo && v != 0)
                m_event.m_params[i].m_value = v + delta;
        }
    }
    Process::vf_10(delta, lo, hi);
}

// @func 0x00a75630
// INFERRED: debug text, e.g. " 2 params".  The first %s is a TU-local "".
void PersistentEvent::vf_130(char* buf, int size)
{
    const I32 n = m_event.m_numParams;
    snprintf(buf, size, "%s %d param%s", "", n, n == 1 ? "" : "s");
}

// @func 0x00a75670
// INFERRED: frames since spawn.
Unk_ProcessFrames PersistentEvent::vf_b0() const
{
    Unk_ProcessFrames f;
    f.m_value = field_b0->m_frame - m_spawnFrame;
    return f;
}

static bool sub_0a756b0(Process* p, void* pData);

// @func 0x00a75690
// INFERRED: kill stale PersistentEvents under "TaskTree".
void sub_0a75690()
{
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a8, sub_0a756b0, NULL);
}

// @func 0x00a756b0 sym=_ZL11sub_0a756b0P7ProcessPv
// INFERRED: walk callback of sub_0a75690; kills a live PersistentEvent (exact type
// id, flag 0x4 clear) older than 30 seconds.  Always continues the walk.
static bool sub_0a756b0(Process* p, void* pData)
{
    if (p->field_30 == 0x325de5a2 && !(p->m_flags & 4)) {
        const Unk_ProcessFrames f = p->vf_b0();
        if ((float)f.m_value / 300.0f > 30.0f)
            sub_0a7f5b0(p);
    }
    return true;
}

// Name: DB (destructor).  The base destructor is 0xa7d770.  0xa75740 is the deleting
// destructor emitted from the same definition.
// @func 0x00a75740 sym=_ZN15PersistentEventD0Ev
// @func 0x00a75700 sym=_ZN15PersistentEventD2Ev
// (defined inline in unk/process.h; emitted here with the vtable)

// @func 0x00a75780
// Static initialiser of the TU: registers type "PersistentEvent" (parent "Process",
// field60 0x1100).  Written as a function, see processlist.cpp sub_0a6e9f0.
void sub_0a75780(void)
{
    static const char kName[] = "PersistentEvent";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0((Unk_TypeRecord*)g_1769960, (void*)kName, id, PersistentEvent_TypeFactory, 0x1100,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, g_1769960, g_1520448);
}
