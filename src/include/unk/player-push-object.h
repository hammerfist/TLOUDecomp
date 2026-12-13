// TU 490. Push controller 0x14baba8, collision slot +0x58 TU 525, action +0xa8 TU 542.
#pragma once
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/game-interactable.h"
#include "unk/gamelib-player.h"
#include "unk/anim-layer.h"
#include "unk/ndphys.h"

struct Unk_PushJob {
    U8 data[0xd0];
    Unk_PushJob() { sub_0936f00((Unk_CastJob*)data); }
    ~Unk_PushJob() { sub_0927c10((Unk_CastJob*)data); }
};
struct Unk_PushCtrl : MoveActionController {
    ~Unk_PushCtrl() override;
    void vf_10(Character*,PlayerMoveSequencer*) override;
    void vf_18(intptr_t,uintptr_t,uintptr_t) override;
    virtual void vf_30(Process*);
    virtual void vf_38(void*);
    virtual void vf_40();
    virtual void vf_48();
    virtual bool vf_50(const Unk_Vec4*,const Unk_Vec4*);
    virtual void vf_58();
    virtual void vf_60();
    virtual void vf_68();
    virtual U32 vf_70();
    virtual void vf_78(void*,bool);
    virtual PushObject* vf_80();
    virtual PushObject* vf_88();
    virtual void vf_90(Process*);
    virtual bool vf_98();
    virtual bool vf_a0();
    virtual bool vf_a8(void*);
    virtual Unk_MoveAction* vf_b0();
    virtual Unk_MoveAction* vf_b8();
    virtual bool vf_c0();
    virtual bool vf_c8();
    virtual bool vf_d0();
    virtual bool vf_d8();
    virtual Process* vf_e0();
    virtual void vf_e8(Process*);
    virtual void vf_f0();
    virtual bool vf_f8();
    virtual void vf_100(bool);
    Unk_ProcessHandle object, weight;
    U8 pad_148[0x18];
    Unk_PushJob job0;
    U8 pad_230[0x70];
    Unk_PushJob job1;
    U8 pad_370[0x1b0];
    BoundFrame target;
    U8 pad_580[0x28];
    Unk_ArmIkChain arms[2];
    U8 pad_648[0x18];
    Unk_ProcessHandle other;
    bool enabled;
    U8 pad_671[15];
};
static_assert(sizeof(Unk_PushCtrl)==0x680,"push controller size");
void* operator new(size_t);
void* operator new(size_t,void*);
void sub_02dd6d0(PushObject*,Character*);
void sub_04a62c0(Character*);
U32 sub_05383f0(Character*);
extern Unk_StateRecord g_15ea928,g_15ea948;

void sub_0472bc0(void*,bool);
void sub_02dd480(PushObject*,Character*);
void sub_0537d60(void*,const BoundFrame*,float);
void sub_05384a0(void*,const BoundFrame*,PushObject*);
void sub_0477300(void*) __asm__("_ZN11Unk_14b7a18C1Ev");
void sub_0477350(void*,Character*,const Unk_Vec4&,float) __asm__("_ZN11Unk_14b7a1811sub_0477350EP9CharacterRK8Unk_Vec4f");
void sub_04773b0(void*,Character*,Unk_PlayerJoypad*) __asm__("_ZN11Unk_14b7a1811sub_04773b0EP9CharacterP16Unk_PlayerJoypad");
bool sub_09df520(Unk_AnimStateLayer*,U32,void*,void*,void*,U32,bool);
struct Unk_SsManager;
void sub_0777390(Unk_SsManager*,U32,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*);

void sub_04b0b80(Character*);
bool sub_04b0bf0(Character*);
bool sub_04b0dc0(Character*,const Unk_Vec4&,float);
void sub_02982a0(Process*,const void*,bool,float);
extern void* const g_1512d18;
extern void* const g_1512b40;
void sub_0497ae0(void*,U32,float) __asm__("_ZN11Unk_14b8d10C2Ejf");
void initPushUpdate(void*,U32,const BoundFrame*,int,float,float) __asm__("_ZN11Unk_14b7fe0C2EjPK10BoundFramebff");
extern void* vt_014b9088[];

void sub_0538460(Unk_MoveAction*,const Unk_Vec4&,float,float,float);
void sub_0538d80(Unk_PushCtrl*,PushObject*,BoundFrame*);
void sub_05390e0(Unk_PushCtrl*,PushObject*);
float sub_04777c0(const void*) __asm__("_ZNK11Unk_14b7a1811sub_04777c0Ev");
float sub_0477620(const void*) __asm__("_ZNK11Unk_14b7a1811sub_0477620Ev");
bool sub_04c5300(float);
bool sub_04c5360(float);

Clock* sub_0a74fc0();
float sub_0477520(Unk_Vec4,const Process*);
void sub_0517520(Unk_PushCtrl*,Character*,PushObject*,const Unk_Vec4&);
void sub_0517630(Unk_PushCtrl*,Character*,PushObject*,float);
void sub_02e25a0(PushObject*,U32,const Unk_Vec4*,const Unk_Vec4*,float,float,float);
void sub_02dde40(PushObject*);

void sub_049a3e0(void*,void*) __asm__("_ZN16Unk_CommonAction5vf_28EPv");
void sub_049a4b0(void*,Character*) __asm__("_ZN16Unk_CommonAction5vf_38EPv");
extern void* vt_014bd8e0[];
extern void* vt_014bd950[];
Locator sub_02dae70(PushObject*,Character*);
void* sub_09f9630(void*);
float sub_0566470(void*,Character*,int,float,float,float);
void sub_05667c0(void*,Character*,float);
float sub_04c63c0(float);
float sub_04c63e0(float);

bool sub_04c6920(Unk_PushCtrl*,Locator*);
inline __m128 rotate490(__m128 v,__m128 q)
{
    auto perm = [](__m128 x) { return _mm_permute_ps(x,9); };
    auto cross = perm(v)*q-v*perm(q);
    auto correction = UnkV_Splat3(q)*perm(cross)+perm(q*perm(perm(cross))-perm(q*cross));
    return correction+correction+v;
}
inline __m128 compose490(__m128 q,__m128 r)
{
    auto n = _mm_setzero_ps()-q;
    auto x = _mm_shuffle_ps(q,n,0x1b);
    auto y = _mm_shuffle_ps(_mm_blend_ps(n,q,9),_mm_blend_ps(n,q,9),0x4e);
    auto z = _mm_permute_ps(_mm_blend_ps(n,q,10),0xb1);
    return ((UnkV_Splat3(r)*q+UnkV_Splat0(r)*x)+UnkV_Splat1(r)*y)+UnkV_Splat2(r)*z;
}
