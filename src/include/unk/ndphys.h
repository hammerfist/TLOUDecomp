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
    virtual ~Unk_HkReferencedObject();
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

class Unk_HkFilterIface1     // +0x10: slots D1, D0, collidable pair
{
public:
    virtual ~Unk_HkFilterIface1();
    virtual Unk_HkBool vf_28(const Unk_HkCollidable& a, const Unk_HkCollidable& b) = 0;
};

class Unk_HkFilterIface2     // +0x18: three slots, then D1, D0
{
public:
    virtual void vf_30() = 0;
    virtual void vf_38() = 0;
    virtual void vf_40() = 0;
    virtual ~Unk_HkFilterIface2();
};

class Unk_HkFilterIface3     // +0x20: one slot, then D1, D0
{
public:
    virtual void vf_48() = 0;
    virtual ~Unk_HkFilterIface3();
};

class Unk_HkFilterIface4     // +0x28: D1, D0, one slot
{
public:
    virtual ~Unk_HkFilterIface4();
    virtual void vf_50() = 0;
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
    virtual void vf_30();                   // 0xa6d780
    virtual void vf_38();                   // 0xa6d610
    virtual void vf_40();                   // 0xf38230
    virtual void vf_48();                   // 0xa6d960
    virtual void vf_50();                   // 0xa6da60
    virtual int32_t vf_58();                // slot 11 [I return type]

    void sub_0a6db20(int32_t a, int32_t b);    // called with (-1, -1) first [I: reset all pairs]
    void sub_0a6db90(int32_t layerA, int32_t layerB);   // per layer pair [I]
    void sub_0a6dbc0(uint32_t layerBitsA, uint32_t layerBitsB);   // per layer bit set [I]

    uint8_t pad_30[0x248 - 0x30];
};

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

#endif // UNK_NDPHYS_H
