// Multiplayer loadouts, in-game store and booster effects.
#include "unk/net-booster-manager.h"
using namespace Unk_Booster;

#define BOOSTER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-booster-manager.cpp"
#define CHECK_SCREEN(fn,line) RECON_ASSERT((U32)screen<2,"screenId >= 0 && screenId < 2",BOOSTER_FILE,fn,line)
#define CHECK_STORE(fn,line) do { \
    RECON_ASSERT((U32)icon<3,"storeMenuIconIndex >= 0 && storeMenuIconIndex < kMaxNetUpgradeBoosters",BOOSTER_FILE,fn,line); \
    CHECK_SCREEN(fn,(line)+1); \
} while(0)

// @func 0x00403a30
void sub_0403a30(void* p)
{
    auto& u=*(Upgrade*)p;
    for (int i=0;i<3;i++) {
        u.level[i]=-1;
        u.purchases[i]=0;
    }
    u.repeat=0;
    u.currency=0;
    u.ammo[0]=u.ammo[1]=u.ammo[2]=0;
}

// @func 0x00402b90
void sub_0402b90(void* p,U32 screen)
{
    sub_0403a30(&state(p,screen));
    manager(p).field10[(I32)screen]=-1;          // the index is sign-extended (movsxd)
    manager(p).field08[(I32)screen]=0xc0000000;
}

// @func 0x00402b10
void sub_0402b10(void* p)
{
    memset(p,0,16);
    sub_0402b90(p,0);
    sub_0402b90(p,1);
    manager(p).fieldE4=0;
    manager(p).activeId=0;
}

// @func 0x00402be0
void sub_0402be0(void* p)
{
    manager(p).map=(const Unk_DcMap*)LookupPointer(0x7249332b);
}

// @func 0x00402c00
void sub_0402c00(void* p)
{
    sub_0402be0(p);
    sub_0402b90(p,0);
    sub_0402b90(p,1);
    manager(p).activeId=0;
}

// @func 0x004034a0
void* sub_04034a0(void* p,U32 id)
{
    if (!id) return nullptr;   // id is tested before p is read (0x4034a2)
    auto map=manager(p).map;
    const U64 booster=map ? sub_0bc4820(map,id) : 0;
    return booster ? (void*)booster : nullptr;
}

// @func 0x004034c0
I32 sub_04034c0(void*,U32 screen,void* booster)
{
    if (booster) {
        U32 i=at<U32>(booster,8);       // counted down unsigned, sign bit tested (dec; js)
        while ((I32)--i>=0)
            if (sub_0406250(g_15dd3b0,screen,at<U32>(booster,0),i)) return i;
    }
    return -1;
}

// @func 0x00403530
void sub_0403530(void* p,U32 screen,U32 slot,U32 id,I32 level,I32 num)
{
    if (num==-1 && g_15c1f8c[screen]) return;
    I32 maxLevel=sub_04034c0(p,screen,sub_04034a0(p,id));
    if (maxLevel<0) id=level=0;
    else level=clampLevel(level,0,maxLevel);
    if (slot<=3 || slot==6) {
        sub_03a7210(profile(screen),slot==6?6:slot+2,id,num);
        sub_03a7210(profile(screen),slot==6?13:slot+9,level,num);
    }
}

// @func 0x004036a0
const Unk_04036a0* sub_04036a0(void*,int kind)
{
    U32 key;
    if ((U32)kind<=3) key=(U8)sub_03a7200()?0x752974f6:0x88c372c8;
    else if (kind==6) key=(U8)sub_03a7200()?0x57e58d5b:0x96b97c52;
    else if (kind==7) key=0xa484648;
    else if (kind==10) key=0xf25f341e;
    else return nullptr;
    return (const Unk_04036a0*)sub_0bc4d50(key,0x4240ef2e,nullptr);
}

// @func 0x00403710
bool sub_0403710(void*)
{
    if (!Unk_NetIsNetGame() || !at<I32>(g_15d5d40,0x57a8)) return false;
    auto info=sub_03ee260(g_15d5d40);
    return !(info && at<U8>(info,0x51)) && sub_03fb6c0(g_15d5d40);
}

// @func 0x00403760
I32 sub_0403760(void* p,U32 id)
{
    auto map=manager(p).map;
    return map ? sub_0bc48a0(map,id) : -1;
}

// @func 0x00403780
U32 sub_0403780(void* p,I32 i)
{
    auto map=manager(p).map;
    return i>=0 && map && i<map->m_count ? map->m_keys[i] : 0;
}

// @func 0x004037a0
void* sub_04037a0(void* p,I32 i)
{
    if (i<0)
        return nullptr;
    auto map=manager(p).map;
    if (!map)
        return nullptr;
    if (i>=map->m_count)
        return nullptr;
    return (void*)map->m_values[i];
}

// @func 0x00403800
const Unk_NetBoosterLevel* sub_0403800(void*,const void* b,I32 level)
{
    if (!b || (U32)level>=at<U32>(b,8)) return nullptr;
    // Q14: Use the same unsigned index for the bounds check and the byte offset.
    return (const Unk_NetBoosterLevel*)(at<U8*>(b,16)+40LL * static_cast<U32>(level));
}

// @func 0x00403820
Unk_NetBoosterIcon sub_0403820(void* p,void* b,U32 level)
{
    if (!b || !at<U32>(b,8)) return {nullptr,-1};
    I32 start=clampLevel(level,0,at<I32>(b,8)-1);
    for (I32 i=start;i>=0;--i) {
        auto ref=sub_0af6800((U8*)sub_0403800(p,b,i)+24);
        if (sub_0af6920(ref)) {
            if (i!=start) sub_0776d40(&g_1642b90,"Missing booster icon %s, replacing with %s\n","","");
            return {(void*)ref.m_table,(I32)ref.m_index};
        }
    }
    sub_0776d40(&g_1642b90,"Missing booster icon %s\n","");
    return {nullptr,-1};
}

// @func 0x00403940
const Unk_NetBoosterLevel* sub_0403940(void* p,U32 screen,void* b)
{
    return sub_0403800(p,b,sub_04034c0(p,screen,b));
}

// @func 0x004039b0
void* sub_04039b0(void* p,const Unk_04036a0* list,I32 i)
{
    return i>=0 && i<list->count ? sub_04034a0(p,list->ids[i]) : nullptr;
}

// @func 0x004039f0
I32 sub_04039f0(void*,const Unk_04036a0* list,U32 id)
{
    for (I32 i=0;i<list->count;++i)
        if (list->ids[i]==id) return i;
    return -1;
}

// @func 0x00403a60
void sub_0403a60(void* p,U32 screen,U32 amount)
{
    state(p,screen).currency=amount;
}

// @func 0x00403a70
bool sub_0403a70(void*) { return at<bool>(g_15dee08,0x32); }

static void* presetItem(U32 screen,I32 field)
{
    auto preset=sub_038ac80(g_15c1f8c[screen]);
    return preset ? sub_038acf0(preset,field) : nullptr;
}

static U32 loadoutId(U32 screen,I32 field,I32 num)
{
    if (num==-1 && g_15c1f8c[screen]) {
        auto item=presetItem(screen,field);
        return item ? at<U32>(item,4) : 0;
    }
    return sub_03a7100(profile(screen),field,num);
}

// @func 0x00402f60
I32 sub_0402f60(void* p,I32 screen,I32 icon)
{
    if (!Unk_NetIsNetGame()) return -1;
    CHECK_STORE("GetInGameStoreBoosterLevelPurchased",0x25b);
    return state(p,screen).level[icon];
}

// @func 0x00403020
U32 GetInGameStoreBoosterId(void*,U32 screen,I32 icon,I32 num)
{
    if (!Unk_NetIsNetGame()) return 0;
    CHECK_STORE("GetInGameStoreBoosterId",0x1e6);
    if (icon<=0) return loadoutId(screen,icon+6,num);
    // Both special icons are unlocked through the first ID.
    if (icon<=2 && sub_0406250(g_15dd3b0,screen,special1,0))
        return icon==1 ? special1 : special2;
    return 0;
}

static bool currentLoadout(U32 screen,I32 num)
{
    return num==-1 || (!g_15c1f8c[6] && g_15c1f88[screen]==num);
}

// @func 0x00402c90
U32 sub_0402c90(void* p,I32 screen,I32 slot,I32 num)
{
    RECON_ASSERT((U32)screen<2,"iScreen >= 0 && iScreen < 2",BOOSTER_FILE,"GetBoosterIdInSlot",0x4b);
    if (slot<0) return 0;
    if (slot<=3) return loadoutId(screen,slot+2,num);
    if (slot==7) return manager(p).activeId;
    if (slot==6 && currentLoadout(screen,num) && sub_0402f60(p,screen,0)>=0)
        return GetInGameStoreBoosterId(p,screen,0,num);
    if ((slot==4 || slot==5) && sub_0402f60(p,screen,slot-3)>=0)
        return slot==4 ? special1 : special2;
    return 0;
}

// @func 0x00403180
I32 sub_0403180(void* p,U32 screen,I32 slot,I32 num)
{
    RECON_ASSERT(screen<2,"iScreen >= 0 && iScreen < 2",BOOSTER_FILE,"GetBoosterLevelIndexInSlot",0x94);
    if (slot<0) return -1;
    if (slot<=3) {
        if (num==-1 && g_15c1f8c[screen]) {
            auto item=presetItem(screen,slot+2);
            void* b=item ? sub_04034a0(p,at<U32>(item,4)) : nullptr;
            return b ? clampLevel(at<I32>(item,8),-1,at<I32>(b,8)-1) : 0;
        }
        I32 level=sub_03a7100(profile(screen),slot+9,num);
        void* b=sub_04034a0(p,sub_0402c90(p,screen,slot,num));
        return clampLevel(level,-1,sub_04034c0(p,screen,b));
    }
    if (slot==7) return manager(p).activeId ? 0 : -1;
    if (slot==6 && currentLoadout(screen,num)) return sub_0402f60(p,screen,0);
    if (slot==4 || slot==5) return sub_0402f60(p,screen,slot-3);
    return -1;
}

// @func 0x004037d0
I32 sub_04037d0(void* p,U32 screen,I32 slot,I32 num)
{
    return sub_0403760(p,sub_0402c90(p,screen,slot,num));
}

// @func 0x00403a80
void* sub_0403a80(void* p,U32 screen,U32 icon,I32 num)
{
    return sub_04034a0(p,GetInGameStoreBoosterId(p,screen,icon,num));
}

// @func 0x00403ac0
I32 GetInGameStoreBoosterLevelForSale(void* p,U32 screen,U32 icon,I32 num)
{
    if (!Unk_NetIsNetGame()) return -1;
    CHECK_STORE("GetInGameStoreBoosterLevelForSale",0x21b);
    if ((I32)icon>0)
        return icon==1 && sub_0406250(g_15dd3b0,screen,special1,0) ? 0 : -1;
    void* b=sub_0403a80(p,screen,icon,-1);
    if (!b || at<U32>(b,0)==0x32db4671) return -1;
    if (num==-1 && g_15c1f8c[screen]) {
        auto item=presetItem(screen,icon+6);
        return item ? clampLevel(at<I32>(item,8),0,at<I32>(b,8)-1) : 0;
    }
    I32 level=sub_03a7100(profile(screen),icon+13,num);
    I32 last=sub_04034c0(p,screen,b);
    if (last>=at<I32>(b,8)) last=at<I32>(b,8)-1;
    return last<0 ? -1 : clampLevel(level,0,last);
}

// @func 0x00403ce0
bool sub_0403ce0(void* p,U32 screen,U32 icon)
{
    CHECK_STORE("GetInGameStoreBoosterCanRepurchase",0x262);
    return (state(p,screen).repeat & (1u<<icon))!=0;
}

// @func 0x00403d90
void sub_0403d90(void* p,U32 screen,U32 icon,bool allow)
{
    CHECK_STORE("SetInGameStoreBoosterCanRepurchase",0x269);
    U16& bits=state(p,screen).repeat;
    if (allow) bits|=1u<<icon;
    else bits&=~(1u<<icon);
}

// @func 0x00403e50
bool sub_0403e50(void* p,U32 screen,U32 icon)
{
    I32 sale=GetInGameStoreBoosterLevelForSale(p,screen,icon,-1);
    return sale>=0 && (sub_0402f60(p,screen,icon)<sale || sub_0403ce0(p,screen,icon));
}

// @func 0x00403fc0
I32 sub_0403fc0(U32 id,I32 base,I32 count)
{
    if (count<=0) return base;
    void* table=LookupPointerOrDefault(0xe2f3d204,nullptr);
    if (table) {
        for (I32 i=0;i<at<I32>(table,8);++i) {
            U8* entry=at<U8*>(table,0)+24LL*i;
            if (at<U32>(entry,0)!=id) continue;
            I32 n=at<I32>(entry,8);
            if (n>0) return at<I32*>(entry,16)[(count<n?count:n)-1];
        }
    }
    return base;
}

// @func 0x00404040
I32 sub_0404040(void* p,U32 screen,U32 icon)
{
    if (!Unk_NetIsNetGame()) return 0;
    auto b=sub_0403a80(p,screen,icon,-1);
    if (!b) return 0;
    auto t=sub_03ecb60(g_15d5d40,screen);
    if (!t) return 0;
    GetInGameStoreBoosterLevelForSale(p,screen,icon,-1);
    U32 id=at<U32>(b,0);
    I32 base=at<I32>(b,0x1c);
    I32 cost=sub_0403fc0(id,base,state(p,screen).purchases[icon]);
    if (cost<0) cost=base;
    float scale=sub_0389290(t,id==special1?0x560842e8:0x2625b0f8,1.0f,nullptr);
    float units=(I32)(cost*scale)/5.0f;
    float low=floorf(units);
    return 5*(I32)(units-low<0.5f ? low : -floorf(-units));
}

// @func 0x00404200
I32 sub_0404200(I32 icon)
{
    if (icon<=0)
        return icon+6;
    return icon>=1 && icon<=2 ? icon+3 : -1;
}

// @func 0x004049e0
void sub_04049e0(void* p,U32 screen,void* out)
{
    CHECK_SCREEN("GetUpgradeState",0x47b);
    memcpy(out,&state(p,screen),20);
}

static void sendLevel(void* p,Unk_NetPlayerTracker* t,U32 id,I32 level,I32 slot)
{
    U32 member=t->vf_00();
    sub_04379a0(member,(int8_t)sub_0403760(p,id),(int8_t)level,slot);
}

// @func 0x004047f0
void SetUpgradeState(void* p,U32 screen,U8* in)
{
    CHECK_SCREEN("SetUpgradeState",0x486);
    auto& u=state(p,screen);
    Upgrade old=u;
    sub_0402b90(p,screen);
    memcpy(&u,in,20);
    u.currency=old.currency;
    memcpy(u.ammo,old.ammo,3);
    auto t=sub_03ecb60(g_15d5d40,screen);
    if (!t) return;
    for (I32 i=0;i<3;i++) {
        if (in[i]==(U8)old.level[i]) continue;
        U32 id=GetInGameStoreBoosterId(p,screen,i,-1);
        I32 slot=sub_0404200(i);
        RECON_ASSERT(slot!=-1,"boosterSlot != -1",BOOSTER_FILE,"SetUpgradeState",0x4a0);
        sendLevel(p,t,id,in[i],slot);
    }
}

// @func 0x00404a60
void ResetInGameStoreBooster(void* p,U32 screen,I32 icon)
{
    if (!Unk_NetIsNetGame()) return;
    state(p,screen).level[icon]=-1;
    if (!sub_0403a80(p,screen,icon,-1)) return;
    auto t=sub_03ecb60(g_15d5d40,screen);
    if (!t) return;
    I32 slot=sub_0404200(icon);
    RECON_ASSERT(slot!=-1,"slot != -1",BOOSTER_FILE,"ResetInGameStoreBooster",0x38e);
    sub_04379a0(t->vf_00(),-1,0,slot);
}

// @func 0x00404b60
I32 GetInGameStoreCurrencyAvailable(void* p,U32 screen)
{
    CHECK_SCREEN("GetInGameStoreCurrencyAvailable",0x39b);
    return Unk_NetIsNetGame() ? state(p,screen).currency : 0;
}

// @func 0x00404bd0
void SetInGameStoreCurrencyAvailable(void* p,U32 screen,I32 amount)
{
    CHECK_SCREEN("SetInGameStoreCurrencyAvailable",0x3a4);
    if (Unk_NetIsNetGame()) state(p,screen).currency=amount<0 ? 0 : amount;
}

// @func 0x00404c50
bool GiveInGameStoreCurrency(void* p,U32 screen,I32 amount)
{
    CHECK_SCREEN("GiveInGameStoreCurrency",0x3ae);
    // Q14: Place the network game test before the amount check.
    if (!Unk_NetIsNetGame() || amount<=0) return false;
    auto& u=state(p,screen);
    u.currency+=(U32)amount;
    auto t=sub_03ecb60(g_15d5d40,screen);
    if (t && sub_0384e30(t)) at<I32>(sub_0381140(screen),0x48c)=u.currency;
    return true;
}

// @func 0x00404d10
bool SpendInGameStoreCurrency(void* p,U32 screen,I32 cost)
{
    CHECK_SCREEN("SpendInGameStoreCurrency",0x3bf);
    if (cost<0 || !Unk_NetIsNetGame()) return false;
    auto t=sub_03ecb60(g_15d5d40,screen);
    if (!t) return false;
    auto& u=state(p,screen);
    if (sub_0384e30(t)) {
        if (!sub_0381160(screen)) return false;
        u.currency=at<I32>(sub_0381140(screen),0x48c);
    }
    if (u.currency<cost) return false;
    u.currency-=cost;
    if (sub_0384e30(t)) at<I32>(sub_0381140(screen),0x48c)=u.currency;
    return true;
}

// @func 0x00404e30
I32 sub_0404e30(void* p,I32 screen)
{
    return manager(p).field10[screen];
}

// @func 0x00404e40
U32* sub_0404e40(U32* out,void* p,I32 screen)
{
    *out=manager(p).field08[screen];
    return out;
}

// @func 0x00404e50
U32 sub_0404e50(void*,U32) { return Unk_NetIsNetGame()?3:0; }

// @func 0x00404e70
bool GiveFreeInGameStoreBooster(void* p,U32 screen,U32 icon)
{
    if (!Unk_NetIsNetGame()) return false;
    I32 level=GetInGameStoreBoosterLevelForSale(p,screen,icon,-1);
    if (level<0) return false;
    auto t=sub_03ecb60(g_15d5d40,screen);
    if (!t || state(p,screen).level[icon]==level) return false;
    auto b=sub_0403a80(p,screen,icon,-1);
    if (!b) return false;
    state(p,screen).level[icon]=level;
    I32 slot=sub_0404200(icon);
    RECON_ASSERT(slot!=-1,"slot != -1",BOOSTER_FILE,"GiveFreeInGameStoreBooster",0x412);
    sendLevel(p,t,at<U32>(b,0),level,slot);
    return true;
}

static void applyEffects(Unk_NetPlayerTracker* t,const Unk_NetBoosterLevel* level,bool added)
{
    if (!level) return;
    for (U32 i=0;i<level->m_numEffects;i++) {
        auto buff=(const Unk_NetBuff*)&level->m_pEffects[i];
        Process* player=Unk_ProcessFromHandle(t->field_08,t->field_10);
        g_151dbf8.OnBuffAltered(buff,player,added);
    }
}

// @func 0x00404fe0
void sub_0404fe0(void* p,U32 member,I32 index,I32 level,U32 slot)
{
    auto t=sub_03f1850(g_15d5d40,member);
    if (!t) return;
    void* b=nullptr;
    if (index>=0 && level>=0) {
        b=sub_04037a0(p,index);
        if (!b) return;
        if (level>=at<I32>(b,8)) level=at<I32>(b,8)-1;
    } else level=0;
    I64 offset=4LL*(I32)slot;
    if (at<I32>(t,0xa60+offset)==index && at<I32>(t,0x684+offset)==level) return;
    auto old=sub_03824a0(t,slot);
    sub_0382380(t,slot,b ? sub_0403760(p,at<U32>(b,0)) : -1,level);
    applyEffects(t,old,false);
    if (b) applyEffects(t,(const Unk_NetBoosterLevel*)(at<U8*>(b,16)+40LL*level),true);
}

// @func 0x00405380
U32 sub_0405380(void* p,void* b,U32 level)
{
    auto entry=sub_0403800(p,b,level);
    if (!entry) return 0;
    if (sub_0be4d80(&g_1a89460,at<U32>(entry,0))) return at<U32>(entry,0);
    if (entry->m_numEffects && entry->m_pEffects->m_type==0x47a25f2c) {
        void* def=sub_039cea0(entry->m_pEffects->m_id,level);
        if (def) return at<U32>(def,4);
    }
    auto first=level ? sub_0403800(p,b,0) : nullptr;
    return first ? at<U32>(first,0) : 0;
}

// @func 0x004052b0
const char* sub_04052b0(void* p,void* b,U32 level)
{
    const char* result=sub_0be4d80(&g_1a89460,sub_0405380(p,b,level));
    return result ? result : "";
}

// @func 0x00405440
void sub_0405440(void* p,U32 screen,U32 slot,U32 count)
{
    // Q14: Match the width of the index calculation.
    state(p,screen).ammo[static_cast<I32>(slot)] = count;
}

// @func 0x00405460
void sub_0405460(void* p) { manager(p).activeId=0; }

// @func 0x00405470
void sub_0405470(void* p,U32 id) { manager(p).activeId=id; }

// @func 0x00405480
I32 GetBoosterInventory(void*,U32 index)
{
    if (g_151f734[0xe9]) return 10;
    RECON_ASSERT(index<64,"boosterIndex >= 0 && boosterIndex < 64",BOOSTER_FILE,"GetBoosterInventory",0x4bd);
    // Element index+0x73b of an I32 array at +8, the sum formed in 32 bits [V 0x4054dc, 0x4054ea].
    return ((I32*)((U8*)sub_03a6f50(g_15c1f80)+8))[index+0x73b];
}

// @func 0x00405500
void sub_0405500(void* p,U32 id,I32 amount)
{
    auto list=sub_04036a0(p,7);
    if (!list) return;
    for (I32 i=0;i<list->count;i++) {
        if (list->ids[i]==id)
            at<U32>(sub_03a6f50(g_15c1f80),0x1cf4+4LL*i)+=amount;
    }
}

// @func 0x004055a0
bool sub_04055a0(void*)
{
    if (g_151f734[0xe9]) return true;
    for (I32 i=0;i<64;i++)
        if (at<I32>(sub_03a6f50(g_15c1f80),0x1cf4+4*i)) return true;
    return false;
}

// @func 0x00405600
U32 GetAmmoPurchaseCountForWeaponSlot(void* p,U32 screen,U32 slot)
{
    RECON_ASSERT(screen<2,"screenIndex >= 0 && screenIndex < 2",BOOSTER_FILE,"GetAmmoPurchaseCountForWeaponSlot",0x4e1);
    if (slot==0xffffffff) slot=2;
    else if (slot>1) return 0;
    return state(p,screen).ammo[slot];
}

// @func 0x00405690
void IncrementAmmoPurchaseCountForWeaponSlot(void* p,U32 screen,U32 slot)
{
    RECON_ASSERT(screen<2,"screenIndex >= 0 && screenIndex < 2",BOOSTER_FILE,"IncrementAmmoPurchaseCountForWeaponSlot",0x4ef);
    if (slot==0xffffffff) slot=2;
    else if (slot>1) return;
    ++state(p,screen).ammo[slot];
}

// The two zero returns and the empty callback are complete in the retail image.
// @func 0x00405710
I32 sub_0405710() { return 0; }

// @func 0x00405720
I32 sub_0405720() { return 0; }

// @func 0x00405730
void sub_0405730() {}

// @func 0x00405740
void sub_0405740()
{
    g_15dd360=0;
    sub_0402b10(g_15dd368);
}

// Effects persisted in a local player's save record at 0x404500.
// A record is 0x30 bytes. Slot kind 2 has a dedicated entry at +0x2dc.
static void saveEffects(U8* save,const Unk_NetBoosterLevel* level)
{
    for (U32 i=0;i<level->m_numEffects;i++) {
        const auto& effect=level->m_pEffects[i];
        if (effect.m_type==0xf35ffc3e) {
            auto def=sub_06be9d0(effect.m_id);
            if (!def) continue;
            U32 index=at<U32>(def,0x14);
            if (index<=14) at<I32>(save,0x30+0x30*index)=(I32)effect.m_value;
        } else if (effect.m_type==0x47a25f2c) {
            U32 id=effect.m_id;
            auto def=sub_06be9d0(id);
            if (def) {
                U32 index=at<U32>(def,0x14);
                U8* record=nullptr;
                if (def->m_slotKind==2) record=save+0x2dc;
                else if (index<=14) record=save+0xc+0x30*index;
                if (record) {
                    record[0x28]=1;
                    memset(record+8,0,16);
                    at<I32>(record,0x18)=at<I32>(record,0x1c)=-1;
                    at<I32>(record,0x24)=0;
                    at<I32>(record,4)=0;
                    at<U32>(record,0)=id;
                }
            }
            I32 amount=(I32)effect.m_value;
            I32 slot=sub_045a070(sub_06c3fc0(id));
            if (slot>=0) at<U16>(save,0x380+2LL*slot)+=amount;
        }
    }
}

// @func 0x00404220
bool sub_0404220(void* p,U32 screen,U32 icon)
{
    if (!Unk_NetIsNetGame()) return false;
    void* b=sub_0403a80(p,screen,icon,-1);
    if (!b) return false;
    auto t=sub_03ecb60(g_15d5d40,screen);
    if (!t) return false;
    bool local=sub_0384e30(t);
    if (local) {
        if (!sub_0381160(screen)) return false;
        SetUpgradeState(p,screen,sub_0381140(screen)+0x484);
    }
    if (!sub_0403e50(p,screen,icon)) return false;
    I32 level=GetInGameStoreBoosterLevelForSale(p,screen,icon,-1);
    I32 cost=sub_0404040(p,screen,icon);
    auto& u=state(p,screen);
    if (cost>0) {
        if (u.currency<cost) return false;
        u.currency-=cost;
    }
    I32 oldLevel=u.level[icon];
    u.level[icon]=level;
    ++u.purchases[icon];
    bool changed=false;
    if (icon==1) {
        changed=u.level[2]!=0;
        u.level[2]=0;
    }
    sub_0403d90(p,screen,icon,false);
    if (local) {
        U8* save=sub_0381140(screen);
        sub_04049e0(p,screen,save+0x484);
        saveEffects(save,(const Unk_NetBoosterLevel*)(at<U8*>(b,16)+40LL*level));
    }
    I32 slot=sub_0404200(icon);
    if (oldLevel==level) sub_04379a0(t->vf_00(),-1,0,slot);
    sendLevel(p,t,at<U32>(b,0),level,slot);
    if (icon==1) {
        if (!changed) sub_04379a0(t->vf_00(),-1,0,5);
        sendLevel(p,t,special2,0,5);
    }
    if (icon<=1) {
        alignas(16) U8 info[0x220];
        sub_07033f0(info,icon==0 ? 0x5f89a554 : 0x100ad05b,0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
    }
    return true;
}
