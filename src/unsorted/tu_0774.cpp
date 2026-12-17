// Reconstruction of TU 774 (0x79ea80..0x79ec3f, 11 functions).  recon-level.
// No source-path string; the TU sits between level.cpp (773) and level-mgr.cpp (776).
//
// What it is: out-of-line copies of the schema-property accessors of an entity
// spawner (the property table at EntitySpawner+0x68).  A table is a sorted array of
// 16-byte {key, value*} records (binary search on the key); a value is a tagged
// union with the type in its first U16 and a pointer to the payload at +8.  The
// typed getters return the payload when the type matches and *pDef otherwise.
// 0x79eb70 and 0x79eba0 are byte-identical (two instantiations of one template or
// inline function [I]).  Class and function names UNRESOLVED.
#include "unk/level.h"

// @func 0x0079ea80
// Find: binary search for the first record whose key is not below `key`; the value
// when that record has exactly this key, else NULL.
Unk_EntityDbValue* sub_079ea80(const Unk_EntityDbTable* pTable, StringId32 key)
{
    const Unk_EntityDbRecord* recs = pTable->m_pRecords;
    I32 lo = 0;
    I32 n = pTable->m_count;
    while (n > 0) {
        I32 half = n / 2;
        if (recs[lo + half].m_key < key) {
            lo += half + 1;
            n = n - 1 - half;
        } else {
            n = half;
        }
    }
    if (lo == pTable->m_count)
        return NULL;
    if (recs[lo].m_key != key)
        return NULL;
    return recs[lo].m_pValue;
}

// @func 0x0079eae0
// Lower bound: first record whose key is not below `key` (may be the end).
Unk_EntityDbRecord* sub_079eae0(const Unk_EntityDbTable* pTable, StringId32 key)
{
    I32 lo = 0;
    I32 n = pTable->m_count;
    while (n > 0) {
        I32 half = n / 2;
        if (pTable->m_pRecords[lo + half].m_key < key) {
            lo += half + 1;
            n = n - 1 - half;
        } else {
            n = half;
        }
    }
    return &pTable->m_pRecords[lo];
}

// @func 0x0079eb30
// End of the record array.
Unk_EntityDbRecord* sub_079eb30(const Unk_EntityDbTable* pTable)
{
    return pTable->m_pRecords + pTable->m_count;
}

// @func 0x0079eb40
// Integer value (type 1), else *pDef.
I32 sub_079eb40(const Unk_EntityDbValue* v, const I32* pDef)
{
    if (v->m_type == 1)
        pDef = (const I32*)v->m_pData;
    return *pDef;
}

// @func 0x0079eb50
// Boolean: an integer value (type 1) is true when non-zero, else *pDef.
bool sub_079eb50(const Unk_EntityDbValue* v, const bool* pDef)
{
    if (v->m_type == 1)
        return *(const I32*)v->m_pData != 0;
    return *pDef;
}

// @func 0x0079eb70
// String id: type 0xd is stored directly; a string (type 5) is hashed with
// StringToStringId(str, true), an empty or NULL string gives 0; else *pDef.
// Byte-identical to 0x79eba0 (this copy has no callers).
StringId32 sub_079eb70(const Unk_EntityDbValue* v, const StringId32* pDef)
{
    if (v->m_type == 0xd)
        return *(const StringId32*)v->m_pData;
    if (v->m_type != 5)
        return *pDef;
    const char* str = *(const char* const*)v->m_pData;
    if (str == NULL || *str == '\0')
        return 0;
    return StringToStringId(str, true);
}

// @func 0x0079eba0
// Same as 0x79eb70 (75 callers).
StringId32 sub_079eba0(const Unk_EntityDbValue* v, const StringId32* pDef)
{
    if (v->m_type == 0xd)
        return *(const StringId32*)v->m_pData;
    if (v->m_type != 5)
        return *pDef;
    const char* str = *(const char* const*)v->m_pData;
    if (str == NULL || *str == '\0')
        return 0;
    return StringToStringId(str, true);
}

// @func 0x0079ebd0
// String value (type 5), else *pDef.
const char* sub_079ebd0(const Unk_EntityDbValue* v, const char* const* pDef)
{
    if (v->m_type == 5)
        pDef = (const char* const*)v->m_pData;
    return *pDef;
}

// @func 0x0079ebe0
// Float: an integer (type 1) is converted, a float (type 4) is returned as is,
// else *pDef.
float sub_079ebe0(const Unk_EntityDbValue* v, const float* pDef)
{
    if (v->m_type != 1) {
        if (v->m_type == 4)
            return *(const float*)v->m_pData;
        return *pDef;
    }
    return (float)*(const I32*)v->m_pData;
}

// @func 0x0079ec10
// 16-byte vector (types 7, 8, 9: [I] point / vector / quaternion), else *pDef.
// Result returned through the hidden pointer.
Unk_Vec4 sub_079ec10(const Unk_EntityDbValue* v, const Unk_Vec4* pDef)
{
    if ((unsigned)(v->m_type - 7) < 3)
        pDef = (const Unk_Vec4*)v->m_pData;
    return *pDef;
}

// @func 0x0079ec30
// Pointer to the integer payload (type 1), else pDef.  Callers: IncWalkSpawnerData /
// DecWalkSpawnerData.
const I32* sub_079ec30(const Unk_EntityDbValue* v, const I32* pDef)
{
    if (v->m_type == 1)
        pDef = (const I32*)v->m_pData;
    return pDef;
}
