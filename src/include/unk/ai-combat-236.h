#pragma once
#include "unk/ai-search-coord-235.h"
#include "unk/script.h"

namespace Combat236 {
using namespace Search235;
using C=Coordinator;
using H=Unk_ProcessHandle;
struct Sample { V pos,dir; I32 frame; };
struct Track {
    V pos,dir;
    Sample samples[4];
    V lastPos,lastRot;
    H handle;
    U8 flags;
    signed char index;
};
static_assert(sizeof(Track)==0x120,"coordinator track size");
struct Curve { I32 size;float knots[16]; };
inline Track* tracks(C* c){return &at<Track>(c,0x3e0);}
inline Track* find(C* c,H h){
    for(I32 i=0;i<2;++i){
        auto t=tracks(c)+i;
        if(t->handle.m_pRec==h.m_pRec&&t->handle.m_id==h.m_id)return t;
    }
    return nullptr;
}
inline AiNpcGroup& group(C* c){return at<AiNpcGroup>(c,8);}
inline bool valid(H h){
    return h.m_pRec&&h.m_id&&h.m_pRec->m_pProcess&&h.m_pRec->m_pProcess->field_8c==h.m_id;
}
inline Unk_AiFrame frame(I32 t){Unk_AiFrame result;result.m_value=t;return result;}
}
using namespace Combat236;
extern Curve g_157e040,g_157e084;
extern U8 g_1495408[];
extern const char* const g_151a160[];
void* sub_00c4330();
bool sub_020ec50(Unk_AiEntity*);
bool sub_00c2390(Character*,I32);
void sub_01de160(Track*);
V sub_0c6e0b0(const V&);
extern "C" int snprintf(char*,size_t,const char*,...);

#include "unk/game-net.h"
#include "unk/region.h"
#define COMBAT236_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/coordinator/combat-coordinator.cpp"
Unk_AiEntity* sub_021cab0(void*,H);
bool sub_00c14a0(Character*);
bool sub_00b74e0(Character*);
Unk_Zone* sub_00b8630(Character*);
Process* sub_049c990(Process*);
Locator sub_074a020(I32);
V sub_0c6e230(const V&,const V&,bool);
bool sub_01df0c0(C*,Character*);
bool sub_01de920(C*);
namespace Combat236 {
inline H handle(Process* p){return p?H{p->m_pHandle,p->field_8c}:H{};}
inline Character* npc(Unk_NpcGroupIterator it){
    return U32(it.m_index)<8?(Character*)resolve(it.m_pGroup,8+16*it.m_index):nullptr;
}
inline bool is(Process* p,const void* type){
    U64 bit=at<U32>(type,0x14);
    const U8* rec=at<const U8*>(p,0x38);
    return (*(const U64*)(rec+0x20+8*(bit>>6))>>(bit&63))&1;
}
inline V direction(Vec q){
    return V(_mm_setr_ps(2*(q[0]*q[2]+q[3]*q[1]),2*(q[1]*q[2]-q[3]*q[0]),1-2*(q[0]*q[0]+q[1]*q[1]),0));
}
}

#include "unk/ailib.h"
void sub_021b5b0(void*,Unk_AiEntity*);
bool sub_00ba380(Character*);
V sub_0cd19b0(const V&,const V&,const V&);

#include "unk/game-player.h"
struct Unk_Npc;
struct Unk_Skill;
Unk_AiEntity* sub_0246f60(Unk_Skill*,Unk_Npc*);
Unk_Skill* sub_0276670(const void*,U32);
Locator sub_00a4850(Unk_Npc*);
bool sub_00a48e0(Unk_Npc*);
I32 sub_0649970();

bool sub_0bebb00(const Unk_TypeRecord*,U32);
void sub_021e600(void*,AiThreatGroup*);
void sub_021eef0(void*,AiThreatGroup*);
