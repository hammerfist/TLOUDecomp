// texture-mgr-base.cpp
// Original path: shared/src/ndlib/render/interface/texture-mgr-base.cpp (TU 1295)
// Evidence: __FILE__ string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/
//   interface/texture-mgr-base.cpp' in the asserts; 'TextureMgr::CreateDdsTextureFromMemory()'
//   in the DDS error messages.
// Address range 0x0aff330 - 0x0b02ead, 34 functions; all reconstructed here.
// Reconstructed by render-1.
//
// The texture manager (one instance, g_1820740): 0x2000 loaded-texture slots
// (Unk_LoadedTexture, unk/render.h) guarded by a spin lock ('m_accessLock' [N]), bit sets of the
// used slots, a uid -> slot hash table, and two release queues that free a texture only once
// the frame that queued it is finished (sub_09b2010).  Functions named 'Unguarded...' expect the
// lock to be held; the others take it.
//
// DumpCsvStats (0xb02560), which writes the CSV report through the file system, was added by
// render-35; the TU is complete.

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"           // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/hashtable.h"        // Unk_HashTable
#include "unk/startup.h"          // PushAllocator, PopAllocator, Unk_JobHandle
#include "unk/corelib-memory.h"   // sub_0c7d370, sub_0c81070
#include "unk/ndlib-util.h"       // sub_09b1f00, GetCurrentFrameNumber, sub_09b2010
#include "unk/render.h"
#include "unk/ndlib-io.h"         // Unk_FileSystem, sub_037d320 (render-35)
#include "../../../corelib/job/job-system.h"   // sub_0c6a5e0

#define TMB_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/interface/texture-mgr-base.cpp"

static const uint32_t kFourccDds = 0x20534444;       // 'DDS ' ('FOURCC_DDS' [N])
static const uint32_t kFourccDxt5 = 0x35545844;      // 'DXT5'; 'DXT1' | 0x04000000 is the same value
static const uint32_t kDdsRequired = 0x1007;         // 'kRequired' [N]: caps, height, width, pixel format

// File-local layout of the manager: no other TU reads inside it (they pass it as void*).
struct Tmb_ReleaseItem          // release queue entry [V 0xb00f07: frame << 32 | index]
{
    uint32_t m_index;
    uint32_t m_frame;
};

struct Tmb_Map2DReleaseItem     // Map2D release queue entry, 0x10 bytes [V 0xb0113d]
{
    void*    m_texture;
    uint32_t m_frame;
    uint8_t  pad_0c[4];
};

struct Tmb_SortedEntry          // sorted uid -> value table entry [V 0xb00380]
{
    uint32_t m_key;
    uint32_t m_value;
};

struct Unk_TexMgr               // 0x1015b0 bytes [I: last field touched +0x1015a8]
{
    Unk_SpinLock      m_accessLock;            // +0x00 [N 'm_accessLock.IsLocked()']
    Unk_SpinLock      m_20;                    // +0x20 [V] cleared by the constructor
    uint64_t          m_40;                    // +0x40 [V] cleared by the constructor
    int32_t           m_numLoaded;             // +0x48 [V]
    uint8_t           pad_4c[4];
    Unk_HashTable<uint32_t, uint32_t> m_uidToIndex;   // +0x50 [V]
    uint64_t          m_used[0x80];            // +0x98 [V] one bit per slot
    uint64_t          m_has2d[0x80];           // +0x498 [V] slot has m_texture
    uint64_t          m_hasVolume[0x80];       // +0x898 [V] slot has m_volume and m_58
    uint64_t          m_c98[0x80];             // +0xc98 [V] cleared when the slot is queued for release
    uint64_t          m_1098[0x80];            // +0x1098 [V] cleared by the constructor only
    uint8_t           pad_1498[8];
    Unk_SpinLock      m_14a0;                  // +0x14a0 [V] cleared by the constructor
    Unk_LoadedTexture m_textures[kMaxLoadedTextures];   // +0x14c0 [V]
    uint32_t          m_d14c0;                 // +0xd14c0 [V] cleared by Init
    uint8_t           pad_d14c4[4];
    Unk_JobHandle*    m_d14c8;                 // +0xd14c8 [V] counter from sub_0c6a5e0
    int32_t           m_relHead;               // +0xd14d0 [V]
    int32_t           m_relTail;               // +0xd14d4 [V]
    int32_t           m_relCount;              // +0xd14d8 [V]
    uint8_t           pad_d14dc[4];
    Tmb_ReleaseItem*  m_relData;               // +0xd14e0 [V]
    int32_t           m_relCapacity;           // +0xd14e8 [V] 0x2000
    Tmb_ReleaseItem   m_relStorage[0x2000];    // +0xd14ec [V]
    uint8_t           pad_e14ec[4];
    int32_t           m_mapHead;               // +0xe14f0 [V]
    int32_t           m_mapTail;               // +0xe14f4 [V]
    int32_t           m_mapCount;              // +0xe14f8 [V]
    uint8_t           pad_e14fc[4];
    Tmb_Map2DReleaseItem* m_mapData;           // +0xe1500 [V]
    int32_t           m_mapCapacity;           // +0xe1508 [V] 0x2000
    uint8_t           pad_e150c[4];
    Tmb_Map2DReleaseItem m_mapStorage[0x2000]; // +0xe1510 [V]
    bool              m_101510;                // +0x101510 [V] set by Init
    uint8_t           pad_101511[3];
    Tmb_SortedEntry   m_sortedStorage[16];     // +0x101514 [V]
    uint8_t           pad_101594[4];
    Tmb_SortedEntry*  m_sortedEntries;         // +0x101598 [V]
    uint64_t          m_sortedCapacity;        // +0x1015a0 [V] 16
    uint64_t          m_sortedCount;           // +0x1015a8 [V]
};

static_assert(sizeof(Unk_LoadedTexture) == 0x68, "Unk_LoadedTexture size");
static_assert(offsetof(Unk_TexMgr, m_uidToIndex) == 0x50, "m_uidToIndex");
static_assert(offsetof(Unk_TexMgr, m_14a0) == 0x14a0, "m_14a0");
static_assert(offsetof(Unk_TexMgr, m_textures) == 0x14c0, "m_textures");
static_assert(offsetof(Unk_TexMgr, m_relStorage) == 0xd14ec, "m_relStorage");
static_assert(offsetof(Unk_TexMgr, m_mapStorage) == 0xe1510, "m_mapStorage");
static_assert(offsetof(Unk_TexMgr, m_sortedStorage) == 0x101514, "m_sortedStorage");
static_assert(offsetof(Unk_TexMgr, m_sortedCount) == 0x1015a8, "m_sortedCount");

static inline Unk_TexMgr* Tmb(void* p)
{
    return (Unk_TexMgr*)p;
}

static inline void Tmb_Lock(Unk_TexMgr* self)
{
    Unk_SpinLockAcquire(&self->m_accessLock.m_word);
}

static inline void Tmb_Unlock(Unk_TexMgr* self)
{
    Unk_SpinLockRelease(&self->m_accessLock.m_word);
}

static inline bool Tmb_IsLocked(const Unk_TexMgr* self)
{
    return self->m_accessLock.m_word != 0;
}

static inline void Tmb_ClearLock(Unk_SpinLock* pLock)
{
    __sync_lock_test_and_set(&pLock->m_word, (int64_t)0);
    pLock->field_10 = 0;
}

// --- bit sets of 0x2000 bits (inlined iteration, [V 0xb006a0, 0xb00758]) ---------------------------
static inline int32_t Tmb_LowestIndex(uint64_t word, uint64_t base)
{
    return (int32_t)((base | 63) - (uint64_t)__builtin_clzll(word & (0 - word)));
}

static inline int32_t Tmb_FirstSet(const uint64_t* bits)
{
    for (uint32_t w = 0; w <= 0x7f; ++w)
        if (bits[w])
            return Tmb_LowestIndex(bits[w], (uint64_t)w << 6);
    return -1;
}

static inline int32_t Tmb_NextSet(const uint64_t* bits, int64_t index)
{
    uint64_t w = (uint64_t)index >> 6;
    const uint64_t bit = 1ull << (index & 63);
    const uint64_t rest = bits[w] & ~((bit - 1) | bit);
    if (rest)
        return Tmb_LowestIndex(rest, (uint64_t)index);
    for (++w; w <= 0x7f; ++w)
        if (bits[w])
            return Tmb_LowestIndex(bits[w], w << 6);
    return -1;
}

static inline int32_t Tmb_FirstClear(const uint64_t* bits)
{
    for (uint64_t w = 0; w < 0x80; ++w) {
        const uint64_t x = bits[w];
        const uint64_t low = ~x & (x + 1);
        if (low)
            return (int32_t)(((w << 6) | 63) - (uint64_t)__builtin_clzll(low));
    }
    return -1;
}

static inline void Tmb_ClearBit(uint64_t* bits, uint32_t index)
{
    bits[index >> 6] &= ~(1ull << (index & 63));
}

// --- the sorted uid table (map-array style: lower bound, signed halving, unsigned keys) -----------
static inline int32_t Tmb_LowerBound(const Unk_TexMgr* self, uint32_t key)
{
    int32_t lo = 0;
    int32_t n = (int32_t)self->m_sortedCount;
    while (n > 0) {
        const int32_t half = n / 2;
        const int32_t mid = lo + half;
        if (self->m_sortedEntries[mid].m_key < key) {
            lo = mid + 1;
            n = n - half - 1;
        } else {
            n = half;
        }
    }
    return lo;
}

// Insert if absent and not full (no assert, no overwrite) [V 0xaff8d0..0xaff97f].
static inline void Tmb_SortedInsert(Unk_TexMgr* self, uint32_t key, uint32_t value)
{
    const int32_t i = Tmb_LowerBound(self, key);
    const uint64_t count = self->m_sortedCount;
    if ((uint64_t)(int64_t)i < count && self->m_sortedEntries[i].m_key == key)
        return;
    if (count >= self->m_sortedCapacity)
        return;
    if ((int32_t)count > i)
        for (int64_t j = (int32_t)count; j > i; --j)
            self->m_sortedEntries[j] = self->m_sortedEntries[j - 1];
    self->m_sortedEntries[i].m_key = key;
    self->m_sortedEntries[i].m_value = value;
    ++self->m_sortedCount;
}

// The value of a key, 0 when absent (the end-iterator test is redundant) [V 0xb00365].
static inline uint32_t Tmb_SortedGet(const Unk_TexMgr* self, uint32_t key)
{
    const int64_t i = Tmb_LowerBound(self, key);
    const uint64_t count = self->m_sortedCount;
    const Tmb_SortedEntry* e = self->m_sortedEntries;
    if ((uint64_t)i < count && e[i].m_key == key && (uint64_t)i != count)
        return e[i].m_value;
    return 0;
}

// Slot bookkeeping shared by AddTexture and FinalizeLoad [V 0xb002a2, 0xb00441].
static inline void Tmb_UpdateSlotBits(Unk_TexMgr* self, const Unk_LoadedTexture* t, uint32_t index)
{
    const uint64_t bit = 1ull << (index & 63);
    const uint32_t w = index >> 6;
    if (t->m_texture) {
        self->m_has2d[w] |= bit;
    } else {
        self->m_has2d[w] &= ~bit;
        if (t->m_volume) {
            if (t->m_58)
                self->m_hasVolume[w] |= bit;
            else
                self->m_hasVolume[w] &= ~bit;
        }
    }
}

static inline uint32_t Tmb_SlotIndex(const Unk_TexMgr* self, const Unk_LoadedTexture* t)
{
    return (uint32_t)(t - self->m_textures);
}

static inline void Tmb_UnguardedQueueTextureRelease(Unk_TexMgr* self, Unk_LoadedTexture* t, uint32_t frame)
{
    RECON_ASSERT(Tmb_IsLocked(self), "m_accessLock.IsLocked()", TMB_FILE, "QueueTextureRelease", 0x114);
    const uint32_t index = Tmb_SlotIndex(self, t);
    Tmb_ClearBit(self->m_c98, index);
    Tmb_ClearBit(self->m_hasVolume, index);
    const int32_t i = self->m_relTail;
    ++self->m_relCount;
    self->m_relTail = i + 1 == self->m_relCapacity ? 0 : i + 1;
    self->m_relData[i].m_index = index;
    self->m_relData[i].m_frame = frame;
}

static inline void Tmb_UnguardedQueueMap2DRelease(Unk_TexMgr* self, void* pTexture, uint32_t frame)
{
    RECON_ASSERT(Tmb_IsLocked(self), "m_accessLock.IsLocked()", TMB_FILE, "UnguardedQueueMap2DRelease", 0x10a);
    const int32_t i = self->m_mapTail;
    ++self->m_mapCount;
    self->m_mapTail = i + 1 == self->m_mapCapacity ? 0 : i + 1;
    self->m_mapData[i].m_texture = pTexture;
    self->m_mapData[i].m_frame = frame;
}

static inline void Tmb_UnguardedTryAddReference(Unk_TexMgr* self, Unk_LoadedTexture* t)
{
    RECON_ASSERT(Tmb_IsLocked(self), "m_accessLock.IsLocked()", TMB_FILE, "UnguardedTryAddReference", 0xc5);
    if (t->m_refCount != 0)
        t->m_refCount = t->m_refCount + 1;
}

// INFERRED inline string equality (a byte loop in the original) [V 0xb00704].
static inline bool Tmb_StrEqual(const char* a, const char* b)
{
    while (*a && *b && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}


// @func 0x00aff330 sym=_ZL11sub_0aff330PcmPKcz
// @func 0x00aff3f0 sym=_ZL11sub_0aff3f0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aff330, sub_0aff3f0)

// @func 0x00aff510
// Constructor.
void sub_0aff510(void* pTexMgr)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    Tmb_ClearLock(&self->m_accessLock);
    Tmb_ClearLock(&self->m_20);
    self->m_40 = 0;
    self->m_numLoaded = 0;
    self->m_uidToIndex.m_numBuckets = 0;
    self->m_uidToIndex.m_initialized = false;
    self->m_uidToIndex.m_buckets = NULL;
    self->m_uidToIndex.m_pDeadList = NULL;
    memset(self->m_used, 0, 0x1400);   // the five bit sets
    Tmb_ClearLock(&self->m_14a0);
    for (uint32_t i = 0; i < kMaxLoadedTextures; ++i)
        sub_0b04330(&self->m_textures[i]);

    self->m_d14c8 = NULL;
    self->m_relHead = 0;
    self->m_relTail = 0;
    self->m_relCount = 0;
    self->m_relData = self->m_relStorage;
    self->m_relCapacity = 0x2000;

    self->m_mapHead = 0;
    self->m_mapTail = 0;
    self->m_mapCount = 0;
    self->m_mapData = NULL;
    self->m_mapCapacity = 0;
    for (uint32_t i = 0; i < 0x2000; ++i)
        self->m_mapStorage[i].m_texture = NULL;
    self->m_mapData = self->m_mapStorage;
    self->m_mapCapacity = 0x2000;

    for (uint32_t i = 0; i < 16; ++i) {
        self->m_sortedStorage[i].m_key = 0;
        self->m_sortedStorage[i].m_value = 0;
    }
    self->m_sortedEntries = NULL;
    self->m_sortedCapacity = 0;
    self->m_sortedCount = 0;
    memset(self->m_used, 0, sizeof(self->m_used));
}

// @func 0x00aff700
// Init: the uid hash table (0x2000 nodes), a job counter, and the sorted table with twelve
// constant keys, all with value 1 (allocation context 0x36).
// UNRESOLVED: the keys look like 32-bit string ids; their strings are not known.
void sub_0aff700(void* pTexMgr)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    Unk_AllocContext ctx = { 0x36 };
    PushAllocator(&ctx, "", 0, "");
    self->m_d14c0 = 0;
    self->m_uidToIndex.m_initialized = false;
    memset(self->m_used, 0, 0xc00);   // m_used, m_has2d, m_hasVolume
    self->m_uidToIndex.Init(0x2000, "", 0, "");
    self->m_d14c8 = sub_0c6a5e0("", 0, "", 0);
    self->m_101510 = true;
    self->m_sortedEntries = self->m_sortedStorage;
    self->m_sortedCapacity = 16;
    self->m_sortedCount = 0;
    Tmb_SortedInsert(self, 0x3df93353, 1);
    Tmb_SortedInsert(self, 0x6aa1657c, 1);
    Tmb_SortedInsert(self, 0x9e9bfc7e, 1);
    Tmb_SortedInsert(self, 0x46b7cdc8, 1);
    Tmb_SortedInsert(self, 0x9923a017, 1);
    Tmb_SortedInsert(self, 0xaefc9844, 1);
    Tmb_SortedInsert(self, 0xb44d387b, 1);
    Tmb_SortedInsert(self, 0xcca04c4f, 1);
    Tmb_SortedInsert(self, 0xd4056b2b, 1);
    Tmb_SortedInsert(self, 0xe3dc3763, 1);
    Tmb_SortedInsert(self, 0xe752a6d5, 1);
    Tmb_SortedInsert(self, 0x624768a5, 1);
    PopAllocator();
}

// @func 0x00b00080
// Copy a texture description into a free slot (the slot keeps its reuse counter, m_5c + 1)
// and register its uid.  Returns the slot.
Unk_LoadedTexture* AddTexture(void* pTexMgr, const Unk_LoadedTexture* pTexture)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    Tmb_Lock(self);
    const int32_t index = Tmb_FirstClear(self->m_used);
    RECON_ASSERT(index >= 0, "index >= 0", TMB_FILE, "AddTexture", 0x4c);
    const uint64_t bit = 1ull << (index & 63);
    self->m_used[(uint64_t)(int64_t)index >> 6] |= bit;
    ++self->m_numLoaded;
    Unk_LoadedTexture* slot = &self->m_textures[index];
    const uint32_t reuse = slot->m_5c;
    memcpy(slot, pTexture, offsetof(Unk_LoadedTexture, pad_64));   // INFERRED: 0x64 bytes are copied
    if (slot->m_inTable) {
        RECON_ASSERT(slot->m_uid != 0, "pTexture->m_uid != 0", TMB_FILE, "AddTexture", 0x55);
        RECON_ASSERT(slot->m_uid != ~0u, "pTexture->m_uid != ~0", TMB_FILE, "AddTexture", 0x56);
        const uint32_t value = (uint32_t)index;
        self->m_uidToIndex.Insert(slot->m_uid, value, 1);
    }
    Tmb_UpdateSlotBits(self, pTexture, (uint32_t)index);
    slot->m_5c = reuse + 1;
    Tmb_Unlock(self);
    return slot;
}

// @func 0x00b00320
// The sorted table's value for `uid`, 0 when absent.
uint32_t sub_0b00320(const void* pTexMgr, uint32_t uid)
{
    return Tmb_SortedGet((const Unk_TexMgr*)pTexMgr, uid);
}

// @func 0x00b00390
void FinalizeLoad(void* pTexMgr, Unk_LoadedTexture* pTexture)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    Tmb_Lock(self);
    const int32_t index = (int32_t)(pTexture - self->m_textures);
    RECON_ASSERT(index >= 0, "index >= 0", TMB_FILE, "FinalizeLoad", 0x7b);
    Tmb_UpdateSlotBits(self, pTexture, (uint32_t)index);
    sub_0b43d20(&pTexture->m_view, (int16_t)index);
    pTexture->m_loaded = true;
    pTexture->m_38 = Tmb_SortedGet(self, pTexture->m_uid);
    Tmb_Unlock(self);
}

// @func 0x00b00520
// A loaded texture by name, else load a .tga or .dds file.
Unk_LoadedTexture* LoadDebugTexture(void* pTexMgr, Unk_GfxDevice* pDevice, const char* name, bool mips,
                                    uint32_t format)
{
    Unk_LoadedTexture* found = sub_0b00650(pTexMgr, name);
    if (found)
        return found;
    const uint32_t len = (uint32_t)strlen(name);
    const char c0 = name[len - 3];
    // Q14: the 't' test is written first; the original compares 'd' first [V 0xb00561].
    if (c0 == 't') {
        if (name[len - 2] == 'g' && name[len - 1] == 'a' && name[len] == 0)
            return sub_0b00810(pTexMgr, pDevice, name, mips, format);
    } else if (c0 == 'd') {
        if (name[len - 2] == 'd' && name[len - 1] == 's' && name[len] == 0) {
            struct Ndgi_MemType { uint32_t m_asInt; };   // INFERRED: 4-byte object at rbp-0x30
            Ndgi_MemType memType = { 0xe };
            return sub_0b00920(pTexMgr, pDevice, &memType.m_asInt, name, false);
        }
    }
    RECON_ASSERT(false, "0", TMB_FILE, "LoadDebugTexture", 0xa8);
    return NULL;
}

// @func 0x00b00650
// A loaded texture whose m_fileName equals `name` (none in this build, where names are NULL).
Unk_LoadedTexture* sub_0b00650(void* pTexMgr, const char* name)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    Tmb_Lock(self);
    Unk_LoadedTexture* result = NULL;
    for (int32_t i = Tmb_FirstSet(self->m_used); i >= 0; i = Tmb_NextSet(self->m_used, i)) {
        const char* fileName = self->m_textures[i].m_fileName;
        if (fileName && Tmb_StrEqual(fileName, name)) {
            result = &self->m_textures[i];
            break;
        }
    }
    Tmb_Unlock(self);
    return result;
}

// @func 0x00b00810
// Load a .tga file (sub_0ba0320); format 0 means 0x1c.
Unk_LoadedTexture* sub_0b00810(void* pTexMgr, Unk_GfxDevice* pDevice, const char* name, bool mips, uint32_t format)
{
    uint32_t fileSize;
    void* texture = (void*)sub_0ba0320(pDevice, name, mips, &fileSize);
    if (!texture)
        return NULL;
    const uint32_t viewFormat = format ? format : 0x1c;
    Unk_LoadedTexture desc;
    sub_0b04330(&desc);
    memset(&desc, 0, sizeof(desc));
    Unk_AllocContext ctx = { 8 };
    desc.m_fileName = sub_0b3aa30(name, &ctx);
    desc.m_refCount = 1;
    desc.m_28 = 0;
    desc.m_30 = 0;
    desc.m_34 = 0;
    desc.m_texture = texture;
    sub_0b40af0(&desc.m_view, pDevice, texture, viewFormat, 0);
    sub_0b2ddd0(&desc.m_view, name);
    return AddTexture(pTexMgr, &desc);
}

// @func 0x00b00920
// Load a .dds file.  Original behaviour kept: nothing is freed when the read fails.
Unk_LoadedTexture* sub_0b00920(void* pTexMgr, Unk_GfxDevice* pDevice, const uint32_t* pMemType, const char* name,
                               bool srgb)
{
    Unk_FileData file = {};
    if (!sub_0c1ed20(&file, name))
        return NULL;
    const uint32_t memType = *pMemType;
    Unk_LoadedTexture desc;
    sub_0b04330(&desc);
    memset(&desc, 0, sizeof(desc));
    Unk_LoadedTexture* result = NULL;
    if (CreateDdsTextureFromMemory(pDevice, &desc.m_view, &memType, file.m_00, (int64_t)file.m_08, 0, NULL, NULL,
                                   NULL, &desc.m_texture, NULL, srgb)) {
        Unk_AllocContext ctx = { 8 };
        desc.m_uid = 0;
        *(uint32_t*)((uint8_t*)&desc + 0x40) = 1;   // m_refCount = 1, m_inTable = 0 [V 0xb00a2c]
        desc.m_fileName = sub_0b3aa30(name, &ctx);
        desc.m_28 = 0;
        desc.m_30 = 0;
        desc.m_34 = 0;
        result = AddTexture(pTexMgr, &desc);
    }
    if (result) {
        if (result->m_view)
            sub_0b2ddd0(&result->m_view, name);
        if (result->m_texture)
            sub_0b2dbb0((uint64_t*)&result->m_texture, name);
        if (result->m_volume)
            sub_0b2dbb0((uint64_t*)&result->m_volume, name);
    }
    sub_0c1ecf0(&file);
    return result;
}

// @func 0x00b00ad0
// Add a reference (always).
void sub_0b00ad0(void* pTexMgr, Unk_LoadedTexture* pTexture)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    Tmb_Lock(self);
    pTexture->m_refCount = pTexture->m_refCount + 1;
    Tmb_Unlock(self);
}

// @func 0x00b00b50
// Add a reference unless the count is already 0.
void sub_0b00b50(void* pTexMgr, Unk_LoadedTexture* pTexture)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    Tmb_Lock(self);
    Tmb_UnguardedTryAddReference(self, pTexture);
    Tmb_Unlock(self);
}

// @func 0x00b00c10
void UnguardedTryAddReference(void* pTexMgr, Unk_LoadedTexture* pTexture)
{
    Tmb_UnguardedTryAddReference(Tmb(pTexMgr), pTexture);
}

// @func 0x00b00c80
int32_t sub_0b00c80(void* pTexMgr, Unk_LoadedTexture* pTexture)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    Tmb_Lock(self);
    const int32_t refCount = UnguardedUnlink(self, pTexture);
    Tmb_Unlock(self);
    return refCount;
}

// @func 0x00b00cf0
// Drop a reference; at 0 remove the uid from the hash table and queue the slot for release
// with the current frame.  Returns the reference count.
int32_t UnguardedUnlink(void* pTexMgr, Unk_LoadedTexture* pTexture)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    RECON_ASSERT(Tmb_IsLocked(self), "m_accessLock.IsLocked()", TMB_FILE, "UnguardedUnlink", 0xd8);
    RECON_ASSERT(pTexture->m_refCount != 0, "pLoadedTexture->m_refCount != 0", TMB_FILE, "UnguardedUnlink", 0xd9);
    const uint64_t frame = *(const uint64_t*)sub_09b1f00();
    if (pTexture->m_refCount > 0)
        pTexture->m_refCount = pTexture->m_refCount - 1;
    const int32_t refCount = pTexture->m_refCount;
    if (refCount != 0)
        return refCount;
    if (pTexture->m_inTable) {
        Unk_HashTable<uint32_t, uint32_t>::Iter it = self->m_uidToIndex.Find(pTexture->m_uid);
        if (it.node != self->m_uidToIndex.EndNode())
            self->m_uidToIndex.Erase(it);
    }
    pTexture->m_inTable = 0;
    Tmb_UnguardedQueueTextureRelease(self, pTexture, (uint32_t)frame);
    return refCount;
}

// @func 0x00b00f30
void QueueTextureRelease(void* pTexMgr, Unk_LoadedTexture* pTexture, uint32_t frame)
{
    Tmb_UnguardedQueueTextureRelease(Tmb(pTexMgr), pTexture, frame);
}

// @func 0x00b01010
Unk_LoadedTexture* GetTexture(void* pTexMgr, uint32_t textureIndex)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    RECON_ASSERT(textureIndex < kMaxLoadedTextures, "textureIndex < kMaxLoadedTextures", TMB_FILE, "GetTexture", 0xfc);
    return &self->m_textures[textureIndex];
}

// @func 0x00b01070
void sub_0b01070(void* pTexMgr, void* pTexture, uint32_t frame)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    Tmb_Lock(self);
    Tmb_UnguardedQueueMap2DRelease(self, pTexture, frame);
    Tmb_Unlock(self);
}

// @func 0x00b01160
void UnguardedQueueMap2DRelease(void* pTexMgr, void* pTexture, uint32_t frame)
{
    Tmb_UnguardedQueueMap2DRelease(Tmb(pTexMgr), pTexture, frame);
}

// @func 0x00b011f0
void sub_0b011f0(void* pTexMgr)
{
    UnguardedProcessTextureReleaseQueue(pTexMgr);
    sub_0b01410(pTexMgr);
}

// @func 0x00b01210
// Release the queued slots whose frame is finished (sub_09b2010), oldest first.
void UnguardedProcessTextureReleaseQueue(void* pTexMgr)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    GetCurrentFrameNumber();   // result unused in the original
    uint64_t lastFrame = ~0ull;
    while (self->m_relCount != 0) {
        const int32_t peek = self->m_relCount > 0 ? self->m_relHead : -1;
        if (lastFrame != self->m_relData[peek % self->m_relCapacity].m_frame) {
            const int32_t again = self->m_relCount > 0 ? self->m_relHead : -1;
            lastFrame = self->m_relData[again % self->m_relCapacity].m_frame;
            if (!sub_09b2010((int64_t)lastFrame))
                break;
        }
        const int32_t i = self->m_relHead;
        --self->m_relCount;
        const int32_t next = i + 1;
        self->m_relHead = next - (next < self->m_relCapacity ? 0 : self->m_relCapacity);
        Unk_LoadedTexture* t = &self->m_textures[self->m_relData[i].m_index];
        RECON_ASSERT(t->m_refCount == 0, "pLoadedTexture->m_refCount == 0", TMB_FILE,
                     "UnguardedProcessTextureReleaseQueue", 0x15f);
        sub_0b04370(t);
        sub_0b3aa40(t->m_fileName);
        t->m_fileName = NULL;
        sub_0b3aa40(t->m_20);
        t->m_20 = NULL;
        const int32_t index = (int32_t)(t - self->m_textures);
        RECON_ASSERT((uint32_t)index < kMaxLoadedTextures, "index >= 0 && index < kMaxLoadedTextures", TMB_FILE,
                     "UnguardedProcessTextureReleaseQueue", 0x180);
        Tmb_ClearBit(self->m_used, (uint32_t)index);
        Tmb_ClearBit(self->m_has2d, (uint32_t)index);
        --self->m_numLoaded;
        t->m_uid = ~0u;
        t->m_loaded = false;
    }
}

// @func 0x00b01410
// Release the queued Map2D textures whose frame is finished.
void sub_0b01410(void* pTexMgr)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    GetCurrentFrameNumber();   // result unused in the original
    uint64_t lastFrame = ~0ull;
    while (self->m_mapCount != 0) {
        const int32_t peek = self->m_mapCount > 0 ? self->m_mapHead : -1;
        if (lastFrame != self->m_mapData[peek % self->m_mapCapacity].m_frame) {
            const int32_t again = self->m_mapCount > 0 ? self->m_mapHead : -1;
            lastFrame = self->m_mapData[again % self->m_mapCapacity].m_frame;
            if (!sub_09b2010((int64_t)lastFrame))
                break;
        }
        const int32_t i = self->m_mapHead;
        --self->m_mapCount;
        const int32_t next = i + 1;
        self->m_mapHead = next - (next < self->m_mapCapacity ? 0 : self->m_mapCapacity);
        sub_0b3fbf0(&self->m_mapData[i].m_texture);
    }
}

// @func 0x00b014f0
// Release every used slot, clear the used and 2D bit sets, and free the hash table.
// Original behaviour kept: the slots' uids and the release queues are left as they are.
void sub_0b014f0(void* pTexMgr)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    Tmb_Lock(self);
    for (int32_t i = Tmb_FirstSet(self->m_used); i >= 0; i = Tmb_NextSet(self->m_used, i)) {
        Unk_LoadedTexture* t = &self->m_textures[i];
        sub_0b04370(t);
        if (t->m_fileName) {
            sub_0c81070(t->m_fileName);
            t->m_fileName = NULL;
        }
        if (t->m_20) {
            sub_0c81070(t->m_20);
            t->m_20 = NULL;
        }
        t->m_inTable = 0;
        --self->m_numLoaded;
    }
    memset(self->m_used, 0, 0x800);   // m_used, m_has2d
    if (self->m_uidToIndex.m_initialized) {
        sub_0c7d370(self->m_uidToIndex.m_buckets, "", 0, "");
        self->m_uidToIndex.m_numBuckets = 0;
        self->m_uidToIndex.m_initialized = false;
        self->m_uidToIndex.m_buckets = NULL;
        self->m_uidToIndex.m_pDeadList = NULL;
    }
    self->m_numLoaded = 0;
    Tmb_Unlock(self);
}

// @func 0x00b016f0
// The slot registered for `uid`, with an extra reference when `addReference`; NULL if none.
// UNRESOLVED: when the hash table has no entry, the original walks every used slot comparing
// m_inTable and m_uid but the comparison has no effect (empty branch [V 0xb01867..0xb01880]).
Unk_LoadedTexture* FindTextureById(void* pTexMgr, uint32_t uid, bool addReference)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    Tmb_Lock(self);
    Unk_LoadedTexture* result = NULL;
    Unk_HashTable<uint32_t, uint32_t>::Iter it = self->m_uidToIndex.Find(uid);
    if (it.node != self->m_uidToIndex.EndNode()) {
        result = &self->m_textures[it.node->value];
        RECON_ASSERT(result->m_uid == uid, "pFoundTexture->m_uid == uid", TMB_FILE, "FindTextureById", 0x1db);
        result->m_refCount = result->m_refCount + (uint8_t)addReference;
    } else {
        for (int32_t i = Tmb_FirstSet(self->m_used); i >= 0; i = Tmb_NextSet(self->m_used, i)) {
            if (self->m_textures[i].m_inTable && self->m_textures[i].m_uid == uid) {
                // empty in the original
            }
        }
    }
    Tmb_Unlock(self);
    return result;
}

// @func 0x00b01920
// A 2D texture of 32-bit texels from memory, with its view.  Returns the view creation's result.
uint32_t sub_0b01920(Unk_GfxDevice* pDevice, void** ppView, const uint32_t* pMemType, const void* pData,
                     uint32_t height, uint32_t width, uint32_t numMips, uint32_t format)
{
    Unk_SubResDesc subRes[numMips];
    for (uint32_t i = 0; i < numMips; ++i) {
        subRes[i].m_data = NULL;
        subRes[i].m_rowPitch = 0;
        subRes[i].m_slicePitch = 0;
    }
    CreateSubResDescription(subRes, 1, numMips, width, height, format, pData, height * width * 4);
    Unk_TextureDesc2d desc;
    uint64_t* d = (uint64_t*)&desc;
    d[0] = (uint16_t)width | (uint32_t)(height << 16) | ((uint64_t)(numMips & 0xff) << 32) | (1ull << 40) |
           ((uint64_t)format << 48);
    d[1] = 0x800010001ull;
    const uint32_t memType = *pMemType;
    void* texture = CreateTextureMap2d(pDevice, &memType, &desc, (const Unk_TextureInitData*)subRes, NULL);
    return sub_0b40af0(ppView, pDevice, texture, format, 0);
}

// @func 0x00b01a60
// Fill one description per (slice, mip): data pointer, row pitch, slice size.  Each slice starts
// 128-byte aligned; formats 0x46..0x53 are block compressed (4x4 blocks).  Returns the bytes used.
uint32_t CreateSubResDescription(Unk_SubResDesc* pOut, uint32_t numSlices, uint32_t numMips, uint32_t width,
                                 uint32_t height, uint32_t format, const void* pData, uint32_t dataSize)
{
    const uint32_t bits = sub_0b28580(format);
    if (!numSlices)
        return 0;
    if (!numMips)
        return 0;
    const bool compressed = format - 0x46 < 0xe;
    uint32_t offset = 0;
    uint32_t base = 0;
    for (uint32_t slice = 0; slice != numSlices; ++slice) {
        offset = (offset + 0x7f) & ~0x7fu;
        for (uint32_t mip = 0; mip != numMips; ++mip) {
            uint32_t w = width >> mip;
            if (w <= 1)
                w = 1;
            uint32_t h = height >> mip;
            if (h <= 1)
                h = 1;
            uint32_t pitch;
            uint32_t size;
            if (compressed) {
                pitch = ((w * 4 + 0xc) & ~0xfu) * bits >> 3;
                size = (uint32_t)(((uint64_t)h + 3) >> 2) * pitch;
            } else {
                pitch = w * bits >> 3;
                size = h * pitch;
            }
            Unk_SubResDesc* s = &pOut[base + mip];
            s->m_data = (const uint8_t*)pData + offset;
            s->m_rowPitch = pitch;
            s->m_slicePitch = size;
            offset += size;
        }
        base += numMips;
    }
    RECON_ASSERT(offset <= dataSize, "offset <= dataSize", TMB_FILE, "CreateSubResDescription", 0x39a);
    return offset;
}

// DDS header fields read here (file offsets) [V 0xb01c6f..0xb01de3].
struct Tmb_DdsHeader
{
    uint32_t m_sign;         // +0x00 [N 'header.m_sign']
    uint32_t m_size;         // +0x04
    uint32_t m_flags;        // +0x08 [N 'header.m_flags']; byte 2 bit 1: mip count, bit 7: depth
    uint32_t m_height;       // +0x0c
    uint32_t m_width;        // +0x10
    uint32_t m_pitch;        // +0x14
    uint32_t m_depth;        // +0x18
    uint32_t m_mipCount;     // +0x1c
    uint8_t  pad_20[0x34];
    uint32_t m_fourCC;       // +0x54 [N 'header.m_ddspf.m_fourCC']
    uint8_t  pad_58[0x28];
};

// @func 0x00b01c10
// A DXT1 / DXT5 texture (2D, or volume when the header has a depth) from a whole DDS file.
bool CreateDdsTextureFromMemory(Unk_GfxDevice* pDevice, void** ppView, const uint32_t* pMemType,
                                const void* pData, int64_t size, uint32_t viewFormat, uint32_t* pOutFormat,
                                uint32_t* pOutWidth, uint32_t* pOutHeight, void** ppTexture, void** ppVolume,
                                bool srgb)
{
    const Tmb_DdsHeader* header = (const Tmb_DdsHeader*)pData;
    RECON_ASSERT(ppView, "pDest", TMB_FILE, "CreateDdsTextureFromMemory", 0x233);
    RECON_ASSERTF((header->m_flags & kDdsRequired) == kDdsRequired, "(header.m_flags & kRequired) == kRequired",
                  TMB_FILE, "CreateDdsTextureFromMemory", 0x269,
                  "TextureMgr::CreateDdsTextureFromMemory() reads corrupted DDS file");
    RECON_ASSERTF(header->m_sign == kFourccDds, "header.m_sign == FOURCC_DDS", TMB_FILE,
                  "CreateDdsTextureFromMemory", 0x26b,
                  "TextureMgr::CreateDdsTextureFromMemory() only only supports DDS files");
    RECON_ASSERTF((header->m_fourCC | 0x4000000) == kFourccDxt5,
                  "header.m_ddspf.m_fourCC == FOURCC_DXT1 || header.m_ddspf.m_fourCC == FOURCC_DXT5", TMB_FILE,
                  "CreateDdsTextureFromMemory", 0x26d,
                  "TextureMgr::CreateDdsTextureFromMemory() only supports DXT1 or DXT5 format");
    const uint8_t flags2 = ((const uint8_t*)&header->m_flags)[2];
    uint32_t numMips = 1;
    if (header->m_mipCount)
        numMips = (flags2 & 2) ? header->m_mipCount : 1;
    const uint32_t height = header->m_height;
    const uint32_t width = header->m_width;
    uint32_t depth = 1;
    if (header->m_depth)
        depth = (flags2 & 0x80) ? header->m_depth : 1;
    const uint32_t format = (uint8_t)srgb + (header->m_fourCC == kFourccDxt5 ? 0x4d : 0x47);

    Unk_SubResDesc subRes[depth * numMips];
    for (uint32_t i = 0; i < depth * numMips; ++i) {
        subRes[i].m_data = NULL;
        subRes[i].m_rowPitch = 0;
        subRes[i].m_slicePitch = 0;
    }
    CreateSubResDescription(subRes, depth, numMips, width, height, format, (const uint8_t*)pData + 0x80,
                            (uint32_t)size - 0x80);
    if (pOutFormat)
        *pOutFormat = format;
    if (pOutWidth)
        *pOutWidth = width;
    if (pOutHeight)
        *pOutHeight = height;

    const uint32_t view = viewFormat ? viewFormat : format;
    if (!(((const uint8_t*)&header->m_flags)[2] & 0x80)) {
        Unk_TextureDesc2d desc;
        uint64_t* d = (uint64_t*)&desc;
        d[0] = (uint16_t)width | (uint32_t)(height << 16) | ((uint64_t)(numMips & 0xff) << 32) |
               ((uint64_t)(depth & 0xff) << 40) | ((uint64_t)format << 48);
        d[1] = 0x800010001ull;
        const uint32_t memType = *pMemType;
        void* texture = CreateTextureMap2d(pDevice, &memType, &desc, (const Unk_TextureInitData*)subRes, NULL);
        if (ppTexture)
            *ppTexture = texture;
        return sub_0b40af0(ppView, pDevice, texture, view, 0) != 0;
    }
    uint64_t desc[2];
    desc[0] = (uint16_t)width | (uint32_t)(height << 16) | ((uint64_t)(depth & 0xffff) << 32) |
              ((uint64_t)(numMips & 0xff) << 48);
    desc[1] = 0x800010000ull | format;
    const uint32_t memType = *pMemType;
    void* volume = sub_0b3fe40(pDevice, &memType, desc, subRes);
    const bool result = sub_0b410f0(ppView, pDevice, volume, view, 0) != 0;
    if (ppVolume)
        *ppVolume = volume;
    return result;
}

// File-local: the copied memory type passed by address sits in an 8-byte stack slot
// (rbp-0x48 in sub_0b01ff0), so it is an 8-byte object whose first dword is the type.
// UNRESOLVED: the type of that object and its second dword (never touched here).
struct Tmb_MemTypeSlot
{
    uint32_t m_type;
    uint32_t m_unk04;
};

// @func 0x00b01ff0
// Load a DDS file into a view (allocation context 0x2e).
bool sub_0b01ff0(Unk_GfxDevice* pDevice, void** ppView, const uint32_t* pMemType, const char* path,
                 uint32_t* pOutFormat, uint32_t* pOutWidth, uint32_t* pOutHeight, void** ppTexture,
                 void** ppVolume)
{
    {
        // The context's slot is reused for the file data below (rbp-0x40): its lifetime ends here.
        Unk_AllocContext ctx = { 0x2e };
        PushAllocator(&ctx, "", 0, "");
    }
    bool result = false;
    Unk_FileData file = {};
    if (sub_0c1ed20(&file, path)) {
        Tmb_MemTypeSlot memType;
        memType.m_type = *pMemType;
        result = CreateDdsTextureFromMemory(pDevice, ppView, &memType.m_type, file.m_00, (int64_t)file.m_08, 0, pOutFormat,
                                            pOutWidth, pOutHeight, ppTexture, ppVolume, false);
        if (result)
            sub_0b2ddd0(ppView, path);
        sub_0c1ecf0(&file);
    }
    PopAllocator();
    return result;
}

// @func 0x00b020e0
// A DDS texture from memory, added to the manager.  p6 is not read.
Unk_LoadedTexture* sub_0b020e0(void* pTexMgr, Unk_GfxDevice* pDevice, const uint32_t* pMemType,
                               const void* pData, int64_t size, const char* name, void* p6, bool srgb)
{
    (void)p6;
    Unk_LoadedTexture desc;
    sub_0b04330(&desc);
    memset(&desc, 0, sizeof(desc));
    const uint32_t memType = *pMemType;
    if (!CreateDdsTextureFromMemory(pDevice, &desc.m_view, &memType, pData, size, 0, NULL, NULL, NULL,
                                    &desc.m_texture, NULL, srgb))
        return NULL;
    Unk_AllocContext ctx = { 8 };
    desc.m_uid = 0;
    *(uint32_t*)((uint8_t*)&desc + 0x40) = 1;   // m_refCount = 1, m_inTable = 0 [V 0xb021af]
    desc.m_fileName = sub_0b3aa30(name, &ctx);
    desc.m_28 = 0;
    desc.m_30 = 0;
    desc.m_34 = 0;
    return AddTexture(pTexMgr, &desc);
}

// @func 0x00b02200
// Debug dump.  The printing is compiled out of this build: what is left are the asserts, the
// widest file name, a separator line of '-' and the size queries (results unused).
void DumpStats(void* pTexMgr)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    Tmb_Lock(self);
    size_t maxLen = 0;
    for (int32_t i = Tmb_FirstSet(self->m_used); i >= 0; i = Tmb_NextSet(self->m_used, i)) {
        Unk_LoadedTexture* tt = &self->m_textures[i];
        RECON_ASSERT(tt->m_fileName, "tt->m_fileName", TMB_FILE, "DumpStats", 0x316);
        RECON_ASSERT(tt->m_refCount > 0, "tt->m_refCount > 0", TMB_FILE, "DumpStats", 0x317);
        const size_t len = strlen(tt->m_fileName);
        maxLen = len > maxLen ? len : maxLen;
        sub_0b3df60(tt->m_texture ? &tt->m_texture : &tt->m_volume);
    }
    char line[maxLen + 0x2a];   // INFERRED size: the alloca rounds maxLen + 0x2a [V 0xb023f8]
    for (size_t i = 0; i < maxLen + 0x18; ++i)
        line[i] = '-';
    line[maxLen + 0x18] = '\n';
    line[maxLen + 0x19] = 0;
    for (int32_t i = Tmb_FirstSet(self->m_used); i >= 0; i = Tmb_NextSet(self->m_used, i)) {
        Unk_LoadedTexture* tt = &self->m_textures[i];
        sub_0b3df60(tt->m_texture ? &tt->m_texture : &tt->m_volume);
    }
    Tmb_Unlock(self);
}

// @func 0x00b02560
// DumpCsvStats [N assert function] (render-35): writes '<dir>/memory_<time>.csv' (dir: the
// game interface string at +0x918) with one line per loaded texture (file, format, size, disk
// size, both in MB) and a total line.  The buffer (allocation context 8) is sized from the file
// name lengths and is not freed here; the lock is released before the file is written.
void DumpCsvStats(void* pTexMgr)
{
    Unk_TexMgr* self = Tmb(pTexMgr);
    char timeStr[0x100];   // [V rbp-0x130]
    sub_0ba1cd0(timeStr);
    char path[0x400];      // [V rbp-0x530]
    sub_037d320(path, "%s/memory_%s.csv", (const char*)g_1524a70.field_00 + 0x918, timeStr);
    int32_t fh;
    if (g_1524a70.field_28->sub_0a489b0(path, &fh, 0x41, 0) > 0)
        return;

    Tmb_Lock(self);
    uint32_t size = 0;
    for (int32_t i = Tmb_FirstSet(self->m_used); i >= 0; i = Tmb_NextSet(self->m_used, i)) {
        Unk_LoadedTexture* tt = &self->m_textures[i];
        RECON_ASSERT(tt->m_fileName, "tt->m_fileName", TMB_FILE, "DumpCsvStats", 0x34d);
        RECON_ASSERT(tt->m_refCount > 0, "tt->m_refCount > 0", TMB_FILE, "DumpCsvStats", 0x34e);
        size += (uint32_t)strlen(tt->m_fileName) + 0x28;
    }
    size += 0x80;
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    char* buffer = (char*)sub_0c811e0(size, &ctx);
    RECON_ASSERT(buffer, "buffer", TMB_FILE, "DumpCsvStats", 0x355);
    char* end = buffer + size;
    char* cur = buffer + snprintf(buffer, size, "File,Format,Size,Disk,\"Size(MB)\",\"Disk(MB)\"\n");

    const float kToMb = 1.0f / 1024.0f;
    uint64_t totalSize = 0;
    uint64_t totalDisk = 0;
    for (int32_t i = Tmb_FirstSet(self->m_used); i >= 0; i = Tmb_NextSet(self->m_used, i)) {
        Unk_LoadedTexture* tt = &self->m_textures[i];
        int32_t texSize = (int32_t)sub_0b3df60(tt->m_texture ? &tt->m_texture : &tt->m_volume);
        size_t remain = end > cur ? (size_t)(int32_t)(end - cur) : 0;
        uint32_t disk = tt->m_34;
        const Unk_NdgiTexDesc* desc = sub_0b3fa80(tt->m_texture ? &tt->m_texture : &tt->m_volume);
        cur += snprintf(cur, remain, "\"%s\",%s,%d,%d,%.3f,%.3f\n", tt->m_fileName,
                        GetFormatString(desc->m_format), texSize, disk,
                        (double)((float)texSize * kToMb * kToMb), (double)((float)disk * kToMb * kToMb));
        totalDisk += disk;
        totalSize += (int64_t)texSize;
    }
    size_t remain = end > cur ? (size_t)(int32_t)(end - cur) : 0;
    // Original: the 64-bit totals are passed for %d.
    int n = snprintf(cur, remain, "\nTotal,,%d,%d,%.3f,%.3f\n", totalSize, totalDisk,
                     (double)((float)totalSize * kToMb * kToMb), (double)((float)totalDisk * kToMb * kToMb));
    Tmb_Unlock(self);
    g_1524a70.field_28->sub_0a48d30(fh, buffer, (cur + n) - buffer, 0);
    g_1524a70.field_28->sub_0a48ab0(fh);
}

// @func 0x00b02b30
// A texture from raw memory named '<memory>' (allocation context 0xe), added to the manager.
// With `srgb`, formats 0x47 / 0x4a / 0x4d become 0x48 / 0x4b / 0x4e.  a10 is not read.
Unk_LoadedTexture* sub_0b02b30(void* pTexMgr, Unk_GfxDevice* pDevice, const void* pData, uint32_t dataSize,
                               uint32_t width, uint32_t height, uint32_t numMips, uint32_t numSlices,
                               uint32_t format, uint32_t a9, uint32_t a10, bool srgb)
{
    (void)a10;
    Unk_SubResDesc subRes[numSlices * numMips];
    for (uint32_t i = 0; i < numSlices * numMips; ++i) {
        subRes[i].m_data = NULL;
        subRes[i].m_rowPitch = 0;
        subRes[i].m_slicePitch = 0;
    }
    uint32_t fmt = format;
    if (srgb) {
        if (format == 0x47)
            fmt = 0x48;
        else if (format == 0x4a)
            fmt = 0x4b;
        else
            fmt = format == 0x4d ? 0x4e : format;
    }
    CreateSubResDescription(subRes, numSlices, numMips, width, height, fmt, pData, dataSize);
    Unk_AllocContext nameCtx = { 8 };
    char* name = sub_0b3aa30("<memory>", &nameCtx);
    Unk_LoadedTexture desc;
    sub_0b04330(&desc);
    Unk_AllocContext ctx = { 0xe };
    memset(&desc, 0, sizeof(desc));
    *(uint32_t*)((uint8_t*)&desc + 0x40) = 1;   // m_refCount = 1 [V 0xb02c8b]
    desc.m_fileName = name;
    desc.m_28 = 0;
    desc.m_30 = 0;
    uint64_t texDesc[2];
    texDesc[0] = (uint16_t)width | (uint32_t)(height << 16) | ((uint64_t)(numMips & 0xff) << 32) |
                 ((uint64_t)(numSlices & 0xff) << 40) | ((uint64_t)fmt << 48);
    texDesc[1] = 0x800010001ull | ((uint64_t)a9 << 48);
    sub_0b3fae0(&desc.m_texture, pDevice, &ctx, texDesc, subRes, NULL);
    sub_0b40af0(&desc.m_view, pDevice, desc.m_texture, (uint16_t)(texDesc[0] >> 48), 0);
    return AddTexture(pTexMgr, &desc);
}

// @func 0x00b02d30 sym=_ZN13Unk_HashTableIjjE6InsertEjRKji
template Unk_HashTable<uint32_t, uint32_t>::Iter Unk_HashTable<uint32_t, uint32_t>::Insert(uint32_t, const uint32_t&, int);
