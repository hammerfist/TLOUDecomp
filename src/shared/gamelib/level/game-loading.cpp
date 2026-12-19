// game-loading.cpp
//
// TU 770, 55 functions, 0x78ba40 .. 0x79289c.  Reconstructed by recon-level.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/game-loading.cpp
//
// Archive mounting and PlayGo (streamed install) control.  The progress of the
// loader is the value of a job counter, g_pGameLoadingState [N: assert text]
// (g_1643cd0).  Values seen [V]: 11 mounting bin.psarc [N kMountingBin], 10 data
// [N kMountingData], 9 core [N kMountingCore], 8 the rest [N kMountingOthers],
// 7 initial mounts done, 6 a switch was requested, 5 PlayGo wait job, 4 copy-to-HDD
// job, 3 SP/MP job, 2 language job, 1 world job, 0 steady state.  UpdatePlayGo
// (0x791220) walks the requested-vs-current state down from 5 to 1 and starts one
// job per step (GameLoadingPlayGoWait, GameLoadingCopyToHDD, GameLoadingMountSPMP,
// GameLoadingMountLanguage, GameLoadingMountWorld); each job decrements the counter
// when done.  WaitFor*Availability / WaitForSteadyState poll the counter.
//
// PlayGo: chunk sets are 100-bit masks [V: SCE_PLAYGO_CHUNK_INDEX_MAX assert, 36-bit
// high word mask] named in chunks.txt (g_ChunkSets [N: assert text
// 'found != g_ChunkSets.End()'], the hash table g_1644020).  CheckPlayGoStatus
// (a job looping forever) refreshes the locus of every chunk into the "local" set
// (g_1644010, locus 2 or 3) and the "fast" set (g_1644000, locus 3) and the to-do
// list.
//
#include <stdio.h>
#include <string.h>
#include "unk/assert.h"
#include "unk/startup.h"
#include "unk/hash.h"
#include "unk/text.h"   // g_1a89630 language table
#include "unk/hashtable.h"
#include "unk/ndlib-io.h"
#include "unk/ndlib-memory.h"   // g_1754d68
#include "../../corelib/job/job-system.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/game-loading.cpp";

// ---------------------------------------------------------------------------
// PlayGo SDK (libScePlayGo imports; prototypes from the call sites).
// ---------------------------------------------------------------------------
typedef int32_t  ScePlayGoHandle;
typedef uint16_t ScePlayGoChunkId;
struct ScePlayGoProgress { uint64_t progressSize; uint64_t totalSize; };
struct ScePlayGoToDo     { ScePlayGoChunkId chunkId; uint8_t locus; uint8_t reserved; };
extern "C" {
int32_t scePlayGoPrefetch(ScePlayGoHandle h, const ScePlayGoChunkId* ids, uint32_t n, int8_t minLocus);
int32_t scePlayGoGetEta(ScePlayGoHandle h, const ScePlayGoChunkId* ids, uint32_t n, int64_t* pEta);
int32_t scePlayGoGetProgress(ScePlayGoHandle h, const ScePlayGoChunkId* ids, uint32_t n,
                             ScePlayGoProgress* pProgress);
int32_t scePlayGoGetLanguageMask(ScePlayGoHandle h, uint64_t* pMask);
int32_t scePlayGoSetLanguageMask(ScePlayGoHandle h, uint64_t mask);
int32_t scePlayGoSetInstallSpeed(ScePlayGoHandle h, int32_t speed);
int32_t scePlayGoGetLocus(ScePlayGoHandle h, const ScePlayGoChunkId* ids, uint32_t n, int8_t* pLoci);
int32_t scePlayGoGetToDoList(ScePlayGoHandle h, ScePlayGoToDo* pList, uint32_t n, uint32_t* pCount);
}

// ---------------------------------------------------------------------------
// Types local to this file.
// ---------------------------------------------------------------------------
// A set of PlayGo chunks (bit i = chunk i, 100 chunks).
struct Unk_ChunkSet
{
    uint64_t m_bits[2];
    Unk_ChunkSet() { m_bits[0] = 0; m_bits[1] = 0; }
};
static const uint64_t kChunkHighMask = 0xfffffffffull;   // chunks 64..99

// The language table is Unk_LanguageManager g_1a89630 (unk/text.h): the current language is
// m_current[2] (+0x6b0), an entry's speech chunk name m_speechName.
static const uint32_t kNoLanguage = 0x15;   // [V] "none"


// String-keyed tables (instances of corelib/containers/hashtable.h with a C-string
// key: FNV-1a of the string, strcmp compare).  Node: {next, prev, key, value}.
template <typename V>
struct Unk_StrNode
{
    Unk_StrNode* next;
    Unk_StrNode* prev;
    const char*  key;
    V            value;
};
template <typename V>
struct Unk_StrIter
{
    Unk_StrNode<V>** bucket;
    Unk_StrNode<V>*  node;
};
template <typename V>
struct Unk_StrHashTable
{
    Unk_StrNode<V>** m_buckets;     // +0x00
    Unk_StrNode<V>*  m_pDeadList;   // +0x08 [N]
    uint32_t         m_nodeSize;    // +0x10
    int32_t          m_numNodes;    // +0x14
    Unk_StrNode<V>*  m_pNodes;      // +0x18
    Unk_StrNode<V>*  m_pNodesEnd;   // +0x20
    void*            m_pMemory;     // +0x28
    Unk_StrNode<V>** m_pBucketsEnd; // +0x30
    uint32_t         pad_38;
    uint32_t         m_numBuckets;  // +0x3c
    bool             m_initialized; // +0x40
    uint8_t          pad_41[7];

    // Constructor: the static initialiser zeroes these four members.  [V]
    Unk_StrHashTable() : m_buckets(NULL), m_pDeadList(NULL), m_numBuckets(0), m_initialized(false) {}

    Unk_StrNode<V>* EndNode() const { return m_buckets[(int32_t)m_numBuckets]; }
    Unk_StrNode<V>** BucketFor(const char* key) const
    {
        return &m_buckets[(int32_t)(sub_0c68610(key, 0x811c9dc5u) % m_numBuckets)];
    }
    Unk_StrNode<V>* FindNode(const char* key) const
    {
        for (Unk_StrNode<V>* n = *BucketFor(key); n != NULL; n = n->next)
            if (strcmp(n->key, key) == 0)
                return n;
        return EndNode();
    }
    // Number of free nodes == capacity: the table holds nothing.  [V idiom]
    bool IsEmpty() const
    {
        uint32_t free = 0;
        for (Unk_StrNode<V>* n = m_pDeadList; n != NULL; n = n->next)
            ++free;
        return (int64_t)m_numNodes == (int64_t)free;
    }
};

// Integer-keyed table (chunk id -> label).
struct Unk_ChunkLabelTable : Unk_HashTable<int32_t, const char*>
{
    Unk_ChunkLabelTable() { m_buckets = NULL; m_pDeadList = NULL; m_numBuckets = 0; m_initialized = false; }
};

// Spin lock object (the constructor stores 0 with xchg and clears +0x10).  [V]
struct Unk_GameLoadingLock
{
    Unk_SpinLock m;
    Unk_GameLoadingLock() { __sync_lock_test_and_set(&m.m_word, (int64_t)0); m.field_10 = 0; }
};

// Job-name registration (the static initialiser fills a 0x18-byte record per job
// entry point and pushes it on the list g_1aa4758; sub_0002570).
struct Unk_JobNameRegistrar
{
    Unk_JobNameRecord m_rec;
    Unk_JobNameRegistrar(const char* name, void (*fn)(uint64_t)) { sub_0002570(&m_rec, name, fn); }
};

// ---------------------------------------------------------------------------
// Globals.  .bss of this TU unless noted; names [N] where an assert names them.
// ---------------------------------------------------------------------------
uint64_t         g_16439c8;           // 0x16439c8 [N g_NumCoreArchives] (< kMaxCoreArchives = 32)
Unk_ArchiveMount g_16439d0[32];       // 0x16439d0 core archives
Unk_JobHandle*   g_1643cd0;           // 0x1643cd0 [N g_pGameLoadingState]
Unk_JobHandle*   g_1643cd8;           // 0x1643cd8 counter of the running loading job
Unk_ArchiveMount g_1643ce0;           // 0x1643ce0 speech archive, SP
Unk_ArchiveMount g_1643cf8;           // 0x1643cf8 mp-common.psarc
Unk_ArchiveMount g_1643d10;           // 0x1643d10 mp-levels.psarc
Unk_ArchiveMount g_1643d28;           // 0x1643d28 speech archive, MP
Unk_ArchiveMount g_1643d40;           // 0x1643d40 unmounted with the MP archives; mounted elsewhere [I]
// What is loaded / requested.
struct Unk_GameLoadingState
{
    const char* m_world;      // +0x00
    const char* m_next;       // +0x08 second world archive ("next")
    const char* m_movie;      // +0x10
    int32_t     m_mode;       // +0x18 0 none, 1 SP, 2 MP
    uint32_t    m_language;   // +0x1c kNoLanguage = none
    uint8_t     m_flags[3];   // +0x20 [0] copy-to-HDD, [1] PlayGo wait, [2] UNRESOLVED
};
Unk_GameLoadingState g_1643d58;       // 0x1643d58 current state (m_flags: done)
Unk_GameLoadingState g_1643d80;       // 0x1643d80 requested state (m_flags: wanted)
uint8_t          g_1643da8;           // 0x1643da8 mode switched: forces the language job
ScePlayGoHandle  g_1643dac;           // 0x1643dac PlayGo handle (0 without PlayGo)
Unk_GameLoadingLock g_1643db0; // 0x1643db0 install-speed lock
int32_t          g_1643dd0;           // 0x1643dd0 suspend count
uint64_t         g_1643dd8;           // 0x1643dd8 PlayGo language mask
Unk_JobHandle*   g_1643de0;           // 0x1643de0 [N g_pCheckPlayGoStatus]
static Unk_ChunkSet g_1643df0 __attribute__((used));        // 0x1643df0 UNRESOLVED (zeroed by the static initialiser)
int8_t           g_1643e00[100];      // 0x1643e00 locus of every chunk
uint32_t         g_1643e64;           // 0x1643e64 to-do list count
ScePlayGoToDo    g_1643e70[100];      // 0x1643e70 to-do list
Unk_ChunkSet     g_1644000;           // 0x1644000 fast chunks (locus 3)
Unk_ChunkSet     g_1644010;           // 0x1644010 local chunks (locus 2 or 3)
Unk_StrHashTable<Unk_ChunkSet> g_1644020;   // 0x1644020 [N g_ChunkSets] name -> chunk set
Unk_ChunkLabelTable g_1644068;        // 0x1644068 chunk id -> label (chunks.txt)
Unk_StrHashTable<uint64_t> g_16440b0; // 0x16440b0 name -> largest total size seen
uint64_t         g_16440f8;           // 0x16440f8 cleared with every request
extern uint32_t  g_1644100;           // 0x1644100 UNRESOLVED (read by sub_0791780)

// .data, owner UNRESOLVED (zero in the file image).
extern int32_t   g_1520618;           // PlayGo install speed (scePlayGoGetInstallSpeed)
extern int32_t   g_152061c;           // number of PlayGo chunks
extern uint32_t  g_1520620;           // UNRESOLVED (read by sub_0791780)

// Loading jobs defined in this TU.
static void GameLoadingMountInitialArchives(uint64_t arg);
static void GameLoadingPlayGoWait(uint64_t arg);
static void GameLoadingCopyToHDD(uint64_t arg);
static void GameLoadingMountWorld(uint64_t arg);
static void GameLoadingMountLanguage(uint64_t arg);
static void GameLoadingMountSPMP(uint64_t arg);

bool sub_0791a40(const char* name, Unk_ArchiveMount* pMount);
bool sub_0791c20(const char* name, Unk_ArchiveMount* pMount);

// Outside this TU.
bool sub_0a582a0(Unk_PackageMgr* pMgr);   // [I] "package manager idle"

// Members of the object at g_1524a70.field_00 read here.  [V offsets; roles I]
static inline const uint8_t* GameObj()      { return (const uint8_t*)g_1524a70.field_00; }
static inline bool        UseArchives()     { return GameObj()[0x2e3d] != 0; }
static inline const char* DataRoot()        { return (const char*)GameObj() + 0x1998; }
// g_1524a70+0x10: object with flags at +0x31 / +0x32 forcing MP.  [V; role I]
static inline const uint8_t* G1524Obj10()   { return *(const uint8_t* const*)((const uint8_t*)&g_1524a70 + 0x10); }

static inline const char* ModeSuffix(int32_t mode) { return mode == 2 ? "mp" : "sp"; }

// Job counter helpers (inlined sub_0c6a820 / sub_0c6b160 bodies).
static inline void NotifyCounter(Unk_JobHandle* c, int64_t v)
{
    sub_0c89c50("NotifyCounterUpdate");
    sub_0c875f0(c, v);
    sub_0c89c70();
}
static inline void SetLoadingState(int64_t v)
{
    Unk_JobHandle* c = g_1643cd0;
    __atomic_store_n(&c->field_20, (uint64_t)v, __ATOMIC_SEQ_CST);
    sub_0c6a820(c, v);
}
static inline void DecrementLoadingState()
{
    Unk_JobHandle* c = g_1643cd0;
    int64_t v = (int64_t)__sync_fetch_and_sub(&c->field_20, (uint64_t)1) - 1;
    sub_0c6a820(c, v);
}
static inline void StartLoadingJob(void (*fn)(uint64_t))
{
    Unk_JobDesc desc;
    memset(&desc, 0, sizeof(desc));
    desc.field_00 = fn;
    sub_0c6ad30(&desc, 1, &g_1643cd8, "", 0, "", 7, 0x3f);
}

// UnmountArchive [N: assert function name, inlined].
static inline void UnmountArchive(Unk_ArchiveMount* pMount)
{
    if (pMount->field_00 != 0) {
        int err = g_1743038.sub_0a48830(pMount);
        RECON_ASSERT(err == 0, "err == Err::kOK", s_file, "UnmountArchive", 0x122);
        pMount->field_00 = 0;
    }
}

// ArchiveIsMounted [N: assert function name, inlined]: the path of a core archive
// equals `path`.
static inline bool ArchiveIsMounted(const char* path)
{
    for (uint64_t i = 0; i < g_16439c8; ++i) {
        const char* mounted = NULL;
        int err = g_1743038.sub_0a49740(g_16439d0[i].field_00, &mounted);
        RECON_ASSERT(err == 0, "err == Err::kOK", s_file, "ArchiveIsMounted", 0x116);
        if (strcmp(mounted, path) == 0)
            return true;
    }
    return false;
}

static inline bool SetIsLocal(const Unk_ChunkSet& s, const Unk_ChunkSet& have)
{
    return (s.m_bits[1] & ~have.m_bits[1] & kChunkHighMask) == 0 && (s.m_bits[0] & ~have.m_bits[0]) == 0;
}

// The four "is chunk set installed" tests share this body.  True without PlayGo.
static inline bool ChunkSetInstalled(const char* name, const Unk_ChunkSet& have)
{
    if (g_1644020.IsEmpty() || g_1643dac == 0 || g_152061c == 1)
        return true;
    Unk_StrNode<Unk_ChunkSet>* n = g_1644020.FindNode(name);
    if (n == g_1644020.EndNode())
        return false;
    return SetIsLocal(n->value, have);
}

// ===========================================================================

// @func 0x0078cc10 sym=_ZL21GameLoadingMountWorldm
// GameLoadingMountWorld [N] (job): mounts the texture archives of the requested
// "next" and world and the world archive, makes the request current and
// decrements the loading state.
static void GameLoadingMountWorld(uint64_t)
{
    printf("----- Switching world: from %s to %s (next %s, movie %s)\n", g_1643d58.m_world ? g_1643d58.m_world : "none",
           g_1643d80.m_world ? g_1643d80.m_world : "none", g_1643d80.m_next ? g_1643d80.m_next : "none", g_1643d80.m_movie ? g_1643d80.m_movie : "none");
    if (UseArchives()) {
        if (sub_0791c20(g_1643d80.m_next, &g_16439d0[g_16439c8]))
            g_16439c8++;
        if (sub_0791c20(g_1643d80.m_world, &g_16439d0[g_16439c8]))
            g_16439c8++;
        if (sub_0791a40(g_1643d80.m_world, &g_16439d0[g_16439c8]))
            g_16439c8++;
    }
    g_1643d58.m_world = g_1643d80.m_world;
    g_1643d58.m_next = g_1643d80.m_next;
    Unk_JobHandle* c = g_1643cd0;
    int64_t v = (int64_t)__sync_fetch_and_sub(&c->field_20, (uint64_t)1) - 1;
    NotifyCounter(c, v);
}

// @func 0x0078cd20 sym=_ZL24GameLoadingMountLanguagem
// GameLoadingMountLanguage [N] (job): swaps the speech archive
// "<root>/sound1/streams/speech/<lang>-sp|mp.psarc".
static void GameLoadingMountLanguage(uint64_t)
{
    uint32_t curLang = g_1643d58.m_language;
    uint32_t reqLang = g_1643d80.m_language;
    int32_t reqMode = g_1643d80.m_mode;
    char archive[0x100] = { 0 };
    char mountPoint[0x100] = { 0 };
    const char* root = DataRoot();

    int32_t curMode = g_1643ce0.field_00 != 0 ? 1 : (g_1643d28.field_00 != 0 ? 2 : 0);
    printf("----- Switching language: from %s-%s to %s-%s\n",
           curLang != kNoLanguage ? g_1a89630.m_languages[curLang].m_speechName : "none",
           curMode == 0 ? "none" : (curMode == 2 ? "mp" : "sp"),
           reqLang != kNoLanguage ? g_1a89630.m_languages[reqLang].m_speechName : "none",
           reqMode == 0 ? "none" : (reqMode == 2 ? "mp" : "sp"));
    if (UseArchives()) {
        if (curLang != kNoLanguage) {
            UnmountArchive(&g_1643ce0);
            UnmountArchive(&g_1643d28);
            g_1643d58.m_language = kNoLanguage;
        }
        if (reqLang != kNoLanguage) {
            const char* name = g_1a89630.m_languages[reqLang].m_speechName;
            Unk_ArchiveMount* pMount;
            if (reqMode == 2) {
                snprintf(archive, 0xff, "%s/sound1/streams/speech/%s-mp.psarc", root, name);
                snprintf(mountPoint, 0xff, "%s/sound1/streams/speech/%s", root, name);
                pMount = &g_1643d28;
            } else if (reqMode == 1) {
                snprintf(archive, 0xff, "%s/sound1/streams/speech/%s-sp.psarc", root, name);
                snprintf(mountPoint, 0xff, "%s/sound1/streams/speech/%s", root, name);
                pMount = &g_1643ce0;
            } else {
                goto done;
            }
            g_1743038.sub_0a486f0(archive, mountPoint, pMount, false);
        }
    }
done:
    g_1643d58.m_language = reqLang;
    DecrementLoadingState();
}

// @func 0x0078d0a0 sym=_ZL20GameLoadingMountSPMPm
// GameLoadingMountSPMP [N] (job): unmounts the MP archives when leaving MP and
// mounts mp-common / mp-levels when entering it.
static void GameLoadingMountSPMP(uint64_t)
{
    int32_t cur = g_1643d58.m_mode;
    int32_t req = g_1643d80.m_mode;
    char archive[0x100] = { 0 };
    char mountPoint[0x100] = { 0 };
    const char* root = DataRoot();
    printf("----- Switching SPMP: from %s to %s\n", cur == 0 ? "none" : (cur == 1 ? "SP" : "MP"),
           req == 0 ? "none" : (req == 1 ? "SP" : "MP"));
    if (UseArchives()) {
        if (cur == 2 && req != 2) {
            UnmountArchive(&g_1643d10);
            UnmountArchive(&g_1643cf8);
            UnmountArchive(&g_1643d40);
        }
        if (cur != 2 && req == 2) {
            snprintf(archive, 0xff, "%s/mp-common.psarc", root);
            snprintf(mountPoint, 0xff, "%s", root);
            g_1743038.sub_0a486f0(archive, mountPoint, &g_1643cf8, false);
            snprintf(archive, 0xff, "%s/mp-levels.psarc", root);
            snprintf(mountPoint, 0xff, "%s", root);
            g_1743038.sub_0a486f0(archive, mountPoint, &g_1643d10, false);
        }
    }
    g_1643d58.m_mode = req;
    DecrementLoadingState();
    g_1643da8 = 1;
}

// @func 0x0078d3f0
// ChunkSetToChunks [N]: the chunk ids of a set, ascending; returns the count.
uint32_t ChunkSetToChunks(const Unk_ChunkSet* pSet, ScePlayGoChunkId* pOut)
{
    uint32_t numChunks = 0;
    for (uint32_t word = 0; word < 2; ++word) {
        uint64_t bits = pSet->m_bits[word];
        while (bits != 0) {
            uint64_t low = bits & (0 - bits);
            bits ^= low;
            uint64_t chunk = ((uint64_t)word << 6) | (63 - __builtin_clzll(low));
            if (chunk >= 100)
                return numChunks;
            RECON_ASSERT(numChunks < 100, "numChunks < SCE_PLAYGO_CHUNK_INDEX_MAX", s_file, "ChunkSetToChunks",
                         0x303);
            pOut[numChunks++] = (ScePlayGoChunkId)chunk;
        }
    }
    return numChunks;
}

static inline const char* ChunkLabel(int32_t chunk, char* buf)
{
    Unk_ChunkLabelTable::Iter it = g_1644068.Find(chunk);
    if (it.node != g_1644068.EndNode())
        return it.node->value;
    snprintf(buf, 8, "%d", chunk);
    buf[7] = '\0';
    return buf;
}

// @func 0x0078d540
// Label of a chunk (chunks.txt), or its number printed into `buf` (8 bytes).
const char* sub_078d540(int32_t chunk, char* buf)
{
    return ChunkLabel(chunk, buf);
}

// @func 0x0078d5e0
// Prints the PlayGo to-do list ("(s)" after chunks of locus 2).
void sub_078d5e0(const ScePlayGoToDo* pList, uint32_t count)
{
    char line[0x400];
    char num[8];
    size_t len = strlcpy(line, "PlayGo to-do list: ", sizeof(line));
    for (uint32_t i = 0; i != count; ++i) {
        len += strlcpy(line + len, ChunkLabel(pList[i].chunkId, num), sizeof(line) - len);
        if (pList[i].locus == 2)
            len += strlcpy(line + len, "(s)", sizeof(line) - len);
        len += strlcpy(line + len, " ", sizeof(line) - len);
    }
    puts(line);
}

// @func 0x0078d770
// Prints "<title>: <chunk> <chunk> ...".
void sub_078d770(const char* title, const ScePlayGoChunkId* pChunks, uint32_t count)
{
    char line[0x400];
    char num[8];
    size_t len = strlcpy(line, title, sizeof(line));
    len += strlcpy(line + len, ": ", sizeof(line) - len);
    for (uint32_t i = 0; i != count; ++i) {
        len += strlcpy(line + len, ChunkLabel(pChunks[i], num), sizeof(line) - len);
        len += strlcpy(line + len, " ", sizeof(line) - len);
    }
    puts(line);
}

// @func 0x0078d8e0
// Prints the chunks of a set.
void sub_078d8e0(const char* title, const Unk_ChunkSet* pSet)
{
    ScePlayGoChunkId chunks[100];
    uint32_t n = ChunkSetToChunks(pSet, chunks);
    sub_078d770(title, chunks, n);
}

// @func 0x0078d920
// PrefetchChunkSet [N: assert function name, shared with the inlined copy in
// 0x78d9f0, so not set as name]: asks PlayGo to install a chunk set first.
void sub_078d920(const char* name, const Unk_ChunkSet* pSet)
{
    ScePlayGoChunkId chunks[100];
    uint32_t n = ChunkSetToChunks(pSet, chunks);
    if (g_1643dac != 0) {
        char title[0x40];
        snprintf(title, sizeof(title), "PlayGo prefetch (%s)", name);
        sub_078d770(title, chunks, n);
        int err = scePlayGoPrefetch(g_1643dac, chunks, n, 3);
        RECON_ASSERT(err == 0, "prefetchErr == SCE_OK", s_file, "PrefetchChunkSet", 0x35d);
    }
}

// @func 0x0078d9f0
// PrefetchChunkSet by name (asserts that chunks.txt defines it); nothing without
// chunk sets.
void sub_078d9f0(const char* name)
{
    if (g_1644020.IsEmpty())
        return;
    Unk_StrNode<Unk_ChunkSet>* n = g_1644020.FindNode(name);
    const Unk_ChunkSet* pSet = n == g_1644020.EndNode() ? NULL : &n->value;
    RECON_ASSERT(pSet != NULL, "chunkSetNameIsValid", s_file, "PrefetchChunkSet", 0x36a);
    sub_078d920(name, pSet);
}

// @func 0x0078db40
// Prefetches "<current language>-<suffix>".
void sub_078db40(const char* suffix)
{
    char name[0x20] = { 0 };
    snprintf(name, 0x1f, "%s-%s", g_1a89630.m_languages[g_1a89630.m_current[2]].m_speechName, suffix);
    sub_078d9f0(name);
}

// @func 0x0078dba0
// Is the chunk set installed (local)?
bool sub_078dba0(const char* name)
{
    return ChunkSetInstalled(name, g_1644010);
}

// @func 0x0078dcf0
// Is "<current language>-<suffix>" installed?
bool sub_078dcf0(const char* suffix)
{
    char name[0x20] = { 0 };
    snprintf(name, 0x1f, "%s-%s", g_1a89630.m_languages[g_1a89630.m_current[2]].m_speechName, suffix);
    return ChunkSetInstalled(name, g_1644010);
}

// @func 0x0078de70
// Is "<current language>-sp" on fast storage?
bool sub_078de70()
{
    char name[0x20] = { 0 };
    snprintf(name, 0x1f, "%s-%s", g_1a89630.m_languages[g_1a89630.m_current[2]].m_speechName, "sp");
    return ChunkSetInstalled(name, g_1644000);
}

// @func 0x0078e000
// Is the chunk set on fast storage?
bool sub_078e000(const char* name)
{
    return ChunkSetInstalled(name, g_1644000);
}

// @func 0x0078e150
// Is the speech chunk set of a language and mode on fast storage (true for mode 0)?
bool sub_078e150(uint32_t language, int32_t mode)
{
    if (mode == 0)
        return true;
    char name[0x20] = { 0 };
    snprintf(name, 0x1f, "%s-%s", g_1a89630.m_languages[language].m_speechName, mode == 1 ? "sp" : "mp");
    return sub_078e000(name);
}

// @func 0x0078e1c0
// As 0x78e150 with the requested mode.
bool sub_078e1c0(uint32_t language)
{
    if (g_1643d80.m_mode == 0)
        return true;
    char name[0x20] = { 0 };
    snprintf(name, 0x1f, "%s-%s", g_1a89630.m_languages[language].m_speechName, g_1643d80.m_mode == 1 ? "sp" : "mp");
    return sub_078e000(name);
}

// @func 0x0078e240
// As 0x78e1c0 for the speech language of the current language.
bool sub_078e240()
{
    if (g_1643d80.m_mode == 0)
        return true;
    char name[0x20] = { 0 };
    snprintf(name, 0x1f, "%s-%s", g_1a89630.m_languages[g_1a89630.m_languages[g_1a89630.m_current[2]].m_id].m_speechName,
             g_1643d80.m_mode == 1 ? "sp" : "mp");
    return sub_078e000(name);
}

// Insert of g_16440b0 (defined below).
Unk_StrIter<uint64_t> sub_07925a0(Unk_StrHashTable<uint64_t>* t, const char* key, const uint64_t* pValue,
                                  int mode);

// @func 0x0078e2d0
// Progress fraction of a named set: the largest total size seen for the name is
// kept (PlayGo totals shrink as chunks install), fraction = (progress - total +
// largest) / largest.
float sub_078e2d0(const char* name, const ScePlayGoProgress* pProgress)
{
    uint64_t largest = pProgress->totalSize;
    const char* key = name ? name : "";
    Unk_StrNode<uint64_t>* n = g_16440b0.FindNode(key);
    if (n != g_16440b0.EndNode() && n->value >= largest)
        largest = n->value;
    sub_07925a0(&g_16440b0, key, &largest, 0);
    uint64_t done = pProgress->progressSize - pProgress->totalSize + largest;
    return (float)done / (float)largest;
}

// @func 0x0078e430
// GetProgressForMenu [N]: install progress (0..1) and ETA of the set `setName`
// (asserted to exist when given) plus "<language>-<suffix>".  When chunks of the
// to-do list ahead of them are missing too, only the ETA of all of them is given
// and the progress is 0.
void GetProgressForMenu(const char* setName, const char* suffix, float* pProgress, float* pEta)
{
    const Unk_ChunkSet* pSet = NULL;
    *pProgress = 1.0f;
    *pEta = 0.0f;
    if (setName != NULL) {
        Unk_StrNode<Unk_ChunkSet>* n = g_1644020.FindNode(setName);
        if (n == g_1644020.EndNode())
            RECON_ASSERT_FAIL("chunkSetNameIsValid", s_file, "GetProgressForMenu", "", 0x400);
        else
            pSet = &n->value;
    }
    Unk_StrNode<Unk_ChunkSet>* end = g_1644020.EndNode();
    char name[0x20] = { 0 };
    snprintf(name, 0x1f, "%s-%s", g_1a89630.m_languages[g_1a89630.m_current[2]].m_speechName, suffix);
    uint32_t todoCount = g_1643e64;
    Unk_StrNode<Unk_ChunkSet>* lang = g_1644020.FindNode(name);

    Unk_ChunkSet wanted;
    if (pSet != NULL)
        wanted = *pSet;
    if (lang != end) {
        wanted.m_bits[1] |= lang->value.m_bits[1];
        wanted.m_bits[0] |= lang->value.m_bits[0];
    }
    struct {
        Unk_ChunkSet  needed;
        ScePlayGoToDo todo[100];
    } work;
    memcpy(work.todo, g_1643e70, (size_t)todoCount * 4);
    Unk_ChunkSet missing;
    missing.m_bits[0] = wanted.m_bits[0] & ~g_1644010.m_bits[0];
    missing.m_bits[1] = wanted.m_bits[1] & ~g_1644010.m_bits[1];
    work.needed = missing;
    Unk_ChunkSet found;
    if (missing.m_bits[0] == 0 && missing.m_bits[1] == 0)
        return;
    // Everything on the to-do list up to the last missing chunk must come first.
    for (uint32_t i = 0; i < todoCount; ++i) {
        uint32_t c = work.todo[i].chunkId;
        uint64_t bit = 1ull << (c & 63);
        work.needed.m_bits[c >> 6] |= bit;
        if ((missing.m_bits[c >> 6] >> (c & 63)) & 1)
            found.m_bits[c >> 6] |= bit;
        if (((missing.m_bits[1] ^ found.m_bits[1]) & kChunkHighMask) == 0 && missing.m_bits[0] == found.m_bits[0])
            break;
    }
    ScePlayGoChunkId chunks[100];
    uint32_t n = ChunkSetToChunks(&work.needed, chunks);
    int64_t eta;
    if (scePlayGoGetEta(g_1643dac, chunks, n, &eta) == 0)
        *pEta = (float)eta;
    if (((missing.m_bits[1] ^ work.needed.m_bits[1]) & kChunkHighMask) == 0 &&
        missing.m_bits[0] == work.needed.m_bits[0]) {
        ScePlayGoProgress progress;
        if (scePlayGoGetProgress(g_1643dac, chunks, n, &progress) == 0)
            *pProgress = sub_078e2d0(setName ? setName : suffix, &progress);
    } else {
        *pProgress = 0.0f;
    }
}

// @func 0x0078e890
// Movie chunks need local installation. Core and localized speech must also
// be on fast storage. Earlier queued chunks contribute to the displayed ETA.
void GetMovieProgressForMenu(const char* setName, float* pProgress, float* pEta)
{
    *pProgress = 1.0f;
    *pEta = 0.0f;
    Unk_StrNode<Unk_ChunkSet>* core = g_1644020.FindNode("core");
    const Unk_ChunkSet* pCore = core == g_1644020.EndNode() ? NULL : &core->value;
    const Unk_ChunkSet* pSet = NULL;
    if (setName != NULL) {
        Unk_StrNode<Unk_ChunkSet>* n = g_1644020.FindNode(setName);
        if (n == g_1644020.EndNode())
            RECON_ASSERT_FAIL("chunkSetNameIsValid", s_file, "GetMovieProgressForMenu", "", 0x45a);
        else
            pSet = &n->value;
    }
    Unk_StrNode<Unk_ChunkSet>* end = g_1644020.EndNode();
    char name[0x20] = { 0 };
    snprintf(name, 0x1f, "%s-%s", g_1a89630.m_languages[g_1a89630.m_current[2]].m_speechName, "sp");
    Unk_StrNode<Unk_ChunkSet>* lang = g_1644020.FindNode(name);
    Unk_ChunkSet movie, fast;
    if (pSet != NULL)
        movie = *pSet;
    if (lang != end)
        fast = lang->value;
    if (pCore != NULL) {
        fast.m_bits[0] |= pCore->m_bits[0];
        fast.m_bits[1] |= pCore->m_bits[1];
    }
    uint32_t todoCount = g_1643e64;
    struct {
        Unk_ChunkSet  needed;
        Unk_ChunkSet  missing;
        ScePlayGoToDo todo[100];
    } work;
    memcpy(work.todo, g_1643e70, (size_t)todoCount * 4);
    Unk_ChunkSet& missing = work.missing;
    for (int i = 0; i < 2; ++i)
        missing.m_bits[i] = (movie.m_bits[i] & ~g_1644010.m_bits[i]) |
                            (fast.m_bits[i] & ~g_1644000.m_bits[i]);
    work.needed = missing;
    Unk_ChunkSet found;
    if (missing.m_bits[0] == 0 && missing.m_bits[1] == 0)
        return;
    // Everything on the to-do list up to the last missing chunk must come first.
    for (uint32_t i = 0; i < todoCount; ++i) {
        uint32_t c = work.todo[i].chunkId;
        uint64_t bit = 1ull << (c & 63);
        work.needed.m_bits[c >> 6] |= bit;
        if ((missing.m_bits[c >> 6] >> (c & 63)) & 1)
            found.m_bits[c >> 6] |= bit;
        if (((missing.m_bits[1] ^ found.m_bits[1]) & kChunkHighMask) == 0 && missing.m_bits[0] == found.m_bits[0])
            break;
    }
    ScePlayGoChunkId chunks[100];
    uint32_t n = ChunkSetToChunks(&work.needed, chunks);
    int64_t eta;
    if (scePlayGoGetEta(g_1643dac, chunks, n, &eta) == 0)
        *pEta = (float)eta;
    if (((missing.m_bits[1] ^ work.needed.m_bits[1]) & kChunkHighMask) == 0 &&
        missing.m_bits[0] == work.needed.m_bits[0]) {
        ScePlayGoProgress progress;
        if (scePlayGoGetProgress(g_1643dac, chunks, n, &progress) == 0)
            *pProgress = sub_078e2d0(setName, &progress);
    } else {
        *pProgress = 0.0f;
    }
}

// @func 0x0078ed70
// Install progress and ETA of the speech set of the current language in the
// requested mode.
void sub_078ed70(float* pProgress, float* pEta)
{
    *pProgress = 1.0f;
    *pEta = 0.0f;
    if (g_1643d80.m_mode == 0)
        return;
    char name[0x20] = { 0 };
    Unk_StrNode<Unk_ChunkSet>* end = g_1644020.EndNode();
    snprintf(name, 0x1f, "%s-%s", g_1a89630.m_languages[g_1a89630.m_current[2]].m_speechName, g_1643d80.m_mode == 2 ? "mp" : "sp");
    Unk_StrNode<Unk_ChunkSet>* n = g_1644020.FindNode(name);
    Unk_ChunkSet set;
    if (n != end)
        set = n->value;
    if (set.m_bits[0] == 0 && set.m_bits[1] == 0)
        return;
    ScePlayGoChunkId chunks[100];
    uint32_t count = ChunkSetToChunks(&set, chunks);
    int64_t eta;
    if (scePlayGoGetEta(g_1643dac, chunks, count, &eta) == 0)
        *pEta = (float)eta;
    ScePlayGoProgress progress;
    if (scePlayGoGetProgress(g_1643dac, chunks, count, &progress) == 0)
        *pProgress = sub_078e2d0(name, &progress);
}

// @func 0x0078efa0
// AddToPlayGoLanguageMask [N]: adds PlayGo language `language` (bit 63 - n, none
// past 47) and prefetches the "languages" set when it was new.  True when added.
bool AddToPlayGoLanguageMask(uint32_t language)
{
    uint64_t bit = language < 0x30 ? 1ull << (63 - language) : 0;
    if (g_1643dac == 0)
        return false;
    int err = scePlayGoGetLanguageMask(g_1643dac, &g_1643dd8);
    RECON_ASSERT(err == 0, "langErr == SCE_OK", s_file, "AddToPlayGoLanguageMask", 0x4e7);
    if ((g_1643dd8 & bit) != 0)
        return false;
    g_1643dd8 |= bit;
    err = scePlayGoSetLanguageMask(g_1643dac, g_1643dd8);
    RECON_ASSERT(err == 0, "langErr == SCE_OK", s_file, "AddToPlayGoLanguageMask", 0x4ef);
    Unk_StrNode<Unk_ChunkSet>* end = g_1644020.EndNode();
    Unk_StrNode<Unk_ChunkSet>* n = g_1644020.FindNode("languages");
    if (n != end)
        sub_078d920("languages", &n->value);
    return true;
}

// @func 0x0078fc60 sym=_ZL20GameLoadingCopyToHDDm
// GameLoadingCopyToHDD [N] (job): makes sure the speech set of the requested
// language and mode is on fast storage.  Bug kept: when it is not, the set is
// prefetched once and the job returns without decrementing the loading state.
static void GameLoadingCopyToHDD(uint64_t)
{
    if (!UseArchives() || g_1643dac == 0 || g_152061c == 1) {
        g_1643d58.m_flags[1] = 1;
    } else {
        char name[0x20] = { 0 };
        Unk_StrNode<Unk_ChunkSet>* end = g_1644020.EndNode();
        Unk_StrNode<Unk_ChunkSet>* n = end;
        if (g_1643d80.m_language != kNoLanguage) {
            snprintf(name, 0x1f, "%s-%s", g_1a89630.m_languages[g_1643d80.m_language].m_speechName, ModeSuffix(g_1643d80.m_mode));
            n = g_1644020.FindNode(name);
        }
        RECON_ASSERT(!(n == end && g_1643d80.m_language != kNoLanguage && g_1643d80.m_mode != 0), "languageChunkSet != none",
                     s_file, "GameLoadingCopyToHDD", 0x677);
        uint64_t lo = 0, hi = 0;
        if (n != end) {
            lo = n->value.m_bits[0];
            hi = n->value.m_bits[1] & kChunkHighMask;
        }
        if (((g_1644000.m_bits[1] ^ kChunkHighMask) & hi) != 0 || (~g_1644000.m_bits[0] & lo) != 0) {
            if (g_1643d58.m_flags[0] == 0) {
                sub_078d920(name, &n->value);
                g_1643d58.m_flags[0] = 1;
            }
            return;
        }
        g_1643d58.m_flags[0] = 1;
    }
    DecrementLoadingState();
}

// @func 0x0078feb0
// WaitForBinAvailability [N]: waits until the state is <= 10 (bin mounted).
void WaitForBinAvailability()
{
    RECON_ASSERT(g_1643cd0 != NULL, "g_pGameLoadingState", s_file, "WaitForBinAvailability", 0x6b6);
    // Q14: call the out-of-line job wait at 0xc6b160.
    sub_0c6b160(g_1643cd0, 10, 1);
}

// @func 0x0078ff10
// WaitForDataAvailability [N]: state <= 9.
void WaitForDataAvailability()
{
    RECON_ASSERT(g_1643cd0 != NULL, "g_pGameLoadingState", s_file, "WaitForDataAvailability", 0x6bc);
    // Q14: call the out-of-line job wait at 0xc6b160.
    sub_0c6b160(g_1643cd0, 9, 1);
}

// @func 0x0078ff70
// WaitForCoreAvailability [N]: state <= 8.
void WaitForCoreAvailability()
{
    RECON_ASSERT(g_1643cd0 != NULL, "g_pGameLoadingState", s_file, "WaitForCoreAvailability", 0x6c2);
    // Q14: call the out-of-line job wait at 0xc6b160.
    sub_0c6b160(g_1643cd0, 8, 1);
}

// @func 0x0078ffd0
// WaitForSteadyState [N]: state == 0.
void WaitForSteadyState()
{
    RECON_ASSERT(g_1643cd0 != NULL, "g_pGameLoadingState", s_file, "WaitForSteadyState", 0x6c8);
    // Q14: call the out-of-line job wait at 0xc6b160.
    sub_0c6b160(g_1643cd0, 0, 0);
}

// @func 0x00790e80
// Starts the GameLoadingMountInitialArchives job (priority 3, no counter).
void sub_0790e80()
{
    Unk_JobDesc desc;
    desc.field_00 = GameLoadingMountInitialArchives;
    desc.field_08 = 0;
    memset(desc.field_10, 0, sizeof(desc.field_10) + sizeof(desc.field_38));   // +0x08..+0x40 zeroed after the entry point  [V]
    sub_0c6ad30(&desc, 1, NULL, "", 0, "", 3, 0x3f);
}

// @func 0x00790ee0
// Waits until the initial mounts are done (state <= 7).
void sub_0790ee0()
{
    // Q14: call the out-of-line job wait at 0xc6b160.
    sub_0c6b160(g_1643cd0, 7, 1);
}

// Sets the three flags of a state.

static inline void SetLoadingFlags(Unk_GameLoadingState& state, uint8_t v)
{
    memset(state.m_flags, v, sizeof(state.m_flags));
}

// Common tail of the switch requests: clear the done flags and set state 6.
static inline void RequestSwitch()
{
    g_1643d80.m_movie = NULL;
    SetLoadingFlags(g_1643d58, 0);
    SetLoadingState(6);
}

// @func 0x00790f00
// Requests multiplayer: world "mp-levels", next "mp-common", the speech language of
// the current language.
void sub_0790f00()
{
    g_16440f8 = 0;
    g_1643d80.m_flags[0] = 1;
    g_1643d80.m_flags[1] = 1;
    g_1643d80.m_flags[2] = 1;
    g_1643d80.m_mode = 2;
    g_1643d80.m_language = g_1a89630.m_languages[g_1a89630.m_current[2]].m_id;
    g_1643d80.m_world = "mp-levels";
    g_1643d80.m_next = "mp-common";
    RequestSwitch();
}

// @func 0x00790fa0
// SwitchToSPLevel [N]: requests single player with world `pWorldLevel` and next
// `pNext` (default "common").
void SwitchToSPLevel(const char* pWorldLevel, const char* pNext)
{
    RECON_ASSERT(pWorldLevel != NULL, "pWorldLevel != NULL", s_file, "SwitchToSPLevel", 0x70f);
    g_16440f8 = 0;
    g_1643d80.m_flags[0] = 1;
    g_1643d80.m_flags[1] = 1;
    g_1643d80.m_flags[2] = 1;
    g_1643d80.m_mode = 1;
    g_1643d80.m_language = g_1a89630.m_languages[g_1a89630.m_current[2]].m_id;
    g_1643d80.m_world = pWorldLevel;
    g_1643d80.m_next = pNext ? pNext : "common";
    RequestSwitch();
}

// @func 0x00791080
// Requests the menu state: world "core", next "common", no mode, no language.
void sub_0791080()
{
    g_16440f8 = 0;
    g_1643d80.m_flags[0] = 1;
    g_1643d80.m_flags[1] = 1;
    g_1643d80.m_flags[2] = 1;
    g_1643d80.m_mode = 0;
    g_1643d80.m_language = kNoLanguage;
    g_1643d80.m_world = "core";
    g_1643d80.m_next = "common";
    RequestSwitch();
}

// @func 0x00791110
// Requests a movie (world "core", next "common", single player).
void sub_0791110(const char* pMovie)
{
    g_16440f8 = 0;
    g_1643d80.m_flags[0] = 1;
    g_1643d80.m_flags[1] = 1;
    g_1643d80.m_flags[2] = 1;
    g_1643d80.m_mode = 1;
    g_1643d80.m_language = g_1a89630.m_languages[g_1a89630.m_current[2]].m_id;
    g_1643d80.m_world = "core";
    g_1643d80.m_next = "common";
    SetLoadingFlags(g_1643d58, 0);
    g_1643d80.m_movie = pMovie;
    SetLoadingState(6);
}

// @func 0x007911b0
// Requests a language change.
void sub_07911b0(uint32_t language)
{
    const uint32_t id = g_1a89630.m_languages[language].m_id;
    SetLoadingFlags(g_1643d80, 1);
    g_16440f8 = 0;
    g_1643d80.m_language = id;
    SetLoadingFlags(g_1643d58, 0);
    SetLoadingState(6);
}

// @func 0x00791220
// UpdatePlayGo [N: assert function name, unique here; not set as name because the
// function is not otherwise named]: wakes CheckPlayGoStatus, then, unless a loading
// job still runs, starts the next job of the switch (state 5 .. 1) or, in state 0,
// switches between SP and MP when the package manager is idle (flags +0x31/+0x32
// of g_1524a70+0x10 force MP).  Returns the state.
uint32_t sub_0791220()
{
    RECON_ASSERT(g_1643de0 != NULL, "g_pCheckPlayGoStatus", s_file, "UpdatePlayGo", 0x56b);
    {
        Unk_JobHandle* c = g_1643de0;
        __atomic_store_n(&c->field_20, (uint64_t)1, __ATOMIC_SEQ_CST);
        sub_0c6a820(c, 1);
    }
    uint64_t state = g_1643cd0->field_20;
    if (g_1643cd8 != NULL) {
        if ((int64_t)g_1643cd8->field_20 > 0)
            return (uint32_t)state;
        sub_0c6a740(g_1643cd8);
        g_1643cd8 = NULL;
    }
    AddToPlayGoLanguageMask(g_1a89630.m_languages[g_1a89630.m_current[2]].m_sceLanguage);
    state = g_1643cd0->field_20;
    if ((uint32_t)state >= 8) {
        SetLoadingState(0);
        return 0;
    }
    switch ((uint32_t)state) {
    default:   // 5, 6, 7
        if (g_1643d58.m_flags[1] != g_1643d80.m_flags[1]) {
            SetLoadingState(5);
            StartLoadingJob(GameLoadingPlayGoWait);
            return 5;
        }
        // fall through
    case 4:
        if (g_1643d58.m_flags[0] != g_1643d80.m_flags[0]) {
            SetLoadingState(4);
            StartLoadingJob(GameLoadingCopyToHDD);
            return 4;
        }
        // fall through
    case 3:
        if (g_1643d58.m_mode != g_1643d80.m_mode) {
            SetLoadingState(3);
            StartLoadingJob(GameLoadingMountSPMP);
            return 3;
        }
        // fall through
    case 2:
        if (g_1643d58.m_language != g_1643d80.m_language || g_1643da8 != 0) {
            g_1643da8 = 0;
            SetLoadingState(2);
            StartLoadingJob(GameLoadingMountLanguage);
            return 2;
        }
        // fall through
    case 1:
        if (strcmp(g_1643d58.m_world, g_1643d80.m_world) != 0 || strcmp(g_1643d58.m_next, g_1643d80.m_next) != 0) {
            SetLoadingState(1);
            StartLoadingJob(GameLoadingMountWorld);
            return 1;
        }
        // fall through
    case 0:
        if (sub_0a582a0(&g_1754d68)) {
            int32_t mode = 2;
            if (G1524Obj10()[0x32] == 0 && G1524Obj10()[0x31] == 0) {
                mode = 0;
                if (g_1643d58.m_mode != 2)
                    mode = g_1643d80.m_mode;
            }
            if (mode != g_1643d80.m_mode) {
                g_1643d80.m_flags[0] = 1;
                g_1643d80.m_flags[1] = 1;
                g_1643d80.m_flags[2] = 1;
                g_16440f8 = 0;
                if (mode == 2) {
                    g_1643d80.m_mode = 2;
                    g_1643d80.m_language = g_1a89630.m_languages[g_1a89630.m_current[2]].m_id;
                    g_1643d80.m_world = "mp-levels";
                    g_1643d80.m_next = "mp-common";
                } else {
                    g_1643d80.m_mode = 0;
                    g_1643d80.m_language = kNoLanguage;
                    g_1643d80.m_world = "core";
                    g_1643d80.m_next = "common";
                }
                g_1643d80.m_movie = NULL;
                g_1643d58.m_flags[0] = 0;
                g_1643d58.m_flags[2] = 0;
                SetLoadingState(6);
                return (uint32_t)g_1643cd0->field_20;
            }
        }
        SetLoadingState(0);
        return 0;
    }
}

// @func 0x00791730
// Runs UpdatePlayGo and stores its result as the state.
uint32_t sub_0791730()
{
    uint32_t state = sub_0791220();
    SetLoadingState(state);
    return state;
}

// @func 0x00791770
// Current loading state.
uint64_t sub_0791770()
{
    return g_1643cd0->field_20;
}

// @func 0x00791780
void sub_0791780(uint32_t* pA, uint32_t* pB)
{
    *pA = g_1520620;
    *pB = g_1644100;
}

// @func 0x007917a0
// Does chunks.txt define the chunk set?
bool sub_07917a0(const char* name)
{
    return g_1644020.FindNode(name) != g_1644020.EndNode();
}

// @func 0x00791860
// Is the PlayGo to-do list non-empty?
bool sub_0791860()
{
    return g_1643e64 != 0;
}

// @func 0x00791870
// Are some local chunks not on fast storage yet?
bool sub_0791870()
{
    return ((g_1644000.m_bits[0] ^ g_1644010.m_bits[0]) |
            ((g_1644000.m_bits[1] ^ g_1644010.m_bits[1]) & kChunkHighMask)) != 0;
}

// @func 0x007918a0
// SuspendPlayGo [N]: the first suspension sets the install speed to 0.
void SuspendPlayGo()
{
    Unk_SpinLockAcquire(&g_1643db0.m.m_word);
    int32_t prev = g_1643dd0++;
    if (prev >= 0 && g_1643dac != 0) {
        int err = scePlayGoSetInstallSpeed(g_1643dac, 0);
        RECON_ASSERT(err == 0, "err == SCE_OK", s_file, "SuspendPlayGo", 0x7ff);
    }
    Unk_SpinLockRelease(&g_1643db0.m.m_word);
}

// @func 0x00791960
// UnsuspendPlayGo [N]: restores the install speed (on every call).
void UnsuspendPlayGo()
{
    Unk_SpinLockAcquire(&g_1643db0.m.m_word);
    if (--g_1643dd0 < 0)
        g_1643dd0 = 0;
    if (g_1643dac != 0) {
        int err = scePlayGoSetInstallSpeed(g_1643dac, g_1520618);
        RECON_ASSERT(err == 0, "err == SCE_OK", s_file, "UnsuspendPlayGo", 0x810);
    }
    Unk_SpinLockRelease(&g_1643db0.m.m_word);
}

// @func 0x00791a30
// Is PlayGo suspended?
bool sub_0791a30()
{
    return g_1643dd0 > 0;
}

// @func 0x00791a40
// Mounts "<root>/<name>.psarc" unless it is already mounted.  True when mounted now.
bool sub_0791a40(const char* name, Unk_ArchiveMount* pMount)
{
    char archive[0x100] = { 0 };
    char mountPoint[0x100] = { 0 };
    const char* root = DataRoot();
    snprintf(archive, 0xff, "%s/%s.psarc", root, name);
    if (ArchiveIsMounted(archive))
        return false;
    snprintf(mountPoint, 0xff, "%s", root);
    return g_1743038.sub_0a486f0(archive, mountPoint, pMount, false) < 1;
}

// @func 0x00791c20
// Mounts "<root>/<name>-textures.psarc" unless it is already mounted.
bool sub_0791c20(const char* name, Unk_ArchiveMount* pMount)
{
    char archive[0x100] = { 0 };
    char mountPoint[0x100] = { 0 };
    const char* root = DataRoot();
    snprintf(archive, 0xff, "%s/%s-textures.psarc", root, name);
    if (ArchiveIsMounted(archive))
        return false;
    snprintf(mountPoint, 0xff, "%s", root);
    return g_1743038.sub_0a486f0(archive, mountPoint, pMount, false) < 1;
}

// @func 0x00791e00
// CheckPlayGoStatus [N] (job, never returns): each time g_pCheckPlayGoStatus is
// raised, reads the locus of every chunk into the local / fast sets and the to-do
// list, prints them when something changed, and lowers the counter again.
void CheckPlayGoStatus(uint64_t)
{
    for (;;) {
        int32_t numChunks;
        while (numChunks = g_152061c, g_1643de0->field_20 == 0)
            sub_0c823f0(0x32);
        if (g_1643dac != 0) {
            ScePlayGoChunkId ids[100];
            for (int32_t i = 0; i != g_152061c; ++i)
                ids[i] = (ScePlayGoChunkId)i;
            int err = scePlayGoGetLocus(g_1643dac, ids, g_152061c, g_1643e00);
            RECON_ASSERTF(err == 0, "err == SCE_OK", s_file, "CheckPlayGoStatus", 0x51f,
                          "scePlayGoGetLocus failed: 0x%08X", err);
            Unk_ChunkSet oldFast = g_1644000;
            Unk_ChunkSet oldLocal = g_1644010;
            for (int32_t i = 0; i != numChunks; ++i) {
                uint64_t bit = 1ull << (i & 63);
                if (g_1643e00[i] == 2) {
                    g_1644010.m_bits[i >> 6] |= bit;
                    g_1644000.m_bits[i >> 6] &= ~bit;
                } else if (g_1643e00[i] == 3) {
                    g_1644010.m_bits[i >> 6] |= bit;
                    g_1644000.m_bits[i >> 6] |= bit;
                } else {
                    g_1644010.m_bits[i >> 6] &= ~bit;
                    g_1644000.m_bits[i >> 6] &= ~bit;
                }
            }
            bool setsChanged =
                ((g_1644010.m_bits[1] ^ oldLocal.m_bits[1]) & kChunkHighMask) != 0 ||
                g_1644010.m_bits[0] != oldLocal.m_bits[0] ||
                ((oldFast.m_bits[1] ^ g_1644000.m_bits[1]) & kChunkHighMask) != 0 ||
                oldFast.m_bits[0] != g_1644000.m_bits[0];
            uint32_t oldCount = g_1643e64;
            ScePlayGoToDo oldList[100];
            memcpy(oldList, g_1643e70, (size_t)oldCount * 4);
            err = scePlayGoGetToDoList(g_1643dac, g_1643e70, 100, &g_1643e64);
            RECON_ASSERTF(err == 0, "err == SCE_OK", s_file, "CheckPlayGoStatus", 0x540,
                          "scePlayGoGetToDoList failed: 0x%08X", err);
            bool listChanged = true;
            if (oldCount == g_1643e64)
                listChanged = memcmp(oldList, g_1643e70, (size_t)oldCount * 4) != 0;
            if (listChanged || setsChanged) {
                Unk_ChunkSet slow;
                slow.m_bits[0] = g_1644000.m_bits[0] ^ g_1644010.m_bits[0];
                slow.m_bits[1] = g_1644000.m_bits[1] ^ g_1644010.m_bits[1];
                ScePlayGoChunkId chunks[100];
                uint32_t n = ChunkSetToChunks(&slow, chunks);
                sub_078d770("PlayGo slow chunks", chunks, n);
                n = ChunkSetToChunks(&g_1644000, chunks);
                sub_078d770("PlayGo fast chunks", chunks, n);
                sub_078d5e0(g_1643e70, g_1643e64);
            }
        }
        Unk_JobHandle* c = g_1643de0;
        __atomic_store_n(&c->field_20, (uint64_t)0, __ATOMIC_SEQ_CST);
        sub_0c6a820(c, 0);
    }
}

// Out-of-line Insert of the integer-keyed table.
// @func 0x00792230 sym=_ZN13Unk_HashTableIiPKcE6InsertEiRKS1_i
template struct Unk_HashTable<int32_t, const char*>;

// Insert for a string-keyed table (hashtable.h Insert with a C-string key):
// existing key -> mode 1 returns end(), otherwise overwrites; a new node goes to
// the head of its bucket.
template <typename V>
static inline Unk_StrIter<V> StrInsert(Unk_StrHashTable<V>* t, const char* key, const V* pValue, int mode)
{
    Unk_StrNode<V>** b = t->BucketFor(key);
    Unk_StrNode<V>* found = NULL;
    for (Unk_StrNode<V>* n = *b; n != NULL; n = n->next)
        if (strcmp(n->key, key) == 0) {
            found = n;
            break;
        }
    Unk_StrNode<V>** endBucket = &t->m_buckets[(int32_t)t->m_numBuckets];
    if (found == NULL) {
        found = *endBucket;
        b = endBucket;
    }
    if (found != *endBucket) {
        if (mode == 1) {
            Unk_StrIter<V> r = { endBucket, *endBucket };
            return r;
        }
        found->key = key;
        found->value = *pValue;
        Unk_StrIter<V> r = { b, found };
        return r;
    }
    b = t->BucketFor(key);
    RECON_ASSERTF(t->m_pDeadList != NULL, "m_pDeadList != NULL", ".\\corelib/containers/hashtable.h", "Insert",
                  0x1b4, "Hash table overflow");
    Unk_StrNode<V>* node = t->m_pDeadList;
    t->m_pDeadList = node->next;
    node->key = key;
    node->value = *pValue;
    if (node != found) {
        node->prev = NULL;
        if (*b != NULL) {
            node->next = *b;
            (*b)->prev = node;
        } else {
            node->next = NULL;
        }
        *b = node;
    }
    Unk_StrIter<V> r = { b, node };
    return r;
}

// @func 0x007923b0
// Insert into g_ChunkSets.
Unk_StrIter<Unk_ChunkSet> sub_07923b0(Unk_StrHashTable<Unk_ChunkSet>* t, const char* key,
                                      const Unk_ChunkSet* pValue, int mode)
{
    return StrInsert(t, key, pValue, mode);
}

// @func 0x007925a0
// Insert into the largest-total table.
Unk_StrIter<uint64_t> sub_07925a0(Unk_StrHashTable<uint64_t>* t, const char* key, const uint64_t* pValue,
                                  int mode)
{
    return StrInsert(t, key, pValue, mode);
}

// Static objects, in the order the static initialiser builds them.
// @func 0x00792780 sym=_GLOBAL__sub_I_game_loading.cpp
// (static initialiser: g_1643df0, the lock g_1643db0, the chunk sets, the three
// tables, then the job-name records 0x1644220 .. 0x1644298.)
static Unk_JobNameRegistrar g_1644220("GameLoadingMountInitialArchives", GameLoadingMountInitialArchives);
static Unk_JobNameRegistrar g_1644238("GameLoadingMountWorld", GameLoadingMountWorld);
static Unk_JobNameRegistrar g_1644250("GameLoadingMountLanguage", GameLoadingMountLanguage);
static Unk_JobNameRegistrar g_1644268("GameLoadingMountSPMP", GameLoadingMountSPMP);
static Unk_JobNameRegistrar g_1644280("GameLoadingPlayGoWait", GameLoadingPlayGoWait);
static Unk_JobNameRegistrar g_1644298("GameLoadingCopyToHDD", GameLoadingCopyToHDD);


static void checkMountCount770(int line) {
    RECON_ASSERT(g_16439c8<32,"g_NumCoreArchives < kMaxCoreArchives",s_file,
                 "GameLoadingMountInitialArchives",line);
}
static void mount770(const char* root,const char* archive,const char* mount,bool optional,int line) {
    char path[256],target[256];
    snprintf(path,255,"%s/%s.psarc",root,archive);
    snprintf(target,255,"%s%s",root,mount);
    int err=g_1743038.sub_0a486f0(path,target,&g_16439d0[g_16439c8],false);
    if (!optional || err<=0) ++g_16439c8;
    checkMountCount770(line);
}
static void state770(uint64_t expected,int line) {
    RECON_ASSERT(g_1643cd0->field_20==expected,"g_pGameLoadingState->GetValue() == expected",
                 s_file,"GameLoadingMountInitialArchives",line);
}

// @func 0x0078ba40 sym=_ZL31GameLoadingMountInitialArchivesm
static void GameLoadingMountInitialArchives(uint64_t) {
    if (UseArchives()) {
        auto root=DataRoot();
        auto base=(const char*)GameObj()+0xd18;
        char path[256],target[256];
        snprintf(target,255,"%s/bin",root);
        bool hasBin=g_1743038.sub_0a48690(target);
        snprintf(path,255,"%s/patch.psarc",base);
        snprintf(target,255,"%s",base);
        if (g_1743038.sub_0a486f0(path,target,&g_16439d0[g_16439c8],true)>0)
            puts("no patch.psarc available");
        else {
            ++g_16439c8;
            checkMountCount770(0x184);
            puts("mounted patch.psarc");
        }
        state770(11,0x18f);
        if (!hasBin) {
            mount770(root,"bin","/bin",false,0x195);
            puts("mounted bin.psarc");
        }
        DecrementLoadingState();
        state770(10,0x19d);
        mount770(base,"data","/data",false,0x1a1);
        DecrementLoadingState();
        puts("mounted data.psarc");
        state770(9,0x1a7);
        mount770(root,"core","",false,0x1ab);
        DecrementLoadingState();
        puts("mounted core.psarc");
        state770(8,0x1b4);
        mount770(root,"common","",false,0x1b8);
        mount770(root,"sp-common","",true,0x1bf);
        if (!strcmp(*(const char* const*)(GameObj()+0x110),"t1ps4")) {
            mount770(root,"gallery1","/gallery1",true,0x1c9);
            const char* worlds[]={"world-home","world-military-city","world-outskirts","world-bills",
                "world-hunter-city","world-suburbs","world-tommys-dam","world-university",
                "world-wild","world-lakeside","world-lab","world-mall"};
            for (int pass=0;pass<2;++pass) {
                auto mount=pass?sub_0791c20:sub_0791a40;
                int line=pass?0x1f2:0x1cd;
                for (auto world:worlds) {
                    if (mount(world,&g_16439d0[g_16439c8])) ++g_16439c8;
                    checkMountCount770(line); line+=3;
                }
            }
        }
    } else state770(11,0x219);
    SetLoadingState(7);
}
static void speed770(int speed) {
    if (g_1520618==speed) return;
    Unk_SpinLockAcquire(&g_1643db0.m.m_word);
    g_1520618=speed;
    int err=scePlayGoSetInstallSpeed(g_1643dac,g_1643dd0>0?0:speed);
    RECON_ASSERT(err==0,"err == SCE_OK",s_file,"GameLoadingPlayGoWait",speed==1?0x656:0x640);
    Unk_SpinLockRelease(&g_1643db0.m.m_word);
}

// @func 0x0078f150 sym=_ZL21GameLoadingPlayGoWaitm
static void GameLoadingPlayGoWait(uint64_t) {
    if (!UseArchives() || !g_1643dac || g_152061c==1) {
        g_1643d58.m_flags[1]=1;
        DecrementLoadingState();
        return;
    }
    auto none=g_1644020.EndNode();
    auto lang=none;
    char key[32]={};
    if (g_1643d80.m_language!=kNoLanguage) {
        snprintf(key,31,"%s-%s",g_1a89630.m_languages[g_1643d80.m_language].m_speechName,g_1643d80.m_mode?ModeSuffix(g_1643d80.m_mode):"none");
        lang=g_1644020.FindNode(key);
    }
    auto world=g_1643d80.m_world?g_1644020.FindNode(g_1643d80.m_world):none;
    auto next=g_1643d80.m_next?g_1644020.FindNode(g_1643d80.m_next):none;
    auto movie=g_1643d80.m_movie?g_1644020.FindNode(g_1643d80.m_movie):none;
    if (g_1643d80.m_language!=kNoLanguage && g_1643d80.m_mode)
        RECON_ASSERT(lang!=none,"languageChunkSet != none",s_file,"GameLoadingPlayGoWait",0x5dc);
    RECON_ASSERT(world!=none || movie!=none,"worldChunkSet != none || movieChunkSet != none",
                 s_file,"GameLoadingPlayGoWait",0x5dd);
    if (!g_1643d58.m_flags[2]) {
        if (lang!=none && AddToPlayGoLanguageMask(g_1a89630.m_languages[g_1643d80.m_language].m_sceLanguage)) {
            char alt[32]={};
            snprintf(alt,31,"%s-%s",g_1a89630.m_languages[g_1643d80.m_language].m_speechName,
                     g_1643d80.m_mode==2?"sp":g_1643d80.m_mode==1?"mp":"none");
            auto other=g_1644020.FindNode(alt);
            RECON_ASSERT(other!=none,"otherLanguageChunkSet != none",s_file,"GameLoadingPlayGoWait",0x5f5);
            sub_078d920(alt,&other->value);
        }
        if (movie!=none) sub_078d920(g_1643d80.m_movie,&movie->value);
        if (next!=none) sub_078d920(g_1643d80.m_next,&next->value);
        if (world!=none) sub_078d920(g_1643d80.m_world,&world->value);
        if (lang!=none) sub_078d920(key,&lang->value);
        g_1643d58.m_flags[2]=1;
    }
    Unk_ChunkSet wanted;
    // The following world is prefetched but is not part of this wait.
    auto add=[&](Unk_StrNode<Unk_ChunkSet>* n) {
        if (n!=none) for (int i=0;i<2;++i) wanted.m_bits[i]|=n->value.m_bits[i];
    };
    add(world);
    add(lang);
    add(movie);
    if (!g_1643dac || g_152061c==1 || SetIsLocal(wanted,g_1644010)) {
        g_1643d58.m_flags[1]=1;
        g_1644100=0;
        g_1520620=0x3f800000;
        g_1643d58.m_movie=g_1643d80.m_movie;
        DecrementLoadingState();
        speed770(1);
        return;
    }
    ScePlayGoChunkId ids[100];
    auto count=ChunkSetToChunks(&wanted,ids);
    int64_t eta;
    int err=scePlayGoGetEta(g_1643dac,ids,count,&eta);
    RECON_ASSERT(err==0,"err == SCE_OK",s_file,"GameLoadingPlayGoWait",0x627);
    ScePlayGoProgress progress;
    err=scePlayGoGetProgress(g_1643dac,ids,count,&progress);
    RECON_ASSERT(err==0,"err == SCE_OK",s_file,"GameLoadingPlayGoWait",0x62a);
    auto base=g_16440f8;
    if (!base) g_16440f8=progress.progressSize;
    else RECON_ASSERT(base<=progress.progressSize,"g_ProgressBase <= progress.progressSize",s_file,"GameLoadingPlayGoWait",0x630);
    RECON_ASSERT(base<=progress.totalSize,"g_ProgressBase <= progress.totalSize",s_file,"GameLoadingPlayGoWait",0x631);
    float seconds=float(eta);
    float ratio=float(progress.progressSize-base)/float(progress.totalSize-base);
    memcpy(&g_1644100,&seconds,4);
    memcpy(&g_1520620,&ratio,4);
    speed770(2);
}
#include "unk/msg.h"
#include "unk/ndlib-util.h"
#include "../../corelib/system/platform/thread-ps4.h"
#include <stdlib.h>
extern "C" char* strtok_r(char*,const char*,char**);

template<class V> static void initChunks770(Unk_StrHashTable<V>& t) {
    using Node=Unk_StrNode<V>;
    t.m_initialized=false;
    auto mem=(uint8_t*)sub_0c7d290(0x390+sizeof(Node)*101,16,"",0,"");
    if (!mem) return;
    t.m_buckets=(Node**)mem;
    t.m_pDeadList=t.m_pNodes=(Node*)(mem+0x390);
    t.m_nodeSize=sizeof(Node);
    t.m_numNodes=100;
    t.m_pNodesEnd=t.m_pNodes+100;
    t.m_pMemory=mem;
    t.m_pBucketsEnd=t.m_buckets+112;
    t.m_numBuckets=112;
    *t.m_pBucketsEnd=t.m_pNodesEnd;
    t.m_pNodesEnd->next=t.m_pNodesEnd->prev=t.m_pNodesEnd;
    for(int i=0;i<100;++i) {
        auto n=t.m_pNodes+i;
        n->prev=i?n-1:nullptr;
        n->next=i<99?n+1:nullptr;
    }
    memset(t.m_buckets,0,0x380);
    t.m_initialized=true;
}
static void loadChunks770() {
    char path[256];
    snprintf(path,255,"%s/%s",DataRoot(),"chunks.txt");
    auto fs=g_1524a70.field_28;
    int32_t fh=0;
    fs->sub_0a489b0(path,&fh,0,0);
    if(!fh) return;
    Unk_FileStat stat;
    int err=fs->sub_0a48b00(fh,&stat);
    RECON_ASSERT(err>=0,"err.Succeeded()",s_file,"LoadChunksTxt",0x2b6);
    ScopedTempAllocator temp("",0,"");
    auto data=(char*)sub_0c810b0(stat.field_00+1,16);
    int64_t rd;
    err=fs->sub_0a48c00(fh,data,stat.field_00,&rd,0,0);
    RECON_ASSERT(err>=0,"err.Succeeded()",s_file,"LoadChunksTxt",0x2bd);
    data[stat.field_00]=0;
    err=fs->sub_0a48ab0(fh);
    RECON_ASSERT(err>=0,"err.Succeeded()",s_file,"LoadChunksTxt",0x2c0);
    if (!strncmp(data,"\xef\xbb\xbf",3)) data+=3;
    char *lines,*tokens;
    for(auto line=strtok_r(data,"\r\n",&lines);line;line=strtok_r(nullptr,"\r\n",&lines)) {
        const char* key=nullptr;
        Unk_ChunkSet set;
        for(auto tok=strtok_r(line," \t",&tokens);tok && *tok!='#';tok=strtok_r(nullptr," \t",&tokens)) {
            if (!key) key=g_1524a70.field_50->Cache(tok);
            else if(*tok>='0' && *tok<='9') {
                auto i=strtol(tok,nullptr,10);
                if (i>=100) continue; // bound malformed inputs
                if (!(set.m_bits[0]|set.m_bits[1])) g_1644068.Insert((uint16_t)i,key,1);
                set.m_bits[i>>6]|=1ull<<(i&63);
            } else {
                auto found=g_1644020.FindNode(tok);
                RECON_ASSERT(found!=g_1644020.EndNode(),"found != g_ChunkSets.End()",s_file,"LoadChunksTxt",0x2e7);
                if(found==g_1644020.EndNode()) continue;
                set.m_bits[0]|=found->value.m_bits[0];
                set.m_bits[1]|=found->value.m_bits[1];
            }
        }
        if(key) sub_07923b0(&g_1644020,key,&set,1);
    }
}
struct Unk_PlayGoInit770 { void* buffer; uint64_t size; };
extern "C" {
int sceSysmoduleLoadModule(uint16_t);
int scePlayGoInitialize(Unk_PlayGoInit770*);
int scePlayGoOpen(ScePlayGoHandle*,void*);
int scePlayGoGetInstallSpeed(ScePlayGoHandle,int32_t*);
}
static void checkInit770(int err,int line,const char* operation) {
    RECON_ASSERTF(err==0,"err == SCE_OK",s_file,"InitializePlayGo",line,
                  "%s failed: 0x%08X",operation,err);
}

// @func 0x00790030
void sub_0790030() {
    g_1643cd0=sub_0c6a5e0("",0,"",11);
    initChunks770(g_1644020);
    g_1644068.Init(100,"",0,"");
    initChunks770(g_16440b0);
    g_1643d58.m_world=g_1643d58.m_next="";
    g_1643d80.m_world="core";
    g_1643d80.m_next="common";
    g_1643d58.m_mode=g_1643d80.m_mode=0;
    g_1643d58.m_language=g_1643d80.m_language=kNoLanguage;
    memset(g_1643d58.m_flags,0,3);
    g_1643d80.m_flags[0]=g_1643d80.m_flags[1]=1;
    g_1643d80.m_flags[2]=0;
    Unk_AllocContext ctx={5};
    Unk_PlayGoInit770 init={sub_0c812c0(0x200000,&ctx,128),0x200000};
    g_1643de0=sub_0c6a5e0("",0,"",0);
    Unk_ThreadAttr attr={0x8000,0x2bc,0xf0,1,"NdCheckPlayGoStatusThread"};
    CreateThread(&attr,(Unk_ThreadEntry)CheckPlayGoStatus,nullptr);
    g_1643df0.m_bits[0]=g_1643df0.m_bits[1]=0;
    loadChunks770();
    int err=sceSysmoduleLoadModule(0x83);
    RECON_ASSERTF(err==0,"err == SCE_OK",s_file,"InitializePlayGo",0x586,
                  "sceSysmoduleLoadModule(SCE_SYSMODULE_PLAYGO) failed: 0x%08X",err);
    err=scePlayGoInitialize(&init);
    RECON_ASSERTF(err==0,"err == SCE_OK",s_file,"InitializePlayGo",0x589,
                  "scePlayGoInitialize failed: 0x%08X",err);
    err=scePlayGoOpen(&g_1643dac,nullptr);
    if ((uint32_t)err==0x80b20008) {
        if (!UseArchives() || GameObj()[0x2e3e]) {
            g_1643dac=0;
            return;
        }
        if (!g_1b76710[0]) {
            RECON_ASSERTF(false,"err == SCE_OK",s_file,"InitializePlayGo",0x59a,
                          "scePlayGoOpen failed -- you forgot to add 'realuser' to your arguments.");
            g_1643dac=0;
            return;
        }
    }
    checkInit770(err,0x59e,"scePlayGoOpen");
    checkInit770(scePlayGoGetInstallSpeed(g_1643dac,&g_1520618),0x5a1,"scePlayGoGetInstallSpeed");
    checkInit770(scePlayGoGetLanguageMask(g_1643dac,&g_1643dd8),0x5a4,"scePlayGoGetLanguageMask");
    int count=0;
    for(int i=99;i>=0;--i) {
        uint16_t id=i;
        int8_t locus;
        if(!scePlayGoGetLocus(g_1643dac,&id,1,&locus)) { count=i+1; break; }
    }
    RECON_ASSERT(count,"false",s_file,"CountPackageChunks",0x509);
    g_152061c=count;
    bool loaded=g_1644068.Find(0).node!=g_1644068.EndNode();
    printf("InitializePlayGo: running %s, %s pkg installed with %d chunks, chunks.txt %s\n",
           !UseArchives()?"live code":GameObj()[0x2e3e]?"emuledisc":"from pkg",
           count==1?"stub":"real",count,loaded?"is loaded":"IS NOT available");
    RECON_ASSERT(g_1643de0,"g_pCheckPlayGoStatus",s_file,"UpdatePlayGo",0x56b);
    __atomic_store_n(&g_1643de0->field_20,1,__ATOMIC_SEQ_CST);
    sub_0c6a820(g_1643de0,1);
    sub_0c6b160(g_1643de0,0,0);
}
