// shared/src/ndlib/anim/anim-cmd-generator-layer.cpp (TU 1120, 0xa067c0..0xa06ca1, 13 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// AnimCmdGeneratorLayer (vt_14eb3c8, address point +0x10): an animation layer of type 0x10
// that hands command generation to an external generator object (+0x40).  Declarations in
// unk/anim-layer.h.  0xa067c0 / 0xa06880 are the TU's copies of the static helpers.
//
// Names with image evidence: AnimCmdGeneratorLayer, AnimLayer::Setup, m_pAnimCmdGenerator.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/anim-layer.h"

#define ANIM_CMD_GENERATOR_LAYER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-cmd-generator-layer.cpp"

// @func 0x00a067c0 sym=_ZL11sub_0a067c0PcmPKcz
// @func 0x00a06880 sym=_ZL11sub_0a06880PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a067c0, sub_0a06880)

// @func 0x00a069a0
// Constructor (layer type 0x10); callers sub_09f8ea0, sub_09f8f30.
AnimCmdGeneratorLayer::AnimCmdGeneratorLayer(void* a, void* b)
    : AnimLayer(0x10, a, b)
{
    m_pAnimCmdGenerator = NULL;
}

// @func 0x00a069e0
// Slot 0: base relocation, then the generator pointer.
void AnimCmdGeneratorLayer::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    AnimLayer::Relocate(delta, lo, hi);
    char* q = (char*)m_pAnimCmdGenerator;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pAnimCmdGenerator = (Unk_AnimCmdGenerator*)(q + delta);
}

// @func 0x00a06a30
// Slot 4: active while the fade is positive.  INFERRED role.
bool AnimCmdGeneratorLayer::vf_20() const
{
    return m_fade > 0.0f;
}

// @func 0x00a06a50
// Slot 1: the layer fade scaled by the generator's.
float AnimCmdGeneratorLayer::GetCurrentFade() const
{
    float fade = m_fade;
    return m_pAnimCmdGenerator->vf_38() * fade;
}

// @func 0x00a06a80
// INFERRED: emit commands: the generator's, then (for a non-zero instance) opcode 9
// blending instance 1 into 0 with the current fade.  Caller sub_09fb140.
void sub_0a06a80(AnimCmdGeneratorLayer* self, Unk_AnimCmdList* pList, void* a, void* b, bool instance)
{
    self->m_pAnimCmdGenerator->Generate(pList, a, b, instance);
    if (instance) {
        float fade = self->GetCurrentFade();
        uint32_t n = pList->m_numWords;
        uint32_t* w = pList->m_pWords;
        AnimCmdHeader(w, n, 9, 6);
        w[n + 1] = 0;
        w[n + 2] = 1;
        w[n + 3] = 0;
        w[n + 4] = 1;
        *(float*)&w[n + 5] = fade;
        pList->m_numWords = n + 6;
        pList->m_maxInstance = pList->m_maxInstance > 1u ? pList->m_maxInstance : 1u;
    }
}

// @func 0x00a06b20
// The generator's slot +0x18 result.  UNRESOLVED: result type and role.
Unk_AnimCmdGenResult sub_0a06b20(const AnimCmdGeneratorLayer* self)
{
    return self->m_pAnimCmdGenerator->vf_18();
}

// @func 0x00a06b40 sym=_ZN21AnimCmdGeneratorLayer5SetupEjj
// Slot 5.  Name: 'Setup' [string-evidence: assert function name and message].
void AnimCmdGeneratorLayer::Setup(uint32_t a, uint32_t b)
{
    RECON_ASSERTF(false, "false", ANIM_CMD_GENERATOR_LAYER_FILE, "Setup", 0x3c,
                  "This variant of AnimLayer::Setup() is not intended to be used on AnimCmdGeneratorLayer");
    Setup(a, b, NULL);
}

// @func 0x00a06bd0 sym=_ZN21AnimCmdGeneratorLayer5SetupEjjPv
// Slot 9: base setup, then the generator (must not be NULL).
void AnimCmdGeneratorLayer::Setup(uint32_t a, uint32_t b, void* pData)
{
    AnimLayer::Setup(a, b, pData);
    m_pAnimCmdGenerator = (Unk_AnimCmdGenerator*)pData;
    RECON_ASSERT(m_pAnimCmdGenerator, "m_pAnimCmdGenerator", ANIM_CMD_GENERATOR_LAYER_FILE, "Setup", 0x45);
}

// @func 0x00a06c30
// Slot 6: forwards to the generator (slot +0x30, then slot +0x20 with the argument, or NULL
// while the fade is below 1), then the base implementation.  INFERRED roles.
void AnimCmdGeneratorLayer::vf_30(void* pArg, float f)
{
    m_pAnimCmdGenerator->vf_30(pArg);
    if (m_fade < 1.0f)
        m_pAnimCmdGenerator->vf_20(NULL);
    else
        m_pAnimCmdGenerator->vf_20(pArg);
    AnimLayer::vf_30(pArg, f);
}

// @func 0x00a06c90
// Slot 7: empty.
void AnimCmdGeneratorLayer::vf_38()
{
}

// @func 0x00a06ca0
// Empty (caller sub_09faf50).  UNRESOLVED: parameters.
void sub_0a06ca0()
{
}
