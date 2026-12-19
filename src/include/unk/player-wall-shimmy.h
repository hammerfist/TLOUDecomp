// TU 462, wall traversal [N] and spline controls [I].
#pragma once
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/gamelib-player.h"
#include "unk/spline.h"
#include "unk/anim-layer.h"

struct Unk_ShimmyPath {
    Unk_CatmullRomHandle handle;
    Unk_Vec4 normal;
    I32 index;
    bool flags[5];
    explicit Unk_ShimmyPath(Unk_CatmullRom* spline = NULL)
    {
        sub_078b000(&handle, spline);
        index = -1;   // after the handle is built [V 0x455897]
        // Q14: flags set one by one in this order.
        flags[0] = true;
        flags[1] = false;
        flags[3] = true;
        flags[4] = false;
    }
};
static_assert(sizeof(Unk_ShimmyPath) == 0x30, "path");
struct Unk_ShimmyTarget {
    BoundFrame frame;
    Unk_CatmullRomHandle handle;
    bool valid;
    Unk_ShimmyTarget() : valid(false) { sub_078aff0(&handle); }
};
struct Unk_ShimmyCtrl : MoveActionController {
    ~Unk_ShimmyCtrl() override;
    void vf_18(intptr_t, uintptr_t, uintptr_t) override;
    virtual bool vf_30(const Unk_Vec4*);
    virtual bool vf_38(float);
    virtual Unk_ShimmyTarget vf_40(BoundFrame*);
    virtual void vf_48(Unk_ShimmyTarget*);
    virtual void vf_50();
    virtual bool vf_58();
    virtual void vf_60();
    virtual Unk_Vec4 vf_68();
    virtual bool vf_70();
    virtual bool vf_78();
    virtual void vf_80(int);
    virtual BoundFrame vf_88();
    virtual bool vf_90();
    virtual bool vf_98(const Unk_Vec4*, const Unk_Vec4*);
    alignas(16) Unk_ShimmyPath path;
};
static_assert(sizeof(Unk_ShimmyCtrl) == 0x160, "controller size");
Unk_Vec4 sub_0455750(Unk_CatmullRom*, const Unk_Vec4*);
Unk_ShimmyCtrl* sub_0455860();
bool sub_04558f0(Process*);
Unk_ShimmyPath sub_04572c0(Unk_CatmullRom*, const Unk_Vec4*, float);
Unk_CatmullRom* sub_0457550(Unk_ShimmyCtrl*, Unk_Vec4*);
void sub_04579d0(Unk_ShimmyCtrl*, const Unk_Vec4*);
extern Unk_StateRecord g_15df3d0;
extern U8 g_158ad80[];
extern U8* g_1512e00;
struct Unk_AimSettings;
void sub_04ba4c0(Unk_AimSettings*);
class Unk_PlayerMoveMode;
void sub_0472bc0(Unk_PlayerMoveMode*, bool);
void sub_028c780(U32, void* const*, U32, const uint64_t*, void*);
void* operator new(size_t);
void* operator new(size_t, void*);
void sub_049a530(void*, intptr_t, uintptr_t, uintptr_t);

struct Unk_DoubleApBlend;
void sub_06fa920(Unk_DoubleApBlend*, Character*);
void sub_06fb5c0(Unk_DoubleApBlend*, Character*);
void sub_0498870(void*, Character*);
void sub_049a220(void*, void*) __asm__("_ZN16Unk_CommonAction5vf_10EPv");
void sub_049a3e0(void*, void*) __asm__("_ZN16Unk_CommonAction5vf_28EPv");
struct Unk_ShimmyAction : Unk_14b9260 {
    explicit Unk_ShimmyAction(void* move) : Unk_14b9260(move) {}
    // [V] Slot targets at address point 0x14b5bd0, including inherited common action slots.
    void vf_10(void* pOwner) __asm__("_Z11sub_0458320P16Unk_ShimmyActionP9Character");
    void vf_18(void* pOwner) __asm__("_ZN16Unk_CommonAction5vf_18EPv");
    void vf_28(void* pOwner) __asm__("_Z11sub_0458430P16Unk_ShimmyActionP9Character");
    void vf_38(void* pOwner) __asm__("_ZN16Unk_CommonAction5vf_38EPv");
    Unk_ShimmyPath* path;
    BoundFrame next, initial;
    bool switched;
};

BoundFrame sub_0457f50(Unk_ShimmyPath*, const Unk_Vec4*);
BoundFrame sub_0458950(Unk_ShimmyPath*, const Unk_Vec4*, const Unk_Vec4*);

void sub_0c84610(U32);
void sub_0c84640(const char*, ...);
bool sub_04585c0(Unk_ShimmyCtrl*, const Unk_Vec4*, const Unk_Vec4*);

extern void* vt_014b5b80[], *vt_014b5bc0[];

bool sub_049e590(Process*);
Unk_9f99e0_Entry* sub_0588d90(Character*, uint32_t);
extern const uintptr_t vt_14b5b38[];
void sub_06fa6c0(void*, uint32_t, uint32_t, const BoundFrame&, float, float, float, float,
                 uint32_t, uint32_t) __asm__("_ZN17Unk_DoubleApBlendC2EjjRK10BoundFrameffffbb");

extern U8 g_15ea780[];
struct Unk_Float4;
void OverideHorizontalAngularConstraints(Unk_AimSettings*, float, const Unk_Float4&, float);
struct Unk_JoypadVec2;
Unk_JoypadVec2 sub_07be450(Unk_PlayerJoypad*, U32);
struct Unk_ShimmyEdgeList;
struct Unk_ShimmyEdgeResult;
struct Unk_FeatureEdgeRef;
struct Unk_FeatureSphere;
bool sub_04cdbf0(Unk_ShimmyEdgeList*, Character*, Locator*, Unk_FeatureEdgeRef*, int,
                 const Unk_Vec4*, Unk_ShimmyEdgeResult*, int, const Unk_FeatureSphere*, void*);
