// t1ps4/src/game/interactable/melee-interactable.cpp (TU 360, 0x2d3370..0x2d3a9b, 20 functions).
// Reconstruction by opus55-speech-1.  Path and the names DetermineAvailability /
// GetBaseCost from the assert strings.
//
// Two interact controls for melee interactions with a character (the interactable is
// the character, pSelf): a base one (vtable 0x14a25d0) and a derived one (vtable
// 0x14a26f8) that also tracks which of three prompts applies (+0x68).  Both derive from
// the game's interact control of interactable.cpp (TU 359, vtable slots +0x78, +0xb8,
// +0xc0, +0xc8, +0xe0, +0xe8 and a new +0x100), declared below as Unk_GameInteractControl
// until that TU is reconstructed.  Costs: the base cost of vf_c8 lowered by 10, 20 or 30
// times pi.
//
// Class names are INFERRED from the file name.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/game-object.h"      // sub_07be670
#include "unk/nd-interactable.h"  // NdInteractControl
#include "unk/startup.h"          // g_156a488

#define MELEE_INTERACTABLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/melee-interactable.cpp"

static const float kPi = 3.14159265f;

// interactable.cpp (TU 359, not reconstructed): the game-side interact control.
class Unk_GameInteractControl : public NdInteractControl
{
public:
    virtual ~Unk_GameInteractControl() {}
    virtual Unk_Vec4 vf_78(Process* pObj, Unk_ProcessHandleRec* pWhoRec, U32 whoId, U32 c);   // 0x2d2ef0
    virtual void     vf_b8(const void* a, const void* b, bool c, bool d, bool e);              // 0x2d1c70
    virtual void     vf_c0();                                                                 // 0x2d22f0
    virtual __m128   vf_c8(const void* a, const void* b, U32 c);                              // 0x2d2b90
    virtual void     vf_e0(const void* a, Process* pWho);                                     // 0x2d20d0
    virtual bool     vf_e8();                                                                 // 0x2d1c50
    virtual bool     vf_100();                                                                // 0x2d28b0
};

// Player (player.cpp): the two melee components reached here [I].
class Unk_PlayerMeleeA
{
public:
    virtual void v00(); virtual void v08(); virtual void v10(); virtual void v18();
    virtual void v20(); virtual void v28(); virtual void v30(); virtual void v38();
    virtual void v40(); virtual void v48(); virtual void v50(); virtual void v58();
    virtual void v60(); virtual void v68();
    virtual bool CanTarget(void* pChar);   // +0x70 [I]
};
struct Unk_PlayerMeleeView
{
    U8                pad_00[0x1158];
    Unk_PlayerMeleeA* m_p1158;   // +0x1158 [V]
    U8                pad_1160[0x10];
    void*             m_p1170;   // +0x1170 [V] slot 0x268 (char) -> bool
};
Unk_PlayerMeleeView* sub_049c950(Process* p);   // player.cpp: checked downcast to the player [I]
Process*             GetPlayer(int index);       // player.cpp
bool                 sub_049e590(Process* pPlayer);

void* sub_0095ba0(void* pChar);   // npc.cpp: checked downcast to Npc [I]

// The melee manager object g_15ff120 (two virtual slots and per-player counters) [I].
class Unk_MeleeMgr
{
public:
    virtual void v00(); virtual void v08(); virtual void v10(); virtual void v18();
    virtual void v20(); virtual void v28(); virtual void v30();
    virtual void SetValue(StringId32 id, float value);   // +0x38 [I]
    virtual void v40();
    virtual void SetFrame(StringId32 id, BoundFrame frame);   // +0x48 [I]

    U8  pad_08[0x5cc];
    I32 m_count[4];   // +0x5d4 [V] indexed by the local net player
    I32 m_limit[4];   // +0x5e4 [V]
};
extern Unk_MeleeMgr g_15ff120;

struct Unk_NetPlayerTracker
{
    U8  pad_00[0x214];
    I32 m_index;   // +0x214 [V]
};
extern uint8_t g_15d5d40[];
extern uint8_t g_15dee08[];   // net game state; byte +0x32 set in network games [I]
Unk_NetPlayerTracker* GetMeNetPlayerTracker(void* pMgr, int a);

// g_156a488 (unk/startup.h): its slot 0x128 reports a melee-capable mode [I].
typedef bool (*Unk_Bool0Fn)(void*);

template <typename Fn>
static inline Fn Unk_Slot(void* p, size_t offset)
{
    return (*(Fn**)p)[offset / sizeof(void*)];
}

static inline Unk_PlayerMeleeView* Unk_MeleePlayer(Process* p) { return sub_049c950(p); }

static inline bool Unk_PlayerCanMelee(Unk_PlayerMeleeView* pPlayer, void* pSelf)
{
    typedef bool (*Fn)(void*, void*);
    return Unk_Slot<Fn>(pPlayer->m_p1170, 0x268)(pPlayer->m_p1170, pSelf);
}

static inline I32 Unk_LocalNetIndex()
{
    Unk_NetPlayerTracker* pTracker = GetMeNetPlayerTracker(g_15d5d40, 0);
    return pTracker ? pTracker->m_index : 0;
}

class Unk_MeleeInteractControl : public Unk_GameInteractControl
{
public:
    virtual ~Unk_MeleeInteractControl();
    virtual I32    vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id);
    virtual void   vf_10(Process* pObj, Process* pWho, bool a);
    virtual void   vf_20(Process* pObj);
    virtual void   vf_28(Process* pObj, Process* pWho, bool a, bool b);
    virtual __m128 vf_58(const void* a, const void* b);
    virtual void   vf_60(const void* a, const void* b, U32 c, bool d);
    virtual U32    vf_98(const void* a, Process* pWho);
    virtual U32    vf_a8();
    virtual U32    vf_108(Process* pObj);   // Init [I]
    virtual StringId32 vf_110();             // prompt / melee id

    void sub_02d3410();
};

class Unk_MeleeInteractControl2 : public Unk_MeleeInteractControl
{
public:
    virtual ~Unk_MeleeInteractControl2();
    virtual __m128 vf_58(const void* a, const void* b);
    virtual U32    vf_98(const void* a, Process* pWho);
    virtual U32    vf_108(Process* pObj);
    virtual StringId32 vf_110();

    I32 m_state;   // +0x68 [V] 0, 1 or 2
};

// @func 0x002d3370
U32 Unk_MeleeInteractControl::vf_108(Process* pObj)
{
    Unk_SpawnInfo_14ed1f0 info(pObj->field_30);
    StringId32 defId = sub_0095ba0(pObj) == NULL ? 0x5fd9c180 : 0x119bbb9e;
    NdInteractControl::vf_b0(pObj, &info, defId, true, true);
    sub_07af250(true, false);
    return 0;
}

// @func 0x002d3410
void Unk_MeleeInteractControl::sub_02d3410()
{
    sub_07af250(false, false);
}

// @func 0x002d3420
U32 Unk_MeleeInteractControl::vf_a8()
{
    return 0;
}

// @func 0x002d3430
// In a melee-capable mode (or a network game): push this control's id to the melee
// manager with 1.0 and the object's bound frame.
void Unk_MeleeInteractControl::vf_60(const void* a, const void* b, U32 c, bool d)
{
    Process* pObj = (Process*)a;
    if (!Unk_Slot<Unk_Bool0Fn>(g_156a488, 0x128)(g_156a488) && !g_15dee08[0x32])
        return;
    g_15ff120.SetValue(vf_110(), 1.0f);
    g_15ff120.SetFrame(vf_110(), *(const BoundFrame*)((U8*)pObj + 0xd0));
}

// @func 0x002d34e0
void Unk_MeleeInteractControl::vf_28(Process* pObj, Process* pWho, bool a, bool b)
{
}

// @func 0x002d34f0
void Unk_MeleeInteractControl::vf_20(Process* pObj)
{
    vf_00(pObj);
}

// @func 0x002d3500
U32 Unk_MeleeInteractControl::vf_98(const void* a, Process* pWho)
{
    return sub_07ac430()->field_7c;
}

// @func 0x002d3510
// Returns true; no callers or table references found.  UNRESOLVED role.
bool sub_02d3510()
{
    return true;
}

// @func 0x002d3520
// DetermineAvailability (string-evidence): -1 unless initialised, the character is not
// blocked, the interactor is alive and (for NPCs) accepts the interactor's position.
I32 Unk_MeleeInteractControl::vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id)
{
    if (!(m_flags & 1))
        return -1;
    void* pSelf = sub_07be670((Process*)a);
    RECON_ASSERT(pSelf, "pSelf", MELEE_INTERACTABLE_FILE, "DetermineAvailability", 0x70);
    typedef bool (*FnBool)(void*);
    bool blocked = Unk_Slot<FnBool>(pSelf, 0x6c0)(pSelf);
    if (id == 0 || pRec == NULL || blocked)
        return -1;
    Process* pWho = pRec->m_pProcess;
    if (pWho == NULL || pWho->field_8c != id)
        return -1;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(pWho);
    if (g_177157d)
        RecordProcessAccess(pWho, "", 0, "");
    __builtin_ia32_lfence();
    pWho->field_46 = 1;
    __builtin_ia32_sfence();

    if (void* pNpc = sub_0095ba0(pSelf)) {
        typedef U32 (*FnPos)(void*, const Unk_Vec4*);
        FnPos pfn = Unk_Slot<FnPos>(pNpc, 0xd60);
        Locator loc = ((BoundFrame*)((U8*)pWho + 0xd0))->GetLocatorWs();
        Unk_Vec4 pos = loc.m_pos;
        if (pfn(pNpc, &pos) == 0)
            return -1;
    }
    return sub_07ae640() ? 1 : -1;
}

// @func 0x002d3680
// GetBaseCost (string-evidence).
__m128 Unk_MeleeInteractControl::vf_58(const void* a, const void* b)
{
    void* pSelf = sub_07be670((Process*)a);
    RECON_ASSERT(pSelf, "pSelf", MELEE_INTERACTABLE_FILE, "GetBaseCost", 0x99);
    Unk_PlayerMeleeView* pPlayer = Unk_MeleePlayer((Process*)b);
    if (pPlayer && !Unk_PlayerCanMelee(pPlayer, pSelf))
        return _mm_setr_ps(3.402823466e+38f, 1.0f, 0.0f, 0.0f);
    __m128 cost = vf_c8(pSelf, b, 1);
    return _mm_move_ss(cost, _mm_add_ss(cost, _mm_set_ss(-10.0f * kPi)));
}

// @func 0x002d3740
void Unk_MeleeInteractControl::vf_10(Process* pObj, Process* pWho, bool a)
{
}

// @func 0x002d3750
StringId32 Unk_MeleeInteractControl::vf_110()
{
    Process* pPlayer = GetPlayer(0);
    if (pPlayer && sub_049e590(pPlayer))
        return 0xe3942d61;
    return 0x76a0cbf5;
}

// @func 0x002d3780
U32 Unk_MeleeInteractControl2::vf_108(Process* pObj)
{
    Unk_SpawnInfo_14ed1f0 info(pObj->field_30);
    StringId32 defId = sub_0095ba0(pObj) == NULL ? 0x5fd9c180 : 0x119bbb9e;
    NdInteractControl::vf_b0(pObj, &info, defId, true, true);
    sub_07af250(true, false);
    m_state = 0;
    return 0;
}

// @func 0x002d3820
U32 Unk_MeleeInteractControl2::vf_98(const void* a, Process* pWho)
{
    if (m_state == 2)
        return 0x35a09934;
    if (m_state == 1) {
        I32 index = Unk_LocalNetIndex();
        I32 limit = g_15ff120.m_limit[index];
        if (limit > 0 && g_15ff120.m_count[index] < limit)
            return 0x88b90611;
        return 0xe4ff28e6;
    }
    return 0xa5e3a55a;
}

// @func 0x002d3890
// GetBaseCost (string-evidence): picks the prompt state, then lowers the base cost.
__m128 Unk_MeleeInteractControl2::vf_58(const void* a, const void* b)
{
    void* pSelf = sub_07be670((Process*)a);
    RECON_ASSERT(pSelf, "pSelf", MELEE_INTERACTABLE_FILE, "GetBaseCost", 0xed);
    Unk_PlayerMeleeView* pPlayer = Unk_MeleePlayer((Process*)b);
    if (pPlayer == NULL)
        return _mm_setr_ps(3.402823466e+38f, 1.0f, 0.0f, 0.0f);
    if (Unk_PlayerCanMelee(pPlayer, pSelf)) {
        typedef bool (*FnBool)(void*);
        m_state = Unk_Slot<FnBool>(pSelf, 0x6c8)(pSelf) ? 1 : 0;
    } else {
        if (!pPlayer->m_p1158->CanTarget(pSelf))
            return _mm_setr_ps(3.402823466e+38f, 1.0f, 0.0f, 0.0f);
        m_state = 2;
    }
    __m128 cost = vf_c8(pSelf, b, 1);
    float x = _mm_cvtss_f32(cost);
    if (!(3.402823466e+38f > x))
        return cost;
    switch (m_state) {
    case 0: x += -30.0f * kPi; break;
    case 2: x += -20.0f * kPi; break;
    case 1: x += -10.0f * kPi; break;
    default: return cost;
    }
    return _mm_move_ss(cost, _mm_set_ss(x));
}

// @func 0x002d39d0
StringId32 Unk_MeleeInteractControl2::vf_110()
{
    if (m_state == 2)
        return 0x2d0583ca;
    if (m_state == 1) {
        I32 index = Unk_LocalNetIndex();
        I32 limit = g_15ff120.m_limit[index];
        if (limit > 0 && g_15ff120.m_count[index] < limit)
            return 0x414d3c4d;
        return 0x93c7770b;
    }
    return 0xd1116350;
}

// @func 0x002d3a40 sym=_ZN24Unk_MeleeInteractControlD1Ev
Unk_MeleeInteractControl::~Unk_MeleeInteractControl()
{
}

// @func 0x002d3a50 sym=_ZN24Unk_MeleeInteractControlD0Ev

// @func 0x002d3a70 sym=_ZN25Unk_MeleeInteractControl2D1Ev
Unk_MeleeInteractControl2::~Unk_MeleeInteractControl2()
{
}

// @func 0x002d3a80 sym=_ZN25Unk_MeleeInteractControl2D0Ev
