// texture-dictionary-manager.cpp
// Original path: shared/src/ndlib/render/texture-dictionary-manager.cpp (TU 1260)
// Evidence: __FILE__ string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/
//   texture-dictionary-manager.cpp' in the asserts of Login, AddDictionary, Logout,
//   RemoveDictionary and the three UnGuarded* lookups.
// Address range 0x0ac80a0 - 0x0ac9e04, 23 functions.
// Reconstructed by render-1.
//
// The manager (g_17aaa40, Unk_TexDictMgr in unk/render.h) maps texture ids to the texture
// entries of every logged-in package.  Lookups run against one of two buffers selected by
// m_dictionaryGeneration & 1; AddDictionary / RemoveDictionary wait until no lookup is in
// flight (job counter m_pReaders), rebuild the other buffer (sub_0ac9650 copies the current
// one first), then bump the generation under m_generationLock.  Both record how long they took
// (TSC ticks converted to milliseconds).
//
// The id -> index table is the corelib hash table (unk/hashtable.h) used as a multimap: the
// out-of-line Insert (0xac9aa0) does not look for an existing key, and RemoveDictionary walks
// the chain for the node whose key and value both match.

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/hashtable.h"
#include "unk/memory.h"           // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/corelib-memory.h"   // Unk_AllocContext, g_153d958
#include "unk/startup.h"          // PushAllocator, PopAllocator, g_1524a70, Unk_JobHandle
#include "unk/ndlib-io.h"         // Unk_Package, Unk_FileSystem, sub_0a524c0
#include "unk/render.h"           // Unk_TexDictMgr
#include "../../corelib/job/job-system.h"   // sub_0c6a5e0, sub_0c6a820, sub_0c6b160

#define TDM_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/texture-dictionary-manager.cpp"

static const uint32_t kMaxDictionaries = 0x1e;      // 'kMaxDictionaries' (assert at 0xac855e)
static const uint32_t kMaxTextureEntries = 0x61a8;  // 'kMaxTextureEntries' (asserts at 0xac87f6)

typedef Unk_TexDictTable::Node TdmNode;
typedef Unk_TexDictTable::Iter TdmIter;

static_assert(sizeof(Unk_TexDictSlot) == 0x28, "Unk_TexDictSlot size");
static_assert(offsetof(Unk_TexDictMgr, m_numBusySlots) == 0x4d0, "m_numBusySlots");
static_assert(offsetof(Unk_TexDictMgr, m_entries) == 0x4e8, "m_entries");
static_assert(offsetof(Unk_TexDictMgr, m_tables) == 0x61f68, "m_tables");
static_assert(offsetof(Unk_TexDictMgr, m_pReaders) == 0x62018, "m_pReaders");
static_assert(sizeof(Unk_TexDictMgr) == 0x62040, "Unk_TexDictMgr size");


// @func 0x00ac80a0 sym=_ZL11sub_0ac80a0PcmPKcz
// @func 0x00ac8160 sym=_ZL11sub_0ac8160PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ac80a0, sub_0ac8160)

// TSC ticks -> milliseconds (quotient and remainder converted separately; constant 1000.0f at
// 0x116d404 / 0x116d408).
static inline float Tdm_TicksToMs(uint64_t ticks)
{
    const uint64_t freq = g_153d958;
    const uint64_t q = ticks / freq;
    return ((float)q + (float)(ticks - q * freq) / (float)freq) * 1000.0f;
}

static inline uint64_t Tdm_Rdtsc()
{
    return __builtin_ia32_rdtsc();
}

// Increment / decrement the reader counter and publish the new value.
static inline void Tdm_AddReader(Unk_JobHandle *counter)
{
    const int64_t v = __sync_add_and_fetch((volatile int64_t *)&counter->field_20, (int64_t)1);
    sub_0c6a820(counter, v);
}

static inline void Tdm_RemoveReader(Unk_JobHandle *counter)
{
    const int64_t v = __sync_sub_and_fetch((volatile int64_t *)&counter->field_20, (int64_t)1);
    sub_0c6a820(counter, v);
}

// Iterator increment of the hash table (the null test on the node is in the original walk).
static inline void Tdm_Advance(TdmIter &it)
{
    if (it.node) {
        it.node = it.node->next;
        if (it.node)
            return;
    }
    do
        it.node = *++it.bucket;
    while (!it.node);
}

// Init: called once from GameInitInternal.  Allocates both tables in allocator context 5.
// @func 0x00ac8280
void sub_0ac8280(Unk_TexDictMgr *self)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 5;
    PushAllocator(&ctx, "", 0, "");
    self->m_tables[0].Init(50000, "", 0, "");
    self->m_tables[1].Init(50000, "", 0, "");
    self->m_pReaders = sub_0c6a5e0("", 0, "", 0);
    self->m_addMs = 0.0f;
    self->m_addWorkMs = 0.0f;
    self->m_addMaxMs = 0.0f;
    self->m_addMaxWorkMs = 0.0f;
    self->m_removeMs = 0.0f;
    self->m_removeWorkMs = 0.0f;
    self->m_removeMaxMs = 0.0f;
    self->m_removeMaxWorkMs = 0.0f;
    PopAllocator();
}

// Login: relocate the dictionary's entries into the package, take a slot, open the package's
// pak file and add the textures.  Tail-called by PackageLoginResItem (0x7a5630).
// @func 0x00ac8500
void Login(Unk_TexDictMgr *self, Unk_Package *pkg, Unk_TexDict *dict)
{
    Unk_SpinLockAcquire(&self->m_lock.m_word);
    RECON_ASSERT(self->m_numBusySlots < kMaxDictionaries, "m_numBusySlots < kMaxDictionaries",
                 TDM_FILE, "Login", 0x34);

    for (uint32_t i = 0; i < dict->m_numEntries; ++i) {
        Unk_TexDictEntry *e = dict->m_ppEntries[i];
        e->m_data += (int64_t)pkg->field_010;
        e->m_packageId = pkg->field_144;
    }

    if (self->m_numBusySlots < kMaxDictionaries) {
        self->m_slots[self->m_numBusySlots].m_pDict = dict;
        self->m_slots[self->m_numBusySlots].m_pPackage = pkg;

        // Directory: game config +0x1598 when the config flag at +0x2e20 is set and the package
        // has its .pak in that directory (Unk_Package::field_148[0]), otherwise +0x1998.
        const char *cfg = (const char *)g_1524a70.field_00;
        const char *dir;
        if (cfg[0x2e20] && pkg->field_148[0])
            dir = cfg + 0x1598;
        else
            dir = cfg + 0x1998;

        char path[0x400];
        path[0] = '\0';
        sub_0a524c0(path, "%s/%s", dir, pkg->field_0c4);

        Unk_TexDictSlot *slot = &self->m_slots[self->m_numBusySlots];
        if (g_1524a70.field_28->OpenAsync(path, &slot->m_fh, &slot->m_openOp, 0, 0) > 0)
            RECON_ASSERT_FAIL("false", TDM_FILE, "Login", "", 0x55);

        int err;
        int64_t count = 0;
        g_1524a70.field_28->sub_0a495b0(self->m_slots[self->m_numBusySlots].m_openOp, &err, &count);
        AddDictionary(self, &self->m_slots[self->m_numBusySlots]);
        ++self->m_numBusySlots;
    }
    Unk_SpinLockRelease(&self->m_lock.m_word);
}

// @func 0x00ac8720
// UNRESOLVED: empty function (single ret), no callers; arguments unknown.
void sub_0ac8720(void)
{
}

// AddDictionary: called with m_lock held.  Waits for lookups to drain, rebuilds the next
// lookup buffer with the slot's textures appended, then publishes it.
// @func 0x00ac8730
void AddDictionary(Unk_TexDictMgr *self, Unk_TexDictSlot *slot)
{
    const uint64_t t0 = Tdm_Rdtsc();
    sub_0ac9440(self);
    const uint64_t t1 = Tdm_Rdtsc();

    Unk_TexDict *dict = slot->m_pDict;
    const uint32_t numEntries = dict->m_numEntries;
    Unk_TexDictEntry **entries = dict->m_ppEntries;
    const uint32_t *ids = dict->m_pIds;
    const uint32_t nextLookup = ~self->m_dictionaryGeneration & 1;
    slot->m_firstEntry = self->m_numTextureEntries[self->m_dictionaryGeneration & 1];
    slot->m_numEntries = numEntries;
    sub_0ac9650(self);

    uint32_t index = self->m_numTextureEntries[nextLookup];
    RECON_ASSERT(index + numEntries < kMaxTextureEntries,
                 "m_numTextureEntries[nextLookup] + numEntries < kMaxTextureEntries", TDM_FILE,
                 "AddDictionary", 0x130);
    for (uint32_t i = 0; i < numEntries; ++i) {
        Unk_TexDictEntry *e = entries[i];
        uint32_t value = index;
        sub_0ac9aa0(&self->m_tables[nextLookup], ids[i], value, 1);
        self->m_entries[nextLookup][index] = e;
        ++index;
    }
    self->m_numTextureEntries[nextLookup] += numEntries;
    RECON_ASSERT(self->m_numTextureEntries[nextLookup] < kMaxTextureEntries,
                 "m_numTextureEntries[nextLookup]<kMaxTextureEntries", TDM_FILE, "AddDictionary",
                 0x13a);

    Unk_SpinLockAcquire(&self->m_generationLock.m_word);
    ++self->m_dictionaryGeneration;
    Unk_SpinLockRelease(&self->m_generationLock.m_word);

    const uint64_t t2 = Tdm_Rdtsc();
    const float workMs = Tdm_TicksToMs(t2 - t1);
    const float totalMs = Tdm_TicksToMs(t2 - t0);
    self->m_addMs = totalMs;
    self->m_addWorkMs = workMs;
    self->m_addMaxMs = totalMs > self->m_addMaxMs ? totalMs : self->m_addMaxMs;
    // Original behaviour: the second maximum is overwritten with the current value (no max is
    // taken, unlike m_addMaxMs and RemoveDictionary's two maxima).
    self->m_addMaxWorkMs = workMs;
}

// Logout: drop the slot of a dictionary, close its pak file and move the last slot into the
// hole.  Tail-called by sub_07a5b90.
// @func 0x00ac8ad0
void Logout(Unk_TexDictMgr *self, Unk_TexDict *dict)
{
    Unk_SpinLockAcquire(&self->m_lock.m_word);
    Unk_TexDictSlot *slot = NULL;
    for (uint64_t i = 0; i < self->m_numBusySlots; ++i) {
        if (self->m_slots[i].m_pDict == dict) {
            slot = &self->m_slots[i];
            break;
        }
    }
    if (!slot) {
        RECON_ASSERT_FAIL("false", TDM_FILE, "Logout", "", 0x85);
    } else {
        RemoveDictionary(self, slot);
        slot->m_pDict = NULL;
        slot->m_pPackage = NULL;
        Unk_FileSystem *fs = g_1524a70.field_28;
        fs->CloseAsync(slot->m_fh, &slot->m_closeOp);
        g_1524a70.field_28->ReleaseOp(slot->m_openOp);
        g_1524a70.field_28->sub_0a49590(slot->m_closeOp);
        g_1524a70.field_28->ReleaseOp(slot->m_closeOp);

        *slot = self->m_slots[self->m_numBusySlots - 1];
        self->m_slots[self->m_numBusySlots - 1].m_pPackage = NULL;
        self->m_slots[self->m_numBusySlots - 1].m_numEntries = 0;
        self->m_slots[self->m_numBusySlots - 1].m_pDict = NULL;
        --self->m_numBusySlots;
    }
    Unk_SpinLockRelease(&self->m_lock.m_word);
}

// RemoveDictionary: called with m_lock held.  Rebuilds the next lookup buffer without the
// slot's textures: their nodes are erased, later indices are shifted down, the entry array is
// compacted and the other slots' first indices are adjusted.
// @func 0x00ac8c60
void RemoveDictionary(Unk_TexDictMgr *self, Unk_TexDictSlot *slot)
{
    const uint64_t t0 = Tdm_Rdtsc();
    sub_0ac9440(self);
    const uint64_t t1 = Tdm_Rdtsc();
    sub_0ac9650(self);

    const uint32_t nextLookup = ~self->m_dictionaryGeneration & 1;
    const uint32_t first = slot->m_firstEntry;
    Unk_TexDictTable *table = &self->m_tables[nextLookup];
    Unk_TexDict *dict = slot->m_pDict;
    const uint32_t numEntries = dict->m_numEntries;

    for (uint32_t i = 0; i != numEntries; ++i) {
        const uint32_t key = dict->m_pIds[i];
        TdmIter it = table->Find(key);
        RECON_ASSERT(it.node != table->EndNode(), "it!= end", TDM_FILE, "RemoveDictionary",
                     0x166);
        const uint32_t index = first + i;
        // Walk the nodes with this key until the one holding this texture's index.
        while (it.node != table->EndNode() &&
               !(it.node->key == key && it.node->value == index)) {
            do
                it.node = it.node->next;
            while (it.node && it.node->key != key);
            if (!it.node)
                it = table->End();
        }
        if (it.node == table->EndNode()) {
            RECON_ASSERT_FAIL("it != end", TDM_FILE, "RemoveDictionary", "", 0x172);
            continue;
        }
        table->Erase(it);
    }

    for (TdmIter it = table->Begin(); it.node != table->EndNode(); Tdm_Advance(it)) {
        if (it.node->value > first)
            it.node->value -= numEntries;
    }

    const int32_t size = (int32_t)(self->m_numTextureEntries[nextLookup] - (numEntries + first));
    RECON_ASSERT(size >= 0, "size >= 0", TDM_FILE, "RemoveDictionary", 0x181);
    memmove(&self->m_entries[nextLookup][first], &self->m_entries[nextLookup][first + numEntries],
            (int64_t)size * 8);
    self->m_numTextureEntries[nextLookup] -= numEntries;
    RECON_ASSERT(self->m_numTextureEntries[nextLookup] < kMaxTextureEntries,
                 "m_numTextureEntries[nextLookup]<kMaxTextureEntries", TDM_FILE,
                 "RemoveDictionary", 0x184);

    Unk_SpinLockAcquire(&self->m_generationLock.m_word);
    ++self->m_dictionaryGeneration;
    Unk_SpinLockRelease(&self->m_generationLock.m_word);

    for (uint64_t i = 0; i < self->m_numBusySlots; ++i) {
        if (self->m_slots[i].m_firstEntry > slot->m_firstEntry)
            self->m_slots[i].m_firstEntry -= slot->m_numEntries;
    }

    const uint64_t t2 = Tdm_Rdtsc();
    const float workMs = Tdm_TicksToMs(t2 - t1);
    const float totalMs = Tdm_TicksToMs(t2 - t0);
    self->m_removeMs = totalMs;
    self->m_removeWorkMs = workMs;
    self->m_removeMaxMs = totalMs > self->m_removeMaxMs ? totalMs : self->m_removeMaxMs;
    self->m_removeMaxWorkMs = workMs > self->m_removeMaxWorkMs ? workMs : self->m_removeMaxWorkMs;
}

// Find the package entry of a texture id by scanning every busy slot (under m_lock).
// Callers: TextureMgrItemEndJob, sub_0b09dd0, sub_0b0b9f0.
// @func 0x00ac92a0
bool sub_0ac92a0(Unk_TexDictMgr *self, Unk_TexDictFindResult *out, uint32_t id)
{
    Unk_SpinLockAcquire(&self->m_lock.m_word);
    bool found = false;
    for (uint32_t i = 0; i < self->m_numBusySlots; ++i) {
        Unk_TexDict *dict = self->m_slots[i].m_pDict;
        for (uint64_t j = 0; j < dict->m_numEntries; ++j) {
            if (dict->m_pIds[j] == id) {
                out->m_pEntry = dict->m_ppEntries[j];
                out->m_pPackage = self->m_slots[i].m_pPackage;
                out->m_fh = self->m_slots[i].m_fh;
                found = true;
                goto done;
            }
        }
    }
done:
    Unk_SpinLockRelease(&self->m_lock.m_word);
    return found;
}

// @func 0x00ac9380
// UNRESOLVED: empty function (single ret), called from sub_0004070; arguments unknown.
void sub_0ac9380(void)
{
}

// @func 0x00ac9390
// UNRESOLVED: empty function (single ret), no callers; arguments unknown.
void sub_0ac9390(void)
{
}

// Is a package (by Unk_Package::field_144) logged in?  Caller: UpdateStreamingState.
// @func 0x00ac93a0
bool sub_0ac93a0(Unk_TexDictMgr *self, uint32_t packageId)
{
    Unk_SpinLockAcquire(&self->m_lock.m_word);
    bool found = false;
    for (uint32_t i = 0; i < self->m_numBusySlots; ++i) {
        if (self->m_slots[i].m_pPackage->field_144 == packageId) {
            found = true;
            break;
        }
    }
    Unk_SpinLockRelease(&self->m_lock.m_word);
    return found;
}

// Wait until no lookup is in flight: count this thread as a reader, wait for the counter to
// reach 1 (sub_0c6b160 mode 0), then drop the count again.
// @func 0x00ac9440
void sub_0ac9440(Unk_TexDictMgr *self)
{
    Tdm_AddReader(self->m_pReaders);
    sub_0c6b160(self->m_pReaders, 1, 0);
    Tdm_RemoveReader(self->m_pReaders);
}

// @func 0x00ac94a0
uint32_t sub_0ac94a0(Unk_TexDictMgr *self)
{
    Unk_SpinLockAcquire(&self->m_generationLock.m_word);
    const uint32_t generation = self->m_dictionaryGeneration;
    Unk_SpinLockRelease(&self->m_generationLock.m_word);
    return generation;
}

// @func 0x00ac9520
void sub_0ac9520(Unk_TexDictMgr *self)
{
    Unk_SpinLockAcquire(&self->m_generationLock.m_word);
    ++self->m_dictionaryGeneration;
    Unk_SpinLockRelease(&self->m_generationLock.m_word);
}

// Begin a lookup: count a reader and return the generation to pass to the UnGuarded*
// functions.  Callers: sub_0b04f80, sub_0b07a90, Update2 (each pairs it with sub_0ac9630).
// @func 0x00ac95a0
uint32_t sub_0ac95a0(Unk_TexDictMgr *self)
{
    Tdm_AddReader(self->m_pReaders);
    Unk_SpinLockAcquire(&self->m_generationLock.m_word);
    const uint32_t generation = self->m_dictionaryGeneration;
    Unk_SpinLockRelease(&self->m_generationLock.m_word);
    return generation;
}

// End a lookup.
// @func 0x00ac9630
void sub_0ac9630(Unk_TexDictMgr *self)
{
    Tdm_RemoveReader(self->m_pReaders);
}

// Copy the current lookup buffer (entries, count and table) into the next one.
// @func 0x00ac9650
void sub_0ac9650(Unk_TexDictMgr *self)
{
    const uint32_t nextLookup = ~self->m_dictionaryGeneration & 1;
    const uint32_t curLookup = self->m_dictionaryGeneration & 1;
    memcpy(self->m_entries[nextLookup], self->m_entries[curLookup],
           (uint64_t)self->m_numTextureEntries[curLookup] * 8);

    Unk_TexDictTable *src = &self->m_tables[curLookup];
    Unk_TexDictTable *dst = &self->m_tables[nextLookup];
    TdmIter it = src->Begin();
    TdmNode *srcEnd = src->EndNode();

    // Clear dst: the per-node walk has an empty body (trivial node destructor), then the node
    // pool is relinked and the buckets are zeroed.
    for (TdmIter d = dst->Begin(); d.node != dst->EndNode(); Tdm_Advance(d)) {
    }
    dst->RelinkPool();
    memset(dst->m_buckets, 0, (int64_t)(int32_t)dst->m_numBuckets * 8);

    for (; it.node != srcEnd; Tdm_Advance(it))
        sub_0ac9aa0(dst, it.node->key, it.node->value, 1);

    self->m_numTextureEntries[nextLookup] = self->m_numTextureEntries[curLookup];
}

// @func 0x00ac9840
uint32_t UnGuardedGetNumEntries(Unk_TexDictMgr *self, uint32_t generation)
{
    RECON_ASSERT(self->m_dictionaryGeneration == generation,
                 "generation == m_dictionaryGeneration", TDM_FILE, "UnGuardedGetNumEntries", 0x19c);
    return self->m_numTextureEntries[generation & 1];
}

// Local lookup key for this TU. The table stores the numerical ID.
struct Unk_TextureIndexKey
{
    uint32_t id;
    Unk_TextureIndexKey(uint32_t value) : id(value) {}
};

// Q14: Hash the lookup key itself and compare its ID during the bucket walk.
static inline Unk_TexDictTable::Iter FindTextureIndex(const Unk_TexDictTable& table, Unk_TextureIndexKey key)
{
    uint32_t hash = sub_0c685e0(&key, sizeof(key), 0x811c9dc5u);
    auto bucket = &table.m_buckets[(int32_t)(hash % table.m_numBuckets)];
    for (auto node = *bucket; node; node = node->next) {
        if (node->key == key.id)
            return {bucket, node};
    }
    return table.End();
}

// Index of a texture id in the lookup buffers, 0xffffffff if absent.  Caller: sub_0b099d0.
// @func 0x00ac98a0
uint32_t UnGuardedFindTextureIndex(Unk_TexDictMgr *self, uint32_t id, uint32_t generation)
{
    RECON_ASSERT(self->m_dictionaryGeneration == generation,
                 "generation == m_dictionaryGeneration", TDM_FILE, "UnGuardedFindTextureIndex",
                 0x1a3);
    const Unk_TexDictTable &table = self->m_tables[self->m_dictionaryGeneration & 1];
    TdmIter it = FindTextureIndex(table, id);
    if (it.node == table.EndNode())
        return 0xffffffffu;
    return it.node->value;
}

// Callers: sub_0b04f80, sub_0b099d0.
// @func 0x00ac9970
void UnGuardedFindTextureIndexAndDictionary(Unk_TexDictMgr *self, uint32_t *pIndex,
                                            uint32_t *pPackageId, uint64_t *pData, uint32_t id,
                                            uint32_t generation)
{
    RECON_ASSERT(self->m_dictionaryGeneration == generation,
                 "generation == m_dictionaryGeneration", TDM_FILE,
                 "UnGuardedFindTextureIndexAndDictionary", 0x1b1);
    const uint32_t lookup = self->m_dictionaryGeneration & 1;
    *pIndex = 0xffffffffu;
    *pPackageId = 0;
    *pData = 0xffffffffffffffffull;
    const Unk_TexDictTable &table = self->m_tables[lookup];
    TdmIter it = FindTextureIndex(table, id);
    if (it.node != table.EndNode()) {
        *pIndex = it.node->value;
        *pPackageId = self->m_entries[lookup][*pIndex]->m_packageId;
        *pData = self->m_entries[lookup][*pIndex]->m_data;
    }
}

// Out-of-line hash table Insert (header '.\corelib/containers/hashtable.h', line 0x1b4) as
// used by this TU: no lookup of an existing key (multimap), the new node goes to the head of
// its bucket.  'mode' (always 1 here) is not read.
// @func 0x00ac9aa0
TdmIter sub_0ac9aa0(Unk_TexDictTable *table, uint32_t key, const uint32_t &value, int mode)
{
    (void)mode;
    TdmNode **bucket = table->BucketFor(key);
    RECON_ASSERTF(table->m_pDeadList != NULL, "m_pDeadList != NULL",
                  ".\\corelib/containers/hashtable.h", "Insert", 0x1b4, "Hash table overflow");
    TdmNode *node = table->m_pDeadList;
    table->m_pDeadList = node->next;
    node->key = key;
    node->value = value;
    node->prev = NULL;
    if (*bucket) {
        node->next = *bucket;
        (*bucket)->prev = node;
        *bucket = node;
    } else {
        *bucket = node;
        node->next = NULL;
    }
    TdmIter r = { bucket, node };
    return r;
}

// g_17aaa40's constructor, inlined into the static initializer below.  m_numBusySlots is not
// written (the object is in .bss).
inline Unk_TexDictMgr::Unk_TexDictMgr()
{
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
    m_lock.field_10 = 0;
    for (int i = 0; i < 2; ++i) {
        m_tables[i].m_buckets = NULL;
        m_tables[i].m_pDeadList = NULL;
        m_tables[i].m_numBuckets = 0;
        m_tables[i].m_initialized = false;
    }
    __sync_lock_test_and_set(&m_generationLock.m_word, (int64_t)0);
    m_generationLock.field_10 = 0;
    for (int i = 0; i < 30; ++i) {
        m_slots[i].m_pDict = NULL;
        m_slots[i].m_pPackage = NULL;
        m_slots[i].m_fh = 0;
    }
    m_dictionaryGeneration = 0;
    field_4d8 = 0;
    m_numTextureEntries[0] = 0;
    m_numTextureEntries[1] = 0;
}

// @func 0x00ac9b90 sym=_GLOBAL__sub_I_texture_dictionary_manager.cpp
// Static initializer (init_array slot 0x1555408): constructs g_17aaa40.
Unk_TexDictMgr g_17aaa40;
