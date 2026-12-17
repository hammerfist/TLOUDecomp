#include "unk/ailib.h"
// TU 25. Timed event dispatch [I]. Table offsets from 0x32620 and 0x326e0.
#include "unk/game-player.h"
#include "unk/game-net.h"
#include "unk/bound-frame.h"
#include "unk/ndlib-io.h"
#include "unk/corelib-memory.h"
#include "unk/msg.h"
#include "unk/assert.h"

inline void* operator new(size_t,void* p) noexcept { return p; }
extern void* const g_1474c68[], *const g_1474c88[], *const g_1474ce8[], *const g_1474cc0[], *const g_1476278[];
struct Unk_325d0 { void* const* table; I32 stamp; };
struct Unk_326e0List { U32 count,capacity; void** entries; };
struct Unk_CloudList;
Unk_CloudList* sub_06c7bd0();
bool sub_06c7d90(Unk_CloudList*,const Unk_Vec4*,float*);
bool sub_03eb190();
Unk_TypeRecord* sub_07c27b0();
void sub_004a970(Unk_1569520*,const Unk_Vec4*,Unk_326e0List*);
bool sub_0049eb0(void*,const Unk_Vec4*);
void* LookupPointerOrDefault(U32,void*);
template<class T> static T& at(void* p,int n) {return *(T*)((U8*)p+n);}
template<class R,class...A> static R slot(void*p,int off,A...a)
{
    return at<R(*)(void*,A...)>(*(void**)p,off)(p,a...);
}

// @func 0x000325d0
void sub_00325d0(Unk_325d0* p)
{
    p->table=g_1474c68+2;
    p->stamp=0;
}

// @func 0x000325f0
bool sub_00325f0(Unk_325d0* p)
{
    // !(x > 0): the original branch is also taken for an unordered compare (jbe).
    return !(p->stamp/300.f>0) || sub_0a750e0(&p->stamp);
}

// @func 0x00032620
void sub_0032620(Unk_325d0* p,Unk_ProcessHandle h)
{
    if (sub_00325f0(p) && slot<bool>(p,0,h)) {
        float seconds=slot<float>(p,8,h);
        sub_0a75080(&p->stamp,float(I32(seconds*300.f))/300.f);
    }
}

// @func 0x000326c0
void sub_00326c0(Unk_325d0* p,const I32* ticks)
{
    sub_0a75080(&p->stamp,*ticks/300.f);
}

// @func 0x000326e0
bool sub_00326e0(Unk_325d0* p,Unk_ProcessHandle h)
{
    auto target=Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);
    if (!target) return false;
    ProcessSnapshot* snap=nullptr;
    if (target->field_80 && sub_0a73a90((ProcessSnapshot*)target->field_80)) {
        auto type=sub_07c27b0();
        auto current=(ProcessSnapshot*)target->field_80;
        if (Unk_TypeRecordIsA(current->m_pTypeRecord,type)) snap=current;
    }
    auto frame=(BoundFrame*)((U8*)snap+0x60);
    float value=0;
    auto list=sub_06c7bd0();
    Unk_Vec4 pos=frame->GetLocatorWs().m_pos;
    bool result=false;
    if (sub_06c7d90(list,&pos,&value)) {
        alignas(16) U8 raw[0x880];
        auto a=(Unk_NetAttack*)raw;
        sub_003c350(a,4);
        *(void*const**)raw=g_1474c88+2;
        a->m_damage=U32(I64(slot<float>(p,8,h)*value));
        sub_003c800(a,h.m_pRec,h.m_id);
        sub_003c7e0(a);
        result=true;
    }
    auto center=frame->GetLocatorWs().m_pos;
    center.m=_mm_blend_ps(center.m,_mm_set1_ps(.5f),8);
    ScopedTempAllocator temp("",0,"");
    Unk_326e0List hits{0,16,(void**)operator new[](128)};
    sub_004a970(sub_004abc0(),&center,&hits);
    for (U32 i=0;i<hits.count;++i) {
        auto item=hits.entries[i];
        if (!sub_0049eb0(item,&center)) continue;
        auto settings=(float*)LookupPointerOrDefault(sub_03eb190()?0xb50dfc02:0xedc5fd86,nullptr);
        if (!settings) continue;
        alignas(16) U8 raw[0x880];
        auto a=(Unk_NetAttack*)raw;
        sub_003c350(a,5);
        *(void*const**)raw=g_1474ce8+2;
        a->m_sourceWeaponId=0xb2a7bceb;
        auto attacker=Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(item,0x70),at<U32>(item,0x78));
        a->m_attackerRec=attacker?attacker->m_pHandle:nullptr;
        a->m_attackerId=attacker?attacker->field_8c:0;
        at<U32>(a,0x850)=at<U32>(item,0x80);
        float magnitude=*settings;
        a->m_damage=U32(I64(magnitude*slot<float>(p,8,h)));
        sub_003c800(a,h.m_pRec,h.m_id);
        sub_003c7e0(a);
        result=true;
        break;
    }
    return result;
}

// @func 0x00032aa0
void sub_0032aa0(Unk_NetAttack* a) { sub_003c7e0(a); }

// @func 0x00032ab0
void sub_0032ab0(Unk_NetAttack* a) { sub_003c7e0(a); }

// @func 0x00032ac0
float sub_0032ac0() { return .25f; }

// @func 0x00032ad0
void sub_0032ad0(Unk_NetAttack* a) { sub_003c7e0(a); operator delete(a); }
void sub_0032b70(void*,const void*);

// @func 0x00032af0
void* sub_0032af0(const void* a)
{
    void* copy=operator new(0x880);
    sub_0032b70(copy,a);
    return copy;
}

// @func 0x00032b20
U32 sub_0032b20() { return 0; }

// @func 0x00032b30
U32 sub_0032b30()
{
    RECON_ASSERT(false,"0",".\\game/event-attack.h","GetBloodEffectByIndex",149);
    return 0;
}

// @func 0x00032b70
void sub_0032b70(void* dst,const void* source)
{
    auto d=(U8*)dst;
    auto s=(const U8*)source;
    *(void*const**)d=g_1474cc0+2;
    __builtin_memcpy(d+8,s+8,16);
    *(void*const**)d=g_1476278+2;
    __builtin_memcpy(d+0x20,s+0x20,4);
    new(d+0x30) BoundFrame(*(const BoundFrame*)(s+0x30));
    __builtin_memcpy(d+0x90,s+0x90,4);
    d[0x9c]=(d[0x9c]&~3)|(s[0x9c]&3);
    __builtin_memcpy(d+0x94,s+0x94,8);
    __builtin_memcpy(d+0xa0,s+0xa0,8);
    __builtin_memcpy(d+0xb0,s+0xb0,8);
    for (int i=0xc0;i<0x840;i+=0x50)
        __builtin_memcpy(d+i,s+i,0x4c);
    __builtin_memcpy(d+0x840,s+0x840,4);
    __builtin_memcpy(d+0x850,s+0x850,0x29);
}

// @func 0x00032d40
void sub_0032d40(void*) {}

// @func 0x00032d50
void sub_0032d50(void* p) { operator delete(p); }

// @func 0x00032d60
void* sub_0032d60(const void* source)
{
    auto d=(U8*)operator new(0x18);
    *(void*const**)d=g_1474cc0+2;
    __builtin_memcpy(d+8,(const U8*)source+8,16);
    return d;
}

// @func 0x00032da0
void sub_0032da0(Unk_NetAttack* a) { sub_003c7e0(a); operator delete(a); }
