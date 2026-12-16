// Menu data source interfaces (t1ps4/src/game/menu, TUs 380, 383, 388).
// NOT an original header. Owner: menu1. [V] verified offsets, [I] inferred roles.
#pragma once

// [V] 0x3246e0 writes the clock and deadline at +0x10/+0x14 (300 ticks/s).
void sub_03246e0(void* self, int seconds);
bool sub_0324710(void* self);
void sub_0324790(void* self, int* value); // [V] stored at +0x10 and read by 0x3247b0

extern float g_151b7d8, g_1590a70, g_151b7dc; // [V] 0x3262f0..0x32634f
extern float g_151b7e0, g_151b7e4, g_151b7e8; // [V] 0x326430..0x32648c
// Vtable symbols include both header words. [V] Address points at symbol + 0x10.
extern void* vt_14a81d8[];
extern void* vt_14a8390[];
extern void* vt_14a8548[];
extern void* vt_14a8700[];
extern void* vt_14a88b8[];
extern void* vt_14a8a70[];
extern void* vt_14a8c28[];
extern void* vt_14a8de0[];

// [V] 0x324880 builds at most 64 items. [I] selection roles.
struct Unk_1590a78
{
    int m_00;
    int m_04;
    void* m_08[64];
    int m_208;
};
// g_1590a78 is internal to menudatasource.cpp (TU 383): only that TU references it, through direct
// rip-relative loads and stores.
void sub_0324880(Unk_1590a78* list, int group, int index);

// TU 27, unknown original path. [V] callbacks on the menu's selected item (0x324880..0x324e80).
#include <stdint.h>
extern uint32_t g_1518510[];
bool sub_0033b40(void* state, void* item);
void* sub_0033c20(void* state, uint32_t id);
bool sub_0033d60(void* state); // [V 0x34dd6e]
bool sub_0033d40(void* state, void* item);
// [V] 0x324ec8 tests RAX. 0x324ee8 tests the low bit of RDX.
struct Unk_0033f90 { uint64_t m_00; uint8_t m_08; };
Unk_0033f90 sub_0033f90(void* state, void* item);
void sub_0324aa0(Unk_1590a78* list, int group, int* total, int* selected);
extern void* vt_14a8f98[]; // [V] 0x325510
extern bool g_156942a; // [V] 0x32027d bypasses the collected-item check
char* sub_0321f20(char* buf, const char* fmt, ...); // [V] 0x321f20 formats 128 bytes

// [V] TU 383 helpers used by TU 385, definitions in menudatasource.cpp.
void sub_031e340(char* buf, int size, int value);
void* sub_031e430(uint32_t id);
void* sub_031e460(void* out, uint32_t id, int index);
uint32_t sub_031e550(uint32_t id, int index);

// [V] TU 385 constructors called by 0x318e76 and 0x31902e.
void sub_032a8f0(void* self, int a, uint32_t id);
void sub_032b920(void* self, int a, uint32_t id);
extern void* vt_14ad2a0[];
extern void* vt_14ad458[];
extern int g_151b7ec[], g_1590c88[]; // [V] indexed by host +0x2890 at 0x32a950
extern const uint32_t g_10cbe10[][3]; // [V] request, columns, caption (0x32b970, 0x32bb30)

Unk_0033f90 sub_0033f10(void* state, uint32_t id); // [V] 0x33f89 tail call to 0x33f90

void sub_0034290(const uint32_t* state); // [V] TU 27, reads +0x28..0x38

// TU 383 in-place initializers used in 0x308570.
extern void* vt_14abe00[], *vt_14aacd0[], *vt_14aae88[], *vt_14a9150[];
extern void* vt_14abfb8[], *vt_14ac170[];
void sub_0321320(void*, uint32_t id);
void sub_0321bc0(void*, uint32_t id);
void sub_0322060(void*);
void sub_03222f0(void*, uint32_t id, int value);
void sub_03233e0(void*, int index);

void sub_0321160(void*, uint32_t, int);
void sub_0322880(void*, uint32_t);
void sub_0322d70(void*, uint32_t);
void sub_0325510(void*, uint32_t);
void sub_0418b40(void*, uint32_t, uint32_t, uint32_t, uint32_t); // [V] TU 446 0x418b40

extern void* vt_14a8020[];
extern void* vt_14a9308[];
extern void* vt_14a94c0[];
extern void* vt_14a9678[];
extern void* vt_14a9830[];
extern void* vt_14a99e8[];
extern void* vt_14a9ba0[];
extern void* vt_14a9d58[];
extern void* vt_14a9f10[];
extern void* vt_14aa0c8[];
extern void* vt_14aa280[];
extern void* vt_14aa438[];
extern void* vt_14aa5f0[];
extern void* vt_14aa7a8[];
extern void* vt_14aa960[];
extern void* vt_14aab18[];
extern void* vt_14ab040[];
extern void* vt_14ab1f8[];
extern void* vt_14ab3b0[];
extern void* vt_14ab568[];
extern void* vt_14ab720[];
extern void* vt_14ab8d8[];
extern void* vt_14aba90[];
extern void* vt_14abc48[];
extern void* vt_14ac328[];
extern void* vt_14ac4e0[];
extern void* vt_14ac698[];
extern void* vt_14ac850[];
extern void* vt_14aca08[];
extern void* vt_14acbc0[];
extern void* vt_14acd78[];
extern void* vt_14acf30[];
extern void* vt_14ad0e8[];

bool sub_0034190(void* state, void* item);
bool sub_00342c0(void* state, void* item);
void sub_0034370(void* state, uint32_t id, bool mode);
