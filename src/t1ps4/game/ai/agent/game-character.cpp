// t1ps4/src/game/ai/agent/game-character.cpp, TU 104, 0x92c80..0x95961.
// [N] GameCharacter and GameCharacterSnapshot (registration, HasFirearmInHand).
// [V] dispatch offsets from vtable 0x147e948, [I] signature and field roles.
// Character* stands for the derived instance. Reconstructed by pending3.
#include "unk/static-init.h"
#include "unk/game-character.h"
#include "unk/gamelib-player.h"

using namespace Unk_BehaviorCtrl;
extern void* vt_147e938[], *vt_147e270[], *vt_1493e98[];
extern U64 g_1512b88;
extern U8 g_15207a0[];
struct Unk_1a9020;
void sub_01a9020(Unk_1a9020*);
void sub_01a9030(Unk_1a9020*);
void sub_06d1f10(Character*);
void sub_06d1f50(Character*);
I32 sub_06d1f80(Character*,Unk_ProcessSpawnInfo*);
void sub_06d1fe0(Character*,I64,uintptr_t,uintptr_t);
void sub_06d1ff0(Character*,void*);
void sub_06d2000(Character*);
void sub_06d2290(Character*,ProcessSnapshot*);
void* sub_02794f0(Character*);
void voxCtor(void*) __asm__("_ZN14Unk_VoxSpeakerC2Ev");
void speechInit(void*,Process*,U32) __asm__("_ZN23Unk_NpcSpeechController4InitEP7Processj");
Unk_ProcessHandle sub_04aac30(I32);
I32 sub_0197c20(void*);
bool sub_019da60(void*);
bool sub_019d960(void*);

static void*& gestures(Character* p) { return at<void*>(p,0xad0); }
static void*& speech(Character* p) { return at<void*>(p,0xaf8); }
static Unk_NavActions* actions(Character* p) { return at<Unk_NavActions*>(p,0x610); }
static void* entry(Unk_NavActions* a,int off) { return at<void*>(a->entries,off); }


// @func 0x00092c80
void* GameCharacter_TypeFactory(void*,void*) { return nullptr; }

// @func 0x00092c90
Character* sub_0092c90(Process* p) {
    return p && Unk_TypeRecordIsA(p->field_38,&g_156f9e8) ? (Character*)p : nullptr;
}

// @func 0x00092cd0
Character* sub_0092cd0(Process* p) {
    return p && Unk_TypeRecordIsA(p->field_38,&g_156f9e8) ? (Character*)p : nullptr;
}

// @func 0x00092d10
void sub_0092d10(Character* p) {
    sub_06d1f10(p);
    *(void***)p=vt_147e938+2;
    gestures(p)=nullptr;
    auto flags=(Unk_1a9020*)((U8*)p+0xad8);
    sub_01a9020(flags);
    at<U64>(p,0xae0)=0;
    at<U32>(p,0xae8)=0;
    at<U32>(p,0xaf0)=0;
    speech(p)=nullptr;
    sub_01a9030(flags);
}

// @func 0x00092d80
void sub_0092d80(Character* p) {
    *(void***)p=vt_147e938+2;
    if (gestures(p)) {
        slot<void>(gestures(p),0xf0);
        gestures(p)=nullptr;
    }
    if (speech(p)) {
        slot<void>(speech(p),8);
        speech(p)=nullptr;
    }
    sub_06d1f50(p);
}

// @func 0x00092df0
void sub_0092df0(Character* p) {
    sub_0092d80(p);
    operator delete(p);
}

// @func 0x00092e60
I32 sub_0092e60(Character* p,Unk_ProcessSpawnInfo* info) {
    if (at<U8>(p,0x494)&2) at<U32>(p,0x13c)+=2;
    gestures(p)=sub_02794f0(p);
    I32 result=sub_06d1f80(p,info);
    at<U32>(p,0xaf0)=0xc0000000;
    at<U8>(p,0xaf4)=0;
    void* v=operator new(0x338);
    voxCtor(v);
    *(void***)v=vt_147e270+2;
    at<U64>(v,0x328)=0;
    at<U32>(v,0x330)=0;
    speech(p)=v;
    speechInit(v,p,0);
    slot<void>(gestures(p),0);
    return result;
}

// @func 0x00092f20
void sub_0092f20(Character* p) {
    if (speech(p)) slot<void>(speech(p),0x10);
    sub_08685c0(p);
}

// @func 0x00092f50
void sub_0092f50(Character* p,I64 delta,uintptr_t lo,uintptr_t hi) {
    void*& s=speech(p);
    if (s) slot<void>(s,0x30,delta,lo,hi);
    char* q=(char*)s;
    if (q<(char*)hi && q>=(char*)lo && q) s=q+delta;
    void*& g=gestures(p);
    if (g) {
        slot<void>(g,0x18,delta,lo,hi);
        q=(char*)g;
        if (q<(char*)hi && q>=(char*)lo && q) g=q+delta;
    }
    sub_06d1fe0(p,delta,lo,hi);
}

// @func 0x00093000
void sub_0093000(Character* p) {
    auto h=sub_04aac30(0);
    auto cover=sub_00c81c0(slot<const Unk_ActionPack*>(p,0x850));
    bool active=Unk_ProcessFromHandleUnchecked(h) && !sub_064c2b0();
    U32 k=sub_0197c20(entry(actions(p),8))-2;
    bool ignore=active && cover && k<=5 && ((0x39>>k)&1) && sub_06078f0(h,p,cover);
    auto body=&at<RigidBodyHandle>(p,0xae0);
    if (ignore || slot<bool>(p,0xbd0)) sub_0093120(body);
    else sub_0093150(body);
    sub_06d2000(p);
}

// @func 0x00093120
void sub_0093120(RigidBodyHandle* h) {
    if (auto b=h->ToBody()) sub_0908d70(sub_0a6c270(b),0);
}

// @func 0x00093150
void sub_0093150(RigidBodyHandle* h) {
    if (auto b=h->ToBody()) sub_0908d70(sub_0a6c270(b),2);
}

// @func 0x00093180
void sub_0093180(Character* p,ProcessSnapshot* snap) {
    sub_06d2290(p,snap);
    U8& bits=at<U8>(sub_0093240(snap),0x6d9);
    for (int i=0;i<2;++i) {
        auto obj=slot<void*>(p,0x718+8*i);
        bool has=obj && sub_06c13d0(obj);
        // Q14: new bit on the left of the |, as the image orders the or operands.
        bits=(int(has)<<i)|(bits&~(1<<i));
    }
}

// @func 0x00093240
ProcessSnapshot* sub_0093240(ProcessSnapshot* p) {
    return p && Unk_TypeRecordIsA(at<void*>(p,8),&g_156fa78) ? p : nullptr;
}

// @func 0x00093280
void sub_0093280(Character* p,bool reset) {
    I32 mode=0;
    if (!reset) {
        auto block=at<void*>(p,0x600);
        auto info=at<void*>(block,0x10);
        U64 id=info ? at<U64>(info,0x10) : 0;
        if (info && (id==g_1512b58 || id==g_1512b60)) {
            switch (at<U32>(block,0x2e4)) {
            case 0xac710203: mode=10; break;
            case 0xac710200:
                mode=sub_019da60(entry(actions(p),8)) ? 2 : 1+sub_019d960(entry(actions(p),8));
                break;
            }
        } else mode=info && id==g_1512b88 ? 7 : 5+slot<bool>(p,0x750);
    }
    sub_07bec40(p,mode);
}
static I32 frame(Character* p) { return at<I32>(at<void*>(p,0xb0),0x10); }

// @func 0x00093340
Unk_ProcessFrames sub_0093340(Character* p) {
    Unk_ProcessFrames f;
    f.m_value=slot<bool>(p,0x750) ? frame(p)-at<I32>(p,0xaf0) : 0xc0000000;
    return f;
}

// @func 0x00093380
void sub_0093380(Character* p) {
    slot<void>(gestures(p),0x50);
    if (slot<bool>(p,0x750)) {
        if (!at<U8>(p,0xaf4)) {
            at<U8>(p,0xaf4)=1;
            at<I32>(p,0xaf0)=frame(p);
        }
    } else {
        at<U8>(p,0xaf4)=0;
    }
}

// @func 0x000933e0
void sub_00933e0(Character* p) {
    if (auto a=actions(p)) {
        auto update=[](void* c) { if (c) slot<void>(c,0x50); };
        update(slot<void*>(a,0x30));
        update(entry(a,0x78));
        update(entry(a,0x18));
        update(slot<void*>(a,0x50));
    }
    if (auto c=sub_07dcc00(p))
        if (auto l=sub_09fad80(c)) sub_09fe4c0(l,sub_0093490,gestures(p));
}

// @func 0x00093490
bool sub_0093490(Unk_AnimStateInstance* i,Unk_AnimStateLayer*,void* ctx) {
    slot<void>(ctx,0x28,i);
    return true;
}

// @func 0x000934b0
bool sub_00934b0(Character* p) {
    auto a=actions(p);
    auto first=entry(a,0x78);
    bool any=slot<bool>(entry(a,0x18),0x60);
    any|=slot<bool>(slot<void*>(a,0x68),0x68);
    any|=slot<bool>(entry(a,0x90),0x68);
    if (first) any|=slot<bool>(first,0x68);
    if (auto c=entry(a,0xa0)) any|=slot<bool>(c,0x68);
    any|=sub_0870fc0(p);
    if (auto c=entry(a,0xa8)) any|=slot<bool>(c,0xd0);
    any|=slot<bool>(slot<void*>(a,0x68),0x198);
    if (any) sub_0869230(p);
    return any;
}

// @func 0x000935d0
bool sub_00935d0(Character*) { return false; }

// @func 0x000935e0
bool sub_00935e0(Character* p) {
    auto c=entry(actions(p),0x30);
    // Q14: nested if; the && chain compiles to a branch-free tail.
    if (c && slot<bool>(c,0x118)) {
        if (slot<bool>(c,0x120)) return true;
    }
    return false;
}

// @func 0x00093630
bool sub_0093630(Character* p) {
    Unk_NavMask mask{};   // built with set() at run time in the image (vmovq/vpslldq)
    mask.set(0);
    mask.set(5);
    return !sub_0874b10(actions(p),&mask);
}

// @func 0x00093670
bool sub_0093670(Character* p) {
    auto c=entry(actions(p),0x30);
    const bool active=c && slot<bool>(c,0x118) && slot<bool>(c,0x128);
    return (at<U32>(g_15207a0,0x18)==2) | active;   // both sides are always evaluated [V 0x936ae]
}

// @func 0x000936d0
// Virtual (slot 0x147f398); the Npc override 0xa1650 forwards its Process* argument in rsi [V 0xa16bd],
// unused here.
bool sub_00936d0(Character* p, Process*) {
    if (g_15dee08[0x32] || (at<U8>(p,0x5f1)&0x20)) return false;
    auto a=actions(p);
    if (!a || slot<bool>(p,0xa58)) return false;
    bool x=slot<bool>(slot<void*>(a,0x38),0x60);
    bool y=slot<bool>(entry(a,0x20),0x60);
    if (sub_08749e0(a) && !x && !y) return false;
    if (slot<bool>(p,0x868) || sub_0870fc0(p)) return false;
    U8 faction=at<U8>(p,0x178);
    return !g_1645f10.sub_07ce550(faction,sub_0062b50(0));
}

// @func 0x000937c0
bool sub_00937c0(Character* p) {
    auto a=actions(p);
    if (!a) return false;
    bool x=slot<bool>(entry(a,0x20),0x60);
    return (!sub_08749e0(a) || x) && !slot<bool>(p,0x868) && !sub_0870fc0(p);
}

// @func 0x00093830
bool sub_0093830(Character* p) {
    auto a=actions(p);
    return a && slot<bool>(slot<void*>(a,0x68),0x130);
}

// @func 0x00093860
bool sub_0093860(Character* p,void* x,void* y,void* z) {
    return !sub_0870fc0(p) && slot<bool>(slot<void*>(actions(p),0x60),0x128,x,y,z);
}

// @func 0x000938b0
void sub_00938b0(Character* p) {
    auto a=actions(p);
    slot<bool>(entry(a,0x18),0x60);
    slot<bool>(slot<void*>(a,0x68),0x68);
    if (auto c=entry(a,0xa0)) slot<bool>(c,0x68);
    sub_0870fc0(p);
    if (auto c=entry(a,0xa8)) slot<bool>(c,0xd0);
}

// @func 0x00093930
U64 sub_0093930(Character* p,U64 arg) { return p->NdGameObject::vf_5c0(arg); }

#define GAME_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/agent/game-character.cpp"

// @func 0x00093940
void sub_0093940(Character* p,void* anim) {
    auto add=[&](U32 id,U32 mode,U32 priority) { sub_09f8a20(anim,id,mode,priority,2); };
    add(0x2dcf3713,1,5);
    add(0xd7d78739,1,6);
    U64 key=0xdaed727876655cc5ULL;
    U32 x=slot<U32>(p,0xb00);
    U32 y=slot<U32>(p,0xaf8);
    U32 z=slot<U32>(p,0xb08);
    Unk_AnimStateLayerParams params;
    sub_09f8590(&params);
    params.m_mode=1;
    params.m_priority=14;
    params.m_08=x;
    params.m_0c=y;
    params.m_10=z | (U64(0x20000)<<32);
    params.m_28=2;
    params.m_20=uintptr_t(&key);
    at<U8>(&params,0x34)=at<U8>(&params,0x35)=1;
    sub_09f8b50(anim,0x7339d08c,&params);
    if ((at<U8>(p,0xad9)&0x18)==0x18) {
        sub_09f8c60(anim,0x4f0cff90,1,502);
        sub_09f8d80(anim,0xdd631c58,1,500);
    }
    add(0x17cb984d,1,19);
    if (at<U8>(p,0xad9)&2) {
        add(0x5a3d445e,1,29);
        add(0xa0e45840,1,27);
        add(0xf39e5c5f,2,18);
        add(0xa9e90e01,1,40);
        add(0xdc01ed50,2,41);
        add(0x1c72996e,1,26);
        sub_09f8ea0(anim,0x388a0699,1,13);
        add(0x94bb3775,1,2);
        if (slot<bool>(p,0xbd8)) {
            add(0xb398a513,2,16);
            add(0xd2a2d53d,1,17);
            add(0xb759b8a4,2,16);
            add(0xd663c88a,1,17);
        }
        if (at<U8>(p,0x494)&2) {
            add(0x35727510,2,15);
            add(0x5efe0bc2,2,16);
            add(0xced91371,1,17);
        }
    }
    if (g_15dee08[0x32]) sub_09f8ea0(anim,0x7efa5a21,1,15);
    RECON_ASSERTF(gestures(p),"m_pGestureController",GAME_FILE,"AllocateAnimationLayers",0x250,"GestureController must be created by the time we execute GameCharacter::AllocateAnimationLayers");
    slot<void>(gestures(p),8,anim);
}

// @func 0x00093d00
void sub_0093d00(Character* p,void* anim) {
    sub_09f5120(sub_09f9460(anim,0x17cb984d,1,19), 0, 0, 1);
    if (at<U8>(p,0xad9)&2) {
        if (at<U8>(p,0x494)&2) {
            sub_09f9c90(anim,0x35727510);
            sub_09f9c90(anim,0x5efe0bc2);
            sub_09f9c90(anim,0xced91371);
        }
        sub_09f5120(sub_09f9c90(anim,0x1c72996e), 0, 0, 1);
        sub_09f5120(sub_09f9c90(anim,0xa0e45840), 0, 0, 1);
        sub_09f5120(sub_09f9c90(anim,0xf39e5c5f), 0, 0, 1);
        auto data=new Unk_14eb448(p);
        at<void*>(p,0x938)=data;
        sub_09f5120(sub_09fa580(anim,0x388a0699,data), 1, 0, 1);
        sub_09f9c90(anim,0x5a3d445e);
        sub_09f9c90(anim,0xa9e90e01);
        sub_09f9c90(anim,0xdc01ed50);
    }
    if (g_15dee08[0x32]) {
        U32 type=at<U32>(p,0x30)==0x72294e11 ? 2 : 1;
        auto net=operator new(0xb1d0);
        sub_0095410(net,slot<const char*>(p,0x30),type,0x1a1c52d3,0,0xc777f305,p,200);
        at<void*>(p,0x5e8)=net;
        sub_09fa580(anim,0x7efa5a21,net);
    }
    RECON_ASSERTF(gestures(p),"m_pGestureController",GAME_FILE,"CreateAnimationLayers",0x28d,"GestureController must be created by the time we execute GameCharacter::CreateAnimationLayers");
    slot<void>(gestures(p),0x10,anim);
}

// @func 0x00093f60
Locator sub_0093f60(Character* p) {
    Locator result=sub_086b930(p);
    if (auto pack=slot<Unk_ActionPack*>(p,0x850)) {
        if (at<U32>(pack,8)==0xac710203)
            if (auto other=sub_008f480(pack)) result.m_rot=slot<Locator>(other,0x728).m_rot;
    } else {
        auto other=slot<void*>(p,0x718);
        if (actions(p) && slot<void*>(actions(p),0x48) && other && slot<bool>(p,0x750))
            result.m_rot=slot<Locator>(other,0x728).m_rot;
    }
    return result;
}

// @func 0x00094020
bool sub_0094020(Character* p) { return at<U8>(p,0xad9)&0x20; }

// @func 0x00094030
bool sub_0094030(Character* p) { return at<U8>(p,0xad9)&2; }

// @func 0x00094040
bool sub_0094040(Character* p) { return at<U8>(p,0xad9)&1; }

// @func 0x00094050
// The image tail-calls vf_370, so the result is the same U64 type.
U64 sub_0094050(Character* p) {
    return speech(p) ? (U64)speech(p) : p->NdGameObject::vf_370();
}

// @func 0x00094070
void* sub_0094070(Character* p) {
    auto mod=sub_0a0d160(slot<Unk_JointModifiers*>(p,0x308),1);
    return mod ? slot<void*>(mod,0x68) : nullptr;
}

// @func 0x000940a0
const void* sub_00940a0(Character* p) {
    auto mod=slot<const Unk_JointModifiers*>(p,0x310)->GetModifier(1);
    return mod ? slot<const void*>((void*)mod,0x70) : nullptr;
}
void scriptedCtor(void*) __asm__("_ZN21Unk_ScriptedAnimationC2Ev");

// @func 0x000940d0
void* sub_00940d0(Character*) {
    auto obj=operator new(16);
    scriptedCtor(obj);
    return obj;
}
struct Unk_CharacterDefaults { U8 data[0xb0]; Unk_CharacterDefaults() {} };

// @func 0x00094100
Unk_CharacterDefaults sub_0094100(Character*) {
    Unk_CharacterDefaults out;
    __builtin_memset(&out,0,sizeof(out));
    at<float>(&out,0)=11;
    _mm_storeu_ps(&at<float>(&out,0x30),_mm_setr_ps(2,5,30,5));
    at<U32>(&out,0x40)=20;
    _mm_storeu_ps(&at<float>(&out,0x44),_mm_setr_ps(.95f,1.35f,.5f,.5f));
    at<float>(&out,0x54)=.25f;
    at<float>(&out,0x5c)=1.5f;
    at<float>(&out,0x60)=2;
    at<float>(&out,0x64)=1.5f;
    at<float>(&out,0x7c)=1.5f;
    at<float>(&out,0x80)=1;
    at<I32>(&out,0x88)=at<I32>(&out,0x8c)=-1;
    at<U8>(&out,0x90)=1;
    at<float>(&out,0x98)=10;
    at<float>(&out,0x9c)=90;
    at<float>(&out,0xa4)=3;
    at<float>(&out,0xa8)=8;
    at<float>(&out,0xac)=360;
    return out;
}

// @func 0x000941e0
void sub_00941e0(Character* p,U32 id) {
    if (auto obj=slot<void*>(p,0x718)) {
        alignas(32) U8 params[0xa0]={};
        at<Unk_ProcessHandleRec*>(params,0x20)=p->m_pHandle;
        at<U32>(params,0x28)=p->field_8c;
        at<U32>(params,0x40)=at<U32>(params,0x44)=id;
        _mm_storeu_ps(&at<float>(params,0x48),_mm_setr_ps(0,1,0,1));
        at<U16>(params,0x58)=0x420;
        at<__m128>(params,0x70)=_mm_setr_ps(0,0,0,1);
        slot<void>(obj,0x6d0,0,params);
    }
}

// @func 0x000942a0
void sub_00942a0(Character* p) { p->NdGameObject::vf_5e8(); }

bool sub_04aefd0(Character*);
static __m128 unit3(__m128 v,__m128 fallback) {
    auto d=UnkV_Dot3(v,v);
    return _mm_blendv_ps(fallback,v*UnkV_RsqrtNR(d),_mm_cmpgt_ps(d,_mm_set1_ps(1.e-30f)));
}

// @func 0x000942b0
void sub_00942b0(Character* p) {
    Character* other=GetPlayer(0);
    if (!other || !sub_04aefd0(other)) return;
    float radius=sub_0094620(&at<RigidBodyHandle>(p,0xae0));
    float fallback=sub_0870f40(p,false);
    if (!(radius>0)) radius=fallback;
    __m128 a=_mm_blend_ps(sub_07dcbe0(p).m,_mm_set1_ps(radius),8);
    __m128 b=_mm_blend_ps(sub_07dcbe0(other).m,_mm_set1_ps(.4f),8);
    __m128 diff=b-a;
    if (_mm_cvtss_f32(UnkV_Dot3(diff,diff))>(radius+.4f)*(radius+.4f)) return;
    auto start=at<BoundFrame>(other,0xd0).GetLocatorWs().m_pos;
    auto delta=a+unit3(diff,_mm_set_ss(1))*UnkV_Splat3(a+b)-b;
    if ((at<U8>(p,0x494)&2) && (at<U8>(p,0x578)&1) && slot<bool>(at<void*>(other,0x1198),0x58)) {
        auto n=_mm_xor_ps(at<__m128>(p,0x590),_mm_set1_ps(-0.f));
        delta=n*UnkV_Dot3(delta,n);
    }
    Unk_Vec4 end=start.m+delta;
    auto collision=(Unk_NdPlayerCollision*)((U8*)other+0x1e30);
    other->sub_07cde20(sub_07fce40(collision,&start,&end,sub_07f9950(collision),false,p,false));
    Unk_BoxedValue r, args[4]={};
    sub_0a71ca0(&r,nullptr,0,0x1b827c31,other->m_pHandle,other->field_8c,args,args+1,args+2,args+3);
}

// @func 0x00094620
float sub_0094620(RigidBodyHandle* h) {
    auto b=h->ToBody();
    if (!b) return -1;
    sub_08e4320();
    auto shape=at<void*>(at<void*>(sub_0a6c270(b),0x40),0x20);
    float r=at<U8>(shape,0xc)==4 ? at<float>(shape,0x18) : -1;
    sub_08e43c0();
    return r;
}

// @func 0x00094680
void sub_0094680(Character*) {}

// @func 0x00094690
void sub_0094690(Character* p,void* event) {
    U64 response=gestures(p) ? slot<U64>(gestures(p),0x20,event) : 0;
    if (!(response&255)) return sub_06d1ff0(p,event);
    if (response>>32) {
        at<U32>(event,0x18)=response>>32;
        at<U32>(event,0x24)=3;
    } else {
        at<bool>(event,0x18)=response&0xff00;
        at<U32>(event,0x24)=1;
    }
}

// @func 0x00094720
U32 sub_0094720(Character*) { return 0xfff; }

// @func 0x00094730
Unk_NavActions* sub_0094730(Character*) {
    auto a=new Unk_NavActions(0x1d);
    *(void***)a=vt_1493e98+2;
    return a;
}

// @func 0x00094770
U32 sub_0094770(Character*) { return 0x5d2424dc; }

// @func 0x00094780
void sub_0094780(Character*) {}

static __m128 cross3(__m128 a,__m128 b) {
    return _mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9);
}
static __m128 rotate3(__m128 q,__m128 v) {
    auto t=cross3(q,v);
    auto delta=UnkV_Splat3(q)*t+cross3(q,t);
    return v+(delta+delta);
}
static Unk_PotentialTargets* targets() {
    RECON_ASSERT(g_161f5c0,"s_pAiPotentialTargets","../../shared/src\\ailib/util/potential-targets.h","Get",0x17);
    return g_161f5c0;
}
// Resolve overlapping target spheres in the character's parent space. Every
// contact is reported. The result flag only includes motion against forward.

// @func 0x00094790
Unk_Vec4 sub_0094790(Character* p,const Unk_Vec4& from,const Unk_Vec4& to,
                         const Unk_Vec4& radius,bool* blocked) {
    Locator loc=*at<BoundFrame>(p,0xd0).GetParentSpace();
    Unk_Vec4 result=to;
    U32 count=targets()->m_numTargets;
    bool hit=false;
    if (count) {
        auto q=loc.m_rot.m;
        auto inverse=_mm_xor_ps(q,_mm_setr_ps(-0.f,-0.f,-0.f,0));
        auto world=loc.m_pos.m+rotate3(q,to.m);
        auto zero=_mm_setzero_ps();
        auto dir=unit3(_mm_blend_ps(to.m-from.m,zero,10),zero);
        auto forward=rotate3(inverse,_mm_setr_ps(0,0,1,0));
        bool back=_mm_cvtss_f32(UnkV_Dot3(dir,forward))<-.5f;
        U32 id=p->field_8c;
        for (U32 i=0;i<count;++i) {
            auto& t=targets()->m_pTargets[i];
            if ((t.m_flags&0x13)!=0x11 || t.m_processId==id) continue;
            auto pos=_mm_loadu_ps((const float*)&t.m_locPosWs);
            auto d=pos-world;
            auto reach=radius.m+_mm_set1_ps(((const float*)&t.m_sphere)[3]);
            if (_mm_movemask_ps(_mm_cmplt_ps(UnkV_Dot3(d,d),reach*reach))!=15) continue;
            auto local=rotate3(inverse,pos-loc.m_pos.m);
            result.m=local+unit3(to.m-local,_mm_set_ss(1))*(reach+_mm_set1_ps(.01f));
            hit|=back;
            auto& h=targets()->m_pHandles[i];
            if (auto other=Unk_ProcessFromHandle(h.m_pRec,h.m_id)) slot<void>(p,0xbb8,other);
        }
    }
    *blocked=hit;
    return result;
}


// @func 0x00094d40
void* sub_0094d40(Character* p) { return at<void*>(p,0x5e8); }

// @func 0x00094d50
const void* sub_0094d50(Character* p) { return at<void*>(p,0x5e8); }

// @func 0x00094d60
bool sub_0094d60(Character* p) {
    if (auto key=slot<Unk_NavIndex*>(p,0x850)) {
        auto action=sub_0874a50((Unk_NavActionLookup*)actions(p),key);
        if (action && slot<bool>(action,0xe0)) return true;
    }
    return slot<bool>(gestures(p),0xb0);
}

// @func 0x00094dc0
bool sub_0094dc0(Character* p,const Unk_Vec4& point) {
    if (!slot<bool>(p,0x750)) return false;
    auto a=slot<Unk_Vec4>(p,0x9a0);
    auto dir=unit3(sub_086b5d0(p).m-a.m,_mm_setzero_ps());
    return sub_0c74440(point,a,a.m+dir*_mm_set1_ps(1000));
}
static ProcessSnapshot* checkedSnapshot(Process* p) {
    if (!p || !p->field_80 || !sub_0a73a90((ProcessSnapshot*)p->field_80)) return nullptr;
    return sub_0093240((ProcessSnapshot*)p->field_80);
}

// @func 0x00094eb0
bool sub_0094eb0(Character* p) {
    auto s=checkedSnapshot(p);
    RECON_ASSERT(s,"pGameCharacterSnapshot",GAME_FILE,"HasFirearm",0x415);
    return at<U8>(s,0x6d9)&1;
}

// @func 0x00094f50
bool sub_0094f50(Character* p) {
    auto s=checkedSnapshot(p);
    RECON_ASSERT(s,"pGameCharacterSnapshot",GAME_FILE,"HasFirearmInHand",0x41d);
    return at<U8>(s,0x6d9)&2;
}

// @func 0x00094ff0
bool sub_0094ff0(Character* p) {
    auto nav=(Unk_NavCharacter*)p;
    auto cover=sub_00c81c0(sub_0868840(nav));
    return sub_08682a0(nav)==2 || (cover && at<I32>((void*)cover,0xc4)>1);
}

// @func 0x00095040
bool sub_0095040(Character* p) { return !slot<bool>(p,0x668); }

// @func 0x00095060
void sub_0095060(RigidBodyHandle* out,RigidBody* body) {
    sub_0909670(body,6);
    sub_0909800(body,0x4012300);
    RigidBodyHandle h;
    sub_0a6dec0(&h,body);
    out->m_pBody=h.m_pBody;
    out->m_id=h.m_id;
}

// @func 0x000950b0
Unk_TypeRecord* sub_00950b0() { return &g_156fa78; }

// @func 0x000950c0
ProcessSnapshot* sub_00950c0(ProcessSnapshot* p) {
    return p && Unk_TypeRecordIsA(at<void*>(p,8),&g_156fa78) ? p : nullptr;
}
// Base implementations, including constant and empty virtuals verified at
// their individual entry points in the GameCharacter vtable.

// @func 0x00095100
void* sub_0095100(Character* p) { return gestures(p); }

// @func 0x00095110
Unk_JointModifiers* sub_0095110(Character* p) { return at<Unk_JointModifiers*>(p,0x618); }

// @func 0x00095120
const Unk_JointModifiers* sub_0095120(Character* p) { return at<Unk_JointModifiers*>(p,0x618); }

// @func 0x00095130
void* sub_0095130(Character* p) { return (U8*)p+0x6f8; }

// @func 0x00095140
void* sub_0095140(Character* p) { return at<void*>(p,0x6e0); }

// @func 0x00095150
bool Character::vf_6d0() { return !slot<bool>(this,0x6c0); }

// @func 0x00095170
U64 Character::vf_780() { return 0; }

// @func 0x00095180
U64 Character::vf_788() { return 0; }

// @func 0x00095190
Locator sub_0095190(Character* p) {
    float y=at<float>(p,0x114)-at<float>(p,0x954);
    return Locator(_mm_setr_ps(0,y,0,y),_mm_setr_ps(0,0,0,1));
}

// @func 0x000951c0
Unk_Vec4 sub_00951c0(Character* p) { return at<Unk_Vec4>(p,0x710); }

// @func 0x000951d0
U32 Character::vf_8c8(U64) { return 0; }

// @func 0x000951e0
bool sub_00951e0(Character*) { return false; }

// @func 0x000951f0
bool sub_00951f0(Character*) { return false; }

// @func 0x00095200
bool sub_0095200(Character*) { return false; }

// @func 0x00095210
I32 sub_0095210(Character* p) { return sub_008ee00(sub_086a2e0((Unk_NavCharacter*)p)); }

// @func 0x00095230
Unk_Vec4 sub_0095230(Character* p) { return at<Unk_Vec4>(p,0x970); }

// @func 0x00095240
bool sub_0095240(Character*) { return false; }

// @func 0x00095250
bool sub_0095250(Character*) { return false; }

// @func 0x00095260
bool sub_0095260(Character*) { return false; }

// @func 0x00095270
Unk_Vec4 sub_0095270(Character*) { return _mm_setzero_ps(); }

// @func 0x00095280
float sub_0095280(Character*) { return .25f; }

// @func 0x00095290
bool sub_0095290(Character*) { return false; }

// @func 0x000952a0
bool sub_00952a0(Character*) { return false; }

// @func 0x000952b0
void sub_00952b0(Character*) {}

// @func 0x000952c0
bool sub_00952c0(Character*) { return false; }

// @func 0x000952d0
void sub_00952d0(Character*) {}

// @func 0x000952e0
Locator sub_00952e0(Character*,const Locator& loc) { return loc; }

// @func 0x00095300
void sub_0095300(Character*) {}

// @func 0x00095310
bool sub_0095310(Character*) { return false; }

// @func 0x00095320
bool sub_0095320(Character*) { return false; }

// @func 0x00095330
bool sub_0095330(Character*) { return false; }

// @func 0x00095340
const char* sub_0095340(Character*) { return ""; }

// @func 0x00095350
bool sub_0095350(Character*) { return false; }

// @func 0x00095360
void sub_0095360(Character*) {}

// @func 0x00095370
void sub_0095370(Character*) {}

// @func 0x00095380
U32 sub_0095380(Character*) { return 8; }

// @func 0x00095390
U32 sub_0095390(Character*) { return 3; }

// @func 0x000953a0
U32 sub_00953a0(Character*) { return 256; }

// @func 0x000953b0
bool sub_00953b0(Character*) { return false; }

// @func 0x000953c0
bool sub_00953c0(Character*) { return true; }

// @func 0x000953d0
Unk_Vec4 sub_00953d0(Character*,const Unk_Vec4& pos) { return pos; }

// @func 0x000953e0
void sub_00953e0(Character*,Process*) {}

// @func 0x000953f0
bool sub_00953f0(Character*) { return false; }

// @func 0x00095400
bool sub_0095400(Character* p) { return at<U8>(p,0x494)&2; }

extern void* vt_14b0218[];
void sub_0407800(void*);
void sub_038ed60(void*);
void sub_038f060(void*);
namespace Unk_AnimPlayback { struct AnimList; }
void sub_038f040(Unk_AnimPlayback::AnimList*);

// @func 0x00095410
void sub_0095410(void* obj,const char* name,U32 type,U32 key,U32 x,U32 y,Process* owner,U32 size) {
    *(void***)obj=vt_14b0218+2;
    at<Unk_ProcessHandleRec*>(obj,0x68)=owner ? owner->m_pHandle : nullptr;
    at<U32>(obj,0x70)=owner ? owner->field_8c : 0;
    at<const char*>(obj,0x78)=name;
    at<U32>(obj,0x80)=type;
    at<U32>(obj,0x84)=key;
    at<U32>(obj,0xc8)=size;
    for (int i=0;i<6;++i) sub_0407800((U8*)obj+0xe0+i*0x1d20);
    sub_00954f0((U8*)obj+0xafa8);
    at<U32>(obj,0xb1c0)=x;
    at<U32>(obj,0xb1c4)=y;
    sub_038ed60(obj);
    sub_038f060(obj);
}

// @func 0x000954f0
void sub_00954f0(void* list) {
    for (int i=0;i<22;++i) {
        auto item=(U8*)list+i*0x18;
        at<U32>(item,0)=0;
        at<U64>(item,8)=0;
        at<U32>(item,0x10)=0;
        at<U16>(item,0x14)=1;
    }
    sub_038f040((Unk_AnimPlayback::AnimList*)list);
}
static Unk_StaticWord g_156f9e4(0);

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x00095880 sym=_GLOBAL__sub_I_game_character.cpp
struct Unk_Init104 {
    Unk_Init104() {
        auto reg=[](Unk_TypeRecord& r,const char* name,const char* base,U32 bytes,Unk_TypeCreateFn create) {
            U32 id=StringToStringId(name,true);
            sub_0beb8e0(&r,(void*)name,id,create,bytes,StringToStringId(base,true));
            __cxa_atexit((void(*)(void*))sub_0bebaa0,&r,g_1520448);
        };
        reg(g_156f9e8,"GameCharacter","AiCharacter",0x10000,GameCharacter_TypeFactory);
        reg(g_156fa78,"GameCharacterSnapshot","AiCharacterSnapshot",0x6e0,nullptr);
    }
} s_init104;
}  // namespace
