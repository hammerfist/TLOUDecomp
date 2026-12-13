// shared/src/common/audio/vox.cpp (TU 16, 0x1e990..0x2ec00, 220 functions).
// Path evidence: unique source-path string in the image. Reconstructing agent: codex-third.

#include <string.h>

#include "compat/stdio.h"
#include "unk/corelib-memory.h"
#include "unk/hash.h" // sub_0c685e0 (FNV-1a 32)
#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"
#include "unk/assert.h"
#include "compat/ctype.h"
#include "unk/common-audio.h"
#include "unk/game-object.h" // Unk_StateRecord, sub_0a802a0
#include "unk/game-tasks.h" // sub_0649970
#include "unk/gamelib-tasks.h" // Unk_TaskNode, g_164a780_obj, sub_0834370, sub_0835930
#include "unk/memory.h" // Unk_SpinLockAcquire / Release
#include "unk/msg.h" // ScopedTempAllocator
#include "unk/ndlib-util.h" // Unk_RandomMother, sub_0c6f940
#include "unk/script.h" // sub_0bc4d50
#include "unk/sfx-process.h" // Unk_1622210, sub_0707190, sub_070d3d0
#include "unk/ndlib-io.h" // PrefetchFile, g_1525260
#include "unk/movie.h" // g_181dc20, sub_0af1550
#include "unk/level.h" // sub_0be8910
#include "unk/startup.h" // IsVoxLineInBank

static char g_001566c30[0x100];
// Volatile retains reset writes while the other accessors remain unreconstructed.
static volatile uint32_t g_001566700;
static volatile uint32_t g_001566704;
static volatile uint64_t g_001566708;
static volatile uint32_t g_001566710;
static volatile uint64_t g_001566718;
static volatile uint32_t g_001566720;
static volatile uint32_t g_001566df0;
static volatile uint32_t g_001566d68; // [V 0x21e29] conditionally increased by the supplied id.
// [V 0x21e1a] sub_0030110 reads the count at +0x680 and 0x68-byte records.
static uint8_t g_001568008[0x684];
U32 s_voxNumCharacters; // [N] assertion text at 0x1ebb8
Unk_VoxCharacter *s_voxCharacterTable; // [N] assertion text at 0x1ebb8

// @func 0x001e990
// Compares at most count bytes through the platform's lowercase table and
// returns only the sign of the first difference.
int sub_001e990(const char *a, const char *b, size_t count)
{
    int16_t lower_a = 0;
    int16_t lower_b = 0;
    if (count != 0) {
        do {
            const uint8_t byte_a = (uint8_t)*a++;
            const uint8_t byte_b = (uint8_t)*b++;
            lower_a = _Getptolower()[byte_a];
            lower_b = _Getptolower()[byte_b];
            if (byte_b == 0 || (uint16_t)lower_a != (uint16_t)lower_b) {
                break;
            }
            --count;
        } while (count != 0);
    }

    const int difference = (int)lower_a - (int)lower_b;
    if (difference < 0) {
        return -1;
    }
    return difference == 0 ? 0 : 1;
}

// @func 0x001ea20
// Returns the first address in a whose following bytes match b case-insensitively.
const char *sub_001ea20(const char *a, const char *b)
{
    const size_t b_length = strlen(b);
    const size_t a_length = strlen(a);
    uint32_t remaining = (uint32_t)a_length - (uint32_t)b_length;
    if ((int32_t)remaining < 0) {
        return 0;
    }
    if (b_length == 0) {
        return a;
    }

    for (;;) {
        int16_t lower_a = 0;
        uint16_t lower_b = 0;
        size_t i = 0;
        for (; i < b_length; ++i) {
            const uint8_t byte_a = (uint8_t)a[i];
            const uint8_t byte_b = (uint8_t)b[i];
            lower_a = _Getptolower()[byte_a];
            lower_b = (uint16_t)_Getptolower()[byte_b];
            if (byte_b == 0 || (uint16_t)lower_a != lower_b) {
                break;
            }
        }

        if (i == b_length || (uint16_t)lower_a == lower_b) {
            return a;
        }
        if (remaining == 0) {
            return 0;
        }
        ++a;
        --remaining;
    }
}

// @func 0x001eb00
// Clears and returns the 256-byte buffer passed as a string to the caller.
char *sub_001eb00(uint32_t unused)
{
    (void)unused;
    memset(g_001566c30, 0, sizeof(g_001566c30));
    return g_001566c30;
}

// @func 0x001eb50
// Searches the shared table while holding its spin lock.
Unk_VoxCharacter *sub_001eb50(U32 characterId)
{
    Unk_SpinLockAcquire(&g_1567840);
    RECON_ASSERT(s_voxNumCharacters == 0 || s_voxCharacterTable != 0,
                 "s_voxNumCharacters == 0 || s_voxCharacterTable != NULL",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "FindCharacterVoxTableNoLock", 0x26a);

    Unk_VoxCharacter *result = 0;
    const U32 count = s_voxNumCharacters;
    for (U32 i = 0; i < count; ++i) {
        Unk_VoxCharacter *entry = (Unk_VoxCharacter *)((uint8_t *)s_voxCharacterTable + ((size_t)i << 5));
        const U32 entryId = *(const U32 *)entry;
        if (VoxTypesMatch(characterId, entryId)) {
            result = entry;
            break;
        }
    }

    Unk_SpinLockRelease(&g_1567840);
    return result;
}

// @func 0x001ec60
// Searches the character table without acquiring its spin lock.
Unk_VoxCharacter *sub_001ec60(U32 characterId)
{
    RECON_ASSERT(s_voxNumCharacters == 0 || s_voxCharacterTable != 0,
                 "s_voxNumCharacters == 0 || s_voxCharacterTable != NULL",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "FindCharacterVoxTableNoLock", 0x26a);

    Unk_VoxCharacter *result = 0;
    if (s_voxNumCharacters != 0) {
        U32 i = 0;
        do {
            const uint8_t *entry = (const uint8_t *)s_voxCharacterTable + ((size_t)i << 5);
            const U32 entryId = *(const U32 *)entry;
            if (VoxTypesMatch(characterId, entryId)) {
                result = (Unk_VoxCharacter *)((uint8_t *)s_voxCharacterTable + ((size_t)i << 5));
                break;
            }
            ++i;
        } while (i < s_voxNumCharacters);
    }
    return result;
}

// @func 0x001ed20
// Tests the special ids and the unordered pairs in the vox-character table.
bool VoxTypesMatch(U32 a, U32 b)
{
    const U32 allTypes = 0x80e056d1;
    if (b == allTypes || a == allTypes || a == b) {
        return true;
    }

    const void *pVoxCharacters = sub_0bc4d50(0x9441df14, g_sidVox, 0);
    if (pVoxCharacters == 0) {
        RECON_ASSERT(false, "allowNull || pVoxCharacters",
                     "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                     "GetVoxCharactersVoiceArray", 0x178);
        RECON_ASSERT(false, "pVoxCharacters",
                     "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                     "VoxTypesMatch", 0x496);
    }

    const U32 count = *(const U32 *)pVoxCharacters;
    const uint8_t *entries = *(const uint8_t *const *)((const uint8_t *)pVoxCharacters + 8) + 0x18;
    U32 first = 0;
    U32 second = 0;
    bool found = false;
    for (U32 i = 0; i < count; ++i) {
        const uint8_t *entry = entries + (size_t)i * 0x30;
        const U32 entryId = *(const U32 *)entry;
        if (entryId == b) {
            first = b;
            second = a;
            found = true;
            break;
        }
        if (entryId == a) {
            first = a;
            second = b;
            found = true;
            break;
        }
    }
    if (!found) {
        return false;
    }

    for (U32 i = 0; i < count; ++i) {
        const uint8_t *entry = entries + (size_t)i * 0x30;
        if (*(const U32 *)entry == first && *(const U32 *)(entry + 8) == second) {
            return true;
        }
    }
    return false;
}

// @func 0x001ee60
// Searches a local record list and falls back to the character's table.
void *sub_001ee60(void *self, U32 id)
{
    const int8_t count = *(const int8_t *)((const uint8_t *)self + 0x17);
    if (count != 0) {
        const uint8_t *entries = *(const uint8_t *const *)((const uint8_t *)self + 0x20);
        if (entries != 0) {
            if (count <= 0) {
                return 0;
            }
            const uint8_t *entry = entries;
            for (int8_t i = 0; i < count; ++i, entry += 0x18) {
                if (VoxTypesMatch(*(const U32 *)entry, id)) {
                    return (void *)entry;
                }
            }
            return 0;
        }
    }

    Unk_VoxCharacter *character = sub_001eb50(id);
    if (character == 0) {
        return 0;
    }
    const U32 key = *(const U32 *)((const uint8_t *)self + 8);
    const Unk_DcHashTable *table = character->field_08;
    return (void *)sub_0bbdbf0(table, key);
}

// @func 0x001eef0
// Searches the registered IGC modules and returns the first matching value.
const void *LookupVoxIgcInfo(U32 id)
{
    RECON_ASSERT(g_sidVoxIgc[0] != 0, "g_sidVoxIgc[0] != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "LookupVoxIgcInfo", 0x2cc);

    const void *result = 0;
    for (int64_t i = 0; i < g_0015678b0; ++i) {
        result = sub_0bc4d50(id, g_sidVoxIgc[i], 0);
        if (result != 0) {
            break;
        }
    }
    return result;
}

// @func 0x001f020
// Searches the base vox module, each IGC module, then the multiplayer module.
const void *LookupVoxInfo(U32 id)
{
    RECON_ASSERT(g_sidVox != 0, "g_sidVox != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "LookupVoxInfo", 0x2f2);
    RECON_ASSERT(g_sidVoxMp != 0, "g_sidVoxMp != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "LookupVoxInfo", 0x2f3);

    const void *result = sub_0bc4d50(id, g_sidVox, 0);
    if (result != 0) {
        return result;
    }

    result = LookupVoxIgcInfo(id);
    if (result != 0) {
        return result;
    }
    return sub_0bc4d50(id, g_sidVoxMp, 0);
}

// @func 0x001efa0
// Lazily caches and searches the module's identifier array.
bool sub_001efa0(U32 id)
{
    if (g_0015678b8 == 0) {
        const uint8_t *info = (const uint8_t *)LookupPointerInModule(0x4c77ba03, 0x64bc6080);
        if (info != 0) {
            const int32_t count = *(const int32_t *)info;
            if (count > 0) {
                g_0015678c0 = count;
                g_0015678b8 = *(U32 *const *)(info + 8);
            }
        }
    }

    const int32_t count = g_0015678c0;
    if (count <= 0) {
        return false;
    }
    for (int64_t i = 0; i < count; ++i) {
        if (g_0015678b8[i] == id) {
            return true;
        }
    }
    return false;
}

// INFERRED: cursor fields follow the stack offsets initialized by sub_001f170.
struct Unk_VoxLookupCursor
{
    const uint8_t *module; // +0x00
    U32 characterId;       // +0x08
    uint8_t hasLocalList;  // +0x0c
    uint8_t pad_0d[3];
    U32 index;             // +0x10
};

void *sub_001f260(Unk_VoxLookupCursor *cursor);

// @func 0x001f170
// Refreshes the cached vox entry for the requested character type.
void sub_001f170(void *self, U32 characterType)
{
    uint8_t *state = (uint8_t *)self;
    if (characterType != 0 && VoxTypesMatch(characterType, *(const U32 *)(state + 0x24))) {
        return;
    }

    memset(state, 0, 0x1c);
    const U32 lookupId = *(const U32 *)(state + 0x1c);
    void *module = (void *)LookupVoxInfo(lookupId);
    if (module == 0 || *(const U32 *)((const uint8_t *)module - 4) != 0xe3825e8d) {
        return;
    }

    const uint8_t *moduleBytes = (const uint8_t *)module;
    Unk_VoxLookupCursor cursor;
    cursor.module = moduleBytes;
    cursor.characterId = *(const U32 *)(state + 0x24);
    cursor.hasLocalList = moduleBytes[0x17] != 0 &&
                          *(const uint64_t *)(moduleBytes + 0x20) != 0;
    cursor.index = 0;

    void *tableResult;
    while ((tableResult = sub_001f260(&cursor)) != 0) {
        const uint8_t *resultBytes = (const uint8_t *)tableResult;
        const int32_t count = *(const int32_t *)(resultBytes + 0x0c);
        const uint8_t *entries = *(const uint8_t *const *)(resultBytes + 0x10);
        if (entries == 0 || count <= 0) {
            continue;
        }

        for (int32_t i = 0; i < count; ++i, entries += 8) {
            if (*(const U32 *)entries == *(const U32 *)(state + 0x20)) {
                *(void **)(state + 0x00) = module;
                *(const uint8_t **)(state + 0x08) = entries;
                *(void **)(state + 0x10) = tableResult;
                *(int32_t *)(state + 0x18) = i;
                return;
            }
        }
    }
}

// @func 0x001f260
// Advances the lookup cursor and returns the next matching entry result.
void *sub_001f260(Unk_VoxLookupCursor *cursor)
{
    if (cursor->hasLocalList != 0) {
        const U32 count = (U32)(int32_t)(int8_t)cursor->module[0x17];
        if (cursor->index >= count) {
            return 0;
        }

        const uint8_t *entries = *(const uint8_t *const *)(cursor->module + 0x20);
        while (cursor->index < count) {
            const U32 index = cursor->index;
            const uint8_t *entry = entries + (size_t)index * 0x18;
            if (VoxTypesMatch(*(const U32 *)entry, cursor->characterId)) {
                cursor->index = index + 1;
                return (void *)entry;
            }
            cursor->index = index + 1;
        }
        return 0;
    }

    const U32 count = s_voxNumCharacters;
    if (cursor->index >= count) {
        return 0;
    }

    while (cursor->index < count) {
        const U32 index = cursor->index;
        const uint8_t *entry = (const uint8_t *)s_voxCharacterTable + (size_t)index * 0x20;
        cursor->index = index + 1;
        if (VoxTypesMatch(cursor->characterId, *(const U32 *)entry)) {
            const Unk_VoxCharacter *character = (const Unk_VoxCharacter *)entry;
            const U32 moduleKey = *(const U32 *)(cursor->module + 8);
            return (void *)sub_0bbdbf0(character->field_08, moduleKey);
        }
    }
    return 0;
}

// @func 0x001f350
// Looks up an id in the optional vox hash table.
U64 sub_001f350(U32 id)
{
    if ((g_001566d40 & 1) != 1) {
        return 0;
    }

    const U32 hash = sub_0c685e0(&id, 4, 0x811c9dc5);
    const U32 bucketIndex = hash % (U32)g_0015667b4;
    Unk_HashTable<U32, void*>::Node **buckets = g_001566778;
    Unk_HashTable<U32, void*>::Node *node = buckets[bucketIndex];
    if (node == 0) {
        return 0;
    }

    while (node->key != id) {
        node = node->next;
        if (node == 0) {
            return 0;
        }
    }

    if (node == buckets[(U32)g_0015667b4]) {
        return 0;
    }
    return (U64)(uintptr_t)node->value;
}

// @func 0x001fa50
// Returns the presence and flag state of the matching optional table value.
U32 sub_001fa50(U32 id)
{
    const U64 value = sub_001f350(id);
    if (value == 0) {
        return 0;
    }
    return *(const uint8_t *)((uintptr_t)value + 0x20) != 0 ? 2 : 1;
}

// @func 0x001faf0
// Resolves the saved process handle, then dispatches vtable slot +0x180.
void sub_001faf0(void)
{
    Process *process = Unk_ProcessFromHandle(g_1567f90.m_pRec, g_1567f90.m_id);
    if (process == 0) {
        return;
    }

    void **vtable = *(void ***)process;
    ((void (*)(Process *))vtable[0x180 / sizeof(void *)])(process);
}

void sub_0022500(void *pMetadata);

// @func 0x001fb80
// Initializes the cached vox module ids, then synchronizes the SFX metadata block.
void sub_001fb80(void)
{
    if (g_0015678b8 == 0) {
        const uint8_t *info = (const uint8_t *)LookupPointerInModule(0x4c77ba03, 0x64bc6080);
        if (info != 0) {
            const int32_t count = *(const int32_t *)info;
            if (count > 0) {
                g_0015678c0 = count;
                g_0015678b8 = *(U32 *const *)(info + 8);
            }
        }
    }
    sub_0022500(g_001567a00);
}

// @func 0x001fbd0
// Tail-dispatches the vox metadata sync with the shared metadata block.
void sub_001fbd0(void)
{
    sub_0022500(g_001567a00);
}

bool sub_0023a10(Process *process, void *pData);
bool sub_0023970(Process *process, void *pData);

// @func 0x001fbe0
// Walks the VoxTree with the vox-process flag callback.
void sub_001fbe0(void)
{
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_120, sub_0023a10, 0);
}

// @func 0x001fc00
// Tail-dispatches another VoxTree walk with the same process callback.
void sub_001fc00(void)
{
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_120, sub_0023a10, 0);
}

// @func 0x001fc20
// Tests the selected character-array fields for the requested id.
bool IsVoxCharacterOrGroup(U32 id, bool testField08, bool testField18)
{
    const uint8_t *characters = (const uint8_t *)sub_0bc4d50(0x9441df14, g_sidVox, 0);
    if (characters == 0) {
        RECON_ASSERT(false, "allowNull || pVoxCharacters",
                     "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                     "GetVoxCharactersVoiceArray", 0x178);
        RECON_ASSERT(false, "pVoxCharacters",
                     "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                     "IsVoxCharacterOrGroup", 0x4c3);
    }

    const U32 count = *(const U32 *)characters;
    if (count == 0) {
        return false;
    }

    const uint8_t *entries = *(const uint8_t *const *)(characters + 8);
    for (U32 i = 0; i < count; ++i) {
        const uint8_t *entry = entries + (size_t)i * 0x30;
        if (testField08 && *(const U32 *)(entry + 8) == id) {
            return true;
        }
        if (testField18 && *(const U32 *)(entry + 0x18) == id) {
            return true;
        }
    }
    return false;
}

// @func 0x001fda0
// Processes queued vox entries for at most the frame's two-millisecond budget.
U32 sub_001fda0(void)
{
    Unk_SpinLockAcquire(&g_1567840);
    if (g_001566d44 == 0) {
        Unk_SpinLockRelease(&g_1567840);
        return 0;
    }

    const float start = (float)__rdtsc();
    const float budget = ((float)g_153d958 * 2.0f) / 1000.0f;
    const float cutoff = start + budget;
    const uint64_t tickLimit = cutoff >= 0x1p63f
                                   ? (uint64_t)((int64_t)(cutoff - 0x1p63f) ^ INT64_MIN)
                                   : (uint64_t)(int64_t)cutoff;

    for (;;) {
        const uint64_t queued = g_0015667d0[0];
        const U32 moduleId = (U32)(queued >> 32);
        ScriptModule *module = sub_0bbb8e0(moduleId);
        if (module != 0) {
            U32 index = g_001566d48;
            const U32 count = (U32)module->m_numEntries;
            while (index < count) {
                const U32 entryIndex = index++;
                g_001566d48 = index;
                const uint8_t *entry = (const uint8_t *)module->m_entries + (size_t)entryIndex * 0x10;
                if (*(const U32 *)(entry + 4) == 0xe3825e8d) {
                    const void *object = *(const void *const *)(entry + 8);
                    if (object != 0 && (((const uint8_t *)object)[0xd] & 1) != 0) {
                        sub_001ffa0(*(const U32 *)entry, (U32)queued, 3);
                        g_001566d48 += 1;
                        if (__rdtsc() > tickLimit) {
                            Unk_SpinLockRelease(&g_1567840);
                            return 0;
                        }
                    }
                }
                index = g_001566d48;
            }
        }

        const U32 previous = g_001566d44;
        const U32 remaining = previous - 1;
        g_001566d48 = 0;
        g_001566d44 = remaining;
        if (remaining == 0) {
            Unk_SpinLockRelease(&g_1567840);
            return 0;
        }
        for (U32 i = 0; i < previous; ++i) {
            g_0015667d0[i] = g_0015667d0[i + 1];
        }
    }
}

// @func 0x001ffa0
// Prefetches missing SFX files discovered in the requested vox tables.
void sub_001ffa0(U32 entryId, U32 characterType, U32 mode)
{
    if (entryId == 0 || g_0015184fc != 0) {
        return;
    }

    const U32 requestedType = characterType != 0 ? characterType : 0x80e056d1;
    U32 time = sub_070d3d0(&g_1622210);
    if (time < 1) {
        time = 1;
    }

    const uint8_t *module = (const uint8_t *)LookupVoxInfo(entryId);
    if (module == 0 || *(const U32 *)(module - 4) != 0xe3825e8d) {
        return;
    }

    Unk_VoxLookupCursor cursor;
    cursor.module = module;
    cursor.characterId = requestedType;
    cursor.hasLocalList = module[0x17] != 0 && *(const uint64_t *)(module + 0x20) != 0;
    cursor.index = 0;

    void *tableResult;
    while ((tableResult = sub_001f260(&cursor)) != 0) {
        uint8_t *result = (uint8_t *)tableResult;
        const U32 previousTime = *(const U32 *)(result + 4);
        if (previousTime != 0 && (int32_t)(time - previousTime) <= 0x15f8f) {
            continue;
        }
        *(U32 *)(result + 4) = time;

        const U32 count = *(const U32 *)(result + 0xc);
        const U32 *ids = *(const U32 *const *)(result + 0x10);
        if (ids == 0 || (int32_t)count <= 0) {
            continue;
        }

        for (U32 i = 0; i < count; ++i) {
            const U32 id = ids[i];
            if (id == 0 || IsVoxLineInBank((int32_t)id)) {
                continue;
            }

            char name[9];
            snprintf(name, sizeof(name), "%X", id);
            char path[0x400];
            U32 outputState = 0;
            const int resultCode = sub_0707190(&g_1622210, path, sizeof(path), name, 4, 0,
                                               (uint64_t)(uintptr_t)&outputState);
            if (resultCode <= 0 && outputState != 0) {
                PrefetchFile(&g_1525260, path, (int)mode, 0, true);
            }
        }
    }
}

// @func 0x0020170
// Adds the id/type pair to the vox cache queue unless it is already present.
void VoxCacheQueueAddCharacterNoLock(U32 id, U32 characterType)
{
    if (g_001566d44 >= 0x80) {
        RECON_ASSERT(false, "s_voxCacheQueueSize < CHARACTER_CACHE_QUEUE_SIZE",
                     "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                     "VoxCacheQueueAddCharacterNoLock", 0x502);
    }

    U32 count = g_001566d44;
    for (U32 i = 0; i < count; ++i) {
        const uint64_t queued = g_0015667d0[i];
        if ((U32)queued == id && (U32)(queued >> 32) == characterType) {
            return;
        }
    }

    g_0015667d0[count] = ((uint64_t)characterType << 32) | id;
    g_001566d44 = count + 1;
}

// @func 0x0020220
// Removes the first matching id/type pair from the vox cache queue.
void sub_0020220(U32 id, U32 characterType)
{
    U32 count = g_001566d44;
    if (count == 0) {
        return;
    }

    U32 index = 0;
    while (index < count) {
        const uint64_t queued = g_0015667d0[index];
        if ((U32)queued == id && (U32)(queued >> 32) == characterType) {
            break;
        }
        ++index;
    }
    if (index == count) {
        return;
    }

    --count;
    for (; index < count; ++index) {
        g_0015667d0[index] = g_0015667d0[index + 1];
    }
    g_001566d44 = count;
}

// @func 0x0020280
// Forwards the vox cache queue update from the frame post-render hook.
U32 sub_0020280(void)
{
    return sub_001fda0();
}

// @func 0x00202a0
// Refreshes the selected vox entry list in the supplied lookup state.
void sub_00202a0(void *pState)
{
    uint8_t *state = (uint8_t *)pState;
    memset(state + 8, 0, 0x10);

    const U32 moduleId = *(const U32 *)(state + 0x1c);
    const uint8_t *module = (const uint8_t *)LookupVoxInfo(moduleId);
    if (module == 0 || *(const U32 *)(module - 4) != 0xe3825e8d) {
        *(void **)state = 0;
        *(void **)(state + 0x10) = 0;
        return;
    }
    *(const uint8_t **)state = module;

    const U32 characterType = *(const U32 *)(state + 0x24);
    const int8_t localCount = (int8_t)module[0x17];
    const uint8_t *localEntries = *(const uint8_t *const *)(module + 0x20);
    if (localCount != 0 && localEntries != 0) {
        if (localCount > 0) {
            for (int32_t i = 0; i < localCount; ++i) {
                const uint8_t *entry = localEntries + (size_t)i * 0x18;
                if (VoxTypesMatch(*(const U32 *)entry, characterType)) {
                    *(const uint8_t **)(state + 0x10) = entry;
                    const int32_t index = *(const int32_t *)(state + 0x18);
                    const uint8_t *items = *(const uint8_t *const *)(entry + 0x10);
                    *(const uint8_t **)(state + 8) =
                        (const uint8_t *)((uintptr_t)items + (intptr_t)index * 8);
                    return;
                }
            }
        }
    } else {
        Unk_VoxCharacter *character = sub_001eb50(characterType);
        if (character != 0) {
            const U32 key = *(const U32 *)(module + 8);
            void *table = sub_0bbdbf0(character->field_08, key);
            if (table != 0) {
                const uint8_t *tableBytes = (const uint8_t *)table;
                *(void **)(state + 0x10) = table;
                const uint8_t *items = *(const uint8_t *const *)(tableBytes + 0x10);
                const int32_t index = *(const int32_t *)(state + 0x18);
                *(const uint8_t **)(state + 8) =
                    (const uint8_t *)((uintptr_t)items + (intptr_t)index * 8);
                return;
            }
        }
    }

    *(void **)(state + 0x10) = 0;
}

// @func 0x0020380
// Initializes the shared VOX registries, process, and script observers once.
void VoxInitialize(void)
{
    if ((g_001566d40 & 1) != 0) {
        return;
    }

    g_001567860 = 0x4eb9055f;
    g_001567864 = 0x71993c4b;
    g_001567870 = 0xfc53fc6b;
    g_0015678b0 = 1;

    const size_t bytesAvailable = (size_t)sub_0c7d010(0x2c);
    const size_t bytesNeeded = sub_001c5b0() + sub_002ec00() + (size_t)sub_0014d30();
    if (bytesAvailable != 0 && bytesNeeded > bytesAvailable) {
        RECON_ASSERTF(bytesAvailable == 0 || bytesNeeded <= bytesAvailable,
                      "bytesAvail == 0 || bytesNeeded <= bytesAvail",
                      "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                      "VoxInitialize", 0xb59,
                      "Insufficient memory to initialize VOX system (needed: %u B, avail: %u B)",
                      (U32)bytesNeeded, (U32)bytesAvailable);
    }

    const size_t allocatorSize = bytesAvailable < 1 ? 1 : bytesAvailable;
    Unk_AllocContext allocatorContext;
    allocatorContext.field_00 = 5;
    void *allocatorMemory = sub_0c811e0(allocatorSize, &allocatorContext);
    alignas(16) uint8_t allocatorStorage[0x100];
    Unk_Allocator *allocator = (Unk_Allocator *)allocatorStorage;
    sub_0c7e9d0(allocator, 0);
    sub_0c7ec20(allocator, allocatorMemory, allocatorSize);
    PushAllocator(allocator, "", 0, "");
    sub_001c620();
    sub_002ec10();
    sub_0014d40();
    PopAllocator();
    sub_0c7ea10(allocator);

    Unk_SpawnInfo_14ed1f0 spawnInfo(0x79c1b7f2, g_1769bb0.field_120);
    spawnInfo.field_48 |= 1;
    sub_0a80bb0(&spawnInfo, 0);

    Process *process = Unk_ProcessFromHandle(g_1567f90.m_pRec, g_1567f90.m_id);
    if (process != 0) {
        sub_00209c0(g_001567a00);
    }

    memset(g_0015678f0, 0, 0x110);
    g_001566770 = 0;
    Unk_AllocContext cacheContext;
    cacheContext.field_00 = 0x1a;
    PushAllocator(&cacheContext, "", 0, "");
    void *largeTableMemory = sub_0c7d290(0x5030, 0x10, "", 0, "");
    if (largeTableMemory != 0) {
        uint8_t *base = (uint8_t *)largeTableMemory;
        g_001566730 = base;
        g_001566738 = base + 0x1010;
        g_001566740 = 0x20;
        g_001566744 = 0x200;
        g_001566748 = base + 0x1010;
        g_001566750 = base + 0x5010;
        g_001566758 = base;
        g_001566760 = base + 0x1000;
        g_00156676c = 0x200;
        *(uint8_t **)(base + 0x1000) = base + 0x5010;
        uint8_t *nodes = base + 0x1010;
        *(uint8_t **)(nodes + 0x4000) = base + 0x5010;
        *(uint8_t **)(nodes + 0x4008) = base + 0x5010;
        for (U32 offset = 0; offset < 0x4000; offset += 0x20) {
            *(uint8_t **)(nodes + offset) = nodes + offset + 0x20;
            *(uint8_t **)(nodes + offset + 8) = nodes + offset - 0x20;
        }
        *(uint8_t **)(nodes + 8) = 0;
        *(uint8_t **)(nodes + 0x3fe0) = 0;
        memset(base, 0, 0x1000);
        g_001566770 = 1;
    }

    g_0015667b8 = 0;
    void *smallTableMemory = sub_0c7d290(0x1430, 0x10, "", 0, "");
    if (smallTableMemory != 0) {
        uint8_t *base = (uint8_t *)smallTableMemory;
        g_001566778 = (Unk_HashTable<U32, void *>::Node **)base;
        g_001566780 = base + 0x410;
        g_001566788 = 0x20;
        g_00156678c = 0x80;
        g_001566790 = base + 0x410;
        g_001566798 = base + 0x1410;
        g_0015667a0 = base;
        g_0015667a8 = base + 0x400;
        g_0015667b4 = 0x80;
        *(uint8_t **)(base + 0x400) = base + 0x1410;
        uint8_t *nodes = base + 0x410;
        *(uint8_t **)(nodes + 0x1000) = base + 0x1410;
        *(uint8_t **)(nodes + 0x1008) = base + 0x1410;
        for (U32 offset = 0; offset < 0x1000; offset += 0x20) {
            *(uint8_t **)(nodes + offset) = nodes + offset + 0x20;
            *(uint8_t **)(nodes + offset + 8) = nodes + offset - 0x20;
        }
        *(uint8_t **)(nodes + 8) = 0;
        *(uint8_t **)(nodes + 0xfe0) = 0;
        memset(base, 0, 0x400);
        g_0015667b8 = 1;
    }
    PopAllocator();

    g_001566d38 = (uint8_t *)sub_0c811e0(0x1000, &cacheContext);
    g_001566d30 = 0;
    g_001566d44 = 0;
    g_001566d48 = 0;
    memset(&g_001566d58, 0, 0x10);
    memset(g_001566d4c, 0, 0x10);

    void *voxObserver = sub_0c81190(0x30, &cacheContext);
    VoxScriptObserver(voxObserver);
    g_0015678e0 = (uint8_t *)voxObserver;
    sub_0bba720((Unk_ScriptObserver *)voxObserver);

    uint8_t *scriptObserver = (uint8_t *)sub_0c81190(0x30, &cacheContext);
    *(void **)(scriptObserver + 8) = 0;
    *(void **)(scriptObserver + 0x10) = 0;
    *(U32 *)(scriptObserver + 0x18) = 0x918e6e5f;
    *(const char **)(scriptObserver + 0x20) = "";
    *(U32 *)(scriptObserver + 0x28) = 0;
    *(void **)scriptObserver = (uint8_t *)0x1474ad0 + 0x10;
    g_0015678e8 = scriptObserver;
    sub_0bba720((Unk_ScriptObserver *)scriptObserver);
    g_001566d40 = 1;
}

// @func 0x0020950
void sub_0020950(void)
{
    Unk_SpawnInfo_14ed1f0 spawnInfo(0x79c1b7f2, g_1769bb0.field_120);
    spawnInfo.field_48 |= 1;
    sub_0a80bb0(&spawnInfo, 0);
}

// @func 0x00209c0
void sub_00209c0(void *metadata)
{
    uint8_t *state = (uint8_t *)metadata;
    Unk_AllocContext context;
    context.field_00 = 0x1a;
    PushAllocator(&context, "", 0, "");

    state[0x48] = 0;
    void *memory = sub_0c7d290(0x1028, 0x10, "", 0, "");
    if (memory != 0) {
        uint8_t *base = (uint8_t *)memory;
        *(void **)(state + 8) = base;
        *(void **)(state + 0x10) = base + 0x410;
        *(U32 *)(state + 0x18) = 0x18;
        *(U32 *)(state + 0x1c) = 0x80;
        *(void **)(state + 0x20) = base + 0x410;
        *(void **)(state + 0x28) = base + 0x1010;
        *(void **)(state + 0x30) = base;
        *(void **)(state + 0x38) = base + 0x400;
        *(U32 *)(state + 0x44) = 0x80;
        *(void **)(base + 0x400) = base + 0x1010;

        uint8_t *nodes = base + 0x410;
        *(void **)(nodes + 0xc00) = *(void **)(base + 0x400);
        *(void **)(nodes + 0xc08) = *(void **)(base + 0x400);
        for (U32 offset = 0; offset < 0xc00; offset += 0x18) {
            *(void **)(nodes + offset) = nodes + offset + 0x18;
            *(void **)(nodes + offset + 8) = nodes + offset - 0x18;
        }
        *(void **)(nodes + 8) = 0;
        *(void **)(nodes + 0xbe8) = 0;
        memset(base, 0, 0x400);
        state[0x48] = 1;
    }

    memset(state + 0x54, 0, 0x300);
    PopAllocator();
}

// @func 0x0020b00
void sub_0020b00(void)
{
    sub_0014f80();
    sub_002ee80();
    sub_001c800();
    sub_0a7f5c0(g_1567f90.m_pRec, g_1567f90.m_id);
    g_1567f90.m_pRec = 0;
    g_1567f90.m_id = 0;
    if ((g_001566d40 & 1) != 0) {
        g_001566d40 = 0;
    }
}

// @func 0x0020b60
void sub_0020b60(void)
{
    sub_0a7f5c0(g_1567f90.m_pRec, g_1567f90.m_id);
    g_1567f90.m_pRec = 0;
    g_1567f90.m_id = 0;
}

void sub_0020bb0(void *metadata);

// @func 0x0020ba0
void sub_0020ba0(void)
{
    sub_0020bb0(g_001567a00);
}

// @func 0x0020bb0
void sub_0020bb0(void *metadata)
{
    (void)metadata;

    Unk_TaskNode *node = sub_0834370(&g_164a780_obj);
    bool found = false;
    while (node != 0) {
        const U32 flags = (U32)node->m_flags88;
        if ((flags & 0x02000000) != 0) {
            found = true;
            break;
        }
        if ((flags & 0x00400000) != 0) {
            found = sub_0649970() != 3;
            break;
        }
        node = sub_0835930(&g_164a780_obj, node);
    }
    g_001566d5f = found;

    node = sub_0834370(&g_164a780_obj);
    found = false;
    while (node != 0) {
        if ((node->m_flags88 & 0x1000) != 0) {
            found = true;
            break;
        }
        node = sub_0835930(&g_164a780_obj, node);
    }
    g_001566d61 = found;

    node = sub_0834370(&g_164a780_obj);
    found = false;
    while (node != 0) {
        if ((node->m_flags88 & 0x0100) != 0) {
            found = true;
            break;
        }
        node = sub_0835930(&g_164a780_obj, node);
    }
    g_001566d60 = found;

    node = sub_0834370(&g_164a780_obj);
    found = false;
    while (node != 0) {
        if ((node->m_flags88 & 0x4000) != 0) {
            found = true;
            break;
        }
        node = sub_0835930(&g_164a780_obj, node);
    }
    g_001566d62 = found;

    node = sub_0834370(&g_164a780_obj);
    found = false;
    while (node != 0) {
        if ((int16_t)node->m_flags88 < 0) {
            found = true;
            break;
        }
        node = sub_0835930(&g_164a780_obj, node);
    }
    g_001566d63 = found;

    node = sub_0834370(&g_164a780_obj);
    found = false;
    while (node != 0) {
        if ((node->m_flags88 & 0x10000) != 0) {
            found = true;
            break;
        }
        node = sub_0835930(&g_164a780_obj, node);
    }
    g_001566d64 = found;

    node = sub_0834370(&g_164a780_obj);
    found = false;
    while (node != 0) {
        if ((node->m_flags88 & 0x80000) != 0) {
            found = true;
            break;
        }
        node = sub_0835930(&g_164a780_obj, node);
    }
    g_001566d65 = found;
    g_001566e00 = 0;
}

void ClearOncePerCombatMemory(void *metadata);
void FillOncePerCombatMemory(void *metadata);
void ClearOncePerGameMemory(void *metadata);
void FillOncePerGameMemory(void *metadata);
void ClearShuffleMemory(void *metadata);
void sub_002df70(void *context, U32 nameId, U32 typeId, U64 value);
// Keep the callback targets out of line, as they are in the original TU.
void sub_002b520(void *entry, U32 mask, U32 expectedType, U32 selector) __attribute__((noinline));

// @func 0x0020db0
void sub_0020db0(void)
{
    ClearOncePerCombatMemory(g_001567a00);
}

// @func 0x0020fe0
void sub_0020fe0(void)
{
    FillOncePerCombatMemory(g_001567a00);
}

// @func 0x0021210
void sub_0021210(void)
{
    ClearOncePerGameMemory(g_001567a00);
}

// @func 0x0021440
void sub_0021440(void)
{
    FillOncePerGameMemory(g_001567a00);
}

// @func 0x0021670
void sub_0021670(void)
{
    void *metadata = g_001567a00;
    ClearOncePerCombatMemory(metadata);
    ClearOncePerGameMemory(metadata);
    ClearShuffleMemory(metadata);
}

// @func 0x0020dc0
void ClearOncePerCombatMemory(void *metadata)
{
    Unk_SpinLockAcquire(&g_1567840);
    RECON_ASSERT(g_001567860 != 0, "g_sidVox != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "ClearOncePerCombatMemory", 0x911);
    RECON_ASSERT(g_001567870 != 0, "g_sidVoxIgc[0] != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "ClearOncePerCombatMemory", 0x912);
    RECON_ASSERT(g_001567864 != 0, "g_sidVoxMp != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "ClearOncePerCombatMemory", 0x913);

    sub_0bbf910(sub_002df70, g_001567860, metadata);
    const U32 igcCount = (U32)g_0015678b0;
    const U32 *igcIds = &g_001567870;
    for (U32 i = 0; i < igcCount; ++i) {
        sub_0bbf910(sub_002df70, igcIds[i], metadata);
    }
    sub_0bbf910(sub_002df70, g_001567864, metadata);

    for (U32 i = 0; i < g_001566d30; ++i) {
        uint8_t *record = *(uint8_t **)(g_001566d38 + (size_t)i * 0x20 + 8);
        const int32_t entryCount = *(int32_t *)record;
        if (entryCount <= 0) {
            continue;
        }
        uint8_t **entries = *(uint8_t ***)(record + 0x10);
        for (int32_t j = 0; j < entryCount; ++j) {
            uint8_t *entry = entries[j];
            if (entry == 0) {
                continue;
            }
            uint8_t *flags = *(uint8_t **)(entry + 0x10);
            if (flags == 0) {
                continue;
            }
            const int32_t flagCount = *(int32_t *)(entry + 0x0c);
            for (int32_t k = 0; k < flagCount; ++k) {
                flags[k * 8 + 7] &= (uint8_t)~0x40;
            }
        }
    }

    Unk_SpinLockRelease(&g_1567840);
}

// @func 0x002df70
void sub_002df70(void *context, U32 nameId, U32 typeId, U64 value)
{
    (void)context;
    if (typeId != 0xe3825e8d) {
        return;
    }
    sub_002b520((void *)(uintptr_t)value, 0x40, 0, 0);
}

// @func 0x002b520
void sub_002b520(void *entry, U32 mask, U32 expectedType, U32 selector)
{
    if (entry == 0) {
        return;
    }

    const uint8_t setBits = (uint8_t)expectedType & 0xe0;
    uint8_t updateMask = (uint8_t)mask;

    if (selector != 0) {
        const int8_t itemCount = *(const int8_t *)((const uint8_t *)entry + 0x17);
        const uint8_t *selected = 0;
        if (itemCount != 0) {
            const uint8_t *items = *(const uint8_t *const *)((const uint8_t *)entry + 0x20);
            if (items != 0) {
                if (itemCount > 0) {
                    for (int32_t i = 0; i < itemCount; ++i) {
                        const uint8_t *item = items + (size_t)i * 0x18;
                        if (VoxTypesMatch(*(const U32 *)item, selector)) {
                            selected = item;
                            break;
                        }
                    }
                }
            } else {
                Unk_VoxCharacter *character = sub_001eb50(selector);
                if (character != 0) {
                    selected = (const uint8_t *)sub_0bbdbf0(
                        character->field_08,
                        *(const U32 *)((const uint8_t *)entry + 8));
                }
            }
        } else {
            Unk_VoxCharacter *character = sub_001eb50(selector);
            if (character != 0) {
                selected = (const uint8_t *)sub_0bbdbf0(
                    character->field_08,
                    *(const U32 *)((const uint8_t *)entry + 8));
            }
        }

        updateMask |= 0x1f;
        updateMask ^= 0xe0;
        if (!VoxTypesMatch(*(const U32 *)selected, selector)) {
            return;
        }
        uint8_t *flags = *(uint8_t **)(selected + 0x10);
        const int32_t flagCount = *(const int32_t *)(selected + 0x0c);
        if (flags == 0 || flagCount <= 0) {
            return;
        }
        for (int32_t i = 0; i < flagCount; ++i) {
            uint8_t *flag = flags + (size_t)i * 8 + 7;
            *flag = (*flag & updateMask) | setBits;
        }
        return;
    }

    const uint8_t *items = *(const uint8_t *const *)((const uint8_t *)entry + 0x20);
    if (items == 0) {
        return;
    }
    const int8_t itemCount = *(const int8_t *)((const uint8_t *)entry + 0x17);
    if (itemCount <= 0) {
        return;
    }
    updateMask |= 0x1f;
    updateMask ^= 0xe0;
    for (int32_t i = 0; i < itemCount; ++i) {
        const uint8_t *item = items + (size_t)i * 0x18;
        uint8_t *flags = *(uint8_t *const *)(item + 0x10);
        const int32_t flagCount = *(const int32_t *)(item + 0x0c);
        if (flags == 0 || flagCount <= 0) {
            continue;
        }
        for (int32_t j = 0; j < flagCount; ++j) {
            uint8_t *flag = flags + (size_t)j * 8 + 7;
            *flag = (*flag & updateMask) | setBits;
        }
    }
}

// @func 0x00216a0
void sub_00216a0(void)
{
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_120, sub_0023970, 0);
    sub_0af1550(&g_181dc20, 0, false, false, 0.0f);
    g_001566718 = 0;
    g_001566708 = 0;
    g_001566704 = 0;
    g_001566700 = 0;
    g_001566df0 = 0;
    g_001566720 = 0;
    g_001566710 = 0;
    typedef float VoxStateChunk __attribute__((vector_size(32)));
    const VoxStateChunk zeros = {0, 0, 0, 0, 0, 0, 0, 0};
    volatile VoxStateChunk *state = (volatile VoxStateChunk *)g_0015678f0;
    *(volatile VoxStateChunk *)((volatile uint8_t *)state + 0xf0) = zeros;
    state[7] = zeros;
    state[6] = zeros;
    state[5] = zeros;
    state[4] = zeros;
    state[3] = zeros;
    state[2] = zeros;
    state[1] = zeros;
    state[0] = zeros;
    ClearOncePerCombatMemory(g_001567a00);
}

// @func 0x0021780
void sub_0021780(void)
{
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_120, sub_0023970, 0);
    g_001566718 = 0;
    g_001566708 = 0;
    g_001566704 = 0;
    g_001566700 = 0;
    g_001566df0 = 0;
    g_001566720 = 0;
    g_001566710 = 0;
    sub_0af1550(&g_181dc20, 0, false, false, 0.0f);
}

// @func 0x0021800
const void *sub_0021800(U32 id)
{
    const void *module = LookupVoxInfo(id);
    if (module == 0 || *(const U32 *)((const uint8_t *)module - 4) != 0xe3825e8d) {
        return 0;
    }
    return module;
}

void CacheCharacterDeathSounds(void *metadata, U32 id);

// @func 0x0021820
void sub_0021820(U32 id)
{
    CacheCharacterDeathSounds(g_001567a00, id);
}

// @func 0x0021a90
void sub_0021a90(U32 entryId, U32 characterType, U32 mode)
{
    Unk_SpinLockAcquire(&g_1567840);
    sub_001ffa0(entryId, characterType, mode);
    Unk_SpinLockRelease(&g_1567840);
}

void CacheBootFiles(void *metadata, U32 flags);

// @func 0x0021b20
void sub_0021b20(void)
{
    CacheBootFiles(g_001567a00, 0);
}

void AdjustGameTime(void *metadata, U32 id);
void sub_002e430(void *ctx, U32 nameId, U32 typeId, U64 value);

// @func 0x0021ce0
void sub_0021ce0(U32 id)
{
    AdjustGameTime(g_001567a00, id);
}

// @func 0x0021cf0
void AdjustGameTime(void *metadata, U32 id)
{
    uint8_t *state = (uint8_t *)metadata;
    Unk_SpinLockAcquire(&g_1567840);

    uint8_t * volatile *slots = *(uint8_t * volatile **)(state + 8);
    uint8_t * volatile *slotEnd = *(uint8_t * volatile **)(state + 0x38);
    uint8_t * volatile *slot = slots;
    if (slot != slotEnd) {
        while (*slot == 0) {
            ++slot;
            if (slot == slotEnd) {
                break;
            }
        }
    }

    uint8_t *current = *slot;
    const int64_t selectedIndex = *(const int32_t *)(state + 0x44);
    uint8_t *selected = slots[selectedIndex];
    while (current != selected) {
        if (current != 0) {
            current = *(uint8_t * volatile *)current;
            if (current != 0) {
                continue;
            }
        }
        current = slot[1];
        ++slot;
    }

    uint8_t *records = *(uint8_t **)(state + 0x20);
    *(uint8_t **)(state + 0x10) = records;
    int32_t recordCount = *(const int32_t *)(state + 0x1c);
    int64_t lastIndex = -1;
    if (recordCount != 0) {
        uint64_t remaining = (uint64_t)(int64_t)recordCount * 0x18;
        uint8_t *record = records + 0x18;
        do {
            *(uint8_t **)(record - 0x18) = record;
            *(uint8_t **)(record - 0x10) = record - 0x30;
            record += 0x18;
            remaining -= 0x18;
        } while (remaining != 0);
        lastIndex = (int64_t)(int32_t)((uint32_t)recordCount - 1);
    }

    *(uint64_t *)(records + 8) = 0;
    *(uint64_t *)(records + lastIndex * 0x18) = 0;
    const uint64_t clearBytes = (uint64_t)(int64_t)*(const int32_t *)(state + 0x44) << 3;
    memset((void *)slots, 0, (size_t)clearBytes);

    sub_0030110(g_001568008, id);
    if (g_001566d68 != 0) {
        g_001566d68 += id;
    }

    RECON_ASSERT(g_001567860 != 0, "g_sidVox != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "AdjustGameTime", 0xa1e);
    RECON_ASSERT(g_001567870 != 0, "g_sidVoxIgc[0] != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "AdjustGameTime", 0xa1f);
    RECON_ASSERT(g_001567864 != 0, "g_sidVoxMp != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "AdjustGameTime", 0xa20);

    sub_0bbf910(sub_002e430, g_001567860, metadata);
    for (int32_t i = 0; i < g_0015678b0; ++i) {
        const U32 moduleId = *(const U32 *)((const uint8_t *)&g_001567870 + (size_t)i * 4);
        sub_0bbf910(sub_002e430, moduleId, metadata);
    }
    sub_0bbf910(sub_002e430, g_001567864, metadata);

    Unk_SpinLockRelease(&g_1567840);
}

// @func 0x0021f90
void sub_0021f90(float seconds)
{
    const uint32_t time = sub_070d3d0(&g_1622210);
    typedef float VoxFloatVector __attribute__((vector_size(16)));
    const VoxFloatVector scaledValue = {seconds * 300.0f, 0, 0, 0};
    const int32_t scaled = __builtin_ia32_cvttss2si(scaledValue);
    const uint32_t candidateBits = (uint32_t)scaled + time - 0x4b0;
    const int32_t candidate = (int32_t)candidateBits;
    const int32_t normalized = candidate == 0 ? 1 : candidate;
    const int32_t current = (int32_t)g_001566d68;
    if (normalized > current) {
        g_001566d68 = (uint32_t)normalized;
    }
}

// @func 0x0021fe0
// Resolves the first id to an NdGameObject and forwards the second through its virtual chain.
void sub_0021fe0(uint32_t objectId, uint32_t valueId)
{
    if (objectId == 0 || valueId == 0) {
        return;
    }

    Process *process = sub_0a7a3d0(&g_1769bb0, objectId);
    if (process == 0) {
        return;
    }

    NdGameObject *object = sub_07dbfd0(process);
    if (object == 0) {
        return;
    }

    void **vtable = *(void ***)object;
    void *next = ((void *(*)(NdGameObject *))vtable[0x370 / sizeof(void *)])(object);
    vtable = *(void ***)next;
    ((void (*)(void *, uint32_t))vtable[0x110 / sizeof(void *)])(next, valueId);
}

// @func 0x0023970
bool sub_0023970(Process *process, void *pData)
{
    (void)pData;
    if (*(const U32 *)((const uint8_t *)process + 0x30) == 0x06981cdd) {
        Unk_BoxedValue p0, p1, p2, p3, result;
        p0.m_value = 0;
        p0.m_type = 0;
        p1.m_value = 0;
        p1.m_type = 0;
        p2.m_value = 0;
        p2.m_type = 0;
        p3.m_value = 0;
        p3.m_type = 0;
        sub_0a71ca0(&result, 0, 0, 0xc3564d6e, process->m_pHandle,
                    process->field_8c, &p0, &p1, &p2, &p3);
    }
    return true;
}

// @func 0x001f600
// Runs the selected Process vtable callback when the object type matches.
bool sub_001f600(Process *process, void *pData)
{
    if (process != 0 && *(const U32 *)((const uint8_t *)process + 0x30) == 0x06981cdd) {
        void **vtable = *(void ***)process;
        ((void (*)(Process *, void *))vtable[0x1f0 / sizeof(void *)])(process, pData);
    }
    return true;
}

// @func 0x001f620
// Bare return; the sole observed caller supplies no explicit arguments.
void sub_001f620(void)
{
}

// @func 0x001f630
// Selects a random variation whose character id matches the requested id.
U32 VoxPickCharacterVariation(U32 id)
{
    const uint8_t *characters = (const uint8_t *)sub_0bc4d50(0x9441df14, g_sidVox, 0);
    if (characters == 0) {
        RECON_ASSERT(false, "allowNull || pVoxCharacters",
                     "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                     "GetVoxCharactersVoiceArray", 0x178);
        RECON_ASSERT(false, "pVoxCharacters",
                     "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                     "VoxPickCharacterVariation", 0x3cf);
    }

    const U32 count = *(const U32 *)characters;
    if (count == 0) {
        return id;
    }

    const uint8_t *entries = *(const uint8_t *const *)(characters + 8) + 0x18;
    U32 matchCount = 0;
    for (U32 i = 0; i < count; ++i) {
        const U32 characterId = *(const U32 *)(entries + (size_t)i * 0x30 + 0x18);
        if (characterId != 0 && characterId == id) {
            ++matchCount;
        }
    }
    if (matchCount == 0) {
        return id;
    }

    ScopedTempAllocator temp("", 0, "");
    U32 *variations = new U32[matchCount];
    U32 nextVariation = 0;
    for (U32 i = 0; i < count; ++i) {
        const uint8_t *entry = entries + (size_t)i * 0x30;
        const U32 characterId = *(const U32 *)(entry + 0x18);
        if (characterId != 0 && characterId == id) {
            variations[nextVariation++] = *(const U32 *)(entry + 8);
        }
    }

    const U32 randomIndex = sub_0c6f870((Unk_RandomMother *)g_001566c18) % matchCount;
    return variations[randomIndex];
}

// @func 0x0020b90
// Bare return; no callers or table references identify a role.
void sub_0020b90(void)
{
}

// @func 0x0022040
// Returns the address of the opaque state block; callers read its byte +0x11.
uint8_t *sub_0022040(void)
{
    return g_001566d4c;
}

// @func 0x0022050
// Holds the shared VOX lock while running the metadata synchronization routine.
void sub_0022050(uint32_t mode)
{
    Unk_SpinLockAcquire(&g_1567840);
    sub_00220d0((uint8_t)mode);
    Unk_SpinLockRelease(&g_1567840);
}

// @func 0x00220d0
// Rebuilds VOX metadata and notifies the observed process tree.
void sub_00220d0(uint8_t unused)
{
    (void)unused;

    uint8_t **table = (uint8_t **)g_001566730;
    uint8_t * volatile *bucket = (uint8_t * volatile *)table;
    uint8_t **bucketEnd = (uint8_t **)g_001566760;
    if (bucket != bucketEnd) {
        for (;;) {
            if (*bucket != 0) {
                break;
            }
            ++bucket;
            if (bucket == bucketEnd) {
                break;
            }
        }
    }

    const int32_t bucketCount = (int32_t)g_00156676c;
    uint8_t *entry = *bucket;
    uint8_t *sentinel = ((uint8_t * volatile *)table)[bucketCount];
    for (;;) {
        if (entry == sentinel) {
            break;
        }
        if (entry != 0) {
            entry = *(uint8_t * volatile *)entry;
            if (entry != 0) {
                continue;
            }
        }
        entry = bucket[1];
        ++bucket;
    }

    uint8_t *records = g_001566748;
    g_001566738 = records;
    int32_t recordCount = (int32_t)g_001566744;
    int64_t terminalOffset = -0x20;
    if (recordCount != 0) {
        uint64_t bytesRemaining = (uint64_t)(int64_t)recordCount << 5;
        uint8_t *cursor = records + 0x20;
        do {
            *(uint8_t **)(cursor - 0x20) = cursor;
            *(uint8_t **)(cursor - 0x18) = cursor - 0x40;
            cursor += 0x20;
            bytesRemaining -= 0x20;
        } while (bytesRemaining != 0);
        const uint32_t terminalIndexBits = (uint32_t)recordCount - 1;
        terminalOffset = (int64_t)(int32_t)terminalIndexBits * 0x20;
    }

    *(uint64_t *)(records + 8) = 0;
    *(uint64_t *)(records + terminalOffset) = 0;
    const size_t bucketBytes = (size_t)(int64_t)bucketCount << 3;
    memset(table, 0, bucketBytes);

    const uint8_t *pModuleArray = (const uint8_t *)sub_0bc4d50(0x0821d111, g_sidVox, 0);
    if (pModuleArray != 0 && *(const uint32_t *)(pModuleArray - 4) == 0x599178c9) {
        const int32_t moduleCount = *(const int32_t *)pModuleArray;
        if (moduleCount > 0) {
            const uint32_t *moduleIds = *(const uint32_t *const *)(pModuleArray + 8);
            for (int32_t i = 0; i < moduleCount; ++i) {
                const uint8_t *pEntry = (const uint8_t *)sub_0bc4d50(moduleIds[i], g_sidVox, 0);
                if (pEntry == 0 || *(const uint32_t *)(pEntry - 4) != 0x12243393) {
                    continue;
                }

                const uint32_t key = *(const uint32_t *)(pEntry + 8);
                const uint32_t hash = sub_0c685e0(&key, 4, 0x811c9dc5);
                const uint32_t bucketIndex = hash % g_00156676c;
                uint64_t *buckets = (uint64_t *)g_001566730;
                uint8_t *node = (uint8_t *)buckets[bucketIndex];
                bool shouldInsert = node == 0;
                if (node != 0) {
                    while (node != 0 && *(const uint32_t *)(node + 0x10) != key) {
                        node = *(uint8_t **)node;
                    }
                    if (node == 0) {
                        shouldInsert = true;
                    } else if (node == (uint8_t *)buckets[(int32_t)g_00156676c] ||
                               *(const uint64_t *)(node + 0x18) == 0) {
                        shouldInsert = true;
                    }
                }

                if (shouldInsert && g_001566738 != 0) {
                    const void *pValue = pEntry;
                    sub_002e770(&g_001566730, key, &pValue, 0);
                }
            }
        }
    }

    SyncVoxVoice();
    sub_00301d0(g_001568008, 0);
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_120, sub_0022310, 0);
}

// @func 0x0022310
// Refreshes the VOX lookup block for matching process types.
bool sub_0022310(Process *process, void *pData)
{
    if (*(const uint32_t *)((const uint8_t *)process + 0x30) == 0x06981cdd) {
        const uint32_t characterType = sub_0be8910((uint32_t)(uintptr_t)pData);
        sub_001f170((uint8_t *)process + 0x3a0, characterType);
    }
    return true;
}

// @func 0x0022350
// Clears the shared VOX state block and walks the current process tree.
void sub_0022350(void)
{
    sub_00301d0(g_001568008, 0);
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_120, sub_0022310, 0);
}

// @func 0x0022380
// Clears the shared VOX state block and tail-calls the same process walk.
void sub_0022380(void)
{
    sub_00301d0(g_001568008, 0);
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_120, sub_0022310, 0);
}

// @func 0x00223b0
// Clamps the selector to 0..2 and returns its 0x80-byte metadata record field.
uint8_t *sub_00223b0(int32_t index)
{
    if (index < 0) {
        index = 0;
    } else if (index > 2) {
        index = 2;
    }
    return g_001567a00 + (size_t)index * 0x80 + 0x354;
}

// @func 0x00223e0
// Clamps two indices and returns a 0x80-byte VOX metadata record field.
uint8_t *sub_00223e0(int32_t firstIndex, int32_t secondIndex)
{
    if (firstIndex < 0) {
        firstIndex = 0;
    } else if (firstIndex > 1) {
        firstIndex = 1;
    }
    if (secondIndex < 0) {
        secondIndex = 0;
    } else if (secondIndex > 2) {
        secondIndex = 2;
    }
    return g_001567a00 + ((size_t)firstIndex * 3 + (size_t)secondIndex) * 0x80 + 0x54;
}

// @func 0x0022430
// Locks VOX metadata while clearing its shared state and walking processes.
void sub_0022430(void)
{
    Unk_SpinLockAcquire(&g_1567840);
    sub_00301d0(g_001568008, 0);
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_120, sub_0022310, 0);
    Unk_SpinLockRelease(&g_1567840);
}

// @func 0x00224c0
// Clears the shared VOX state block and tail-calls the process walk.
void sub_00224c0(void)
{
    sub_00301d0(g_001568008, 0);
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_120, sub_0022310, 0);
}

// @func 0x00224f0
// Tail-dispatches metadata synchronization with the shared VOX block.
void sub_00224f0(void)
{
    sub_0022500(g_001567a00);
}

// @func 0x0020290
// Tail thunk that seeds the state block with seed 0.
void sub_0020290(void)
{
    sub_0c6f940((Unk_RandomMother *)g_001566c18, 0);
}

// @func 0x0023130
// Returns the dword at 0x1566d58; its role is unresolved.
uint32_t sub_0023130(void)
{
    return g_001566d58;
}

// @func 0x00231b0
// Requests the VoxManager Active state using its state record.
bool sub_00231b0(Process *p)
{
    return sub_0a802a0(p, &g_001567f70);
}

// @func 0x0027290
// Returns true from a shared vtable slot; the slot's role is unresolved.
bool sub_0027290(void *self)
{
    (void)self;
    return true;
}

// @func 0x00231f0
// Forwards the Process relocation virtual to the base implementation.
void sub_00231f0(Process *self, I64 delta, uintptr_t lo, uintptr_t hi)
{
    self->Process::vf_10(delta, lo, hi);
}

// @func 0x00280d0
// Returns the dword stored at receiver offset +0x280.
uint32_t sub_00280d0(const void *self)
{
    return *(const uint32_t *)((const uint8_t *)self + 0x280);
}

// @func 0x00282e0
// Returns the address at receiver offset +0x88.
void *sub_00282e0(void *self)
{
    return (uint8_t *)self + 0x88;
}

// @func 0x00294b0
// Returns the dword stored at receiver offset +0x29c.
uint32_t sub_00294b0(const void *self)
{
    return *(const uint32_t *)((const uint8_t *)self + 0x29c);
}

// @func 0x0029590
// Returns the dword stored at receiver offset +0x2a0.
uint32_t sub_0029590(const void *self)
{
    return *(const uint32_t *)((const uint8_t *)self + 0x2a0);
}

// @func 0x002cf80
// Stores the supplied dword at receiver offset +0x2ac.
void sub_002cf80(void *self, uint32_t value)
{
    *(uint32_t *)((uint8_t *)self + 0x2ac) = value;
}

// @func 0x002d550
// Bare return referenced by vtable slot 0x1474a90; role unresolved.
void sub_002d550(void *self)
{
    (void)self;
}

// @func 0x002d560
// Tail thunk to the inferred scalar deallocator; vtable slot 0x1474a98.
void sub_002d560(void *self)
{
    sub_0c81050(self);
}

// @func 0x002de70
// Bare return shared by multiple vtables; exact slot role unresolved.
void sub_002de70(void *self)
{
    (void)self;
}

// @func 0x002de80
// Bare return shared by multiple vtables; exact slot role unresolved.
void sub_002de80(void *self)
{
    (void)self;
}

// @func 0x002de90
// Tail thunk to the inferred scalar deallocator.
void sub_002de90(void *self)
{
    sub_0c81050(self);
}

// @func 0x002e490
// Bare return shared by many vtables; exact slot role unresolved.
void sub_002e490(void *self)
{
    (void)self;
}
