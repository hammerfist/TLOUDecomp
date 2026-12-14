#pragma once
// Private declarations for knowledge.cpp.
void sub_0211760(Unk_AiEntity*,Process*,Process*);
void sub_020abb0(Unk_AiEntity*,Character*,U32);
bool sub_020af80(Unk_AiEntity*);
void sub_020dbc0(Unk_AiEntity*);
void sub_020f270(Unk_AiEntity*);
void sub_020f280(Unk_AiEntity*);
Unk_AiEntity* Unk_AppraisedTarget(void*) __asm__("_ZN19Unk_TargetAppraiser11sub_02151b0Ev");

namespace {
using K=Unk_AiKnowledge;
using E=Unk_AiEntity;
template<class T> T& at252(const void* p,I32 off) {return *(T*)((U8*)p+off);}
template<class R,class... Args> R slot252(const void* p,I32 off,Args... args) {
    return ((R(*)(const void*,Args...))at252<void**>(p,0)[off/8])(p,args...);
}
struct JobGuard {
    K* k;
    explicit JobGuard(K* p):k(p){Unk_KnowledgeJobLock(&k->m_jobLock);}
    ~JobGuard(){Unk_KnowledgeJobUnlock(&k->m_jobLock);}
};
struct PoolGuard {
    K* k;
    explicit PoolGuard(K* p):k(p){Unk_KnowledgeLock(k);}
    ~PoolGuard(){Unk_KnowledgeUnlock(k);}
};
inline Process* resolve252(const Unk_ProcessHandle& h) {
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}
inline Unk_ProcessHandle handle252(Process* p) {
    Unk_ProcessHandle h={};
    if(p){h.m_pRec=at252<Unk_ProcessHandleRec*>(p,0x78);h.m_id=at252<U32>(p,0x8c);}
    return h;
}
inline void notify252(Unk_ProcessHandle h,U32 id,const Unk_BoxedValue& arg) {
    Unk_BoxedValue ret,empty={};
    sub_0a71ca0(&ret,nullptr,0,id,h.m_pRec,h.m_id,&arg,&empty,&empty,&empty);
}
inline void unlink252(K* k,E* e) {
    ((AiThreatGroup*)k->m_threatGroup)->sub_01ffb60(e);
    sub_020a960(e);
    auto next=Unk_EntityNext(e);
    auto prev=at252<E*>(e,8);
    at252<E*>(next,8)=prev;
    at252<E*>(prev,0)=next;
    at252<E*>(e,0)=at252<E*>(e,8)=nullptr;
}
}

struct Unk_AiLevel233;
void sub_01d4c00(Unk_AiLevel233*);
void sub_01d4c20(Unk_AiLevel233*,Process*);
void sub_01d4c50(Unk_AiLevel233*);
void sub_020a550(E*);
void sub_020ddd0(E*);
void sub_02204a0(Unk_SearchPathPlanner*);
void sub_0220840(Unk_SearchPathPlanner*,Character*);
void sub_0220a20(Unk_SearchPathPlanner*,ptrdiff_t,const void*,const void*);
void sub_0220a30(Unk_SearchPathPlanner*);
void sub_0229310(Unk_SearchKnowledge*);
void sub_0229810(Unk_SearchKnowledge*,Character*);
void initEnv252(void*,Process*) __asm__("_ZN15Unk_EnvAnalyzer4InitEP7Process");
void clearEnv252(void*) __asm__("_ZN19Unk_EnvAnalyzerGrid5ClearEv");
void moveEnv252(void*) __asm__("_ZN15Unk_EnvAnalyzer11sub_0217e30Ev");
void updateEnv252(void*,void*) __asm__("_ZN15Unk_EnvAnalyzer6UpdateEPv");
extern void* vt_014961a8[] __asm__("_ZTV15Unk_EnvAnalyzer");
