// TU 1096, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009dff60 sym=_ZL11sub_09dff60PcmPKcz


// @func 0x009e0020 sym=_ZL11sub_09e0020PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09dff60, sub_09e0020)
#include <math.h>
#include "unk/anim-layer.h"
float sub_09dbeb0(uint32_t type,float t);


// @func 0x009e0140
float sub_09e0140(const Unk_AnimSimpleInstance* p) { return p->m_phase; }

// @func 0x009e0150
float sub_09e0150(const Unk_AnimSimpleInstance* p) { return p->m_80; }

// @func 0x009e0300
const Unk_9f99e0_Clip* sub_09e0300(const Unk_AnimSimpleInstance* p)
{
    return p->m_pAnim ? p->m_pAnim->field_28 : nullptr;
}

// @func 0x009e01d0
uint32_t sub_09e01d0(const Unk_AnimSimpleInstance* p)
{
    auto* c=sub_09e0300(p);
    return c ? c->field_22 : 0;
}
static inline void setPhase(Unk_AnimSimpleInstance* p,float phase)
{
    float count=float(sub_09e01d0(p));
    p->m_phase=count==1 ? 0 : phase;
    p->m_frame=(count-1)*p->m_phase;
}

// @func 0x009e0160
void sub_09e0160(Unk_AnimSimpleInstance* p,float phase) { setPhase(p,phase); }

// @func 0x009e01f0
void sub_09e01f0(Unk_AnimSimpleInstance* p,float phase,bool keepPrev)
{
    if (!keepPrev) p->m_80=p->m_phase;
    setPhase(p,phase);
}

// @func 0x009e0260
void sub_09e0260(Unk_AnimSimpleInstance* p,float frame,bool keepPrev)
{
    float last=float(sub_09e01d0(p))-1;
    if (!keepPrev) p->m_80=p->m_phase;
    setPhase(p,last==0 ? 0 : frame/last);
}

// @func 0x009e0310
bool sub_09e0310(const Unk_AnimSimpleInstance* p) { return sub_09e0300(p)!=nullptr; }

// @func 0x009e0330
float sub_09e0330(const Unk_AnimSimpleInstance* p) { return p->m_pAnim->field_28->field_1c; }

// @func 0x009e0340
float sub_09e0340(const Unk_AnimSimpleInstance* p)
{
    auto* c=sub_09e0300(p);
    return c ? c->field_28*c->field_2c : 0;
}

// @func 0x009e0370
float sub_09e0370(const Unk_AnimSimpleInstance* p) { return p->m_blend; }

// @func 0x009e0380
void sub_09e0380(Unk_AnimSimpleInstance* p,bool b) { p->m_f1=b; }

// @func 0x009e03a0
bool sub_09e03a0(const Unk_AnimSimpleInstance* p) { return p->m_f1; }

// @func 0x009e03b0
bool sub_09e03b0(const Unk_AnimSimpleInstance* p) { return p->m_f0; }

// @func 0x009e03c0
void sub_09e03c0(Unk_AnimSimpleInstance* p,bool b) { p->m_f0=b; }

// @func 0x009e03e0
void sub_09e03e0(Unk_AnimSimpleInstance* p,float dt)
{
    if (p->m_f8) { p->m_f8=0; return; }
    if (auto* clip=sub_09e0300(p)) {
        const float span=clip->field_28;
        p->m_80=p->m_phase;
        if (!p->m_f2) {
            p->m_phase+=dt*p->m_88*clip->field_24*clip->field_1c;
            p->m_frame=span*p->m_phase;
        }
        bool crossed=false;
        if (p->m_phase-1>0) {
            crossed=true;
            float over=p->m_phase-1;
            setPhase(p,p->m_f1 ? over-floorf(over) : 1);
        }
        if (p->m_phase<0) {
            crossed=true;
            setPhase(p,p->m_f1 ? p->m_phase+1 : 0);
        }
        p->m_f6=0;
        if (!crossed && p->m_f7) {
            bool snap=false;
            Unk_AnimChannelRequest req;
            req.m_pAnim=p->m_pAnim;
            req.m_channel=0x76655cc5;
            req.m_phase=p->m_phase;
            req.field_18=(uintptr_t)&snap;
            req.field_20=p->m_f0;
            req.field_21=0;
            Unk_AnimJointSqt sqt;
            if (sub_09f3640(req.m_pAnim->m_skelId,&req,&sqt) && snap) {
                float frame=span*p->m_phase;
                float next=__builtin_ceilf(frame);
                p->m_f6=1;
                setPhase(p,next/span);
                p->m_84=(next-frame)*clip->field_2c;
            }
        }
    }
    if (p->m_8c>0) {
        p->m_8c-=dt;
        float t=(p->m_90-p->m_8c)/p->m_90;
        p->m_blend=sub_09dbeb0(p->m_9a,!(t<=1) ? 1 : (t>=0 ? t : 0));
    } else p->m_blend=1;
}
