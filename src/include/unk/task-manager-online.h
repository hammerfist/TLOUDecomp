// TU 392. Reconstructed declarations by net7. [V] offsets from the state
// factories and virtual slots. [I] unsigned and pointer types at call sites.
#pragma once
#include "unk/game-net.h"
#include "unk/game-object.h"
#include "unk/ndlib-io.h"
#include "unk/assert.h"
#include "unk/msg.h"

void* operator new(size_t);
void operator delete(void*) noexcept;
void sub_0a7d550(void*) __asm__("_ZN7ProcessC2Ev");
void sub_0a7d4a0(void*) __asm__("_ZN19Unk_ProcessStateObjD2Ev");
void sub_08383b0(void*);
void sub_0838a40(Process*,Unk_Event*);
void sub_0656620(Unk_ProcessStateObj*,Unk_Event*);
void sub_0656330(Unk_ProcessStateObj*);
I32 sub_0654080(Process*,void*);
void sub_0655e00(Process*);
void sub_03c8da0();
void sub_03f37d0(void*);
void sub_03afca0();
void sub_03a5e30(void*);
float sub_03c1420(U32,float);
void sub_030ff20(void*);
void sub_03ca420(void*);
void sub_0c823c0(void*);
void sub_03d7930(bool);
U32 StringToStringId(const char*,bool);
extern Unk_ProcessHandle g_164a9c8;
extern U8 g_15c3822, g_15c2b39;
extern U32 g_15c2a94, g_15c2a98, g_1598058, g_1598074;
extern void* vt_14af8a8[];
extern Unk_TypeRecord g_1598080;

// [N] TaskManagerOnline and its states, from registration at 0x37a9c0.
// Explicit tables avoid inventing definitions for the inherited slots.
extern Unk_StateRecord g_1598110; // Active
extern void* vt_14afb10[];
extern Unk_StateRecord g_1598130; // EstablishConnection
extern void* vt_14afb58[];
extern Unk_StateRecord g_1598158; // LoadLevels
extern void* vt_14afba0[];
extern Unk_StateRecord g_1598178; // WaitReady
extern void* vt_14afbe8[];
extern Unk_StateRecord g_1598198; // Playing
extern void* vt_14afc30[];
extern Unk_StateRecord g_15981b8; // PreResetting
extern void* vt_14afc78[];
extern Unk_StateRecord g_15981d8; // Resetting
extern void* vt_14afcc0[];
extern Unk_StateRecord g_15981f8; // ResettingReady
extern void* vt_14afd08[];
extern Unk_StateRecord g_1598218; // ShowResults
extern void* vt_14afd50[];
extern Unk_StateRecord g_1598238; // ShowRoundResults
extern void* vt_14afd98[];
extern Unk_StateRecord g_1598260; // Leave
extern void* vt_14afde0[];

template<class T>
inline T& Unk_OnlineField(void* p, size_t offset)
{
    return *(T*)((U8*)p+offset);
}

inline void Unk_OnlineTransition(Process* owner,size_t slot)
{
    Unk_NetVSlot<void(*)(Process*)>(owner,slot)(owner);
}

inline Unk_ProcessStateObj* Unk_OnlineAlloc(size_t bytes,void** vt)
{
    void* p = ::operator new(bytes);
    *(void***)p = vt+2;
    return (Unk_ProcessStateObj*)p;
}

// The image stores the record after the state's own members.
inline Unk_ProcessStateObj* Unk_OnlineState(size_t bytes,void** vt,const Unk_StateRecord* rec)
{
    auto* p = Unk_OnlineAlloc(bytes,vt);
    p->m_pRecord = rec;
    return p;
}

inline float Unk_OnlineSaturate(float f)
{
    return f<=1.0f ? (f>=0.0f ? f : 0.0f) : 1.0f;
}

#include "unk/text.h"
extern "C" int sprintf(char*,const char*,...);
extern U8 g_151dc18,g_1598150,g_181a770[],g_15eed78[],g_15d1a00[];
extern I32 g_15c2b30;
extern float g_1598070;
Unk_NetPlayerTracker* sub_03f4190(void*,const char*,bool);
void sub_03fbe00(void*,I32,const I32*);
void sub_03d7620();
void sub_03f1970(void*,Process*);
void sub_04f6ae0(void*);
void sub_06490e0(int);
void ShowLevels(void*);
bool sub_03fd520(void*);
bool sub_03fd5c0(void*);
void sub_03cbd30(void*);
Character* GetPlayer(I32);
void sub_0380b20(Character*);
bool sub_03ec850(void*);
void sub_03d7a50(const U32*);
I32 sub_09a28e0(const I32*);
bool sub_03fb270();
U32 sub_03fb690(void* pMgr);
bool sub_03e3420(void*,void*,int);
void sub_03e3440();
void sub_03ee6c0(void*);
void sub_03f2ab0(void*,Process*);
bool sub_0bc0080();
bool sub_0376e40(Process*);
bool sub_0377300(Process*,bool*);

inline float Unk_OnlineFade(Process* p)
{
    float start = Unk_OnlineField<I32>(p,0xfc)/300.0f;
    float from = Unk_OnlineField<float>(p,0x100);
    float to = Unk_OnlineField<float>(p,0x104);
    float duration = Unk_OnlineSaturate(__builtin_fabsf(to-from));
    float now = Unk_OnlineField<I32>(g_156a480,0x58)/300.0f;
    float t = (now-start)/((start+duration)-start);
    t = t>0 ? t : 0;
    t = t<1 ? t : 1;
    return Unk_OnlineSaturate(to*t+from*(1-t));
}
inline I32 Unk_OnlineFrame()
{
    return Unk_OnlineField<I32>(g_15c2aa0,0x10);
}
inline void Unk_OnlinePrune()
{
    if (Unk_NetInfo4a8()!=2)
        return;
    Unk_NetSessionMemberList list;
    list.m_count = 0;
    g_151c030.sub_09a0cf0(&list,false);
    for (U32 i=0; i<list.m_count; ++i) {
        auto* member = list.m_members[i];
        if (!sub_03f4190(g_15d5d40,(const char*)member,false))
            g_151c030.sub_09a09b0(member->field_e8,false);
    }
}
inline void Unk_OnlineTrace(int kind)
{
    sub_0c84ff0(0x16,kind);
    sub_0c84ff0(0x16,0);
}
inline bool Unk_OnlineMissingPlayer()
{
    return !sub_03f4a70(g_15d5d40) ||
        Unk_OnlineField<U8>(sub_03f4a70(g_15d5d40),0x504);
}
inline void Unk_OnlineHide(Unk_ProcessStateObj* s)
{
    U8 value = 0;
    sub_0bc9f30((U8*)g_1524a70.field_48+0x85260,&value,150,s->m_pOwner,1.0f);
    U8 other = 0;
    sub_0bc9f30((U8*)g_1524a70.field_48+0x85261,&other,1,s->m_pOwner,1.0f);
}
inline void Unk_OnlineShow(Unk_ProcessStateObj* s)
{
    ShowLevels(g_15d5d40);
    sub_0bca9e0((U8*)g_1524a70.field_48+0x85260,s->m_pOwner);
    sub_0bca9e0((U8*)g_1524a70.field_48+0x85261,s->m_pOwner);
}
inline void Unk_OnlineRefresh()
{
    if (sub_0a75110(&g_159a120))
        sub_0a750c0(&g_159a120,0.3f);
}
inline void Unk_OnlineEnd(Unk_ProcessStateObj* s)
{
    g_151dc30.sub_099f420();
    Unk_OnlineTransition(s->m_pOwner,0x250);
}
#include "../../shared/corelib/system/platform/thread-ps4.h"
extern float g_15c2e44;
void sub_03e71a0();
Unk_NetPlayerTracker* sub_03f02f0(void*,Unk_NetPlayerTracker*);
void sub_03fb090(void*,void*);
void sub_0bca190(float*,const float*,U32,void*,float);
void sub_03ecb50();
void sub_0648930();
void sub_037a8b0(Unk_ProcessStateObj*,I32);
inline void Unk_OnlineSetFade(Process* p, float value)
{
    Unk_OnlineField<float>(p,0x100) = value;
    Unk_OnlineField<float>(p,0x104) = value;
    Unk_OnlineField<I32>(p,0xfc) = Unk_OnlineField<I32>(g_156a480,0x58);
}
inline I32 Unk_OnlineOwnerFrame(Unk_ProcessStateObj* s)
{
    return Unk_OnlineField<I32>(Unk_OnlineField<void*>(s->m_pOwner,0xb0),0x10);
}
inline void* Unk_OnlineStats(I32 i)
{
    return sub_03a6f50((U8*)g_15c1f80+(I64)i*0xf170);
}

extern U8 g_1519a60[],g_151c024,g_1598078;
extern Unk_JoypadVec2 g_1598060,g_1598068;
// Direct calls to out-of-line methods whose owning types are defined in other TUs.
void sub_00746f0(void*,bool) __asm__("_ZN17Unk_LoadingScreen10SetEnabledEb");
void sub_04115b0(NetInteractableManager*) __asm__("_ZN22NetInteractableManager6UpdateEv");
#include "unk/game-net-events-418.h"
void sub_0be03b0();
void sub_03f98d0(void*,Process*,U32,const I32*);
const void* LookupPointer(U32);
void sub_0c0c8e0(Unk_1a92210*,const Unk_NpId*,I32,I32,const char*);
void sub_03fafc0(void*);
void sub_03fadb0(void*);
void sub_03b7560();
void sub_03ee860(void*,Process*);
Process* sub_03f4a80(void*,U32);
U32 sub_03fb280(void*);
U32 sub_03f3420(void* pMgr);
void sub_03c6c00();

#include "unk/game-trophy.h"
#include "unk/save.h"
extern U8 g_1598258;
extern bool g_156942a;
void ProcessClanDay(void*,I32,I32);
void sub_03a4450();
void sub_0310640(void*);
void sub_0310ad0(void*,U32);
void sub_037c130(U32,const void*,U32);
void* sub_03cdaf0(void*,Unk_NetPlayerTracker*);
void* sub_03d0490(void*,Unk_NetPlayerTracker*);
I32 sub_0416760(void*,U32,U64,const U32*);
void sub_03c1610(float);
void sub_03c1950();
inline U32& Unk_OnlineCounter(I32 slot,size_t offset)
{
    return Unk_OnlineField<U32>(Unk_OnlineStats(slot),offset);
}
inline bool Unk_OnlineSessionFlag()
{
    return Unk_OnlineField<U8>(&g_151dc30,0x1af5)!=0;
}
inline void Unk_OnlineRestore(Process* p)
{
    U32 saved = g_1598074;
    Unk_OnlineCounter(0,0x1bcc) = saved;
    if (Unk_OnlineField<U8>(p,0xf9))
        ProcessClanDay(g_159b218,0,0);
}
inline U32 Unk_OnlineRank()
{
    U32 count = Unk_OnlineCounter(0,0x1e34);
    count += Unk_OnlineCounter(0,0x1e38);
    count += Unk_OnlineCounter(0,0x1e5c);
    return sub_032c590((I32)count/7,Unk_OnlineCounter(0,0x1e44));
}
inline void Unk_OnlineRatio(void* player,void* record)
{
    float numerator = (float)sub_03d06c0(record,0x5c494554)*100.0f;
    float denominator = (float)sub_03d06c0(record,0x230015b3);
    // cvttss2si returns integer indefinite on overflow or a non-finite quotient.
    float quotient = numerator / denominator;
    I32 ratio = quotient >= -2147483648.f && quotient < 2147483648.f
        ? (I32)quotient : (-2147483647-1);
    Unk_OnlineField<I32>(sub_03a6f50(player),0x1e58) = ratio;
}
inline void Unk_OnlineAddStat(void* player,void* record,U32 key,size_t offset)
{
    I32 value = sub_03d06c0(record,key);
    Unk_OnlineField<U32>(sub_03a6f50(player),offset) += value;
}
inline void Unk_OnlineModeStats(void* player,void* record,void* details)
{
    alignas(32) U32 data[16] = {};
    data[4] = Unk_OnlineRank();
    U16 mode = Unk_OnlineField<U16>(g_15c3b60,0x6c);
    if (mode==2 || mode==3 || mode==4) {
        size_t base = mode==2 ? 0x334 : 0x348;
        // The extra update for mode 4 is present at 0x379d37.
        if (mode==4)
            Unk_OnlineRatio(player,record);
        auto* stats = sub_03a6f50(player);
        U32 points = Unk_OnlineField<U32>(record,4);
        if (points>Unk_OnlineField<U32>(stats,base+8)) {
            Unk_OnlineField<U32>(sub_03a6f50(player),base+8) = points;
            points = Unk_OnlineField<U32>(record,4);
        }
        Unk_OnlineField<U32>(sub_03a6f50(player),base) += points;
        U32 elapsed = Unk_OnlineField<U32>(details,0x10);
        Unk_OnlineField<U32>(sub_03a6f50(player),base+4) += elapsed;
        Unk_OnlineRatio(player,record);
        Unk_OnlineAddStat(player,record,0x5c494554,base+12);
        Unk_OnlineAddStat(player,record,0x230015b3,base+16);
        if (mode==4) {
            Unk_OnlineAddStat(player,record,0x51687988,0x688);
            Unk_OnlineAddStat(player,record,0x12607874,0x68c);
            Unk_OnlineAddStat(player,record,0xc422be39,0x690);
            Unk_OnlineAddStat(player,record,0x92d1de09,0x694);
            for (int i=0; i<4; ++i)
                data[6+i] = Unk_OnlineField<U32>(sub_03a6f50(player),0x688+i*4);
        }
        data[0] = Unk_OnlineField<U32>(sub_03a6f50(player),base+8);
        data[1] = Unk_OnlineField<U32>(sub_03a6f50(player),base+4);
        data[2] = Unk_OnlineField<U32>(sub_03a6f50(player),base+12);
        data[3] = Unk_OnlineField<U32>(sub_03a6f50(player),base+16);
        float total = (float)Unk_OnlineField<I32>(sub_03a6f50(player),base);
        float seconds = (float)Unk_OnlineField<I32>(sub_03a6f50(player),base+4);
        // Original converts the quotient directly, with no guard for zero.
        U64 score = (U64)((total/(seconds/60.0f))*100.0f);
        sub_0416760(g_15debb0,mode==2 ? 0x57e : mode==3 ? 0x57c : 0x57f,score,data);
    }
    __builtin_memset(data,0,sizeof(data));
    U32 value = Unk_OnlineField<U32>(sub_03a6f50(player),0x1be0);
    data[4] = Unk_OnlineRank();
    sub_0416760(g_15debb0,0x57d,value,data);
}
