// TU 582 reconstruction by player9. [V] ELF offsets, [I] inferred purposes.
#pragma once
#include "unk/player-nav-records.h"
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/game-net.h"
#include "unk/game-ai.h"
#include "unk/anim-layer.h"
#include "unk/msg.h"
#include "unk/assert.h"

// [V] Allocated by 0x5c1ef0. Virtual functions at 0x14c5230.
class Unk_14c5220 : public Unk_14c4430 {
public:
    ~Unk_14c5220() override;
    void Init(U32 animId, bool flag, Process* pChar, Process* pAction) override;
    void Start(void*, U8, void*, U32, float) override;
    void UpdateMovement() override;
    void vf_30() override;
    void vf_38() override;
    float vf_48() override;
    float vf_50() override;
    Unk_ProcessHandle vf_58() override;
    Process* vf_60() override;
    bool vf_68() override;
    void vf_70(const BoundFrame& ref) override;
    void vf_78() override;
    void vf_80(float value) override;
    float vf_88() override;
    bool vf_90() override;
    void vf_a0() override;
    bool vf_a8() override;
    bool vf_b0() override;
    void vf_d0() override;
    void vf_d8() override;
    void vf_e0() override;
    void vf_e8() override;
    float vf_f0() override;
    void sub_05c47e0();
    void sub_05c4b60();
    void sub_05c4f10();
    void sub_05c6810();
    void sub_05c5200();
    Unk_Vec4 sub_05c54c0(Process*, const Unk_Vec4&);
    void sub_05c6390(const Unk_Vec4&, const Unk_Vec4&, const Unk_Vec4&);
    void sub_05c6990(bool);
    float sub_05c6c10();
    I32 sub_05c6660(const void*, bool, float);

    Unk_MeleeHandle npc;     // +0x128
    float length;
    U32 pad_13c;
    BoundFrame ref;          // +0x140
    AnimAction animation;    // +0x1a0
    Unk_NavQuad906* field_1c0;
    U32 instance = g_1156a40;
    U32 pad_1cc;
    Unk_MeleeHandle action;  // +0x1d0
    U32 field_1e0 = g_1156a40;
    U8 field_1e4, field_1e5;
    bool field_1e6;   // returned by vf_68 with a plain byte load [V 0x5c4000]
    U8 pad_1e7;
    I32 field_1e8;
    bool field_1ec;
    U8 pad_1ed[3];
    Unk_AttachCtrl castJob;  // +0x1f0
    Unk_MeleeHandle field_2c0;
};
static_assert(sizeof(Unk_14c5220) == 0x2d0, "controller size");
bool sub_05e18c0(Process*);
void* sub_09f9630(void*);
void* sub_07e05f0(Process*);
struct Unk_NavCharacter;
void sub_086ab30(Unk_NavCharacter*, Process*, U32, U32);
I32 sub_05b4a60(Unk_9f99e0_Entry*, Character*, const void*, int, const Locator*, const Unk_Vec4*,
                float, float, Unk_CastJob*, bool*, int);

Unk_Vec4 sub_05e1840(const Unk_Vec4&);
void sub_05d3910(Process*, BoundFrame&, bool, bool);
Process* sub_05d5320(Process*);

void* sub_07dea90(Process*);
struct Unk_NavBlocker;
class NavBlockerMgr;
void sub_0887c50_remove(NavBlockerMgr*, void*, Unk_NavBlocker*)
    __asm__("_ZN13NavBlockerMgr11sub_0887c50EPvP14Unk_NavBlocker");
struct Unk_05b2ef0;
const Unk_05b2ef0* sub_05b2f50(void*, Process*, U32);
void sub_0becb40(void**, void*);
bool sub_00b19d0(Process*, U32);
