// shared/src/ndlib/render/ngen/geometry-desc.cpp (TU 1326, 0xb5fa00..0xb617a9, 26 functions).
// Reconstruction by o55-rnd-8.  Path from the assert strings (unique-cpp-path-string).
//
// The geometry description (Unk_GeometryDesc, unk/render.h): sections A (meshes), B (geometries),
// C (instances), D (textures), E (material instances) and a version-13 addition (+0x58/+0x60).
//  * PrepareBinary upgrades a loaded binary of version 12..15 step by step to version 16
//    (each step copies the header and converts the one section whose layout changed), then
//    resolves the name references.  Older versions assert; the old data is not freed.
//  * ResolveReferences replaces names by section indices through sorted string-id tables
//    (Unk_GeoIdMap) built under a ScopedTempAllocator.
//  * sub_0b60420 builds a description from a JSON mesh file (json-mesh.cpp ParseGeometry).
// Names [N] from assert text: PrepareBinary, ResolveReferences, textureMapIndex.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/corelib-memory.h"   // operator new[](size_t, uint32_t)
#include "unk/msg.h"              // ScopedTempAllocator
#include "unk/ndlib-util.h"       // StringToStringId
#include "unk/render.h"

#define GEOMETRY_DESC_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/geometry-desc.cpp"

// @func 0x00b5fa00 sym=_ZL11sub_0b5fa00PcmPKcz
// @func 0x00b5fac0 sym=_ZL11sub_0b5fac0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b5fa00, sub_0b5fac0)

static_assert(sizeof(Unk_GeometryDesc) == 0x68, "desc");
static_assert(sizeof(Unk_GeoDescGeom) == 0x78, "geom");
static_assert(sizeof(Unk_GeoDescInst) == 0xc0, "inst");
static_assert(sizeof(Unk_GeoDescInstSub) == 0x50, "inst sub");
static_assert(sizeof(Unk_GeoDescMatInst) == 0x48, "mat inst");

// ---------------------------------------------------------------------------
// Layouts of older binary versions (file-local: only the upgrade code reads them).  Offsets [V]
// from the conversions below.
// ---------------------------------------------------------------------------
struct Unk_GeoInstSub12 {            // 0x30 bytes, section C sub-entry before version 13
    Unk_GeoNameRef m_00;
    uint32_t       m_10;
    uint8_t        pad_14[4];
    uint64_t       m_18;
    uint64_t       m_20;
    uint8_t        m_28;
    uint8_t        m_29;
    uint8_t        pad_2a[2];
    uint32_t       m_2c;
};
struct Unk_GeoInst12 {               // 0x90 bytes, section C entry before version 13
    Unk_GeoNameRef m_00;
    uint32_t       m_10;
    uint32_t       m_14;
    uint16_t       m_18;
    uint8_t        m_1a;
    uint8_t        pad_1b;
    uint32_t       m_1c;             // sub-entry count
    uint32_t       m_20;             // two 16-bit values
    uint8_t        pad_24[4];
    void*          m_28;             // sub-entries
    uint64_t       m_30[3];
    uint8_t        pad_48[8];
    uint64_t       m_50[8];
};
struct Unk_GeoInst13 {               // 0xb0 bytes, section C entry of versions 13 and 14
    Unk_GeoNameRef  m_00;
    uint32_t        m_10;
    uint32_t        m_14;
    uint16_t        m_18;
    uint8_t         m_1a;
    uint8_t         pad_1b;
    uint32_t        m_1c;
    uint16_t        m_20;
    uint16_t        m_22;
    uint8_t         pad_24[4];
    void*           m_28;
    uint64_t        m_30[3];
    uint8_t         pad_48[8];
    Unk_GeoBoxPoint m_50;
    Unk_GeoBoxPoint m_60;
    uint64_t        m_70[8];
};
struct Unk_GeoGeom13 {               // 0x40 bytes, section B entry (inline array) before version 14
    uint32_t        m_00;
    uint32_t        m_04;
    const char*     m_08;
    Unk_GeoNameRef* m_10;
    uint64_t        m_18[2];
    uint32_t        m_28;
    uint32_t        m_2c;
    uint64_t        m_30;
    uint32_t        m_38;
    uint8_t         pad_3c[4];
};
struct Unk_GeoGeom15 {               // 0x50 bytes, section B entry of versions 14 and 15
    int32_t         m_00;            // 2
    uint32_t        m_04;
    uint32_t        m_08;
    uint8_t         pad_0c[4];
    const char*     m_10;
    Unk_GeoNameRef* m_18;
    uint64_t        m_20[2];
    uint32_t        m_30;
    uint32_t        m_34;
    uint64_t        m_38;
    uint32_t        m_40;
    uint8_t         pad_44[4];
    uint64_t        m_48;
};
static_assert(sizeof(Unk_GeoInst12) == 0x90 && sizeof(Unk_GeoInst13) == 0xb0, "inst versions");
static_assert(sizeof(Unk_GeoGeom13) == 0x40 && sizeof(Unk_GeoGeom15) == 0x50, "geom versions");

static const Unk_GeoBoxPoint kGeoBoxMin = { { 1000000.0f, 1000000.0f, 1000000.0f, 1.0f } };
static const Unk_GeoBoxPoint kGeoBoxMax = { { -1000000.0f, -1000000.0f, -1000000.0f, 1.0f } };

// ---------------------------------------------------------------------------
// Unk_GeoIdMap helpers (inlined everywhere).
// ---------------------------------------------------------------------------
static inline int32_t GeoIdMapLowerBound(const Unk_GeoIdMap* map, uint32_t key)
{
    const Unk_GeoIdMapEntry* entries = map->m_00;
    int32_t lo = 0;
    int32_t len = (int32_t)map->m_10;
    while (len > 0) {
        int32_t half = len / 2;
        int32_t mid = lo + half;
        if (entries[mid].m_00 < key) {
            lo = mid + 1;
            len = len - half - 1;
        } else {
            len = half;
        }
    }
    return lo;
}

static inline void GeoIdMapInsert(Unk_GeoIdMap* map, uint32_t key, int32_t value)
{
    int32_t pos = GeoIdMapLowerBound(map, key);
    if ((uint64_t)(int64_t)pos < map->m_10 && map->m_00[pos].m_00 == key)
        return;
    if (map->m_10 >= map->m_08)
        return;
    for (int64_t k = (int32_t)map->m_10; k > pos; k--) {
        map->m_00[k].m_00 = map->m_00[k - 1].m_00;
        map->m_00[k].m_04 = map->m_00[k - 1].m_04;
    }
    map->m_10++;
    map->m_00[pos].m_00 = key;
    map->m_00[pos].m_04 = value;
}

static inline int32_t GeoIdMapFind(const Unk_GeoIdMap* map, const char* name)
{
    uint32_t key = StringToStringId(name, true);
    int64_t pos = GeoIdMapLowerBound(map, key);
    // The end test is repeated after the key compare (iterator != end), as compiled.
    if ((uint64_t)pos < map->m_10 && map->m_00[pos].m_00 == key && (uint64_t)pos != map->m_10)
        return map->m_00[pos].m_04;
    return -1;
}

// @func 0x00b5fbe0
void sub_0b5fbe0(const Unk_GeometryDesc* d, Unk_GeoIdMap* map)
{
    map->m_00 = new (16u) Unk_GeoIdMapEntry[d->m_08];
    map->m_08 = d->m_08;
    map->m_10 = 0;
    for (int64_t i = 0; i < d->m_08; i++)
        GeoIdMapInsert(map, StringToStringId(d->m_10[i].m_08, true), (int32_t)i);
}

// @func 0x00b5fd20
// Section A index of name through map, or -1 (d is not read).
int32_t sub_0b5fd20(const Unk_GeometryDesc* d, const char* name, const Unk_GeoIdMap* map)
{
    (void)d;
    return GeoIdMapFind(map, name);
}

// @func 0x00b5fdb0
int32_t sub_0b5fdb0(const Unk_GeometryDesc* d, const char* name)
{
    for (int64_t i = 0; i < d->m_08; i++) {
        if (Unk_NgenStrEq(d->m_10[i].m_08, name))
            return (int32_t)i;
    }
    return -1;
}

// @func 0x00b5fe50
void sub_0b5fe50(const Unk_GeometryDesc* d, Unk_GeoIdMap* map)
{
    map->m_00 = new (16u) Unk_GeoIdMapEntry[d->m_18];
    map->m_08 = d->m_18;
    map->m_10 = 0;
    for (int64_t i = 0; i < d->m_18; i++)
        GeoIdMapInsert(map, StringToStringId(d->m_20[i]->m_10, true), (int32_t)i);
}

// @func 0x00b5ff80
int32_t sub_0b5ff80(const Unk_GeometryDesc* d, const char* name, const Unk_GeoIdMap* map)
{
    (void)d;
    return GeoIdMapFind(map, name);
}

// @func 0x00b60010
int32_t sub_0b60010(const Unk_GeometryDesc* d, const char* name)
{
    for (int64_t i = 0; i < d->m_18; i++) {
        if (Unk_NgenStrEq(d->m_20[i]->m_10, name))
            return (int32_t)i;
    }
    return -1;
}

// @func 0x00b600a0
void sub_0b600a0(const Unk_GeometryDesc* d, Unk_GeoIdMap* map)
{
    map->m_00 = new (16u) Unk_GeoIdMapEntry[d->m_48];
    map->m_08 = d->m_48;
    map->m_10 = 0;
    for (int64_t i = 0; i < d->m_48; i++)
        GeoIdMapInsert(map, StringToStringId(d->m_50[i].m_00, true), (int32_t)i);
}

// @func 0x00b601d0
int32_t sub_0b601d0(const Unk_GeometryDesc* d, const char* name, const Unk_GeoIdMap* map)
{
    (void)d;
    return GeoIdMapFind(map, name);
}

// @func 0x00b60260
void sub_0b60260(const Unk_GeometryDesc* d, Unk_GeoIdMap* map)
{
    map->m_00 = new (16u) Unk_GeoIdMapEntry[d->m_38];
    map->m_08 = d->m_38;
    map->m_10 = 0;
    for (int64_t i = 0; i < d->m_38; i++)
        GeoIdMapInsert(map, StringToStringId(d->m_40[i].m_00, true), (int32_t)i);
}

// @func 0x00b60390
int32_t sub_0b60390(const Unk_GeometryDesc* d, const char* name, const Unk_GeoIdMap* map)
{
    (void)d;
    return GeoIdMapFind(map, name);
}

// @func 0x00b60420
// Builds a description from a JSON mesh file; NULL when parsing fails.
Unk_GeometryDesc* sub_0b60420(const char* path)
{
    Unk_GeometryDesc* d = new Unk_GeometryDesc;
    uint64_t ctx[2];   // UNRESOLVED: 16-byte object passed uninitialised to ParseGeometry
    (void)__builtin_ia32_rdtsc();   // timing; values discarded
    bool ok = ParseGeometry(ctx, path, d);
    (void)__builtin_ia32_rdtsc();
    if (ok) {
        ResolveReferences(d);
    } else {
        delete d;
        d = NULL;
    }
    return d;
}

// @func 0x00b604e0
// Replaces names by indices: mesh -> material instance (E), geometry references -> mesh (A),
// instance -> geometry (B), instance sub-entries -> mesh (A), texture slots -> texture (D).
void ResolveReferences(Unk_GeometryDesc* d)
{
    {
        ScopedTempAllocator scope("", 0, "");
        Unk_GeoIdMap matInsts = {};
        sub_0b600a0(d, &matInsts);
        for (uint32_t i = 0; i < (uint32_t)d->m_08; i++)
            d->m_10[i].m_50 = GeoIdMapFind(&matInsts, d->m_10[i].m_48);
    }
    {
        ScopedTempAllocator scope("", 0, "");
        Unk_GeoIdMap meshes = {};
        sub_0b5fbe0(d, &meshes);
        for (uint32_t i = 0; i < (uint32_t)d->m_18; i++) {
            Unk_GeoDescGeom* g = d->m_20[i];
            for (uint32_t j = 0; j < g->m_04; j++) {
                int32_t index = GeoIdMapFind(&meshes, g->m_18[j].m_00);
                d->m_20[i]->m_18[j].m_08 = index;
            }
        }

        Unk_GeoIdMap geoms = {};
        sub_0b5fe50(d, &geoms);
        for (uint32_t i = 0; i < (uint32_t)d->m_28; i++) {
            d->m_30[i]->m_08.m_08 = GeoIdMapFind(&geoms, d->m_30[i]->m_08.m_00);
            Unk_GeoDescInst* inst = d->m_30[i];
            for (uint32_t j = 0; j < inst->m_20; j++) {
                int32_t index = GeoIdMapFind(&meshes, inst->m_30[j].m_00.m_00);
                inst = d->m_30[i];
                inst->m_30[j].m_00.m_08 = index;
            }
        }
    }
    {
        ScopedTempAllocator scope("", 0, "");
        Unk_GeoIdMap textures = {};
        sub_0b60260(d, &textures);
        for (uint32_t i = 0; i < (uint32_t)d->m_48; i++) {
            Unk_GeoDescMatInst* mi = &d->m_50[i];
            for (uint32_t j = 0; j < mi->m_38; j++) {
                Unk_GeoDescTexSlot* slot = &mi->m_28[j];
                int32_t textureMapIndex = GeoIdMapFind(&textures, slot->m_10);
                RECON_ASSERTF(textureMapIndex >= 0, "textureMapIndex >= 0", GEOMETRY_DESC_FILE,
                              "ResolveReferences", 0x102,
                              "Could not find texture '%s' in material instance '%s'.\n", slot->m_10, mi->m_00);
                slot->m_18 = textureMapIndex;
            }
        }
    }
}

// @func 0x00b60b00
// Same search as sub_0b60010 (separately compiled copy).
int32_t sub_0b60b00(const Unk_GeometryDesc* d, const char* name)
{
    if (d->m_18 > 0) {
        for (int64_t i = 0; i < d->m_18; i++) {
            if (Unk_NgenStrEq(d->m_20[i]->m_10, name))
                return (int32_t)i;
        }
        return -1;
    }
    return -1;
}

// @func 0x00b60b90
Unk_GeoDescGeom* sub_0b60b90(const Unk_GeometryDesc* d, const char* name)
{
    for (int64_t i = 0; i < d->m_18; i++) {
        if (Unk_NgenStrEq(d->m_20[i]->m_10, name))
            return d->m_20[i];
    }
    return NULL;
}

// @func 0x00b60c30
// Section C entry, version 12 -> 13: adds the empty bounds at +0x50 / +0x60.
void sub_0b60c30(Unk_GeoInst13* dst, const Unk_GeoInst12* src)
{
    dst->m_00 = src->m_00;
    dst->m_10 = src->m_10;
    dst->m_1a = src->m_1a;
    dst->m_18 = src->m_18;
    dst->m_14 = src->m_14;
    dst->m_1c = src->m_1c;
    dst->m_20 = (uint16_t)src->m_20;
    dst->m_22 = (uint16_t)(src->m_20 >> 16);
    dst->m_28 = src->m_28;
    for (int k = 0; k < 3; k++)
        dst->m_30[k] = src->m_30[k];
    for (int k = 0; k < 8; k++)
        dst->m_70[k] = src->m_50[k];
    dst->m_60 = kGeoBoxMax;
    dst->m_50 = kGeoBoxMin;
}

// @func 0x00b60cc0
// Section C entry, version 13 -> 15 (Unk_GeoDescInst): type 3, reordered fields, +0x28 and
// +0x50 cleared.
void sub_0b60cc0(Unk_GeoDescInst* dst, const Unk_GeoInst13* src)
{
    dst->m_00 = 3;
    dst->m_04 = src->m_10;
    dst->m_08 = src->m_00;
    dst->m_1e = src->m_1a;
    dst->m_1c = src->m_18;
    dst->m_18 = src->m_14;
    dst->m_20 = src->m_1c;
    dst->m_24 = src->m_20;
    dst->m_26 = src->m_22;
    dst->m_28 = 0;
    dst->m_30 = (Unk_GeoDescInstSub*)src->m_28;
    for (int k = 0; k < 3; k++)
        dst->m_38[k] = src->m_30[k];
    dst->m_50 = 0;
    for (int k = 0; k < 8; k++)
        dst->m_80[k] = src->m_70[k];
    dst->m_70 = src->m_60;
    dst->m_60 = src->m_50;
}

// @func 0x00b60d70
// Section C sub-entry, version 12 -> 13: adds the empty bounds at +0x30 / +0x40.
void sub_0b60d70(Unk_GeoDescInstSub* dst, const Unk_GeoInstSub12* src)
{
    dst->m_00 = src->m_00;
    dst->m_10 = src->m_10;
    dst->m_18 = src->m_18;
    // Q14: Copy this flag as a single byte before the adjacent fields.
    __builtin_memcpy(&dst->m_28, &src->m_28, sizeof(dst->m_28));
    dst->m_20 = src->m_20;
    dst->m_29 = src->m_29;
    dst->m_2c = src->m_2c;
    dst->m_40 = kGeoBoxMax;
    dst->m_30 = kGeoBoxMin;
}

// @func 0x00b60dc0
// Section B entry, version 15 -> 16: type 3, +0x50..+0x78 cleared.
void sub_0b60dc0(const Unk_GeoGeom15* src, Unk_GeoDescGeom* dst)
{
    dst->m_00 = 3;
    dst->m_04 = src->m_04;
    dst->m_08 = src->m_08;
    // Q14: The four consecutive 64-bit fields move as one 32-byte block.
    __builtin_memcpy(&dst->m_10, &src->m_10,
                     sizeof(dst->m_10) + sizeof(dst->m_18) + sizeof(dst->m_20));
    dst->m_30 = src->m_30;
    dst->m_34 = src->m_34;
    dst->m_38 = src->m_38;
    dst->m_40 = src->m_40;
    dst->m_48 = src->m_48;
    for (int k = 0; k < 4; k++)
        dst->m_50[k] = 0;
    dst->m_70 = 0;
}

// @func 0x00b60e20
// Section B entry, version 13 -> 14: type 2, +0x48 cleared.
void sub_0b60e20(const Unk_GeoGeom13* src, Unk_GeoGeom15* dst)
{
    dst->m_00 = 2;
    dst->m_04 = src->m_00;
    dst->m_08 = src->m_04;
    // Q14: The four consecutive 64-bit fields move as one 32-byte block.
    __builtin_memcpy(&dst->m_10, &src->m_08,
                     sizeof(dst->m_10) + sizeof(dst->m_18) + sizeof(dst->m_20));
    dst->m_30 = src->m_28;
    dst->m_34 = src->m_2c;
    dst->m_38 = src->m_30;
    dst->m_40 = src->m_38;
    dst->m_48 = 0;
}

// @func 0x00b60e70
// Version 12 -> 13: converts section C (and its sub-entries) into new arrays; clears +0x58/+0x60.
void sub_0b60e70(const Unk_GeometryDesc* src, Unk_GeometryDesc* dst)
{
    dst->m_00 = 13;
    dst->m_04 = src->m_04;
    dst->m_08 = src->m_08;
    dst->m_10 = src->m_10;
    dst->m_18 = src->m_18;
    dst->m_20 = src->m_20;
    int32_t n = src->m_28;
    dst->m_28 = n;
    dst->m_30 = n > 0 ? (Unk_GeoDescInst**)new Unk_GeoInst13*[n] : NULL;
    dst->m_38 = src->m_38;
    dst->m_40 = src->m_40;
    dst->m_48 = src->m_48;
    dst->m_50 = src->m_50;
    dst->m_58 = 0;
    dst->m_60 = NULL;
    if (n <= 0)
        return;

    Unk_GeoInst12** old = (Unk_GeoInst12**)src->m_30;
    Unk_GeoInst13* insts = new (16u) Unk_GeoInst13[n];
    for (int64_t i = 0; i < dst->m_28; i++) {
        Unk_GeoInst13* inst = &insts[i];
        sub_0b60c30(inst, old[i]);
        Unk_GeoInstSub12* oldSubs = (Unk_GeoInstSub12*)inst->m_28;
        Unk_GeoDescInstSub* subs = new (16u) Unk_GeoDescInstSub[inst->m_1c];
        for (uint64_t j = 0; j < inst->m_1c; j++)
            sub_0b60d70(&subs[j], &oldSubs[j]);
        inst->m_28 = subs;
        ((Unk_GeoInst13**)dst->m_30)[i] = inst;
    }
}

// @func 0x00b61120
// Version 13 -> 14: section B becomes an array of separately allocated entries.
void sub_0b61120(const Unk_GeometryDesc* src, Unk_GeometryDesc* dst)
{
    dst->m_00 = 14;
    dst->m_04 = src->m_04;
    dst->m_08 = src->m_08;
    dst->m_10 = src->m_10;
    dst->m_28 = src->m_28;
    dst->m_30 = src->m_30;
    dst->m_38 = src->m_38;
    dst->m_40 = src->m_40;
    dst->m_48 = src->m_48;
    dst->m_50 = src->m_50;
    dst->m_58 = src->m_58;
    dst->m_60 = src->m_60;
    int64_t n = src->m_18;
    dst->m_18 = (int32_t)n;
    if (n > 0) {
        Unk_GeoGeom15** geoms = new Unk_GeoGeom15*[n];
        dst->m_20 = (Unk_GeoDescGeom**)geoms;
        for (int64_t i = 0; i < n; i++) {
            geoms[i] = new Unk_GeoGeom15;
            geoms = (Unk_GeoGeom15**)dst->m_20;
            sub_0b60e20(&((const Unk_GeoGeom13*)src->m_20)[i], geoms[i]);
            geoms[i]->m_48 = 0;
        }
    } else {
        dst->m_20 = NULL;
    }
}

// @func 0x00b61290
// Version 14 -> 15: converts section C entries into one new array.
void sub_0b61290(const Unk_GeometryDesc* src, Unk_GeometryDesc* dst)
{
    dst->m_00 = 15;
    dst->m_04 = src->m_04;
    dst->m_08 = src->m_08;
    dst->m_10 = src->m_10;
    int32_t n = src->m_28;
    dst->m_28 = n;
    dst->m_30 = n > 0 ? new Unk_GeoDescInst*[n] : NULL;
    dst->m_38 = src->m_38;
    dst->m_40 = src->m_40;
    dst->m_48 = src->m_48;
    dst->m_50 = src->m_50;
    dst->m_58 = src->m_58;
    dst->m_60 = src->m_60;
    dst->m_18 = src->m_18;
    dst->m_20 = src->m_20;
    if (n <= 0)
        return;

    Unk_GeoInst13** old = (Unk_GeoInst13**)src->m_30;
    Unk_GeoDescInst* insts = new (16u) Unk_GeoDescInst[n];
    for (int64_t i = 0; i < dst->m_28; i++) {
        sub_0b60cc0(&insts[i], old[i]);
        dst->m_30[i] = &insts[i];
    }
}

// @func 0x00b61460
// Version 15 -> 16: section B entries converted into new separately allocated entries.
void sub_0b61460(const Unk_GeometryDesc* src, Unk_GeometryDesc* dst)
{
    dst->m_00 = 16;
    dst->m_04 = src->m_04;
    dst->m_08 = src->m_08;
    dst->m_10 = src->m_10;
    dst->m_28 = src->m_28;
    dst->m_38 = src->m_38;
    dst->m_40 = src->m_40;
    dst->m_48 = src->m_48;
    dst->m_50 = src->m_50;
    dst->m_58 = src->m_58;
    dst->m_60 = src->m_60;
    dst->m_28 = src->m_28;   // stored twice, as compiled
    dst->m_30 = src->m_30;
    int64_t n = src->m_18;
    dst->m_18 = (int32_t)n;
    if (n > 0) {
        dst->m_20 = new Unk_GeoDescGeom*[n];
        for (int64_t i = 0; i < dst->m_18; i++) {
            dst->m_20[i] = new Unk_GeoDescGeom;
            sub_0b60dc0(((Unk_GeoGeom15**)src->m_20)[i], dst->m_20[i]);
        }
    } else {
        dst->m_20 = NULL;
    }
}

// @func 0x00b615b0
// Upgrades *ppDesc to version 16 (into a new description unless it already is) and resolves
// its references.  Versions below 12 assert; an unknown version asserts and leaves the new
// description empty.
void PrepareBinary(Unk_GeometryDesc** ppDesc)
{
    Unk_GeometryDesc* src = *ppDesc;
    RECON_ASSERTF(src->m_00 > 11, "false", GEOMETRY_DESC_FILE, "PrepareBinary", 0x1e8,
                  "Version %d of the binary data is not supported!", (*ppDesc)->m_00);
    src = *ppDesc;
    if (src->m_00 != 16) {
        *ppDesc = new Unk_GeometryDesc;
        // Intermediate versions on the stack, not initialised (every field is written).
        union Unk_GeoDescStorage { uint64_t m_raw[sizeof(Unk_GeometryDesc) / 8]; };
        Unk_GeoDescStorage s13, s14, s15;
        Unk_GeometryDesc& v13 = *(Unk_GeometryDesc*)&s13;
        Unk_GeometryDesc& v14 = *(Unk_GeometryDesc*)&s14;
        Unk_GeometryDesc& v15 = *(Unk_GeometryDesc*)&s15;
        switch (src->m_00) {
        case 12:
            sub_0b60e70(src, &v13);
            sub_0b61120(&v13, &v14);
            sub_0b61290(&v14, &v15);
            sub_0b61460(&v15, *ppDesc);
            break;
        case 13:
            sub_0b61120(src, &v14);
            sub_0b61290(&v14, &v15);
            sub_0b61460(&v15, *ppDesc);
            break;
        case 14:
            sub_0b61290(src, &v15);
            sub_0b61460(&v15, *ppDesc);
            break;
        case 15:
            sub_0b61460(src, *ppDesc);
            break;
        default:
            RECON_ASSERTF(false, NULL, GEOMETRY_DESC_FILE, "PrepareBinary", 0x218,
                          "Unknown version %d detected\n", src->m_00);
            break;
        }
    }
    ResolveReferences(*ppDesc);
}
