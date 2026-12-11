// t1ps4/src/game/player/player-weapon-anim-control.cpp (TU 481, 0x49aef0..0x49c521, 50 functions).
// Reconstruction by o55-gply-16.  Path from the assert __FILE__ string in FadeToState (0x49afa0)
// and SetHolstered (0x49c1a0).
//
// The player's weapon anim control (classes in unk/game-player.h): Unk_14b9410 (0x50 bytes,
// factory 0x49aef0) drives three state layers of the player's anim control, 0xe2b990b9,
// 0x1a4a5fda and 0x9352ee46 (FadeToState starts the parent layers 0x1a4a5fda / 0xe2b990b9 with
// 'pParLayer' and the additive layer 0x9352ee46 with 'pAddLayer'), plus layer 0x514cdecb in
// SetHolstered.  Unk_14b94e0 (8 bytes, factory 0x49af60) is the empty variant.
//
// Vtable 0x14b9410 (24 slots): 0x49af80 .. 0x49c390.  Vtable 0x14b94e0 (24 slots): 0x49c3b0 ..
// 0x49c520.  No destructor slots.
//
// Names with evidence: FadeToState, SetHolstered (__FUNCTION__ strings of asserts).  Other names
// are placeholders or INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"       // Process, sub_0a7f180, sub_0a7f2c0
#include "unk/script.h"        // LookupPointerOrDefault
#include "unk/bound-frame.h"   // BoundFrame
#include "unk/anim-layer.h"    // AnimLayer, Unk_AnimStateLayer, Unk_AnimFadeParams, Unk_AnimTrack, ...
#include "unk/game-player.h"   // Unk_14b94e0, Unk_14b9410, sub_04df090, sub_04df120, sub_04df150

#define PLAYER_WEAPON_ANIM_CONTROL_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-weapon-anim-control.cpp"

// Record looked up by state id (LookupPointerOrDefault) in FadeToState.  File-local: only the
// members read here.  Roles INFERRED from use.
struct Unk_WeaponAnimStateDef
{
    uint8_t  pad_00[0x18];
    uint32_t m_parState;    // +0x18 [V 0x49afed] state for the parent layers, 0 for none
    uint8_t  pad_1c[0xc];
    uint32_t m_addState;    // +0x28 [V 0x49b384] state for the additive layer, 0 for none
    uint8_t  pad_2c[4];
    bool     m_noLayerE2;   // +0x30 [V 0x49b1a5] fade layer 0xe2b990b9 out instead of starting it
};

// Byte +0x4e8 of a state layer, set to 1 before a restart (inside the pad of Unk_AnimStateLayer
// in unk/anim-layer.h).  Role UNRESOLVED.
static inline void SetLayer4e8(Unk_AnimStateLayer* pLayer)
{
    *((uint8_t*)pLayer + 0x4e8) = 1;
}

// Fade parameters with m_a0..m_a8, m_c8 and the flag bits m_hasApRef / m_c9_9 clear (the
// constructor clears the rest; one AND with 0xfc00 [V 0x49b096]).
static inline void InitFade(Unk_AnimFadeParams& params, float a0, float a4, float a8, uint8_t c8)
{
    params.m_a0 = a0;
    params.m_a4 = a4;
    params.m_a8 = a8;
    params.m_c8 = c8;
    params.m_hasApRef = 0;
    params.m_c9_9 = 0;
}

// @func 0x0049aef0
Unk_14b94e0* sub_049aef0()
{
    return new Unk_14b9410();
}

// @func 0x0049af60
Unk_14b94e0* sub_049af60()
{
    return new Unk_14b94e0();
}

// @func 0x0049af80
void Unk_14b9410::Init(void* pAnimControl, Process* pOwner, bool b)
{
    m_pAnimControl = pAnimControl;
    m_pOwner = pOwner;
    m_48 = b;
    m_49 = false;
    m_state = 0;
    m_layerId = 0x1a4a5fda;
}

// @func 0x0049afa0
void Unk_14b9410::FadeToState(uint32_t state, float blend, float addBlend)
{
    if (m_49)
        return;

    m_state = state;
    const Unk_WeaponAnimStateDef* pDef = (const Unk_WeaponAnimStateDef*)LookupPointerOrDefault(state, NULL);
    if (!pDef) {
        m_state = 0;
        m_layerId = 0x1a4a5fda;
        float time;
        if (sub_0a7f180(m_pOwner, 0xbc9990a7) || sub_0a7f2c0(m_pOwner) == 0xbc9990a7)
            time = 0.1f;
        else
            time = 0.7f;
        vf_50(time);
        return;
    }

    if (pDef->m_parState != 0) {
        Unk_AnimStateLayer* pLayer = sub_09fa100(m_pAnimControl, 0x1a4a5fda);
        if (pLayer) {
            sub_09c6ed0(pLayer);
            SetLayer4e8(pLayer);
            sub_09f5120(pLayer, 1, 1.0f, blend);
            const uint32_t parState = pDef->m_parState;
            Unk_AnimFadeParams params;
            InitFade(params, 0.0f, blend, blend, 3);
            m_instanceId = sub_09cd0d0(pLayer, parState, &params);
        } else {
            AnimLayer* pParLayer = sub_09f9fe0(m_pAnimControl, 0x1a4a5fda, pDef->m_parState, 1, 2);
            RECON_ASSERT(pParLayer, "pParLayer", PLAYER_WEAPON_ANIM_CONTROL_FILE, "FadeToState", 0x7a);
            pParLayer->m_3e = 1;
            sub_09f5120(pParLayer, 1, 1.0f, blend);
        }

        const bool noLayerE2 = pDef->m_noLayerE2;
        Unk_AnimStateLayer* pLayerE2 = sub_09fa100(m_pAnimControl, 0xe2b990b9);
        if (noLayerE2) {
            if (pLayerE2)
                sub_09c6e90(pLayerE2, 1, blend);
        } else if (pLayerE2) {
            sub_09c6ed0(pLayerE2);
            SetLayer4e8(pLayerE2);
            sub_09f5120(pLayerE2, 1, 1.0f, blend);
            const uint32_t parState = pDef->m_parState;
            Unk_AnimFadeParams params;
            InitFade(params, 0.0f, blend, blend, 3);
            m_instanceId = sub_09cd0d0(pLayerE2, parState, &params);
        } else {
            AnimLayer* pParLayer = sub_09f9fe0(m_pAnimControl, 0xe2b990b9, pDef->m_parState, 1, 0x13a);
            RECON_ASSERT(pParLayer, "pParLayer", PLAYER_WEAPON_ANIM_CONTROL_FILE, "FadeToState", 0x8d);
            sub_09f5120(pParLayer, 1, 1.0f, blend);
        }
        m_layerId = 0x1a4a5fda;
    }

    const uint32_t addState = pDef->m_addState;
    Unk_AnimStateLayer* pAdd = sub_09fa100(m_pAnimControl, 0x9352ee46);
    if (addState == 0) {
        if (pAdd)
            sub_09c6e90(pAdd, 1, blend);
        return;
    }

    const float time = addBlend < 0.0f ? blend : addBlend;
    if (pAdd) {
        sub_09c6ed0(pAdd);
        SetLayer4e8(pAdd);
        sub_09f5120(pAdd, 1, 1.0f, time);
        const uint32_t s = pDef->m_addState;
        Unk_AnimFadeParams params;
        InitFade(params, 0.0f, time, time, 3);
        sub_09cd0d0(pAdd, s, &params);
    } else {
        AnimLayer* pAddLayer = sub_09f9fe0(m_pAnimControl, 0x9352ee46, pDef->m_addState, 2, 0x139);
        RECON_ASSERT(pAddLayer, "pAddLayer", PLAYER_WEAPON_ANIM_CONTROL_FILE, "FadeToState", 0xaa);
        sub_09f5120(pAddLayer, 1, 1.0f, time);
    }
    if (pDef->m_parState == 0)
        m_layerId = 0x9352ee46;
}

// @func 0x0049b580
// Restarts FadeToState unless the current layer already plays the anim of `state`'s track.
void Unk_14b9410::vf_10(uint32_t state, float blend, float addBlend)
{
    if (state == 0)
        return;
    Unk_AnimStateLayer* pLayer = sub_09fa100(m_pAnimControl, m_layerId);
    if (pLayer && sub_09fbdb0(pLayer)) {
        const uint32_t id = sub_09fbdb0(pLayer)->m_animName;
        m_track.Set(id);
        m_track = sub_09f9790(m_pAnimControl, m_track);
        if (m_track.m_10 && m_track.d != sub_09b6a20(sub_09fbd50(pLayer)))
            FadeToState(state, blend, addBlend);
        return;
    }
    FadeToState(state, blend, addBlend);
}

// @func 0x0049b6b0
bool Unk_14b9410::vf_18()
{
    Unk_AnimStateLayer* pLayer = sub_09fa100(m_pAnimControl, m_layerId);
    if (pLayer && sub_09cdde0(pLayer, m_instanceId) == 8)
        return false;
    pLayer = sub_09fa100(m_pAnimControl, m_layerId);
    if (!pLayer || !sub_09fbd50(pLayer))
        return true;
    float phase = sub_09fbd50(pLayer)->sub_09e2e50();
    if (!sub_04df090(pLayer))
        phase = 1.0f - phase;
    return phase >= 0.999f;
}

// @func 0x0049b760
void Unk_14b9410::vf_20(float target, float time)
{
    Unk_AnimStateLayer* pLayerE2 = sub_09fa100(m_pAnimControl, 0xe2b990b9);
    Unk_AnimStateLayer* pLayer1A = sub_09fa100(m_pAnimControl, 0x1a4a5fda);
    Unk_AnimStateLayer* pLayer93 = sub_09fa100(m_pAnimControl, 0x9352ee46);
    if (pLayerE2)
        sub_09f5120(pLayerE2, 1, target, time);
    if (pLayer1A)
        sub_09f5120(pLayer1A, 1, target, time);
    if (pLayer93)
        sub_09f5120(pLayer93, 1, target, time);
}

// @func 0x0049b820
float Unk_14b9410::vf_28(bool b)
{
    if (!b) {
        Unk_AnimStateLayer* pLayer = sub_09fa100(m_pAnimControl, m_layerId);
        if (pLayer && sub_09cdde0(pLayer, m_instanceId) == 8)
            return 0.0f;
    }
    Unk_AnimStateLayer* pLayer = sub_09fa100(m_pAnimControl, m_layerId);
    if (!pLayer || !sub_09fbd50(pLayer))
        return 1.0f;
    const float phase = sub_09fbd50(pLayer)->sub_09e2e50();
    if (!sub_04df090(pLayer))
        return 1.0f - phase;
    return phase;
}

// @func 0x0049b8e0
float Unk_14b9410::vf_30()
{
    Unk_AnimStateLayer* pLayer = sub_09fa100(m_pAnimControl, m_layerId);
    if (pLayer && sub_09cdde0(pLayer, m_instanceId) == 8)
        return 0.0f;
    pLayer = sub_09fa100(m_pAnimControl, m_layerId);
    if (!pLayer || !sub_09fbd50(pLayer))
        return 0.0f;
    return sub_09b6bb0(sub_09fbd50(pLayer));
}

// @func 0x0049b950
float Unk_14b9410::vf_38()
{
    Unk_AnimStateLayer* pLayer = sub_09fa100(m_pAnimControl, m_layerId);
    if (pLayer && sub_09cdde0(pLayer, m_instanceId) == 8)
        return 0.0f;
    pLayer = sub_09fa100(m_pAnimControl, m_layerId);
    if (!pLayer)
        return 0.0f;
    Unk_AnimStateInstance* pInst = sub_09fbd50(pLayer);
    if (!pInst)
        return 0.0f;
    const float blend = pInst->m_148;
    return pLayer->GetCurrentFade() * blend;
}

// @func 0x0049b9d0
float Unk_14b9410::vf_40()
{
    Unk_AnimStateLayer* pLayer = sub_09fa100(m_pAnimControl, m_layerId);
    if (!pLayer)
        return 0.0f;
    return pLayer->GetCurrentFade();
}

// @func 0x0049ba00
void Unk_14b9410::vf_48(float time)
{
    vf_50(time);
}

// Fades a layer out over `time` (mode 3) unless it is already fading to 0 faster than that.
static inline void FadeOutLayer(Unk_AnimStateLayer* pLayer, float time)
{
    if (sub_09c6e50(pLayer) != 0.0f || !(time >= pLayer->vf_10()))
        sub_09c6e90(pLayer, 3, time);
}

// @func 0x0049ba10
void Unk_14b9410::vf_50(float time)
{
    Unk_AnimStateLayer* pLayerE2 = sub_09fa100(m_pAnimControl, 0xe2b990b9);
    Unk_AnimStateLayer* pLayer1A = sub_09fa100(m_pAnimControl, 0x1a4a5fda);
    Unk_AnimStateLayer* pLayer93 = sub_09fa100(m_pAnimControl, 0x9352ee46);
    if (pLayerE2)
        FadeOutLayer(pLayerE2, time);
    if (pLayer1A)
        FadeOutLayer(pLayer1A, time);
    if (pLayer93)
        FadeOutLayer(pLayer93, time);
}

// @func 0x0049bb40
void Unk_14b9410::vf_58()
{
    Unk_AnimStateLayer* pLayerE2 = sub_09fa100(m_pAnimControl, 0xe2b990b9);
    Unk_AnimStateLayer* pLayer1A = sub_09fa100(m_pAnimControl, 0x1a4a5fda);
    Unk_AnimStateLayer* pLayer93 = sub_09fa100(m_pAnimControl, 0x9352ee46);
    if (pLayerE2)
        sub_04df120(pLayerE2);
    if (pLayer1A)
        sub_04df120(pLayer1A);
    if (pLayer93)
        sub_04df120(pLayer93);
}

// @func 0x0049bbc0
void Unk_14b9410::vf_60(bool b)
{
    Unk_AnimStateLayer* pLayerE2 = sub_09fa100(m_pAnimControl, 0xe2b990b9);
    Unk_AnimStateLayer* pLayer1A = sub_09fa100(m_pAnimControl, 0x1a4a5fda);
    Unk_AnimStateLayer* pLayer93 = sub_09fa100(m_pAnimControl, 0x9352ee46);
    if (pLayerE2)
        sub_04df150(pLayerE2, b);
    if (pLayer1A)
        sub_04df150(pLayer1A, b);
    if (pLayer93)
        sub_04df150(pLayer93, b);
}

// @func 0x0049bc60
// The parent layers start state b, the additive layer state a (no ap reference, -1.0).
void Unk_14b9410::vf_68(uint32_t a, uint32_t b, bool c)
{
    Unk_AnimStateLayer* pLayerE2 = sub_09fa100(m_pAnimControl, 0xe2b990b9);
    Unk_AnimStateLayer* pLayer1A = sub_09fa100(m_pAnimControl, 0x1a4a5fda);
    Unk_AnimStateLayer* pLayer93 = sub_09fa100(m_pAnimControl, 0x9352ee46);
    if (pLayerE2) {
        sub_09ce110(pLayerE2, c);
        m_instanceId = sub_09cd8e0(pLayerE2, b, NULL, -1.0f);
    }
    if (pLayer1A) {
        sub_09ce110(pLayer1A, c);
        m_instanceId = sub_09cd8e0(pLayer1A, b, NULL, -1.0f);
    }
    if (pLayer93) {
        sub_09ce110(pLayer93, c);
        sub_09cd8e0(pLayer93, a, NULL, -1.0f);
    }
}

// @func 0x0049bd50
uint32_t Unk_14b9410::vf_70()
{
    Unk_AnimStateLayer* pLayer = sub_09fa100(m_pAnimControl, m_layerId);
    if (pLayer && !pLayer->m_3d)
        return m_state;
    return 0;
}

// @func 0x0049bd80
uint32_t Unk_14b9410::vf_78()
{
    Unk_AnimStateLayer* pLayer = sub_09fa100(m_pAnimControl, 0x1a4a5fda);
    if (!pLayer || pLayer->m_3d)
        return 0;
    return sub_09cd890(pLayer);
}

// @func 0x0049bdb0
bool Unk_14b9410::vf_80()
{
    Unk_AnimStateLayer* pLayer = sub_09fa100(m_pAnimControl, m_layerId);
    if (!pLayer)
        return false;
    // Slot +0x18 (Unk_AnimStateLayer: a count, 0x9cd850) is tested as 32 bits [V 0x49bdda], but
    // AnimLayer declares it bool: called through the vtable with the 32-bit return instead.
    typedef uint32_t (*Unk_LayerCountFn)(const AnimLayer*);
    if (((Unk_LayerCountFn)(*(void* const* const*)pLayer)[3])(pLayer) != 0)
        return true;
    const float target = sub_09c6e50(pLayer);
    return target != pLayer->GetCurrentFade();
}

// @func 0x0049be10
void Unk_14b9410::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_pAnimControl;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pAnimControl = q + delta;
    q = (char*)m_pOwner;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pOwner = (Process*)(q + delta);
}

// @func 0x0049be50
uint32_t Unk_14b9410::vf_90()
{
    return sub_09cd8d0(sub_09fa100(m_pAnimControl, m_layerId));
}

// @func 0x0049be70
// Restarts the current state of each layer at its phase with blend `time` (m_c8 1).  Only the
// first layer's current instance is checked for NULL (original behaviour).
void Unk_14b9410::vf_98(float time)
{
    Unk_AnimStateLayer* pLayerE2 = sub_09fa100(m_pAnimControl, 0xe2b990b9);
    Unk_AnimStateLayer* pLayer1A = sub_09fa100(m_pAnimControl, 0x1a4a5fda);
    Unk_AnimStateLayer* pLayer93 = sub_09fa100(m_pAnimControl, 0x9352ee46);
    if (pLayerE2 && sub_09fbd50(pLayerE2)) {
        const uint32_t state = sub_09cd890(pLayerE2);
        const float phase = sub_09fbd50(pLayerE2)->sub_09e2e50();
        Unk_AnimFadeParams params;
        InitFade(params, phase, time, time, 1);
        sub_09cd0d0(pLayerE2, state, &params);
    }
    if (pLayer1A) {
        const uint32_t state = sub_09cd890(pLayer1A);
        const float phase = sub_09fbd50(pLayer1A)->sub_09e2e50();
        Unk_AnimFadeParams params;
        InitFade(params, phase, time, time, 1);
        sub_09cd0d0(pLayer1A, state, &params);
    }
    if (pLayer93) {
        const uint32_t state = sub_09cd890(pLayer93);
        const float phase = sub_09fbd50(pLayer93)->sub_09e2e50();
        Unk_AnimFadeParams params;
        InitFade(params, phase, time, time, 1);
        sub_09cd0d0(pLayer93, state, &params);
    }
}

// @func 0x0049c190
void Unk_14b9410::vf_a0()
{
}

// @func 0x0049c1a0
void Unk_14b9410::SetHolstered(uint32_t a)
{
    if (a != 0 || !m_48)
        return;
    Unk_AnimStateLayer* pLayer = sub_09fa100(m_pAnimControl, 0x514cdecb);
    if (!pLayer) {
        AnimLayer* pParLayer = sub_09f9fe0(m_pAnimControl, 0x514cdecb, 0xb7613027, 1, 0x13b);
        RECON_ASSERT(pParLayer, "pParLayer", PLAYER_WEAPON_ANIM_CONTROL_FILE, "SetHolstered", 0x18b);
        sub_09f5120(pParLayer, 1, 1.0f, 0.1f);
        return;
    }
    sub_09c6ed0(pLayer);
    SetLayer4e8(pLayer);
    sub_09f5120(pLayer, 1, 1.0f, 0.1f);
    if (sub_09cd890(pLayer) == 0xb7613027)
        return;
    Unk_AnimFadeParams params;
    InitFade(params, 0.0f, 0.1f, 0.1f, 2);
    m_instanceId = sub_09cd0d0(pLayer, 0xb7613027, &params);
}

// @func 0x0049c350
void Unk_14b9410::vf_b0(uint32_t a)
{
    if (a != 0 || !m_48)
        return;
    Unk_AnimStateLayer* pLayer = sub_09fa100(m_pAnimControl, 0x514cdecb);
    if (pLayer)
        sub_09f5120(pLayer, 1, 0.0f, 0.1f);
}

// @func 0x0049c390
void Unk_14b9410::vf_b8(bool b)
{
    m_49 = b;
    if (b)
        vf_50(0.2f);
}

// The empty variant.

// @func 0x0049c3b0
void Unk_14b94e0::Init(void*, Process*, bool)
{
}

// @func 0x0049c3c0
void Unk_14b94e0::FadeToState(uint32_t, float, float)
{
}

// @func 0x0049c3d0
void Unk_14b94e0::vf_10(uint32_t, float, float)
{
}

// @func 0x0049c3e0
bool Unk_14b94e0::vf_18()
{
    return true;
}

// @func 0x0049c3f0
void Unk_14b94e0::vf_20(float, float)
{
}

// @func 0x0049c400
float Unk_14b94e0::vf_28(bool)
{
    return 0.0f;
}

// @func 0x0049c410
float Unk_14b94e0::vf_30()
{
    return 0.0f;
}

// @func 0x0049c420
float Unk_14b94e0::vf_38()
{
    return 0.0f;
}

// @func 0x0049c430
float Unk_14b94e0::vf_40()
{
    return 0.0f;
}

// @func 0x0049c440
void Unk_14b94e0::vf_48(float)
{
}

// @func 0x0049c450
void Unk_14b94e0::vf_50(float)
{
}

// @func 0x0049c460
void Unk_14b94e0::vf_58()
{
}

// @func 0x0049c470
void Unk_14b94e0::vf_60(bool)
{
}

// @func 0x0049c480
void Unk_14b94e0::vf_68(uint32_t, uint32_t, bool)
{
}

// @func 0x0049c490
uint32_t Unk_14b94e0::vf_70()
{
    return 0;
}

// @func 0x0049c4a0
uint32_t Unk_14b94e0::vf_78()
{
    return 0;
}

// @func 0x0049c4b0
bool Unk_14b94e0::vf_80()
{
    return false;
}

// @func 0x0049c4c0
void Unk_14b94e0::Relocate(int64_t, uintptr_t, uintptr_t)
{
}

// @func 0x0049c4d0
uint32_t Unk_14b94e0::vf_90()
{
    return 0;
}

// @func 0x0049c4e0
void Unk_14b94e0::vf_98(float)
{
}

// @func 0x0049c4f0
void Unk_14b94e0::vf_a0()
{
}

// @func 0x0049c500
void Unk_14b94e0::SetHolstered(uint32_t)
{
}

// @func 0x0049c510
void Unk_14b94e0::vf_b0(uint32_t)
{
}

// @func 0x0049c520
void Unk_14b94e0::vf_b8(bool)
{
}
