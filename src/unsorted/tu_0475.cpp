// Reconstruction of TU 475 (0x489f90..0x48a54f, 20 functions) by play-10.
// No source-path string of its own; the TU lies between player/player-gunmove-state.cpp (TU 474)
// and player/cover-edge-spline.cpp (TU 477).  Module: game/player.
//
// The player state 'Player' / 'Taunt' (names [N] from the registration at 0x48a500; state class
// vtable 0x14b8698) and its move controller (vtable 0x14b8740, unk/game-player.h), which the
// player keeps at +0x1168.  A taunt plays the animation state 0xeadb6903 under a common move action.
// Every other name is a placeholder; roles in comments are INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/static-init.h"
#include "unk/process.h"          // Unk_Event, g_17697c0
#include "unk/game-object.h"      // Character, state registration, sub_07dcc00
#include "unk/anim-layer.h"       // sub_09fa7b0
#include "unk/joint-modifiers.h"  // sub_0a74fc0
#include "unk/ndlib-util.h"       // StringToStringId
#include "unk/camera.h"           // sub_028c780, g_158a780
#include "unk/game-net.h"         // g_15dee08, g_15c1f80, sub_03a6f50
#include "unk/game-menu.h"        // g_158d680, sub_0314600
#include "unk/gamelib-player.h"   // MoveActionController
#include "unk/game-player.h"      // Unk_14b8740, Unk_CommonAction and its components

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

inline void* operator new(size_t, void* p) noexcept { return p; }

// File-local: 0x20 bytes [V 0x489f94].
class Unk_PlayerTaunt : public Unk_PlayerStateBase
{
public:
    Unk_PlayerTaunt() : m_enterFrame(0) {}
    virtual ~Unk_PlayerTaunt();
    virtual void OnEvent(Unk_Event* pEvent);
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    virtual bool vf_90();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);

    U32 m_enterFrame;   // +0x18 [V] frame of the process clock at Enter [I]
};
static_assert(sizeof(Unk_PlayerTaunt) == 0x20, "Unk_PlayerTaunt size");

static inline Unk_14b8740* Unk_TauntMove(Process* pPlayer)
{
    return UNK_AT(Unk_14b8740*, pPlayer, 0x1168);
}

// The first dword at +0x308 of the player's network record (stride 0xf170).
static inline U32 Unk_TauntAnimId(Character* pPlayer)
{
    const U32 index = UNK_AT(U32, pPlayer, 0x27d4);
    return UNK_AT(U32, sub_03a6f50((U8*)g_15c1f80 + (U64)index * 0xf170), 0x308);
}

// The word before the state record; cleared by the static initialiser and not used in this TU.
// UNRESOLVED role.
static Unk_StaticWord g_15e1840(0);
Unk_StateRecord g_15e1848;

// @func 0x00489f90
Unk_ProcessStateObj* Unk_PlayerTaunt::StateFactory(const Unk_StateRecord* pRecord, void*)
{
    Unk_PlayerTaunt* pState = new Unk_PlayerTaunt;
    pState->m_pRecord = pRecord;
    return pState;
}

// @func 0x00489fd0
bool sub_0489fd0(Process* pPlayer)
{
    return sub_0a802a0(pPlayer, &g_15e1848);
}

// @func 0x00489fe0
Unk_14b8740* sub_0489fe0()
{
    return new Unk_14b8740;   // m_128 is left uninitialised
}

// @func 0x0048a020 sym=_ZN15Unk_PlayerTauntD2Ev
// @func 0x0048a030 sym=_ZN15Unk_PlayerTauntD0Ev
Unk_PlayerTaunt::~Unk_PlayerTaunt()
{
}

// @func 0x0048a050
// Event 0xeadb6903: restart the taunt with the id of its first parameter.
void Unk_PlayerTaunt::OnEvent(Unk_Event* pEvent)
{
    if (pEvent->m_message != 0xeadb6903) {
        Unk_PlayerStateBase::OnEvent(pEvent);
        return;
    }
    Process* pPlayer = m_pOwner;
    const Unk_BoxedValue* pParam = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
    U32 id = *(const U32*)pParam;   // read before the move object is fetched [V 0x48a07e]
    Unk_TauntMove(pPlayer)->vf_58(id);
    Unk_TauntMove(pPlayer)->vf_38();
}

// @func 0x0048a0a0
void Unk_PlayerTaunt::Enter()
{
    Process* pPlayer = m_pOwner;
    Unk_TauntMove(pPlayer)->vf_38();
    void* p1088 = UNK_AT(void*, pPlayer, 0x1088);
    UNK_VCALL(void, p1088, 0x388, float)(p1088, -1.0f);
    m_enterFrame = UNK_AT(U32, sub_0a74fc0(), 0x10);
}

// @func 0x0048a0f0
void Unk_PlayerTaunt::Exit()
{
}

// @func 0x0048a100
// Leave the state through player slot +0xab8 or sub_04b1590 half a second (the clock runs at 300
// per second [I]) after Enter at the earliest, once the move has ended; until then select the
// default camera, unless sub_04b0540 holds (which is not asked while the menu host flag is set in
// a network game).
void Unk_PlayerTaunt::Update()
{
    Character* pPlayer = (Character*)m_pOwner;
    const bool menu = sub_0314600(g_158d680);
    const U8 net = g_15dee08[0x32];
    const float seconds = (float)(I32)(UNK_AT(U32, sub_0a74fc0(), 0x10) - m_enterFrame) / 300.0f;
    if (menu && net) {
        if (seconds > 0.5f && !Unk_TauntMove(pPlayer)->vf_50()) {
            UNK_VCALL(void, pPlayer, 0xab8)(pPlayer);
            sub_054ca70(this);
            return;
        }
    } else {
        if (seconds > 0.5f && !Unk_TauntMove(pPlayer)->vf_50()) {
            sub_04b1590((Character*)m_pOwner);
            sub_054ca70(this);
            return;
        }
        if (sub_04b0540((Character*)m_pOwner, 0)) {
            sub_054ca70(this);
            return;
        }
    }
    const U32 id = UNK_AT(U32, pPlayer, 0x27d4);
    void* const pCamera = &g_158a780;
    const uint64_t params = 0;
    sub_028c780(id, &pCamera, 0, &params, NULL);
    sub_054ca70(this);
}

// @func 0x0048a210
bool Unk_PlayerTaunt::vf_90()
{
    return true;
}

// @func 0x0048a220 sym=_ZN11Unk_14b8740D2Ev
// @func 0x0048a240 sym=_ZN11Unk_14b8740D0Ev
Unk_14b8740::~Unk_14b8740()
{
}

// @func 0x0048a270
void Unk_14b8740::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x0048a280
// Only in network games, with f 0, the player's float +0x28b4 above +0x28bc, both flags of the
// +0x1088 object (slots +0x2f0 and +0x2f8) clear and an id other than 0 and 0xe69839d.
bool Unk_14b8740::vf_30(float f)
{
    if (f != 0.0f || g_15dee08[0x32] == 0)
        return false;
    if (!(UNK_AT(float, m_pOwner, 0x28b4) > UNK_AT(float, m_pOwner, 0x28bc)))
        return false;
    void* p1088 = UNK_AT(void*, m_pOwner, 0x1088);
    if (UNK_VCALL(bool, p1088, 0x2f0)(p1088))
        return false;
    p1088 = UNK_AT(void*, m_pOwner, 0x1088);
    if (UNK_VCALL(bool, p1088, 0x2f8)(p1088))
        return false;
    const U32 id = Unk_TauntAnimId(m_pOwner);
    return id != 0 && id != 0xe69839d;
}

// @func 0x0048a330
// Drop the channel's actions, store the taunt id in the animation info record and append a common
// action: animation state 0xeadb6903 (fades 0.2), collided move, finished when the state is left.
void Unk_14b8740::vf_38()
{
    sub_07f4e80(0, true);
    Unk_9fa7b0_Data* pInfo = sub_09fa7b0(sub_07dcc00(m_pOwner));
    UNK_AT(U32, pInfo, 0x2fc) = Unk_TauntAnimId(m_pOwner);
    if (UNK_AT(U8, m_pOwner, 0x5f0) & 2) {
        const U32 id = m_128;
        if (id != 0)
            UNK_AT(U32, pInfo, 0x2fc) = id;
    }
    CreateAction(0);
    void* pMem = operator new(sizeof(Unk_CommonAction));
    Unk_14b8da8* pUpdate = new Unk_14b8da8(0xeadb6903, NULL, 0.2f, 0.2f, 0.0f, false, false);
    Unk_14b9018* pMove = new Unk_14b9018;
    pMove->m_08 = true;
    sub_07f4cd0(0, new (pMem) Unk_CommonAction(pMove, new Unk_14b8cc0(0xeadb6903), pUpdate));
}

// @func 0x0048a4a0
void Unk_14b8740::vf_40()
{
    m_128 = 0;
}

// @func 0x0048a4b0
void Unk_14b8740::vf_48()
{
}

// @func 0x0048a4c0
bool Unk_14b8740::vf_50()
{
    Unk_MoveAction* pAction = sub_07f4f20(0, false);
    return pAction != NULL && (pAction->m_state | 1) != 3;   // neither failed nor complete
}

// @func 0x0048a4f0
void Unk_14b8740::vf_58(uint32_t id)
{
    m_128 = id;
}

// @func 0x0048a500 sym=_GLOBAL__sub_I_tu_0475.cpp
static struct Unk_Init475
{
    Unk_Init475()
    {
        sub_001b9a0(&g_15e1848, "Player", "Taunt", Unk_PlayerTaunt::StateFactory, StringToStringId("Taunt", true), 6);
    }
} s_init475;
