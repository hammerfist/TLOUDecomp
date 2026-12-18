// shared/src/ndlib/render/ngen/material.cpp (TU 1329, 0xb65e00..0xb6d3f0, 79 functions).
// Path from the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/
// ngen/material.cpp' (unique-cpp-path-string).  Reconstruction by render-4.
//
// Material shaders: a material instance (Unk_NgenMatInst) owns one technique (Unk_NgenTechnique,
// 0xa0 bytes) per technique description of its effect; a technique owns a vertex and a pixel
// shader info (Unk_NgenShaderInfo, 0x90 bytes).  Draw bindings (Unk_NgenBindings) hold the
// constant-buffer, sampler and texture slots of one shader; pixel bindings also hold a pixel
// shader taken from the cache g_1a75700.  Parameter default values are hex text or raw bytes
// (CreateDefaultValue); semantic names are looked up case-insensitively in g_14f11e0.
//
// Names with image evidence (assert function strings of this file): CreateDefaultValue,
// SetupTechniques, AllocateBuffers, PrepareConstants; HexToVal is an inlined helper.
// Layouts are in unk/render.h, section "ngen/material.cpp (TU 1329, render-4)".
//
// 78 of 79 functions after render-28.  Second pass by render-28: 0xb68830, the vertex 'Apply' pair
// 0xb6a460 / 0xb6a7b0, 0xb6b770 (material setup), NameToNameId 0xb6bd30 (delimiter "," at
// 0x117eb3a), 0xb6c0e0 (pass slots from g_14f1a10), the shader-pool code inlined from
// '.\ndlib/render/ngen/shader-pool.h' (0xb6c4e0 / 0xb6cc30 get, 0xb6c9c0 / 0xb6d110 release,
// 0xb6c840 / 0xb6cf90 two Unk_HashTable::Insert instantiations) and the static initialiser 0xb6d380.
// render-43 added Initialize 0xb66700 (shader info from its description): 79 of 79.  Its
// signature is now void / bool a6 (see unk/render.h).  Offsets it reads in padding of the shared
// structs go through the file-local InitField accessor.
// Not reconstructed: none.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"           // Unk_SpinLockAcquire / Release
#include "unk/ndlib-util.h"       // StringToStringId
#include "unk/hash.h"             // sub_0c68580 (FNV-1)
#include "unk/corelib-memory.h"   // sub_0c81070 (operator delete[]), sub_0c7d290
#include "unk/startup.h"          // PushAllocator, PopAllocator, g_1524a70
#include "unk/level.h"            // g_181a770
#include "unk/ndlib-fx.h"         // g_1a51360 (state-object cache)
#include "unk/ndlib-io.h"         // sub_037d320 (sprintf)
#include "unk/render.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/material.cpp";
static const char s_outOfRange[] = "#OUT_OF_RANGE_INDEX_FOR_STRING_TABLE#";

static_assert(sizeof(Unk_NgenShaderInfo) == 0x90, "Unk_NgenShaderInfo");
static_assert(sizeof(Unk_NgenTechnique) == 0xa0, "Unk_NgenTechnique");
static_assert(sizeof(Unk_NgenTechniqueDesc) == 0xd0, "Unk_NgenTechniqueDesc");
static_assert(sizeof(Unk_NgenSamplerDesc) == 0x3c, "Unk_NgenSamplerDesc");
static_assert(sizeof(Unk_NgenBindings) == 0x40, "Unk_NgenBindings");
static_assert(sizeof(Unk_NgenShaderCacheSide) == 0x470, "Unk_NgenShaderCacheSide");
static_assert(offsetof(Unk_NgenShaderCacheSide, m_table) == 0x420, "Unk_NgenShaderCacheSide");
static_assert(sizeof(Unk_NgenMatInst) == 0x20, "Unk_NgenMatInst");

// INFERRED: g_1a75700 (.bss) is owned by this TU: only this file's functions use it.
Unk_NgenShaderCache* g_1a75700;

// ---------------------------------------------------------------------------
// Inlined helpers
// ---------------------------------------------------------------------------

// String-table entry, or the out-of-range marker.  Inlined at every caller [V 0xb661f8].
static inline const char* StrTableGet(const Unk_NgenStringTable* table, uint16_t index)
{
    return index < table->m_00 ? table->m_08[index] : s_outOfRange;
}

// Unk_CBufferInfo fields not named in the shared struct (const-buffer-mgr.cpp owns it):
// +0x08 scope index and +0x18 m_type [N 'm_aConstantBufferInfo[iConstBuffer]->m_type'].
static inline uint32_t CbInfoScope(const Unk_CBufferInfo* ci)
{
    return *(const uint32_t*)((const uint8_t*)ci + 0x08);
}
static inline uint32_t CbInfoType(const Unk_CBufferInfo* ci)
{
    return *(const uint32_t*)((const uint8_t*)ci + 0x18);
}
static const uint32_t kCBufferTypeConstantBuffer = 1;   // [N] value [V 0xb680d0]

static inline char AsciiLower(char c)
{
    return (unsigned char)(c - 'A') < 26 ? (char)(c + 0x20) : c;
}

// Case-insensitive equality, inlined in the g_14f11e0 searches [V 0xb66006].
static inline bool StrEqualNoCase(const char* a, const char* b)
{
    for (;; ++a, ++b) {
        const char la = AsciiLower(*a);
        const char lb = AsciiLower(*b);
        const bool end = *a == 0 || *b == 0;
        if (end || la != lb)
            return end && la == lb;
    }
}

// Case-sensitive equality, inlined in CreateDefaultValue [V 0xb665a0].
static inline bool StrEqual(const char* a, const char* b)
{
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

// 'HexToVal' [N assert function], inlined in CreateDefaultValue and sub_0b68fb0.
static inline uint8_t HexToVal(char c)
{
    if (c >= '0' && c <= '9')
        return (uint8_t)(c - '0');
    if (c >= 'A' && c <= 'F')
        return (uint8_t)(c - 'A' + 10);
    if (c >= 'a' && c <= 'f')
        return (uint8_t)(c - 'a' + 10);
    RECON_ASSERTF(false, "(c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f')",
                  s_file, "HexToVal", 0xfd, "'%c' (%d, 0x%x) is not a valid hex character!", (int)c,
                  (int)c, (int)c);
    return 0;
}

// Find the pool entry with the info's key; -1 when there is none [V 0xb696c0].
static inline int32_t FindCbEntry(const Unk_NgenCbView* view, const Unk_CBufferInfo* ci)
{
    const uint64_t n = view->m_count;
    for (uint64_t j = 0; j < n; ++j)
        if (view->m_pEntries[j].m_keyHi == ci->m_keyHi && view->m_pEntries[j].m_keyLo == ci->m_keyLo)
            return (int32_t)j;
    return -1;
}

// GPU buffer of the entry for a constant-buffer info, or NULL [V 0xb69680].
static inline void* LookupCbBuffer(const Unk_NgenCbView* views, const Unk_CBufferInfo* ci)
{
    const Unk_NgenCbView* view = &views[CbInfoScope(ci)];
    void* buffer = NULL;
    if (view->m_count) {
        const int32_t idx = FindCbEntry(view, ci);
        if (idx != -1) {
            const Unk_CBufferEntry* e = &view->m_pEntries[(uint32_t)idx];
            buffer = (e->m_30 - 7 < 2) ? e->m_08 : e->m_pBuffer;
        }
    }
    return buffer;
}

static inline void* SamplerSharps()
{
    return *(void**)(g_1a51360 + 0x2670);   // Unk_ObjectCache::m_pSamplerSharps
}

// ---------------------------------------------------------------------------

// @func 0x00b65e00 sym=_ZL11sub_0b65e00PcmPKcz
// @func 0x00b65ec0 sym=_ZL11sub_0b65ec0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b65e00, sub_0b65ec0)

// @func 0x00b65fe0
// Id of a name in g_14f11e0 (case-insensitive), 0xffffff when absent.
uint32_t sub_0b65fe0(const char* name)
{
    for (uint64_t i = 0; i < 0x83; ++i)
        if (StrEqualNoCase(g_14f11e0[i].m_pName, name))
            return g_14f11e0[i].m_id;
    return 0xffffff;
}

// @func 0x00b66080
// Id of the first name of a parameter (0xffffff when it has none).  Caller sub_0b63c70.
uint32_t sub_0b66080(const Unk_NgenParamName* p)
{
    if (!p->m_00)
        return 0xffffff;
    return sub_0b65fe0(p->m_00);
}

// @func 0x00b66130
// Link key of a parameter: the id of its first name, otherwise the hash of its fallback name.
uint32_t sub_0b66130(const Unk_NgenParamName* p)
{
    // INFERRED: the found path does not compare the id with 0xffffff, so the search is
    // written with an early return rather than through sub_0b66080.
    if (p->m_00)
        for (uint64_t i = 0; i < 0x83; ++i)
            if (StrEqualNoCase(g_14f11e0[i].m_pName, p->m_00))
                return sub_0b95fa0(g_14f11e0[i].m_id, NULL);
    return sub_0b95fa0(0xffffff, p->m_08);
}

// @func 0x00b661f0
// Names of a parameter: only the fallback name (string m_02), when not empty.  No callers.
void sub_0b661f0(Unk_NgenParamName* out, const Unk_NgenStringTable* table, const Unk_NgenParamDesc* d)
{
    out->m_00 = NULL;
    out->m_08 = NULL;
    const char* name = StrTableGet(table, d->m_02);
    if (*name)
        out->m_08 = name;
}

// @func 0x00b66220
// Names of a parameter: the semantic (string m_04) when not empty, otherwise the name m_02.
void sub_0b66220(Unk_NgenParamName* out, const Unk_NgenStringTable* table, const Unk_NgenParamDesc* d)
{
    out->m_00 = NULL;
    out->m_08 = NULL;
    const char* name = StrTableGet(table, d->m_02);
    const char* semantic = StrTableGet(table, d->m_04);
    if (*semantic)
        out->m_00 = semantic;
    else if (*name)
        out->m_08 = name;
}

// @func 0x00b66270
bool sub_0b66270(const Unk_NgenParamName* p)
{
    return p->m_08 == NULL && p->m_00 == NULL;
}

// @func 0x00b66290
// Fills dst with a parameter's default value (raw bytes, or hex text two digits per byte),
// then overrides it with the parameter of the same name, if any.  Only for parameters without
// names (sub_0b66270).  Caller sub_0b63c70.
void CreateDefaultValue(const Unk_NgenParamName* pName, const Unk_NgenStringTable* table, void* dst,
                        uint64_t sizeDefaultValue, bool binary, const Unk_NgenParamDesc* d,
                        const Unk_CBufferParam* params, uint32_t numParams)
{
    if (!sub_0b66270(pName))
        return;
    const uint32_t size = d->m_18;
    RECON_ASSERT(size == sizeDefaultValue, "size == sizeDefaultValue", s_file, "CreateDefaultValue", 0x140);
    if (binary) {
        if (d->m_08)
            memcpy(dst, d->m_08, size);
        else
            memset(dst, 0, size);
    } else {
        // Original: no NULL check on the text before strlen.
        const char* text = (const char*)d->m_08;
        const size_t strLen = strlen(text);
        RECON_ASSERT(strLen == (uint32_t)(size * 2), "strLen == size * 2", s_file, "CreateDefaultValue",
                     0x14d);
        uint8_t* out = (uint8_t*)dst;
        for (uint32_t i = 0; i < size; ++i) {
            const uint8_t hi = HexToVal(text[(uint32_t)(2 * i)]);
            const uint8_t lo = HexToVal(text[(uint32_t)(2 * i + 1)]);
            out[i] = (uint8_t)((hi << 4) + lo);
        }
    }

    const char* paramName = StrTableGet(table, d->m_00);
    for (uint32_t i = 0; i < numParams; ++i) {
        if (StrEqual(params[i].m_pName, paramName)) {
            const uint32_t n = (uint32_t)params[i].m_numDwords;
            const uint32_t* src = (const uint32_t*)params[i].m_pData;
            for (uint64_t k = 0; k < n; ++k)
                ((uint32_t*)dst)[k] = src[k];
            return;
        }
    }
}

// @func 0x00b666d0
// Texture object of texture slot 'index' (caller GetSkyFogColor).
void* sub_0b666d0(const Unk_NgenShaderInfo* info, uint32_t index)
{
    return info->m_70[index].m_08;
}

// @func 0x00b666e0 sym=_ZN18Unk_NgenShaderInfoC2Ev
Unk_NgenShaderInfo::Unk_NgenShaderInfo()
{
    memset(this, 0, sizeof(*this));
}

// ---- render-43: Initialize (0xb66700) ----
// Offsets read by Initialize that are padding in the shared declarations (INFERRED overlays,
// [V 0xb66746..0xb67cab]): shader description +0x00 sampler count / +0x10 samplers (0x3c),
// +0x04 texture count / +0x18 textures (8 bytes: name index, semantic index, slot), +0x08
// constant-buffer count / +0x20 Unk_CBufferDesc; shader info +0x10 type-3 slot count, +0x24
// link flags, +0x28 byte; material record +0x00 name, texture slot +0x00 name; source +0x18
// count / +0x20 (hint record, +0x10 name); link / registry info +0x18 / +0x14 flags.
struct Init_TexDesc
{
    uint16_t m_name;   // +0x00 string-table index
    uint16_t m_sem;    // +0x02 string-table index (link name)
    uint32_t m_slot;   // +0x04
};
template <typename T>
static inline T& InitField(const void* p, size_t offset)
{
    return *(T*)((char*)p + offset);
}
static inline const Unk_NgenSamplerDesc* InitSamplers(const Unk_NgenShaderDesc* d)
{
    return InitField<const Unk_NgenSamplerDesc*>(d, 0x10);
}
static inline const Init_TexDesc* InitTextures(const Unk_NgenShaderDesc* d)
{
    return InitField<const Init_TexDesc*>(d, 0x18);
}
static inline const Unk_CBufferDesc* InitCBuffers(const Unk_NgenShaderDesc* d)
{
    return InitField<const Unk_CBufferDesc*>(d, 0x20);
}

// Texture binding of parameter-binding.h ('BaseTextureBinding' [N] assert function): texIndex in
// bits 0..7, hwIndex in bits 8..14, type in bits 15..16.  The default constructor only sets the
// type to 3, leaving the other bits as they were (the image ORs 0x18000 into uninitialised
// stack and new[] memory).
struct BaseTextureBinding
{
    uint32_t m_bits;
    BaseTextureBinding() { m_bits |= 0x18000; }
    BaseTextureBinding(uint64_t hwIndex, uint32_t texIndex, uint32_t type)
    {
        RECON_ASSERT(hwIndex < (1 << 7), "hwIndex < (1<<7)", ".\\ndlib/render/shading/parameter-binding.h",
                     "BaseTextureBinding", 0x26);
        RECON_ASSERT(texIndex < (1 << 8), "texIndex < (1<<8)", ".\\ndlib/render/shading/parameter-binding.h",
                     "BaseTextureBinding", 0x27);
        m_bits = (uint8_t)texIndex + (((uint32_t)hwIndex << 8) & 0x7f00) + (type << 15);
    }
};
static const uint32_t kNumBindingSlots = 32;   // [N] name; value from the frame (0x20 entries)

// strncmp(a, b, n) == 0 as inlined in Initialize [V 0xb672f8].
static inline bool StrNEqual(const char* a, const char* b, uint32_t n)
{
    for (; n != 0; --n, ++a, ++b) {
        if (*b == 0 || *a != *b)
            return *a == *b;
        if (*a == 0)
            return true;
    }
    return true;
}

// @func 0x00b66700
// 'Initialize' [N assert function]: a shader info from its description.  Slot ranges (min..max)
// of the textures, samplers and constant buffers of types 1 and 3; the sampler and texture
// arrays; a report when type-1 buffers and slots disagree; a copy of 'name'.  Textures bind a
// mesh-shader link (semantic name) or a texture of the material record with the same name
// (g_tLightMap patched with sub_0b43c70 under render option +0x21c); samplers named '...CSamp'
// take two flags from the matching material texture.  Link textures become runtime (type 1)
// or instance (type 2) bindings; the constant buffers of types 1 and 3 are registered in
// g_1a53ad0 and the link flags of their parameters ORed into +0x24.
// Original behaviour kept: a sampler name shorter than 5 characters is compared from before
// its start; the bindings' uninitialised bits are kept.
void sub_0b66700(Unk_NgenShaderInfo* info, const Unk_NgenStringTable* table, Unk_NgenShaderDesc* desc,
                 Unk_GeoMatSrc* rec, Unk_GeoMatSource* src, bool flag, bool a6, const char* name)
{
    const Unk_GeoTexSlot* slots = rec->m_28;
    const uint64_t numSlots = rec->m_38;
    InitField<uint8_t>(info, 0x28) = (uint8_t)a6;
    info->m_00 = desc->m_28;
    info->m_08 = desc->m_30;
    RECON_ASSERTF(info->m_08 != 0, "m_shaderBinarySize > 0", s_file, "Initialize", 0x1c1, "Shader: %s",
                  InitField<const char*>(rec, 0));
    Unk_1a7a090* links = sub_0b965d0();
    info->m_3c = 0;
    info->m_50 = 0;

    // Slot ranges.
    const uint32_t numTex = InitField<uint32_t>(desc, 0x04);
    uint32_t texMin = 0xffffffff, texMax = 0;
    for (uint64_t i = 0; i < numTex; ++i) {
        const uint32_t v = InitTextures(desc)[i].m_slot;
        if (texMin > v)
            texMin = v;
        if (texMax < v)
            texMax = v;
    }
    const uint32_t numSamp = InitField<uint32_t>(desc, 0x00);
    uint32_t sampMin = 0xffffffff, sampMax = 0;
    for (uint64_t i = 0; i < numSamp; ++i) {
        const uint32_t v = (uint32_t)InitSamplers(desc)[i].m_04;
        if (sampMin > v)
            sampMin = v;
        if (sampMax < v)
            sampMax = v;
    }
    const uint64_t numCb = InitField<uint32_t>(desc, 0x08);
    uint32_t cbMin = 0xffffffff, cbMax = 0, cb3Min = 0xffffffff, cb3Max = 0;
    uint32_t numCb1 = 0, numCb3 = 0;
    for (uint64_t i = 0; i < numCb; ++i) {
        const Unk_CBufferDesc* cb = &InitCBuffers(desc)[i];
        if (cb->m_type == 3) {
            if (cb3Min > cb->m_20)
                cb3Min = cb->m_20;
            if (cb3Max < cb->m_20)
                cb3Max = cb->m_20;
            info->m_50 = ++numCb3;
        } else if (cb->m_type == 1) {
            if (cbMin > cb->m_20)
                cbMin = cb->m_20;
            if (cbMax < cb->m_20)
                cbMax = cb->m_20;
            info->m_3c = ++numCb1;
        }
    }
    uint32_t cbSlots = cbMax + 1 - cbMin;
    if (cbMin > cbMax) {
        cbMin = 0;
        cbSlots = 0;
    }
    uint32_t cb3Slots = cb3Max + 1 - cb3Min;
    if (cb3Min > cb3Max) {
        cb3Min = 0;
        cb3Slots = 0;
    }
    info->m_2c = cbMin;
    info->m_0c = cbSlots;
    info->m_30 = cb3Min;
    InitField<uint32_t>(info, 0x10) = cb3Slots;
    uint32_t sampSlots = sampMax + 1 - sampMin;
    if (sampMin > sampMax) {
        sampMin = 0;
        sampSlots = 0;
    }
    uint32_t texSlots = 1 - texMin + texMax;
    if (texMin > texMax) {
        texMin = 0;
        texSlots = 0;
    }
    info->m_34 = sampMin;
    info->m_14 = sampSlots;
    info->m_38 = texMin;
    info->m_18 = texSlots;
    info->m_68 = sampSlots ? (Unk_NgenSamplerDesc*)operator new[]((uint64_t)sampSlots * 0x3c) : NULL;
    info->m_70 = texSlots ? (Unk_NgenTexEntry*)operator new[]((uint64_t)texSlots << 4) : NULL;

    if ((numCb1 != 0) != (cbSlots != 0)) {
        const char* matName = "???";
        const char* hint = "???";
        if (rec)
            matName = InitField<const char*>(rec, 0);
        if (src && InitField<int32_t>(src, 0x18) > 0) {
            const void* h = *InitField<const void* const*>(src, 0x20);
            if (h)
                hint = InitField<const char*>(h, 0x10);
        }
        char msg[0x400];
        sub_037d320(msg,
                    "Mismatch between const buffer infos and slots: Run 'bl forceshader' on your level...\n"
                    "  Material name: %s\n  Geometry hint: %s",
                    matName, hint);
        sub_0c84610(6);
        sub_0c84a70("%s\n", msg);
        RECON_ASSERTF(false, (const char*)NULL, s_file, "Initialize", 0x200, "%s", msg);
    }

    char* copy = (char*)operator new[](strlen(name) + 1);
    info->m_88 = copy;
    strcpy(copy, name);
    for (uint64_t i = 0; i < info->m_18; ++i)
        info->m_70[i].m_type = 0;
    for (uint64_t i = 0; i < info->m_14; ++i)
        info->m_68[i].m_04 = -1;
    InitField<uint32_t>(info, 0x24) = 0;

    // Textures.
    for (uint32_t i = 0; i < InitField<uint32_t>(desc, 0x04); ++i) {
        const Init_TexDesc* t = &InitTextures(desc)[i];
        const char* texName = StrTableGet(table, t->m_name);
        Unk_NgenTexEntry* e = &info->m_70[t->m_slot - info->m_38];
        e->m_type = 0;
        const char* sem = StrTableGet(table, t->m_sem);
        const char* linkName = *sem ? sem : NULL;
        const bool isLightMap = g_181a770[0x21c] ? strcmp(texName, "g_tLightMap") == 0 : false;
        if (linkName) {
            const Unk_MeshShaderLink* link = links->Find(sub_0b95fa0(0xffffff, linkName));
            if (link) {
                e->m_type = 2;
                e->m_08 = (Unk_NgenTexObj*)link;
                InitField<uint32_t>(info, 0x24) |= InitField<uint32_t>(link, 0x18);
            }
        } else {
            for (uint64_t k = 0; k < numSlots; ++k) {
                if (!StrEqual(texName, InitField<const char*>(&slots[k], 0)))
                    continue;
                Unk_LoadedTexture* tex = FindTextureById(g_1820740, slots[k].m_20, false);
                if (!tex)
                    continue;
                e->m_type = 1;
                e->m_08 = (Unk_NgenTexObj*)tex;
                if (g_181a770[0x21c] && isLightMap)
                    sub_0b43c70((void* const*)((char*)tex + 0x10));
                break;
            }
        }
    }

    // Samplers.
    for (uint32_t i = 0; i < InitField<uint32_t>(desc, 0x00); ++i) {
        const Unk_NgenSamplerDesc* s = &InitSamplers(desc)[i];
        Unk_NgenSamplerDesc* dst = &info->m_68[(uint32_t)(s->m_04 - info->m_34)];
        *dst = *s;
        const char* sn = StrTableGet(table, *(const uint16_t*)dst);
        const uint64_t len = strlen(sn);
        const uint32_t stem = (uint32_t)len - 5;
        if (!StrEqual(sn + stem, "CSamp"))
            continue;
        const uint32_t numRecSlots = rec->m_38;
        for (uint32_t k = 0; k < numRecSlots; ++k) {
            const char* slotName = InitField<const char*>(&rec->m_28[k], 0);
            if ((uint32_t)strlen(slotName) != (uint32_t)len - 2 || stem == 0)
                continue;
            if (!StrNEqual(slotName, sn, stem))
                continue;
            const Unk_GeoTexture* g = &src->m_40[rec->m_28[k].m_18];
            dst->m_0c = InitField<uint8_t>(g, 0x10) ? 0 : 2;
            dst->m_10 = InitField<uint8_t>(g, 0x11) ? 0 : 2;
            break;
        }
    }

    // Link texture bindings.
    info->m_1c = 0;
    info->m_20 = 0;
    BaseTextureBinding runtime[kNumBindingSlots];
    BaseTextureBinding instance[kNumBindingSlots];
    for (uint64_t i = 0; i < info->m_18; ++i) {
        const Unk_NgenTexEntry* e = &info->m_70[i];
        if (e->m_type != 2)
            continue;
        const Unk_MeshShaderLink* link = (const Unk_MeshShaderLink*)e->m_08;
        if (link->m_1c == 1 && link->m_blockType == 6) {
            const uint32_t n = info->m_20++;
            instance[n] = BaseTextureBinding(i, link->m_offset, 2);
        } else if (link->m_1c == 0 && link->m_blockType == 6) {
            const uint32_t n = info->m_1c++;
            runtime[n] = BaseTextureBinding(i, link->m_offset, 1);
        } else {
            RECON_ASSERT(false, "0", s_file, "Initialize", 0x28d);
        }
    }
    RECON_ASSERT(info->m_1c < kNumBindingSlots, "m_numRuntimeTextureBindings < kNumBindingSlots", s_file,
                 "Initialize", 0x292);
    if (info->m_1c) {
        BaseTextureBinding* b = (BaseTextureBinding*)operator new[]((uint64_t)info->m_1c << 2);
        for (uint64_t k = 0; k < info->m_1c; ++k)
            b[k].m_bits |= 0x18000;   // the default constructor
        info->m_78 = (uint32_t*)b;
        for (uint32_t k = 0; k < info->m_1c; ++k)
            info->m_78[k] = runtime[k].m_bits;
    }
    RECON_ASSERT(info->m_20 < kNumBindingSlots, "m_numInstanceTextureBindings < kNumBindingSlots", s_file,
                 "Initialize", 0x29b);
    if (info->m_20) {
        BaseTextureBinding* b = (BaseTextureBinding*)operator new[]((uint64_t)info->m_20 << 2);
        for (uint64_t k = 0; k < info->m_20; ++k)
            b[k].m_bits |= 0x18000;   // the default constructor
        info->m_80 = (uint32_t*)b;
        for (uint32_t k = 0; k < info->m_20; ++k)
            info->m_80[k] = instance[k].m_bits;
    }

    // Constant buffers of type 1.
    const char* recName = InitField<const char*>(rec, 0);
    if (info->m_0c != 0) {
        const uint32_t n = info->m_3c;
        info->m_48 = (uint32_t*)operator new[]((uint64_t)n * 4);
        info->m_40 = (const Unk_CBufferInfo**)operator new[]((uint64_t)n * 8);
        int32_t iConstantBuffer = 0;
        for (uint32_t i = 0; i < InitField<uint32_t>(desc, 0x08); ++i) {
            const Unk_CBufferDesc* cb = &InitCBuffers(desc)[i];
            if (cb->m_type != 1)
                continue;
            info->m_48[iConstantBuffer] = cb->m_20;
            info->m_40[iConstantBuffer] = sub_0b63c70(&g_1a53ad0, table, cb, flag, a6,
                                                      info->m_88, (void*)recName);
            ++iConstantBuffer;
        }
        RECON_ASSERT((uint32_t)iConstantBuffer == info->m_3c, "iConstantBuffer == m_numConstantBufferInfos",
                     s_file, "Initialize", 0x2b7);
    } else {
        info->m_40 = NULL;
        info->m_48 = NULL;
    }

    // Link flags of the constant-buffer parameters (semantic name, else the parameter name).
    for (uint32_t i = 0; i < InitField<uint32_t>(desc, 0x08); ++i) {
        const Unk_CBufferDesc* cb = &InitCBuffers(desc)[i];
        for (int64_t j = 0; j < cb->m_numParams; ++j) {
            const Unk_NgenParamDesc* p = (const Unk_NgenParamDesc*)((const char*)cb->m_pParams + j * 0x20);
            if (p->pad_06[0] == 0)
                continue;
            const char* pname = StrTableGet(table, p->m_02);
            const char* psem = StrTableGet(table, p->m_04);
            uint32_t key;
            if (*psem) {
                uint32_t id = 0xffffff;
                for (uint64_t k = 0; k < 0x83; ++k)
                    if (StrEqualNoCase(g_14f11e0[k].m_pName, psem)) {
                        id = g_14f11e0[k].m_id;
                        break;
                    }
                key = sub_0b95fa0(id, NULL);
            } else {
                if (*pname == 0)
                    continue;
                key = sub_0b95fa0(0xffffff, pname);
            }
            const Unk_MeshShaderLink* link = links->Find(key);
            if (link)
                InitField<uint32_t>(info, 0x24) |= InitField<uint32_t>(link, 0x18);
        }
    }

    // Constant buffers of type 3.
    if (InitField<uint32_t>(info, 0x10) != 0) {
        const uint32_t n = info->m_50;
        info->m_60 = (uint32_t*)operator new[]((uint64_t)n * 4);
        info->m_58 = (const Unk_CBufferInfo**)operator new[]((uint64_t)n * 8);
        int32_t k = 0;
        for (uint32_t i = 0; i < InitField<uint32_t>(desc, 0x08); ++i) {
            const Unk_CBufferDesc* cb = &InitCBuffers(desc)[i];
            if (cb->m_type != 3)
                continue;
            info->m_60[k] = cb->m_20;
            info->m_58[k] = sub_0b63c70(&g_1a53ad0, table, cb, flag, a6, info->m_88, (void*)recName);
            InitField<uint32_t>(info, 0x24) |= InitField<uint32_t>(info->m_58[k], 0x14);
            ++k;
        }
    } else {
        info->m_58 = NULL;
        info->m_60 = NULL;
    }
}

// @func 0x00b67ce0
// Releases a shader info's arrays; each constant-buffer info is first removed from the
// registry g_1a53ad0.  The arrays are freed only when 'free' is set.  Caller sub_0b687a0.
void sub_0b67ce0(Unk_NgenShaderInfo* info, bool free)
{
    if (info->m_40) {
        for (uint32_t i = 0; i < info->m_3c; ++i)
            if (info->m_40[i])
                sub_0b64580(&g_1a53ad0, info->m_40[i]);
        if (free && info->m_40)
            sub_0c81070(info->m_40);
        info->m_40 = NULL;
    }
    if (info->m_48) {
        if (free)
            sub_0c81070(info->m_48);
        info->m_48 = NULL;
    }
    if (info->m_58) {
        for (uint32_t i = 0; i < info->m_50; ++i)
            sub_0b64580(&g_1a53ad0, info->m_58[i]);
        if (free && info->m_58)
            sub_0c81070(info->m_58);
        info->m_58 = NULL;
    }
    if (info->m_14 && info->m_68) {
        if (free)
            sub_0c81070(info->m_68);
        info->m_68 = NULL;
    }
    if (info->m_18 && info->m_70) {
        if (free)
            sub_0c81070(info->m_70);
        info->m_70 = NULL;
    }
    if (info->m_1c && info->m_78) {
        if (free)
            sub_0c81070(info->m_78);
        info->m_78 = NULL;
    }
    if (info->m_20 && info->m_80) {
        if (free)
            sub_0c81070(info->m_80);
        info->m_80 = NULL;
    }
    if (info->m_88) {
        if (free)
            sub_0c81070(info->m_88);
        info->m_88 = NULL;
    }
}

// @func 0x00b67ec0
// Mask of the texture indices of the type-2 bindings in m_80.  No callers.
uint64_t sub_0b67ec0(const Unk_NgenShaderInfo* info)
{
    uint64_t mask = 0;
    const uint64_t n = info->m_20;
    for (uint64_t i = 0; i < n; ++i) {
        const uint32_t b = info->m_80[i];
        if ((b & 0x18000) == 0x10000)
            mask |= 1ull << (b & 0xff);   // INFERRED: index mask 0xff (scalar shl uses cl)
    }
    return mask;
}

// @func 0x00b68090
// Registers the info's constant buffers of one scope.  Its own assert names it
// 'RegisterConstantBuffers' [N]; the name is not recorded because the material-level function
// of the same name is still unidentified.  No callers.
void sub_0b68090(const Unk_NgenShaderInfo* info, void* pDevice, Unk_CBufferPool* pPool, uint32_t scope,
                 uint32_t a, void* b)
{
    for (uint32_t i = 0; i < info->m_3c; ++i) {
        if (CbInfoScope(info->m_40[i]) != scope)
            continue;
        RECON_ASSERT(CbInfoType(info->m_40[i]) == kCBufferTypeConstantBuffer,
                     "m_aConstantBufferInfo[iConstBuffer]->m_type == kCBufferTypeConstantBuffer", s_file,
                     "RegisterConstantBuffers", 0x34e);
        RegisterCBufferInfo(pPool, pDevice, info->m_40[i], a, b);
    }
}

// @func 0x00b68140
// Unregisters the info's constant buffers of one scope (assert function
// 'UnregisterConstantBuffers' [N]; that name is already the material-level 0xb6b3c0).
void sub_0b68140(const Unk_NgenShaderInfo* info, Unk_CBufferPool* pPool, uint32_t scope)
{
    for (uint32_t i = 0; i < info->m_3c; ++i) {
        if (CbInfoScope(info->m_40[i]) != scope)
            continue;
        RECON_ASSERT(CbInfoType(info->m_40[i]) == kCBufferTypeConstantBuffer,
                     "m_aConstantBufferInfo[iConstBuffer]->m_type == kCBufferTypeConstantBuffer", s_file,
                     "UnregisterConstantBuffers", 0x35a);
        sub_0b62550(pPool, info->m_40[i]);
    }
}

// @func 0x00b681e0
// Adds every constant-buffer info (both lists) to the reference list of its scope.
void sub_0b681e0(const Unk_NgenShaderInfo* info, Unk_CBufferRefList* lists)
{
    for (uint32_t i = 0; i < info->m_3c; ++i)
        sub_0b658a0(&lists[CbInfoScope(info->m_40[i])], info->m_40[i]);
    for (uint32_t i = 0; i < info->m_50; ++i)
        sub_0b658a0(&lists[CbInfoScope(info->m_58[i])], info->m_58[i]);
}

// @func 0x00b68260
// True when string m_04 of the technique description contains 'needle' (caller sub_0b82830).
bool sub_0b68260(const Unk_NgenTechnique* t, const Unk_NgenStringTable* table, const char* needle)
{
    const Unk_NgenTechniqueDesc* d = t->m_98;
    if (!d)
        return false;
    const char* s;
    if (d->m_04 < table->m_00) {
        s = table->m_08[d->m_04];
        if (!s)
            return false;
    } else {
        s = s_outOfRange;
    }
    if (!needle || !*s || !*needle)
        return false;
    do {
        uint64_t k = 0;
        while (needle[k] && s[k] == needle[k])
            ++k;
        if (!needle[k])
            return true;
        ++s;
    } while (*s);
    return false;
}

// @func 0x00b687a0
// Releases a technique: with 'free' its two shader infos are released and deleted; the
// signature and both .blob buffers are always released.  Callers sub_0b69220 (and inlined in
// sub_0b682f0).
void sub_0b687a0(Unk_NgenTechnique* t, bool free)
{
    if (free) {
        if (t->m_08) {
            sub_0b67ce0(t->m_08, true);
            delete t->m_08;
            t->m_08 = NULL;
        }
        if (t->m_00) {
            sub_0b67ce0(t->m_00, true);
            delete t->m_00;
            t->m_00 = NULL;
        }
    }
    t->m_28 = NULL;
    t->m_30 = 0;
    sub_0b2d880(&t->m_20.m_00);
    sub_0c1ecf0(&t->m_78);
    sub_0c1ecf0(&t->m_88);
}

// @func 0x00b682f0
// Initialises a technique from its description: with a directory, both shaders are loaded from
// '.preproc' blob files (the description is patched to point at the loaded data), otherwise
// they come from the binary.  Then copies the render state and creates the signature.
// Returns false when a blob cannot be loaded.  Caller SetupTechniques.
bool sub_0b682f0(Unk_NgenTechnique* t, const Unk_NgenStringTable* table, bool flag, Unk_NgenTechniqueDesc* d,
                 Unk_GeoMatSrc* rec, Unk_GeoMatSource* src, const char* dir)
{
    t->m_98 = d;
    t->m_00 = NULL;
    t->m_08 = NULL;
    const char* name2 = StrTableGet(table, d->m_02);
    const char* name0 = StrTableGet(table, d->m_00);
    if (dir) {
        char path[0x400];
        sub_037d320(path, "%s/.preproc%s.%s.pixel.blob", dir, name2, name0);
        sub_0c1ecf0(&t->m_88);
        if (!sub_0c1ed20(&t->m_88, path)) {
            sub_0c1ecf0(&t->m_88);
            t->m_08 = NULL;
            sub_0b687a0(t, false);
            return false;
        }
        d->m_98.m_28 = t->m_88.m_00;
        d->m_98.m_30 = (uint32_t)t->m_88.m_08;
        Unk_NgenShaderInfo* ps = new Unk_NgenShaderInfo;
        sub_0b66700(ps, table, &d->m_98, rec, src, flag, 0, path);
        t->m_08 = ps;

        sub_037d320(path, "%s/.preproc%s.%s.vertex.blob", dir, name2, name0);
        sub_0c1ecf0(&t->m_78);
        if (!sub_0c1ed20(&t->m_78, path)) {
            // Original: the pixel shader info allocated above is not released here.
            sub_0c1ecf0(&t->m_78);
            t->m_00 = NULL;
            sub_0b687a0(t, false);
            return false;
        }
        d->m_60.m_28 = t->m_78.m_00;
        d->m_60.m_30 = (uint32_t)t->m_78.m_08;
        Unk_NgenShaderInfo* vs = new Unk_NgenShaderInfo;
        sub_0b66700(vs, table, &d->m_60, rec, src, flag, 0, path);
        t->m_00 = vs;
    } else {
        Unk_NgenShaderInfo* ps = new Unk_NgenShaderInfo;
        t->m_08 = ps;
        sub_0b66700(ps, table, &d->m_98, rec, src, flag, 1, name0);
        Unk_NgenShaderInfo* vs = new Unk_NgenShaderInfo;
        t->m_00 = vs;
        sub_0b66700(vs, table, &d->m_60, rec, src, flag, 1, name0);
    }

    t->m_38 = d->m_24;
    t->m_39 = d->m_25;
    for (int k = 0; k < 4; ++k)
        t->m_3c[k] = d->m_28[k];
    for (int k = 0; k < 7; ++k)
        t->m_4c[k] = d->m_38[k];
    t->m_68 = d->m_54;
    t->m_69 = d->m_55;
    t->m_6c = d->m_58;
    const int64_t n = d->m_18;
    t->m_10 = (uint32_t)n;
    t->m_18 = d->m_10;
    // UNRESOLVED: the original keeps an empty nested loop over the m_18 entries (i in [1, n),
    // j in [0, i)); probably the remains of a check compiled out of this build.
    for (int64_t i = 1; i < n; ++i)
        for (int64_t j = 0; j < i; ++j) {
        }
    sub_0b2d850(&t->m_20.m_00, t->m_00->m_00, t->m_00->m_08);
    t->m_28 = sub_0b43fc0(&t->m_20);
    t->m_30 = sub_0b43fd0(&t->m_20);
    t->m_70 = d->m_1c ? 2 : 0;
    t->m_74 = true;
    return true;
}

// @func 0x00b68830
// Number of type-1 texture slots of both shaders (the count sub_0b68d80 fills).  Callers
// sub_0afda60, FindTextureFromMaterial.
int32_t sub_0b68830(const Unk_NgenTechnique* t)
{
    int32_t n = 0;
    for (uint64_t i = 0; i < t->m_00->m_18; ++i)
        n += t->m_00->m_70[i].m_type == 1;
    for (uint64_t i = 0; i < t->m_08->m_18; ++i)
        n += t->m_08->m_70[i].m_type == 1;
    return n;
}

// @func 0x00b68d80
// Collects the texture objects of the type-1 texture slots of both shaders.  Callers
// sub_0afda60, sub_0b0f0e0.
void sub_0b68d80(const Unk_NgenTechnique* t, void** out)
{
    int32_t n = 0;
    for (uint64_t i = 0; i < t->m_00->m_18; ++i)
        if (t->m_00->m_70[i].m_type == 1) {
            out[n] = t->m_00->m_70[i].m_08;
            n++;
        }
    for (uint64_t i = 0; i < t->m_08->m_18; ++i)
        if (t->m_08->m_70[i].m_type == 1) {
            out[n] = t->m_08->m_70[i].m_08;
            n++;
        }
}

// @func 0x00b68e20 sym=_ZN15Unk_NgenMatInstC2Ev
Unk_NgenMatInst::Unk_NgenMatInst()
{
    m_10 = 0;
}

// Inline technique constructor [V 0xb68ed9]: clears the signature, the render state words
// +0x38..+0x67 and both blob buffers.  INFERRED grouping.
static inline void InitTechnique(Unk_NgenTechnique* t)
{
    t->m_20.m_00 = NULL;
    memset(&t->m_38, 0, 0x30);
    memset(&t->m_78, 0, 0x20);
}

// @func 0x00b68e30
// One technique per technique description of the effect; techniques that fail to load are
// deleted and left NULL.  Caller sub_0b68fb0.
void SetupTechniques(Unk_NgenMatInst* p, const Unk_NgenStringTable* table, bool flag, Unk_NgenEffect* effect,
                     Unk_GeoMatSrc* rec, Unk_GeoMatSource* src, void* a6, const char* dir)
{
    (void)a6;   // UNRESOLVED: seventh argument never read; the only caller leaves it unset.
    p->m_08 = table;
    const uint32_t n = effect->m_08;
    if (!n) {
        p->m_10 = 0;
        return;
    }
    p->m_10 = n;
    p->m_18 = new Unk_NgenTechnique*[n];
    for (uint32_t i = 0; i < p->m_10; ++i) {
        Unk_NgenTechniqueDesc* d = &effect->m_00[i];
        const char* name2 = StrTableGet(table, d->m_02);
        const char* name0 = StrTableGet(table, d->m_00);
        if (!name2 || !name0) {
            p->m_18[i] = NULL;
            continue;
        }
        Unk_NgenTechnique* t = new Unk_NgenTechnique;
        InitTechnique(t);
        p->m_18[i] = t;
        RECON_ASSERT(p->m_18[i], "m_ppInfo[iTechnique]", s_file, "SetupTechniques", 0x470);
        if (!sub_0b682f0(p->m_18[i], table, flag, d, rec, src, dir)) {
            delete p->m_18[i];
            p->m_18[i] = NULL;
        }
    }
}

// @func 0x00b68fb0
// Loads the techniques of a material instance from the effect named by the source record.
// The record's hex string (+0x18) is parsed into the effect key, passed in rdx to the lookup
// (0xb69107; rdx is not touched after the loop at 0xb690da).  When the effect is
// not in the binary, asserts with the effect.json path ('Load' [N], name not recorded: it is
// already used at 0x797ad0).  Caller CompileMaterialJob.
void sub_0b68fb0(Unk_NgenMatInst* p, bool a, uint8_t flag, Unk_GeoMatSrc* rec, Unk_GeoMatSource* src,
                 Unk_GeoBuildArgs* args)
{
    p->m_00 = rec;
    const char* hex = (const char*)rec->m_18;
    uint64_t value = 0;
    if (hex)
        for (; *hex; ++hex)
            value = (value << 4) | HexToVal(*hex);

    if (args) {
        Unk_NgenEffect* effect = sub_0afeee0(args, rec->m_08, value);
        if (effect) {
            SetupTechniques(p, args->m_28, a, effect, rec, src, NULL, NULL);
            return;
        }
    }
    char dir[0x400];
    char path[0x400];
    const char* root = (const char*)g_1524a70.field_00;
    sub_037d320(dir, "%s/shader12/%s/%s", flag ? root + 0x1598 : root + 0x1998, rec->m_08,
                (const char*)rec->m_18);
    sub_037d320(path, "%s/%s", dir, "effect.json");
    RECON_ASSERTF(false, NULL, s_file, "Load", 0x4a4, "Effect %s not found in binary", path);
}

// @func 0x00b69220
// Releases the techniques of a material instance ('free': also delete them and the array).
// Caller sub_0b54ec0.
void sub_0b69220(Unk_NgenMatInst* p, bool free)
{
    for (uint32_t i = 0; i < p->m_10; ++i) {
        if (!p->m_18[i])
            continue;
        sub_0b687a0(p->m_18[i], free);
        if (free)
            delete p->m_18[i];
        p->m_18[i] = NULL;
    }
    if (free && p->m_18)
        sub_0c81070(p->m_18);
    p->m_18 = NULL;
}

// @func 0x00b69300
void AllocateBuffers(Unk_NgenBindings* b, uint32_t cbStart, uint32_t numCbs, uint32_t samplerStart,
                     uint32_t numSamplers, uint32_t textureStart, uint32_t numTextures)
{
    b->m_00 = cbStart;
    b->m_numConstantBuffers = numCbs;
    b->m_10 = samplerStart;
    b->m_numSamplers = numSamplers;
    b->m_20 = textureStart;
    b->m_numTextures = numTextures;
    void** samplers = NULL;
    if (numSamplers) {
        samplers = new void*[numSamplers];
        memset(samplers, 0, (uint64_t)numSamplers * 8);
    }
    b->m_phSamplers = samplers;
    void** textures = NULL;
    if (numTextures) {
        textures = new void*[numTextures];
        memset(textures, 0, (uint64_t)numTextures * 8);
    }
    b->m_phTextures = textures;
    RECON_ASSERT(numSamplers == 0 || samplers, "m_numSamplers == 0 || m_phSamplers", s_file,
                 "AllocateBuffers", 0x4c7);
    RECON_ASSERT(b->m_numTextures == 0 || b->m_phTextures, "m_numTextures == 0 || m_phTextures", s_file,
                 "AllocateBuffers", 0x4c8);
    for (uint32_t i = 0; i < b->m_numSamplers; ++i)
        b->m_phSamplers[i] = NULL;
    for (uint32_t i = 0; i < b->m_numTextures; ++i)
        b->m_phTextures[i] = NULL;
}

// @func 0x00b69470
// Sets up the bindings of a shader info: slots, texture handles of the type-1 texture slots and
// one sampler state per sampler description (render option +0x378 is added to the LOD bias of
// filter modes 6 and 7).
void sub_0b69470(Unk_NgenBindings* b, void* pDevice, Unk_NgenShaderInfo* info, void* a3)
{
    (void)pDevice;
    (void)a3;
    b->m_28 = info;
    AllocateBuffers(b, info->m_2c, info->m_0c, info->m_34, info->m_14, info->m_38, info->m_18);
    for (uint32_t i = 0; i < info->m_18; ++i) {
        const Unk_NgenTexEntry* e = &info->m_70[i];
        if (e->m_type == 1 && e->m_08)
            b->m_phTextures[i] = e->m_08->m_10;
        else
            b->m_phTextures[i] = NULL;
    }
    for (uint32_t i = 0; i < b->m_numSamplers; ++i) {
        const Unk_NgenSamplerDesc* s = &info->m_68[i];
        if (s->m_04 == -1)
            continue;
        const float bias = (s->m_08 & ~1u) == 6 ? *(const float*)(g_181a770 + 0x378) : 0.0f;
        void** samplers = b->m_phSamplers;
        samplers[i] = RequestSamplerState(g_1a51360, s->m_08, s->m_0c, s->m_10, s->m_14, s->m_18, s->m_1c,
                                          s->m_20, bias + s->m_28, s->m_24, s->m_2c);
    }
}

// @func 0x00b695c0
// Fills 'out' with the GPU buffers of the info's constant buffers (by slot), looked up in the
// per-scope views.
void PrepareConstants(Unk_NgenBindings* b, Unk_GfxContext* pCtx, const Unk_NgenCbView* views, void** out)
{
    (void)pCtx;
    if (!views || !b->m_numConstantBuffers)
        return;
    RECON_ASSERT(b->m_numConstantBuffers <= 0x40, "m_numConstantBuffers <= kMaxNumBuffersForDraw", s_file,
                 "PrepareConstants", 0x505);
    const Unk_CBufferInfo** infos = b->m_28->m_40;
    for (uint32_t i = 0; i < b->m_28->m_0c; ++i)
        out[i] = NULL;
    for (uint32_t i = 0; i < b->m_28->m_3c; ++i) {
        const Unk_CBufferInfo* ci = infos[i];
        if (CbInfoType(ci) != kCBufferTypeConstantBuffer)
            continue;
        const uint32_t slot = b->m_28->m_48[i] - b->m_00;
        out[slot] = LookupCbBuffer(views, ci);
    }
}

// @func 0x00b69730
// Builds the constant-buffer and texture tables of a draw: textures start from the bindings'
// handles, then packed bindings m_78 (type 1, from texA) and m_80 (type 2, from texB) and the
// type-3 runtime textures override slots; missing textures use g_1a39230.
void sub_0b69730(Unk_NgenBindings* b, Unk_GfxContext* pCtx, const Unk_NgenCbView* views, void* const* texA,
                 void* const* texB, Unk_NgenRuntimeTex* const* pRuntime, void** outCbs, void** outTex)
{
    (void)pCtx;
    if (b->m_numTextures) {
        memcpy(outTex, b->m_phTextures, (uint64_t)b->m_numTextures * 8);
        for (uint32_t i = 0; i < b->m_28->m_1c; ++i) {
            const uint32_t e = b->m_28->m_78[i];
            if ((e & 0x18000) != 0x8000)
                continue;
            void* tex = texA ? texA[e & 0xff] : NULL;
            if (!tex)
                tex = g_1a39230;
            outTex[(e >> 8) & 0x7f] = tex;
        }
        for (uint32_t i = 0; i < b->m_28->m_20; ++i) {
            const uint32_t e = b->m_28->m_80[i];
            if ((e & 0x18000) != 0x10000)
                continue;
            void* tex = texB[e & 0xff];
            if (!tex)
                tex = g_1a39230;
            outTex[(e >> 8) & 0x7f] = tex;
        }
        if (pRuntime) {
            for (uint32_t i = 0; i < b->m_28->m_50; ++i) {
                if (CbInfoType(b->m_28->m_58[i]) != 3)
                    continue;
                const uint32_t slot = b->m_28->m_60[i];
                outTex[(int32_t)(slot - b->m_28->m_38)] = (*pRuntime)[(int32_t)(slot - b->m_28->m_30)].m_08;
            }
        }
    }
    if (views && b->m_numConstantBuffers && b->m_28->m_3c) {
        const Unk_CBufferInfo** infos = b->m_28->m_40;
        for (uint32_t i = 0; i < b->m_28->m_3c; ++i) {
            const Unk_CBufferInfo* ci = infos[i];
            if (CbInfoType(ci) != kCBufferTypeConstantBuffer)
                continue;
            const uint32_t slot = b->m_28->m_48[i] - b->m_00;
            outCbs[slot] = LookupCbBuffer(views, ci);
        }
    }
}

// @func 0x00b699d0
void sub_0b699d0(const Unk_NgenBindings* b, Unk_GfxContext* pCtx, void* const* cbs, void* const* textures)
{
    SetPsConstantBuffers(pCtx, b->m_00, b->m_numConstantBuffers, cbs);
    SetPsSamplers(pCtx, b->m_10, b->m_numSamplers, b->m_phSamplers);
    SetPsTextures(pCtx, b->m_20, b->m_numTextures, textures);
}

// @func 0x00b69a40
void sub_0b69a40(const Unk_NgenBindings* b, Unk_GfxContext* pCtx, void* const* cbs, void* const* textures,
                 uint32_t a4)
{
    sub_0b31980(pCtx, cbs, b->m_numConstantBuffers, textures, b->m_numTextures, SamplerSharps(), a4);
}

// @func 0x00b69a80
void sub_0b69a80(const Unk_NgenBindings* b, Unk_GfxContext* pCtx, void* const* cbs)
{
    SetPsConstantBuffers(pCtx, b->m_00, b->m_numConstantBuffers, cbs);
}

// @func 0x00b69aa0
void sub_0b69aa0(const Unk_NgenBindings* b, Unk_GfxContext* pCtx, void* const* cbs, void* const* textures,
                 void* a4, uint32_t a5)
{
    SetVsConstantBuffers(pCtx, b->m_00, b->m_numConstantBuffers, cbs);
    SetVsSamplers(pCtx, b->m_10, b->m_numSamplers, b->m_phSamplers);
    SetVsTextures(pCtx, b->m_20, b->m_numTextures, textures);
    sub_0b2f3b0(pCtx, a4, a5);
}

// @func 0x00b69b20
void sub_0b69b20(const Unk_NgenBindings* b, Unk_GfxContext* pCtx, void* const* cbs, void* const* textures,
                 void* const* a4, uint32_t a5, uint32_t a6)
{
    sub_0b31930(pCtx, cbs, b->m_numConstantBuffers, textures, b->m_numTextures, a4, a5, SamplerSharps(), a6);
}

// @func 0x00b69b70
void sub_0b69b70(const Unk_NgenBindings* b, Unk_GfxContext* pCtx, void* const* cbs)
{
    SetVsConstantBuffers(pCtx, b->m_00, b->m_numConstantBuffers, cbs);
}

// @func 0x00b69b90
// Frees the sampler and texture handle arrays ('free' set) and clears them.
void sub_0b69b90(Unk_NgenBindings* b, bool free)
{
    if (b->m_numSamplers) {
        if (free && b->m_phSamplers)
            sub_0c81070(b->m_phSamplers);
        b->m_phSamplers = NULL;
    }
    if (b->m_numTextures) {
        if (free && b->m_phTextures)
            sub_0c81070(b->m_phTextures);
        b->m_phTextures = NULL;
    }
}

// Inline constructor of a cache half [V 0xb69c27].
static inline void ConstructCacheSide(Unk_NgenShaderCacheSide* s)
{
    __sync_lock_test_and_set(&s->m_lock, (int64_t)0);
    s->m_10 = 0;
    memset(s->m_20, 0, sizeof(s->m_20));
    s->m_table.m_buckets = NULL;
    s->m_table.m_pDeadList = NULL;
    s->m_table.m_numBuckets = 0;
    s->m_table.m_initialized = false;
    s->m_468 = NULL;
}

// Inline initialisation of a cache half [V 0xb69cd9].
static inline void InitCacheSide(Unk_NgenShaderCacheSide* s)
{
    __sync_lock_test_and_set(&s->m_lock, (int64_t)0);
    memset(s->m_20, 0, sizeof(s->m_20));
    s->m_468 = new Unk_NgenShaderCacheEntry[0x2000];
    s->m_table.Init(0x2000, "", 0, "");
}

// @func 0x00b69cd0
void sub_0b69cd0(Unk_NgenShaderCache* cache)
{
    InitCacheSide(&cache->m_sides[0]);
    InitCacheSide(&cache->m_sides[1]);
}

// @func 0x00b69bf0
// Creates the pixel-shader cache g_1a75700 in allocator context 0x36.  Caller sub_0a86a90.
void sub_0b69bf0(void)
{
    Unk_AllocContext ctx = { 0x36 };
    PushAllocator(&ctx, "", 0, "");
    Unk_NgenShaderCache* cache = new Unk_NgenShaderCache;
    ConstructCacheSide(&cache->m_sides[0]);
    ConstructCacheSide(&cache->m_sides[1]);
    g_1a75700 = cache;
    sub_0b69cd0(cache);
    PopAllocator();
}

// @func 0x00b69fb0
// Pixel bindings: sets up the bindings and takes the pixel shader from the cache.
void sub_0b69fb0(Unk_NgenBindings* b, void* pDevice, Unk_NgenShaderInfo* info, void* a3)
{
    sub_0b69470(b, pDevice, info, a3);
    b->m_30 = sub_0b6c4e0(&g_1a75700->m_sides[0], pDevice, info->m_00, info->m_08, info->m_88, a3);
    b->m_38 = sub_0b2af90(b->m_30);
    if (b->m_38)
        b->m_3c = sub_0b2b000(b->m_30);
}

// @func 0x00b6a020
// Pixel bindings: releases the arrays and returns the pixel shader to the cache.
void sub_0b6a020(Unk_NgenBindings* b, bool free)
{
    sub_0b69b90(b, free);
    sub_0b6c9c0(&g_1a75700->m_sides[0], b->m_30);
    b->m_30 = NULL;
}

// @func 0x00b6a090
// Pixel bindings: builds the tables and sets constant buffers, samplers, textures ('textures'
// replaces the built texture table when given) and the pixel shader.  Caller sub_0b6ad50.
void sub_0b6a090(Unk_NgenBindings* b, Unk_GfxContext* pCtx, const Unk_NgenCbView* views, void* const* texA,
                 void* const* texB, Unk_NgenRuntimeTex* const* pRuntime, void* a6, void** textures)
{
    (void)a6;   // UNRESOLVED: seventh argument not read.
    void* cbs[64] = {};
    void* tex[64] = {};
    if ((views && b->m_numConstantBuffers) || b->m_numTextures)
        sub_0b69730(b, pCtx, views, texA, texB, pRuntime, cbs, tex);
    void* const* t = textures ? textures : tex;
    if (b->m_38) {
        sub_0b31980(pCtx, cbs, b->m_numConstantBuffers, t, b->m_numTextures, SamplerSharps(), b->m_3c);
    } else {
        SetPsConstantBuffers(pCtx, b->m_00, b->m_numConstantBuffers, cbs);
        SetPsSamplers(pCtx, b->m_10, b->m_numSamplers, b->m_phSamplers);
        SetPsTextures(pCtx, b->m_20, b->m_numTextures, t);
    }
    sub_0b4c580(pCtx, b->m_30);
}

// @func 0x00b6a2a0
// Pixel constant buffers only.
void sub_0b6a2a0(Unk_NgenBindings* b, Unk_GfxContext* pCtx, const Unk_NgenCbView* views)
{
    void* cbs[64] = {};
    PrepareConstants(b, pCtx, views, cbs);
    SetPsConstantBuffers(pCtx, b->m_00, b->m_numConstantBuffers, cbs);
}

// @func 0x00b6a370
// Vertex bindings: sets up the bindings and takes the vertex shader from cache side 1.
void sub_0b6a370(Unk_NgenBindings* b, void* pDevice, Unk_NgenShaderInfo* info, void* a3)
{
    sub_0b69470(b, pDevice, info, a3);
    b->m_30 = sub_0b6cc30(&g_1a75700->m_sides[1], pDevice, info->m_00, info->m_08, info->m_88, a3);
    b->m_38 = sub_0b2aa90(b->m_30);
    if (b->m_38)
        b->m_3c = sub_0b2ab00(b->m_30);
}

// @func 0x00b6a3e0
// Vertex bindings: releases the arrays and returns the vertex shader to cache side 1.
void sub_0b6a3e0(Unk_NgenBindings* b, bool free)
{
    sub_0b69b90(b, free);
    sub_0b6d110(&g_1a75700->m_sides[1], b->m_30);
    b->m_30 = NULL;
}

// The 16-byte V# (same definition as the file-local one of ndgi-orbis-device.cpp).
struct Unk_NdgiQword2 { uint64_t m_00; uint64_t m_08; };

// Vertex-stream arguments of the vertex 'Apply' 0xb6a460 (passed through to PrepareVertexStreams;
// the two 32-bit words are arguments that function does not read) [V 0xb6a620].  File-local.
struct Unk_NgenVertexStreamArgs
{
    void*           m_layout;    // +0x00 input layout (sub_0b2a750 reads its element count)
    uint32_t        m_08;
    uint8_t         pad_0c[4];
    void* const*    m_ppBuf;     // +0x10
    const uint32_t* m_pStrides;  // +0x18
    uint32_t        m_20;
    uint8_t         pad_24[4];
    const uint32_t* m_pOffsets;  // +0x28
    uint32_t        m_count;     // +0x30
};

// Sets constant buffers, samplers, textures and vertex buffers of a vertex shader, then the
// shader: through sub_0b31930 when the bindings use the fused path (m_38), else separately.
static inline void ApplyVertexBindings(Unk_NgenBindings* b, Unk_GfxContext* pCtx, void* const* cbs,
                                       void* const* tex, Unk_NdgiQword2* vsharps, uint32_t numVsharps)
{
    if (b->m_38) {
        sub_0b31930(pCtx, cbs, b->m_numConstantBuffers, tex, b->m_numTextures, (void* const*)vsharps,
                    numVsharps, SamplerSharps(), b->m_3c);
    } else {
        SetVsConstantBuffers(pCtx, b->m_00, b->m_numConstantBuffers, cbs);
        SetVsSamplers(pCtx, b->m_10, b->m_numSamplers, b->m_phSamplers);
        SetVsTextures(pCtx, b->m_20, b->m_numTextures, tex);
        sub_0b2f3b0(pCtx, vsharps, numVsharps);
    }
    sub_0b4c540(pCtx, b->m_30);
}

// @func 0x00b6a460
// Vertex 'Apply' [N assert function] with vertex streams: the streams are prepared into buffer
// objects (PrepareVertexStreams), each must be valid ('vertexBuffers[i].HasValidData()'), and
// their V#s are bound with the bindings.  Caller sub_0b6af60.
void sub_0b6a460(Unk_NgenBindings* b, Unk_GfxContext* pCtx, const Unk_NgenCbView* views,
                 void* const* texA, void* const* texB, Unk_NgenRuntimeTex* const* pRuntime,
                 void* streams)
{
    const Unk_NgenVertexStreamArgs* s = (const Unk_NgenVertexStreamArgs*)streams;
    void* cbs[64] = {};
    void* tex[64] = {};
    if ((views && b->m_numConstantBuffers) || b->m_numTextures)
        sub_0b69730(b, pCtx, views, texA, texB, pRuntime, cbs, tex);
    Unk_NdgiQword2 vsharps[16];
    uint32_t n = 0;
    if (s != NULL) {
        n = sub_0b2a750((void**)&s->m_layout);
        void* vertexBuffers[16] = {};
        PrepareVertexStreams(vertexBuffers, s->m_layout, (void*)(uintptr_t)s->m_08, s->m_ppBuf,
                             s->m_pStrides, (void*)(uintptr_t)s->m_20, s->m_pOffsets, s->m_count);
        for (uint32_t i = 0; i < n; ++i) {
            RECON_ASSERT(sub_0b438f0(&vertexBuffers[i]), "vertexBuffers[i].HasValidData()", s_file,
                         "Apply", 0x634);
            vsharps[i] = sub_0b43960(&vertexBuffers[i]);
        }
    }
    ApplyVertexBindings(b, pCtx, cbs, tex, vsharps, n);
}

// @func 0x00b6a7b0
// Vertex 'Apply' [N] with V#s: for each attribute of the technique's input signature, the V#
// of its semantic slot, or the shared error stream's when that slot has no base address.
// Caller sub_0b6b000.
void sub_0b6a7b0(Unk_NgenBindings* b, Unk_GfxContext* pCtx, const Unk_NgenCbView* views,
                 void* const* texA, void* const* texB, Unk_NgenRuntimeTex* const* pRuntime,
                 void* vertexBuffers, const Unk_NgenTechnique* pTechInfo)
{
    const Unk_NdgiQword2* pBuffers = (const Unk_NdgiQword2*)vertexBuffers;
    void* cbs[64] = {};
    void* tex[64] = {};
    if ((views && b->m_numConstantBuffers) || b->m_numTextures)
        sub_0b69730(b, pCtx, views, texA, texB, pRuntime, cbs, tex);
    // +0x10 attribute count (signed compares), +0x18 0x10-byte attributes with the semantic index
    // at +4 ('pTechInfo->m_pAttribs[i].m_semanticIndex') [V 0xb6a92d, 0xb6a954].
    Unk_NdgiQword2 vsharps[16];
    for (int64_t i = 0; i < (int32_t)pTechInfo->m_10; ++i) {
        const int32_t* pAttribs = (const int32_t*)pTechInfo->m_18;
        RECON_ASSERT(pAttribs[i * 4 + 1] < 16, "pTechInfo->m_pAttribs[i].m_semanticIndex < 16", s_file,
                     "Apply", 0x65f);
        const Unk_NdgiQword2* pBuffer = &pBuffers[((const int32_t*)pTechInfo->m_18)[i * 4 + 1]];
        if (sub_0b43eb0((const uint32_t*)pBuffer))
            vsharps[i] = *pBuffer;
        else
            vsharps[i] = sub_0b43960((void* const*)&sub_0b56530()->m_vtxBuf);
    }
    ApplyVertexBindings(b, pCtx, cbs, tex, vsharps, (uint32_t)(int32_t)pTechInfo->m_10);
}

// @func 0x00b6aad0
// Vertex constant buffers only.
void sub_0b6aad0(Unk_NgenBindings* b, Unk_GfxContext* pCtx, const Unk_NgenCbView* views)
{
    void* cbs[64] = {};
    PrepareConstants(b, pCtx, views, cbs);
    SetVsConstantBuffers(pCtx, b->m_00, b->m_numConstantBuffers, cbs);
}

// @func 0x00b6aba0
// Clears bindings (+0x00..+0x27 and the shader).  No callers; INFERRED to be the bindings'
// constructor emitted out of line.
void sub_0b6aba0(Unk_NgenBindings* b)
{
    b->m_30 = NULL;
    b->m_00 = 0;
    b->m_numConstantBuffers = 0;
    b->m_phSamplers = NULL;
    b->m_10 = 0;
    b->m_numSamplers = 0;
    b->m_phTextures = NULL;
    b->m_20 = 0;
    b->m_numTextures = 0;
}

// Technique of a pass: Unk_NgenMatParam::m_20 is declared as Unk_NgenMatParamDesc (geo-group
// view); it is the pass's Unk_NgenTechnique [V 0xb6abda].
static inline Unk_NgenTechnique* PassTechnique(const Unk_NgenMatParam* pass)
{
    return (Unk_NgenTechnique*)pass->m_20;
}

// @func 0x00b6abc0
// Sets up a pass for a technique: blend state, pixel bindings (side 0) and vertex bindings
// (side 1).  Returns false without a technique.  Caller sub_0b6b770.
bool sub_0b6abc0(Unk_NgenMatParam* pass, void* pDevice, Unk_NgenTechnique* t, void* vsArg, void* psArg)
{
    pass->m_20 = (const Unk_NgenMatParamDesc*)t;
    if (!t)
        return false;
    pass->m_18 = RequestBlendState(g_1a51360, t->m_38 != 0, t->m_39 != 0, t->m_3c[1], t->m_3c[2], t->m_3c[0],
                                   t->m_4c[0], t->m_4c[1], t->m_3c[3], (int32_t)t->m_4c[6]);
    Unk_NgenBindings* ps = new Unk_NgenBindings;
    pass->m_10 = ps;
    sub_0b69fb0(ps, pDevice, t->m_08, psArg);
    pass->m_04 = *(const uint32_t*)((const uint8_t*)PassTechnique(pass)->m_08 + 0x24);   // info +0x24
    Unk_NgenBindings* vs = new Unk_NgenBindings;
    pass->m_08 = vs;
    sub_0b6a370(vs, pDevice, t->m_00, vsArg);
    pass->m_00 = *(const uint32_t*)((const uint8_t*)PassTechnique(pass)->m_00 + 0x24);
    return true;
}

// @func 0x00b6ad50
// Sets the pass's blend, depth-stencil and rasterizer states (each field of the technique can be
// overridden by 'state', default g_1a75730) and applies the pixel bindings.  Callers
// sub_0b6af60, sub_0b6b000, sub_0c14e40.
bool sub_0b6ad50(Unk_NgenMatParam* pass, Unk_GfxContext* pCtx, const Unk_NgenCbView* views, void* const* texA,
                 void* const* texB, Unk_NgenRuntimeTex* const* pRuntime, const Unk_NgenDrawState* state,
                 void* a7, void** textures, const void* p4, uint8_t mask, void* blend)
{
    (void)a7;   // UNRESOLVED: eighth argument not read.
    const Unk_NgenDrawState* s = state ? state : &g_1a75730;
    Unk_NgenTechnique* t = PassTechnique(pass);
    sub_0b4b840(pCtx, blend ? blend : pass->m_18, (const float*)&t->m_4c[2], p4, mask);

    const bool a = s->m_34 ? s->m_35 : t->m_68;
    const bool b = s->m_36 ? s->m_37 : t->m_69;
    const uint32_t c = s->m_2c ? s->m_30 : t->m_6c;
    void* dss = RequestDepthStencilState(g_1a51360, a, b, c, s->m_00 != 0, s->m_01, s->m_02,
                                         s->m_04[0], s->m_04[1], s->m_04[2], s->m_04[3], s->m_04[4], s->m_04[5],
                                         s->m_04[6], s->m_04[7]);
    sub_0b4b920(pCtx, dss, s->m_03);

    const uint32_t fill = s->m_27 ? s->m_28 : t->m_70;
    void* rs = RequestRasterizerState(g_1a51360, s->m_24 != 0, fill, s->m_26 != 0, s->m_25 != 0, false, true, true);
    sub_0b4b980(pCtx, rs);

    if (pass->m_10)
        sub_0b6a090(pass->m_10, pCtx, views, texA, texB, pRuntime ? pRuntime + 2 : NULL, NULL, textures);
    return true;
}

// @func 0x00b6af60
// Applies a pass with the vertex 'Apply' 0xb6a460 (6 callers, e.g. RenderGrenadeArc,
// DrawParticleBatch).
bool sub_0b6af60(Unk_NgenMatParam* pass, Unk_GfxContext* pCtx, const Unk_NgenCbView* views, void* const* texA,
                 void* const* texB, Unk_NgenRuntimeTex* const* pRuntime, const Unk_NgenDrawState* state,
                 void* streams, void* a8, void** textures, const void* p4, void* blend)
{
    (void)a8;   // UNRESOLVED: ninth argument not read.
    sub_0b6ad50(pass, pCtx, views, texA, texB, pRuntime, state, NULL, textures, p4, 0xff, blend);
    if (pass->m_08)
        sub_0b6a460(pass->m_08, pCtx, views, texA, texB, pRuntime, streams);
    return true;
}

// @func 0x00b6b000
// Applies a pass with the vertex 'Apply' 0xb6a7b0 (caller sub_0b752a0).
bool sub_0b6b000(Unk_NgenMatParam* pass, Unk_GfxContext* pCtx, const Unk_NgenCbView* views, void* const* texA,
                 void* const* texB, Unk_NgenRuntimeTex* const* pRuntime, const Unk_NgenDrawState* state,
                 void* vertexBuffers, void* a8, void** textures, const void* p4, uint8_t mask)
{
    (void)a8;   // UNRESOLVED: ninth argument not read.
    sub_0b6ad50(pass, pCtx, views, texA, texB, pRuntime, state, NULL, textures, p4, mask, NULL);
    if (pass->m_08)
        sub_0b6a7b0(pass->m_08, pCtx, views, texA, texB, pRuntime, vertexBuffers, PassTechnique(pass));
    return true;
}

// @func 0x00b6b0a0
// Sets the constant buffers of both shaders of a pass.  No callers.
bool sub_0b6b0a0(Unk_NgenMatParam* pass, Unk_GfxContext* pCtx, const Unk_NgenCbView* views)
{
    if (Unk_NgenBindings* vs = pass->m_08) {
        void* cbs[64] = {};
        PrepareConstants(vs, pCtx, views, cbs);
        SetVsConstantBuffers(pCtx, vs->m_00, vs->m_numConstantBuffers, cbs);
    }
    if (Unk_NgenBindings* ps = pass->m_10) {
        void* cbs[64] = {};
        PrepareConstants(ps, pCtx, views, cbs);
        SetPsConstantBuffers(pCtx, ps->m_00, ps->m_numConstantBuffers, cbs);
    }
    return true;
}

// @func 0x00b6b250
// Registers the constant buffers of one scope for both shaders of a pass (the shader's
// +0x18 / +0x0d value is RegisterCBufferInfo's fifth argument).  The inlined assert names it
// 'RegisterConstantBuffers' [N]; not recorded (the info-level 0xb68090 has the same string).
void sub_0b6b250(Unk_NgenMatParam* pass, void* pDevice, Unk_CBufferPool* pPool, uint32_t scope, uint32_t a)
{
    if (pass->m_08)
        sub_0b68090(pass->m_08->m_28, pDevice, pPool, scope, a, sub_0b2aa80(pass->m_08->m_30));
    if (pass->m_10)
        sub_0b68090(pass->m_10->m_28, pDevice, pPool, scope, a, sub_0b2af80(pass->m_10->m_30));
}

// @func 0x00b6b3c0
void UnregisterConstantBuffers(Unk_NgenMatParam* pass, Unk_CBufferPool* pPool, uint32_t scope)
{
    if (pass->m_08)
        sub_0b68140(pass->m_08->m_28, pPool, scope);
    if (pass->m_10)
        sub_0b68140(pass->m_10->m_28, pPool, scope);
}

// @func 0x00b6b500
// Adds the constant-buffer infos of both shaders of a pass to the per-scope reference lists.
void sub_0b6b500(Unk_NgenMatParam* pass, Unk_CBufferRefList* lists)
{
    if (pass->m_08)
        sub_0b681e0(pass->m_08->m_28, lists);
    if (pass->m_10)
        sub_0b681e0(pass->m_10->m_28, lists);
}

// @func 0x00b6b600
// Releases a pass's bindings ('free': also deletes them).  Caller sub_0b6bdf0.
void sub_0b6b600(Unk_NgenMatParam* pass, bool free)
{
    if (pass->m_08) {
        sub_0b6a3e0(pass->m_08, free);
        if (free)
            delete pass->m_08;
        pass->m_08 = NULL;
    }
    if (pass->m_10) {
        sub_0b6a020(pass->m_10, free);
        if (free)
            delete pass->m_10;
        pass->m_10 = NULL;
    }
}

// @func 0x00b6b730 sym=_ZN16Unk_NgenMaterialC2Ev
Unk_NgenMaterial::Unk_NgenMaterial()
{
    m_64 = 0;
    m_00 = 0;
    m_60 = false;
    m_61 = 0;
    m_68 = 0;
    m_08 = NULL;
    m_10 = NULL;
}

uint32_t NameToNameId(void* pUnused, const char* rawName);   // 0xb6bd30, below (inlined here)

// Unk_GeoMatSrc fields inside its padding, read by sub_0b6b770 [V 0xb6b7c2, 0xb6b876, 0xb6bcab,
// 0xb6bcce, 0xb6bcd7].  File-local accessors.
static inline const char* GeoMatSrcName(const Unk_GeoMatSrc* r)          // +0x00 'rawName'
{
    return *(const char* const*)r;
}
static inline const char* const* GeoMatSrcDefines(const Unk_GeoMatSrc* r)   // +0x10
{
    return *(const char* const* const*)((const uint8_t*)r + 0x10);
}
static inline int32_t GeoMatSrcNumDefines(const Unk_GeoMatSrc* r)        // +0x30
{
    return *(const int32_t*)((const uint8_t*)r + 0x30);
}
static inline int32_t GeoMatSrc3c(const Unk_GeoMatSrc* r)                // +0x3c
{
    return *(const int32_t*)((const uint8_t*)r + 0x3c);
}
static inline uint32_t GeoMatSrc40(const Unk_GeoMatSrc* r)               // +0x40
{
    return *(const uint32_t*)((const uint8_t*)r + 0x40);
}

// The pass as allocated by sub_0b6b770: 0x38 bytes, +0x28 the owning material [V 0xb6bb30,
// 0xb6bb8a].  The shared Unk_NgenMatParam declares the first 0x28 bytes.  File-local.
struct Unk_NgenMatPass
{
    Unk_NgenMatParam  m_param;
    Unk_NgenMaterial* m_28;
    uint64_t          m_30;
};

// @func 0x00b6b770
// Builds a material from a compiled instance: name id (NameToNameId inlined), one pass per
// technique (sub_0b6abc0 with the preprocessed vertex/pixel blob paths when the effect is in the
// binary), the scope-2 constant-buffer pool, and m_61 = some define starts with "ND_WATER".
// Caller CompileMaterialJob.
void sub_0b6b770(Unk_NgenMaterial* m, void* pDevice, int32_t a, Unk_NgenMatInst* inst, uint8_t flag,
                 Unk_GeoBuildArgs* args, Unk_GeoMatSrc* rec)
{
    m->m_10 = (Unk_NgenMatParamSet**)inst;   // the instance (its first word is the source record)
    m->m_00 = inst->m_10;
    m->m_64 = NameToNameId(NULL, inst && inst->m_00 ? GeoMatSrcName(inst->m_00) : NULL);
    m->m_68 = GeoMatSrc40(rec);

    char dir[0x400];
    const char* root = (const char*)g_1524a70.field_00;
    sub_037d320(dir, "%s/shader12/%s/%s", flag ? root + 0x1598 : root + 0x1998, rec->m_08,
                (const char*)rec->m_18);
    uint64_t key = 0;
    if (const char* hex = (const char*)rec->m_18)
        for (; *hex; ++hex)
            key = (key << 4) | HexToVal(*hex);
    Unk_NgenEffect* effect = NULL;
    if (args)
        effect = sub_0afeee0(args, rec->m_08, key);

    if (m->m_00 == 0) {
        m->m_08 = NULL;
    } else {
        m->m_08 = new Unk_NgenMatParam*[m->m_00];
        for (uint32_t i = 0; i < m->m_00; ++i) {
            m->m_08[i] = NULL;
            Unk_NgenTechnique* t = inst->m_18[i];
            if (t == NULL)
                continue;
            // The two path buffers are block-scoped and the pointers outlive them: the image
            // places the vertex path in the same stack slot as 'pass' below, which is cleared
            // before sub_0b6abc0 reads the path [V 0xb6ba9b, 0xb6bb12].  Original bug, kept.
            const char* vsPath = NULL;
            const char* psPath = NULL;
            if (effect) {
                const Unk_NgenTechniqueDesc* d = &effect->m_00[i];
                const char* name2 = StrTableGet(args->m_28, d->m_02);
                const char* name0 = StrTableGet(args->m_28, d->m_00);
                if (name2 && name0) {
                    char vs[0x400];
                    char ps[0x400];
                    sub_037d320(vs, "%s/.preproc%s.%s.vertex.blob", dir, name2, name0);
                    sub_037d320(ps, "%s/.preproc%s.%s.pixel.blob", dir, name2, name0);
                    vsPath = vs;
                    psPath = ps;
                }
            }
            Unk_NgenMatPass pass = {};
            if (sub_0b6abc0(&pass.m_param, pDevice, t, (void*)vsPath, (void*)psPath)) {
                m->m_08[i] = (Unk_NgenMatParam*)new Unk_NgenMatPass();
                *(Unk_NgenMatPass*)m->m_08[i] = pass;
                ((Unk_NgenMatPass*)m->m_08[i])->m_28 = m;
            }
        }
        const int32_t n = GeoMatSrc3c(inst->m_00);
        sub_0b62040(&m->m_20, 2, n > 9 ? n : 10);
    }

    // UNRESOLVED: the low byte of 'a' is stored as is (a bool in the original); the shared
    // declaration keeps int32_t.
    *(uint8_t*)&m->m_60 = (uint8_t)a;
    m->m_61 = 0;
    const int32_t numDefines = GeoMatSrcNumDefines(rec);
    for (int64_t i = 0; i < numDefines; ++i)
        if (strncmp(GeoMatSrcDefines(rec)[i], "ND_WATER", 8) == 0)
            m->m_61 = 1;
}

// @func 0x00b6bd30
// String id of the first ','-separated token of a name (delimiter string ",", 0x117eb3a), 0 for
// NULL or "".  The first argument is not read (UNRESOLVED: probably 'this').  No direct callers.
uint32_t NameToNameId(void* pUnused, const char* rawName)
{
    (void)pUnused;
    if (rawName == NULL || *rawName == 0)
        return 0;
    RECON_ASSERT(strlen(rawName) < 256, "strlen(rawName) < 256", s_file, "NameToNameId", 0x809);
    char name[256];
    strcpy(name, rawName);
    return StringToStringId(strtok(name, ","), true);
}

// @func 0x00b6bdd0
void* sub_0b6bdd0(const Unk_NgenMaterial* m)
{
    if (m->m_10 && *m->m_10)
        return (*m->m_10)->m_00;
    return NULL;
}

// @func 0x00b6bdf0
// Releases the passes of a material (deleted, with the array, when it owns them).
void sub_0b6bdf0(Unk_NgenMaterial* m)
{
    if (!m->m_08)
        return;
    for (uint32_t i = 0; i < m->m_00; ++i) {
        if (!m->m_08[i])
            continue;
        sub_0b6b600(m->m_08[i], m->m_60);
        if (m->m_60)
            delete m->m_08[i];
        m->m_08[i] = NULL;
    }
    if (m->m_60 && m->m_08)
        sub_0c81070(m->m_08);
    m->m_08 = NULL;
}

// @func 0x00b6be80
void* sub_0b6be80(const Unk_NgenMaterial* m)
{
    if (m->m_10 && *m->m_10)
        return (*m->m_10)->m_18;
    return NULL;
}

// @func 0x00b6bea0
// Rebuilds the material's constant buffers from its parameter set (9 callers).
void sub_0b6bea0(void* pMaterial, void* pCtx, bool onlyDirty)
{
    Unk_NgenMaterial* m = (Unk_NgenMaterial*)pMaterial;
    const Unk_NgenMatParamSet* set = *m->m_10;
    sub_0b62760(&m->m_20, (Unk_GfxContext*)pCtx, set->m_20, set->m_34, onlyDirty);
}

// @func 0x00b6bec0
// Registers the material-scope (2) constant buffers of every pass in the material's own pool.
void sub_0b6bec0(void* p, void* a, uint32_t b)
{
    Unk_NgenMaterial* m = (Unk_NgenMaterial*)p;
    if (!m->m_08)
        return;
    for (uint32_t i = 0; i < m->m_00; ++i)
        if (m->m_08[i])
            sub_0b6b250(m->m_08[i], a, &m->m_20, 2, b);
}

// @func 0x00b6bf30
void sub_0b6bf30(void* p, void* a, void* b, uint32_t c, uint32_t d)
{
    Unk_NgenMaterial* m = (Unk_NgenMaterial*)p;
    if (!m->m_08)
        return;
    for (uint32_t i = 0; i < m->m_00; ++i)
        if (m->m_08[i])
            sub_0b6b250(m->m_08[i], a, (Unk_CBufferPool*)b, c, d);
}

// @func 0x00b6bfb0
void sub_0b6bfb0(Unk_NgenMaterial* m)
{
    if (!m->m_08)
        return;
    for (uint32_t i = 0; i < m->m_00; ++i)
        if (m->m_08[i])
            UnregisterConstantBuffers(m->m_08[i], &m->m_20, 2);
}

// @func 0x00b6c010
void sub_0b6c010(void* p, void* a, uint32_t b)
{
    Unk_NgenMaterial* m = (Unk_NgenMaterial*)p;
    if (!m->m_08)
        return;
    for (uint32_t i = 0; i < m->m_00; ++i)
        if (m->m_08[i])
            UnregisterConstantBuffers(m->m_08[i], (Unk_CBufferPool*)a, b);
}

// @func 0x00b6c070
// Unk_NgenCbSet (geo-group view) is the 0x18-byte Unk_CBufferRefList.
void sub_0b6c070(Unk_NgenMaterial* m, Unk_NgenCbSet* cb)
{
    if (!m->m_08)
        return;
    for (uint32_t i = 0; i < m->m_00; ++i)
        if (m->m_08[i])
            sub_0b6b500(m->m_08[i], (Unk_CBufferRefList*)cb);
}

// @func 0x00b6c0d0
// Returns true.  No callers; arguments unknown (UNRESOLVED).
bool sub_0b6c0d0(void)
{
    return true;
}

// ---------------------------------------------------------------------------
// The shader pool inlined from '.\ndlib/render/ngen/shader-pool.h' (render-28).
// Both cache sides run the same template; the pool is instantiated once for pixel shaders
// (side 0: 0xb6c4e0 get, 0xb6c9c0 release, 0xb6c840 Insert) and once for vertex shaders
// (side 1: 0xb6cc30, 0xb6d110, 0xb6cf90).  The two out-of-line Unk_HashTable::Insert copies are
// reproduced by viewing each side's table with its own (layout-identical) entry type.
// ---------------------------------------------------------------------------
static const char s_shaderPoolFile[] = ".\\ndlib/render/ngen/shader-pool.h";
static const uint64_t kMaxShaders = 0x2000;   // [N 'kMaxShaders'] value [V 0xb6c750]

struct Unk_NgenPsCacheEntry : Unk_NgenShaderCacheEntry {};   // INFERRED distinct instantiation types
struct Unk_NgenVsCacheEntry : Unk_NgenShaderCacheEntry {};

template <bool kVertex> struct Unk_ShaderPoolTraits;
template <> struct Unk_ShaderPoolTraits<false>
{
    typedef Unk_NgenPsCacheEntry Entry;
    static bool Create(void** ppShader, void* pDevice, const Unk_AllocContext* pCtx,
                       const void* binary, uint32_t size, void* name)
    {
        return patchShaderEnableInterpolationAtSample(ppShader, (Unk_GfxDevice*)pDevice, pCtx, binary,
                                                      size, (const char*)name, true);
    }
    static void Bind(void** ppShader, void* p) { sub_0b2dc70(ppShader, p); }
    static void Release(void** ppShader) { sub_0b2aee0(ppShader); }
};
template <> struct Unk_ShaderPoolTraits<true>
{
    typedef Unk_NgenVsCacheEntry Entry;
    // UNRESOLVED: the image also stores a seventh argument 1 on the stack; the shared declaration
    // of sub_0b2a760 has six parameters and its body reads none beyond them.
    static bool Create(void** ppShader, void* pDevice, const Unk_AllocContext* pCtx,
                       const void* binary, uint32_t size, void* name)
    {
        return sub_0b2a760(ppShader, (Unk_GfxDevice*)pDevice, pCtx, binary, size, (const char*)name);
    }
    static void Bind(void** ppShader, void* p) { sub_0b2dc50(ppShader, p); }
    static void Release(void** ppShader) { sub_0b2a9b0(ppShader); }
};

template <bool kVertex>
static inline Unk_HashTable<uint32_t, typename Unk_ShaderPoolTraits<kVertex>::Entry*>&
ShaderPoolLookup(Unk_NgenShaderCacheSide* side)
{
    return *(Unk_HashTable<uint32_t, typename Unk_ShaderPoolTraits<kVertex>::Entry*>*)&side->m_table;
}

// 'CreateShader' [N assert function]: the cached shader for a binary (keyed by its FNV-1 hash),
// created on a miss outside the lock; a shader created twice by racing threads is released.
// Returns &entry->m_08, or NULL when creation fails.
template <bool kVertex>
static inline void** Unk_ShaderPoolGet(Unk_NgenShaderCacheSide* side, void* pDevice,
                                       const void* binary, uint32_t size, void* a4, void* a5)
{
    typedef Unk_ShaderPoolTraits<kVertex> Traits;
    typedef typename Traits::Entry Entry;
    typedef Unk_HashTable<uint32_t, Entry*> Table;
    Table& lookup = ShaderPoolLookup<kVertex>(side);

    Unk_SpinLockAcquire(&side->m_lock);
    const uint32_t key = sub_0c68580(binary, size, 0);
    typename Table::Iter it = lookup.Find(key);
    if (it.node != lookup.EndNode()) {
        it.node->value->m_04++;
        Unk_SpinLockRelease(&side->m_lock);
        return &it.node->value->m_08;
    }
    Unk_SpinLockRelease(&side->m_lock);

    PatchGradientAdjust((void*)binary);
    void* shader = NULL;
    Unk_AllocContext ctx;
    ctx.field_00 = 0x10;
    const bool ok = Traits::Create(&shader, pDevice, &ctx, binary, size, a5);
    Traits::Bind(&shader, a4);
    if (!ok)
        return NULL;

    Unk_SpinLockAcquire(&side->m_lock);
    it = lookup.Find(key);
    if (it.node != lookup.EndNode()) {
        Traits::Release(&shader);
        it.node->value->m_04++;
        Unk_SpinLockRelease(&side->m_lock);
        return &it.node->value->m_08;
    }
    uint64_t clearIndex = ~0ull;
    for (uint64_t w = 0; w < kMaxShaders / 64; ++w) {
        const uint64_t bits = side->m_20[w];
        const uint64_t lowestFree = ~bits & (bits + 1);
        if (lowestFree != 0) {
            clearIndex = (w << 6 | 0x3f) - (uint64_t)__builtin_clzll(lowestFree);
            break;
        }
    }
    RECON_ASSERTF(clearIndex < kMaxShaders, "clearIndex < kMaxShaders", s_shaderPoolFile,
                  "CreateShader", 0x5d, "Run out of shader pool storage");
    side->m_20[clearIndex >> 6] |= 1ull << (clearIndex & 63);
    side->m_468[clearIndex].m_00 = key;
    side->m_468[clearIndex].m_04 = 1;
    side->m_468[clearIndex].m_08 = shader;
    Entry* pEntry = (Entry*)&side->m_468[clearIndex];
    lookup.Insert(key, pEntry, 1);
    Unk_SpinLockRelease(&side->m_lock);
    return &side->m_468[clearIndex].m_08;
}

// 'ReleaseShader' [N assert function]: drops one reference; at zero the key is erased, the
// shader released and the slot freed.  A count already at zero is left alone.
template <bool kVertex>
static inline void Unk_ShaderPoolRelease(Unk_NgenShaderCacheSide* side, void** pShader)
{
    typedef Unk_ShaderPoolTraits<kVertex> Traits;
    typedef typename Traits::Entry Entry;
    typedef Unk_HashTable<uint32_t, Entry*> Table;
    Table& lookup = ShaderPoolLookup<kVertex>(side);

    RECON_ASSERT(pShader, "pShader", s_shaderPoolFile, "ReleaseShader", 0x96);
    const uint64_t byteOffset = (uint64_t)((char*)pShader - (char*)side->m_468);
    RECON_ASSERT(byteOffset < kMaxShaders * sizeof(Unk_NgenShaderCacheEntry),
                 "byteOffset >= 0 && byteOffset < kMaxShaders * sizeof(Data)", s_shaderPoolFile,
                 "ReleaseShader", 0x98);
    Unk_SpinLockAcquire(&side->m_lock);
    const int32_t index = (int32_t)(byteOffset >> 4);
    typename Table::Iter it = lookup.Find(side->m_468[index].m_00);
    RECON_ASSERT(it.node != lookup.EndNode(), "it != m_lookup.End()", s_shaderPoolFile,
                 "ReleaseShader", 0x9e);
    RECON_ASSERT(&it.node->value->m_08 == pShader, "&it->m_data->m_shader == pShader",
                 s_shaderPoolFile, "ReleaseShader", 0x9f);
    Entry* pEntry = it.node->value;
    if (pEntry->m_04 != 0 && --pEntry->m_04 == 0) {
        lookup.Erase(it);
        Traits::Release(&it.node->value->m_08);
        side->m_20[(uint64_t)(int64_t)index >> 6] &= ~(1ull << (index & 63));
    }
    Unk_SpinLockRelease(&side->m_lock);
}

// Case-sensitive equality in the form of StrEqualNoCase, inlined in sub_0b6c0e0 [V 0xb6c206].
static inline bool StrEqualCase(const char* a, const char* b)
{
    for (;; ++a, ++b) {
        const bool end = *a == 0 || *b == 0;
        if (end || *a != *b)
            return end && *a == *b;
    }
}

// @func 0x00b6c0e0
// Fills the 32 pass slots of a sub-mesh from a material: each parameter's two names (string-table
// indices m_98->m_00 / m_02) are looked up in g_14f1a10 (pass name against m_10, technique name
// against m_08 when 'instanced', else m_00); the first parameter found for a slot wins.  Callers
// sub_0b6fe30, sub_0b75980, sub_0b82830.
void sub_0b6c0e0(Unk_NgenMatParam** pPasses, uint32_t a, Unk_NgenMaterial* pMat, void* p)
{
    // UNRESOLVED: only the low byte of 'a' is tested (test al) [V 0xb6c1c8]; the shared
    // declaration keeps uint32_t.
    const bool instanced = (uint8_t)a != 0;
    const Unk_NgenStringTable* table = (const Unk_NgenStringTable*)p;
    memset(pPasses, 0, 32 * sizeof(Unk_NgenMatParam*));
    const uint32_t count = pMat->m_00;
    for (uint32_t i = 0; i != count; ++i) {
        if (pMat->m_08 == NULL)
            continue;
        Unk_NgenMatParam* param = pMat->m_08[(int32_t)i];
        if (param == NULL)
            continue;
        const Unk_NgenStrPair pair = *param->m_20->m_98;
        const char* passName = StrTableGet(table, pair.m_00);
        const char* techName = StrTableGet(table, pair.m_02);
        for (uint64_t j = 0; j < 0x22; ++j) {
            const Unk_NgenPassSlotEntry* e = &g_14f1a10[j];
            if (StrEqualCase(passName, e->m_10) && StrEqualCase(techName, instanced ? e->m_08 : e->m_00)) {
                if (pPasses[e->m_slot] == NULL)
                    pPasses[e->m_slot] = param;
                break;
            }
        }
    }
}

// @func 0x00b6c4e0
// Pixel shader of a binary from cache side 0 (shader-pool get).  Callers sub_0b69fb0, sub_0b6abc0.
void** sub_0b6c4e0(Unk_NgenShaderCacheSide* cache, void* pDevice, const void* binary, uint32_t size,
                   void* a4, void* a5)
{
    return Unk_ShaderPoolGet<false>(cache, pDevice, binary, size, a4, a5);
}

// @func 0x00b6c840 sym=_ZN13Unk_HashTableIjP20Unk_NgenPsCacheEntryE6InsertEjRKS1_i
// Unk_HashTable::Insert (unk/hashtable.h) for the pixel side; emitted out of line here.

// @func 0x00b6c9c0
// Returns a pixel shader to cache side 0 (shader-pool release).  Callers sub_0b6a020, sub_0b6b0a0.
void sub_0b6c9c0(Unk_NgenShaderCacheSide* cache, void** shader)
{
    Unk_ShaderPoolRelease<false>(cache, shader);
}

// @func 0x00b6cc30
// Vertex shader of a binary from cache side 1 (shader-pool get).
void** sub_0b6cc30(Unk_NgenShaderCacheSide* cache, void* pDevice, const void* binary, uint32_t size,
                   void* a4, void* a5)
{
    return Unk_ShaderPoolGet<true>(cache, pDevice, binary, size, a4, a5);
}

// @func 0x00b6cf90 sym=_ZN13Unk_HashTableIjP20Unk_NgenVsCacheEntryE6InsertEjRKS1_i
// Unk_HashTable::Insert (unk/hashtable.h) for the vertex side; emitted out of line here.

// @func 0x00b6d110
// Returns a vertex shader to cache side 1 (shader-pool release).
void sub_0b6d110(Unk_NgenShaderCacheSide* cache, void** shader)
{
    Unk_ShaderPoolRelease<true>(cache, shader);
}

// Counters and the default draw state owned by this TU (constructed by its static initialiser).
Unk_CBufferCounter g_1a756f0;   // 'Prep4Draw'
Unk_CBufferCounter g_1a75710;   // 'Shader'
Unk_CBufferCounter g_1a75720;   // 'State'
Unk_NgenDrawState  g_1a75730;

// The g_1a75730 part of the static initialiser (Unk_NgenDrawState has no constructor in the
// shared header; INFERRED file-local initialiser object).  The 32-byte constant at 0x117e700 is
// the words 1, 1, 1, 7, 1, 1, 1, 7.
struct Unk_NgenDrawStateInit
{
    Unk_NgenDrawStateInit()
    {
        g_1a75730.m_00 = 0;
        *(uint8_t*)&g_1a75730.m_01 = 0xff;
        *(uint8_t*)&g_1a75730.m_02 = 0xff;
        g_1a75730.m_03 = 0xff;
        g_1a75730.m_04[0] = 1;
        g_1a75730.m_04[1] = 1;
        g_1a75730.m_04[2] = 1;
        g_1a75730.m_04[3] = 7;
        g_1a75730.m_04[4] = 1;
        g_1a75730.m_04[5] = 1;
        g_1a75730.m_04[6] = 1;
        g_1a75730.m_04[7] = 7;
        g_1a75730.m_24 = 1;
        g_1a75730.m_25 = 1;
        g_1a75730.m_26 = 1;
        g_1a75730.m_27 = 0;
        g_1a75730.m_2c = false;
        g_1a75730.m_34 = 0;
        g_1a75730.m_36 = 0;
    }
};
static Unk_NgenDrawStateInit s_drawStateInit;

// @func 0x00b6d380 sym=_GLOBAL__sub_I_material.cpp
// Static initialiser: the counters g_1a756f0 / g_1a75710 / g_1a75720 and g_1a75730 (above).
