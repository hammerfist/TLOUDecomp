// shared/src/ndlib/render/lighting/ambient-shadows.cpp (TU 1310, 0xb25790..0xb27265,
// 25 functions; 21 reconstructed here).  Reconstruction by o55-rnd-3.  Path from the assert
// strings (unique-cpp-path-string).
//
// Ambient shadow manager: the occluder-list registries (at most 0x40 ambient and 0x40 volume
// occluder lists, each under the manager's spin lock), the deprecated cubemap-occluder entry
// points, GPU resource set-up / release, the 'Ambient Shadows' debug menu, and the zombie list
// (occluder lists kept alive until the frame that last used them is done, then shut down and
// deleted by sub_0b27100 under the static lock g_1961cf0).
//
// Not reconstructed in this batch (claims released): sub_0b26220 (775 bytes), sub_0b26550
// (1036), sub_0b26960 (416) and sub_0b26b00 (1308), the render passes; they call ndgi /
// Gnm wrappers (sub_0b43970, sub_0b30400.., sub_0b91560, sub_0cd0c90, ...) that have no
// declarations yet, and some of their binding helpers are only declared in unk/ndlib-fx.h,
// which cannot be included together with unk/render.h (g_179fb98 conflict).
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

// @func 0x00b26530
void sub_0b26530(void)
{
}

// @func 0x00b26540
void sub_0b26540(void)
{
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
