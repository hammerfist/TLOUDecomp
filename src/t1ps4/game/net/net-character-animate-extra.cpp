// net-character-animate.cpp, TU439. Unk_NetCharacterAnimate slot +0x70.
// The old class declaration has a bool return. Both callers in ss-animate
// ignore it, and the field_34 == 7 branch returns without setting AL.
// Keep a free function here to express only the observed effects.
#include "unk/net-character-animate-extra.h"

// @func 0x00412400
void sub_0412400(SsAnimate* self)
{
    Unk_SsAnimateRequest request=self->m_request;
    if (request.field_34==7) return;
    auto layer=(Unk_AnimStateLayer*)self->sub_075d840();
    if (!layer) return;
    float fade=self->m_request.m_fadeOut;
    sub_09ce110(layer,2);
    sub_09ce110(layer,4);
    Unk_AnimFadeParams params;
    params.m_a0=0;
    params.m_a4=fade;
    params.m_a8=fade;
    params.m_c8=1;
    params.m_hasApRef=0;
    params.m_c9_9=0;
    sub_09cd0d0(layer,0x41c84248,&params);
}
