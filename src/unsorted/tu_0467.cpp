// TU 467 (0x471a10..0x471aa0, 2 functions).  Reconstruction by play-7.
// No source-path string of its own; the TU lies between TU 466 (state Player / LedgeDrop) and
// player/player-move-mode.cpp (TU 468).  Module: game/player.
//
// Two accessors of a character's animation control.  Roles in comments are INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/game-object.h"    // sub_07dcc00
#include "unk/anim-layer.h"     // sub_09b4c20, sub_09fa7a0
#include "unk/gamelib-anim.h"   // sub_09fa7c0
#include "unk/memory.h"         // sub_0c6f700
#include "unk/game-player.h"

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// @func 0x00471a10
// The dword +0x20 of the animation tree record with the given key, 0 without one.
U32 sub_0471a10(NdGameObject* p, U32 key)
{
    const Unk_AnimTreeKeyRecord* pRec =
        sub_09b4c20((const Unk_AnimTreeKeySource*)sub_09fa7c0(sub_07dcc00(p)), key);
    return pRec ? UNK_AT(const U32, pRec, 0x20) : 0;
}

// @func 0x00471a50
// Store value as a float in +0x1c of the anim control's record; -1 stands for a random whole
// number below 100.  No caller found.
void sub_0471a50(NdGameObject* p, I32 value)
{
    U32 v = (U32)value;
    if (value == -1)
        v = (U32)(sub_0c6f700() * 100.0f + 0.0f);
    // Q14: Resolve the destination before converting the input to float.
    auto& dest = UNK_AT(float, sub_09fa7a0(sub_07dcc00(p)), 0x1c);
    dest = (float)v;
}
