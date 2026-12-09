// action-pack-mgr-shared.cpp
//
// TU 903 (0x8a0080..0x8a0347, 2 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/action-pack-mgr-shared.cpp
//
// The part of the action-pack manager shared with the SPU build: InitForSpu [N] points a
// view at the manager's action-pack table (m_pActionPack [N]) and type table (m_apType
// [N]); sub_08a0130 collects the registered action packs of one type within a radius,
// walking the 4096-bit "used" set at +0x200.  Class names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"    // U8..U64
#include "unk/assert.h"     // RECON_ASSERT
#include "unk/simd-vec.h"   // Unk_Vec4, UnkV_HSum3, UnkV_SafeSqrt

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/action-pack-mgr-shared.cpp";

struct Unk_ActionPack
{
    U8    pad_00[0x90];
    void* field_90;   // +0x90 [V] must be set to be returned by the query (UNRESOLVED role)
};
Unk_Vec4 sub_0899d50(const Unk_ActionPack* pAp);   // action-pack.cpp (TU 899): world position [I]

class Unk_ActionPackMgrShared
{
public:
    enum { kMaxActionPacks = 0x1000 };

    void InitForSpu(Unk_ActionPack** pActionPack, U8* apType);
    U32  FindInRadius(Unk_ActionPack** pOut, U32 maxOut, U8 type, const Unk_Vec4& pos,
                      float radius);

    U64              field_000[0x40];                  // +0x000
    U64              m_used[kMaxActionPacks / 64];     // +0x200 [V] registered slots
    Unk_ActionPack** m_pActionPack;                    // +0x400 [V][N]
    U8*              m_apType;                         // +0x408 [V][N]
    U8               pad_410[0x10];
    U32              field_420;                        // +0x420 [V]
    U32              pad_424;
    U64              field_428;                        // +0x428 [V]
};

// @func 0x008a0080
void Unk_ActionPackMgrShared::InitForSpu(Unk_ActionPack** pActionPack, U8* apType)
{
    m_pActionPack = pActionPack;
    RECON_ASSERT(m_pActionPack, "m_pActionPack", s_file, "InitForSpu", 0xf);
    m_apType = apType;
    RECON_ASSERT(m_apType, "m_apType", s_file, "InitForSpu", 0x12);
    field_420 = 0;
    field_428 = 0;
}

// Next set bit of m_used after the bits already taken from the current word (an inlined
// bit-array iterator in the original).  Returns kMaxActionPacks when none is left.
static inline U64 Unk_NextUsed(const U64* pWords, U32& iWord, U64& rest)
{
    while (!rest) {
        if (++iWord >= 0x40)
            return 0x1000;
        rest = pWords[iWord];
    }
    const U64 low = rest & (0 - rest);
    rest ^= low;
    return (((U64)iWord << 6) | 0x3f) - (U64)__builtin_clzll(low);
}

// @func 0x008a0130
// INFERRED: action packs of `type` whose position lies within `radius` of `pos`, at most
// maxOut (callers BehaviorScavengeParams, sub_022c1f0).
U32 Unk_ActionPackMgrShared::FindInRadius(Unk_ActionPack** pOut, U32 maxOut, U8 type,
                                          const Unk_Vec4& pos, float radius)
{
    U32 count = 0;
    // First set bit (~0 when the set is empty).
    U32 iWord = 0;
    U64 rest = 0;
    U64 index = ~(U64)0;
    for (; iWord < 0x40; iWord++) {
        if (m_used[iWord]) {
            const U64 low = m_used[iWord] & (0 - m_used[iWord]);
            rest = m_used[iWord] ^ low;
            index = (((U64)iWord << 6) | 0x3f) - (U64)__builtin_clzll(low);
            break;
        }
    }
    while ((U32)index < kMaxActionPacks) {
        if (m_apType[(U32)index] == type) {
            Unk_ActionPack* pAp = m_pActionPack[(U32)index];
            if (pAp) {
                if (count >= maxOut)
                    return count;
                if (pAp->field_90) {
                    const Unk_Vec4 apPos = sub_0899d50(pAp);
                    const __m128 d = _mm_sub_ps(pos.m, apPos.m);
                    const __m128 distSq = _mm_permute_ps(UnkV_HSum3(_mm_mul_ps(d, d)), 0);
                    const float dist = _mm_cvtss_f32(UnkV_SafeSqrt(distSq));
                    if (radius >= dist)
                        pOut[count++] = pAp;
                }
            }
        }
        index = Unk_NextUsed(m_used, iWord, rest);
    }
    return count;
}
