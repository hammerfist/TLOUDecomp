// TU 1078, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009c6b80 sym=_ZL11sub_09c6b80PcmPKcz


// @func 0x009c6c40 sym=_ZL11sub_09c6c40PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09c6b80, sub_09c6c40)
#include "unk/anim-layer.h"


// @func 0x009c6d60 sym=_ZN9AnimLayerC2EjPvS0_
AnimLayer::AnimLayer(uint32_t type, void* a, void* b)
    : m_type(type), m_10((const Unk_AnimTable*)a), m_18((Unk_AnimOverlay*)b),
      m_20(0), m_24(1), m_fade(0), m_2c(0), m_30(0), m_34(1), m_38(0),
      m_3c(0), m_3d(0), m_3e(0) {}

// @func 0x009c6db0
void AnimLayer::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    const char* a=(const char*)m_10;
    if (a<(const char*)hi && a>=(const char*)lo && a) m_10=(const Unk_AnimTable*)(a+delta);
    char* b=(char*)m_18;
    if (b<(char*)hi && b>=(char*)lo && b) m_18=(Unk_AnimOverlay*)(b+delta);
}

// @func 0x009c6df0
void AnimLayer::Setup(uint32_t a, uint32_t b)
{
    m_20=a;
    m_24=b;
    // Q14: statement order chosen to reproduce the store order (+0x3d first, +0x3c and
    // +0x3d not merged) [V 0x9c6dfe].
    m_3d=0;
    m_fade=m_2c=m_30=0;
    m_34=1;
    m_38=0;
    m_3c=0;
    m_3e=0;
}

// @func 0x009c6e20
int32_t sub_09c6e20(const AnimLayer* p) { return p->m_24; }

// @func 0x009c6e30
const Unk_AnimTable* sub_09c6e30(const AnimLayer* p) { return p->m_10; }

// @func 0x009c6e40
Unk_AnimOverlay* sub_09c6e40(const AnimLayer* p) { return p->m_18; }

// @func 0x009c6e50
float sub_09c6e50(const AnimLayer* p) { return p->m_2c; }

// @func 0x009c6e60
bool sub_09c6e60(const AnimLayer* p) { return p->m_fade==0 && p->m_fade==p->m_2c; }

// @func 0x009c6e90
void sub_09c6e90(AnimLayer* p,float time,uint8_t mode)
{
    sub_09f5120(p, 0, time, mode);
    p->m_3d=1;
}

// @func 0x009c6ec0
bool AnimLayer::vf_18() const { return false; }

// @func 0x009c6ed0
void sub_09c6ed0(AnimLayer* p) { p->m_3d=0; }

// @func 0x009c6ee0
float AnimLayer::GetCurrentFade() const { return m_fade; }

// @func 0x009c6ef0
float AnimLayer::vf_10() const { return m_30; }

// @func 0x009c6f00
void AnimLayer::vf_40() {}
