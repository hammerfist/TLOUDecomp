// Fact manager declarations (shared/src/gamelib/facts/fact-manager.cpp, TU 767), as seen from
// callers outside that TU.  NOT an original header.  TU 767 is not reconstructed.
// Owner: o55-caudio-1 (first author, for common/audio/vox-remap.cpp).  Others may append; do
// not reorder existing declarations.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
#ifndef UNK_FACTS_H
#define UNK_FACTS_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // Unk_BoxedValue, U32, I32

// Two boxed values handed to sub_077d730 as the query (0x20 bytes) [V vox-remap.cpp 0x2f1fb].
// sub_077ee90 clears both and gives the second the type 3; vox-remap.cpp stores a U32 in the
// second and sub_0017b70 fills the first (type 2).  Roles INFERRED.
struct Unk_FactQuery
{
    Unk_BoxedValue m_args[2];
};
void sub_077ee90(Unk_FactQuery* pQuery);   // 0x77ee90 [V] initialise (+0, +0xc, +0x10 = 0; +0x1c = 3)

// The object at 0x1643645 passed as sub_077d730's first argument (nd-game-object.cpp keeps a
// private byte-array view of the same address).
extern uint8_t g_1643645[];

// 0x77d730: returns the index of the matching entry of pList (count entries), or -1.  Seven
// arguments [V abi: six registers + one stack slot]; roles of pContext / p6 / a7 UNRESOLVED.
// a7 is a bool (only its low byte is read and tested against 1 [V 0x77d84e]; changed from I32 by
// o55-gcut-1 when TU 767 was reconstructed).  pContext is the caller's local FactDictionary,
// pList the FactRule array, p6 an optional Unk_FactMatchResult array (one per rule).
I32 sub_077d730(void* pFactMgr, U32 count, void** pList, void* pContext, Unk_FactQuery* pQuery,
                void* p6, bool a7);


// ===========================================================================
// TU 767 fact-manager.cpp (reconstructed by o55-gcut-1: src/shared/gamelib/facts/fact-manager.cpp).
// Names: FactManager, FactDictionary, s_priv, m_initialized, m_numFactions [N: assert and message
// text of the TU].  Everything else is a placeholder.
// ===========================================================================

// The 3-byte object at 0x1643645 (declared above as g_1643645[]); constructor 0x77c040.
struct FactManager
{
    U8 field_00;   // +0x00 [V] cleared by the constructor; read by nd-game-object.cpp
    U8 field_01;   // +0x01 [V] cleared by the constructor; read by nd-game-object.cpp
    U8 field_02;   // +0x02 [V] when set, 0x77bff0 prints the high-water marks
};

// One map-array node (0x18 bytes): key + BoxedValue.  The default constructor clears the value
// (+0x08 / +0x14 [V 0x77c0a0]); the copy constructor copies the value with sub_0becd80 and the
// assignment is memberwise [V QuickSort 0x77eec0].
struct FactEntry
{
    StringId32     m_key;     // +0x00 [V] sorted ascending (unsigned compare)
    U32            pad_04;
    Unk_BoxedValue m_value;   // +0x08 [V] m_type 0 = no value

    FactEntry() { m_value.m_value = 0; m_value.m_type = 0; }
    // The key is read after the value argument is built, so it is taken by reference [V 0x4f491b].
    FactEntry(const StringId32& key, const Unk_BoxedValue& v) : m_key(key)
    { sub_0becd80(Unk_AsBoxed(&m_value), Unk_AsBoxed(&v)); }
    FactEntry(const FactEntry& o) : m_key(o.m_key)
    { sub_0becd80(Unk_AsBoxed(&m_value), Unk_AsBoxed(&o.m_value)); }
    // Memberwise: the key dword and the 16 value bytes, never pad_04 [V 0x77f38e, 0x77dab6].
    FactEntry& operator=(const FactEntry& o) { m_key = o.m_key; m_value = o.m_value; return *this; }
};

// FactDictionary [N: message 0x1117de3]: a sorted MapArray<StringId32, BoxedValue> (map-array.h
// [N: '.\corelib/containers/map-array.h' asserts]).  Same layout as Unk_SsWatchArray (an
// SsInstance's dictionary, state-script.h).
struct FactDictionary
{
    FactEntry* m_entries;    // +0x00 [V]
    U64        m_capacity;   // +0x08 [V] [N 'm_capacity' map-array.h 'Copy']
    U64        m_count;      // +0x10 [V] [N 'other.m_count']

    // INFERRED inline lookup (map-array.h): lower bound with a signed halving count, unsigned
    // key compare [V 0x77c4c0].
    I32 LowerBound(StringId32 key) const
    {
        I32 lo = 0;
        I32 n = (I32)m_count;
        while (n > 0) {
            I32 half = n / 2;
            I32 mid = lo + half;
            if (m_entries[mid].m_key < key) {
                lo = mid + 1;
                n = n - half - 1;
            } else {
                n = half;
            }
        }
        return lo;
    }
    FactEntry* FindEntry(StringId32 key) const
    {
        I64 i = LowerBound(key);
        if ((U64)i < m_count && m_entries[i].m_key == key)
            return &m_entries[i];
        return NULL;
    }
    // The value, or NULL when the key is absent or its value is empty (type 0).
    Unk_BoxedValue* Find(StringId32 key) const
    {
        FactEntry* e = FindEntry(key);
        if (e && e->m_value.m_type != 0)
            return &e->m_value;
        return NULL;
    }
};

FactDictionary* sub_077c0f0(void* pMgr, const FactDictionary* pOther, U32 extra); // 0x77c0f0 [V]

// map-array.h Set instance emitted in TU 1 (assert file '../../shared/src\corelib/containers/
// map-array.h', function 'Set', 'exceeded MapArray capacity of %u'): insert or overwrite; returns
// (node, inserted) in rax:dl [V 0x7480].
struct Unk_FactSetResult
{
    FactEntry* m_pEntry;
    bool       m_inserted;
};
Unk_FactSetResult sub_0007480(FactDictionary* pDict, const FactEntry* pEntry);

// Key of a criterion (0xc bytes) [V 0x77d3a0, 0x77dea0].
struct Unk_FactKey
{
    StringId32 m_dictId;   // +0x00 [V] 0 = search the local / script / global chain
    StringId32 m_factId;   // +0x04 [V]
    I32        m_op;       // +0x08 [V] 0 value, 1 'seconds-since', 2 'region', 3 'distance' [N op names]
};

// Criteria of a rule [V 0x77d060 (evaluation), 0x77e300 (printing)].
struct Unk_FactFloatCriterion      // 0x1c bytes
{
    Unk_FactKey m_key;     // +0x00
    I32         m_negate;  // +0x0c [V] the test fails when (min < v < max) equals this
    float       m_min;     // +0x10 [V]
    float       m_max;     // +0x14 [V]
    U32         m_flags;   // +0x18 [V] bit0 min inclusive ('<='), bit1 max inclusive; folded into
                           //       m_min / m_max and cleared on first use
};
struct Unk_FactIntCriterion        // 0x14 bytes
{
    Unk_FactKey m_key;     // +0x00
    I32         m_negate;  // +0x0c [V] 'is' / 'is-not'
    I32         m_value;   // +0x10 [V] compared with the value as I32
};
struct Unk_FactExistsCriterion     // 0x10 bytes
{
    Unk_FactKey m_key;     // +0x00
    I32         m_negate;  // +0x0c [V] 'exists' / 'does-not-exist'
};
struct Unk_FactRule
{
    Unk_FactFloatCriterion*  m_floatCrit;    // +0x00 [V]
    I32                      m_numFloat;     // +0x08 [V]
    U32                      pad_0c;
    Unk_FactIntCriterion*    m_intCrit;      // +0x10 [V]
    I32                      m_numInt;       // +0x18 [V]
    U32                      pad_1c;
    Unk_FactExistsCriterion* m_existsCrit;   // +0x20 [V]
    I32                      m_numExists;    // +0x28 [V]
    I32                      field_2c;       // +0x2c [V] only added into the specificity
    float                    m_weight;       // +0x30 [V] random-pick weight
    bool                     m_prepared;     // +0x34 [V] float bounds folded
};

// Outcome of one rule evaluation (0x20 bytes, stride 0x20 [V 0x77d7d8]).
struct Unk_FactMatchResult
{
    I32            m_failKind;   // +0x00 [V] 0 passed, 1 value, 2 fact not found, 3 wrong data type
    I32            m_critType;   // +0x04 [V] 0 float, 1 int, 2 exists (3 with m_failKind 0)
    I32            m_index;      // +0x08 [V] failing criterion, -1 when passed
    U32            pad_0c;
    Unk_BoxedValue m_value;      // +0x10 [V] offending value (kind 1)
};

// Options of the rule printer 0x77e300 [V].  Roles of the bytes INFERRED from their use.
struct Unk_FactPrintOptions
{
    const Unk_FactMatchResult* m_pResult;   // +0x00 [V] marks the failing criterion
    I32                        m_indent;    // +0x08 [V] indent of continuation lines (+2)
    bool                       field_0c;    // +0x0c [V] print only the failing criterion
    bool                       field_0d;    // +0x0d [V] one criterion per line
    bool                       field_0e;    // +0x0e [V] colour the failing criterion
};

// TU 767 functions (the first argument of the members is the FactManager object g_1643645,
// unused unless noted).
void            sub_077c040(FactManager* pMgr);                                  // constructor
FactDictionary* GetDictionary(void* pMgr, StringId32 dictId);                    // 0x77c310 [N]
Unk_BoxedValue* sub_077c4c0(void* pMgr, StringId32 factId, const FactDictionary* pDict);
Unk_BoxedValue* sub_077c6c0(void* pMgr, StringId32 factId, const FactDictionary* pLocal,
                            const Unk_FactQuery* pQuery);
void            sub_077c530(void* pMgr, StringId32 factId, FactDictionary* pDict, float delta);  // 'AddToFactValue'
Unk_BoxedValue* sub_077d3a0(void* pMgr, const Unk_FactKey* pKey, const FactDictionary* pLocal,
                            const Unk_FactQuery* pQuery, bool bDefault);          // 'ResolveFact'

// Dictionary of a process (same prototype as the definition in fact-manager.cpp).  Appended by
// o55-gagt-3 for faction.cpp.
FactDictionary* sub_077c210(void* pMgr, Process* p);

#endif // UNK_FACTS_H
