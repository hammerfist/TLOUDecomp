// Reconstruction of TU 759 (0x76d5a0..0x76e9b6, 17 functions).
// No source-path string.  It sits between ss-menu.cpp (758) and ss-action.cpp
// (760) inside gamelib/state-script, and all its functions operate on one
// object: the script signals of a track group (Unk_SsSignals, embedded at
// SsTrackGroupProcess+0x140; declarations in unk/state-script.h, section TU 759).
//
// Model (from the code and the log text "Signal '%s' will be raised at %g sec"):
//  * scheduled signals sit in a 16-entry binary min-heap ordered by (time, seq);
//  * when one fires (sub_076e450) it is added to m_raisedOnce, and for kind 0 also
//    to m_raised; both are 16-entry sets searched linearly;
//  * every operation takes the object's spin lock (memory.h idiom) except the
//    constructor, the copy, sub_076e3a0 and the helpers.
// Callers: $script::signal / signal-remote / signal-raised? / forget-signal /
// wait-frames (0x10390e0..0x10398a0) and ss-track-group.cpp.  All names are
// placeholders; roles are INFERRED from these callers.
#include <stdio.h>

#include "unk/memory.h"      // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/state-script.h"

uint32_t sub_0be8610(uint32_t seed, const char *str, bool flag);   // tu_1381.cpp: extend a string id

extern const char *g_15205d8;   // [V] -> "@~timer"
extern const char *g_15205e0;   // [V] -> "@~done"
extern char g_163b290[];        // [V] static buffer for the display name "%s%08x"

// INFERRED inline: effective string id of a signal id (inlined twice per
// iteration in sub_076e080).
static inline StringId32 Unk_SignalIdKey(const Unk_SsSignalId &id)
{
    if (!id.m_hasIndex)
        return id.m_sid;
    char buf[9];
    snprintf(buf, 9, "%08x", id.m_index);
    buf[8] = 0;
    return sub_0be8610(id.m_sid, buf, false);
}

// INFERRED inline: heap order (time, then insertion sequence); written so that a
// NaN time compares like the original (no early exit).
static inline bool Unk_PendingNotAfter(const Unk_SsPendingSignal &a, const Unk_SsPendingSignal &b)
{
    return a.m_time < b.m_time || (a.m_time == b.m_time && a.m_seq <= b.m_seq);
}

// @func 0x0076d5a0
// Constructor: every heap entry and set entry gets its id zeroed (Unk_SsSignalId()),
// counters cleared, lock released.
Unk_SsSignals::Unk_SsSignals()
{
    m_numPending = 0;
    m_raised.m_count = 0;
    m_raisedOnce.m_count = 0;
    m_nextSeq = 0;
    m_nextIndex = 0;
    __sync_lock_test_and_set(&m_lock, (I64)0);
    m_lockField10 = 0;
}

// @func 0x0076d8a0
// Empty function (sub_07739e0 calls it on the object: INFERRED destructor body).
void sub_076d8a0(Unk_SsSignals *p)
{
    (void)p;
}

// @func 0x0076d8b0
// Copy everything but the lock.  The heap count is clamped to 16, the set counts
// are not.
void Unk_SsSignals::operator=(const Unk_SsSignals &other)
{
    if (this != &other) {
        m_nextSeq = other.m_nextSeq;
        m_nextIndex = other.m_nextIndex;
        m_numPending = other.m_numPending < 16 ? other.m_numPending : 16;
        for (U32 i = 0; i < m_numPending; ++i) {
            m_pending[i].m_id.m_name = other.m_pending[i].m_id.m_name;
            m_pending[i].m_id.m_sid = other.m_pending[i].m_id.m_sid;
            m_pending[i].m_id.m_hasIndex = other.m_pending[i].m_id.m_hasIndex;
            m_pending[i].m_id.m_index = other.m_pending[i].m_id.m_index;
            m_pending[i].m_kind = other.m_pending[i].m_kind;
            m_pending[i].m_time = other.m_pending[i].m_time;
            m_pending[i].m_seq = other.m_pending[i].m_seq;
        }
        const U32 n1 = other.m_raised.m_count;
        for (U32 i = 0; i < n1; ++i) {
            m_raised.m_ids[i].m_name = other.m_raised.m_ids[i].m_name;
            m_raised.m_ids[i].m_sid = other.m_raised.m_ids[i].m_sid;
            m_raised.m_ids[i].m_hasIndex = other.m_raised.m_ids[i].m_hasIndex;
            m_raised.m_ids[i].m_index = other.m_raised.m_ids[i].m_index;
        }
        m_raised.m_count = n1;
        const U32 n2 = other.m_raisedOnce.m_count;
        for (U32 i = 0; i < n2; ++i) {
            m_raisedOnce.m_ids[i].m_name = other.m_raisedOnce.m_ids[i].m_name;
            m_raisedOnce.m_ids[i].m_sid = other.m_raisedOnce.m_ids[i].m_sid;
            m_raisedOnce.m_ids[i].m_hasIndex = other.m_raisedOnce.m_ids[i].m_hasIndex;
            m_raisedOnce.m_ids[i].m_index = other.m_raisedOnce.m_ids[i].m_index;
        }
        m_raisedOnce.m_count = n2;
    }
}

// @func 0x0076d9e0
// Schedule `id` to be raised at `time` (seconds).  Logged on channel
// (kind == 1) | 2.  A full heap (16) drops the signal; the sequence number is
// consumed anyway.
void sub_076d9e0(Unk_SsSignals *p, I32 kind, float time, Unk_SsSignalId id)
{
    Unk_SpinLockAcquire(&p->m_lock);
    const char *name = id.m_name;
    if (id.m_hasIndex) {
        name = g_163b290;
        sprintf(g_163b290, "%s%08x", id.m_name, id.m_index);
    }
    sub_0776450(&g_1642b90, (kind == 1) | 2, "Signal '%s' will be raised at %g sec", name, (double)time);

    const U32 seq = p->m_nextSeq++;
    U32 i = p->m_numPending;
    if (i < 16) {
        Unk_SsPendingSignal &e = p->m_pending[i];
        e.m_id.m_name = id.m_name;
        e.m_id.m_sid = id.m_sid;
        e.m_id.m_hasIndex = id.m_hasIndex;
        e.m_id.m_index = id.m_index;
        e.m_time = time;
        e.m_seq = seq;
        e.m_kind = kind;
        p->m_numPending++;
        while (i != 0) {
            const U32 parent = (i - 1) >> 1;
            if (Unk_PendingNotAfter(p->m_pending[parent], p->m_pending[i]))
                break;
            Unk_SsPendingSignal tmp = p->m_pending[i];
            p->m_pending[i] = p->m_pending[parent];
            p->m_pending[parent] = tmp;
            i = parent;
        }
    }
    __sync_lock_test_and_set(&p->m_lock, (I64)0);
}

// @func 0x0076dc60
// New id {name, sid} with a fresh unique index.
Unk_SsSignalId sub_076dc60(Unk_SsSignals *p, const char *name, StringId32 sid)
{
    Unk_SpinLockAcquire(&p->m_lock);
    Unk_SsSignalId id;
    id.m_name = name;
    id.m_sid = sid;
    id.m_index = ++p->m_nextIndex;
    id.m_hasIndex = true;
    __sync_lock_test_and_set(&p->m_lock, (I64)0);
    return id;
}

// @func 0x0076dd10
// New "@~timer" id (SID 0xfbe5e117) with a fresh unique index (wait-frames etc.).
Unk_SsSignalId sub_076dd10(Unk_SsSignals *p)
{
    const char *name = g_15205d8;
    Unk_SpinLockAcquire(&p->m_lock);
    Unk_SsSignalId id;
    id.m_name = name;
    id.m_sid = 0xfbe5e117;
    id.m_index = ++p->m_nextIndex;
    id.m_hasIndex = true;
    __sync_lock_test_and_set(&p->m_lock, (I64)0);
    return id;
}

// @func 0x0076ddd0
// "@~done" id (SID 0x111b579e) indexed by the I16 at (*(pTrack+0x18))+4.
// UNRESOLVED: pTrack is presumably a track instance (TU 762); raw access because
// its layout belongs to that TU.
Unk_SsSignalId sub_076ddd0(const void *pTrack)
{
    const U8 *p18 = *(const U8 *const *)((const U8 *)pTrack + 0x18);
    Unk_SsSignalId id;
    id.m_name = g_15205e0;
    id.m_sid = 0x111b579e;
    id.m_index = *(const I16 *)(p18 + 4);
    id.m_hasIndex = true;
    return id;
}

// @func 0x0076de00
bool sub_076de00(Unk_SsSignals *p, StringId32 sid)
{
    Unk_SpinLockAcquire(&p->m_lock);
    Unk_SsSignalId key;
    key.m_name = "<unknown>";
    key.m_sid = sid;
    key.m_index = 0;
    key.m_hasIndex = false;
    Unk_SsSignalId *found = sub_076e080(&p->m_raised, &key);
    __sync_lock_test_and_set(&p->m_lock, (I64)0);
    return found != &p->m_raised.m_ids[p->m_raised.m_count];
}

// @func 0x0076dec0
bool sub_076dec0(Unk_SsSignals *p, StringId32 sid)
{
    Unk_SpinLockAcquire(&p->m_lock);
    Unk_SsSignalId key;
    key.m_name = "<unknown>";
    key.m_sid = sid;
    key.m_index = 0;
    key.m_hasIndex = false;
    Unk_SsSignalId *found = sub_076e080(&p->m_raisedOnce, &key);
    __sync_lock_test_and_set(&p->m_lock, (I64)0);
    return found != &p->m_raisedOnce.m_ids[p->m_raisedOnce.m_count];
}

// @func 0x0076df80
// Remove `id` from m_raised, keeping the order of the rest.
void sub_076df80(Unk_SsSignals *p, Unk_SsSignalId id)
{
    Unk_SpinLockAcquire(&p->m_lock);
    Unk_SsSignalSet &set = p->m_raised;
    Unk_SsSignalId *found = sub_076e080(&set, &id);
    if (found != &set.m_ids[set.m_count]) {
        const U32 last = --set.m_count;
        for (U32 i = (U32)(found - set.m_ids); i < last; ++i) {
            set.m_ids[i].m_name = set.m_ids[i + 1].m_name;
            set.m_ids[i].m_sid = set.m_ids[i + 1].m_sid;
            set.m_ids[i].m_hasIndex = set.m_ids[i + 1].m_hasIndex;
            set.m_ids[i].m_index = set.m_ids[i + 1].m_index;
        }
    }
    __sync_lock_test_and_set(&p->m_lock, (I64)0);
}

// @func 0x0076e080
// Linear search by effective id (recomputed for both sides on every step).
Unk_SsSignalId *sub_076e080(Unk_SsSignalSet *set, const Unk_SsSignalId *key)
{
    U32 i = 0;
    for (; i < set->m_count; ++i) {
        const StringId32 k = Unk_SignalIdKey(*key);
        if (k == Unk_SignalIdKey(set->m_ids[i]))
            break;
    }
    return &set->m_ids[i];
}

// @func 0x0076e180
void sub_076e180(Unk_SsSignals *p)
{
    Unk_SpinLockAcquire(&p->m_lock);
    p->m_raised.m_count = 0;
    __sync_lock_test_and_set(&p->m_lock, (I64)0);
}

// @func 0x0076e200
void sub_076e200(Unk_SsSignals *p)
{
    Unk_SpinLockAcquire(&p->m_lock);
    p->m_nextSeq = 0;
    p->m_raisedOnce.m_count = 0;
    __sync_lock_test_and_set(&p->m_lock, (I64)0);
}

// @func 0x0076e290
// Copy the earliest pending signal to *pOut (to a function-local static when NULL)
// and return whether it is due at `now`.  False when nothing is pending.
bool sub_076e290(Unk_SsSignals *p, float now, Unk_SsPendingSignal *pOut)
{
    Unk_SpinLockAcquire(&p->m_lock);
    if (pOut == NULL) {
        static Unk_SsPendingSignal s_dummy;   // g_163b260, guard g_163b288 [V]
        pOut = &s_dummy;
    }
    bool due;
    if (p->m_numPending == 0) {
        due = false;
    } else {
        pOut->m_id.m_name = p->m_pending[0].m_id.m_name;
        pOut->m_id.m_sid = p->m_pending[0].m_id.m_sid;
        pOut->m_id.m_hasIndex = p->m_pending[0].m_id.m_hasIndex;
        pOut->m_id.m_index = p->m_pending[0].m_id.m_index;
        pOut->m_kind = p->m_pending[0].m_kind;
        *(U64 *)&pOut->m_time = *(const U64 *)&p->m_pending[0].m_time;   // time + seq as one qword [V]
        due = pOut->m_time <= now;
    }
    __sync_lock_test_and_set(&p->m_lock, (I64)0);
    return due;
}

// @func 0x0076e3a0
// Same as sub_076e290 without the lock.
bool sub_076e3a0(Unk_SsSignals *p, float now, Unk_SsPendingSignal *pOut)
{
    if (pOut == NULL) {
        static Unk_SsPendingSignal s_dummy;   // shares g_163b260 in the image [V]: one static
        pOut = &s_dummy;                      // UNRESOLVED (probably an inline header function)
    }
    if (p->m_numPending == 0)
        return false;
    pOut->m_id.m_name = p->m_pending[0].m_id.m_name;
    pOut->m_id.m_sid = p->m_pending[0].m_id.m_sid;
    pOut->m_id.m_hasIndex = p->m_pending[0].m_id.m_hasIndex;
    pOut->m_id.m_index = p->m_pending[0].m_id.m_index;
    pOut->m_kind = p->m_pending[0].m_kind;
    *(U64 *)&pOut->m_time = *(const U64 *)&p->m_pending[0].m_time;
    return pOut->m_time <= now;
}

// INFERRED inline: add id to a set unless present or full.
static inline void Unk_SignalSetAdd(Unk_SsSignalSet &set, const Unk_SsSignalId &id)
{
    Unk_SsSignalId *found = sub_076e080(&set, &id);
    const U32 n = set.m_count;
    if (n < 16 && found == &set.m_ids[n]) {
        found->m_name = id.m_name;
        set.m_ids[n].m_sid = id.m_sid;
        set.m_ids[n].m_hasIndex = id.m_hasIndex;
        set.m_ids[n].m_index = id.m_index;
        set.m_count = n + 1;
    }
}

// @func 0x0076e450
// Pop the earliest pending signal when it is due at `now`: record it as raised
// (m_raised only for kind 0, m_raisedOnce always) and return its id.
bool sub_076e450(Unk_SsSignals *p, float now, Unk_SsSignalId *pOut)
{
    Unk_SpinLockAcquire(&p->m_lock);
    bool result;
    if (p->m_numPending == 0) {
        result = false;
    } else {
        Unk_SsPendingSignal top = p->m_pending[0];
        if (top.m_time <= now) {
            const U32 last = --p->m_numPending;
            Unk_SsPendingSignal tmp = p->m_pending[0];
            p->m_pending[0] = p->m_pending[last];
            p->m_pending[last] = tmp;
            sub_076e6d0(p, 0);
            if (top.m_kind == 0)
                Unk_SignalSetAdd(p->m_raised, top.m_id);
            Unk_SignalSetAdd(p->m_raisedOnce, top.m_id);
            pOut->m_name = top.m_id.m_name;
            pOut->m_sid = top.m_id.m_sid;
            pOut->m_hasIndex = top.m_id.m_hasIndex;
            pOut->m_index = top.m_id.m_index;
            result = true;
        } else {
            result = false;
        }
    }
    __sync_lock_test_and_set(&p->m_lock, (I64)0);
    return result;
}

// @func 0x0076e6d0
// Heap sift-down from `index`.
void sub_076e6d0(Unk_SsSignals *p, U32 index)
{
    U32 child = index * 2 + 1;
    while (child < p->m_numPending) {
        const U32 right = index * 2 + 2;
        if (right < p->m_numPending) {
            const Unk_SsPendingSignal &l = p->m_pending[child];
            const Unk_SsPendingSignal &r = p->m_pending[right];
            if (!(l.m_time < r.m_time || (l.m_time == r.m_time && l.m_seq < r.m_seq)))
                child = right;
        }
        auto &parent = p->m_pending[index];
        auto &next = p->m_pending[child];
        if (!(next.m_time < parent.m_time ||
              (next.m_time == parent.m_time && next.m_seq < parent.m_seq)))
            return;
        // The heap exchanges the signal fields, leaving each slot's padding intact.
        auto copy = [](Unk_SsPendingSignal &dst, const Unk_SsPendingSignal &src) {
            dst.m_id.m_name = src.m_id.m_name;
            dst.m_id.m_sid = src.m_id.m_sid;
            dst.m_id.m_hasIndex = src.m_id.m_hasIndex;
            dst.m_id.m_index = src.m_id.m_index;
            dst.m_time = src.m_time;
            dst.m_seq = src.m_seq;
            dst.m_kind = src.m_kind;
        };
        Unk_SsPendingSignal tmp = next;
        copy(next, parent);
        copy(parent, tmp);
        if (right >= p->m_numPending)
            return;
        index = child;
        child = index * 2 + 1;
    }
}
