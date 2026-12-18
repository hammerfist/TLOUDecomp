// package-util.cpp
//
// TU 1180, 9 functions, 0x00a4efb0 .. 0x00a4fa13.  Reconstructed by recon-io.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/package-util.cpp
//
// What it is: helpers around the pak file format and the sub-page headers of
// loaded pages (layouts in unk/ndlib-io.h Section D.3):
//   * FreePage releases one sub-page: when every sub-page of its loading-heap
//     page is then free the whole page goes back to the loading heap, otherwise
//     adjacent free sub-pages are merged and the page is checked (ValidatePage).
//   * ValidatePage checks that the sub-page headers of a page tile it: each
//     header lies inside the page, m_pageSize fits its range, the masks do not
//     overlap and the masks seen so far always form a contiguous low run.
//   * sub_0a4f710 accepts a pak file held in one memory block (header magic
//     0xa79, at least 0x2c bytes, at most 100 pages), splits it into
//     s_PageSize pages, relocates every page's item refs and items
//     (sub_0a4f610: pointers += page header, string ids of the two strings)
//     and applies the 8 pointer-fixup lists (sub_0a4f680: *(src + offset) +=
//     page header of dst, or 0xdeb060 when dst has no page header).
//   * sub_0a4f970 does that and returns the item pointers of the pak's item table.
//
// Names from strings: GetPakHdrPageEntry, FreePage, ValidatePage (assert
// function texts); pPakHdr, m_pageCt, subPage, m_pageSize, andMask,
// AreAllBitsClear, block, IsPow2U64, pageStartAddr, pageEndAddr, addr,
// Package::PageMaxSize (assert expression texts).
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/ndlib-util.h"    // StringToStringId
#include "unk/ndlib-io.h"

// @func 0x00a4efb0 sym=_ZL11sub_0a4efb0PcmPKcz
// @func 0x00a4f070 sym=_ZL11sub_0a4f070PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a4efb0, sub_0a4f070)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/package-util.cpp";

static_assert(sizeof(Unk_PakPageHdr) == 0x24, "PakPageHdr is 0x24 bytes (sub_0a5b070)");

// INFERRED: the original helper behind 'IsPow2U64' (0 is not a power of two:
// the asserted value block+1 wraps to 0 when block is all ones and fails).
static inline bool IsPow2U64(uint64_t x)
{
    return x != 0 && (x & (x - 1)) == 0;
}

// @func 0x00a4f190
// Page entry `index` of a pak header (the entries are 12 bytes at field_14
// from the first page).
Unk_PakPageEntry *GetPakHdrPageEntry(const Unk_PakHdr *pPakHdr, uint8_t *const *pages, uint32_t index)
{
    RECON_ASSERT(index < (uint32_t)pPakHdr->m_pageCt, "index < pPakHdr->m_pageCt", s_file,
                 "GetPakHdrPageEntry", 0x15);
    return (Unk_PakPageEntry *)(pages[0] + pPakHdr->field_14) + index;
}

// @func 0x00a4f200
// Release one sub-page (see the file comment).  The owner index is written
// twice, as in the original.
void FreePage(Unk_PakPageHdr *subPage)
{
    Unk_PakPageHdr *page = (Unk_PakPageHdr *)sub_0a500b0(&g_1754c10, subPage);

    // Every sub-page of the page free: give the page back.
    subPage->m_owningPackageIndex = Unk_PakPageHdr::kInvalidPackageIndex;
    bool allFree = true;
    uint64_t mask = 0;
    Unk_PakPageHdr *sp = page;
    do {
        if (sp->m_owningPackageIndex != Unk_PakPageHdr::kInvalidPackageIndex) {
            allFree = false;
            break;
        }
        mask |= sp->m_maskAlloc.m_bits;
        sp = Unk_Package::sub_0a5ad10(sp);
    } while (mask != ~(uint64_t)0);
    if (allFree) {
        sub_0a50020(&g_1754c10, page);
        return;
    }

    // Otherwise the sub-page spans its whole range and free neighbours merge.
    subPage->m_owningPackageIndex = Unk_PakPageHdr::kInvalidPackageIndex;
    subPage->m_pageSize = Unk_Package::PageMaxSize(subPage);
    uint64_t done = 0;
    sp = page;
    for (;;) {
        if ((sp->m_maskAlloc.m_bits | done) == ~(uint64_t)0) {
            Unk_PakPageMask andMask = { sp->m_maskAlloc.m_bits & done };
            RECON_ASSERT(andMask.AreAllBitsClear(), "andMask.AreAllBitsClear()", s_file, "FreePage", 0x64);
            break;
        }
        Unk_PakPageHdr *next = Unk_Package::sub_0a5ad10(sp);
        bool merged = false;
        if (sp->m_owningPackageIndex == Unk_PakPageHdr::kInvalidPackageIndex &&
            next->m_owningPackageIndex == Unk_PakPageHdr::kInvalidPackageIndex) {
            sp->m_pageSize += next->m_pageSize;
            sp->m_maskAlloc.m_bits |= next->m_maskAlloc.m_bits;
            RECON_ASSERT(sp->m_pageSize == (int32_t)Unk_Package::PageMaxSize(sp),
                         "subPage->m_pageSize == (I32)Package::PageMaxSize(subPage)", s_file, "FreePage",
                         0x7a);
            Unk_PakPageMask andMask = { next->m_maskAlloc.m_bits & done };
            RECON_ASSERT(andMask.AreAllBitsClear(), "andMask.AreAllBitsClear()", s_file, "FreePage", 0x80);
            merged = true;
        }
        done |= sp->m_maskAlloc.m_bits;
        if (done == ~(uint64_t)0)
            break;
        if (!merged)
            sp = next;
    }
    ValidatePage(page);
}

// @func 0x00a4f3c0
// Consistency checks of the sub-page headers of one page (see the file
// comment).  Only asserts; the page end is a literal 1 MiB.
void ValidatePage(Unk_PakPageHdr *page)
{
    RECON_ASSERT(page->m_pageSize > 0 && page->m_pageSize <= g_1754d18,
                 "subPage->m_pageSize > 0 && subPage->m_pageSize <= LoadingHeap::s_PageSize", s_file,
                 "ValidatePage", 0x9e);

    Unk_PakPageHdr *subPages[64];
    int32_t numSubPages = 0;
    uint64_t mask = 0;
    Unk_PakPageHdr *sp = page;
    do {
        subPages[numSubPages++] = sp;
        mask |= sp->m_maskAlloc.m_bits;
        sp = Unk_Package::sub_0a5ad10(sp);
    } while (mask != ~(uint64_t)0);

    const int64_t pageStartAddr = (int64_t)page;
    const int64_t pageEndAddr = (int64_t)page + 0x100000;
    uint64_t block = 0;
    for (int32_t i = 0; i < numSubPages; i++) {
        Unk_PakPageHdr *subPage = subPages[i];
        RECON_ASSERT((block == 0) || IsPow2U64(block + 1), "(block == 0) || IsPow2U64(block+1)", s_file,
                     "ValidatePage", 0xb1);
        RECON_ASSERT((uint32_t)subPage->m_pageSize <= Unk_Package::PageMaxSize(subPage),
                     "subPage->m_pageSize <= Package::PageMaxSize(subPage)", s_file, "ValidatePage", 0xb2);
        RECON_ASSERT(subPage->m_pageSize > 0 && subPage->m_pageSize <= g_1754d18,
                     "subPage->m_pageSize > 0 && subPage->m_pageSize <= LoadingHeap::s_PageSize", s_file,
                     "ValidatePage", 0xb3);
        const int64_t addr = (int64_t)subPage;
        RECON_ASSERT(addr >= pageStartAddr && (addr + subPage->m_pageSize) <= pageEndAddr,
                     "addr >= pageStartAddr && (addr + subPage->m_pageSize) <= pageEndAddr", s_file,
                     "ValidatePage", 0xb6);
        Unk_PakPageMask andMask = { subPage->m_maskAlloc.m_bits & block };
        RECON_ASSERT(andMask.AreAllBitsClear(), "andMask.AreAllBitsClear()", s_file, "ValidatePage", 0xbb);
        block |= subPage->m_maskAlloc.m_bits;
    }
}

// @func 0x00a4f610
// Relocate the item refs of one page header and the two strings of each item,
// then store the items' string ids.  (Also inlined in sub_0a4f710.)
void sub_0a4f610(Unk_PakPageHdr *pageHdr)
{
    for (int64_t i = 0; i < pageHdr->field_12; i++) {
        Unk_PakItemRef *pRef = &pageHdr->field_14[i];
        int32_t offset = pRef->m_offset;
        pRef->field_00 += (uint64_t)pageHdr;
        Unk_ResItem *pItem = (Unk_ResItem *)((uint8_t *)pageHdr + offset);
        // Q14: Relocate both strings as byte pointers and retain the name for its ID lookup.
        const char *name = (const char *)pageHdr + pItem->field_00;
        pItem->field_00 = (uint64_t)name;
        pItem->field_08 = (uint64_t)((const char *)pageHdr + pItem->field_08);
        pItem->field_18 = StringToStringId(name, false);
        pItem->field_1c = StringToStringId((const char *)pItem->field_08, false);
    }
}

// @func 0x00a4f680
// Apply the pointer-fixup lists of a pak (exactly 8 lists, else false).
bool sub_0a4f680(const Unk_PakHdr *pPakHdr, uint8_t *const *pages, Unk_PakPageHdr *const *pageHdrs)
{
    if (pPakHdr->field_18 != 8)
        return false;
    const Unk_PakFixupList *pLists = (const Unk_PakFixupList *)(pages[0] + pPakHdr->field_1c);
    for (int64_t i = 0; i < 8; i++) {
        int32_t count = pLists[i].m_count;
        if (count <= 0)
            continue;
        const Unk_PakFixup *pFixup = (const Unk_PakFixup *)(pages[pLists[i].m_page] + pLists[i].m_offset);
        do {
            uint8_t *pSrc = (uint8_t *)pageHdrs[pFixup->m_srcPage];
            if (pSrc != NULL) {
                uint8_t *pDst = (uint8_t *)pageHdrs[pFixup->m_dstPage];
                uint64_t *pPtr = (uint64_t *)(pSrc + pFixup->m_offset);
                *pPtr = pDst != NULL ? (uint64_t)pDst + *pPtr : 0xdeb060;   // INFERRED: "bad pointer" marker
            }
            pFixup++;
        } while (--count != 0);
    }
    return true;
}

// @func 0x00a4f710
// Validate and relocate a pak file held in one block of `size` bytes.
bool sub_0a4f710(Unk_PakHdr *pPakHdr, uint64_t size)
{
    if (size < 0x2c || pPakHdr->field_00 != 0xa79 || (uint64_t)(int64_t)pPakHdr->m_pageCt > 100)
        return false;

    int32_t numPages = pPakHdr->m_pageCt;
    // INFERRED: both arrays are allocated for numPages + 2 entries
    // (alloca of numPages * 8 + 0x10 bytes each).
    uint8_t *pages[numPages + 2];
    Unk_PakPageHdr *pageHdrs[numPages + 2];

    if (numPages > 0) {
        uint8_t *p = (uint8_t *)pPakHdr;
        int32_t remaining = pPakHdr->field_04;
        for (int64_t i = 0; i < numPages; i++) {
            pages[i] = p;
            int32_t pageBytes = g_1754d18 <= remaining ? g_1754d18 : remaining;
            remaining -= pageBytes;
            p += (uint32_t)pageBytes;
        }
        for (int64_t i = 0; i < pPakHdr->m_pageCt; i++) {
            Unk_PakPageEntry *pEntry = GetPakHdrPageEntry(pPakHdr, pages, (uint32_t)i);
            Unk_PakPageHdr *pageHdr = (Unk_PakPageHdr *)((uint8_t *)pPakHdr + pEntry->field_00);
            pageHdrs[(int32_t)i] = pageHdr;
            sub_0a4f610(pageHdr);
        }
    }
    sub_0a4f680(pPakHdr, pages, pageHdrs);
    return true;
}

// @func 0x00a4f970
// sub_0a4f710, then the item pointers of the pak's item table into pItems
// (at most maxItems; more items return false with *pNumItems = maxItems).
// Caller: RequestNextChunk (anim-streaming.cpp).
bool sub_0a4f970(Unk_PakHdr *pPakHdr, uint64_t size, Unk_ResItem **pItems, int64_t maxItems,
                 int64_t *pNumItems)
{
    if (!sub_0a4f710(pPakHdr, size))
        return false;
    const Unk_PakPageEntry *pEntries = (const Unk_PakPageEntry *)((uint8_t *)pPakHdr + pPakHdr->field_14);
    const Unk_PakItemTable *pTable =
        (const Unk_PakItemTable *)((uint8_t *)pPakHdr + pEntries[pPakHdr->field_08].field_00 +
                                   pPakHdr->field_0c);
    int32_t i;
    for (i = 0; i < pTable->field_20; i++) {
        if (i == maxItems) {
            *pNumItems = maxItems;
            return false;
        }
        const Unk_PakItemLoc &loc = pTable->field_28[i];
        pItems[i] = (Unk_ResItem *)((uint8_t *)pPakHdr + pEntries[loc.m_page].field_00 + loc.m_offset);
    }
    *pNumItems = i;
    return true;
}
