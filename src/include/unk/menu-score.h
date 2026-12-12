// Shared by the HUD (TU 623) and menu scoreboard (0x344380). Inferred layout.
#pragma once
#include "unk/game-net.h"
#include "unk/render.h"
// Tu623_TexSrc: a 16-byte texture source handed to sub_0af9d10 (as Tu623_IconRec m_00).
struct Tu623_TexSrc
{
    uint8_t m[0x10];
};

// Tu623_TeamPanel: the 0xe0-byte block 0x644e10 passes by value to 0x645a70 from the layout
// block +0xc4 (own team) and +0x1a4 (other team) [V 0x6451ce..0x64524c, 0x64538f..0x64540d].
// INFERRED beyond the offsets 0x645a70 touches.
struct Tu623_TeamPanel
{
    Unk_HudVec2  m_00;       // +0x00 offset added to the position
    Unk_HudVec2  m_08;       // +0x08 slot size
    Unk_HudVec2  m_10;       // +0x10 shift scaled by (scale - 1)
    Unk_HudVec2  m_18;       // +0x18 step per slot
    Tu623_TexSrc m_20[4];    // +0x20 slot textures, team 0
    Tu623_TexSrc m_60[4];    // +0x60 slot textures, other teams
    Tu623_TexSrc m_a0;       // +0xa0 slot frame
    Tu623_TexSrc m_b0;       // +0xb0 drawn over slots whose tracker passes sub_0384e30
    Tu623_TexSrc m_c0;       // +0xc0 drawn behind the count when scale > 1
    Unk_HudVec2  m_d0;       // +0xd0 size of that quad
    Unk_HudVec2  m_d8;       // +0xd8 its offset
};

void sub_0645a70(void* pBatch, int32_t side, int32_t team, int32_t count, float scale, Unk_HudVec2 pos, float alpha,
                 Unk_NetTeamInfo info, Unk_NdHudTextBox box, Tu623_TeamPanel panel);
U32  sub_0645a20(U32 index);
bool sub_063de70(void* pBatch, bool draw, Unk_HudVec2 off);
