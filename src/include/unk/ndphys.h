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

// Per-body callback entries (TU 932), 0x30 stride [V 0x7b9cf8].
extern void* vt_014e7bd0[];  // [V 0x8f9b79] address point +0x10, eight slots
struct Unk_14e7bd0
{
    void**          m_vptr;
    RigidBodyHandle field_08;    // [V 0x8f9d6d] last other body
    float           field_18;    // [V 0x8f9e91] sum over contacts
    uint32_t        pad_1c;
    __m128          field_20;    // [V 0x8f9e7f] cached platform velocity [I]
};
static_assert(sizeof(Unk_14e7bd0) == 0x30, "per-body callback stride");
void sub_08f9b70(Unk_14e7bd0* entry);
void sub_08f9c30(void* entry, void* body);  // as called by nd-simple-object.cpp

// Array storage released by the contact callbacks [V 0x8f9d6a, 0x90a726].
struct Unk_HkArrayAllocator
{
    struct Slots
    {
        void* pad_00[5];
        void (*vf_28)(Unk_HkArrayAllocator*, void* data, int32_t bytes);
    };
    const Slots* m_vptr;
};
extern Unk_HkArrayAllocator g_1c06680;

struct Unk_HkMemoryRouter
{
    uint8_t              pad_00[0x50];
    void*                field_50; // self pointer under flag 2 [V 0x916516]
    Unk_HkHeapAllocator* m_pHeap;   // +0x58 [V]
    Unk_HkHeapAllocator* field_60;
    void*                field_68;
    uint8_t              pad_70[0x10]; // 0x80 stride at 0x9152e5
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
    // getClassType: the reflection class (hkClass) of the object; overridden by havokGraphicsShape /
    // havokGraphicsBody, which return it in rax [V 0xcd0a10, 0xcd0b20] (opus-fin-1).
    virtual const struct Unk_HkClass* vf_18();           // 0xe26a60 [V vtable]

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
    virtual Unk_HkBool vf_38(const void* input, const Unk_HkCdBody& a, const Unk_HkCdBody& b,
                             const Unk_HkShapeContainer& ca, const Unk_HkShapeContainer& cb,
                             uint32_t keyA, uint32_t keyB) = 0;   // [V 0xa6d610] input not read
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

// Base collision filter of the library, vt 0x1504220. Slots 5-7, 9 and 10 are pure.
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
    virtual Unk_HkBool vf_38(const void* input, const Unk_HkCdBody& a, const Unk_HkCdBody& b,
                             const Unk_HkShapeContainer& ca, const Unk_HkShapeContainer& cb,
                             uint32_t keyA, uint32_t keyB) = 0;
    virtual void vf_40();                   // 0xf38230 (returns its 8th argument) [V]
    virtual Unk_HkBool vf_48(const void* p1, const Unk_HkShape& shape,
                             const Unk_HkShapeContainer& container, uint32_t key) = 0;
    virtual Unk_HkBool vf_50(const void* p1, const Unk_HkCollidable& c) = 0;

    uint8_t  pad_30[8];
    uint32_t m_type;        // +0x38 [V 0xf3821c, 0xa6b7cc] 0 in the base, 4 in the cast filter [I: kind]
    uint8_t  pad_3c[0x0c];
};
static_assert(sizeof(Unk_HkCollisionFilter) == 0x48, "library collision filter base");

// Engine group filter, vt 0x14ed0d0, 0x248 bytes [V 0x8dbdac]. Constructor 0xa6cef0
// calls the base at 0xf381e0; slots 4 and 8 are inherited [V 0x14ed100 and 0x14ed120].
class Unk_HkGroupFilter : public Unk_HkCollisionFilter
{
public:
    Unk_HkGroupFilter();
    virtual ~Unk_HkGroupFilter();
    virtual Unk_HkBool vf_28(const Unk_HkCollidable& a, const Unk_HkCollidable& b);  // slot 5, sub_0a6d550
    virtual Unk_HkBool vf_30(const void* p1, const void* p2, const Unk_HkCdBody& b,
                             const Unk_HkShapeContainer& container, uint32_t key);   // 0xa6d780
    virtual Unk_HkBool vf_38(const void* input, const Unk_HkCdBody& a, const Unk_HkCdBody& b,
                             const Unk_HkShapeContainer& ca, const Unk_HkShapeContainer& cb,
                             uint32_t keyA, uint32_t keyB);             // 0xa6d610
    virtual Unk_HkBool vf_48(const void* p1, const Unk_HkShape& shape,
                             const Unk_HkShapeContainer& container, uint32_t key);   // 0xa6d960
    virtual Unk_HkBool vf_50(const void* p1, const Unk_HkCollidable& c);              // 0xa6da60
    virtual int32_t vf_58();                // slot 11 [I return type]

    uint32_t sub_0a6d260(uint32_t root, uint32_t child) const;
    uint32_t sub_0a6d2c0(uint32_t& out, const Unk_HkCdBody& body) const;
    uint32_t sub_0a6d2f0(uint32_t& out, const void* input, const Unk_HkCdBody& body,
                        const Unk_HkShapeContainer* container, uint32_t key) const;
    uint32_t sub_0a6d3d0(const void* input, const Unk_HkCdBody& body,
                        const Unk_HkShapeContainer* container, uint32_t key) const;
    Unk_HkBool sub_0a6d4f0(uint32_t a, uint32_t b) const;
    void sub_0a6db20(uint64_t a, uint64_t b);   // set pairs of layers in two masks
    void sub_0a6db60(uint32_t a, uint32_t b);   // set one pair
    void sub_0a6db90(uint32_t a, uint32_t b);   // clear one pair
    void sub_0a6dbc0(uint64_t a, uint64_t b);   // clear pairs of layers in two masks

    uint64_t field_48[64];   // one 64-bit mask per layer [V 0xa6db20]
};
static_assert(sizeof(Unk_HkGroupFilter) == 0x248, "group filter size");

uint32_t sub_0a6d100();   // [I] acquire group number (tail-called by 0x8e4270)
void sub_0a6d1a0(uint32_t group);   // [V 0x8e4280] release a nonzero group number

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
    virtual Unk_HkBool vf_38(const void* input, const Unk_HkCdBody& a, const Unk_HkCdBody& b,
                             const Unk_HkShapeContainer& ca, const Unk_HkShapeContainer& cb,
                             uint32_t keyA, uint32_t keyB);                                                       // 0xa6bc50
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
    // TU 955: flags and diagnostic timestamps [V 0x9341c0, 0x9342c0, 0x934c20..50].
    uint8_t            field_00, pad_01, field_02;
    uint8_t            pad_03[0x28 - 3];
    uint8_t            field_28;
    uint8_t            pad_29[0x38 - 0x29];
    bool               field_38;             // +0x038 [V 0x8e1c13] world space frozen [I]
    uint8_t            field_39, pad_3a[2];
    uint32_t           field_3c;
    uint8_t            pad_40[0x54 - 0x40];
    uint32_t           field_54, field_58;
    uint8_t            pad_5c[0x70 - 0x5c];
    float              field_70, field_74, field_78, field_7c, field_80;
    uint8_t            pad_84[2], field_86, field_87, field_88, pad_89, field_8a, field_8b;
    uint8_t            pad_8c[0xb8 - 0x8c];
    const char*        field_b8;             // +0x0b8 [V 0x8dbd95] label of the current init step
    uint8_t            pad_0c0[0x410 - 0xc0];
    Unk_HavokWorldSpace m_ws;                // +0x410 [V]
    struct Unk_JobHandle* m_worldCounter;  // +0x4a0 [I] writer depth or negative reader count
    uint8_t            pad_4a8[8];
    int64_t            field_4b0;           // +0x4b0 [V] active writer job, -1 if none
    uint8_t            pad_4b8[8];
    uint64_t           field_4c0;           // +0x4c0 [V] writer bit or number of readers
    uint8_t            pad_4c8[8];
    bool               m_finalShutdown;     // +0x4d0 [N] HavokClose
    uint8_t            field_4d1, pad_4d2[6];
    struct Unk_940Queue* field_4d8;           // +0x4d8 [V 0x8e3989, 0x923837] game job queue
    Unk_HkWorld*       m_pWorld;             // +0x4e0 [V][N]
    void*              field_4e8;
    struct Unk_919Border* field_4f0;        // [N] HavokBroadPhaseBorder
    Unk_HkGroupFilter* field_4f8;            // +0x4f8 [V 0x8dbe2a] game collision filter
    Unk_HkConstraintFilter* field_500;       // +0x500 [V 0x8dc095]
    uint8_t            pad_508[0x570 - 0x508];
    __m128             field_570;           // TU 919 distance reference position [I]
    uint8_t            pad_580[0x59c - 0x580];
    float              field_59c;            // reciprocal timestep [V 0x934253]
    float              field_5a0;            // +0x5a0 [V 0x925a75] step time [I]; 0: keyframe control off (o55-gphys-3)
    uint8_t            pad_5a4[0x5b0 - 0x5a4];
    uint32_t           field_5b0;
    uint8_t            pad_5b4[0x5c0 - 0x5b4];
    __m128             field_5c0;            // gravity [I 0x93442e]
    uint32_t           field_5d0;
    uint8_t            pad_5d4;
    bool               field_5d5;            // +0x5d5 [V 0x934127] returned as a bool (byte load, no extend)
    uint8_t            pad_5d6[0x5f5 - 0x5d6], field_5f5;
    uint8_t            pad_5f6[0x601 - 0x5f6];
    bool               field_601;            // +0x601 [V 0x8ea6a2] compare with the world space body (o55-gphys-3)
    // Appended by o55-gphys-7 (havok-data.cpp, TU 931):
    uint8_t            pad_602[0x611 - 0x602], field_611, pad_612[10];
    uint32_t           field_61c, pad_620[2], field_628, pad_62c;
    uint32_t           field_630[11], pad_65c, field_660[11], pad_68c;
    uint8_t            field_690, field_691, field_692, pad_693[5];
    struct Unk_HavokBackgroundData* m_backgrounds[64];   // +0x698 [V 0x8f6f59] Havok::MAX_BACKGROUNDS [N]
    uint32_t           m_numBackgrounds;     // +0x898 [N 'g_havok.m_numBackgrounds < Havok::MAX_BACKGROUNDS']
    Unk_HkRigidBody*   field_8a0[64];        // +0x8a0 [V 0x935298] foreground water
    uint32_t           m_numFgWater;         // +0xaa0 [N 0x935260]
    uint32_t           field_aa4, field_aa8; // debug surface selector [TU 966]
    float              field_aac;          // debug draw distance [TU 966]
    uint8_t            pad_ab0[0xac8 - 0xab0];
    uint32_t           field_ac8, field_acc; // frames / nonzero-delta frames [I 0x9341e6]
    uint32_t           field_ad0;          // [V] 0x8e2ece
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
    uint32_t            field_38;
    uint32_t            rejected; // +0x3c, set to 1 by 0x927420
    uint8_t             pad_40[0x20];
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
struct Unk_921Contacts
{
    uint8_t* end;
    uint64_t field_08;
    uint8_t records[256 * 0x30];
    uint8_t tail[0x80];
};
struct Unk_HkCollisionAddedEvent
{
    const Unk_HkCollidable* m_pCollidableA;   // +0x00
    const Unk_HkCollidable* m_pCollidableB;   // +0x08
    uint64_t field_10;
    Unk_921Contacts* contacts;
    uint64_t entries[256];
    uint64_t field_820;
};
static_assert(offsetof(Unk_HkCollisionAddedEvent, field_820) == 0x820, "event trailer");
static_assert(offsetof(Unk_921Contacts, tail) == 0x3010, "contact trailer");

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

    void AddProcess(const Unk_HkCollisionAddedEvent* event); // 0x8e83b0
    void AddAdd(const Unk_HkContactPointEvent* pEvent, bool alt);   // 0x8e81a0 [N]
    void AddRemove(const Unk_HkPairRemovedEvent* pEvent);           // 0x8e8610 [N]
};

// ---- world space (havok-world-space.cpp, TU 918) -------------------------------------------------
void sub_08e22c0(__m128* pPos);   // point from physics world space to game space, in place

// ---- cast jobs (collision-cast.cpp TU 948, havok-collision-cast.cpp TU 958) ----------------------
// Unk_CastJob and its constructor / destructor / wait are declared in unk/game-object.h.
struct Unk_CastJob;
void sub_0935c70(Unk_CastJob* job, int32_t count, int32_t a2, int32_t a3, int32_t a4, void* pMemory, int32_t a6);  // buffer in r9 [V 0x9248fb]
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

// library: body still simulated [I].  A byte, not bool: 0x90b2e0 negates it with test al, al; sete al.
uint8_t sub_0f69160(Unk_HkRigidBody* pBody);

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
    uint8_t  pad_10[2];
    uint8_t  field_12;            // +0x12 [V 0x9bb0d0] count of the 32-byte records at field_34 (o55-ndanim-18)
    uint8_t  pad_13[3];
    uint16_t field_16;            // +0x16 [V 0x977a24, 0x9bb102]
    uint16_t field_18;            // +0x18 [V 0x977a17]
    uint8_t  pad_1a[0xe];
    uint32_t m_defaultJointsOfs;  // +0x28 [V 0x9bb0b0] Unk_JointParams[m_numJoints] [I]
    uint8_t  pad_2c[4];
    uint32_t field_30;            // +0x30 [V 0x9bb0c0] offset, 0 = none (o55-ndanim-18)
    uint32_t field_34;            // +0x34 [V 0x9bb0da] offset of field_12 records of 0x20 bytes (o55-ndanim-18)
    uint32_t field_38;            // +0x38 [V 0x9bb109] offset, valid when field_16 != 0; 8-byte records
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
void sub_0936160(Unk_CastJob* job, uint64_t layers, uint64_t a2, const void* pIgnore);   // collision filter [I]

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
    bool sub_097b720();
    void ApplyImpulse(int32_t bone, Unk_HkRigidBody* body, bool inverse);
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

// Hit object of a probe (sret, 0x28 bytes): last qword cleared by 0x936be2/0x937b64. [V 0x924335..0x92434e]
// (nd-phys-script-funcs.cpp: Unk_CastHitObject, same layout.)
struct Unk_ProbeHitObject
{
    void*           m_rec;     // +0x00 process handle record
    uint32_t        m_pid;     // +0x08
    uint32_t        pad_0c;
    RigidBodyHandle m_hBody;   // +0x10 legacy storage. 0x92901e/22 write two pointers here.
    uint64_t        field_20;  // +0x20 UNRESOLVED
};
static_assert(sizeof(Unk_ProbeHitObject) == 0x28, "probe result");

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
    uint32_t                    field_00_b17 : 2;
    uint32_t                    field_00_b19 : 1;   // +0x02 bit 3 [V 0x7bff6a]
    uint32_t                    field_00_b20 : 4;
    uint8_t                     field_03;           // outside the bit field: the image stores 3 bytes [V 0x7bff6d]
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
// 16-byte aligned: allocated with operator new(0x320) at 0x8fa458 (fields end at +0x314).
struct alignas(16) Unk_CompositeBodyPenetration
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
void     sub_090bda0(RigidBody* pBody, Unk_Vec4 impulse, Unk_Vec4 torque);  // rigid-body.cpp: linear and angular impulses
// Ray job (TU 948), prototypes as in nd-phys-script-funcs.cpp; roles [I].
void             sub_0936310(Unk_CastJob* job, int32_t i, uint64_t mask, uint64_t layers, const void* pIgnore);  // probe filter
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
extern const uint16_t g_113f750[]; // packed speed limits used by TU 925
void sub_08e9b70(const __m128* pos, const __m128* rot, Unk_HkRigidBody*, float time, float invDt);
void sub_08e9de0(const __m128* pPos, const __m128* pRot, Unk_HkRigidBody* pEntity,
                 Unk_HkRigidBody* pItem, float a, float b);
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
extern const char* const g_14e7890[]; // [V 0x8eb2cf] surface flag names, indexed by bit 8..47
void sub_08eb340();                  // [V 0x8eb340] initialise the surface name id map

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
    float                  field_2c;     // +0x2c [V] 0
    float                  field_30;     // +0x30 [V] 0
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
    __m128                 field_80; // previous linear velocity [I 0x932593]
    __m128                 field_90;     // +0x90 [V] 0
    float                  field_a0;     // +0xa0 [V] 0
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
    uint8_t pad_880[0xac0-0x880];   // storage stride in composite-body.cpp [V]
};
static_assert(sizeof(Unk_ClothBody)==0xac0,"cloth body stride");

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
bool sub_0c129d0(void* pSys, uint32_t count, const Unk_Float3* pPositions, int32_t* pHandle, uint32_t mask);   // start a query (returns bool [V 0xc12b6a]; count compared signed [V 0xc12a6d], o55-ndanim-15)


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

extern float g_152092c; // ray/sphere radius threshold, initially 0.005f [V 0x92484b]
// simple-probe.cpp (TU 941) [N _SimpleProbe]: ray (radius below a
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

// Single cast result [V 0x929ed0 / 0x92a3a0]. Also embedded at +0x30 in a batch
// probe. Unlike Unk_ProbeResult, the fraction comes first and the point precedes the normal.
struct Unk_951Hit {
    float fraction;
    uint8_t pad_04[0xc];
    Unk_Vec4 point;
    Unk_Vec4 normal;
    uint64_t surface;
    RigidBodyHandle body;
    void* record;
    uint32_t pid;
    uint8_t pad_54[0xc];
};
static_assert(sizeof(Unk_951Hit) == 0x60 && offsetof(Unk_951Hit, pid) == 0x50, "cast hit");
// Waits for / releases a job. Caller 0x6e51f9 uses the returned fraction even
// with a NULL output. The destructor caller 0x535670 ignores it.
float sub_092a3a0(Unk_CastJob* job, Unk_951Hit* out);
float sub_0929ed0(Unk_CastJob* job, Unk_951Hit* out);
void sub_09363c0(Unk_CastJob* job, const Unk_ProbeFilter28* filter);
Unk_Vec4 sub_09376f0(Unk_CastJob* job, int32_t i);
__m128 sub_0937710(Unk_CastJob* job, int32_t i); // radius splat [V 0x937721]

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
    virtual void vf_20(Unk_14e87b8* other);                 // 0x93ff70 TakeOver [N]
    virtual Unk_14e87b8* vf_28();                           // 0x2b95a0 returns this [V]
    virtual Unk_14e87b8* vf_30();                           // 0x2b95b0 returns this [V]
    virtual void PostAnimBlending();                        // 0x941720
    virtual void vf_40();                                   // 0x941b90 signature UNRESOLVED
    virtual void vf_48();                                   // 0x942d30 (rdi only [V abi])
    virtual void vf_50();                                   // 0x944250 signature UNRESOLVED
    virtual void vf_58(Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_ContactCallbackInfo&); // 0x944430
    virtual void vf_60(Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_ContactCallbackInfo&); // 0x944790
    virtual void vf_68();                                   // 0x8d8620 signature UNRESOLVED
    virtual void vf_70(Unk_HkRigidBody* pHkBody, const Unk_Vec4& posWs);   // 0x8db570 (empty) [I args]
    virtual void vf_78();                                   // 0x9460f0 signature UNRESOLVED
    virtual void vf_80();                                   // 0x9460e0 signature UNRESOLVED
    virtual void vf_88(int64_t delta, uintptr_t lo, uintptr_t hi);       // 0x9456b0 relocate [I]
    virtual void vf_90(void* context);                      // 0x942650 context forwarded [I]
    virtual void vf_98();                                   // 0x942830 signature UNRESOLVED
    virtual void vf_a0();                                   // 0x8d8680 signature UNRESOLVED
    virtual bool vf_a8();                                   // 0x945850 returns g_15208f4 [V]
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
void*    sub_08d4bb0(void* pBody, int32_t i);  // 0x8d4bb0 [V] body i of field_50 (+0x10 table) or NULL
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
void sub_09373f0(Unk_CastJob* job, int32_t i, uint64_t mask, uint64_t layers, const Unk_ProcessHandle* pIgnore);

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
    uint8_t    field_04, pad_05[7];
    uint32_t   field_0c;
    void*      m_pHavokShapeData;
    Unk_HkReferencedObject* field_18;
    Level*     m_pLevel;    // +0x20 [V 0x8f6f61]
    RigidBody* m_pBody;     // +0x28 [V 0x8f6f83, 0x8f7318] background body (InitFixed) [I]
    Unk_HkRigidBody* m_waterBody; // +0x30 [I 0x9308bf]
    Unk_HkShape* field_38; // cached shape [V 0x8f7001]
    uint8_t    pad_40[8];
    uint32_t   field_48;    // +0x48 number of water ids [I 0x93416b]
    int32_t*   field_50;    // +0x50 [V 0x934162]
    uint8_t    pad_58[8];
    const uint64_t* m_pPatPalette; // +0x60 [N 0x8f74b0]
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
void HavokLoginLevelInternal(Level* pLevel, Unk_HavokBackgroundData* pData);   // 0x8f6fa0 [N]
void sub_08f7580(Level* pLevel, Unk_HavokBackgroundData* pData);   // logout of a level background [I]
void sub_08f7600(Level* pLevel, Unk_HavokBackgroundData* pData);
bool sub_08f7820(Unk_HavokProtoCollection* pColl, uint32_t skelId, const char* name);
bool HavokLoginProtoBody(Unk_HavokProtoBody* pProto, const char* name);                    // 0x8f7970 [N]
bool HavokLoginProtoBreakableBody(Unk_HavokProtoBreakable* pProto, const char* name);      // 0x8f7b00 [N] not reconstructed
void sub_08f7d70(Unk_HavokProtoBreakable* pProto, const char* name, Unk_AnimSkelInfo* pSkel);
bool HavokLoginProtoConstraint(Unk_HavokProtoConstraint* pProto, const char* name,
                               Unk_HavokProtoCollection* pColl);                            // 0x8f7ef0 [N]
void sub_08f8030(Unk_HavokProtoCollection* pColl);
void HavokLogoutProtoBody(Unk_HavokProtoBody* pProto);                                      // 0x8f80b0 [N]
void sub_08f8180(Unk_HavokProtoBreakable* pProto);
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
// havok-data.cpp.  Five register arguments and the by-value block [V abi].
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

// Appended by o55-plank-1: rigid-body.cpp (TU 935), called with the object's +0x3e0 body and 2
// before sub_0909670(body, 3) [V 0x2ce909].  Returns an 8-bit value (unused there) [V abi]; role
// UNRESOLVED.
bool sub_0908d70(RigidBody* pBody, uint32_t value);

// ---- Appended by o55-weap-1 for weapon/empty-magazine.cpp (TU 659) ----
// rigid-body.cpp (TU 935).  [V abi]; roles [I] from the call order in 0x674b00.
void sub_0909890(RigidBody* pBody, RigidBody* pPlatform);       // 0x909890 attach to a platform body
void sub_09094f0(RigidBody* pBody, bool b);                     // no return used in any of 5 callers
void sub_090b4b0(RigidBody* pBody, const Locator* pLocWs);      // 0x90b4b0 place the body
void sub_0909570(RigidBody* pBody, float a, float b);           // 0x909570
// havok-world-space.cpp (TU 918; prototype of the definition).
RigidBody* sub_08e1c40();                                       // 0x8e1c40 body the world space is attached to

// ragdoll.cpp (TU 962): 0x290-byte object, vtable 0x14e87b8; constructor 0x93f780 calls the base
// constructor sub_08d2080, clears +0x250..+0x263.  Created by the TU 953 factory (tu_0953.cpp).
// [V 0x930586, 0x93f780] (o55-weap-1)
using Unk_Ragdoll_14e87b8 = Unk_14e87b8;
static_assert(sizeof(Unk_Ragdoll_14e87b8) == 0x290, "ragdoll factory allocation");

// rope/rope2.cpp (TU 967): per-rope update called for every active rope by tu_0968.cpp (empty
// in this build: 1 byte).  (o55-weap-1)
struct Unk_Rope2;
void sub_094e870(Unk_Rope2* pRope);   // 0x94e870

// ---- render-100: callees of the water manager accessors (src/unsorted/tu_1422.cpp) ----
// TU 955 0x934130: for maxCount > 0 return up to maxCount of g_havok's backgrounds (m_backgrounds) that have
// a body and list waterUnit in the id array at +0x50 (count +0x48); returns their number.
uint32_t sub_0934130(int32_t waterUnit, Unk_HavokBackgroundData** ppOut, uint32_t maxCount);
// rigid-body.cpp 0x90b4b0 (TU 935, not reconstructed): move a body to a locator [I]; same prototype as
// the local declaration in nd-phys-script-funcs.cpp.
void     sub_090b4b0(RigidBody* pBody, const Locator* pLoc);
// ---- end render-100 ----

// ---- ndlib/ndphys, TU 1198 (phys1): game and library interfaces ----
void sub_09039c0(uint32_t index, uint8_t before, uint8_t after); // [V 0xa6c5b5] move a handle bit
void sub_0931970(Unk_PhysFx* fx);                               // [I 0xa6c770, 0x931987]
extern uint8_t g_1524c08[];                                     // [V 0xa6c757] +9 disables the call
void* sub_0f6b370(Unk_HkRigidBody* body);                        // [I] alternate motion
float sub_0f6d530(const void* motion);                           // [I] mass
void sub_0e1e900(__m128* matrix, const __m128* rotation);        // [V 0xa6c97c] three columns
// Vector form of the same address declared on Unk_HkQTransform above. Only a single
// vector is loaded from each input, and only 16 bytes are written [V 0xe24c70].
void sub_0e24c70(__m128* out, const __m128* quat, const __m128* vector);

// TU 971, rope queries. Library interfaces only, inferred from 0x953591/0x9535a4.
struct Unk_971Capsule;
struct Unk_971Ray {
    __m128 from, to;
    uint32_t filter;
    uint32_t pad_24;
    uint64_t field_28, field_30;
};
struct Unk_971Hit {
    __m128 normal;
    float fraction;
    int32_t field_14;
    uint8_t pad_18[8];
    int32_t keys[8];
    int32_t level;
};
static_assert(__builtin_offsetof(Unk_971Hit, level) == 0x40, "hit level");
void sub_0f3edd0(Unk_971Capsule*, const __m128* a, const __m128* b, float radius);
bool sub_0f3ef60(const Unk_971Capsule*, const Unk_971Ray*, Unk_971Hit*);

// TU 940: game-side queue adapter. HavokInitMainThread constructs the base and
// installs vt_014e82f8+0x10 [V 0x8e3973..0x8e3989]. Library routines are external.
struct Unk_940Job;
struct Unk_940QueueData;
struct Unk_HkJobQueue : Unk_HkReferencedObject {
    ~Unk_HkJobQueue() override; // 0xe33170 D2, library vptr at 0xe3318c
    virtual int32_t vf_20(Unk_940Job*, Unk_940Job*, int32_t mode);  // 0xe34350
    virtual int32_t vf_28(uint32_t, uint32_t, Unk_940Job*, int32_t mode); // 0xe345e0
    uint8_t pad_10[0x420 - 0x10];
};
struct Unk_940Queue : Unk_HkJobQueue {
    ~Unk_940Queue() override;
    int32_t vf_20(Unk_940Job* previous, Unk_940Job* next, int32_t mode) override;
    int32_t vf_28(uint32_t a, uint32_t b, Unk_940Job* next, int32_t mode) override;
};
static_assert(sizeof(Unk_940Queue) == 0x420, "queue allocation at 0x8e3952");
static_assert(offsetof(Unk_Havok, field_4d8) == 0x4d8, "queue pointer");
extern Unk_JobHandle* g_16d8ab8;
extern struct Unk_JobNameRecord g_16d8ac0;
void sub_0923c30(Unk_940Queue* queue); // 0x93485c
Unk_940QueueData* sub_0e335b0(Unk_940Queue*, Unk_940QueueData* scratch);
void sub_0e33600(Unk_940Queue*, Unk_940QueueData*);
int32_t sub_0e33750(Unk_940Queue*, Unk_940Job*, int32_t mode);

// TU 918, world space update. Transform output and two inputs [V 0x8e1f37].
void sub_0e22060(Unk_HkQTransform* out, const Unk_HkQTransform* a, const Unk_HkQTransform* b);
void sub_0903b80(); // [V 0x8e22a3] follow-up on every update

// TU 950, called by the ray result accessors in TU 958.
struct Unk_958RayHit {
    __m128 normal;
    float fraction;
    uint8_t pad_14[0x0c];
    uint32_t keys[8];  // +0x20, one per level (eight 0x200-byte buffers at 0x928d6b)
    uint8_t pad_40[8];
    const Unk_HkCollidable* collidable;
};
static_assert(sizeof(Unk_958RayHit) == 0x50, "ray hit stride");
bool sub_0929cc0(const Unk_HkCollidable*);
bool sub_0928d60(const Unk_958RayHit*, uint64_t* surface);
bool sub_0928e40(const Unk_958RayHit*, uint32_t* value);
bool sub_0929330(const Unk_958RayHit*, Unk_Vec4* triangle);
void sub_0928fc0(const Unk_HkCollidable*, Unk_ProbeHitObject*);

// TU 950 / 958. Sphere results use a single key. Stride and offsets from 0x937870.
struct Unk_950SphereHit {
    __m128 point;
    __m128 normal;    // w = fraction [V 0x9378f0]
    uint8_t pad_20[0x10];
    const Unk_HkCollidable* collidable;
    uint32_t key;
    uint8_t pad_3c[0x14];
};
static_assert(sizeof(Unk_950SphereHit) == 0x50, "sphere hit stride");
bool sub_0928e30(const Unk_HkShape*, uint32_t key, uint64_t* surface);
bool sub_09290a0(const Unk_950SphereHit*, Unk_Vec4* triangle);

// TU 950, closest-point queries and impulse dispatch. Library interfaces only.
extern const void* const vt_1504530[];
void sub_0f45f30(void* sphere, float radius);
// Temporary collidable, same constructor and setter as TU 965.
struct Unk_0f15140 { Unk_0f15140(); uint8_t m_data[0x38]; };   // constructor 0xf15140

struct Unk_Rec_948ac0
{
    Unk_Rec_948ac0(void* a, void* b)
        : m_a(a), m_index(-1), m_b(b), field_18(NULL), field_20(0), field_24(0), field_28(0),
          field_29(0x7f), field_2a(0xff), field_2c(0)
    {
        field_68 = -1.0f;
        field_29 = 0xdc;
        field_21 = 8;
        field_22 = 0;
    }

    void*       m_a;        // +0x00
    int32_t     m_index;    // +0x08
    uint32_t    pad_0c;
    void*       m_b;        // +0x10
    void*       field_18;   // +0x18
    uint8_t     field_20;   // +0x20
    uint8_t     field_21;   // +0x21
    uint16_t    field_22;   // +0x22
    uint32_t    field_24;   // +0x24
    uint8_t     field_28;   // +0x28
    uint8_t     field_29;   // +0x29
    uint8_t     field_2a;   // +0x2a
    uint8_t     pad_2b;
    uint32_t    field_2c;   // +0x2c
    Unk_0f15140 m_30;       // +0x30
    float       field_68;   // +0x68
    uint32_t    pad_6c;
};

static_assert(sizeof(Unk_Rec_948ac0) == 0x70, "temporary collidable");
void sub_0948b50(Unk_Rec_948ac0* p, void* b);
void sub_090c2c0(RigidBody*, const Unk_Vec4* point, const Unk_Vec4* impulse);
void sub_08d5100(Unk_ContactListener*, Unk_HkRigidBody*, const Unk_Vec4* point, const Unk_Vec4* impulse);

// TU 955: havok.cpp game integration, fields used by 0x9342c0 and 0x934ab0.
static_assert(offsetof(Unk_Havok, field_660) == 0x660, "frame options");
static_assert(offsetof(Unk_Havok, m_numFgWater) == 0xaa0, "foreground water");
static_assert(offsetof(Unk_Havok, field_ac8) == 0xac8, "frame counter");
static_assert(offsetof(Unk_HavokBackgroundData, field_50) == 0x50, "water ids");
struct Unk_955Owner {
    uint8_t pad_00[0x2c];
    uint32_t count;
    uint8_t pad_30[0x48];
    Unk_ContactListener** bodies;
};
struct Unk_955Log {
    const void* object;
    const char* message;
    uint32_t stack[30];
};
extern Unk_955Log* g_16d8fb8;
extern uint32_t g_16d8fc0, g_16d8fc4;
extern uint8_t g_16d8fc8, g_15209c4, g_1525c90[];
extern uint64_t g_16d8fd0, g_16cdf28[];
void sub_08e4180();
void sub_08e2a00(Unk_Havok*);
void sub_08e8740(Unk_ContactCallbackQueue*);
void sub_08eb020();
void sub_08f6cc0(Unk_HkRigidBody*, const char*);
void sub_0903a60(int32_t*, bool);
void sub_0903ab0(int32_t*);
RigidBody* sub_0903b10(const int32_t*);
void sub_09131d0(float);
void sub_0915e20();
void sub_0917640();
void sub_0917660();
void sub_0918c10();
uint32_t sub_0921c70();
Unk_955Owner* GetJointedBodyOwner(uint32_t, bool);
void* sub_08d4be0(void*, int32_t);
void sub_0922d60();
void sub_0922ec0();
void sub_0927050(void*); // +0x20 passed at 0x9352f4 as in havok-alloc.cpp
void sub_0928960();
void sub_0935720();
void sub_0935730();
void sub_093b920();
bool sub_0948a80();
bool sub_0948a90();
void sub_094f480();
void sub_096b7d0();
void sub_0e24cf0(__m128*, const __m128*, const __m128*); // single vector [V 0xe24d5b]
void sub_0f767c0(Unk_HkWorld*, const __m128*);
int32_t sub_0f774b0(Unk_HkWorld*, Unk_940Queue*, float);
int32_t sub_0f77510(Unk_HkWorld*, void*, void*);
void sub_0f94c90(Unk_HkWorld*);

// Physics debug drawing (TU 966). Heap scope saves/restores router +0x58.
void sub_0916430(Unk_HkHeapAllocator** saved, Unk_HkHeapAllocator* heap,
                 const char* file, int32_t line, const char* func);
void sub_0916470(Unk_HkHeapAllocator** saved);
struct Unk_966Geometry;
void sub_0fa54a0(const Unk_HkShape*, Unk_966Geometry*, uint32_t, uint32_t);  // 0x948eb3
void sub_0e22970(__m128* quat, const Unk_HkTransform* transform);
void sub_08e2420(__m128* pos, __m128* rot);   // world space to game space
extern uint8_t g_16ce948[];  // [V] byte 1 at 0x94a019
extern int32_t g_16e278c;    // [V] last warning frame (0x9498d1)

// TU 958 cast dispatch and debug controls.
void sub_097d920(Unk_CastJob*);
void sub_097af40(Unk_CastJob*);
extern uint32_t g_16d8b98;
extern uint8_t g_16d8ba4;
extern const uint8_t g_14e8410[];
// TU 937: allocator setup used by havok-base.cpp.
void sub_0914bd0(void* mem);
void sub_0914d30(void* mem);
void sub_0915330();
void sub_0915d20();
void HavokAllocClose(bool);
bool sub_08e2a40(Unk_Havok*);
void sub_0918a80();
extern __thread uint32_t tls_m008;   // offset slot 0x1513290
extern __thread void* tls_m010;      // offset slot 0x1513298
extern const char* const g_14e80a0[8];
extern void* g_1c06a18;
extern void* vt_14e7ee0[], *vt_14e7f50[], *vt_14e7fc0[], *vt_14e8030[], *vt_14e80e0[], *vt_14f9610[];
// Memory-system interface calls in TU 937. Middleware internals are external.
void sub_0e25f50(Unk_HkMemoryRouter*);
void sub_0e26270(void*);
void sub_0e2bb00(Unk_HkMemoryRouter*, void(*)(const char*, void*), void*);
void sub_0e2bc10(Unk_HkMemoryRouter*);
void sub_0e2bc30();
void sub_0e2bc80();
void sub_0e26100(void*);
void sub_0e258a0(void*, void*, uint32_t);
void sub_0e262e0(void*, void*, Unk_HkHeapAllocator*, Unk_HkHeapAllocator*, void*);
void sub_0e26320(void*, const void*);
void sub_0e260f0(void*, uint32_t);
void sub_0e24f30(void*, void*, void*, void*);
void sub_0e24fc0(void*);
void sub_0e24d90(void*);
void sub_0e25830(void*);
void sub_0e26140(void*);

// TU 959, physics attachment hook
extern float g_15209f8;       // normal threshold at 0x93850f
extern uint8_t g_16d902f;     // skip state update
extern uint8_t g_16d9030;     // debug text
extern const char* const g_14e8790[5];
void* sub_0907690(RigidBody* body);  // reads +0xe0, level [I]
class NdGameObject;
uint32_t sub_07e53d0(NdGameObject*);
struct Unk_Aabb { Unk_Vec4 min, max; };
void sub_0c6d7c0(const Unk_Aabb&, Unk_Vec4* start, Unk_Vec4* end);
const char* sub_08dbac0(uint32_t layer, bool shortName);
struct Unk_958Client;
// TU 919, havok-base.cpp. Game setup and dispatch. Library interfaces only.
void sub_08e1c60();
void sub_08eb010();
void sub_090ef30();
void sub_090ef90();
void sub_0912c90();
void sub_0912f20();
void sub_0926f50();
void sub_0926f60();
void sub_0935740();
void sub_093b910();
void sub_096b7a0();
void sub_08e8150(Unk_ContactCallbackQueue*);
void sub_08e8180(Unk_ContactCallbackQueue*, uint8_t*, uint32_t);
void havokInitCollisionFilters();
void sub_090acd0(RigidBody*);
void sub_08d86a0(Unk_ContactListener*);
bool sub_0948aa0();
bool sub_0948ab0();
uint32_t sub_0934ab0();
bool HavokLoginRagdoll(void*, const char*);
void sub_08f99c0(void*, const char*);
void sub_0bcbb60(__m128*, const __m128*);
void sub_0bca900(uint32_t, __m128*, const __m128*, int32_t, const uint32_t*, float);
struct Unk_JobSystem;
Unk_JobSystem* sub_0c6b4a0();
extern float g_15208c4, g_15208c8, g_15208cc;
extern uint8_t g_1520930[], g_15f7683[], g_16e18f0[];
extern void* g_1c06a18;
extern const uint8_t vt_014e76b0[], vt_014e77a0[], vt_014e77e8[], vt_014e7800[], vt_014e82f8[], vt_014e8338[];
struct Unk_919WorldInfo;
struct Unk_919QueueInfo;
void sub_0e1bfd0(Unk_HkArrayAllocator*, void*, uint32_t, uint32_t);
void sub_0e24d90(void*);
void sub_0e32920(Unk_919QueueInfo*);
void sub_0e329d0(Unk_940Queue*, Unk_919QueueInfo*);
void sub_0e33080(Unk_940Queue*, uint32_t, uint32_t);
void sub_0f721c0(Unk_HkWorld*);
void sub_0f76eb0(Unk_HkWorld*, void*);
void sub_0f779e0(Unk_HkWorld*, Unk_919WorldInfo*, uint32_t);
void sub_0f79760(Unk_HkWorld*, Unk_919Border*);
void sub_0f7b020(Unk_919WorldInfo*);
void sub_0f7b830(Unk_940Queue*);
void sub_0f7bb50(Unk_919Border*, Unk_HkWorld*, uint32_t, uint32_t);
void sub_0f7c0b0(Unk_919Border*);
void sub_0f7c440(Unk_919Border*, Unk_HkRigidBody*);
void sub_0f35d60(void*, int32_t);
void sub_0f29bd0(void*, int32_t, int32_t);
void sub_0f39750(void*);
void sub_0f15f60(void*);
void sub_0f21490(void*);
void sub_0f1a6b0(void*);
void sub_0f196c0(void*);
void sub_0f233a0(void*);
void sub_0f21e50(void*);
void sub_0f1fb70(void*);
void sub_0f1eb60(void*);
void sub_0f1cf40(void*);
void sub_0f29c90(void*);
void sub_0f1e5f0(void*);
void sub_0f1c900(void*);
// Probe storage shared by TUs 958, 1003 and 1006.
struct Unk_958Ray {
    __m128 from, to;
    uint8_t field_20;
    uint8_t pad_21[0x0f];
    Unk_958RayHit* hits;
    uint32_t capacity;
    uint32_t count;
    uint8_t pad_40[0x10];
};
static_assert(sizeof(Unk_958Ray) == 0x50, "probe stride");

struct Unk_958Sphere {
    __m128 from, to;
    uint32_t field_20, field_24;
    uint8_t pad_28[8];
    uint32_t filterInfo;
    uint32_t pad_34;
    Unk_950SphereHit* hits;
    uint32_t capacity;
    uint32_t count;
    uint8_t pad_48[8];
};
static_assert(sizeof(Unk_958Sphere) == 0x50, "sphere stride");

// TU 936, game-side breakable body integration.
void sub_0912880(Unk_HkBreakableBody* body, bool enable);
const void* sub_0e3afc0(const void*, uint32_t);
uint64_t sub_0e3aa90(const void*, uint32_t, uint64_t);
void* sub_0e25270(Unk_HkMemoryRouter*, int32_t);
void sub_0e25650(Unk_HkMemoryRouter*, void*, int32_t);
void sub_0f670b0(void*, Unk_HkRigidBody*);
void sub_0f67100(void*, Unk_HkRigidBody*);
int32_t sub_0f69b10(Unk_HkRigidBody*);
void sub_0f69ba0(Unk_HkRigidBody*, void*);
// [V 0x97af40, 0x97d920] Job scratch starts with this record followed by batched ranges.
struct Unk_CastBatch;
struct Unk_CastTask {
    Unk_CastBatch* batch;
    uint32_t first;
    uint32_t pad_0c;
};
struct Unk_CastBatch {
    uint32_t flags, count;
    void* probes;
    void* hits;
    const Unk_CastFilterParams* filters;
    Unk_CastTask* tasks;
    Unk_JobHandle* counter;
};
static_assert(sizeof(Unk_CastBatch) == 0x30 && sizeof(Unk_CastTask) == 16, "job scratch");
uint32_t sub_0936f70(uint32_t count);
uint32_t sub_0935c30(uint32_t count);
bool sub_0928c60(const Unk_HkShape*, uint64_t*);

// [V 0x97a370, 0x97ce50] XZ tree nodes and linked lists of table indices [I].
struct Unk_CastEntry {
    __m128 center, rotation;
    uint8_t pad_20[32];
    Unk_HkShape* shape;
    Unk_HkRigidBody* body;
    uint32_t pad_50, filter;
    uint8_t pad_58[8];
};
static_assert(sizeof(Unk_CastEntry) == 0x60, "cast table stride");
struct Unk_CastBlock {
    Unk_CastBlock* next;
    uint64_t indices[15];
    uint8_t count;
};
struct Unk_CastNode {
    float x, z, width;
    float xmin, zmin, xmax, zmax;
    bool leaf;
    uint8_t pad_1d[3];
    Unk_CastBlock* head;
    Unk_CastBlock* tail;
    Unk_CastNode* children[4];
    uint32_t count;
};
extern uint8_t g_16cdb20[];  // [V] table pointer storage, also nd-simple-object.cpp
extern uint64_t g_16cdb28[];
extern Unk_CastNode g_16cca80;
void sub_090ff80(const Unk_CastNode*, bool (*)(const Unk_CastNode*, void*), void*);

// [V 0x979b10..0x979bce, 0x97b0e0] Sphere hit collector and external callback.
struct Unk_1003Collector {
    const void* const* vptr;
    float fraction;
    uint32_t pad_0c;
    Unk_950SphereHit* hits;
    uint32_t capacity, count;
    __m128 from, to;
    uint32_t field_40;
    float radius;
    bool field_48, field_49, field_4a;
    uint8_t pad_4b[5];
    const Unk_HkCollidable* collidable;
};
void sub_097c1e0(const void*, Unk_1003Collector*);



// TU 935 rigid-body.cpp. Game handle table and probe arrays [V 0x9033a0, 0x9034d0].
extern RigidBody* g_1759500[0x2000];
extern uint64_t g_16ccb00[3][128], g_16cd700[128], g_16cdb28[128];
extern Unk_SpinLock g_16cdb00;
void sub_0a6c590(RigidBody*, uint32_t);
uint32_t sub_0907d80(const RigidBody*);
void sub_0907de0(const RigidBody*, int32_t*);
void sub_0907e60(RigidBody*, float);
bool sub_0907ea0(const RigidBody*);
void sub_0907ec0(RigidBody*, bool);
void sub_0909710(RigidBody*, bool);
bool sub_0909730(const RigidBody*);
void sub_090ad80(RigidBody*);
void sub_090bd60(RigidBody*, bool);
bool sub_0947730(const Unk_RigidBodyData*);
void sub_0947be0(Unk_RigidBodyData*, const Unk_Vec4*, const Unk_Vec4*, bool, bool, float);
void sub_0e3b530(void*, void*);
void sub_0e607e0(void*);
void sub_0e65d60(void*, void*, void*);
void sub_0e65e10(void*);
int32_t sub_0e65fc0(void*, void*, void*, void*);
int32_t sub_0e65fe0(void*, void*, void*);
int32_t sub_0e66160(void*, void*);
extern const uint8_t vt_014e7e28[];
// TU 947 contact callbacks decide which pairs must be replayed after the step.
void sub_090a100(RigidBody*, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_ContactCallbackInfo&, bool*);
void sub_090a1b0(RigidBody*, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_ContactCallbackInfo&, bool*);
void sub_090a5a0(RigidBody*, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_PairRemovedInfo&, bool*);
void sub_08e8730(Unk_ContactCallbackQueue*, const Unk_HkContactPointEvent*);
void sub_0e249b0(__m128* out, const void* motion, const __m128* direction);

void sub_0946700(Unk_RigidBodyData*, Unk_HkBreakableShape*);
void sub_0a6cc00(RigidBody*, uint8_t);
void sub_0f73cf0(void*, const void*);
void sub_0e23720(void*, float, float);
void sub_0e34c00(uint8_t*, const float*);
void sub_0e1c080(Unk_HkArrayAllocator*, void*, int32_t);
void sub_0e1c200(void*, int32_t, int32_t);
void sub_0e266c0(void*, const void*, int32_t);
void sub_0e26c80(void*);
void sub_0e4d800(void*);
void sub_0e606e0(void*, Unk_HkWorld*, void*);
void sub_0e60a70(void*, void*);
void sub_0e649f0(void*, float);
void sub_0f76a90(Unk_HkWorld*, void*);
void sub_0f76b00(Unk_HkWorld*, void*);
extern const uint8_t vt_014e7cf0[], vt_014e7de8[], vt_014e7ea8[], vt_014f5b98[];
extern uint8_t g_1520918[];

// TU 935 deferred motion changes and game-side body flags [V 0x909190, 0x90ef90].
extern ActivatedEntityList g_16bc980;
extern MotionChangeList g_16c4980;
extern Unk_CastNode g_16cca10[];
// g_16cc980, g_16cca70 and g_16cca78 (s_rigidBodyQuadTreeNodesUsed, s_quadTreeLLNodesUsed) are file-static in
// rigid-body.cpp: the original reads them rip-direct [V 0x90fd24, 0x90f9f2].
float sub_0f77200(Unk_HkWorld*);
void sub_0930f40(Unk_PhysFx*, const RigidBody*, Unk_PhysFx*);
extern uint32_t g_16cca6c;
void sub_0931150(Unk_PhysFx*, bool);
void sub_0a6c7a0(RigidBody*, const RigidBody*);
void sub_091d330(Unk_CompositeBodyData*);
void sub_0f69180(Unk_HkRigidBody*);
void sub_0f6e0f0(void*, const __m128*, const __m128*);
void HavokDumpLog(const char*, const void*);
void sub_0909190(RigidBody*);
void Verify(const RigidBody*);
void ApplyMotionType(RigidBody*, Unk_CompositeBodyData**, uint32_t*);
void sub_090f0e0(const uint32_t*, uint32_t);
void sub_07e7530(NdGameObject*, int32_t);
void sub_0e4d470(void*, void*);
void sub_0e21620(void*, const void*, const void*);
int32_t sub_0e17d60(void*, int32_t);
extern uint8_t g_1520920[], g_16ce950;
// TU 923, deferred contact with a body on layers 5..7.
void sub_0903d50(RigidBody*);
bool sub_090a780(RigidBody*, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_ContactCallbackInfo&);
void sub_09336b0(Unk_PhysFx*, RigidBody*, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_ContactCallbackInfo&);
Unk_HkBreakableBody* sub_0946fa0(const Unk_RigidBodyData*);

// TU 935 contact callbacks, constraint walk, and queued impulses.
struct Unk_935Impulses;
extern Unk_935Impulses g_16ce330;
extern uint8_t g_16ce941;
Unk_Mat33 sub_0a6ca80(RigidBody*);
float sub_0a6cba0(RigidBody*);
void sub_0a6df60(RigidBodyHandle*, uint32_t);
void sub_0f6b5f0(Unk_HkRigidBody*, float);
void* sub_0f29100(Unk_HkCollidable*, Unk_HkCollidable*);
void sub_0f5c720(void*, void*);
void sub_0f5c6b0(void*, void*);
void sub_0f8ee70(void*, void*, int32_t);
void sub_0933d40(Unk_PhysFx*, RigidBody*, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_PairRemovedInfo&);
// [V 0x938080, 0x9824b0] World AABB receiver, concrete rope implementation in TU 1008.
struct Unk_958Receiver {
    virtual void vf_00(Unk_HkRigidBody*) = 0;
    Unk_CastCollisionFilter* filter;
};

void sub_0938080(const Unk_Vec4* lo, const Unk_Vec4* hi, Unk_958Receiver* receiver, uint64_t mask);

struct Unk_1008Receiver : Unk_958Receiver {
    Unk_1008Receiver();                       // 0x982440, vt_014e9548 [V] one slot
    virtual void vf_00(Unk_HkRigidBody*);     // 0x9824b0
    Unk_Rope2* rope;                          // +0x10 [V 0x982480]
    Unk_HkAabb bounds;                        // +0x20 [V 0x982480]
};
static_assert(sizeof(Unk_1008Receiver) == 0x40, "rope receiver");
void sub_0982480(Unk_1008Receiver*, Unk_Rope2*, const Unk_HkAabb*);
void sub_09824a0(Unk_1008Receiver*);

// [V 0x9824b0, 0x9826f0] Rope exclusion test (TU 967), primitive callbacks (TU 970).
RigidBody* sub_0a6c460(Unk_HkRigidBody*);
bool sub_094f1e0(Unk_Rope2*, RigidBody*);
void sub_0950e70(Unk_Rope2*, const __m128*, const __m128*, const __m128*, RigidBodyHandle*);
void sub_0951290(Unk_Rope2*, const Locator*, const __m128*, const __m128*, const __m128*, RigidBodyHandle*);
void sub_0951e90(Unk_Rope2*, const __m128*, const __m128*, const __m128*, const __m128*, const __m128*, RigidBodyHandle*);
void sub_0952640(Unk_Rope2*, const __m128*, const __m128*, const __m128*, RigidBodyHandle*);

void sub_0947490(Unk_RigidBodyData*, Unk_HkRigidBody*);
void sub_0928940(const Unk_HkRigidBody*);
uint32_t sub_091e380(Unk_CompositeBodyData*);
void sub_0922a40(Unk_CompositeBodyData*);
void sub_0e1dbb0(void*, const char*);
void sub_0e415c0(Unk_HkBreakableShape*, void*);
void sub_0e1dda0(void*);
void sub_0f736c0(Unk_HkWorld*, Unk_HkRigidBody*);
void sub_0f69180(Unk_HkRigidBody*);
void sub_0f6acc0(Unk_HkRigidBody*, int32_t, int32_t, int32_t);
extern float g_152090c, g_1520910;

// TU935 shape replacement and velocity-dependent contact settings.
extern float g_15208fc, g_1520900, g_1520904, g_1520908;
void* sub_07dea90(Process*);
void sub_0f69e60(Unk_HkRigidBody*, Unk_HkShape*, void*);
void sub_0f68850(Unk_HkRigidBody*, void*, Unk_HkShape*);
void sub_0f5c460(void*, Unk_HkRigidBody*, Unk_HkRigidBody*, void*, float, float);
// Rope2 partial layout [I] and solver [V 0x97e410..0x982410]. Field roles inferred.
// At 0x94a36e the constructor allocates 0x130 bytes per particle in the contact array.
struct Unk_RopeContacts {
    __m128 planes[4];                      // +0x00 [V 0x94f4d0]
    __m128 points[4];                      // +0x40
    __m128 combined[2];                    // +0x80 [V 0x94fd80]
    __m128 velocities[4];                  // +0xa0 [V 0x9507a0]
    RigidBodyHandle bodies[4];             // +0xe0
    uint8_t count;                         // +0x120
    uint8_t flags;                         // +0x121 [V 0x95039c]
    uint8_t pad_122[0xe];
};
struct Unk_Rope2 {
    Unk_ProcessHandle owner;               // +0x00 [V 0x94a231]
    float length;                          // +0x10 [V 0x94ab30]
    float radius;                          // +0x14 [V 0x97e8e0]
    float field_18, field_1c, field_20;    // [V 0x94a231]
    float stiffness, anglePerUnit;         // +0x24, +0x28 [V 0x97ff77, 0x97f8c0]
    float field_2c, field_30;
    uint8_t field_34, pad_35[3];
    float spacing;                         // +0x38 [V 0x97f8c0]
    float keyTolerance;                    // +0x3c [V 0x94b140]
    float iterationScale, bendLimit;       // +0x40, +0x44 [V 0x97eec9, 0x97f8fa]
    bool active, field_49, asleep, field_4b;
    float field_4c;                         // [V 0x950f4d] minimum particle distance
    uint64_t mask;                         // +0x50 [V 0x94ddae]
    const char* field_58;
    uint32_t capacity, keyCapacity;         // +0x60 [V 0x94a2e0] [N m_maxNumPoints, m_maxNumKeyPoints]
    uint32_t keyCount, pad_6c;             // +0x68 [V 0x94b100] [N m_numKeyPoints]
    __m128* keyPositions;                  // +0x70 [V 0x94b2cc]
    __m128* keyVelocities;                 // +0x78
    float* keyDistances;                   // +0x80
    uint8_t* keyFlags;                     // +0x88
    uint8_t pad_90[8];
    uint32_t count, pad_9c;                // +0x98 [V 0x97f8c0]
    __m128* positions;                     // +0xa0 [V 0x97e410]
    __m128* velocities;                    // +0xa8 [V 0x94e3ea]
    __m128* previous;                      // +0xb0 [V 0x94e3e0]
    __m128* field_b8;                      // +0xb8 [V 0x94a340]
    float* distances;                      // +0xc0 [V 0x97e410]
    Unk_RopeContacts* contacts;             // +0xc8 [V 0x97e8e0]
    uint8_t* flags;                        // +0xd0 [V 0x97ee3c] bit 0 fixed
    uint32_t edgeCount, pad_dc;            // +0xd8 [V 0x94b360] [N m_numEdgePoints]
    __m128* edgePositions;                 // +0xe0
    float* edgeDistances;                  // +0xe8
    uint8_t* edgeFlags;                    // +0xf0
    uint8_t pad_f8[8];
    Unk_HkAabb bounds;                     // +0x100 [V 0x94dd89]
    Unk_1008Receiver* receiver;            // +0x120 [V 0x94dd82]
    uint8_t pad_128[8];
    __m128 step;                           // +0x130 [V 0x97ff93]
    __m128 inverseStep, prevStep, prevInverseStep; // [V 0x94bf65]
    uint8_t pad_170[16];
    __m128 field_180;                      // +0x180 [V 0x94bfe0]
    uint8_t pad_190[16];
    uint32_t idleFrames, pad_1a4;          // +0x1a0 [V 0x94bfb2]
    RigidBodyHandle* ignored;              // +0x1a8 [V 0x94f216]
    uint32_t ignoredCount;                 // +0x1b0 [V 0x94f1f7]
};
static_assert(__builtin_offsetof(Unk_Rope2,step) == 0x130, "rope step");
static_assert(sizeof(Unk_RopeContacts) == 0x130, "rope contact stride");
void sub_094e390(Unk_Rope2*, uint32_t, uint32_t, const __m128*);
void sub_094e880(Unk_Rope2*, uint32_t, uint32_t, const __m128*, const __m128*);
void sub_094e990(Unk_Rope2*, uint32_t, uint32_t);
void sub_09507a0(Unk_RopeContacts*, __m128*, const __m128*);
void sub_0950a40(Unk_RopeContacts*, Unk_Rope2*, uint32_t, __m128*, float);
void sub_094f5f0(Unk_RopeContacts*, const __m128*);
bool sub_0953c50(Unk_Rope2*, const __m128*, const __m128*, float, float, uint32_t, uint32_t, __m128*, float*, Unk_RopeContacts*);
void sub_09550a0(Unk_Rope2*, __m128*, uint8_t*, float*, Unk_RopeContacts*, uint32_t*);
void sub_094f4d0(Unk_RopeContacts*, const __m128*, const __m128*, const __m128*, const RigidBodyHandle*);
Unk_Vec4 sub_094ffe0(Unk_RopeContacts*, __m128*, float, uint8_t);
bool sub_09509d0(const Unk_RopeContacts*, const RigidBodyHandle*);
void sub_0952dd0(Unk_Rope2*, uint32_t, const __m128*, Unk_HkRigidBody*);
Unk_Vec4 sub_0950390(Unk_RopeContacts*, __m128*, float);
void sub_097f8b0(Unk_Rope2*, uint32_t, uint32_t);
void sub_097f8c0(Unk_Rope2*);
void sub_097f9e0(Unk_Rope2*, uint32_t, uint32_t);


// TU 963, game rigid-body destruction.
void sub_0904290(RigidBody*, bool);
void LinkToHavokBody(RigidBody*);
void sub_0905dc0(RigidBody*, bool, bool);
void sub_090f040(RigidBody*);
void sub_090a7e0(RigidBody*);
void sub_091a390(Unk_CompositeBodyData*, RigidBody*, int32_t);
struct Unk_AnimDataSub28;
bool sub_09f6e60(const Unk_AnimDataSub28*, Unk_Mat44*, int32_t);
void sub_0e3d880(Unk_HkBreakableShape*, void*);
void sub_0f6bb90(void*);
void sub_0fdfb50(void*, void*);
void sub_0f6d380(void*);
void sub_0f69f60(int32_t, const void*, const void*, float, const void*, const void*, float, float, void*);
void sub_0e64b40(void*, const void*);
extern const uint8_t vt_014e88a8[];
// Water queries [I 0x9305b0..0x930a89].
extern float g_15209b4;
void sub_0e24a20(__m128*, const __m128* transform, const __m128* position);
bool PhysFxIsUnderwaterBody(const __m128*, const Unk_HkRigidBody*);
bool sub_0930850(const __m128*);
bool sub_0930960(const __m128*);


// TU 954 contact effects. Body and locator arguments inferred from call sites.
extern uint8_t g_16d8f9e;
uint64_t sub_0929070(const Unk_HkRigidBody*, uint32_t);
const void* sub_0f6b390(const Unk_HkRigidBody*);
bool sub_09329b0(Unk_PhysFx*, __m128*, float, uint32_t, const void*, uint64_t, uint32_t, bool, bool);
bool sub_0933300(Unk_PhysFx*, const __m128*, const __m128*, float, uint64_t, RigidBody*, bool);


// TU935 cleanup [V 0x904440].
extern uint8_t g_16ce940;
void sub_09352b0(Unk_HkRigidBody*);
void sub_08e3000(Unk_HkRigidBody*, uint8_t);
void sub_0930d10(Unk_PhysFx*, const RigidBody*);
void sub_0e3b580(Unk_HkBreakableBody*, void*);

extern float g_15209ac;
void sub_0933920(Unk_PhysFx*, RigidBody*, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_ContactCallbackInfo&);


// TU935 factory calls to library constructors [V 0x904880, 0x904ca0, 0x904fe0].
extern const uint8_t vt_01504fc0[];
void sub_0f6b4d0(Unk_HkRigidBody*, const __m128*);
void sub_0f6a120(Unk_HkRigidBody*, const void*);
void sub_0f3e770(void*, int32_t, Unk_HkShape*, int32_t, float);
void sub_0f3e7f0(void*, const __m128*, float);

// TU 350. SimpleBreakable integration with the shared destruction listener.
struct Unk_PieceEvent936;
void sub_0913d40(void*, Unk_PieceEvent936*);
void sub_0913550(Unk_HkBreakableBody*, int32_t);
void* sub_09131f0();
void sub_0e4d4c0(void*, void*);
void sub_0e20a70(Unk_HkTransform*, const Unk_HkTransform*);
// INFERRED: closest point from a sphere to a shape. The output copies 0x3c
// bytes from the collector even though the next sphere hit is 0x50 bytes away.
struct Unk_950Contact {
    __m128 point;
    __m128 normal;
    uint8_t field_20[0x1c];
};
bool sub_0929830(const Unk_HkShape*, Unk_HkTransform*, const Unk_Vec4*, Unk_950Contact*, float);
void SendNetEventBreakableAttackProjectile(NdGameObject*, void*);
void SendNetEventBreakableAttackProjectileWithResults(NdGameObject*, void*, uint8_t*);
void sub_0432ec0(NdGameObject*, void*);
void SendNetEventBreakableAttackExplosionWithResults(NdGameObject*, void*, uint8_t*);
bool sub_0947d40(Unk_RigidBodyData*);
int32_t sub_090cb60(RigidBody*);

extern float g_15209b0;
extern bool (*g_16d8fa8)(uint32_t, const Unk_Vec4*, class Process*, uint8_t);
void sub_09312c0(Unk_PhysFx*, uint32_t, float, const Unk_Vec4*);
void sub_0931800(Unk_PhysFx*, uint32_t);

extern float g_15208b8;
bool sub_0929630(const Unk_HkRigidBody*, const Unk_Vec4*, Unk_Vec4*, float);

extern void (*g_16d8fb0)(Process*, uint32_t, float, const Unk_Vec4*);


extern float g_1520990, g_1520998, g_152099c, g_15209a0, g_15209a4, g_15209a8;
const void* sub_070dba0(struct Unk_1622210*, const Unk_Vec4*);
void sub_0f5ee50(const void* constraint, __m128* a, __m128* b);

void sub_0a6c750(RigidBody*);

// TU 939, composite body integration.
void sub_09076a0(RigidBody*, int32_t);
uint32_t sub_09096c0(const RigidBody*);
void sub_0909800(RigidBody*, uint64_t);
void SetKeyframedReporting(RigidBody*, bool);
void sub_08d59b0(void*, uint32_t);
void sub_08fab80(void*, uint32_t);
void sub_08d4b90(void*, uint32_t);
int32_t sub_08d5cb0(void*, uint32_t);
void sub_08d28e0(Unk_14e87b8*, uint64_t*);
bool sub_08e4420();
void sub_0f6b500(Unk_HkRigidBody*, const __m128*);
void sub_0f74940(Unk_HkWorld*, Unk_HkRigidBody*, int32_t);
void sub_0f75440(Unk_HkWorld*, void*);
void sub_0f748d0(Unk_HkWorld*, Unk_HkRigidBody**, int32_t, int32_t);
void sub_08e9440(void*, Unk_HkRigidBody*); // Unk_EasePenetrationAction constructor, local type in TU 924
void HavokRegisterFgWaterBody(Unk_HkRigidBody*);
void sub_08fd810(void*);
void sub_08fbad0(void*, void*);
void sub_0925bc0(Unk_CompositeKeyframeController*);
bool sub_090f070(void*);
bool sub_0f61d50(void*);
void* sub_0f8f010(void*, int32_t);

// TU 931 constraint and skeleton setup.
void sub_0f5eff0(void*, uint32_t, Unk_HkRigidBody*);
Unk_HkHeapAllocator* sub_0914e20();
void sub_09340d0();
void* sub_0ffa970(void*, const char*, void*);


// Game-side joint cache reads and composite mapping callbacks [V 0x908300, 0x90dc50].
struct JointMap939;
void sub_0919ef0(JointMap939*, int32_t, int32_t, const Locator*, uint32_t);
void sub_091a060(JointMap939*, int32_t, int32_t, const __m128*, uint32_t);
void sub_091a070(JointMap939*, int32_t, int32_t, uint32_t);
void ExportJointMapping(RigidBody*, JointMap939*, int32_t, int32_t);
const __m128* sub_09f6910(Unk_AnimDataSub28*);

extern void* vt_014fcba0[];
extern void* vt_014e7ba0[];
void sub_0e3ac50(void*,uint32_t,void*);
bool sub_0e3aac0(const void*,uint32_t);
void sub_0e3ab60(void*,uint32_t,uint64_t);
void sub_0e3abf0(void*,uint32_t,uint64_t);
void sub_0e3aaf0(void*,uint32_t);
void sub_0e3f6d0(Unk_HavokBreakableShape*,void*);

void sub_090ab60(RigidBody*);
bool sub_0947700(const Unk_RigidBodyData*, int32_t);
void sub_0f75700(Unk_HkWorld*, void*);
bool sub_08d5aa0(void*);
bool sub_090b2e0(const RigidBody*);
void sub_090c780(RigidBody*, const Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*, bool);
void sub_08d5320(void*, const Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*, bool);
void sub_09c7650(void*, int32_t);
void sub_090d670(RigidBody*);
void sub_08d56a0(void*, Unk_HkRigidBody*);
extern uint8_t g_16d8ab0[];

void sub_0f79080(Unk_HkWorld*,const __m128* requested,__m128* applied,int);
void* sub_0f797b0(Unk_HkWorld*);


void* HavokAllocBackgroundRigidBody();
void HavokFreeBackgroundRigidBody(void*);
void sub_0e1ddf0(void*, const char*);
void sub_0fdb0e0(void*, Unk_HkRigidBody*, float, float, int);


// Composite-body initialization (TU 939). [I]
void sub_0930aa0(Unk_PhysFx*, const RigidBody*, const Unk_PhysFxProto*);
bool InitFromCharacterCollisionBody(RigidBody*, NdGameObject*, Unk_CompositeBodyData*, void*, uint32_t, uint8_t, bool, bool);
bool sub_0906350(RigidBody*, NdGameObject*, Unk_CompositeBodyData*, void*, uint32_t);
bool sub_0946dd0(Unk_RigidBodyData*, Process*, void*, Unk_HavokProtoBreakable*, uint8_t);
void sub_0910750(const Unk_HkBreakableShape*, uint32_t*, uint32_t*, uint32_t*, uint32_t*);
Unk_HkReferencedObject* sub_0f63680(Unk_HkReferencedObject*);
Unk_HkReferencedObject* sub_0f63c00(Unk_HkReferencedObject*);
Unk_HkReferencedObject* sub_0f63030(Unk_HkReferencedObject*);
void sub_0f62800(Unk_HkReferencedObject*, Unk_HkReferencedObject*);
void sub_0f62df0(Unk_HkReferencedObject*, Unk_HkReferencedObject*);
void sub_0f5e260(Unk_HkReferencedObject*, Unk_HkRigidBody*, Unk_HkRigidBody*, Unk_HkReferencedObject*, uint8_t);


// jointed-body.cpp (TU 915). Calls into the physics library.
bool sub_0e214a0(const Unk_HkQsTransform*);
void sub_0e267d0(void*, const void*, uint32_t);
void sub_0f645c0(void*, uint32_t, Unk_HkTransform*);
void sub_0f644e0(void*, const Unk_HkTransform*, uint32_t);
uint32_t sub_08d1380(void*);


// TU 939 motion changes and teardown. [I]
void SetQualityType(void*, Unk_CompositeBodyData*); // 0x8f9fb0 [N] apparent controller init
void sub_08fb5d0(void*, uint32_t);
bool sub_08d4830(void*, uint32_t);
void sub_08edfd0(Unk_ClothBody*);
void sub_0f72980(Unk_HkWorld*, Unk_HkRigidBody**, uint32_t);
bool sub_091c500(Unk_CompositeBodyData*, uint32_t);
void DestroyCompositeBody(Unk_CompositeBodyData*);

void sub_07e5410(NdGameObject*, NdGameObject*);
void sub_0907470(RigidBody*, Process*, Unk_CompositeBodyData*, RigidBody*);
void sub_08fa730(void*, Unk_CompositeBodyData*, void*);

extern void* vt_14e72f0[];
void sub_0e12640(int32_t, const int16_t*, const Unk_HkQsTransform*, Unk_HkQsTransform*);
bool sub_0f641b0(void*);
void sub_0f64420(void*, const __m128*, uint32_t);
void* sub_0f5e410(void*, Unk_HkRigidBody*, Unk_HkRigidBody*, uint32_t);
void sub_0f5e390(void*, int32_t);
void sub_0e10f60(void*);
void AllocateHandles(RigidBody*, uint32_t);
void FreeHandle(RigidBody&);


void sub_0e249e0(__m128* out, const Unk_HkTransform* t, const __m128* v);

Locator sub_0907f10(const RigidBody*, const Locator&);
void sub_0e22e70(const __m128* q, const __m128* axis, __m128* remainder, __m128* angle);
void sub_0f61bd0(void* data, const __m128* rotation);

extern float g_15208b4; // jointed-body default when the second float is negative
void sub_0905610(RigidBody*, const Locator&);
void sub_0e1e860(__m128*, const __m128*, const __m128*);
void sub_0e22980(__m128*, const __m128*);


extern int32_t g_16bc808;
void sub_0e24970(__m128*, const void*, const __m128*);
bool sub_0f47010(const Unk_HkTriangleShape*,const void*,void*);

Locator sub_08ecbc0(Unk_ClothBody*);
void sub_08e5240(void*, const Locator*, const Locator*, const Unk_Vec4*);
void sub_08f12d0(Unk_ClothBody*);
void sub_0907570(RigidBody*, ptrdiff_t, const void*, const void*);
void sub_08edff0(Unk_ClothBody*, intptr_t, uintptr_t, uintptr_t);
void sub_08faac0(void*, intptr_t, uintptr_t, uintptr_t);

void sub_093ba30(Unk_JointedBodySkel*, const __m128*, uint32_t);
Unk_JointedBodySkel* sub_093f1a0(const Unk_JointedBodySkel*, uint32_t, float);
void sub_093e730(Unk_JointedBodySkel*, void* cache, void* mapper, NdGameObject*, bool);

void sub_08d3220(void*, void*);

void sub_0e20c80(Unk_HkTransform*, const Unk_HkTransform*, const Unk_HkTransform*);
void sub_0f752f0(Unk_HkWorld*, void*);

extern uint32_t g_15208f8;
extern bool    g_16980f0;   // returned with mov al [V 0x8d8690]
extern uint8_t g_169811f;
void RelocateHandle(RigidBody&, ptrdiff_t, const void*, const void*);
void sub_0e22a40(__m128*, const __m128*, const __m128*, const __m128*);
struct Unk_931Instance;
void sub_08f9460(Unk_931Instance*, void*, uint32_t);
const void* sub_08eb0a0(uint32_t);
struct Unk_915LoadOptions { uint32_t flags; void* field_08; void* field_10; };
void* sub_0ffb970(const char*, void*, Unk_915LoadOptions);
const void* sub_0ff6980();
void sub_08d6d90(void*);
void sub_08da8c0(void*);


int32_t sub_08eba80(int32_t);
void* sub_08eba90(int32_t,int32_t);
void sub_08ebac0(int32_t);


// Composite-body initialization dependencies [I].
int32_t CountMaxBreakableRigidBodies(const Unk_HavokProtoBreakable*);
void sub_09104d0(const Unk_HkBreakableShape*, int32_t*);
void sub_09098e0(RigidBody*);
uint32_t sub_08fabc0(void*);
void sub_08ebae0(Unk_ClothBody*);
bool sub_08ebe00(Unk_ClothBody*, void*, const Locator*, Process*, void*, Process*, Locator*, int32_t);
uint32_t InitJointedBodies(Process*, void**, void*, uint32_t, uint32_t, uint32_t,
                           bool, uint32_t, void*, bool, bool, void*, uint32_t, uint32_t, float, float);


void sub_08f20d0(void*);
void sub_08f3540(void*,void*);
extern uint8_t g_16e1eb0[];
extern uint64_t g_16e1ea0;

void sub_0e164e0(Unk_JointedBodySkel*);
void sub_0f6b590(Unk_HkRigidBody*, float);
void sub_0f6b5b0(Unk_HkRigidBody*, __m128);
void sub_0f6b5d0(Unk_HkRigidBody*, float);
void sub_0f6b620(Unk_HkRigidBody*, const __m128*);
void sub_0e1ebc0(__m128*, const __m128*);
void sub_0f618f0(void*, float);

void sub_08fc9e0(void*);
void sub_09f6c30(Unk_AnimDataSub28*, uint32_t, const Locator*);

void sub_093b940(Unk_JointedBodySkel*, float, float, float);
void sub_093db90(void*, const Unk_JointedBodySkelB*, Unk_HkQsTransform*, void*, NdGameObject*, bool);
int32_t AddRagdollToWorld(Unk_JointedBodySkel*, Unk_HkWorld*, uint8_t*, bool);
int32_t sub_0e1d5a0(const char*, const char*);
const void* sub_0e34d30(void*);
extern uint8_t g_1c045f0[];

void sub_0f6b600(Unk_HkRigidBody*, const __m128*); // TU 962 inertia [I]

Unk_HkWorld* sub_0e15780(const Unk_JointedBodySkel*);
void sub_0f74b30(Unk_HkWorld*, Unk_HkRigidBody**, uint32_t, uint8_t);
void sub_0fdeb00(void*, void**, void**, void**);


// cloth-body.cpp, joint output path [I]
void sub_08f0ea0(Unk_ClothBody*);
void sub_08f0f50(Unk_ClothBody*);
void sub_08f2150(Unk_ClothBody*,int,void*,const __m128*,float);
void sub_08f0590(Unk_ClothBody*,void*,const __m128*);

extern void* vt_14e73d8[];
void sub_0e13610(const Unk_JointedBodySkelB*, int32_t, uint8_t*, bool);
void sub_0e15240(Unk_JointedBodySkel*, const void*, const void*, const void*, const void*);
void sub_0e1dba0(void*);
void sub_0e1de90(void*, const void*);
void sub_0e10ed0(void*);

void sub_0e16320(Unk_JointedBodySkel*, const Unk_HkQsTransform*);
void RagdollSetPoseAndVelocitiesSingleBody(Unk_HkRigidBody*, const Unk_HkQsTransform*, const Unk_HkQsTransform*,
                                          const __m128*, float, float, __m128);
int32_t sub_0fde9e0(void*, __m128*, __m128*);


// TU 962 ragdoll helpers.
extern float g_1520a18[];
extern bool g_15208f4, g_16e1efc;
void sub_08d7600(void*);
void sub_08d7700(void*);
void sub_08d7790(void*);
void sub_0e14d30(void*, Unk_HkRigidBody*);
void sub_0e148b0(void*, void*, Unk_HkRigidBody*);
void sub_0e14c40(void*);
void sub_0f6e300(void*);


void sub_09027c0(__m128*,__m128*,const __m128*,const __m128*,uint32_t,const __m128*,const __m128*);
void sub_0b2d130(void**);
double sub_0b2d260(void**);

void sub_08d2080(void*);
void sub_08d2a10(Unk_14e87b8*);
void TakeOver(void*, void*);   // 0x8d2b50

extern uint8_t g_15208b0;
void sub_0e15a00(Unk_JointedBodySkel*, Unk_HkQsTransform*, const Unk_HkQsTransform*);

// TU 934 cloth integration helpers. [I] Signatures from TU 929 callers and cloth-body.h assertions.
__m128* sub_0902ec0(__m128* result, const __m128* velocity, const float* invMass, uint32_t n);
struct Unk_934Bary {
    uint16_t dst, a, b, c;
    float u, v;
};
void sub_0902f60(__m128* p, const Unk_934Bary* map, uint32_t n);
struct Unk_934Spring {
    uint16_t a, b;
    float field_04, stiffness, field_0c;
};
struct Unk_934Bend {
    uint16_t a, b, c, d;
    float wc, wd, wa, wb, stiffness, offset;
};
void sub_0902fd0(const __m128* dt, const __m128* p, __m128* v, const float* invMass,
                 uint32_t count, const Unk_934Spring* edges, const float* rest,
                 uint32_t edgeCount, const Unk_934Bend* bends, uint32_t bendCount,
                 __m128* f, const __m128* base, const __m128* springScale,
                 const __m128* bendScale, const __m128* damping, const __m128* drag);
void sub_0903370(const __m128* dt, __m128* p, const __m128* v, uint32_t count);
struct Unk_946Matrix;
struct Unk_946Influence;
void sub_0927060(Unk_946Matrix*, uint32_t, const Unk_946Influence*, uint32_t, Unk_Vec4*, Unk_Vec4*, uint32_t);
void sub_0902540(__m128* p, uint32_t count, const __m128* matrix);
void sub_09025a0(__m128* p, __m128* v, uint32_t count, const __m128* matrix, const __m128* dt);
void sub_0902630(__m128* p, const Unk_946Matrix* matrices, uint32_t matrixCount,
                 const Unk_946Influence* influences, const __m128* matrix,
                 const __m128* src, uint32_t count, void* scratch, uint32_t bytes, uint32_t stride);
void sub_0902840(const __m128* p, __m128* v, const float* invMass, const __m128* start,
                 const __m128* step, uint32_t count, uint32_t divisions);
void sub_0901150(const __m128* dt, __m128* target, float* rest, const Unk_946Matrix* matrices,
                 uint32_t matrixCount, const Unk_946Influence* influences, const __m128* frame,
                 const __m128* p, const __m128* src, uint32_t count, const Unk_934Spring* edges,
                 uint32_t edgeCount, void* scratch, uint32_t bytes, uint32_t stride);
void sub_0900f20(const __m128* dt, __m128* v, float* rest, const __m128* p, const __m128* src,
                 const float* weights, uint32_t count, const Unk_946Matrix* matrices,
                 uint32_t matrixCount, const Unk_934Spring* edges, uint32_t edgeCount,
                 const Unk_946Influence* influences, const __m128* frame, uint32_t index,
                 uint32_t steps, void* scratch, uint32_t bytes, uint32_t stride,
                 float cutoff, float exponent);
float sub_0900b90(const __m128* dt, const __m128* p, __m128* v, __m128* delta,
                  const Unk_934Spring* edges, const float* rest, const float* invMass,
                  uint32_t count, uint32_t edgeCount, const __m128* tolerance,
                  const __m128* strength, const __m128* maximum);
void sub_0975480(const Unk_ClothCollider*, __m128*, const float*, __m128*, uint32_t,
                 const void*, uint32_t, uint32_t, uint32_t, const __m128*, const __m128*,
                 const __m128*, const __m128*, __m128*);
void sub_0902a10(__m128* result, void*, __m128* p, __m128* v, const float* invMass, const float* weights,
                 void*, uint32_t count, const Unk_934Spring* edges, float* rest, uint32_t edgeCount,
                 void*, uint32_t, const void* faces, uint32_t faceCount, const __m128* src,
                 const Unk_946Matrix* matrices, uint32_t matrixCount, const Unk_946Influence* influences,
                 const Unk_ClothCollider* collider, void* scratch, uint32_t bytes, const __m128* tolerance,
                 const __m128* strength, uint32_t mode, void*, const __m128* base, void*, void*, void*,
                 void*, uint32_t iterations, void*, const __m128* dt, const __m128* cutoff,
                 uint32_t stride, float exponent);
extern bool g_1520a10, g_16bc969;
uint32_t sub_09fb8e0(void*, uint32_t);
void PhysicalizeInternal(Unk_14e87b8*, void*);
void sub_08d8740(void*, ptrdiff_t, uintptr_t, uintptr_t);

extern float g_1520a0c;
void sub_0e14690(Unk_JointedBodySkel*, const void*);
const char* sub_0f398e0(uint32_t);


// TU 934 cloth integration helpers. [I] Signatures from TU 929 callers and cloth-body.h assertions.
void sub_08fe560(const __m128*, const __m128* p, __m128* f, const Unk_934Spring* edges, const float* rest,
                 uint32_t count, uint32_t edgeCount, const __m128* base, const __m128* springScale);
void sub_08fe690(const __m128*, const __m128* p, const __m128* v, __m128* f, const Unk_934Bend* bends,
                 uint32_t bendCount, const __m128* bendScale, const __m128* damping);
void sub_08fe870(const __m128*, const __m128* v, __m128* f, uint32_t count, const __m128* drag);
void sub_08fe8a0(const __m128* dt, const __m128* x, __m128* f, const Unk_934Spring* edges, uint32_t edgeCount,
                 const Unk_934Bend* bends, uint32_t bendCount, const __m128* springScale, float scale);
void sub_08fe9f0(const __m128* dt, const __m128* v, __m128* f, const Unk_934Bend* bends,
                 uint32_t bendCount, uint32_t count, const __m128* drag, const __m128* damping);
void sub_08fdf30(const __m128* dt, const __m128* p, const __m128* v, __m128* f, const float* invMass,
                 const Unk_934Spring* edges, const float* rest, uint32_t edgeCount, const Unk_934Bend* bends,
                 uint32_t bendCount, uint32_t count, const __m128* base, const __m128* springScale,
                 const __m128* drag, const __m128* bendScale, const __m128* damping);
void sub_08fe370(const __m128* dt, const __m128* x, __m128* out, const float* invMass,
                 const Unk_934Spring* edges, const float*, uint32_t edgeCount,
                 const Unk_934Bend* bends, uint32_t bendCount, uint32_t count, uint32_t padded,
                 const __m128* springScale, const __m128* drag, const __m128* bendScale, const __m128* damping);
void sub_08fd820(const __m128* dt, const __m128* p, __m128* v, __m128* x, const float* invMass,
                  const Unk_934Spring* edges, const float* rest, uint32_t edgeCount, const Unk_934Bend* bends,
                  uint32_t bendCount, uint32_t count, uint32_t iterations, const __m128* base,
                  const __m128* springScale, const __m128* drag, const __m128* bendScale, const __m128* damping,
                  const __m128* tolerance, float* elapsed);
struct Unk_934Face {
    uint16_t a, b, c;
    uint8_t pad_06[10];
};
struct Unk_934Tether {
    uint32_t index;
    float length;
};
void sub_08ff8c0(const __m128* dt, const __m128* p, __m128* v, const float*, uint32_t count,
                 const Unk_934Face* faces, uint32_t faceCount, __m128* normals, const __m128* drag);
float sub_08ffa70(const __m128* dt, const __m128* p, __m128* v, const float*, const Unk_934Tether* tethers,
                  uint32_t count, void*, const __m128* maximum);
float sub_08ffc50(const __m128* dt, const __m128* p, __m128* v, const Unk_934Spring* edges, const float* rest,
                  const float* invMass, __m128* delta, uint32_t count, uint32_t edgeCount,
                  const __m128* tolerance, const __m128* strength, const __m128* maximum, uint32_t mode);
extern uint32_t g_1520a6c;


// TU 934 cloth integration helpers. [I] Signatures from TU 929 callers and cloth-body.h assertions.
float sub_0900250(const __m128* dt, __m128* delta, const __m128* p, const __m128* v,
                  const Unk_934Spring* edges, const float* rest, const float* invMass, uint32_t edgeCount,
                  const __m128* tolerance, const __m128* strength);
float sub_0900950(const __m128* dt, __m128* delta, const __m128* p, const __m128* v,
                  const Unk_934Spring* edges, const float* rest, const float* invMass, uint32_t edgeCount,
                  const __m128* tolerance, const __m128* strength);
float sub_09004d0(const __m128* dt, __m128* delta, const __m128* p, const __m128* v, __m128* scratch,
                  const Unk_934Spring* edges, const float* rest, const float* invMass,
                  const uint16_t* indices, uint32_t numIndices, uint32_t count, uint32_t edgeCount,
                  const __m128* tolerance, const __m128* strength, const __m128* maximum);
float sub_08ffd00(const __m128* dt, __m128* delta, const __m128* p, const __m128* v,
                  const Unk_934Spring* edges, const float* rest, const float* invMass, __m128* scratch,
                  const uint16_t* indices, uint32_t numIndices, uint32_t count, uint32_t edgeCount,
                  const __m128* tolerance, const __m128* strength, const __m128* maximum, uint32_t mode);
void sub_0901460(__m128* p, __m128* v, const __m128* current, const __m128* previous,
                 const uint16_t* influences, const __m128* frame, const __m128* oldFrame,
                 const void*, uint32_t count, uint32_t stride);
void sub_0901a50(__m128* v, const Unk_934Face* faces, uint32_t faceCount, const __m128* p,
                 const float* invMass, const __m128* wind, const __m128*, const __m128* drag,
                 const __m128* boost, const __m128* dt);

// TU 934 cloth integration helpers. [I] Signatures from TU 929 callers and cloth-body.h assertions.
struct Unk_934Basis {
    float uv[3][4];
    uint16_t index[3];
    uint8_t pad_36[10];
};
struct Unk_934Binding {
    uint16_t index, face;
    float u, v, axis[3][3];
};
void sub_0901c00(__m128* out, const __m128* frame, const __m128* bind, const __m128* p,
                 uint32_t count, const Unk_934Face* faces, const Unk_934Basis* basis, uint32_t faceCount,
                 const Unk_934Binding* map, uint32_t mapCount, void* scratch, uint32_t bytes);
void OutputJoints(Unk_ClothBody*, void*, const __m128*, void*, uint32_t);
void sub_092a7a0(Unk_ClothBody*);
void sub_092a8e0(Unk_ClothBody*);
void sub_092af60(Unk_ClothBody*, void*, const __m128*, uint32_t);
void sub_092b460(Unk_ClothBody*, void*, void*);
void sub_092c450(Unk_ClothBody*);
void sub_092f820(Unk_ClothBody*);
void sub_08d8560(void*, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_ContactCallbackInfo&);
void sub_08d85c0(void*, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_ContactCallbackInfo&);
void sub_0e156c0(void*, Unk_HkQsTransform*);
void sub_0e14d80(void*, const Unk_HkQsTransform*, const void*, Unk_HkRigidBody*, void*, float);
RigidBody* sub_07e54d0(NdGameObject*);
extern uint8_t g_1550120[];
extern Unk_Havok g_1512ea8;


Locator sub_08eca80(Unk_ClothBody*);
void sub_08f0870(Unk_ClothBody*,const __m128*,uint32_t,void*,void*,void*,void*,const __m128*);


// TU 934 cloth integration helpers. [I] Signatures from TU 929 callers and cloth-body.h assertions.
void sub_08e6a60(Unk_ClothCollider*, __m128*, const float*, __m128*, uint32_t, uint32_t, uint32_t,
                 const __m128*, const __m128*, const __m128*, const __m128*);
void sub_08e6f90(Unk_ClothCollider*, const Unk_934Face*, uint32_t, const Unk_934Spring*, uint32_t,
                 __m128*, const float*, __m128*, uint32_t, uint32_t, uint32_t,
                 const __m128*, const __m128*, const __m128*, const __m128*);
float sub_08feb10(void*, const __m128* dt, Unk_ClothCollider* collider, __m128* p, __m128* v,
                  const float* invMass, __m128* tmp, uint32_t count, const Unk_934Tether* tethers,
                  const Unk_934Spring* edges, const float* rest, uint32_t edgeCount,
                  const Unk_934Face* faces, uint32_t faceCount, const void* contacts, uint32_t contactCount,
                  uint32_t step, const __m128* tolerance, const __m128* strength, uint32_t mode,
                  const __m128* field_80, uint32_t steps, const __m128* field_90, const __m128* field_98,
                  const __m128* field_a0, uint32_t iterations, uint32_t collisionPasses,
                  uint32_t edgePasses, uint32_t, const __m128* drag, float* elapsed);
void Init(void*, NdGameObject*, Unk_JointedBodySkel*, void*, void*, uint32_t, float, float,
          uint8_t, uint32_t, void*, bool, bool, void*, bool, bool);
extern float g_16e1ef0;
uint32_t sub_08d5b20(void*, uint32_t);
void sub_08da860(void*, void*, float);

void sub_0f6a7b0(const Unk_HkRigidBody*, void*);
const __m128* sub_0f642a0(void*);
const __m128* sub_0f64360(void*);


// Character cloth integration (TU 819).
void sub_08ee1d0(Unk_ClothBody*,Process*,const Unk_ClothColliderProto*);
void sub_08ee1f0(Unk_ClothBody*);
void SetColliderEdgeEnabled(Unk_ClothBody*,uint32_t,bool);
void sub_08e61b0(Unk_ClothCollider*,const __m128*);


void CopyToRagdollKeyframedOnly(const Unk_HkQsTransform*, const Unk_JointedBodySkel*);
void FrameSyncEnd(Unk_14e87b8*);
void sub_0f6b270(Unk_HkRigidBody*, const __m128*);
void sub_0921890(Unk_CompositeBodyData*, float);

// ProcessPhysRope integration (TUs 808, 967, 968 and 971).
struct Unk_RopeList;
struct Unk_FeatureSeg;
void sub_094f3b0(Unk_RopeList*, Unk_Rope2*);
void sub_094f3f0(Unk_RopeList*, Unk_Rope2*);
void sub_094f430(Unk_RopeList*, Unk_Rope2*, intptr_t, uintptr_t, uintptr_t);
Unk_Vec4 sub_0953670(const Unk_Rope2*, const Unk_FeatureSeg*, float*);
void sub_094a1f0(Unk_Rope2*, Process*, float length, float radius, float spacing);
void sub_094abe0(Unk_Rope2*);
void sub_094e0e0(Unk_Rope2*);
void sub_094b920(Unk_Rope2*);
void sub_094a160(void*);
void sub_094c050(void*);
void sub_094b320(float, void*, const void*, const void*, uint8_t);   // flags: or cl, 8 [V]
void sub_094ac40(void*, int64_t, uintptr_t, uintptr_t);
void sub_094f050(void*, void*);
void sub_094f2f0(void*, void*);
Unk_Vec4 sub_094ae40(void*, float distance);
void sub_094b330(float distance, void*, const Unk_Vec4*, uint32_t);

void sub_0909c80(RigidBody*, Unk_HkShape*);
void sub_0f3c9e0(Unk_HkShape*, Unk_HkShape* const*, int32_t, int32_t);
void sub_0f3d0d0(Unk_HkShape*, int32_t);
void sub_0f3d100(Unk_HkShape*, int32_t);

void sub_091e3a0(Unk_CompositeBodyData*, Unk_14e87b8*);
void* sub_0921b30(Unk_CompositeBodyData*);
void sub_0940f60(Unk_14e87b8*, bool);
void sub_0942a60(Unk_14e87b8*, float);
void sub_0943db0(Unk_14e87b8*, bool);
uint32_t sub_0907650(const RigidBody*);
void sub_08d2f20(void*, const Locator*, uint32_t);
bool sub_0907730(const RigidBody* body, Unk_Vec4* min, Unk_Vec4* max, const Locator* frame);

// One joint retarget record (0x2a bytes, array at Unk_RetargetEntry::m_pTable), the view of the
// reader retarget-shared.plugin.cpp (TU 1146, o55-ndanim-22).  All values are half floats
// except the joint indices and the mode.  anim-commands.cpp builds the same records through its
// file-local overlay Unk_JointRetargetRec (two packed locators at +0x00 / +0x0e, half 1.0 at
// +0x22).  [V 0xa20bf2..0xa20e2e, 0xa21354..0xa2135c, 0xa21828, 0xa21846]
struct Unk_RetargetJointRec
{
    int16_t m_00[3];      // +0x00 not read by TU 1146
    int16_t m_quatB[4];   // +0x06 quaternion (x, y, z, w), normalised after decoding
    int16_t m_0e[3];      // +0x0e not read by TU 1146
    int16_t m_quatA[4];   // +0x14 quaternion (x, y, z, w), normalised after decoding
    int16_t m_offset[3];  // +0x1c translation offset (mode 2)
    int16_t m_scale;      // +0x22 translation scale (mode 0)
    int16_t m_srcJoint;   // +0x24 source joint index (sign-extended) [V 0xa21828]
    int16_t m_dstJoint;   // +0x26 destination joint index [V 0xa21846]
    uint8_t m_mode;       // +0x28 0..3, other values fail [V 0xa20e35]
    uint8_t pad_29;
};

// ---- play-6: callees of the Havok start-up thunk 0x2bb8e0 (tu_0351.cpp) and the step time ----
// Library registration functions without arguments, not reconstructed (TUs of the physics library).
void  sub_0f7caa0();
void  sub_0f7f430();
void  sub_0f86710();
void  sub_0f336e0();
void  sub_02bb8e0();     // TU 351: calls the four above; called by the library initialisation 0xe2bb00
float sub_08e41b0();     // havok-base.cpp (TU 919): g_havok.field_5a0 (step time [I]) [V 0x8e41b7]
// ---- end play-6 ----

// ---- play-4: havok-collision-cast.cpp (TU 958) / TU 948 / havok-base.cpp callees of the projectiles ----
// Sphere job probe i: +0x10 of its 0x50-byte record (probe end [I]); collidable of hit (i, j) (the
// argument of sub_0a6c400 [V 0x678783]).  Neither reconstructed.
Unk_Vec4 sub_09376f0(Unk_CastJob* job, int32_t i);             // 0x9376f0 sret
Unk_HkRigidBody* sub_0937ae0(Unk_CastJob* job, int32_t i, int32_t j);  // 0x937ae0
// TU 958 0x935670: two output vectors, false when there is no world [I]: lane y of *pA is used as the
// lowest height a projectile may have [V 0x679814].
bool     sub_0935670(Unk_Vec4* pA, Unk_Vec4* pB);              // 0x935670
// havok-base.cpp 0x8e41b0: float at g_havok +0x5a0 (time step [I]) [V].
float    sub_08e41b0();                                        // 0x8e41b0
// ---- end play-4 ----


// ---- play-1: callees of t1ps4 weapon/process-weapon-base.cpp ----
bool sub_090b2e0(const RigidBody* pBody);             // 0x90b2e0 (TU 935) not(sub_0f69160(+0x40 object)), false without it [V]
// rigid-body-destruction.cpp (TU 963), same prototype as the definition: the body can break.
struct Unk_RigidBodyData;
bool sub_0947730(const Unk_RigidBodyData* pBody);     // 0x947730
// ---- end play-1 ----

// ---- play-5 (carry-object.cpp): callees of TU 356 [V abi; roles I] ----
// rigid-body.cpp (TU 935).
void sub_0904800(RigidBody* pBody, bool b);          // 0x904800 bit 2 of the flags at +0x104
uint32_t sub_0909740(const RigidBody* pBody);            // 0x909740 returns 0
void SetRestitution(RigidBody* pBody, float value);  // 0x90bc40 [N]
void sub_090c2c0(RigidBody* pBody, const Unk_Vec4* pPoint, const Unk_Vec4* pImpulse);   // 0x90c2c0 (as nd-phys-script-funcs.cpp)
// ---- end play-5 ----

// ---- play-3: callees of the bullet projectiles (weapon/projectile-*-instant.cpp) ----
// One collected hit of a cast job, 0x60 bytes [V 0x6896a0, 0x688bf0, 0x8e8df0].
struct Unk_CastHit
{
    Unk_Vec4               m_normal;     // +0x00 [V]
    Unk_Vec4               m_point;      // +0x10 [V]
    uint64_t               m_surface;    // +0x20 [V] surface bits (sub_0936970); low byte: surface type
    float                  m_fraction;   // +0x28 [V] -1.0: no hit
    uint32_t               pad_2c;
    RigidBody*             m_pBody;      // +0x30 [V] (+0xa0 id, byte +0xf0 layer)
    uint64_t               m_38;         // +0x38 [V] copied to the attack's point
    struct Unk_ProcessHandleRec* m_rec;       // +0x40 [V] process hit
    uint32_t               m_pid;        // +0x48 [V]
    uint32_t               pad_4c;
    uint32_t               m_50;         // +0x50 [V] bit 0: answer of Unk_CastHitFilter::vf_08
    uint32_t               m_54;         // +0x54 [V]
    uint64_t               pad_58;

    Unk_CastHit()
        : m_normal(_mm_setzero_ps()), m_point(_mm_setzero_ps()), m_surface(0), m_fraction(-1.0f),
          m_pBody(NULL), m_38(0), m_rec(NULL), m_pid(0), m_50(0) {}
};
static_assert(sizeof(Unk_CastHit) == 0x60, "Unk_CastHit");

// Filter of the hit iterator [V slots called by 0x8e8df0].  Class name UNRESOLVED.
class Unk_CastHitFilter
{
public:
    virtual bool CollideWith(const Unk_CastHit* pHit) = 0;   // +0x00 [N 'CollideWith', assert in projectile-base.cpp]
    virtual bool vf_08(const Unk_CastHit* pHit) = 0;         // +0x08 -> bit 0 of m_50
    virtual ~Unk_CastHitFilter() {}                          // +0x10 / +0x18 (empty: not called by the derived one)
};

// Walks the hits of one probe (TU 922, no path, not reconstructed).
struct Unk_CastHitIterator
{
    Unk_CastJob*       m_pJob;      // +0x00 [V]
    uint32_t           m_probe;     // +0x08 [V]
    uint32_t           pad_0c;
    Unk_CastHitFilter* m_pFilter;   // +0x10 [V]
    uint32_t           m_iHit;      // +0x18 [V]
    uint8_t            m_done;      // +0x1c [V] job not valid, or the last hit was returned
    uint8_t            pad_1d[3];
};
void sub_08e8db0(Unk_CastHitIterator* it, Unk_CastJob* pJob, uint32_t probe, Unk_CastHitFilter* pFilter);   // 0x8e8db0 constructor; waits for the job
bool sub_08e8df0(Unk_CastHitIterator* it, Unk_CastHit* pHit);   // 0x8e8df0 next hit the filter accepts
uint32_t sub_0907650(void* pBody);         // 0x907650 rigid-body.cpp (TU 935): a string id of the body (compared with joint ids [I])
// TU 943 (no path) 0x926860: effect for a surface in a {entries, count} table, or 0 [V abi].
uint32_t sub_0926860(int32_t surface, const void* pTable, bool b);
// havok-collision-cast.cpp (TU 958).
void     sub_09363c0(Unk_CastJob* job, const Unk_ProbeFilter28* pFilter);      // 0x9363c0 filter of all probes [I]
Unk_Vec4 sub_09366f0(Unk_CastJob* job, int32_t i);                             // 0x9366f0 probe i: unit direction [I]
// ---- end play-3 ----

// ---- play-9 (player-fire.cpp, player-targeting.cpp, grenade-magnet.cpp, tu_0497/0498.cpp) ----
// havok-collision-cast.cpp (TU 958) 0x9368b0: distance from the probe's start to hit j, splatted
// (minus the probe's length without a hit) [V].
Unk_Vec4 sub_09368b0(Unk_CastJob* job, int32_t i, int32_t j);
// rigid-body.cpp (TU 935) 0x907aa0: bounds of a body (min, then max); zero without a Havok body
// (+0x40) [V 0x907ac0].
struct Unk_BodyBounds { Unk_Vec4 m_min, m_max; };
void sub_0907aa0(void* pBody, Unk_BodyBounds* pOut);
// ---- end play-9 ----


// cedgedb.cpp (TU 709) 0x6e4d30: edges near a sphere (no second vector, unlike sub_06e4890, which
// calls it).  Roles UNRESOLVED.  (play-10)
void sub_06e4d30(const Unk_Vec4* pSphere, uint32_t* pCount, void* a2, void* a3, const Unk_Vec4* pCosLimit, float a5);

// ---- play-4: callees of weapon/projectile-throwable.cpp [V disassembly / abi; roles I] ----
// rigid-body-tracker.cpp (TU 949), same prototypes and types as the definitions there.
struct Unk_TrackerCastJob;
extern Unk_TrackerCastJob g_16d8eb0;                                         // the trackers' shared cast job (a Unk_CastJob)
Unk_RigidBodyTracker* FindTracker(const Unk_HkRigidBody* pBody);             // 0x9284f0 [N]
Unk_RigidBodyTracker* AllocateTracker(Unk_HkRigidBody* pBody);               // 0x928650 [N]
void sub_0928940(const Unk_HkRigidBody* pBody);                              // 0x928940 stop tracking
void sub_0928b20();                                                          // 0x928b20 wait for the trackers' cast job
// havok-collision-cast.cpp (TU 958) 0x936780: end - start of ray probe i.
Unk_Vec4 sub_0936780(Unk_CastJob* job, int32_t i);
// rigid-body.cpp (TU 935) 0x907f10: body locator (+0x60 / +0x70) applied to *pLoc for motion types
// 0 (with +0xe8 set), 2 and 3; *pLoc itself when the body's owner is gone.
Locator  sub_0907f10(const RigidBody* pBody, const Locator* pLoc);
void     sub_0909190(RigidBody* pBody);                                      // 0x909190 after a change of the +0xac flags
// composite-body.cpp (TU 939) 0x920f60: sub_090b2e0 holds for every body.
bool     sub_0920f60(const void* pComposite);
// phys-fx.cpp (TU 954): impact of a body (pFx = body +0x48) with its impulse; point under water.
void     sub_0933300(void* pFx, const Unk_Vec4* pPos, const Unk_Vec4* pNormal, uint64_t surface, void* pOther,
                     bool b, float impulse);                                 // 0x933300
bool     sub_0930960(const Unk_Vec4* pPos);                                  // 0x930960
// jointed-body.cpp (TU 915) 0x8d5100 'ApplyImpulse' [N assert function name]: method of the listener
// object returned by sub_08da690.
void     sub_08d5100(Unk_ContactListener* pJointed, Unk_HkRigidBody* pEntity, const Unk_Vec4* pPoint,
                     const Unk_Vec4* pImpulse);
// debugdraw/havok-debug-draw.cpp (TU 966) 0x949f00: empty function (ret); debug draw of a shape [I] from the call in 0x6bc380.
void     sub_0949f00(const void* pShape, const Locator* pLoc, const Unk_Vec4* pColor, const void* pOptions,
                     uint32_t a5, uint32_t a6);
// ---- end play-4 ----

// ---- play-2: callees of weapon/processweapon.cpp (not reconstructed) [V abi] ----
void        sub_090bcc0(RigidBody* pBody);                                  // 0x90bcc0 rigid-body.cpp (TU 935)
const char* sub_0926920(int32_t surface, const void* pTable, bool b);           // 0x926920 TU 943: name of a surface [I]
// ---- end play-2 ----

// ---- collision-cast.cpp (TU 948): appended by opus-night for tu_0714.cpp ----
void sub_09283c0(void* a0, uint64_t a1, uint64_t a2);   // 0x9283c0 empty

// ---- opus-fin-1: havokGraphicsShape / havokGraphicsBody (TUs 1581-1582) ----
// Class names from the library reflection records built by TUs 1581-1582 ('havokGraphicsShape',
// 'havokGraphicsShape::JointLinkData', 'havokGraphicsBody') [N].  Library parts (hkClass
// constructor, hkString::memCpy) are declared only.

// Library reflection class, 0x50 bytes (consecutive objects 0x1b87bf0 / 0x1b87c40) [V].
struct Unk_HkClass
{
    // 0xe275b0 (library): name, parent, object size, interfaces, enums, members, defaults,
    // attributes, flags, version [V argument order 0xcd0289..0xcd02ed].
    Unk_HkClass(const char* name, const Unk_HkClass* parent, int32_t objectSize, const Unk_HkClass** ifaces,
                int32_t numIfaces, const void* enums, int32_t numEnums, const void* members, int32_t numMembers,
                const void* defaults, const void* attributes, uint32_t flags, uint32_t version);
    uint8_t pad_00[0x50];
};
extern Unk_HkClass g_1c08110;   // parent class of havokGraphicsShape (library) [V 0xcd0328]
extern Unk_HkClass g_1c08190;   // parent class of havokGraphicsBody (library) [V 0xcd0c1f]

// Type record (name, scoped name, finish/cleanup callbacks, vtable, size), 0x30 bytes [V 0xcd0220].
struct Unk_HkTypeInfo
{
    Unk_HkTypeInfo(const char* name, const char* scopedName, void (*finish)(void*, int32_t),
                   void (*cleanup)(void*), const void* vtable, size_t size);   // 0xcd0220 (TU 1581)
    const char* m_name;
    const char* m_scopedName;
    void (*m_finish)(void*, int32_t);
    void (*m_cleanup)(void*);
    const void* m_vtable;
    size_t      m_size;
};

// Tag of the constructor that only sets the vtable of an object loaded in place [I].
struct Unk_HkFinishLoadedObjectFlag { int32_t m_finishing; };

// Member records of the two reflected classes (.data.rel.ro of TU 1581: 3 records of 0x28 bytes at
// 0x14f59f0, 1 at 0x14f5a70).  UNRESOLVED: the record layout is not reconstructed; declared as bytes.
extern const uint8_t g_14f59f0[];
extern const uint8_t g_14f5a70[];

void sub_0e26690(void* dst, const void* src, int32_t bytes);   // 0xe26690 library memory copy [V 0xcd0802]

// One joint link (0x30 bytes): id, translation, rotation [V 0xcd052d..0xcd0540].
struct havokGraphicsShape_JointLinkData
{
    int32_t  m_id;            // +0x00 [V]
    uint32_t pad_04[3];
    __m128   m_translation;   // +0x10 [V]
    __m128   m_rotation;      // +0x20 [V]
};
static_assert(sizeof(havokGraphicsShape_JointLinkData) == 0x30, "joint link stride");

// Library array header (data, size, capacity | flags) [V 0xcd0511..0xcd0519].
struct Unk_HkJointLinkArray
{
    havokGraphicsShape_JointLinkData* m_data;
    int32_t m_size;
    int32_t m_capacityAndFlags;   // bit 31: storage not owned
};

// vtable 0x14f5a98 (address point +0x10), 10 slots; object 0x28 bytes [V 0xcd03f4].
class havokGraphicsShape : public Unk_HkReferencedObject
{
public:
    explicit havokGraphicsShape(Unk_HkFinishLoadedObjectFlag) {}
    havokGraphicsShape(int32_t id, const Unk_HkQTransform& xf);                            // 0xcd04c0
    havokGraphicsShape(const havokGraphicsShape* const* shapes, const Unk_HkQTransform* xfs,
                       int32_t count);                                                     // 0xcd0550
    virtual ~havokGraphicsShape();                       // 0xcd0850 / D0 0xcd08b0
    virtual const Unk_HkClass* vf_18();                  // 0xcd0a10
    virtual int32_t vf_20();                             // 0xcd0a20 (also in vtables 0x14fc020, 0x14ff920)
    virtual int32_t vf_28();                             // 0xcd0a30
    virtual void    vf_30();                             // 0xcd0a40
    virtual void    vf_38();                             // 0xcd0a50
    virtual int32_t vf_40();                             // 0xcd0a60
    virtual void    vf_48();                             // 0xcd0a70

    // +0x0c: byte in the base's tail padding (0 / 1 from the two constructors) [V 0xcd04f1, 0xcd059c].
    uint8_t& Field0c() { return *(uint8_t*)&pad_0c; }

    int32_t              field_10;      // +0x10 0 or the number of merged shapes [V 0xcd04f9, 0xcd05bf]
    uint32_t             pad_14;
    Unk_HkJointLinkArray m_jointLinks;  // +0x18 [N member record 0x14f5a70 -> JointLinkData]
};

// vtable 0x14f5af8 (address point +0x10), 18 slots; object 0x18 bytes [V 0xcd044a].
class havokGraphicsBody : public Unk_HkReferencedObject
{
public:
    explicit havokGraphicsBody(Unk_HkReferencedObject* shape);   // 0xcd0930
    virtual ~havokGraphicsBody();                        // 0xcd0a80 / D0 0xcd0ac0
    virtual const Unk_HkClass* vf_18();                  // 0xcd0b20
    virtual Unk_HkReferencedObject* vf_20();             // 0xcd0b30 the shape
    virtual void    vf_28();                             // 0xcd0b40
    virtual void    vf_30();                             // 0xcd0b50
    virtual void    vf_38();                             // 0xcd0b60 (also in vtable 0x14ff9a0)
    virtual int32_t vf_40();                             // 0xcd0b70 -1 (also in vtable 0x14ff9a0)
    virtual void    vf_48();                             // 0xcd0b80
    virtual void    vf_50();                             // 0xcd0b90
    virtual void    vf_58();                             // 0xcd0ba0
    virtual int32_t vf_60();                             // 0xcd0bb0
    virtual int32_t vf_68();                             // 0xcd0bc0
    virtual void    vf_70();                             // 0xcd0bd0
    virtual void    vf_78();                             // 0xcd0be0
    virtual void    vf_80();                             // 0xcd0bf0
    virtual void    vf_88();                             // 0xcd0c00

    Unk_HkReferencedObject* m_shape;   // +0x10 referenced [V 0xcd095e, 0xcd0aa0]
};

// Graphics factory installed into the destruction world by sub_0912c90 (destruction.cpp, which
// writes the vtable vt_014f5b98 directly).  vtable 0x14f5b98 (address point +0x10), 13 slots.
class Unk_14f5b98 : public Unk_HkReferencedObject
{
public:
    virtual ~Unk_14f5b98();                              // 0xcd0970 / D0 0xcd0980
    virtual void    vf_20();                             // 0xcd09c0
    virtual void    vf_28();                             // 0xcd09d0
    virtual int32_t vf_30();                             // 0xcd09e0
    virtual havokGraphicsShape* vf_38(const havokGraphicsShape* const* shapes, const Unk_HkQTransform* xfs,
                                      int32_t count);    // 0xcd03d0
    virtual havokGraphicsBody*  vf_40(Unk_HkReferencedObject* shape);   // 0xcd0430
    virtual void    vf_48();                             // 0xcd04a0
    virtual void    vf_50();                             // 0xcd04b0
    virtual void    vf_58();                             // 0xcd09f0
    virtual void    vf_60();                             // 0xcd0a00
};

// Havok array (data, size, capacityAndFlags; bit 31 of capacityAndFlags = storage not owned) with the
// destructor the library inlines: element destructors from the last to the first, size cleared, the
// storage returned to g_1c06680 when owned, then the array reset to empty/not-owned.
// [V 0x8db60b..0x8db683, 0x8f9ab7..0x8f9ae1]
template <class T>
struct Unk_HkArray
{
    T*      m_data;               // +0x00
    int32_t m_size;               // +0x08
    int32_t m_capacityAndFlags;   // +0x0c

    ~Unk_HkArray()
    {
        T* data = m_data;                     // read once: element destructors may not reload it
        for (int32_t i = m_size - 1; i >= 0; --i)
            data[i].~T();
        m_size = 0;
        if (m_capacityAndFlags >= 0)
            g_1c06680.m_vptr->vf_28(&g_1c06680, m_data,
                                    (m_capacityAndFlags & 0x3fffffff) * (int32_t)sizeof(T));
        m_data = NULL;
        m_capacityAndFlags = (int32_t)0x80000000;
    }
};

// String pointer whose destructor is the library function sub_0e1dda0 (frees the string when bit 0
// of the pointer marks it owned) [V 0xe1dda0].
struct Unk_HkStringPtr
{
    uintptr_t m_stringAndFlag;    // +0x00
    ~Unk_HkStringPtr() { sub_0e1dda0(this); }
};

// Reference-counted pointer: removeReference when set, then cleared [V 0x8db630..0x8db63d].
struct Unk_HkRefPtr
{
    Unk_HkReferencedObject* m_pnt;   // +0x00
    ~Unk_HkRefPtr()
    {
        if (m_pnt)
            m_pnt->sub_0e26d90();
        m_pnt = NULL;
    }
};

// Library class with vtable 0x14e7ba0 (slots: destructor, deleting destructor, then the base's).
// Built by havok-data.cpp (NewDataProperty(32, vt_014e7ba0)) and by Havok code at 0xe3b5c0 ff;
// its inline destructors were emitted in havok-data.cpp.  Size 0x20.
struct Unk_14e7ba0_Elem { uint8_t pad[0x10]; };   // INFERRED: POD, 16 bytes (shl 4) [V 0x8f9ad0]
class Unk_14e7ba0 : public Unk_HkReferencedObject
{
public:
    virtual ~Unk_14e7ba0();
    Unk_HkArray<Unk_14e7ba0_Elem> m_array;     // +0x10
};

// Library class with vtable 0x14e73d8 (slots: complete destructor thunk, deleting destructor, then
// the base's).  jointed-body.cpp stores this vtable; the destructors were emitted there.  Size 0x78.
// Element sizes come from the byte counts freed [V 0x8db5f0..0x8db829].
struct Unk_14e73d8_RefElem  { Unk_HkRefPtr    m_ref;  uint8_t pad_08[8]; };   // 16 bytes
struct Unk_14e73d8_NameElem { Unk_HkStringPtr m_name; uint8_t pad_08[8]; };   // 16 bytes
struct Unk_14e73d8_Elem30   { uint8_t pad[0x30]; };                           // POD, 48 bytes
class Unk_14e73d8 : public Unk_HkReferencedObject
{
public:
    virtual ~Unk_14e73d8();
    Unk_HkStringPtr                   m_name;      // +0x10
    Unk_HkArray<int16_t>              m_array18;   // +0x18  INFERRED: 2-byte POD elements
    Unk_HkArray<Unk_14e73d8_NameElem> m_array28;   // +0x28
    Unk_HkArray<Unk_14e73d8_Elem30>   m_array38;   // +0x38
    Unk_HkArray<int32_t>              m_array48;   // +0x48  INFERRED: 4-byte POD elements
    Unk_HkArray<Unk_HkStringPtr>      m_array58;   // +0x58
    Unk_HkArray<Unk_14e73d8_RefElem>  m_array68;   // +0x68
};
// vtable of havokGraphicsShape (address point +2 slots); TU 1581 takes its address directly
// (lea 0x14f5a98; add 0x10 at 0xcd0270).
extern void* vt_014f5a98[];

// ---- end opus-fin-1 ----

#endif // UNK_NDPHYS_H
