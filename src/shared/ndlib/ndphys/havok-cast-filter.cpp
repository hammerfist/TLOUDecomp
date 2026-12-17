// havok-cast-filter.cpp
//
// TU 1197 (0xa6b570..0xa6c082, 29 functions).  Reconstruction by seralliser.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/ndphys/havok-cast-filter.cpp
//
// The collision filter used by ray and shape casts: a subclass of the library's base collision
// filter (vt 0x14ecfb8, five address points; class and helpers in unk/ndphys.h) with one 0x20-byte
// parameter block.  A collidable or child shape passes when
//   * its filter info selects a bit of the layer mask (bit 0 always passes),
//   * for collidables, its group (filter info >> 20) is not the rejected group, and
//   * its shape's user data shares no bit with field_08 and does not index a set bit of field_18.
// Type-0x11 shapes with field_2e set always pass as collidables and keep one user-data value per
// shape key.  Slot 7 (vf_38) is not supported: it asserts and lets everything through.
//
// Names with image evidence: isCollisionEnabled (assert function name of 0xa6bc50).
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/ndphys.h"

#include <stdint.h>

typedef uint32_t U32;
typedef uint64_t U64;

#define HAVOK_CAST_FILTER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/ndphys/havok-cast-filter.cpp"

enum { kCastFilterType = 4 };   // value stored in m_type [V 0xa6b7cc]
enum { kShapeTypeKeyUserData = 0x11 };   // shape type with per-key user data [V 0xa6ba9c]

// @func 0x00a6b570 sym=_ZL11sub_0a6b570PcmPKcz
// @func 0x00a6b630 sym=_ZL11sub_0a6b630PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a6b570, sub_0a6b630)

// @func 0x00a6b750 sym=_ZN23Unk_CastCollisionFilterC1Ev
Unk_CastCollisionFilter::Unk_CastCollisionFilter()
{
    m_type = kCastFilterType;
}

// @func 0x00a6b7e0 sym=_ZN23Unk_CastCollisionFilterC1ERK20Unk_CastFilterParams
// The parameter block is default-initialised first and then overwritten (both stores are in the
// original).
Unk_CastCollisionFilter::Unk_CastCollisionFilter(const Unk_CastFilterParams& params)
{
    m_type = kCastFilterType;
    m_params = params;
}

// Empty.  Defined out of line so the complete-object destructor stays a function of its own (a
// bare ret in the original); the thunks and the deleting destructors follow from the class.
// @func 0x00a6b880 sym=_ZN23Unk_CastCollisionFilterD1Ev
// @func 0x00a6b890 sym=_ZThn16_N23Unk_CastCollisionFilterD1Ev
// @func 0x00a6b8a0 sym=_ZThn24_N23Unk_CastCollisionFilterD1Ev
// @func 0x00a6b8b0 sym=_ZThn32_N23Unk_CastCollisionFilterD1Ev
// @func 0x00a6b8c0 sym=_ZThn40_N23Unk_CastCollisionFilterD1Ev
// @func 0x00a6b8d0 sym=_ZN23Unk_CastCollisionFilterD0Ev
// @func 0x00a6b910 sym=_ZThn16_N23Unk_CastCollisionFilterD0Ev
// @func 0x00a6b950 sym=_ZThn24_N23Unk_CastCollisionFilterD0Ev
// @func 0x00a6b990 sym=_ZThn32_N23Unk_CastCollisionFilterD0Ev
// @func 0x00a6b9d0 sym=_ZThn40_N23Unk_CastCollisionFilterD0Ev
Unk_CastCollisionFilter::~Unk_CastCollisionFilter()
{
}

// @func 0x00a6ba10
// Layer test: the bit of the layer mask selected by the filter info (bit 0 always set).
// Unreferenced in the image.
bool Unk_CastCollisionFilter::sub_0a6ba10(U32 filterInfo) const
{
    return ((m_params.field_00 | 1) >> (filterInfo & 63)) & 1;
}

// @func 0x00a6ba20
// Layer test, then the group test: a non-zero field_10 rejects filter infos of that group.
bool Unk_CastCollisionFilter::sub_0a6ba20(U32 filterInfo) const
{
    if (!sub_0a6ba10(filterInfo))
        return false;
    U32 group = m_params.field_10;
    // Q14: Match the branch order at the return.
    if (group != 0 && (filterInfo >> 20) == group)
        return false;
    return true;
}

// @func 0x00a6ba50
// User-data test.  The same value is used as a mask against field_08 and as a bit index (mod
// 64) into field_18, as in the original.
bool Unk_CastCollisionFilter::sub_0a6ba50(U64 userData) const
{
    if (m_params.field_08 & userData)
        return false;
    return !((m_params.field_18 >> (userData & 63)) & 1);
}

// @func 0x00a6ba70
// Collidable test.  Unreferenced in the image (inlined into vf_28 and vf_50).
bool Unk_CastCollisionFilter::sub_0a6ba70(const Unk_HkCollidable& c) const
{
    if (!sub_0a6ba20(c.m_filterInfo))
        return false;
    const Unk_HkShape* pShape = (const Unk_HkShape*)c.m_shape;
    if (pShape->m_type == kShapeTypeKeyUserData && pShape->field_2e)
        return true;
    return sub_0a6ba50(pShape->m_userData);
}

// @func 0x00a6bad0
// @func 0x00a6bb30 sym=_ZThn16_N23Unk_CastCollisionFilter5vf_28ERK16Unk_HkCollidableS2_
// Slot 5 (collidable pair): only the second collidable is tested.  (0xa6bb30 is the interface-1
// thunk, a full copy in the original.)
Unk_HkBool Unk_CastCollisionFilter::vf_28(const Unk_HkCollidable& a, const Unk_HkCollidable& b)
{
    return sub_0a6ba70(b);
}

// @func 0x00a6bb90
// Child shape `key` of a container: the layer test on the child's filter info (no group test),
// then, unless both user-data masks are empty, the user-data test on the child's user data.
bool Unk_CastCollisionFilter::sub_0a6bb90(const Unk_HkShape& shape,
                                          const Unk_HkShapeContainer& container, U32 key) const
{
    U32 filterInfo = container.vf_28(key);
    if (!sub_0a6ba10(filterInfo))
        return false;
    if (m_params.field_08 == 0 && m_params.field_18 == 0)
        return true;

    U64 userData;
    if (shape.m_type == kShapeTypeKeyUserData) {
        if (shape.field_2e) {
            // The array pointer is loaded after the call [V 0xa6bbf5].
            U32 index = sub_0fa5500(&shape, key);
            userData = shape.m_pKeyUserData[index];
        } else
            userData = shape.m_userData;
    } else {
        // INFERRED: element type of the 0x200-byte buffer at rbp-0x220.
        char buffer[0x200];
        userData = container.vf_30(key, buffer)->m_userData;
    }
    return sub_0a6ba50(userData);
}

// @func 0x00a6bc50
// @func 0x00a6bc90 sym=_ZThn24_N23Unk_CastCollisionFilter5vf_38EPKvRK12Unk_HkCdBodyS4_RK20Unk_HkShapeContainerS7_jj
// Slot 7: not supported by this filter; asserts (line 150) and returns true.  Name:
// isCollisionEnabled [string-evidence: assert function name].
Unk_HkBool Unk_CastCollisionFilter::vf_38(const void* input, const Unk_HkCdBody& a, const Unk_HkCdBody& b,
                             const Unk_HkShapeContainer& ca, const Unk_HkShapeContainer& cb,
                             uint32_t keyA, uint32_t keyB)
{
    RECON_ASSERT(false, "false", HAVOK_CAST_FILTER_FILE, "isCollisionEnabled", 0x96);
    return true;
}

// @func 0x00a6bcd0
// @func 0x00a6bd90 sym=_ZThn24_N23Unk_CastCollisionFilter5vf_30EPKvS1_RK12Unk_HkCdBodyRK20Unk_HkShapeContainerj
// Slot 6: child `key` of body b's shape.  (0xa6bd90 is the interface-2 thunk, a full copy.)
Unk_HkBool Unk_CastCollisionFilter::vf_30(const void* p1, const void* p2, const Unk_HkCdBody& b,
                                          const Unk_HkShapeContainer& container, U32 key)
{
    return sub_0a6bb90(*(const Unk_HkShape*)b.m_shape, container, key);
}

// @func 0x00a6be50
// @func 0x00a6bf10 sym=_ZThn32_N23Unk_CastCollisionFilter5vf_48EPKvRK11Unk_HkShapeRK20Unk_HkShapeContainerj
// Slot 9: child `key` of a shape.  (0xa6bf10 is the interface-3 thunk, a full copy.)
Unk_HkBool Unk_CastCollisionFilter::vf_48(const void* p1, const Unk_HkShape& shape,
                                          const Unk_HkShapeContainer& container, U32 key)
{
    return sub_0a6bb90(shape, container, key);
}

// @func 0x00a6bfd0
// @func 0x00a6c030 sym=_ZThn40_N23Unk_CastCollisionFilter5vf_50EPKvRK16Unk_HkCollidable
// Slot 10: a collidable.  (0xa6c030 is the interface-4 thunk, a full copy.)
Unk_HkBool Unk_CastCollisionFilter::vf_50(const void* p1, const Unk_HkCollidable& c)
{
    return sub_0a6ba70(c);
}
