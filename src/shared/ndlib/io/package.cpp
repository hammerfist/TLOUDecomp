// package.cpp
//
// TU 1187, 23 functions, 0x00a5ab30 .. 0x00a5c6d5.  Reconstructed by recon-io.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/package.cpp
//
// What it is: the per-package side of the package system, class 'Package'
// [N] (Unk_Package, unk/ndlib-io.h Section D.5), plus the sub-page bookkeeping
// of loaded pages (PakPageHdr [N], Section D.3):
//   * sub-page geometry: a header's range is the first run of set bits of its
//     64-bit m_maskAlloc, one bit per 16 KiB sub-page; PageMaxSize [N] is that
//     run in bytes and sub_0a5ad10 steps to the next header.  The run length is
//     computed with the classic mod-37 bit-position table (g_11647d0) on the
//     two 32-bit halves, inlined everywhere.
//   * PageMask [N] rebuilds a header's mask from its offset in the page and its
//     m_pageSize rounded up to 16 KiB; AllocateFromSubPage [N] takes a free
//     range for a package and leaves the rest as a new free header;
//     InitializePageAsFree [N] turns a whole loading-heap page into one free
//     range; GetSubPages [N] lists the headers of a page.
//   * AllocateLoginData [N] (called by package-mgr.cpp sub_0a58530 for the
//     level-login allocator) serves small allocations from the package's pages
//     under a spin lock: (1) the tail of a sub-page it owns, searching from the
//     one used last, (2) growing one of its sub-pages into the free range
//     behind it, (3) a free range of a page it owns, which becomes a new
//     sub-page of the package (data after the 0x24-byte header).
//   * Unload [N] calls the unload callback, frees the package's sub-pages
//     (FreePage, package-util.cpp) and whole pages and resets the record.
//   * item lookup by type id over the pages' item refs, a hash lookup, the
//     status names (GetStatusString [N]).
//
// Names from strings: Package, PageMaxSize, PageMask, GetSubPages,
// InitializePageAsFree, AllocateFromSubPage, AllocateLoginData, Unload,
// GetStatusString (assert function texts); PakPageHdr, kInvalidPackageIndex,
// m_owningPackageIndex, m_maskAlloc, GetMaxBitCount, AreAllBitsSet,
// kSubpageSizeMask, m_status, kPackageStatus*, m_currentPage,
// m_loadingHeapNumPages, IsPointerAligned, g_packageMgr, GetContainingPage
// (assert expression texts, the status name table at 0x14ec500).
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"       // Unk_AllocContext, sub_0c812c0
#include "unk/memory.h"        // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/ndlib-io.h"

#include <string.h>

// @func 0x00a5ab30 sym=_ZL11sub_0a5ab30PcmPKcz
// @func 0x00a5abf0 sym=_ZL11sub_0a5abf0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a5ab30, sub_0a5abf0)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/package.cpp";

static_assert(sizeof(Unk_Package) == 0x2a8, "Package records are 0x2a8 bytes (memset in reset)");

static const uint32_t kSubpageSize = 0x4000;
static const uint32_t kSubpageSizeMask = kSubpageSize - 1;   // [N]

// ---------------------------------------------------------------------------
// Globals (.bss 0x1757b20 .. 0x1757b70)
// ---------------------------------------------------------------------------
// (extern in unk/ndlib-io.h Section D.5: package-mgr.cpp uses them too.)
Unk_PkgItemFn g_1757b20;   // called by Unload with (package, field_298)
Unk_PkgItemFn g_1757b28;
Unk_PkgItemFn g_1757b30;

// Spin lock of AllocateLoginData (struct Unk_PackageLock in unk/ndlib-io.h).
// @func 0x00a5c6c0 sym=_GLOBAL__sub_I_package.cpp
// (static initialiser: xchg [g_1757b40], 0 and g_1757b40+0x10 = 0.)
Unk_PackageLock g_1757b40;

// Mod-37 bit-position table (.rodata 0x11647d0): index of the lowest set bit
// of x is g_11647d0[(x & -x) % 37], 32 for x == 0.
static const uint32_t g_11647d0[37] = {
    32, 0, 1, 26, 2, 23, 27, 0, 3, 16, 24, 30, 28, 11, 0, 13, 4, 7, 17,
    0, 25, 22, 31, 15, 29, 10, 12, 6, 0, 21, 14, 9, 5, 20, 8, 19, 18 };

static inline uint32_t LowestBitIndex32(uint32_t x)
{
    return g_11647d0[(x & (0u - x)) % 37];
}

// Index of the lowest clear bit: ~x & (x + 1) already is that one bit.  [V 0xa5ad4b]
static inline uint32_t LowestClearBitIndex32(uint32_t x)
{
    return g_11647d0[(~x & (x + 1)) % 37];
}

// Length of the first run of set bits of mask (64-bit), from its two halves.
// INFERRED helper (inlined in every copy); the shift by 32 of the original
// (x86 masks the count) is spelled out.
static inline uint32_t FirstRunLength(uint64_t mask)
{
    uint32_t lo = (uint32_t)mask;
    uint32_t hi = (uint32_t)(mask >> 32);
    uint32_t start = LowestBitIndex32(lo);
    uint32_t shifted = lo >> (start & 31);
    uint32_t run = LowestClearBitIndex32(shifted);
    if (start + run == 32 && ((hi & 1) != 0 || run == 0)) {
        uint32_t hiShifted = hi >> (LowestBitIndex32(hi) & 31);
        run += LowestClearBitIndex32(hiShifted);
    }
    return run;
}

// INFERRED: the original helper behind 'IsPointerAligned'.
static inline bool IsPointerAligned(const void *p, uint32_t align)
{
    return ((uintptr_t)p & ((uint64_t)align - 1)) == 0;
}

static inline uint8_t *AlignUp(const uint8_t *p, uint32_t align)
{
    return (uint8_t *)(((uintptr_t)p + (uint64_t)align - 1) & (0 - (uint64_t)align));
}

// ---------------------------------------------------------------------------
// Sub-page geometry
// ---------------------------------------------------------------------------

// @func 0x00a5ad10
// Header following subPage in its page (subPage + PageMaxSize(subPage)).
Unk_PakPageHdr *Unk_Package::sub_0a5ad10(Unk_PakPageHdr *subPage)
{
    return (Unk_PakPageHdr *)((uint8_t *)subPage + (FirstRunLength(subPage->m_maskAlloc.m_bits) << 14));
}

// @func 0x00a5adf0
// Package::PageMaxSize [N]: bytes of the sub-page range of subPage.
uint32_t Unk_Package::PageMaxSize(const Unk_PakPageHdr *subPage)
{
    return FirstRunLength(subPage->m_maskAlloc.m_bits) << 14;
}

// @func 0x00a5aed0
// Headers of a page into pSubPages (at most 64); returns their count.  When the
// masks do not cover the page the assert fires and the walk starts again
// (shape INFERRED from the retry jump after the trap).
int32_t Unk_Package::GetSubPages(Unk_PakPageHdr *page, Unk_PakPageHdr **pSubPages)
{
    Unk_PakPageMask mask;
    int32_t numSubPages;
    do {
        mask.m_bits = 0;
        numSubPages = 0;
        Unk_PakPageHdr *subPage = page;
        while (numSubPages < 64 && !mask.AreAllBitsSet()) {
            pSubPages[numSubPages] = subPage;
            mask.m_bits |= subPage->m_maskAlloc.m_bits;
            subPage = sub_0a5ad10(subPage);
            numSubPages++;
        }
        RECON_ASSERT(mask.AreAllBitsSet(), "mask.AreAllBitsSet()", s_file, "GetSubPages", 0x39);
    } while (!mask.AreAllBitsSet());
    return numSubPages;
}

// @func 0x00a5b070
// Data of a sub-page (after its 0x24-byte header).
uint8_t *Unk_Package::sub_0a5b070(Unk_PakPageHdr *subPage)
{
    return (uint8_t *)subPage + sizeof(Unk_PakPageHdr);
}

// @func 0x00a5b080
// A whole loading-heap page as one free range.
void Unk_Package::InitializePageAsFree(Unk_PakPageHdr *page)
{
    RECON_ASSERT(sub_0a519c0(page) == page, "g_packageMgr.GetContainingPage(page) == page", s_file,
                 "InitializePageAsFree", 0x48);
    page->m_owningPackageIndex = Unk_PakPageHdr::kInvalidPackageIndex;
    page->m_pageSize = g_1754d18;
    page->m_maskAlloc.m_bits = ~(uint64_t)0;
}

// @func 0x00a5b0f0
// Give `size` bytes of the free range subPage to pPackage; what is left of the
// range becomes a new free header behind it.
Unk_PakPageHdr *Unk_Package::AllocateFromSubPage(Unk_PakPageHdr *subPage, uint32_t size, Unk_Package *pPackage)
{
    RECON_ASSERT(subPage, "subPage", s_file, "AllocateFromSubPage", 0x54);
    RECON_ASSERT(subPage->m_owningPackageIndex == Unk_PakPageHdr::kInvalidPackageIndex,
                 "subPage->m_owningPackageIndex == PakPageHdr::kInvalidPackageIndex", s_file,
                 "AllocateFromSubPage", 0x55);
    uint64_t oldMask = subPage->m_maskAlloc.m_bits;
    subPage->m_owningPackageIndex = pPackage->field_038;
    subPage->m_pageSize = size;
    subPage->field_10 = 0;
    PageMask(subPage);
    uint64_t newMask = subPage->m_maskAlloc.m_bits;
    if (newMask != oldMask) {
        Unk_PakPageHdr *rest = sub_0a5ad10(subPage);
        rest->m_owningPackageIndex = Unk_PakPageHdr::kInvalidPackageIndex;
        rest->m_maskAlloc.m_bits = oldMask ^ newMask;
        rest->m_pageSize = PageMaxSize(rest);
    }
    return subPage;
}

// INFERRED: a non-constexpr helper; the shift below is a guarded static local.
static inline uint32_t Log2U32(uint32_t x)
{
    uint32_t n = 0;
    while (x >>= 1)
        n++;
    return n;
}

// @func 0x00a5b370
// Rebuild m_maskAlloc of pageHdr from its offset in the page and m_pageSize.
void Unk_Package::PageMask(Unk_PakPageHdr *pageHdr)
{
    uint8_t *page = (uint8_t *)sub_0a500b0(&g_1754c10, pageHdr);
    uint64_t offset = (uint8_t *)pageHdr - page;
    static const uint32_t s_subpageShift = Log2U32(kSubpageSize);   // g_1757b60 (14), guard g_1757b68
    RECON_ASSERT((offset & kSubpageSizeMask) == 0, "(offset & kSubpageSizeMask) == 0", s_file, "PageMask", 0x1af);

    pageHdr->m_maskAlloc.m_bits = 0;
    uint32_t asize = (pageHdr->m_pageSize + kSubpageSizeMask) & ~kSubpageSizeMask;
    uint64_t end = (uint32_t)((uint32_t)offset + asize);
    for (uint64_t addr = (uint32_t)offset; addr < end; addr += kSubpageSize) {
        uint64_t bitIndex = addr >> s_subpageShift;
        RECON_ASSERT(bitIndex < pageHdr->m_maskAlloc.GetMaxBitCount(),
                     "bitIndex < pageHdr->m_maskAlloc.GetMaxBitCount()", s_file, "PageMask", 0x1b7);
        (&pageHdr->m_maskAlloc.m_bits)[bitIndex >> 6] |= (uint64_t)1 << (bitIndex & 63);
    }
    RECON_ASSERT(PageMaxSize(pageHdr) == asize, "PageMaxSize(pageHdr) == asize", s_file, "PageMask", 0x1bb);
}

// ---------------------------------------------------------------------------
// Package record
// ---------------------------------------------------------------------------

// @func 0x00a5b5c0
// Empty (called once by data-loading.cpp sub_07a5190).
void sub_0a5b5c0(void)
{
}

// @func 0x00a5b5d0
// Store the three package callbacks (data-loading.cpp passes sub_07a5610,
// PackageLoginResItem, sub_07a5b90).
void sub_0a5b5d0(Unk_PkgItemFn fn0, Unk_PkgItemFn fn1, Unk_PkgItemFn fn2)
{
    g_1757b20 = fn0;
    g_1757b28 = fn1;
    g_1757b30 = fn2;
}

// @func 0x00a5b5f0
void Unk_Package::sub_0a5b5f0()
{
    field_008 = NULL;
    m_loadingHeapNumPages = 0;
    field_024 &= ~0x10;
    field_14e = 0;
}

// @func 0x00a5b610
// Page table of numPages entries (allocator context 0x38, 16-byte aligned;
// the byte count saturates like new[]).
void Unk_Package::sub_0a5b610(int32_t numPages, Unk_PackageField30 *p30)
{
    m_loadingHeapNumPages = numPages;
    Unk_AllocContext ctx;
    ctx.field_00 = 0x38;
    uint64_t bytes;
    if (__builtin_mul_overflow((uint64_t)(int64_t)numPages, (uint64_t)8, &bytes))
        bytes = ~(uint64_t)0;
    field_008 = (Unk_PakPageHdr **)sub_0c812c0(bytes, &ctx, 0x10);
    field_030 = p30;
}

// @func 0x00a5b660
// Reset the record, keeping (and clearing) the page table and field_030.
void Unk_Package::sub_0a5b660()
{
    // Q14: the count is read first in the source; the image still loads it last (register choice only).
    int32_t numPages = m_loadingHeapNumPages;
    Unk_PakPageHdr **pages = field_008;
    Unk_PackageField30 *p30 = field_030;
    memset(this, 0, sizeof(*this));
    m_loadingHeapNumPages = numPages;
    field_008 = pages;
    field_030 = p30;
    if (numPages != 0)
        memset(pages, 0, (int64_t)numPages * sizeof(Unk_PakPageHdr *));
    if (field_030 != NULL) {
        field_030->field_08 = 0;
        field_030->field_00 = 0;
    }
    field_14e = 0;
    m_status = kPackageStatusEmpty;
    field_024 &= ~0x10;
}

// @func 0x00a5b6e0
void Unk_Package::Unload()
{
    RECON_ASSERT(m_status == kPackageStatusWaitingForUnload || m_status == kPackageStatusDataIsLoaded,
                 "m_status == kPackageStatusWaitingForUnload || m_status == kPackageStatusDataIsLoaded", s_file,
                 "Unload", 0x12a);
    g_1757b20(this, field_298);

    int32_t numPages = (int32_t)m_currentPage;
    if (field_230 >= numPages)
        numPages = field_230;
    for (uint64_t i = 0; i < (uint32_t)numPages; i++) {
        Unk_PakPageHdr *subPage = field_008[i];
        if (subPage != NULL) {
            field_008[i] = NULL;
            FreePage(subPage);
        }
    }
    for (int32_t i = 0; i < 8; i++) {
        if (field_250[i] != NULL)
            sub_0a50020(&g_1754c10, field_250[i]);
        field_250[i] = NULL;
    }
    field_1e8 = 0;
    sub_0a5b660();
}

// @func 0x00a5b920
// See the file comment.  Returns NULL when nothing fits.
void *Unk_Package::AllocateLoginData(uint32_t numBytes, uint32_t align)
{
    RECON_ASSERT(numBytes > 0, "numBytes > 0", s_file, "AllocateLoginData", 0x1c2);
    Unk_SpinLockAcquire(&g_1757b40.m.m_word);
    void *pResult = NULL;

    // 1. The tail of a sub-page of this package, starting with the one used last.
    for (uint32_t i = 0; i < m_currentPage; i++) {
        uint32_t pageindex = (field_004 + i) % m_currentPage;
        RECON_ASSERT(pageindex < (uint32_t)m_loadingHeapNumPages, "pageindex < m_loadingHeapNumPages", s_file,
                     "AllocateLoginData", 0x1cc);
        Unk_PakPageHdr *subPage = field_008[pageindex];
        if (subPage == NULL || subPage->field_10 == 4)
            continue;
        uint32_t maxSize = PageMaxSize(subPage);
        uint8_t *pEnd = (uint8_t *)subPage + subPage->m_pageSize;
        uint8_t *pAlignedDataStart = AlignUp(pEnd, align);
        uint32_t needed = (uint32_t)(pAlignedDataStart - pEnd) + numBytes;
        if (needed <= maxSize - subPage->m_pageSize) {
            subPage->m_pageSize += needed;
            field_004 = pageindex;
            RECON_ASSERT(IsPointerAligned(pAlignedDataStart, align), "IsPointerAligned(pAlignedDataStart, align)",
                         s_file, "AllocateLoginData", 0x1df);
            pResult = pAlignedDataStart;
            goto done;
        }
    }

    // 2. Grow a sub-page of this package into the free range behind it.  The
    //    fit is checked with the alignment of the free range's start (as compiled).
    for (uint32_t i = 0; i < m_currentPage; i++) {
        Unk_PakPageHdr *subPage = field_008[i];
        if (subPage == NULL || subPage->field_10 == 4)
            continue;
        uint64_t mask = subPage->m_maskAlloc.m_bits;
        if ((((mask & (0 - mask)) - 1) | mask) == ~(uint64_t)0)
            continue;   // the range ends at the top of the page
        Unk_PakPageHdr *next = sub_0a5ad10(subPage);
        if (next->m_owningPackageIndex != Unk_PakPageHdr::kInvalidPackageIndex)
            continue;
        uint32_t nextMax = PageMaxSize(next);
        uint32_t needed = (uint32_t)(uintptr_t)AlignUp((uint8_t *)next, align) - (uint32_t)(uintptr_t)next + numBytes;
        if (needed > nextMax)
            continue;
        uint8_t *pData = AlignUp((uint8_t *)subPage + subPage->m_pageSize, align);
        subPage->m_pageSize = (uint32_t)(uintptr_t)pData + numBytes - (uint32_t)(uintptr_t)subPage;
        PageMask(subPage);
        uint64_t rest = ~subPage->m_maskAlloc.m_bits & next->m_maskAlloc.m_bits;
        if (rest != 0) {
            Unk_PakPageHdr *pRest = sub_0a5ad10(subPage);
            pRest->m_owningPackageIndex = Unk_PakPageHdr::kInvalidPackageIndex;
            pRest->m_maskAlloc.m_bits = rest;
            pRest->m_pageSize = PageMaxSize(pRest);
        }
        RECON_ASSERT(IsPointerAligned(pData, align), "IsPointerAligned(pData, align)", s_file, "AllocateLoginData",
                     0x223);
        pResult = pData;
        goto done;
    }

    // 3. A free range in a page of this package becomes a new sub-page.
    for (uint32_t i = 0; i < m_currentPage; i++) {
        uint32_t pageindex = (field_004 + i) % m_currentPage;
        RECON_ASSERT(pageindex < (uint32_t)m_loadingHeapNumPages, "pageindex < m_loadingHeapNumPages", s_file,
                     "AllocateLoginData", 0x231);
        Unk_PakPageHdr *pageHdr = field_008[pageindex];
        if (pageHdr == NULL || pageHdr->field_10 == 4)
            continue;
        Unk_PakPageHdr *subPages[64];
        int32_t numSubPages = GetSubPages((Unk_PakPageHdr *)sub_0a519c0(pageHdr), subPages);
        for (int64_t j = 0; j < numSubPages; j++) {
            Unk_PakPageHdr *subPage = subPages[j];
            if (subPage->m_owningPackageIndex != Unk_PakPageHdr::kInvalidPackageIndex)
                continue;
            uint32_t maxSize = PageMaxSize(subPage);
            uint8_t *pDataStart = (uint8_t *)subPage + sizeof(Unk_PakPageHdr);
            uint8_t *pAlignedDataStart = AlignUp(pDataStart, align);
            uint32_t needed = (uint32_t)(pAlignedDataStart - pDataStart) + numBytes;
            if (needed > maxSize - (uint32_t)sizeof(Unk_PakPageHdr))
                continue;
            RECON_ASSERTF((int32_t)m_currentPage < m_loadingHeapNumPages, "m_currentPage < m_loadingHeapNumPages",
                          s_file, "AllocateLoginData", 0x249,
                          "Attempting to create a sub-page when we are out of page header slots!");
            field_008[m_currentPage++] =
                AllocateFromSubPage(subPage, needed + (uint32_t)sizeof(Unk_PakPageHdr), this);
            RECON_ASSERT(IsPointerAligned(pAlignedDataStart, align), "IsPointerAligned(pAlignedDataStart, align)",
                         s_file, "AllocateLoginData", 0x24e);
            pResult = pAlignedDataStart;
            goto done;
        }
    }

done:
    Unk_SpinLockRelease(&g_1757b40.m.m_word);
    return pResult;
}

// ---------------------------------------------------------------------------
// Items
// ---------------------------------------------------------------------------

// @func 0x00a5c3a0
// Value for `key` in the package's hash table (field_018), or NULL.
void *Unk_Package::sub_0a5c3a0(uint32_t key) const
{
    const Unk_PkgHashTable *pTable = field_018;
    if (pTable == NULL)
        return NULL;
    int64_t numBuckets = pTable->field_2c;
    Unk_PkgHashEntry *pBegin = pTable->field_30;
    Unk_PkgHashEntry *pEnd = pBegin + numBuckets;
    Unk_PkgHashEntry *p = pBegin;
    if (numBuckets != 0) {
        for (p = pBegin + (int32_t)(key % (uint32_t)numBuckets); p != pEnd; p++) {
            if (p->m_key == 0)
                return NULL;
            if (p->m_key == key)
                goto found;
        }
        for (p = pBegin; p != pEnd; p++) {
            if (p->m_key == 0)
                return NULL;
            if (p->m_key == key)
                goto found;
        }
        return NULL;
    }
found:
    return p == pEnd ? NULL : p->m_value;
}

// @func 0x00a5c430
// Item of the item table with type `typeId`: the first one, or the one after
// pPrev.
Unk_ResItem *Unk_Package::sub_0a5c430(uint32_t typeId, const Unk_ResItem *pPrev) const
{
    const Unk_PakItemTable *pTable =
        (const Unk_PakItemTable *)((uint8_t *)field_008[field_228.m_page] + field_228.m_offset);
    int64_t numItems = pTable->field_20;
    if (numItems <= 0)
        return NULL;
    if (pPrev == NULL) {
        for (int64_t i = 0; i < numItems; i++) {
            uint8_t *pPage = (uint8_t *)field_008[pTable->field_28[i].m_page];
            if (pPage == NULL)
                continue;
            Unk_ResItem *pItem = (Unk_ResItem *)(pPage + pTable->field_28[i].m_offset);
            if (pItem->field_1c == typeId)
                return pItem;
        }
        return NULL;
    }
    // Q14: Carry the previous-item comparison as a full-width flag across iterations.
    int foundPrev = 0;
    for (int64_t i = 0; i < numItems; i++) {
        uint8_t *pPage = (uint8_t *)field_008[pTable->field_28[i].m_page];
        if (pPage == NULL)
            continue;
        Unk_ResItem *pItem = (Unk_ResItem *)(pPage + pTable->field_28[i].m_offset);
        if (pItem->field_1c != typeId)
            continue;
        if (foundPrev)
            return pItem;
        foundPrev = pItem == pPrev;
    }
    return NULL;
}

// @func 0x00a5c4f0
// First item of type typeId over the page item refs, only for a loaded package.
Unk_ResItem *Unk_Package::sub_0a5c4f0(uint32_t typeId) const
{
    if (m_status != kPackageStatusLoaded)
        return NULL;
    for (int64_t i = 0; i < field_230; i++) {
        Unk_PakPageHdr *pageHdr = field_008[i];
        if (pageHdr == NULL)
            continue;
        for (int64_t j = 0; j < pageHdr->field_12; j++) {
            Unk_ResItem *pItem = (Unk_ResItem *)((uint8_t *)pageHdr + pageHdr->field_14[j].m_offset);
            if (pItem->field_1c != 0 && pItem->field_1c == typeId)
                return pItem;
        }
    }
    return NULL;
}

// @func 0x00a5c560
// sub_0a5c4f0 without the status check.
Unk_ResItem *Unk_Package::sub_0a5c560(uint32_t typeId) const
{
    for (int64_t i = 0; i < field_230; i++) {
        Unk_PakPageHdr *pageHdr = field_008[i];
        if (pageHdr == NULL)
            continue;
        for (int64_t j = 0; j < pageHdr->field_12; j++) {
            Unk_ResItem *pItem = (Unk_ResItem *)((uint8_t *)pageHdr + pageHdr->field_14[j].m_offset);
            if (pItem->field_1c != 0 && pItem->field_1c == typeId)
                return pItem;
        }
    }
    return NULL;
}

// @func 0x00a5c5d0
// Give the package's TEMP pages (type 4) back to the loading heap and update
// the package manager's TEMP counters.
void Unk_Package::sub_0a5c5d0()
{
    uint32_t i = 0; // Q14: declared before freed, matching the zeroing order
    bool freed = false;
    for (; i < m_currentPage; i++) {
        Unk_PakPageHdr *pageHdr = field_008[i];
        if (pageHdr == NULL || pageHdr->field_10 != 4)
            continue;
        sub_0a50020(&g_1754c10, pageHdr);
        g_1754d68.field_2bc0--;
        freed = true;
        field_008[i] = NULL;
    }
    if (freed)
        g_1754d68.field_2bbc--;
}

// Status names (.relro 0x14ec500), indexed by Unk_PackageStatus.
static const char *const g_14ec500[kPackageStatusCount] = {
    "kPackageStatusEmpty", "kPackageStatusInvalid", "kPackageStatusWanted",
    "kPackageStatusDoesFileExists", "kPackageStatusOpenFile", "kPackageStatusLoadingPakHeader",
    "kPackageStatusLoadingHeader", "kPackageStatusLoadingPages", "kPackageStatusLoadingVram",
    "kPackageStatusDataIsLoaded", "kPackageStatusDoingLogin", "kPackageStatusLoaded",
    "kPackageStatusStalledByReplay", "kPackageStatusDoingLogout", "kPackageStatusWaitingForUnload" };

// @func 0x00a5c660
const char *Unk_Package::GetStatusString(int32_t status)
{
    RECON_ASSERT(status < kPackageStatusCount, "status < kPackageStatusCount", s_file, "GetStatusString", 0x2d8);
    return g_14ec500[(uint32_t)status];
}
