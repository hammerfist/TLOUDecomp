// t1ps4/src/game/player/player-door.cpp (TU 547, 0x5445f0..0x546996, 38 functions; 38 here).
// Path from the assert __FILE__ string in DoOpenDoor and
// GetLastOpenDoor (unique to this TU).
//
// The player's door controller (placeholder Unk_14bdf58, named after its vtable; 0x180 bytes,
// factory 0x544630, called from player.cpp 0x49d6b0), derived from the move action controller of
// gamelib/player/moveactioncontroller.cpp (TU 829; class MoveActionController in
// unk/gamelib-player.h).  It holds the handle of the door being opened (+0x128) and of the last
// one (+0x138), the door entry settings ('m_pEntryDef' [N assert], a DC record looked up by door
// type under 0xcb0c47f / 0x2001ae37 / 0x9a2ec687, key 0xf19e22dc) and a door push action (+0x170).
// And the Player state "OpenDoor" (record g_15f7658, priority 6; state object of 0x18 bytes,
// vtable 0x14be0a8) on the Player state base of unk/game-player.h, which drives the player's
// +0x11d0 object.  Also the scripted move used to walk to the door (Unk_14be000, 0x50 bytes,
// derived from player-interact.cpp's Unk_14bae70).
//
// Controller vtable 0x14bdf58 (19 slots): D1 0x5449f0, D0 0x544a10, 0x7f4b10 (base), relocate
// 0x544a40, 0x7f4b30 (base), 0x439ac0 (empty, other TU), 0x544a70, 0x544af0, 0x544c70, 0x544dc0,
// DoOpenDoor 0x545030, 0x545670, GetLastOpenDoor 0x545700, 0x545890, 0x5458c0, 0x5458e0,
// 0x545920, 0x545ac0, 0x545b80.
// Scripted move vtable 0x14be000 (11 slots): D1 0x545b90, D0 0x545ba0, Relocate 0x545bb0,
// 0x4c8200, 0x4c8230, 0x4c8950, 0x545bc0, 0x4416b0, 0x4c8220, 0x545bd0, 0x441690.
// State vtable 0x14be0a8: D1 0x546810, D0 0x546820, OnEvent 0x546840, Enter 0x546890, Exit
// 0x5468b0, Update 0x5468d0, Relocate 0xa7d4d0, 0x546930, then the Player state base slots.
//
// Names with evidence: Player / OpenDoor (state registration strings), DoOpenDoor and
// GetLastOpenDoor (__FUNCTION__ strings), m_pEntryDef / m_quitStatePhase / m_animStateEndPhase
// (assert text).  Other names are placeholders.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"          // Process, Unk_Event, Unk_ProcessFromHandle, GetContextProcess
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "unk/game-object.h"      // Character, Unk_StateRecord, sub_001b9a0, sub_07dcc00, FindAttachPoint
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_Rotate
#include "unk/anim-layer.h"       // sub_09fad80, sub_09fbd50, sub_09b6a50, GetLocator
#include "unk/gamelib-script.h"   // sub_07e05f0
#include "unk/script.h"           // LookupPointerOrDefault, Unk_DcMap, sub_0bc4820
#include "unk/state-script.h"     // g_1642b90, sub_0776d40
#include "unk/nd-interactable.h"  // NdInteractControl, Unk_InteractDef
#include "unk/game-interactable.h" // Door, sub_02e9650, sub_02eab90
#include "unk/game-cover.h"       // Unk_CoverList (ListArray)
#include "unk/gamelib-player.h"   // MoveActionController, Unk_MoveAction
#include "unk/game-player.h"      // Unk_PlayerStateBase, Unk_ScriptedMoveSlot, Unk_14bae70, Unk_14baed8

void* operator new(size_t size);

#define PLAYER_DOOR_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-door.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Y axis of a rotation quaternion (same sequence as player-prone.cpp's local copy).
static inline __m128 Unk_QuatAxisY(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 b = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
}

// Door entry settings ('m_pEntryDef' [N assert in DoOpenDoor]): DC record of the door settings
// map.  Only the fields read here; roles [I].  File-local view.
struct Unk_DoorEntryDef
{
    U32             m_00;                 // +0x00 [V 0x544856] animation id (DoOpenDoor)
    U8              pad_04[8];
    U32             m_0c;                 // +0x0c [V 0x546432] push animation id (0 = none)
    const Unk_Vec4* m_p10;                // +0x10 [V 0x54643f]
    U32             m_18;                 // +0x18 [V 0x546565]
    float           m_1c;                 // +0x1c [V 0x546450] phase after which the push stops
    U32             m_20;                 // +0x20 [V 0x54658a]
    U32             m_24;                 // +0x24 [V 0x544915] second animation id (0 = none)
    U8              pad_28[0x1c];
    float           m_quitStatePhase;     // +0x44 [N assert in DoOpenDoor]
    U8              pad_48[8];
    U32             m_50;                 // +0x50 [V 0x5451f9] flags
};

class Unk_14bdf58 : public MoveActionController
{
public:
    Unk_14bdf58()
    {
        m_door.m_pRec = NULL;
        m_door.m_id = 0;
        m_lastDoor.m_pRec = NULL;
        m_lastDoor.m_id = 0;
        m_148 = (I32)0xc0000000;
        m_animStateEndPhase = 1.0f;
        m_pEntryDef = NULL;
        m_15c = -1.0f;
        m_160 = 0;
        m_164 = false;
        m_165 = false;
        m_168 = 0;
        m_pPush = NULL;
        m_158[0] = false;
        m_158[1] = false;
    }
    virtual ~Unk_14bdf58();
    virtual void     vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void     vf_30();                                // +0x30 reset
    virtual bool     vf_38(Process* pDoor);                  // +0x38
    virtual bool     vf_40(Process* pDoor);                  // +0x40
    virtual bool     vf_48(Process* pDoor);                  // +0x48
    virtual bool     DoOpenDoor();                           // +0x50 0x545030
    virtual Process* vf_58();                                // +0x58 the door
    virtual Process* GetLastOpenDoor();                      // +0x60
    virtual void     vf_68();                                // +0x68
    virtual void     vf_70();                                // +0x70
    virtual bool     vf_78();                                // +0x78
    virtual Unk_Vec4 vf_80();                                // +0x80 (sret)
    virtual const Unk_DoorEntryDef* vf_88(Character* pPlayer, U32 doorType);   // +0x88
    virtual void     vf_90();                                // +0x90 (empty)

    void sub_0544730(Unk_CoverList<U32>* pList) const;
    bool sub_0545e40();                                      // 0x545e40
    void sub_05463f0();
    void sub_05465c0();

    Unk_ProcessHandle       m_door;                // +0x128 [V 0x544cdd]
    Unk_ProcessHandle       m_lastDoor;            // +0x138 [V 0x544a76]
    I32                     m_148;                 // +0x148 [V] clock frame of the open (DoOpenDoor)
    float                   m_animStateEndPhase;   // +0x14c [N assert in GetLastOpenDoor]
    const Unk_DoorEntryDef* m_pEntryDef;           // +0x150 [N assert in DoOpenDoor]
    bool                    m_158[2];              // +0x158 [V 0x545f00] per-trigger done flags
    U8                      pad_15a[2];
    float                   m_15c;                 // +0x15c [V 0x5451e6] animation duration [I]
    U32                     m_160;                 // +0x160 [V 0x5451fc] entry flags (+0x50)
    bool                    m_164;                 // +0x164 [V] door in progress [I]
    bool                    m_165;                 // +0x165 [V 0x54500f]
    U8                      pad_166[2];
    U32                     m_168;                 // +0x168 [V 0x54624a] 0 / 1 / 2
    U32                     m_16c;                 // +0x16c [V 0x545621] anim state id
    Unk_14baed8*            m_pPush;               // +0x170 [V 0x546571]
    U64                     pad_178;               // sizeof 0x180 [V 0x544636]
};

// Scripted move to the door (vtable 0x14be000).
class Unk_14be000 : public Unk_14bae70
{
public:
    Unk_14be000(Character* pPlayer, const Locator& target, Process* pObj)
        : Unk_14bae70(pPlayer, target, pObj)
    {
        m_42 = false;
    }
    virtual ~Unk_14be000();
    virtual void  Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);
    virtual float vf_30();
    virtual void  vf_48(Character* pPlayer);
};

class Unk_PlayerOpenDoor : public Unk_PlayerStateBase
{
public:
    virtual ~Unk_PlayerOpenDoor();
    virtual void OnEvent(Unk_Event* pEvent);   // +0x10
    virtual void Enter();                      // +0x18
    virtual void Exit();                       // +0x20
    virtual void Update();                     // +0x28
    virtual void vf_38();                      // +0x38
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

// Return value of slot +0x80 of the player's +0x11d0 object (sret, 0x18 bytes of stack at the
// call [V 0x54686d]); content and type UNRESOLVED.
struct Unk_Ret18
{
    U64 m_data[3];
};

Unk_StateRecord g_15f7658;

// @func 0x005445f0
// Door settings for doorType in the DC map `mapId` (key 0xf19e22dc of its doorType entry), or NULL.
// No callers; inlined into vf_88.  Roles [I].
const Unk_DoorEntryDef* sub_05445f0(U32 mapId, U32 doorType)
{
    const Unk_DoorEntryDef* pDef = NULL;
    const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(mapId, NULL);
    if (pMap != NULL)
        pDef = (const Unk_DoorEntryDef*)sub_0bc4820((const Unk_DcMap*)sub_0bc4820(pMap, doorType), 0xf19e22dc);
    return pDef;
}

// @func 0x00544630
// Factory of the door controller (caller player.cpp 0x49d6b0).
Unk_14bdf58* sub_0544630()
{
    return new Unk_14bdf58;
}

// @func 0x005446f0 sym=_ZN18Unk_PlayerOpenDoor12StateFactoryEPK15Unk_StateRecordPv
Unk_ProcessStateObj* Unk_PlayerOpenDoor::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Unk_PlayerOpenDoor* s = new Unk_PlayerOpenDoor;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00544720
// Request the Player::OpenDoor state (table slot 0x14ba0e0).
bool sub_0544720(Process* p)
{
    return sub_0a802a0(p, &g_15f7658);
}

// Add v to the list unless it is already there (inlined three times in 0x544730).  INFERRED helper.
static inline void Unk_PushBackUnique(Unk_CoverList<U32>* pList, const U32& v)
{
    for (const U32* p = pList->m_pData; p != pList->m_pData + pList->m_size; p++) {
        if (*p == v)
            return;
    }
    pList->PushBack(v);
}

// @func 0x00544730
// Collects the animation ids of every entry of the default door settings (0xcb0c47f): the first
// id twice (an original redundancy, kept), then +0x24 when set.  No callers; `this` is never
// read (INFERRED member).
void Unk_14bdf58::sub_0544730(Unk_CoverList<U32>* pList) const
{
    const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(0xcb0c47f, NULL);
    if (pMap == NULL)
        return;
    for (U32 i = 0; i < (U32)pMap->m_count; i++) {
        const Unk_DcMap* pTypes = (const Unk_DcMap*)pMap->m_values[i];
        if (pTypes == NULL)
            continue;
        for (U32 j = 0; j < (U32)pTypes->m_count; j++) {
            const Unk_DoorEntryDef* pDef = (const Unk_DoorEntryDef*)pTypes->m_values[j];
            if (pDef == NULL)
                continue;
            Unk_PushBackUnique(pList, pDef->m_00);
            Unk_PushBackUnique(pList, pDef->m_00);
            if (pDef->m_24 != 0)
                Unk_PushBackUnique(pList, pDef->m_24);
        }
    }
}

// @func 0x005449f0 sym=_ZN11Unk_14bdf58D1Ev
Unk_14bdf58::~Unk_14bdf58()
{
}

// @func 0x00544a10 sym=_ZN11Unk_14bdf58D0Ev

// @func 0x00544a40
void Unk_14bdf58::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_pPush;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pPush = (Unk_14baed8*)(q + delta);
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x00544a70
// Reset: the door becomes the last door, the push action is told to stop.
void Unk_14bdf58::vf_30()
{
    // Field by field: the original copies the id (4 bytes) and the record, not the padding [V 0x544a70].
    m_lastDoor.m_id = m_door.m_id;
    m_lastDoor.m_pRec = m_door.m_pRec;
    m_door.m_pRec = NULL;
    m_door.m_id = 0;
    // A loop over the flags: the original clears both with one 16-bit store.
    for (int i = 0; i < 2; ++i)
        m_158[i] = false;
    m_pEntryDef = NULL;
    if (m_pPush != NULL)
        m_pPush->m_100 = true;
    m_164 = false;
    m_165 = false;
    m_168 = 0;
    m_16c = 0;
    m_pPush = NULL;
}

// @func 0x00544af0
// Walk to the door: its interact control (slot +0x1e8) gives the target frame (slot +0x68);
// without one, falls back to vf_40.  Otherwise builds the scripted move in the player's buffer
// (+0x28d0) and either finishes it at once (slot +0x20) or installs it.  Roles [I].
bool Unk_14bdf58::vf_38(Process* pDoor)
{
    if (pDoor == NULL || m_pOwner == NULL)
        return false;
    void* pIc = UNK_VCALL(void*, pDoor, 0x1e8)(pDoor);
    BoundFrame frame;
    if (!UNK_VCALL(bool, pIc, 0x68, Process*, Character*, BoundFrame*, void*)(pIc, pDoor, m_pOwner, &frame,
                                                                              NULL)) {
        vf_40(pDoor);
        return false;
    }
    UNK_AT(Unk_ScriptedMoveSlot, m_pOwner, 0x28d0).sub_0520330();
    Unk_ScriptedMoveBase* pMove = new Unk_14be000(m_pOwner, frame.GetLocatorWs(), pDoor);
    UNK_AT(Unk_ScriptedMoveSlot, m_pOwner, 0x28d0).sub_05203c0();
    if (pMove->vf_20(m_pOwner)) {
        pMove->vf_48(m_pOwner);
        UNK_AT(Unk_ScriptedMoveSlot, m_pOwner, 0x28d0).sub_0520390();
    } else {
        UNK_AT(Unk_ScriptedMoveSlot, m_pOwner, 0x28d0).SetMove(pMove);
        UNK_VCALL(void, m_pOwner, 0x9e8)(m_pOwner);
    }
    return true;
}

// @func 0x00544c70
// Start on a door: refresh the move mode, keep the door's handle, look up the settings for the
// door type seen from the player's position (vf_88) and call the player's slot +0xb20.
bool Unk_14bdf58::vf_40(Process* pDoor)
{
    bool ok = false;
    if (pDoor != NULL && m_pOwner != NULL) {
        void* pMoveMode = &UNK_AT(U8, m_pOwner, 0x2528);
        sub_04724c0(pMoveMode, sub_0472ec0(pMoveMode));
        Door* d = sub_02e9650(pDoor);
        Unk_ProcessHandle h;
        h.m_pRec = NULL;
        h.m_id = 0;
        if (d != NULL) {
            h.m_pRec = ((Process*)d)->m_pHandle;
            h.m_id = ((Process*)d)->field_8c;
        }
        m_door.m_pRec = h.m_pRec;
        m_door.m_id = h.m_id;
        Character* pPlayer = m_pOwner;
        Unk_Vec4 pos = pPlayer->m_boundFrame.GetLocatorWs().m_pos;
        U32 doorType = sub_02eab90(d, pPlayer, pos);
        sub_07dcc00(m_pOwner);   // result unused [V 0x544d28]
        m_pEntryDef = vf_88(m_pOwner, doorType);
        if (m_pEntryDef != NULL) {
            m_164 = true;
            m_16c = 0;
            UNK_VCALL(void, m_pOwner, 0xb20)(m_pOwner);
            ok = true;
            m_158[0] = false;
            m_158[1] = false;
        } else {
            sub_0776d40(&g_1642b90, "Failed to find player door settings for type '%s'\n", "");
            ok = false;
        }
    }
    return ok;
}

// @func 0x00544dc0
// Choose how to handle a door: m_165 is set when the move mode does not say otherwise and the
// door lies ahead of the player's +0x230 direction; then vf_40 when the door's slot +0x6b8
// accepts (definition +0x18 and the cosine of +0x1c degrees) or m_165, else vf_38.  Roles [I].
bool Unk_14bdf58::vf_48(Process* pDoor)
{
    Door* d = sub_02e9650(pDoor);
    if (d == NULL)
        return false;
    NdInteractControl* pIc = UNK_VCALL(NdInteractControl*, d, 0x1e8)(d);
    const Unk_InteractDef* pDef = pIc->sub_07ac430();
    if (pDef == NULL)
        return false;
    m_165 = false;
    const uint8_t* pMode = sub_0472b10(&UNK_AT(U8, m_pOwner, 0x2528));
    if ((pMode != NULL && pMode[0xd2] != 0) || UNK_AT(U8, d, 0x430) != 0) {
        m_165 = false;
    } else if (UNK_VCALL(bool, m_pOwner, 0x950)(m_pOwner) || sub_0474040(&UNK_AT(U8, m_pOwner, 0x2528))) {
        const __m128 doorPos = ((NdGameObject*)d)->m_boundFrame.GetLocatorWs().m_pos.m;
        const __m128 diff = _mm_sub_ps(doorPos, m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m);
        const __m128 dir = UnkV_NormalizeOr(diff, UnkV_Dot3(diff, diff), _mm_setzero_ps());
        const __m128 fwdIn = UNK_AT(Unk_Vec4, m_pOwner, 0x230).m;
        const __m128 fwd = UnkV_NormalizeOr(fwdIn, UnkV_Dot3(fwdIn, fwdIn), _mm_setzero_ps());
        if (_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(dir, fwd))) > 0.0f)
            m_165 = true;
    }
    // Definition +0x18 / +0x1c are not declared in Unk_InteractDef (padding there).
    const float a = UNK_AT(float, pDef, 0x18);
    const float c = cosf(UNK_AT(float, pDef, 0x1c) * 0.017453292f);
    if (UNK_VCALL(bool, d, 0x6b8, Character*, float, float)(d, m_pOwner, a, c))
        return vf_40((Process*)d);
    if (m_165)
        return vf_40((Process*)d);
    return vf_38((Process*)d);
}

// @func 0x00545670
// The door being opened, NULL when its handle is no longer valid.
Process* Unk_14bdf58::vf_58()
{
    return Unk_ProcessFromHandle(m_door);
}

// @func 0x00545700
// While a door is in progress (vf_78) the door itself; otherwise the last door for a while after
// the open: (duration + 0.1) s, or duration * m_animStateEndPhase + 0.1 s with entry flag 4
// (1.6 s without a duration), in 1/300 s clock ticks.
Process* Unk_14bdf58::GetLastOpenDoor()
{
    if (vf_78())
        return vf_58();
    if (m_148 <= 0)
        return NULL;
    RECON_ASSERT(m_animStateEndPhase >= 0.f && m_animStateEndPhase <= 1.f,
                 "m_animStateEndPhase >= 0.f && m_animStateEndPhase <= 1.f", PLAYER_DOOR_FILE,
                 "GetLastOpenDoor", 0x2b8);
    float duration = m_15c;
    float t;
    if (!(m_160 & 4))
        t = (duration > 0.0f) ? duration + 0.1f : 1.6f;
    else
        t = (duration > 0.0f) ? duration * m_animStateEndPhase + 0.1f : 1.6f;
    if (GetContextProcess()->field_b0->m_frame - m_148 >= (I32)(t * 300.0f))
        return NULL;
    return Unk_ProcessFromHandle(m_lastDoor);
}

// @func 0x00545890
void Unk_14bdf58::vf_68()
{
    if (m_164)
        return;
    sub_0545e40();
    sub_05463f0();
}

// @func 0x005458c0
// Clears m_164 and opens the door (DoOpenDoor) when it was set.
void Unk_14bdf58::vf_70()
{
    if (m_164) {
        m_164 = false;
        DoOpenDoor();
    }
}

// @func 0x005458e0
// Busy: the first action of channel 0 is neither failed nor complete, or m_164.
bool Unk_14bdf58::vf_78()
{
    Unk_MoveAction* pAction = sub_07f4f20(0, false);
    if (pAction != NULL && (pAction->m_state | 1) != kMoveActionComplete)
        return true;
    return m_164;
}

// @func 0x00545920
// Hand position [I]: the player's locator applied to joint 0x4e0de45b of the current anim state
// instance, or, when that is not available, the attach point 0x9c4fb3b0 moved 2 m down its Y.
Unk_Vec4 Unk_14bdf58::vf_80()
{
    const Locator loc = m_pOwner->m_boundFrame.GetLocatorWs();
    const Unk_AnimStateInstance* pInst = sub_09fbd50(sub_09fad80(sub_07dcc00(m_pOwner)));
    uint32_t id = 0x4e0de45b;
    Unk_AnimJointSqt sqt;
    if (sub_09b6a50(pInst, &id, 1, &sqt, false, NULL, false) != 0)
        return Unk_Vec4(_mm_add_ps(UnkQ_Rotate(loc.m_rot.m, sqt.m_trans.m), loc.m_pos.m));
    void* pAttach = sub_07e05f0(m_pOwner);
    const Locator att = GetLocator(pAttach, FindAttachPoint(m_pOwner, 0x9c4fb3b0));
    const __m128 y = Unk_QuatAxisY(att.m_rot.m);
    return Unk_Vec4(_mm_sub_ps(att.m_pos.m, _mm_add_ps(y, y)));
}

// @func 0x00545ac0
// Door settings for doorType: map 0x2001ae37 with m_165, 0x9a2ec687 when the move mode's
// sub_0473060 says so, else (and as the fallback) the default map 0xcb0c47f.  Roles [I].
const Unk_DoorEntryDef* Unk_14bdf58::vf_88(Character* pPlayer, U32 doorType)
{
    U32 mapId = 0xcb0c47f;
    if (pPlayer != NULL) {
        mapId = 0x2001ae37;
        if (!m_165)
            mapId = sub_0473060(&UNK_AT(U8, pPlayer, 0x2528)) ? 0x9a2ec687 : 0xcb0c47f;
    }
    if (const Unk_DoorEntryDef* pDef = sub_05445f0(mapId, doorType))
        return pDef;
    if (mapId == 0xcb0c47f)
        return NULL;
    return sub_05445f0(0xcb0c47f, doorType);
}

// @func 0x00545b80
void Unk_14bdf58::vf_90()
{
}

// @func 0x00545b90 sym=_ZN11Unk_14be000D1Ev
Unk_14be000::~Unk_14be000()
{
}

// @func 0x00545ba0 sym=_ZN11Unk_14be000D0Ev

// @func 0x00545bb0
void Unk_14be000::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_14bae70::Relocate(delta, lo, hi);
}

// @func 0x00545bc0
float Unk_14be000::vf_30()
{
    return 1.0f;
}

// @func 0x00545bd0
// Finish: when the door is still alive and +0x40 is clear, the player's +0x11d0 object (slot
// +0x40) decides between the player's slot +0xb20 and sub_04b1590.  Roles [I].
void Unk_14be000::vf_48(Character* pPlayer)
{
    Process* pDoor = Unk_ProcessFromHandle(m_hObj);
    if (pDoor != NULL && !m_40) {
        void* pObj = UNK_AT(void*, pPlayer, 0x11d0);
        if (UNK_VCALL(bool, pObj, 0x40, Process*)(pObj, pDoor)) {
            UNK_VCALL(void, pPlayer, 0xb20)(pPlayer);
            return;
        }
    }
    sub_04b1590(pPlayer);
}

// @func 0x005463f0
// Door push action: when the door (byte +0x431) wants it and the entry names one (+0x0c), start
// the action once (channel 3) and ramp its +0x80 to 1 at 5/s; stop it (+0x100) without an entry or
// past the entry's phase +0x1c of the current anim state.  Roles [I].
void Unk_14bdf58::sub_05463f0()
{
    Process* pDoor = vf_58();
    if (pDoor == NULL || UNK_AT(U8, pDoor, 0x431) == 0)
        return;
    const Unk_DoorEntryDef* pEntry = m_pEntryDef;
    if (pEntry == NULL) {
        if (m_pPush != NULL)
            m_pPush->m_100 = true;
        return;
    }
    const U32 anim = pEntry->m_0c;
    if (anim == 0)
        return;
    Unk_Vec4 v = *pEntry->m_p10;
    if (pEntry->m_1c > 0.0f) {
        const Unk_AnimStateInstance* pInst =
            sub_09fbd30((const Unk_AnimStateLayer*)sub_09fade0(sub_07dcc00(m_pOwner)));
        const U32 stateId = pInst->sub_09e2b40();
        if (stateId != 0 && m_16c == stateId && pInst->sub_09e2e50() > m_pEntryDef->m_1c) {
            if (m_pPush != NULL)
                m_pPush->m_100 = true;
            return;
        }
    }
    if (m_pPush != NULL) {
        const float f = m_pPush->m_80;
        if (1.0f > f) {
            const float n = GetProcessDeltaTime() * 5.0f + f;
            m_pPush->m_80 = (n < 1.0f) ? n : 1.0f;
        }
        return;
    }
    CreateAction(0);
    m_pPush = new Unk_14baed8(m_pOwner, pDoor, anim, m_pEntryDef->m_18, &v);
    m_pPush->m_104 = m_pEntryDef->m_20;
    sub_07f4cd0(3, m_pPush);
    m_pPush->m_80 = 0.0f;
}

// @func 0x00546810 sym=_ZN18Unk_PlayerOpenDoorD1Ev
Unk_PlayerOpenDoor::~Unk_PlayerOpenDoor()
{
}

// @func 0x00546820 sym=_ZN18Unk_PlayerOpenDoorD0Ev

// @func 0x00546840
// Event 0x9e2c1d8f: slot +0x80 of the player's +0x11d0 object when its slot +0x78 says so (result
// unused), not passed on.  Everything else goes to the Player state base.
void Unk_PlayerOpenDoor::OnEvent(Unk_Event* pEvent)
{
    if (pEvent->m_message == 0x9e2c1d8f) {
        Process* pPlayer = m_pOwner;
        void* pObj = UNK_AT(void*, pPlayer, 0x11d0);
        if (UNK_VCALL(bool, pObj, 0x78)(pObj)) {
            pObj = UNK_AT(void*, pPlayer, 0x11d0);
            Unk_Ret18 result = UNK_VCALL(Unk_Ret18, pObj, 0x80)(pObj);
            (void)result;
        }
        return;
    }
    Unk_PlayerStateBase::OnEvent(pEvent);
}

// @func 0x00546890
void Unk_PlayerOpenDoor::Enter()
{
    void* p = UNK_AT(void*, m_pOwner, 0x1088);
    UNK_VCALL(void, p, 0x278)(p);
}

// @func 0x005468b0
void Unk_PlayerOpenDoor::Exit()
{
    void* p = UNK_AT(void*, m_pOwner, 0x11d0);
    UNK_VCALL(void, p, 0x30)(p);
}

// @func 0x005468d0
// Updates the player's +0x11d0 object (slot +0x68); when its slot +0x78 is false, sub_04b1590.
// Then the move mode and the common Player state update.
void Unk_PlayerOpenDoor::Update()
{
    Process* pPlayer = m_pOwner;
    void* pObj = UNK_AT(void*, pPlayer, 0x11d0);
    UNK_VCALL(void, pObj, 0x68)(pObj);
    pObj = UNK_AT(void*, pPlayer, 0x11d0);
    if (!UNK_VCALL(bool, pObj, 0x78)(pObj))
        sub_04b1590(static_cast<Character*>(pPlayer));
    void* pMoveMode = &UNK_AT(U8, pPlayer, 0x2528);
    sub_04724c0(pMoveMode, sub_0472ec0(pMoveMode));
    sub_054ca70(this);
}

// @func 0x00546930
void Unk_PlayerOpenDoor::vf_38()
{
    void* p = UNK_AT(void*, m_pOwner, 0x11d0);
    UNK_VCALL(void, p, 0x70)(p);
}

// @func 0x00546950 sym=_GLOBAL__sub_I_player_door.cpp
static void RegisterStates()
{
    sub_001b9a0(&g_15f7658, "Player", "OpenDoor", Unk_PlayerOpenDoor::StateFactory,
                StringToStringId("OpenDoor", true), 6);
}
static struct Unk_Init547 { Unk_Init547() { RegisterStates(); } } s_init547;

#include "unk/player-door-action.h"

// Vtable 0x14be068. The common move declaration with a Character* at +0x18
// agrees with the argument passed to 0x499b30 at 0x545e03.
struct Unk_14be068 : Unk_14b93e0 {
    Unk_ProcessHandle door;

    explicit Unk_14be068(Process* p) { assign(door, p); }
    static void assign(Unk_ProcessHandle& h, Process* p)
    {
        h.m_pRec = p ? p->m_pHandle : nullptr;
        h.m_id = p ? p->field_8c : 0;
    }
    void vf_18(Character*) override;
};

static ProcessWeaponBase* DoorItem(Character* p)
{
    return UNK_VCALL(ProcessWeaponBase*, p, 0x720)(p);
}

static void DoorReleaseItem(Character* p, ProcessWeaponBase* item)
{
    void* slots = UNK_AT(void*, p, 0x1088);
    UNK_VCALL(void, slots, 0x238, ProcessWeaponBase*)(slots, item);
}

static void DoorEndItem(Unk_14bdf58* action)
{
    if (auto* item = DoorItem(action->m_pOwner)) {
        item->sub_06c3bf0();
        DoorReleaseItem(action->m_pOwner, item);
        Locator loc = action->m_pOwner->m_boundFrame.GetLocatorWs();
        item->sub_06c3d50(loc, false, Unk_Vec4(_mm_setzero_ps()), 0);
    }
}

static void DoorStat(Process* door)
{
    if (void* data = UNK_VCALL(void*, door, 0x138)(door)) {
        U32 id = Unk_GetPropStringId(UNK_AT(Unk_EntityDbTable*, data, 0x68), 0xcac57c21);
        if (id) {
            sub_04f4bd0(g_15eed78, 1, id, 0);
            I32 count = 0;
            for (int i = 1; i <= 13; ++i) {
                U32 stat = sub_0be8750(0x15263343, i, true);
                I32 value = 0;
                sub_04f4990(g_15eed78, &value, stat);
                count += value > 0;
            }
            sub_04f49d0(g_15eed78, count, 0x3ff26ce7, false);
        }
    }
    Unk_BoxedValue payload = {UNK_AT(U32, door, 0xa8), 0, 3};
    Unk_BoxedValue empty = {};
    sub_0777390(&g_1642b90, 0x10f0d9d8, &payload, &empty, &empty, &empty);
}

// @func 0x00545030
bool Unk_14bdf58::DoOpenDoor()
{
    auto* player = m_pOwner;
    auto* door = (Door*)vf_58();
    if (!door)
        return false;
    auto* interact = UNK_VCALL(void*, door, 0x1e8)(door);
    BoundFrame ref;
    if (!UNK_VCALL(bool, interact, 0x70, Door*, Character*, BoundFrame*)(interact, door, player, &ref)) {
        door->vf_680();
        return false;
    }
    if (!m_pEntryDef)
        return false;
    void* anim = sub_07dcc00(player);
    U32 opening = sub_09f9960(anim, m_pEntryDef->m_00).m_animId;
    U32 alternate = door->sub_02eb030() ? UNK_AT(U32, m_pEntryDef, 8) : 0;
    U32 doorAnim = sub_09f9960(anim, alternate ? alternate : UNK_AT(U32, m_pEntryDef, 4)).m_animId;
    U32 itemAnim = sub_09f9960(anim, m_pEntryDef->m_24).m_animId;
    auto* pTop = sub_09fa7b0(anim);
    RECON_ASSERT(pTop, "pTop", PLAYER_DOOR_FILE, "DoOpenDoor", 0x156);
    UNK_AT(U32, pTop, 0x148) = opening;
    sub_07f4e80(0, true);
    __m128 from = player->m_boundFrame.GetLocatorWs().m_pos.m;
    __m128 to = ref.GetLocatorWs().m_pos.m;
    auto* entry = (const Unk_9f99e0_Entry*)sub_09f99d0(sub_07dcc00(player), opening);
    m_148 = GetContextProcess()->field_b0->m_frame;
    m_15c = sub_09dc500(entry);
    m_160 = m_pEntryDef->m_50;
    if (!entry) {
        sub_0776d40(&g_1642b90, "Failed to find player door animation '%s' - door will not open\n", "");
        door->vf_680();
        return false;
    }
    float phase = 0;
    float limit = UNK_AT(float, m_pEntryDef, 0x40);
    if (!(limit <= 0)) {
        __m128 d = _mm_sub_ps(to, from);
        float distance = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
        phase = ComputePhaseToMatchDistance(entry, 0, distance, 1, 0, limit);
    }
    float fade = UNK_AT(float, m_pEntryDef, 0x48);
    float duration = UNK_AT(float, m_pEntryDef, 0x4c);
    U32 state = 0xfce6e1f7;
    if (UNK_AT(U8, door, 0x438)) {
        if (UNK_AT(U8, door, 0x42e))
            state = 0x948e551d;
    } else if (!door->vf_6a8() && !UNK_AT(U8, door, 0x432))
        state = 0x0a0bf1c2;

    CreateAction(0);
    auto* update = new Unk_14b8da8(state, &ref, fade, duration, phase, false, false);
    auto* move = new Unk_14be068(door);
    auto* finish = new Unk_14b8d10(state, m_pEntryDef->m_quitStatePhase);
    sub_07f4cd0(0, new Unk_CommonAction(move, finish, update));
    RECON_ASSERT(m_pEntryDef->m_quitStatePhase >= 0.f && m_pEntryDef->m_quitStatePhase <= 1.f,
                 "m_pEntryDef->m_quitStatePhase >= 0.f && m_pEntryDef->m_quitStatePhase <= 1.f",
                 PLAYER_DOOR_FILE, "DoOpenDoor", 0x17c);
    m_animStateEndPhase = m_pEntryDef->m_quitStatePhase;
    door->sub_02ea7e0(m_pOwner, doorAnim, phase);
    if (itemAnim) {
        if (auto* item = DoorItem(player)) {
            auto* layer = sub_09f9d20(sub_07dcc00((NdGameObject*)item), 0x7339d08c);
            Unk_AnimSimplePlayParams params;
            params.m_apRef = ref;
            params.m_18 = 1;
            params.m_04 = phase;
            params.m_08 = 0.4f;
            UNK_AT(U8, item, 0x54c) &= ~1;
            sub_09e1050(layer, itemAnim, &params);
        }
    }
    m_168 = 0;
    m_16c = state;
    m_158[0] = m_158[1] = false;
    if (m_pEntryDef->m_50 & 2)
        door->vf_6a0(false);
    return true;
}

// @func 0x00545ca0
void Unk_14be068::vf_18(Character* player)
{
    auto& a = UNK_AT(Unk_ProcessHandle, player, 0x1f50);
    auto& b = UNK_AT(Unk_ProcessHandle, player, 0x1f70);
    assign(a, Unk_ProcessFromHandle(door));
    assign(b, Unk_ProcessFromHandle(door));
    Unk_14b93e0::vf_18(player);
    assign(a, nullptr);
    assign(b, nullptr);
}

// @func 0x00545e40
bool Unk_14bdf58::sub_0545e40()
{
    Door* door = (Door*)vf_58();
    if (!vf_78()) {
        if (door && (m_pEntryDef->m_50 & 1))
            door->vf_690();
        return false;
    }
    Character* player = m_pOwner;
    if (m_pEntryDef) {
        auto* item = DoorItem(player);
        const auto* inst = sub_09fbd30((const Unk_AnimStateLayer*)sub_09fade0(sub_07dcc00(player)));
        U32 id = inst->sub_09e2b40();
        if (id && id == m_16c) {
            for (int i = 0; i != 2; ++i) {
                if (m_158[i])
                    continue;
                const U8* trigger = (const U8*)m_pEntryDef + 0x28 + 12 * i;
                U32 kind = UNK_AT(U32, trigger, 0);
                if (!kind)
                    continue;
                U32 value = UNK_AT(U32, trigger, 4);
                float threshold = UNK_AT(float, trigger, 8);
                if (!(inst->sub_09e2e50() >= threshold))
                    continue;
                switch (kind) {
                case 0xeebc4700:
                    sub_084b110(UNK_AT(I32, player, 0x27d4), 0x27c81b24, false, 1, -1);
                    break;
                case 0xf3db2587: {
                    void* slots = UNK_AT(void*, player, 0x1088);
                    UNK_VCALL(void, slots, 0x100, U32)(slots, value);
                    break;
                }
                case 0x28dcc05a:
                    if (item)
                        DoorReleaseItem(player, item);
                    break;
                case 0x98d727ce:
                    if (!item)
                        break;
                    if (sub_06c0f30(item) == 0x2ce414c0) {
                        DoorStat(door);
                        m_168 = 1;
                    } else
                        DoorEndItem(this);
                    if (value) {
                        void* control = UNK_AT(void*, player, 0x11c0);
                        auto apply = UNK_VCALL(void, control, 0x98, U32, U32);
                        apply(control, value, UNK_VCALL(U32, control, 0xc0, U32)(control, value));
                    }
                    break;
                }
                m_158[i] = true;
            }
        }
    }
    if (m_168 == 1) {
        sub_084b110(UNK_AT(I32, player, 0x27d4), 0xf0d46e65, false, 1, -1);
        sub_05465c0();
        m_168 = 2;
    } else if (m_168 == 2) {
        DoorEndItem(this);
        m_168 = 0;
    }
    return true;
}

// @func 0x005465c0
void Unk_14bdf58::sub_05465c0()
{
    auto* item = DoorItem(m_pOwner);
    if (!item)
        return;
    auto* composite = (Unk_CompositeBodyData*)item->field_210;
    const U32 joints[] = {0xfa1704d8, 0x706f28f4};
    for (U32 joint : joints) {
        U32 index = sub_091e340(composite, joint);
        if (index == ~0u)
            continue;
        auto* body = (RigidBody*)((uintptr_t)composite->m_pBodies + 0x120ull * index);
        if (!body)
            continue;
        float a = 3, b = 5;
        sub_0e34c00(UNK_AT(U8*, body, 0x40) + 0x21a, &a);
        sub_0e34c00(UNK_AT(U8*, body, 0x40) + 0x21b, &b);
        sub_0909670(body, 9);
        Unk_BoxedValue result, payload = {joint, 0, 3}, empty = {};
        sub_0a71ca0(&result, nullptr, 0, 0xad4bb9d5, item->m_pHandle, item->field_8c,
                    &payload, &empty, &empty, &empty);
    }
}
