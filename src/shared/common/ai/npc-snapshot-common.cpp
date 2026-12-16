// TU 7. RefreshSnapshotCommon [N], common/ai/npc-snapshot-common.cpp.
// Snapshot fields follow the offsets of the checked AiCharacterSnapshot.
#include "unk/game-ai.h"
#include "unk/ai-coordinator.h"
#include "unk/ailib.h"
#include "unk/nav.h"
#include "unk/game-object.h"
#include "unk/assert.h"
#include <string.h>
class AiCharacterSnapshot;
AiCharacterSnapshot* sub_06d26d0(ProcessSnapshot*);
Unk_AiEntity* sub_009c740(Character*);
bool sub_009cde0(Character*);
const Unk_NpcCombatParams* GetCombatParams(Character*);
float sub_009f770(Character*);
I32 sub_00a07a0(Character*);
void* sub_00a07b0(Character*);
Unk_Zone* sub_00b8630(Character*);
float sub_00b9640(Character*);
bool sub_00ba700(Character*,const Unk_Vec4&);
const Unk_AiPostRef* sub_00c2720(Unk_Npc*);
Unk_ProcessHandle sub_00c3420(Character*);
Process* sub_00d3570(Unk_NpcManager*,U32);
AiThreatGroup* sub_021de90(void*);
Unk_ProcessHandle sub_04aac30(I32);
bool sub_0867170(Unk_NavCharacter*);
Unk_Vec4 sub_08695f0(Process*);
bool sub_0bebb00(const Unk_TypeRecord*,U32);
BoundFrame zoneFrame7(const Unk_Zone*) __asm__("_ZNK8Unk_Zone13GetBoundFrameEv");
namespace {
template<class T> T& field7(void* p,int offset) {return *(T*)((U8*)p+offset);}
template<class R,class... A> R call7(void* p,int slot,A... args) {
    return ((R(*)(void*,A...))(*(void***)p)[slot/8])(p,args...);
}
Process* resolve7(Unk_ProcessHandle h) {return Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);}
Process* entityProcess7(Unk_AiEntity* e) {
    return e?resolve7(field7<Unk_ProcessHandle>(e,0x38)):nullptr;
}
Unk_Vec4 location7(Process* p) {return field7<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;}
Unk_Vec4 threatPosition7(Unk_AiEntity* e) {return sub_020b6c0(e,sub_020cc60(e));}
void threats7(AiThreatGroup* group,U8* s) {
    U8& count=s[0x650];
    U8& unique=s[0x651];
    U8& characters=s[0x652];
    count=0;
    unique=0;
    characters=0;
    for(U32 i=0;i<(U32)group->sub_01ffbd0();i++) {
        auto e=group->GetThreat(i);
        if(!e || !sub_020aed0(e) || !(field7<U8>(e,0x1fd)&1)) continue;
        if(count>=8) break;
        field7<Unk_Vec4*>(s,0x2e0)[count++]=threatPosition7(e);
        auto p=entityProcess7(e);
        if(!p) continue;
        auto bit=field7<U32>(g_156feb0,0x14);
        auto type=field7<U8*>(p,0x38);
        if(!(field7<U64>(type,0x20+8*(bit>>6))&(1ull<<(bit&63)))) continue;
        auto other=sub_009c740((Character*)p);
        if(other && (field7<U8>(other,0x1fd)&1)) {
            auto pos=threatPosition7(other);
            auto points=field7<Unk_Vec4*>(s,0x2e8);
            int k=0;
            for(;k<unique;k++) {
                auto d=_mm_sub_ps(pos.m,points[k].m);
                if(_mm_cvtss_f32(UnkV_Dot3(d,d))<1.f) break;
            }
            if(k==unique) points[unique++]=pos;
        }
        auto& world=field7<Unk_Vec4*>(s,0x2f0)[characters++];
        if(sub_0867170((Unk_NavCharacter*)p)) {
            auto parent=field7<BoundFrame>(p,0xd0).GetParentSpace();
            world.m=_mm_add_ps(parent->m_pos.m,UnkQ_Rotate(parent->m_rot.m,sub_08695f0(p).m));
        } else world=location7(p);
    }
}
void neighbors7(Character* n,U8* s) {
    Unk_NpcManagerAccess access;
    auto mgr=access.m_pMgr;
    U8& count=s[0x1b1];
    count=0;
    for(U32 i=0;i<field7<U32>(mgr,0);i++) {
        auto p=sub_00d3570(mgr,i);
        if((void*)p==n || call7<bool>(p,0x6c0)) continue;
        if(!g_1645f10.sub_07ce520(field7<U8>(p,0x178),field7<U8>(n,0x178))) continue;
        if(count<s[0x1b0]) field7<Unk_Vec4*>(s,0x2d8)[count++]=location7(p);
    }
}
}

// @func 0x00011170
void sub_0011170(Character* n,ProcessSnapshot* snapshot) {
    auto s=(U8*)sub_06d26d0(snapshot);
    auto e=sub_009c740(n);
    auto target=entityProcess7(e);
    threats7(sub_021de90(field7<void*>(n,0xf40)),s);
    neighbors7(n,s);
    auto& flags=field7<U32>(s,0x250);
    if(e && (field7<U8>(e,0x1fd)&1)) {
        field7<Unk_Vec4>(s,0x260)=threatPosition7(e);
        flags|=1;
    }
    auto first=resolve7(sub_04aac30(0));
    auto second=resolve7(sub_04aac30(1));
    if(first) {field7<Unk_Vec4>(s,0x2b0)=location7(first);flags|=0x20;}
    auto preferred=target && sub_0bebb00(field7<Unk_TypeRecord*>(target,0x38),0xf7eda26f)?target:first?first:second;
    field7<Unk_Vec4>(s,0x2a0)=preferred?location7(preferred):Unk_Vec4(_mm_setzero_ps());
    flags|=16;
    if(auto p=call7<void*>(n,0x850)) {
        s[0x654]|=1;
        field7<Unk_Vec4>(s,0x2c0)=field7<BoundFrame>(p,32).GetLocatorWs().m_pos;
    }
    auto post=sub_00c2720((Unk_Npc*)n);
    if(sub_06dab00(post)) {
        memcpy(s+0x680,post,64);
        field7<Unk_Vec4>(s,0x6c0)=sub_06da820(post);
        s[0x654]|=2;
    }
    auto zone=zoneFrame7(sub_00b8630(n));
    field7<Unk_Vec4>(s,0x290)=zone.GetLocatorWs().m_pos;
    flags|=8;
    U64 state=field7<U64>(n,0xcd0);
    if(state&(1ull<<55)) {
        field7<Unk_Vec4>(s,0x270)=field7<Unk_Vec4>(n,0x3180);
        flags|=2;
    }
    auto h=sub_00c3420(n);
    if(h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c==h.m_id) {
        field7<Unk_Vec4>(s,0x280)=location7(resolve7(sub_00c3420(n)));
        flags|=4;
    }
    auto data=call7<void*>(n,0xd30);
    if(target && data) field7<float>(s,0x660)=sub_00b9640(n);
    field7<float>(s,0x664)=sub_009f770(n);
    memcpy(s+0x668,(const U8*)GetCombatParams(n)+4,4);
    if(sub_00a07a0(n)==19) {
        auto skill=(U8*)sub_00a07b0(n);
        const char* file="c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/ai/npc-snapshot-common.cpp";
        RECON_ASSERT(skill,"pSkill",file,"RefreshSnapshotCommon",0xb2);
        RECON_ASSERT(field7<U32>(skill,0x78)==0x5fb40892,"pSkill->GetNameId() == StringId(0x5fb40892U)",file,"RefreshSnapshotCommon",0xb3);
        if(skill[0x780]&4) {
            s[0x655]|=2;
            RECON_ASSERT(skill[0x780]&4,"m_bPathValid",".\\game/ai/skill/flank-skill.h","GetPathLength",0x32);
            field7<float>(s,0x66c)=field7<Unk_PathWaypoints>(skill,0xb0).sub_08975f0();
        }
    } else if(field7<U16>(n,0xcd8)&32) {
        s[0x655]|=2;
        field7<float>(s,0x66c)=field7<float>(n,0x4274);
    }
    if(call7<bool>(n,0x9c8,s+0x1c0)) s[0x654]|=64;
    s[0x6d8]=(s[0x6d8]&~4)|(sub_009cde0(n)?4:0);
    if(!sub_009f880(n)) s[0x654]|=128;
    if(state&(1ull<<48)) s[0x654]|=16;
    if(auto req=sub_02387d0(field7<void*>(n,0xf88))) {
        auto p=Unk_ProcessFromHandleNoMark(req->field_40,req->field_48);
        if(p && !sub_00ba700(n,location7(p))) s[0x655]|=1;
    }
}
