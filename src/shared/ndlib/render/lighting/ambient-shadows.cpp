// shared/src/ndlib/render/lighting/ambient-shadows.cpp (TU 1310, 0xb25790..0xb27265,
// 25 functions; all reconstructed here).  Reconstruction by o55-rnd-3.  Path from the assert
// strings (unique-cpp-path-string).
//
// Ambient shadow manager: the occluder-list registries (at most 0x40 ambient and 0x40 volume
// occluder lists, each under the manager's spin lock), the deprecated cubemap-occluder entry
// points, GPU resource set-up / release, the 'Ambient Shadows' debug menu, and the zombie list
// (occluder lists kept alive until the frame that last used them is done, then shut down and
// deleted by sub_0b27100 under the static lock g_1961cf0).
//
// sub_0b26220 (occluder upload and constant block) and sub_0b26960 (compute pass) were added
// by o55-rnd-4.  sub_0b26550 (volume pass and blur / copy into set 0x45) and sub_0b26b00 (one
// shadow-volume box) were added by render-34; all 25 functions are now in this file.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"          // Unk_SpinLock idiom
#include "unk/render.h"
#include "unk/startup.h"         // PushAllocator, PopAllocator, Unk_AllocContext, sub_0b3a610
#include "unk/corelib-memory.h"  // sub_0c811e0, sub_0c81070
#include "unk/ndlib-util.h"      // sub_0bedc00, GetCurrentFrameNumber, sub_09b2010
#include "unk/level.h"           // debug menu
#include "unk/game-object.h"     // Shutdown, sub_07eab30
#include "unk/ndlib-fx.h"        // render-target sets of g_17a1290, constant allocator (o55-rnd-4)
#include "unk/ndlib-io.h"        // g_179f820

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/lighting/ambient-shadows.cpp";

// .bss of this TU: warn-once flags of sub_0b25a10 / sub_0b25c30 [V 0xb25a68, 0xb25c88] and
// the lock of the zombie list [V 0xb27045], constructed by sub_0b27250.
static bool         g_1961ce0;
static bool         g_1961ce1;
static Unk_SpinLock g_1961cf0;

// @func 0x00b25790 sym=_ZL11sub_0b25790PcmPKcz
// @func 0x00b25850 sym=_ZL11sub_0b25850PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b25790, sub_0b25850)

// @func 0x00b25970
void sub_0b25970(Unk_AmbientShadows* p)
{
    __sync_lock_test_and_set(&p->m_lock, (int64_t)0);
    p->m_010    = 0;
    p->m_0a0    = 0;
    p->m_0a8[0] = 0;
    p->m_0a8[1] = 0;
    p->m_0c0    = 0;
    p->m_100    = 0;
    p->m_108[0] = 0;
    p->m_108[1] = 0;
    p->m_120    = 0;
    p->m_showOccluders       = false;
    p->m_showInfluenceRadius = false;
    p->m_bilateralWeight     = 1.0f;
    p->m_bilateralOffset     = 0.0f;
    p->m_blurShadows         = false;
    p->m_bilateralUpsampling = true;
    p->m_vs      = NULL;
    p->m_ps      = NULL;
    p->m_200     = NULL;
    p->m_texture = NULL;
    p->m_210     = NULL;
    p->m_218     = NULL;
    p->m_220     = NULL;
    p->m_228     = NULL;
    p->m_230     = NULL;
    p->m_238     = NULL;
    p->m_240     = NULL;
}

// @func 0x00b25a00
void sub_0b25a00(void)
{
}

// @func 0x00b25a10
// Adds pList once (third argument never read); warns once when 0x40 lists are registered.
void sub_0b25a10(Unk_AmbientShadows* p, Unk_GoAmbientOccluders* pList, uint32_t unused)
{
    Unk_SpinLockAcquire(&p->m_lock);
    const uint32_t n = p->m_numOccluders;
    if (n >= 0x40) {
        if (!g_1961ce0) {
            sub_0bedc00("Too many occluders added, ignoring!\n");
            g_1961ce0 = true;
        }
    } else {
        Unk_GoAmbientOccluders** pArr = p->m_occluders;
        uint32_t i;
        for (i = 0; i < n; i++) {
            if (pArr[i] == pList)
                goto unlock;
        }
        p->m_numOccluders = i + 1;
        pArr[i] = pList;
    }
unlock:
    Unk_SpinLockRelease(&p->m_lock);
}

// @func 0x00b25ad0
// Removes pList by moving the last entry into its slot.
void sub_0b25ad0(Unk_AmbientShadows* p, Unk_GoAmbientOccluders* pList)
{
    Unk_SpinLockAcquire(&p->m_lock);
    int32_t index = -1;
    for (uint32_t i = 0; i < p->m_numOccluders; i++) {
        if (p->m_occluders[i] == pList) {
            index = (int32_t)i;
            break;
        }
    }
    if (index != -1)
        p->m_occluders[index] = p->m_occluders[--p->m_numOccluders];
    Unk_SpinLockRelease(&p->m_lock);
}

// @func 0x00b25b70
void AddCubemapAmbientOccludersList(Unk_AmbientShadows* p, void* pList)
{
    RECON_ASSERTF(false, NULL, kFile, "AddCubemapAmbientOccludersList", 0x68,
                  "Cubemap ambient occluders are deprecated!");
}

// @func 0x00b25bd0
void RemoveCubemapAmbientOccludersList(Unk_AmbientShadows* p, void* pList)
{
    RECON_ASSERTF(false, NULL, kFile, "RemoveCubemapAmbientOccludersList", 0x6d,
                  "Cubemap ambient occluders are deprecated!");
}

// @func 0x00b25c30
void sub_0b25c30(Unk_AmbientShadows* p, void* pList, uint32_t unused)
{
    Unk_SpinLockAcquire(&p->m_lock);
    const uint32_t n = p->m_numVolumeOccluders;
    if (n >= 0x40) {
        if (!g_1961ce1) {
            sub_0bedc00("Too many volume occluders added, ignoring!\n");
            g_1961ce1 = true;
        }
    } else {
        void** pArr = p->m_volumeOccluders;
        uint32_t i;
        for (i = 0; i < n; i++) {
            if (pArr[i] == pList)
                goto unlock;
        }
        p->m_numVolumeOccluders = i + 1;
        pArr[i] = pList;
    }
unlock:
    Unk_SpinLockRelease(&p->m_lock);
}

// @func 0x00b25cf0
void sub_0b25cf0(Unk_AmbientShadows* p, void* pList)
{
    Unk_SpinLockAcquire(&p->m_lock);
    int32_t index = -1;
    for (uint32_t i = 0; i < p->m_numVolumeOccluders; i++) {
        if (p->m_volumeOccluders[i] == pList) {
            index = (int32_t)i;
            break;
        }
    }
    if (index != -1)
        p->m_volumeOccluders[index] = p->m_volumeOccluders[--p->m_numVolumeOccluders];
    Unk_SpinLockRelease(&p->m_lock);
}

// @func 0x00b25d90
// GPU resources: a 0x200 x 0x80 texture (format 0x3d [I]) and its view, a 0x200-entry
// structured buffer of 0x40 bytes, two 0x80-byte constant buffers, the two occluder arrays
// (0x40 pointers each, allocation context 0x36) and the shadow-volume shaders.
void sub_0b25d90(Unk_AmbientShadows* p, void* pDevice)
{
    __sync_lock_test_and_set(&p->m_lock, (int64_t)0);
    p->m_numZombiePointerLists = 0;
    p->m_210 = NULL;
    p->m_218 = NULL;
    p->m_228 = NULL;
    p->m_230 = NULL;

    uint32_t texMem = 0xd;
    Unk_TextureDesc2d desc;
    desc.m_00 = 0x200;
    desc.m_02 = 0x80;
    desc.m_04 = 1;
    desc.m_05 = 1;
    desc.m_06 = 0x3d;
    desc.m_07 = 0;
    desc.m_08 = 0x10001;
    desc.m_0c = 8;
    Unk_TextureInitData init;
    init.m_data = g_1528300;
    init.m_08   = 0x200;
    p->m_texture = CreateTextureMap2d(pDevice, &texMem, &desc, &init, NULL);
    p->m_210     = sub_0b406c0(pDevice, p->m_texture, 0x3d);

    uint32_t bufMem = 0xd;
    p->m_218 = sub_0b49580(pDevice, &bufMem, 0x40, 0x200, 4, NULL);
    uint32_t cbMem0 = 0xf;
    p->m_240 = sub_0b49490(pDevice, &cbMem0, 0x80, 7, NULL);
    uint32_t cbMem1 = 0xf;
    p->m_230 = sub_0b49490(pDevice, &cbMem1, 0x80, 4, NULL);

    Unk_AllocContext ctx0;
    ctx0.field_00 = 0x36;
    p->m_occluders    = (Unk_GoAmbientOccluders**)sub_0c811e0(0x200, &ctx0);
    p->m_numOccluders = 0;
    Unk_AllocContext ctx1;
    ctx1.field_00 = 0x36;
    p->m_volumeOccluders    = (void**)sub_0c811e0(0x200, &ctx1);
    p->m_numVolumeOccluders = 0;

    p->m_vs  = sub_0a99dd0(g_178c798, "AmbientShadowVolume_VS");
    p->m_ps  = sub_0a9a030(g_178c798, "AmbientShadowVolume_PS");
    p->m_200 = NULL;
}

// @func 0x00b25f50
void sub_0b25f50(Unk_AmbientShadows* p, Unk_DMenu* pParent)
{
    if (!pParent)
        return;

    Unk_DMenu* pMenu = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pMenu, "Ambient Shadows", 0, 0);

    Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Show Ambient Occluders", &p->m_showOccluders);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Show Occluder Influence Radius", &p->m_showInfluenceRadius);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Blur Shadows", &p->m_blurShadows);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Use Bilateral Upsampling", &p->m_bilateralUpsampling);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)operator new(0xc8);
    sub_0a2b960(it, "Shadow Bilateral Weight", sub_0a2bbd0, 8, "%4.2f", &p->m_bilateralWeight);
    sub_0a2bc70(it, 0.0f, 1000.0f);
    sub_0a2bce0(it, 10.0f, 1.0f);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xc8);
    sub_0a2b960(it, "Shadow Bilateral Offset", sub_0a2bbd0, 8, "%4.2f", &p->m_bilateralOffset);
    sub_0a2bc70(it, -2.0f, 2.0f);
    sub_0a2bce0(it, 0.1f, 0.01f);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2cdc0(it, "Ambient Shadows...", pMenu, NULL, 0);
    sub_0a2dcc0(pParent, it);
}

// @func 0x00b26180
// Releases the GPU objects and two of the arrays.  m_occluders (+0x160) is not freed here.
void sub_0b26180(Unk_AmbientShadows* p)
{
    sub_0b3fbf0(&p->m_texture);
    sub_0b41620(&p->m_210);
    sub_0b41620(&p->m_228);
    sub_0b43570(&p->m_218);
    sub_0b43570(&p->m_230);
    sub_0b43570(&p->m_240);
    if (p->m_190)
        sub_0c81070(p->m_190);
    if (p->m_volumeOccluders)
        sub_0c81070(p->m_volumeOccluders);
}

// @func 0x00b26200
void* sub_0b26200(const Unk_AmbientShadows* p)
{
    return p->m_210;
}

// @func 0x00b26210
void* sub_0b26210(const Unk_AmbientShadows* p)
{
    return p->m_228;
}

// GetWidth(0) / GetHeight(0) of a render target as inlined here: the stored size, or 1 [V 0xb263ed].
static inline uint32_t AmbGetWidth(const Unk_RtTarget* pRt)  { return pRt->m_46 ? pRt->m_46 : 1; }
static inline uint32_t AmbGetHeight(const Unk_RtTarget* pRt) { return pRt->m_48 ? pRt->m_48 : 1; }

// Constant block written by sub_0b26220, 0x80 bytes [V size 0xb263b2].  File-local.
struct Unk_AmbientShadowConsts
{
    uint32_t  m_00;             // +0x00 width of set 69 target 0
    uint32_t  m_04;             // +0x04 height
    uint32_t  m_08;             // +0x08 total occluder count
    uint32_t  m_0c;             // +0x0c width of g_17a1290 + 0x268 / m_00 (16-bit division)
    float     m_10;             // +0x10 proj[3][0]
    float     m_14;             // +0x14 1 / proj[0][0]
    float     m_18;             // +0x18 proj[3][1]
    float     m_1c;             // +0x1c 1 / proj[1][1]
    float     m_20;             // +0x20 proj[2][2]
    float     m_24;             // +0x24 proj[3][2]
    float     m_28;             // +0x28 proj[2][0] / proj[0][0]
    float     m_2c;             // +0x2c proj[2][1] / proj[1][1]
    Unk_Vec4f m_30;             // +0x30 (0.9, 0.2, 0.35, 0)
    Unk_Vec4f m_40[4];          // +0x40 copy of camera m_040
};

// @func 0x00b26220
// Under the manager lock: copies every occluder of pLists into the 0x8000-byte buffer m_218
// (the w components of the first two vectors exchanged), recreates the view m_228 of it, and
// fills the 0x80-byte constant block m_230.  Caller RenderSpecularIbl (0xa89f30).
void sub_0b26220(Unk_AmbientShadows* p, Unk_GfxContext* pCtx, const Unk_AmbientOccluderLists* pLists,
                 const Unk_RenderCamera* pCam)
{
    Unk_SpinLockAcquire(&p->m_lock);
    uint32_t total = 0;
    for (uint32_t i = 0; i < pLists->m_count; i++)
        total += pLists->m_lists[i]->m_count;

    Unk_AmbientOccluderGpu* pBuffer = (Unk_AmbientOccluderGpu*)sub_0b436b0(&p->m_218, 0x8000, &p->m_220);
    Unk_AmbientOccluderGpu* pOut = pBuffer;
    for (uint32_t i = 0; i < pLists->m_count; i++) {
        const Unk_AmbientOccluderList* pList = pLists->m_lists[i];
        for (uint32_t j = 0; j < pList->m_count; j++) {
            const Unk_AmbientOccluderGpu* pIn = &pList->m_data[j];
            __m128 v0 = _mm_loadu_ps(pIn->m[0].m);
            __m128 v1 = _mm_loadu_ps(pIn->m[1].m);
            for (int k = 0; k < 4; k++)   // element copy, 16 bytes at a time [V 0xb2631c..0xb26348]
                _mm_storeu_ps(pOut->m[k].m, _mm_loadu_ps(pIn->m[k].m));
            _mm_storeu_ps(pOut->m[0].m, _mm_blend_ps(v0, v1, 8));
            _mm_storeu_ps(pOut->m[1].m, _mm_blend_ps(v1, v0, 8));
            pOut++;
        }
    }
    sub_0b437d0(&p->m_218, pCtx, pBuffer, 0x8000);
    sub_0b41620(&p->m_228);
    p->m_228 = sub_0b43970(sub_0b3a610(), p->m_220, 0);

    Unk_AmbientShadowConsts* pConsts =
        (Unk_AmbientShadowConsts*)sub_0b436b0(&p->m_230, 0x80, &p->m_238);
    const Unk_RtTarget* pRt = UnkR_TargetSet(69).m_targets[0];   // g_17a1290 + 0x5de8
    // g_17a1290 + 0x268: render target with the Unk_RtTarget layout (the 0x58-byte preset 7) [V 0xb26412].
    const Unk_RtTarget* pPreset = (const Unk_RtTarget*)(g_17a1290 + 0x268);
    uint16_t width = (uint16_t)AmbGetWidth(pRt);
    pConsts->m_00 = AmbGetWidth(pRt);
    pConsts->m_04 = AmbGetHeight(pRt);
    pConsts->m_08 = total;
    pConsts->m_0c = (uint16_t)((uint16_t)AmbGetWidth(pPreset) / width);
    const float* pProj = (const float*)&pCam->m_080;
    __m128 row3 = _mm_loadu_ps(pProj + 12);
    float  i00  = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(pProj[0])));
    pConsts->m_10 = _mm_cvtss_f32(row3);
    pConsts->m_14 = i00;
    pConsts->m_18 = _mm_cvtss_f32(_mm_permute_ps(row3, 0x55));
    float  i11  = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(pProj[5])));
    pConsts->m_1c = i11;
    __m128 row2 = _mm_loadu_ps(pProj + 8);
    pConsts->m_20 = _mm_cvtss_f32(_mm_permute_ps(row2, 0xaa));
    pConsts->m_24 = _mm_cvtss_f32(_mm_permute_ps(row3, 0xaa));
    pConsts->m_28 = _mm_cvtss_f32(row2) * i00;
    pConsts->m_2c = _mm_cvtss_f32(_mm_movehdup_ps(row2)) * i11;
    _mm_storeu_ps(pConsts->m_30.m, _mm_setr_ps(0.9f, 0.2f, 0.35f, 0.0f));
    const float* pView = (const float*)&pCam->m_040;
    for (int i = 0; i < 4; i++)
        _mm_storeu_ps(pConsts->m_40[i].m, _mm_loadu_ps(pView + 4 * i));
    sub_0b437d0(&p->m_230, pCtx, pConsts, 0x80);
    Unk_SpinLockRelease(&p->m_lock);
}

// @func 0x00b26530
void sub_0b26530(void)
{
}

// @func 0x00b26540
void sub_0b26540(void)
{
}

// Row vector a times the matrix m: ((a.x m0 + a.y m1) + a.z m2) + a.w m3 [V 0xb26ccd..0xb26d05].
static inline __m128 AmbMulRow(__m128 a, const __m128* m)
{
    __m128 r = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(a, 0x00), m[0]), _mm_mul_ps(_mm_permute_ps(a, 0x55), m[1]));
    r = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(a, 0xaa), m[2]), r);
    return _mm_add_ps(_mm_mul_ps(_mm_permute_ps(a, 0xff), m[3]), r);
}

// Binds every target of set `id` with sub_0b309c0 (count re-read after each call) [V 0xb266ad].
static inline void AmbBindTargetSet(Unk_GfxContext* pCtx, uint32_t id)
{
    for (uint32_t i = 0; i < UnkR_TargetSet(id).m_count; i++) {
        Unk_RtTarget* pRt = UnkR_TargetSet(id).m_targets[i];
        if (pRt)
            sub_0b309c0(pCtx, pRt->m_20, i, 0);
    }
}

// @func 0x00b26550
// Render pass (caller RenderSpecularIbl, 0xa89f30, with the same frame block and camera as
// sub_0b26220): compute pass sub_0b26960, then into target set 0x44 one box (sub_0b26b00) per
// shadow volume of the frame's lists, then the result into set 0x45: blurred (technique 0x69,
// constants 1 / width of set 69 target 0) when m_blurShadows, else copied (technique 0).
void sub_0b26550(Unk_AmbientShadows* p, Unk_GfxContext* pCtx, const void* pFrame, const void* a)
{
    const Unk_AmbientShadowVolumeLists* pLists = (const Unk_AmbientShadowVolumeLists*)pFrame;
    const Unk_RenderCamera* pCam = (const Unk_RenderCamera*)a;
    sub_0b26960(p, pCtx);
    void* pBlend = RequestBlendState(g_1a51360, false, true, 8, 0, 0, 0, 0, 0, 0x22222222);
    sub_0abd6e0(g_17a1290, pCtx, 0x44, 0, 0, false);
    sub_0b4b840(pCtx, pBlend, NULL, NULL, 0xff);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[4]);
    sub_0b2ecb0(pCtx, g_180cb98, 1);
    sub_0b30590(pCtx);
    for (uint32_t i = 0; i < pLists->m_count; i++) {
        const Unk_AmbientShadowVolumeList* pList = pLists->m_lists[i];
        for (uint32_t j = 0; j < pList->m_count; j++)
            sub_0b26b00(p, pCtx, pCam, &pList->m_data[j]);
    }
    AmbBindTargetSet(pCtx, 68);

    if (p->m_blurShadows) {
        sub_0a869f0(pCtx);
        sub_0abd6e0(g_17a1290, pCtx, 0x45, 0, 0, false);
        sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
        sub_0b4b980(pCtx, g_179fb98.m_108[0]);
        sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
        const Unk_RtTarget* pRt = UnkR_TargetSet(69).m_targets[0];
        void* tex = *(void**)(g_17a1290 + 0x1608);
        void* alloc = *(void**)(g_1a75f30 + 0x688);   // constant allocator [V 0xb2677e]
        void* gpu = NULL;
        float* pConsts = (float*)sub_0b436b0(&alloc, 0x10, &gpu);
        float inv = 1.0f / (float)AmbGetWidth(pRt);
        _mm_storeu_ps(pConsts, _mm_setr_ps(inv, inv, 0.0f, 0.0f));
        void* alloc2 = *(void**)(g_1a75f30 + 0x688);  // re-read into a second local [V 0xb26879]
        sub_0b437d0(&alloc2, pCtx, pConsts, 0x10);
        void* cb = gpu;
        SetVsConstantBuffers(pCtx, 2, 1, &cb);
        SetPsConstantBuffers(pCtx, 2, 1, &cb);
        SetPsTextures(pCtx, 0, 1, &tex);
        sub_0b90ea0(g_1a79368, pCtx, 0x69, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    } else {
        sub_0abd6e0(g_17a1290, pCtx, 0x45, 0, 0, false);
        sub_0a869f0(pCtx);
        sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
        sub_0b4b980(pCtx, g_179fb98.m_108[0]);
        sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
        void* tex = *(void**)(g_17a1290 + 0x1608);
        SetPsTextures(pCtx, 0, 1, &tex);
        sub_0b90ea0(g_1a79368, pCtx, 0, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    }
    AmbBindTargetSet(pCtx, 69);
}

// @func 0x00b26960
// Compute pass (caller sub_0b26550): four inputs (g_17a1290 + 0x270, + 0x3f10, m_210, m_228),
// output set 68 target 0 (+0x30), constants m_238, groups of 16 x 16 over set 69 target 0.
// The shader is g_1a75f30 + 0x2b8 when g_179f820.field_60 > 1, else + 0x2c0.
void sub_0b26960(const Unk_AmbientShadows* p, Unk_GfxContext* pCtx)
{
    void* views[4];
    views[0] = *(void**)(g_17a1290 + 0x270);   // texture of the target at + 0x268 [V]
    views[1] = *(void**)(g_17a1290 + 0x3f10);
    views[2] = p->m_210;
    views[3] = p->m_228;
    // UNRESOLVED: the store is repeated for field_60 <= 1 with the value already loaded from
    // the same address [V 0xb269b4]; the two source expressions are not recoverable.
    if (g_179f820.field_60 <= 1)
        views[1] = *(void**)(g_17a1290 + 0x3f10);
    void* uav = *(void**)((uint8_t*)UnkR_TargetSet(68).m_targets[0] + 0x30);   // g_17a1290 + 0x5d98, +0x30 [V]
    void* sampler = g_179fb98.m_000[0];
    void* cb = p->m_238;
    const Unk_RtTarget* pRt = UnkR_TargetSet(69).m_targets[0];
    uint16_t width  = pRt->m_46;
    uint16_t height = pRt->m_48;
    sub_0b30860(pCtx);
    sub_0b327b0(pCtx, ((void**)g_1a75f30)[g_179f820.field_60 > 1 ? 0x57 : 0x58]);
    sub_0b32210(pCtx, 0, 4, views);
    sub_0b322f0(pCtx, 0, 1, &uav, NULL);
    sub_0b32030(pCtx, 0, 1, &sampler);
    sub_0b31df0(pCtx, 0, 1, &cb);
    // (GetWidth(0) + 15) / 16 with GetWidth(0) = width, or 1 when 0 [V 0xb26a88].
    sub_0b30400(pCtx, ((width ? width : 1) + 15) / 16, ((height ? height : 1) + 15) / 16, 1, g_180cb98);
    void* nullUav = NULL;
    void* nullViews[3] = {};
    sub_0b32210(pCtx, 0, 3, nullViews);
    sub_0b32230(pCtx, 0, 1, &nullUav);
    sub_0b30870(pCtx);
}

// @func 0x00b26b00
// One shadow volume (caller sub_0b26550).  V = S * R, with R the volume's rows (axes 0..2 with w
// cleared, origin with w = 1) and S = diag(scale.x, scale.y, scale.z, 1).  Constants m_240 hold
// inverse(camera m_0c0) * inverse(V) and R; the box is drawn with the transform V * m_0c0,
// technique m_vs/m_ps/m_200 and the colour (0, 1, 0, 0.33).
void sub_0b26b00(Unk_AmbientShadows* p, Unk_GfxContext* pCtx, const Unk_RenderCamera* pCam,
                 const Unk_AmbientShadowVolume* pVolume)
{
    Unk_Mat44 cam = pCam->m_0c0;
    Unk_Mat44 invCam = sub_0cd0c90(cam);

    const __m128 zero = _mm_setzero_ps();
    __m128 rows[4];
    rows[0] = _mm_blend_ps(zero, UnkR_Load(pVolume->m_axes[0]), 7);
    rows[1] = _mm_blend_ps(zero, UnkR_Load(pVolume->m_axes[1]), 7);
    rows[2] = _mm_blend_ps(zero, UnkR_Load(pVolume->m_axes[2]), 7);
    rows[3] = _mm_blend_ps(UnkR_Load(pVolume->m_00), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    const __m128 scale = UnkR_Load(pVolume->m_60);
    Unk_Mat44 vol;
    vol.row[0].m = AmbMulRow(_mm_setr_ps(_mm_cvtss_f32(scale), 0.0f, 0.0f, 0.0f), rows);
    vol.row[1].m = AmbMulRow(_mm_setr_ps(0.0f, _mm_cvtss_f32(_mm_permute_ps(scale, 0x55)), 0.0f, 0.0f), rows);
    vol.row[2].m = AmbMulRow(_mm_setr_ps(0.0f, 0.0f, _mm_cvtss_f32(_mm_permute_ps(scale, 0xaa)), 0.0f), rows);
    vol.row[3].m = AmbMulRow(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), rows);
    Unk_Mat44 invVol = sub_0cd0c90(vol);

    void* gpu = NULL;
    Unk_Vec4f* pConsts = (Unk_Vec4f*)sub_0b436b0(&p->m_240, 0x80, &gpu);
    const __m128 iv[4] = { invVol.row[0].m, invVol.row[1].m, invVol.row[2].m, invVol.row[3].m };
    for (int i = 0; i < 4; i++)
        UnkR_Store(pConsts[i], AmbMulRow(invCam.row[i].m, iv));
    for (int i = 0; i < 4; i++)
        UnkR_Store(pConsts[4 + i], rows[i]);
    sub_0b437d0(&p->m_240, pCtx, pConsts, 0x80);

    void* views[4];
    views[0] = *(void**)(g_17a1290 + 0x270);
    views[1] = *(void**)(g_17a1290 + 0x3f10);
    views[2] = p->m_210;
    views[3] = pVolume->m_88;
    // UNRESOLVED: the same repeated store as in sub_0b26960 [V 0xb26e38].
    if (g_179f820.field_60 <= 1)
        views[1] = *(void**)(g_17a1290 + 0x3f10);
    void* sampler = g_179fb98.m_000[0];
    void* cbs[2];
    cbs[0] = p->m_238;
    cbs[1] = gpu;
    SetPsTextures(pCtx, 0, 4, views);
    SetPsSamplers(pCtx, 0, 1, &sampler);
    SetPsConstantBuffers(pCtx, 1, 2, cbs);

    const __m128 c[4] = { cam.row[0].m, cam.row[1].m, cam.row[2].m, cam.row[3].m };
    Unk_Mat44 xform;
    for (int i = 0; i < 4; i++)
        xform.row[i].m = AmbMulRow(vol.row[i].m, c);
    Unk_Vec4f color;
    UnkR_Store(color, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.33f));
    sub_0b91560((Unk_PostShape*)g_1a79368, pCtx, (const Unk_PostTechnique*)&p->m_vs, &xform, &color);
}

// @func 0x00b27020
void AddOccludersListToZombieList(Unk_AmbientShadows* p, Unk_GoAmbientOccluders* pList)
{
    Unk_SpinLockAcquire(&g_1961cf0.m_word);
    RECON_ASSERT(p->m_numZombiePointerLists < 500,
                 "m_numZombiePointerLists < kMaxNumZombieOccluderPointers", kFile,
                 "AddOccludersListToZombieList", 0x261);
    p->m_zombieFrame[p->m_numZombiePointerLists] = GetCurrentFrameNumber();
    p->m_zombieLists[p->m_numZombiePointerLists] = pList;
    p->m_numZombiePointerLists++;
    Unk_SpinLockRelease(&g_1961cf0.m_word);
}

// @func 0x00b27100
// Shuts down and deletes every zombie list whose frame sub_09b2010 reports, replacing it with
// the last entry (allocation context 0x2f).
void sub_0b27100(Unk_AmbientShadows* p)
{
    Unk_SpinLockAcquire(&g_1961cf0.m_word);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x2f;
    PushAllocator(&ctx, "", 0, "");
    for (int32_t i = 0; i < p->m_numZombiePointerLists; i++) {
        if (sub_09b2010(p->m_zombieFrame[i])) {
            if (p->m_zombieLists[i]) {
                Shutdown(p->m_zombieLists[i]);
                Unk_GoAmbientOccluders* pList = p->m_zombieLists[i];
                if (pList) {
                    sub_07eab30(pList);
                    operator delete(pList);
                }
            }
            p->m_zombieLists[i] = p->m_zombieLists[p->m_numZombiePointerLists - 1];
            p->m_zombieFrame[i] = p->m_zombieFrame[p->m_numZombiePointerLists - 1];
            i--;
            p->m_numZombiePointerLists--;
        }
    }
    PopAllocator();
    Unk_SpinLockRelease(&g_1961cf0.m_word);
}

// @func 0x00b27240
void sub_0b27240(Unk_AmbientShadows* p)
{
    sub_0b27100(p);
}

// @func 0x00b27250
// Static initialiser of the zombie-list lock.
void sub_0b27250(void)
{
    __sync_lock_test_and_set(&g_1961cf0.m_word, (int64_t)0);
    g_1961cf0.field_10 = 0;
}
