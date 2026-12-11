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
// 65 of 79 functions are here.  Not reconstructed (released): 0xb66700 (Initialize, 5595 bytes),
// 0xb68830, 0xb6a460 / 0xb6a7b0 (vertex 'Apply': need ndgi vertex-stream helpers of TU 1313 that
// have no declarations yet), 0xb6b770 (material setup, 1458 bytes), 0xb6bd30 (NameToNameId: the
// strtok delimiter at 0x117eb3a is not decoded), 0xb6c0e0, the shader-pool code inlined from
// '.\ndlib/render/ngen/shader-pool.h' (0xb6c4e0 / 0xb6cc30 get, 0xb6c9c0 / 0xb6d110 release,
// 0xb6c840 / 0xb6cf90 two Unk_HashTable::Insert instantiations), and the static initialiser 0xb6d380.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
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

// @func 0x00b68d80
// Collects the texture objects of the type-1 texture slots of both shaders.  Callers
// sub_0afda60, sub_0b0f0e0.
void sub_0b68d80(const Unk_NgenTechnique* t, void** out)
{
    int32_t n = 0;
    for (uint64_t i = 0; i < t->m_00->m_18; ++i)
        if (t->m_00->m_70[i].m_type == 1)
            out[n++] = t->m_00->m_70[i].m_08;
    for (uint64_t i = 0; i < t->m_08->m_18; ++i)
        if (t->m_08->m_70[i].m_type == 1)
            out[n++] = t->m_08->m_70[i].m_08;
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
// The record's hex string (+0x18) is parsed but the value is not used.  When the effect is
// not in the binary, asserts with the effect.json path ('Load' [N], name not recorded: it is
// already used at 0x797ad0).  Caller CompileMaterialJob.
void sub_0b68fb0(Unk_NgenMatInst* p, bool a, bool flag, Unk_GeoMatSrc* rec, Unk_GeoMatSource* src,
                 Unk_GeoBuildArgs* args)
{
    p->m_00 = rec;
    const char* hex = (const char*)rec->m_18;
    uint64_t value = 0;
    if (hex)
        for (; *hex; ++hex)
            value = (value << 4) | HexToVal(*hex);
    (void)value;   // UNRESOLVED: computed and dropped in this build.

    if (args) {
        Unk_NgenEffect* effect = sub_0afeee0(args, rec->m_08);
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
