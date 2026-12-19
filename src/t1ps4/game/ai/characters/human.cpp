// TU 162, game/ai/characters, 0x12dfa0..0x131cb0, 52 functions. pending4.
// t1ps4/src/game/ai/characters/human.cpp [V 0x10a2024]. Human and its Active
// and Dead states, using the original virtual tables for unresolved NPC slots.
#include "unk/ai-human-impl.h"
#include <stdarg.h>
#include <stdio.h>
#define HUMAN_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/characters/human.cpp"
using namespace HumanAI;

U32 g_1578580,g_1578584,g_1578588,g_157858c;
Unk_TypeRecord g_1578598;
Unk_TypeAlias g_1578628,g_1578648;
Unk_StateRecord g_1578668,g_1578688;
static bool special162(Unk_Npc* n) { return (at<U8>(n,0x494)&2)!=0; }


// @func 0x0012dfa0
void* sub_012dfa0(void*,void* memory)
{
    auto n=(Unk_Npc*)(memory?memory: ::operator new(0x4500));
    sub_012e080(n);
    return n;
}

// @func 0x0012e000
Unk_Npc* sub_012e000(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_1578598)?(Unk_Npc*)p:nullptr;
}

// @func 0x0012e040
const Unk_Npc* sub_012e040(const Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_1578598)?(const Unk_Npc*)p:nullptr;
}

// @func 0x0012e080
void sub_012e080(Unk_Npc* n)
{
    sub_0095c20((Character*)n);
    at<void**>(n,0)=vt_14853b0+2;
    at<I32>(n,0x44b0)=0;
    at<bool>(n,0x44b4)=false;
    at<U32>(n,0x44d0)=0;
}

// @func 0x0012e0c0
void sub_012e0c0(Unk_Npc* n)
{
    at<void**>(n,0)=vt_14853b0+2;
    for (U32 i=0;i<3;i++) {
        auto& blocker=at<Unk_NavBlocker*>(n,0x44d8+i*8);
        if (blocker) {
            sub_0887c50_remove((NavBlockerMgr*)&g_167b450,n,blocker);
            blocker=nullptr;
        }
    }
    sub_00964c0((Character*)n);
}

// @func 0x0012e160
void sub_012e160(Unk_Npc* n) { sub_012e0c0(n); ::operator delete(n); }

// @func 0x0012eff0
void sub_012eff0(Unk_Npc* n,I64 delta,uintptr_t lo,uintptr_t hi)
{
    sub_00bb520((Character*)n,delta,lo,hi);
    auto& p=at<void*>(n,0x44c8);
    if (p) {
        slot<void>(p,0x40,delta,lo,hi);
        char* q=(char*)p;
        if (q<(char*)hi && q>=(char*)lo && q) p=q+delta;
    }
}

// @func 0x0012f050
U32 sub_012f050(Unk_Npc* n)
{
    U8 faction=at<U8>(n,0x178);
    U8 firefly=sub_0062ac0();
    if (at<U32>(n,0xa8)==0xce829de9)
        return sub_0108c90(slot<const char*>(n,0xa80),"character","smuggler");
    if (faction==firefly)
        return sub_0108c90(slot<const char*>(n,0xa80),"character","firefly");
    return 0;
}

// @func 0x0012f0d0
void sub_012f0d0(Unk_Npc* n)
{
    sub_00bc1a0(n);
    if (!special162(n))
        return;
    sub_04f4bd0(g_15eed78,1,0xdbfd3249,0);
    sub_04f5690(g_15eed78,0x73908d0f,n,0,0,0);
}

// @func 0x0012f130
bool sub_012f130(Unk_Npc* n,void* a,void* b,void* c,bool flag)
{
    if (special162(n) && sub_00c81c0(slot<const Unk_ActionPack*>(n,0x850))) {
        Unk_ProcessFrames frames;
        void* pTarget=at<void*>(at<void*>(at<void*>(n,0x610),8),8);
        frames.m_value=1500;
        sub_01992b0(pTarget,&frames);
        return true;
    }
    return sub_00a16d0(n,a,b,c,flag);
}

// @func 0x0012f760
const U32* sub_012f760(Unk_Npc* n,U32* count)
{
    static const U32 a[]={0,1,2,3,7,11};
    static const U32 b[]={0,1,2,3,4,7,5,6,9,12,10};
    static const U32 c[]={0,1,19,2,3,4,7,5,6,9,8,10};
    static const U32 d[]={0,1,2,3,4,7,5,6,9,8,10};
    if (special162(n)) { *count=6; return a; }
    if (((const U8*)GetCombatParams((Character*)n))[0x17]) { *count=11; return b; }
    if (slot<bool>(g_156a488,0x50)) { *count=12; return c; }
    *count=11;
    return d;
}

// @func 0x0012f7e0
void sub_012f7e0(Unk_Npc* n,void* anim)
{
    sub_009e4d0((Character*)n,anim);
    if (!anim) return;
    if (special162(n)) {
        sub_09f8ea0(anim,0x8a35ce0e,1,7);
        sub_09f8a20(anim,0x8cb06980,2,8,2);
        sub_09f8a20(anim,0x8f0728e2,1,17,2);
    } else {
        sub_09f8a20(anim,0x35727510,2,15,2);
        sub_09f8a20(anim,0x59809ba6,2,16,2);
        sub_09f8ad0(anim,1);
    }
}

// @func 0x0012f8b0
void sub_012f8b0(Unk_Npc* n,void* anim)
{
    sub_0093d00((Character*)n,anim);
    if (!anim) return;
    if (special162(n)) {
        auto data=::operator new(0x38);
        sub_0040500(data,(Character*)n);
        at<void*>(n,0x44c8)=data;
        if (auto l=sub_09fa580(anim,0x8a35ce0e,data)) sub_09f5120(l, 1, 0, 1);
        if (auto l=sub_09f9c90(anim,0x8cb06980)) sub_09f5120(l, 0, 0, 1);
        if (auto l=sub_09f9c90(anim,0x8f0728e2)) sub_09f5120(l, 0, 0, 1);
    } else {
        sub_09f9c90(anim,0x35727510);
        auto l=sub_09f9c90(anim,0x59809ba6);
        if (l && !(at<U8>(anim,0x288)&1)) {
            at<void(*)()>(l,0x98)=sub_0a1bcc0;
            at<void(*)()>(l,0xa0)=sub_0a1bd10;
        }
    }
}

// @func 0x0012fe30
float sub_012fe30(Unk_Npc* n,U32 mode)
{
    float value=sub_00a1200(n,mode);
    return (mode&~1u)==2?value*.5f:value;
}
static Unk_AnimOverlays* overlays162(Unk_Npc* n)
{
    return at<Unk_AnimOverlays*>(sub_07dcc00((NdGameObject*)n),0x48);
}

// @func 0x00130260
void sub_0130260(Unk_Npc* n)
{
    bool bad=g_15761d0[0x20f]!=0;
    if (!bad) {
        auto status=at<void*>(n,0x3e8);
        bad=status && slot<bool>(status,0x38);
    }
    at<bool>(n,0x44c0)=bad;
    auto prefix=slot<const char*>(n,0xa80);
    if (auto o=overlays162(n))
        o->sub_09ee180(bad?sub_0108c90(prefix,"injured","bad"):sub_0108c90(prefix,"injured","no-change"),false);
}

// @func 0x00130310
void sub_0130310(Unk_Npc* n)
{
    if (auto o=overlays162(n)) {
        U32 id=slot<U32>(n,0xd98);
        if (id) o->sub_09ee180(id,false);
    }
}

// @func 0x00130350
void sub_0130350(Unk_Npc* n,void* query)
{
    sub_009e680(n,query);
    if (auto p=sub_07e05f0((Process*)n)) {
        U8 id=0xff;
        U32 count=0;
        if (sub_0a053b0(p,&id,0x56b68bd7)) at<U8>(n,0x732+count++)=id;
        if (sub_0a053b0(p,&id,0x63470530)) at<U8>(n,0x732+count)=id;
    }
}

// @func 0x00131420
bool sub_0131420(Unk_Npc* n,void* arg) { return sub_00a0a50(n,arg,false); }

// @func 0x001316e0
int sub_01316e0(char* out,const char* format,...)
{
    va_list args;
    va_start(args,format);
    int size=vsnprintf(out,128,format,args);
    va_end(args);
    return size;
}

// @func 0x00131430
I32 sub_0131430(Unk_Npc* n,void* anim)
{
    const char* prefix=slot<const char*>(n,0xa80);
    char key[128];
    sub_01316e0(key,"*%s-anim-overlay-priorities*",prefix);
    AllocateOverlays(anim,StringToStringId(key,true),at<bool>(n,0x44b4));
    auto o=at<Unk_AnimOverlays*>(anim,0x48);
    RECON_ASSERT(o,"pOverlays",HUMAN_FILE,"SetupAnimOverlays",0x491);
    if (!o) return 0xcf60004;
    auto set=[&](const char* category,const char* state) {
        o->sub_09ee180(sub_0108c90(prefix,category,state),false);
    };
    set("base","default");
    set("move","walk");
    set("cover","default");
    set("idle^move","idle^move-fw");
    set("move^idle","move^idle-fw");
    set("step","fw");
    set("injured","no-change");
    set("demeanor","ambient");
    set("melee-movement","no-change");
    set("melee-attacks","no-change");
    set("melee-face","default");
    set("surprise","no-change");
    set("charge","disabled");
    set("weapon-up-down","no-weapon");
    set("flashlight","holstered");
    return 0;
}

// @func 0x00131780
U32 sub_0131780(Unk_Npc* n)
{
    auto prefix=slot<const char*>(n,0xa80);
    if (GetWeaponAnimType((Process*)n,true)==6)
        return sub_0108c90(prefix,"melee-attacks","pipe");
    return sub_0108c90(prefix,"melee-attacks","no-change");
}

// @func 0x001317d0
const Unk_AiWeaponSkill* sub_01317d0(Unk_Npc* n) { return special162(n) && g_156fea8?nullptr:sub_00bf0f0(n); }

// @func 0x001317f0
StringId32 sub_01317f0(Unk_Npc* n) { return special162(n) && g_156fea8?0:sub_00bf270(n); }

// @func 0x00131810
bool sub_0131810(Unk_Npc* n) { return !special162(n); }

// @func 0x00131820
bool sub_0131820(Unk_Npc* n)
{
    auto h=slot<Unk_ProcessHandle>(n,0x800);
    if (h.m_pRec && h.m_id) {
        auto p=h.m_pRec->m_pProcess;
        if (p && p->field_8c==h.m_id) return true;
    }
    return special162(n);
}

// @func 0x00131860
bool sub_0131860(Unk_AnimStateInstance* state,Unk_AnimStateLayer*,void* ctx)
{
    auto found=(bool*)ctx;
    switch (state->sub_09e2b40()) {
    case 0x91eff8b1: case 0xb7e27e70: case 0x1dcb7e8d: case 0xe5dfb0f0:
        *found=true;
        return false;
    default: return true;
    }
}

// @func 0x001318b0
void sub_01318b0(Unk_Npc* n)
{
    if (!(at<float>(g_1a85e50,0x109c)>.5f) && !g_15f7699) return;
    I32 now=at<I32>(at<void*>(n,0xb0),0x10);
    auto component=[&]() { return slot<void*>(at<void*>(n,0x610),0x30); };
    bool active=slot<bool>(component(),0x130);
    bool second=slot<I32>(component(),0x108)==2;
    if (!second && active) return;
    auto cfg=(void*)LookupPointer(0x1e98e732);
    U32 tension=sub_0649970();
    float wait=at<float>(cfg,(tension-3u<=1u?0:8)+(second?4:0));
    if (now-at<I32>(n,0x44b0)<I32(wait*300)) return;
    U32 id=at<U32>(cfg,second?0x14:0x10);
    if (!id) return;
    Unk_EffInfo info(0x68a84033,id,(Process*)n,0xd455a42,1,0);
    slot<void>(at<void*>(n,0x160),0x40,&info);
    at<I32>(n,0x44b0)=now;
}

void sub_012e6d0(Unk_Npc* n);

// @func 0x0012e200
I32 sub_012e200(Unk_Npc* n,Unk_ProcessSpawnInfo* info)
{
    auto npc=(Character*)n;
    at<bool>(n,0x44d4)=false;
    at<bool>(n,0x44c0)=false;
    at<void*>(n,0x44c8)=nullptr;
    at<I32>(n,0x44d0)=-0x40000000;
    for (U32 i=0;i<3;i++) at<void*>(n,0x44d8+8*i)=nullptr;
    I32 result=sub_00969d0(npc,info);
    if (result>0) return result;
    if (auto anim=sub_07dea90(npc)) {
        at<U32>(anim,0x178)=1;
        sub_00a0500(npc,sub_0201730(sub_0201500(),npc));
    }
    if (g_1645f10.sub_07ce550(at<U8>(n,0x178),sub_0062b50(0)))
        sub_00a04a0(npc,sub_0201690(sub_0201500(),npc));

    auto generator=::operator new(0x25c0);
    sub_0232530(generator,npc);
    at<void*>(n,0xc38)=generator;
    auto cover=::operator new(0x2870);
    sub_022b540_ctor(cover,npc);
    at<void*>(n,0xc30)=cover;
    auto search=::operator new(0x1a20);
    sub_022e610_ctor(search,npc);
    at<void*>(n,0xc48)=search;
    at<bool>(at<void*>(n,0xc38),10)=true;
    at<bool>(at<void*>(n,0xc30),10)=true;
    auto config=at<void*>(n,0xf30);
    RECON_ASSERT(config,"m_pConfiguration",".\\game/ai/agent/npc.h","GetConfiguration",0x303);
    auto& bits=at<U32>(config,0);
    bits=(bits&~8u)|(special162(n)?8u:0u);
    bits=(bits&~16u)|(special162(n)?0u:16u);
    at<float>(config,0x78)=10;
    Unk_Vec4 limits(_mm_setr_ps(-15,75,85,-15));
    slot<void>(n,0x770,&limits);
    auto nav=sub_08681a0(npc);
    at<U32>(config,0x7c)=1;
    auto flags=at<Unk_NavControlFlags>(nav,0x50);
    flags.m_bits|=0xc00;
    flags.field_2=3;
    nav->sub_089ebc0(flags);
    if (sub_0870f40(npc,false)==0) at<float>(n,0x67c)=.5f;

    auto anim=(Unk_AnimData*)sub_07dea90(npc);
    RECON_ASSERT(anim,"pAnimData",HUMAN_FILE,"Init",0xb2);
    anim->SetStateA(0,1);
    anim->SetStateB(0,5);
    anim->SetStateA(1,0);
    anim->SetStateB(1,0);
    if (void* control=sub_07dcc00(npc)) {
        auto setup=sub_0a1b580();
        sub_0a1b630(setup,sub_07dea90(npc));
        auto layer=sub_09fad80(control);
        at<decltype(&sub_0a1bc10)>(layer,0x508)=sub_0a1bc10;
        at<decltype(&sub_0a1bc60)>(layer,0x510)=sub_0a1bc60;
    }
    sub_00ac290(npc);
    if (special162(n)) {
        at<U8>(n,0xcd5)|=0x80;
        if (!g_15dee08[0x32]) {
            auto spawner=at<EntitySpawner*>(info,0x58);
            if (!spawner || !sub_079ea80(spawner->m_pProps,0x2f97e4dd)) at<U8>(config,2)|=0x40;
        }
        if (auto status=at<void*>(n,0x3e8)) slot<void>(status,0xf8,0);
    } else {
        auto arch=at<void*>(n,0x1040);
        RECON_ASSERT(arch,"m_pInfo",".\\game/ai/skill/archetype.h","GetInfo",0x24);
        if (at<bool>(arch,0x7c)) {
            auto components=at<void*>(at<void*>(n,0x610),8);
            slot<void>(at<void*>(components,0xb0),0x90,0xb2a7bceb,10000);
        }
    }
    if (auto controller=slot<void*>(at<void*>(n,0x610),0x40)) slot<void>(controller,0x108);
    if (!g_15761d0[0xf2]) {
        if (void* blocker=sub_08879e0_alloc(&g_167b450,npc,1,nullptr)) {
            at<U32>(blocker,0x18)=npc->field_8c;
            SetNavBlocker(npc,blocker);
        }
    }
    auto blocker=sub_08879e0_alloc(&g_167b450,npc,5,nullptr);
    at<void*>(n,0x44d8)=blocker;
    at<U32>(blocker,0x18)=npc->field_8c;
    sub_012e6d0(n);
    if (auto control=sub_08681a0(npc)) {
        at<U16>(control,0x50)|=0x180;
        if (special162(n)) {
            at<U16>(control,0x50)|=0x200;
            control->sub_089e3b0(.8f);
        }
    }
    at<I32>(n,0x44b0)=-0x40000000;
    return result;
}

// @func 0x0012f9e0
bool sub_012f9e0(Unk_Npc* n)
{
    if (special162(n)) return true;
    auto npc=(Character*)n;
    auto target=sub_009c740(npc);
    if (!target) return false;
    auto p=Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(target,0x38),at<U32>(target,0x40));
    if (p!=GetPlayer(0) || sub_020ec50(target)) return false;
    if (sub_00a07a0(npc)==20 || sub_00a07a0(npc)==12 || sub_00a07a0(npc)==21) return false;
    return sub_00a07a0(npc)!=0 || (at<U8>(sub_00a07b0(npc),0x7e)&1);
}

// @func 0x001300d0
I32 sub_01300d0(Unk_Npc* n)
{
    auto anim=sub_07dcc00((NdGameObject*)n);
    if (auto o=at<Unk_AnimOverlays*>(anim,0x48))
        o->sub_09ee180(sub_0108c90(slot<const char*>(n,0xa80),"machete","no-change"),false);
    sub_08682e0((Unk_NavCharacter*)n);
    sub_0130260(n);
    sub_0130310(n);
    auto ctrl=at<void*>(n,0x610);
    RECON_ASSERT(ctrl,"pAnimControllers",HUMAN_FILE,"ConfigureCharacter",0x2de);
    RECON_ASSERT(anim,"pAnimControl",HUMAN_FILE,"ConfigureCharacter",0x2df);
    if (auto c=at<void*>(at<void*>(ctrl,8),0xa8)) {
        bool enabled=special162(n);
        bool hasLayer=enabled && sub_09f99e0(anim,0xa74e6093);
        slot<void>(c,0x90,enabled);
        slot<void>(c,0xb8,hasLayer);
    }
    if (auto p=slot<void*>(at<void*>(n,0x610),0x40)) slot<void>(p,0x150);
    return 0;
}

// @func 0x00131280
I32 sub_0131280(Unk_Npc* n)
{
    if (!slot<bool>(n,0x848) || slot<bool>(n,0x9c0) || sub_0872970((Unk_NavCharacter*)n)) return 0;
    auto p=(Character*)n;
    if (slot<bool>(n,0x6c0)) {
        if (sub_0a7f180(p,0xea3f5816) && p->vf_b0().m_value>600) return 0;
        return !sub_07c0330(p);
    }
    auto parts=at<void*>(at<void*>(n,0x610),8);
    auto status=slot<void*>(at<void*>(parts,0x18),0xc8);
    if (at<U32>(status,4)==2) {
        Unk_BoxedValue answer,args[4]={};
        sub_0a71ca0(&answer,nullptr,0,0xd8c8a05d,p->m_pHandle,p->field_8c,args,args+1,args+2,args+3);
        return answer.m_type && U8(answer.m_value)?2:0;
    }
    if (!sub_0870fc0(p)) return 1;
    auto script=sub_0190750(at<void*>(n,0x610),0x18);
    return 2-((at<U32>(script,0xc0)>>19)&1);
}

// @func 0x00131a00
void sub_0131a00(Unk_ProcessStateObj* s)
{
    auto n=(Unk_Npc*)s->m_pOwner;
    sub_012e6d0(n);
    sub_01318b0(n);
    sub_00bd6f0(s);
}

// @func 0x00131a30
Unk_ProcessStateObj* sub_0131a30(const Unk_StateRecord* rec,void*)
{
    auto s=(Unk_ProcessStateObj*)::operator new(0x18);
    at<void**>(s,0)=vt_1486230+2;
    s->m_pRecord=rec;
    return s;
}

// @func 0x00131a60
void sub_0131a60(Process* p) { sub_0a802a0(p,&g_1578668); }

// @func 0x00131a70
void sub_0131a70(Unk_ProcessStateObj* s)
{
    auto n=(Character*)s->m_pOwner;
    if (auto blocker=at<Unk_NavQuad906*>(n,0x260)) {
        if (auto nav=sub_08681a0(n)) {
            sub_08a8c70(blocker,2,sub_08990d0((const Unk_NavMeshHandle*)nav));
            at<float>(blocker,0x28)=5;
        }
    }
    sub_00bded0(s);
}
static void clearMesh162(void* block)
{
    Unk_NavMeshHandle empty;
    sub_08990b0(&empty,nullptr);
    at<Unk_NavMeshHandle>(block,0x10)=empty;
}

// @func 0x00131ac0
void sub_0131ac0(Unk_ProcessStateObj* s)
{
    if (auto block=at<void*>(s->m_pOwner,0x260)) {
        auto frames=s->m_pOwner->vf_b0();
        if (sub_08990d0(&at<Unk_NavMeshHandle>(block,0x10)) && frames.m_value/300.0f>30)
            clearMesh162(block);
    }
    sub_00be140(s);
}

// @func 0x00131b40
void sub_0131b40(Unk_ProcessStateObj* s)
{
    if (auto block=at<void*>(s->m_pOwner,0x260)) clearMesh162(block);
    sub_00be050(s);
}

// @func 0x00131b90
Unk_ProcessStateObj* sub_0131b90(const Unk_StateRecord* rec,void*)
{
    auto s=(Unk_ProcessStateObj*)::operator new(0x200);
    at<void**>(s,0)=vt_1480430+2;
    sub_0935bc0((Unk_CastJob*)((U8*)s+0x30));
    new((U8*)s+0x100) BoundFrame;
    at<U32>(s,0x1d0)=0;
    at<Unk_Vec4>(s,0x1f0)=_mm_setzero_ps();
    at<void**>(s,0)=vt_1486278+2;
    s->m_pRecord=rec;
    return s;
}

// @func 0x00131c00
void sub_0131c00(Process* p) { sub_0a802a0(p,&g_1578688); }

// @func 0x00131c10
void sub_0131c10(Unk_ProcessStateObj* s) { s->Unk_ProcessStateObj::~Unk_ProcessStateObj(); }

// @func 0x00131c20
void sub_0131c20(Unk_ProcessStateObj* s) { sub_0131c10(s); ::operator delete(s); }

// @func 0x00131c40
void sub_0131c40(Unk_ProcessStateObj* s)
{
    at<void**>(s,0)=vt_1480430+2;
    sub_0927c10((Unk_CastJob*)((U8*)s+0x30));
    s->Unk_ProcessStateObj::~Unk_ProcessStateObj();
}

// @func 0x00131c70
void sub_0131c70(Unk_ProcessStateObj* s) { sub_0131c40(s); ::operator delete(s); }

// @func 0x00131cb0
void sub_0131cb0()
{
    g_1578580=0;
    g_1578584=150;
    g_1578588=g_157858c=300;
    static const char type[]="Human";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_1578598,(void*)type,id,sub_012dfa0,0xc0000,StringToStringId("Npc",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1578598,g_1520448);
    auto alias=[](Unk_TypeAlias* p,const char* name) {
        U32 sid=StringToStringId(name,true);
        sub_0bebcd0(p,sid,StringToStringId(type,true),0);
        __cxa_atexit((void(*)(void*))sub_0bebdf0,p,g_1520448);
    };
    alias(&g_1578628,"Thug");
    alias(&g_1578648,"Hunter");
    sub_001b9a0(&g_1578668,type,"Active",sub_0131a30,StringToStringId("Active",true),6);
    sub_001b9a0(&g_1578688,type,"Dead",sub_0131b90,StringToStringId("Dead",true),0);
}
static struct Init162 { Init162() { sub_0131cb0(); } } init162;

static Unk_ProcessHandle handle162(Process* p)
{
    return p?Unk_ProcessHandle{p->m_pHandle,p->field_8c}:Unk_ProcessHandle{};
}
static void infer162(Unk_Npc* n,void* knowledge,Unk_AiInferredStimulus& stim,bool player)
{
    stim.field_60=(stim.field_60&~3u)|2;
    U32 tick=at<U32>(at<void*>(n,0xb0),0x10);
    if (player) stim.field_54=tick;
    stim.field_58=tick;
    at<U8>(&stim,0x80)=1;
    auto target=Unk_ProcessFromHandle(stim.field_10.m_pRec,stim.field_10.m_id);
    stim.field_30=at<BoundFrame>(target,0xd0).GetLocatorWs().m_pos;
    at<U8>(&stim,0x83)=1;
    sub_021aeb0(knowledge,&stim);
}

// @func 0x0012f1c0
void sub_012f1c0(Unk_Npc* n,void* arg,Unk_ProcessHandleRec* rec,U32 id,bool flag)
{
    sub_00a1c20(n,arg,rec,id,flag);
    Unk_ScopedProcessWriteLock lock("",0,"");
    auto target=Unk_ProcessFromHandleNoMark(rec,id);
    if (!target) return;
    if (target!=(Process*)n && special162(n) && !slot<bool>(n,0x9b0,0)) {
        auto controller=[&]() { return at<void*>(n,0x610); };
        I32 mode=sub_0197c20(at<void*>(at<void*>(controller(),8),8));
        bool allowed=true;
        if (controller()) {
            auto c=at<void*>(at<void*>(controller(),8),0x78);
            if (c) allowed=!slot<bool>(c,0xb8);
        }
        auto cover=sub_00c81c0(slot<const Unk_ActionPack*>(n,0x850));
        bool blocked=cover && slot<bool>(n,0x750);
        if ((mode|1)!=7 && allowed && !blocked) {
            Locator loc;
            ((void(*)(Locator*,Unk_Npc*))(*(void***)n)[0x7f0/8])(&loc,n);
            auto q=loc.m_rot.m;
            float x=q[0],y=q[1],z=q[2],w=q[3];
            Unk_Vec4 forward(_mm_setr_ps(x*z+w*y,y*z-w*x,-(x*x+y*y),y*z-w*x));
            forward.m=forward.m+forward.m+_mm_setr_ps(0,0,1,0);
            Unk_Vec4 point(loc.m_pos.m+forward.m*_mm_set1_ps(1000));
            alignas(16) U8 params[0x90];
            at<U64>(params,0)=0;
            at<U32>(params,0xc)=0;
            at<U16>(params,0x1c)=0;
            at<Unk_Vec4>(params,0x20)=_mm_setr_ps(-1,0,-1,-1);
            at<float>(params,0x30)=-1;
            at<U64>(params,0x38)=0;
            at<U32>(params,0x18)=U32(sub_0649970())>1?8:4;
            slot<void>(at<void*>(n,0xad0),0x38,0x2cf4a6a1,&point,params);
        }
    }
    if (g_1645f10.sub_07ce520(at<U8>(target,0x178),at<U8>(n,0x178))) return;
    if (auto knowledge=at<void*>(n,0xf40)) {
        sub_020ae90();
        Unk_AiInferredStimulus stim;
        stim.field_70=handle162((Process*)n);
        stim.field_10=handle162(target);
        stim.field_20=sub_01061e0((NdGameObject*)target);
        infer162(n,knowledge,stim,false);
    }
}

// @func 0x0012f5b0
void sub_012f5b0(Unk_Npc* n,Unk_ProcessHandleRec* rec,U32 id)
{
    sub_00a1d70(n);
    if (!rec || !id || !rec->m_pProcess || rec->m_pProcess->field_8c!=id) return;
    if (auto knowledge=at<void*>(n,0xf40)) {
        sub_020ae90();
        Unk_AiInferredStimulus stim;
        stim.field_70=handle162((Process*)n);
        stim.field_10={rec,id};
        stim.field_20=sub_01060b0(rec,id);
        infer162(n,knowledge,stim,false);
    }
    if (!special162(n) && sub_086a2e0((Unk_NavCharacter*)n)!=1) sub_086a1d0((Character*)n,1,-1);
}

// @func 0x00130ba0
void sub_0130ba0(Unk_Npc* n)
{
    Unk_AiInferredStimulus stim;
    stim.field_70=handle162((Process*)n);
    stim.field_10=handle162(GetPlayer(0));
    stim.field_20=sub_01061e0(GetPlayer(0));
    infer162(n,at<void*>(n,0xf40),stim,true);
}

// @func 0x0012fb20
void sub_012fb20(Unk_Npc* n)
{
    auto actions=at<Unk_NavActions*>(n,0x610);
    auto add=[&](U32 index,Unk_AnimActionController* c) { sub_0874a40(actions,index,c); };
    add(0,sub_0171070());
    add(1,sub_01a0860());
    add(2,sub_0169ea0());
    add(3,sub_0190cd0());
    add(4,sub_01955f0());
    add(5,sub_0192a40());
    add(6,(Unk_AnimActionController*)sub_018d850());
    add(10,sub_0159860());
    add(11,sub_0162a40());
    add(14,sub_01593b0());
    add(15,(Unk_AnimActionController*)sub_018d990());
    add(24,new Unk_ScriptController((Process*)n));
    add(16,sub_01971b0());
    add(18,sub_01a0bc0());
    add(19,sub_016c1b0());
    add(22,sub_016bee0());
    add(23,sub_0170370());
    add(21,sub_015a260());
    add(12,(Unk_AnimActionController*)sub_06640b0());
    add(9,sub_0157600());
    if (slot<bool>(n,0xbd8)) {
        add(25,new Unk_ScriptLayerController((Process*)n,0xd2a2d53d,false));
        add(26,new Unk_ScriptLayerController((Process*)n,0xb398a513,true));
        add(27,new Unk_ScriptLayerController((Process*)n,0xd663c88a,false));
        add(28,new Unk_ScriptLayerController((Process*)n,0xb759b8a4,true));
    }
    auto c=at<void*>(at<void*>(actions,8),0xa8);
    if (c && special162(n)) {
        slot<void>(c,0x90,true);
        slot<void>(c,0xb8,true);
    }
}

// @func 0x0012fe60
I32 sub_012fe60(Unk_Npc* n,bool live)
{
    auto npc=(Character*)n;
    auto nav=(Unk_NavCharacter*)n;
    auto anim=sub_07dcc00(npc);
    RECON_ASSERT(anim,"pAnimControl",HUMAN_FILE,"ConfigureDemeanor",0x28a);
    U32 weapon=0;
    {
        Unk_ScopedProcessWriteLock lock("",0,"");
        if ((live?sub_009a5e0(n):sub_086a380(npc))==1) weapon=sub_00bf460(npc);
    }
    I32 result=sub_008e9d0((Process*)npc,weapon);
    if (result>0) return result;
    result=sub_08681d0((NdGameObject*)npc);
    if (result>0) return result;
    if (auto matrix=(void*)sub_008ec20((Process*)npc,weapon)) {
        bool alt=sub_08682a0(nav)==2;
        auto get=[&](U32 off) { return at<U32>(matrix,off); };
        at<U32>(n,0xc74)=get(0x1c);
        at<U32>(n,0xc78)=get(0x20);
        at<U32>(n,0xc84)=get(0x44);
        at<U32>(n,0xc7c)=get(0xc);
        at<U32>(n,0xc88)=get(0x40);
        at<U32>(n,0xc8c)=get(0x38);
        at<U32>(n,0xc60)=get(0x3c);
        at<U32>(n,0xc50)=get(0x3c);
        at<U32>(n,0xc54)=get(0x48);
        at<U32>(n,0x44b8)=get(0x10);
        at<U32>(n,0x44bc)=get(0x14);
        at<U32>(n,0xc80)=at<U32>(n,alt?0x44bc:0x44b8);
        at<U32>(n,0xc58)=alt && get(0x30)?get(0x30):get(0x24);
        at<U32>(n,0xc5c)=alt && get(0x34)?get(0x34):get(0x28);
    }
    at<float>(n,0xc64)=0;
    at<float>(n,0xc68)=10000;
    auto& scale=at<float>(sub_0869610(npc),0x80);
    scale=1;
    if (auto map=(const Unk_DcMap*)sub_0bc4d50(0x3a7d734e,0xa18a9ff,nullptr)) {
        U32 key=sub_08684e0(nav,sub_08682a0(nav));
        if (auto v=(const float*)sub_0bc4820(map,key))
            scale=!(*v<=2)?2:(*v>.25f?*v:.25f);
    }
    return 0;
}


// @func 0x00130d00
void sub_0130d00(Unk_Npc* n,Unk_Event* event)
{
    sub_00a86c0(n,event);
    U32 id=at<U32>(event,0);
    auto sender=[&]() {
        return Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(event,8),at<U32>(event,0x10));
    };
    if (id==0x9810ab7a) {
        auto& param=event->m_numParams>0?event->m_params[0]:g_17697c0;
        auto pack=(Unk_ActionPack*)((const BoxedValue*)&param)->GetPointer();
        if (pack && !sender() && (!slot<bool>(pack,0xa8) || slot<bool>(pack,0xb0,n))) {
            if (auto owner=sub_04f0870(pack)) {
                Unk_BoxedValue first,args[3]={};
                auto from=handle162((Process*)n);
                auto to=handle162(owner);
                first.m_type=9;
                sub_0becb40((void**)&first,pack);
                sub_0a71ca0(&event->m_response,from.m_pRec,from.m_id,id,to.m_pRec,to.m_id,
                             &first,args,args+1,args+2);
                return;
            }
        }
        // Padding in this boolean response is unspecified in the original.
        at<U8>(event,0x18)=0;
        event->m_response.m_type=1;
        return;
    }
    if (id!=0xc6c29e22) return;
    auto source=sender();
    if (!source) return;
    auto target=sub_009c740((Character*)n);
    auto& from=at<BoundFrame>(source,0xd0);
    auto& own=at<BoundFrame>(n,0xd0);
    from.GetLocatorWs();
    own.GetLocatorWs();
    void* vision=at<void*>(n,0xf18);
    if (!vision || !at<bool>(vision,0x85e)) return;
    auto settings=sub_01a43a0(vision);
    if (!settings) return;
    float range=*(const float*)((const U8*)settings+0x14);
    auto pos=own.GetLocatorWs().m_pos.m;
    auto delta=from.GetLocatorWs().m_pos.m-pos;
    auto sq=delta*delta;
    if (!(range*range>=sq[0]+sq[1]+sq[2])) return;
    if (target && Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(target,0x38),
                                        at<U32>(target,0x40))==source &&
        !(at<U8>(target,0x1fd)&0x40)) return;
    auto process=Unk_ProcessFromHandle(g_164a9c8.m_pRec,g_164a9c8.m_id);
    if (!process) return;
    auto p=at<void*>(process,0xc8);
    if (!p || (!(at<U64>(p,0x88)&(1ull<<32)) && !g_15761d0[0x1c])) return;
    auto tick=[&]() { return at<U32>(at<void*>(n,0xb0),0x10); };
    Unk_AiInferredStimulus stim;
    at<U8>(&stim,0x81)=1;
    stim.field_70={};
    stim.field_10=handle162(source);
    stim.field_24=tick();
    stim.field_20=sub_01061e0((NdGameObject*)source);
    at<U8>(&stim,0x83)=1;
    stim.field_60|=2;
    stim.field_2c=tick();
    stim.field_28=0;
    stim.field_58=tick();
    stim.field_30=from.GetLocatorWs().m_pos;
    at<U8>(&stim,0x80)=1;
    at<U32>(n,0xc90)=tick();
    sub_021aeb0(at<void*>(n,0xf40),&stim);
}

// @func 0x001303d0
void sub_01303d0(Unk_Npc* n)
{
    auto npc=(Character*)n;
    sub_00b3000(npc);
    U32 tension=sub_0649970();
    auto& notified=at<U8>(n,0x44d4);
    auto say=[&](U32 id) {
        FactEntry entries[16]={};
        FactDictionary facts={entries,16,0};
        NpcAndNearestAlly selector(npc,0,0,0);
        sub_00173a0(g_1565d90,id,&selector,&facts,nullptr);
    };
    if (tension<3 && !notified && HasExplosionEntity(at<void*>(n,0xf40))) {
        if (auto coordinator=at<void*>(n,0xeb8)) {
            if (!(at<U8>(coordinator,0x6ce8)&1)) {
                say(0x4ab7c900);
                sub_01d90c0(coordinator);
            }
        }
    }
    if (tension<3 || tension==4) {
        AiThreatGroup threats;
        threats.sub_01ffa00();
        Unk_AiFrame frame;
        frame.m_value=0;
        sub_021e610(at<void*>(n,0xf40),&threats,1,&frame,10);
        for (I32 i=0;i<threats.sub_01ffbd0();++i) {
            auto entity=threats.GetThreat(i);
            if (sub_020c9f0(entity,at<Unk_AiFrame>(entity,0x24)).m_value>299) continue;
            say(0xec3ef9bc);
            Unk_AiInferredStimulus stim;
            stim.field_70=handle162(npc);
            stim.field_10=handle162(GetPlayer(0));
            stim.field_20=sub_01061e0(GetPlayer(0));
            stim.field_60=(stim.field_60&~3u)|2;
            at<U8>(&stim,0x80)=1;
            stim.field_58=at<U32>(at<void*>(n,0xb0),0x10);
            auto p=Unk_ProcessFromHandle(stim.field_10.m_pRec,stim.field_10.m_id);
            stim.field_30=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
            stim.field_28=3;
            stim.field_2c=at<U32>(at<void*>(n,0xb0),0x10);
            at<U8>(&stim,0x83)=1;
            sub_021aeb0(at<void*>(n,0xf40),&stim);
            notified=1;
        }
    } else notified=0;
    auto nav=sub_08681a0(npc);
    if (nav && !special162(n)) {
        bool high=U32(sub_0649970())-3<=1;
        auto& flags=at<U16>(nav,0x50);
        if (high) flags|=0x200;
        else flags&=~0x200;
        nav->sub_089e3b0(high?.8f:0);
    }
    if ((at<U8>(n,0x41)&0x40) && !g_15dee08[0x32]) {
        auto script=(Unk_ScriptLambda*)LookupPointerOrDefault(0x6e6f8a0c,nullptr);
        if (script) {
            U32 id=at<U32>(script,0x18);
            if (!id || id==0x6e6f8a0c) {
                Unk_ScriptValue arg;
                arg.m_u64=npc->field_a8;
                EvalEx(script,1,&arg);
            } else {
                RECON_ASSERTF(false,"false","../../shared/src\\ndlib/script/script-manager.h","Eval",0x22c,
                              "Script ID mismatch ( desired: '%s' / actual: '%s' )","","");
            }
        }
    }
    at<U32>(n,0xc80)=at<U32>(n,sub_08682a0((Unk_NavCharacter*)n)==2?0x44bc:0x44b8);
    auto status=at<void*>(n,0x3e8);
    bool injured=g_15761d0[0x20f] || (status && slot<bool>(status,0x38));
    if (injured!=at<bool>(n,0x44c0)) slot<void>(n,0x958);
    if (special162(n) && (at<U8>(n,0x578)&1)) {
        Unk_ScopedProcessWriteLock lock("",0,"");
        auto player=GetPlayer(0);
        if (player && slot<bool>(at<void*>(player,0x1198),0x58)) at<U8>(n,0x5f1)|=0x10;
    }
}

static void setBlockPos162(void* block,__m128 pos)
{
    // Truncate mantissas and flush half subnormals, preserving sign.
    for (int i=0;i<3;i++) {
        union {float f; U32 u;} bits={pos[i]};
        U32 exp=(bits.u>>23)&255;
        U32 mag=exp<=112?0:exp>142?0x7c00:(((bits.u<<3)+0x40000000u)>>16);
        at<U16>(block,i*2)=((bits.u>>16)&0x8000)|mag;
    }
}

static void setQuad162(void* block,__m128 side,__m128 advance)
{
    Unk_Vec4 points[]={Unk_Vec4(_mm_setzero_ps()-side),Unk_Vec4(side),
                      Unk_Vec4(advance+side),Unk_Vec4(advance-side)};
    sub_08a8d20((Unk_NavQuad906*)block,points);
}


// @func 0x0012e6d0
void sub_012e6d0(Unk_Npc* n)
{
    auto block=at<void*>(n,0x260);
    if (!block) return;
    auto pos=at<Unk_Vec4>(n,0x110).m;
    float radius=sub_0870f40((Process*)n,false);
    if (auto nav=sub_08681a0((Character*)n)) radius=nav->sub_089e410(radius,2);
    auto now=[&](){return at<I32>(at<void*>(n,0xb0),0x10);};
    {
        Unk_NpcManagerAccess2 access;
        auto m=access.m_pMgr;
        U32 count=at<U32>(m,0);
        U32 own=sub_00cb010(m,(Character*)n);
        for (U32 i=0;i<count;i++) {
            if (i==own) continue;
            auto h=sub_00d1380(m,i);
            auto p=h.m_pRec && h.m_id?h.m_pRec->m_pProcess:nullptr;
            auto snap=p && p->field_8c==h.m_id?at<ProcessSnapshot*>(p,0x80):nullptr;
            if (snap && sub_0a73a90(snap)) {
                U32 bit=*(const U32*)((const U8*)sub_00c6a30()+0x14);
                snap=at<ProcessSnapshot*>(p,0x80);
                if (snap && !(at<U64*>(snap,8)[4+bit/64]&(1ull<<(bit%64)))) snap=nullptr;
            } else snap=nullptr;
            RECON_ASSERT(snap,"pOtherNpcSnapshot",HUMAN_FILE,"UpdateNavBlocker",0x50b);
            if (!snap) __builtin_trap();
            if ((at<U8>(snap,0x6d8)&3)!=1 || at<I32>(snap,0x6d4)<151) continue;
            auto a=at<BoundFrame>(snap,0x60).GetLocatorWs().m_pos;
            auto b=at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
            if (sub_06e0110(a,b,Unk_Vec4(_mm_set1_ps(5)))) {
                at<I32>(n,0x44d0)=now();
                break;
            }
        }
    }
    bool found=false;
    if (auto anim=sub_07dcc00((NdGameObject*)n))
        sub_09fe630(sub_09fa100(anim,0x7339d08c),sub_0131860,&found);
    if (found || sub_0869260((Unk_NavCharacter*)n) || now()-at<I32>(n,0x44d0)<=899) radius=0;
    at<float>(block,0x28)=radius;
    setBlockPos162(block,pos);
    at<U8>(block,0x20)=at<U8>(n,0x178);
    auto copyMesh=[&](void* to){
        Unk_NavMeshHandle h;
        sub_08990b0(&h,sub_08990d0(&at<Unk_NavMeshHandle>(block,0x10)));
        at<Unk_NavMeshHandle>(to,0x10)=h;
    };
    if (auto extra=at<void*>(n,0x44d8)) {
        if (!g_15761d0[0x78] || now()-at<I32>(n,0x5b0)>299) clearMesh162(extra);
        else {
            at<U8>(extra,0x20)=at<U8>(n,0x178);
            copyMesh(extra);
            auto local=[&](__m128 point){
                auto loc=at<BoundFrame>(n,0xd0).GetParentSpace();
                return UnkQ_InvRotate(loc->m_rot.m,point-loc->m_pos.m);
            };
            auto a=local(sub_00adf60((Character*)n).m);
            auto b=local(slot<Unk_Vec4>(n,0x9a0).m);
            setBlockPos162(extra,b);
            auto dir=a-b;
            dir[1]=dir[3]=0;
            float sq=dir[0]*dir[0]+dir[2]*dir[2];
            float inv=_mm_rsqrt_ps(_mm_set1_ps(sq))[0];
            inv+=.5f*inv*(1-inv*inv*sq);
            float len=sq>=1.17549435e-38f?sq*inv:0;
            dir=sq>1e-30f?dir*_mm_set1_ps(inv):_mm_setzero_ps();
            auto side=_mm_setr_ps(-dir[2],0,dir[0],0)*_mm_set1_ps(.35f);
            setQuad162(extra,side,dir*_mm_set1_ps(len<3?len:3));
        }
    }
    if (auto extra=at<void*>(n,0x44e0)) {
        copyMesh(extra);
        setBlockPos162(extra,pos);
    }
    if (auto extra=at<void*>(n,0x44e8)) {
        copyMesh(extra);
        setBlockPos162(extra,pos);
        auto dir=_mm_setzero_ps();
        if (auto ctrl=at<void*>(n,0x610))
            if (auto c=slot<void*>(ctrl,0x38)) dir=slot<Unk_Vec4>(c,0x228).m;
        auto side=_mm_setr_ps(dir[2],0,-dir[0],-dir[0])*_mm_set1_ps(sub_0870f40((Process*)n,true));
        setQuad162(at<void*>(n,0x44e8),side,dir*_mm_set1_ps(2.5f));
    }
}
