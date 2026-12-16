// TU 1087, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009d0b90 sym=_ZL11sub_09d0b90PcmPKcz


// @func 0x009d0c50 sym=_ZL11sub_09d0c50PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09d0b90, sub_09d0c50)
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"

inline void* operator new(size_t,void* p) noexcept {return p;}
void sub_0c84f60(uint32_t,int32_t);
void sub_0c85090(uint32_t,uint32_t);
void sub_0c84c70(uint32_t,const char*,...);
Unk_TypeRecord g_171faf0;
uint8_t g_171fb80[8];
// [N] registration name and parent. Vtable 0x14ead98.
class AnimSnapshotNodeInstanceZero : public Unk_AnimSnapshotNode {
public:
    using Unk_AnimSnapshotNode::Unk_AnimSnapshotNode;
    ~AnimSnapshotNodeInstanceZero() override;
    void vf_50(Unk_AnimStateSnapshot*,const Unk_AnimNodeDesc*,Unk_AnimSnapshotBuildCtx*,Unk_AnimSnapshotBuildOut*) override;
    bool vf_58(Unk_AnimStateSnapshot*) override;
    bool vf_60(Unk_AnimStateSnapshot*,bool,void*,float) override;
    uint8_t vf_68(Unk_AnimStateSnapshot*) override;
    void vf_70(Unk_AnimStateSnapshot*,void*,float) override;
    void GenerateAnimCommands(Unk_AnimStateSnapshot* snap,Unk_AnimCmdList* list,uint32_t instance,Unk_AnimSnapshotCmdContext*) override;
    Unk_AnimValidBits GetValidBits(Unk_AnimStateSnapshot*,uint32_t) override;
    bool vf_98(Unk_AnimStateSnapshot*) override;
    bool vf_a0(Unk_AnimStateSnapshot*) override;
    bool HasLoopingAnim(Unk_AnimStateSnapshot*) override;
    void vf_b0(Unk_AnimStateSnapshot*,Unk_AnimPhaseCtx*,float) override;
    bool vf_b8(Unk_AnimStateSnapshot*,Unk_AnimEvalResult*,Unk_AnimEvalCtx*,bool,void*) override;
    void DebugPrint(Unk_AnimStateSnapshot*,Unk_AnimSnapshotPrintCtx* ctx) override;
    void vf_e0() override;
    void vf_100(Unk_AnimStateSnapshot*,void*,float) override;
    // Unidentified tail in the registered allocation.
    uint8_t pad_28[0x18];
};
static_assert(sizeof(AnimSnapshotNodeInstanceZero)==0x40,"factory allocation");


// @func 0x009d0d70
void* sub_09d0d70(void* arg,void* mem)
{
    if (!mem) mem=operator new(0x40);
    return new(mem) AnimSnapshotNodeInstanceZero(StringToStringId("AnimSnapshotNodeInstanceZero",true),0x95cba180,*(uint32_t*)arg);
}

// @func 0x009d0dd0
AnimSnapshotNodeInstanceZero* sub_09d0dd0(const Unk_AnimSnapshotNode* node)
{
    return node && Unk_TypeRecordIsA(node->m_pType,&g_171faf0) ? (AnimSnapshotNodeInstanceZero*)node : nullptr;
}

// @func 0x009d0e10
AnimSnapshotNodeInstanceZero* sub_09d0e10(const Unk_AnimSnapshotNode* node)
{
    return node && Unk_TypeRecordIsA(node->m_pType,&g_171faf0) ? (AnimSnapshotNodeInstanceZero*)node : nullptr;
}

// @func 0x009d0fe0 sym=_ZN28AnimSnapshotNodeInstanceZeroD2Ev


// @func 0x009d0ff0 sym=_ZN28AnimSnapshotNodeInstanceZeroD0Ev
AnimSnapshotNodeInstanceZero::~AnimSnapshotNodeInstanceZero() {}

// @func 0x009d0e50
void AnimSnapshotNodeInstanceZero::vf_50(Unk_AnimStateSnapshot*,const Unk_AnimNodeDesc*,Unk_AnimSnapshotBuildCtx*,Unk_AnimSnapshotBuildOut*) {}

// @func 0x009d0e60
bool AnimSnapshotNodeInstanceZero::vf_58(Unk_AnimStateSnapshot*) {return true;}

// @func 0x009d0e70
bool AnimSnapshotNodeInstanceZero::vf_60(Unk_AnimStateSnapshot*,bool,void*,float) {return true;}

// @func 0x009d0e80
uint8_t AnimSnapshotNodeInstanceZero::vf_68(Unk_AnimStateSnapshot*) {return 1;}

// @func 0x009d0e90
void AnimSnapshotNodeInstanceZero::vf_70(Unk_AnimStateSnapshot*,void*,float) {}

// @func 0x009d0ea0
void AnimSnapshotNodeInstanceZero::GenerateAnimCommands(Unk_AnimStateSnapshot* snap,Unk_AnimCmdList* list,uint32_t instance,Unk_AnimSnapshotCmdContext*)
{
    uint32_t* words=list->m_pWords;
    uint32_t i=list->m_numWords;
    AnimCmdHeader(words,i,15,3);
    words[i+1]=0;
    words[i+2]=instance;
    list->m_numWords=i+3;
    list->m_maxInstance=list->m_maxInstance>instance?list->m_maxInstance:instance;
    if (((uint8_t*)snap)[0x9c]&1) {
        AnimCmdHeader(words,i+3,10,2);
        words[i+4]=instance;
        list->m_numWords=i+5;
        list->m_maxInstance=list->m_maxInstance>instance?list->m_maxInstance:instance;
    }
}

// @func 0x009d0f10
Unk_AnimValidBits AnimSnapshotNodeInstanceZero::GetValidBits(Unk_AnimStateSnapshot*,uint32_t) {Unk_AnimValidBits r; r.m_bits[0]=r.m_bits[1]=0; return r;}

// @func 0x009d0f20
bool AnimSnapshotNodeInstanceZero::vf_98(Unk_AnimStateSnapshot*) {return false;}

// @func 0x009d0fc0
bool AnimSnapshotNodeInstanceZero::vf_a0(Unk_AnimStateSnapshot*) {return false;}

// @func 0x009d0f30
bool AnimSnapshotNodeInstanceZero::HasLoopingAnim(Unk_AnimStateSnapshot*) {return false;}

// @func 0x009d0f40
void AnimSnapshotNodeInstanceZero::vf_b0(Unk_AnimStateSnapshot*,Unk_AnimPhaseCtx*,float) {}

// @func 0x009d0f50
bool AnimSnapshotNodeInstanceZero::vf_b8(Unk_AnimStateSnapshot*,Unk_AnimEvalResult*,Unk_AnimEvalCtx*,bool,void*) {return false;}

// @func 0x009d0f60
void AnimSnapshotNodeInstanceZero::DebugPrint(Unk_AnimStateSnapshot*,Unk_AnimSnapshotPrintCtx* ctx)
{
    sub_0c84f60(ctx->m_channel,ctx->m_depth);
    sub_0c85090(ctx->m_channel,0xffff00ff);
    sub_0c84c70(ctx->m_channel,"Instance 0\n");
}

// @func 0x009d0fa0
void AnimSnapshotNodeInstanceZero::vf_e0() {}

// @func 0x009d0fb0
void AnimSnapshotNodeInstanceZero::vf_100(Unk_AnimStateSnapshot*,void*,float) {}

// @func 0x009d1000
void sub_09d1000()
{
    const char* name="AnimSnapshotNodeInstanceZero";
    uint32_t id=StringToStringId(name,true);
    uint32_t parent=StringToStringId("AnimSnapshotNode",true);
    sub_0beb8e0(&g_171faf0,(void*)name,id,sub_09d0d70,0x40,parent);
    __cxa_atexit((void (*)(void*))sub_0bebaa0,&g_171faf0,g_1520448);
    sub_09f4a40(g_171fb80,StringToStringId(name,true),0x95cba180,nullptr);
}
static struct Unk_Init1087 { Unk_Init1087() {sub_09d1000();} } s_init1087;
// Single ret, unresolved signature.

// @func 0x009d0fd0
void sub_09d0fd0() {}
