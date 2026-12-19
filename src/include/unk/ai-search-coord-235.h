#pragma once
// Private declarations for search coordinator and group utilities, TUs 235 and 238.
// The coordinator starts with Coordinator, followed by its search map at +0x120.
#include "unk/assert.h"
#include "unk/game-object.h"
#include "unk/bound-frame.h"
#include "unk/game-ai.h"
#include "unk/ai-coordinator.h"
#include "unk/search-map.h"
#include "unk/search-graph.h"
#include "unk/facts.h"
#include "unk/nav.h"

namespace Search235 {
using V=Unk_Vec4;
using Vec=__m128;
using Group=Unk_SearchCoordGroup;
template<class T> inline T& at(const void* p,int offset){return *(T*)((U8*)p+offset);}
template<class R,class... A> inline R slot(void* p,int offset,A... args){
    return ((R(*)(void*,A...))at<void**>(p,0)[offset/8])(p,args...);
}
inline I32 tick(){return GetContextProcess()->field_b0->m_frame;}
inline void clear(void* p,int offset){
    at<Unk_ProcessHandleRec*>(p,offset)=nullptr;
    at<U32>(p,offset+8)=0;
}
inline Process* resolve(const void* p,int offset){
    return Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,offset),at<U32>(p,offset+8));
}
inline Unk_SearchMap* map(Group* g){return (Unk_SearchMap*)((U8*)g+0x120);}
inline AiNpcGroup& members(Group* g){return at<AiNpcGroup>(g,8);}
inline Coordinator* base(Group* g){return (Coordinator*)g;}
constexpr I32 none=-1073741824;
inline void searchFact(bool state){
    if(auto dict=GetDictionary(g_1643645,0x80d1477e)){
        Unk_BoxedValue value{};
        value.m_type=1;
        value.m_value=state;
        FactEntry fact(0x8e2c832a,value);
        sub_0007480(dict,&fact);
    }
}
}
using Search235::Group;

extern U8 g_1495310[],g_167b288[];
bool sub_00a4b70(Character*);
bool sub_00c2c70(Character*);
bool sub_00d10e0(Unk_NpcManager*,Character*,U32,Process*,const Unk_Vec4*,I32,bool,const void*);
void sub_013fc80(void*);
void sub_023e4a0(void*,I32,I32);
void sub_01e75b0(Group*,Character*);
void sub_01f60c0(Group*,Character*);
void sub_01f6290(Group*,Character*);
void sub_01f6e10(Group*,Character*);
void sub_01f6ef0(Group*,Character*);
void sub_01f3470(Group*,bool,bool);
bool sub_01f30e0(Group*,bool);
bool sub_01e6670(Group*);
bool sub_01e6610(Group*,U32);
Character* sub_01e9930();
U32 sub_01e5a90(Group*,Character**,U32);
void sub_01dd450(Character*,const Unk_Vec4*,I32);
bool sub_01dc640(Group*,void*,Character*);
void sub_01d8310(Group*);
void sub_01d8810(Group*);
void sub_01d8950(Group*);
void sub_01d8ec0(Group*);
void sub_01d8fb0(Group*);
void sub_01d96f0(Group*);
void sub_01f2eb0(Group*);
void sub_01ed950(Group*);
void sub_01edb80(Group*);
void sub_01f68a0(Group*);
void sub_01f73f0(Group*);
void sub_01f8760(Group*);
void sub_01fb060(Group*);
void sub_01fb460(Group*);
void sub_01fc120(Group*);
void sub_01f34c0(Group*);
void sub_01edad0(Group*);
void sub_01f3690(Group*);
void sub_01e5e50(Group*);
void sub_01f5270(Group*);
void sub_01f4a10(Group*);
void sub_01f5a60(Group*);
void sub_01f6520(Group*);

void sub_01f5730(Group*,Character*);
bool sub_01dba30(Group*,Character*,Character*);
struct Unk_EnvAnalyzer;
Unk_EnvAnalyzer* sub_00c2b50(Character*);
void sub_0217eb0(Unk_EnvAnalyzer*,Character*);   // 0x217eb0 reads neither [V 0x1d8f62 passes both]
bool sub_084bc40(Unk_SearchMap*,const Unk_Vec4&);
I32 sub_085c7d0(Unk_SearchMap*,const Unk_Vec4&);
U32 sub_0c6f800();

struct Unk_156a488_target;
extern Unk_156a488_target* g_156a488;
void sub_01f8600(Group*,Character*);
void sub_01f6720(Group*,Character*,Unk_AiFrame);
U32 sub_01e7f30(Group*);
#define SEARCH_COORD_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/coordinator/search-coordinator.cpp"
#define SEARCH_COORD_HEADER ".\\game/ai/coordinator/search-coordinator.h"

#include "unk/common-audio.h"
extern const char* const g_151a158[];
void baseCtor235(void*,I32,Unk_CoordinatorRole*,const char* const*) __asm__("_ZN11CoordinatorC2EiP19Unk_CoordinatorRolePKPKc");
void mapCtor235(void*) __asm__("_ZN13Unk_SearchMapC2Ev");
void zoneCtor235(void*) __asm__("_ZN8Unk_ZoneC2Ev");
void zoneReset235(void*) __asm__("_ZN8Unk_Zone11sub_0860160Ev");
bool sub_01fcb60(Group*,Character*);
bool sub_084bdc0(Unk_SearchMap*,const Unk_Vec4&,float,float);

bool probe235(const Unk_EnvAnalyzer*,const Unk_Vec4&,float)
    __asm__("_ZNK15Unk_EnvAnalyzer11sub_02196b0ERK8Unk_Vec4f");
namespace Search235 {
inline Vec norm(Vec d){
    Vec sq=UnkV_Dot3(d,d);
    return sq[0]>1.e-30f?d/_mm_sqrt_ps(sq):_mm_setzero_ps();
}
inline float length(Vec d){return __builtin_sqrtf(UnkV_Dot3(d,d)[0]);}
inline int waypointCount(void* path){
    I32 count=at<I32>(path,0);
    RECON_ASSERT(count>=0&&count<=64,"m_count >= 0 && m_count <= kMaxCount",
        "../../shared/src\\gamelib/gameplay/nav/path-waypoints.h","GetWaypointCount",38);
    return U32(count)<=64?count:0;
}
}

#include "unk/ndphys.h"
#define SEARCH_KNOWLEDGE_HEADER ".\\game/ai/knowledge/search-knowledge.h"
namespace Search235 {
struct Target {
    U32 id=0;
    V pos=V(_mm_setzero_ps());
    I32 first=none,last=none;
    U32 flags=0;
    U16 extra=0;
};
static_assert(sizeof(Target)==0x30,"target stride");
inline Locator eye(Character* n){
    Locator loc;
    ((void(*)(Locator*,Character*))at<void**>(n,0)[0x7f0/8])(&loc,n);
    return loc;
}
}
U32 sub_01f67f0(Group*,Search235::Target*,I32);

#include "unk/startup.h"
Unk_NavControl* sub_08693c0(const Unk_NavCharacter*);
void exposureCtor235(void*) __asm__("_ZN27Unk_SearchMapExposureParamsC2Ev");
bool sub_01ee950(Group*,Character*,Character*);
extern U8 g_15dee08[];

void* sub_0c81270(uint64_t,const Unk_AllocContext*,uint32_t);
