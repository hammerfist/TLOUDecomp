// TU 576, reconstructed by player9. [V] ELF offsets, [N] assert, [I] inferred purposes.
#pragma once
#include "unk/memory.h"
#include "unk/bound-frame.h"
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/game-ai.h"
#include "unk/game-net.h"
#include "unk/game-object.h"
#include "unk/game-faction.h"
#include "unk/gamelib-script.h"
#include "unk/nav.h"
#include "unk/startup.h"
#include "unk/assert.h"

// [N] NpcSemaphore and kMaxHolders from 0x5aed40.
struct NpcSemaphore {
    Unk_ProcessHandle storage[4];
    U32 count, capacity;
    Unk_ProcessHandle* holders;
    U32 id, limit;
    NpcSemaphore(U32 id, U32 maxUsers);
};
struct Unk_05af120 {
    U32 count, capacity;
    NpcSemaphore** data;
};
struct Unk_05b2d60 {
    U32 id;
    U32 pad_04;
    Unk_ProcessHandle npc;
    I32 frame;
    U32 pad_1c;
};
struct Unk_05b2fb0 {
    Unk_ProcessHandle npc;
    Unk_PathFindResults* result;
    U64 frame;
};
struct Unk_05afd30 {
    Unk_05b2d60 slots[8];
    Unk_05af120 semaphores;
    U32 field_110, pad_114;
    Unk_05b2fb0 storage[8];
    U32 count, capacity;
    Unk_05b2fb0* requests;
    U64 pad_228;
    volatile I64 lock;
    U64 pad_238, field_240, pad_248;
    Unk_ProcessHandle owner;
    U64 frame;
};
static_assert(offsetof(Unk_05afd30, requests) == 0x220, "path requests");
static_assert(offsetof(Unk_05afd30, frame) == 0x260, "path frame");
struct Unk_05b2ef0 {
    U32 id;
    U8 pad_04[0x28];
    U32 field_2c;
    U8 pad_30[0x20];
};
struct Unk_05b2f50 {
    I32 count;
    const Unk_05b2ef0* data;
};
Process* sub_03aded0(Process*);
const U32* const* sub_0246d20(void*);
bool sub_05afd30(const Unk_05afd30*);

struct Unk_05b12c0 { float distance; U32 valid; };
void RemoveNpc(Unk_05afd30*, Process*);
void sub_05b2fb0(Unk_05b2fb0*, Process*);

// [V] 0xd5a50 duplicates the 0xd5af0 acquisition and is paired with the same unlock.
void sub_00d5a50(void*) __asm__("_ZN21Unk_NpcManagerAccess2C1Ev");
Unk_ProcessHandle sub_00d1380(Unk_NpcManager*, U32);
void sub_0becb40(void**, void*);

// [V] TU576 entry points used by TU598 (0x5fe730, 0x5ffd40, 0x5fef00).
bool sub_05ae270(void* a, Process* owner);
bool sub_05ae280(I32*, Process*);
void sub_05afe30(Unk_05afd30*, Process*);
void sub_05b0310(Unk_05afd30*, Process*);

// ---- night-a sync-action-controller.cpp ----
// [V] TU576 entry points called by sync-action-controller.cpp (TU 197) on its +0x80 member:
// constructor (0x190d59), init with the owner (0x190eb3), relocation (0x190eeb).
void sub_05af170(Unk_05afd30* self);
void sub_05af3d0(Unk_05afd30* self, Process* owner);
void sub_05afd50(Unk_05afd30* self, I64 delta, uintptr_t lo, uintptr_t hi);
// ---- end night-a sync-action-controller.cpp ----
