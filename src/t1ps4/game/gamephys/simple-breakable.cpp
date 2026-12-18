// t1ps4/src/game/gamephys/simple-breakable.cpp (TU 350, 0x2b95e0..0x2bb8db, 30 functions).
// Reconstruction by o55-gmisc-1 (partial: 22 of 30).  Path from the assert file string of
// GetJointsFromBreakableHierarchy (0x2bb612).
//
// SimpleBreakable: an NdSimpleObject (type record "SimpleBreakable", parent "NdSimpleObject",
// vtable 0x149e618, 0x420 bytes, process heap 0xc000) whose composite body holds Havok breakable
// bodies; its snapshot class SimpleBreakableSnapshot (parent "NdGameObjectSnapshot", vtable
// 0x149eca8, 0x140 bytes) is refreshed for the net code, which also reads the broken joints
// (GetBrokenJoints, at most kMaxNetBrokenPieces = 0x40).  A small listener class (vtable
// 0x149e5d8, 8 bytes, Havok heap allocated; base vtable 0x14e7da8 in TU of 0x913200) overrides
// slot +0x10 (0x2b99c0).
//
// Names: SimpleBreakable, SimpleBreakableSnapshot, NdSimpleObject, NdGameObjectSnapshot (type
// records), GetJointsFromBreakableHierarchy, GetBrokenJoints (assert function names),
// kMaxNetBrokenPieces, pGShape, m_jointData, m_joint (assert text).
//
// Original bug kept: GetJointsFromBreakableHierarchy recurses into the same shape (not its
// children) once per child.
//
// Remaining eight functions recovered by phys10. Event and callback layouts inferred.
#include <stddef.h>
#include <math.h>
#include "unk/memory.h"
#include "unk/msg.h"
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"       // ProcessSnapshot, Unk_TypeRecordIsA, sub_0bebbc0
#include "unk/ndlib-util.h"    // Unk_TypeRecord
#include "unk/game-object.h"   // NdSimpleObject, NdGameObjectSnapshot
#include "unk/game-net.h"      // Unk_NetIsNetGame
#include "unk/ndphys.h"        // Unk_CompositeBodyData, Unk_HkBreakableShape, sub_0946fa0, tls_m018

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define SIMPLE_BREAKABLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/gamephys/simple-breakable.cpp"

// rigid-body-destruction.cpp (TU 963): breakable body of a body (flags +0xac bits 13..15 == 3).
Unk_HkBreakableBody* sub_0946fa0(const Unk_RigidBodyData* pBody);

static const uint32_t kMaxNetBrokenPieces = 0x40;   // [N] assert text; 'bufferSize >= ...' is > 0x3f [V]

Unk_TypeRecord g_158b378;   // type record "SimpleBreakableSnapshot" (size 0x140) [N]
Unk_TypeRecord g_158b408;   // type record "SimpleBreakable" (size 0xc000 heap) [N]

// ---------------------------------------------------------------------------
// Classes (file-local: no other TU names them).
// ---------------------------------------------------------------------------

// Listener (vtable 0x149e5d8, 6 slots, 8 bytes [I]).  Slots +0x18..+0x28 are empty inline
// virtuals shared with the base vtable 0x14e7da8.  Allocated from the Havok heap (operator delete
// frees 8 bytes through tls_m018, with a NULL check).
class Unk_SimpleBreakableListener
{
public:
    virtual ~Unk_SimpleBreakableListener();   // +0x00 0x2b95e0 (empty), +0x08 0x2bb730
    // UNRESOLVED: signature (abi: rsi read, rdi unused; tail-calls the base slot 0x913d40).
    virtual void vf_10(void* a);              // +0x10 0x2b99c0
    virtual void vf_18();                     // +0x18 0x2bb780 empty
    virtual void vf_20();                     // +0x20 0x2bb790 empty
    virtual void vf_28();                     // +0x28 0x2bb7a0 empty

    static void operator delete(void* p)
    {
        if (p)
            tls_m018->m_pHeap->BlockFree(p, 8);
    }
};

class SimpleBreakableSnapshot : public NdGameObjectSnapshot
{
public:
    explicit SimpleBreakableSnapshot(Process* pOwner)
        : NdGameObjectSnapshot(pOwner, StringToStringId("SimpleBreakableSnapshot", true))
    {
        field_130 = 0;
        field_138 = 0;
    }

    U64 field_130;   // +0x130 [V 0x2b96ae] 0
    U32 field_138;   // +0x138 [V 0x2b96b9] 0
    U32 pad_13c;
};

class SimpleBreakable : public NdSimpleObject
{
public:
    SimpleBreakable() {}
    virtual ~SimpleBreakable();                                   // +0x000 D1 0x2bb7b0, +0x008 D0 0x2bb7c0
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x2ba220
    virtual void vf_78(Unk_Event* pEvent);                        // +0x078 0x2ba3b0
    virtual ProcessSnapshot* vf_170();                            // +0x170 0x2b9940
    virtual void RefreshSnapshot(ProcessSnapshot* pSnapshot);     // +0x178 0x2b9780

    void sub_02ba260();                                           // 0x2ba260

    U8 pad_410[0x10];   // size 0x420 [V factory]
};

// Flag word of a game rigid body (+0xac, Unk_RigidBodyData bit fields read as one dword) [V].
static inline uint32_t BodyFlags(const Unk_RigidBodyData* pBody)
{
    return *(const uint32_t*)((const uint8_t*)pBody + 0xac);
}

static inline Unk_CompositeBodyData* CompositeBody(const NdGameObject* pObj)
{
    return (Unk_CompositeBodyData*)pObj->field_210;
}

// pGShape (Unk_HkBreakableShapeData) m_jointData: pointer at +0x18 (first word m_joint), size at
// +0x20 [V 0x2bb5ee..0x2bb5f8]; the size lies past the declared view.
static inline int32_t JointDataSize(const Unk_HkBreakableShapeData* p)
{
    return *(const int32_t*)((const uint8_t*)p + 0x20);
}

// Inlined query of 0x2b98c0 / 0x2bb4b0.
static inline Unk_RigidBodyData* FindBrokenBody(const NdGameObject* pObj)
{
    Unk_CompositeBodyData* pBody = CompositeBody(pObj);
    if (!pBody)
        return NULL;
    for (uint32_t i = 0; i < pBody->m_numBodies; ++i) {
        Unk_RigidBodyData* pRb = &pBody->m_pBodies[i];
        Unk_HkBreakableBody* pBreakable = sub_0946fa0(pRb);
        if (pBreakable && pBreakable->m_pShape->field_23 != 1 && (pBreakable->m_pShape->field_20 & 0x10))
            return pRb;
    }
    return NULL;
}

// @func 0x002b95e0 sym=_ZN27Unk_SimpleBreakableListenerD1Ev
// Empty (the listener's complete destructor).
Unk_SimpleBreakableListener::~Unk_SimpleBreakableListener()
{
}

// @func 0x002b95f0 sym=_ZL31SimpleBreakableSnapshot_FactoryPvS_
// Name: DB 'SimpleBreakableSnapshot::$TypeFactory' [string-evidence: type record].
__attribute__((used)) static void* SimpleBreakableSnapshot_Factory(void* a, void* b)
{
    if (b == NULL)
        b = operator new(sizeof(SimpleBreakableSnapshot));
    return new (b) SimpleBreakableSnapshot((Process*)a);
}

// @func 0x002b96d0
// INFERRED: create the snapshot of a breakable through the type record.
ProcessSnapshot* sub_02b96d0(SimpleBreakable* pObj)
{
    return (ProcessSnapshot*)sub_0bebbc0(&g_158b378, pObj, NULL);
}

// @func 0x002b96f0
// Type record of SimpleBreakableSnapshot.
Unk_TypeRecord* sub_02b96f0()
{
    return &g_158b378;
}

// @func 0x002b9700
// Checked downcast to SimpleBreakableSnapshot.
SimpleBreakableSnapshot* sub_02b9700(ProcessSnapshot* p)
{
    return (p && Unk_TypeRecordIsA(p->m_pTypeRecord, &g_158b378)) ? (SimpleBreakableSnapshot*)p : NULL;
}

// @func 0x002b9740
// Same body (INFERRED: const overload).
const SimpleBreakableSnapshot* sub_02b9740(const ProcessSnapshot* p)
{
    return (p && Unk_TypeRecordIsA(p->m_pTypeRecord, &g_158b378)) ? (const SimpleBreakableSnapshot*)p : NULL;
}

// @func 0x002b98c0
// First body of the composite body whose breakable shape has bit 0x10 of +0x20 set (shapes
// with field_23 == 1 skipped), else NULL.  Role of the bit [I]: broken.
Unk_RigidBodyData* sub_02b98c0(const NdGameObject* pObj)
{
    return FindBrokenBody(pObj);
}

// @func 0x002b9940
ProcessSnapshot* SimpleBreakable::vf_170()
{
    return (ProcessSnapshot*)sub_0bebbc0(&g_158b378, this, NULL);
}

// @func 0x002b9960
// Predicate on a breakable shape against a joint list {flag, count, joints[count]}: false for
// field_23 == 1; true when list[0] is set, when the shape has no +0x88 object, or when it has
// children; false when bit 0 of +0x88 -> +0xc is set or the list is empty; otherwise whether the
// shape's joint (field_70 -> m_jointData[0]) is in the list.  UNRESOLVED: role (no callers; the
// +0x88 object is undeclared).
bool sub_02b9960(const Unk_HkBreakableShape* pShape, const uint8_t* pList)
{
    if (pShape->field_23 == 1)
        return false;
    if (pList[0] != 0)
        return true;
    const uint8_t* p88 = *(const uint8_t* const*)((const uint8_t*)pShape + 0x88);   // [V 0x2b9971]
    if (!p88)
        return true;
    if (p88[0xc] & 1)
        return false;
    if (pShape->m_numChildren != 0)
        return true;
    int64_t n = pList[1];
    if (n == 0)
        return false;
    int32_t joint = pShape->field_70->field_18[0];
    for (int64_t i = 0; i < n; ++i) {
        if (pList[2 + i] == joint)
            return true;
    }
    return false;
}

// @func 0x002ba1c0 sym=_ZL23SimpleBreakable_FactoryPvS_
// Name: DB 'SimpleBreakable::$TypeFactory' [string-evidence: type record].
__attribute__((used)) static void* SimpleBreakable_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(SimpleBreakable));
    return new (b) SimpleBreakable();
}

// @func 0x002ba220
// Init: the NdSimpleObject Init; in a network game a successful Init also runs 0x2ba260.
I32 SimpleBreakable::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const I32 result = NdSimpleObject::vf_60(pInfo);
    // Q14: Test the saved network state alongside the initialisation result.
    const bool netGame = Unk_NetIsNetGame();
    if (result <= 0 && netGame)
        sub_02ba260();
    return result;
}

// @func 0x002bb1f0
// Intersection of two boxes {min, max}: a.min = max(a.min, b.min), a.max = min(a.max, b.max)
// (per lane, through compare + blend).
void sub_02bb1f0(Unk_Vec4* a, const Unk_Vec4* b)
{
    __m128 lo = a[0].m;
    __m128 bLo = b[0].m;
    a[0] = _mm_blendv_ps(lo, bLo, _mm_cmplt_ps(lo, bLo));
    __m128 hi = a[1].m;
    __m128 bHi = b[1].m;
    a[1] = _mm_blendv_ps(hi, bHi, _mm_cmplt_ps(bHi, hi));
}

// @func 0x002bb4b0
// No broken body (0x2b98c0 inlined).
bool sub_02bb4b0(const NdGameObject* pObj)
{
    return FindBrokenBody(pObj) == NULL;
}

// @func 0x002bb530
// Whether some body is of the breakable kind (flags +0xac bits 13..15 == 3) and has no hierarchy
// node (+0xf8).
bool sub_02bb530(const NdGameObject* pObj)
{
    Unk_CompositeBodyData* pBody = CompositeBody(pObj);
    if (!pBody)
        return false;
    for (uint32_t i = 0; i < pBody->m_numBodies; ++i) {
        const Unk_RigidBodyData* pRb = &pBody->m_pBodies[i];
        if ((BodyFlags(pRb) & 0xe000) == 0x6000 && pRb->m_pNode == NULL)
            return true;
    }
    return false;
}

// @func 0x002bb590
// Name: DB 'GetJointsFromBreakableHierarchy' [string-evidence].  Appends the joint of a leaf shape
// (field_70 -> m_jointData[0].m_joint, asserted < 256) to pJoints.  Original bug kept: for a shape
// with children it recurses into the same shape once per child.
void GetJointsFromBreakableHierarchy(const Unk_HkBreakableShape* pShape, uint8_t* pJoints, uint8_t* pCount)
{
    if (pShape->m_numChildren != 0) {
        for (int32_t i = 0; i < pShape->m_numChildren; ++i)
            GetJointsFromBreakableHierarchy(pShape, pJoints, pCount);
    } else if (pShape->field_23 != 1) {
        const Unk_HkBreakableShapeData* pGShape = pShape->field_70;
        RECON_ASSERT(pGShape && JointDataSize(pGShape) == 1 && pGShape->field_18[0] < 256,
                     "pGShape && pGShape->m_jointData.getSize() == 1 && pGShape->m_jointData[0].m_joint < 256",
                     SIMPLE_BREAKABLE_FILE, "GetJointsFromBreakableHierarchy", 0x304);
        pJoints[(*pCount)++] = (uint8_t)pGShape->field_18[0];
    }
}

// @func 0x002bb660
// Name: DB 'GetBrokenJoints' [string-evidence].  Collects the joints of every broken breakable
// body (the shapes 0x2b98c0 skips: bit 0x10 clear) into pJoints; returns their number.
uint32_t GetBrokenJoints(const NdGameObject* pObj, uint8_t* pJoints, uint32_t bufferSize)
{
    RECON_ASSERT(bufferSize >= kMaxNetBrokenPieces, "bufferSize >= kMaxNetBrokenPieces", SIMPLE_BREAKABLE_FILE,
                 "GetBrokenJoints", 0x311);
    Unk_CompositeBodyData* pBody = CompositeBody(pObj);
    if (!pBody)
        return 0;
    uint8_t count = 0;
    for (uint32_t i = 0; i < pBody->m_numBodies; ++i) {
        Unk_HkBreakableBody* pBreakable = sub_0946fa0(&pBody->m_pBodies[i]);
        if (pBreakable && pBreakable->m_pShape->field_23 != 1 && !(pBreakable->m_pShape->field_20 & 0x10))
            GetJointsFromBreakableHierarchy(pBreakable->m_pShape, pJoints, &count);
    }
    return count;
}

// @func 0x002bb730 sym=_ZN27Unk_SimpleBreakableListenerD0Ev
// Deleting destructor: the empty destructor, then the Havok heap free of 8 bytes.

// @func 0x002bb780
void Unk_SimpleBreakableListener::vf_18()
{
}

// @func 0x002bb790
void Unk_SimpleBreakableListener::vf_20()
{
}

// @func 0x002bb7a0
void Unk_SimpleBreakableListener::vf_28()
{
}

// Complete destructor: NdSimpleObject's (a jump to NdDrawableObject's); deleting destructor.
// @func 0x002bb7b0 sym=_ZN15SimpleBreakableD1Ev
// @func 0x002bb7c0 sym=_ZN15SimpleBreakableD0Ev
SimpleBreakable::~SimpleBreakable()
{
}

template<class T> static inline T& Field350(void* obj, size_t offset)
{
    return *(T*)((U8*)obj + offset);
}

template<class T> static inline T Slot350(void* obj, size_t offset)
{
    return Field350<T>(Field350<void*>(obj, 0), offset);
}

U32 g_158b368;
alignas(Unk_SimpleBreakableListener) U8 g_158b370[sizeof(Unk_SimpleBreakableListener)];

// @func 0x002b9780
void SimpleBreakable::RefreshSnapshot(ProcessSnapshot* snapshot)
{
    auto dest = sub_02b9700(snapshot);
    RECON_ASSERT(snapshot, "pSnapshot", SIMPLE_BREAKABLE_FILE, "RefreshSnapshot", 0x46);
    auto body = FindBrokenBody(this);
    RigidBodyHandle handle;
    sub_0a6dec0(&handle, (RigidBody*)body);
    dest->field_138 = handle.m_id;
    dest->field_130 = (U64)handle.m_pBody;
    NdGameObject::RefreshSnapshot(snapshot);
}

struct Unk_Pieces350 {
    Unk_HkBreakableShapeChild* data;
    I32 count, capacity;
    void append(const Unk_HkBreakableShapeChild& piece)
    {
        if (count == (capacity & 0x3fffffff))
            sub_0e1c080(&g_1c06680, this, 0x40);
        __builtin_memcpy(data + count++, &piece, 0x34);
    }
    void remove(I32 i)
    {
        if (i != --count)
            data[i] = data[count];
    }
};

struct Unk_Options350 {
    U8 mode;
    U8 flags;
    U8* joints;
};

// @func 0x002b99c0
void Unk_SimpleBreakableListener::vf_10(void* event)
{
    auto opts = Field350<Unk_Options350*>(event, 0x20);
    if (!opts || (opts->mode != 1 && opts->mode != 2)) {
        sub_0913d40(this, (Unk_PieceEvent936*)event);
        if (!opts || opts->mode != 3)
            return;
        auto leaves = Field350<Unk_Pieces350**>(event, 8)[0];
        auto list = opts->joints;
        for (I32 i = 0; i < leaves->count; ++i) {
            auto shape = leaves->data[i].m_pShape;
            if (Field350<U8*>(shape, 0x88)[12] & 1) {
                list[0] = 1;
                list[1] = 0;
                break;
            }
            list[2 + list[1]++] = (U8)*shape->field_70->field_18;
        }
        return;
    }
    auto list = opts->joints;
    auto arrays = Field350<Unk_Pieces350**>(event, 8);
    auto leaves = arrays[0];
    auto pending = arrays[1];
    auto parents = arrays[2];
    I32 first = parents->count;
    I32 remaining = pending->count;
    for (I32 i = 0; i < leaves->count;) {
        auto& piece = leaves->data[i];
        if (sub_02b9960(piece.m_pShape, list)) {
            ++i;
            continue;
        }
        if (opts->mode == 1)
            Field350<U8>(&piece, 0x28) = 0;
        pending->append(piece);
        leaves->remove(i);
    }
    for (I32 i = 0; i < remaining;) {
        const auto& piece = pending->data[i];
        if (!sub_02b9960(piece.m_pShape, list)) {
            ++i;
            continue;
        }
        (piece.m_pShape->m_numChildren ? parents : leaves)->append(piece);
        pending->remove(i);
        --remaining;
    }
    for (I32 i = first; i < parents->count; ++i) {
        auto shape = parents->data[i].m_pShape;
        for (I32 j = 0; j < shape->m_numChildren; ++j) {
            auto& parent = parents->data[i];
            auto& child = shape->m_children[j];
            alignas(16) Unk_HkBreakableShapeChild piece = {};
            piece.m_pShape = child.m_pShape;
            U8 a = Field350<U8>(&parent, 0x28), b = Field350<U8>(&child, 0x28);
            Field350<U8>(&piece, 0x28) = a > b ? a : b;
            Field350<U16>(&piece, 0x2a) = 0xffff;
            sub_0e21620(&piece, &parent, &child);
            Field350<U16>(&piece, 0x2a) = i ? 0xffff : j;
            Field350<U32>(&piece, 0x2c) = Field350<U32>(&parent, 0x2c);
            Field350<U16>(&piece, 0x32) = i;
            // The predicate here tests the parent, not the new entry.
            auto target = !sub_02b9960(shape, list) ? pending :
                          piece.m_pShape->m_numChildren ? parents : leaves;
            target->append(piece);
        }
    }
    if (list[0]) {
        for (I32 i = 0; i < leaves->count; ++i) {
            auto info = Field350<U8*>(leaves->data[i].m_pShape, 0x88);
            if (info[12] & 1) {
                if (info[12] & 4)
                    sub_0913550(Field350<Unk_HkBreakableBody*>(Field350<void*>(event, 0), 0x78),
                                Field350<U16>(info, 8));
                break;
            }
        }
    }
    Field350<bool>(event, 0x18) = true;
}

static bool HasListener350(void* manager, void* listener)
{
    auto listeners = Field350<void**>(manager, 0x20);
    for (U16 i = 0; i < Field350<U16>(manager, 0x28); ++i)
        if (listeners[i] == listener)
            return true;
    return false;
}

// @func 0x002ba260
void SimpleBreakable::sub_02ba260()
{
    auto composite = CompositeBody(this);
    if (!composite)
        return;
    for (U32 i = 0; i < composite->m_numBodies; ++i) {
        auto body = composite->m_pBodies + i;
        auto breakable = sub_0946fa0(body);
        if (!breakable)
            continue;
        auto world = sub_09131f0();
        auto manager = Field350<void*>(breakable, 0x10);
        if (!manager)
            manager = Field350<void*>(world, 0x20);
        if (HasListener350(manager, g_1520920))
            sub_0e4d4c0(manager, g_1520920);
        if (!HasListener350(manager, g_158b370))
            sub_0e4d470(manager, g_158b370);
        Field350<U8>(body, 0x104) &= ~2;
        sub_090bd60(body->AsBody(), false);
    }
}

// @func 0x002bb7e0
void sub_02bb7e0()
{
    g_158b368 = 0;
    new (g_158b370) Unk_SimpleBreakableListener;
    const char* snapshot = "SimpleBreakableSnapshot";
    U32 id = StringToStringId(snapshot, true);
    sub_0beb8e0(&g_158b378, (void*)snapshot, id, SimpleBreakableSnapshot_Factory, 0x140,
                StringToStringId("NdGameObjectSnapshot", true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0, &g_158b378, g_1520448);
    const char* object = "SimpleBreakable";
    id = StringToStringId(object, true);
    sub_0beb8e0(&g_158b408, (void*)object, id, SimpleBreakable_Factory, 0xc000,
                StringToStringId("NdSimpleObject", true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0, &g_158b408, g_1520448);
}

static Unk_HkTransform ChildTransform350(Unk_HkBreakableShapeChild& piece)
{
    Unk_HkTransform transform;
    transform.m_translation = Field350<__m128>(&piece, 16);
    sub_0e20300(transform.m_col, (__m128*)&piece);
    return transform;
}

static void Bounds350(Unk_HkBreakableShape* shape, const Unk_HkTransform& transform,
                      const Unk_Vec4* limits, Unk_Vec4* bounds)
{
    auto collision = Field350<Unk_HkShape*>(shape, 16);
    using GetAabb = void(*)(Unk_HkShape*, const Unk_HkTransform*, float, Unk_Vec4*);
    Slot350<GetAabb>(collision, 0x28)(collision, &transform, 0, bounds);
    sub_02bb1f0(bounds, limits);
}

// @func 0x002bb230
bool sub_02bb230(Unk_HkRigidBody* body, const Unk_Vec4* limits, Unk_HkTransform* transform,
                 Unk_HkBreakableShape** selected)
{
    sub_0e20a70(transform, (Unk_HkTransform*)((U8*)body + 0x170));
    *selected = Unk_HkBreakable(body)->m_pShape;
    while ((*selected)->m_numChildren > 0) {
        I32 indices[256];
        float weights[256];
        U32 count = 0;
        float sum = 0;
        for (U32 i = 0; i < (U32)(*selected)->m_numChildren; ++i) {
            auto& child = (*selected)->m_children[i];
            auto shape = child.m_pShape;
            if (shape->field_23 == 1)
                continue;
            auto info = Field350<U8*>(shape, 0x88);
            if (info && (info[12] & 1))
                continue;
            Unk_HkTransform xf;
            xf.sub_0e20990(*transform, ChildTransform350(child));
            Unk_Vec4 bounds[2];
            Bounds350(child.m_pShape, xf, limits, bounds);
            auto d = _mm_sub_ps(bounds[1].m, bounds[0].m);
            float volume = (_mm_cvtss_f32(d) * _mm_cvtss_f32(UnkV_Splat1(d))) * _mm_cvtss_f32(UnkV_Splat2(d));
            if (volume > 0) {
                indices[count] = i;
                sum += volume;
                weights[count++] = sum;
                if (count == 256)
                    break;
            }
        }
        if (!count)
            return false;
        float pick = sub_0c6f700() * sum;
        U32 i = 0;
        while (i < count && !(weights[i] >= pick))
            ++i;
        auto& child = (*selected)->m_children[indices[i]];
        auto local = ChildTransform350(child);
        sub_0e20a70(transform, &local);
        *selected = child.m_pShape;
    }
    return true;
}

// @func 0x002bacb0
void sub_02bacb0(SimpleBreakable* obj, float strength, float scale, const Unk_Vec4* direction,
                 float elevation, float spread, float verticalSpread, const Unk_Vec4* bounds)
{
    Unk_RigidBodyData* body = nullptr;
    for (U32 i = 0; i < CompositeBody(obj)->m_numBodies; ++i) {
        if (sub_0947730(CompositeBody(obj)->m_pBodies + i)) {
            body = CompositeBody(obj)->m_pBodies + i;
            break;
        }
    }
    if (!body)
        return;
    Locator loc = obj->m_boundFrame.GetLocatorWs();
    auto entity = body->m_pHkBody;
    auto inverse = UnkQ_Conj(loc.m_rot.m);
    Unk_HkTransform xf;
    xf.m_translation = UnkQ_Rotate(inverse, _mm_sub_ps(_mm_setzero_ps(), loc.m_pos.m));
    sub_0e20300(xf.m_col, &inverse);
    Unk_Vec4 limits[2] = { bounds[0], bounds[1] };
    sub_08e4320();
    auto center = Field350<__m128>(entity, 0x1c0);
    Unk_HkBreakableShape* shape;
    bool ok = sub_02bb230(entity, limits, &xf, &shape);
    __m128 point;
    if (ok) {
        Unk_Vec4 box[2];
        Bounds350(shape, xf, bounds, box);
        __m128 extent = _mm_sub_ps(box[1].m, box[0].m);
        float x = sub_0c6f700();
        float y = sub_0c6f700();
        float z = sub_0c6f700();
        auto sample = _mm_add_ps(box[0].m, _mm_mul_ps(_mm_setr_ps(x, y, z, 0), extent));
        Unk_950Contact hit;
        Unk_Vec4 center(sample);
        ok = sub_0929830(Field350<Unk_HkShape*>(shape, 16), &xf, &center, &hit, 10000.0f);
        point = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, hit.point), loc.m_pos.m);
    }
    sub_08e43c0();
    if (!ok)
        return;
    auto dir = direction->m;
    if ((_mm_movemask_ps(_mm_cmpeq_ps(dir, _mm_setzero_ps())) & 7) == 7)
        dir = _mm_sub_ps(point, center);
    else
        dir = UnkQ_Rotate(loc.m_rot.m, dir);
    float azimuth = atan2f(_mm_cvtss_f32(UnkV_Splat2(dir)), _mm_cvtss_f32(dir));
    azimuth += (2 * sub_0c6f700() - 1) * spread * 3.14159274f;
    float c = cosf(azimuth);
    float s = sinf(azimuth);
    float pitch = asinf(elevation);
    float up = sinf(pitch + (sub_0c6f700() - 0.5f) * verticalSpread * 3.14159274f);
    __m128 horizontal = _mm_blend_ps(dir, _mm_setr_ps(c, 0, s, 0), 7);
    Unk_ImpulseRequest req;
    req.m_point.m = point;
    req.field_10.m = _mm_blend_ps(_mm_mul_ps(horizontal, _mm_set1_ps(1 - up * up)), _mm_set1_ps(up), 2);
    req.field_20.m = _mm_set1_ps(scale);
    req.field_30.m = _mm_set1_ps(strength);
    req.field_40.m = req.field_50.m = req.field_60.m = _mm_setzero_ps();
    req.field_70 = 8;
    req.field_78 = nullptr;
    sub_09477b0(body, &req);
}

// @func 0x002ba9a0
void sub_02ba9a0(SimpleBreakable* obj, void* src, void** other, void** selected)
{
    using Clone = void*(*)(void*);
    auto body = FindBrokenBody(obj);
    if (!body || !(Field350<U8>(body, 0x104) & 1)) {
        *other = Slot350<Clone>(src, 16)(src);
        return;
    }
    auto entity = body->m_pHkBody;
    *other = Slot350<Clone>(src, 16)(src);
    *selected = Slot350<Clone>(src, 16)(src);
    auto& otherCount = Field350<U32>(*other, 0xb4);
    auto& selectedCount = Field350<U32>(*selected, 0xb4);
    otherCount = selectedCount = 0;
    U32 hits = 0;
    auto lo = _mm_setzero_ps(), hi = _mm_setzero_ps();
    for (U32 i = 0; i < Field350<U32>(src, 0xb4); ++i) {
        U8* entry = (U8*)src + 0xc0 + i * 0x50;
        if (entity && Field350<void*>(entry, 0x40) == entity) {
            auto p = _mm_loadu_ps((float*)entry);
            if (!selectedCount) {
                __builtin_memcpy((U8*)*selected + 0xc0, entry, 0x4c);
                selectedCount = 1;
                lo = hi = p;
            } else {
                lo = _mm_min_ps(lo, p);
                hi = _mm_max_ps(hi, p);
            }
            ++hits;
        } else {
            __builtin_memcpy((U8*)*other + 0xc0 + (otherCount++) * 0x50, entry, 0x4c);
        }
    }
    if (hits > 1) {
        auto extent = _mm_sub_ps(hi, lo);
        auto half = _mm_set1_ps(0.5f);
        _mm_storeu_ps((float*)((U8*)*selected + 0xc0), _mm_add_ps(lo, _mm_mul_ps(extent, half)));
        Field350<float>(*selected, 0x86c) *= hits;
        auto sq = _mm_mul_ps(extent, extent);
        auto d = UnkV_Splat0(_mm_add_ps(UnkV_Splat2(sq), _mm_add_ps(sq, UnkV_Splat1(sq))));
        auto inv = _mm_rsqrt_ps(d);
        auto delta = _mm_sub_ps(_mm_set1_ps(1), _mm_mul_ps(d, _mm_mul_ps(inv, inv)));
        inv = _mm_add_ps(inv, _mm_mul_ps(_mm_mul_ps(inv, half), delta));
        auto length = _mm_and_ps(_mm_cmpge_ps(d, _mm_set1_ps(1.17549435e-38f)), _mm_mul_ps(d, inv));
        Field350<float>(*selected, 0x874) += 0.25f * _mm_cvtss_f32(length);
    }
}

static void Apply350(SimpleBreakable* obj, void* data, Unk_ImpulseRequest* req)
{
    auto handler = Field350<void*>(obj, 0x2d8);
    using Apply = void(*)(void*, SimpleBreakable*, void*, Unk_ImpulseRequest*);
    Slot350<Apply>(handler, 0x40)(handler, obj, data, req);
}

// @func 0x002ba3b0
void SimpleBreakable::vf_78(Unk_Event* event)
{
    auto param = [event](int i) -> Unk_BoxedValue* {
        return event->m_numParams > i ? event->m_params + i : &g_17697c0;
    };
    switch (event->m_message) {
    case 0x0539335e: {
        if (!Unk_NetIsNetGame())
            break;
        auto src = Unk_AsBoxed(param(0))->GetPointer();
        if (!src || !Field350<void*>(this, 0x2d8) || (Field350<U32>(src, 0xa4) & ~2u))
            break;
        ScopedTempAllocator temp("", 0, "");
        void* other = nullptr;
        if (sub_03f3780(g_15d5d40) || (Field350<U8>(src, 0x878) & 4)) {
            void* selected = nullptr;
            sub_02ba9a0(this, src, &other, &selected);
            src = selected;
        }
        if (src && Field350<U32>(src, 0xb4)) {
            if (sub_03f3780(g_15d5d40)) {
                U8 results[2 + kMaxNetBrokenPieces];
                results[0] = results[1] = 0;
                Unk_Options350 options = {3, 0, results};
                Unk_ImpulseRequest req;
                req.field_40.m = req.field_50.m = req.field_60.m = _mm_setzero_ps();
                req.field_70 = 0;
                req.field_78 = (Unk_ImpulseFlags*)&options;
                Apply350(this, src, &req);
                if (Field350<U32>(src, 0xa4))
                    SendNetEventBreakableAttackExplosionWithResults(this, src, results);
                else
                    SendNetEventBreakableAttackProjectileWithResults(this, src, results);
            } else if (Field350<U32>(src, 0xa4)) {
                sub_0432ec0(this, src);
            } else {
                SendNetEventBreakableAttackProjectile(this, src);
            }
        }
        if (other && Field350<U32>(other, 0xb4))
            Apply350(this, other, nullptr);
        return;
    }
    case 0x2524f878: {
        auto body = FindBrokenBody(this);
        if (!body)
            break;
        auto list = (U8*)Unk_AsBoxed(param(0))->GetPointer();
        Unk_Options350 options = {1, 1, list};
        Unk_ImpulseRequest req;
        req.m_point.m = Field350<__m128>(body, 0);
        req.field_10.m = req.field_20.m = _mm_setzero_ps();
        req.field_30.m = _mm_set1_ps(*list ? 10001.0f : 9000.0f);
        req.field_40.m = _mm_set1_ps(100.0f);
        req.field_50.m = req.field_60.m = _mm_setzero_ps();
        req.field_70 = 0;
        req.field_78 = (Unk_ImpulseFlags*)&options;
        sub_09477b0(body, &req);
        break;
    }
    case 0x32330453: {
        auto range = (const float*)param(0)->m_value;
        float strength = range[0] + (range[1] - range[0]) * sub_0c6f700();
        Unk_Vec4 bounds[2];
        if (event->m_numParams >= 6) {
            bounds[0] = *(const Unk_Vec4*)param(5)->m_value;
            bounds[1] = *(const Unk_Vec4*)param(6)->m_value;
        } else {
            bounds[0] = _mm_set1_ps(-3.402820018375656e+38f);
            bounds[1] = _mm_set1_ps(3.402820018375656e+38f);
        }
        sub_02bacb0(this, strength, range[2] * strength, (const Unk_Vec4*)param(1)->m_value,
                    Field350<float>(param(2), 0), Field350<float>(param(3), 0),
                    Field350<float>(param(4), 0), bounds);
        break;
    }
    case 0x4c2ce302: {
        auto src = Unk_AsBoxed(param(0))->GetPointer();
        if (src && Field350<void*>(this, 0x2d8) && FindBrokenBody(this)) {
            Unk_Options350 options = {2, 0, (U8*)Unk_AsBoxed(param(1))->GetPointer()};
            Unk_ImpulseRequest req;
            req.field_40.m = req.field_50.m = req.field_60.m = _mm_setzero_ps();
            req.field_70 = 8;
            req.field_78 = (Unk_ImpulseFlags*)&options;
            Apply350(this, src, &req);
        }
        break;
    }
    }
    NdSimpleObject::vf_78(event);
}
