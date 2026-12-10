// shared/src/ndlib/render/ngen/geometry-desc.cpp (TU 1326, 0xb5fa00..0xb617a5, 26 functions).
// Reconstruction by render-1.  Path from the assert file string.
//
// The geometry description (Unk_GeometryDesc, unk/render.h).  PrepareBinary upgrades a binary
// blob of version 12..15 step by step (12->13->14->15->16) into a newly allocated version-16
// description; ResolveReferences then turns names into indices with temporary sorted maps of
// string ids (Unk_SidIndexMap below), each built under a ScopedTempAllocator.
//
// Version upgrades (each a separate function; the per-element copies are also emitted on
// their own at 0xb60c30..0xb60e20, with no callers):
//   12->13 0xb60e70  parts 0x90 -> 0xb0, sub-entries 0x30 -> 0x50 (empty bounding boxes)
//   13->14 0xb61120  +0x20 items: inline 0x40 -> allocated 0x50 (tag 2)
//   14->15 0xb61290  parts 0xb0 -> 0xc0 (tag 3)
//   15->16 0xb61460  +0x20 items 0x50 -> 0x78 (tag 3)
// The empty bounding box is (+1e6, +1e6, +1e6, 1) / (-1e6, -1e6, -1e6, 1), read from
// constants at 0x117e010..0x117e06f.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/corelib-memory.h"   // operator new[](size_t, uint32_t align) = 0xc810b0
#include "unk/msg.h"              // ScopedTempAllocator
#include "unk/ndlib-util.h"       // StringToStringId
#include "unk/render.h"           // Unk_GeometryDesc and its element types

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/geometry-desc.cpp";

static_assert(sizeof(Unk_GeometryDesc) == 0x68, "Unk_GeometryDesc");
static_assert(sizeof(Unk_GeoDescItem88) == 0x88, "Unk_GeoDescItem88");
static_assert(sizeof(Unk_GeoDescItem28) == 0x28, "Unk_GeoDescItem28");
static_assert(sizeof(Unk_GeoDescTextureRef) == 0x28, "Unk_GeoDescTextureRef");
static_assert(sizeof(Unk_GeoDescMaterial) == 0x48, "Unk_GeoDescMaterial");
static_assert(sizeof(Unk_GeoDescNameRef) == 0x10, "Unk_GeoDescNameRef");
static_assert(sizeof(Unk_GeoDescV13Item40) == 0x40, "Unk_GeoDescV13Item40");
static_assert(sizeof(Unk_GeoDescV14Item50) == 0x50, "Unk_GeoDescV14Item50");
static_assert(sizeof(Unk_GeoDescItem78) == 0x78, "Unk_GeoDescItem78");
static_assert(sizeof(Unk_GeoDescV12Sub) == 0x30, "Unk_GeoDescV12Sub");
static_assert(sizeof(Unk_GeoDescSub) == 0x50, "Unk_GeoDescSub");
static_assert(offsetof(Unk_GeoDescV12Part, m_50) == 0x50 && sizeof(Unk_GeoDescV12Part) == 0x90,
              "Unk_GeoDescV12Part");
static_assert(sizeof(Unk_GeoDescV13Part) == 0xb0, "Unk_GeoDescV13Part");
static_assert(offsetof(Unk_GeoDescPart, m_60) == 0x60 && sizeof(Unk_GeoDescPart) == 0xc0,
              "Unk_GeoDescPart");

// File-local overlay (no other TU touches it): a sorted array of (string id, index) pairs
// with a fixed capacity.  The constructor sets only the index [V 0xb5fc30 loop].
struct Unk_SidIndexPair
{
    uint32_t m_sid;     // +0x00 sort key, compared unsigned [V 0xb5fcb6 jae]
    int32_t  m_index;   // +0x04
    Unk_SidIndexPair() : m_index(0) {}
};

struct Unk_SidIndexMap
{
    Unk_SidIndexPair* m_pData;      // +0x00
    uint64_t          m_capacity;   // +0x08
    uint64_t          m_count;      // +0x10
};

static const Unk_Vec4f s_boxMin = { { 1000000.0f, 1000000.0f, 1000000.0f, 1.0f } };
static const Unk_Vec4f s_boxMax = { { -1000000.0f, -1000000.0f, -1000000.0f, 1.0f } };

// Lower bound by binary search on the string id.
static inline int Unk_SidLowerBound(const Unk_SidIndexMap* pMap, uint32_t sid)
{
    int lo = 0;
    int n = (int)pMap->m_count;
    while (n > 0) {
        const int half = n / 2;
        const int mid = lo + half;
        if (pMap->m_pData[mid].m_sid < sid) {
            lo = mid + 1;
            n = n - half - 1;
        } else {
            n = half;
        }
    }
    return lo;
}

static inline int32_t Unk_SidFind(const Unk_SidIndexMap* pMap, uint32_t sid)
{
    const uint64_t count = pMap->m_count;
    uint64_t pos = (uint64_t)(int64_t)Unk_SidLowerBound(pMap, sid);
    if (!(pos < count && pMap->m_pData[pos].m_sid == sid))
        pos = count;                             // end()
    if (pos != count)
        return pMap->m_pData[pos].m_index;
    return -1;
}

static inline void Unk_SidInsert(Unk_SidIndexMap* pMap, uint32_t sid, int32_t index)
{
    const int lo = Unk_SidLowerBound(pMap, sid);
    const int64_t pos = lo;
    uint64_t count = pMap->m_count;
    if ((uint64_t)pos < count && pMap->m_pData[pos].m_sid == sid)
        return;                                  // already present: keep the first
    if (count >= pMap->m_capacity)
        return;
    if ((int)count > lo) {
        for (int64_t i = (int)count; i > pos; --i) {
            pMap->m_pData[i].m_sid = pMap->m_pData[i - 1].m_sid;
            pMap->m_pData[i].m_index = pMap->m_pData[i - 1].m_index;
        }
    }
    ++count;
    pMap->m_pData[pos].m_sid = sid;
    pMap->m_pData[pos].m_index = index;
    pMap->m_count = count;
}

static inline void Unk_SidMapInit(Unk_SidIndexMap* pMap, int32_t capacity)
{
    pMap->m_pData = new (16u) Unk_SidIndexPair[(int64_t)capacity];
    pMap->m_capacity = (int64_t)capacity;
    pMap->m_count = 0;
}

// Byte-by-byte name equality, as inlined in the linear searches below.
static inline bool Unk_NameEquals(const char* a, const char* b)
{
    for (;;) {
        if (*a != *b)
            return false;
        if (*a == 0)
            return true;
        ++a;
        ++b;
    }
}

// @func 0x00b5fa00 sym=_ZL11sub_0b5fa00PcmPKcz
// @func 0x00b5fac0 sym=_ZL11sub_0b5fac0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b5fa00, sub_0b5fac0)

// @func 0x00b5fbe0
// Map of the +0x10 items by name.
void sub_0b5fbe0(const Unk_GeometryDesc* pDesc, Unk_SidIndexMap* pMap)
{
    Unk_SidMapInit(pMap, pDesc->m_count08);
    for (int64_t i = 0; i < pDesc->m_count08; ++i) {
        const Unk_GeoDescItem88* pItems = (const Unk_GeoDescItem88*)pDesc->m_p10;
        Unk_SidInsert(pMap, StringToStringId(pItems[i].m_pName, true), (int32_t)i);
    }
}

// @func 0x00b5fd20
// Index for a name, -1 when absent.  The description is not read.
int32_t sub_0b5fd20(const Unk_GeometryDesc* pDesc, const char* name, const Unk_SidIndexMap* pMap)
{
    (void)pDesc;
    return Unk_SidFind(pMap, StringToStringId(name, true));
}

// @func 0x00b5fdb0
// Index of the +0x10 item with this name, -1 when absent (linear).  Caller: json-mesh.cpp.
int32_t sub_0b5fdb0(const Unk_GeometryDesc* pDesc, const char* name)
{
    for (int64_t i = 0; i < pDesc->m_count08; ++i) {
        const Unk_GeoDescItem88* pItems = (const Unk_GeoDescItem88*)pDesc->m_p10;
        if (Unk_NameEquals(pItems[i].m_pName, name))
            return (int32_t)i;
    }
    return -1;
}

// @func 0x00b5fe50
// Map of the +0x20 items (v16) by name.
void sub_0b5fe50(const Unk_GeometryDesc* pDesc, Unk_SidIndexMap* pMap)
{
    Unk_SidMapInit(pMap, pDesc->m_count18);
    for (int64_t i = 0; i < pDesc->m_count18; ++i) {
        Unk_GeoDescItem78* const* ppItems = (Unk_GeoDescItem78* const*)pDesc->m_p20;
        Unk_SidInsert(pMap, StringToStringId((const char*)ppItems[i]->m_10.m_p00, true),
                      (int32_t)i);
    }
}

// @func 0x00b5ff80
int32_t sub_0b5ff80(const Unk_GeometryDesc* pDesc, const char* name, const Unk_SidIndexMap* pMap)
{
    (void)pDesc;
    return Unk_SidFind(pMap, StringToStringId(name, true));
}

// @func 0x00b60010
// Index of the +0x20 item with this name, -1 when absent (linear).
int32_t sub_0b60010(const Unk_GeometryDesc* pDesc, const char* name)
{
    for (int64_t i = 0; i < pDesc->m_count18; ++i) {
        Unk_GeoDescItem78* const* ppItems = (Unk_GeoDescItem78* const*)pDesc->m_p20;
        if (Unk_NameEquals((const char*)ppItems[i]->m_10.m_p00, name))
            return (int32_t)i;
    }
    return -1;
}

// @func 0x00b600a0
// Map of the +0x50 materials by name.
void sub_0b600a0(const Unk_GeometryDesc* pDesc, Unk_SidIndexMap* pMap)
{
    Unk_SidMapInit(pMap, pDesc->m_count48);
    for (int64_t i = 0; i < pDesc->m_count48; ++i) {
        const Unk_GeoDescMaterial* pItems = (const Unk_GeoDescMaterial*)pDesc->m_p50;
        Unk_SidInsert(pMap, StringToStringId(pItems[i].m_pName, true), (int32_t)i);
    }
}

// @func 0x00b601d0
int32_t sub_0b601d0(const Unk_GeometryDesc* pDesc, const char* name, const Unk_SidIndexMap* pMap)
{
    (void)pDesc;
    return Unk_SidFind(pMap, StringToStringId(name, true));
}

// @func 0x00b60260
// Map of the +0x40 items by name.
void sub_0b60260(const Unk_GeometryDesc* pDesc, Unk_SidIndexMap* pMap)
{
    Unk_SidMapInit(pMap, pDesc->m_count38);
    for (int64_t i = 0; i < pDesc->m_count38; ++i) {
        const Unk_GeoDescItem28* pItems = (const Unk_GeoDescItem28*)pDesc->m_p40;
        Unk_SidInsert(pMap, StringToStringId(pItems[i].m_pName, true), (int32_t)i);
    }
}

// @func 0x00b60390
int32_t sub_0b60390(const Unk_GeometryDesc* pDesc, const char* name, const Unk_SidIndexMap* pMap)
{
    (void)pDesc;
    return Unk_SidFind(pMap, StringToStringId(name, true));
}

// @func 0x00b60420
// Allocates a description, fills it from a parsed source and resolves its references; NULL
// (and the description freed) when parsing fails.  The time stamps read around the parse are
// not used.
Unk_GeometryDesc* sub_0b60420(const void* pSource)
{
    Unk_GeometryDesc* pDesc = new Unk_GeometryDesc;
    uint8_t context[0x10];   // UNRESOLVED: passed uninitialised as ParseGeometry's first argument
    (void)__rdtsc();
    const bool ok = ParseGeometry(context, pSource, pDesc);
    (void)__rdtsc();
    if (ok) {
        ResolveReferences(pDesc);
    } else {
        delete pDesc;
        pDesc = NULL;
    }
    return pDesc;
}

// @func 0x00b604e0
// Name: ResolveReferences [string-evidence: function-name string with the assert at 0xb60a8e].
void ResolveReferences(Unk_GeometryDesc* pDesc)
{
    {
        ScopedTempAllocator temp("", 0, "");
        Unk_SidIndexMap materials = { NULL, 0, 0 };
        sub_0b600a0(pDesc, &materials);
        for (uint32_t i = 0; i < (uint32_t)pDesc->m_count08; ++i) {
            Unk_GeoDescItem88* pItem = &((Unk_GeoDescItem88*)pDesc->m_p10)[i];
            pItem->m_refIndex = Unk_SidFind(&materials, StringToStringId(pItem->m_pRefName, true));
        }
    }
    {
        ScopedTempAllocator temp("", 0, "");
        Unk_SidIndexMap items10 = { NULL, 0, 0 };
        sub_0b5fbe0(pDesc, &items10);
        for (uint32_t i = 0; i < (uint32_t)pDesc->m_count18; ++i) {
            Unk_GeoDescItem78* pItem = ((Unk_GeoDescItem78**)pDesc->m_p20)[i];
            for (uint32_t j = 0; j < pItem->m_numRefs; ++j) {
                Unk_GeoDescNameRef* pRefs = (Unk_GeoDescNameRef*)pItem->m_10.m_p08;
                const int32_t index = Unk_SidFind(&items10, StringToStringId(pRefs[j].m_pName, true));
                pItem = ((Unk_GeoDescItem78**)pDesc->m_p20)[i];
                ((Unk_GeoDescNameRef*)pItem->m_10.m_p08)[j].m_index = index;
            }
        }
        Unk_SidIndexMap items20 = { NULL, 0, 0 };
        sub_0b5fe50(pDesc, &items20);
        for (uint32_t i = 0; i < (uint32_t)pDesc->m_count28; ++i) {
            Unk_GeoDescPart* pPart = ((Unk_GeoDescPart**)pDesc->m_p30)[i];
            const int32_t index = Unk_SidFind(&items20, StringToStringId(pPart->m_pName, true));
            pPart = ((Unk_GeoDescPart**)pDesc->m_p30)[i];
            pPart->m_index = index;
            for (uint32_t j = 0; j < pPart->m_numSubs; ++j) {
                Unk_GeoDescSub* pSubs = (Unk_GeoDescSub*)pPart->m_30.m_p00;
                const int32_t subIndex = Unk_SidFind(&items10, StringToStringId(pSubs[j].m_pName, true));
                pPart = ((Unk_GeoDescPart**)pDesc->m_p30)[i];
                ((Unk_GeoDescSub*)pPart->m_30.m_p00)[j].m_index = subIndex;
            }
        }
    }
    {
        ScopedTempAllocator temp("", 0, "");
        Unk_SidIndexMap textures = { NULL, 0, 0 };
        sub_0b60260(pDesc, &textures);
        for (uint32_t i = 0; i < (uint32_t)pDesc->m_count48; ++i) {
            Unk_GeoDescMaterial* pMaterial = &((Unk_GeoDescMaterial*)pDesc->m_p50)[i];
            for (uint32_t j = 0; j < pMaterial->m_numTextures; ++j) {
                Unk_GeoDescTextureRef* pRef = &pMaterial->m_pTextures[j];
                const int32_t textureMapIndex =
                    Unk_SidFind(&textures, StringToStringId(pRef->m_pName, true));
                RECON_ASSERTF(textureMapIndex >= 0, "textureMapIndex >= 0", s_file,
                              "ResolveReferences", 0x102,
                              "Could not find texture '%s' in material instance '%s'.\n",
                              pRef->m_pName, pMaterial->m_pName);
                pRef->m_textureMapIndex = textureMapIndex;
            }
        }
    }
}

// @func 0x00b60b00
// Index of the +0x20 item with this name, -1 when absent (linear; same as sub_0b60010).
int32_t sub_0b60b00(const Unk_GeometryDesc* pDesc, const char* name)
{
    for (int64_t i = 0; i < pDesc->m_count18; ++i) {
        Unk_GeoDescItem78* const* ppItems = (Unk_GeoDescItem78* const*)pDesc->m_p20;
        if (Unk_NameEquals((const char*)ppItems[i]->m_10.m_p00, name))
            return (int32_t)i;
    }
    return -1;
}

// @func 0x00b60b90
// The +0x20 item with this name, or NULL.  Tail-called by sub_0afae20.
Unk_GeoDescItem78* sub_0b60b90(const Unk_GeometryDesc* pDesc, const char* name)
{
    for (int64_t i = 0; i < pDesc->m_count18; ++i) {
        Unk_GeoDescItem78* pItem = ((Unk_GeoDescItem78* const*)pDesc->m_p20)[i];
        if (Unk_NameEquals((const char*)pItem->m_10.m_p00, name))
            return pItem;
    }
    return NULL;
}

// @func 0x00b60c30
// Part 12 -> 13 (also inlined in sub_0b60e70).
void sub_0b60c30(Unk_GeoDescV13Part* pDst, const Unk_GeoDescV12Part* pSrc)
{
    pDst->m_00 = pSrc->m_00;
    pDst->m_08 = pSrc->m_08;
    pDst->m_10 = pSrc->m_10;
    pDst->m_1a = pSrc->m_1a;
    pDst->m_18 = pSrc->m_18;
    pDst->m_14 = pSrc->m_14;
    pDst->m_numSubs = pSrc->m_numSubs;
    pDst->m_20 = (uint16_t)pSrc->m_20;
    pDst->m_22 = (uint16_t)(pSrc->m_20 >> 16);
    pDst->m_28 = pSrc->m_28;
    pDst->m_70 = pSrc->m_50;
    pDst->m_80 = pSrc->m_60;
    pDst->m_90 = pSrc->m_70;
    pDst->m_a0 = pSrc->m_80;
    pDst->m_60 = s_boxMax;
    pDst->m_50 = s_boxMin;
}

// @func 0x00b60cc0
// Part 14 -> 15 (also inlined in sub_0b61290).
void sub_0b60cc0(Unk_GeoDescPart* pDst, const Unk_GeoDescV13Part* pSrc)
{
    pDst->m_tag = 3;
    pDst->m_04 = pSrc->m_10;
    pDst->m_pName = (const char*)pSrc->m_00;
    *(uint64_t*)&pDst->m_index = pSrc->m_08;
    pDst->m_1e = pSrc->m_1a;
    pDst->m_1c = pSrc->m_18;
    pDst->m_18 = pSrc->m_14;
    pDst->m_numSubs = pSrc->m_numSubs;
    pDst->m_24 = pSrc->m_20;
    pDst->m_26 = pSrc->m_22;
    pDst->m_28 = 0;
    pDst->m_30 = pSrc->m_28;
    pDst->m_50 = 0;
    pDst->m_80 = pSrc->m_70;
    pDst->m_90 = pSrc->m_80;
    pDst->m_a0 = pSrc->m_90;
    pDst->m_b0 = pSrc->m_a0;
    pDst->m_70 = pSrc->m_60;
    pDst->m_60 = pSrc->m_50;
}

// @func 0x00b60d70
// Sub-entry 12 -> 13 (also inlined in sub_0b60e70).
void sub_0b60d70(Unk_GeoDescSub* pDst, const Unk_GeoDescV12Sub* pSrc)
{
    pDst->m_pName = (const char*)pSrc->m_00;
    *(uint64_t*)&pDst->m_index = pSrc->m_08;
    pDst->m_10 = pSrc->m_10;
    pDst->m_18 = pSrc->m_18;
    pDst->m_28 = pSrc->m_28;
    pDst->m_20 = pSrc->m_20;
    pDst->m_29 = pSrc->m_29;
    pDst->m_2c = pSrc->m_2c;
    pDst->m_40 = s_boxMax;
    pDst->m_30 = s_boxMin;
}

// @func 0x00b60dc0
// +0x20 item 15 -> 16 (source first; also inlined in sub_0b61460).
void sub_0b60dc0(const Unk_GeoDescV14Item50* pSrc, Unk_GeoDescItem78* pDst)
{
    pDst->m_tag = 3;
    pDst->m_numRefs = pSrc->m_04;
    pDst->m_08 = pSrc->m_08;
    pDst->m_10 = pSrc->m_10;
    pDst->m_30 = pSrc->m_30;
    pDst->m_34 = pSrc->m_34;
    pDst->m_38 = pSrc->m_38;
    pDst->m_40 = pSrc->m_40;
    pDst->m_48 = pSrc->m_48;
    const Unk_GeoDescBlk32 zero = { NULL, NULL, 0, 0 };
    pDst->m_50 = zero;
    pDst->m_70 = 0;
}

// @func 0x00b60e20
// +0x20 item 13 -> 14 (source first; also inlined in sub_0b61120).
void sub_0b60e20(const Unk_GeoDescV13Item40* pSrc, Unk_GeoDescV14Item50* pDst)
{
    pDst->m_tag = 2;
    pDst->m_04 = pSrc->m_00;
    pDst->m_08 = pSrc->m_04;
    pDst->m_10 = pSrc->m_08;
    pDst->m_30 = pSrc->m_28;
    pDst->m_34 = pSrc->m_2c;
    pDst->m_38 = pSrc->m_30;
    pDst->m_40 = pSrc->m_38;
    pDst->m_48 = 0;
}

// @func 0x00b60e70
// Description 12 -> 13: the parts become one block of 0xb0-byte parts, each with a new block of
// 0x50-byte sub-entries.  The source arrays are not freed.
void sub_0b60e70(const Unk_GeometryDesc* pSrc, Unk_GeometryDesc* pDst)
{
    pDst->m_version = 13;
    pDst->m_04 = pSrc->m_04;
    pDst->m_count08 = pSrc->m_count08;
    pDst->m_p10 = pSrc->m_p10;
    pDst->m_count18 = pSrc->m_count18;
    pDst->m_p20 = pSrc->m_p20;
    const int32_t numParts = pSrc->m_count28;
    pDst->m_count28 = numParts;
    pDst->m_p30 = numParts > 0 ? new Unk_GeoDescV13Part*[(int64_t)numParts] : NULL;
    pDst->m_count38 = pSrc->m_count38;
    pDst->m_p40 = pSrc->m_p40;
    pDst->m_count48 = pSrc->m_count48;
    pDst->m_p50 = pSrc->m_p50;
    pDst->m_count58 = 0;
    pDst->m_p60 = NULL;
    if (numParts <= 0)
        return;

    Unk_GeoDescV12Part* const* ppSrcParts = (Unk_GeoDescV12Part* const*)pSrc->m_p30;
    Unk_GeoDescV13Part* pParts = new (16u) Unk_GeoDescV13Part[(int64_t)numParts];
    for (int64_t i = 0; i < pDst->m_count28; ++i) {
        const Unk_GeoDescV12Part* pSrcPart = ppSrcParts[i];
        Unk_GeoDescV13Part* pPart = &pParts[i];
        sub_0b60c30(pPart, pSrcPart);
        const Unk_GeoDescV12Sub* pSrcSubs = (const Unk_GeoDescV12Sub*)pSrcPart->m_28.m_p00;
        Unk_GeoDescSub* pSubs = new (16u) Unk_GeoDescSub[pPart->m_numSubs];
        for (uint64_t j = 0; j < pPart->m_numSubs; ++j)
            sub_0b60d70(&pSubs[j], &pSrcSubs[j]);
        pPart->m_28.m_p00 = pSubs;
        ((Unk_GeoDescV13Part**)pDst->m_p30)[i] = pPart;
    }
}

// @func 0x00b61120
// Description 13 -> 14: each inline +0x20 item is copied into its own 0x50-byte allocation.
void sub_0b61120(const Unk_GeometryDesc* pSrc, Unk_GeometryDesc* pDst)
{
    pDst->m_version = 14;
    pDst->m_04 = pSrc->m_04;
    pDst->m_count08 = pSrc->m_count08;
    pDst->m_p10 = pSrc->m_p10;
    pDst->m_count28 = pSrc->m_count28;
    pDst->m_p30 = pSrc->m_p30;
    pDst->m_count38 = pSrc->m_count38;
    pDst->m_p40 = pSrc->m_p40;
    pDst->m_count48 = pSrc->m_count48;
    pDst->m_p50 = pSrc->m_p50;
    pDst->m_count58 = pSrc->m_count58;
    pDst->m_p60 = pSrc->m_p60;
    const int64_t numItems = pSrc->m_count18;
    pDst->m_count18 = (int32_t)numItems;
    if (numItems > 0) {
        pDst->m_p20 = new Unk_GeoDescV14Item50*[numItems];
        for (int64_t i = 0; i < numItems; ++i) {
            ((Unk_GeoDescV14Item50**)pDst->m_p20)[i] = new Unk_GeoDescV14Item50;
            sub_0b60e20(&((const Unk_GeoDescV13Item40*)pSrc->m_p20)[i],
                        ((Unk_GeoDescV14Item50**)pDst->m_p20)[i]);
            ((Unk_GeoDescV14Item50**)pDst->m_p20)[i]->m_48 = 0;
        }
    } else {
        pDst->m_p20 = NULL;
    }
}

// @func 0x00b61290
// Description 14 -> 15: the parts are copied into one block of 0xc0-byte parts (tag 3).
void sub_0b61290(const Unk_GeometryDesc* pSrc, Unk_GeometryDesc* pDst)
{
    pDst->m_version = 15;
    pDst->m_04 = pSrc->m_04;
    pDst->m_count08 = pSrc->m_count08;
    pDst->m_p10 = pSrc->m_p10;
    const int32_t numParts = pSrc->m_count28;
    pDst->m_count28 = numParts;
    pDst->m_p30 = numParts > 0 ? new Unk_GeoDescPart*[(int64_t)numParts] : NULL;
    pDst->m_count38 = pSrc->m_count38;
    pDst->m_p40 = pSrc->m_p40;
    pDst->m_count48 = pSrc->m_count48;
    pDst->m_p50 = pSrc->m_p50;
    pDst->m_count58 = pSrc->m_count58;
    pDst->m_p60 = pSrc->m_p60;
    pDst->m_count18 = pSrc->m_count18;
    pDst->m_p20 = pSrc->m_p20;
    if (numParts <= 0)
        return;

    Unk_GeoDescV13Part* const* ppSrcParts = (Unk_GeoDescV13Part* const*)pSrc->m_p30;
    Unk_GeoDescPart* pParts = new (16u) Unk_GeoDescPart[(int64_t)numParts];
    for (int64_t i = 0; i < pDst->m_count28; ++i) {
        sub_0b60cc0(&pParts[i], ppSrcParts[i]);
        ((Unk_GeoDescPart**)pDst->m_p30)[i] = &pParts[i];
    }
}

// @func 0x00b61460
// Description 15 -> 16: each +0x20 item is copied into a new 0x78-byte allocation (tag 3).
void sub_0b61460(const Unk_GeometryDesc* pSrc, Unk_GeometryDesc* pDst)
{
    pDst->m_version = 16;
    pDst->m_04 = pSrc->m_04;
    pDst->m_count08 = pSrc->m_count08;
    pDst->m_p10 = pSrc->m_p10;
    pDst->m_count28 = pSrc->m_count28;
    pDst->m_count38 = pSrc->m_count38;
    pDst->m_p40 = pSrc->m_p40;
    pDst->m_count48 = pSrc->m_count48;
    pDst->m_p50 = pSrc->m_p50;
    pDst->m_count58 = pSrc->m_count58;
    pDst->m_p60 = pSrc->m_p60;
    pDst->m_count28 = pSrc->m_count28;   // stored twice in the original [V 0xb61494, 0xb614c8]
    pDst->m_p30 = pSrc->m_p30;
    const int32_t numItems = pSrc->m_count18;
    pDst->m_count18 = numItems;
    if (numItems > 0) {
        pDst->m_p20 = new Unk_GeoDescItem78*[(int64_t)numItems];
        for (int64_t i = 0; i < pDst->m_count18; ++i) {
            ((Unk_GeoDescItem78**)pDst->m_p20)[i] = new Unk_GeoDescItem78;
            sub_0b60dc0(((Unk_GeoDescV14Item50* const*)pSrc->m_p20)[i],
                        ((Unk_GeoDescItem78**)pDst->m_p20)[i]);
        }
    } else {
        pDst->m_p20 = NULL;
    }
}

// @func 0x00b615b0
// Name: PrepareBinary [string-evidence: function-name string with the asserts at 0xb61623
// and 0xb61790].  Replaces *ppDesc by a new version-16 description when the blob is older,
// then resolves its references.  Callers: sub_0afac50, sub_0b031a0 (bg-geometry.cpp).
void PrepareBinary(Unk_GeometryDesc** ppDesc)
{
    Unk_GeometryDesc* pSrc = *ppDesc;
    if (pSrc->m_version < 12) {
        RECON_ASSERTF(false, "false", s_file, "PrepareBinary", 0x1e8,
                      "Version %d of the binary data is not supported!", (*ppDesc)->m_version);
        pSrc = *ppDesc;
    }
    if (pSrc->m_version != 16) {
        Unk_GeometryDesc* pNew = new Unk_GeometryDesc;
        *ppDesc = pNew;
        Unk_GeometryDesc a, b, c;   // intermediate versions (stack)
        switch (pSrc->m_version) {
        case 12:
            sub_0b60e70(pSrc, &a);
            sub_0b61120(&a, &b);
            sub_0b61290(&b, &c);
            sub_0b61460(&c, *ppDesc);
            break;
        case 13:
            sub_0b61120(pSrc, &a);
            sub_0b61290(&a, &b);
            sub_0b61460(&b, *ppDesc);
            break;
        case 14:
            sub_0b61290(pSrc, &a);
            sub_0b61460(&a, *ppDesc);
            break;
        case 15:
            sub_0b61460(pSrc, pNew);
            break;
        default:
            RECON_ASSERTF(false, (const char*)NULL, s_file, "PrepareBinary", 0x218,
                          "Unknown version %d detected\n", pSrc->m_version);
            break;
        }
    }
    ResolveReferences(*ppDesc);
}
