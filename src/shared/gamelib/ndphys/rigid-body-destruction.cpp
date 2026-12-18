// shared/src/gamelib/ndphys/rigid-body-destruction.cpp (TU 963, 0x946150..0x947ef1, 19 functions).
// Reconstruction by o55-gphys-4.  Path from the assert file string.
//
// Game rigid bodies (Unk_RigidBodyData, the 0x120-byte RigidBody) whose physics body carries a
// library breakable body (physics body +0xe8): queries over the breakable shape hierarchy
// (children at +0x60 / +0x68, id through +0x70), the breakable predicate, point-impulse
// requests handed to 0x9477b0, re-initialisation with a new physics body, and the conversion
// of a library 3x4 transform to rotation + translation.
//
// setupBrokenShape and BreakableBodySetup are assert function names.
// Additional recovery by phys10. External physics library calls remain declarations.
//
// RigidBody members outside the shared Unk_RigidBodyData view (unk/ndphys.h) are reached through
// the offset helpers below: +0x80 listener object, +0x98 composite body, +0xac flag word,
// +0xf2 byte, +0x104 flag byte.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"         // Process, Unk_ProcessFromHandle
#include "unk/startup.h"         // Unk_AllocContext
#include "unk/corelib-memory.h"  // operator new (size, context)
#include "unk/simd-vec.h"        // Unk_Mat44, sub_0cd1060
#include "unk/ndphys.h"
#include "unk/assert.h"
#include "unk/anim-layer.h"
#include "unk/game-object.h"
#include "unk/gamelib-script.h"

// ---- RigidBody members (offsets [V], roles [I]) ------------------------------------------------

template <class F> static inline F VSlot(const void* pObj, U32 off)
{
    return *(F*)(*(const U8* const*)pObj + off);
}
static inline U32 BodyFlags(const Unk_RigidBodyData* pBody) { return *(const U32*)((const U8*)pBody + 0xac); }
static inline void* BodyListener(const Unk_RigidBodyData* pBody) { return *(void* const*)((const U8*)pBody + 0x80); }
static inline void* BodyComposite(const Unk_RigidBodyData* pBody) { return *(void* const*)((const U8*)pBody + 0x98); }
static inline U8 BodyByteF2(const Unk_RigidBodyData* pBody) { return *((const U8*)pBody + 0xf2); }
static inline U8& BodyByte104(Unk_RigidBodyData* pBody) { return *((U8*)pBody + 0x104); }
static inline U8 HkMotionType(const Unk_HkRigidBody* pHk) { return *((const U8*)pHk + 0x15c); }

// File-local view of *p (no other TU reads it): a 3-bit field in bits 4..6 of byte +0x0c, read
// with 8-bit shift and mask [V 0x946150-0x946156].  INFERRED layout; bits 0..3 and 7 UNRESOLVED.
struct Unk_946150Rec
{
    U8 pad_00[0x0c];
    U8 m_0c_lo : 4;
    U8 m_kind  : 3;
};

// @func 0x00946150
// Two counts from bits 4..6 of byte +0x0c of *p (0: both g_1520a70; 1: n + 1, or g_1520a70 when
// useGlobal, and 0; 2: n + 1 and 0; 3: n + 1 and g_1520a70; other kinds write nothing).  No
// callers in the image; roles UNRESOLVED.
void sub_0946150(const void* p, bool useGlobal, I32 n, I32* pOut0, I32* pOut1)
{
    switch (((const Unk_946150Rec*)p)->m_kind) {
    case 0:
        *pOut0 = *pOut1 = g_1520a70;
        break;
    case 1:
        *pOut0 = useGlobal ? g_1520a70 : n + 1;
        *pOut1 = 0;
        break;
    case 2:
        *pOut0 = n + 1;
        *pOut1 = 0;
        break;
    case 3:
        *pOut0 = n + 1;
        *pOut1 = g_1520a70;
        break;
    }
}

// @func 0x00946690
// Library 3x4 transform to rotation quaternion + translation (matrix rows: the rotation columns
// with w = 0, then the translation with w = 1).
void sub_0946690(const Unk_HkTransform* pXf, Unk_HkQTransform* pOut)
{
    pOut->m_translation = pXf->m_translation;
    Unk_Mat44 m;
    m.row[0].m = _mm_blend_ps(pXf->m_col[0], _mm_setzero_ps(), 8);
    m.row[1].m = _mm_blend_ps(pXf->m_col[1], _mm_setzero_ps(), 8);
    m.row[2].m = _mm_blend_ps(pXf->m_col[2], _mm_setzero_ps(), 8);
    m.row[3].m = _mm_blend_ps(pXf->m_translation, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    Unk_Vec4 q;
    sub_0cd1060(&q, m);
    pOut->m_rotation = q.m;
}

// @func 0x00946fa0
// Breakable body of a body whose flag field (+0xac bits 13..15) is 3, else NULL.
Unk_HkBreakableBody* sub_0946fa0(const Unk_RigidBodyData* pBody)
{
    if ((BodyFlags(pBody) & 0xe000) != 0x6000)
        return NULL;
    if (pBody->m_pHkBody == NULL)
        return NULL;
    return Unk_HkBreakable(pBody->m_pHkBody);
}

// @func 0x00947490
// Re-initialises the body around pHkBody: keeps the owner process, composite body, listener,
// layer bytes and bit 0 of +0x56, notifies the listener (+0x10, when flag bits 16..17 are set) and
// the composite body (OnApplyMotionType, when the motion kind is not 0), releases the old physics
// body (0x904440) and sets up again (0x946fd0).
void sub_0947490(Unk_RigidBodyData* pBody, Unk_HkRigidBody* pHkBody)
{
    Process* pOwner = Unk_ProcessFromHandle(pBody->field_88, pBody->field_90);
    void* pComposite = BodyComposite(pBody);
    void* pListener = BodyListener(pBody);
    const bool flag56 = pBody->field_56 & 1;
    const U8 layerHi = BodyByteF2(pBody);
    const U16 layer = pBody->m_layer;
    if (pListener && (BodyFlags(pBody) & 0x30000))
        VSlot<void (*)(void*, Unk_RigidBodyData*, I32)>(pListener, 0x10)(pListener, pBody, 0);
    const I32 kind = sub_08e97a0(pBody);
    if (kind)
        OnApplyMotionType(BodyComposite(pBody), pBody, kind, 0);
    sub_0904440(pBody);
    sub_0946fd0(pBody, pOwner, pComposite, pHkBody, layerHi, flag56, layer, pListener);
}

// @func 0x009475d0
// First id (>= 0) found depth-first in the shape hierarchy; -1 when none.
I32 sub_09475d0(const Unk_HkBreakableShape* pShape)
{
    const I32 n = pShape->m_numChildren;
    if (n != 0) {
        for (I32 i = 0; i < n; i++) {
            const I32 id = sub_09475d0(pShape->m_children[i].m_pShape);
            if (id >= 0)
                return id;
        }
        return -1;
    }
    if (pShape->field_23 == 1)
        return -1;
    return *pShape->field_70->field_18;
}

// @func 0x00947650
// Whether a shape of the hierarchy carries id.
bool sub_0947650(const Unk_HkBreakableShape* pShape, I32 id)
{
    const I32 n = pShape->m_numChildren;
    if (n != 0) {
        for (I32 i = 0; i < n; i++) {
            if (sub_0947650(pShape->m_children[i].m_pShape, id))
                return true;
        }
        return false;
    }
    if (pShape->field_23 == 1)
        return false;
    return *pShape->field_70->field_18 == id;
}

// @func 0x009476d0
I32 sub_09476d0(const Unk_RigidBodyData* pBody)
{
    if (pBody->m_pHkBody && Unk_HkBreakable(pBody->m_pHkBody))
        return sub_09475d0(Unk_HkBreakable(pBody->m_pHkBody)->m_pShape);
    return -1;
}

// @func 0x00947700
bool sub_0947700(const Unk_RigidBodyData* pBody, I32 id)
{
    if (pBody->m_pHkBody) {
        if (Unk_HkBreakable(pBody->m_pHkBody))
            return sub_0947650(Unk_HkBreakable(pBody->m_pHkBody)->m_pShape, id);
        return false;
    }
    return false;
}

// @func 0x00947730
// Breakable predicate (also inlined at the start of 0x9477b0).
bool sub_0947730(const Unk_RigidBodyData* pBody)
{
    const Unk_HkRigidBody* pHk = pBody->m_pHkBody;
    if (pHk == NULL)
        return false;
    if ((BodyFlags(pBody) & 0xe000) != 0x6000)
        return false;
    if (pBody->m_pNode != NULL)
        return true;
    if (Unk_HkBreakable(pHk)->m_pShape->m_numChildren != 0)
        return true;
    if ((HkMotionType(pHk) | 1) != 5)
        return false;
    const Unk_HkBreakableShape* pShape = Unk_HkBreakable(pHk)->m_pShape;
    if (pShape->field_23 == 1)
        return false;
    if (pShape->field_20 & 0x10)
        return false;
    return Unk_HkBreakable(pHk)->field_60 != NULL;
}

// @func 0x00947be0
// Point impulse at the body's position: a, b, f splatted, 100.0; the two flags in a 2-byte
// block (context 0xc) when either is set.
void sub_0947be0(Unk_RigidBodyData* pBody, const Unk_Vec4* pA, const Unk_Vec4* pB, bool flag0, bool flag1, float f)
{
    Unk_ImpulseRequest req;
    req.m_point = pBody->AsBody()->m_loc.m_pos;
    req.field_10 = *pA;
    req.field_20 = *pB;
    req.field_30.m = _mm_set1_ps(f);
    req.field_40.m = _mm_set1_ps(100.0f);
    req.field_50.m = _mm_setzero_ps();
    req.field_60.m = _mm_setzero_ps();
    req.field_70 = 0x40;
    req.field_78 = NULL;
    if (flag0 || flag1) {
        Unk_AllocContext ctx = { 0xc };
        Unk_ImpulseFlags* pFlags = new (&ctx) Unk_ImpulseFlags;
        pFlags->field_01_b0 = flag0;
        pFlags->field_01_b1 = flag1;
        req.field_78 = pFlags;
    }
    BodyByte104(pBody) |= 1;
    sub_09477b0(pBody, &req);
}

// @func 0x00947cb0
// Point impulse at *pPoint: (0, 1, 0, 1), *pV * 0.5, 10001.0, 100.0, 1.0.
void sub_0947cb0(Unk_RigidBodyData* pBody, const Unk_Vec4* pPoint, const Unk_Vec4* pV)
{
    Unk_ImpulseRequest req;
    req.m_point = *pPoint;
    req.field_10.m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f);
    req.field_20.m = _mm_mul_ps(pV->m, _mm_set1_ps(0.5f));
    req.field_30.m = _mm_set1_ps(10001.0f);
    req.field_40.m = _mm_set1_ps(100.0f);
    req.field_50.m = _mm_set1_ps(1.0f);
    req.field_60.m = _mm_setzero_ps();
    req.field_70 = 0x40;
    req.field_78 = NULL;
    BodyByte104(pBody) |= 1;
    sub_09477b0(pBody, &req);
}

// @func 0x00947eb0
// Count over the breakable shape hierarchy (0x910590); 0 without a breakable body.  No callers.
I32 sub_0947eb0(const Unk_RigidBodyData* pBody)
{
    I32 count = 0;
    if (pBody->m_pHkBody && Unk_HkBreakable(pBody->m_pHkBody)) {
        sub_0910590(Unk_HkBreakable(pBody->m_pHkBody)->m_pShape, &count);
        return count;
    }
    return 0;
}

#define RBD_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/rigid-body-destruction.cpp"

template<class T> static inline T& Field963(void* p, size_t offset)
{
    return *(T*)((U8*)p + offset);
}

// Parent and child-index stacks in setupBrokenShape both start with eight
// entries and reserve one 128-byte router block each.
template<class T> struct ShapeStack963 {
    T* data;
    I32 count, capacity;
    T* original;
    I32 reserved;
    ShapeStack963() : data(nullptr), count(0), capacity(0x80000000u), reserved(8)
    {
        auto router = tls_m018;
        auto top = Field963<U8*>(router, 0x18);
        if (Field963<I32>(router, 0x10) >= 128 && top + 128 <= Field963<U8*>(router, 0x20)) {
            Field963<U8*>(router, 0x18) = top + 128;
            original = (T*)top;
        } else {
            original = (T*)sub_0e25270(router, 128);
        }
        data = original;
        capacity |= 8;
    }
    void push(T x)
    {
        if (count == (capacity & 0x3fffffff))
            sub_0e1c080(&g_1c06680, this, sizeof(T));
        data[count++] = x;
    }
    T pop() { return data[--count]; }
    ~ShapeStack963()
    {
        if (data == original)
            count = 0;
        auto router = tls_m018;
        I32 size = (reserved * sizeof(T) + 127) & ~127u;
        if (Field963<I32>(router, 0x10) >= size &&
            Field963<U8*>(router, 0x18) == (U8*)original + size &&
            Field963<void*>(router, 0x28) != original)
            Field963<void*>(router, 0x18) = original;
        else
            sub_0e25650(router, original, size);
        count = 0;
        if (capacity >= 0)
            g_1c06680.m_vptr->vf_28(&g_1c06680, data, capacity * sizeof(T));
    }
};

// @func 0x009461b0
uintptr_t setupBrokenShape(Unk_HkShape* shape, int32_t index, Unk_HkBreakableShape* parent)
{
    uintptr_t result = Field963<uintptr_t>(shape, 16);
    if (result)
        return result;
    switch (Field963<U8>(shape, 12)) {
    case 10:
    case 11:
        result = setupBrokenShape(Field963<Unk_HkShape*>(shape, 0x28), index, nullptr);
        break;
    case 14:
        result = setupBrokenShape(Field963<Unk_HkShape*>(shape, 0x20), index, nullptr);
        break;
    case 8: {
        ShapeStack963<Unk_HkBreakableShape*> parents;
        ShapeStack963<I32> indices;
        I32 child = 0;
        using NumChildren = I32(*)(Unk_HkShape*);
        for (I32 i = 0; i < VSlot<NumChildren>(shape, 0xb8)(shape); ++i) {
            auto children = Field963<U8*>(shape, 0x28);
            auto value = setupBrokenShape(Field963<Unk_HkShape*>(children, i * 32), index, nullptr);
            I32 group = 0, mask = 0;
            if (parent) {
                while (child >= parent->m_numChildren) {
                    RECON_ASSERTF(parents.count > 0, "bshapeParents.getSize() > 0", RBD_FILE,
                                  "setupBrokenShape", 0x65, "Physics collision and destruction hierarchy mismatch");
                    parent = parents.pop();
                    child = indices.pop();
                }
                auto current = parent->m_children[child++].m_pShape;
                while (Field963<U8>(Field963<void*>(current, 0x10), 12) == 8) {
                    parents.push(parent);
                    indices.push(child);
                    parent = current;
                    current = parent->m_children[0].m_pShape;
                    child = 1;
                }
                if (auto info = Field963<void*>(current, 0x88))
                    sub_0946150(info, false, index, &group, &mask);
            }
            sub_0f3d790(shape, i, (U32(group) << 6) | (U32(mask) << 13));
            if (!i)
                result = value;
            else if (result != value)
                result = 0;
        }
        break;
    }
    }
    Field963<uintptr_t>(shape, 16) = result;
    return result;
}

struct Joint963 {
    I32 id;
    U8 pad[12];
    Locator local;
};

static inline Unk_HkQTransform JointTransform963(const Locator& loc)
{
    Unk_HkQTransform transform;
    transform.m_rotation = loc.m_rot.m;
    transform.m_translation = loc.m_pos.m;
    return transform;
}

// @func 0x00946700
void sub_0946700(Unk_RigidBodyData* body, Unk_HkBreakableShape* shape)
{
    auto node = shape;
    I32 joint = -1;
    while (joint < 0) {
        for (I32 i = 0; i < node->m_numChildren; ++i) {
            auto candidate = node->m_children[i].m_pShape;
            if (candidate->field_23 == 1 || (candidate->field_20 & 16)) {
                node = candidate;
                if (Field963<I32>(node->field_70, 32) == 1)
                    joint = *node->field_70->field_18;
                break;
            }
        }
    }
    auto data = shape->field_70;
    auto& entries = Field963<Joint963*>(data, 0x18);
    auto& count = Field963<U32>(data, 0x20);
    for (U32 i = 0; i < count; ++i) {
        if (entries[i].id == joint) {
            Locator loc = entries[i].local;
            entries[i].id = entries[0].id;
            entries[i].local = entries[0].local;
            entries[0].id = joint;
            entries[0].local = loc;
            break;
        }
    }
    Process* owner = Unk_ProcessFromHandle(body->field_88, body->field_90);
    auto joints = (Unk_AnimDataSub28*)((U8*)sub_07dea90(owner) + 0x28);
    auto root = JointTransform963(entries[0].local);
    Unk_Mat44 matrix;
    sub_09f6ee0(joints, &matrix, joint);
    Unk_HkQTransform base, offset;
    sub_0946690((const Unk_HkTransform*)&matrix, &base);
    sub_0e22060(&offset, &base, &root);
    for (U32 i = 1; i < count; ++i) {
        auto local = JointTransform963(entries[i].local);
        sub_09f6e60(joints, &matrix, sub_09f6e20(joints, entries[i].id));
        Unk_HkQTransform parent, result;
        sub_0946690((const Unk_HkTransform*)&matrix, &parent);
        sub_0e21620(&result, &offset, &local);
        sub_0e21620(&result, &parent, &result);
        entries[i].local = Locator(result.m_translation, result.m_rotation);
    }
}

// @func 0x00946a70
bool BreakableBodySetup(Unk_RigidBodyData* body)
{
    Field963<U32>(body, 0xac) = (BodyFlags(body) & ~0xe000u) | 0x6000;
    Field963<void*>(body->m_pHkBody, 0x138) = nullptr;
    RECON_ASSERT(!(Field963<U8>(body->m_pHkBody, 0x41) & 0xf7),
                 "(m_pHkBody->getCollidable()->m_forceCollideOntoPpu & (~hkpCollidable::FORCE_PPU_SHAPE_UNCHECKED)) == 0",
                 RBD_FILE, "BreakableBodySetup", 0xf7);
    if (Field963<U8>(&g_16982c0, 0x5d4))
        Field963<U8>(body->m_pHkBody, 0x41) = 1;
    auto breakable = Unk_HkBreakable(body->m_pHkBody);
    auto shape = breakable->m_pShape;
    auto& info = Field963<void*>(body, 0xe8);
    info = Field963<void*>(shape, 0x88);
    auto owner = Unk_ProcessFromHandle(body->field_88, body->field_90);
    U32 id = sub_07e53d0((NdGameObject*)owner);
    I32 group = BodyByteF2(body) + 1, mask = 0;
    auto& layer = Field963<U16>(body, 0xf0);
    if (info) {
        sub_0946150(info, !shape->m_numChildren, BodyByteF2(body), &group, &mask);
        if (auto proto = Field963<void*>(body, 0xf8)) {
            U32 filter = Field963<U32>(body->m_pHkBody, 0x4c);
            if ((filter >> 6) & 127)
                group = (filter >> 6) & 127;
            if ((filter >> 13) & 127)
                mask = (filter >> 13) & 127;
            if ((layer == 3 || layer == 4) && (Field963<U8>(proto, 32) & 15) == 9)
                layer = layer == 3 ? 9 : 11;
        }
    } else {
        setupBrokenShape(Field963<Unk_HkShape*>(body->m_pHkBody, 32), BodyByteF2(body), shape);
    }
    auto entity = body->m_pHkBody;
    Field963<U32>(entity, 0x4c) = (id << 20) | (U32(mask) << 13) | (U32(group) << 6) | layer;
    __builtin_memcpy((U8*)body + 0xbc, (U8*)entity + 0x230, 12);
    __builtin_memcpy((U8*)body + 0xb0, (U8*)entity + 0x240, 12);
    Field963<U32>(body, 0xa4) = U32(Field963<U16>(entity, 0x214)) << 16;
    Field963<U32>(body, 0xa8) = U32(Field963<U16>(entity, 0x216)) << 16;
    LinkToHavokBody(body->AsBody());
    if (!shape->field_70) {
        auto world = Field963<void*>(&g_16982c0, 0x560);
        VSlot<void(*)(void*, void*)>(shape, 0x48)(shape, Field963<void*>(world, 0x18));
    }
    if ((shape->field_23 == 1 || (shape->field_20 & 16)) && (!info || (shape->field_20 & 4)))
        sub_0946700(body, shape);
    if (shape->field_20 & 4) {
        auto listener = Field963<void*>(&g_16982c0, 0x568);
        auto listeners = Field963<void**>(breakable, 0x50);
        U16 count = Field963<U16>(breakable, 0x58);
        U16 i = 0;
        while (i < count && listeners[i] != listener)
            ++i;
        if (i == count)
            sub_0e3b530(breakable, listener);
    }
    return true;
}

static void Owner963(Unk_RigidBodyData* body, Process* owner, void* composite)
{
    body->field_88 = owner ? owner->m_pHandle : nullptr;
    body->field_90 = owner ? owner->field_8c : 0;
    Field963<void*>(body, 0x98) = composite;
}

static void Tree963(Unk_RigidBodyData* body, Process* owner)
{
    I32 tree = sub_0a7a0e0(&g_1769bb0, owner);
    sub_0a6c590(body->AsBody(), tree < 4 ? 0 : tree == 4 ? 1 : 2);
}

static const U8* Properties963(Unk_HkBreakableShape* shape)
{
    auto p = (const U8*)sub_0e3afc0((U8*)shape + 0x78, 0xf0001013);
    return p ? p + 16 : nullptr;
}

// @func 0x00946dd0
bool sub_0946dd0(Unk_RigidBodyData* body, Process* owner, void* composite,
                 Unk_HavokProtoBreakable* proto, U8 index)
{
    auto game = body->AsBody();
    Verify(game);
    sub_0904290(game, sub_08e4250());
    bool result = false;
    if (sub_08e4250()) {
        Field963<U8>(body, 0xf2) = index;
        Owner963(body, owner, composite);
        if (owner) {
            Field963<void*>(body, 0xf8) = proto;
            auto source = Field963<Unk_HkRigidBody*>(proto->m_pRoot, 0x30);
            if (source) {
                g_16982c0.field_b8 = "RigidBodyCreate";
                sub_08e4320();
                using Clone = Unk_HkRigidBody*(*)(Unk_HkRigidBody*);
                body->m_pHkBody = VSlot<Clone>(source, 0x40)(source);
                sub_08e43c0();
                g_16982c0.field_b8 = nullptr;
                auto breakable = Unk_HkBreakable(body->m_pHkBody);
                Field963<U32>(body, 0xac) = (BodyFlags(body) & 0xff83ffffu) |
                                            ((Field963<U8>(source, 0x4a) & 31u) << 18);
                BreakableBodySetup(body);
                sub_0905dc0(game, true, false);
                Tree963(body, owner);
                auto props = Properties963(breakable->m_pShape);
                U32 value = props ? sub_0e3aa90(props, 0xf0240009, 1) : 0;
                BodyByte104(body) = (BodyByte104(body) & ~0x70) | ((value & 7) << 4);
                result = true;
            }
        }
    }
    sub_090f040(game);
    return result;
}

static inline __m128 Cross963(__m128 a, __m128 b)
{
    return _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(a, 0xc9), _mm_permute_ps(b, 0xd2)),
                      _mm_mul_ps(_mm_permute_ps(a, 0xd2), _mm_permute_ps(b, 0xc9)));
}

static inline __m128 Rotate963(__m128 q, __m128 p, bool inverse)
{
    auto scale = _mm_add_ps(_mm_xor_ps(g_1c06690[16], _mm_set1_ps(-0.0f)), UnkV_Splat3(_mm_mul_ps(q, q)));
    auto v = _mm_add_ps(_mm_mul_ps(q, _mm_dp_ps(q, p, 0x7f)), _mm_mul_ps(p, scale));
    v = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), inverse ? Cross963(p, q) : Cross963(q, p)), v);
    return _mm_add_ps(v, v);
}

static __m128 BodyOrigin963(__m128* motion, int i)
{
    __m128 columns[3];
    sub_0e20300(columns, motion + 6 + i);
    auto v = motion[8];
    auto xy = _mm_add_ps(_mm_mul_ps(columns[0], UnkV_Splat0(v)), _mm_mul_ps(columns[1], UnkV_Splat1(v)));
    return _mm_sub_ps(motion[4 + i], _mm_add_ps(_mm_mul_ps(columns[2], UnkV_Splat2(v)), xy));
}

static Locator Pose963(const Unk_HkQTransform& xf, __m128 p, __m128 r, __m128 radius)
{
    auto q = xf.m_rotation;
    auto rot = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(r), q),
                          _mm_add_ps(_mm_mul_ps(r, UnkV_Splat3(q)), Cross963(q, r)));
    rot = _mm_blend_ps(rot, _mm_sub_ps(UnkV_Splat3(_mm_mul_ps(r, q)), _mm_dp_ps(q, r, 0x7f)), 8);
    auto pos = _mm_add_ps(Rotate963(q, p, false), xf.m_translation);
    return Locator(_mm_blend_ps(pos, radius, 8), rot);
}

// @func 0x00946fd0
void sub_0946fd0(Unk_RigidBodyData* body, Process* owner, void* composite, Unk_HkRigidBody* entity,
                 uint8_t index, bool flag56, uint16_t layer, void* listener)
{
    auto game = body->AsBody();
    Verify(game);
    sub_0904290(game, true);
    Field963<U8>(body, 0xaf) |= 8;
    BodyByte104(body) &= ~4;
    Field963<U16>(body, 0xf0) = layer;
    Field963<U8>(body, 0xf2) = index;
    Owner963(body, owner, composite);
    body->m_pHkBody = entity;
    sub_0e26c80(entity);
    auto motion = Field963<__m128*>(body->m_pHkBody, 0x30);
    auto d = _mm_dp_ps(motion[8], motion[8], 0x7f);
    auto inv = _mm_rsqrt_ps(d);
    auto refine = _mm_sub_ps(_mm_set1_ps(3), _mm_mul_ps(inv, _mm_mul_ps(d, inv)));
    inv = _mm_mul_ps(_mm_mul_ps(inv, _mm_set1_ps(0.5f)), refine);
    auto length = _mm_andnot_ps(_mm_cmple_ps(d, _mm_setzero_ps()), _mm_mul_ps(d, inv));
    auto radius = _mm_set1_ps(_mm_cvtss_f32(length) + Field963<float>(motion, 0xa0));
    auto& current = Field963<Locator>(body, 0);
    auto& previous = Field963<Locator>(body, 0x20);
    current.m_pos.m = _mm_blend_ps(current.m_pos.m, radius, 8);
    previous.m_pos.m = _mm_blend_ps(previous.m_pos.m, radius, 8);
    auto origin = BodyOrigin963(motion, 0);
    // Both translations use the first origin in the image. Rotation uses
    // the corresponding end of the swept transform for each sample.
    BodyOrigin963(motion, 1);
    previous = Pose963(g_16982c0.m_ws.m_qPrev, origin, motion[6], radius);
    current = Pose963(g_16982c0.m_ws.m_qTrans, origin, motion[7], radius);
    Field963<U8>(body, 0xad) |= 1;
    sub_0e26c80(Unk_HkBreakable(body->m_pHkBody));
    entity = body->m_pHkBody;
    U8 type = HkMotionType(entity);
    U32 kind = 2;
    if (type == 5) {
        body->field_56 = (body->field_56 & ~1) | flag56;
        kind = 1 + flag56;
        Field963<U32>(body, 0xac) = (BodyFlags(body) & 0xefffffff) | (U32(flag56) << 28);
    } else if (type != 4) {
        kind = 3;
        if ((Field963<U8>(entity, 0x4a) & ~1) == 2)
            Field963<U16>(body, 0xf0) = 9;
    }
    sub_0929bc0(entity);
    BreakableBodySetup(body);
    Tree963(body, owner);
    if (type != 5) {
        auto parent = Field963<Unk_CompositeBodyData*>(owner, 0x210);
        sub_091a390(parent, game, sub_0907c10(game));
    }
    Field963<void*>(body, 0x80) = listener;
    if (((BodyFlags(body) >> 16) & 3) != kind) {
        if (listener)
            VSlot<void(*)(void*, Unk_RigidBodyData*, U32)>(listener, 16)(listener, body, kind);
        Field963<U32>(body, 0xac) = (BodyFlags(body) & 0xfffcffff) | (kind << 16);
        OnApplyMotionType(Field963<void*>(owner, 0x210), body, 0, kind);
    }
    sub_090a7e0(game);
    sub_090f040(game);
}

struct Unk_Impulse963 {
    Unk_HkRigidBody* entity;
    void* field_08;
    __m128 point;
    __m128 impulse;
    __m128 params;
    float field_40;
    float field_44;
    U32 field_48;
    U32 pad_4c;
    __m128 field_50;
    __m128 direction;
    void* field_70;
    U32 flags;
    U32 pad_7c;
    Unk_ImpulseFlags* extra;
};

// @func 0x009477b0
bool sub_09477b0(Unk_RigidBodyData* body, const Unk_ImpulseRequest* req)
{
    if (!sub_0947730(body) || !(_mm_cvtss_f32(req->field_30.m) > 1.1920928955078125e-7f))
        return false;
    if ((BodyByte104(body) & 0x60) && (req->field_70 & 0x20)) {
        auto props = Properties963(Unk_HkBreakable(body->m_pHkBody)->m_pShape);
        if (!props || _mm_cvtss_f32(req->field_30.m) >=
                      Field963<float>(Field963<void*>(Unk_HkBreakable(body->m_pHkBody)->m_pShape, 24), 12) ||
            (U32)sub_0e3aa90(props, 0xf0240007, 0)) {
            U8 flags = BodyByte104(body);
            BodyByte104(body) = (flags & ~0x70) | ((flags + 0x70) & 0x70);
            return false;
        }
    }
    if (BodyByte104(body) & 4) {
        sub_08e3df0();
        sub_0903d50(body->AsBody());
        sub_08e40f0();
    }
    auto& ws = g_16982c0.m_ws;
    auto& xf = ws.m_qTrans;
    auto point = Rotate963(xf.m_rotation, _mm_sub_ps(req->m_point.m, xf.m_translation), true);
    auto direction = req->field_10.m;
    sub_0e24cf0(&direction, &xf.m_rotation, &direction);
    Unk_Impulse963 event = {};
    event.entity = body->m_pHkBody;
    event.point = point;
    event.field_50 = point;
    event.direction = _mm_blend_ps(direction, _mm_setzero_ps(), 8);
    event.field_40 = _mm_cvtss_f32(req->field_40.m);
    event.field_48 = 0xffffffff;
    __m128 force = req->field_60.m;
    __m128 scale = req->field_20.m;
    float gain = 10000.0f;
    if (_mm_cvtss_f32(force) > 0) {
        __m128 denom = _mm_max_ps(scale, _mm_set1_ps(0.001f));
        __m128 inv = _mm_rcp_ps(denom);
        __m128 correction = _mm_sub_ss(_mm_setzero_ps(),
            _mm_add_ss(_mm_mul_ps(denom, inv), _mm_set_ss(-1.0f)));
        gain = _mm_cvtss_f32(_mm_mul_ss(force, _mm_add_ss(inv, _mm_mul_ss(inv, correction))));
    } else {
        force = _mm_mul_ps(scale, _mm_set1_ps(gain));
    }
    event.impulse = _mm_mul_ps(force, direction);
    event.field_44 = _mm_cvtss_f32(_mm_sub_ss(req->field_30.m, scale));
    float finalValue = gain * _mm_cvtss_f32(_mm_mul_ss(scale, req->field_50.m));
    event.params = _mm_setr_ps(gain, 0.3f, 1000.0f, finalValue);
    event.flags = req->field_70 | 1;
    event.extra = req->field_78;

    sub_08e3df0();
    if (BodyFlags(body) & 2) {
        sub_08ea790(body, &xf, body->m_pHkBody);
        Field963<U32>(body, 0xac) &= ~2u;
    }
    if (BodyFlags(body) & 4) {
        sub_08ea8f0(body, &ws, body->m_pHkBody);
        Field963<U8>(body, 0xac) &= ~4;
    }
    U32 previous = Field963<U32>(body, 0x50);
    sub_0e64b40(Field963<void*>(&g_16982c0, 0x560), &event);
    sub_08e40f0();
    return previous != Field963<U32>(body, 0x50);
}

static float UnpackSpeed963(U8 code)
{
    if (!code)
        return 0;
    U32 bits = (U32(g_113f750[code]) << 12) + 0x3b800000;
    float value;
    __builtin_memcpy(&value, &bits, sizeof(value));
    return value;
}

// @func 0x00947d40
bool sub_0947d40(Unk_RigidBodyData* body)
{
    if (!body->m_pHkBody || !Unk_HkBreakable(body->m_pHkBody))
        return false;
    alignas(16) U8 properties[0x50] = {};
    sub_0e3d880(Unk_HkBreakable(body->m_pHkBody)->m_pShape, properties);
    if (Field963<float>(properties, 4) == 0.0f)
        return false;
    alignas(16) U8 config[0xe0];
    sub_0f6bb90(config);
    sub_0fdfb50(properties, config);
    auto motion = Unk_HkReferencedObject::operator new(0x140);
    sub_0f6d380(motion);
    Field963<void*>(motion, 0x128) = nullptr;
    Field963<const U8*>(motion, 0) = vt_014e88a8 + 16;
    auto entity = (U8*)body->m_pHkBody;
    sub_0f69f60(3, entity + 0x1a0, entity + 0x1e0, Field963<float>(properties, 4),
                properties + 0x20, properties + 0x10,
                UnpackSpeed963(entity[0x21a]), UnpackSpeed963(entity[0x21b]), motion);
    Field963<void*>(body->m_pHkBody, 0x278) = motion;
    return true;
}
