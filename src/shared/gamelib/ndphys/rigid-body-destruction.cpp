// shared/src/gamelib/ndphys/rigid-body-destruction.cpp (TU 963, 0x946150..0x947ef1, 19 functions).
// Reconstruction by o55-gphys-4.  Path from the assert file string.
//
// Game rigid bodies (Unk_RigidBodyData, the 0x120-byte RigidBody) whose physics body carries a
// library breakable body (physics body +0xe8): queries over the breakable shape hierarchy
// (children at +0x60 / +0x68, id through +0x70), the breakable predicate, point-impulse
// requests handed to 0x9477b0, re-initialisation with a new physics body, and the conversion
// of a library 3x4 transform to rotation + translation.
//
// Names with image evidence: none in the functions reconstructed here (setupBrokenShape and
// BreakableBodySetup are assert function names of left-out functions).
//
// Left out (claims released), library destruction / motion code not reconstructed faithfully in
// this batch:
//   0x9461b0 setupBrokenShape (1236 bytes, library arrays), 0x946700 (873), 0x946a70
//   BreakableBodySetup (862), 0x946dd0 (459), 0x946fd0 (1215, body initialisation),
//   0x9477b0 (1057, point impulse into the destruction world), 0x947d40 (368, inlined library
//   motion construction).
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

// @func 0x00946150
// Two counts from bits 4..6 of byte +0x0c of *p (0: both g_1520a70; 1: n + 1, or g_1520a70 when
// useGlobal, and 0; 2: n + 1 and 0; 3: n + 1 and g_1520a70; other kinds write nothing).  No
// callers in the image; roles UNRESOLVED.
void sub_0946150(const void* p, bool useGlobal, I32 n, I32* pOut0, I32* pOut1)
{
    switch ((*((const U8*)p + 0x0c) >> 4) & 7) {
    case 0:
        *pOut1 = g_1520a70;
        *pOut0 = g_1520a70;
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
