// loadingheap.cpp
//
// TU 1181, 29 functions, 0x00a4fa20 .. 0x00a504c3.  Reconstructed by recon-io.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/loadingheap.cpp
//
// What it is: the level loading heap, class 'LoadingHeap' [N] (messages
// "LoadingHeap::Alloc() - ..."), one instance g_1754c10 = g_loadingHeap [N].
// It hands out whole pages of LoadingHeap::s_PageSize (1 MiB) bytes from three
// FixedSizeHeaps (unk/ndlib-io.h Section D.1):
//   * the standard heap: g_1754d1c "standard" pages plus g_1754d20 extra pages;
//     an allocation that leaves more than g_1754d1c pages in use prints
//     "Out of memory in standard level loading heap. Using overflow heap";
//   * the overflow heap (g_1525a40 pages; used only while g_1525a40 > 0) when
//     the standard heap is full;
//   * the debug page heap (g_1754d24 pages, AllocDebug).
// Running out of pages prints the page map (loadingheap-util.cpp sub_0a4ed60)
// and asserts.  All allocations and frees hold the mutex g_1754d30.  The heap
// also tracks peak usage (+0xf4 .. +0x100) and draws a usage bar (sub_0a502c0).
// Only the standard heap is Init'ed here (sub_0a4fc00); the overflow and debug
// heaps are constructed by the static initialiser and never Init'ed in this TU
// (UNRESOLVED: where they get their memory).
//
// Names from strings: LoadingHeap, s_PageSize, g_loadingHeap, Alloc, AllocDebug,
// pMem (assert / message texts).  Other names are placeholders.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"       // Unk_AllocContext, PushAllocator, PopAllocator, sub_0c84610, sub_0c84a70
#include "unk/ndlib-io.h"
#include "../../corelib/system/platform/mutex-ps4.h"   // Lock, Unlock, CreateMutex

#include <string.h>

// @func 0x00a4fa20 sym=_ZL11sub_0a4fa20PcmPKcz
// @func 0x00a4fae0 sym=_ZL11sub_0a4fae0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a4fa20, sub_0a4fae0)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/loadingheap.cpp";

static_assert(sizeof(Unk_LoadingHeap) == 0x108, "LoadingHeap is 0x108 bytes (g_1754c10 .. 0x1754d18)");

// ---------------------------------------------------------------------------
// Globals (.bss 0x1754c10 .. 0x1754d60, g_1525a40 in .data)
// ---------------------------------------------------------------------------

// The mutex is zeroed by the static initialiser (32-byte vector store).
// INFERRED: a constructor of the mutex type; Unk_Mutex has none, so a wrapper.
struct Unk_LoadingHeapMutex
{
    Unk_Mutex m;
    Unk_LoadingHeapMutex() { memset(&m, 0, sizeof(m)); }
};

// @func 0x00a50480 sym=_GLOBAL__sub_I_loadingheap.cpp
// (static initialiser: FixedSizeHeap() on the three heaps of g_1754c10, then
// the mutex g_1754d30 cleared.)
Unk_LoadingHeap g_1754c10;                // g_loadingHeap [N]
int32_t g_1754d18;                        // LoadingHeap::s_PageSize [N]
int32_t g_1754d1c;                        // standard pages
int32_t g_1754d20;                        // extra pages of the standard heap
int32_t g_1754d24;                        // debug pages
Unk_LoadingHeapMutex g_1754d30;           // external linkage: reached through lea + [reg] [V 0xa504ad]
int32_t g_1525a40 = 10;                   // overflow pages (.data, 10 until sub_0a4fc00)

static const int32_t kOneMiB = 0x100000;

// ---------------------------------------------------------------------------
// Init
// ---------------------------------------------------------------------------

// @func 0x00a4fc00
// Init (role [I]; caller data-loading.cpp sub_07a5190).  The sizes are bytes
// (allocator context sizes) and become page counts (signed / 1 MiB).  The
// standard heap gets size0 + size1 pages of s_PageSize, 0x1000-aligned, from
// the allocator context *ctx0.  ctx2 is not read.
void sub_0a4fc00(Unk_LoadingHeap *self, uint32_t size0, uint32_t size1, const Unk_AllocContext *ctx0,
                 uint32_t size2, uint32_t size3, const Unk_AllocContext *ctx2)
{
    (void)ctx2;
    Unk_MutexDesc desc;
    desc.field_00 = 1;
    sub_0c81730(&desc, NULL);
    CreateMutex(&desc, &g_1754d30.m);

    g_1754d18 = 0x100000;
    g_1754d1c = (int32_t)size0 / kOneMiB;
    g_1754d20 = (int32_t)size1 / kOneMiB;
    g_1525a40 = (int32_t)size2 / kOneMiB;
    g_1754d24 = (int32_t)size3 / kOneMiB;

    self->field_f0 = false;
    self->field_f4 = 0;
    self->field_f8 = 0;
    self->field_fc = 0;

    Unk_AllocContext ctx = *ctx0;
    PushAllocator(&ctx, "", 0, "");
    // The call passes three more arguments ("", 0, ""), which FixedSizeHeap::Init
    // does not read (INFERRED: file / line / function defaults).
    self->m_mainHeap.Init((int64_t)g_1754d1c + (int64_t)g_1754d20, (int64_t)g_1754d18, 0x1000);
    PopAllocator();
}

// ---------------------------------------------------------------------------
// Allocation
// ---------------------------------------------------------------------------

// @func 0x00a4fd40
// LoadingHeap::Alloc [N]: one page.
void *sub_0a4fd40(Unk_LoadingHeap *self)
{
    Lock(&g_1754d30.m, 0xffffffff);

    void *pMem = self->m_mainHeap.sub_0c648e0();
    if (pMem != NULL) {
        self->field_f0 = self->m_mainHeap.field_38 > (int64_t)g_1754d1c;
    } else {
        self->field_f0 = true;
        if (g_1525a40 > 0)
            pMem = self->m_overflowHeap.sub_0c648e0();
    }

    if (pMem == NULL) {
        sub_0a4ed60(1);
        sub_0a4efa0();
        RECON_ASSERTF(pMem, "pMem", s_file, "Alloc", 0x72, "LoadingHeap::Alloc() - Out of memory");
    } else if (self->field_f0) {
        sub_0c84610(6);
        sub_0c84a70("LoadingHeap::Alloc() - Out of memory in standard level loading heap. "
                    "Using overflow heap\n");
    }

    // Peaks (sub_0a4fed0 / sub_0a4fef0 inlined).
    int32_t used = (int32_t)self->m_mainHeap.field_38;
    int32_t stdUsed = g_1754d1c;
    int32_t pastStd = used - stdUsed;
    if (pastStd <= 0) {
        stdUsed = used;
        pastStd = 0;
    }
    uint32_t overflowUsed = (g_1525a40 > 0 ? (uint32_t)self->m_overflowHeap.field_38 : 0) + pastStd;
    if (self->field_f4 < (uint32_t)stdUsed)
        self->field_f4 = stdUsed;
    if (self->field_f8 < overflowUsed)
        self->field_f8 = overflowUsed;
    uint32_t total = overflowUsed + stdUsed - sub_0a58e70(&g_1754d68);
    if (self->field_100 < total)
        self->field_100 = total;

    Unlock(&g_1754d30.m);
    return pMem;
}

// @func 0x00a4fed0
// Standard pages in use (at most g_1754d1c).
int32_t sub_0a4fed0(const Unk_LoadingHeap *self)
{
    int32_t used = (int32_t)self->m_mainHeap.field_38;
    return used < g_1754d1c ? used : g_1754d1c;
}

// @func 0x00a4fef0
// Overflow pages in use: standard-heap pages past g_1754d1c plus the overflow heap.
int32_t sub_0a4fef0(const Unk_LoadingHeap *self)
{
    const int32_t diff = (int32_t)self->m_mainHeap.field_38 - g_1754d1c;
    const uint64_t pastStd = diff <= 0 ? 0 : (uint64_t)(uint32_t)diff;   // 64-bit select [V 0xa4ff05 cmovle rcx]
    return (int32_t)((g_1525a40 > 0 ? self->m_overflowHeap.field_38 : 0) + pastStd);
}

// @func 0x00a4ff20
// LoadingHeap::AllocDebug [N]: one page of the debug page heap.
void *sub_0a4ff20(Unk_LoadingHeap *self)
{
    Lock(&g_1754d30.m, 0xffffffff);
    void *pMem = self->m_debugHeap.sub_0c648e0();
    if (pMem == NULL) {
        sub_0a4ed60(1);
        sub_0a4efa0();
        RECON_ASSERTF(false, "false", s_file, "AllocDebug", 0x98,
                      "LoadingHeap::AllocDebug() - Out of memory in debug page heap, package won't load\n");
    }
    int32_t used = (int32_t)self->m_debugHeap.field_38;
    used = used < g_1754d24 ? used : g_1754d24;
    if (used > self->field_fc)
        self->field_fc = used;
    Unlock(&g_1754d30.m);
    return pMem;
}

// @func 0x00a50000
// Debug pages in use (at most g_1754d24).
int32_t sub_0a50000(const Unk_LoadingHeap *self)
{
    int32_t used = (int32_t)self->m_debugHeap.field_38;
    return used < g_1754d24 ? used : g_1754d24;
}

// @func 0x00a50020
// Free a page: the overflow heap when it may hold p, else the debug heap when
// it holds p, else the standard heap.
void sub_0a50020(Unk_LoadingHeap *self, void *p)
{
    Lock(&g_1754d30.m, 0xffffffff);
    // Q14: one Free call per branch; a selected heap pointer compiles to a cmov instead of the
    // image's branches to a shared call.
    if (self->field_f0 && g_1525a40 > 0 && self->m_overflowHeap.sub_0c64cd0(p))
        self->m_overflowHeap.Free(p);
    else if (self->m_debugHeap.sub_0c64cd0(p))
        self->m_debugHeap.Free(p);
    else
        self->m_mainHeap.Free(p);
    Unlock(&g_1754d30.m);
}

// @func 0x00a500b0
// Start of the page containing p (standard, then overflow, then debug heap).
void *sub_0a500b0(Unk_LoadingHeap *self, const void *p)
{
    void *pPage = self->m_mainHeap.GetHeapBlockPointer((void *)p);
    if (pPage != NULL)
        return pPage;
    if (self->field_f0 && g_1525a40 > 0) {
        pPage = self->m_overflowHeap.GetHeapBlockPointer((void *)p);
        if (pPage != NULL)
            return pPage;
    }
    return self->m_debugHeap.GetHeapBlockPointer((void *)p);
}

// @func 0x00a50110
// Index of the standard-heap page holding p (unsigned 64-bit division).
uint64_t sub_0a50110(const Unk_LoadingHeap *self, const void *p)
{
    return ((uintptr_t)p - (uintptr_t)self->m_mainHeap.m_pData) / (uint64_t)(int64_t)g_1754d18;
}

// @func 0x00a50130
// Standard-heap page count minus the extra pages (= g_1754d1c after Init).
int32_t sub_0a50130(const Unk_LoadingHeap *self)
{
    return (int32_t)self->m_mainHeap.m_numElements - g_1754d20;
}

// @func 0x00a50140
// Overflow capacity: extra pages plus the overflow heap's pages.
int32_t sub_0a50140(const Unk_LoadingHeap *self)
{
    return (int32_t)((g_1525a40 > 0 ? self->m_overflowHeap.m_numElements : 0) + g_1754d20);
}

// @func 0x00a50160
// The extra pages, or 0 while an overflow page count is set.
int32_t sub_0a50160(const Unk_LoadingHeap *self)
{
    (void)self;
    if (g_1525a40 != 0)
        return 0;
    return g_1754d20;
}

// @func 0x00a50180
int32_t sub_0a50180(const Unk_LoadingHeap *self)
{
    return (int32_t)self->m_debugHeap.m_numElements;
}

// @func 0x00a50190
uint32_t sub_0a50190(const Unk_LoadingHeap *self)
{
    return self->field_f4;
}

// @func 0x00a501a0
int32_t sub_0a501a0(const Unk_LoadingHeap *self)
{
    return self->field_fc;
}

// @func 0x00a501b0
uint32_t sub_0a501b0(const Unk_LoadingHeap *self)
{
    return self->field_f8;
}

// @func 0x00a501c0
uint32_t sub_0a501c0(const Unk_LoadingHeap *self)
{
    return self->field_100;
}

// @func 0x00a501d0
bool sub_0a501d0(const Unk_LoadingHeap *self)
{
    return (int32_t)self->field_f8 > 0;
}

// @func 0x00a501e0
void sub_0a501e0(Unk_LoadingHeap *self)
{
    self->field_f8 = 0;
}

// @func 0x00a501f0
// p lies in one of the heaps (the overflow heap only when it may be in use).
bool sub_0a501f0(Unk_LoadingHeap *self, const void *p)
{
    if (self->m_mainHeap.sub_0c64cd0((void *)p))
        return true;
    if (self->field_f0 && g_1525a40 > 0 && self->m_overflowHeap.sub_0c64cd0((void *)p))
        return true;
    return self->m_debugHeap.sub_0c64cd0((void *)p);
}

// @func 0x00a50260
// More than numPages free pages in the standard and overflow heaps together
// (the overflow heap is counted whatever g_1525a40 is).
bool sub_0a50260(const Unk_LoadingHeap *self, int32_t numPages)
{
    int32_t numFree = (int32_t)self->m_mainHeap.m_numElements - (int32_t)self->m_mainHeap.field_38 +
                      (int32_t)self->m_overflowHeap.m_numElements -
                      (int32_t)self->m_overflowHeap.field_38;
    return numFree > numPages;
}

// @func 0x00a50280
void sub_0a50280(Unk_LoadingHeap *self, Unk_FixedSizeHeapVisitFn fn, void *pUserData)
{
    self->m_mainHeap.sub_0c64d70(fn, pUserData);
}

// @func 0x00a50290
void sub_0a50290(Unk_LoadingHeap *self, Unk_FixedSizeHeapVisitFn fn, void *pUserData)
{
    if (g_1525a40 > 0)
        self->m_overflowHeap.sub_0c64d70(fn, pUserData);
}

// @func 0x00a502b0
void sub_0a502b0(Unk_LoadingHeap *self, Unk_FixedSizeHeapVisitFn fn, void *pUserData)
{
    self->m_debugHeap.sub_0c64d70(fn, pUserData);
}

// ---------------------------------------------------------------------------
// Usage bar
// ---------------------------------------------------------------------------

// Context of the page visitor sub_0a503d0 (stack object, 0x28 bytes).
struct Unk_LoadingHeapBarCtx
{
    Unk_WindowContext *field_00;   // +0x00 [V] draw target (NULL: count only)
    int32_t  field_08;             // +0x08 [V] page count of the standard heap
    uint32_t field_0c;             // +0x0c [V] page index, advanced per page
    int32_t  field_10;             // +0x10 [V] width of one page (rounded up)
    int32_t  field_14;             // +0x14 [V] left
    int32_t  field_18;             // +0x18 [V] top
    int32_t  field_1c;             // +0x1c [V] right
    int32_t  field_20;             // +0x20 [V] bottom
};

// INFERRED: a colour type with a non-constexpr constructor (the static below
// is initialised under a guard).  The page visitor builds its table with one
// byte store per component (0xa503fe..0xa50428), hence the byte constructor.
struct Unk_LoadingHeapColor
{
    union {
        uint8_t  m_bytes[4];
        uint32_t m_value;
    };
    Unk_LoadingHeapColor(uint32_t v) : m_value(v) {}
    Unk_LoadingHeapColor(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3)
    {
        m_bytes[0] = b0;
        m_bytes[1] = b1;
        m_bytes[2] = b2;
        m_bytes[3] = b3;
    }
};

// @func 0x00a503d0
// Page visitor: one box per allocated page, colours cycling over three entries.
static void sub_0a503d0(void *pPage, void *pUserData, bool isFree)
{
    (void)pPage;
    Unk_LoadingHeapBarCtx *ctx = (Unk_LoadingHeapBarCtx *)pUserData;
    int32_t x = (ctx->field_1c - ctx->field_14) * (int32_t)ctx->field_0c / ctx->field_08;
    if (!isFree) {
        Unk_LoadingHeapColor colors[3] = { Unk_LoadingHeapColor(0xff, 0x00, 0xff, 0xff),
                                           Unk_LoadingHeapColor(0xff, 0x50, 0xff, 0xff),
                                           Unk_LoadingHeapColor(0xff, 0xa0, 0xff, 0xff) };
        if (ctx->field_00 != NULL) {
            x += ctx->field_14;
            sub_0ac50e0(ctx->field_00, colors[ctx->field_0c % 3].m_value, (float)x, (float)ctx->field_18,
                        (float)(ctx->field_10 + x), (float)ctx->field_20);
        }
    }
    ctx->field_0c++;
}

// @func 0x00a502c0
// Draw the standard heap as a bar of page boxes (black frame, then one box per
// allocated page) at a position taken from g_179f820.  Called through a
// pointer (no direct callers).
void sub_0a502c0(Unk_LoadingHeap *self, Unk_WindowContext *ctx)
{
    int32_t width = g_179f820.field_34;
    int32_t left = g_179f820.field_3c;
    int32_t top = g_179f820.field_40;
    static Unk_LoadingHeapColor s_frameColor(0xff000000);   // g_1754d50, guard g_1754d58

    int32_t barWidth = width - 0x28;
    int32_t x0 = left + 0x14;
    int32_t y0 = top + 5;
    int32_t x1 = width + left - 0x14;
    int32_t y1 = top + 0xd;
    if (ctx != NULL)
        sub_0ac50e0(ctx, s_frameColor.m_value, (float)(left + 0x13), (float)(top + 4), (float)(x1 + 1),
                    (float)(top + 0xe));

    Unk_LoadingHeapBarCtx bar;
    bar.field_00 = ctx;
    bar.field_08 = (int32_t)self->m_mainHeap.m_numElements;
    bar.field_0c = 0;
    bar.field_14 = x0;
    bar.field_18 = y0;
    bar.field_1c = x1;
    bar.field_20 = y1;
    bar.field_10 = barWidth / bar.field_08 + (barWidth % bar.field_08 != 0 ? 1 : 0);
    self->m_mainHeap.sub_0c64d70((Unk_FixedSizeHeapVisitFn)sub_0a503d0, &bar);
}
