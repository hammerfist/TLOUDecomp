// TU 504. Player state registrations and controller 0x14bb730.
#pragma once
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/gamelib-player.h"
#include "unk/game-net.h"
#include "unk/ndphys.h"
#include "unk/anim-layer.h"

struct Unk_DeathCtrl : MoveActionController {
    ~Unk_DeathCtrl() override;
    void vf_10(Character*,PlayerMoveSequencer*) override;
    void vf_18(intptr_t,uintptr_t,uintptr_t) override;
    virtual void vf_30();
    virtual void vf_38();
    virtual void vf_40(const char*);
    virtual void vf_48();
    virtual void vf_50(bool);
    virtual bool vf_58();
    virtual void vf_60(Unk_NetAttack*);
    virtual void vf_68();
    virtual void vf_70(U32);
    virtual void vf_78();
    virtual void vf_80(bool, float);
    virtual void vf_88();
    virtual void vf_90();
    virtual void vf_98();
    virtual void vf_a0();
    virtual bool vf_a8();
    virtual bool vf_b0();
    virtual bool vf_b8();
    virtual bool vf_c0();
    virtual bool vf_c8();
    virtual bool vf_d0();
    virtual bool vf_d8();
    virtual float vf_e0();
    virtual float vf_e8();
    virtual bool vf_f0();
    virtual void vf_f8(bool);
    virtual void vf_100(bool);
    virtual bool vf_108();
    virtual bool vf_110();
    virtual void vf_118();
    virtual void* vf_120();
    virtual void vf_128(void*);
    virtual void vf_130(U32);
    virtual void vf_138(U32, U32, bool);
    U32 anim;
    float duration, time;
    bool flags[7];
    U8 pad[5];
    U8 data[0x40];
    bool active, enabled;
    U8 tail[14];
};
static_assert(sizeof(Unk_DeathCtrl)==0x190,"death controller");
extern Unk_StateRecord g_15eab78, g_15eab98;
extern U32 g_15eab68, g_15eab6c;
void* operator new(size_t);
void* operator new(size_t,void*);
bool sub_04d7f90(Character*);
Unk_DeathCtrl* sub_04d8380();
void sub_04da390(Unk_DeathCtrl*, U32, float);
void sub_04da4b0(Unk_DeathCtrl*, U32);
void sub_04db410(Unk_DeathCtrl*, U32, const BoundFrame*, float);
void sub_0497ae0(void*, uint32_t, float) __asm__("_ZN11Unk_14b8d10C2Ejf");
void sub_042e480(Character*, U32, int);
bool sub_049e590(Process*);
float sub_0bc8b20(U32);
void sub_053d9b0(void*, NetCharacter*, Unk_NetAttack*, bool);
const U32* sub_053f170(void*, Unk_NetAttack*, U32);
extern void* vt_014bb8b8[];

void MoveAtCurrentVelocity(Unk_NdPlayerCollision*);
void sub_042e350(Unk_NetAttack*, Character*);
bool sub_05d4220(void*);
bool sub_04da5d0(Unk_DeathCtrl*, Unk_NetAttack*);

struct Unk_Death;
struct Unk_CameraConfig;
class CameraControl;
extern U8 g_158ac60[],g_1588930[];
void sub_028c780(U32,void* const*,U32,const U64*,void*);
CameraControl* sub_028c7d0(I32,const Unk_CameraConfig* const*);
void sub_04d8ec0(Unk_Death*);
bool sub_07c0240(Character*);
I16 sub_09c78a0(void*,StringId32);
int sub_08d5d60(void*,int);
Unk_Vec4 sub_08d4d60(void*,int);

extern void* vt_014bb870[];
void* sub_09f9630(void*);
bool sub_05e9840();
Process* sub_05b5a10(Character*,Character*,int);
// Unk_MeleeHistory is private to melee-history.cpp.
void sub_05c1e90(void*,U32,U32,void*,bool) __asm__("_ZN16Unk_MeleeHistory3SetEjjPvb");
U16 sub_046eef0(Character*);
void sub_046e430(Character*,Unk_NetAttack*);
void sub_046e630(Character*,Unk_NetAttack*);
void sub_04da6f0(Unk_DeathCtrl*,const U32*,const BoundFrame*,float);
Unk_AnimTrack sub_0588dc0(Character*,U32,Unk_AnimTrack*,void**);
I32 sub_05b4a60(Unk_9f99e0_Entry*,Character*,const void*,int,const Locator*,const Unk_Vec4*,float,float,Unk_CastJob*,bool*,int);

Clock* sub_0a74fc0();
extern U8 g_15eed78[],g_15eab70;
extern U32 g_15eed2c;
bool sub_04f4e00(void*,I32,U32,U32);
void sub_07e27c0(Character*,bool);
U8* sub_0022040();
void sub_03a5e30(void*);
void sub_0435f50(Character*);
void sub_0380b20(Character*);
void sub_0547dd0(Character*,bool);
void sub_0548240(Character*,bool);
void sub_0736440();
void sub_007f330();
void sub_0521540(I32,U32);
bool sub_07c07a0(Character*);

struct Unk_NpcManager;
void sub_00d2960(Unk_NpcManager*,I32,const void*);

struct Unk_CameraManager;
extern Unk_CameraConfig g_158aeb0;
void sub_00c9870(Unk_NpcManager*,Character*);
void* sub_074df10(Unk_CameraManager*,U32);
void sub_07c0960(Character*,Unk_Vec4*,Unk_Vec4*,U64*,float*);
