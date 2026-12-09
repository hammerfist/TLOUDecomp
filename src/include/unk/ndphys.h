// Provisional declarations for the gamelib Havok bridge (shared/src/gamelib/ndphys/, TUs 916,
// 918, 921, 949 and later ndphys TUs) and the parts of the Havok library it calls.
// NOT an original header.  Owner: o55-gphys-1.
// Evidence tags: [V] offset/role read from the machine code (address given), [N] name from image
// text, [I] inferred.
//
// Havok is third-party and is NOT reconstructed: its functions and types are declared here only
// as far as the bridge calls them, under placeholder names (sub_/Unk_/vf_).
#ifndef UNK_NDPHYS_H
#define UNK_NDPHYS_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/bound-frame.h"   // RigidBody, RigidBodyHandle, sub_0a6dec0, Locator, __m128

// ---- Havok memory router (per-thread) ---------------------------------------------------------

// Heap allocator reached through the memory router (+0x58).  [V] slots +0x10 / +0x18.
class Unk_HkHeapAllocator
{
public:
    virtual void  vf_00();
    virtual void  vf_08();
    virtual void* BlockAlloc(int32_t size);            // slot +0x10 [V 0x8dbdbb]
    virtual void  BlockFree(void* p, int32_t size);    // slot +0x18 [V 0x8dc129]
};

struct Unk_HkMemoryRouter
{
    uint8_t              pad_00[0x58];
    Unk_HkHeapAllocator* m_pHeap;   // +0x58 [V]
};
extern __thread Unk_HkMemoryRouter* tls_m018;   // tp-0x18, offset slot 0x1513288 [V]

// ---- Havok reference-counted base -------------------------------------------------------------

// Polymorphic base of every Havok object allocated here: 16-bit allocation size at +0x08 written
// by the class operator new and read back by operator delete. [V 0x8dbdc4, 0x8dc10e]
class Unk_HkReferencedObject
{
public:
    // Empty and inline: the cast filter's complete destructor is a bare ret and its deleting
    // destructor frees without a call [V 0xa6b880, 0xa6b8d0].
    virtual ~Unk_HkReferencedObject() {}
    virtual void vf_10();                                // 0x2bc1a0 [V vtable]
    virtual void vf_18();                                // 0xe26a60 [V vtable]

    static void* operator new(size_t size)
    {
        Unk_HkReferencedObject* p = (Unk_HkReferencedObject*)tls_m018->m_pHeap->BlockAlloc((int32_t)size);
        p->m_memSizeAndFlags = (uint16_t)size;
        return p;
    }
    static void operator delete(void* p)
    {
        tls_m018->m_pHeap->BlockFree(p, ((Unk_HkReferencedObject*)p)->m_memSizeAndFlags);
    }

    void sub_0e26d90();   // hkReferencedObject::removeReference (DB name, library-match)

    uint16_t m_memSizeAndFlags;   // +0x08 [V]
    uint16_t m_refCount;          // +0x0a [I]
    uint32_t pad_0c;
};

// One-byte boolean class of the library: returned in al without zero extension (callers test al;
// the filter slot can tail-call [V 0x8dc1dc]).
struct Unk_HkBool
{
    Unk_HkBool() {}
    Unk_HkBool(bool b) : m_bool((char)b) {}
    operator bool() const { return m_bool != 0; }
    char m_bool;
};

struct Unk_HkWorld;           // the physics world (g_havok.m_pWorld)
struct Unk_HkRigidBody;       // owner of a collidable when its broad-phase type is 1

// Collision body node (0x20 bytes): shape, shape key, motion state, parent node (NULL at the
// root, which is a collidable).  [V 0x8e82d6..0x8e8360]
struct Unk_HkCdBody
{
    const void*         m_shape;      // +0x00
    uint32_t            m_shapeKey;   // +0x08
    uint32_t            pad_0c;
    const void*         m_motion;     // +0x10
    const Unk_HkCdBody* m_parent;     // +0x18

    Unk_HkCdBody() {}
    // Leaves shape and key unset (the queue copies such a temporary, 0x8e8310). [V]
    Unk_HkCdBody(const Unk_HkCdBody* parent, const void* motion) : m_motion(motion), m_parent(parent) {}

    const Unk_HkCdBody* GetRoot() const
    {
        const Unk_HkCdBody* p = this;
        while (p->m_parent)
            p = p->m_parent;
        return p;
    }
};

// Collidable: [V 0x8dc15a..0x8dc185] owner offset (signed byte) at +0x20, broad-phase type at
// +0x28 (1: owned by a rigid body), filter info at +0x2c (low 6 bits: the layer).
struct Unk_HkCollidable : public Unk_HkCdBody
{
    int8_t   m_ownerOffset;     // +0x20
    uint8_t  pad_21[7];
    uint8_t  m_type;            // +0x28
    uint8_t  pad_29[3];
    uint32_t m_filterInfo;      // +0x2c

    Unk_HkRigidBody* GetRigidBody() const
    {
        return m_type == 1 ? (Unk_HkRigidBody*)((char*)this + m_ownerOffset) : NULL;
    }
    Unk_HkRigidBody* GetOwner() const { return (Unk_HkRigidBody*)((char*)this + m_ownerOffset); }
};

// World object / entity owning a collidable (at +0x20).  [V 0x8e89c0: filter info at +0x4c]
struct Unk_HkRigidBody
{
    uint8_t          pad_00[0x20];
    Unk_HkCollidable m_collidable;   // +0x20
    uint8_t          pad_50[0x150];
    __m128           field_1a0;      // +0x1a0 [V 0x9288d9] position (physics space) [I]
    uint8_t          pad_1b0[0x10];
    __m128           field_1c0;      // +0x1c0 [V 0x928a2b] position (physics space) [I]
};

static inline Unk_HkRigidBody* Unk_RootOwner(const Unk_HkCdBody* pBody)
{
    return ((const Unk_HkCollidable*)pBody->GetRoot())->GetOwner();
}

// ---- Havok collision filter interfaces (vtable shapes from vt 0x14e7590) -----------------------
// The four secondary bases of the group filter, each a vptr only (+0x10, +0x18, +0x20, +0x28).
// Slot names give the offset of the matching slot in the primary vtable of the filter.
// Destructors are empty and inline [V 0xa6b880: bare ret].  Slot parameters as read by the cast
// filter (havok-cast-filter.cpp, TU 1197); parameters declared `const void*` are never read there
// and their types are UNRESOLVED.

struct Unk_HkShape;
class Unk_HkShapeContainer;

class Unk_HkFilterIface1     // +0x10: slots D1, D0, collidable pair
{
public:
    virtual ~Unk_HkFilterIface1() {}
    virtual Unk_HkBool vf_28(const Unk_HkCollidable& a, const Unk_HkCollidable& b) = 0;
};

class Unk_HkFilterIface2     // +0x18: three slots, then D1, D0
{
public:
    // Child shape `key` of body b's shape [V 0xa6bce5: shape read through [rcx]].
    virtual Unk_HkBool vf_30(const void* p1, const void* p2, const Unk_HkCdBody& b,
                             const Unk_HkShapeContainer& container, uint32_t key) = 0;
    virtual Unk_HkBool vf_38() = 0;   // UNRESOLVED: parameters (none read at 0xa6bc50)
    virtual void vf_40() = 0;
    virtual ~Unk_HkFilterIface2() {}
};

class Unk_HkFilterIface3     // +0x20: one slot, then D1, D0
{
public:
    // Child shape `key` of a shape [V 0xa6be6b].
    virtual Unk_HkBool vf_48(const void* p1, const Unk_HkShape& shape,
                             const Unk_HkShapeContainer& container, uint32_t key) = 0;
    virtual ~Unk_HkFilterIface3() {}
};

class Unk_HkFilterIface4     // +0x28: D1, D0, one slot
{
public:
    virtual ~Unk_HkFilterIface4() {}
    virtual Unk_HkBool vf_50(const void* p1, const Unk_HkCollidable& c) = 0;   // [V 0xa6bfd4]
};

// Group (layer-matrix) collision filter of the library, 0x248 bytes [V 0x8dbdac].  Constructor
// sub_0a6cef0, destructor sub_0a6cf70.
class Unk_HkGroupFilter : public Unk_HkReferencedObject,
                          public Unk_HkFilterIface1,
                          public Unk_HkFilterIface2,
                          public Unk_HkFilterIface3,
                          public Unk_HkFilterIface4
{
public:
    Unk_HkGroupFilter();                    // sub_0a6cef0
    virtual ~Unk_HkGroupFilter();           // sub_0a6cf70
    virtual void vf_20(Unk_HkWorld* pWorld);                                  // slot 4 [I]
    virtual Unk_HkBool vf_28(const Unk_HkCollidable& a, const Unk_HkCollidable& b);  // slot 5, sub_0a6d550
    virtual Unk_HkBool vf_30(const void* p1, const void* p2, const Unk_HkCdBody& b,
                             const Unk_HkShapeContainer& container, uint32_t key);   // 0xa6d780
    virtual Unk_HkBool vf_38();             // 0xa6d610
    virtual void vf_40();                   // 0xf38230
    virtual Unk_HkBool vf_48(const void* p1, const Unk_HkShape& shape,
                             const Unk_HkShapeContainer& container, uint32_t key);   // 0xa6d960
    virtual Unk_HkBool vf_50(const void* p1, const Unk_HkCollidable& c);              // 0xa6da60
    virtual int32_t vf_58();                // slot 11 [I return type]

    void sub_0a6db20(int32_t a, int32_t b);    // called with (-1, -1) first [I: reset all pairs]
    void sub_0a6db90(int32_t layerA, int32_t layerB);   // per layer pair [I]
    void sub_0a6dbc0(uint32_t layerBitsA, uint32_t layerBitsB);   // per layer bit set [I]

    uint8_t pad_30[0x248 - 0x30];
};

// ---- cast filter (shared/src/ndlib/ndphys/havok-cast-filter.cpp, TU 1197) ----------------------

// Shape as read by the cast filter.  [V 0xa6ba95..0xa6baa9, 0xa6bbd9..0xa6bbfb]
struct Unk_HkShape
{
    uint8_t  pad_00[0x0c];
    uint8_t  m_type;                       // +0x0c; 0x11: shape with optional per-key user data
    uint8_t  pad_0d[3];
    union {
        uint64_t        m_userData;        // +0x10
        const uint64_t* m_pKeyUserData;    // +0x10 type 0x11 with field_2e set: one value per key
    };
    uint8_t  pad_18[0x16];
    uint8_t  field_2e;                     // +0x2e read for type 0x11 only
};

// Shape container: children by shape key.  [V slots +0x28 / +0x30 called at 0xa6bbb7 / 0xa6bc15]
class Unk_HkShapeContainer
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20();
    virtual uint32_t vf_28(uint32_t key) const;   // collision filter info of child `key` [I]
    // Child shape `key`, possibly built in pBuffer (0x200 bytes on the caller's stack). [I]
    virtual const Unk_HkShape* vf_30(uint32_t key, void* pBuffer) const;
};

// Library (TU 2308): user-data index of `key` in a type-0x11 shape. [I role]
uint32_t sub_0fa5500(const Unk_HkShape* pShape, uint32_t key);

// Base collision filter of the library: vt 0x1504220, 11 primary slots (slots 5-7, 9 and 10 pure),
// data size 0x48.  Unk_HkGroupFilter above has the same five-vtable shape (slot 4 and slot 8 are
// shared with it) and probably derives from this class; that is not modelled here.
class Unk_HkCollisionFilter : public Unk_HkReferencedObject,
                              public Unk_HkFilterIface1,
                              public Unk_HkFilterIface2,
                              public Unk_HkFilterIface3,
                              public Unk_HkFilterIface4
{
public:
    // sub_0f381e0 [V]: reference count (+0x0a) 1, the five vtable pointers, m_type 0.
    Unk_HkCollisionFilter();
    virtual ~Unk_HkCollisionFilter() {}
    // 0x8dc130: an empty inline member, emitted once in TU 916.  [V the same address fills slot 4
    // of vt 0x1504220, vt 0x14e7590 and vt 0x14ecfb8]  INFERRED parameter (the world).
    virtual void vf_20(Unk_HkWorld* pWorld) {}
    virtual Unk_HkBool vf_28(const Unk_HkCollidable& a, const Unk_HkCollidable& b) = 0;
    virtual Unk_HkBool vf_30(const void* p1, const void* p2, const Unk_HkCdBody& b,
                             const Unk_HkShapeContainer& container, uint32_t key) = 0;
    virtual Unk_HkBool vf_38() = 0;
    virtual void vf_40();                   // 0xf38230 (returns its 8th argument) [V]
    virtual Unk_HkBool vf_48(const void* p1, const Unk_HkShape& shape,
                             const Unk_HkShapeContainer& container, uint32_t key) = 0;
    virtual Unk_HkBool vf_50(const void* p1, const Unk_HkCollidable& c) = 0;

    uint8_t  pad_30[8];
    uint32_t m_type;        // +0x38 [V 0xf3821c, 0xa6b7cc] 0 in the base, 4 in the cast filter [I: kind]
    uint8_t  pad_3c[0x0c];
};
static_assert(sizeof(Unk_HkCollisionFilter) == 0x48, "library collision filter base");

// Parameter block of the cast filter (0x20 bytes, copied whole by the second constructor
// [V 0xa6b867]).  UNRESOLVED: whether it is Unk_CastFilter below (same shape, stored per probe by
// sub_0936670); the cast jobs pass a pointer into a 0x20-byte-stride array [V 0x979a23].
struct Unk_CastFilterParams
{
    uint64_t field_00;   // +0x00 layer mask, bit = filter info (mod 64); bit 0 always passes [V 0xa6ba10]
    uint64_t field_08;   // +0x08 a shape whose user data shares a bit with it is rejected [V 0xa6ba50]
    uint32_t field_10;   // +0x10 rejected group (filter info >> 20) when non-zero [V 0xa6ba20]
    uint32_t pad_14;
    uint64_t field_18;   // +0x18 bit set indexed by user data (mod 64) of rejected shapes [V 0xa6ba59]

    Unk_CastFilterParams() : field_00(~0ull), field_08(0), field_10(0), field_18(0) {}
};

// The cast filter: vt 0x14ecfb8 (no RTTI), 0x68 bytes [V stack object at 0x9380b6].  Used on the
// stack by the cast code (TUs 958, 1003, 1006, 1008).
class Unk_CastCollisionFilter : public Unk_HkCollisionFilter
{
public:
    Unk_CastCollisionFilter();                                              // 0xa6b750
    explicit Unk_CastCollisionFilter(const Unk_CastFilterParams& params);   // 0xa6b7e0
    virtual ~Unk_CastCollisionFilter();                                     // 0xa6b880
    virtual Unk_HkBool vf_28(const Unk_HkCollidable& a, const Unk_HkCollidable& b);   // 0xa6bad0
    virtual Unk_HkBool vf_30(const void* p1, const void* p2, const Unk_HkCdBody& b,
                             const Unk_HkShapeContainer& container, uint32_t key);    // 0xa6bcd0
    virtual Unk_HkBool vf_38();                                                       // 0xa6bc50
    virtual Unk_HkBool vf_48(const void* p1, const Unk_HkShape& shape,
                             const Unk_HkShapeContainer& container, uint32_t key);    // 0xa6be50
    virtual Unk_HkBool vf_50(const void* p1, const Unk_HkCollidable& c);              // 0xa6bfd0

    bool sub_0a6ba10(uint32_t filterInfo) const;    // layer test
    bool sub_0a6ba20(uint32_t filterInfo) const;    // layer and group test
    bool sub_0a6ba50(uint64_t userData) const;      // user-data test
    bool sub_0a6ba70(const Unk_HkCollidable& c) const;
    bool sub_0a6bb90(const Unk_HkShape& shape, const Unk_HkShapeContainer& container,
                     uint32_t key) const;

    Unk_CastFilterParams m_params;   // +0x48
};
static_assert(sizeof(Unk_CastCollisionFilter) == 0x68, "cast filter size");

// Constraint-aware pair filter of the library, 0x68 bytes [V 0x8dc06b], wrapping a child filter;
// registered with the world through its listener base at +0x60 [V 0x8dc09c].
struct Unk_HkPairFilterBase : public Unk_HkReferencedObject
{
    uint8_t pad_10[0x50];
};

class Unk_HkConstraintListener
{
public:
    virtual ~Unk_HkConstraintListener();
};

class Unk_HkConstraintFilter : public Unk_HkPairFilterBase, public Unk_HkConstraintListener
{
public:
    Unk_HkConstraintFilter(const Unk_HkGroupFilter* pChild);   // sub_0f5c7c0
    Unk_HkBool sub_0f5dd90(Unk_HkRigidBody* a, Unk_HkRigidBody* b);  // pair test on the bodies [I]
};

// World calls [I roles].
int32_t sub_0f79650(Unk_HkWorld* pWorld, Unk_HkGroupFilter* pFilter, int32_t a, int32_t b, int32_t c);
void    sub_0f76880(Unk_HkWorld* pWorld, Unk_HkConstraintListener* pListener);

// ---- gamelib side -----------------------------------------------------------------------------

// Library rotation + translation pair (rotation quaternion first).  [N field names from the assert
// text 'ws.m_qTrans.getTranslation().isOk3()' / 'ws.m_qTrans.getRotation().m_vec.isOk4()']
struct Unk_HkQTransform
{
    __m128 m_rotation;      // +0x00 (x, y, z, w)
    __m128 m_translation;   // +0x10

    void sub_0e24c70(const Unk_HkQTransform& a, const Unk_HkQTransform& b);   // this = a * b [I]
    void sub_0e24cf0(const Unk_HkQTransform& a, const Unk_HkQTransform& b);   // this = inv(a) * b [I]
};

// Library 3x4 transform: three rotation columns and the translation.
struct Unk_HkTransform
{
    __m128 m_col[3];        // +0x00 rotation columns
    __m128 m_translation;   // +0x30

    void sub_0e20990(const Unk_HkTransform& a, const Unk_HkTransform& b);     // this = a * b [I]
};
void sub_0e20300(__m128* pRotation, const __m128* pQuat);   // rotation columns of a quaternion [I]

// Library constant vector table (bss, filled at start-up).  [V] entry 0x10 is the 0.5 of the
// quaternion rotation formula (0x8e22d2), entry 0x1d the identity rotation (0x8e1cac). [I]
extern __m128 g_1c06690[];

// World space of the physics simulation (g_havok + 0x410): an optional game-driven rigid body
// whose motion the physics world follows.  [V offsets in havok-world-space.cpp]
struct Unk_HavokWorldSpace
{
    RigidBodyHandle  m_hBody;      // +0x00 (g_havok+0x410) body the world space is attached to
    RigidBodyHandle  m_hPrevBody;  // +0x10 (+0x420) body of the previous update [I]
    Unk_HkQTransform m_qTrans;     // +0x20 (+0x430) [N 'ws.m_qTrans']
    Unk_HkQTransform m_qPrev;      // +0x40 (+0x450) previous m_qTrans [I]
    __m128           field_60;     // +0x60 (+0x470) linear velocity [I]
    __m128           field_70;     // +0x70 (+0x480) angular velocity [I]
    bool             field_80;     // +0x80 (+0x490)
    bool             field_81;     // +0x81 (+0x491)
};

// g_havok [N: assert text 'g_havok.m_pWorld != NULL' at 0x8dc00e] (bss 0x16982c0).  Fields used by
// the ndphys TUs owned here; havok-alloc.cpp declares other fields of the same object locally.
struct Unk_Havok
{
    uint8_t            pad_000[0x38];
    bool               field_38;             // +0x038 [V 0x8e1c13] world space frozen [I]
    uint8_t            pad_039[0xb8 - 0x39];
    const char*        field_b8;             // +0x0b8 [V 0x8dbd95] label of the current init step
    uint8_t            pad_0c0[0x410 - 0xc0];
    Unk_HavokWorldSpace m_ws;                // +0x410 [V]
    uint8_t            pad_4a0[0x4e0 - 0x4a0];
    Unk_HkWorld*       m_pWorld;             // +0x4e0 [V][N]
    uint8_t            pad_4e8[0x10];
    Unk_HkGroupFilter* field_4f8;            // +0x4f8 [V 0x8dbe2a] game collision filter
    Unk_HkConstraintFilter* field_500;       // +0x500 [V 0x8dc095]
};
extern Unk_Havok g_16982c0;

// Object whose pointer is at g_1524a70+0xa8 (struct padding in unk/startup.h); slot +0x08 is
// called at the end of havokInitCollisionFilters [V 0x8dc0c8].  Role UNRESOLVED.
class Unk_1524a70_a8
{
public:
    virtual void vf_00();
    virtual void vf_08();
};

static_assert(offsetof(Unk_Havok, m_ws) == 0x410, "g_havok world space");
static_assert(offsetof(Unk_Havok, m_pWorld) == 0x4e0, "g_havok world");

bool sub_08e4660(Unk_HkRigidBody* pBody);   // havok-base.cpp (TU 919) [I: excluded body]

// ---- contact callback queue (havok-contact-callback-queue-util.cpp, TU 921) ------------------

// Library contact-point event as queued (0x60 bytes copied). [V 0x8e8280]
struct Unk_HkContactPointEvent
{
    const Unk_HkCdBody* m_bodies[2];   // +0x00 the two leaf bodies
    uint8_t             pad_10[0x10];
    const void*         m_pContactPoint;   // +0x20 -> 0x20 bytes [V 0x8e82ba]
    uint8_t             pad_28[8];
    const void*         m_pProperties;     // +0x30 -> 0x18 bytes [V 0x8e82d6]
    uint8_t             pad_38[0x28];
};

// Removed-pair event as queued (0x38 bytes copied). [V 0x8e86eb]
struct Unk_HkPairRemovedEvent
{
    uint8_t          pad_00[0x10];
    Unk_HkRigidBody* m_pEntityA;   // +0x10 [V 0x8e8cee]
    Unk_HkRigidBody* m_pEntityB;   // +0x18
    uint8_t          pad_20[0x18];
};

// Collision-added event as queued by AddProcess (+0x00 / +0x08 collidables). [V 0x8e8c10]
struct Unk_HkCollisionAddedEvent
{
    const Unk_HkCollidable* m_pCollidableA;   // +0x00
    const Unk_HkCollidable* m_pCollidableB;   // +0x08
};

// Argument block passed to the receivers: the queued event and whether the receiver is the
// second body of the pair. [V 0x8e8ace]
struct Unk_ContactCallbackInfo
{
    const void* m_pEvent;   // +0x00
    bool        m_isB;      // +0x08

    Unk_ContactCallbackInfo(const void* pEvent, bool isB) : m_pEvent(pEvent), m_isB(isB) {}
};

// Argument block of the pair-removed receivers: the event only (8 bytes). [V 0x8e8d0f]
struct Unk_PairRemovedInfo
{
    const struct Unk_HkPairRemovedEvent* m_pEvent;   // +0x00

    explicit Unk_PairRemovedInfo(const Unk_HkPairRemovedEvent* pEvent) : m_pEvent(pEvent) {}
};

// Receiver found by sub_08da690 when the owner has no game rigid body (jointed-body.cpp).
class Unk_ContactListener
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40(); virtual void vf_48(); virtual void vf_50();
    virtual void vf_58(Unk_HkRigidBody* pSelf, Unk_HkRigidBody* pOther, const Unk_ContactCallbackInfo& info);  // contact point [V 0x8e8af6]
    virtual void vf_60(Unk_HkRigidBody* pSelf, Unk_HkRigidBody* pOther, const Unk_ContactCallbackInfo& info);  // collision added [V 0x8e8c69]
    virtual void vf_68(Unk_HkRigidBody* pSelf, Unk_HkRigidBody* pOther, const Unk_PairRemovedInfo& info);  // pair removed [V 0x8e8d39]
};

RigidBody*           sub_0904fa0(Unk_HkRigidBody* pEntity);   // rigid-body.cpp: game body of an entity [I]
Unk_ContactListener* sub_08da690(Unk_HkRigidBody* pEntity);   // jointed-body.cpp: listener of an entity [I]
// rigid-body.cpp receivers (RigidBody methods; this first). [I roles]
void sub_090a120(RigidBody* pBody, Unk_HkRigidBody* pSelf, Unk_HkRigidBody* pOther, const Unk_ContactCallbackInfo& info);
void sub_090a1d0(RigidBody* pBody, Unk_HkRigidBody* pSelf, Unk_HkRigidBody* pOther, const Unk_ContactCallbackInfo& info);
void sub_090a640(RigidBody* pBody, Unk_HkRigidBody* pSelf, Unk_HkRigidBody* pOther, const Unk_PairRemovedInfo& info);
// TU 923: queued contact between two entities, ordered by layer. [I]
void sub_08e8f40(Unk_HkRigidBody* pA, Unk_HkRigidBody* pB, const Unk_ContactCallbackInfo& info);

// Queue of physics callbacks recorded during the step and replayed later (record = 16-byte
// header with the type byte at +0, then the payload).  Layout [V 0x8e8150 / 0x8e8180]; the
// class name is UNRESOLVED (function names from the assert text).
struct Unk_ContactCallbackQueue
{
    uint8_t*         m_pBuffer;      // +0x00
    uint32_t         m_size;         // +0x08 [N 'm_size']
    uint32_t         pad_0c;
    uint8_t*         m_pCursor;      // +0x10
    uint32_t         m_usedSize;     // +0x18 [N 'm_usedSize']
    uint32_t         pad_1c;
    volatile int64_t m_lock;         // +0x20 spin lock (unk/memory.h idiom)
    uint64_t         pad_28;
    uint64_t         field_30;       // +0x30 cleared with the lock
    uint64_t         pad_38;

    void AddAdd(const Unk_HkContactPointEvent* pEvent, bool alt);   // 0x8e81a0 [N]
    void AddRemove(const Unk_HkPairRemovedEvent* pEvent);           // 0x8e8610 [N]
};

// ---- world space (havok-world-space.cpp, TU 918) -------------------------------------------------
void sub_08e22c0(__m128* pPos);   // point from physics world space to game space, in place

// ---- cast jobs (collision-cast.cpp TU 948, havok-collision-cast.cpp TU 958) ----------------------
// Unk_CastJob and its constructor / destructor / wait are declared in unk/game-object.h.
struct Unk_CastJob;
void sub_0935c70(Unk_CastJob* job, int32_t count, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6);  // open [I]
void sub_0935e50(Unk_CastJob* job, const char* file, int32_t line, const char* func, int32_t a4);         // kick [I]
void sub_0935fd0(Unk_CastJob* job, int32_t i, const Unk_Vec4* pFrom, const Unk_Vec4* pTo);                // probe i [I]

// 16 opaque bytes copied as a unit. [V 0x928a85]
struct Unk_Raw16
{
    uint8_t b[0x10];
};

// Per-probe filter block of sub_0936670 (0x20 bytes on the stack). [V 0x928a6e..0x928aa7]
struct Unk_CastFilter
{
    Unk_Raw16 field_00;        // +0x00 copied from the tracker
    uint32_t field_10;         // +0x10 collision filter bits (0 by default)
    uint32_t pad_14;
    uint64_t field_18;         // +0x18 0 by default

    Unk_CastFilter() : field_10(0), field_18(0) {}
};
void sub_0936670(Unk_CastJob* job, int32_t i, const Unk_CastFilter* pFilter);   // probe filter [I]

bool sub_0f69160(Unk_HkRigidBody* pBody);   // library: body still simulated [I]

// ---- rigid-body tracker (rigid-body-tracker.cpp, TU 949) -----------------------------------------
// Tracked rigid body: a small sphere follows the body's position and is swept each update.
struct Unk_RigidBodyTracker
{
    Unk_HkRigidBody* m_pBody;        // +0x00 [V] NULL when free
    Unk_Raw16        field_08;       // +0x08 [V] cast filter data
    uint16_t         m_castIndex;    // +0x18 [V] probe index, 0xffff when none
    uint8_t          m_flags;        // +0x1a [V] bit 0: filter with the body's filter info
    uint8_t          pad_1b[5];
    __m128           m_sphere;       // +0x20 [V] center, radius in w
};
enum { kMaxRigidBodyTrackers = 16 };   // [V] 0x300 / 0x30

// The tracker table (bss 0x16d8bb0).  INFERRED: a wrapper whose constructor clears the whole
// table with one memset (the static initialiser's single 0x300-byte memset).
struct Unk_RigidBodyTrackerTable
{
    Unk_RigidBodyTracker m_trackers[kMaxRigidBodyTrackers];

    Unk_RigidBodyTrackerTable() { memset(m_trackers, 0, sizeof(m_trackers)); }
};
extern Unk_RigidBodyTrackerTable g_16d8bb0;

// ---- skeletons and joint transforms (used by ragdoll-mapping.cpp, TU 1001) ---------------------
// Added by o55-gphys-2.  The defining TUs are anim code (skel-table.cpp TU 1088, TU 1072 with no
// known path, retarget-shared.plugin.cpp TU 1146); these declarations belong in the anim header
// once those TUs are reconstructed.

// Joint transform, 0x30 bytes: scale [I] (+0x00, never read here), rotation quaternion, translation.
// [V 0x977e66..0x977e72]
struct Unk_JointParams
{
    __m128 m_scale;   // +0x00 [I]
    __m128 m_rot;     // +0x10 [V]
    __m128 m_trans;   // +0x20 [V]
};

// Joint hierarchy entry, 0x10 bytes: parent index at +0x04 (negative at a root). [V 0x977e0a]
struct Unk_JointHierEntry
{
    uint32_t field_00;
    int32_t  m_parent;   // +0x04 [V]
    uint64_t field_08;
};

// Runtime skeleton [N 'm_table[i].m_pSkel->m_pRsxSkel', skel-table.cpp].  Offsets of the arrays are
// relative to the skeleton.
struct Unk_RsxSkel
{
    uint32_t field_00;
    uint32_t m_hierarchyId;       // +0x04 [V 0x9d15dd] compared by LookupSkelByHierarchyId
    uint8_t  pad_08[6];
    uint16_t m_numJoints;         // +0x0e [V 0x9778a3]
    uint8_t  pad_10[6];
    uint16_t field_16;            // +0x16 [V 0x977a24, 0x9bb102]
    uint16_t field_18;            // +0x18 [V 0x977a17]
    uint8_t  pad_1a[0xe];
    uint32_t m_defaultJointsOfs;  // +0x28 [V 0x9bb0b0] Unk_JointParams[m_numJoints] [I]
    uint8_t  pad_2c[0xc];
    uint32_t field_38;            // +0x38 [V 0x9bb109] offset, valid when field_16 != 0
    uint8_t  pad_3c[0x10];
    uint32_t m_hierOfs;           // +0x4c [V 0x977dd4] hierarchy header; its +0x14 is the offset of
                                  //       the Unk_JointHierEntry array (from the header)

    // Inline accessor without NULL checks, as in 0x977dd4 (sub_09bb090 is the checked copy).
    const Unk_JointHierEntry* GetHierarchy() const
    {
        const char* h = (const char*)this + m_hierOfs;
        return (const Unk_JointHierEntry*)(h + *(const uint32_t*)(h + 0x14));
    }
};

// Skeleton table entry [N 'm_table[i].m_pSkel'] (skel-table.cpp).
struct Unk_ArtSkel
{
    uint8_t      pad_00[0x28];
    Unk_RsxSkel* m_pRsxSkel;   // +0x28 [V][N]
    uint8_t      pad_30[0x20];
    uint32_t     field_50;     // +0x50 [V] id used by the retarget lookup sub_09d4130
};

// Retarget table entry, 0x28 bytes (table bss 0x1721480). [V 0x9d4130]
struct Unk_RetargetEntry
{
    uint32_t    field_00;
    uint32_t    pad_04;
    uint32_t    m_srcId;      // +0x08 [V]
    uint32_t    m_dstId;      // +0x0c [V]
    uint64_t    pad_10;
    const void* m_pTable;     // +0x18 [V 0x977a91] retarget table handed to ApplyJointRetargets
    uint16_t    field_20;     // +0x20 [V 0x9779fd]
};

const Unk_JointHierEntry* sub_09bb090(const Unk_RsxSkel* pSkel);   // TU 1072: hierarchy, NULL-checked
const Unk_JointParams*    sub_09bb0b0(const Unk_RsxSkel* pSkel);   // TU 1072: default (bind) joints [I]
const void*               sub_09bb100(const Unk_RsxSkel* pSkel);   // TU 1072: +0x38 data, NULL if field_16 == 0
Unk_ArtSkel*              sub_09d1510(uint32_t hierarchyId);       // skel-table.cpp ('LookupSkelByHierarchyId' assert)
const Unk_RetargetEntry*  sub_09d4130(uint32_t srcId, uint32_t dstId);   // skel-table.cpp: retarget entry or NULL

// Skeleton description passed to ApplyJointRetargets (0x10 bytes on the stack). [V 0x9779e4..0x977a5e]
struct Unk_RetargetSkelInfo
{
    float    m_scale;     // +0x00 destination / source root distance ratio
    uint16_t field_04;    // +0x04 retarget entry +0x20
    uint16_t field_06;    // +0x06 source skeleton +0x18
    uint16_t field_08;    // +0x08 destination skeleton +0x18
    uint16_t field_0a;    // +0x0a source skeleton +0x16
    uint16_t field_0c;    // +0x0c destination skeleton +0x16
    uint8_t  field_0e;    // +0x0e 0
};

// Argument block of ApplyJointRetargets (0x58 bytes).  retarget.plugin.cpp declares the same block
// locally as Unk_RetargetArgs with untyped fields; this is the view of ragdoll-mapping.cpp.
// [V 0x977a43..0x977af8]
struct Unk_JointRetargetArgs
{
    const Unk_RetargetSkelInfo* m_pInfo;       // +0x00
    const void*                 m_pTable;      // +0x08 retarget entry table
    const void*                 m_pSrcData;    // +0x10 sub_09bb100(source)
    uint64_t                    field_18;      // +0x18 0
    const Unk_JointParams*      m_pSrcJoints;  // +0x20
    const void*                 m_pDstData;    // +0x28 sub_09bb100(destination)
    const Unk_JointParams*      m_pDstDefault; // +0x30
    uint64_t                    field_38;      // +0x38 0
    Unk_JointParams*            m_pDstJoints;  // +0x40 output
    uint32_t                    field_48;
    uint32_t                    m_numSrcJoints;   // +0x4c
    uint32_t                    field_50;         // +0x50 0
    uint32_t                    m_numDstJoints;   // +0x54
};
void ApplyJointRetargets(const Unk_JointRetargetArgs* pArgs);   // 0xa21660 [N] (TU 1146)

// Anim / skeleton data of a game object (NdGameObject field_158, sub_07dcab0).  [V 0x97781d..]
struct Unk_ObjSkelData
{
    uint8_t        pad_00[0x18];
    Unk_ArtSkel*   field_18;      // +0x18 [V] the object's (final) skeleton
    uint8_t        pad_20[0x18];
    const Locator* field_38;      // +0x38 [V 0x97827f] world-space joint locators [I]
    uint8_t        pad_40[0x58];
    Unk_ArtSkel*   field_98;      // +0x98 [V] ragdoll skeleton, optional
};

// Joint cache view read by CreateFromJointCache. [V 0x9779b9, 0x977abe]
struct Unk_JointCacheView
{
    const Unk_RsxSkel*     m_pSkel;      // +0x00
    const Unk_JointParams* m_pJointsLs;  // +0x08 local-space joints [I]
    const Locator*         m_pLocsWs;    // +0x10 world-space locators [I]
};

// ---- ragdoll mapping (ragdoll-mapping.cpp, TU 1001) ------------------------------------------
// World-space joints of a ragdoll skeleton (0x1c bytes, cleared by 0x9777e0).  Either owns a
// joint array (m_pJoints, built here) or refers to the cache's locators (m_pLocsWs).
// Class name UNRESOLVED; member names [N] from the assert text ('m_numWsJoints').
class NdGameObject;
struct Unk_RagdollMapping
{
    const Unk_RsxSkel* m_pSkel;          // +0x00 [V]
    Unk_JointParams*   m_pJoints;        // +0x08 [V] world-space joints (new[])
    const Locator*     m_pLocsWs;        // +0x10 [V] used instead of m_pJoints when set
    uint32_t           m_numWsJoints;    // +0x18 [V][N]

    Unk_RagdollMapping();                                                        // 0x9777e0
    void    CreateFromJointCache(NdGameObject* pObj, const Unk_JointCacheView* pCache);   // 0x9777f0 [N]
    void    ConvertLsJointsToWs(const Unk_RsxSkel* pSkel);                       // 0x977dc0 [N]
    void    CreateFromJointParams(NdGameObject* pObj, const Unk_JointParams* pJointsLs,
                                  const Unk_RsxSkel* pSourceSkel, const uint64_t* pValidSrcBits,
                                  const uint64_t* pSimulatedBits, float scale,
                                  const Locator& locWs);                         // 0x977f60 [N]
    Locator GetMappedLocWs(uint32_t jointIndex) const;                           // 0x978430 [N]
};

// ---- jointed-body penetration (jointed-body-penetration.cpp, TU 1004) ---------------------------
// Added by o55-gphys-2.

// Animation skeleton of the library.  [N 'm_ragdollSkeleton->m_bones.getSize()']
struct Unk_HkaSkeleton
{
    uint8_t        pad_00[0x18];
    const int16_t* m_parentIndices;   // +0x18 [V 0x97b5b2] parent bone per bone, negative at a root [I]
    uint8_t        pad_20[8];
    void*          m_bones;           // +0x28 array data [I]
    int32_t        m_numBonesArr;     // +0x30 [V 0x97b195] m_bones.getSize() [N]
};

// Library transform with scale, 0x30 bytes: translation first. [V 0x97b5c6: stride 0x30, +0x00]
struct Unk_HkQsTransform
{
    __m128 m_translation;   // +0x00 [V]
    __m128 m_rotation;      // +0x10 [I]
    __m128 m_scale;         // +0x20 [I]
};

// Hit record of one bone probe (0x20 bytes). [V 0x97bff3]
struct Unk_PenetrationHit
{
    __m128 field_00;   // +0x00 [V] point (world space) [I]
    __m128 field_10;   // +0x10 [V] normal [I]
};

// Object whose collision is ignored by the bone probes. [V 0x97b6ba]
struct Unk_PenetrationOwner
{
    uint8_t  pad_00[0x78];
    uint64_t field_78;   // +0x78 [V] copied into the probe filter
    uint8_t  pad_80[0xc];
    uint32_t field_8c;   // +0x8c [V]
};

// Probe filter of sub_0936160 (0x10 bytes on the stack). [V 0x97b6be..0x97b6e2]
struct Unk_CastIgnoreHandle
{
    uint64_t field_00;
    uint32_t field_08;
};
void sub_0936160(Unk_CastJob* job, uint32_t layers, int32_t a2, const void* pIgnore);   // collision filter [I]

extern bool g_1520ac5;   // .data, initialised to 1 [V]; lets the bone probes run again after a penetration [I]

// Bone-segment penetration test of a ragdoll: every bone segment is probed in both directions by
// a cast job (2 * (m_numBones - 1) probes; probe i + m_numBones - 1 is the inverse of probe i).
// Class name UNRESOLVED; member names [N] from the assert text.
struct Unk_JointedBodyPenetration
{
    const Unk_HkaSkeleton* m_ragdollSkeleton;   // +0x00 [V][N]
    int32_t                m_numBones;          // +0x08 [V][N]
    uint32_t               pad_0c;
    int32_t*               field_10;            // +0x10 [V] per-probe state (2 * m_numBones); 1 = hit [I]
    Unk_PenetrationHit*    field_18;            // +0x18 [V] per-probe hit (2 * m_numBones)
    Unk_HkRigidBody**      field_20;            // +0x20 [V] per-probe body hit (2 * m_numBones) [I]
    bool                   field_28;            // +0x28 [V] penetration found [I]
    uint8_t                pad_29[7];
    uint8_t                m_castJob[0xd0];     // +0x30 [V] cast job (Unk_CastJob)
    void*                  field_100;           // +0x100 [V] set by Init, role UNRESOLVED

    void sub_097b170(const Unk_HkaSkeleton* pSkel, void* p100);   // init [I]
    void sub_097b240();                                           // clear [I]
    void Reload(const Unk_HkaSkeleton* pSkel);                    // 0x97b280 [N]
    void TakeOver(const Unk_JointedBodyPenetration* pOther);      // 0x97b300 [N]
    void sub_097b3d0(const Unk_HkQsTransform* pPoseMs, const Locator& loc,
                     const Unk_PenetrationOwner* pOwner);         // kick the bone probes [I]
};

// ---- cast jobs as used by simple-probe.cpp (TU 941) ---------------------------------------------
// Added by o55-gphys-2.  The ray job (collision-cast.cpp TU 948, sub_0935xxx / sub_0936xxx) and the
// sphere job (havok-collision-cast.cpp TU 958, sub_0936f00.. / sub_0937xxx) share the polymorphic
// base declared here (only the slots called from ndphys).  nd-phys-script-funcs.cpp keeps a private
// definition of the same class (slot +0x30, field +0x44); merge when TU 948/958 are reconstructed.
class Unk_CastJob
{
public:
    virtual void vf_00();
    virtual void vf_08();
    virtual void vf_10(uint32_t count, int32_t a2, uint32_t flags, int32_t a4, int32_t a5, int32_t a6);  // open [V 0x923ea8]
    virtual void vf_18(const char* file, int32_t line, const char* func, int32_t a4);   // kick [V 0x9240c0]
    virtual void vf_20();                                                               // close [V 0x92442b][I]

    uint8_t  pad_08[0x48];
    uint32_t m_numProbes;   // +0x50 [V 0x9241d5] probes opened [I]
};

// Hit object of a probe (sret, 0x20 bytes): process handle, then body handle. [V 0x924335..0x92434e]
// (nd-phys-script-funcs.cpp: Unk_CastHitObject, same layout.)
struct Unk_ProbeHitObject
{
    void*           m_rec;     // +0x00 process handle record
    uint32_t        m_pid;     // +0x08
    uint32_t        pad_0c;
    RigidBodyHandle m_hBody;   // +0x10
};

// Ray job (TU 948).  Prototypes as in nd-phys-script-funcs.cpp; roles [I].
void               sub_0936570(Unk_CastJob* job, int32_t i, const void* pFilter);   // probe filter
uint32_t           sub_09367e0(Unk_CastJob* job, int32_t i);                        // number of hits
Unk_Vec4           sub_0936870(Unk_CastJob* job, int32_t i, int32_t j);             // hit fraction in x
uint64_t           sub_0936970(Unk_CastJob* job, int32_t i, int32_t j);             // hit surface bits
Unk_Vec4           sub_0936a50(Unk_CastJob* job, int32_t i, int32_t j);             // hit point
Unk_Vec4           sub_0936ab0(Unk_CastJob* job, int32_t i, int32_t j);             // hit normal
Unk_ProbeHitObject sub_0936bc0(Unk_CastJob* job, int32_t i, int32_t j);             // hit object

// Sphere job (TU 958).  Roles [I].
void               sub_0936f00(Unk_CastJob* job);                                   // constructor
uint32_t           sub_0936f90(Unk_CastJob* job, uint32_t count, int32_t a2, uint32_t flags);   // bytes needed (job unused)
void               sub_0936fc0(Unk_CastJob* job, uint32_t count, int32_t a2, uint32_t flags, int32_t a4,
                               void* pMemory, uint32_t bytes);                      // open in given memory
bool               sub_0937210(Unk_CastJob* job);                                   // IsValid
void               sub_0937230(Unk_CastJob* job);                                   // close
void               sub_0937270(Unk_CastJob* job, int32_t i, const Unk_Vec4* pStart, const Unk_Vec4* pDir,
                               float fraction);                                     // probe i: start, start + dir * fraction [V]
void               sub_09372b0(Unk_CastJob* job, int32_t i, float radius);          // probe radius
void               sub_09374a0(Unk_CastJob* job, const void* pFilter);              // filter of every probe
void               sub_09375a0(Unk_CastJob* job, int32_t i, const void* pFilter);   // probe filter
uint32_t           sub_09377f0(Unk_CastJob* job, int32_t i);                        // number of hits
Unk_Vec4           sub_0937970(Unk_CastJob* job, int32_t i, int32_t j);             // hit fraction in x
Unk_Vec4           sub_0937ab0(Unk_CastJob* job, int32_t i, int32_t j);             // hit normal
Unk_ProbeHitObject sub_0937b40(Unk_CastJob* job, int32_t i, int32_t j);             // hit object
uint64_t           sub_0937ba0(Unk_CastJob* job, int32_t i, int32_t j);             // hit surface bits
Unk_Vec4           sub_0937e10(Unk_CastJob* job, int32_t i, int32_t j);             // hit point

// ---- simple probes (simple-probe.cpp, TU 941) ---------------------------------------------------

// Result of a probe (0x50 bytes). [V 0x9242c6..0x92434e, 0x924514..0x92457a]
struct Unk_ProbeResult
{
    Unk_Vec4        m_normal;    // +0x00 [V]
    Unk_Vec4        m_point;     // +0x10 [V][I role]
    uint64_t        m_surface;   // +0x20 [V] surface bits [I]
    float           m_t;         // +0x28 [V] hit fraction
    uint32_t        pad_2c;
    RigidBodyHandle m_hBody;     // +0x30 [V]
    void*           m_hRec;      // +0x40 [V] process handle of the hit object
    uint32_t        m_hPid;      // +0x48 [V]
    uint32_t        pad_4c;
};

// Probe description and result (0xa0 bytes). [V stride 0xa0]
struct Unk_SimpleProbe
{
    Unk_Vec4        m_start;      // +0x00 [V]
    Unk_Vec4        m_dir;        // +0x10 [V] start to end; zero length: flag 0x10 [I]
    float           m_radius;     // +0x20 [V]
    uint8_t         pad_24[0xc];
    Unk_ProbeResult m_result;     // +0x30 [V]
    uint8_t         pad_80[0x10];
    float           m_fraction;   // +0x90 [V] -1 when nothing was hit
    uint8_t         pad_94[0xc];
};

struct Unk_Float3;   // 12-byte point, defined in unk/game-object.h [V 0x924b40]

// Query sphere of the feature edge database (0x20 bytes on the stack): center + radius in w, then
// a zero vector. [V 0x924de4..0x924e0a]
struct Unk_FeatureSphere
{
    __m128 m_sphere;   // +0x00
    __m128 field_10;   // +0x10 0 [I role]
};
// gamelib/feature/cedgedb.cpp (TU 709), roles UNRESOLVED.
void sub_06e4890(const Unk_FeatureSphere* pSphere, uint32_t* pCount, void* a2, void* a3, const Unk_Vec4* pCosLimit, float a5);
void sub_06e6740(const Unk_FeatureSphere* pSphere, const void* pUnused, uint32_t* pCount, void* a3);
void sub_06e6e20(const Unk_FeatureSphere* pSphere, const void* pUnused, uint32_t* pCount, void* a3);

// simple-probe.cpp (TU 941)
void     sub_0923d00(const char* file, int32_t line, const char* func);   // source location of the next kick
uint16_t sub_0923d20(const Unk_SimpleProbe* pProbes, uint32_t count);
void     sub_0923d80(Unk_CastJob* pJob, const Unk_SimpleProbe* pProbes, uint32_t count, int32_t a3, uint32_t flags, int32_t a5);
void     sub_0923e20(Unk_CastJob* pJob, const Unk_SimpleProbe* pProbes, uint32_t count, int32_t a3, uint32_t flags, int32_t a5);
void     _SimpleProbeBatched(Unk_SimpleProbe* pProbes, const void* pFilter, uint32_t count, uint32_t flags, int32_t a4);  // 0x923ec0 [N]
void     sub_0924100(Unk_CastJob* pJob, const Unk_SimpleProbe* pProbes, const void* pFilter, uint32_t count);
void     sub_09241b0(Unk_CastJob* pJob, Unk_SimpleProbe* pProbes, const void* pUnused, uint32_t count);
void     sub_0924380(Unk_CastJob* pJob, const Unk_Vec4* pStart, const Unk_Vec4* pDir, const void* pFilter, float radius);
float    sub_0924400(Unk_CastJob* pJob, Unk_Vec4 dir, Unk_ProbeResult* pResult);
float    sub_0924440(Unk_CastJob* pJob, Unk_Vec4 dir, Unk_ProbeResult* pResult, int32_t unused);
void     sub_09245a0(Unk_CastJob* pJob, const Unk_Vec4* pStart, const Unk_Vec4* pDir, const void* pFilter);
float    sub_0924610(Unk_CastJob* pJob, Unk_Vec4 dir, Unk_ProbeResult* pResult);
float    sub_09247e0(Unk_CastJob* pJob, Unk_Vec4 dir, Unk_ProbeResult* pResult);
float    sub_0924b40(const Unk_Float3& planePt, const Unk_Float3& n, const Unk_Float3& p0, const Unk_Float3& p1,
                     Unk_Float3* pClamped, Unk_Float3* pHit);
Unk_Vec4 sub_0924c90(const Unk_Vec4& planePt, const Unk_Vec4& n, const Unk_Vec4& p0, const Unk_Vec4& p1,
                     Unk_Vec4* pClamped, Unk_Vec4* pHit);
uint32_t sub_0924dc0(const Unk_Vec4* pPos, uint32_t* pCount, void* a2, void* a3, float radius, float a5);
uint32_t sub_0924e30(const Unk_FeatureSphere* pSphere, const void* a1, void* a2, uint32_t* pCount);
uint32_t sub_0924e50(const Unk_Vec4* pPos, uint32_t* pCount, void* a2, float radius);

#endif // UNK_NDPHYS_H
