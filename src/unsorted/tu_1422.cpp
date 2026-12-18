// TU 1422 (0xc19b60..0xc1a948, 35 functions).  No source-path string: the TU holds the per-TU
// helper pair and small members of the water manager (g_1a999a0, Unk_WaterMgr in
// unk/ndlib-water.h) called from the water script natives of gamelib nd-script-funcs.cpp
// (set-water-state, get-water-offset, set-water-waves-amplitude, ...) and from render code.  It sits
// after ndlib/water/water-mgr.cpp (TU 1420), so it is an ndlib water-area TU of unknown name.
// Reconstruction by o55-ndanim-16.
//
// Bodies are kept in the intrusive list at manager +0x108 (m_used); the lookups walk it from
// m_used.m_next back to the sentinel.  Every caller passes &g_1a999a0, so the functions take the
// manager as void* like the TU 1416 query functions.  Roles [I]; offsets [V] in the header.
//
// sub_0c1a240 (Havok background bodies of a unit) by render-100.
#include <stddef.h>
#include <stdint.h>
#include <math.h>                 // _FSin

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"      // Locator, UnkQ_Rotate, UnkQ_Mul
#include "unk/level.h"            // Level, Unk_LevelFrame
#include "unk/ndphys.h"           // Unk_HavokBackgroundData, sub_0934130, sub_090b4b0
#include "unk/startup.h"          // sub_0c6acc0
#include "unk/ndlib-fx.h"         // sub_0c1a240
#include "unk/ndlib-water.h"

// @func 0x00c19b60 sym=_ZL11sub_0c19b60PcmPKcz
// @func 0x00c19c20 sym=_ZL11sub_0c19c20PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c19b60, sub_0c19c20)

// @func 0x00c19d40
// First body whose m_1c equals id, or NULL.
Unk_WaterBody* sub_0c19d40(void* pWaterMgr, int32_t id)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    for (Unk_WaterListLink* p = pMgr->m_used.m_next; p != &pMgr->m_used; p = p->m_next)
    {
        Unk_WaterBody* pBody = static_cast<Unk_WaterBody*>(p);
        if (pBody->m_1c == (uint32_t)id)
            return pBody;
    }
    return NULL;
}

// @func 0x00c19d80
// First body whose m_20 equals id, or NULL.
Unk_WaterBody* sub_0c19d80(void* pWaterMgr, int32_t id)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    // Q14: a guarded bottom-tested loop; the image tests the empty list once and keeps the
    // found and not-found exits apart [V 0xc19d93, 0xc19dae].
    Unk_WaterListLink* p = pMgr->m_used.m_next;
    if (p == &pMgr->m_used)
        return NULL;
    do
    {
        Unk_WaterBody* pBody = static_cast<Unk_WaterBody*>(p);
        if (pBody->m_20 == (uint32_t)id)
            return pBody;
        p = p->m_next;
    } while (p != &pMgr->m_used);
    return NULL;
}

// @func 0x00c19dc0
// Looks up both ids over the whole list (the last match wins) and reports whether both exist.
bool sub_0c19dc0(void* pWaterMgr, uint32_t idA, uint32_t idB, Unk_WaterBody** ppA, Unk_WaterBody** ppB)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    *ppA = NULL;
    *ppB = NULL;
    for (Unk_WaterListLink* p = pMgr->m_used.m_next; p != &pMgr->m_used; p = p->m_next)
    {
        Unk_WaterBody* pBody = static_cast<Unk_WaterBody*>(p);
        if (pBody->m_1c == idA)
            *ppA = pBody;
        if (pBody->m_1c == idB)
            *ppB = pBody;
    }
    return *ppA != NULL && *ppB != NULL;
}

// @func 0x00c19e10
// Finds the body whose m_30 equals id30 and returns its m_1c through pId.
bool sub_0c19e10(void* pWaterMgr, uint32_t id30, uint32_t* pId)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    for (Unk_WaterListLink* p = pMgr->m_used.m_next; p != &pMgr->m_used; p = p->m_next)
    {
        Unk_WaterBody* pBody = static_cast<Unk_WaterBody*>(p);
        if (pBody->m_30 == id30)
        {
            *pId = pBody->m_1c;
            return true;
        }
    }
    return false;
}

// Shared by sub_0c19e40 and sub_0c19eb0: switches a body on or off; m_1c0..m_1d7 is cleared when
// m_1c0[0] is zero.  INFERRED: an inline helper (both copies are identical in the image).
static inline void SetBodyOn(Unk_WaterBody* pBody, bool on)
{
    if (pBody->m_2c != on)
    {
        pBody->m_2c = on;
        if (pBody->m_1c0[0] == 0)
        {
            pBody->m_1c0[0] = 0;
            pBody->m_1c0[1] = 0;
            pBody->m_1d0 = 0;
        }
    }
}

// @func 0x00c19e40
// Switches every body added by pLevel.
void sub_0c19e40(void* pWaterMgr, const Unk_WaterLevelRes* pLevel, bool on)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    for (Unk_WaterListLink* p = pMgr->m_used.m_next; p != &pMgr->m_used; p = p->m_next)
    {
        Unk_WaterBody* pBody = static_cast<Unk_WaterBody*>(p);
        if (pBody->m_40 == pLevel)
            SetBodyOn(pBody, on);
    }
}

// @func 0x00c19eb0
void sub_0c19eb0(void* pWaterMgr, uint32_t id, bool on)
{
    Unk_WaterBody* pBody = sub_0c19d40(pWaterMgr, id);
    if (pBody != NULL)
        SetBodyOn(pBody, on);
}

// Shared by sub_0c19f10 and sub_0c19fa0 (identical in the image).  INFERRED inline helper.
static inline void SetParameterId(Unk_WaterMgr* pMgr, uint32_t unit, uint32_t paramId)
{
    Unk_WaterBody* pBody = sub_0c19d40(pMgr, unit);
    if (pBody != NULL)
    {
        pBody->m_30 = paramId;
        pBody->m_130[1] = true;
        pBody->m_158 = paramId;
        if (pBody->m_138 == paramId)
        {
            pBody->m_130[1] = false;
            pBody->m_158 = 0;
        }
        pMgr->m_35d0 = false;
        Unk_WaterCell32* pA = pMgr->m_35e8;
        if (pA != NULL)
        {
            Unk_WaterCell32* pB = pMgr->m_35f0;
            if (pB != NULL)
            {
                for (int i = 0; i < 0x1000; i++)
                {
                    pA[i].m_00 = _mm_setzero_ps();
                    pB[i].m_00 = _mm_setzero_ps();
                }
            }
        }
    }
}

// @func 0x00c19f10
void sub_0c19f10(void* pWaterMgr, uint32_t unit, uint32_t paramId)
{
    SetParameterId((Unk_WaterMgr*)pWaterMgr, unit, paramId);
}

// @func 0x00c19fa0
void sub_0c19fa0(void* pWaterMgr, uint32_t unit, uint32_t paramId)
{
    SetParameterId((Unk_WaterMgr*)pWaterMgr, unit, paramId);
}

// @func 0x00c1a030
bool sub_0c1a030(void* pWaterMgr, int32_t id)
{
    Unk_WaterBody* pBody = sub_0c19d40(pWaterMgr, id);
    if (pBody == NULL)
        return false;
    return pBody->m_2c;
}

// @func 0x00c1a080
// First enabled body whose mesh x/z bounds contain the point (x = pPos[0], z = pPos[2]).
Unk_WaterBody* sub_0c1a080(void* pWaterMgr, const float* pPos)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    for (Unk_WaterListLink* p = pMgr->m_used.m_next; p != &pMgr->m_used; p = p->m_next)
    {
        Unk_WaterBody* pBody = static_cast<Unk_WaterBody*>(p);
        if (pBody->m_2c)
        {
            const Unk_WaterMeshDesc* pMesh = pBody->m_50;
            if (pPos[0] >= pMesh->m_30[0] && pPos[2] >= pMesh->m_30[2] &&
                pMesh->m_3c[0] >= pPos[0] && pMesh->m_3c[2] >= pPos[2])
                return pBody;
        }
    }
    return NULL;
}

// Q14: Snapshot the whole source before updating the XY pair and then Z.
static void SetBodyOffset(Unk_WaterBody* pBody, const Unk_Vec3* pOffset)
{
    const Unk_Vec3 offset = *pOffset;
    __builtin_memcpy(&pBody->m_f0, &offset, offsetof(Unk_Vec3, z));
    __builtin_memcpy(&pBody->m_f0.z, &offset.z, sizeof(offset.z));
}

// @func 0x00c1a0e0
void sub_0c1a0e0(void* pWaterMgr, int32_t id, const Unk_Vec3* pOffset)
{
    Unk_WaterBody* pBody = sub_0c19d40(pWaterMgr, id);
    if (pBody != NULL)
        SetBodyOffset(pBody, pOffset);
}

// @func 0x00c1a120
void sub_0c1a120(void* pWaterMgr, Unk_WaterBody* pBody, const Unk_Vec3* pOffset)
{
    (void)pWaterMgr;
    if (pBody != NULL)
        SetBodyOffset(pBody, pOffset);
}

// @func 0x00c1a140
Unk_Vec3 sub_0c1a140(void* pWaterMgr, int32_t id)
{
    Unk_Vec3 r = { 0.0f, 0.0f, 0.0f };
    Unk_WaterBody* pBody = sub_0c19d40(pWaterMgr, id);
    if (pBody != NULL)
        r = pBody->m_f0;
    return r;
}

// @func 0x00c1a190
Unk_Vec3 sub_0c1a190(void* pWaterMgr, const Unk_WaterBody* pBody)
{
    (void)pWaterMgr;
    if (pBody != NULL)
        return pBody->m_f0;
    Unk_Vec3 r = { 0.0f, 0.0f, 0.0f };
    return r;
}

// @func 0x00c1a1b0
void sub_0c1a1b0(void* pWaterMgr, int32_t id20, const Unk_Vec3* pOffset)
{
    Unk_WaterBody* pBody = sub_0c19d80(pWaterMgr, id20);
    if (pBody != NULL)
        SetBodyOffset(pBody, pOffset);
}

// @func 0x00c1a1f0
Unk_Vec3 sub_0c1a1f0(void* pWaterMgr, int32_t id20)
{
    Unk_Vec3 r = { 0.0f, 0.0f, 0.0f };
    Unk_WaterBody* pBody = sub_0c19d80(pWaterMgr, id20);
    if (pBody != NULL)
        r = pBody->m_f0;
    return r;
}

// @func 0x00c1a240
// Moves the Havok background bodies of a water unit (at most ten) to a locator given in level
// space.  Only the position of the level's frame is applied: the frame's rotation is replaced by
// the identity, and the products with it are still computed (the constant stays in the image).
void sub_0c1a240(void* pMgr, int32_t index, const Locator* pLoc)
{
    (void)pMgr;
    Unk_HavokBackgroundData* backgrounds[10];
    const uint32_t count = sub_0934130(index, backgrounds, 10);
    for (uint32_t i = 0; i != count; ++i) {
        const Level* pLevel = backgrounds[i]->m_pLevel;
        const Unk_LevelFrame* pFrame = pLevel->field_1b0;
        const Unk_Vec4* pOrigin;
        if (pFrame) {
            Unk_c6acc0_out info;
            const bool ok = sub_0c6acc0(&info);
            pOrigin = (ok && info.field_38 < 0) ? &pFrame->m_locB0.m_pos : &pFrame->m_loc90.m_pos;
        } else {
            pOrigin = &pLevel->m_origin;
        }
        const __m128 rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        const Locator loc(_mm_add_ps(UnkQ_Rotate(rot, pLoc->m_pos.m), pOrigin->m), UnkQ_Mul(rot, pLoc->m_rot.m));
        sub_090b4b0(backgrounds[i]->m_pBody, &loc);
    }
}

// @func 0x00c1a3d0
// Always false in this build.  The callers (0x4c19a9, ...) pass a height in xmm0; any further
// argument is UNRESOLVED (none is read).
bool sub_0c1a3d0(void* pWaterMgr, float y)
{
    (void)pWaterMgr;
    (void)y;
    return false;
}

// @func 0x00c1a3e0
// Mode 2 of sub_0c1a450 with both ids looked up over the whole list (last match wins): the body
// `unit` takes the material of body `material`; the same id clears the override.
void sub_0c1a3e0(void* pMgr, uint32_t unit, uint32_t material)
{
    Unk_WaterMgr* pWater = (Unk_WaterMgr*)pMgr;
    // Q14: pB is declared first; its zero is materialised before the empty-list test.
    Unk_WaterBody* pB = NULL;
    Unk_WaterBody* pA = NULL;
    for (Unk_WaterListLink* p = pWater->m_used.m_next; p != &pWater->m_used; p = p->m_next)
    {
        Unk_WaterBody* pBody = static_cast<Unk_WaterBody*>(p);
        if (pBody->m_1c == unit)
            pA = pBody;
        if (pBody->m_1c == material)
            pB = pBody;
    }
    if (pA != NULL && pB != NULL)
    {
        pA->m_130[2] = true;
        pA->m_15c = material;
        if (material == unit)
        {
            pA->m_130[2] = false;
            pA->m_15c = 0;
        }
    }
}

// @func 0x00c1a450
// Generalised sub_0c1a3e0: mode 2, 3 or 4 selects the id field; m_130[mode] records whether the
// override is active.  The mode index is zero-extended (unsigned) [V 0xc1a498].
void sub_0c1a450(void* pWaterMgr, uint32_t a, uint32_t b, uint32_t mode)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    // Q14: pB is declared first (register order).
    Unk_WaterBody* pB = NULL;
    Unk_WaterBody* pA = NULL;
    for (Unk_WaterListLink* p = pMgr->m_used.m_next; p != &pMgr->m_used; p = p->m_next)
    {
        Unk_WaterBody* pBody = static_cast<Unk_WaterBody*>(p);
        if (pBody->m_1c == a)
            pA = pBody;
        if (pBody->m_1c == b)
            pB = pBody;
    }
    if (pA == NULL || pB == NULL)
        return;
    bool on = a != b;
    uint32_t id = on ? b : 0;
    pA->m_130[mode] = on;
    switch (mode)
    {
    case 2: pA->m_15c = id; break;
    case 3: pA->m_160 = id; break;
    case 4: pA->m_164 = id; break;
    }
}

// @func 0x00c1a4d0
// Empty in this build (no caller in the image).
void sub_0c1a4d0(void* pWaterMgr)
{
    (void)pWaterMgr;
}

// @func 0x00c1a4e0
// Stores a, b and a rotation about the y axis by `angle`: m_020 = (cos, 0, -sin, 0),
// m_030 = (sin, 0, cos, 0); sets m_000.  `index` (esi, caller 0xc10727 loads it) is not read.
// The callee also clears esi before each _FSin call [V 0xc1a4f5, 0xc1a513]; that third register
// is not part of the declared _FSin interface.  UNRESOLVED.
void sub_0c1a4e0(void* pWaterMgr, uint32_t index, float angle, const Unk_Vec4& a, const Unk_Vec4& b)
{
    (void)index;
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    float c = _FSin(angle, 1);
    float s = _FSin(angle, 0);
    pMgr->m_000 = true;
    pMgr->m_010 = a.m;
    pMgr->m_020 = _mm_setr_ps(c, 0.0f, -s, 0.0f);
    pMgr->m_030 = _mm_setr_ps(s, 0.0f, c, 0.0f);
    pMgr->m_040 = b.m;
}

// @func 0x00c1a580
// No caller in the image.
void sub_0c1a580(void* pWaterMgr, float f0, float f1, float f2, float f3, float f4, float f5)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    pMgr->m_3b90[0] = f0;
    pMgr->m_3b90[1] = f1;
    pMgr->m_3b90[2] = f2;
    pMgr->m_3b90[3] = f3;
    pMgr->m_3b90[4] = f4;
    pMgr->m_3b90[5] = f5;
}

// @func 0x00c1a5c0
// Modes 1..5 set one amplitude; 99 sets entries 1..5, 100 sets all six.
void sub_0c1a5c0(void* pWaterMgr, int32_t mode, float f)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    switch (mode)
    {
    case 1: pMgr->m_3590[0] = f; break;
    case 2: pMgr->m_3590[1] = f; break;
    case 3: pMgr->m_3590[2] = f; break;
    case 4: pMgr->m_3590[3] = f; break;
    case 5: pMgr->m_3590[4] = f; break;
    case 99:
        pMgr->m_3590[1] = f;
        pMgr->m_3590[2] = f;
        pMgr->m_3590[3] = f;
        pMgr->m_3590[4] = f;
        pMgr->m_3590[5] = f;
        break;
    case 100:
        pMgr->m_3590[0] = f;
        pMgr->m_3590[1] = f;
        pMgr->m_3590[2] = f;
        pMgr->m_3590[3] = f;
        pMgr->m_3590[4] = f;
        pMgr->m_3590[5] = f;
        break;
    }
}

// @func 0x00c1a640
// No caller in the image.
float sub_0c1a640(void* pWaterMgr, int32_t mode)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    switch (mode)
    {
    case 1: return pMgr->m_3590[0];
    case 2: return pMgr->m_3590[1];
    case 3: return pMgr->m_3590[2];
    case 4: return pMgr->m_3590[3];
    case 5: return pMgr->m_3590[4];
    }
    return 0.0f;
}

// @func 0x00c1a690
// mode is unsigned: zero-extended index after `cmp esi, 5; ja` [V 0xc1a695].
void sub_0c1a690(void* pWaterMgr, uint32_t mode, bool on, const Unk_Vec4* pVel)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    if (mode <= 5)
    {
        pMgr->m_36f0[mode].m_00 = on;
        pMgr->m_36f0[mode].m_10 = pVel->m;
    }
}

// @func 0x00c1a6b0
Unk_Vec4 sub_0c1a6b0(void* pWaterMgr, uint32_t mode)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    __m128 v = _mm_setzero_ps();
    if (mode <= 5)
        v = pMgr->m_36f0[mode].m_10;
    return Unk_Vec4(v);
}

// @func 0x00c1a6d0
// The sixth argument (caller 0x41509 passes a stack address) is not read.
void sub_0c1a6d0(void* pWaterMgr, int32_t pair, int32_t cell, Unk_WaterCell16** ppCell,
                 Unk_WaterMgrPair** ppPair, void* a5)
{
    (void)a5;
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    *ppCell = NULL;
    *ppPair = NULL;
    if (pMgr->m_3600)
    {
        *ppCell = &pMgr->m_36b0[cell];
        *ppPair = &pMgr->m_3630[pair];
    }
}

// @func 0x00c1a710
void sub_0c1a710(void* pWaterMgr, int32_t pair, Unk_Vec4 a, Unk_Vec4 b)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    pMgr->m_3630[pair].m_00 = a.m;
    pMgr->m_3630[pair].m_10 = b.m;
    int32_t n = pair + 1;
    if (pMgr->m_36e8 >= n)
        n = pMgr->m_36e8;
    pMgr->m_36e8 = n;
}

// @func 0x00c1a750
// Resets both 0x400-entry grids to (0, 1, 0, 0) [V mem_ro 0x118fe80]; only m_36b0 is
// null-checked.
void sub_0c1a750(void* pWaterMgr)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    Unk_WaterCell16* pA = pMgr->m_36b0;
    if (pA != NULL)
    {
        Unk_WaterCell16* pB = pMgr->m_36e0;
        for (int i = 0; i < 0x400; i++)
        {
            pA[i].m_00 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
            pB[i].m_00 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        }
        pMgr->m_3601 = false;
    }
}

// @func 0x00c1a790
// One flag bit and value per clipmap parameter (modes 1..9; jump table at 0x118febc).
void sub_0c1a790(void* pWaterMgr, int32_t mode, bool on, float f0, float f1, float f2)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    switch (mode)
    {
    case 1:
        pMgr->m_38e0_0 = on;
        pMgr->m_38e4 = f0;
        break;
    case 2:
        pMgr->m_38e0_1 = on;
        pMgr->m_38e8 = f0;
        break;
    case 3:
        pMgr->m_38e0_2 = on;
        pMgr->m_38ec = on;
        break;
    case 4:
        pMgr->m_38e0_3 = on;
        pMgr->m_38ed = on;
        break;
    case 5:
        pMgr->m_38e0_7 = on;
        pMgr->m_38f0 = f0;
        break;
    case 6:
        pMgr->m_38e0_4 = on;
        pMgr->m_390c = f0;
        break;
    case 7:
        pMgr->m_38e0_5 = on;
        pMgr->m_3910 = f0;
        break;
    case 8:
        pMgr->m_38e0_9 = on;
        pMgr->m_38f4[0] = f0;
        pMgr->m_38f4[1] = f1;
        pMgr->m_38f4[2] = f2;
        break;
    case 9:
        pMgr->m_38e0_8 = on;
        pMgr->m_3900[0] = f0;
        pMgr->m_3900[1] = f1;
        pMgr->m_3900[2] = f2;
        break;
    }
}

// @func 0x00c1a910
void sub_0c1a910(void* pWaterMgr, float f0, float f1, float f2)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    pMgr->m_38e0_11 = true;
    pMgr->m_3914[0] = f0;
    pMgr->m_3914[1] = f1;
    pMgr->m_3914[2] = f2;
}

// @func 0x00c1a930
void sub_0c1a930(void* pWaterMgr, Unk_Vec3 dir)
{
    Unk_WaterMgr* pMgr = (Unk_WaterMgr*)pWaterMgr;
    pMgr->m_38cc = true;
    pMgr->m_38d0 = dir;
}
