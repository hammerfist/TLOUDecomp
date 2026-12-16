// TU 1101, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009e5e20 sym=_ZL11sub_09e5e20PcmPKcz


// @func 0x009e5ee0 sym=_ZL11sub_09e5ee0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09e5e20, sub_09e5ee0)
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"

inline void* operator new(size_t,void* p) noexcept {return p;}

Unk_TypeRecord g_17256d0;
uint8_t g_1725760[8];
// [N] registration name and parent. Vtable 0x14eb168.
class AnimSnapshotNodeOutOfMemory : public Unk_AnimSnapshotNode {
public:
    AnimSnapshotNodeOutOfMemory(uint32_t type,uint32_t key,uint32_t index);
    ~AnimSnapshotNodeOutOfMemory() override;
    void vf_50(Unk_AnimStateSnapshot*,const Unk_AnimNodeDesc*,Unk_AnimSnapshotBuildCtx*,Unk_AnimSnapshotBuildOut*) override;
    bool vf_58(Unk_AnimStateSnapshot*) override;
    bool vf_60(Unk_AnimStateSnapshot*,bool,void*,float) override;
    uint8_t vf_68(Unk_AnimStateSnapshot*) override;
    void vf_70(Unk_AnimStateSnapshot*,void*,float) override;
    void GenerateAnimCommands(Unk_AnimStateSnapshot* snap,Unk_AnimCmdList* list,uint32_t instance,Unk_AnimSnapshotCmdContext*) override;
    void vf_80(Unk_SnapshotNodeHeap*) override;
    Unk_AnimValidBits GetValidBits(Unk_AnimStateSnapshot*,uint32_t) override;
    bool vf_98(Unk_AnimStateSnapshot*) override;
    bool HasLoopingAnim(Unk_AnimStateSnapshot*) override;
    void vf_b0(Unk_AnimStateSnapshot*,Unk_AnimPhaseCtx*,float) override;
    bool vf_b8(Unk_AnimStateSnapshot*,Unk_AnimEvalResult*,Unk_AnimEvalCtx*,bool,void*) override;
    void DebugPrint(Unk_AnimStateSnapshot*,Unk_AnimSnapshotPrintCtx* ctx) override;
    void vf_e0() override;
    void vf_100(Unk_AnimStateSnapshot*,void*,float) override;
    // Unidentified tail in the registered allocation.
    uint8_t pad_28[0x18];
};
static_assert(sizeof(AnimSnapshotNodeOutOfMemory)==0x40,"factory allocation");
alignas(16) uint8_t s_nodeStorage[0x40] asm("g_1725780");

// @func 0x009e6060 sym=_ZN27AnimSnapshotNodeOutOfMemoryC2Ejjj
AnimSnapshotNodeOutOfMemory::AnimSnapshotNodeOutOfMemory(uint32_t type,uint32_t key,uint32_t index)
    : Unk_AnimSnapshotNode(type,key,index) {}

// @func 0x009e6000
void* sub_09e6000(void* arg,void* mem)
{
    if (!mem) mem=operator new(0x40);
    return new(mem) AnimSnapshotNodeOutOfMemory(StringToStringId("AnimSnapshotNodeOutOfMemory",true),0xe1b4c208,*(uint32_t*)arg);
}

// @func 0x009e6090
AnimSnapshotNodeOutOfMemory* sub_09e6090(const Unk_AnimSnapshotNode* node)
{
    return node && Unk_TypeRecordIsA(node->m_pType,&g_17256d0) ? (AnimSnapshotNodeOutOfMemory*)node : nullptr;
}

// @func 0x009e60d0
AnimSnapshotNodeOutOfMemory* sub_09e60d0(const Unk_AnimSnapshotNode* node)
{
    return node && Unk_TypeRecordIsA(node->m_pType,&g_17256d0) ? (AnimSnapshotNodeOutOfMemory*)node : nullptr;
}

// @func 0x009e6110 sym=_ZN27AnimSnapshotNodeOutOfMemoryD2Ev


// @func 0x009e6220 sym=_ZN27AnimSnapshotNodeOutOfMemoryD0Ev
AnimSnapshotNodeOutOfMemory::~AnimSnapshotNodeOutOfMemory() {}

// @func 0x009e6120
void AnimSnapshotNodeOutOfMemory::vf_50(Unk_AnimStateSnapshot*,const Unk_AnimNodeDesc*,Unk_AnimSnapshotBuildCtx*,Unk_AnimSnapshotBuildOut*) {}

// @func 0x009e6130
bool AnimSnapshotNodeOutOfMemory::vf_58(Unk_AnimStateSnapshot*) {return true;}

// @func 0x009e6150
bool AnimSnapshotNodeOutOfMemory::vf_60(Unk_AnimStateSnapshot*,bool,void*,float) {return true;}

// @func 0x009e6230
uint8_t AnimSnapshotNodeOutOfMemory::vf_68(Unk_AnimStateSnapshot*) {return 1;}

// @func 0x009e6140
void AnimSnapshotNodeOutOfMemory::vf_70(Unk_AnimStateSnapshot*,void*,float) {}

// @func 0x009e6160
void AnimSnapshotNodeOutOfMemory::GenerateAnimCommands(Unk_AnimStateSnapshot* snap,Unk_AnimCmdList* list,uint32_t instance,Unk_AnimSnapshotCmdContext*)
{
    uint32_t i=list->m_numWords;   // Q14: +0xc loaded before +0x0, as the original
    uint32_t* words=list->m_pWords;
    AnimCmdHeader(words,i,13,2);
    words[i+1]=instance;
    list->m_numWords=i+2;
    // Q14: unconditional store of the max gives the original's cmova + store
    list->m_maxInstance=list->m_maxInstance>instance ? list->m_maxInstance : instance;
}

// @func 0x009e6190
void AnimSnapshotNodeOutOfMemory::vf_80(Unk_SnapshotNodeHeap*) {}

// @func 0x009e61a0
Unk_AnimValidBits AnimSnapshotNodeOutOfMemory::GetValidBits(Unk_AnimStateSnapshot*,uint32_t) {Unk_AnimValidBits r; r.m_bits[0]=r.m_bits[1]=~0ull; return r;}

// @func 0x009e61c0
bool AnimSnapshotNodeOutOfMemory::vf_98(Unk_AnimStateSnapshot*) {return false;}

// @func 0x009e61d0
bool AnimSnapshotNodeOutOfMemory::HasLoopingAnim(Unk_AnimStateSnapshot*) {return false;}

// @func 0x009e61e0
void AnimSnapshotNodeOutOfMemory::vf_b0(Unk_AnimStateSnapshot*,Unk_AnimPhaseCtx*,float) {}

// @func 0x009e61f0
bool AnimSnapshotNodeOutOfMemory::vf_b8(Unk_AnimStateSnapshot*,Unk_AnimEvalResult*,Unk_AnimEvalCtx*,bool,void*) {return false;}

// @func 0x009e6200
void AnimSnapshotNodeOutOfMemory::DebugPrint(Unk_AnimStateSnapshot*,Unk_AnimSnapshotPrintCtx* ctx) {}

// @func 0x009e6210
void AnimSnapshotNodeOutOfMemory::vf_e0() {}

// @func 0x009e6240
void AnimSnapshotNodeOutOfMemory::vf_100(Unk_AnimStateSnapshot*,void*,float) {}

// @func 0x009e6250
void sub_09e6250()
{
    const char* name="AnimSnapshotNodeOutOfMemory";
    uint32_t id=StringToStringId(name,true);
    uint32_t parent=StringToStringId("AnimSnapshotNode",true);
    sub_0beb8e0(&g_17256d0,(void*)name,id,sub_09e6000,0x40,parent);
    __cxa_atexit((void (*)(void*))sub_0bebaa0,&g_17256d0,g_1520448);
    sub_09f4a40(g_1725760,StringToStringId(name,true),0xe1b4c208,nullptr);
    uint32_t nodeType,key;
    sub_09c9810(&nodeType,0x29d685f6);
    sub_09c9810(&key,0xe1b4c208);
    new(s_nodeStorage) AnimSnapshotNodeOutOfMemory(nodeType,key,~0u);
}
static struct Unk_Init1101 { Unk_Init1101() {sub_09e6250();} } s_init1101;
