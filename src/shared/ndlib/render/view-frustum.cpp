// shared/src/ndlib/render/view-frustum.cpp (TU 1267, 0xad24f0..0xad359c, 10 functions).
// Reconstruction by o55-rnd-1.  Path from the assert strings (unique-cpp-path-string).
//
// Builders of Unk_ViewFrustum plane sets (layout in unk/render.h): the main camera, sun /
// rain / cutscene-sun / local shadow cameras, reflections and an area-of-interest box.
// sub_0ad2930 extends a shadow frustum with the silhouette planes swept along the light
// direction: faces of the 8-corner box facing away from the light are kept, their shared
// edges dropped, and every remaining edge yields a plane through it and the light direction.
//
// Names with image evidence: the Make*ViewFrustum names (assert function names, already in
// the database), m_numPlanes, numPlanes (assert text).  Plane / camera helpers are other TUs.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/level.h"     // g_181a770
#include "unk/msg.h"       // ScopedTempAllocator
#include "unk/render.h"

#define VIEW_FRUSTUM_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/view-frustum.cpp"

// @func 0x00ad24f0 sym=_ZL11sub_0ad24f0PcmPKcz
// @func 0x00ad25b0 sym=_ZL11sub_0ad25b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ad24f0, sub_0ad25b0)

// Corners of each face of the 8-corner box, in edge order (rodata 0x116eff0).
static const uint8_t s_faceCorners[6][4] = {
    { 0, 4, 6, 2 },
    { 1, 3, 7, 5 },
    { 0, 1, 5, 4 },
    { 2, 6, 7, 3 },
    { 0, 2, 3, 1 },
    { 4, 5, 7, 6 },
};

// Face signs (rodata 0x116eea4).
static const float s_boxSigns[2] = { 1.0f, -1.0f };

// 6-byte edge record of sub_0ad2930's stack table.
struct Unk_FrustumEdge
{
    uint16_t m_a;
    uint16_t m_b;
    uint16_t m_removed;
};

// @func 0x00ad26d0
bool MakeMainViewFrustum(Unk_ViewFrustum* pViewFrustum, const Unk_RenderCamera* pCam, float farDist)
{
    pViewFrustum->m_numPlanes = sub_0aa9e70(pCam, &pViewFrustum->m_planes[0], NULL);
    if (sub_0aa97e0(pCam, &pViewFrustum->m_planes[pViewFrustum->m_numPlanes], farDist))
        pViewFrustum->m_numPlanes++;
    sub_0aa9900(pCam, &pViewFrustum->m_planes[pViewFrustum->m_numPlanes], 0.0f);
    pViewFrustum->m_numPlanes++;
    RECON_ASSERT(pViewFrustum->m_numPlanes < 36, "pViewFrustum->m_numPlanes < 36", VIEW_FRUSTUM_FILE,
                 "MakeMainViewFrustum", 0x96);
    return true;
}

// @func 0x00ad2780
bool MakeSunShadowViewFrustum(Unk_ViewFrustum* pViewFrustum, const Unk_RenderCamera* pMainCam,
                              const Unk_RenderCamera* pCam, const Unk_SunLightInfo* pLight)
{
    pViewFrustum->m_numPlanes = 0;
    __m128 dir = UnkR_Normalize(UnkR_Load3(pLight->m_dir));

    Unk_Vec4f corners[8];
    Unk_Vec4f planes[6];
    uint32_t numPlanes = sub_0aa9e70(pCam, planes, NULL);
    RECON_ASSERT(numPlanes == 4, "numPlanes == 4", VIEW_FRUSTUM_FILE, "MakeSunShadowViewFrustum", 0xa5);
    sub_0aa9900(pCam, &planes[4], pMainCam->m_248);
    sub_0aa97e0(pCam, &planes[5], pMainCam->m_24c);

    sub_0aaa6a0(pCam, corners, pMainCam->m_248, pMainCam->m_24c);

    Unk_Vec4f lightDir;
    UnkR_Store(lightDir, _mm_blend_ps(dir, _mm_setzero_ps(), 8));
    sub_0ad2930(pViewFrustum, corners, planes, &lightDir);
    RECON_ASSERT(pViewFrustum->m_numPlanes < 36, "pViewFrustum->m_numPlanes < 36", VIEW_FRUSTUM_FILE,
                 "MakeSunShadowViewFrustum", 0xac);
    return true;
}

// @func 0x00ad2930
// Appends to pViewFrustum: each of the six box planes whose normal points away from pDir
// (sign bit of dot(plane, dir) set), then one plane per silhouette edge of those faces.
void sub_0ad2930(Unk_ViewFrustum* pViewFrustum, const Unk_Vec4f* pCorners, const Unk_Vec4f* pPlanes,
                 const Unk_Vec4f* pDir)
{
    Unk_FrustumEdge edges[36];   // size from the frame (0xd8 bytes) [V]
    uint32_t numEdges = 0;

    for (uint32_t i = 0; i < 6; ++i) {
        __m128 plane = UnkR_Load(pPlanes[i]);
        if (_mm_movemask_ps(UnkV_Dot3(plane, UnkR_Load(*pDir))) != 0) {
            UnkR_Store(pViewFrustum->m_planes[pViewFrustum->m_numPlanes++], plane);
            const uint8_t* c = s_faceCorners[i];
            edges[numEdges + 0].m_a = c[0];
            edges[numEdges + 0].m_b = c[1];
            edges[numEdges + 0].m_removed = 0;
            edges[numEdges + 1].m_a = c[1];
            edges[numEdges + 1].m_b = c[2];
            edges[numEdges + 1].m_removed = 0;
            edges[numEdges + 2].m_a = c[2];
            edges[numEdges + 2].m_b = c[3];
            edges[numEdges + 2].m_removed = 0;
            edges[numEdges + 3].m_a = c[3];
            edges[numEdges + 3].m_b = c[0];
            edges[numEdges + 3].m_removed = 0;
            numEdges += 4;
        }
    }

    if (numEdges == 0)
        return;

    // Drop duplicated edges, and both copies of an edge shared by two kept faces.
    for (uint32_t i = 0; i < numEdges - 1; ++i) {
        if (edges[i].m_removed != 0)
            continue;
        bool shared = false;
        for (uint32_t j = i + 1; j < numEdges; ++j) {
            if (edges[i].m_b == edges[j].m_b && edges[i].m_a == edges[j].m_a) {
                edges[j].m_removed = 1;
            } else if (edges[i].m_b == edges[j].m_a && edges[i].m_a == edges[j].m_b) {
                shared = true;
                edges[j].m_removed = 1;
            }
        }
        if (shared)
            edges[i].m_removed = 1;
    }

    for (uint32_t i = 0; i < numEdges; ++i) {
        if (edges[i].m_removed != 0)
            continue;
        __m128 pb = UnkR_Load(pCorners[edges[i].m_b]);
        __m128 pa = UnkR_Load(pCorners[edges[i].m_a]);
        __m128 diff = _mm_sub_ps(pb, pa);
        __m128 len = UnkV_SafeSqrt(UnkV_Dot3(diff, diff));
        __m128 swept = _mm_sub_ps(pa, _mm_mul_ps(len, UnkR_Load(*pDir)));
        UnkR_Store(pViewFrustum->m_planes[pViewFrustum->m_numPlanes++], UnkR_MakePlane(pb, pa, swept));
    }
}

// @func 0x00ad2c90
bool MakeRainShadowViewFrustum(Unk_ViewFrustum* pViewFrustum, const Unk_RenderCamera* pMainCam,
                               const Unk_RenderCamera* pCam, const Unk_Vec4f* pDir)
{
    pViewFrustum->m_numPlanes = 0;

    Unk_Vec4f corners[8];
    Unk_Vec4f planes[6];
    uint32_t numPlanes = sub_0aa9e70(pCam, planes, NULL);
    RECON_ASSERT(numPlanes == 4, "numPlanes == 4", VIEW_FRUSTUM_FILE, "MakeRainShadowViewFrustum", 0xb8);
    sub_0aa9900(pCam, &planes[4], pMainCam->m_248);
    sub_0aa97e0(pCam, &planes[5], pMainCam->m_24c);

    sub_0aaa6a0(pCam, corners, pMainCam->m_248, pMainCam->m_24c);

    sub_0ad2930(pViewFrustum, corners, planes, pDir);
    RECON_ASSERT(pViewFrustum->m_numPlanes < 36, "pViewFrustum->m_numPlanes < 36", VIEW_FRUSTUM_FILE,
                 "MakeRainShadowViewFrustum", 0xbf);
    return true;
}

// @func 0x00ad2db0
// The second argument is never read [V].
bool MakeCutsceneSunShadowViewFrustum(Unk_ViewFrustum* pViewFrustum, const void* pUnused,
                                      const Unk_Vec4f* pCorners, const Unk_SunLightInfo* pLight)
{
    (void)pUnused;
    pViewFrustum->m_numPlanes = 0;
    __m128 dir = UnkR_Normalize(UnkR_Load3(pLight->m_dir));

    Unk_Vec4f planes[6];
    UnkR_Store(planes[0], UnkR_MakePlane(UnkR_Load(pCorners[4]), UnkR_Load(pCorners[0]), UnkR_Load(pCorners[6])));
    UnkR_Store(planes[1], UnkR_MakePlane(UnkR_Load(pCorners[5]), UnkR_Load(pCorners[7]), UnkR_Load(pCorners[1])));
    UnkR_Store(planes[2], UnkR_MakePlane(UnkR_Load(pCorners[4]), UnkR_Load(pCorners[5]), UnkR_Load(pCorners[0])));
    UnkR_Store(planes[3], UnkR_MakePlane(UnkR_Load(pCorners[6]), UnkR_Load(pCorners[2]), UnkR_Load(pCorners[7])));
    UnkR_Store(planes[4], UnkR_MakePlane(UnkR_Load(pCorners[0]), UnkR_Load(pCorners[1]), UnkR_Load(pCorners[2])));
    UnkR_Store(planes[5], UnkR_MakePlane(UnkR_Load(pCorners[5]), UnkR_Load(pCorners[4]), UnkR_Load(pCorners[6])));

    Unk_Vec4f lightDir;
    UnkR_Store(lightDir, _mm_blend_ps(dir, _mm_setzero_ps(), 8));
    sub_0ad2930(pViewFrustum, pCorners, planes, &lightDir);
    RECON_ASSERT(pViewFrustum->m_numPlanes < 36, "pViewFrustum->m_numPlanes < 36", VIEW_FRUSTUM_FILE,
                 "MakeCutsceneSunShadowViewFrustum", 0xd5);
    return true;
}

// @func 0x00ad32b0
// The returned value is true unless the g_181a770 +0x174 path runs sub_0b98b60.
bool MakeLocalShadowViewFrustum(Unk_ViewFrustum* pViewFrustum, const Unk_RenderCamera* pCam,
                                const Unk_RenderCamera* pRangeCam, const Unk_LocalShadowInfo* pInfo)
{
    sub_0aa9900(pCam, &pViewFrustum->m_planes[0], 0.0f);
    sub_0aa97e0(pCam, &pViewFrustum->m_planes[1], 0.0f);
    sub_0aa9e70(pCam, &pViewFrustum->m_planes[2], NULL);
    pViewFrustum->m_numPlanes = 6;

    bool result = true;
    if (g_181a770[0x174] != 0) {
        {
            ScopedTempAllocator alloc("", 0, "");
            uint8_t* pWork = new uint8_t[0x1610];
            float farDist = (pInfo->m_0f8 > pInfo->m_3d0) ? pInfo->m_0f8 : pInfo->m_3d0;
            if (0.0f < pRangeCam->m_24c)
                farDist = (pRangeCam->m_24c < farDist) ? pRangeCam->m_24c : farDist;
            sub_0aaa6a0(pRangeCam, (Unk_Vec4f*)pWork, pRangeCam->m_248, farDist);
            result = sub_0b98b60(pViewFrustum, pCam, pWork, 0);
        }
        RECON_ASSERT(pViewFrustum->m_numPlanes < 36, "pViewFrustum->m_numPlanes < 36", VIEW_FRUSTUM_FILE,
                     "MakeLocalShadowViewFrustum", 0x10a);
    }
    return result;
}

// @func 0x00ad33f0
bool MakeReflectionViewFrustum(Unk_ViewFrustum* pViewFrustum, const Unk_RenderCamera* pCam,
                               const Unk_Vec4f* pPlane)
{
    pViewFrustum->m_numPlanes = sub_0aa9e70(pCam, &pViewFrustum->m_planes[0], NULL);
    if (sub_0aa97e0(pCam, &pViewFrustum->m_planes[pViewFrustum->m_numPlanes], 0.0f))
        pViewFrustum->m_numPlanes++;
    sub_0aa9900(pCam, &pViewFrustum->m_planes[pViewFrustum->m_numPlanes], 0.0f);
    pViewFrustum->m_numPlanes++;
    pViewFrustum->m_planes[pViewFrustum->m_numPlanes++] = *pPlane;
    if (pCam->m_274 != 0)
        pViewFrustum->m_numPlanes += sub_0aa9a10(pCam, &pViewFrustum->m_planes[pViewFrustum->m_numPlanes]);
    RECON_ASSERT(pViewFrustum->m_numPlanes < 36, "pViewFrustum->m_numPlanes < 36", VIEW_FRUSTUM_FILE,
                 "MakeReflectionViewFrustum", 0x120);
    return true;
}

// @func 0x00ad34d0
// Six planes of the axis-aligned cube with centre pBox xyz and half size pBox w (caller
// sub_0ab1140 in scene-view.cpp passes its area of interest).
bool sub_0ad34d0(Unk_ViewFrustum* pViewFrustum, const Unk_Vec4f* pBox)
{
    pViewFrustum->m_numPlanes = 0;
    for (uint32_t i = 0; i < 6; ++i) {
        const uint32_t axis = i >> 1;
        const float s = s_boxSigns[i & 1];
        __m128 n = _mm_setr_ps((axis == 0) ? s : 0.0f, (axis == 1) ? s : 0.0f, (axis == 2) ? s : 0.0f,
                               (axis == 1) ? s : 0.0f);   // INFERRED: w lane unused (filled with y)
        __m128 box = UnkR_Load(*pBox);
        __m128 p = _mm_sub_ps(box, _mm_mul_ps(n, UnkV_Splat3(box)));
        __m128 d = _mm_sub_ps(_mm_setzero_ps(), UnkV_Dot3(n, p));
        UnkR_Store(pViewFrustum->m_planes[i], _mm_blend_ps(n, d, 8));
    }
    pViewFrustum->m_numPlanes = 6;
    return true;
}
