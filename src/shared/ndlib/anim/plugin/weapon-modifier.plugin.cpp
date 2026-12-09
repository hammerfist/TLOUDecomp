// weapon-modifier.plugin.cpp
//
// TU 1147 (0xa21c30..0xa2213e, 3 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/plugin/weapon-modifier.plugin.cpp
//
// SolveWeaponMod [DB name]: hides a list of weapon joints (zero scale), re-parents the
// magazine joint to a fixed object-space locator (or hides it), and spins one joint
// about z by an angle in degrees.  m_magazineParentIndex [N]; other names are
// placeholders.
#include <math.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"        // RECON_ASSERT
#include "unk/bound-frame.h"   // Locator, UnkQ_* helpers
#include "unk/simd-vec.h"      // Unk_Mat44, sub_0cd1060, UnkV_* helpers

typedef uint8_t  U8;
typedef uint32_t U32;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/plugin/weapon-modifier.plugin.cpp";

struct Unk_WeaponModData
{
    U8      pad_000[0x2a0];
    U8      m_hiddenJoints[0x1f];     // +0x2a0 [V]
    U8      m_hiddenJointCount;       // +0x2bf [V]
    U8      m_magazineIndex;          // +0x2c0 [V] 0: none
    U8      m_magazineParentIndex;    // +0x2c1 [V][N]
    U8      pad_2c2[0xe];
    Locator m_magazineLoc;            // +0x2d0 [V] object-space locator of the magazine
    bool    m_hideMagazine;           // +0x2f0 [V]
    U8      m_spinJoint;              // +0x2f1 [V] 0: none
    U8      pad_2f2[2];
    float   m_spinAngle;              // +0x2f4 [V] degrees
};

// Anim joint-set setters (TU 1139).
struct Unk_JointSet;
void SetJointScaleIndex(Unk_JointSet* pSet, U32 index, const __m128* pScale, U32 flags);   // 0xa194a0
void sub_0a192b0(Unk_JointSet* pSet, U32 index, const Locator* pLoc, U32 flags);   // [I] set joint locator
void sub_0a18cf0(Unk_JointSet* pSet, U32 index, const __m128* pRot, U32 flags);    // [I] set joint rotation

// @func 0x00a21c30 sym=_ZL11sub_0a21c30PcmPKcz
// @func 0x00a21cf0 sym=_ZL11sub_0a21cf0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a21c30, sub_0a21cf0)

// @func 0x00a21e10
void SolveWeaponMod(Unk_JointSet* pSet, const Unk_Mat44* pParent, const Unk_WeaponModData* pData)
{
    for (int i = 0; i < pData->m_hiddenJointCount; i++) {
        __m128 zero = _mm_setzero_ps();
        SetJointScaleIndex(pSet, pData->m_hiddenJoints[i], &zero, 1);
    }

    if (pData->m_magazineIndex) {
        if (pData->m_hideMagazine) {
            __m128 zero = _mm_setzero_ps();
            SetJointScaleIndex(pSet, pData->m_magazineIndex, &zero, 1);
        } else {
            RECON_ASSERT(pData->m_magazineParentIndex != 255, "data.m_magazineParentIndex != 255",
                         s_file, "SolveWeaponMod", 0x21);
            // Parent matrix with clean w components.
            Unk_Mat44 m;
            m.row[0] = _mm_blend_ps(_mm_setzero_ps(), pParent->row[0].m, 7);
            m.row[1] = _mm_blend_ps(_mm_setzero_ps(), pParent->row[1].m, 7);
            m.row[2] = _mm_blend_ps(_mm_setzero_ps(), pParent->row[2].m, 7);
            m.row[3] = _mm_blend_ps(pParent->row[3].m, _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f), 8);
            Unk_Vec4 q;
            sub_0cd1060(&q, m);
            // Magazine locator relative to the parent.
            const __m128 rel = _mm_sub_ps(pData->m_magazineLoc.m_pos.m, m.row[3].m);
            Locator loc(UnkQ_InvRotate(q.m, rel), UnkQ_Mul(UnkQ_Conj(q.m), pData->m_magazineLoc.m_rot.m));
            sub_0a192b0(pSet, pData->m_magazineIndex, &loc, 1);
        }
    }

    if (pData->m_spinJoint) {
        const float halfAngle = pData->m_spinAngle * 0.017453292f * 0.5f;
        const __m128 axis = _mm_mul_ps(_mm_set1_ps(sinf(halfAngle)), _mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f));
        __m128 q = _mm_blend_ps(_mm_set1_ps(cosf(halfAngle)), axis, 7);
        q = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
        sub_0a18cf0(pSet, pData->m_spinJoint, &q, 1);
    }
}
