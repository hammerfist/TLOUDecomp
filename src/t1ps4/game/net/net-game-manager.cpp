// t1ps4/src/game/net/net-game-manager.cpp
// TU 424, 0x3eb170..0x400281, 273 functions. Reconstructed by netlead.
// Path from the team bound assertions in GetRespawnPool and SetRespawnPool.
#include "unk/net-game-manager.h"

using namespace Unk_Mgr;

// @func 0x003eb170
void sub_03eb170(void* mgr) { sub_03ff880(mgr); }

// @func 0x003eb180
int sub_03eb180() { return 71; }

// Q14: Use the rule record stride for the validated table index.
static U8* selectedRule(void* mgr)
{
    using Rule = U8[0x78];
    const auto* list = (const Table*)LookupPointerOrDefault(0x3b9a067d, nullptr);
    if (!list) return nullptr;
    const I32 index = field<I16>(mgr, 0x5740);
    if (index < 0 || index >= list->count) return nullptr;
    return reinterpret_cast<Rule*>(list->entries)[index];
}

// Q14: Read the selected rule at +0x0c, using zero if the lookup failed.
static U32 ruleField0c(const U8* entry)
{
    return entry ? field<U32>(entry, 12) : 0;
}

// @func 0x003eb200
bool sub_03eb200(void* mgr)
{
    auto* entry = selectedRule(mgr);
    return !entry || field<U32>(entry,12)<2;
}

// @func 0x003eb400
const void* sub_03eb400(U32 id)
{
    auto* config = field<U8*>(LookupPointer(0x9353ed16),0x58);
    for (auto* p=field<U8*>(config,0x168); p; p=field<U8*>(p,0xf0))
        if (field<U32>(p,0)==id)
            return p;
    return nullptr;
}

// @func 0x003eb450
void sub_03eb450(void* p)
{
    field<U32>(p,0) = 0;
    field<U32>(p,0x48) = 0;
    field<U64>(p,0x50) = 0;
    field<U32>(p,0x58) = 0;
    field<U32>(p,0x60) = 0;
    memset((U8*)p+0x10,0,0x37);
}

// @func 0x003eb490
void sub_03eb490(void* p)
{
    field<U64>(p,0) = 0;
    field<U32>(p,8) = 0;
    field<I32>(p,0x10) = -1;
    field<U32>(p,0x14) = 0;
    field<U32>(p,0x18) = 0;
    field<U64>(p,0x7c) = 0;
    field<I32>(p,0x84) = -1;
    memset((U8*)p+0x1c,0,0x60);
}

// @func 0x003eb5a0
void sub_03eb5a0(void* p,U32 id,U32 value)
{
    U32* ids=&field<U32>(p,0x1c);
    U32* values=&field<U32>(p,0x4c);
    for (int i=0; i<3; ++i) {
        if (ids[i]==id) {
            values[i] += value;
            return;
        }
        if (!ids[i]) {
            ids[i] = id;
            values[i] = value;
            return;
        }
    }
}

// @func 0x003eb600
U32 sub_03eb600(void* p,U32 id)
{
    const U32* ids=&field<U32>(p,0x1c);
    const U32* values=&field<U32>(p,0x4c);
    for (int i=0; i<3; ++i)
        if (ids[i]==id)
            return values[i];
    return 0;
}

// @func 0x003eb630
void sub_03eb630(void* p)
{
    field<U32>(p,0) = 100;
    field<U32>(p,4) = 60;
    field<U32>(p,8) = 1;
    field<U8>(p,12) = 0;
    field<U8>(p,13) = 2;
    field<U8>(p,14) = 0;
    field<U32>(p,16) = 0;
}

// @func 0x003eb660
void sub_03eb660(void* p)
{
    for (int i=0; i<12; i+=4)
        field<U32>(p,i) = sub_0c84060(field<U32>(p,i));
    field<U8>(p,12) = sub_0c84060(field<U8>(p,12))!=0;
    field<U8>(p,14) = sub_0c84060(field<U8>(p,14))!=0;
    field<U32>(p,16) = sub_0c84060(field<U32>(p,16));
}

// @func 0x003ec900
Unk_NetPlayerTracker* sub_03ec900(void* mgr,U32 i)
{
    // The index is widened before the multiply (imul rcx, rcx, 0xad0), unlike tracker().
    return Unk_NetIsNetGame() && i<8 ? (Unk_NetPlayerTracker*)((U8*)mgr+0x60+U64(i)*0xad0) : nullptr;
}

// @func 0x003ecb50
void sub_03ecb50() {} // single ret

// @func 0x003ecbf0
void sub_03ecbf0()
{
    if (field<U32>(sub_09b0ec0(g_1524a70.field_00),0x1cc)&8)
        sub_03ecc20();
}

// @func 0x003ed940
U32 sub_03ed940(void* mgr)
{
    auto* entry = selectedRule(mgr);
    return entry ? field<U32>(entry,12) : 0;
}

// @func 0x003ed990
bool sub_03ed990(void* mgr) { return sub_03f4b10(mgr)!=nullptr; }

// @func 0x003edb40
I32* sub_03edb40(I32* out,void* mgr)
{
    *out = field<U32>(g_156a480,0x250)-field<U32>(mgr,0x5754);
    return out;
}

// @func 0x003edd60
I32 sub_03edd60(void* mgr) { return topStat(mgr,0x23fc); }

// @func 0x003eddb0
I32 sub_03eddb0(void* mgr)
{
    I32 value = field<I32>(g_151f734,0xd0);
    return value<0 ? field<I32>(mgr,0x59e0) : value;
}

// @func 0x003eddd0
I32 sub_03eddd0(void* mgr)
{
    I32 value = field<I32>(mgr,0x59fc);
    return value<0 ? field<I32>(mgr,0x59e4) : value;
}

// @func 0x003ee1f0
I32 sub_03ee1f0(void* mgr)
{
    I32 n = field<I32>(mgr,0x59e8);
    return n<8 ? n : 7;
}

// @func 0x003ee210
I32 sub_03ee210(void* mgr) { return topStat(mgr,0x2404); }

// @func 0x003ee260
void* sub_03ee260(void* mgr) { return rules(mgr); }

// @func 0x003ee4f0
Unk_NetPlayerTracker* sub_03ee4f0(void* mgr,U32 i)
{
    // The index is widened before the multiply (imul rcx, rcx, 0xad0), unlike tracker().
    return Unk_NetIsNetGame() && i<8 ? (Unk_NetPlayerTracker*)((U8*)mgr+0x60+U64(i)*0xad0) : nullptr;
}

// @func 0x003ee650
const U32* sub_03ee650(void*,U32 id)
{
    const auto* list = (const Table*)LookupPointer(0x0dec97a4);
    for (I32 i=0; i<list->count; ++i) {
        auto* p = (U32*)(list->entries+i*0x80);
        if (*p==id)
            return p;
    }
    return nullptr;
}

// @func 0x003ee6b0
U32 sub_03ee6b0(void* p) { return field<U32>(p,0x24); }

// @func 0x003eede0
I32* sub_03eede0(I32* out)
{
    *out = field<U32>(g_156a480,0x250)-field<U32>(g_15dee08,0x34);
    return out;
}

// @func 0x003ef9d0
int sub_03ef9d0() { return (ruleField0c(selectedRule(g_15d5d40))&~1u)==2 ? 1 : 500; }

// @func 0x003efa30
int sub_03efa30() { return (ruleField0c(selectedRule(g_15d5d40))&~1u)==2 ? 5 : 1000; }

// @func 0x003f0420
bool sub_03f0420(void*)
{
    // Q14: read both network conditions once the global guard permits the query.
    if (g_151dc18)
        return false;
    const bool mode = Unk_NetInfo4a8() == 1;
    const bool flag = g_151f734[0xc9] != 0;
    return mode || flag;
}

// @func 0x003f0460
bool sub_03f0460(void*,U32 team) { return team<2; }

// @func 0x003f0470
I32 sub_03f0470(void* mgr)
{
    return ruleField0c(selectedRule(mgr))>1 ? 99 : field<I32>(mgr,0x59d8);
}

// @func 0x003f04d0
U32 GetRespawnPool(void* mgr,U32 team)
{
    RECON_ASSERT(team<2,"team >= 0 && team < NetInfo::kMaxNetTeams",GAME_MGR_FILE,"GetRespawnPool",0x59f);
    return (&field<U32>(mgr,0x59f4))[(I64)(I32)team];   // movsxd: team read as signed
}

// @func 0x003f0530
void SetRespawnPool(void* mgr,I32 team,I32 pool)
{
    RECON_ASSERT((U32)team<2,"team >= 0 && team < NetInfo::kMaxNetTeams",GAME_MGR_FILE,"SetRespawnPool",0x5a5);
    (&field<I32>(mgr,0x59f4))[team] = pool;
}

// @func 0x003f0590
void sub_03f0590(void* mgr,I32 value) { field<I32>(mgr,0x59fc) = value; }

// @func 0x003f1500
int sub_03f1500(const void* a,const void* b)
{
    U32 offsets[] = {0x208,0x20c,0x200};
    for (int i=0; i<3; ++i) {
        U32 left = field<U32>(a,offsets[i]), right = field<U32>(b,offsets[i]);
        if (left!=right)
            return left>right ? -1 : 1;
    }
    return (size_t)a<(size_t)b ? -1 : 1;
}

// @func 0x003f1e80
void sub_03f1e80(void* mgr) { memset((U8*)mgr+0x6a70,0,20); }

// @func 0x003f1ea0
void sub_03f1ea0(void* mgr) { memset((U8*)mgr+0x5a00,0,32); }

// @func 0x003f2910
void sub_03f2910(void* mgr,U16 id)
{
    for (int i=0x5748; i>0x5742; i-=2)
        field<U16>(mgr,i) = field<U16>(mgr,i-2);
    field<U16>(mgr,0x5742) = id;
    sub_03e71a0();
}

// @func 0x003f3420
U32 sub_03f3420(void* mgr)
{
    auto* p = sub_03f9400(mgr);
    return p ? field<U32>(p,0x1c) : 0;
}

// @func 0x003f3440
bool sub_03f3440(Process* p,void* value)
{
    if (auto* obj = sub_07dbfd0(p))
        sub_07e6440(obj,(U64)value);
    return true;
}

// @func 0x003f3470
void sub_03f3470()
{
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_c0,sub_03fdb10,nullptr);
}

// @func 0x003f3490
void sub_03f3490(U8* sequence)
{
    *sequence = ((*sequence>>4)+1)<<4;
    logEvent();
}

// @func 0x003f3780
bool sub_03f3780(void*) { return sub_09a0b70(&g_151dc30); }

// @func 0x003f3790
void sub_03f3790(void* mgr,int index)
{
    // The signed index scales in 64 bits here (movsxd; imul), unlike tracker()'s U32 index.
    auto* t = (Unk_NetPlayerTracker*)((U8*)mgr+0x60+index*0xad0);
    sub_0381680(t);
    field<I32>(t,0x500) = index;
}

// @func 0x003f42e0
Unk_NetPlayerTracker* sub_03f42e0(void* mgr,Process* p)
{
    Process* actor = p ? sub_049c990(p) : nullptr;
    return actor ? (&field<Unk_NetPlayerTracker*>(mgr,0x48))[field<U32>(actor,0x27d4)] : nullptr;
}

// @func 0x003f4a70
Unk_NetPlayerTracker* sub_03f4a70(void* mgr)
{
    return field<Unk_NetPlayerTracker*>(mgr,0x58);
}

// @func 0x003f5270
U32 sub_03f5270(void* mgr,U32 id)
{
    for (U32 i=0; i<5; ++i)
        if (field<U32>(mgr,0x6a70+i*4)==id)
            return i;
    return 5;
}

// @func 0x003f5bc0
I32 sub_03f5bc0(void*,void*,void*,I32 index,I32 current,const I32* values,bool flag)
{
    if (index==-1)
        return 0;
    // Q14: Match the branch order at the return.
    if (index==current || flag) return values[2];
    return values[3];
}

// @func 0x003f6960
void sub_03f6960(U8* mgr)
{
    memmove(mgr+0x6a70,mgr+0x6a74,16);
    memmove(mgr+0x6a84,mgr+0x6a88,16);
}

// @func 0x003f6c80
void sub_03f6c80(U8* mgr) { memset(mgr+0x6aa0,0,0x300); }
// @func 0x003f6ca0
void sub_03f6ca0(U8* mgr,void* out) { memcpy(out,mgr+0x6aa0,0x300); }
// @func 0x003f6cc0
void sub_03f6cc0(U8* mgr,const void* in) { memcpy(mgr+0x6aa0,in,0x300); }
// @func 0x003f6ce0
void sub_03f6ce0(void* mgr) { field<U64>(mgr,0x6da0)=0; }
// @func 0x003f6cf0
void sub_03f6cf0(void* mgr,void* out) { memcpy(out,(U8*)mgr+0x6da0,8); }
// @func 0x003f6d00
void sub_03f6d00(void* mgr,const void* in) { memcpy((U8*)mgr+0x6da0,in,8); }

// @func 0x003f6d10
void sub_03f6d10(void* mgr,I32 wait,I32 team)
{
    RECON_ASSERT((U32)team<2,"team < NetInfo::kMaxNetTeams && team >= 0",GAME_MGR_FILE,"SetScriptMinRespawnWaitTime",0xc48);
    (&field<I32>(mgr,0x6da0))[team]=wait;
}

// @func 0x003f6d80
bool sub_03f6d80(void* mgr,I32 team)
{
    RECON_ASSERT((U32)team<2,"team < NetInfo::kMaxNetTeams && team >= 0",GAME_MGR_FILE,"IsWipeRespawnDisabled",0xc53);
    return (&field<bool>(mgr,0x6da8))[team];
}

// @func 0x003f6de0
void sub_03f6de0(void* mgr,bool disable,I32 team)
{
    RECON_ASSERT((U32)team<2,"team < NetInfo::kMaxNetTeams && team >= 0",GAME_MGR_FILE,"SetDisableWipeRespawn",0xc59);
    (&field<bool>(mgr,0x6da8))[team]=disable;
}
// @func 0x003f6d70
void sub_03f6d70(void* mgr) { field<U16>(mgr,0x6da8)=0; }
// @func 0x003f6e40
void sub_03f6e40(void* mgr,U16* out) { *out=field<U16>(mgr,0x6da8); }
// @func 0x003f6e50
void sub_03f6e50(void* mgr,const U16* in) { field<U16>(mgr,0x6da8)=*in; }

// @func 0x003f6e60
bool sub_03f6e60(void* obj)
{
    return (*(bool(***)(void*))obj)[5](obj);
}

// @func 0x003f6e70
void sub_03f6e70(void* mgr,void* event) { sub_03f6e80(mgr,event,~0u); }

// @func 0x003f7660
void sub_03f7660(void* mgr,void* event)
{
    if (auto* host=field<void*>(mgr,0x58))
        sub_03f72e0(mgr,event,(**(U32(***)(void*))host)(host));
    else {
        sub_0c84610(6);
        sub_0c84a70("NetGameManager::SendNetEventToHost - we don't have a host\n");
    }
}

// @func 0x003f76b0
void sub_03f76b0(void* obj,Process* event)
{
    if ((**(bool(***)(void*))obj)(obj))
        sub_0427930(event);
}

// @func 0x003f82c0
bool sub_03f82c0(void*,Unk_NetPlayerTracker* a,Unk_NetPlayerTracker* b)
{
    return a==b || (a && b && field<U32>(a,0x214)==field<U32>(b,0x214));
}

// @func 0x003f82f0
void sub_03f82f0(void* mgr,Unk_MgrEntry entry)
{
    U32& count=field<U32>(mgr,0x663c);
    // The branch at 0x3f82fc skips the write when count is below 128.
    if (count>=128) {
        size_t index=count++;
        field<Unk_MgrEntry>(mgr,0x5c3c+20*index)=entry;
    }
}

// @func 0x003f8340
void sub_03f8340(void* mgr)
{
    if (field<I32>(mgr,0x57a8)!=3)
        return;
    auto* list=sub_03f8390(mgr);
    if (!list)
        return;
    if (list->entries+128ll*field<I32>(mgr,0x575c))
        sub_0a7f5c0(field<Unk_ProcessHandleRec*>(mgr,0x5798),field<U32>(mgr,0x57a0));
}

// @func 0x003f8cd0
void sub_03f8cd0(void* mgr,I32 a,I32 b)
{
    field<I32>(mgr,0x5758)=a;
    field<I32>(mgr,0x575c)=b;
}

// @func 0x003f8ce0
void sub_03f8ce0(void* mgr,I32 state)
{
    field<I32>(mgr,0x5788)=field<I32>(mgr,0x5784);
    field<I32>(mgr,0x5784)=state;
}

// @func 0x003f8dc0
I32 sub_03f8dc0(void* mgr)
{
    auto* entry = selectedRule(mgr);
    return entry && field<U32>(entry,12)>1 ? 2 : field<U8>(mgr,0x59ed);
}

// @func 0x003f8e20
void sub_03f8e20(void* mgr,I32 p,U8 slot,I32 a,I32 b)
{
    sub_03d0290(g_15c3b60+0x68,p,slot,a);
    sub_04f9960(g_15eed78,slot);
    field<I32>(mgr,0x5a30)=0;
    field<I32>(mgr,0x5790)=b;
    field<I32>(mgr,0x574c)=a;
}

// @func 0x003f94f0
I32 sub_03f94f0(void* mgr,void* out)
{
    memcpy(out,(U8*)mgr+0x5768,28);
    return field<I32>(mgr,0x5760);
}

// @func 0x003f9510
void sub_03f9510(void* mgr,I32 id,const void* in)
{
    memcpy((U8*)mgr+0x5768,in,28);
    field<I32>(mgr,0x5760)=id;
}

// @func 0x003f9530
void sub_03f9530(void* mgr)
{
    sub_0a307a0(&g_1568970,nullptr);
    sub_0a30870(&g_1568970,0);
    // Q14: Read the two consecutive settings together before invoking the network callback.
    const U64 pair = field<U64>(mgr, 0x5758);
    sub_03d9650(static_cast<U32>(pair), static_cast<U32>(pair >> 32), field<U32>(mgr, 0x5764), 5);
}

// @func 0x003f9580
void sub_03f9580(void* mgr)
{
    sub_0a307a0(&g_1568970,nullptr);
    sub_0a30870(&g_1568970,0);
    // Q14: Read the two consecutive settings together before invoking the network callback.
    const U64 pair = field<U64>(mgr, 0x5758);
    sub_03d9650(static_cast<U32>(pair), static_cast<U32>(pair >> 32), field<U32>(mgr, 0x5764), 6);
}

// @func 0x003fa0c0
void sub_03fa0c0(void* p)
{
    field<U32>(p,0x400)=0;
    field<U32>(p,0x708)=0;
}

// @func 0x003fafc0
void sub_03fafc0(void* p)
{
    field<U32>(p,0x24)=0;
    sub_0af3300(&g_181dd64);
}

// @func 0x003fb080
bool sub_03fb080(void* mgr) { return field<I32>(mgr,0x57a8)!=0; }
// @func 0x003fb210
const Table* sub_03fb210() { return (const Table*)LookupPointerOrDefault(0x3b9a067d,nullptr); }

// @func 0x003fb220
const Unk_NetGameEntry* sub_03fb220(void*,I32 id)
{
    auto* list=sub_03fb210();
    I16 index=(I16)id;
    return index>=0 && list && index<list->count ? (const Unk_NetGameEntry*)(list->entries+I64(index)*0x78) : nullptr;
}

// @func 0x003fb270
bool sub_03fb270() { return true; }

// @func 0x003fb380
I32 sub_03fb380(void*)
{
    if (field<U8>(g_156a488,0x34c5))
        return 0xb70ed28;
    return field<I32>(sub_03a6f50(g_15c1f80),0x2f8);
}

// @func 0x003fb690
U32 sub_03fb690(void* mgr)
{
    auto* entry=field<U32>(g_15dee08,0x4a8)==1 ? sub_03f9400(mgr) : nullptr;
    return entry ? field<U32>(entry,0x58) : 0;
}

// File-local view of the five bytes at +0x58 of a stage record.
struct Unk_StageRefView { U64 pad_00[11]; U32 field_58; U8 field_5c; };

// @func 0x003fb6c0
bool sub_03fb6c0(void* mgr)
{
    auto* entry=(const Unk_StageRefView*)(field<U32>(g_15dee08,0x4a8)==1 ? sub_03f9400(mgr) : nullptr);
    return !entry || (!entry->field_58 && !entry->field_5c);
}

// @func 0x003fb8a0
I32 sub_03fb8a0(void*,U32 id)
{
    auto* list=sub_03fb210();
    for (I32 i=0;i<list->count;++i)
        if (field<U32>(list->entries,i*0x78)==id)
            return (I16)i;
    return -1;
}

// @func 0x003fbdd0
bool sub_03fbdd0(void* mgr)
{
    // Q14: Check the manager state before looking up the current entry.
    if (field<U32>(mgr, 0x57ac) != 3) return false;
    auto* t = field<void*>(g_15d5d40, 0x48);
    if (t && field<U32>(t, 0x214) == field<U32>(mgr, 0x5750)) return true;
    return false;
}

// @func 0x003fbe00
void sub_03fbe00(void* mgr,I32 state,const I32* data)
{
    field<I32>(mgr,0x57ac)=state;
    field<U32>(mgr,0x57b4)=*data;
    field<U32>(mgr,0x57b8)=field<U32>(g_156a480,0x130);
}

// @func 0x003fbe50
bool sub_03fbe50()
{
    auto* p=sub_03f9400(g_15d5d40);
    return p && field<U32>(p,0x40) && field<I32>(p,0x44)!=-1 && field<I32>(g_15dee08,0x4a8)==1;
}

// @func 0x003fbe90
I32 sub_03fbe90()
{
    auto* p=sub_03f9400(g_15d5d40);
    return p && field<I32>(g_15dee08,0x4a8)==1 ? field<I32>(p,0x44) : -1;
}

// @func 0x003fbe30
bool sub_03fbe30(void* mgr)
{
    auto* p=sub_03f9400(mgr);
    return p && field<U32>(p,0x24)!=0;
}

// @func 0x003fbed0
bool sub_03fbed0(void* mgr)
{
    auto* p=sub_03f9400(mgr);
    if (p && field<U32>(p,0x24)==0)
        return true;
    return false;
}

// @func 0x003fbef0
U32 sub_03fbef0(void* mgr)
{
    auto* p=sub_03f9400(mgr);
    return p ? field<U32>(p,0x18) : 0;
}

// @func 0x003fbf10
U32 sub_03fbf10(void* mgr)
{
    auto* p=sub_03f9400(mgr);
    return p ? field<U32>(p,0x20) : 0;
}

// @func 0x003fc320
const void* sub_03fc320(void*,U32 id)
{
    auto* list=(const Table*)LookupPointer(0x829f99c6);
    if (list)
        for (I32 i=0;i<list->count;++i)
            if (field<U32>(list->entries,i*0x20)==id)
                return list->entries+i*0x20;
    return nullptr;
}

// @func 0x003fc630
const void* sub_03fc630(void*,const void* p)
{
    if (!p)
        return nullptr;
    if (auto* ptr=field<const void*>(p,0x38))
        return ptr;
    switch (field<U32>(p,12)) {
    case 0: return LookupPointer(0xba92e9ef);
    case 1: return LookupPointer(0x6b5bc3da);
    case 2: return LookupPointer(0x92f97080);
    case 3: return LookupPointer(0x9a88b13d);
    case 4: return LookupPointer(0x8b8dc308);
    default: return nullptr;
    }
}

// @func 0x003fc690
U32 sub_03fc690(U32 color,bool swap)
{
    return swap ? (color&0xff00ff00)|((color>>16)&255)|((color&255)<<16) : color;
}

// @func 0x003fce00
const void* sub_03fce00(void*,I32 i)
{
    auto* list=(const Table*)LookupPointer(0x5a4731d2);
    // Q14: Compute the byte offset at pointer width.
    return i>=0 && list && i<list->count ? list->entries+size_t(i)*0x28 : nullptr;
}

// @func 0x003fd4e0
void sub_03fd4e0(void*,Unk_NetPlayerTracker* player)
{
    if ((*(bool(***)(void*,int))player)[4](player,0))
        sub_03fd190(sub_0383e90(player));
}

// @func 0x003fdb10
bool sub_03fdb10(Process* p,void*)
{
    auto type=field<U32>(p,0x30);
    if (type==0x1caece01 || type==0x67686fa7 || type==0x5db3d1a5)
        sub_0a7f5b0(p);
    return true;
}

// The original body is a single ret.
// @func 0x003fdd00
void sub_03fdd00() {}

// @func 0x003fdd10
void sub_03fdd10(void* mgr,void* object)
{
    for (int i=0;i<32;++i) {
        auto& id=field<U32>(mgr,0x5a38+16*i);
        if (id==field<U32>(object,0x74)) {
            id=0;
            field<U64>(mgr,0x5a40+16*i)=0;
        }
    }
}

// @func 0x003fdd50
void sub_03fdd50(void* mgr,void* object,U64 value)
{
    struct Slot { U32 id; U64 value; };
    auto* slots=&field<Slot>(mgr,0x5a38);
    for (U64 i=0;i<32;++i) {
        auto& id=slots[i].id;
        if (!id) {
            id=field<U32>(object,0x74);
            field<U64>(mgr,0x5a40+16*i)=value;
            return;
        }
    }
}

// @func 0x003fe0b0
bool sub_03fe0b0(void* mgr,Process* p)
{
    if (!g_15dee08[0x32])
        return true;
    sub_03f4800(mgr,p);
    return false;
}

// @func 0x003fe0d0
bool sub_03fe0d0() { return true; }

// @func 0x003fe9f0
void sub_03fe9f0(void* p)
{
    if (!g_151f734[0xcd])
        return;
    auto& count=field<I32>(p,0x30);
    if (count==1) {
        sub_0be0370(1);
        sub_0be01c0();
        count=0;
    } else if (count>0)
        --count;
}

// @func 0x003fec50
void sub_03fec50(U8* sequence)
{
    *sequence=(*sequence&15)==15 ? 0 : *sequence+1;
    logEvent();
}

// @func 0x003feeb0
I32 sub_03feeb0(void* mgr)
{
    auto* entry = selectedRule(mgr);
    return entry && field<I32>(entry,12)==1 ? 1 : field<I32>(mgr,0x59f0);
}

// @func 0x003ff1a0
const void* sub_03ff1a0() { return LookupPointer(0x921da350); }
// @func 0x003ff280
const void* sub_03ff280() { return LookupPointer(0x944450e3); }

// @func 0x003ff790
Unk_NetPlayerTracker* sub_03ff790(void* mgr,const char* name,bool flag)
{
    return sub_03f4190(mgr,name,flag);
}

// @func 0x003ff830
void* sub_03ff830(void* mgr) { return field<void*>(mgr,0x58); }
// @func 0x003ff840
bool sub_03ff840(void* mgr) { return field<U32>(mgr,0x57a8)==3; }
// @func 0x003ff850
bool sub_03ff850(void* mgr) { return (field<U32>(mgr,0x57a8)|1)==5; }
// @func 0x003ff860
int sub_03ff860() { return 0; }
// @func 0x003ff870
int sub_03ff870() { return 0; }

// @func 0x003eb190
bool sub_03eb190()
{
    return g_15dee08[0x32] && ruleField0c(selectedRule(g_15d5d40))>1;
}

// @func 0x003eb250
U32 sub_03eb250(void*,U32 id)
{
    for (U32 i=0;i<5;++i)
        if (g_15d5cf0[i]==id)
            return i;
    auto* map=(const Table*)sub_06bef70();
    for (I32 i=0;i<map->count;++i)
        if (field<U32>(map->entries,4*i)==id)
            return i+5;
    auto* items=(const Table*)sub_0459fc0();
    for (I32 i=0;i<items->count;++i)
        if (field<U32>(items->entries,0x58*i)==id)
            return i+map->count+5;
    return 0;
}

// @func 0x003eb320
U32 sub_03eb320(void*,U32 index)
{
    auto* items=(const Table*)sub_0459fc0();
    auto* map=(const Table*)sub_06bef70();
    RECON_ASSERT(index<5u+map->count+items->count,"index < s_numWeaponTable + pMap->m_count + pItems->m_count",GAME_MGR_FILE,"GetWeaponIdByStatIndex",0xa6);
    RECON_ASSERT(5u+map->count<80,"s_numWeaponTable + pMap->m_count < kMaxWeapons",GAME_MGR_FILE,"GetWeaponIdByStatIndex",0xa7);
    if (index<5)
        return g_15d5cf0[index];
    index-=5;
    if (index<(U32)map->count)
        return field<U32>(map->entries,4ull*index);
    return field<U32>(items->entries,0x58ull*(index-map->count));
}

// @func 0x003eb4e0
void sub_03eb4e0(void* out,Process* obj,I32 id)
{
    field<U64>(out,0)=obj ? field<U64>(obj,0x78) : 0;
    field<U32>(out,8)=obj ? field<U32>(obj,0x8c) : 0;
    auto& team=field<I32>(out,0x10);
    team=-1;
    field<I32>(out,0x14)=id;
    memset((U8*)out+0x18,0,0x6c);
    field<I32>(out,0x84)=-1;
    field<U64>(out,0x88)=0;
    // The original requires a live object at the faction test.
    if (field<U8>(obj,0x178)==sub_0062b10())
        team=0;
    else if (field<U8>(obj,0x178)==sub_0062b20())
        team=1;
}

// @func 0x003ec790
void sub_03ec790(void* mgr)
{
    memset((U8*)mgr+0x48,0,24);
    for (int i=0;i<8;++i)
        sub_0381680(tracker(mgr,i));
    if (field<bool>(mgr,0x5728)) {
        sub_0c7d370(field<void*>(mgr,0x56e8),"",0,"");
        field<I32>(mgr,0x5724)=0;
        field<bool>(mgr,0x5728)=false;
        memset((U8*)mgr+0x56e8,0,16);
    }
}

// @func 0x003ec850
bool sub_03ec850(void* mgr)
{
    if (!(**(bool(***)(void*))mgr)(mgr))
        return false;
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(mgr,i);
        if (!field<U8>(t,0x510) && field<U8>(t,0xe0) && !field<U8>(t,0x504)
            && !field<U8>(t,0x50d) && !field<U8>(t,0x1e8)
            && !(*(bool(***)(void*))t)[3](t))
            return false;
    }
    return true;
}

// @func 0x003ecb60
Unk_NetPlayerTracker* sub_03ecb60(void* mgr,I32 screen)
{
    RECON_ASSERT(screen>=0,"screenIndex > -1",GAME_MGR_FILE,"GetMeNetPlayerTracker",0x8be);
    RECON_ASSERT(screen<2,"screenIndex < 2",GAME_MGR_FILE,"GetMeNetPlayerTracker",0x8bf);
    return (&field<Unk_NetPlayerTracker*>(mgr,0x48))[screen];
}

// @func 0x003ecc20
void sub_03ecc20()
{
    I32 start=field<I32>(sub_03a6f50(g_15c1f80),0x1ea4);
    if (!start)
        return;
    I32 elapsed=(I32)difftime(sub_09a27e0(0),start);
    if (elapsed>=2) {
        I32 remaining=field<I32>(sub_03a6f50(g_15c1f80),0x1ea8)-elapsed;
        field<I32>(sub_03a6f50(g_15c1f80),0x1ea8)=remaining;
        auto* data=g_15c1f80;
        I32 now=(I32)sub_09a27e0(0);
        field<I32>(sub_03a6f50(data),0x1ea4)=now;
    }
}

// @func 0x003eda90
I32* sub_03eda90(void* mgr) { return (I32*)sub_03fc630(mgr,selectedRule(mgr)); }

// @func 0x003ee150
I32 sub_03ee150(void* mgr,I32 team)
{
    I32 count=0;
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(mgr,i);
        if (active(t) && field<I32>(t,0x214)==team && !sub_0384e30(t))
            ++count;
    }
    return count+(&field<I32>(mgr,0x59f4))[(I64)team];
}

// @func 0x003ee3a0
I32 sub_03ee3a0(void* mgr,U8 flag)
{
    if (g_151f734[0x90])
        return 1;
    return sub_03ed940(mgr)-3u<2 ? 2 : 1+flag;
}

// @func 0x003ee440
I32 sub_03ee440(void* mgr)
{
    I32 type=sub_03ed940(mgr);
    auto* list=(const Table*)LookupPointerOrDefault(0xf985c7b6,nullptr);
    if (list && list->count>type)
        return field<I32>(list->entries,type*40+12);
    memset(g_15d5d08,0,40);
    return 0;
}

// @func 0x003eed70
I32* sub_03eed70(I32* out,void* mgr)
{
    *out=selectedRule(mgr) ? (I32)(sub_03eddd0(mgr)*300.f) : 0;
    return out;
}

// @func 0x003f05a0
bool sub_03f05a0(void* mgr)
{
    auto* entry=selectedRule(mgr);
    if (!entry || field<I32>(entry,0x18)<0)
        return false;
    I32 total=sub_03eddd0(mgr);
    I32 frames;
    sub_03edb40(&frames,mgr);
    return total-(I32)(frames/300.f)<field<I32>(entry,0x18);
}

// @func 0x003f2950
void* sub_03f2950(void* mgr)
{
    auto* list=sub_03f8390(mgr);
    RECON_ASSERT(list,"pSubtasks",GAME_MGR_FILE,"GetCurrentNetSubtask",0xed6);
    if (!list)
        return nullptr;
    auto& index=field<I32>(mgr,0x575c);
    RECON_ASSERT(index>=0 && index<list->count,"m_subtaskIndex >= 0 && m_subtaskIndex < pSubtasks->m_count",GAME_MGR_FILE,"GetCurrentNetSubtask",0xeda);
    return index>=0 && index<list->count ? list->entries+ptrdiff_t(index)*128 : nullptr;   // index widened first [V 0x3f29bc]
}

// @func 0x003f2a10
void* sub_03f2a10(void* mgr,void* p)
{
    for (U32 i=sub_03f8dc0(mgr);i>=1 && i<=4;--i)
        if (auto* ptr=field<void*>(p,0x50+8*i))
            return ptr;
    return field<void*>(p,0x60);
}

// @func 0x003f36f0
void sub_03f36f0(void* p,U32 member)
{
    for (I32 i=0;i<field<I32>(p,0x400);++i) {
        auto* row=(U32*)p+i*4;
        if (row[3]==0)
            sub_03d9ba0(member,row[0],row[1],row[2],nullptr);
        else if (row[3]==1)
            sub_03d9d40(member,row[0]);
    }
}

// @func 0x003f37d0
void sub_03f37d0(void* mgr)
{
    logEvent();
    for (int i=0;i<8;++i)
        sub_03819c0(tracker(mgr,i));
    sub_0380af0(0);
    sub_0380af0(1);
}

// @func 0x003f4a80
Process* sub_03f4a80(void* mgr,U32 screen)
{
    auto* t=(&field<void*>(mgr,0x48))[(I32)screen];
    return t ? Unk_ProcessFromHandle(field<Unk_ProcessHandle>(t,8)) : nullptr;
}

// @func 0x003f5870
const Unk_ProcessHandle* sub_03f5870(void* mgr,U32 id)
{
    I32 count=field<I32>(mgr,0x5724);
    U32 hash=sub_0c685e0(&id,4,0x811c9dc5);
    auto** table=field<U8**>(mgr,0x56e8);
    for (auto* node=table[hash%count];node;node=field<U8*>(node,0)) {
        if (field<U32>(node,16)==id) {
            if (node!=table[count])
                return (const Unk_ProcessHandle*)(node+24);
            break;
        }
    }
    logEvent();
    return nullptr;
}

// @func 0x003f7a20
U32 sub_03f7a20(void* mgr) { return nextId(mgr,"NetSpawnEntity",0x5730); }
// @func 0x003f7a90
U32 sub_03f7a90(void* mgr) { return nextId(mgr,"NetProjectile",0x5734); }

// @func 0x003fa0e0
void sub_03fa0e0(void* mgr)
{
    if (!selectedRule(mgr))
        return;
    auto* list=sub_03fb210();
    auto id=field<U32>(list->entries,field<I16>(mgr,0x5740)*0x78+0x64);
    if (id) {
        alignas(16) U8 info[0x220];
        sub_07033f0(info,id,9);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
    }
}

// @func 0x003fafe0
const U32* sub_03fafe0(void* mgr)
{
    auto* entry=selectedRule(mgr);
    if (!entry)
        return nullptr;
    auto key=field<U32>(entry,4);
    auto* list=(const Table*)LookupPointer(0xdec97a4);
    for (I32 i=0;i<list->count;++i)
        if (field<U32>(list->entries,i*128)==key)
            return (const U32*)(list->entries+i*128);
    return nullptr;
}

// @func 0x003fb280
U32 sub_03fb280(void* mgr)
{
    if (g_151f734[0x91])
        return 8;
    auto* entry=selectedRule(mgr);
    if (!entry)
        return 1;
    switch (field<I32>(entry,12)) {
    case 0: case 1: return 2;
    case 2: case 3: case 4: return 8;
    default: return 1;
    }
}

// Same lookup and table at 0x10d5ea0 as 0x3fb280.
// @func 0x003fb300
U32 sub_03fb300(void* mgr) { return sub_03fb280(mgr); }

// @func 0x003fb3c0
I32 sub_03fb3c0(void*,U32 id)
{
    auto* list=stages();
    I32 index=0;
    if (list)
        for (I32 i=0;i<list->count;++i) {
            U8* row=list->entries+i*0x68;
            if (sub_037d130(field<U32>(row,0x28))) {
                if (field<U32>(row,0)==id)
                    return index;
                ++index;
            }
        }
    return -1;
}

// @func 0x003fb520
I32 sub_03fb520()
{
    auto* list=stages();
    I32 count=0;
    if (list)
        for (I32 i=0;i<list->count;++i)
            count+=sub_037d130(field<U32>(list->entries,0x28+i*0x68));
    return count;
}

// @func 0x003fbd70
void sub_03fbd70(void* mgr)
{
    auto id=sub_0648fa0(sub_03fbdd0(mgr) ? 11 : 12,nullptr);
    if (id)
        field<NdMusicManager*>(&g_1524a70,0x90)->sub_072adc0(id);
}

// @func 0x003fc230
Unk_NetGameRules* sub_03fc230(void*,U32 type)
{
    auto* list=(const Table*)LookupPointerOrDefault(0xf985c7b6,nullptr);
    if (list && list->count>(I32)type)
        return (Unk_NetGameRules*)(list->entries+(I32)type*40);
    memset(g_15d5d08,0,40);
    return (Unk_NetGameRules*)g_15d5d08;
}

// @func 0x003fc2b0
U8* sub_03fc2b0(void*,U32 key,U32 type)
{
    auto* list=sub_03fb210();
    for (I32 i=0;i<list->count;++i) {
        auto* entry=list->entries+i*0x78;
        if (field<U32>(entry,4)==key && field<U32>(entry,12)==type)
            return entry;
    }
    return nullptr;
}

// @func 0x003fd520
bool sub_03fd520(void* mgr)
{
    if (sub_0a4c0d0(g_1524a70.field_30)==4 ||
        !sub_0794e60(g_1524a70.field_40,1) || sub_0bc0080())
        return false;
    auto* entry=selectedRule(mgr);
    return !entry || !field<U32>(entry,0x54) || sub_0bbf1e0(field<U32>(entry,0x54));
}

// @func 0x003fd900
U64 sub_03fd900(void* mgr)
{
    auto* list=sub_03fb210();
    U32 key=field<U32>(list->entries,field<I16>(mgr,0x5740)*0x78+4);
    auto* entry=((const Table*)LookupPointer(0xdec97a4))->entries;
    while (field<U32>(entry,0)!=key)
        entry+=128;
    return field<U64>(entry,0x28);
}

// @func 0x003fda80
const char* sub_03fda80(int value)
{
    static const U32 ids[]={0xc07f185f,0x461748d6,0xed7fc910,0xb0a09a11,0x36c8ca98,0xfd488490};
    return (U32)value<6 ? sub_0be50f0(&g_1a89460,ids[value]) : "";
}

// @func 0x003fdc60
bool sub_03fdc60(void* mgr,U32 id)
{
    for (int i=0;i<8;++i) {
        auto& slot=field<U32>(mgr,0x5a00+4*i);
        if (slot==id) {
            slot=0;
            return true;
        }
    }
    return false;
}

// @func 0x003fdea0
bool sub_03fdea0(void* mgr)
{
    if (field<U8>(mgr,0x5c38))
        return false;
    if (sub_0418450(g_15dee08)) {
        auto* entry=sub_03f9400(mgr);
        if (entry && entry[0x65])
            return false;
    } else if (field<U8>(g_156a488,0x2e3d))
        return false;
    return !sub_03fdf10(mgr);
}

// @func 0x003feca0
U8* sub_03feca0(void*,U32* a,U32* b,I32* index)
{
    auto* list=(const Table*)LookupPointer(0x38f29761);
    if (list)
        for (I32 i=0;i<list->count;++i) {
            auto* row=list->entries+32*i;
            if (field<U32>(row,0)==*a && (field<U32>(row,4)==*b || field<U32>(row,8)==*b)) {
                *index=i;
                return row;
            }
        }
    return nullptr;
}

// @func 0x003ff380
bool sub_03ff380(void* mgr,Process* obj)
{
    if (!g_15dee08[0x32])
        return true;
    return !sub_0a7f180(obj,0x88c59470) && ruleField0c(selectedRule(mgr))-2u>2;
}

// @func 0x003ff7a0
Unk_NetPlayerTracker* sub_03ff7a0(void* mgr,I32 screen)
{
    return sub_03ecb60(mgr,screen);
}

// @func 0x003fd830
Level* sub_03fd830(void* mgr)
{
    auto* row=levelInfo(mgr);
    return row ? sub_079f680(g_1524a70.field_48,row[12]) : nullptr;
}

// @func 0x003f6370
Level* sub_03f6370(void* mgr)
{
    auto* row=levelInfo(mgr);
    if (!row)
        return nullptr;
    return row[14] ? sub_079f680(g_1524a70.field_48,row[14]) : sub_03fd830(mgr);
}

// @func 0x003f6880
void sub_03f6880(void* mgr,U32 id)
{
    auto* p=(U8*)mgr;
    memmove(p+0x6a74,p+0x6a70,16);
    memmove(p+0x6a88,p+0x6a84,16);
    field<U32>(mgr,0x6a70)=id;
    field<U32>(mgr,0x6a84)=field<U32>(g_156a480,0x250);
    if (g_151f734[0x2c])
        for (int i=0;i<5;++i)
            logEvent();
}

// @func 0x003f8390
const Table* sub_03f8390(void* mgr)
{
    auto* tasks=(const Table*)sub_03eda90(mgr);
    RECON_ASSERT(tasks,"pTasks",GAME_MGR_FILE,"GetCurrentNetSubtaskArray",0x1712);
    if (!tasks)
        return nullptr;
    auto& index=field<I32>(mgr,0x5758);
    RECON_ASSERT(index>=0 && index<tasks->count,"m_taskIndex >= 0 && m_taskIndex < pTasks->m_count",GAME_MGR_FILE,"GetCurrentNetSubtaskArray",0x1716);
    return index>=0 && index<tasks->count ? field<Table*>(tasks->entries+40ll*index,24) : nullptr;
}

// @func 0x003f8d00
void* sub_03f8d00(void* mgr)
{
    auto* tasks=(const Table*)sub_03eda90(mgr);
    RECON_ASSERT(tasks,"pTasks",GAME_MGR_FILE,"GetCurrentNetTask",0xec6);
    if (!tasks)
        return nullptr;
    auto& index=field<I32>(mgr,0x5758);
    RECON_ASSERT(index>=0 && index<tasks->count,"m_taskIndex >= 0 && m_taskIndex < pTasks->m_count",GAME_MGR_FILE,"GetCurrentNetTask",0xeca);
    return index>=0 && index<tasks->count ? tasks->entries+40ll*index : nullptr;
}

// @func 0x003f9720
U32 sub_03f9720(void* mgr,U32 type)
{
    if (field<U32>(mgr,0x57a8)<3)
        return 0;
    auto* entry=selectedRule(mgr);
    if (!entry)
        return 0;
    if (type-3<4)
        return 0xa20f08a3;
    if (type-9>=4)
        return 0;
    U32 id=field<U32>(entry,4*type);
    return id==0xf114b39d ? 0 : id;
}

// @func 0x003fb450
const U8* sub_03fb450(void*,I32 id)
{
    auto* list=stages();
    if (list)
        for (I32 i=0;i<list->count;++i) {
            U8* row=list->entries+i*0x68;
            if (sub_037d130(field<U32>(row,0x28)) && (!id || field<I32>(row,0)==id))
                return row;
        }
    return nullptr;
}

// INFERRED: the subtask list indexes fixed-size rows (0x80-byte stride).
struct SubtaskRow {
    U8 bytes[0x80];
};

// Q14: these field accessors validate the current subtask in place, including
// the list and index assertions from GetCurrentNetSubtask (0x3f2950).
template<class T, int Offset>
static inline T ReadSubtaskField(void* mgr, T fallback)
{
    auto* list = sub_03f8390(mgr);
    RECON_ASSERT(list, "pSubtasks", GAME_MGR_FILE, "GetCurrentNetSubtask", 0xed6);
    if (!list)
        return fallback;
    auto& index = field<I32>(mgr, 0x575c);
    RECON_ASSERT(index >= 0 && index < list->count,
                 "m_subtaskIndex >= 0 && m_subtaskIndex < pSubtasks->m_count", GAME_MGR_FILE,
                 "GetCurrentNetSubtask", 0xeda);
    if (index < 0 || index >= list->count)
        return fallback;
    auto* rows = reinterpret_cast<SubtaskRow*>(list->entries);
    auto* row = rows + index;
    return row ? field<T>(row, Offset) : fallback;
}

// @func 0x003fc840
U32 sub_03fc840(void* mgr)
{
    return ReadSubtaskField<U32, 0x38>(mgr, 0);
}

// @func 0x003fca10
bool sub_03fca10(void* mgr)
{
    return ReadSubtaskField<U8, 0x31>(mgr, 0) != 0;
}

// @func 0x003fcae0
I32 sub_03fcae0(void* mgr,I32)
{
    return ReadSubtaskField<I32, 0x20>(mgr, 1);
}

// @func 0x003fcd30
bool sub_03fcd30(void* mgr)
{
    return ReadSubtaskField<U8, 0x54>(mgr, 1) != 0;
}

// @func 0x003ff1b0
const void* sub_03ff1b0(void* mgr)
{
    auto* row=sub_03f2950(mgr);
    return row && field<U32>(row,0x44) ? LookupPointer(field<U32>(row,0x44)) : nullptr;
}

// @func 0x003fce40
void sub_03fce40(void* mgr)
{
    for (int i=0;i<8;++i) {
        auto* t=tracker(mgr,i);
        Unk_BoxedValue ret,args[4]={};
        sub_0a71ca0(&ret,nullptr,0,0xfb4207d2,field<Unk_ProcessHandleRec*>(t,8),
                    field<U32>(t,16),args,args+1,args+2,args+3);
    }
}

// @func 0x003fe0e0
void sub_03fe0e0(void* mgr)
{
    for (int i=0;i<64;++i) {
        auto* rec=field<Unk_ProcessHandleRec*>(mgr,0x6660+i*16);
        auto id=field<U32>(mgr,0x6668+i*16);
        if (auto* p=Unk_ProcessFromHandle(rec,id))
            ((ProcessWeapon*)p)->sub_067f780();
    }
}

// @func 0x003ff0e0
I32 sub_03ff0e0(void* mgr)
{
    if (sub_03ed940(mgr)>1)
        return 5;
    switch (field<U8>(mgr,0x59ed)) {
    case 3: return 4;
    case 4: return sub_03feeb0(mgr)==1 ? 4 : 5;
    default: return 3;
    }
}

// @func 0x003ec480
void sub_03ec480(void* mgr)
{
    logEvent();
    for (int i=0;i<8;++i)
        sub_03f3790(mgr,i);
    memset((U8*)mgr+0x48,0,24);
}

// @func 0x003eca40
void sub_03eca40(void* mgr,U32 index)
{
    for (int i=0;i<8;++i)
        // Q14: Compute the byte offset at pointer width.
        for (size_t off=0x21c;off<=0x22c;off+=8)
            field<U32>(tracker(mgr,i),off+4*(I32)index)=0;
}

// @func 0x003ec930
void sub_03ec930(void* mgr,Unk_NetPlayerTracker* player)
{
    sub_03eca40(mgr,field<U32>(player,0x1e4));
}

// @func 0x003ed9b0
bool sub_03ed9b0(void* mgr,I32* delay)
{
    // Q14: Scan the eight unsigned tracker indices, stopping at the first unmet delay.
    bool ready = true;
    for (U32 i = 0; i < 8; ++i) {
        auto* t=tracker(mgr,i);
        if (!active(t))
            continue;
        bool a=sub_0384e30(t) && (I32)(field<U32>(g_156a480,0x250)-field<U32>(t,0x270))>=*delay;
        bool b=sub_0388d70(t) && (I32)(field<U32>(g_156a480,0x250)-field<U32>(t,0x268))>=*delay;
        if (!a && !b) {
            ready = false;
            break;
        }
    }
    return ready;
}

// @func 0x003ee2b0
U32 sub_03ee2b0(void* mgr)
{
    U32 count=0;
    for (int i=0;i<8;++i)
        count+=active(tracker(mgr,i));
    return count;
}

// @func 0x003f4080
U32 sub_03f4080(void* mgr,U32 id)
{
    if (id)
        for (int i=0;i<8;++i)
            if (memberId(tracker(mgr,i))==id)
                return i;
    return ~0u;
}

// @func 0x003f1850
Unk_NetPlayerTracker* sub_03f1850(void* mgr,U32 id)
{
    U32 index=sub_03f4080(mgr,id);
    return index==~0u ? nullptr : tracker(mgr,index);
}

// @func 0x003f1d90
void sub_03f1d90(void* mgr)
{
    auto** bucket=field<U8**>(mgr,0x56e8);
    auto** end=field<U8**>(mgr,0x5718);
    auto** it=bucket;
    while (it!=end && !*it)
        ++it;
    I32 count=field<I32>(mgr,0x5724);
    auto* sentinel=bucket[count];
    for (auto* node=*it;node!=sentinel;) {
        if (node)
            node=field<U8*>(node,0);
        while (!node)
            node=*++it;
    }

    auto* pool=field<U8*>(mgr,0x5700);
    field<U8*>(mgr,0x56f0)=pool;
    I32 capacity=field<I32>(mgr,0x56fc);
    for (I32 i=0;i<capacity;++i) {
        auto* entry=pool+i*0xa8;
        field<U8*>(entry,0)=entry+0xa8;
        field<U8*>(entry,8)=(U8*)((size_t)entry-0xa8);
    }
    field<U8*>(pool,8)=nullptr;
    field<U8*>(pool,(capacity-1)*0xa8)=nullptr;
    memset(bucket,0,count*8);
}

// @func 0x003f3600
void sub_03f3600(void* p)
{
    for (I32 i=0;i<field<I32>(p,0x708);++i)
        if (auto* obj=resolve(p,0x408+i*24))
            sub_03dab00(obj,field<U32>(p,0x418+i*24));
}

// @func 0x003f3fb0
void sub_03f3fb0(void*,char* buf,int capacity,const char* name,const void*)
{
    bool useRank=sub_03fbe50();
    auto* row=sub_03f9400(g_15d5d40);
    if (useRank && row && field<I32>(g_15dee08,0x4a8)==1 && field<I32>(row,0x44)>=0)
        snprintf(buf,capacity,"|@S||@R8080FF|%i|@RFFFFFF||@N| %s",1,name);
    else
        snprintf(buf,capacity,"%s",name);
    buf[capacity-1]=0;
}

// @func 0x003f4190
Unk_NetPlayerTracker* sub_03f4190(void* mgr,const char* name,bool screen)
{
    for (int i=0;i<8;++i) {
        auto* t=tracker(mgr,i);
        if (!strcmp((const char*)t+0x4d8,name) && field<I32>(t,0x1e4)==screen)
            return t;
    }
    return nullptr;
}

// @func 0x003f4800
Unk_NetPlayerTracker* sub_03f4800(void* mgr,Process* obj)
{
    if (!obj || !g_15dee08[0x32])
        return nullptr;
    switch (field<U32>(obj,0x30)) {
    case 0xa5a63e9b: return field<Unk_NetPlayerTracker*>(mgr,0x48+8ull*field<U32>(obj,0x27d4));
    case 0xf2c86c22: return sub_03f1850(mgr,field<U32>(obj,0x1024));
    default: return nullptr;
    }
}

// @func 0x003f4960
bool sub_03f4960(void* mgr,U32 id)
{
    auto* t=sub_03f1850(mgr,id);
    return t && (*(bool(***)(void*))t)[3](t);
}

// @func 0x003f9400
const U8* sub_03f9400(void* mgr)
{
    return sub_03fb450(mgr,sub_03fb380(mgr));
}

// @func 0x003f7930
void sub_03f7930(void* mgr,U32 id)
{
    U32 hash=sub_0c685e0(&id,4,0x811c9dc5);
    I32 count=field<I32>(mgr,0x5724);
    auto** table=field<U8**>(mgr,0x56e8);
    auto** slot=table+hash%count;
    auto* node=*slot;
    while (node && field<U32>(node,16)!=id)
        node=field<U8*>(node,0);
    auto* sentinel=table[count];
    logEvent();
    if (!node || node==sentinel)
        return;
    auto* next=field<U8*>(node,0);
    if (!next) {
        auto** scan=slot+1;
        while (!*scan)
            ++scan;
    }
    auto* prev=field<U8*>(node,8);
    if (prev)
        field<U8*>(prev,0)=next;
    if (next)
        field<U8*>(next,8)=prev;
    if (*slot==node)
        *slot=next;
    field<U8*>(node,0)=field<U8*>(mgr,0x56f0);
    field<U8*>(mgr,0x56f0)=node;
}

static inline bool hasCurrentSubtask(void* mgr)
{
    auto* list=sub_03f8390(mgr);
    RECON_ASSERT(list,"pSubtasks",GAME_MGR_FILE,"GetCurrentNetSubtask",0xed6);
    if (!list)
        return false;
    auto& index=field<I32>(mgr,0x575c);
    RECON_ASSERT(index>=0 && index<list->count,"m_subtaskIndex >= 0 && m_subtaskIndex < pSubtasks->m_count",GAME_MGR_FILE,"GetCurrentNetSubtask",0xeda);
    // Q14: Sign extend the index before computing the entry address for the null check.
    return index>=0 && index<list->count && list->entries+128ll*index != nullptr;
}

// @func 0x003f8bd0
void sub_03f8bd0(void* mgr,I32* a,I32* b)
{
    *a=field<I32>(mgr,0x5758);
    *b=field<I32>(mgr,0x575c);
    // Q14: GetNetTask checks the current subtask bounds inline.
    bool valid=hasCurrentSubtask(mgr);
    RECON_ASSERT(valid,"GetCurrentNetSubtask() != NULL",GAME_MGR_FILE,"GetNetTask",0xea8);
}

// @func 0x003f97d0
U32 sub_03f97d0(void* mgr,void* position)
{
    float best=FLT_MAX;
    U32 index=0;
    for (I32 i=0;i<field<I32>(mgr,0x59c0);++i) {
        auto* spawn=field<EntitySpawner*>(mgr,0x57c0+i*8);
        if (!spawn)
            continue;
        Locator loc=sub_0795d20(spawn);
        float x=field<float>(position,0)-field<float>(&loc,0);
        float z=field<float>(position,8)-field<float>(&loc,8);
        float d=distance(x*x+z*z);
        if (d<best) {
            index=i;
            best=d;
        }
    }
    return index;
}

// @func 0x003fb590
const U8* sub_03fb590(void*,U32 index)
{
    if (index>=(U32)sub_03fb520())
        return nullptr;
    auto* list=stages();
    if (list)
        for (I32 i=0;i<list->count;++i) {
            auto* row=list->entries+i*0x68;
            if (sub_037d130(field<U32>(row,0x28)) && !index--)
                return row;
        }
    return nullptr;
}

// @func 0x003fc910
bool sub_03fc910(void* mgr,I32 team)
{
    auto* row=(U8*)sub_03f2950(mgr);
    return row && row[0x30] && (!row[0x32] || (&field<I32>(mgr,0x59f4))[(I64)team]>0);
}

// @func 0x003fd980
bool sub_03fd980(void*,const float* pos,float radius)
{
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(g_15d5d40,i);
        if (field<U8>(t,0x504) || sub_0384e30(t))
            continue;
        float x=field<float>(t,0x20)-pos[0];
        float y=field<float>(t,0x24)-pos[1];
        float z=field<float>(t,0x28)-pos[2];
        if (radius>=distance(z*z+(x*x+y*y)))
            return true;
    }
    return false;
}

// @func 0x003fdb40
void sub_03fdb40(void* mgr,U32 id)
{
    auto* ids=(U32*)((U8*)mgr+0x5a00);
    for (int i=0;i<8;++i)
        if (ids[i]==id)
            return;
    for (int i=0;i<8;++i)
        if (!ids[i]) {
            ids[i]=id;
            return;
        }
    logEvent();
}

// @func 0x003fdd90
bool sub_03fdd90(void* mgr)
{
    // Q14: validate the subtask in place before checking the respawn delay.
    if (ReadSubtaskField<U8, 0x3d>(mgr, 0))
        return false;
    I32 elapsed;
    sub_03edb40(&elapsed,mgr);
    if (elapsed < 1500)
        return false;
    if (field<U8>(mgr, 0x5c38))
        return false;
    if (field<I32>(mgr, 0x57b0))
        return false;
    return (*(bool(***)(void*))mgr)[5](mgr);
}

// @func 0x003fe3c0
void sub_03fe3c0(void* p,U32 id,U32 def,I32 value,bool removed)
{
    auto& count=field<I32>(p,0x400);
    for (I32 i=0;i<count;++i) {
        auto* row=(U32*)p+4*i;
        if (row[0]==id) {
            row[3]=removed;
            if (!removed)
                row[1]=def;
            return;
        }
    }
    RECON_ASSERTF((U32)count<64,"m_numObjects < kMaxStateObjects",GAME_MGR_FILE,"LogState",0x1892,
                  "NetObjectStateManager::LogState - Too many State Objects\n");
    if ((U32)count<64) {
        auto* row=(U32*)p+4*count;
        row[0]=id;
        row[2]=value;
        row[3]=removed;
        if (!removed)
            row[1]=def;
        ++count;
    }
}

// @func 0x003fe730
void sub_03fe730(void* p,Process* obj)
{
    for (I32 i = 0; i < field<I32>(p, 0x708); ++i) {
        // Q14: an empty record compares as a null process without reading the id.
        const auto offset = 0x408 + i * 24;
        auto* record = field<Unk_ProcessHandleRec*>(p, offset);
        if ((record ? resolve(p, offset) : nullptr) == obj) {
            field<U64>(p, offset) = 0;
            field<U32>(p, offset + 8) = 0;
        }
    }
}

// @func 0x003ff290
const void* sub_03ff290(void* mgr,bool flag)
{
    auto* row=sub_03f2950(mgr);
    U32 id=row ? field<U32>(row,flag ? 0x4c : 0x48) : 0;
    return id ? LookupPointer(id) : nullptr;
}

// @func 0x003ff560
float sub_03ff560(void* mgr,U32 flip)
{
    float fraction;
    if (sub_03ed940(mgr)==3) {
        I32 a=field<I32>(g_15c3b60,0x2404);
        I32 b=field<I32>(g_15c3b60,0x2650);
        fraction=(float)(a>b ? a : b)/(I32)__builtin_ceilf(0.5f*sub_03ee1f0(mgr));
    } else {
        auto* list=sub_03f8390(mgr);
        I32 a=field<I32>(mgr,0x59f4);
        I32 b=field<I32>(mgr,0x59f8);
        I32 total=field<I32>(list->entries,field<I32>(mgr,0x575c)*128+0x34);
        fraction=1.f-(float)(a<b ? a : b)/total;
    }
    if ((U8)flip)
        fraction=1.f-fraction;
    float scale=1.f/(1.f-fraction);
    return 3.f<scale ? 3.f : scale;
}

// @func 0x003ff670
Unk_NetPlayerTracker* sub_03ff670(void* mgr,U32 id)
{
    // Q14: keep the eight-way lookup here so the signed slot index
    // remains available for the final stride and -1 check.
    I32 index = -1;
    if (id) {
        for (I32 i = 0; i < 8; ++i) {
            if (tracker(mgr, i)->vf_00() == id) {
                index = i;
                break;
            }
        }
    }
    if (index == -1)
        return nullptr;
    return reinterpret_cast<Unk_NetPlayerTracker*>(static_cast<U8*>(mgr) + 0x60 + ptrdiff_t(index) * 0xad0);
}

// @func 0x003ef8b0
I32 sub_03ef8b0(U32 team)
{
    if ((sub_03ed940(g_15d5d40)&~1u)==2)
        return sub_03ee150(g_15d5d40,team);
    return *(I32*)((U8*)&field<I32>(g_15c3b60,0x23fc)+(U64)team*0x24c);   // scaled in 64 bits
}

// @func 0x003ee520
void sub_03ee520(void* mgr,U32 id,Unk_NetPlayerTracker* player)
{
    auto* entry=selectedRule(mgr);
    Locator loc;
    if (!GetSpawnLocator(player,&loc,id))
        return;
    auto* registry=g_1524a70.field_40;
    auto pos=loc.m_pos;
    auto* task=sub_0832b60(sub_0834f10(g_164a780),0x9f2aeafb,0xf9f6ea5d);
    Unk_WantLoadRec_7a6650 rec;
    sub_07a6650(&rec,(U64)&pos,(U64)task);
    rec.field_10=0x2743c4b0ull | (U64(field<U32>(entry,0))<<32);
    sub_0793f50(registry,&rec);
    auto key=field<U32>(entry,4);
    auto* row=((const Table*)LookupPointer(0xdec97a4))->entries;
    while (field<U32>(row,0)!=key)
        row+=128;
    if (field<U32>(row,0x58)) {
        auto* r=g_1524a70.field_40;
        WantLoadInfo info(field<const char*>(row,0x50));
        sub_0794650(r,&info);
    }
}

// @func 0x003f02f0
Unk_NetPlayerTracker* sub_03f02f0(void*,Unk_NetPlayerTracker* t)
{
    U32 id=field<U32>(t,0x1e0)&0xfff;
    if (!field<U32>(t,0x1e4))
        id|=0x1000;
    return sub_03f1850(g_15d5d40,id);
}

// @func 0x003f34d0
void sub_03f34d0(void* mgr,U32 member)
{
    RECON_ASSERT(field<I32>(mgr,0x57a8)!=0,"GetGameInProgress()",GAME_MGR_FILE,"SyncGameState",0x7c8);
    sub_0436e50(member);
    sub_0427a10(member);
    sub_03f36f0(g_15dcaf0,member);
    sub_0422170(member);
    sub_04224a0(member);
    sub_04307c0(member);
    sub_041ecd0(member);
    sub_0433930(member);
    sub_0437590(member);
    sub_03da7d0(member);
    sub_042b420(member);
    sub_03db830(member);
    sub_03db940(member);
    sub_03db340(member);
}

// @func 0x003ff880
void sub_03ff880(void* mgr)
{
    field<void**>(mgr,0)=vt_14b2300+2;
    for (int i=7;i>=0;--i) {
        auto* t=(U8*)tracker(mgr,i);
        field<void**>(t,0)=vt_14aff90+2;
        sub_0927c10((Unk_CastJob*)(t+0x3e0));
        sub_0927c10((Unk_CastJob*)(t+0x310));
    }
}

// @func 0x003fbf30
U32 sub_03fbf30(void* mgr)
{
    auto* stage=sub_03f9400(mgr);
    if (!stage)
        return 0;
    auto count=field<Table*>(stage,0x30)->count;
    U32 mask=0;
    for (I32 i=0;i<count;++i) {
        auto* list=field<Table*>(stage,0x30);
        I32 index=sub_03fb8a0(nullptr,field<U32>(list->entries,i*8));
        auto* entry=sub_03fb220(nullptr,index);
        if (!entry)
            continue;
        U32 key=field<U32>(entry,4);
        auto* levels=(const Table*)LookupPointer(0xdec97a4);
        for (I32 j=0;j<levels->count;++j)
            if (field<U32>(levels->entries,j*128)==key) {
                mask|=field<U32>(levels->entries,j*128+32);
                break;
            }
    }
    return mask;
}

// @func 0x003f95d0
void sub_03f95d0(void* mgr,U32 a,U32 b)
{
    sub_0a307a0(&g_1568970,nullptr);
    sub_0a30870(&g_1568970,0);
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(mgr,i);
        sub_0a7f5c0(field<Unk_ProcessHandleRec*>(t,8),field<U32>(t,0x10));
    }
    sub_03d9650(a,b,field<U32>(mgr,0x5764),4);
}

// @func 0x003f8a80
void sub_03f8a80(void* mgr)
{
    auto& count=field<U32>(mgr,0x59c0);
    count=0;
    U32 id=0;
    if (auto* list=sub_03f8390(mgr))
        id=field<U32>(list->entries,field<I32>(mgr,0x575c)*128);
    auto* level=sub_03f6370(mgr);
    auto* spawns=level ? field<void*>(level,0x198) : nullptr;
    if (!spawns || !field<I32>(spawns,16))
        return;
    auto** it=field<EntitySpawner**>(spawns,8);
    do {
        if (count>64)
            break;
        auto* p=*it;
        bool def=false;
        auto* flag=sub_079ea80(field<Unk_EntityDbTable*>(p,0x68),0xa36b0737);
        if (flag && sub_079eb50(flag,&def)) {
            auto* key=sub_079ea80(field<Unk_EntityDbTable*>(p,0x68),0xf3619c90);
            if ((!key || sub_079eba0(key,&id)==id) && sub_03f6440(mgr,p)) {
                field<EntitySpawner*>(mgr,0x57c0+8*count)=p;
                ++count;
            }
        }
        ++it;
    } while (it!=field<EntitySpawner**>(spawns,8)+field<I32>(spawns,16));
}

// @func 0x003f6990
void sub_03f6990(void* mgr,const void* entry)
{
    for (int i=0;i<12;++i) {
        U8* row=(U8*)mgr+0x6aa0+i*64;
        if (!field<U32>(row,0)) {
            memcpy(row,entry,64);
            return;
        }
    }
    RECON_ASSERTF(false,"false",GAME_MGR_FILE,"AddRespawnWeightPoint",0xc1a,"Too many respawn weight points\n");
}

// @func 0x003f6b20
void sub_03f6b20(void* mgr,U32 id)
{
    for (int i=0;i<12;++i) {
        U8* row=(U8*)mgr+0x6aa0+i*64;
        if (field<U32>(row,0)==id)
            memset(row,0,64);
    }
}

// @func 0x003ff400
bool sub_03ff400(void* mgr)
{
    for (int i=0;i<8 && g_15dee08[0x32];++i) {
        auto* t=tracker(mgr,i);
        if (active(t) && !field<U8>(t,0x23a))
            return false;
    }
    return true;
}

// @func 0x003f9f60
void sub_03f9f60(void* mgr)
{
    if (!sub_03f9400(mgr) || !sub_03f9400(mgr)[0x5d])
        return;
    auto* me=field<void*>(g_15d5d40,0x48);
    // At 0x3f9fa8 the maximum starts at UINT_MAX, yet 0x3fa005
    // uses unsigned cmova. The path appears invalid if entered.
    U32 best=~0u,index=~0u;
    for (U32 i=0;i<8;++i) {
        auto* t=onlineSlot(g_15d5d40,i);
        if (active(t) && field<U32>(t,0x214)==field<U32>(me,0x214)
            && field<U32>(t,0x1f8)>best) {
            best=field<U32>(t,0x1f8);
            index=i;
        }
    }
    auto* selected=index<8 ? onlineSlot(g_15d5d40,index) : nullptr;
    if (local(selected))
        return;
    U64 id=field<U64>(selected,0x1f0);
    if (id && field<U8>(&g_151c030,0xc8) && id==field<U64>(&g_151c030,0x18))
        return;
    struct { U64 id; U8 flag; } msg;
    msg.id=id;
    msg.flag=1;
    sub_0996940((U8*)selected+0x4d8,0x10b,&msg,16);
}

// @func 0x003f2cb0
void sub_03f2cb0(void* mgr)
{
    if (!host(mgr))
        return;
    Unk_NetPlayerTracker* slots[8];
    U16 ids[8];
    int count=0;
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(g_15d5d40,i);
        if (!local(t) && field<U8>(t,0xe0) && memberId(t) && !field<U8>(t,0x504)
            && field<I32>(t,0x1e4)!=1 && !field<U8>(t,0x510) && !field<U8>(t,0x650))
            slots[count++]=t;
    }
    bool changed;
    do {
        changed=false;
        for (int i=1;i<count;++i)
            if (!field<U8>(slots[i-1],0x50f) && field<U8>(slots[i],0x50f)) {
                auto* t=slots[i-1];
                slots[i-1]=slots[i];
                slots[i]=t;
                changed=true;
            }
    } while (changed);
    for (int i=0;i<count;++i)
        ids[i]=(U16)memberId(slots[i]);
    g_151dc30.sub_09a1310(ids,count);
}

// @func 0x003eebf0
void sub_03eebf0(void* mgr)
{
    U32 index;
    if (!sub_03f9400(mgr) || !sub_03f9400(mgr)[0x5d] || sub_0996470(0x10c,&index,false))
        return;
    U32 size=64;
    Unk_NpMessagePeer peer;
    U8 data[64];
    if (sub_0996650(index,&peer,data,&size) || !field<U64>(data,0))
        return;
    if (sub_09a0b70(&g_151c030)) {
        U8 payload[56];
        memcpy(payload,data,8);
        memcpy(payload+8,data+9,48);
        Unk_NetSessionMemberList list;
        list.m_count=0;
        g_151c030.sub_09a0cf0(&list,false);
        auto* me=g_151c030.sub_09a02c0();
        if (me)
            for (U32 i=0;i<list.m_count;++i)
                if (list.m_members[i]->field_e4!=me->field_e4)
                    sub_0996940(list.m_members[i],0x116,payload,56);
    }
    sub_037adb0(&g_151c030,field<U64>(data,0),data+9);
    sub_037ae60(&g_151c030);
    if (data[8])
        field<U8>(&g_151c030,0x1b2c)=1;
}

// @func 0x003fc6c0
Unk_NetTeamInfo GetTeamInfo(void*,I32 a,I32 b,bool swap)
{
    Unk_NetTeamInfo out={};
    auto* list=(const Table*)LookupPointer(0xfa12bf5c);
    RECON_ASSERT(list,"pArray",GAME_MGR_FILE,"GetTeamInfo",0x13a8);
    if (!list)
        return out;
    if (g_159b218[0x34c]) {
        a=!a;
        b=!b;
    }
    auto* rows=(const Unk_NetTeamInfo*)list->entries;
    out=rows[a];
    auto& colors=rows[a==b ? a : 2];
    out.m_04=sub_03fc690(colors.m_04,swap);
    for (int i=0;i<4;++i)
        out.m_08[i]=sub_03fc690(colors.m_08[i],swap);
    return out;
}

// @func 0x003fed30
void* sub_03fed30(void* mgr,I32* index)
{
    auto* entry=selectedRule(mgr);
    auto* task=sub_03f8d00(mgr);
    return entry && task ? sub_03feca0(mgr,(U32*)entry,(U32*)task,index) : nullptr;
}

// @func 0x003fb090
void sub_03fb090(void* mgr,void* owner)
{
    sub_037e540(g_1598730);
    field<I32>(mgr,0x57a8)=0;
    for (int i=0;i<8 && g_15dee08[0x32];++i) {
        auto* t=tracker(mgr,i);
        sub_0a7f5b0(resolve(t,8));
        field<U8>(t,0x61)=0;
        field<U8>(t,0x60)=0;
    }
    sub_049c6d0(0);
    sub_0a7f5c0(field<Unk_ProcessHandleRec*>(mgr,0x5798),field<U32>(mgr,0x57a0));
    sub_0411720(&g_15deb40);
    auto* music=field<void*>(&g_1524a70,0x90);
    (*(void(***)(void*,int))music)[3](music,5);
    U8 value=0;
    sub_0bc9f30((U8*)g_1524a70.field_48+0x85260,&value,150,owner,1.f);
}

// @func 0x003eddf0
I32 sub_03eddf0(void* mgr,U32 verbose)
{
    I32 count[2]={};
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(mgr,i);
        if (active(t) && field<I32>(t,0x214)>=0)
            ++count[field<I32>(t,0x214)];
    }
    if ((U8)verbose)
        for (int i=0;i<3;++i)
            logEvent();
    if (field<I32>(mgr,0x56e0)<=count[0]+count[1] || !count[0]==!count[1])
        return -1;
    if ((U8)verbose) {
        logEvent();
        logEvent();
    }
    return count[0] ? 0 : 1;
}

// @func 0x003fcbb0
I32* sub_03fcbb0(I32* out,void* mgr,I32 team)
{
    if (!sub_03fc910(g_15d5d40,team)) {
        *out=0;
        return out;
    }
    auto* row=sub_03f2950(mgr);
    I32 wait=row ? field<I32>(row,0x28) : 1;
    bool wave=sub_03fca10(mgr);
    I32 now=field<I32>(g_156a480,0x250);
    if (wave) {
        I32 seconds=(I32)((now-field<I32>(mgr,0x5754))/300.f);
        wait-=seconds%wait;
        I32 minimum=(&field<I32>(mgr,0x6da0))[(I64)team];
        if (wait<minimum)
            wait=minimum;
    }
    *out=now+(I32)(wait*300.f);
    return out;
}

// @func 0x003ef720
void sub_03ef720(void* mgr)
{
    bool pending[2];
    for (int i=0;i<2;++i) {
        auto* t=field<Unk_NetPlayerTracker*>(mgr,0x48+8*i);
        pending[i]=!field<U8>(mgr,0x59dc+i) && t && !sub_0384e30(t) && !sub_0388d70(t);
    }
    if (!pending[0] && !pending[1])
        return;
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(mgr,i);
        if (!t || !sub_0388d70(t) || !active(t) || sub_0384e30(t))
            continue;
        I32 frame=field<I32>(t,0x268);
        if (frame<=field<I32>(t,0x26c) || field<I32>(g_156a480,0x250)-frame<601)
            continue;
        for (int screen=0;screen<2;++screen)
            if (pending[screen]) {
                auto* messages=(Unk_NdMessageManager*)(g_1512d60+0x1d0*screen);
                sub_0842020(messages,true);
                sub_0841560(messages,0xdd0459eb);
                field<U8>(mgr,0x59dc+screen)=1;
            }
        return;
    }
}

// @func 0x003fb710
I32 sub_03fb710(void* mgr,const U8* stage,const float* weights)
{
    U32 count=field<Table*>(stage,0x30)->count;
    for (int attempt=0;attempt<100;++attempt) {
        float draw=sub_0c6f700();
        for (U32 i=0;i<count;++i) {
            if (!(weights[i]>=draw))
                continue;
            auto* pairs=field<Table*>(stage,0x30);
            I32 index=sub_03fb8a0(mgr,field<U32>(pairs->entries,8*i));
            if (index!=-1) {
                auto* entry=sub_03fb220(mgr,index);
                if (entry && levelKey(field<U32>(entry,4)))
                    return index;
                logEvent();
            }
            break;
        }
    }
    return 0;
}

// @func 0x003ee6c0
void sub_03ee6c0(void* mgr)
{
    auto& count=field<I32>(g_15d5d40,12);
    if (count>0)
        --count;
    for (int i=0;i<2;++i) {
        auto* t=field<Unk_NetPlayerTracker*>(g_15d5d40,0x48+8*i);
        if (t && !field<U8>(t,0x504))
            sub_0386000(t);
    }
    g_15d5d40[0x14]=0;
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(g_15d5d40,i);
        if (!field<U8>(t,0x504))
            sub_0387890(t);
    }
    field<U32>(mgr,0x24)=0;
}

// @func 0x003f74c0
void sub_03f74c0(void* mgr,void* event,NdGameObject* obj)
{
    auto getTracker=[](NdGameObject* p) {
        return (*(Unk_NetPlayerTracker*(***)(NdGameObject*))p)[0x4b8/8](p);
    };
    if (!obj || !getTracker(obj))
        return;
    for (int i=0;i<8;++i) {
        auto* t=tracker(mgr,i);
        if (t != getTracker(obj))
            continue;
        if (local(t))
            sub_03b02a0((Unk_NetEvent*)event,-0.05f);
        else {
            sub_0996dc0((Unk_NetEvent*)event,(Process*)obj);
            sub_03f6e80(mgr,event,1u<<i);
        }
        return;
    }
}

// @func 0x003fdf10
bool sub_03fdf10(void* mgr)
{
    if (field<U32>(g_15dee08,0x4a8)==2)
        return false;
    switch (sub_03ed940(mgr)) {
    case 3: return field<I32>(mgr,0x578c)>2;
    case 4:
        return (field<U32>(g_15ff120,0x5e4)==field<U32>(g_15ff120,0x5d4) &&
                field<U32>(g_15ff120,0x5e8)==field<U32>(g_15ff120,0x5d8)) || lastQuarter(mgr);
    default:
        return lastQuarter(mgr) || field<I32>(mgr,0x59f4)<10 || field<I32>(mgr,0x59f8)<10;
    }
}

// @func 0x003ec2d0
const char* sub_03ec2d0()
{
    auto* games=sub_03fb210();
    RECON_ASSERT(games,"pGameArray",GAME_MGR_FILE,"GetRandomStage",0x185a);
    const char* names[32];
    U32 count=0;
    for (I32 i=0;i<games->count;++i) {
        auto* row=levelKey(field<U32>(games->entries,i*0x78+4));
        if (!row || !field<U32>(row,0x68) || field<U32>(row,0x68)==0x3e814b3c)
            continue;
        U32 j=0;
        while (j<count && StringToStringId(names[j],true)!=field<U32>(row,0x68))
            ++j;
        if (j==count)
            names[count++]=field<const char*>(row,0x60);
    }
    return count ? names[sub_0c6f800()%count] : "menu-default";
}

// @func 0x003fc080
U32 sub_03fc080(void* mgr)
{
    auto* stage=sub_03f9400(mgr);
    if (!stage)
        return 1;
    U32 result=1;
    U32 count=field<Table*>(stage,0x30)->count;
    for (U32 i=0;i<count;++i) {
        auto* table=field<Table*>(stage,0x30);
        auto index=sub_03fb8a0(mgr,field<U32>(table->entries,8*i));
        auto* entry=sub_03fb220(mgr,index);
        if (!entry)
            continue;
        auto* rule=sub_03fc230(mgr,field<U32>(entry,12));
        U32 a=field<U32>(rule,12),b=result,product=a*b;
        while (b) {
            U32 rem=a%b;
            a=b;
            b=rem;
        }
        result=product/a;
    }
    return result;
}

// @func 0x003f4b10
U8* sub_03f4b10(void* mgr)
{
    bool checkOthers=sub_03ed940(mgr)>1 || field<I32>(mgr,0x59d8)>0;
    bool other=false;
    U8* latest=nullptr;
    U8* earliest=nullptr;
    for (int i=0;i<8;++i) {
        auto* t=tracker(mgr,i);
        if (!active(t))
            continue;
        if (sub_0384e30(t)) {
            if (!latest || field<I32>(latest,0x270)<field<I32>(t,0x270))
                latest=(U8*)t;
        } else if (sub_0388d70(t)) {
            if (!earliest || field<I32>(earliest,0x268)>field<I32>(t,0x268))
                earliest=(U8*)t;
        } else if (checkOthers)
            other=true;
    }
    return latest ? latest : other ? nullptr : earliest;
}

// @func 0x003fe820
void sub_03fe820(void*)
{
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(g_15d5d40,i);
        BoundFrame frame;
        if (!t || !active(t) || !GetSpawnBoundFrame(t,&frame,field<U32>(t,0x288)))
            continue;
        auto* obj=(NdGameObject*)resolve(t,8);
        if (!obj)
            continue;
        if (local(t)) {
            auto pos=field<BoundFrame>(obj,0xd0).GetLocatorWs().m_pos;
            frame.sub_0a7c000(pos);
            obj->vf_1b0((U64)&frame);
        } else {
            sub_038ed60((U8*)obj+0x1030);
            obj->sub_07cddc0(frame);
        }
    }
}

// @func 0x003ffda0
Unk_MgrIterator sub_03ffda0(void* table,U32 id,const void* value,int mode)
{
    U32 hash=sub_0c685e0(&id,4,0x811c9dc5);
    U32 count=field<U32>(table,0x3c);
    auto** slots=field<U8**>(table,0);
    auto** bucket=slots+hash%count;
    auto* node=*bucket;
    while (node && field<U32>(node,16)!=id)
        node=field<U8*>(node,0);
    auto* sentinel=slots[count];
    bool insert=!node || node==sentinel;
    if (insert) {
        U32 copy=id;
        hash=sub_0c685e0(&copy,4,0x811c9dc5);
        bucket=field<U8**>(table,0)+hash%field<U32>(table,0x3c);
        auto& freeHead=field<U8*>(table,8);
        RECON_ASSERTF(freeHead,"m_pDeadList != NULL","../../shared/src\\corelib/containers/hashtable.h",
                      "Insert",0x1b4,"Hash table overflow");
        node=freeHead;
        freeHead=field<U8*>(node,0);
    } else if (mode==1)
        return {slots+count,sentinel};
    field<U32>(node,16)=id;
    memcpy(node+24,value,0x90);
    if (insert && node!=sentinel) {
        field<U8*>(node,8)=nullptr;
        field<U8*>(node,0)=*bucket;
        if (*bucket)
            field<U8*>(*bucket,8)=node;
        *bucket=node;
    }
    return {bucket,node};
}

// @func 0x003fef10
I32 sub_03fef10(void* mgr,U32 id)
{
    I32 index;
    auto* thresholds=sub_03fed30(mgr,&index);
    if (!id || !thresholds)
        return 0;
    auto* t=sub_03f1850(mgr,id);
    if (!t)
        return 0;
    I32 rank=sub_03ed940(mgr)==1 ? 4 : 5;
    U32 team=field<U32>(t,0x214);
    I32 score=field<I32>(g_15c3b60,0x23fc+team*0x24c);
    while (rank && score<field<I32>(thresholds,8+rank*4))
        --rank;
    auto cap=sub_03ff0e0(mgr);
    return rank<cap ? rank : cap;
}

// @func 0x003edf70
I32 sub_03edf70(void* mgr,int verbose)
{
    I32 members[2]={},alive[2]={},down[2]={};
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(mgr,i);
        if (!active(t) || field<I32>(t,0x214)<0)
            continue;
        ++members[field<I32>(t,0x214)];
        if (!sub_0384e30(t))
            ++alive[field<I32>(t,0x214)];
        if (sub_0388d70(t) && !sub_0384e30(t))
            ++down[field<I32>(t,0x214)];
    }
    if ((U8)verbose)
        for (int i=0;i<3;++i)
            logEvent();
    int result=-1;
    I32 a=field<I32>(mgr,0x59f4),b=field<I32>(mgr,0x59f8);
    if ((alive[0]>0 || a>0) && !alive[1] && !b)
        result=0;
    else if ((alive[1]>0 || b>0) && !alive[0] && !a)
        result=1;
    if ((U8)verbose) {
        logEvent();
        logEvent();
    }
    return result;
}

// @func 0x003f72e0
void sub_03f72e0(void* mgr,void* event,U32 id)
{
    if (id==~0u)
        sub_03f6e80(mgr,event,~0u);
    for (int i=0;i<8;++i) {
        auto* t=tracker(mgr,i);
        if (!field<U8>(t,0xe0) || field<U8>(t,0x504) || memberId(t)!=id)
            continue;
        if (t==field<void*>(mgr,0x48) || t==field<void*>(mgr,0x50))
            sub_03b02a0((Unk_NetEvent*)event,-0.05f);
        else
            sub_03f6e80(mgr,event,1u<<i);
        return;
    }
}

// @func 0x003f2ab0
void sub_03f2ab0(void* mgr,Process*)
{
    sub_0411500(&g_15deb40);
    auto* music=field<void*>(&g_1524a70,0x90);
    (*(void(***)(void*,int))music)[3](music,5);
    field<I32>(mgr,0x57a8)=6;
    sub_03fb210();
    for (int i=0;i<8;++i) {
        auto* t=tracker(mgr,i);
        if (auto* p=resolve(t,8))
            sub_0a7f5b0(p);
        if (field<U8>(t,0x510) && field<U8>(t,0x511)) {
            field<U8>(t,0x650)=1;
            field<U8>(t,0x510)=0;
            if (local(t))
                sub_038b780();
        }
    }
    U8 data[2][20];
    sub_04049e0(g_15dd368,0,data[0]);
    sub_04049e0(g_15dd368,1,data[1]);
    U32 ids[]={field<U32>(data[0],8),field<U32>(data[1],8)};
    U8 flags[]={data[0][15],data[0][16],data[0][17]};
    for (int i=0;i<2;++i)
        sub_0402b90(g_15dd368,i);
    for (int i=0;i<2;++i)
        sub_0403a60(g_15dd368,i,ids[i]);
    sub_04049e0(g_15dd368,0,data[0]);
    for (int i=0;i<3;++i)
        sub_0405440(g_15dd368,0,i,flags[i]);
}

// @func 0x003edb60
I32 sub_03edb60(void* mgr)
{
    if (!selectedRule(mgr) || field<U8>(&g_1568970,0x17))
        return 0;
    auto& forced=field<I32>(g_151f734,0xbc);
    if (forced) {
        I32 value=forced;
        forced=0;
        return value;
    }
    if (auto* tasks=(const Table*)sub_03eda90(mgr)) {
        I32 i=field<I32>(mgr,0x5758);
        if (i==tasks->count)
            return 1;
        auto* subtasks=field<Table*>(tasks->entries,i*40+24);
        if (subtasks && field<I32>(mgr,0x575c)==subtasks->count)
            return 1;
    }
    U32 count=sub_03ee2b0(mgr);
    U32 needed=1;
    if (!g_151f734[0x90]) {
        auto mode=field<U32>(g_15dee08,0x4a8);
        bool paired=sub_03ed940(mgr)-3u<2;
        if (mode==1 || paired)
            needed=2;
    }
    return count<needed ? 2 : 0;
}

// @func 0x003fea40
const Unk_ProcessHandle* sub_03fea40(void* mgr,U32 screen)
{
    auto* me=sub_03ecb60(mgr,screen);
    if (me)
        for (int i=0;i<8;++i) {
            auto* t=onlineSlot(mgr,i);
            if (t && t!=me && active(t))
                return (const Unk_ProcessHandle*)t;
        }
    return nullptr;
}

// @func 0x003fe1b0
void sub_03fe1b0(void* mgr,Process* obj)
{
    bool stored=false;
    for (int i=0;i<64;++i) {
        auto off=0x6660+i*16;
        auto* prior=resolve(mgr,off);
        if (prior && prior!=obj)
            continue;
        auto* p=stored ? nullptr : obj;
        field<U64>(mgr,off)=p ? field<U64>(p,0x78) : 0;
        field<U32>(mgr,off+8)=p ? field<U32>(p,0x8c) : 0;
        stored=true;
    }
}

// @func 0x003fadb0
void sub_03fadb0(void* mgr)
{
    sub_03fafc0(mgr);
    if (sub_03fafe0(mgr) && field<const char*>(currentLevel(mgr),0x60))
        strcpy((char*)mgr+0x6640,field<const char*>(currentLevel(mgr),0x60));
    field<U32>(mgr,0x57a8)=4;
    if ((field<U32>(mgr,0x57ac)|2)==2)
        sub_03c9fa0(g_15c3b60,false);
    else {
        bool clear=!field<U8>(&g_151dc30,0x1af5);
        sub_03c9fa0(g_15c3b60,clear);
        if (clear)
            sub_03e31f0();
    }
    sub_03fb210();
    host(mgr);
    if (field<I32>(mgr,0x57ac)!=3)
        sub_04f9960(g_15eed78,1);
}

// @func 0x003f4ce0
U32 sub_03f4ce0(void* mgr,Unk_NetPlayerTracker* t,bool reverse)
{
    if (auto id=field<U32>(t,0x2f4))
        return id;
    auto* task=sub_03f2950(mgr);
    auto* points=task ? field<U32*>(task,0x18) : nullptr;
    if (!points) {
        RECON_ASSERTF(false,"0",GAME_MGR_FILE,"GetSpawnPointId",0x996,
                      "Missing coop spawner for player '%s'!",(char*)t+0xe0);
        return 0;
    }
    I32 index=field<I32>(t,0x2f8);
    U32 mode=sub_03ed940(g_15d5d40);
    if (mode>=1 && mode<=4) {
        I32 team=field<I32>(t,0x214);
        if (reverse)
            team=!team;
        index=mode==1 ? team : index+4*team;
    }
    return points[index];
}

// @func 0x003ec570
void sub_03ec570(void* mgr,I16 game,void* settings,U32)
{
    if (field<I16>(mgr,0x5740)!=game) {
        field<I16>(mgr,0x5740)=game;
        field<I32>(mgr,0x573c)=-1;
    }
    sub_03f8cd0(mgr,0,0);
    field<I32>(mgr,0x5784)=-1;
    field<I32>(mgr,0x5788)=-1;
    field<I32>(mgr,0x578c)=0;
    field<I32>(mgr,0x5790)=0;
    auto* entry=selectedRule(mgr);
    if (settings)
        memcpy((U8*)mgr+0x59e0,settings,20);
    if (!entry)
        return;
    if (!settings) {
        memcpy((U8*)mgr+0x59e0,entry+16,8);
        field<U8>(mgr,0x59ec)=entry[0x48];
        field<I32>(mgr,0x59f0)=field<U32>(entry,12)==1;
        field<I32>(mgr,0x59e8)=sub_0418450(g_15dee08) || entry[0x6c] ? field<I32>(entry,0x68) : 1;
    }
    auto* row=levelKey(field<U32>(entry,4));
    if (!row || sub_07a0370(g_1524a70.field_48,field<U32>(row,0x30)))
        return;
    loadDefinition(row+0x28);
    auto& list=field<Table*>(row,0x40);
    if (list)
        for (I32 i=0;i<list->count;++i)
            loadDefinition(list->entries+i*16);
}

// @func 0x003f76e0
bool sub_03f76e0(void* mgr,Process* obj,U32 id)
{
    alignas(16) U8 entry[0x90];
    sub_03eb4e0(entry,obj,id);
    U32 key=field<U32>(obj,0xa8);
    U32 hash=sub_0c685e0(&key,4,0x811c9dc5);
    U32 count=field<U32>(mgr,0x5724);
    auto** slots=field<U8**>(mgr,0x56e8);
    auto* node=slots[hash%count];
    while (node && field<U32>(node,16)!=key)
        node=field<U8*>(node,0);
    if (node && node!=slots[count])
        sub_03f7930(mgr,key);
    else if (!field<void*>(mgr,0x56f0)) {
        RECON_ASSERTF(false,"false",GAME_MGR_FILE,"AddNetNpcTracker",0xd7f,
                      "NetGameManager - too many npcs for a network game!\n");
        return false;
    }
    sub_03ffda0((U8*)mgr+0x56e8,key,entry,0);
    return true;
}

// @func 0x003f5be0
I32 sub_03f5be0(void* mgr,void*,const float* pos,I32 team)
{
    I32 sum=0;
    for (int i=0;i<12;++i) {
        auto* p=(U8*)mgr+0x6aa0+i*64;
        auto& key=field<U32>(p,0);
        if (!key)
            continue;
        for (int j=0;j<8;++j) {
            char label[64];
            sprintf(label,"downweight-id-coop-%d",j);
            if (StringToStringId(label,true)!=key)
                continue;
            auto* t=onlineSlot(g_15d5d40,j);
            memcpy(p+16,(U8*)t+32,16);
            if (sub_0388d70(t) || sub_0384e30(t)) {
                key=0;
                break;
            }
        }
        if (!key)
            continue;
        float x=field<float>(p,16)-pos[0];
        float y=field<float>(p,20)-pos[1];
        float z=field<float>(p,24)-pos[2];
        float d=distance(z*z+(x*x+y*y));
        float nearRadius=field<float>(p,32),farRadius=field<float>(p,36);
        I32 owner=field<I32>(p,48);
        I32 weight=field<I32>(p,owner==-1 || owner==team ? 40 : 44);
        float u=(d-nearRadius)/(farRadius-nearRadius);
        u=u>0.f ? u : 0.f;
        u=u<1.f ? u : 1.f;
        sum+=(I32)(weight*(1.f-u));
    }
    return sum;
}

// @func 0x003fe4d0
void LogState(void* p,Process* obj,U32 value)
{
    auto& count=field<I32>(p,0x708);
    for (int i=0;i<count;++i)
        if (resolve(p,0x408+i*24)==obj) {
            field<U32>(p,0x418+i*24)=value;
            return;
        }
    for (int i=0;i<32;++i) {
        auto* slot=(U8*)p+0x408+i*24;
        if (resolve(slot,0))
            continue;
        field<U64>(slot,0)=obj ? field<U64>(obj,0x78) : 0;
        field<U32>(slot,8)=obj ? field<U32>(obj,0x8c) : 0;
        field<U32>(slot,16)=value;
        if (i>=count)
            count=i+1;
        return;
    }
    RECON_ASSERTF(false,"false",GAME_MGR_FILE,"LogState",0x18ba,
                  "NetObjectStateManager::LogState - Too many Script Objects\n");
}

// @func 0x003fd5c0
bool sub_03fd5c0(void* mgr)
{
    auto* task=sub_03f8d00(mgr);
    if (task && !levelsLoaded(field<const Table*>(task,32)))
        return false;
    auto* row=sub_03fafe0(mgr);
    return !row || ((!row[12] || loaded(row[12])) && levelsLoaded(field<const Table*>(row,64)));
}

// @func 0x003fcf10
void sub_03fcf10(void* mgr)
{
    auto* entry=selectedRule(mgr);
    if (!entry)
        return;
    auto* row=levelKey(field<U32>(entry,4));
    show(field<U32>(row,0x30));
    showList(field<const Table*>(row,field<Table*>(row,0x48) ? 0x48 : 0x40));
    if (auto* tasks=(const Table*)sub_03eda90(mgr)) {
        showList(field<const Table*>(tasks->entries,field<I32>(mgr,0x5758)*40+32));
        auto& debug=field<I32>(mgr,0x5784);
        if (debug!=-1) {
            RECON_ASSERT(debug<tasks->count,"m_debugTaskIndex < pTasks->m_count",GAME_MGR_FILE,"ShowLevels",0x1475);
            showList(field<const Table*>(tasks->entries,debug*40+32));
        }
    }
    field<I32>(mgr,0x57a8)=2;
}

// @func 0x003fa170
void sub_03fa170(void* p,U32 type,I32 a,I32 b)
{
    taskRecord(p,type,a,b);
}

// @func 0x003fa480
void sub_03fa480(void* p,U32 type,I32 a,float b)
{
    taskRecord(p,type,a,b);
}

// @func 0x003fa790
void sub_03fa790(void* p,U32 type,float a,float b)
{
    taskRecord(p,type,a,b);
}

// @func 0x003faaa0
void sub_03faaa0(void* p,U32 type,float a,I32 b)
{
    taskRecord(p,type,a,b);
}

// @func 0x003f5900
I32 sub_03f5900(void*,void*,const float* pos,Unk_NetPlayerTracker* player,const U8* config)
{
    U32 count=field<U32>(g_15c3b60,0x64c);
    if (!count)
        return 0;
    I32 now=field<I32>(g_15c2aa0,0x10);
    I32 window=(I32)(field<float>(config,0x50)*300.f);
    I32 team=field<I32>(player,0x214);
    I32 score=0;
    for (U32 i=0;i<count;++i) {
        auto* record=g_15c3b60+0x150+i*20;
        I32 frame;
        memcpy(&frame,record+4,4);
        if (now-frame>=window)
            continue;
        float x=pos[0]-field<I16>(record,10)*0.0625f;
        float y=pos[1]-field<I16>(record,12)*0.0625f;
        float z=pos[2]-field<I16>(record,14)*0.0625f;
        float d=distance(z*z+(x*x+y*y));
        int offset=team!=-1 && (signed char)record[3]==team ? 0x30 : 0x40;
        score+=weight(d,field<I32>(config,offset),field<float*>(config,offset+8));
    }
    return score;
}

// @func 0x003fc370
void sub_03fc370(void* mgr,char* dst,int size,const void* entry,I32 index,I32,
                       bool level,bool mode,bool task,bool variant)
{
    const char* parts[]={"","","",""};
    if (level) {
        U32 key=field<U32>(entry,4);
        auto* row=((const Table*)LookupPointer(0xdec97a4))->entries;
        while (field<U32>(row,0)!=key)
            row+=128;
        parts[0]=sub_0be50f0(&g_1a89460,field<U32>(row,4));
    }
    if (mode) {
        auto* rule=sub_03fc230(mgr,field<U32>(entry,12));
        parts[1]=sub_0be50f0(&g_1a89460,field<U32>(rule,0));
    }
    if (entry && task) {
        auto* list=(const Table*)sub_03fc630(mgr,entry);
        if (index>=0 && list && index<list->count)
            parts[2]=sub_0be50f0(&g_1a89460,field<U32>(list->entries,index*40+8));
    }
    if (variant) {
        U32 id=field<U32>(entry,8);
        if (id!=0x22a276ec && id!=0x6f96651f)
            parts[3]=sub_0be50f0(&g_1a89460,id);
    }
    dst[0]=0;
    for (auto part:parts)
        if (*part) {
            if (*dst)
                strncat(dst," - ",size);
            strncat(dst,part,size);
        }
    dst[size-1]=0;
}

// @func 0x003f1560
void sub_03f1560(void* mgr,U32 id)
{
    auto* player=sub_03f1850(mgr,id);
    RECON_ASSERT(player,"pTracker",GAME_MGR_FILE,"AssignTeamToNewMember",0x6bd);
    if (!player)
        return;
    bool used[2][8]={};
    I32 count[2]={};
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(mgr,i);
        if (!active(t) || t==player || field<I32>(t,0x214)==-1)
            continue;
        I32 team=(*(I32(***)(void*))t)[6](t);
        RECON_ASSERT((U32)team<2,"team >= 0 && team <= 1",GAME_MGR_FILE,"AssignTeamToNewMember",0x6ca);
        used[team][field<U32>(t,0x2f8)]=true;
        ++count[team];
    }
    int team=count[0]>=count[1];
    int spot=0;
    while (spot<8 && used[team][spot])
        ++spot;
    if (spot==8)
        spot=0;
    RECON_ASSERT(spot<4,"spawnSpot < 4",GAME_MGR_FILE,"AssignTeamToNewMember",0x6dd);
    AssignTeam(player,team,0,spot);
}

// @func 0x003fff70
void sub_03fff70()
{
    g_15d5ce0=0;
    sub_03eb6c0(g_15d5d40);
    __cxa_atexit(sub_03eb170,g_15d5d40,g_1520448);
    g_15d5cf0[0]=0;
    g_15d5cf0[1]=0x4e12e936;
    g_15d5cf0[2]=0xdf95da88;
    g_15d5cf0[3]=0x11a89844;
    for (int i=0;i<32;++i) {
        field<U64>(g_15dcaf0,0x408+i*24)=0;
        field<U32>(g_15dcaf0,0x410+i*24)=0;
    }
    field<U32>(g_15dcaf0,0x400)=0;
    g_15d5cf0[4]=0x8be7587;
    field<U32>(g_15dcaf0,0x708)=0;
}

// @func 0x003fd190
void sub_03fd190(const void* data)
{
    auto* p=(const U8*)data;
    if (!p)
        return;
    auto* groups=(const Unk_DcMap*)LookupPointerOrDefault(0xd6888d82,nullptr);
    auto* models=(const Unk_DcMap*)LookupPointerOrDefault(0x6d97f76f,nullptr);
    auto type=p[0],style=p[1];
    for (int i=0;i<13;++i) {
        auto* part=GetPart(g_15d38c0,type,style,i,p[sub_03e72e0(i)],true);
        if (!part)
            continue;
        auto& list=field<Table*>(part,8);
        if (list)
            for (int j=0;j<list->count;++j) {
                auto* item=list->entries+j*16;
                auto* registry=g_1524a70.field_40;
                WantLoadInfo info(field<const char*>(item,0),field<U32>(item,8));
                AddActorWantLoad(registry,&info);
            }
        if (!models || !groups || !field<U32>(part,0x28))
            continue;
        auto* group=(Table*)sub_0bc4820(groups,field<U32>(part,0x28));
        if (!group)
            continue;
        for (int j=0;j<group->count;++j) {
            auto** model=(U8**)sub_0bc4820(models,field<U32>(group->entries,4*j));
            if (!model || !*model)
                continue;
            want(field<const char*>(*model,0x30));
            if (field<U32>(*model,0x40))
                want(field<const char*>(*model,0x38));
            if (auto* extra=field<U8*>(*model,0x88)) {
                if (field<U32>(extra,8)) {
                    want(field<const char*>(extra,0));
                    extra=field<U8*>(*model,0x88);
                }
                if (field<U32>(extra,24))
                    want(field<const char*>(extra,16));
            }
        }
    }
    auto* types=(const Table*)sub_03e8220(g_15d38c0);
    auto* entry=types->entries+p[0]*0x70;
    if (field<U32>(entry,0x48))
        want(field<const char*>(entry,0x40));
    if (field<U32>(entry,0x58))
        want(field<const char*>(entry,0x50));
}

// @func 0x003f4f00
bool sub_03f4f00(void* mgr,U32 id,const float* pos,Unk_NetPlayerTracker* player,const U8* cfg)
{
    U32 index=sub_03f5270(mgr,id);
    if (index<5 && field<I32>(g_156a480,0x250)-field<I32>(mgr,0x6a84+4*index)
            < (I32)(field<float>(cfg,0x54)*300.f))
        return true;
    float same=field<float>(cfg,0),other=field<float>(cfg,0x5c);
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(mgr,i);
        if (!t || t==player || !active(t))
            continue;
        Unk_Vec4 location;
        if (field<U8>(t,0x648)) {
            BoundFrame frame;
            if (!GetSpawnBoundFrame(t,&frame,field<U32>(t,0x64c)))
                continue;
            location=frame.GetLocatorWs().m_pos;
        } else {
            auto* p=sub_07dbfd0(resolve(t,8));
            if (!p)
                continue;
            location=field<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        }
        float x=field<float>(&location,0)-pos[0],z=field<float>(&location,8)-pos[2];
        float radius=field<I32>(player,0x214)==field<I32>(t,0x214) ? same : other;
        if (radius*radius>=x*x+z*z)
            return true;
    }
    U8 faction=sub_0062b00(field<U32>(player,0x214));
    Unk_Vec4 sphere(_mm_set_ps(field<float>(cfg,4),pos[2],pos[1],pos[0]));
    NdGameObject* objects[16];
    I32 count=sub_07d87d0(&sphere,0xc7730e56,0,objects,16);
    for (int i=0;i<count;++i)
        if (objects[i] && g_1645f10.sub_07ce550(field<U8>(objects[i],0x178),faction))
            return true;
    return false;
}

// @func 0x003ee860
void sub_03ee860(void* mgr,Process*)
{
    sub_03eebf0(mgr);
    field<I32>(mgr,0x24)=field<void*>(mgr,0x50)!=nullptr;
    auto* entry=selectedRule(mgr);
    sub_03c96e0(g_15c3b60);
    if (field<U8>(sub_09b0ec0(g_1524a70.field_00),0x1cc)&8)
        sub_03ecc20();
    if (host(mgr))
        sub_03eccb0(mgr);
    for (int i=0;i<2;++i)
        if (auto* t=field<Unk_NetPlayerTracker*>(mgr,0x48+i*8))
            sub_0386000(t);
    auto& count=field<I32>(mgr,12);
    if (count>0)
        --count;
    field<U8>(mgr,0x14)=0;
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(g_15d5d40,i);
        if (!field<U8>(t,0x504))
            sub_0387890(t);
    }
    auto& flags=field<U8>(mgr,0x5a24);
    if (!(flags&1)) {
        I32 duration;
        sub_03eed70(&duration,mgr);
        if (duration+field<I32>(g_15dee08,0x34)-field<I32>(g_156a480,0x250)<90000) {
            flags|=1;
            auto* sender=GetContextProcess();
            auto* rec=sender ? field<Unk_ProcessHandleRec*>(sender,0x78) : nullptr;
            U32 id=sender ? field<U32>(sender,0x8c) : 0;
            auto* to=sub_0a7a3d0(&g_1769bb0,0xc8092d22);
            Unk_BoxedValue ret,args[4]={{0xb01a9eb1,0,3}};
            sub_0a71ca0(&ret,rec,id,0x13011b9c,to ? field<Unk_ProcessHandleRec*>(to,0x78) : nullptr,
                to ? field<U32>(to,0x8c) : 0,args,args+1,args+2,args+3);
        }
    }
    g_151dbf8.sub_038dc50();
    U32 type=field<U32>(entry,12);
    if (type==1 || type==2)
        sub_03eee00(mgr);
    else if (!type)
        sub_03ef720(mgr);
}

// @func 0x003f1970
void sub_03f1970(void* mgr,Process*)
{
    sub_03f1d90(mgr);
    sub_0411500(&g_15deb40);
    sub_03f1e80(mgr);
    field<U32>(mgr,0x5730)=0;
    field<U32>(mgr,0x5734)=0;
    memset((U8*)mgr+0x5a00,0,32);
    sub_03f1eb0(mgr,1,0,2,0,0);
    field<I32>(mgr,0x57b8)=0;
    field<I32>(mgr,0x59c0)=0;
    field<I32>(mgr,0x57a8)=1;
    field<U64>(mgr,0x59c8)=0;
    field<I32>(mgr,0x574c)=-1;
    field<I32>(mgr,0x5750)=-1;
    field<U8>(mgr,0x5a24)=0;
    sub_04063a0(g_15dd3b0,0);
    sub_04063a0(g_15dd3b0,1);
    sub_0402b90(g_15dd368,0);
    sub_0402b90(g_15dd368,1);
    if ((field<U8>(sub_09b0ec0(g_1524a70.field_00),0x1cc)&8)
        && field<I32>(sub_03a6f50(g_15c1f80),0x1ea4)) {
        auto* p=g_15c1f80;
        auto now=sub_09a27e0(0);
        field<I32>(sub_03a6f50(p),0x1ea4)=(I32)now;
    }
    sub_03f2910(mgr,field<U16>(mgr,0x5740));
    sub_03c9ad0(g_15c3b60);
    field<float>(mgr,0x28)=field<float>(mgr,0x2c)=1.f;
    auto* task=sub_03f2950(g_15d5d40);
    auto* config=task ? sub_03f2a10(g_15d5d40,task) : nullptr;
    U32 id=config ? field<U32>(config,8) : 0xbfca2ef0;
    field<I32>(mgr,0x20)=-1;
    field<U32>(mgr,0x18)=field<U32>(mgr,0x1c)=id;
}

// @func 0x003f6440
bool sub_03f6440(void* mgr,EntitySpawner* spawner)
{
    if (!g_1524a70.field_10[0x32])
        return false;
    auto* entry=selectedRule(mgr);
    if (!entry)
        return true;
    U32 game=field<U32>(entry,0);
    U32 task=sub_03f8d00(mgr) ? field<U32>(sub_03f8d00(mgr),0) : 0;
    auto* db=field<Unk_EntityDbTable*>(spawner,0x68);
    if (!db)
        return true;
    bool ok=matches(db,0x2743c4b0,game,true);
    ok=matches(db,0x784c39f9,task,ok);
    U32 type=dbValue(db,0x6fddfcb1,0x7bc678c5);
    U32 mode=sub_03f8dc0(mgr);
    if ((type==0x16a66ef3 && mode!=1) || (type==0x9b322e40 && mode!=2)
        || (type==0xe011bc34 && mode!=3) || (type==0x31cc7486 && mode!=4))
        return false;
    U32 id=dbValue(db,0xb3c81eff,0);
    if (!id)
        return ok;
    U32 name=dbValue(db,0xbec8800d,0);
    auto* instance=sub_0764c10(sub_0a7a3d0(&g_1769bb0,id));
    if (!instance)
        return false;
    I32 enabled=0;
    sub_0766130(instance,name,&enabled);
    return enabled && ok;
}

// @func 0x003ff9c0
void sub_03ff9c0(void** items,I32 count,int (*compare)(const void*,const void*),I32* stack,I32 size)
{
    I32 lo=0,hi=count-1,depth=0;
    for (;;) {
        if (hi-lo<7) {
            for (int i=lo+1;i<=hi;++i) {
                void* value=items[i];
                int j=i;
                while (j>0 && compare(items[j-1],value)>0) {
                    items[j]=items[j-1];
                    --j;
                }
                items[j]=value;
            }
            if (!depth)
                return;
            hi=stack[depth--];
            lo=stack[depth--];
            continue;
        }
        exchange(items[(lo+hi)/2],items[lo+1]);
        if (compare(items[lo],items[hi])>0)
            exchange(items[lo],items[hi]);
        if (compare(items[lo+1],items[hi])>0)
            exchange(items[lo+1],items[hi]);
        if (compare(items[lo],items[lo+1])>0)
            exchange(items[lo],items[lo+1]);
        auto* pivot=items[lo+1];
        int i=lo+1,j=hi;
        for (;;) {
            while (i<j && compare(items[i+1],pivot)<0)
                ++i;
            ++i;
            while (j>i && compare(items[j-1],pivot)>0)
                --j;
            --j;
            if (j<i)
                break;
            exchange(items[i],items[j]);
        }
        items[lo+1]=items[j];
        items[j]=pivot;
        depth+=2;
        RECON_ASSERT(depth<=size,"jstack <= (I32)bufferSize","../../shared/src\\corelib/util/bigsort.h","QuickSort",0x4f);
        if (hi-i+1>=j-lo-1) {
            stack[depth]=hi;
            stack[depth-1]=i;
            hi=j-1;
        } else {
            stack[depth]=j-1;
            stack[depth-1]=lo;
            lo=i;
        }
    }
}

// @func 0x003f6e80
void sub_03f6e80(void* mgr,void* event,U32 mask)
{
    auto* ev=(Unk_NetEvent*)event;
    sub_03b02a0(ev,-0.05f);
    U8 type=field<U8>(ev,8);
    auto* setting=(const I32*)LookupPointer(0x37c4e13a);
    bool allowDirect=!setting || *setting!=1 || sub_0418770(g_15dee08);
    U16 targets[8];
    U32 count=0,direct=0;
    for (U32 i=0;i<8;++i) {
        auto* t=tracker(mgr,i);
        U32 bit=1u<<i;
        bool skip=!field<U8>(t,0xe0) || field<U8>(t,0x504) || local(t);
        if (!skip) {
            if (field<U8>(t,0x1e8))
                continue;
            relay(t);
            skip=!(mask&bit) || (field<U8>(ev,11) && field<U8>(t,0x510) &&
                    !field<U8>(t,0x511) && field<U8>(ev,9)==2);
        }
        if (!skip && field<I32>(t,0x1e4)==1) {
            auto* primary=sub_03f02f0(mgr,t);
            RECON_ASSERT(primary,"pPrimaryScreen",GAME_MGR_FILE,"SendNetEventMask",0xcc5);
            skip=(mask&(1u<<(field<U32>(primary,0x500)&31)))!=0;
        }
        if (skip) {
            if (type==0x47)
                logEvent();
            continue;
        }
        if (relay(t))
            direct|=bit;
        else {
            auto* conn=connection(t);
            if (conn && !conn->vf_38() && allowDirect)
                direct|=bit;
            else
                targets[count++]=field<U16>(t,0x1e0);
        }
    }
    for (U32 i=0;i<8;++i) {
        auto* t=tracker(mgr,i);
        if (field<U8>(t,0x1e8))
            continue;
        auto* conn=connection(t);
        if (!conn) {
            if (type==0x47)
                logEvent();
            continue;
        }
        if (field<U8>(ev,8)==5)
            logEvent();
        bool send=(direct&(1u<<i))!=0;
        if (relay(t) && count)
            conn->vf_58()->sub_0998090(ev,count,targets,!send);
        else {
            if (type==0x47)
                logEvent();
            if (send)
                conn->vf_58()->sub_0998090(ev,0,nullptr,true);
        }
    }
}

// @func 0x003fb8f0
void GetRandomNetGameIndexPair(void* mgr,I32 stageId,I16* first,I16* second)
{
    *first=*second=0;
    auto* stage=sub_03fb450(mgr,stageId);
    if (!stage || !field<Table*>(stage,0x30))
        return;
    U32 count=field<Table*>(stage,0x30)->count;
    if (!count)
        return;
    auto* weights=(I32*)__builtin_alloca(count*sizeof(I32));
    auto* cumulative=(float*)__builtin_alloca(count*sizeof(float));
    auto* minimum=(const I32*)LookupPointer(0x75c48c5a);
    I32 floor=minimum ? *minimum : 1;
    auto* adjustment=(const I32*)LookupPointer(0xbddc3008);
    I32 penalty=adjustment ? *adjustment : 1;
    I32 total=0;
    for (U32 i=0;i<count;++i) {
        auto* list=field<Table*>(stage,0x30);
        I32 index=sub_03fb8a0(mgr,field<U32>(list->entries,i*8));
        auto* entry=sub_03fb220(mgr,index);
        auto* level=entry ? levelKey(field<U32>(entry,4)) : nullptr;
        // The original assumes every stage entry has a valid level record.
        if (!level)
            continue;
        auto required=field<U32>(level,32);
        if (required && (g_151dc30.sub_09a1d20()&required)!=required) {
            weights[i]=0;
            continue;
        }
        weights[i]=field<I32>(field<Table*>(stage,0x30)->entries,i*8+4);
        for (int j=0;j<12;++j) {
            auto* m=g_151dc30.GetMemberByIndex(j);
            auto* history=m ? g_151dc30.sub_09a1020((const char*)m) : nullptr;
            if (history)
                for (int k=10;k<14;++k)
                    if (history[k]==index)
                        weights[i]-=penalty;
        }
        if (weights[i]<floor)
            weights[i]=floor;
        total+=weights[i];
    }
    RECON_ASSERT(total>0,"weightTotal > 0",GAME_MGR_FILE,"GetRandomNetGameIndexPair",0x124f);
    float sum=0;
    for (U32 i=0;i<count;++i) {
        sum+=(float)weights[i]/total;
        sum=sum<1.f ? sum : 1.f;
        cumulative[i]=sum;
    }
    *first=*second=(I16)sub_03fb710(mgr,stage,cumulative);
    for (int n=0;n<100 && *first==*second;++n)
        *second=(I16)sub_03fb710(mgr,stage,cumulative);
}

// @func 0x003f4320
Unk_NetPlayerTracker* sub_03f4320(void* mgr,Unk_ProcessHandleRec* rec,U32 id)
{
    auto* p=valid(rec,id);
    if (!p || !g_15dee08[0x32])
        return nullptr;
    if (sub_0bebb00(field<Unk_TypeRecord*>(p,0x38),0xa5a63e9b)) {
        if (auto* s=snapshot(valid(rec,id),true))
            return field<Unk_NetPlayerTracker*>(mgr,0x48+field<I32>(s,0x1a0)*8);
        Unk_ScopedProcessWriteLock lock("",0,"");
        return sub_03f42e0(mgr,Unk_ProcessFromHandleNoMark(rec,id));
    }
    p=valid(rec,id);
    if (!p || !sub_0bebb00(field<Unk_TypeRecord*>(p,0x38),0xf2c86c22))
        return nullptr;
    if (auto* s=snapshot(valid(rec,id),false))
        return sub_03f1850(mgr,field<U32>(s,0x158));
    Unk_ScopedProcessWriteLock lock("",0,"");
    auto* actor=sub_03adf10(Unk_ProcessFromHandleNoMark(rec,id));
    return actor ? sub_03f1850(mgr,field<U32>(actor,0x1024)) : nullptr;
}

// @func 0x003f8e80
void sub_03f8e80(void* mgr,I32 desired)
{
    auto* tasks=(const Table*)sub_03eda90(mgr);
    auto* stage=sub_03f9400(mgr);
    if (!stage)
        return;
    auto* list=field<Table*>(stage,0x38);
    RECON_ASSERT(list && list->count>0,"pTasks && pTasks->m_count > 0",GAME_MGR_FILE,"ShuffleTasks",0xf1e);
    if (!list || list->count<=0)
        return;
    I32 n=list->count;
    auto* order=(TaskKey*)__builtin_alloca(n*sizeof(TaskKey));
    for (int i=0;i<n;++i)
        order[i]={-1,-1.f};
    for (int i=0;i<n;++i)
        order[i]={i,sub_0c6f700()};
    if (n>=2)
        shuffleSort(order,n);
    RECON_ASSERTF(desired<7,"numDesiredTasks < NetInfo::kMaxNetRounds",GAME_MGR_FILE,
                  "ShuffleTasks",0xf2c,"Too many rounds for net game\n");
    auto& count=field<I32>(mgr,0x5760);
    count=0;
    memset((U8*)mgr+0x5768,0,28);
    for (int i=0;i<n && i<desired && i<7;++i) {
        auto id=field<U32>(list->entries,order[i].index*8);
        for (int j=0;j<tasks->count;++j)
            if (field<U32>(tasks->entries,40*j)==id) {
                field<I32>(mgr,0x5768+4*count++)=j;
                break;
            }
    }
}

// @func 0x003ebdc0
void sub_03ebdc0(void* mgr)
{
    for (int i=0;i<8;++i)
        sub_03f3790(mgr,i);
    strcpy((char*)mgr+0x6640,sub_03ec2d0());
    field<I32>(mgr,0x30)=0;
    sub_03ec480(mgr);
    field<bool>(mgr,0x5728)=false;
    auto* mem=(U8*)sub_0c7d290(0x678,16,"",0,"");
    if (mem) {
        auto* pool=mem+0x90;
        auto* sentinel=mem+0x5d0;
        field<U8*>(mgr,0x56e8)=mem;
        field<U8*>(mgr,0x56f0)=pool;
        field<I32>(mgr,0x56f8)=0xa8;
        field<I32>(mgr,0x56fc)=8;
        field<U8*>(mgr,0x5700)=pool;
        field<U8*>(mgr,0x5708)=sentinel;
        field<U8*>(mgr,0x5710)=mem;
        field<U8*>(mgr,0x5718)=mem+0x80;
        field<I32>(mgr,0x5724)=16;
        field<U8*>(mem,0x80)=sentinel;
        field<U8*>(sentinel,8)=field<U8*>(sentinel,0)=sentinel;
        for (int i=0;i<8;++i) {
            auto* p=pool+i*0xa8;
            field<U8*>(p,0)=i==7 ? nullptr : p+0xa8;
            field<U8*>(p,8)=i ? p-0xa8 : nullptr;
        }
        memset(mem,0,128);
        field<bool>(mgr,0x5728)=true;
    }
    field<U32>(mgr,0x5730)=0;
    field<U32>(mgr,0x57ac)=0;
    sub_03ec570(mgr,0,nullptr,0);
    memset((U8*)mgr+0x5742,0xff,8);
    field<I32>(mgr,0x24)=2;
    for (int i=0;i<32;++i)
        field<U32>(mgr,0x5a38+16*i)=0;
    field<U64>(mgr,0x38)=0;
    field<I32>(mgr,0x573c)=-1;
    field<U32>(mgr,0x5760)=0;
    memset((U8*)mgr+0x5768,0,28);
    field<U32>(mgr,0x6dac)=0;
}

// @func 0x003f5e40
U32 GetRespawnPointId(void* mgr,Unk_NetPlayerTracker* player,bool reverse)
{
    auto* entry=player ? selectedRule(mgr) : nullptr;
    if (!entry)
        return 0;
    if (!field<U32>(entry,12))
        return sub_03f4ce0(mgr,player,reverse);
    auto* config=(const U8*)LookupPointer(field<U32>(entry,0x70));
    if (!config) {
        logEvent();
        return sub_03f4ce0(mgr,player,reverse);
    }
    if (g_151f734[0x2c])
        logEvent();
    auto* level=sub_03f6370(mgr);
    auto* list=level ? field<void*>(level,0x198) : nullptr;
    U32 best=0;
    I32 bestScore=0;
    if (list) {
        I32 team=field<I32>(player,0x214);
        sub_0388f40(player);
        for (int i=0;i<field<I32>(list,16);++i) {
            auto* p=field<EntitySpawner**>(list,8)[i];
            bool def=false;
            auto* flag=sub_079ea80(field<Unk_EntityDbTable*>(p,0x68),0x5bfae217);
            if (!flag || !sub_079eb50(flag,&def) || !sub_03f6440(mgr,p))
                continue;
            U32 id=field<U32>(p,0x28);
            auto loc=sub_0795d20(p);
            auto* pos=(const float*)&loc.m_pos;
            if (g_151f734[0x25])
                sub_0795d20(p);
            if (sub_03f4f00(mgr,id,pos,player,config))
                continue;
            if (g_151f734[0x2c])
                logEvent();
            I32 score=sub_03f52c0(mgr,nullptr,pos,player,config);
            score+=sub_03f5900(mgr,nullptr,pos,player,config);
            auto* prop=sub_079ea80(field<Unk_EntityDbTable*>(p,0x68),0xd50bc34b);
            I32 fallback=-1;
            I32 side=prop ? sub_079eb40(prop,&fallback) : fallback;
            score+=sub_03f5bc0(mgr,nullptr,nullptr,side,team,(const I32*)config,reverse);
            score+=sub_03f5be0(mgr,nullptr,pos,team);
            if (!best || score>bestScore || (score==bestScore && sub_03f5270(mgr,id)>sub_03f5270(mgr,best))) {
                best=id;
                bestScore=score;
            }
            if (g_151f734[0x2c])
                logEvent();
        }
    }
    if (g_151f734[0x2c]) {
        logEvent();
        logEvent();
    }
    if (!best) {
        sub_0c84610(6);
        sub_0c84a70("No open respawn points, using start spawn point\n");
        best=sub_03f4ce0(mgr,player,reverse);
        RECON_ASSERT(best,"bestSpawner != INVALID_STRING_ID",GAME_MGR_FILE,"GetRespawnPointId",0xbcc);
        sub_07a2cb0(g_1524a70.field_48,best);
    }
    sub_03f6880(mgr,best);
    return best;
}

// @func 0x003f52c0
I32 sub_03f52c0(void* mgr,void*,const float* pos,Unk_NetPlayerTracker* player,const U8* cfg)
{
    I32 team=field<I32>(player,0x214);
    auto contribution=[&](const Unk_Vec4& location,I32 side) {
        float x=pos[0]-field<float>(&location,0);
        float y=pos[1]-field<float>(&location,4);
        float z=pos[2]-field<float>(&location,8);
        float d=distance(z*z+(x*x+y*y));
        int offset=side==team ? 16 : 32;
        return weight(d,field<I32>(cfg,offset),field<float*>(cfg,offset+8));
    };
    I32 score=0;
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(mgr,i);
        if (!t || t==player || !active(t))
            continue;
        Unk_Vec4 posWs;
        if (field<U8>(t,0x648)) {
            BoundFrame frame;
            if (!GetSpawnBoundFrame(t,&frame,field<U32>(t,0x64c)))
                continue;
            posWs=frame.GetLocatorWs().m_pos;
        } else {
            if (sub_0384e30(t) || sub_0388d70(t))
                continue;
            auto* p=sub_07dbfd0(resolve(t,8));
            if (!p)
                continue;
            posWs=field<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        }
        score+=contribution(posWs,field<I32>(t,0x214));
    }
    Unk_NpcManagerAccess access;
    I32 count=access.m_pMgr->m_numNpc;
    for (I32 i=0;i<count;++i) {
        auto* p=sub_00c9250(access.m_pMgr,i);
        if (!p || (*(bool(***)(Process*))p)[0x6c0/8](p))
            continue;
        auto* handle=sub_03f5870(g_15d5d40,field<U32>(p,0xa8));
        if (handle)
            score+=contribution(field<BoundFrame>(p,0xd0).GetLocatorWs().m_pos,field<I32>(handle,16));
    }
    return score;
}

// @func 0x003f2e20
void sub_03f2e20(void* mgr)
{
    logEvent();
    char names[8][36];
    U32 count=0;
    auto& owner=field<Unk_NetPlayerTracker*>(mgr,0x58);
    for (int i=0;i<8;++i) {
        auto* t=tracker(mgr,i);
        if (!active(t))
            continue;
        memcpy(names[count++],(U8*)t+0x4d8,36);
        if (g_151dc30.sub_09a04a0(field<U32>(t,0x1e0))) {
            owner=t;
            if (local(t))
                sub_0418440(g_15dee08,true);
            break;
        }
    }
    if (host(mgr)) {
        sub_038c8e0(&g_15c2b44,sub_03f3420(mgr));
        sub_038c990(&g_15c2b44,count,names[0]);
        g_151dc30.sub_09a11b0(1);
    }
    bool ready=(*(bool(***)(void*))mgr)[5](mgr);
    if (!g_151f734[0xaa] || !ready)
        return;
    if (!owner)
        g_151dc18=1;
    if (!selectedRule(mgr) || !owner)
        return;
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_a0,sub_03f3440,owner);
    sub_03f3470();
    if (!host(mgr))
        return;
    sub_03f2cb0(mgr);
    logEvent();
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(mgr,i);
        if (active(t)) {
            sub_03f3490((U8*)t+0x2fc);
            logEvent();
        }
    }
    sub_03f34d0(mgr,~0u);
    sub_03f3600(g_15dcaf0);
    Unk_BoxedValue args[4]={};
    sub_0777390(&g_1642b90,0xdc05a69e,args,args+1,args+2,args+3);
}

// @func 0x003f8450
void sub_03f8450(void* mgr,I32 task,I32 subtask,I32 value,I32* frame,U32 spawnAll,U32 mode)
{
    field<I32>(mgr,0x5758)=task;
    field<I32>(mgr,0x575c)=subtask;
    field<I32>(mgr,0x5764)=value;
    field<U16>(mgr,0x59d0)=0;
    field<I32>(mgr,0x5754)=*frame;
    field<I32>(mgr,0x59fc)=-1;
    ++field<U32>(mgr,0x5a30);
    field<U16>(mgr,0x59dc)=0;
    auto* entry=selectedRule(mgr);
    auto* row=sub_03f8390(mgr)->entries+128*field<I32>(mgr,0x575c);
    for (int i=0;i<2;++i)
        if (auto* p=GetPlayer(i))
            sub_0380b20(p);
    if (mode!=1 && entry && row)
        sub_04f7bb0(g_15eed78,field<U32>(row,4),field<U32>(entry,0),0);
    sub_03cc510(g_15c3b60+0x68);
    sub_0a7f5c0(field<Unk_ProcessHandleRec*>(mgr,0x5798),field<U32>(mgr,0x57a0));
    if (auto script=field<U32>(row,0x38)) {
        auto* p=sub_07762f0(&g_1642b90,script,nullptr,nullptr,false,0xaec57b53,nullptr);
        field<Unk_ProcessHandleRec*>(mgr,0x5798)=p ? field<Unk_ProcessHandleRec*>(p,0x78) : nullptr;
        field<U32>(mgr,0x57a0)=p ? field<U32>(p,0x8c) : 0;
    }
    RECON_ASSERTF(field<void*>(row,0x18),"pSubtask->m_continue",GAME_MGR_FILE,"StartNetTask",0xe6e,"missing continue for %s\n",entry ? "" : "UNKNOWN");
    if (field<void*>(row,0x18)) {
        for (int i=0;i<8;++i) {
            auto* t=onlineSlot(mgr,i);
            if (active(t) && !field<U8>(t,0x510)) {
                bool dead=sub_0384e30(t);
                if (((U8)spawnAll || dead) && !IsMeLateJoining())
                    NetRespawn(t,sub_03f4ce0(mgr,t,field<I32>(mgr,0x5790)%2==1),false,nullptr);
            }
        }
    }
    if (!(U8)spawnAll) {
        alignas(16) U8 info[0x220];
        sub_07033f0(info,0x8d073ba9,0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
        for (int i=0;i<2;++i) {
            if (auto* p=field<void*>(mgr,0x48+8*i)) {
                Unk_BoxedValue ret,args[4]={};
                sub_0a71ca0(&ret,nullptr,0,0x1a7d22a8,field<Unk_ProcessHandleRec*>(p,8),
                    field<U32>(p,16),args,args+1,args+2,args+3);
            }
        }
    } else if (mode!=1 && row) {
        field<I32>(mgr,0x59d8)=3;
        if (auto* config=sub_03f2a10(mgr,row))
            field<I32>(mgr,0x59d8)=field<I32>(config,12);
        field<I32>(mgr,0x59f4)=field<I32>(row,0x34);
        field<I32>(mgr,0x59f8)=field<I32>(row,0x78);
        sub_03f8a80(mgr);
    }
    if (auto text=field<U32>(row,12))
        sub_0af3270(&g_181dd64,text,field<I32>(row,16));
}

// @func 0x003f98d0
void sub_03f98d0(void* mgr,Process*,U32 mode,const I32* frame)
{
    sub_03f9f60(mgr);
    sub_03fa0c0(g_15dcaf0);
    field<I32>(mgr,0x57a8)=3;
    field<I32>(mgr,0x57ac)=field<I32>(mgr,0x57b0)=0;
    field<I32>(g_151f734,0xbc)=0;
    field<U8>(mgr,0x59d1)=0;
    field<I32>(mgr,0x5a28)=0;
    field<I32>(mgr,0x5754)=*frame;
    memset((U8*)mgr+0x6a60,0,16);
    field<I32>(mgr,0x59fc)=-1;
    field<I32>(mgr,12)=0;
    if (!mode) {
        sub_03f8a80(mgr);
        field<I32>(g_15dee08,0x34)=field<I32>(mgr,0x5754);
        field<I32>(mgr,0x5738)=0;
    }
    logEvent();
    sub_03fb210();
    if (host(mgr))
        sub_03eda90(mgr);
    bool report=field<U8>(mgr,0x59d0);
    if (!mode)
        field<U32>(mgr,0x5a30)=0;
    I32 now=field<I32>(mgr,0x5754);
    sub_03f8450(mgr,field<I32>(mgr,0x5758),field<I32>(mgr,0x575c),field<I32>(mgr,0x5764),&now,1,mode);
    auto* stats=g_15c3b60+0x68;
    if (mode!=1 && field<I32>(mgr,0x578c)!=field<I32>(mgr,0x5790))
        sub_03d01a0(stats);
    field<I32>(mgr,0x578c)=field<I32>(mgr,0x5790);
    if (report) {
        for (int i=0;i<8;++i) {
            auto* t=onlineSlot(mgr,i);
            if (t && active(t)) {
                I32 f=field<I32>(mgr,0x5754);
                IncrementDcNetStat(stats,t,nullptr,0x052fabfe,1,(const Unk_ProcessFrames*)&f,0);
            }
        }
        sub_03cbd30(stats);
    }
    auto* list=sub_03f8390(mgr);
    I32 index=field<I32>(mgr,0x575c);
    auto* row=list && index>=0 && index<list->count ? list->entries+index*128 : nullptr;
    bool late=IsMeLateJoining();
    field<U8>(mgr,8)=!(row && !late && row[0x3c]) &&
        !sub_03fb210()->entries[field<I16>(mgr,0x5740)*0x78+0x62];
    field<U8>(mgr,0x5c38)=0;
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(mgr,i);
        field<I32>(t,0x270)=0;
        field<I32>(t,0x274)=field<I32>(mgr,0x5754)+300;
        if (local(t))
            sub_03830b0(t);
    }
    sub_09b3f50(g_156a480,false);
    sub_0055570(g_156a480,false);
    auto* p=field<void*>(mgr,0x48);
    auto id=sub_0648fa0(p && field<I32>(p,0x214) ? 10 : 9,nullptr);
    if (id)
        field<NdMusicManager*>(&g_1524a70,0x90)->sub_072adc0(id);
    field<I32>(mgr,0x24)=field<void*>(mgr,0x50)!=nullptr;
    if (!g_151dc18 && (field<I32>(g_15dee08,0x4a8)==1 || g_151f734[0xc9]))
        ++field<U32>(sub_03a6f50(g_15c1f80),0x360);
    field<I32>(mgr,0x663c)=0;
    sub_03fa0e0(mgr);
    memset((U8*)mgr+0x6aa0,0,0x30a);
}

// @func 0x003eb6c0
void sub_03eb6c0(void* mgr)
{
    field<void**>(mgr,0)=vt_14b2300+2;
    field<void*>(mgr,0x58)=nullptr;
    for (int i=0;i<8;++i)
        sub_0381170(tracker(mgr,i));
    field<U32>(mgr,0x5724)=0;
    field<U8>(mgr,0x5728)=0;
    memset((U8*)mgr+0x56e8,0,16);
    field<U32>(mgr,0x5754)=0;
    field<U64>(mgr,0x57a8)=0;
    field<U32>(mgr,0x57b4)=field<U32>(mgr,0x57b8)=0;
    field<U64>(mgr,0x59c8)=0;
    field<U32>(mgr,0x59d4)=0;
    memset((U8*)mgr+0x5794,0,16);
    field<I32>(mgr,0x59e0)=100;
    field<I32>(mgr,0x59e4)=60;
    field<I32>(mgr,0x59e8)=1;
    field<U8>(mgr,0x59ec)=0;
    field<U8>(mgr,0x59ed)=2;
    field<U8>(mgr,0x59ee)=0;
    field<U32>(mgr,0x59f0)=0;
    for (int i=0;i<64;++i) {
        field<void*>(mgr,0x6660+16*i)=nullptr;
        field<U32>(mgr,0x6668+16*i)=0;
    }
    memset((U8*)mgr+0x6a84,0,20);
    field<float>(mgr,0x5794)=-2.f;
    memset((U8*)mgr+0x48,0,16);
    for (int i=0;i<8;++i)
        field<I32>(tracker(mgr,i),0x500)=i;
    field<void*>(mgr,0x38)=nullptr;
    field<float>(mgr,0x28)=field<float>(mgr,0x2c)=1.f;
}

// @func 0x003f3870
Unk_NetPlayerTracker* AddOrUpdateNetPlayer(void* mgr,Unk_NetSession* session,void* member,U32 user,bool fake)
{
    int slot=-1;
    for (int pass=0;pass<2 && slot<0;++pass) {
        for (int i=0;i<8;++i) {
            auto* t=tracker(mgr,i);
            if (!fake && field<U32>(t,0x1e0)==field<U32>(member,0xe8) && field<U32>(t,0x1e4)==user) {
                slot=i;
                break;
            }
            if (!pass && valid(field<Unk_ProcessHandleRec*>(t,8),field<U32>(t,16)))
                continue;
            if (slot<0 && (!(**(I32(***)(void*))t)(t) || field<U8>(t,0x504)))
                slot=i;
        }
    }
    if (slot<0) {
        RECON_ASSERT(fake,"false",GAME_MGR_FILE,"AddOrUpdateNetPlayer",0x872);
        return nullptr;
    }
    auto* t=tracker(mgr,slot);
    auto* rec=field<Unk_ProcessHandleRec*>(t,8);
    auto id=field<U32>(t,16);
    if (valid(rec,id))
        sub_0a7f5c0(rec,id);
    auto* data=(const char*)g_151dc30.sub_09a1020((const char*)member);
    sub_0381680(t);
    field<U32>(t,0x4d0)=field<U32>(member,0xf0);
    field<U32>(t,0x1e0)=field<U32>(member,0xe8);
    field<U32>(t,0x4d4)=field<U32>(member,0xe4);
    auto* name=(char*)t+0x4d8;
    memcpy(name,member,36);
    field<U32>(t,0x1e4)=user;
    field<U8>(t,0x1e8)=fake;
    if (fake) {
        field<U32>(t,0x1e0)=g_151f730;
        g_151f730+=2;
    }
    auto* m=(Unk_NetSessionMember*)member;
    auto* alias=(char*)t+0x160;
    auto* display=(char*)t+0xe0;
    strncpy(alias,m->sub_09a1fd0(user,data),64);
    strncpy(display,m->sub_09a1fd0(user,data),64);
    if (fake) {
        sprintf(name,"FakeTracker-%d",slot);
        strncpy(alias,name,64);
        strncpy(display,name,64);
    }
    display[63]=0;
    auto* full=m->sub_09a1fd0(user,data);
    auto* p=sub_03f9400(g_15d5d40);
    bool tagged=p && field<U32>(p,0x40) && field<U32>(p,0x44)!=~0u && field<U32>(g_15dee08,0x4a8)==1;
    p=sub_03f9400(g_15d5d40);
    if (p && field<U32>(g_15dee08,0x4a8)==1 && field<I32>(p,0x44)>=0 && tagged)
        snprintf(display+64,64,"|@S||@R8080FF|%i|@RFFFFFF||@N| %s",1,full);
    else
        snprintf(display+64,64,"%s",full);
    display[127]=0;
    if (!fake) {
        if (session->sub_09a0490(field<U32>(member,0xe8)))
            field<Unk_NetPlayerTracker*>(mgr,0x48+8*(I32)user)=t;
        if (session->sub_09a04a0(field<U32>(member,0xe8)))
            field<Unk_NetPlayerTracker*>(mgr,0x58)=t;
    }
    return t;
}

// @func 0x003f7b00
void sub_03f7b00(void* mgr,void* event)
{
    if (!event)
        return;
    sub_03cd1d0(g_15c3b60+0x68,event);
    auto find=[&](U32 id)->Unk_NetPlayerTracker* {
        U32 slot=sub_03f4080(mgr,id);
        return slot==~0u ? nullptr : tracker(mgr,slot);
    };
    Unk_NetPlayerTracker *a=nullptr,*b=nullptr;
    auto first=field<U32>(event,0x30);
    if (field<U8>(event,0x54)&1)
        a=find(first);
    else
        sub_03f5870(mgr,first);
    auto second=field<U32>(event,0x34);
    const Unk_ProcessHandle* other=nullptr;
    if (field<U8>(event,0x54)&2)
        b=find(second);
    else
        other=sub_03f5870(mgr,second);
    if (a)
        for (int i=0;i<2;++i)
            if (b==field<void*>(mgr,0x48+8*i))
                g_151b7ec[i]=memberId(a);
    sub_03fb210();
    if ((!a || !local(a)) && b)
        local(b);
    if (a!=b && a && b && field<I32>(g_15dee08,0x4a8)!=2 &&
        field<I32>(a,0x214)==field<I32>(b,0x214)) {
        if (local(b) && !local(a)) {
            U32 total=0;
            for (U32 i=0;i<field<U32>(g_15c3b60,0x64c);++i) {
                auto* item=g_15c3b60+0x14e + i*20;
                if (field<U16>(item,0)==memberId(a) && field<U16>(item,2)==memberId(b))
                    ++total;
            }
            if (total && !(total&1)) {
                field<void*>(g_15d5d40,0x59c8)=a;
                sub_0310140(g_158d680,0xeef53bea);
            }
        } else {
            auto* data=(U8*)g_15c1f80+field<U32>(a,0x1e4)*0xf170;
            ++field<U32>(sub_03a6f50(data),0x368);
        }
    }
    if (a && local(a) && (!b || (a!=b && field<I32>(a,0x214)!=field<I32>(b,0x214)))) {
        alignas(16) U8 info[0x220];
        sub_07033f0(info,0x845fa614,0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
    }
    if (b && local(b)) {
        Unk_MgrEntry entry;
        sub_03fa480(&entry,0x8bf1e45d,field<I32>(event,0x38),field<I32>(event,0)/300.f);
        sub_03f82f0(mgr,entry);
    }
    if (a && local(a)) {
        auto* p=resolve(a,8);
        auto* q=b ? resolve(b,8) : other ? resolve((void*)other,0) : nullptr;
        if (p && q)
            sub_04f5b50(g_15eed78,q,p,field<U32>(event,0x38),(field<U32>(event,0x54)&4)!=0);
    }
}

// @func 0x003efa90
void sub_03efa90(void* mgr)
{
    if (IsMeLateJoining())
        return;
    auto* clock=g_156a480;
    auto* rate=(const float*)LookupPointer(0x64a8ce75);
    float hz=rate ? *rate : 15.f;
    for (int user=0;user<2;++user) {
        auto* p=GetPlayer(user);
        if (!p || (field<U8>(p,0x5f0)&2))
            continue;
        auto pos=field<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        auto range=[&](void* target) {
            float x=field<float>(target,0x20)-field<float>(&pos,0);
            float y=field<float>(target,0x24)-field<float>(&pos,4);
            float z=field<float>(target,0x28)-field<float>(&pos,8);
            return distance(z*z+(x*x+y*y));
        };
        U32 mask=0;
        for (int i=0;i<8;++i) {
            auto* t=onlineSlot(g_15d5d40,i);
            if (!active(t) || field<I32>(t,0x1e4))
                continue;
            float d=range(t);
            if (auto* paired=sub_03f02f0(g_15d5d40,t)) {
                float other=range(paired);
                if (other<d)
                    d=other;
            }
            float now=field<I32>(clock,0x250)/300.f;
            float& next=field<float>(t,0x514+4*user);
            if (now>=next) {
                mask|=1u<<i;
                float u=(d-15.f)/15.f;
                u=u>0.f ? u : 0.f;
                u=u<1.f ? u : 1.f;
                next=now+1.f/(u*(hz*0.5f)+(1.f-u)*hz);
            }
        }
        if (!mask)
            continue;
        sub_0425f30(p,mask);
        auto* iface=field<void*>(p,0x1178);
        if (auto* npc=sub_0095ba0((*(Process*(***)(void*))iface)[15](iface)))
            sub_0426af0(npc,mask);
        if (auto* linked=resolve(p,0xff8))
            sub_03d9360(linked,(Process*)p,mask);
    }

    auto** slots=field<U8**>(mgr,0x56e8);
    auto** it=slots;
    auto** end=field<U8**>(mgr,0x5718);
    auto* sentinel=slots[field<I32>(mgr,0x5724)];
    float times[2]={};
    U8* selected[2]={};
    while (it!=end && !*it)
        ++it;
    for (auto* node=*it;node!=sentinel;) {
        auto* npc=(Character*)resolve(node,0x18);
        if (npc && (field<U64>(npc,0xcd0)&0x4000) && !sub_009cde0(npc)) {
            float stamp=field<float>(node,0x30);
            for (int j=0;j<2;++j) {
                if (!selected[j] || times[j]>stamp) {
                    times[j]=stamp;
                    selected[j]=node+0x18;
                    break;
                }
            }
        }
        node=field<U8*>(node,0);
        while (!node)
            node=*++it;
    }
    for (auto* handle:selected) {
        if (!handle)
            continue;
        field<float>(handle,0x18)=field<I32>(g_15c2aa0,0x10)/300.f;
        auto* npc=(Character*)resolve(handle,0);
        U32 mask=0;
        for (int i=0;i<8;++i) {
            auto* t=onlineSlot(mgr,i);
            if (active(t) && !field<I32>(t,0x1e4))
                mask|=1u<<i;
        }
        if (mask)
            sub_0426af0(npc,mask);
    }
}

// @func 0x003eee00
void sub_03eee00(void* mgr)
{
    auto* config=selectedRule(mgr);
    bool normal=!config || field<U32>(config,12)<2;
    U32 lines[2]={};
    auto elapsed=[&]() { return field<I32>(g_156a480,0x250)-field<I32>(mgr,0x5754); };
    auto special=[]() {
        auto* row=rules(g_15d5d40);
        return row && (field<U32>(row,12)&~1u)==2;
    };
    if (elapsed()>900) {
        for (int user=0;user<2;++user) {
            auto* t=field<void*>(mgr,0x48+user*8);
            if (!t)
                continue;
            I32 team=field<I32>(t,0x214);
            resolve(t,8);
            I32 prev=field<I32>(mgr,0x6a60+team*4);
            I32 now=sub_03ef8b0(team);
            prev-=field<I32>(mgr,0x6a60+(!team)*4);
            now-=sub_03ef8b0(!team);
            I32 small=special() ? 1 : 500;
            I32 large=special() ? 5 : 1000;
            I32& state=field<I32>(mgr,0x6a68+4*user);
            auto message=[&](U32 id) {
                auto* ui=(Unk_NdMessageManager*)(g_15ffd10+user*0x1d0);
                sub_0842020(ui,true);
                sub_0841560(ui,id);
            };
            U32 script=0;
            if (prev<=0 && now>0 && state!=3) {
                message(normal ? 0xc4685c70 : 0xef14b5eb);
                state=3;
                script=0xbdb3cfe5;
            } else if (prev>=0 && now<0 && state!=1) {
                message(normal ? 0x05a0308e : 0x2edcd915);
                state=1;
                script=0x3e990957;
            } else if (prev>small && now>0 && now<=small && state!=2) {
                message(0xba60f207);
                state=2;
                lines[team]=0x086a409a;
            } else if (prev < -small && now<0 && now>=-small && state!=4) {
                message(normal ? 0xe6c9f3f6 : 0x02ea5fd2);
                state=4;
                lines[team]=0x54c3416b;
            } else if (now>=large && prev<large && state!=5) {
                state=5;
                if (elapsed()>36000)
                    lines[team]=0x994f247c;
            } else if (now<=-large && prev > -large && state!=6) {
                state=6;
                if (elapsed()>36000)
                    lines[team]=0x58874882;
            } else
                continue;
            if (script) {
                alignas(16) U8 info[0x220];
                sub_07033f0(info,script,0);
                sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
            }
            logEvent();
        }
    }
    for (U32 team=0;team<2;++team) {
        field<I32>(mgr,0x6a60+4*team)=sub_03ef8b0(team);
        if (!lines[team])
            continue;
        Character* actors[8];
        U32 count=0,total=0;
        for (int i=0;i<8;++i) {
            auto* t=onlineSlot(g_15d5d40,i);
            if (!t || field<U32>(t,0x214)!=team || !active(t))
                continue;
            ++total;
            auto* p=resolve(t,8);
            if (!p)
                continue;
            auto** methods=*(bool(***)(Process*))p;
            if (!methods[0x6c0/8](p) && !methods[0x6c8/8](p))
                actors[count++]=(Character*)p;
        }
        if (count) {
            auto* speaker=actors[sub_0c6f800()%count];
            logEvent();
            FactEntry entries[16];
            FactDictionary dict={entries,16,0};
            Unk_BoxedValue number={};
            number.m_value=total;
            number.m_type=2;
            FactEntry size(0x7cb84109,number);
            sub_0007480(&dict,&size);
            sub_0017270(g_1565d90,lines[team],speaker,&dict,&g_16207d0,nullptr);
        }
    }
}

// @func 0x003f1eb0 sym=_Z11sub_03f1eb0Pvjjjjj
void sub_03f1eb0(void* mgr,U32 load,U32 reset,U32 phase,U32,U32)
{
    auto* cfg=selectedRule(mgr);
    field<U32>(mgr,0x6dac)=phase;
    if (cfg && ((I32)phase>1 || (U8)load!=1)) {
        Unk_AllocContext ctx={0x12};
        if (U32 module=field<U32>(cfg,0x54)) {
            if (!(U8)load)
                sub_0bbe3d0(module,false);
            else if (!sub_0bbe9d0(module)) {
                logEvent();
                sub_0bbe000(module,&ctx);
            }
        }
        if (auto* tasks=(const Table*)sub_03eda90(mgr)) {
            auto visit=[&](I32 index) {
                if (index>=tasks->count)
                    return;
                auto* scripts=field<const Table*>(tasks->entries,index*40+24);
                if (!scripts)
                    return;
                for (int i=0;i<scripts->count;++i) {
                    auto& id=field<U32>(scripts->entries,128*i+0x38);
                    if (!(U8)load)
                        sub_0bbf160(id);
                    else if (!sub_0bbe9d0(id)) {
                        logEvent();
                        sub_0bbf0b0(id,&ctx);
                    }
                }
            };
            I32 next=field<I32>(mgr,0x5784);
            if ((U8)load)
                visit(next==-1 ? field<I32>(mgr,0x5758) : next);
            else {
                for (int i=0;i<field<I32>(mgr,0x5760);++i) {
                    I32 index=field<I32>(mgr,0x5768+i*4);
                    if (index>=0)
                        visit(index);
                }
                if (field<I32>(mgr,0x5788)!=-1)
                    visit(field<I32>(mgr,0x5788));
                if (next!=-1)
                    visit(next);
            }
        }
    }
    sub_0794cd0(g_1524a70.field_40);
    if ((U8)load) {
        sub_0372ff0(g_15965c0,1);
        sub_0372ee0(g_15965c0);
        sub_03e9f10(g_15d38c0);
        g_15d38c0[0x2410]=(U8)load;
    } else {
        if ((U8)reset) {
            sub_03e9ef0(g_15d38c0);
            sub_03e98c0(g_15d38c0);
            sub_0372fd0(g_15965c0);
        }
        g_15d38c0[0x2410]=0;
        if ((U8)reset)
            sub_037fcb0(g_1598730);
    }
    auto want=[](const char* name,bool actor,int flag) {
        auto* registry=g_1524a70.field_40;
        WantLoadInfo info(name);
        if (flag>=0)
            info.m_flags=(info.m_flags&~1)|flag;
        if (actor)
            AddActorWantLoad(registry,&info);
        else
            sub_0794650(registry,&info);
    };
    auto list=[&](const Table* items,bool actor,int flag) {
        if (items)
            for (int i=0;i<items->count;++i)
                want(field<const char*>(items->entries,i*16),actor,flag);
    };
    list((const Table*)LookupPointer(0x2395b0f7),true,-1);
    list((const Table*)LookupPointer(0xbce10970),false,-1);
    if (!(U8)load) {
        sub_0372ee0(g_15965c0);
        sub_0794bc0(g_1524a70.field_40,"menu",false);
    } else {
        bool flag=(sub_03f6e60(mgr) || field<I32>(mgr,0x57a8)==2) && phase==2;
        if ((I32)phase>0) {
            auto key=field<U32>(cfg,4);
            auto* entry=((const Table*)LookupPointer(0x0dec97a4))->entries;
            while (field<U32>(entry,0)!=key)
                entry+=128;
            want(field<const char*>(entry,0x28),false,flag);
            list(field<const Table*>(entry,0x40),false,flag);
            if (auto* tasks=(const Table*)sub_03eda90(mgr)) {
                I32 index=field<I32>(mgr,0x5758);
                list(field<const Table*>(tasks->entries,index*40+32),false,flag);
                index=field<I32>(mgr,0x5784);
                if (index!=-1 && index<tasks->count)
                    list(field<const Table*>(tasks->entries,index*40+32),false,flag);
            }
            if ((I32)phase>=2) {
                sub_037e8d0(g_1598730);
                for (int i=0;i<8;++i) {
                    auto* t=tracker(mgr,i);
                    if (active(t))
                        sub_03fd190(sub_0383e90(t));
                }
                sub_037ef00(g_1598730);
            }
        }
    }
    field<U8>(field<void*>(&g_1524a70,0x48),0x8526a)=1;
}

// @func 0x003f0640
void AssignTeams(void* mgr)
{
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(mgr,i);
        logEvent();
        if (active(t)) {
            logEvent();
            g_151dc30.sub_09a1020((const char*)t+0x4d8);
        }
    }
    I32 teams=sub_03ee440(mgr);
    U32 players=0;
    for (int i=0;i<8;++i)
        players+=active(tracker(mgr,i));
    if (teams==1) {
        int position=0;
        for (int i=0;i<8;++i) {
            auto* t=onlineSlot(mgr,i);
            if (active(t))
                AssignTeam(t,0,0,position++);
        }
    } else if (teams>1) {
        void* sorted[8]={};
        U32 count=0;
        I32 mode=field<I32>(g_15dee08,0x4a8);
        for (int i=0;i<8;++i) {
            auto* t=onlineSlot(mgr,i);
            if (!field<U8>(t,0xe0) || field<U8>(t,0x504))
                continue;
            field<U32>(t,0x1ec)=sub_038d170(&g_15c2b44,(const char*)t+0x4d8);
            field<U32>(t,0x208)=1;
            field<U32>(t,0x20c)=field<U32>(t,0x200);
            field<U32>(t,0x210)=0;
            auto* stats=sub_03cdaf0(g_15c3b60+0x3f78,t);
            field<I32>(t,0x204)=*(signed char*)stats;
            sorted[count++]=t;
        }
        U32 capacity=(count+teams-1)/teams;
        auto accumulate=[](void* a,void* b) {
            ++field<U32>(a,0x208);
            field<U32>(a,0x20c)+=field<U32>(b,0x200);
            field<U32>(a,0x210)+=field<U32>(b,0x204);
        };
        for (U32 i=0;i<count;++i) {
            auto* a=sorted[i];
            for (U32 j=i+1;j<count;++j) {
                auto* b=sorted[j];
                if (mode==2) {
                    if (!field<U8>(a,0x238) || field<U8>(a,0x238)!=field<U8>(b,0x238))
                        continue;
                } else if (mode!=1 || field<U32>(a,0x1ec)!=field<U32>(b,0x1ec))
                    continue;
                accumulate(a,b);
                accumulate(b,a);
            }
        }
        if (count>=2) {
            ScopedTempAllocator temp("",0,"");
            auto* stack=new I32[2*count];
            sub_03ff9c0(sorted,count,sub_03f1500,stack,count*8);
        }
        for (U32 i=0;i<count;++i)
            logEvent();

        Unk_NetPlayerTracker* roster[2][8]={};
        U32 size[2]={},score[2]={},rating[2]={};
        for (U32 i=0;i<count;++i) {
            auto* a=sorted[i];
            if (!a)
                continue;
            U32 group=field<U32>(a,0x208);
            U32 best=sub_0c6f800()%teams;
            for (int j=0;j<teams;++j)
                if (size[j]+group<=capacity && (score[j]<=score[best] || size[best]+group>capacity))
                    best=j;
            for (U32 j=0;j<count;++j) {
                auto* b=sorted[j];
                if (!b)
                    continue;
                if (mode==2 && j!=i && (!field<U8>(b,0x238) || field<U8>(b,0x238)!=field<U8>(a,0x238)))
                    continue;
                if (mode==1 && field<U32>(b,0x1ec)!=field<U32>(a,0x1ec))
                    continue;
                score[best]+=field<U32>(b,0x200);
                rating[best]+=field<U32>(b,0x204);
                roster[best][size[best]++]=(Unk_NetPlayerTracker*)b;
                sorted[j]=nullptr;
            }
        }
        if (mode==1 || !g_151f734[0x5d] || sub_037cd90()) {
            U32 least=sub_0c6f800()%teams;
            U32 most=sub_0c6f800()%teams;
            for (;;) {
                for (int i=0;i<teams;++i) {
                    if (size[i]<size[least]) least=i;
                    if (size[i]>size[most]) most=i;
                }
                if (size[most]-size[least]<2)
                    break;
                roster[least][size[least]++]=roster[most][--size[most]];
            }
        }
        U8 order[2]={0,1};
        I32 preferred=field<I32>(g_151f734,0x60);
        if (preferred>=0 && preferred<teams) {
            for (int i=0;i<teams;++i) {
                if (i==preferred)
                    continue;
                for (U32 j=0;j<size[i];++j) {
                    if (roster[i][j] && relay(roster[i][j])) {
                        order[preferred]=i;
                        order[i]=preferred;
                        break;
                    }
                }
            }
        }
        U32 assigned=0;
        for (int i=0;i<teams;++i) {
            U32 k=order[i];
            for (U32 j=0;j<size[k];++j) {
                logEvent();
                AssignTeam(roster[k][j],i,0,j);
            }
            assigned+=size[k];
        }
        for (int i=0;i<8;++i) {
            auto* t=tracker(mgr,i);
            RECON_ASSERT(!active(t) || field<I32>(t,0x214)>=0 || field<U8>(t,0x1e8),
                "!pTracker->IsActive() || pTracker->m_team >= 0 || pTracker->m_isFake",GAME_MGR_FILE,"AssignTeams",0x69d);
        }
        RECON_ASSERT(assigned==players,"totalAssignedPlayers == numPlayers",GAME_MGR_FILE,"AssignTeams",0x6a0);
    }
    for (int i=0;i<8;++i) {
        auto* t=onlineSlot(mgr,i);
        if (active(t)) {
            RECON_ASSERT(field<I32>(t,0x214)<2,"pTracker->m_team < NetInfo::kMaxNetTeams",GAME_MGR_FILE,"AssignTeams",0x6b4);
            RECON_ASSERT(field<I32>(t,0x214)>=0 || field<U8>(t,0x1e8),"pTracker->m_team >= 0 || pTracker->m_isFake",GAME_MGR_FILE,"AssignTeams",0x6b5);
        }
    }
}

// @func 0x003eccb0
void sub_03eccb0(void* mgr)
{
    if (field<U8>(sub_09b0ec0(g_1524a70.field_00),0x1cc)&8)
        sub_03ecc20();
    if (g_151f734[0x64] && (field<U8>(g_156a480,0x910)&0x80))
        field<U32>(mgr,0x57b8)=field<U32>(g_156a480,0x130);
    for (int i=0;i<8;++i) {
        auto* t=tracker(mgr,i);
        if (active(t))
            sub_0384a40(t);
    }
    if (g_151f734[0x59] && !sub_037cd90())
        return;
    auto* cfg=selectedRule(mgr);
    U32 type=cfg ? field<U32>(cfg,12) : 0;
    auto frame=[]() { return field<I32>(g_156a480,0x250); };
    if (!type && !field<U8>(mgr,0x59d1) && sub_03f4b10(mgr)) {
        U32 result=0xfc232dae;
        for (int i=0;i<8;++i) {
            auto* t=tracker(mgr,i);
            if (!active(t))
                continue;
            bool dead=sub_0384e30(t) && frame()>=field<I32>(t,0x270);
            bool expired=sub_0388d70(t) && frame()>=field<I32>(t,0x268);
            if (!dead && !expired) {
                result=0x9d0c60a4;
                break;
            }
        }
        field<U32>(mgr,0x5a28)=result;
        field<U32>(mgr,0x5a2c)=0;
        sub_03d98c0();
        field<U8>(mgr,0x59d1)=1;
        field<I32>(mgr,0x59d4)=frame();
        return;
    }
    auto* tasks=(const Table*)sub_03eda90(mgr);
    auto& task=field<I32>(mgr,0x5758);
    auto& subtask=field<I32>(mgr,0x575c);
    auto& index=field<I32>(mgr,0x5764);
    auto* steps=tasks ? field<const Table*>(tasks->entries,task*40+24) : nullptr;
    auto* script=resolve(mgr,0x5798);
    bool ready=true;
    for (int i=0;i<8;++i)
        ready&=sub_03849f0(onlineSlot(mgr,i));
    if (!steps || !tasks || !script || frame()-field<I32>(mgr,0x5754)<=900 || !ready)
        return;
    if (I32 reason=sub_03edb60(mgr)) {
        U32 now=field<U32>(g_15c2aa0,0x10);
        sub_03d7c10(reason,&now,-1);
        return;
    }
    I32 leader=topStat(mgr,0x23fc);
    I32 score=leader<0 ? -1 : field<I32>(g_15c3b60,0x23fc+leader*0x24c);
    U32 state=field<U32>(script,0xec);
    bool advance=field<U8>(mgr,0x59d1) && frame()-field<I32>(mgr,0x59d4)>600;
    advance=advance || state==0x17ee2ac8 || g_151f734[0x83];
    I32 limit=field<I32>(g_151f734,0xd0);
    if (limit<0)
        limit=field<I32>(mgr,0x59e0);
    I32 duration=field<I32>(mgr,0x59fc);
    if (duration<0)
        duration=field<I32>(mgr,0x59e4);
    bool timeout=duration>0 && (!g_151f734[0x58] || sub_037cd90()) &&
        frame()-field<I32>(mgr,0x5754)>(I32)(duration*300.f);
    I32 remaining=sub_03eddf0(mgr,0);
    I32 winner=sub_03edf70(mgr,0);
    I32 lives[2]={};
    for (int team=0;team<2;++team) {
        for (int i=0;i<8;++i) {
            auto* t=onlineSlot(mgr,i);
            if (active(t) && field<I32>(t,0x214)==team && !sub_0384e30(t))
                ++lives[team];
        }
        lives[team]+=field<I32>(mgr,0x59f4+team*4);
    }
    bool survival=(type|1u)==3;
    bool left=(survival || type==4) && remaining!=-1;
    I32 mode=field<I32>(g_15dee08,0x4a8);
    bool finish=g_151f734[0x82] || state==0x2061c32f || (limit>=0 && score>=limit) || timeout ||
        (survival && (winner!=-1 || (!lives[0] && !lives[1]))) || (mode!=2 && left);
    if (advance) {
        g_151f734[0x83]=0;
        sub_03d9650(task,subtask,index,2);
        return;
    }
    if (!finish || field<U8>(mgr,0x59d1))
        return;
    for (int i=0;i<9;++i)
        logEvent();
    g_151f734[0x82]=0;
    I32 round=field<I32>(mgr,0x578c);
    if (subtask<steps->count-1) {
        sub_03d9540(false,-1,round);
        sub_03d9650(task,subtask+1,index,0);
        logEvent();
        return;
    }
    if (survival) {
        leader=sub_03eddf0(mgr,1);
        if (leader==-1)
            leader=sub_03edf70(mgr,1);
        if (leader==-1)
            leader=lives[0]==lives[1] ? -1 : (lives[0]<lives[1]);
    }
    logEvent();
    sub_03d9540(true,leader,field<I32>(mgr,0x578c)+1);
    I32 rounds=field<I32>(mgr,0x59e8);
    if (rounds>7)
        rounds=7;
    I32 best=topStat(mgr,0x2404);
    I32 wins=best<0 ? -1 : field<I32>(g_15c3b60,0x2404+best*0x24c);
    if ((mode!=2 && left) || round+1==rounds || wins>=(I32)__builtin_ceilf(0.5f*rounds)) {
        U32 now=field<U32>(g_15c2aa0,0x10);
        if (field<I32>(g_15ff120,0x5e4)>0)
            best=field<I32>(mgr,0x20);
        else if (left)
            best=remaining;
        sub_03d7c10(3,&now,best);
        return;
    }
    I32 n=field<I32>(mgr,0x5760);
    sub_03d7d00(leader,field<I32>(mgr,0x578c));
    if (n>0) {
        if (++index>=field<I32>(mgr,0x5760))
            index=0;
        sub_03d9650(field<I32>(mgr,0x5768+index*4),0,index,3);
    } else if (++task>=tasks->count)
        sub_03d9650(task+1,0,index,3);
    logEvent();
}
