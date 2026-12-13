#pragma once
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/game-player.h"
#include "unk/game-ai.h"
#include "unk/game-net.h"
#include "unk/gamelib-player.h"
#include "unk/ndphys.h"
#include "unk/camera.h"
#include "unk/player-aim-result.h"
bool sub_0a053b0(void*, void*, StringId32);
void* sub_07e05f0(Process*);
const U8* sub_04a0eb0(Character*);
void* sub_0510da0();
void* operator new(size_t);

// TU 523. Slots at 0x14bc6b0, factory at 0x510da0. Field roles inferred.
struct Unk_PlayerAim : MoveActionController {
    ~Unk_PlayerAim() override;
    void vf_18(intptr_t, uintptr_t, uintptr_t) override;
    virtual bool vf_30();
    virtual void vf_38();
    virtual float vf_40();
    virtual void vf_48();
    virtual void vf_50();
    virtual void vf_58(const Unk_Vec4&, const Unk_Vec4&, const Unk_Vec4&, bool, bool, float, float, float, float);
    virtual void vf_60(const Unk_Vec4&, const Unk_Vec4&, bool, bool, float, float, float, float);
    virtual void vf_68(const Unk_Vec4&, bool, bool, float, float, float, float);
    virtual void vf_70(float);
    virtual void vf_78();
    virtual bool vf_80();
    virtual Unk_Vec4 vf_88();
    virtual void vf_90();
    virtual bool vf_98();
    virtual bool vf_a0();
    virtual void vf_a8();
    virtual void vf_b0();
    virtual Unk_PlayerAimResult vf_b8(U32);
    virtual Unk_Vec4 vf_c0();
    virtual bool vf_c8();
    virtual bool vf_d0();
    virtual void vf_d8();
    virtual void vf_e0();
    virtual void vf_e8();
    virtual void vf_f0();
    void sub_05132c0(float,float,float,float);
    void SetLayerGoal(int, U32, int, float);
    void sub_05140e0(float,float,float,float);
    alignas(16) U8 jobs[6][0xd0];
    U8 field_610[0x20];
    U8 job630[0xd0];
    bool field_700, field_701;
    U8 pad_702[2];
    float field_704[4];
    float field_714;
    float weights[4];
    U32 layers[8];
    I32 index;
    float scale;
    U32 stamp;
    bool field_754;
    U8 pad_755[3];
    float elapsed;
    bool field_75c;
    U8 pad_75d[3];
    U32 field_760, field_764;
    void sub_0513740(const Unk_Vec4&, const Unk_Vec4&, const Unk_Vec4&, bool, float, float, float, float);
    void sub_0514230();
    bool sub_05145c0(Unk_Vec4*, void**);
    Unk_CastJob* job(int i) {return (Unk_CastJob*)(i == 6 ? job630 : jobs[i]);}
};
static_assert(sizeof(Unk_PlayerAim) == 0x770, "player aim controller");

#include "unk/ndlib-util.h"
#include "unk/script.h"
float sub_0bf7870(Unk_SpringTracker*, float, float, float);
void* sub_09f9630(void*);
StringId32 sub_04d1c60(Character*, StringId32);
void MsgSetThreadChannel(I32);
void sub_0c84a70(const char*, ...);

extern U8 g_179f5d0[];
int32_t sub_0aaef10(uint8_t*, int64_t*);
bool sub_051db00(void*, BoundFrame*, Unk_ThrowArcResult*)
    __asm__("_ZN10Unk_51c8e011sub_051db00EP10BoundFrameP18Unk_ThrowArcResult");

#include "unk/game-weapon.h"
#include "unk/ndlib-io.h"
#include "unk/joint-modifiers.h"
void* sub_0aa82a0(U32);
bool sub_0aad640(const void*, float*, float*, const Unk_Vec4*);
