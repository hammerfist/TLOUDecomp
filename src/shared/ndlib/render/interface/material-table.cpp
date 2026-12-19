// Reconstruction of shared/src/ndlib/render/interface/material-table.cpp (TU 1294,
// 0xafd7d0..0xaff323, 37 functions; the small ones are reconstructed here) by render-1.
// Path from the TU's unique __FILE__ string.
//
// Material tables (Unk_MaterialTable, unk/ndlib-util.h: entries of 0x28 bytes with a material
// pointer at +0 and an id at +8), their texture collections (GetNumTexturesByIndex /
// GetTextureByIndex), a master table of up to 0x200 (pointer, key) pairs (g_181e700, count
// g_1820700) and an intrusive list (head g_1820708).
//
// Second batch by render-29 (see "Second batch" below): 0xafda60, 0xafdd60,
// LogoutMaterialParamTable, 0xafe000, 0xafe130, MaterialParamTableCb, 0xafe910, 0xafeee0,
// LoginMaterialTable, 0xaff100 and the static initialiser 0xaff2f0 (vptr stored as
// &vt_14f07c0[2]).  All 37 functions of the TU are now in this file.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/corelib-memory.h"   // sub_0c81070
#include "unk/ndlib-util.h"       // Unk_MaterialTable
#include "unk/render.h"
#include "unk/memory.h"         // Unk_SpinLock (render-29)
#include "unk/startup.h"        // PushAllocator, sub_0c84610, sub_0c84a70, sub_0b3a610
#include "unk/script.h"         // Unk_MaterialParam, sub_0bbb8e0, sub_0bc7150, g_1a7ee60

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
bool sub_0afefb0(void*)
{
    return true;
}

// @func 0x00afefc0
void sub_0afefc0(void*)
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

// =============================================================================================
// Second batch (render-29).
// =============================================================================================

// Lock around the patch lists of the material parameters (bss 0x181e670); defined here because
// the static initialiser 0xaff2f0 of this TU constructs it.  Accessed with lea + [rax] [V].
Unk_SpinLock g_181e670;

// File-local views (INFERRED layouts, every field from the offsets used below):
//
// Material-table entry, 0x28 bytes: the same object as Unk_TextureCollectionSet (render.h) and
// Unk_MaterialTableEntry (ndlib-util.h), with the fields this TU touches.  Proposal: merge the
// three.  The array is allocated with new[] and a count cookie (0xafe1ec) and freed in reverse
// order with delete[] (0xafdd60), the per-entry cleanup being sub_0afd9b0 inlined.
struct Mt_Entry
{
    ~Mt_Entry() { sub_0afd9b0((Unk_TextureCollectionSet*)this); }
    Unk_NgenMaterial*      m_material;       // +0x00 [V 0xafe286]
    uint32_t               m_id;             // +0x08 [V 0xafe386] string id of the name
    uint32_t               pad_0c;
    Unk_GeoBuildArgs*      m_table;          // +0x10 [V 0xafe3e2] owning table
    int32_t                m_numTextureCollections;   // +0x18
    uint32_t               pad_1c;
    Unk_TextureCollection* m_collections;    // +0x20
};
static_assert(sizeof(Mt_Entry) == 0x28, "Mt_Entry");

// The 0x30-byte material table (Unk_MaterialTable / Unk_GeoBuildArgs, two views of one object):
// +0x00 bool owns the entry array [V 0xafdda2, 0xafe1c7]; +0x02 count; +0x08 entries; +0x10..+0x2f
// the effect table copied in by 0xafeeb0 (count +0x10, 0x18-byte records +0x18, string table +0x20).
struct Mt_EffectRecord                       // 0x18 bytes [V 0xafef10 stride]
{
    Unk_NgenEffect* m_effect;                // +0x00 returned
    uint16_t        m_nameIndex;             // +0x08 string-table index
    uint8_t         pad_0a[6];
    uint64_t        m_key;                   // +0x10 compared with the key argument
};
struct Mt_Table
{
    uint8_t                    m_ownsEntries;    // +0x00 raw ownership byte
    uint8_t                    pad_01;
    uint16_t                   m_numMaterials;   // +0x02 (assert text 'm_numMaterials')
    uint8_t                    pad_04[4];
    Mt_Entry*                  m_aMaterial;      // +0x08 (assert text 'm_aMaterial')
    uint32_t                   m_numEffects;     // +0x10
    uint8_t                    pad_14[4];
    Mt_EffectRecord*           m_effects;        // +0x18
    const Unk_NgenStringTable* m_strings;        // +0x20
};

// Patch node of a material parameter (Unk_MaterialParamNode in unk/script.h declares only +0x00
// and +0x20..; proposal: add +0x08 / +0x10 / +0x18 there).
struct Mt_PatchNode
{
    Mt_PatchNode*      m_next;               // +0x00 circular list of the parameter [V 0xafdf3a]
    Mt_PatchNode*      m_prev;               // +0x08 [V]
    Unk_MaterialParam* m_def;                // +0x10 the parameter ('pDef' in the assert text)
    Mt_PatchNode*      m_nextInPass;         // +0x18 singly linked list of the pass (+0x30)
    uint32_t           m_count;              // +0x20
    uint32_t           pad_24;
    Unk_NgenMaterial*  m_object;             // +0x28
    uint32_t*          m_dest[1];            // +0x30 m_count entries
};

// Parameter fields this TU reads beyond unk/script.h: +0x00 name prefix matched against the
// material name, +0x08 parameter name; +0x38 is m_activePatches (assert text).
static inline const char* Mt_DefMaterialPrefix(const Unk_MaterialParam* d) { return *(const char* const*)d->pad_00; }
static inline const char* Mt_DefParamName(const Unk_MaterialParam* d) { return *(const char* const*)(d->pad_00 + 8); }
static inline Mt_PatchNode*& Mt_ActivePatches(Unk_MaterialParam* d) { return *(Mt_PatchNode**)&d->m_nodes; }
// Head of the patch nodes of a pass, at pass +0x30 (beyond the declared Unk_NgenMatParam) [V 0xafdf19].
static inline Mt_PatchNode*& Mt_PassPatches(Unk_NgenMatParam* pass) { return *(Mt_PatchNode**)((uint8_t*)pass + 0x30); }

// Parameter table passed by the script symbol walk (type 0xfe18bb23): count, 0x48-byte parameters.
struct Mt_ParamTable
{
    uint32_t           m_count;              // +0x00
    uint32_t           pad_04;
    Unk_MaterialParam* m_params;             // +0x08
};

// Inlined copy of sub_0afda20: material -> +0x10 -> [0] -> [0], NULL at the first NULL link.
static inline const char* Mt_GetName(const Unk_NgenMaterial* m)
{
    if (!m || !m->m_10 || !m->m_10[0])
        return NULL;
    return (const char*)m->m_10[0]->m_00;
}

// @func 0x00afda60
// Builds the texture collections of an entry: one per pass whose technique has textures
// (counts kept on the stack, 32 slots), then fills each with sub_0b68d80.
void sub_0afda60(Unk_TextureCollectionSet* p)
{
    Mt_Entry* e = (Mt_Entry*)p;
    uint32_t counts[32] = {};
    e->m_numTextureCollections = 0;
    for (uint64_t i = 0; i < e->m_material->m_00; i++) {
        Unk_NgenMatParam* pass = e->m_material->m_08 ? e->m_material->m_08[i] : NULL;
        if (pass) {
            uint32_t n = sub_0b68830((const Unk_NgenTechnique*)pass->m_20);
            if (n) {
                counts[i] = n;
                e->m_numTextureCollections++;
            }
        }
    }
    e->m_collections = e->m_numTextureCollections > 0 ? new Unk_TextureCollection[e->m_numTextureCollections] : NULL;
    e->m_numTextureCollections = 0;
    for (uint64_t i = 0; i < e->m_material->m_00; i++) {
        uint32_t n = counts[i];
        if (n) {
            const Unk_NgenTechnique* technique = (const Unk_NgenTechnique*)e->m_material->m_08[i]->m_20;
            Unk_TextureCollection& c = e->m_collections[e->m_numTextureCollections];
            c.m_technique = (uint32_t)i;
            c.m_numTextures = n;
            c.m_textures = new void*[n];
            sub_0b68d80(technique, c.m_textures);
            e->m_numTextureCollections++;
        }
    }
}

// @func 0x00afdd60
// Releases a table: logs its parameters out, then deletes the entry array when the table owns
// it, all under allocator context 8.
void sub_0afdd60(Unk_MaterialTable* t)
{
    Mt_Table* table = (Mt_Table*)t;
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    PushAllocator(&ctx, "", 0, "");
    LogoutMaterialParamTable(t);
    if (table->m_aMaterial && table->m_ownsEntries)
        delete[] table->m_aMaterial;
    PopAllocator();
}

// @func 0x00afde50
// Under g_181e670: unlinks every patch node of every pass of every material from its
// parameter's circular list, then clears the pass's node list.
void LogoutMaterialParamTable(Unk_MaterialTable* t)
{
    Mt_Table* table = (Mt_Table*)t;
    Unk_SpinLockAcquire(&g_181e670.m_word);
    for (uint32_t i = 0; i < table->m_numMaterials; i++) {
        Mt_Entry& entry = table->m_aMaterial[i];
        Unk_NgenMaterial* mat = entry.m_material;
        for (uint64_t j = 0; j < (entry.m_material ? entry.m_material->m_00 : 0); j++) {
            if (!mat->m_08)
                continue;
            Unk_NgenMatParam* pass = mat->m_08[j];
            if (!pass)
                continue;
            for (Mt_PatchNode* node = Mt_PassPatches(pass); node; node = node->m_nextInPass) {
                Mt_PatchNode* next = node->m_next;
                Unk_MaterialParam* pDef = node->m_def;
                if (next != node) {
                    Mt_PatchNode* prev = node->m_prev;
                    prev->m_next = next;
                    next->m_prev = prev;
                    if (Mt_ActivePatches(pDef) == node)
                        Mt_ActivePatches(pDef) = next;
                } else {
                    RECON_ASSERT(Mt_ActivePatches(pDef) == node, "pDef->m_activePatches == entry", s_file,
                                 "LogoutMaterialParamTable", 0x153);
                    Mt_ActivePatches(pDef) = NULL;
                }
            }
            Mt_PassPatches(pass) = NULL;
        }
    }
    Unk_SpinLockRelease(&g_181e670.m_word);
}

// @func 0x00afe000
// Index of the material whose name matches `name` (case-insensitive prefix of the name's
// length; a trailing "/Default" is dropped, otherwise the material name must continue with
// ':'), or 0xffffffff.  The second strncasecmp repeats the first (original code).
uint32_t sub_0afe000(Unk_MaterialTable* t, const char* name)
{
    Mt_Table* table = (Mt_Table*)t;
    int64_t n = table->m_numMaterials;
    for (int64_t i = 0; i < n; i++) {
        // Q14: Narrow the bounded index to match the material lookup.
        const char* matName = Mt_GetName(table->m_aMaterial[static_cast<int>(i)].m_material);
        if (!matName)
            continue;
        uint32_t len = (uint32_t)strlen(name);
        int notDefault = strcasecmp(name + len - 8, "/Default");
        uint32_t cmpLen = notDefault ? len : len - 8;
        if (strncasecmp(matName, name, cmpLen) == 0 && (notDefault != 0 || matName[cmpLen] == ':'))
            return (uint32_t)i;
        if (strncasecmp(matName, name, cmpLen) == 0)
            return (uint32_t)i;
    }
    return 0xffffffffu;
}

// Inline from geo-group.h (assert text; same helper as ngen/geo-group.cpp).
static inline Unk_NgenMaterial* Mt_GetBoundMaterial(Unk_GeoMaterialGroup* mats, int64_t iMaterial)
{
    RECON_ASSERT(iMaterial < mats->m_00, "iMaterial < m_numMaterialInstances", ".\\ndlib/render/ngen/geo-group.h",
                 "GetBoundMaterial", 0x33);
    return &mats->m_10[iMaterial];
}

// @func 0x00afe130
// ConstructFromBoundMaterialTable (assert function string; placeholder kept).  Creates one entry
// per bound material: the id is the string id of the name up to the first ',', the texture
// collections are built, and the parameter tables of script module 0x70bfbd39 are walked with
// MaterialParamTableCb under g_1a7ee60.  Then every material gets sub_0b6bec0(device, 2) and
// the constant buffers are set up.
void sub_0afe130(Unk_GeoBuildArgs* pArgs, Unk_GeoMaterialGroup* mats, uint32_t a)
{
    Mt_Table* t = (Mt_Table*)pArgs;
    RECON_ASSERT(t->m_numMaterials == 0, "m_numMaterials == 0", s_file, "ConstructFromBoundMaterialTable", 0x16c);
    RECON_ASSERT(t->m_aMaterial == NULL, "m_aMaterial == NULL", s_file, "ConstructFromBoundMaterialTable", 0x16d);
    t->m_ownsEntries = (uint8_t)a;
    t->m_numMaterials = (uint16_t)mats->m_00;
    if (t->m_numMaterials)
        t->m_aMaterial = new Mt_Entry[t->m_numMaterials];
    for (int64_t i = 0; i < t->m_numMaterials; i++) {
        Unk_NgenMaterial* mat = Mt_GetBoundMaterial(mats, i);
        Mt_Entry* entries = t->m_aMaterial;
        entries[i].m_material = mat;
        const char* comma = strchr(Mt_GetName(mat), ',');
        if (comma) {
            uint32_t len = (uint32_t)(comma - Mt_GetName(mat));
            char buf[len + 1];
            strncpy(buf, Mt_GetName(mat), len + 1);
            buf[len] = '\0';
            t->m_aMaterial[i].m_id = StringToStringId(buf, true);
        } else {
            entries[i].m_id = StringToStringId(Mt_GetName(mat), true);
        }
        t->m_aMaterial[i].m_table = pArgs;
        sub_0afda60((Unk_TextureCollectionSet*)&t->m_aMaterial[i]);
        ScriptModule* module = sub_0bbb8e0(0x70bfbd39);
        if (module) {
            Unk_SpinLockAcquire(&g_1a7ee60.m_word);
            sub_0bc7150(module, MaterialParamTableCb, &t->m_aMaterial[i]);
            Unk_SpinLockRelease(&g_1a7ee60.m_word);
        }
    }
    void* device = sub_0b3a610();
    for (int64_t i = 0; i < t->m_numMaterials; i++)
        sub_0b6bec0(t->m_aMaterial[i].m_material, device, 2);
    sub_0b65710(&g_1a75690, sub_0b3a610(), pArgs);
}

// True when every character of `prefix` matches `str` (inlined loop, 0xafe5c6).
static inline bool Mt_HasPrefix(const char* str, const char* prefix)
{
    for (; *prefix; prefix++, str++) {
        if (*str == 0 || *str != *prefix)
            return false;
    }
    return true;
}

// ASCII case-insensitive equality (inlined loop, 0xafe6d6).
static inline int Mt_ToLower(int c)
{
    return (uint8_t)(c - 'A') < 26 ? (uint8_t)(c + 0x20) : (uint8_t)c;
}
static inline bool Mt_EqualNoCase(const char* a, const char* b)
{
    for (;; a++, b++) {
        int ca = Mt_ToLower(*a);
        int cb = Mt_ToLower(*b);
        bool end = *a == 0 || *b == 0;
        if (end || ca != cb)
            return end && ca == cb;
    }
}

// @func 0x00afe4f0
// Script symbol callback (sub_0bc7150) for one material-table entry.  For a parameter table
// (type 0xfe18bb23), under g_181e670: every parameter whose material prefix matches the
// entry's material gets, for each pass with matching parameter descriptions (sub_0aef4f0), a
// patch node holding their destinations; the node becomes the parameter's head and is pushed
// on the pass's list.
// Original bug kept: the insertion before the old head sets node->prev and head->prev but not
// the old prev's next, so a node added to a non-empty list is not reachable through m_next.
void MaterialParamTableCb(void* ctx, uint32_t nameId, uint32_t typeId, uint64_t value)
{
    (void)nameId;
    if (typeId != 0xfe18bb23u)
        return;
    Mt_Entry* entry = (Mt_Entry*)ctx;
    Unk_SpinLockAcquire(&g_181e670.m_word);
    Mt_ParamTable* paramTable = (Mt_ParamTable*)value;
    Unk_NgenMaterial* mat = entry->m_material;
    for (uint32_t i = 0; i < paramTable->m_count; i++) {
        Unk_MaterialParam* pDef = &paramTable->m_params[i];
        if (!Mt_HasPrefix(Mt_GetName(mat), Mt_DefMaterialPrefix(pDef)))
            continue;
        for (uint64_t j = 0; j < (entry->m_material ? entry->m_material->m_00 : 0); j++) {
            Unk_NgenMatParam* pass = mat->m_08 ? mat->m_08[j] : NULL;
            Unk_MaterialParamInfoList infos;
            Unk_MaterialParamInfo found[32];
            sub_0aef4f0(&infos, mat, pass);
            uint32_t numFound = 0;
            for (int64_t k = 0; k < infos.m_count; k++) {
                if (Mt_EqualNoCase(Mt_DefParamName(pDef), infos.m_items[k].m_name))
                    found[numFound++] = infos.m_items[k];
            }
            if (numFound == 0)
                continue;
            Mt_PatchNode* node = (Mt_PatchNode*)new (16u) uint8_t[numFound * 8 + 0x30];
            node->m_def = pDef;
            node->m_count = numFound;
            node->m_object = mat;
            for (uint64_t k = 0; k < numFound; k++) {
                node->m_dest[k] = found[k].m_dest;
                RECON_ASSERT(found[k].m_numValues == pDef->m_type, "paramTable[iFound].m_numValues == pDef->m_paramNum",
                             s_file, "MaterialParamTableCb", 0x10d);
            }
            Mt_PatchNode* head = Mt_ActivePatches(pDef);
            if (head) {
                node->m_next = head;
                node->m_prev = head->m_prev;
                head->m_prev = node;
            } else {
                node->m_next = node;
                node->m_prev = node;
            }
            Mt_ActivePatches(pDef) = node;
            node->m_nextInPass = Mt_PassPatches(pass);
            Mt_PassPatches(pass) = node;
        }
    }
    Unk_SpinLockRelease(&g_181e670.m_word);
}

// File-local views of the material binary upgraded by sub_0afe910 (INFERRED; only the
// offsets the upgrade touches).  Items are 0xc8 bytes up to version 5 and 0xd0 from 6.
struct Mt_BinParam4                         // 0x20 bytes (version 4)
{
    uint64_t m_00;
    uint8_t  m_08[0x10];
    uint32_t m_18;
    uint32_t pad_1c;
};
struct Mt_BinParam5                         // 0x30 bytes (version 5)
{
    uint64_t m_00;
    uint8_t  m_08[0x10];
    uint32_t m_18;
    uint32_t m_1c;                           // 1
    uint32_t m_20;                           // index
    uint8_t  pad_24[0xc];
};
struct Mt_BinParams3                        // version 3: data with 0x20-byte records, count
{
    uint8_t* m_data;
    uint32_t m_count;
};
struct Mt_Blob38 { uint8_t m[0x38]; };
struct Mt_BinItem5                          // 0xc8 bytes
{
    uint16_t   m_00, m_02, m_04;
    uint8_t    pad_06[2];
    uint64_t   m_08;
    uint32_t   m_10;
    uint8_t    m_14;
    uint8_t    pad_15[3];
    uint32_t   m_18;
    Mt_Blob38  m_1c;                         // +0x1c..+0x53
    uint8_t    pad_54[4];
    Mt_Blob38  m_58;                         // +0x58..+0x8f (includes +0x60 / +0x78 below)
    Mt_Blob38  m_90;                         // +0x90..+0xc7 (includes +0x98 / +0xb0 below)
};
static_assert(sizeof(Mt_BinItem5) == 0xc8, "Mt_BinItem5");
struct Mt_BinItem6                          // 0xd0 bytes
{
    uint16_t   m_00, m_02, m_04;
    uint16_t   m_06;                         // 0x100
    uint16_t   m_08;                         // 0x100
    uint8_t    pad_0a[6];
    uint64_t   m_10;
    uint32_t   m_18;
    uint8_t    m_1c;
    uint8_t    pad_1d[3];
    uint32_t   m_20;
    Mt_Blob38  m_24;
    uint8_t    pad_5c[4];
    Mt_Blob38  m_60;
    Mt_Blob38  m_98;
};
static_assert(sizeof(Mt_BinItem6) == 0xd0, "Mt_BinItem6");
// Accessors of the parameter lists of a 0xc8-byte item: counts +0x60 / +0x98, lists +0x78 / +0xb0.
static inline int32_t& Mt_ItemCount(uint8_t* item, int k) { return *(int32_t*)(item + (k ? 0x98 : 0x60)); }
static inline void*&   Mt_ItemList(uint8_t* item, int k) { return *(void**)(item + (k ? 0xb0 : 0x78)); }
struct Mt_BinItemSet
{
    uint8_t* m_items;                        // +0x00 0xc8- (then 0xd0-) byte items
    int32_t  m_count;                        // +0x08
};
struct Mt_BinRecord { Mt_BinItemSet* m_set; uint8_t pad_08[0x10]; };   // 0x18 bytes [V stride]
struct Mt_Binary
{
    uint32_t      m_numRecords;              // +0x00
    uint32_t      m_version;                 // +0x04 3..6
    Mt_BinRecord* m_records;                 // +0x08
};

// Version 4 -> 5 for one parameter list: copies the 0x20-byte records into new 0x30-byte ones.
static inline void Mt_UpgradeParams4(uint8_t* item, int k)
{
    Mt_BinParam4* src = (Mt_BinParam4*)Mt_ItemList(item, k);
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    Mt_BinParam5* dst = new (&ctx) Mt_BinParam5[Mt_ItemCount(item, k)];
    for (int64_t i = 0; i < Mt_ItemCount(item, k); i++) {
        dst[i].m_00 = src->m_00;
        memcpy(dst[i].m_08, src->m_08, 0x10);
        dst[i].m_18 = src->m_18;
        dst[i].m_1c = 1;
        dst[i].m_20 = (uint32_t)i;
        src++;
    }
    Mt_ItemList(item, k) = dst;
}

// @func 0x00afe910
// PrepareBinary (assert function string; the short name is taken by geometry-desc.cpp, so
// the placeholder stays).  Upgrades the material binary in place from version 3 to 6:
// 3 -> 4 clears byte 6 of every 0x20-byte record of both lists of every item; 4 -> 5 widens
// the records to 0x30 bytes; 5 -> 6 widens the items from 0xc8 to 0xd0 bytes.  The old arrays
// are not freed.
// Original code kept: the 3 -> 4 pass repeats the same list count-of-the-item times instead of
// advancing to another list.
void sub_0afe910(Unk_MaterialTableCopy* p)
{
    Mt_Binary* bin = (Mt_Binary*)p;
    if (bin->m_version < 3)
        RECON_ASSERTF(false, "false", s_file, "PrepareBinary", 0x19a,
                      "Binary version %d of the material data is not supported!", bin->m_version);
    switch (bin->m_version) {
    case 3:
        for (uint32_t i = 0; i < bin->m_numRecords; i++) {
            Mt_BinItemSet* set = bin->m_records[i].m_set;
            for (uint32_t j = 0; j < (uint32_t)set->m_count; j++) {
                uint8_t* item = set->m_items + (uint64_t)j * 0xc8;
                for (int k = 0; k < 2; k++) {
                    uint32_t n = (uint32_t)Mt_ItemCount(item, k);
                    Mt_BinParams3* params = (Mt_BinParams3*)Mt_ItemList(item, k);
                    if (n == 0 || params->m_count == 0)
                        continue;
                    for (uint32_t a = 0; a < n; a++)
                        for (uint64_t b = 0; b < params->m_count; b++)
                            params->m_data[6 + b * 0x20] = 0;
                }
            }
        }
        bin->m_version = 4;
        // fall through
    case 4:
        for (uint64_t i = 0; i < bin->m_numRecords; i++) {
            Mt_BinItemSet* set = bin->m_records[i].m_set;
            for (int64_t j = 0; j < set->m_count; j++) {
                uint8_t* item = set->m_items + j * 0xc8;
                if (Mt_ItemCount(item, 0))
                    Mt_UpgradeParams4(item, 0);
                if (Mt_ItemCount(item, 1))
                    Mt_UpgradeParams4(item, 1);
            }
        }
        bin->m_version = 5;
        // fall through
    case 5:
        for (uint64_t i = 0; i < bin->m_numRecords; i++) {
            Mt_BinItemSet* set = bin->m_records[i].m_set;
            Unk_AllocContext ctx;
            ctx.field_00 = 8;
            Mt_BinItem6* dst = new (&ctx) Mt_BinItem6[set->m_count];
            const Mt_BinItem5* src = (const Mt_BinItem5*)set->m_items;
            for (int64_t j = 0; j < set->m_count; j++) {
                dst[j].m_00 = src[j].m_00;
                dst[j].m_02 = src[j].m_02;
                dst[j].m_04 = src[j].m_04;
                dst[j].m_06 = 0x100;   // UNRESOLVED: two 16-bit stores of 0x100 (or four bytes 0,1,0,1)
                dst[j].m_08 = 0x100;
                dst[j].m_10 = src[j].m_08;
                dst[j].m_18 = src[j].m_10;
                dst[j].m_1c = src[j].m_14;
                dst[j].m_20 = src[j].m_18;
                dst[j].m_24 = src[j].m_1c;
                dst[j].m_60 = src[j].m_58;
                dst[j].m_98 = src[j].m_90;
            }
            set->m_items = (uint8_t*)dst;
        }
        bin->m_version = 6;
        break;
    default:
        break;
    }
}

// @func 0x00afeee0
// Effect record whose key equals `key` and whose name (string-table index, or the out-of-range
// marker) equals `name`; NULL when none.
Unk_NgenEffect* sub_0afeee0(Unk_GeoBuildArgs* args, const char* name, uint64_t key)
{
    const Mt_Table* t = (const Mt_Table*)args;
    for (uint64_t i = 0; i < t->m_numEffects; i++) {
        const Mt_EffectRecord& rec = t->m_effects[i];
        if (rec.m_key != key)
            continue;
        const char* s = rec.m_nameIndex < t->m_strings->m_00 ? t->m_strings->m_08[rec.m_nameIndex]
                                                             : "#OUT_OF_RANGE_INDEX_FOR_STRING_TABLE#";
        if (strcmp(s, name) == 0)
            return rec.m_effect;
    }
    return NULL;
}

// Calls slot 0 (login) / slot 1 (logout) of a list node's vtable (vt_14f07c0 for the head,
// whose slots are the empty 0xaff2d0 / 0xaff2e0).
typedef void (*Mt_LoginFn)(Unk_MaterialListNode* node, Unk_MaterialTable* t, uint32_t key);
typedef void (*Mt_LogoutFn)(Unk_MaterialListNode* node, void* t);

// @func 0x00afefd0
// Adds a table to the master table unless its key is already there; tells every listener.
void LoginMaterialTable(Unk_MaterialTable* t, uint32_t key)
{
    for (uint64_t i = 0; i < g_1820700; i++) {
        if (g_181e700[i].field_08 == key)
            return;
    }
    RECON_ASSERT(g_1820700 < 0x200, "m_numEntries < kMaxNumEntries", s_file, "LoginMaterialTable", 0x26c);
    if (g_1820700 > 0x1fe) {
        sub_0c84610(6);
        sub_0c84a70("No more room in master material table!!!!!\n");
        return;
    }
    for (Unk_MaterialListNode* node = g_1820708.field_08; node != &g_1820708; node = node->field_08)
        ((Mt_LoginFn*)node->field_00)[0](node, t, key);
    Unk_MasterMaterialEntry& e = g_181e700[g_1820700++];
    e.field_08 = key;
    e.field_00 = t;
}

// @func 0x00aff100
// Tells every listener, then removes every master entry pointing at the table (the last entry
// moves into the hole, which is examined again).
void sub_0aff100(void* pTable)
{
    for (Unk_MaterialListNode* node = g_1820708.field_08; node != &g_1820708; node = node->field_08)
        ((Mt_LogoutFn*)node->field_00)[1](node, pTable);
    uint32_t n = g_1820700;
    if (n == 0)
        return;
    for (int32_t i = 0; (uint32_t)i < n; i++) {
        if (g_181e700[i].field_00 == pTable) {
            n--;
            g_1820700 = n;
            g_181e700[i].field_00 = g_181e700[n].field_00;
            g_181e700[i].field_08 = g_181e700[n].field_08;
            i--;
        }
    }
}

// @func 0x00aff2f0 sym=_GLOBAL__sub_I_material_table.cpp
// Static initialiser: constructs the lock g_181e670 and the list head g_1820708 (vtable
// vt_14f07c0, empty links).  INFERRED: written as explicit stores; the original constructs a
// class whose type is unknown.
extern void* vt_14f07c0[];   // 0x14f07c0: two zero header words, slots 0xaff2d0 / 0xaff2e0
static void Mt_StaticInit()
{
    __sync_lock_test_and_set(&g_181e670.m_word, (int64_t)0);
    g_181e670.field_10 = 0;
    g_1820708.field_08 = NULL;
    g_1820708.field_10 = NULL;
    g_1820708.field_00 = &vt_14f07c0[2];
}
static struct Mt_StaticInitRunner { Mt_StaticInitRunner() { Mt_StaticInit(); } } s_mtStaticInit;
