// TU 489. Player::Fall and Player::DiveFall [N] registered at 0x4c4320.
#pragma once
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/gamelib-player.h"

struct Unk_FallController : MoveActionController
{
    ~Unk_FallController() override;
    void vf_18(intptr_t, uintptr_t, uintptr_t) override;
    virtual void vf_30();
    virtual void vf_38(float limit);
    virtual void vf_40(const Unk_Vec4& dir, float amount);
    virtual bool vf_48();
    virtual void vf_50();
    virtual void vf_58();
    virtual bool vf_60();
    virtual void vf_68(bool);
    virtual bool vf_70();
    virtual void vf_78();
    virtual void vf_80(float);
    bool m_128;
    float height;
    bool m_130, m_131;
    uint32_t timestamp;
    uint8_t pad_138[8];
};
static_assert(sizeof(Unk_FallController) == 0x140, "fall controller");
struct Unk_FallMove
{
    virtual void vf_00();
    virtual void vf_08();
    virtual void vf_10();
    virtual void vf_18(Character*);
    virtual void vf_20();
    virtual void vf_28();
    uint8_t data[0x18];
};

extern Unk_StateRecord g_15ea8e8, g_15ea908;
Unk_FallController* sub_04c1320();
bool sub_04c12c0(Process*);
bool sub_04c1310(Process*);
bool sub_04c3e30(Unk_FallController*);
void sub_04c35b0(Unk_FallController*, BoundFrame, bool);
void MoveAtCurrentVelocity(Unk_NdPlayerCollision*);
void sub_07fd5f0(Unk_NdPlayerCollision*);
void* operator new(size_t);
void* operator new(size_t, void*);

Unk_Vec4 sub_0bf7c90(Unk_Vec4*, const Unk_Vec4&, const Unk_Vec4&, float, float);

extern uint8_t g_158ac60[], g_158ad80[], g_15dee08[];
void sub_028c780(uint32_t, void* const*, uint32_t, const uint64_t*, void*);
bool sub_0c1a3d0(void*, float);
void sub_01d0bb0(uint32_t, const Unk_Vec4*, Process*, int32_t, float);
void sub_04cd0e0(Process*, Unk_Vec4, const Unk_Vec4*, float);
Clock* sub_0a74fc0();

extern float g_1520260;
extern bool g_1520264;
extern void* vt_014b92d0[];
const void* LookupPointer(uint32_t);
void sub_003c350(void*, int);
void sub_003c800(void*, Unk_ProcessHandleRec*, uint32_t);
void sub_003c7e0(void*);
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
void sub_0776d40(Unk_SsManager*, const char*, ...);
void sub_084b110(I32, StringId32, bool, float, float);
struct Unk_AnimCtrlInfo00;
Unk_AnimCtrlInfo00* sub_09f9630(void*);
