// t1ps4/src/game/net/net-event/net-event-weapon.cpp (TU 453, 0x429370..0x431b65, 138 functions).
// Reconstructed by net8. Path and names from assertions including
// NetEventEmitArrow and SendNetEventSpawnExplosion.
// After push() the event allocation is written in the caller (its context sits below the
// inlined push() context in the frame, e.g. 0x42d3ae/0x42d3c8), not through allocate().
#include "unk/net-event-weapon.h"

using namespace Unk_Event453;

// @func 0x00429370
void sub_0429370(void* event)
{
    header(event,vt_14b3c78+2,0x7,true);
    new ((U8*)event+0x20) BoundFrame();
    new ((U8*)event+0x80) BoundFrame();
}

// @func 0x004293c0
void NetEventEmitProjectileBullet(void* event,void*,void* data,const void* hint)
{
    sub_0429370(event);
    at<bool>(event,12) = false;
    at<U32>(event,0x104) = 0;
    at<bool>(event,0x110) = at<bool>(event,0x111) = false;
    at<U32>(event,0x100) = 0;
    at<bool>(event,0x112) = at<U8>(data,0x6a)&1;
    Process* source = resolve(data);
    RECON_ASSERT(source,"pSource",EVENT453_FILE,"NetEventEmitProjectileBullet",0x39);
    if (source) {
        bool member = at<U32>(source,0x30)==0xa5a63e9b;
        at<bool>(event,0x110) = member;
        at<U32>(event,0x100) = member ? sub_03d7420(source) : objectId(source);
    }
    at<U32>(event,0x104) = sub_03eb250(g_15d5d40,at<U32>(data,0x78));
    auto& direction = at<Unk_Vec4>(data,0x30);
    Unk_Vec4 up = _mm_setr_ps(0,1,0,0);
    auto rotation = sub_0c6e230(direction,up,true);
    at<Unk_Vec4>(event,0xe0) = at<Unk_Vec4>(data,0x20);
    at<Unk_Vec4>(event,0xf0) = rotation;
    animation(event,0x108,source,hint,"NetEventEmitProjectileBullet",0x54);
    if (source && invoke<void*>(source,0x438)) {
        auto& first = at<BoundFrame>(event,0x20);
        auto& second = at<BoundFrame>(event,0x80);
        at<bool>(event,0x111) = true;
        first = frame(source);
        first.sub_0a7c000(at<Unk_Vec4>(data,0x20));
        Unk_Vec4 copy = direction;
        first.sub_0a7c0a0(sub_0c6e230(copy,up,true));
        second = first;
        copy = direction;
        second.sub_0a7c000(_mm_add_ps(copy.m,second.GetLocatorWs().m_pos.m));
    }
}

// @func 0x004297a0
void sub_04297a0(void* event,Unk_BitStream* stream)
{
    stream->sub_0bff920(&at<bool>(event,0x110));
    // Q14: one call per branch (the original keeps a branch diamond, not a select)
    if (at<bool>(event,0x110))
        at<U32>(event,0x100) = stream->sub_0bfe560(13);
    else
        at<U32>(event,0x100) = stream->sub_0bfe560(32);
    stream->sub_0c008c0(&at<Unk_PosRot>(event,0xe0));
    at<U32>(event,0x104) = stream->sub_0bfe560(7);
    bool present;
    stream->sub_0bff920(&present);
    if (present) {
        stream->sub_0bff9c0(&at<U32>(event,0x108));
        at<U32>(event,0x10c) = stream->sub_0bfe560(12);
        stream->sub_0bff920(&at<bool>(event,0x112));
    } else {
        at<U32>(event,0x108) = 0;
        at<I32>(event,0x10c) = -1;
        at<bool>(event,0x112) = false;
    }
    stream->sub_0bff920(&at<bool>(event,0x111));
    if (at<bool>(event,0x111)) {
        sub_037cf60(stream,&at<BoundFrame>(event,0x20));
        sub_037cf60(stream,&at<BoundFrame>(event,0x80));
    }
}

// @func 0x004298b0
void sub_04298b0(void* event,Unk_BitStream* stream)
{
    stream->sub_0bfe6b0(at<bool>(event,0x110));
    // Q14: one call per branch (the original keeps a branch diamond, not a select)
    if (at<bool>(event,0x110))
        stream->sub_0bfe4b0(at<U32>(event,0x100),13,true);
    else
        stream->sub_0bfe4b0(at<U32>(event,0x100),32,true);
    stream->sub_0bffb90(&at<Unk_PosRot>(event,0xe0));
    stream->sub_0bfe4b0(at<U32>(event,0x104),7,true);
    bool present = at<U32>(event,0x10c)!=U32(-1);
    stream->sub_0bfe6b0(present);
    if (present) {
        stream->sub_0bfeb40(at<U32>(event,0x108));
        stream->sub_0bfe4b0(at<U32>(event,0x10c),12,true);
        stream->sub_0bfe6b0(at<bool>(event,0x112));
    }
    stream->sub_0bfe6b0(at<bool>(event,0x111));
    if (at<bool>(event,0x111)) {
        sub_037cdc0(stream,&at<BoundFrame>(event,0x20));
        sub_037cdc0(stream,&at<BoundFrame>(event,0x80));
    }
}

// @func 0x004299c0
void sub_04299c0(void* event,Unk_NetEventConnection*)
{
    if (at<float>(g_1524a70.field_18,0x60)==0) return;
    U32 id = at<U32>(event,0x100);
    Process* obj;
    if (at<U8>(event,0x110)) {
        obj = memberObject(id);
    } else if (auto* handle = sub_03f5870(g_15d5d40,id)) {
        obj = sub_07dbfd0(resolve(handle));
    } else {
        if (auto* owner = sub_07dbfd0(findProcess(at<U32>(event,0x100))))
            if (auto* data = sub_069d000(owner))
                sub_069bf40(data,&at<Locator>(event,0xe0),at<U32>(event,0x104));
        return;
    }
    if (!obj) return;

    __m128 q = at<Unk_Vec4>(event,0xf0).m;
    Unk_Vec4 dir = forwardAxis(q);
    Unk_Vec4 pos = at<Unk_Vec4>(event,0xe0);
    Unk_Vec4 muzzle = pos;
    U32 anim = animationId(obj,(U8*)event+0x108,0xeb);
    if (auto* p = invoke<void*>(obj,0x718))
        muzzle = invoke<Locator>(p,0x728).m_pos;
    U32 item = sub_03eb320(g_15d5d40,at<U32>(event,0x104));
    notify(obj,anim,at<U8>(event,0x112));
    auto* settings = sub_06bf0a0(item);
    auto* def = sub_06bf260(item);
    sub_06be9d0(item);
    if (at<U8>(event,0x111)) {
        pos = at<BoundFrame>(event,0x20).GetLocatorWs().m_pos;
        dir = _mm_sub_ps(at<BoundFrame>(event,0x80).GetLocatorWs().m_pos.m,pos.m);
    }
    if (!settings || !def) return;
    bool multiple = at<I32>(def,0x34)>=2;
    Unk_SpawnInfo_14ed1f0 info(multiple ? 0xce8c5548u : 0xe1a7c9abu);
    at<Process*>(&info,0x10) = obj;
    auto fill = [&](Unk_BulletSpawn& data) {
        data.m_muzzle = muzzle;
        data.m_pos = pos;
        data.m_dir = dir;
        data.m_damageA = 0;
        data.m_length = at<float>(def,0x60);
        data.m_flags = (data.m_flags&0xfcbc) | 0x340;
        data.m_6a = (data.m_6a&~1) | at<U8>(event,0x112);
        at<void*>(&info,0x28) = &data;
    };
    if (multiple) {
        Unk_PelletSpawn data(obj,&pos,&dir,at<U32>(settings,0x120),(Unk_FaGameplayDef*)def);
        fill(data);
        data.m_pellets = 10;
        if (Unk_TypeRecordIsA(obj->field_38,g_156feb0))
            if (auto* p = invoke<void*>(obj,0xd30)) {
                data.m_pellets = at<U32>(p,0x28);
                data.m_90 = at<float>(p,0x2c);
            }
        sub_0a80bb0(&info,nullptr);
    } else {
        Unk_BulletSpawn data(obj,&pos,&dir,at<U32>(settings,0x120));
        fill(data);
        sub_0a80bb0(&info,nullptr);
    }
}

// @func 0x0042a0c0
void sub_042a0c0(void* context,void* data,const void* hint)
{
    if (g_15dee08[0x32]) {
        push();
        Unk_AllocContext releaseContext;
        Unk_AllocContext allocationContext = {0x14};
        auto* event = ::operator new(0x120, &allocationContext, 16);
        NetEventEmitProjectileBullet(event,context,data,hint);
        sub_03f6e70(g_15d5d40,event);
        if (!--at<U8>(event,10)) {
            sub_0c7cfe0("",0,"");
            releaseContext.field_00 = 0x14;
            sub_0c7e290(&releaseContext);
            invoke<void>(event,8);
        }
        PopAllocator();
    }
}

// @func 0x0042a180
void sub_042a180(void* event)
{
    header(event,vt_14b3cd0+2,0x72,true);
}

// @func 0x0042a1b0
void NetEventEmitArrow(void* event,void*,void* data,const void* hint)
{
    header(event,vt_14b3cd0+2,0x72,false);
    at<U32>(event,0x1c) = 0;
    Process* source = resolve(data,0x80);
    RECON_ASSERT(source,"pSource",EVENT453_FILE,"NetEventEmitArrow",0x161);
    if (source && at<U32>(source,0x30)==0xa5a63e9b)
        at<U32>(event,0x1c) = sub_03d7420(source);
    animation(event,0x14,source,hint,"NetEventEmitArrow",0x178);
    at<U32>(event,0x34) = sub_03eb250(g_15d5d40,at<U32>(data,0x174));
    at<Unk_Vec4>(event,0x20) = at<BoundFrame>(data,0x10).GetLocatorWs().m_pos;
    at<U32>(event,0x30) = at<U32>(data,0x170);
    __m128 v = at<Unk_Vec4>(data,0x70).m;
    __m128 sq = _mm_mul_ps(v,v);
    __m128 sum = _mm_add_ps(_mm_permute_ps(sq,0x39),sq);
    sum = _mm_add_ps(_mm_permute_ps(sq,0x4e),sum);
    __m128 length2 = _mm_permute_ps(sum,0);
    __m128 inv = _mm_rsqrt_ps(length2);
    __m128 error = _mm_sub_ps(_mm_set1_ps(1),_mm_mul_ps(_mm_mul_ps(inv,inv),length2));
    inv = _mm_add_ps(inv,_mm_mul_ps(_mm_mul_ps(inv,_mm_set1_ps(0.5f)),error));
    at<float>(event,0x50) = _mm_cvtss_f32(_mm_and_ps(_mm_mul_ps(length2,inv),
        _mm_cmple_ps(_mm_set1_ps(__FLT_MIN__),length2)));
    at<Unk_Vec4>(event,0x40) = _mm_mul_ps(v,inv);
}

// @func 0x0042a450
void sub_042a450(void* event,Unk_BitStream* stream)
{
    at<U32>(event,0x1c) = stream->sub_0bfe560(13);
    stream->sub_0c00b40(&at<Unk_Vec4>(event,0x20));
    stream->sub_0bff9c0(&at<U32>(event,0x18));
    stream->sub_0bff9c0(&at<U32>(event,0x14));
    at<U32>(event,0x34) = stream->sub_0bfe560(7);
    stream->sub_0c00cb0(&at<Unk_Vec4>(event,0x40));
    stream->sub_0bffa00(&at<float>(event,0x50));
    stream->sub_0c00d50(&at<U32>(event,0x30));
}

// @func 0x0042a4d0
void sub_042a4d0(void* event,Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(at<U32>(event,0x1c),13,true);
    stream->sub_0c00250(at<Unk_Vec4>(event,0x20));
    stream->sub_0bfeb40(at<U32>(event,0x18));
    stream->sub_0bfeb40(at<U32>(event,0x14));
    stream->sub_0bfe4b0(at<U32>(event,0x34),7,true);
    stream->sub_0c00c40(at<Unk_Vec4>(event,0x40));
    stream->sub_0bff020(at<float>(event,0x50));
    stream->sub_0c00d40(at<U32>(event,0x30));
}

// @func 0x0042a560
void sub_042a560(void* event,Unk_NetEventConnection*)
{
    if (at<float>(g_1524a70.field_18,0x60)==0) return;
    auto* source = memberObject(at<U32>(event,0x1c));
    U32 anim = animationId(source,(U8*)event+0x14,0x1e9);
    if (!source) return;
    notify(source,anim,1);
    Unk_Vec4 pos = at<Unk_Vec4>(event,0x20);
    __m128 velocity = _mm_mul_ps(_mm_set1_ps(at<float>(event,0x50)),at<Unk_Vec4>(event,0x40).m);
    Unk_Vec4 dir = normalize(_mm_sub_ps(_mm_add_ps(pos.m,velocity),pos.m));
    Unk_Vec4 up = _mm_setr_ps(0,1,0,0);
    Locator loc(pos.m,sub_0c6e230(dir,up,true).m);
    Unk_ProjectileSpawn data;
    data.m_frame = BoundFrame(at<Unk_Vec4>(event,0x20),((NdLocatableObject*)source)->sub_07cdf80());
    data.m_velocity = _mm_mul_ps(_mm_set1_ps(at<float>(event,0x50)),at<Unk_Vec4>(event,0x40).m);
    data.m_hOwner = {source->m_pHandle,source->field_8c};
    data.m_settingsId = at<U32>(event,0x30);
    data.m_174 = sub_03eb320(g_15d5d40,at<U32>(event,0x34));
    data.m_95 = 1;
    Unk_SpawnInfo_14ed1f0 info(0x61d37701u);
    at<void*>(&info,0x20) = &loc;
    at<void*>(&info,0x28) = &data;
    at<void*>(&info,0x10) = at<void*>(&g_1769bb0,0x108);
    sub_0a80bb0(&info,nullptr);
}

// @func 0x0042a9d0
void sub_042a9d0(void* context,void* data,const void* hint)
{
    if (g_15dee08[0x32]) {
        push();
        Unk_AllocContext releaseContext;
        Unk_AllocContext allocationContext = {0x14};
        auto* event = ::operator new(0x60, &allocationContext, 16);
        NetEventEmitArrow(event,context,data,hint);
        sub_03f6e70(g_15d5d40,event);
        if (!--at<U8>(event,10)) {
            sub_0c7cfe0("",0,"");
            releaseContext.field_00 = 0x14;
            sub_0c7e290(&releaseContext);
            invoke<void>(event,8);
        }
        PopAllocator();
    }
}

// @func 0x0042aa90
void sub_042aa90(void* event)
{
    header(event,vt_14b3d28+2,0x8,true);
    at<bool>(event,0x14) = false;
    clear(event,0x30,16);   // Q14: cleared before +0x18, as in the original
    clear(event,0x18,16);
    identity(event,0x40);
    at<bool>(event,0x50) = false;
}

// @func 0x0042aae0
void sub_042aae0(void* event,Process* obj)
{
    sub_042aa90(event);
    if (auto* owner=sub_06778e0(obj)) {
        if (auto* player=sub_049c950(owner)) {
            if (auto* tracker=sub_03f42e0(g_15d5d40,player)) {
                at<bool>(event,0x14) = true;
                at<U32>(event,0x18) = trackerId(tracker);
            }
        } else if (auto* npc=sub_0095ba0(owner)) {
            at<bool>(event,0x14) = false;
            at<U32>(event,0x18) = objectId(npc);
        }
    }
    at<U32>(event,0x1c) = objectId(obj);
    at<U32>(event,0x20) = at<U32>(obj,0x544);
    at<U32>(event,0x24) = sub_03eb250(g_15d5d40,at<U32>(obj,0x650));
    at<Locator>(event,0x30) = frame(obj).GetLocatorWs();
    at<U8>(event,0x50) = at<U8>(obj,0x4c5);
}

// @func 0x0042ac00
void sub_042ac00(void* event,Unk_BitStream* stream)
{
    stream->sub_0bff920(&at<bool>(event,0x14));
    at<U32>(event,0x18) = stream->sub_0bfe560(at<bool>(event,0x14) ? 13 : 32);
    stream->sub_0c00d50(&at<U32>(event,0x1c));
    stream->sub_0c00d50(&at<U32>(event,0x20));
    stream->sub_0bff9c0(&at<U32>(event,0x24));
    stream->sub_0c008c0(&at<Unk_PosRot>(event,0x30));
    stream->sub_0bff920(&at<bool>(event,0x50));
}

// @func 0x0042ac80
void sub_042ac80(void* event,Unk_BitStream* stream)
{
    stream->sub_0bfe6b0(at<bool>(event,0x14));
    stream->sub_0bfe4b0(at<U32>(event,0x18),at<bool>(event,0x14) ? 13 : 32,true);
    stream->sub_0c00d40(at<U32>(event,0x1c));
    stream->sub_0c00d40(at<U32>(event,0x20));
    stream->sub_0bfeb40(at<U32>(event,0x24));
    stream->sub_0bffb90(&at<Unk_PosRot>(event,0x30));
    stream->sub_0bfe6b0(at<bool>(event,0x50));
}

// @func 0x0042ad00
void sub_042ad00(void* event,Unk_NetEventConnection*)
{
    if (g_151f734[0x21]) log();
    if (findProcess(at<U32>(event,0x1c))) {
        log();
        return;
    }
    struct : Unk_ProjectileSpawn {
        U8 extension[16];
    } data;
    // The first three fields occupy the tail padding of Unk_ProjectileSpawn.
    at<float>(&data,0x194) = 1;
    at<U32>(&data,0x198) = ~0u;
    at<U32>(&data,0x19c) = at<U8>(&data,0x1a0) = 0;
    auto& loc = at<Locator>(event,0x30);
    data.m_frame = BoundFrame(loc,Unk_Binding());
    data.m_settingsId = at<U32>(event,0x20);
    data.m_174 = sub_03eb320(g_15d5d40,at<U32>(event,0x24));
    data.m_95 = 1;
    data.m_96 = at<U8>(event,0x50);
    at<U32>(&data,0x198) = at<U8>(event,0x14) ? at<U32>(event,0x18) : 0;
    auto* settings = LookupPointer(at<U32>(event,0x20));
    U32 type = 0x7d517dd5;
    if (settings && at<U32>(settings,0)==13) {
        type = 0xc7730e56;
        at<float>(&data,0x194) = at<float>(settings,0xa4);
    }
    data.m_hOwner = ownerHandle(event,true);
    spawn(type,&loc,&data,at<U32>(event,0x1c));
}

// @func 0x0042b110
void SendNetEventSpawnProjectileThrowable(Process* obj)
{
    RECON_ASSERT(obj,"pProjectile",EVENT453_FILE,"SendNetEventSpawnProjectileThrowable",0x2c7);
    if (!obj)
        return;
    U32 id = sub_03f7a90(g_15d5d40);
    RECON_ASSERT(id,"projectileId != INVALID_STRING_ID",EVENT453_FILE,"SendNetEventSpawnProjectileThrowable",0x2cc);
    if (!id) {
        sub_0a7f5b0(obj);
        return;
    }
    if (g_151f734[0x21])
        log();
    sub_0a802f0(obj,id);
    push();
    Unk_AllocContext ctx = {0x14};
    void* event = ::operator new(0x60,&ctx,16);
    sub_042aae0(event,obj);
    broadcast(event);
    PopAllocator();
}

// @func 0x0042b280
void SendNetEventSyncProjectileThrowable(Process* obj,U32 member)
{
    RECON_ASSERT(obj,"pProjectile",EVENT453_FILE,"SendNetEventSyncProjectileThrowable",0x2e4);
    if (!obj)
        return;
    push();
    auto* event = allocate(0x60,16);
    sub_042aae0(event,obj);
    sub_03f72e0(g_15d5d40,event,member);
    release(event);
    if (sub_0bebb00(at<Unk_TypeRecord*>(obj,0x38),0xc7730e56)) {
        event = allocate(0x20,8);
        sub_0430f90(event);
        at<U32>(event,0x14) = objectId(obj);
        at<U16>(event,0x18) = at<U16>(obj,0xdd5);
        sub_03f72e0(g_15d5d40,event,member);
        release(event);
    }
    PopAllocator();
}

// @func 0x0042b420
void sub_042b420(U32 member)
{
    walk(0xf8,sub_042b440,(void*)U64(member));
}

// @func 0x0042b440
bool sub_042b440(Process* obj,void* member)
{
    if (at<U32>(obj,0x30)==0xc7730e56)
        SendNetEventSyncProjectileThrowable(obj,U32(U64(member)));
    return true;
}

// @func 0x0042b460
void sub_042b460(void* event)
{
    header(event,vt_14b3d80+2,0x9,true);
    at<U32>(event,0x14) = 0;
}

// @func 0x0042b490
void sub_042b490(void* event,Process* obj)
{
    sub_042b460(event);
    at<U32>(event,0x14) = at<U32>(obj,0xa8);
}

// @func 0x0042b4d0
void sub_042b4d0(void* event,Unk_BitStream* stream)
{
    stream->sub_0c00d50(&at<U32>(event,0x14));
}

// @func 0x0042b4e0
void sub_042b4e0(void* event,Unk_BitStream* stream)
{
    stream->sub_0c00d40(at<U32>(event,0x14));
}

// @func 0x0042b4f0
void sub_042b4f0(void* event,Unk_NetEventConnection*)
{
    Process* obj = findProcess(at<U32>(event,0x14));
    if (obj && Unk_TypeRecordIsA(at<void*>(obj,0x38),&g_1610218))
        sub_06bc370(obj);
    else
        log();
}

// @func 0x0042b560
void SendNetEventKillProjectileThrowable(Process* obj)
{
    RECON_ASSERT(obj,"pProjectile",EVENT453_FILE,"SendNetEventKillProjectileThrowable",0x330);
    auto* event = allocate(0x18,8);
    sub_042b490(event,obj);
    broadcast(event);
}

// @func 0x0042b650
void sub_042b650(void* event)
{
    header(event,vt_14b3dd8+2,0xa,true);
}

// @func 0x0042b680
void sub_042b680(void* event,Process* owner,Process* obj)
{
    header(event,vt_14b3dd8+2,10,false);
    at<U32>(event,0x1c) = objectId(obj);
    at<bool>(event,0x15) = (at<U8>(obj,0xfac)&0x10)!=0;
    at<float>(event,0x24) = float(at<I32>(obj,0xd84))/300.0f;
    at<float>(event,0x20) = at<float>(obj,0xd80);
    at<Unk_Vec4>(event,0x30) = position(obj);
    at<U32>(event,0x40) = at<U32>(obj,0x544);
    at<U32>(event,0x44) = sub_03eb250(g_15d5d40,at<U32>(obj,0x650));
    at<U8>(event,0x16) = at<U8>(obj,0x4c5);
    U32 type = owner ? at<U32>(owner,0x30) : 0;
    at<bool>(event,0x14) = type==0xf2c86c22 || type==0xa5a63e9b;
    at<U32>(event,0x18) = !owner ? 0 : type==0xf2c86c22 ? at<U32>(owner,0x1024) :
                           type==0xa5a63e9b ? sub_03d7420(owner) : objectId(owner);
    if (g_151f734[0x21])
        log();
}

// @func 0x0042b7c0
void sub_042b7c0(void* event,Unk_BitStream* stream)
{
    stream->sub_0bff920(&at<bool>(event,0x14));
    at<U32>(event,0x18) = stream->sub_0bfe560(at<bool>(event,0x14) ? 13 : 32);
    stream->sub_0bff920(&at<bool>(event,0x15));
    stream->sub_0bff920(&at<bool>(event,0x16));
    stream->sub_0bff9c0(&at<U32>(event,0x1c));
    stream->sub_0bffa00(&at<float>(event,0x24));
    stream->sub_0bffa00(&at<float>(event,0x20));
    stream->sub_0c00b40(&at<Unk_Vec4>(event,0x30));
    stream->sub_0c00d50(&at<U32>(event,0x40));
    at<U32>(event,0x44) = stream->sub_0bfe560(7);
}

// @func 0x0042b860
void sub_042b860(void* event,Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(at<bool>(event,0x14),1,true);
    stream->sub_0bfe4b0(at<U32>(event,0x18),at<bool>(event,0x14) ? 13 : 32,true);
    stream->sub_0bfe6b0(at<bool>(event,0x15));
    stream->sub_0bfe6b0(at<bool>(event,0x16));
    stream->sub_0bfeb40(at<U32>(event,0x1c));
    stream->sub_0bff020(at<float>(event,0x24));
    stream->sub_0bff020(at<float>(event,0x20));
    stream->sub_0c00250(at<Unk_Vec4>(event,0x30));
    stream->sub_0c00d40(at<U32>(event,0x40));
    stream->sub_0bfe4b0(at<U32>(event,0x44),7,true);
}

// @func 0x0042b910
void sub_042b910(void* event,Unk_NetEventConnection*)
{
    if (g_151f734[0x21]) log();
    if (sub_03fdc60(g_15d5d40,at<U32>(event,0x1c))) {
        log();
        return;
    }
    Locator loc(at<Unk_Vec4>(event,0x30).m,_mm_setr_ps(0,0,0,1));
    Unk_ProjectileSpawn data;
    data.m_frame = BoundFrame(loc,Unk_Binding());
    data.m_100 = at<U32>(event,0x20);
    data.m_104 = at<U32>(event,0x24);
    data.m_settingsId = at<U32>(event,0x40);
    data.m_92 = at<U8>(event,0x15);
    data.m_174 = sub_03eb320(g_15d5d40,at<U32>(event,0x44));
    data.m_96 = at<U8>(event,0x16);
    data.m_hOwner = ownerHandle(event,false);
    spawn(0x1caece01,&loc,&data,at<U32>(event,0x1c));
}

// @func 0x0042bc40
void SendNetEventEmitGrenade(Process* obj)
{
    RECON_ASSERT(obj,"pGrenade",EVENT453_FILE,"SendNetEventEmitGrenade",0x3e0);
    if (!obj || !g_15dee08[0x32])
        return;
    auto* owner = sub_06778e0(obj);
    U32 id = sub_03f7a90(g_15d5d40);
    RECON_ASSERT(id,"grenadeId != INVALID_STRING_ID",EVENT453_FILE,"SendNetEventEmitGrenade",0x3e6);
    if (!id) {
        sub_0a7f5b0(obj);
        return;
    }
    sub_0a802f0(obj,id);
    push();
    Unk_AllocContext ctx = {0x14};
    void* event = ::operator new(0x50,&ctx,16);
    sub_042b680(event,owner,obj);
    broadcast(event);
    PopAllocator();
}

// @func 0x0042bdb0
void sub_042bdb0(void* event)
{
    header(event,vt_14b3e30+2,0xb,true);
    at<bool>(event,0x14) = false;
    at<U32>(event,0x18) = 0;
    at<U32>(event,0x1c) = 0;
    at<U32>(event,0x20) = 0;
    clear(event,0x30,16);
    identity(event,0x40);
    clear(event,0x54,104);
    clear(event,0xcc,100);
}

// @func 0x0042be50
void sub_042be50(void* event,Unk_BlastAttack* info,const void* source,U32 count,const void* records)
{
    sub_042bdb0(event);
    at<U32>(event,0x1c) = info->m_87c;
    at<U32>(event,0x20) = sub_03eb250(g_15d5d40,info->m_weaponId);
    at<Locator>(event,0x30) = info->m_frame.GetLocatorWs();
    at<U32>(event,0x54) = at<U32>(info,0x854);
    at<U8>(event,0x50) = (at<U8>(source,0x128)>>3)&1;
    at<U8>(event,0x51) = (at<U8>(source,0x128)>>4)&1;
    if (auto* obj = resolve(info,8)) {
        U32 id = at<U32>(info,0x850);
        if (id) {
            at<U8>(event,0x14) = 1;
        } else if (auto* t = sub_03f4800(g_15d5d40,obj)) {
            at<U8>(event,0x14) = 1;
            id = trackerId(t);
        } else {
            id = objectId(obj);
        }
        at<U32>(event,0x18) = id;
    }
    for (U32 i=0;i<count;++i) {
        auto* record = (const U8*)records+i*0x50;
        if (!record) continue;
        U32 amount = at<U32>(record,0x34);
        U32 kind = at<U32>(record,0x20);
        if (!amount && kind!=5) continue;
        U32 member = at<U32>(record,0x2c);
        if (member) {
            auto& n = at<U32>(event,0x58);
            if (n>6) continue;
            at<U32>(event,0x5c+4*n) = member;
            at<U32>(event,0x7c+4*n) = amount;
            at<U32>(event,0x9c+4*n) = kind;
            if (auto* t = sub_03f1850(g_15d5d40,member))
                if (auto* obj = sub_046ef40(resolve(t,8))) {
                    I32 result = outcome(t,obj,info,amount);
                    if (result==1) at<U8>(event,0xbc+n) = 1;
                    if (result==2) at<U8>(event,0xc4+n) = 1;
                }
            ++n;
        } else if (auto id = at<U32>(record,0x30)) {
            auto& n = at<U32>(event,0xcc);
            if (n>6) continue;
            at<U32>(event,0xd0+4*n) = id;
            at<U32>(event,0xf0+4*n) = amount;
            at<U32>(event,0x110+4*n) = kind;
            ++n;
        }
    }
    at<U8>(event,0x130) = at<U8>(info,0x878)&1;
    if (g_151f734[0x21]) log();
}

// @func 0x0042c3d0
void sub_042c3d0(void* event,Unk_BitStream* stream)
{
    stream->sub_0bff920(&at<bool>(event,0x14));
    stream->sub_0bff920(&at<bool>(event,0x50));
    stream->sub_0bff920(&at<bool>(event,0x51));
    at<U32>(event,0x18) = stream->sub_0bfe560(at<bool>(event,0x14) ? 13 : 32);
    stream->sub_0c00d50(&at<U32>(event,0x1c));
    at<U32>(event,0x20) = stream->sub_0bfe560(7);
    stream->sub_0c008c0(&at<Unk_PosRot>(event,0x30));
    stream->sub_0bffb70(&at<U32>(event,0x54));
    at<U32>(event,0x58) = stream->sub_0bfe560(4);
    for (U32 i=0; i<at<U32>(event,0x58); ++i) {
        at<U32>(event,0x5c+i*4) = stream->sub_0bfe560(13);
        stream->sub_0bff9c0(&at<U32>(event,0x7c+i*4));
        at<U32>(event,0x9c+i*4) = stream->sub_0bfe560(3);
        stream->sub_0bff920(&at<bool>(event,0xbc+i));
        stream->sub_0bff920(&at<bool>(event,0xc4+i));
    }
    at<U32>(event,0xcc) = stream->sub_0bfe560(4);
    for (U32 i=0; i<at<U32>(event,0xcc); ++i) {
        at<U32>(event,0xd0+i*4) = stream->sub_0bfe560(32);
        stream->sub_0bff9c0(&at<U32>(event,0xf0+i*4));
        at<U32>(event,0x110+i*4) = stream->sub_0bfe560(3);
    }
    stream->sub_0bff920(&at<bool>(event,0x130));
}

// @func 0x0042c560
void sub_042c560(void* event,Unk_BitStream* stream)
{
    stream->sub_0bfe6b0(at<bool>(event,0x14));
    stream->sub_0bfe6b0(at<bool>(event,0x50));
    stream->sub_0bfe6b0(at<bool>(event,0x51));
    stream->sub_0bfe4b0(at<U32>(event,0x18),at<bool>(event,0x14) ? 13 : 32,true);
    stream->sub_0c00d40(at<U32>(event,0x1c));
    stream->sub_0bfe4b0(at<U32>(event,0x20),7,true);
    stream->sub_0bffb90(&at<Unk_PosRot>(event,0x30));
    stream->sub_0bff910(&at<I32>(event,0x54));
    stream->sub_0bfe4b0(at<U32>(event,0x58),4,true);
    for (U32 i=0; i<at<U32>(event,0x58); ++i) {
        stream->sub_0bfe4b0(at<U32>(event,0x5c+i*4),13,true);
        stream->sub_0bfeb40(at<U32>(event,0x7c+i*4));
        stream->sub_0bfe4b0(at<U32>(event,0x9c+i*4),3,true);
        stream->sub_0bfe6b0(at<bool>(event,0xbc+i));
        stream->sub_0bfe6b0(at<bool>(event,0xc4+i));
    }
    stream->sub_0bfe4b0(at<U32>(event,0xcc),4,true);
    for (U32 i=0; i<at<U32>(event,0xcc); ++i) {
        stream->sub_0bfe4b0(at<U32>(event,0xd0+i*4),32,true);
        stream->sub_0bfeb40(at<U32>(event,0xf0+i*4));
        stream->sub_0bfe4b0(at<U32>(event,0x110+i*4),3,true);
    }
    stream->sub_0bfe6b0(at<bool>(event,0x130));
}

// @func 0x0042c730
void sub_042c730(void* event,Unk_NetEventConnection*)
{
    if (g_151f734[0x21]) log();
    auto* settings = LookupPointer(at<U32>(event,0x1c));
    U32 item = sub_03eb320(g_15d5d40,at<U32>(event,0x20));
    alignas(16) U8 storage[sizeof(Unk_BlastAttack)];
    auto* data = (Unk_BlastAttack*)storage;
    sub_003c350((Unk_NetAttack*)data,2);
    data->m_vptr = (void*)(g_147a168+2);
    data->m_880 = _mm_setzero_ps();
    sub_0a7b8e0(&data->m_frame);
    data->m_8f0 = 1;
    data->m_8f4 = 0;
    data->m_radius = 1;
    data->m_8fc = -1;
    data->m_87c = at<U32>(event,0x1c);
    auto& loc = at<Locator>(event,0x30);
    data->m_frame = BoundFrame(loc,Unk_Binding());
    at<U32>(data,0x86c) = at<U32>(settings,0x124);
    data->m_900 = at<U64>(settings,0x128);
    data->m_weaponId = item;
    at<U32>(data,0x854) = at<U32>(event,0x54);
    auto& flags = at<U8>(data,0x878);
    flags = (flags&~1) | at<U8>(event,0x130);
    U32 id = at<U32>(event,0x18);
    Unk_NetPlayerTracker* owner = nullptr;
    Process* obj = nullptr;
    if (at<U8>(event,0x14)) {
        at<U32>(data,0x850) = id;
        owner = sub_03f1850(g_15d5d40,id);
        if (owner) obj = resolve(owner,8);
    } else if (auto* h = sub_03f5870(g_15d5d40,id)) {
        obj = resolve(h);
    }
    if (!obj) log();
    data->m_hAttacker = obj ? Unk_ProcessHandle{obj->m_pHandle,obj->field_8c} : Unk_ProcessHandle{};
    BoundFrame frameWs(loc,Unk_Binding());
    sub_0050cb0(settings,item,&frameWs,&frameWs,nullptr,obj,nullptr,at<U8>(event,0x50)!=0,
                at<U8>(event,0x51)!=0,at<U8>(event,0x14) ? at<U32>(event,0x18) : 0);
    if (settings && (at<U32>(event,0x58) || at<U32>(event,0xcc))) {
        Unk_ProcessHandle h = obj ? Unk_ProcessHandle{obj->m_pHandle,obj->field_8c} : Unk_ProcessHandle{};
        float scale = g_151dbf8.sub_038d490(0xc761b894,h,1.0f,nullptr);
        data->m_radius = sub_0050410(at<const float*>(settings,0x30),scale);
        for (U32 i=0;i<at<U32>(event,0x58);++i) {
            auto* t = sub_03f1850(g_15d5d40,at<U32>(event,0x5c+i*4));
            if (!t || !invoke<bool>(t,0x18)) continue;
            data->m_damage = at<U32>(event,0x7c+i*4);
            data->m_8f4 = at<U32>(event,0x9c+i*4);
            flags = (flags&0xe7) | (at<U8>(event,0xbc+i)<<3) | (at<U8>(event,0xc4+i)<<4);
            apply(data,resolve(t,8));
            if (owner) {
                U32 screen = at<U32>(t,0x1e4);
                at<U32>(owner,0x21c+4*screen) += data->m_damage ? data->m_damage : 1;
                at<U32>(owner,0x224+4*screen) = item;
                at<U32>(owner,0x22c+4*screen) = at<U32>(event,0x54);
            }
        }
        data->m_radius = sub_0050410(at<const float*>(settings,0x20),scale);
        for (U32 i=0;i<at<U32>(event,0xcc);++i)
            if (auto* h = sub_03f5870(g_15d5d40,at<U32>(event,0xd0+i*4))) {
                data->m_damage = at<U32>(event,0xf0+i*4);
                data->m_8f4 = at<U32>(event,0x110+i*4);
                apply(data,resolve(h));
            }
    }
    sub_003c7e0((Unk_NetAttack*)data);
}

// @func 0x0042cec0
void SendNetEventSpawnExplosion(Unk_BlastAttack* info,const void* source,U32 count,const void* records)
{
    RECON_ASSERT(info,"pInfo",EVENT453_FILE,"SendNetEventSpawnExplosion",0x541);
    if (info) {
        push();
        Unk_AllocContext ctx = {0x14};
        void* event = ::operator new(0x140,&ctx,16);
        sub_042be50(event,info,source,count,records);
        broadcast(event);
        PopAllocator();
    }
}

// @func 0x0042cfc0
void sub_042cfc0(void* event)
{
    header(event,vt_14b3e88+2,0xc,true);
    at<U64>(event,0x14) = 0;
    at<U32>(event,0x1c) = 0;
}

// @func 0x0042d000
void sub_042d000(void* event,Process* obj,float value)
{
    sub_042cfc0(event);
    at<float>(event,0x18) = value;
    at<U32>(event,0x14) = objectId(obj);
    auto pos = position(obj);
    float best = 0;
    for (U32 i=0;i<8;++i) {
        auto* t = sub_03ec900(g_15d5d40,i);
        if (sub_0384e30(t)) continue;
        if (auto* other = resolve(t,8)) {
            float dist = distanceSquared(pos,position(other));
            if (!best || dist<best) {
                best = dist;
                at<U32>(event,0x1c) = trackerId(t);
            }
        }
    }
}

// @func 0x0042d1b0
void sub_042d1b0(void* event,Unk_BitStream* stream)
{
    stream->sub_0bff9c0(&at<U32>(event,0x14));
    stream->sub_0bffa00(&at<float>(event,0x18));
    at<U32>(event,0x1c) = stream->sub_0bfe560(13);
}

// @func 0x0042d1f0
void sub_042d1f0(void* event,Unk_BitStream* stream)
{
    stream->sub_0bfeb40(at<U32>(event,0x14));
    stream->sub_0bff020(at<float>(event,0x18));
    stream->sub_0bfe4b0(at<U32>(event,0x1c),13,true);
}

// @func 0x0042d230
void sub_042d230(void* event,Unk_NetEventConnection*)
{
    if (g_151f734[0x21]) {
        sub_03f1850(g_15d5d40,at<U32>(event,0x1c));
        log();
    }
    auto* obj = findProcess(at<U32>(event,0x14));
    if (obj && sub_0bebb00(at<Unk_TypeRecord*>(obj,0x38),0x5db3d1a5)) {
        float time = float(at<I32>(g_156a480,0x250))/300.0f;
        Unk_BoxedValue args[4] = {};
        at<float>(args,0) = time+invoke<float>(obj,0x6d0);
        args[0].m_type = 6;
        args[1] = {at<U32>(event,0x1c),0,3};
        dispatch(obj,0x3ff6ae92,args);
    } else {
        log();
    }
}

// @func 0x0042d390
void sub_042d390(Process* obj,float value)
{
    if (obj) {
        push();
        Unk_AllocContext ctx = {0x14};
        void* event = ::operator new(0x20,&ctx,8);
        sub_042d000(event,obj,value);
        broadcast(event,true);
        PopAllocator();
    }
}

// @func 0x0042d450
void sub_042d450(void* event)
{
    header(event,vt_14b3ee0+2,0x11,false);
    clear(event,0x14,8);
    clear(event,0x28,11);
    at<U32>(event,0x34) = 0;
    clear(event,0x60,8);
    at<U32>(event,0x6c) = 0;
}

// @func 0x0042d4b0
void sub_042d4b0(void* event,Unk_BitStream* stream)
{
    at<U32>(event,0x14) = stream->sub_0bfe560(7);
    stream->sub_0bffb70(&at<U32>(event,0x18));
    at<U32>(event,0x1c) = stream->sub_0bfe560(at<U32>(event,0x14)&1 ? 13 : 32);
    at<U32>(event,0x20) = stream->sub_0bfe560(at<U32>(event,0x14)&2 ? 13 : 32);
    at<U32>(event,0x24) = stream->sub_0bfe560(7);
    stream->sub_0c00b40(&at<Unk_Vec4>(event,0x40));
    stream->sub_0c00b40(&at<Unk_Vec4>(event,0x50));
    at<U32>(event,0x60) = stream->sub_0bfe560(13);
    if (!(at<U32>(event,0x14)&2)) {
        stream->sub_0c00d50(&at<U32>(event,0x64));
    }
    for (U32 i=0; i<11; ++i) {
        at<int8_t>(event,0x28+i) = stream->sub_0bfe560(5);
    }
    stream->sub_0bff980(&at<U16>(event,0x38));
    at<U32>(event,0x68) = stream->sub_0bfe560(4);
    stream->sub_0c00d50(&at<U32>(event,0x6c));
}

// @func 0x0042d650
void sub_042d650(void* event,Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(at<U32>(event,0x14),7,true);
    stream->sub_0bff910(&at<I32>(event,0x18));
    stream->sub_0bfe4b0(at<U32>(event,0x1c),at<U32>(event,0x14)&1 ? 13 : 32,true);
    stream->sub_0bfe4b0(at<U32>(event,0x20),at<U32>(event,0x14)&2 ? 13 : 32,true);
    stream->sub_0bfe4b0(at<U32>(event,0x24),7,true);
    stream->sub_0c00250(at<Unk_Vec4>(event,0x40));
    stream->sub_0c00250(at<Unk_Vec4>(event,0x50));
    stream->sub_0bfe4b0(at<U32>(event,0x60),13,true);
    if (!(at<U32>(event,0x14)&2)) {
        stream->sub_0c00d40(at<U32>(event,0x64));
    }
    for (U32 i=0; i<11; ++i) {
        stream->sub_0bfe4b0(at<int8_t>(event,0x28+i),5,false);
    }
    stream->sub_0bfe8b0(at<U16>(event,0x38));
    stream->sub_0bfe4b0(at<U32>(event,0x68),4,true);
    stream->sub_0c00d40(at<U32>(event,0x6c));
}

// @func 0x0042d820
void sub_042d820(void* event,I32 screen)
{
    if (!(at<U32>(event,0x14)&2)) {
        auto* owner = sub_03f5870(g_15d5d40,at<U32>(event,0x20));
        if (!owner) return;
        for (U32 i=0;i<8;++i) {
            auto* t = sub_03ec900(g_15d5d40,i);
            if (t && trackerId(t)!=at<U32>(event,0x1c) && sub_03eb600((void*)owner,trackerId(t)))
                at<U32>(event,0x60) = trackerId(t);
        }
    } else {
        auto* local = sub_03ecb60(g_15d5d40,screen);
        for (U32 i=0;i<8;++i) {
            auto* t = sub_03ec900(g_15d5d40,i);
            if (local ? at<I32>(t,0x214)==at<I32>(local,0x214) : !t) continue;
            if (at<I32>(t,0x21c+4*screen) && trackerId(t)!=at<U32>(event,0x1c) &&
                trackerId(t)!=at<U32>(event,0x20)) {
                at<U32>(event,0x60) = trackerId(t);
                break;
            }
        }
        sub_03eca40(g_15d5d40,screen);
    }
}

// @func 0x0042d9d0
bool sub_042d9d0(void* event,U32 item,Process* obj,U8 flag)
{
    clear(event,0x28,18);
    auto* target = sub_03f42e0(g_15d5d40,obj);
    if (!target) {
        log();
        return false;
    }
    at<U8>(event,0x14) |= 3;
    at<U32>(event,0x18) = now();
    at<U32>(event,0x1c) = trackerId(target);
    at<U32>(event,0x20) = trackerId(target);
    at<U32>(event,0x24) = sub_03eb250(g_15d5d40,item);
    at<U32>(event,0x68) = flag ? 2 : 8;
    auto pos = position(obj);
    auto source = pos;
    scanContributors(target,[&](Unk_NetPlayerTracker* t,U32 slot) {
        at<U32>(event,0x1c) = trackerId(t);
        at<U32>(event,0x24) = sub_03eb250(g_15d5d40,at<U32>(t,0x224+slot*4));
        if (auto* p = resolve(t,8))
            if (auto* owner = sub_07dbfd0(p)) source = position(owner);
    });
    at<Unk_Vec4>(event,0x40) = source;
    at<Unk_Vec4>(event,0x50) = pos;
    sub_042d820(event,at<I32>(target,0x1e4));
    return true;
}

// @func 0x0042dc60
bool sub_042dc60(void* event,void* data,Process* obj)
{
    auto& flags = at<U8>(event,0x14);
    U32 stamp = at<U32>(data,0x854);
    at<U32>(event,0x18) = stamp ? stamp : now();
    U32 item = at<U32>(data,0xa0);
    memcpy((U8*)event+0x28,(U8*)data+0x858,18);
    U32 kind = at<U32>(data,0xa4);
    at<U32>(event,0x68) = kind;
    if (!kind) {
        if (at<U8>(data,0x9b4)&1) flags |= 4;
        if (at<U8>(data,0x9b4)&0x20) flags |= 0x20;
    }
    if (at<U8>(data,0x878)&1) flags |= 0x10;
    if (kind==1) at<U32>(event,0x6c) = at<U32>(data,0x87c);
    auto* source = resolve(data,8);
    auto* owner = sub_03f4800(g_15d5d40,source);
    auto& id = at<U32>(data,0x850);
    if (owner) id = trackerId(owner);
    if (id) {
        at<U32>(event,0x1c) = id;
        flags |= 1;
    } else if (source) {
        at<U32>(event,0x1c) = objectId(source);
    }
    I32 screen = 0;
    Unk_NetPlayerTracker* target = nullptr;
    if (auto* player = sub_049c950(obj)) {
        flags |= 2;
        target = sub_03f42e0(g_15d5d40,obj);
        if (!target) {
            log();
            return false;
        }
        screen = at<I32>(target,0x1e4);
        at<U32>(event,0x20) = trackerId(target);
        auto* t = id ? sub_03f1850(g_15d5d40,id) : nullptr;
        if (t && at<U32>(t,0x214)==at<U32>(target,0x214) && at<U32>(event,0x68)==2) {
            scanContributors(target,[&](Unk_NetPlayerTracker* other,U32 slot) {
                at<U32>(event,0x1c) = trackerId(other);
                at<Unk_Vec4>(event,0x40) = at<Unk_Vec4>(other,0x20);
                item = at<U32>(other,0x224+slot*4);
                source = resolve(other,8);
            });
        }
        if (invoke<bool>(player,0x6c8)) flags |= 0x40;
    } else if (auto* actor = sub_03aded0(obj)) {
        flags |= 2;
        at<U32>(event,0x20) = at<U32>(actor,0x1024);
        target = sub_03f1850(g_15d5d40,at<U32>(event,0x20));
        if (invoke<bool>(actor,0x6c8)) flags |= 0x40;
    } else {
        at<U32>(event,0x20) = objectId(obj);
    }
    if (auto* npc = sub_0095ba0(obj)) at<U32>(event,0x64) = at<U32>(npc,0x1038);
    if (source) at<Unk_Vec4>(event,0x40) = position(source);
    at<Unk_Vec4>(event,0x50) = position(obj);
    at<U32>(event,0x24) = sub_03eb250(g_15d5d40,item);
    sub_042d820(event,screen);
    for (U32 i=0;i<8;++i) {
        auto* t = sub_03ec900(g_15d5d40,i);
        if (!t || t==owner) continue;
        Unk_ProcessHandle handle = obj ? Unk_ProcessHandle{obj->m_pHandle,obj->field_8c} : Unk_ProcessHandle{};
        if (sub_0389de0(t,handle)) sub_0438130(t,target,0x0be184bb,1);
    }
    return true;
}

// @func 0x0042e1f0
void sub_042e1f0(void* event,Unk_NetEventConnection*)
{
    if (!active()) return;
    if (sub_03f3780(g_15d5d40)) sub_03f6e70(g_15d5d40,event);
    U32 item = sub_03eb320(g_15d5d40,at<U32>(event,0x24));
    if (at<U32>(event,0x14)&1) sub_03f1850(g_15d5d40,at<U32>(event,0x1c));
    auto* target = at<U32>(event,0x14)&2 ? sub_03f1850(g_15d5d40,at<U32>(event,0x20)) : nullptr;
    if (g_151f734[0x1d]) log();
    alignas(16) U8 record[0x70];
    sub_03eb450(record);
    at<U32>(record,0) = at<U32>(event,0x18);
    at<U32>(record,0x38) = item;
    at<U32>(record,0x30) = at<U32>(event,0x1c);
    at<U32>(record,0x34) = at<U32>(event,0x20);
    memcpy(record+0x10,(U8*)event+0x40,32);
    memcpy(record+0x3c,(U8*)event+0x28,18);
    at<U32>(record,0x50) = at<U32>(event,0x60);
    at<U32>(record,0x54) = at<U32>(event,0x14);
    memcpy(record+0x58,(U8*)event+0x64,12);
    sub_03f7b00(g_15d5d40,record);
    if (target) {
        at<U32>(target,0x284) = at<U32>(event,0x18);
        sub_0380a60((Unk_NetFactor*)((U8*)target+0x6cc));
    }
}

// @func 0x0042e350
void sub_042e350(Unk_NetAttack* data,Character* obj)
{
    if (!obj || !data || !active()) return;
    auto* event = allocate(0x70,16);
    sub_042d450(event);
    sendToHost(event,sub_042dc60(event,data,(Process*)obj));
}

// @func 0x0042e480
void sub_042e480(Character* obj,U32 item,I32 flag)
{
    if (!obj || !active()) return;
    auto* event = allocate(0x70,16);
    sub_042d450(event);
    sendToHost(event,sub_042d9d0(event,item,(Process*)obj,flag));
}

// @func 0x0042e5b0
void sub_042e5b0(void* event)
{
    header(event,vt_14b3f38+2,0xf,true);
    at<U32>(event,0x14) = 0;
    clear(event,0x24,11);
    at<U32>(event,0x30) = 0;
    at<U16>(event,0x34) = 0;
    at<U32>(event,0x84) = 0;
    clear(event,0x60,32);
}

// @func 0x0042e610
void sub_042e610(void* event,Unk_BulletAttack* data,Process* obj,Process* target)
{
    sub_042e5b0(event);
    auto& flags = at<U32>(event,0x14);
    at<U32>(event,0x18) = participantId(obj,flags,1);
    if (!(data->m_flags&0x80)) {
        U64 value = 0;
        invoke<void>(target,0x7e0,&value);
    }
    if (data->m_flags&0x80) flags |= 8;
    if (data->m_878&1) flags |= 0x10;
    if (data->m_flags&0x20) flags |= 0x20;
    at<U32>(event,0x1c) = participantId(target,flags,2);
    if (auto* t = sub_03f1850(g_15d5d40,at<U32>(event,0x1c))) {
        at<U32>(t,0x23c) = at<U32>(data,0x854);
        at<U8>(event,0x8a) = sub_03809a0((U8*)t+0x5b4);
    }
    at<U32>(event,0x20) = sub_03eb250(g_15d5d40,data->m_weaponId);
    at<U32>(event,0x38) = at<U32>(data,0xb0);
    at<U32>(event,0x3c) = at<U32>(data,0x840);
    at<U32>(event,0x84) = at<U32>(data,0x854);
    memcpy((U8*)event+0x24,&data->m_tag,18);
    at<U8>(event,0x8b) = (data->m_878>>3)&1;
    at<U8>(event,0x8c) = (data->m_878>>4)&1;
    if (data->m_flags&1) flags |= 4;
    if (data->m_878&1) flags |= 0x10;
    at<Unk_Vec4>(event,0x40) = data->m_frame.GetLocatorWs().m_pos;
    at<Unk_Vec4>(event,0x50) = position(target);
    at<U8>(event,0x80) = 0xff;
    if (at<U32>(data,0xb4)) {
        auto& point = at<Unk_Vec4>(event,0x60);
        auto& normal = at<Unk_Vec4>(event,0x70);
        point = at<Unk_Vec4>(data,0xc0);
        normal = at<Unk_Vec4>(data,0xd0);
        auto* hit = at<RigidBodyHandle>(data,0xf0).ToBody();
        auto* body = hit ? sub_0a6c290(hit) : nullptr;
        if (body && at<U8>(body,0xf2)<=31) {
            at<U8>(event,0x80) = at<U8>(body,0xf2);
            auto loc = sub_090b000(body);
            point = rotate(_mm_sub_ps(point.m,loc.m_pos.m),loc.m_rot.m,true);
            normal = rotate(normal.m,sub_090b000(body).m_rot.m,true);
        }
    }
    at<U8>(event,0x88) = (data->m_flags>>6)&1;
    at<U8>(event,0x89) = data->m_damageType==4;
    if (Unk_TypeRecordIsA(target->field_38,g_156feb0)) {
        if (invoke<bool>(target,0x6c0)) at<U32>(event,0x38) = 100000;
        else if (sub_03f3780(g_15d5d40)) at<U32>(event,0x38) = 0;
    }
}

// @func 0x0042ea20
void sub_042ea20(void* event,Unk_BitStream* stream)
{
    at<U32>(event,0x14) = stream->sub_0bfe560(7);
    at<U32>(event,0x18) = stream->sub_0bfe560(at<U32>(event,0x14)&1 ? 13 : 32);
    at<U32>(event,0x1c) = stream->sub_0bfe560(at<U32>(event,0x14)&2 ? 13 : 32);
    at<U32>(event,0x20) = stream->sub_0bfe560(7);
    stream->sub_0bff9c0(&at<U32>(event,0x38));
    stream->sub_0bffa00(&at<float>(event,0x3c));
    stream->sub_0c00b40(&at<Unk_Vec4>(event,0x40));
    stream->sub_0c00b40(&at<Unk_Vec4>(event,0x50));
    stream->sub_0c00b40(&at<Unk_Vec4>(event,0x60));
    stream->sub_0c00cb0(&at<Unk_Vec4>(event,0x70));
    at<U8>(event,0x80) = stream->sub_0bfe560(5);
    stream->sub_0bffb70(&at<U32>(event,0x84));
    stream->sub_0bff920(&at<bool>(event,0x88));
    stream->sub_0bff940(&at<U8>(event,0x8a));
    for (U32 i=0; i<11; ++i) {
        at<int8_t>(event,0x24+i) = stream->sub_0bfe560(5);
    }
    stream->sub_0bff980(&at<U16>(event,0x34));
    stream->sub_0bff920(&at<bool>(event,0x89));
    stream->sub_0bff920(&at<bool>(event,0x8b));
    stream->sub_0bff920(&at<bool>(event,0x8c));
}

// @func 0x0042ec10
void sub_042ec10(void* event,Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(at<U32>(event,0x14),7,true);
    stream->sub_0bfe4b0(at<U32>(event,0x18),at<U32>(event,0x14)&1 ? 13 : 32,true);
    stream->sub_0bfe4b0(at<U32>(event,0x1c),at<U32>(event,0x14)&2 ? 13 : 32,true);
    stream->sub_0bfe4b0(at<U32>(event,0x20),7,true);
    stream->sub_0bfeb40(at<U32>(event,0x38));
    stream->sub_0bff020(at<float>(event,0x3c));
    stream->sub_0c00250(at<Unk_Vec4>(event,0x40));
    stream->sub_0c00250(at<Unk_Vec4>(event,0x50));
    stream->sub_0c00250(at<Unk_Vec4>(event,0x60));
    stream->sub_0c00c40(at<Unk_Vec4>(event,0x70));
    stream->sub_0bfe4b0(at<U8>(event,0x80),5,false);
    stream->sub_0bff910(&at<I32>(event,0x84));
    stream->sub_0bfe6b0(at<bool>(event,0x88));
    stream->sub_0bfe770(at<U8>(event,0x8a));
    for (U32 i=0; i<11; ++i) {
        stream->sub_0bfe4b0(at<int8_t>(event,0x24+i),5,false);
    }
    stream->sub_0bfe8b0(at<U16>(event,0x34));
    stream->sub_0bfe6b0(at<bool>(event,0x89));
    stream->sub_0bfe6b0(at<bool>(event,0x8b));
    stream->sub_0bfe6b0(at<bool>(event,0x8c));
}

// @func 0x0042ee30
void* sub_042ee30(void* data,U8 index)
{
    if (!data || index==31) return nullptr;
    void* list = at<void*>(data,0x210);
    // Q14: Scale the body index at pointer width.
    return list && index<at<U32>(list,16) ? at<U8*>(list,0x48)+size_t(index)*0x120 : nullptr;
}

// @func 0x0042ee70
void sub_042ee70(void* event,Unk_NetEventConnection*)
{
    auto* target = sub_03f1850(g_15d5d40,at<U32>(event,0x1c));
    U32 item = sub_03eb320(g_15d5d40,at<U32>(event,0x20));
    auto& flags = at<U32>(event,0x14);
    if ((flags&3)==3 && target && invoke<bool>(target,0x18))
        if (auto* t = sub_03f1850(g_15d5d40,at<U32>(event,0x18))) {
            U32 slot = at<U32>(target,0x1e4);
            at<U32>(t,0x21c+4*slot) += at<U32>(event,0x38);
            at<U32>(t,0x224+4*slot) = item;
            at<U32>(t,0x22c+4*slot) = at<U32>(event,0x84);
            if (at<U32>(t,0x1e4)==1) t = sub_03f02f0(g_15d5d40,t);
            at<U8>(t,0x638+at<U32>(target,0x1e4)) = at<U8>(event,0x8a);
        }
    if (g_151f734[0x20]) sub_042f690(event);
    alignas(16) U8 storage[sizeof(Unk_BulletAttack)];
    auto* data = (Unk_BulletAttack*)storage;
    Unk_BulletAttack_Open(data,0);
    if (at<U8>(event,0x89)) {
        data->m_damageType = 4;
    } else if (auto* def = sub_06bf0a0(item)) {
        if (auto* settings = LookupPointer(at<U32>(def,0x120))) {
            U32 type = at<U32>(settings,4);
            if (type<=2) data->m_damageType = type+1;
        }
    }
    data->m_878 &= ~4;
    data->m_weaponId = item;
    memcpy(&data->m_tag,(U8*)event+0x24,18);
    data->m_frame.sub_0a7c000(at<Unk_Vec4>(event,0x40));
    at<U32>(data,0x854) = at<U32>(event,0x84);
    data->m_flags = (data->m_flags&0xff1e) | ((flags>>2)&1) | (flags&0x20) |
                    (at<U8>(event,0x88)<<6) | ((flags&8)<<4);
    data->m_878 = (data->m_878&0xe6) | ((flags>>4)&1) | (at<U8>(event,0x8b)<<3) |
                  (at<U8>(event,0x8c)<<4);
    at<U32>(data,0xb0) = at<U32>(data,0x108) = at<U32>(event,0x38);
    at<U32>(data,0x840) = at<U32>(event,0x3c);
    at<U32>(data,0xb4) = 1;
    auto& point = at<Unk_Vec4>(data,0xc0);
    auto& normal = at<Unk_Vec4>(data,0xd0);
    auto& opposite = at<Unk_Vec4>(data,0xe0);
    point = at<Unk_Vec4>(event,0x60);
    normal = at<Unk_Vec4>(event,0x70);
    opposite = _mm_sub_ps(_mm_setzero_ps(),normal.m);
    U32 id = at<U32>(event,0x18);
    Process* source = nullptr;
    if (flags&1) {
        at<U32>(data,0x850) = id;
        if (auto* t = sub_03f1850(g_15d5d40,id)) source = resolve(t,8);
        else log();
    } else {
        source = object(id);
    }
    data->m_hAttacker = source ? Unk_ProcessHandle{source->m_pHandle,source->field_8c} : Unk_ProcessHandle{};
    Process* obj = nullptr;
    id = at<U32>(event,0x1c);
    if (flags&2) {
        if (auto* t = sub_03f1850(g_15d5d40,id)) {
            sub_0388940(t);
            obj = resolve(t,8);
            at<U32>(t,0x240) = at<U32>(event,0x84);
        }
    } else {
        obj = object(id);
    }
    if (obj) {
        if (auto* body = (RigidBody*)sub_042ee30(obj,at<U8>(event,0x80))) {
            sub_0a6dec0(&at<RigidBodyHandle>(data,0xf0),body);
            auto loc = sub_090b000(body);
            point = _mm_add_ps(rotate(at<Unk_Vec4>(event,0x60).m,loc.m_rot.m,false).m,loc.m_pos.m);
            normal = rotate(at<Unk_Vec4>(event,0x70).m,sub_090b000(body).m_rot.m,false);
            opposite = _mm_sub_ps(_mm_setzero_ps(),normal.m);
            if (auto* actor = sub_07be670(obj)) {
                auto axis = forwardAxis(frame(actor).GetLocatorWs().m_rot.m);
                auto v = _mm_mul_ps(axis.m,at<Unk_Vec4>(event,0x70).m);
                auto sum = _mm_add_ps(_mm_permute_ps(v,0x4e),_mm_add_ps(v,_mm_permute_ps(v,0x39)));
                bool front = !_mm_movemask_ps(_mm_permute_ps(sum,0));
                data->m_numBloodEffects = sub_0043940((NdGameObject*)actor,sub_0907650(body),front,true,
                                                      data->m_bloodEffects,4);
            }
        }
        sub_003c800(data->Get(),obj->m_pHandle,obj->field_8c);
    }
    Unk_BulletAttack_Close(data);
}

// @func 0x0042f690
void sub_042f690(void* event)
{
    if (at<U32>(event,0x14)&1) sub_03f1850(g_15d5d40,at<U32>(event,0x18));
    if (at<U32>(event,0x14)&2) sub_03f1850(g_15d5d40,at<U32>(event,0x1c));
    sub_03eb320(g_15d5d40,at<U32>(event,0x20));
    log();
}

// @func 0x0042f700
void sub_042f700(Unk_NetAttack* attack,NetCharacter* character)
{
    auto* data = (Unk_BulletAttack*)attack;
    auto* target = (Process*)character;
    if (auto* obj = resolve(data,8))
        if (target) {
            push();
            Unk_AllocContext ctx = {0x14};
            void* event = ::operator new(0x90,&ctx,16);
            sub_042e610(event,data,obj,target);
            sub_03f6e70(g_15d5d40,event);
            if (g_151f734[0x20]) {
                // Q14: The local event path inlines the two optional player lookups.
                if (at<U32>(event,0x14)&1) sub_03f1850(g_15d5d40,at<U32>(event,0x18));
                if (at<U32>(event,0x14)&2) sub_03f1850(g_15d5d40,at<U32>(event,0x1c));
                sub_03eb320(g_15d5d40,at<U32>(event,0x20));
                log();
            }
            release(event);
            PopAllocator();
        }
}

// @func 0x0042f8a0
void sub_042f8a0(void* event)
{
    header(event,vt_14b3f90+2,0x10,true);
    clear(event,0x14,48);
}

// @func 0x0042f8e0
void sub_042f8e0(void* event,Unk_BlastAttack* data,Process* obj,Process* target)
{
    sub_042f8a0(event);
    auto& flags = at<U8>(event,0x14);
    if (auto* source = resolve(data,8)) {
        if (at<U32>(source,0x30)==0xa5a63e9b) {
            auto* t = sub_03f42e0(g_15d5d40,source);
            flags |= 1;
            at<U32>(event,0x18) = trackerId(t);
        } else {
            at<U32>(event,0x18) = objectId(source);
        }
    } else {
        at<U32>(event,0x18) = 0;
    }
    if (at<U8>(data,0x878)&1) flags |= 0x10;
    if (target) flags |= 2;
    at<U32>(event,0x1c) = target ? at<U32>(target,0x1024) : objectId(obj);
    at<U32>(event,0x20) = data->m_87c;
    at<U32>(event,0x24) = data->m_8f4;
    at<U32>(event,0x28) = sub_03eb250(g_15d5d40,data->m_weaponId);
    at<U32>(event,0x2c) = data->m_damage;
    at<Unk_Vec4>(event,0x30) = data->m_frame.GetLocatorWs().m_pos;
    at<U32>(event,0x40) = at<U32>(data,0x854);
    at<U8>(event,0x44) = (at<U8>(data,0x878)>>3)&1;
    at<U8>(event,0x45) = (at<U8>(data,0x878)>>4)&1;
}

// @func 0x0042faa0
void sub_042faa0(void* event,Unk_BitStream* stream)
{
    at<U32>(event,0x14) = stream->sub_0bfe560(7);
    at<U32>(event,0x18) = stream->sub_0bfe560(at<U32>(event,0x14)&1 ? 13 : 32);
    at<U32>(event,0x1c) = stream->sub_0bfe560(at<U32>(event,0x14)&2 ? 13 : 32);
    stream->sub_0bff9c0(&at<U32>(event,0x20));
    at<U32>(event,0x24) = stream->sub_0bfe560(3);
    at<U32>(event,0x28) = stream->sub_0bfe560(7);
    stream->sub_0bff9c0(&at<U32>(event,0x2c));
    stream->sub_0c00b40(&at<Unk_Vec4>(event,0x30));
    stream->sub_0bffb70(&at<U32>(event,0x40));
    stream->sub_0bff920(&at<bool>(event,0x44));
    stream->sub_0bff920(&at<bool>(event,0x45));
}

// @func 0x0042fb70
void sub_042fb70(void* event,Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(at<U32>(event,0x14),7,true);
    stream->sub_0bfe4b0(at<U32>(event,0x18),at<U32>(event,0x14)&1 ? 13 : 32,true);
    stream->sub_0bfe4b0(at<U32>(event,0x1c),at<U32>(event,0x14)&2 ? 13 : 32,true);
    stream->sub_0bfeb40(at<U32>(event,0x20));
    stream->sub_0bfe4b0(at<U32>(event,0x24),3,true);
    stream->sub_0bfe4b0(at<U32>(event,0x28),7,true);
    stream->sub_0bfeb40(at<U32>(event,0x2c));
    stream->sub_0c00250(at<Unk_Vec4>(event,0x30));
    stream->sub_0bff910(&at<I32>(event,0x40));
    stream->sub_0bfe6b0(at<bool>(event,0x44));
    stream->sub_0bfe6b0(at<bool>(event,0x45));
}

// @func 0x0042fc60
void sub_042fc60(void* event,Unk_NetEventConnection*)
{
    auto& flags = at<U32>(event,0x14);
    if (g_151f734[0x20]) {
        if (flags&1) sub_03f1850(g_15d5d40,at<U32>(event,0x18));
        if (flags&2) sub_03f1850(g_15d5d40,at<U32>(event,0x1c));
        log();
    }
    auto* settings = LookupPointer(at<U32>(event,0x20));
    if (!settings) {
        sub_0c84610(6);
        sub_0c84a70("NetGameManager - unknown ExplosionSettings %s\n","");
        return;
    }
    U32 item = sub_03eb320(g_15d5d40,at<U32>(event,0x28));
    alignas(16) U8 storage[sizeof(Unk_BlastAttack)];
    auto* data = (Unk_BlastAttack*)storage;
    sub_003c350((Unk_NetAttack*)data,2);
    data->m_vptr = (void*)(g_147a168+2);
    data->m_880 = _mm_setzero_ps();
    sub_0a7b8e0(&data->m_frame);
    data->m_8f0 = 1;
    data->m_8f4 = 0;
    data->m_radius = 1;
    data->m_8fc = -1;
    data->m_900 = 0;
    data->m_87c = at<U32>(event,0x20);
    data->m_frame = BoundFrame(at<Unk_Vec4>(event,0x30),Unk_Binding());
    data->m_8f0 = item==0x1dec5c12 ? 4 : 1;
    data->m_8f4 = at<U32>(event,0x24);
    at<U32>(data,0x86c) = at<U32>(settings,0x124);
    data->m_900 = at<U64>(settings,0x128);
    data->m_weaponId = item;
    data->m_damage = at<U32>(event,0x2c);
    at<U32>(data,0x854) = at<U32>(event,0x40);
    at<U8>(data,0x878) = (at<U8>(data,0x878)&0xe6) | ((flags>>4)&1) |
                          (at<U8>(event,0x44)<<3) | (at<U8>(event,0x45)<<4);
    I32 slot = 0;
    if (flags&2)
        if (auto* t = sub_03f1850(g_15d5d40,at<U32>(event,0x1c))) {
            slot = at<I32>(t,0x1e4);
            at<U32>(t,0x240) = at<U32>(event,0x40);
        }
    U32 id = at<U32>(event,0x18);
    NdGameObject* source = nullptr;
    Process* p = nullptr;
    if (flags&1) {
        at<U32>(data,0x850) = id;
        if (auto* t = sub_03f1850(g_15d5d40,id)) {
            if (flags&2) {
                at<U32>(t,0x21c+4*slot) += data->m_damage;
                at<U32>(t,0x224+4*slot) = item;
                at<U32>(t,0x22c+4*slot) = at<U32>(event,0x40);
            }
            p = resolve(t,8);
        } else {
            log();
        }
    } else if (auto* h = sub_03f5870(g_15d5d40,id)) {
        p = resolve(h);
    } else {
        source = sub_07eaa10(id);
    }
    if (p) source = sub_07dbfd0(p);
    data->m_hAttacker = source ? Unk_ProcessHandle{source->m_pHandle,source->field_8c} : Unk_ProcessHandle{};
    auto* radii = at<const float*>(settings,0x30);
    float scale = g_151dbf8.sub_038d490(0xc761b894,data->m_hAttacker,1.0f,nullptr);
    data->m_radius = sub_0050410(radii,scale);
    id = at<U32>(event,0x1c);
    apply(data,flags&2 ? memberObject(id) : object(id));
    sub_003c7e0((Unk_NetAttack*)data);
}

// @func 0x00430170
void SendNetEventAttackExplosion(Unk_NetAttack* attack,Process* obj,Process* target)
{
    push();
    auto* data = (Unk_BlastAttack*)attack;
    auto* event = allocate(0x50,16);
    sub_042f8e0(event,data,obj,target);
    auto* settings = LookupPointer(at<U32>(event,0x20));
    RECON_ASSERT(settings,"pSettings",EVENT453_FILE,"SendNetEventAttackExplosion",0x9bc);
    if (at<U8>(event,0x14)&2) {
        sub_03f72e0(g_15d5d40,event,at<U32>(event,0x1c));
        if (auto* t = sub_03f1850(g_15d5d40,at<U32>(event,0x18))) {
            I32 slot = invoke<void*>(target,0x4b8) ? at<I32>(invoke<void*>(target,0x4b8),0x1e4) : 0;
            at<U32>(t,0x21c+4*slot) += data->m_damage;
            at<U32>(t,0x224+4*slot) = data->m_weaponId;
            at<U32>(t,0x22c+4*slot) = at<U32>(data,0x854);
        }
    } else if (!sub_07e6460((NdGameObject*)obj)) {
        sub_03f74c0(g_15d5d40,event,(NdGameObject*)obj);
    } else if (invoke<bool>(obj,0x6c0)) {
        at<U32>(event,0x2c) = 100000;
        sub_03f6e70(g_15d5d40,event);
    }
    if (g_151f734[0x20]) {
        if (at<U8>(event,0x14)&1)
            sub_03f1850(g_15d5d40,at<U32>(event,0x18));
        else if (auto* source = resolve(data,8))
            invoke<void>(source,0x30);
        if (at<U8>(event,0x14)&2)
            sub_03f1850(g_15d5d40,at<U32>(event,0x1c));
        else
            invoke<void>(obj ? obj : target,0x30);
        log();
    }
    release(event);
    PopAllocator();
}

// @func 0x00430420
void sub_0430420(void* event)
{
    header(event,vt_14b3fe8+2,0x45,false);
    at<U32>(event,0x14) = 0;
}

// @func 0x00430450
void sub_0430450(void* event,Unk_BitStream* stream)
{
    at<U32>(event,0x14) = stream->sub_0bfe560(7);
    // Q14: Use this loop form to match the index and address calculation.
    for (size_t i=0; i<at<U32>(event,0x14); ++i) {
        stream->sub_0c00d50(&at<U32>(event,0x18+i*8));
        stream->sub_0bffa00(&at<float>(event,0x1c+i*8));
    }
}

// @func 0x004304b0
void sub_04304b0(void* event,Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(at<U32>(event,0x14),7,true);
    // Q14: Use this loop form to match the index and address calculation.
    for (size_t i=0; i<at<U32>(event,0x14); ++i) {
        stream->sub_0c00d40(at<U32>(event,0x18+i*8));
        stream->sub_0bff020(at<float>(event,0x1c+i*8));
    }
}

// @func 0x00430520
void sub_0430520(void* event,Unk_NetEventConnection*)
{
    log();
    for (U32 i=0;i<at<U32>(event,0x14);++i) {
        U32 id = at<U32>(event,0x18+i*8);
        if (auto* data = sub_0411b70(&g_15deb40,id)) {
            g_15deb40.SetLocked(id,true);
            if (Process* obj = resolve(data)) {
                void* state = invoke<void*>(obj,0x1e8);
                invoke<void>(state,0x38,obj,0,at<float>(event,0x1c+i*8));
                continue;
            }
        }
        log();
    }
    walk(0xf8,sub_04306a0,nullptr);
}

// @func 0x004306a0
bool sub_04306a0(Process* obj,void*)
{
    if ((sub_0a7f180(obj,0xff44a856) || sub_0a7f180(obj,0x1a3fd7c7)) &&
        at<U32>(obj,0x30)==0x9df97f47)
        sub_0a7f5b0(obj);
    return true;
}

// @func 0x004306f0
void sub_04306f0(void* event)
{
    walk(0xc0,WalkFillWeaponPickups,event);
}

// @func 0x00430710
bool WalkFillWeaponPickups(Process* obj,void* event)
{
    if (at<U32>(obj,0x30)==0x262e333b) {
        auto* data = sub_0411b70(&g_15deb40,objectId(obj));
        if (data && at<U8>(data,0x24)) {
            auto& n = at<U32>(event,0x14);
            RECON_ASSERT(n<128,"pEvent->m_numPickupRecords < NetEventSyncWeaponPickups::kMaxPickupRecords",
                         EVENT453_FILE,"WalkFillWeaponPickups",0xa52);
            at<U32>(event,0x18+8*n) = objectId(obj);
            at<float>(event,0x1c+8*n) = float(at<I32>(obj,0x40c))/300.0f;
            ++n;
        }
    }
    return true;
}

// @func 0x004307c0
void sub_04307c0(U32 member)
{
    log();
    push();
    Unk_AllocContext ctx = {0x14};
    void* event = ::operator new(0x418,&ctx,8);
    sub_0430420(event);
    sub_04306f0(event);
    sub_03f72e0(g_15d5d40,event,member);
    release(event);
    PopAllocator();
}

// @func 0x004308c0
void sub_04308c0(void* event)
{
    header(event,vt_14b4040+2,0x6c,false);
}

// @func 0x004308f0
void sub_04308f0(void*,Unk_NetEventConnection*)
{
    walk(0xc0,sub_0430910,nullptr);
}

// @func 0x00430910
bool sub_0430910(Process* obj,void*)
{
    if (at<U32>(obj,0x30)==0xc7730e56) sub_0a7f5b0(obj);
    return true;
}

// @func 0x00430930
void sub_0430930()
{
    if (sub_0418770(g_15dee08)) {
        push();
        Unk_AllocContext ctx = {0x14};
        void* event = ::operator new(0x18,&ctx,8);
        sub_04308c0(event);
        broadcast(event,true);
        PopAllocator();
    }
}

// @func 0x00430a10
void sub_0430a10(void* event)
{
    header(event,vt_14b4098+2,0x6d,false);
    sub_0a7b8e0(&at<BoundFrame>(event,0x20));
    clear(event,0x80,16);
}

// @func 0x00430a60
void sub_0430a60(void* event,Unk_BitStream* stream)
{
    sub_037cf60(stream,&at<BoundFrame>(event,0x20));
    stream->sub_0c00d50(&at<U32>(event,0x80));
    stream->sub_0c00d50(&at<U32>(event,0x88));
    stream->sub_0c00d50(&at<U32>(event,0x84));
    stream->sub_0bff9c0(&at<U32>(event,0x8c));
}

// @func 0x00430ac0
void sub_0430ac0(void* event,Unk_BitStream* stream)
{
    sub_037cdc0(stream,&at<BoundFrame>(event,0x20));
    stream->sub_0c00d40(at<U32>(event,0x80));
    stream->sub_0c00d40(at<U32>(event,0x88));
    stream->sub_0c00d40(at<U32>(event,0x84));
    stream->sub_0bfeb40(at<U32>(event,0x8c));
}

// @func 0x00430b20
void sub_0430b20(void* event,Unk_NetEventConnection*)
{
    auto* obj = sub_07dbfd0(findProcess(at<U32>(event,0x84)));
    auto& source = at<BoundFrame>(event,0x20);
    sub_06ba550(&source,at<U32>(event,0x80),at<U32>(event,0x88),(Process*)obj,true);
    auto* owner = sub_03f1850(g_15d5d40,at<U32>(event,0x8c));
    if (!owner) return;
    float best = 50;
    Process* closest = nullptr;
    for (U32 i=0;i<8;++i) {
        auto* t = sub_03ec900(g_15d5d40,i);
        if (!t || at<I32>(t,0x214)==at<I32>(owner,0x214) || sub_0384e30(t)) continue;
        if (Process* other = resolve(t,8)) {
            auto pos = position(resolve(t,8));
            float distance = distanceSquared(source.GetLocatorWs().m_pos,pos);
            if (!_mm_movemask_ps(_mm_set1_ps(best-distance))) {
                closest = other;
                best = distance;
            }
        }
    }
    if (closest)
        sub_0017270(g_1565d90,0x8ede1403,(Character*)closest,nullptr,&g_16207d0,nullptr);
}

// @func 0x00430de0
void sub_0430de0(void* event,const BoundFrame* source,U32 a,U32 b,Process* obj)
{
    at<BoundFrame>(event,0x20) = *source;
    at<U32>(event,0x80) = a;
    at<U32>(event,0x88) = b;
    at<U32>(event,0x84) = obj ? objectId(obj) : 0;
    if (auto* t = sub_03ecb60(g_15d5d40,0))
        at<U32>(event,0x8c) = trackerId(t);
}

// @func 0x00430e50
void sub_0430e50(const BoundFrame* source,U32 a,U32 b,Process* obj)
{
    push();
    Unk_AllocContext ctx = {0x14};
    void* event = ::operator new(0x90,&ctx,16);
    sub_0430a10(event);
    sub_0430de0(event,source,a,b,obj);
    broadcast(event);
    PopAllocator();
}

// @func 0x00430f90
void sub_0430f90(void* event)
{
    header(event,vt_14b40f0+2,0x6e,true);
    at<U32>(event,0x14) = 0;
    at<U16>(event,0x18) = 0;
}

// @func 0x00430fd0
void sub_0430fd0(void* event,Process* obj,U8 a,U8 b)
{
    header(event,vt_14b40f0+2,0x6e,true);
    at<U32>(event,0x14) = objectId(obj);
    at<U8>(event,0x18) = a;
    at<U8>(event,0x19) = b;
}

// @func 0x00431010
void sub_0431010(void* event,Unk_BitStream* stream)
{
    stream->sub_0bff9c0(&at<U32>(event,0x14));
    stream->sub_0bff920(&at<bool>(event,0x18));
    stream->sub_0bff920(&at<bool>(event,0x19));
}

// @func 0x00431050
void sub_0431050(void* event,Unk_BitStream* stream)
{
    stream->sub_0bfeb40(at<U32>(event,0x14));
    stream->sub_0bfe6b0(at<bool>(event,0x18));
    stream->sub_0bfe6b0(at<bool>(event,0x19));
}

// @func 0x00431090
void sub_0431090(void* event,Unk_NetEventConnection*)
{
    auto* obj = findProcess(at<U32>(event,0x14));
    if (obj && sub_0bebb00(at<Unk_TypeRecord*>(obj,0x38),0xc7730e56)) {
        Unk_BoxedValue args[4] = {{at<U8>(event,0x18),0,1},{at<U8>(event,0x19),0,1}};
        dispatch(obj,0x2476221a,args);
    } else {
        log();
    }
}

// @func 0x00431180
void sub_0431180(Process* obj,U8 a,U8 b)
{
    if (obj) {
        push();
        Unk_AllocContext ctx = {0x14};
        void* event = ::operator new(0x20,&ctx,8);
        sub_0430fd0(event,obj,a,b);
        broadcast(event);
        PopAllocator();
    }
}

// @func 0x00431270
void sub_0431270(void* event)
{
    header(event,vt_14b4148+2,0x6f,true);
    clear(event,0x14,8);
}

// @func 0x004312a0
void sub_04312a0(void* event,Process* obj,Process* source)
{
    sub_0431270(event);
    at<U32>(event,0x14) = objectId(obj);
    at<Unk_Vec4>(event,0x20) = position(obj);
    if (source)
        if (auto* t = sub_03f4800(g_15d5d40,source))
            at<U32>(event,0x18) = trackerId(t);
}

// @func 0x00431330
void sub_0431330(void* event,Unk_BitStream* stream)
{
    stream->sub_0bff9c0(&at<U32>(event,0x14));
    stream->sub_0bff9c0(&at<U32>(event,0x18));
    stream->sub_0c00b40(&at<Unk_Vec4>(event,0x20));
}

// @func 0x00431370
void sub_0431370(void* event,Unk_BitStream* stream)
{
    stream->sub_0bfeb40(at<U32>(event,0x14));
    stream->sub_0bfeb40(at<U32>(event,0x18));
    stream->sub_0c00250(at<Unk_Vec4>(event,0x20));
}

// @func 0x004313b0
void sub_04313b0(void* event,Unk_NetEventConnection*)
{
    auto* obj = findProcess(at<U32>(event,0x14));
    if (!obj) {
        log();
        return;
    }
    auto* t = sub_03f1850(g_15d5d40,at<U32>(event,0x18));
    auto* other = t ? resolve(t,8) : nullptr;
    struct {
        U32 id;
        BoundFrame frame;
        U32 fields[3];
        U8 flags;
    } data;
    data.id = 0;
    data.fields[0] = data.fields[1] = data.fields[2] = 0;
    data.flags &= ~3;
    Unk_BoxedValue args[4] = {};
    boxObject(args[0],other);
    boxPtr(args[1],(U8*)event+0x20);
    boxPtr(args[2],&data);
    dispatch(obj,0x313722e2,args);
}

// @func 0x004315b0
void sub_04315b0(Process* obj,Process* source)
{
    push();
    Unk_AllocContext ctx = {0x14};
    void* event = ::operator new(0x30,&ctx,8);
    sub_04312a0(event,obj,source);
    broadcast(event);
    PopAllocator();
}

// @func 0x004316c0
void sub_04316c0(Unk_NetPlayerTracker* t,U32 key,U32 level)
{
    auto* list = LookupPointerOrDefault(0x90b47563u,(void*)nullptr);
    if (list)
        for (U32 i=0;i<at<U32>(list,0);++i)
            if (at<U32>(at<void*>(list,8),i*24)==key) {
                if (I32(i)>=0) {
                    push();
                    Unk_AllocContext ctx = {0x14};
                    void* event = ::operator new(0x20,&ctx,8);
                    sub_04318c0(event,t,i,level);
                    broadcast(event,true);
                    PopAllocator();
                }
                break;
            }
}

// @func 0x00431800
void sub_0431800(void* event,Unk_BitStream* stream)
{
    stream->sub_0bff9c0(&at<U32>(event,0x14));
    stream->sub_0bff940(&at<U8>(event,0x18));
    stream->sub_0bff940(&at<U8>(event,0x19));
}

// @func 0x00431840
void sub_0431840(void* event,Unk_BitStream* stream)
{
    stream->sub_0bfeb40(at<U32>(event,0x14));
    stream->sub_0bfe770(at<U8>(event,0x18));
    stream->sub_0bfe770(at<U8>(event,0x19));
}

// @func 0x00431880
void sub_0431880(void* event,Unk_NetEventConnection*)
{
    if (auto* t = sub_03f1850(g_15d5d40,at<U32>(event,0x14)))
        sub_0389ff0(t,at<U8>(event,0x18),at<int8_t>(event,0x19));
}

// @func 0x004318c0
void sub_04318c0(void* event,Unk_NetPlayerTracker* t,U32 index,U32 level)
{
    sub_0431920(event);
    at<U32>(event,0x14) = trackerId(t);
    at<U8>(event,0x18) = index;
    at<U8>(event,0x19) = level;
}

// @func 0x00431920
void sub_0431920(void* event)
{
    header(event,vt_14b41a0+2,0x70,true);
}

// @func 0x00431950
void sub_0431950(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x00431960
void sub_0431960(void* event)
{
    sub_0c81050(event);
}

// @func 0x00431970
void sub_0431970(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x00431980
void sub_0431980(void* event)
{
    sub_0c81050(event);
}

// @func 0x00431990
void sub_0431990(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x004319a0
void sub_04319a0(void* event)
{
    sub_0c81050(event);
}

// @func 0x004319b0
void sub_04319b0(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x004319c0
void sub_04319c0(void* event)
{
    sub_0c81050(event);
}

// @func 0x004319d0
void sub_04319d0(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x004319e0
void sub_04319e0(void* event)
{
    sub_0c81050(event);
}

// @func 0x004319f0
void sub_04319f0(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x00431a00
void sub_0431a00(void* event)
{
    sub_0c81050(event);
}

// @func 0x00431a10
void sub_0431a10(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x00431a20
void sub_0431a20(void* event)
{
    sub_0c81050(event);
}

// @func 0x00431a30
void sub_0431a30(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x00431a40
void sub_0431a40(void* event)
{
    sub_0c81050(event);
}

// @func 0x00431a50
void sub_0431a50(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x00431a60
void sub_0431a60(void* event)
{
    sub_0c81050(event);
}

// @func 0x00431a70
void sub_0431a70(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x00431a80
void sub_0431a80(void* event)
{
    sub_0c81050(event);
}

// @func 0x00431a90
void sub_0431a90(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x00431aa0
void sub_0431aa0(void* event)
{
    sub_0c81050(event);
}

// @func 0x00431ab0
void sub_0431ab0(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x00431ac0
void sub_0431ac0(void* event)
{
    sub_0c81050(event);
}

// @func 0x00431ad0
void sub_0431ad0(void*,Unk_BitStream*)
{
    // [V] Single ret, type 0x6c has no payload.
    return;
}

// @func 0x00431ae0
void sub_0431ae0(void*,Unk_BitStream*)
{
    // [V] Single ret, type 0x6c has no payload.
    return;
}

// @func 0x00431af0
void sub_0431af0(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x00431b00
void sub_0431b00(void* event)
{
    sub_0c81050(event);
}

// @func 0x00431b10
void sub_0431b10(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x00431b20
void sub_0431b20(void* event)
{
    sub_0c81050(event);
}

// @func 0x00431b30
void sub_0431b30(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x00431b40
void sub_0431b40(void* event)
{
    sub_0c81050(event);
}

// @func 0x00431b50
void sub_0431b50(void*)
{
    // [V] Single ret, non-deleting destructor.
    return;
}

// @func 0x00431b60
void sub_0431b60(void* event)
{
    sub_0c81050(event);
}
