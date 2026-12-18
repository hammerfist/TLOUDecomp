// empty-magazine.cpp
//
// TU 659 (0x6749b0..0x67550b, 16 functions).  Reconstruction by o55-weap-1.
// Original path (file string passed to the particle spawn in Active::Update, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/empty-magazine.cpp
//
// EmptyMagazine: an NdRigidBodyObject (vtable 0x14cb328, 203 slots, sizeof 0x720) for a magazine
// dropped on reload.  Init caps the spawn velocity at g_15203c0 (5.0) m/s, adds the velocity of the
// weapon's platform, moves the spawn locator from the platform body's current to its previous frame
// (when the havok world space is not attached to a body), and sets the rigid body up (collision
// layer 9, phys-fx, a floating controller from the record 0xd72163bc/0x713ad6ae).  vf_180 places the
// object relative to a joint (0xdc9b1e89) of its art item.  Active::Update ticks the floating
// controller, spawns one particle effect (0x10a60056) the first time the controller reports contact
// with water (controller +0x170 > 0 [I]) and kills the process after 60 s (18000 ticks of 1/300 s).
// The embedded hook object (+0x6c0, vtable 0x14cb990) kills the process when its body is removed
// (callback kind 0 [I]).
//
// Names with image evidence: EmptyMagazine, EmptyMagazine::Active (registrations in the static
// initialiser 0x675460).  Everything else is a placeholder; roles [I].
//
// Layout: file-local overlay.  The type is created by name through the type factory and no other
// TU touches its members; the spawn data (filled by a weapon TU not identified) is read only here.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/startup.h"       // g_1524a70
#include "unk/level.h"         // sub_079f700
#include "unk/simd-vec.h"      // UnkV_*, Unk_Mat44, sub_0c6e0b0, sub_0c6f650
#include "unk/ndlib-util.h"    // Unk_PosRot
#include "unk/ndlib-io.h"      // g_1754d68, sub_0a583f0, sub_0a5c9e0
#include "unk/bound-frame.h"   // Locator, BoundFrame, UnkQ_*
#include "unk/game-object.h"   // NdRigidBodyObject, Unk_FloatCtrl, Unk_AttachHookBase, TU 818/959 helpers
#include "unk/ndphys.h"        // rigid-body.cpp functions
#include "unk/anim-layer.h"    // sub_09de540
#include "unk/joint-modifiers.h"   // sub_0a74fc0 (Clock*)
#include "unk/script.h"        // sub_0bc4d50

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define EMPTY_MAGAZINE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/empty-magazine.cpp"

// Tunables [V]: .data g_15203c0 = 5.0 (speed cap), g_15203c4 = 1.0 (buoyancy argument of
// sub_08f3be0); .bss g_160e130 (scale argument; 0 unless written elsewhere [I]).
// INFERRED: owned by this TU (only its code references them).
float g_15203c0 = 5.0f;
float g_15203c4 = 1.0f;
float g_160e130;

// Spawn data (Unk_ProcessSpawnInfo::field_28).  Offsets [V 0x674b15..0x674c54]; roles [I].
struct Unk_EmptyMagazineSpawn
{
    Unk_Vec4   m_velocity;   // +0x00 [V] world velocity
    Process*   m_pWeapon;    // +0x10 [V] its handle at +0x3e0 / +0x3e8 names the holder
    U8         pad_18[4];
    StringId32 m_id;         // +0x1c [V] copied to NdDrawableObject::field_3d0
};

// Rigid-body hook (vtable 0x14cb990).  Slots: +0x00 0x675280 (empty), +0x08 0x675290 (delete),
// +0x10 0x6752a0 (own); +0x18..+0x38 are the base's 0x9385d0, 0x9387f0, 0x938c00, 0x4bd70,
// 0x4bd80.  UNRESOLVED: Unk_AttachHookBase does not declare those base slots, so this class's
// vtable here has only the three slots below.
class Unk_MagazineHook : public Unk_AttachHookBase
{
public:
    // @func 0x00675280 sym=_ZN16Unk_MagazineHookD1Ev
    // @func 0x00675290 sym=_ZN16Unk_MagazineHookD0Ev
    virtual ~Unk_MagazineHook() {}
    virtual bool vf_10(void* pBody, I32 kind);
};

// Storage for the floating controller: constructed in place (0x8f3b40) and never destroyed by
// the class (the destructor 0x674a80 does not touch +0x520) [V].
struct Unk_FloatCtrlStorage
{
    alignas(16) U8 m_data[0x190];
    Unk_FloatCtrlStorage() { new (m_data) Unk_FloatCtrl; }
    Unk_FloatCtrl* Get() { return (Unk_FloatCtrl*)m_data; }
};

class EmptyMagazine : public NdRigidBodyObject
{
public:
    virtual ~EmptyMagazine();                         // +0x000 D1 0x0674a80, +0x008 D0 0x0674ac0
    virtual void vf_58();                             // +0x058 0x0674a70
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);  // +0x060 0x0674b00
    virtual void vf_78(Unk_Event* pEvent);            // +0x078 0x0674ff0
    virtual void vf_180(U64 a1);                      // +0x180 0x0675020
    virtual void vf_350();                            // +0x350 0x0675260

    // INFERRED: the original stores +0x510 before the members are constructed [V 0x674a02].
    EmptyMagazine() { Unk_SpawnTick() = 0; }
    class Active;

    // +0x510 / +0x514 lie in NdRigidBodyObject's padding as unk/game-object.h declares it (its
    // pad ends at 0x520; CarryObject also uses +0x51c), so they are reached through accessors.
    I32& Unk_SpawnTick() { return *(I32*)((U8*)this + 0x510); }   // [V] clock frame at Init
    I32& Unk_JointIndex() { return *(I32*)((U8*)this + 0x514); }  // [V] joint 0xdc9b1e89, -1 when none
    RigidBody* Body() { return (RigidBody*)m_body; }

    Unk_FloatCtrlStorage m_float;   // +0x520 [V] floating controller
    U8        m_splashed;           // +0x6b0 [V] particle effect spawned
    U8        pad_6b1[0x6c0 - 0x6b1];
    Unk_MagazineHook m_hook;        // +0x6c0 [V] constructor 0x938220, vtable 0x14cb990
};

// State "Active" (vtable 0x14cb9e0): Enter 0x7e9990 and Exit / OnEvent / Relocate inherited;
// Update calls NdRigidBodyObject::Active::Update (0x7c4810) first [V].
class EmptyMagazine::Active : public NdRigidBodyObject::Active
{
public:
    virtual ~Active();                                // 0x0675330 / 0x0675340
    virtual void Update();                            // +0x28 0x0675360
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x674a40
};

Unk_TypeRecord  g_160e080;   // "EmptyMagazine"
Unk_StateRecord g_160e110;   // EmptyMagazine "Active", priority 6

// @func 0x006749b0 sym=_ZL21EmptyMagazine_FactoryPvS_
// Name: DB 'EmptyMagazine::$TypeFactory' [string-evidence: type record].
static void* EmptyMagazine_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(EmptyMagazine));
    return new (b) EmptyMagazine();
}

// @func 0x00674a40
// Name: DB 'EmptyMagazine::Active::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* EmptyMagazine::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00674a70
// Go to state Active.
void EmptyMagazine::vf_58()
{
    sub_0a802a0(this, &g_160e110);
}

// @func 0x00674a80
// @func 0x00674ac0 sym=_ZN13EmptyMagazineD0Ev
// The rigid-body part of the destructor is NdRigidBodyObject's (inlined in the original).
EmptyMagazine::~EmptyMagazine()
{
}

// @func 0x00674b00
// Init: tick stamp, id, NdRigidBodyObject Init (an error code > 0 skips the setup), attach tree,
// level, then the rigid body (see the header comment).
I32 EmptyMagazine::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const Unk_EmptyMagazineSpawn* pSpawn = (const Unk_EmptyMagazineSpawn*)pInfo->field_28;
    Unk_SpawnTick() = sub_0a74fc0()->m_frame;
    Unk_JointIndex() = -1;
    field_3d0 = pSpawn->m_id;

    const I32 result = NdRigidBodyObject::vf_60(pInfo);
    if (result <= 0)
    {
        ChangeParentProcess(g_1769bb0.field_f8);
        sub_0a7f3f0(this, sub_079f700(g_1524a70.field_48, field_3d0));

        // Velocity capped at g_15203c0.
        Unk_Vec4 vel = pSpawn->m_velocity;
        const __m128 v = vel.m;
        const __m128 n = UnkV_Dot3(v, v);
        const __m128 r = UnkV_RsqrtNR(n);
        const __m128 len = _mm_and_ps(_mm_mul_ps(n, r), _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), n));
        const __m128 vmax = _mm_set1_ps(g_15203c0);
        __m128 capped;
        if (_mm_movemask_ps(_mm_sub_ps(len, vmax)))
            capped = v;
        else
        {
            capped = _mm_mul_ps(vmax, _mm_mul_ps(v, r));
            vel.m = capped;
        }

        Locator loc = m_boundFrame.GetLocatorWs();
        Unk_Vec4 velWs(capped);

        const Process* pWeapon = pSpawn->m_pWeapon;
        if (pWeapon)
        {
            Process* pHolder = Unk_ProcessFromHandle(*(Unk_ProcessHandleRec* const*)((const U8*)pWeapon + 0x3e0),
                                                     *(const U32*)((const U8*)pWeapon + 0x3e8));
            if (pHolder)
            {
                velWs = sub_07e5d30((NdGameObject*)pHolder, &vel, 1);
                RigidBody* pPlatform = sub_07e49a0((NdGameObject*)pHolder);
                if (pPlatform)
                {
                    sub_0909890(Body(), pPlatform);
                    sub_0938340(&m_hook, pPlatform);
                    if (!sub_08e1c40())
                    {
                        // Platform-local locator from the current frame, re-applied in the
                        // previous one (m_locPrev).
                        const __m128 rot = pPlatform->m_loc.m_rot.m;
                        const __m128 localPos = UnkQ_InvRotate(rot, _mm_sub_ps(loc.m_pos.m, pPlatform->m_loc.m_pos.m));
                        const __m128 localRot = UnkQ_Mul(UnkQ_Conj(rot), loc.m_rot.m);
                        const __m128 prevRot = pPlatform->m_locPrev.m_rot.m;
                        loc.m_pos.m = _mm_add_ps(UnkQ_Rotate(prevRot, localPos), pPlatform->m_locPrev.m_pos.m);
                        loc.m_rot.m = UnkQ_Mul(prevRot, localRot);
                    }
                    sub_07cdd90(loc);
                }
            }
        }

        sub_0938320(&m_hook, false);
        *(Unk_MagazineHook**)(m_body + 0x80) = &m_hook;   // body +0x80 [V 0x674efc]: callback object
        sub_09094f0(Body(), true);
        sub_090b4b0(Body(), &loc);
        const Unk_Vec4 angVel = sub_0909ab0(Body());
        sub_0909b90(Body(), &velWs, &angVel);
        sub_0909570(Body(), 0.0f, *(const float*)(m_body + 0xa8));   // body +0xa8 [V 0x674f36]
        sub_0909670(Body(), 9);
        InitPhysFx(this, m_body);
        m_body[0xad] |= 0x10;                                         // body flag byte [V 0x674f64]
        sub_0908d70(Body(), 3);
        const void* pDef = sub_0bc4d50(0xd72163bc, 0x713ad6ae, NULL);
        sub_08f3be0(m_float.Get(), *(Unk_HkRigidBody**)(m_body + 0x40), (const Unk_BuoyancyDef*)pDef,
                    g_15203c4, g_160e130);
        m_splashed = 0;
    }

    if (field_148)
        sub_0acf840(field_148, -1);
    return result;
}

// @func 0x00674ff0
// Event 0x9cd64d13 kills the process tree, then NdDrawableObject's handler (NdRigidBodyObject has
// none of its own).
void EmptyMagazine::vf_78(Unk_Event* pEvent)
{
    if (pEvent->m_message == 0x9cd64d13)
        sub_0a7f5b0(this);
    NdDrawableObject::vf_78(pEvent);
}

// @func 0x00675020
// With a spawn root locator (spawn info +0x20): find joint 0xdc9b1e89 of the art item named by
// vf_260 (record 0xbe7079a4/0x827a8e14 of the package item) and place the object at root * joint;
// without the joint, at the root.
void EmptyMagazine::vf_180(U64 a1)
{
    Unk_ProcessSpawnInfo* pInfo = (Unk_ProcessSpawnInfo*)a1;
    const Locator* pRoot = (const Locator*)pInfo->field_20;
    if (!pRoot)
        return;
    const __m128 rootPos = pRoot->m_pos.m;
    const __m128 rootRot = pRoot->m_rot.m;
    Unk_JointIndex() = -1;

    const U8* pJoints = NULL;
    const StringId32 id = vf_260();
    if (id)
    {
        void* pItem = sub_0a583f0(&g_1754d68, id, NULL);
        if (pItem)
        {
            void* pTable = *(void**)(*(U8**)((U8*)pItem + 0x30) + 0x10);
            const U8* pEntry = (const U8*)sub_0a5c9e0(pTable, 0xbe7079a4, 0x827a8e14);
            if (pEntry)
            {
                const U8* pData = *(const U8* const*)(pEntry + 0x28);
                pJoints = pData + *(const U32*)(pData + 0x30);
                Unk_JointIndex() = sub_09de540(*(const void* const*)(pEntry + 0x38),
                                               *(const U32*)(pEntry + 0x24), 0xdc9b1e89);
            }
        }
    }

    Locator loc(rootPos, rootRot);
    if (pJoints && Unk_JointIndex() >= 0)
    {
        // Joint transform: three rows of a 3x4 matrix (0x30 bytes per joint), transposed into a
        // 4x4 with the last column (0, 0, 0, 1) [V constant 0x1102da0].
        const U8* pJ = pJoints + Unk_JointIndex() * 0x30;
        const __m128 r0 = _mm_loadu_ps((const float*)pJ);
        const __m128 r1 = _mm_loadu_ps((const float*)(pJ + 0x10));
        const __m128 r2 = _mm_loadu_ps((const float*)(pJ + 0x20));
        const __m128 lo = _mm_unpacklo_ps(r0, r1);
        const __m128 hi = _mm_unpackhi_ps(r0, r1);
        const __m128 a = _mm_insert_ps(r2, r2, 0x6a);
        const __m128 b = _mm_unpackhi_ps(r2, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        Unk_Mat44 m;
        m.row[0] = Unk_Vec4(_mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(lo), _mm_castps_pd(a))));
        m.row[1] = Unk_Vec4(_mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(lo), _mm_castps_pd(a))));
        m.row[2] = Unk_Vec4(_mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(hi), _mm_castps_pd(b))));
        m.row[3] = Unk_Vec4(_mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(hi), _mm_castps_pd(b))));
        Locator joint;
        sub_0c6f650((Unk_PosRot*)&joint, m);
        loc.m_pos.m = _mm_add_ps(UnkQ_Rotate(rootRot, joint.m_pos.m), rootPos);
        loc.m_rot.m = UnkQ_Mul(rootRot, joint.m_rot.m);
    }
    sub_07cdd90(loc);
}

// @func 0x00675260
void EmptyMagazine::vf_350()
{
    sub_0938f10(&m_hook, this);
}

// @func 0x006752a0
// Callback kind 0 [I: body removed]: kill the process owning the body (body +0x88 record, +0x90
// id).  Always returns true.
bool Unk_MagazineHook::vf_10(void* pBody, I32 kind)
{
    if (kind == 0)
    {
        Process* p = Unk_ProcessFromHandle(*(Unk_ProcessHandleRec**)((U8*)pBody + 0x88),
                                           *(U32*)((U8*)pBody + 0x90));
        if (p)
            p->vf_50();
    }
    return true;
}

// @func 0x00675330
// @func 0x00675340 sym=_ZN13EmptyMagazine6ActiveD0Ev
EmptyMagazine::Active::~Active()
{
}

// @func 0x00675360
// Update: base update, floating controller, draw control, one particle effect on the first water
// contact, lifetime 60 s.
void EmptyMagazine::Active::Update()
{
    EmptyMagazine* pSelf = (EmptyMagazine*)m_pOwner;
    NdRigidBodyObject::Active::Update();
    sub_08f4010(pSelf->m_float.Get());
    if (pSelf->field_148)
        sub_0acfc90(pSelf->field_148, -1);

    if (!pSelf->m_splashed && pSelf->m_float.Get()->field_170 > 0.0f)
    {
        pSelf->m_splashed = 1;
        BoundFrame frame(pSelf->m_boundFrame);
        const Unk_Vec4 rot = sub_0c6e0b0(Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)));
        frame.sub_0a7c0a0(rot);
        sub_08cffe0(g_16970f0, &frame, 0x10a60056, NULL, 0, EMPTY_MAGAZINE_FILE, 0x104);
    }

    if (sub_0a74fc0()->m_frame - pSelf->Unk_SpawnTick() > 60 * 300)
        pSelf->vf_50();
}

// @func 0x00675460 sym=_GLOBAL__sub_I_empty_magazine.cpp
// Static initialiser: type "EmptyMagazine" (parent "NdRigidBodyObject", 0x10000) and state
// "Active" (priority 6).
static void RegisterTypes()
{
    static const char kName[] = "EmptyMagazine";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_160e080, (void*)kName, id, EmptyMagazine_Factory, 0x10000,
                StringToStringId("NdRigidBodyObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_160e080, g_1520448);
    sub_001b9a0(&g_160e110, kName, "Active", EmptyMagazine::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init659 { Unk_Init659() { RegisterTypes(); } } s_init659;
