// TU 544. Controller vtable 0x14bdb60, state vtable 0x14bdd18.
#pragma once
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/game-net.h"
#include "unk/game-object.h"
#include "unk/gamelib-player.h"
#include "unk/anim-layer.h"
#include "unk/ndlib-io.h"

struct Unk_HitCtrl : MoveActionController {
    ~Unk_HitCtrl() override;
    void vf_10(Character*,PlayerMoveSequencer*) override;
    void vf_18(intptr_t,uintptr_t,uintptr_t) override;
    virtual void vf_30();
    virtual void vf_38();
    virtual void vf_40(const U32*);
    virtual bool vf_48();
    virtual bool vf_50();
    virtual void vf_58(float);
    virtual void vf_60(Unk_NetAttack*);
    virtual bool vf_68();
    virtual bool vf_70();
    virtual bool vf_78();
    virtual Unk_ProcessFrames vf_80(); // sret in RDI, controller in RSI [V 0x540870]
    virtual bool vf_88();
    virtual void vf_90(U32,bool,float);
    virtual void vf_98();
    I32 stamp, start, last;
    U8 pad_134[0x28];
    U8 bits;
    U8 pad_15d[0x13];
    bool mode;
    U8 pad_171[15];
};
static_assert(sizeof(Unk_HitCtrl)==0x180,"hit ctrl");
void* operator new(size_t);
void* operator new(size_t,void*);
void operator delete(void*) noexcept;
void sub_053d9b0(void*,NetCharacter*,Unk_NetAttack*,bool);
const U32* sub_053f170(void*,Unk_NetAttack*,U32);
class Unk_14bdb10;
class Unk_0539780;
class Unk_14bda88;
Unk_14bda88* sub_0539660(Unk_14bdb10*,Unk_0539780*);
void sub_0472bc0(void*,bool);
bool sub_04b14c0(Character*);
const void* LookupPointer(U32);
bool sub_09c6e60(const AnimLayer*);
void sub_049a3e0(void*,void*) __asm__("_ZN16Unk_CommonAction5vf_28EPv");
void sub_0497b10(void*,Character*) __asm__("_ZN11Unk_14b8d105vf_08EP9Character");
extern void* const g_1512c00;
extern void* const g_1512c10;
extern void* vt_014bdb38[];
extern Unk_StateRecord g_15f7618;
extern U32 g_15f7100;
extern bool g_15f7610,g_15f7611,g_15f7612;
extern char g_15f7510[];
char* sub_053e740(U16);


extern void* vt_014bdca8[];
extern void* vt_014bdc38[];
void* sub_09f9630(void*);
void sub_0541670(void*,Character*,bool);
void sub_0541750(void*,Character*,U32,U32,bool);


U16 sub_046eef0(Character*);
int sub_053e130(void*,NetCharacter*,Unk_NetAttack*,Unk_Vec4*);

void* LookupPointerOrDefault(U32,void*);
U32 sub_0c6f800();
void sub_0497c80(void*,U32,U32,const BoundFrame*,bool,bool,float,float,float)
    __asm__("_ZN11Unk_14b8da8C2EjjPK10BoundFramebbfff");
extern void* vt_014b91d0[];
extern void* vt_014bdcf0[];
bool sub_04a5810(Character*);

void sub_0497ae0(void*,U32,float) __asm__("_ZN11Unk_14b8d10C2Ejf");
extern void* vt_014bdc10[];
extern void* vt_01476240[];
void sub_003c350(void*,int);
void sub_003c7e0(void*);
bool sub_03ff380(void*,Character*);
