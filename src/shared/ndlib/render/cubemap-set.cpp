// shared/src/ndlib/render/cubemap-set.cpp (TU 1259, 0xac5d80..0xac8099, 21 functions;
// all reconstructed here).  Reconstruction by o55-rnd-3.  Path from the assert strings
// (unique-cpp-path-string).
//
// Cubemap set: up to 0x400 cubemap entries (resource, constant buffer, position), their
// release (sub_0ac6f60) and shutdown check (sub_0ac6830), the per-entry update driver
// (sub_0ac7850) and the registration of every entry in a page table (sub_0ac7de0, with the
// page-table Allocate of corelib/containers/page-table.h inlined).
//
// Added by o55-rnd-4 (once unk/ndlib-fx.h and unk/render.h could be included together): the
// probe draw sub_0ac62f0 and its callers sub_0ac7ed0 / sub_0ac7f80, the constant block
// sub_0ac78c0, and sub_0ac7d40 / sub_0ac7d90.  Added by render-30: sub_0ac6010 (preview
// geometry buffers), sub_0ac66f0 (shaders and constant buffers), sub_0ac6890 (Login of the
// cubemap records) and sub_0ac6fc0 (debug texture load).  render-1 added the constant block
// sub_0ac6b90.  render-47 added the probe draw sub_0ac70f0 (box matrix from the data's bounds,
// transform, the locator, view and projection; or the unbounded full-screen pass).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/render.h"
#include "unk/startup.h"          // Unk_AllocContext
#include "unk/corelib-memory.h"   // operator new[](size, context, align)
#include "unk/ndlib-fx.h"         // ndgi constant allocator, SetPs*, g_17a1290 (o55-rnd-4)
#include "unk/camera.h"           // g_181a770
#include "unk/bound-frame.h"      // Locator
#include "unk/ndlib-io.h"         // g_1820740, Unk_FileSystem::sub_0a488c0 (render-30)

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


// File-local overlays for the functions added by o55-rnd-4 (no other TU is known to use them).
// Constant block written by sub_0ac78c0, 0x100 bytes [V 0xac78d7 size, stores 0xac792a..0xac7d1b].
struct Unk_CubemapSetConsts
{
    float    m_00[16];          // +0x00 transpose of camera m_000
    float    m_40[16];          // +0x40 transpose of the locator matrix
    float    m_80[16];          // +0x80 transpose of the inverse locator matrix
    float    m_c0;              // +0xc0 2 / proj[0][0]
    float    m_c4;              // +0xc4 -2 / proj[1][1]
    float    m_c8;              // +0xc8 -(1 + proj[2][0]) / proj[0][0]
    float    m_cc;              // +0xcc (1 - proj[2][1]) / proj[1][1]
    float    m_d0;              // +0xd0 proj[3][2]
    float    m_d4;              // +0xd4 proj[2][2]
    float    m_d8;              // +0xd8 1 / width of the render target, or 1 [I role]
    float    m_dc;              // +0xdc 1 / height, or 1 [I role]
    float    m_e0[4];           // +0xe0 camera position, w = 1
    float    m_f0;              // +0xf0 1 or 0, alternating every 150 clock ticks
    uint32_t m_f4;              // +0xf4 copied from view->m_10->m_188
    uint64_t m_f8;              // +0xf8 0
};

// ---- vector helpers for the functions added by o55-rnd-4.  Each reproduces the inlined
// instruction sequence; the original math library is UNRESOLVED.

// out_i = ((a_i.x * b0 + a_i.y * b1) + a_i.z * b2) + a_i.w * b3 [V 0xac63bb..0xac64dc].
static inline void CubemapMatMul(__m128* out, const __m128* a, const __m128* b)
{
    for (int i = 0; i < 4; i++) {
        __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(a[i]), b[0]), _mm_mul_ps(UnkV_Splat1(a[i]), b[1]));
        r = _mm_add_ps(r, _mm_mul_ps(UnkV_Splat2(a[i]), b[2]));
        out[i] = _mm_add_ps(r, _mm_mul_ps(UnkV_Splat3(a[i]), b[3]));
    }
}

// Stores the transpose of rows[4] as 16 floats (unpcklps / unpckhps, unpcklpd / unpckhpd).
static inline void CubemapStoreTransposed(float* pOut, __m128 r0, __m128 r1, __m128 r2, __m128 r3)
{
    _MM_TRANSPOSE4_PS(r0, r1, r2, r3);
    _mm_storeu_ps(pOut + 0, r0);
    _mm_storeu_ps(pOut + 4, r1);
    _mm_storeu_ps(pOut + 8, r2);
    _mm_storeu_ps(pOut + 12, r3);
}

// Rotation rows of quaternion q, w lanes 0, and (pos.xyz, 1) [V 0xac7a7c..0xac7b24]:
//   row0 = (1 - 2yy - 2zz, 2xy + 2wz, 2zx - 2wy, 0)
//   row1 = (2xy - 2wz, 1 - 2zz - 2xx, 2yz + 2wx, 0)
//   row2 = (2zx + 2wy, 2yz - 2wx, 1 - 2xx - 2yy, 0)
static inline void CubemapLocatorRows(__m128* rows, __m128 pos, __m128 q)
{
    const __m128 zero = _mm_setzero_ps();
    __m128 q2   = _mm_add_ps(q, q);
    __m128 yzx  = _mm_permute_ps(q, 9);
    __m128 zxy  = _mm_permute_ps(q, 0x12);
    __m128 sq   = _mm_mul_ps(q, q2);
    __m128 w2   = UnkV_Splat3(q2);
    __m128 a    = _mm_add_ps(_mm_mul_ps(zxy, q2), _mm_mul_ps(yzx, w2));   // 2zx+2wy, 2xy+2wz, 2yz+2wx
    __m128 b    = _mm_sub_ps(_mm_mul_ps(yzx, q2), _mm_mul_ps(zxy, w2));   // 2xy-2wz, 2yz-2wx, 2zx-2wy
    __m128 diag = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)), _mm_permute_ps(sq, 0x12));
    diag = _mm_blend_ps(diag, zero, 8);
    a    = _mm_blend_ps(a, zero, 8);
    b    = _mm_blend_ps(b, zero, 8);
    rows[0] = _mm_blend_ps(_mm_blend_ps(diag, a, 2), b, 4);
    rows[1] = _mm_blend_ps(_mm_blend_ps(b, diag, 2), a, 4);
    rows[2] = _mm_blend_ps(_mm_blend_ps(a, b, 2), diag, 4);
    rows[3] = _mm_blend_ps(pos, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
}

// @func 0x00ac6010
// Builds the probe sphere: sizes for 4 LODs (sub_0aca400), the vertices (12 bytes each) and
// the four index lists in stack arrays, then the vertex buffer, the four index buffers and two
// 0x40-byte constant buffers.
void sub_0ac6010(Unk_CubemapDraw* pDraw, Unk_GfxDevice* pDevice)
{
    uint32_t numVerts;
    sub_0aca400(4, pDraw->m_38, &numVerts);
    float verts[numVerts * 3] __attribute__((aligned(16)));
    uint16_t idx0[pDraw->m_38[0]] __attribute__((aligned(16)));
    uint16_t idx1[pDraw->m_38[1]] __attribute__((aligned(16)));
    uint16_t idx2[pDraw->m_38[2]] __attribute__((aligned(16)));
    uint16_t idx3[pDraw->m_38[3]] __attribute__((aligned(16)));
    uint16_t* ppIndices[4] = { idx0, idx1, idx2, idx3 };
    sub_0aca440(4, ppIndices, verts);

    Unk_AllocContext vbType = { 0xf };
    pDraw->m_10 = sub_0b49220(pDevice, &vbType, verts, numVerts, 0xc, 1, 0, 0);
    for (uint32_t i = 0; i < 4; ++i) {
        Unk_AllocContext ibType = { 0xf };
        pDraw->m_18[i] = sub_0b49360(pDevice, &ibType, ppIndices[i], pDraw->m_38[i] * 2, 1, 0, 0x39);
    }
    uint32_t memType0 = 0xf;
    pDraw->m_00 = sub_0b49490(pDevice, &memType0, 0x40, 7, NULL);
    uint32_t memType1 = 0xf;
    pDraw->m_08 = sub_0b49490(pDevice, &memType1, 0x40, 7, NULL);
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

// @func 0x00ac62f0
// Draws one cubemap probe: vertex constants = transpose(S * camera.m_040 * camera.m_080) with
// S = scale on the diagonal and (pos, 1) as translation; pixel constants = dataSize bytes of
// pData; shaders, vertex / index buffers of level of detail 3 - lod, render states of g_179fb98.
// The position of the float parameter in the list is not fixed by the ABI (xmm0).
void sub_0ac62f0(Unk_CubemapDraw* pDraw, Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView, uint32_t lod,
                 const Unk_Vec4f* pPos, float scale, const Unk_ShaderPair* pShaders,
                 int32_t numTextures, void* const* ppTextures, const void* pData, uint32_t dataSize)
{
    __m128   pos = _mm_loadu_ps(pPos->m);
    uint32_t idx = 3 - lod;
    const Unk_RenderCamera* pProj = sub_0abb180(pView);
    const Unk_RenderCamera* pCam  = sub_0abb180(pView);

    __m128 s = _mm_set1_ps(scale);
    __m128 world[4] = {
        _mm_blend_ps(_mm_setzero_ps(), s, 1),
        _mm_blend_ps(_mm_setzero_ps(), s, 2),
        _mm_blend_ps(_mm_setzero_ps(), s, 4),
        _mm_blend_ps(pos, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8),
    };
    __m128 view[4] = {
        _mm_loadu_ps((const float*)&pCam->m_040.row[0]), _mm_loadu_ps((const float*)&pCam->m_040.row[1]),
        _mm_loadu_ps((const float*)&pCam->m_040.row[2]), _mm_loadu_ps((const float*)&pCam->m_040.row[3]),
    };
    __m128 proj[4] = {
        _mm_loadu_ps((const float*)&pProj->m_080.row[0]), _mm_loadu_ps((const float*)&pProj->m_080.row[1]),
        _mm_loadu_ps((const float*)&pProj->m_080.row[2]), _mm_loadu_ps((const float*)&pProj->m_080.row[3]),
    };
    __m128 worldView[4];
    __m128 wvp[4];
    CubemapMatMul(worldView, world, view);
    CubemapMatMul(wvp, worldView, proj);

    void* pVsGpu = NULL;
    float* pVsConsts = (float*)sub_0b436b0(&pDraw->m_00, 0x40, &pVsGpu);
    CubemapStoreTransposed(pVsConsts, wvp[0], wvp[1], wvp[2], wvp[3]);
    sub_0b437d0(&pDraw->m_00, pCtx, pVsConsts, 0x40);

    void* pPsGpu = NULL;
    void* pPsConsts = sub_0b436b0(&pDraw->m_08, dataSize, &pPsGpu);
    memcpy(pPsConsts, pData, dataSize);
    sub_0b437d0(&pDraw->m_08, pCtx, pPsConsts, dataSize);

    void* vsCb = pVsGpu;
    SetVsConstantBuffers(pCtx, 0, 1, &vsCb);
    void* psCb = pPsGpu;
    SetPsConstantBuffers(pCtx, 0, 1, &psCb);
    sub_0b2f490(pCtx, g_179fb98.m_1d0[7], 0, pDraw->m_10, 0xc, 0, 0, 0xffffffff);
    sub_0b2f670(pCtx, pDraw->m_18[idx], 0x39, 0);
    sub_0b2f710(pCtx, 5);
    void* sampler = g_179fb98.m_000[0];
    SetPsSamplers(pCtx, 1, 1, &sampler);
    if (numTextures > 0)
        SetPsTextures(pCtx, 0, numTextures, ppTextures);
    sub_0b4c540(pCtx, pShaders->m_vs);
    sub_0b4c580(pCtx, pShaders->m_ps);
    sub_0b32740(pCtx, NULL);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[3], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[2]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], 0, 0, 0xff);
    sub_0b301c0(pCtx, pDraw->m_38[idx], 0, 0);
}

// File-local: the memory-type argument of sub_0b49490 sits in an 8-byte stack slot
// (rbp-0x28 and rbp-0x30 here), so it is an 8-byte object whose first dword is the type.
// UNRESOLVED: the type of that object and its second dword (never touched here).
struct Cms_MemTypeSlot
{
    uint32_t m_type;
    uint32_t m_unk04;
};

// @func 0x00ac66f0
// Init: probe sphere, the three shader pairs (by name) and the two constant buffers.
void sub_0ac66f0(Unk_CubemapSet* pSet, Unk_GfxDevice* pDevice)
{
    sub_0ac6010(&pSet->m_6050, pDevice);
    void** vs = sub_0a99dd0(g_178c798, "CubemapVS");
    void** ps = sub_0a9a030(g_178c798, "CubePreviewPS");
    pSet->m_6098.m_vs = vs;
    pSet->m_6098.m_ps = ps;
    pSet->m_60a8 = NULL;
    vs = sub_0a99dd0(g_178c798, "SpecularProbeVS");
    ps = sub_0a9a030(g_178c798, "SpecularProbePS");
    pSet->m_6020.m_vs = vs;
    pSet->m_6020.m_ps = ps;
    pSet->m_6020.m_10 = NULL;
    vs = sub_0a99dd0(g_178c798, "SpecularProbeUnboundedVS");
    ps = sub_0a9a030(g_178c798, "SpecularProbeUnboundedPS");
    pSet->m_6038.m_vs = vs;
    pSet->m_6038.m_ps = ps;
    pSet->m_6038.m_10 = NULL;
    Cms_MemTypeSlot memType0;
    memType0.m_type = 0xf;
    pSet->m_6010 = sub_0b49490(pDevice, &memType0.m_type, 0x100, 2, NULL);
    Cms_MemTypeSlot memType1;
    memType1.m_type = 0xf;
    pSet->m_6018 = sub_0b49490(pDevice, &memType1.m_type, 0x10, 2, NULL);
}

// @func 0x00ac6830
void sub_0ac6830(Unk_CubemapSet* pSet)
{
    sub_0b43570(&pSet->m_6010);
    sub_0b43570(&pSet->m_6018);
    RECON_ASSERT(pSet->m_numCubemaps == 0, "m_numCubemaps == 0", kFile, "Shutdown", 0xb4);
}

// @func 0x00ac6890
// 'Login' [N assert function name].  Initialises the set, converts version-0 data in place
// (sub_0ac5f60 inlined per record), then registers every record: texture by id, constant
// block (sub_0ac6b90) uploaded into a 0x160-byte constant buffer.  rdi of the sub_0ac6b90 call
// is whatever the previous call left (the callee never reads it): NULL here.
void sub_0ac6890(Unk_CubemapSet* pSet, Unk_GfxDevice* pDevice, Unk_CubemapSetData* pData)
{
    sub_0ac66f0(pSet, pDevice);
    if (pData->m_0d != 1) {
        if (pData->m_0d == 0) {
            if (pData->m_08 != 0) {
                Unk_AllocContext ctx = { 8 };
                Unk_0ac5f60Dst* pNew = (Unk_0ac5f60Dst*)sub_0c811e0((uint64_t)pData->m_08 * sizeof(Unk_0ac5f60Dst), &ctx);
                const Unk_0ac5f60Src* pOld = (const Unk_0ac5f60Src*)pData->m_00;
                for (uint32_t i = 0; i < pData->m_08; ++i)
                    sub_0ac5f60(&pNew[i], &pOld[i]);
                pData->m_00 = pNew;
            }
        } else {
            RECON_ASSERTF(false, "false", kFile, "Login", 0xce, "CubemapSetData version %d not supported!",
                          pData->m_0d);
        }
    }

    for (uint32_t i = 0; i < pData->m_08; ++i) {
        Unk_0ac5f60Dst* pRec = &pData->m_00[i];
        Unk_LoadedTexture* pTex = FindTextureById(g_1820740, pRec->m_b0, true);
        RECON_ASSERT((int32_t)pSet->m_numCubemaps < 0x400, "m_numCubemaps < kMaxCubemaps", kFile, "Login", 0xdc);
        Unk_CubemapConsts consts;
        sub_0ac6b90(NULL, &consts, pRec, pData->m_0c);
        pSet->m_entries[(int32_t)pSet->m_numCubemaps].m_pos = (Unk_Vec4f*)pRec;   // the record (position first)
        pSet->m_entries[(int32_t)pSet->m_numCubemaps].m_res = (Unk_CubemapRes*)pTex;
        const int32_t n = (int32_t)pSet->m_numCubemaps;
        uint32_t memType = 0xf;
        pSet->m_entries[n].m_cb = sub_0b49490(sub_0b3a610(), &memType, 0x160, 2, &consts);
        pSet->m_numCubemaps++;
    }
}

// (a * b.yzx - a.yzx * b).yzx = cross(a, b) in lanes 0..2 (lane 3 = cross.z).  render-1.
static inline __m128 CubemapCross(__m128 a, __m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(_mm_permute_ps(a, 9), b)), 9);
}

// One 3x4 matrix of a cubemap record (rows m[0..2], translation in w) as the two 4x4 blocks
// 0xac6b90 writes [V 0xac6bc0..0xac6d79 and 0xac6d7e..0xac6ef3, the same sequence twice]:
// pInv: the transpose of (N rows, T), N the inverse of the 3x3 part (adjugate rows times a
// Newton-refined reciprocal of the determinant) and T = (-(tx N0 + ty N1 + tz N2), 1);
// pFwd: the transpose of (m rows with w = 0, (tx, ty, tz, 1)).  render-1.
static inline void CubemapAffineBlocks(float* pInv, float* pFwd, const float* m)
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 r0 = _mm_blend_ps(_mm_loadu_ps(m + 0), zero, 8);
    const __m128 r1 = _mm_blend_ps(_mm_loadu_ps(m + 4), zero, 8);
    const __m128 r2 = _mm_blend_ps(_mm_loadu_ps(m + 8), zero, 8);
    const __m128 t = _mm_setr_ps(m[3], m[7], m[11], 1.0f);
    const __m128 c01 = CubemapCross(r0, r1);
    const __m128 c12 = CubemapCross(r1, r2);
    const __m128 c20 = CubemapCross(r2, r0);
    const __m128 p = _mm_mul_ps(r2, c01);
    __m128 h = _mm_add_ps(p, _mm_permute_ps(p, 0x39));
    h = _mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(p), 1)), h);
    const __m128 det = _mm_permute_ps(h, 0);
    const __m128 rcp = _mm_rcp_ps(det);
    const __m128 inv = _mm_add_ps(rcp, _mm_mul_ps(rcp, _mm_sub_ps(zero, _mm_add_ps(_mm_mul_ps(rcp, det), _mm_set1_ps(-1.0f)))));
    const __m128 lo = _mm_unpacklo_ps(c12, c20);
    const __m128 hi = _mm_unpackhi_ps(c12, c20);
    const __m128 n0 = _mm_shuffle_ps(lo, c01, 0x04);   // (c12.x, c20.x, c01.x, c01.x)
    const __m128 n1 = _mm_shuffle_ps(lo, c01, 0x1e);   // (c12.y, c20.y, c01.y, c01.x)
    const __m128 n2 = _mm_shuffle_ps(hi, c01, 0x24);   // (c12.z, c20.z, c01.z, c01.x)
    const __m128 nt = _mm_sub_ps(zero, t);
    __m128 tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(nt), n0), _mm_mul_ps(UnkV_Splat1(nt), n1));
    tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(nt), n2), tr);
    const __m128 s = _mm_blend_ps(inv, zero, 8);
    tr = _mm_add_ps(_mm_mul_ps(tr, s), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    CubemapStoreTransposed(pInv, _mm_mul_ps(n0, s), _mm_mul_ps(n1, s), _mm_mul_ps(n2, s), tr);
    CubemapStoreTransposed(pFwd, r0, r1, r2, t);
}

// @func 0x00ac6b90
// render-1.  The 0x160-byte constant block of a cubemap record (callers Login 0xac6890 and
// bg-geometry.cpp 0xb03860; rdi is never read): +0x00 / +0x40 the inverse and forward blocks of
// the record's first matrix (+0x10..+0x3f), +0x80 / +0x90 the record's +0x40 / +0x50, +0xa0 /
// +0xe0 the blocks of the second matrix (+0x60..+0x8f), +0x120 / +0x130 the record's +0x90 /
// +0xa0, +0x140 (record +0xb4, flag ? 0 : 1, 1, 0) and +0x150 the record's position (+0x00).
// Roles INFERRED.
void sub_0ac6b90(void* unused, Unk_CubemapConsts* pOut, const Unk_0ac5f60Dst* pRec, bool flag)
{
    (void)unused;
    const float* pIn = (const float*)pRec;
    float* pDst = (float*)pOut;
    CubemapAffineBlocks(pDst + 0x00, pDst + 0x10, pIn + 4);
    memcpy(pDst + 0x20, pIn + 0x10, 0x20);
    CubemapAffineBlocks(pDst + 0x28, pDst + 0x38, pIn + 0x18);
    memcpy(pDst + 0x48, pIn + 0x24, 0x20);
    const float s = pIn[0x2d];
    pDst[0x50] = s;
    pDst[0x51] = flag ? 0.0f : 1.0f;
    pDst[0x52] = 1.0f;
    pDst[0x53] = 0.0f;
    memcpy(pDst + 0x54, pIn, 0x10);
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

// @func 0x00ac6fc0
// Reloads the texture of every cubemap whose file (record +0xc0 name from its first '/' or
// '\\', else the whole name) cannot be stat'ed, as a debug texture (format 0x5d), under
// allocation context 8.  strchr (first separator) as in the image.
void sub_0ac6fc0(Unk_CubemapSet* pSet, Unk_GfxDevice* pDevice)
{
    Unk_AllocContext ctx = { 8 };
    PushAllocator(&ctx, "", 0, "");
    for (uint32_t i = 0; i < pSet->m_numCubemaps; ++i) {
        Unk_FileSystem* pFs = g_1524a70.field_28;
        const char* name = (const char*)((const Unk_0ac5f60Dst*)pSet->m_entries[i].m_pos)->m_c0;
        const char* p = strchr(name, '/');
        if (p == NULL) {
            p = strchr(name, '\\');
            if (p == NULL)
                p = name;
        }
        char path[0x108];
        strcpy(path, p);
        Unk_FileStat stat;
        if (pFs->sub_0a488c0(path, &stat) > 0)
            continue;
        if (pSet->m_entries[i].m_res != NULL)
            sub_0b04350(pSet->m_entries[i].m_res);
        pSet->m_entries[i].m_res = (Unk_CubemapRes*)LoadDebugTexture(g_1820740, pDevice, path, true, 0x5d);
    }
    PopAllocator();
}

// (render-47) Row times matrix as 0xac70f0 evaluates it: ((x M0 + y M1) + z M2) + w M3.
static inline __m128 Cs_MulRow(__m128 r, const Unk_Mat44& m)
{
    __m128 v = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(r), m.row[0].m), _mm_mul_ps(UnkV_Splat1(r), m.row[1].m));
    v = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(r), m.row[2].m), v);
    return _mm_add_ps(_mm_mul_ps(m.row[3].m, UnkV_Splat3(r)), v);
}
static inline Unk_Mat44 Cs_Mul(const Unk_Mat44& a, const Unk_Mat44& b)
{
    Unk_Mat44 r;
    for (int i = 0; i < 4; ++i)
        r.row[i] = Cs_MulRow(a.row[i].m, b);
    return r;
}

// @func 0x00ac70f0
// (render-47) Draws one specular probe.  Arguments as the callers pass them [V 0xac7850,
// scene-rendering.cpp]: graphics context, view, the background's locator (position,
// rotation quaternion) and the entry; the declared void* types are kept.  Entries without a
// resource are skipped.  Binds depth state m_1a0[0], blend m_130[0], textures (the probe,
// g_17a1290 +0x3f10, the +0x08 of g_17a1290 +0x56c0), sampler m_000[0] in slot 1 and constant
// buffers (m_6010, the entry's, m_6018) from slot 1.  With the data byte +0xbc set the probe is
// unbounded: full-screen pass m_6038 with rasterizer m_108[3].  Otherwise a box (sub_0b91560,
// pass m_6020, rasterizer m_108[4], colour (1, 1, 1, 1)) with the matrix
// S * M * L * view(+0x40) * proj(+0x140): S scales by the half extent of the data's bounds
// (+0x90 / +0xa0) about their centre, M is the data's 3x4 transform (+0x60 / +0x70 / +0x80,
// translation in w) and L the locator.
void sub_0ac70f0(Unk_CubemapSet* pSet, void* a, void* b, void* c, Unk_CubemapEntry* pEntry)
{
    Unk_GfxContext* pCtx = (Unk_GfxContext*)a;
    const Unk_RenderViewCtx* pView = (const Unk_RenderViewCtx*)b;
    const Unk_Vec4f* pLoc = (const Unk_Vec4f*)c;   // [0] position, [1] rotation quaternion
    if (pEntry->m_res == NULL)
        return;
    const Unk_Vec4f* pData = pEntry->m_pos;
    const __m128 rowA = UnkR_Load(pData[6]);    // +0x60
    const __m128 rowB = UnkR_Load(pData[7]);    // +0x70
    const __m128 rowC = UnkR_Load(pData[8]);    // +0x80
    const __m128 boundsLo = UnkR_Load(pData[9]);    // +0x90
    const __m128 boundsHi = UnkR_Load(pData[10]);   // +0xa0
    const __m128 pos = UnkR_Load(pLoc[0]);
    const __m128 q = UnkR_Load(pLoc[1]);
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    const Unk_Mat44 view = pCam->m_040;
    // The camera is fetched a second time for the +0x140 matrix (inside pad_100) [V 0xac7191].
    const Unk_Mat44 proj = *(const Unk_Mat44*)((const uint8_t*)sub_0abb180(pView) + 0x140);

    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b840(pCtx, g_179fb98.m_130[0], NULL, NULL, 0xff);
    void* textures[3];
    textures[0] = pEntry->m_res->m_10;
    textures[1] = *(void* const*)(g_17a1290 + 0x3f10);
    textures[2] = *(void* const*)(*(const uint8_t* const*)(g_17a1290 + 0x56c0) + 8);
    SetPsTextures(pCtx, 0, 3, textures);
    void* samplers[1];
    samplers[0] = g_179fb98.m_000[0];
    SetPsSamplers(pCtx, 1, 1, samplers);
    void* buffers[3];
    buffers[0] = pSet->m_6010;
    buffers[1] = pEntry->m_cb;
    buffers[2] = pSet->m_6018;
    SetPsConstantBuffers(pCtx, 1, 3, buffers);

    if (((const uint8_t*)pData)[0xbc] != 0) {
        sub_0b4b980(pCtx, g_179fb98.m_108[3]);
        sub_0b90ca0(g_1a79368, pCtx, &pSet->m_6038, 0, 0);
        return;
    }

    const __m128 zero = _mm_setzero_ps();
    const __m128 half = _mm_set1_ps(0.5f);
    const __m128 centre = _mm_mul_ps(_mm_add_ps(boundsHi, boundsLo), half);
    const __m128 extent = _mm_mul_ps(_mm_sub_ps(boundsHi, boundsLo), half);

    Unk_Mat44 scale;   // all four products of every row are evaluated [V 0xac7415..0xac74e0]
    scale.row[0] = _mm_setr_ps(_mm_cvtss_f32(extent), 0.0f, 0.0f, 0.0f);
    scale.row[1] = _mm_setr_ps(0.0f, _mm_cvtss_f32(UnkV_Splat1(extent)), 0.0f, 0.0f);
    scale.row[2] = _mm_setr_ps(0.0f, 0.0f, _mm_cvtss_f32(UnkV_Splat2(extent)), 0.0f);
    scale.row[3] = _mm_blend_ps(centre, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);

    Unk_Mat44 xform;
    xform.row[0] = _mm_blend_ps(rowA, zero, 8);
    xform.row[1] = _mm_blend_ps(rowB, zero, 8);
    xform.row[2] = _mm_blend_ps(rowC, zero, 8);
    xform.row[3] = _mm_setr_ps(_mm_cvtss_f32(UnkV_Splat3(rowA)), _mm_cvtss_f32(UnkV_Splat3(rowB)),
                               _mm_cvtss_f32(UnkV_Splat3(rowC)), 1.0f);

    // Rotation of the quaternion [V 0xac7367..0xac7419]; the locator's position is the last row.
    const __m128 q2 = _mm_add_ps(q, q);
    const __m128 qq = _mm_mul_ps(q, q2);
    const __m128 w2 = UnkV_Splat3(q2);
    const __m128 qYzx = _mm_permute_ps(q, 9);
    const __m128 qZxy = _mm_permute_ps(q, 0x12);
    const __m128 offA = _mm_blend_ps(_mm_sub_ps(_mm_mul_ps(qYzx, q2), _mm_mul_ps(qZxy, w2)), zero, 8);
    const __m128 offB = _mm_blend_ps(_mm_add_ps(_mm_mul_ps(qZxy, q2), _mm_mul_ps(qYzx, w2)), zero, 8);
    const __m128 diag = _mm_blend_ps(
        _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(qq, 9)), _mm_permute_ps(qq, 0x12)), zero, 8);
    Unk_Mat44 loc;
    loc.row[0] = _mm_blend_ps(_mm_blend_ps(diag, offB, 2), offA, 4);
    loc.row[1] = _mm_blend_ps(_mm_blend_ps(offA, diag, 2), offB, 4);
    loc.row[2] = _mm_blend_ps(_mm_blend_ps(offB, offA, 2), diag, 4);
    loc.row[3] = _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), pos, 7);

    const Unk_Mat44 mat = Cs_Mul(Cs_Mul(Cs_Mul(Cs_Mul(scale, xform), loc), view), proj);
    sub_0b4b980(pCtx, g_179fb98.m_108[4]);
    Unk_Vec4f color;
    UnkR_Store(color, _mm_set1_ps(1.0f));
    sub_0b91560((Unk_PostShape*)g_1a79368, pCtx, (const Unk_PostTechnique*)&pSet->m_6020, &mat, &color);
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

// @func 0x00ac78c0
// Fills the 0x100-byte constant block of m_6010.  The declared parameters (void*) are kept from
// unk/render.h because sub_0ac7850 passes them through; their roles: a = graphics context,
// b = view (sub_0abb180), c = locator (position, rotation quaternion) [V 0xac7a7c].
void sub_0ac78c0(Unk_CubemapSet* pSet, void* a, void* b, void* c)
{
    Unk_GfxContext*        pCtx  = (Unk_GfxContext*)a;
    const Unk_RenderViewCtx* pView = (const Unk_RenderViewCtx*)b;
    const Locator*         pLoc  = (const Locator*)c;

    Unk_CubemapSetConsts* pConsts = (Unk_CubemapSetConsts*)sub_0b436b0(&pSet->m_6010, 0x100, NULL);
    const Unk_RtTarget* pRt = UnkR_TargetSet(70).m_targets[0];   // g_17a1290 + 0x5e38 [V 0xac7902]
    float invW = 1.0f;
    if (pRt->m_46)
        invW = 1.0f / (float)pRt->m_46;
    pConsts->m_d8 = invW;
    float invH = 1.0f;
    if (pRt->m_48)
        invH = 1.0f / (float)pRt->m_48;
    pConsts->m_dc = invH;

    const float* pProj = (const float*)&sub_0abb180(pView)->m_080;
    float  i00  = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(pProj[0])));
    float  i11  = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(pProj[5])));
    __m128 row2 = _mm_loadu_ps(pProj + 8);
    pConsts->m_c0 = i00 + i00;
    pConsts->m_c4 = i11 * -2.0f;
    pConsts->m_c8 = -i00 - _mm_cvtss_f32(row2) * i00;
    pConsts->m_cc = i11 - _mm_cvtss_f32(_mm_movehdup_ps(row2)) * i11;
    pConsts->m_d0 = pProj[14];
    pConsts->m_d4 = _mm_cvtss_f32(_mm_permute_ps(row2, 0xaa));

    const float* pM = (const float*)&sub_0abb180(pView)->m_000;
    CubemapStoreTransposed(pConsts->m_00, _mm_loadu_ps(pM + 0), _mm_loadu_ps(pM + 4), _mm_loadu_ps(pM + 8),
                           _mm_loadu_ps(pM + 12));

    __m128 q   = _mm_loadu_ps((const float*)&pLoc->m_rot);
    __m128 pos = _mm_loadu_ps((const float*)&pLoc->m_pos);
    __m128 rows[4];
    CubemapLocatorRows(rows, pos, q);
    CubemapStoreTransposed(pConsts->m_40, rows[0], rows[1], rows[2], rows[3]);
    __m128 invPos = UnkQ_InvRotate(q, _mm_sub_ps(_mm_setzero_ps(), pos));
    CubemapLocatorRows(rows, invPos, UnkQ_Conj(q));
    CubemapStoreTransposed(pConsts->m_80, rows[0], rows[1], rows[2], rows[3]);

    __m128 camPos = _mm_loadu_ps((const float*)&sub_0abb180(pView)->m_230);
    pConsts->m_e0[0] = _mm_cvtss_f32(camPos);
    pConsts->m_e0[1] = _mm_cvtss_f32(_mm_permute_ps(camPos, 0x55));
    pConsts->m_e0[2] = _mm_cvtss_f32(_mm_permute_ps(camPos, 0xaa));
    pConsts->m_e0[3] = 1.0f;
    float blink = 0.0f;
    if (((uint32_t)g_1524a70.field_18->field_120.m_frame / 150) & 1)
        blink = 1.0f;
    pConsts->m_f0 = blink;
    pConsts->m_f4 = pView->m_10->m_188;
    pConsts->m_f8 = 0;
    sub_0b437d0(&pSet->m_6010, pCtx, pConsts, 0x100);
}

// @func 0x00ac7d40
// Same parameters as sub_0ac78c0, which it calls first; then writes m_6008 into the 0x10-byte
// block of m_6018.
void sub_0ac7d40(Unk_CubemapSet* pSet, void* a, void* b, void* c)
{
    sub_0ac78c0(pSet, a, b, c);
    uint32_t* p = (uint32_t*)sub_0b436b0(&pSet->m_6018, 0x10, NULL);
    *p = pSet->m_6008;
    sub_0b437d0(&pSet->m_6018, (Unk_GfxContext*)a, p, 0x10);
}

// @func 0x00ac7d90
// No callers in the image.
void sub_0ac7d90(Unk_CubemapSet* pSet, Unk_GfxContext* pCtx)
{
    uint32_t* p = (uint32_t*)sub_0b436b0(&pSet->m_6018, 0x10, NULL);
    *p = pSet->m_6008;
    sub_0b437d0(&pSet->m_6018, pCtx, p, 0x10);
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

// @func 0x00ac7ed0
// Draws one entry: its texture when it has a resource, pixel constant 1.0 (4 bytes), lod 0.
void sub_0ac7ed0(Unk_CubemapSet* pSet, Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView,
                 const Unk_CubemapEntry* pEntry, float scale)
{
    float one = 1.0f;
    // Each branch has its own copy of the position [V 0xac7f05, 0xac7f48].
    if (Unk_CubemapRes* pRes = pEntry->m_res) {
        Unk_Vec4f pos = *pEntry->m_pos;
        void* pTexture = pRes->m_10;
        sub_0ac62f0(&pSet->m_6050, pCtx, pView, 0, &pos, scale, &pSet->m_6098, 1, &pTexture, &one, 4);
    } else {
        Unk_Vec4f pos = *pEntry->m_pos;
        sub_0ac62f0(&pSet->m_6050, pCtx, pView, 0, &pos, scale, &pSet->m_6098, 0, NULL, &one, 4);
    }
}

// @func 0x00ac7f80
// Draws every entry with scale 0.25 when the byte g_181a770[0x209] is set (sub_0ac7ed0 inlined).
// The count is compared signed here (jle / movsxd) [V 0xac7fb3].
void sub_0ac7f80(Unk_CubemapSet* pSet, Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView)
{
    if (!g_181a770[0x209])
        return;
    for (int32_t i = 0; i < (int32_t)pSet->m_numCubemaps; i++)
        sub_0ac7ed0(pSet, pCtx, pView, &pSet->m_entries[i], 0.25f);
}
