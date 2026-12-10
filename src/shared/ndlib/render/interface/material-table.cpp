// Reconstruction of shared/src/ndlib/render/interface/material-table.cpp (TU 1294,
// 0xafd7d0..0xaff323, 37 functions; the small ones are reconstructed here) by render-1.
// Path from the TU's unique __FILE__ string.
//
// Material tables (Unk_MaterialTable, unk/ndlib-util.h: entries of 0x28 bytes with a material
// pointer at +0 and an id at +8), their texture collections (GetNumTexturesByIndex /
// GetTextureByIndex), a master table of up to 0x200 (pointer, key) pairs (g_181e700, count
// g_1820700) and an intrusive list (head g_1820708).
//
// Not reconstructed (claims released): 0xafda60, 0xafdd60, LogoutMaterialParamTable,
// 0xafe000, 0xafe130, MaterialParamTableCb, 0xafe910, 0xafeee0, LoginMaterialTable, 0xaff100,
// and the static initialiser 0xaff2f0 (it stores the list head's vtable vt_14f07c0, which a
// reconstruction cannot reproduce without the class).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/corelib-memory.h"   // sub_0c81070
#include "unk/ndlib-util.h"       // Unk_MaterialTable
#include "unk/render.h"

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/interface/material-table.cpp";

// List head (0x1820708): internal to the TU (accessed with rip-relative stores) [V 0xaff271].
static Unk_MaterialListNode g_1820708;

// Entry i of a material table (0x28-byte stride; the entry type is incomplete in the header).
static inline uint8_t* EntryAt(const Unk_MaterialTable* t, int64_t i)
{
    return (uint8_t*)t->entries + i * 0x28;
}

// @func 0x00afd7d0 sym=_ZL11sub_0afd7d0PcmPKcz
// @func 0x00afd890 sym=_ZL11sub_0afd890PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0afd7d0, sub_0afd890)

// @func 0x00afd9b0
// Frees every collection's texture array, then the collection array (the count is re-read
// after each free).
void sub_0afd9b0(Unk_TextureCollectionSet* p)
{
    for (int64_t i = 0; i < p->m_numTextureCollections; i++) {
        void** textures = p->field_20[i].m_textures;
        if (textures)
            sub_0c81070(textures);
    }
    if (p->field_20)
        sub_0c81070(p->field_20);
}

// @func 0x00afda20
// (*p)->+0x10 -> [0] -> [0], or NULL at the first NULL link.
void* sub_0afda20(void* const* p)
{
    const uint8_t* a = (const uint8_t*)*p;
    if (!a)
        return NULL;
    void* const* b = *(void* const* const*)(a + 0x10);
    if (!b)
        return NULL;
    void* const* c = (void* const*)*b;
    if (!c)
        return NULL;
    return *c;
}

// @func 0x00afda50
uint32_t sub_0afda50(const uint32_t* const* p)
{
    if (!*p)
        return 0;
    return **p;
}

// @func 0x00afdbb0
uint32_t GetNumTexturesByIndex(const Unk_TextureCollectionSet* p, uint32_t techniqueIndex)
{
    RECON_ASSERT(techniqueIndex < (uint32_t)p->m_numTextureCollections, "techniqueIndex < m_numTextureCollections",
                 s_file, "GetNumTexturesByIndex", 0x58);
    for (int64_t i = 0; i < p->m_numTextureCollections; i++) {
        if (p->field_20[i].m_technique == techniqueIndex)
            return p->field_20[i].m_numTextures;
    }
    return 0;
}

// @func 0x00afdc40
void* GetTextureByIndex(const Unk_TextureCollectionSet* p, uint32_t techniqueIndex, uint32_t textureIndex)
{
    RECON_ASSERT(techniqueIndex < (uint32_t)p->m_numTextureCollections, "techniqueIndex < m_numTextureCollections",
                 s_file, "GetTextureByIndex", 0x68);
    const Unk_TextureCollection* collections = p->field_20;
    for (int64_t i = 0; i < p->m_numTextureCollections; i++) {
        const Unk_TextureCollection& collection = collections[i];
        if (collection.m_technique == techniqueIndex) {
            RECON_ASSERT(textureIndex < collection.m_numTextures, "textureIndex < collection.m_numTextures", s_file,
                         "GetTextureByIndex", 0x70);
            return collection.m_textures[textureIndex];
        }
    }
    return NULL;
}

// @func 0x00afdd20
void sub_0afdd20(Unk_MaterialTableCopy* dst, const Unk_MaterialTableCopy* src)
{
    dst->field_00 = src->field_00;
    dst->field_08 = src->field_08;
    dst->field_10 = src->field_10;
    dst->field_18 = src->field_18;
}

// @func 0x00afdd40
void sub_0afdd40(Unk_MaterialTable* t, void* data)
{
    (void)data;
    t->count = 0;
    t->entries = NULL;
}

// @func 0x00afdd50
bool sub_0afdd50(Unk_MaterialTable* t, const char* name)
{
    (void)t;
    (void)name;
    return true;
}

// @func 0x00afe0f0
uint32_t sub_0afe0f0(Unk_MaterialTable* table, uint32_t id)
{
    int64_t n = table->count;
    for (int64_t i = 0; i < n; i++) {
        if (*(const uint32_t*)(EntryAt(table, i) + 8) == id)
            return (uint32_t)i;
    }
    return 0xffffffffu;
}

// @func 0x00afe8a0
void sub_0afe8a0(Unk_MaterialTable* t, void* a, uint32_t b)
{
    for (int64_t i = 0; i < t->count; i++)
        sub_0b6bec0(*(void**)EntryAt(t, i), a, b);
}

// @func 0x00afedd0
void sub_0afedd0(Unk_MaterialTable* t, void* a, void* b, uint32_t c, uint32_t d)
{
    for (int64_t i = 0; i < t->count; i++)
        sub_0b6bf30(*(void**)EntryAt(t, i), a, b, c, d);
}

// @func 0x00afee40
void sub_0afee40(Unk_MaterialTable* t, void* a, uint32_t b)
{
    for (int64_t i = 0; i < t->count; i++)
        sub_0b6c010(*(void**)EntryAt(t, i), a, b);
}

// @func 0x00afeeb0
// Prepares src (sub_0afe910), then copies it into the table at +0x10.
void sub_0afeeb0(Unk_MaterialTable* t, const Unk_MaterialTableCopy* src)
{
    sub_0afe910((Unk_MaterialTableCopy*)src);
    *(Unk_MaterialTableCopy*)((uint8_t*)t + 0x10) = *src;
}

// @func 0x00afefb0
bool sub_0afefb0(void)
{
    return true;
}

// @func 0x00afefc0
void sub_0afefc0(void)
{
}

// @func 0x00aff1a0
void sub_0aff1a0(void)
{
}

// @func 0x00aff1b0
void sub_0aff1b0(void)
{
}

// @func 0x00aff1c0
// Searches the master table from the last entry down.
void* sub_0aff1c0(uint32_t key)
{
    for (int32_t i = (int32_t)g_1820700 - 1; i >= 0; i--) {
        if (g_181e700[i].field_08 == key)
            return g_181e700[i].field_00;
    }
    return NULL;
}

// @func 0x00aff200
void sub_0aff200(void (*fn)(void* p, void* arg), void* arg)
{
    for (int64_t i = 0; i < (int64_t)g_1820700; i++)
        fn(g_181e700[i].field_00, arg);
}

// @func 0x00aff260
void sub_0aff260(void)
{
    g_1820708.field_08 = &g_1820708;
    g_1820708.field_10 = &g_1820708;
}

// @func 0x00aff280
// Inserts node before the head (at the tail).  The first store is overwritten at once
// (original code).
void sub_0aff280(Unk_MaterialListNode* node)
{
    node->field_08 = node;
    node->field_08 = g_1820708.field_08;
    node->field_10 = &g_1820708;
    node->field_08->field_10 = node;
    node->field_10->field_08 = node;
}

// @func 0x00aff2b0
void sub_0aff2b0(Unk_MaterialListNode* node)
{
    Unk_MaterialListNode* prev = node->field_08;
    prev->field_10 = node->field_10;
    node->field_10->field_08 = prev;
    node->field_08 = NULL;
    node->field_10 = NULL;
}

// @func 0x00aff2d0
void sub_0aff2d0(void)
{
}

// @func 0x00aff2e0
void sub_0aff2e0(void)
{
}
