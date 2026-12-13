// Game player carry, placement and push actions. TU 458 and TU 490.
// NOT an original header. Owner player4. [V] offsets from instruction operands,
// [N] registration and assert strings, [I] inferred roles and signatures.
#pragma once
#include "unk/process.h"
#include "unk/process-handle.h"
#include "unk/game-object.h"
#include "unk/gamelib-player.h"
#include "unk/game-player.h"
#include "unk/anim-layer.h"
#include "unk/corelib-memory.h"
#include "unk/assert.h"

// The same access idioms occur in the carry and push state tables. Offsets are
// byte offsets into the specific object or its vtable. Unused arguments unknown.
namespace player_carry {
template<class T> inline T& field(void* p, size_t offset)
{
    return *(T*)((uint8_t*)p + offset);
}
template<class R, class... A> inline R slot(void* p, size_t offset, A... args)
{
    return ((R (*)(void*, A...))(*(void***)p)[offset / 8])(p, args...);
}
inline Process* object(void* p) { return slot<Process*>(p, 0x40); }
inline void save(Unk_ProcessHandle& h, Process* p)
{
    h.m_pRec = p ? p->m_pHandle : NULL;
    h.m_id = p ? p->field_8c : 0;
}
inline Process* resolve(const Unk_ProcessHandle& h)
{
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}
}

struct Unk_CarryController : MoveActionController
{
    Unk_ProcessHandle primary;      // +0x128 [V] PickupObject 0x43e0a0
    Unk_ProcessHandle alternate;    // +0x138 [V] takes precedence in 0x43e130
    uint8_t pad_148[8];
    alignas(16) uint8_t motion[0x120]; // +0x150 [V] Unk_476f30
    uint8_t m_270;
    bool m_271;
    uint8_t pad_272[6];
    Unk_ProcessHandle other;        // +0x278 [V] 0x43e230
    uint8_t m_288, m_289, m_28a;
    bool lean, m_28c;
    uint8_t pad_28d[3];
    uint32_t m_290;
    uint8_t pad_294[12];
    alignas(16) uint8_t frame[0x60]; // +0x2a0 [V] BoundFrame
    uint8_t data_300[0x14];
    bool m_314, m_315;
    uint8_t pad_316[10];
    uint8_t probe[0x890];          // +0x320 [V] 0x563520, jobs at +0x530..+0xad0
    bool m_bb0;
    uint8_t pad_bb1[15];
    alignas(16) uint8_t frame_bc0[0x60];
    bool m_c20;
    uint8_t pad_c21[15];
    Unk_Vec4 direction;
    float radius, desiredRadius;
    uint32_t m_c48;
    uint8_t pad_c4c[4];
};
static_assert(offsetof(Unk_CarryController, alternate) == 0x138, "carry handles");
static_assert(offsetof(Unk_CarryController, probe) == 0x320, "probe layout");
static_assert(offsetof(Unk_CarryController, direction) == 0xc30, "carry direction");
static_assert(sizeof(Unk_CarryController) == 0xc50, "carry controller size");

void* operator new(size_t);
void* operator new(size_t, void*);
extern void *vt_014b4b68[], *vt_014bc010[], *vt_014b50f0[], *vt_014b5220[], *vt_014bbfb8[];
extern Unk_StateRecord g_15df338, g_15df358;
extern uint32_t g_15df328;
extern uint64_t g_15df330;
Unk_CarryController* sub_043d980();
bool sub_043db10(Process* p);
bool sub_043db70(Process* p);

// Constructors and destructors defined in other translation units with local
// class declarations. Keep the opaque pointer calling convention at the boundary.
void sub_0445c50(void*) __asm__("_ZN11Unk_0445c50C1Ev");
void sub_0535670(void*) __asm__("_ZN11Unk_14bd870D1Ev");
void sub_0a7d4a0(void*) __asm__("_ZN19Unk_ProcessStateObjD2Ev");
void sub_0563520(void*);
void sub_049a220(void*, void*) __asm__("_ZN16Unk_CommonAction5vf_10EPv");
void sub_049a390(void*, void*) __asm__("_ZN16Unk_CommonAction5vf_18EPv");
void sub_049a3e0(void*, void*) __asm__("_ZN16Unk_CommonAction5vf_28EPv");
int32_t sub_02c9510(void*) __asm__("_ZN11CarryObject11sub_02c9510Ev");
void* sub_02c9f30(void*) __asm__("_ZN11CarryObject11sub_02c9f30Ev");
bool sub_02c9f90(void*) __asm__("_ZN11CarryObject11sub_02c9f90Ev");
uint32_t sub_04b0070(const char*, const void*);
void sub_041f870(Character*, Process*, Process*);
void sub_041da90(Process*, StringId32, float);
void sub_041fff0(Character*, Process*, bool, float);
void sub_0420240(Character*, Process*);
void sub_041d5e0(Character*, uint32_t);
void sub_084b110(I32 pad, StringId32 settingsId, bool flag, float a, float b);
class Clock;
Clock* sub_0a74fc0();

void sub_04fe240(Unk_PlayerStateBase*);
void sub_04fe470(Unk_PlayerStateBase*);
void sub_0563830(void*);
void sub_0563920(void*);
void sub_0a75080(int32_t*, float);
// [V] 0x4416b0 returns true in al. Shared declaration still models a void return.
bool sub_04416b0(void*) __asm__("_ZN20Unk_ScriptedMoveBase5vf_38Ev");


extern void *vt_014b92d0[], *vt_014b9048[];
uint32_t sub_02c3f20(Process*);
void sub_04984d0(void*, uint32_t, const BoundFrame*);
void sub_0565d80(void*, uint32_t, const BoundFrame*, Process*, uint32_t, float);
void sub_0565f50(void*, uint32_t, Process*, uint32_t);
void sub_04416c0(Unk_CarryController*, Process*, Process*);
void StartPickup(Unk_CarryController*, Process*);
void sub_04423d0(Unk_CarryController*, uint32_t, Process*, Character*, uint32_t);



#include "unk/ndphys.h"
#include "unk/camera.h"
#include "unk/game-net.h"
#include "unk/startup.h"
#include <math.h>

extern void* vt_014b51c8[];
void sub_04fcef0(void*);
void sub_04fcf80(void*, Character*, const Unk_Vec4*, float);
Unk_Vec4 sub_04fd9f0(void*);
float sub_04b28e0(I32 index, I32 count);
float GetAngleRadFromVec(const Unk_Vec4&);



#include "unk/nd-interactable.h"
extern void *vt_014b4dc0[], *vt_014b4e30[], *vt_014b4e58[], *vt_014b4ec8[];
BoundFrame sub_02c3620(Process*, const Locator*);
void sub_0497ae0(void*, uint32_t, float) __asm__("_ZN11Unk_14b8d10C2Ejf");



#include "unk/facts.h"
#include "unk/common-audio.h"
extern ConversationHandle g_16207d0;
void sub_041df00(Character*, uint32_t, int);



extern void* vt_014b4d58[];
bool sub_02c2610(Process*, Unk_Vec4*, const Unk_Vec4*);
void sub_02c8300(Process*, const Unk_Vec4*, const Unk_Vec4*, bool*);
Unk_Vec4 sub_04772f0(Unk_476f30*);
void sub_0becb40(void**, void*);



struct Unk_PlacementInfo {
    uint32_t type, stateId, animId, finishId;
    float phase;
};
extern void* vt_014b5018[];
const U8* sub_04b19f0(uint32_t);
bool sub_04f3f70(NdGameObject*, const Locator*, U32, Locator*);
BoundFrame sub_0565ba0(void*);
bool sub_0565bf0(void*, uint32_t*);
int sub_0565b60(void*);
int sub_01316e0(char*, const char*, ...);



bool sub_0a750e0(const int32_t*);
float sub_02ce080(Process*) __asm__("_ZN11CarryObject11sub_02ce080Ev");
Locator sub_02c23a0(Process*, uint32_t) __asm__("_ZN11CarryObject11sub_02c23a0Ej");
BoundFrame sub_02ce440(Process*, const Locator*, uint32_t, uint32_t);
bool sub_02ce850(Process*, Locator*);
bool sub_02ce8a0(Process*, Locator*);
bool sub_02cd8a0(Process*, const Locator*, uint32_t*, uint32_t*, uint32_t*);
const U8* sub_04b19a0(uint32_t);



extern void *vt_014b9218[], *vt_014bd8a0[], *vt_014b4f38[], *vt_014b4fa8[];
void sub_0476f90(void*, const BoundFrame*, bool);
void sub_0499d40(void*);


extern void* vt_014b5080[];



#include "unk/spline.h"
extern void* vt_014b51b0[];
void sub_04a62c0(Character*);
void sub_0565ad0(void*, Character*, Process*);
void sub_04fe670(Unk_PlayerStateBase*);
