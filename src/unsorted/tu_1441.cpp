// TU 1441 (0xc27b70..0xc2820d, 9 functions; all here).  Reconstruction by render-53.
//
// Path UNRESOLVED.  The TU has no path string of its own; its only strings are the inlined
// GetMaterial assert of '.\ndlib/render/interface/material-table.h' (header code).  It sits
// between ndlib/render/lighting/lightenv-funcs.cpp (TU 1440) and ndlib/render/ngen/json-mesh.cpp
// (TU 1442); db/curated/tu_modules.csv gives ndlib/render (neighbour interpolation, low).
//
// Shader look-ups by shader key (Igs_ShaderKey in ingame-shaders.cpp: dword +0x0c << 40 | dword
// +0x08 << 8 of the object a shader handle points at):
//   * 0xc27d50 / 0xc27e30: pixel / vertex shader handle with a key, first in the shader cache
//     g_1a75700 (side 0 / side 1, used slots of its bitmap), then in the shader library g_178c798
//     (pixel / vertex group); 0xc27f10: compute shader handle from the library.  Callers in
//     TU 1317 (ndgi, 0xb4f020 / 0xb4f4d0).
//   * 0xc280b0 / 0xc280e0 / 0xc27f80: search every material table (sub_0aff200) for the material
//     pass whose two shaders have the keys of a query record; 0xc281a0 fills a record's three
//     library slots from its keys.
// Roles [I]; layouts [V] at the offsets given.  The TU has no static initialiser.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/render.h"       // g_1a75700, g_178c798, sub_0a9a730.., sub_0aff200
#include "unk/ndlib-util.h"   // Unk_MaterialTable

// @func 0x00c27b70 sym=_ZL11sub_0c27b70PcmPKcz
// @func 0x00c27c30 sym=_ZL11sub_0c27c30PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c27b70, sub_0c27c30)

// The key of the object a shader handle points at (same as ingame-shaders.cpp's Igs_ShaderKey).
static inline uint64_t T1441_Key(const void* pObj)
{
    const uint32_t* p = (const uint32_t*)pObj;
    return ((uint64_t)p[3] << 40) | ((uint64_t)p[2] << 8);
}

// One group of the shader library g_178c798: count at +off, handle table at +off + 0x10
// (vertex +0x10 / +0x20, pixel +0x30 / +0x40, compute +0x60 / +0x70) [V].
static inline uint32_t T1441_LibCount(uint32_t off)
{
    return *(const uint32_t*)(g_178c798 + off);
}
static inline void** T1441_LibTable(uint32_t off)
{
    return *(void***)(g_178c798 + off + 0x10);
}

// Handle of the shader with `key` among the used slots of one side of the shader cache, then in
// one group of the library; NULL if none.  The slot NULL tests are as in the image [V 0xc27d8d].
static inline void* T1441_Find(uint32_t side, uint32_t libOff, uint64_t key)
{
    if (key == 0)
        return NULL;
    Unk_NgenShaderCacheSide* s = &g_1a75700->m_sides[side];
    for (int64_t i = 0; i < 0x2000; ++i) {
        if (!((s->m_20[i >> 6] >> (i & 63)) & 1))
            continue;
        void** pSlot = &s->m_468[i].m_08;
        if (pSlot != NULL && T1441_Key(*(void**)*pSlot) == key)
            return *pSlot;
    }
    const uint32_t count = T1441_LibCount(libOff);
    for (int64_t i = 0; i < (int64_t)count; ++i) {
        void** pSlot = &T1441_LibTable(libOff)[(int32_t)i];
        if (pSlot != NULL && T1441_Key(*(void**)*pSlot) == key)
            return *pSlot;
    }
    return NULL;
}

// @func 0x00c27d50
// Pixel shader handle with `key` (cache side 0, then the library's pixel group); NULL for key 0.
void* sub_0c27d50(uint64_t key)
{
    return T1441_Find(0, 0x30, key);
}

// @func 0x00c27e30
// Vertex shader handle with `key` (cache side 1, then the library's vertex group).
void* sub_0c27e30(uint64_t key)
{
    return T1441_Find(1, 0x10, key);
}

// @func 0x00c27f10
// Compute shader handle with `key` from the library's compute group; the key object is the
// second word of the handle's object, as in sub_0a9a7d0 [V 0xc27f4f].
void* sub_0c27f10(uint64_t key)
{
    if (key == 0)
        return NULL;
    const uint32_t count = T1441_LibCount(0x60);
    for (int64_t i = 0; i < (int64_t)count; ++i) {
        void** pSlot = &T1441_LibTable(0x60)[(int32_t)i];
        if (pSlot != NULL && T1441_Key(((void**)*pSlot)[1]) == key)
            return *pSlot;
    }
    return NULL;
}

// A material as sub_0c27f80 reads it (file-local view; fields [V], roles [I]).
struct Unk_T1441Pass
{
    uint8_t  pad_00[8];
    uint8_t* m_08;            // +0x08 object whose +0x30 holds the first shader handle
    uint8_t* m_10;            // +0x10 object whose +0x30 holds the second shader handle
    uint8_t  pad_18[8];
    void*    m_20;            // +0x20
};
struct Unk_T1441Material
{
    uint32_t        m_count;  // +0x00
    uint8_t         pad_04[4];
    Unk_T1441Pass** m_passes; // +0x08
};

// Query record of sub_0c280b0 (0x38 bytes; file-local view, fields [V], roles [I]).
struct Unk_T1441Query
{
    uint64_t           m_key0;      // +0x00 key of the first shader
    uint64_t           m_key1;      // +0x08 key of the second shader
    Unk_T1441Material* m_material;  // +0x10 result: material (NULL: not found)
    Unk_T1441Pass*     m_pass;      // +0x18
    void*              m_20;        // +0x20 the pass's +0x20
    void*              m_shader0;   // +0x28 first shader handle
    void*              m_shader1;   // +0x30 second shader handle
};

// @func 0x00c27f80
// Clears the results of q, then looks for the pass of pMaterial whose two shaders have keys
// q->m_key0 / m_key1 and stores it.  ORIGINAL BUG (kept): a NULL pass table is not skipped; the
// pass pointer is then NULL and its fields are read anyway [V 0xc28026].
void sub_0c27f80(void* pMaterial, void* pQuery)
{
    Unk_T1441Material* m = (Unk_T1441Material*)pMaterial;
    Unk_T1441Query* q = (Unk_T1441Query*)pQuery;
    q->m_material = NULL;
    q->m_pass = NULL;
    q->m_20 = NULL;
    q->m_shader0 = NULL;
    q->m_shader1 = NULL;
    const uint32_t count = m->m_count;
    for (int64_t i = 0; i < (int64_t)count; ++i) {
        Unk_T1441Pass* const* pSlot = &m->m_passes[(int32_t)i];
        Unk_T1441Pass* pass = pSlot ? *pSlot : NULL;
        void* s0 = *(void**)(pass->m_08 + 0x30);
        if (T1441_Key(**(void***)s0) != q->m_key0)
            continue;
        void* s1 = *(void**)(pass->m_10 + 0x30);
        if (T1441_Key(**(void***)s1) == q->m_key1) {
            q->m_material = m;
            q->m_pass = pass;
            q->m_20 = pass->m_20;
            q->m_shader0 = s0;
            q->m_shader1 = s1;
            return;
        }
    }
}

// @func 0x00c280e0
// sub_0aff200 callback: until q has a result, tries every material of the table (inlined
// GetMaterial, material-table.h line 0xa6, with its assert) [V].
static void sub_0c280e0(void* pTable, void* pQuery)
{
    const Unk_MaterialTable* t = (const Unk_MaterialTable*)pTable;
    Unk_T1441Query* q = (Unk_T1441Query*)pQuery;
    if (q->m_material != NULL)
        return;
    const uint64_t n = t->count;
    for (uint64_t i = 0; (int64_t)i < (int64_t)n; ++i) {
        RECON_ASSERT((uint32_t)i < t->count, "index < m_numMaterials", ".\\ndlib/render/interface/material-table.h",
                     "GetMaterial", 0xa6);
        sub_0c27f80(*(void* const*)((const uint8_t*)t->entries + i * 0x28), q);
        if (q->m_material != NULL)
            return;
    }
}

// @func 0x00c280b0
// Clears the results of q and runs sub_0c280e0 over every material table (tail call).
void sub_0c280b0(void* pQuery)
{
    Unk_T1441Query* q = (Unk_T1441Query*)pQuery;
    q->m_material = NULL;
    q->m_pass = NULL;
    q->m_20 = NULL;
    q->m_shader0 = NULL;
    q->m_shader1 = NULL;
    sub_0aff200(sub_0c280e0, q);
}

// Record of sub_0c281a0 (0x30 bytes; file-local view, fields [V], roles [I]).
struct Unk_T1441Keys
{
    uint64_t m_vs;        // +0x00 vertex-shader key
    uint64_t m_ps;        // +0x08 pixel-shader key
    uint64_t m_cs;        // +0x10 compute-shader key
    void**   m_psSlot;    // +0x18 sub_0a9a780 result
    void**   m_vsSlot;    // +0x20 sub_0a9a730 result
    void**   m_csSlot;    // +0x28 sub_0a9a7d0 result
};

// @func 0x00c281a0
// Clears the three slots of p, then looks up each non-zero key in the shader library.
void sub_0c281a0(void* p)
{
    Unk_T1441Keys* k = (Unk_T1441Keys*)p;
    k->m_psSlot = NULL;
    k->m_vsSlot = NULL;
    k->m_csSlot = NULL;
    if (k->m_vs)
        k->m_vsSlot = sub_0a9a730(g_178c798, k->m_vs);
    if (k->m_ps)
        k->m_psSlot = sub_0a9a780(g_178c798, k->m_ps);
    if (k->m_cs)
        k->m_csSlot = sub_0a9a7d0(g_178c798, k->m_cs);
}
