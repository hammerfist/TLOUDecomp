// t1ps4/src/game/interactable/carry-object-stand.cpp (TU 368, 0x2eec50..0x2ef4eb, 22 functions).
// Reconstruction by claude-opus.  Path from the assert strings.
//
// CarryObjectStand: a simple object (vtable 0x14a4c90, 0x480 bytes, type record g_158be18,
// registered with parent "NdDrawableObject") that accepts a carried object of one type.
// Its interact control (+0x418, vtable 0x14a5320, a game interact control) is available
// to a player carrying an object of type m_carryType within 1.5 m (horizontal); in network
// games only to the player tracker m_netPlayer (-1: any) and when the net interactable
// manager agrees.  Interacting sends message 0xf10e517b with the stand's locator to the
// stand (or requests it over the network).
//
// Names with image evidence: CarryObjectStand (type record), DetermineAvailability and pSelf
// (assert function name / expression), AddNetInteractable (DB name).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"      // Unk_TypeRecord, sub_0beb8e0
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/game-object.h"      // NdSimpleObject
#include "unk/nd-interactable.h"  // Unk_GameInteractControl

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define CARRY_OBJECT_STAND_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/carry-object-stand.cpp"

// ---- callees outside this TU (roles INFERRED) ----
NdLocatableObject* sub_049c950(Process* p);         // player.cpp: checked downcast to the player
U32   sub_02c85a0(void* pCarried);                   // type of a carried object
void* sub_07be4b0(void* pTable, StringId32 id);      // player +0x1cb0 lookup
extern U8 g_15dee08[];                               // net game state; byte +0x32 set in network games
extern U8 g_15d5d40[];
class Unk_NetPlayerTracker
{
public:
    virtual U32 GetId();                             // +0x00 [I]
    U8  pad_08[0x20c];
    I32 m_index;                                     // +0x214 [V]
};
Unk_NetPlayerTracker* sub_03f4800(void* pMgr, Process* pPlayer);
class NetInteractableManager
{
public:
    bool AddNetInteractable(Process* pObj, const int32_t* pFrame);   // 0x411830 [DB name]
};
extern NetInteractableManager g_15deb40;
bool  sub_0411a30(NetInteractableManager* pMgr, StringId32 objUserId, U32 trackerId, U32 a);
void  sub_041d1a0(Process* pWho, StringId32 objUserId);   // net-event-pickup.cpp
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);
void  sub_0becb40(void** p, void* v);                // boxedvalue.cpp: store a pointer-sized word
extern U8 g_15ff120[];                               // melee managers, 0x5f0 bytes each

// Player members reached here [V].
static inline void* Unk_PlayerCarried(NdLocatableObject* pPlayer)
{
    typedef void* (*Fn)(void*);
    void* pCarry = *(void**)((U8*)pPlayer + 0x11a0);
    return (*(Fn**)pCarry)[0x40 / 8](pCarry);
}

class CarryObjectStand;

class Unk_CarryStandInteractControl : public Unk_GameInteractControl   // vtable 0x14a5320
{
public:
    virtual ~Unk_CarryStandInteractControl();
    virtual I32    vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id);
    virtual void   vf_28(Process* pObj, Process* pWho, bool a, bool b);
    virtual void   vf_30(Process* pObj, Process* pWho, U32 c);
    virtual void   vf_38(Process* pObj, U32 a, float b);
    virtual __m128 vf_58(const void* a, const void* b);
    virtual void   vf_60(const void* a, const void* b, bool c, bool d);
};

class CarryObjectStand : public NdSimpleObject
{
public:
    virtual ~CarryObjectStand();                                 // +0x000 D1 0x2ef390, +0x008 D0 0x2ef3d0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x2eed90 relocate
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x2eecd0 Init
    virtual U64  vf_1e8();                                       // +0x1e8 0x2ef410 interact control
    virtual bool vf_480(U64 a1);                                 // +0x480 0x2ef420 true
    virtual U32  vf_498();                                       // +0x498 0x2ef430 true

    // field_40c: m_carryType, spawn key 0x1d50437f (0)
    I32  m_netPlayer;      // +0x410 spawn key 0xd50bc34b (-1)
    U32  field_414;        // +0x414 spawn key 0x6087e2e9 (0x104d181a)
    Unk_CarryStandInteractControl m_interactCtrl;   // +0x418
};

Unk_TypeRecord g_158be18;   // type record "CarryObjectStand"

// Typed calls of spawn-info getter slots +0x10 / +0x20.
static inline I32 Unk_InfoGetI32(Unk_ProcessSpawnInfo* p, StringId32 key, const I32* pDef)
{
    typedef I32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const I32*);
    return ((Fn)(*(void***)p)[2])(p, key, pDef);
}
static inline U32 Unk_InfoGetU32(Unk_ProcessSpawnInfo* p, StringId32 key, const U32* pDef)
{
    typedef U32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const U32*);
    return ((Fn)(*(void***)p)[4])(p, key, pDef);
}

static inline CarryObjectStand* Unk_ToCarryObjectStand(const void* p)
{
    if (p && Unk_TypeRecordIsA(((const Process*)p)->field_38, &g_158be18))
        return (CarryObjectStand*)p;
    return NULL;
}

// @func 0x002eec50
CarryObjectStand* sub_02eec50(Process* p)
{
    // Q14: Spell out the type check to match the return sequence.
    if (!p || !Unk_TypeRecordIsA(p->field_38, &g_158be18)) return nullptr;
    return (CarryObjectStand*)p;
}

// @func 0x002eec90
const CarryObjectStand* sub_02eec90(const Process* p)
{
    // Q14: Spell out the type check to match the return sequence.
    if (!p || !Unk_TypeRecordIsA(p->field_38, &g_158be18)) return nullptr;
    return (const CarryObjectStand*)p;
}

// @func 0x002eecd0
// INFERRED: Init.
I32 CarryObjectStand::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const I32 result = NdSimpleObject::vf_60(pInfo);
    if (result > 0)
        return result;
    U32 defType = 0;
    field_40c = Unk_InfoGetU32(pInfo, 0x1d50437f, &defType);
    I32 defNetPlayer = -1;
    m_netPlayer = Unk_InfoGetI32(pInfo, 0xd50bc34b, &defNetPlayer);
    U32 def414 = 0x104d181a;
    field_414 = Unk_InfoGetU32(pInfo, 0x6087e2e9, &def414);
    if (g_15dee08[0x32]) {
        const int32_t frame = 0;
        g_15deb40.AddNetInteractable(this, &frame);
    }
    return 0;
}

// @func 0x002eed90
void CarryObjectStand::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    m_interactCtrl.vf_18(delta, lo, hi);
    NdSimpleObject::vf_10(delta, lo, hi);
}

// @func 0x002eede0
// Name: DetermineAvailability [string-evidence: assert function name].
I32 Unk_CarryStandInteractControl::vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id)
{
    CarryObjectStand* pSelf = Unk_ToCarryObjectStand(a);
    RECON_ASSERT(pSelf, "pSelf", CARRY_OBJECT_STAND_FILE, "DetermineAvailability", 0x2a);
    Process* pWho = Unk_ProcessFromHandle(pRec, id);
    NdLocatableObject* pPlayer = sub_049c950(pWho);
    if (pPlayer) {
        void* pCarried = Unk_PlayerCarried(pPlayer);
        if (pCarried && sub_02c85a0(pCarried) == pSelf->field_40c) {
            const __m128 playerPos = pPlayer->m_boundFrame.GetLocatorWs().m_pos.m;
            const __m128 selfPos = pSelf->m_boundFrame.GetLocatorWs().m_pos.m;
            __m128 d = _mm_sub_ps(playerPos, selfPos);
            d = _mm_mul_ps(d, d);
            const __m128 distSq = _mm_add_ps(_mm_permute_ps(d, 0x00), _mm_permute_ps(d, 0xaa));
            if (_mm_movemask_ps(_mm_add_ps(distSq, _mm_set1_ps(-2.25f)))) {
                if (!g_15dee08[0x32])
                    return 1;
                Unk_NetPlayerTracker* pTracker = sub_03f4800(g_15d5d40, pPlayer);
                if (pTracker) {
                    if (pSelf->m_netPlayer == -1 || pTracker->m_index == pSelf->m_netPlayer) {
                        const StringId32 userId = pSelf->field_a8;
                        if (sub_0411a30(&g_15deb40, userId, pTracker->GetId(), 0))
                            return 1;
                    }
                }
            }
        }
    }
    return NdInteractControl::vf_08(a, pRec, id);
}

// @func 0x002ef030
__m128 Unk_CarryStandInteractControl::vf_58(const void* a, const void* b)
{
    return _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x002ef040
// INFERRED: sets melee-manager value (+0x38) of the player's entry 0x73409198 to 1.
void Unk_CarryStandInteractControl::vf_60(const void* a, const void* b, bool c, bool d)
{
    NdLocatableObject* pPlayer = sub_049c950((Process*)b);
    if (!pPlayer)
        return;
    U8* pEntry = (U8*)sub_07be4b0((U8*)pPlayer + 0x1cb0, 0x73409198);
    if (!pEntry)
        return;
    const StringId32 id = *(StringId32*)(pEntry + 0x1c);
    if (!id)
        return;
    void* pMgr = g_15ff120 + (U64)*(U32*)((U8*)pPlayer + 0x27d4) * 0x5f0;
    typedef void (*Fn)(void*, StringId32, float);
    (*(Fn**)pMgr)[0x38 / 8](pMgr, id, 1.0f);
}

// Send message 0xf10e517b {locator of pObj} from pObj to pWho.
static inline void Unk_SendStandMessage(Process* pObj, Process* pWho)
{
    Locator loc = ((BoundFrame*)((U8*)pObj + 0xd0))->GetLocatorWs();
    Unk_ProcessHandleRec* pObjRec = NULL;
    U32 objId = 0;
    if (pObj) {
        pObjRec = pObj->m_pHandle;
        objId   = pObj->field_8c;
    }
    Unk_ProcessHandleRec* pWhoRec = NULL;
    U64 whoId = 0;
    if (pWho) {
        pWhoRec = pWho->m_pHandle;
        whoId   = pWho->field_8c;
    }
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 0xc;   // locator [I]
    sub_0becb40((void**)&p0.m_value, &loc);
    p1.m_type = 0; p2.m_type = 0; p3.m_type = 0;   // Q14: tags stored before the values, as in the original
    p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
    Unk_BoxedValue ret;
    sub_0a71ca0(&ret, pObjRec, objId, 0xf10e517b, pWhoRec, (U32)whoId, &p0, &p1, &p2, &p3);
}

// @func 0x002ef0b0
// INFERRED: interact (network games: request it).
void Unk_CarryStandInteractControl::vf_28(Process* pObj, Process* pWho, bool a, bool b)
{
    if (g_15dee08[0x32]) {
        sub_041d1a0(pWho, pObj->field_a8);
        return;
    }
    Unk_SendStandMessage(pObj, pWho);
}

// @func 0x002ef1f0
void Unk_CarryStandInteractControl::vf_30(Process* pObj, Process* pWho, U32 c)
{
    Unk_SendStandMessage(pObj, pWho);
}

// @func 0x002ef300
void Unk_CarryStandInteractControl::vf_38(Process* pObj, U32 a, float b)
{
}

// @func 0x002ef310 sym=_ZL24CarryObjectStand_FactoryPvS_
// Name: DB 'CarryObjectStand::$TypeFactory' [string-evidence: type record].
static void* CarryObjectStand_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(CarryObjectStand));
    return new (b) CarryObjectStand;
}

// @func 0x002ef3d0 sym=_ZN16CarryObjectStandD0Ev

// @func 0x002ef390 sym=_ZN16CarryObjectStandD1Ev
CarryObjectStand::~CarryObjectStand()
{
}

// @func 0x002ef410
U64 CarryObjectStand::vf_1e8()
{
    return (U64)&m_interactCtrl;
}

// @func 0x002ef420
// UNRESOLVED: returns true (U32 slot type kept from the base declaration).
bool CarryObjectStand::vf_480(U64 a1)
{
    return true;
}

// @func 0x002ef430
U32 CarryObjectStand::vf_498()
{
    return true;
}

// @func 0x002ef450 sym=_ZN29Unk_CarryStandInteractControlD0Ev

// @func 0x002ef440 sym=_ZN29Unk_CarryStandInteractControlD1Ev
Unk_CarryStandInteractControl::~Unk_CarryStandInteractControl()
{
}

// @func 0x002ef470 sym=_GLOBAL__sub_I_carry_object_stand.cpp
// Static initialiser: type "CarryObjectStand" (parent NdDrawableObject, 0x10000).
static struct Unk_158be10 { U32 m_value; Unk_158be10() : m_value(0) {} } s_158be10;   // UNRESOLVED
static void RegisterTypes()
{
    static const char kName[] = "CarryObjectStand";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_158be18, (void*)kName, id, CarryObjectStand_Factory, 0x10000,
                StringToStringId("NdDrawableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_158be18, g_1520448);
}
static struct Unk_Init368 { Unk_Init368() { RegisterTypes(); } } s_init368;
