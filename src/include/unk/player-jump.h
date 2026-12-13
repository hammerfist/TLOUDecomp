// t1ps4/src/game/player/jumps/ (TU 572). Jump state and probe interfaces.
// NOT an original header. Owner player3. [V] addresses verified, [I] inferred roles.
#pragma once
#include "unk/player-jumps.h"

// [V] 0x57ed24 and 0x57ee26 pass a stack visitor, owner and position.
// [I] edge list and position override are optional.
void sub_059e1c0(void* visitor, void* edges, Character* player,
                 const Unk_Vec4* position, const Unk_Vec4* overridePosition);
uint32_t sub_059d5c0(void* p, void** out);  // [V] 0x57f0d0

// Jump list, sorted by unsigned key per group [V 0x59cf80].
struct Unk_JumpList {
    Unk_PlayerJump* items[11][32];
    uint32_t keys[11][32]; // +0xb00
    uint32_t count[11];    // +0x1080
};
static_assert(offsetof(Unk_JumpList, count) == 0x1080, "jump lists");

// Second factory array, object slot 0x60 handles relocation [V 0x59d490].
struct Unk_JumpAuxList {
    void* items[32];
    uint32_t keys[32];   // +0x100
    uint32_t count;      // +0x180
};
using Unk_JumpAuxFactory = void* (*)();
void sub_059d400(Unk_JumpAuxFactory factory);

bool sub_059bb90(Unk_JumpController* ctrl, const char* name, const Locator* ref, Locator* out, bool flag);
float sub_059c4d0(Character* player);
void sub_059c500(Character* player, float value);
uint32_t sub_059c530(Character* player);
void sub_059c550(Character* player);
bool sub_059ca70(const Unk_Vec4& from, const Unk_Vec4& to, float scale);
float sub_059cb30(const Unk_Vec4& height, float scale);
bool sub_059e4d0(Character* player, float threshold);
Unk_JumpController* sub_059e3f0(); // [V 0x49d6b0] controller factory

// [V 0x59f4d5] first byte and start phase (+4) used by controller readiness.
struct Unk_JumpPhase { bool m_00; float m_04; };
const Unk_JumpPhase* sub_04a0e50(Character* player);
bool sub_04a5810(Character* player);
struct Unk_JoypadCommand;
class Unk_PlayerJoypad;
const Unk_JoypadCommand* sub_07be4b0(Unk_PlayerJoypad*, uint32_t id);

bool sub_05627a0(const Unk_Vec4* pos, const Unk_Vec4* normal, Process** out, float angle);
extern Unk_PlayerJumpFactory g_15f7900[64]; // capacities [I] from adjacent symbols
extern uint32_t g_15f7b00;
extern Unk_JumpAuxFactory g_15f7b10[32];
extern uint32_t g_15f7c10;


// [V 0x5a03e2] no arguments, process pointer result; the current callee returns zero.
Process* sub_04ab190();
void sub_05836d0(void* filter, const Unk_Vec4* direction, Unk_Vec4 origin,
                 void* input, bool flag, float scale);
void sub_0582c10(void* filter, const Unk_Vec4* direction, Unk_Vec4 origin, void* input, float scale);

// [I] Time-dependent jump motion. Shared prefix of vtables at
// 0x14c3730 and 0x14c37a8, populated at 0x59d9c0.
struct Unk_JumpMotion {
    void* vptr;
    uint8_t pad_08[8];
    Unk_Vec4 velocity, origin, rotation;
    int32_t start;
    float rate;
    bool ended;
    uint8_t pad_49[3];
    float duration;
    uint32_t pad_50;
    float gravity;
};
static_assert(offsetof(Unk_JumpMotion, gravity) == 0x54, "jump motion");


// TU 569. The four filter owners start at +0x600 with stride 0x10 [V 0x59ec30].
void sub_0590710(void* owner);
void CreateClimbJumpEdgeFilter(Character*, const void* settings, void* owner);
void CreateFromEdgeJumpEdgeFilter(Character*, const void* settings, void* owner);
void CreateFromSwimClimbJumpEdgeFilter(Character*, const void* settings, void* owner);
void CreateFromSwimToLadderJumpEdgeFilter(Character*, const void* settings, void* owner);
extern const uintptr_t vt_14bfc00[], vt_14bfca8[], vt_14c1960[], vt_14c1988[], vt_14c3820[];
extern void* g_156abf0;
void* operator new(size_t, void*);
struct Unk_StateRecord;
extern Unk_StateRecord g_15f7c18;


// [V] The caller tests al at 0x5a0f48. The existing declaration in
// game-player.h loses this result; bind a typed view to the same symbol.
bool sub_04a5c90_result(Character*, bool) __asm__("_Z11sub_04a5c90P9Characterb");
Unk_FeatureEdgeRef sub_044cfd0(Character* player);
bool sub_04a9c70(Character* player);
void sub_04b0b80(Character* player);
bool sub_04b14c0(Character* player);
void sub_04ccf20(Unk_Vec4 pos, Character* player, const Unk_Vec4* direction);
