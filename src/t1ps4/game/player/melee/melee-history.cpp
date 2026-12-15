// t1ps4/src/game/player/melee/melee-history.cpp (TU 581, 0x5c1c90..0x5c1ee1, 4 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// A melee history: up to 32 (id, value) pairs seeded from the script symbol
// *melee-history-map* (string id 0xac4e1e7f) and updated as melee moves are used.
//
// Names with image evidence: Init (assert function name), pHistoryMap, m_count,
// kMaxEntries (assert text '*melee-history-map*', 'pHistoryMap->m_count < kMaxEntries').
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"

#define MELEE_HISTORY_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/melee/melee-history.cpp"

void* LookupPointerOrDefault(uint32_t id, void* def);   // 0xbc4cb0

// *melee-history-map* script data. [V]
struct Unk_MeleeHistoryValue
{
    uint32_t m_value;     // +0x00
    bool     m_restore;   // +0x04 copied back by sub_05c1dc0 [I role]
};
struct Unk_MeleeHistoryMap
{
    uint32_t                m_count;       // +0x00
    uint32_t                pad_04;
    uint32_t*               m_pIds;        // +0x08
    Unk_MeleeHistoryValue** m_pValues;     // +0x10
};

// Network / replication settings (g_15dee08, other TU). [V +0x32]
struct Unk_15dee08
{
    uint8_t pad_00[0x32];
    uint8_t m_32;         // gates the notifications below [I]
};
extern Unk_15dee08 g_15dee08;

// Type record of the class sub_05c1dc0 tests its object against (+0x14 index). [V]
struct Unk_TypeClass
{
    uint8_t  pad_00[0x14];
    uint32_t m_index;     // +0x14
};
extern Unk_TypeClass g_156feb0;

struct Unk_TypedObject
{
    uint8_t        pad_00[0x38];
    const uint8_t* m_pTypeRecord;   // +0x38 type record, ancestor bit set at +0x20
};
void* sub_0095be0(Unk_TypedObject* pObj);   // npc.cpp
void  sub_041aa70(void* p);
void  sub_041a730(void* p, uint32_t key, uint32_t value);

class Unk_MeleeHistory
{
public:
    enum { kMaxEntries = 0x20 };

    void Init();
    void Restore(Unk_TypedObject* pObj, bool notify);
    void Set(uint32_t id, uint32_t value, void* pObj, bool notify);

    uint32_t m_ids[kMaxEntries];      // +0x000
    uint32_t m_values[kMaxEntries];   // +0x080
    uint32_t m_count;                 // +0x100
};

// @func 0x005c1c90
// Name: Init [string-evidence: assert function name, expression
// 'pHistoryMap->m_count < kMaxEntries', message 'Too many entries in *melee-history-map*'].
// Callers sub_00969d0, sub_03a87e0, sub_05fc8d0.
void Unk_MeleeHistory::Init()
{
    __builtin_memset(this, 0, offsetof(Unk_MeleeHistory, m_count));
    m_count = 0;
    Unk_MeleeHistoryMap* pHistoryMap = (Unk_MeleeHistoryMap*)LookupPointerOrDefault(0xac4e1e7f, NULL);
    if (!pHistoryMap)
        return;
    RECON_ASSERTF(pHistoryMap->m_count < kMaxEntries, "pHistoryMap->m_count < kMaxEntries", MELEE_HISTORY_FILE,
                  "Init", 0x1e, "Too many entries in *melee-history-map*\n");
    for (uint64_t i = 0; i < pHistoryMap->m_count && i < kMaxEntries; i++) {
        m_ids[m_count] = pHistoryMap->m_pIds[i];
        m_values[m_count] = pHistoryMap->m_pValues[i]->m_value;
        m_count++;
    }
}

// @func 0x005c1dc0
// Copies the flagged script values back, then notifies when the object is of class
// g_156feb0.  Roles INFERRED.  Callers sub_041a990, sub_05d49b0.
void Unk_MeleeHistory::Restore(Unk_TypedObject* pObj, bool notify)
{
    Unk_MeleeHistoryMap* pHistoryMap = (Unk_MeleeHistoryMap*)LookupPointerOrDefault(0xac4e1e7f, NULL);
    if (pHistoryMap) {
        for (uint32_t i = 0; i < pHistoryMap->m_count && i < m_count; i++) {
            if (m_ids[i] == pHistoryMap->m_pIds[i]) {
                Unk_MeleeHistoryValue* pValue = pHistoryMap->m_pValues[i];
                if (pValue->m_restore)
                    m_values[i] = pValue->m_value;
            }
        }
    }
    if (notify && g_15dee08.m_32) {
        uint64_t index = g_156feb0.m_index;
        uint64_t word = ((const uint64_t*)(pObj->m_pTypeRecord + 0x20))[index >> 6];
        if ((word >> (index & 63)) & 1)
            sub_041aa70(sub_0095be0(pObj));
    }
}

// @func 0x005c1e90
// Callers sub_041a640, sub_04d9620, $script::set-melee-history.
void Unk_MeleeHistory::Set(uint32_t id, uint32_t value, void* pObj, bool notify)
{
    for (uint32_t i = 0; i < m_count; i++) {
        if (m_ids[i] == id) {
            m_values[i] = value;
            if (notify && g_15dee08.m_32)
                sub_041a730(pObj, id, value); // esi and edx survive the tail jump at 0x5c1ecb
            return;
        }
    }
}

// @func 0x005c1ee0
// Empty.  Callers sub_03ad260, sub_049e8a0.
void sub_05c1ee0()
{
}
