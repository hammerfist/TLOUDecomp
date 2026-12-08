// TU 1383: c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/text/stringid-selection.cpp
//
// A small, spin-locked, unordered set of string ids over caller-supplied storage.
// Class name from the TU's own assert message ("... a StringIdSelection object");
// member names m_capacity / m_pIds from the assert expression in InitSelection.
// Method names other than InitSelection are not known (sub_ placeholders).

#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"
#include "unk/text.h"

// @func 0x00bea8b0 sym=_ZL11sub_0bea8b0PcmPKcz
// @func 0x00bea970 sym=_ZL11sub_0bea970PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bea8b0, sub_0bea970)

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/text/stringid-selection.cpp";

// INFERRED: inlined linear search shared by Add / Remove / Contains.
static inline int FindIndex(const StringIdSelection *s, uint32_t id)
{
    for (uint32_t i = 0; i < s->m_count; ++i) {
        if (s->m_pIds[i] == id)
            return (int)i;
    }
    return -1;
}

// @func 0x00beaa90
// Constructor shape: clears capacity/count/storage and initialises the lock.
StringIdSelection::StringIdSelection()
{
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);   // xchg [+0x10], 0
    m_lock.field_10 = 0;
    m_capacity = 0;
    m_count = 0;
    m_pIds = NULL;
}

// @func 0x00beaab0
// Clears capacity/count/storage without taking the lock.  UNRESOLVED: role
// (destructor body or a reset; 3 callers).
void StringIdSelection::sub_0beaab0()
{
    m_capacity = 0;
    m_count = 0;
    m_pIds = NULL;
}

// @func 0x00beaac0
void StringIdSelection::InitSelection(uint32_t capacity, uint32_t *pStorage)
{
    if (capacity != 0) {
        if (!(m_capacity == 0 && m_pIds == NULL)) {
            RECON_ASSERTF(false, "capacity == 0 || (m_capacity == 0 && m_pIds == NULL)", kFile,
                          "InitSelection", 0x32,
                          "Attempt to re-initialize a StringIdSelection object");
        }
        RECON_ASSERT(pStorage != NULL, "capacity == 0 || pStorage != NULL", kFile,
                     "InitSelection", 0x33);
    }
    m_capacity = capacity;
    m_count = 0;
    m_pIds = pStorage;
}

// @func 0x00beab90
// Adds a non-zero id if it is not present and there is room.
void StringIdSelection::sub_0beab90(uint32_t id)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    if (id != 0 && FindIndex(this, id) < 0 && m_count < m_capacity)
        m_pIds[m_count++] = id;
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00beac50
// Removes an id: the last element moves into its slot and the vacated slot is zeroed.
void StringIdSelection::sub_0beac50(uint32_t id)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    int idx = FindIndex(this, id);
    if (idx >= 0) {
        --m_count;
        m_pIds[idx] = m_pIds[m_count];
        m_pIds[m_count] = 0;
    }
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00bead10
bool StringIdSelection::sub_0bead10(uint32_t id)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    bool found = FindIndex(this, id) >= 0;
    Unk_SpinLockRelease(&m_lock.m_word);
    return found;
}

// @func 0x00beadc0
void StringIdSelection::sub_0beadc0()
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    m_count = 0;
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00beae30
// Copies up to maxCount ids into out; returns the number copied.
uint32_t StringIdSelection::sub_0beae30(uint32_t *out, uint32_t maxCount)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    uint32_t n = m_count;
    if (n > maxCount)
        n = maxCount;
    memcpy(out, m_pIds, (size_t)n * 4);
    Unk_SpinLockRelease(&m_lock.m_word);
    return n;
}
