// t1ps4/src/game/ai/component/patrol.cpp (TU 225, 0x1c8780..0x1cb543, 23 functions;
// 11 reconstructed).  Reconstruction by o55-gaic-1.  Path from the assert strings.
//
// The NPC patrol component (0x70 bytes [I]; embedded in BehaviorPatrol, constructed by
// BehaviorPatrol::BehaviorPatrol): a state (0..4, names in g_1495180), a weak reference to
// the patrol route spline (Unk_CatmullRomHandle, unk/spline.h), the current control point,
// a wait timer and the travel direction.
//
// Names with image evidence: Init (assert function, 0x1c88a0), AdvanceAlongSegment (DB
// name, assert function), kPatrolRepeatLooping / OneShot / PingPong (assert text),
// GetConfiguration / m_pConfiguration (npc.h assert inlined in 0x1c9620).  The class name
// Unk_Patrol is a placeholder.
//
// Not reconstructed (UNRESOLVED; left out for size, roles from their callers and strings):
//   0x1c88a0 Init (735 bytes: route lookup, repeat type assert)
//   0x1c8b80 (518 bytes: start point on the route, fmodf)
//   0x1c8d90 (2178 bytes: next control point, point-data actions 'continue'/'stop')
//   0x1c97a0 (1514 bytes: moving state update)
//   0x1c9d90 (319 bytes: state 2 update)
//   0x1c9f30, 0x1ca2b0 (896 / 847 bytes: process lookups by user id along the route)
//   0x1ca600 (425 bytes), 0x1ca7b0 (242 bytes), 0x1ca8b0 AdvanceAlongSegment (665 bytes)
//   0x1cabc0 (316 bytes, no callers), 0x1cad80 (1821 bytes, no callers: debug output)
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"   // Character, sub_07dcc00
#include "unk/spline.h"        // Unk_CatmullRomHandle, sub_0782cd0, Unk_CatmullRom
#include "unk/level.h"         // sub_07a3700, sub_07a3730
#include "unk/gamelib-anim.h"  // sub_09f9630
#include "unk/game-ai.h"

#define NPC_H ".\\game/ai/agent/npc.h"

class Unk_Patrol
{
public:
    I32                  m_state;       // +0x00 [V] 0..4 (4 = idle after construction)
    U32                  pad_04;
    Unk_CatmullRomHandle m_route;       // +0x08 [V]
    U32                  pad_18;
    I32                  m_point;       // +0x1c [V] current control point, -1 none
    U32                  field_20;      // +0x20 [V]
    float                m_waitTime;    // +0x24 [V] compared with m_timer
    U32                  field_28;      // +0x28 [V] default of 0x1cab60
    U32                  field_2c;      // +0x2c [V] 0x465f77e5 at construction
    float                m_timer;       // +0x30 [V] accumulates the process delta time
    U8                   pad_34[0x1c];
    float                field_50;      // +0x50 [V] 1.0
    float                field_54;      // +0x54 [V] 1.0
    float                field_58;      // +0x58 [V] 1.0
    U8                   field_5c;      // +0x5c [V]
    U8                   pad_5d[3];
    U64                  field_60;      // +0x60 [V] 0xffffffff
    U8                   m_reverse;     // +0x68 [V] 1 when travelling backwards [I]
    U8                   m_paused;      // +0x69 [V] stops the wait timer
    U8                   pad_6a[2];
    U32                  field_6c;      // +0x6c [V]

    Unk_Patrol();
    void sub_01c8810();
    void sub_01c8b80(Character* pNpc, const Unk_CatmullRom* pRoute);   // not reconstructed
    void sub_01c8d90(Character* pNpc);                                  // not reconstructed
    void sub_01c9620(Character* pNpc);
    const char* sub_01c9700() const;
    bool sub_01c9720(Character* pNpc);
    bool sub_01c97a0(Character* pNpc);                                  // not reconstructed
    bool sub_01c9d90(Character* pNpc);                                  // not reconstructed
    bool sub_01c9ed0(Character* pNpc);
    void sub_01c9f20();
    I32  sub_01cab50() const;
    U32  sub_01cab60() const;
    void sub_01cad00(Character* pNpc);
    bool sub_01cb4a0() const;

    // The route spline when the reference is still valid (inlined).
    const Unk_CatmullRom* GetRoute() const
    {
        U32 index = m_route.m_index;
        if (index == 0xffffffff)
            return NULL;
        if (sub_0782cd0(&g_1643670)[index].m_spline.m_pData != m_route.m_pData)
            return NULL;
        return &sub_0782cd0(&g_1643670)[m_route.m_index].m_spline;
    }

    // Field reset shared by the constructor and 0x1c8810 (inlined).
    void Reset()
    {
        m_state = 4;
        Unk_CatmullRomHandle none;
        sub_078aff0(&none);
        m_route = none;
        m_point = -1;
        field_20 = 0;
        m_reverse = 0;
        m_waitTime = 0.0f;
        field_28 = 0;
        m_timer = 0.0f;
        m_paused = 0;
        field_2c = 0x465f77e5;
        field_5c = 0;
        field_58 = 1.0f;
        field_50 = 1.0f;
        field_54 = 1.0f;
        field_60 = 0xffffffff;
        field_6c = 0;
    }
};

// ===========================================================================

// @func 0x001c8780
// Constructor.  Caller BehaviorPatrol::BehaviorPatrol.
Unk_Patrol::Unk_Patrol()
{
    sub_078aff0(&m_route);
    Reset();
}

// @func 0x001c8810
// The constructor's reset without constructing the reference.  No callers found.
void Unk_Patrol::sub_01c8810()
{
    Reset();
}

// @func 0x001c9620
// Stops patrolling: idle state, no route, repeat field 1; clears the NPC flag (sub_00aca60),
// bit 0x20 of its configuration byte +2, sets 1.0 at +0xa0 of the anim control's +0x40
// object and calls sub_00c0bf0(npc, 0).  Callers sub_01120b0, Init.
void Unk_Patrol::sub_01c9620(Character* pNpc)
{
    m_state = 4;
    Unk_CatmullRomHandle none;
    sub_078aff0(&none);
    m_route = none;
    m_point = -1;
    field_20 = 0;
    m_reverse = 0;
    m_waitTime = 0.0f;
    field_28 = 1;
    m_timer = 0.0f;
    sub_00aca60(pNpc, false);
    // npc.h GetConfiguration (assert line 0x303), inlined.
    U8* pConfig = *(U8**)((U8*)pNpc + 0xf30);
    RECON_ASSERT(pConfig, "m_pConfiguration", NPC_H, "GetConfiguration", 0x303);
    pConfig = *(U8**)((U8*)pNpc + 0xf30);
    pConfig[2] &= 0xdf;
    void* p = sub_09f9630(sub_07dcc00((NdGameObject*)pNpc));
    if (p != NULL)
        *(float*)((U8*)p + 0xa0) = 1.0f;
    sub_00c0bf0(pNpc, 0);
}

// @func 0x001c9700
// Name of the state ('<unknown>' out of range).  No callers found (debug).
const char* Unk_Patrol::sub_01c9700() const
{
    I64 state = m_state;
    if ((U64)state > 4)
        return "<unknown>";
    return g_1495180[state];
}

// @func 0x001c9720
// Per-frame update by state: 0 and 1 move (0x1c97a0), 2 (0x1c9d90), 3 waits (as 0x1c9ed0);
// other states return true.  Caller sub_0112080.
bool Unk_Patrol::sub_01c9720(Character* pNpc)
{
    U32 state = (U32)m_state;
    if (state < 2)
        return sub_01c97a0(pNpc);
    if (state == 2)
        return sub_01c9d90(pNpc);
    if (state != 3)
        return true;
    if (m_paused)
        return false;
    m_timer = GetProcessDeltaTime() + m_timer;
    if (m_timer > m_waitTime)
        sub_01c8d90(pNpc);
    return true;
}

// @func 0x001c9ed0
// Wait state: false while paused; otherwise advances the timer and moves on to the next
// point (0x1c8d90) when the wait is over.  No callers found.
bool Unk_Patrol::sub_01c9ed0(Character* pNpc)
{
    if (m_paused)
        return false;
    m_timer = GetProcessDeltaTime() + m_timer;
    if (m_timer > m_waitTime)
        sub_01c8d90(pNpc);
    return true;
}

// @func 0x001c9f20
// Empty.  No callers found.
void Unk_Patrol::sub_01c9f20()
{
}

// @func 0x001cab50
// Index of the next control point in the travel direction (m_point + 1 forwards, m_point
// backwards [I]).  No callers found.
I32 Unk_Patrol::sub_01cab50() const
{
    return (I32)(m_reverse ^ 1) + m_point;
}

// @func 0x001cab60
// Point-data value 0xc3a0a758 of point m_point + m_reverse of the route (default 4); values
// above 2 are replaced by field_28.  The record index is used without checking the
// reference (original code).  No callers found.
U32 Unk_Patrol::sub_01cab60() const
{
    CatmullRomManager::SplineRecord* pRecords = sub_0782cd0(&g_1643670);
    U32 index = m_route.m_index;
    pRecords = sub_0782cd0(&g_1643670);
    U32 value = sub_078b590(pRecords[index].m_spline.m_pData, 0xc3a0a758, m_point + m_reverse, 4);
    if (value > 2)
        value = field_28;
    return value;
}

// @func 0x001cad00
// Restarts on the route: start point (0x1c8b80) then next point (0x1c8d90).  No callers
// found.
void Unk_Patrol::sub_01cad00(Character* pNpc)
{
    sub_01c8b80(pNpc, GetRoute());
    sub_01c8d90(pNpc);
}

// @func 0x001cb4a0
// Whether the route's tag 0xa1a5898a is a non-zero integer.  No callers found.
bool Unk_Patrol::sub_01cb4a0() const
{
    I32 value = 0;
    const Unk_CatmullRom* pRoute = GetRoute();
    if (pRoute != NULL) {
        value = 0;
        const Unk_CatmullRomData* pData = pRoute->m_pData;
        if (pData != NULL) {
            const Unk_ParamEntry* e = sub_07a3700(0xa1a5898a, pData->m_numTags, pData->m_tags);
            if (e != NULL)
                value = *sub_07a3730(e, &value);
        }
    }
    return value != 0;
}
