// Reconstruction of TU 517 (0x4f9e10..0x4f9fa3, 5 functions) by o55-weap-1.
// No source-path string; the TU sits between player/player-stat-manager.cpp (TU 516) and
// player/flashlight.cpp (TU 518).  Module: game/player (tu_modules.csv, neighbour interpolation,
// medium).
//
// A small animation request used by player code (callers in player-swim.cpp and others): an
// instance id (g_1156a40 = none), two animation names and a flag.  When the flag is set and the
// player's move action controller (+0x1190) answers true from slot +0xd0, the second name is
// used, otherwise the first.  Start and restart play it on the player's base state layer with
// a blend of -1 (constants 0x10e5da8 / 0x10e5dac).  Names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/game-object.h"   // sub_07dcc00, NdGameObject
#include "unk/anim-layer.h"    // g_1156a40, sub_09fad80, sub_09cd8e0, sub_09cdde0, sub_09ce110

// File-local overlay (0x10 bytes).  [V 0x4f9e10..0x4f9e29]
struct Unk_PlayerAnimRequest
{
    uint32_t m_instanceId;   // +0x00 [V] g_1156a40 = none
    uint32_t m_altName;      // +0x04 [V] used when m_useAlt and the controller agrees
    uint32_t m_name;         // +0x08 [V]
    bool     m_useAlt;       // +0x0c [V]
};

// The move action controller at player +0x1190: only slot +0xd0 is called here.
static inline bool Unk_ControllerSlotD0(NdGameObject* pPlayer)
{
    void* pCtrl = *(void**)((uint8_t*)pPlayer + 0x1190);
    typedef bool (*Fn)(void*);
    return (*(Fn*)(*(uint8_t**)pCtrl + 0xd0))(pCtrl);
}

// @func 0x004f9e10
void sub_04f9e10(Unk_PlayerAnimRequest* p)
{
    p->m_instanceId = g_1156a40;
    p->m_name = 0x41c84248;
    p->m_altName = 0x25a767cf;
    p->m_useAlt = true;
}

// @func 0x004f9e30
void sub_04f9e30(Unk_PlayerAnimRequest* p, uint32_t name, uint32_t altName)
{
    p->m_instanceId = g_1156a40;
    p->m_name = name;
    p->m_altName = altName;
    p->m_useAlt = true;
}

// @func 0x004f9e50
uint32_t sub_04f9e50(const Unk_PlayerAnimRequest* p, NdGameObject* pPlayer)
{
    if (p->m_useAlt && Unk_ControllerSlotD0(pPlayer))
        return p->m_altName;
    return p->m_name;
}

// @func 0x004f9e90
void sub_04f9e90(Unk_PlayerAnimRequest* p, NdGameObject* pPlayer, const BoundFrame* pApRef)
{
    Unk_AnimStateLayer* pLayer = sub_09fad80(sub_07dcc00(pPlayer));
    p->m_instanceId = sub_09cd8e0(pLayer, sub_04f9e50(p, pPlayer), pApRef, -1.0f);   // inlined
}

// @func 0x004f9f10
// Restart when the instance has status 1 or 8.
void sub_04f9f10(Unk_PlayerAnimRequest* p, NdGameObject* pPlayer, const BoundFrame* pApRef)
{
    Unk_AnimStateLayer* pLayer = sub_09fad80(sub_07dcc00(pPlayer));
    const uint8_t status = sub_09cdde0(pLayer, p->m_instanceId);
    if (status != 8 && status != 1)
        return;
    sub_09ce110(pLayer, 2);
    p->m_instanceId = sub_09cd8e0(pLayer, sub_04f9e50(p, pPlayer), pApRef, -1.0f);   // inlined
}
