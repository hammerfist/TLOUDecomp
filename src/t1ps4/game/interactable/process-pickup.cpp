// t1ps4/src/game/interactable/process-pickup.cpp (TU 362, 0x2d7920..0x2d9e97, 66 functions).
// Reconstruction by o55-gint-2.  Path from the assert strings ('!pickup.m_instantRespawn' in
// PickedUp::Enter, 'pSelf' in the interact-control functions).
//
// ProcessPickup (type record g_158b9c8, vtable 0x14a2928, 0x500 bytes, parent NdSimpleObject;
// declarations in unk/game-interactable.h): the base of the pickups (ItemPickup, TU 355, and two
// more classes with vtables 0x1475b18 / 0x14cba38).  States "Active" (6), "PickedUp" (6),
// "SnapToGround" (4) and "Reveal" (5).  Interacting with its control (vtable 0x14a2810) marks the
// pickup as picked up (saved flag 0x1) and enters PickedUp, which hides it and respawns it
// (back to Active) after the respawn delay -- never while the player is within field_418 -- or
// kills the process when no respawn time is set.  In network games the respawn is driven by
// the net interactable manager.  SnapToGround drops the object onto the ground with a ray cast;
// Reveal keeps it hidden for the definition's reveal time (+0xc8).
//
// 0x2d98a0 (control +0x30 'RequestNetInteract') and 0x2d9a50 (control +0x38 'OnNetInteract')
// reconstructed by o55-gint-3 after the NdInteractControl slot signatures were corrected.
//
// Names with image evidence: ProcessPickup and its states (type / state records),
// m_instantRespawn (assert text), DetermineAvailability, GetBaseCost, GetHudIcon,
// DrawInteractHudIcon, RequestInteract, OnInteract, RequestNetInteract, OnNetInteract (assert function
// names).
#include <stddef.h>
#include <stdint.h>

#include "unk/static-init.h"
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"         // sub_0becb40, sub_0c810b0, type records
#include "unk/memory.h"             // sub_0c6f700
#include "unk/msg.h"                // ScopedTempAllocator
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"        // Locator, UnkQ_Rotate, UnkQ_Mul
#include "unk/level.h"              // EntitySpawner, sub_079ea80
#include "unk/startup.h"            // g_156a480
#include "unk/save.h"               // g_16107e8, sub_06d0ec0, sub_06d1020
#include "unk/ndphys.h"             // cast job
#include "unk/game-object.h"
#include "unk/nd-interactable.h"
#include "unk/game-interactable.h"  // ProcessPickup
#include "unk/game-ai.h"            // GetPlayer, g_15dee08, sub_0095ba0, sub_04aac60
#include "unk/game-net.h"           // NetInteractableManager, sub_041d1a0, sub_041da90

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define PROCESS_PICKUP_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/process-pickup.cpp"

static Unk_StaticWord g_158b9c0(0);   // UNRESOLVED: zeroed by the static initialiser
Unk_TypeRecord  g_158b9c8;   // type record "ProcessPickup"
bool            g_158ba58;   // pickups highlighted (sub_02d82f0) [I role]
Unk_StateRecord g_158ba60;   // ProcessPickup "Active", priority 6
Unk_StateRecord g_158ba80;   // ProcessPickup "PickedUp", priority 6
Unk_StateRecord g_158baa0;   // ProcessPickup "SnapToGround", priority 4
Unk_StateRecord g_158bac0;   // ProcessPickup "Reveal", priority 5

// States PickedUp (vtable 0x14a3030, 0x20 bytes), SnapToGround (0x14a3078, 0x18 bytes) and
// Reveal (0x14a30c0, 0x20 bytes) [V factories].  Base INFERRED: they call
// NdDrawableObject::Active::Update and inherit OnEvent 0xa7d4c0 / Relocate 0xa7d4d0.
class ProcessPickup::PickedUp : public NdSimpleObject::Active
{
public:
    virtual ~PickedUp() {}
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
    bool sub_02d8890();

    I32 m_enterFrame;   // +0x18 [V] g_156a480 +0x58 at Enter
};

class ProcessPickup::SnapToGround : public NdSimpleObject::Active
{
public:
    virtual ~SnapToGround();
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

class ProcessPickup::Reveal : public NdSimpleObject::Active
{
public:
    virtual ~Reveal();
    virtual void OnEvent(Unk_Event* pEvent);
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);

    I32 m_enterFrame;   // +0x18 [V] owner clock frame at Enter
};

// Animation data of the object (NdGameObject +0x158), only the members read by vf_5d0
// [V 0x2d7d98..0x2d7fb3].  File-local view; names UNRESOLVED.
struct Unk_PickupJointCount
{
    U8  pad_00[0xc];
    U16 m_count;        // +0x0c [V] joints
};
struct Unk_PickupSkel
{
    U8                    pad_00[0x28];
    Unk_PickupJointCount* field_28;   // +0x28 [V]
};
struct Unk_PickupAnimData
{
    U8              pad_00[0x18];
    Unk_PickupSkel* field_18;   // +0x18 [V]
    U8              pad_20[8];
    U8              field_28[0x48];   // +0x28 [V] joint set passed to sub_09f6ee0
    U8              field_70[0x10];   // +0x70 [V] passed by address
    U32             field_80;         // +0x80 [V]
    U8              pad_84[0xf0 - 0x84];
    void*           field_f0;         // +0xf0 [V]
    U8              pad_f8[0x140 - 0xf8];
    U8              field_140[1];     // +0x140 [V] passed by address
};
static_assert(__builtin_offsetof(Unk_PickupAnimData, field_140) == 0x140, "joint skip list");

// Typed calls of spawn-info getter slots +0x08 / +0x18 / +0x20.
static inline bool Unk_InfoGetBool(void* p, StringId32 key, const bool* pDef)
{
    typedef bool (*Fn)(void*, StringId32, const bool*);
    return ((Fn)(*(void***)p)[1])(p, key, pDef);
}
static inline float Unk_InfoGetFloat(void* p, StringId32 key, const float* pDef)
{
    typedef float (*Fn)(void*, StringId32, const float*);
    return ((Fn)(*(void***)p)[3])(p, key, pDef);
}
static inline U32 Unk_InfoGetU32(void* p, StringId32 key, const U32* pDef)
{
    typedef U32 (*Fn)(void*, StringId32, const U32*);
    return ((Fn)(*(void***)p)[4])(p, key, pDef);
}

// Save data handed in the spawn info (+0x28) when the pickup is restored (file-local view: the
// members read by Init) [V 0x2d7ac8..0x2d7b37].
struct Unk_PickupSpawnSave
{
    float field_00;     // -> field_410
    float field_04;     // -> field_414
    float field_08;     // -> field_418
    bool  field_0c;     // -> m_instantRespawn
    U8    pad_0d[3];
    U32   m_defId;      // +0x10 interact definition id
};

// World-space position of a bound frame.  INFERRED: an inline helper; the original reuses one
// Locator slot for both calls in 0x2d8dd0, as an inlined callee's local does.
static inline __m128 Unk_PositionWs(BoundFrame& frame)
{
    return frame.GetLocatorWs().m_pos.m;
}

// Q14: the direction is a temporary bound to a reference (its own stack slot, not shared with
// the inlined Locator), as the original's frame layout shows; the call is sub_0936090 unchanged.
static inline void Unk_CastRay(Unk_CastJob* pJob, int32_t i, const Unk_Vec4& start, const Unk_Vec4& dir,
                               float length)
{
    sub_0936090(pJob, i, &start, &dir, length);
}

static inline bool Unk_IsProcessPickup(const Process* p)
{
    return Unk_TypeRecordIsA(p->field_38, &g_158b9c8);
}

// @func 0x002d7920 sym=_ZL21ProcessPickup_FactoryPvS_
// Name: DB 'ProcessPickup::$TypeFactory' [string-evidence: type record].
static void* ProcessPickup_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ProcessPickup));
    return new (b) ProcessPickup;
}

// @func 0x002d7990
ProcessPickup* sub_02d7990(Process* p)
{
    if (p && Unk_IsProcessPickup(p))
        return (ProcessPickup*)p;
    return NULL;
}

// @func 0x002d79d0
const ProcessPickup* sub_02d79d0(const Process* p)
{
    if (p && Unk_IsProcessPickup(p))
        return (const ProcessPickup*)p;
    return NULL;
}

// @func 0x002d7a10
// INFERRED: Init.
I32 ProcessPickup::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    field_420 = 0x9bdcabe0;
    field_425 = 0;
    m_instantRespawn = 0;
    field_424_1 = 0;
    const bool netDef = true;
    field_424_2 = Unk_InfoGetBool(pInfo, 0x27444940, &netDef);
    field_410 = 0.0f;
    field_414 = 0.0f;
    field_418 = 0.0f;
    I32 result = NdSimpleObject::vf_60(pInfo);
    if (result > 0)
        return result;

    m_pInteractCtrl = vf_6a0();
    if (field_425 & 1)
        vf_680();
    const Unk_PickupSpawnSave* pSave = (const Unk_PickupSpawnSave*)pInfo->field_28;
    m_pInteractCtrl->vf_b0(this, pInfo, pSave ? pSave->m_defId : 0, false, false);
    if (field_210)
        sub_091dd60(field_210, 9);

    pSave = (const Unk_PickupSpawnSave*)pInfo->field_28;
    if (pSave) {
        m_instantRespawn = pSave->field_0c;
        field_410 = pSave->field_00;
        field_414 = pSave->field_04;
        field_418 = pSave->field_08;
    } else {
        const bool instantDef = false;
        m_instantRespawn = Unk_InfoGetBool(pInfo, 0xee13e985, &instantDef);
        const float def410 = 0.0f;
        field_410 = Unk_InfoGetFloat(pInfo, 0x6bcf0125, &def410);
        const float def414 = 0.0f;
        field_414 = Unk_InfoGetFloat(pInfo, 0xedb10959, &def414);
        const float def418 = 0.0f;
        field_418 = Unk_InfoGetFloat(pInfo, 0x0cea90fd, &def418);
        EntitySpawner* pSpawner = (EntitySpawner*)((Unk_SpawnInfo_14ed1f0*)pInfo)->field_58;
        if (pSpawner && sub_079ea80(pSpawner->m_pProps, 0xe8523f21))
            vf_680();
        if (field_424_2 && g_15dee08[0x32]) {
            const int32_t frame = 0;
            g_15deb40.AddNetInteractable(this, &frame);
        }
        const bool snapDef = false;
        if (Unk_InfoGetBool(pInfo, 0xd7ee8148, &snapDef))
            vf_688();
    }

    const bool def1 = field_424_1;
    field_424_1 = Unk_InfoGetBool(pInfo, 0x251c7d92, &def1);
    void* pDrawCtrl = sub_07e0050(this);
    if (pDrawCtrl)
        sub_0ad0930(pDrawCtrl, 0x48000);
    if (g_158ba58)
        field_144b[3] |= 1;
    if (g_15198f8.sub_00727f0() <= 3) {
        const U32 shimmerDef = 0x623fda49;
        sub_07dde20(this, Unk_InfoGetU32(pInfo, 0xbe2ac4b1, &shimmerDef), true);
        sub_07ddf80(this, 1.0f);
    }
    const Unk_InteractDef* pDef = m_pInteractCtrl->sub_07ac430();
    result = 0;
    if (pDef && pDef->field_c8 > 0.0f)
        vf_690();
    return result;
}

struct Unk_Bounds1144;
void sub_0a1f8d0(Unk_Bounds1144*, const Locator*, const Locator*, U32, I32, const Unk_Vec4*, const I16*);

// @func 0x002d7d40
// INFERRED: a1 is read through the spawn-info getter slot +0x08 (key 0x3a16ad41); without that
// key the joints of the animation data are placed in world space and passed to sub_0a1f8d0.
U32 ProcessPickup::vf_5d0(U64 a1)
{
    const bool def = false;
    if (Unk_InfoGetBool((void*)a1, 0x3a16ad41, &def))
        return NdSimpleObject::vf_5d0(a1);
    sub_07e0830(this, 0);
    if (!field_158)
        return 0;
    if (!((Unk_PickupAnimData*)field_158)->field_18)
        return 0;
    if (!((Unk_PickupAnimData*)field_158)->field_18->field_28)
        return 0;

    ScopedTempAllocator alloc("", 0, "");
    Locator loc = m_boundFrame.GetLocatorWs();
    const Unk_PickupJointCount* pJoints = ((Unk_PickupAnimData*)field_158)->field_18->field_28;
    Locator* pLocs = (Locator*)sub_0c810b0((size_t)pJoints->m_count << 5, 16);
    for (U32 i = 0; i < pJoints->m_count; i++) {
        Unk_Mat44 m;
        sub_09f6ee0(((Unk_PickupAnimData*)field_158)->field_28, &m, i);
        const __m128 zero = _mm_setzero_ps();
        Unk_Mat44 rm;
        rm.row[0].m = _mm_castsi128_ps(_mm_blend_epi16(_mm_castps_si128(zero), _mm_castps_si128(m.row[0].m), 0x3f));
        rm.row[1].m = _mm_castsi128_ps(_mm_blend_epi16(_mm_castps_si128(zero), _mm_castps_si128(m.row[1].m), 0x3f));
        rm.row[2].m = _mm_castsi128_ps(_mm_blend_epi16(_mm_castps_si128(zero), _mm_castps_si128(m.row[2].m), 0x3f));
        rm.row[3].m = _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), m.row[3].m, 7);
        Unk_Vec4 q;
        sub_0cd1060(&q, rm);
        pLocs[i].m_pos.m = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, rm.row[3].m), loc.m_pos.m);
        pLocs[i].m_rot.m = UnkQ_Mul(loc.m_rot.m, q.m);
    }
    Unk_PickupAnimData* pAnim = (Unk_PickupAnimData*)field_158;
    sub_0a1f8d0((Unk_Bounds1144*)pAnim->field_f0, &loc, pLocs, pJoints->m_count, pAnim->field_80,
                 (const Unk_Vec4*)pAnim->field_70, (const I16*)pAnim->field_140);
    return 0;
}

// @func 0x002d7fe0
// OnKillProcess.
void ProcessPickup::vf_158()
{
    if (g_158ba58)
        sub_02d8050();
    if (g_15dee08[0x32] && field_424_2)
        g_15deb40.RemoveNetInteractable(field_a8, false);
    NdSimpleObject::vf_158();
}

// @func 0x002d8050
// UNRESOLVED role (draw-control call 0xad2480); inlined by vf_158 and the highlight walk.
void ProcessPickup::sub_02d8050()
{
    void* pDrawCtrl = sub_07e0050(this);
    if (pDrawCtrl)
        sub_0ad2480(pDrawCtrl);
}

// @func 0x002d8070
void ProcessPickup::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    if (m_pInteractCtrl) {
        m_pInteractCtrl->vf_18(delta, lo, hi);
        char* q = (char*)m_pInteractCtrl;
        if (q < (char*)hi && q >= (char*)lo && q)
            m_pInteractCtrl = (Unk_PickupInteractControl*)(q + delta);
    }
    NdSimpleObject::vf_10(delta, lo, hi);
}

// @func 0x002d80e0
// INFERRED: respawn delay in seconds (180 on difficulty >= 4 outside network games).
float ProcessPickup::sub_02d80e0() const
{
    if (field_410 > 0.0f && g_15198f8.sub_00727f0() >= 4 && !g_15dee08[0x32])
        return 180.0f;
    if (field_410 >= field_414)
        return field_410;
    return field_410 + sub_0c6f700() * field_414;
}

// @func 0x002d8170
bool ProcessPickup::vf_698(Process* pWho)
{
    // Q14: Keep the positive return inside the short-circuit test.
    if (pWho && (pWho->field_30 == 0xa5a63e9b || sub_0095ba0(pWho)))
        return true;
    return false;
}

// @func 0x002d81a0
// INFERRED: event 0xb0a97c5e: picked up (PickedUp, flag 0x1) unless the pickup respawns at once.
void ProcessPickup::sub_02d81a0(Unk_Event* pEvent)
{
    if (pEvent->m_message == 0xb0a97c5e) {
        if (!m_instantRespawn) {
            field_425 |= 1;
            vf_680();
        } else {
            vf_58();
        }
    }
}

// @func 0x002d81d0
void ProcessPickup::vf_78(Unk_Event* pEvent)
{
    if (!(m_flags & 0x800))
        sub_02d81a0(pEvent);
    NdSimpleObject::vf_78(pEvent);
}

// @func 0x002d8230
// INFERRED: or the flags saved for the spawner into field_425.
void ProcessPickup::vf_1f8()
{
    EntitySpawner* pSpawner = (EntitySpawner*)vf_138();
    if (!pSpawner)
        return;
    uint32_t size = 0;
    const uint8_t* pData = sub_06d0ec0(&g_16107e8, pSpawner, &size);
    if (pData && size == 1)
        field_425 |= *pData;
}

// @func 0x002d8280
// INFERRED: save field_425 for the spawner.
void ProcessPickup::vf_200()
{
    if (!field_425)
        return;
    EntitySpawner* pSpawner = (EntitySpawner*)vf_138();
    if (!pSpawner)
        return;
    sub_06d1020(&g_16107e8, pSpawner, &field_425, 1);
}

// @func 0x002d82d0
// UNRESOLVED role (draw-control call 0xad2400 with false); inlined by the highlight walk.
void ProcessPickup::sub_02d82d0()
{
    void* pDrawCtrl = sub_07e0050(this);
    if (pDrawCtrl)
        sub_0ad2400(pDrawCtrl, false);
}

static bool sub_02d8350(Process* p, void* pData);
static bool sub_02d8390(Process* p, void* pData);

// @func 0x002d82f0
// INFERRED: set the pickup highlight (caller UpdateAppliedBuffs) and apply the previous state's
// draw-control call to every pickup under the default process tree.
void sub_02d82f0(bool on)
{
    if (on == g_158ba58)
        return;
    // Q14: one call per branch; the compiler merges them after the argument is chosen.
    if (g_158ba58)
        sub_0a7a750(&g_1769bb0, g_1769bb0.field_c0, sub_02d8350, NULL);
    else
        sub_0a7a750(&g_1769bb0, g_1769bb0.field_c0, sub_02d8390, NULL);
    g_158ba58 = on;
}

// @func 0x002d8350 sym=_ZL11sub_02d8350P7ProcessPv
static bool sub_02d8350(Process* p, void* pData)
{
    (void)pData;
    if (Unk_IsProcessPickup(p))
        ((ProcessPickup*)p)->sub_02d8050();
    return true;
}

// @func 0x002d8390 sym=_ZL11sub_02d8390P7ProcessPv
static bool sub_02d8390(Process* p, void* pData)
{
    (void)pData;
    if (Unk_IsProcessPickup(p))
        ((ProcessPickup*)p)->sub_02d82d0();
    return true;
}

// @func 0x002d83e0
// INFERRED: kick a 10 m ray cast straight down from 0.25 above the object (SnapToGround).
void ProcessPickup::sub_02d83e0()
{
    Unk_CastJob* pJob = (Unk_CastJob*)m_job;
    sub_0935c70(pJob, 1, 1, 0, 0, 0, 0);
    Unk_CastIgnoreHandle ignore;
    ignore.field_00 = 0;
    ignore.field_08 = 0;
    sub_0936160(pJob, 0x10001a, 0, &ignore);
    const Unk_Vec4 start(_mm_add_ps(Unk_PositionWs(m_boundFrame), _mm_setr_ps(0.0f, 0.25f, 0.0f, 0.25f)));
    Unk_CastRay(pJob, 0, start, Unk_Vec4(_mm_setr_ps(0.0f, -1.0f, 0.0f, -1.0f)), 10.0f);
    sub_0935e50(pJob, "", 0, "", 1);
}

// @func 0x002d84b0
// INFERRED: when the cast is done and hit, move the object to the hit point.
bool ProcessPickup::sub_02d84b0()
{
    Unk_CastJob* pJob = (Unk_CastJob*)m_job;
    if (!sub_0935fa0(pJob))
        return false;
    sub_0927f80(pJob);
    if (!sub_09367e0(pJob, 0))
        return false;
    const Unk_Vec4 hit = sub_0936a50(pJob, 0, 0);
    sub_07cde20(hit);
    return true;
}

// @func 0x002d8520
void ProcessPickup::Active::Enter()
{
    ProcessPickup* pSelf = (ProcessPickup*)m_pOwner;
    pSelf->field_425 &= ~1;
    pSelf->field_40c = 0;
    sub_0acfc90(sub_07e0050(pSelf), 0);
    sub_0acfc90(sub_07e0050(pSelf), 1);
    sub_0ad11e0(sub_07e0050(pSelf), 0);
    sub_0ad09c0(sub_07e0050(pSelf), 0x200);
    sub_07e9990(this);
    ((ProcessPickup*)m_pOwner)->m_pInteractCtrl->sub_07af250(true, false);
}

// @func 0x002d85b0
void ProcessPickup::Active::Exit()
{
    ((ProcessPickup*)m_pOwner)->m_pInteractCtrl->sub_07af250(false, false);
}

// @func 0x002d85d0
// Events: 0xb0a97c5e picked up (sub_02d81a0); 0x7c3f0d67 -> flag 0x2 (saved); 0x64aa90ea ->
// response bool "flag 0x2 clear".
void ProcessPickup::Active::OnEvent(Unk_Event* pEvent)
{
    ProcessPickup* pSelf = (ProcessPickup*)m_pOwner;
    pSelf->sub_02d81a0(pEvent);
    switch (pEvent->m_message) {
    case 0x7c3f0d67: {
        const U8 flags = pSelf->field_425;
        if (!(flags & 2)) {
            pSelf->field_425 = flags | 2;
            pSelf->vf_200();
        }
        return;
    }
    case 0x64aa90ea: {
        Unk_BoxedValue v;
        *(bool*)&v.m_value = !((pSelf->field_425 >> 1) & 1);
        v.m_type = 1;   // bool [I]
        pEvent->m_response = v;
        return;
    }
    default:
        NdSimpleObject::Active::OnEvent(pEvent);
        return;
    }
}

// @func 0x002d86b0 sym=_ZN13ProcessPickup6Active12StateFactoryEPK15Unk_StateRecordPv
// Name: DB 'ProcessPickup::Active::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* ProcessPickup::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002d86e0
void ProcessPickup::vf_58()
{
    sub_0a802a0(this, &g_158ba60);
}

// @func 0x002d86f0
void ProcessPickup::PickedUp::Enter()
{
    ProcessPickup& pickup = *(ProcessPickup*)m_pOwner;
    pickup.vf_200();
    if (!pickup.field_424_1) {
        sub_0acf840(sub_07e0050(&pickup), 0);
        sub_0acf840(sub_07e0050(&pickup), 1);
        sub_0ad1250(sub_07e0050(&pickup));
        sub_0ad0930(sub_07e0050(&pickup), 0x200);
    } else {
        sub_07ddf80(&pickup, 0.0f);
    }
    m_enterFrame = g_156a480->field_58;
    pickup.field_41c = pickup.sub_02d80e0();
    if ((pickup.field_410 > pickup.field_414 ? pickup.field_410 : pickup.field_414) == 0.0f) {
        RECON_ASSERT(!pickup.m_instantRespawn, "!pickup.m_instantRespawn", PROCESS_PICKUP_FILE, "Enter", 0x1bf);
        EntitySpawner* pSpawner = (EntitySpawner*)pickup.vf_138();
        if (pSpawner)
            ((U8*)pSpawner)[0x50] |= 4;   // UNRESOLVED: spawner flag byte +0x50 (bit 0x4: do not respawn [I])
        sub_0a7f5a0(&pickup);
    }
    pickup.m_flags |= 0x100000;
}

// @func 0x002d8890
// INFERRED: the player of screen 0 is not within field_418 of the pickup (not in network games
// with a net interactable).  Same test as inlined in PickedUp::Update; no callers.
bool ProcessPickup::PickedUp::sub_02d8890()
{
    ProcessPickup* pSelf = (ProcessPickup*)m_pOwner;
    if (g_15dee08[0x32] && pSelf->field_424_2)
        return true;
    if (!(pSelf->field_418 > 0.0f))
        return true;
    const NdGameObjectSnapshot* pSnap = sub_04aac60(0);
    if (!pSnap)
        return true;
    const __m128 playerPos = Unk_PositionWs((BoundFrame&)pSnap->m_boundFrame);
    const __m128 d = _mm_sub_ps(Unk_PositionWs(pSelf->m_boundFrame), playerPos);
    const float distSq = _mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(d, d)));   // Q14: swapped-pair add order
    if (pSelf->field_418 * pSelf->field_418 > distSq)
        return false;
    return true;
}

// @func 0x002d8950
void ProcessPickup::PickedUp::Update()
{
    ProcessPickup* pSelf = (ProcessPickup*)m_pOwner;
    if (pSelf->field_424_1)
        NdSimpleObject::Active::Update();
    if (!sub_02d8890())
        return;
    if (g_15dee08[0x32] && pSelf->field_424_2) {
        const I32 respawnFrame = pSelf->field_40c;
        if (!respawnFrame)
            return;
        const float now = (float)g_156a480->field_250 / 300.0f;
        if (!(now >= (float)respawnFrame / 300.0f))
            return;
        g_15deb40.SetLocked(pSelf->field_a8, false);
    } else {
        if (!(pSelf->field_41c > 0.0f))
            return;
        if (!((float)(g_156a480->field_58 - m_enterFrame) / 300.0f > pSelf->field_41c))
            return;
    }
    pSelf->vf_58();
}

// @func 0x002d8ad0
void ProcessPickup::PickedUp::Exit()
{
    m_pOwner->m_flags &= ~0x100000;
}

// @func 0x002d8ae0 sym=_ZN13ProcessPickup8PickedUp12StateFactoryEPK15Unk_StateRecordPv
// Name: DB 'ProcessPickup::PickedUp::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* ProcessPickup::PickedUp::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    PickedUp* s = new PickedUp;
    s->m_enterFrame = 0;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002d8b20
void ProcessPickup::vf_680()
{
    sub_0a802a0(this, &g_158ba80);
}

// @func 0x002d8b30
void ProcessPickup::SnapToGround::Enter()
{
    ProcessPickup* pSelf = (ProcessPickup*)m_pOwner;
    pSelf->m_flags |= 0x100000;
    pSelf->sub_02d83e0();
    sub_0acf840(sub_07e0050(pSelf), 0);
    sub_0acf840(sub_07e0050(pSelf), 1);
    sub_0ad1250(sub_07e0050(pSelf));
}

// @func 0x002d8c40
void ProcessPickup::SnapToGround::Update()
{
    ProcessPickup* pSelf = (ProcessPickup*)m_pOwner;
    if (pSelf->sub_02d84b0()) {
        const Unk_InteractDef* pDef = pSelf->m_pInteractCtrl->sub_07ac430();
        if (pDef && pDef->field_c8 > 0.0f)
            pSelf->vf_690();
        else
            pSelf->vf_58();
    } else {
        sub_0a7f5b0(pSelf);
    }
    NdSimpleObject::Active::Update();
}

// @func 0x002d8d00
void ProcessPickup::SnapToGround::Exit()
{
    m_pOwner->m_flags &= ~0x100000;
}

// @func 0x002d8d10 sym=_ZN13ProcessPickup12SnapToGround12StateFactoryEPK15Unk_StateRecordPv
// Name: DB 'ProcessPickup::SnapToGround::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* ProcessPickup::SnapToGround::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    SnapToGround* s = new SnapToGround;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002d8d40
void ProcessPickup::vf_688()
{
    sub_0a802a0(this, &g_158baa0);
}

// @func 0x002d8d50
void ProcessPickup::Reveal::Enter()
{
    ProcessPickup* pSelf = (ProcessPickup*)m_pOwner;
    pSelf->m_flags |= 0x100000;
    m_enterFrame = pSelf->field_b0->m_frame;
    sub_0acfc90(sub_07e0050(pSelf), 0);
    sub_0acfc90(sub_07e0050(pSelf), 1);
    sub_0ad11e0(sub_07e0050(pSelf), 0);
    pSelf->field_425 &= ~1;
    pSelf->m_pInteractCtrl->sub_07af250(true, false);
}

// @func 0x002d8dd0
// While the reveal time (definition +0xc8) runs, the control's +0x60 is called for the player of
// screen 0 when it is outside the radius field_20; then back to Active.
void ProcessPickup::Reveal::Update()
{
    ProcessPickup* pSelf = (ProcessPickup*)m_pOwner;
    const Unk_InteractDef* pDef = pSelf->m_pInteractCtrl->sub_07ac430();
    if (!pDef || (float)(pSelf->field_b0->m_frame - m_enterFrame) / 300.0f >= pDef->field_c8) {
        pSelf->vf_58();
        NdSimpleObject::Active::Update();
        return;
    }
    Character* pPlayer = GetPlayer(0);
    if (pPlayer) {
        const __m128 radiusSq = _mm_set1_ps(pDef->field_20 * pDef->field_20);
        const __m128 playerPos = Unk_PositionWs(pPlayer->m_boundFrame);
        const __m128 d = _mm_sub_ps(playerPos, Unk_PositionWs(pSelf->m_boundFrame));
        // Q14: HSum3P reproduces the original's add operand order.
        const __m128 distSq = UnkV_Splat0(UnkV_HSum3P(_mm_mul_ps(d, d)));
        if (_mm_movemask_ps(_mm_sub_ps(distSq, radiusSq)) == 0)
            pSelf->m_pInteractCtrl->vf_60(pSelf, GetPlayer(0), 0, false);
    }
    NdSimpleObject::Active::Update();
}

// @func 0x002d8f10
void ProcessPickup::Reveal::Exit()
{
    ProcessPickup* pSelf = (ProcessPickup*)m_pOwner;
    pSelf->m_pInteractCtrl->sub_07af250(false, false);
    pSelf->m_flags &= ~0x100000;
}

// @func 0x002d8f40
void ProcessPickup::Reveal::OnEvent(Unk_Event* pEvent)
{
    ((ProcessPickup*)m_pOwner)->sub_02d81a0(pEvent);
    NdSimpleObject::Active::OnEvent(pEvent);
}

// @func 0x002d8f90 sym=_ZN13ProcessPickup6Reveal12StateFactoryEPK15Unk_StateRecordPv
// Name: DB 'ProcessPickup::Reveal::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* ProcessPickup::Reveal::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Reveal* s = new Reveal;
    s->m_enterFrame = 0;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002d8fd0
void ProcessPickup::vf_690()
{
    sub_0a802a0(this, &g_158bac0);
}

// @func 0x002d8fe0
bool Unk_PickupInteractControl::sub_02d8fe0(const Process* pObj) const
{
    return sub_0a7f180(pObj, 0x8eb432dc) || sub_0a7f180(pObj, 0xaaa290e1);
}

// @func 0x002d9020
void Unk_PickupInteractControl::vf_20(Process* pObj)
{
    vf_00(pObj);
}

// @func 0x002d9030
// Name: DetermineAvailability [string-evidence: assert function name].
I32 Unk_PickupInteractControl::vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id)
{
    ProcessPickup* pSelf = sub_02d7990((Process*)a);
    RECON_ASSERT(pSelf, "pSelf", PROCESS_PICKUP_FILE, "DetermineAvailability", 0x28e);
    if (sub_02d8fe0(pSelf))
        return Unk_GameInteractControl::vf_08(a, pRec, id);
    if (pSelf->field_425 & 1)
        return -1;
    if (!pSelf->m_pInteractCtrl->sub_07ae640())
        return -1;
    return pSelf->vf_698(Unk_ProcessFromHandle(pRec, id));
}

// @func 0x002d91b0
// Name: GetBaseCost [string-evidence: assert function name].
__m128 Unk_PickupInteractControl::vf_58(const void* a, const void* b)
{
    ProcessPickup* pSelf = sub_02d7990((Process*)a);
    RECON_ASSERT(pSelf, "pSelf", PROCESS_PICKUP_FILE, "GetBaseCost", 0x2a2);
    if (sub_02d8fe0(pSelf))
        return Unk_GameInteractControl::vf_58(a, b);
    if (pSelf->field_425 & 1)
        return _mm_setr_ps(3.4028234663852886e+38f, 1.0f, 0.0f, 0.0f);
    return vf_c8(a, b, 1);
}

// @func 0x002d92a0
// Name: GetHudIcon [string-evidence: assert function name].
U32 Unk_PickupInteractControl::vf_98(const void* a, Process* pWho)
{
    ProcessPickup* pSelf = sub_02d7990((Process*)a);
    RECON_ASSERT(pSelf, "pSelf", PROCESS_PICKUP_FILE, "GetHudIcon", 0x2b3);
    if (sub_02d8fe0(pSelf))
        return Unk_GameInteractControl::vf_98(a, pWho);
    const Unk_InteractDef* pDef = sub_07ac430();
    if (pDef && pDef->field_7c != 0xf19e22dc)
        return pDef->field_7c;
    return pSelf->field_420;
}

// @func 0x002d9380
// Name: DrawInteractHudIcon [string-evidence: assert function name].
// c is passed on as a byte (movzx at 0x2d942a / 0x2d948a).
void Unk_PickupInteractControl::vf_60(const void* a, const void* b, bool c, bool d)
{
    ProcessPickup* pSelf = sub_02d7990((Process*)a);
    RECON_ASSERT(pSelf, "pSelf", PROCESS_PICKUP_FILE, "DrawInteractHudIcon", 0x2c3);
    if (sub_02d8fe0(pSelf)) {
        Unk_GameInteractControl::vf_60(a, b, c, d);
        return;
    }
    const Process* pWho = (const Process*)b;
    vf_b8(pSelf, b, d, vf_08(a, pWho ? pWho->m_pHandle : NULL, pWho ? pWho->field_8c : 0), c);
}

// @func 0x002d94b0
// Name: RequestInteract [string-evidence: assert function name].
void Unk_PickupInteractControl::vf_28(Process* pObj, Process* pWho, bool a, bool b)
{
    ProcessPickup* pSelf = sub_02d7990(pObj);
    RECON_ASSERT(pSelf, "pSelf", PROCESS_PICKUP_FILE, "RequestInteract", 0x2d3);
    if (sub_02d8fe0(pSelf)) {
        Unk_GameInteractControl::vf_28(pObj, pWho, a, b);
        return;
    }
    if (!pSelf->vf_698(pWho))
        return;
    if (pSelf->field_424_2 && g_15dee08[0x32]) {
        sub_041d1a0(pWho, pSelf->field_a8);
        return;
    }
    Locator loc = pSelf->m_boundFrame.GetLocatorWs();
    pSelf->field_424_3 = a;
    Unk_ProcessHandleRec* pSelfRec = pSelf->m_pHandle;
    U32 selfId = pSelf->field_8c;
    Unk_ProcessHandleRec* pWhoRec = NULL;
    U32 whoId = 0;
    if (pWho) {
        pWhoRec = pWho->m_pHandle;
        whoId = pWho->field_8c;
    }
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 0xc;   // locator [I]
    sub_0becb40((void**)&p0.m_value, &loc);
    p1.m_value = 0; p1.m_type = 0;
    p2.m_value = 0; p2.m_type = 0;
    p3.m_value = 0; p3.m_type = 0;
    Unk_BoxedValue ret;
    sub_0a71ca0(&ret, pSelfRec, selfId, 0x4825a9f1, pWhoRec, whoId, &p0, &p1, &p2, &p3);
}

// @func 0x002d96c0
// Name: OnInteract [string-evidence: assert function name].
void Unk_PickupInteractControl::vf_10(Process* pObj, Process* pWho, const Unk_InteractAnimArgs* pArgs)
{
    ProcessPickup* pSelf = sub_02d7990(pObj);
    RECON_ASSERT(pSelf, "pSelf", PROCESS_PICKUP_FILE, "OnInteract", 0x2ed);
    if (sub_02d8fe0(pSelf)) {
        Unk_GameInteractControl::vf_10(pObj, pWho, pArgs);
        return;
    }
    pSelf->field_425 |= 1;
    if (pSelf->field_424_2 && g_15dee08[0x32]) {
        if (pSelf->field_410 > 0.0f) {
            const float delay = pSelf->sub_02d80e0();
            pSelf->field_40c = (I32)(delay * 300.0f) + g_156a480->field_250;
            sub_041da90(pWho, pSelf->field_a8, delay);
        } else {
            sub_041da90(pWho, pSelf->field_a8, -1.0f);
        }
    }
    if (!pSelf->m_instantRespawn)
        pSelf->vf_680();
    else
        pSelf->vf_58();
}

// @func 0x002d98a0
// Name: RequestNetInteract [string-evidence: assert function name].  Unless already picked up,
// sends message 0x4825a9f1 {locator} from the pickup to pWho (the message RequestInteract sends).
void Unk_PickupInteractControl::vf_30(Process* pObj, Process* pWho, U32 c)
{
    ProcessPickup* pSelf = sub_02d7990(pObj);
    RECON_ASSERT(pSelf, "pSelf", PROCESS_PICKUP_FILE, "RequestNetInteract", 0x30f);
    if (sub_02d8fe0(pSelf)) {
        Unk_GameInteractControl::vf_30(pObj, pWho, c);
        return;
    }
    if (pSelf->field_425 & 1)
        return;
    Locator loc = pSelf->m_boundFrame.GetLocatorWs();
    Unk_ProcessHandleRec* pSelfRec = pSelf->m_pHandle;
    U32 selfId = pSelf->field_8c;
    Unk_ProcessHandleRec* pWhoRec = NULL;
    U32 whoId = 0;
    if (pWho) {
        pWhoRec = pWho->m_pHandle;
        whoId = pWho->field_8c;
    }
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 0xc;   // locator [I]
    sub_0becb40((void**)&p0.m_value, &loc);
    p1.m_type = 0; p1.m_value = 0;
    p2.m_type = 0; p2.m_value = 0;
    p3.m_type = 0; p3.m_value = 0;
    Unk_BoxedValue ret;
    sub_0a71ca0(&ret, pSelfRec, selfId, 0x4825a9f1, pWhoRec, whoId, &p0, &p1, &p2, &p3);
}

// @func 0x002d9a50
// Name: OnNetInteract [string-evidence: assert function name].  For a net interactable pickup:
// message channel 0x16 on / off, mark it picked up, set the net respawn tick from b (seconds;
// 0 unless b > -1) and go to PickedUp.  a is not read.
void Unk_PickupInteractControl::vf_38(Process* pObj, U32 a, float b)
{
    ProcessPickup* pSelf = sub_02d7990(pObj);
    RECON_ASSERT(pSelf, "pSelf", PROCESS_PICKUP_FILE, "OnNetInteract", 0x321);
    if (sub_02d8fe0(pSelf)) {
        Unk_GameInteractControl::vf_38(pObj, a, b);
        return;
    }
    if (!pSelf->field_424_2)
        return;
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
    pSelf->field_425 |= 1;
    pSelf->field_40c = b > -1.0f ? (I32)(b * 300.0f) : 0;
    pSelf->vf_680();
}

// @func 0x002d9ba0 sym=_ZN25Unk_PickupInteractControlD0Ev
// @func 0x002d9b90 sym=_ZN25Unk_PickupInteractControlD1Ev
// (inline in unk/game-interactable.h; emitted here with the vtable)

// @func 0x002d9c00 sym=_ZN13ProcessPickupD0Ev
// @func 0x002d9bc0 sym=_ZN13ProcessPickupD1Ev
// (inline in unk/game-interactable.h; emitted here with the vtable)

// @func 0x002d9c40
Unk_PickupInteractControl* ProcessPickup::vf_6a0()
{
    return new Unk_PickupInteractControl;
}

// @func 0x002d9c90 sym=_ZN13ProcessPickup6ActiveD0Ev
// @func 0x002d9c80 sym=_ZN13ProcessPickup6ActiveD1Ev
// (inline in unk/game-interactable.h; emitted here with the vtable)

// @func 0x002d9cc0 sym=_ZN13ProcessPickup8PickedUpD0Ev

// @func 0x002d9cb0 sym=_ZN13ProcessPickup8PickedUpD1Ev
// ProcessPickup::PickedUp::~PickedUp is inline in the class (empty; derived destructors call the base
// destructor directly); emitted here with the vtable.

// @func 0x002d9cf0 sym=_ZN13ProcessPickup12SnapToGroundD0Ev

// @func 0x002d9ce0 sym=_ZN13ProcessPickup12SnapToGroundD1Ev
ProcessPickup::SnapToGround::~SnapToGround()
{
}

// @func 0x002d9d20 sym=_ZN13ProcessPickup6RevealD0Ev

// @func 0x002d9d10 sym=_ZN13ProcessPickup6RevealD1Ev
ProcessPickup::Reveal::~Reveal()
{
}

// @func 0x002d9d40 sym=_GLOBAL__sub_I_process_pickup.cpp
// Static initialiser: type "ProcessPickup" (parent NdSimpleObject, 0x10000), states "Active" (6),
// "PickedUp" (6), "SnapToGround" (4), "Reveal" (5).
static void RegisterTypes()
{
    static const char kName[] = "ProcessPickup";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_158b9c8, (void*)kName, id, ProcessPickup_Factory, 0x10000,
                StringToStringId("NdSimpleObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_158b9c8, g_1520448);
    sub_001b9a0(&g_158ba60, kName, "Active", ProcessPickup::Active::StateFactory,
                StringToStringId("Active", true), 6);
    sub_001b9a0(&g_158ba80, kName, "PickedUp", ProcessPickup::PickedUp::StateFactory,
                StringToStringId("PickedUp", true), 6);
    sub_001b9a0(&g_158baa0, kName, "SnapToGround", ProcessPickup::SnapToGround::StateFactory,
                StringToStringId("SnapToGround", true), 4);
    sub_001b9a0(&g_158bac0, kName, "Reveal", ProcessPickup::Reveal::StateFactory,
                StringToStringId("Reveal", true), 5);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init362 { Unk_Init362() { RegisterTypes(); } } s_init362;
}  // namespace
