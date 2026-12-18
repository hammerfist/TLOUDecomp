// t1ps4/src/game/net/net-character-fire-animation.cpp (TU 398, 0x38aff0..0x38b535, 11 functions).
// Reconstruction by opus55-speech-1.  Path, PushLayer and 'pLayer' come from the assert
// strings.
//
// The fire-animation controller of a net character: weapon-fire animations play on up
// to five stacked layers whose ids are SID(<0x39f97f9c> + "1".."5"); a new shot takes
// the first free layer, and finished layers are faded out.  An abstract base (vtable
// 0x14b0008, four pure slots) and the concrete 0x28-byte class (vtable 0x14b0048)
// created by sub_038b010 for net-character.cpp.  Class names are INFERRED.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"   // BoundFrame
#include "unk/process.h"

// 0x9f5120 (tu_1111), as declared in unk/anim-layer.h.
class AnimLayer;
void sub_09f5120(AnimLayer* pLayer, float target, float time, uint8_t mode);

#define NET_CHARACTER_FIRE_ANIMATION_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-character-fire-animation.cpp"

static const I32 kNumFireLayers = 5;

StringId32 sub_0be8610(StringId32 base, const char* suffix, bool flag);   // id of "<base><suffix>" [I]

// ---------------------------------------------------------------------------
// Animation (anim-control.cpp / anim-layer, provisional; as in player-face.cpp).
// ---------------------------------------------------------------------------
void* sub_07dcc00(Process* pObj);                                           // anim control
U8*   sub_09fa7b0(void* pAnimControl);                                      // script info block
void* sub_09fa100(void* pAnimControl, StringId32 layer);                    // find layer
void* sub_09f9540(void* pAnimControl, StringId32 layer, I32 blendMode, U32 priority);   // create layer
void  sub_09fb640(void* pAnimControl, StringId32 layer, I32 a, float fadeTime);         // fade layer out [I]
void* sub_09fbd50(void* pLayer);                                            // current instance
float sub_09e2e50(void* pInstance);                                         // phase of the instance [I]

// A matrix row (unaligned 16-byte copies [V]).
struct Unk_Row
{
    Unk_Row() {}
    Unk_Row(float x_, float y_, float z_, float w_) { __m128 v = _mm_setr_ps(x_, y_, z_, w_); _mm_storeu_ps(&x, v); }
    float x, y, z, w;
};

// Fade-to-state parameters of sub_09cd0d0 (0xd0 bytes; the block of player-face.cpp).
struct Unk_FadeParams
{
    Unk_FadeParams()
        : m_startPhase(0.0f), m_fadeIn(0.0f), m_blendTime(0.0f), m_apChannel(0), field_c0(0),
          field_c8(1)
    {
        m_mat[0] = Unk_Row(1.0f, 0.0f, 0.0f, 0.0f);
        m_mat[1] = Unk_Row(0.0f, 1.0f, 0.0f, 0.0f);
        m_mat[2] = Unk_Row(0.0f, 0.0f, 1.0f, 0.0f);
        m_mat[3] = Unk_Row(0.0f, 0.0f, 0.0f, 1.0f);
        field_b0[0] = 0; field_b0[1] = 0; field_b0[2] = 0; field_b0[3] = 0;
        m_flag0 = 0; m_flag1 = 0; m_flag2 = 0; m_flag3 = 0; m_flag4 = 0;
        m_flag5 = 0; m_flag6 = 0; m_flag7 = 0; m_flag8 = 0; m_flag9 = 0;
    }

    BoundFrame m_apRef;        // +0x00
    Unk_Row    m_mat[4];       // +0x60 identity, written row by row [V]
    float      m_startPhase;   // +0xa0
    float      m_fadeIn;       // +0xa4
    float      m_blendTime;    // +0xa8
    StringId32 m_apChannel;    // +0xac
    U32        field_b0[4];    // +0xb0
    U64        field_c0;       // +0xc0
    U8         field_c8;       // +0xc8 1
    U16        m_flag0 : 1;    // +0xc9 bits 0..9 cleared
    U16        m_flag1 : 1;
    U16        m_flag2 : 1;
    U16        m_flag3 : 1;
    U16        m_flag4 : 1;
    U16        m_flag5 : 1;
    U16        m_flag6 : 1;
    U16        m_flag7 : 1;
    U16        m_flag8 : 1;
    U16        m_flag9 : 1;
};
U32 sub_09cd0d0(void* pLayer, StringId32 stateId, const Unk_FadeParams* pParams);

class Unk_NetFireAnimationBase
{
public:
    virtual ~Unk_NetFireAnimationBase();
    virtual void Init(Process* pOwner) = 0;
    virtual void Update() = 0;
    virtual void Relocate(intptr_t delta, uintptr_t lo, uintptr_t hi) = 0;
    virtual void PlayFire(StringId32 anim) = 0;
};

class Unk_NetFireAnimation : public Unk_NetFireAnimationBase
{
public:
    virtual ~Unk_NetFireAnimation();
    virtual void Init(Process* pOwner);
    virtual void Update();
    virtual void Relocate(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void PlayFire(StringId32 anim);

    I32  FindFreeLayer();
    void PushLayer(StringId32 anim, StringId32 layerId, I32 blendMode, float fadeTime, float weight);

    Process*   m_pOwner;                    // +0x08 [V]
    StringId32 m_layerIds[kNumFireLayers];  // +0x10 [V]
};

// @func 0x0038aff0 sym=_ZN24Unk_NetFireAnimationBaseD2Ev
Unk_NetFireAnimationBase::~Unk_NetFireAnimationBase()
{
}

// @func 0x0038b000 sym=_ZN24Unk_NetFireAnimationBaseD0Ev

// @func 0x0038b010
// Factory (caller sub_03a87e0).
Unk_NetFireAnimationBase* sub_038b010()
{
    return new Unk_NetFireAnimation;
}

// @func 0x0038b030 sym=_ZN20Unk_NetFireAnimationD2Ev
Unk_NetFireAnimation::~Unk_NetFireAnimation()
{
}

// @func 0x0038b040 sym=_ZN20Unk_NetFireAnimationD0Ev

// @func 0x0038b050
// Slot +0x10: the five layer ids.
void Unk_NetFireAnimation::Init(Process* pOwner)
{
    m_pOwner = pOwner;
    char buf[16];
    for (I32 i = 0; i < kNumFireLayers; i++) {
        sprintf(buf, "%d", i + 1);
        m_layerIds[i] = sub_0be8610(0x39f97f9c, buf, true);
    }
}

// @func 0x0038b140
// Slot +0x18: fades out every layer whose animation has finished (phase 1).
void Unk_NetFireAnimation::Update()
{
    void* pAc = sub_07dcc00(m_pOwner);
    if (!pAc)
        return;
    for (I32 i = 0; i < kNumFireLayers; i++) {
        if (void* pLayer = sub_09fa100(pAc, m_layerIds[i]))
            if (void* pInst = sub_09fbd50(pLayer))
                if (sub_09e2e50(pInst) == 1.0f)
                    sub_09fb640(pAc, m_layerIds[i], 1, 0.0f);
    }
}

// @func 0x0038b2d0
// Slot +0x20.
void Unk_NetFireAnimation::Relocate(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_pOwner;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pOwner = (Process*)(q + delta);
}

// @func 0x0038b2f0
// Slot +0x28: plays a fire animation on the first free layer (none: dropped).
void Unk_NetFireAnimation::PlayFire(StringId32 anim)
{
    if (anim == 0)
        return;
    I32 index = FindFreeLayer();
    if (index == -1)
        return;
    PushLayer(anim, m_layerIds[index], 2, 0.0f, -1.0f);
}

// @func 0x0038b340
// Index of the first layer not in use, or -1.
I32 Unk_NetFireAnimation::FindFreeLayer()
{
    void* pAc = sub_07dcc00(m_pOwner);
    for (I32 i = 0; i < kNumFireLayers; i++) {
        // Q14: the in-use test kept as a bool, which gives the original's sete for layer 1.
        bool used = sub_09fa100(pAc, m_layerIds[i]) != NULL;
        if (!used)
            return i;
    }
    return -1;
}

// @func 0x0038b3d0
// PushLayer (string-evidence, assert 'pLayer' line 0x4b).
void Unk_NetFireAnimation::PushLayer(StringId32 anim, StringId32 layerId, I32 blendMode, float fadeTime, float weight)
{
    void* pAc = sub_07dcc00(m_pOwner);
    void* pLayer = sub_09fa100(pAc, layerId);
    if (!pLayer) {
        pLayer = sub_09f9540(pAc, layerId, blendMode, 0x64);
        if (!pLayer) {
            RECON_ASSERT(false, "pLayer", NET_CHARACTER_FIRE_ANIMATION_FILE, "PushLayer", 0x4b);
            return;
        }
    }
    *(StringId32*)(sub_09fa7b0(pAc) + 0x58) = anim;
    sub_09f5120((AnimLayer*)pLayer, weight > 1.0f ? weight : 1.0f, fadeTime, true);
    Unk_FadeParams params;
    sub_09cd0d0(pLayer, 0x583d9c04, &params);
}
