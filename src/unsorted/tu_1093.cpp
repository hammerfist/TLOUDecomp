// TU 1093, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009d9340 sym=_ZL11sub_09d9340PcmPKcz


// @func 0x009d9400 sym=_ZL11sub_09d9400PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09d9340, sub_09d9400)
#include <math.h>
#include <string.h>
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/startup.h"
#include "unk/anim-layer.h"
#include "unk/script.h"

inline void* operator new(size_t,void* p) noexcept {return p;}
float sub_0c6f700();
float sub_09d4630(const void*);
struct Unk_Tu1126Array;
void sub_0a0cc60(Unk_Tu1126Array*,uint32_t);
const void* sub_0a0c330(const void*,uint32_t);
void* sub_0a0ccd0(void*,uint32_t);
void sub_0a0cac0(void*,bool,bool,bool,bool,void*,float,float,float);
using Snap=Unk_AnimStateSnapshot;
using Node=Unk_AnimSnapshotNode;
using Entry=Unk_9f99e0_Entry;
using Build=Unk_AnimSnapshotBuildCtx;
using Output=Unk_AnimSnapshotBuildOut;
using Desc=Unk_AnimNodeDesc;
using Phase=Unk_AnimPhaseCtx;
using Eval=Unk_AnimEvalCtx;
using Result=Unk_AnimEvalResult;
using Sqt=Unk_AnimJointSqt;
using Iter=Unk_AnimOverlayIter;

Unk_TypeRecord g_1725500;
uint8_t g_1725590[8];

// [N] registration at 0x9daa70. Vtable 0x14eaf18.
class AnimSnapshotNodeAnimation : public Node {
public:
    using Node::Node;
    ~AnimSnapshotNodeAnimation() override;
    const char* vf_30() override;
    void vf_50(Snap*,const Desc*,Build*,Output*) override;
    bool vf_58(Snap*) override;
    bool vf_60(Snap*,bool,void*,float) override;
    uint8_t vf_68(Snap*) override;
    void vf_70(Snap*,void*,float) override;
    void GenerateAnimCommands(Snap*,Unk_AnimCmdList*,uint32_t,Unk_AnimSnapshotCmdContext*) override;
    Unk_AnimValidBits GetValidBits(Snap*,uint32_t) override;
    bool vf_98(Snap*) override;
    bool HasLoopingAnim(Snap*) override;
    void vf_b0(Snap*,Phase*,float) override;
    bool vf_b8(Snap*,Result*,Eval*,bool,void*) override;
    bool vf_c0(Snap*,Result*,Eval*,bool) override;
    void* vf_c8(void*,Snap*) override;
    void DebugPrint(Snap*,Unk_AnimSnapshotPrintCtx*) override;
    void vf_e0() override;
    void vf_100(Snap*,void*,float) override;
    uint32_t original;
    Snap::Unk_AnimTableKey key;
    Entry* entry;
    const Unk_ScriptLambda* phaseFn;
    float phase,previous;
    bool autoStep,flip;
    uint8_t pad_52[14];
};
using Anim=AnimSnapshotNodeAnimation;
static_assert(sizeof(Anim)==0x60,"factory size");


// @func 0x009d9520
void* sub_09d9520(void* arg,void* mem)
{
    if (!mem) mem=operator new(0x60);
    return new(mem) Anim(StringToStringId("AnimSnapshotNodeAnimation",true),0xef949d7d,*(uint32_t*)arg);
}

// @func 0x009d96b0
Anim* sub_09d96b0(Node* n)
{
    return n && Unk_TypeRecordIsA(n->m_pType,&g_1725500) ? (Anim*)n : nullptr;
}

// @func 0x009d96f0
void* sub_09d96f0(void* p)
{
    return p && Unk_TypeRecordIsA(((Node*)p)->m_pType,&g_1725500) ? p : nullptr;
}

// @func 0x009daa30 sym=_ZN25AnimSnapshotNodeAnimationD2Ev


// @func 0x009daa40 sym=_ZN25AnimSnapshotNodeAnimationD0Ev
AnimSnapshotNodeAnimation::~AnimSnapshotNodeAnimation() {}

// @func 0x009daa50
const char* AnimSnapshotNodeAnimation::vf_30() {return "";}
static inline float saturate1093(float v) {return !(v<=1) ? 1 : (v>=0 ? v : 0);}
static inline uint32_t evaluate1093(const Desc* d,const Build* b,const Unk_ScriptLambda* fn,uint32_t id)
{
    Unk_AnimStateDesc copy=*b->m_pDesc;
    Unk_ScriptValue args[2];
    args[0].m_ptr=(void*)d;
    args[1].m_ptr=&copy;
    return Unk_ScriptEvalChecked(fn,id,2,args).m_u32;
}

// @func 0x009d9730
void AnimSnapshotNodeAnimation::vf_50(Snap*,const Desc* d,Build* b,Output*)
{
    autoStep=false;
    uint32_t name=d->m_10 ? evaluate1093(d,b,(const Unk_ScriptLambda*)d->m_10,0xdf832922) : d->m_04;
    bool mirror=d->m_18 && evaluate1093(d,b,d->m_18,0x4cff0a20);
    original=name;
    key={name,0,0};
    entry=nullptr;
    phaseFn=(const Unk_ScriptLambda*)d->m_08;
    phase=previous=(d->m_20&2) ? sub_0c6f700() : 0;
    autoStep=d->m_20&1;
    flip=mirror;
    if (!b->m_pOverlay) key=sub_09d81d0(b->m_pTable,name);
}

// @func 0x009d9950
bool AnimSnapshotNodeAnimation::vf_58(Snap*)
{
    entry=sub_09d7100(key.m_a,key.m_b,key.m_name,true);
    return entry!=nullptr;
}

// @func 0x009d99f0
bool AnimSnapshotNodeAnimation::vf_60(Snap*,bool,void* arg,float f)
{
    if (!autoStep) {
        if (phaseFn && entry) {
            Unk_AnimStateDesc copy=*(Unk_AnimStateDesc*)arg;
            Unk_ScriptValue args[4]={};
            args[0].m_ptr=&copy;
            args[1].m_float=f;
            args[2].m_float=phase;
            args[3].m_float=float(entry->field_28->field_22)-1;
            f=Unk_ScriptEvalChecked(phaseFn,0xb0b17cc4,4,args).m_float;
        }
        previous=phase;
        phase=saturate1093(f);
    }
    return true;
}

// @func 0x009daa60
uint8_t AnimSnapshotNodeAnimation::vf_68(Snap*) {return 1;}

// @func 0x009d9980
void AnimSnapshotNodeAnimation::vf_70(Snap*,void*,float f)
{
    if (!autoStep || !entry || !entry->field_28) return;
    auto* clip=entry->field_28;
    previous=phase;
    phase+=saturate1093(f*clip->field_1c*clip->field_24);
    phase-=floorf(phase);
}

// @func 0x009d9b40
void AnimSnapshotNodeAnimation::GenerateAnimCommands(Snap*,Unk_AnimCmdList* list,uint32_t id,Unk_AnimSnapshotCmdContext* ctx)
{
    auto* anim=entry;
    float t=phase;
    if (anim && (anim->field_24&4)) {
        sub_09b9cc0(anim,key.m_name,phase);
        t=sub_09ba330(anim,key.m_name,phase);
        anim=sub_09ba000(anim,key.m_name,phase);
    }
    auto* words=list->m_pWords;
    auto i=list->m_numWords;
    if (anim) {
        float frame=t*(float(anim->field_28->field_22)-1);
        if (((uint8_t*)ctx)[0x48]) frame=__builtin_ceilf(frame);
        AnimCmdHeader(words,i,8,5);
        memcpy(words+i+1,&anim,8);
        words[i+3]=id;
        memcpy(words+i+4,&frame,4);
        list->m_numWords=i+=5;
        if (list->m_maxInstance<id) list->m_maxInstance=id;
        if (!flip) return;
    }
    AnimCmdHeader(words,i,anim ? 10 : 13,2);
    words[i+1]=id;
    list->m_numWords=i+2;
    if (list->m_maxInstance<id) list->m_maxInstance=id;
}

// @func 0x009d9c90
Unk_AnimValidBits AnimSnapshotNodeAnimation::GetValidBits(Snap*,uint32_t i)
{
    auto* anim=entry;
    if (anim && (anim->field_24&4)) anim=sub_09ba290(anim,key.m_name);
    Unk_AnimValidBits bits;
    if (!anim) bits.m_bits[0]=bits.m_bits[1]=0;
    else if (i>=sub_09bb1b0(anim->field_28)) bits.m_bits[0]=bits.m_bits[1]=~0ull;
    else memcpy(&bits,sub_09bb1c0(anim->field_28,i),16);
    return bits;
}

// @func 0x009d9d10
bool AnimSnapshotNodeAnimation::vf_98(Snap*) {return entry && (entry->field_28->pad_20[0]&2);}

// @func 0x009d9d30
bool AnimSnapshotNodeAnimation::HasLoopingAnim(Snap*)
{
    auto* e=sub_09d7100(key.m_a,key.m_b,key.m_name,true);
    if (e && (e->field_24&1)) return true;
    return false;
}

// @func 0x009d9d60
void sub_09d9d60(Entry* anim,Phase* ctx,float weight)
{
    if (!anim) return;
    auto* effects=*(void**)((uint8_t*)anim+0x48);
    if (!effects) return;
    auto* clip=anim->field_28;
    uint32_t before=*(uint32_t*)((uint8_t*)ctx->m_pOut+12);
    float span=(float(clip->field_22)-1)*(30*clip->field_2c);
    sub_0a0cac0(effects,!ctx->m_1a,anim->field_24&1,ctx->m_18,ctx->m_19,ctx->m_pOut,
                span*ctx->m_10,span*ctx->m_14,span);
    uint32_t count=*(uint32_t*)((uint8_t*)ctx->m_pOut+12);
    if (count>before) {
        for (int32_t i=(int32_t)count-1;i>=(int32_t)before;--i) {
            void* item=sub_0a0ccd0(ctx->m_pOut,i);
            auto* tag=sub_0a0c330(*(void**)((uint8_t*)item+8),0x1b033815);
            if (tag && sub_09d4630(tag)>weight) sub_0a0cc60((Unk_Tu1126Array*)ctx->m_pOut,i);
        }
    }
}

// @func 0x009d9e80
void AnimSnapshotNodeAnimation::vf_b0(Snap*,Phase* ctx,float weight)
{
    auto copy=*ctx;
    if (autoStep) {
        copy.m_10=previous;
        copy.m_14=phase;
        copy.m_1a=previous>phase;
    }
    sub_09d9d60(entry,&copy,weight);
}
static inline bool sample1093(Anim* p,Eval* ctx,float t,bool b,void* arg,Sqt* sqt)
{
    Unk_AnimChannelRequest req;
    req.m_pAnim=p->entry;
    req.m_channel=ctx->m_id;
    req.m_phase=t;
    req.field_18=(uintptr_t)arg;
    req.field_20=ctx->m_1c;
    req.field_21=b;
    return sub_09f3640(p->key.m_a,&req,sqt);
}
static inline void identity1093(Sqt* result)
{
    result->m_scale=_mm_set1_ps(1);
    result->m_rot=_mm_set_ps(1,0,0,0);
    result->m_trans=_mm_setzero_ps();
}

// @func 0x009d9ed0
bool AnimSnapshotNodeAnimation::vf_b8(Snap*,Result* out,Eval* ctx,bool b,void* arg)
{
    if (entry && sample1093(this,ctx,phase,b,arg,(Sqt*)out)) return true;
    identity1093((Sqt*)out);
    return false;
}

// @func 0x009d9f50
bool AnimSnapshotNodeAnimation::vf_c0(Snap*,Result* out,Eval* ctx,bool b)
{
    auto* result=(Sqt*)out;
    if (entry) {
        Sqt a,z;
        sample1093(this,ctx,ctx->m_18,b,nullptr,&a);
        if (sample1093(this,ctx,ctx->m_14,b,nullptr,&z)) {
            auto q=UnkQ_Conj(a.m_rot.m);
            result->m_scale=_mm_set1_ps(1);
            result->m_rot=UnkQ_Mul(z.m_rot.m,q);
            result->m_trans=UnkQ_Rotate(q,z.m_trans.m-a.m_trans.m);
            return true;
        }
    }
    identity1093(result);
    return false;
}

// @func 0x009da190
void* AnimSnapshotNodeAnimation::vf_c8(void* combiner,Snap* snap)
{
    using Fn=void*(*)(void*,Entry*,Snap*,float);
    return ((Fn)(*(void***)combiner)[2])(combiner,entry,snap,phase);
}

// @func 0x009da170
void AnimSnapshotNodeAnimation::DebugPrint(Snap*,Unk_AnimSnapshotPrintCtx*) {}

// @func 0x009da180
void AnimSnapshotNodeAnimation::vf_e0() {}

// @func 0x009da140
void AnimSnapshotNodeAnimation::vf_100(Snap*,void* data,float weight)
{
    auto* ids=(uint32_t*)data;
    if (weight>0.001f && ids[128]<128) {
        ids[ids[128]]=key.m_name;
        ids[128]++;
    }
}

static inline Iter fromName(uint32_t id)
{
    Iter it={id,-1,-1,nullptr,0,0};
    return it;
}
static inline void exhausted1093(bool tree)
{
    const char* text=tree ? "Ran out of snapshot memory adding overlay tree to '%s'\n"
                          : "Ran out of snapshot memory adding overlay blend '%s' to '%s'\n";
    sub_0bedc00(text,"","");
    sub_0c84610(6);
    sub_0c84a70(text,"","");
}

// @func 0x009da1b0
uint32_t sub_09da1b0(Snap* s,uint32_t index,Build* ctx,Output* out,Iter prev)
{
    auto* node=(Anim*)((const Snap*)s)->GetNodeByIndex(index);
    if (!node->original) node->original=node->key.m_name;
    uint32_t original=node->original;
    auto* overlay=ctx->m_pOverlay;
    auto it=overlay ? sub_09ef290(overlay,prev) : fromName(0);
    uint32_t result=index;
    bool stop=false;
    for (unsigned depth=0;depth<100;++depth) {
        auto* e=it.m_pEntry;
        if (stop || !e) break;
        if (e->m_type==0 || e->m_type==2 || e->m_type==3) {
            auto* selected=e;
            if (e->m_type) {
                uint32_t id=it.m_name;
                const Unk_AnimOverlayEntry* choices[16];
                unsigned count=0;
                do {
                    choices[count++]=it.m_pEntry;
                    it=sub_09ef290(overlay,it);
                } while (it.m_pEntry && count<16 && it.m_pEntry->m_type==e->m_type);
                if (ctx->m_08) ctx->m_08->sub_09ee910(id,count,e->m_type==3);
                selected=choices[overlay->sub_09ee8c0(id)%count];
            }
            node->key.m_name=selected->m_animName;
            node->autoStep=e->m_flags&32;
            node->phase=(e->m_flags&64) ? sub_0c6f700() : 0;
            out->m_flags|=sub_09cefc0(selected->m_flags);
            it.m_name=selected->m_animName;
            if (!(((uint8_t*)overlay)[0x1a]&1) && !it.m_19) it=fromName(it.m_name);
            it=sub_09ef290(overlay,it);
        } else if (e->m_type==1 || e->m_type==4) {
            auto* blend=sub_09c9b00((Node*)s->m_pHeap->AllocNode(0xdd66b2a9,&result));
            if (!blend) {
                exhausted1093(e->m_type==4);
                result=~0u;
                if (e->m_type==1) node=nullptr;
                stop=true;
                continue;
            }
            blend->m_blend=1;
            blend->m_childA=sub_09da1b0(s,index,ctx,out,it);
            if (e->m_type==1) {
                uint32_t child;
                auto* added=sub_09d96b0((Node*)s->m_pHeap->AllocNode(0x44c2799a,&child));
                if (added) {
                    Desc desc={};
                    desc.m_04=e->m_animName;
                    desc.m_08=(uintptr_t)node->phaseFn;
                    desc.m_18=(const Unk_ScriptLambda*)e->m_18;
                    desc.m_20=(e->m_flags>>5)&3;
                    added->vf_50(s,&desc,ctx,out);
                    blend->m_childB=sub_09da1b0(s,child,ctx,out,fromName(e->m_animName));
                } else {
                    exhausted1093(false);
                    blend->m_childB=~0u;
                }
            } else blend->m_childB=s->sub_09cf4d0(e->m_pNodeDesc,ctx,out);
            blend->m_pBlendLambda=e->m_10;
            blend->m_flags=sub_09cefa0(e->m_flags);
            out->m_flags|=sub_09cefc0(e->m_flags);
            stop=true;
        }
        if (depth==99 && !(g_1725590[1]&1)) {
            if (sub_09ef290(overlay,fromName(original)).m_group>=0)
                sub_0bedc00("Circular remap chain detected in remap starting with anim '%s' in overlay set '%s'\n","","");
            g_1725590[1]=1;
        }
    }
    if (node) {
        auto key=sub_09d81d0(ctx->m_pTable,node->key.m_name);
        node->original=original;
        node->key=key;
    }
    return result;
}

// @func 0x009d9580
uint32_t sub_09d9580(Snap* s,const Desc* d,Build* ctx,Output* out)
{
    uint32_t type=g_172a850.GetTypeId(d->m_typeId);
    uint32_t index=~0u;
    auto* node=sub_09d96b0((Node*)s->m_pHeap->AllocNode(type,&index));
    if (!node) {
        const char* msg="Ran out of snapshot memory creating new snapshot node for anim '%s'\n";
        sub_0bedc00(msg,"");
        sub_0c84610(6);
        sub_0c84a70(msg,"");
        index=~0u;
        return ~0u;
    }
    node->vf_50(s,d,ctx,out);
    if (ctx->m_pOverlay) index=sub_09da1b0(s,index,ctx,out,fromName(node->key.m_name));
    return index;
}

// @func 0x009daa70
void sub_09daa70()
{
    const char* name="AnimSnapshotNodeAnimation";
    uint32_t id=StringToStringId(name,true);
    auto parent=StringToStringId("AnimSnapshotNode",true);
    sub_0beb8e0(&g_1725500,(void*)name,id,sub_09d9520,0x60,parent);
    __cxa_atexit((void (*)(void*))sub_0bebaa0,&g_1725500,g_1520448);
    id=StringToStringId(name,true);
    // Q14: Align the local to match its stack slot.
    alignas(8) uint32_t key;
    sub_09c9810(&key,0xef949d7d);
    sub_09f4a40(g_1725590,id,key,(void*)sub_09d9580);
}
static struct Unk_Init1093 { Unk_Init1093() {sub_09daa70();} } s_init1093;
