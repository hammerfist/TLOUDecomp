// Reconstruction of TU 1390 (0xbeee90..0xbef4b7, 9 functions).
// No source-path string; placed among ndlib/util by neighbour interpolation.
//
// A small set of level objects (Unk_LevelSet in unk/ndlib-util.h): a primary level
// plus up to 16 others, with lookups in each level's material table (level +0x178,
// searched by sub_0afe0f0 of ndlib/render/interface/material-table.cpp) and by the
// level lookup sub_079d540 (gamelib/level/level.cpp).  All names are placeholders.

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/ndlib-util.h"

// Level view: only the material table pointer is used here.
struct Unk_Level1390 {
    uint8_t            pad_000[0x178];
    Unk_MaterialTable *materials;   // +0x178 [V] 0xbef1c0
};

// gamelib/level/level.cpp (TU 773).  State field +0x30 in [7, 8].
bool sub_079bb70(void *level);
// gamelib/level/level.cpp (TU 773).  UNRESOLVED: roles of the result and *out.
void *sub_079d540(void *level, uint32_t id, void **out);
// material-table.cpp (TU 1294): index of the entry with this id, or -1.
uint32_t sub_0afe0f0(Unk_MaterialTable *table, uint32_t id);

static inline Unk_MaterialTableEntry *EntryAt(Unk_MaterialTable *t, uint32_t i)
{
    return (Unk_MaterialTableEntry *)((char *)t->entries + (uint64_t)i * 0x28);
}

// @func 0x00beee90 sym=_ZL11sub_0beee90PcmPKcz

// @func 0x00beef50 sym=_ZL11sub_0beef50PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0beee90, sub_0beef50)

// @func 0x00bef070
// Clears the set (0x8d bytes: everything up to and including the dirty flag).
void sub_0bef070(Unk_LevelSet *set)
{
    memset(set, 0, 0x8d);
}

// @func 0x00bef090
// Adds a level: as the primary one when `primary` is set, otherwise appended to the
// list unless already present (no capacity check).  Marks the set dirty, also when
// the primary level is unchanged.
void sub_0bef090(Unk_LevelSet *set, void *level, bool primary)
{
    if (level == NULL)
        return;
    if (primary) {
        if (set->primary != level)
            set->primary = level;
    } else {
        for (uint32_t i = 0; i < set->count; ++i) {
            if (set->levels[i] == level)
                return;
        }
        set->levels[set->count++] = level;
    }
    set->dirty = true;
}

// @func 0x00bef0f0
// Drops every level whose state test (sub_079bb70) fails, the list by swap-with-last.
// Returns whether the set changed since the last call (the dirty flag is consumed).
bool sub_0bef0f0(Unk_LevelSet *set)
{
    bool changed = set->dirty;
    set->dirty = false;
    if (set->primary != NULL && !sub_079bb70(set->primary)) {
        changed = true;
        set->primary = NULL;
    }
    for (uint32_t i = 0; i < set->count; ++i) {
        if (!sub_079bb70(set->levels[i])) {
            changed = true;
            set->levels[i] = set->levels[--set->count];
            --i;
        }
    }
    return changed;
}

static inline Unk_MaterialTableEntry *FindMaterial(void *level, uint32_t id)
{
    Unk_MaterialTable *t = ((Unk_Level1390 *)level)->materials;
    if (t == NULL)
        return NULL;
    uint32_t i = sub_0afe0f0(t, id);
    if (i == 0xffffffffu)
        return NULL;
    return EntryAt(t, i);
}

// @func 0x00bef190
// Finds the material entry `id`, primary level first.  *outLevel (optional) receives
// the level searched last: when nothing is found that is the last list entry, or the
// primary level when the list is empty (reproduced as compiled).
bool sub_0bef190(Unk_LevelSet *set, uint32_t id, void **outLevel, Unk_MaterialTableEntry **outEntry)
{
    Unk_MaterialTableEntry *entry = NULL;
    void *level = set->primary;
    if (level == NULL || (entry = FindMaterial(level, id)) == NULL) {
        entry = NULL;
        for (uint32_t i = 0; i < set->count; ++i) {
            level = set->levels[i];
            if (level != NULL && (entry = FindMaterial(level, id)) != NULL)
                break;
        }
    }
    *outEntry = entry;
    if (outLevel)
        *outLevel = level;
    return entry != NULL;
}

// @func 0x00bef2a0
// Looks `id` up with sub_079d540 in the primary level, then (only while *outB is
// still null) in each list level until a non-null result.
bool sub_0bef2a0(Unk_LevelSet *set, uint32_t id, void **outLevel, void **outB, void **outResult)
{
    *outLevel = NULL;
    *outB = NULL;
    *outResult = NULL;
    void *level = set->primary;
    *outLevel = level;
    if (level != NULL)
        *outResult = sub_079d540(level, id, outB);
    if (*outB == NULL) {
        for (uint32_t i = 0; i < set->count; ++i) {
            level = set->levels[i];
            *outLevel = level;
            if (level != NULL)
                *outResult = sub_079d540(level, id, outB);
            if (*outResult != NULL)
                break;
        }
    }
    return *outResult != NULL;
}

// @func 0x00bef370
// Calls fn(level, ctx) for every list level, then for the primary level (tail call).
void sub_0bef370(Unk_LevelSet *set, void (*fn)(void *, void *), void *ctx)
{
    for (uint32_t i = 0; i < set->count; ++i)
        fn(set->levels[i], ctx);
    if (set->primary != NULL)
        fn(set->primary, ctx);
}

// @func 0x00bef3d0
// Calls fn(level, entry, ctx) for every material entry of every list level, then of
// the primary level.  List levels and their tables are not null-checked.
void sub_0bef3d0(Unk_LevelSet *set, void (*fn)(void *, Unk_MaterialTableEntry *, void *), void *ctx)
{
    for (uint32_t i = 0; i < set->count; ++i) {
        void *level = set->levels[i];
        for (uint32_t j = 0; j < ((Unk_Level1390 *)level)->materials->count; ++j)
            fn(level, EntryAt(((Unk_Level1390 *)level)->materials, j), ctx);
    }
    // set->primary is re-read on every iteration (0xbef494).
    if (set->primary != NULL) {
        for (uint32_t j = 0; j < ((Unk_Level1390 *)set->primary)->materials->count; ++j)
            fn(set->primary, EntryAt(((Unk_Level1390 *)set->primary)->materials, j), ctx);
    }
}
