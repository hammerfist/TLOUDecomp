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
#include "unk/process-handle.h"   // Unk_ProcessHandle (Unk_PhysFx, o55-gphys-4)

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

    uint8_t  pad_30[0x18];
    // +0x48 per-layer collision mask, indexed by layer [V 0x978eed, o55-gphys-3]; 64 entries fill
    // the object to 0x248 [I].
    uint64_t field_48[64];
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
    uint8_t            pad_508[0x5a0 - 0x508];
    float              field_5a0;            // +0x5a0 [V 0x925a75] step time [I]; 0: keyframe control off (o55-gphys-3)
    uint8_t            pad_5a4[0x601 - 0x5a4];
    bool               field_601;            // +0x601 [V 0x8ea6a2] compare with the world space body (o55-gphys-3)
    // Appended by o55-gphys-7 (havok-data.cpp, TU 931):
    uint8_t            pad_602[0x698 - 0x602];
    struct Unk_HavokBackgroundData* m_backgrounds[64];   // +0x698 [V 0x8f6f59] Havok::MAX_BACKGROUNDS [N]
    uint32_t           m_numBackgrounds;     // +0x898 [N 'g_havok.m_numBackgrounds < Havok::MAX_BACKGROUNDS']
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
    virtual void vf_20(); virtual void* vf_28(); virtual void vf_30(); virtual void vf_38();   // vf_28: pointer tested for NULL [V 0xa6b53f] (o55-gphys-5)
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
    uint8_t      pad_30[8];
    const uint8_t* field_38;   // +0x38 [V 0xa0b000] 16-byte joint records, +0 uint32 joint id (o55-ndanim-5)
    uint8_t      pad_40[0x10];
    uint32_t     field_50;     // +0x50 [V] id used by the retarget lookup sub_09d4130
};

// Retarget table entry, 0x28 bytes (table bss 0x1721480). [V 0x9d4130]
struct Unk_RetargetEntry
{
    const struct Unk_DcSkelRetarget* m_pRec;   // +0x00 [V 0x9d1c6f] DC record ('pSkelRetarget' [N]); unk/anim-layer.h (o55-ndanim-7)
    uint32_t    m_srcId;      // +0x08 [V]
    uint32_t    m_dstId;      // +0x0c [V]
    uint32_t    field_10;     // +0x10 [V 0xa0afc5] source skeleton hierarchy id (o55-ndanim-5)
    uint32_t    field_14;     // +0x14 [V 0xa0afcb] destination skeleton hierarchy id
    const void* m_pTable;     // +0x18 [V 0x977a91] retarget table handed to ApplyJointRetargets
    uint16_t    field_20;     // +0x20 [V 0x9779fd]
    uint16_t    field_22;     // +0x22 [V 0x9d4246] set by sub_09d4180 (0) / sub_09d4260 (1); nonzero skipped by sub_09d4340 (o55-ndanim-7)
    float       field_24;     // +0x24 [V 0xa0b0f6] 1.0 when built by anim-commands.cpp 0xa0ac90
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

// ---- composite-body penetration (composite-body-penetration.cpp, TU 1002) -----------------------
// Added by o55-gphys-3.

// Hierarchy record of a composite-body element: index of the parent element at +0x24 (negative at
// the root). [V 0x978583, 0x9786ae]
struct Unk_CompositeBodyNode
{
    uint8_t pad_00[0x24];
    int32_t m_parent;   // +0x24 [V] [I role]
};

// The game rigid body (gamephys.cpp, 0x120 bytes: kRigidBodySize in havok-alloc.cpp) as read by
// TU 1002.  unk/bound-frame.h declares RigidBody with its first 0x58 bytes only; this is a view of
// the same object (AsBody converts).  [V offsets]
struct Unk_RigidBodyData
{
    uint8_t                      pad_00[0x40];
    Unk_HkRigidBody*             m_pHkBody;   // +0x40 [V 0x978de2] physics body
    uint8_t                      pad_48[0xe];
    uint8_t                      field_56;    // +0x56 [V 0x8e97e2] bit 0 selects motion kind 2 or 1 [I]
    uint8_t                      pad_57[0x31];
    struct Unk_ProcessHandleRec* field_88;    // +0x88 [V 0x8eac39] owner process handle record (TU 925)
    uint32_t                     field_90;    // +0x90 [V 0x8eac45] owner process id
    uint8_t                      pad_94[0x12];
    uint16_t                     field_a6;    // +0xa6 [V 0x8eafa2] copied to physics body +0x214
    uint16_t                     pad_a8;
    uint16_t                     field_aa;    // +0xaa [V 0x8eafb0] copied to physics body +0x216
    // +0xac flags [V 0x8eac10]: bits 1..5 are pending changes applied by FrameSyncEnd.
    uint32_t                     field_ac_b0 : 1;
    uint32_t                     field_ac_b1 : 1;    // push locator to the physics body
    uint32_t                     field_ac_b2 : 1;    // push velocities to the physics body
    uint32_t                     field_ac_b3 : 1;    // push field_a6 / field_aa
    uint32_t                     field_ac_b4 : 1;    // push m_layer
    uint32_t                     field_ac_b5 : 1;    // push field_ac_18
    uint32_t                     field_ac_6 : 10;
    uint32_t                     field_ac_16 : 2;    // motion kind at the last sync (sub_08e97a0) [I]
    int32_t                      field_ac_18 : 5;    // [V 0x8eafdc] copied to physics body byte +0x4a
    uint32_t                     field_ac_23 : 3;
    uint32_t                     field_ac_b26 : 1;   // [V 0x8ea750] force the position update [I]
    uint32_t                     field_ac_27 : 5;
    float                        field_b0[3];  // +0xb0 [V 0x8ea973] angular velocity [I]
    float                        field_bc[3];  // +0xbc [V 0x8ea924] linear velocity [I]
    float                        field_c8[3];  // +0xc8 [V 0x8ea996] cleared after the velocity push
    float                        field_d4[3];  // +0xd4 [V 0x8ea99e]
    uint8_t                      pad_e0[0x10];
    uint16_t                     m_layer;     // +0xf0 [V 0x9787d4, 0x9795a3] collision layer [I]
    uint8_t                      pad_f2[6];
    const Unk_CompositeBodyNode* m_pNode;     // +0xf8 [V 0x978580]
    uint8_t                      pad_100[0x20];

    RigidBody* AsBody() { return (RigidBody*)this; }
};

// Composite body (composite-body.cpp, TU 939) as read by TU 1002.  Class name UNRESOLVED.
struct Unk_CompositeBodyData
{
    uint32_t                    field_00_lo : 16;
    uint32_t                    field_00_b16 : 1;   // +0x02 bit 0 [V 0x9795fd] skip the penetration update [I]
    uint32_t                    field_00_hi : 15;
    uint32_t                    pad_04;
    const Unk_PenetrationOwner* m_pOwner;          // +0x08 [V 0x978ef5] object ignored by the probes [I]
    uint32_t                    m_numBodies;       // +0x10 [V]
    uint8_t                     pad_14[0x34];
    Unk_RigidBodyData*          m_pBodies;         // +0x48 [V] 0x120-byte stride
};
void RegisterForPostHavokStep(Unk_CompositeBodyData* pBody);   // 0x922cb0 [N] (TU 939)

// One probe (8 bytes): from body m_from to body m_to, or past m_from when m_to is -1. [V 0x9786a0..0x9786f4]
struct Unk_CompositeProbe
{
    int32_t  m_to;     // +0x00 [V] [I role]
    uint32_t m_from;   // +0x04 [V] [I role]
};

enum { kMaxIgnoreBodies = 32 };   // [N 'm_numIgnoreBodies < kMaxIgnoreBodies'] [V] (0x310 - 0x110) / 0x10

// Penetration test of a composite body: each body-to-parent segment, and a segment past each leaf
// body, is probed in both directions by a cast job (probe i + m_numProbes is the inverse of probe
// i).  Class name UNRESOLVED; member names [N] from the assert text.
struct Unk_CompositeBodyPenetration
{
    Unk_CompositeBodyData* m_pBody;         // +0x00 [V]
    Unk_CompositeProbe*    m_pProbes;       // +0x08 [V]
    uint32_t               m_numProbes;     // +0x10 [V]
    uint32_t               pad_14;
    uint32_t*              field_18;        // +0x18 [V] per body: saved collision layer [I]
    uint32_t*              field_20;        // +0x20 [V] per probe (2 * m_numProbes): 0, 1 hit, 2 hit upstream [I]
    Unk_PenetrationHit*    field_28;        // +0x28 [V] per probe hit
    RigidBodyHandle*       field_30;        // +0x30 [V] per probe body hit
    uint32_t               field_38;        // +0x38 [V] frames with a penetration [I]
    bool                   field_3c;        // +0x3c [V] probes valid / clear [I]
    uint8_t                pad_3d[3];
    uint8_t                m_castJob[0xd0]; // +0x40 [V] cast job (Unk_CastJob)
    RigidBodyHandle        m_ignoreBodies[kMaxIgnoreBodies];   // +0x110 [V] [I name]
    uint32_t               m_numIgnoreBodies;                  // +0x310 [V][N]

    void    sub_09784f0(Unk_CompositeBodyData* pBody);                                         // init [I]
    void    sub_0978800();                                                                     // clear [I]
    void    sub_0978840(Unk_CompositeBodyData* pBody, const Unk_CompositeBodyPenetration* pOther);  // copy [I]
    void    sub_09789b0(int64_t delta, uintptr_t lo, uintptr_t hi);                            // relocate [I]
    void    sub_0978a50();                                                                     // reset [I]
    void    DisregardCollisionWith(const RigidBody* pBody);                                   // 0x978aa0 [N]
    void    sub_0978b80(const Unk_CompositeBodyData* pOther);
    int32_t sub_0978ca0(int32_t body) const;                                                  // probe from body [I]
    bool    sub_0978ce0(int32_t body) const;                                                  // body penetrating [I]
    void    sub_0978d50();                                                                     // kick the probes [I]
    bool    sub_0978fd0();                                                                     // gather the results [I]
    void    sub_0979560();                                                                     // update layers [I]
    void    sub_09795f0();                                                                     // post-step update [I]
    void    ApplyImpulse(int32_t probe, RigidBody* pBody, bool inverse);                       // 0x979730 [N]
};

void sub_0909670(RigidBody* pBody, uint32_t layer);   // rigid-body.cpp (TU 935): set collision layer [I]
RigidBody* sub_0a6c290(RigidBody* pBody);           // gamephys (TU 1198): the body when its physics body is of kind 1, else NULL [V]
float    sub_0a6ca20(RigidBody* pBody);             // gamephys (TU 1198) [I: inverse mass]
Unk_Vec4 sub_090ae60(RigidBody* pBody, Unk_Vec4 point);                   // rigid-body.cpp: velocity at a point [I]
void     sub_090bda0(RigidBody* pBody, Unk_Vec4 impulse, Unk_Vec4 point);  // rigid-body.cpp: apply impulse [I]
// Ray job (TU 948), prototypes as in nd-phys-script-funcs.cpp; roles [I].
void             sub_0936310(Unk_CastJob* job, int32_t i, uint64_t mask, uint32_t layers, const void* pIgnore);  // probe filter
Unk_Vec4         sub_09366b0(Unk_CastJob* job, int32_t i);             // probe start
Unk_Vec4         sub_09366d0(Unk_CastJob* job, int32_t i);             // probe end
bool             sub_0936800(Unk_CastJob* job, int32_t i, int32_t j);  // hit
Unk_HkRigidBody* sub_0936b60(Unk_CastJob* job, int32_t i, int32_t j);  // hit physics body
extern bool  g_1520ac4;   // .data, 1 [V]: penetration queries enabled [I]
extern float g_1520ac8;   // .data, 1.75 [V]: impulse factor [I]
extern bool  g_16e4370;   // bss [V]: debug draw of the probes [I]
extern bool  g_16e4371;   // bss [V]: keep the post-step update registered [I]

// ---- composite keyframe controller (composite-keyframe-controller.cpp, TU 942) ----------------
// Added by o55-gphys-3.

void RegisterForFrameSyncEnd(Unk_CompositeBodyData* pBody);   // 0x91fde0 [N] (TU 939)

// Ragdoll keyframe control settings [N: 'Ragdoll keyframe control settings %s not found'],
// looked up by id (LookupPointerOrDefault).  Per-joint groups of a settings record.  [V 0x9253d0]
struct Unk_KeyframeJointGroup
{
    const uint32_t* m_pJoints;     // +0x00 joint ids (sub_0907c70 of a body)
    uint32_t        m_numJoints;   // +0x08
    uint32_t        pad_0c;
    const void*     m_pSettings;   // +0x10 settings of these joints (stored per body, +0x30)
};
struct Unk_KeyframeControlSettings
{
    const void*                   m_pDefault;    // +0x00 settings of the other joints, may be NULL
    const Unk_KeyframeJointGroup* m_pGroups;     // +0x08
    uint32_t                      m_numGroups;   // +0x10
};

// Keyframed body (0x80 bytes). [V 0x925140 SetupBody, 0x925a60]
struct Unk_KeyframeBody
{
    uint32_t    m_bodyIndex;    // +0x00 [V] index in the composite body
    int32_t     m_jointIndex;   // +0x04 [V][N 'jointIndex >= 0']
    uint64_t    pad_08;
    __m128      field_10;       // +0x10 [V] position of the body in joint space [I]
    __m128      field_20;       // +0x20 [V] rotation of the body in joint space [I]
    const void* m_pSettings;    // +0x30 [V]
    uint64_t    pad_38;
    __m128      field_40[4];    // +0x40 [V 0x9263a5] controller state (0x925bc0) [I]
};

// Keyframe controller of a composite body.  Class name UNRESOLVED; member names [N] from the
// assert text ('m_numBodies < m_maxNumBodies').
struct Unk_CompositeKeyframeController
{
    Unk_CompositeBodyData* m_pBody;           // +0x00 [V]
    Unk_KeyframeBody*      m_pBodies;         // +0x08 [V] m_maxNumBodies entries
    Locator*               m_pTargets;        // +0x10 [V] per body: target locator (world) [I]
    uint32_t               m_numBodies;       // +0x18 [V][N]
    uint32_t               m_maxNumBodies;    // +0x1c [V][N]
    uint32_t               field_20;          // +0x20 [V] settings id
    bool                   field_24;          // +0x24 [V] reset the controller state on the next update [I]
    uint8_t                pad_25[3];
    RigidBodyHandle        field_28;          // +0x28 [V] reference body
    uint8_t                pad_38[8];
    __m128                 field_40;          // +0x40 [V] reference body sub_0a6cc10 (centre of mass [I])
    __m128                 field_50;          // +0x50 [V] reference body sub_0a6c600 (velocity [I])
    __m128                 field_60;          // +0x60 [V] reference body sub_0a6c6e0 (angular velocity [I])

    void                    sub_0924ea0(Unk_CompositeBodyData* pBody, uint32_t maxNumBodies);   // init [I]
    void                    sub_0924f10(Unk_CompositeBodyData* pBody, const Unk_CompositeKeyframeController* pOther);  // copy [I]
    void                    sub_0924fb0(int64_t delta, uintptr_t lo, uintptr_t hi);   // relocate [I]
    void                    sub_0925000(RigidBody* pBody);                            // set the reference body [I]
    void                    sub_09250c0();                                            // sample the reference body [I]
    void                    SetupBody(uint32_t bodyIndex, const void* pSettings);     // 0x925140 [N]
    Unk_KeyframeBody*       sub_09252b0(uint32_t bodyIndex);                          // find [I]
    void                    sub_09252f0(uint32_t settingsId);                         // set settings by id [I]
    void                    sub_0925360();                                            // re-apply settings [I]
    void                    sub_09253c0(const Unk_KeyframeControlSettings* pSettings);
    void                    sub_09253d0(const Unk_KeyframeControlSettings* pSettings);   // apply settings [I]
    void                    sub_09259d0();                                            // clear [I]
    void                    sub_09259e0();                                            // sample and reset [I]
    void                    sub_0925a60();                                            // targets from the joints [I]
};

// Rigid body queries (TU 1198 gamephys, TU 935 rigid-body.cpp).  Roles [I].
Unk_Vec4 sub_0a6cc10(const RigidBody* pBody);                         // centre of mass
Unk_Vec4 sub_0a6c600(const RigidBody* pBody);                         // linear velocity
Unk_Vec4 sub_0a6c6e0(const RigidBody* pBody);                         // angular velocity
Unk_Vec4 sub_0a6cc90(const RigidBody* pBody, const Locator& loc);     // loc.pos + loc.rot * physics body +0x1f0 [V]
int32_t  sub_0907c10(const RigidBody* pBody);                         // joint index of the body
uint32_t sub_0907c70(const RigidBody* pBody);                         // joint id of the body
Locator  sub_0908190(const RigidBody* pBody, const Locator& loc);     // locator relative to the body

// ---- TU 925 rigid-body-fse.cpp (shared/src/gamelib/ndphys) --------------------------------------
// Added by o55-gphys-3.  The physics body (Unk_HkRigidBody) fields this TU touches are accessed
// through offset helpers in the .cpp (+0x10 world, +0x4a, +0x4c filter info, +0x150 motion,
// +0x15c motion type, +0x1e0, +0x214, +0x216, +0x230, +0x240).

// [N 'g_pActivatedEntityList->m_numEntities < ActivatedEntityList::kMaxActivatedBodies']
struct ActivatedEntityList
{
    enum { kMaxActivatedBodies = 0xfff };              // [V cmp 0xfff, 0x8e9721]
    Unk_HkRigidBody* m_entities[kMaxActivatedBodies];  // +0x0000 [V 0x8e9770]
    uint32_t         m_numEntities;                    // +0x7ff8 [V][N]
};
extern ActivatedEntityList* g_16b91a8;   // [N 'g_pActivatedEntityList']

// [N 'g_pMotionChangeList->m_numBodies < MotionChangeList::kMaxChangedMotionBodies']
struct MotionChangeList
{
    enum { kMaxChangedMotionBodies = 0xfff };          // [V cmp 0xfff, 0x8ead34]
    RigidBody* m_bodies[kMaxChangedMotionBodies];      // +0x0000 [V 0x8ead8e]
    uint32_t   m_numBodies;                            // +0x7ff8 [V][N]
};
extern MotionChangeList* g_16b91b0;      // [N 'g_pMotionChangeList']

void ActivateEntity(Unk_HkRigidBody* pEntity, Unk_HkRigidBody* pItem);                     // 0x8e9700 [N]
void sub_08e96d0();
void sub_08e96e0();
void sub_08e96f0();
void sub_08e9780(RigidBody* pBody);
void sub_08e9790(RigidBody* pBody);
int32_t sub_08e97a0(const Unk_RigidBodyData* pBody);                                       // motion kind: -1 no body, 0..3
void sub_08e9800(Unk_HkRigidBody* pEntity, uint32_t layer, bool update);                   // set collision layer
void sub_08e9de0(const __m128* pPos, const __m128* pRot, Unk_HkRigidBody* pEntity,
                 Unk_HkRigidBody* pItem, float a, float b);                                // not reconstructed
void HavokSetPositionAndSync(const __m128* pPos, Unk_HkRigidBody* pEntity, Unk_HkRigidBody* pItem);   // 0x8ea290 [N]
void HavokSetPositionRotationAndSync(const __m128* pPos, const __m128* pRot,
                                     Unk_HkRigidBody* pEntity, Unk_HkRigidBody* pItem);  // 0x8ea370 [N]
void HavokSetTransformAndSync(const Unk_HkTransform* pTrans, Unk_HkRigidBody* pEntity,
                              Unk_HkRigidBody* pItem);                                    // 0x8ea4b0 [N]
void sub_08ea590(Unk_RigidBodyData* pBody, const Unk_HkQTransform* pXf, Unk_HkRigidBody* pItem, float a, float b);
void sub_08ea790(Unk_RigidBodyData* pBody, const Unk_HkQTransform* pXf, Unk_HkRigidBody* pItem);
void sub_08ea8f0(Unk_RigidBodyData* pBody, const Unk_HavokWorldSpace* pWs, Unk_HkRigidBody* pItem);
void sub_08eaab0(Unk_RigidBodyData* pBody, const Unk_HkQTransform* pXf, Unk_HkRigidBody* pItem);
void FrameSyncEnd(Unk_RigidBodyData* pBody, const Unk_HavokWorldSpace* pWs, RigidBody* pChanged,
                  Unk_HkRigidBody* pItem, float a, float b);                              // 0x8eac10 [N]

// Library calls (Havok, not reconstructed).  Roles [I].
bool    sub_08e4250();                                                  // TU 919: g_havok.m_pWorld != NULL [V]
int32_t sub_0e22920(const __m128* pQuat);                               // quaternion isOk
bool    sub_0e20d30(const Unk_HkTransform* pTrans);                     // transform isOk
void    sub_0f6d570(void* pMotion, const __m128* pPos);                 // set position
void    sub_0f6d580(void* pMotion, const __m128* pRot);                 // set rotation
void    sub_0f6d5b0(void* pMotion, const Unk_HkTransform* pTrans);      // set transform
void    sub_0f6d5d0(void* pMotion, const __m128* pVel);                 // set linear velocity
void    sub_0f6d5e0(void* pMotion, const __m128* pVel);                 // set angular velocity
void    sub_0f73d00(Unk_HkWorld* pWorld, Unk_HkRigidBody* pEntity, int32_t a, int32_t b);   // update filter on entity

// ---- feature-db-ref.cpp (TU 713) users; added by o55-gspl-1 ----
RigidBody* sub_0a6c270(RigidBody* pBody);         // gamephys (TU 1198): the body when its +0x40 object's +0x18 & 3 == 1, else NULL [V]
bool       sub_0a6c2b0(const RigidBody* pBody);   // gamephys (TU 1198): +0x40 object exists and its +0x10 is non-zero [V]
int32_t    sub_0909540(void* pBody);              // rigid-body.cpp (TU 935): motion type [I] (also declared locally in nd-attachable-object.cpp)

// ---- TU 930 buoyancy.cpp (shared/src/gamelib/ndphys); added by o55-gphys-4 ----------------------
// World lock pair around shape queries (havok-base.cpp, TU 919); no arguments [V 0x8f65b9, 0x8f65f6].
// (Also declared locally in nd-phys-script-funcs.cpp.)
void sub_08e4320();   // lock [I]
void sub_08e43c0();   // unlock [I]

// Library triangle shape embedded in the buoyancy controller at +0x50 (vtable 0x15052c0; slots
// +0x20/+0x28 are Unk_HkReferencedObject's 0x2bc1a0 / 0xe26a60; not derived from that view here
// because its pad_0c would move m_type).  Type 2 is the triangle
// shape type ['pSubShape->getType() == HK_SHAPE_TRIANGLE' in 0x8f4010].  Fields [V 0x8f3b40],
// roles [I].  The inline constructor is library code compiled into 0x8f3b40.
extern float g_1550968;   // 0.05 (data): default convex radius [I]
class Unk_HkTriangleShape
{
public:
    Unk_HkTriangleShape()
    {
        m_refCount = 1;
        m_type = 2;
        field_0d = 4;
        field_0e = 0;
        field_0f = 0;
        m_userData = 0;
        m_radius = g_1550968;
        m_weldingInfo = 0;
        m_weldingType = 6;
        m_isExtruded = 0;
        m_extrusion = _mm_setzero_ps();
    }
    virtual ~Unk_HkTriangleShape();   // library (not reconstructed)
    virtual void vf_10();             // 0x2bc1a0
    virtual void vf_18();             // 0xe26a60

    uint16_t m_memSizeAndFlags;   // +0x08 (not written by the constructor)
    uint16_t m_refCount;          // +0x0a [V] 1
    uint8_t  m_type;          // +0x0c [V] 2
    uint8_t  field_0d;        // +0x0d [V] 4
    uint8_t  field_0e;        // +0x0e [V] 0
    uint8_t  field_0f;        // +0x0f [V] 0
    uint64_t m_userData;      // +0x10 [V] 0
    float    m_radius;        // +0x18 [V] g_1550968
    uint16_t m_weldingInfo;   // +0x1c [V] 0
    uint8_t  m_weldingType;   // +0x1e [V] 6
    uint8_t  m_isExtruded;    // +0x1f [V] 0
    __m128   m_vertices[3];   // +0x20 [I]
    __m128   m_extrusion;     // +0x50 [V] 0
};
static_assert(sizeof(Unk_HkTriangleShape) == 0x60, "triangle shape");

// TU 928 (path-less, between ndphys TUs), declared by o55-greg-1 for region.cpp: index stored
// for a string id in the sorted table g_16b9658 (count g_16b9668), -1 when absent [V 0x8eb3d0].
int32_t sub_08eb3d0(uint32_t id);

// ---- TU 963 rigid-body-destruction.cpp (shared/src/gamelib/ndphys); added by o55-gphys-4 --------
// Library destruction objects as read by TU 963 (and destruction.cpp 0x910590).  Offsets [V], roles
// and names [I].  A physics body's breakable body is at Unk_HkRigidBody +0xe8.
struct Unk_HkBreakableShape;
struct Unk_HkBreakableShapeChild                 // 0x40 bytes [V 0x947614]
{
    uint8_t               pad_00[0x20];
    Unk_HkBreakableShape* m_pShape;              // +0x20 [V]
    uint8_t               pad_28[0x18];
};
struct Unk_HkBreakableShapeData
{
    uint8_t  pad_00[0x18];
    int32_t* field_18;                           // +0x18 [V 0x947632] first word: id [I]
};
struct Unk_HkBreakableShape
{
    uint8_t                    pad_00[0x20];
    uint8_t                    field_20;         // +0x20 [V 0x947798] bit 4 tested
    uint8_t                    pad_21[2];
    uint8_t                    field_23;         // +0x23 [V] 1: no id
    uint8_t                    pad_24[0x3c];
    Unk_HkBreakableShapeChild* m_children;       // +0x60 [V]
    int32_t                    m_numChildren;    // +0x68 [V]
    uint32_t                   pad_6c;
    Unk_HkBreakableShapeData*  field_70;         // +0x70 [V]
};
struct Unk_HkBreakableBody
{
    uint8_t               pad_00[0x18];
    Unk_HkBreakableShape* m_pShape;              // +0x18 [V]
    uint8_t               pad_20[0x40];
    void*                 field_60;              // +0x60 [V 0x94779e] tested for NULL
};
static inline Unk_HkBreakableBody* Unk_HkBreakable(const Unk_HkRigidBody* pBody)
{
    return *(Unk_HkBreakableBody* const*)((const uint8_t*)pBody + 0xe8);
}

// Point impulse request (0x80 bytes) taken by 0x9477b0.  [V 0x947be0, 0x947cb0]  The same layout
// is declared locally as Unk_PointImpulse in nd-phys-script-funcs.cpp (proposal: use this one).
struct Unk_ImpulseFlags                          // 2 bytes, allocated with context 0xc [V 0x947c5b]
{
    uint8_t field_00;                            // +0x00 [V] 0
    uint8_t field_01_b0 : 1;                     // +0x01 bit 0 [V]
    uint8_t field_01_b1 : 1;                     // +0x01 bit 1 [V]
    uint8_t field_01_hi : 6;
    Unk_ImpulseFlags() : field_00(0) {}
};
struct Unk_ImpulseRequest
{
    Unk_Vec4          m_point;                   // +0x00 [V]
    Unk_Vec4          field_10;                  // +0x10 [V]
    Unk_Vec4          field_20;                  // +0x20 [V]
    Unk_Vec4          field_30;                  // +0x30 [V] (float read at +0x30 by 0x9477b0)
    Unk_Vec4          field_40;                  // +0x40 [V]
    Unk_Vec4          field_50;                  // +0x50 [V]
    Unk_Vec4          field_60;                  // +0x60 [V]
    uint32_t          field_70;                  // +0x70 [V] flags (0x40 here; 0x9477b0 ORs 1)
    uint32_t          pad_74;
    Unk_ImpulseFlags* field_78;                  // +0x78 [V]
};
bool sub_09477b0(Unk_RigidBodyData* pBody, const Unk_ImpulseRequest* pReq);   // TU 963, not reconstructed
class Process;
void sub_0946fd0(Unk_RigidBodyData* pBody, Process* pOwner, void* pComposite, Unk_HkRigidBody* pHkBody,
                 uint8_t layerHi, bool flag56, uint16_t layer, void* pListener);   // TU 963, not reconstructed [I]
extern int32_t g_1520a70;   // data, 0x7e: count read by 0x946150 [V]
void sub_0910590(const Unk_HkBreakableShape* pShape, int32_t* pCount);   // destruction.cpp (TU 936): count [I]
void sub_0904440(Unk_RigidBodyData* pBody);   // rigid-body.cpp (TU 935) [I] (void* in tu_0805.cpp / nd-game-object.cpp)
void OnApplyMotionType(void* pComposite, Unk_RigidBodyData* pBody, int32_t kind, int32_t a);   // 0x91ceb0 [N] (TU 939)

// ---- TU 954 phys-fx.cpp (shared/src/gamelib/ndphys); added by o55-gphys-4 ----------------------
// Physics effects state of a rigid body (0x110 bytes, created by InitPhysFx 0x7e5220, which keeps
// its own local view Unk_PhysFx in nd-game-object.cpp: proposal, use this one).  Offsets [V
// 0x930c00 reset, 0x930d10, 0x931170..0x931270], roles [I].
struct Unk_PhysFxProto
{
    uint8_t  pad_00[0x0c];
    uint32_t m_numHits;                  // +0x0c [N 'm_pFxProto->m_numHits <= kMaxHits'] (kMaxHits 8 [V])
};
struct Unk_PhysFx
{
    RigidBodyHandle        m_hBody;      // +0x00 [V] body the effects belong to
    RigidBodyHandle        field_10;     // +0x10 [V] reset to the handle of NULL
    const Unk_PhysFxProto* m_pFxProto;   // +0x20 [N]
    float                  field_28;     // +0x28 [V] -1.0
    uint32_t               field_2c;     // +0x2c [V] 0
    uint32_t               field_30;     // +0x30 [V] 0
    uint8_t                field_34;     // +0x34 [V] 0
    uint8_t                field_35;     // +0x35 [V] 0
    uint16_t               pad_36;
    union {
        uint32_t           field_38;     // +0x38 [V] zeroed as a 32-bit word by the reset
        struct {
            uint16_t       field_38_lo;
            uint16_t       field_3a_b0 : 1;
            uint16_t       field_3a_b1 : 1;   // [V 0x931170]
            uint16_t       field_3a_b2 : 1;
            uint16_t       field_3a_b3 : 1;
            uint16_t       field_3a_b4 : 1;   // [V 0x931200] field_50 / field_60 valid
            uint16_t       field_3a_b5 : 1;   // [V 0x931150]
            uint16_t       field_3a_b6 : 1;   // [V 0x931170]
            uint16_t       field_3a_b7 : 1;   // [V 0x931270] field_70 valid
            uint16_t       field_3a_b8 : 1;   // [V] cleared by the reset
            uint16_t       field_3a_hi : 7;
        };
    };
    uint32_t               pad_3c;
    __m128                 field_40;     // +0x40 [V] (0, 1, 0, 0) after the reset; y read by 0x931170
    __m128                 field_50;     // +0x50 [V] smoothed vector (0x931200)
    __m128                 field_60;     // +0x60 [V] smoothed vector (0x931200)
    __m128                 field_70;     // +0x70 [V] smoothed vector (0x931270)
    uint8_t                pad_80[0x10];
    __m128                 field_90;     // +0x90 [V] 0
    uint32_t               field_a0;     // +0xa0 [V] 0
    uint32_t               pad_a4;
    Unk_ProcessHandle      m_processes[5];   // +0xa8 [V] effect processes, killed when the body changes
    float                  field_f8[4];  // +0xf8 [V] (-1, -1, -1, -1)
    float                  field_108;    // +0x108 [V] -1.0
    uint32_t               pad_10c;
};
static_assert(sizeof(Unk_PhysFx) == 0x110, "Unk_PhysFx size");
static_assert(offsetof(Unk_PhysFx, m_processes) == 0xa8, "Unk_PhysFx processes");
extern float  g_1520994;   // data 0.5: smoothing factor [V 0x931222]
extern __m128 g_1aa4940;   // (1, 1, 1, 1), set by tu_1490.cpp's static initialiser

// ---- sphere wind (ndlib/ndphys/wind.cpp, TU 1196; o55-gphys-5) -------------------------------

void sub_08e3df0();   // havok-base.cpp (TU 919): world write lock [I]
void sub_08e40f0();   // havok-base.cpp (TU 919): world write unlock [I]

// Axis-aligned box (min, max). [V 0xa6abe6]
struct Unk_HkAabb
{
    __m128 m_min;   // +0x00
    __m128 m_max;   // +0x10
};

// Library wind field: a referenced object with one slot, the wind vector at a point. [V vt 0x14ecef0]
class Unk_HkWind : public Unk_HkReferencedObject
{
public:
    virtual void vf_20(const __m128& pos, __m128& windOut) const = 0;   // slot +0x20 [V 0x14ecf20]
};

// Library AABB phantom (vt 0x150a450, data size 0x130: the wind phantom adds nothing [V 0xa6aa52]).
// Slot targets from the vtable: 0x20 0xf7b530, 0x28 0xf7b540, 0x30 0xa6b4d0 (inline, emitted in
// wind.cpp), 0x38 0xf6ef90, 0x40 0xf6f2f0, 0x48 0xf6f810, 0x50 0xf6f7e0, 0x58 0xf6f910,
// 0x60 0xf6fa80, 0x68 0xf6efa0, 0x70 0xa6b560 (inline, emitted in wind.cpp), 0x78 0xf6fa20.
class Unk_HkAabbPhantom : public Unk_HkReferencedObject
{
public:
    Unk_HkAabbPhantom(const Unk_HkAabb& aabb, uint32_t filterInfo);   // 0xf6edd0 [V 0xa6aa79]
    virtual ~Unk_HkAabbPhantom();                                      // 0xf6ef20 [V 0xa6b480]
    virtual void vf_20();
    virtual void vf_28();
    virtual uint32_t vf_30() const;
    virtual void vf_38();
    virtual void vf_40();
    virtual void vf_48(Unk_HkCollidable* pCollidable);   // 0xf6f810 [V 0xa6b4fc]: overlap added [I]
    virtual void vf_50();
    virtual void vf_58();
    virtual void vf_60();
    virtual void vf_68();
    virtual void vf_70();
    virtual void vf_78();

    void sub_0f6f310(const Unk_HkAabb& aabb);   // 0xf6f310 set the box [I]

    Unk_HkWorld* m_pWorld;   // +0x10 [V 0xa6a60d] NULL while not in a world
    uint8_t      pad_18[0x130 - 0x18];
};

// Listener interface of the wind region at +0x10 (a vptr only). [V 0xa6a837]
class Unk_HkWindRegionListener
{
public:
    virtual void vf_00();
};

// Library wind region (0x30 bytes [V 0xa6aa85]) applying a wind to the bodies in a phantom.
class Unk_HkWindRegion : public Unk_HkReferencedObject, public Unk_HkWindRegionListener
{
public:
    Unk_HkWindRegion(Unk_HkAabbPhantom* pPhantom, const Unk_HkWind* pWind, float f0, float f1);   // 0xfdaad0
    uint8_t pad_18[0x30 - 0x18];
};

void sub_0f75c90(Unk_HkWorld* pWorld, Unk_HkAabbPhantom* pPhantom);           // hkpWorld.cpp: add phantom [I]
void sub_0f76370(Unk_HkWorld* pWorld, Unk_HkAabbPhantom* pPhantom);           // hkpWorld.cpp: remove phantom [I]
void sub_0f76bf0(Unk_HkWorld* pWorld, Unk_HkWindRegionListener* pListener);   // hkpWorld.cpp: add listener [I]
void sub_0f76c60(Unk_HkWorld* pWorld, Unk_HkWindRegionListener* pListener);   // hkpWorld.cpp: remove listener [I]

// Spherical wind field (vt 0x14ecef0, 0x30 bytes [V 0xa6a94b]): strength falls off linearly to 0
// at the radius.  Class name UNRESOLVED.
class Unk_SphereWindField : public Unk_HkWind
{
public:
    Unk_SphereWindField(const __m128& center, float radius, float intensity)
        : m_center(center), m_radius(radius), m_intensity(intensity)
    {
        m_refCount = 1;   // INFERRED: the library base constructor, inline [V 0xa6a974]
    }
    virtual ~Unk_SphereWindField();                                       // 0xa6b380 / D0 0xa6b390
    virtual void vf_20(const __m128& pos, __m128& windOut) const;        // 0xa6b3d0

    __m128 m_center;      // +0x10 [V]
    float  m_radius;      // +0x20 [V][N 'GetRadius']
    float  m_intensity;   // +0x24 [V][N 'GetIntensity']
    uint64_t pad_28;
};

// Phantom of a sphere wind (vt 0x14ecf28); filters the bodies it reports (slot +0x48).
class Unk_WindPhantom : public Unk_HkAabbPhantom
{
public:
    Unk_WindPhantom(const Unk_HkAabb& aabb) : Unk_HkAabbPhantom(aabb, 0) {}
    virtual ~Unk_WindPhantom();                                   // 0xa6b480 / D0 0xa6b490
    virtual void vf_48(Unk_HkCollidable* pCollidable);            // 0xa6b4e0
};

// Owner-side handle of one sphere wind (0x28 bytes [V 0xa6a850]); member names from assert text.
// Embedded in WindTest (TU 352).  Class name UNRESOLVED ('g_numSphereWindsMoved').
struct Unk_SphereWind
{
    Unk_SphereWindField* m_wind;          // +0x00 [N 'm_wind']
    Unk_HkWindRegion*    m_windRegion;    // +0x08 [N 'm_windRegion']
    Unk_WindPhantom*     m_windPhantom;   // +0x10 [N 'm_windPhantom']
    float                field_18;        // +0x18 [V] base intensity
    float                field_1c;        // +0x1c [V] oscillation amplitude
    float                field_20;        // +0x20 [V] oscillation rate (1.0 by default)
    float                field_24;        // +0x24 [V] oscillation phase, wrapped at 2 pi

    Unk_SphereWind();                                                             // 0xa6a850
    void  AddToMovedList();                                                       // 0xa6a440
    void  sub_0a6a640();                                                          // update the phantom box
    bool  IsAddedToWorld() const;                                                 // 0xa6a710
    void  AddToWorldInternal();                                                   // 0xa6a720
    void  Init(const __m128& pos, float radius, float intensity);                 // 0xa6a870
    void  sub_0a6ab30(Unk_HkAabb* pAabb) const;                                   // box of the sphere
    void  sub_0a6ac00(float amplitude, float rate);                               // start oscillating
    void  UpdateOscillation(float dt);                                            // 0xa6acd0
    void  SetPosition(const __m128& pos);                                         // 0xa6ad80
    void  SetRadius(float radius);                                                // 0xa6ae80
    void  SetIntensity(float intensity);                                          // 0xa6af80
    Unk_Vec4 GetPosition() const;                                                 // 0xa6b080
    float GetRadius() const;                                                      // 0xa6b0e0
    float GetIntensity() const;                                                   // 0xa6b140
    void  sub_0a6b1a0();                                                          // destroy
    void  RemoveFromWorldInternal();                                              // 0xa6b1f0
    void  sub_0a6b320();                                                          // destroy if created
};
void UpdateHavokWind();   // 0xa6a4b0: once per frame, re-boxes the winds moved since the last call

extern Unk_SphereWind* g_1759200[16];   // moved list (kMaxMovingSphereWinds [N]) [V 0xa6a48f]
extern uint32_t        g_1759280;       // g_numSphereWindsMoved [N assert text] [V 0xa6a447]

// ---- cloth collider (gamelib/ndphys/cloth-collide.cpp, TU 920; o55-gphys-5) -----------------

class Process;

// Prototype vertex (0x30 bytes). [V 0x8e4c20, 0x8e5100]
struct Unk_ClothColliderProtoVert
{
    float    m_pos[3];     // +0x00 scaled by the prototype scale
    float    field_0c;     // +0x0c edge radius, at least 0.001 [V 0x8e511a]
    uint32_t field_10;     // +0x10 joint id; 0: use field_14
    uint32_t field_14;     // +0x14 vertex name (edges refer to it) and default joint id
    uint32_t field_18;     // +0x18 copied to the sphere record +0x04
    uint32_t field_1c;     // +0x1c copied to +0x10
    uint32_t field_20;     // +0x20 copied to +0x14
    uint32_t field_24;     // +0x24 copied to +0x18
    uint32_t field_28;     // +0x28 copied to +0x08
    float    field_2c;     // +0x2c >= 0: the vertex also gets a sphere record (radius) [I]
};

// Prototype edge (0x10 bytes): the names of its two vertices. [V 0x8e50c1, 0x8e4e80]
struct Unk_ClothColliderProtoEdge
{
    uint32_t field_00;    // +0x00 vertex A name
    uint32_t field_04;    // +0x04 vertex B name
    uint8_t  field_08;    // +0x08 non-zero: edge disabled at Init
    uint8_t  pad_09[7];
};

// Collider prototype ('pProto', 'pExternalColliderProto'). [V 0x8e4ae8..0x8e4b00]
struct Unk_ClothColliderProto
{
    uint32_t                          pad_00;
    float                             field_04;   // +0x04 scale
    const Unk_ClothColliderProtoVert* field_08;   // +0x08 vertices
    const Unk_ClothColliderProtoEdge* field_10;   // +0x10 edges
    uint32_t                          field_18;   // +0x18 number of vertices
    uint32_t                          field_1c;   // +0x1c number of edges
    uint32_t                          field_20;   // +0x20 maxExternalVerts [N]
    uint32_t                          field_24;   // +0x24 maxExternalEdges [N]
    uint8_t                           field_28;   // +0x28 reserve external slots
};

// Collider vertex (Vert [N], 0x10 bytes): position in joint space and joint index (m_joint [N]).
struct Unk_ClothColliderVert
{
    float   m_pos[3];   // +0x00
    int32_t m_joint;    // +0x0c [N 'm_pVerts[ii].m_joint >= 0']; read as 16 bits by 0x8e6060
};

// Collider edge (0x10 bytes): radius and vertex index of both ends. [V 0x8e5080]
struct Unk_ClothColliderEdge
{
    float   field_00;   // +0x00 radius at A
    float   field_04;   // +0x04 radius at B
    int32_t field_08;   // +0x08 vertex A
    int32_t field_0c;   // +0x0c vertex B
};

// Sphere record (0x20 bytes), one per vertex with field_2c >= 0, terminated by vertex 9999.
struct Unk_ClothColliderSphere
{
    uint32_t field_00;   // +0x00 vertex index
    uint32_t field_04;
    uint32_t field_08;
    float    field_0c;   // +0x0c 1 / field_2c, 0 at or below 1e-5
    uint32_t field_10;
    uint32_t field_14;
    uint32_t field_18;
    uint32_t pad_1c;
};

// Cloth collider (sizeof 0xc0: the vertices follow the object, assert at 0x8e4bd9).  The data
// before +0x40 is not touched by this TU.  Class name UNRESOLVED.
struct Unk_ClothCollider
{
    uint8_t                       pad_00[0x40];
    Unk_ClothColliderVert*        m_pVerts;              // +0x40 [N]
    Unk_ClothColliderEdge*        field_48;              // +0x48 edges
    Unk_ClothColliderSphere*      field_50;              // +0x50
    uint32_t                      field_58;              // +0x58 maximum number of vertices
    uint32_t                      m_maxNumEdges;         // +0x5c [N]
    uint32_t                      field_60;              // +0x60 number of own vertices
    uint32_t                      field_64;              // +0x64 number of enabled edges
    uint32_t                      field_68;              // +0x68 number of sphere records
    uint32_t                      field_6c;              // +0x6c number of external vertices
    uint32_t                      field_70;              // +0x70 number of external edges
    uint32_t                      pad_74;
    __m128*                       field_78;              // +0x78 vertices in a parent space [I]
    __m128*                       field_80;              // +0x80 vertices transformed by 0x8e6130
    __m128*                       field_88;              // +0x88
    float*                        field_90;              // +0x90 largest edge radius per vertex
    const Unk_ClothColliderProto* m_pProto;              // +0x98 [N]
    const Unk_ClothColliderProto* field_a0;              // +0xa0 external prototype
    uint8_t                       pad_a8[8];
    uint64_t                      m_edgeEnabledBits[1];  // +0xb0 [N] kMaxColliderEdges = 64
    uint32_t                      field_b8;              // +0xb8 user id of the external object
    uint32_t                      field_bc;              // +0xbc size of the object and its arrays

    void Init(const Unk_ClothColliderProto* pProto, Process* pObj);                            // 0x8e4a80
    void sub_08e4f10(const uint64_t* pEnabledBits);                                            // build the edges
    void InitEdge(const Unk_ClothColliderProto* pProto, uint32_t iEdge, uint32_t iOut, uint32_t vertBase);   // 0x8e5080
    void InitExternalBindings(Process* pObj, const Unk_ClothColliderProto* pExternalColliderProto);   // 0x8e5ce0
    void sub_08e6000();                                                                        // drop external bindings
    void sub_08e6020(const Locator& parent, const Locator* pJoints);                           // external vertices
    void sub_08e6130(const Unk_Mat44& m);                                                      // transform field_80
    void sub_08e6400(const uint64_t* pEnabledBits);                                            // set enabled edges
    void sub_08e64e0(ptrdiff_t delta, char* lo, char* hi);                                     // relocate
};

// ---- cloth (gamelib/ndphys/cloth.cpp, TU 960; o55-gphys-5) ------------------------------------

// Composite body (composite-body.cpp, TU 939) as read by cloth.cpp: number of bodies and the body
// array (0xac0-byte stride) [V 0x91a360].  Class name UNRESOLVED.
struct Unk_CompositeBody
{
    uint8_t  pad_00[0x38];
    uint32_t field_38;   // +0x38 [V 0x939444] number of bodies
    uint8_t  pad_3c[0x80 - 0x3c];
    void*    field_80;   // +0x80 [V 0x91a360] bodies
};
void* sub_091a360(const Unk_CompositeBody* pBody, uint32_t index);   // composite-body.cpp: body `index`, NULL past the end [V]

// Cloth body fields read by ClothRelease (cloth-body.cpp, TU 929).  Class name UNRESOLVED.
struct Unk_ClothBuffer
{
    void*   field_00;   // +0x00 [V 0x93ac58] buffer released later
    uint8_t pad_08[0x18];
};
struct Unk_ClothBody
{
    uint8_t         pad_000[0x1d8];
    uint32_t        field_1d8;        // +0x1d8 [V 0x93ac7d] non-zero: field_4b0 is released too
    uint8_t         pad_1dc[0x4b0 - 0x1dc];
    void*           field_4b0;        // +0x4b0 [V]
    uint8_t         pad_4b8[0x528 - 0x4b8];
    uint64_t        field_528;        // +0x528 [V]
    uint8_t         pad_530[0x10];
    void*           field_540;        // +0x540 [V]
    uint8_t         pad_548[0x18];
    Unk_ClothBuffer field_560[25];    // +0x560 [V 0x93ac64: 0x320 bytes]
};

// Deferred release of a cloth's GPU buffers (0x220 bytes; member names from assert text).
struct Unk_ClothReleaseInfo
{
    void*    m_buffers[64];     // +0x000 [V]
    uint64_t field_200;         // +0x200 [V] passed to UnmapComputeQueue
    uint64_t m_frameNumber;     // +0x208 [N]
    int32_t  m_bufferCount;     // +0x210 [N]
    uint32_t pad_214;
    void*    field_218;         // +0x218 [V] freed by sub_0c81070 when set
};

void   AddClothOwner(Process* pOwner);           // 0x939190 [N]
void** sub_09393a0();                            // bodies of every cloth owner, NULL-terminated
void   sub_093a840();                            // flags every cloth-owner body (+0x4f3)
void   ClothRelease(const Unk_ClothBody* pCloth);   // 0x93aba0 [N]

extern Unk_ProcessHandle     g_16e1a90[64];      // g_clothOwners [N] (kMaxClothOwners) [V 0x9391eb]
extern volatile int64_t      g_16e1e90;          // spin lock of g_clothOwners [V 0x93919e]
extern Unk_ClothReleaseInfo  g_16d9040[64];      // release infos (kMaxClothReleaseInfos [N]) [V 0x93ac09]

// ---- cedgedb.cpp (TU 709) users; appended by o55-gfeat-1 ----
// rigid-body.cpp (TU 935, not reconstructed).  GetGameLocatorWs [N]: this in rdi, the locator
// written through rsi, a 32-bit third argument [V 0x6e2ec0 passes 0]; no return value read [I].
void GetGameLocatorWs(RigidBody* pBody, Locator* pOut, int32_t a2);
// InitFixed [N]: four 64-bit arguments, rsi and rcx tested as pointers [V 0x9052fe]; roles [I].
bool InitFixed(RigidBody* pBody, void* a1, void* a2, void* a3);
// Ray job (TU 948): the probe has a hit (same prototype as nd-phys-script-funcs.cpp's local one).
bool sub_0937810(Unk_CastJob* job, int32_t i, int32_t j);

// Appended by o55-gctl-1: single-probe ray cast (TU 958 addresses; called on a job built by
// sub_0935bc0).  Filter block 0x28 bytes on the stack [V 0x18ff24]; roles [I].
struct Unk_ProbeFilter28
{
    uint64_t m_layers;    // +0x00 [V] 0x10001a
    uint64_t field_08;    // +0x08 [V] 0
    void*    field_10;    // +0x10 [V] 0; process handle record to ignore [I] (0x936d47)
    uint32_t field_18;    // +0x18 [V] 0; its id [I]
    uint32_t pad_1c;
    uint64_t field_20;    // +0x20 [V] 0
};
void     sub_0936c50(Unk_CastJob* job, const Unk_Vec4* pFrom, const Unk_Vec4* pTo, const Unk_ProbeFilter28* pFilter,
                     int32_t a4);                       // open with one probe and kick [I]
Unk_Vec4 sub_0936e10(Unk_CastJob* job);                 // wait; hit fraction of the first hit (splat) [I]

// ---- water-detector.cpp (TU 964); appended by o55-gmix-1 ----------------------------------------
struct Unk_Float3;            // unk/game-object.h
struct Unk_ProcessHandle;     // unk/process-handle.h
struct Unk_JobHandle;         // unk/startup.h

// Sphere job (TU 958), further entries used by the water probe job.  Roles [I].
void     sub_0937240(Unk_CastJob* job, uint32_t i, const Unk_Vec4* pStart, const Unk_Vec4* pEnd);   // probe i: start (xyz), end [V 0x937240]
void     sub_09370e0(Unk_CastJob* job, const char* file, int32_t line, const char* func,
                     uint32_t count);                    // kick; count != 0 replaces +0x50 [V 0x9370e0]
void     sub_09372e0(Unk_CastJob* job, uint64_t layers, uint64_t a2,
                     const Unk_ProcessHandle* pIgnore);  // filter of every probe [V 0x9372e0]
Unk_Vec4 sub_0937a60(Unk_CastJob* job, uint32_t i, uint32_t j);   // start + (end - start) * max(0, t): hit point [V 0x937a60]

// Water surface query system (TU 1416, no path; object g_1a999a0).  Same prototypes as the local
// copies in particle-multi-spawner.cpp.  Handle = {int32 index, uint32 frame} [V 0xc12d30].
extern uint8_t g_1a999a0[];
bool sub_0c12d30(void* pSys, const int32_t* pHandle, void** ppResults);   // results (0x24-byte record) of a finished query
bool sub_0c12e00(void* pSys, const int32_t* pHandle);                     // query still pending [I] (index != -1, frame current)
void sub_0c129d0(void* pSys, uint32_t count, const Unk_Float3* pPositions, int32_t* pHandle, uint32_t mask);   // start a query

// Probe handle: index into the manager's array and the frame it was added. [V 0x948270]
struct Unk_WaterProbeHandle
{
    int32_t  m_index;   // +0x00 [V] -1: none
    uint32_t m_frame;   // +0x04 [V] g_1524a70.field_18 +0x38 at AddProbe
};

// One probe (0x40 bytes, allocated with context 0x21, alignment 0x10). [V 0x948150, 0x948330]
struct Unk_WaterProbe
{
    Unk_Vec4 m_pos;            // +0x00 [V] sweep start
    Unk_Vec4 m_waterSurface;   // +0x10 [N 'IsFinite(pData->m_waterSurface)'] written by JobEntry
    Unk_Vec4 m_normal;         // +0x20 [V] hit normal, (0,1,0) without a hit
    float    m_radius;         // +0x30 [V] sphere radius (sub_09372b0)
    float    m_height;         // +0x34 [V] sweep end = m_pos + (0, m_height, 0)
    bool     m_hit;            // +0x38 [V]
    uint8_t  pad_39[7];
};

// Probe manager g_16e1f40 (0x830 bytes: job-name record g_16e2770 follows).  The job is registered
// as 'WaterProbeManagerJobEntry' [N] (class name not proven).
struct Unk_WaterProbeMgr
{
    enum { kMaxNumProbes = 0x100 };                // [N assert text] [V 0x9481cd]
    Unk_WaterProbe*  m_probes[kMaxNumProbes];       // +0x000 [V]
    uint32_t         m_numProbes;                   // +0x800 [N 'm_numProbes < kMaxNumProbes']
    uint32_t         pad_804;
    Unk_JobHandle*   m_pJobCounter;                 // +0x808 [V] counter of the kicked JobEntry
    volatile int64_t m_lock;                        // +0x810 [V] spin lock (unk/memory.h idiom)
    uint64_t         pad_818;
    uint64_t         field_820;                     // +0x820 [V] zeroed by the static initialiser only
    uint64_t         pad_828;

    void AddProbe(Unk_WaterProbeHandle* pHandle, Unk_WaterProbe** ppProbe);   // 0x948110 [N assert]
    bool sub_0948270(const Unk_WaterProbeHandle* pHandle) const;             // handle added last frame [I]
    void sub_0948290();                                                       // kick JobEntry [I]
    void sub_0948640();                                                       // wait, then clear [I]
};
extern Unk_WaterProbeMgr g_16e1f40;
extern bool              g_16e2788;   // [V 0x9488c4] only read; when set, Update always uses probes [I]
void JobEntry(uint64_t arg);          // 0x948330 [N] the probe job

// Surface query result holder (0x60 bytes) on the water query system. [V 0x947f00, 0x947f90]
struct Unk_WaterQuery
{
    Unk_WaterProbeHandle m_handle;   // +0x00 [V] query handle of g_1a999a0
    float    m_pos[3];               // +0x08 [V] detector position
    float    m_queryPos[3];          // +0x14 [V] position handed to sub_0c129d0
    float    m_offset[3];            // +0x20 [V] surface - m_pos
    float    m_2c;                   // +0x2c [V] subtracted from y of the position (sub_09487c0)
    bool     m_30;                   // +0x30 [V] set when a result arrived
    bool     m_31;                   // +0x31 [V] surface above m_pos and both g_1a999a0 +0x38dc/+0x38dd set
    uint8_t  pad_32[0xe];
    Unk_Vec4 m_surface;              // +0x40 [V] result record +0x00
    Unk_Vec4 m_normal;               // +0x50 [V] result record +0x10; (0,1,0) by default

    void sub_0947f00();                          // initialise [I]
    void sub_0947f30();                          // initialise (second copy) [I]
    void sub_0947f60(const Unk_Vec4& pos);       // set position, poll
    void sub_0947f90();                          // poll the query, restart it
};

// Water detector (0x88 bytes): surface query or a water probe. [V 0x948730, 0x9487d0]
struct Unk_WaterDetector : Unk_WaterQuery
{
    float                m_60;          // +0x60 [V] 0.01 by default; probe radius
    uint32_t             pad_64;
    Unk_WaterProbe*      m_pResult;     // +0x68 [V] m_pProbe when its handle is from last frame, else NULL
    Unk_WaterProbe*      m_pProbe;      // +0x70 [V] probe added by AddProbe
    Unk_WaterProbeHandle m_probeHandle; // +0x78 [V]
    bool                 m_80;          // +0x80 [V] last Update used the surface query
    uint8_t              pad_81[7];

    void     sub_0948730();                         // initialise [I]
    void     sub_0948780();                         // initialise, keeping +0x60..+0x77 [I]
    void     sub_09487c0(float f);                  // m_2c = m_60 = f
    void     Update(const Unk_Vec4& pos, float height);   // 0x9487d0 [N assert]
    Unk_Vec4 sub_09489d0() const;                   // position of the query or of the probe
    void     sub_0948a20();                         // invalidate the probe handle
};

// Plain water-probe user (0x20 bytes). [V 0x9486a0]
struct Unk_WaterProbeUser
{
    float                m_radius;      // +0x00 [V] copied to the probe's m_radius
    uint32_t             pad_04;
    Unk_WaterProbe*      m_pResult;     // +0x08 [V]
    Unk_WaterProbe*      m_pProbe;      // +0x10 [V]
    Unk_WaterProbeHandle m_handle;      // +0x18 [V]

    void sub_0948680();                             // invalidate the handle
    void sub_0948690();                             // invalidate the handle (second copy)
    void sub_09486a0(const Unk_Vec4& pos, float height);   // add a probe for this frame
};


// Appended by o55-gagt-1 (npc-snapshot.cpp TU 107).  rigid-body.cpp (TU 935), not reconstructed:
// reads p+0x40 (->+0x10, ->+0x20) and returns a pointer filled by sub_0928c60 (NULL without
// p+0x40).  Called on a character's composite body (+0x210)->+0x48. [V 0x909750, 0xc6403]
void* sub_0909750(void* p);


// Appended by o55-gagt-1 (body-manager.cpp TU 110).  jointed-body.cpp (TU 915), not reconstructed.
// The body is a character's first ragdoll ((+0x210)->+0x78[0], kind +0x7c == 3). [V 0xd9be0]
uint32_t sub_08d26c0(const void* pBody);                   // 0x8d26c0 joint count [I]
Locator  sub_08d2e90(const void* pBody, uint32_t index);   // 0x8d2e90 joint locator (sret) [I]

// simple-probe.cpp (TU 941, not reconstructed) [N _SimpleProbe]: ray (radius below a
// threshold) or sphere probe; returns the hit fraction.  Reads rdi, rsi, rdx, rcx, r8b, xmm0
// [V abi]; the caller in TU 151 also sets r9d = 0 and xmm1 = 0 (a6, a7: unread).
// Declared by o55-gbeh-2.
float _SimpleProbe(const Unk_Vec4* pStart, const Unk_Vec4* pDir, void* pResult, const void* pFilter,
                   float radius, bool a5, int32_t a6, float a7);

// collision-cast.cpp (TU 948): true when no cast job is pending (g_16d8ba8 NULL or its +0x20 == 0)
// [V 0x9283d0].  Asserted as 'ICollCastJob::IsAllComplete()' by DisableGameFrame (frame-params.cpp,
// appended by o55-ndmisc-2).
bool sub_09283d0(void);   // 0x9283d0

// ---- TU 951 (no path; not reconstructed); appended by o55-ndfx-2 for wetfx.cpp (TU 1165) ----
// Probe record of the batch cast helpers below: 0x90 bytes, stride 0x90.  sub_092a4f0 reads the
// start (+0x00), the direction (+0x10) and the radius (+0x20) [V 0x92a540..0x92a56b]; the
// initial values are from 0xa39a70.  Roles [I].
struct Unk_CastProbe90
{
    Unk_Vec4 m_start;      // +0x00 [V]
    Unk_Vec4 m_dir;        // +0x10 [V] passed with the fraction at 0x1145334
    float    m_radius;     // +0x20 [V]
    uint8_t  pad_24[0xc];
    float    field_30;     // +0x30 [V] -1.0 initially
    uint8_t  pad_34[0xc];
    Unk_Vec4 field_40;     // +0x40 [V] 0 initially
    Unk_Vec4 field_50;     // +0x50 [V]
    Unk_Vec4 field_60;     // +0x60 [V]
    Unk_Vec4 field_70;     // +0x70 [V]
    uint32_t field_80;     // +0x80 [V] 0 initially
    uint8_t  pad_84[0xc];
};
// Stores the source location used by the next kick (0x16d8f80 / 88 / 90) [V 0x929d40].
void     sub_0929d40(const char* file, int32_t line, const char* func);
// Opens the job with 'count' probes (vf_10(count, 1, flags, a4, 0, 0)), sets each probe and
// the filter, and kicks [V 0x92a4f0].
void     sub_092a4f0(Unk_CastJob* job, const Unk_CastProbe90* pProbes, uint32_t count,
                     const Unk_ProbeFilter28* pFilter, uint32_t flags, int32_t a4);
// Collects the results of a kicked job into the probes (rax written, 32-bit) [V 0x92a5c0].
uint32_t sub_092a5c0(Unk_CastJob* job, Unk_CastProbe90* pProbes, uint32_t count);

// ---- rigid-body.cpp (TU 935) / gamephys (TU 1198), not reconstructed; appended by o55-gint-1 for
// push-object-taps.cpp (TU 361).  Roles [I] (nd-game-object.cpp and nd-phys-script-funcs.cpp read
// them the same way).
Unk_Vec4  sub_0909ab0(const RigidBody* b);   // angular velocity (falls back to +0xb0..+0xb8) [V 0x909ae6]
Unk_Vec4  sub_0909b20(const RigidBody* b);   // linear velocity
struct Unk_Mat33;                            // unk/mat33.h
Unk_Mat33 sub_0a6c8e0(RigidBody* pBody);     // 3x3 matrix (sret, 0x24 bytes): world inertia tensor [I]
// Sphere job (TU 958): contact point and normal of hit j of probe i [V 0x2d6f13].
void      sub_0937910(Unk_CastJob* job, int32_t i, int32_t j, Unk_Vec4* pPoint, Unk_Vec4* pNormal);

// Ray job (TU 948): probe i from *pStart along *pDir for `length` (1.5 in character-hand-ik.cpp
// 0x672f5).  Roles [I] [V abi 0x936090].  Appended by o55-gply-3.
void sub_0936090(Unk_CastJob* job, int32_t i, const Unk_Vec4* pStart, const Unk_Vec4* pDir, float length);

// Waits for / releases a kicked job, copying results into pProbes when non-NULL [I]; called with
// NULL before the job's destructor by player-move-stick.cpp 0x535670.  Appended by o55-gply-4.
void     sub_092a3a0(Unk_CastJob* job, Unk_CastProbe90* pProbes);

// ---- ragdoll.cpp (TU 962) / jointed-body.cpp (TU 915), not reconstructed; appended by o55-gphy-1
// for character-ragdoll.cpp (TU 349).  Class names UNRESOLVED (no type registration): the
// ragdoll is Unk_14e87b8 (vtable vt_14e87b8, 28 slots, constructor 0x93f780 after the jointed-body
// constructor 0x8d2080; slots 13 and 20 are jointed-body code).  Only the members TU 349 touches.
class Process;
struct Unk_HkRigidBody;
struct Unk_JointedBodySkelB
{
    uint8_t  pad_00[0x30];
    int32_t  m_count;             // +0x30 [V 0x2b8d38] number of entries of Unk_JointedBodySkel::field_30
};
struct Unk_JointedBodySkel
{
    uint8_t                     pad_00[0x18];
    uint32_t                    m_numBodies;   // +0x18 [V 0x8d2854] returned by sub_08d2850
    uint8_t                     pad_1c[0x14];
    const int32_t*              field_30;      // +0x30 [V 0x2b8d41] per entry: body index or < 0
    uint8_t                     pad_38[8];
    const Unk_JointedBodySkelB* field_40;      // +0x40 [V 0x2b8d34] (also copied to +0x10 by 0x8d2129)
};
struct Unk_RagdollBodyDef          // 0x50 bytes [V new[] count * 0x50 at 0x93f9fe]
{
    uint8_t    pad_00[0x34];
    uint32_t   m_jointId;          // +0x34 [V 0x2b8d62, 0x2b947b] joint / body name id [I]
    uint8_t    pad_38[0x18];
};
struct Unk_RagdollBodyState        // 0x190 bytes [V imul 0x190 at 0x2b92e9]
{
    uint8_t    pad_00[0x160];
    Unk_Vec4   field_160;          // +0x160 [V 0x2b9303] position [I]
    float      field_170;          // +0x170 [V 0x2b92f0] > 0 triggers the impact effect [I]
    uint8_t    pad_174[0x1c];
};
class Unk_14e87b8
{
public:
    Unk_14e87b8();                                                       // 0x93f780
    virtual ~Unk_14e87b8();                                              // +0x00 D1 0x93f7c0, +0x08 D0 0x93f850
    // +0x10 0x93f870: init.  rsi is the owner process (handle +0x78/+0x8c read by 0x8d20d0), rdx
    // the skeleton (+0x40 read); the two floats are forwarded in xmm0/xmm1; the last two
    // stack arguments are not read by 0x93f870 [V].  Other roles UNRESOLVED.
    virtual void vf_10(Process* pOwner, const Unk_JointedBodySkel* pSkel, void* a3, void* a4, uint32_t a5,
                       float f0, float f1, bool a6, uint32_t a7, void* a8, bool a9, bool a10, void* a11,
                       int32_t a12, int32_t a13);
    virtual void vf_18();                                   // 0x93fe80 signature UNRESOLVED
    virtual void vf_20();                                   // 0x93ff70 signature UNRESOLVED
    virtual Unk_14e87b8* vf_28();                           // 0x2b95a0 returns this [V]
    virtual Unk_14e87b8* vf_30();                           // 0x2b95b0 returns this [V]
    virtual void vf_38();                                   // 0x941720 signature UNRESOLVED
    virtual void vf_40();                                   // 0x941b90 signature UNRESOLVED
    virtual void vf_48();                                   // 0x942d30 (rdi only [V abi])
    virtual void vf_50();                                   // 0x944250 signature UNRESOLVED
    virtual void vf_58();                                   // 0x944430 signature UNRESOLVED
    virtual void vf_60();                                   // 0x944790 signature UNRESOLVED
    virtual void vf_68();                                   // 0x8d8620 signature UNRESOLVED
    virtual void vf_70(Unk_HkRigidBody* pHkBody, const Unk_Vec4& posWs);   // 0x8db570 (empty) [I args]
    virtual void vf_78();                                   // 0x9460f0 signature UNRESOLVED
    virtual void vf_80();                                   // 0x9460e0 signature UNRESOLVED
    virtual void vf_88(int64_t delta, uintptr_t lo, uintptr_t hi);       // 0x9456b0 relocate [I]
    virtual void vf_90();                                   // 0x942650 signature UNRESOLVED
    virtual void vf_98();                                   // 0x942830 signature UNRESOLVED
    virtual void vf_a0();                                   // 0x8d8680 signature UNRESOLVED
    virtual void vf_a8();                                   // 0x945850 signature UNRESOLVED
    virtual void vf_b0();                                   // 0x940ac0 (rdi only [V abi])
    virtual void vf_b8();                                   // 0x944aa0 signature UNRESOLVED
    virtual void vf_c0();                                   // 0x941140 signature UNRESOLVED
    virtual bool vf_c8();                                   // 0x2b95c0 returns true [V]
    virtual bool vf_d0();                                   // 0x2b95d0 returns field_26d [V]
    virtual void vf_d8();                                   // 0x942b70 signature UNRESOLVED

    const Unk_JointedBodySkel*  m_pSkel;      // +0x08 [V 0x8d211d]
    uint8_t                     pad_10[0x40];
    void*                       field_50;     // +0x50 [V 0x2b92b7] body table (+0x10 array, 0x8d4bbb)
    uint8_t                     pad_58[0x70];
    Unk_RagdollBodyDef*         field_c8;     // +0xc8 [V 0x93fa06]
    uint8_t                     pad_d0[0x28];
    Unk_RagdollBodyState*       field_f8;     // +0xf8 [V 0x2b92a9]
    uint8_t                     pad_100[0x16d];
    bool                        field_26d;    // +0x26d [V 0x2b95d0]
    uint8_t                     pad_26e[7];
    bool                        field_275;    // +0x275 [V 0x2b9448] (0 after 0x93f870)
    uint8_t                     pad_276[2];
    bool                        field_278;    // +0x278 [V 0x2b9504]
    uint8_t                     pad_279[0x17];   // INFERRED: size 0x290 (the TU 349 subclass starts there)
};
// jointed-body.cpp (TU 915).  Same prototypes as the private copies in character.cpp.
uint32_t sub_08d2850(void* pBody);             // 0x8d2850 [V] m_pSkel->m_numBodies
void*    sub_08d4bb0(void* pBody, uint32_t i); // 0x8d4bb0 [V] body i of field_50 (+0x10 table) or NULL
uint32_t GetBodyIndex(void* pBody, const Unk_HkRigidBody* pHkBody);   // 0x8d4c30 [N assert text]
// ragdoll.cpp (TU 962): set the body bound at +0x258 and refresh (0x940830) when it changes [V].
void     sub_0940a60(Unk_14e87b8* pRagdoll, const RigidBody* pBody);

// character-ragdoll.cpp (TU 349, o55-gphy-1): DC list of per-joint impact effects (symbol
// 0xbc4d130c), 0x18-byte entries [V 0x2b8dd7].  Roles [I].
struct Unk_RagdollJointFx
{
    uint32_t m_jointId;   // +0x00 [V] matched against Unk_RagdollBodyDef::m_jointId
    uint32_t field_04;    // +0x04 [V] particle effect (soft impact) [I]
    uint32_t field_08;    // +0x08 [V] particle effect (hard impact) [I]
    uint32_t field_0c;    // +0x0c [V] sound (soft impact) [I]
    uint32_t field_10;    // +0x10 [V] sound (hard impact) [I]
    float    field_14;    // +0x14 [V] downward speed threshold between the two [I]
};
struct Unk_RagdollJointFxList
{
    uint32_t                  m_count;    // +0x00 [V]
    uint32_t                  pad_04;
    const Unk_RagdollJointFx* m_pItems;   // +0x08 [V]
};
// The character ragdoll (vtable vt_149e4e8, 28 slots), 0x2a0 bytes: allocated by the factory
// 0x2b8870 in tu_0347.cpp (which has its own overlay Unk_RagdollObj).  Constructor 0x2b8c50.
class Unk_149e4e8 : public Unk_14e87b8
{
public:
    Unk_149e4e8();                                                              // 0x2b8c50
    virtual ~Unk_149e4e8();                                                     // D1 0x2b9570, D0 0x2b9580
    virtual void vf_10(Process* pOwner, const Unk_JointedBodySkel* pSkel, void* a3, void* a4, uint32_t a5,
                       float f0, float f1, bool a6, uint32_t a7, void* a8, bool a9, bool a10, void* a11,
                       int32_t a12, int32_t a13);                               // 0x2b8c80
    virtual void vf_48();                                                       // 0x2b9290
    virtual void vf_70(Unk_HkRigidBody* pHkBody, const Unk_Vec4& posWs);       // 0x2b9430
    virtual void vf_88(int64_t delta, uintptr_t lo, uintptr_t hi);             // 0x2b9520
    virtual void vf_b0();                                                       // 0x2b9380
    void sub_02b8d30(const Unk_RagdollJointFx* pFx);                            // 0x2b8d30
    void sub_02b8d90(uint32_t listId);                                          // 0x2b8d90

    const Unk_RagdollJointFx** field_290;   // +0x290 [V] per body: pending impact effect or NULL
    bool                       field_298;   // +0x298 [V] the one-shot vf_70 effect has played
    uint8_t                    pad_299[7];
};
// character-ragdoll.cpp (TU 349): play the impact effect *ppFx at pos and clear it [V 0x2b8e30].
void sub_02b8e30(const Unk_RagdollJointFx** ppFx, Unk_Vec4 pos, Unk_Vec4 up, Unk_Vec4 vel);

// Sphere job (TU 958): filter of probe i (layer mask, second mask, process to ignore).  Same
// layout as nd-phys-script-funcs.cpp's local declaration (Unk_CastIgnore there).  Appended by o55-gmel-1. [V 0x9373f0]
void sub_09373f0(Unk_CastJob* job, int32_t i, uint64_t mask, uint32_t layers, const Unk_ProcessHandle* pIgnore);

// ---- t1ps4 game/gamephys/simple-breakable.cpp (TU 350); appended by o55-gmisc-1 ----------------
// Queries over the composite body (NdGameObject +0x210, Unk_CompositeBodyData) of a breakable
// object; called by the net code (0x431ca0, 0x4337e0, 0x433820, 0x433950, 0x432b90).  [V]
class NdGameObject;
struct Unk_RigidBodyData;
Unk_RigidBodyData* sub_02b98c0(const NdGameObject* pObj);   // first body whose breakable shape has bit 0x10 of +0x20
bool     sub_02bb4b0(const NdGameObject* pObj);             // sub_02b98c0(pObj) == NULL
bool     sub_02bb530(const NdGameObject* pObj);             // a breakable-kind body without a hierarchy node
void     GetJointsFromBreakableHierarchy(const Unk_HkBreakableShape* pShape, uint8_t* pJoints,
                                         uint8_t* pCount);  // 0x2bb590 [string-evidence]
uint32_t GetBrokenJoints(const NdGameObject* pObj, uint8_t* pJoints, uint32_t bufferSize);   // 0x2bb660 [string-evidence]

// ---- render-58 (particle.cpp, TU 914) ----
// havok-collision-cast.cpp (TU 958) 0x935c40: bytes needed by a cast job of 'count' casts
// (count * 0x50 * (a2 + 1) + count * 0x20 + round_up(count, 16) + 0x30).  Reads only esi, edx:
// rdi (the job) and ecx are passed by particle.cpp 0x8c60ba but not read [V].  Roles [I].
uint32_t sub_0935c40(Unk_CastJob* job, uint32_t count, uint32_t a2, uint32_t a3);
// ---- end render-58 ----
// composite-body.cpp (TU 939) 0x91e340, not reconstructed: index of the body bound to a joint (by
// id, through the owner +0x08 and sub_07e00e0 / sub_091c710), 0xffffffff for id 0 or no joint [V].
// Appended by o55-gint-4 for push-object-physics-driven.cpp.
uint32_t sub_091e340(const Unk_CompositeBodyData* pBody, uint32_t jointId);

// ---- throw-arc.cpp (TU 521); appended by o55-gply-9 ----------------------------------------------
// TU 1198 (no path): RigidBody of a collision object (tag in the low 2 bits of +0x18).  [V 0xa6c400]
RigidBody* sub_0a6c400(void* pCollidable);   // 0xa6c400
// TU 958: empty functions (ret) also held in the job vtables (0x14e8690 ray, 0x14e86f0 sphere),
// called directly with two constant colours [I] by reference.  Second argument UNRESOLVED (callers
// pass 1, 0x12c0001 or leave esi unset).  [V 0x7c0ae8, 0x5ade30, 0x50e278]
void sub_0936ed0(Unk_CastJob* job, uint32_t a1, int32_t a2, int32_t a3, const Unk_Vec4* pA, const Unk_Vec4* pB);   // ray
void sub_0938050(Unk_CastJob* job, uint32_t a1, int32_t a2, int32_t a3, const Unk_Vec4* pA, const Unk_Vec4* pB);   // sphere

// rigid-body.cpp (TU 935) 0x90b000, not reconstructed: sret Locator of a body (rdi out, rsi body):
// the body's +0x00 locator, adjusted by its +0x60/+0x70 data for motion types 0 (with +0xe8 set)
// and 2 [V].  Role [I].  (nd-game-object.cpp and character.cpp still declare it locally.)
// Appended by o55-gint-5 for push-object.cpp.
Locator sub_090b000(const RigidBody* pBody);
// rigid-body.cpp (TU 935) 0x909b90, not reconstructed: writes *pA to body +0xbc..+0xc4 and *pB to
// +0xb0..+0xb8 (xyz), sets bit 4 of +0xac [V].  Roles [I].  Appended by o55-gint-5.
void sub_0909b90(RigidBody* pBody, const Unk_Vec4* pA, const Unk_Vec4* pB);

// rigid-body-destruction.cpp (TU 963) 0x947cb0, same prototype as the definition.  Appended by
// o55-gmisc-2 (simple-explosive.cpp).
void sub_0947cb0(Unk_RigidBodyData* pBody, const Unk_Vec4* pPoint, const Unk_Vec4* pV);

// Appended by o55-gunk-3 for tu_0583.cpp.  Not reconstructed; roles [I].
// havok-collision-cast.cpp (TU 958): sphere job probe i: normalised (end - start), zero when the
// job's +0x44 bit 4 is set [V 0x937730]; and (hit record j +0x00) - (start + (end - start) *
// max(0, t)) [V 0x937c30].  Both sret.
Unk_Vec4 sub_0937730(Unk_CastJob* job, int32_t i);
Unk_Vec4 sub_0937c30(Unk_CastJob* job, int32_t i, int32_t j);
// rigid-body.cpp (TU 935) 0x90b170: sret Locator of a body from its +0x20 locator (adjusted by
// motion type like sub_090b000) [V 0x90b170].
Locator sub_090b170(const RigidBody* pBody);

// Appended by o55-gply-14 (player-collision.cpp): sphere job (TU 958), the 16-byte vector at
// +0x00 of probe i's 0x50-byte record (+0xb0 array), sret [V 0x9376d0].  Role [I]: probe start.
Unk_Vec4 sub_09376d0(Unk_CastJob* job, int32_t i);

// Appended by o55-gply-15 (nd-player-collision.cpp): havok-collision-cast.cpp (TU 958) 0x937d70,
// the three vertices of hit (i, j) into pVerts[3]; false when not available.  [V abi, 0x7fcd28]
bool sub_0937d70(Unk_CastJob* job, int32_t i, int32_t j, Unk_Vec4* pVerts);

// ---- collision-cast.cpp (TU 948): the cast-job base class --------------------------------------
// Appended by o55-gphys-6.  Base of the ray job (vtable 0x14e8650, TU 958) and the sphere job
// (vtable 0x14e86b0, TU 958); vtable 0x14e8388 (10 slots, no RTTI).  Class name [N] 'ICollCastJob'
// from the TU's own message 'ICollCastJob: Waiting for all jobs' and the assert text
// 'ICollCastJob::IsAllComplete()' (frame-params.cpp); that it is the class of vtable 0x14e8388 is
// [I] (the only polymorphic class this TU defines).  Unk_CastJob above (and the private copy in
// nd-phys-script-funcs.cpp) is the same class seen from callers; the free-function declarations
// sub_0927c10 / sub_0927f80 / sub_09283d0 name members of this class (proposal: retype callers).
// Slots 0x14e8398 (+0x00), 0x14e83a0 (+0x08) and 0x14e83b0 (+0x18) hold no internal pointer and
// are overridden by both derived jobs: pure virtual [I].  Layout [V] from 0x927b10 / 0x928030.
#include "unk/memory.h"   // Unk_SpinLock
struct Unk_JobHandle;     // unk/startup.h
struct Unk_Allocator;     // unk/startup.h

class ICollCastJob
{
public:
    ICollCastJob();                                                        // 0x927b10
    virtual void     vf_00() = 0;                                           // +0x00 reset; base body 0x927ba0 (tail-called by 0x935c00)
    virtual uint32_t vf_08(uint32_t count, uint32_t a2) = 0;                // +0x08 bytes needed [V 0x9280bb, 0x935c40]
    virtual void     Open(uint32_t count, uint32_t a2, uint32_t flags, uint32_t a4, void* pResultBuffer,
                          int32_t a6);                                      // +0x10 0x928030 [N assert function 'Open']
    virtual void     vf_18(const char* file, int32_t line, const char* func, int32_t count) = 0;   // +0x18 kick [V 0x935e50]
    virtual void     vf_20();                                               // +0x20 0x9281f0 close [I]
    virtual uint32_t vf_28();                                               // +0x28 0x9284a0 returns 0 (type UNRESOLVED)
    virtual void     vf_30(uint32_t a1, int32_t a2, int32_t a3, const Unk_Vec4* pA, const Unk_Vec4* pB);   // +0x30 0x9284b0 empty (debug draw [I])
    virtual ~ICollCastJob();                                                // +0x38 0x927c10, +0x40 D0 0x927c90
    virtual void     vf_48();                                               // +0x48 0x9284c0 empty, called once complete [V 0x928016]

    const char* sub_0927ab0() const;               // two-letter kind tag in a static buffer
    bool        sub_0927cf0(uint32_t size, uint32_t align) const;   // memory available [I]
    void*       sub_0927d60(uint32_t size, uint32_t align, int32_t a3, int32_t a4, int32_t a5, bool* pOutOfMemory);
    uint32_t    sub_0927ed0() const;               // current frame number of the job's clock [I]
    bool        sub_0927ef0() const;               // results still valid [I] (IsValid of both jobs calls it)
    void        sub_0927f80();                     // wait for completion [I]
    void        sub_0928250(uint32_t value);       // field_70 = value
    bool        sub_09283f0(uint32_t id) const;    // magic set and field_94 == id
    void        sub_0928430();                     // empty, called by the jobs' completion slots

    static int32_t sub_0927f40(uint32_t flags);
    static void    sub_0928260();
    static void    sub_09282b0();                  // wait for all jobs [I]
    static void    sub_0928300();                  // create the job counter (HavokInit)
    static void    sub_0928340();                  // wait and free the job counter (HavokClose)
    static bool    IsAllComplete();                // 0x9283d0 [N assert text]

    uint8_t          pad_08[0x18];
    Unk_SpinLock     field_20;           // +0x20 [V] xchg 0 / +0x30 = 0 in the constructor; held by 0x927f80
    uint32_t         field_40;           // +0x40 [V] 0xdeadf00d after reset
    uint32_t         field_44;           // +0x44 [V] bits 0..15 Open flags; 16..18 kind (1 ray, 2 sphere);
                                         //   19 open; 20 completion run; 21 kicked; 23 caller memory;
                                         //   24 frame of the second counter
    uint32_t         field_48;           // +0x48 [V] Open a4
    uint32_t         field_4c;           // +0x4c [V] frame number at Open
    uint32_t         field_50;           // +0x50 [V] probe count
    uint32_t         pad_54;
    void*            m_pTempCastMemory;  // +0x58 [V][N assert text]
    void*            field_60;           // +0x60 [V] cleared with +0x58
    void*            field_68;           // +0x68 [V] end of the memory
    volatile int64_t field_70;           // +0x70 [V] 1 at Open; close runs once (xadd)
    uint64_t         pad_78;
    Unk_JobHandle*   field_80;           // +0x80 [V] job counter waited for by close / 0x927f80
    uint8_t          pad_88[0xc];
    uint32_t         field_94;           // +0x94 [V] job id (compared with the selected id, 0x935ef6)
    const char*      field_98;           // +0x98 [V] kick a1 (file [I])
    const char*      field_a0;           // +0xa0 [V] kick a3 (printed with %s)
    int32_t          field_a8;           // +0xa8 [V] kick a2 (printed with %u)
    uint32_t         pad_ac;
};

extern void*          g_16d8b58;   // cleared by reset (role UNRESOLVED)
extern Unk_JobHandle* g_16d8ba8;   // counter of all cast jobs (sub_0c6a5e0 at HavokInit)
extern float          g_1520980;   // time (s) of the last out-of-memory event; -FLT_MAX initially

// havok-base.cpp (TU 919), not reconstructed.  [V]
int32_t* sub_08e4190(int32_t* pOut);   // *pOut = frame clock (g_1524a70.field_18 +0xa0); returns pOut (sret form)
bool     sub_08e4210();                // g_havok +0x4e0 set and g_1524a70.field_18 +0x60 != 0.0
void     sub_08e4470();                // empty
// havok-alloc-base.cpp (TU 937), not reconstructed.  [V] allocator for the contexts 0x20, 0x21,
// 0xb (flags & 3) or 0xc; g_havok +0x3c0 set.
Unk_Allocator* sub_0915c20();
Unk_Allocator* sub_0915c40();
Unk_Allocator* sub_0917750(uint16_t flags);
bool           sub_0917790();

// ---- havok-data.cpp (TU 931); appended by o55-gphys-7 ------------------------------------------
// Proto data loaded from actor and level packages, logged into the physics world.  Names [N] come
// from the assert texts of havok-data.cpp; roles [I].
class Level;
struct Unk_AnimSkelInfo;

// Level background collision [N 'pBackgroundData'].  [V 0x8f6ec0, 0x8f7580, 0x8f9a40]
struct Unk_HavokBackgroundData
{
    uint32_t   m_version;   // +0x00 [N 'pBackgroundData->m_version >= 7'] (unsigned compares)
    uint8_t    pad_04[0x1c];
    Level*     m_pLevel;    // +0x20 [V 0x8f6f61]
    RigidBody* m_pBody;     // +0x28 [V 0x8f6f83, 0x8f7318] background body (InitFixed) [I]
};

// Body proto [N 'pProto', 'pProtoBody'].  [V 0x8f7970, 0x8f80b0, 0x8f8740, 0x8f84b0]
struct Unk_HavokProtoBody
{
    uint32_t                m_size;          // +0x00 [N 'pProto->m_size < 512 * 1024']
    uint32_t                m_version;       // +0x04 [N 'pProto->m_version >= 2']
    Unk_HkRigidBody*        m_pRoot;         // +0x08 [V] loaded packfile root (rigid body [I])
    Unk_HkReferencedObject* field_10;        // +0x10 [V] cleared before the load, released by logout
    void*                   field_18;        // +0x18 [V 0x8f80c4] passed to sub_06e73d0
    uint8_t                 field_20;        // +0x20 [V 0x8f87e7] flags
    uint8_t                 pad_21[0x27];
    const uint64_t*         m_pPatPalette;   // +0x48 [N 'pProtoBody->m_pPatPalette']
    uint8_t                 m_data[0x10];    // +0x50 [N 'pProto->m_data'] packfile, m_size bytes [I]
};

struct Unk_HavokBreakableShape;

// Root object of a breakable proto's packfile.  [V 0x8f7d0c, 0x8f7d10, 0x8f7dfe]
struct Unk_HavokBreakableRoot
{
    uint8_t                  pad_00[0x18];
    Unk_HavokBreakableShape* field_18;   // +0x18 [V] root of the breakable shape hierarchy
    uint8_t                  pad_20[0x10];
    Unk_HkRigidBody*         field_30;   // +0x30 [V] rigid body
};

struct Unk_HavokBreakableEntry   // 0x28 bytes [V 0x8f8a34 stride, 0x8f8227]
{
    uint8_t pad_00[0x28];
};

// Breakable body proto [N 'pProto'].  [V 0x8f7b00, 0x8f8180, 0x8f89c0, 0x8f90f0]
struct Unk_HavokProtoBreakable
{
    uint32_t                 m_size;      // +0x00 [N]
    uint32_t                 m_version;   // +0x04 [N 'pProto->m_version >= 4']
    Unk_HavokBreakableRoot*  m_pRoot;     // +0x08 [V]
    uint64_t                 field_10;    // +0x10 [V 0x8f7ccf] cleared before the load
    Unk_HavokBreakableEntry* field_18;    // +0x18 [V 0x8f8a3c] entries, field_38 of them
    uint8_t                  field_20;    // +0x20 [V 0x8f9142] flags
    uint8_t                  pad_21[0x17];
    uint32_t                 field_38;    // +0x38 [V 0x8f81fc]
    uint32_t                 field_3c;    // +0x3c [V 0x8f7e68] address passed to sub_08f8aa0
    uint8_t                  m_data[0x10];   // +0x40 [N 'pProto->m_data']
};

struct Unk_HavokBreakableChild   // 0x40 bytes [V 0x8f8a70]
{
    uint8_t                  pad_00[0x20];
    Unk_HavokBreakableShape* field_20;   // +0x20 [V]
    uint8_t                  pad_28[0x18];
};

// Node of the breakable shape hierarchy [N 'pBShape'].  [V 0x8f89c0]
struct Unk_HavokBreakableShape
{
    uint8_t                  pad_00[0x10];
    Unk_HkShape*             field_10;   // +0x10 [V] physics shape
    uint8_t                  pad_18[0x48];
    Unk_HavokBreakableChild* field_60;   // +0x60 [V] children
    uint32_t                 field_68;   // +0x68 [V] child count (0: 'pBShape->isLeaf()' [N])
    uint32_t                 pad_6c;
    void*                    field_70;   // +0x70 [V] 'pBShape->getGraphicsShape()' [N]
    uint8_t                  pad_78[0x10];
    uintptr_t                field_88;   // +0x88 [V] index into the proto's field_18, relocated in place
};

// Constraint proto [N 'pProto'].  [V 0x8f7ef0]
struct Unk_HavokProtoConstraint
{
    uint32_t m_size;        // +0x00 [N]
    uint32_t pad_04;
    void*    m_pRoot;       // +0x08 [V]
    uint8_t  pad_10[0x10];
    uint8_t  m_data[0x10];  // +0x20 [N 'pProto->m_data']
};

struct Unk_HavokPieceEntry
{
    uint8_t             pad_00[0x30];
    Unk_HavokProtoBody* field_30;   // +0x30 [V 0x8f785a]
};

// Proto collection of an actor [N 'pColl'] (the mesh table's collision resource).  [V 0x8f7820]
struct Unk_HavokProtoCollection
{
    uint8_t                    pad_00[0x24];
    uint32_t                   m_numPieces;            // +0x24 [N 'pColl->m_numPieces']
    Unk_HavokPieceEntry**      field_28;               // +0x28 [V] m_numPieces entries
    uint32_t                   m_numBreakableBodies;   // +0x30 [N 'pColl->m_numBreakableBodies']
    uint32_t                   pad_34;
    Unk_HavokProtoBreakable**  field_38;               // +0x38 [V]
    uint32_t                   pad_40;
    uint32_t                   field_44;               // +0x44 [V] constraint count
    Unk_HavokProtoConstraint** field_48;               // +0x48 [V]
};

// Library array of 16-byte (object, class) pairs read by CheckObjectRegistry.  [V 0x8f83d0]
struct Unk_HkVariant
{
    void*       m_object;   // +0x00
    const void* m_class;    // +0x08 [V] passed to sub_0e27610
};
struct Unk_HkVariantArray
{
    Unk_HkVariant* m_data;   // +0x00
    int32_t        m_size;   // +0x08 (signed compares)
};

// Library class-name registry ['hkBuiltinTypeRegistry::getInstance().getClassNameRegistry()->
// getClassByName(className)' N].  Slots +0x28 [V 0x8f8416, 0x8f8422].
class Unk_HkClassNameRegistry
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20();
    virtual const void* vf_28(const char* className) const;   // getClassByName [N]
};
class Unk_HkBuiltinTypeRegistry
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20();
    virtual Unk_HkClassNameRegistry* vf_28();                 // getClassNameRegistry [N]
};
extern Unk_HkBuiltinTypeRegistry* g_1c1f6d0;   // the registry singleton (getInstance [N]) [V 0x8f840d]

// Physics world fields read by havok-data.cpp (library layout).  [V 0x8f6860, 0x8f877a]
struct Unk_HkSimIsland
{
    uint8_t pad_00[0x60];
    void**  field_60;   // +0x60 entities [I]
    int32_t field_68;   // +0x68 count (signed compares)
};
struct Unk_HkWorldView
{
    uint8_t           pad_00[0x30];
    Unk_HkSimIsland*  field_30;   // +0x30 [V] (fixed island [I])
    uint8_t           pad_38[8];
    Unk_HkSimIsland** field_40;   // +0x40 [V] islands, field_48 of them
    int32_t           field_48;
    uint32_t          pad_4c;
    Unk_HkSimIsland** field_50;   // +0x50 [V] islands, field_58 of them
    int32_t           field_58;
    uint8_t           pad_5c[0xc8 - 0x5c];
    const uint8_t*    field_c8;   // +0xc8 [V] per-shape-type table (4-byte entries from +0x220) [I]
};

extern void (*g_15208e8)(const char* name);   // out-of-date data report, = sub_08f6840 [V data]
void sub_08f6840(const char* name);
void sub_08f6860(Unk_HkWorldView* pWorld);
void HavokLoginLevel(Level* pLevel, Unk_HavokBackgroundData* pData);           // 0x8f6ec0 [N]
void HavokLoginLevelInternal(Level* pLevel, Unk_HavokBackgroundData* pData);   // 0x8f6fa0 [N] not reconstructed
void sub_08f7580(Level* pLevel, Unk_HavokBackgroundData* pData);   // logout of a level background [I]
void sub_08f7600(Level* pLevel, Unk_HavokBackgroundData* pData);   // not reconstructed
bool sub_08f7820(Unk_HavokProtoCollection* pColl, uint32_t skelId, const char* name);
bool HavokLoginProtoBody(Unk_HavokProtoBody* pProto, const char* name);                    // 0x8f7970 [N]
bool HavokLoginProtoBreakableBody(Unk_HavokProtoBreakable* pProto, const char* name);      // 0x8f7b00 [N] not reconstructed
void sub_08f7d70(Unk_HavokProtoBreakable* pProto, const char* name, Unk_AnimSkelInfo* pSkel);
bool HavokLoginProtoConstraint(Unk_HavokProtoConstraint* pProto, const char* name,
                               Unk_HavokProtoCollection* pColl);                            // 0x8f7ef0 [N]
void sub_08f8030(Unk_HavokProtoCollection* pColl);
void HavokLogoutProtoBody(Unk_HavokProtoBody* pProto);                                      // 0x8f80b0 [N]
void sub_08f8180(Unk_HavokProtoBreakable* pProto);                                          // not reconstructed
void CheckObjectRegistry(const Unk_HkVariantArray* pObjects);                               // 0x8f83d0 [N]
void HavokLoginShape(Unk_HkShape* pShape, const char* name, Unk_HavokProtoBody* pProtoBody);   // 0x8f84b0 [N]
void sub_08f8740(Unk_HavokProtoBody* pProto, const char* name);
void* sub_08f8860(uint32_t nameId);   // LookupPointerOrDefault(nameId + "-destruction", NULL)
void* sub_08f8880(uint32_t nameId);   // LookupPointerOrDefault(nameId + "-destruction-fx", NULL)
void HavokLoginBreakableShapeHierarchy(Unk_HavokBreakableShape* pBShape, Unk_HavokProtoBreakable* pProto,
                                       const char* name, bool flag);                       // 0x8f89c0 [N]
void sub_08f90f0(Unk_HavokProtoBreakable* pProto, const char* name, bool flag);
void sub_08f9170(Unk_HavokProtoCollection* pColl, Unk_AnimSkelInfo* pSkel, const char* name);
void sub_08f91c0(Unk_AnimSkelInfo* pSkel);
bool sub_08f9a40(const Level* pLevel);

// Destruction settings passed by value (0x68 bytes, on the stack) to sub_08f8aa0.  Values from
// 0x8f7e21..0x8f7ea4 [V]; roles UNRESOLVED.
struct Unk_HavokDestructionParams
{
    void*    field_00;   // +0x00 LookupPointerOrDefault(name + "-destruction")
    uint64_t field_08;
    uint32_t field_10;
    float    field_14;
    int32_t  field_18;
    int32_t  field_1c;
    float    field_20;
    float    field_24;
    float    field_28;
    int32_t  field_2c;
    int32_t  field_30;
    int32_t  field_34;
    int32_t  field_38;
    int32_t  field_3c;
    int32_t  field_40;
    int32_t  field_44;
    void*    field_48;   // +0x48 LookupPointerOrDefault(name + "-destruction-fx")
    uint64_t field_50;
    uint64_t field_58;
    uint64_t field_60;
};
// havok-data.cpp, not reconstructed.  Five register arguments and the by-value block [V abi].
void sub_08f8aa0(Unk_HavokBreakableShape* pBShape, Unk_HavokProtoBreakable* pProto, const char* name,
                 Unk_AnimSkelInfo* pSkel, uint32_t* p, Unk_HavokDestructionParams params);
// havok-data.cpp, not reconstructed.  rsi is never read [V abi 0x8f9290] ('AssignConstraintEntity' [N]
// assert function name, possibly inlined).
void sub_08f9290(Unk_HavokProtoConstraint* pProto, const char* name, Unk_HavokProtoCollection* pColl);

// Callees of havok-data.cpp in other TUs (not reconstructed).  Roles [I].
void        sub_0917680(int32_t a);   // havok-alloc-base.cpp (TU 937): empty
void        sub_0917690();            // havok-alloc-base.cpp (TU 937): empty
void        sub_0929bc0(Unk_HkRigidBody* pBody);   // TU 950: reads the body's shape (+0x20), sets +0x88
void        sub_08e30d0(Unk_HkShape* pShape);      // havok-base.cpp (TU 919)
extern uint8_t g_161f5d8[];                         // (also declared in level.cpp)
void        sub_06e73d0(void* pDb, void* p);        // TU 710 (also declared in level.cpp)
// Library (Havok), not reconstructed.
int32_t     sub_0ff9b70(const void* pData, int32_t a);   // packfile check: non-zero = invalid
void*       sub_0ffa010(void* pData, uint32_t size, int32_t a, int32_t b);   // load in place: root object
void        sub_0f68980(void* pEntity);
void        sub_0f3d790(Unk_HkShape* pShape, uint32_t key, uint32_t material);
const char* sub_0e27610(const void* pClass);   // class name

#endif // UNK_NDPHYS_H
