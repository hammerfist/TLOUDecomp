// shared/src/ndlib/render/render-globals.cpp (TU 1249, 0xab8930..0xabaf23, 6 functions).
// Reconstruction by o55-rnd-1.  Path from the assert strings (unique-cpp-path-string).
//
// The TU owns the 0x240-byte render-state block g_179fb98 (layout in unk/render.h):
// Init (0xab8bb0, called by sub_0a86c60 in render-mgr.cpp) creates its samplers,
// rasterizer, blend and depth-stencil states and vertex layouts through the ndgi create
// functions; sub_0abac30 (called by sub_0a86e80) releases them; 0xabaf10 is the static
// initialiser that clears the block.
//
// Names with image evidence: Init, CreateVertexLayoutFromDesc (assert function names),
// success, hResult.Valid() (assert text).  The class name is a placeholder.
// Argument roles of the ndgi create functions are UNRESOLVED (constants kept as found).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"   // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/render.h"

#define RENDER_GLOBALS_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/render-globals.cpp"

// @func 0x00ab8930 sym=_ZL11sub_0ab8930PcmPKcz
// @func 0x00ab89f0 sym=_ZL11sub_0ab89f0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ab8930, sub_0ab89f0)

// @func 0x00ab8b10
// Out-of-line copy (no direct callers); Init uses inlined copies.
void* CreateVertexLayoutFromDesc(Unk_GfxDevice* pDevice, Unk_VsSignature* pSig,
                                 const Unk_VertexElemDesc* pDesc, uint32_t count)
{
    void* hResult = NULL;
    if (pSig != NULL && pSig->m_00 != NULL)
        hResult = sub_0b43fe0(pDevice, pDesc, count, sub_0b43fc0(pSig), sub_0b43fd0(pSig));
    RECON_ASSERT(hResult != NULL, "hResult.Valid()", RENDER_GLOBALS_FILE, "CreateVertexLayoutFromDesc", 0x1b);
    return hResult;
}

// Each create is checked the same way: assert, then fail Init.
#define RG_CHECK(line)                                                               \
    do {                                                                             \
        RECON_ASSERT(success, "success", RENDER_GLOBALS_FILE, "Init", (line));        \
        if (!success)                                                                \
            goto done;                                                               \
    } while (0)

// @func 0x00ab8bb0
bool Unk_179fb98::Init(Unk_GfxDevice* pDevice)
{
    Unk_AllocContext ctx = { 0x36 };
    PushAllocator(&ctx, "", 0, "");

    const float kMax = 3.40282347e+38f;   // 0x7f7fffff (0x116c3e0)
    bool success;

    // Samplers.
    success = sub_0b29e50(&m_000[0], pDevice, 7, 0, 0, 0, 0.0f, kMax, 0.0f, 0, 0x10, NULL);
    RG_CHECK(0x31);
    success = sub_0b29e50(&m_000[1], pDevice, 6, 0, 0, 0, 0.0f, kMax, 0.0f, 0, 0x10, NULL);
    RG_CHECK(0x3c);
    success = sub_0b29e50(&m_000[2], pDevice, 0, 0, 0, 0, 0.0f, kMax, 0.0f, 0, 0x10, NULL);
    RG_CHECK(0x47);
    success = sub_0b29e50(&m_000[3], pDevice, 7, 2, 2, 2, 0.0f, kMax, 0.0f, 0, 0x10, NULL);
    RG_CHECK(0x52);
    success = sub_0b29e50(&m_000[4], pDevice, 0, 2, 2, 2, 0.0f, kMax, 0.0f, 0, 0x10, NULL);
    RG_CHECK(0x5d);
    success = sub_0b29e50(&m_000[5], pDevice, 0xf, 2, 2, 2, 0.0f, 0.0f, 0.0f, 1, 0x10, NULL);
    RG_CHECK(0x6a);
    success = sub_0b29e50(&m_000[6], pDevice, 7, 0, 2, 0, 0.0f, kMax, 0.0f, 0, 0x10, NULL);
    RG_CHECK(0x75);
    success = sub_0b29e50(&m_000[7], pDevice, 7, 2, 0, 0, 0.0f, kMax, 0.0f, 0, 0x10, NULL);
    RG_CHECK(0x80);
    success = sub_0b29e50(&m_000[8], pDevice, 7, 0, 2, 0, 0.0f, kMax, 0.0f, 0, 0x10, NULL);
    RG_CHECK(0x8b);

    // Rasterizer states: the outer and the two inner loops are unrolled in the image, the
    // middle one (three entries, stride 0x20) is kept as a loop.
    for (uint32_t i = 0; i < 2; ++i) {
        for (uint32_t j = 0; j < 3; ++j) {
            const uint32_t mode = (j == 0) ? 0 : ((j == 1) ? 1 : 2);
            for (uint32_t k = 0; k < 2; ++k) {
                for (uint32_t l = 0; l < 2; ++l) {
                    success = sub_0b2a550(&m_048[i][j][k][l], pDevice, i, mode, k, 0,
                                          0.0f, 0.0f, l, 0, 1, 1);
                    RG_CHECK(0xa3);
                }
            }
        }
    }

    m_108[0] = m_048[1][0][1][0];
    m_108[1] = m_048[0][0][1][1];
    m_108[2] = m_048[1][2][1][1];
    m_108[3] = m_048[1][0][1][1];
    m_108[4] = m_048[1][1][1][1];

    // Blend states.
    success = sub_0b2a260(&m_130[0], pDevice, 0, 1, 4, 5, 0, 1, 0, 0, 0x77777777);
    RG_CHECK(0xb7);
    success = sub_0b2a260(&m_130[1], pDevice, 0, 0, 4, 1, 4, 1, 0, 0, 0x77777777);
    RG_CHECK(0xc0);
    success = sub_0b2a260(&m_130[2], pDevice, 0, 1, 1, 4, 0, 1, 0, 0, 0x77777777);
    RG_CHECK(0xc9);
    success = sub_0b2a260(&m_130[3], pDevice, 0, 1, 1, 1, 0, 1, 1, 0, 0x77777777);
    RG_CHECK(0xd2);
    success = sub_0b2a260(&m_130[4], pDevice, 0, 1, 1, 5, 0, 1, 0, 0, 0x77777777);
    RG_CHECK(0xdb);
    success = sub_0b2a260(&m_130[5], pDevice, 0, 1, 1, 5, 0, 1, 0, 0, 0x77777777);
    RG_CHECK(0xe4);
    success = sub_0b2a260(&m_130[6], pDevice, 0, 1, 1, 5, 0, 1, 5, 0, 0x77777777);
    RG_CHECK(0xed);
    success = sub_0b2a260(&m_130[7], pDevice, 0, 0, 4, 5, 0, 1, 0, 0, 0xffffffff);
    RG_CHECK(0xf6);
    success = sub_0b2a260(&m_130[8], pDevice, 0, 0, 4, 5, 0, 1, 0, 0, 0x11111111);
    RG_CHECK(0xff);
    success = sub_0b2a260(&m_130[9], pDevice, 0, 0, 4, 5, 0, 1, 0, 0, 0x22222222);
    RG_CHECK(0x108);
    success = sub_0b2a260(&m_130[10], pDevice, 0, 0, 4, 5, 0, 1, 0, 0, 0x44444444);
    RG_CHECK(0x111);
    success = sub_0b2a260(&m_130[11], pDevice, 0, 0, 4, 5, 0, 1, 0, 0, 0x88888888);
    RG_CHECK(0x11a);
    success = sub_0b2a260(&m_130[12], pDevice, 0, 0, 4, 5, 0, 1, 0, 0, 0x77777777);
    RG_CHECK(0x123);
    success = sub_0b2a260(&m_130[13], pDevice, 0, 0, 4, 5, 0, 1, 0, 0, 0);
    RG_CHECK(0x12c);

    // Depth-stencil states.
    success = sub_0b2a400(&m_1a0[0], pDevice, 0, 0, 7, 0, 0xff, 0xff, 1, 1, 1, 7, 1, 1, 1, 7);
    RG_CHECK(0x134);
    success = sub_0b2a400(&m_1a0[1], pDevice, 1, 1, 7, 0, 0xff, 0xff, 1, 1, 1, 7, 1, 1, 1, 7);
    RG_CHECK(0x13c);
    success = sub_0b2a400(&m_1a0[2], pDevice, 1, 0, 3, 0, 0xff, 0xff, 1, 1, 1, 7, 1, 1, 1, 7);
    RG_CHECK(0x144);
    success = sub_0b2a400(&m_1a0[3], pDevice, 1, 1, 3, 0, 0xff, 0xff, 1, 1, 1, 7, 1, 1, 1, 7);
    RG_CHECK(0x14c);
    success = sub_0b2a400(&m_1a0[4], pDevice, 1, 0, 1, 1, 0, 0x20, 1, 2, 1, 7, 1, 2, 1, 7);
    RG_CHECK(0x15f);
    success = sub_0b2a400(&m_1a0[5], pDevice, 1, 0, 1, 1, 0x20, 0x20, 0, 0, 0, 2, 0, 0, 0, 2);
    RG_CHECK(0x172);

    // Vertex layouts (CreateVertexLayoutFromDesc inlined).
    {
        Unk_VertexElemDesc desc[] = {
            { "ATTR", 0, 0, 0x10, 0, 0, 0, 0 },
        };
        m_1d0[1] = CreateVertexLayoutFromDesc(pDevice, sub_0a99f00(g_178c798, "VS_ScreenSpace"), desc, 1);
    }
    {
        Unk_VertexElemDesc desc[] = {
            { "ATTR", 0, 0, 6, 0, 0, 0, 0 },
            { "ATTR", 1, 1, 0x10, 0, 0xc, 0, 0 },
        };
        m_1d0[0] = CreateVertexLayoutFromDesc(pDevice, sub_0a99f00(g_178c798, "VS_ScreenSpace"), desc, 2);
    }
    {
        Unk_VertexElemDesc desc[] = {
            { "ATTR", 0, 0, 6, 0, 0, 0, 0 },
            { "ATTR", 1, 1, 0x10, 0, 0xc, 0, 0 },
            { "ATTR", 2, 2, 0x1c, 0, 0x14, 0, 0 },
        };
        m_1d0[5] = CreateVertexLayoutFromDesc(pDevice, sub_0a99f00(g_178c798, "WorldTransformVS"), desc, 3);
    }
    {
        Unk_VertexElemDesc desc[] = {
            { "ATTR", 0, 0, 6, 0, 0, 0, 0 },
            { "ATTR", 1, 1, 0x1c, 0, 0xc, 0, 0 },
        };
        m_1d0[2] = CreateVertexLayoutFromDesc(pDevice, sub_0a99f00(g_178c798, "PassThroughColorVS"), desc, 2);
    }
    {
        Unk_VertexElemDesc desc[] = {
            { "ATTR", 0, 0, 2, 0, 0, 0, 0 },
            { "ATTR", 1, 1, 0x1c, 0, 0x10, 0, 0 },
        };
        m_1d0[3] = CreateVertexLayoutFromDesc(pDevice, sub_0a99f00(g_178c798, "PassThroughColorScaleVS"), desc, 2);
    }
    {
        Unk_VertexElemDesc desc[] = {
            { "ATTR", 0, 0, 6, 0, 0, 0, 0 },
            { "ATTR", 1, 1, 0x1c, 0, 0xc, 0, 0 },
            { "ATTR", 2, 2, 0x29, 0, 0x10, 0, 0 },
        };
        m_1d0[4] = CreateVertexLayoutFromDesc(pDevice, sub_0a99f00(g_178c798, "WorldTransformColorWidthVS"), desc, 3);
    }
    {
        Unk_VertexElemDesc desc[] = {
            { "ATTR", 0, 0, 6, 0, 0, 0, 0 },
        };
        m_1d0[6] = CreateVertexLayoutFromDesc(pDevice, sub_0a99f00(g_178c798, "WorldTransformColorOnlyVS"), desc, 1);
    }
    {
        Unk_VertexElemDesc desc[] = {
            { "ATTR", 0, 0, 2, 0, 0, 0, 0 },
            { "ATTR", 1, 1, 0x10, 0, 0x10, 0, 0 },
            { "ATTR", 2, 2, 2, 0, 0x20, 0, 0 },
        };
        m_1d0[8] = CreateVertexLayoutFromDesc(pDevice, sub_0a99f00(g_178c798, "PassThrough4dVS"), desc, 3);
    }
    {
        Unk_VertexElemDesc desc[] = {
            { "ATTR", 0, 0, 2, 0, 0, 0, 0 },
            { "ATTR", 1, 1, 6, 0, 0x10, 0, 0 },
            { "ATTR", 2, 2, 0x1c, 0, 0x1c, 0, 0 },
            { "ATTR", 3, 3, 0x1c, 0, 0x20, 0, 0 },
        };
        m_1d0[9] = CreateVertexLayoutFromDesc(pDevice, sub_0a99f00(g_178c798, "FontPassThroughVS"), desc, 4);
    }
    {
        Unk_VertexElemDesc desc[] = {
            { "ATTR", 0, 0, 0x10, 0, 0, 0, 0 },
            { "ATTR", 1, 1, 2, 1, 0, 1, 1 },
            { "ATTR", 2, 2, 0x29, 1, 0x10, 1, 1 },
            { "ATTR", 3, 3, 0xa, 1, 0x14, 1, 1 },
            { "ATTR", 4, 4, 0x2a, 1, 0x1c, 1, 1 },
        };
        m_1d0[10] = CreateVertexLayoutFromDesc(pDevice, sub_0a99f00(g_178c798, "VS_PointSprite"), desc, 5);
    }
    {
        Unk_VertexElemDesc desc[] = {
            { "ATTR", 0, 0, 6, 0, 0, 0, 0 },
        };
        m_1d0[7] = CreateVertexLayoutFromDesc(pDevice, sub_0a99f00(g_178c798, "WorldTransformNormalVS"), desc, 1);
    }
    {
        Unk_VertexElemDesc desc[] = {
            { "ATTR", 0, 0, 2, 0, 0, 0, 0 },
        };
        m_1d0[11] = CreateVertexLayoutFromDesc(pDevice, sub_0a99f00(g_178c798, "WorldTransformNormalVS"), desc, 1);
    }
    {
        Unk_VertexElemDesc desc[] = {
            { "ATTR", 0, 0, 6, 0, 0, 0, 0 },
            { "ATTR", 1, 1, 2, 0, 0xc, 0, 0 },
        };
        m_1d0[12] = CreateVertexLayoutFromDesc(pDevice, sub_0a99f00(g_178c798, "PassThroughColorNoScaleVS"), desc, 2);
    }

    m_238 = sub_0b43ee0(pDevice, 3);
    success = true;

done:
    PopAllocator();
    return success;
}

#undef RG_CHECK

// @func 0x00abac30
// Releases what Init created.  Only five of the nine samplers (+0x00, +0x10..+0x28) and
// twelve of the thirteen vertex layouts (not +0x208) are released, as in the image.
void Unk_179fb98::sub_0abac30()
{
    sub_0b2a090(&m_000[0]);
    sub_0b2a090(&m_000[2]);
    sub_0b2a090(&m_000[3]);
    sub_0b2a090(&m_000[4]);
    sub_0b2a090(&m_000[5]);

    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 3; ++j)
            for (int k = 0; k < 2; ++k)
                for (int l = 0; l < 2; ++l)
                    sub_0b2a610(&m_048[i][j][k][l]);

    sub_0b2a350(&m_130[4]);
    sub_0b2a350(&m_130[5]);
    sub_0b2a350(&m_130[6]);
    sub_0b2a350(&m_130[0]);
    sub_0b2a350(&m_130[1]);
    sub_0b2a350(&m_130[2]);
    sub_0b2a350(&m_130[3]);
    for (int i = 7; i < 14; ++i)
        sub_0b2a350(&m_130[i]);

    for (int i = 0; i < 6; ++i)
        sub_0b2a520(&m_1a0[i]);

    sub_0b2a6f0(&m_1d0[0]);
    sub_0b2a6f0(&m_1d0[1]);
    sub_0b2a6f0(&m_1d0[5]);
    sub_0b2a6f0(&m_1d0[2]);
    sub_0b2a6f0(&m_1d0[3]);
    sub_0b2a6f0(&m_1d0[4]);
    sub_0b2a6f0(&m_1d0[6]);
    sub_0b2a6f0(&m_1d0[8]);
    sub_0b2a6f0(&m_1d0[9]);
    sub_0b2a6f0(&m_1d0[10]);
    sub_0b2a6f0(&m_1d0[11]);
    sub_0b2a6f0(&m_1d0[12]);

    sub_0b2d8b0(&m_238);
}

// INFERRED: the static initialiser clears the whole block, written as a constructor.
inline Unk_179fb98::Unk_179fb98()
{
    memset(this, 0, sizeof(*this));
}

// @func 0x00abaf10 sym=_GLOBAL__sub_I_render_globals.cpp
// Static initialiser (init_array slot 0x15553e0): memset(&g_179fb98, 0, 0x240).
Unk_179fb98 g_179fb98;
