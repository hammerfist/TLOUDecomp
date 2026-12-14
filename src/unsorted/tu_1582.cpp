// TU 1582 (0xcd03d0..0xcd0c85, 41 functions).  Source path unknown (no path string in the TU).
// Reconstruction by opus-fin-1.
//
// havokGraphicsShape (joint links merged from several shapes), havokGraphicsBody (a referenced
// shape) and the graphics factory Unk_14f5b98 that the destruction world gets from sub_0912c90
// (destruction.cpp) to create them.  The static initialiser builds the havokGraphicsBody reflection
// class (0x1b87cf0).  Class names from the reflection records [N] (TU 1581 and 0xcd0c26).
//
// Several of the empty slots are also referenced by library vtables (0x14fc020, 0x14ff920,
// 0x14ff9a0): inline base-class virtuals emitted here [I]; their arguments are UNRESOLVED (they
// ignore them).  Layouts: unk/ndphys.h ("opus-fin-1").
#include <stddef.h>
#include <stdint.h>

#include "unk/ndphys.h"

extern Unk_HkClass g_1b87c70;   // havokGraphicsShape class (tu_1581.cpp)
extern Unk_HkClass g_1b87cf0;

// Library quaternion product a * b (hkQuaternion::setMul), expanded inline [V 0xcd0711..0xcd076a].
static inline __m128 QuatMul(__m128 a, __m128 b)
{
    __m128 cross = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(a, 0xc9), _mm_permute_ps(b, 0xd2)),
                              _mm_mul_ps(_mm_permute_ps(a, 0xd2), _mm_permute_ps(b, 0xc9)));
    __m128 xyz = _mm_add_ps(_mm_mul_ps(a, _mm_permute_ps(b, 0xff)),
                            _mm_add_ps(_mm_mul_ps(_mm_permute_ps(a, 0xff), b), cross));
    __m128 w = _mm_sub_ps(_mm_permute_ps(_mm_mul_ps(a, b), 0xff), _mm_dp_ps(a, b, 0x7f));
    return _mm_blend_ps(xyz, w, 8);
}

// @func 0x00cd03d0
havokGraphicsShape* Unk_14f5b98::vf_38(const havokGraphicsShape* const* shapes, const Unk_HkQTransform* xfs,
                                       int32_t count)
{
    return new havokGraphicsShape(shapes, xfs, count);
}

// @func 0x00cd0430
havokGraphicsBody* Unk_14f5b98::vf_40(Unk_HkReferencedObject* shape)
{
    return new havokGraphicsBody(shape);
}

// @func 0x00cd04a0
void Unk_14f5b98::vf_48()
{
}

// @func 0x00cd04b0
void Unk_14f5b98::vf_50()
{
}

// A shape with a single joint link.  No caller in the image.
// @func 0x00cd04c0 sym=_ZN18havokGraphicsShapeC2EiRK16Unk_HkQTransform
havokGraphicsShape::havokGraphicsShape(int32_t id, const Unk_HkQTransform& xf)
{
    m_refCount = 1;
    Field0c() = 0;
    field_10 = 0;
    m_jointLinks.m_data = NULL;
    m_jointLinks.m_size = 0;
    m_jointLinks.m_capacityAndFlags = (int32_t)0x80000000;
    sub_0e1bfd0(&g_1c06680, &m_jointLinks, 1, sizeof(havokGraphicsShape_JointLinkData));
    m_jointLinks.m_size = 1;
    havokGraphicsShape_JointLinkData* d = m_jointLinks.m_data;
    d->m_id = id;
    d->m_translation = xf.m_translation;
    d->m_rotation = xf.m_rotation;
}

// Merges the joint links of 'count' shapes, each moved by its transform; a link id already taken
// by an earlier shape is skipped.  Collected in a 256-entry stack array first.
// @func 0x00cd0550 sym=_ZN18havokGraphicsShapeC2EPKPKS_PK16Unk_HkQTransformi
havokGraphicsShape::havokGraphicsShape(const havokGraphicsShape* const* shapes, const Unk_HkQTransform* xfs,
                                       int32_t count)
{
    m_refCount = 1;
    Field0c() = 1;
    m_jointLinks.m_data = NULL;
    m_jointLinks.m_size = 0;
    m_jointLinks.m_capacityAndFlags = (int32_t)0x80000000;
    field_10 = count;

    struct
    {
        Unk_HkJointLinkArray             hdr;
        havokGraphicsShape_JointLinkData storage[256];
    } merged;
    merged.hdr.m_data = merged.storage;
    merged.hdr.m_size = 0;
    merged.hdr.m_capacityAndFlags = (int32_t)0x80000100;

    for (int32_t i = 0; i < count; i++) {
        const havokGraphicsShape* s = shapes[i];
        for (int32_t j = 0; j < s->m_jointLinks.m_size; j++) {
            const havokGraphicsShape_JointLinkData& src = s->m_jointLinks.m_data[j];
            int32_t id = src.m_id;
            int32_t k;
            for (k = 0; k < merged.hdr.m_size; k++)
                if (merged.hdr.m_data[k].m_id == id)
                    break;
            if (k != merged.hdr.m_size)
                continue;
            if (merged.hdr.m_size == (merged.hdr.m_capacityAndFlags & 0x3fffffff))
                sub_0e1c080(&g_1c06680, &merged.hdr, sizeof(havokGraphicsShape_JointLinkData));
            havokGraphicsShape_JointLinkData& d = merged.hdr.m_data[merged.hdr.m_size++];
            d.m_id = id;
            d.m_translation = _mm_add_ps(xfs[i].m_translation, src.m_translation);
            d.m_rotation = QuatMul(xfs[i].m_rotation, src.m_rotation);
        }
    }

    // m_jointLinks = merged
    int32_t cap = m_jointLinks.m_capacityAndFlags & 0x3fffffff;
    if (cap < merged.hdr.m_size) {
        int32_t newCap = cap * 2;
        if (newCap < merged.hdr.m_size)
            newCap = merged.hdr.m_size;
        sub_0e1bfd0(&g_1c06680, &m_jointLinks, newCap, sizeof(havokGraphicsShape_JointLinkData));
    }
    m_jointLinks.m_size = merged.hdr.m_size;
    sub_0e26690(m_jointLinks.m_data, merged.hdr.m_data,
                merged.hdr.m_size * (int32_t)sizeof(havokGraphicsShape_JointLinkData));

    // ~merged
    merged.hdr.m_size = 0;
    if (merged.hdr.m_capacityAndFlags >= 0)
        g_1c06680.m_vptr->vf_28(&g_1c06680, merged.hdr.m_data,
                                (merged.hdr.m_capacityAndFlags & 0x3fffffff) *
                                    (int32_t)sizeof(havokGraphicsShape_JointLinkData));
}

// @func 0x00cd0850
// @func 0x00cd08b0 sym=_ZN18havokGraphicsShapeD0Ev
havokGraphicsShape::~havokGraphicsShape()
{
    m_jointLinks.m_size = 0;
    if (m_jointLinks.m_capacityAndFlags >= 0)
        g_1c06680.m_vptr->vf_28(&g_1c06680, m_jointLinks.m_data,
                                (m_jointLinks.m_capacityAndFlags & 0x3fffffff) *
                                    (int32_t)sizeof(havokGraphicsShape_JointLinkData));
    m_jointLinks.m_data = NULL;
    m_jointLinks.m_capacityAndFlags = (int32_t)0x80000000;
}

// No caller in the image other than the inlined copy in Unk_14f5b98::vf_40.
// @func 0x00cd0930
havokGraphicsBody::havokGraphicsBody(Unk_HkReferencedObject* shape)
{
    m_refCount = 1;
    if (shape)
        sub_0e26c80(shape);   // addReference
    m_shape = shape;
}

// @func 0x00cd0970
// @func 0x00cd0980 sym=_ZN11Unk_14f5b98D0Ev
Unk_14f5b98::~Unk_14f5b98()
{
}

// @func 0x00cd09c0
void Unk_14f5b98::vf_20()
{
}

// @func 0x00cd09d0
void Unk_14f5b98::vf_28()
{
}

// @func 0x00cd09e0
int32_t Unk_14f5b98::vf_30()
{
    return 0;
}

// @func 0x00cd09f0
void Unk_14f5b98::vf_58()
{
}

// @func 0x00cd0a00
void Unk_14f5b98::vf_60()
{
}

// @func 0x00cd0a10
const Unk_HkClass* havokGraphicsShape::vf_18()
{
    return &g_1b87c70;
}

// @func 0x00cd0a20
int32_t havokGraphicsShape::vf_20()
{
    return 0;
}

// @func 0x00cd0a30
int32_t havokGraphicsShape::vf_28()
{
    return 0;
}

// @func 0x00cd0a40
void havokGraphicsShape::vf_30()
{
}

// @func 0x00cd0a50
void havokGraphicsShape::vf_38()
{
}

// @func 0x00cd0a60
int32_t havokGraphicsShape::vf_40()
{
    return 0;
}

// @func 0x00cd0a70
void havokGraphicsShape::vf_48()
{
}

// @func 0x00cd0a80
// @func 0x00cd0ac0 sym=_ZN17havokGraphicsBodyD0Ev
havokGraphicsBody::~havokGraphicsBody()
{
    if (m_shape)
        m_shape->sub_0e26d90();   // removeReference
    m_shape = NULL;
}

// @func 0x00cd0b20
const Unk_HkClass* havokGraphicsBody::vf_18()
{
    return &g_1b87cf0;
}

// @func 0x00cd0b30
Unk_HkReferencedObject* havokGraphicsBody::vf_20()
{
    return m_shape;
}

// @func 0x00cd0b40
void havokGraphicsBody::vf_28()
{
}

// @func 0x00cd0b50
void havokGraphicsBody::vf_30()
{
}

// @func 0x00cd0b60
void havokGraphicsBody::vf_38()
{
}

// @func 0x00cd0b70
int32_t havokGraphicsBody::vf_40()
{
    return -1;
}

// @func 0x00cd0b80
void havokGraphicsBody::vf_48()
{
}

// @func 0x00cd0b90
void havokGraphicsBody::vf_50()
{
}

// @func 0x00cd0ba0
void havokGraphicsBody::vf_58()
{
}

// @func 0x00cd0bb0
int32_t havokGraphicsBody::vf_60()
{
    return 0;
}

// @func 0x00cd0bc0
int32_t havokGraphicsBody::vf_68()
{
    return 0;
}

// @func 0x00cd0bd0
void havokGraphicsBody::vf_70()
{
}

// @func 0x00cd0be0
void havokGraphicsBody::vf_78()
{
}

// @func 0x00cd0bf0
void havokGraphicsBody::vf_80()
{
}

// @func 0x00cd0c00
void havokGraphicsBody::vf_88()
{
}

Unk_HkClass g_1b87cf0("havokGraphicsBody", &g_1c08190, 0x18, NULL, 0, NULL, 0, NULL, 0, NULL, NULL, 0, 0);

// @func 0x00cd0c10 sym=_GLOBAL__sub_I_tu_1582.cpp
