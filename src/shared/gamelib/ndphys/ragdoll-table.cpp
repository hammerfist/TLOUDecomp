// shared/src/gamelib/ndphys/ragdoll-table.cpp (TU 927, 0x8eb060..0x8eb281, 6 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// The table of logged-in ragdoll definitions: up to 16 entries (kMaxNumEntries) of
// { data pointer, name, name string id, reference count }, with the count in m_numEntries
// (both named by the assert text).  The entries (g_16b9280) and the count (g_16b9400) are
// addressed through separate GOT-style loads in the original, i.e. as external globals.
//
// Names with image evidence: LoginRagdoll (assert function name).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"

typedef int32_t  I32;
typedef uint32_t U32;

uint32_t StringToStringId(const char* str, bool flag);   // 0xbe85e0

#define RAGDOLL_TABLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/ragdoll-table.cpp"

// 0x18-byte table entry. [V]
struct Unk_RagdollEntry
{
    const void* m_pData;      // +0x00 key
    const char* m_name;       // +0x08
    U32         m_nameId;     // +0x10 StringToStringId(m_name, true)
    I32         m_refCount;   // +0x14
};

static const U32 kMaxNumEntries = 16;
extern Unk_RagdollEntry g_16b9280[kMaxNumEntries];   // entries
extern U32              g_16b9400;                   // m_numEntries

// @func 0x008eb060
// INFERRED: find the entry of a ragdoll (searched from the end).
Unk_RagdollEntry* sub_08eb060(const void* pData)
{
    for (I32 i = g_16b9400 - 1; i >= 0; i--) {
        if (g_16b9280[i].m_pData == pData)
            return &g_16b9280[i];
    }
    return NULL;
}

// @func 0x008eb0a0
// INFERRED: find a ragdoll by name id.
const void* sub_08eb0a0(U32 nameId)
{
    for (I32 i = g_16b9400 - 1; i >= 0; i--) {
        if (g_16b9280[i].m_nameId == nameId)
            return g_16b9280[i].m_pData;
    }
    return NULL;
}

// @func 0x008eb0e0
// INFERRED: add a reference to a ragdoll's entry.
void sub_08eb0e0(const void* pData)
{
    Unk_RagdollEntry* pEntry = sub_08eb060(pData);
    if (pEntry)
        pEntry->m_refCount++;
}

// @func 0x008eb130
// INFERRED: drop a reference to a ragdoll's entry.
void sub_08eb130(const void* pData)
{
    Unk_RagdollEntry* pEntry = sub_08eb060(pData);
    if (pEntry)
        pEntry->m_refCount--;
}

// @func 0x008eb180
// Name: DB 'LoginRagdoll' [string-evidence: assert function name, expression
// 'm_numEntries < kMaxNumEntries'].
void LoginRagdoll(const void* pData, const char* name)
{
    RECON_ASSERT(g_16b9400 < kMaxNumEntries, "m_numEntries < kMaxNumEntries", RAGDOLL_TABLE_FILE,
                 "LoginRagdoll", 0x41);
    Unk_RagdollEntry& e = g_16b9280[g_16b9400];
    e.m_pData = pData;
    e.m_name = name;
    e.m_nameId = StringToStringId(name, true);
    e.m_refCount = 0;
    g_16b9400++;
}

// @func 0x008eb220
// INFERRED: logout: swap-remove the ragdoll's entry.
void sub_08eb220(const void* pData)
{
    for (size_t i = 0; i < g_16b9400; i++) {
        if (g_16b9280[i].m_pData == pData) {
            g_16b9400--;
            // UNRESOLVED: the original copies the two pointers as one 16-byte move and the
            // two 32-bit fields separately; neither a struct nor a member-wise copy reproduces it.
            g_16b9280[i] = g_16b9280[g_16b9400];
            return;
        }
    }
}
