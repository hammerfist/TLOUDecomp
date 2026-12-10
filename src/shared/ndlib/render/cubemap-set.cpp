// shared/src/ndlib/render/cubemap-set.cpp (TU 1259, 0xac5d80..0xac8099, 21 functions;
// 9 reconstructed here).  Reconstruction by o55-rnd-3.  Path from the assert strings
// (unique-cpp-path-string).
//
// Cubemap set: up to 0x400 cubemap entries (resource, constant buffer, position), their
// release (sub_0ac6f60) and shutdown check (sub_0ac6830), the per-entry update driver
// (sub_0ac7850) and the registration of every entry in a page table (sub_0ac7de0, with the
// page-table Allocate of corelib/containers/page-table.h inlined).
//
// Not reconstructed in this batch (claims released): sub_0ac6010 (646 bytes), sub_0ac62f0
// (1018), sub_0ac66f0 (305), sub_0ac6890 (764), sub_0ac6b90 (975), sub_0ac6fc0 (299),
// sub_0ac70f0 (1862), sub_0ac78c0 (1145), sub_0ac7ed0 / sub_0ac7f80 (callers of sub_0ac62f0,
// whose signature is open), and sub_0ac7d40 / sub_0ac7d90: they use the ndgi constant
// allocator sub_0b436b0 / sub_0b437d0, declared only in unk/ndlib-fx.h, which cannot be
// included together with unk/render.h (g_179fb98 conflict).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/render.h"
#include "unk/startup.h"          // Unk_AllocContext
#include "unk/corelib-memory.h"   // operator new[](size, context, align)

static const char kFile[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/cubemap-set.cpp";

// @func 0x00ac5d80 sym=_ZL11sub_0ac5d80PcmPKcz
// @func 0x00ac5e40 sym=_ZL11sub_0ac5e40PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ac5d80, sub_0ac5e40)

// @func 0x00ac5f60
void sub_0ac5f60(Unk_0ac5f60Dst* pDst, const Unk_0ac5f60Src* pSrc)
{
    pDst->m_00 = pSrc->m_00;
    pDst->m_b0 = pSrc->m_b0;
    pDst->m_b4 = pSrc->m_b4;
    pDst->m_b8 = 0;
    pDst->m_c0 = pSrc->m_b8;
}

// @func 0x00ac62a0
void sub_0ac62a0(Unk_0ac62a0* p)
{
    sub_0b43570(&p->m_10);
    sub_0b43570(&p->m_18);
    sub_0b43570(&p->m_20);
    sub_0b43570(&p->m_28);
    sub_0b43570(&p->m_30);
    sub_0b43570(&p->m_00);
    sub_0b43570(&p->m_08);
}

// @func 0x00ac6830
void sub_0ac6830(Unk_CubemapSet* pSet)
{
    sub_0b43570(&pSet->m_6010);
    sub_0b43570(&pSet->m_6018);
    RECON_ASSERT(pSet->m_numCubemaps == 0, "m_numCubemaps == 0", kFile, "Shutdown", 0xb4);
}

// @func 0x00ac6f60
void sub_0ac6f60(Unk_CubemapSet* pSet)
{
    for (uint32_t i = 0; i < pSet->m_numCubemaps; i++) {
        if (pSet->m_entries[i].m_res)
            sub_0b04350(pSet->m_entries[i].m_res);
        sub_0b43570(&pSet->m_entries[i].m_cb);
    }
    pSet->m_numCubemaps = 0;
}

// @func 0x00ac7840
void sub_0ac7840(void)
{
}

// @func 0x00ac7850
void sub_0ac7850(Unk_CubemapSet* pSet, void* a, void* b, void* c)
{
    sub_0ac78c0(pSet, a, b, c);
    for (uint32_t i = 0; i < pSet->m_numCubemaps; i++)
        sub_0ac70f0(pSet, a, b, c, &pSet->m_entries[i]);
}

// @func 0x00ac7de0
// Adds one {set, index, a} element per cubemap to the page table.
void sub_0ac7de0(Unk_CubemapSet* pSet, void* a, Unk_CubemapRefTable* pTable)
{
    for (uint32_t i = 0; i < pSet->m_numCubemaps; i++) {
        const uint64_t currPage = pTable->m_count >> 8;
        RECON_ASSERT(currPage < 8, "currPage < kNumPages", ".\\corelib/containers/page-table.h",
                     "Allocate", 0x2d);
        if (!pTable->m_pages[currPage]) {
            Unk_AllocContext ctx;
            ctx.field_00 = pTable->m_allocCtx;
            pTable->m_pages[currPage]     = (Unk_CubemapRef*)operator new[](0x1800, &ctx, 0x10);
            pTable->m_pageCount[currPage] = 0;
        }
        pTable->m_count++;
        Unk_CubemapRef* pRef = &pTable->m_pages[currPage][pTable->m_pageCount[currPage]++];
        pRef->m_set   = pSet;
        pRef->m_index = i;
        pRef->m_10    = a;
    }
}
