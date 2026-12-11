// Reconstruction of TU 1283 (0xaede10..0xaef510, 19 functions): the "Material Debug" dev menu and
// the material shader-variable list.
// Reconstruction by render-45.
//
// Path UNRESOLVED: the TU has no path string at all (no assert, no __FILE__).  It sits between TU
// 1282 and TU 1284 (both without a path) after ndlib/render/dev/render-options.cpp (TU 1279);
// db/curated/tu_modules.csv gives ndlib/render (neighbour interpolation, low).  Its menu builder is
// called by gamelib/render/dev/dmenu-render.cpp [V 0x8b6e9f], next to the "Lock Surfer Probe" item
// read by tu_1280.cpp.  The file name stays tu_1283.cpp (src/unsorted/AGENTS.md).
//
// The menu options live in the render debug options block g_1526120 [V]: +0x00 bool "Enable
// material debug", +0x04 "Level index", +0x08 "Material index", +0x0c "Technique index" [N item
// labels]; +0x5c is clamped by the shader-variable dump (UNRESOLVED, see sub_0aee7c0).
//
// g_181db80 points to a 0x18-byte state block allocated in context 0xa by the menu builder:
// the "Shader Variables" submenu, the selected level and the selected material-table entry.
// sub_0aee030 rebuilds that submenu with one float item per value of every shader variable of the
// selected technique.  The variable list (sub_0aeeef0) is built from the constant-buffer
// descriptions of the pass's pixel (+0x10) and vertex (+0x08) bindings, matched by name with the
// material's parameter set; names "g_<t><Upper>..._..." are split at '_' into several entries.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#include "unk/startup.h"         // g_1524a70, PushAllocator, PopAllocator
#include "unk/corelib-memory.h"  // Unk_AllocContext, sub_0c81190
#include "unk/level.h"           // Level, Unk_LevelMgr, Unk_DMenu, Unk_DMenuItem, DMenu item functions
#include "unk/ndlib-util.h"      // Unk_MaterialTable
#include "unk/ndlib-io.h"        // Unk_FileWriter_a4cd20, g_179f820
#include "unk/movie.h"           // sub_0badd90, Unk_WindowContext
#include "unk/render.h"          // Unk_MatParamSet, Unk_NgenMaterial, sub_0afda20/50, sub_0b63ae0, render-45 section
#include "unk/nd-tu-statics.h"

// ---------------------------------------------------------------------------
// Types and globals of this TU
// ---------------------------------------------------------------------------

// State block behind g_181db80 (0x18 bytes, operator new with context 0xa) [V 0xaeea85].  Only this
// TU touches it (all eight references to 0x181db80 are in TU 1283), so the type is file-local.
struct Unk_MatDebugState
{
    Unk_DMenu*   m_pVarMenu;   // +0x00 [V] "Shader Variables" submenu
    Level*       m_pLevel;     // +0x08 [V] level of the selected slot
    void* const* m_pEntry;     // +0x10 [V] selected material-table entry (first word: the material)
};

Unk_MatDebugState* g_181db80;   // 0x181db80

static inline int32_t& MatDbg_Opt(uint32_t offset)
{
    return *(int32_t*)(g_1526120 + offset);
}

static inline Unk_NgenMaterial* MatDbg_Material(void* const* pEntry)
{
    return (Unk_NgenMaterial*)*pEntry;
}

bool sub_0aee500(Unk_DMenuItem* it, int32_t msg);
int32_t sub_0aee4d0(Unk_DMenuItem* it, int32_t msg, int32_t value, int32_t a3);
bool sub_0aee4b0(Unk_DMenuItem* it, int32_t msg);
float sub_0aedff0(Unk_DMenuItem* it, int32_t msg, float value);
void sub_0aee530(Unk_WindowContext* pCtx, const Unk_DMenu* pMenu);
void sub_0aee7c0();
bool sub_0aeed90(Unk_DMenuItem* it, int32_t msg);
bool sub_0aeee70(Unk_DMenuItem* it, int32_t msg);
bool sub_0aeee80(Unk_DMenuItem* it, int32_t msg);
bool sub_0aeeec0(Unk_DMenuItem* it, int32_t msg);

// @func 0x00aede10 sym=_ZL11sub_0aede10PcmPKcz
// @func 0x00aeded0 sym=_ZL11sub_0aeded0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aede10, sub_0aeded0)

// @func 0x00aedff0
// Float item callback of the shader variables: on message 4 stores the value and refreshes the
// material's constant buffers; returns the current value [V].  No NULL test of g_181db80.
float sub_0aedff0(Unk_DMenuItem* it, int32_t msg, float value)
{
    float* pValue = (float*)it->m_data;
    if (msg == 4) {
        *pValue = value;
        sub_0b63ae0(&MatDbg_Material(g_181db80->m_pEntry)->m_20);
    }
    return *pValue;
}

// @func 0x00aee030
// Rebuilds the "Shader Variables" submenu for the selected level / material / technique.
void sub_0aee030()
{
    Unk_MatDebugState* s = g_181db80;
    if (s == NULL)
        return;
    Unk_DMenu* pMenu = s->m_pVarMenu;
    if (pMenu == NULL)
        return;

    Level* pLevel = NULL;
    void* const* pEntry = NULL;
    uint32_t slot = (uint32_t)MatDbg_Opt(4);
    if (slot <= 0x1ff) {
        Level* p = &Unk_GetLevelMgr()->m_pPool[slot];
        if (p != NULL) {
            int32_t index = MatDbg_Opt(8);
            if (index >= 0) {
                const Unk_MaterialTable* pTable = *(const Unk_MaterialTable* const*)((const uint8_t*)p + 0x178);
                if (pTable != NULL && (uint32_t)index < pTable->count)
                    pEntry = (void* const*)((const uint8_t*)pTable->entries + (size_t)index * 0x28);
            }
            pLevel = p;
        }
    }
    s->m_pLevel = pLevel;
    g_181db80->m_pEntry = pEntry;

    Unk_DMenuItem* pOld;
    while ((pOld = sub_0a2d410(pMenu, 0)) != NULL)
        sub_0a2dd70(pMenu, pOld);

    uint32_t tech = MatDbg_Opt(0xc) >= 0 ? MatDbg_Opt(0xc) : 0;
    MatDbg_Opt(0xc) = (int32_t)tech;
    if (!g_1526120[0])
        return;
    pEntry = g_181db80->m_pEntry;
    if (pEntry == NULL)
        return;
    if (tech < sub_0afda50((const uint32_t* const*)pEntry)) {
        tech = MatDbg_Opt(0xc);
    } else {
        tech = sub_0afda50((const uint32_t* const*)pEntry) - 1;
        MatDbg_Opt(0xc) = (int32_t)tech;
    }
    if (tech >= sub_0afda50((const uint32_t* const*)pEntry))
        return;

    Unk_AllocContext ctx;
    ctx.field_00 = 0xa;
    PushAllocator(&ctx, "", 0, "");
    Unk_NgenMatParam** ppParams = MatDbg_Material(pEntry)->m_08;
    Unk_NgenMatParam* pPass = ppParams != NULL ? ppParams[MatDbg_Opt(0xc)] : NULL;
    if (pPass != NULL) {
        Unk_MatParamSet* pSet = new Unk_MatParamSet;
        sub_0aeeee0(pSet, *pEntry, pPass);   // inlined [V 0xaee1d1]

        static const char* const s_components[4] = { ".x", ".y", ".z", ".w" };   // relro 0x14f05b0 [V]
        Unk_DMenuItem* items[128];
        int32_t n = 0;
        for (int64_t i = 0; i < pSet->m_numParams; ++i) {
            Unk_MatParam& rec = pSet->m_params[i];
            if (rec.m_numValues > 0) {
                for (int64_t v = 0; v < rec.m_numValues; ++v) {
                    char label[0x40];
                    strncpy(label, rec.m_name, sizeof(label));
                    label[sizeof(label) - 1] = 0;
                    // UNRESOLVED: no bound on v against the four suffixes.
                    if (rec.m_numValues >= 2)
                        strcat(label, s_components[v]);
                    Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0xc8);
                    sub_0a2b960(it, label, (Unk_DMenuCallback)sub_0aedff0, 8, " %.3f", rec.m_pValues + v);
                    sub_0a2bce0(it, 0.1f, 0.001f);   // rodata 0x1171804 / 0x1171808 [V]
                    items[n++] = it;
                    if (n >= 0x80)
                        break;
                }
                if (n >= 0x80)
                    break;
            }
        }
        if (n > 0) {
            // Sort by item name (case-insensitive), exchanging pairs in place.
            for (int64_t a = 0; a < n; ++a) {
                for (int64_t b = a + 1; b < n; ++b) {
                    Unk_DMenuItem* pa = items[a];
                    Unk_DMenuItem* pb = items[b];
                    if (strcasecmp(sub_0a28cd0(pa), sub_0a28cd0(pb)) > 0) {
                        items[a] = pb;
                        items[b] = pa;
                    }
                }
            }
            for (int32_t k = 0; k < n; ++k)
                sub_0a2dcc0(pMenu, items[k]);
        }
        delete pSet;
    }
    PopAllocator();
}

// @func 0x00aee4b0
// "Shader Variables..." submenu callback [V].
bool sub_0aee4b0(Unk_DMenuItem* it, int32_t msg)
{
    if (msg == 4)
        sub_0aee030();
    return true;
}

// @func 0x00aee4d0
// Index item callback (level / material / technique): the int-item handler, then a rebuild on
// message 4.  value and a3 are passed through untouched [V].
int32_t sub_0aee4d0(Unk_DMenuItem* it, int32_t msg, int32_t value, int32_t a3)
{
    int32_t result = sub_0a29e90(it, msg, value, a3);
    if (msg == 4)
        sub_0aee030();
    return result;
}

// @func 0x00aee500
// "Enable material debug" callback: the bool-item handler, then a rebuild on message 4 [V].
bool sub_0aee500(Unk_DMenuItem* it, int32_t msg)
{
    bool result = sub_0a298a0(it, msg);
    if (msg == 4)
        sub_0aee030();
    return result;
}

// @func 0x00aee530
// Draw hook of both menus (stored at menu +0xa8): three lines of debug text above the bottom of the
// screen (y = g_179f820.field_48 - 70 / 50 / 30, x = field_3c + menu +0x44 + 2) [V].  No NULL test
// of g_181db80.  INFERRED: the second argument is the menu (u16 at +0x44 used as an x offset).
void sub_0aee530(Unk_WindowContext* pCtx, const Unk_DMenu* pMenu)
{
    char text[0x100];
    char techName[0x100];
    const uint16_t& menuX = *(const uint16_t*)((const uint8_t*)pMenu + 0x44);

    Level* pLevel = g_181db80->m_pLevel;
    if (pLevel != NULL)
        sprintf(text, "Level [%d]: %s", MatDbg_Opt(4), pLevel->m_name);
    else
        sprintf(text, "Level [%d]: out of range", MatDbg_Opt(4));
    sub_0badd90(pCtx, (float)(g_179f820.field_3c + menuX + 2), (float)(g_179f820.field_48 - 0x46),
                0xffffffff, "%s", text);

    void* const* pEntry = g_181db80->m_pEntry;
    if (pEntry != NULL && sub_0afda20(pEntry) != NULL)
        sprintf(text, "Material [%d]: %s\n", MatDbg_Opt(8), (const char*)sub_0afda20(pEntry));
    else
        sprintf(text, "Material [%d]: out of range\n", MatDbg_Opt(8));
    sub_0badd90(pCtx, (float)(g_179f820.field_3c + menuX + 2), (float)(g_179f820.field_48 - 0x32),
                0xffffffff, "%s", text);

    int32_t tech = MatDbg_Opt(0xc);
    if (pLevel != NULL && pEntry != NULL) {
        const uint8_t* pTable = *(const uint8_t* const*)((const uint8_t*)pLevel + 0x178);
        uint32_t numTech = sub_0afda50((const uint32_t* const*)pEntry);
        if (pTable != NULL && (uint32_t)tech < numTech) {
            Unk_NgenMatParam** ppParams = MatDbg_Material(pEntry)->m_08;
            techName[0] = 0;
            if (ppParams != NULL && ppParams[tech] != NULL) {
                // Technique name: string index m_98[1].m_00 in the material table's string table
                // (+0x28) [V 0xaee6ea..0xaee704].
                uint16_t index = ppParams[tech]->m_20->m_98[1].m_00;
                const Unk_NgenStringTable* pStrings = *(const Unk_NgenStringTable* const*)(pTable + 0x28);
                if (index < pStrings->m_00)
                    strcpy(techName, pStrings->m_08[index]);
                else
                    strcpy(techName, "#OUT_OF_RANGE_INDEX_FOR_STRING_TABLE#");
            }
            sprintf(text, "Technique [%d]: %s\n", tech, techName);
            goto draw;
        }
    }
    sprintf(text, "Technique [%d]: unknown tags\n", tech);
draw:
    sub_0badd90(pCtx, (float)(g_179f820.field_3c + menuX + 2), (float)(g_179f820.field_48 - 0x1e),
                0xffffffff, "%s", text);
}

// @func 0x00aee7c0
// "Dump Shader Variables": writes the variables of the selected technique to
// "<game dir>/art/shader.dump" [V].  Original behaviour kept: the range check clamps and tests
// options +0x5c, but the pass is then taken with options +0x0c [V 0xaee800, 0xaee8e3].
void sub_0aee7c0()
{
    Unk_MatDebugState* s = g_181db80;
    if (s == NULL)
        return;
    void* const* pEntry = s->m_pEntry;
    if (pEntry == NULL)
        return;
    int32_t t = MatDbg_Opt(0x5c) >= 0 ? MatDbg_Opt(0x5c) : 0;
    MatDbg_Opt(0x5c) = t;
    if ((uint32_t)t >= sub_0afda50((const uint32_t* const*)pEntry))
        return;

    char path[0x100];
    // UNRESOLVED: the text at game interface +0x918 (a directory, from the format).
    sprintf(path, "%s/art/shader.dump", (const char*)g_1524a70.field_00 + 0x918);
    Unk_FileWriter_a4cd20 writer(g_1524a70.field_28);
    writer.sub_0a4cd80(path);
    if (writer.m_fh != 0) {
        printf("Dumping variables into file: %s\n", path);
        time_t now;
        time(&now);
        gmtime(&now);   // result unused [V]
        writer.sub_0a4ce10("Material: %s\n", (const char*)sub_0afda20(pEntry));
        writer.sub_0a4ce10("FromGame\n");
        Unk_NgenMatParam** ppParams = MatDbg_Material(pEntry)->m_08;
        if (ppParams != NULL) {
            Unk_NgenMatParam* pPass = ppParams[MatDbg_Opt(0xc)];
            if (pPass != NULL) {
                Unk_MatParamSet* pSet = new Unk_MatParamSet;
                sub_0aeeee0(pSet, *pEntry, pPass);   // inlined [V 0xaee912]
                for (int64_t i = 0; i < pSet->m_numParams; ++i) {
                    writer.sub_0a4ce10("%s = ", pSet->m_params[i].m_name);
                    for (int64_t v = 0; v < pSet->m_params[i].m_numValues; ++v)
                        writer.sub_0a4ce10("%g ", (double)pSet->m_params[i].m_pValues[v]);
                    writer.sub_0a4ce10("\n");
                }
                delete pSet;
                writer.sub_0a4cde0();
                puts("Done....");
            }
        }
    }
    writer.sub_0a4cde0();   // INFERRED: the writer's inlined destructor (closes again) [V 0xaee9ff]
}

// @func 0x00aeea20
// Clamps the technique index at zero and calls sub_0afda50 on the selected entry; its result is
// discarded (tail call).  No callers or references found [I].
void sub_0aeea20()
{
    if (g_181db80 == NULL || g_181db80->m_pEntry == NULL)
        return;
    MatDbg_Opt(0xc) = MatDbg_Opt(0xc) >= 0 ? MatDbg_Opt(0xc) : 0;
    sub_0afda50((const uint32_t* const*)g_181db80->m_pEntry);
}

// @func 0x00aeea60
// Builds the "Material Debug" menu and its "Shader Variables" submenu, and appends
// "Material Debug..." to pParent [V].
void sub_0aeea60(Unk_DMenu* pParent)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0xa;
    g_181db80 = (Unk_MatDebugState*)sub_0c81190(sizeof(Unk_MatDebugState), &ctx);
    g_181db80->m_pVarMenu = NULL;
    g_181db80->m_pLevel = NULL;
    g_181db80->m_pEntry = NULL;

    Unk_DMenu* pMenu = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pMenu, "Material Debug", 0, 0);
    // UNRESOLVED: the type of the menu's +0xa8 hook (called with a window context [I]).
    *(void (**)(Unk_WindowContext*, const Unk_DMenu*))((uint8_t*)pMenu + 0xa8) = sub_0aee530;

    Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29930(it, "Enable material debug", (Unk_DMenuCallback)sub_0aee500, (U64)&g_1526120[0], 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29930(it, "Print list of materials", (Unk_DMenuCallback)sub_0aeed90, 0, 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29930(it, "Print list of fragment programs", (Unk_DMenuCallback)sub_0aeee70, 0, 0);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)operator new(0xc8);
    sub_0a2ae00(it, "Level index", (Unk_DMenuCallback)sub_0aee4d0, 6, "%d", &MatDbg_Opt(4), 0);
    sub_0a2b0a0(it, 10, 1);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xc8);
    sub_0a2ae00(it, "Material index", (Unk_DMenuCallback)sub_0aee4d0, 6, "%d", &MatDbg_Opt(8), 0);
    sub_0a2b0a0(it, 10, 1);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xc8);
    sub_0a2ae00(it, "Technique index", (Unk_DMenuCallback)sub_0aee4d0, 6, "%d", &MatDbg_Opt(0xc), 0);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(it, "Dump Shader Bindings", (Unk_DMenuCallback)sub_0aeee80, 0, 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(it, "Dump Shader Variables", (Unk_DMenuCallback)sub_0aeeec0, 0, 0);
    sub_0a2dcc0(pMenu, it);

    Unk_DMenu* pVars = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pVars, "Shader Variables", 0, 0);
    g_181db80->m_pVarMenu = pVars;
    *(void (**)(Unk_WindowContext*, const Unk_DMenu*))((uint8_t*)g_181db80->m_pVarMenu + 0xa8) = sub_0aee530;
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2cdc0(it, "Shader Variables...", g_181db80->m_pVarMenu, (Unk_DMenuCallback)sub_0aee4b0, 0);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2cdc0(it, "Material Debug...", pMenu, NULL, 0);
    sub_0a2dcc0(pParent, it);
}

// @func 0x00aeed90
// "Print list of materials": prints the selected level's name and its material names.  The level
// is taken from the level manager's loaded list (+0x48/+0x50) at the options' level index, or the
// last one when the index is past the end [V 0xaeede0..0xaeedf3].  Returns false.
bool sub_0aeed90(Unk_DMenuItem* it, int32_t msg)
{
    if (msg != 4)
        return false;
    uint32_t slot = (uint32_t)MatDbg_Opt(4);
    if (slot > 0x1ff)
        return false;
    Unk_LevelMgr* pMgr = Unk_GetLevelMgr();
    if (pMgr->m_numLevels == 0)
        return false;
    Level** pp = pMgr->m_ppLevels;
    Level** ppEnd = pMgr->m_ppLevels + pMgr->m_numLevels;
    for (uint32_t i = slot; i != 0 && pp + 1 != ppEnd; --i)
        ++pp;
    Level* pLevel = *pp;
    if (pLevel == NULL)
        return false;
    printf("Level [%d]: %s", slot, pLevel->m_name);
    const Unk_MaterialTable* pTable = *(const Unk_MaterialTable* const*)((const uint8_t*)pLevel + 0x178);
    if (pTable == NULL || pTable->count == 0)
        return false;
    for (uint32_t k = 0; k < pTable->count; ++k)
        printf("%03d : %s\n", k,
               (const char*)sub_0afda20((void* const*)((const uint8_t*)pTable->entries + (size_t)k * 0x28)));
    return false;
}

// @func 0x00aeee70
// "Print list of fragment programs": empty in this build (returns false) [V].
bool sub_0aeee70(Unk_DMenuItem* it, int32_t msg)
{
    return false;
}

// @func 0x00aeee80
// "Dump Shader Bindings": on message 4 clamps the technique index and calls sub_0afda50 on the
// selected entry (result unused); nothing is printed in this build [V].
bool sub_0aeee80(Unk_DMenuItem* it, int32_t msg)
{
    if (msg == 4 && g_181db80 != NULL && g_181db80->m_pEntry != NULL) {
        MatDbg_Opt(0xc) = MatDbg_Opt(0xc) >= 0 ? MatDbg_Opt(0xc) : 0;
        sub_0afda50((const uint32_t* const*)g_181db80->m_pEntry);
    }
    return true;
}

// @func 0x00aeeec0
// "Dump Shader Variables" callback [V].
bool sub_0aeeec0(Unk_DMenuItem* it, int32_t msg)
{
    if (msg == 4)
        sub_0aee7c0();
    return true;
}

// @func 0x00aeeee0
// Fills pSet for pass p of pMaterial (the material is kept for sub_0aef500) [V].
void sub_0aeeee0(Unk_MatParamSet* pSet, void* pMaterial, void* p)
{
    pSet->m_pMaterial = pMaterial;
    sub_0aeeef0(pSet, pMaterial, p);
}

// Appends one record (the caller has checked the count) [helper for the three inlined copies].
static inline Unk_MatParam* MatDbg_Append(Unk_MatParamSet* pSet)
{
    return &pSet->m_params[pSet->m_numParams++];
}

// @func 0x00aeeef0
// Lists the shader variables of pass p: for the pixel (+0x10) then the vertex (+0x08) bindings,
// every variable of every constant buffer whose word +0x24 is 0xffffff and qword +0x08 is zero
// (roles UNRESOLVED) and whose name is a parameter of the material's parameter set.  A name
// "g_<t><Upper>...", t being any character, is split at '_' into one record per part (prefix
// "g_<t>", 3 floats when t is 'c', else 1; the next part's first character becomes the next t); a
// name "g_<lower>..." is split the same way with 1 float per part; any other name is one record
// with size / 4 values.  At most 256 records [V].
void sub_0aeeef0(Unk_MatParamSet* pSet, void* pMaterial, void* p)
{
    const Unk_NgenMatParam* pPass = (const Unk_NgenMatParam*)p;
    const Unk_NgenMaterial* pMat = (const Unk_NgenMaterial*)pMaterial;
    pSet->m_numParams = 0;

    for (int32_t stage = 0; stage != 2; ++stage) {
        const Unk_NgenBindings* pBind = stage != 0 ? pPass->m_08 : pPass->m_10;
        const Unk_NgenShaderInfo* pInfo = pBind->m_28;
        if (pInfo == NULL || pInfo->m_3c == 0)
            continue;
        for (uint64_t b = 0; b < pInfo->m_3c; ++b) {
            const Unk_CBufferInfo* pBuf = pInfo->m_40[b];
            if (pBuf->m_numVars == 0)
                continue;
            for (uint64_t v = 0; v < pBuf->m_numVars; ++v) {
                const Unk_CBufferVar* pVar = &pBuf->m_pVars[v];
                if (*(const uint32_t*)((const uint8_t*)pVar + 0x24) != 0xffffff)
                    continue;
                if (*(const uint64_t*)((const uint8_t*)pVar + 8) != 0)
                    continue;
                if (pSet->m_numParams > 0xff)
                    break;

                const Unk_NgenMatParamSet* pParams = *pMat->m_10;
                int32_t numParams = (int32_t)pParams->m_34;
                if (numParams <= 0)
                    continue;
                const char* name = pVar->m_pName;
                int64_t k;
                for (k = 0; k < numParams; ++k) {
                    if (strcmp(pParams->m_20[k].m_pName, name) == 0)   // inlined compare [V]
                        break;
                }
                if (k == numParams)
                    continue;
                float* pData = (float*)pParams->m_20[k].m_pData;
                if (pData == NULL)
                    continue;

                if (name[0] == 'g' && name[1] == '_') {
                    bool typed = (uint8_t)(name[3] - 'A') <= 25;
                    char type = typed ? name[2] : 0;
                    int64_t prefix = typed ? 3 : 2;
                    int32_t parts = 0;
                    for (const char* c = name + 1; *c; ++c)
                        parts += (*c == '_');
                    char buf[0x100];
                    strncpy(buf, name, sizeof(buf));
                    buf[sizeof(buf) - 1] = 0;
                    int32_t size = pVar->m_size;
                    const char* tok = strtok(buf + prefix, "_");
                    if (parts <= 0)
                        continue;
                    if (parts == 1) {
                        if (pSet->m_numParams > 0xff)
                            continue;
                        Unk_MatParam* rec = MatDbg_Append(pSet);
                        rec->m_name[0] = 'g';
                        rec->m_name[1] = '_';
                        rec->m_name[2] = type;
                        strncpy(rec->m_name + prefix, tok, 0x30 - prefix);
                        rec->m_name[0x2f] = 0;
                        rec->m_pValues = pData;
                        rec->m_numValues = size / 4;
                        strtok(NULL, "_");
                        continue;
                    }
                    for (int32_t part = 0; part < parts; ++part) {
                        if (pSet->m_numParams > 0xff)
                            break;
                        int32_t comps = type == 'c' ? 3 : 1;
                        Unk_MatParam* rec = MatDbg_Append(pSet);
                        rec->m_name[0] = 'g';
                        rec->m_name[1] = '_';
                        rec->m_name[2] = type;
                        strncpy(rec->m_name + prefix, tok, 0x30 - prefix);
                        rec->m_name[0x2f] = 0;
                        rec->m_pValues = pData;
                        rec->m_numValues = comps;
                        tok = strtok(NULL, "_");
                        if (tok == NULL)
                            break;
                        pData += comps;
                        if (typed) {
                            type = *tok;
                            ++tok;
                        }
                    }
                } else {
                    Unk_MatParam* rec = MatDbg_Append(pSet);
                    strncpy(rec->m_name, name, 0x30);
                    rec->m_name[0x2f] = 0;
                    rec->m_pValues = pData;
                    rec->m_numValues = pVar->m_size >> 2;
                }
            }
        }
    }
}

// @func 0x00aef4f0
// Thunk to sub_0aeeef0 (the record list is the same 0x40-byte layout); called by
// material-table.cpp's MaterialParamTableCb [V 0xafe690].
void sub_0aef4f0(Unk_MaterialParamInfoList* out, Unk_NgenMaterial* mat, Unk_NgenMatParam* pass)
{
    sub_0aeeef0((Unk_MatParamSet*)out, mat, pass);
}

// @func 0x00aef500
// Commits the set's values: refreshes the material's constant buffers [V].
void sub_0aef500(Unk_MatParamSet* pSet)
{
    sub_0b63ae0(&((Unk_NgenMaterial*)pSet->m_pMaterial)->m_20);
}
