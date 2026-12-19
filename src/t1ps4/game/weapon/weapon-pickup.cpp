// t1ps4/src/game/weapon/weapon-pickup.cpp (TU 660)
// WeaponPickup and Active named by 0x676c60. [I] fields from spawn and interaction.
#include "unk/static-init.h"
#include "unk/game-weapon-pickups.h"
#include "unk/level.h"
#include <float.h>
using namespace Unk_Pickup;

extern Unk_TypeRecord g_160e138;
static Unk_StaticWord g_160e134(0);
extern Unk_StateRecord g_160e1c8;
extern U8 g_15dee08[];
extern U8* const g_1512a10;
struct Unk_NetWeaponDef;
struct Unk_NetWeaponInfo;
const Unk_NetWeaponDef* sub_06be9d0(U32);
const Unk_NetWeaponInfo* sub_06bf230(U32);
void* sub_06bf260(U32);
bool sub_04a1330(Process*,U32,U32);
bool sub_04a1360(Process*,U32);
bool sub_04a1410(Process*,const void*,U32);
Character* sub_0095ba0(Process*);
struct Unk_AiWeaponSkill;
const Unk_AiWeaponSkill* sub_00bf4e0(Character*,U32,U32*);
void* GiveWeapon(Character*,U32,I32,bool*);
I32 sub_045a1d0(U32,U32*,I32);
I32 sub_07e00e0(Process*,U32);
void sub_041d5e0(Process*,U32);
U32 sub_0be8610(U32,const char*,bool);
Character* GetPlayer(I32);
Locator sub_074a020(I32);
void sub_06127b0(void*,U32,U32,const V*,I32,I32,float);
static const char kFile[]="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/weapon-pickup.cpp";

class WeaponPickup : public ProcessPickup {
public:
    class Active;
    U32 weaponId;
    U16 field_504,mask;
    signed char levels[12];
    U32 field_514;
    I32 ammo;
    U32 icon;
    I32 field_520,field_524;
    U8 pad_528[24];

    WeaponPickup();
    ~WeaponPickup() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    U32 vf_330(U64) override;
    bool vf_698(Process*) override;
    void vf_58() override;
    Unk_PickupInteractControl* vf_6a0() override;
};
static_assert(sizeof(WeaponPickup)==0x540,"WeaponPickup");
class WeaponPickup::Active : public ProcessPickup::Active {   // OnEvent, Enter, Exit inherited (vtable 0x14cc200)
public:
    ~Active() override;
    void Update() override;
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
};
class Unk_14cc0e8 : public Unk_PickupInteractControl {
public:
    ~Unk_14cc0e8() override;
    __m128 vf_58(const void*,const void*) override;
    U32 vf_98(const void*,Process*) override;
    void vf_10(Process*,Process*,const Unk_InteractAnimArgs*) override;
    U32 vf_a8(const void*) override;
};

// @func 0x00675510
void* WeaponPickup_Factory(void*,void* p) {
    if (!p) p=::operator new(sizeof(WeaponPickup));
    return new(p) WeaponPickup;
}

// @func 0x006755c0
Process* sub_06755c0(Process* p) {
    return p && Unk_TypeRecordIsA(p->field_38,&g_160e138) ? p : nullptr;
}

// @func 0x00675600
const Process* sub_0675600(const Process* p) {
    return p && Unk_TypeRecordIsA(p->field_38,&g_160e138) ? p : nullptr;
}

// @func 0x00675640
bool sub_0675640(U32 id) {
    auto def=sub_06be9d0(id);
    if (def && at<U32>(def)==0xc8e0c46)
        return true;
    return false;
}

// @func 0x00675660
WeaponPickup::WeaponPickup() {
    field_514=0;
    memset((U8*)this+0x504,0,15);
    ammo=-1;
}

// @func 0x006756f0 sym=_ZN12WeaponPickupD2Ev
// @func 0x00675730 sym=_ZN12WeaponPickupD0Ev
WeaponPickup::~WeaponPickup() {}

// @func 0x00675770
I32 WeaponPickup::vf_60(Unk_ProcessSpawnInfo* info) {
    at<U8>(this,0x43)|=2;
    I32 status=ProcessPickup::vf_60(info);
    if (status>0) return status;
    auto sid=[&](U32 key,U32 fallback=0) { return slot<U32>(info,0x20,key,&fallback); };
    auto number=[&](U32 key,I32 fallback=0) { return slot<I32>(info,0x10,key,&fallback); };
    icon=0;
    if (auto data=at<void*>(info,0x28)) {
        field_410=at<float>(data);
        field_414=at<float>(data,4);
        field_418=at<float>(data,8);
        weaponId=at<U32>(data,0x14);
        field_504=at<U16>(data,0x18);
        mask=at<U16>(data,0x1a);
    } else {
        bool flag=false;
        m_instantRespawn=slot<bool>(info,8,0xee13e985,&flag);
        auto entity=at<void*>(info,0x58);
        if (entity && sub_079ea80(at<const Unk_EntityDbTable*>(entity,0x68),0xe8523f21)) vf_680();
        auto value=[&](U32 key) { float zero=0; return slot<float>(info,0x18,key,&zero); };
        field_410=value(0x6bcf0125);
        field_414=value(0xedb10959);
        field_418=value(0xcea90fd);
        auto defs=sub_06bee00();
        weaponId=sid(0xd862a057);
        if (!weaponId) {
            auto map=(Unk_DcMap*)sub_0bc4c30(0x4077a4a4);
            if (sub_0bbdbf0(defs,at<U32>(info,8))) weaponId=at<U32>(info,8);
            else if (auto id=(U32*)sub_0bc4820(map,((Unk_SpawnInfo_14ed1f0*)info)->sub_0a6ecf0())) weaponId=*id;
        }
        if (auto key=sid(0x30302f61))
            if (auto map=(Unk_DcMap*)LookupPointerOrDefault(key,nullptr))
                if (auto p=(U16*)sub_0bc4820(map,weaponId)) field_504=*p;
        field_520=number(0x2c58dfc3);
        field_524=number(0x10e2f7bc,-1);
        if (field_520) mask=3;
        ammo=number(0x28d45312,-1);
        if (g_15dee08[0x32] && sid(0xd23a4134)) icon=weaponId;
        static const U32 keys[]={0xa6823d56,0x1fddfb56,0x25892aad,0xd55af77c,0xb974c15c,
                                 0x93915cab,0x1ae0e0e1,0x40c05a11,0x728968b1,0xcf44841d};
        for (int i=0;i<10;++i) levels[i]=(signed char)number(keys[i]);
    }
    if (!weaponId) return 0xcf10002;
    at<bool>(this,0x400)=icon==0;
    auto def=sub_06be9d0(weaponId);
    auto game=sub_06bf230(weaponId);
    if (!def || !game) {
        sub_0c84610(6);
        sub_0c84a70(!def?"WeaponPickup - can't find weapon art def %s\n":"WeaponPickup - can't find weapon gameplay def %s\n","");
        return 0xcf10002;
    }
    if (sub_06bf260(weaponId) && ammo<0) {
        I32 count=sub_06825c0(weaponId);
        ammo=count<0 ? 0 : count;
    }
    if (g_15198f8.sub_00727f0()>=5)
        ammo=(I32)__builtin_ceilf(ammo*at<float>(g_15198f8.sub_0072830(),0x7c));
    if (g_15198f8.sub_00727f0()<4) {
        sub_07dde20(this,sid(0xbe2ac4b1,field_504 ? 0x623fda49 : at<U32>(def,0x40)),true);
        sub_07ddf80(this,1.f);
    }
    if (auto draw=sub_07e0050(this)) sub_0ad0930(draw,0x48000);
    return 0;
}

// @func 0x00675ce0
U32 WeaponPickup::vf_330(U64 out) {
    U32 ids[16],count=0;
    auto append=[&](U32 id,bool nonnegative) {
        I32 index=sub_07e00e0(this,id);
        if (nonnegative ? index>=0 : index!=-1) ((I32*)out)[count++]=index;
    };
    I32 n=sub_045a1d0(mask,ids,16);
    for (I32 i=0;i<n;++i) append(ids[i],false);
    append(0xf35ffc3e,false);
    if (!g_15dee08[0x32] && weaponId!=0xb46b5641 && levels[5]<=1) {
        append(0x554bee1f,true);
        if (levels[5]<=0) append(0x518af3a8,true);
    }
    append(0x4dc2bc5c,true);
    append(0x9d6e8a96,true);
    return count;
}

// @func 0x00675e10
bool WeaponPickup::vf_698(Process* who) {
    auto def=sub_0bbdbf0(sub_06bee00(),weaponId);
    if (!def || (field_425&1)) return false;
    if (auto player=sub_049c950(who)) {
        if (sub_04a1330(player,weaponId,mask)) return sub_04a1360(player,weaponId);
        if (!sub_04a1410(player,def,weaponId)) return false;
        return at<I32>(def,8)!=3 || !slot<bool>(at<void*>(player,0x11c0),0xe8,weaponId);
    }
    auto npc=sub_0095ba0(who);
    if (!npc) return false;
    if (sub_00bf4e0(npc,weaponId,nullptr)) return true;
    auto inventory=at<void*>(at<void*>(at<void*>(npc,0x610),8),0xb0);
    if (!inventory) return false;
    U32 id=sub_06c3fc0(weaponId);
    return id && slot<bool>(inventory,0xd8,id);
}

// @func 0x00675f60
Unk_ProcessStateObj* WeaponPickup::Active::StateFactory(const Unk_StateRecord* rec,void*) {
    auto p=new(::operator new(sizeof(Active))) Active;
    p->m_pRecord=rec;
    return p;
}

// @func 0x00675f90
void WeaponPickup::vf_58() { sub_0a802a0(this,&g_160e1c8); }

// @func 0x00675fa0
__m128 Unk_14cc0e8::vf_58(const void* a,const void* b) {
    auto pSelf=(WeaponPickup*)sub_06755c0((Process*)a);
    RECON_ASSERT(pSelf,"pSelf",kFile,"GetBaseCost",370);
    if (sub_02d8fe0(pSelf)) return Unk_PickupInteractControl::vf_58(a,b);
    auto cost=vf_c8(pSelf,b,true);
    auto player=sub_049c950((Process*)b);
    if (player && sub_04a1330(player,pSelf->weaponId,pSelf->mask) &&
        pSelf->ammo==0 && sub_06bf0a0(pSelf->weaponId)) return _mm_setr_ps(FLT_MAX,1,0,0);
    return cost;
}

// @func 0x006760c0
U32 Unk_14cc0e8::vf_98(const void* a,Process* who) {
    auto pSelf=(WeaponPickup*)sub_06755c0((Process*)a);
    RECON_ASSERT(pSelf,"pSelf",kFile,"GetHudIcon",393);
    if (sub_02d8fe0(pSelf)) return Unk_PickupInteractControl::vf_98(a,who);
    auto player=sub_049c950(who);
    if (!player) return 0;
    auto def=sub_0bbdbf0(sub_06bee00(),pSelf->weaponId);
    auto opt=sub_06bf260(pSelf->weaponId);
    if (!def || (pSelf->field_425&1)) return 0;
    if (opt && at<U32>(opt,0x70) && sub_04a1330(player,pSelf->weaponId,pSelf->mask))
        return at<U32>(opt,0x70);
    return pSelf->mask ? sub_0be8610(pSelf->weaponId,"-upgraded",true) : pSelf->weaponId;
}

// @func 0x00676230
void Unk_14cc0e8::vf_10(Process* a,Process* who,const Unk_InteractAnimArgs* pArgs) {
    auto pSelf=(WeaponPickup*)sub_06755c0(a);
    RECON_ASSERT(pSelf,"pSelf",kFile,"OnInteract",424);
    if (sub_02d8fe0(pSelf)) return Unk_PickupInteractControl::vf_10(a,who,pArgs);
    if (auto player=sub_049c950(who)) {
        auto def=sub_0bbdbf0(sub_06bee00(),pSelf->weaponId);
        if (!def || !sub_04a1410(player,def,pSelf->weaponId)) {
            pSelf->field_425&=~1;
            if (pSelf->field_424_2) sub_041d5e0(player,pSelf->field_a8);
            return;
        }
        struct {
            U32 id;
            I32 ammo;
            signed char levels[12];
            U32 mask;
            I32 field_524,field_520,buff;
            U32 pad;
        } data;
        data.id=pSelf->weaponId;
        data.ammo=pSelf->ammo;
        memcpy(data.levels,pSelf->levels,12);
        data.mask=pSelf->mask;
        data.field_524=pSelf->field_524;
        data.field_520=pSelf->field_520;
        Unk_ProcessHandle handle={player->m_pHandle,player->field_8c};
        data.buff=g_151dbf8.sub_038d710(0xa92deceb,handle,0,nullptr);
        auto loc=pSelf->m_boundFrame.GetLocatorWs();
        Unk_Event e;
        sub_00134e0(&e,0xfb1091a3,nullptr,0);
        auto push=[&](Unk_BoxedValue v) {
            RECON_ASSERT(e.m_numParams<64,"m_numParams < kMaxFixedParams","../../shared/src\\ndlib/process/event.h","PushParam",184);
            e.m_params[e.m_numParams++]=v;
        };
        Unk_BoxedValue v;
        v.m_type=9;
        sub_0becb40((void**)&v,&data);
        push(v);
        push({0,0,2});
        push({0,0,1});
        v.m_type=12;
        sub_0becb40((void**)&v,&loc);
        push(v);
        v.m_type=1;
        at<bool>(&v)=pSelf->field_424_3;
        push(v);
        push(v);
        sub_0a72050(&e,player,false);
        if (!vf_e8())
            if (auto art=sub_06be9d0(pSelf->weaponId))
                sub_06c3a20(pSelf,player,at<U32>(art,0xc8),at<U32>(art,0xcc),at<U32>(art,0xd0));
        Unk_PickupInteractControl::vf_10(a,who,pArgs);
        sub_0a72680(&e);
        return;
    }
    if (auto npc=sub_0095ba0(who)) {
        bool ok=false;
        if (GiveWeapon(npc,pSelf->weaponId,pSelf->ammo,&ok) || ok) {
            if (!pSelf->m_instantRespawn) {
                pSelf->field_425|=1;
                pSelf->vf_680();
            } else pSelf->vf_58();
        }
    }
}

// @func 0x00676850
U32 Unk_14cc0e8::vf_a8(const void* a) {
    auto pSelf=(WeaponPickup*)sub_06755c0((Process*)a);
    RECON_ASSERT(pSelf,"pSelf",kFile,"GetHudAmmoCount",502);
    if (sub_0a7f180(pSelf,0xc82fa912)) return pSelf->ammo;
    return NdInteractControl::vf_a8(a);
}

// @func 0x00676900 sym=_ZN11Unk_14cc0e8D2Ev
// @func 0x00676910 sym=_ZN11Unk_14cc0e8D0Ev
Unk_14cc0e8::~Unk_14cc0e8() {}

// @func 0x00676930
Unk_PickupInteractControl* WeaponPickup::vf_6a0() { return new Unk_14cc0e8; }

// @func 0x00676970 sym=_ZN12WeaponPickup6ActiveD2Ev
// @func 0x00676980 sym=_ZN12WeaponPickup6ActiveD0Ev
WeaponPickup::Active::~Active() {}

// @func 0x006769a0
void WeaponPickup::Active::Update() {
    NdDrawableObject::Active::Update();
    auto p=(WeaponPickup*)m_pOwner;
    U32 id=p->icon;
    if (!id) return;
    auto pos=p->m_boundFrame.GetLocatorWs().m_pos;
    I32 i=0;
    do {
        if (auto player=GetPlayer(i)) {
            auto cam=sub_074a020(i);
            V range=_mm_set1_ps(15);
            Unk_ProcessHandle h={player->m_pHandle,player->field_8c};
            if (g_151dbf8.sub_038d380(0x23032cbb,h,nullptr))
                range=_mm_set1_ps(g_151dbf8.sub_038d490(0x23032cbb,h,0,nullptr));
            else if (auto f=(float*)LookupPointerOrDefault(0xaf0c0e33,nullptr)) range=_mm_set1_ps(*f);
            if (sub_06e0110(pos,cam.m_pos,range)) {
                auto forward=UnkQ_Rotate(cam.m_rot.m,axisZ());
                auto delta=unit(pos.m-cam.m_pos.m,_mm_setr_ps(1,0,0,0));
                if (UnkV_Dot3(delta,forward)[0]>.707f) {
                    V point=pos.m+_mm_setr_ps(0,.25f,0,.25f);
                    sub_06127b0(g_1512a10+i*0x5f0,m_pOwner->field_8c,id,&point,0,0,-1);
                }
            }
        }
    } while (++i<(at<bool>(g_156a488,0x2ea1)?1:2));
}

// @func 0x00676c60 sym=_GLOBAL__sub_I_weapon_pickup.cpp
static struct Unk_Init660 {
    Unk_Init660() {
        static const char name[]="WeaponPickup";
        U32 id=StringToStringId(name,true);
        sub_0beb8e0(&g_160e138,(void*)name,id,WeaponPickup_Factory,0x10000,StringToStringId("ProcessPickup",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_160e138,g_1520448);
        sub_001b9a0(&g_160e1c8,name,"Active",WeaponPickup::Active::StateFactory,StringToStringId("Active",true),6);
    }
} s_init660;
