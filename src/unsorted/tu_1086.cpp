// TU 1086, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009d0140 sym=_ZL11sub_09d0140PcmPKcz


// @func 0x009d0200 sym=_ZL11sub_09d0200PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09d0140, sub_09d0200)
#include <stdio.h>
#include "unk/anim-layer.h"
#include "unk/ndlib-util.h"
#include "unk/startup.h"

using Simple=Unk_AnimSimpleInstance;
using Entry=Unk_9f99e0_Entry;
void sub_0c84c70(uint32_t,const char*,...);
void sub_0c85090(uint32_t,uint32_t);
float sub_09e0340(const Simple*);


// @func 0x009d0320 sym=_ZN22Unk_AnimSimpleInstanceC2Ev
Unk_AnimSimpleInstance::Unk_AnimSimpleInstance()
    : m_pAnim(nullptr),m_name(0),m_pTable(nullptr),m_frame(0),m_phase(0),m_80(0),m_84(0),
      m_88(1),m_8c(0),m_90(1),m_blend(1),m_9a(2)
{
    // Q14: the flag bits are cleared after the mode byte is stored [V 0x9d036a].
    m_f0=0;
    m_f1=0;
    m_hasApRef=0;
    m_f4=0;
    m_f5=0;
}
static inline void start(Simple* p,uint32_t key,const Unk_AnimTable* table,Entry* entry,uint8_t mode,
                         float phase,float speed,float blend)
{
    p->m_key=key;
    p->m_pTable=table;
    if (!entry) return;
    uint32_t name=entry->field_18;
    p->m_pAnim=entry;
    p->m_name=name ? name : StringToStringId(entry->field_00,true);
    p->m_f1=entry->field_24&1;
    p->m_phase=phase;
    p->m_80=phase;
    // The frame is scaled by the stored phase (reloaded after the call), as in the image.
    p->m_frame=(float(sub_09e01d0(p))-1)*p->m_phase;
    p->m_88=speed;
    // Q14: the blend is set to 1 and cleared for a positive blend, as in the image.
    p->m_blend=1;
    if (blend>0) p->m_blend=0;
    p->m_8c=blend;
    p->m_90=blend;
    p->m_9a=mode;
    p->m_f2=p->m_f6=p->m_f7=p->m_f8=0;
}

// @func 0x009d0380
void sub_09d0380(Simple* p,uint32_t key,const Unk_AnimTable* table,Entry* entry,uint8_t mode,
                        float phase,float speed,float blend)
{
    start(p,key,table,entry,mode,phase,speed,blend);
}

// @func 0x009d0490
void sub_09d0490(Simple* p,Entry* entry,uint32_t name)
{
    p->m_pAnim=entry;
    if (name)
        p->m_name=name;
    else
        p->m_name=entry ? StringToStringId(entry->field_00,true) : 0;
    // The following load is unconditional even when the name fallback accepted null.
    p->m_f1=entry->field_24&1;
}

// @func 0x009d04f0
// The mode byte (r8) follows the three floats in the parameter list: its incoming copy is made
// before the float spills [V 0x9d050c].  INFERRED order; the registers are the same either way.
void sub_09d04f0(Simple* p,uint32_t key,const Unk_AnimTable* table,uint32_t id,
                        float phase,float speed,float blend,uint8_t mode)
{
    p->m_pTable=table;
    if (auto* entry=(Entry*)sub_09d8120(table,id)) start(p,key,table,entry,mode,phase,speed,blend);
}

// @func 0x009d0620
float sub_09d0620(const Simple* p,float* frameOut,float* ceilOut)
{
    float span=float(sub_09e01d0(p))-1;
    float frame=sub_09e0140(p)*span;
    float next=__builtin_ceilf(frame);
    if (frameOut) *frameOut=frame;
    // Q14: the quotient is taken before the ceiling is stored, as in the image.
    float r=next/span;
    if (ceilOut) *ceilOut=next;
    return r;
}

// @func 0x009d0690
float sub_09d0690(const Simple* p)
{
    return sub_09e0300(p) ? sub_09dc0a0(sub_09e0300(p),sub_09e0140(p)) : 0;
}

// @func 0x009d06d0
float sub_09d06d0(const Simple* p)
{
    return sub_09e0300(p) ? sub_09dc0a0(sub_09e0300(p),sub_09e0150(p)) : 0;
}

// @func 0x009d0710
void sub_09d0710(Simple* p,float speed) {p->m_88=speed;}

// @func 0x009d0720
void sub_09d0720(Simple* p,int64_t delta,uintptr_t lo,uintptr_t hi)
{
    auto addr=(uintptr_t)p->m_pTable;
    if (addr && addr>=lo && addr<hi) p->m_pTable=(const Unk_AnimTable*)(addr+delta);
}

// @func 0x009d0740
void sub_09d0740(Simple* p) {p->m_pAnim=(Entry*)sub_09d8120(p->m_pTable,p->m_name);}

// @func 0x009d0760
void sub_09d0760(Simple* p,bool flag) {p->m_hasApRef=flag;}

// @func 0x009d0780
bool sub_09d0780(const Simple* p) {return p->m_hasApRef;}

// @func 0x009d0790
void sub_09d0790(Simple* p,const BoundFrame& frame) {p->m_apRef=frame;}

// @func 0x009d07a0
const BoundFrame& sub_09d07a0(const Simple* p) {return p->m_apRef;}

// @func 0x009d07b0
uint32_t sub_09d07b0(const Simple* p,const uint32_t* ids,uint32_t count,Unk_AnimEvalResult* out,
                            float phase,bool a,bool b,void* arg)
{
    uint32_t mask=0;
    for (uint32_t i=0;i<count;++i) {
        auto* sqt=(Unk_AnimJointSqt*)(out+i);
        sqt->m_scale=_mm_set1_ps(1);
        sqt->m_rot=_mm_set_ps(1,0,0,0);
        sqt->m_trans=_mm_setzero_ps();
        Unk_AnimChannelRequest req;
        // Q14: the request is filled in the image's store order.
        uint32_t id=ids[i];
        req.m_pAnim=p->m_pAnim;
        req.m_channel=id;
        req.m_phase=phase;
        req.field_20=a;
        req.field_21=b;
        req.field_18=(uintptr_t)arg;
        mask|=sub_09f3640(Unk_AnimTableSkelId(p->m_pTable),&req,sqt) ? 1u<<(i&31) : 0;
    }
    return mask;
}

// @func 0x009d08a0
void sub_09d08a0(const Simple* p,uint32_t channel)
{
    bool forced=g_1524d10[0x108] && g_1524d10[0x10a];
    auto* clip=sub_09e0300(p);
    sub_09d13b0(sub_09d81d0(p->m_pTable,p->m_name).m_a);
    Entry* e=p->m_pAnim;
    if (!e) {
        sub_0c85090(channel,0xff00ffff);
        sub_0c84c70(channel,"  NULL, frame 0.0/0.0, phase 0.00/0.00 (0.0 sec, 0.00 FPS) (0.00 blend)");
        return;
    }
    bool same=Unk_AnimTableSkelId(p->m_pTable)==e->m_skelId;
    if (e->field_24&4) e=sub_09ba150(e,e->field_18,p->m_phase);
    sub_0c85090(channel,same ? 0xffffff00 : 0xffff00ff);
    char skel[128];
    sprintf(skel,"[%s]",sub_09d1400(p->m_pAnim->m_skelId));
    float frame=sub_09e0300(p) ? sub_09dc0a0(sub_09e0300(p),sub_09e0140(p)) : 0;
    float last=clip ? (float(sub_09e01d0(p))-1)*(clip->field_2c*30) : 0;
    sub_0c84c70(channel,"  Animation: \"%s\"%s%s, frame %3.2f/%3.2f, phase %1.3f/1.00 (%.2f sec, %.2f FPS) (%.2f blend)",
        e ? e->field_00 : "missing-chunk",same ? "" : skel,p->m_pAnim->field_24&2 ? "(add)" : "",
        frame,last,sub_09e0140(p),sub_09e0340(p),clip ? clip->field_1c : 0,sub_09e0370(p));
    if (sub_09e03a0(p)) sub_0c84c70(channel,forced ? "looping(forced) " : "looping ");
    if (sub_09e03b0(p)) sub_0c84c70(channel,"mirrored ");
    sub_0c84c70(channel,"\n");
}
