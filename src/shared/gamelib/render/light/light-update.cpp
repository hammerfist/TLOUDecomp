// light-update.cpp
//
// TU 911 (0x8c0f90..0x8c1252, 3 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/render/light/light-update.cpp
//
// The console command "updateLight" (16 arguments: light name, 11 numbers and three
// angles in degrees) builds a light update record and hands it to the render light
// table (sub_0958dc0) and, for lights named "ndi_lightN", to sub_07413f0 with index N-1.
// The handler's function name is the assert text cmdUpdateLightCallback [N].
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"     // RECON_ASSERTF
#include "unk/startup.h"    // sub_0c84610, sub_0c84a70
#include "unk/ndlib-io.h"   // sub_09ada40, Unk_CmdHandler

extern "C" unsigned long _Stoul(const char* str, char** pEnd, int base);   // libc strtoul
double sub_0d0c320(const char* str);   // scream api.cpp: string to number (atof) [I]
void*  sub_0755490(void* p);
void*  sub_0755d30(void* p);

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/render/light/light-update.cpp";

enum { kLightUpdateLightNameLen = 0x80 };   // [N]

// Update record (0xb8 bytes).  Field roles UNRESOLVED.
struct Unk_LightUpdate
{
    char  m_name[kLightUpdateLightNameLen];   // +0x00
    float m_values[11];                       // +0x80
    float m_angles[3];                        // +0xac radians
};
void sub_0958dc0(void* pLights, const Unk_LightUpdate* pUpdate);
void sub_07413f0(U32 index, const Unk_LightUpdate* pUpdate);

extern U8 g_1694c50[];   // console command record of "updateLight"

static const double kDegToRad = 0.01745329238474369;   // (float)(pi / 180)

// @func 0x008c0f90 sym=_ZL22cmdUpdateLightCallbackiPPc
static void cmdUpdateLightCallback(int argc, char** argv)
{
    if (argc != 0x10) {
        sub_0c84610(6);
        sub_0c84a70("updateLight: Wrong number of arguments: expected %i\n", 0x10);
        return;
    }
    RECON_ASSERTF(strlen(argv[1]) < kLightUpdateLightNameLen,
                  "strlen(argv[1]) < kLightUpdateLightNameLen", s_file, "cmdUpdateLightCallback", 0x1a,
                  "Light name is \"%s\" %d chars!", argv[1], strlen(argv[1]));

    Unk_LightUpdate update;
    strcpy(update.m_name, argv[1]);
    for (int i = 0; i < 11; i++)
        update.m_values[i] = (float)sub_0d0c320(argv[2 + i]);
    for (int i = 0; i < 3; i++)
        update.m_angles[i] = (float)(sub_0d0c320(argv[13 + i]) * kDegToRad);

    if (void* p = sub_0755490(NULL)) {
        if (void* pLights = sub_0755d30(p))
            sub_0958dc0(pLights, &update);
    }

    const char* name = argv[1];
    if (strlen(name) >= 10 && strncmp(name, "ndi_light", 9) == 0)
        sub_07413f0((U32)_Stoul(name + 9, NULL, 10) - 1, &update);
}

// @func 0x008c1220
// Empty; caller sub_06ed540.
void sub_08c1220()
{
}

// @func 0x008c1230 sym=_GLOBAL__sub_I_light_update.cpp
// Static initialiser: console command "updateLight".
static void RegisterCommands()
{
    sub_09ada40(g_1694c50, "updateLight", (Unk_CmdHandler)cmdUpdateLightCallback, NULL, true);
}
static struct Unk_Init911 { Unk_Init911() { RegisterCommands(); } } s_init911;
