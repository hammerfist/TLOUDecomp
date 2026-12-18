// t1ps4/src/game/net/net-clan-manager.cpp (TU 405, 0x394a90..0x39cce6, 82 functions).
// Reconstructed by net8. Path and names from assertions including
// GetCurrentMissionGoalNext at 0x39531d and ProcessClanDay at 0x397b9b.
#include "unk/net-clan-manager.h"

using namespace Unk_Clan;

// @func 0x00394a90
void sub_0394a90(I32 index)
{
    constexpr float pi = 3.14159265358979323846f;
    float jitter = sub_0c6f700();
    float radius = __builtin_sqrtf(sub_0c6f700()*0.25f+float(index/8%4)*0.25f);
    float angle = float(index%8)*pi*0.25f + pi*jitter*0.25f;
    g_159a1e0[index] = {_FSin(angle,1)*radius,_FSin(angle,0)*radius};
    float phase = sub_0c6f700()*pi;
    radius = sub_0c6f700()*0.25f;
    angle = phase+phase;
    g_159a9e0[index] = {_FSin(angle,1)*radius,_FSin(angle,0)*radius};
}

// @func 0x00394bf0
Unk_ClanPosition sub_0394bf0(I32 index)
{
    return g_159a1e0[index];
}

// @func 0x00394c00
void sub_0394c00(void* mgr)
{
    at<I32>(mgr,0x50) = 0;
    __builtin_memset((U8*)mgr+0x40,0,12);
    __builtin_memset((U8*)mgr+0x58,0,12);
    __builtin_memset((U8*)mgr+0x78,0,0x80);
    __builtin_memset((U8*)mgr+0x104,0,0x10);
    __builtin_memset((U8*)mgr+0xf8,0xff,12);
    for (I32 i=0; i<256; ++i)
        sub_0394a90(i);
    at<I32>(mgr,0x114) = rand();
    at<float>(mgr,0x118) = (sub_0c6f700()-0.5f)+1.0f;
    at<I32>(mgr,0x74) = 0;
}

// @func 0x00394ce0
void sub_0394ce0(void* mgr)
{
    at<I32>(mgr,0x11c) = 0;
    at<I32>(mgr,0x124) = 0;
    at<U8>(mgr,0x128) = 0;
    at<I32>(mgr,0x3b0) = 0;
    at<U8>(mgr,0x34c) = 0;
    at<U8>(mgr,0x2b4) = 0;
    at<U8>(mgr,0x2b5) = 0;
    at<U8>(mgr,0x2b6) = 0;
    at<I32>(mgr,0x3b4) = 0;
    __builtin_memset((U8*)mgr+4,0,0x3c);
}

// @func 0x00394d40
void sub_0394d40(void* mgr)
{
    stat(0x1bd0) = 0;
    stat(0x1bd4) = 0;
    at<I32>(mgr,0xf8) = -1;
    // +0xfc is cleared as one 8-byte block (qword store at 0x394d7f).  INFERRED: an 8-byte member.
    __builtin_memset((U8*)mgr+0xfc,0xff,8);
}

// @func 0x00394d90
void sub_0394d90(void* mgr,I32 useFriends)
{
    ScopedTempAllocator scope("",0,"");
    auto* data = vars();
    I32 initial = at<I32>(data,4);
    stat(0x1bd0) = 0;
    stat(0x1bd4) = 0;
    __builtin_memset((U8*)mgr+0xf8,0xff,12);
    stat(0xa38) = initial;
    I32 slot = 0;
    if (U8(useFriends)) {
        g_16e45e0.sub_098ca10();
        while (slot<512 && slot<g_16e45e0.m_numFriends) {
            U64 id = g_16e45e0.sub_098b030(slot)->m_id;
            sub_03a7c10((Unk_NetPlayerData*)g_15c1f80,slot++,&id);
        }
        g_16e45e0.sub_098c2d0();
    }
    for (; slot<512; ++slot) {
        U64 id = U32(rand());
        id |= U64(rand())<<32;
        sub_03a7c10((Unk_NetPlayerData*)g_15c1f80,slot,&id);
    }
    for (I32 i=0; i<16; ++i) {
        stat(0x1a4c+4*i) = 0;
        stat(0x1a90+4*i) = 0;
        stat(0x1b24+4*i) = 0;
        stat(0x1ae0+4*i) = 0;
    }
    for (I32 i=0; i<64; ++i)
        progress(i) = 0;
    if (U8(useFriends) && !stat(0x1bbc)) {
        ++stat(0x1cf8);
        ++stat(0x1d00);
        ++stat(0x1d10);
    }
    stat(0x1bbc) = 1;
    stat(0x1ad4) = 0;
    stat(0x1be8) = 0;
    stat(0x1bec) = 0;
    stat(0x1bc0) = 0;
    stat(0x1bc4) = 0;
    I32 low = at<I32>(data,0x4c), high = at<I32>(data,0x50);
    I32 next = low==high ? high : low+rand()%(high-low);
    stat(0x1bf0) = next;
    stat(0x1df4) = 0;
    stat(0x1e20) = 0;
    stat(0x1e28) = 0;
    auto* list = (List*)lookup(at<U32>(data,0xa4));
    I32 draw = rand();
    I32 option = at<I32>(g_151f734,0xdc);
    stat(0x1e48) = 1+(option>0 ? option-1 : draw)%(list->count-1);
    stat(0x1e30) = initial;
    stat(0x1a48) = at<I32>(data,0);
    sub_03a5e30(g_15c1f80);
    at<I32>(mgr,0x124) = 0;
    at<I32>(mgr,0x11c) = 0;
    __builtin_memset((U8*)mgr+0x2b4,0,3);
}

// @func 0x00395170
void sub_0395170(void*, void* mission)
{
    I32 index = missionIndex(mission);
    if (index>=0)
        ++progress(index);
}

// @func 0x003951d0
I32 sub_03951d0(void*, void* mission, I32 offset)
{
    I32 index = missionIndex(mission);
    if (index<0) {
        RECON_ASSERT(false,"false && \"Couldn't find mission??\"",CLAN_FILE,"GetCurrentMissionGoal",0xff);
        return -1;
    }
    I32 goal = progress(index)+offset;
    I32 count = at<I32>(mission,0x20);
    return at<I32*>(mission,0x18)[goal<count ? goal : count-1];
}

// @func 0x003952a0
I32 GetCurrentMissionGoalNext(void*, void* mission, I32 offset)
{
    I32 index = missionIndex(mission);
    if (index<0) {
        RECON_ASSERT(false,"false && \"Couldn't find mission??\"",CLAN_FILE,"GetCurrentMissionGoalNext",0x11c);
        return -1;
    }
    I64 start = I64(progress(index))+offset;
    for (I64 i=start; i<start+3; ++i) {
        I32 count = at<I32>(mission,0x20);
        if (i>=count)
            return at<I32*>(mission,0x18)[count-1];
        I32 value = stat(0x1bcc);
        I32 target = at<I32*>(mission,0x18)[i];
        if (value<target)
            return target;
    }
    return at<I32*>(mission,0x18)[start+2];
}

// @func 0x003953f0
I32 sub_03953f0(void* mgr, U32 id)
{
    if (!id && current())
        id = at<U32>(current(),0);
    void* mission = sub_0395610(mgr,id);
    auto* list = missions();
    for (I32 i=0; i<list->count; ++i) {
        if (at<U32>(list->entry(i,0x28),0)==id) {
            I32 value = progress(i);
            I32 count = at<I32>(mission,0x20);
            return value<count ? value : count-1;
        }
    }
    return 0;
}

// @func 0x00395590
void* sub_0395590(void*)
{
    return current();
}

// @func 0x00395610
void* sub_0395610(void*, U32 id)
{
    auto* list = missions();
    // Q14: Walk the mission rows by pointer and form the result from the matching index.
    auto* entry = list->data;
    for (I64 i=0; i<list->count; ++i, entry+=0x28) {
        if (at<U32>(entry,0)==id)
            return list->data + i*0x28;
    }
    return nullptr;
}

// @func 0x00395680
void sub_0395680(void*)
{
    // The only remaining effect of the loop is the repeated profile lookup.
    for (I32 i=0; i<population(); ++i) {}
}

// @func 0x003956d0
I32 sub_03956d0(void*)
{
    return dailyValue(0x58);
}

// @func 0x00395830
I32 sub_0395830(void*)
{
    return dailyValue(0x60);
}

// @func 0x00395990
I32 sub_0395990(void* mgr)
{
    I32 i = randomMember([](I32 j){ return !bit(0x691,j) && !bit(0x6b6,j); });
    if (i>=0) {
        if (bit(0x6a2,i))
            ++at<I32>(mgr,0x70);
        if (bit(0x6b6,i))
            ++at<I32>(mgr,0x6c);
        else
            flagChange(mgr,i,0x6b6,0x5c,true);
    }
    return i;
}

// @func 0x00395b30
I32 sub_0395b30(void* mgr,bool allow)
{
    I32 i = randomMember([allow](I32 j){ return !bit(0x691,j) && (allow || !bit(0x6a2,j)); });
    if (i>=0) {
        if (bit(0x6b6,i))
            ++at<I32>(mgr,0x70);
        if (bit(0x6a2,i))
            ++at<I32>(mgr,0x68);
        else
            flagChange(mgr,i,0x6a2,0x60,true);
    }
    return i;
}

// @func 0x00395d70
I32 sub_0395d70(void* mgr)
{
    I32 i = randomMember([](I32 j){ return !bit(0x691,j) && bit(0x6b6,j); });
    if (i>=0)
        flagChange(mgr,i,0x6b6,0x5c,false);
    return i;
}

// @func 0x00395ef0
I32 sub_0395ef0(void* mgr)
{
    I32 i = randomMember([](I32 j){ return !bit(0x691,j) && bit(0x6a2,j); });
    if (i>=0)
        flagChange(mgr,i,0x6a2,0x60,false);
    return i;
}

// @func 0x00396070
I32 sub_0396070(void* mgr)
{
    I32 living = 0, sick = 0, hungry = 0;
    for (I32 j=0; j<population(); ++j) {
        if (bit(0x691,j))
            continue;
        ++living;
        sick += bit(0x6a2,j);
        hungry += bit(0x6b6,j);
    }
    I32 i = selectMember(sick ? sick : hungry ? hungry : living,[=](I32 j) {
        return !bit(0x691,j) && (sick ? bit(0x6a2,j) : !hungry || bit(0x6b6,j));
    });
    if (i>=0)
        flagChange(mgr,i,0x691,0x58,true);
    return i;
}

// @func 0x00396380
bool sub_0396380(void*,I32 index)
{
    return g_16e45e0.sub_098bcf0() && friendIndex(index)>=0;
}

// @func 0x00396410
I32 sub_0396410(void* mgr)
{
    I32 n = population();
    ++at<I32>(mgr,0x64);
    ++stat(0x1df4);
    if (n<=511) {
        stat(0xa38) = n+1;
        mark(mgr,n);
        if (g_16e45e0.sub_098bcf0() && at<I32>(mgr,0x3b4)<=7) {
            I32 j = friendIndex(n);
            if (j>=0) {
                I32& saved = at<I32>(mgr,0x3b4);
                at<I32>(mgr,0x3b8+4*saved++) = j;
            }
        }
        return n;
    }
    for (I32 i=0; i<n; ++i) {
        if (!bit(0x691,i))
            continue;
        U64 id = U32(rand());
        id |= U64(rand())<<32;
        sub_03a7c10((Unk_NetPlayerData*)g_15c1f80,i,&id);
        U32 mask = ~(1u<<(i&31));
        word(0x691,i) &= mask;
        word(0x6a2,i) &= mask;
        word(0x6b6,i) &= mask;
        mark(mgr,i);
        return i;
    }
    return -1;
}

// @func 0x003965f0
I32 sub_03965f0(void* mgr)
{
    return selectFriend(mgr,0,false);
}

// @func 0x00396880
I32 sub_0396880(void* mgr)
{
    return selectFriend(mgr,0x6b6,false);
}

// @func 0x00396b50
I32 sub_0396b50(void* mgr)
{
    return selectFriend(mgr,0x6b6,true);
}

// @func 0x00396e20
I32 sub_0396e20(void* mgr)
{
    return selectFriend(mgr,0x6a2,false);
}

// @func 0x003970f0
I32 sub_03970f0(void* mgr)
{
    return selectFriend(mgr,0x6a2,true);
}

// @func 0x003973c0
I32 sub_03973c0(void* mgr)
{
    I32 count = 0;
    for (int i=0; i<8; ++i)
        count += __builtin_popcountll(at<U64>(mgr,0x78+i*8));
    return count;
}

// @func 0x00397420
const char* GenerateStatusString(I32 seed, const char* name, U32 key)
{
    auto* list = (List*)lookup(key);
    RECON_ASSERT(list,"pStringList",CLAN_FILE,"GenerateStatusString",0x3ed);
    char buffer[256];
    U32 text = ((U32*)list->data)[seed%list->count];
    sub_0be51e0(&g_1a89460,buffer,256,text,name,nullptr,nullptr);
    sub_0c84ff0(0x16,1);
    sub_0c84ff0(0x16,0);
    return sub_031e190("%s",buffer);
}

// @func 0x00397500
void sub_0397500(void* mgr, int index, const char** text)
{
    I32 seed = I32(float(index)*at<float>(mgr,0x118))+at<I32>(mgr,0x114);
    U32 key;
    if (bit(0x691,index))
        key = 0xb03afef4;
    else if (bit(0x6a2,index))
        key = 0x32b79f4a;
    else if (bit(0x6b6,index))
        key = 0x56c32bde;
    else {
        seed = rand();
        key = 0x2420188b;
    }
    *text = GenerateStatusString(seed,GetClanMemberName(g_15c1f80,index),key);
}

// @func 0x003975d0
void sub_03975d0(void* mgr, I32 ordinal, const char** text)
{
    I32 n = at<I32>(g_15c1f80,0xb00);
    for (I32 i=0; i<n; ++i) {
        if ((at<U64>(mgr,0x78+8*(i>>6))>>(i&63))&1) {
            if (!ordinal)
                return sub_0397500(mgr,i,text);
            --ordinal;
        }
    }
}

// @func 0x00397620 sym=_Z14ProcessClanDayPvii
void ProcessClanDay(void* mgr,I32 supplies,I32 bonus)
{
    float& multiplier = at<float>(g_15d5d40,0x2c);
    float& rate = at<float>(g_15d5d40,0x28);
    bool advance = !(rate*multiplier>1.6f);
    if (!sub_0398790(mgr))
        return;
    auto* data = vars();
    __builtin_memset((U8*)mgr+0xb8,0,64);
    at<I32>(mgr,0x114) = rand();
    at<float>(mgr,0x118) = (sub_0c6f700()-0.5f)+1.0f;
    sub_04063a0(g_15dd3b0,0);
    __builtin_memset((U8*)mgr+0x78,0,64);
    at<I32>(mgr,0x44) = supplies;
    at<I32>(mgr,0x4c) = bonus;
    I32 extra = I32(float(bonus)*at<float>(data,0x20));
    at<I32>(mgr,0x48) = extra;
    at<I32>(mgr,0x40) = sub_03956d0(mgr);
    at<I32>(mgr,0x50) = sub_0395830(mgr);
    at<I32>(mgr,0x3b0) = at<I32>(mgr,0x3b4) = 0;
    if (advance)
        ++stat(0x1ad4);
    stat(0x1bb8) += supplies+extra;
    I32 day = stat(0x1ad4);
    if (day>stat(0x1ad8)) {
        day = stat(0x1ad4);
        stat(0x1ad8) = day;
    }
    __builtin_memset((U8*)mgr+0x58,0,0x1c);
    Counts initial = counts();
    auto snapshot = [mgr](U32 base) {
        at<I32>(mgr,base+8) = I32(sub_0398810(mgr,0));
        at<I32>(mgr,base+12) = I32(sub_0398910(mgr,0));
        at<I32>(mgr,base+4) = I32(sub_0398a00(mgr,0));
        at<I32>(mgr,base+16) = I32(sub_0398b00(mgr,0));
        return at<I32>(mgr,base) = at<I32>(mgr,base+8)+at<I32>(mgr,base+12)+at<I32>(mgr,base+4);
    };
    snapshot(0x18);
    float earned = float(at<I32>(mgr,0x44)+at<I32>(mgr,0x48))*rate*multiplier;
    I32 required = at<I32>(mgr,0x40), stored = at<I32>(mgr,0x50);
    I32 balance = I32(earned+float(stored)-float(required));
    float surplus = balance>0 ? float(balance) : 0;
    float deficit = balance<0 ? -float(balance) : 0;
    if (multiplier>1.0f && deficit>0) {
        float mult = float(required-stored)/earned;
        RECON_ASSERT(mult>=1.0f,"mult >= 1.0f",CLAN_FILE,"ProcessClanDay",0x483);
        multiplier *= mult;
        deficit = 0;
    }
    Unk_ScriptValue args[9] = {};
    auto update = [&]() {
        args[0].m_float = deficit;
        args[1].m_float = surplus;
        args[2].m_float = float(initial.healthy);
        args[3].m_float = float(initial.hungry);
        args[4].m_float = float(initial.sick);
        args[5].m_float = float(at<I32>(mgr,0x68));
        args[6].m_float = float(at<I32>(mgr,0x6c));
        args[7].m_float = float(at<I32>(mgr,0x70));
        args[8].m_float = float(stat(0x1ad4));
    };
    update();
    float hunger = evaluate(data,0x68,9,args);
    if (hunger>0)
        for (I32 n=I32(hunger); n>0; --n)
            sub_0395990(mgr);
    for (float n=evaluate(data,0x78,9,args); n>0; --n)
        if (n>sub_0c6f700())
            sub_0395b30(mgr,true);
    update();
    for (float n=evaluate(data,0x90,9,args); n>0; --n)
        if (n>sub_0c6f700())
            sub_0395d70(mgr);
    for (float n=evaluate(data,0x88,9,args); n>0; --n)
        if (n>sub_0c6f700())
            sub_0395ef0(mgr);
    update();
    for (float n=evaluate(data,0x70,9,args); n>0; --n)
        if (n>sub_0c6f700())
            sub_0396070(mgr);
    for (float n=evaluate(data,0x80,9,args); n>0; --n)
        if (n>sub_0c6f700())
            sub_0396410(mgr);
    I32 leftover = balance<0 ? 0 : balance;
    at<I32>(mgr,0x74) = leftover;
    I32 cap = at<I32>(data,8);
    stat(0x1a48) = leftover>cap ? cap : leftover;
    snapshot(4);
    if (advance) {
        g_15c323d = g_15c323c = 0;
        sub_0398bc0(mgr);
    }
    I32 alive = snapshot(0x2c);
    sub_03993a0(mgr,stat(0x1e30),alive);
    if (alive>stat(0x1be0))
        stat(0x1be0) = alive;
    if (alive>stat(0x1e30))
        stat(0x1e30) = alive;
    g_15686f0.sub_0030ea0(0x797ceeb6,alive);
    if (alive>stat(0x1e30))
        stat(0x1e30) = alive;
    if (advance)
        stat(0x1e20) += alive;
    I32 score = stat(0x1e20);
    if (score>stat(0x1e24)) {
        score = stat(0x1e20);
        stat(0x1e24) = score;
    }
    I32 faction = stat(0x1adc);
    auto* list = (List*)lookup(at<U32>(data,faction ? 0x9c : 0xa0));
    if (stat(0x1ad4)>=at<I32>(list->entry(list->count-1,0x50),0x48) &&
        sub_0398790(mgr) && !stat(0x1e28)) {
        stat(0x1e28) = 1;
        ++stat(0x1e44);
        if (alive>stat(0x1e54))
            stat(0x1e54) = alive;
        g_15686f0.sub_0030ea0(faction ? 0x1237c34d : 0xe95490d5,1);
    }
    // The surviving loop performs only the profile lookup in this build.
    for (I32 i=0; i<population(); ++i) {
    }
}

// @func 0x00398790
I32 sub_0398790(void*)
{
    I32 count = 0;
    for (I32 i=0; i<population(); ++i)
        count += !bit(0x691,i);
    return count;
}

// @func 0x00398810
float sub_0398810(void* mgr,I32 stage)
{
    if (stage)
        return interpolate(mgr,stage,12);
    float n = float(population()), count = 0;
    for (I32 i=0; float(i)<n; ++i)
        if (!bit(0x691,i) && !bit(0x6a2,i) && bit(0x6b6,i))
            count += 1.0f;
    return count;
}

// @func 0x00398910
float sub_0398910(void* mgr,I32 stage)
{
    if (stage)
        return interpolate(mgr,stage,16);
    float n = float(population()), count = 0;
    for (I32 i=0; float(i)<n; ++i)
        if (!bit(0x691,i) && bit(0x6a2,i))
            count += 1.0f;
    return count;
}

// @func 0x00398a00
float sub_0398a00(void* mgr,I32 stage)
{
    if (stage)
        return interpolate(mgr,stage,8);
    float n = float(population()), count = 0;
    for (I32 i=0; float(i)<n; ++i)
        if (!bit(0x691,i) && !bit(0x6a2,i) && !bit(0x6b6,i))
            count += 1.0f;
    return count;
}

// @func 0x00398b00
float sub_0398b00(void* mgr,I32 stage)
{
    if (stage)
        return interpolate(mgr,stage,20);
    float n = float(population()), count = 0;
    for (I32 i=0; float(i)<n; ++i)
        if (bit(0x691,i))
            count += 1.0f;
    return count;
}

// @func 0x00398bc0
void sub_0398bc0(void* mgr)
{
    auto* data = vars();
    at<I32>(mgr,0x11c) = 0;
    auto* list = (List*)lookup(at<U32>(data,0xa4));
    I32 draw = rand();
    I32 option = at<I32>(g_151f734,0xdc);
    stat(0x1e48) = 1+(option>0 ? option-1 : draw)%(list->count-1);
    if (g_151f734[0xda])
        return;
    if (!stat(0x1bc4)) {
        if (stat(0x1bf0)>0)
            --stat(0x1bf0);
        return;
    }
    I32 low = at<I32>(data,0x4c), high = at<I32>(data,0x50);
    I32 next = low==high ? low : low+rand()%(high-low);
    stat(0x1bf0) = next;
    --stat(0x1bc8);
    if (stat(0x1bc8)>0) {
        at<I32>(mgr,0x11c) = 0;
        return;
    }
    at<I32>(mgr,0x11c) = stat(0x1bc4);
    at<I32>(mgr,0x124) = stat(0x1bc0);
    void* mission = current();
    RECON_ASSERT(mission,"pMission",CLAN_FILE,"ProcessEvent",0x98c);
    void* event = sub_039ba10(mgr);
    if (!event)
        return;
    stat(0x1bc4) = 0;
    float amount = at<I32>(mgr,4)*at<float>(event,0x20);
    I32 tier = 3;
    while (tier>0) {
        I32 value = stat(0x1bcc);
        if (value>=sub_03951d0(mgr,mission,tier-1))
            break;
        --tier;
    }
    at<I32>(mgr,0x120) = tier;
    if (tier) {
        amount = at<I32>(mgr,4)*at<float>(event,0x20+4*tier);
        I32 index = missionIndex(mission);
        if (index>=0)
            ++progress(index);
    }
    amount = __builtin_ceilf(amount);
    if (tier)
        sub_039bcd0(mgr,tier-1);
    I32& choices = at<I32>(mgr,0x12c);
    I32& changes = at<I32>(mgr,0x1b0);
    choices = changes = 0;
    U32 effect = at<U32>(event,0x1c);
    I32 n = I32(amount);
    if (effect<3 && n>0) {
        for (I32 i=0; i<n; ++i) {
            I32 member = effect==0 ? sub_0395990(mgr) : effect==1 ? sub_0395b30(mgr,false) :
                         sub_0396070(mgr);
            at<I32>(mgr,0x1b4+4*changes++) = member;
        }
        for (I32 i=0; i<3; ++i)
            at<I32>(mgr,0x130+4*i) = effect==0 ? sub_0396880(mgr) : effect==1 ?
                                     sub_0396e20(mgr) : sub_03965f0(mgr);
        choices = n<2 ? n : 2;
    } else if (effect==4) {
        for (I32 i=0; i<n; ++i)
            sub_0396410(mgr);
        choices = 0;
    }
    if (!at<I32>(mgr,0x120))
        choices = 0;
}

// @func 0x003993a0
void sub_03993a0(void* mgr,I32 before,I32 after)
{
    auto* list = at<List*>(vars(),0xc0);
    for (I32 i=0; i<list->count; ++i) {
        auto* entry = list->entry(i,8);
        I32 threshold = at<I32>(entry,4);
        if (threshold<=before || threshold>after)
            continue;
        I32& n = at<I32>(mgr,0x3b0);
        if (n<8) {
            at<I32>(mgr,0x370+4*n) = 1;
            at<I32>(mgr,0x390+4*n) = threshold;
            at<U32>(mgr,0x350+4*n++) = at<U32>(entry,0);
        }
        sub_0405500(g_15dd368,at<U32>(entry,0),1);
    }
}

// Q14: Compute the word index in 32 bits before scaling it into the clan flag table.
static inline bool ClanMemberFlag(U32 base, U32 member)
{
    U32 index = base + (member >> 5);
    auto* flags = &at<U32>(g_15c1f80,0xd0);
    return (flags[index] & (1u << (member&31))) != 0;
}

// @func 0x00399490
void sub_0399490(void*,I32* dead,I32* sick,I32* hungry)
{
    *dead = *sick = *hungry = 0;
    // Q14: Form the complete word index before scaling into the clan bit table.
    for (I32 i=0; i<population(); ++i) {
        if (!ClanMemberFlag(0x6c7,i))
            continue;
        if (ClanMemberFlag(0x691,i))
            ++*dead;
        if (ClanMemberFlag(0x6a2,i))
            ++*sick;
        if (ClanMemberFlag(0x6b6,i))
            ++*hungry;
    }
}

// @func 0x00399560
const Unk_0399560Story* GetCurrentStory(void* mgr,I32 index)
{
    void* data = vars();
    RECON_ASSERT(data,"pVars",CLAN_FILE,"GetCurrentStory",0x54e);
    auto* list = stories(data,index);
    I32& page = at<I32>(mgr,0xf8+4*index);
    I32* timer = &at<I32>(mgr,0x104+4*index);
    if (page<0 || sub_0a75110(timer)) {
        page = page<0 ? 0 : page+1;
        sub_0a750c0(timer,at<float>(list->entry(page,16),12));
    }
    I32 value = page;
    if (value>=list->count) {
        at<U8>(mgr,0x2b4+index) = 1;
        value = list->count-1;
    }
    return (Unk_0399560Story*)list->entry(value,16);
}

// @func 0x00399690
const Unk_0399560Story* sub_0399690(void* mgr,I32 index)
{
    auto* data = vars();
    if (!data)
        return nullptr;
    auto* list = stories(data,index);
    I32 page = at<I32>(mgr,0xf8+4*index);
    if (page < -1 || page+1>=list->count)
        return nullptr;
    return (Unk_0399560Story*)list->entry(page+1,16);
}

// @func 0x00399720
bool sub_0399720(void*)
{
    for (I32 i=0; i<population(); ++i) {
        // Q14: Form the word index before scaling it into the clan bit table.
        if (!ClanMemberFlag(0x691,i))
            return false;
    }
    return true;
}

// @func 0x00399790
float sub_0399790(void* mgr,I32 type,I32 stage,float t)
{
    return transition(mgr,type,stage,t,true);
}

// @func 0x003999a0
float sub_03999a0(void* mgr,I32 type,I32 stage,float t)
{
    return transition(mgr,type,stage,t,false);
}

// @func 0x00399b70
void sub_0399b70(void* mgr)
{
    at<I32>(mgr,0x110) = at<I32>(g_156a480,0x130);
    for (int i=0; i<256; ++i)
        sub_0394a90(i);
}

// @func 0x00399bb0
U32 sub_0399bb0(void*)
{
    auto* data = vars();
    return data ? color(at<float*>(data,0xd8)) : 0xff00bfff;
}

// @func 0x00399c20
U32 sub_0399c20(void*)
{
    auto* data = vars();
    return data ? color(at<float*>(data,0xe0)) : 0xffff5555;
}

// @func 0x00399c90
U32 sub_0399c90(void* mgr)
{
    I32 sick = sub_0399ea0(mgr);
    I32 hungry = sub_0399f30(mgr);
    I32 healthy = sub_0399fc0(mgr);
    return color(at<const float*>(vars(),sick>=hungry && sick>=healthy ? 0x40 :
                                          hungry>=healthy ? 0x28 : 0x38));
}

// @func 0x00399ea0
I32 sub_0399ea0(void*)
{
    I32 count = 0;
    // Q14: Form the complete word index before scaling into the clan bit table.
    for (I32 i=0; i<population(); ++i)
        if (!ClanMemberFlag(0x691,i) && ClanMemberFlag(0x6a2,i))
            ++count;
    return count;
}

// @func 0x00399f30
I32 sub_0399f30(void*)
{
    I32 count = 0;
    // Q14: Form the complete word index before scaling into the clan bit table.
    for (I32 i=0; i<population(); ++i)
        if (!ClanMemberFlag(0x691,i) && ClanMemberFlag(0x6b6,i))
            ++count;
    return count;
}

// @func 0x00399fc0
I32 sub_0399fc0(void*)
{
    // Q14: Index all three flag ranges by word while counting healthy members.
    I32 count = 0;
    for (I32 i=0; i<population(); ++i)
        if (!ClanMemberFlag(0x691,i) && !ClanMemberFlag(0x6a2,i) && !ClanMemberFlag(0x6b6,i))
            ++count;
    return count;
}

// @func 0x0039a070
const float* sub_039a070(void*)
{
    return at<float*>(vars(),0x40);
}

// @func 0x0039a090
const float* sub_039a090(void*)
{
    return at<float*>(vars(),0x28);
}

// @func 0x0039a0b0
const float* sub_039a0b0(void*)
{
    return at<float*>(vars(),0x38);
}

// @func 0x0039a0d0
void sub_039a0d0(void* mgr,void* batch,uint32_t stage,const Unk_MenuRect* rect,float alpha)
{
    Unk_HudQuadState state;
    state.m_batch = batch;
    sub_0af8800(&state.m_textures,nullptr,nullptr,nullptr,nullptr);
    auto* data = vars();
    auto background = sub_0af54e0(0x54abf890,1);
    auto normalRef = sub_0af54e0(0x674a948a,1);
    auto sickRef = sub_0af54e0(0xb743ccd7,1);
    void* normalTexture = sub_0af6920(normalRef);
    if (!normalTexture)
        return;
    void* sickTexture = sub_0af6920(sickRef);
    if (!sickTexture)
        return;
    // Local static at 0x159b1e0, guard at 0x159b1e8.
    struct Size { float x,y; Size() : x(8),y(8) {} };
    static Size initialSize;
    (void)initialSize;
    float size = rect->w<rect->h ? rect->w : rect->h;
    profile();
    float dead, sick, hungry, total;
    if (stage==0xffffffffu) {
        static bool started;
        if (!started) {
            at<I32>(mgr,0x110) = at<I32>(g_156a480,0x130);
            for (I32 i=0; i<256; ++i)
                sub_0394a90(i);
            started = true;
        }
        I32 elapsed = at<I32>(g_156a480,0x130)-at<I32>(mgr,0x110);
        I32 n = I32(float(elapsed)/300.0f*4.0f)%100;
        dead = float(n/4);
        sick = hungry = float(n/3);
        total = float(n)*5.0f;
        if (total>100)
            total = 100;
    } else {
        dead = __builtin_floorf(sub_0398b00(mgr,stage));
        sick = __builtin_floorf(sub_0398910(mgr,stage));
        hungry = __builtin_floorf(sub_0398810(mgr,stage));
        total = __builtin_floorf(sick+dead+hungry+sub_0398a00(mgr,stage));
    }
    Unk_ClanPosition center = {rect->x+rect->w*0.5f,rect->y+rect->h*0.5f};
    Unk_HudQuad quad;
    makeQuad(quad,center,size*0.6f,{{1,1,1,0.5f}});
    sub_0af9630(&state,background,&quad);
    float step = 1;
    if (total>256) {
        step = 256.0f/total;
        total = 256;
    }
    // One third of the velocity array is updated each frame.
    static I32 phase;
    phase = (phase+1)%3;
    float index = float(phase);
    for (I32 i=phase; float(i)<total; i+=3,index+=3*step) {
        auto p = g_159a1e0[i];
        auto& v = g_159a9e0[i];
        float distance = norm(p);
        if (dead>__builtin_floorf(index) && distance<0.8f) {
            v = v*0.95f;
            continue;
        }
        Unk_ClanPosition force = {};
        float cursor = 0;
        for (I32 j=0; float(j)<total; ++j) {
            if (j==i)
                continue;
            float slot = __builtin_floorf(cursor);
            float weight = dead>slot ? 0 : sick+dead>slot ? 1.5f :
                           sick+dead+hungry>slot ? 0.7f : 1.0f;
            cursor += step;
            auto delta = p-g_159a1e0[j];
            float length = norm(delta);
            if (length<0.3f) {
                if (length>0)
                    delta = delta*(1.0f/length);
                float falloff = 0.3f-norm(delta);
                force = force + delta*40.0f*weight*falloff*falloff;
            }
        }
        if (distance>0.8f)
            force = force-p*(100.0f*clampUnit((distance-0.8f)/0.2f));
        if (distance>1.0f)
            v = v-p*(2.0f*norm(v));
        v = v+force*at<float>(g_156a480,0x138);
        if (norm(v)>20)
            v = v*0.9f;
        float speed = norm(v);
        if (speed>30)
            v = v*(30.0f/speed);
    }
    if (!(total>0))
        return;
    float dt = at<float>(g_156a480,0x138);
    float scale = at<float>(data,0x98);
    for (I32 i=0; float(i)<total; ++i)
        g_159a1e0[i] = g_159a1e0[i]+g_159a9e0[i]*dt*scale;
    float radius = size*0.03125f;
    auto draw = [&](I32 i,U32 off,float extent,bool useSick) {
        auto tint = *at<Unk_Vec4f*>(data,off);
        if (!useSick)
            tint.m[3] = alpha;
        makeQuad(quad,center+g_159a1e0[i]*(size*0.5f),extent,tint);
        sub_0af9680(&state,useSick ? sickTexture : normalTexture,&quad,nullptr);
    };
    index = 0;
    for (I32 i=0; float(i)<total; ++i,index+=step)
        if (__builtin_floorf(index)<dead)
            draw(i,0x30,radius*0.75f,false);
    index = 0;
    for (I32 i=0; float(i)<total; ++i,index+=step) {
        float slot = __builtin_floorf(index);
        if (slot<dead)
            continue;
        if (slot<sick+dead)
            draw(i,0x40,radius+radius,true);
        else
            draw(i,slot<sick+dead+hungry ? 0x28 : 0x38,radius,false);
    }
}

// @func 0x0039b1c0
I32 sub_039b1c0(void*)
{
    return population();
}

// @func 0x0039b1e0
const float* sub_039b1e0(void*)
{
    static const Unk_Vec4 gray(_mm_setr_ps(0.45f,0.45f,0.45f,1));
    return (const float*)&gray;
}

// @func 0x0039b230
void StartNewEvent(void* mgr,bool scheduled)
{
    stat(0x1be8) = scheduled;
    sub_039b530(mgr,1);
    auto* data = vars();
    auto* list = missions();
    if (scheduled) {
        events(data);
        I32 index = stat(0x1bec);
        stat(0x1bc0) = index;
        ++stat(0x1bec);
        I32 overrideIndex = at<I32>(g_151f734,0xe0);
        if (overrideIndex>0)
            stat(0x1bc0) = overrideIndex;
    } else {
        lookup(at<U32>(data,0xa4));
        I32 index = stat(0x1e48);
        stat(0x1bc0) = index;
    }
    stat(0x1bcc) = 0;
    if (!scheduled)
        stat(0x1bd4) = 1;
    U32 id = at<U32>(list->entry(rand()%list->count,0x28),0x10);
    stat(0x1bc4) = id;
    stat(0x1bd0) = 0;
    if (!scheduled)
        RECON_ASSERT(current(),"GetCurrentMission()",CLAN_FILE,"StartNewEvent",0x832);
    I32 days = at<I32>(data,0x48);
    stat(0x1bc8) = days;
    if (scheduled)
        stat(0x1bd4) = 1;
    at<U8>(mgr,0x128) = 1;
    at<I32>(mgr,0x54) = 0;
    I32 overrideDays = at<I32>(g_151f734,0xe4);
    if (overrideDays)
        stat(0x1bc8) = overrideDays;
}

// @func 0x0039b530
void sub_039b530(void* mgr, I32 fresh)
{
    if ((U8)fresh)
        at<U32>(mgr,0) = rand();
    sub_0c6f8e0(at<U32>(mgr,0));
    for (I32 i=0; i<9; ++i)
        stat(0x1dfc+i*4) = 0;
    auto* data = vars();
    for (I32 i=0; i<3; ++i) {
        I32 level = sub_03953f0(mgr,0)+i;
        auto& tier = at<Tier*>(data,0xb8)[level];
        I32 n = tier.draws;
        float total = 0;
        for (I32 j=0; j<tier.count; ++j)
            total += tier.items[j].weight;
        I32 saved = 0;
        for (I32 j=0; j<n; ++j) {
            float pick = sub_0c6f700()*total;
            for (I32 k=0; k<tier.count; ++k) {
                pick -= tier.items[k].weight;
                if (pick<=0) {
                    U32 id = tier.items[k].id;
                    reward(i,saved++) = id;
                    break;
                }
            }
        }
    }
}

// @func 0x0039b740
void sub_039b740(void* mgr,U32 id,I32 amount)
{
    if ((U32)stat(0x1bc4)!=id)
        return;
    void* mission = current();
    I32 old = stat(0x1bcc);
    I32 value = old+amount;
    I32 level = 0;
    for (int i=0; i<3; ++i) {
        I32 target = sub_03951d0(mgr,mission,i);
        if (old<target && value>=target)
            level = i+1;
    }
    auto* hud = g_15ffd00;
    I32 finalGoal = sub_03951d0(mgr,mission,2);
    sub_0612ae0(hud,value,finalGoal,level,at<I32>(mission,4),at<I32>(mission,8),at<I32>(mission,12));
    stat(0x1bcc) += amount;
}

// @func 0x0039b9f0
bool sub_039b9f0(void*)
{
    return stat(0x1be8)!=0;
}

// @func 0x0039ba10
void* sub_039ba10(void*)
{
    auto* data = vars();
    List* list;
    if (stat(0x1be8)) {
        list = events(data);
    } else {
        if (!stat(0x1bc0))
            return nullptr;
        list = (List*)lookup(at<U32>(data,0xa4));
    }
    if (stat(0x1bc0)>=list->count)
        return nullptr;
    return list->entry(stat(0x1bc0),0x50);
}

// @func 0x0039bad0
void* sub_039bad0(void*)
{
    auto* list = events(vars());
    return list->entry(list->count-1,0x50);
}

// @func 0x0039bb40
const U32* sub_039bb40(void*,U32 id)
{
    auto* list = missions();
    // Q14: Walk the mission IDs and calculate the matching entry by its index.
    auto* entry = list->data;
    for (I64 i = 0; i < list->count; ++i, entry += 0x28) {
        if (at<U32>(entry,0x10) == id)
            return (const U32*)(list->data + i * 0x28);
    }
    return nullptr;
}

// @func 0x0039bbb0
void* sub_039bbb0(void* mgr)
{
    return (void*)sub_039bb40(mgr,at<U32>(mgr,0x11c));
}

// @func 0x0039bc20
void* GetMissionChoice(void* mgr,I32 index)
{
    RECON_ASSERT(false,"false && \"obsolete\"",CLAN_FILE,"GetMissionChoice",0x8b2);
    // Q14: Form the 32-bit stat index before scaling from the profile's +8 data area.
    const U32 choice = U32(index) + 0x6f3u;
    return (void*)sub_039bb40(mgr, stat(8 + sizeof(I32) * choice));
}

// @func 0x0039bcd0
void sub_039bcd0(void* mgr,I32 tier)
{
    for (I32 i=0; i<3; ++i) {
        U32 id = reward(tier,i);
        if (!id)
            continue;
        auto& count = at<I32>(mgr,0x3b0);
        if (count<8) {
            at<I32>(mgr,0x370+count*4) = 0;
            at<U32>(mgr,0x350+count*4) = id;
            ++count;
        }
        sub_0405500(g_15dd368,id,1);
    }
}

// @func 0x0039be20
U32 GetBoosterReward(void*,I32 tier,I32 index)
{
    RECON_ASSERT((U32)tier<3,"tier < 3 && tier >= 0",CLAN_FILE,"GetBoosterReward",0x8fa);
    RECON_ASSERT((U32)index<3,"index < 3 && index >= 0",CLAN_FILE,"GetBoosterReward",0x8fb);
    return reward(tier,index);
}

// @func 0x0039bec0
void* sub_039bec0(void*,int* index)
{
    *index = -1;
    auto* list = missions();
    // Q14: Declare the wide progress index first so its initialization precedes the best entry.
    I64 i = 0;
    void* best = nullptr;
    for (; i<list->count; ++i) {
        I32 value = (&progress(0))[i];
        if (value>*index) {
            *index = value;
            best = list->entry(i,0x28);
        }
    }
    return best;
}

// @func 0x0039bf60
U32 sub_039bf60(void*,int index,int slot)
{
    auto& tier = at<Tier*>(vars(),0xb8)[index+2<10 ? index+2 : 9];
    return tier.draws>slot ? tier.items[slot].id : 0;
}

// @func 0x0039bfc0
I32 sub_039bfc0(void*)
{
    I32 value = stat(0x1df4);
    auto* list = at<List*>(vars(),0xc0);
    for (I32 i=0; i<list->count; ++i) {
        I32 diff = at<I32>(list->entry(i,8),4)-value;
        if (diff>0)
            return diff;
    }
    return 0;
}

// @func 0x0039c030
I32 GetCurrentEventResult(void* mgr,void* entry,I32 mode)
{
    RECON_ASSERT(entry,"pEvent",CLAN_FILE,"GetCurrentEventResult",0x953);
    if ((U32)mode>3)
        return 0;
    return I32(__builtin_ceilf(float(at<I32>(mgr,4))*at<float>(entry,0x20+4*mode)));
}

// @func 0x0039c0e0
bool sub_039c0e0(void* mgr)
{
    at<I32>(mgr,0x54) = stat(0x1bcc);
    at<U8>(mgr,0x128) = 0;
    if (g_151f734[0xda] || at<U32>(mgr,0x11c))
        return false;
    auto* data = vars();
    if (stat(0x1bc4))
        return false;
    if (!at<I32>(g_151f734,0xdc)) {
        auto* list = events(data);
        I32 day = stat(0x1ad4);
        I32 index = stat(0x1bec);
        bool force = !at<I32>(g_151f734,0xdc) && at<I32>(g_151f734,0xe0)>0;
        if (index<list->count || force) {
            I32 start = at<I32>(list->entry(index,0x50),0x48);
            if (force || day>=start) {
                if (day<at<I32>(list->entry(list->count-1,0x50),0x48)) {
                    StartNewEvent(mgr,true);
                    return true;
                }
                stat(0x1e28) = 1;
                start = at<I32>(list->entry(index,0x50),0x48);
            }
            if (day+at<I32>(data,0x48)+1>=start)
                return false;
        }
        if (day<=at<I32>(data,0x54) || stat(0x1bf0)>0)
            return false;
    }
    StartNewEvent(mgr,false);
    return true;
}

// @func 0x0039c2a0
void CommitChoices(void* mgr)
{
    void* event = sub_039ba10(mgr);
    I32 changes = 0;
    for (I32 i=0; i<3; ++i) {
        if (at<I32>(mgr,0x2cc+i*4))
            continue;
        I32 person = at<I32>(mgr,0x130+i*4);
        if (person<0)
            continue;
        RECON_ASSERT(person<512,"m_missionChoicePeople[i] < 512",CLAN_FILE,"CommitChoices",0xa4c);
        choose(at<I32>(event,0x1c),person,true);
        ++changes;
    }
    for (int i=0; i<changes; ++i) {
        I32 person = at<I32>(mgr,0x1b4+i*4);
        RECON_ASSERT(person<512,"m_missionUndoPeople[undo] < 512",CLAN_FILE,"CommitChoices",0xa61);
        RECON_ASSERT(person>=0,"m_missionUndoPeople[undo] >= 0",CLAN_FILE,"CommitChoices",0xa62);
        choose(at<I32>(event,0x1c),person,false);
    }
    sub_03a5e30(g_15c1f80);
    sub_0395680(mgr);
}

// @func 0x0039c580
void sub_039c580(void*)
{
    const char* digits[] = { "week/num-1","week/num-2","week/num-3","week/num-4","week/num-5",
                             "week/num-6","week/num-7","week/num-8","week/num-9","week/num-0" };
    for (auto name : digits)
        g_16e6300.sub_0994640(name);
    auto& lang = g_1a89630;
    char path[256];
    sprintf(path,"week/week-%s",lang.m_languages[lang.m_current[1]].field_28);
    g_16e6300.sub_0994640(path);
    sprintf(path,"week/plural/week-%s-plural",lang.m_languages[lang.m_current[1]].field_28);
    g_16e6300.sub_0994640(path);
}

// @func 0x0039c6b0
const char* sub_039c6b0(void* mgr)
{
    auto* data = vars();
    const char* name = "";
    I32 losses = at<I32>(mgr,0x3c)-at<I32>(mgr,0x28);
    if (losses>0) {
        auto* list = at<List*>(data,0xd0);
        for (I32 i=0; i<list->count; ++i) {
            auto* entry = list->entry(i,16);
            if (float(losses)>=at<float>(entry,12))
                name = at<const char*>(entry,0);
        }
    }
    if (*name)
        return name;
    for (I32 i=0; i<at<List*>(data,0xc8)->count; ++i) {
        float minimum = at<float>(at<List*>(data,0xc8)->entry(i,16),12);
        if (float(sub_0398790(mgr))>minimum)
            name = at<const char*>(at<List*>(data,0xc8)->entry(i,16),0);
    }
    return name;
}

// @func 0x0039c820
void sub_039c820(void*,int index,Unk_031cd10Params* params)
{
    auto init = [=](U32 mode,Unk_TextureMap* texture) {
        params->m_00 = mode;
        __builtin_memcpy(params->m_08,&texture,sizeof texture);
        params->m_08[2] = 0;
        params->m_08[3] = 0;
        params->m_18 = 0;
        params->m_20 = 0;
        params->m_1c = -1;
        params->m_24 = -1;
        params->m_28 = 1.0f;
    };
    init(0,nullptr);
    U64 id = sub_03a7f60(g_15c1f80,0x28d,index);
    auto* token = g_16e45e0.sub_098bcf0();
    if (!token)
        return;
    for (I32 i=0; i<g_16e45e0.m_numFriends; ++i) {
        if (g_16e45e0.sub_098b030(i)->m_id==id) {
            char path[512];
            snprintf(path,sizeof path,"https://graph.facebook.com/%lld/picture?width=116&height=116&access_token=%s",
                     (long long)id,token);
            auto* texture = g_16e6300.sub_0994260(path);
            init(texture ? 4 : 0x14,texture);
        }
    }
}

// @func 0x0039c960
void sub_039c960(void* mgr,char* buf,I32 capacity,U32 key)
{
    sub_039c990(mgr,buf,capacity,sub_0be50f0(&g_1a89460,key));
}

// @func 0x0039c990
void sub_039c990(void*,char* dst,int size,const char* text)
{
    strncpy(dst,text,size);
    dst[size-1] = 0;
    auto replace = [=](const char* tag,U32 key) {
        sub_0be5140(dst,size,tag,sub_0be50f0(&g_1a89460,key));
    };
    if (stat(0x1adc)==1) {
        replace("[FACTION-PLURAL]",0x10104f68);
        replace("[FACTION]",0xe97cc0b5);
        replace("[ENEMY-FACTION]",0x02d91a8d);
        replace("[ENEMY-FACTION-PLURAL]",0xa54c3bb0);
        replace("[ENEMY-FACTION-CAPITAL]",0xe8841c63);
        replace("[ENEMY-FACTION-PLURAL-CAPITAL]",0x2ef4b4f1);
    } else {
        replace("[FACTION]",0x02d91a8d);
        replace("[FACTION-PLURAL]",0xa54c3bb0);
        replace("[ENEMY-FACTION]",0xe97cc0b5);
        replace("[ENEMY-FACTION-PLURAL]",0x10104f68);
        replace("[ENEMY-FACTION-CAPITAL]",0x36045438);
        replace("[ENEMY-FACTION-PLURAL-CAPITAL]",0x07a70719);
    }
}

// @func 0x0039cb70
U32 sub_039cb70(void*)
{
    U32 value = stat(0x1bb8);
    if (sub_03bbdd0((const U64*)g_15c3398,6) && sub_03bbc60(g_15c3398,6))
        value += at<U32>(sub_03bbc60(g_15c3398,6),0x24);
    return value;
}

// @func 0x0039cbe0
void sub_039cbe0()
{
    g_159a1d0 = 0;
    sub_0394c00(g_159b218);
    __builtin_memset(g_159b600,0,128);
}
