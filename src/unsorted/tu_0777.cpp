// Reconstruction of TU 777 (0x7a3700..0x7a3b1a, 7 functions).  recon-level.
// No source-path string; between level-mgr.cpp (776) and level-def.cpp (778).
//
// What it is: typed parameter records {key, type, value} (Unk_ParamEntry, 16 bytes;
// types 1 int, 2 float, 3 string, 4 string id) with a key search, typed getters
// that convert between int and float, and a copy of matching values into a
// definition list (terminated by key 0) whose own type selects the conversion.
// The getters return a pointer: either to the entry's own value, to a converted
// copy in a function-local static (bss 0x1644390..0x16443b8), or the default.
// Names UNRESOLVED.
#include "unk/level.h"

// Holder types: the two string-like statics are guarded (thread-safe static
// initialisation with __cxa_guard_*), so their types have user-provided
// constructors.  INFERRED types; the guard bytes are 0x16443a8 / 0x16443b8.
struct Unk_ParamStringHolder
{
    const char* m_value;
    Unk_ParamStringHolder() : m_value(NULL) {}
};
struct Unk_ParamSidHolder
{
    StringId32 m_value;
    Unk_ParamSidHolder() {}   // empty: the guarded initialisation stores nothing [V 0x7a3830]
};

// @func 0x007a3700
// Linear search of `count` entries for `key`; NULL when absent.
const Unk_ParamEntry* sub_07a3700(StringId32 key, I32 count, const Unk_ParamEntry* pEntries)
{
    const Unk_ParamEntry* pResult = NULL;
    for (I32 i = 0; i < count; ++i) {
        if (pEntries[i].m_key == key) {
            pResult = &pEntries[i];
            break;
        }
    }
    return pResult;
}

// @func 0x007a3730
// As int: int entries are copied, float entries truncated; else pDef.
const I32* sub_07a3730(const Unk_ParamEntry* e, const I32* pDef)
{
    static I32 s_fromInt;     // 0x1644390
    static I32 s_fromFloat;   // 0x1644394
    // Q14: the exclusive type tests are written in the reverse of the order the original compares them.
    if (e->m_type == 1) {
        s_fromInt = e->m_value.i;
        return &s_fromInt;
    }
    if (e->m_type == 2) {
        s_fromFloat = (I32)e->m_value.f;
        return &s_fromFloat;
    }
    return pDef;
}

// @func 0x007a3770
// As bool: int entries, non-zero is true; else pDef.
const bool* sub_07a3770(const Unk_ParamEntry* e, const bool* pDef)
{
    static bool s_value;      // 0x1644398
    if (e->m_type == 1) {
        s_value = e->m_value.i != 0;
        return &s_value;
    }
    return pDef;
}

// @func 0x007a3790
// As float: int entries are converted (as unsigned 32-bit, the original zero-extends
// before vcvtsi2ss), float entries are returned in place; else pDef.
const float* sub_07a3790(const Unk_ParamEntry* e, const float* pDef)
{
    static float s_value;     // 0x164439c
    // Q14: the exclusive type tests are written in the reverse of the order the original compares them.
    if (e->m_type == 2)
        return &e->m_value.f;
    if (e->m_type == 1) {
        s_value = (float)(U32)e->m_value.i;
        return &s_value;
    }
    return pDef;
}

// @func 0x007a37d0
// As string: string entries are copied into a guarded static; else pDef.
const char* const* sub_07a37d0(const Unk_ParamEntry* e, const char* const* pDef)
{
    if (e->m_type == 3) {
        static Unk_ParamStringHolder s_value;   // 0x16443a0, guard 0x16443a8
        s_value.m_value = e->m_value.s;
        return &s_value.m_value;
    }
    return pDef;
}

// @func 0x007a3830
// As string id: strings are hashed with StringToStringId(str, true), string ids
// copied; else pDef.  The guarded static is initialised before the type test.
const StringId32* sub_07a3830(const Unk_ParamEntry* e, const StringId32* pDef)
{
    static Unk_ParamSidHolder s_value;          // 0x16443b0, guard 0x16443b8
    // Q14: the exclusive type tests are written in the reverse of the order the original compares them.
    if (e->m_type == 4)
        s_value.m_value = e->m_value.sid;
    else if (e->m_type == 3)
        s_value.m_value = StringToStringId(e->m_value.s, true);
    else
        return pDef;
    return &s_value.m_value;
}

// @func 0x007a38a0
// For each of `count` entries, every definition with the same key (definition list
// ends at key 0) receives the entry's value converted to the definition's type.
// Nothing happens when count <= 0 or either pointer is NULL.
void sub_07a38a0(Unk_ParamEntry* pDefs, const Unk_ParamEntry* pEntries, I32 count)
{
    if (count <= 0 || pDefs == NULL || pEntries == NULL)
        return;
    for (I32 n = 0; n != count; ++n) {
        const Unk_ParamEntry* e = &pEntries[n];
        for (U32 i = 0; pDefs[i].m_key != 0; ++i) {
            Unk_ParamEntry* d = &pDefs[i];
            if (d->m_key != e->m_key)
                continue;
            switch (d->m_type) {
            case 1:
                d->m_value.i = *sub_07a3730(e, &d->m_value.i);
                break;
            case 2:
                d->m_value.f = *sub_07a3790(e, &d->m_value.f);
                break;
            case 3:
                d->m_value.s = *sub_07a37d0(e, &d->m_value.s);
                break;
            case 4:
                d->m_value.sid = *sub_07a3830(e, &d->m_value.sid);
                break;
            }
        }
    }
}
