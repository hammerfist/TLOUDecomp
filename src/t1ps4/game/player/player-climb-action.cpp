// t1ps4/src/game/player/player-climb-action.cpp (TU 557, 0x571870..0x573e64, 29 functions).
// Path: assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-climb-action.cpp'
// (PlayerEdgeClimbAction 0x571aa0, 0x571db0).
// Reconstruction by o55-gply-7 (partial).
//
// What it is (roles [I]): the player's climb move actions.  Two classes derive (through an
// intermediate player move action whose slots live in other TUs: 0x442160, 0x48f270, 0x49ac70,
// 0x442340, 0x442350) from the move action of unk/gamelib-player.h:
//   * vtable 0x14bf068 (address point 0x14bf078, 20 slots): D1 0x571d90, D0 0x571da0, start
//     0x571db0, stop 0x572100, 0x442160, update 0x572160, 0x48f270, 0x572d20, 0x49ac70, 0x442340,
//     relocate 0x572f70, 0x442350, 0x572f80, 0x573010, 0x573210, 0x573220, 0x573230, 0x573240,
//     0x573280, 0x573290 (Unk_14bf078);
//   * vtable 0x14bf118 (address point 0x14bf128): the same with D1 0x5732a0, D0 0x5732b0 and slots
//     15, 16, 18, 19 replaced by 0x5732c0, 0x573470, 0x5734a0, 0x5734b0 (Unk_14bf128, the action
//     built by 'PlayerEdgeClimbAction' [N assert function name, 0x571aa0]).
// The action holds two BoundFrames (+0x40 and +0x180; the first is part of 'm_climbResult'
// [N assert 'IsFinite(m_climbResult.m_dest.GetLocator())'], its edge reference at +0xa0) and
// flag bytes at +0x1fe..+0x203.  Several helpers post a one-byte message block to the player's
// move sequencer (inlined 'AllocMessage()' [N message text]).
//
// Reconstructed: 21 of 29.  Not reconstructed (left out, roles UNRESOLVED): 0x5719b0 (factory:
// operator new + PlayerEdgeClimbAction), 0x571aa0 PlayerEdgeClimbAction (constructor, 752 bytes),
// 0x571db0 (start), 0x572160 (update, 2995 bytes), 0x572d20, 0x573010, 0x5732c0, 0x5734c0,
// 0x573a00: they need the full layout of the action and of its climb result, which the
// reconstructed functions do not establish.
//
// Class and member names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"
#include "unk/bound-frame.h"     // BoundFrame, Locator
#include "unk/process.h"         // sub_0a7f180
#include "unk/game-object.h"     // Character, sub_07dcc00
#include "unk/feature.h"         // Unk_FeatureEdgeRef
#include "unk/anim-layer.h"      // sub_09fa100, sub_09fbd50, sub_09cd010, Unk_AnimOverlays, sub_09fa7a0
#include "unk/startup.h"         // sub_0c84610 (MsgSetThreadChannel), sub_0c84a70
#include "unk/gamelib-player.h"  // Unk_MoveAction, PlayerMoveSequencer
#include "unk/game-player.h"     // g_15f5110, sub_049dc80, sub_04a0f70, sub_04b0050

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((uint8_t*)(p) + (off)))

static const int32_t kClimbMsgId = (int32_t)0xf9cb1aa1;   // message block id [V 0x5718b8, 0x57211a]

// Climb action (vtable 0x14bf068).  Only the members the reconstructed functions touch.
class Unk_14bf078 : public Unk_MoveAction
{
public:
    virtual ~Unk_14bf078();                                                    // 0x571d90 / D0 0x571da0
    virtual void        vf_18(void* pOwner);                                   // 0x572100 stop
    virtual void        sub_07f4930(intptr_t delta, uintptr_t lo, uintptr_t hi);   // 0x572f70 relocate
    virtual void        vf_58();                                               // 0x442350 (other TU)
    virtual bool        vf_60(Character* pPlayer, void* const* pArg);          // 0x572f80
    virtual void        vf_68();                                               // 0x573010 (not reconstructed)
    virtual bool        vf_70();                                               // 0x573210
    virtual bool        vf_78();                                               // 0x573220
    virtual bool        vf_80();                                               // 0x573230
    virtual Locator     vf_88();                                               // 0x573240
    virtual bool        vf_90();                                               // 0x573280
    virtual bool        vf_98();                                               // 0x573290

    void sub_05738b0(Character* pPlayer);   // 0x5738b0
    void sub_0573930(Character* pPlayer);   // 0x573930 (does not read the action)

    uint8_t            pad_30[0x10];
    BoundFrame         m_40;      // +0x040 [V 0x573252] (m_climbResult.m_dest [I])
    Unk_FeatureEdgeRef m_edge;    // +0x0a0 [V 0x5738b7]
    uint8_t            pad_b8[0x44];
    int32_t            field_fc;  // +0x0fc [V 0x572fc5]
    uint8_t            pad_100[0x80];
    BoundFrame         m_180;     // +0x180 [V 0x573258]
    uint8_t            pad_1e0[0x1e];
    bool               field_1fe; // +0x1fe [V]
    bool               field_1ff; // +0x1ff [V] set when vf_60 succeeds; stop keeps the message then
    uint8_t            pad_200[2];
    bool               field_202; // +0x202 [V]
    bool               field_203; // +0x203 [V 0x573470]
};

// Edge climb action (vtable 0x14bf118).
class Unk_14bf128 : public Unk_14bf078
{
public:
    virtual ~Unk_14bf128();         // 0x5732a0 / D0 0x5732b0
    virtual bool vf_78();           // 0x5732c0 (not reconstructed)
    virtual bool vf_80();           // 0x573470
    virtual bool vf_90();           // 0x5734a0
    virtual bool vf_98();           // 0x5734b0
};

// Inlined 'AllocMessage()' of the move sequencer [V 0x571888..0x5718e5]: a block of its message
// heap (+0x68), the peak count (+0x10) raised to the heap's count; NULL with a message on channel 6.
static inline void* Unk_AllocMessage(PlayerMoveSequencer* pSeq)
{
    void* p = pSeq->m_blockHeap.sub_0c648e0();
    const int64_t used = pSeq->m_blockHeap.field_38;
    pSeq->field_10 = ((int64_t)pSeq->field_10 >= used) ? pSeq->field_10 : (uint64_t)used;
    if (p == NULL) {
        sub_0c84610(6);
        sub_0c84a70("AllocMessage() - Out of memory in m_messageHeap.\n");
        return NULL;
    }
    return p;
}

// @func 0x00571870
// Caller 0x44d950.  b: posts the climb message block (one byte, true); else drops it.
void sub_0571870(Character* pPlayer, bool b)
{
    PlayerMoveSequencer* pSeq = sub_049dc80(pPlayer);
    if (!b) {
        pSeq->sub_07f4680(kClimbMsgId);
        return;
    }
    bool* pMsg = (bool*)Unk_AllocMessage(pSeq);
    if (pMsg != NULL)
        *pMsg = true;
    pSeq->sub_07f4500(kClimbMsgId, pMsg);
}

// @func 0x00571910
// No callers.  A value per state id (0.7, 0.6, 0.4), 0 for other ids.  Role UNRESOLVED.
float sub_0571910(int32_t id)
{
    switch (id) {
    case (int32_t)0xf10bfbc6:
    case (int32_t)0xf63fb454:
    case (int32_t)0xd2f4bcf2:
    case (int32_t)0xdee26473:
    case (int32_t)0x909302b6:
        return 0.7f;
    case (int32_t)0xfbc169ac:
    case (int32_t)0xd0110d19:
    case (int32_t)0x17cba0b3:
    case (int32_t)0x384db0cf:
    case (int32_t)0x6585bc31:
        return 0.6f;
    case (int32_t)0xa5aaf33d:
        return 0.4f;
    default:
        return 0.0f;
    }
}

// @func 0x00571d90 sym=_ZN11Unk_14bf078D2Ev
// @func 0x00571da0 sym=_ZN11Unk_14bf078D0Ev
// Empty in the image (the base destructor is inlined and empty there).
Unk_14bf078::~Unk_14bf078()
{
}

// @func 0x00572100
// Stop: drops the climb message unless field_1ff, and again when the player's current state is
// 0x6a3a8c4c.
void Unk_14bf078::vf_18(void* pOwner)
{
    Character* pPlayer = (Character*)pOwner;
    if (!field_1ff)
        sub_049dc80(pPlayer)->sub_07f4680(kClimbMsgId);
    if (sub_0a7f180(pPlayer, 0x6a3a8c4c))
        sub_049dc80(pPlayer)->sub_07f4680(kClimbMsgId);
}

// @func 0x00572f70
void Unk_14bf078::sub_07f4930(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_MoveAction::sub_07f4930(delta, lo, hi);
}

// @func 0x00572f80
// When byte +0x6d of g_15f5110 is set and field_fc != 1: true (and field_1ff set) when the
// player's anim layer 0x7339d08c accepts the id at (*pArg)+0x54.  The phase of the layer's current
// instance is read and not used, as compiled.
bool Unk_14bf078::vf_60(Character* pPlayer, void* const* pArg)
{
    if (g_15f5110[0x6d] == 0)
        return false;
    Unk_AnimStateLayer* pLayer = sub_09fa100(sub_07dcc00(pPlayer), 0x7339d08c);
    sub_09fbd50(pLayer)->sub_09e2e50();
    if (field_fc == 1)
        return false;
    if (!sub_09cd010(pLayer, UNK_AT(uint32_t, *pArg, 0x54)))
        return false;
    field_1ff = true;
    return true;
}

// @func 0x00573210
bool Unk_14bf078::vf_70()
{
    return field_202;
}

// @func 0x00573220
bool Unk_14bf078::vf_78()
{
    return false;
}

// @func 0x00573230
bool Unk_14bf078::vf_80()
{
    return false;
}

// @func 0x00573240
// World locator of m_40 when field_1fe, else of m_180.
Locator Unk_14bf078::vf_88()
{
    return field_1fe ? m_40.GetLocatorWs() : m_180.GetLocatorWs();
}

// @func 0x00573280
bool Unk_14bf078::vf_90()
{
    return false;
}

// @func 0x00573290
bool Unk_14bf078::vf_98()
{
    return false;
}

// @func 0x005732a0 sym=_ZN11Unk_14bf128D2Ev
// @func 0x005732b0 sym=_ZN11Unk_14bf128D0Ev
Unk_14bf128::~Unk_14bf128()
{
}

// @func 0x00573470
// field_202, and when field_203 is set also field_1fe.
bool Unk_14bf128::vf_80()
{
    if (!field_202)
        return false;
    if (!field_203)
        return true;
    return field_1fe;
}

// @func 0x005734a0
bool Unk_14bf128::vf_90()
{
    return false;
}

// @func 0x005734b0
bool Unk_14bf128::vf_98()
{
    return true;
}

// @func 0x005738b0
// Callers 0x571db0, 0x572160.  With an edge whose flag 0x20 is clear: when the player's overlay
// set 'ledge-ladder' is active, selects the overlay set 'ledge-grab' (strings [N]).  The result of
// sub_09fa7a0 is not used, as compiled.
void Unk_14bf078::sub_05738b0(Character* pPlayer)
{
    if (m_edge.m_pSrcEdge == NULL)
        return;
    if (m_edge.GetFlags() & 0x20)
        return;
    Unk_AnimOverlays* pOverlays = UNK_AT(Unk_AnimOverlays*, sub_07dcc00(pPlayer), 0x48);
    sub_09fa7a0(sub_07dcc00(pPlayer));
    if (pOverlays->IsOverlaySet(sub_04b0050("ledge-ladder")))
        pOverlays->sub_09ee180(sub_04b0050("ledge-grab"), false);
}

// @func 0x00573930
// Caller 0x572160.  When the player's current state on layer 0x7339d08c is 0xe34d43a4,
// 0x029a1195 or 0x4d5c14b0: clears byte +0xd8 of the object that the player's +0x10a0 object
// returns from slot 0x1d8 for (1 - slot 0x1c8).  Otherwise posts message 0x40550020 (one byte,
// false).
void Unk_14bf078::sub_0573930(Character* pPlayer)
{
    uint32_t state = UNK_AT(uint32_t, sub_04a0f70(pPlayer), 0xc);
    if (state == 0xe34d43a4 || state == 0x029a1195 || state == 0x4d5c14b0) {
        void* pObj = UNK_AT(void*, pPlayer, 0x10a0);
        uint8_t* p = UNK_VCALL(uint8_t*, pObj, 0x1d8, int32_t)(pObj, 1 - UNK_VCALL(int32_t, pObj, 0x1c8)(pObj));
        p[0xd8] = 0;
        return;
    }
    PlayerMoveSequencer* pSeq = sub_049dc80(pPlayer);
    bool* pMsg = (bool*)Unk_AllocMessage(pSeq);
    if (pMsg != NULL)
        *pMsg = false;
    pSeq->sub_07f4500(0x40550020, pMsg);
}
