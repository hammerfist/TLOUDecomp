// TU 1117, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a04400 sym=_ZL11sub_0a04400PcmPKcz


// @func 0x00a044c0 sym=_ZL11sub_0a044c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a04400, sub_0a044c0)
#include "unk/anim-layer.h"
#include "unk/msg.h"
#include <string.h>

struct Unk_HandFixIkArg {
    uint64_t magic;
    Unk_JointChain* chain;
    float blend;
};
static const uint64_t kMagic=0x4b495846444e4148ull; // HANDFXIK

// @func 0x00a045e0
void sub_0a045e0(Unk_HandFixIkArg* p)
{
    *(uint8_t*)&p->magic=0;
    p->chain=nullptr;
}

// @func 0x00a045f0
void sub_0a045f0(Unk_HandFixIkArg* p) { p->magic=kMagic; }

// @func 0x00a04600
bool sub_0a04600(const Unk_HandFixIkArg* p) { return p->magic==kMagic; }

// @func 0x00a04620
void sub_0a04620(Unk_HandFixIkArg* p,intptr_t delta,uintptr_t lo,uintptr_t hi)
{
    if (!p->chain) return;
    p->chain->vf_18(delta,lo,hi);
    uintptr_t addr=(uintptr_t)p->chain;
    if (addr && addr>=lo && addr<hi) p->chain=(Unk_JointChain*)(addr+delta);
}

// @func 0x00a04680
void sub_0a04680(Unk_AnimCmdList* list,uint32_t,int32_t left,int32_t right)
{
    uint32_t next=(left>=right ? left : right)+1;
    auto* words=list->m_pWords;
    auto i=list->m_numWords;
    AnimCmdHeader(words,i,15,3);
    words[i+1]=left;
    words[i+2]=next;
    list->m_numWords=i+3;
    uint32_t m=list->m_maxInstance;
    m=m>uint32_t(left) ? m : uint32_t(left);
    m=m>next ? m : next;
    list->m_maxInstance=m;
}

// @func 0x00a046d0
void sub_0a046d0(Unk_AnimCmdList* list,uint32_t data,int32_t left,int32_t right,
                         uint32_t out,void*,const Unk_HandFixIkArg* arg)
{
    if (!arg) return;
    if (arg->magic!=kMagic) {
        const char* msg="HandFixIk plugin was given an invalid pUserData\n";
        sub_0c84e70(2,msg);
        sub_0c84e70(10,msg);
        return;
    }
    uint32_t i=list->m_numWords;
    AnimCmdHeader(list->m_pWords,i,22,10);
    list->m_pWords[i+1]=0x98fbc8fe;
    // Words +2..+3 cleared as one 8-byte block; m_pWords is reloaded after it
    // [V 0xa04747, 0xa04752].
    memset(&list->m_pWords[i+2],0,8);
    list->m_pWords[i+5]=out;
    list->m_pWords[i+6]=(left>=right ? left : right)+1;
    list->m_pWords[i+7]=data;
    list->m_pWords[i+8]=uint32_t(uintptr_t(arg));
    list->m_pWords[i+9]=uint32_t(uintptr_t(arg)>>32);
    list->m_numWords=i+10;
}

// @func 0x00a04790
Unk_AnimPluginStatus sub_0a04790(const void* cmd,void* out,void* right)
{
    ScopedTempAllocator temp("",0,"");
    auto* arg=*(const Unk_HandFixIkArg* const*)((const uint8_t*)cmd+0x10);
    float blend=arg->blend;
    if (!(blend<=0)) {
        auto* chain=arg->chain;
        sub_0a17910(chain,(Unk_AnimJointXform*)right,0,128,1);
        int joint[2]={sub_0a17200(chain,0x57f325c7),sub_0a17200(chain,0x658ac43c)};
        Unk_Vec4 target[2],rotation[2];
        for (int i=0;i<2;++i) {
            auto* loc=sub_0a17480(chain,joint[i]);
            target[i]=loc[0];
            rotation[i]=loc[1];
        }
        chain->vf_28();
        sub_0a17910(chain,(Unk_AnimJointXform*)out,0,128,1);
        for (int i=0;i<2;++i) {
            Unk_ArmIkRequest req;
            req.m_pChain=chain;
            req.m_armIndex=i;
            req.m_target=target[i];
            req.m_blend=blend;
            req.m_34=false;
            SolveArmIk(&req);
        }
        UpdateAllJointLocsWs(chain);
        Unk_Vec4 inverse[2];
        for (int i=0;i<2;++i) inverse[i]=UnkQ_Conj(sub_0a17480(chain,joint[i])[1].m);
        for (int i=0;i<2;++i) {
            Unk_Vec4 delta=UnkQ_Mul(rotation[i].m,inverse[i].m);
            auto step=sub_0cd19b0(Unk_Vec4(_mm_set_ps(1,0,0,0)),delta,Unk_Vec4(_mm_set1_ps(blend)));
            sub_0a186c0(chain,joint[i],step,true);
        }
        sub_0a17c00(chain,(Unk_AnimJointXform*)out,0,128,true,1);
    }
    Unk_AnimPluginStatus result;
    result.m_status=0;
    return result;
}
