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

// .bss module IDs initialized at 0x20380. OnModuleImported checks the 16-entry
// bound, and the count follows the array at 0x15678b0.
U32 g_sidVox;         // 0x1567860
U32 g_sidVoxMp;       // 0x1567864
U32 g_sidVoxIgc[16];  // 0x1567870
// Address-based declaration used by tension.cpp and TU 77.
extern U32 g_1567860 __attribute__((alias("g_sidVox")));

static char g_001566c30[0x100];
// Volatile retains reset writes while the other accessors remain unreconstructed.
static uint32_t g_001566700;
static uint32_t g_001566704;
static volatile uint64_t g_001566708;
static volatile uint32_t g_001566710;
static volatile uint64_t g_001566718;
static volatile uint32_t g_001566720;
static float g_001566df0; // [V 0x23882] passed as the float argument
// The objects below are addressed directly (no GOT load), so they are private to this TU.
static Unk_HashTable<U32, void*> g_1566730; // [V 0x20655..0x206a1]
static Unk_HashTable<U32, void*> g_1566778; // [V 0x20749..0x207b3, 0x1f38a]
static uint64_t g_0015667d0[128]; // [V 0x1fed7] queued module/entry pairs; size up to 0x1566bd0
static uint32_t g_001566d30; // [V 0x2087d] initialized to zero.
static uint8_t* g_001566d38; // [V 0x20876] allocated vox cache memory.
static bool g_001566d40; // [V 0x1f358] gates the second table; tested as a bool
static U32 g_001566d44; // [V 0x1fdfc] pending-work count.
static U32 g_001566d48; // [V 0x1fef2] queue/module-entry cursor.
// Cleared as one block at start-up. Sizes INFERRED from the offsets that are used.
struct Unk_VoxStats {
    U32 m_00[3];
    U32 m_0c;     // +0x0c [V 0x23130] dword returned to sub_064a4b0
    U8  m_10[12]; // +0x10; +0x13..+0x19 are task-graph scan results [V 0x20c0c..0x20d8d]
};
static Unk_VoxStats g_1566d4c;
static bool g_001566e00; // [V 0x20d93] cleared after the task-graph scans.
static uint32_t g_001566d68; // [V 0x21e29] conditionally increased by the supplied id.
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
    // A nonzero type that does not match leaves the cache as it is [V 0x1f190..0x1f192].
    if (characterType != 0 && !VoxTypesMatch(characterType, *(const U32 *)(state + 0x24))) {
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
    const U32 characterId = *(const U32 *)(state + 0x24);   // Q14: read before the first store
    cursor.module = moduleBytes;
    cursor.characterId = characterId;
    cursor.hasLocalList = moduleBytes[0x17] != 0 &&
                          *(const uint64_t *)(moduleBytes + 0x20) != 0;
    cursor.index = 0;

    void *tableResult;
    while ((tableResult = sub_001f260(&cursor)) != 0) {
        const uint8_t *resultBytes = (const uint8_t *)tableResult;
        const uint8_t *entries = *(const uint8_t *const *)(resultBytes + 0x10);
        if (entries == 0) {
            continue;
        }

        // The count is read after the pointer test and compared as 64 bits [V 0x1f209, 0x1f22b].
        const int64_t count = *(const int32_t *)(resultBytes + 0x0c);
        for (int64_t i = 0; i < count; ++i, entries += 8) {
            if (*(const U32 *)entries == *(const U32 *)(state + 0x20)) {
                *(void **)(state + 0x00) = module;
                *(const uint8_t **)(state + 0x08) = entries;
                *(void **)(state + 0x10) = tableResult;
                *(int32_t *)(state + 0x18) = (int32_t)i;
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

static void* find16(Unk_HashTable<U32, void*>& table, U32 id);

// @func 0x001f350
// Looks up an id in the optional vox hash table.
U64 sub_001f350(U32 id)
{
    if (!g_001566d40) return 0;
    return (U64)find16(g_1566778, id);
}

// @func 0x001fa50
// Returns the presence and flag state of the matching optional table value.
U32 sub_001fa50(U32 id)
{
    // Q14: the lookup is written here too; a call to sub_001f350 leaves a second zero block.
    if (!g_001566d40) return 0;
    auto* entry = (const U8*)find16(g_1566778, id);
    return entry ? (entry[0x20] ? 2 : 1) : 0;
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
// Returns nothing: rax at the ret is only the lock word left by the release xchg.
void sub_001fda0(void)
{
    Unk_SpinLockAcquire(&g_1567840);
    if (g_001566d44 == 0) {
        Unk_SpinLockRelease(&g_1567840);
        return;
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
                            return;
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
            return;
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
void sub_0020280(void)
{
    sub_001fda0();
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
    if (g_001566d40) {
        return;
    }

    g_sidVox = 0x4eb9055f;
    g_sidVoxMp = 0x71993c4b;
    g_sidVoxIgc[0] = 0xfc53fc6b;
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
    g_1566730.m_initialized = false;
    Unk_AllocContext cacheContext;
    cacheContext.field_00 = 0x1a;
    PushAllocator(&cacheContext, "", 0, "");
    void *largeTableMemory = sub_0c7d290(0x5030, 0x10, "", 0, "");
    if (largeTableMemory != 0) {
        uint8_t *base = (uint8_t *)largeTableMemory;
        typedef Unk_HashTable<U32, void *>::Node Node;
        g_1566730.m_buckets = (Node **)base;
        g_1566730.m_pDeadList = (Node *)(base + 0x1010);
        g_1566730.m_nodeSize = 0x20;
        g_1566730.m_numNodes = 0x200;
        g_1566730.m_pNodes = (Node *)(base + 0x1010);
        g_1566730.m_pNodesEnd = (Node *)(base + 0x5010);
        g_1566730.m_pMemory = base;
        g_1566730.m_pBucketsEnd = (Node **)(base + 0x1000);
        g_1566730.m_numBuckets = 0x200;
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
        g_1566730.m_initialized = true;
    }

    g_1566778.m_initialized = false;
    void *smallTableMemory = sub_0c7d290(0x1430, 0x10, "", 0, "");
    if (smallTableMemory != 0) {
        uint8_t *base = (uint8_t *)smallTableMemory;
        typedef Unk_HashTable<U32, void *>::Node Node;
        g_1566778.m_buckets = (Node **)base;
        g_1566778.m_pDeadList = (Node *)(base + 0x410);
        g_1566778.m_nodeSize = 0x20;
        g_1566778.m_numNodes = 0x80;
        g_1566778.m_pNodes = (Node *)(base + 0x410);
        g_1566778.m_pNodesEnd = (Node *)(base + 0x1410);
        g_1566778.m_pMemory = base;
        g_1566778.m_pBucketsEnd = (Node **)(base + 0x400);
        g_1566778.m_numBuckets = 0x80;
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
        g_1566778.m_initialized = true;
    }
    PopAllocator();

    g_001566d38 = (uint8_t *)sub_0c811e0(0x1000, &cacheContext);
    g_001566d30 = 0;
    g_001566d44 = 0;
    g_001566d48 = 0;
    memset(&g_1566d4c, 0, sizeof g_1566d4c);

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
    *(void **)scriptObserver = vt_01474ad0 + 2;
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
    sub_0014f80(g_1565d90);
    sub_002ee80();
    sub_001c800();
    sub_0a7f5c0(g_1567f90.m_pRec, g_1567f90.m_id);
    g_1567f90.m_pRec = 0;
    g_1567f90.m_id = 0;
    if (g_001566d40) {
        g_001566d40 = false;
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
    g_1566d4c.m_10[3] = found;

    node = sub_0834370(&g_164a780_obj);
    found = false;
    while (node != 0) {
        if ((node->m_flags88 & 0x1000) != 0) {
            found = true;
            break;
        }
        node = sub_0835930(&g_164a780_obj, node);
    }
    g_1566d4c.m_10[5] = found;

    node = sub_0834370(&g_164a780_obj);
    found = false;
    while (node != 0) {
        if ((node->m_flags88 & 0x0100) != 0) {
            found = true;
            break;
        }
        node = sub_0835930(&g_164a780_obj, node);
    }
    g_1566d4c.m_10[4] = found;

    node = sub_0834370(&g_164a780_obj);
    found = false;
    while (node != 0) {
        if ((node->m_flags88 & 0x4000) != 0) {
            found = true;
            break;
        }
        node = sub_0835930(&g_164a780_obj, node);
    }
    g_1566d4c.m_10[6] = found;

    node = sub_0834370(&g_164a780_obj);
    found = false;
    while (node != 0) {
        if ((int16_t)node->m_flags88 < 0) {
            found = true;
            break;
        }
        node = sub_0835930(&g_164a780_obj, node);
    }
    g_1566d4c.m_10[7] = found;

    node = sub_0834370(&g_164a780_obj);
    found = false;
    while (node != 0) {
        if ((node->m_flags88 & 0x10000) != 0) {
            found = true;
            break;
        }
        node = sub_0835930(&g_164a780_obj, node);
    }
    g_1566d4c.m_10[8] = found;

    node = sub_0834370(&g_164a780_obj);
    found = false;
    while (node != 0) {
        if ((node->m_flags88 & 0x80000) != 0) {
            found = true;
            break;
        }
        node = sub_0835930(&g_164a780_obj, node);
    }
    g_1566d4c.m_10[9] = found;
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
    RECON_ASSERT(g_sidVox != 0, "g_sidVox != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "ClearOncePerCombatMemory", 0x911);
    RECON_ASSERT(g_sidVoxIgc[0] != 0, "g_sidVoxIgc[0] != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "ClearOncePerCombatMemory", 0x912);
    RECON_ASSERT(g_sidVoxMp != 0, "g_sidVoxMp != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "ClearOncePerCombatMemory", 0x913);

    sub_0bbf910(sub_002df70, g_sidVox, metadata);
    const U32 igcCount = (U32)g_0015678b0;
    const U32 *igcIds = g_sidVoxIgc;
    for (U32 i = 0; i < igcCount; ++i) {
        sub_0bbf910(sub_002df70, igcIds[i], metadata);
    }
    sub_0bbf910(sub_002df70, g_sidVoxMp, metadata);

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
        // Argument order as at 0x2b5f6..0x2b615: selector in edi, the selected item's id in esi.
        if (!VoxTypesMatch(selector, *(const U32 *)selected)) {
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
    g_001566718 = 0;
    g_001566708 = 0;
    g_001566704 = 0;
    g_001566700 = 0;
    g_001566df0 = 0;
    g_001566720 = 0;
    g_001566710 = 0;
    sub_0af1550(&g_181dc20, 0, 0.0f, false, false);
    memset(g_0015678f0, 0, 0x110);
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
    sub_0af1550(&g_181dc20, 0, 0.0f, false, false);
}

// @func 0x0021800
const void *sub_0021800(U32 id)
{
    const void *module = LookupVoxInfo(id);
    if (module != 0 && *(const U32 *)((const uint8_t *)module - 4) == 0xe3825e8d)
        return module;
    return 0;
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

    RECON_ASSERT(g_sidVox != 0, "g_sidVox != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "AdjustGameTime", 0xa1e);
    RECON_ASSERT(g_sidVoxIgc[0] != 0, "g_sidVoxIgc[0] != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "AdjustGameTime", 0xa1f);
    RECON_ASSERT(g_sidVoxMp != 0, "g_sidVoxMp != INVALID_STRING_ID",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp",
                 "AdjustGameTime", 0xa20);

    sub_0bbf910(sub_002e430, g_sidVox, metadata);
    for (int32_t i = 0; i < g_0015678b0; ++i) {
        const U32 moduleId = g_sidVoxIgc[i];
        sub_0bbf910(sub_002e430, moduleId, metadata);
    }
    sub_0bbf910(sub_002e430, g_sidVoxMp, metadata);

    Unk_SpinLockRelease(&g_1567840);
}

// @func 0x0021f90
void sub_0021f90(float seconds)
{
    const uint32_t time = sub_070d3d0(&g_1622210);
    typedef float VoxFloatVector __attribute__((vector_size(16)));
    const VoxFloatVector scaledValue = {seconds * 300.0f, 0, 0, 0};
#if __has_builtin(__builtin_ia32_cvttss2si)
    const int32_t scaled = __builtin_ia32_cvttss2si(scaledValue);
#else
    const int32_t scaled = scaledValue[0] >= -2147483648.f && scaledValue[0] < 2147483648.f
        ? (int32_t)scaledValue[0] : (int32_t)0x80000000u;
#endif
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
        // Q14: the handle and id are read before the four empty values are filled, type first
        // [V 0x23985..0x239d8].
        auto *handle = process->m_pHandle;
        const U32 id = process->field_8c;
        Unk_BoxedValue p0, p1, p2, p3, result;
        p0.m_type = 0;
        p0.m_value = 0;
        p1.m_type = 0;
        p1.m_value = 0;
        p2.m_type = 0;
        p2.m_value = 0;
        p3.m_type = 0;
        p3.m_value = 0;
        sub_0a71ca0(&result, 0, 0, 0xc3564d6e, handle, id, &p0, &p1, &p2, &p3);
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
    return (uint8_t *)&g_1566d4c;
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

    uint8_t **table = (uint8_t **)g_1566730.m_buckets;
    uint8_t * volatile *bucket = (uint8_t * volatile *)table;
    uint8_t **bucketEnd = (uint8_t **)g_1566730.m_pBucketsEnd;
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

    const int32_t bucketCount = (int32_t)g_1566730.m_numBuckets;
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

    uint8_t *records = (uint8_t *)g_1566730.m_pNodes;
    g_1566730.m_pDeadList = g_1566730.m_pNodes;
    int32_t recordCount = g_1566730.m_numNodes;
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
                const uint32_t bucketIndex = hash % g_1566730.m_numBuckets;
                uint64_t *buckets = (uint64_t *)g_1566730.m_buckets;
                uint8_t *node = (uint8_t *)buckets[bucketIndex];
                bool shouldInsert = node == 0;
                if (node != 0) {
                    while (node != 0 && *(const uint32_t *)(node + 0x10) != key) {
                        node = *(uint8_t **)node;
                    }
                    if (node == 0) {
                        shouldInsert = true;
                    } else if (node == (uint8_t *)buckets[(int32_t)g_1566730.m_numBuckets] ||
                               *(const uint64_t *)(node + 0x18) == 0) {
                        shouldInsert = true;
                    }
                }

                if (shouldInsert && g_1566730.m_pDeadList != 0) {
                    const void *pValue = pEntry;
                    sub_002e770(&g_1566730, key, &pValue, 0);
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
        sub_001f170((uint8_t *)process + 0x3a0, sub_0be8910((uintptr_t)pData));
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
    return g_1566d4c.m_0c;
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

#include "unk/audio-16.h"


// @func 0x00023a10
bool sub_0023a10(Process* p,void*) {
    if (at16<U32>(p,0x30)==0x6981cdd && !(at16<U8>(p,0x428)&2)) at16<U8>(p,0x428)|=4;
    return true;
}

// @func 0x00027560
bool sub_0027560(void* v) { return at16<U8>(v,0x320)&8; }

// @func 0x00027570
bool sub_0027570(void* v) { return at16<U8>(v,0x320)&16; }

// @func 0x00027580
bool sub_0027580(void* v) { return at16<U8>(v,0x320)&128; }

// @func 0x00027590
bool sub_0027590(void* v) { return at16<U8>(v,0x320)&64; }

// @func 0x000275a0
Unk_ProcessHandle sub_00275a0(void* v) { return at16<Unk_ProcessHandle>(v,0x18); }

// @func 0x00028690
void sub_0028690(void* v) {
    at16<U32>(v,0x2a8)=0;
    call16<void>(v,0x168);
}

// @func 0x0002c930
void sub_002c930(void* v) {
    auto& id=at16<U32>(v,0x2a8);
    if (id && !(at16<U8>(v,0x320)&0x20)) {
        call16<void>(v,0x160,id);
        id=0;
    }
}
// Empty observer slot in the shipped build (ret).

// @func 0x0002de60
void sub_002de60(void*) {}

// @func 0x0002def0
bool WalkRelocateMeshAudioConfig(Process* p,void* relocation) {
    if (auto* object=sub_07dbfd0(p)) {
        RECON_ASSERT(relocation,"pReloInfo",kVoxFile16,"WalkRelocateMeshAudioConfig",0xb27);
        if (auto* config=at16<void*>(object,0x160)) {
            auto* values=(U64*)relocation;
            // Slot +8 is loaded before the arguments (0x2df4b).
            auto fn=(void(*)(void*,U64,U64,U64))at16<void**>(config)[1];
            fn(config,values[0],values[1],values[2]);
        }
    }
    return true;
}

// @func 0x0002dea0
void sub_002dea0(void*,U32 id,U32,U64 delta,U64 low,U64 high) {
    if (at16<U32>(at16<void*>(&g_1524a70),0x2f90)==id) {
        // The original keeps the three words in an 8-aligned slot: an aggregate wrapping the
        // array (a bare 24-byte array would be 16-aligned).
        struct { U64 v[3]; } info={{delta,low,high}};
        sub_0a7a750(&g_1769bb0,g_1769bb0.field_a0,WalkRelocateMeshAudioConfig,info.v);
    }
}

// @func 0x0002e4a0
void sub_002e4a0(void* s) { call16<void>(at16<void*>(s,8),0x188); }

// @func 0x0002e430
void sub_002e430(void*,U32,U32 type,U64 value) {
    if (type!=0xe3825e8d || !value) return;
    // Q14: count and row pointer are locals, read once before the loop.
    const I32 count=at16<signed char>((void*)value,0x17);
    void* rows=at16<void*>((void*)value,0x20);
    for (I32 i=0;i<count;i++)
        at16<U32>(rows,4+i*24)=0;
}

static void checkModules16(const char* function,U32 line,bool mpFirst=false) {
    RECON_ASSERT(g_sidVox,"g_sidVox != INVALID_STRING_ID",kVoxFile16,function,line);
    if (mpFirst) RECON_ASSERT(g_sidVoxMp,"g_sidVoxMp != INVALID_STRING_ID",kVoxFile16,function,line+1);
    RECON_ASSERT(g_sidVoxIgc[0],"g_sidVoxIgc[0] != INVALID_STRING_ID",kVoxFile16,function,line+1+mpFirst);
    if (!mpFirst) RECON_ASSERT(g_sidVoxMp,"g_sidVoxMp != INVALID_STRING_ID",kVoxFile16,function,line+2);
}
static void visitSymbols16(Unk_ScriptSymbolFn fn,void* ctx,bool mp=true) {
    sub_0bbf910(fn,g_sidVox,ctx);
    for (I32 i=0;i<g_0015678b0;i++) sub_0bbf910(fn,g_sidVoxIgc[i],ctx);
    if (mp) sub_0bbf910(fn,g_sidVoxMp,ctx);
}
static void memory16(void* ctx,Unk_ScriptSymbolFn fn,const char* function,U32 line,U8 clear,U8 set) {
    Unk_SpinLockAcquire(&g_1567840);
    checkModules16(function,line);
    visitSymbols16(fn,ctx);
    for (U32 i=0;i<g_001566d30;i++) {
        auto* record=at16<U8*>(g_001566d38,32*i+8);
        for (I32 j=0;j<at16<I32>(record);j++) {
            auto* entry=at16<U8**>(record,16)[j];
            if (!entry) continue;
            auto* flags=at16<U8*>(entry,16);
            if (!flags) continue;
            for (I32 k=0;k<at16<I32>(entry,12);k++) {
                U8& f=flags[k*8+7];
                f=(f&~clear)|set;
            }
        }
    }
    Unk_SpinLockRelease(&g_1567840);
}

// @func 0x0002df90
void sub_002df90(void*,U32,U32 type,U64 value) {
    if (type==0xe3825e8d) sub_002b520((void*)value,0,0x40,0);
}

// @func 0x00020ff0
void FillOncePerCombatMemory(void* metadata) {
    memory16(metadata,sub_002df90,"FillOncePerCombatMemory",0x925,0,0x40);
}

// @func 0x0002dfb0
void sub_002dfb0(void*,U32,U32 type,U64 value) {
    if (type==0xe3825e8d) sub_002b520((void*)value,0x80,0,0);
}

// @func 0x00021220
void ClearOncePerGameMemory(void* metadata) {
    memory16(metadata,sub_002dfb0,"ClearOncePerGameMemory",0x939,0x80,0);
}

// @func 0x0002dfd0
void sub_002dfd0(void*,U32,U32 type,U64 value) {
    if (type==0xe3825e8d) sub_002b520((void*)value,0,0x80,0);
}

// @func 0x00021450
void FillOncePerGameMemory(void* metadata) {
    memory16(metadata,sub_002dfd0,"FillOncePerGameMemory",0x94d,0,0x80);
}

// @func 0x0002e210
void sub_002e210(void*,U32,U32 type,U64 value) {
    if (type==0xe3825e8d) sub_002b520((void*)value,0x20,0,0);
}

// @func 0x0002dff0
void ClearShuffleMemory(void* metadata) {
    memory16(metadata,sub_002e210,"ClearShuffleMemory",0x961,0x20,0);
}


// @func 0x0002e270
TimeMap16::Iter sub_002e270(TimeMap16* table,U32 id,const U32* data,U32 mode) {
    return table->Insert(id,*data,mode);
}

// @func 0x0002e5f0
Map16::Iter sub_002e5f0(Map16* table,U32 id,void* const* data,U32 mode) {
    return table->Insert(id,*data,mode);
}

// @func 0x0002e770
void* sub_002e770(void* table,U32 id,const void* data,U32 mode) {
    return ((Map16*)table)->Insert(id,at16<void*>(data),mode).bucket;
}

// @func 0x0002e230
void sub_002e230(void* ctx,U32 id,U32 type,U64 value) {
    auto* entry=(U8*)value;
    if (type==0xe3825e8d && entry && (entry[13]&1) && (entry[20]==16 || at16<U32>(entry,8)==0x1ed5888f))
        sub_001ffa0(id,at16<U32>(ctx,4),3);
}

// @func 0x0002e3f0
void sub_002e3f0(void* ctx,U32 id,U32 type,U64 value) {
    if (type==0xe3825e8d && value && (at16<U8>((void*)value,13)&1))
        sub_001ffa0(id,sub_0be8910((U64)ctx),3);
}

// @func 0x00021b30
void CacheBootFiles(void* metadata,U32 flags) {
    Unk_SpinLockAcquire(&g_1567840);
    checkModules16("CacheBootFiles",0x99c,true);
    // The Vox and MP symbols get the zero-extended flags as context (edx from [rbp-0x30]), the IGC
    // symbols get metadata (rdi kept in r13). Mixed contexts as in the original.
    void* ctx=(void*)(U64)flags;
    sub_0bbf910(sub_002e3f0,g_sidVox,ctx);
    for (I32 i=0;i<g_0015678b0;i++) sub_0bbf910(sub_002e3f0,g_sidVoxIgc[i],metadata);
    if (g_1566d6c) sub_0bbf910(sub_002e3f0,g_sidVoxMp,ctx);
    Unk_SpinLockRelease(&g_1567840);
}

// @func 0x00021830
void CacheCharacterDeathSounds(void* metadata,U32 id) {
    Unk_SpinLockAcquire(&g_1567840);
    if (id) {
        checkModules16("CacheCharacterDeathSounds",0x9d4);
        U32 now=sub_070d3d0(&g_1622210);
        auto& table=at16<TimeMap16>(metadata,8);
        auto* node=table.Find(id).node;
        bool update=true;
        if (node!=table.EndNode()) {
            if ((I32)(now-node->value)<90000) update=false;
            else node->value=now;
        } else if (table.m_pDeadList) sub_002e270(&table,id,&now,0);
        else {
            at16<bool>(metadata,0x50)=true;
            update=false;
        }
        if (update) {
            at16<U32>(metadata,4)=id;
            visitSymbols16(sub_002e230,metadata);
        }
    }
    Unk_SpinLockRelease(&g_1567840);
}

static void module16(U32 seed,const char* name,bool load) {
    U32 id=sub_0be8610(seed,name,true);
    if (!sub_0bbb760(id)) return;
    if (load) {
        Unk_AllocContext context;
        context.field_00=0x12;
        sub_0bbe000(id,&context);
    } else sub_0bbe3d0(id,false);
}

// @func 0x00022be0
// Q14: the load path of module16 is written out twice; the original keeps the first block's
// context in the higher stack slot, which the inlined helper reverses.
void sub_0022be0(const char* name,bool mpOnly) {
    if (!mpOnly) {
        U32 id=sub_0be8610(0x4b48644b,name,true);
        if (sub_0bbb760(id)) {
            Unk_AllocContext context;
            context.field_00=0x12;
            sub_0bbe000(id,&context);
        }
    }
    if (g_1566d6c) {
        U32 id=sub_0be8610(0x98516383,name,true);
        if (sub_0bbb760(id)) {
            Unk_AllocContext context;
            context.field_00=0x12;
            sub_0bbe000(id,&context);
        }
    }
}

// Q14: the body of 0x22c70 is an inline helper, so that sub_0022a80 gets it inline
// [V 0x22af2..0x22b4c].
static inline void unloadModules16(const char* name,bool mpOnly) {
    if (!mpOnly) module16(0x4b48644b,name,false);
    if (g_1566d6c) module16(0x98516383,name,false);
}

// @func 0x00022c70
void sub_0022c70(const char* name,bool mpOnly) { unloadModules16(name,mpOnly); }
static void* find16(Map16& table,U32 id) {
    auto* node=table.Find(id).node;
    return node==table.EndNode() ? nullptr : node->value;
}

// @func 0x00022a80
void sub_0022a80(U32 id,bool mpOnly) {
    if (auto* entry=find16(g_1566730,id))
        unloadModules16(at16<const char*>(entry,16),mpOnly);
}

// @func 0x00022b60
void sub_0022b60(U32 id,bool mpOnly) {
    if (auto* entry=find16(g_1566730,id))
        sub_0022be0(at16<const char*>(entry,16),mpOnly);
}

// @func 0x00022cf0
bool sub_0022cf0(void* item,I32 op) {
    auto& flags=at16<U32>(at16<void*>(item,0x50),0x24);
    bool state=flags&1;
    if (op==4) {
        state=!state;
        flags^=1;
    } else if (op==7) sub_0a28a30(&g_172e1b0,state);
    else if (op==6) {
        auto* input=g_172e3b8;   // Q14: read once for both calls
        if (sub_0be7470(input)) {
            bool enabled=sub_0be7bb0(input)!=0;
            if (enabled!=state) {
                state=enabled;
                flags^=1;
            }
        }
    }
    return state;
}

static U8* searchLine16(const void* table,U32 id,U32 stride,const char* function,U32 line) {
    if (!table || !at16<void*>(table,8)) return nullptr;
    auto* rows=at16<U8*>(table,8);
    I32 lo=0,hi=at16<I32>(table)-1;
    while (lo<hi) {
        I32 mid=(lo+hi)>>1;
        RECON_ASSERT(mid<hi,"iMid < iMax",kVoxFile16,function,line);
        if (at16<I32>(rows,stride*mid)<(I32)id) lo=mid+1;
        else hi=mid;
    }
    return lo==hi && at16<U32>(rows,stride*lo)==id ? rows+stride*lo : nullptr;
}

// @func 0x00022d90
char* VoxGetLineDebugName(U32 id) {
    static char g_1566d70[128];
    auto* table=sub_0bc4d50(0xdcd400c7,0x534c02f3,nullptr);
    auto* entry=id ? searchLine16(table,id,16,"VoxGetLineDebugName",0xe6e) : nullptr;
    if (entry) {
        auto* name=at16<const char*>(entry,8);
        snprintf(g_1566d70,128,"%s",name ? name : "");
    } else snprintf(g_1566d70,128,"vox line %d (#x%x)",id,id);
    g_1566d70[127]=0;
    return g_1566d70;
}

// @func 0x00022ec0
I32 sub_0022ec0(U32 id) {
    auto* info=(const U8*)LookupVoxInfo(id);
    if (!info || at16<U32>(info-4)!=0xe3825e8d) return 0;
    I32 count=at16<signed char>(info,0x17);
    auto* row=at16<U8*>(info,0x20);
    if (!count || !row) {
        auto* character=sub_001eb50(0x80e056d1);
        if (!character) return 0;
        row=(U8*)sub_0bbdbf0(at16<Unk_DcHashTable*>(character,8),at16<U32>(info,8));
    } else {
        I32 i=0;
        while (i<count && !VoxTypesMatch(at16<U32>(row),0x80e056d1)) { ++i; row+=24; }
        if (i>=count) return 0;
    }
    if (!row || !at16<void*>(row,16) || at16<I32>(row,12)!=1) return 0;
    return *at16<I32*>(row,16);
}

// @func 0x00022f90
bool IsVoxLineInBank(U32 id) {
    RECON_ASSERT(g_sidVox,"g_sidVox != INVALID_STRING_ID",kVoxFile16,"IsVoxLineInBank",0xec6);
    auto* table=sub_0bc4d50(0xa757927f,g_sidVox,nullptr);
    return searchLine16(table,id,4,"IsVoxLineInBank",0xed6)!=nullptr;
}

// @func 0x00023090
U32 sub_0023090(const char* text) {
    if (!text || !*text) return 0;
    while (*text && (_Getpctype()[(signed char)*text]&0x144)) ++text;
    for (U32 i=0;text[i];i++) if (i>=8 || !(_Getpctype()[(signed char)text[i]]&1)) return 0;
    return (U32)strtol(text,nullptr,16);
}


// @func 0x00024170
void sub_0024170(void* request) {
    at16<I32>(request)=-1;
    memset((U8*)request+8,0,20);
    memset((U8*)request+32,0,20);
}

// @func 0x00024350
void sub_0024350(void* request) {
    at16<I32>(request)=-1;
    memset((U8*)request+8,0,20);
    memset((U8*)request+32,0,25);
}
static void copyFacts16(FactDictionary*& dst,const FactDictionary* facts,U32 line,const char* message) {
    dst=nullptr;
    U64 count=facts->m_count;
    if (!count) return;
    Unk_AllocContext ctx={};
    at16<U64>(&ctx)=0x41;
    dst=(FactDictionary*)sub_0c81190(sizeof(*dst),&ctx);
    memset(dst,0,sizeof(*dst));
    auto* entries=(FactEntry*)sub_0c811e0(count>~0ull/24 ? ~0ull : count*24,&ctx);
    for (U64 i=0;i<count;i++) {
        at16<U64>(entries+i,8)=0;
        at16<U32>(entries+i,20)=0;
    }
    RECON_ASSERTF(dst && entries,line==0x109c ? "pFacts && aFactsMem" : "m_pContextFacts && aFactsMem",kVoxFile16,"DeepCopyFacts",line,"%s",message);
    if (!entries || !dst) return;
    dst->m_entries=entries;
    dst->m_capacity=count;
    dst->m_count=0;
    if (dst==facts) return;
    RECON_ASSERT(count>=facts->m_count,"m_capacity >= other.m_count","../../shared/src\\corelib/containers/map-array.h","Copy",0xaa);
    dst->m_count=count<facts->m_count ? count : facts->m_count;
    memcpy(entries,facts->m_entries,24*dst->m_count);
}

// @func 0x000241a0
void sub_00241a0(void* request,const FactDictionary* facts) {
    copyFacts16(at16<FactDictionary*>(request,32),facts,0x10bd,
        "RequestedDialog::DeepCopyFacts(): Out of memory in kAllocVoxRequest");
}

// @func 0x00024380
void sub_0024380(void* request,const void* facts) {
    if (!facts) at16<void*>(request,40)=nullptr;
    else copyFacts16(at16<FactDictionary*>(request,40),(const FactDictionary*)facts,0x10dd,
        "RequestedNextDialog::DeepCopyFacts(): Out of memory in kAllocVoxRequest");
}

struct Unk_VoxQueue { U8 m_bytes[0xa0d]; };

// Q14: cleared by assigning an empty value; the memset is then a plain call [V 0x2454b].
// @func 0x00024540
void sub_0024540(void* queue) { *(Unk_VoxQueue*)queue=Unk_VoxQueue(); }

static Process* resolve16(const Unk_ProcessHandle& h) {
    auto* p=h.m_pRec && h.m_id ? h.m_pRec->m_pProcess : nullptr;
    return p && p->field_8c==h.m_id ? p : nullptr;
}

// @func 0x00024560
void sub_0024560(void* queue,void* request) {
    auto* q=(Queue16*)queue;
    if (!g_1622008[19]) g_1567820.Lock();
    RECON_ASSERTF(!q->processing,"!m_processing",kVoxFile16,"Enqueue",0x10f7,
        "Whoa! Someone tried to add more vox requests while we were processing them! Tell Jason.");
    RECON_ASSERTF(q->count<64,"m_count < kMaxRequestsPerFrame",kVoxFile16,"Enqueue",0x10f9,
        "More than %d vox lines requested on a single character in a single frame! Please increase kMaxRequestsPerFrame.",64);
    q->requests[q->count++]=request;
    if (g_1567820.m_owner) g_1567820.Unlock();
}

// @func 0x00024710
void Enqueue(Queue16* q,const PreRoll16* request) {
    if (!g_1622008[19]) g_1567820.Lock();
    if (request->id && resolve16(request->handle)) {
        RECON_ASSERTF(!q->processing,"!m_processing",kVoxFile16,"Enqueue",0x1106,
            "Whoa! Someone tried to add more vox pre-roll requests while we were processing them! Tell Jason.");
        RECON_ASSERT((U32)q->end<64,"m_iPreRollEnd >= 0 && m_iPreRollEnd < kMaxPreRollRequestsPerFrame",
            kVoxFile16,"Enqueue",0x1107);
        memcpy(&q->ring[q->end],request,28);
        q->end=(q->end+1)%64;
    }
    if (g_1567820.m_owner) g_1567820.Unlock();
}

static Process* access16(void* v,U32 offset) {
    auto& h=at16<Unk_ProcessHandle>(v,offset);
    return Unk_ProcessFromHandle(h);
}
static void clearHandle16(void* v,U32 offset) {
    auto& h=at16<Unk_ProcessHandle>(v,offset);
    h.m_pRec=nullptr;
    h.m_id=0;
}
static void killVoice16(void* v) {
    auto& h=at16<Unk_ProcessHandle>(v,8);
    sub_0a7f5c0(h.m_pRec,h.m_id);
    clearHandle16(v,8);
}

// @func 0x000269d0
void sub_00269d0(void* v) {
    auto* owner=access16(v,0x28);
    killVoice16(v);
    auto* queued=(U8*)v+0x98;
    RECON_ASSERTF(at16<U32>(v,0x280) || !resolve16(at16<Unk_ProcessHandle>(queued)),
        "m_queuedVoxEvent.m_voxId != INVALID_STRING_ID || !m_queuedVoxEvent.m_hSsObserver.HandleValid()",
        kVoxFile16,"StopVoxNoLock",0x14d4,"It shouldn't be possible to have an observer to a invalid queued voxId!");
    // Q14: the id is named first, so that its load is shared with the assert [V 0x26b09..0x26b16].
    if (at16<U32>(v,0x280) && owner) call16<void>(owner,0x30);
    sub_0023e00(queued,true);
}

// @func 0x00026990
void sub_0026990(void* v) {
    call16<void>(v,0x158);
    sub_00269d0(v);
    sub_0023e00((U8*)v+0x98,true);
}

// @func 0x00026b40
void sub_0026b40(void* v) {
    at16<void**>(v)=vt_14748f8+2;
    at16<ConversationHandle>(v,0xa8).~ConversationHandle();
    at16<ConversationHandle>(v,0x88).~ConversationHandle();
    destroyBase16(v);
}

// @func 0x00026b80
void sub_0026b80(void* v) {
    sub_0026b40(v);
    ::operator delete(v);
}

// @func 0x00026bd0
Process* sub_0026bd0(void* v) { Guard16 lock; return access16(v,8); }

// @func 0x00026d10
Process* sub_0026d10(void* v) { return access16(v,8); }

// @func 0x000275b0
Process* sub_00275b0(void* v) { Guard16 lock; return access16(v,0x78); }

// @func 0x00027700
void sub_0027700(void* v) {
    if (auto* p=access16(v,0x78)) {
        sub_0a7f5b0(p);
        clearHandle16(v,0x78);
    }
}
static void setFlag16(void* v,U8 mask,bool state) {
    auto& flags=at16<U8>(v,0x320);
    flags=(state ? mask : 0)|(flags&~mask);
}

// @func 0x000277a0
void sub_00277a0(void* v,bool on) { Guard16 lock; setFlag16(v,16,on); }

// @func 0x00027880
void sub_0027880(void* v,bool on) { Guard16 lock; setFlag16(v,128,on); }
static U8* record16(const ConversationHandle* h) {
    auto* r=at16<U8*>(h);
    U32 id=at16<U32>(h,8);
    return r && id && at16<U32>(r,4)==id ? r : nullptr;
}

// @func 0x00027960
bool sub_0027960(void* v,U32 id) {
    Guard16 lock;
    auto* r=record16(&at16<ConversationHandle>(v,0x88));
    return r && (r[0x5e]&4) && at16<U32>(r)==id;
}
struct Recent16 { U32 key,selector,time; };
struct History16 { I32 start,end,count; Recent16* entries; I32 capacity; };

// @func 0x00027a70
void sub_0027a70(void* v,const ConversationHandle* h) {
    Guard16 lock;
    auto* r=record16(h);
    if (!r || !(r[0x5e]&4)) return;
    auto& history=at16<History16>(v,0x2d0);
    U32 now=at16<U32>(at16<void*>(&g_1524a70,0x18),0x58);
    if (history.count==history.capacity) {
        --history.count;
        if (++history.start>=history.capacity) history.start-=history.capacity;
    }
    ++history.count;
    auto& entry=history.entries[history.end];
    if (++history.end==history.capacity) history.end=0;
    entry={at16<U32>(r),at16<U32>(r,8),now};
}
static void* snapshot16(void* v) {
    auto* p=resolve16(at16<Unk_ProcessHandle>(v,8));
    if (!p || !p->field_80 || !sub_0a73a90((ProcessSnapshot*)p->field_80)) return nullptr;
    U32 type=at16<U32>(sub_001bbb0(),0x14);
    auto* snapshot=p->field_80;
    if (!snapshot || !(at16<U64>(at16<void*>(snapshot,8),32+(type/64)*8)&(1ull<<(type%64)))) return nullptr;
    return snapshot;
}

// @func 0x00027c00
U64 sub_0027c00(void* v) {
    auto* s=snapshot16(v);
    return s ? at16<U64>(s,0xe8) : 0;
}

// @func 0x00027de0
U64 sub_0027de0(void* v) {
    auto* s=snapshot16(v);
    return s ? at16<U64>(s,0xf0) : 0;
}

// @func 0x00027c90
U64 sub_0027c90(void* v) { Guard16 lock; return sub_0027de0(v); }

// @func 0x00027fb0
U32 sub_0027fb0(void* v) {
    auto* s=snapshot16(v);
    return s ? at16<U32>(s,0x104) : 0;
}

// @func 0x00027e70
U32 sub_0027e70(void* v) { Guard16 lock; return sub_0027fb0(v); }

// @func 0x00028040
I32 sub_0028040(void* v) {
    auto* s=snapshot16(v);
    return s ? at16<signed char>(s,0x110) : -1;
}

// @func 0x000280e0
Unk_LipsyncFrame sub_00280e0(void* v) {
    Unk_ProcessHandle h;
    {
        Guard16 lock;
        h=at16<Unk_ProcessHandle>(v,8);
        if (!call16<bool>(v,0xe0)) return {~0u,{}};
    }
    return GetLipsyncArticulation(h.m_pRec,h.m_id);
}

// @func 0x00028200
const ConversationHandle* sub_0028200(void* v) {
    Guard16 lock;
    return &at16<ConversationHandle>(v,0x88);
}

// @func 0x000283d0
void sub_00283d0(void* v,const ConversationHandle* h) {
    auto& current=at16<ConversationHandle>(v,0x88);
    if (at16<void*>(&current)==at16<void*>(h)) return;
    auto* owner=(NdGameObject*)access16(v,0x28);
    auto* old=record16(&current);
    auto* next=record16(h);
    if (old && at16<U32>(old) && (old[0x5e]&2)) {
        Unk_BoxedValue args[4]={};
        args[0].m_type=3;
        args[0].m_value=at16<U32>(old);
        bool changing=next && at16<U32>(next);
        if (changing) {
            args[1].m_type=3;
            args[1].m_value=at16<U32>(h,8);
        }
        args[1+changing].m_type=3;
        args[1+changing].m_value=owner ? at16<U32>(owner,0xa8) : 0;
        sub_0777390(&g_1642b90,changing ? 0x39d970ec : 0xe05c30f7,args,args+1,args+2,args+3);
    }
    if (owner && record16(&current)) current.sub_06fd440(owner);
    current=*h;
    if (owner && record16(&current)) current.AddSpeaker(owner,false);
}

// @func 0x000282f0
void sub_00282f0(void* v,const ConversationHandle* h) { Guard16 lock; sub_00283d0(v,h); }

// @func 0x000286b0
void sub_00286b0(void* v,float seconds) {
    Guard16 lock;
    if (auto* p=access16(v,0x28)) at16<U32>(v,0x70)=at16<U32>(at16<void*>(p,0xb0),16)+(I32)(seconds*300.f);
}

// @func 0x00028820
void sub_0028820(void* v) { Guard16 lock; sub_00269d0(v); }

// @func 0x000289d0
void sub_00289d0(void* v,const ConversationHandle* h) {
    auto* p=access16(v,8);
    if (!p) return;
    auto* r=record16(h);
    auto* info=at16<void*>(p,0x3a0);
    if (r && info && at16<void*>(r,16)) {
        U32 flags=at16<U32>(info,12);
        U8 incoming=at16<U8>(at16<void*>(r,16),14);
        if (((flags&0x800000) && (incoming&128) && at16<U32>(p,0x3bc)!=at16<U32>(r,12)) ||
            ((flags&0x10000) && (incoming&1))) {
            Unk_BoxedValue result,args[4]={};
            args[0].m_type=6;
            args[0].m_value=at16<U32>(g_1629fa8,0x4c);
            sub_0a71ca0(&result,nullptr,0,0x20cd8c3,p->m_pHandle,p->field_8c,args,args+1,args+2,args+3);
        }
    }
    setVoxConversation16(p,h);
    sub_0a7f5b0(p);
    clearHandle16(v,8);
}

// @func 0x000288f0
void sub_00288f0(void* v,const ConversationHandle* h) { Guard16 lock; sub_00289d0(v,h); }

// @func 0x00028d10
void sub_0028d10(void* v,Unk_ProcessHandleRec* rec,U32 id) {
    call16<void>(v,0x158);
    killVoice16(v);
    auto& owner=at16<Unk_ProcessHandle>(v,0x28);
    owner.m_pRec=rec;
    owner.m_id=id;
    if (auto* p=access16(v,0x28)) setFlag16(v,4,g_1645f10.sub_07ce520(at16<U8>(p,0x178),sub_0062b50(0)));
}

// @func 0x00028e00
void sub_0028e00(void* v,U32 id) {
    U32 character=VoxPickCharacterVariation(id);
    if (at16<U32>(v,0x29c)!=character) {
        at16<U32>(v,0x29c)=character;
        at16<U32>(v,0x3c)=0;   // UNRESOLVED: two dword stores in the original; ours merge into one qword
        at16<U32>(v,0x38)=0;
    }
    at16<U32>(v,0x298)=0;
    setFlag16(v,8,false);
    CacheCharacterDeathSounds(g_001567a00,character);
}

// @func 0x00028ba0
void sub_0028ba0(void* v,Unk_ProcessHandleRec* rec,U32 id,U32 character) {
    sub_0028d10(v,rec,id);
    auto* p=Unk_ProcessFromHandle(rec,id);
    if (p && !character && call16<U32>(p,0x260)==0xb049fcfc) character=0xb049fcfc;
    if (character) sub_0028e00(v,character);
    else call16<void>(v,0x48,p);
    setFlag16(v,64,p && g_1645f10.sub_07ce250(at16<U8>(p,0x178))==0x2d591c30);
}

// @func 0x00028e60
void sub_0028e60(void* v,I64 delta,U64 low,U64 high) {
    Guard16 lock;
    auto& a=at16<U64>(v,0xe0);
    auto& b=at16<U64>(v,0x2e0);
    if (a && a>=low && a<high) a+=delta;
    if (b && b>=low && b<high) b+=delta;
}

// @func 0x00028f80
Unk_ProcessHandle sub_0028f80(void* v) { Guard16 lock; return at16<Unk_ProcessHandle>(v,0x28); }

// @func 0x00029060
void sub_0029060(void* v,U32 id) { Guard16 lock; sub_0028e00(v,id); }


// @func 0x00023a30
bool sub_0023a30(Process* p,void* data) {
    if (at16<U32>(p,0x30)==0x6981cdd) {
        auto* relocation=(U32*)data;
        U32 offsets[]={0x3b0,0x3a0,0x3a8,0x420};
        for (auto off:offsets) {
            U64& addr=at16<U64>(p,off);
            if (addr && addr>=relocation[1] && addr<relocation[2]) addr+=(I32)relocation[0];
        }
    }
    return true;
}

// @func 0x00023ae0
void* sub_0023ae0(Character* object,U32 force) {
    auto* p=(Process*)object;
    auto* actor=sub_07be670(p);
    auto* character=sub_00ed3e0(p);
    if (!p || (at16<U8>(p,0x40)&4)) return nullptr;
    if (!(U8)force && ((actor && call16<bool>(actor,0x6c0)) ||
                      (character && at16<I16>(character,0x3b8)<0))) return nullptr;
    auto* controller=call16<void*>(p,0x370);
    RECON_ASSERTF(call16<bool>(controller,0x100),"base.IsVoxController()",kVoxFile16,"GetVoxController",0x1054,
        "Conversation '%s' dlg '%s' was played on a speaker who is either dead or not a legit Character!",
        // The two ids are fetched, but the text gets empty names [V 0x23b9c..0x23bbc].
        (sub_0017bd0(g_1565d90),""),(sub_0017be0(g_1565d90),""));
    return controller;
}

// @func 0x00023c10
void* sub_0023c10(Character* object,bool force) { return sub_0023ae0(object,force); }

static void initializeOptions16(void* options) {
    clearHandle16(options,0);
    new ((U8*)options+16) ConversationHandle();
    memset((U8*)options+32,0,16);
    at16<float>(options,0x30)=3.402823466e+38f;   // FLT_MAX
    at16<float>(options,0x34)=3.402823466e+38f;
    at16<I32>(options,0x38)=-1;
    at16<I32>(options,0x3c)=-1;
    at16<U8>(options,0x40)=0;
}

// @func 0x00023c20
void sub_0023c20(void* q) {
    initializeOptions16(q);
    auto& facts=at16<FactDictionary>(q,0x48);
    facts.m_entries=(FactEntry*)((U8*)q+0x60);
    facts.m_capacity=16;
    facts.m_count=0;
    for (U32 i=0;i<16;i++) {
        at16<U64>(facts.m_entries+i,8)=0;
        at16<U32>(facts.m_entries+i,20)=0;
    }
    memset((U8*)q+0x1e0,0,24);
    at16<U8>(q,0x1f8)=0xff;
    at16<U8>(q,0x1f9)=at16<U8>(q,0x1fa)=0;
}

// @func 0x00023e00
void sub_0023e00(void* q,bool cancel) {
    auto& observer=at16<Unk_ProcessHandle>(q);
    auto& id=at16<U32>(q,0x1e8);
    RECON_ASSERTF(id || !resolve16(observer),"m_voxId != INVALID_STRING_ID || !m_hSsObserver.HandleValid()",
        kVoxFile16,"Clear",0x1071,"It shouldn't be possible to have an observer to a invalid queued voxId!");
    if (cancel && id && at16<I32>(q,0x3c)!=-1 && resolve16(observer)) {
        Unk_SsAction action;
        sub_076e9c0(&action);
        sub_076ea40(&action,observer.m_pRec,observer.m_id,at16<U32>(q,0x3c));
        sub_076ec60(&action);
    }
    id=0;
    clearHandle16(q,0);
    at16<ConversationHandle>(q,16)=g_16207d0;
    at16<U64>(q,0x1f0)=0;
    at16<U8>(q,0x1f8)=0xff;
    at16<U8>(q,0x1fa)=0;
    at16<U64>(q,0x58)=0;
}

// @func 0x00023f50
void sub_0023f50(void* request) {
    at16<I32>(request)=-1;
    at16<U64>(request,8)=0;
    initializeOptions16((U8*)request+16);
    clearHandle16(request,0x58);
    memset((U8*)request+0x68,0,17);
}

// @func 0x00023fc0
void sub_0023fc0(void* request) {
    auto& facts=at16<FactDictionary*>(request,0x30);
    if (!facts || !facts->m_count) return;
    FactDictionary* copy;
    copyFacts16(copy,facts,0x109c,"RequestedVox::DeepCopyFacts(): Out of memory in kAllocVoxRequest");
    if (copy && copy->m_entries) facts=copy;
}

// @func 0x00026640
void sub_0026640(void* v) {
    constructBase16(v);
    at16<void**>(v)=vt_14748f8+2;
    clearHandle16(v,8);
    clearHandle16(v,0x18);
    clearHandle16(v,0x28);
    at16<U32>(v,0x40)=0;
    sub_076e9c0(&at16<Unk_SsAction>(v,0x48));
    at16<U32>(v,0x70)=0;
    clearHandle16(v,0x78);
    new ((U8*)v+0x88) ConversationHandle(g_16207d0);
    sub_0023c20((U8*)v+0x98);
    at16<U64>(v,0x298)=0;
    at16<U32>(v,0x2a0)=0xd455a42;
    at16<U8>(v,0x2a4)=5;
    at16<U64>(v,0x2a8)=0;
    at16<U32>(v,0x2b0)=0xd455a42;
    auto& history=at16<History16>(v,0x2d0);
    history.start=history.end=history.count=0;
    history.entries=(Recent16*)((U8*)v+0x2ec);
    history.capacity=4;
    for (int i=0;i<4;i++) history.entries[i].time=0;
    at16<U8>(v,0x320)=0;
    at16<U64>(v,0x38)=0;
}

// @func 0x0002c090
void sub_002c090(void* v,U32 rule) {
    Guard16 lock;
    RECON_ASSERT((I32)rule<=5,"nRepeatRuleOverride <= DC::kVoxRepeatRuleInherit",kVoxFile16,"OverrideRepeatRule",0x1b76);
    at16<U8>(v,0x2a4)=(I32)rule>5 ? 5 : rule;
}

// @func 0x0002c840
void sub_002c840(void* v,Unk_ProcessHandleRec* rec,U32 id) {
    auto& previous=at16<Unk_ProcessHandle>(v,0x18);
    previous.m_pRec=rec;
    previous.m_id=id;
    clearHandle16(v,8);
    at16<U32>(v,0x40)=0;
    sub_0028690(v);
    if (at16<U8>(v,0x6c)&2) {
        // Q14: the action pointer is formed before the global is tested [V 0x2c895].
        auto* action=&at16<Unk_SsAction>(v,0x48);
        if (g_15678d9) if (auto* p=access16(v,0x28)) call16<void>(p,0x30);
        sub_076ec60(action);
    }
}

// @func 0x0002bd60
bool sub_002bd60(void* v) { Guard16 lock; return access16(v,8)!=nullptr; }

// @func 0x0002beb0
bool sub_002beb0(void* v) { return access16(v,8)!=nullptr; }

// @func 0x0002bf40
bool sub_002bf40(void* v) {
    Guard16 lock;
    auto* info=(void*)sub_0027c00(v);
    return info && at16<signed char>(info,0x14)>5;
}

// @func 0x00029700
void* sub_0029700(void*) {
    Guard16 lock;
    Unk_AllocContext ctx={0x41};
    auto* request=sub_0c81190(128,&ctx);
    sub_0023f50(request);
    RECON_ASSERTF(request,"pRequest","../../shared/src\\common/audio/vox.h","AllocRequest",0xfa,
        "Out of single-game-frame memory allocating a VoxRequestQueue::Request!");
    return request;
}

// @func 0x000295a0
void sub_00295a0(void* v,U32 id,U32 kind,U32 selector,bool flag,void* context,const void* options) {
    auto* q=(Queue16*)g_001566e08;
    if (q->processing) {
        RECON_ASSERTF(false,"false",kVoxFile16,"RequestVoxInternal",0x1698,"ah ha! reentrant requests!");
        return;
    }
    auto* request=(U8*)sub_0029700(q);
    if (options) {
        memcpy(request+16,options,12);
        at16<ConversationHandle>(request,32)=at16<ConversationHandle>(options,16);
        memcpy(request+0x30,(const U8*)options+32,33);
    }
    memcpy(request+0x58,(U8*)v+0x28,12);
    at16<U32>(request,0x70)=id;
    at16<U32>(request)=kind;
    at16<U64>(request,8)=at16<U64>(g_1622008,0x38);
    if (kind<2) {
        request[0x78]=flag;
        at16<void*>(request,0x68)=context;
    } else at16<U32>(request,0x74)=selector;
    sub_0023fc0(request);
    sub_0024560(q,request);
}

// @func 0x000298b0
void sub_00298b0(void* v,U32 id,bool flag,void* ctx,const void* options) {
    sub_00295a0(v,id,1,0,flag,ctx,options);
}

// @func 0x00029a00
void sub_0029a00(void* v,U32 id,void* ctx,const void* options) {
    sub_00295a0(v,id,0,0,true,ctx,options);
}

// @func 0x0002bd30
void sub_002bd30(void* v,U32 id,U32 selector,const void* options) {
    sub_00295a0(v,id,2,selector,false,nullptr,options);
}


// @func 0x0002e8f0
void sub_002e8f0(Unk_ScriptPointer* ref) {
    if (!ref->m_id) ref->m_pInfo=nullptr;
    else if (!ref->m_pInfo) ref->m_pInfo=sub_0bbed80(ref->m_id,true);
    auto* info=ref->m_pInfo;
    auto* module=info ? at16<ScriptModule*>(info,0x48) : nullptr;
    if (!module) {
        ref->m_ptr=nullptr;
        ref->m_loadCount=-1;
        return;
    }
    auto* value=sub_0bc6bf0(module,ref->m_id);
    // m_pInfo is read again here and below [V 0x2e953, 0x2e9be].
    RECON_ASSERTF(value,"pVal","../../shared/src\\ndlib/script/script-manager.h","reset",0x17a,
        "The ScriptManager became confused: module %s is supposed to have symbol %s, but doesn't!",
        at16<const char*>(ref->m_pInfo,16),"");
    ref->m_ptr=(void*)*value;
    ref->m_loadCount=at16<I32>(ref->m_pInfo,0x58);
}

// @func 0x000270a0
void sub_00270a0(void* v,Unk_VoxActionEntry** entry) {
    if (!*entry) return;
    Unk_ScriptPointer script={nullptr,-1,g_1566728,nullptr};
    sub_002e8f0(&script);
    auto* def=at16<Unk_SsTrackGroupDef*>(*entry,8);
    sub_0772db0(def);
    sub_0774e30(def,nullptr,access16(v,8),script);
}

// @func 0x000298e0
void sub_00298e0(void* v,U32 id,bool flag,void* context,void* options) {
    Unk_VoxActionEntry* entry=nullptr;
    {
        Guard16 lock;
        call16<void>(v,0x150,id,1u,flag,context,options,&entry);
    }
    sub_00270a0(v,&entry);
}

// @func 0x000271a0
void sub_00271a0(void* v,bool enable) {
    Guard16 lock;
    struct Bits { U8 b0:1, off:1; };
    auto& bits=at16<Bits>(v,0x320);
    bits.off=!enable;
    if (bits.off) sub_00269d0(v);   // tests the stored byte [V 0x2722d]
}

// @func 0x000272a0
U32 sub_00272a0(void* v) {
    Guard16 lock;
    if (!g_001566d40) return 0;
    auto* entry=find16(g_1566778,at16<U32>(v,0x29c));
    return entry ? (at16<U8>(entry,32) ? 2 : 1) : 0;
}

// @func 0x00027400
void sub_0027400(void* v,U32 id) {
    Guard16 lock;
    auto* q=(Queue16*)g_001566e08;
    if (q->processing) {
        RECON_ASSERTF(false,"false",kVoxFile16,"RequestPreRoll",0x1295,"ah ha! reentrant requests!");
        return;
    }
    // Q14: filled member by member, in the order of the original's loads and stores [V 0x274b1].
    const auto& h=at16<Unk_ProcessHandle>(v,0x28);
    const U32 target=h.m_id;
    const U64 now=at16<U64>(g_1622008,0x38);
    PreRoll16 request;
    request.handle.m_id=target;
    request.handle.m_pRec=h.m_pRec;
    request.id=id;
    request.field_10=now;
    Enqueue(q,&request);
}

// @func 0x000294c0
void sub_00294c0(void* v,U32 id) { Guard16 lock; at16<U32>(v,0x2a0)=id; }

// @func 0x0002c1a0
float sub_002c1a0(void* v) {
    Guard16 lock;
    if (at16<U32>(v,0x2a8) || (at16<U8>(v,0x320)&32)) return 0;
    auto* snapshot=snapshot16(v);
    return snapshot ? at16<float>(snapshot,0x138) : 0;
}

// @func 0x0002c5c0
void sub_002c5c0(void* v,void* data,void*,Unk_ProcessHandleRec* rec,U32 pid) {
    Guard16 lock;
    auto& previous=at16<Unk_ProcessHandle>(v,0x18);
    previous.m_pRec=rec;
    previous.m_id=pid;
    auto** args=(void**)data;
    if (!args[0] || !args[1] || !args[2]) return;
    auto* owner=access16(v,0x28);
    auto* info=(U8*)args[0];
    U32 id=at16<U32>(args[1]);
    if (id!=at16<U32>(v,0x38)) {
        at16<U32>(v,0x3c)=at16<U32>(v,0x38);
        at16<U32>(v,0x38)=id;
    }
    at16<U16>(args[2],10)=at16<U16>(data,0x18);
    at16<U8>(args[1],7)|=0xe0;
    auto& current=at16<Unk_ProcessHandle>(v,8);
    if (info[20]>=12 && info[20]<=14 && resolve16(current)) {
        g_15667c0=current;
        I32 time=sub_070d3d0(&g_1622210);
        if (time>(I32)g_001566d68) g_001566d68=time;
    }
    at16<U32>(v,0x2a8)=0;
    setFlag16(v,1,false);
    setFlag16(v,32,at16<U32>(info,12)&0x400);
    if (owner) call16<void>(owner,0x30);
    auto* action=&at16<Unk_SsAction>(v,0x48);
    if (at16<U8>(v,0x6c)&2) sub_076ec60(action);
    if (at16<I32>(data,0x48)!=-1)
        sub_076ea40(action,at16<Unk_ProcessHandleRec*>(data,0x38),at16<U32>(data,0x40),at16<U32>(data,0x48));
}
static void requestEvent16(void* v,Unk_Event* event,bool reply) {
    if (reply) {
        at16<bool>(event,0x18)=false;
        event->m_response.m_type=1;
    }
    if (!g_001566d40 || event->m_numParams<=0 || (at16<U32>(event,0x34)&~1u)!=2) return;
    U32 id=at16<U32>(event,0x28);
    if (!id) return;
    alignas(8) U8 options[72];
    initializeOptions16(options);
    if (auto* p=access16(event,8)) {
        at16<Unk_ProcessHandleRec*>(options)=p->m_pHandle;
        at16<U32>(options,8)=p->field_8c;
    }
    I32 count=event->m_numParams;
    at16<U32>(options,60)=count>=4 ? at16<U32>(event,0x58) : 0;
    if (count>=2) at16<U32>(options,48)=at16<U32>(event,0x38);
    if (count>=3) at16<U32>(options,52)=at16<U32>(event,0x48);
    U64 context=count>=5 ? at16<U64>(event,0x68) : ~0ull;
    if (count>=6) at16<U32>(options,56)=at16<U32>(event,0x78);
    if (reply) {
        U8 flag=count>=7 ? at16<U8>(event,0x88) : 0;
        if (count>=8) at16<void*>(options,32)=at16<BoxedValue>(event,0x98).GetPointer();
        at16<bool>(event,0x18)=true;
        event->m_response.m_type=1;
        call16<void>(v,0xb0,id,flag,context,options);
    } else call16<void>(v,0xb8,id,context,options);
    at16<ConversationHandle>(options,16).~ConversationHandle();
}

// @func 0x0002cf90
void sub_002cf90(void* v,Unk_Event* event) { requestEvent16(v,event,true); }

// @func 0x0002d1d0
void sub_002d1d0(void* v,Unk_Event* event) { requestEvent16(v,event,false); }

// @func 0x0002d380
void sub_002d380(void* v,Unk_Event* event) {
    if (!g_001566d40 || event->m_numParams!=4) return;
    alignas(8) U8 options[72];
    initializeOptions16(options);
    U32 id=at16<U32>(event,0x28);
    at16<U32>(options,48)=at16<U32>(event,0x48);
    at16<U32>(options,52)=at16<U32>(event,0x58);
    if (id && call16<bool>(v,0x100)) sub_00295a0(v,id,2,at16<U32>(event,0x38),false,nullptr,options);
    at16<ConversationHandle>(options,16).~ConversationHandle();
}


// The VoxManager process is 0xe0 bytes (operator new(0xe0) at 0x2314e), 0x18 bytes past
// Process; its own members are not touched in this TU.
static const size_t kVoxManagerSize16=0xe0;

// @func 0x00023140
void* VoxManager_TypeFactory(void*,void* memory) {
    if (!memory) memory=operator new(kVoxManagerSize16);
    Process* p=new (memory) Process;
    at16<void**>(p)=vt_1474758+2;
    return p;
}

// @func 0x00023180
Unk_ProcessStateObj* VoxManager_Active_StateFactory(const Unk_StateRecord* record,void*) {
    auto* state=new Unk_ProcessStateObj;
    at16<void**>(state)=vt_1474b30+2;
    state->m_pRecord=record;
    return state;
}

// @func 0x000231c0
I32 sub_00231c0(Process* self,Unk_ProcessSpawnInfo* info) {
    // Q14: both words are chosen by one test, then stored.
    Unk_ProcessHandleRec* rec=nullptr;
    U32 id=0;
    if (self) { rec=self->m_pHandle; id=self->field_8c; }
    g_1567f90.m_pRec=rec;
    g_1567f90.m_id=id;
    return self->Process::vf_60(info);
}

// @func 0x00023900
void sub_0023900(Process* self) {
    at16<void**>(self)=vt_1474758+2;
    g_1567f90.m_pRec=nullptr;
    g_1567f90.m_id=0;
    self->Process::~Process();
}

// @func 0x00023930
void sub_0023930(Process* self) { sub_0023900(self); ::operator delete(self); }

// @func 0x0002e460
void sub_002e460(Unk_ProcessStateObj* state) { state->Unk_ProcessStateObj::~Unk_ProcessStateObj(); }

// @func 0x0002e470
void sub_002e470(Unk_ProcessStateObj* state) { sub_002e460(state); ::operator delete(state); }

static U8* actorSnapshot16(Process* p,bool npc) {
    if (!p || !p->field_80 || !sub_0a73a90((ProcessSnapshot*)p->field_80)) return nullptr;
    U32 bit=at16<U32>(npc ? sub_00c6a30() : sub_07dc960(),0x14);
    auto* snapshot=(U8*)p->field_80;
    return (at16<U64>(at16<void*>(snapshot,8),32+(bit/64)*8)&(1ull<<(bit%64))) ? snapshot : nullptr;
}

// @func 0x00023510
void sub_0023510() {
    if (g_001566e00) return;
    g_001566e00=1;
    auto* stats=(uint8_t *)&g_1566d4c;
    memset(stats,0,17);
    U8 faction=sub_0062b50(0);
    {
        Unk_NpcManagerAccess2 access;
        I32 count=at16<I32>(access.m_pMgr);
        for (I32 i=0;i<count;i++) {
            auto* p=resolve16(sub_00d1380(access.m_pMgr,i));
            auto* npc=actorSnapshot16(p,true);
            if (!npc || (npc[0x129]&2) || !g_1645f10.sub_07ce550(npc[0x100],faction)) continue;
            if (g_1645f10.sub_07ce250(npc[0x100])==0x2d591c30 && (at16<U32>(npc,0x6dc)|2)==3)
                ++g_1566d4c.m_0c;
            if (!stats[16]) {
                auto pos=at16<BoundFrame>(npc,0x60).GetLocatorWs().m_pos;
                at16<float>(&pos,12)=1.f;
                if (sub_0aaa8a0((Unk_RenderCamera*)sub_0aa82a0(0),(const Unk_Vec4f*)&pos)) stats[16]=1;
            }
            ++at16<U32>(stats);
            auto* target=actorSnapshot16(resolve16(at16<Unk_ProcessHandle>(npc,0x7a0)),false);
            if (target && g_1645f10.sub_07ce520(target[0x100],faction)) ++at16<U32>(stats,4);
        }
    }
    {
        Unk_NpcManagerAccess2 access;
        stats[17]=sub_00d3140();
    }
    auto* player=GetPlayer(0);
    if (!player) stats[18]=0;
    else {
        bool moving=sub_0472f90(&at16<Unk_PlayerMoveMode>(player,0x2528));
        bool flag=sub_04aed90(player);
        I32 mode=sub_0649970();
        stats[18]=moving || (flag && mode!=3);
    }
}

// @func 0x00023200
void sub_0023200(Process*) {
    if (!g_001566d40) return;
    sub_0c6f870((Unk_RandomMother*)g_001566c18);
    sub_0023510();
    sub_064a4a0();
    auto* data=g_001567a00;
    float blend=at16<float>(g_16006c0,0xa8);
    at16<float>(data,0x4d4)=blend;
    if (blend!=at16<float>(data,0x4d8)) {
        auto* normal=(float*)(data+0x54);
        auto* tense=(float*)(data+0x1d4);
        auto* result=(float*)(data+0x354);
        for (int i=0;i<96;i++) result[i]=(1.f-blend)*normal[i]+blend*tense[i];
        at16<float>(data,0x4d8)=blend;
    }
    if (g_1622008[10]) {
        sub_0c84610(2);
        sub_0c84640("Vox tension blend: %7.2f  (0.0 = normal, 1.0 = tense)\n",blend);
    }
    if (Unk_ProcessFromHandle(g_15667c0.m_pRec,g_15667c0.m_id)) {
        I32 time=sub_070d3d0(&g_1622210);
        if (time>(I32)g_001566d68) g_001566d68=time;
    } else g_15667c0={};
    g_001566708=0;
    g_001566700=g_001566df0=g_001566710=0;
}

// @func 0x00023870
void sub_0023870(Process*) {
    if (g_001566700) {
        sub_0af1550(&g_181dc20,g_001566700,g_001566df0,false,false);
        g_001566700=0;
    }
    if (g_001566704 && at16<U32>(&g_181dc20,0x13c)!=1 && !call16<bool>(g_1520720,0x38))
        sub_0af1550(&g_181dc20,g_001566704,0.f,false,false);
    sub_0030230(g_001568008);
}

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x0002e9e0 sym=_GLOBAL__sub_I_vox.cpp
struct InitVox16 {
    InitVox16() {
        g_15666e0=0;
        __sync_lock_test_and_set(&g_15666f0,0);
        sub_0024540(g_001566e08);
        g_001566708=g_001566718=0;
        g_001566700=g_001566704=g_001566710=g_001566720=0;
        g_1566728=0xe73c8027;
        __sync_lock_test_and_set(&g_1567820.m_owner,0);
        g_1567820.m_count=0;
        __sync_lock_test_and_set(&g_1567840,0);
        g_1566730.m_numBuckets=g_1566730.m_initialized=g_1566778.m_numBuckets=g_1566778.m_initialized=0;
        g_15667c0={};
        at16<U32>(g_1566bd0,0x3c)=0;
        g_1566bd0[0x40]=0;
        g_sidVox=g_sidVoxMp=0;
        g_1566730.m_buckets=nullptr;
        g_1566730.m_pDeadList=g_1566778.m_pDeadList=nullptr;
        g_1566778.m_buckets=nullptr;
        memset(g_1566bd0,0,16);
        sub_0c6fbd0((Unk_RandomMother*)g_001566c18);
        auto* metadata=g_001567a00;
        metadata[0]=metadata[0x48]=metadata[0x50]=0;
        at16<U32>(metadata,0x44)=0;
        memset(metadata+4,0,24);
        at16<float>(metadata,0x4d4)=0;
        at16<float>(metadata,0x4d8)=-1;
        static const char name[]="VoxManager";
        U32 id=StringToStringId(name,true);
        sub_0beb8e0(&g_1567ee0,(void*)name,id,VoxManager_TypeFactory,0x10000,StringToStringId("Process",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1567ee0,g_1520448);
        sub_001b9a0(&g_001567f70,name,"Active",VoxManager_Active_StateFactory,StringToStringId("Active",true),6);
        g_1567f90={};
    }
} s_initVox16;
}  // namespace


// @func 0x0002d450
void VoxScriptObserver(void* self) {
    at16<void**>(self)=vt_1474a80+2;
    memset((U8*)self+8,0,16);
    at16<U32>(self,0x18)=0xf72e9cb9;
    at16<const char*>(self,0x20)="";
    at16<U64>(self,0x28)=0;
    checkModules16("VoxScriptObserver",0xa56,true);
}
struct CacheLock16 {
    CacheLock16() { Unk_SpinLockAcquire(&g_1567840); }
    ~CacheLock16() { Unk_SpinLockRelease(&g_1567840); }
};
static void notify16(U32 id) {
    sub_00301d0(g_001568008,id);
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_120,sub_0022310,id ? (void*)(U64)sub_0be8930(id) : nullptr);
}

// @func 0x0002d570
void sub_002d570(void*,U32,U32,U32,const U32* data) {
    CacheLock16 lock;
    memcpy(g_001566d38+32*g_001566d30++,data,32);
    notify16(data[0]);
    VoxCacheQueueAddCharacterNoLock(data[0],data[1] ? g_sidVoxMp : g_sidVox);
}

// @func 0x0002d710
void OnSymbolUnloaded(void*,U32,U32,U32,const U32* data) {
    CacheLock16 lock;
    sub_0020220(data[0],data[1] ? g_sidVoxMp : g_sidVox);
    U32 i=0;
    while (i<g_001566d30 && at16<void*>(g_001566d38,32*i+8)!=at16<void*>(data,8)) ++i;
    bool found=i<g_001566d30;
    if (found) {
        --g_001566d30;
        if (i!=g_001566d30) memcpy(g_001566d38+32*i,g_001566d38+32*g_001566d30,32);
    }
    RECON_ASSERT(found,"bFound",kVoxFile16,"OnSymbolUnloaded",0xad0);
    notify16(data[0]);
}

// @func 0x0002d8e0
void sub_002d8e0(void*,U32 module) {
    CacheLock16 lock;
    if (module==0x534c02f3) {
        sub_0bc4d50(0xdcd400c7,module,nullptr);
        return;
    }
    if (!sub_001efa0(module)) return;
    auto* ids=g_sidVoxIgc;
    I32 i=0;
    while (i<g_0015678b0 && ids[i]!=module) ++i;
    if (i==g_0015678b0) {
        RECON_ASSERTF((U32)i<16,"g_sidVoxIgcCount < ARRAY_ELEMENT_COUNT(g_sidVoxIgc)",kVoxFile16,
            "OnModuleImported",0xa75,"Too many vox-igc modules loaded at once -- increase size of g_sidVoxIgc[] array");
        ids[g_0015678b0++]=module;
    }
    if (!g_15678d8) VoxCacheQueueAddCharacterNoLock(0,module);
}

// @func 0x0002db20
void sub_002db20(void*,U32,U32,I64 delta,U64 low,U64 high) {
    CacheLock16 lock;
    for (U32 i=0;i<g_001566d30;i++) {
        for (U32 j=8;j<=24;j+=8) {
            U64& addr=at16<U64>(g_001566d38,32*i+j);
            if (addr && addr>=low && addr<high) addr+=delta;
        }
    }
    sub_0030160(g_001568008,delta,low,high);
    U32 relocation[]={(U32)delta,(U32)low,(U32)high};
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_120,sub_0023a30,relocation);
}

// @func 0x0002dc90
void OnModuleRemoved(void*,U32 module) {
    CacheLock16 lock;
    RECON_ASSERT(g_sidVox,"g_sidVox != INVALID_STRING_ID",kVoxFile16,"OnModuleRemoved",0xa83);
    if (module==g_sidVox) {
        sub_0775d40(&g_1642b90);
        sub_00220d0(1);
        return;
    }
    if (module!=g_sidVoxMp) {
        auto* ids=g_sidVoxIgc;
        I32 i=0;
        while (i<g_0015678b0 && ids[i]!=module) ++i;
        if (i>=g_0015678b0) return;
        ids[i]=ids[--g_0015678b0];
        sub_0020220(0,module);
    }
    sub_0775d40(&g_1642b90);
    notify16(0);
}
struct Callback16 {
    void* context;
    U32 id;
    bool success;
    Unk_ProcessHandle owner;
    void* options;
    U32 value;
};

// @func 0x0002e4b0
void sub_002e4b0(Callback16* cb) {
    if (auto* p=access16(cb,16)) {
        auto* controller=call16<void*>(p,0x370);
        if (cb->value) sub_0030100(g_001568008,cb->id,p,call16<U32>(controller,0x50),cb->value,0,Unk_ProcessHandle{});
    }
    if (!cb->success) {
        auto* waiter=(Unk_ProcessHandle*)cb->options;
        U32 arg=at16<U32>(waiter,0x3c);
        if (arg!=~0u && resolve16(*waiter)) sub_0778f80(waiter,arg);
    }
    if (cb->context) fire16(cb->context,cb->id,cb->success);
}


// @func 0x0001f3d0
void SyncVoxVoice() {
    auto& table=g_1566778;
    for (auto it=table.Begin();it.node!=table.EndNode();) Map16::Advance(it);
    auto* nodes=table.m_pNodes;
    table.m_pDeadList=nodes;
    for (U32 i=0;i<table.m_numNodes;i++) {
        nodes[i].prev=i ? nodes+i-1 : nullptr;
        nodes[i].next=i+1<table.m_numNodes ? nodes+i+1 : nullptr;
    }
    memset(table.m_buckets,0,table.m_numBuckets*sizeof(void*));
    auto* chars=sub_0bc4d50(0x9441df14,g_sidVox,nullptr);
    RECON_ASSERT(chars,"pVoxCharacters",kVoxFile16,"SyncVoxVoice",0x39e);
    if (chars) for (U32 i=0;i<at16<U32>(chars);i++) {
        void* entry=at16<U8*>(chars,8)+48*i;
        U32 id=at16<U32>(entry,8);
        if (id && table.Find(id).node==table.EndNode() && table.m_pDeadList) sub_002e5f0(&table,id,&entry,0);
    }
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_120,sub_001f600,nullptr);
}

// @func 0x00022500
void sub_0022500(void* metadata) {
    const char* labels[]={"-quiet","-normal","-yell"};
    const char* suffixes[]={"","-tense"};
    auto* dst=(U8*)metadata+0x54;
    for (auto suffix:suffixes) for (auto label:labels) {
        U32 key=sub_0be8610(0xb3a6f7af,label,false);
        U32 id=sub_0be8610(key,suffix,true);
        Unk_SoundParams params={};
        bool found=sub_0706c10(&params,id);
        RECON_ASSERTF(found,"bFound",kVoxFile16,"SyncVoxSfxMetadata",0x795,"missing metadata for %s; this is fatal!\n","");
        memcpy(dst,(U8*)&params+0xbc,128);
        dst+=128;
    }
}

// @func 0x000228c0
void sub_00228c0(bool mp) {
    if (mp==g_1566d6c) return;
    if (g_1566d6c) {
        for (I32 i=0;i<g_171fad0;i++) sub_0022a80(at16<U32>(g_17164d0,64*i+32),1);
        sub_0bbe3d0(g_sidVoxMp,false);
    }
    g_1566d6c=mp;
    if (mp) {
        Unk_AllocContext ctx={};
        at16<U64>(&ctx)=0x12;
        sub_0bbdd90(g_sidVoxMp,&ctx);
        while (!sub_0bbe9d0(g_sidVoxMp)) sub_0c823f0(1);
        for (I32 i=0;i<g_171fad0;i++) sub_0022b60(at16<U32>(g_17164d0,64*i+32),1);
    }
}


// @func 0x0002c310
bool TestPriorityNoLock(void* v,signed char cur,const ConversationHandle* h) {
    auto* owner=access16(v,0x28);
    if (!owner) return false;
    RECON_ASSERTF(record16(h),"hNewConversation.IsValid()",kVoxFile16,"TestPriorityNoLock",0x1b96,
        "WTF? We SHOULD be creating conversations even for raw vox lines!");
    auto next=h->sub_06fdf30();
    auto& current=at16<ConversationHandle>(v,0x88);
    auto* r=record16(&current);
    U32 key=r ? at16<U32>(r) : 0;
    switch (h->GetExclusiveTo()) {
    case 0: break;
    case 1: {
        auto priority=current.sub_06fdf30();
        if (priority>=cur) cur=priority;
        break;
    }
    case 2: cur=sub_06fe3b0(at16<U8>(owner,0x178),h,&key); break;
    case 3: cur=sub_06fe590(h,&key); break;
    default:
        RECON_ASSERTF(false,"false",kVoxFile16,"TestPriorityNoLock",0x1ba0,"Invalid vox-exclusive setting!");
    }
    RECON_ASSERT(cur==-1 || (U8)cur<17,"curPriority == DC::kVoxPriorityNone || (curPriority >= 0 && curPriority < DC::kVoxPriorityCount)",
        kVoxFile16,"TestPriorityNoLock",0x1bbd);
    RECON_ASSERT(next!=-1,"newPriority != DC::kVoxPriorityNone",kVoxFile16,"TestPriorityNoLock",0x1bbe);
    return g_15678d6 || next>cur;
}

// @func 0x00026d90
void sub_0026d90(void* v) {
    auto* owner=access16(v,0x28);
    U32 now=sub_070d3d0(&g_1622210);
    auto* queued=(U8*)v+0x98;
    auto& id=at16<U32>(v,0x280);
    RECON_ASSERTF(id || !resolve16(at16<Unk_ProcessHandle>(queued)),
        "m_queuedVoxEvent.m_voxId != INVALID_STRING_ID || !m_queuedVoxEvent.m_hSsObserver.HandleValid()",
        kVoxFile16,"ActiveUpdate",0x1213,"It shouldn't be possible to have an observer to a invalid queued voxId!");
    if (!id) return;
    if (owner) call16<void>(owner,0x30);
    if ((I32)(now-at16<U32>(v,0x288))>=(I32)(300.f*at16<float>(g_1629fa8,0x48))) {
        sub_0023e00(queued,true);
        return;
    }
    U8 flags=at16<U8>(v,0x28d);
    if (!(flags&0x60)) return;
    auto* player=GetPlayer(0);
    bool playerBusy=player && call16<bool>(call16<void*>(player,0x370),0xd8);
    bool busy=call16<bool>(v,0xd8);
    if (((flags&0x40) && playerBusy) || ((flags&0x20) && busy)) return;
    alignas(8) U8 options[72];
    initializeOptions16(options);
    memcpy(options,queued,12);
    memcpy(options+0x30,queued+0x30,16);
    if (at16<U8>(v,0x292)) at16<void*>(options,32)=(U8*)v+0xe0;
    at16<ConversationHandle>(options,16)=at16<ConversationHandle>(v,0xa8);
    options[0x40]=1;
    call16<void>(v,0xb0,id,at16<U8>(v,0x291),at16<U64>(v,0x278),options);
    sub_0023e00(queued,false);
    at16<ConversationHandle>(options,16).~ConversationHandle();
}

// @func 0x00029170
void sub_0029170(void* v,Process* p) {
    Guard16 lock;
    if (!p) p=access16(v,0x28);
    if (!p) return;
    auto* layers=sub_07e0050(p);
    if (!layers) return;
    I32 count=at16<I32>(layers,0x20);
    for (I32 i=0;i<count;i++) {
        auto* row=at16<U8*>(layers,0x18)+i*0x210;
        for (I32 j=0;j<row[0x205];j++) {
            auto* mesh=at16<const char**>(row,j*32+16);
            if (!mesh || !*mesh) continue;
            auto* entry=find16(g_1566730,StringToStringId(*mesh,true));
            if (!entry) continue;
            sub_0028e00(v,at16<U32>(entry,24));
            bool special=call16<bool>(p,0x220);
            at16<float>(v,0x298)=special ? -200.f : 0.f;
            setFlag16(v,8,special);
            return;
        }
    }
    sub_0028e00(v,0);
}


// @func 0x00025740
void sub_0025740(void* v,U32 id,void* context,void* options) {
    Unk_VoxActionEntry* entry=nullptr;
    {
        Guard16 lock;
        if (!g_15dee08[0x32] || sub_03f3780(g_15d5d40))
            call16<void>(v,0x150,id,0u,true,context,options,&entry);
    }
    sub_00270a0(v,&entry);
}
static U8* lineRow16(const U8* info,U32 type) {
    I32 count=at16<signed char>(info,23);
    auto* row=at16<U8*>(info,32);
    if (!count || !row) {
        auto* character=sub_001eb50(type);
        return character ? (U8*)sub_0bbdbf0(at16<Unk_DcHashTable*>(character,8),at16<U32>(info,8)) : nullptr;
    }
    for (I32 i=0;i<count;i++,row+=24) if (VoxTypesMatch(at16<U32>(row),type)) return row;
    return nullptr;
}
static U32 level16(const U8* info,const U8* line) {
    U8 flags=info[12];
    bool quiet=(flags&32) || (line[7]&2);
    bool yell=!quiet && ((flags&16) || (line[7]&1));
    if (g_1566040==1) yell=false;
    if (g_1566040==2) { yell=true; quiet=false; }
    if (g_1566044==1) quiet=false;
    if (g_1566044==2) { yell=false; quiet=true; }
    return yell ? 2 : quiet ? 0 : 1;
}
static const U8 priorities16[]={10,11,12,20,21,22,30,31,32,50,51,52,110,111,112,40,60};

// @func 0x000261a0
void sub_00261a0(void* v,U32 id) {
    Guard16 lock;
    auto* info=(const U8*)LookupVoxInfo(id);
    if (!info || at16<U32>(info-4)!=0xe3825e8d) return;
    auto* row=lineRow16(info,at16<U32>(v,0x29c));
    if (!row || at16<U32>(row,12)!=1) return;
    auto* line=at16<U8*>(row,16);
    if (!line || IsVoxLineInBank(at16<U32>(line))) return;
    char name[9];
    snprintf(name,9,"%X",at16<U32>(line));
    name[8]=0;
    if (auto* p=access16(v,0x78))
        if (!strcmp(call16<const char*>(p,0x190),name)) return;
    call16<void>(v,0x158);
    U32 priority=info[20]<=16 ? info[20] : 0;
    U32 level=level16(info,line);
    U32 ids[]={0x626fd97c,0xca8f811c,0xc22dc1af};
    Unk_SoundParams params;
    if (!sub_0706c10(&params,ids[level])) return;
    params.m_90=g_001567a00+level*128+((at16<U8>(v,0x320)&64) ? 0x1d4 : 0x354);
    params.m_84|=2;
    params.m_98|=priority>=12 && priority<=14 ? 0x1000400 : 0x400;
    strncpy(params.m_name,name,128);
    params.m_name[127]=0;
    params.m_80=0;
    params.m_b4=priorities16[priority];
    params.pad_b5[0]=(info[13]>>6)&2;
    if (call16<bool>(v,0x128) || (info[15]&2)) params.pad_b5[0]=0x40;
    alignas(16) U8 storage[sizeof(Unk_SfxSpawnInfo)];
    auto* spawn=(Unk_SfxSpawnInfo*)storage;
    sub_0703ca0(spawn,&params,at16<Unk_ProcessHandle>(v,0x28),8,0,3);
    auto* p=sub_0a80bb0(spawn,nullptr);
    auto& h=at16<Unk_ProcessHandle>(v,0x78);
    h.m_pRec=p ? p->m_pHandle : nullptr;
    h.m_id=p ? p->field_8c : 0;
}
static void subtitle16(void* v,const Unk_SubtitleLine& line) {
    at16<U32>(v,0x2b4)=line.m_data[1];
    at16<float>(v,0x2c4)=(I32)line.m_data[2]/29.97f;
    I32 duration=line.m_data[3]-line.m_data[2];
    at16<float>(v,0x2c8)=duration>0 ? duration/29.97f : 0.f;
}

// @func 0x0002c970
void sub_002c970(void* v) {
    Guard16 lock;
    auto& flags=at16<U8>(v,0x320);
    if (!(flags&1)) {
        auto* snapshot=snapshot16(v);
        if (snapshot && at16<I32>(snapshot,0x60)==1) {
            flags|=1;
            sub_002c930(v);
        }
    }
    auto& elapsed=at16<float>(v,0x40);
    if (flags&1) {
        auto* clock=sub_0a74fc0();
        if (auto* p=access16(v,0x28)) clock=at16<Clock*>(p,0xb0);
        elapsed+=at16<float>(clock,24);
    }
    if (g_1622008[9]) {
        if (auto* line=(U32*)sub_0027de0(v)) {
            float volume=call16<float>(v,0x130);
            auto* p=access16(v,0x28);
            auto* name=p ? call16<const char*>(p,0x30) : "<unknown>";
            sub_0c84610(2);
            sub_0c84640("%s: Line:%s  RMS volume:%7.4f\n",name,VoxGetLineDebugName(*line),volume);
        }
    }
    auto& loaded=at16<bool>(v,0x2b8);
    auto& index=at16<I32>(v,0x2bc);
    auto& count=at16<I32>(v,0x2c0);
    if (!at16<U32>(&g_181dc20,0x140)) { loaded=true; return; }
    Unk_SubtitleHeader header;
    Unk_SubtitleLine line;
    if (!loaded) {
        auto& h=at16<Unk_ProcessHandle>(v,8);
        loaded=GetSubtitleInfo(h.m_pRec,h.m_id,&header,0,&line);
        if (!loaded) return;
        index=0;
        count=header.m_numLines;
        if (count) subtitle16(v,line);
        else if (header.field_14) {
            auto* p=h.m_pRec->m_pProcess;
            sub_0a73a90((ProcessSnapshot*)p->field_80);
            sub_0700020();
            sub_0af1550(&g_181dc20,header.field_14,at16<float>(p->field_80,0x5c),false,false);
        }
    }
    while (loaded && index<count && elapsed>=at16<float>(v,0x2c4)) {
        sub_0af1550(&g_181dc20,at16<U32>(v,0x2b4),at16<float>(v,0x2c8),false,false);
        if (++index<count) {
            auto* p=access16(v,8);
            if (GetSubtitleInfo(p ? p->m_pHandle : nullptr,p ? p->field_8c : 0,&header,index,&line))
                subtitle16(v,line);
            else count=0;
        }
    }
}


// @func 0x0002b6b0
I32 PlayInternalNoLock(void* v,const Unk_VoxSpawnParams* data,U64 context,
                              const ConversationHandle* h,Unk_VoxActionEntry** actionInfo) {
    RECON_ASSERT(actionInfo,"pActionInfo",kVoxFile16,"PlayInternalNoLock",0x1bda);
    RECON_ASSERT(!*actionInfo,"pActionInfo->m_pLineAction == NULL",kVoxFile16,"PlayInternalNoLock",0x1bdb);
    U8 priority=data->m_data[40];
    if (priority>16) return 17;
    auto* info=at16<U8*>(data);
    auto* line=at16<U8*>(data,8);
    if (!info || !line || !at16<void*>(data,16)) return 18;
    auto* owner=access16(v,0x28);
    if (owner && at16<U32>(owner,0x30)==0xa5a63e9b &&
        !call16<bool>(at16<void*>(owner,0x1138),0x1d8)) {
        U64 flags=at16<U64>(info)|((U64)(line[7]&0x18)<<42);
        if (!(flags&0x600000000000ull)) return 27;
    }
    sub_0023510();
    U32 id=at16<U32>(data,28);
    bool special=id==0xfcbd0223;
    bool force=false;
    signed char previous=-1;
    if (auto* p=access16(v,8)) {
        auto* current=at16<U8*>(p,0x3a0);
        U32 active=at16<U32>(p,0x3bc);
        previous=at16<signed char>(p,0x3c8);
        if (current) force=((current[14]&info[14]&128) && active!=id) || (current[14]&info[14]&1);
        if (active==0xfcbd0223) {
            if (priority!=12 && priority!=16) return 23;
            special=false;
        }
    }
    if (!TestPriorityNoLock(v,previous,h) && !special && !force) return 3;
    bool friendly=at16<U8>(v,0x320)&4;
    // The limit columns in the priority table at 0x108cd20 are zero in this build.
    static const I32 limits[17][2]={};
    I32 limit=limits[priority][friendly];
    if (limit>0 && !g_15678d3 && !force && at16<I32>(g_15678f0,16*priority+8+4*friendly)>=limit) return 2;
    auto& parent=at16<Unk_ProcessHandle>(v,0x28);
    Unk_VoxSpawnInfo spawn(data,(U64)parent.m_pRec,parent.m_id,0);
    spawn.field_278=context;
    spawn.field_280=*h;
    Unk_VoxAction* action;
    Unk_VoxActionEntry* entry;
    {
        CacheLock16 lock;
        U32 type=at16<U32>(v,0x29c);
        action=sub_001c840(type,id);
        entry=sub_001c8f0(type,id,at16<U32>(line),action);
    }
    if (entry) {
        auto* script=sub_0775be0(&g_1642b90,g_1566728);
        RECON_ASSERTF(script,"pScript",kVoxFile16,"PlayInternalNoLock",0x1c6a,"--ss-vox-action-- script can't be found!");
        RECON_ASSERTF(at16<U16>(action,4)==0xfed0,"pVoxAction->m_magic == (U16)0xFED0",kVoxFile16,
            "PlayInternalNoLock",0x1c6b,"vox-action has an invalid magic number!");
        sub_076f590(script,true);
        spawn.field_270=g_1566728;
    }
    auto* p=sub_0a80bb0(&spawn,nullptr);
    if (!p) { clearHandle16(v,8); return 19; }
    auto& current=at16<Unk_ProcessHandle>(v,8);
    current.m_pRec=p->m_pHandle;
    current.m_id=p->field_8c;
    *actionInfo=entry;
    initVoice16(p,at16<U32>(v,0x2ac),at16<U32>(v,0x2b0));
    at16<U32>(v,0x2b4)=0;
    at16<U8>(v,0x2b8)=0;
    memset((U8*)v+0x2bc,0,16);
    return 0;
}

static void conversation16(ConversationHandle& h,void* options,U32 id,const U8* info,Process* owner) {
    auto& existing=at16<ConversationHandle>(options,16);
    if (record16(&existing)) h=existing;
    else {
        ConversationHandle::Create(h,id);
        h.sub_06fcd00(id,id,(Unk_ConversationDialog*)info,&g_16207b0,(const U8*)g_1518418,(NdGameObject*)owner,nullptr,false);
        h.SetValidSpeakerBits(1);
    }
}
static bool restricted16(Process* owner,const U8* info) {
    if (!owner) return false;
    call16<void>(owner,0x30);
    auto* player=sub_03f4800(g_15d5d40,owner);
    if (info[14]&4) {
        for (I32 i=0;i<2;i++) {
            auto* t=sub_03ecb60(g_15d5d40,i);
            if (!t || !sub_0384e30(t)) continue;
            auto* record=sub_0388f40(t);
            if (!record) continue;
            auto* p=access16(record,8);
            if ((void*)record!=t && p==owner) break;
        }
    }
    return player && info[20]>=6 && info[20]<=8 && sub_0388b70(player);
}
static I32 start16(void* v,const U8* info,U8* row,I32 index,U32 id,void* options,
                   ConversationHandle& h,Unk_VoxActionEntry** entry,bool observer=false) {
    auto* line=at16<U8*>(row,16)+8*index;
    if (!at16<U32>(line)) return 0;
    Unk_VoxSpawnParams params={};
    auto* data=params.m_data;
    at16<const U8*>(data)=info;
    at16<U8*>(data,8)=line;
    at16<U8*>(data,16)=row;
    at16<U32>(data,24)=index;
    at16<U32>(data,28)=id;
    at16<U32>(data,32)=at16<U32>(line);
    at16<U32>(data,36)=at16<U32>(v,0x29c);
    data[40]=info[20]<=16 ? info[20] : 0;
    data[42]=(at16<U8>(v,0x320)>>2)&1;
    at16<U32>(data,44)=at16<U32>(options,48);
    float gain=at16<float>(options,52);
    at16<float>(data,48)=(gain==__FLT_MAX__ ? 0.f : gain)+at16<float>(v,0x298);
    at16<I32>(data,72)=-1;
    if (observer) {
        data[43]=at16<U8>(options,64);
        memcpy(data+56,options,12);
        at16<I32>(data,72)=at16<I32>(options,60);
    }
    return PlayInternalNoLock(v,&params,at16<U64>(options,32),&h,entry);
}

// @func 0x00025880
void sub_0025880(void* v,U32 id,U32 selector,void* options) {
    alignas(8) U8 defaults[72];
    initializeOptions16(defaults);
    if (!options) options=defaults;
    Callback16 cb={at16<void*>(options,40),id,true,at16<Unk_ProcessHandle>(v,0x28),options,0};
    Unk_VoxActionEntry* action=nullptr;
    bool started=false,attempted=false;
    {
        Guard16 lock;
        if (g_15dee08[0x32] && at16<I32>(g_15d5d40,0x57a8)!=3) cb.value=6;
        else if (!g_001566d40) cb.value=5;
        else if (at16<U8>(v,0x320)&2) cb.value=6;
        else if (!at16<U32>(v,0x29c)) cb.value=7;
        else {
            auto* info=(const U8*)LookupVoxInfo(id);
            if (!info || at16<U32>(info-4)!=0xe3825e8d) cb.value=8;
            else {
                auto* owner=access16(v,0x28);
                ConversationHandle h;
                conversation16(h,options,id,info,owner);
                auto* row=lineRow16(info,at16<U32>(v,0x29c));
                if (!row) cb.value=15;
                else {
                    I32 count=at16<I32>(row,12);
                    I32 index=0;
                    if (count>0 && owner && at16<U32>(owner,0x30)==0xf2c86c22) index=sub_0c6f800()%(U32)count;
                    else while (index<count && at16<U32>(at16<void*>(row,16),8*index)!=selector) ++index;
                    if (index>=count) cb.value=14;
                    else {
                        auto previous=at16<Unk_ProcessHandle>(v,8);
                        if (restricted16(owner,info)) cb.value=26;
                        else {
                            attempted=true;
                            cb.value=start16(v,info,row,index,id,options,h,&action);
                            if ((cb.value<5 || cb.value==28) && access16(v,8)) {
                                auto current=at16<Unk_ProcessHandle>(v,8);
                                started=previous.m_pRec!=current.m_pRec || previous.m_id!=current.m_id;
                            }
                        }
                    }
                }
            }
        }
        cb.success=cb.value<=1;
    }
    if (attempted) {
        sub_00270a0(v,&action);
        if (!started && !cb.value) { cb.value=19; cb.success=false; }
    }
    sub_002e4b0(&cb);
    at16<ConversationHandle>(defaults,16).~ConversationHandle();
}

static void processRequest16(U8* r) {
    g_1567fa0=r;
    U32 kind=at16<U32>(r);
    if (kind<=2) {
        U32 id=at16<U32>(r,0x70);
        auto* callback=at16<void*>(r,0x38);
        auto* p=access16(r,0x58);
        if (p) {
            auto* controller=call16<void*>(p,0x370);
            auto* options=r+16;
            auto* context=at16<void*>(r,0x68);
            switch (at16<U32>(r)) {
            case 0: sub_0025740(controller,id,context,options); break;
            case 1: call16<void>(controller,0x138,id,r[0x78],context,options); break;
            case 2: sub_0025880(controller,id,at16<U32>(r,0x74),options); break;
            default:
                RECON_ASSERTF(false,"false",kVoxFile16,"ProcessAllRequests",0x1151,
                    "VoxRequestQueue::ProcessAllRequests(): Unrecognized request type!");
            }
        }
        at16<ConversationHandle>(r,32).~ConversationHandle();
        if (!p && callback) fire16(callback,id,false);
    } else if (kind==3 || kind==4) {
        auto& handle=at16<ConversationHandle>(r,16);
        if (kind==3) {
            RECON_ASSERT(at16<void*>(r,32),"pRequestedDlg->m_pContextFacts",kVoxFile16,"ProcessAllRequests",0x115b);
            sub_0016b00(g_1565d90,at16<U32>(r,48),at16<FactDictionary*>(r,32),&handle,at16<void*>(r,40));
        } else {
            RECON_ASSERT(at16<void*>(r,32),"pRequestedNext->m_pLinkDef",kVoxFile16,"ProcessAllRequests",0x1164);
            PlayNextDialog(g_1565d90,&handle,at16<const U32*>(r,32),at16<FactDictionary*>(r,40),r[56],at16<void*>(r,48));
        }
        handle.~ConversationHandle();
    }
}

// @func 0x00024910
void ProcessAllRequests(void* queue) {
    auto* q=(Queue16*)queue;
    I32 count=q->count;
    if (count) {
        U8* batch[64];
        {
            Guard16 lock;
            memcpy(batch,q->requests,count*sizeof(void*));
            q->count=0;
            q->processing=true;
        }
        for (I32 i=0;i<count;i++) processRequest16(batch[i]);
    }
    RECON_ASSERT((U32)q->start<64,"m_iPreRollBegin >= 0 && m_iPreRollBegin < kMaxPreRollRequestsPerFrame",
        kVoxFile16,"ProcessAllRequests",0x1170);
    RECON_ASSERT((U32)q->end<64,"m_iPreRollEnd >= 0 && m_iPreRollEnd < kMaxPreRollRequestsPerFrame",
        kVoxFile16,"ProcessAllRequests",0x1171);
    auto& frame=at16<I64>(g_1622008,0x38);
    if (q->start!=q->end) {
        PreRoll16 ready[64]={};
        count=0;
        {
            Guard16 lock;
            while (q->start!=q->end && (I64)q->ring[q->start].field_10<frame) {
                ready[count++]=q->ring[q->start];
                q->ring[q->start].id=0;
                q->start=(q->start+1)%64;
            }
            q->processing=true;
        }
        for (I32 i=0;i<count;i++) if (auto* p=access16(ready+i,0))
            sub_00261a0(call16<void*>(p,0x370),ready[i].id);
    }
    Guard16 lock;
    RECON_ASSERT(!q->count,"m_count == 0",kVoxFile16,"ProcessAllRequests",0x119e);
    auto* clock=at16<void*>(&g_1524a70,0x18);
    bool paused=clock && at16<float>(clock,0x60)==0;
    Unk_AllocContext ctx={};
    at16<U64>(&ctx)=0x41;
    auto* allocator=sub_0c7d170(&ctx);
    if (allocator) {
        if (g_1622008[20]) {
            static U64 g_1566df8;
            U32 used=call16<U32>(allocator,0x90);
            used-=call16<U32>(allocator,0x98);
            if (used>g_1566df8) g_1566df8=used;
            sub_0c84610(2);
            sub_0c84640("Vox Request Queue: %8.3f KiB (%8.3f KiB high water) / %8.3f KiB MAX\n",
                used/1024.f,g_1566df8/1024.f,sub_0c7d010(28)/1024.f);
        }
        ++frame;
        call16<void>(allocator,0x38,paused,0);
    }
    q->processing=false;
}

static float weight16(U16 bits) {
    U32 magnitude=bits&0x7fff;
    U32 value=magnitude ? (magnitude<<13)+0x38000000 : 0;
    if (magnitude>0x7bff) value|=0x7f800000;
    value|=(U32)(bits&0x8000)<<16;
    return at16<float>(&value);
}
static U64 required16(U8* info,U8* line) {
    return at16<U64>(info)|((U64)(line[7]&0x18)<<42);
}
static I32 pickLine16(void* v,U8* info,U8* row,U64 mask) {
    struct Choice { I32 index; float weight; };
    I32 count=at16<I32>(row,12);
    auto* lines=at16<U8*>(row,16);
    I32 eligible=0;
    for (I32 i=0;i<count;i++) {
        U64 required=required16(info,lines+8*i);
        if ((mask&required)==required) ++eligible;
    }
    sub_070d3d0(&g_1622210);
    if (count<=0) return -1;
    auto* choices=(Choice*)__builtin_alloca(count*sizeof(Choice));
    U8 rule=at16<U8>(v,0x2a4);
    for (int pass=0;pass<2;pass++) {
        I32 size=0;
        float sum=0;
        bool shuffle=false;
        for (I32 i=0;i<count;i++) {
            auto* line=lines+8*i;
            U64 required=required16(info,line);
            if ((mask&required)!=required) continue;
            if (!g_15678d0) {
                U8 repeat=g_15678d1 ? 0 : rule;
                if (repeat==5) repeat=line[6];
                if (repeat==5) repeat=info[22];
                if (repeat==2 && (line[7]&64)) continue;
                if (repeat==3 && (line[7]&128)) continue;
                if (repeat==4) {
                    shuffle=true;
                    if (line[7]&32) continue;
                }
                if ((repeat==0 || repeat==4) && eligible!=1) {
                    U32 id=at16<U32>(line);
                    if (eligible<2 || id==at16<U32>(v,0x38) || (eligible>3 && id==at16<U32>(v,0x3c))) continue;
                }
            }
            float weight=weight16(at16<U16>(line,4));
            choices[size++]={i,weight};
            sum+=weight;
        }
        if (!size) {
            if (pass || !shuffle) break;
            sub_002b520(info,32,0,at16<U32>(v,0x29c));
            continue;
        }
        if (g_15678d0 || (!g_15678d1 && (rule==5 ? info[22] : rule)==1)) {
            for (I32 i=0;i<size;i++) if (choices[i].index>at16<I16>(row,10)) return choices[i].index;
            return choices[0].index;
        }
        float threshold=sub_0c6f780((Unk_RandomMother*)g_001566c18)*sum;
        float cumulative=0;
        for (I32 i=0;i<size;i++) {
            cumulative+=choices[i].weight;
            if (cumulative>threshold) return choices[i].index;
        }
        return choices[size-1].index;
    }
    return -1;
}
static bool hasType16(Process* p,Unk_TypeRecord& type) {
    U32 bit=at16<U32>(&type,20);
    return at16<U64>(at16<void*>(p,0x38),32+(bit/64)*8)&(1ull<<(bit%64));
}
static bool unknownToNpcs16(Process* owner) {
    Unk_NpcManagerAccess2 access;
    I32 count=at16<I32>(access.m_pMgr);
    for (I32 i=0;i<count;i++) {
        auto h=sub_00d1380(access.m_pMgr,i);
        auto* snapshot=actorSnapshot16(resolve16(h),true);
        if (!snapshot || (snapshot[0x129]&2)) continue;
        auto* p=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
        auto* knowledge=at16<void*>(p,0xf40);
        Unk_AiFrame limit;
        limit.m_value=0;
        if (knowledge && sub_021ef00(knowledge,{owner->m_pHandle,owner->field_8c},limit)) return false;
    }
    return !g_1645f10.sub_07ce520(at16<U8>(owner,0x178),sub_0062b50(0)) || !g_1566d4c.m_10[1];
}
static bool conditions16(Process* owner,U8 priority,U64& mask) {
    float distance=__FLT_MAX__,height=__FLT_MAX__,amount=1.f;
    bool playerBusy=false,playerState=false,unaware=false,blocked=false,extra=false;
    auto* player=GetPlayer(0);
    if (player) {
        amount=call16<float>(at16<void*>(player,0x3e8),0x108);
        playerBusy=call16<bool>(call16<void*>(player,0x370),0xe0);
        playerState=sub_04aed90(player);
        if (owner) {
            auto a=at16<BoundFrame>(owner,0xd0).GetLocatorWs().m_pos;
            auto b=at16<BoundFrame>(player,0xd0).GetLocatorWs().m_pos;
            float sq=0;
            for (U32 i=0;i<3;i++) {
                float x=at16<float>(&a,4*i)-at16<float>(&b,4*i);
                if (i==1) height=x;
                sq+=x*x;
            }
            distance=sq>=__FLT_MIN__ ? __builtin_sqrtf(sq) : 0;
        }
    }
    auto* stats=(uint8_t *)&g_1566d4c;
    if (owner) {
        if (at16<U32>(owner,0x30)==0xa5a63e9b) {
            unaware=!stats[17];
            blocked=!call16<bool>(at16<void*>(owner,0x1138),0x1d8);
        } else unaware=unknownToNpcs16(owner);
        if (auto* character=sub_07be670(owner)) {
            auto* t=sub_03f4800(g_15d5d40,(Process*)character);
            if ((t ? sub_0384e30(t) : call16<bool>(character,0x6c0)) && priority!=16) return false;
        }
        extra=hasType16(owner,at16<Unk_TypeRecord>(g_156feb0)) && call16<void*>(owner,0xb90);
    }
    if (g_15678d7) { mask=1; return true; }
    I32 total=at16<I32>(stats,4)+at16<I32>(stats,8);
    mask=(mask&0x7fff800000000000ull)|0x200200400011ull|g_15678c8;
    mask|=stats[18] || stats[19] ? 2 : 4;
    mask|=sub_0649970()==3 ? 32 : 64;
    mask|=stats[17] ? 256 : 128;
    mask|=amount<.5f ? 512 : amount<.75f ? 1024 : 2048;
    mask|=at16<I32>(stats)<4 ? 0x1000 : 0x2000;
    mask|=total>1 ? 0x8000 : total==1 ? 0x4000 : 0;
    mask|=at16<I32>(stats,4)>0 ? 0x10000 : 0x20000;
    mask|=stats[16] ? 0x40000 : 0x80000;
    mask|=stats[20] ? 0x200000 : 0x100000;
    mask|=distance>=30 ? 0x1000000 : 0x10000000;
    mask|=distance<=12 ? 0x2000000 : 0x20000000;
    if (height>=5) mask|=0x4000000;
    if (height<=-5) mask|=0x8000000;
    mask|=unaware ? 0x40000000 : 0x80000000;
    mask|=(U64)extra<<32;
    mask|=stats[22] ? 0x400000000ull : 0x800000000ull;
    mask|=stats[23] ? 0x1000000000ull : 0x2000000000ull;
    mask|=stats[24] ? 0x4000000000ull : 0x8000000000ull;
    if (!playerBusy) mask|=1ull<<40;
    mask|=playerState ? 1ull<<41 : 1ull<<42;
    mask|=stats[21] ? 1ull<<44 : 1ull<<43;
    if (blocked) mask|=1ull<<46;
    return true;
}

static I32 defer16(void* v,U8* info,U32 id,U32 original,bool flag,U64 context,
                   void* options,ConversationHandle& h,float gain) {
    U32 flags=at16<U32>(info,12);
    if (at16<U8>(options,64) || !(flags&0x6000)) return 0;
    auto* player=GetPlayer(0);
    bool playerBusy=player && call16<bool>(call16<void*>(player,0x370),0xe0);
    bool busy=call16<bool>(v,0xe0);
    if (id==(busy ? sub_0027fb0(v) : 0) || id==at16<U32>(v,0x280)) return 22;
    if (!((flags&0x2000) && busy) && !((flags&0x4000) && playerBusy)) return 0;
    auto* queued=(U8*)v+0x98;
    RECON_ASSERTF(at16<U32>(v,0x280) || !resolve16(at16<Unk_ProcessHandle>(queued)),
        "m_queuedVoxEvent.m_voxId != INVALID_STRING_ID || !m_queuedVoxEvent.m_hSsObserver.HandleValid()",
        kVoxFile16,"PlayVoxNoLock",0x17b4,"It shouldn't be possible to have an observer to a invalid queued voxId!");
    if (at16<U32>(v,0x280)) {
        I32 priority=at16<signed char>(info,20);
        I32 old=at16<signed char>(v,0x290);
        if (priority<=old || (priority<=11 && old>11)) return 0;
        sub_0023e00(queued,true);
    }
    at16<U32>(v,0x280)=original;
    at16<U32>(v,0xc8)=at16<U32>(options,48);
    at16<float>(v,0xcc)=gain;
    at16<U32>(v,0xd0)=at16<U32>(options,56);
    at16<U64>(v,0x278)=context;
    at16<U8>(v,0x291)=flag;
    memcpy(queued,options,12);
    at16<U32>(v,0xd4)=at16<U32>(options,60);
    at16<U32>(v,0x28c)=flags;
    at16<U8>(v,0x290)=info[20];
    at16<U32>(v,0x288)=sub_070d3d0(&g_1622210);
    at16<ConversationHandle>(v,0xa8)=h;
    auto& facts=at16<FactDictionary>(v,0xe0);
    facts.m_count=0;
    auto* src=at16<FactDictionary*>(options,32);
    at16<bool>(v,0x292)=src!=nullptr;
    if (src && src!=&facts) {
        RECON_ASSERT(facts.m_capacity>=src->m_count,"m_capacity >= other.m_count","../../shared/src\\corelib/containers/map-array.h","Copy",0xaa);
        facts.m_count=facts.m_capacity<src->m_count ? facts.m_capacity : src->m_count;
        memcpy(facts.m_entries,src->m_entries,24*facts.m_count);
    }
    return 1;
}
static void played16(Process* owner,U8* info,Unk_VoxRemap* remap) {
    U32 now=at16<U32>(at16<void*>(&g_1524a70),0x2eac);
    at16<U16>(info,24)=now;
    if (remap) {
        at16<U32>(remap,36)=now;
        at16<U32>(remap,32)=at16<U32>(g_156a480,0x58);
    }
    if (!owner || g_1645f10.sub_07ce520(at16<U8>(owner,0x178),sub_0062a50())) return;
    if (info[20]>=3 && info[20]<=5) return;
    if (call16<bool>(g_156a488,0x50) && hasType16(owner,g_15790d0)) return;
    auto pos=at16<BoundFrame>(owner,0xd0).GetLocatorWs().m_pos;
    sub_01d0bb0(0x4eb9055f,(const Unk_Vec4*)&pos,owner,0,1.f);
}
static I32 attempt16(void* v,U32 original,bool flag,U64 context,void* options,Unk_VoxActionEntry** entry) {
    if (g_15dee08[0x32] && at16<I32>(g_15d5d40,0x57a8)!=3) return 6;
    auto* owner=access16(v,0x28);
    call16<void>(owner,0x210);
    Unk_VoxRemap* remap=nullptr;
    auto* record=record16(&at16<ConversationHandle>(options,16));
    U32 id=original;
    if (record && (record[0x5e]&2)) remap=at16<Unk_VoxRemap*>(record,24);
    else id=sub_002f080(at16<U32>(owner,0xa8),at16<U32>(v,0x29c),original,at16<void*>(options,32),&remap);
    if (!id) return 10;
    if (!g_001566d40) return 5;
    if (at16<U8>(v,0x320)&2) return 6;
    if (!at16<U32>(v,0x29c)) return 7;
    auto* info=(U8*)LookupVoxInfo(id);
    if (!info || at16<U32>(info-4)!=0xe3825e8d) return 8;
    ConversationHandle h;
    conversation16(h,options,id,info,owner);
    I32 priority=at16<signed char>(info,20);
    bool special=id==0xfcbd0223;
    if (sub_04ad150(0) && !special && id!=0x4aa0c2db && id!=0x79ae53e6 &&
        priority!=12 && priority!=15 && priority!=16) return 9;
    if (!special && priority>=0 && !(at16<U32>(options,56)&(1u<<(priority&31)))) return 11;
    if (owner) {
        call16<void>(owner,0x30);
        I32 time=at16<I32>(at16<void*>(owner,0xb0),16);
        if (time<at16<I32>(v,0x70) && !special && (priority<12 || priority>16)) return 13;
    }
    float gain=at16<float>(options,52);
    if (gain==__FLT_MAX__) gain=0;
    bool suppress=g_1566d4c.m_10[9];
    I32 deferred=defer16(v,info,id,original,flag,context,options,h,gain);
    if (deferred) return deferred;
    if (suppress && !(info[14]&32) && !special && (priority<9 || priority>16)) return 24;
    U64 mask=context;
    if (!conditions16(owner,info[20],mask)) return 21;
    auto* row=lineRow16(info,at16<U32>(v,0x29c));
    if (!row) return 15;
    if (!g_15678d2) {
        float probability=weight16(at16<U16>(info,16))*weight16(at16<U16>(row,8));
        if (probability<1.f && sub_0c6f780((Unk_RandomMother*)g_001566c18)>=probability) return 16;
    }
    I32 index=pickLine16(v,info,row,mask);
    if (index<0) return 14;
    auto* line=at16<U8*>(row,16)+8*index;
    if (!at16<U32>(line)) return 29;
    auto previous=at16<Unk_ProcessHandle>(v,8);
    I32 status=start16(v,info,row,index,id,options,h,entry,true);
    bool played=false;
    if (((U32)status<5 || status==28) && access16(v,8)) {
        auto current=at16<Unk_ProcessHandle>(v,8);
        played=current.m_pRec!=previous.m_pRec || current.m_id!=previous.m_id;
        if (played) played16(owner,info,remap);
    }
    if ((flag || (info[12]&0xc0)) && g_15dee08[0x32] && at16<I32>(g_15d5d40,0x57a8))
        sub_03d8e30(access16(v,0x28),id,at16<I32>(line),at16<float>(options,48),gain,info[12]&128);
    return played || status ? status : 19;
}

// @func 0x00029a30
bool sub_0029a30(void* v,U32 id,U32,bool flag,U64 context,void* options,Unk_VoxActionEntry** entry) {
    alignas(8) U8 defaults[72];
    initializeOptions16(defaults);
    if (!options) options=defaults;
    Callback16 cb={at16<void*>(options,40),id,true,at16<Unk_ProcessHandle>(v,0x28),options,0};
    cb.value=attempt16(v,id,flag,context,options,entry);
    cb.success=cb.value<=1;
    sub_002e4b0(&cb);
    at16<ConversationHandle>(defaults,16).~ConversationHandle();
    return cb.success;
}
