// TU 1072 (0x9bad80..0x9bb1c5, 25 functions).  Reconstruction by o55-ndanim-18.
//
// Path unknown: no source-path or assert string in the TU.  It sits between the path-less
// TU 1070 and shared/src/ndlib/anim/snapshot-node-heap.cpp (TU 1073); tu_modules.csv labels it
// ndlib/anim (neighbour interpolation, low).  It starts with the per-TU ndlib helper pair.
//
// Content: small out-of-line helpers of the anim library.
//  * Generation stamps (Unk_CacheStamp, unk/anim-layer.h) for cached lookups: a stamp is
//    current while it equals the art-group table generation g_1724d04 (anim-table.cpp) and the
//    skeleton table generation g_1721c04 (skel-table.cpp).  Users: anim-control.cpp
//    (LookupAnimCached, 0x9f9680 / 0x9f9790) and t1ps4 TU 788.
//  * Unk_AnimTrack::Clear (32-byte clear, 44 callers).
//  * Unk_RsxSkel accessors: arrays addressed by 32-bit offsets from the skeleton, NULL when the
//    offset is 0, and bounded record reads that return 0 past the count.
//  * Two clip accessors and a tail call into OrbisAnim (0xc8e430, TU 1538, not reconstructed).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/anim-layer.h"
#include "unk/ndphys.h"

// File-local views of the two Unk_RsxSkel record arrays (only these accessors read them).
// 32-byte records at field_34, field_12 of them.  [V 0x9bb0d0, 0x9bb140, 0x9bb160]
struct Unk_RsxSkelRecord20
{
    uint16_t m_00;   // +0x00 [V 0x9bb156]
    uint8_t  pad_02[8];
    uint16_t m_0a;   // +0x0a [V 0x9bb176]
    uint8_t  m_0c;   // +0x0c [V 0x9bb0e6]
    uint8_t  pad_0d[0x13];
};
// 8-byte records at field_38, field_16 of them.  [V 0x9bb120, 0x9bb180]
struct Unk_RsxSkelRecord08
{
    uint8_t m_00;    // +0x00 [V 0x9bb192]
    uint8_t pad_01;
    uint8_t m_02;    // +0x02 [V 0x9bb132]
    uint8_t pad_03[5];
};

static_assert(sizeof(Unk_RsxSkelRecord20) == 0x20, "stride (shl 5)");
static_assert(sizeof(Unk_RsxSkelRecord08) == 8, "stride (rcx*8)");
static_assert(sizeof(Unk_AnimLookupCache) == 0x18, "size");
static_assert(offsetof(Unk_AnimTrack, m_18) == 0x18, "layout");

// The stamp is compared by value (one qword load, then the two halves).  [V 0x9bafc7, 0x9bb027]
static inline bool StampIsCurrent(Unk_CacheStamp s)
{
    return s.m_a == g_1724d04 && s.m_b == g_1721c04;
}

// Offset-from-base pointer: NULL when the offset is 0.  [V 0x9bb0b0]
static inline const void* SkelOffsetPtr(const Unk_RsxSkel* pSkel, uint32_t ofs)
{
    return ofs ? (const char*)pSkel + ofs : NULL;
}

// @func 0x009bad80 sym=_ZL11sub_09bad80PcmPKcz
// @func 0x009bae40 sym=_ZL11sub_09bae40PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09bad80, sub_09bae40)

// @func 0x009baf60 sym=_ZN14Unk_CacheStampC2Ev
Unk_CacheStamp::Unk_CacheStamp()
{
    m_a = 0;
    m_b = 0;
}

// @func 0x009baf70
bool sub_09baf70(const Unk_CacheStamp* p)
{
    return p->m_a == g_1724d04 && p->m_b == g_1721c04;
}

// @func 0x009baf90
void sub_09baf90(Unk_CacheStamp* p)
{
    p->m_a = g_1724d04;
    p->m_b = g_1721c04;
}

// @func 0x009bafb0
void sub_09bafb0(Unk_AnimLookupCache* p, uint32_t id)
{
    p->m_id = id;
    p->m_pValue = NULL;
    p->m_stamp = Unk_CacheStamp();
}

// @func 0x009bafc0
bool sub_09bafc0(const Unk_AnimLookupCache* p)
{
    return StampIsCurrent(p->m_stamp);
}

// @func 0x009baff0
void sub_09baff0(Unk_AnimLookupCache* p, const void* pValue)
{
    p->m_pValue = pValue;
    sub_09baf90(&p->m_stamp);
}

// @func 0x009bb010
void Unk_AnimTrack::Clear()
{
    a = 0;
    b = 0;
    c = 0;
    d = 0;
    m_10 = NULL;
    m_18 = 0;
}

// @func 0x009bb020
// m_18 is declared uint64_t in unk/anim-layer.h; it holds a stamp.
bool sub_09bb020(const Unk_AnimTrack* p, const uint32_t* const* pp)
{
    if (!StampIsCurrent(*(const Unk_CacheStamp*)&p->m_18))
        return false;
    if (pp) {
        uint32_t c = p->c;
        const uint32_t* pCur = *pp;
        uint32_t cur = pCur ? *pCur : 0;
        if (cur != c)
            return false;
    }
    return true;
}

// @func 0x009bb070
void sub_09bb070(Unk_AnimTrack* p, uint32_t d, void* p10)
{
    p->m_10 = p10;
    p->d = d;
    sub_09baf90((Unk_CacheStamp*)&p->m_18);
}

// @func 0x009bb090
const Unk_JointHierEntry* sub_09bb090(const Unk_RsxSkel* pSkel)
{
    // The NULL test is on the sum (add; je), so it is written on the integer address: a pointer
    // form lets a modern compiler fold it into a test of pSkel.  [V 0x9bb09a]
    uint32_t hierOfs = pSkel->m_hierOfs;
    if (!hierOfs)
        return NULL;
    uintptr_t h = (uintptr_t)pSkel + hierOfs;
    if (!h)
        return NULL;
    uint32_t ofs = *(const uint32_t*)(h + 0x14);
    if (!ofs)
        return NULL;
    return (const Unk_JointHierEntry*)(h + ofs);
}

// @func 0x009bb0b0
const Unk_JointParams* sub_09bb0b0(const Unk_RsxSkel* pSkel)
{
    return (const Unk_JointParams*)SkelOffsetPtr(pSkel, pSkel->m_defaultJointsOfs);
}

// @func 0x009bb0c0
const void* sub_09bb0c0(const Unk_RsxSkel* pSkel)
{
    return SkelOffsetPtr(pSkel, pSkel->field_30);
}

// @func 0x009bb0d0
uint32_t sub_09bb0d0(const Unk_RsxSkel* pSkel, uint32_t index)
{
    if (index < pSkel->field_12)
        return ((const Unk_RsxSkelRecord20*)((const char*)pSkel + pSkel->field_34) + index)->m_0c;
    return 0;
}

// @func 0x009bb0f0
uint32_t sub_09bb0f0(const Unk_RsxSkel* pSkel)
{
    return pSkel->field_16;
}

// @func 0x009bb100
const void* sub_09bb100(const Unk_RsxSkel* pSkel)
{
    if (pSkel->field_16)
        return (const char*)pSkel + pSkel->field_38;
    return NULL;
}

// @func 0x009bb110
uint32_t sub_09bb110(const Unk_RsxSkel* pSkel)
{
    return pSkel->field_18;
}

// @func 0x009bb120
uint32_t sub_09bb120(const Unk_RsxSkel* pSkel, uint32_t index)
{
    if (index < pSkel->field_16)
        return ((const Unk_RsxSkelRecord08*)((const char*)pSkel + pSkel->field_38) + index)->m_02;
    return 0;
}

// @func 0x009bb140
uint32_t sub_09bb140(const Unk_RsxSkel* pSkel, uint32_t index)
{
    if (index < pSkel->field_12)
        return ((const Unk_RsxSkelRecord20*)((const char*)pSkel + pSkel->field_34) + index)->m_00;
    return 0;
}

// @func 0x009bb160
uint32_t sub_09bb160(const Unk_RsxSkel* pSkel, uint32_t index)
{
    if (index < pSkel->field_12)
        return ((const Unk_RsxSkelRecord20*)((const char*)pSkel + pSkel->field_34) + index)->m_0a;
    return 0;
}

// @func 0x009bb180
uint32_t sub_09bb180(const Unk_RsxSkel* pSkel, uint32_t index)
{
    if (index < pSkel->field_16)
        return ((const Unk_RsxSkelRecord08*)((const char*)pSkel + pSkel->field_38) + index)->m_00;
    return 0;
}

// @func 0x009bb1a0
uint32_t sub_09bb1a0(const Unk_9f99e0_Clip* pClip)
{
    return pClip->field_08;
}

// @func 0x009bb1b0
uint32_t sub_09bb1b0(const Unk_9f99e0_Clip* pClip)
{
    return pClip->field_0c;
}

// @func 0x009bb1c0
const Unk_JointValidBits* sub_09bb1c0(const void* pClip, uint32_t index)
{
    return sub_0c8e430(pClip, index);
}
