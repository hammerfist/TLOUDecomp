// TU 580, player-grapple-npc.cpp. Reconstruction by player9.
// Not an original header. [V] addresses and offsets, [I] inferred purposes.
#pragma once
#include "unk/player-strafe-state.h"
#include "unk/camera.h"
#include "unk/gamelib-script.h"
#include "unk/facts.h"

extern U8 g_15f7d68;
extern U32 g_15f7d40;
extern Unk_StateRecord g_15f7d48, g_15f7d70;
extern Unk_ScriptNativeRecord g_15f7d90;
extern void *vt_014c4d60[], *vt_014c4e78[], *vt_014c4f38[];
extern void *vt_014c4ec8[], *vt_014c4f88[], *vt_014b9260[], *vt_014b92d0[];

// [V] Controller allocation 0x5bc210, vtable slots start at 0x14c4d70.
struct Unk_14c4d70 : MoveActionController {
    Unk_ProcessHandle process; // +0x128
    float amount, velocity;    // +0x138
    I32 start, stamp;          // +0x140
    bool blocked;              // +0x148
    U8 pad_149[3];
    U32 count;
    struct Mode {
        void** table;
        float value;
        U32 pad;
    } first;                   // +0x150
    void** second;             // +0x160
    void* mode;                // +0x168
    I32 timeA, timeB;
    U8 flag;
    U8 pad_179[3];
    float field_17c;
    Unk_Vec4 delta;            // +0x180
    bool hasDelta;
};
static_assert(sizeof(Unk_14c4d70) == 0x1a0, "controller size");
static_assert(offsetof(Unk_14c4d70, delta) == 0x180, "controller delta");

void sub_05bf650(Unk_14c4d70*, Process*);
void sub_05bf7e0(Unk_14c4d70*);
bool sub_04f6120(void*, U32);

void sub_049fbe0(Character*);
Unk_MoveAction* sub_0534ef0(Character*, const Unk_Vec4*);
void sub_049a530_base(void*, intptr_t, uintptr_t, uintptr_t)
    __asm__("_ZN16Unk_CommonAction11sub_07f4930Elmm");
void sub_049a280_validate(void*) __asm__("_ZN16Unk_CommonAction16ValidatePointersEv");
void sub_0499d60_init(void*, float) __asm__("_ZN11Unk_14b8f58C2Ef");
const void* sub_07a9a80_prop(const void*, I32) __asm__("_ZNK15Unk_PropControl11sub_07a9a80Ei");
Process* sub_07a9990_prop(const void*, I32) __asm__("_ZNK15Unk_PropControl11sub_07a9990Ei");

void sub_0c84610(U32);
void sub_0c84640(const char*, ...);
void sub_05bf8e0(Character*);
void sub_05bf9d0(Character*, float);
Character* sub_00ed3e0(Process*);
extern void *vt_014c5030[], *vt_014c50d8[];

// [V] Joint sample passed to the three slots of 0x14c5008.
struct Unk_05c02f0 {
    Locator locator;
    bool valid;
};

extern void *vt_014c51d0[], *vt_014c5180[];
extern U8 g_1565d90[];
void sub_0017270(void*, U32, const U8*, const FactDictionary*, const ConversationHandle*, void*);
const char* sub_00eeb90(Character*);
StringId32 sub_0108c90(const char*, const char*, const char*);
void sub_05c1990(void*, Process*);
