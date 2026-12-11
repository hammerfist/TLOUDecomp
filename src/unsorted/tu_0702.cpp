// Reconstruction of TU 702 (0x6ddba0..0x6de103, 20 functions).
// Reconstruction by o55-gunk-6.
// No source-path string (no asserts, no strings except "Clear").  The TU sits between
// ailib/posts/post-pathfinder.cpp (TU 701) and ailib/simple/simple-grid-hash.cpp (TU 703) and uses
// only ailib post code (AiPostAnalyzer::GetSelectorDef, TU 699 post helpers), so it belongs to
// ailib; the file name is not evidenced.
//
// Contents: debug-menu support for the AI post analyzer.  A menu (built by sub_06ddcc0, rebuilt
// through the menu's +0x68 callback sub_06ddc70) lists the criteria of the selector chosen in
// g_1520474.m_selectorId plus "Clear"; the chosen criterion id is kept in g_1520474.m_14.  A
// second part keeps one debug post (g_15204a0) and finds it again in a post set (sub_06ddf00).
// None of the functions has a direct caller outside the TU (menu callbacks and data references;
// no table referencing them was found): parameter types of the callbacks follow the dmenu item
// callback type (item, message; 4 = activate).
//
// Names with image evidence: none new (AiPostAnalyzer::GetSelectorDef is TU 700's).
#include <stddef.h>
#include <stdint.h>

#include "unk/startup.h"   // Unk_AllocContext, PushAllocator, PopAllocator
#include "unk/level.h"     // Unk_DMenu, Unk_DMenuItem, sub_0a29930, sub_0a2da80, sub_0a2db80, sub_0a2dc80, sub_0a29510
#include "unk/dmenu.h"     // Unk_DMenuNode
#include "unk/ailib.h"     // g_1520474, g_15204a0, Unk_AiPostSet, Unk_AiPostRef, AiPostAnalyzer

// [V] .bss 0x1615578, accessed rip-relative (internal): the menu built by sub_06ddcc0.
static Unk_DMenuNode* s_1615578;

// @func 0x006ddba0
void sub_06ddba0(U32 id)
{
    g_1520474.m_14 = id;
}

// @func 0x006ddbb0
void sub_06ddbb0()
{
    g_1520474.m_14 = 0;
}

// @func 0x006ddbc0
// INFERRED: the argument type (a record with the criterion id at +0x08, like the selector entries).
bool sub_06ddbc0(const Unk_PostSelectorEntry* pEntry)
{
    return g_1520474.m_14 == pEntry->m_id;
}

// @func 0x006ddbe0
U32 sub_06ddbe0()
{
    return g_1520474.m_14;
}

// @func 0x006ddbf0
// Criterion item callback: activating selects the item's criterion; otherwise reports whether it
// is the selected one.
bool sub_06ddbf0(Unk_DMenuItem* pItem, I32 msg)
{
    U32 id = (U32)pItem->m_data;
    if (msg == 4) {
        g_1520474.m_14 = id;
        return true;
    }
    return g_1520474.m_14 == id;
}

// @func 0x006ddc10
// "Clear" item callback.
bool sub_06ddc10(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 4) {
        g_1520474.m_14 = 0;
        return true;
    }
    return false;
}

// @func 0x006ddc30
// Selector item callback: activating selects the selector and notifies the criteria menu
// (slot +0x20).  UNRESOLVED: no reference to this callback was found.
bool sub_06ddc30(Unk_DMenuItem* pItem, I32 msg)
{
    U32 id = (U32)pItem->m_data;
    if (msg == 4) {
        g_1520474.m_selectorId = id;
        if (s_1615578)
            s_1615578->vf_20();
    }
    return g_1520474.m_selectorId == id;
}

void sub_06ddcc0(Unk_DMenu* pMenu);

// @func 0x006ddc70
// Menu rebuild callback (stored at menu +0x68 by sub_06ddcc0).
void sub_06ddc70(Unk_DMenu* pMenu)
{
    Unk_AllocContext ctx = { 0xa };
    PushAllocator(&ctx, "", 0, "");
    sub_0a2da80(pMenu);
    sub_06ddcc0(pMenu);
    PopAllocator();
}

// @func 0x006ddcc0
// Fills the criteria menu: one item per criterion of the selected selector (empty name, the
// criterion id as data), a separator and "Clear".
void sub_06ddcc0(Unk_DMenu* pMenu)
{
    const Unk_PostSelectorDef* pDef =
        (const Unk_PostSelectorDef*)AiPostAnalyzer::GetSelectorDef(g_1520474.m_selectorId, false);
    if (pDef) {
        U32 count = pDef->m_pList->m_count;
        for (U32 i = 0; i < count; i++) {
            Unk_PostSelectorEntry* pEntry = pDef->m_pList->m_ppEntries[i];
            Unk_DMenuItem* pItem = (Unk_DMenuItem*)operator new(0xa0);
            sub_0a29930(pItem, "", sub_06ddbf0, pEntry->m_id, 0);
            sub_0a2db80(pMenu, pItem);
        }
        Unk_DMenuItem* pSep = (Unk_DMenuItem*)operator new(0x90);
        sub_0a29510(pSep);
        sub_0a2dc80(pMenu, pSep);
        Unk_DMenuItem* pClear = (Unk_DMenuItem*)operator new(0xa0);
        sub_0a29930(pClear, "Clear", sub_06ddc10, 0, 0);
        sub_0a2dc80(pMenu, pClear);
    }
    *(void (**)(Unk_DMenu*))((U8*)pMenu + 0x68) = sub_06ddc70;
    s_1615578 = (Unk_DMenuNode*)pMenu;
}

// @func 0x006ddde0
// Empty.  UNRESOLVED: signature (no references).
void sub_06ddde0()
{
}

// @func 0x006dddf0
// Removes every item of the menu.
void sub_06dddf0(Unk_DMenu* pMenu)
{
    Unk_AllocContext ctx = { 0xa };
    PushAllocator(&ctx, "", 0, "");
    sub_0a2da80(pMenu);
    PopAllocator();
}

// @func 0x006dde30
// Empty.  UNRESOLVED: signature (no references).
void sub_06dde30()
{
}

// @func 0x006dde40
// Empty.  UNRESOLVED: signature (no references).
void sub_06dde40()
{
}

// @func 0x006dde50
// Returns 0.  UNRESOLVED: signature and return type (bool or 32-bit integer; no references).
bool sub_06dde50()
{
    return false;
}

static inline void Unk_ResetPostRef(Unk_AiPostRef* p)   // [I] inline reset, in 0x6dde60 and 0x6ddeb0
{
    p->m_00.m_v[0] = 0.0f;
    p->m_00.m_v[1] = 0.0f;
    p->m_00.m_v[2] = 0.0f;
    p->m_00.m_v[3] = 0.0f;
    p->m_10 = 0xffffffff;
    p->m_14 = 0.0f;
    p->m_18 = 0.0f;
    p->m_1c = 0.0f;
    p->m_20 = 0.0f;
    p->m_24 = 0.0f;
    p->m_28 = 0.0f;
    p->m_2c = 0.0f;
    p->m_30 = 0.0f;
    p->m_34 = 0;
    p->m_38 = -1;
    p->m_3a = -1;
    p->m_3c = 0;
}

// @func 0x006dde60
// Clears the debug post.
void sub_06dde60()
{
    Unk_ResetPostRef(&g_15204a0);
}

// @func 0x006ddea0
// Returns 0.  UNRESOLVED: signature and return type (bool or 32-bit integer; no references).
bool sub_06ddea0()
{
    return false;
}

// @func 0x006ddeb0
// Menu item callback: activating clears the debug post.
bool sub_06ddeb0(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 4) {
        Unk_ResetPostRef(&g_15204a0);
        return true;
    }
    return false;
}

// [I] inline search: index of the debug post in pSet, -1 when absent.
static inline I32 Unk_FindDebugPost(const Unk_AiPostSet* pSet)
{
    for (U32 i = 0; i < pSet->m_count; i++) {
        Unk_AiPostRef ref;
        sub_06dabf0(&ref, pSet, g_15204a0.m_3a, i, 0.0f);
        if (sub_06dad20(&ref, &g_15204a0))
            return i;
    }
    return -1;
}

// @func 0x006ddf00
// When the debug post is valid and found in pSrc, makes pDst a one-post set holding it and
// returns true.
bool sub_06ddf00(const Unk_AiPostSet* pSrc, Unk_AiPostSet* pDst)
{
    if (!sub_06dab00(&g_15204a0))
        return false;
    I32 index = Unk_FindDebugPost(pSrc);
    if (index == -1)
        return false;
    pDst->m_count = 1;
    pDst->m_1044 = pSrc->m_1044;
    pDst->m_1048 = pSrc->m_1048;
    pDst->m_000[0] = pSrc->m_000[index];
    pDst->m_280[0] = pSrc->m_280[index];
    pDst->m_500[0] = pSrc->m_500[index];
    pDst->m_780[0] = pSrc->m_780[index];
    pDst->m_a00[0] = pSrc->m_a00[index];
    pDst->m_aa0[0] = pSrc->m_aa0[index];
    pDst->m_b40[0] = pSrc->m_b40[index];
    pDst->m_be0[0] = pSrc->m_be0[index];
    pDst->m_c80[0] = pSrc->m_c80[index];
    pDst->m_d20[0] = pSrc->m_d20[index];
    pDst->m_dc0[0] = pSrc->m_dc0[index];
    pDst->m_e60[0] = pSrc->m_e60[index];
    pDst->m_f00[0] = pSrc->m_f00[index];
    pDst->m_fa0[0] = pSrc->m_fa0[index];
    return true;
}

// @func 0x006de0c0
// Whether the debug post is valid.
bool sub_06de0c0()
{
    return sub_06dab00(&g_15204a0);
}

// @func 0x006de0d0
// Whether pRef is the (valid) debug post.
bool sub_06de0d0(const Unk_AiPostRef* pRef)
{
    if (!sub_06dab00(&g_15204a0))
        return false;
    return sub_06dad20(pRef, &g_15204a0);
}
