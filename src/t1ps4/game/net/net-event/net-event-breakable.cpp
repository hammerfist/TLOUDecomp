// TU 454, 0x431b70..0x433a25, 47 functions. Reconstructed by net5.
// t1ps4/src/game/net/net-event/net-event-breakable.cpp [V] assert path.
// Event names from g_14b1150, payload layouts from the paired stream slots.
#include "unk/net-world-event.h"

#define BREAK_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-event/net-event-breakable.cpp"

// @func 0x00431b70
void sub_0431b70(Unk_BreakableSync* data, Unk_BitStream* bs)
{
    bs->sub_0bff920(&data->field_00);
    if (data->field_00) {
        data->m_numBrokenJoints = 0;
        return;
    }
    data->m_numBrokenJoints = bs->sub_0bfe560(6);
    // Q14: Use this loop form to match the index and address calculation.
    for (int i = 0; i < data->m_numBrokenJoints; ++i)
        data->joints[i] = bs->sub_0bfe560(8);
}

// @func 0x00431be0
void WriteBreakableSyncData(const Unk_BreakableSync* data, Unk_BitStream* bs)
{
    bs->sub_0bfe6b0(data->field_00);
    if (data->field_00)
        return;
    RECON_ASSERT(data->m_numBrokenJoints<64,"data.m_numBrokenJoints < 64",BREAK_FILE,
                 "WriteBreakableSyncData",47);
    bs->sub_0bfe4b0(data->m_numBrokenJoints,6,true);
    // Q14: Use this loop form to match the index and address calculation.
    for (int i = 0; i < data->m_numBrokenJoints; ++i)
        bs->sub_0bfe4b0(data->joints[i],8,true);
}

// @func 0x00431ca0
void sub_0431ca0(Unk_BreakableSync* data, const NdGameObject* obj)
{
    data->field_00 = sub_02bb4b0(obj);
    data->m_numBrokenJoints = GetBrokenJoints(obj,data->joints,64);
}

// NetEventBreakableAttackProjectile, type 40, vtable 0x14b41f8.
// @func 0x00431cd0
void sub_0431cd0(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b41f8, 40, true, false);
    __builtin_memset((U8*)p+0x14,0,0x30);
}

// @func 0x00431d10
void NetEventBreakableAttackProjectile(Unk_NetWorldEvent* p, U32 id, Unk_NetAttack* info)
{
    p->init(vt_14b41f8, 40, true, false);
    p->at<U32>(0x14) = id;
    __builtin_memset((U8*)p+0x18,0,0x2c);
    p->at<U32>(0x18) = sub_03eb250(g_15d5d40,info->m_sourceWeaponId);
    U8* data = (U8*)info;
    p->at<float>(0x40) = float(*(I32*)(data+0x854))/300.0f;
    U32& count = *(U32*)(data+0xb4);
    RECON_ASSERT(count<=1,"pAttackInfo->m_damageInfo.m_numPoints <= SimpleBreakable::kMaxNetDamagePoints",
                 BREAK_FILE,"NetEventBreakableAttackProjectile",87);
    p->at<U32>(0x1c) = count;
    for (U32 i=0; i<p->at<U32>(0x1c); ++i) {
        U8* point = data+0xc0+i*0x50;
        Unk_Vec4 up((__m128){0,1,0,0});
        auto rot = sub_0c6e230(*(Unk_Vec4*)(point+0x10),up,true);
        auto& loc = p->at<Locator>(0x20+i*32);
        loc.m_pos = *(Unk_Vec4*)point;
        loc.m_rot = rot;
    }
}

// @func 0x00431e60
void sub_0431e60(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bff9c0(&p->at<U32>(0x14));
    p->at<U32>(0x18) = bs->sub_0bfe560(7);
    p->at<U32>(0x1c) = bs->sub_0bfe560(3);
    // Q14: Index the event array using the full element stride.
    for (U32 i=0; i<p->at<U32>(0x1c); ++i)
        bs->sub_0c008c0(reinterpret_cast<Unk_PosRot*>(reinterpret_cast<U8*>(p) + i * sizeof(Unk_PosRot) + 0x20));
    bs->sub_0bffa00(&p->at<float>(0x40));
}

// @func 0x00431ef0
void sub_0431ef0(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bfeb40(p->at<U32>(0x14));
    bs->sub_0bfe4b0(p->at<U32>(0x18),7,true);
    RECON_ASSERT(p->at<U32>(0x1c)<8,"(m_numDamagePoints & (~0U << 3)) == 0",BREAK_FILE,"Write",117);
    bs->sub_0bfe4b0(p->at<U32>(0x1c),3,true);
    // Q14: Index the event array using the full element stride.
    for (U32 i=0; i<p->at<U32>(0x1c); ++i)
        bs->sub_0bffb90(reinterpret_cast<Unk_PosRot*>(reinterpret_cast<U8*>(p) + i * sizeof(Unk_PosRot) + 0x20));
    bs->sub_0bff020(p->at<float>(0x40));
}

// @func 0x00431fc0
bool sub_0431fc0(Unk_NetWorldEvent* p, Unk_NetAttack* info, Unk_ProcessHandleRec* rec, U32 id)
{
    info->m_attackerRec = nullptr;
    info->m_attackerId = 0;
    U8* data = (U8*)info;
    U32 source = sub_03eb320(g_15d5d40,p->at<U32>(0x18));
    if (auto* def = (U8*)sub_06bf0a0(source)) {
        if (auto* config = (const U8*)LookupPointer(*(U32*)(def+0x120))) {
            *(U32*)(data+0x86c) = *(const U32*)(config+0xc4);
            *(U32*)(data+0x874) = *(const U32*)(config+0xc8);
        }
    }
    info->field_878 &= ~4;
    info->m_sourceWeaponId = source;
    if (!rec || !id || !rec->m_pProcess || rec->m_pProcess->field_8c!=id)
        return false;
    Process* actor = rec->m_pProcess;
    U8* snapshot = nullptr;
    if (actor->field_80 && sub_0a73a90((ProcessSnapshot*)actor->field_80)) {
        auto* type = sub_02b96f0();
        U8* state = (U8*)actor->field_80;
        if (Unk_TypeRecordIsA(*(void**)(state+8),type))
            snapshot = state;
    }
    // The original assumes both the typed snapshot and ToBody result exist.
    RigidBodyHandle handle = *(RigidBodyHandle*)(snapshot+0x130);
    if (!handle.ToBody()->m_handleId)
        return false;
    *(U32*)(data+0xb4) = p->at<U32>(0x1c);
    for (U32 i=0; i<p->at<U32>(0x1c); ++i) {
        U8* dst = data+0xc0+0x50*i;
        const auto& loc = p->at<Locator>(0x20+32*i);
        *(Unk_Vec4*)dst = loc.m_pos;
        __m128 q = loc.m_rot.m;
        float x = q[0]*q[2]+q[3]*q[1];
        float y = q[1]*q[2]-q[3]*q[0];
        float z = -(q[0]*q[0]+q[1]*q[1]);
        ((Unk_Vec4*)(dst+0x10))->m = (__m128){x+x,y+y,z+z+1.0f,y+y};
        Unk_BreakableBodyPoint(dst,handle,handle.ToBody());
    }
    *(I32*)(data+0x854) = I32(p->at<float>(0x40)*300.0f);
    return true;
}

// @func 0x00432210
void sub_0432210(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    auto h = sub_07eaa60(p->at<U32>(0x14));
    if (!h.m_pRec || !h.m_id)
        return;
    Process* actor = h.m_pRec->m_pProcess;
    if (!actor || actor->field_8c!=h.m_id)
        return;
    sub_0a73a90((ProcessSnapshot*)actor->field_80);
    auto* type = sub_07dc960();
    U8* snapshot = (U8*)actor->field_80;
    if (!Unk_TypeRecordIsA(*(void**)(snapshot+8),type))
        snapshot = nullptr;
    // No null check between the cast and the type-record read at 0x43229d.
    if (!sub_0bebb00(*(Unk_TypeRecord**)(snapshot+8),0x8b7d6f1a))
        return;
    alignas(16) Unk_NetAttack info;
    Unk_InitBreakableInfo(&info,false);
    if (sub_0431fc0(p,&info,h.m_pRec,h.m_id))
        sub_003c800(&info,h.m_pRec,h.m_id);
    sub_003c7e0(&info);
}

// @func 0x00432370
void SendNetEventBreakableAttackProjectile(NdGameObject* obj, void* src)
{
    RECON_ASSERT(!sub_03f3780(g_15d5d40),"!g_netGameManager.IsHost()",BREAK_FILE,
                 "SendNetEventBreakableAttackProjectile",200);
    auto* p = Unk_AllocWorldEvent(0x50,16,true);
    NetEventBreakableAttackProjectile(p,Unk_WorldObjectId(obj),(Unk_NetAttack*)src);
    sub_03f7660(g_15d5d40,p);
    p->release();
    PopAllocator();
}

// NetEventBreakableAttackProjectileWithResults, type 41, vtable 0x14b4250.
// @func 0x00432460
void sub_0432460(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b4250, 41, true, true);
    __builtin_memset((U8*)p+0x14,0,0x30);
    p->at<U16>(0x44) = 0;
}

// @func 0x004324a0
void sub_04324a0(Unk_NetWorldEvent* p, U32 id, Unk_NetAttack* info, const U8* results)
{
    NetEventBreakableAttackProjectile(p,id,info);
    p->table = vt_14b4250+2;
    __builtin_memcpy((U8*)p+0x44,results,sizeof(Unk_BreakableSync));
    p->type = 41;
    p->flagC = true;
}

// @func 0x004324f0
void sub_04324f0(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    sub_0431e60(p,bs);
    sub_0431b70(&p->at<Unk_BreakableSync>(0x44),bs);
}

// @func 0x004325d0
void sub_04325d0(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    sub_0431ef0(p,bs);
    WriteBreakableSyncData(&p->at<Unk_BreakableSync>(0x44),bs);
}

// @func 0x00432600
void sub_0432600(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    auto* obj = sub_07eaa10(p->at<U32>(0x14));
    Process* actor = (Process*)obj;
    if (!actor || actor->field_30!=0x8b7d6f1a)
        return;
    alignas(16) Unk_NetAttack info;
    Unk_InitBreakableInfo(&info,false);
    if (sub_0431fc0(p,&info,actor->m_pHandle,actor->field_8c))
        Unk_SendBreakableResult(actor->m_pHandle,actor->field_8c,&info,&p->at<Unk_BreakableSync>(0x44));
    sub_003c7e0(&info);
}

// @func 0x004327a0
void SendNetEventBreakableAttackProjectileWithResults(NdGameObject* obj, void* src, U8* results)
{
    RECON_ASSERT(sub_03f3780(g_15d5d40),"g_netGameManager.IsHost()",BREAK_FILE,
                 "SendNetEventBreakableAttackProjectileWithResults",261);
    auto* p = Unk_AllocWorldEvent(0x90,16,true);
    sub_04324a0(p,Unk_WorldObjectId(obj),(Unk_NetAttack*)src,results);
    sub_03f6e70(g_15d5d40,p);
    p->release();
    PopAllocator();
}

// NetEventBreakableAttackExplosion, type 42, vtable 0x14b42a8.
// @func 0x004328d0
void sub_04328d0(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b42a8, 42, true, false);
    p->at<U32>(0x14) = p->at<U32>(0x18) = 0;
    p->at<Unk_Vec4>(0x20).m = (__m128){0,0,0,0};
    p->at<U32>(0x30) = 0;
    p->at<Unk_Vec4>(0x40).m = (__m128){0,0,0,0};
    p->at<float>(0x50) = 0;
}

// @func 0x00432920
void sub_0432920(Unk_NetWorldEvent* p, U32 id, Unk_NetAttack* info)
{
    p->init(vt_14b42a8, 42, true, false);
    U8* data = (U8*)info;
    p->at<U32>(0x14) = id;
    p->at<U32>(0x18) = 0;
    p->at<Unk_Vec4>(0x20).m = (__m128){0,0,0,0};
    p->at<U32>(0x30) = 0;
    p->at<Unk_Vec4>(0x40).m = (__m128){0,0,0,0};
    p->at<U32>(0x18) = *(U32*)(data+0x87c);
    p->at<float>(0x50) = float(*(I32*)(data+0x854))/300.0f;
    p->at<Unk_Vec4>(0x20) = ((BoundFrame*)(data+0x890))->GetLocatorWs().m_pos;
    U32& count = *(U32*)(data+0xb4);
    RECON_ASSERT(count<=1,"pAttackInfo->m_damageInfo.m_numPoints <= SimpleBreakable::kMaxNetDamagePoints",
                 BREAK_FILE,"NetEventBreakableAttackExplosion",298);
    p->at<U32>(0x30) = count;
    for (U32 i=0; i<count; ++i)
        p->at<Unk_Vec4>(0x40+i*16) = *(Unk_Vec4*)(data+0xc0+i*0x50);
}

// @func 0x00432a30
void sub_0432a30(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bff9c0(&p->at<U32>(0x14));
    bs->sub_0c00d50(&p->at<U32>(0x18));
    bs->sub_0c00b40(&p->at<Unk_Vec4>(0x20));
    p->at<U32>(0x30) = bs->sub_0bfe560(3);
    // Q14: Index the event array using the full element stride.
    for (U32 i=0; i<p->at<U32>(0x30); ++i)
        bs->sub_0c00b40(reinterpret_cast<Unk_Vec4*>(reinterpret_cast<U8*>(p) + i * sizeof(Unk_Vec4) + 0x40));
    bs->sub_0bffa00(&p->at<float>(0x50));
}

// @func 0x00432ac0
void sub_0432ac0(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bfeb40(p->at<U32>(0x14));
    bs->sub_0c00d40(p->at<U32>(0x18));
    bs->sub_0c00250(p->at<Unk_Vec4>(0x20));
    RECON_ASSERT(p->at<U32>(0x30)<8,"(m_numDamagePoints & (~0U << 3)) == 0",BREAK_FILE,"Write",328);
    bs->sub_0bfe4b0(p->at<U32>(0x30),3,true);
    for (U32 i=0; i<p->at<U32>(0x30); ++i)
        bs->sub_0c00250(p->at<Unk_Vec4>(0x40+i*16));
    bs->sub_0bff020(p->at<float>(0x50));
}

// @func 0x00432b90
bool sub_0432b90(Unk_NetWorldEvent* p, Unk_NetAttack* info, NdGameObject* obj)
{
    info->m_attackerRec = nullptr;
    info->m_attackerId = 0;
    auto* config = (const U8*)LookupPointer(p->at<U32>(0x18));
    if (!config)
        return false;
    U8* data = (U8*)info;
    *(U32*)(data+0x87c) = p->at<U32>(0x18);
    Locator loc(p->at<Unk_Vec4>(0x20).m,(__m128){0,0,0,1});
    Unk_Binding binding;
    *(BoundFrame*)(data+0x890) = BoundFrame(loc,binding);
    *(U32*)(data+0x8f0) = 1;
    *(U32*)(data+0x86c) = *(const U32*)(config+0x124);
    *(U32*)(data+0x900) = *(const U32*)(config+0x128);
    *(U32*)(data+0x904) = *(const U32*)(config+0x12c);
    *(I32*)(data+0x854) = I32(p->at<float>(0x50)*300.0f);
    info->field_878 &= ~4;
    auto* body = (RigidBody*)sub_02b98c0(obj);
    if (!body)
        return false;
    *(U32*)(data+0xb4) = p->at<U32>(0x30);
    for (U32 i=0; i<p->at<U32>(0x30); ++i) {
        U8* dst = data+0xc0+0x50*i;
        auto& point = p->at<Unk_Vec4>(0x40+16*i);
        *(Unk_Vec4*)dst = point;
        __m128 delta = point.m - p->at<Unk_Vec4>(0x20).m;
        ((Unk_Vec4*)(dst+0x10))->m = UnkV_NormalizeOr(delta,UnkV_Dot3(delta,delta),_mm_setzero_ps());
        RigidBodyHandle h;
        sub_0a6dec0(&h,body);
        Unk_BreakableBodyPoint(dst,h,body);
    }
    *(I32*)(data+0x854) = I32(p->at<float>(0x50)*300.0f);
    return true;
}

// @func 0x00432dd0
void sub_0432dd0(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    auto* obj = sub_07eaa10(p->at<U32>(0x14));
    Process* actor = (Process*)obj;
    if (!actor || actor->field_30!=0x8b7d6f1a)
        return;
    alignas(16) Unk_NetAttack info;
    Unk_InitBreakableInfo(&info,true);
    if (sub_0432b90(p,&info,obj))
        sub_003c800(&info,actor->m_pHandle,actor->field_8c);
    sub_003c7e0(&info);
}

// @func 0x00432ec0
void sub_0432ec0(NdGameObject* obj, void* src)
{
    RECON_ASSERT(!sub_03f3780(g_15d5d40),"!g_netGameManager.IsHost()",BREAK_FILE,
                 "SendNetEventBreakableAttackExplosion",401);
    auto* p = Unk_AllocWorldEvent(0x60,16,true);
    sub_0432920(p,Unk_WorldObjectId(obj),(Unk_NetAttack*)src);
    sub_03f7660(g_15d5d40,p);
    p->release();
    PopAllocator();
}

// NetEventBreakableAttackExplosionWithResults, type 43, vtable 0x14b4300.
// @func 0x004330b0
void sub_04330b0(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b4300, 43, true, true);
    p->at<U32>(0x14) = p->at<U32>(0x18) = 0;
    p->at<Unk_Vec4>(0x20).m = (__m128){0,0,0,0};
    p->at<U32>(0x30) = 0;
    p->at<Unk_Vec4>(0x40).m = (__m128){0,0,0,0};
    p->at<float>(0x50) = 0;
    p->at<U16>(0x54) = 0;
}

// @func 0x00433110
void sub_0433110(Unk_NetWorldEvent* p, U32 id, Unk_NetAttack* info, const U8* results)
{
    sub_0432920(p,id,info);
    p->table = vt_14b4300+2;
    __builtin_memcpy((U8*)p+0x54,results,sizeof(Unk_BreakableSync));
    p->type = 43;
    p->flagC = true;
}

// @func 0x00433270
void sub_0433270(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    sub_0432a30(p,bs);
    sub_0431b70(&p->at<Unk_BreakableSync>(0x54),bs);
}

// @func 0x00433350
void sub_0433350(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    sub_0432ac0(p,bs);
    WriteBreakableSyncData(&p->at<Unk_BreakableSync>(0x54),bs);
}

// @func 0x00433380
void sub_0433380(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    auto* obj = sub_07eaa10(p->at<U32>(0x14));
    Process* actor = (Process*)obj;
    if (!actor || actor->field_30!=0x8b7d6f1a)
        return;
    alignas(16) Unk_NetAttack info;
    Unk_InitBreakableInfo(&info,true);
    if (sub_0432b90(p,&info,obj))
        Unk_SendBreakableResult(actor->m_pHandle,actor->field_8c,&info,&p->at<Unk_BreakableSync>(0x54));
    sub_003c7e0(&info);
}

// @func 0x00433510
void SendNetEventBreakableAttackExplosionWithResults(NdGameObject* obj, void* src, U8* results)
{
    RECON_ASSERT(sub_03f3780(g_15d5d40),"g_netGameManager.IsHost()",BREAK_FILE,
                 "SendNetEventBreakableAttackExplosionWithResults",462);
    auto* p = Unk_AllocWorldEvent(0xa0,16,true);
    sub_0433110(p,Unk_WorldObjectId(obj),(Unk_NetAttack*)src,results);
    sub_03f6e70(g_15d5d40,p);
    p->release();
    PopAllocator();
}

// NetEventSyncBreakable, type 70, vtable 0x14b4358.
// @func 0x00433610
void sub_0433610(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b4358, 70, true, false);
    p->at<U16>(0x18) = 0;
}

// @func 0x00433640
void sub_0433640(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0c00d50(&p->at<U32>(0x14));
    sub_0431b70(&p->at<Unk_BreakableSync>(0x18),bs);
}

// @func 0x004336c0
void sub_04336c0(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0c00d40(p->at<U32>(0x14));
    WriteBreakableSyncData(&p->at<Unk_BreakableSync>(0x18),bs);
}

// @func 0x004336f0
void sub_04336f0(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    Unk_LogWorldEvent(1);
    auto* actor = sub_0a7a3d0(&g_1769bb0,p->at<U32>(0x14));
    if (actor && actor->field_30==0x8b7d6f1a)
        Unk_SendBreakableResult(actor->m_pHandle,actor->field_8c,nullptr,&p->at<Unk_BreakableSync>(0x18));
}

// @func 0x004337e0
void sub_04337e0(Unk_NetWorldEvent* p, NdGameObject* obj)
{
    p->at<U32>(0x14) = Unk_WorldObjectId(obj);
    sub_0431ca0(&p->at<Unk_BreakableSync>(0x18),obj);
}

// @func 0x00433820
void sub_0433820(U32 member, NdGameObject* obj)
{
    Unk_LogWorldEvent(1);
    auto* p = Unk_AllocWorldEvent(0x60,16,true);
    sub_0433610(p);
    sub_04337e0(p,obj);
    sub_03f72e0(g_15d5d40,p,member);
    p->release();
    PopAllocator();
}

// @func 0x00433930
void sub_0433930(U32 member)
{
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_c0,sub_0433950,(void*)(uintptr_t)member);
}

// @func 0x00433950
bool sub_0433950(Process* actor, void* member)
{
    if (actor->field_30==0x8b7d6f1a && sub_02bb530((NdGameObject*)actor))
        sub_0433820((U32)(uintptr_t)member,(NdGameObject*)actor);
    return true;
}

// @func 0x00433990
void sub_0433990(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventBreakableAttackProjectile
}

// @func 0x004339a0
void sub_04339a0(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}

// @func 0x004339b0
void sub_04339b0(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventBreakableAttackProjectileWithResults
}

// @func 0x004339c0
void sub_04339c0(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}

// @func 0x004339d0
void sub_04339d0(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventBreakableAttackExplosion
}

// @func 0x004339e0
void sub_04339e0(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}

// @func 0x004339f0
void sub_04339f0(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventBreakableAttackExplosionWithResults
}

// @func 0x00433a00
void sub_0433a00(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}

// @func 0x00433a10
void sub_0433a10(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventSyncBreakable
}

// @func 0x00433a20
void sub_0433a20(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}
