// nd-interactable.cpp
//
// TU 786, 85 functions, 0x007ab9d0 .. 0x007b0889.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-interactable.cpp
//
// NdInteractControl (vtable vt_14dc380, 32 slots; class name from the assert / message
// strings 'Attempt to re-initialize an NdInteractControl' and
// 'NdInteractControl::GetAvailability(): Invalid availability value'): the
// "interactable" component of a game object (NdGameObject slot +0x1e8 returns it, assert
// 'pInteractable->GetInteractControl() == this').  It refers to a DC interactable
// definition (module 0xf5d942ec) by id, or to a custom definition, keeps a flag word
// (+0x34) for enabled / unavailable / trigger-only / partner states and frame stamps of
// the last selection.  InteractableActiveSet g_1644540 (2 screens x kCapacity handles,
// spin lock at +0x400) lists the interactables near the players.
//
// Names: NdInteractControl, InteractableActiveSet, kCapacity, GetAvailability, Init,
// Add, Remove, GetInteractionRegion, IsWithinInteractionRadius (string evidence); the
// script natives keep their `$script::` registration names.  Everything else is
// sub_ / Unk_ / INFERRED.
//
// Not reconstructed here (left with notes in the DB): sub_07ab9f0, sub_07ac560, sub_07ac810,
// vf_b0 0x7adb00, vf_c8 0x7ae8c0, vf_78 0x7aebb0.  recon-obj-j added the active set
// Add / Remove / queries, GetAvailability, Init, the region / radius tests, vf_00, vf_a0,
// vf_e0 and interact-with.
#include <math.h>                  // acosf
#include "unk/assert.h"
#include "unk/game-object.h"
#include "unk/memory.h"            // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/gamelib-script.h"
#include "unk/state-script.h"      // g_1642b90, sub_0776d40 (script error print)

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

// DC interactable definition (module 0xf5d942ec).  Only the fields read here.  [V offsets]
struct Unk_InteractDef
{
    U32   field_00;
    I32   m_type;          // +0x04 [V] kind; see sub_07ac190
    float m_radius;        // +0x08 [V] written by interactable-set-interact-radius [I role]
    float field_0c;        // +0x0c [V] first view limit of IsWithinInteractionRadius (sub_07ac810)
    float field_10;        // +0x10 [V] second view limit (sub_07ac810)
    U8    field_14;        // +0x14 [V] region height taken from the interactor (GetInteractionRegion)
    U8    pad_15[0xb];
    float field_20;        // +0x20 [V] third value of vf_50
    float field_24;        // +0x24 [V] max camera angle (degrees) of vf_a0; +0x0c is the min
    U8    pad_28[4];
    float field_2c;        // +0x2c [V] region offset x (rotated by the object's locator)
    float field_30;        // +0x30 [V] region offset y (also copied to w)
    float field_34;        // +0x34 [V] region offset z
    U8    field_38;        // +0x38 [V] region centred on the object's locator
    U8    pad_39[0x1b];
    U8    field_54;        // +0x54 [V]
    U8    field_55;        // +0x55 [V]
    U8    pad_56[2];
    float field_58;        // +0x58 [V]
    U8    pad_5c[0x20];
    U32   field_7c;        // +0x7c [V] vf_98 result when sub_07ad750 returns 1
    U32   field_80;        // +0x80 [V] vf_98 result otherwise
    U8    pad_84[5];
    U8    field_89;        // +0x89 [V]
    U8    pad_8a[0x16];
    float field_a0;        // +0xa0 [V] timeout in seconds (sub_07af280)
    U8    pad_a4[0x30];    // size 0xd4 [V] (copied whole by Init)
};

// Script lambda reference copied by interactable-set-override-interaction-lambda.  [V]
struct Unk_InteractLambda
{
    U64 field_00;
    U64 field_08;
    U32 field_10;
    U32 field_14;
    U32 field_18;
    U32 field_1c;
};

struct Unk_InteractRadii      // output of vf_50  [V]
{
    float m_a;   // -1.0 or -0.5
    float m_b;   // 2.5
    float m_c;   // definition +0x20, or 0
};

class NdInteractControl
{
public:
    NdInteractControl();                                             // 0x7ada70
    virtual void     vf_00(Process* pObj);                           // +0x00 0x7ae370 per-frame selection / focus edges
    virtual I32      vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id);   // +0x08 0x7b0040 -1; GetAvailability forwards its arguments [I]
    virtual void     vf_10(Process* pObj, Process* pWho, bool a);     // +0x10 0x7ad6a0 empty (interact-with passes obj, who, false)
    virtual void     vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);   // +0x18 0x7ae340 relocate
    virtual void     vf_20();                                        // +0x20 0x7ae360 empty
    virtual void     vf_28(Process* pObj, Process* pWho, bool a, bool b);  // +0x28 0x7ad5f0 empty (request-interact)
    virtual void     vf_30();                                        // +0x30 0x7ad6b0 empty
    virtual void     vf_38();                                        // +0x38 0x7ad6c0 empty
    virtual U32      vf_40();                                        // +0x40 0x7ad5d0 0
    virtual Unk_Vec4 vf_48(const void* a, const void* b, const float* p);   // +0x48 0x7ac220 splat p[2]
    virtual void     vf_50(Unk_InteractRadii* pOut, const void* a, const void* b, bool alt); // +0x50 0x7acda0
    virtual __m128   vf_58();                                        // +0x58 0x7ae8b0 (0,1,0,0)
    virtual void     vf_60();                                        // +0x60 0x7ad5e0 empty
    virtual U32      vf_68(const void* a, const void* b, const void* c, U32* pOut);   // +0x68 0x7ad5a0
    virtual U32      vf_70();                                        // +0x70 0x7ad5b0 0
    virtual Unk_Vec4 vf_78(Process* pObj, Unk_ProcessHandleRec* pWhoRec, U32 whoId, U32 c);   // +0x78 0x7aebb0 interaction position (sret)
    virtual Unk_Vec4 vf_80(const void* a, const Unk_Vec4* p);        // +0x80 0x7aeba0 *p
    virtual U32      vf_88();                                        // +0x88 0x7ad5c0 0
    virtual void     vf_90();                                        // +0x90 0x7ad6d0 empty
    virtual U32      vf_98(const void* a, Process* pWho);            // +0x98 0x7ad6e0
    virtual float    vf_a0(Process* pObj, Process* pWho);            // +0xa0 0x7aef70 camera-angle weight
    virtual U32      vf_a8();                                        // +0xa8 0x7ad890 0
    virtual void     vf_b0();                                        // +0xb0 0x7adb00 (not reconstructed)
    virtual void     vf_b8() = 0;                                    // +0xb8 no relocation in the image [I]
    virtual void     vf_c0() = 0;                                    // +0xc0 no relocation in the image [I]
    virtual void     vf_c8();                                        // +0xc8 0x7ae8c0 (not reconstructed)
    virtual Unk_InteractDef* vf_d0();                                // +0xd0 0x3a6b0 (shared stub); Init stores its result as the custom definition
    virtual void     vf_d8();                                        // +0xd8 0x3a6c0 (shared stub)
    virtual void     vf_e0(const void* a, Process* pWho);            // +0xe0 0x7ae660
    virtual bool     vf_e8();                                        // +0xe8 0x7ae650 trigger-only flag
    virtual ~NdInteractControl();                                    // +0xf0 D1 0x7adae0 (empty), +0xf8 D0 0x7adaf0

    const Unk_InteractDef* GetDef() const
    {
        return m_pDef ? m_pDef : (const Unk_InteractDef*)sub_0bc4d50(m_defId, 0xf5d942ec, NULL);
    }
    bool IsEnabled() const { return (m_flags & 0xd) == 1; }

    const Unk_InteractDef* sub_07ac430() const;
    bool  sub_07ac190() const;
    I32   sub_07ac1f0() const;
    bool  sub_07ace30() const;
    bool  sub_07ad8a0() const;
    bool  sub_07ae580() const;
    bool  sub_07ae5b0() const;
    void  sub_07ae5f0(StringId32 defId);
    bool  sub_07ae640() const;
    bool  sub_07af1e0() const;
    float sub_07af220() const;
    void  sub_07af250(bool enable, bool scripted);
    bool  sub_07af280() const;
    void  sub_07af2f0(float radius);
    I32   GetAvailability(const void* a, Unk_ProcessHandleRec* pRec, U32 id);   // 0x7ad750
    float sub_07ae710(Process* pObj, U32 screen, const Unk_Vec4* pFrom, const Unk_Vec4* pDir);   // 0x7ae710
    Unk_Vec4 GetInteractionRegion(Process* pInteractable, Process* pWho);   // 0x7ac230
    U32   Init(const NdInteractControl* pOther);   // 0x7ae120
    bool  IsWithinInteractionRadius(Process* pInteractable, Process* pWho); // 0x7acbd0

    StringId32             m_defId;      // +0x08 [V] DC definition id (override-interact-def)
    U32                    pad_0c;
    Unk_InteractDef*       m_pDef;       // +0x10 [V] custom definition (preferred when set)
    I32                    field_18;     // +0x18 [V] -1
    U32                    field_1c;     // +0x1c [V] 0
    I64                    m_selFrame;   // +0x20 [V] frame of the last selection (-1)
    I64                    field_28;     // +0x28 [V] frame stamp (-1)
    I32                    m_time;       // +0x30 [V] Clock tick stamp (sub_07af280)
    // +0x34 flag word [V]: 0x1 initialised [I], 0x4 disabled by code [I], 0x8 disabled by
    // script, 0x10 scripted unavailable, 0x20 trigger only, 0x80 partner enabled; the top
    // nibble survives the constructor.
    U16                    m_flags;      // +0x34
    U16                    pad_36;
    U32                    field_38;     // +0x38 [V] 0
    U32                    field_3c;     // +0x3c [V] 0
    U32                    field_40;     // +0x40 [V] 0
    U32                    pad_44;
    Unk_InteractLambda     m_lambda;     // +0x48 [V] override interaction lambda
    U64                    field_68;     // +0x68 [V] 0 (cleared together with m_lambda)
};

// InteractableActiveSet g_1644540: per screen ('screenIndex < 2') kCapacity handles.
struct InteractableActiveSet
{
    enum { kCapacity = 32 };                 // [N] name; value from the loops (0x200 / 0x10) [V]
    Unk_EffHandle    m_slots[2][kCapacity];  // +0x000 [V]

    InteractableActiveSet();                 // 0x7b0050
    void Clear();                            // 0x7ac0b0
    void sub_07ac110();                      // 0x7ac110 (same body as Clear)
    void Add(Process* pObj, I32 screenIndex);      // 0x7acef0
    void Remove(Process* pObj, I32 screenIndex);   // 0x7ad1a0
    bool sub_07ad8e0(const Process* pObj) const;   // 0x7ad8e0 contained in either screen
};

// Settings object g_1644ad0 (constructor 0x7ab9d0).  [V]
struct Unk_InteractSettings
{
    U64 field_00;
    U8  field_08;      // +0x08 [V] highlight alpha selector (1.0 / 0.4)
    U8  pad_09[7];
    U16 field_10;      // +0x10 [V] 0 (written as a qword with +0x12)
    U8  field_12;      // +0x12 [V] 1
    U8  pad_13[5];
    Unk_InteractSettings();
};

// Lock of the active set, the global right after it (g_1644940; the static initialiser
// releases it and clears +0x10, like the heap locks of unk/memory.h).  [V]
struct Unk_InteractLock
{
    Unk_SpinLock m_lock;
    Unk_InteractLock()
    {
        __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
        m_lock.field_10 = 0;
    }
};

InteractableActiveSet g_1644540;
Unk_InteractLock      g_1644940;
Unk_InteractSettings  g_1644ad0;
extern const char* const g_14dc490[3];   // availability names, index avail + 1 [V]

// Game interface object (g_1524a70.field_00), slot +0x60: default interactor.  [V]
class Unk_GameIfacePlayer
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40(); virtual void vf_48(); virtual void vf_50(); virtual void vf_58();
    virtual Process* vf_60(int index);
    virtual void vf_68(); virtual void vf_70(); virtual void vf_78();
    virtual I32 vf_80(Unk_ProcessHandleRec* pRec, U32 id);    // +0x80 [V] screen index of a player (0x7ad2a0 indexes the active set with it)
};

void sub_07e4650(Process* pObj, const float* pColor, I32 mode);   // nd-game-object.cpp highlight [I]
Unk_ScriptValue sub_07afeb0(int argc, Unk_ScriptValue* argv, const void* self);   // interact-with

static inline NdInteractControl* Unk_InteractOf(Process* pObj)
{
    return (NdInteractControl*)((NdGameObject*)pObj)->vf_1e8();
}

// ---------------------------------------------------------------------------
// Functions
// ---------------------------------------------------------------------------

// @func 0x007ab9d0
Unk_InteractSettings::Unk_InteractSettings()
{
    field_00 = 0;
    field_08 = 0;
    *(U64*)&field_10 = 0;
    field_12 = 1;
}

// @func 0x007b0050
InteractableActiveSet::InteractableActiveSet()
{
}

// @func 0x007ac0b0
void InteractableActiveSet::Clear()
{
    for (int s = 0; s < 2; s++)
        for (int i = 0; i < kCapacity; i++)
        {
            m_slots[s][i].m_pRec = NULL;
            m_slots[s][i].m_id = 0;
        }
}

// @func 0x007ac110
void InteractableActiveSet::sub_07ac110()
{
    for (int s = 0; s < 2; s++)
        for (int i = 0; i < kCapacity; i++)
        {
            m_slots[s][i].m_pRec = NULL;
            m_slots[s][i].m_id = 0;
        }
}

// @func 0x007ac170
void sub_07ac170()
{
}

// @func 0x007ac180
bool sub_07ac180(I32 type)
{
    return (type | 1) == 1;
}

// Interactable kinds that accept the interaction (type -1, 0..3, 11..13).  [V]
// @func 0x007ac190
bool NdInteractControl::sub_07ac190() const
{
    const Unk_InteractDef* pDef = GetDef();
    I32 type = pDef ? pDef->m_type : -1;
    if (sub_07ac180(type))
        return true;
    switch (type)
    {
    case -1: case 2: case 3: case 11: case 12: case 13:
        return true;
    default:
        return false;
    }
}

// @func 0x007ac1f0
I32 NdInteractControl::sub_07ac1f0() const
{
    const Unk_InteractDef* pDef = GetDef();
    return pDef ? pDef->m_type : -1;
}

// @func 0x007ac220
Unk_Vec4 NdInteractControl::vf_48(const void* a, const void* b, const float* p)
{
    return Unk_Vec4(_mm_set1_ps(p[2]));
}

// @func 0x007ac430
const Unk_InteractDef* NdInteractControl::sub_07ac430() const
{
    return GetDef();
}

// @func 0x007acda0
void NdInteractControl::vf_50(Unk_InteractRadii* pOut, const void* a, const void* b, bool alt)
{
    const Unk_InteractDef* pDef = GetDef();
    pOut->m_a = alt ? -1.0f : -0.5f;
    pOut->m_b = 2.5f;
    pOut->m_c = pDef ? pDef->field_20 : 0.0f;
}

// @func 0x007ace30
bool NdInteractControl::sub_07ace30() const
{
    const Unk_InteractDef* pDef = GetDef();
    return pDef ? pDef->field_89 != 0 : false;
}

// Add an object to the active set under its lock.  [V]
// @func 0x007ace70
void sub_07ace70(Process* pObj, I32 screenIndex)
{
    Unk_SpinLockAcquire(&g_1644940.m_lock.m_word);
    g_1644540.Add(pObj, screenIndex);
    Unk_SpinLockRelease(&g_1644940.m_lock.m_word);
}

// Id of a live slot entry, 0 when empty or stale (inlined in Add / Remove) [V].
static inline U32 Unk_SlotId(const Unk_EffHandle& h)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return 0;
    Process* p = h.m_pRec->m_pProcess;
    if (p == NULL || p->field_8c != h.m_id)
        return 0;
    return h.m_id;
}

static const char s_fileInteract[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-interactable.cpp";

// @func 0x007acef0
// Name: InteractableActiveSet::Add [string-evidence: its own assert function name 'Add'
// and message 'InteractableActiveSet::Add(): invalid screen index'].  The last free slot
// is used (original loop keeps overwriting the free index).
void InteractableActiveSet::Add(Process* pObj, I32 screenIndex)
{
    RECON_ASSERTF(screenIndex < 2, "screenIndex < 2", s_fileInteract, "Add", 0x22b,
                  "InteractableActiveSet::Add(): invalid screen index");
    U32 id = pObj->field_8c;
    I32 iFreeSlot = kCapacity;
    for (I32 i = 0; i < kCapacity; i++) {
        U32 cur = Unk_SlotId(m_slots[screenIndex][i]);
        if (cur == id)
            return;
        if (cur == 0)
            iFreeSlot = i;
    }
    if (iFreeSlot < kCapacity) {
        m_slots[screenIndex][iFreeSlot].m_pRec = pObj ? pObj->m_pHandle : NULL;
        m_slots[screenIndex][iFreeSlot].m_id = pObj ? id : 0;
        return;
    }
    RECON_ASSERTF(false, "iFreeSlot < kCapacity", s_fileInteract, "Add", 0x237,
                  "too many interactable objects in close proximity -- increase InteractableActiveSet::kCapacity");
}

// @func 0x007ad060
// INFERRED: remove an object from the active set under its lock (Remove inlined).
void sub_07ad060(Process* pObj, I32 screenIndex)
{
    Unk_SpinLockAcquire(&g_1644940.m_lock.m_word);
    g_1644540.Remove(pObj, screenIndex);
    Unk_SpinLockRelease(&g_1644940.m_lock.m_word);
}

// @func 0x007ad1a0
// Name: InteractableActiveSet::Remove [string-evidence: assert function name 'Remove' and
// message 'InteractableActiveSet::Remove(): invalid screen index'].
void InteractableActiveSet::Remove(Process* pObj, I32 screenIndex)
{
    RECON_ASSERTF(screenIndex < 2, "screenIndex < 2", s_fileInteract, "Remove", 0x241,
                  "InteractableActiveSet::Remove(): invalid screen index");
    U32 id = pObj->field_8c;
    for (I64 i = 0; i < kCapacity; i++) {
        if (Unk_SlotId(m_slots[screenIndex][i]) == id) {
            m_slots[screenIndex][i].m_pRec = NULL;
            m_slots[screenIndex][i].m_id = 0;
            return;
        }
    }
}

static inline __m128 Unk_InteractQuatRotate(__m128 q, __m128 v)
{
    __m128 sv = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(v, 9)), _mm_mul_ps(_mm_permute_ps(q, 9), v));
    __m128 a = _mm_permute_ps(sv, 9);
    __m128 c = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(a, 9)),
                                         _mm_permute_ps(_mm_mul_ps(q, sv), 9)), 9);
    __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), a), c);
    return _mm_add_ps(v, _mm_add_ps(r, r));
}

// @func 0x007ac230
// Name: NdInteractControl::GetInteractionRegion [string-evidence: assert function name,
// expr 'pInteractable && pInteractable->GetInteractControl() == this'].
// Sphere (xyz centre, w radius from vf_48) where the interactor must stand; empty
// (radius FLT_MAX at the origin) for kinds other than 1..6, 10, 11.
Unk_Vec4 NdInteractControl::GetInteractionRegion(Process* pInteractable, Process* pWho)
{
    Unk_Vec4 r(_mm_setr_ps(0.0f, 0.0f, 0.0f, 3.4028235e38f));
    if (!(pInteractable && Unk_InteractOf(pInteractable) == this))
        RECON_ASSERT_FAIL("pInteractable && pInteractable->GetInteractControl() == this",
                          s_fileInteract, "GetInteractionRegion", "", 0xd3);
    const Unk_InteractDef* pDef = GetDef();
    if (pDef == NULL)
        return r;
    U32 type = (U32)pDef->m_type;
    if (type > 11 || !((0xc7eu >> type) & 1) || pInteractable == NULL)
        return r;
    Locator loc = ((NdGameObject*)pInteractable)->m_boundFrame.GetLocatorWs();
    if (!pDef->field_38) {
        Unk_Vec4 ip = vf_78(pInteractable, pWho ? pWho->m_pHandle : NULL, pWho ? pWho->field_8c : 0, 0);
        __m128 y;
        if (pDef->field_14) {
            Locator who = ((NdGameObject*)pWho)->m_boundFrame.GetLocatorWs();
            y = who.m_pos.m;
        } else {
            y = loc.m_pos.m;
        }
        loc.m_pos.m = _mm_blend_ps(ip.m, y, 2);
    }
    __m128 off = _mm_setr_ps(pDef->field_2c, pDef->field_30, pDef->field_34, pDef->field_30);
    __m128 centre = _mm_add_ps(loc.m_pos.m, Unk_InteractQuatRotate(loc.m_rot.m, off));
    Unk_Vec4 rad = vf_48(pInteractable, pWho, (const float*)pDef);
    r.m = _mm_blend_ps(centre, rad.m, 8);
    return r;
}

Locator sub_074a020(I32 screen);   // camera-manager.cpp: camera locator of a screen (asserts in the inlined GetHandle) [V]
bool sub_07ac810(const Locator* pCam, const Unk_Vec4* pTarget, const Unk_Vec4* pFrom,
                 float limitA, float limitB);   // 0x7ac810 view test (not reconstructed)

// @func 0x007acbd0
// Name: NdInteractControl::IsWithinInteractionRadius [string-evidence: assert function
// name, expr 'pInteractable && pInteractable->GetInteractControl() == this'].
// Inside the region sphere and, when definition +0x0c / +0x10 are both positive, the
// interaction point passes the camera view test of the interactor's screen.
bool NdInteractControl::IsWithinInteractionRadius(Process* pInteractable, Process* pWho)
{
    if (!(pInteractable && Unk_InteractOf(pInteractable) == this))
        RECON_ASSERT_FAIL("pInteractable && pInteractable->GetInteractControl() == this",
                          s_fileInteract, "IsWithinInteractionRadius", "", 0x144);
    const Unk_InteractDef* pDef = GetDef();
    if (pDef == NULL)
        return false;
    Unk_Vec4 region = GetInteractionRegion(pInteractable, pWho);
    BoundFrame& bf = ((NdGameObject*)pWho)->m_boundFrame;
    Locator loc = bf.GetLocatorWs();
    __m128 d = _mm_sub_ps(loc.m_pos.m, region.m);
    __m128 rr = UnkV_Splat3(_mm_mul_ps(region.m, region.m));
    if (_mm_movemask_ps(_mm_cmplt_ps(UnkV_Dot3(d, d), rr)) != 0xf)
        return false;
    if (!(pDef->field_0c > 0.0f) || !(pDef->field_10 > 0.0f))
        return true;
    Unk_Vec4 ip = vf_78(pInteractable, NULL, 0, 0);
    I32 screen = ((Unk_GameIfacePlayer*)g_1524a70.field_00)->vf_80(pWho ? pWho->m_pHandle : NULL,
                                                                   pWho ? pWho->field_8c : 0);
    Locator cam = sub_074a020(screen);
    Unk_Vec4 from = bf.GetLocatorWs().m_pos;
    return sub_07ac810(&cam, &ip, &from, pDef->field_0c, pDef->field_10);
}

// @func 0x007ac450
// INFERRED: angle in degrees (clamped to [0, 180]) between the locator's z axis and the
// direction from the locator to *pPos (the reversed axis when the point coincides).
float sub_07ac450(const Locator* pLoc, const Unk_Vec4* pPos)
{
    __m128 q = _mm_loadu_ps((const float*)&pLoc->m_rot);
    __m128 x = UnkV_Splat0(q), z = UnkV_Splat2(q), y = UnkV_Splat1(q), w = UnkV_Splat3(q);
    __m128 qq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    __m128 fwd = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    fwd = _mm_add_ps(_mm_add_ps(fwd, fwd), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    __m128 d = _mm_sub_ps(_mm_loadu_ps((const float*)pPos), _mm_loadu_ps((const float*)&pLoc->m_pos));
    __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_sub_ps(_mm_setzero_ps(), fwd));
    float cosA = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(dir, fwd)));
    float deg = acosf(cosA) * 57.29578f;
    deg = deg > 0.0f ? deg : 0.0f;
    return deg < 180.0f ? deg : 180.0f;
}

// @func 0x007ae120
// Name: NdInteractControl::Init [string-evidence: assert function name 'Init', expr
// '!m_initialized', message 'Attempt to re-initialize an NdInteractControl'].
// Copies another control (all but field_68); a custom definition is duplicated into the
// storage returned by vf_d0.  Always returns 0.
U32 NdInteractControl::Init(const NdInteractControl* pOther)
{
    if (this == pOther)
        return 0;
    RECON_ASSERTF(!(m_flags & 1), "!m_initialized", s_fileInteract, "Init", 0x336,
                  "Attempt to re-initialize an NdInteractControl");
    m_defId = pOther->m_defId;
    field_18 = pOther->field_18;
    m_pDef = pOther->m_pDef;
    field_1c = pOther->field_1c;
    m_selFrame = pOther->m_selFrame;
    field_28 = pOther->field_28;
    m_time = pOther->m_time;
    m_flags = pOther->m_flags;
    field_38 = pOther->field_38;
    field_3c = pOther->field_3c;
    field_40 = pOther->field_40;
    m_lambda = pOther->m_lambda;
    if (pOther->m_pDef) {
        m_pDef = vf_d0();
        if (m_pDef)
            *m_pDef = *pOther->m_pDef;
    }
    return 0;
}

class StringIdSelection;
StringIdSelection* sub_0a73e90();                                            // debug object selection [I]
bool sub_001b080(StringIdSelection* pSel, Unk_ProcessHandleRec* pRec, U32 id);  // selected (true for none) [I]

// @func 0x007ae370
// vf_00: per-frame edge detection.  Flag 0x2 = selected this or last frame, 0x200 = focus
// (field_28) this or last frame; on a rising edge sends script message 0x56f1612 /
// 0x15f55abd with the object's id.  Only when the object is initialised.
void NdInteractControl::vf_00(Process* pObj)
{
    U16 flags = m_flags;
    if (!(flags & 1))
        return;
    U64 frame = *(const U64*)((const U8*)g_1524a70.field_18 + 0x38);
    bool enabled = (flags & 0xd) == 1;
    U64 dSel = frame - m_selFrame;
    bool sel = dSel < 2 && enabled;
    bool focus = (U64)(frame - field_28) < 2 && enabled;
    if ((U32)((flags >> 1) & 1) != (U32)sel && enabled && dSel <= 1) {
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_value = 0; p0.m_type = 3; *(U32*)&p0.m_value = pObj->field_a8;
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0777390(&g_1642b90, 0x56f1612, &p0, &p1, &p2, &p3);
        flags = m_flags;
    }
    if ((U32)((flags >> 9) & 1) != (U32)focus && focus) {
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_value = 0; p0.m_type = 3; *(U32*)&p0.m_value = pObj->field_a8;
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0777390(&g_1642b90, 0x15f55abd, &p0, &p1, &p2, &p3);
        flags = m_flags;
    }
    m_flags = (U16)((flags & ~0x202) | (focus << 9) | (sel << 1));
    if (((const U8*)&g_1644ad0)[7]) {
        // UNRESOLVED: debug display; the position from vf_78 is computed and dropped.
        StringIdSelection* pSel = sub_0a73e90();
        if (pObj) {
            if (sub_001b080(pSel, pObj->m_pHandle, pObj->field_8c))
                vf_78(pObj, NULL, 0, 0);
        } else {
            sub_001b080(pSel, NULL, 0);
        }
    }
}

// @func 0x007aef70
// vf_a0: weight from the angle (degrees) between the camera's forward axis of the
// player's screen and the direction to the interaction position: 1 outside
// [def+0x0c, def+0x24], blending to 1.2 at the max angle.  1 when not applicable.
float NdInteractControl::vf_a0(Process* pObj, Process* pWho)
{
    const Unk_InteractDef* pDef = GetDef();
    float maxA = pDef->field_24;
    if (!(maxA > 0.0f) || pWho == NULL)
        return 1.0f;
    float minA = pDef->field_0c;
    if (!(minA < maxA) || !(minA > 0.0f) || pObj == NULL)
        return 1.0f;
    if (pWho->field_30 != 0xa5a63e9b || !IsEnabled())
        return 1.0f;
    I32 screen = ((Unk_GameIfacePlayer*)g_1524a70.field_00)->vf_80(pWho->m_pHandle, pWho->field_8c);
    __m128 camPos = sub_074a020(screen).m_pos.m;
    __m128 q = sub_074a020(screen).m_rot.m;
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 qq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    __m128 fwd = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    fwd = _mm_add_ps(_mm_add_ps(fwd, fwd), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    Unk_Vec4 ip = vf_78(pObj, pWho->m_pHandle, pWho->field_8c, 0);
    __m128 d = _mm_sub_ps(ip.m, camPos);
    __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_sub_ps(_mm_setzero_ps(), fwd));
    float ang = acosf(_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(fwd, dir)))) * 57.29578f;
    minA = pDef->field_0c;
    if (ang < minA || !(pDef->field_24 >= ang))
        return 1.0f;
    float t = (ang - minA) / (pDef->field_24 - minA);
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    return (1.0f - t) + t * 1.2f;
}

// @func 0x007ae660
// vf_e0: when the interactor is a process of type 0xa5a63e9b, notify the game interface
// (slot +0x80 with its handle) and clear flag 0x400; stamp field_38 from the game
// globals; for definitions of kind -1 / 0 / 1 forward to vf_98.
void NdInteractControl::vf_e0(const void* a, Process* pWho)
{
    if (pWho && pWho->field_30 == 0xa5a63e9b) {
        ((Unk_GameIfacePlayer*)g_1524a70.field_00)->vf_80(pWho->m_pHandle, pWho->field_8c);
        m_flags &= ~0x400;
    }
    field_38 = *(const U32*)((const U8*)g_1524a70.field_18 + 0x58);
    if (a) {
        const Unk_InteractDef* pDef = GetDef();
        if (pDef && (pDef->m_type | 1) == 1)
            vf_98(a, pWho);
    }
}

// @func 0x007ad2a0
// INFERRED: number of live entries in the active set of the player's screen (0 unless
// pPlayer is a player process, type 0xa5a63e9b).
U32 sub_07ad2a0(Process* pPlayer)
{
    Unk_SpinLockAcquire(&g_1644940.m_lock.m_word);
    U32 n = 0;
    if (pPlayer && pPlayer->field_30 == 0xa5a63e9b) {
        I32 screen = ((Unk_GameIfacePlayer*)g_1524a70.field_00)->vf_80(pPlayer->m_pHandle, pPlayer->field_8c);
        for (I32 i = 0; i < InteractableActiveSet::kCapacity; i++) {
            const Unk_EffHandle& h = g_1644540.m_slots[screen][i];
            if (Unk_ProcessFromHandle(h.m_pRec, h.m_id) != NULL)
                n++;
        }
    }
    Unk_SpinLockRelease(&g_1644940.m_lock.m_word);
    return n;
}

// @func 0x007ad410
// INFERRED: copy up to maxCount live processes of the player's screen into pOut; returns
// the number copied.
I32 sub_07ad410(Process* pPlayer, I32 maxCount, Process** pOut)
{
    Unk_SpinLockAcquire(&g_1644940.m_lock.m_word);
    I32 n = 0;
    if (pPlayer && pPlayer->field_30 == 0xa5a63e9b) {
        I32 screen = ((Unk_GameIfacePlayer*)g_1524a70.field_00)->vf_80(pPlayer->m_pHandle, pPlayer->field_8c);
        for (I64 i = 0; i < InteractableActiveSet::kCapacity; i++) {
            const Unk_EffHandle& h = g_1644540.m_slots[screen][i];
            Process* p = Unk_ProcessFromHandle(h.m_pRec, h.m_id);
            if (p == NULL)
                continue;
            if (n >= maxCount)
                break;
            pOut[n++] = p;
        }
    }
    Unk_SpinLockRelease(&g_1644940.m_lock.m_word);
    return n;
}

// @func 0x007ad750
// Name: NdInteractControl::GetAvailability [string-evidence: assert function name
// 'GetAvailability', expr 'avail >= kInteractableInvalid && avail <= kInteractableAvailable',
// message 'NdInteractControl::GetAvailability(): Invalid availability value'].
// -1 invalid / unavailable, 0 not available now, 1 available; a scripted-unavailable
// (0x10) or available-by-code object times out after definition +0xa0 seconds.
I32 NdInteractControl::GetAvailability(const void* a, Unk_ProcessHandleRec* pRec, U32 id)
{
    I32 avail = vf_08(a, pRec, id);
    if (!IsEnabled())
        return -1;
    if (avail != 0) {
        if (avail != 1) {
            if ((U32)(avail + 1) < 3)
                return -1;
            RECON_ASSERTF(false, "avail >= kInteractableInvalid && avail <= kInteractableAvailable",
                          s_fileInteract, "GetAvailability", 0x6b3,
                          "NdInteractControl::GetAvailability(): Invalid availability value");
            return avail;
        }
        if (!(m_flags & 0x10))
            return 1;
    }
    const Unk_InteractDef* pDef = GetDef();
    if (pDef == NULL || m_time == 0)
        return 0;
    float timeout = pDef->field_a0;
    if (!(timeout > 0.0f))
        return 0;
    float elapsed = (float)(*(const I32*)((const U8*)g_1524a70.field_18 + 0xa0) - m_time) / 300.0f;
    return elapsed > timeout ? -1 : 0;
}

// @func 0x007ad8e0
bool InteractableActiveSet::sub_07ad8e0(const Process* pObj) const
{
    for (I64 i = 0; i < kCapacity; i++)
        if (Unk_ProcessFromHandle(m_slots[0][i].m_pRec, m_slots[0][i].m_id) == pObj)
            return true;
    for (I64 i = 0; i < kCapacity; i++)
        if (Unk_ProcessFromHandle(m_slots[1][i].m_pRec, m_slots[1][i].m_id) == pObj)
            return true;
    return false;
}

// Availability name for debug output.  [V]
// @func 0x007ad580
const char* sub_07ad580(I32 avail)
{
    if ((U32)(avail + 1) <= 2)
        return g_14dc490[avail + 1];
    return "???";
}

// @func 0x007ad5a0
U32 NdInteractControl::vf_68(const void* a, const void* b, const void* c, U32* pOut)
{
    if (pOut)
        *pOut = 0;
    return 0;
}

// @func 0x007ad5b0
U32 NdInteractControl::vf_70()
{
    return 0;
}

// @func 0x007ad5c0
U32 NdInteractControl::vf_88()
{
    return 0;
}

// @func 0x007ad5d0
U32 NdInteractControl::vf_40()
{
    return 0;
}

// @func 0x007ad5e0
void NdInteractControl::vf_60()
{
}

// @func 0x007ad5f0
void NdInteractControl::vf_28(Process* pObj, Process* pWho, bool a, bool b)
{
}

// Send event 0x34c6c9de (no arguments) to an object after calling the receiver's slot +0x10.
// UNRESOLVED: receiver type (polymorphic, slot +0x10).
class Unk_InteractNotifier
{
public:
    virtual void vf_00(); virtual void vf_08();
    virtual void vf_10();
};
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);   // tu_1205.cpp send now

// @func 0x007ad600
void sub_07ad600(Unk_InteractNotifier* pThis, Process* pObj)
{
    pThis->vf_10();
    if (pObj)
    {
        Unk_BoxedValue r, p0, p1, p2, p3;
        p0.m_value = 0; p0.m_type = 0;
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0a71ca0(&r, NULL, 0, 0x34c6c9de, pObj->m_pHandle, pObj->field_8c, &p0, &p1, &p2, &p3);
    }
}

// @func 0x007ad6a0
void NdInteractControl::vf_10(Process* pObj, Process* pWho, bool a)
{
}

// @func 0x007ad6b0
void NdInteractControl::vf_30()
{
}

// @func 0x007ad6c0
void NdInteractControl::vf_38()
{
}

// @func 0x007ad6d0
void NdInteractControl::vf_90()
{
}

// @func 0x007ad6e0
U32 NdInteractControl::vf_98(const void* a, Process* pWho)
{
    U32 r = GetAvailability(a, pWho ? pWho->m_pHandle : NULL, pWho ? pWho->field_8c : 0);
    const Unk_InteractDef* pDef = GetDef();
    if (!pDef)
        return 0;
    return r == 1 ? pDef->field_7c : pDef->field_80;
}

// @func 0x007ad890
U32 NdInteractControl::vf_a8()
{
    return 0;
}

// @func 0x007ad8a0
bool NdInteractControl::sub_07ad8a0() const
{
    const Unk_InteractDef* pDef = GetDef();
    return pDef ? pDef->field_55 != 0 : false;
}

// @func 0x007ada70
NdInteractControl::NdInteractControl()
{
    m_defId = 0;
    m_pDef = NULL;
    field_18 = -1;
    field_1c = 0;
    field_28 = -1;
    m_selFrame = -1;
    m_time = 0;
    m_flags = (m_flags & 0xf000) | 0x80;
    field_38 = 0;
    field_3c = 0;
    field_40 = 0;
    m_lambda.field_00 = 0;
    m_lambda.field_08 = 0;
    m_lambda.field_10 = 0;
    m_lambda.field_14 = 0;
    m_lambda.field_18 = 0;
    m_lambda.field_1c = 0;
    field_68 = 0;
}

// @func 0x007adaf0 sym=_ZN17NdInteractControlD0Ev
// @func 0x007adae0 sym=_ZN17NdInteractControlD1Ev
NdInteractControl::~NdInteractControl()
{
}

// @func 0x007ae340
void NdInteractControl::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t p = (uintptr_t)m_pDef;
    if (p < hi && p >= lo && p != 0)
        m_pDef = (Unk_InteractDef*)(p + delta);
}

// @func 0x007ae360
void NdInteractControl::vf_20()
{
}

// Selected during the current or the previous frame and enabled.  [V]
// @func 0x007ae580
bool NdInteractControl::sub_07ae580() const
{
    U64 frame = *(const U64*)((const U8*)g_1524a70.field_18 + 0x38);
    if (frame - (U64)m_selFrame <= 1)
        return IsEnabled();
    return false;
}

// @func 0x007ae5b0
bool NdInteractControl::sub_07ae5b0() const
{
    U64 frame = *(const U64*)((const U8*)g_1524a70.field_18 + 0x38);
    if (frame - (U64)field_28 <= 1)
        return IsEnabled();
    return false;
}

// @func 0x007ae5e0
const void* sub_07ae5e0(StringId32 defId)
{
    return sub_0bc4d50(defId, 0xf5d942ec, NULL);
}

// @func 0x007ae5f0
void NdInteractControl::sub_07ae5f0(StringId32 defId)
{
    if (sub_0bc4d50(defId, 0xf5d942ec, NULL))
        m_defId = defId;
    else
        sub_0776d40(&g_1642b90, "override-interact-def %s not found\n", "");
}

// @func 0x007ae640
bool NdInteractControl::sub_07ae640() const
{
    return IsEnabled();
}

// @func 0x007ae650
bool NdInteractControl::vf_e8()
{
    return (m_flags & 0x20) != 0;
}

// @func 0x007ae8b0
__m128 NdInteractControl::vf_58()
{
    return _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x007aeba0
Unk_Vec4 NdInteractControl::vf_80(const void* a, const Unk_Vec4* p)
{
    return *p;
}

// @func 0x007af1e0
bool NdInteractControl::sub_07af1e0() const
{
    const Unk_InteractDef* pDef = GetDef();
    return pDef ? pDef->field_54 != 0 : false;
}

// @func 0x007af220
float NdInteractControl::sub_07af220() const
{
    const Unk_InteractDef* pDef = GetDef();
    return pDef ? pDef->field_58 : 0.0f;
}

// Enable or disable: by script (flag 0x8) or by code (flag 0x4).  [V]
// @func 0x007af250
void NdInteractControl::sub_07af250(bool enable, bool scripted)
{
    U16 off = (U16)(enable ^ 1);
    if (scripted)
        m_flags = (m_flags & ~8) + off * 8;
    else
        m_flags = (m_flags & ~4) + off * 4;
}

// Stamp older than the definition's timeout (ticks are 1/300 s).  [V]
// @func 0x007af280
bool NdInteractControl::sub_07af280() const
{
    const Unk_InteractDef* pDef = GetDef();
    if (pDef && m_time != 0 && pDef->field_a0 > 0.0f)
    {
        float elapsed = (float)(g_1524a70.field_18->field_90.m_frame - m_time) / 300.0f;
        if (elapsed > pDef->field_a0)
            return true;
    }
    return false;
}

// @func 0x007af2f0
void NdInteractControl::sub_07af2f0(float radius)
{
    if (m_pDef)
        m_pDef->m_radius = radius;
}

// ---------------------------------------------------------------------------
// Script natives
// ---------------------------------------------------------------------------

static void Unk_NotInteractable(ScriptArgIterator& it, Process* pObj)
{
    sub_0776d40(&g_1642b90, "%s: Object '%s' is not interactable\n", it.sub_0811900(), pObj->vf_30());
}

// @func 0x007af300
static Unk_ScriptValue sub_07af300(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 colorId = it.sub_0811a90(0, g_1520714);
    const float* pColor = (const float*)it.sub_0811b90(g_1647b94, g_1520714);
    I32 m = it.sub_08119f0(0, g_1520714);
    I32 mode = (m == 1) ? 1 : (m == 2) * 2;

    if (!pObj || (colorId == 0 && pColor == NULL))
    {
        sub_0776d40(&g_1642b90, "%s: invalid color", it.sub_0811900());
        return Unk_SV(0);
    }

    float color[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    float alpha;
    if (pColor)
    {
        color[0] = pColor[0];
        color[1] = pColor[1];
        color[2] = pColor[2];
        alpha = pColor[3];
    }
    else
    {
        alpha = g_1644ad0.field_08 ? 1.0f : 0.4f;
        static const float s_r[2] = { 0.48f, 0.93f };
        static const float s_b[2] = { 0.91f, 0.38f };
        int i = colorId == 0x78559f14;
        color[0] = s_r[i];
        color[1] = 0.8f;
        color[2] = s_b[i];
    }
    color[3] = alpha;
    sub_07e4650(pObj, color, mode);
    return Unk_SV(1);
}

// @func 0x007af480
static Unk_ScriptValue sub_07af480(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    if (pObj)
    {
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
            pCtrl->m_flags &= ~8;
        else
            Unk_NotInteractable(it, pObj);
    }
    return Unk_SV(0);
}

// @func 0x007af530
static Unk_ScriptValue sub_07af530(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    if (pObj)
    {
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
            pCtrl->m_flags |= 8;
        else
            Unk_NotInteractable(it, pObj);
    }
    return Unk_SV(0);
}

// @func 0x007af5e0
static Unk_ScriptValue sub_07af5e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    bool b = it.sub_08119d0(true, g_1520714);
    if (pObj)
    {
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
            pCtrl->m_flags = (pCtrl->m_flags & ~0x10) | (b << 4);
        else
            Unk_NotInteractable(it, pObj);
    }
    return Unk_SV(0);
}

// @func 0x007af6c0
static Unk_ScriptValue sub_07af6c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    U64 r = 0;
    if (pObj)
    {
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
            r = (pCtrl->m_flags >> 4) & 1;
        else
            Unk_NotInteractable(it, pObj);
    }
    return Unk_SV(r);
}

// @func 0x007af780
static Unk_ScriptValue sub_07af780(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    U64 r = 0;
    if (pObj)
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
            r = pCtrl->IsEnabled();
    return Unk_SV(r);
}

// @func 0x007af810
static Unk_ScriptValue sub_07af810(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    bool b = it.sub_08119d0(true, g_1520714);
    if (pObj)
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
            pCtrl->m_flags = (pCtrl->m_flags & ~0x20) | (b << 5);
    return Unk_SV(0);
}

// @func 0x007af8c0
static Unk_ScriptValue sub_07af8c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    U64 r = 0;
    if (pObj)
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
            r = pCtrl->vf_e8();
    return Unk_SV(r);
}

// @func 0x007af950
static Unk_ScriptValue sub_07af950(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    U64 r = 0;
    if (pObj)
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
            r = pCtrl->sub_07ae580();
    return Unk_SV(r);
}

// @func 0x007af9f0
static Unk_ScriptValue sub_07af9f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    bool b = it.sub_08119d0(true, g_1520714);
    if (pObj)
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
            pCtrl->m_flags = (pCtrl->m_flags & ~0x80) | (b << 7);
    return Unk_SV(0);
}

// @func 0x007afaa0
static Unk_ScriptValue sub_07afaa0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    U64 r = 0;
    if (pObj)
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
            r = (pCtrl->m_flags >> 7) & 1;
    return Unk_SV(r);
}

// @func 0x007afb20
static Unk_ScriptValue sub_07afb20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 defId = it.NextStringId(g_1520710, g_1520714);
    if (pObj && defId != 0)
    {
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
            pCtrl->sub_07ae5f0(defId);
    }
    return Unk_SV(0);
}

// @func 0x007afbf0
static Unk_ScriptValue sub_07afbf0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    const Unk_InteractLambda* pLambda = (const Unk_InteractLambda*)it.sub_0811b70(0, g_1520714);
    if (pObj && pLambda)
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
            pCtrl->m_lambda = *pLambda;
    return Unk_SV(0);
}

// @func 0x007afcb0
static Unk_ScriptValue sub_07afcb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    float radius = it.NextFloat(0.0f, g_1520714);
    if (pObj)
    {
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
        {
            if (pCtrl->m_pDef)
                pCtrl->m_pDef->m_radius = radius;
            else
                sub_0776d40(&g_1642b90, "%s: Object '%s' does not have a custom interactable def!\n",
                            it.sub_0811900(), pObj->vf_30());
        }
    }
    return Unk_SV(0);
}

// @func 0x007afd90
static Unk_ScriptValue sub_07afd90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    Process* pWho = it.sub_0812890(g_1647b94, g_1520714);
    bool a = it.sub_08119d0(false, g_1520714);
    bool b = it.sub_08119d0(false, g_1520714);
    if (!pWho)
        pWho = ((Unk_GameIfacePlayer*)g_1524a70.field_00)->vf_60(0);
    if (pObj)
    {
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
            pCtrl->vf_28(pObj, pWho, a, b);
        else
            Unk_NotInteractable(it, pObj);
    }
    return Unk_SV(0);
}

void* sub_0aa82a0(U32 screen);                          // view of a screen [I]
bool  sub_0aaa8a0(void* pView, const Unk_Vec4* pSphere); // sphere visible in the view [I]

// @func 0x007ae710
// INFERRED: selection cost of this interactable for an interactor at *pFrom looking
// along *pDir: the angle (degrees) between pDir and the direction to the interaction
// position (vf_78), FLT_MAX when disabled or (unless definition +0x88 is set) not visible
// on the screen's view; scaled by definition +0x3c while it was selected last frame.
float NdInteractControl::sub_07ae710(Process* pObj, U32 screen, const Unk_Vec4* pFrom, const Unk_Vec4* pDir)
{
    const U8* pDef = (const U8*)GetDef();
    if (pObj == NULL || pDef == NULL || !IsEnabled())
        return 3.4028235e38f;
    void* pView = sub_0aa82a0(screen);
    Unk_Vec4 sphere = sub_07dcbe0((NdGameObject*)pObj);
    Unk_Vec4 pos = vf_78(pObj, NULL, 0, 0);
    __m128 dir = _mm_loadu_ps((const float*)pDir);
    __m128 d = _mm_sub_ps(pos.m, _mm_loadu_ps((const float*)pFrom));
    __m128 n = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_sub_ps(_mm_setzero_ps(), dir));
    float ang = acosf(_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(dir, n))));
    if (pDef[0x88] == 0 && !sub_0aaa8a0(pView, &sphere))
        return 3.4028235e38f;
    ang *= 57.29578f;
    U64 frame = *(const U64*)((const U8*)g_1524a70.field_18 + 0x38);
    if ((U64)(frame - m_selFrame) <= 1 && IsEnabled())
        ang *= *(const float*)(pDef + 0x3c);
    return ang;
}

// @func 0x007afeb0
// Name: DB '$script::interact-with' [string-evidence: native registration].
// (interact-with obj [who]): vf_10 on the control, then send event 0x34c6c9de to obj.
Unk_ScriptValue sub_07afeb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    Process* pWho = it.sub_0812890(g_1647b94, g_1520714);
    if (!pWho)
        pWho = ((Unk_GameIfacePlayer*)g_1524a70.field_00)->vf_60(0);
    if (pObj)
    {
        if (NdInteractControl* pCtrl = Unk_InteractOf(pObj))
        {
            pCtrl->vf_10(pObj, pWho, false);
            Unk_BoxedValue r, p0, p1, p2, p3;
            p0.m_value = 0; p0.m_type = 0;
            p1.m_value = 0; p1.m_type = 0;
            p2.m_value = 0; p2.m_type = 0;
            p3.m_value = 0; p3.m_type = 0;
            sub_0a71ca0(&r, NULL, 0, 0x34c6c9de, pObj->m_pHandle, pObj->field_8c, &p0, &p1, &p2, &p3);
        }
        else
            Unk_NotInteractable(it, pObj);
    }
    return Unk_SV(0);
}

// @func 0x007b0040
I32 NdInteractControl::vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id)
{
    return -1;
}

// ---------------------------------------------------------------------------
// Static initialisation: active set, its lock, settings (above), native registration.
// ---------------------------------------------------------------------------
Unk_ScriptNativeRecord g_1644af0, g_1644b08, g_1644b20, g_1644b38, g_1644b50, g_1644b68,
    g_1644b80, g_1644b98, g_1644bb0, g_1644bc8, g_1644be0, g_1644bf8, g_1644c10, g_1644c28,
    g_1644c40, g_1644c58;

// @func 0x007b0560 sym=_GLOBAL__sub_I_nd_interactable.cpp
static struct Unk_InteractRegistrar
{
    Unk_InteractRegistrar()
    {
        RECON_REGISTER_NATIVE(g_1644af0, "interactable-highlight", sub_07af300);
        RECON_REGISTER_NATIVE(g_1644b08, "interactable-enable", sub_07af480);
        RECON_REGISTER_NATIVE(g_1644b20, "interactable-disable", sub_07af530);
        RECON_REGISTER_NATIVE(g_1644b38, "interactable-set-unavailable", sub_07af5e0);
        RECON_REGISTER_NATIVE(g_1644b50, "interactable-scripted-unavailable?", sub_07af6c0);
        RECON_REGISTER_NATIVE(g_1644b68, "interactable-enabled?", sub_07af780);
        RECON_REGISTER_NATIVE(g_1644b80, "interactable-set-trigger-only", sub_07af810);
        RECON_REGISTER_NATIVE(g_1644b98, "interactable-trigger-only?", sub_07af8c0);
        RECON_REGISTER_NATIVE(g_1644bb0, "interactable-selected?", sub_07af950);
        RECON_REGISTER_NATIVE(g_1644bc8, "interactable-set-partner-enabled", sub_07af9f0);
        RECON_REGISTER_NATIVE(g_1644be0, "interactable-partner-enabled?", sub_07afaa0);
        RECON_REGISTER_NATIVE(g_1644bf8, "override-interact-def", sub_07afb20);
        RECON_REGISTER_NATIVE(g_1644c10, "interactable-set-override-interaction-lambda", sub_07afbf0);
        RECON_REGISTER_NATIVE(g_1644c28, "interactable-set-interact-radius", sub_07afcb0);
        RECON_REGISTER_NATIVE(g_1644c40, "request-interact", sub_07afd90);
        RECON_REGISTER_NATIVE(g_1644c58, "interact-with", sub_07afeb0);
    }
} s_interactRegistrar;
