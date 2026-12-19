// Reconstruction of TU 498 (0x4d0130..0x4d0a17, 10 functions) by play-9.
// No source-path string; the TU lies between TU 497 and game/player/player-fire.cpp (TU 500).
// Module: game/player (tu_modules.csv, neighbour interpolation, medium).
//
// A controller of the player (placeholder Unk_14bb2b0, vtable 0x14bb2b0, 0x180 bytes), derived
// from the move action controller of TU 829 (MoveActionController, unk/gamelib-player.h) and
// created by player.cpp 0x49db98.  Each update (slot +0x30) decides which of two anim layers may
// play (mask bits: 1 = layer 0x84e8b7d4, blend mode 1; 2 = layer 0x070c6823, blend mode 2),
// starts their anims and fades the others out.  Anim ids, weights and fade times come from the DC
// record 0xed735620; the literals are the defaults for a missing record.  Roles [I].
//
// Vtable 0x14bb2b0 (8 slots): D1 0x4d01c0, D0 0x4d01e0, 0x7f4b10 (base), relocate 0x4d0210,
// 0x7f4b30 and 0x439ac0 (base, empty), update 0x4d0220, 0x4d0250.
// All names are placeholders.
#include <stddef.h>
#include <stdint.h>

#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"

#include "unk/process.h"
#include "unk/script.h"           // LookupPointer
#include "unk/game-object.h"      // Character, sub_07dcc00
#include "unk/bound-frame.h"
#include "unk/anim-layer.h"       // anim layers, Unk_AnimFadeParams, Unk_AnimTrack
#include "unk/gamelib-anim.h"     // sub_09f9630
#include "unk/game-ai.h"          // Unk_AiFrame
#include "unk/gamelib-player.h"   // MoveActionController
#include "unk/player-jumps.h"     // sub_0588dc0
#include "unk/game-player.h"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// DC record 0xed735620 (file-local: no other TU reads it).  [V 0x4d02f0..0x4d08be]
struct Unk_ed735620
{
    float      m_00;   // +0x00 [V] upper bound of the value of the +0x3e8 object's slot +0x108
    StringId32 m_04;   // +0x04 [V] anim of layer 0x84e8b7d4
    float      m_08;   // +0x08 [V] its fade target
    StringId32 m_0c;   // +0x0c [V] anim of layer 0x070c6823
    float      m_10;   // +0x10 [V] its fade target
    float      m_14;   // +0x14 [V] fade-out time, general
    float      m_18;   // +0x18 [V] fade-out time, slot +0x208 of the +0x1088 object set
    float      m_1c;   // +0x1c [V] fade-out time, player slot +0x950 set
    float      m_20;   // +0x20 [V] fade-out time, player in state 0xbc9990a7
};

class Unk_14bb2b0 : public MoveActionController
{
public:
    Unk_14bb2b0() : m_168(NULL), m_170(NULL) {}
    virtual ~Unk_14bb2b0();
    virtual void vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_30();   // +0x30 per-frame update
    virtual bool vf_38();   // +0x38 layer 0x84e8b7d4 is playing

    U32  sub_04d02f0();
    void sub_04d0470(U32 mask);
    void sub_04d07f0(U32 mask);
    bool sub_04d0950(const Unk_AnimStateLayer* pLayer, StringId32 animId, bool flip, Character* pPlayer,
                     Unk_AnimTrack* pTrack, void** ppCache);

    void* AnimControl() const { return sub_07dcc00(m_pOwner); }

    Unk_AnimTrack m_track128;   // +0x128 [V] track of layer 0x84e8b7d4
    Unk_AnimTrack m_track148;   // +0x148 [V] track of layer 0x070c6823
    void*         m_168;        // +0x168 [V] anim lookup cache of m_track128 (sub_0588dc0)
    void*         m_170;        // +0x170 [V] the same for m_track148
    U64           pad_178;      // UNRESOLVED: not touched by the constructor [V size 0x180]
};
static_assert(sizeof(Unk_14bb2b0) == 0x180, "Unk_14bb2b0 size");

// @func 0x004d0130
// Factory (caller player.cpp 0x49db98).
MoveActionController* sub_04d0130()
{
    return new Unk_14bb2b0;
}

// @func 0x004d01c0 sym=_ZN11Unk_14bb2b0D1Ev
// @func 0x004d01e0 sym=_ZN11Unk_14bb2b0D0Ev
Unk_14bb2b0::~Unk_14bb2b0()
{
}

// @func 0x004d0210
void Unk_14bb2b0::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x004d0220
void Unk_14bb2b0::vf_30()
{
    const U32 mask = sub_04d02f0();
    sub_04d0470(mask);
    sub_04d07f0(~mask);
}

// @func 0x004d0250
bool Unk_14bb2b0::vf_38()
{
    Unk_AnimStateLayer* pLayer = sub_09fa100(AnimControl(), 0x84e8b7d4);
    if (pLayer && sub_09fbd30(pLayer) && sub_09c6e50(pLayer) > 0.0f)
        return true;
    // Original: the second test repeats the first layer id instead of 0x070c6823 [V 0x4d02a8].
    pLayer = sub_09fa100(AnimControl(), 0x84e8b7d4);
    if (pLayer && sub_09fbd30(pLayer) && sub_09c6e50(pLayer) > 0.0f)
        return true;
    return false;
}

// @func 0x004d02f0
// Layers that may play now (bit mask, see the file header).
U32 Unk_14bb2b0::sub_04d02f0()
{
    const void* pState = sub_04a0d90(m_pOwner);
    if (pState && !UNK_AT(const U8, pState, 0x30))
        return 0;
    const U8* pMode = sub_0472b10(&UNK_AT(U8, m_pOwner, 0x2528));
    if (pMode && !pMode[0xcc])
        return 0;
    if (sub_04a5810(m_pOwner))
        return 0;
    if (UNK_VCALL(bool, m_pOwner, 0x968)(m_pOwner))
        return 0;

    const Unk_ed735620* pRec = (const Unk_ed735620*)LookupPointer(0xed735620);
    U32 mask = 3;
    if (UNK_VCALL(void*, m_pOwner, 0x720)(m_pOwner))
        mask = (sub_06c1510(UNK_VCALL(void*, m_pOwner, 0x720)(m_pOwner)) ? 0 : 1) | 2;

    void* p1100 = UNK_AT(void*, m_pOwner, 0x1100);
    const Unk_AiFrame frames = UNK_VCALL(Unk_AiFrame, p1100, 0x80)(p1100);
    bool recent = false;
    if ((float)frames.m_value / 300.0f < 10.0f) {
        p1100 = UNK_AT(void*, m_pOwner, 0x1100);
        recent = UNK_VCALL(bool, p1100, 0x88)(p1100);
    }
    if (sub_0a7f180(m_pOwner, 0xbc9990a7))
        return 0;
    if (recent)
        return mask;
    void* p3e8 = UNK_AT(void*, m_pOwner, 0x3e8);
    const float v = UNK_VCALL(float, p3e8, 0x108)(p3e8);
    if ((pRec ? pRec->m_00 : 0.25f) > v)
        return mask;
    return 0;
}

// Fade parameters of the two layers: time in m_a4 and m_a8, m_c8 = 1, every flag bit clear.
static inline void InitFade(Unk_AnimFadeParams& params, float time)
{
    params.m_a0 = 0.0f;
    params.m_a4 = time;
    params.m_a8 = time;
    params.m_c8 = 1;
    params.m_hasApRef = 0;
    params.m_c9_9 = 0;
}

// @func 0x004d0470
// Starts the layers of `mask` and fades them in.
void Unk_14bb2b0::sub_04d0470(U32 mask)
{
    const Unk_ed735620* pRec = (const Unk_ed735620*)LookupPointer(0xed735620);
    void* pAnimControl = AnimControl();
    const bool flip = sub_09fbd50(sub_09fad80(pAnimControl))->m_12c & 1;
    UNK_AT(U32, sub_09f9630(pAnimControl), 0x23c) = flip;

    if (mask & 1) {
        float time = 0.4f;
        Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, 0x84e8b7d4);
        if (!pLayer) {
            pLayer = (Unk_AnimStateLayer*)sub_09f9540(pAnimControl, 0x84e8b7d4, 1, 0x12f);
            time = 0.0f;
        }
        if (pLayer) {
            const StringId32 animId = pRec ? pRec->m_04 : 0x61cdeb3d;
            if (sub_04d0950(pLayer, animId, flip, m_pOwner, &m_track128, &m_168)) {
                Unk_AnimFadeParams params;
                InitFade(params, time);
                sub_09cd0d0(pLayer, animId, &params);
                sub_09f5120(pLayer, pRec ? pRec->m_08 : 1.0f, 0.4f, 1);
            }
        }
    }
    if (mask & 2) {
        float time = 0.4f;
        Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, 0x070c6823);
        if (!pLayer) {
            pLayer = (Unk_AnimStateLayer*)sub_09f9540(pAnimControl, 0x070c6823, 2, 0x12e);
            time = 0.0f;
        }
        if (pLayer) {
            const StringId32 animId = pRec ? pRec->m_0c : 0xefbdffa6;
            if (sub_04d0950(pLayer, animId, flip, m_pOwner, &m_track148, &m_170)) {
                Unk_AnimFadeParams params;
                InitFade(params, time);
                sub_09cd0d0(pLayer, animId, &params);
                sub_09f5120(pLayer, pRec ? pRec->m_10 : 1.0f, 0.4f, 1);
            }
        }
    }
}

// @func 0x004d07f0
// Fades the layers of `mask` out; the time depends on what the player is doing.
void Unk_14bb2b0::sub_04d07f0(U32 mask)
{
    const Unk_ed735620* pRec = (const Unk_ed735620*)LookupPointer(0xed735620);
    float time = pRec ? pRec->m_14 : 0.8f;
    void* p1088 = UNK_AT(void*, m_pOwner, 0x1088);
    if (UNK_VCALL(bool, p1088, 0x208)(p1088))
        time = pRec ? pRec->m_18 : 0.25f;
    else if (UNK_VCALL(bool, m_pOwner, 0x950)(m_pOwner))
        time = pRec ? pRec->m_1c : 0.4f;
    else if (sub_0a7f180(m_pOwner, 0xbc9990a7))
        time = pRec ? pRec->m_20 : 0.4f;
    else if (UNK_VCALL(bool, m_pOwner, 0x6c8)(m_pOwner))
        time = 0.1f;

    if (mask & 1) {
        Unk_AnimStateLayer* pLayer = sub_09fa100(AnimControl(), 0x84e8b7d4);
        if (pLayer)
            sub_09c6e90(pLayer, time, 1);
    }
    if (mask & 2) {
        Unk_AnimStateLayer* pLayer = sub_09fa100(AnimControl(), 0x070c6823);
        if (pLayer)
            sub_09c6e90(pLayer, time, 1);
    }
}

// @func 0x004d0950
// Whether the layer has to be restarted: nothing plays, another state or flip plays, or the track
// of `animId` (looked up again into *pTrack) resolves to another anim.
bool Unk_14bb2b0::sub_04d0950(const Unk_AnimStateLayer* pLayer, StringId32 animId, bool flip,
                              Character* pPlayer, Unk_AnimTrack* pTrack, void** ppCache)
{
    if (!sub_09fbd30(pLayer))
        return true;
    if (sub_09cd890(pLayer) != animId)
        return true;
    if ((bool)(sub_09fbd30(pLayer)->m_12c & 1) != flip)
        return true;
    *pTrack = sub_0588dc0(pPlayer, animId, pTrack, ppCache);
    return pTrack->d != sub_09b6a20(sub_09fbd30(pLayer));
}
