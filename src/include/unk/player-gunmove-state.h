#pragma once
// Player state vtables at 0x14b8238, 0x14b8350, 0x14b8468 and 0x14b8580.
// Factory sizes and slot offsets verified in TU 474. Field roles inferred.
#include "unk/process.h"
#include "unk/player-aim-result.h"
#include "unk/ndphys.h"
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/game-ai.h"
#include "unk/game-net.h"
#include "unk/anim-layer.h"
#include "unk/camera.h"
#include "unk/gamelib-player.h"
#include "unk/common-audio.h"
#include "unk/sfx-process.h"
#include "unk/ndlib-util.h"
#include "unk/facts.h"
#include "unk/game-weapon.h"
#include "unk/joint-modifiers.h"
#include "unk/gamelib-tasks.h"
struct Unk_NdMessageManager;
bool sub_0841560(Unk_NdMessageManager*, U32);
void sub_04aea40(Character*, const Unk_Vec4*, const Unk_Vec4*, const float*);
void sub_04ae100(Character*);
bool sub_04a5c90_result(Character*, bool) __asm__("_Z11sub_04a5c90P9Characterb");
bool sub_04ad700(Character*);
bool sub_04a9c70(Character*);
bool sub_04a5690(Character*);
void sub_04b0b80(Character*);
bool sub_04b0e60(Character*, const Unk_Vec4&, float);
bool sub_051cdf0(void*, Character*) __asm__("_ZN10Unk_51c8e011sub_051cdf0EP9Character");
void sub_029c350(U32, void*, bool, bool, float, float, float);
bool sub_0439a60(Character*);
void sub_05bc320(Character*);
void* sub_07dea90(Process*);
void sub_09f7830(Unk_AnimDataSub28*, int, const Unk_Vec4*);
extern I32 g_158a9a4[];
void sub_04866e0(Character*);
class Unk_PlayerMoveMode;
U32 sub_0472b50(Unk_PlayerMoveMode*);
void sub_04724c0(Unk_PlayerMoveMode*, U32);
bool sub_04b14c0(Character*);
void sub_02a5cb0(void*,U32,const BoundFrame*,void*);
// Unk_51c8e0 is private to bow-aim-control.cpp.
void sub_051c960(void*, Character*) __asm__("_ZN10Unk_51c8e011sub_051c960EP9Character");
void sub_051cb30(void*, Character*) __asm__("_ZN10Unk_51c8e011sub_051cb30EP9Character");

struct Unk_GunMove : Unk_PlayerStateBase {
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*, void*);
    ~Unk_GunMove() override;
    void OnEvent(Unk_Event*) override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    void vf_40() override;
    bool vf_90() override;
    virtual void vf_98();
    virtual void vf_a0();
    virtual void vf_a8();
    virtual bool vf_b0();
    virtual float vf_b8();
    virtual Unk_Vec4 vf_c0();
    virtual float vf_c8();
    virtual bool vf_d0();
    virtual Unk_Vec4 vf_d8(const Unk_Vec4& v);
    virtual bool vf_e0();
    virtual bool vf_e8();
    virtual bool vf_f0();
    virtual bool vf_f8();
    virtual void* vf_100();
    Character* player() {return static_cast<Character*>(m_pOwner);}
    U64 field_18 = 0;
    U32 field_20 = 0;
    U32 field_24;
    U8 field_28;
    U8 pad_29[3];
    float field_2c;
    U32 field_30 = 0;
    float field_34;
    float field_38 = 0;
    bool field_3c, field_3d, field_3e;
    U8 pad_3f;
    Unk_ThrowArc arc;
};

struct Unk_GunMoveCarry : Unk_GunMove {
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*, void*);
    ~Unk_GunMoveCarry() override;
    void OnEvent(Unk_Event*) override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    void vf_48() override;
    void vf_98() override;
    void vf_a8() override;
    bool vf_b0() override;
    bool vf_e8() override;
    bool vf_f0() override;
};

struct Unk_GunMoveGrappleNpc : Unk_GunMove {
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*, void*);
    ~Unk_GunMoveGrappleNpc() override;
    void OnEvent(Unk_Event*) override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    void vf_80() override;
    void vf_a0() override;
    void vf_a8() override;
    float vf_b8() override;
    float vf_c8() override;
    bool vf_d0() override;
    bool vf_e0() override;
    bool vf_e8() override;
    bool vf_f0() override;
    bool vf_f8() override;
};

struct Unk_BowMove : Unk_GunMove {
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*, void*);
    ~Unk_BowMove() override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    bool vf_f8() override;
};
static_assert(sizeof(Unk_GunMove)==0x2b0 && offsetof(Unk_GunMove,arc)==0x40,"TU474 layout");
// Same boolean ABI as the base (0x439c80), despite the upstream void slot.
bool sub_04894a0(Unk_GunMoveGrappleNpc*) __asm__("_ZN21Unk_GunMoveGrappleNpc5vf_80Ev");
