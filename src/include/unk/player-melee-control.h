// TU 579 reconstruction by player9. [V] ELF offsets, [I] inferred purposes.
#pragma once
#include "unk/msg.h"
#include "unk/gamelib-player.h"
#include "unk/camera.h"
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/game-net.h"
#include "unk/ndlib-fx.h"
#include "unk/anim-layer.h"
#include "unk/memory.h"
#include "unk/assert.h"

// [V] Derived type allocated at 0x5b6470. Vtable starts at 0x14c4bf8.
class Unk_14c4be8 : public Unk_14c4430 {
public:
    ~Unk_14c4be8() override;
    void Init(U32 animId, bool flag, Process* pChar, Process* pAction) override;
    void vf_18() override;
    void Start(void*, U8, void*, U32, float) override;
    void UpdateMovement() override;
    void vf_30() override;
    void vf_38() override;
    bool vf_40() override;
    float vf_48() override;
    float vf_50() override;
    Unk_ProcessHandle vf_58() override;
    Process* vf_60() override;
    void vf_70(const BoundFrame& ref) override;
    void vf_78() override;
    void vf_80(float value) override;
    float vf_88() override;
    bool vf_90() override;
    void vf_a0() override;
    bool vf_a8() override;
    void vf_b8() override;
    U32 vf_c0() override;
    void vf_d0() override;
    void vf_d8() override;
    void vf_e0() override;
    void vf_e8() override;
    float vf_f0() override;
    void sub_05ba090(Locator& delta);
    void sub_05ba2e0();
    void sub_05bac30(bool flag);
    void EndInternal(bool flag);
    bool sub_05bb610();

    Unk_MeleeHandle player;   // +0x128
    float length;
    U8 field_13c, pad_13d[3];
    U32 instanceId = g_1156a40;
    I32 field_144;
    float field_148;
    U8 pad_14c[0x14];
    U8 field_160;
    U8 pad_161[15];
    BoundFrame ref;           // +0x170
    U8 flags[4];              // +0x1d0
    float field_1d4;
    U8 pad_1d8[8];
    Unk_AttachCtrl castJob;   // +0x1e0
    Unk_MeleeHandle other;
    U32 field_2c0;
    U32 pad_2c4;
    Unk_MeleeHandle light;
    U8 field_2d8, field_2d9, field_2da;
};
static_assert(sizeof(Unk_14c4be8) == 0x2e0, "controller size");

class ProcessMeleeCameraLight : public ProcessDynLight {
public:
    ~ProcessMeleeCameraLight() override;
    void vf_158() override;
    void vf_648() override;
    static void* TypeFactory(void*, void* mem);
    class On;
    Unk_MeleeHandle field_5a0;
    I32 index;
    U32 pad_5b4;
    U8 stopping;
    U8 pad_5b9[3];
    float intensity;
    U8 flags;
    U8 pad_5c1[0x1f];
};
static_assert(sizeof(ProcessMeleeCameraLight) == 0x5e0, "light size");
class ProcessMeleeCameraLight::On : public ProcessDynLight::On {
public:
    ~On() override;
    void Update() override;
    void sub_05b69c0();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* record, void*);
};
extern Unk_StateRecord g_15f7d20;
extern U32 g_15f7c60;
extern Unk_ProcessHandle g_15f7c70[2];
extern Unk_TypeRecord g_15f7c90;
bool sub_04a9c70(Character*);
void* sub_05d4d90(Process*, int);
void* sub_09f9630(void*);

struct Unk_160f600 {
    Locator loc;
    float value;
    U8 active;
    U8 pad[11];
};
extern Unk_160f600 g_160f600[];
void sub_0becb40(void**, void*);
Process* sub_05b5a20(Character*, Character*, int);
Unk_Vec4 sub_05e1840(const Unk_Vec4&);
void SetAp(Process*, const BoundFrame&, bool, bool);
