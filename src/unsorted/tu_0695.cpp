// TU 695. PostAnalyzer job, selector evaluation and result construction.
// INFERRED: job argument and output field names from the transfer descriptors.
#include "unk/ailib-post-analysis.h"
#include "unk/post-criteria-player.h"
#include "unk/ai-post-common.h"
#include "unk/startup.h"
#include "../shared/corelib/job/job-system.h"

using PostUtil::at;
using PostUtil::slot;

struct Unk_6d2c80Output {
    Unk_6da000 best;
    Unk_AiPostRef current;
};
struct Unk_6d2c80Input {
    Unk_ProcessHandleRec* rec;
    U32 id;
    Unk_AiPostSet* posts;
    Unk_6d2c80Output* output;
    U8* debug;
    I32 selector;
};
static_assert(sizeof(Unk_6d2c80Input)==0x30 && sizeof(Unk_6d2c80Output)==0x160,"transfer sizes");
void sub_06d2c80(Unk_6d2c80Input*,Unk_6d2c80Output*);
void sub_06d3810(Unk_6d2c80Input*,Unk_ProcessHandleRec*,U32,I32,bool);

// @func 0x006d2bb0
static void sub_06d2bb0(U64 addr) {
    sub_06d2c80(at<Unk_6d2c80Input*>((void*)addr,0),at<Unk_6d2c80Output*>((void*)addr,0x40));
}

// @func 0x006d2bc0
bool sub_06d2bc0(void* request,void* jobs,void* handle) {
    auto& input=at<Unk_6d2c80Input*>(request,0);
    if (g_1520470) {
        Unk_AllocContext ctx={11};
        void* args=sub_0c81190(0x108,&ctx);
        at<void*>(args,0)=input;
        at<U64>(args,8)=sizeof(*input);
        at<void*>(args,0x40)=input->output;
        at<U64>(args,0x48)=sizeof(*input->output);
        at<U32>(args,0x100)=0x11;
        Unk_JobDesc desc={};
        desc.field_00=sub_06d2bb0;
        desc.field_08=(U64)args;
        desc.field_10[0]=(U64)handle;
        sub_0c6abd0((Unk_JobArray*)jobs,&desc,1);
    } else {
        sub_06d2c80(input,input->output);
    }
    return true;
}

namespace {
inline void check695(Unk_PostScoreSet& set,U32 i,const char* fn,int line) {
    if (i>=set.m_postCount)
        RECON_ASSERT_FAIL("iPost >= 0 && iPost < m_postCount",".\\ailib/posts/analyzed-post-set.h",fn,"",line);
}
inline float get695(Unk_PostScoreSet& set,U32 i) {
    check695(set,i,"GetAccumScore",185);
    return set.m_accumScore[i];
}
inline void put695(Unk_PostScoreSet& set,U32 i,float value) {
    check695(set,i,"SetAccumScore",187);
    set.m_accumScore[i]=value;
}
}

// @func 0x006d2c80
void sub_06d2c80(Unk_6d2c80Input* input, Unk_6d2c80Output* output) {
    Process* process=Unk_ProcessFromHandleUnchecked(input->rec,input->id);
    if (!process) return;
    auto snap=at<ProcessSnapshot*>(process,0x80);
    if (!snap || !sub_0a73a90(snap)) return;
    auto type=sub_06d2710();
    snap=at<ProcessSnapshot*>(process,0x80);
    if (!snap || !Unk_TypeRecordIsA(at<void*>(snap,8),type)) return;

    ScopedTempAllocator temp("",0,"");
    auto scores=new Unk_6d5500Scores;
    auto& set=scores->set;
    set.sub_06e2440();
    auto def=(const Unk_PostSelectorDef*)AiPostAnalyzer::GetSelectorDef(input->selector,false);
    auto posts=input->posts;
    U32 n=def->m_pList->m_count;
    U32 count=posts->m_count;
    set.sub_06e2460(count);
    set.m_validBits=~U64(0);
    set.sub_06e2480();
    for (U32 j=0;j<set.m_postCount;++j) set.m_accumScore[j]=1.f;

    float sum=0;
    for (U32 i=0;i<n;++i) {
        float w=at<float>(def->m_pList->m_ppEntries[i],0);
        sum+=w<0 ? 0.f : w;
    }
    // Negative criteria are multiplicative filters. Zero excludes a post entirely.
    for (U32 i=0;i<n;++i) {
        auto entry=def->m_pList->m_ppEntries[i];
        if (!(at<float>(entry,0)<0)) continue;
        __builtin_memset(scores->values,0,4*set.m_postCount);
        CriterionEvaluate((U8*)entry,scores,nullptr,posts,i,snap,false);
        for (U32 j=0;j<count;++j) {
            float a=get695(set,j);
            check695(set,j,"GetScore",175);
            a*=scores->values[j];
            put695(set,j,a);
            if (a==0) set.m_validBits&=~(U64(1)<<j);
        }
    }
    float filters[40];
    __builtin_memcpy(filters,set.m_accumScore,sizeof(filters));
    if (sum>0) {
        __builtin_memset(set.m_accumScore,0,4*set.m_postCount);
        float scale=1.f/sum;
        for (U32 i=0;i<n;++i) {
            auto entry=def->m_pList->m_ppEntries[i];
            float w=at<float>(entry,0);
            if (!(w>0)) continue;
            __builtin_memset(scores->values,0,4*set.m_postCount);
            CriterionEvaluate((U8*)entry,scores,nullptr,posts,i,snap,false);
            for (U32 j=0;j<count;++j) {
                float a=get695(set,j);
                check695(set,j,"GetScore",175);
                put695(set,j,a+(w*scale)*scores->values[j]);
            }
        }
        for (U32 j=0;j<count;++j) put695(set,j,get695(set,j)*filters[j]);
    }
    set.sub_06e2530(posts);
    sub_06da0e0(&output->best);
    for (U32 j=0;j<set.m_numSorted;++j) {
        I32 i=set.m_sorted[j];
        if (i<0) break;
        Unk_AiPostRef post;
        sub_06dabf0(&post,posts,input->selector,i,get695(set,i));
        if (sub_06dab00(&post)) {
            sub_06da160(&output->best,&post);
            if (output->best.count>=4) break;
        }
    }
    auto& current=at<Unk_AiPostRef>(snap,0x680);
    I32 index=-1;
    for (I32 i=0;i<posts->m_count;++i) {
        Unk_AiPostRef post;
        sub_06dabf0(&post,posts,current.m_3a,i,0);
        if (sub_06dad20(&post,&current)) { index=i; break; }
    }
    resetPost699(&output->current);
    if (index!=-1 && (set.m_validBits&(U64(1)<<index)))
        sub_06dac90(&output->current,posts,input->selector,index,get695(set,index));
}

// @func 0x006d3670
I32 sub_06d3670(void* request,Unk_ProcessHandleRec* rec,U32 id,I32 selector,bool debug) {
    at<Unk_ProcessHandleRec*>(request,8)=rec;
    at<U32>(request,0x10)=id;
    at<I32>(request,0x18)=selector;
    auto def=AiPostAnalyzer::GetSelectorDef(selector,false);
    if (!def) return 1;
    Process* p=Unk_ProcessFromHandle(rec,id);
    I32 kind=at<I32>(def,0x10);
    if (kind==2) {
        at<BoundFrame>(p,0xd0).GetLocatorWs();
        return 1;
    }
    auto generator=slot<U8*>(p,0xb80,kind);
    if (!generator) return 2;
    if (at<I32>(generator,0x20)<=0) return 1;
    if (!slot<bool>(generator,0x28) || !generator[0x1a00]) return 2;
    Unk_AllocContext ctx={11};
    auto& input=at<Unk_6d2c80Input*>(request,0);
    input=(Unk_6d2c80Input*)sub_0c81270(sizeof(*input),&ctx,16);
    input->rec=nullptr;
    input->id=0;
    sub_06d3810(input,rec,id,selector,debug);
    input->posts=(Unk_AiPostSet*)(generator+0x9c0);
    return 0;
}

// @func 0x006d3810
void sub_06d3810(Unk_6d2c80Input* input,Unk_ProcessHandleRec* rec,U32 id,I32 selector,bool debug) {
    input->rec=rec;
    input->id=id;
    Unk_AllocContext ctx={11};
    auto output=(Unk_6d2c80Output*)sub_0c81270(sizeof(Unk_6d2c80Output),&ctx,16);
    sub_06da000(&output->best);
    resetPost699(&output->current);
    input->output=output;
    if (debug) {
        Process* p=rec->m_pProcess;
        if (g_177157b|g_177157c) CheckProcessAccessConflict(p);
        if (g_177157d) RecordProcessAccess(p,"",0,"");
        __builtin_ia32_lfence();
        p->field_46=1;
        __builtin_ia32_sfence();
        input->debug=slot<U8*>(p,0xb88);
    } else input->debug=nullptr;
    input->selector=selector;
    if (input->debug) at<Unk_PostCriterionScores>(input->debug,0x11f0).sub_06e2320();
}

// @func 0x006d3940
void sub_06d3940() {
    sub_0002570(&g_1615110,"PostAnalyzer",sub_06d2bb0);
}
