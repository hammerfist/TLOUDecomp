// TU 451, net8. CUSA00552. Signatures and anonymous command layouts inferred.
#pragma once
#include "unk/game-net.h"
#include "unk/game-ai.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/startup.h"
#include "unk/ndlib-util.h"
#include "unk/assert.h"
#include "unk/msg.h"
#include "unk/corelib-memory.h"
#include "unk/anim-layer.h"
#include "unk/render.h"
#include <string.h>
inline void* operator new(size_t,void* p) { return p; }
void sub_03f6e80(void*,void*,U32);
void sub_0407e30(Unk_NetAnimState*,Character*);
U32 sub_03d7420(Process*);
void sub_0becb40(void**,void*);
U32 sub_0237800(Process*);
Process* sub_03aded0(Process*);
U32 sub_0c6f800();
extern U32 g_15df2f0,g_15df2f4;

U32 FillAnimCmdBitStream(Unk_NetEventCharMove*,Unk_BitStream*,Process*,U8* const*,U32,I32);
void sub_04257e0(Unk_NetEventCharMove_d*,Unk_NetPlayerTracker*);
U32 sub_0425b60(Unk_NetEventCharMove_d*,Character*);
void sub_0425f30(Character*,U32);
U32 sub_04266b0(Unk_NetEventCharMove_e*,Character*);
void sub_0426af0(Character*,U32);

namespace Unk_Event451 {
template<class T> inline T& at(void* p,size_t offset)
{
    return *(T*)((U8*)p+offset);
}
template<class R,class... T> inline R invoke(void* p,size_t offset,T... args)
{
    return at<R(*)(void*,T...)>(at<void*>(p,0),offset)(p,args...);
}
inline float now() { return g_156a480->field_250/300.0f; }
inline void log()
{
    sub_0c84ff0(0x16,1);
    sub_0c84ff0(0x16,0);
}
inline Process* resolve(Unk_NetPlayerTracker* t)
{
    return Unk_ProcessFromHandle(t->field_08,t->field_10);
}
inline U32& config(Process* obj,I32 line)
{
    RECON_ASSERT(at<void*>(obj,0xf30),"m_pConfiguration",".\\game/ai/agent/npc.h",
                 "GetConfiguration",line);
    return *at<U32*>(obj,0xf30);
}
inline Unk_BoxedValue message(Process* obj,U32 id,Unk_BoxedValue arg={})
{
    Unk_BoxedValue result,rest[3] = {};
    sub_0a71ca0(&result,nullptr,0,id,obj ? obj->m_pHandle : nullptr,obj ? obj->field_8c : 0,
                &arg,rest,rest+1,rest+2);
    return result;
}
template<class T> inline void snapshot(Unk_NetSnapshot& s,T* e)
{
    s.field_00 = (e->m_numBits+7)>>3;
    s.field_10 = (U64)e->m_data;
    at<float>(&s,8) = e->m_time;
    s.field_31c.m_flags = e->field_18;
    s.m_mode = e->field_20;
    memcpy(s.pad_3c8,&e->field_4c,16);
    if (e->field_20-1<=2) {
        s.m_dir = e->field_30;
        s.field_3b4 = e->field_2c;
    }
}
inline void deliver(Unk_NetSnapshot& s,Process* obj,float time)
{
    if (__builtin_fabsf(now()-time)>10.0f) log();
    Unk_BoxedValue value;
    value.m_type = 9;
    sub_0becb40((void**)&value.m_value,&s);
    message(obj,0x3b4cacd2,value);
}
inline void playerMove(Unk_NetEventCharMove_d* e,Process* obj,bool full)
{
    Unk_NetSnapshot s;
    snapshot(s,e);
    if (full) s.field_3c0 = e->field_24;
    s.field_3d8 = e->field_374;
    memcpy(&s.field_3e0,&e->field_260,0x5c);
    memcpy((U8*)&s.field_3e0+0x60,(U8*)&e->field_260+0x60,0x2c);
    if (full) {
        s.field_470 = e->field_360;
        s.field_480 = e->field_350;
    }
    at<float>(&s,0x490) = e->field_378;
    if (e->field_20-11<=1) s.m_frame.Get() = e->field_2f0.Get();
    deliver(s,obj,e->m_time);
}
inline void updateTracker(Unk_NetPlayerTracker* t,Unk_NetEventCharMove_d* e)
{
    if (t && e->m_flag0) {
        at<float>(t,0x4c0) = e->field_44;
        at<I32>(t,0x268) = e->field_370;
        at<float>(t,0x4c4) = e->field_48;
    }
}
inline void updateFlags(Process* obj,Unk_NetEventCharMove* e,U8 mask)
{
    auto& flags = at<U8>(obj,0x480);
    flags = (flags&~mask) | (at<U8>(e,0x40)&mask);
}
template<class T> inline T* create()
{
    Unk_AllocContext ctx = {0x14};
    PushAllocator(&ctx,"",0,"");
    return new (::operator new(sizeof(T),&ctx,16)) T;
}
inline void release(Unk_NetEventCharMove* event)
{
    if (!--event->m_refCount) {
        sub_0c7cfe0("",0,"");
        Unk_AllocContext ctx = {0x14};
        sub_0c7e290(&ctx);
        invoke<void>(event,8);
    }
    PopAllocator();
}
}
#include "unk/camera.h"
#define MOVE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-event/net-event-character-move.cpp"
#define MOVE_FILL "FillAnimCmdBitStream"
void* sub_07dcc00(Process*);
void sub_09fb140(void*,void*,void*,U32);
void sub_09df180(void*);
bool LookupArtGroupAndIndex(U32*,I32*,U32,const void*,U8* const*);
I32 sub_0a5c980(void*,U32);
Unk_Binding sub_07e5570(NdGameObject*);
extern U8* const g_1512a10;
namespace Unk_Event451 {
struct CommandList {
    U32* data;
    U32 capacity;
    U32 used;
    U32 field_10;
    void* field_18;
};
inline void trace()
{
    if (g_151f734[0x23]) log();
}
inline bool fullIds()
{
    return g_151f734[0xb7] && !at<U8>(g_156a488,0x2e3d);
}
inline bool included(U32 id)
{
    switch (id) {
    case 0x9352ee46: case 0xc5483e85: case 0xe2b990b9:
    case 0x2a34fd91: case 0x41fc9ada: case 0x7339d08c: case 0x7668dbb7:
        return true;
    default:
        return false;
    }
}
inline void bits(Unk_BitStream* stream,U32 value,I32 width)
{
    stream->sub_0bfe4b0(value,width,true);
}
inline void special(Unk_BitStream* stream,U32 kind)
{
    bits(stream,3,2);
    bits(stream,kind,3);
}
inline void writeGroup(Unk_BitStream* stream,U32 id)
{
    bits(stream,id<7 ? id : 7,3);
    if (id>=7) stream->sub_0bfeb40(id);
}
inline void* resolveAnim(void* p)
{
    return sub_09b9e20((Unk_9f99e0_Entry*)p);
}
inline U16 frames(void* anim)
{
    return at<U16>(at<void*>(anim,0x28),0x22);
}
inline void* animTable(void* group)
{
    return at<void*>(at<void*>(group,0x30),0x10);
}
inline void writePhase(Unk_BitStream* stream,U32* cmd)
{
    auto* entry = at<void*>(cmd,4);
    auto* anim = resolveAnim(entry);
    float phase;
    if (anim) {
        float length = float(frames(anim))-1;
        phase = sub_09b9d70(entry)*length;
    } else {
        anim = entry;
        phase = at<float>(cmd,16);
    }
    U32 count = frames(anim);
    U32 width = fullIds() || count>64 ? 16 : count>8 ? 8 : 4;
    bits(stream,U16(phase*float((1u<<width)-1)/(float(count)-1)),width);
}
inline Locator relativeLocator(Locator& parent,Locator& loc)
{
    __m128 q = parent.m_rot.m;
    __m128 v = _mm_sub_ps(loc.m_pos.m,parent.m_pos.m);
    auto cycle = [](__m128 v) { return _mm_permute_ps(v,9); };
    __m128 t = _mm_sub_ps(_mm_mul_ps(v,cycle(q)),_mm_mul_ps(q,cycle(v)));
    __m128 a = cycle(t);
    __m128 b = cycle(_mm_sub_ps(cycle(_mm_mul_ps(q,t)),_mm_mul_ps(q,cycle(a))));
    __m128 delta = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(q,0xff),a),b);
    __m128 pos = _mm_add_ps(v,_mm_add_ps(delta,delta));
    __m128 p = loc.m_rot.m;
    q = _mm_xor_ps(q,_mm_setr_ps(-0.0f,-0.0f,-0.0f,0));
    __m128 neg = _mm_sub_ps(_mm_setzero_ps(),q);
    __m128 x = _mm_shuffle_ps(q,neg,0x1b);
    __m128 y = _mm_permute_ps(_mm_blend_ps(neg,q,9),0x4e);
    __m128 z = _mm_permute_ps(_mm_blend_ps(neg,q,10),0xb1);
    __m128 rot = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(p,0xff),q),_mm_setzero_ps());
    rot = _mm_add_ps(rot,_mm_mul_ps(_mm_permute_ps(p,0),x));
    rot = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(p,0x55),y),rot);
    rot = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(p,0xaa),z),rot);
    return Locator(pos,rot);
}
inline void writeCamera(Unk_BitStream* stream,Process* obj)
{
    auto* player = sub_049c990(obj);
    RECON_ASSERT(player,"pPlayer",MOVE_FILE,MOVE_FILL,0x110);
    auto& screen = at<U32>(player,0x27d4);
    auto loc = sub_074a020(screen);
    BoundFrame camera(loc,sub_07e5570((NdGameObject*)player));
    sub_037cdc0(stream,&camera);
    stream->sub_0bfe770(U8(I32(at<float>(&g_172db10[screen],0x30))));
    stream->sub_0c00250(invoke<Locator>(player,0x258,0x3a83fc57u).m_pos);
    auto* provider = at<void*>(player,0x10a8);
    Unk_Vec4 vector;
    at<void(*)(Unk_Vec4*,void*)>(at<void*>(provider,0),0xd8)(&vector,provider);
    stream->sub_0c00c40(vector);
    auto hud = [&](U8* base) { return (Unk_NdHud*)(base+screen*0x5f0); };
    if (hud(g_1512a10)->sub_0af4690(8) || hud(g_1512a10)->sub_0af4690(0x20)) {
        stream->sub_0bfe6b0(true);
        stream->sub_0bfe6b0(hud(g_15ff120)->sub_0af4690(0x20));
        auto* state = at<void*>(g_15ff120,0x568);
        // The immediate at 0x423b57 is 0x40 even though the value operand is a dword.
        bits(stream,at<U32>(state,4),64);
        bits(stream,U32(at<float>(state,8)*100.0f),7);
        bits(stream,U32(at<float>(state,16)*100.0f),7);
        stream->sub_0bfe9f0(I16(at<float>(state,12)*255.0f));
    } else {
        stream->sub_0bfe6b0(false);
    }
}
}
