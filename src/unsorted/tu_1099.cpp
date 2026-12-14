// TU 1099, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009e2420 sym=_ZL11sub_09e2420PcmPKcz


// @func 0x009e24e0 sym=_ZL11sub_09e24e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09e2420, sub_09e24e0)
#include <string.h>
#include "unk/anim-layer.h"
#include "unk/script.h"

float sub_0c6f700();
class Clock;
Clock* sub_0a74fc0();
using Instance=Unk_AnimStateInstance;
using Desc=Unk_AnimStateDesc;
template<class T> static inline T& at1099(const void* p,int offset)
{
    return *(T*)((uint8_t*)p+offset);
}
static inline float saturate1099(float v) { return !(v<=1) ? 1 : (v>=0 ? v : 0); }
static inline void clearLoc(Locator& loc)
{
    loc.m_pos=_mm_setzero_ps();
    loc.m_rot=_mm_set_ps(1,0,0,0);
}

// @func 0x009e2ad0
void Unk_AnimStateInstance::sub_09e2ad0(const Unk_AnimTreeKeyRecord* rec,Unk_AnimOverlay* overlay)
{
    auto* snapshot=GetSnapshot();
    auto* table=(const Unk_AnimTable*)m_130;
    auto* desc=m_168;
    snapshot->SnapshotAnimState(rec,(const Unk_AnimTreeTable*)m_138,overlay,overlay,table,desc);
    snapshot->sub_09cfc50();
    snapshot->sub_09cfd00(desc,table);
}

// @func 0x009e2b40
uint32_t Unk_AnimStateInstance::sub_09e2b40() const { return GetSnapshot()->m_08; }

// @func 0x009e2b50
void Unk_AnimStateInstance::sub_09e2b50()
{
    for (uint32_t i=0;i<m_88;++i) {
        clearLoc(m_70[i]);
        clearLoc(m_78[i]);
        clearLoc(m_80[i]);
    }
}
static inline float advance1099(Instance* p,int off,float dt)
{
    float& left=at1099<float>(p,off);
    if (!(left>0)) return 1;
    left-=dt;
    float duration=at1099<float>(p,off+4);
    return sub_09dbeb0(p->pad_170[0],saturate1099((duration-left)/duration));
}

// @func 0x009e2bc0
void sub_09e2bc0(Instance* p,float dt) { p->m_148=advance1099(p,0x140,dt); }

// @func 0x009e2c40
void sub_09e2c40(Instance* p,float dt) { p->m_154=advance1099(p,0x14c,dt); }

// @func 0x009e2cc0
void Unk_AnimStateInstance::sub_09e2cc0(const BoundFrame& frame) { m_frame=frame; }

// @func 0x009e2cd0
void Unk_AnimStateInstance::sub_09e2cd0() { GetSnapshot()->sub_09cfc50(); }

// @func 0x009e2ce0
Desc* Unk_AnimStateInstance::sub_09e2ce0() const { return m_168; }

// @func 0x009e2cf0
Unk_AnimStateSnapshot* sub_09e2cf0(const Instance* p)
{
    return const_cast<Unk_AnimStateSnapshot*>(p->GetSnapshot());
}

// @func 0x009e2d00
void* sub_09e2d00(const Instance* p) { return p->m_168->m_00; }

// @func 0x009e2d10
const void* sub_09e2d10(const Instance* p) { return p->m_168->m_08; }

// @func 0x009e2d20
void* sub_09e2d20(Instance* p) { return p->m_168->m_08; }

// @func 0x009e2d30
const void* sub_09e2d30(const Instance* p) { return p->m_168->m_10; }

// @func 0x009e2d40
const BoundFrame& Unk_AnimStateInstance::sub_09e2d40() const { return m_frame; }

// @func 0x009e2d50
uint32_t sub_09e2d50(const Instance* p) { return p->m_180 ? p->m_180 : 0xeb87513f; }
static inline void release1099(Instance* p)
{
    auto* s=p->GetSnapshot();
    if (auto* root=s->GetNodeByIndex(s->m_rootIndex)) root->vf_80(s->m_pHeap);
}

// @func 0x009e2d70
void Unk_AnimStateInstance::sub_09e2d70()
{
    release1099(this);
    if (m_180) {
        for (uint32_t i=0;i<m_88;++i)
            if (m_68[i]==m_180) m_68[i]=0xeb87513f;
        m_180=0;
    }
}

// @func 0x009e2e00
void sub_09e2e00(Instance* p) {release1099(p);}

// @func 0x009e2e50
float Unk_AnimStateInstance::sub_09e2e50() const {return m_158;}

// @func 0x009e2e60
void sub_09e2e60(Instance* p,float phase) { p->m_158=phase; }

// @func 0x009e2e70
float sub_09e2e70(const Instance* p) { return at1099<float>(p,0x15c); }

// @func 0x009e2e80
void Unk_AnimStateInstance::sub_09e2e80(const Unk_Vec4& pos) { m_frame.sub_0a7c000(pos); }

// @func 0x009e2e90
void Unk_AnimStateInstance::sub_09e2e90(void* p)
{
    if (!(m_174&32)) memcpy((void*)m_168->m_10,p,m_168->m_20);
}

// @func 0x009e3d60
uint8_t Unk_AnimStateInstance::sub_09e3d60(bool b,float dt)
{
    m_148=advance1099(this,0x140,dt);
    m_154=advance1099(this,0x14c,dt);
    m_frozen=b || ((m_174&2) && (at1099<float>(this,0x140)>0 || at1099<float>(this,0x14c)>0));
    return b || (m_174&4);
}

// @func 0x009e3ec0
void sub_09e3ec0(Instance* p) { p->m_frozen=true; }

static inline Unk_AnimInstanceTransitionContext makeContext(const Instance* p,void* arg)
{
    Unk_AnimInstanceTransitionContext ctx={};
    auto* layer=(const Unk_AnimStateLayer*)p->m_60;
    ctx.m_base.m_00=arg;
    ctx.m_base.m_pTable=(const Unk_AnimTable*)p->m_130;
    ctx.m_base.m_pOverlay=p->m_178;
    at1099<float>(&ctx,0x18)=p->m_158;
    at1099<float>(&ctx,0x1c)=p->m_158*at1099<int32_t>(p,0x114);
    at1099<float>(&ctx,0x20)=at1099<float>(p,0x118);
    at1099<float>(&ctx,0x24)=p->m_148;
    at1099<uint32_t>(&ctx,0x28)=p->sub_09b6a20();
    auto* entry=p->sub_09b6a30();
    at1099<bool>(&ctx,0x2c)=entry && (entry->field_24&1);
    auto* top=layer ? sub_09fbd30(layer) : nullptr;
    at1099<bool>(&ctx,0x2d)=!layer || (top && top->m_164==p->m_164);
    bool available=true;
    if (layer) {
        uint64_t bits=at1099<uint64_t>(layer,0x4d0);
        uint64_t freeBit=~bits&(bits+1);
        available=freeBit && uint32_t(__builtin_ctzll(freeBit))<at1099<uint32_t>(layer,0x4d8);
    }
    at1099<bool>(&ctx,0x2e)=available;
    return ctx;
}

// @func 0x009e3b00
Unk_AnimInstanceTransitionContext sub_09e3b00(const Instance* p,void* arg)
{
    return makeContext(p,arg);
}

// @func 0x009e39c0
const void* sub_09e39c0(const Instance* p,uint32_t name,void* arg)
{
    auto ctx=makeContext(p,arg);
    return sub_09f6060((const Unk_DcAnimState*)p->m_snapshot,name,&ctx.m_base);
}

// @func 0x009e3c20
const uint32_t* sub_09e3c20(const Instance* p,uint32_t id,void* arg)
{
    auto ctx=makeContext(p,arg);
    return (const uint32_t*)sub_09f6120((const Unk_DcAnimState*)p->m_snapshot,id,&ctx.m_base);
}

struct Unk_PhaseArgs {
    uint32_t keys[3];
    Unk_AnimStateSnapshot* snapshot;
};
static inline Unk_PhaseArgs phaseArgs(Instance* p)
{
    Unk_PhaseArgs args;
    memcpy(args.keys,(uint8_t*)p+0x108,12);
    args.snapshot=p->GetSnapshot();
    return args;
}

// @func 0x009e2600
void sub_09e2600(Instance* p,const Unk_AnimTreeKeyRecord* rec,const Desc* src,
                         Unk_AnimOverlay* overlay,const BoundFrame* args)
{
    auto* d=p->m_168;
    d->m_00=src->m_00;
    memcpy(d->m_08,src->m_08,d->m_1c);
    if (p->m_174_5) memcpy((void*)d->m_10,src->m_10,d->m_20);
    p->sub_09e2ad0(rec,overlay);
    auto* snap=p->GetSnapshot();
    snap->sub_09d0110(at1099<Unk_Mat44>(args,0x60));
    float phase=at1099<uint8_t>(p,0xf9)&32 ? sub_0c6f700() : at1099<float>(args,0xa0);
    if (auto* lambda=at1099<const Unk_ScriptLambda*>(p,0xd0)) {
        Desc copy=*d;
        auto params=phaseArgs(p);
        auto* prev=at1099<const Instance*>(args,0xb0);
        Unk_ScriptValue argv[5]={};
        argv[0].m_ptr=snap;
        argv[1].m_ptr=&params;
        argv[2].m_ptr=&copy;
        argv[3].m_float=at1099<float>(args,0xa0);
        argv[4].m_u32=prev ? prev->sub_09e2b40() : 0;
        phase=Unk_ScriptEvalChecked(lambda,0xd9f9e7be,5,argv).m_float;
    }
    at1099<float>(p,0x15c)=p->m_158=saturate1099(phase);
    p->m_160=0;
    p->pad_170[0]=at1099<uint8_t>(args,0xc8);
    uint8_t flags=at1099<uint8_t>(args,0xc9);
    p->m_174=(p->m_174&~0x57u)|8|((flags>>3)&1)|((flags>>2)&2)|(flags&0x44);
    BoundFrame initial;
    p->m_frame=initial;
    p->sub_09e2b50();
    at1099<float>(p,0x140)=at1099<float>(p,0x144)=at1099<float>(args,0xa4);
    at1099<float>(p,0x14c)=at1099<float>(p,0x150)=at1099<float>(args,0xa8);
    p->m_148=advance1099(p,0x140,0);
    p->m_154=advance1099(p,0x14c,0);
    snap->RefreshPhasesAndBlends(true,d,p->m_158);
    p->m_180=at1099<uint32_t>(args,0xac);
    p->m_frame=*args;
    if (p->m_180)
        for (uint32_t i=0;i<p->m_88;++i)
            if (p->m_68[i]==0xeb87513f) p->m_68[i]=p->m_180;
    p->m_184=at1099<uint32_t>(sub_0a74fc0(),0x10);
}

// @func 0x009e3900
void sub_09e3900(Instance* p,const Desc* src,bool first,const BoundFrame* args)
{
    if (p->m_174_5) memcpy((void*)p->m_168->m_10,src->m_10,p->m_168->m_20);
    at1099<float>(p,0x15c)=p->m_158;
    p->m_158=saturate1099(at1099<float>(args,0xa0));
    p->m_160=0;
    p->m_174=(p->m_174&~15u)|8;
    p->GetSnapshot()->RefreshPhasesAndBlends(first,p->m_168,p->m_158);
    p->m_frame=*args;
}

// @func 0x009e2eb0
float sub_09e2eb0(Instance* p,float* extra,float phase,float dt)
{
    float rate=at1099<float>(p,0x118);
    float overflow=0;
    if (!p->m_frozen) {
        float next;
        if (auto* lambda=at1099<const Unk_ScriptLambda*>(p,0xd8)) {
            Desc copy=*p->m_168;
            auto params=phaseArgs(p);
            Unk_ScriptValue argv[6]={};
            argv[0].m_ptr=p->GetSnapshot();
            argv[1].m_ptr=&copy;
            argv[2].m_float=phase;
            argv[3].m_float=rate;
            argv[4].m_float=dt;
            argv[5].m_ptr=&params;
            next=Unk_ScriptEvalChecked(lambda,0xf2a4b387,6,argv).m_float;
            rate=dt!=0 ? (next-phase)/dt : 0;
        } else next=phase+rate*dt;
        phase=next>1 ? 1 : next;
        if (phase<0) {overflow=-phase; phase=0;}
        else if (next>1) overflow=next-1;
    }
    *extra=rate!=0 ? overflow/rate : 0;
    return phase;
}
static inline __m128 unit1099(__m128 v) {return v*UnkV_RsqrtNR(UnkV_Dot4(v,v));}
static inline Locator asLocator(const Unk_AnimEvalResult& result)
{
    Locator loc;
    loc.m_pos=at1099<Unk_Vec4>(&result,0x20);
    loc.m_rot=at1099<Unk_Vec4>(&result,0x10);
    return loc;
}

// @func 0x009e30a0
void Unk_AnimStateInstance::sub_09e30a0(bool first,Unk_AnimStateUpdateArg* arg,float dt)
{
    if (m_174_6) { m_174_6=0; return; }
    auto* snap=GetSnapshot();
    auto* key=(const Unk_AnimEvalKey*)m_168;
    alignas(16) Unk_AnimEvalResult before[3],after[3],delta[3];
    uint32_t mask=~0u;
    if (m_88) {
        snap->RefreshPhasesAndBlends(first,m_168,m_158);
        mask=snap->Evaluate(key,m_68,m_88,before,m_12c&1,false,nullptr,false,m_158);
    }
    float prev=m_158;
    at1099<float>(this,0x15c)=prev;
    m_158=sub_09e2eb0(this,&m_160,prev,dt);
    snap->RefreshPhasesAndBlends(first,m_168,m_158);
    snap->StepNodes(m_168,dt);
    if (m_88) {
        bool roundFrame=m_174_7;
        mask&=snap->Evaluate(key,m_68,m_88,after,m_12c&1,false,&roundFrame,false,m_158);
        m_174_7=roundFrame;
        if (roundFrame) {
            auto* clip=sub_09d7100(at1099<uint32_t>(this,0x10c),at1099<uint32_t>(this,0x110),
                                  at1099<uint32_t>(this,0x108),true)->field_28;
            float frame=clip->field_28*m_158;
            float next=__builtin_ceilf(frame);
            m_158=next/clip->field_28;
            m_160=(next-frame)*clip->field_2c;
        }
        bool useDelta=at1099<uint8_t>(this,0xfd)&1;
        if (useDelta) mask&=snap->EvaluateDelta(key,m_68,m_88,delta,m_12c&1,false,false,prev,m_158);
        for (uint32_t i=0;i<m_88;++i) {
            Locator& accumulated=m_70[i];
            if (!(mask&(1u<<i))) {clearLoc(accumulated); continue;}
            auto& a=m_78[i];
            auto& b=m_80[i];
            a=asLocator(before[i]);
            b=asLocator(after[i]);
            Locator step;
            auto q=accumulated.m_rot.m;
            if (useDelta) step=asLocator(delta[i]);
            else {
                auto inv=unit1099(UnkQ_Conj(a.m_rot.m));
                step.m_pos=UnkQ_Rotate(inv,b.m_pos.m-a.m_pos.m);
                step.m_rot=unit1099(UnkQ_Mul(b.m_rot.m,inv));
                q=unit1099(q);
            }
            accumulated.m_pos=accumulated.m_pos.m+UnkQ_Rotate(q,step.m_pos.m);
            accumulated.m_rot=UnkQ_Mul(q,step.m_rot.m);
        }
    }
    if ((m_174&16) && m_148<1)
        snap->RefreshPhasesAndBlends(first,m_168,saturate1099(m_158+at1099<float>(this,0x140)*at1099<float>(this,0x118)));
    if (arg) snap->sub_09d0050(key,m_12c&1,first,prev>m_158,(Unk_AnimPhaseOut*)arg,prev,m_158);
}
