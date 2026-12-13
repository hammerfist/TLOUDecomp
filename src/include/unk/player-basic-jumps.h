// Player basic jumps and trajectory (TUs 564, 567, 572).
// NOT an original header. Owner player10. [V] addresses, [I] roles.
#pragma once
#include "unk/player-landing.h"

// [V] Base constructor shared by all five factories. Bind the raw storage
// form to Unk_14bf908's C2 constructor (its two action slots are abstract).
void sub_057ed40(void*, int32_t, const char*) __asm__("_ZN11Unk_14bf908C2EiPKc");
void sub_059d8b0(Unk_JumpMotion*, const Unk_Vec4&, const Unk_Vec4&, float);
extern const uintptr_t vt_14bfd50[], vt_14bfed8[], vt_14c0068[], vt_14c0200[], vt_14c0388[], vt_14c3720[];
extern Unk_PlayerJump *g_15f7850, *g_15f7858, *g_15f7868, *g_15f7870, *g_15f7878;
extern uint32_t g_15f7848;
extern const uintptr_t vt_14b9148[], vt_14b9108[]; // [V] component stores 0x5881c0, 0x587390
