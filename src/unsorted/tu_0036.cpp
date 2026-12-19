// TU 36. Attack event 0x539335e. The immediate and queued paths
// share the same tracker, faction and buff checks [V 0x3c800 and 0x3d290].
#include "unk/game-object.h"
#include "unk/game-net.h"
#include "unk/ndlib-util.h"
#include "unk/render.h"
#include "unk/text.h"
#include "unk/corelib-memory.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
const void* LookupPointer(U32);
inline void* operator new(size_t,void* p) noexcept {return p;}
extern void* const g_1476278[];
extern U8 g_15e19e0[];
void* sub_07be670(Process*);
Unk_TypeRecord* sub_07c27b0();
void* sub_07dc960();
bool sub_0bebb00(const Unk_TypeRecord*,U32);
void sub_0becb40(void**,void*);
using Tracker36=Unk_NetPlayerTracker;
using Handle36=Unk_ProcessHandle;
bool sub_0389de0(Tracker36*,Handle36);
void* sub_03898a0(Tracker36*,U32,I32*);
void* sub_0382460(Tracker36*,I32);
const char* sub_038ae20(Tracker36*,Tracker36*);
void sub_0438ab0(Handle36,Handle36,Unk_ProcessFrames);
struct Unk_GameHud;
bool sub_0612d50(Unk_GameHud*,I32,void*,void*,I32,const I32*);
template<class T> static T& at(void* p,int n) {return *(T*)((U8*)p+n);}
static void init36(Unk_NetAttack* a,I32 kind)
{
    at<void* const*>(a,0)=g_1476278+2;
    a->m_attackerRec=nullptr;
    a->m_attackerId=0;
    at<U32>(a,0x20)=0;
    new((U8*)a+0x30) BoundFrame;
    at<U32>(a,0x90)=0;
    at<U8>(a,0x9c)&=~3;
    __builtin_memset((U8*)a+0x94,0,8);
    a->m_sourceWeaponId=0;
    a->m_kind=kind;
    a->m_damage=0;
    at<U32>(a,0xb4)=0;
    for (int i=0xc0;i<0x840;i+=0x50) {
        __builtin_memset((U8*)a+i,0,0x3c);
        __builtin_memset((U8*)a+i+0x40,0,12);
    }
    a->field_840=0;
    __builtin_memset((U8*)a+0x850,0,0x13);
    at<U32>(a,0x864)=0;
    at<U16>(a,0x868)=0;
    at<U32>(a,0x86c)=0;
    at<float>(a,0x870)=1;
    at<float>(a,0x874)=.01f;
    a->field_878=(a->field_878&0xc1)|6;
    if (Unk_NetIsNetGame()) at<U32>(a,0x854)=at<U32>(g_156a480,0x250);
}

// @func 0x0003bec0
void sub_003bec0(Unk_NetAttack* a) { init36(a,8); }

// @func 0x0003c350
void sub_003c350(Unk_NetAttack* a,I32 kind) { init36(a,kind); }

// @func 0x0003c7e0
void sub_003c7e0(Unk_NetAttack*) {}

// @func 0x0003c7f0
void sub_003c7f0(Unk_NetAttack* a) { operator delete(a); }
static Handle36 handle36(Process* p)
{
    return {p?p->m_pHandle:nullptr,p?p->field_8c:0};
}
static Process* resolve36(Handle36 h)
{
    return Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);
}
static ProcessSnapshot* snapshot36(Handle36 h,bool player)
{
    auto p=resolve36(h);
    if (!p || !p->field_80 || !sub_0a73a90((ProcessSnapshot*)p->field_80)) return nullptr;
    auto type=player?sub_07c27b0():sub_07dc960();
    auto s=(ProcessSnapshot*)p->field_80;
    return Unk_TypeRecordIsA(s->m_pTypeRecord,type)?s:nullptr;
}
static bool tracked36(Handle36 h)
{
    bool found=false;
    for (U32 i=0;i<8;++i) found|=sub_0389de0(sub_03ec900(g_15d5d40,i),h);
    return found;
}
static void notify36(Tracker36* victim,Tracker36* source)
{
    I32 index=-1;
    auto buff=sub_03898a0(victim,0xb077386f,&index);
    if (!buff || index<0) return;
    auto item=sub_0382460(victim,index);
    if (!source || !item || !(*(bool(***)(Tracker36*))source)[3](source) || !victim) return;
    auto name=sub_038ae20(source,victim);
    auto label=sub_0be50f0(&g_1a89460,at<U32>(item,4));
    char text[128];
    sub_0be51e0(&g_1a89460,text,128,0x601e3e06,name,label,nullptr);
    auto icon=sub_0af6800((U8*)buff+24);
    I32 time=1200;
    sub_0612d50((Unk_GameHud*)g_15ff120,10,text,&icon,-1,&time);
}
static void trackers36(Unk_NetAttack* a,Handle36 target,const float* settings)
{
    Handle36 source{a->m_attackerRec,a->m_attackerId};
    auto victim=snapshot36(target,true);
    auto attacker=snapshot36(source,false);
    bool tracked=tracked36(target);
    if (!resolve36(target) || !resolve36(source) || (at<U8>(victim,0x129)&6)) return;
    if (!g_1645f10.sub_07ce550(at<U8>(victim,0x100),at<U8>(attacker,0x100))) return;
    if (!g_151dbf8.sub_038d380(0x7d9a38cd,source,nullptr) || !a->m_damage) return;
    auto dst=at<Tracker36*>(victim,0x120);
    auto src=at<Tracker36*>(attacker,0x120);
    if (g_151dbf8.sub_038d380(0xb077386f,target,nullptr)) {
        notify36(dst,src);
        return;
    }
    auto owner=resolve36(source);
    if (!owner || !Unk_TypeRecordIsA(owner->field_38,&g_15e19e0)) return;
    Unk_ProcessFrames duration;
    duration.m_value=I32(*settings*300);
    duration.m_value+=I32(g_151dbf8.sub_038d490(0xd4bfae76,source,0,nullptr)*300);
    if (!tracked) sub_0438ab0(source,target,duration);
    auto center=at<BoundFrame>(victim,0x60).GetLocatorWs().m_pos;
    float radius=g_151dbf8.sub_038d490(0x8fd1072c,source,0,nullptr);
    if (!(radius>__FLT_MIN__)) return;
    U8 faction=at<U8>(attacker,0x100);
    for (int i=0;i<8;++i) {
        auto t=sub_03ec900(g_15d5d40,i);
        if (!t) continue;
        Handle36 other=at<Handle36>(t,8);
        if (!resolve36(other)) continue;
        auto snap=snapshot36(other,true);
        if (other.m_pRec==target.m_pRec && other.m_id==target.m_id) continue;
        if ((at<U8>(snap,0x129)&6) || !g_1645f10.sub_07ce550(at<U8>(snap,0x100),faction)) continue;
        auto pos=at<BoundFrame>(snap,0x60).GetLocatorWs().m_pos;
        if (!sub_06e0110(center,pos,Unk_Vec4(_mm_set1_ps(radius)))) continue;
        if (!g_151dbf8.sub_038d380(0xb077386f,other,nullptr) && !tracked36(other))
            sub_0438ab0(source,other,duration);
    }
}
static Handle36 sender36(Unk_NetAttack* a)
{
    Handle36 h{a->m_attackerRec,a->m_attackerId};
    return resolve36(h)?h:handle36(GetContextProcess());
}

// @func 0x0003c800
void sub_003c800(Unk_NetAttack* a,Unk_ProcessHandleRec* rec,U32 id)
{
    auto target=Unk_ProcessHandle{rec,id};
    if (Unk_NetIsNetGame()) {
        auto p=resolve36(target);
        if (p && sub_0bebb00((Unk_TypeRecord*)p->field_38,0x32f2d823))
            trackers36(a,target,(const float*)LookupPointer(0x7d957133));
    }
    auto sender=sender36(a);
    Unk_BoxedValue args[4]{};
    args[0].m_type=16;
    sub_0becb40((void**)args,a);
    sub_0a72150(sender.m_pRec,sender.m_id,&g_176fe00,0x539335e,rec,id,args,args+1,args+2,args+3);
}

// @func 0x0003d290
U8 sub_003d290(Unk_NetAttack* a,NdGameObject* p)
{
    if (Unk_NetIsNetGame() && sub_0bebb00((Unk_TypeRecord*)p->field_38,0x32f2d823)) {
        auto settings=(const float*)LookupPointer(0x7d957133);
        trackers36(a,handle36((Process*)sub_07be670(p)),settings);
    }
    auto sender=sender36(a);
    Unk_Event event;
    sub_00134e0(&event,0x539335e,sender.m_pRec,sender.m_id);
    Unk_BoxedValue value;
    value.m_type=16;
    sub_0becb40((void**)&value,a);
    RECON_ASSERT(event.m_numParams<64,"m_numParams < kMaxFixedParams",
                 "../../shared/src\\ndlib/process/event.h","PushParam",184);
    event.m_params[event.m_numParams++]=value;
    sub_0a72050(&event,p,false);
    U8 response=U8(event.m_response.m_value);
    sub_0a72680(&event);
    return response;
}

// @func 0x0003dd70
Unk_NetAttack* sub_003dd70(Unk_Event* ev)
{
    return ev->m_numParams>0?(Unk_NetAttack*)((const BoxedValue*)ev->m_params)->GetPointer():nullptr;
}

// @func 0x0003dd90
Unk_NetAttack* sub_003dd90(const Unk_Event* ev)
{
    return ev->m_numParams>0?(Unk_NetAttack*)((const BoxedValue*)ev->m_params)->GetPointer():nullptr;
}

// @func 0x0003ddb0
const char* sub_003ddb0(U8 direction)
{
    static const char* const names[]={"Generic","Left","Right","Up","Down"};
    return direction<5?names[direction]:"Unknown";
}
