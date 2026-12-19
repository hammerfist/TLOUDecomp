// TU 1199 (0xa6cd10..0xa6dbf7, 35 functions). Reconstruction by phys2.
// No source path string. ndlib/ndphys inferred from neighbours (cast filter TU 1197,
// gamephys TU 1200) and calls by the game collision filter (TU 916).
// The engine's 64-layer filter uses a 12-bit group number. Two nonzero seven-bit
// fields can suppress a collision within the same nonzero group. A child can
// override the layer and these two fields independently, but never the group.
#include "unk/nd-tu-statics.h"
#include "unk/ndphys.h"

typedef uint32_t U32;
typedef uint64_t U64;

// @func 0x00a6cd10 sym=_ZL11sub_0a6cd10PcmPKcz
// @func 0x00a6cdd0 sym=_ZL11sub_0a6cdd0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a6cd10, sub_0a6cdd0)

// @func 0x00a6cef0 sym=_ZN17Unk_HkGroupFilterC2Ev
Unk_HkGroupFilter::Unk_HkGroupFilter()
{
    m_type = 2;
    for (size_t i = 0; i < sizeof(field_48) / sizeof(field_48[0]); ++i)
        field_48[i] = ~0ull;
}

// The deleting variants use Unk_HkReferencedObject::operator delete (size at +8).
// @func 0x00a6cf70 sym=_ZN17Unk_HkGroupFilterD1Ev
// @func 0x00a6cf80 sym=_ZThn16_N17Unk_HkGroupFilterD1Ev
// @func 0x00a6cf90 sym=_ZThn24_N17Unk_HkGroupFilterD1Ev
// @func 0x00a6cfa0 sym=_ZThn32_N17Unk_HkGroupFilterD1Ev
// @func 0x00a6cfb0 sym=_ZThn40_N17Unk_HkGroupFilterD1Ev
// @func 0x00a6cfc0 sym=_ZN17Unk_HkGroupFilterD0Ev
// @func 0x00a6d000 sym=_ZThn16_N17Unk_HkGroupFilterD0Ev
// @func 0x00a6d040 sym=_ZThn24_N17Unk_HkGroupFilterD0Ev
// @func 0x00a6d080 sym=_ZThn32_N17Unk_HkGroupFilterD0Ev
// @func 0x00a6d0c0 sym=_ZThn40_N17Unk_HkGroupFilterD0Ev
Unk_HkGroupFilter::~Unk_HkGroupFilter()
{
}

// INFERRED: occupied group numbers. Zero is reserved, even after a release of zero.
static U64 g_1759290[64];

// @func 0x00a6d100
U32 sub_0a6d100()
{
    g_1759290[0] |= 1;
    for (U32 word = 0; word < 64; ++word) {
        U64 used = g_1759290[word];
        U64 bit = ~used & (used + 1);
        if (!bit)
            continue;
        U32 leading = 0;
        for (U64 scan = bit; !(scan >> 63); scan = (scan << 1) | 1)
            ++leading;
        g_1759290[word] = used | bit;
        return word * 64 + 63 - leading;
    }
    return 0;
}

// @func 0x00a6d1a0
void sub_0a6d1a0(U32 group)
{
    U64 word = group >> 6;
    g_1759290[word] &= ~(U64(1) << (group - word * 64));
}

// @func 0x00a6d1d0
void sub_0a6d1d0()
{
    memset(g_1759290, 0, sizeof(g_1759290));
    g_1759290[0] = 1;
}

// @func 0x00a6d260
U32 Unk_HkGroupFilter::sub_0a6d260(U32 root, U32 child) const
{
    U32 layer = child & 63;
    U32 id = (child >> 6) & 127;
    U32 reject = (child >> 13) & 127;
    if (!layer) layer = root & 63;
    if (!id) id = (root >> 6) & 127;
    if (!reject) reject = (root >> 13) & 127;
    return (root & 0xfff00000) | layer | (id << 6) | (reject << 13);
}

static inline U32 RootInfo(const Unk_HkCdBody& body)
{
    return static_cast<const Unk_HkCollidable*>(body.GetRoot())->m_filterInfo;
}

// @func 0x00a6d2c0
U32 Unk_HkGroupFilter::sub_0a6d2c0(U32& out, const Unk_HkCdBody& body) const
{
    out = 0;
    out = RootInfo(body);
    return 1;
}

// UNRESOLVED: concrete input/dispatcher and shape subclass types. The dispatch table
// starts at +0x220, indexed by the shape's byte at +0xc. In the 0x400000 case the
// shape supplies the container via its vtable instead of embedding it at +0x18.
static inline U32 ShapeFlags(const void* input, const Unk_HkShape* shape)
{
    const char* dispatcher = *static_cast<const char* const*>(input);
    return reinterpret_cast<const U32*>(dispatcher + 0x220)[shape->m_type];
}

static inline const Unk_HkShapeContainer* Container(const Unk_HkShape* shape, U32 flags)
{
    if (flags & 0x40000)
        return reinterpret_cast<const Unk_HkShapeContainer*>(reinterpret_cast<const char*>(shape) + 0x18);
    typedef const Unk_HkShapeContainer* (*Slot78)(const Unk_HkShape*);
    return (*reinterpret_cast<const Slot78* const*>(shape))[0x78 / 8](shape);
}

// @func 0x00a6d2f0
// Return the source of the unmerged info: 2 child, 1 root, 0 neither.
U32 Unk_HkGroupFilter::sub_0a6d2f0(U32& out, const void* input, const Unk_HkCdBody& body,
                                   const Unk_HkShapeContainer* container, U32 key) const
{
    out = 0;
    if (container) {
        out = container->vf_28(key);
        return 2;
    }
    const Unk_HkCdBody* child = &body;
    while (const Unk_HkCdBody* parent = child->m_parent) {
        const Unk_HkShape* shape = static_cast<const Unk_HkShape*>(parent->m_shape);
        U32 flags = ShapeFlags(input, shape);
        if (flags & (0x40000 | 0x400000)) {
            const Unk_HkShapeContainer* c = Container(shape, flags);
            out = c->vf_28(child->m_shapeKey);
            return 2;
        }
        if (flags & 0x2000000) {
            child = body.GetRoot();
            break;
        }
        if (flags & 0x4000000)
            return 0;
        child = parent;
    }
    out = static_cast<const Unk_HkCollidable*>(child)->m_filterInfo;
    return 1;
}

// @func 0x00a6d3d0
// Read the root before any virtual call. Unlike the raw lookup, both stop flags
// select root info here. The first repeats a walk from the original parent.
U32 Unk_HkGroupFilter::sub_0a6d3d0(const void* input, const Unk_HkCdBody& body,
                                   const Unk_HkShapeContainer* container, U32 key) const
{
    U32 root = RootInfo(body);
    if (container)
        return sub_0a6d260(root, container->vf_28(key));
    const Unk_HkCdBody* child = &body;
    while (const Unk_HkCdBody* parent = child->m_parent) {
        const Unk_HkShape* shape = static_cast<const Unk_HkShape*>(parent->m_shape);
        U32 flags = ShapeFlags(input, shape);
        if (flags & (0x40000 | 0x400000)) {
            const Unk_HkShapeContainer* c = Container(shape, flags);
            return sub_0a6d260(root, c->vf_28(child->m_shapeKey));
        }
        if (flags & 0x2000000) {
            (void)body.m_parent->GetRoot();
            break;
        }
        if (flags & 0x4000000)
            break;
        child = parent;
    }
    return root;
}

// @func 0x00a6d4f0
Unk_HkBool Unk_HkGroupFilter::sub_0a6d4f0(U32 a, U32 b) const
{
    if ((a & 0xfff00000) != 0 && ((a ^ b) & 0xfff00000) == 0) {
        U32 idA = (a >> 6) & 127;
        U32 idB = (b >> 6) & 127;
        U32 rejectB = (b >> 13) & 127;
        if (idA == rejectB && rejectB)
            return false;
        U32 rejectA = (a >> 13) & 127;
        if (rejectA && idB == rejectA)
            return false;
    }
    return (field_48[a & 63] >> (b & 63)) & 1;
}

// @func 0x00a6d550
// @func 0x00a6d5b0 sym=_ZThn16_N17Unk_HkGroupFilter5vf_28ERK16Unk_HkCollidableS2_
Unk_HkBool Unk_HkGroupFilter::vf_28(const Unk_HkCollidable& a, const Unk_HkCollidable& b)
{
    return sub_0a6d4f0(a.m_filterInfo, b.m_filterInfo);
}

// @func 0x00a6d610
// @func 0x00a6d770 sym=_ZThn24_N17Unk_HkGroupFilter5vf_38EPKvRK12Unk_HkCdBodyS4_RK20Unk_HkShapeContainerS7_jj
Unk_HkBool Unk_HkGroupFilter::vf_38(const void* input, const Unk_HkCdBody& a, const Unk_HkCdBody& b,
                                    const Unk_HkShapeContainer& ca, const Unk_HkShapeContainer& cb,
                                    U32 keyA, U32 keyB)
{
    U32 rootA = RootInfo(a);
    U32 infoA = sub_0a6d260(rootA, ca.vf_28(keyA));
    U32 rootB = RootInfo(b);
    return sub_0a6d4f0(infoA, sub_0a6d260(rootB, cb.vf_28(keyB)));
}

// @func 0x00a6d780
// @func 0x00a6d870 sym=_ZThn24_N17Unk_HkGroupFilter5vf_30EPKvS1_RK12Unk_HkCdBodyRK20Unk_HkShapeContainerj
Unk_HkBool Unk_HkGroupFilter::vf_30(const void* input, const void* p2, const Unk_HkCdBody& b,
                                    const Unk_HkShapeContainer& container, U32 key)
{
    U32 infoA = sub_0a6d3d0(input, *static_cast<const Unk_HkCdBody*>(p2), NULL, 0);
    U32 rootB = RootInfo(b);
    return sub_0a6d4f0(infoA, sub_0a6d260(rootB, container.vf_28(key)));
}

// @func 0x00a6d960
// @func 0x00a6d9e0 sym=_ZThn32_N17Unk_HkGroupFilter5vf_48EPKvRK11Unk_HkShapeRK20Unk_HkShapeContainerj
Unk_HkBool Unk_HkGroupFilter::vf_48(const void* p1, const Unk_HkShape& shape,
                                    const Unk_HkShapeContainer& container, U32 key)
{
    U32 child = container.vf_28(key);
    return sub_0a6d4f0(static_cast<const U32*>(p1)[0x20 / 4], child);
}

// @func 0x00a6da60
// @func 0x00a6dac0 sym=_ZThn40_N17Unk_HkGroupFilter5vf_50EPKvRK16Unk_HkCollidable
Unk_HkBool Unk_HkGroupFilter::vf_50(const void* p1, const Unk_HkCollidable& c)
{
    return sub_0a6d4f0(static_cast<const U32*>(p1)[0x24 / 4], c.m_filterInfo);
}

// @func 0x00a6db20
void Unk_HkGroupFilter::sub_0a6db20(U64 a, U64 b)
{
    for (U32 i = 0; i < 64; ++i) {
        U64 bit = U64(1) << i;
        if (a & bit) field_48[i] |= b;
        if (b & bit) field_48[i] |= a;
    }
}

// @func 0x00a6db60
void Unk_HkGroupFilter::sub_0a6db60(U32 a, U32 b)
{
    field_48[a] |= U64(1) << b;
    field_48[b] |= U64(1) << a;
}

// @func 0x00a6db90
void Unk_HkGroupFilter::sub_0a6db90(U32 a, U32 b)
{
    field_48[a] &= ~(U64(1) << b);
    field_48[b] &= ~(U64(1) << a);
}

// @func 0x00a6dbc0
void Unk_HkGroupFilter::sub_0a6dbc0(U64 a, U64 b)
{
    for (U32 i = 0; i < 64; ++i) {
        U64 bit = U64(1) << i;
        if (a & bit) field_48[i] &= ~b;
        if (b & bit) field_48[i] &= ~a;
    }
}
