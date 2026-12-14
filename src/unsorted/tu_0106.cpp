// TU 106. NPC item selection, spawn parameters and placement.
// Field roles inferred from the NPC and item-drop tables.
#include "unk/game-ai.h"
#include "unk/game-object.h"
#include "unk/level.h"
#include "unk/msg.h"
#include "unk/game-net.h"
#include "unk/script.h"
#include "unk/ndlib-util.h"

struct Unk_CastJob;
struct Unk_AnimDataSub28;
struct Unk_07fde00;
struct Unk_15198f8;
struct Unk_WeaponDefEntry;
struct Unk_AmmoDropList;
struct Unk_ItemDropEntry;
struct Unk_ItemDropList;
extern Unk_15198f8 g_15198f8;
extern U8 g_15eed78[];
Unk_ProcessHandle g_156ffa0;
U32 sub_03ed940(void*);
Character* GetPlayer(I32);
const Unk_WeaponDefEntry* sub_004cc80(U32,bool);
U32 sub_004d610();
bool sub_004d8e0(const Unk_ItemDropList*,Process*);
const Unk_ItemDropEntry* sub_004daf0(const Unk_ItemDropList*,bool);
const Unk_ItemDropEntry* sub_004dea0(const Unk_ItemDropList*);
I32 sub_004e110(U32);
const Unk_ItemPickupEntry* sub_004e1c0(U32,I32);
const Unk_ItemPickupEntry* sub_004e2d0(U32);
const Unk_ItemPickupEntry* sub_004e330(U32,I32);
const Unk_ItemPickupEntry* sub_004e3b0(U32,I32);
bool sub_004e430(U32,U32,bool*);
I32 sub_04f4bd0(void*,I32,U32,I32);
I32 sub_06850c0(const Unk_AmmoDropList*);
const Unk_DcHashTable* sub_06bee00();
U32 sub_06c0f30(const void*);
void sub_0072b90(Unk_15198f8*);
void sub_0072c30(Unk_15198f8*);
void sub_0072d30(Unk_15198f8*);
I32 sub_0072e80(const Unk_15198f8*);
void* sub_07e29c0(NdGameObject*);
bool sub_07feed0(Unk_07fde00*,U32);
void sub_0a7f3f0(Process*,void*);
bool sub_0bebb00(const Unk_TypeRecord*,U32);
void sub_0bedc00(const char*,...);
void* sub_07dcc00(NdGameObject*);
I32 sub_07e00e0(Process*,U32);
void dropCastInit(Unk_CastJob*) asm("_ZN13Unk_958RayJobC1Ev");
void dropCastOpen(Unk_CastJob*,U32,U32,U32,U32,void*,int) asm("_ZN13Unk_958RayJob4OpenEjjjjPvi");
void dropCastWait(Unk_CastJob*) asm("_ZN12ICollCastJob11sub_0927f80Ev");
void dropCastDestroy(Unk_CastJob*) asm("_ZN12ICollCastJobD2Ev");
void sub_0935e50(Unk_CastJob*,const char*,I32,const char*,I32);
bool sub_0935fa0(Unk_CastJob*);
void sub_0935fd0(Unk_CastJob*,I32,const Unk_Vec4*,const Unk_Vec4*);
void sub_0936310(Unk_CastJob*,I32,U64,U64,const void*);
bool sub_0936800(Unk_CastJob*,I32,I32);
Unk_Vec4 sub_0936a50(Unk_CastJob*,I32,I32);
Unk_Vec4 sub_0936ab0(Unk_CastJob*,I32,I32);
void* sub_09f88d0(void*);
const Unk_Vec4* sub_09f6a80(const Unk_AnimDataSub28*,U32);
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
void* operator new(size_t);

namespace {
template<class T> T& at(const void* p,I32 off) { return *(T*)((U8*)p+off); }
template<class R> R slot(Character* npc,int offset)
{
    using F = R(*)(Character*);
    return (*(F**)npc)[offset/8](npc);
}
__m128 cross(__m128 a,__m128 b)
{
    return _mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9);
}
__m128 rotate(__m128 q,__m128 v)
{
    auto c = cross(q,v);
    auto delta = c*_mm_set1_ps(q[3])+cross(q,c);
    return v+delta+delta;
}
Unk_Vec4 forward(__m128 q)
{
    return _mm_set_ps(2*(q[1]*q[2]-q[3]*q[0]),1-2*(q[0]*q[0]+q[1]*q[1]),
                      2*(q[1]*q[2]-q[3]*q[0]),2*(q[0]*q[2]+q[3]*q[1]));
}
}


// @func 0x000c5960
Locator sub_00c5960(Character* npc)
{
    auto& frame = at<BoundFrame>(npc,0xd0);
    if (!(at<U16>(npc,0xcd8)&0x400)) {
        auto joint = sub_07e00e0((Process*)npc,0x12249e7c);
        auto control = joint>=0 ? sub_07dcc00((NdGameObject*)npc) : nullptr;
        auto poses = control ? (const Unk_AnimDataSub28*)sub_09f88d0(control) : nullptr;
        if (poses) {
            Unk_Vec4 start(sub_09f6a80(poses,joint)->m + _mm_set_ss(-0.2f));
            Unk_Vec4 end(start.m+_mm_set_ps(-2,0,-2,0));
            alignas(16) U8 storage[0xd0];
            auto job = (Unk_CastJob*)storage;
            dropCastInit(job);
            dropCastOpen(job,1,1,0,6,nullptr,0);
            sub_0935fd0(job,0,&start,&end);
            Unk_ProcessHandle ignore = {};
            sub_0936310(job,0,2,0,&ignore);
            sub_0935e50(job,"",0,"",1);
            dropCastWait(job);
            if (sub_0935fa0(job) && sub_0936800(job,0,0)) {
                auto pos = sub_0936a50(job,0,0);
                auto normal = sub_0936ab0(job,0,0);
                auto rot = sub_0c6e230(forward(frame.GetLocatorWs().m_rot.m),normal,true);
                dropCastDestroy(job);
                return Locator(pos.m,rot.m);
            }
            dropCastDestroy(job);
        }
    }
    auto loc = frame.GetLocatorWs();
    auto parent = frame.GetParentSpace();
    auto rot = parent->m_rot.m;
    auto pos = parent->m_pos.m + rotate(rot,at<Unk_Vec4>(npc,0x700).m);
    Unk_Vec4 normal(rotate(rot,slot<Unk_Vec4>(npc,0x890).m));
    auto d = pos-loc.m_pos.m;
    d *= d;
    if ((d[0]+d[1])+d[2]<9.f) {
        loc.m_rot = sub_0c6e230(forward(loc.m_rot.m),normal,true);
        loc.m_pos.m = pos;
    }
    return loc;
}

namespace {
struct DropSource {
    Character* npc;
    EntitySpawner* spawner;
    U32 userId;
    U32 level;
    bool remember;

    Unk_EntityDbValue* property(U32 key) const
    {
        return spawner ? sub_079ea80(at<Unk_EntityDbTable*>(spawner,0x68),key) : nullptr;
    }
    U32 id(U32 key) const
    {
        U32 fallback = 0;
        auto v = property(key);
        return v ? sub_079eba0(v,&fallback) : fallback;
    }
    bool flag(U32 key) const
    {
        bool fallback = false;
        auto v = property(key);
        return v ? sub_079eb50(v,&fallback) : fallback;
    }
    Unk_SpawnInfo_14ed1f0* make(U32 type,const Locator& loc,U32 name,U32 tag,U32 bytes) const
    {
        auto spawn = new Unk_SpawnInfo_14ed1f0(type,g_1769bb0.field_f8);
        at<Locator*>(spawn,0x20) = new Locator(loc);
        at<U32>(spawn,0x60) = name;
        auto data = ::operator new(bytes);
        __builtin_memset(data,0,bytes);
        at<U32>(data,0x10) = tag;
        at<void*>(spawn,0x28) = data;
        return spawn;
    }
    Unk_SpawnInfo_14ed1f0* pickup(const Unk_ItemPickupEntry* entry,I32 amount,const Locator& loc,bool specific) const
    {
        auto spawn = make(0x5904944a,loc,entry->field_08,specific ? 0x5013b188 : 0x506a841a,40);
        auto data = at<void*>(spawn,0x28);
        at<U32>(data,0x14) = entry->m_id;
        at<U32>(data,0x18) = specific ? 0 : userId;
        at<U32>(data,0x1c) = level;
        at<I32>(data,0x20) = amount;
        return spawn;
    }
    static void offset(Locator& loc,U32 item)
    {
        if (item==0xb2a7bceb)
            loc.m_pos.m += rotate(loc.m_rot.m,_mm_set_ps(0.09f,0,0.09f,0));
    }
    Unk_SpawnInfo_14ed1f0* explicitDrop(U32 item) const
    {
        if (auto def = sub_0bbdbf0(sub_06bee00(),item)) {
            auto loc = sub_00c5960(npc);
            offset(loc,item);
            auto spawn = make(0x262e333b,loc,StringToStringId(at<const char*>(def,0x20),true),0x8ab68ecb,28);
            at<U32>(at<void*>(spawn,0x28),0x14) = item;
            return spawn;
        }
        I32 amount = -1;
        if (auto v = property(0x51486edc))
            amount = sub_079eb40(v,&amount);
        auto entry = sub_004e330(item,amount);
        if (!entry)
            entry = sub_004e3b0(item,amount);
        if (entry)
            return pickup(entry,amount,sub_00c5960(npc),true);
        if (amount<0)
            amount = sub_004e110(item);
        if (amount<=0)
            return nullptr;
        entry = sub_004e1c0(item,amount);
        return entry ? pickup(entry,amount,sub_00c5960(npc),false) : nullptr;
    }
    const Unk_ItemDropList* table() const
    {
        if (!g_15dee08[0x32] && g_1645f10.sub_07ce520(sub_0062b50(0),at<U8>(npc,0x178)))
            return nullptr;
        I32 kind = 0;
        if (at<U32>(npc,0x30)!=0x72294e11)
            kind = slot<void*>(npc,0xd30) ? 2 : 1;
        U32 mode = 0;
        if (g_15dee08[0x32]) {
            auto game = sub_03ed940(g_15d5d40);
            if (game<=2)
                mode = game+1;
        }
        auto key = id(0x63b262e1);
        if (!key) {
            if (kind==2) {
                auto selected = sub_004d610();
                auto obj = slot<void*>(npc,0x728);
                if (sub_004e430(selected,obj ? sub_06c0f30(obj) : 0,nullptr))
                    return nullptr;
            }
            static const U32 defaults[3][4] = {
                {0xfd7a037b,0xd69a26ce,0xf2ceb2b4,0xd1b3d78c},
                {0xa20fefed,0xe8f25293,0xcca6c6e9,0x517b4716},
                {0x158465e3,0,0,0}
            };
            key = sub_004d610();
            if (!key)
                key = defaults[kind][mode];
        }
        if (!key)
            return nullptr;
        auto list = (const Unk_ItemDropList*)LookupPointerOrDefault(key,nullptr);
        if (!list)
            sub_0bedc00("Failed to look up ammo drop-type table '%s\n","");
        return list;
    }
    Unk_SpawnInfo_14ed1f0* select()
    {
        if (spawner) {
            if (auto required = id(0x2e8dac35)) {
                auto data = (Unk_07fde00*)sub_07e29c0((NdGameObject*)npc);
                if (data && !sub_07feed0(data,required))
                    return nullptr;
            }
            if (flag(0xe9730940))
                return nullptr;
            auto group = id(0xc21d77bd);
            auto name = id(0x376fc520);
            if (group && name) {
                auto spawn = make(0x67a82b28,sub_00c5960(npc),name,0x957c3b70,20);
                at<U32>(spawn,0x3c) = group;
                return spawn;
            }
            if (auto item = id(0x6a70a14f))
                return explicitDrop(item);
        }
        auto list = table();
        if (!list)
            return nullptr;
        bool force = flag(0x387cd866);
        auto settings = &g_15198f8;
        bool bonus = (at<U8>(settings,12) &&
                      at<I32>(at<void*>(GetContextProcess(),0xb0),16)>at<I32>(settings,0x14)) ||
                     sub_0072e80(settings)>2;
        bool special = at<U8>(settings,12) &&
                       at<I32>(at<void*>(GetContextProcess(),0xb0),16)>at<I32>(settings,0x18) &&
                       sub_0072e80(settings)>1;
        bool needed;
        {
            Unk_ScopedProcessWriteLock lock("",0,"");
            needed = !g_15dee08[0x32] && sub_004d8e0(list,(Process*)GetPlayer(0));
        }
        remember = needed && !Unk_ProcessFromHandleNoMark(g_156ffa0.m_pRec,g_156ffa0.m_id);
        bool adaptive = needed && at<float>(settings,0x50)<=0;
        auto selected = special ? sub_004dea0(list) : sub_004daf0(list,bonus || remember || force);
        if (!selected)
            return nullptr;
        auto item = at<U32>(selected,0);
        if (item==0xf114b39d)
            return nullptr;
        I32 amount = 1;
        if (!special) {
            auto pair = (bonus || adaptive) ? sub_004cc80(item,true) : nullptr;
            auto def = pair ? at<void*>(pair,0) : nullptr;
            auto amounts = def ? at<Unk_AmmoDropList*>(def,0x88) : nullptr;
            amount = amounts ? sub_06850c0(amounts) : sub_004e110(item);
            if (!amount && force)
                amount = 1;
        }
        if (amount<=0)
            return nullptr;
        auto pickupEntry = special ? sub_004e2d0(item) : sub_004e1c0(item,amount);
        if (!pickupEntry)
            return nullptr;
        auto loc = sub_00c5960(npc);
        if (bonus && sub_0072e80(settings)<=2) {
            sub_0072b90(settings);
            sub_04f4bd0(g_15eed78,1,0x3717b19c,0);
        }
        if (special) {
            sub_0072c30(settings);
            sub_04f4bd0(g_15eed78,1,0xdec97580,0);
            offset(loc,item);
        }
        if (adaptive) {
            sub_0072d30(settings);
            sub_04f4bd0(g_15eed78,1,0x1446cb01,0);
        }
        return pickup(pickupEntry,amount,loc,false);
    }
};
}


// @func 0x000c4b10
void sub_00c4b10(Character* npc)
{
    slot<const char*>(npc,0x30);
    ScopedTempAllocator temp("",0,"");
    auto spawner = slot<EntitySpawner*>(npc,0x138);
    auto level = at<void*>(npc,0xa0);
    DropSource source = {npc,spawner,at<U32>(npc,0xa8),level ? at<U32>(level,0x74) : 0,false};
    auto spawn = source.select();
    if (spawn) {
        Locator result;
        auto p = sub_0a80bb0(spawn,&result);
        if (p) {
            if (source.remember) {
                g_156ffa0.m_pRec = p->m_pHandle;
                g_156ffa0.m_id = p->field_8c;
            }
            if (sub_0bebb00((const Unk_TypeRecord*)p->field_38,0x5a749586))
                at<U8>(p,0x424) &= ~4;
            if (auto owner = at<void*>(npc,0xa0))
                sub_0a7f3f0(p,owner);
        } else {
            sub_0bedc00("Npc %s's item drop with artgroup %s failed to spawn\n",slot<const char*>(npc,0x30),"");
        }
    }
    if (!spawn || !at<void*>(spawn,0x20))
        at<BoundFrame>(npc,0xd0).GetLocatorWs();
}
