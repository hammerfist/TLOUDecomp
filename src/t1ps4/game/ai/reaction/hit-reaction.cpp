// t1ps4/src/game/ai/reaction/hit-reaction.cpp (TU 263, 0x235f40..0x237dd8, 5 functions).
// Reconstruction by opus-night.  Path from the assert file string (function 'DoHitReaction',
// expression 'false', with 'Unknown attack type %d').
//
// NPC hit reactions.  sub_0237800 computes the NPC's hit-reaction state bits (decoded by the debug
// formatter sub_0235f40: 0x1 additive-only, 0x2 spawning, 0x4 normal, ... 0x100000 turret,
// 0x8000000 melee-down); sub_02379a0 builds a hit-reaction request from a hit (file-local view
// Unk_HitInfo) and hands it to the NPC's hit-reaction controller (npc +0x610 slot +0x60, slot
// +0x88); sub_0237d80 forwards to that controller's slot +0xb0.
//
// sub_0236290 (DoHitReaction, 5474 bytes, caller 0xa1e40) is NOT reconstructed (released;
// UNRESOLVED).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/process.h"           // Process, Unk_ProcessFromHandle
#include "unk/bound-frame.h"
#include "unk/simd-vec.h"
#include "unk/game-object.h"       // Character, sub_07dcc00, sub_07bf8f0, sub_0870fc0
#include "unk/game-ai.h"           // g_15761d0
#include "unk/ai-controller.h"     // Unk_NavCharacter, sub_0869260, sub_08692f0
#include "unk/nav.h"               // Unk_ActionPack, CinematicActionPack
#include "unk/anim-layer.h"        // sub_09fa100
#include "unk/gamelib-anim.h"      // sub_09f9630
#include "unk/game-player.h"       // sub_05edb80

template <typename Fn>
static inline Fn Unk_Slot(const void* p, size_t offset)
{
    return (*(Fn* const*)p)[offset / sizeof(void*)];
}
template <typename T>
static inline T Unk_At(const void* p, size_t offset)
{
    return *(const T*)((const U8*)p + offset);
}

// The NPC's controller holder at +0x610 (polymorphic; slots +0x38 locomotion [I], +0x40, +0x58,
// +0x60 hit-reaction controller [I]; +0x08 a block of sub-controllers).  File-local access only.
static inline void* Unk_Controllers(const Character* pNpc) { return Unk_At<void*>(pNpc, 0x610); }
static inline void* Unk_CtrlCall(void* pObj, size_t slot)
{
    return Unk_Slot<void* (*)(void*)>(pObj, slot)(pObj);
}
// Slot +0x80 of a sub-controller: its hit-reaction state bits [I].
static inline U32 Unk_CtrlStateBits(void* pObj)
{
    return Unk_Slot<U32 (*)(void*)>(pObj, 0x80)(pObj);
}

// A hit (file-local view [I]; built by the caller 0xa2e50 in npc.cpp).
struct Unk_HitInfo
{
    U8                    pad_00[8];
    Unk_ProcessHandleRec* m_pAttackerRec;   // +0x08 [V 0x237a0a] attacker handle
    U32                   m_attackerId;     // +0x10 [V]
    U8                    pad_14[0x90];
    I32                   m_a4;             // +0xa4 [V] non-zero: no request
    U8                    pad_a8[0x18];
    Unk_Vec4              m_c0;             // +0xc0 [V] copied to the request
    Unk_Vec4              m_dir;            // +0xd0 [V] normalised into the request
    U8                    pad_e0[0x800];
    I32                   m_8e0;            // +0x8e0 [V] 1, 2, 3 -> request bits 2, 4, 8
    U8                    pad_8e4[0xd0];
    U8                    m_9b4;            // +0x9b4 [V] bit 0 -> request +0x45
};

// The request passed to the controller's slot +0x88 (0x60 bytes, zeroed). [V 0x237aa7]
struct Unk_HitReactionRequest
{
    U16      m_flags;      // +0x00 [V]
    U8       pad_02[0xe];
    Unk_Vec4 m_dir;        // +0x10 [V] hit direction, (1,0,0,0) when degenerate
    Unk_Vec4 m_20;         // +0x20 [V] Unk_HitInfo::m_c0
    float    m_30;         // +0x30 [V] same value as m_34
    float    m_34;         // +0x34 [V]
    float    m_distance;   // +0x38 [V] distance to the attacker, -1 without one
    U32      m_stateBits;  // +0x3c [V] sub_0237800
    U8       pad_40[4];
    bool     m_44;         // +0x44 [V] 1
    bool     m_45;         // +0x45 [V]
    U8       pad_46[0x1a];
};

// @func 0x00235f40
// Debug text of the state bits ("npc state: " plus one word per bit); built in a local buffer
// and dropped (the print is compiled out).  The first argument is unused.  sprintf with the
// buffer as both target and argument, as in the original.
void sub_0235f40(Character* pNpc, U32 bits)
{
    char text[0x100];
    __builtin_memcpy(text, "npc state: ", 12);
    if (bits & 0x1) sprintf(text, "%s additive-only", text);
    if (bits & 0x2) sprintf(text, "%s spawning", text);
    if (bits & 0x4) sprintf(text, "%s normal", text);
    if (bits & 0x8) sprintf(text, "%s moving", text);
    if (bits & 0x10) sprintf(text, "%s walking", text);
    if (bits & 0x20) sprintf(text, "%s running", text);
    if (bits & 0x40) sprintf(text, "%s sprinting", text);
    if (bits & 0x80) sprintf(text, "%s cover-high-left", text);
    if (bits & 0x100) sprintf(text, "%s cover-high-right", text);
    if (bits & 0x200) sprintf(text, "%s cover-low-left", text);
    if (bits & 0x400) sprintf(text, "%s cover-low-right", text);
    if (bits & 0x800) sprintf(text, "%s cover-high-left-aim", text);
    if (bits & 0x1000) sprintf(text, "%s cover-high-right-aim", text);
    if (bits & 0x2000) sprintf(text, "%s cover-low-left-aim", text);
    if (bits & 0x4000) sprintf(text, "%s cover-low-right-aim", text);
    if (bits & 0x8000) sprintf(text, "%s cover-high-left-hide", text);
    if (bits & 0x10000) sprintf(text, "%s cover-high-right-hide", text);
    if (bits & 0x20000) sprintf(text, "%s cover-low-left-hide", text);
    if (bits & 0x40000) sprintf(text, "%s cover-low-right-hide", text);
    if (bits & 0x80000) sprintf(text, "%s climbing", text);
    if (bits & 0x100000) sprintf(text, "%s turret", text);
    if (bits & 0x400000) sprintf(text, "%s armor", text);
    if (bits & 0x800000) sprintf(text, "%s armor-destroyed", text);
    if (bits & 0x1000000) sprintf(text, "%s armor-master-destroyed", text);
    if (bits & 0x200000) sprintf(text, "%s combat-wildfire", text);
    if (bits & 0x8000000) sprintf(text, "%s melee-down", text);
}

// @func 0x00237800
// The NPC's hit-reaction state bits (see sub_0235f40): 0 without the controllers or the
// locomotion controller; 2 when slot +0x9c0; in the action-pack states (sub_08692f0) from the
// controller's +0x58 sub-controller (sub_0869260) or the action pack's type (cinematic: 4 when
// its def's +0x18 is set, turret: 0x100000, 0xac710204: 1 or 4 by slot +0x6c0, 0xac710200: from
// the sub-controller +8 -> +8); else from the +8 sub-controllers +0x60 / +0xa0 or the locomotion
// controller.  0x8000000 overrides everything when sub_05edb80.
U32 sub_0237800(Character* pNpc)
{
    sub_09fa100(sub_07dcc00(pNpc), 0x7339d08c);   // result unused
    Unk_CtrlCall(Unk_Controllers(pNpc), 0x60);     // result unused
    void* pCtrls = Unk_Controllers(pNpc);
    if (pCtrls == NULL)
        return 0;
    void* pLoco = Unk_CtrlCall(pCtrls, 0x38);
    if (pLoco == NULL)
        return 0;
    void* pSub = Unk_At<void*>(pCtrls, 8);
    void* pSub60 = Unk_At<void*>(pSub, 0x60);
    void* pSubA0 = Unk_At<void*>(pSub, 0xa0);

    U32 bits;
    if (Unk_Slot<bool (*)(Character*)>(pNpc, 0x9c0)(pNpc)) {
        bits = 2;
    } else if (sub_08692f0((const Unk_NavCharacter*)pNpc)) {
        if (sub_0869260((const Unk_NavCharacter*)pNpc)) {
            bits = Unk_CtrlStateBits(Unk_CtrlCall(pCtrls, 0x58));
        } else {
            const Unk_ActionPack* pAp = Unk_Slot<const Unk_ActionPack* (*)(Character*)>(pNpc, 0x850)(pNpc);
            bits = 1;
            if (pAp) {
                U32 type = pAp->m_type;
                if (type == 0xac710204) {
                    bits = Unk_Slot<bool (*)(Character*)>(pNpc, 0x6c0)(pNpc) * 3 + 1;
                } else if (type == 0xac710203) {
                    bits = 0x100000;
                } else if (type == 0xac710200) {
                    bits = Unk_CtrlStateBits(Unk_At<void*>(Unk_At<void*>(pCtrls, 8), 8));
                } else if (type == 0xac710202) {
                    bits = 1;
                    if (Unk_At<U8>(((const CinematicActionPack*)pAp)->GetDef(), 0x18))
                        bits = 4;
                }
            }
        }
    } else if (pSub60 && sub_07bf8f0(pNpc)) {
        bits = Unk_CtrlStateBits(pSub60);
    } else if (pSubA0 && (bits = Unk_CtrlStateBits(pSubA0)) != 0) {
    } else {
        bits = Unk_CtrlStateBits(pLoco);
    }
    return sub_05edb80((Process*)pNpc) ? 0x8000000 : bits;
}

// @func 0x002379a0
// Start a hit reaction for pHit.  True at once when sub_0870fc0; without m_a4 the sub-controller
// +8 -> +0x18 (slot +0xb8) must accept the attacker first.  The request carries the flags from
// m_8e0, the normalised hit direction, m_c0, the distance to the attacker, a blend value (1 without
// npc +0x1040; else by g_15761d0 dword +0xcc: 1 -> slot +0x108 of npc +0x3e8, 4 -> 0.1, other ->
// 0.9) and the state bits.  False when m_a4 is set (after building part of the request).
bool sub_02379a0(Character* pNpc, const Unk_HitInfo* pHit)
{
    void* pHitCtrl = Unk_CtrlCall(Unk_Controllers(pNpc), 0x60);
    sub_09f9630(sub_07dcc00(pNpc));   // result unused
    if (sub_0870fc0((Process*)pNpc))
        return true;

    if (pHit->m_a4 == 0) {
        void* pCtrl = Unk_At<void*>(Unk_At<void*>(Unk_Controllers(pNpc), 8), 0x18);
        if (!Unk_Slot<bool (*)(void*, Process*, I32)>(pCtrl, 0xb8)(
                pCtrl, Unk_ProcessFromHandle(pHit->m_pAttackerRec, pHit->m_attackerId), 0))
            return false;
    }

    Unk_HitReactionRequest req = Unk_HitReactionRequest();
    req.m_distance = -1.0f;
    if (Process* pAttacker = Unk_ProcessFromHandle(pHit->m_pAttackerRec, pHit->m_attackerId)) {
        Unk_Vec4 attackerPos = ((Character*)pAttacker)->m_boundFrame.GetLocatorWs().m_pos;
        Unk_Vec4 npcPos = pNpc->m_boundFrame.GetLocatorWs().m_pos;
        __m128 d = _mm_sub_ps(npcPos.m, attackerPos.m);
        req.m_distance = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    }
    if (pHit->m_a4 != 0)
        return false;

    __m128 dir = pHit->m_dir.m;
    req.m_dir = UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), _mm_set_ss(1.0f));
    req.m_20 = pHit->m_c0;
    req.m_45 = pHit->m_9b4 & 1;
    float blend;
    if (Unk_At<void*>(pNpc, 0x1040) == NULL) {
        blend = 1.0f;
    } else {
        I32 mode = Unk_At<I32>(g_15761d0, 0xcc);
        if (mode == 1) {
            void* pObj = Unk_At<void*>(pNpc, 0x3e8);
            blend = Unk_Slot<float (*)(void*)>(pObj, 0x108)(pObj);
        } else if (mode == 4) {
            blend = 0.1f;
        } else {
            blend = 0.9f;
        }
    }
    req.m_34 = blend;
    req.m_30 = blend;
    switch (pHit->m_8e0) {
    case 1: req.m_flags = 2; break;
    case 2: req.m_flags = 4; break;
    case 3: req.m_flags = 8; break;
    }
    U32 bits = sub_0237800(pNpc);
    req.m_stateBits = bits;
    req.m_44 = true;
    sub_0235f40(pNpc, bits);
    return Unk_Slot<bool (*)(void*, Unk_HitReactionRequest*)>(pHitCtrl, 0x88)(pHitCtrl, &req);
}

// @func 0x00237d80
// Slot +0xf8 of the controllers' +0x40 object (result unused), then slot +0xb0 of the hit-reaction
// controller with (id, p).  The second argument is unused.  Callers 0xa1e40, 0x24b540
// (0x76e465f6, NULL).
void sub_0237d80(Character* pNpc, I32 unused, U32 id, void* p)
{
    void* pObj = Unk_CtrlCall(Unk_Controllers(pNpc), 0x40);
    Unk_CtrlCall(pObj, 0xf8);
    void* pHitCtrl = Unk_CtrlCall(Unk_Controllers(pNpc), 0x60);
    Unk_Slot<void (*)(void*, U32, void*)>(pHitCtrl, 0xb0)(pHitCtrl, id, p);
}
