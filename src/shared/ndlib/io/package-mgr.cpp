// package-mgr.cpp
//
// TU 1183, 89 functions, 0x00a50a50 .. 0x00a5a3f0.  Reconstructed by recon-io.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/package-mgr.cpp
//
// What it is: class 'PackageMgr' [N] (Unk_PackageMgr, unk/ndlib-io.h Section
// D.8), the one streaming loader of pak files ("packages": levels, actors,
// cutscene paks).  The single instance is g_1754d68 (g_packageMgr [N]).
//
//   * Requests: RequestPackage / PreparePackageForLoading take one of the 350
//     Package records, build the pak path (sub_0a57d20) and queue it in the
//     load queue.  Requests are counted (field_290); LogoutPackage drops one.
//   * Streaming: one package at a time (m_loadingPackage).  Its file is found
//     (optional ExistsAsync probes of the normal and '-tstrm' variants in two
//     directories), opened with OpenAsync and read front to back by up to
//     g_maxNumAsyncReadOps PreadAsync requests of g_dataRequestSize bytes
//     into a ring buffer (UpdateFileStreaming).  The update steps consume the
//     ring (ConsumeData):
//       - the 0x2c-byte pak header (magic 0xa79, page count < standard pages),
//       - the header pages (whole loading-heap pages, field_250),
//       - every page into a free sub-page range of a loading-heap page (DEBUG
//         pages only when g_1757af4, TEMP pages into whole pages),
//       - the optional VRAM part: whole heap pages handed to the texture
//         manager (sub_0b04a90) and released by ReleaseLoadedVramPages.
//   * Login: finished packages wait in the login queue; DoLogin calls the
//     login callback (g_1757b28) for one item of the login table per call
//     and, at the end, the listeners of the manager.
//   * Logout / unload: LogoutPackage logs out and parks the package for 3
//     frames (m_framesUntilUnload) before Package::Unload.
//   * UpdateLoginPackage (0xa56dd0) is the time-budgeted update of both the
//     loading and the login package; Tick adds a consistency check.
//
// On-disk format read here (the pak file):
//   0x00  Unk_PakHdr, 0x2c bytes: u16 magic 0xa79, i32 header bytes, item
//         table location, page count, page-entry offset, fixup-list count (8)
//         and offset, VRAM bytes, VRAM table location.
//   then  the header pages (Unk_PakHdr::field_04 bytes, cut in s_PageSize
//         pieces); they hold the page entries {offset in file, m_pageSize,
//         type} and the 8 pointer-fixup lists used by sub_0a4f680.
//   then  the pages, in entry order, each at its entry's file offset.
//   then  the VRAM part (Unk_PakHdr::field_20 bytes), described by the VRAM
//         table: a count and 8-byte entries sorted by the 64-bit key at +0x28
//         of the entry they point to (sub_0a58750).
//
// Names from strings (assert expression / function texts of this TU):
// PackageMgr, g_packageMgr, Init, ConsumeData, CancelLoadOfPackage,
// UpdatePackage_Status_OpenFile / _LoadingHeader / _LoadingPages /
// _LoadingVram / _DoingLogin, FreeLoginPages, ShutdownFileStreaming, DoLogin,
// DoLogout, UpdateFileStreaming, ReleaseLoadedVramPages, UpdateLoginPackage,
// LogoutPackage, UnloadPackages, IsLoadQueuePrefetched, Tick,
// PreparePackageForLoading, RequestPackage, ReloadPackage, AllocateSubPage,
// AllocateLoginData, GetLoadedPackagesJson, QuickSort (bigsort.h); members
// m_loadingPackage, m_loginPackage, m_loadQueueCt, kMaxPackageSlots,
// m_dataAvailable, m_bufferReadPos, m_numPackagesAwaitingUnload,
// kMaxNumPackagesAwaitingUnload, m_framesUntilUnload, m_fileHandle,
// m_openfileOp, m_loadedPageCt, m_nickName, kMaxPakFileNameLength,
// g_dataRequestSize, g_maxNumAsyncReadOps,
// m_allocationGlobalPackageMgrRingBufferSize; the command 'getLoadedPackages'.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"       // g_1524a70, PushAllocator, sub_0c812c0, sub_0c84a70, rdtsc globals
#include "unk/corelib-memory.h" // sub_0c7cf50
#include "unk/memory.h"        // Unk_SpinLockAcquire / Release, sub_0c823f0
#include "unk/msg.h"           // ScopedTempAllocator, sub_0c845c0
#include "unk/ndlib-util.h"    // StringToStringId, sub_0c810b0
#include "unk/ndlib-io.h"
#include "../../corelib/memory/allocator-heap.h"   // AllocatorHeap
#include "../../corelib/job/job-system.h"          // sub_0c6a5e0, sub_0c6a740

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// @func 0x00a50a50 sym=_ZL11sub_0a50a50PcmPKcz
// @func 0x00a50b10 sym=_ZL11sub_0a50b10PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a50a50, sub_0a50b10)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/package-mgr.cpp";

static_assert(sizeof(Unk_PackageMgr) == 0x2d88, "PackageMgr spans 0x1754d68 .. 0x1757af0");
static_assert(sizeof(Unk_Package) == 0x2a8, "Package records are 0x2a8 bytes");

// ---------------------------------------------------------------------------
// Globals of this TU and the ones it reads
// ---------------------------------------------------------------------------

// .data tunables (declared in unk/ndlib-io.h D.8; initial values read from the
// image's .data): g_dataRequestSize [N] and g_maxNumAsyncReadOps [N] (names from
// the Init assert text), and the "stream again after each step" flag.
uint32_t g_1525a58 = 0x100000;
uint32_t g_1525a5c = 0x20;
bool     g_1525a60 = true;

// The debug flags g_1757af0 / af1 / af2 / g_1757b08 are defined by the upper
// half (the recon-io2 block below).  The three below are used by the lower half only.
// INFERRED: defined here; the lead merges both halves.
bool     g_1757af4;          // [V] load DEBUG pages (else they are skipped)
float    g_1757b04;          // [V] time (ms) the VRAM step started waiting for the texture manager
int32_t  g_1757b10;          // [V] high-water of TEMP pages

// The texture manager's job counter (field at g_1820740 + 0xd14c8).
static inline Unk_JobHandle *TexMgrCounter()
{
    return *(Unk_JobHandle **)(g_1820740 + 0xd14c8);
}

// Game configuration bytes read here (g_1524a70.field_00, Unk_GameIface).
// INFERRED: accessed as raw bytes; the object's layout belongs to recon-level.
static inline const uint8_t *GameCfg()
{
    return (const uint8_t *)g_1524a70.field_00;
}
static inline const char *GameCfgDirA() { return (const char *)(GameCfg() + 0x1998); }   // data dir (prefetch prefix)
static inline const char *GameCfgDirB() { return (const char *)(GameCfg() + 0x1598); }
static inline bool GameCfgProbeA() { return GameCfg()[0x2e20] != 0; }      // probe dir A
static inline bool GameCfgProbeB() { return GameCfg()[0x2e21] != 0; }      // probe -tstrm variants
static inline const char *GameCfgPakPrefix() { return (const char *)(GameCfg() + 0x2e22); }
static inline bool GameCfgPrefetch() { return GameCfg()[0x2e3d] != 0; }
static inline bool GameCfgFlag2e9f() { return GameCfg()[0x2e9f] != 0; }

static inline Unk_FileSystem *FileSystem()
{
    return g_1524a70.field_28;
}

static inline uint64_t ReadTsc()
{
    return __builtin_ia32_rdtsc();
}

// Seconds between two rdtsc values (whole part + fraction, as compiled).
static inline float TscToSeconds(uint64_t dt)
{
    uint64_t q = dt / g_153d958;
    return (float)q + (float)(dt - q * g_153d958) / (float)g_153d958;
}

static inline uint32_t AlignUp32(uint32_t v, uint32_t align)
{
    return (v + align - 1) & (0u - align);
}

static inline bool IsStatusLoadedOrDataLoaded(int32_t status)
{
    return (status | 2) == kPackageStatusLoaded;   // 9 or 11
}

// ---------------------------------------------------------------------------
// $cmd::getLoadedPackages, construction, Init
// ---------------------------------------------------------------------------

// @func 0x00a50c30
// $cmd::getLoadedPackages: the JSON list of loaded packages sent to the
// (compiled-out) tools connection.
void sub_0a50c30(void)
{
    ScopedTempAllocator temp("", 0, "");
    char *out = (char *)operator new(0x5000);   // the plain forms, not new[] / delete[] [V 0xa50c58]
    out[0] = 0;
    GetLoadedPackagesJson(&g_1754d68, out);
    g_1754370.sub_0a4b350(out, NULL);
    operator delete(out);
}

// @func 0x00a50ca0
// Constructor (only used by the static initialiser, where it is inlined):
// everything zero, the listener list sentinel gets the base vtable.
Unk_PackageMgr::Unk_PackageMgr()
{
    m_listeners.m_next = NULL;
    m_listeners.m_prev = NULL;
    field_2bc8 = NULL;
    field_2bd0 = 0;
    field_2d80 = NULL;
    memset(&m_packages, 0, 0x2669);           // m_packages .. field_2690
    memset(field_2694, 0, sizeof(field_2694));
    memset(field_2798, 0, 0x305);             // the three VRAM arrays .. field_2a9c
    field_2aa0 = 0;
    memset(field_2aa4, 0, sizeof(field_2aa4));
    memset(field_2b24, 0, sizeof(field_2b24));
    field_2ba4 = 0;
    field_2ba8 = 0;
    field_2bac = 0;
    field_2bb0 = 0;
    field_2bb4 = 0;
    field_2bb8 = 0;
    field_2bbc = 0;
    field_2bc0 = 0;
    memset(field_2bd8, 0, sizeof(field_2bd8));
    field_2c58 = 0;
    memset(field_2c60, 0, sizeof(field_2c60));
    field_2d60 = 0;
}

// @func 0x00a50e30
// Init [N]: takes the configuration, allocates the ring buffer (memory
// context 5) and the 350 Package records (from a heap over memory context
// 0x4e) and resets the queues.
void sub_0a50e30(Unk_PackageMgr *mgr, const Unk_PackageMgrConfig *pConfig)
{
    RECON_ASSERT(g_1525a5c * g_1525a58 <= pConfig->m_allocationGlobalPackageMgrRingBufferSize,
                 "g_dataRequestSize * g_maxNumAsyncReadOps <= pConfiguration->m_allocationGlobalPackageMgrRingBufferSize",
                 s_file, "Init", 0xb4);
    mgr->m_config = *pConfig;
    mgr->m_config.field_10 = sub_0a510f0;
    mgr->field_2a9c = false;
    mgr->field_2aa0 = 0;
    mgr->field_2ba4 = 0;
    mgr->field_2ba8 = 0;
    mgr->field_2bac = 0;
    mgr->field_2bb0 = 0;
    mgr->field_2bb4 = 0;
    mgr->field_2bb8 = 0;
    Unk_AllocContext ringContext = { 5 };
    mgr->field_2bc8 = (uint8_t *)sub_0c812c0(mgr->m_config.m_allocationGlobalPackageMgrRingBufferSize,
                                             &ringContext, 0x10);
    mgr->field_2678 = 0;
    memset(mgr->field_2798, 0, 0x300);

    void *heapMem = sub_0c7cf50(0x4e, "", 0, "");
    uint64_t heapSize = sub_0c7d010(0x4e);
    {
        AllocatorHeap heap(NULL);
        heap.sub_0c7ec20(heapMem, heapSize);
        PushAllocator((Unk_Allocator *)&heap, "", 0, "");
        // INFERRED: new Package[kMaxPackageSlots] through a 16-byte aligned operator new[];
        // the element count sits in an 8-byte cookie and the array starts at +8
        // (size 0x3a1b8 at 0xa50f7f, m_packages = block + 8 at 0xa50f96).
        uint64_t *block = (uint64_t *)sub_0c810b0(8 + Unk_PackageMgr::kMaxPackageSlots * sizeof(Unk_Package), 0x10);
        block[0] = Unk_PackageMgr::kMaxPackageSlots;
        Unk_Package *packages = (Unk_Package *)(block + 1);
        for (int i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++)
            packages[i].sub_0a5b5f0();
        mgr->m_packages = packages;
        PopAllocator();
    }

    for (int i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        mgr->m_packages[i].sub_0a5b610(0x4b0, NULL);
        mgr->m_packages[i].sub_0a5b660();
        mgr->field_0030[i] = 0;
        mgr->field_05a8[i] = NULL;
        mgr->field_1b88[i] = NULL;
    }
    mgr->field_2690 = false;
    mgr->field_2bd0 = 0;
    memset(mgr->field_2aa4, 0, sizeof(mgr->field_2aa4));
    memset(mgr->field_2b24, 0, sizeof(mgr->field_2b24));
    mgr->field_2c58 = 1;
    mgr->m_listeners.m_next = &mgr->m_listeners;
    mgr->m_listeners.m_prev = &mgr->m_listeners;
    mgr->field_2d80 = sub_0c6a5e0("", 0, "", 0);
}

// @func 0x00a510f0
// Milliseconds since startup from the TSC (installed as config field_10).
uint32_t sub_0a510f0(void)
{
    const uint64_t start = g_1b76778;   // read before the counter [V 0xa510f7]
    return (uint32_t)(int32_t)(TscToSeconds(ReadTsc() - start) * 1000.0f);
}

// @func 0x00a511a0
// Adds a login listener at the head of the list.
void sub_0a511a0(Unk_PackageMgr *mgr, Unk_PackageMgrListener *pNode)
{
    // The node's next pointer is first set to the node itself, then overwritten [V 0xa511a0];
    // the head's old next node is relinked through the node's own prev pointer (reloaded).
    pNode->m_next = pNode;
    pNode->m_next = mgr->m_listeners.m_next;
    pNode->m_prev = &mgr->m_listeners;
    pNode->m_next->m_prev = pNode;
    pNode->m_prev->m_next = pNode;
}

// @func 0x00a511d0
// Removes a login listener.
void sub_0a511d0(Unk_PackageMgr *mgr, Unk_PackageMgrListener *pNode)
{
    (void)mgr;
    pNode->m_next->m_prev = pNode->m_prev;
    pNode->m_prev->m_next = pNode->m_next;
    pNode->m_next = NULL;
    pNode->m_prev = NULL;
}

// @func 0x00a511f0
// Releases the cancelled reads and the closes that have completed.
void sub_0a511f0(Unk_PackageMgr *mgr)
{
    for (int i = 0; i < 32; i++) {
        if (mgr->field_2aa4[i] != 0 && FileSystem()->sub_0a495b0(mgr->field_2aa4[i], NULL, NULL)) {
            FileSystem()->ReleaseOp(mgr->field_2aa4[i]);
            mgr->field_2aa4[i] = 0;
        }
    }
    for (int i = 0; i < 32; i++) {
        if (mgr->field_2b24[i] != 0 && FileSystem()->sub_0a495b0(mgr->field_2b24[i], NULL, NULL)) {
            FileSystem()->ReleaseOp(mgr->field_2b24[i]);
            mgr->field_2b24[i] = 0;
        }
    }
}

// @func 0x00a512b0
// Cancelled reads not yet released.
int32_t sub_0a512b0(const Unk_PackageMgr *mgr)
{
    int32_t n = 0;
    for (int i = 0; i < 32; i++)
        if (mgr->field_2aa4[i] != 0)
            n++;
    return n;
}

// Removes every occurrence of pPackage from a 350-entry list (shift down,
// clear the last slot).
static inline void RemoveFromList(Unk_Package **list, const Unk_Package *pPackage)
{
    for (uint32_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        if (list[i] == pPackage) {
            for (uint32_t j = i; j < Unk_PackageMgr::kMaxPackageSlots - 1; j++)
                list[j] = list[j + 1];
            list[Unk_PackageMgr::kMaxPackageSlots - 1] = NULL;
            i--;
        }
    }
}

// @func 0x00a51400
// Removes a package from the load queue, the login queue and the logout
// requests.  Quirk kept: the queue counts are not changed.
void sub_0a51400(Unk_PackageMgr *mgr, Unk_Package *pPackage)
{
    if (pPackage == NULL)
        return;
    RemoveFromList(mgr->field_05a8, pPackage);
    RemoveFromList(mgr->field_1098, pPackage);
    RemoveFromList(mgr->field_1b88, pPackage);
}

// @func 0x00a51690
// True when the package is in the load queue.
bool sub_0a51690(const Unk_PackageMgr *mgr, const Unk_Package *pPackage)
{
    for (uint32_t i = 0; i < (uint32_t)mgr->field_2678; i++)
        if (mgr->field_05a8[i] == pPackage)
            return true;
    return false;
}

// @func 0x00a516c0
// True when the package is in the login queue.
bool sub_0a516c0(const Unk_PackageMgr *mgr, const Unk_Package *pPackage)
{
    for (uint32_t i = 0; i < (uint32_t)mgr->field_267c; i++)
        if (mgr->field_1098[i] == pPackage)
            return true;
    return false;
}

// True when a free sub-page range can hold `size` bytes aligned to `align`
// (after a 0x24-byte page header when withHeader).
static inline bool FreeRangeFits(Unk_PakPageHdr *pHdr, uint32_t size, uint32_t align, bool withHeader)
{
    uint32_t start = (uint32_t)(uintptr_t)pHdr;
    if (!withHeader)
        return AlignUp32(start, align) - start + size <= Unk_Package::PageMaxSize(pHdr);
    start += 0x24;
    return AlignUp32(start, align) - start + size <= Unk_Package::PageMaxSize(pHdr) - 0x24u;
}

// @func 0x00a516f0
// First free sub-page range in the MAIN / VRAM / OTHER pages of the loaded
// packages (status DataIsLoaded or Loaded, not the loading one) that can take
// `size` bytes at `align`.
Unk_PakPageHdr *sub_0a516f0(Unk_PackageMgr *mgr, uint32_t size, uint32_t align, bool withHeader)
{
    for (uint32_t p = 0; p < Unk_PackageMgr::kMaxPackageSlots; p++) {
        Unk_Package *pPackage = &mgr->m_packages[p];
        if (!IsStatusLoadedOrDataLoaded(pPackage->m_status) || pPackage == mgr->field_2680)
            continue;
        for (uint32_t i = 0; i < pPackage->m_currentPage; i++) {
            Unk_PakPageHdr *pPageHdr = pPackage->field_008[i];
            if (pPageHdr == NULL || pPageHdr->field_10 == 1 || pPageHdr->field_10 == 4)
                continue;
            Unk_PakPageHdr *subPages[64];
            int32_t numSubPages = Unk_Package::GetSubPages(
                (Unk_PakPageHdr *)sub_0a500b0(&g_1754c10, pPageHdr), subPages);
            for (int32_t s = 0; s < numSubPages; s++) {
                Unk_PakPageHdr *pSub = subPages[s];
                if (pSub->m_owningPackageIndex == Unk_PakPageHdr::kInvalidPackageIndex
                    && FreeRangeFits(pSub, size, align, withHeader))
                    return pSub;
            }
        }
    }
    return NULL;
}

// @func 0x00a519c0
// GetContainingPage [N] ('g_packageMgr.GetContainingPage'): the loading-heap
// page holding p.
void *sub_0a519c0(const void *p)
{
    return sub_0a500b0(&g_1754c10, p);
}

// @func 0x00a519e0
// sub_0a516f0 for the DEBUG pages: walks the sub-page headers of each DEBUG
// page until their masks cover the page.
Unk_PakPageHdr *sub_0a519e0(Unk_PackageMgr *mgr, uint32_t size, uint32_t align, bool withHeader)
{
    for (uint32_t p = 0; p < Unk_PackageMgr::kMaxPackageSlots; p++) {
        Unk_Package *pPackage = &mgr->m_packages[p];
        if (!IsStatusLoadedOrDataLoaded(pPackage->m_status) || pPackage == mgr->field_2680)
            continue;
        for (uint32_t i = 0; i < pPackage->m_currentPage; i++) {
            Unk_PakPageHdr *pPageHdr = pPackage->field_008[i];
            if (pPageHdr == NULL || pPageHdr->field_10 != 1)
                continue;
            Unk_PakPageHdr *pSub = (Unk_PakPageHdr *)sub_0a500b0(&g_1754c10, pPageHdr);
            uint64_t covered = 0;
            do {
                covered |= pSub->m_maskAlloc.m_bits;
                if (pSub->m_owningPackageIndex == Unk_PakPageHdr::kInvalidPackageIndex
                    && FreeRangeFits(pSub, size, align, withHeader))
                    return pSub;
                pSub = Unk_Package::sub_0a5ad10(pSub);
            } while (covered != ~(uint64_t)0);
        }
    }
    return NULL;
}

// @func 0x00a51bc0
// ConsumeData [N]: copies `size` bytes out of the ring buffer (wrapping).
void ConsumeData(Unk_PackageMgr *mgr, void *pDest, uint32_t maxDestSize, uint32_t size)
{
    RECON_ASSERT(size <= maxDestSize, "size <= maxDestSize", s_file, "ConsumeData", 0x20e);
    uint32_t first = mgr->m_config.m_allocationGlobalPackageMgrRingBufferSize - mgr->field_2bb4;
    if (size <= first)
        first = size;
    memcpy(pDest, mgr->field_2bc8 + mgr->field_2bb4, first);
    if (first != size)
        memcpy((uint8_t *)pDest + first, mgr->field_2bc8, size - first);
    mgr->field_2bac -= size;
    mgr->field_2bb4 = (mgr->field_2bb4 + size) % mgr->m_config.m_allocationGlobalPackageMgrRingBufferSize;
}

// @func 0x00a51c80
// Drops `size` bytes of the ring buffer.
void sub_0a51c80(Unk_PackageMgr *mgr, uint32_t size)
{
    mgr->field_2bac -= size;
    mgr->field_2bb4 = (mgr->field_2bb4 + size) % mgr->m_config.m_allocationGlobalPackageMgrRingBufferSize;
}

// ---------------------------------------------------------------------------
// Streaming steps: find and open the file, read the pak header
// ---------------------------------------------------------------------------

// OpenAsync with the argument order of the machine code (path, &fh, &op,
// flags 0, priority 0).  UNRESOLVED: Section B of unk/ndlib-io.h still lists
// (path, pFh, flags, pOp, priority); the call below follows that declaration
// until the lead's fix lands, the values are the same.
static inline void OpenPakFile(const char *path, Unk_Package *pPackage)
{
    FileSystem()->OpenAsync(path, &pPackage->field_1e8, &pPackage->field_160, 0, 0);
}

// @func 0x00a51ca0
// kPackageStatusWanted: builds the four candidate paths (dir A / dir B, normal
// and '-tstrm.pak') and either probes them with ExistsAsync (status
// DoesFileExists) or, with no probing configured, opens dir A directly.
// Nothing happens while sub_0791770() reports another load state.
void sub_0a51ca0(Unk_PackageMgr *mgr)
{
    if (sub_0791770() != 0)
        return;
    char pathA[0x400];
    char pathB[0x400];
    char tstrmA[0x400];
    char tstrmB[0x400];
    sub_037d320(pathA, "%s/%s", GameCfgDirA(), mgr->field_2680->field_0c4);
    sub_037d320(pathB, "%s/%s", GameCfgDirB(), mgr->field_2680->field_0c4);
    {
        // The pak name without its '.pak'.
        const char *pakName = mgr->field_2680->field_0c4;
        size_t len = strlen(pakName);
        char baseName[len + 1];
        strcpy(baseName, pakName);
        baseName[len - 4] = 0;
        sub_037d320(tstrmA, "%s/%s-tstrm.pak", GameCfgDirA(), baseName);
        sub_037d320(tstrmB, "%s/%s-tstrm.pak", GameCfgDirB(), baseName);
    }
    Unk_Package *pPackage = mgr->field_2680;
    pPackage->field_1e8 = 0;
    memset(pPackage->field_148, 0, sizeof(pPackage->field_148));
    const bool probeTstrm = GameCfgProbeB();
    if (GameCfgProbeA()) {
        pPackage->m_status = kPackageStatusDoesFileExists;
        pPackage->field_150[0] = 0;
        pPackage->field_150[1] = 0;
        FileSystem()->ExistsAsync(pathB, &pPackage->field_148[0], &pPackage->field_150[0]);
        pPackage = mgr->field_2680;
        FileSystem()->ExistsAsync(pathA, &pPackage->field_148[1], &pPackage->field_150[1]);
        if (probeTstrm) {
            pPackage = mgr->field_2680;
            pPackage->field_150[2] = 0;
            pPackage->field_150[3] = 0;
            FileSystem()->ExistsAsync(tstrmB, &pPackage->field_148[2], &pPackage->field_150[2]);
            pPackage = mgr->field_2680;
            FileSystem()->ExistsAsync(tstrmA, &pPackage->field_148[3], &pPackage->field_150[3]);
        }
    } else if (probeTstrm) {
        pPackage->m_status = kPackageStatusDoesFileExists;
        pPackage->field_150[1] = 0;
        pPackage->field_150[3] = 0;
        FileSystem()->ExistsAsync(tstrmA, &pPackage->field_148[3], &pPackage->field_150[3]);
        pPackage = mgr->field_2680;
        FileSystem()->ExistsAsync(pathA, &pPackage->field_148[1], &pPackage->field_150[1]);
    } else {
        pPackage->m_status = kPackageStatusOpenFile;
        OpenPakFile(pathA, pPackage);
    }
    mgr->field_2680->field_200 = ReadTsc();
}

// Polls one ExistsAsync op; releases it once it is done.
static inline bool PollExistsOp(int32_t *pOp)
{
    bool done = FileSystem()->sub_0a495b0(*pOp, NULL, NULL);
    if (done && *pOp != 0) {
        FileSystem()->ReleaseOp(*pOp);
        *pOp = 0;
    }
    return done;
}

// @func 0x00a51f70
// kPackageStatusDoesFileExists: once the four probes are done, picks the
// directory (field_14c) and the '-tstrm' variant (field_14d) from the probe
// results and the game configuration, then opens the file (status OpenFile).
// Probe results: e[0] dir B .pak, e[1] dir A .pak, e[2] dir B -tstrm,
// e[3] dir A -tstrm.  The cascade is kept as compiled.
void sub_0a51f70(Unk_PackageMgr *mgr)
{
    bool done0 = PollExistsOp(&mgr->field_2680->field_150[0]);
    bool done1 = PollExistsOp(&mgr->field_2680->field_150[1]);
    bool done2 = PollExistsOp(&mgr->field_2680->field_150[2]);
    if (!FileSystem()->sub_0a495b0(mgr->field_2680->field_150[3], NULL, NULL))
        return;
    if (mgr->field_2680->field_150[3] != 0) {
        FileSystem()->ReleaseOp(mgr->field_2680->field_150[3]);
        mgr->field_2680->field_150[3] = 0;
    }
    if (!(done0 && done1 && done2))
        return;

    Unk_Package *pPackage = mgr->field_2680;
    const bool *e = pPackage->field_148;
    const bool A = GameCfgProbeA();
    const bool B = GameCfgProbeB();
    bool useDirA;
    bool useTstrm;
    if (!A && !B) {
        useDirA = true;  useTstrm = false;
    } else if (A && !B && e[1] && !e[0]) {
        useDirA = true;  useTstrm = false;
    } else if (e[0] && A && !B) {
        useDirA = false; useTstrm = false;
    } else if (!e[2] && B && e[3]) {
        useDirA = true;  useTstrm = true;
    } else if (!e[2] && B && A && e[0]) {
        useDirA = false; useTstrm = false;
    } else if (e[2] && A && B) {
        useDirA = false; useTstrm = true;
    } else if (!e[2] && !e[0] && A && B && (e[3] || e[1])) {
        useDirA = true;  useTstrm = false;
    } else if (!e[3] && B && !A && e[1]) {
        useDirA = true;  useTstrm = false;
    } else {
        CancelLoadOfPackage(mgr, "File does not exist");
        return;
    }
    pPackage->field_14c = useDirA;
    pPackage->field_14d = useTstrm;

    char path[0x400];
    if (!pPackage->field_14d) {
        sub_0a524c0(path, "%s/%s", pPackage->field_14c ? GameCfgDirA() : GameCfgDirB(), pPackage->field_0c4);
    } else {
        size_t len = strlen(pPackage->field_0c4);
        char baseName[len + 1];
        strcpy(baseName, pPackage->field_0c4);
        baseName[len - 4] = 0;
        sub_0a524c0(path, "%s/%s-tstrm.pak", mgr->field_2680->field_14c ? GameCfgDirA() : GameCfgDirB(),
                    baseName);
    }
    OpenPakFile(path, mgr->field_2680);
    mgr->field_2680->m_status = kPackageStatusOpenFile;
}

// @func 0x00a52370
// CancelLoadOfPackage [N]: prints the reason and logs the loading package out.
void CancelLoadOfPackage(Unk_PackageMgr *mgr, const char *fmt, ...)
{
    char reason[0xc00];
    va_list args;
    va_start(args, fmt);
    vsnprintf(reason, sizeof(reason), fmt, args);
    va_end(args);
    reason[sizeof(reason) - 1] = 0;
    RECON_ASSERT(mgr->field_2680, "m_loadingPackage", s_file, "CancelLoadOfPackage", 0xbb4);
    sub_0c84610(6);
    sub_0c84a70("Canceling load of package [%s] - %s\n", mgr->field_2680->field_040, reason);
    Unk_Package *pPackage = mgr->field_2680;
    mgr->field_2680 = NULL;
    LogoutPackage(mgr, pPackage);
}

// @func 0x00a524c0
// vsnprintf into a 0x400-byte buffer; returns the buffer.
char *sub_0a524c0(char *buf, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x400, fmt, args);
    va_end(args);
    return buf;
}

// @func 0x00a52570
// UpdatePackage_Status_OpenFile [N]: when the open completes (and no
// cancelled read is still pending) the first read is issued at offset 0 and
// the package goes to LoadingPakHeader.
void UpdatePackage_Status_OpenFile(Unk_PackageMgr *mgr)
{
    union { int m_code; uint64_t m_raw; } err;   // Q14: the result lives in an 8-byte slot [V 0xa52585]
    if (!FileSystem()->sub_0a495b0(mgr->field_2680->field_160, &err.m_code, NULL))
        return;
    if (err.m_code >= 1) {
        sub_0c84610(6);
        Unk_Package *pPackage = mgr->field_2680;
        sub_0c84a70("FAILED TO OPEN PACKAGE %s:\nPath: %s (%s)\n", pPackage->field_040, pPackage->field_0c4,
                    pPackage->field_14c ? "global" : "local");
        CancelLoadOfPackage(mgr, "Could not open file! - Does it even exist?");
        return;
    }
    if (sub_0a512b0(mgr) != 0)
        return;
    FileSystem()->ReleaseOp(mgr->field_2680->field_160);
    Unk_Package *pPackage = mgr->field_2680;
    pPackage->field_160 = 0;
    RECON_ASSERT(pPackage->field_1e8, "m_loadingPackage->m_fileHandle", s_file, "UpdatePackage_Status_OpenFile", 0x37a);
    pPackage = mgr->field_2680;
    pPackage->m_status = kPackageStatusLoadingPakHeader;
    pPackage->field_1f0 = 0;
    pPackage->field_1f4 = 0;
    pPackage->m_currentPage = 0;
    pPackage->field_218 = 0;
    mgr->field_2bac = 0;
    mgr->field_2ba4 = 0;
    mgr->field_2ba8 = 0;
    mgr->field_2bb4 = 0;
    mgr->field_2bb8 = 0;
    FileSystem()->PreadAsync(pPackage->field_1e8, mgr->field_2bc8, 0, g_1525a58,
                             &pPackage->field_168[pPackage->field_164], 0, false);
    mgr->field_2680->field_164++;
    mgr->field_2bb8 += g_1525a58;
    mgr->field_2ba4 += g_1525a58;
}

// @func 0x00a52740
// kPackageStatusLoadingPakHeader: once 0x2c bytes are in, copies the pak
// header from the start of the ring (it stays in the ring: it is also the
// start of header page 0) and checks the magic and the page count.
void sub_0a52740(Unk_PackageMgr *mgr)
{
    if (mgr->field_2bac < sizeof(Unk_PakHdr))
        return;
    memcpy(&mgr->field_2680->field_220, mgr->field_2bc8, sizeof(Unk_PakHdr));
    Unk_Package *pPackage = mgr->field_2680;
    if (pPackage->field_220 != 0xa79) {
        CancelLoadOfPackage(mgr, "Level [%s] is an older version, found 0x%08x instead of 0x%08x!\n",
                            pPackage->field_040, (int)(int16_t)pPackage->field_220, 0xa79);
        return;
    }
    if (pPackage->field_230 >= g_1754d1c) {
        // The page count is passed too (not used by the format).
        CancelLoadOfPackage(mgr, "Level [%s] contains too many pages!\n", pPackage->field_040,
                            pPackage->field_230);
        return;
    }
    pPackage->m_status = kPackageStatusLoadingHeader;
    pPackage->field_2a0 = pPackage->field_224;
    pPackage->field_14e = 0;
}

static inline const Unk_PakHdr *LoadingPakHdr(const Unk_Package *pPackage)
{
    return (const Unk_PakHdr *)&pPackage->field_220;
}

static inline Unk_PakPageEntry *LoadingPageEntry(Unk_Package *pPackage, uint32_t index)
{
    return GetPakHdrPageEntry(LoadingPakHdr(pPackage), (uint8_t *const *)pPackage->field_250, index);
}

// @func 0x00a527e0
// UpdatePackage_Status_LoadingHeader [N] (under g_1757b40): reads the next
// header page into a whole loading-heap page.  When the heap is short of
// pages (fewer than page count + 10 free) it waits while anything else may
// still free memory.  After the last header page it reserves a sub-page range
// for every page of the pak (TEMP pages get whole pages; DEBUG pages are
// skipped unless g_1757af4) and moves to LoadingPages.
void UpdatePackage_Status_LoadingHeader(Unk_PackageMgr *mgr)
{
    Unk_SpinLockAcquire(&g_1757b40.m.m_word);
    uint32_t size = mgr->field_2680->field_2a0;
    if (g_1754d18 <= (int32_t)size)
        size = g_1754d18;
    int32_t freePages = sub_0a50130(&g_1754c10) - sub_0a4fed0(&g_1754c10)
                      + sub_0a50140(&g_1754c10) - sub_0a4fef0(&g_1754c10);
    if (freePages < mgr->field_2680->field_230 + 10) {
        if (mgr->field_2688 != NULL || mgr->field_267c != 0)
            goto done;
        for (uint32_t i = 0; i < Unk_PackageMgr::kMaxVramPages; i++)
            if (mgr->field_2798[i] != NULL || mgr->field_2898[i] != NULL || mgr->field_2998[i] != NULL)
                goto done;
        if (mgr->field_2bc0 > 50)
            goto done;
    }
    {
        void *pHeaderPage = sub_0a4fd40(&g_1754c10);
        if (pHeaderPage == NULL) {
            sub_0a52c40(mgr, 0xd);
            CancelLoadOfPackage(mgr, "Could not allocate space for header");
            goto done;
        }
        ConsumeData(mgr, pHeaderPage, g_1754d18, size);
        Unk_Package *pPackage = mgr->field_2680;
        pPackage->field_250[pPackage->field_1f0++] = pHeaderPage;
        pPackage = mgr->field_2680;
        pPackage->field_2a0 -= size;
        if (pPackage->field_2a0 != 0)
            goto done;
        pPackage->field_1f4 = pPackage->field_1f0;
        pPackage->m_status = kPackageStatusLoadingPages;
        for (int64_t i = 0; i < pPackage->field_230; i++) {
            Unk_PakPageEntry *pEntry = LoadingPageEntry(pPackage, (uint32_t)i);
            const uint8_t type = (uint8_t)pEntry->field_08;
            if (type == 1 && !g_1757af4) {
                mgr->field_2680->field_008[i] = NULL;
                pPackage = mgr->field_2680;
                continue;
            }
            Unk_PakPageHdr *pSubPage;
            if (type == 4) {
                pSubPage = (Unk_PakPageHdr *)sub_0a4fd40(&g_1754c10);
            } else {
                pSubPage = type == 1 ? sub_0a519e0(mgr, pEntry->field_04, 0x1000, false)
                                     : sub_0a516f0(mgr, pEntry->field_04, 0x1000, false);
                if (pSubPage != NULL)
                    goto haveSubPage;
                pSubPage = (Unk_PakPageHdr *)(type == 1 ? sub_0a4ff20(&g_1754c10) : sub_0a4fd40(&g_1754c10));
            }
            if (pSubPage == NULL) {
                sub_0a52c40(mgr, 0xd);
                CancelLoadOfPackage(mgr, "Could not allocate page header");
                goto done;
            }
            if ((uint8_t)pEntry->field_08 == 4) {
                int32_t tempPages = mgr->field_2bc0++;
                if (g_1757b10 <= tempPages)
                    g_1757b10 = tempPages + 1;
                if (!mgr->field_2680->field_14e) {
                    mgr->field_2bbc++;
                    mgr->field_2680->field_14e = 1;
                }
            }
            Unk_Package::InitializePageAsFree(pSubPage);
        haveSubPage:
            {
                Unk_PakPageHdr *pNewPage = Unk_Package::AllocateFromSubPage(pSubPage, pEntry->field_04,
                                                                            mgr->field_2680);
                mgr->field_2680->field_008[i] = pNewPage;
                RECON_ASSERT((uint32_t)pEntry->field_04 <= Unk_Package::PageMaxSize(pNewPage),
                             "pageEntry.m_pageSize <= Package::PageMaxSize(newPage)", s_file,
                             "UpdatePackage_Status_LoadingHeader", 0x469);
            }
            pPackage = mgr->field_2680;
        }
    }
done:
    Unk_SpinLockRelease(&g_1757b40.m.m_word);
}

// @func 0x00a52c40
// Prints the memory used by every package on a message channel: one row per
// package (MAIN and DEBUG KiB; the VRAM column is always 0; '*' when not
// Loaded), grouped background / animation-only actor / actor packages, then
// totals in MiB from the loading heap (one page = 1 MiB).
void sub_0a52c40(Unk_PackageMgr *mgr, uint32_t channel)
{
    Unk_MsgOutput *out = sub_0c845c0(channel);
    typedef void (*PrintFn)(Unk_MsgOutput *, const char *, ...);
    PrintFn print = (PrintFn)out->vtbl->slot_20[1];
    Unk_PkgSortedList list;
    sub_0a59430(&list, mgr->m_packages, Unk_PackageMgr::kMaxPackageSlots);
    print(out, "NAME                                        MAIN     DEBUG     VRAM \n");
    print(out, "---------------------------------------- -------- --------- --------\n");
    Unk_PkgMemStats stats = sub_0a589e0(mgr);

    int32_t groupBytes[3] = { 0, 0, 0 };   // background, animation, foreground
    int32_t debugBytes = 0;
    double background = 0.0, animation = 0.0, foreground = 0.0, debugShaders = 0.0;
    if (list.m_total != 0) {
        for (uint32_t i = 0; i < list.m_total; i++) {
            if (i == list.m_numBackground || i == list.m_numBackground + list.m_numAnimation)
                print(out, "\n");
            Unk_Package *pPackage = list.m_packages[i];
            int32_t mainSize = 0;
            int32_t debugSize = 0;
            for (uint32_t p = 0; p < pPackage->m_currentPage; p++) {
                Unk_PakPageHdr *pPage = pPackage->field_008[p];
                if (pPage == NULL)
                    continue;
                int32_t pageSize = (int32_t)Unk_Package::PageMaxSize(pPage);
                if (pPage->field_10 == 1)
                    debugSize += pageSize;
                else
                    mainSize += pageSize;
            }
            mgr->m_config.field_08();
            if (mainSize != 0 || pPackage->m_status != kPackageStatusEmpty) {
                bool isActor = pPackage->field_028 != NULL && pPackage->field_028->field_00 == 2;
                int group = isActor ? 2 : 0;
                const uint16_t *anims = (const uint16_t *)pPackage->field_030;
                if (anims != NULL && anims[0] != 0 && (uint32_t)anims[4] + anims[3] + anims[2] == 0)
                    group = 1;
                groupBytes[group] += mainSize;
                print(out, "%-40s:%5d KB  %5d KB %5d KB %s\n", pPackage->field_040, (mainSize + 0x3ff) / 1024,
                      (debugSize + 0x3ff) / 1024, 0, pPackage->m_status != kPackageStatusLoaded ? "*" : "");
            }
            debugBytes += debugSize;
        }
        background = (float)groupBytes[0] * (1.0f / 1024.0f) * (1.0f / 1024.0f);
        animation = (float)groupBytes[1] * (1.0f / 1024.0f) * (1.0f / 1024.0f);
        foreground = (float)groupBytes[2] * (1.0f / 1024.0f) * (1.0f / 1024.0f);
        debugShaders = (float)debugBytes * (1.0f / 1024.0f) * (1.0f / 1024.0f);
    }
    print(out, "---------------------------------------------\n");
    print(out, "Background       %5.2f MB\n", background);
    print(out, "Animation        %5.2f MB\n", animation);
    print(out, "Foreground       %5.2f MB\n", foreground);
    print(out, "Debug Shaders    %5.2f MB\n", debugShaders);
    print(out, "---------------------------------------------\n");
    // UNRESOLVED: byte +0x32 of the object at g_1524a70+0x10 adds 2 MiB.
    const uint8_t *pObj10 = *(const uint8_t *const *)((const uint8_t *)&g_1524a70 + 0x10);
    float extra = pObj10[0x32] ? 2.0f : 0.0f;
    int32_t totalPages = sub_0a50130(&g_1754c10);
    int32_t usedPages = sub_0a4fed0(&g_1754c10);
    int32_t overflowPages = sub_0a4fef0(&g_1754c10);
    int32_t highWater = (int32_t)sub_0a501c0(&g_1754c10);
    print(out, "Total Exact      %5.2f MB (Excl Debug Shaders) - High Water  %5.2f MB\n",
          (double)((float)(groupBytes[1] + groupBytes[0] + groupBytes[2]) * (1.0f / 1024.0f) * (1.0f / 1024.0f)
                   + extra),
          (double)highWater);
    double actual = ((float)overflowPages + (float)usedPages) - (float)stats.m_vramPages;
    if (overflowPages == 0)
        print(out, "Total Actual     %5.2f MB / %5.2f MB - Additional for VRAM loading  %5.2f MB\n", actual,
              (double)totalPages, (double)stats.m_vramPages);
    else
        print(out,
              "Total Actual     %5.2f MB / %5.2f MB (Overflowed by %5.2f MB) - Additional for VRAM loading  %5.2f MB\n",
              actual, (double)totalPages, (double)overflowPages, (double)stats.m_vramPages);
}

// @func 0x00a53170
// UpdatePackage_Status_LoadingPages [N] (under g_1757b40): copies every page
// that is completely in the ring into its reserved sub-page range (skipping
// file bytes up to the page's offset; DEBUG pages are dropped unless
// g_1757af4), keeping the range's allocation mask and stamping the owner
// index, then relocates it.  After the last page: pointer fixups
// (sub_0a4f680), FreeLoginPages, and either the VRAM part (status
// LoadingVram) or straight to DataIsLoaded with the file closed.
void UpdatePackage_Status_LoadingPages(Unk_PackageMgr *mgr)
{
    Unk_SpinLockAcquire(&g_1757b40.m.m_word);
    Unk_Package *pPackage = mgr->field_2680;
    uint32_t avail = mgr->field_2bac;
    if (avail == 0 && pPackage->field_160 == 0 && pPackage->field_1e8 == 0) {
        CancelLoadOfPackage(mgr, "File is closed but more data is needed - Corrupt pak file? - Clear cache");
        goto done;
    }
    while (LoadingPageEntry(mgr->field_2680, mgr->field_2680->m_currentPage)->field_04 <= (int32_t)avail) {
        Unk_PakPageEntry *pEntry = LoadingPageEntry(mgr->field_2680, mgr->field_2680->m_currentPage);
        RECON_ASSERT(pEntry->field_04 <= g_1754d18, "pageEntry.m_pageSize <= g_loadingHeap.s_PageSize", s_file,
                     "UpdatePackage_Status_LoadingPages", 0x491);
        // Skip the file bytes in front of the page.
        int32_t filePos = (int32_t)(mgr->field_2ba8 - mgr->field_2bac);
        uint32_t skip = (uint32_t)(pEntry->field_00 - filePos);
        avail = mgr->field_2bac;
        if (skip != 0 && filePos <= pEntry->field_00) {
            if ((int32_t)avail < (int32_t)skip)
                skip = avail;
            avail -= skip;
            mgr->field_2bb4 = (mgr->field_2bb4 + skip) % mgr->m_config.m_allocationGlobalPackageMgrRingBufferSize;
            mgr->field_2bac = avail;
        }
        if (avail == 0)
            break;
        const uint32_t pageSize = (uint32_t)pEntry->field_04;
        if ((uint8_t)pEntry->field_08 == 1 && !g_1757af4) {
            sub_0a51c80(mgr, pageSize);
        } else {
            Unk_PakPageHdr *pPageHeader = mgr->field_2680->field_008[mgr->field_2680->field_218];
            const uint64_t mask = pPageHeader->m_maskAlloc.m_bits;
            ConsumeData(mgr, pPageHeader, Unk_Package::PageMaxSize(pPageHeader), pageSize);
            pPageHeader->m_owningPackageIndex = mgr->field_2680->field_038;
            pPageHeader->m_maskAlloc.m_bits = mask;
            RECON_ASSERT(pPageHeader->m_pageSize == pEntry->field_04,
                         "pPageHeader->m_pageSize == pageEntry.m_pageSize", s_file,
                         "UpdatePackage_Status_LoadingPages", 0x4b8);
            RECON_ASSERT(pPageHeader->m_pageSize <= g_1754d18, "pPageHeader->m_pageSize <= LoadingHeap::s_PageSize",
                         s_file, "UpdatePackage_Status_LoadingPages", 0x4b9);
        }
        pPackage = mgr->field_2680;
        RECON_ASSERT(pPackage->field_218 == (int32_t)pPackage->m_currentPage,
                     "m_loadingPackage->m_loadedPageCt == m_loadingPackage->m_currentPage", s_file,
                     "UpdatePackage_Status_LoadingPages", 0x4bf);
        pPackage = mgr->field_2680;
        pPackage->field_218++;
        Unk_PakPageHdr *pLoaded = pPackage->field_008[pPackage->m_currentPage];
        if (pLoaded != NULL) {
            sub_0a4f610(pLoaded);
            pPackage = mgr->field_2680;
            pLoaded->m_owningPackageIndex = pPackage->field_038;
        }
        pPackage->m_currentPage++;
        RECON_ASSERTF((int32_t)pPackage->m_currentPage < pPackage->m_loadingHeapNumPages,
                      "m_loadingPackage->m_currentPage < m_loadingPackage->m_loadingHeapNumPages", s_file,
                      "UpdatePackage_Status_LoadingPages", 0x4cc,
                      "Ran out of room in page header array when loading package %s!",
                      mgr->field_2680->field_0c4);
        pPackage = mgr->field_2680;
        if ((int32_t)pPackage->m_currentPage == pPackage->field_230) {
            sub_0a4f680(LoadingPakHdr(pPackage), (uint8_t *const *)pPackage->field_250, pPackage->field_008);
            FreeLoginPages(mgr);
            pPackage = mgr->field_2680;
            pPackage->field_010 = (int32_t)(mgr->field_2ba8 - mgr->field_2bac);
            if ((pPackage->field_222 & 1) == 0) {
                bool started = sub_0a54110(mgr);   // inlined in the machine code
                pPackage = mgr->field_2680;
                if (!started && pPackage->field_14c) {
                    // VRAM part not wanted: drop the rest of the file.
                    sub_0a51c80(mgr, mgr->field_2bac);
                    mgr->field_2bac = 0;
                    ShutdownFileStreaming(mgr, mgr->field_2680);
                    pPackage = mgr->field_2680;
                    pPackage->field_1f8 = 0;
                }
                pPackage->m_status = kPackageStatusLoadingVram;
            } else {
                pPackage->m_status = kPackageStatusDataIsLoaded;
                sub_0a51c80(mgr, mgr->field_2bac);
                mgr->field_2bac = 0;
                ShutdownFileStreaming(mgr, mgr->field_2680);
            }
            mgr->field_2bb0 = 0;
            break;
        }
        pPackage->field_1f4++;
        avail = mgr->field_2bac;
    }
done:
    Unk_SpinLockRelease(&g_1757b40.m.m_word);
}

// @func 0x00a53730
// FreeLoginPages [N]: frees the header pages (field_250) referenced by the 8
// pointer-fixup lists once the fixups are applied (each page once).
void FreeLoginPages(Unk_PackageMgr *mgr)
{
    Unk_Package *pPackage = mgr->field_2680;
    // The expression text is NULL in the machine code (edi = 0).
    RECON_ASSERTF(pPackage->field_238 == 8, NULL, s_file, "FreeLoginPages", 0xc05, "Loading Package %s has the wrong format!", mgr->field_2680->field_0c4);
    pPackage = mgr->field_2680;
    const int32_t numLists = pPackage->field_238;
    if (numLists <= 0)
        return;
    const Unk_PakFixupList *pLists =
        (const Unk_PakFixupList *)((uint8_t *)pPackage->field_250[0] + pPackage->field_23c);
    int32_t pages[16];
    uint32_t numPages = 0;
    for (int32_t i = 0; i < numLists; i++) {
        int32_t page = pLists[i].m_page;
        uint32_t j;
        for (j = 0; j < numPages; j++)
            if (pages[j] == page)
                break;
        if (j == numPages)
            pages[numPages++] = page;
    }
    for (uint32_t j = 0; j < numPages; j++) {
        sub_0a50020(&g_1754c10, mgr->field_2680->field_250[pages[j]]);
        mgr->field_2680->field_250[pages[j]] = NULL;
    }
}

// @func 0x00a538b0
// ShutdownFileStreaming [N]: stops the reads of the loading package (open op
// cancelled; pending reads cancelled and parked in the cancel slots for
// sub_0a511f0) and closes pPackage's file (close op parked in a close slot).
void ShutdownFileStreaming(Unk_PackageMgr *mgr, Unk_Package *pPackage)
{
    RECON_ASSERT(pPackage, "pPackage", s_file, "ShutdownFileStreaming", 0x6ef);
    Unk_Package *pLoading = mgr->field_2680;
    if (pLoading != NULL) {
        if (pLoading->field_160 != 0) {
            // Quirk kept: the open op is cancelled but not released.
            FileSystem()->sub_0a49580(pLoading->field_160);
            pLoading = mgr->field_2680;
            pLoading->field_160 = 0;
            pLoading->field_1e8 = 0;
        }
        for (int i = 0; i < 32; i++) {
            if (pLoading->field_168[i] != 0) {
                int32_t *pSlot = NULL;
                for (int s = 0; s < 32; s++) {
                    if (mgr->field_2aa4[s] == 0) {
                        pSlot = &mgr->field_2aa4[s];
                        break;
                    }
                }
                bool foundCancelOpSlot = pSlot != NULL;
                if (foundCancelOpSlot) {
                    FileSystem()->sub_0a49580(mgr->field_2680->field_168[i]);
                    pLoading = mgr->field_2680;
                    *pSlot = pLoading->field_168[i];
                    pLoading->field_168[i] = 0;
                } else {
                    RECON_ASSERT_FAIL("foundCancelOpSlot", s_file, "ShutdownFileStreaming", "", 0x70e);
                }
            }
            pLoading = mgr->field_2680;
        }
    }
    if (pPackage->field_1e8 == 0)
        return;
    int32_t *pCloseSlot = NULL;
    for (int s = 0; s < 32; s++) {
        if (mgr->field_2b24[s] == 0) {
            pCloseSlot = &mgr->field_2b24[s];
            break;
        }
    }
    if (pCloseSlot == NULL) {
        RECON_ASSERT_FAIL("false", s_file, "ShutdownFileStreaming", "", 0x722);
        return;
    }
    FileSystem()->CloseAsync(pPackage->field_1e8, pCloseSlot);
    pPackage->field_1e8 = 0;
    pPackage->field_208 = ReadTsc();
}

// ---------------------------------------------------------------------------
// VRAM part and login of the loaded package
// ---------------------------------------------------------------------------

// @func 0x00a54110
// Starts the VRAM part of the loading package: the VRAM table (a count and
// 8-byte entries, at the table location of the pak header; sorted by key with
// sub_0a58750) becomes field_298, the package goes to LoadingVram and the
// table is handed to the texture manager (tail call; its result is returned).
bool sub_0a54110(Unk_PackageMgr *mgr)
{
    Unk_Package *pPackage = mgr->field_2680;
    uint8_t *pTablePage = (uint8_t *)pPackage->field_008[pPackage->field_244.m_page];
    uint8_t *pTable = pTablePage + 0x20 + pPackage->field_244.m_offset;
    pPackage->field_298 = pTable;
    pPackage->m_status = kPackageStatusLoadingVram;
    pPackage->field_1f8 = pPackage->field_240;
    qsort(pTable + 8, *(uint32_t *)pTable, 8, sub_0a58750);
    mgr->field_2a98 = 0;
    return sub_0b04980(mgr->field_2680, pTable);
}

static inline int32_t FreeLoadingHeapPages()
{
    return sub_0a50140(&g_1754c10) + sub_0a50130(&g_1754c10) - sub_0a4fed0(&g_1754c10) - sub_0a4fef0(&g_1754c10);
}

// @func 0x00a54190
// UpdatePackage_Status_LoadingVram [N]: streams the VRAM part through whole
// loading-heap pages handed to the texture manager (sub_0a4fd40 page, data
// copied out of the ring, sub_0b04a90), at most 10 pages per call and only
// while the manager's job counter is idle and one of the 32 slots of
// field_2798 is free (the slots come back through ReleaseLoadedVramPages).
// When all VRAM data is out and the texture manager is idle, the file is
// closed and the package becomes DataIsLoaded (with at least 4 free heap
// pages, or no VRAM page still held).  g_1757b04 records when the texture
// manager started being waited for.
void UpdatePackage_Status_LoadingVram(Unk_PackageMgr *mgr)
{
    RECON_ASSERT(mgr->field_2680->m_status == kPackageStatusLoadingVram,
                 "m_loadingPackage->m_status == Package::kPackageStatusLoadingVram", s_file,
                 "UpdatePackage_Status_LoadingVram", 0x549);
    int budget = 10;
    if (mgr->field_2bac == 0) {
        Unk_Package *pPackage = mgr->field_2680;
        if (pPackage->field_160 == 0 && pPackage->field_1e8 == 0 && pPackage->field_1f8 != 0) {
            CancelLoadOfPackage(mgr,
                                "File is closed but more VRAM data is needed - Corrupt pak file? - Clear cache!");
            return;
        }
    }
    while ((int32_t)mgr->field_2bac > 0 && mgr->field_2680->field_1f8 != 0 && budget > 0
           && mgr->field_2d80->field_20 == 0) {
        bool haveFreeSlot = false;
        for (uint32_t i = 0; i < Unk_PackageMgr::kMaxVramPages; i++) {
            if (mgr->field_2798[i] == NULL) {
                haveFreeSlot = true;
                break;
            }
        }
        if (!haveFreeSlot)
            return;
        if (sub_0a58e70(mgr) != 0 && FreeLoadingHeapPages() == 0)
            return;
        void *pPage = sub_0a4fd40(&g_1754c10);
        if (pPage == NULL) {
            sub_0a52c40(mgr, 0xd);
            CancelLoadOfPackage(mgr, "Could not allocate VRAM page");
            return;
        }
        uint32_t size = mgr->field_2bac;
        if ((int32_t)size >= g_1754d18)
            size = g_1754d18;
        ConsumeData(mgr, pPage, g_1754d18, size);
        sub_0b04a90(pPage, size, mgr->field_2bb0);
        mgr->field_2680->field_1f8 -= size;
        mgr->field_2bb0 += size;
        void **pSlot = NULL;
        for (uint32_t i = 0; i < Unk_PackageMgr::kMaxVramPages; i++) {
            if (mgr->field_2798[i] == NULL) {
                pSlot = &mgr->field_2798[i];
                break;
            }
        }
        if (pSlot == NULL) {
            sub_0a52c40(mgr, 0xd);
            CancelLoadOfPackage(mgr, "Overflowed max number of loading VRAM pages");
            return;
        }
        budget--;
        *pSlot = pPage;
    }

    Unk_JobHandle *pTexCounter = TexMgrCounter();
    if (pTexCounter != NULL && pTexCounter->field_20 != 0 && g_1757b04 == 0.0f)
        g_1757b04 = TscToSeconds(ReadTsc() - g_1b76778) * 1000.0f;
    if (mgr->field_2680->field_1f8 != 0 || mgr->field_2d80->field_20 != 0)
        return;
    pTexCounter = TexMgrCounter();
    if (pTexCounter != NULL && pTexCounter->field_20 != 0)
        return;
    if (sub_0b04830(g_1820740))
        return;
    // INFERRED: an rdtsc here feeds a compiled-out print of the wait time.
    g_1757b04 = 0.0f;
    uint32_t heldPages = sub_0a58e70(mgr);
    if (heldPages != 0 && FreeLoadingHeapPages() < 4)
        return;
    sub_0b04f60();
    ShutdownFileStreaming(mgr, mgr->field_2680);
    mgr->field_2680->m_status = kPackageStatusDataIsLoaded;
}

// @func 0x00a55670
// UpdatePackage_Status_DoingLogin [N]: one DoLogin step for the login package
// inside a level-memory scope of the package (sub_0986f20 / sub_0986fb0).
// Once it is Loaded: checks that every page has an owner, formats the name
// (with ' (local)' when probed and found in dir B; the text is not used,
// a compiled-out print), runs the statistics when g_1757af2, and clears
// m_loginPackage.
void UpdatePackage_Status_DoingLogin(Unk_PackageMgr *mgr)
{
    RECON_ASSERT(mgr->field_2688->m_status == kPackageStatusDoingLogin,
                 "m_loginPackage->m_status == Package::kPackageStatusDoingLogin", s_file,
                 "UpdatePackage_Status_DoingLogin", 0x5eb);
    {
        // INFERRED: Unk_ScopedLevelMemAlloc (allocator-levelmem.cpp), 0x78 bytes.
        alignas(16) uint8_t scope[0x78];
        sub_0986f20(scope, mgr->field_2688, "", 0, "");
        DoLogin(mgr, mgr->field_2688);
        sub_0986fb0(scope);
    }
    Unk_Package *pPackage = mgr->field_2688;
    if (pPackage->m_status != kPackageStatusLoaded)
        return;
    for (uint32_t i = 0; i < pPackage->m_currentPage; i++) {
        Unk_PakPageHdr *pPage = pPackage->field_008[i];
        if (pPage != NULL && pPage->m_owningPackageIndex < 0) {
            RECON_ASSERT_FAIL("m_loginPackage->m_pageHdrs[i]->m_owningPackageIndex >= 0", s_file,
                              "UpdatePackage_Status_DoingLogin", "", 0x5f8);
        }
        pPackage = mgr->field_2688;
    }
    (void)ReadTsc();   // INFERRED: login time of a compiled-out print
    char name[0x40];
    snprintf(name, sizeof(name), GameCfgProbeA() && mgr->field_2688->field_148[0] ? "%s (local)" : "%s",
             mgr->field_2688->field_040);
    if (g_1757af2)
        sub_0a55900(&g_1754d68);
    mgr->field_2688 = NULL;
}

// ===========================================================================
// Upper half (0x00a55800 .. 0x00a59ab0), reconstructed by recon-io2 and merged
// here during Phase 3c integration.  Notes: docs/subsystems/ndlib-io-package-mgr.md.
// ===========================================================================



// Typed views of the package.cpp item callbacks (declared as Unk_PkgItemFn).
// The login callback is called with a third argument, the page header. [V]
typedef void *(*Unk_PkgLoginItemFn)(Unk_Package *pPackage, void *pItem, Unk_PakPageHdr *pPageHdr);
typedef void *(*Unk_PkgLogoutItemFn)(Unk_Package *pPackage, void *pItem, Unk_PakPageHdr *pPageHdr);

// ---------------------------------------------------------------------------
// TU globals (.bss after g_packageMgr)
// ---------------------------------------------------------------------------
Unk_PackageMgr g_1754d68;   // g_packageMgr [N]; constructed by the static initialiser (end of file)
bool     g_1757af0;         // [V] Tick: check that Wanted packages are queued        (debug option) [I]
bool     g_1757af1;         // [V] sub_0a56dd0: print the manager state on channel 2  (debug option) [I]
bool     g_1757af2;         // [V] LogoutPackage: run the statistics sub_0a55900       (debug option) [I]
uint64_t g_1757b08;         // [V] UnloadPackages: swap count of the last call ('lastSwapCount' [N])

// Game interface object (g_1524a70.field_00) bytes used here; same accessor
// style as level-mgr.cpp / game-loading.cpp.
static inline const uint8_t *GameObj() { return (const uint8_t *)g_1524a70.field_00; }
static inline const char    *DataRoot() { return (const char *)GameObj() + 0x1998; }
static inline const char    *PakRoot()  { return (const char *)GameObj() + 0x2e22; }   // [V] prefix of every pak path
static inline bool           UseArchives() { return GameObj()[0x2e3d] != 0; }
// g_1524a70 ints inside its pad_58 (unk/startup.h): pak directory numbers.
static inline int32_t G1524a70Int(uint32_t offset)
{
    return *(const int32_t *)((const uint8_t *)&g_1524a70 + offset);
}


// Seconds since `start` (rdtsc ticks), split into whole and fractional parts
// so that large tick counts keep their precision.  INFERRED helper name.
static inline float SecondsSince(uint64_t start)
{
    uint64_t ticks = __builtin_ia32_rdtsc() - start;
    uint64_t freq = g_153d958;
    uint64_t whole = ticks / freq;
    return (float)whole + (float)(ticks - whole * freq) / (float)freq;
}

static inline bool IsPointerAligned(const void *p, uint32_t align)
{
    return ((uintptr_t)p & ((uint64_t)align - 1)) == 0;
}

static inline uint8_t *AlignUp(const uint8_t *p, uint32_t align)
{
    return (uint8_t *)(((uintptr_t)p + (uint64_t)align - 1) & (0 - (uint64_t)align));
}

// Item table of a package: (U8*)page header of field_228.m_page + m_offset. [V]
static inline Unk_PakItemTable *ItemTable(const Unk_Package *pPackage)
{
    return (Unk_PakItemTable *)((uint8_t *)pPackage->field_008[pPackage->field_228.m_page] +
                                pPackage->field_228.m_offset);
}

// ---------------------------------------------------------------------------
// Login / logout
// ---------------------------------------------------------------------------

// The item list inside an Unk_PakItemTable (its field_20 .. field_28), addressed on its own
// by DoLogin. [V 0xa5586f]
struct Unk_PakItemList
{
    int32_t        m_count;
    int32_t        pad_04;
    Unk_PakItemLoc m_items[1];
};

// @func 0x00a55800
// Logs in the next item of the package (one per call); after the last one the
// login listeners are told and the package becomes Loaded.
void DoLogin(Unk_PackageMgr *mgr, Unk_Package *pPackage)
{
    RECON_ASSERT(pPackage->m_status == kPackageStatusDoingLogin,
                 "pPackage->m_status == Package::kPackageStatusDoingLogin", s_file, "DoLogin", 0x61b);
    Unk_PakItemList *pList = (Unk_PakItemList *)&ItemTable(pPackage)->field_20;
    if (pPackage->field_21c < pList->m_count) {
        const Unk_PakItemLoc &loc = pList->m_items[pPackage->field_21c];
        Unk_PakPageHdr *pPageHdr = pPackage->field_008[loc.m_page];
        if (pPageHdr != NULL) {
            // INFERRED: timing samples of a profiling macro whose output is compiled out.
            (void)__builtin_ia32_rdtsc();
            ((Unk_PkgLoginItemFn)g_1757b28)(pPackage, (uint8_t *)pPageHdr + loc.m_offset, pPageHdr);
            (void)__builtin_ia32_rdtsc();
        }
        pPackage->field_21c++;
    }
    if (pPackage->field_21c == pList->m_count) {
        for (Unk_PackageMgrListener *pNode = mgr->m_listeners.m_next; pNode != &mgr->m_listeners;
             pNode = pNode->m_next)
            pNode->vf_00(pPackage);
        pPackage->m_status = kPackageStatusLoaded;
    }
}

// @func 0x00a55900
// Statistics: page counts of the heaps and the bytes of every package with an
// owner.  INFERRED: the prints that used the values are compiled out; the
// config callback field_08 (result unused) is still called once per package.
uint32_t sub_0a55900(Unk_PackageMgr *mgr)
{
    sub_0a589e0(mgr);
    for (uint64_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        Unk_Package *pPackage = &mgr->m_packages[i];
        if (pPackage == NULL || pPackage->field_028 == NULL)
            continue;
        uint32_t mainBytes = 0;
        for (uint32_t j = 0; j < pPackage->m_currentPage; j++) {
            Unk_PakPageHdr *pPageHdr = pPackage->field_008[j];
            if (pPageHdr == NULL)
                continue;
            uint32_t size = Unk_Package::PageMaxSize(pPageHdr);
            mainBytes += pPageHdr->field_10 == 1 ? 0 : size;
        }
        (void)mainBytes;
        mgr->m_config.field_08();
    }
    sub_0a50130(&g_1754c10);
    sub_0a4fed0(&g_1754c10);
    sub_0a4fef0(&g_1754c10);
    return sub_0a501c0(&g_1754c10);
}

// @func 0x00a55a00
// Logs out every item of the package (status becomes DoingLogout).
void DoLogout(Unk_PackageMgr *mgr, Unk_Package *pPackage)
{
    (void)mgr;
    RECON_ASSERT(pPackage->m_status == kPackageStatusDoingLogin || pPackage->m_status == kPackageStatusLoaded ||
                     pPackage->m_status == kPackageStatusDoingLogout,
                 "pPackage->m_status == Package::kPackageStatusDoingLogin || pPackage->m_status == "
                 "Package::kPackageStatusLoaded || pPackage->m_status == Package::kPackageStatusDoingLogout",
                 s_file, "DoLogout", 0x651);
    // UNRESOLVED: the assert text is cut at 'Pack' in the string list; the
    // third state is kPackageStatusDoingLogout (bit 13 of the test mask 0x2c00).
    pPackage->m_status = kPackageStatusDoingLogout;
    Unk_PakItemTable *pTable = ItemTable(pPackage);
    for (int64_t i = 0; i < pTable->field_20; i++) {
        Unk_PakPageHdr *pPageHdr = pPackage->field_008[pTable->field_28[i].m_page];
        if (pPageHdr != NULL)
            ((Unk_PkgLogoutItemFn)g_1757b30)(pPackage, (uint8_t *)pPageHdr + pTable->field_28[i].m_offset, pPageHdr);
    }
}

// @func 0x00a55ae0
// UpdateFileStreaming [N]: collects the finished reads of the loading package
// (oldest first) into the ring buffer accounting, then issues new reads of
// g_dataRequestSize bytes while the ring has room and fewer than g_1525a5c
// reads are pending.
void UpdateFileStreaming(Unk_PackageMgr *mgr)
{
    Unk_Package *pPackage = mgr->field_2680;
    if (pPackage == NULL || pPackage->field_1e8 == 0 || pPackage->field_160 != 0)
        return;

    int32_t numCompleted = 0;
    while (mgr->field_2680->field_168[0] != 0) {
        int err;
        int64_t count = 0;
        if (!FileSystem()->sub_0a495b0(mgr->field_2680->field_168[0], &err, &count))
            break;
        FileSystem()->ReleaseOp(mgr->field_2680->field_168[0]);
        pPackage = mgr->field_2680;
        pPackage->field_168[0] = 0;
        // Drop the finished op from the front of the pending list.
        pPackage->field_164--;
        for (uint32_t i = 0; i < pPackage->field_164; i++)
            pPackage->field_168[i] = pPackage->field_168[i + 1];
        pPackage->field_168[pPackage->field_164] = 0;

        if ((uint64_t)count != g_1525a58)
            ShutdownFileStreaming(mgr, mgr->field_2680);
        mgr->field_2ba8 += (uint32_t)count;
        mgr->field_2bac += (uint32_t)count;
        RECON_ASSERT((mgr->field_2bac + mgr->field_2bb4) % g_1525a58 == 0 || mgr->field_2680->field_160 != 0 ||
                         mgr->field_2680->field_1e8 == 0,
                     "(m_bufferReadPos + m_dataAvailable) % g_dataRequestSize == 0 || "
                     "m_loadingPackage->m_openfileOp || !m_loadingPackage->m_fileHandle",
                     s_file, "UpdateFileStreaming", 0x6ab);
        numCompleted++;
    }
    // The high-water mark is kept in g_packageMgr, not in `mgr`. [V]
    if (numCompleted > g_1754d68.field_2aa0)
        g_1754d68.field_2aa0 = numCompleted;

    pPackage = mgr->field_2680;
    uint32_t numPending = pPackage->field_164;
    uint64_t numRequests = ((uint64_t)mgr->m_config.m_allocationGlobalPackageMgrRingBufferSize -
                            (uint32_t)(g_1525a58 * numPending + mgr->field_2bac)) / g_1525a58;
    if (numRequests == 0 || pPackage->field_1e8 == 0)
        return;
    for (uint64_t i = 1; numPending < g_1525a5c; i++) {
        FileSystem()->PreadAsync(pPackage->field_1e8, mgr->field_2bc8 + mgr->field_2bb8, mgr->field_2ba4,
                                 g_1525a58, &pPackage->field_168[numPending], 0, false);
        pPackage = mgr->field_2680;
        numPending = ++pPackage->field_164;
        mgr->field_2ba4 += g_1525a58;
        mgr->field_2bb8 = (mgr->field_2bb8 + g_1525a58) % mgr->m_config.m_allocationGlobalPackageMgrRingBufferSize;
        if (pPackage->field_1e8 == 0 || i >= numRequests)
            return;
    }
}

// @func 0x00a55dc0
// Gives the heap pages the texture manager has finished with back to the
// loading heap (they must be in field_2798).  Nothing is done while VRAM work
// is pending (job counter field_2d80).
void ReleaseLoadedVramPages(Unk_PackageMgr *mgr, void *const *pPages, uint32_t count)
{
    if (mgr->field_2d80->field_20 != 0)
        return;
    // Q14: Use one base pointer for all slot lookups in this VRAM page release.
    auto* entries = mgr->field_2798;
    for (; count != 0; count--, pPages++) {
        void **pSlot = NULL;
        for (uint32_t i = 0; i < Unk_PackageMgr::kMaxVramPages; i++) {
            if (entries[i] == *pPages) {
                pSlot = &entries[i];
                break;
            }
        }
        bool pageFound = pSlot != NULL;
        RECON_ASSERT(pageFound, "pageFound", s_file, "ReleaseLoadedVramPages", 0x73f);
        if (pageFound) {
            sub_0a50020(&g_1754c10, *pPages);
            *pSlot = NULL;
        }
    }
}

// @func 0x00a561f0
void sub_0a561f0(void)
{
}

// @func 0x00a56200
// One state step of the loading package (m_loadingPackage).
void sub_0a56200(Unk_PackageMgr *mgr)
{
    Unk_Package *pPackage = mgr->field_2680;
    if (pPackage == NULL)
        return;
    switch (pPackage->m_status) {
    case kPackageStatusWanted:
        sub_0a51ca0(mgr);
        return;
    case kPackageStatusDoesFileExists:
        sub_0a51f70(mgr);
        return;
    case kPackageStatusOpenFile:
        UpdatePackage_Status_OpenFile(mgr);
        break;
    case kPackageStatusLoadingPakHeader:
        UpdateFileStreaming(mgr);
        if (mgr->field_2bac >= sizeof(Unk_PakHdr)) {
            memcpy(&mgr->field_2680->field_220, mgr->field_2bc8, sizeof(Unk_PakHdr));
            pPackage = mgr->field_2680;
            if (pPackage->field_220 != 0xa79) {
                CancelLoadOfPackage(mgr, "Level [%s] is an older version, found 0x%08x instead of 0x%08x!\n",
                                    pPackage->field_040, (int32_t)(int16_t)pPackage->field_220, 0xa79);
            } else if (pPackage->field_230 >= g_1754d1c) {
                CancelLoadOfPackage(mgr, "Level [%s] contains too many pages!\n", pPackage->field_040);
            } else {
                pPackage->m_status = kPackageStatusLoadingHeader;
                pPackage->field_2a0 = pPackage->field_224;
                pPackage->field_14e = 0;
            }
        }
        break;
    case kPackageStatusLoadingHeader:
        UpdateFileStreaming(mgr);
        UpdatePackage_Status_LoadingHeader(mgr);
        break;
    case kPackageStatusLoadingPages:
        UpdateFileStreaming(mgr);
        UpdatePackage_Status_LoadingPages(mgr);
        break;
    case kPackageStatusLoadingVram:
        UpdateFileStreaming(mgr);
        UpdatePackage_Status_LoadingVram(mgr);
        break;
    case kPackageStatusDataIsLoaded:
        pPackage->m_status = kPackageStatusDoingLogin;
        mgr->field_2680->field_210 = __builtin_ia32_rdtsc();
        mgr->field_1098[mgr->field_267c++] = mgr->field_2680;
        mgr->field_2680 = NULL;
        return;
    default:
        return;
    }
    if (g_1525a60)
        UpdateFileStreaming(mgr);
}

// @func 0x00a563d0
// UpdateLoginPackage [N]: one step of the login package (m_loginPackage).
void UpdateLoginPackage(Unk_PackageMgr *mgr)
{
    Unk_Package *pPackage = mgr->field_2688;
    if (pPackage == NULL)
        return;
    switch (pPackage->m_status) {
    case kPackageStatusDoingLogin:
        UpdatePackage_Status_DoingLogin(mgr);
        break;
    // Q14: Handle loaded before replay-stalled packages so each branch clears the slot directly.
    case kPackageStatusLoaded:
        mgr->field_2688 = NULL;
        break;
    case kPackageStatusStalledByReplay:
        pPackage->m_status = kPackageStatusLoaded;
        mgr->field_2688 = NULL;
        break;
    default:
        RECON_ASSERTF(false, "false", s_file, "UpdateLoginPackage", 0x7d0,
                      "Login package did not have a proper status");
        break;
    }
}

// @func 0x00a56480
// Logs out the packages in the logout request slots (except the loading one).
void sub_0a56480(Unk_PackageMgr *mgr)
{
    for (uint64_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        Unk_Package *pPackage = mgr->field_1b88[i];
        if (pPackage != NULL && pPackage != mgr->field_2680) {
            mgr->field_1b88[i] = NULL;
            LogoutPackage(mgr, pPackage);
        }
    }
}

// RemoveFromList: defined in the lower half above.

// @func 0x00a564d0
// Drops one request of the package; at the last one a logged-in package logs
// out and waits 3 frames for UnloadPackages, a loaded one is unloaded and any
// other is reset.  The package leaves the three lists.
void LogoutPackage(Unk_PackageMgr *mgr, Unk_Package *pPackage)
{
    RECON_ASSERT(pPackage != mgr->field_2680, "pPackage != m_loadingPackage", s_file, "LogoutPackage", 0xb61);
    if (--pPackage->field_290 != 0)
        return;
    (void)__builtin_ia32_rdtsc();   // INFERRED: compiled-out timing
    if ((uint32_t)(pPackage->m_status - kPackageStatusDoingLogin) < 2) {
        DoLogout(mgr, pPackage);
        RECON_ASSERT(mgr->field_2bd0 < Unk_PackageMgr::kMaxNumPackagesAwaitingUnload,
                     "m_numPackagesAwaitingUnload < kMaxNumPackagesAwaitingUnload", s_file, "LogoutPackage", 0xb76);
        mgr->field_2bd8[(int32_t)mgr->field_2bd0++] = pPackage;
        pPackage->field_1ec = 3;
        pPackage->m_status = kPackageStatusWaitingForUnload;
    } else if (pPackage->m_status == kPackageStatusDataIsLoaded) {
        pPackage->Unload();
    } else {
        pPackage->sub_0a5b660();
    }
    RemoveFromList(mgr->field_05a8, pPackage);
    RemoveFromList(mgr->field_1098, pPackage);
    RemoveFromList(mgr->field_1b88, pPackage);
    if (g_1757af2)
        sub_0a55900(&g_1754d68);
}

// @func 0x00a568f0
// Counts down the packages awaiting unload (once per swap) and unloads those
// that reach 0 (the last entry moves into the freed slot).
void UnloadPackages(Unk_PackageMgr *mgr)
{
    if (mgr->field_2690)
        return;
    uint64_t currentSwapCount = *mgr->m_config.field_18;
    RECON_ASSERT(g_1757b08 != currentSwapCount, "lastSwapCount != currentSwapCount", s_file, "UnloadPackages",
                 0x7f4);
    g_1757b08 = currentSwapCount;
    for (uint32_t i = 0; i < mgr->field_2bd0;) {
        Unk_Package *pPackage = mgr->field_2bd8[i];
        RECON_ASSERT(pPackage->field_1ec > 0, "pPackage->m_framesUntilUnload > 0", s_file, "UnloadPackages", 0x7fd);
        if (--pPackage->field_1ec == 0) {
            pPackage->Unload();
            int32_t last = (int32_t)mgr->field_2bd0 - 1;
            mgr->field_2bd8[i] = mgr->field_2bd8[last];
            mgr->field_2bd0 = last;
        } else {
            i++;
        }
    }
}

// @func 0x00a56a20
// Pops the head of the load queue (NULL when empty).  The last slot keeps its value.
Unk_Package *sub_0a56a20(Unk_PackageMgr *mgr)
{
    if (mgr->field_2678 <= 0)
        return NULL;
    Unk_Package *pPackage = mgr->field_05a8[0];
    for (uint32_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots - 1; i++)
        mgr->field_05a8[i] = mgr->field_05a8[i + 1];
    mgr->field_2678--;
    return pPackage;
}

// @func 0x00a56b60
// Pops the head of the login queue (NULL when empty).
Unk_Package *sub_0a56b60(Unk_PackageMgr *mgr)
{
    if (mgr->field_267c <= 0)
        return NULL;
    Unk_Package *pPackage = mgr->field_1098[0];
    for (uint32_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots - 1; i++)
        mgr->field_1098[i] = mgr->field_1098[i + 1];
    mgr->field_267c--;
    return pPackage;
}

// @func 0x00a56ca0
// Marks every queued package as prefetched (flag bit 3) once.  The result is
// always true in this build.
bool IsLoadQueuePrefetched(Unk_PackageMgr *mgr)
{
    if (mgr->field_2690 || !UseArchives())
        return true;
    bool allPrefetched = true;
    for (uint32_t i = 0; i < (uint32_t)mgr->field_2678; i++) {
        Unk_Package *pPackage = mgr->field_05a8[i];
        if ((pPackage->field_024 & 8) == 0) {
            char fileName[0x100];
            uint32_t filenameLength = (uint32_t)snprintf(fileName, sizeof(fileName), "%s/%s", DataRoot(),
                                                         pPackage->field_0c4);
            RECON_ASSERT(filenameLength < sizeof(fileName), "filenameLength < sizeof(fileName)", s_file,
                         "IsLoadQueuePrefetched", 0x849);
            // UNRESOLVED: the prefetch request for fileName is not in this build.
            pPackage->field_024 |= 8;
        }
    }
    return allPrefetched;
}

// @func 0x00a56dd0
// Per-frame update with a time budget in seconds (called by Tick).  The DB
// carried the name UpdateLoginPackage for this function; that assert text
// belongs to the inlined 0xa563d0.
void sub_0a56dd0(Unk_PackageMgr *mgr, float seconds)
{
    if (g_1757af1) {
        sub_0c84610(2);
        sub_0c84640("-------------[ Package Manager ]--------------\n");
        sub_0c84610(2);
        sub_0c84640("Loading Package: %s\n", mgr->field_2680 != NULL ? mgr->field_2680->field_040 : "None");
        sub_0c84610(2);
        sub_0c84640("Login Package:   %s\n", mgr->field_2688 != NULL ? mgr->field_2688->field_040 : "None");
        sub_0c84610(2);
        sub_0c84640("Load Queue: %d\n", mgr->field_2678);
        for (int64_t i = 0; i < mgr->field_2678; i++) {
            sub_0c84610(2);
            sub_0c84640("%2d: %s\n", (int32_t)i, mgr->field_05a8[i]->field_040);
        }
    }
    sub_0a5b5c0();
    uint64_t start = __builtin_ia32_rdtsc();

    sub_0a56480(mgr);
    UnloadPackages(mgr);
    sub_0a511f0(mgr);

    // The loading package.
    bool keepGoing;
    do {
        if (mgr->field_2680 != NULL && mgr->field_2bd0 == 0)
            sub_0a56200(mgr);
        if (mgr->field_2680 == NULL && IsLoadQueuePrefetched(mgr))
            mgr->field_2680 = sub_0a56a20(mgr);
        Unk_Package *pPackage = mgr->field_2680;
        keepGoing = pPackage != NULL;
        if ((int32_t)sub_0791770() != 0)   // INFERRED: only the low 32 bits are tested
            keepGoing = false;
        if (keepGoing) {
            switch (pPackage->m_status) {
            case kPackageStatusOpenFile:
                if (sub_0a512b0(mgr) != 0)
                    keepGoing = false;
                break;
            case kPackageStatusLoadingPages: {
                int32_t dataAvailable = (int32_t)mgr->field_2bac;
                if (dataAvailable < GetPakHdrPageEntry((const Unk_PakHdr *)&pPackage->field_220,
                                                       (uint8_t *const *)pPackage->field_250,
                                                       pPackage->m_currentPage)->field_04)
                    keepGoing = false;
                break;
            }
            case kPackageStatusLoadingVram:
                if (pPackage->field_1f8 > 0 && mgr->field_2bac == 0)
                    keepGoing = false;
                break;
            case kPackageStatusDoingLogin:
                goto login;
            default:
                break;
            }
        }
    } while (keepGoing && !(SecondsSince(start) >= seconds));

login:
    // The login package.
    for (;;) {
        UpdateLoginPackage(mgr);
        if (mgr->field_2688 == NULL)
            mgr->field_2688 = sub_0a56b60(mgr);
        Unk_Package *pPackage = mgr->field_2688;
        keepGoing = pPackage != NULL &&
                    ((uint32_t)(pPackage->m_status - kPackageStatusDataIsLoaded) < 3 || (int32_t)mgr->field_2bac > 0);
        if (!keepGoing || SecondsSince(start) >= seconds)
            break;
    }
    sub_0a5b5c0();
}

// @func 0x00a57520
// Tick [N].  With g_1757af0 set, a Wanted package must be the loading package
// or in the load queue (the check stops at the first one that is).
void Tick(Unk_PackageMgr *mgr, float seconds)
{
    sub_0a56dd0(mgr, seconds);
    if (!g_1757af0)
        return;
    for (uint64_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        Unk_Package *pPackage = &mgr->m_packages[i];
        if (pPackage->m_status != kPackageStatusWanted)
            continue;
        if (mgr->field_2680 == pPackage)
            return;
        for (uint32_t j = 0; j < (uint32_t)mgr->field_2678; j++) {
            if (mgr->field_05a8[j] == pPackage)
                return;
        }
        RECON_ASSERTF(false, "false", s_file, "Tick", 0x997,
                      "The package '%s' was found in a package slot as wanted but not in a load list",
                      pPackage->field_040);
    }
}

// @func 0x00a57620
void sub_0a57620(void)
{
}

// @func 0x00a57630
// Average KiB used per whole loading-heap page over the packages that are
// loading pages / VRAM, logging in or loaded.
float sub_0a57630(const Unk_PackageMgr *mgr)
{
    uint32_t usedBytes = 0;
    uint32_t numPages = 0;
    for (uint64_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        const Unk_Package *pPackage = &mgr->m_packages[i];
        int32_t status = pPackage->m_status;
        if (!(status == kPackageStatusLoadingPages || status == kPackageStatusLoadingVram ||
              status == kPackageStatusDoingLogin || status == kPackageStatusLoaded))
            continue;
        for (int64_t j = 0; j < (int32_t)pPackage->m_currentPage; j++) {
            Unk_PakPageHdr *pPageHdr = pPackage->field_008[j];
            if (pPageHdr == NULL || sub_0a500b0(&g_1754c10, pPageHdr) != pPageHdr)
                continue;
            // A whole page: walk its sub-page headers until their masks cover it.
            uint64_t mask = 0;
            do {
                mask |= pPageHdr->m_maskAlloc.m_bits;
                Unk_Package::PageMaxSize(pPageHdr);   // result unused [V]
                usedBytes += pPageHdr->m_pageSize;
                pPageHdr = Unk_Package::sub_0a5ad10(pPageHdr);
            } while (mask != ~(uint64_t)0);
            numPages++;
        }
    }
    return (float)(int32_t)(usedBytes >> 10) / ((float)(uint64_t)numPages * 1024.0f);
}

// @func 0x00a57760
// Package whose name id (field_0c0) or file name id (field_144) is nameId.
Unk_Package *sub_0a57760(Unk_PackageMgr *mgr, uint32_t nameId)
{
    for (uint64_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        if (mgr->m_packages[i].m_status != kPackageStatusEmpty &&
            (mgr->m_packages[i].field_144 == nameId || mgr->m_packages[i].field_0c0 == nameId))
            return &mgr->m_packages[i];
    }
    return NULL;
}

// @func 0x00a577b0
Unk_Package *sub_0a577b0(Unk_PackageMgr *mgr, const char *name)
{
    return sub_0a57760(mgr, StringToStringId(name, false));
}

// @func 0x00a57820
// Shutdown: waits for and releases every outstanding file op and closes the
// open files, then waits for the VRAM job counter.
void sub_0a57820(Unk_PackageMgr *mgr)
{
    if (mgr->m_packages == NULL)
        return;
    for (uint64_t i = 0; i < 32; i++) {
        if (mgr->field_2aa4[i] != 0) {
            FileSystem()->sub_0a49590(mgr->field_2aa4[i]);
            FileSystem()->ReleaseOp(mgr->field_2aa4[i]);
            mgr->field_2aa4[i] = 0;
        }
    }
    for (uint64_t i = 0; i < 32; i++) {
        if (mgr->field_2b24[i] != 0) {
            FileSystem()->sub_0a49590(mgr->field_2b24[i]);
            FileSystem()->ReleaseOp(mgr->field_2b24[i]);
            mgr->field_2b24[i] = 0;
        }
    }
    for (uint64_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        Unk_Package *pPackage = &mgr->m_packages[i];
        if (pPackage->m_status == kPackageStatusEmpty)
            continue;
        // Only the first two of the four exists ops are waited for. [V]
        int32_t *pOps[3] = { &pPackage->field_150[0], &pPackage->field_150[1], &pPackage->field_160 };
        for (int k = 0; k < 3; k++) {
            if (*pOps[k] != 0) {
                FileSystem()->sub_0a49590(*pOps[k]);
                FileSystem()->ReleaseOp(*pOps[k]);
                *pOps[k] = 0;
            }
        }
        for (uint64_t j = 0; j < 32; j++) {
            if (pPackage->field_168[j] != 0) {
                FileSystem()->sub_0a49590(pPackage->field_168[j]);
                FileSystem()->ReleaseOp(pPackage->field_168[j]);
                pPackage->field_168[j] = 0;
            }
        }
        if ((pPackage->m_status & ~1) != kPackageStatusDoingLogin && pPackage->field_1e8 != 0) {
            int32_t op;
            FileSystem()->CloseAsync(pPackage->field_1e8, &op);
            FileSystem()->sub_0a49590(op);
            FileSystem()->ReleaseOp(op);
            pPackage->field_1e8 = 0;
        }
    }
    sub_0c6a740(mgr->field_2d80);
}

// @func 0x00a57a50
// Package of slot `index` if it is Loaded, or (when !loadedOnly) in one of the
// states LoadingHeader .. DoingLogin; otherwise NULL.
Unk_Package *sub_0a57a50(Unk_PackageMgr *mgr, int32_t index, bool loadedOnly)
{
    Unk_Package *pPackage = &mgr->m_packages[index];
    int32_t status = pPackage->m_status;
    switch (status) {
    case kPackageStatusLoadingHeader:
    case kPackageStatusLoadingHeader + 1:
    case kPackageStatusLoadingHeader + 2:
    case kPackageStatusLoadingHeader + 3:
    case kPackageStatusDoingLogin:
        if (!loadedOnly)
            return pPackage;
        break;
    case kPackageStatusLoaded:
        return pPackage;
    default:
        break;
    }
    return NULL;
}

// @func 0x00a57a80
// Takes a free package slot for `name` and sets it up as Wanted.
Unk_Package *PreparePackageForLoading(Unk_PackageMgr *mgr, const char *name, bool isActor, bool isCutscene)
{
    int32_t packageIndex = Unk_PakPageHdr::kInvalidPackageIndex;
    for (int32_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        if (mgr->m_packages[i].m_status == kPackageStatusEmpty) {
            packageIndex = i;
            break;
        }
    }
    RECON_ASSERT(packageIndex != Unk_PakPageHdr::kInvalidPackageIndex,
                 "packageIndex != PakPageHdr::kInvalidPackageIndex", s_file, "PreparePackageForLoading", 0xaf6);
    Unk_Package *pPackage =
        packageIndex != Unk_PakPageHdr::kInvalidPackageIndex ? &mgr->m_packages[packageIndex] : NULL;
    RECON_ASSERTF(pPackage != NULL, "pPackage", s_file, "PreparePackageForLoading", 0xaff, "No free package slots");
    if (pPackage == NULL)
        return NULL;

    RECON_ASSERT(strlen(name) < 0x80, "strlen(name) < Package::kMaxPakFileNameLength", s_file,
                 "PreparePackageForLoading", 0xb04);
    strcpy(pPackage->field_040, name);
    pPackage->field_0c0 = StringToStringId(pPackage->field_040, false);
    pPackage->field_038 = packageIndex;
    sub_0a57d20(mgr, pPackage->field_0c4, sizeof(pPackage->field_0c4), name, isActor, isCutscene);
    pPackage->field_144 = StringToStringId(pPackage->field_0c4, false);
    pPackage->m_status = kPackageStatusWanted;
    pPackage->field_024 = (uint8_t)((pPackage->field_024 & 0xf3) | ((uint8_t)isActor << 2));
    pPackage->field_03c = (uint32_t)mgr->field_0030[packageIndex]++;

    int32_t numOccurrencesFound = 0;
    for (uint64_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        const Unk_Package *pOther = &mgr->m_packages[i];
        if (pOther->field_0c0 == pPackage->field_0c0)
            numOccurrencesFound += (uint32_t)(pOther->m_status - kPackageStatusDoingLogout) > 1;
    }
    RECON_ASSERTF(numOccurrencesFound == 1, "numOccurrencesFound == 1", s_file, "PreparePackageForLoading", 0xb1d,
                  "%s", pPackage->field_0c4);
    return pPackage;
}

// @func 0x00a57d20
// Pak file name of a package (the manager is not used):
//   name with a '/'          -> <root><name>.pak
//   not an actor package     -> <root>pak<N>/<name>.pak
//   "~DATABRANCH/<rest>"     -> <rest>.pak
//   cutscene actor package   -> cutscene<N>/<name>/<name>.pak
//   other actor package      -> <root>actor<N>/<name>.pak
// <root> is the game object's string at +0x2e22, the <N> are ints of g_1524a70.
char *sub_0a57d20(Unk_PackageMgr *mgr, char *buf, size_t size, const char *name, bool isActor, bool isCutscene)
{
    (void)mgr;
    const char *root = PakRoot();
    if (strchr(name, '/') != NULL)
        snprintf(buf, size, "%s%s.pak", root, name);
    else if (!isActor)
        snprintf(buf, size, "%spak%i/%s.pak", root, G1524a70Int(0xb8), name);
    else if (strncmp(name, "~DATABRANCH/", 12) == 0)
        snprintf(buf, size, "%s.pak", name + 12);
    else if (isCutscene)
        snprintf(buf, size, "cutscene%i/%s/%s.pak", G1524a70Int(0xb4), name, name);
    else
        snprintf(buf, size, "%sactor%i/%s.pak", root, G1524a70Int(0xb0), name);
    return buf;
}

// @func 0x00a57e40
// Requests a package: reuses the slot of the same name unless it is logging
// out / waiting for unload, counts the request and queues the package for
// loading when it is neither queued nor loading.
Unk_Package *RequestPackage(Unk_PackageMgr *mgr, const char *name, const Unk_PackageOwner *pOwner)
{
    Unk_Package *pPackage = sub_0a57760(mgr, StringToStringId(name, false));
    if (pPackage == NULL || (uint32_t)(pPackage->m_status - kPackageStatusDoingLogout) <= 1) {
        bool isActor = true;
        bool isCutscene = false;
        if (pOwner != NULL) {
            const Unk_PackageOwner owner = *pOwner;   // read as one dword [V 0xa57eb4]
            isActor = owner.field_00 == 2;
            isCutscene = (owner.field_02 & 0x80) != 0;
        }
        pPackage = PreparePackageForLoading(mgr, name, isActor, isCutscene);
        RECON_ASSERT(pPackage != NULL, "pPackage", s_file, "RequestPackage", 0xb37);
        // The NULL case falls through and is dereferenced (original behaviour).
    }
    pPackage->field_028 = pOwner;
    pPackage->field_290++;

    for (uint32_t i = 0; i < (uint32_t)mgr->field_2678; i++) {
        if (mgr->field_05a8[i] == pPackage)
            goto queued;
    }
    if (pPackage != mgr->field_2680) {
        RECON_ASSERT(mgr->field_2678 < Unk_PackageMgr::kMaxPackageSlots, "m_loadQueueCt < kMaxPackageSlots", s_file,
                     "RequestPackage", 0xb40);
        mgr->field_05a8[mgr->field_2678++] = pPackage;
    }
queued:
    mgr->m_config.field_20(pPackage);
    return pPackage;
}

// @func 0x00a57fd0
// Puts the package into the first free logout request slot.
void sub_0a57fd0(Unk_PackageMgr *mgr, Unk_Package *pPackage)
{
    if (pPackage == NULL)
        return;
    for (uint64_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        if (mgr->field_1b88[i] == NULL) {
            mgr->field_1b88[i] = pPackage;
            return;
        }
    }
}

// @func 0x00a58000
// Logs the package out, unloads it at once and loads it again (blocking).
bool ReloadPackage(Unk_PackageMgr *mgr, Unk_Package *pPackage)
{
    RECON_ASSERT(strlen(pPackage->field_040) < 128, "strlen(pPackage->m_nickName) < 128", s_file, "ReloadPackage",
                 0xb91);
    char nickName[128];
    strcpy(nickName, pPackage->field_040);
    const Unk_PackageOwner *pOwner = pPackage->field_028;
    LogoutPackage(mgr, pPackage);
    pPackage->field_1ec = 1;
    UnloadPackages(mgr);
    Unk_Package *pNew = sub_0a580e0(mgr, nickName, pOwner);
    if (pNew == NULL) {
        sub_0c84610(6);
        sub_0c84a70("Level reload [%s] failed\n", nickName);
    }
    return pNew != NULL;
}

// @func 0x00a580e0
// Blocking load: requests the package if needed, then ticks the manager (and
// the texture manager) until the package is Loaded or gone, or sub_09b32f0()
// says to stop.  Returns the package when it is Loaded, else NULL.
Unk_Package *sub_0a580e0(Unk_PackageMgr *mgr, const char *name, const Unk_PackageOwner *pOwner)
{
    if (sub_0a577b0(mgr, name) == NULL && RequestPackage(mgr, name, pOwner) == NULL)
        return NULL;
    Unk_Package *pPackage = sub_0a577b0(mgr, name);
    if (pPackage == NULL)
        return NULL;
    pPackage->field_024 |= 1;
    int32_t saved = mgr->field_2c58;
    mgr->field_2c58 = 0;
    mgr->field_2690 = true;
    while (pPackage->m_status != kPackageStatusEmpty && pPackage->m_status != kPackageStatusLoaded &&
           !sub_09b32f0()) {
        sub_0b07070(g_1820740, 0);
        Tick(mgr, 1.0f);
        void *pages[32];
        uint32_t numPages = sub_0b048a0(pages, 32);
        ReleaseLoadedVramPages(mgr, pages, numPages);
        sub_0c823f0(1);
    }
    Unk_Package *pResult = pPackage->m_status == kPackageStatusLoaded ? pPackage : NULL;
    mgr->field_2c58 = saved;
    mgr->field_2690 = false;
    return pResult;
}

// @func 0x00a582a0
// Idle: nothing loading, queued, requested for logout or awaiting unload.
bool sub_0a582a0(const Unk_PackageMgr *mgr)
{
    if (mgr->field_2680 == NULL && mgr->field_2678 <= 0) {
        const void *pUnload = mgr->field_1b88[0];   // both fields are always read [V 0xa582b6]
        const int32_t numLogout = (int32_t)mgr->field_2bd0;
        return pUnload == NULL && numLogout <= 0;
    }
    return false;
}

// @func 0x00a582e0
bool sub_0a582e0(const Unk_PackageMgr *mgr)
{
    return mgr->field_2680 != NULL;
}

// @func 0x00a582f0
// Registers streaming system 0 while a package is loading.
void sub_0a582f0(const Unk_PackageMgr *mgr, Unk_StreamingState *pState)
{
    if (mgr->field_2680 != NULL)
        pState->RegisterStreamingSystem(0);
}

// @func 0x00a58310
// Status of the package called `name`; kPackageStatusInvalid (1) when there is none.
int32_t sub_0a58310(Unk_PackageMgr *mgr, const char *name)
{
    Unk_Package *pPackage = sub_0a577b0(mgr, name);
    return pPackage != NULL ? pPackage->m_status : kPackageStatusInvalid;
}

// @func 0x00a58390
Unk_Package *sub_0a58390(const Unk_PackageMgr *mgr)
{
    return mgr->field_2688;
}

// @func 0x00a583a0
Unk_Package *sub_0a583a0(const Unk_PackageMgr *mgr)
{
    return mgr->field_2680;
}

// @func 0x00a583b0
// Package owning the loading-heap page that contains p (NULL when none).
Unk_Package *sub_0a583b0(Unk_PackageMgr *mgr, const void *p)
{
    const Unk_PakPageHdr *pPageHdr = (const Unk_PakPageHdr *)sub_0a500b0(&g_1754c10, p);
    if (pPageHdr == NULL || pPageHdr->m_owningPackageIndex == Unk_PakPageHdr::kInvalidPackageIndex)
        return NULL;
    return &mgr->m_packages[pPageHdr->m_owningPackageIndex];
}

// @func 0x00a583f0
// Item `key` of pPreferred, else of the first package (in slot order) that has it.
void *sub_0a583f0(Unk_PackageMgr *mgr, uint32_t key, const Unk_Package *pPreferred)
{
    if (pPreferred != NULL) {
        void *p = pPreferred->sub_0a5c3a0(key);
        if (p != NULL)
            return p;
    }
    for (uint64_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        const Unk_Package *pPackage = &mgr->m_packages[i];
        if (pPackage->m_status != kPackageStatusEmpty) {
            void *p = pPackage->sub_0a5c3a0(key);
            if (p != NULL)
                return p;
        }
    }
    return NULL;
}

// @func 0x00a58460
// Allocation from a free range of an existing page: the range becomes a new
// sub-page of the package (header, then the aligned data).
void *AllocateSubPage(Unk_PackageMgr *mgr, Unk_Package *pPackage, uint32_t size, uint32_t align)
{
    Unk_PakPageHdr *pFree = sub_0a516f0(mgr, size, align, true);
    if (pFree == NULL)
        return NULL;
    Unk_Package::PageMaxSize(pFree);   // result unused [V]
    uint8_t *pDataStart = Unk_Package::sub_0a5b070(pFree);
    uint8_t *pAlignedDataStart = AlignUp(pDataStart, align);
    Unk_PakPageHdr *pSubPage = Unk_Package::AllocateFromSubPage(
        pFree, size + (uint32_t)(pAlignedDataStart - pDataStart) + 0x24, pPackage);
    pPackage->field_008[(int32_t)pPackage->m_currentPage++] = pSubPage;
    RECON_ASSERT(IsPointerAligned(pAlignedDataStart, align), "IsPointerAligned(pAlignedDataStart, align)", s_file,
                 "AllocateSubPage", 0xd04);
    return pAlignedDataStart;
}

// @func 0x00a58530
// PackageMgr::AllocateLoginData [N] (level-login allocator): only for a
// package that is logging in or loaded and for at most one page.  Tries the
// package's own pages, then (under the package.cpp spin lock) a free range of
// any page, then a new loading-heap page.  file / line / func are not used.
void *sub_0a58530(Unk_PackageMgr *mgr, Unk_Package *pPackage, uint32_t size, uint32_t align, const char *file,
                  int line, const char *func)
{
    (void)file;
    (void)line;
    (void)func;
    RECON_ASSERT(pPackage != NULL, "pPackage", s_file, "AllocateLoginData", 0xd0f);
    if ((uint32_t)g_1754d18 < size || (pPackage->m_status & ~1) != kPackageStatusDoingLogin)
        return NULL;
    void *pResult = pPackage->AllocateLoginData(size, align);
    if (pResult != NULL)
        return pResult;

    Unk_SpinLockAcquire(&g_1757b40.m.m_word);
    pResult = AllocateSubPage(mgr, pPackage, size, align);
    if (pResult == NULL) {
        Unk_PakPageHdr *pPage = (Unk_PakPageHdr *)sub_0a4fd40(&g_1754c10);
        if (pPage != NULL) {
            RECON_ASSERT((int32_t)pPackage->m_currentPage < pPackage->m_loadingHeapNumPages,
                         "pPackage->m_currentPage < pPackage->m_loadingHeapNumPages", s_file, "AllocateLoginData",
                         0xd3d);
            Unk_Package::InitializePageAsFree(pPage);
            uint8_t *pData = Unk_Package::sub_0a5b070(pPage);
            uint8_t *pAlignedData = AlignUp(pData, align);
            Unk_PakPageHdr *pSubPage = Unk_Package::AllocateFromSubPage(
                pPage, size + (uint32_t)(pAlignedData - pData) + 0x24, pPackage);
            pPackage->field_008[(int32_t)pPackage->m_currentPage++] = pSubPage;
            RECON_ASSERT(IsPointerAligned(pAlignedData, align), "IsPointerAligned(pAlignedData, align)", s_file,
                         "AllocateLoginData", 0xd49);
            pResult = pAlignedData;
        } else {
            sub_0c84610(6);
            sub_0c84a70("PackageMgr::AllocateLoginData() - Out of memory trying to allocate out of main memory "
                        "level heap.\n");
            pResult = NULL;
        }
    }
    Unk_SpinLockRelease(&g_1757b40.m.m_word);
    return pResult;
}

// @func 0x00a58750
// qsort-style comparator of two entries by the pointer at +0x28 of the
// object each entry points to (-1 / 0 / 1).  Element type UNRESOLVED.
int sub_0a58750(const void *a, const void *b)
{
    uintptr_t ka = *(const uintptr_t *)(*(const uint8_t *const *)a + 0x28);
    uintptr_t kb = *(const uintptr_t *)(*(const uint8_t *const *)b + 0x28);
    if (ka < kb)
        return -1;
    return ka > kb;
}

// @func 0x00a58770
void sub_0a58770(void)
{
}

// @func 0x00a58780
void sub_0a58780(void)
{
}

// @func 0x00a58790
void sub_0a58790(void)
{
}

// @func 0x00a587a0
// GetLoadedPackagesJson [N]: the loaded packages (sorted as by sub_0a59430)
// as a "loaded-packages" JSON message into a JsonBuilder buffer of 0x5000 bytes.
void GetLoadedPackagesJson(Unk_PackageMgr *mgr, char *out)
{
    sub_0a58920(out, "{\n");
    sub_0a58920(out, "\"msgType\": \"loaded-packages\",\n");
    sub_0a58920(out, "\"levels\": [\n");
    Unk_PkgSortedList list;
    sub_0a59430(&list, mgr->m_packages, Unk_PackageMgr::kMaxPackageSlots);
    bool first = true;
    for (uint64_t i = 0; i < list.m_total; i++) {
        const Unk_Package *pPackage = list.m_packages[i];
        if (pPackage->m_status != kPackageStatusLoaded)
            continue;
        // UNRESOLVED: the animation count is the first U16 of the field_030
        // object (Unk_PackageField30 keeps it inside field_00).
        int32_t numAnims = pPackage->field_030 != NULL ? *(const uint16_t *)pPackage->field_030 : -1;
        sub_0a58920(out, "%s{ \"name\": \"%s\", \"num-anims\": %d }\n", first ? "" : ",", pPackage->field_040,
                    numAnims);
        first = false;
    }
    sub_0a58920(out, "]\n");
    sub_0a58920(out, "}\n");
    RECON_ASSERTF(strlen(out) < 0x5000 - 1, "out.length() < JsonBuilder::kBufferSize - 1", s_file,
                  "GetLoadedPackagesJson", 0xeb4, "JsonBuilder buffer size of %d needs to be bumped", 0x5000);
}

// @func 0x00a58920
// JsonBuilder append (INFERRED: the original is a JsonBuilder member).
char *sub_0a58920(char *out, const char *fmt, ...)
{
    size_t length = strlen(out);
    va_list args;
    va_start(args, fmt);
    vsnprintf(out + length, 0x5000 - length, fmt, args);
    va_end(args);
    return out;
}

// @func 0x00a589e0
// Page counts of the standard and overflow heaps (sub_0a58d70), and the
// sub-page bytes of every package with an owner, split by page type.
Unk_PkgMemStats sub_0a589e0(Unk_PackageMgr *mgr)
{
    Unk_PkgMemStats stats;
    stats.m_packagePages = 0;
    stats.m_vramPages = 0;
    sub_0a50280(&g_1754c10, (Unk_FixedSizeHeapVisitFn)sub_0a58d70, &stats);
    sub_0a50290(&g_1754c10, (Unk_FixedSizeHeapVisitFn)sub_0a58d70, &stats);
    int32_t mainBytes = 0;
    int32_t debugBytes = 0;
    for (uint64_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        Unk_Package *pPackage = &mgr->m_packages[i];
        if (pPackage == NULL || pPackage->field_028 == NULL)
            continue;
        for (uint32_t j = 0; j < pPackage->m_currentPage; j++) {
            Unk_PakPageHdr *pPageHdr = pPackage->field_008[j];
            if (pPageHdr == NULL)
                continue;
            uint32_t size = Unk_Package::PageMaxSize(pPageHdr);
            if (pPageHdr->field_10 == 1)
                debugBytes += size;
            else
                mainBytes += size;
        }
    }
    stats.m_mainBytes = mainBytes;
    stats.m_debugBytes = debugBytes;
    return stats;
}

// @func 0x00a58b10
void sub_0a58b10(void)
{
}

// @func 0x00a58b20
// True when a page-table entry of a package (LoadingPakHeader or later) lies
// in loading-heap page `page`.
bool sub_0a58b20(Unk_PackageMgr *mgr, const void *page)
{
    for (uint64_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        const Unk_Package *pPackage = &mgr->m_packages[i];
        if (pPackage->m_status < kPackageStatusLoadingPakHeader)
            continue;
        const int32_t numFinal = pPackage->field_230;
        const int32_t numCurrent = (int32_t)pPackage->m_currentPage;
        const int32_t numPages = (numFinal > numCurrent) ? numFinal : numCurrent;
        for (uint32_t j = 0; j < (uint32_t)numPages; j++) {
            Unk_PakPageHdr *pPageHdr = pPackage->field_008[j];
            if (pPageHdr != NULL && sub_0a500b0(&g_1754c10, pPageHdr) == page)
                return true;
        }
    }
    return false;
}

// @func 0x00a58bd0
// True when `page` is one of the header pages (field_250) of a package.
bool sub_0a58bd0(Unk_PackageMgr *mgr, const void *page)
{
    for (uint64_t i = 0; i < Unk_PackageMgr::kMaxPackageSlots; i++) {
        const Unk_Package *pPackage = &mgr->m_packages[i];
        if (pPackage->m_status < kPackageStatusLoadingPakHeader)
            continue;
        for (int j = 0; j < 8; j++) {
            if (pPackage->field_250[j] != NULL && sub_0a500b0(&g_1754c10, pPackage->field_250[j]) == page)
                return true;
        }
    }
    return false;
}

// @func 0x00a58d30
// True when `page` is in one of the three VRAM page arrays.  The arrays are
// read from g_packageMgr, not from `mgr` (relro load of 0x1754d68). [V]
bool sub_0a58d30(Unk_PackageMgr *mgr, const void *page)
{
    (void)mgr;
    const Unk_PackageMgr &m = g_1754d68;
    for (uint32_t i = 0; i < Unk_PackageMgr::kMaxVramPages; i++) {
        if (m.field_2798[i] == page || m.field_2898[i] == page || m.field_2998[i] == page)
            return true;
    }
    return false;
}

// @func 0x00a58d70
// Heap visitor of sub_0a589e0: counts the used pages that belong to packages
// and those held for VRAM loading (user data = Unk_PkgMemStats).
void sub_0a58d70(void *pPage, void *pUserData, bool isFree)
{
    if (isFree)
        return;
    Unk_PkgMemStats *pStats = (Unk_PkgMemStats *)pUserData;
    if (sub_0a58b20(&g_1754d68, pPage) || sub_0a58bd0(&g_1754d68, pPage))
        pStats->m_packagePages++;
    else if (sub_0a58d30(&g_1754d68, pPage))
        pStats->m_vramPages++;
}

// @func 0x00a58e70
// Number of VRAM page slots in use (the three arrays).
uint32_t sub_0a58e70(Unk_PackageMgr *mgr)
{
    uint32_t count = 0;
    for (uint32_t i = 0; i < Unk_PackageMgr::kMaxVramPages; i++)
        count += (mgr->field_2798[i] != NULL) + (mgr->field_2898[i] != NULL) + (mgr->field_2998[i] != NULL);
    return count;
}

// @func 0x00a593f0
bool sub_0a593f0(void)
{
    const bool a = GameObj()[0x2e9f] != 0;   // both flags are always read [V 0xa593fa]
    const bool b = g_181a770[0xdd] != 0;
    return a && b;
}

// @func 0x00a59420
// Base listener: no action.
void Unk_PackageMgrListener::vf_00(Unk_Package *pPackage)
{
    (void)pPackage;
}

// @func 0x00a59430
// Packages with an owner in three groups, each sorted by name: other packages,
// actor packages with animations only (field_030: first U16 != 0 and the U16s
// at +4, +6, +8 all 0), the remaining actor packages.
void sub_0a59430(Unk_PkgSortedList *pOut, Unk_Package *pPackages, uint32_t count)
{
    Unk_Package *background[Unk_PackageMgr::kMaxPackageSlots];
    Unk_Package *foreground[Unk_PackageMgr::kMaxPackageSlots];
    Unk_Package *animation[Unk_PackageMgr::kMaxPackageSlots];
    pOut->m_total = 0;
    pOut->m_numBackground = 0;
    pOut->m_numForeground = 0;
    pOut->m_numAnimation = 0;
    for (; count != 0; count--, pPackages++) {
        if (pPackages == NULL || pPackages->field_028 == NULL)
            continue;
        pOut->m_total++;
        if (pPackages->field_028->field_00 != 2) {
            background[pOut->m_numBackground++] = pPackages;
            continue;
        }
        const uint16_t *p30 = (const uint16_t *)pPackages->field_030;   // UNRESOLVED: field_030 layout
        if (p30 != NULL && p30[0] != 0 && p30[2] + p30[3] + p30[4] == 0)
            animation[pOut->m_numAnimation++] = pPackages;
        else
            foreground[pOut->m_numForeground++] = pPackages;
    }
    if (pOut->m_numBackground >= 2) {
        ScopedTempAllocator scope("", 0, "");
        uint32_t bufferSize = pOut->m_numBackground * 8;
        sub_0a596d0(background, pOut->m_numBackground, sub_0a596c0,
                    (int32_t *)::operator new[](bufferSize), bufferSize);
    }
    if (pOut->m_numAnimation >= 2) {
        ScopedTempAllocator scope("", 0, "");
        uint32_t bufferSize = pOut->m_numAnimation * 8;
        sub_0a596d0(animation, pOut->m_numAnimation, sub_0a596c0,
                    (int32_t *)::operator new[](bufferSize), bufferSize);
    }
    if (pOut->m_numForeground >= 2) {
        ScopedTempAllocator scope("", 0, "");
        uint64_t bufferSize = (uint64_t)pOut->m_numForeground * 8;
        sub_0a596d0(foreground, pOut->m_numForeground, sub_0a596c0,
                    (int32_t *)::operator new[](bufferSize), (uint32_t)bufferSize);
    }
    uint32_t n = 0;
    for (uint32_t i = 0; i < pOut->m_numBackground; i++)
        pOut->m_packages[n++] = background[i];
    for (uint32_t i = 0; i < pOut->m_numAnimation; i++)
        pOut->m_packages[n++] = animation[i];
    for (uint32_t i = 0; i < pOut->m_numForeground; i++)
        pOut->m_packages[n++] = foreground[i];
}

// @func 0x00a596c0
int sub_0a596c0(const Unk_Package *a, const Unk_Package *b)
{
    return strcmp(a->field_040, b->field_040);
}

// @func 0x00a596d0
// QuickSort from '.\corelib/util/bigsort.h' (assert 'jstack <= (I32)bufferSize',
// line 0x4f), the instance for Unk_Package* elements; the comparator gets the
// elements.  Same algorithm as the instance 0xc86420 in msg-mem.cpp (Numerical
// Recipes `sort`, 0-based, insertion sort below 7 elements).
void sub_0a596d0(Unk_Package **arr, uint32_t n, Unk_PkgCompareFn cmp, int32_t *istack, uint32_t bufferSize)
{
    int32_t ir = (int32_t)n - 1;
    int32_t jstack = 0; // Q14: declared before l, matching the zeroing order
    int32_t l = 0;
    Unk_Package *t;
    for (;;) {
        if (ir - l < 7) {
            for (int32_t j = l + 1; j <= ir; ++j) {
                Unk_Package *a = arr[j];
                int32_t i;
                for (i = j - 1; i >= 0; --i) {
                    if (cmp(arr[i], a) <= 0)
                        break;
                    arr[i + 1] = arr[i];
                }
                arr[i + 1] = a;
            }
            if (jstack == 0)
                break;
            ir = istack[jstack];
            l = istack[jstack - 1];
            jstack -= 2;
        } else {
            const int32_t k = (l + ir) >> 1;
            t = arr[k]; arr[k] = arr[l + 1]; arr[l + 1] = t;
            if (cmp(arr[l], arr[ir]) > 0) {
                t = arr[l]; arr[l] = arr[ir]; arr[ir] = t;
            }
            if (cmp(arr[l + 1], arr[ir]) > 0) {
                t = arr[l + 1]; arr[l + 1] = arr[ir]; arr[ir] = t;
            }
            if (cmp(arr[l], arr[l + 1]) > 0) {
                t = arr[l]; arr[l] = arr[l + 1]; arr[l + 1] = t;
            }
            int32_t i = l + 1;
            int32_t j = ir;
            Unk_Package *a = arr[l + 1];
            for (;;) {
                do
                    ++i;
                while (i <= j && cmp(arr[i], a) < 0);
                do
                    --j;
                while (j >= i && cmp(arr[j], a) > 0);
                if (j < i)
                    break;
                t = arr[i]; arr[i] = arr[j]; arr[j] = t;
            }
            arr[l + 1] = arr[j];
            arr[j] = a;
            jstack += 2;
            RECON_ASSERT(jstack <= (int32_t)bufferSize, "jstack <= (I32)bufferSize", ".\\corelib/util/bigsort.h",
                         "QuickSort", 0x4f);
            if (ir - i + 1 >= j - l) {
                istack[jstack] = ir;
                istack[jstack - 1] = i;
                ir = j - 1;
            } else {
                istack[jstack] = j - 1;
                istack[jstack - 1] = l;
                l = i;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Static initialiser: g_packageMgr (inlined constructor 0xa50ca0) and the
// "getLoadedPackages" console command (1-byte registrar object g_1757b00).
// ---------------------------------------------------------------------------
struct Unk_CmdRegistrar_a59ab0
{
    Unk_CmdRegistrar_a59ab0(const char *name, Unk_CmdHandler handler)
    {
        sub_09ada40(this, name, handler, NULL, true);
    }
};

// @func 0x00a59ab0 sym=_GLOBAL__sub_I_package_mgr.cpp
// g_1754d68 is defined in the upper-half block above; its construction comes first.
static Unk_CmdRegistrar_a59ab0 g_1757b00("getLoadedPackages", sub_0a50c30);
