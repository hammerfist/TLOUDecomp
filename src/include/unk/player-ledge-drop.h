// TU 466. Player / LedgeDrop, controller vtable 0x14b7290.
#pragma once
#include "unk/process.h"
#include "unk/player-jumps.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/gamelib-player.h"

struct Unk_LedgeDropCtrl : MoveActionController
{
    ~Unk_LedgeDropCtrl() override;
    void vf_18(intptr_t, uintptr_t, uintptr_t) override;
    virtual bool vf_30();
    virtual void vf_38();
    virtual bool vf_40(Character*, Unk_Vec4*, BoundFrame*, float, float);
    virtual void vf_48(Character*, const Unk_Vec4*, float, float);
    virtual void vf_50(Character*, const Unk_Vec4*, float, float);
    virtual void vf_58(Character*, BoundFrame*);
    virtual bool vf_60(Character*, const Locator*);
    float speed;
};
static_assert(sizeof(Unk_LedgeDropCtrl) == 0x130, "ledge controller size");
Unk_LedgeDropCtrl* sub_046f190();
bool sub_046f210(Process*);
extern Unk_StateRecord g_15dff38;
extern U8 g_15dee08[];
extern uint8_t* const g_1512af0;
Clock* sub_0a74fc0();
void MoveAtCurrentVelocity(Unk_NdPlayerCollision*);
void* operator new(size_t);
void* operator new(size_t, void*);

class Unk_PlayerMoveMode;
bool sub_0473030(Unk_PlayerMoveMode*);
struct Unk_LedgeCandidate {
    Unk_FeatureEdgeRef edge;
    alignas(16) Unk_Vec4 point;
};
static_assert(sizeof(Unk_LedgeCandidate) == 0x30, "query result stride");
float sub_046ffa0(Unk_LedgeDropCtrl*, Unk_LedgeCandidate*, const Unk_Vec4*, float, float, float);
float sub_0470170(Unk_LedgeDropCtrl*, Unk_LedgeCandidate*, Unk_Vec4*, float, float, float);
float sub_0470e50(Unk_LedgeDropCtrl*, Unk_LedgeCandidate*, const Unk_Vec4*, float, float);
float sub_0471040(Unk_LedgeDropCtrl*, Unk_LedgeCandidate*, Unk_Vec4*, float, float, float);
void* operator new[](size_t);

bool sub_0449be0(Character*, const Locator*, float);

float sub_0470a20(Unk_LedgeDropCtrl*, Unk_LedgeCandidate*, float, float);
bool sub_044cee0(const Unk_FeatureEdgeRef*);
bool sub_044c930(const Unk_FeatureEdgeRef*);
bool sub_044c850(const Unk_FeatureEdgeRef*, const Unk_Vec4*, float);
bool sub_05627a0(const Unk_Vec4*, const Unk_Vec4*, Process**, float);
bool sub_0562af0(const Unk_Vec4*, const Unk_FeatureEdgeRef*, const Unk_Vec4*, Unk_Vec4*, float);

float sub_06e50f0(const Unk_FeatureEdgeRef*, float);
