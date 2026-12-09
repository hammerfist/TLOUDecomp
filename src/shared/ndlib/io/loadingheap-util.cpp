// loadingheap-util.cpp
//
// TU 1179, 5 functions, 0x00a4eb80 .. 0x00a4efa0.  Reconstructed by recon-io.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/loadingheap-util.cpp
//
// What it is: a text dump of the loading heap (loadingheap.cpp) on a message
// channel.  sub_0a4ed60 prints a banner per heap (main / overflow / debug) and
// visits its pages with LoadingHeapPageDisplayFunctor, which prints one line
// per page (type, address, FREE / ALLOCATED ...) and, for pages the package
// manager allocated (not VRAM pages), one line per sub-page with its size,
// usage and owning package.  The dump runs before the loading heap's
// out-of-memory asserts.
//
// Names from strings: LoadingHeapPageDisplayFunctor (assert function text),
// subPage->m_pageSize, LoadingHeap::s_PageSize (assert text).  The page type
// names MAIN..TEMP come from the table at 0x14ec450.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/msg.h"           // sub_0c84c70
#include "unk/ndlib-io.h"

// @func 0x00a4eb80 sym=_ZL11sub_0a4eb80PcmPKcz
// @func 0x00a4ec40 sym=_ZL11sub_0a4ec40PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a4eb80, sub_0a4ec40)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/loadingheap-util.cpp";

// Page type names (.relro 0x14ec450), indexed by Unk_PakPageHdr::field_10.
static const char *const g_14ec450[5] = { "MAIN", "DEBUG", "VRAM", "OTHER", "TEMP" };

// @func 0x00a4ed60
// Print the pages of the three loading heaps on `channel`.
void sub_0a4ed60(uint32_t channel)
{
    void *pUserData = (void *)(uintptr_t)channel;
    Unk_FixedSizeHeapVisitFn fn = (Unk_FixedSizeHeapVisitFn)LoadingHeapPageDisplayFunctor;
    sub_0c84c70(channel, "------------------- Loading Heap - Main Pages -----------------------------------\n");
    sub_0a50280(&g_1754c10, fn, pUserData);
    sub_0c84c70(channel, "------------------- Loading Heap - Overflow Pages -------------------------------\n");
    sub_0a50290(&g_1754c10, fn, pUserData);
    sub_0c84c70(channel, "------------------- Loading Heap - Debug Pages ----------------------------------\n");
    sub_0a502b0(&g_1754c10, fn, pUserData);
}

// @func 0x00a4ede0
// One page: the page line, then (allocated pages of the package manager that
// are neither VRAM pages nor sub_0a58bd0 pages) every sub-page.  Only the first
// sub-page's size is checked.
void LoadingHeapPageDisplayFunctor(void *pPage, void *pUserData, bool isFree)
{
    uint32_t channel = (uint32_t)(uintptr_t)pUserData;
    Unk_PakPageHdr *subPage = (Unk_PakPageHdr *)pPage;

    bool isVram = sub_0a58d30(&g_1754d68, pPage);
    bool b = sub_0a58bd0(&g_1754d68, pPage);
    bool byMgr = true;
    if (!b && !isVram)
        byMgr = sub_0a58b20(&g_1754d68, pPage);

    const char *typeName = subPage->field_10 <= 4 ? g_14ec450[subPage->field_10] : "<unknown>";
    const char *state;
    if (isFree)
        state = "FREE";
    else if (!byMgr)
        state = "ALLOCATED (NOT by PackageMgr)";
    else
        state = isVram ? "ALLOCATED (VRAM)" : "ALLOCATED";
    sub_0c84c70(channel, "Page [%s] at 0x%010llX - %s\n", typeName, pPage, state);

    if (b || isVram || !byMgr || isFree)
        return;

    RECON_ASSERT(subPage->m_pageSize > 0 && subPage->m_pageSize <= g_1754d18,
                 "subPage->m_pageSize > 0 && subPage->m_pageSize <= LoadingHeap::s_PageSize", s_file,
                 "LoadingHeapPageDisplayFunctor", 0x38);
    uint64_t mask = 0;
    do {
        Unk_Package *pPackage = sub_0a57a50(&g_1754d68, subPage->m_owningPackageIndex, false);
        const char *name = pPackage != NULL ? pPackage->field_040 : "FREE";
        uint32_t maxSize = Unk_Package::PageMaxSize(subPage);
        sub_0c84c70(channel,
                    "   - SubPage at 0x%010llX - Total Size: %7d Page Size: %7d Difference: %7d Usage: %5.1f - %s\n",
                    subPage, maxSize, subPage->m_pageSize, maxSize - subPage->m_pageSize,
                    (double)((float)subPage->m_pageSize * 100.0f / (float)maxSize), name);
        mask |= subPage->m_maskAlloc.m_bits;
        subPage = Unk_Package::sub_0a5ad10(subPage);
    } while (mask != ~(uint64_t)0);
}

// @func 0x00a4efa0
// Empty (INFERRED: a debug hook compiled out of this build).
void sub_0a4efa0(void)
{
}
