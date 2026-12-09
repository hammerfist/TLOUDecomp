// nd-phys-script-funcs.cpp
//
// TU 991, 39 functions, 0x00969e60 .. 0x0096d7e4.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/script/nd-phys-script-funcs.cpp
//
// Physics script natives: per-body velocity / damping / friction / impulses on a
// game object's collision (the composite at object +0x210, one 0x120-byte body
// record per rigid body), plus the double-buffered ray / sphere cast queue used by
// kick-raycast / kick-spherecast and the wait-raycast-* readers.
//
// Error messages go through the iterator's error printf (sub_08118f0, a real call
// in this TU).  The actor / joint names in those messages are an empty string in
// the image (debug names compiled out); they are written as "".
//
// Names: the $script:: names and DcWaitRaycast* are DB names (registration
// strings / assert function strings); "pJob->IsValid()" is the only member name
// evidence.  Everything else stays sub_ / Unk_.
#include "unk/gamelib-script.h"
#include "unk/memory.h"   // Unk_SpinLock, Unk_SpinLockAcquire / Release

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/script/nd-phys-script-funcs.cpp";

inline void* operator new(size_t, void* p) noexcept { return p; }

void* sub_0c81270(uint64_t size, const Unk_AllocContext* context, uint32_t align);   // TU 1515 operator new (size, context, align)

// ---------------------------------------------------------------------------
// Collision of a game object (object +0x210).  Original type UNRESOLVED.
// ---------------------------------------------------------------------------
struct Unk_PhysComposite
{
    U8     pad_00[0x10];
    U32    m_numBodies;   // +0x10 [V] number of body records
    U8     pad_14[0x18];
    U32    m_numGadgets;  // +0x2c [V] entry 0 is skipped by the gadgetry natives
    U8     pad_30[0x18];
    U8*    m_pBodies;     // +0x48 [V] array of 0x120-byte body records (RigidBody)
    U8     pad_50[0x28];
    void** m_ppGadgets;   // +0x78 [V] may be NULL
};

// Body record (0x120 bytes, RigidBody of bound-frame.h).  Fields used here [V]:
//   +0x40 Havok body (+0xcc friction, +0x21a / +0x21b packed max velocities)
//   +0xa4 linear damping, +0xa8 angular damping (float)
//   +0xac flags; 0x30000 both set = physics driven [I]
static inline U8* Unk_BodyRaw(const RigidBody* b) { return (U8*)b; }
static inline U8* Unk_BodyHk(const RigidBody* b) { return *(U8**)(Unk_BodyRaw(b) + 0x40); }
static inline RigidBody* Unk_BodyAt(const Unk_PhysComposite* c, U32 i)
{
    return (RigidBody*)(c->m_pBodies + (U64)i * 0x120);
}
static inline Unk_PhysComposite* Unk_Composite(Process* obj)
{
    return *(Unk_PhysComposite**)((U8*)obj + 0x210);
}
static inline BoundFrame* Unk_ObjFrame(Process* obj)
{
    return (BoundFrame*)((U8*)obj + 0xd0);
}
// Virtual slot +0x388 of the game object: its single special body, or NULL.
// Called through the raw slot because the Process vtable in process.h stops at
// +0x178.  INFERRED role.
static inline RigidBody* Unk_SpecialBody(Process* obj)
{
    typedef RigidBody* (*Fn)(Process*);
    return (*(Fn*)(*(U8**)obj + 0x388))(obj);
}

// Vector loaded from a float[3]: the image fills w with y (vinsertps).  [V]
static inline __m128 Unk_LoadVec3(const float* p)
{
    return _mm_setr_ps(p[0], p[1], p[2], p[1]);   // INFERRED: the w lane is never used
}
// a x b through yzx shuffles: yzx(a * yzx(b) - yzx(a) * b).
static inline __m128 Unk_Cross(__m128 a, __m128 b)
{
    __m128 t = _mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(_mm_permute_ps(a, 9), b));
    return _mm_permute_ps(t, 9);
}

// ---------------------------------------------------------------------------
// Callees outside this TU (roles from their use here; signatures provisional).
// ---------------------------------------------------------------------------
// gamelib/ndphys world (TU 919)
void sub_08e3df0();                          // world write lock [I]
void sub_08e40f0();                          // world write unlock [I]
void sub_08e4290(const Unk_Vec4* pGravity);  // set gravity
void sub_08e4320();                          // world read lock [I]
void sub_08e43c0();                          // world read unlock [I]
// gamelib/ndphys/rigid-body.cpp (TU 935)
U32      sub_0907c70(const RigidBody* b);                                  // joint id of the body [I]
void     sub_0909570(RigidBody* b, float linDamping, float angDamping);
void     sub_0909670(RigidBody* b, I32 layer);
Unk_Vec4 sub_0909ab0(const RigidBody* b);                                  // angular velocity
Unk_Vec4 sub_0909b20(const RigidBody* b);                                  // linear velocity
void     sub_0909b90(RigidBody* b, const Unk_Vec4* pLin, const Unk_Vec4* pAng);
void     sub_090b4b0(RigidBody* b, const Locator* pLoc);
void     sub_090c2c0(RigidBody* b, const Unk_Vec4* pPoint, const Unk_Vec4* pImpulse);
void     sub_090c780(RigidBody* b, const Unk_Vec4* pPos, const Unk_Vec4* pA, const Unk_Vec4* pB, bool flag);
// composite collision (TU 939)
void sub_091dd60(Unk_PhysComposite* c, I32 layer);
I32  sub_091e340(Unk_PhysComposite* c, StringId32 joint);                 // body index, -1 when none
void sub_0921b50(Unk_PhysComposite* c, const Unk_Vec4* pPos, const Unk_Vec4* pA, const Unk_Vec4* pB, bool flag);
I32  sub_09227d0(Unk_PhysComposite* c, I32 jointIndex);                   // body index, -1 when none
I32  sub_09228b0(Unk_PhysComposite* c, const Unk_Vec4* pPoint);           // body index near a point, -1 when none
// misc
struct Unk_PointImpulse;
bool     sub_09477b0(RigidBody* b, const Unk_PointImpulse* p);           // TU 963: true when handled
Unk_Vec4 sub_0a6cc10(const RigidBody* b);                                 // TU 1198: centre of mass [I]
void     sub_0e34c00(U8* pDst, const float* pValue);                      // TU 1941: pack a float into one byte [I]
void     sub_0f6b5d0(void* pHkBody, float friction);                      // TU 2236
void     sub_08d4830(void* pGadget, I32 mode);                            // TU 915
void     sub_0935510(U32 id);                                             // TU 955
void     sub_07bfbe0(void* pObj, I32 a, U32 id, float f);                 // TU 801
void     sub_07c0020(void* pObj);                                         // TU 801
void     sub_0bcbaa0(float* pField, const float* pDefault);
void     sub_0bca690(StringId32 owner, float* pField, const float* pValue, int priority, const int* pArg, float f);
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);   // tu_1205.cpp send now
Unk_Vec4 sub_0c6e230(const Unk_Vec4 &a, const Unk_Vec4 &b, bool keepA);
extern float g_15209b4;   // water plane height setting [I]

// ---------------------------------------------------------------------------
// Collision cast jobs (TU 958; ray jobs have (+0x44 & 0x70000) == 0x10000).
// Type names UNRESOLVED; 'pJob' [N] from the assert text.
// ---------------------------------------------------------------------------
class Unk_CastJob
{
public:
    virtual void vf_00();
    virtual void vf_08();
    virtual void vf_10();
    virtual void vf_18();
    virtual void vf_20();
    virtual void vf_28();
    virtual void vf_30(U32 time, I32 a, I32 b, const Unk_Color* pHitColor, const Unk_Color* pMissColor);   // debug draw [I]

    U8  pad_08[0x3c];
    U32 field_44;   // +0x44 [V] job kind in bits 16..18
};

// {handle record, process id} of the object the cast ignores.
struct Unk_CastIgnore
{
    Unk_ProcessHandleRec* m_rec;
    U32                   m_pid;
};

// Hit object (sret).  INFERRED size.
struct Unk_CastHitObject
{
    Unk_ProcessHandleRec* m_rec;     // +0x00 [V]
    U32                   m_pid;     // +0x08 [V]
    U32                   pad_0c;
    RigidBody*            m_pBody;   // +0x10 [V]
    U64                   field_18;
};

void sub_0927c10(Unk_CastJob* job);   // TU 948 [I] release
void sub_0927f80(Unk_CastJob* job);   // TU 948 [I] wait for completion
// ray job
void              sub_0935bc0(Unk_CastJob* job);   // constructor [I]
void              sub_0935c70(Unk_CastJob* job, I32 a1, I32 a2, I32 a3, I32 a4, I32 a5, I32 a6);
void              sub_0935e50(Unk_CastJob* job, const char* file, I32 line, const char* func, I32 a4);   // kick [I]
bool              sub_0935fa0(Unk_CastJob* job);   // IsValid [N assert text]
void              sub_0935fd0(Unk_CastJob* job, I32 i, const Unk_Vec4* pFrom, const Unk_Vec4* pTo);
void              sub_0936310(Unk_CastJob* job, I32 i, U64 mask, U32 layers, const Unk_CastIgnore* pIgnore);
Unk_Vec4          sub_09366b0(Unk_CastJob* job, I32 i);
Unk_Vec4          sub_09366d0(Unk_CastJob* job, I32 i);
bool              sub_0936800(Unk_CastJob* job, I32 i, I32 j);   // hit
Unk_Vec4          sub_0936870(Unk_CastJob* job, I32 i, I32 j);   // hit t in x [I]
U64               sub_0936970(Unk_CastJob* job, I32 i, I32 j);   // hit surface bits [I]
Unk_Vec4          sub_0936a50(Unk_CastJob* job, I32 i, I32 j);   // hit point
Unk_Vec4          sub_0936ab0(Unk_CastJob* job, I32 i, I32 j);   // hit normal
Unk_CastHitObject sub_0936bc0(Unk_CastJob* job, I32 i, I32 j);
// sphere job
void              sub_0936f00(Unk_CastJob* job);   // constructor [I]
void              sub_0936fc0(Unk_CastJob* job, I32 a1, I32 a2, I32 a3, I32 a4, I32 a5, I32 a6);
void              sub_09370e0(Unk_CastJob* job, const char* file, I32 line, const char* func, I32 a4);
bool              sub_0937210(Unk_CastJob* job);   // IsValid [N assert text]
void              sub_0937240(Unk_CastJob* job, I32 i, const Unk_Vec4* pFrom, const Unk_Vec4* pTo);
void              sub_09372b0(Unk_CastJob* job, I32 i, float radius);
void              sub_09373f0(Unk_CastJob* job, I32 i, U64 mask, U32 layers, const Unk_CastIgnore* pIgnore);
Unk_Vec4          sub_09376d0(Unk_CastJob* job, I32 i);
Unk_Vec4          sub_09376f0(Unk_CastJob* job, I32 i);
bool              sub_0937810(Unk_CastJob* job, I32 i, I32 j);
Unk_Vec4          sub_0937970(Unk_CastJob* job, I32 i, I32 j);
Unk_Vec4          sub_0937a60(Unk_CastJob* job, I32 i, I32 j);
Unk_Vec4          sub_0937ab0(Unk_CastJob* job, I32 i, I32 j);
Unk_CastHitObject sub_0937b40(Unk_CastJob* job, I32 i, I32 j);
U64               sub_0937ba0(Unk_CastJob* job, I32 i, I32 j);
// water (TU 804)
void* sub_07c4000();
bool  sub_07c4330(void* pWater, const Unk_Vec4* pA, const Unk_Vec4* pB);

// Queued cast: 0x150 bytes from the frame allocator (context 0xc).
// vtable 0x14e92d0 (both slots pure).
class Unk_CastRequest
{
public:
    virtual Unk_CastJob* GetJob() = 0;   // +0x00
    virtual void         vf_08() = 0;    // +0x08 called on the retired buffer by sub_096b7d0

    BoundFrame m_frame;   // +0x10 [V] copy of the start frame
    U32        m_flags;   // +0x70 [V] kick flags (sphere casts only; 0x100 = also test water)
};

// vtable 0x14e92b0
class Unk_RayCastRequest : public Unk_CastRequest
{
public:
    Unk_RayCastRequest() { sub_0935bc0(Job()); }
    Unk_CastJob* Job() { return (Unk_CastJob*)m_job; }
    virtual Unk_CastJob* GetJob();
    virtual void         vf_08();

    alignas(16) U8 m_job[0xd0];   // +0x80
};

// vtable 0x14e92f0
class Unk_SphereCastRequest : public Unk_CastRequest
{
public:
    Unk_SphereCastRequest(U32 flags)
    {
        sub_0936f00(Job());
        m_flags = flags;
    }
    Unk_CastJob* Job() { return (Unk_CastJob*)m_job; }
    virtual Unk_CastJob* GetJob();
    virtual void         vf_08();

    alignas(16) U8 m_job[0xd0];   // +0x80
};

// Registration records (bss 0x16e32c8 + 0x18*i, then 0x16e4190 + 0x18*i).
extern Unk_ScriptNativeRecord g_16e32c8, g_16e32e0, g_16e32f8, g_16e3310, g_16e3328, g_16e3340,
    g_16e3358, g_16e3370, g_16e3388, g_16e33a0, g_16e33b8, g_16e33d0, g_16e33e8, g_16e3400,
    g_16e3418, g_16e3430, g_16e3448, g_16e3460, g_16e3478, g_16e3490, g_16e34a8, g_16e34c0;
extern Unk_ScriptNativeRecord g_16e4190, g_16e41a8, g_16e41c0, g_16e41d8, g_16e41f0, g_16e4208,
    g_16e4220, g_16e4238, g_16e4250;

// $script::set-physics-gravity
// @func 0x00969e60
// The float argument is read and ignored (as compiled).
Unk_ScriptValue sub_0969e60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const float* p = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    it.NextFloat(0.0f, g_1520714);
    if (p) {
        Unk_Vec4 g(Unk_LoadVec3(p));
        sub_08e4290(&g);
    }
    return Unk_SV(0);
}

RigidBody* sub_0969ff0(ScriptArgIterator* it, Process* obj, StringId32 joint, const char* nativeName);

// $script::set-collision-layer
// @func 0x00969f10
Unk_ScriptValue sub_0969f10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    I32 layer = it.sub_0811f60(g_1520710, g_1520714);
    if (obj && layer < 0x18) {
        StringId32 joint = it.sub_0811a90(0, g_1520714);
        Unk_PhysComposite* c;
        if (joint == 0 && (c = Unk_Composite(obj)) != NULL) {
            sub_091dd60(c, layer);
        } else {
            RigidBody* b = sub_0969ff0(&it, obj, joint, "set-collision-layer");
            if (b)
                sub_0909670(b, layer);
        }
    }
    return Unk_SV(0);
}

// @func 0x00969ff0
// Body of an object: the special body (slot +0x388) if any, else the body at
// `joint`, else the only body.  Reports through the native's iterator.
RigidBody* sub_0969ff0(ScriptArgIterator* it, Process* obj, StringId32 joint, const char* nativeName)
{
    if (obj == NULL)
        return NULL;
    RigidBody* b = Unk_SpecialBody(obj);
    if (b)
        return b;
    Unk_PhysComposite* c = Unk_Composite(obj);
    if (c) {
        if (joint) {
            I32 i = sub_091e340(c, joint);
            if (i == -1) {
                it->sub_08118f0("%s: No collision for actor %s at joint %s\n", nativeName, "", "");
                return NULL;
            }
            b = Unk_BodyAt(c, (U32)i);
            if (b)
                return b;
        } else {
            U32 n = c->m_numBodies;
            if (n == 1) {
                b = (RigidBody*)c->m_pBodies;
                if (b)
                    return b;
            } else if (n >= 2) {
                it->sub_08118f0("%s: Actor %s has more than 1 rigid body. You need to specify the joint\n",
                                nativeName, "");
                return NULL;
            }
        }
    }
    it->sub_08118f0("%s: Object %s has no collision\n", nativeName, "");
    return NULL;
}

// $script::set-body-locator
// @func 0x0096a0e0
Unk_ScriptValue sub_096a0e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    StringId32 joint = it.sub_0811a90(0, g_1520714);
    RigidBody* b = sub_0969ff0(&it, obj, joint, "set-body-locator");
    if (b) {
        if ((*(U32*)(Unk_BodyRaw(b) + 0xac) & 0x30000) == 0x30000) {
            Locator l = pFrame->GetLocatorWs();
            sub_090b4b0(b, &l);
        } else {
            it.sub_08118f0("set-body-locator has no effect if body is not physics driven (object %s, joint %s)\n",
                           obj->vf_30(), joint ? "" : "<none>");
        }
    }
    return Unk_SV(0);
}

// $script::get-body-lin-velocity
// @func 0x0096a1f0
// Returns a new vector (allocator context 0xb), NULL without a body.
Unk_ScriptValue sub_096a1f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 joint = it.sub_0811a90(0, g_1520714);
    RigidBody* b = sub_0969ff0(&it, obj, joint, "get-body-lin-velocity");
    Unk_Vec4* r = NULL;
    if (b) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0xb;
        Unk_Vec4* v = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
        v->m = _mm_setzero_ps();
        if (it.sub_0811990(v)) {
            *v = sub_0909b20(b);
            r = v;
        }
    }
    return Unk_SVPtr(r);
}

// $script::get-body-ang-velocity
// @func 0x0096a2e0
Unk_ScriptValue sub_096a2e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 joint = it.sub_0811a90(0, g_1520714);
    RigidBody* b = sub_0969ff0(&it, obj, joint, "get-body-ang-velocity");
    Unk_Vec4* r = NULL;
    if (b) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0xb;
        Unk_Vec4* v = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
        v->m = _mm_setzero_ps();
        if (it.sub_0811990(v)) {
            *v = sub_0909ab0(b);
            r = v;
        }
    }
    return Unk_SVPtr(r);
}

// $script::set-body-velocity
// @func 0x0096a3d0
// Without a joint, every body of the object.  Both vectors are dereferenced
// before any check (as compiled).
Unk_ScriptValue sub_096a3d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    Unk_Vec4 lin = *(const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    Unk_Vec4 ang = *(const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    StringId32 joint = it.sub_0811a90(0, g_1520714);
    if (obj) {
        Unk_PhysComposite* c;
        if (joint == 0 && (c = Unk_Composite(obj)) != NULL) {
            for (U32 i = 0; i < c->m_numBodies; ++i)
                sub_0909b90(Unk_BodyAt(c, i), &lin, &ang);
        } else {
            RigidBody* b = sub_0969ff0(&it, obj, joint, "set-body-velocity");
            if (b)
                sub_0909b90(b, &lin, &ang);
        }
    }
    return Unk_SV(0);
}

// $script::set-body-max-velocity
// @func 0x0096a500
// Linear / angular maximum (default 100000) packed into Havok body +0x21a /
// +0x21b.  Bug kept: the object is not checked for NULL before reading its
// collision when no joint is given.
Unk_ScriptValue sub_096a500(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    float maxLin = it.NextFloat(100000.0f, g_1520714);
    float maxAng = it.NextFloat(100000.0f, g_1520714);
    StringId32 joint = it.sub_0811a90(0, g_1520714);
    float tmp;
    sub_08e3df0();
    Unk_PhysComposite* c;
    if (joint == 0 && (c = Unk_Composite(obj)) != NULL) {
        for (U32 i = 0; i < c->m_numBodies; ++i) {
            tmp = maxLin;
            sub_0e34c00(Unk_BodyHk(Unk_BodyAt(c, i)) + 0x21a, &tmp);
            tmp = maxAng;
            sub_0e34c00(Unk_BodyHk(Unk_BodyAt(c, i)) + 0x21b, &tmp);
        }
    } else {
        RigidBody* b = sub_0969ff0(&it, obj, joint, "set-body-max-velocity");
        if (b) {
            tmp = maxLin;
            sub_0e34c00(Unk_BodyHk(b) + 0x21a, &tmp);
            tmp = maxAng;
            sub_0e34c00(Unk_BodyHk(b) + 0x21b, &tmp);
        }
    }
    sub_08e40f0();
    return Unk_SV(0);
}

// $script::get-body-point-velocity
// @func 0x0096a6a0
// lin + ang x (p - com), in a new vector (allocator context 0xb).
Unk_ScriptValue sub_096a6a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    Unk_Vec4 p = *(const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    StringId32 joint = it.sub_0811a90(0, g_1520714);
    RigidBody* b = sub_0969ff0(&it, obj, joint, "get-body-point-velocity");
    Unk_Vec4* r = NULL;
    if (b) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0xb;
        Unk_Vec4* v = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
        v->m = _mm_setzero_ps();
        if (it.sub_0811990(v)) {
            Unk_Vec4 com = sub_0a6cc10(b);
            Unk_Vec4 lin = sub_0909b20(b);
            Unk_Vec4 ang = sub_0909ab0(b);
            v->m = _mm_add_ps(Unk_Cross(ang.m, _mm_sub_ps(p.m, com.m)), lin.m);
            r = v;
        }
    }
    return Unk_SVPtr(r);
}

// $script::get-body-linear-damping
// @func 0x0096a800
Unk_ScriptValue sub_096a800(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 joint = it.sub_0811a90(0, g_1520714);
    RigidBody* b = sub_0969ff0(&it, obj, joint, "get-body-linear-damping");
    U32 bits = 0;
    if (b)
        bits = *(U32*)(Unk_BodyRaw(b) + 0xa4);
    return Unk_SV(bits);
}

// $script::get-body-angular-damping
// @func 0x0096a8a0
Unk_ScriptValue sub_096a8a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 joint = it.sub_0811a90(0, g_1520714);
    RigidBody* b = sub_0969ff0(&it, obj, joint, "get-body-angular-damping");
    U32 bits = 0;
    if (b)
        bits = *(U32*)(Unk_BodyRaw(b) + 0xa8);
    return Unk_SV(bits);
}

// $script::set-body-damping
// @func 0x0096a940
Unk_ScriptValue sub_096a940(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    float lin = it.NextFloat(1.0f, g_1520714);
    float ang = it.NextFloat(1.0f, g_1520714);
    StringId32 joint = it.sub_0811a90(0, g_1520714);
    if (obj) {
        Unk_PhysComposite* c;
        if (joint == 0 && (c = Unk_Composite(obj)) != NULL) {
            for (U32 i = 0; i < c->m_numBodies; ++i)
                sub_0909570(Unk_BodyAt(c, i), lin, ang);
        } else {
            RigidBody* b = sub_0969ff0(&it, obj, joint, "set-body-damping");
            if (b)
                sub_0909570(b, lin, ang);
        }
    }
    return Unk_SV(0);
}

// $script::get-body-friction
// @func 0x0096aa60
Unk_ScriptValue sub_096aa60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 joint = it.sub_0811a90(0, g_1520714);
    RigidBody* b = sub_0969ff0(&it, obj, joint, "get-body-friction");
    U32 bits = 0;
    if (b) {
        sub_08e4320();
        bits = *(U32*)(Unk_BodyHk(b) + 0xcc);
        sub_08e43c0();
    }
    return Unk_SV(bits);
}

// $script::set-body-friction
// @func 0x0096ab10
Unk_ScriptValue sub_096ab10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    float friction = it.NextFloat(0.5f, g_1520714);
    StringId32 joint = it.sub_0811a90(0, g_1520714);
    if (obj) {
        sub_08e3df0();
        Unk_PhysComposite* c;
        if (joint == 0 && (c = Unk_Composite(obj)) != NULL) {
            for (U32 i = 0; i < c->m_numBodies; ++i)
                sub_0f6b5d0(Unk_BodyHk(Unk_BodyAt(c, i)), friction);
        } else {
            RigidBody* b = sub_0969ff0(&it, obj, joint, "set-body-friction");
            if (b)
                sub_0f6b5d0(Unk_BodyHk(b), friction);
        }
        sub_08e40f0();
    }
    return Unk_SV(0);
}

// Point impulse request passed to sub_09477b0 (0x80 bytes).  INFERRED layout.
struct Unk_PointImpulse
{
    Unk_Vec4 m_point;      // +0x00
    Unk_Vec4 m_dir;        // +0x10
    Unk_Vec4 m_impulse;    // +0x20 splat
    Unk_Vec4 m_impulse2;   // +0x30 splat (second impulse, or the first when negative)
    Unk_Vec4 m_extra;      // +0x40 splat
    U8       pad_50[0x20]; // +0x50 zero
    U32      field_70;     // +0x70 zero
    U32      pad_74;
    U64      field_78;     // +0x78 zero
};

// $script::apply-point-impulse
// @func 0x0096ac20
// Arguments: object, joint, point, direction (normalised without a zero
// check), impulse, impulse2, space (default: object space 0x75ad8b31 without a
// joint, joint space 0xb726ce12 with one), extra.
Unk_ScriptValue sub_096ac20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 5);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    if (obj == NULL)
        return Unk_SV(0);
    StringId32 joint = it.sub_0811a90(0, g_1520714);
    Unk_Vec4 pt = *(const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    __m128 dir = ((const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714))->m;
    dir = _mm_mul_ps(dir, UnkV_RsqrtNR(UnkV_Dot3(dir, dir)));
    float impulse = it.NextFloat(0.0f, g_1520714);
    float impulse2 = it.NextFloat(0.0f, g_1520714);
    StringId32 space = joint ? 0xb726ce12 : 0x75ad8b31;
    StringId32 s = it.sub_0811a90(space, g_1520714);
    if (s)
        space = s;
    float extra = it.NextFloat(0.0f, g_1520714);

    if (space == 0x75ad8b31) {
        Locator l = Unk_ObjFrame(obj)->GetLocatorWs();
        pt.m = _mm_add_ps(UnkQ_Rotate(l.m_rot.m, pt.m), l.m_pos.m);
        dir = UnkQ_Rotate(l.m_rot.m, dir);
    }

    RigidBody* b = NULL;
    if (Unk_SpecialBody(obj)) {
        b = Unk_SpecialBody(obj);
    } else {
        Unk_PhysComposite* c = Unk_Composite(obj);
        if (joint) {
            if (c) {
                I32 ji = sub_07e00e0(obj, joint);
                if (ji < 0) {
                    it.sub_08118f0("apply-point-impulse: invalid joint %s\n", "");
                    return Unk_SV(0);
                }
                I32 bi = sub_09227d0(Unk_Composite(obj), ji);
                if (bi != -1)
                    b = Unk_BodyAt(Unk_Composite(obj), (U32)bi);
                if (space == 0xb726ce12) {
                    const Locator* jl = sub_09f6a80((U8*)sub_07dea90(obj) + 0x28, ji);
                    pt.m = _mm_add_ps(UnkQ_Rotate(jl->m_rot.m, pt.m), jl->m_pos.m);
                    dir = UnkQ_Rotate(jl->m_rot.m, dir);
                }
            }
        } else if (c) {
            I32 bi = sub_09228b0(c, &pt);
            if (bi != -1)
                b = Unk_BodyAt(Unk_Composite(obj), (U32)bi);
        }
    }

    if (b == NULL) {
        it.sub_08118f0("apply-point-impulse: no valid rigid body at joint %s\n", "");
        return Unk_SV(0);
    }

    __m128 vImpulse = _mm_set1_ps(impulse);
    Unk_PointImpulse req;
    req.m_point = pt;
    req.m_dir.m = dir;
    req.m_impulse.m = vImpulse;
    req.m_impulse2.m = _mm_set1_ps(impulse2 < 0.0f ? impulse : impulse2);
    req.m_extra.m = _mm_set1_ps(extra);
    __builtin_memset(req.pad_50, 0, sizeof(req.pad_50));
    req.field_70 = 0;
    req.field_78 = 0;
    if (!sub_09477b0(b, &req)) {
        Unk_Vec4 imp(_mm_mul_ps(dir, vImpulse));
        sub_090c2c0(b, &pt, &imp);
    }
    return Unk_SV(0);
}

// $script::apply-explosion-impulse
// @func 0x0096b120
Unk_ScriptValue sub_096b120(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    const float* p = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    float a = it.NextFloat(0.0f, g_1520714);
    float bf = it.NextFloat(0.0f, g_1520714);
    if (obj) {
        RigidBody* b = Unk_SpecialBody(obj);
        if (b) {
            Unk_Vec4 pos(Unk_LoadVec3(p)), va(_mm_set1_ps(a)), vb(_mm_set1_ps(bf));
            sub_090c780(b, &pos, &va, &vb, true);
        } else if (Unk_PhysComposite* c = Unk_Composite(obj)) {
            Unk_Vec4 pos(Unk_LoadVec3(p)), va(_mm_set1_ps(a)), vb(_mm_set1_ps(bf));
            sub_0921b50(c, &pos, &va, &vb, true);
        } else {
            it.sub_08118f0("apply-explosion-impulse: Object %s has no collision\n", obj->vf_30());
        }
    }
    return Unk_SV(0);
}

// $script::set-body-buoyancy-multiplier
// @func 0x0096b2e0
// Sends message 0x7c8fdbfd to the object with (multiplier: float, joint: string id).
Unk_ScriptValue sub_096b2e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    float mult = it.NextFloat(1.0f, g_1520714);
    StringId32 joint = it.sub_0811a90(0, g_1520714);
    if (obj) {
        Unk_BoxedValue p0, p1, p2, p3, r;
        *(float*)&p0.m_value = mult;   // only the low dword is written [V]
        p0.m_type = 6;                 // INFERRED: float
        *(U32*)&p1.m_value = joint;
        p1.m_type = 3;                 // string id
        p2.m_value = 0;
        p2.m_type = 0;
        p3.m_value = 0;
        p3.m_type = 0;
        sub_0a71ca0(&r, NULL, 0, 0x7c8fdbfd, obj->m_pHandle, obj->field_8c, &p0, &p1, &p2, &p3);
    }
    return Unk_SV(0);
}

// $script::disable-gadgetry
// @func 0x0096b410
Unk_ScriptValue sub_096b410(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    if (obj) {
        Unk_PhysComposite* c = Unk_Composite(obj);
        if (c && c->m_numGadgets >= 2) {
            for (U32 i = 1; i < c->m_numGadgets; ++i)
                sub_08d4830(c->m_ppGadgets ? c->m_ppGadgets[i] : NULL, 0);
        }
    }
    return Unk_SV(0);
}

// $script::enable-gadgetry
// @func 0x0096b4c0
Unk_ScriptValue sub_096b4c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* obj = it.sub_0812890(g_1520710, g_1520714);
    if (obj) {
        Unk_PhysComposite* c = Unk_Composite(obj);
        if (c && c->m_numGadgets >= 2) {
            for (U32 i = 1; i < c->m_numGadgets; ++i)
                sub_08d4830(c->m_ppGadgets ? c->m_ppGadgets[i] : NULL, 2);
        }
    }
    return Unk_SV(0);
}

// $script::set-phys-fx-water-plane
// @func 0x0096b570
// Height (default FLT_MAX) as a priority-100 override of the setting g_15209b4.
Unk_ScriptValue sub_096b570(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float height = it.NextFloat(3.4028234663852886e+38f, g_1520714);
    float def = 3.4028234663852886e+38f;
    sub_0bcbaa0(&g_15209b4, &def);
    int arg = 0;
    sub_0bca690(0x063b8566, &g_15209b4, &height, 100, &arg, 1.0f);
    return Unk_SV(0);
}

// $script::force-update-bg-collision
// @func 0x0096b620
Unk_ScriptValue sub_096b620(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    sub_0935510(it.sub_0811a90(0, g_1520714));
    return Unk_SV(0);
}

// $script::enable-power-ragdoll
// @func 0x0096b680
Unk_ScriptValue sub_096b680(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    void* o = it.sub_0812940(g_1520710, g_1520714);
    U32 id = it.sub_0811a90(0, g_1520714);
    if (o)
        sub_07bfbe0(o, 0, id, 0.2f);
    return Unk_SV(0);
}

// $script::disable-power-ragdoll
// @func 0x0096b710
// The float argument (default 0.2) is read and ignored (as compiled).
Unk_ScriptValue sub_096b710(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    void* o = it.sub_0812940(g_1520710, g_1520714);
    it.NextFloat(0.2f, g_1520714);
    if (o)
        sub_07c0020(o);
    return Unk_SV(0);
}

// ---------------------------------------------------------------------------
// Cast queue: two buffers of 200 requests.  Kicks append to the current
// buffer; the wait-* natives read the other (previous frame's) buffer.
// ---------------------------------------------------------------------------
Unk_SpinLock     g_16e34e0;            // guards everything below
Unk_CastRequest* g_16e3500[2][200];    // requests per buffer
U32              g_16e4180[2];         // count per buffer
U32              g_16e4188;            // current buffer

struct Unk_CastQueueLock
{
    Unk_CastQueueLock() { Unk_SpinLockAcquire(&g_16e34e0.m_word); }
    ~Unk_CastQueueLock() { Unk_SpinLockRelease(&g_16e34e0.m_word); }
};

// @func 0x0096b7a0
// Reset: both buffers empty, lock released.  INFERRED role (init).
void sub_096b7a0()
{
    g_16e4188 = 0;
    g_16e4180[0] = 0;
    g_16e4180[1] = 0;
    __sync_lock_test_and_set(&g_16e34e0.m_word, (int64_t)0);
}

// @func 0x0096b7d0
// Frame flip: release the requests of the other buffer, make it current and empty.
void sub_096b7d0()
{
    U32 prev = 1 & ~g_16e4188;
    for (U32 i = 0; i < g_16e4180[prev]; ++i)
        g_16e3500[prev][i]->vf_08();
    g_16e4188 = 1 & ~g_16e4188;
    g_16e4180[g_16e4188] = 0;
}

// Collision filter from the kick flags (shared by both kicks).  INFERRED: the
// meaning of the individual bits is UNRESOLVED.
static inline U64 Unk_CastFilter(U32 flags, U32* pLayers)
{
    U32 layers = (flags & 0x40) << 3;
    if (flags & 0x80)
        layers += 0x100;
    *pLayers = layers;
    U64 m = (U64)(flags & 1) * 2;
    if (flags & 2)
        m += 0x100018;
    if (flags & 4)
        m |= 0xc0;
    m |= (U64)(((flags >> 2) & 4) + (flags & 8) * 4);
    if (flags & 0x20)
        m |= 0x78a00;
    return m;
}

// $script::kick-raycast
// @func 0x0096b850
// Returns the request index in the current buffer (0 on error).
Unk_ScriptValue sub_096b850(int argc, Unk_ScriptValue* argv, const void* self)
{
    Unk_CastQueueLock lock;
    ScriptArgIterator it(argc, argv, self, 2);
    BoundFrame* pFrom = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    BoundFrame* pTo = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    StringId32 ignoreId = it.NextStringId(g_1520710, g_1520714);
    U32 flags = (U32)it.sub_08119f0(0, g_1520714);
    Process* pIgnore = sub_07eaa10(ignoreId);
    U32 result = 0;
    if (g_16e4180[g_16e4188] == 200) {
        it.sub_08118f0("kick-raycast: too many col casts in one frame!\n");
    } else {
        Unk_AllocContext ctx;
        ctx.field_00 = 0xc;
        Unk_RayCastRequest* req = new (sub_0c81270(0x150, &ctx, 0x10)) Unk_RayCastRequest;
        if (req == NULL) {
            it.sub_08118f0("kick-raycast: double buffer memory overflow\n");
        } else {
            g_16e3500[g_16e4188][g_16e4180[g_16e4188]] = req;
            Unk_CastJob* job = req->Job();
            sub_0935c70(job, 1, 1, 0, 0x14, 0, 0);
            U32 layers;
            U64 mask = Unk_CastFilter(flags, &layers);
            Unk_CastIgnore ign;
            if (pIgnore) {
                ign.m_rec = pIgnore->m_pHandle;
                ign.m_pid = pIgnore->field_8c;
            } else {
                ign.m_rec = NULL;
                ign.m_pid = 0;
            }
            sub_0936310(job, 0, mask, layers, &ign);
            Unk_Vec4 from = pFrom->GetLocatorWs().m_pos;
            Unk_Vec4 to = pTo->GetLocatorWs().m_pos;
            sub_0935fd0(job, 0, &from, &to);
            req->m_frame = *pFrom;
            sub_0935e50(job, "", 0, "", 1);
            result = g_16e4180[g_16e4188]++;
        }
    }
    return Unk_SV(result);
}

// $script::kick-spherecast
// @func 0x0096bba0
Unk_ScriptValue sub_096bba0(int argc, Unk_ScriptValue* argv, const void* self)
{
    Unk_CastQueueLock lock;
    ScriptArgIterator it(argc, argv, self, 3);
    BoundFrame* pFrom = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    BoundFrame* pTo = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    float radius = it.NextFloat(0.0f, g_1520714);
    StringId32 ignoreId = it.NextStringId(g_1520710, g_1520714);
    U32 flags = (U32)it.sub_08119f0(0, g_1520714);
    Process* pIgnore = sub_07eaa10(ignoreId);
    U32 result = 0;
    if (g_16e4180[g_16e4188] == 200) {
        it.sub_08118f0("kick-spherecast: too many col casts in one frame!\n");
    } else {
        Unk_AllocContext ctx;
        ctx.field_00 = 0xc;
        Unk_SphereCastRequest* req = new (sub_0c81270(0x150, &ctx, 0x10)) Unk_SphereCastRequest(flags);
        if (req == NULL) {
            it.sub_08118f0("kick-spherecast: double buffer memory overflow\n");
        } else {
            g_16e3500[g_16e4188][g_16e4180[g_16e4188]] = req;
            Unk_CastJob* job = req->Job();
            sub_0936fc0(job, 1, 1, 0, 0x14, 0, 0);
            U32 layers;
            U64 mask = Unk_CastFilter(flags, &layers);
            sub_09372b0(job, 0, radius);
            Unk_CastIgnore ign;
            if (pIgnore) {
                ign.m_rec = pIgnore->m_pHandle;
                ign.m_pid = pIgnore->field_8c;
            } else {
                ign.m_rec = NULL;
                ign.m_pid = 0;
            }
            sub_09373f0(job, 0, mask, layers, &ign);
            Unk_Vec4 from = pFrom->GetLocatorWs().m_pos;
            Unk_Vec4 to = pTo->GetLocatorWs().m_pos;
            sub_0937240(job, 0, &from, &to);
            req->m_frame = *pFrom;
            sub_09370e0(job, "", 0, "", 1);
            result = g_16e4180[g_16e4188]++;
        }
    }
    return Unk_SV(result);
}

// Request `idx` of the previous buffer, or NULL (index checked against the
// count read before the index argument).
static inline Unk_CastRequest* Unk_PrevRequest(U32 cur, I32 idx)
{
    if (idx < 0 || (U32)idx >= g_16e4180[1 & ~cur])
        return NULL;
    return g_16e3500[1 & ~g_16e4188][idx];
}

static inline bool Unk_IsRayJob(Unk_CastRequest* req)
{
    return (req->GetJob()->field_44 & 0x70000) == 0x10000;
}

// $script::wait-raycast
// @func 0x0096bf20
// Hit (or end) frame of a finished cast, as a new BoundFrame (allocator context
// 0xb): on a hit, at the hit point, Z along the normal, X the start frame's Z
// projected onto the hit plane, bound to the hit body.
Unk_ScriptValue DcWaitRaycast(int argc, Unk_ScriptValue* argv, const void* self)
{
    Unk_CastQueueLock lock;
    ScriptArgIterator it(argc, argv, self, 1);
    U32 cur = g_16e4188;
    I32 idx = it.sub_08119f0(-1, g_1520714);
    Unk_CastRequest* req = Unk_PrevRequest(cur, idx);
    if (req == NULL) {
        it.sub_08118f0("wait-raycast: given bad index or no index or you didn't wait a frame to use the results or there was a pause.\n");
        return Unk_SVPtr(NULL);
    }
    sub_0927f80(req->GetJob());
    bool ray = Unk_IsRayJob(req);
    Unk_CastJob* job = req->GetJob();
    bool hit;
    Unk_Vec4 pos, normal;
    RigidBody* pBody = NULL;
    if (ray) {
        RECON_ASSERT(sub_0935fa0(job), "pJob->IsValid()", s_file, "DcWaitRaycast", 0x31c);
        hit = sub_0936800(job, 0, 0);
        if (hit) {
            pos = sub_0936a50(job, 0, 0);
            normal = sub_0936ab0(job, 0, 0);
            pBody = sub_0936bc0(job, 0, 0).m_pBody;
        }
    } else {
        RECON_ASSERT(sub_0937210(job), "pJob->IsValid()", s_file, "DcWaitRaycast", 0x328);
        hit = sub_0937810(job, 0, 0);
        if (hit) {
            pos = sub_0937a60(job, 0, 0);
            normal = sub_0937ab0(job, 0, 0);
            pBody = sub_0937b40(job, 0, 0).m_pBody;
        }
    }
    BoundFrame frame;
    if (hit) {
        frame.sub_0a7c000(pos);
        Locator l = req->m_frame.GetLocatorWs();
        // Z column of the start rotation (computed directly from the quaternion).
        __m128 q = l.m_rot.m;
        __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
        __m128 sq = _mm_mul_ps(q, q);
        __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
        __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
        __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
        __m128 col = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
        col = _mm_add_ps(_mm_add_ps(col, col), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
        __m128 t = _mm_sub_ps(col, _mm_mul_ps(normal.m, UnkV_Dot3(normal.m, col)));
        Unk_Vec4 tangent(UnkV_NormalizeOr(t, UnkV_Dot3(t, t), _mm_set_ss(1.0f)));
        Unk_Vec4 rot = sub_0c6e230(tangent, normal, true);
        frame.sub_0a7c0a0(rot);
        Unk_Binding bind(pBody);
        frame.sub_0a7c150(bind);
    } else {
        Locator l = req->m_frame.GetLocatorWs();
        Unk_Binding bind((const RigidBody*)NULL);
        BoundFrame end(l, bind);
        frame = end;
    }
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    BoundFrame* pResult = new (sub_0c81270(0x60, &ctx, 0x10)) BoundFrame(frame);
    it.sub_0811990(pResult);
    return Unk_SVPtr(pResult);
}

// $script::wait-raycast-t
// @func 0x0096c410
// Hit fraction, -1 without a hit, 0 on a bad index.
Unk_ScriptValue DcWaitRaycastT(int argc, Unk_ScriptValue* argv, const void* self)
{
    Unk_CastQueueLock lock;
    ScriptArgIterator it(argc, argv, self, 1);
    U32 cur = g_16e4188;
    I32 idx = it.sub_08119f0(-1, g_1520714);
    Unk_CastRequest* req = Unk_PrevRequest(cur, idx);
    float t;
    if (req == NULL) {
        it.sub_08118f0("wait-raycast-t: given bad index or no index or you didn't wait a frame to use the results or there was a pause.\n");
        t = 0.0f;
    } else {
        sub_0927f80(req->GetJob());
        bool ray = Unk_IsRayJob(req);
        Unk_CastJob* job = req->GetJob();
        t = -1.0f;
        if (ray) {
            RECON_ASSERT(sub_0935fa0(job), "pJob->IsValid()", s_file, "DcWaitRaycastT", 0x35e);
            if (sub_0936800(job, 0, 0))
                t = _mm_cvtss_f32(sub_0936870(job, 0, 0).m);
        } else {
            RECON_ASSERT(sub_0937210(job), "pJob->IsValid()", s_file, "DcWaitRaycastT", 0x367);
            if (sub_0937810(job, 0, 0))
                t = _mm_cvtss_f32(sub_0937970(job, 0, 0).m);
        }
    }
    return Unk_SVFloat(t);
}

// $script::wait-raycast-hit-nothing?
// @func 0x0096c660
// True when nothing was hit; with kick flag 0x100 a water hit counts as a hit.
// False on a bad index.  UNRESOLVED: kick-raycast never writes m_flags.
Unk_ScriptValue DcWaitRaycastHitNothing(int argc, Unk_ScriptValue* argv, const void* self)
{
    Unk_CastQueueLock lock;
    ScriptArgIterator it(argc, argv, self, 1);
    U32 cur = g_16e4188;
    I32 idx = it.sub_08119f0(-1, g_1520714);
    Unk_CastRequest* req = Unk_PrevRequest(cur, idx);
    U64 r = 0;
    if (req == NULL) {
        it.sub_08118f0("wait-raycast-hit-nothing?: given bad index or no index or you didn't wait a frame to use the results or there was a pause.\n");
    } else {
        sub_0927f80(req->GetJob());
        bool ray = Unk_IsRayJob(req);
        Unk_CastJob* job = req->GetJob();
        bool hit;
        if (ray) {
            RECON_ASSERT(sub_0935fa0(job), "pJob->IsValid()", s_file, "DcWaitRaycastHitNothing", 0x386);
            hit = sub_0936800(job, 0, 0);
            if (req->m_flags & 0x100) {
                void* pWater = sub_07c4000();
                Unk_Vec4 a = sub_09366b0(job, 0);
                Unk_Vec4 b = sub_09366d0(job, 0);
                hit |= sub_07c4330(pWater, &a, &b);
            }
        } else {
            RECON_ASSERT(sub_0937210(job), "pJob->IsValid()", s_file, "DcWaitRaycastHitNothing", 0x390);
            hit = sub_0937810(job, 0, 0);
            if (req->m_flags & 0x100) {
                void* pWater = sub_07c4000();
                Unk_Vec4 a = sub_09376d0(job, 0);
                Unk_Vec4 b = sub_09376f0(job, 0);
                hit |= sub_07c4330(pWater, &a, &b);
            }
        }
        r = (U64)hit ^ 1;
    }
    return Unk_SV(r);
}

// $script::wait-raycast-hit-water?
// @func 0x0096c8f0
// Bit 14 of the hit surface bits.
Unk_ScriptValue DcWaitRaycastHitWater(int argc, Unk_ScriptValue* argv, const void* self)
{
    Unk_CastQueueLock lock;
    ScriptArgIterator it(argc, argv, self, 1);
    U32 cur = g_16e4188;
    I32 idx = it.sub_08119f0(-1, g_1520714);
    Unk_CastRequest* req = Unk_PrevRequest(cur, idx);
    U64 r = 0;
    if (req == NULL) {
        it.sub_08118f0("wait-raycast-hit-water?: given bad index or no index or you didn't wait a frame to use the results or there was a pause.\n");
    } else {
        sub_0927f80(req->GetJob());
        bool ray = Unk_IsRayJob(req);
        Unk_CastJob* job = req->GetJob();
        U64 bits = 0;
        if (ray) {
            RECON_ASSERT(sub_0935fa0(job), "pJob->IsValid()", s_file, "DcWaitRaycastHitWater", 0x3b0);
            if (sub_0936800(job, 0, 0))
                bits = sub_0936970(job, 0, 0);
        } else {
            RECON_ASSERT(sub_0937210(job), "pJob->IsValid()", s_file, "DcWaitRaycastHitWater", 0x3b9);
            if (sub_0937810(job, 0, 0))
                bits = sub_0937ba0(job, 0, 0);
        }
        r = (bits >> 14) & 1;
    }
    return Unk_SV(r);
}

// $script::wait-raycast-get-object
// @func 0x0096cb10
// User id (vf_d0) of the hit object, 0 when none.
Unk_ScriptValue DcWaitRaycastGetObject(int argc, Unk_ScriptValue* argv, const void* self)
{
    Unk_CastQueueLock lock;
    ScriptArgIterator it(argc, argv, self, 1);
    U32 cur = g_16e4188;
    I32 idx = it.sub_08119f0(-1, g_1520714);
    Unk_CastRequest* req = Unk_PrevRequest(cur, idx);
    U32 r = 0;
    if (req == NULL) {
        it.sub_08118f0("wait-raycast-get-object: given bad index or no index or you didn't wait a frame to use the results or there was a pause.\n");
    } else {
        sub_0927f80(req->GetJob());
        bool ray = Unk_IsRayJob(req);
        Unk_CastJob* job = req->GetJob();
        bool hit;
        Unk_CastHitObject o;
        if (ray) {
            RECON_ASSERT(sub_0935fa0(job), "pJob->IsValid()", s_file, "DcWaitRaycastGetObject", 0x3d8);
            hit = sub_0936800(job, 0, 0);
            if (hit)
                o = sub_0936bc0(job, 0, 0);
        } else {
            RECON_ASSERT(sub_0937210(job), "pJob->IsValid()", s_file, "DcWaitRaycastGetObject", 0x3e1);
            hit = sub_0937810(job, 0, 0);
            if (hit)
                o = sub_0937b40(job, 0, 0);
        }
        if (hit) {
            Process* p = Unk_ProcessFromHandle(o.m_rec, o.m_pid);
            if (p)
                r = p->vf_d0();
        }
    }
    return Unk_SV(r);
}

// $script::wait-raycast-get-object-joint
// @func 0x0096cde0
Unk_ScriptValue DcWaitRaycastGetObjectJoint(int argc, Unk_ScriptValue* argv, const void* self)
{
    Unk_CastQueueLock lock;
    ScriptArgIterator it(argc, argv, self, 1);
    U32 cur = g_16e4188;
    I32 idx = it.sub_08119f0(-1, g_1520714);
    Unk_CastRequest* req = Unk_PrevRequest(cur, idx);
    U32 r = 0;
    if (req == NULL) {
        it.sub_08118f0("wait-raycast-get-object-joint: given bad index or no index or you didn't wait a frame to use the results or there was a pause.\n");
    } else {
        sub_0927f80(req->GetJob());
        bool ray = Unk_IsRayJob(req);
        Unk_CastJob* job = req->GetJob();
        RigidBody* pBody = NULL;
        if (ray) {
            RECON_ASSERT(sub_0935fa0(job), "pJob->IsValid()", s_file, "DcWaitRaycastGetObjectJoint", 0x401);
            if (sub_0936800(job, 0, 0))
                pBody = sub_0936bc0(job, 0, 0).m_pBody;
        } else {
            RECON_ASSERT(sub_0937210(job), "pJob->IsValid()", s_file, "DcWaitRaycastGetObjectJoint", 0x40a);
            if (sub_0937810(job, 0, 0))
                pBody = sub_0937b40(job, 0, 0).m_pBody;
        }
        if (pBody)
            r = sub_0907c70(pBody);
    }
    return Unk_SV(r);
}

// $script::debug-draw-raycast
// @func 0x0096d030
// Draws the cast for `duration` seconds (packed as frames * 300 << 16 | 1 [I])
// with a red hit colour and a grey miss colour.
Unk_ScriptValue sub_096d030(int argc, Unk_ScriptValue* argv, const void* self)
{
    Unk_CastQueueLock lock;
    ScriptArgIterator it(argc, argv, self, 2);
    U32 cur = g_16e4188;
    I32 idx = it.sub_08119f0(-1, g_1520714);
    U64 r = 0;
    if (idx < 0 || (U32)idx >= g_16e4180[1 & ~cur]) {
        it.sub_08118f0("debug-draw-raycast: given bad index or no index or you didn't wait a frame to use the results or there was a pause.\n");
    } else {
        float duration = it.NextFloat(0.0f, g_1520714);
        Unk_CastRequest* req = g_16e3500[1 & ~g_16e4188][idx];
        sub_0927f80(req->GetJob());
        Unk_CastJob* job = req->GetJob();
        Unk_Color hitColor(1.0f, 0.0f, 0.0f, 0.33f);
        Unk_Color missColor(0.5f, 0.5f, 0.5f, 0.33f);
        job->vf_30(((U32)(I32)(duration * 300.0f) << 16) | 1, -1, 0x7fffffff, &hitColor, &missColor);
        r = 1;
    }
    return Unk_SV(r);
}

// @func 0x0096d1f0
Unk_CastJob* Unk_RayCastRequest::GetJob()
{
    return Job();
}

// @func 0x0096d200
void Unk_RayCastRequest::vf_08()
{
    sub_0927c10(Job());
}

// @func 0x0096d210
Unk_CastJob* Unk_SphereCastRequest::GetJob()
{
    return Job();
}

// @func 0x0096d220
void Unk_SphereCastRequest::vf_08()
{
    sub_0927c10(Job());
}

// @func 0x0096d230
// Static initialiser: native records in source order; the cast queue lock is
// constructed between the two groups (xchg 0, +0x10 cleared).
void sub_096d230(void)
{
    RECON_REGISTER_NATIVE(g_16e32c8, "set-physics-gravity", sub_0969e60);
    RECON_REGISTER_NATIVE(g_16e32e0, "set-collision-layer", sub_0969f10);
    RECON_REGISTER_NATIVE(g_16e32f8, "set-body-locator", sub_096a0e0);
    RECON_REGISTER_NATIVE(g_16e3310, "get-body-lin-velocity", sub_096a1f0);
    RECON_REGISTER_NATIVE(g_16e3328, "get-body-ang-velocity", sub_096a2e0);
    RECON_REGISTER_NATIVE(g_16e3340, "set-body-velocity", sub_096a3d0);
    RECON_REGISTER_NATIVE(g_16e3358, "set-body-max-velocity", sub_096a500);
    RECON_REGISTER_NATIVE(g_16e3370, "get-body-point-velocity", sub_096a6a0);
    RECON_REGISTER_NATIVE(g_16e3388, "get-body-linear-damping", sub_096a800);
    RECON_REGISTER_NATIVE(g_16e33a0, "get-body-angular-damping", sub_096a8a0);
    RECON_REGISTER_NATIVE(g_16e33b8, "set-body-damping", sub_096a940);
    RECON_REGISTER_NATIVE(g_16e33d0, "get-body-friction", sub_096aa60);
    RECON_REGISTER_NATIVE(g_16e33e8, "set-body-friction", sub_096ab10);
    RECON_REGISTER_NATIVE(g_16e3400, "apply-point-impulse", sub_096ac20);
    RECON_REGISTER_NATIVE(g_16e3418, "apply-explosion-impulse", sub_096b120);
    RECON_REGISTER_NATIVE(g_16e3430, "set-body-buoyancy-multiplier", sub_096b2e0);
    RECON_REGISTER_NATIVE(g_16e3448, "disable-gadgetry", sub_096b410);
    RECON_REGISTER_NATIVE(g_16e3460, "enable-gadgetry", sub_096b4c0);
    RECON_REGISTER_NATIVE(g_16e3478, "set-phys-fx-water-plane", sub_096b570);
    RECON_REGISTER_NATIVE(g_16e3490, "force-update-bg-collision", sub_096b620);
    RECON_REGISTER_NATIVE(g_16e34a8, "enable-power-ragdoll", sub_096b680);
    RECON_REGISTER_NATIVE(g_16e34c0, "disable-power-ragdoll", sub_096b710);
    __sync_lock_test_and_set(&g_16e34e0.m_word, (int64_t)0);
    g_16e34e0.field_10 = 0;
    RECON_REGISTER_NATIVE(g_16e4190, "kick-raycast", sub_096b850);
    RECON_REGISTER_NATIVE(g_16e41a8, "kick-spherecast", sub_096bba0);
    RECON_REGISTER_NATIVE(g_16e41c0, "wait-raycast", DcWaitRaycast);
    RECON_REGISTER_NATIVE(g_16e41d8, "wait-raycast-t", DcWaitRaycastT);
    RECON_REGISTER_NATIVE(g_16e41f0, "wait-raycast-hit-nothing?", DcWaitRaycastHitNothing);
    RECON_REGISTER_NATIVE(g_16e4208, "wait-raycast-hit-water?", DcWaitRaycastHitWater);
    RECON_REGISTER_NATIVE(g_16e4220, "wait-raycast-get-object", DcWaitRaycastGetObject);
    RECON_REGISTER_NATIVE(g_16e4238, "wait-raycast-get-object-joint", DcWaitRaycastGetObjectJoint);
    RECON_REGISTER_NATIVE(g_16e4250, "debug-draw-raycast", sub_096d030);
}
