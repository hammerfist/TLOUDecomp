// shared/src/ndlib/anim/anim-control-step.cpp (TU 1430, 0xc1de00..0xc1e371, 6 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// The step of an animation control: its layer entries (0x20 bytes, +0x28, count +0x20) are
// bubble-sorted by their sort key, then every active layer's begin-step is called directly
// for its type (1, 2, 4, 8, 0x10).  0xc1de00 / 0xc1dec0 are the TU's copies of the static
// helpers.
//
// Names with image evidence: SortLayers, BeginStepInternal (assert function names),
// m_numLayers, pEntries (assert text).  The control class name is a placeholder.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/anim-layer.h"

#define ANIM_CONTROL_STEP_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-control-step.cpp"

// @func 0x00c1de00 sym=_ZL11sub_0c1de00PcmPKcz
// @func 0x00c1dec0 sym=_ZL11sub_0c1dec0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c1de00, sub_0c1dec0)

// Layer entry, 0x20 bytes. [V]
struct Unk_AnimLayerEntry
{
    uint32_t   m_00;        // +0x00
    AnimLayer* m_pLayer;    // +0x08
    uint32_t   m_sortKey;   // +0x10
    bool       m_active;    // +0x14
    uint32_t   m_type;      // +0x18 layer type (AnimLayer constructor argument)
};

// Begin-step of the layer types that override slot 6 (other TUs).
void sub_09b6050(AnimLayer* pLayer, void* pControl, float dt);   // type 1
void BeginStep(AnimLayer* pLayer, void* pControl, float dt);     // type 2 (anim-state-layer-step.cpp)

class Unk_AnimControl
{
public:
    void SortLayers(Unk_AnimLayerEntry* pEntries);
    void BeginStepInternal(float dt);

    uint8_t             pad_00[0x0c];
    uint32_t            m_0c;           // +0x0c cleared at every step
    uint8_t             pad_10[0x10];
    uint32_t            m_numLayers;    // +0x20
    uint32_t            pad_24;
    Unk_AnimLayerEntry* m_pEntries;     // +0x28
};

// @func 0x00c1dfe0
// Empty.  UNRESOLVED.
void sub_0c1dfe0()
{
}

// @func 0x00c1dff0
// Empty.  UNRESOLVED.
void sub_0c1dff0()
{
}

// @func 0x00c1e000
// Name: SortLayers [string-evidence: assert function name, expression 'pEntries'].
// Bubble sort by ascending sort key.
void Unk_AnimControl::SortLayers(Unk_AnimLayerEntry* pEntries)
{
    RECON_ASSERT(pEntries, "pEntries", ANIM_CONTROL_STEP_FILE, "SortLayers", 0x2c);
    bool swapped;
    do {
        swapped = false;
        for (uint64_t i = m_numLayers - 1; i != 0; i--) {
            if (pEntries[i].m_sortKey < pEntries[i - 1].m_sortKey) {
                Unk_AnimLayerEntry tmp = pEntries[i];
                pEntries[i] = pEntries[i - 1];
                pEntries[i - 1] = tmp;
                swapped = true;
            }
        }
    } while (swapped);
}

// @func 0x00c1e110
// Name: BeginStepInternal [string-evidence: assert function name, expressions 'm_numLayers',
// 'pEntries'].  Caller sub_09fae40.
void Unk_AnimControl::BeginStepInternal(float dt)
{
    m_0c = 0;
    RECON_ASSERT(m_numLayers, "m_numLayers", ANIM_CONTROL_STEP_FILE, "BeginStepInternal", 0x54);
    Unk_AnimLayerEntry* pEntries = m_pEntries;
    RECON_ASSERT(pEntries, "pEntries", ANIM_CONTROL_STEP_FILE, "BeginStepInternal", 0x56);
    if (m_numLayers >= 2)
        SortLayers(pEntries);
    for (uint64_t i = 0; i < m_numLayers; i++) {
        Unk_AnimLayerEntry& entry = pEntries[i];
        if (!entry.m_active)
            continue;
        switch (entry.m_type) {
        case 1: {
            AnimLayer* pLayer = entry.m_pLayer;
            sub_09b6050(pLayer, pLayer->m_3e ? NULL : this, dt);
            break;
        }
        case 2: {
            AnimLayer* pLayer = entry.m_pLayer;
            BeginStep(pLayer, pLayer->m_3e ? NULL : this, dt);
            break;
        }
        case 4:
        case 8: {
            AnimLayer* pLayer = entry.m_pLayer;
            pLayer->AnimLayer::vf_30(pLayer->m_3e ? NULL : this, dt);
            break;
        }
        case 0x10: {
            AnimCmdGeneratorLayer* pLayer = (AnimCmdGeneratorLayer*)entry.m_pLayer;
            pLayer->AnimCmdGeneratorLayer::vf_30(pLayer->m_3e ? NULL : this, dt);
            break;
        }
        }
    }
}
