// Reconstruction of TU 1347 (0xba0a40..0xba0f5b, 9 functions): the shader-set table
// g_1a7b858 and the glyph batch's indexed draw.
// Reconstruction by render-1.
//
// Path UNRESOLVED.  The TU has no path string (only the two per-TU helper copies).  It sits
// after TU 1346 (ndlib/render/texture/tga-reader.cpp); db/curated/tu_modules.csv gives
// ndlib/render (neighbour interpolation).  The file name stays tu_1347.cpp
// (src/unsorted/AGENTS.md).
//
// g_1a7b858 (0xe8 bytes [V clears up to +0xe8]) holds an "initialised" byte and seven sets of
// three pointers at +0x40 (stride 0x18), each filled by sub_0ba6300 (TU 1353) with a shader
// library entry (sub_0bb9620) and two pointers from g_1a7c208.  sub_0ba0eb0 clears the
// first pointer of sets 3, 4 and 5 when languages 8, 9 and 13 of the language manager
// g_1a89630 are not available [V +0x240 / +0x280 / +0x380 = m_languages[i].m_available].
// INFERRED: font shader sets per script.  render.h declares g_1a7b858 as uint8_t[] (the
// callers in render-mgr.cpp pass it that way), so the object is built in that storage.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"
#include "unk/text.h"          // g_1a89630

inline void* operator new(size_t, void* p) noexcept { return p; }

// @func 0x00ba0a40 sym=_ZL11sub_0ba0a40PcmPKcz
// @func 0x00ba0b00 sym=_ZL11sub_0ba0b00PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ba0a40, sub_0ba0b00)

// One set [V 0xba6300]: the shader library entry and two pointers of g_1a7c208.
struct Unk_T1347Set
{
    Unk_T1347Set() : m_08(NULL), m_10(NULL) {}

    void* m_00;     // +0x00 not cleared by the constructor [V 0xba0c20]
    void* m_08;
    void* m_10;
};

// The object at g_1a7b858 [V]; only this TU lays it out.
struct Unk_1a7b858
{
    Unk_1a7b858();

    uint8_t      m_00;          // +0x00 set to 1 by sub_0ba0c60
    uint8_t      pad_01[0x3f];
    Unk_T1347Set m_sets[7];     // +0x40
};
static_assert(sizeof(Unk_1a7b858) == 0xe8, "Unk_1a7b858 size");

// @func 0x00ba0c20 sym=_ZN11Unk_1a7b858C2Ev
// Constructor [V]: clears +0x08 and +0x10 of each set (seven 16-byte stores); no caller (the
// static initialiser inlines it).
Unk_1a7b858::Unk_1a7b858()
{
}

uint8_t g_1a7b858[0xe8] __attribute__((aligned(16)));

// @func 0x00ba0f20 sym=_GLOBAL__sub_I_tu_1347.cpp
// Static initialiser (init_array entry 0x1555528): constructs g_1a7b858.  INFERRED: the
// original defines g_1a7b858 as the object; the placement form keeps render.h's uint8_t[]
// declaration.  Modern clang may fold this into .bss, leaving the marker unmapped.
static struct Unk_T1347Init
{
    Unk_T1347Init() { new (g_1a7b858) Unk_1a7b858; }
} s_init1347;

static inline Unk_1a7b858* T1347_Obj(uint8_t* p) { return (Unk_1a7b858*)p; }

// Pointer slot of g_1a7c208 at byte offset `off` [V]; render.h's Unk_1a7c208 does not lay out
// +0x08..+0x50.
static inline void* T1347_Lib(uint32_t off)
{
    return *(void* const*)((const uint8_t*)&g_1a7c208 + off);
}

// @func 0x00ba0c60
// Fills the seven sets (library entries 0, 1, 3, 2, 2, 2, 2) and sets the initialised byte.
// Caller sub_0a86c60 with g_1a7b858.
void sub_0ba0c60(uint8_t* p)
{
    Unk_1a7b858* pObj = T1347_Obj(p);
    sub_0ba6300(&pObj->m_sets[0], sub_0bb9620(0), T1347_Lib(0x08), NULL);
    sub_0ba6300(&pObj->m_sets[1], sub_0bb9620(1), T1347_Lib(0x10), T1347_Lib(0x48));
    sub_0ba6300(&pObj->m_sets[2], sub_0bb9620(3), T1347_Lib(0x40), T1347_Lib(0x50));
    sub_0ba6300(&pObj->m_sets[3], sub_0bb9620(2), T1347_Lib(0x18), T1347_Lib(0x48));
    sub_0ba6300(&pObj->m_sets[4], sub_0bb9620(2), T1347_Lib(0x20), T1347_Lib(0x48));
    sub_0ba6300(&pObj->m_sets[5], sub_0bb9620(2), T1347_Lib(0x28), T1347_Lib(0x48));
    sub_0ba6300(&pObj->m_sets[6], sub_0bb9620(2), T1347_Lib(0x30), T1347_Lib(0x48));
    pObj->m_00 = 1;
}

// @func 0x00ba0d70
// Empty [V]; caller sub_0a86e80.
void sub_0ba0d70(uint8_t* p)
{
    (void)p;
}

// @func 0x00ba0d80
// Indexed draw of the glyph batch (caller Unk_GlyphBatch::Draw, glyph.cpp, which declares the
// same prototype).  pCmdList[0] is a {vertex shader, pixel shader} pair and pCmdList[1..2] the
// two pixel textures [V]; samplers 2 and 0 of g_179fb98, vertex layout g_179fb98.m_1d0[9] (+0x218),
// 16-bit indices (format 0x39), primitive 5, and render states m_1a0[0] / m_108[0] / m_130[0].
// pThis is never read.
void sub_0ba0d80(void* pThis, Unk_GlyphRenderCtx* pCtx, void** pCmdList, uint64_t vertexAddr,
                 uint64_t indexAddr, uint32_t stride, uint32_t firstIndex, uint32_t baseVertex,
                 uint32_t indexCount)
{
    (void)pThis;
    Unk_GfxContext* pGfx = *(Unk_GfxContext* const*)((const uint8_t*)pCtx + 8);
    void* textures[2] = { pCmdList[1], pCmdList[2] };
    void* samplers[2] = { g_179fb98.m_000[2], g_179fb98.m_000[0] };
    SetPsTextures(pGfx, 0, 2, textures);
    SetPsSamplers(pGfx, 0, 2, samplers);
    sub_0b2f490(pGfx, g_179fb98.m_1d0[9], 0, (void*)vertexAddr, stride, 0, 0, 0xffffffff);  // [r14+0x218] at 0xba0de9
    sub_0b2f670(pGfx, (void*)indexAddr, 0x39, 0);
    sub_0b2f710(pGfx, 5);
    void* const* pShaders = (void* const*)pCmdList[0];
    sub_0b4b920(pGfx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pGfx, g_179fb98.m_108[0]);
    sub_0b4b840(pGfx, g_179fb98.m_130[0], NULL, NULL, 0xff);
    sub_0b4c540(pGfx, pShaders[0]);
    sub_0b4c580(pGfx, pShaders[1]);
    sub_0b301c0(pGfx, indexCount, firstIndex, baseVertex);
}

// @func 0x00ba0eb0
// Clears the library entry of sets 3, 5 and 4 when languages 8, 13 and 9 are unavailable.
// The argument is not read: the code uses g_1a7b858 directly [V].  Caller sub_0a86c60.
void sub_0ba0eb0(uint8_t* p)
{
    (void)p;
    Unk_1a7b858* pObj = T1347_Obj(g_1a7b858);
    if (!g_1a89630.m_languages[8].m_available)
        pObj->m_sets[3].m_00 = NULL;
    if (!g_1a89630.m_languages[13].m_available)
        pObj->m_sets[5].m_00 = NULL;
    if (!g_1a89630.m_languages[9].m_available)
        pObj->m_sets[4].m_00 = NULL;
}

// @func 0x00ba0f10
// Empty [V]; caller GameFramePostRenderUpdate.  Arguments UNRESOLVED.
void sub_0ba0f10(void)
{
}
