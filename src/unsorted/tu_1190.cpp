// Reconstruction of TU 1190 (0xa605a0..0xa60cea, 9 functions, all reconstructed).
//
// Path UNRESOLVED: no source-path string.  It sits between ndlib/lights/process-light.cpp (TU 1189)
// and ndlib/lights/god-ray-emitter.cpp (TU 1191); db/curated/tu_modules.csv gives ndlib/lights
// (neighbour interpolation, medium).
//
// What it is [I]: the set of background light tables of the renderer (Unk_LightSet,
// unk/ndlib-fx.h): two doubly linked lists of tables and two arrays of 32 slots, each slot with the
// background, its table and one float (1.0) per light record.  One set is part of the background
// manager (g_179fe00 +0x650), another one of MenuTreasureScene (+0x340).
// No names with image evidence.
//
// Reconstructed by render-93.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"          // g_1524a70, Unk_AllocContext, PushAllocator
#include "unk/level.h"            // Unk_GetGameIface
#include "unk/corelib-memory.h"   // operator new[] (size, align)
#include "unk/render.h"           // sub_0a60780, sub_0a607a0, sub_0a60830, sub_0a60c20
#include "unk/ndlib-fx.h"         // Unk_LightSet, Unk_LightTableFull

// @func 0x00a605a0 sym=_ZL11sub_0a605a0PcmPKcz
// @func 0x00a60660 sym=_ZL11sub_0a60660PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a605a0, sub_0a60660)

// Clears the list heads and the slots; +0x10 is left alone [V 0xa6078f, 0xa60793].
static inline void Unk_ClearLightSet(Unk_LightSet* pSet)
{
    // Q14: the heads are cleared as one 16-byte block before the slots; two separate
    // NULL stores get merged with the slot memset and moved after it.
    memset(pSet->m_heads, 0, sizeof(pSet->m_heads));
    memset(pSet->m_slots, 0, sizeof(pSet->m_slots));
}

// @func 0x00a60780
// Caller 0x2fcc20 (menutreasurescene.cpp).
void sub_0a60780(void* pList)
{
    Unk_ClearLightSet((Unk_LightSet*)pList);
}

// @func 0x00a607a0
// Same body as sub_0a60780; callers are constructors and initialisers (0xabbea0, 0xabbf10, 0x31aff0).
void sub_0a607a0(uint8_t* p)
{
    Unk_ClearLightSet((Unk_LightSet*)p);
}

// @func 0x00a607c0
// The +0x48 records (directional lights [I]) of the first used slot of the first half.
const U8* sub_0a607c0(const Unk_LightSet* pSet)
{
    for (U32 i = 0; i < 32; ++i) {
        const Unk_LightTableFull* pTable = pSet->m_slots[0][i].m_table;
        if (pTable != NULL)
            return pTable->m_48;
    }
    return NULL;
}

// @func 0x00a607f0
// No direct callers [V]; inlined in sub_0a60990.
float* sub_0a607f0(I32 count, float* pBuffer)
{
    if (count <= 0)
        return NULL;
    if (pBuffer != NULL)
        return pBuffer;
    return new ((uint32_t)4) float[count];
}

// @func 0x00a60830
// Links the table at the front of list 1 (kind 1) or 0 and puts it into the first free slot of the
// second (kind != 0) or first half.  With the game interface byte +0x2e7d set, a table that already
// has a slot gets no second one.  When all 32 slots are used the table is only linked.
// The table's m_prev is not written here [V].
void sub_0a60830(void* pLights, Unk_Background* pBg, Unk_BgLightTable* pTableArg, uint32_t kind,
                 uint32_t* pBuffer, uint32_t* pContext)
{
    Unk_LightSet* pSet = (Unk_LightSet*)pLights;
    Unk_LightTableFull* pTable = (Unk_LightTableFull*)pTableArg;

    Unk_LightTableFull* pNext;
    if (kind == 1) {
        pNext = pSet->m_heads[1];
        pSet->m_heads[1] = pTable;
    } else {
        pNext = pSet->m_heads[0];
        pSet->m_heads[0] = pTable;
    }
    pTable->m_next = pNext;
    if (pNext != NULL)
        pNext->m_prev = pTable;

    const U8 noDuplicates = ((const U8*)Unk_GetGameIface())[0x2e7d];
    Unk_LightSetSlot* pSlots = pSet->m_slots[kind != 0 ? 1 : 0];
    if (noDuplicates) {
        bool found = false;
        for (U32 i = 0; i < 32; ++i)
            found |= pSlots[i].m_table == pTable;
        if (found)
            return;
    }
    for (U32 i = 0; i < 32; ++i) {
        if (pSlots[i].m_table == NULL) {
            pSlots[i].m_table = pTable;
            pSlots[i].m_bg = pBg;
            Unk_AllocContext ctx;
            ctx.field_00 = *pContext;
            sub_0a60990(pTable, pSlots[i].m_10, (float*)pBuffer, &ctx);
            return;
        }
    }
}

// One kind of records: an array of 1.0 per record, and bit 4 of every record's flag word.
// INFERRED macro: the code is repeated five times with the count re-read from its bit-field.
#define UNK_INIT_LIGHT_KIND(index, count, records, stride)                          \
    if (pTable->count != 0) {                                                       \
        float* pValues = sub_0a607f0((I32)pTable->count, pBuffer);                  \
        ppOut[index] = pValues;                                                     \
        for (U64 i = 0; i < pTable->count; ++i) {                                   \
            pValues[i] = 1.0f;                                                      \
            *(U32*)(pTable->records + i * (stride) + 0x30) |= 0x10;                 \
        }                                                                           \
    }

// @func 0x00a60990
// Original behaviour: with a caller's buffer all five kinds share that one buffer.
void sub_0a60990(Unk_LightTableFull* pTable, float** ppOut, float* pBuffer, const Unk_AllocContext* pCtx)
{
    for (U32 i = 0; i < 5; ++i)
        ppOut[i] = NULL;

    // Contexts 0, 1 and 0x2a (kAllocCustom [N memory.cpp]) keep the current allocator
    // [V mask 0x40000000003 at 0xa609c1].
    const U32 id = pCtx->field_00;
    const bool pushed = !(id == 0 || id == 1 || id == 0x2a);
    if (pushed) {
        Unk_AllocContext ctx;
        ctx.field_00 = id;
        PushAllocator(&ctx, "", 0, "");
    }

    UNK_INIT_LIGHT_KIND(0, m_10, m_30, 0x3c)
    UNK_INIT_LIGHT_KIND(1, m_14, m_38, 0x44)
    UNK_INIT_LIGHT_KIND(2, m_18, m_40, 0x48)
    UNK_INIT_LIGHT_KIND(3, m_1c, m_48, 0x3c)
    UNK_INIT_LIGHT_KIND(4, m_20, m_50, 0xa8)

    if (pushed)
        PopAllocator();
}

// @func 0x00a60c20
// Unlinks a table and clears its background and table pointers in every slot.  When the table is a
// list head, its successor's m_prev receives the table's own m_prev as in the other case [V].
void sub_0a60c20(void* pLights, Unk_BgLightTable* pTableArg)
{
    Unk_LightSet* pSet = (Unk_LightSet*)pLights;
    Unk_LightTableFull* pTable = (Unk_LightTableFull*)pTableArg;
    if (pTable == NULL)
        return;

    if (pSet->m_heads[0] == pTable)
        pSet->m_heads[0] = pTable->m_next;
    else if (pSet->m_heads[1] == pTable)
        pSet->m_heads[1] = pTable->m_next;
    else if (pTable->m_prev != NULL)
        pTable->m_prev->m_next = pTable->m_next;
    if (pTable->m_next != NULL)
        pTable->m_next->m_prev = pTable->m_prev;

    for (U32 i = 0; i < 32; ++i) {
        if (pSet->m_slots[0][i].m_table == pTable) {
            pSet->m_slots[0][i].m_bg = NULL;
            pSet->m_slots[0][i].m_table = NULL;
        }
    }
    for (U32 i = 0; i < 32; ++i) {
        if (pSet->m_slots[1][i].m_table == pTable) {
            pSet->m_slots[1][i].m_bg = NULL;
            pSet->m_slots[1][i].m_table = NULL;
        }
    }
}
