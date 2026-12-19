// TU 453, net8. Game event storage, offsets and vtable slots from CUSA00552.
// The factory in TU 418 calls each constructor with untyped event storage.
// Names for payload fields and signatures without external evidence inferred.
#pragma once
#include "unk/net-event.h"
#include "unk/assert.h"
#include "unk/msg.h"
#include "unk/startup.h"
#include "unk/corelib-memory.h"
#include "unk/sce-net.h"
#include "unk/game-ai.h"
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/state-script.h"
#include "unk/level.h"
#include "unk/script.h"
#include <string.h>
#define EVENT453_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-event/net-event-weapon.cpp"
inline void* operator new(size_t,void* p) { return p; }
namespace Unk_Event453 {
template<class T> inline T& at(void* p,size_t offset)
{
    return *(T*)((U8*)p+offset);
}
template<class T> inline const T& at(const void* p,size_t offset)
{
    return *(const T*)((const U8*)p+offset);
}
inline void header(void* event,void* vtable,U8 type,bool flag)
{
    at<U8>(event,9) = 0;
    at<U8>(event,8) = type;
    at<U8>(event,10) = 1;
    at<bool>(event,11) = true;
    at<bool>(event,12) = flag;
    at<bool>(event,13) = false;
    at<void*>(event,0) = vtable;
}
inline void clear(void* event,size_t off,size_t size)
{
    memset((U8*)event+off,0,size);
}
inline void identity(void* event,size_t off)
{
    at<Unk_Vec4>(event,off) = _mm_setr_ps(0,0,0,1);
}
inline void log(I32 kind=1)
{
    sub_0c84ff0(0x16,kind);
    sub_0c84ff0(0x16,0);
}
}
extern void* vt_14b3c78[];
extern void* vt_14b3cd0[];
extern void* vt_14b3d28[];
extern void* vt_14b3d80[];
extern void* vt_14b3dd8[];
extern void* vt_14b3e30[];
extern void* vt_14b3e88[];
extern void* vt_14b3ee0[];
extern void* vt_14b3f38[];
extern void* vt_14b3f90[];
extern void* vt_14b3fe8[];
extern void* vt_14b4040[];
extern void* vt_14b4098[];
extern void* vt_14b40f0[];
extern void* vt_14b4148[];
extern void* vt_14b41a0[];
U32 sub_03f7a90(void*);
U32 sub_03eb320(void*,U32);
U32 sub_03eb250(void*,U32);
U32 sub_03eb600(void*,U32);
U32 sub_03d7420(Process*);
void sub_03eca40(void*,U32);
void sub_03f74c0(void*,void*,NdGameObject*);
Unk_NetPlayerTracker* sub_03ecb60(void*,I32);
bool sub_0bebb00(const Unk_TypeRecord*,U32);
struct Unk_NetInteractableEntry;
Unk_NetInteractableEntry* sub_0411b70(NetInteractableManager*,U32)
    __asm__("_ZN22NetInteractableManager4FindEj");
bool LookupArtGroupAndIndex(U32*,I32*,U32,const void*,U8* const*);

void sub_06bc370(Process*);
namespace Unk_Event453 {
template<class R,class... T> inline R invoke(void* p,size_t offset,T... args)
{
    return at<R(*)(void*,T...)>(at<void*>(p,0),offset)(p,args...);
}
inline Process* resolve(const void* p,size_t off=0)
{
    return Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,off),at<U32>(p,off+8));
}
inline U32 objectId(const void* p) { return at<U32>(p,0xa8); }
inline Process* findProcess(U32 id) { return sub_0a7a3d0(&g_1769bb0,id); }
inline BoundFrame& frame(void* p) { return at<BoundFrame>(p,0xd0); }
inline Unk_Vec4 position(void* p) { return frame(p).GetLocatorWs().m_pos; }
inline U32 trackerId(void* p) { return invoke<U32>(p,0); }
inline void walk(size_t root,Unk_ProcessWalkFn fn,void* data)
{
    sub_0a7a750(&g_1769bb0,at<Process*>(&g_1769bb0,root),fn,data);
}
inline void* allocate(U32 size,U32 alignment)
{
    Unk_AllocContext ctx = {0x14};
    return ::operator new(size,&ctx,alignment);
}
inline void release(void* event)
{
    if (!--at<U8>(event,10)) {
        sub_0c7cfe0("",0,"");
        Unk_AllocContext ctx = {0x14};
        sub_0c7e290(&ctx);
        invoke<void>(event,8);
    }
}
inline void broadcast(void* event,bool local=false)
{
    sub_03f6e70(g_15d5d40,event);
    if (local)
        invoke<void>(event,0x20,(Unk_NetEventConnection*)nullptr);
    release(event);
}
inline void sendToHost(void* event,bool ready)
{
    if (ready) {
        if (sub_03f3780(g_15d5d40))
            invoke<void>(event,0x20,(Unk_NetEventConnection*)nullptr);
        else
            sub_03f7660(g_15d5d40,event);
    }
    release(event);
}
inline void push()
{
    Unk_AllocContext ctx = {0x14};
    PushAllocator(&ctx,"",0,"");
}
inline void animation(void* event,size_t off,Process* obj,const void* hint,const char* fn,int line)
{
    U32& group = at<U32>(event,off);
    I32& index = at<I32>(event,off+4);
    group = 0;
    index = -1;
    if (hint && obj)
        if (auto* p=sub_049c950(obj))
            if (LookupArtGroupAndIndex(&group,&index,at<U32>(hint,0x18),hint,at<U8**>(p,0x2770))) {
                RECON_ASSERT(U32(index)<4096,"(m_animIndex & (~0U<<NetSnapshot::kAnimIdBits)) == 0",
                             EVENT453_FILE,fn,line);
                RECON_ASSERT(index!=-1,"m_animIndex != -1",EVENT453_FILE,fn,line+1);
            }
}
}
void sub_0389ff0(Unk_NetPlayerTracker*,U64,int8_t);
namespace Unk_Event453 {
inline float distanceSquared(Unk_Vec4 a,Unk_Vec4 b)
{
    __m128 d = _mm_sub_ps(a.m,b.m);
    __m128 sq = _mm_mul_ps(d,d);
    __m128 sum = _mm_add_ps(sq,_mm_permute_ps(sq,0x39));
    return _mm_cvtss_f32(_mm_add_ps(_mm_permute_ps(sq,0x4e),sum));
}
}
void sub_06ba550(const BoundFrame*,U32,U32,Process*,bool);
struct ConversationHandle;
extern U8 g_1565d90[];
extern ConversationHandle g_16207d0;
void sub_0017270(void*,StringId32,Character*,const void*,const ConversationHandle*,const void*);
void sub_0becb20(BoxedValue*,Unk_ProcessHandle);
void sub_0becb40(void**,void*);
namespace Unk_Event453 {
inline void dispatch(Process* target,U32 id,Unk_BoxedValue* args)
{
    Unk_BoxedValue result;
    sub_0a71ca0(&result,nullptr,0,id,target->m_pHandle,target->field_8c,
                args,args+1,args+2,args+3);
}
inline void boxPtr(Unk_BoxedValue& arg,void* p)
{
    sub_0becb40((void**)&arg.m_value,p);
    arg.m_type = 9;
}
inline void boxObject(Unk_BoxedValue& arg,Process* obj)
{
    Unk_ProcessHandle h = {};
    if (obj) h = {obj->m_pHandle,obj->field_8c};
    sub_0becb20((BoxedValue*)&arg,h);
    arg.m_type = 10;
}
}
#include "unk/game-weapon.h"
bool sub_03fdc60(void*,U32);
Process* sub_03aded0(Process*);
struct Unk_PackageMgr;
struct Unk_Package;
extern Unk_PackageMgr g_1754d68;
void* sub_0a583f0(Unk_PackageMgr*,U32,const Unk_Package*);
void* sub_0a5c960(const void*,U32);
void* sub_069d000(NdGameObject*);
void sub_069bf40(void*,Locator*,U32);
namespace Unk_Event453 {
inline void notify(Process* obj,U32 anim,U8 flag)
{
    Unk_BoxedValue args[4] = {{anim,0,3},{flag,0,1}};
    dispatch(obj,0x075166b4,args);
}
inline Process* memberObject(U32 id)
{
    auto* t = sub_03f1850(g_15d5d40,id);
    return t ? resolve(t,8) : nullptr;
}
inline Unk_ProcessHandle ownerHandle(void* event,bool send)
{
    U32 id = at<U32>(event,0x18);
    Process* owner;
    if (at<U8>(event,0x14)) {
        owner = memberObject(id);
    } else {
        auto* h = sub_03f5870(g_15d5d40,id);
        if (!h) return {};
        owner = resolve(h);
    }
    if (!owner) {
        log();
    } else if (auto* obj = sub_07dbfd0(owner)) {
        if (send) notify(obj,0,0);
        return {obj->m_pHandle,obj->field_8c};
    }
    return {};
}
inline void spawn(U32 type,Locator* loc,void* data,U32 id)
{
    Unk_SpawnInfo_14ed1f0 info(type,at<Process*>(&g_1769bb0,0xc0),loc,data);
    if (auto* p = sub_0a80bb0(&info,nullptr))
        sub_0a802f0(p,id);
    else log();
}
inline U32 animationId(Process* source,void* payload,int line)
{
    auto* actor = sub_03aded0(source);
    if (!actor) return 0xc45cf708;
    U32 key = at<U32>(payload,0);
    auto* group = key<=6 ? at<void*>(actor,0x10b8+key*8) : sub_0a583f0(&g_1754d68,key,nullptr);
    RECON_ASSERT(group,"pAnimArtGroup",EVENT453_FILE,"Execute",line);
    U32 index = at<U32>(payload,4);
    if (!group || index==~0u) return 0;
    void* item = sub_0a5c960(at<void*>(at<void*>(group,0x30),0x10),index);
    return StringToStringId(at<const char*>(item,0),true);
}
inline Unk_Vec4 normalize(__m128 v)
{
    __m128 length2 = _mm_set1_ps(distanceSquared(v,_mm_setzero_ps()));
    __m128 r = _mm_rsqrt_ps(length2);
    __m128 error = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(r,r),length2),_mm_set1_ps(-1));
    return _mm_mul_ps(v,_mm_add_ps(r,_mm_mul_ps(_mm_mul_ps(r,_mm_set1_ps(.5f)),
                                                _mm_sub_ps(_mm_setzero_ps(),error))));
}
}
#include "unk/game-explosion.h"
void sub_0032b70(void*,const void*);
namespace Unk_Event453 {
inline void apply(Unk_BlastAttack* data,Process* obj)
{
    if (obj) sub_003c800((Unk_NetAttack*)data,obj->m_pHandle,obj->field_8c);
}
inline I32 outcome(Unk_NetPlayerTracker* t,Character* obj,Unk_BlastAttack* info,U32 amount)
{
    auto first = invoke<I32>(at<void*>(obj,0x3e8),0xb0);
    auto second = invoke<I32>(invoke<void*>(obj,0x9d8),0xb0);
    alignas(16) U8 storage[sizeof(Unk_BlastAttack)];
    auto* data = (Unk_BlastAttack*)storage;
    sub_0032b70(data,info);
    data->m_vptr = (void*)(g_147a168+2);
    data->m_87c = info->m_87c;
    data->m_880 = info->m_880;
    new (&data->m_frame) BoundFrame(info->m_frame);
    memcpy(&data->m_8f0,&info->m_8f0,24);
    data->m_damage = amount;
    Unk_ArmorDamageList list;
    I32 value = sub_003b280((NetCharacter*)obj,(Unk_NetAttack*)data,&list);
    I32 result = sub_03809b0((U8*)t+0x5b4,at<U8>(t,0x63a),-1,first,second,value,
                             at<I32>(g_15c2aa0,0x10)/300.0f);
    sub_003c7e0((Unk_NetAttack*)data);
    return result;
}
}
struct Unk_NetFactor;
void sub_0380a60(Unk_NetFactor*);
void sub_03eb450(void*);
void sub_03f7b00(void*,void*);
bool sub_0389de0(Unk_NetPlayerTracker*,Unk_ProcessHandle);
void sub_0438130(Unk_NetPlayerTracker*,const void*,U32,I32);
namespace Unk_Event453 {
inline U32 now() { return at<U32>(g_156a480,0x250); }
inline bool active() { return at<U32>(g_15d5d40,0x57a8)==3; }
template<class F> inline void scanContributors(Unk_NetPlayerTracker* target,F update)
{
    U32 best = 0;
    for (U32 i=0;i<8;++i) {
        auto* t = sub_03ec900(g_15d5d40,i);
        if (!t || sub_03f82c0(g_15d5d40,t,target)) continue;
        U32 slot = at<U32>(target,0x1e4);
        if (at<U32>(t,0x21c+slot*4)>best) {
            best = at<U32>(t,0x21c+slot*4);
            update(t,slot);
        }
    }
}
}
namespace Unk_Event453 {
inline Unk_Vec4 forwardAxis(__m128 q)
{
    __m128 x = _mm_permute_ps(q,0), y = _mm_permute_ps(q,0x55);
    __m128 z = _mm_permute_ps(q,0xaa), w = _mm_permute_ps(q,0xff);
    __m128 a = _mm_add_ps(_mm_mul_ps(x,z),_mm_mul_ps(w,y));
    __m128 b = _mm_sub_ps(_mm_mul_ps(y,z),_mm_mul_ps(w,x));
    __m128 c = _mm_sub_ps(_mm_setzero_ps(),_mm_add_ps(_mm_mul_ps(x,x),_mm_mul_ps(y,y)));
    __m128 axis = _mm_unpackhi_ps(_mm_unpackhi_ps(a,c),b);
    return _mm_add_ps(_mm_add_ps(axis,axis),_mm_setr_ps(0,0,1,0));
}
}
U8 sub_03809a0(void*);
bool sub_0388940(Unk_NetPlayerTracker*);
Unk_NetPlayerTracker* sub_03f02f0(void*,Unk_NetPlayerTracker*);
NdGameObject* sub_07eaa10(StringId32);
RigidBody* sub_0a6c290(RigidBody*);
Locator sub_090b000(const RigidBody*);
U32 sub_0907650(const RigidBody*);
namespace Unk_Event453 {
inline U32 participantId(Process* obj,U32& flags,U32 mask)
{
    switch (at<U32>(obj,0x30)) {
    case 0xa5a63e9b: flags |= mask; return sub_03d7420(obj);
    case 0xf2c86c22: flags |= mask; return at<U32>(obj,0x1024);
    default: return objectId(obj);
    }
}
inline __m128 cross(__m128 a,__m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a,_mm_permute_ps(b,9)),
                                     _mm_mul_ps(b,_mm_permute_ps(a,9))),9);
}
inline Unk_Vec4 rotate(__m128 v,__m128 q,bool inverse)
{
    __m128 t = inverse ? cross(v,q) : cross(q,v);
    __m128 u = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(q,0xff),t),inverse ? cross(t,q) : cross(q,t));
    return _mm_add_ps(v,_mm_add_ps(u,u));
}
inline Process* object(U32 id)
{
    auto* handle = sub_03f5870(g_15d5d40,id);
    return handle ? resolve(handle) : sub_07eaa10(id);
}
}
void sub_0c84610(U32);
void sub_0c84a70(const char*,...);

void sub_0429370(void* event);
void NetEventEmitProjectileBullet(void* event,void*,void* data,const void* hint);
void sub_04297a0(void* event,Unk_BitStream* stream);
void sub_04298b0(void* event,Unk_BitStream* stream);
void sub_04299c0(void* event,Unk_NetEventConnection*);
void sub_042a0c0(void* context,void* data,const void* hint);
void sub_042a180(void* event);
void NetEventEmitArrow(void* event,void*,void* data,const void* hint);
void sub_042a450(void* event,Unk_BitStream* stream);
void sub_042a4d0(void* event,Unk_BitStream* stream);
void sub_042a560(void* event,Unk_NetEventConnection*);
void sub_042a9d0(void* context,void* data,const void* hint);
void sub_042aa90(void* event);
void sub_042aae0(void* event,Process* obj);
void sub_042ac00(void* event,Unk_BitStream* stream);
void sub_042ac80(void* event,Unk_BitStream* stream);
void sub_042ad00(void* event,Unk_NetEventConnection*);
void SendNetEventSpawnProjectileThrowable(Process* obj);
void SendNetEventSyncProjectileThrowable(Process* obj,U32 member);
void sub_042b420(U32 member);
bool sub_042b440(Process* obj,void* member);
void sub_042b460(void* event);
void sub_042b490(void* event,Process* obj);
void sub_042b4d0(void* event,Unk_BitStream* stream);
void sub_042b4e0(void* event,Unk_BitStream* stream);
void sub_042b4f0(void* event,Unk_NetEventConnection*);
void SendNetEventKillProjectileThrowable(Process* obj);
void sub_042b650(void* event);
void sub_042b680(void* event,Process* owner,Process* obj);
void sub_042b7c0(void* event,Unk_BitStream* stream);
void sub_042b860(void* event,Unk_BitStream* stream);
void sub_042b910(void* event,Unk_NetEventConnection*);
void SendNetEventEmitGrenade(Process* obj);
void sub_042bdb0(void* event);
void sub_042be50(void* event,Unk_BlastAttack* info,const void* source,U32 count,const void* records);
void sub_042c3d0(void* event,Unk_BitStream* stream);
void sub_042c560(void* event,Unk_BitStream* stream);
void sub_042c730(void* event,Unk_NetEventConnection*);
void SendNetEventSpawnExplosion(Unk_BlastAttack* info,const void* source,U32 count,const void* records);
void sub_042cfc0(void* event);
void sub_042d000(void* event,Process* obj,float value);
void sub_042d1b0(void* event,Unk_BitStream* stream);
void sub_042d1f0(void* event,Unk_BitStream* stream);
void sub_042d230(void* event,Unk_NetEventConnection*);
void sub_042d390(Process* obj,float value);
void sub_042d450(void* event);
void sub_042d4b0(void* event,Unk_BitStream* stream);
void sub_042d650(void* event,Unk_BitStream* stream);
void sub_042d820(void* event,I32 screen);
bool sub_042d9d0(void* event,U32 item,Process* obj,U8 flag);
bool sub_042dc60(void* event,void* data,Process* obj);
void sub_042e1f0(void* event,Unk_NetEventConnection*);
void sub_042e350(Unk_NetAttack* data,Character* obj);
void sub_042e480(Character* obj,U32 item,I32 flag);
void sub_042e5b0(void* event);
void sub_042e610(void* event,Unk_BulletAttack* data,Process* obj,Process* target);
void sub_042ea20(void* event,Unk_BitStream* stream);
void sub_042ec10(void* event,Unk_BitStream* stream);
void* sub_042ee30(void* data,U8 index);
void sub_042ee70(void* event,Unk_NetEventConnection*);
void sub_042f690(void* event);
void sub_042f700(Unk_NetAttack* attack,NetCharacter* character);
void sub_042f8a0(void* event);
void sub_042f8e0(void* event,Unk_BlastAttack* data,Process* obj,Process* target);
void sub_042faa0(void* event,Unk_BitStream* stream);
void sub_042fb70(void* event,Unk_BitStream* stream);
void sub_042fc60(void* event,Unk_NetEventConnection*);
void SendNetEventAttackExplosion(Unk_NetAttack* attack,Process* obj,Process* target);
void sub_0430420(void* event);
void sub_0430450(void* event,Unk_BitStream* stream);
void sub_04304b0(void* event,Unk_BitStream* stream);
void sub_0430520(void* event,Unk_NetEventConnection*);
bool sub_04306a0(Process* obj,void*);
void sub_04306f0(void* event);
bool WalkFillWeaponPickups(Process* obj,void* event);
void sub_04307c0(U32 member);
void sub_04308c0(void* event);
void sub_04308f0(void*,Unk_NetEventConnection*);
bool sub_0430910(Process* obj,void*);
void sub_0430930();
void sub_0430a10(void* event);
void sub_0430a60(void* event,Unk_BitStream* stream);
void sub_0430ac0(void* event,Unk_BitStream* stream);
void sub_0430b20(void* event,Unk_NetEventConnection*);
void sub_0430de0(void* event,const BoundFrame* source,U32 a,U32 b,Process* obj);
void sub_0430e50(const BoundFrame* source,U32 a,U32 b,Process* obj);
void sub_0430f90(void* event);
void sub_0430fd0(void* event,Process* obj,U8 a,U8 b);
void sub_0431010(void* event,Unk_BitStream* stream);
void sub_0431050(void* event,Unk_BitStream* stream);
void sub_0431090(void* event,Unk_NetEventConnection*);
void sub_0431180(Process* obj,U8 a,U8 b);
void sub_0431270(void* event);
void sub_04312a0(void* event,Process* obj,Process* source);
void sub_0431330(void* event,Unk_BitStream* stream);
void sub_0431370(void* event,Unk_BitStream* stream);
void sub_04313b0(void* event,Unk_NetEventConnection*);
void sub_04315b0(Process* obj,Process* source);
void sub_04316c0(Unk_NetPlayerTracker* t,U32 key,U32 level);
void sub_0431800(void* event,Unk_BitStream* stream);
void sub_0431840(void* event,Unk_BitStream* stream);
void sub_0431880(void* event,Unk_NetEventConnection*);
void sub_04318c0(void* event,Unk_NetPlayerTracker* t,U32 index,U32 level);
void sub_0431920(void* event);
void sub_0431950(void*);
void sub_0431960(void* event);
void sub_0431970(void*);
void sub_0431980(void* event);
void sub_0431990(void*);
void sub_04319a0(void* event);
void sub_04319b0(void*);
void sub_04319c0(void* event);
void sub_04319d0(void*);
void sub_04319e0(void* event);
void sub_04319f0(void*);
void sub_0431a00(void* event);
void sub_0431a10(void*);
void sub_0431a20(void* event);
void sub_0431a30(void*);
void sub_0431a40(void* event);
void sub_0431a50(void*);
void sub_0431a60(void* event);
void sub_0431a70(void*);
void sub_0431a80(void* event);
void sub_0431a90(void*);
void sub_0431aa0(void* event);
void sub_0431ab0(void*);
void sub_0431ac0(void* event);
void sub_0431ad0(void*,Unk_BitStream*);
void sub_0431ae0(void*,Unk_BitStream*);
void sub_0431af0(void*);
void sub_0431b00(void* event);
void sub_0431b10(void*);
void sub_0431b20(void* event);
void sub_0431b30(void*);
void sub_0431b40(void* event);
void sub_0431b50(void*);
void sub_0431b60(void* event);
