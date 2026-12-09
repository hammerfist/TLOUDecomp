// shared/src/ndlib/anim/anim-pose-layer.cpp (TU 1429, 0xc1d9e0..0xc1ddf6, 10 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// AnimPoseLayer (vt_14f2c18, address point +0x10): an animation layer of type 4 that plays a
// fixed pose (+0x40).  Declarations in unk/anim-layer.h.  0xc1d9e0 / 0xc1daa0 are the TU's
// copies of the static snprintf / assert-message helpers.
//
// Names with image evidence: AnimPoseLayer, AnimLayer::Setup (assert message and function
// name 'Setup').
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/anim-layer.h"

#define ANIM_POSE_LAYER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-pose-layer.cpp"

// @func 0x00c1d9e0 sym=_ZL11sub_0c1d9e0PcmPKcz
// @func 0x00c1daa0 sym=_ZL11sub_0c1daa0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c1d9e0, sub_0c1daa0)

static inline void Unk_Relocate(void*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)   // pointer compares (reproduces the branch order)
        p = q + delta;
}

// @func 0x00c1dbc0
// Constructor (layer type 4).
AnimPoseLayer::AnimPoseLayer(void* a, void* b)
    : AnimLayer(4, a, b)
{
    m_pPose = NULL;
}

// @func 0x00c1dc00
// Slot 0: base relocation, then the pose pointer.
void AnimPoseLayer::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    AnimLayer::Relocate(delta, lo, hi);
    Unk_Relocate((void*&)m_pPose, delta, lo, hi);
}

// @func 0x00c1dc50
// Slot 4: has a pose.  INFERRED role.
bool AnimPoseLayer::vf_20() const
{
    return m_pPose != NULL;
}

// @func 0x00c1dc60
// Slot 3: always false for a pose layer.
bool AnimPoseLayer::vf_18() const
{
    return false;
}

// @func 0x00c1dc70 sym=_ZN13AnimPoseLayer5SetupEjj
// Slot 5.  Name: 'Setup' [string-evidence: assert function name and message].
void AnimPoseLayer::Setup(uint32_t a, uint32_t b)
{
    RECON_ASSERTF(false, "false", ANIM_POSE_LAYER_FILE, "Setup", 0x2f,
                  "This variant of AnimLayer::Setup() is not intended to be used on AnimPoseLayer");
    Setup(a, b, NULL);
}

// @func 0x00c1dd00 sym=_ZN13AnimPoseLayer5SetupEjjPv
// Slot 9: base setup, then remember the pose.  INFERRED: overload of Setup.
void AnimPoseLayer::Setup(uint32_t a, uint32_t b, void* pData)
{
    AnimLayer::Setup(a, b, pData);
    m_pPose = (Unk_AnimPose*)pData;
}

// @func 0x00c1dd20
// Empty (one caller, 0x9fb140 / 0x9faf50 area).  UNRESOLVED: parameters.
void sub_0c1dd20()
{
}

// @func 0x00c1dd30
// INFERRED: emit the pose commands: opcode 0xc (instance, pose words) and, for a non-zero
// instance, opcode 9 blending instance 1 into 0 with the layer's current fade.
// UNRESOLVED: the two unused middle parameters.
void sub_0c1dd30(AnimPoseLayer* self, Unk_AnimCmdList* pList, void* unused2, void* unused3, bool instance)
{
    (void)unused2;
    (void)unused3;
    Unk_AnimPose pose = *self->m_pPose;
    uint32_t n = pList->m_numWords;
    uint32_t* w = pList->m_pWords;
    AnimCmdHeader(w, n, 0xc, 8);
    w[n + 1] = instance;
    *(uint64_t*)&w[n + 2] = pose.m_08;
    *(uint64_t*)&w[n + 4] = pose.m_10;
    *(uint64_t*)&w[n + 6] = pose.m_00;
    pList->m_numWords = n + 8;
    pList->m_maxInstance = pList->m_maxInstance > (uint32_t)instance ? pList->m_maxInstance : (uint32_t)instance;

    if (instance) {
        float fade = self->GetCurrentFade();
        n = pList->m_numWords;
        w = pList->m_pWords;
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
