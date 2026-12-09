// t1ps4/src/game/player/in-game-player-aim-settings.cpp (TU 486, 0x4ba430..0x4ba6a3, 7 functions).
// Reconstruction by opus55-speech-1.  Path, the names OverideHorizontalAngularConstraints
// / OverideVerticalAngularConstraints and the flags g_bUsingHorizontalOveride /
// g_bUsingVerticalOveride come from the assert strings (spelling as in the image).
//
// The player's aim angular constraints.  An override replaces the values in a settings
// block until it is released; values set meanwhile are remembered (g_1520254,
// g_15ea760, g_1520258, g_152025c) and restored on release.  Struct and field names
// are INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"    // U8, U16, U32, U64

#define AIM_SETTINGS_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/in-game-player-aim-settings.cpp"

// Four floats, copied with unaligned vector moves (4-byte alignment) [V].
struct Unk_Float4
{
    float x, y, z, w;
    Unk_Float4() {}
    Unk_Float4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
};

struct Unk_AimSettings   // 0x50 bytes
{
    float    m_horizontal;      // +0x00 [V] default -1.0
    float    m_horizontal2;     // +0x04 [V] 0 when no override
    float    m_vertical2;       // +0x08 [V] default 80.0
    float    m_vertical;        // +0x0c [V] default 90.0
    Unk_Float4 m_horizontalDir; // +0x10 [V] default (0, 0, 0, 1)
    float    field_20;          // +0x20 [V] 0.5
    U16      field_24;          // +0x24 [V]
    U8       field_26;
    U8       field_27;          // +0x27 [V] 1
    U8       field_28[0xe];     // +0x28 [V] cleared
    U8       field_36;          // +0x36 [V] 1
    U8       field_37;
    U8       field_38;          // +0x38 [V]
    U8       field_39;          // +0x39 [V]
    U8       pad_3a[2];
    U8       field_3c[8];       // +0x3c [V] cleared
    U8       field_44;          // +0x44 [V]
    U8       pad_45[0xb];

    Unk_AimSettings()
        : m_horizontal(-1.0f), m_horizontal2(0.0f), m_vertical2(80.0f), m_vertical(90.0f),
          m_horizontalDir(0.0f, 0.0f, 0.0f, 1.0f), field_20(0.5f), field_24(0),
          field_27(1), field_36(1), field_38(0), field_39(0), field_44(0)
    {
        __builtin_memset(field_28, 0, sizeof(field_28));
        __builtin_memset(field_3c, 0, sizeof(field_3c));
    }
};

static bool     g_bUsingHorizontalOveride;      // 0x15ea770 [N]
static bool     g_bUsingVerticalOveride;        // 0x15ea771 [N]
static float    g_1520254 = -1.0f;              // remembered horizontal
static float    g_1520258 = 80.0f;              // remembered vertical
static float    g_152025c = 80.0f;              // remembered vertical2
static Unk_Float4 g_15ea760(0.0f, 0.0f, 0.0f, 1.0f);   // remembered direction
extern Unk_AimSettings g_15ea780[2];   // reached through its address [V]
Unk_AimSettings g_15ea780[2];

// @func 0x004ba430
// OverideHorizontalAngularConstraints (string-evidence).  Callers sub_0458ca0, sub_0543320.
void OverideHorizontalAngularConstraints(Unk_AimSettings* pSettings, float angle, const Unk_Float4& dir, float angle2)
{
    RECON_ASSERT(g_bUsingHorizontalOveride == false, "g_bUsingHorizontalOveride == false",
                 AIM_SETTINGS_FILE, "OverideHorizontalAngularConstraints", 0x12);
    g_bUsingHorizontalOveride = true;
    pSettings->m_horizontal = angle;
    pSettings->m_horizontalDir = dir;
    pSettings->m_horizontal2 = angle2;
}

// @func 0x004ba4c0
// Release the horizontal override.  Callers sub_0458c80, sub_0458ca0, sub_05429e0.
void sub_04ba4c0(Unk_AimSettings* pSettings)
{
    g_bUsingHorizontalOveride = false;
    pSettings->m_horizontal = g_1520254;
    pSettings->m_horizontalDir = g_15ea760;
    pSettings->m_horizontal2 = 0.0f;
}

// @func 0x004ba4f0
// Set the horizontal constraint; applied now unless overridden.
void sub_04ba4f0(Unk_AimSettings* pSettings, float angle, const Unk_Float4& dir)
{
    g_1520254 = angle;
    g_15ea760 = dir;
    if (!g_bUsingHorizontalOveride) {
        pSettings->m_horizontal = angle;
        pSettings->m_horizontalDir = dir;
    }
}

// @func 0x004ba520
// OverideVerticalAngularConstraints (string-evidence).  Caller sub_0543320.
void OverideVerticalAngularConstraints(Unk_AimSettings* pSettings, float angle, float angle2)
{
    RECON_ASSERT(g_bUsingVerticalOveride == false, "g_bUsingVerticalOveride == false",
                 AIM_SETTINGS_FILE, "OverideVerticalAngularConstraints", 0x2e);
    g_bUsingVerticalOveride = true;
    pSettings->m_vertical = angle;
    pSettings->m_vertical2 = angle2;
}

// @func 0x004ba5a0
// Release the vertical override.  Callers sub_04cbf60, sub_05429e0, sub_0543250.
void sub_04ba5a0(Unk_AimSettings* pSettings)
{
    g_bUsingVerticalOveride = false;
    pSettings->m_vertical = g_1520258;
    pSettings->m_vertical2 = g_152025c;
}

// @func 0x004ba5c0
// Set the vertical constraints; applied now unless overridden.  Caller sub_04b3c80.
void sub_04ba5c0(Unk_AimSettings* pSettings, float angle, float angle2)
{
    g_1520258 = angle;
    g_152025c = angle2;
    if (!g_bUsingVerticalOveride) {
        pSettings->m_vertical = angle;
        pSettings->m_vertical2 = angle2;
    }
}

// @func 0x004ba5f0 sym=_GLOBAL__sub_I_in_game_player_aim_settings.cpp
// Static initialiser: g_15ea780[2] and g_15ea760.
