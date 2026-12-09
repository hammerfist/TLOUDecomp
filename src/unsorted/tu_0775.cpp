// Reconstruction of TU 775 (0x79ec40..0x79ee9b, 3 functions).  recon-level.
// No source-path string; between level.cpp (773) and level-mgr.cpp (776).
//
// What it is: expansion of level-set definitions into a want-load list
// (Unk_WantLoadList, want-load.cpp).  A level-set definition has a plain list of
// levels and a list of conditional groups; the first group whose script condition
// evaluates non-zero contributes its levels.  Callers: $cmd::loadlevelset and
// 0x793700 (load-registry.cpp).  Names UNRESOLVED.
#include "unk/level.h"
#include "unk/script.h"

// Appends one level to the list: kind 1, flag bit 0 from the level-set item.
// INFERRED: inline helper; the same sequence is inlined three times below.
static inline void AppendLevel(Unk_WantLoadList* pList, const Unk_LevelNameId* pItem)
{
    WantLoadInfo info(*pItem);
    info.m_kind = 1;
    info.m_flags = (info.m_flags & ~1) | (pItem->m_flags & 1);
    pList->m_entries[pList->m_count++] = info;   // no capacity check in the original [V]
}

// @func 0x0079ec40
// Appends every level of an array.  The first argument is not used.
void sub_079ec40(void* pUnused, const Unk_LevelNameIdArray* pLevels, Unk_WantLoadList* pList)
{
    (void)pUnused;
    for (Unk_LevelNameId** it = pLevels->m_pData; it != pLevels->m_pData + pLevels->m_count; ++it)
        AppendLevel(pList, *it);
}

// @func 0x0079ed00
// Appends the plain levels of a level set, then the levels of the first group whose
// condition holds.
void sub_079ed00(const Unk_LevelSetDef* pDef, Unk_WantLoadList* pList)
{
    for (U32 i = 0; i < pDef->m_numLevels; ++i)
        AppendLevel(pList, pDef->m_ppLevels[i]);

    for (Unk_LevelSetGroup** it = pDef->m_ppGroups; it != pDef->m_ppGroups + pDef->m_numGroups; ++it) {
        const Unk_LevelSetGroup* g = *it;
        if (EvalEx(g->m_pCondition, 0, NULL).m_i32 != 0) {
            for (Unk_LevelNameId** lv = g->m_ppLevels; lv != g->m_ppLevels + g->m_count; ++lv)
                AppendLevel(pList, *lv);
            return;
        }
    }
}

// @func 0x0079ee90
// Looks up a level-set definition by id in script module 0x3b928918 (NULL default).
const Unk_LevelSetDef* sub_079ee90(StringId32 id)
{
    return (const Unk_LevelSetDef*)sub_0bc4d50(id, 0x3b928918, NULL);
}
